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
#ifndef BINARYPOINTERFILEASSETDETAIL_H
#define BINARYPOINTERFILEASSETDETAIL_H

#include "AssetDetail.h"
#include "BpfStructures.h"

namespace legacy_abr {

/**
 * Query interface for assets which expose a binary pointer file.
 */
class BinaryPointerFileAssetDetail : public AssetDetail {
    friend class BinaryPointerFileParserTest;
public:
    /**
     * Constructor which stores the parsed binary pointer file structure.
     * @param[in] binaryPointerFile The details taken from the binary pointer file that describe the asset.
     */
    explicit BinaryPointerFileAssetDetail(porting::shared_ptr<binary_pointer_file::Type> binaryPointerFile);

    /**
     * @see {AssetDetail::getAssetDurationMs}.
     */
    virtual DurationMs getAssetDurationMs() const;

    /**
     * @see {AssetDetail::getSeekPosition}.
     */
    virtual SeekResponse getSeekPosition(const SeekRequest &seekRequest) const;

    /**
     * @see {AssetDetail::getCurrentPosition}.
     */
    virtual DurationMs getCurrentPosition(const PositionResolutionData &positionResolutionData) const;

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

protected:
    /**
     * @see {AssetDetail::getAccurateSegmentDurationMs}.
     */
    virtual DurationMs getAccurateSegmentDurationMs(const MediaSequenceType mediaSequenceNo) const;
    
private:

    /**
     * Get the base position to provide seek and current position offsets from.
     * @param positionResolutionData The data required to determine the base position.
     * @return The resolved base position.
     */
    DurationMs getBasePosition(const PositionResolutionData &positionResolutionData) const;

    /**
     * @see {AssetDetail::getSeekPositionForSegmentId}
     */
    DurationMs getSeekPositionForSegmentId(const unsigned int chunkId) const;

    /**
     * @see {AssetDetail::getChunkIdForSeekPositionMs}
     */
    unsigned long getChunkIdForSeekPositionMs(const DurationMs seekPositionMs) const;

    /** The parsed binary pointer file. */
    porting::shared_ptr<binary_pointer_file::Type> m_binaryPointerFile;
};

} // namespace legacy_abr

#endif
