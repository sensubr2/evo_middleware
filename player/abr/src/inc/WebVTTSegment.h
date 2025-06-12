/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef __WEBVTT_SEGMENT_H__
#define __WEBVTT_SEGMENT_H__

#include "Chunk.h"
#include "GroupedSegmentList.h"
#include "Primitive.h"
#include "Segment.h"
#include "PortableObjects.h"

#include "ConsumerCallback.h"

namespace abr { namespace deliverer { namespace unpaced {

    class Segmenter;

    struct WebVTTSegment : public Segment {

        WebVTTSegment(const iso13818_1::PCR& now, const bool theGopBoundary, const TYPE theType = NORMAL)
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
            porting::vector<ABR_DATA_PARTICLE> portions;

            ScatterCursor buffer = getChunk()->getSegmentCursor();
            ScatterListEntry entry = buffer.getContiguousBlock();
            while(entry.m_length > 0 && entry.m_basePointer != NULL) {
                ABR_DATA_PARTICLE portion;
                portion._data = entry.m_basePointer;
                portion._dataLength = static_cast<unsigned long>(entry.m_length);
                portions.push_back(portion);

                buffer.move(entry.m_length);
                entry = buffer.getContiguousBlock();
            }

            if(portions.empty()) {
                ABR_DATA_PARTICLE portion = { NULL, 0 };
                portions.push_back(portion);
            }

            ABR_PES pes;
            pes._data = &portions[0];
            pes._dataCount = portions.size();
            pes._id = getChunk()->getPesID();
            pes._pts = pcr.getBase();
            pes._cenc = NULL;
            pes._cencCount = 0;
            pes._streamType = ABR_STREAM_SUBTITLE;

            // chunk position will always be a clear byte since it's never set for subtitles
            callback.handleAllPes(&pes, m_streamInfo);
        }
    };

} // namespace unpaced
} // namespace deliverer
} // namespace abr

#endif
