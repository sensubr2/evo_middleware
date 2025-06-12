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

#include "InitSegment.h"

/**
 * InitSegment cache time, set to fixed 20 minutes for now, in ms.
 * Any InitSegments cached in here longer than this time period will be
 * deleted from Cache.
 *
 * @todo: will come back later to fix this after the "timeShiftedBufferDepth"
 * attribute is supported in the MPD file parser.
 */
static const AbsoluteTimeValue INIT_SEGMENT_CACHE_TIME = 20 * 60 * MILLISECONDS_IN_SECOND;

namespace abr {

InitSegment::InitSegment(): m_InitSegments(){
}

void InitSegment::cache(const porting::string &initSegmentURI,
                            const InitSegmentEntry &initSegmentEntry)
{
    // always keep the newest one and override the old one if any.
    m_InitSegments[initSegmentURI] = initSegmentEntry;
    LOG_MESSAGE("[Init Segment] Cached one InitSegment, bitrate " + initSegmentEntry.labelledBitrate);
}


bool InitSegment::retrieve(
             const porting::string &initSegmentURI,
             const AbsoluteTimeValue currentTime,
             porting::shared_ptr<porting::vector<char> > &initSegment)
{
    bool result = false;
    if (NULL != initSegment.get()) {
        /* This shared_ptr is already pointing to a vector.  Since we're
         * supposed to load a new initSegment (if possible) than we'll reset the
         * shared_ptr to put it back into a sane state.
         */
        initSegment.reset();
    }

    porting::map<porting::string, InitSegmentEntry>::iterator initSegIter =
        m_InitSegments.find(initSegmentURI);

    if (initSegIter != m_InitSegments.end()) {
        initSegIter->second.lastUseTime = currentTime;
        initSegment = (initSegIter->second).initSegment;
        result = true;
    }

    update(currentTime);

    return result;
}

void InitSegment::update(const AbsoluteTimeValue currentTime)
{
    porting::map<porting::string, InitSegmentEntry>::iterator iter;

    iter = m_InitSegments.begin();
    while (iter != m_InitSegments.end()) {
        if ( (currentTime - iter->second.lastUseTime) > INIT_SEGMENT_CACHE_TIME) {
            m_InitSegments.erase(iter);
            iter = m_InitSegments.begin();
        } else {
            ++iter;
        }
    }
}

int InitSegment::count(void)
{
    return static_cast<int>(m_InitSegments.size());
}

} // namespace abr // LCOV_EXCL_LINE



