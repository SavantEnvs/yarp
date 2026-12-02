// Property parsers: INI config (fromConfig), command line (fromArguments), URL query
// (fromQuery), and the Bottle-list form (fromString). The first byte picks the mode.
// Run in an empty cwd: [include] directives resolve relative paths.
#include "common.h"
#include <yarp/os/Property.h>
#include <yarp/os/Bottle.h>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    yarp_fuzz_init();
    if (size < 1) return -1;
    std::string s(reinterpret_cast<const char*>(data) + 1, size - 1);
    yarp::os::Property p;
    switch (data[0] % 4) {
    case 0: p.fromConfig(s.c_str()); break;
    case 1: p.fromArguments(s.c_str()); break;
    case 2: p.fromQuery(s.c_str()); break;
    default: p.fromString(s); break;
    }
    std::string t = p.toString();
    yarp::os::Bottle b(t);
    for (size_t i = 0; i < b.size(); i++) {
        yarp::os::Bottle* l = b.get(i).asList();
        if (l && l->size() > 0) {
            (void)p.findGroup(l->get(0).asString()).toString();
            (void)p.find(l->get(0).asString()).toString();
        }
    }
    yarp::os::Property q(t.c_str());
    (void)q.toString();
    return 0;
}
