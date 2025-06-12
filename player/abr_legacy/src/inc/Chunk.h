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
#ifndef CHUNK_H
#define CHUNK_H

#include "ABR_legacy.h"
#include "EncryptionState.h"
#include "SegmentCount.h"
#include "ContiguousBuffer.h"
#include "GroupedSegmentList.h"
#include "HttpContentDownload_legacy.h"
#include "IndexReadingManager.h"
#include "PCR.h"
#include "Primitive.h"
#include "TrickModeConfiguration.h"
#include "SegmentParserBase.h"

namespace legacy_abr {

namespace mocks {
    class TrivialPreprocessor;
}

//Forward declarations
class SegmentCount;
class GroupedSegmentListBase;
class DownloadableSegment;

/**
 * Represents part of a downloadable segment
 */
class Chunk : public Allocatable{
    friend class legacy_abr::mocks::TrivialPreprocessor;
public:
    
    /**
     * A static function to trim some data from the rhs of the specified circular buffer
     * @param[in, out] buf The circular buffer to be packet-aligned
     * @param[in] rhsTrimLen The length of data to trim from the rhs of the buffer
     */
    static void trimBuffer(DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY &buf, unsigned int rhsTrimLen);

    /**
     * An enumeration of the message information carried in this chunk.
     */
    enum ChunkType {
        /** This chunk contains the start of a video segment */
        SEGMENT_VIDEO_START,
        /** This chunk contains video data in the middle of a segment */
        SEGMENT_VIDEO_MIDDLE,
        /** This chunk contains the end of a video segment */
        SEGMENT_VIDEO_END,
        /** This chunk contains subtitle information */
        SEGMENT_SUBTITLE,
        /** This chunk contains audio information */
        SEGMENT_AUDIO, 
        /** This chunk will represent a missing video chunk in the stream. */
        MISSING_VIDEO,
        /** This chunk will represent a missing audio chunk in the stream. */
        MISSING_AUDIO,
        /** This chunk will inform the chunk preprocessor that the buffer receiver is stuck */
        BUFFER_RECEIVER_IS_STUCK,
        /** This chunk represents a flush request from the client. */
        FLUSH,
        /** This chunk represents an asset change. */
        ASSET_CHANGE,
        /** This is used to supply the download deliverer with initialisation info */
        DOWNLOAD_INITIALISER,
        /** This is used to tell the chunk preprocessor to throw away any current-segment data */
        ABANDON_CURRENT_SEGMENT,
        /** This is used to pass information to chunk preprocessor */
        SEND_INFO
    };

    /**
     * Indicates whether this chunk message requires pacing or not, or carries
     * informational messages only.
     */
    enum DeliveryStatus {
        /** The chunk requires pacing. */
        REQUIRES_PACING,
        /** The chunk is part of a background download only. */
        DOWNLOAD_ONLY,
        /** The chunk is a notification message and does not require delivering */
        NOTIFICATION_ONLY
    };

    /**
     * An enumeration that holds the informatio of whether a chunk is going
     * to be delivered or not.
     */
    enum ChunkDeliveryMode {
        /** It is used to parse the asset, get the info and not deliver it */
        NOT_DELIVER,
        /** It is the default delivery mode */
        DELIVER
    };

    /**
     * Constructor where the chunk has no underlying TS.
     * @param[in] downloadableSegment The corresponding downloadable segment that this chunk references (must not be null)
     * @param[in] chunkType The type of this chunk.
     * @param[in] deliveryStatus The delivery requirements for this chunk.
     * @param[in] trickModeConfiguration The trick mode type.
     */
    Chunk(porting::shared_ptr<DownloadableSegment> downloadableSegment,
          const ChunkType chunkType,
          const DeliveryStatus deliveryStatus,
          const trick_mode::TrickModeConfiguration trickModeConfiguration = trick_mode::TrickModeConfiguration());

    /**
     * Constructor where the chunk represents actual TS data.
     * @param[in] downloadableSegment The corresponding downloadable segment that this chunk references (must not be null)
     * @param[in] chunkType The type of this chunk.
     * @param[in] deliveryStatus The delivery requirements for this chunk.
     * @param[in] buf The underlying TS data for this chunk.
     * @param[in] bufferOffset The offset of this chunk within the underlying buffer
     * @param[in] representationObservedBitrate The observed bitrate of this representation at the time of chunk download.
     */

    Chunk(porting::shared_ptr<DownloadableSegment> downloadableSegment,
          const ChunkType chunkType,
          const DeliveryStatus deliveryStatus,
          const DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY &buf,
          const unsigned int bufferOffset,
          const BitsPerSecond representationObservedBitrate);

    /**
     * Constructor to create a copy of an existing chunk but with a modified underlying buffer entry
     * @param chunk The chunk to copy from
     * @param bufferOffsetLeft The buffer offset from the "left" side of the buffer
     * @param bufferOffsetRight The data to ignore on the "right" side of the buffer
     * @param chunkType The message to associate with this chunk.
     */
    Chunk(porting::shared_ptr<Chunk> chunk,
          const unsigned int bufferOffsetLeft,
          const unsigned int bufferOffsetRight,
          const ChunkType chunkType);

    /**
     * Destructor
     */
    virtual ~Chunk();

    /**
     * Read-only access to the segment indexing.
     * @return the indexing info for the owning segment.
     */
    operator const DEPRECATED_ABR_CHUNK_INFO &() const;


    /**
     * Indicates if the chunk was successfully downloaded and
     * has usable TS data.
     * @return true if this chunk has TS data
     */
    bool isSegmentAvailable() const;

    /**
     * Indicates if the chunk was successfully downloaded.
     * @return true if this chunk is downloaded
     */
    bool isSegmentDownloaded() const;

    /**
     * Returns the size of the segment in bytes. This is
     * @return the length of the underlying TS data of this chunk in bytes.
     */
    unsigned long getSegmentBufferUsage() const;

    /**
     * Get the underlying TS for the associated segment.
     * @return The underlying TS data.
     */
    const DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY *getSegmentBuffer() const;

    /**
     * Get the underlying TS that relates to this chunk of the segment.
     * @return A circular buffer entry corresponding to the section of the segment buffer that is in use by this chunk
     */
    const DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY getChunkBuffer() const;

    /**
     * Returns true if another segment can be downloaded.
     * @return True if another segment can be downloaded.
     */
    bool canDownloadSegment() const;

    /**
     * Indicates whether the object specified is simply a trigger for a flush (no underlying content).
     * @return false - this chunk is not a flush trigger
     */
    virtual bool isFlushTrigger() const;

    /**
     * Indicates whether the object specified is simply a sendInfo.
     * @return false - this chunk is not a sendInfo
     */
    virtual bool isSendInfoType() const;

    /**
     * @brief isSendStatsType indicated whether this chunk is just a INFO chunk used to
     * notify a publishing stats request
     * @return true indicates that it is sendStats
     */
    virtual bool isSendStatsType() const;

    /**
     * Indicates whether the object specified is a download initialiser
     * @return false - this chunk is not a download initialiser
     */
    virtual bool isDownloadInitialiser() const;

    /**
     * Returns the type of this chunk.
     */
    ChunkType getChunkType() const;

    /**
     * Set the type of this chunk
     * @param chunkType The type of the chunk to set
     */
    void setChunkType(ChunkType chunkType);

    /**
     * Associate a list of segments with this chunk.
     * Once associated, the segment list MUST be freed before the chunk can be
     * released.
     * @param segmentList The segment list to associate with this chunk.
     */
    template<typename GroupedSegmentListType>
    void associateSegmentList(porting::shared_ptr<GroupedSegmentListBase> segmentList);

    /**
     * Release the reference to the segment list associated with this chunk.
     * This must be called before the chunk is freed from the delivery queue
     * if any segments have been associated with the chunk.
     * @param thisChunkPtr In absence of a non-stl port of shared_from_this, a shared_ptr to this chunk.
     */
    template<typename GroupedSegmentListType>
    porting::shared_ptr<GroupedSegmentListBase> releaseSegmentsList(porting::shared_ptr<Chunk> thisChunkPtr, porting::shared_ptr<Chunk> previousChunkPtr);

    /**
     * Split into deliverable pieces and associate with the internal segment list.
     */
    void split();

    /**
     * Indicates whether content must be in the clear before split() can be called.
     * @return true if content must be in the clear.
     */
    bool requiresClearContentForSplit() const;

    /**
     * Gets stream details from segment parser for this chunk
     * @see{SegmentParserBase::getMultipleStreamContext}
     * @return NULL or parser context
     */
    MultipleStreamContext *getMultipleStreamContext();

    /**
     * Returns the first PCR from this chunk for use as a timing reference point.
     * This call is only valid after associating a segment list with the chunk.
     * If the call is made before this an invalid PCR is returned.
     *
     * For audio and subtitle chunks this is used to store the delta between video clock and
     * audio or subtitle PTS so that the segment pcr clock matchs the video clock.
     *
     * @return The first PCR in the chunk.
     */
    legacy_iso13818_1::PCR getReferencePcr() const;

    /**
     * Changes the value returned by getReferencePcr()
     * @param ref The new reference value
     */
    void setReferencePcr(const legacy_iso13818_1::PCR& ref);

    /**
     * Return true if the chunk is 188 byte aligned.
     * @return True if the chunk is 188 byte aligned.
     */
    bool isPacketAligned() const;

    /**
     * Return true if the chunk is 16 byte aligned, suggesting it is a fully formed file level encryption chunk.
     * @return True if 16 byte aligned.
     */
    bool isFullEncryptionAligned() const;

    /**
     * flag that the segment is invalid.
     */
    void invalidateSegment();

    /**
     * Return the delivery status associated with this chunk.
     * @return The delivery status associated with this chunk.
     */
    DeliveryStatus getDeliveryStatus() const;

    /**
     * Return a flag indicating if this chunk contains segment data
     * @return A flag indicating if this chunk contains segment data
     */
    bool containsSegmentData() const;

    /**
     * return the offset of the chunk within the underlying buffer
     * @return the offset of the chunk within the underlying buffer
     */
    unsigned int getBufferOffset() const;

    /**
     * Indicates whether this chunk belongs to the first segment.
     * @return true for the first segment.
     */
    virtual bool isFirstSegment() const;

    /**
     * Indicates whether this chunk belongs to the last segment.
     * @return true for the last segment.
     */
    virtual bool isLastSegment() const;

    /**
     * The path of the owning segment
     * @return The URI of the owning segment
     */
    const porting::string &getSegmentPath() const;

    /**
     * Get the CA table ID for the owning segment of this chunk
     * @return the CA table ID for the owning segment of this chunk
     */
    unsigned char getSegmentEcmTableId() const;

    /**
     * Return the id of the owning segment.
     * @return The id of the owning segment
     */
    unsigned long getSegmentId() const;

    /**
     * Parse the chunk - delegated to the owning segment
     */
    void parseSegment();

    /**
     * Returns the currently registered segment parser
     * @return the current SegmentParser
     */
    porting::shared_ptr<SegmentParserBase> getSegmentParser();

    /**
     * @returns true if the payload contains TS packets
     */
    bool isTsSegment() const;
        
    /**
     * @returns true if the payload contains IsoBmff Boxes
     */
    bool isIsoBmffSegment() const;

    /**
     * @returns true if the payload contains subtitle text
     */
    bool isSubtitleSegment() const;

    /**
     * @returns true if the payload contains audio data
     */
    bool isAudioSegment() const;

    /**
     * Return a string identifying this chunk for logging
     */
    porting::string getIdentifyingString() const;

    /**
     * Update the preprocessing info embedded in the plaintext fragments of the segment.
     */
    void updateSegmentPlaintext();

    /**
     * Pass-through method to ask the associated DownloadableSegment if there is enough data available to allow preprocessing to be done
     * Preprocessing cannot proceed if the segment is encrypted and we do not yet have the IV
     * @return A flag indicating that there is enough data for preprocessing to be done
     */
    bool canPreprocess();

    /**
     * A pass-through method that returns the current index data for the associated segment
     * @param indexes Reference to IndexData structure to be populated
     */
    void getIndexData(porting::vector<IndexData::Index> &indexes) const;

    /**
     * Pass-through function to get the encryption information of this segment - ultimately IndexReadingManager supplies this
     * @param[out] polarity The polarity of the encryption (not modified if the encryption state is unknown or clear)
     * @param[out] iv The initialisation vector (not modified if the encryption state is unknown or clear)
     * @return The encryption state
     */
    EncryptionState getEncryptionData(char &polarity, porting::vector<unsigned char> &iv) const;

    /**
     * Pass-through method to determine the encryption state of this segment
     * Ultimately the IndexReadingManager supplies this information
     * @reEvaluateState A flag indicating that we should re-parse the content rather than take the stored encryption status
     * @return The encryption state of the associated segment
     */
    EncryptionState getEncryptionState(const bool reEvaluateState);

    /**
     * Set the pre-process info at the segment after decryption
     * @param preprocessInfo The pre-process info to retain
     */
    void setSegmentPreprocessInfo(const PreprocessInfo &preprocessInfo);

    /**
     * Return the downloadable segment associated with this chunk.
     * @return The downloadable segment associated with this chunk.
     */
    porting::shared_ptr<DownloadableSegment> getDownloadableSegment() const;
    
    /**
     * This is used at the ABR_LAST_ENCRYPTED_SECTION chunk to remove padding after decryption based on length from decryption routine
     * (buffers will have been padded before decryption)
     */
    void trimBufferLength(const unsigned long rhsTrimLen);

    /**
     * Return the amount of content beyond the wrap point of the circular buffer (zero if not wrapped)
     * @return the amount of content beyond the wrap point of the circular buffer (zero if not wrapped)
     */
    unsigned int getCircularBufferWrapBytes();

    /**
     * Return a flag indicating if the parent segment crosses the circular buffer wrap point
     * @return a flag indicating if the parent segment crosses the circular buffer wrap point
     */
    bool segmentWrapsCircularBuffer();

     /**
     * Get the absolute PCR of the segment, tranform the to milisecond and store in reverse order. 
     * @param [out] vector of absolute millisecond of each PCR, stored in reverse order
     */
    template<typename GroupedSegmentListType>
    void getSegmentsPCRInMilliseconds(porting::vector<DurationMs> &vector);

    /**
     * @see DownloadableSegment::getPesID()
     */
    abr_uint16_t getPesID() const;
    /**
     * @see DownloadableSegment::getSubtitleBuffer()
     */
    const porting::vector<char> &getSubtitleBuffer() const;
    /**
     * @returns PCR value of first PTS in DownloadableSegment DEPRECATED_ABR_CHUNK_INFO
     */
    legacy_iso13818_1::PCR getFirstPts() const;

private:
    /**
     * Calculate and store the accurate bitrate of this chunk.
     * Return a string generated from the chunk type
     * @return a string generated from the chunk type
     */
    porting::string getChunkTypeString() const;

    ///The segment this chunk belongs to
    porting::shared_ptr<DownloadableSegment> m_downloadableSegment;

    ///This CB entry represents the underlying content up to the end of this chunk - set at the time the chunk is created.
    ///Only ever modified if preprocessing of the last chunk in a segment causes the buffer to be trimmed
    DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY m_buf;

    ///The offset of the chunk within the underlying buffer
    Primitive<unsigned int> m_bufferOffset;

    ///Chunk type.
    Primitive<ChunkType, SEGMENT_VIDEO_START> m_chunkType;

    /// Indicates whether this chunk requires pacing to the client.
    const Primitive<DeliveryStatus, REQUIRES_PACING> m_deliveryStatus;

    /// A list of the segments generated from this chunk. Take some care here,
    /// since the segments hold a reference to the chunk also, and the chunk
    /// now holds a list to the segments.  Neither can use weak pointers, since
    /// at some point in their lifecycle they are the only thing referencing
    /// the group collectively.
    porting::shared_ptr<GroupedSegmentListBase> m_segments;

    /// A reference PCR.
    legacy_iso13818_1::PCR m_referencePcr;

    /// the observed bitrate of this representation.
    Primitive<BitsPerSecond> m_representationObservedBitrate;

};

} // namespace abr

#include "ChunkInline.h"

#endif
