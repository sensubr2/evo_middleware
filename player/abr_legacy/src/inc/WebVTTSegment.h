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
#ifndef __WEBVTT_SEGMENT_H__
#define __WEBVTT_SEGMENT_H__

#include "Chunk.h"
#include "GroupedSegmentList.h"
#include "Primitive.h"
#include "Segment.h"
#include "PortableObjects.h"

#include "ConsumerCallback.h"

namespace legacy_abr{ namespace deliverer { namespace paced {

    class Segmenter;

    struct WebVTTSegment : public Segment {

        WebVTTSegment(const legacy_iso13818_1::PCR& now, const bool theGopBoundary, const TYPE theType = NORMAL)
            : Segment(now, theType, theGopBoundary) {
        }

        WebVTTSegment(const TYPE t, const WebVTTSegment& s)
            : Segment(s, t) {
        }

        typedef GroupedSegmentList<WebVTTSegment> LIST;
        typedef Segmenter GENERATOR;
        
        /**
         * Function to deliver the content for this segment to the Host application
         * @param callback Reference to callback functions for this segment type
         */
        void deliverSegment(DelivererCallback& callback) {
            const porting::vector<char> &buffer = getChunk()->getSubtitleBuffer();
            DEPRECATED_ABR_TS_PACKET_PAYLOAD_PORTION portion;
            if(!buffer.empty()) {
                portion._data = reinterpret_cast<const unsigned char*>(&buffer[0]);
                portion._dataLength = buffer.size();
            } else {
                portion._data = NULL;
                portion._dataLength = 0;
            }

            DEPRECATED_ABR_PES pes;
            pes._data = &portion;
            pes._dataCount = 1;
            pes._id = getChunk()->getPesID();
            pes._pts = pcr.getBase();

            callback.handleAllPes(&pes);
        }
    };

} // namespace paced
} // namespace deliverer
} // namespace abr

#endif
