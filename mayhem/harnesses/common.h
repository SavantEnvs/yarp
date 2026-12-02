// Shared helpers for the YARP fuzz harnesses (mayhem/harnesses).
#pragma once
#include <yarp/os/Log.h>
#include <yarp/os/Network.h>
#include <yarp/os/Route.h>
#include <yarp/os/StringInputStream.h>
#include <yarp/os/impl/StreamConnectionReader.h>
#include <algorithm>
#include <cstring>
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <string>
#include <unistd.h>

// An in-memory InputStream that behaves like a peer that sent `data` and closed the socket:
// read() returns -1 at end of data. (yarp::os::StringInputStream returns 0 forever at the end,
// which makes InputStream::readFull spin: a harness artifact, not a YARP behaviour.)
class EofInputStream : public yarp::os::InputStream
{
public:
    void add(const std::string& s) { data += s; }
    yarp::conf::ssize_t read(yarp::os::Bytes& b) override
    {
        if (at >= data.size()) return -1;
        size_t n = std::min(b.length(), data.size() - at);
        memcpy(b.get(), data.data() + at, n);
        at += n;
        return (yarp::conf::ssize_t)n;
    }
    void close() override {}
    bool isOk() const override { return true; }
private:
    std::string data;
    size_t at = 0;
};

// YARP's print callback: every message is dropped (speed) except FatalType. yFatal/yCAssert
// log at FatalType and then call std::exit(-1), which libFuzzer reports as an uncategorized
// "fuzz target exited"; aborting here turns that into a real crash with the failing frame on
// the stack (docs: lift exit() on a failed assert to abort()).
static void yarp_fuzz_print(yarp::os::Log::LogType t, const char* msg, const char* file,
                            const unsigned int line, const char*, double, double, double,
                            const char* comp, const char*)
{
    if (t == yarp::os::Log::FatalType) {
        fprintf(stderr, "YARP FATAL [%s] %s:%u: %s\n", comp ? comp : "", file ? file : "", line,
                msg ? msg : "");
        abort();
    }
}

// One-time, read-only setup: YARP's clock/logging must be initialised once per process
// (no network, no name server). Logging below ERROR is dropped for speed; inputs cannot change it.
static inline void yarp_fuzz_init()
{
    static bool done = false;
    if (!done) {
        done = true;
        setenv("YARP_QUIET", "1", 1);
        yarp::os::NetworkBase::initMinimum(yarp::os::YARP_CLOCK_SYSTEM);
        yarp::os::NetworkBase::setLocalMode(true);
        yarp::os::Log::setPrintCallback(yarp_fuzz_print);
    }
}

// Writes the input to a fresh temp file under $TMPDIR with the given suffix; returns its path.
static inline std::string yarp_fuzz_tmpfile(const uint8_t* data, size_t size, const char* suffix)
{
    const char* t = getenv("TMPDIR");
    std::string tmpl = std::string(t && *t ? t : "/tmp") + "/yarpfuzzXXXXXX" + suffix;
    int fd = mkstemps(&tmpl[0], (int)std::string(suffix).size());
    if (fd < 0) { abort(); }
    size_t off = 0;
    while (off < size) {
        ssize_t w = write(fd, data + off, size - off);
        if (w <= 0) { abort(); }
        off += (size_t)w;
    }
    close(fd);
    return tmpl;
}
