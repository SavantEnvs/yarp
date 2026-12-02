// yarplogger saved-log loader: LoggerEngine::load_all_logs_from_file, then save round-trip.
// A fresh LoggerEngine per input (never started, so no port is opened).
#include "common.h"
#include <yarp/logger/YarpLogger.h>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    yarp_fuzz_init();
    std::string path = yarp_fuzz_tmpfile(data, size, ".log");
    {
        yarp::yarpLogger::LoggerEngine e("/fuzzlogger");
        if (e.load_all_logs_from_file(path)) {
            std::list<yarp::yarpLogger::LogEntryInfo> infos;
            e.get_infos(infos);
            std::list<yarp::yarpLogger::MessageEntry> msgs;
            e.get_messages(msgs);
            e.save_all_logs_to_file(path);
        }
    }
    unlink(path.c_str());
    return 0;
}
