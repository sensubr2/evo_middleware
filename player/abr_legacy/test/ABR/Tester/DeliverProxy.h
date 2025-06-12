#ifndef DELIVERPROXY_H
#define DELIVERPROXY_H

#include "ABR.h"

class DeliverProxy {
public:
    virtual ~DeliverProxy() {}
    virtual void handleData(ABR_SESSION session, const char* const data, const unsigned long dataLength) = 0;
    virtual void handlePes(ABR_SESSION session, const ABR_PES *const pes) = 0;
};

#endif
