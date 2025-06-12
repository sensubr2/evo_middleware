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
#ifndef ASSETTIMELINERESOLVER_H
#define ASSETTIMELINERESOLVER_H

#include "AssetDetail.h"
#include "AssetTimeline.h"

namespace legacy_abr {

class DeliveryMode;

namespace detail {

struct BasePosition;

}

/**
 * Represents a timeline of an asset and allows conversion between a segments 
 * media sequence number and timeline offsets.
 */
class AssetTimelineResolver : public AssetDetail, protected AssetTimeline {
    friend class AssetTimelineResolverTest;
    // this friendship is to allow access by the M3u8FileParserTest Unit test
    friend DurationMs getLivePointGuardsHelper(AssetTimelineResolver *asset_ptr);
protected:
    /**
     * Construct an asset timeline resolver instance which manages position 
     * resolution via a timeline.
     * @param subchanCollection The set of subchannels available in the asset.
     * @param enableVirtualLivePoint A flag configure virtual live point.
     * @param livePointGuardMs The live point guard to apply in milliseconds.
     * @param assetType The type of the asset associated with the timeline.
     * @param deliveryMode The delivery mode manager for this session.
     * @param segmentTargetDurationMs The target duration of a segment in milliseconds.
     */
    AssetTimelineResolver(
        const porting::vector<DEPRECATED_ABR_SUBCHANNEL_DETAIL>& subchanCollection,
        const bool enableVirtualLivePoint,
        const DurationMs livePointGuardMs,
        const DEPRECATED_ABR_ASSET_TYPE assetType,
        DeliveryMode &deliveryMode,
        const DurationMs segmentTargetDurationMs);

    /**
     * Return the length of the asset in milliseconds.
     * For live, returns the estimated duration of the chunks on the server that will be
     * used to populate the buffer.
     * @return The asset duration in milliseconds, or the buffer duration for live.
     */
    virtual DurationMs getAssetDurationMs() const;

    /**
     * Returns an accurate duration for a specific segment, or 0 if one can not be attained.
     * @param mediaSequenceNo The Id of the segment, whos duration you require.
     * @return The duration of the segment specified in milliseconds, or 0;
     */
    virtual DurationMs getAccurateSegmentDurationMs(const MediaSequenceType mediaSequenceNo) const;

    /**
     * Resolve the seek position and response details for the given seek mode.
     * @param seekRequest The seek request and current seek details.
     * @return The resolved seek position details.
     */
    virtual SeekResponse getSeekPosition(const SeekRequest &seekRequest) const;

    /**
     * Return the current playback position relative to the given seek mode.
     * @param positionResolutionData The position mode and position data to return the current position relative to.
     * @return The current position relative to the position mode.
     */
    virtual int getCurrentPosition(const PositionResolutionData &positionResolutionData) const;

    /**
     * @see {AssetDetail::getAssetType}.
     */
    virtual DEPRECATED_ABR_ASSET_TYPE getAssetType() const;

    /**
     * @see {AssetDetail::getReferencePoint}.
     */
    virtual AssetTimeline::TimelineReferencePoint getReferencePoint() const;

    /**
     * @see {AssetDetail::restoreReferencePoint}.
     */
    virtual void restoreReferencePoint(const AssetTimeline::TimelineReferencePoint &referencePoint);

    /**
     * @see {AssetDetail::getNonTransientData}.
     */
    virtual void getNonTransientData(NonTransientData &nonTransientData) const;

    /**
     * @see {AssetDetail::restoreNonTransientData}.
     */
    virtual void restoreNonTransientData(const NonTransientData &nonTransientData);

    /**
     * @brief utcToTimeLine convert an Utc time into a relative time line position associated.
     * @param instant UTC time to be converted
     * @return  the associated timeLine position with this UTC time
     */
    AssetTimeline::TimelinePositionMs utcToTimeLine(const UtcTimeInstant& instant) const;

    /**
     * @brief timeLineToUtc convert an relative time line position to the UTC time associated
     * @param instant time line posotion to be converted
     * @return the associated UTC time wiht this time Line position
     */
    UtcTimeInstant timeLineToUtc(const AssetTimeline::TimelinePositionMs& instant) const;

private:
    friend struct SeekPositionVisitor;
    struct BasePosition{
        Primitive<TimelinePositionMs,0> m_timelinePositionMs;
        Primitive<bool, false> m_isVirtualLivePoint;
    };

    /**
     * Return the fixed timeline position associated with a position request.
     * @param positionResolutionData The position request.
     * @return The timeline position the position request refers to.
     */
    BasePosition getBasePosition(const PositionResolutionData &positionResolutionData) const;

    /**
     * Inserts the configured guard period for the live point if the asset is a live asset.
     * @param timelineEndPoint The end point of the timeline.
     * @return The end point of the timeline with the guard applied.
     */
    TimelinePositionMs insertLivePointGuard(const TimelinePositionMs &timelineEndPoint) const;

    /**
     * Returns the configured live point guard in milliseconds, applying a default if unconfigured.
     * @return The live point guard to use for live assets.
     */
    DurationMs getLivePointGuardMs() const;

    /// Stores the configured live point guard.
    const DurationMs m_livePointGuardMs;
    /// The type of this asset.
    const DEPRECATED_ABR_ASSET_TYPE m_assetType;
    /// A reference to the session delivery mode.
    DeliveryMode &m_deliveryMode;
};

} // namespace legacy_abr

#endif // #ifdef ASSETTIMELINE
