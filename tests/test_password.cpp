#include "doctest.h"
#include "../include/PasswordHash.h"

using namespace KUET;

TEST_CASE("libsodium initialises") {
    CHECK(Password::init());
    CHECK(Password::init());  // repeated calls are fine
}

TEST_CASE("Argon2id hash round-trip") {
    std::string h = Password::hash("correct horse");
    REQUIRE_FALSE(h.empty());
    CHECK(h.rfind("$argon2id$", 0) == 0);
    CHECK(h.find(' ') == std::string::npos);          // fits a space-separated column
    CHECK(h.find("correct horse") == std::string::npos);
    CHECK(Password::verify(h, "correct horse"));
    CHECK_FALSE(Password::verify(h, "correct horsE"));
    CHECK_FALSE(Password::verify(h, ""));
    CHECK_FALSE(Password::isLegacy(h));
    CHECK_FALSE(Password::needsRehash(h));
}

TEST_CASE("every hash uses a unique salt") {
    std::string a = Password::hash("same password");
    std::string b = Password::hash("same password");
    CHECK(a != b);
    CHECK(Password::verify(a, "same password"));
    CHECK(Password::verify(b, "same password"));
}

TEST_CASE("passwords with spaces and symbols") {
    std::string pw = "p a s s ~!@#$%^&*()";
    std::string h = Password::hash(pw);
    CHECK(Password::verify(h, pw));
}

TEST_CASE("legacy bitset records are recognised and verified") {
    std::string legacy = Password::legacyEncode("pw1234");
    CHECK(legacy.size() == 6 * 8);
    CHECK(Password::isLegacy(legacy));
    CHECK(Password::needsRehash(legacy));
    CHECK(Password::verify(legacy, "pw1234"));
    CHECK_FALSE(Password::verify(legacy, "pw123"));
    CHECK_FALSE(Password::verify(legacy, "pw12345"));
    CHECK_FALSE(Password::verify(legacy, "PW1234"));
}

TEST_CASE("malformed stored values never verify") {
    CHECK_FALSE(Password::isLegacy(""));
    CHECK_FALSE(Password::isLegacy("0101"));        // not whole bytes
    CHECK_FALSE(Password::isLegacy("01010102"));    // not binary
    CHECK_FALSE(Password::verify("", "x"));
    CHECK_FALSE(Password::verify("garbage", "garbage"));
    CHECK_FALSE(Password::verify("$argon2id$v=19$m=65536,t=2,p=1$broken", "x"));
    CHECK(Password::needsRehash("garbage"));
}
