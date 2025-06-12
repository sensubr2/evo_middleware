#ifndef DELIVERYVERIFIER_H
#define DELIVERYVERIFIER_H

#include "DeliverProxy.h"
#include "Primitive.h"
#include "ReceiveProxy.h"

#include <vector>

class DeliveryVerifier : public ReceiveProxy, public DeliverProxy {
public:
    virtual ~DeliveryVerifier();
#ifdef ABR_BYTE_RANGE_SUPPORTED 
    virtual ABR_DOWNLOAD_STATUS handleAbrDownloadCyclicObject(ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, ABR_CIRCULAR_BUFFER_ENTRY *objectData, ABR_DOWNLOAD_STATUS lastReturnValue, const abr_uint64_t *byteRangeOffset, const abr_uint64_t *byteRangeLength);
#else
    virtual ABR_DOWNLOAD_STATUS handleAbrDownloadCyclicObject(ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, ABR_CIRCULAR_BUFFER_ENTRY *objectData, ABR_DOWNLOAD_STATUS lastReturnValue);
#endif
    virtual ABR_DOWNLOAD_STATUS handleAbrContinueDownloadCyclicObject(ABR_HTTP_HANDLE downloadHandme, const int timeoutMs, const unsigned long maximumTransferAmount, ABR_CIRCULAR_BUFFER_ENTRY *objectData, ABR_DOWNLOAD_OBJECT_SIZE *totalObjectSize, ABR_DOWNLOAD_STATUS lastReturnValue);
    virtual bool handleAbrFreeCyclicObjectData(ABR_SESSION session, ABR_CIRCULAR_BUFFER_ENTRY  *circular_buffer_entry);
    virtual void handleData(ABR_SESSION session, const char* const data, const unsigned long dataLength);
private:
    void copyBuffer(ABR_CIRCULAR_BUFFER_ENTRY *objectData);
    abr::porting::mutex m_bufferMutex;
    std::vector<char> m_receiveBuffer;
    Primitive<int> m_bytesHandled;
    Primitive<int> m_receiveBufferConsumed;
};

#endif

