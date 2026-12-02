// yarpmanager description files: the XML loaders a user's application, module, resource and
// cluster files go through (XmlAppLoader, XmlModLoader, XmlResLoader, XmlClusterLoader).
// Byte 0 picks the loader; the rest is the .xml file. ErrorLogger is a process-wide singleton
// that the loaders append to, so it is cleared before every input.
#include "common.h"
#include <yarp/manager/application.h>
#include <yarp/manager/module.h>
#include <yarp/manager/resource.h>
#include <yarp/manager/utility.h>
#include <yarp/manager/xmlapploader.h>
#include <yarp/manager/xmlclusterloader.h>
#include <yarp/manager/xmlmodloader.h>
#include <yarp/manager/xmlresloader.h>

using namespace yarp::manager;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    yarp_fuzz_init();
    if (size < 1) return -1;
    ErrorLogger::Instance()->clear();
    std::string path = yarp_fuzz_tmpfile(data + 1, size - 1, ".xml");
    switch (data[0] & 3) {
    case 0: {
        XmlAppLoader l(path.c_str());
        if (l.init()) {
            while (Application* a = l.getNextApplication()) {
                (void)a->getName();
                (void)a->imoduleCount();
                (void)a->connectionCount();
                (void)a->resourcesCount();
                (void)a->iapplicationCount();
            }
            l.fini();
        }
        break;
    }
    case 1: {
        XmlModLoader l(path.c_str());
        if (l.init()) {
            while (Module* m = l.getNextModule()) {
                (void)m->getName();
                (void)m->argumentCount();
                (void)m->outputCount();
                (void)m->inputCount();
            }
            l.fini();
        }
        break;
    }
    case 2: {
        XmlResLoader l(path.c_str());
        if (l.init()) {
            while (GenericResource* r = l.getNextResource()) {
                (void)r->getName();
            }
            l.fini();
        }
        break;
    }
    default: {
        XmlClusterLoader l(path);
        Cluster c;
        (void)l.parseXmlFile(c);
        break;
    }
    }
    ErrorLogger::Instance()->clear();
    unlink(path.c_str());
    return 0;
}
