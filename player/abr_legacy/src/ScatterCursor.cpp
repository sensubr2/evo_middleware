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
 * @author Eric Cunningham (ercunnin@cisco.com)
 *
 * $Id: $
 *
********************************************************************************
 */

#include "AbrCommon.h"
#include "ScatterCursor.h"


namespace legacy_iso14496_12 {

ScatterCursor::ScatterCursor(ScatterList &scatterList)
    : m_length(0)
    , m_offsetIdx(0)
    , m_entryIdx(0)
    , m_scatterList(scatterList)
    , m_currentSLEntry(m_scatterList.begin())
{
    /* NOTE that currSLEntry will equal m_currentSLEntry - but we don't want to
     * monkey with m_currentSLEntry and MISRA complains about
     * "ITER.INAPPROPRIATE" if I just copy m_currentSLEntry.  It's apparently
     * *not* smart enough to chase the origins of m_currentSLEntry to see that
     * it's all the same.  So ... I'll just pull another copy of begin and we'll
     * go from there.
     */
    ScatterList::iterator currSLEntry(m_scatterList.begin());
    while (currSLEntry != m_scatterList.end()) {
        m_length += currSLEntry->m_length;
        ++currSLEntry;
    }
}

ScatterCursor::ScatterCursor(const ScatterCursor &original, uint64_t length)
    : m_length(length)
    , m_offsetIdx(0)
    , m_entryIdx(original.m_entryIdx)
    , m_scatterList(original.m_scatterList)
    , m_currentSLEntry(original.m_currentSLEntry)
{}

ScatterCursor::ScatterCursor(const ScatterCursor &original)
    : m_length(original.m_length)
    , m_offsetIdx(original.m_offsetIdx)
    , m_entryIdx(original.m_entryIdx)
    , m_scatterList(original.m_scatterList)
    , m_currentSLEntry(original.m_currentSLEntry)
{}


bool ScatterCursor::move(int64_t bytes)
{
    bool retVal = true;
    uint64_t numBytes;

    if (0 == bytes) {
        // Keeps MISRA happy

    } else if (bytes > 0) {
        uint64_t remBytes = (m_length - m_offsetIdx);
        numBytes = bytes;

        /* Does this request push us beyond the last byte? */
        if (numBytes > remBytes) {
            retVal = false;

        } else {
            /* We've got room - move our absolute offset index to it's next
             * position
             */
            m_offsetIdx += numBytes;

            /* Optionally shift through the scatterListEntries to find the one
             * that contains the entry we need
             */
            while ((m_currentSLEntry != m_scatterList.end()) &&
                   (numBytes >= (m_currentSLEntry->m_length - m_entryIdx))) {
                numBytes -= (m_currentSLEntry->m_length - m_entryIdx);
                ++m_currentSLEntry;
                m_entryIdx = 0;
            }

            m_entryIdx += static_cast<uint32_t>(numBytes);
        }

    } else /* if (bytes < 0) */ {
        numBytes = -bytes;

        /* Move the cursor backward a specified number of bytes */
        if (numBytes > m_offsetIdx) {
            retVal = false;

        } else {
            m_offsetIdx -= numBytes;

            if (m_entryIdx < numBytes) {
                ++m_entryIdx;      /* Adjust for one's based math */
                do {
                    numBytes -= m_entryIdx;
                    if (m_currentSLEntry != m_scatterList.begin()) {
                        --m_currentSLEntry;
                    }
                    m_entryIdx = static_cast<uint32_t>(m_currentSLEntry->m_length);
                } while (m_entryIdx < numBytes);

                --m_entryIdx;      /* Adjust back for zero's based math */
            }

            m_entryIdx -= static_cast<uint32_t>(numBytes);
        }
    }

    return retVal;
}

}
