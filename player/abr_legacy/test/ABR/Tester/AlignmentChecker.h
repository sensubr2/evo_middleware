#ifndef ALIGNMENTCHECKER_H
#define ALIGNMENTCHECKER_H

#include "DeliverProxy.h"
#include "Primitive.h"
#include "ReceiveProxy.h"

class AlignmentChecker : public DeliverProxy {
public:
    virtual void handleData(ABR_SESSION session, const char* const data, const unsigned long dataLength);
};

#endif
