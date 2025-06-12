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
#ifndef __TS_SEGMENT_H__
#define __TS_SEGMENT_H__

#include "GroupedSegmentList.h"
#include "Primitive.h"
#include "Segment.h"

namespace abr { namespace deliverer { namespace unpaced {

    class Segmenter;

    /**
     * Represents a piece of TS data for paced delivery.
     */
    struct TsSegment : public Segment {
        ///The TS data associated with this piece
        unsigned char *ts;
        ///The length of the data.
        unsigned long tsLength;
        ///Indicates whether the timing of this piece is derived from the underlying PCR or not.
        bool pacingIsDerivedFromPcr;
        ///Indicates whether data is bulk localised
        bool dataIsBulkLocalised;
        ///Helper type to specify timing (first indicates whether derived from PCR, second is timestamp itself).
        typedef porting::pair<bool, iso13818_1::PCR> Timestamp;
        /**
         * Constructor
         * @param[in] src The TS data associated with this piece.
         * @param[in] srcLength The byte count of src.
         * @param[in] now The timing information for this piece
         * @param[in] theGopBoundary (Deprecated) Indicates whether this is the start of GOP.
         * @param[in] theType The type of this segment.
         */
        TsSegment(unsigned char* const src, const unsigned long srcLength, const Timestamp& now, const bool theGopBoundary, const bool isBulkLocalised, const TYPE theType = NORMAL)
            : Segment(now.second, theType, theGopBoundary)
            , ts(src)
            , tsLength(srcLength)
            , pacingIsDerivedFromPcr(now.first)
            , dataIsBulkLocalised(isBulkLocalised)
        {
        }
        /**
         * Modified copy constructor to help whilst splitting into pieces.
         * @param[in] t The type of this segment.
         * @param[in] s The source segment to (shallow) copy.
         */
        TsSegment(const TYPE t, const TsSegment& s)
            : Segment(s, t)
            , ts(s.ts)
            , tsLength(s.tsLength)
            , pacingIsDerivedFromPcr(s.pacingIsDerivedFromPcr)
            , dataIsBulkLocalised(s.dataIsBulkLocalised)
        {
        }
        /**
         * Assignment
         * @param[in] s The source segment to (shallow) copy.
         * @returns reference to self
         */
        TsSegment& operator=(const TsSegment& s) {
            Segment::operator=(s); // call base assignment operator
            ts = s.ts;
            tsLength = s.tsLength;
            pacingIsDerivedFromPcr = s.pacingIsDerivedFromPcr;
            dataIsBulkLocalised = s.dataIsBulkLocalised;
            return *this;
        }

        typedef GroupedSegmentList<TsSegment> LIST;
        typedef Segmenter GENERATOR;
    };

} // namespace unpaced
} // namespace deliverer
} // namespace abr

#endif
