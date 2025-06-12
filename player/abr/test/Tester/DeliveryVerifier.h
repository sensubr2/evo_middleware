#ifndef DELIVERYVERIFIER_H
#define DELIVERYVERIFIER_H

#include "DeliverProxy.h"
#include "Primitive.h"
#include "AbrCommon.h"

#include <vector>

class DeliveryVerifier : public DeliverProxy {
public:
    virtual ~DeliveryVerifier();
    virtual void handleData(ABR_SESSION session, const char* const data, const unsigned long dataLength);
private:
    void copyBuffer(ABR_CIRCULAR_BUFFER_ENTRY *objectData);
    abr::porting::mutex m_bufferMutex;
    std::vector<char> m_receiveBuffer;
    Primitive<int> m_bytesHandled;
    Primitive<int> m_receiveBufferConsumed;
};

#endif

