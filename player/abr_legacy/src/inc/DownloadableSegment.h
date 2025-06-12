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

namespace legacy_abr {

// Forward declarations
class SegmentCount;
class SubChannel;


/**
 * Represent a single file downloaded from the net.
 */
class DownloadableSegment : public Allocatable {
public:

    /**
     * Constructor used on BufferReceiver construction to ensure that buffer receiver has a valid DownloadableSegment
     * @param session The session handle
     * @param segmentCounter The segment counter in use
     */
    DownloadableSegment(DEPRECATED_ABR_SESSION session,
                        porting::shared_ptr<SegmentCount> segmentCounter);

    /**
     * Constructor used when downloading a segment
     * @param session The session handle
     * @param segmentCounter The segment counter in use
     * @param path The URL of this segment
     * @param relativePath The URL of this segment raltive to the manifest URL
     * @param manifestUri The URL of the manifest containing this segment
     * @param segmentId The ID (segment number) of this segment.
     * @param labelledBitrate The label of the subchannel this segment belongs to.
     * @param bitrate The bitrate of this segment.
     * @param segmentParser payload-specific parser for this segment (can be NULL but don't try to use parsing functions!)
     * @param decryptKey The decryption information associated with the downloadable segment.
     * @param PesID The stream id for the data in this downloadable segment, identifying the data for refreshStreams and handleAllPES calls.
     */
    DownloadableSegment(DEPRECATED_ABR_SESSION session,
                        porting::shared_ptr<SegmentCount> segmentCounter,
                        const ByteRangeUri& uriDetails,
                        const porting::string &manifestUri,
                        const unsigned long segmentId,
                        const porting::string &labelledBitrate,
                        const BitsPerSecond bitrate,
                        porting::shared_ptr<SegmentParserBase> segmentParser,
                        porting::shared_ptr<crypt::DecryptionKey> decryptKey, 
                        abr_uint16_t PesID = 0);

    /**
     * Destructor
     */
    virtual ~DownloadableSegment();

    /**
     * Access the underlying TS buffer
     */
    const DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY *getBuffer() const;
    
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
     * Return the segment info
     * @return The segment info
     */
    const DEPRECATED_ABR_CHUNK_INFO &getSegmentInfo() const;

    /**
     * Set how far we have progressed since the first segment.
     * @param progressSinceStartMs: the time in Ms through the asset since the start point.
     */
    void setProgressSinceStartMs(const DurationMs progressSinceStartMs);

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
    void updateDownloadStatus(const Chunk::ChunkType &chunkType, const DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY &entry);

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
     * Retrieve the segment availability before download
     * @return the segment availability before download
     */
    unsigned int getSegmentAvailabilityBeforeDownload() const;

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
     * Update the preprocessing info embedded in the plaintext fragments .
     */
    void updatePlaintext();

    /**
     * Read whatever index information is available with the segment data that we currently have
     * @param[in] skipIndexParsing true if indexes will be ignored (i.e. when forcing PCR segmentation).
     * @param[in] isDownloadFile true if file is for download, not playback.
     */
    void readIndexes(bool skipIndexParsing, bool isDownloadFile);

    /**
     * This method determines if there is enough data available to allow preprocessing to be done
     * Preprocessing cannot proceed if the segment is encrypted and we do not yet have the IV
     * @return A flag indicating that there is enough data for preprocessing to be done
     */
    bool canPreprocess();

    /**
     * Get the current index_data
     * @param indexes Reference to IndexData structure to be populated
     */
    void getIndexData(porting::vector<IndexData::Index> &indexes) const;

    /**
     * Get the encryption information of this segment
     * @param[out] polarity The polarity of the encryption (not modified if the encryption state is unknown or clear)
     * @param[out] iv The initialisation vector (not modified if the encryption state is unknown or clear)
     * @return The encryption state
     */
    EncryptionState getEncryptionData(char &polarity, porting::vector<unsigned char> &iv);

    /**
     * Pass-through method to determine the encryption state of this segment
     * Ultimately the IndexReadingManager supplies this information
     * @reEvaluateState A flag indicating that we should re-parse the content rather than take the stored encryption status
     * @return The encryption state of the associated segment
     */
    EncryptionState getEncryptionState(const bool reEvaluateState);

    /**
     * Set the pre-process info at the segment after decryption for localisation
     * @param preprocessInfo The pre-process info to retain
     */
    void setPreprocessInfo(const PreprocessInfo &preprocessInfo);

    /**
     * Return the decryption key associated with this downloaded segment.
     */
    const crypt::DecryptionKey &getDecryptionKey() const;

    /// Static value indicating that no accurate segment duration is available
    static const DurationMs noAccurateSegmentDuration = 0;
    
    /**
     * This is used at the ABR_LAST_ENCRYPTED_SECTION chunk to remove padding after decryption based on length from decryption routine
     * (buffers will have been padded before decryption)
     */
    void trimBufferLength(const unsigned long rhsTrimLen);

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
     * @return the buffer containing the subtitles
     */
    const porting::vector<char> &getSubtitleBuffer() const;

    /**
     * assign a buffer containing subtitles
     * @param buffer the buffer containing the subtitles
     */
    void setSubtitleBuffer(const porting::vector<char> &buffer);

    /**
     * Reduces the current subtitle buffer size to the new length
     * Allows in-place trimming of the buffer after decryption to remove padding
     * Does nothing if length is larger than the current buffer
     * @param length the new buffer length
     */
    void trimSubtitleBuffer(const unsigned long length);

    /**
     * @brief getUriByteRange
     * @return return the byte-range linked to the current uri
     */
    ByteRange getUriByteRange() const;

    /**
     * Sets the variable that indicates if it is I-Frame
     * @param isIFrame is true if this segment is I-Frame
     */
    void setIsIFrame(const bool isIFrame);

    /**
     * Indicates if this segment is I-Frame.
     * @return true is it is I-Frame. False otherwise.
     */
    bool IsIFrame();

private:
    /// Possible asset locations for this segment
    enum SEGMENT_LOCATION {
        NEITHER = 0 ,                   /// basic type
        FIRST = 1,                      /// the first chunk in a session
        LAST = 2,                       /// the last chunk in a session
        FIRST_AND_LAST = FIRST | LAST   /// Asset consists of only one segment
    };

    /// The ABR session this segment belongs to.
    DEPRECATED_ABR_SESSION m_session;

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
    DEPRECATED_ABR_CHUNK_INFO m_segmentInfo;

    /// The TS in the file
    DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY m_segmentBuffer;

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

    /// Holds the segment availability at the point of creation
    Primitive<unsigned int> m_segmentAvailabilityBeforeDownload;

    /// The index reading manager associated with this chunk.
    IndexReadingManager<ContiguousBuffer> m_indexReadingManager;

    /// A mutex to protect the index reading manager - is used on the receiver thread and the preprocessor thread
    mutable porting::mutex m_mutexIndexReadingManager;

    /// The amount of this segment that has already been added to the buffer duration.
    Primitive<DurationMs> m_alreadyInBuffer;

    /// Used to store preprocess info for localisation
    PreprocessInfo m_preprocessInfo;

    /// The decryption key used for this segment.
    porting::shared_ptr<crypt::DecryptionKey> m_decryptionKey;

    /// A flag to set once download of an entire segment is complete
    Primitive<bool, false> m_downloadComplete;

    /// The underlying buffer may be trimmed as a consequence of decryption (because of encryption padding)
    /// therefore we need to store the original buffer details to correctly free the associated memory
    DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY m_segmentBufferBeforeTrim;

    /// The labelled bitrate as a bits per second value.
    Primitive<BitsPerSecond, 1> m_labelledBitrateAsBitsPerSecond;

    /// The payload-specific parser for this segment
    porting::shared_ptr<SegmentParserBase> m_segmentParser;

    /// The PES ID
    Primitive<abr_uint16_t> m_PesID;

    /// buffer for storing subtitles
    porting::vector<char> m_subtitleBuffer;

    /// url byte-range
    ByteRange m_uriByteRange;

    /// Indicates if it is an I-Frame segment or not.
    Primitive<bool,false> m_isIFrame;
};

} // namespace abr

#endif
