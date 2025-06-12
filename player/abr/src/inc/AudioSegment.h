/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef __AUDIO_SEGMENT_H__
#define __AUDIO_SEGMENT_H__

#include "Chunk.h"
#include "GroupedSegmentList.h"
#include "Primitive.h"
#include "Segment.h"
#include "Decoder.h"

namespace abr { namespace deliverer { namespace unpaced {

    class Segmenter;
    /**
     * Class to hold audio data extracted from an Audio-only stream
     */
    struct AudioSegment : public Segment {
        iso13818_1::TS_PAYLOAD_PORTIONS m_data;
        DurationMs m_duration;
        /// Describes an encrypted sample
        porting::vector<iso23001_7::CENC> m_cenc;

        AudioSegment(const iso13818_1::TS_PAYLOAD_PORTIONS& data, 
                     const iso13818_1::PCR& now, 
                     const bool theGopBoundary,
                     const TYPE theType = NORMAL,
                     iso23001_7::CENC* cenc = NULL, 
                     unsigned int cencCount = 0)
            : Segment(now, theType, theGopBoundary)
            , m_data(data)
            , m_duration(0) {
            
            for (size_t i = 0; cenc != NULL && i < cencCount; ++i) {
                m_cenc.push_back(iso23001_7::CENC(cenc[i]));
            }
        }

        AudioSegment(const TYPE t, 
                     const AudioSegment& s)
            : Segment(s, t)
            , m_data(s.m_data)
            , m_duration(s.m_duration) {
        
            m_cenc.insert(m_cenc.begin(), s.m_cenc.begin(), s.m_cenc.end());
        }

        typedef GroupedSegmentList<AudioSegment> LIST;
        typedef Segmenter GENERATOR;
        
        /**
         * Function to deliver the content for this segment to the Host application
         * @param callback Reference to callback functions for this segment type
         */
        void deliverSegment(DelivererCallback& callback) {
            static const ABR_DATA_PARTICLE emptyPayload = {NULL, 0};
            ABR_PES pes;
            if(!m_data.empty()) {
                pes._data = &m_data[0];
                pes._dataCount = m_data.size();
            } else {
                pes._data = &emptyPayload;
                pes._dataCount = 0;
            }
            pes._id = getChunk()->getPesID();
            pes._pts = originalPcr.getBase();
            pes._streamType = ABR_STREAM_AUDIO;
            porting::vector<ABR_CENC> vCenc;
            porting::vector<porting::vector<ABR_CENC::SubSample> > vSubSamplesForvCenc;
            if (!m_cenc.empty()) {
                for (size_t i = 0; i < m_cenc.size(); ++i) {
                    ABR_CENC dstCenc;
                    vSubSamplesForvCenc.push_back(porting::vector<ABR_CENC::SubSample>());
                    m_cenc[i].assignToAbrCencAndNalLengths(dstCenc, vSubSamplesForvCenc[i]);
                    vCenc.push_back(dstCenc);
                }
                for (size_t i = 0; i < vCenc.size(); ++i) {
                    vCenc[i].subsamples = &vSubSamplesForvCenc[i][0];
                }
                pes._cenc = (!vCenc.empty()) ? &vCenc[0] : NULL;
                pes._cencCount = vCenc.size();
            }
            else {
                pes._cenc = NULL;
                pes._cencCount = 0;
            }
            pes._nalLengths = NULL;
            pes._nalLengthCount = 0;
            
            callback.handleAllPes(&pes, m_streamInfo);
        }
    };

} // namespace unpaced
} // namespace deliverer
} // namespace abr

#endif
