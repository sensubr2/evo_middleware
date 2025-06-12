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
#include "DashRoutingInfo.h"
#include "DashEventStream.h"
#include "UtcTimeInstant.h"

namespace abr {

namespace dash {

// Forward declarations
class DashMPD;
class DashSegmentInfo;
class DashAdaptationSet;
class DashEventStream;
struct PeriodID;
struct DashAdaptationSetID;
struct RepresentationID;
struct SegmentRequestInfo;

class GhostPeriod;
class GhostAdaptationSet;
class GhostRepresentation;

template<typename T> porting::pair<porting::shared_ptr<T>,int> closestAdaptationSet(const DashAdaptationSetID& asID, const porting::vector<porting::shared_ptr<T> >& items);

/**
 * A class to wrap a Period in the MPD
 */
class DashPeriod : public DashCommon, public Allocatable {
    friend class GhostPeriod;
    friend class DashPeriodTest;
public:
    typedef enum {
        PrescribedDuration,    // Duration from MPD attributes (often includes expired segments)
        CalculatedDuration,    // Duration from summing up the segment durations (biggest of all adaptation sets)
        CalculatedDurationForStream, // Duration from summing up the segment durations for specified stream
                                     // (AdaptationSet), This is relevant only when the getDuration() variant has a
                                     // routing info param specified, the default DashRoutingInfo will be used if its unspecified.
    } PeriodDurationType;

    // Bundle of specific meta data items pertaining to a stream (AdaptationSet + Representation)
    // Relates to the last accounted segment mostly.
    struct LimitingAttributes {
        porting::uint64_t count;
        porting::uint64_t start;
        porting::uint64_t duration;
        porting::shared_ptr<DashSegmentInfo> segmentInfo;
        porting::string   desc;

        void reduceSegmentCount();

        /// Fetc list of LimitingAttributes items for all the
        /// representation along with the end of period, difference
        /// between earliest 'last segment' and latest 'last segment'
        /// (referred to as spread and the expected/configured/hard-wired
        /// slack between video and other streams (provided by SyncStoreSlot).
        static void getLimitingAttributes(DashPeriod& period, porting::vector<LimitingAttributes> &reps, porting::uint64_t &periodEnd, porting::int64_t &spread, porting::int64_t &slack);

        /// Pass the bits gathered from getLimitingAttributes() to
        /// reduce the segment count for those reps where a whole
        /// segment slips through small differences in times and
        /// durations.
        static void limitSegmentCount(porting::vector<LimitingAttributes> &reps, const porting::uint64_t periodEnd, porting::int64_t spread, porting::int64_t slack);
    };

    /**
     * Construct from the associated xml node
     * @param dashMPD The parent DashMPD object
     * @param nodePeriod The associated xml node
     */
    DashPeriod(const DashMPD &dashMPD, const porting::XMLNode &nodePeriod, const porting::string &id = porting::string(), porting::uint64_t startTime = 0, porting::uint64_t duration = 0);

    /**
     * See if there is any data from the tbdPeriod 'to be dead period' that we will want to keep
     * @param[in] tbdPeriod The equivalent period that will soon be replaced
     */
    void align(porting::shared_ptr<DashPeriod> tbdPeriod);

    /**
     * Get the SegmentInfo residing in this Period
     * @return the SegmentInfo residing in this Period
     */
    porting::shared_ptr<DashSegmentInfo> getSegmentInfo() const;

    /**
     * Set the calculated duration of this period
     * @param duration The calculated duration (in milliseconds)
     */
    void setCalculatedDuration(const porting::uint64_t durationMs);

    /**
     * Return the duration of this period
     *
     * @param durationType Type of 'period' duration to return, the
     *  one that MPD signals, or the duration made of segment durations.
     * @return The duration of this period (in milliseconds)
     */
    porting::uint64_t getDuration(PeriodDurationType durationType = CalculatedDuration) const;

    /**
     * Return the duration of this period.
     *
     * @param durationType Type of 'period' duration to return, the
     *  one that MPD signals, the duration made of segment durations
     *  or that derived from other attributes like current time and
     *  availability (in live, for e.g).
     * @param routingInfo When calculated duration for stream
     *  (CalculatedDurationForStream) is requested, use the passed
     *  routing info to select the stream for which the calculated
     *  duration is returned.
     * @return The duration of this period (in milliseconds)
     */
    porting::uint64_t getDuration(PeriodDurationType durationType, const DashRoutingInfo &routingInfo) const;

    /**
      * Return the duration of this period
      * @return The duration of this period (in milliseconds)
      */
    porting::uint64_t getPeriodStartTime() const;

    /**
     * Get the index of the specified adaptation set (or zero if not found)
     * @param adaptationSetID The identifying criteria for the AdaptationSet we are interested in
     * @return the index of the specified adaptation set (or zero if not found)
     */
    unsigned int getAdaptationSetIndex(const DashAdaptationSetID &adaptationSetID) const;

    /**
     * Return the count of segments in the period for the specified adaptation set
     * @param[optional] routingInfo The identifying criteria for the element we are interested in
     * @return the number of segments found
     */
    unsigned int getSegmentCount(const DashRoutingInfo& routingInfo = DashRoutingInfo()) const;

    /**
     * Return the count of segments in the period for the specified adaptation set without alignment
     * applied to the segment list.
     * @param[optional] routingInfo The identifying criteria for the element we are interested in
     * @return the number of segments found
     */
    unsigned int getSegmentCountUnaligned(const DashRoutingInfo &routingInfo) const;

    /**
     * Gets a list of all the subchannels available in the current adaptation set
     * @param[in] subChanCollection: A vector to store the subchannel specifics in.
     */
    void getFullSubChannelDetails(const DashAdaptationSetID &adaptationSetID, porting::vector<ABR_SUBCHANNEL_DETAIL> &subChanCollection) const;

    /**
     * Find the segment info given the AdaptationSet, Representation and SegmentRequest data (searches DOWN the tree from this point)
     * @param[in] routingInfo Routing information to reach to the SegmentInfo
     * @param[in,out] segmentRequestInfo Contains information about the required segment
     * @return A pointer to the relevant SegmentInfo object
     */
    porting::shared_ptr<DashSegmentInfo> getSegmentInfo(const DashRoutingInfo& routingInfo, SegmentRequestInfo &segmentRequestInfo) const;

     /**
     * Get the segmentID corresponding to the specified seek position (the segment in which the seek position occurs)
     * @param routingInfo The identifying criteria for the stream we want
     * @param seekPosMs The seek position we want to get to in milliseconds
     * @return The index of the corresponding segment within this period(index starts at zero)
     */
    unsigned long getSegmentIndexForSeekPosition(const DashRoutingInfo& routingInfo, const porting::uint64_t seekPosMs) const;

    /**
     * Return the duration from the start of this period to the specified segment
     * @param routingInfo The identifying criteria for the stream we want
     * @param segmentIndex The index of the segment within this Period
     * @return The duration (in constants::durationTimescale)
     */
    porting::uint64_t getDurationUntilSegmentIndex(const DashRoutingInfo& routingInfo, const unsigned int segmentIndex) const;

    /**
     * Construct the full base url at this element
     * @return The base url
     */
    virtual porting::string getFullBaseURL() const;

    /** Convert all adaptationSet's in this period into ExtMediaStreamData
     * entries and return that information
     *
     * @param[in] segmentRequestInfo Contains desired/target segment index
     * @param[in,out] Vector of ExtMediaStreamData entries in(empty) out(populated)
     * @param[optional] skipIframeStream to exclude iframe from result ExtMediaStreamData, default value false
     *
     * @return The current adaptationSet's as ExtMediaStreamData
     */
    void getAllStreamData(SegmentRequestInfo &segmentRequestInfo,
                     porting::vector<ExtMediaStreamData> &extMediaStreamData,
                     bool skipIframeStream = false);

    /** Check if this period contains all needed data to allow the HOST to
     * select the active stream suite.
     *
     * @return The current adaptationSet's as ExtMediaStreamData
     */
    bool checkStreamData() const;

    /**
     * @return A flag indicating that this structure seems valid
     */
    bool isValid() const;

    /**
     * Return the value of id attribute  of this period
     * @return The id of this period (in constants::attrNameId)
     */
    const porting::string& getId() const { return m_id; }

    /**
      * Returns a variable of type structure PeriodID, which helps build routing info.
      * m_id parameter of this structure variable is same as attribut constants::attrNameId
      * of assocaited period.
      * @returns a variable of structure PeriodID.
      */
    PeriodID getMatchingId() const;

    /**
     * Check if the given content type is present in the stream
     * @param[in] contentType Content type string to match
     * @param[in] mediaFlags Flags of the content type to match
     */
    DashAdaptationSetID  matchContentType(const porting::string& contentType, const uint32_t& mediaFlags = 0);
    
    
    /**
     * Check if the iframe adaptation is present in the stream
     * @param[in] trickmodetype Dash trickmode type string to match
     */
    DashAdaptationSetID getIframeAdaptation(const ABR_DASH_TRICKMODE_TYPE trickmodetype);

    /**
     * @param routingInfo The identifying criteria for the stream we want.
     *        If it's empty, the keyIds of all the adaptation sets will be returned
     * @return A list of all entries in ContentProtection default_KID attribute
     */
    porting::vector<porting::vector<unsigned char> > getContentProtectionKeyIds(const DashRoutingInfo& routingInfo) const;
    /**
     * @param routingInfo The identifying criteria for the stream we want
     *        If it's empty, the pssh boxes of all the adaptation sets will be returned
     * @return A list of all entries in ContentProtection pssh element
     */
    porting::vector<porting::vector<char> > getContentProtectionPsshBoxes(const DashRoutingInfo& routingInfo) const;
    /**
      * @param routingInfo The identifying criteria for the stream we want
               If it's empty, the DRM system ids of all the adaptation sets will be returned
      * @return A list of all entries in ContentProtection DRM system Ids
      */
    porting::vector<porting::string> getContentProtectionDrmSystemIds(const DashRoutingInfo& routingInfo) const;

    /**
     * @param routingInfo The identifying criteria for the stream we want
     * @param[out] contentFormat Format of the data within segments in the selected stream
     * @return true if a format was set
     */
    bool getContentFormat(const DashRoutingInfo& routingInfo, ContentFormat &contentFormat) const;

    /**
     * Get All EventStreams in from of ABR_DATE_RANGE_INFO for this period
     * @param dateRangeInfo[in,out] ,Vector of dateRangeInfo entries in, out(populated and added)
     * @Param[In] durationFromStart time relative to the start of the asset
     */
    void getEventStreamList(porting::vector<ABR_DATE_RANGE_INFO> &infoData, DurationMs durationFromStart)const;

    /**
      * Checks if segment list/template/base child element available at period level
      * @return Retruns if segment list/template/base child element available at period level
      */
    bool checkIfSegmentDetailsAvailableAtPeriodLevel() { return m_hasSegmentInfo; }
    /**
      * @param[in] includeRepresentationDetails Whether this function return value should include all representation details
      *                                         pertaining to this period.
      * @param[in] iframeOnly Defautls to false. When enabled return value should have only adaptations and representations
      *                                         with iframe essential property.
      * @return Returns details about all representations pertaining to this period.
     */
    porting::vector< DashRoutingInfo > getAdaptationSetList(bool includeRepresentationDetails, bool iframeOnly = false) const;

    /**
      * @param[in] routingInfo A given representation to which id need to be assigned.
      * @param[in] id  Id to assogn to representation passed as first parameter
      */
    void assignInternalId(const DashRoutingInfo& routingInfo, int id);

    /**
     * Used to directly copy an existing map over to be used as
     * is. Usually applies to live streaming where dead period resurruction and segment
     * alignment happens. The mapping there (resurrected period) can be used as-is.
     *
     * @param streamIdMap Map to copy over to the period to be used as-is.
     */
    void setStreamIdMap(DashStreamIdMap& streamIdMap);

    /**
     * Creates the stream id based on an existing map trying to retain
     * the stream ids while fitting the adaptation sets of this period.
     *
     * @param streamIdMap Main basis map for updating adaptation set to streamid mapping
     */
    void updateStreamIdMap(DashStreamIdMap& streamIdMap);

    /* Return reference to stream ID mapper.
     */
    DashStreamIdMap& getStreamIdMapper() { return m_streamIdMapper; }

    UtcTimeInstant getAvailabilityStartTime () const;

    UtcTimeInstant getNow() const;

    ABR_ASSET_TYPE getAssetType() const;
private:

    void limitSegmentCountForSynchrony();

    /// typedef an iterator to walk through my adaptation sets
    typedef porting::vector<porting::shared_ptr<DashAdaptationSet> >::const_iterator AdaptationSetIter;

    /// My parent MPD
    const DashMPD &m_dashMPD;

    /// A vector of all adaptation sets in the period
    porting::vector<porting::shared_ptr<DashAdaptationSet> > m_adaptationSets;

    /// Any SegmentInfo residing at this level
    porting::shared_ptr<DashSegmentInfo> m_dashSegmentInfo;

    /// The specified period duration (Period@duration in milliseconds)
    Primitive<porting::uint64_t> m_durationMs;

    /// The calculated period duration (from SegmentTimeline in milliseconds)
    Primitive<porting::uint64_t> m_calculatedDurationMs;

    /// Value of constants::attrNameStart under period element
    Primitive<porting::uint64_t> m_startTimeNs;

    /// Value of constants::attrNameDuration under period element
    Primitive<porting::uint64_t> m_durationNs;

    /// The Period@id
    porting::string m_id;

    // A vector of all events in the EventStream event
    porting::vector<porting::shared_ptr<DashEventStream > >  m_eventStream;

    // typdef an iterator to walk through my EventStream
    typedef porting::vector<porting::shared_ptr<DashEventStream> >::const_iterator EventStreamIter;

    //If the period contains SegmentTemplate/SegmentList/SegmentBase element, then this variable would be set to true
    bool m_hasSegmentInfo;

    /// Period local mapping of adaptation set attributes to
    /// stream_ids.
    DashStreamIdMap m_streamIdMapper;
};

/**
 * A dead Period is one that has been removed from the MPD
 * This Ghost accumulates the duration and segment counts of the deceased periods
 */
class GhostPeriod : public Allocatable
{
public:
    GhostPeriod();

    /**
     * Copies the AdaptationSet and Representation details from a period and adds them to this object
     * Accumulates segment counts and duration (assuming AdaptationSet and Representation remain the same)
     * @param period DashPeriod to extract details from
     */
    void copyDetailsFromPeriod(const DashPeriod& period);

    /**
     * Return the count of segments in the period for the specified adaptation set
     * @param adaptationSetID The identifying criteria for the AdaptationSet we are interested in
     * @return the number of segments found
     */
    unsigned int getSegmentCount(const DashRoutingInfo& routingInfo = DashRoutingInfo()) const;
    /**
     * Return the duration of this period
     * @return The duration of this period (in milliseconds)
     */
    porting::uint64_t getDuration() const { return m_durationMs; }

private:
    /// The accumulated duration
    Primitive<porting::uint64_t> m_durationMs;

    /// A vector of all adaptation sets in the period
    porting::vector<porting::shared_ptr<GhostAdaptationSet> > m_adaptationSets;
};

} // namespace dash

} // namespace abr

#endif
