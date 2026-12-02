// robotinterface XML description: XMLReader::getRobotFromString (no devices are opened).
#include "common.h"
#include <yarp/robotinterface/XMLReader.h>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    yarp_fuzz_init();
    std::string s(reinterpret_cast<const char*>(data), size);
    yarp::robotinterface::XMLReader x;
    x.setVerbose(false);
    yarp::robotinterface::XMLReaderResult res = x.getRobotFromString(s);
    if (res.parsingIsSuccessful) {
        const yarp::robotinterface::Robot& r = res.robot;
        (void)r.name(); (void)r.portprefix();
        for (const auto& d : r.devices()) {
            (void)d.name(); (void)d.type();
            for (const auto& p : d.params()) { (void)p.name(); (void)p.value(); }
            for (const auto& a : d.actions()) { (void)a.level(); (void)a.params().size(); }
        }
        for (const auto& p : r.params()) { (void)p.name(); (void)p.value(); }
    }
    return 0;
}
