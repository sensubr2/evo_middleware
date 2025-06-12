/*
 * Copyright (c) 2011: NDS Limited 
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
#ifndef CHUNKSENDINFO_H
#define CHUNKSENDINFO_H

#include "Chunk.h"

namespace abr {

/**
 * A derived Chunk class to pass information to ChunkPreprocessor
 */
class ChunkSendInfo : public Chunk {
public:
    /**
     * Constructor  - calls the Chunk constructor where the chunk has no underlying TS.
     * @param[in] downloadableSegment The corresponding downloadable segment that this chunk references (must not be null)
     * @param[in] chunkType The type of this chunk.
     * @param[in] deliveryStatus The delivery requirements for this chunk.
     * @param[in] deliveryMode The delivery mode ChunkPreprocessor will set to.
     * @param[in] triggerRefreshStreams Flag to trigger a RefreshStreams callback when this chunk is processed.
     */
    ChunkSendInfo(
        porting::shared_ptr<DownloadableSegment> downloadableSegment,
        const ChunkType chunkType,
        const DeliveryStatus deliveryStatus,
        const ChunkDeliveryMode chunkDeliveryMode,
        const bool triggerRefreshStreams);

    /**
     * Access the delivery mode.
     * @return The delivery mode.
     */
    Chunk::ChunkDeliveryMode getChunkDeliveryMode() const;

    /**
     * @returns True if this chunk should trigger a RefreshStreams callback
     */
    bool isRefreshStreamsTrigger() const;

    /**
     * Indicates whether the object specified is simply a chunk to send information.
     * @return true - indicating that this chunk is a sendInfo
     */
    virtual bool isSendInfoType() const;

    /**
     * @brief isSendStats indicated whether this chunk is just a INFO chunk used to
     * notify a publishing stats request
     * @return true indicates that it is sendStats
     */
    virtual bool isSendStatsType() const;

    /**
     * @brief setIsSendStats, set the current value for this chunk
     * @param value
     */
    void setSendStatsType(bool value);

    /**
     * @param bitrate The observed transfer bitrate, @see StreamStatistics::setObservedBitrate()
     * @see makeObservedBitrateUpdateChunk()
     */
    void updateObservedBitrate(BitsPerSecond bitrate);
    /**
     * @returns true if updateObservedBitrate has been called and getObservedBitrate will return valid information
     */
    bool hasObservedBitrate() const;
    BitsPerSecond getObservedBitrate() const;
    
    /**
     * @param bitrate The labelled bitrate for the latest segment, @see StreamStatistics::setLastSegmentBitrate()
     * @see makeLabelledBitrateUpdateChunk()
     */
    void updateLabelledBitrate(BitsPerSecond bitrate);
    /**
     * @returns true if updateLabelledBitrate has been called and getLabelledBitrate will return valid information
     */
    bool hasLabelledBitrate() const;
    BitsPerSecond getLabelledBitrate() const;
    
    /**
     * @param downloadSize The size of the latest segment to be added to the buffer level (in bytes), @see StreamStatistics::adjustBufferLevel()
     * @see makeSegmentSizeUpdateChunk()
     */
    void updateDownloadSize(size_t downloadSize);
    /**
     * @returns true if updateDownloadSize has been called and getDownloadSize will return valid information
     */
    bool hasDownloadSize() const;
    size_t getDownloadSize() const;
    
    /**
     * @param totalAcquiredByteSize The total number of bytes recieved since the last tune, @see StreamStatistics::setAcquiredByteCount()
     * @see makeAcquiredBytesUpdateChunk()
     * @see makeAcquiredBytesResetChunk()
     */
    void updateAcquiredBytes(size_t totalAcquiredByteSize);
    /**
     * @returns true if updateAcquiredBytes has been called and getAcquiredBytes will return valid information
     */
    bool hasAcquiredBytes() const;
    size_t getAcquiredBytes() const;
    
    /**
     * Sets or clears the active uri details in the statistics, @see StreamStatistics::setActiveUri()
     * Use an empty uri to clear the stream details from the statistics object
     * @param type The type of stream
     * @param manifestUri The uri of the subchannel currently in use
     * @param streamId The stream id reported in the refresh subchannels callback
     * @see makeActiveUriChunk()
     */
    void updateActiveUri(ABR_STREAM_TYPE type, const porting::string& manifestUri, porting::uint16_t streamId = 0);
    /**
     * @returns true if updateActiveUri has been called and getActiveUriStreamId, getActiveUri and getActiveUriStreamType will return valid information
     */
    bool hasActiveUri() const;
    porting::uint16_t getActiveUriStreamId() const;
    const porting::string& getActiveUri() const;
    ABR_STREAM_TYPE getActiveUriStreamType() const;

    /**
     * Sets or clears the private header details in the statistics
     * Use an empty string to clear the stream details from the statistics object
     * @param type The type of stream
     * @param privateHeader The private header
     * @param value The value of the private header
     * @see makePrivateHeaderChunk()
     */
    void updatePrivateHeader(ABR_STREAM_TYPE type, const porting::string& privateHeader, const porting::string& value);

    /**
     * @returns true if updatePrivateHeader has been called and getPrivateHeader, getHeaderValue and getActiveUriStreamType will return valid information
     */
    bool hasPrivateHeader() const;

    /**
     * Get the private header
     * @return the private header
     */
    const porting::string& getPrivateHeader() const;

    /**
     * Get the header value
     * @return the header value
     */
    const porting::string& getHeaderValue() const;

    /**
    * @returns true if updateCurrentSegmentRange() has been called and getCurrentSegmentRange() will return valid information
    */
    bool hasCurrentSegmentRange(ABR_STREAM_TYPE streamType) const;

    /*
    * Set current segment range per
    * @param *segmentRanges holds segment range [start-end] and validity of the same
    * @param streamCount number of streams[A/V/S]
    */
    void updateCurrentSegmentRange(ABR_SEGMENT_RANGE *segmentRanges, int streamCount);

    /*
    * getCurrentSegmentRange
    * @returns ABR_SEGMENT_RANGE for stream type [Audio/video/subtitle]
    */
    const ABR_SEGMENT_RANGE* getCurrentSegmentRange() const;

    /*
    * @param streamType stream type of requested stream
    * @returns true if updateDownloadElapsedTimePerStream() has been called and getDownloadElapsedTimePerStream() will return valid information
    */
    bool hasDownloadElapsedTimePerStream(ABR_STREAM_TYPE streamType) const;

    /*
    * Set download time taken for stream segment
    * @param streamType The type of stream
    * @param elapsedTime Time taken in download
    */
    void updateDownloadElapsedTimePerStream(ABR_STREAM_TYPE streamType, DurationMs elapsedTime);

    /*
    * getDownloadElapsedTimePerStream
    * @param streamType The type of requested stream
    * @returns time taken in segment download for stream type [Audio/video/subtitle]
    */
    DurationMs getDownloadElapsedTimePerStream(ABR_STREAM_TYPE streamType) const ;

    /*
    * updatePlaylistStats
    * @param playlistStats Attributes from downloaded playlist file
    */
    void updatePlaylistStats(const ABR_PLAYLIST_STATS &playlistStats);

    /*
    * @returns true if updatePlaylistStats() has been called
    */
    bool hasPlaylistStats() const;

    /*
    * @returns ABR_PLAYLIST_STATS values for HLS or DASH protocol
    */
    const ABR_PLAYLIST_STATS getPlaylistStats() const;
private:

    /// The delivery mode.
    ChunkDeliveryMode m_chunkDeliveryMode;

    /// Flag for RefreshStreams callback
    bool m_triggerRefreshStreams;

    /// flag that indicates whether it is a sendStats chunk, by default false.
    Primitive<bool, false> m_isSendStatsType;
    
    Primitive<bool, false> m_hasObservedBitrate;
    BitsPerSecond m_observedBitrate;

    Primitive<bool, false> m_hasLabelledBitrate;
    BitsPerSecond m_labelledBitrate;

    Primitive<bool, false> m_hasDownloadSize;
    size_t m_downloadSize;

    Primitive<bool, false> m_hasAcquiredByteSize;
    size_t m_acquiredByteSize;
    
    Primitive<bool, false> m_hasActiveUri;
    porting::uint16_t m_activeUriStreamId;
    porting::string m_activeUri;
    ABR_STREAM_TYPE m_activeUriType;
    Primitive<bool, false> m_hasPrivateHeader;
    porting::string m_privateHeader;
    porting::string m_headerValue;

    ABR_SEGMENT_RANGE m_segmentRanges[ABR_STREAM_TYPE_MAX];

    bool m_hasStreamElapsedTime[ABR_STREAM_TYPE_MAX];
    DurationMs m_downloadElapsedTime[ABR_STREAM_TYPE_MAX];

    Primitive<bool, false> m_hasPlaylistStatsChunk;
    ABR_PLAYLIST_STATS m_playlistStats;
};

}   // namespace abr

#endif
