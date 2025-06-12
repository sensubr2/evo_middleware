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
#ifndef SEEKRESPONSE_H
#define SEEKRESPONSE_H

#include "AbrCommon.h"

#include "Primitive.h"

namespace legacy_abr {

/**
 * A class to encapsulate all the elements of a seek response.
 */
class SeekResponse : private NotAllocatable {
public:
    /**
     * A default constructed seek response to represent no seek being completed.
     */
    SeekResponse();

    /**
     * Constructor which initialised the seek response values.
     * @param attainedSeekPosition The attained position in seek request units.
     * @param boundaryClipping Indicates which content boundaries the request was clipped to.
     * @param seekSegmentId The segment id a seek refers to.
     * @param isVirtualLivePoint Flag to indicate if the seek was resolved to the virtual live point.
     */
    SeekResponse(const long attainedSeekPosition, const DEPRECATED_ABR_SEEK_BOUNDARY_CLIPPING boundaryClipping, unsigned long seekSegmentId, const bool isVirtualLivePoint);

    /**
     * Return the attained seek position.
     * @return The attained position in the same units as the requested position.
     */
    long getAttainedSeekPosition() const;

    /**
     * Return whether the request was clipped to content or review buffer boundary.
     * @return True if the request was clipped to by a content boundary.
     */
    DEPRECATED_ABR_SEEK_BOUNDARY_CLIPPING getBoundaryClipping() const;

    /**
     * Return the chunk id of the seek request.
     * @return The chunk id that is associated with the attained seek position.
     */
    unsigned long getSegmentId() const;

    /**
     * Return true if the seek request resolved to the virtual live point.
     * @return True if the seek request resolved to the virtual live point.
     */
    bool getIsVirtualLivePoint() const;

private:
    /** The seek position that was attained. */
    Primitive<long> m_attainedSeekPosition;

    /** A flag to indicate if the seek request was clipped to a content boundary. */
    Primitive<DEPRECATED_ABR_SEEK_BOUNDARY_CLIPPING, DEPRECATED_ABR_SEEK_NOT_CLIPPED> m_boundaryClipping;

    /** The segment id of the seek request. */
    Primitive<unsigned long> m_seekSegmentId;

    /** A flag to indicate if the seek request resolved to the virtual live point. */
    Primitive<bool> m_isVirtualLivePoint;
};

} // namespace abr

#endif
