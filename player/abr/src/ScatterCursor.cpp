/*
 * Copyright (c) 2013: NDS Limited 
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

/**
*******************************************************************************
 * This file contains class definitions for a cursor class which can be used to
 * describe and access a series of discontiguous memory regiouns
 *
 * @file ScatterCursor.cpp
 * @date February 10, 2013
 *
 * $Id: $
 *
********************************************************************************
 */

#include "AbrCommon.h"
#include "ScatterCursor.h"


namespace abr {

ScatterCursor::ScatterCursor()
    : m_length(0)
    , m_offsetIdx(0)
    , m_entryIdx(0)
    , m_scatterList()
    , m_currentSLEntry(0)
{}

ScatterCursor::ScatterCursor(const ScatterCursor &original)
    : m_length(original.m_length)
    , m_offsetIdx(original.m_offsetIdx)
    , m_entryIdx(original.m_entryIdx)
    , m_scatterList(original.m_scatterList)
    , m_currentSLEntry(original.m_currentSLEntry)
{}

ScatterCursor::ScatterCursor(const ScatterCursor &original, uint64_t length)
    : m_length(porting::min(length, original.getLength()))
    , m_offsetIdx(0)
    , m_entryIdx(original.m_entryIdx)
    , m_scatterList(original.m_scatterList)
    , m_currentSLEntry(original.m_currentSLEntry)
{}

void ScatterCursor::addBuffers(const ScatterCursor &srcCursor, uint64_t length) {
    if (length > 0) {
        if(!m_scatterList) {
            /* the default constructor does not initialise the scatter-list
             * this avoids allocating memory for empty cursors but we need
             * to initialise the scatter-list here before we can add the buffer
             */
            m_scatterList.reset(new ScatterList);
        }
        ScatterCursor cursor(srcCursor);
        ScatterListEntry contigBlk;
        do {
            contigBlk = cursor.getContiguousBlock(length);
            length -= contigBlk.m_length;
            cursor.move(contigBlk.m_length);
            m_scatterList->push_back(contigBlk);
        } while (length > 0);
    }
}

void ScatterCursor::activate() {
    m_length = 0;
    m_currentSLEntry =0;
    if(m_scatterList) {
        ScatterList::iterator slIter = toIter(m_currentSLEntry);
        for (; slIter != m_scatterList->end(); ++slIter) {
            m_length += slIter->m_length;
        }
    }
}


void ScatterCursor::clear() {
    m_scatterList.reset();
    m_length = 0;
    m_offsetIdx = 0;
    m_entryIdx = 0;
}


void ScatterCursor::reset() {
    move(-(static_cast<int>(m_offsetIdx)));
}

bool ScatterCursor::move(int64_t bytes)
{
    bool retVal = true;
    uint64_t numBytes;

    if(!m_scatterList) {
        retVal = false;
    } else {
    if (0 == bytes) {
        // Return false if we're at the start *or* end of the described space.
        if ((m_offsetIdx == 0) || (m_length == m_offsetIdx)) {
            retVal = false;
        }

    } else if (bytes > 0) {
        uint64_t remBytes = (m_length - m_offsetIdx);
        numBytes = bytes;

        /* Does this request push us beyond the last byte? */
        if (numBytes >= remBytes) {
            numBytes = remBytes;
            retVal = false;
        }

        // We've got room - move our absolute offset index to it's next position
        m_offsetIdx += numBytes;

        /* Optionally shift through the scatterListEntries to find the one that
         * contains the entry we need
         */
        ScatterList::iterator iter  = toIter(m_currentSLEntry);
        while ((iter != m_scatterList->end()) &&
               (numBytes >= (iter->m_length - m_entryIdx))) {
            numBytes -= (iter->m_length - m_entryIdx);
            ++m_currentSLEntry;
            ++iter;
            m_entryIdx = 0;
        }

        m_entryIdx += static_cast<uint32_t>(numBytes);

    } else /* if (bytes < 0) */ {
        numBytes = -bytes;

        /* Move the cursor backward a specified number of bytes - cap the move
         * to the base offset for this cursor.
         */
        if (numBytes >= m_offsetIdx) {
            numBytes = m_offsetIdx;
            retVal = false;
        }

        m_offsetIdx -= numBytes;

        if (m_entryIdx < numBytes) {
            ++m_entryIdx;      /* Adjust for one's based math */
            do {
                numBytes -= m_entryIdx;
                if (toIter(m_currentSLEntry) != m_scatterList->begin()) {
                    --m_currentSLEntry;
                }
                m_entryIdx = static_cast<uint32_t>(toIter(m_currentSLEntry)->m_length);
            } while (m_entryIdx < numBytes);

            --m_entryIdx;      /* Adjust back for zero's based math */
        }

        m_entryIdx -= static_cast<uint32_t>(numBytes);
    }
    }

    return retVal;
}

const ScatterListEntry ScatterCursor::getContiguousBlock(uint64_t bytesRequested) const {
    const uint8_t *address = NULL;
    uint64_t length = 0;
    
    if (bytesRequested == 0 || bytesRequested > getRemainingBytes()) {
        bytesRequested = getRemainingBytes();
    }

    if (m_length > 0 && m_scatterList) {
        ScatterList::iterator iter = toIter(m_currentSLEntry);
        if(iter != m_scatterList->end()) {
            address = (iter->m_basePointer + m_entryIdx);
            // Calc remaining contig bytes in the current buffer
            length = (iter->m_length - m_entryIdx);
            // If more than requested, than limit to request size
            if (length > bytesRequested) {
                length = bytesRequested;
            }
        }
    }

    return ScatterListEntry(address, length);
}

uint64_t ScatterCursor::getOffsetOf(ScatterCursor sc) {
    uint64_t offset = 0;
    if(m_scatterList) {
        for (ScatterList::iterator iter = m_scatterList->begin(); iter != m_scatterList->end(); ++iter) {
            // Check if the sc is within this block of contiguous memory
            const uint8_t* const currentAddress = sc.getCurrentAddress();
            if (currentAddress >= iter->m_basePointer && currentAddress <= (iter->m_basePointer + iter->m_length)) {
                offset += (currentAddress - iter->m_basePointer);
                break;
            } else {
                offset += iter->m_length;
            }
        }
    }
    return offset;
}

// Horrible helper, as iterators cant be trusted when parsing progressively
ScatterList::iterator ScatterCursor::toIter(const int offset) const {
    ScatterList::iterator iter = m_scatterList->begin();
    iter += offset;
    return iter;
}


ScatterCursor ScatterCursor::makeCursor(const ABR_CIRCULAR_BUFFER_ENTRY& entry) {
    ScatterCursor cursor;
    if (entry.p_buff != NULL && entry.buff_length > 0) {
        cursor.addBuffer(reinterpret_cast<uint8_t*>(entry.p_buff), entry.buff_length);
    }
    if (entry.p_buff_aux != NULL && entry.buff_aux_length > 0) {
        cursor.addBuffer(reinterpret_cast<uint8_t*>(entry.p_buff_aux), entry.buff_aux_length);
    }
    return cursor;
}

ScatterCursor ScatterCursor::makeCursor(const char* const buffer, size_t length) {
    return makeCursor(reinterpret_cast<const uint8_t*>(buffer), length);
}

ScatterCursor ScatterCursor::makeCursor(const unsigned char* const buffer, size_t length) {
    ScatterCursor cursor;
    if (buffer != NULL && length > 0) {
        cursor.addBuffer(buffer, length);
    }
    return cursor;
}

} // namespace abr // LCOV_EXCL_LINE
