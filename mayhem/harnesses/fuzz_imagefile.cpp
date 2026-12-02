// Image file readers: yarp::sig::file::read (PPM/PGM/numeric) for each pixel type.
#include "common.h"
#include <yarp/sig/Image.h>
#include <yarp/sig/ImageFile.h>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    yarp_fuzz_init();
    if (size < 1) return -1;
    static const char* sfx[] = {".ppm", ".pgm", ".txt", ".ppm"};
    std::string path = yarp_fuzz_tmpfile(data + 1, size - 1, sfx[data[0] % 4]);
    using namespace yarp::sig;
    switch ((data[0] >> 2) % 5) {
    case 0: { ImageOf<PixelRgb> i; file::read(i, path); break; }
    case 1: { ImageOf<PixelMono> i; file::read(i, path); break; }
    case 2: { ImageOf<PixelFloat> i; file::read(i, path, file::FORMAT_NUMERIC); break; }
    case 3: { ImageOf<PixelBgr> i; file::read(i, path); break; }
    default: { ImageOf<PixelRgba> i; file::read(i, path); break; }
    }
    unlink(path.c_str());
    return 0;
}
