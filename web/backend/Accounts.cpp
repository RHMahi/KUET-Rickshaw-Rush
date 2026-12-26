// Web build: connects the game's login to the account server through accounts.js.
#include "Auth.h"

#include <emscripten/em_js.h>

#include <string>

// clang-format off
EM_JS_DEPS(accounts, "$UTF8ToString,$stringToUTF8");
EM_JS(void, web_accounts_ask, (int registering, const char* name, const char* password, const char* progress), {
    Module.Accounts.ask(registering !== 0, UTF8ToString(name), UTF8ToString(password), UTF8ToString(progress));
});
EM_JS(int, web_accounts_answer, (char* account, int size), {
    stringToUTF8(Module.Accounts.account, account, size);
    return Module.Accounts.answer;
});
// clang-format on

namespace
{
struct PageAccounts : KUET::OnlineAccounts
{
    PageAccounts() { KUET::AuthManager::setOnlineAccounts(this); }

    void ask(const Request& request) override
    {
        web_accounts_ask(request.registering, request.username.c_str(), request.password.c_str(), request.progress.c_str());
    }

    Answer answer(Account& account) override
    {
        char text[256] = "";
        const auto result = static_cast<Answer>(web_accounts_answer(text, sizeof text));
        const std::string line = text;
        const auto space = line.find(' ');
        if (result == Answer::Ok && space != std::string::npos) account = {line.substr(0, space), line.substr(space + 1)};
        return result;
    }
} pageAccounts;
} // namespace
