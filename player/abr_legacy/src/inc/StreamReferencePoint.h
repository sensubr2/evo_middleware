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
#ifndef STREAMREFERENCEPOINT_H
#define STREAMREFERENCEPOINT_H

#include "NonAssignable.h"
#include "PCR.h"
#include "PositionResolutionData.h"
#include "AbrCommon.h"
#include "Primitive.h"

namespace legacy_abr {

/**
 * A class which stores a reference point in the stream, consisting of a segment
 * id and the first segmetns pcr in the segment.  This reference information
 * can then be used to calculate the distance to the current position or to 
 * estimate the distance to a different reference point in the stream.
 *
 * The reference point provides locking of the values and, if queried, will
 * block until the reference segment or reference pcr are published.
 */
class StreamReferencePoint : private NotAllocatable {
public:
    /**
     * Default constructor.
     */
    StreamReferencePoint() {}

    /**
     * Copy constructor.
     * @param other Instance to copy.
     */
    StreamReferencePoint(const StreamReferencePoint &other);

    /**
     * Assignment operator.
     * @param other Value to assign.
     * @return Rerefence to this.
     */
    StreamReferencePoint &operator=(StreamReferencePoint &other);

    /**
     * Return the segment id of the reference point.
     * Block until the reference point has been specified if it hasn't been set.
     * @return The segment id of the reference point.
     */
    unsigned long getReferenceSegment() const;

    /**
     * Return the pcr of the reference point.
     * Block until the reference point has been specified if it hasn't been set.
     * @return The pcr of the reference point.
     */
    legacy_iso13818_1::PCR getReferencePcr() const;

    /**
     * Return true if the reference point has been set, else false.
     * @return True if the reference point has been set, else false.
     */
    bool isReferencePointSet() const;

    /**
     * Set the segment id and pcr value of the reference point.
     * @param referenceSegment The segment id of the reference point.
     * @param pcr The pcr value of the reference point.
     */
    void setReferenceSegmentAndStartPcr(const unsigned long referenceSegment, const legacy_iso13818_1::PCR &pcr);

    /**
     * Reset the reference point, clearing the reference segment id and pcr.
     */
    void reset();

private:
    /// The Reference segment.
    Primitive<unsigned long, static_cast<unsigned long>(-1)> m_referenceSegment;
    /// The reference pcr.
    legacy_iso13818_1::PCR m_referencePcr;
    /// A mutex to protect access to reference information.
    mutable NonAssignable<porting::mutex> m_detailMutex;
    /// A condition for waiting on publication of reference information.
    mutable NonAssignable<porting::condition> m_detailPublicationCondition;
};

} // namespace abr

#endif
