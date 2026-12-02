// yarp::conf::string::split (char and string separators) and join.
// Byte 0: separator char; byte 1: length (0..3) of the separator string that follows.
// split() builds a std::regex from "\\" + separator, so a separator must be a character whose
// escaped form is a literal (punctuation); alphanumerics would turn into classes/backrefs such as
// "\\d" or "\\1" (a caller contract, not a parser bug). Separator bytes are mapped onto that set.
#include <yarp/conf/string.h>
#include <cstdint>
#include <string>
#include <vector>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (size < 2) return -1;
    static const char punct[] = ",;:|/.-_+*?=!#&%@~^$()[]{}<> \\\"'";
    auto pick = [](uint8_t b) { return punct[b % (sizeof(punct) - 1)]; };
    char sepc = pick(data[0]);
    size_t sl = data[1] % 4;
    if (size < 2 + sl) return -1;
    std::string seps;
    for (size_t i = 0; i < sl; i++) seps += pick(data[2 + i]);
    std::string s(reinterpret_cast<const char*>(data) + 2 + sl, size - 2 - sl);
    auto v1 = yarp::conf::string::split(s, sepc);
    (void)yarp::conf::string::join(v1.begin(), v1.end(), std::string(1, sepc));
    if (!seps.empty()) {
        auto v2 = yarp::conf::string::split(s, seps);
        (void)yarp::conf::string::join(v2.begin(), v2.end(), seps);
    }
    return 0;
}
