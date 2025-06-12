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
#ifndef DASHPERIOD_H
#define DASHPERIOD_H

#include "AbrCommon.h"
#include "DashCommon.h"
#include "Primitive.h"

namespace legacy_abr {

namespace dash {

// Forward declarations
class DashMPD;
class DashSegmentInfo;
class DashAdaptationSet;
struct DashAdaptationSetID;
struct RepresentationID;
struct SegmentRequestInfo;

/**
 * A class to wrap a Period in the MPD
 */
class DashPeriod : public DashCommon {

public:

    /**
     * Construct from the associated xml node
     * @param dashMPD The parent DashMPD object
     * @param nodePeriod The associated xml node
     */
    DashPeriod(const DashMPD &dashMPD, const porting::XMLNode &nodePeriod);

    /**
     * Get the SegmentInfo residing in this Period
     * @return the SegmentInfo residing in this Period
     */
    porting::shared_ptr<DashSegmentInfo> getSegmentInfo() const;

    /**
     * Set the calculated duratrion of this period
     * @param duration The calculated duration (in constants::m_durationTimescale)
     */ 
    void setCalculatedDuration(const porting::uint64_t duration);

    /**
     * Return the duration of this period
     * @return The duration of this period (in constants::m_durationTimescale)
     */
    porting::uint64_t getDuration() const;

    /**
     * Get the index of the specified adaptation set (or zero if not found)
     * @param adaptationSetID The identifying criteria for the AdaptationSet we are interested in
     * @return the index of the specified adaptation set (or zero if not found)
     */
    unsigned int getAdaptationSetIndex(const DashAdaptationSetID &adaptationSetID) const;

    /**
     * Return the count of segments in the period for the specified adaptation set
     * @param adaptationSetID The identifying criteria for the AdaptationSet we are interested in
     * @return the number of segments found
     */
    unsigned int getSegmentCount(const DashAdaptationSetID &adaptationSetID) const;

    /**
     * Gets a list of all the subchannels available in the current adaptation set
     * @param[in] subChanCollection: A vector to store the subchannel specifics in.
     */
    void getFullSubChannelDetails(const DashAdaptationSetID &adaptationSetID, porting::vector<DEPRECATED_ABR_SUBCHANNEL_DETAIL> &subChanCollection) const;

    /**
     * Find the segment info given the AdaptationSet, Representation and SegmentRequest data (searches DOWN the tree from this point)
     * @param[in] adaptationSetID The identifying criteria for the AdaptationSet we want
     * @param[in] representationID The identifying criteria for the Representation we want
     * @param[in,out] segmentRequestInfo Contains information about the required segment
     * @return A pointer to the relevent SegmentInfo object
     */
    porting::shared_ptr<DashSegmentInfo> getSegmentInfo(const DashAdaptationSetID &adaptationSetID, const RepresentationID &representationID, SegmentRequestInfo &segmentRequestInfo) const;

     /**
     * Get the segmentID corresponding to the specified seek position (the segment in which the seek position occurs)
     * @param adaptationSetID The identifying criteria for the AdaptationSet we want
     * @param seekPos The seek position we want to get to
     * @return The index of the corresponding segment within this period(index starts at zero)
     */
    unsigned long getSegmentIndexForSeekPosition(const DashAdaptationSetID &adaptationSetID, const porting::uint64_t seekPos) const;

    /**
     * Return the duration from the startof this period to the specified segment
     * @param adaptationSetID The identifying criteria for the AdaptationSet we want
     * @param segmentIndex The index of the segment within this Period
     * @return The duration (in constants::m_durationTimescale)
     */
    porting::uint64_t getDurationToSegmentIndex(const DashAdaptationSetID &adaptationSetID, const unsigned int segmentIndex) const;

    /**
     * Construct the full base url at this element
     * @return The base url
     */
    virtual porting::string getFullBaseURL() const;

    /**
     * Populate a DASH doc with all the details from this period
     * @param mpd The root MPD node in the DASH doc
     */
    void populateDashDoc(porting::XMLNode &mpd) const;

    /**
     * @return A flag indicating that this structure seems valid
     */
    bool isValid() const;

private:

    /// typedef an iterator to walk through my adaptation sets
    typedef porting::vector<porting::shared_ptr<DashAdaptationSet> >::const_iterator AdaptationSetIter;

    /// My parent MPD
    const DashMPD &m_dashMPD;

    /// A vector of all adaptation sets in the period
    porting::vector<porting::shared_ptr<DashAdaptationSet> > m_adaptationSets;

    /// Any SegmentInfo residing at this level
    porting::shared_ptr<DashSegmentInfo> m_dashSegmentInfo;

    /// The specified period duration (Period@duration in constants::m_durationTimescale)
    Primitive<porting::uint64_t> m_duration;

    /// The calculated period duration (from SegmentTimeline in constants::m_durationTimescale)
    Primitive<porting::uint64_t> m_calculatedDuration;
};

} // namespace dash

} // namespace legacy_abr

#endif
