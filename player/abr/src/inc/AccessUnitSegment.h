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
#ifndef __AU_SEGMENT_H__
#define __AU_SEGMENT_H__

#include "GroupedSegmentList.h"
#include "H264PictureFinder.h"
#include "PesFinder.h"
#include "Segment.h"

namespace abr {
namespace deliverer { 
namespace demux {

    class ChunkTsDemux;
    /**
     * Holds demultiplexed data in a structure suitable for pacing.
     */
    struct AccessUnitSegment : public abr::deliverer::unpaced::Segment {
        typedef porting::vector<iso14996_10::PICTURE> PICTURES;
        typedef porting::vector<iso13818_1::PES> SOUNDS;
        typedef porting::vector<iso13818_1::PES> ALL_PES;

        /** Structure containing either a fully demultiplexed (m_sounds and m_pictures) representation 
         * of data, or a simply (m_pes) demultiplexed representation. */
        struct DEMULTIPLEXED : public Allocatable {
            ///The video frames associated with this segment.
            PICTURES m_pictures;
            ///The audio frames associated with this segment.
            SOUNDS m_sounds;
            ///The PES data associated with this segment.
            ALL_PES m_pes;
        };

        abr::porting::shared_ptr<DEMULTIPLEXED> m_demuxed;
        /**
         * Construct a segment.
         * @see Segment() for parameters.
         */
        explicit AccessUnitSegment(const iso13818_1::PCR& now, const TYPE theType = NORMAL, const CHUNK_REQUIREMENTS requirements = DISCARD_PREVIOUS_CHUNK)
            : abr::deliverer::unpaced::Segment(now, theType)
            , m_demuxed(new DEMULTIPLEXED)
        {
            setChunkRequirements(requirements);
        }
        /**
         * Construct a segment.
         * @see Segment() for parameters.
         */
        AccessUnitSegment(const TYPE t, const AccessUnitSegment& s, const CHUNK_REQUIREMENTS requirements = DISCARD_PREVIOUS_CHUNK)
            : abr::deliverer::unpaced::Segment(s, t)
            , m_demuxed(s.m_demuxed)
        {
            setChunkRequirements(requirements);
        }

        typedef GroupedSegmentList<AccessUnitSegment> LIST;
        typedef ChunkTsDemux GENERATOR;
    };

} // namespace demux
} // namespace deliverer
} // namespace abr


#endif
