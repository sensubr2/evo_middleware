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

#include "ABR.h"
#include "EncryptionState.h"
#include "SegmentCount.h"
#include "ConsumerCallback.h"
#include "ContiguousBuffer.h"
#include "GroupedSegmentList.h"
#include "PCR.h"
#include "PreprocessInfo.h"
#include "Primitive.h"
#include "TrickModeConfiguration.h"
#include "SegmentParserBase.h"
#include "ID3TagParser.h"

namespace abr {

namespace mocks {
    class TrivialPreprocessor;
}

//Forward declarations
class SegmentCount;
class GroupedSegmentListBase;
class DownloadableSegment;
struct DelivererCallback;

/**
 * Represents part of a downloadable segment
 */
class Chunk : public Allocatable{
    friend class abr::mocks::TrivialPreprocessor;
public:
    /**
     * A static function to trim some data from the lhs of the specified circular buffer
     * @param[in, out] buf The circular buffer to be packet-aligned
     * @param[in] lhsTrimLen The length of data to trim from the lhs of the buffer
     */
    static void trimBufferLeft(ABR_CIRCULAR_BUFFER_ENTRY &buf, unsigned long lhsTrimLen);

    /**
     * A static function to trim some data from the rhs of the specified circular buffer
     * @param[in, out] buf The circular buffer to be packet-aligned
     * @param[in] rhsTrimLen The length of data to trim from the rhs of the buffer
     */
    static void trimBufferRight(ABR_CIRCULAR_BUFFER_ENTRY &buf, unsigned long rhsTrimLen);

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
        SEND_INFO,
        /** This is a horrible hack to flush only the subtitles away */
        FLUSH_SUBS_ONLY,
        /** */
        VIDEO_IFRAME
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
     * An enumeration that holds the information of whether a chunk is going
     * to be delivered or not.
     */
    enum ChunkDeliveryMode {
        /** It is used to parse the asset, get the info and not deliver it */
        NOT_DELIVER,
        /** It is the default delivery mode */
        DELIVER
    };

    /**
     * Indicates whether a certain stream flag status is delivered or not known
     */
    enum StreamFlagDeliveredStatus {
        UNKNOWN,
        DELIVERED
    };

    /** Bit field providing the convex hull of all flags that are not a problem if set by the Chunk objects. */
    static const unsigned int STREAM_FLAGS_SUBSET = (ABR_STREAM_INFO_LAST_OF_A_PERIOD | ABR_STREAM_INFO_CLEAR_FLAGS);

    /**
     * Constructor where the chunk has no underlying TS.
     * @param[in] downloadableSegment The corresponding downloadable segment that this chunk references (must not be null)
     * @param[in] chunkType The type of this chunk.
     * @param[in] deliveryStatus The delivery requirements for this chunk.
     * @param[in] trickModeConfiguration The trick mode type.
     * @param[in] entryNum is the number of this iframe
     * @param[in] durationUntilFrameMs is the duration in ms until the entryNum iframe
     */
    Chunk(porting::shared_ptr<DownloadableSegment> downloadableSegment,
          const ChunkType chunkType,
          const DeliveryStatus deliveryStatus,
          const trick_mode::TrickModeConfiguration trickModeConfiguration = trick_mode::TrickModeConfiguration(),
          const int entryNum = -1,
          const DurationMs durationUntilFrameMs = -1,
          const unsigned int streamInfo = ABR_STREAM_INFO_CLEAR_FLAGS);

    /**
     * Constructor where the chunk represents actual TS data.
     *
     * For iframe trickmodes, the circular buffer entry is a subset of a circular buffer entry already contained
     * in the downloadable segment. In this case we cannot overwrite the circular buffer entry in the downloadable
     * segment or the memory of the replaced circular buffer entry will be lost. Thus for this case the chunk needs
     * to free the circular buffer entry passed in itself.
     *
     * @param[in] downloadableSegment The corresponding downloadable segment that this chunk references (must not be null)
     * @param[in] chunkType The type of this chunk.
     * @param[in] deliveryStatus The delivery requirements for this chunk.
     * @param[in] buf The underlying TS data for this chunk.
     * @param[in] downloadCallback The allocator object that knows how to free "buf".
     * @param[in] bufferOffset The offset of this chunk within the underlying buffer
     * @param[in] representationObservedBitrate The observed bitrate of this representation at the time of chunk download.
     * @param[in] entryNum is the number of this iframe
     * @param[in] durationUntilFrameMs is the duration in ms until the entryNum iframe
     */

    Chunk(porting::shared_ptr<DownloadableSegment> downloadableSegment,
          const ChunkType chunkType,
          const DeliveryStatus deliveryStatus,
          const ABR_CIRCULAR_BUFFER_ENTRY &buf,
          HttpDownloadCallback *downloadCallback,
          const unsigned int bufferOffset,
          const BitsPerSecond representationObservedBitrate,
          const int entryNum = -1,
          const DurationMs durationUntilFrameMs = -1,
          const unsigned int streamInfo = ABR_STREAM_INFO_CLEAR_FLAGS);

    /**
     * Constructor to create a copy of an existing chunk but with a modified underlying buffer entry
     * @param chunk The chunk to copy from
     * @param bufferOffsetLeft The buffer offset from the "left" side of the buffer
     * @param bufferOffsetRight The data to ignore on the "right" side of the buffer
     * @param chunkType The message to associate with this chunk.
     * @param[in] entryNum is the number of this iframe
     * @param[in] durationUntilFrameMs is the duration in ms until the entryNum iframe
     */
    Chunk(porting::shared_ptr<Chunk> chunk,
          const unsigned int bufferOffsetLeft,
          const unsigned int bufferOffsetRight,
          const ChunkType chunkType,
          const int entryNum = -1,
          const DurationMs durationUntilFrameMs = -1);

    /**
     * Destructor
     */
    virtual ~Chunk();

    /**
     * Read-only access to the segment indexing.
     * @return the indexing info for the owning segment.
     */
    operator const ABR_CHUNK_INFO &() const;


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
     * Get skipped iframe count while trick play
     * @return return count of iframe skipped as per current trick play speed
     */
    int getIframeSkipCountWhileTrickPlay() const;

    /**
     * Returns the size of the segment in bytes. This is
     * @return the length of the underlying TS data of this chunk in bytes.
     */
    unsigned long getSegmentBufferUsage() const;

    /**
     * Get the underlying TS for the associated segment.
     * @return The underlying TS data.
     */
    const ABR_CIRCULAR_BUFFER_ENTRY *getSegmentBuffer() const;

    /**
     * Get the underlying TS that relates to this chunk of the segment.
     * @return A circular buffer entry corresponding to the section of the segment buffer that is in use by this chunk
     */
    const ABR_CIRCULAR_BUFFER_ENTRY getChunkBuffer() const;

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
     * @brief isCsmLicenseType indicated whether this chunk is a CSM License for the next StartOfChunk callback 
     * @return true indicates that it is ChunkCsmLicense
     */
    virtual bool isCsmLicenseType() const;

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
     * Set the chunk flags metainfo bit field. Though this uses ABR_STREAM_INFO_FLAGS
     * Not all the bits in the FLAGS list is applicable here.
     */
    void setFlags(unsigned int flags);

    /**
     * Get the chunk flags metainfo bit field.
     */
    unsigned int flags() const;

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
     * @param isFirstAfterDiscontinuity is true if thisChunkPtr is first after discontinuity.
     * @param isFirstAfterInternalDiscontinuity is true if thisChunkPtr is first after an internally triggered discontinuity.
     */
    template<typename GroupedSegmentListType>
    porting::shared_ptr<GroupedSegmentListBase> releaseSegmentsList(porting::shared_ptr<Chunk> thisChunkPtr, 
                                                                    porting::shared_ptr<Chunk> previousChunkPtr,
                                                                    const bool isFirstAfterDiscontinuity = false,
                                                                    const bool isFirstAfterInternalDiscontinuity = false);

    /**
     * Split into deliverable pieces and associate with the internal segment list.
     */
    void split();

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
    iso13818_1::PCR getReferencePcr() const;

    /**
     * Changes the value returned by getReferencePcr()
     * @param ref The new reference value
     */
    void setReferencePcr(const iso13818_1::PCR& ref);

    /**
     * Return true if the chunk is 188 byte aligned.
     * @return True if the chunk is 188 byte aligned.
     */
    bool isPacketAligned() const;

    /**
     * flag that the segment is invalid.
     */
    void invalidateSegment();

    /**
     * Return a flag indicating if this chunk contains segment data
     * @return A flag indicating if this chunk contains segment data
     */
    bool containsSegmentData() const;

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
     * Return the labelled bitrate of the owning segment.
     * @return The labelled bitrate of the owning segment
     */
    porting::string getLabelledBitrate() const;

    /**
     * Parse the chunk - delegated to the owning segment
     */
    void parseSegment();

    /**
     * Returns the currently registered segment parser
     * @return the current SegmentParser
     */
    porting::shared_ptr<SegmentParserBase> getSegmentParser() const;

    /**
     * @returns true if the payload contains TS packets
     */
    bool isTsSegment() const;
        
    /**
     * @returns true if the payload contains IsoBmff Boxes
     */
    bool isIsoBmffSegment() const;

    /**
     * Return a string identifying this chunk for logging
     */
    porting::string getIdentifyingString() const;

    /**
     * Return the downloadable segment associated with this chunk.
     * @return The downloadable segment associated with this chunk.
     */
    porting::shared_ptr<DownloadableSegment> getDownloadableSegment() const;

    /**
     * This is trimming the buffer from the front and the end. In synchronous mode, this is used at the
     * ABR_LAST_ENCRYPTED_SECTION chunk to remove padding after decryption based on length from decryption routine.
     * In asynchrnous mode, it is used not only removing the padding but also removing the residue at the front of
     * the buffer after the decryption. This is especially useful when handling encrypted i-frame only stream.
     */
    void trimBuffer(const Padding& paddingInfo);

    /**
     * Return the amount of content beyond the wrap point of the circular buffer (zero if not wrapped)
     * @return the amount of content beyond the wrap point of the circular buffer (zero if not wrapped)
     */
    unsigned int getCircularBufferWrapBytes();

    /**
     * Get the absolute PCRs of the segment, transform them to miliseconds and store in reverse order.
     * @param [out] vector of absolute milliseconds of each PCR, stored in reverse order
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
    const ScatterCursor &getSegmentCursor() const;
    /**
     * @returns PCR value of first PTS in DownloadableSegment ABR_CHUNK_INFO
     */
    iso13818_1::PCR getFirstPts() const;

    /**
     * Indicates whether this chunk contains bulk-localised content (eg not clear TS data)
     * @return true if bulk localisation has been detected
     */
    bool isBulkLocalised() const;

    /**
     * Indicates whether this chunk is a trigger for flushing only subtitles.
     * @return true if the intention is to trigger flushing subs with this chunk.
     */
    virtual bool isSubOnlyFlush() const;

    /**
     * @param token Sets the chunk token to this value
     */
    void setChunkToken(ABR_CHUNK_TOKEN token);
    /**
     * @returns the chunk token for this chunk
     */
    ABR_CHUNK_TOKEN getChunkToken() const;

    /**
     * Calls the handleStartOfChunk callback for this Chunk (getting latest ABR_CHUNK_INFO for the call)
     * @param callback Callback structure
     */
    void deliverStartOfChunk(DelivererCallback& callback);

    ///@{
    ///@name Methods for detecting encrypted content after preprocessing
    bool isoDataIsEncrypted();
    bool tsDataContainsSyncByte(const ABR_CIRCULAR_BUFFER_ENTRY& entry);
    bool tsDataContainsSyncByte(const ScatterCursor& cursor);
    ///@}

    int getEntryNum();
    DurationMs getDurationUntilFrameMs();


    /// Following flags are used to track the status of stream flags that have been delivered.
    Primitive<StreamFlagDeliveredStatus, UNKNOWN> m_videoSocDelivered;
    Primitive<StreamFlagDeliveredStatus, UNKNOWN> m_videoFadDelivered;
    Primitive<StreamFlagDeliveredStatus, UNKNOWN> m_audioFadDelivered;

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
    ABR_CIRCULAR_BUFFER_ENTRY m_buf;

    /// Used to free the cyclic buffer for DASH video iframe chunks.
    HttpDownloadCallback *m_downloadCallback;

    ///The offset of the chunk within the underlying buffer
    Primitive<unsigned long> m_bufferOffset;

    ///Chunk type.
    Primitive<ChunkType, SEGMENT_VIDEO_START> m_chunkType;

    /// Indicates whether this chunk requires pacing to the client.
    const Primitive<DeliveryStatus, REQUIRES_PACING> m_deliveryStatus;

    /// the observed bitrate of this representation.
    Primitive<BitsPerSecond> m_representationObservedBitrate;

    ///Entry number of this chunk.
    const int m_entryNum;

    ///Duration in ms until the m_entryNum frame
    const DurationMs m_durationUntilFrameMs;

    /// meta info using ABR_STREAM_INFO_FLAGS
    Primitive<unsigned int, ABR_STREAM_INFO_CLEAR_FLAGS> m_streamInfo;


    /// A list of the segments generated from this chunk. Take some care here,
    /// since the segments hold a reference to the chunk also, and the chunk
    /// now holds a list to the segments.  Neither can use weak pointers, since
    /// at some point in their lifecycle they are the only thing referencing
    /// the group collectively.
    porting::shared_ptr<GroupedSegmentListBase> m_segments;

    /// A reference PCR.
    iso13818_1::PCR m_referencePcr;
};

} // namespace abr

#include "ChunkInline.h"

#endif
