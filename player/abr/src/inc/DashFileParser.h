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
#ifndef DASHFILEPARSER_H
#define DASHFILEPARSER_H

#include "AbrCommon.h"
#include "BandwidthPolicy.h"
#include "DashAdaptationSetID.h"
#include "DashRoutingInfo.h"
#include "FileParserBase.h"
#include "ParserRegister.h"
#include "Primitive.h"

namespace abr {

// Forward declarations
class AssetDetail;
class DeliveryMode;
class IFileParserVisitor;

namespace dash {

// Forward declarations
class DashSegmentInfo;
class DashMPD;
struct DashSegmentRange {
    unsigned long start, end;
    operator ABR_SEGMENT_RANGE() const { ABR_SEGMENT_RANGE r = { true, start, end }; return r; }
};

/**
 * Base class of parsers for pointer files and DASH files
 */
class DashFileParser : public FileParserBase {
    friend class DashFileParserTest;
public:

    /**
     * @brief The ReloadContext struct
     * Context for the execution of isReloadRequired
     */
    struct ReloadContext {
        /**
         * @brief currentTime  The current time in ms
         */
        const AbsoluteTimeValue& currentTime;
        /**
         * @brief lastReadTime The time the manifest file was last read
         */
        const AbsoluteTimeValue& lastReadTime;
    };

    /**
     * Constructor
     * @param fileLocation The URL of the file to load.
     * @param fileName The name of the file being loaded.
     * @param manifestFileType The type of the document to be parsed (m3u or m3u8).
     * @param livePointGuardMs The live point guard to use.
     * @param ptsBurstAdaptationMs The pts burst adaptation to use
     * @param sessionType The session type eg live, NRT etc.
     */
    DashFileParser(
        const porting::string &fileLocation,
        const porting::string &fileName,
        const ParserRegister::TokenType manifestFileType,
        const DurationMs livePointGuardMs,
        const short ptsBurstAdaptationMs,
        const ABR_SESSION_TYPE sessionType);

    ~DashFileParser();

    //See FileParserBase
    virtual bool parseDocument(const porting::vector<char> &doc,
                               const porting::string &filePath,
                               const porting::string& responseTime,
                               const porting::string &lastBitrate = "");

    /**
     * This method is just extension of above parseDocument to get currentPeriodId on manifest reload.
     * because Default Video Adaptation will be set based on current period.
     */

    bool parseDocument(const porting::vector<char> &doc,
                       const porting::string &filePath,
                       const porting::string &responseTime,
                       const porting::string &lastBitrate,
                       const porting::string *currentPeriodId);

    /**
     * entry point for visitor pattern to disambiguate the type..
     * @param IFileParserVisitor will implement an specific operation to be applied on DashFileParser
     *
     */
    void accept(IFileParserVisitor& visitor);

    /**
     * Return the parsed asset type from the MPD file.
     * @return The asset type
     */
    virtual ABR_ASSET_TYPE getAssetType() const;

    /**
     * Return the parsed chunk range indicated in the MPD file.
     * @param startChunk The start chunk number
     * @param endChunk The end chunk number
     * @param labelledBitrate This parameter is unused in Dash
     * @param requestPreviousPlaylist This parameter is not implemented in Dash
     */
    virtual void getSegmentRange(unsigned long &startChunk, unsigned long &endChunk, const porting::string& labelledBitrate, const bool requestPreviousPlaylist = false) const;

    /**
     * Return the parsed chunk range indicated in the MPD file.
     * @param labelledBitrate This parameter is unused in Dash
     * @param requestPreviousPlaylist This parameter is not implemented in Dash
     * @retrun startChunk,endChunk active segment range in MPD file.
     */
    virtual DashSegmentRange getSegmentRange(const porting::string &streamLabel, const bool requestPreviousPlaylist =false) const ;

    /**
     * Returns the requested Iframe Segment range for the entire MPD.
     * This builds and stores a mapping of time interval multiple against an Iframe Segment Id.
     * @param[in] streamLabel current video stream label
     * @param[in] timeInterval Basic interval requested by the host.
     * @param[in] assetDuration Duration of the asset.
     * @param[out] rangeInfo requested Iframe segment range info
     * @param[out] uriList list of Init URI's
     * @param[out] iframeSegmentList mapping of timeinterval multiple against the Iframe Segment Id.
     */
    virtual void getIframeSegmentRange(const porting::string &streamLabel,
                                       DurationMs timeInterval,
                                       DurationMs assetDuration,
                                       porting::vector<ABR_SEGMENT_INIT_INFO>& rangeInfo,
                                       porting::vector<porting::string>& uriList,
                                       porting::vector<ABR_IFRAME_SEGMENT_INFO>& iframeSegmentList);

    /**
    * Query URI's for the requested segment's, either a range or a list. Response to this query will be through _handleSegmentUriDetails callback.
    * @param[in] uriRequestInfo List or range of segments for which URI's are being queried.
    * @param[out] uriList return a list of URI's
    * @param[out] uriListRef return a list of references to the uri list.
    * @param[in] streamLabel current video stream label
    * @param[in] iframeList mapping of timeinterval multiple against the Iframe Segment Id.
    */
    virtual void getIframeDetails(ABR_URI_REQUEST_INFO &uriRequestInfo,
                                  porting::vector<porting::string>& uriList,
                                  porting::vector<ABR_URI>& uriListRef,
                                  const porting::string &streamLabel,
                                  porting::vector<ABR_IFRAME_SEGMENT_INFO>& iframeList);

    /**
     * This function maps the incoming time to the nearest Iframe SegmentId.
     * @param[in] streamLabel current video stream label
     * @param[out] segmentId Calculated segment ID which is mapped to the nearest timeInterval.
     * @param[in] targetTime time against which this the SegmentId is being checked.
     * @param[out] timeFromStartOfBuffer time from the start of the buffer for the calculated SegmentId.
     */
    void mapSegmentIdtoNearestInterval(const porting::string &streamLabel,
                                       unsigned long& segmentId,
                                       DurationMs targetTime,
                                       DurationMs& timeFromStartOfBuffer);

    /**
     * @param labelledBitrate Used for subtitles which can have a different payload type to the main content
     * @return the segment content-type for this session
     */
    virtual SEGMENT_PAYLOAD_TYPE getSegmentPayloadType(const porting::string& labelledBitrate) const;

    /**
     * Work out and return the average chunk length in ms
     * @param streamLabel This parameter is unused in Dash
     * @return The average chunk length in ms
     */
    virtual DurationMs getSegmentLengthMs(const porting::string &streamLabel) const;

    /**
     * Return the review buffer depth in number of chunks.
     * @param labelledBitrate This parameter is unused in Dash
     * @return The review buffer depth in chunks
     */
    virtual int getReviewBufferDepthInSegments(const porting::string& labelledBitrate) const;

    /**
     *  @see {FileParserBase::generateURI}.
     */
    virtual ByteRangeUri generateURI(const porting::string &baseURL, const porting::string &streamLabel, const unsigned long chunkNumber,
                                     porting::shared_ptr<crypt::DecryptionKey> &decryptionKey, porting::string &manifestUri) const;

    /**
     * Generate a URI for an Initialization segment given some details
     * @param baseURL The base url for the URI to be generated
     * @param bandwidth The required bandwidth of the asset
     * @param chunkNumber The chunk number as recognised by the BufferReceiver
     * @param iframeSegment Set to true if we are requesting for an Iframe URI. Defaults to false
     * @return The Dash Initialization segment URI
     */
    virtual ByteRangeUri generateInitURI(const porting::string &baseURL,
                                            const porting::string &bandwidth,
                                            const unsigned long chunkNumber,
                                            bool iframeSegment = false) const;
    /**
     * Generate a URI for an index box (sidx) given some details
     * @param baseURL The base url for the URI to be generated
     * @param bandwidth The required bandwidth of the asset
     * @return The Dash index segment URI
     */
    ByteRangeUri generateIndexURI(const porting::string &bandwidth) const;

    /*
     * Generate a URI for an asset given some details. This is a DashFileParser specific version which.
     *
     * @param[in] baseURL The base url for the URI to be generated
     * @param[in] streamLabel The label identifies the stream (will be bandwidth for sub channel)
     * @param[in] chunkNumber The chunk number as recognised by the BufferReceiver
     * @param[out] decryptionKey Decryption information for the check as specified in the index file.
     * @param[out] manifestUri Uri of the manifest from which the file was downloaded.
     * @param[out] valid Indicates if the segment is one signalled by the MPD (a.k.a valid, real and "not a phantom").
     * @param[in] iframeSegment If URI being queried is an Iframe segment then this will be set to true. Defaults to false.
     * @returns Absolute, Relative path of the file in a UriPair and the byte-range if exists.
     *
     * @todo Incorporate the iframesegment flag into the label.
     */
    ByteRangeUri generateURI(const porting::string &baseURL, const porting::string &streamLabel, const unsigned long chunkNumber,
                             porting::shared_ptr<crypt::DecryptionKey> &decryptionKey, porting::string &manifestUri, bool &valid, bool iframeSegment=false) const;

    /**
     * Deliver indexSegment to the target SegmentInfo object
     * @param bandwidth The required bandwidth of the asset
     * @param indexSement The raw bytes containing segment index
     */
    bool setIndexSegment(const porting::string &bandwidth, porting::shared_ptr<porting::vector<char> > indexSegment);
    /**
     * Check if segment indexing is ready
     * @param bandwidth The required bandwidth of the asset
     * @return True if index is ready
     */
    bool isIndexSegmentReady(const porting::string &bandwidth) const;

    /**
     * Test the validity of the file
     * @return a flag indicating validity
     */
    virtual bool isValid() const;

    /**
     * @see {FileParserBase::isPlaylistValid}.
     */
    virtual bool isPlaylistValid(const porting::string& labelledBitrate = "") const;

    /**
     * Create and returns the DashRoudingInfo() for the label
     * @param label bandwith of the subchannel
     * @param iframesOnly Set to true if we are requesting for an Iframe segment or URI. Defaults to false
     */
    DashRoutingInfo getRoutingInfo(const porting::string& label, bool iframesOnly = false) const;

    /**
      * Creates and returns relevant label from the input routing information.
      * @param Routing information for a given segment.
     */
    porting::string getLabelFromRoutingInfo(const DashRoutingInfo& routingInfo) const;

    /**
     * Return a flag indicating whether the manifest file needs to be reloaded
     * @param currentTime The current time in ms
     * @param lastReadTime The time the manifest file was last read
     * @return A flag indicating whether the manifest file needs to be reloaded
     */
     bool isReloadRequired(const ReloadContext& context);

     /**
      * Returns the minimum gap between reload requests, or 0 if no reloads should be attempted.
      * - If the stream label is passed and median duration (for that label) is available, and its not a growing vod stream
      * the smaller of median and prescribed min update period is returned.
      * - If the median was not available or not used (growing Vod) the average segment duration is used (if its smaller
      * han the evaluated update period.
      * - In case of VHM project configuration override is used in case the above steps did not arrive at a positive min update period.
      * @param streamLabel used to select the segment duration aggrgate metric to override the mup.
      * @param growingVod indicate if the streaming session is for a growing vod (avoid median computation if it is).
      * @returns effective minimum update period to use.
      */
     DurationMs getMinimumUpdatePeriod(const porting::string &streamLabel = "", bool growingVod=false);

    /**
     * Returns average of all segment's duration
     * @param[in] streamLabel to pick routing info while determining average segment duration
     * @return Average of segments duration for the given stream
     */
     DurationMs getAverageSegmentDuration(const porting::string &streamLabel);

    /**
     * Establish our position within the manifest file
     * @see FileParserBase::reposition for parameters
     */
    virtual bool reposition(const porting::string &lastSegmentURL,const porting::string &streamLabel, porting::shared_ptr<SegmentCount> &segmentCount) const;

    /**
     * Return details of the file extensions that this parser supports.
     * @return A list of file extensions this parser supports.
     */
    static porting::string getExtensionDetails();

    /**
     * Returns the HTTP content-types that this parser supports.
     * @return A map indexed by the content-types supported by this parser.
     */
    static porting::string getContentTypeDetails();

    /**
     * @see FileParserBase::getManifestType
     */
    virtual MANIFEST_FILE_TYPE getManifestType();
    //See fileParserBase
    virtual UriPair getPlaylistUrl(const porting::string& labelledBitrate) const;
    /**
    * Returns how far from live we should tune.
    * @return The number of chunks from live to tune to.
    */
    virtual unsigned long getTuneDistanceFromLive() const;
    //Returns the maximum number of segments we should hold in memory whilst on a live channel.
    virtual unsigned long getMaximumClientUsage() const;
    //See fileParserBase
    virtual bool isAlgorithmicNaming() const;

    /**
     * see FileParserBase
     */
    virtual void populateStreamDetails(porting::vector<ExtMediaStreamData>& extMediaData);

    /** See FileParserBase */
    virtual bool hasCompleteStreamDetail();

    virtual bool isMonolithicManifest() { return true; }

    /**
     * See FileParserBase.h for full definition
     */
    virtual bool getTimeUntilSegment(const porting::string& streamLabel,
                                     unsigned long segmentNo,
                                     DurationMs& timeUntilSegment,
                                     bool iframeSegment = false) const;

    /**
     * See FileParserBase.h for full definition
     */
    virtual void getSegmentByTime(const porting::string &streamLabel,
                                  DurationMs timeUntilSegmentMs,
                                  unsigned long &segmentNo,
                                  bool iframeSegment = false) const;

    /**
      * This function gets all the subchannel pertaining to first period on MPD.
      * @returns all the subchannel found within first period.
      */
    porting::vector<ABR_SUBCHANNEL_DETAIL> getSubchannelDetails();

    /**
      * This function gets all the subchannels pertaining to the period derived from the label
      * @param[in] streamLabel containing information about relevant period.
      * @returns all the subchannel found within period pertaining to label passed as input parameter.
      */
    porting::vector<ABR_SUBCHANNEL_DETAIL> getSubchannelDetails(const porting::string& streamLabel);

    /**
     * @param streamLabel The label used to select a specific representation
     * @returns the sum of all segment durations for this representation
     */
    DurationMs getTotalDuration(const porting::string& streamLabel) const;

    /**
     * Get durations of the last three chunks in the live playlist.
     * @param[in] labelledBitrate The current bitrate
     * @param[out] thirdFromEndChunkDuration Duration of the third chunk from end in the live playlist
     * @param[out] secondFromEndChunkDuration Duration of the second chunk from end in the live playlist
     * @param[out] lastChunkDuration Duration of the last chunk in the live playlist
     */
    void getLastThreeChunksDurations(const porting::string& streamLabel, DurationMs &thirdFromEndChunkDuration, DurationMs &secondFromEndChunkDuration, DurationMs &lastChunkDuration) const;

    /**
     * Given a stream label and there by a selection criteria, this
     * function gets the duration from leading edge of available
     * segments such that it fits whole segments and is the smallest
     * such duration that is greater than or equal to provided (SPD)
     * 'suggestedPresentationDelay'.
     *
     *         |<------- SPD  ------------->|
     *         :                            :
     *         :                            :
     * - - -+-------+---------+-------+-----+- -
     *      | end-3 |  end-2  | end-1 | end | Unavailable
     * - - -+-------+---------+-------+-----+- -
     *      |<----- Return this value ----->|
     *
     * This is currently intended for use for setting review duration
     * in place of using the largest integral multiple of last segment
     * duration that fits the SPD. This appears to help with non-uniform
     * segment sizes in MPD (typical of multi-period dynamically generated
     * assets that undergoes some kind of splicing from different sources).
     *
     * @param [in] streamLabel Label identifying the stream to pick
     * @param [in] suggestedPresentationDelay Distance towards past
     *             from live edge (of available segments)
     *             to consider for selecting the segment.
     *
     * @param [out] offsetOfSegmentAtTimeShiftEdge The start of
     *              selected segment.
     */
    void getOffsetOfSegmentAtTimeShiftEdge(const porting::string& streamLabel, const DurationMs suggestedPresentationDelay, DurationMs &offsetOfSegmentAtTimeShiftEdge, size_t limit) const;

    /**
     * @see FileParserBase::getLivePosition
     */
    bool getLivePosition(const porting::string& labelledBitrate, DurationMs& livePosition, BaseBandwidthPolicy& policy, unsigned long* liveSequenceNumber = NULL) const;
    /**
     * @param streamLabel The label used to select a specific representation
     * @param segmentNo The segment of interest
     * @returns the duration of the specific segment, as listed in the MPD
     */
    DurationMs getSegmentDuration(const porting::string &streamLabel, unsigned long segmentNo) const;

    porting::uint64_t getSegmentStartTime(const porting::string &streamLabel, unsigned long segmentNo) const;

    /**
     * @returns true if this is the first segment after a discontinuity or at the start of a period (each new period is assumed to be a discontinuity)
     * @param streamLabel The label used to select a specific representation
     * @param segmentNo The segment of interest
     */
    bool isSegmentFirstAfterDiscontinuity(const porting::string &streamLabel, unsigned long segmentNo) const;

    /**
     * @param streamLabel The label used to select a specific representation
     * @return A list of all entries in ContentProtection default_KID attribute
     */
    porting::vector<porting::vector<unsigned char> > getContentProtectionKeyIds(const porting::string &streamLabel) const;

    /**
     * @return A list of all entries in ContentProtection default_KID attribute
     */
    porting::vector<porting::vector<unsigned char> > getContentProtectionKeyIds() const;

    /**
     * @param streamLabel The label used to select a specific representation
     * @return A list of all entries in ContentProtection pssh element
     */
    porting::vector<porting::vector<char> > getContentProtectionPsshBoxes(const porting::string &streamLabel) const;

    /**
     * @return A list of all entries in ContentProtection pssh element
     */
    porting::vector<porting::vector<char> > getContentProtectionPsshBoxes() const;
    /**
     * @return A list of all Drm System Ids in ContentProtection element.
     */
    porting::vector<porting::string> getContentProtectionDrmSystemIds() const;

    /**
     * Review buffer depth as defined in the manifest. If no present, or VOD, returns 0 as should not be used.
     */
    DurationMs getReviewBufferDepthMs();

    /**
     * @return "timeShiftBufferDepth" defined in the manifest. If not present returns 0.
     */
    DurationMs getTimeShiftBufferDepthMs();

    /**
     * Availability start time from manifest. If not present 0 is returned
     */
    porting::uint64_t getAvailabilityStartTime();

    /**
     * Publish time from manifest. If not present 0 is returned
     */
    porting::uint64_t getPublishTime();

    /**
     * Get All EventStreams in from of ABR_DATE_RANGE_INFO from MPD
     * @param dateRangeInfo[in,out] ,Vector of dateRangeInfo entries in(empty), out(populated )
     * @param additionalOffset[in] Time offset specifiable by the
     *   protocol layer to add to the event stream times. Typically
     *   availability start time is passed for live (dynamic with timeshift buffer)
     */
    void getEventStreamList(porting::vector<ABR_DATE_RANGE_INFO> &dateRangeInfo, porting::uint64_t additionalOffset);
    porting::string getSegmentLabel(const porting::string& referenceLabel, unsigned long referenceSegmentNo, long offsetToSegment, bool iframeSegment = false);
    porting::string getSegmentLabelByTime(const porting::string& referenceLabel, unsigned long referenceSegmentNo, DurationMs offsetToSegment);
    porting::string getPeriodIdForTheSegment(const porting::string& referenceLabel, unsigned long referenceSegmentNo, bool iframeSegment = false);
    /**
      * This function calls getAllStreamData function from DASH MPD, but passes segment indexspecified
      * by input parameters of this function. Once that is deon getAllStreamData would use this segment
      * index to find period to which this segment belongs and get stream details for identified period.
      * @param referenceSegmentNo[in] Segment for which this information is sought.
      * @param[in/out] extMediaData given an [empty] vector of
      *  ExtMediaStreamData, populated with data extracted from the manifest file
      *
     */
    void populateStreamDetailOfPeriodToWhichThisSegmentBelongsTo(unsigned long referenceSegmentNo, DashRoutingInfo& routingInfo,
                                               porting::vector<ExtMediaStreamData>& extMediaData);
    /**
      * This function gets the period Id of segment id passed as input param and then compares that
      * to first period id MPD.
      * @param referenceSegmentNo: Segment for which period id need to be fetched
      * @param[in] streamLabel Stream(representaion) to use when searching for segment
      * @return If the aforementioned period ids are same.
     */
    bool checkIfFirstPeriodOfMPDIsDifferentToCurrentlyApplicablePeriod(const porting::string &streamLabel, unsigned long referenceSegmentNo);

    /**
      * Get the segment index for a given duration for a content type irrespective of routing information.
      * This function is usefule when the subchannels across periods are not same, thus current routing info
      * can not be used to deduce a segment assocuated with the given seek time.
      *
      * @param seekPosMs[in] Requested seek position in milliseconds.
      * @patam contentType[in] Content type should be as per Clause 4 of RFC 4288.
      * @param timeUntilSegment[out] Start time for identified segment.
      * @param leadDirection[in] The direction in which to snap the picked segment ID in case it
      *        position provided is close to edge of segments. It will not 'snap' in case this param is set
      *        to 0 (default). The snap 'margin' is as many milliseconds as there are periods.
      * @param extraFirstPeriodOffset Time in ms to remove from the provided seekPosMs. Typically this could be on account of
      *        unavailable segments for audio or subtitle streams at the start of presentation.
      * @param flags[in] Flags controlling the interpretation of seekPosMs and basis of the segment index returned. @see
      *        DashCommon::ControlFlags defaults to interpreting seekPosMs as a value from start of MPD (including
      *        expired area of first period).  and returning an index based on start of first playlist (usually start of
      *        ghost period, 0).
      * @returns identified segment index for requested seek position.
      */
    unsigned long getSegmentIndexForGivenSeekPosition(const porting::uint64_t seekPosMs, const porting::string& streamLabel,
                                                      DurationMs& timeUntilDesiredSegmentIndex, const int leadDirection = 0,
                                                      const DurationMs extraFirstPeriodOffset = 0,
                                                      const DashCommon::ControlFlags flags = DashCommon::CF_TIME_REL_PLAYLIST | DashCommon::CF_INDICES_REL_FIRST_PLAYLIST);
    /**
      * Get presentation timeline for a given Dash segment. Presentation time line for a given segment
      * is Period_start_time + ((s@t - presentationTimeOffset)/timescale);
      * @param routingInfo[in] Routing info to reference index.
      * @param segmentIndex Segment for which presentation time line is requested.
      * @param addAST if its true only add the AST
      * @returns presentation time line for requested segment.
      */
    porting::uint64_t getSegmentPresentationTimeline(const porting::string& referenceLabel, const unsigned long segmentIndex, bool addAST);

    /**
      * @brief Sets the trick mode type. This should set to
      * ABR_DASH_TRICKMODE_WITH_IFRAMEONLY_SEGMENTS when trick mode is using I-frame stream.
      * @param trickModeType is ABR_DASH_TRICKMODE_WITH_IFRAMEONLY_SEGMENTS to use i-frame adaptation.
      * set ABR_DASH_TRICKMODE_WITH_REGULAR_SEGMENTS to disable it.
      */
    void setDashTrickModeType(const ABR_DASH_TRICKMODE_TYPE dashTrickModeType);

    /**
      * @brief Gets the trick mode type.
      * @return ABR_DASH_TRICKMODE_TYPE
      */
    ABR_DASH_TRICKMODE_TYPE getDashTrickModeType() const;

    /*
     * @brief Determines whether the given stream label has an adaptation set with an Iframe stream.
     * @param[in] Stream label which needs validation.
     * @param[in] iframesOnly If streamlabel needs to be checked for an Iframe adaptation set then set to true. Defaults to false.
     * @return true if valid label. False otherwise.
    */
    bool checkForIframeAdaptationSet(const porting::string &streamLabel, bool iframesOnly = false) const;

    /**
      * @brief get the total number of periods
      * @returns total number of periods present in the mpd
      */
    size_t getNumberOfPeriods() const;

    /**
     * @brief get MPD@suggestedPresentationDelay
     * @returns MPD@suggestedPresentationDelay
     */
    porting::int64_t getSuggestedPresentationDelay() const;

    /**
     * @brief get MPD@minBufferTime
     * @returns MPD@minBufferTime
     */
    porting::int64_t getMinBufferTime() const;

    /**
     * @brief get epoch time elpased since MPD@publishTime.
     * @returns epoch time elpased since MPD@publishTime in ms.
     */
    porting::uint64_t getEpochTimeElapsedSinceMpdPublishTime() const;

    /**
      * @brief Sets if parser should consider publish time based logic
      * to find if tuning to last segment is possible
      * @param[in] Whether aforementioned logic should be used.
      */
    void setIfTuningToLatestSegmentAllowedForDashLive(int isAllowed);

    /** @brief Checks for presence of sub-segment representation.
     *
     * Uses DashMPD::isSubsegmentVOD() to gauge use of SegmentBase (subsegment) based segment
     * description. The first 'Representation' of the default 'AdaptationSet' is used for this.
     *
     * @return true if the default adaptation set is a sub-segment (SegmentBase) based.
     */
    bool isSegmentbase() const;

    /**
     * Pick the suggested presentation delay from MPD and apply limits
     * from the configurations. i.e. if the host has configured a suggestedPresentationDelay (SPD)
     * its picks the higher value among configured SPD and MPD@suggestedPresentationDelay as the effective SPD.
     * This SPD is further limited in case a maximum is specified by the host.
     *
     * @return the clipped value of suggested presentation delay.
     */
    DurationMs getClippedSuggestedPresentationDelay() const;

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
    void getSegmentIndexSkippingPeriods(const porting::string &streamLabel,
                                        const unsigned long fromIndex,
                                        const int periodSkipCount,
                                        bool forward,
                                        unsigned long &toIndex,
                                        porting::string &toPeriod) const;

    /**
      * @brief searches for the period and calculates the absolute time.
      * @param[in] period The period using which time has to be calculated.
      * @param[in] timeInMilliseconds time to be added to start time of period
      *
      *@return calculated absolute time from the period
      */
    porting::uint64_t getAbsoluteTimeFromPeriod(porting::string& period, porting::uint64_t timeInMilliseconds) const;

    /**
     * @brief Set the suggestedPresentationdelay set in host configuration as seen by Protocol layer.
     * The configuration value `_suggestedPresentationDelayInMs` is conveyed here.
     *
     * @param configuredSuggestedPresentationDelay value of overridden suggested Presentation delay
     */
    void setConfiguredSuggestedPresentationDelay(int configuredSuggestedPresentationDelay){ m_configuredSuggestedPresentationDelay = (DurationMs) configuredSuggestedPresentationDelay; }

    /**
     * @brief Set the upper bound to suggestedPresentationDelay set in host configuration as seen by Protocol layer.
     * This is available in the configuration value `_maximumPresentationDelayInMs`.

     * @param configuredMaximumPresentationDelay Upper bound on the suggested presentation delay.
     */
    void setConfiguredMaximumPresentationDelay(int configuredMaximumPresentationDelay){ m_configuredMaximumPresentationDelay = (DurationMs) configuredMaximumPresentationDelay; }

    /**
     * @brief Set the minimumUpdateDuration set in host configuration as seen by Protocol layer.
     * This configuration value `_minimumUpdateDurationInMs`.

     * @param configuredMinimumUpdateDuration value is used to reload the manifest url in absence of property in dynamic.
     */
    void setConfiguredMinimumUpdateDuration(unsigned int configuredMinimumUpdateDuration){ m_configuredMinimumUpdateDuration = (porting::uint64_t) configuredMinimumUpdateDuration; }

    /**
     * Returns list of URIs available in MPD.Location elements.
     */
    const porting::vector<porting::string>& getManifestRefreshUrls() const;

    /**
     * @brief The default AdaptationSetID is empty at start of a seesion. This function provides the
     * capability to set the first AdaptationSet in an MPD. The same function can also be used to
     * update AdaptaionSetID in case of a period to period transition.
     * @param nextPeriodId The periodID within which an AdaptationSetID needs to be searched.
     */
    void updateDefaultVideoAdaptation(const porting::string* nextPeriodId);

    /** Default Limit on data sets size in aggergate operations */
    static const size_t AggregateOperationsLimit = 1000;

private:
    /** Interface between streamLabel and a default DashAdaptationSetID */
    void setupAdaptationSetID(const porting::string &streamLabel,
                              DashAdaptationSetID &adaptSetID) const;

    /**
     * @returns true if at least one of the profiles listed in the MPD is one that we support.
     */
    bool isProfileSupported();

    /** Setup absolute path based on the local base uri */
    void setupAbsoluteURI(ByteRangeUri& uri) const;

    /**
     * Uses MPD@suggestedPresentation delay, avg segment duration, and
     * configured limits to arrive at a presentation delay value that
     * can be used to arrive at value that can be used as distance to
     * live.
     *
     * @param [out] limitedbyconfig set to true if SPD has been clipped at m_configuredMaximumPresentationDelay.
     * @returns SPD to be used.
     */
    DurationMs conditionSpdForLivePosition(bool &limitedByConfig) const;

    /// Manifest address
    Uri m_manifestUri;

    /// Base path (Store separately for performance benefit)
    Uri m_baseUri;

    /// The configured burst adaptation in milliseconds.
    const short m_ptsBurstAdaptationMs;

    /// An internal representation of the MPD
    porting::shared_ptr<DashMPD> m_dashMPD;

    /// The type of segments this MPD points to (TS or ISO BMFF)
    Primitive<SEGMENT_PAYLOAD_TYPE, MAX_PAYLOAD_TYPE> m_payloadType;

    /// The ID of the AdaptationSet this relates to
    DashAdaptationSetID m_defAdaptationSetID;

    /// Indicates if the trick modes option is enabled
    Primitive<ABR_DASH_TRICKMODE_TYPE, ABR_DASH_TRICKMODE_WITH_REGULAR_SEGMENTS> m_dashTrickModeType;

    /// Indicates if start playback from lastest segment in live MPD is allowed.
    Primitive<int, 0> m_allowTuningToLatestSegmentOfLiveMpd;

    Primitive<DurationMs, 0> m_configuredSuggestedPresentationDelay;

    Primitive<DurationMs, 0> m_configuredMaximumPresentationDelay;

    Primitive<porting::uint64_t, 0> m_configuredMinimumUpdateDuration;
};

} // namespace dash

} // namespace abr

#endif
