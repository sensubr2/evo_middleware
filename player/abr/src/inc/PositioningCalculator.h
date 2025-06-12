/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef POSITIONINGCALCULATOR_H
#define POSITIONINGCALCULATOR_H

#include "AbrCommon.h"
#include "Primitive.h"
#include "SeekPosition.h"
#include "UtcTimeBounds.h"
#include "Protocol.h"

namespace abr {
    /**
     * helper class for converting seek and current position requests into the correct mode
     * VOD-only for now?
     */
    class PositioningCalculator
    {
        // Requested seek position
        SeekPosition m_targetSeekPosition;

        // True if m_targetSeekPosition is set
        Primitive<bool, false> m_hasTargetSeekPosition;

        // Position from playlist start when we performed seek
        Primitive<DurationMs> m_positionFromPlaylistStartAtSeek;

        // Target seek position from playlist start
        Primitive<DurationMs> m_targetSeekPositionFromPlaylistStart;

        // True if m_targetSeekPositionFromPlaylistStart is set
        Primitive<bool, false> m_hasTargetSeekPositionFromPlaylistStart;

        // True if the target originates from an absolute time seek request
        Primitive<bool, false> m_TargetSeekOriginatedFromUTC;

        // The position we attained in the last seek
        Primitive<DurationMs> m_attainedSeekPosition;

        // True if m_attainedSeekPosition is set
        Primitive<bool, false> m_hasAttainedSeekPosition;

        // The position from playlist start that we attained in the last seek
        Primitive<DurationMs, -1> m_attainedSeekPositionFromPlaylistStart;

        // Seek clipping attained in the last seek
        Primitive<ABR_SEEK_BOUNDARY_CLIPPING, ABR_SEEK_NOT_CLIPPED> m_attainedSeekClipping;

        // Total playlist duration
        Primitive<DurationMs> m_totalDuration;

        // True if either setTotalDuration() or setReviewDuration() has been called.
        // m_totalDuration, m_endPoint, m_playlistStart and m_fixedLength will be set as a result.
        Primitive<bool, false> m_durationSet;

        // Playlist duration minus last chunk duration.
        // This is the last position you can successfully seek to for VOD, seeks beyond this are clipped so they always include one segment.
        Primitive<DurationMs> m_endPoint;

        // Virtual Live Point (3 segments behind live)
        Primitive<DurationMs, 0> m_VLP;

        // True for VOD
        Primitive<bool, true> m_fixedLength;

        // Live point to start from
        Primitive<DurationMs> m_liveStartPoint;

        // True if m_configuredStartOffset is set
        Primitive<bool, false> m_hasConfiguredStartOffset;

        // Start offset. This is set from the playlist.
        Primitive<DurationMs> m_configuredStartOffset;

        // True if m_startOffset is set
        Primitive<bool, false> m_hasActiveStartOffset;

        // Start offset. Calculated using playlist value, if it is used. Otherwise 0 for fixed length asset or m_liveStartPoint for non-fixed.
        Primitive<DurationMs> m_startOffset;

        // Playlist start in UTC. Invalid if not set.
        UtcTimeInstant m_playlistStart;

        // Seek bounds in UTC. Invalid if not set.
        UtcTimeBounds m_seekBounds;

        // Protocol
        Protocol& m_protocol;

        void calculateRequestedSeekPositionFromPlaylistStart();
        void applyBounds(DurationMs& seekFromPlaylistStart);
        void checkBoundsClipping(const DurationMs seekFromPlaylistStart, ABR_SEEK_BOUNDARY_CLIPPING& clip);
        DurationMs boundedDifferenceMs(const UtcTimeInstant& a, const UtcTimeInstant& b);

    public:
        PositioningCalculator(Protocol& protocol);

        bool hasTargetPositionFromPlaylistStart() const;
        bool hasTargetPositionFromAbsoluteSeek() const;
        bool hasAttainedPosition() const;

        /**
         * Position to seek to
         * @param seekPosition Seek position and mode
         * @returns target seek position from playlist start
         */
        DurationMs requestSeek(SeekPosition seekPosition, DurationMs currentPositionFromPlaylistStart, const UtcTimeBounds& bounds);

        void setNewPositionFromPlaylistStart(DurationMs currentPositionFromPlaylistStart);

        /**
         * Overrides the default start offset with information from the playlist
         * @param offset Start offset from playlist
         */
        void setStartOffset(DurationMs offset);

        /**
         * Restores default start offset logic
         */
        void resetStartOffset();

        /**
         * Position that seek completed at
         * @param positionFromPlaylistStart Seek position from start of asset
         * @param seekToDate This seek is requested to an absolute time
         */
        void attainedSeek(DurationMs positionFromPlaylistStart, bool seekToDate = false);

        /**
         * Set total duration for fixed length VOD asset
         * @param totalAssetDuration Total duration of VOD asset.
         * @param lastChunkDuration Duration of the last chunk in the VOD asset
         * @param playlistStart UTC time of playlist start
         */
        void setTotalDuration(DurationMs totalAssetDuration, DurationMs lastChunkDuration, const UtcTimeInstant& playlistStart);

        /**
         * Set total duration for dynamically updating playlist
         * @param totalAssetDuration Total duration of the current playlist of LIVE asset.
         * @param gapFromLiveMs Duration of the third chunk from end in the LIVE asset
         * @param lastChunkDuration Duration of the last chunk in the LIVE asset
         * @param livePosition  position of live point in the playlist
         * @param playlistStart UTC time of playlist start
         */
        void setReviewDuration(DurationMs totalAssetDuration, DurationMs gapFromLiveMs, DurationMs lastChunkDuration, DurationMs livePosition, const UtcTimeInstant& playlistStart);

        /**
         * @returns Total duration of VOD asset or total duration of the current playlist of LIVE asset, 
         *          as set by setTotalDuration
         */
        DurationMs getTotalDuration() const;

        /**
         * requestSeek and setTotalVodDuration must be called before this
         * @returns requested seek position converted from original mode to ABR_POSITION_START_POINT mode
         */
        DurationMs getRequestedSeekFromPlaylistStart() const;
            
        /**
         * @param playbackTime Current playback position
         * @param mode Positioning mode
         * @returns playbackTime in requested mode (i.e. reset on seek).
         */
        DurationMs calculateCurrentPosition(DurationMs playbackTime, DurationMs timeFromPlaylistStart, ABR_POSITION_TYPE mode = ABR_POSITION_START_POINT);

        /**
         * attainedSeek must be called before this
         * @param mode Original mode for seek request
         * @param clipping Any clipping that occurred during seek
         * @returns position that seek completed in original mode
         */
        DurationMs getAttainedSeekPosition(ABR_POSITION_TYPE& mode, ABR_SEEK_BOUNDARY_CLIPPING& clipping);

        /**
         * @returns virtual live point
         */
        DurationMs getVLP();
    };

} // namespace abr

#endif // POSITIONINGCALCULATOR_H
