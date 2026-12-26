#include "doctest.h"
#include "TestUtil.h"
#include "../include/Auth.h"
#include "../include/PasswordHash.h"
#include "../include/SpecialMissions.h"
#include "../include/SafeFile.h"

#include <sstream>
#include <vector>

using namespace KUET;
namespace fs = std::filesystem;

namespace {
    std::vector<std::string> fields(const std::string& line) {
        std::istringstream iss(line);
        std::vector<std::string> out;
        std::string t;
        while (iss >> t) out.push_back(t);
        return out;
    }

    std::string lineFor(const std::string& file, const std::string& user) {
        std::istringstream in(readFile(file));
        std::string line;
        while (std::getline(in, line))
            if (!fields(line).empty() && fields(line)[0] == user) return line;
        return "";
    }

    // Points AuthManager at a private temp file for the duration of a test
    struct AuthFixture {
        TempDir dir;
        std::string users = dir.file("users.txt");
        AuthFixture() { AuthManager::logout(); AuthManager::setUsersFile(users); }
        ~AuthFixture() { AuthManager::logout(); AuthManager::setUsersFile("users.txt"); }
    };
}

TEST_CASE("username rules for new accounts") {
    CHECK(AuthManager::isValidNewUsername("abc"));
    CHECK(AuthManager::isValidNewUsername("Rahim_99"));
    CHECK(AuthManager::isValidNewUsername("a.b-c"));
    CHECK(AuthManager::isValidNewUsername(std::string(20, 'x')));
    CHECK_FALSE(AuthManager::isValidNewUsername(""));
    CHECK_FALSE(AuthManager::isValidNewUsername("ab"));
    CHECK_FALSE(AuthManager::isValidNewUsername(std::string(21, 'x')));
    CHECK_FALSE(AuthManager::isValidNewUsername("has space"));
    CHECK_FALSE(AuthManager::isValidNewUsername("tab\there"));
    CHECK_FALSE(AuthManager::isValidNewUsername("emoji\xF0\x9F\x98\x80"));
    CHECK_FALSE(AuthManager::isValidNewUsername("semi;colon"));
}

TEST_CASE_FIXTURE(AuthFixture, "register stores an Argon2id hash, never the password") {
    REQUIRE(AuthManager::registerUser("driver1", "s3cret pass"));
    std::string content = readFile(users);
    CHECK(content.find("s3cret pass") == std::string::npos);
    CHECK(content.find(Password::legacyEncode("s3cret pass")) == std::string::npos);

    auto f = fields(lineFor(users, "driver1"));
    REQUIRE(f.size() == 11);
    CHECK(f[1].rfind("$argon2id$", 0) == 0);
    CHECK(f[2] == "0");   // earnings
    CHECK(f[3] == "1");   // unlocked mission
}

TEST_CASE_FIXTURE(AuthFixture, "login accepts the right password only") {
    REQUIRE(AuthManager::registerUser("driver1", "pw-one"));
    CHECK_FALSE(AuthManager::loginUser("driver1", "wrong"));
    CHECK_FALSE(AuthManager::checkIsLoggedIn());
    CHECK_FALSE(AuthManager::loginUser("nobody", "pw-one"));
    CHECK(AuthManager::loginUser("driver1", "pw-one"));
    CHECK(AuthManager::checkIsLoggedIn());
    CHECK(AuthManager::getCurrentUser().getUsername() == "driver1");
}

TEST_CASE_FIXTURE(AuthFixture, "two accounts with the same password get different hashes") {
    REQUIRE(AuthManager::registerUser("alpha", "shared"));
    REQUIRE(AuthManager::registerUser("bravo", "shared"));
    CHECK(fields(lineFor(users, "alpha"))[1] != fields(lineFor(users, "bravo"))[1]);
}

TEST_CASE_FIXTURE(AuthFixture, "duplicate and invalid registrations are refused") {
    REQUIRE(AuthManager::registerUser("driver1", "pw"));
    std::string before = readFile(users);
    CHECK_FALSE(AuthManager::registerUser("driver1", "other"));
    CHECK_FALSE(AuthManager::registerUser("bad name", "pw"));
    CHECK_FALSE(AuthManager::registerUser("ok_name", ""));
    CHECK(readFile(users) == before);
}

TEST_CASE_FIXTURE(AuthFixture, "a username with spaces cannot inject a record for someone else") {
    REQUIRE(AuthManager::registerUser("alice", "alice-pw"));
    std::string before = readFile(users);
    std::string attack = "alice " + Password::legacyEncode("x") + " 99999 5";
    CHECK_FALSE(AuthManager::registerUser(attack, "whatever"));
    CHECK(readFile(users) == before);
    CHECK_FALSE(AuthManager::loginUser("alice", "x"));
    CHECK(AuthManager::loginUser("alice", "alice-pw"));
}

TEST_CASE_FIXTURE(AuthFixture, "legacy accounts log in and are migrated to Argon2id") {
    // A record exactly as the old game wrote it, with progress and upgrades
    // but without the stars of the special rides
    std::string legacy = "oldtimer " + Password::legacyEncode("pw1234") + " 420 4 330 2 1 3 1 4";
    std::string other = "neighbour " + Password::legacyEncode("theirs") + " 10 2 50 0 0 0 0 0";
    writeFile(users, legacy + "\n" + other + "\n");

    CHECK_FALSE(AuthManager::loginUser("oldtimer", "wrong"));
    CHECK(fields(lineFor(users, "oldtimer"))[1] == Password::legacyEncode("pw1234"));  // untouched on failure

    REQUIRE(AuthManager::loginUser("oldtimer", "pw1234"));
    UserProfile& u = AuthManager::getCurrentUser();
    CHECK(u.getTotalEarnings() == 420);
    CHECK(u.getUnlockedMission() == 4);
    CHECK(u.getHighestScore() == 330);
    CHECK(u.getSpeedUpgrade() == 2);
    CHECK(u.getFuelUpgrade() == 1);
    CHECK(u.getArmorUpgrade() == 3);
    CHECK(u.getTurboUpgrade() == 1);
    CHECK(u.getPaintIndex() == 4);

    auto f = fields(lineFor(users, "oldtimer"));
    REQUIRE(f.size() == 11);
    CHECK(f[1].rfind("$argon2id$", 0) == 0);
    CHECK(std::vector<std::string>(f.begin() + 2, f.end()) ==
          std::vector<std::string>{"420", "4", "330", "2", "1", "3", "1", "4", "0"});
    CHECK(readFile(users).find(Password::legacyEncode("pw1234")) == std::string::npos);

    // The other (still legacy) account is byte-for-byte unchanged
    CHECK(lineFor(users, "neighbour") == other);

    // Migrated account keeps working, wrong passwords still fail
    AuthManager::logout();
    CHECK_FALSE(AuthManager::loginUser("oldtimer", "pw12345"));
    CHECK(AuthManager::loginUser("oldtimer", "pw1234"));
    CHECK(AuthManager::loginUser("neighbour", "theirs"));
}

TEST_CASE_FIXTURE(AuthFixture, "short legacy records (2 or 5 fields) still load") {
    writeFile(users, "two " + Password::legacyEncode("a") + "\n" +
                     "five " + Password::legacyEncode("b") + " 75 3 125\n");
    REQUIRE(AuthManager::loginUser("two", "a"));
    CHECK(AuthManager::getCurrentUser().getUnlockedMission() == 1);
    REQUIRE(AuthManager::loginUser("five", "b"));
    CHECK(AuthManager::getCurrentUser().getTotalEarnings() == 75);
    CHECK(AuthManager::getCurrentUser().getUnlockedMission() == 3);
    CHECK(AuthManager::getCurrentUser().getHighestScore() == 125);
}

TEST_CASE_FIXTURE(AuthFixture, "existing usernames outside the new rules can still log in") {
    writeFile(users, "ab " + Password::legacyEncode("pw") + " 0 1 0 0 0 0 0 0\n"
                     "mail@host " + Password::legacyEncode("pw2") + " 0 1 0 0 0 0 0 0\n");
    CHECK(AuthManager::loginUser("ab", "pw"));
    CHECK(AuthManager::loginUser("mail@host", "pw2"));
}

TEST_CASE_FIXTURE(AuthFixture, "saving progress only changes the current player's line") {
    REQUIRE(AuthManager::registerUser("me_driver", "pw"));
    std::string other1 = "zeta " + Password::legacyEncode("z") + " 5 2 5 0 0 0 0 0";
    std::string other2 = "weird-but-kept line with  odd   spacing";
    std::string content = readFile(users);
    writeFile(users, other1 + "\n" + content + other2 + "\n");

    REQUIRE(AuthManager::loginUser("me_driver", "pw"));
    REQUIRE(AuthManager::saveProgress(75, 3, 75));
    CHECK(lineFor(users, "zeta") == other1);
    CHECK(readFile(users).find(other2) != std::string::npos);
    auto f = fields(lineFor(users, "me_driver"));
    CHECK(f[2] == "75");
    CHECK(f[3] == "3");
    CHECK(f[4] == "75");

    // Garage purchase path
    AuthManager::getCurrentUser().setSpeedUpgrade(2);
    REQUIRE(AuthManager::saveUpgrades());
    CHECK(fields(lineFor(users, "me_driver"))[5] == "2");
}

TEST_CASE_FIXTURE(AuthFixture, "saves are atomic and keep a backup") {
    REQUIRE(AuthManager::registerUser("driver1", "pw"));
    REQUIRE(AuthManager::loginUser("driver1", "pw"));
    std::string before = readFile(users);
    REQUIRE(AuthManager::saveProgress(50, 2, 50));
    CHECK(readFile(users + ".bak") == before);
    CHECK_FALSE(fs::exists(users + ".tmp"));
}

TEST_CASE_FIXTURE(AuthFixture, "a failed write leaves users.txt untouched") {
    REQUIRE(AuthManager::registerUser("driver1", "pw"));
    REQUIRE(AuthManager::loginUser("driver1", "pw"));
    std::string before = readFile(users);
    fs::create_directory(users + ".tmp");  // makes the temporary file impossible to create
    CHECK_FALSE(AuthManager::saveProgress(50, 2, 50));
    CHECK(readFile(users) == before);
}

TEST_CASE_FIXTURE(AuthFixture, "an unreadable users file is never overwritten") {
    REQUIRE(AuthManager::registerUser("driver1", "pw"));
    REQUIRE(AuthManager::loginUser("driver1", "pw"));
    // Replace the file with something that exists but cannot be read as a file
    fs::remove(users);
    fs::create_directory(users);
    writeFile((fs::path(users) / "marker").string(), "keep me");
    CHECK_FALSE(AuthManager::saveProgress(50, 2, 50));
    CHECK_FALSE(AuthManager::registerUser("driver2", "pw"));
    CHECK(fs::is_directory(users));
    CHECK(readFile((fs::path(users) / "marker").string()) == "keep me");
}

TEST_CASE_FIXTURE(AuthFixture, "a users file deleted mid-session is recreated with the current player") {
    REQUIRE(AuthManager::registerUser("driver1", "pw"));
    REQUIRE(AuthManager::loginUser("driver1", "pw"));
    fs::remove(users);
    REQUIRE(AuthManager::saveProgress(60, 4, 60));
    auto f = fields(lineFor(users, "driver1"));
    REQUIRE(f.size() == 11);
    CHECK(f[2] == "60");
    AuthManager::logout();
    CHECK(AuthManager::loginUser("driver1", "pw"));
}

TEST_CASE_FIXTURE(AuthFixture, "nothing is saved while logged out") {
    CHECK_FALSE(AuthManager::saveProgress(100, 5, 100));
    CHECK_FALSE(fs::exists(users));
}

TEST_CASE("SafeFile::readLines reports missing files and strips CRLF") {
    TempDir dir;
    std::vector<std::string> lines;
    CHECK(SafeFile::readLines(dir.file("none.txt"), lines) == SafeFile::ReadResult::Missing);
    writeFile(dir.file("crlf.txt"), "a 1\r\n\r\nb 2\r\n");
    CHECK(SafeFile::readLines(dir.file("crlf.txt"), lines) == SafeFile::ReadResult::Ok);
    CHECK(lines == std::vector<std::string>{"a 1", "b 2"});
}

TEST_CASE("UserProfile clamps and bookkeeping") {
    UserProfile u("p", "h");
    u.addEarnings(100);
    u.addEarnings(-50);            // ignored
    CHECK(u.getTotalEarnings() == 100);
    u.spendEarnings(250);          // never below zero
    CHECK(u.getTotalEarnings() == 0);
    u.updateUnlockedMission(3);
    u.updateUnlockedMission(2);    // never goes down
    CHECK(u.getUnlockedMission() == 3);
    u.updateHighestScore(80);
    u.updateHighestScore(10);
    CHECK(u.getHighestScore() == 80);
    u.setSpeedUpgrade(9);  CHECK(u.getSpeedUpgrade() == 3);
    u.setFuelUpgrade(-1);  CHECK(u.getFuelUpgrade() == 0);
    u.setArmorUpgrade(2);  CHECK(u.getArmorUpgrade() == 2);
    u.setTurboUpgrade(7);  CHECK(u.getTurboUpgrade() == 1);
    u.setPaintIndex(10);   CHECK(u.getPaintIndex() == 4);
}

TEST_CASE_FIXTURE(AuthFixture, "a special ride pays and keeps its best stars, but leaves the story alone") {
    REQUIRE(AuthManager::registerUser("driver1", "pw"));
    REQUIRE(AuthManager::loginUser("driver1", "pw"));
    REQUIRE(AuthManager::saveProgress(415, 6, 415));
    UserProfile& u = AuthManager::getCurrentUser();
    CHECK(u.getAllStars() == 0);

    REQUIRE(AuthManager::saveSpecialRide(SpecialRide::Rain, 2, 170));
    REQUIRE(AuthManager::saveSpecialRide(SpecialRide::Vip, 3, 300));
    REQUIRE(AuthManager::saveSpecialRide(SpecialRide::Rain, 1, 140));    // worse than before
    REQUIRE(AuthManager::saveSpecialRide(SpecialRide::Exam, 1, 110));
    CHECK(u.getTotalEarnings() == 415 + 170 + 300 + 140 + 110);
    CHECK(u.getHighestScore() == 415);
    CHECK(u.getUnlockedMission() == 6);

    AuthManager::logout();
    CHECK_FALSE(AuthManager::saveSpecialRide(SpecialRide::Tea, 3, 160));
    REQUIRE(AuthManager::loginUser("driver1", "pw"));
    const int stars[SpecialRideCount] = {1, 0, 2, 0, 0, 3};
    for (int i = 0; i < SpecialRideCount; ++i) CHECK(AuthManager::getCurrentUser().getStars((SpecialRide)i) == stars[i]);
    CHECK(AuthManager::getCurrentUser().getAllStars() == 6);
    CHECK(fields(lineFor(users, "driver1")).back() == std::to_string(1 + 2 * 16 + 3 * 1024));
}

TEST_CASE_FIXTURE(AuthFixture, "stars that can't be real are not read") {
    for (const char* stars : {" 4096", " -3", " many", ""}) {
        writeFile(users, "driver1 " + Password::hash("pw") + " 10 6 50 0 0 0 0 0" + stars + "\n");
        REQUIRE(AuthManager::loginUser("driver1", "pw"));
        CHECK(AuthManager::getCurrentUser().getAllStars() == 0);
        CHECK(AuthManager::getCurrentUser().getPaintIndex() == 0);
        CHECK(AuthManager::getCurrentUser().hasSpecials());
    }
}
