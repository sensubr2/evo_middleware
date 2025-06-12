#ifndef DUMMYDOWNLOADCALLBACK_H
#define DUMMYDOWNLOADCALLBACK_H

#include "ConsumerCallback.h"

namespace abr {

struct DummyDownloadCallback : HttpDownloadCallback {
public:

    virtual void freeCyclicObjectData(ABR_CIRCULAR_BUFFER_ENTRY  *circular_buffer_entry) {}
};

} // namespace abr

#endif // #ifndef DUMMYDOWNLOADCALLBACK_H
