// yarp::os::impl::NameServer::apply: the YARP2 name-server text protocol ("NAME_SERVER register
// /p ...", "NAME_SERVER query /p", "bot", "route", ...), as received from any network peer.
// Each input line is one request, applied in order to a fresh NameServer (state lives only in
// that object, so nothing carries over between inputs). The requests are answered in memory;
// no command opens a socket.
#include "common.h"
#include <yarp/os/Contact.h>
#include <yarp/os/impl/NameServer.h>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    yarp_fuzz_init();
    std::string s(reinterpret_cast<const char*>(data), size);
    yarp::os::impl::NameServer ns;
    yarp::os::Contact remote("/fuzzpeer", "tcp", "127.0.0.1", 10002);
    size_t start = 0;
    while (start <= s.size()) {
        size_t nl = s.find('\n', start);
        if (nl == std::string::npos) nl = s.size();
        std::string line = s.substr(start, nl - start);
        if (!line.empty()) {
            (void)ns.apply(line, remote);
        }
        start = nl + 1;
    }
    return 0;
}
