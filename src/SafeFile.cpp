#include "../include/SafeFile.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <system_error>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <io.h>
#else
#include <unistd.h>
#endif

namespace fs = std::filesystem;

namespace KUET {
namespace SafeFile {

    namespace {
        bool flushToDisk(std::FILE* f) {
            if (std::fflush(f) != 0) return false;
#ifdef _WIN32
            return _commit(_fileno(f)) == 0;
#else
            return fsync(fileno(f)) == 0;
#endif
        }

        bool replaceFile(const fs::path& from, const fs::path& to) {
#ifdef _WIN32
            return MoveFileExW(from.c_str(), to.c_str(),
                               MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
            return std::rename(from.c_str(), to.c_str()) == 0;
#endif
        }
    }

    ReadResult readLines(const std::string& path, std::vector<std::string>& lines) {
        lines.clear();
        std::error_code ec;
        bool exists = fs::exists(fs::path(path), ec);
        if (ec) return ReadResult::Error;
        if (!exists) return ReadResult::Missing;
        if (!fs::is_regular_file(fs::path(path), ec) || ec) return ReadResult::Error;

        std::ifstream in(path, std::ios::binary);
        if (!in) return ReadResult::Error;
        std::string line;
        while (std::getline(in, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (!line.empty()) lines.push_back(line);
        }
        if (in.bad()) {
            lines.clear();
            return ReadResult::Error;
        }
        return ReadResult::Ok;
    }

    bool writeAtomically(const std::string& path, const std::string& contents) {
        const fs::path target(path);
        const fs::path tmp(path + ".tmp");
        const fs::path bak(path + ".bak");
        std::error_code ec;

#ifdef _WIN32
        std::FILE* f = _wfopen(tmp.c_str(), L"wb");
#else
        std::FILE* f = std::fopen(tmp.c_str(), "wb");
#endif
        if (!f) return false;
        bool ok = std::fwrite(contents.data(), 1, contents.size(), f) == contents.size();
        ok = flushToDisk(f) && ok;
        ok = (std::fclose(f) == 0) && ok;
        if (!ok) {
            fs::remove(tmp, ec);
            return false;
        }

        // Keep the previous version as a backup (best effort)
        if (fs::exists(target, ec)) {
            fs::copy_file(target, bak, fs::copy_options::overwrite_existing, ec);
            if (ec) std::cerr << "[SAVE] Warning: could not update backup " << bak.string() << "\n";
        }

        if (!replaceFile(tmp, target)) {
            fs::remove(tmp, ec);
            return false;
        }
        return true;
    }

} // namespace SafeFile
} // namespace KUET
