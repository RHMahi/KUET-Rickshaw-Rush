#pragma once

#include <SFML/Graphics/Drawable.hpp>

namespace web
{
// Called for everything the game draws; remembers the login form if it is there.
void noteDrawn(const sf::Drawable& drawable);

// Called once per frame; tells the page (Module.onLoginForm) when the form changed.
void reportLoginForm();
} // namespace web
