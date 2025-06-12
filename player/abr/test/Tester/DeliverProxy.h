#ifndef DELIVERPROXY_H
#define DELIVERPROXY_H

#include "ABR.h"

class DeliverProxy {
public:
    virtual ~DeliverProxy() {}
#ifdef ABR_USE_STREAM_FLAGS
    virtual void handleData(ABR_SESSION session, const char *const data, const unsigned long dataLength, const unsigned int streamFlags) = 0;
    virtual void handlePes(ABR_SESSION session, const ABR_PES *const pes, const unsigned int streamFlags) = 0;
#else
    virtual void handleData(ABR_SESSION session, const char *const data, const unsigned long dataLength) = 0;
    virtual void handlePes(ABR_SESSION session, const ABR_PES *const pes) = 0;
#endif
    virtual void handleStartOfChunk(ABR_SESSION s, const ABR_CHUNK_INFO *const chunkInfo) {}
    virtual void handleEndOfChunk(ABR_SESSION s) {}
};

#endif
