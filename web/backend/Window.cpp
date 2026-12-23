// Web build: sf::Window, sf::RenderWindow, sf::VideoMode and sf::Keyboard on
// an HTML canvas. Key presses arrive as browser events and are queued until
// the game polls them.
#include "LoginForm.hpp"
#include "Renderer.hpp"

#include <SFML/Graphics/Image.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Window/Event.hpp>
#include <SFML/Window/GlResource.hpp>
#include <SFML/Window/Keyboard.hpp>
#include <SFML/Window/VideoMode.hpp>

#include <SFML/System/String.hpp>

#include <emscripten.h>
#include <emscripten/html5.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <deque>
#include <string>
#include <string_view>
#include <unordered_map>

// clang-format off

// The page picks the game's resolution once, before the window is created
// (see index.html), and scales the canvas to fit the browser window.
EM_JS(int, web_view_width, (), { return Module.gameView.width; });
EM_JS(int, web_view_height, (), { return Module.gameView.height; });
EM_JS(double, web_view_ratio, (), { return Module.gameView.ratio; });

// Waits for the next 1/60 s frame. The game animates per frame, so it must not
// run faster on 120/144 Hz screens. In a hidden tab this simply waits.
EM_ASYNC_JS(void, web_wait_frame, (double interval), {
    const now = await new Promise((resolve) => {
        const step = (time) => {
            const due = Module.nextFrameTime || 0;
            if (time >= due - 1.5) resolve(time);
            else requestAnimationFrame(step);
        };
        requestAnimationFrame(step);
    });
    const next = (Module.nextFrameTime || now) + interval;
    Module.nextFrameTime = next < now - 100 || next > now + 2 * interval ? now + interval : next;
});
// clang-format on

namespace sf::priv
{
// Declared by SFML's headers; the web build needs no per-window state here
class WindowImpl {};
class GlContext {};
} // namespace sf::priv

namespace
{
using Key = sf::Keyboard::Key;

std::deque<sf::Event>                 events;
std::array<bool, sf::Keyboard::KeyCount> held{};      // key is down now
std::array<bool, sf::Keyboard::KeyCount> tapped{};    // went down since the last frame
bool                                  windowOpen = false;

Key keyFromCode(std::string_view code)
{
    // Letters, digits and F-keys follow a pattern
    if (code.size() == 4 && code.substr(0, 3) == "Key")
        return static_cast<Key>(static_cast<int>(Key::A) + (code[3] - 'A'));
    if (code.size() == 6 && code.substr(0, 5) == "Digit")
        return static_cast<Key>(static_cast<int>(Key::Num0) + (code[5] - '0'));
    if (code.size() == 7 && code.substr(0, 6) == "Numpad" && code[6] >= '0' && code[6] <= '9')
        return static_cast<Key>(static_cast<int>(Key::Numpad0) + (code[6] - '0'));
    if (code.size() >= 2 && code.size() <= 3 && code[0] == 'F' && code[1] >= '1' && code[1] <= '9')
    {
        const int number = std::stoi(std::string(code.substr(1)));
        if (number <= 15) return static_cast<Key>(static_cast<int>(Key::F1) + number - 1);
    }

    static const std::unordered_map<std::string_view, Key> names = {
        {"Escape", Key::Escape},           {"ControlLeft", Key::LControl},  {"ShiftLeft", Key::LShift},
        {"AltLeft", Key::LAlt},            {"MetaLeft", Key::LSystem},      {"ControlRight", Key::RControl},
        {"ShiftRight", Key::RShift},       {"AltRight", Key::RAlt},         {"MetaRight", Key::RSystem},
        {"ContextMenu", Key::Menu},        {"BracketLeft", Key::LBracket},  {"BracketRight", Key::RBracket},
        {"Semicolon", Key::Semicolon},     {"Comma", Key::Comma},           {"Period", Key::Period},
        {"Quote", Key::Apostrophe},        {"Slash", Key::Slash},           {"Backslash", Key::Backslash},
        {"Backquote", Key::Grave},         {"Equal", Key::Equal},           {"Minus", Key::Hyphen},
        {"Space", Key::Space},             {"Enter", Key::Enter},           {"NumpadEnter", Key::Enter},
        {"Backspace", Key::Backspace},     {"Tab", Key::Tab},               {"PageUp", Key::PageUp},
        {"PageDown", Key::PageDown},       {"End", Key::End},               {"Home", Key::Home},
        {"Insert", Key::Insert},           {"Delete", Key::Delete},         {"NumpadAdd", Key::Add},
        {"NumpadSubtract", Key::Subtract}, {"NumpadMultiply", Key::Multiply}, {"NumpadDivide", Key::Divide},
        {"ArrowLeft", Key::Left},          {"ArrowRight", Key::Right},      {"ArrowUp", Key::Up},
        {"ArrowDown", Key::Down},          {"Pause", Key::Pause},
    };
    const auto it = names.find(code);
    return it == names.end() ? Key::Unknown : it->second;
}

// The character a key press types, or 0. Matches what Windows sends to SFML.
char32_t textFromKey(const EmscriptenKeyboardEvent& event)
{
    if (event.ctrlKey || event.metaKey) return 0;
    const std::string_view key(event.key);
    if (key == "Backspace") return U'\b';
    if (key == "Tab") return U'\t';
    if (key == "Enter") return U'\r';
    if (key == "Escape") return 27;
    const sf::String text = sf::String::fromUtf8(key.begin(), key.end());
    return text.getSize() == 1 ? text[0] : 0;
}

// Leave the browser's own shortcuts alone: reload, full screen, Ctrl/Cmd combos
bool browserOwns(const EmscriptenKeyboardEvent& event, Key key)
{
    return event.ctrlKey || event.metaKey || event.altKey ||
           (key >= Key::F1 && key <= Key::F15 && key != Key::F12) || key == Key::Unknown;
}

EM_BOOL onKeyDown(int, const EmscriptenKeyboardEvent* event, void*)
{
    if (!windowOpen) return EM_FALSE;
    const Key key = keyFromCode(event->code);
    if (key != Key::Unknown)
    {
        held[static_cast<std::size_t>(key)]   = true;
        tapped[static_cast<std::size_t>(key)] = true;
    }
    if (event->ctrlKey || event->metaKey) return EM_FALSE;
    events.emplace_back(sf::Event::KeyPressed{key, sf::Keyboard::Scan::Unknown, static_cast<bool>(event->altKey),
                                              static_cast<bool>(event->ctrlKey), static_cast<bool>(event->shiftKey),
                                              static_cast<bool>(event->metaKey)});
    if (const char32_t text = textFromKey(*event)) events.emplace_back(sf::Event::TextEntered{text});
    return browserOwns(*event, key) ? EM_FALSE : EM_TRUE;
}

EM_BOOL onKeyUp(int, const EmscriptenKeyboardEvent* event, void*)
{
    const Key key = keyFromCode(event->code);
    if (key != Key::Unknown) held[static_cast<std::size_t>(key)] = false;
    return EM_FALSE;
}

// Key-up events are lost while the page isn't focused
EM_BOOL onBlur(int, const EmscriptenFocusEvent*, void*)
{
    held.fill(false);
    return EM_FALSE;
}
} // namespace

namespace sf
{
VideoMode::VideoMode(Vector2u modeSize, unsigned int modeBitsPerPixel) : size(modeSize), bitsPerPixel(modeBitsPerPixel) {}

VideoMode VideoMode::getDesktopMode()
{
    // The game opens a window 100 px smaller than the desktop in each direction
    return VideoMode({static_cast<unsigned int>(web_view_width()) + 100, static_cast<unsigned int>(web_view_height()) + 100});
}

bool Keyboard::isKeyPressed(Key key)
{
    const auto index = static_cast<std::size_t>(key);
    // "tapped" keeps presses shorter than one frame from getting lost
    return key != Key::Unknown && (held[index] || tapped[index]);
}

GlResource::GlResource() = default;

WindowBase::WindowBase()  = default;
WindowBase::~WindowBase() = default;
void WindowBase::create(VideoMode mode, const String& title, std::uint32_t, State state) { create(mode, title, state); }
void WindowBase::create(VideoMode mode, const String&, State) { m_size = mode.size; }
void WindowBase::create(WindowHandle) {}
void WindowBase::close() { windowOpen = false; }
bool WindowBase::isOpen() const { return windowOpen; }
Vector2u WindowBase::getSize() const { return m_size; }
void WindowBase::onCreate() {}
void WindowBase::onResize() {}

std::optional<Event> WindowBase::pollEvent()
{
    if (events.empty()) return std::nullopt;
    const Event event = events.front();
    events.pop_front();
    return event;
}

Window::Window()  = default;
Window::~Window() = default;
void Window::create(VideoMode mode, const String& title, std::uint32_t, State state) { create(mode, title, state, ContextSettings{}); }
void Window::create(VideoMode mode, const String& title, std::uint32_t, State state, const ContextSettings& settings)
{
    create(mode, title, state, settings);
}
void Window::create(VideoMode mode, const String& title, State state) { create(mode, title, state, ContextSettings{}); }
void Window::create(WindowHandle) {}
void Window::create(WindowHandle, const ContextSettings&) {}

void Window::create(VideoMode mode, const String& title, State state, const ContextSettings&)
{
    WindowBase::create(mode, title, state);
    const auto ratio = static_cast<float>(web_view_ratio());
    web::setPixelRatio(ratio);
    emscripten_set_canvas_element_size("#canvas", static_cast<int>(std::lround(mode.size.x * ratio)),
                                       static_cast<int>(std::lround(mode.size.y * ratio)));
    emscripten_set_keydown_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, nullptr, true, onKeyDown);
    emscripten_set_keyup_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, nullptr, true, onKeyUp);
    emscripten_set_blur_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, nullptr, true, onBlur);
    windowOpen = true;
    onCreate();
}

void Window::close() { WindowBase::close(); }

void Window::setFramerateLimit(unsigned int limit)
{
    m_frameTimeLimit = limit > 0 ? seconds(1.f / static_cast<float>(limit)) : Time::Zero;
}

void Window::display()
{
    web::flush();
    web::reportLoginForm();
    tapped.fill(false);
    web_wait_frame(m_frameTimeLimit.asSeconds() * 1000.0);
}

RenderWindow::RenderWindow(VideoMode mode, const String& title, std::uint32_t, State state, const ContextSettings& settings)
{
    Window::create(mode, title, state, settings);
}
Vector2u RenderWindow::getSize() const { return Window::getSize(); }
bool RenderWindow::isSrgb() const { return false; }
bool RenderWindow::setActive(bool) { return true; }
void RenderWindow::onCreate() { RenderTarget::initialize(); }
void RenderWindow::onResize() { setView(getView()); }
} // namespace sf
