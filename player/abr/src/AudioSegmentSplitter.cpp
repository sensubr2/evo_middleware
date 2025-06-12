/*
 * Copyright (c) 2014: NDS Limited 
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
 */

#include "AudioSegmentSplitter.h"
#include "ID3TagParser.h"
#include "AudioSegment.h"
#include "AudioFrameHeaderParser.h"
#include "Chunk.h"
#include "DownloadableSegment.h"

#include "RoughDurationSegmenter.h"

namespace abr {

AudioSegmentSplitter::AudioSegmentSplitter(bool ID3HeaderStripped) :
    ChunkSegmenter(),
    m_ID3HeaderStripped(ID3HeaderStripped) {
}

void AudioSegmentSplitter::generateSegments(Chunk &chunk) {
    using namespace deliverer::unpaced;
    static const iso13818_1::TS_PAYLOAD_PORTIONS emptyPayload;
        
    const ABR_CHUNK_INFO& info = chunk;
    const iso13818_1::PCR startTime(info._info.referencePts, 0);
    DurationMs duration = 0;
    DownloadableSegment::DurationAccuracy accuracy = chunk.getDownloadableSegment()->getSegmentDurationMs(duration);

    if(accuracy != DownloadableSegment::PrescribedDuration) {
        LOG_WARNING("Trying to split audio segments with an inaccurate duration");
    }

    ScatterCursor cursor = chunk.getSegmentCursor();
    if(cursor.getRemainingBytes() > 0) {
        int counter = 0;
        porting::shared_ptr<GroupedSegmentListBase> anonymousTypedSegmentList(new AudioSegment::LIST);
        AudioSegment::LIST &segments = *static_cast<AudioSegment::LIST*>(anonymousTypedSegmentList.get());

        id3::ID3v2Parser parser;
        bool hasID3Header = parser.parse(cursor);

        if(m_ID3HeaderStripped && hasID3Header) {

            // There is ID3 header and we want to strip it.
            // Remove the headers and then use duration segmentation.
            cursor.move(parser.getOffset());

            {  
                // There is no data after the ID3 header, 
                // because the circular buffer is being generated from a single vector.

                // Cisco packager has double ID3 header, one for PTS and one for image
                // Remove any number of extra ID3 headers, assumes the first ID3 header contains the PTS
                // Assume we have a single buffer, needs work to support circular buffer processing 
                while(id3::ID3v2Parser::hasID3Tag(cursor))
                {
                    id3::ID3v2Parser parser2;
                    if(parser2.parse(cursor)) {
                        cursor.move(parser2.getOffset());
                    } else {
                        LOG_WARNING("Removing extra ID3 header failed");
                        break;
                    }
                }
            }
        }
        // Use duration segmentation for all the cases.
        RoughDurationBasedSegmenter cutter;
        TsSegment::LIST tsSegments;
        cutter.cutBuffer(tsSegments, cursor, duration, startTime, RoughRateOfSegments);

        int segmentCount = 0;
        for(TsSegment::LIST::const_iterator seg = tsSegments.begin(); seg != tsSegments.end(); ++seg) {
            ++segmentCount;
        }

        const DurationMs segDuration = (segmentCount > 0) ? (duration / segmentCount) : 0;
        LOG_MESSAGE("Chunk " + chunk.getIdentifyingString() + " duration= " + porting::lexical_cast<porting::string>(duration) + "ms, split into " 
            + porting::lexical_cast<porting::string>(segmentCount) + " segments, duration " + porting::lexical_cast<porting::string>(segDuration));

        for(TsSegment::LIST::const_iterator seg = tsSegments.begin(); seg != tsSegments.end(); ++seg) {    
            iso13818_1::TS_PAYLOAD_PORTIONS payloadBuffer;
            ABR_DATA_PARTICLE payload;
            payload._data = seg->ts;
            payload._dataLength = seg->tsLength;

            payloadBuffer.push_back(payload);

            AudioSegment s(payloadBuffer, seg->pcr, false, Segment::NORMAL);
            s.m_duration = segDuration;
            segments.push_back(s);
            ++counter;
        }

        segments.labelBoundingSegments(); // label the first and last segments in the list with chunk position flags

        segments.push_front(AudioSegment(emptyPayload, startTime, false, Segment::START_OF_CHUNK));
        ++counter;
        segments.push_back(AudioSegment(emptyPayload, startTime + iso13818_1::PCR().fromMilliseconds(duration), false, Segment::END_OF_CHUNK));
        ++counter;

        // ensure we signal this is the last Audio segment
        if(chunk.isLastSegment()) {
            segments.push_back(AudioSegment(emptyPayload, iso13818_1::PCR(), false, Segment::END_OF_STREAM));
            ++counter;
        }
        LOG_LOW("Generated " + porting::lexical_cast<porting::string>(counter) + " segments for : " + chunk.getIdentifyingString());
        // point our chunk at the segment list
        chunk.associateSegmentList<AudioSegment::LIST>(anonymousTypedSegmentList);
    } else {
        LOG_ERROR("Failed to generate segments as audio data is empty for chunk: " + chunk.getIdentifyingString());
    }
}

} //namespace abr // LCOV_EXCL_LINE

