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

#ifndef DASHINITSEGMENT_H_
#define DASHINITSEGMENT_H_

#include "AbrCommon.h"
#include "Primitive.h"

namespace legacy_abr {

/**
 * A class representing DashInitSegments for a certain subChannel
 */
class DashInitSegment: private NotAllocatable {
public:

    // define the DashInitSegmentEntry, represent one DashInitSegment
    typedef struct DashInitSegmentEntry_ {
        unsigned long expireTime;  // expire time of the cache, in ms from 1/1/1970
        porting::string labelledBitrate;  //labelled bitrate of the subChannel
        porting::shared_ptr<porting::vector<char> > initSegment;  //the content of the Init Segment
    } DashInitSegmentEntry;

    /**
     * Default null DashInitSegment instance.
     */
    DashInitSegment();

    /**
     * cache the dashInitSegment
     * @param[in] initSegmentURI: the initialization segment URI.
     * @param[in] initSegmentEntry: the content of the InitSegmentEntry
     * @return void
     */
    void cache(const porting::string &initSegmentURI,
               const DashInitSegmentEntry &initSegmentEntry);

    /**
     * @param[in] InitSegmentURI, the URI that represents this InitURI at time of download
     * @param[out] initSegment, the returned initsegment
     * @return true if yes and false otherwise
     */
    bool retrieve(const porting::string &initSegmentURI,
                  porting::shared_ptr<porting::vector<char> > &initSegment);

    /**
     * Update the cached init Segments, remove expired entries
     * @param[in]: cutofftime
     */
    void update(AbsoluteTimeValue cutofftime);

    /**
     * count the number of InitSegment cached.
     */
    int count(void);

private:

    /// map of the Initialization segments <InitSegmentURI, InitSegmentEntry>
    porting::map<porting::string, DashInitSegmentEntry> m_dashInitSegments;

};

} //abr

#endif /* DASHINITSEGMENT_H_ */
