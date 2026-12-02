// WAV reader: yarp::sig::file::read(Sound&, "x.wav") (dispatch is by extension).
#include "common.h"
#include <yarp/sig/Sound.h>
#include <yarp/sig/SoundFile.h>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    yarp_fuzz_init();
    std::string path = yarp_fuzz_tmpfile(data, size, ".wav");
    yarp::sig::Sound s;
    if (yarp::sig::file::read(s, path.c_str())) {
        (void)s.getSamples(); (void)s.getChannels(); (void)s.getFrequency();
        if (s.getSamples() > 0 && s.getChannels() > 0) (void)s.get(0, 0);
    }
    unlink(path.c_str());
    return 0;
}
