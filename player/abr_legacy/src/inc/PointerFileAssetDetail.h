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
#ifndef POINTERFILEASSETDETAIL_H
#define POINTERFILEASSETDETAIL_H

#include "AssetDetail.h"
#include "AbrCommon.h"
#include "SegmentIdAndOffsetMs.h"
#include "DeliveryModeChangeListener.h"
#include "PCR.h"
#include "SeekResponse.h"

namespace legacy_abr {

class SegmentRange;
class DeliveryMode;
class PositionResolutionData;
class SeekRequest;

namespace detail {

/**
 * A structure to represent the an absolute position in the stream based on 
 * chunk number and pcr offset.
 */
struct BasePosition : private NotAllocatable {
    /// The segment id of the base position.
    Primitive<unsigned long> m_segmentId;
    /// The offset in milliseconds from the base position segment, if known.
    legacy_iso13818_1::PCR m_segmentOffsetPcr;
    /// The PCR of the base position, if we have enough data to calculate it.
    legacy_iso13818_1::PCR m_targetPcr;
    /// A flag to indicate if the base position was resolved to the virtual live point.
    Primitive<bool> m_isVirtualLivePoint;
    /**
     * Provide conversion to SegmentIdAndOffsetMs class.
     * We can't use a conversion operator, since the segment duration must also
     * be provided.
     * @param segmentDurationMs The duration of the segment in milliseconds.
     * @return This base position represented as a SegmentIdAndOffsetMs instance.
     */
    SegmentIdAndOffsetMs toSegmentIdAndOffsetMs(const unsigned long segmentDurationMs) const;

    /**
     * Populate the segment id and segment offset pcr from the given segmentIdAndOffsetMs
     * instance.  Target PCR remains unchanged (since we have no PCR reference).
     * @param segmentIdAndOffsetMs The segment id and segment pcr offset to set.
     * @return Reference to self.
     */
    BasePosition &operator=(const SegmentIdAndOffsetMs &segmentIdAndOffsetMs);
};

} // namespace detail

/**
 * Asset details derived from a NDS proprietary pointer file.
 */
class PointerFileAssetDetail : public AssetDetail {
    friend class PointerFileAssetDetailTest;
public:
    /**
     * Construct a new asset detail based solely on text pointer file contents.
     * Registers a listener with the delivery mode if virtual live point is enabled.
     * @param isLive If this asset is live.
     * @param startSegment The segment representing the start of the review buffer or asset.
     * @param endSegment The segment representing the live point or end of the asset.
     * @param enableVirtualLivePoint Indicates if the asset detail should enforce a virtual live point.
     * @param livePointGuardMs The live point guard to enforce during tune to live in milliseconds.
     * @param segmentDurationMs The approximate segment duration in milliseconds.
     * @param subChanCollection The collection of subchannels published in the pointer file.
     */
    PointerFileAssetDetail(
        const bool isLive,
        const unsigned long startSegment,
        const unsigned long endSegment,
        const int segmentDurationMs,
        const bool enableVirtualLivePoint,
        const unsigned long livePointGuardMs,
        const short ptsBurstAdaptationMs,
        DeliveryMode &deliveryMode,
        porting::vector<DEPRECATED_ABR_SUBCHANNEL_DETAIL> subChanCollection);

    /**
     * Destructor.
     */
    ~PointerFileAssetDetail();

    /**
     * @see {AssetDetail::getSeekPosition}.
     */
    virtual SeekResponse getSeekPosition(const SeekRequest &seekRequest) const;

    /**
     * @see {AssetDetail::getCurrentPosition}.
     */
    virtual int getCurrentPosition(const PositionResolutionData &positionResolutionData) const;

    /**
     * @see {AssetDetail::getAssetDurationMs}.
     */
    virtual DurationMs getAssetDurationMs() const;

    /**
     * @see {AssetDetail::getAccurateSegmentDurationMs}.
     */
    virtual DurationMs getAccurateSegmentDurationMs(const MediaSequenceType mediaSequenceNo) const;

    /**
     * @see {AssetDetail::getAssetType}.
     */
    virtual DEPRECATED_ABR_ASSET_TYPE getAssetType() const;

    /**
     * @see {DeliveryModeChangedListener::handleDeliveryModeChanged}.
     */
    virtual bool handleDeliveryModeChanged(const DEPRECATED_ABR_DELIVERY_MODE oldDeliveryMode, const DEPRECATED_ABR_DELIVERY_MODE newDeliveryMode);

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

    

protected:
    /**
     * Access to m_livePointGuard for derived classes
     * @return the value of m_livePointGuard
     */
    DurationMs getLivePointGuardMs() const;

private:
    /**
     * Get the base position to provide seek and current position offsets from.
     * @param positionResolutionData The data required to determine the base position.
     * @return The resolved base position.
     */
    detail::BasePosition getBasePosition(const PositionResolutionData &positionResolutionData) const;

    /**
     * Calculate a seek position relative to a given segment ID.
     * @param seekRequest The seek request being resolved.
     * @param offsetFromSegmentNumber The segment number to offset from.
     * @return The response details for the seek.
     */
    virtual SeekResponse resolveRelativeTo(const SeekRequest &seekRequest, const int &position, const detail::BasePosition &offsetFrom) const;

    /**
     * Return the segment number with a buffer for live point and any required guard.
     * @param segmentRange The current segment range on the server.
     * @param publishedEndPoint The published segment and offset to adjust for live point buffer and guard.
     * @return The adjusted segment number.
     */
    detail::BasePosition insertLivePointGuard(const SegmentRange &segmentRange, const SegmentIdAndOffsetMs &publishedEndPoint) const;

    /** A flag to indicate if this asset is live. */
    const bool m_isLive;

    /** The first segment number in the pointer file. */
    const unsigned long m_startSegment;

    /** The last segment number in the pointer file. */
    const unsigned long m_endSegment;

    /** The approximate duration of the segments in milliseconds. */
    const DurationMs m_segmentDurationMs;

    /** The delivery mode instance for retrieving current delivery mode. */
    DeliveryMode &m_deliveryMode;

    /** The guard to require between the live point and the tune point in milliseconds. */
    const DurationMs m_livePointGuardMs;

    /** The configured burst adaptation in milliseconds. */
    const short m_ptsBurstAdaptationMs;
};

} // namespace abr

#endif
