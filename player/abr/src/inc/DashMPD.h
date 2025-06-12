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
#ifndef DASHMPD_H
#define DASHMPD_H

#include "AbrCommon.h"
#include "DashCommon.h"
#include "Primitive.h"
#include "PortableObjects.h"
#include "DashRoutingInfo.h"
#include "ByteRangeUri.h"
#include "UtcTimeInstant.h"

namespace abr {

// Forward declarations of porting::xml classes
namespace porting {
    class XMLDocument;
}

// Forward declaration of abr::detail::BasePosition
namespace detail {
    struct BasePosition;
}

namespace dash {

// Forward declarations
class DashPeriod;
class DashSegmentInfo;
class DashAdaptationSetKey;
struct DashAdaptationSetID;
struct RepresentationID;
struct SegmentRequestInfo;
class GhostPeriod;

/// A list of profiles, comma-separated in the MPD
typedef porting::list<porting::string> ProfileList;

/// An associating type to carry around segment info with one ore more
//  externally applicable meta info.
struct AssociatedDashSegmentInfo {
    unsigned long index;
    DurationMs duration;
    porting::shared_ptr<DashSegmentInfo> segmentInfo;
};

/// Map from 'absolute segment index' -> ('index relative to period', 'segment info')
// Used by DashMPD::getSegmentInfoForSegmentIndexRange.
typedef porting::map<unsigned long, AssociatedDashSegmentInfo> IndexToSegmentInfoMap;

/**
 * A class to wrap the entire MPD
 */
class DashMPD : public DashCommon, public Allocatable {
    friend class DashSegmentTemplateTest;

public:
    /**
     * Constructor
     * @param documentLocation The location of the MPD
     * @param livePointGuardMs The guard to apply to live assets
     */
    DashMPD(const porting::string &documentLocation, DurationMs livePointGuardMs);

    /**
     * Parse the dash mpd document
     * @param[in] doc The document to parse
     * @param[in] responseTime The timestamp the document was downloaded at in UTC format
     */
    bool parse(const porting::vector<char> &doc, const porting::string& responseTime);

    /**
     * Access the validity flag
     * @return A flag indicating that this MPD is valid
     */
    bool isValid() const;

    /**
     * Return the value of MPD@minimumUpdatePeriod in milliseconds
     * @return the value of m_minimumUpdatePeriod in milliseconds
     */
     porting::uint64_t getMinimumUpdatePeriodMs() const;

    /**
     * Return the MPD@mediaPresentationDuration attribute
     * @return the MPD@mediaPresentationDuration attribute
     */
    porting::uint64_t getMediaPresentationDuration() const;

    /**
     * Return the delta between the now epoch and the published value of
     * MPD@availabilityStartTime. If no availabilityStartTime is present,
     * this will return 0.
     * @return the elapsed mSec since availabilityStartTime
     */
    porting::uint64_t getLiveElapsedAvailabilityMs() const;
    /**
     * Return the delat between the new epoch and the published value of
     * MPD@publishTime. If no publishTime is present, this will return 0.
     * @return the elapsed mSec since publishTime.
     */
    porting::uint64_t getEpochTimeElapsedSinceMpdPublishTime() const;

    /**
     * Return the published value of availabilityStartTime.
     * @return availability start time
     */
    porting::uint64_t getAvailabilityStartTime() const;

    /**
     * Return value of publishTime
     * @return publish time
     */
    porting::uint64_t getPublishTime() const;

    /**
     * Return current time point used for interpreting the segment reference times.
     * Its usually taken from the HTTP response headers.
     * @return the 'now' time.
     */
    const UtcTimeInstant& getNow() const;

    /**
     * Return the value of MPD@timeShiftBufferDepth in milliseconds.
     * If no timeShiftBufferDepth is present, this will return 0.
     * @return timeShiftBufferDepth in milliseconds
     */
    porting::uint64_t getTimeShiftBufferDepthMs() const;

    /**
     * Return the asset type of this asset
     * @return the asset type of this asset
     */
    ABR_ASSET_TYPE getAssetType() const;

    /**
     * Get the duration of the entire MPD (in milliseconds)
     * @param onlyCountTimeInMPD If true, only the segments available in the most recent MPD update are counted,
     *     if false this will count the durations of periods that were seen but have now been removed from the MPD
     * @return the duration of the entire MPD (in milliseconds)
     */
    porting::uint64_t getDuration(bool onlyCountTimeInMPD = true) const;

    /** Return the count of segments which are being maintained by the
     * server. A feature of DASH is the ability for the server to publish a
     * finite and sliding window of available segments. The manifest attribute
     * in question is the "timeShiftBufferWindow", and it specifies how long a
     * segment will be kept around on the server. This method returns the number
     * of such persistent segments for a given routing information.
     *
     * @return number of persistent segments
     */
    uint32_t getSegmentsHeldByServer(const DashRoutingInfo& routingInfo) const;

    /**
     * Return the count of segments across all periods for the specified stream
     * @param routingInfo The identifying criteria for the stream we are interested in
     * @return the number of segments referenced in the MPD
     */
    unsigned int getSegmentCount(const DashRoutingInfo& routingInfo) const;

    /**
     * Return the average duration of each chunk in ms
     * @param routingInfo The identifying criteria for the stream we are interested in
     * @return the average duration of each chunk in ms
     */
    int getChunkLengthMs(const DashRoutingInfo& routingInfo) const;
    /**
     * Check if the stream is sub-segment VOD
     * @param routingInfo The identifying criteria for the stream we are interested in
     * @return True if it is sub-segment VOD
     */
    bool isSubsegmentVOD(const DashRoutingInfo& routingInfo) const;
    /**
     * Return the parsed chunk range indicated in the MPD file.
     * @param routingInfo The identifying criteria for the stream we are interested in
     * @param startChunk The start chunk number
     * @param endChunk The end chunk number
     */
    void getSegmentRange(const DashRoutingInfo& routingInfo, unsigned long &startChunk, unsigned long &endChunk) const;

    /**
     * Return the iframe segment range of all the periods in the MPD file.
     * @param rangeInfo Structure used to store range info of each period.
     */
    void getIframeSegmentRange(porting::vector<ABR_SEGMENT_INIT_INFO>& rangeInfo);

    /**
     * Gets a list of all the subchannels available
     * @param routingInfo The identifying criteria for the stream we are interested in
     * @param[in] subChanCollection: A vector to store the subchannel specifics in.
     */
    void getFullSubChannelDetails(const DashRoutingInfo& routingInfo, porting::vector<ABR_SUBCHANNEL_DETAIL> &subChanCollection) const;

    /**
     * Generate a URI for an asset given some details
     * @param[in] routingInfo The identifying criteria for the stream we want
     * @param[in,out] segmentRequestInfo Contains information about the required segment
     * @return The URI of the asset to be retrieved
     */
    ByteRangeUri generateURI(const DashRoutingInfo& routingInfo, SegmentRequestInfo &segmentRequestInfo, bool &valid) const;

    /**
     * Generate a URI for an Initialization asset given some details
     * @param[in] routingInfo The identifying criteria for the stream we want
     * @param[in,out] segmentRequestInfo Contains information about the required segment
     * @return The Dash Initialization Segment URI
     */
    ByteRangeUri generateInitURI(const DashRoutingInfo& routingInfo, SegmentRequestInfo &segmentRequestInfo) const;

    /**
     * Generate a URI for a segment index given some details
     * @param[in] routingInfo The identifying criteria for the stream we want
     * @param[in,out] segmentRequestInfo Contains information about the required segment
     * @return The Dash Initialization Segment URI
     */
    ByteRangeUri generateIndexURI(const DashRoutingInfo& routingInfo, SegmentRequestInfo &segmentRequestInfo) const;

    /**
     * Deliver index segment to the target SegmentInfo object
     * @param[in] routingInfo The identifying criteria for the stream we want to set the index to
     * @param[in] indexSement The raw bytes containing segment index
     */
    bool setIndexSegment(const DashRoutingInfo& routingInfo, porting::shared_ptr<porting::vector<char> > indexSegment);
    /**
     * Check if index segment is ready
     * @param routingInfo The identifying criteria for the stream we want to check
     * @return True if index is ready
     */
    bool isIndexSegmentReady(const DashRoutingInfo& routingInfo) const;
     /**
     * Get the segmentIndex corresponding to the specified seek position (the segment in which the seek position occurs)
     * @param routingInfo The identifying criteria for the stream we want
     * @param seekPosMs The seek position we want to get to in milliseconds
     * @return The index of the corresponding segment
     */
    unsigned long getSegmentIndexForSeekPosition(const DashRoutingInfo& routingInfo, const porting::uint64_t seekPosMs) const;


    /** Get next segment index in sequence if we were to skip given number of periods
     * including a skip to the end of a period if one is in the middle.
     *
     * When the skipping results in the next segment being outside the valid segment range, it (toIndex) would be set to
     * 1+'end value' in forward direction, while in the reverse direction the toIndex will not be updated.
     *
     * @param[in] routingInfo The routing info to use for selecting representation exactly or fuzzily.
     * @param[in] fromIndex The segment index relative to which the final index is is to be computed.
     * @param[in] periodSkipCount Number of periods to skip including the one to which fromIndex belongs
     *  passing 0 sets toIndex to the value of fromIndex as is.
     * @param[in] forward true indicates forward direction, false indicates reverse direction.
     * @param[out] toIndex The index after the required skips are evaluated. It will be unchanged if the target
     *  index is found to be falling out of range or invalid for any other reason.
     * @param[out] toPeriod The ID of the period to which the toIndex belongs. Might be set to "" if the target segment
     *  falls off the segment range. Would not be set if the fromIndex was invalid.
     */
    void getSegmentIndexSkippingPeriods(const DashRoutingInfo& routingInfo,
                                        const unsigned long fromIndex,
                                        const int periodSkipCount,
                                        bool forward,
                                        unsigned long &toIndex,
                                        porting::string &toPeriod) const;

   /**
     * Return the seek position to request for a given segment segment index relative to the start of the asset.
     * @param routingInfo The identifying criteria for the stream we want
     * @param segmentIndex The segment id to return the seek offset for.
     * @param[out] The seek position for the given segment index (in DashMPD::m_durationTimescale units)
     * @return true for success. False otherwise.
     */
    bool getSeekPositionForSegmentIndex(const DashRoutingInfo& routingInfo, const unsigned int segmentIndex, porting::uint64_t& duration) const;

    /**
     * Construct the base url at this element
     * @return The base url
     */
    virtual porting::string getFullBaseURL() const;

    /**
     * Returns an accurate duration for a specific chunk, or 0 if one can not be attained.
     * @param[in] routingInfo The identifying criteria for the stream we want
     * @param[in] segmentIndex The Index of the chunk within the whole MPD, whos duration you require.
     * @return The duration of the chunk specified in milliseconds, or 0;
     */
    porting::uint64_t getAccurateSegmentDurationMs(const DashRoutingInfo& routingInfo, const unsigned long segmentIndex) const;

    porting::uint64_t getSegmentStartTime(const DashRoutingInfo& routingInfo, const unsigned long segmentIndex) const;

    /**
     * Find the segment index within the MPD given a bandwidth and segment URL
     * @param[in] routingInfo The identifying criteria for the stream we want
     * @param[in] segmentURL The segmentURL we are looking for
     * @param[out] The associated segment index
     * @return A flag indicating that the segment was found
     */
    bool getSegmentIndex(const DashRoutingInfo& routingInfo,
                         const porting::string &segmentURL,
                         unsigned long &segmentIndex) const;

    /** Convert all available adaptationSet's in the current period into
     * ExtMediaStreamData entries and return that information
     *
     * @param[in] segmentRequestInfo Contains desired/target segment parameters
     * @param[in,out] Vector of ExtMediaStreamData entries in(empty) out(populated)
     * @param[in] routingInfo The routingInfo that should drive the
     *                        segment index excursion while
     *                        enumerating stream info (set to 'default').
     * @param[optional] skipIframeStream to exclude iframe from result ExtMediaStreamData, default value false
     *
     * TODO: To set the routingInfo to a saner 'default'.
     *
     * @return The current adaptationSet's as ExtMediaStreamData
     */
    void getAllStreamData(SegmentRequestInfo &segmentRequestInfo,
                          porting::vector<ExtMediaStreamData> &extMediaData,
                          const DashRoutingInfo& routingInfo = DashRoutingInfo(),
                          bool skipIframeStream = false);

    /** Check if this manifest contains all needed data to allow the HOST to
     * select the active stream suite.
     * @return true if this manifest contains complete stream data
     */
    bool checkStreamData() const;

    /**
     * Return the list of profiles this MPD conforms to
     *
     * @return the dash mpd profile(s)
     */
    const ProfileList &getProfiles() const {
        return m_profiles;
    }

    /**
     * Check if the given content type is present in the stream
     * @param[in] contentType Content type string to match
     * @param[in] nextPeriodId PeriodID within which a match needs to be searched.
     * @param[in] mediaFlags Flags of the content type to match
     */
    DashAdaptationSetID  matchContentType(const porting::string& contentType, size_t& matchingPeriodCount, const porting::string* nextPeriodId = NULL, const uint32_t& mediaFlags = 0);

    /**
     * @param routingInfo The ID of the stream we are seeking within
     * @param segmentIndex The segment we are interested in
     * @returns true if this is the first segment in a period (assumes a new period indicates a discontinuity)
     */
    bool isSegmentFirstAfterDiscontinuity(const DashRoutingInfo& routingInfo, const unsigned long segmentIndex) const;

    /**
     * 'Getter' for the mpd@suggestedPresentationDelay attribute, which determines the desired tune distance from server edge
     * Returns 0 if no value was present in the mpd.
     */
    porting::uint64_t getSuggestedPresentationDelayMs() const;

    /**
     * 'Getter' for the mpd@minBufferTime attribute, contributes to desired tune distance from server edge
     * Returns 0 if no value was present in the mpd.
     */
    porting::uint64_t getMinBufferTimeMs() const;

    /**
     * @param routingInfo The identifying criteria for the stream we want
     * @return A list of all entries in ContentProtection default_KID attribute
     */
    porting::vector<porting::vector<unsigned char> > getContentProtectionKeyIds(const DashRoutingInfo& routingInfo) const;
    /**
     * @param routingInfo The identifying criteria for the stream we want
     * @return A list of all entries in ContentProtection pssh element
     */
    porting::vector<porting::vector<char> > getContentProtectionPsshBoxes(const DashRoutingInfo& routingInfo) const;
    /**
      *  @param routingInfo The identifying criteria for the stream we want
      *  @return A list of all Drm System Ids.
      */
    porting::vector<porting::string> getContentProtectionDrmSystemIds(const DashRoutingInfo& routingInfo) const;

    /**
     * extractes the ContentFormat for a particular stream, allows distinguishing of TTML xml data and ISO BMFF encapsulated TTML xml data
     * @param routingInfo The identifying criteria for the stream we want
     * @returns Format of the data within segments on this AdaptationSet
     */
    ContentFormat getContentFormat(const DashRoutingInfo& routingInfo) const;

    /**
     * Get All EventStreams in from of ABR_DATE_RANGE_INFO from all periods
     * @param dateRangeInfo[in,out] ,Vector of dateRangeInfo entries in(empty), out(populated and added)
     * @param additionalOffset[in] Time offset specifiable by the
     *   protocol layer to add to the event stream times. Typically
     *   availability start time is passed for live (dynamic with timeshift buffer)
     */
    void getEventStreamList(porting::vector<ABR_DATE_RANGE_INFO> &dateRangeInfo, DurationMs additionalOffset);

    /**
      * Get the relevant label/routing information for a given segment.
      *@param routingInfo[in] Routing info to reference index.
      *@param referenceIndex[in] Inex of the current segment for which information is available
      *@param targetIndex Segment for which information is requested.
      * @returns routing information for traget segment.
      */
    DashRoutingInfo findRoutingInfoByIndex(const DashRoutingInfo& routingInfo, const unsigned long referenceIndex, const unsigned long targetIndex) const;

    /**
      * Get the routing info details for a given segment (identified by period, adaptation and rep Id)
      * @param routingInfo[in] Generated out of period id, adaptation id and rep id, generated from label
      * @returns routing information for required segment
     */
    DashRoutingInfo findRoutingInfoById(const DashRoutingInfo& routingInfo) const;

    /**
      * Get the segment index for a given duration for a content type irrespective of routing information.
      * This function is usefule when the subchannels across periods are not same, thus current routing info
      * can not be used to deduce a segment assocuated with the given seek time.
      * In this case the supplied routing info will be used to get the adaptation set to use.
      * In the case that only a single representation exists then the representation supplied in the routing information
      * will also be used.
      *
      * The basis of interpretation of the seek position (seekPosMs) and that of the segment index returned will be controlled by
      * the `flags` parameter.  @see DashCommon::ControlFlags
      *
      * @param seekPosMs[in] Requested seek position in milliseconds.
      * @patam startingRoutingInfo[in] The starting routing info, containing adaptation set and representation .
      * @param timeUntilSegment[out] Start time for identified segment.
      * @param leadDirection The direction in which to snap the picked segment ID in case it
      *  position provided is close to edge of segments. It will not 'snap' in case this param is set
      *  to 0 (default). The snap 'margin' is as many milliseconds as there are periods.
      * @param extraFirstPeriodOffset Time in ms to remove from the provided seekPosMs. Typically this could be on account of
      *  unavailable segments for audio or subtitle streams at the start of presentation.
      * @param flags[in] Flags controlling the interpretation of seekPosMs and basis of the segment index returned.
      *
      * @returns identified segment index for requested seek position.
      */
    unsigned long findSegmentIndexByTime(const porting::uint64_t seekPosMs,
                                         const DashRoutingInfo& startingRoutingInfo,
                                         porting::uint64_t& timeUntilSegment,
                                         const int leadDirection,
                                         const DurationMs extraFirstPeriodOffset,
                                         const ControlFlags flags) const;
    /**
      * Get presentation timeline for a given Dash segment. Presentation time line for a given segment
      * is Period_start_time + ((s@t - presentationTimeOffset)/timescale);
      * @param routingInfo[in] Routing info to reference index.
      * @param segmentIndex Segment for which presentation time line is requested.
      * @returns presentation time line for requested segment.
     */
    porting::uint64_t getSegmentPresentationTimeline(const DashRoutingInfo& routingInfo, const unsigned long segmentIndex, bool addAST) const;

    /**
      * @brief Sets the trick mode type. This should set to
      * ABR_DASH_TRICKMODE_WITH_IFRAMEONLY_SEGMENTS when trick mode is using I-frame stream.
      * @param trickModeType is ABR_DASH_TRICKMODE_WITH_IFRAMEONLY_SEGMENTS to use i-frame adaptation.
      * set ABR_DASH_TRICKMODE_WITH_REGULAR_SEGMENTS to disable it.
      */
    void setDashTrickModeType(const ABR_DASH_TRICKMODE_TYPE dashTrickModeType) { m_dashTrickModeType = dashTrickModeType;}

    /**
      * @brief Gets the trick speed option.
      * @return true if the trick speed option is enabled. False otherwise.
      */
    ABR_DASH_TRICKMODE_TYPE getDashTrickModeType() const { return m_dashTrickModeType;}

    /**
      *@brief Get the segment duration for the stream specified as routing info.
      *@param routingInfo[in] Routing info to reference stream
      *@returns segment duration for this routing info.
      */
    porting::uint64_t getAverageSegmentDuration(const DashRoutingInfo& routingInfo);

    /**
     * @brief Get the median segment duration.
     * It works only for SegmentInfo types where the durations are
     * available (i.e. not SegmentBase)
     *
     * @param [in] routingInfo Routing info to reference stream
     * @param [in] limit A cap on the segments to use for finding the median.
     * @returns median segment duration for given routing info.
     */
    porting::uint64_t getMedianSegmentDuration(const DashRoutingInfo& routingInfo, size_t limit);
    /**
      * @brief get the total number of periods
      * @returns total number of periods present in the mpd
      */
    size_t getNumberOfPeriods() const;

    /**
      * @brief searches for the period and calculates the absolute time.
      * @param[in] period The period using which time has to be calculated.
      * @param[in] timeInMilliseconds time to be added to start time of period
      *
      *@return calculated absolute time from the period
      */
    porting::uint64_t getAbsoluteTimeFromPeriod(porting::string& period, porting::uint64_t timeInMilliseconds);

    /**
     * Returns list of URIs available in MPD.Location elements.
     */
    const porting::vector<porting::string>& getManifestRefreshUrls() const { return m_mpdReloadUrls; }

    /**
     * Similar to DashMPD::getSegmentInfoBySegmentIndex() but for a range of indices.
     *
     * WARNING: This 'rasterizes' the segment info so is suitable only
     * for live MPDs with reasonable segment count. Because of this it
     * needs a limit on the number of segments for which it builds the
     * map. If the range indicates more than the limit the data would
     * be returned for the 'limit' segment towardds the end of the range.
     *
     * @param[in] routingInfo The identifying criteria for the stream we want
     * @param[in] start starting index for range to grab the segmentinfo items for.
     * @param[in] end   ending index for range to grab the segmentinfo items for.
     * @param[in,out] segmentInfo map from 'segment index' -> ('index relative to period', segment info)
     * @param[in] limit limit the data to provided number of. DONT set default value so that the
     *                  callers are mindful the limit problem.
     * @return Total number of segments for which info was loaded to the map (segmentInfo).
     */
    unsigned int getSegmentInfoForSegmentIndexRange(const DashRoutingInfo &routingInfo,
                                                    unsigned long start, unsigned long end,
                                                    IndexToSegmentInfoMap &segmentInfo,
                                                    const size_t limit) const;

    DashStreamIdMap& getStreamIdMapper() { return m_streamIdMapper; }

  private:

    /**
      *Get the matching representation requested by input paramerer.
      *@param routingInfo[in] The identifying criteria for the stream we are interested in
      *@param period[in] Try to check if this period has required match
      *@returns matching representation
      */
    DashRoutingInfo findMatchingRepresentation(const DashRoutingInfo& info, const DashPeriod* period) const;


    /**
     * Return the segmentInfo object associated to a particular routing information, representation and segment index
     * @param[in] routingInfo The identifying criteria for the stream we want
     * @param[in,out] segmentRequestInfo populated with the index of the required segment.
     * @param[in] fromFirstPlaylistEverSeen if false segment index calculated based on active segment range.
     * @return The related segmentInfo object
     */
    porting::shared_ptr<DashSegmentInfo> getSegmentInfoBySegmentIndex(const DashRoutingInfo& routingInfo,
                                                                      SegmentRequestInfo &segmentRequestInfo,
                                                                      bool fromFirstPlaylistEverSeen=false,
                                                                      bool includeExpiredSegments=true) const;

    /// typdef an iterator to walk through my periods
    typedef porting::vector<porting::shared_ptr<DashPeriod> >::const_iterator PeriodIter;

    /// A validity flag to indicate that the MPD structure seems sound
    Primitive<bool, false> m_valid;

    /// The duration of the MPD (in milliseconds)
    Primitive<porting::uint64_t> m_mediaPresentationDurationMs;

    /// The value of the MPD@minBufferTime attribute
    Primitive<porting::uint64_t> m_minBufferTimeMs;

    /// The value of the MPD@profiles attribute, split on comma-separated values
    ProfileList m_profiles;

    /// A vector of all periods in the MPD
    typedef porting::vector<porting::shared_ptr<DashPeriod> > PeriodList;
    PeriodList m_periods;

    /**
     * When we reload the MPD, we update any periods we have already seen with new information
     * this should only add segments to the last period we knew about.
     * If a period is removed, we need to remember some duration and indexing information to
     * ensure that segment indexes remain stable.
     * The Ghost period stores the remnents of the dead periods that have been removed from the MPD.
     * If we never see any periods get removed then this is empty/null.
     */
    porting::shared_ptr<GhostPeriod> m_ghostPeriod;

    /// The asset type (live, VOD or growing VOD)
    ABR_ASSET_TYPE m_assetType;

    /// The value of MPD@minimumUpdatePeriod (in constants::m_durationTimescale)
    Primitive<porting::uint64_t> m_minimumUpdatePeriodMs;

    /// The document location
    porting::string m_documentLocation;

    /// The time (in ms) of the start of the asset
    UtcTimeInstant m_availabilityStartTimeMs;

    /// Duration that the server will keep old segments before deleting them.
    Primitive<porting::uint64_t, 0> m_timeShiftBufferDepthMs;

    /// Time (in ms) the manifest was last updated
    UtcTimeInstant m_publishTimeMs;

    /// The representative 'current' time used in interpretation of
    /// the MPD. Currenth the HTTP response time header is used.
    UtcTimeInstant m_nowMs;

    /// Suggested distance from live the client should tune.
    Primitive<porting::uint64_t, 0> m_suggestedPresentationDelayMs;

    /// During live playback, this is the elapsed time since MPD@availabilityStartTime
    Primitive<porting::uint64_t> m_liveElapsedAvailabilityMs;

    /// During live playback, this is the elapsed time since MPD@publishTime
    Primitive<porting::uint64_t> m_gapBetweenCurrentAndPublishedTime;

    /// Indicates if the trick modes option is enabled
    Primitive<ABR_DASH_TRICKMODE_TYPE, ABR_DASH_TRICKMODE_WITH_REGULAR_SEGMENTS> m_dashTrickModeType;

    /// MPD reload URLs - loaded from one ore more 'Location' elements.
    porting::vector<porting::string> m_mpdReloadUrls;

    DashStreamIdMap m_streamIdMapper;
};

} // namespace dash

} // namespace abr

#endif
