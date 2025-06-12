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
#ifndef ASSETDETAIL_H
#define ASSETDETAIL_H

#include "ABR_legacy.h"
#include "AbrCommon.h"
#include "AssetDetailTypes.h"
#include "AssetTimeline.h"
#include "SeekResponse.h"
#include "DeliveryModeChangeListener.h"
#include "ExtMediaStreamData.h"

namespace legacy_abr {

class SegmentCount;
class PositionResolutionData;
class SeekRequest;

/**
 * Interface for querying the detail of the chunks of the current asset.
 */
class AssetDetail : public Allocatable, public DeliveryModeChangeListener {
public:
    /**
     * constructor
     * @param enableVirtualLivePoint A flag indicating if virtually live
     */
    explicit AssetDetail(const bool enableVirtualLivePoint);

    /**
     * constructor
     * @param subchanCollection The set of subchannels available in the asset
     */
    AssetDetail(const porting::vector<DEPRECATED_ABR_SUBCHANNEL_DETAIL>& subchanCollection, const bool enableVirtualLivePoint);

    /**
     * Virtual destructor.
     */
    virtual ~AssetDetail(){}


    /**
     * Return the length of the asset in milliseconds.
     * For live, returns the estimated duration of the chunks on the server that will be
     * used to populate the buffer.
     * @return The asset duration in milliseconds, or the buffer duration for live.
     */
    virtual DurationMs getAssetDurationMs() const = 0;

    /**
     * Returns an accurate duration for a specific segment, or 0 if one can not be attained.
     * @param mediaSequenceNo The Id of the segment, whos duration you require.
     * @return The duration of the segment specified in milliseconds, or 0;
     */
    virtual DurationMs getAccurateSegmentDurationMs(const MediaSequenceType mediaSequenceNo) const = 0;

    /**
     * Getter for the subchannel details structure.
     * @return The subchannel details.
     */
    porting::vector<DEPRECATED_ABR_SUBCHANNEL_DETAIL>& getSubchannelDetails();

    /**
     * Setter for the subchannel details structure.
     * @param subchans The new subchannel details.
     */
    void setSubchannelDetails(porting::vector<DEPRECATED_ABR_SUBCHANNEL_DETAIL> &subchans);
  
    /**
     * Resolve the seek position and response details for the given seek mode.
     * @param seekRequest The seek request and current seek details.
     */
    virtual SeekResponse getSeekPosition(const SeekRequest &seekRequest) const = 0;

    /**
     * Return the current playback position relative to the given seek mode.
     * @param positionResolutionData The position mode and position data to return the current position relative to.
     * @return The current position relative to the position mode.
     */
    virtual int getCurrentPosition(const PositionResolutionData &positionResolutionData) const = 0;

    /**
     * Return the type of the asset (live/vod/growing vod).
     * @return The type of the asset.
     */
    virtual DEPRECATED_ABR_ASSET_TYPE getAssetType() const = 0;

    /**
     * Retrieve a timeline reference point.
     * @return A timeline reference point.
     */
    virtual AssetTimeline::TimelineReferencePoint getReferencePoint() const = 0;

    /**
     * Restore a timeline reference point.
     * @param referencePoint The reference point to restore.
     */
    virtual void restoreReferencePoint(const AssetTimeline::TimelineReferencePoint &referencePoint) = 0;

    /**
     * A structure containing transient data to store between asset reloads.
     */
    struct NonTransientData {
        /// Is any of the non-transient data set?
        Primitive<bool> m_containsNonTransientData;
        /// Are we at the virtual live point?
        Primitive<bool> m_isAtVirtualLivePoint;
    };

    /**
     * Store the non-transient data for this asset detail.
     * @param[out] nonTransientData A place to write the non-transient data to.
     */
    virtual void getNonTransientData(NonTransientData &nonTransientData) const;

    /**
     * Restore the non-transient data for this asset detail.
     * @param nonTransientData The non-transient data to restore.
     */
    virtual void restoreNonTransientData(const NonTransientData &nonTransientData);

    /**
     * Notified when the sessions delivery mode has been changed by the user.
     * A handler can reject the delivery mode change by returning false.
     * @param oldDeliveryMode The previous delivery mode.
     * @param newDeliveryMode The new delivery mode.
     * @return True if the delivery mode change was allowed by the delivery mode.
     */
    virtual bool handleDeliveryModeChanged(const DEPRECATED_ABR_DELIVERY_MODE oldDeliveryMode, const DEPRECATED_ABR_DELIVERY_MODE newDeliveryMode);

    /**
     * Blocks the caller until the delivery mode change has been put into 
     * effect by the change listener.
     * If the listener does nothing to apply the delivery mode change, the
     * call will return immediately.
     */
    virtual void waitForDeliveryModeChangeCompletion();

    /**
     * Shows if the assetDetail is at virtual live point 
     * @return the member m_isAtVirtualLivePoint
     */
    bool isAtVirtualLivePoint();

   /**
     * Getter for the ext media details structure.
     * @return The ext media details.
     */
    const porting::vector<ExtMediaStreamData> &getExtMediaList() const;

protected:

    /** A flag to indicate if we're at the virtual live point. */
    mutable Primitive<bool> m_isAtVirtualLivePoint;

    /** A flag to indicate if virtual live point is enabled. */
    const bool m_enableVirtualLivePoint;

    /* list of the availabe sub titles (and audio streams?) for the asset */
    porting::vector<ExtMediaStreamData> m_extMediaList;
private:

    /**
     * A structure to hold information about a subchannel, and whether it should be used by the host app.
     */
    porting::vector<DEPRECATED_ABR_SUBCHANNEL_DETAIL> m_subChanCollection;

    /**
     * @brief sortSubchannelDetails
     * sort the vector of subchannel details
     */
    void sortSubchannelDetails();

};

} // namespace legacy_abr

#endif
