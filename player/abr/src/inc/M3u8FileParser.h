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
#ifndef M3U8FILEPARSER_H
#define M3U8FILEPARSER_H

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "FileParserBase.h"
#include "M3u8ContentLoader.h"
#include "M3u8RepresentationSet.h"
#include "M3u8Tag.h"
#include "M3u8TagDetails.h"
#include "ParserRegister.h"
#include "FileParserVistor.h"
#include "PresentationTimeline.h"
#include "LabelStreams.h"
#include "DateRangeParser.h"

namespace abr {

class IFileParserVisitor;
namespace m3u8 {

/**
 * Recursively downloads and parses an M3u or M3u8 file structure.
 */
class M3u8FileParser : public FileParserBase {
    friend class M3u8FileParserTest;
public:

    /**
     * @brief The ReloadContext struct
     * Context for the execution of isReloadRequired operation
     */
    struct ReloadContext {
        /**
         * @brief currentTime
         *  currentTime The current time in ms
         */
        const AbsoluteTimeValue currentTime;
        /**
         * @brief lastReadTime
         *  lastReadTime The time the manifest file was last read
         */
        const AbsoluteTimeValue lastReadTime;
        /**
         * @brief manifestHasChanged
         *  true if the manifest has changed since the last time it was read
         */
        const bool manifestHasChanged;
        /**
         * @brief labelledBitrate
         *  current bitrate
         */
        const porting::string& labelledBitrate;
        /**
         * @brief currentSegment
         *  currentSegment last segment downloaded.
         */
        const unsigned long currentSegment;
        /**
         * @brief allowUpdateNextReloadFactor
         * Flag to show that m_nextReloadFactor can be updated in this call.
         */
        const bool allowUpdateNextReloadFactor;
        /**
         * @brief currentBufferDuration
         */
        const DurationMs currentBufferDuration;
        /**
         * @brief lastManifestReloadIsDone
         * is true when the last manifest reload that was needed is done.
         */
        const bool lastManifestReloadIsDone;

        /**
         * @brief toString
         * @return a string representation of the content.
         */
        porting::string toString() const;

        /**
         * Min elapsed time for reloads - do not reload more frequently than
         * this time
         */
        enum {
            minReloadElasedMs = 100,
        };

    };

    class Reloader : public Allocatable {
    public:
        enum SchedulerType {
            FIX_SCHEDULER,
            FALLBACK_SCHEDULER
        };

        Reloader(const DurationMs targetDuration) : m_targetDuration(targetDuration), m_currentLabelledBitrate("") {
        }

        /**
         * @brief needsToBeReloaded decides if the manifest has to be reloaded or not.
         * @param[in] context is the reload context.
         * @param[out] nextReloadTime is the next reload time.
         * @param[out] switchSchedulers is true if the schedulers need to be switched.
         * @param[in] closeToLivePoint is true if the available  segment range is lower
         *            than 3 and so we're close to the live point.
         * @return true if the manifest has to be reloaded. False otherwise.
         */
        bool needsToBeReloaded(const ReloadContext& context, AbsoluteTimeValue &nextReloadTime, bool &switchSchedulers, bool closeToLivePoint);
        /**
         * Gets the type of the scheduler (FIX or FALLBACK)
         * @return the type of the scheduler
         */
        virtual SchedulerType getType() = 0;
        /**
         * @brief getIncrement gets the target duration of the file parser.
         * @return the target duration of the file parser.
         */
        virtual DurationMs getIncrement() = 0;
        /**
         * Reloader destructor
         */
        virtual ~Reloader() {}

        Primitive<AbsoluteTimeValue,0> m_startTime;
        Primitive<bool,true> m_isFirstcall;

        // The actual next read time used by the reloading algorithm
        Primitive<AbsoluteTimeValue, 0> m_nextReadTime;
        // The next read time which will be used after we reload the manifest
        Primitive<AbsoluteTimeValue, 0> m_nextReadTimePending;
        DurationMs m_targetDuration;
        porting::string m_currentLabelledBitrate;
        Primitive<unsigned long,0> m_currentSegment;

    private:
        virtual bool shouldSwitchScheduler(const ReloadContext &context) = 0;
        virtual void initOnFirstCall(const ReloadContext &context) = 0;

    };

    class FixScheduler : public Reloader {
    public:
        FixScheduler(const DurationMs targetDuration) : Reloader(targetDuration) {}

        SchedulerType getType() {
            return FIX_SCHEDULER;
        }

        DurationMs getIncrement() {
            return m_targetDuration;
        }

    private:
        void initOnFirstCall(const ReloadContext &context) {
            // fix the time for reloads base on fixed increments starting in the first time it has been reload
            m_nextReadTime = context.currentTime + getIncrement();
            m_isFirstcall = false;
            m_currentSegment = context.currentSegment;
            m_currentLabelledBitrate = context.labelledBitrate;
        }

        bool shouldSwitchScheduler(const ReloadContext &context) {
            bool res = (m_currentSegment == context.currentSegment) && (m_currentLabelledBitrate == context.labelledBitrate);
            return res;
        }
    };

    class FallbackScheduler: public Reloader {
    public:
        FallbackScheduler(const DurationMs targetDuration) : Reloader(targetDuration) {}

        SchedulerType getType() {
            return FALLBACK_SCHEDULER;
        }

        DurationMs getIncrement() {
            DurationMs value = m_defaultSegmentLengthMs;
            if (m_aQuarter) {
                m_aQuarter = false;
            } else {
                m_aQuarter = true;
                value = m_targetDuration/2;
            }
            return value;
        }
    private:
        void initOnFirstCall(const ReloadContext &context) {
            m_nextReadTime = context.lastReadTime + getIncrement();
            m_isFirstcall = false;
            LOG_WARNING("This point shouldn't have been reached as it's initialized in switchSchedulers.");
        }

        bool shouldSwitchScheduler(const ReloadContext &context) {
            bool res = (m_currentSegment != context.currentSegment) && (m_currentLabelledBitrate == context.labelledBitrate);
            return res;
        }

        Primitive<bool,true> m_aQuarter;
    };

    /**
     * Constructor
     * @param fileLocation The URL of the file to load.
     * @param fileName The name of the file being loaded.
     * @param documentContents the contents of the m3u or m3u8 document to be parsed.
     * @param manifestFileType The type of the document to be parsed (m3u or m3u8).
     * @param livePointGuardMs The live point guard to use.
     * @param sessionType The session type live, NRT etc.
     */
    M3u8FileParser(
        const porting::string &fileLocation,
        const porting::string &fileName,
        const ParserRegister::TokenType manifestFileType,
        const DurationMs livePointGuardMs,
        const short ptsBurstAdaptationMs,
        const ABR_SESSION_TYPE sessionType);

    /**
     * @return date ranges from the playlist
     */
    porting::shared_ptr<DateRanges> getDateRanges();

    //See FileParserBase
    virtual bool parseDocument(const porting::vector<char> &doc,
                               const porting::string &filePath,
                               const porting::string& responseTime,
                               const porting::string &lastBitrate = "");

    //This method will save pointers to containers for date range storage and then call parseDocument() above.
    bool parseDocument(porting::shared_ptr<DateRanges> dateRanges,
                       const porting::vector<char> &doc,
                       const porting::string &filePath,
                       const porting::string& responseTime,
                       const porting::string &lastBitrate = "");

    /**
     * entry point for visitor pattern to disambiguate the type..
     * @param IFileParserVisitor will implement an specific operation to be applied on M3u8FileParser
     *
     */
    void accept(IFileParserVisitor& visitor);

    /**
     * @see {FileParserBase::getAssetType}.
     */
    virtual ABR_ASSET_TYPE getAssetType() const;

    /**
     * Return the parsed target duration from the manifest file.
     * @return The target duration, or zero if the parsing failed.
     */
    DurationMs getTargetDuration() const;

    /**
     * @see {FileParserBase::isPlaylistValid}.
     */
    virtual bool isPlaylistValid(const porting::string& labelledBitrate) const;

    /**
     *  @see {FileParserBase::getSegmentRange}.
     */
    virtual void getSegmentRange(unsigned long &startChunk, unsigned long &endChunk, const porting::string& labelledBitrate, const bool requestPreviousPlaylist = false) const;

    /**
     * @see FileParserBase::getLivePosition
     */
    bool getLivePosition(const porting::string& labelledBitrate, DurationMs& livePosition, BaseBandwidthPolicy& policy, unsigned long* liveSequenceNumber = NULL) const;

    /**
     * Gets the position in durationMs given the labelled bitrate and a fragment uri
     * @param[in] labelledBitrate the labelled bitrate
     * @param[in] fragmentUri is the fragment uri
     * @param[out] position is the position of the fragment in the playlist
     * @return true if the fragment url was found in the playlist. Otherwise false.
     */
    bool getPositionByFragmentUriDetails(const porting::string& labelledBitrate, const ByteRangeUri& fragmentUri, DurationMs& position);

    /**
     *  @see {FileParserBase::getSegmentLengthMs}.
     */
    virtual DurationMs getSegmentLengthMs(const porting::string& labelledBitrate) const;

    /**
     *  @see {FileParserBase::getReviewBufferDepthInSegments}.
     */
    virtual int getReviewBufferDepthInSegments(const porting::string& labelledBitrate) const;
    /**
     *  @see {FileParserBase::generateURI}.
     */
    virtual ByteRangeUri generateURI(const porting::string &baseURL, const porting::string &streamLabel, const unsigned long chunkNumber,
        porting::shared_ptr<crypt::DecryptionKey> &decryptionKey, porting::string &manifestUri) const;

    /**
     * Generates a uri given a position in the playlist and the next fragment direction
     * @param[in]  streamLabel is the label bitrate
     * @param[in]  currentPosition is the current position in the playlist
     * @param[in]  nextFragmentDirection is the direction in the playlist of the next fragment
     * @param[out] decryptionKey is the decryption key
     * @param[out] manifestUri is the uri of the manifest
     * @param[out] sequenceNumber is the Media Sequence number of the chosen chunk
     * @param[out] chunkDuration is the duration of the chosen chunk
     * @param[out] streamId is the unique id of the stream
     */
    ByteRangeUri generateURI(const porting::string &streamLabel,
                             CurrentPosition& currentPosition,
                             const NEXT_FRAGMENT_DIRECTION nextFragmentDirection,
                             porting::shared_ptr<crypt::DecryptionKey> &decryptionKey,
                             porting::string &manifestUri,
                             unsigned long& sequenceNumber,
                             DurationMs& chunkDuration,
                             int& streamId) const;

    /**
     * Generates a uri given a sequence id, calculates CurrentPosition for you
     * @param[in]  streamLabel is the label bitrate
     * @param[in]  chunkNumber is the sequence id
     * @param[out] decryptionKey is the decryption key
     * @param[out] manifestUri is the uri of the manifest
     * @param[out] chunkDuration is the duration of the chosen chunk
     * @param[out] utcAsEpochMs is the program date time of this chunk
     * @param[out] streamId is the unique id of the stream
     * @param[out] currentPosition is the current position in the playlist
     * @param[out] chunkUri Uri of the chunk to download
     * @param[out] mediaInitSection Uri of the media initialization section to download
     */
    void generateURI(const porting::string &streamLabel,
                             const unsigned long chunkNumber,
                             porting::shared_ptr<crypt::DecryptionKey> &decryptionKey,
                             porting::string &manifestUri,
                             DurationMs& chunkDuration,
                             UtcTimeInstant& utcAsEpochMs,
                             int& streamId,
                             CurrentPosition& currentPosition,
                             ByteRangeUri& chunkUri,
                             ByteRangeUri& mediaInitSectionUri) const;
    /**
     *  @see {FileParserBase::isValid}.
     */
    virtual bool isValid() const;

    /**
     * @see {FileParserBase::reposition}.
     */
    virtual bool reposition(const porting::string &segmentURL, const porting::string &streamLabel, porting::shared_ptr<SegmentCount> &segmentCount) const;

    /**
     * Return details of the file extensions that this parser supports.
     * @return A list of file extensions this parser supports.
     */
    static porting::map<porting::string, ParserRegister::TokenType> getExtensionDetails();

    /**
     * Returns the HTTP content-types that this parser supports.
     * @return A map indexed by the content-types supported by this parser.
     */
    static porting::map<porting::string, ParserRegister::TokenType> getContentTypeDetails();

    /**
     * @see FileParserBase::getManifestType
     */
    virtual MANIFEST_FILE_TYPE getManifestType();

    //See fileParserBase
    virtual UriPair getPlaylistUrl(const porting::string& labelledBitrate) const;
    // same as getPlaylistUrl, but includes stream id
    UriPair getPlaylistUrlAndStreamId(const porting::string& labelledBitrate, porting::uint16_t &streamId) const;
    //See fileParserBase
    void getPlaylistsUrls(MediaPlaylistsUris& playlists);
    /**
    * Returns how far from live we should tune.
    * @return The number of chunks from live to tune to.
    */
    virtual unsigned long getTuneDistanceFromLive(const porting::string& labelledBitrate) const;
    //See fileParserBase
    virtual bool isAlgorithmicNaming() const;

    /**
     * @brief getUtcSegmentRange
     *  get the timeLine range represented as UTC time
     * @param[out] begin, start point
     * @param[out] end, end point
     * @param[in] labelledBitrate current bitrate. If omitted the first available bitrate is used.
     */
    void getUtcSegmentRange(UtcTimeInstant& begin,UtcTimeInstant& end, const porting::string& labelledBitrate = porting::string()) const;

    /**
    * Returns how far from live we should tune.
    * @return The number of chunks from live to tune to.
    * @param[out] chunksDuration is a vector containing the duration of the last X chunks (x = number of chunks from live to tune to)
    * in an a playlist with 0.ts - 10.ts, from front() will it contain 8, 9, 10
    */

    unsigned long getThreeTargetDurations(const porting::string& labelledBitrate, porting::vector<DurationMs> &chunksDuration) const;

    /**
     * Override the distance for live for this session.
     * This can be needed if the session is configured for more buffered data than is possible in default live
     * @param[in] newDistance The new distance from live.
     */
    void overrideDistanceFromLive(DurationMs newDistanceMs);
    /**
     * Get distance in segments from the server edge for the duration provided
     * @param[in] labelledBitrate the bitrate to use for calulating
     * @param[in] duration the distance from server edge
     * @return the number of segments back required for this distance
     */
    unsigned long getDistanceForDuration(const porting::string& labelledBitrate, DurationMs duration) const;

    /**
     * @brief isDynamicallyUpdating
     * @return is the playlist has to be reload because it can change or grow.
     */
    bool isDynamicallyUpdating() const;

    /**
     * @brief returns a flag indicating whether the manifest file needs to be reloaded
     * @param[in] context @see {M3u8FileParser::ReloadContext}.
     * @param[out] nextReloadTime is the next reload time if reload is not required.
     * @return A flag indicating whether the manifest file needs to be reloaded
     */
    bool isReloadRequired(const ReloadContext &context, AbsoluteTimeValue &nextReloadTime);

    /**
     * @see FileParserBase::populateStreamDetails
     */
    virtual void populateStreamDetails(porting::vector<ExtMediaStreamData>& extMediaData);

    /**
     * Function to populate the video stream details
     * @param streamDetailsForRefreshing[in, out] video stream details.
     */
    void populateVideoStreamDetails(porting::vector<ABR_STREAM_DETAIL> &streamDetailsForRefreshing);

    /**
     * @see {FileParserBase::getTimeUntilSegment}
     */
    virtual bool getTimeUntilSegment(const porting::string& labelledBitrate, unsigned long segmentNo, DurationMs& timeUntilSegment, bool iframeSegment = false) const;
    /**
     * Finds the distance in ms from the starting fragment is for a particular bitrate until the ending segment id
     * @param[in] labelledBitrate The bitrate of the playlist we want.
     * @param[in] startFragmentId The starting point
     * @param[in] endFragmentId The ending point
     * @param[out] timeUntilSegment The number of ms from the start until the segment
     * @return true if label was available and the segment number was found.
     */
    bool getTimeBetweenSegments(const porting::string& labelledBitrate, const unsigned long startFragmentId, const unsigned long endFragmentId, DurationMs& timeUntilSegment) const;
    /**
     * @see {FileParserBase::getSegmentByTime}
     */
    virtual void getSegmentByTime(const porting::string& labelledBitrate, DurationMs timeUntilSegment, unsigned long& segmentNo, bool iframeSegment = false) const;

    /**
     * @see {FileParserBase::adjustForDiscontinuities}
     */
    virtual void adjustForDiscontinuities(const porting::string &oldStreamLabel, const porting::string &newStreamLabel, porting::shared_ptr<SegmentCount> &segmentCount) const;

    // The location that set this tag value, for values that can be set in master and media playlists
    enum PlaylistTagSetLocation {
        NOT_SET,                           // use config value
        SET_IN_MASTER_PLAYLIST,            // use value from tag in master playlist
        SET_IN_THIS_MEDIA_PLAYLIST         // use value from tag in media playlist
    };

    /**
     * Gets the target tuning time member in milliseconds if it has been set through the EXT-X-START tag.
     * @param[out] targetTuningTimeMs the tuning time to be set to m_targetTuningTimeMs
     * @return the status of the set.
     */
    PlaylistTagSetLocation getTargetTuningTimeMs(DurationMs& targetTuningTimeMs) const;

    /**
     * Gets the start time offset member in milliseconds if it has been set through the EXT-X-START tag.
     * @param[out] startOffsetMs the tuning time to be set to m_startOffsetMs
     * @return the status of the set.
     */
    PlaylistTagSetLocation getStartOffsetMs(DurationMs& startOffsetMs) const;

    /**
     * @brief indicates if the current media playlist contains the EXT-X-I-FRAME-ONLY tag
     * @param labelledBitrate is the current bitrate
     * @return true if the current media playlist is I-FRAME only. False otherwise.
     */
    bool mediaPlaylistIsIFrameOnly(const porting::string& labelledBitrate);

    /**
     * @brief Gets the size of the representations given the trick speed mode.
     * @return The size of the representations.
     */
    int getRepresentationsSize(const bool trickSpeedEnabled) const;

    /**
     * @brief Sets the trick speed option to enabled or disabled
     * @param enabled is true to set the trick speed option. False to disable it.
     */
    void setTrickSpeedOption(const bool enabled);

    /**
     * @brief Gets the trick speed option.
     * @return true if the trick speed option is enabled. False otherwise.
     */
    bool isTrickSpeedModeEnabled() const;

    /**
     * @brief Checks if the given media source follows a discontinuity tag.
     * @param[in] streamLabel The label identifies the stream (will be bandwidth for sub channel)
     * @param[in] chunkNumber The chunk number as recognised by the BufferReceiver
     * @return true if the given media source follows a discontinuity tag. False otherwise.
     */
    bool isMediaSourceFirstAfterDiscontinuity(const porting::string &streamLabel, const unsigned long chunkNumber) const;

    /**
     * @param labelledBitrate is the current bitrate
     * @returns the sum the durations of every segment in this playlist
     */
    DurationMs getTotalDuration(const porting::string& labelledBitrate) const;

    /**
     * @param label is the bitrate to check
     * @returns true if we have loaded and parsed a playlist with this label unless reload has been forced for this playlist
     */
    bool hasPlaylistBeenLoaded(const porting::string& label);

    /**
     * Marks all non-VOD playlists as needing to be reloaded
     * Call once a Growing VOD playlist is replaced by a VOD playlist to ensure
     * any previously loaded (stale) Growing VOD playlists are reloaded once even
     * though isDynamicallyUpdating() returns false
     */
    void forceReloadAfterSwitchToVod();

    /**
     * Marks all playlists as needing to be reloaded
     * Call once a master playlist is reloaded to ensure
     * any previously loaded (stale) playlists are reloaded once
     */
    void forceReloadAfterMasterPlaylistReload();

    /**
     * Marks all playlists except the given one as needing to be reloaded
     * Call when re-tuning to ensure any previously loaded (stale) playlists are reloaded once
     * @param labelledBitrate is the current bitrate
     */
    void forceReloadOfOtherPlaylists(const porting::string& label);

    /**
     * Alternative function to get the subchannel collection without using getAssetDetail()
     * @return a vector representing representations as a subchannel collection.
     */
    porting::vector<ABR_SUBCHANNEL_DETAIL> getSubchannelDetails();

    /**
     * Parse date ranges and populate ABR_CHUNK_INFO
     * @param[in] dateRanges Text and parsed values of date ranges from the playlist
     * @param programDateTime[in] Program date time from the playlist
     * @param segmentDuration[in] Duration of the segment
     * @param segment[in, out] Pointer to the segment
     */
    void parseDateRanges(porting::shared_ptr<DateRanges> dateRanges,
                         const UtcTimeInstant& programDateTime,
                         const DurationMs segmentDuration,
                         porting::shared_ptr<DownloadableSegment> segment);

    /**
     * Sets the m_ignoreLastPlaylist in order for the media sources of the
     * last playlist to be reset at the next parsing. Used when the last
     * playlist was going backwards and only for NRT sessions.
     * @param[in] bIgnoreLastPlaylist true if last playlist needs to be ignored
     */
    void ignoreLastPlaylist(const bool bIgnoreLastPlaylist);

    /**
     * @return the last error status returned by M3u8ContentLoader during the parsing
     * of last playlist
     */
    ABR_STATUS getParsingErrorStatus() const;

    bool getNanoSecondAccurateSegmentDuration(const porting::string streamLabel, const int segmentId, DurationNanos& durationNano);

    /**
     * @return the media sequence of the last processed playlist
     */
    MediaSequenceType getMediaSequenceOfLastPlaylist() const;

    /**
     * Get the current review buffer depth
     */
    DurationMs getReviewBufferDepth() const;
protected:

    /**
     * Return a flag indicating whether the manifest file needs to be reloaded
     * @param[in] context @see {M3u8FileParser::ReloadContext}.
     * @param[out] nextReloadTime is the next reload time if reload is not required.
     * @return A flag indicating whether the manifest file needs to be reloaded
     */
    bool isReloadForLiveRequired(const ReloadContext &context, AbsoluteTimeValue &nextReloadTime);

    /**
     * @brief isReloadForVodRequired
     *  Return a flag indicating whether the manifest file needs to be reloaded
     *  this will be if we have download the penultimate segment in the playlist
     *  or the time elapsed since the last reload is almost the duration of the current playlist.
     * @param[in] context @see {M3u8FileParser::ReloadContext}.
     * @param[out] nextReloadTime is the next reload time if reload is not required.
     * @return A flag indicating whether the manifest file needs to be reloaded
     */
    bool isReloadForVodRequired(const ReloadContext &context, AbsoluteTimeValue &nextReloadTime);

    typedef porting::vector<M3u8MediaSource>::const_iterator MediaSourceIterator;
private:
    /**
     * Get a Content Loader
     * @param[in] doc Document for parsing
     * @param[in] fileDetails Information about the file
     * @param[in] dateRanges Storage to populate with text and parsed values from date ranges
     * @return A pointer to the Content Loader
     */
    virtual porting::auto_ptr<M3u8ContentLoader> getM3u8ContentLoader(const porting::vector<char> &doc,
                                                                      porting::shared_ptr<ByteRangeUri> fileDetails,
                                                                      porting::shared_ptr<DateRanges> dateRanges);

    /**
     * Gets the correct representation for the given label
     * @param[in] label is the labelled bitrate to look for
     * @param[out] repIter is the representation iterator to return
     * @return the representation position in the vector of representations for the given label
     */
    unsigned int getRepresentationByLabel(const porting::string &label, M3u8RepresentationSet::const_iterator& repIter) const;

    /**
     * Gets a media source from representations given a label and a chunk number
     * @param[in] streamLabel is the labelled bitrate of the representation
     * @param[in] chunkNumber is the required chunk to look for
     * @param[out] currentPosition is the position of the chunk we look for
     * @return the media source that matches the requirements
     */
    const M3u8MediaSource* getMediaSourceByLabelAndSequenceId(const porting::string &streamLabel, const unsigned long chunkNumber, DurationMs& currentPositionMs) const;

    /**
     * @returns the amount to adjust the accumulated segment duration by to account for discontinuities
     * @param mediaSourceIter Iterator pointing to the current segment
     * @param firstSegment Flag set to true if this segment is the first (can't access previous segment)
     * @param logDiscontinuities Flag specifying if we can log details of discontinuities we find
     */
    DurationMs discontinuityGapSizeFromUtcTimestamp(MediaSourceIterator mediaSourceIter, bool firstSegment, bool logDiscontinuities) const;

    porting::shared_ptr<Reloader> getNewFixScheduler();

    porting::shared_ptr<Reloader> getNewFallbackScheduler();

    void switchSchedulers(const ReloadContext &context);

    /// The target tuning time in milliseconds set in the contentLoader
    Primitive<DurationMs,0> m_targetTuningTimeMs;

    /// True if targetTuningTime is set in EXT-X-START tag
    Primitive<PlaylistTagSetLocation, NOT_SET> m_targetTuningTimeIsSet;

    /// The target start offset in milliseconds set in the contentLoader
    Primitive<DurationMs,0> m_startOffsetMs;

    /// True if startOffsetMs is set in EXT-X-START tag
    Primitive<PlaylistTagSetLocation, NOT_SET> m_startOffsetIsSet;

    /// True if the media playlist contains the EXT-X-I-FRAME-ONLY tag
    Primitive<bool, false> m_isIFrameOnly;

    /// Indicates if the trick modes option is enabled
    Primitive<bool, false> m_trickSpeedEnabled;

    // Mutex to protect the m_trickSpeedEnabled
    mutable porting::mutex m_trickSpeedMutex;

    // string to cache the previous stream label - useful when tracking
    // discontinuities across playlists.
    mutable porting::string m_previousStreamLabel;

    // A pointer to a date range parser.
    porting::shared_ptr<DateRangeParser> m_dateRangeParser;

    // A pointer to storage for text values from date ranges
    porting::shared_ptr<DateRanges> m_dateRanges;

    /// Flag to indicate that the media sources of the last playlist need to be reset
    /// as the last playlist was going backwards. Used only in NRT case.
    Primitive <bool, false> m_ignoreLastPlaylist;
protected:
    /// A map of recognised tags to validate the document and to track scoping.
    M3u8Tag::TagMapType m_tagMap;

    /// If the document was found to be valid after parsing.
    Primitive<bool> m_isValid;

    /// Specific error to be passed to HlsProtocol in order to inform the host about it
    ABR_STATUS m_errorStatus;

    /// The declared type of the asset parsed from the document.
    Primitive<ABR_ASSET_TYPE, ABR_ASSET_TYPE_VOD> m_assetType;

    /// flag to denote if the playlist has to be reload becuase it can change of grow.
    Primitive<bool, false> m_isDynamicallyUpdating;

    /// The target duration tag parsed from the document. It specifies the maximum media file duration.
    Primitive<DurationMs> m_targetDuration;

    /// The set of representations found in the document.
    M3u8RepresentationSet m_representations;

    /// The current reload factor to use when calculating when the next reload of a manifest should occur
    Primitive<unsigned long> m_nextReloadFactor;

    /// The full filename of the master index file that contains different media playlist urls
    porting::string m_masterPlaylistFilename;

    // The current bitrate
    abr::porting::string m_lastBitrate;

    porting::string m_fileName;

    /// reload factor used to calculate reload times
    const static Primitive<unsigned int> initial_ReloadFactor;
    /// reload factor used to calculate reload times
    const static Primitive<unsigned int> second_ReloadFactor;

    typedef porting::map<porting::string, porting::shared_ptr<Reloader> > SchedulersMap;

    SchedulersMap m_schedulers;

    const ABR_SESSION_TYPE m_abrSessionType;

    /// The last completely parsed media source set. Used for NRT sessions only
    porting::shared_ptr<M3u8MediaSourceSet> m_lastMediaSourceSet;

    /// Media sequence number of the last processed playlist
    Primitive<MediaSequenceType> m_mediaSequenceOfLastPlaylist;

    // Used to accuratly determine change in review buffer depths, which can then be used to calculate distance from original start position
    Primitive<DurationMs> m_originalReviewBufferDepth;

    // For when we must override the distance from live due to bad config options, should hopefully never get used.
    Primitive<bool, false> m_distanceOverridden;
    Primitive<DurationMs, 0> m_overriddenDistanceMs;
};

} // namespace m3u8

} // namespace abr

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT

#endif
