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

#ifndef DOWNLOADCOMMON_H
#define DOWNLOADCOMMON_H

#include "PortableObjectsXML.h"

namespace legacy_abr {

namespace dash {

/// struct to hold the local DASH doc and details of where we are in it
struct DownloadProgress: public Allocatable {
    /// The actual DASH document
    porting::auto_ptr<porting::XMLDocument> m_dashMPD;
    /// The current adaptation set
    porting::XMLNode m_adaptationSet;
    /// The current segmentURL node
    porting::XMLNode m_segmentURL;
    /// The current S node in the timeline
    porting::XMLNode m_timelineS;
    /// The current segment index
    Primitive<unsigned int> m_segmentIndex;
    /// The seek pos to the current segment
    Primitive<uint64_t> m_seekPos;
    /// The start time of the download session so we can work out the rate of acquisition
    Primitive<AbsoluteTimeValue> m_startTime;
    /// The duration of the asset that was already downloaded when this session began
    Primitive<uint64_t> m_acquiredDurationAtStart;
    /// The average chunk duration in ms
    Primitive<unsigned int> m_averageChunkDuration;
    /// The total number of chunks in the asset
    Primitive<unsigned int> m_totalObjectsCount;
};

}   // namespace dash

}   // namespace abr

#endif
