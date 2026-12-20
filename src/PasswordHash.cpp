#include "../include/PasswordHash.h"

#include <sodium.h>

#include <bitset>
#include <cstring>

namespace KUET {
namespace Password {

    namespace {
        // libsodium's "interactive" profile: Argon2id, 2 passes, 64 MiB.
        // This exceeds the OWASP minimum (19 MiB, 2 passes, 1 lane) and takes
        // a fraction of a second, which is fine for a login screen.
        const unsigned long long kOpsLimit = crypto_pwhash_OPSLIMIT_INTERACTIVE;
        const size_t kMemLimit = crypto_pwhash_MEMLIMIT_INTERACTIVE;

        std::string legacyDecode(const std::string& bin) {
            std::string text;
            for (size_t i = 0; i + 8 <= bin.size(); i += 8)
                text += static_cast<char>(std::bitset<8>(bin.substr(i, 8)).to_ulong());
            return text;
        }

        void wipe(std::string& s) {
            if (!s.empty()) sodium_memzero(&s[0], s.size());
            s.clear();
        }
    }

    bool init() {
        static int state = sodium_init();  // 0 = ok, 1 = already done, -1 = failed
        return state >= 0;
    }

    std::string hash(const std::string& password) {
        if (!init()) return std::string();
        char out[crypto_pwhash_STRBYTES];
        if (crypto_pwhash_str(out, password.data(), password.size(), kOpsLimit, kMemLimit) != 0)
            return std::string();  // out of memory
        return std::string(out);
    }

    bool isLegacy(const std::string& stored) {
        if (stored.empty() || stored.size() % 8 != 0) return false;
        for (char c : stored)
            if (c != '0' && c != '1') return false;
        return true;
    }

    bool verify(const std::string& stored, const std::string& password) {
        if (!init()) return false;

        if (isLegacy(stored)) {
            std::string decoded = legacyDecode(stored);
            bool ok = decoded.size() == password.size() &&
                      sodium_memcmp(decoded.data(), password.data(), password.size()) == 0;
            wipe(decoded);
            return ok;
        }

        // crypto_pwhash_str_verify needs a NUL-terminated buffer that fits
        if (stored.empty() || stored.size() >= crypto_pwhash_STRBYTES) return false;
        char buf[crypto_pwhash_STRBYTES] = {0};
        std::memcpy(buf, stored.data(), stored.size());
        return crypto_pwhash_str_verify(buf, password.data(), password.size()) == 0;
    }

    bool needsRehash(const std::string& stored) {
        if (isLegacy(stored)) return true;
        if (!init() || stored.empty() || stored.size() >= crypto_pwhash_STRBYTES) return true;
        char buf[crypto_pwhash_STRBYTES] = {0};
        std::memcpy(buf, stored.data(), stored.size());
        return crypto_pwhash_str_needs_rehash(buf, kOpsLimit, kMemLimit) != 0;
    }

    std::string legacyEncode(const std::string& password) {
        std::string bin;
        for (char c : password) bin += std::bitset<8>(static_cast<unsigned char>(c)).to_string();
        return bin;
    }

} // namespace Password
} // namespace KUET
