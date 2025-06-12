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
#ifndef DOWNLOADABLESEGMENT_H
#define DOWNLOADABLESEGMENT_H

#include "Chunk.h"
#include "ConsumerCallback.h"
#include "DecryptionKey.h"
#include "EncryptionState.h"
#include "PortableObjects.h"
#include "PreprocessInfo.h"
#include "Primitive.h"
#include "SystemCounter.h"
#include "SegmentParserBase.h"
#include "TSSegmentParser.h"
#include "ByteRangeUri.h"
#include "SegmentData.h"
#include "UtcTimeInstant.h"

namespace abr {

// Forward declarations
class SegmentCount;
class SubChannel;
struct MetadataBase;

/**
 * Represent a single file downloaded from the net.
 */
class DownloadableSegment : public Allocatable {
public:

    /**
     * Constructor used on BufferReceiver construction to ensure that buffer receiver has a valid DownloadableSegment
     * @param segmentCounter The segment counter in use
     */
    DownloadableSegment(porting::shared_ptr<SegmentCount> segmentCounter);

    /**
     * Constructor used when downloading a segment
     * @param segmentCounter The segment counter in use
     * @param path The URL of this segment
     * @param relativePath The URL of this segment raltive to the manifest URL
     * @param manifestUri The URL of the manifest containing this segment
     * @param segmentId The ID (segment number) of this segment.
     * @param labelledBitrate The label of the subchannel this segment belongs to.
     * @param bitrate The bitrate of this segment.
     * @param segmentParser payload-specific parser for this segment (can be NULL but don't try to use parsing functions!)
     * @param decryptKey The decryption information associated with the downloadable segment.
     * @param streamType Source stream type for this segment
     * @param isFirstAfterDiscontinuity is true if this segment follows a discontinuity tag.
     * @param PesID The stream id for the data in this downloadable segment, identifying the data for refreshStreams and handleAllPES calls.
     * @param isIFrame is true if this segment represents just an I-frame.
     * @param m_iFrameSkipCount to know iframe skip count while trick play.
     */
    DownloadableSegment(porting::shared_ptr<SegmentCount> segmentCounter,
                        const ByteRangeUri& uriDetails,
                        const porting::string &manifestUri,
                        const unsigned long segmentId,
                        const porting::string &labelledBitrate,
                        const BitsPerSecond bitrate,
                        porting::shared_ptr<SegmentParserBase> segmentParser,
                        porting::shared_ptr<crypt::DecryptionKey> decryptKey,
                        ABR_STREAM_TYPE streamType,
                        bool isFirstAfterDiscontinuity = false,
                        abr_uint16_t PesID = 0,
                        const bool isIFrame = false,
                        int m_iFrameSkipCount = 1);

    /**
     * Destructor
     */
    virtual ~DownloadableSegment();

    /**
     * Access the underlying TS buffer
     */
    const ABR_CIRCULAR_BUFFER_ENTRY *getBuffer() const;

    /**
     * Call to indicate that this is the first segment of the asset.
     */
    void setIsFirst();

    /**
     * Indicates whether this is the first segment of the asset.
     * @return true for the first segment.
     */
    bool isFirst() const;

    /**
     * Call to indicate that this is the last segment of the asset.
     */
    void setIsLast();

    /**
     * Indicates whether this is the last segment of the asset.
     * @return true for the last segment.
     */
    bool isLast() const;

    /**
     * The path from which the segment was downloaded.
     * @return The URI from which the segment was downloaded.
     */
    const porting::string &getAbsolutePath() const;

    /**
     * The path, relative to the manifest URI, from which the segment was downloaded.
     * @return The relative URI from which the segment was downloaded.
     */
    const porting::string &getRelativePath() const;

    /**
     * The uri of the manifest from which the segment was downloaded.
     * @return The uri of the manifest from which the segment was downloaded.
     */
    const porting::string &getManifestUri() const;

    /**
     * Return the segment id.
     * @return The segment id
     */
    unsigned long getSegmentId() const;

    /**
     * Return the iframe skip count
     * @return iframe skip count
     */
    int getIframeSkipCountWhileTrickPlay() const;

    /**
     * Return the segment info
     * @return The segment info
     */
    const ABR_CHUNK_INFO &getSegmentInfo() const;

    /**
     * Set how far we have progressed since the first segment.
     * @param progressSinceStartMs: the time in Ms through the asset since the start point.
     */
    void setProgressSinceStartMs(const DurationMs progressSinceStartMs);

    /**
     * A method for populating program date time and segment duration in the ABR_CHUNK_INFO structure.
     * @param programDateTime Program date time to save in the structure.
     * @segmentDuration Segment duration to save in the structure.
     * @bitrate Bitrate to save in the structure.
     */
    void populateChunkInfo(const UtcTimeInstant& programDateTime,
                           const DurationMs segmentDuration,
                           const BitsPerSecond bitrate,
                           int horizontalRes = 0,
                           int verticalRes = 0);

    /**
     * Set how far we have progressed since the first segment.
     * @param segmentStartTime: segment start as in MPD Ms.
     */
    void setSegmentStartTime(const uint64_t segmentStartTime);

    /**
     * Set presentation time of a given segment from start of manifest.
     * time.
     */
    void setSegmentPresentationTimeline(const uint64_t segmentPresentationTime);

    /**
     * Return a flag indicating that this segment is valid
     * @return a flag indicating that this segment is valid
     */
    bool isValid() const;

    /**
     * Return a flag indicating that this segment is available (ie. downloaded and valid)
     * @return a flag indicating that this segment is available
     */
    bool isAvailable() const;

    /**
     * Return a flag indicating that this segment is downloaded
     * @return a flag indicating that this segment is downloaded
     */
    bool isDownloaded() const;

    /**
     * Returns true if another segment can be downloaded.
     * @return True if another segment can be downloaded.
     */
    bool canDownloadSegment() const;

    /**
     * Get the CA table ID for this segment.
     */
    unsigned char getEcmTableId() const;

    /**
     * flag that the segment is invalid.
     */
    void invalidate();

    /**
     * Parse the full segment
     */
    void parse();

    /**
     * @returns the currently configured segment parser.
     */
    porting::shared_ptr<SegmentParserBase> getSegmentParser();

    /**
     * Specifies the accuracy of a given duration.
     */
    enum DurationAccuracy {
        UnknownDuration, ///< The duration is unknown.
        GuesstimatedDuration, ///< The duration is a best guess
        EstimatedDuration, ///< The duration is estimated (e.g. average duration specified in PTR file)
        PrescribedDuration, ///< The duration is prescribed in metadata (e.g. #EXTINF in media M3U8)
        ObservedDuration ///< The duration is observed from the content itself
    };
    /**
     * Try to update the duration of the segment in milliseconds.
     * @param segmentDurationMs The duration of the segment in milliseconds.
     * @param durationAccuracy Whether the duration being provided is known to be accurate.
     */
    void setSegmentDurationMs(const DurationMs segmentDurationMs, const DurationAccuracy durationAccuracy);

    /**
     * Return the duration of the owning segment in milliseconds.
     * @param[out] segmentDurationMs The duration of the segment.
     * @return The accuracy of the duration returned.
     */
    DurationAccuracy getSegmentDurationMs(DurationMs &segmentDurationMs) const;

    /**
     * Returns the bitrate this segment belongs to.
     * @return the bitrate this segment belongs to.
     */
    porting::string getLabelledBitrate() const;

    /**
     * Returns the accurate bitrate, calculated from file size and duration.
     * @return the accurate bitrate, calculated from file size and duration.
     */
    BitsPerSecond getBitrate() const;

    /**
     * Calculate the accurate bitrate of this segment
     */
    void calculateAccurateBitrate();

    /**
     * Returns the size of the segment in bytes.
     * @return the length of the underlying TS data of this segment in bytes.
     */
    unsigned long getSize() const;

    /**
     * Update the download status - called when a new TS chunk is created
     * @param chunkType The chunk type that has just been created
     * @param entry The new circular buffer entry details
     */
    void updateDownloadStatus(const Chunk::ChunkType &chunkType, const ABR_CIRCULAR_BUFFER_ENTRY &entry);

    /**
     * Establish the download time
     */
    void setDownloadTime(const DurationMs downloadTime);

    /**
     * access the download time
     * @return the download time
     */
    DurationMs getDownloadTime() const;

    /**
     * Sets the duration of this segment that has been added to the buffer.
     * @param contentAddedToBuffer The duration of content that has been added to the buffer
     */
    void setIsAlreadyInBuffer(const DurationMs contentAddedToBuffer);

    /**
     * Return the duration of this segment that has been added to the buffer.
     * @return the duration of this segment that has been added to the buffer.
     */
    DurationMs getAmountAlreadyInBuffer() const;
    /**
     * Check if PreprocessInfo is prepared.
     */
    bool isPreprocessInfoReady();

    /**
     * Set the pre-process info at the segment after decryption for localisation
     * @param preprocessInfo The pre-process info to retain
     */
    void setPreprocessInfo(const PreprocessInfo &preprocessInfo);

    /**
     * Set the result of the preprocess callback
     * @param[in] preprocessResult the result of the preprocess callback
     */
    void setPreprocessResult(const int preprocessResult);

    /**
     * Get the result of the preprocess callback
     * @return the result of the preprocess callback
     */
    int getPreprocessResult() const;

    /**
     * Return the decryption key associated with this downloaded segment.
     */
    const crypt::DecryptionKey &getDecryptionKey() const;

    /// Static value indicating that no accurate segment duration is available
    static const DurationMs noAccurateSegmentDuration = 0;

    /**
     * This is trimming the buffer from the front and the end of the buffer. In synchronous mode, this is used at the
     * ABR_LAST_ENCRYPTED_SECTION chunk to remove padding after decryption based on length from decryption routine.
     * In asynchrnous mode, it is used not only removing the padding but also removing the residue at the front of
     * the buffer after the decryption. This is especially useful when handling encrypted i-frame only stream.
     */
    void trimBuffer(const Padding& paddingInfo);

    /**
     * Return a flag indicating if this segment crosses the circular buffer wrap point
     * @return a flag indicating if this segment crosses the circular buffer wrap point
     */
    bool wrapsCircularBuffer();

    /**
     * The labelled bitrate of this downloadable segment as a bits per second value. This is used for status feedback.
     * @return The labelled bitrate of this downloadable segment as a bits per second value.
     */
    BitsPerSecond getLabelledBitrateAsBitsPerSecond() const;

    /**
     * Set the download callback structure that this segment is to use to free cyclic object data.
     */
    void setDownloadCallbacks(HttpDownloadCallback *downloadCallback);

    /**
     * Set bitrate to use if different to subchannel label (octoshape X-Bitrate header)
     * @param bitrate new bitrate to use for status feedback
     */
    void updateLabelledBitrateAsBitsPerSecond(const BitsPerSecond bitrate);

    /**
     * Gets the PES ID
     * @return the member PES ID
     */
    abr_uint16_t getPesID() const;

    /**
     * Assigns data recieved from async HttpClient
     * @param fragment Fragment that has been received
     * @param handle Handle to HttpClient to free Fragment
     */
    void setSegmentData(const Fragment& fragment, HttpHandleWrapper::Ptr handle);

    /**
     * Reduces the current SegmentData buffer size by the given amount
     * Allows in-place trimming of the buffer after decryption to remove padding
     * @param left the amount to remove from the start of the buffer
     * @param right the amount to remove from the end of the buffer
     */
    void trimSegmentData(const unsigned int left, const unsigned int right);

    /**
     * Provides the trimmed SegmentData, giving a view of the active fragment data for parsing/segmenting
     * @returns trimmed ScatterCursor
     */
    const ScatterCursor& getSegmentCursor() const;

    /**
     * @brief getUriByteRange
     * @return return the byte-range linked to the current uri
     */
    ByteRange getUriByteRange() const;

    /**
     * Indicates if this segment is I-Frame.
     * @return true is it is I-Frame. False otherwise.
     */
    bool IsIFrame();

    /**
     * Stores the bulk-localisation state for the DownloadableSegment
     * @param bulkLocalised set to true if bulk localisation has been detected
     */
    void setBulkLocalised(bool bulkLocalised);

    /**
     * Indicates whether this segment contains bulk-localised content (eg not clear TS data)
     * @return true if bulk localisation has been detected
     */
    bool isBulkLocalised() const;

    /**
     * Shows if: i) the segment follows a discontinuity flag in the manifest, this known at time of segment construction.
     *          ii) the segment retrieval is accompanied by a discontinuity override flag in the http headers, this is known at time of retrieval.
     * @return true if the segment follows a discontinuity. False otherwise.
     */
    bool isFirstSegmentAfterDiscontinuity() const;

    /**
     * Shows if the segment follows an internally generated discontinuity, an underflow or seek.
     * @return true if the segment follows an internally generated discontinuity. False otherwise.
     */
    bool isFirstSegmentAfterInternalDiscontinuity() const;
    /**
     * Marks the segment as following an externally triggered discontinuity, such as from the manifest, or from http headers.
     */
    void setFirstSegmentAfterDiscontinuity();

    /**
     * Marks the segment as following an internally generated discontinuity, an underflow or seek.
     */
    void setFirstSegmentAfterInternalDiscontinuity();

    /**
     * Gets the segment counter of the downloadable segment.
     * @return the segment counter of the downloadable segment.
     */
    porting::shared_ptr<SegmentCount> getSegmentCounter() const;

    /**
     * An identifying string for logging, includes uri and range information.
     * @return An identifying string for logging, includes uri and range information.
     */
    const porting::string &getLoggingId() const;

    /**
     * @param token Sets the chunk token to this value
     */
    void setChunkToken(ABR_CHUNK_TOKEN token);

    /**
     * @returns the chunk token for this chunk
     */
    ABR_CHUNK_TOKEN getChunkToken() const;

    /**
     * The reference PTS is generally the same as the first PTS, but can be calculated by the preprocess callback or CSM
     * Used for synchronising between audio/video streams
     * @returns ABR_CHUNK_INFO::_info.referencePts stored in this segment
     */
    ABR_PTS_90_KHZ getSegmentReferencePts() const;

    /*
     * @returns same as getSegmentReferencePts() but as a PCR object
     */
    iso13818_1::PCR getSegmentReferencePtsAsPcr() const;

    /*
     * @returns true if the ABR_CHUNK_INFO::_info.referencePts stored in this segment is not ABR_PTS_90_KHZ_UNDEFINED
     */
    bool hasValidSegmentReferencePts() const;

    /**
     * Calls the handleStartOfChunk callback for this DownloadableSegment (getting latest ABR_CHUNK_INFO for the call)
     * @param callback Callback structure
     */
    void deliverStartOfChunk(DelivererCallback& callback);

    /**
     * Attaches CsmLicense to preprocess info for this segment
     * @param license CsmLicense data
     */
    void addCsmLicense(const porting::shared_ptr<CsmLicense>& license);

    /**
     * Set dateRangeInfo pointer and dateRangeCount in the segmentInfo.
     * @param dateRangeInfo Pointer to the first ABR_DATE_RANGE_INFO object that contains date range information for this segment.
     * @param dateRangeCount Number of ABR_DATE_RANGE_INFO objects.
     * @param data Pointer to the struct containing data (HLS only).
     */
    void setDateRangeInfo(ABR_DATE_RANGE_INFO *dateRangeInfo, unsigned long dateRangeCount, porting::shared_ptr<MetadataBase> data);
    /**
      * Set period id.
      * @param periodId Period id of the segment
      */
    void setPeriodIdForThisSegment(porting::string& periodId);

    /**
     * Accessor for saved period ID. As of writing this its used to
     * record the downloadable segment's period id in slot entries past
     * the lifetime of the DownloadableSegment.
     */
    const porting::string& getPeriodId() { return m_periodId; }
private:
    /// Possible asset locations for this segment
    enum SEGMENT_LOCATION {
        NEITHER = 0 ,                   /// basic type
        FIRST = 1,                      /// the first chunk in a session
        LAST = 2,                       /// the last chunk in a session
        FIRST_AND_LAST = FIRST | LAST   /// Asset consists of only one segment
    };
    /// An interface to use for making download related requests to the client.
    HttpDownloadCallback * m_downloadCallback;

    /// The segment counter to notify.
    porting::shared_ptr<SegmentCount> m_segmentCounter;

    /// Path from which the segment was downloaded
    const porting::string m_absolutePath;

    /// Path from which the segment was downloaded relative to this segment's manifest
    const porting::string m_relativePath;

    /// Uri of this segment's manifest
    const porting::string m_manifestUri;

    /// The segment id on the server.
    const Primitive<unsigned long> m_segmentId;

    /// Indexing associated with the segment
    ABR_CHUNK_INFO m_segmentInfo;

    /// The TS in the file
    ABR_CIRCULAR_BUFFER_ENTRY m_segmentBuffer;

    /// The underlying buffer may be trimmed as a consequence of decryption (because of encryption padding)
    /// therefore we need to store the original buffer details to correctly free the associated memory
    ABR_CIRCULAR_BUFFER_ENTRY m_segmentBufferBeforeTrim;

    SegmentData m_segmentData;

    /// Indicates the location of this segment in the asset
    Primitive<SEGMENT_LOCATION, NEITHER> m_segmentLocation;

    /// A flag to indicate if the segment content is valid.
    Primitive<bool, true> m_isValid;

    /// The duration of this segment in milliseconds.
    Primitive<DurationMs> m_segmentDurationMs;

    /// A flag indicating whether or not we consider the duration to be accurate
    Primitive<DurationAccuracy> m_segmentDurationAccuracy;

    /// the subchannel bitrate that this chunk belongs to.
    porting::string m_labelledBitrate;

    /// the actual bitrate of this chunk.
    Primitive<BitsPerSecond> m_bitrate;

    /// The observed segment download time.
    Primitive<DurationMs> m_segmentDownloadTime;

    /// The amount of this segment that has already been added to the buffer duration.
    Primitive<DurationMs> m_alreadyInBuffer;

    /// Used to store preprocess info for localisation
    PreprocessInfo m_preprocessInfo;

    /// Used to store the result of the preprocess callback
    Primitive<int, PREPROCESSING_NOT_DONE> m_preprocessResult;

    /// The decryption key used for this segment.
    porting::shared_ptr<crypt::DecryptionKey> m_decryptionKey;

    /// A flag to set once download of an entire segment is complete
    Primitive<bool, false> m_downloadComplete;

    /// The labelled bitrate as a bits per second value.
    Primitive<BitsPerSecond, 1> m_labelledBitrateAsBitsPerSecond;

    /// The payload-specific parser for this segment
    porting::shared_ptr<SegmentParserBase> m_segmentParser;

    /// The PES ID
    Primitive<abr_uint16_t> m_PesID;

    /// url byte-range
    ByteRange m_uriByteRange;

    /// Indicates if it is an I-Frame segment or not.
    Primitive<bool, false> m_isIFrame;

    /// A flag indicating whether or not we consider the data to be bulk-localised (AES encrypted or similar, after preprocessing)
    /// Note: Bulk localisation is only used with TS, so this being true also implies use of TS data.
    Primitive<bool> m_bulkLocalised;

    /// A flag that shows if this segment follows a discontinuity flag
    Primitive<bool, false> m_isFirstAfterDiscontinuity;

    /// String that identifies this segment for logging
    const porting::string m_identifier;

    /// A flag that shows if this segment follows an internal discontinuity flag
    Primitive<bool, false> m_isFirstAfterInternalDiscontinuity;

    /// count of iframe skipped while trick play
    int m_iFrameSkipCount;

    /// A pointer to structure that stores date range data (HLS only)
    porting::shared_ptr<MetadataBase> m_dateranges;

    /// Has this segment's size already been tracked in the SegmentCount classes allocation tracker
    Primitive<bool> m_sizeTracked;

    /// Holds the period Id to which this segment belongs to
    porting::string m_periodId;
};

/**
 * A base structure for storing date range data (HLS only).
 */
struct MetadataBase {
    virtual ~MetadataBase() {}
};

} // namespace abr

#endif
