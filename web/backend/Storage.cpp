// Web build: files live in memory, so there is no disk to flush. Emscripten's
// own fsync() pauses the whole program, which the save code isn't built for.
// index.html copies users.txt to the browser's storage.
extern "C" int fsync(int)
{
    return 0;
}
