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
#ifndef M3U8FILEASSETDETAIL_H
#define M3U8FILEASSETDETAIL_H

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "AssetDetail.h"
#include "AssetTimelineResolver.h"
#include "M3u8RepresentationSet.h"
#include "PortableObjects.h"

namespace legacy_abr {

namespace m3u8 {

/**
 * Interface for querying the detail of the chunks of the current asset.
 */
class M3u8FileAssetDetail : public AssetTimelineResolver {
public:
    /**
     * Constructor.
     * @param subchanCollection The sub channels declared in the M3U8 playlist.
     * @param enableVirtualLivePoint Indicates if we should provide a virtual live point.
     * @param livePointGuardMs The configured live point guard in milliseconds.
     * @param assetType The type of this asset.
     * @param deliveryMode The current delivery mode.
     * @param lastBitrate The last bitrate used.
     */
    explicit M3u8FileAssetDetail(
        const M3u8RepresentationSet &subchanCollection,
        const bool enableVirtualLivePoint,
        const DurationMs livePointGuardMs,
        const DEPRECATED_ABR_ASSET_TYPE assetType,
        DeliveryMode &deliveryMode,
        const porting::string &lastBitrate,
        const bool trickSpeedEnabled);

    /**
     * Destructor.
     */
    ~M3u8FileAssetDetail();

    /**
     * @see {DeliveryModeChangedListener::handleDeliveryModeChanged}.
     */
    virtual bool handleDeliveryModeChanged(const DEPRECATED_ABR_DELIVERY_MODE oldDeliveryMode, const DEPRECATED_ABR_DELIVERY_MODE newDeliveryMode);

private:
    /**
     * Returns the published segment duration from a single representation.
     * If the representation cannot be loaded or is null, returns a duration of 0.
     * @param mediaSources The given media sources
     * @return The target segment duration in milliseconds.
     */
    static DurationMs getTargetSegmentDurationMs(const porting::shared_ptr<M3u8MediaSourceSet>& mediaSources);

    /// The representations found in the m3u8 file.
    M3u8RepresentationSet m_representations;

    /** The delivery mode instance for retrieving current delivery mode. */
    DeliveryMode &m_deliveryMode;

};

} // namespace m3u8

} // namespace abr

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT

#endif
