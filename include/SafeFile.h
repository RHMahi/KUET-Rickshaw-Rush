#ifndef SAFE_FILE_H
#define SAFE_FILE_H

#include <string>
#include <vector>

namespace KUET {
namespace SafeFile {

    enum class ReadResult {
        Ok,       // file read completely
        Missing,  // file does not exist yet (not an error)
        Error     // file exists but could not be read: callers must not overwrite it
    };

    // Reads every non-empty line (a trailing '\r' is removed).
    ReadResult readLines(const std::string& path, std::vector<std::string>& lines);

    // Replaces `path` with `contents` so that a crash or a failed write can
    // never leave it empty or half-written: the data goes to "<path>.tmp",
    // is flushed to disk, the previous file is copied to "<path>.bak", and the
    // temporary file is then renamed over the original in one step.
    // Returns false (leaving the original untouched) if anything fails.
    bool writeAtomically(const std::string& path, const std::string& contents);

} // namespace SafeFile
} // namespace KUET

#endif
