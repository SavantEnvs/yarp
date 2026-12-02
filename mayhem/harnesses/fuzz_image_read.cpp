// yarp::sig image wire format: FlexImage / ImageOf<PixelRgb>::read from a connection, then
// pixel-type conversion (copy).
#include "common.h"
#include <yarp/sig/Image.h>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    yarp_fuzz_init();
    if (size < 1) return -1;
    bool text = data[0] & 1;
    bool flex = data[0] & 2;
    std::string s(reinterpret_cast<const char*>(data) + 1, size - 1);
    EofInputStream in;
    in.add(s);
    yarp::os::impl::StreamConnectionReader r;
    r.reset(in, nullptr, yarp::os::Route(), s.size(), text);
    if (flex) {
        yarp::sig::FlexImage img;
        if (img.read(r)) {
            yarp::sig::ImageOf<yarp::sig::PixelRgb> rgb;
            rgb.copy(img);
            yarp::sig::ImageOf<yarp::sig::PixelMono> mono;
            mono.copy(img);
        }
    } else {
        yarp::sig::ImageOf<yarp::sig::PixelRgb> img;
        if (img.read(r)) {
            yarp::sig::ImageOf<yarp::sig::PixelFloat> f;
            f.copy(img);
        }
    }
    return 0;
}
