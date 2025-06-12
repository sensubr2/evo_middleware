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
#ifndef FILEPARSERBASE_H
#define FILEPARSERBASE_H

#include "AbrCommon.h"
#include "BandwidthPolicy.h"
#include "DecryptionKey.h"
#include "ExtMediaStreamData.h"
#include "PortableObjects.h"
#include "Primitive.h"
#include "SegmentParserBase.h"
#include "ByteRangeUri.h"

namespace abr {

//Forward declaration of DASH xml stuff
namespace porting {
    class XMLDocument;
}

/** Forward declaration of asset detail. */
class AssetDetail;
/** Forward declaration of content downloader. */
struct ContentDownloader;
/** Forward declaration of chunk count. */
class SegmentCount;
/** Forward declaration of delivery mode. */
class DeliveryMode;

/// Enumeration of manifest file types
enum MANIFEST_FILE_TYPE
{
    /// NDS pointer file
    MANIFEST_PTR,
    /// DASH manifest (IsoBmff and TS)
    MANIFEST_DASH,
    /// HLS M3U8 file type
    MANIFEST_M3U8,
    /// HLS M3U file type
    MANIFEST_M3U
};

/**
 * Interface to be implemented for the specific visitors
 * for the FileParsers.
 */

class IFileParserVisitor;

/**
 * Base class of parsers to process all manifest file types (Ptr, DASH, M3U8)
 */
class FileParserBase : private porting::noncopyable, public Allocatable {
public:

    /**
     * Constructor.
     * @param livePointGuardMs The configured live point guard in milliseconds.
     */
    explicit FileParserBase(DurationMs livePointGuardMs);

    /**
     * Virtual destructor
     */
    virtual ~FileParserBase();

    /**
     * entry point for visitor pattern to disambiguate the type..
     * @param IFileParserVisitor will implement an specific operation to be applied depending
     *          on the current type of the FileParser.
     */
    virtual void accept(IFileParserVisitor& visitor) = 0;

    /**
     * Factory method to return the appropriate type of parser
     * depending on the filename
     * @param fileLocation The location of the file
     * @param fileName The file name
     * @param livePointGuardMs The guard to apply to live tunes.
     * @param ptsBurstAdaptationMs The PTS burst adaptation to apply.
     * @param sessionType the session type eg live, NRT etc
     * @return An auto_ptr to the generated object
     */
    static porting::auto_ptr<FileParserBase> factory(const porting::string &fileLocation, const porting::string &fileName, const Primitive<unsigned long> livePointGuardMs, const short ptsBurstAdaptationMs, const ABR_SESSION_TYPE sessionType);

    /**
     * A call to parse the document being passed in.
     * @param[in]doc the document to be parsed
     * @param[in] filePath the full filepath to the document being parsed
     * @param[in] lastBitrate the last bitrate used
     * @return whether the parsing was successful.
     */
    virtual bool parseDocument(const porting::vector<char> &doc,
                               const porting::string &filePath,
                               const porting::string& responseTime,
                               const porting::string &lastBitrate = "") = 0;

    /**
     * Return the parsed asset type from the pointer file.
     * @return The asset type, or ABR_ASSET_TYPE_VOD if the parsing failed.
     */
    virtual ABR_ASSET_TYPE getAssetType() const = 0;

    /**
     * Return the parsed chunk range indicated in the pointer file.
     * @param[out] startChunk Set to the number of the first chunk.
     * @param[out] endChunk Set to the number of the last chunk.
     * @param[in] labelledBitrate Used only in M3u8 derived class.
     * @param[in] requestPreviousPlaylist true if we need to get the range
     *            of the last valid playlist in case the last one was invalid.
     */
    virtual void getSegmentRange(unsigned long &startChunk, unsigned long &endChunk, const porting::string& labelledBitrate, const bool requestPreviousPlaylist = false) const = 0;

    /**
     * Return the segment content-type for this session
     * @param[in] labelledBitrate Used when different streams have different payloads
     * @return The parsed chunk length in milliseconds, or 2000 if the value is 
     *         less than this or parsing failed.
     */
    virtual SEGMENT_PAYLOAD_TYPE getSegmentPayloadType(const porting::string& labelledBitrate) const;

    /**
     * Return the parsed segment length from the pointer file.
     * @param[in] labelledBitrate Used only in M3u8 derived class.
     * @return The segment chunk length in milliseconds, or 2000 if the value is 
     *         less than this or parsing failed.
     */
    virtual DurationMs getSegmentLengthMs(const porting::string& labelledBitrate) const = 0;

    /**
     * Return the parsed review buffer depth in number of chunks.
     * @param[in] labelledBitrate Used only in M3u8 derived class.
     * @return The review buffer depth in chunks, or 0 if parsing failed.
     */
    virtual int getReviewBufferDepthInSegments(const porting::string& labelledBitrate) const = 0;
    /**
     * Generate a URI for an asset given some details
     * @param[in] baseURL The base url for the URI to be generated
     * @param[in] streamLabel The label identifies the stream (will be bandwidth for sub channel)
     * @param[in] chunkNumber The chunk number as recognised by the BufferReceiver
     * @param[out] decryptionKey Decryption information for the check as specified in the index file.
     * @param[out] manifestUri Uri of the manifest from which the file was downloaded.
     * @returns Absolute, Relative path of the file in a UriPair and the byte-range if exists.
     */
    virtual ByteRangeUri generateURI(const porting::string &baseURL, const porting::string &streamLabel, const unsigned long chunkNumber,
        porting::shared_ptr<crypt::DecryptionKey> &decryptionKey, porting::string &manifestUri) const = 0;

#ifdef ABR_ENABLE_DASH_MPD_SUPPORT


    /**
     * Generate a URI for Dash Initialization Segment given some details,
     * @param baseURL The base url for the URI to be generated
     * @param bandwidth The required bandwidth of the asset
     * @param chunkNumber The chunk number as recognised by the BufferReceiver
     * @param[in] iframeSegment If URI being queried is an Iframe segment then this will be set to true. Defaults to false.
     * @return The DashInitialization segment URI
     */
    virtual ByteRangeUri generateInitURI(const porting::string &baseURL,
                                            const porting::string &bandwidth,
                                            const unsigned long chunkNumber,
                                            bool iframeSegment = false) const;

#endif

    /**
     * Test the validity of the file
     * @return a flag indicating validity
     */
    virtual bool isValid() const = 0;

    /**
     * Test the validity of the file for this bitrate
     * @param[in] labelledBitrate Bitrate of the playlist to check (HLS) or empty string (DASH).
     * @return a flag indicating validity
     */
    virtual bool isPlaylistValid(const porting::string& labelledBitrate) const = 0;

    /**
     * Establish our position within the manifest file
     * @param[in] segmentURL A segment URL to locate within the manifest
     * @param[in] streamLable An indetifier for the stream  (which gives us the Representation we expect to find segmentURL in)
     * @param[out] segmentCount Pointer to a SegmentCount structure to set at the location of segmentURL
     * @return A flag indicating if the segmentURL was found and the position setup accordingly
     */
    virtual bool reposition(const porting::string &segmentURL, const porting::string &streamLabel, porting::shared_ptr<SegmentCount> &segmentCount) const = 0;

    /**
     * Return a constant identifying the manifest type associated with this parser
     * @return a constant identifying the manifest type associated with this parser 
     */
    virtual MANIFEST_FILE_TYPE getManifestType() = 0;

    /**
    * Returns the Url for the playlist with the specific bitrate.
    * Returns a pair of Uris, the absolute Uri to this playlist and the relative Uri to the parent playlist.
    * If there is no parent playlist the relative Uri should be empty.
    * @param[in] labelledBitrate The bitrate of the Url we want.
    * @return The Url for the playlist with the bitrate that is passed in.
    */
    virtual UriPair getPlaylistUrl(const porting::string& labelledBitrate) const = 0;

    /**
     * Returns true if the name of the next segment can be inferred from the last.
     */
    virtual bool isAlgorithmicNaming() const = 0;

    /** Parse the file for stream contents that aren't part of the default/paced
     * download stream. This routine has applications in both HLS and DASH to
     * manage primary and alternate audio streams as well as subtitle flows.
     *
     * @param[in/out] extMediaData given an [empty] vector of
     * ExtMediaStreamData, populated with data extracted from the manifest file
     */
    virtual void populateStreamDetails(porting::vector<ExtMediaStreamData>& extMediaData) = 0;

    /// The default (and minimum) chunk length in milliseconds.
    static const DurationMs m_defaultSegmentLengthMs;
    
    /**
     * Finds the distance in ms from the start of the most recent playlist for a particular bitrate until the given segment id
     * @param[in] labelledBitrate The bitrate of the playlist we want.
     * @param[in] segmentNo The segment number we are interested
     * @param[out] timeUntilSegment The number of ms from the start until the segment
     * @param[in] iframeSegment If URI being queried is an Iframe segment then this will be set to true. Defaults to false.
     * @return true if label was available and the segment number was found.
     */
    virtual bool getTimeUntilSegment(const porting::string& labelledBitrate, unsigned long segmentNo, DurationMs& timeUntilSegment, bool iframeSegment = false) const;

    /**
     * Finds the segment that starts a particular distance from the start of the most recent playlist for a particular bitrate
     * @param[in] labelledBitrate The bitrate of the playlist we want.
     * @param[in] timeUntilSegment The number of ms from the start we are interested
     * @param[out] segmentNo The segment number that that includes that point from the start. For HLS, if segment number could not be found, it will be set to INVALID_SEGMENT.
     * @param[in] iframeSegment If URI being queried is an Iframe segment then this will be set to true. Defaults to false.
     */
    virtual void getSegmentByTime(const porting::string& labelledBitrate, DurationMs timeUntilSegment, unsigned long& segmentNo, bool iframeSegment = false) const;

    /** In certain cases (DASH primarily) the top-level manifest is the *ONLY*
     * manifest at-play within the session. When this happens, there are certain
     * code paths in BufferReceiver() which need to operate slightly
     * differently. This method is used to enable/disable these code paths.
     *
     * @returns true if the top-level manifest is the *ONLY* manifest
     */
    virtual bool isMonolithicManifest() { return false; }

    /** In certain cases (DASH-ISO primarily) the top-level manifest contains
     * all the stream information needed to formulate the ABR_STREAM_DETAIL
     * which is negotiated with the HOST via the refreshStreamsCallback()
     * API. In cases such as these, we can shorten the information interchange
     * between BufferReceiver and ChunkPreprocessor and up-front the stream
     * selection process.  This method is a place where present and future
     * generations of manifest files can register for this streamlined API
     * callback sequence.  We return TRUE if we have all the necessary
     * information to kick off the refreshStreamsCallback() API.
     *
     * @returns true if the manifest contains all stream details
     */
    virtual bool hasCompleteStreamDetail() { return false; }

    /**
     * For some profiles (HLS) we may get signalling of discontinuities in playlists,
     * and these discontinuities may not be at the same sequence number between different
     * bitrates so we need to check and adjust when changing bitrates.
     */
    virtual void adjustForDiscontinuities(const porting::string &oldStreamLabel, const porting::string &newStreamLabel, porting::shared_ptr<SegmentCount> &segmentCount) const {};

    virtual porting::vector<ABR_SUBCHANNEL_DETAIL> getSubchannelDetails() = 0;

    /**
     * Gets the live position in durationMs given the labelled bitrate
     * @param[in] labelledBitrate the labelled bitrate
     * @param[out] livePosition is the calculated position at the live point
     * @param[in] policy is the bandwidth policy used
     * @param[out] liveSequenceNumber is the segment number at the live point
     * @return true for success. False otherwise.
     */
    virtual bool getLivePosition(const porting::string& labelledBitrate, DurationMs& livePosition, BaseBandwidthPolicy& policy, unsigned long* liveSequenceNumber = NULL) const = 0;
protected:
    /**
     * Access the m_livePointGuard
     * @return The value of m_livePointGuard
     */
    DurationMs getLivePointGuardMs() const;

    /// The live point drift guard to apply in milliseconds.
    Primitive<DurationMs> m_livePointGuardMs;

    /// The bitrate of the most recently downloaded segment url
    abr::porting::string m_lastBitrate;

};

} // namespace abr

#endif

