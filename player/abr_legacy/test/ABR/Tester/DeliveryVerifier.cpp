#include "DeliveryVerifier.h"
#include "UserCallLogger.h"

#include <cassert>

DeliveryVerifier::~DeliveryVerifier() {
    abr::porting::mutex::scoped_lock lock(m_bufferMutex);
    // Buffer should be empty on shutdown.
    assert(m_receiveBuffer.size() - m_receiveBufferConsumed == 0);
}

ABR_DOWNLOAD_STATUS DeliveryVerifier::handleAbrDownloadCyclicObject(ABR_HTTP_HANDLE             downloadHandle,
                                                                    const char * const          objectURI,
                                                                    ABR_CIRCULAR_BUFFER_ENTRY * objectData,
                                                                    ABR_DOWNLOAD_STATUS         lastReturnValue
#ifdef ABR_BYTE_RANGE_SUPPORTED
                                                                    , const abr_uint64_t *byteRangeOffset,
                                                                    const abr_uint64_t *byteRangeLength
#endif
                                                                    )
{

    if (lastReturnValue == ABR_DOWNLOAD_COMPLETE) {
        copyBuffer(objectData);
    }

    return lastReturnValue;
}

ABR_DOWNLOAD_STATUS DeliveryVerifier::handleAbrContinueDownloadCyclicObject(ABR_HTTP_HANDLE downloadHandme, const int timeoutMs, const unsigned long maximumTransferAmount, ABR_CIRCULAR_BUFFER_ENTRY *objectData, ABR_DOWNLOAD_OBJECT_SIZE *totalObjectSize, ABR_DOWNLOAD_STATUS lastReturnValue) {
    if (lastReturnValue == ABR_DOWNLOAD_COMPLETE) {
        copyBuffer(objectData);
    }
    return lastReturnValue;
}

void DeliveryVerifier::copyBuffer(ABR_CIRCULAR_BUFFER_ENTRY *objectData) {
    abr::porting::mutex::scoped_lock lock(m_bufferMutex);
    for (size_t count = m_receiveBufferConsumed; count < m_receiveBuffer.size(); ++count) {
        m_receiveBuffer[count - m_receiveBufferConsumed] = m_receiveBuffer[count];
    }
    int currOffset = m_receiveBuffer.size() - m_receiveBufferConsumed;
    m_receiveBuffer.resize(m_receiveBuffer.size() - m_receiveBufferConsumed + objectData->buff_length + objectData->buff_aux_length);
    m_receiveBufferConsumed = 0;

    // Copy the primary buffer.
    for (size_t count = 0; count < objectData->buff_length; ++count) {
        m_receiveBuffer[currOffset++] = *(objectData->p_buff + count);
    }

    // Copy the aux buffer.
    for (size_t count = 0; count < objectData->buff_aux_length; ++count) {
        m_receiveBuffer[currOffset++] = *(objectData->p_buff_aux + count);
    }

}

bool DeliveryVerifier::handleAbrFreeCyclicObjectData(ABR_SESSION session, ABR_CIRCULAR_BUFFER_ENTRY  *circular_buffer_entry) {
    // No needs.
    return true;
}

void DeliveryVerifier::handleData(ABR_SESSION session, const char* const data, const unsigned long dataLength) {
    abr::porting::mutex::scoped_lock lock(m_bufferMutex);
    for (size_t count = 0; count < dataLength; ++count) {
        if (m_bytesHandled % 188 == 1) {
            // Special handling for PMT update priority hack added for pcshow.
            assert(
                *(data + count) == *(&m_receiveBuffer.front() + count + m_receiveBufferConsumed) ||
                *reinterpret_cast<const unsigned char*>(data + count) == (*reinterpret_cast<const unsigned char*>(&m_receiveBuffer.front() + count + m_receiveBufferConsumed) | 0x20));
        } else if (m_bytesHandled % 188 == 5) {
            // Special handling for discontinuity bit.
            assert(
                *(data + count) == *(&m_receiveBuffer.front() + count + m_receiveBufferConsumed) ||
                *reinterpret_cast<const unsigned char*>(data + count) == (*reinterpret_cast<const unsigned char*>(&m_receiveBuffer.front() + count + m_receiveBufferConsumed) | 0x80));
        } else {
            assert(*(data + count) == *(&m_receiveBuffer.front() + count + m_receiveBufferConsumed));
        }
        ++m_bytesHandled;
    }
    m_receiveBufferConsumed += dataLength;
}
