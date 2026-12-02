// Bottle binary wire format: Bottle::fromBinary and Bottle::read over a binary connection.
#include "common.h"
#include <yarp/os/Bottle.h>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    yarp_fuzz_init();
    {
        yarp::os::Bottle b;
        b.fromBinary(reinterpret_cast<const char*>(data), size);
        std::string s = b.toString();
        size_t n = 0;
        const char* bin = b.toBinary(&n);
        (void)bin;
        yarp::os::Bottle c(b);
        for (size_t i = 0; i < c.size(); i++) {
            (void)c.get(i).toString();
        }
        yarp::os::Bottle d(s);
        (void)d.toString();
    }
    {
        EofInputStream in;
        in.add(std::string(reinterpret_cast<const char*>(data), size));
        yarp::os::impl::StreamConnectionReader r;
        r.reset(in, nullptr, yarp::os::Route(), size, false);
        yarp::os::Bottle b;
        if (b.read(r)) {
            (void)b.toString();
        }
    }
    return 0;
}
