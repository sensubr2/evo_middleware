/*
 * Copyright (c) 2014: Cisco Systems Ltd 
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any 
 * other associated intellectual property rights are vested in Cisco Systems Ltd and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with Cisco Systems Ltd. Use of this material without an express
 * licence from Cisco Systems Ltd shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */
#ifndef __AUDIO_SEGMENT_H__
#define __AUDIO_SEGMENT_H__

#include "Chunk.h"
#include "GroupedSegmentList.h"
#include "Primitive.h"
#include "Segment.h"
#include "Decoder.h"

namespace legacy_abr { namespace deliverer { namespace paced {

    class Segmenter;
    /**
     * Class to hold audio data extracted from an Audio-only stream
     */
    struct AudioSegment : public Segment {
        legacy_iso13818_1::TS_PAYLOAD_PORTIONS m_data;
        DurationMs m_duration;

        AudioSegment(const legacy_iso13818_1::TS_PAYLOAD_PORTIONS& data, const legacy_iso13818_1::PCR& now, const bool theGopBoundary, const TYPE theType = NORMAL)
            : Segment(now, theType, theGopBoundary)
            , m_data(data)
            , m_duration(0) {
        }

        AudioSegment(const TYPE t, const AudioSegment& s)
            : Segment(s, t)
            , m_data(s.m_data)
            , m_duration(s.m_duration) {
        }

        typedef GroupedSegmentList<AudioSegment> LIST;
        typedef Segmenter GENERATOR;
        
        /**
         * Function to deliver the content for this segment to the Host application
         * @param callback Reference to callback functions for this segment type
         */
        void deliverSegment(DelivererCallback& callback) {
            static const DEPRECATED_ABR_TS_PACKET_PAYLOAD_PORTION emptyPayload = {NULL, 0};
            DEPRECATED_ABR_PES pes;
            if(!m_data.empty()) {
                pes._data = &m_data[0];
                pes._dataCount = m_data.size();
            } else {
                pes._data = &emptyPayload;
                pes._dataCount = 0;
            }
            pes._id = getChunk()->getPesID();
            pes._pts = pcr.getBase();

            callback.handleAllPes(&pes);
        }
    };

} // namespace paced
} // namespace deliverer
} // namespace legacy_abr

#endif
