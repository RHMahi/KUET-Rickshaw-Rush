#ifndef PASSWORD_HASH_H
#define PASSWORD_HASH_H

#include <string>

namespace KUET {
namespace Password {

    // Initialise libsodium. Safe to call many times; returns false if the
    // library cannot start (then no password can be hashed or verified).
    bool init();

    // Argon2id hash in libsodium's self-describing string format
    // ("$argon2id$v=19$m=...,t=...,p=...$<salt>$<hash>"). Every call uses a
    // fresh random salt. Returns an empty string on failure.
    std::string hash(const std::string& password);

    // True if `stored` is a pre-Argon2id record: the old bitset encoding
    // (only '0'/'1' characters, a whole number of 8-bit groups).
    bool isLegacy(const std::string& stored);

    // Check a password against a stored value, either an Argon2id hash or a
    // legacy bitset record. Never prints or keeps the password.
    bool verify(const std::string& stored, const std::string& password);

    // True if `stored` should be replaced by a fresh hash: legacy records and
    // Argon2id hashes made with weaker settings than the current ones.
    bool needsRehash(const std::string& stored);

    // The old reversible encoding, kept only so tests can build legacy
    // records. Never use it to store anything.
    std::string legacyEncode(const std::string& password);

} // namespace Password
} // namespace KUET

#endif
