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

#include "DashInitSegment.h"

namespace legacy_abr {

DashInitSegment::DashInitSegment(): m_dashInitSegments(){
}

void DashInitSegment::cache(const porting::string &initSegmentURI,
                            const DashInitSegmentEntry &initSegmentEntry)
{
    // always keep the newest one and override the old one if any.
    m_dashInitSegments[initSegmentURI] = initSegmentEntry;
    LOG_MESSAGE("[Init Segment] Cached one InitSegment, bitrate " + initSegmentEntry.labelledBitrate);
}


bool DashInitSegment::retrieve(
             const porting::string &initSegmentURI,
             porting::shared_ptr<porting::vector<char> > &initSegment)
{
    if (NULL != initSegment.get()) {
        /* This shared_ptr is already pointing to a vector.  Since we're
         * supposed to load a new initSegment (if possible) than we'll reset the
         * shared_ptr to put it back into a sane state.
         */
        initSegment.reset();
    }

    porting::map<porting::string, DashInitSegmentEntry>::iterator initSegIter =
        m_dashInitSegments.find(initSegmentURI);

    if (initSegIter != m_dashInitSegments.end()) {
        initSegment = (initSegIter->second).initSegment;
        return true;
    }

    return false;
}

void DashInitSegment::update(AbsoluteTimeValue cutofftime)
{
    porting::map<porting::string, DashInitSegmentEntry>::iterator iter;

    iter = m_dashInitSegments.begin();
    while (iter != m_dashInitSegments.end()) {
        if (iter->second.expireTime <= cutofftime) {
            m_dashInitSegments.eraseBadly(iter++);

        } else {
            ++iter;

        }
    }
}

int DashInitSegment::count(void)
{
    return m_dashInitSegments.size();
}

} //abr



