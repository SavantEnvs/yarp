// Portable::read of the other yarp::sig types: Sound, Vector, VectorOf<int>, Matrix,
// PointCloud<XYZ_RGBA>, LayeredImage. The first byte picks the type and text/binary mode.
#include "common.h"
#include <yarp/sig/Sound.h>
#include <yarp/sig/Vector.h>
#include <yarp/sig/Matrix.h>
#include <yarp/sig/PointCloud.h>
#include <yarp/sig/LayeredImage.h>

template <class T>
static void rd(yarp::os::ConnectionReader& r)
{
    T obj;
    if (obj.read(r)) {
        (void)obj.toString();
    }
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    yarp_fuzz_init();
    if (size < 1) return -1;
    bool text = data[0] & 0x80;
    std::string s(reinterpret_cast<const char*>(data) + 1, size - 1);
    EofInputStream in;
    in.add(s);
    yarp::os::impl::StreamConnectionReader r;
    r.reset(in, nullptr, yarp::os::Route(), s.size(), text);
    switch ((data[0] & 0x7f) % 6) {
    case 0: { yarp::sig::Sound snd; if (snd.read(r)) { (void)snd.getSamples(); (void)snd.getChannels(); (void)snd.toString(); } break; }
    case 1: rd<yarp::sig::Vector>(r); break;
    case 2: rd<yarp::sig::VectorOf<int>>(r); break;
    case 3: rd<yarp::sig::Matrix>(r); break;
    case 4: { yarp::sig::PointCloud<yarp::sig::DataXYZRGBA> pc; if (pc.read(r)) { (void)pc.size(); (void)pc.toString(); } break; }
    default: { yarp::sig::LayeredImage li; if (li.read(r)) { (void)li.toString(); } break; }
    }
    return 0;
}
