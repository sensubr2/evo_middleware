/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef CHUNKSENDINFOHELPER_H
#define CHUNKSENDINFOHELPER_H

#include "Chunk.h"

namespace abr {

    // Helper functions for making ChunkSendInfo chunks to update statistics

    /**
     * @param observedBitrate Transfer rate seen during downloads
     * @returns A chunk that will update ABR_FEEDBACK_DETAIL::_observedBitrate
     */
    porting::shared_ptr<Chunk> makeObservedBitrateUpdateChunk(BitsPerSecond observedBitrate);

    /**
     * @param labelledBitrate Bitrate given in playlist for video stream
     * @returns A chunk that will update ABR_FEEDBACK_DETAIL::_downloadedChunkBitrate
     */
    porting::shared_ptr<Chunk> makeLabelledBitrateUpdateChunk(BitsPerSecond labelledBitrate);

    /**
     * @param segmentSize Size of the last downloaded video chunk
     * @returns A chunk that will update ABR_FEEDBACK_DETAIL::_bufferLevelBytes
     */
    porting::shared_ptr<Chunk> makeSegmentSizeUpdateChunk(size_t segmentSize);

    /**
     * @param totalAcquiredByteSize Total successfully downloaded bytes since last tune/seek
     * @returns A chunk that will update ABR_FEEDBACK_DETAIL::_acquiredByteCount
     */
    porting::shared_ptr<Chunk> makeAcquiredBytesUpdateChunk(size_t totalAcquiredByteSize);

    /**
     * @returns A chunk that will reset ABR_FEEDBACK_DETAIL::_acquiredByteCount to 0
     * This forces a statistics refresh
     */
    porting::shared_ptr<Chunk> makeAcquiredBytesResetChunk();

    /**
     * @param type Type of Active Uri - video audio or subtitles
     * @param manifestUri Playlist uri that is active
     * @param streamId Stream Id for the active playlist
     * @returns A chunk that will update ABR_FEEDBACK_DETAIL::_activePlaylistUriList to include the provided string
     */
    porting::shared_ptr<Chunk> makeActiveUriChunk(ABR_STREAM_TYPE type, const porting::string& manifestUri, porting::uint16_t streamId = 0);

    /**
     * @param privateHeader The private header
     * @param value The value of the header
     * @returns A chunk that will update ABR_FEEDBACK_DETAIL::_activePlaylistUriList to include the provided header and value
     */
    porting::shared_ptr<Chunk> makePrivateHeaderChunk(ABR_STREAM_TYPE type, const porting::string &privateHeader, const porting::string &value);

    /**
     * @param segmentRanges holds segment range [start-end] and validity of the same
     * @param streamCount number of streams[A/V/S]
     * @returns A chunk that will update ABR_FEEDBACK_DETAIL::_startSegmentNoVideo and _endSegmentNoVideo with current
     * segment range available in manifest.
     */
    porting::shared_ptr<Chunk> makeCurrentRangeChunk(ABR_SEGMENT_RANGE *segmentRanges, int streamCount);

    /**
     * @param streamType The type of stream
     * @param elapsedTime Time taken for stream segment download
     * @returns A chunk that will update ABR_FEEDBACK_DETAIL::_downloadElapsedTimeVideo or _downloadElapsedTimeAudio or _downloadElapsedTimeSubtitle
     * time taken in respective stream type segment download.
     */
    porting::shared_ptr<Chunk> makeDownloadElapsedTimePerStreamChunk(ABR_STREAM_TYPE streamType, DurationMs elapsedTime);

    /**
     * @param playlistStats from manifest
     * @returns A chunk that will update ABR_FEEDBACK_DETAIL._playlistStats(ABR_PLAYLIST_STATS)
     */
    porting::shared_ptr<Chunk> makePlaylistStatsChunk(const ABR_PLAYLIST_STATS &playlistStats);
} // namespace abr

#endif // CHUNKSENDINFOHELPER_H
