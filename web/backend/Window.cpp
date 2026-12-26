// Web build: sf::Window, sf::RenderWindow, sf::VideoMode, sf::Keyboard and
// sf::Cursor on an HTML canvas. Key presses, clicks and taps arrive as browser
// events and are queued until the game polls them.
#include "Renderer.hpp"
#include "Ui.h"

#include <SFML/Graphics/Image.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Window/Cursor.hpp>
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
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>

// clang-format off

// The page decides how large the game's window is and where the canvas goes
// (see index.html). The window follows when the page picks another size.
EM_JS(int, web_view_width, (), { return Module.gameView.width; });
EM_JS(int, web_view_height, (), { return Module.gameView.height; });
EM_JS(double, web_view_ratio, (), { return Module.gameView.ratio; });
EM_JS(double, web_hud_zoom, (), { return Module.hudZoom(); });
EM_JS(int, web_show_keys, (), { return Module.showKeys(); });
EM_JS(void, web_place_canvas, (), { Module.placeCanvas(); });

EM_JS(void, web_set_cursor, (int hand), { Module.canvas.style.cursor = hand ? 'pointer' : 'default'; });

// Mouse, touch and pen all act as the left mouse button. Only one finger at a
// time counts, and lifting it takes the mouse away so nothing stays lit up.
EM_JS(void, web_listen_pointer, (), {
    const canvas = Module.canvas;
    const queue = Module.pointerEvents = [];
    let active = null;
    const add = (type, event) => {
        const box = canvas.getBoundingClientRect();
        queue.push([type, (event.clientX - box.x) / box.width, (event.clientY - box.y) / box.height]);
    };
    canvas.addEventListener('pointerdown', (event) => {
        if (active !== null || event.button !== 0) return;
        active = event.pointerId;
        canvas.setPointerCapture(active);
        add(1, event);
    });
    canvas.addEventListener('pointermove', (event) => {
        if (active === null ? event.pointerType !== 'touch' : event.pointerId === active) add(0, event);
    });
    const end = (event) => {
        if (event.pointerId !== active) return;
        active = null;
        if (event.type === 'pointerup') add(2, event);
        if (event.type !== 'pointerup' || event.pointerType === 'touch') add(3, event);
    };
    canvas.addEventListener('pointerup', end);
    canvas.addEventListener('pointercancel', end);
    canvas.addEventListener('pointerleave', (event) => { if (active === null) add(3, event); });
});
// Takes the oldest pointer event: 0 moved, 1 pressed, 2 released, 3 left, -1 none.
// Its position is a fraction of the canvas size.
EM_JS(int, web_next_pointer, (float* x, float* y), {
    const event = Module.pointerEvents.shift();
    if (!event) return -1;
    HEAPF32[x >> 2] = event[1];
    HEAPF32[y >> 2] = event[2];
    return event[0];
});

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
class CursorImpl
{
public:
    bool hand = false;
};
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

void sizeCanvas(sf::Vector2u windowSize)
{
    const auto ratio = static_cast<float>(web_view_ratio());
    web::setPixelRatio(ratio);
    KUET::Ui::pixelRatio = ratio;   // sharp letters on dense screens
    emscripten_set_canvas_element_size("#canvas", static_cast<int>(std::lround(windowSize.x * ratio)),
                                       static_cast<int>(std::lround(windowSize.y * ratio)));
    web_place_canvas();
}

// Queues what the mouse or a finger did since the last call
void queuePointerEvents(sf::Vector2u windowSize)
{
    float x = 0.f, y = 0.f;
    for (int type = web_next_pointer(&x, &y); type >= 0; type = web_next_pointer(&x, &y))
    {
        const sf::Vector2i at(static_cast<int>(x * static_cast<float>(windowSize.x)),
                              static_cast<int>(y * static_cast<float>(windowSize.y)));
        if (type == 0) events.emplace_back(sf::Event::MouseMoved{at});
        if (type == 1) events.emplace_back(sf::Event::MouseButtonPressed{sf::Mouse::Button::Left, at});
        if (type == 2) events.emplace_back(sf::Event::MouseButtonReleased{sf::Mouse::Button::Left, at});
        if (type == 3) events.emplace_back(sf::Event::MouseLeft{});
    }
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

Cursor::Cursor() : m_impl(std::make_unique<priv::CursorImpl>()) {}
Cursor::~Cursor() = default;
Cursor::Cursor(Cursor&&) noexcept = default;
Cursor& Cursor::operator=(Cursor&&) noexcept = default;
const priv::CursorImpl& Cursor::getImpl() const { return *m_impl; }

std::optional<Cursor> Cursor::createFromSystem(Type type)
{
    Cursor cursor;
    cursor.m_impl->hand = type == Type::Hand;
    return cursor;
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
void WindowBase::setMouseCursor(const Cursor& cursor) { web_set_cursor(cursor.getImpl().hand); }
void WindowBase::setSize(Vector2u size)
{
    m_size = size;
    onResize();
}
void WindowBase::onCreate() {}
void WindowBase::onResize() {}

std::optional<Event> WindowBase::pollEvent()
{
    queuePointerEvents(m_size);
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
    sizeCanvas(mode.size);
    web_listen_pointer();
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
    tapped.fill(false);
    web_wait_frame(m_frameTimeLimit.asSeconds() * 1000.0);
    KUET::Ui::showKeys = web_show_keys() != 0;

    const Vector2u size(static_cast<unsigned int>(web_view_width()), static_cast<unsigned int>(web_view_height()));
    if (size != getSize() || static_cast<float>(web_view_ratio()) != web::pixelRatio())
    {
        sizeCanvas(size);
        setSize(size);
    }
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
