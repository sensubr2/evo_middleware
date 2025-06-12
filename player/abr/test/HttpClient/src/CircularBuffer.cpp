/*
 * Copyright (c) 2012: NDS Limited
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in NDS Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with NDS Limited. Use of this material without an express
 * licence from NDS Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */

#include "CircularBuffer.h"

namespace abr {

CircularBuffer::CircularBuffer(const size_t memoryPoolSize)
    : m_bufferSize(memoryPoolSize)
    , m_allocationStep(752) // divisisble by 16 (for decryption) & 188 (for segmentation)
    , m_currentDownloadStartPoint(0)
    , m_currentDownloadExpectedSize(0)
    , m_badAllocationCount(0)
    , m_currentDownloadPadding(0)
{
    // Allocate some memory for this buffer
    m_pBuffer = new char[m_bufferSize];

    m_idStr = porting::string("CB[") + porting::lexical_cast<porting::string>(static_cast<void*>(m_pBuffer)) + porting::string("]");

    // Initialise the allocations list with a start point
    m_allocations.push_back(0);
    
    LOG_MILESTONE("Created " + m_idStr);
}

CircularBuffer::~CircularBuffer() {
    LOG_MILESTONE("Destroying " + m_idStr);
    delete []m_pBuffer;
    if(m_badAllocationCount > 0) {
        LOG_ERROR(m_idStr + " There were " + porting::lexical_cast<porting::string>(m_badAllocationCount) + " bad allocations made with this circular buffer object");
    }
}

int CircularBuffer::getBadAllocationCount(const bool resetCount) {
    int ret = m_badAllocationCount;
    if(resetCount) {
        m_badAllocationCount = 0;
    }
    return ret;
}

ABR_DOWNLOAD_OBJECT_SIZE CircularBuffer::getCurrentDownloadExpectedSize() {
    return m_currentDownloadExpectedSize;
}

void CircularBuffer::setCurrentDownloadExpectedSize(ABR_DOWNLOAD_OBJECT_SIZE size) {
    m_currentDownloadExpectedSize = size;
}

char *CircularBuffer::getBuffer() {
    return m_pBuffer;
}

bool CircularBuffer::isWrapped() const {
    size_t first = m_allocations.front();
    size_t last = m_allocations.back();
    return (last < first);
}

size_t CircularBuffer::getMaxAllocationSize() const {
    //Initialise the return value
    size_t maxAllocationSize = 0;

    // If we only have one value (an entry point) in the buffer, then the whole buffer is free
    if (m_allocations.size() == 1) {
        maxAllocationSize = m_bufferSize;
    }

    // Otherwise work out what remains
    else {
        size_t first = m_allocations.front();
        size_t last = m_allocations.back();
        if (last > first) {
            // when not wrapped
            maxAllocationSize = (m_bufferSize - last) + first;
        } else {
            // when wrapped
            maxAllocationSize = first - last;
        }
    }
    return maxAllocationSize;
}
    
bool CircularBuffer::addContentEx(const char *const ptr, const size_t contentSize, ABR_CIRCULAR_BUFFER_ENTRY &circularBufferEntry) {
    //Initialise the return flag
    bool success = true;
    // Initialise the entry
    memset(&circularBufferEntry, 0, sizeof(ABR_CIRCULAR_BUFFER_ENTRY));

    size_t startingAllocationPoint = (m_allocations.empty() ? 0 : m_allocations.back());

    success = addContent(ptr, contentSize);
    if(success) {
        // Get the last allocation point stored
        size_t lastAllocationPoint = m_allocations.back();

        // Populate the entry if the allocation did not wrap
        if (lastAllocationPoint >= startingAllocationPoint) {
            circularBufferEntry.p_buff = m_pBuffer + startingAllocationPoint;
            circularBufferEntry.buff_length = lastAllocationPoint - startingAllocationPoint;
        } else {
            // Populate it if it DID wrap
            circularBufferEntry.p_buff = m_pBuffer + startingAllocationPoint;
            circularBufferEntry.buff_length = m_bufferSize - startingAllocationPoint;
            circularBufferEntry.p_buff_aux = m_pBuffer;
            circularBufferEntry.buff_aux_length = lastAllocationPoint;
        }
    }
    return success;
}

bool CircularBuffer::addContent(const char *const ptr, const size_t contentSize) {
    //Initialise the return flag
    bool success = true;

    // Find the maximum no of bytes that we can allocate
    size_t maxAllocationSize = getMaxAllocationSize();

    // Catch an allocation we cannot manage
    if (contentSize > maxAllocationSize || ptr == NULL || contentSize == 0) {
        LOG_WARNING(m_idStr + ": Allocation error");

        ++m_badAllocationCount;

        // Rewind to the beginning of the current download
        privateCancelDownloadInProgress();

        success = false;
    } else if(m_currentDownloadStartPoint.get()) {
        // Do the allocation without wrapping if possible
        size_t last = m_allocations.back();
        size_t rhs = m_bufferSize - last;
        if (rhs >= contentSize) {
            memcpy(m_pBuffer + last, ptr, contentSize);
            m_allocations.push_back(last + contentSize);
            LOG_LOW(m_idStr + ": addContent: Added content. last allocation was (" +
                abr::porting::lexical_cast<abr::porting::string>(reinterpret_cast<uintptr_t>(m_pBuffer) + last) + ", " +
                      abr::porting::lexical_cast<abr::porting::string>(last) + ", " +
                      abr::porting::lexical_cast<abr::porting::string>(contentSize) + ", " +
                      abr::porting::lexical_cast<abr::porting::string>(getMaxAllocationSize()) + ")");
        } else {

            // Otherwise do the allocation by wrapping the buffer
            size_t remainder = contentSize - rhs;
            memcpy(m_pBuffer + last, ptr, rhs);
            memcpy(m_pBuffer, ptr + rhs, remainder);
            // add allocation point at start of buffer so we can free the wrapped data in two contiguous sections
            // a) download start until wrap point (end of buffer)
            // b) buffer start until end of download
            m_allocations.push_back(0);
            // add allocation point for data after wrap point
            m_allocations.push_back(remainder);

            LOG_LOW(m_idStr + ": addContent: Wrap point encountered");
            LOG_LOW(m_idStr + ": addContent: Added content. last allocation was (" +
                    abr::porting::lexical_cast<abr::porting::string>(reinterpret_cast<uintptr_t>(m_pBuffer) + last) + ", " +
                    abr::porting::lexical_cast<abr::porting::string>(rhs) + ") (" +
                    abr::porting::lexical_cast<abr::porting::string>(0) + ", " +
                    abr::porting::lexical_cast<abr::porting::string>(remainder) + ", " +
                    abr::porting::lexical_cast<abr::porting::string>(getMaxAllocationSize()) + ")");
        }
    } else {
        //cannot add data if download point is not recorded
        success = false;
        LOG_WARNING(m_idStr + ":The download point has not been recorded");
        ++m_badAllocationCount;
    }

    return success;
}

bool CircularBuffer::freeContent(const ABR_CIRCULAR_BUFFER_ENTRY &entry) {
    //Initialise the return flag
    bool success = true;

    if(entry.p_buff != NULL) {
        memset(entry.p_buff, 0xBA, entry.buff_length);
    }
    if(entry.p_buff_aux != NULL) {
        memset(entry.p_buff_aux, 0xBA, entry.buff_aux_length);
    }

    // Work out the start and end points of this entry
    size_t entryStartPoint = entry.p_buff - m_pBuffer;
    size_t entryEndPoint = entry.p_buff_aux == 0 ? (entry.p_buff + entry.buff_length) - m_pBuffer : entry.buff_aux_length;

    // We may try to free nothing (zero byte segment downloaded) this doesn't seem to be a problem?
    if (entryStartPoint == entryEndPoint) {
        LOG_LOW(m_idStr + ": freeContent: Ignoring attempt to free a zero byte segment");
        success = false;
    }
    // Otherwise it's hopefully a valid free operation
    else {

        LOG_LOW(m_idStr + ": freeContent: Attempting to free content (start = " +
                abr::porting::lexical_cast<abr::porting::string>(entryStartPoint) + ", end = " +
                abr::porting::lexical_cast<abr::porting::string>(entryEndPoint) + ")");
        
        // asked to free everything up to wrap point, need to adjust end point so match can be found in allocation list
        if(entryEndPoint == m_bufferSize) {
            entryEndPoint = 0;
            LOG_LOW(m_idStr + ": freeContent: Treating request to free up to end of buffer as wrapped");
        }

        // Report an error if the entry does not correspond to the first allocation in our list. This can happen if:
        // 1. The content was never allocated in this buffer
        // 2. The content has already been freed
        // 3. The content is being freed out of sequence
        //      3.1 It is out of sequence becasue is has been cancelled
        //

        size_t first = m_allocations.front();

        // If the endpoint is less than the first allocation point then we know the buffer must be wrapped
        bool wrapped = entryEndPoint < first ? true : false;

        if (entryStartPoint != first) {
            //Assuming that this entry is in the list, try to remove it anyway so as not to leave stale crap in there.
            bool found  = false;
            size_t thisBegin = 0;
            abr::porting::list<size_t>::iterator next = m_allocations.begin();
            // if the entryStartPoint point is less than the first element, let's find the wrapping point
            while (next != m_allocations.end() && *next > entryStartPoint) {
                ++next;
            }
            // now that the rest of the entries are in order, let's find the correct point
            while (next != m_allocations.end() && *next < entryStartPoint) {
                ++next;
            }

            if (next == m_allocations.end()) {
                ++m_badAllocationCount;
                LOG_ERROR(m_idStr + ": Asked to free an entry in the wrong order. Bad things are likely to happen and this needs to be investigated."
                          "No freeing has been be done, start entry point not found");
                success = false;
            } else {
                thisBegin = *next;
                while ( next != m_allocations.end() && !found ) {
                    LOG_LOW(m_idStr + ": removing in the middle: " + abr::porting::lexical_cast<abr::porting::string>(*next));
                    next = m_allocations.erase(next);
                    if (next != m_allocations.end()) {
                        // Once the next point is less than the start we know we are no longer wrapped
                        if (wrapped && *next < first ) {
                            wrapped = false;
                        }
                        if (*next >= entryEndPoint && !wrapped) {
                            // don't remove yet the last entry for this chunk.
                            // it will be removed only if there are no more entries left beyond this point.
                            found  = true;
                        }
                    }

                }
                success = found;
                if (!success) {
                    ++m_badAllocationCount;
                    LOG_ERROR(m_idStr + ": Asked to free an entry in the wrong order. Bad things are likely to happen, and this needs to be investigated."
                              "freed as much as possible , end entry point not found");
                    success = false;
                } else {
                    // if it is the last segment in the buffer, remove the last entry and put back the first one
                    abr::porting::list<size_t>::iterator it = next;
                    if (++it == m_allocations.end()) {
                        LOG_LOW(m_idStr + ": removing last entry point. It was not in the middle, it was at the end.");
                        m_allocations.erase(next);
                        m_allocations.push_back(thisBegin);
                        // if the end was already used as start point, due to no download has been done
                        // re-initialize it
                        if (m_currentDownloadStartPoint.get()) {
                            initialiseDownloadPoint(m_currentDownloadPadding);
                        }
                    } else {
                        LOG_ERROR(m_idStr + ": has removed data in the middle, this is not allowed."
                                  " Bad things are likely to happen and this needs to be investigated.")
                        success = false;
                    }
                }
            }

        } else {

            // Remove the first allocation point
            m_allocations.pop_front();

            // Try to find a following allocation point that matches the end point...
            const bool startedWrapped = wrapped;
            bool foundEnd = false;
            while (!m_allocations.empty() && !foundEnd) {

                // Get and the next allocation point
                size_t next = m_allocations.front();

                // Once the next point is less than the start we know we are no longer wrapped
                if (wrapped && (next < first)) {
                    wrapped = false;
                }

                // If it matches the end point then we are done
                if (next == entryEndPoint) {
                    foundEnd = true;
                } else if (((next > entryEndPoint) && !wrapped) || (!startedWrapped && (next < first))) {
                    // If it is greater than the end point and we are not in a wrapped state then we should quit.
                    // If it is less than the start point and we didn't start in a wrapped state then we should quit.
                    // This will occur if the downloadstartpoint was advanced to the next decrypt step size
                    // to make up for encryption padding or if this entry is for the last portion of data.
                    LOG_LOW(m_idStr + ": freeContent: The endpoint of the data did not match any point in the allocations list");
                    foundEnd = true;
                } else {
                    // Otherwise remove the allocation point and keep going
                    m_allocations.pop_front();
                }
            }
            // We have succeeded in eating through the allocation points and the circular buffer is ready for more :)
        }
        // If we completely cleared out the allocations then we need to reset the buffer. This shouldn't happen and implies
        // that the endpoint of the freed content was not found
        if (m_allocations.empty()) {
            LOG_ERROR(m_idStr + ": freeContent: No allocation points left (content end-point not found?) Resetting");
            // And re-initialise it with a start point
            m_allocations.push_back(0);
            m_currentDownloadStartPoint.reset();
        }
    }
    LOG_LOW(m_idStr + ": freeContent: Freed some content - first allocation point is at " +
              abr::porting::lexical_cast<abr::porting::string>(m_allocations.front()));

    return success;
}

void CircularBuffer::reset() {
    // Free the entire buffer
    m_allocations.clear();

    // And re-initialise it with a start point
    m_allocations.push_back(0);
    m_currentDownloadStartPoint.reset();
    m_badAllocationCount = 0;
}

void CircularBuffer::finaliseDownload() {
    m_currentDownloadStartPoint.reset();
    LOG_LOW(m_idStr + ": finaliseDownload: Ending current download at " +
        abr::porting::lexical_cast<abr::porting::string>(m_allocations.back()));
}

void CircularBuffer::initialiseDownloadPoint(size_t initialPadding) {
    if (m_allocations.empty()) {
        LOG_ERROR(m_idStr + ": Something has happended in the allocation list. It is not expected to be empty.")
        m_allocations.push_back(0);
    }
    m_currentDownloadStartPoint.reset(new size_t(m_allocations.back()));
    m_currentDownloadExpectedSize = 0;
    m_currentDownloadPadding = initialPadding;

    if(initialPadding != 0) {
        LOG_LOW("CircularBuffer initialiseDownloadPoint: Adjusting start point with " + abr::porting::lexical_cast<abr::porting::string>(initialPadding) + " initial padding");
    }

    // Because of padding we may not start at a packet boundary - so make sure we do!
    unsigned int allocationMod = (*m_currentDownloadStartPoint + initialPadding) % m_allocationStep;
    if (allocationMod != 0) {
        *m_currentDownloadStartPoint += m_allocationStep - allocationMod;
        if (*m_currentDownloadStartPoint >= m_bufferSize) {
            if(initialPadding == 0) {
                *m_currentDownloadStartPoint = 0;
            } else {
                // if initialPadding is not zero, then we want the point after the padding to start on a multiple of the allocation step
                *m_currentDownloadStartPoint = (m_allocationStep - initialPadding)  % m_allocationStep;
            }
        }
        m_allocations.pop_back();
        m_allocations.push_back(*m_currentDownloadStartPoint);

        LOG_LOW("CircularBuffer initialiseDownloadPoint: Advancing next allocation point to match allocation-step alignment");
    }
    size_t tempSizeVal = m_currentDownloadStartPoint.get() ? *m_currentDownloadStartPoint : 0;
    if(tempSizeVal != 0) {
        LOG_LOW(m_idStr + ": initialiseDownloadPoint: Initialising download at " +
            abr::porting::lexical_cast<abr::porting::string>(tempSizeVal));
    }
}

void CircularBuffer::updateCircularBufferEntry(ABR_CIRCULAR_BUFFER_ENTRY &circularBufferEntry) const {
    // Initialise the entry
    memset(&circularBufferEntry, 0, sizeof(ABR_CIRCULAR_BUFFER_ENTRY));

    // Check that we have made at least one allocation (a start point + an end point) and that a download has been initialised
    if (m_allocations.size() > 1 && m_currentDownloadStartPoint.get()) {

        // Get the last allocation point stored
        size_t lastAllocationPoint = m_allocations.back();

        // Populate the entry if the allocation did not wrap
        if (lastAllocationPoint >= *m_currentDownloadStartPoint) {
            circularBufferEntry.p_buff = m_pBuffer + *m_currentDownloadStartPoint;
            circularBufferEntry.buff_length = lastAllocationPoint - *m_currentDownloadStartPoint;
        } else {
            // Populate it if it DID wrap
            circularBufferEntry.p_buff = m_pBuffer + *m_currentDownloadStartPoint;
            circularBufferEntry.buff_length = m_bufferSize - *m_currentDownloadStartPoint;
            circularBufferEntry.p_buff_aux = m_pBuffer;
            circularBufferEntry.buff_aux_length = lastAllocationPoint;
        }
    }
}

bool CircularBuffer::containsEntry(ABR_CIRCULAR_BUFFER_ENTRY &circularBufferEntry) const {
    char *ptrToTest = circularBufferEntry.p_buff ? circularBufferEntry.p_buff : circularBufferEntry.p_buff_aux;
    return privateContainsEntry(ptrToTest);
}

bool CircularBuffer::containsEntry(char *objectData) const {
    return privateContainsEntry(objectData);
}

bool CircularBuffer::privateContainsEntry(char *objectData) const {
    bool contains = false;
    if (objectData >= m_pBuffer && objectData < (m_pBuffer + m_bufferSize)) {
        contains = true;
    }
    return contains;
}

void CircularBuffer::cancelDownloadInProgress() {
    privateCancelDownloadInProgress();
}

void CircularBuffer::privateCancelDownloadInProgress() {
    if(m_currentDownloadStartPoint.get()) {
    LOG_LOW(m_idStr + ": cancelDownloadInProgress: Cancelling current download. Rewinding to allocation point to " +
                  porting::lexical_cast<porting::string>(*m_currentDownloadStartPoint));
    }
}

void CircularBuffer::freeCurrentDownload() {
    // Remove whatever data we have accumulated since the last download start point
    while (!m_allocations.empty() && (m_allocations.back() != *m_currentDownloadStartPoint)) {
        LOG_LOW(m_idStr + ": freeCurrentDownload: free ," +
                porting::lexical_cast<porting::string>(m_allocations.back()));
        m_allocations.pop_back();
    }
    // If we completely cleared out the allocations then we need to reset the buffer. This shouldn't happen and implies
    // that the starpoint of the freed content was not found
    if (m_allocations.empty()) {
        LOG_ERROR(m_idStr + ": freeCurrentDownload: No allocation points left, Resetting");
        // And re-initialise it with a start point
        m_allocations.push_back(0);
    }
    m_currentDownloadStartPoint.reset();
}

}  // namespace abr
