// Envelope-style os portables read off a connection: Stamp (then update(), the sequence
// counter path) and StampWithFrame. The first byte picks text/binary mode.
#include "common.h"
#include <yarp/os/Stamp.h>
#include <yarp/os/StampWithFrame.h>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    yarp_fuzz_init();
    if (size < 1) return -1;
    bool text = data[0] & 1;
    std::string s(reinterpret_cast<const char*>(data) + 1, size - 1);
    {
        EofInputStream in;
        in.add(s);
        yarp::os::impl::StreamConnectionReader r;
        r.reset(in, nullptr, yarp::os::Route(), s.size(), text);
        yarp::os::Stamp st;
        if (st.read(r)) {
            st.update();
            st.update(st.getTime());
            (void)st.getCount();
        }
    }
    {
        EofInputStream in;
        in.add(s);
        yarp::os::impl::StreamConnectionReader r;
        r.reset(in, nullptr, yarp::os::Route(), s.size(), text);
        yarp::os::StampWithFrame sf;
        if (sf.read(r)) {
            (void)sf.frameId();
            sf.update();
        }
    }
    return 0;
}
