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

#ifndef INITSEGMENT_H_
#define INITSEGMENT_H_

#include "AbrCommon.h"
#include "Primitive.h"

namespace abr {

/**
 * A class representing InitSegments for a certain subChannel.
 * It's used in Dash and Hls protocols.
 */
class InitSegment: private NotAllocatable {
public:

    // define the InitSegmentEntry, represent one InitSegment
    typedef struct InitSegmentEntry_ {
        AbsoluteTimeValue lastUseTime;  // time when this initialisation segment was last used
        porting::string labelledBitrate;  //labelled bitrate of the subChannel
        porting::shared_ptr<porting::vector<char> > initSegment;  //the content of the Init Segment
    } InitSegmentEntry;

    /**
     * Default null InitSegment instance.
     */
    InitSegment();

    /**
     * Cache the InitSegment
     * @param[in] initSegmentURI The initialization segment URI
     * @param[in] initSegmentEntry The content of the InitSegmentEntry
     */
    void cache(const porting::string &initSegmentURI,
               const InitSegmentEntry &initSegmentEntry);

    /**
     * Try to retrieve an initialisation segment for given URI from the cache
     * @param[in] InitSegmentURI The URI that represents this InitURI at time of download
     * @param[in] currentTime Current time
     * @param[out] initSegment The returned initsegment
     * @return true if the segment was successfully retrieved
     */
    bool retrieve(const porting::string &initSegmentURI,
                  const AbsoluteTimeValue currentTime,
                  porting::shared_ptr<porting::vector<char> > &initSegment);

    /**
     * Update the cached init Segments, remove the entries that were not retrieved in the time period defined as INIT_SEGMENT_CACHE_TIME
     * @param[in] currentTime Current time
     */
    void update(const AbsoluteTimeValue currentTime);

    /**
     * count the number of InitSegment cached.
     * @param[out] Number of cached initialisation segments
     */
    int count(void);

private:

    /// map of the Initialization segments <InitSegmentURI, InitSegmentEntry>
    porting::map<porting::string, InitSegmentEntry> m_InitSegments;

};

} //abr

#endif /* INITSEGMENT_H_ */
