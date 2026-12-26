// Tells the page who is playing, so that mission times get a name on the
// leaderboard. An empty string means nobody is logged in.
#include "Auth.h"

#include <emscripten/emscripten.h>

#include <string>

extern "C" EMSCRIPTEN_KEEPALIVE const char* web_username()
{
    static std::string name;
    name = KUET::AuthManager::checkIsLoggedIn() ? KUET::AuthManager::getCurrentUser().getUsername() : "";
    return name.c_str();
}
