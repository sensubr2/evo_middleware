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

namespace legacy_abr {

class IFileParserVisitor;
namespace m3u8 {

/**
 * Recursively downloads and parses an M3u or M3u8 file structure.
 */
class M3u8FileParser : public FileParserBase {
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
         *
         */
        const DurationMs currentBufferDuration;

        /**
         * @brief toString
         * @return a string representation of the content.
         */
        porting::string toString() const;


    };

    /**
     * Constructor
     * @param fileLocation The URL of the file to load.
     * @param fileName The name of the file being loaded.
     * @param documentContents the contents of the m3u or m3u8 document to be parsed.
     * @param manifestFileType The type of the document to be parsed (m3u or m3u8).
     * @param livePointGuardMs The live point guard to use.
     */
    M3u8FileParser(
        const porting::string &fileLocation,
        const porting::string &fileName,
        const ParserRegister::TokenType manifestFileType,
        const unsigned long livePointGuardMs,
        const short ptsBurstAdaptationMs);

    //See FileParserBase
    virtual bool parseDocument(const porting::vector<char> &doc, const porting::string &filePath, const porting::string &lastBitrate = "");

    /**
     * entry point for visitor pattern to disambiguate the type..
     * @param IFileParserVisitor will implement an specific operation to be applied on M3u8FileParser
     *
     */
    void accept(IFileParserVisitor& visitor);

    /**
     * @see {FileParserBase::getAssetType}.
     */
    virtual DEPRECATED_ABR_ASSET_TYPE getAssetType() const;

    /**
     * Return the parsed target duration from the manifest file.
     * @return The target duration, or zero if the parsing failed.
     */
    unsigned long getTargetDuration() const;

    /**
     *  @see {FileParserBase::getSegmentRange}.
     */
    virtual bool getSegmentRange(unsigned long &startChunk, unsigned long &endChunk, const porting::string& labelledBitrate) const;

    /**
     *  @see {FileParserBase::getChunkLengthMs}.
     */
    virtual int getSegmentLengthMs(const porting::string& labelledBitrate) const;

    /**
     *  @see {FileParserBase::getReviewBufferDepthInSegments}.
     */
    virtual int getReviewBufferDepthInSegments(const porting::string& labelledBitrate) const;

    /**
     *  @see {FileParserBase::getAssetDetail}.
     */
    virtual porting::auto_ptr<AssetDetail> getAssetDetail(DeliveryMode &deliveryMode, const bool enableVirtualLivePoint);

    /**
     *  @see {FileParserBase::generateURI}.
     */
    virtual ByteRangeUri generateURI(const porting::string &baseURL, const porting::string &streamLabel, const unsigned long chunkNumber,
        porting::shared_ptr<crypt::DecryptionKey> &decryptionKey, porting::string &manifestUri) const;

    /**
     *  @see {FileParserBase::isValid}.
     */
    virtual bool isValid() const;

    /**
     *  @see {FileParserBase::getBitrateMultiplier}.
     */
    virtual unsigned int getBitrateMultiplier() const;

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
    //See fileParserBase
    virtual unsigned long getTuneDistanceFromLive() const;
    //See fileParserBase
    virtual unsigned long getMaximumClientUsage() const;
    //See fileParserBase
    virtual bool isAlgorithmicNaming() const;

    /**
     * @brief getUtcSegmentRange
     *  get the timeLine range represented as UTC time
     * @param[out] begin, start point
     * @param[out] end, end point
     */
    void getUtcSegmentRange(UtcTimeInstant& begin,UtcTimeInstant& end);

    /**
     * @brief isDynamicallyUpdating
     * @return is the playlist has to be reload because it can change or grow.
     */
    bool isDynamicallyUpdating() const;


    /**
     * @brief isReloadRequired
     *        Return a flag indicating whether the manifest file needs to be reloaded
     * @param context @see {M3u8FileParser::ReloadContext}.
     * @return A flag indicating whether the manifest file needs to be reloaded
     */
    bool isReloadRequired(const ReloadContext &context);

    /**
     * @see FileParserBase::populateStreamDetails
     */
    virtual void populateStreamDetails(porting::vector<ExtMediaStreamData>& extMediaData);
    
    /**
     * @see {FileParserBase::updateTimeline}
     */
    virtual bool updateTimeline(const porting::string& labelledBitrate, AssetTimeline& timeline) const;
    /**
     * @see {FileParserBase::getTimeUntilSegment}
     */
    virtual bool getTimeUntilSegment(const porting::string& labelledBitrate, unsigned long segmentNo, DurationMs& timeUntilSegment) const;
    /**
     * @see {FileParserBase::getSegmentByTime}
     */
    virtual bool getSegmentByTime(const porting::string& labelledBitrate, DurationMs timeUntilSegment, unsigned long& segmentNo) const;

    // The setting type of target tune time
    enum TargetTuneTimeSet {
        NOT_SET,                           // use config value
        SET_IN_MASTER_PLAYLIST,            // use value from EXT-X-START tag in master playlist
        SET_IN_THIS_MEDIA_PLAYLIST         // use value from EXT-X-START tag in media playlist
    };

    /**
     * Gets the target tuning time member in milliseconds if it has been set through the EXT-X-START tag.
     * @param[out] targetTuningTimeMs the tuning time to be set to m_targetTuningTimeMs
     * @return the status of the set.
     */
    TargetTuneTimeSet getTargetTuningTimeMs(DurationMs& targetTuningTimeMs) const;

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
     * @param true if the trick speed option is enabled. False otherwise.
     */
    bool getTrickSpeedOption() const;

protected:

    /**
     * Return a flag indicating whether the manifest file needs to be reloaded
     * @param context @see {M3u8FileParser::ReloadContext}.
     * @return A flag indicating whether the manifest file needs to be reloaded
     */
    bool isReloadForLiveRequired(const ReloadContext &context);

    /**
     * @brief isReloadForVodRequired
     *  Return a flag indicating whether the manifest file needs to be reloaded
     *  this will be if we have download the penultimate segment in the playlist
     *  or the time elapsed since the last reload is almost the duration of the current playlist.
     * @param context @see {M3u8FileParser::ReloadContext}.
     * @return A flag indicating whether the manifest file needs to be reloaded
     */
    bool isReloadForVodRequired(const ReloadContext &context);

private:

    virtual porting::auto_ptr<M3u8ContentLoader> getM3u8ContentLoader(const porting::vector<char> &doc, porting::shared_ptr<ByteRangeUri> fileDetails);

    /// The target tuning time in milliseconds set in the contentLoader
    Primitive<DurationMs,0> m_targetTuningTimeMs;

    /// True if targetTuningTime is set in EXT-X-START tag
    Primitive<TargetTuneTimeSet, NOT_SET> m_targetTuningTimeIsSet;

    /// True if the media playlist contains the EXT-X-I-FRAME-ONLY tag
    Primitive<bool, false> m_isIFrameOnly;

    /// Indicates if the trick modes option is enabled
    Primitive<bool, false> m_trickSpeedEnabled;

    // Mutex to protect the m_trickSpeedEnabled
    mutable porting::mutex m_trickSpeedMutex;

protected:
    /// A map of recognised tags to validate the document and to track scoping.
    M3u8Tag::TagMapType m_tagMap;

    /// If the document was found to be valid after parsing.
    Primitive<bool> m_isValid;

    /// The declared type of the asset parsed from the document.
    Primitive<DEPRECATED_ABR_ASSET_TYPE, DEPRECATED_ABR_ASSET_TYPE_VOD> m_assetType;

    /// flag to denote if the playlist has to be reload becuase it can change of grow.
    Primitive<bool, false> m_isDynamicallyUpdating;

    /// The target duration tag parsed from the document. It specifies the maximum media file duration.
    Primitive<unsigned long> m_targetDuration;

    /// The set of representations found in the document.
    M3u8RepresentationSet m_representations;

    /// The current reload factor to use when calculating when the next reload of a manifest should occur
    Primitive<unsigned long> m_nextReloadFactor;

    /// The full filename of the master index file that contains different media playlist urls
    porting::string m_masterPlaylistFilename;

    // The current bitrate
    legacy_abr::porting::string m_lastBitrate;

    porting::string m_fileName;

    /// reload factor used to calculate reload times
    const static Primitive<unsigned int> initial_ReloadFactor;
    /// reload factor used to calculate reload times
    const static Primitive<unsigned int> second_ReloadFactor;
};


} // namespace m3u8

} // namespace abr

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT

#endif
