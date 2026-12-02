// yarpmanager BinaryExpParser: the boolean dependency expressions ("a & (b | ~c)") read from a
// module's <dependencies> in an application file; parse, then the truth table it builds.
#include "common.h"
#include <yarp/manager/binexparser.h>
#include <yarp/manager/utility.h>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    yarp_fuzz_init();
    yarp::manager::ErrorLogger::Instance()->clear();
    std::string s(reinterpret_cast<const char*>(data), size);
    {
        yarp::manager::BinaryExpParser p;
        if (p.parse(s)) {
            (void)p.getOperands();
            (void)p.getTruthTable();
        }
    }
    yarp::manager::ErrorLogger::Instance()->clear();
    return 0;
}
