// Web build: tells the page where the login form is and which field is active,
// so a tap on a field can select it. The game itself only knows the Tab key.
// The form is recognised by its PASSWORD label as it is drawn.
#include "LoginForm.hpp"

#include <SFML/Graphics/Text.hpp>

#include <emscripten.h>

namespace
{
struct Form
{
    bool  shown          = false;
    bool  passwordActive = false;
    float x              = 0.f;
    float y              = 0.f;

    bool operator==(const Form& other) const
    {
        return shown == other.shown && passwordActive == other.passwordActive && x == other.x && y == other.y;
    }
};

Form drawn;    // seen in the frame being drawn
Form reported; // what the page was last told
} // namespace

// clang-format off
EM_JS(void, web_login_form, (int shown, int passwordActive, double x, double y), {
    Module.onLoginForm(shown ? { passwordActive: !!passwordActive, x, y } : null);
});
// clang-format on

namespace web
{
void noteDrawn(const sf::Drawable& drawable)
{
    const auto* text = dynamic_cast<const sf::Text*>(&drawable);
    if (!text || text->getString() != "PASSWORD") return;
    // The active field's label is cyan, the other one grey
    drawn = {true, text->getFillColor().r < 80, text->getPosition().x, text->getPosition().y};
}

void reportLoginForm()
{
    if (!(drawn == reported))
    {
        reported = drawn;
        web_login_form(drawn.shown, drawn.passwordActive, drawn.x, drawn.y);
    }
    drawn = {};
}
} // namespace web
