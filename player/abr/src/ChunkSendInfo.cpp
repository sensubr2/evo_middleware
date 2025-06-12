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

#include "ChunkSendInfo.h"
#include "DownloadableSegment.h"
#include "ChunkSendInfoHelper.h"

namespace abr {
    /**
     * helper function for making ChunkSendInfo chunks
     * @param deliveryMode Use Chunk::DELIVER to also trigger an exposeStats call, Chunk::NOT_DELIVER for internal updates
     * @returns a Stats update ChunkSendInfo 
     */
    porting::shared_ptr<ChunkSendInfo> makeSendInfoChunk(Chunk::ChunkDeliveryMode deliveryMode = Chunk::NOT_DELIVER);

    ChunkSendInfo::ChunkSendInfo(
        porting::shared_ptr<DownloadableSegment> downloadableSegment,
        const ChunkType chunkType,
        const DeliveryStatus deliveryStatus,
        const ChunkDeliveryMode chunkDeliveryMode,
        const bool triggerRefreshStreams) :
        Chunk(downloadableSegment, chunkType, deliveryStatus),
        m_chunkDeliveryMode(chunkDeliveryMode),
        m_triggerRefreshStreams(triggerRefreshStreams) {
        memset(m_segmentRanges, 0, ABR_STREAM_TYPE_MAX * sizeof(ABR_SEGMENT_RANGE));
        memset(m_downloadElapsedTime, 0, ABR_STREAM_TYPE_MAX * sizeof(DurationMs));
        memset(m_hasStreamElapsedTime,false,ABR_STREAM_TYPE_MAX * sizeof(bool));
        memset(&m_playlistStats,0,sizeof(ABR_PLAYLIST_STATS));
    }

    Chunk::ChunkDeliveryMode ChunkSendInfo::getChunkDeliveryMode() const {
        return m_chunkDeliveryMode;
    }

    bool ChunkSendInfo::isRefreshStreamsTrigger() const {
        return m_triggerRefreshStreams;
    }

    bool ChunkSendInfo::isSendInfoType() const {
        return true;
    }

    bool ChunkSendInfo::isSendStatsType() const {
        return m_isSendStatsType;
    }

    void ChunkSendInfo::setSendStatsType(bool value) {
        m_isSendStatsType = value;
    }

    void ChunkSendInfo::updateObservedBitrate(BitsPerSecond bitrate) {
        m_hasObservedBitrate = true;
        m_observedBitrate = bitrate;
    }

    bool ChunkSendInfo::hasObservedBitrate() const { return m_hasObservedBitrate; }

    BitsPerSecond ChunkSendInfo::getObservedBitrate() const { return m_observedBitrate; }
    
    void ChunkSendInfo::updateLabelledBitrate(BitsPerSecond bitrate) {
        m_hasLabelledBitrate = true;
        m_labelledBitrate = bitrate;
    }
    bool ChunkSendInfo::hasLabelledBitrate() const { return m_hasLabelledBitrate; }

    BitsPerSecond ChunkSendInfo::getLabelledBitrate() const { return m_labelledBitrate; }

    void ChunkSendInfo::updateDownloadSize(size_t downloadSize) {
        m_hasDownloadSize = true;
        m_downloadSize = downloadSize;
    }

    bool ChunkSendInfo::hasDownloadSize() const { return m_hasDownloadSize; }

    size_t ChunkSendInfo::getDownloadSize() const { return m_downloadSize; }

    void ChunkSendInfo::updateAcquiredBytes(size_t totalAcquiredByteSize) {
        m_hasAcquiredByteSize = true;
        m_acquiredByteSize = totalAcquiredByteSize;
    }
    bool ChunkSendInfo::hasAcquiredBytes() const { return m_hasAcquiredByteSize; }
    size_t ChunkSendInfo::getAcquiredBytes() const { return m_acquiredByteSize; }
    
    void ChunkSendInfo::updateActiveUri(ABR_STREAM_TYPE type, const porting::string& manifestUri, porting::uint16_t streamId) {
        m_hasActiveUri = true;
        m_activeUriType = type;
        m_activeUri = manifestUri;
        m_activeUriStreamId = streamId;
    }

    void ChunkSendInfo::updatePrivateHeader(ABR_STREAM_TYPE type, const porting::string& privateHeader, const porting::string& value) {
        m_hasPrivateHeader = true;
        m_activeUriType = type;
        m_privateHeader = privateHeader;
        m_headerValue = value;
    }

    void ChunkSendInfo::updateCurrentSegmentRange(ABR_SEGMENT_RANGE *segmentRanges, int streamCount){
        for (int streamType = 0 ; streamType < streamCount ; streamType++) {
            if (segmentRanges[streamType]._valid) {
                m_segmentRanges[streamType]._valid  = segmentRanges[streamType]._valid;
                m_segmentRanges[streamType]._start  = segmentRanges[streamType]._start;
                m_segmentRanges[streamType]._end  = segmentRanges[streamType]._end;
            }
        }
    }

    const ABR_SEGMENT_RANGE* ChunkSendInfo::getCurrentSegmentRange() const{
        return m_segmentRanges;
    }

    void ChunkSendInfo::updateDownloadElapsedTimePerStream(ABR_STREAM_TYPE streamType, DurationMs elapsedTime){
        m_hasStreamElapsedTime[streamType] = true;
        m_downloadElapsedTime[streamType] = elapsedTime;
    }

    DurationMs ChunkSendInfo::getDownloadElapsedTimePerStream(ABR_STREAM_TYPE streamType) const {
        return m_downloadElapsedTime[streamType];
    }

    void ChunkSendInfo::updatePlaylistStats(const ABR_PLAYLIST_STATS &playlistStats ) {
        m_hasPlaylistStatsChunk = true;
        m_playlistStats = playlistStats;
    }

    const ABR_PLAYLIST_STATS ChunkSendInfo::getPlaylistStats() const{
        return m_playlistStats;
    }

    bool ChunkSendInfo::hasActiveUri() const { return m_hasActiveUri; }

    bool ChunkSendInfo::hasPrivateHeader() const {return m_hasPrivateHeader; }

    porting::uint16_t ChunkSendInfo::getActiveUriStreamId() const { return m_activeUriStreamId; }

    const porting::string& ChunkSendInfo::getActiveUri() const { return m_activeUri; }

    ABR_STREAM_TYPE ChunkSendInfo::getActiveUriStreamType() const { return m_activeUriType; }

    const porting::string& ChunkSendInfo::getPrivateHeader() const { return m_privateHeader; }

    const porting::string& ChunkSendInfo::getHeaderValue() const { return m_headerValue; }

    bool ChunkSendInfo::hasCurrentSegmentRange(ABR_STREAM_TYPE streamType) const{
        return m_segmentRanges[streamType]._valid;
    }

    bool ChunkSendInfo::hasDownloadElapsedTimePerStream(ABR_STREAM_TYPE streamType) const {
        return m_hasStreamElapsedTime[streamType];
    }

    bool ChunkSendInfo::hasPlaylistStats() const{
        return m_hasPlaylistStatsChunk;
    }

    porting::shared_ptr<ChunkSendInfo> makeSendInfoChunk(Chunk::ChunkDeliveryMode deliveryMode) {
        porting::shared_ptr<SegmentCount> segCount(new SegmentCount(0,0,0));
        porting::shared_ptr<DownloadableSegment> segment(new DownloadableSegment(segCount));
        porting::shared_ptr<ChunkSendInfo> chunkInfo(new ChunkSendInfo(segment,
            Chunk::SEND_INFO,
            Chunk::NOTIFICATION_ONLY,
            deliveryMode,
            false));
        chunkInfo->setSendStatsType(true);
        return chunkInfo;
    }

    porting::shared_ptr<Chunk> makeObservedBitrateUpdateChunk(BitsPerSecond observedBitrate) {
        porting::shared_ptr<ChunkSendInfo> chunkInfo = makeSendInfoChunk();

        chunkInfo->updateObservedBitrate(observedBitrate);

        return chunkInfo;
    }

    porting::shared_ptr<Chunk> makeLabelledBitrateUpdateChunk(BitsPerSecond labelledBitrate) {
        porting::shared_ptr<ChunkSendInfo> chunkInfo = makeSendInfoChunk();

        chunkInfo->updateLabelledBitrate(labelledBitrate);

        return chunkInfo;
    }

    porting::shared_ptr<Chunk> makeSegmentSizeUpdateChunk(size_t segmentSize) {
        porting::shared_ptr<ChunkSendInfo> chunkInfo = makeSendInfoChunk();

        chunkInfo->updateDownloadSize(segmentSize);

        return chunkInfo;
    }

    porting::shared_ptr<Chunk> makeAcquiredBytesUpdateChunk(size_t totalAcquiredByteSize) {
        porting::shared_ptr<ChunkSendInfo> chunkInfo = makeSendInfoChunk();

        chunkInfo->updateAcquiredBytes(totalAcquiredByteSize);

        return chunkInfo;
    }

    porting::shared_ptr<Chunk> makeAcquiredBytesResetChunk() {
        porting::shared_ptr<ChunkSendInfo> chunkInfo = makeSendInfoChunk(Chunk::DELIVER); // force an external exposeStats call

        chunkInfo->updateAcquiredBytes(0);

        return chunkInfo;
    }

    porting::shared_ptr<Chunk> makeActiveUriChunk(ABR_STREAM_TYPE type, const porting::string& manifestUri, porting::uint16_t streamId) {
        porting::shared_ptr<ChunkSendInfo> chunkInfo = makeSendInfoChunk();

        chunkInfo->updateActiveUri(type, manifestUri, streamId);

        return chunkInfo;
    }

    porting::shared_ptr<Chunk> makePrivateHeaderChunk(ABR_STREAM_TYPE type, const porting::string& privateHeader, const porting::string& value) {
        porting::shared_ptr<ChunkSendInfo> chunkInfo = makeSendInfoChunk();

        chunkInfo->updatePrivateHeader(type, privateHeader, value);

        return chunkInfo;
    }

    porting::shared_ptr<Chunk> makeCurrentRangeChunk(ABR_SEGMENT_RANGE *segmentRanges, int streamCount ) {
        porting::shared_ptr<ChunkSendInfo> chunkInfo = makeSendInfoChunk(Chunk::DELIVER);

        chunkInfo->updateCurrentSegmentRange(segmentRanges, streamCount);

        return chunkInfo;
    }

    porting::shared_ptr<Chunk> makeDownloadElapsedTimePerStreamChunk(ABR_STREAM_TYPE streamType, DurationMs elapsedTime) {
        porting::shared_ptr<ChunkSendInfo> chunkInfo = makeSendInfoChunk(Chunk::DELIVER);

        chunkInfo->updateDownloadElapsedTimePerStream(streamType, elapsedTime);

        return chunkInfo;
    }

    porting::shared_ptr<Chunk> makePlaylistStatsChunk(const ABR_PLAYLIST_STATS &playlistStats) {
        porting::shared_ptr<ChunkSendInfo> chunkInfo = makeSendInfoChunk(Chunk::DELIVER);

        chunkInfo->updatePlaylistStats(playlistStats);

        return chunkInfo;
    }
} // namespace abr // LCOV_EXCL_LINE

