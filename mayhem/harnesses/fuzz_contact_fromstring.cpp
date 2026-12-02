// yarp::os::Contact::fromString: the "carrier:/host:port/name" contact text that name-server
// replies and port addresses arrive as, then the round-trip through toString/toURI.
#include "common.h"
#include <yarp/os/Contact.h>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    yarp_fuzz_init();
    std::string s(reinterpret_cast<const char*>(data), size);
    yarp::os::Contact c = yarp::os::Contact::fromString(s);
    (void)c.toString();
    (void)c.toURI(true);
    (void)c.toURI(false);
    (void)c.isValid();
    yarp::os::Contact again = yarp::os::Contact::fromString(c.toString());
    (void)again.toString();
    return 0;
}
