// Bottle text format: Bottle(string), Value::fromString, text-mode Bottle::read.
#include "common.h"
#include <yarp/os/Bottle.h>
#include <yarp/os/Value.h>

static void walk(const yarp::os::Bottle& b, int depth)
{
    if (depth > 64) return;
    for (size_t i = 0; i < b.size(); i++) {
        const yarp::os::Value& v = b.get(i);
        (void)v.asInt32(); (void)v.asFloat64(); (void)v.asString(); (void)v.asVocab32();
        if (v.isList()) walk(*v.asList(), depth + 1);
        if (v.isBlob()) { (void)v.asBlob(); (void)v.asBlobLength(); }
    }
    (void)b.find("a").toString();
    (void)b.findGroup("g").toString();
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    yarp_fuzz_init();
    std::string s(reinterpret_cast<const char*>(data), size);
    {
        yarp::os::Bottle b(s);
        walk(b, 0);
        std::string t = b.toString();
        size_t n = 0;
        (void)b.toBinary(&n);
        yarp::os::Bottle again(t);
        (void)again.toString();
    }
    {
        yarp::os::Value v;
        v.fromString(s.c_str());
        (void)v.toString();
    }
    {
        EofInputStream in;
        in.add(s);
        yarp::os::impl::StreamConnectionReader r;
        r.reset(in, nullptr, yarp::os::Route(), size, true);
        yarp::os::Bottle b;
        if (b.read(r)) walk(b, 0);
    }
    return 0;
}
