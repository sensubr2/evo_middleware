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

namespace legacy_abr {
// forward declarations
bool splitAACFrames(legacy_iso13818_1::TS_PAYLOAD_PORTIONS &data);
DurationMs getDurationFromBitrate(BitsPerSecond bitrate, unsigned long numberOfBytes);
legacy_iso13818_1::PCR getTimeFromBitrate(BitsPerSecond bitrate, unsigned long numberOfBytes);
int createAudioSegments(const porting::vector<legacy_iso13818_1::TS_PAYLOAD_PORTIONS>& source, deliverer::paced::AudioSegment::LIST &destination, const legacy_iso13818_1::PCR& firstPcr, BitsPerSecond bitrate);
void splitPayloadEvenly(legacy_iso13818_1::TS_PAYLOAD_PORTIONS& buffer, unsigned long maxSegmentLength);
void batchSegments(const legacy_iso13818_1::TS_PAYLOAD_PORTIONS& data, BitsPerSecond bitrate, DurationMs targetSegmentDurationMs, porting::vector<legacy_iso13818_1::TS_PAYLOAD_PORTIONS>& batchedFrames);

/**
 * Converts single payload with multiple AAC frames into multiple payload portions
 * @param data ADTS AAC audio frames
 * @returns true if ADTS AAC frames were parsed OK
 */
bool splitAACFrames(legacy_iso13818_1::TS_PAYLOAD_PORTIONS &data) {
    bool result = true;
    legacy_iso13818_1::AudioFrameHeaderParser adtsParser;
    unsigned long remainingLength = legacy_iso13818_1::accumulatePayloadLength<unsigned long>(data);
    unsigned short frameLength = 0;
    unsigned long accumulatedLength = 0;
    if(adtsParser.extractFirstAacFrameLength(data, frameLength)) {
        //only search for multiple frames if the pes length is larger than the aac frame length
        if(remainingLength > frameLength) {
            const unsigned long expectedLength = remainingLength;

            legacy_iso13818_1::TS_PAYLOAD_PORTIONS remainingPayload;
            legacy_iso13818_1::TS_PAYLOAD_PORTIONS nextFrame;
            //move all the content from the last PES into a temporary
            remainingPayload.swap(data);
            //on the first loop, the contents of last PES (i.e. current()) will
            //be updated to only include the first audio frame.
            //Subsequent loops will include just the relevant frame
            while(adtsParser.extractNextAacFrame(remainingPayload, nextFrame, frameLength)) {
                remainingLength -= frameLength;
                accumulatedLength += frameLength;
                data.insert(data.end(), nextFrame.begin(), nextFrame.end());
                nextFrame.clear();
                //reset frame length so that it is recalculated in the next loop
                frameLength = 0;
            }
            if(accumulatedLength != expectedLength) {
                LOG_ERROR("Accumulated frame length does not match PES length");
            }
        } else if(remainingLength < frameLength) {
            LOG_WARNING("The AAC frame is larger than the Audio packet ... ");
        } else {
            // data contains a single ADTS AAC audio frame, nothing to do here
            // Comment needed for MISRA compliance
        }
    } else {
        // can't find an AAC frame header?
        LOG_ERROR("Failed to parse AAC frame header");
        result = false;
    }
    return result;
}
/**
 * @param bitrate Bits per second
 * @param numberOfBytes Number of Bytes
 * @returns duration that number of bytes will take at given bitrate
 */
DurationMs getDurationFromBitrate(BitsPerSecond bitrate, unsigned long numberOfBytes) {
    return static_cast<DurationMs>((1000 * BITS_IN_BYTE * numberOfBytes)/bitrate);
}
/**
 * @param bitrate Bits per second
 * @param numberOfBytes Number of Bytes
 * @returns time elapsed as a PCR object
 */
legacy_iso13818_1::PCR getTimeFromBitrate(BitsPerSecond bitrate, unsigned long numberOfBytes) {
    return legacy_iso13818_1::PCR().fromMilliseconds(static_cast<unsigned long>((1000 * BITS_IN_BYTE * numberOfBytes)/bitrate));
}

/**
 * Takes list of batched up payload portions and generates a list of AudioSegments
 * Estimates PTS values for each AudioSegment based on overall bitrate
 * @param[in] source List of payload portions, batched based on frame duration
 * @param[out] destination List of created AudioSegment objects, first is marked as START_OF_CHUNK, last is marked as END_OF_CHUNK
 * @param firstPcr PTS value of first segment
 * @param bitrate Bitrate to use when estimating PTS values
 * @returns number of AudioSegment objects created
 */
int createAudioSegments(const porting::vector<legacy_iso13818_1::TS_PAYLOAD_PORTIONS>& source, deliverer::paced::AudioSegment::LIST &destination, const legacy_iso13818_1::PCR& firstPcr, BitsPerSecond bitrate) {
    static const legacy_iso13818_1::TS_PAYLOAD_PORTIONS emptyPayload;
    int counter = 0;
    if(!source.empty()) {
        legacy_iso13818_1::PCR pcr = firstPcr;
        destination.push_back(
            deliverer::paced::AudioSegment(emptyPayload, pcr, false, legacy_abr::deliverer::paced::Segment::START_OF_CHUNK)
            );
        ++counter;

        for(porting::vector<legacy_iso13818_1::TS_PAYLOAD_PORTIONS>::const_iterator batch = source.begin(); batch != source.end(); ++batch) {
            deliverer::paced::AudioSegment s(*batch, pcr, false, legacy_abr::deliverer::paced::Segment::NORMAL);
            s.m_duration = getDurationFromBitrate(bitrate, legacy_iso13818_1::accumulatePayloadLength<unsigned long>(*batch));
            destination.push_back(s);
            ++counter;
            // update segment delivery time based on bitrate and amount of data in this segment
            pcr += getTimeFromBitrate(bitrate, legacy_iso13818_1::accumulatePayloadLength<unsigned long>(*batch));
        }

        destination.push_back(
            deliverer::paced::AudioSegment(emptyPayload, pcr, false, legacy_abr::deliverer::paced::Segment::END_OF_CHUNK)
            );
        ++counter;
    }
    return counter;
}

/**
 * Takes list of payload portions and splits any longer than a maximum length into two or more pieces
 * @param buffer List of payload portions, to be split
 * @param maxSegmentLength maximum length of an individual portion
 */
void splitPayloadEvenly(legacy_iso13818_1::TS_PAYLOAD_PORTIONS& buffer, unsigned long maxSegmentLength) {
    legacy_iso13818_1::TS_PAYLOAD_PORTIONS activeBuffer;
    activeBuffer.swap(buffer);
    // buffer is empty, activeBuffer has original payload
    for(legacy_iso13818_1::TS_PAYLOAD_PORTIONS::iterator it = activeBuffer.begin(); it != activeBuffer.end(); ) {
        unsigned long firstSize = it->_dataLength;
        if(firstSize > maxSegmentLength) {
            // this payload is too big, take target length from front of payload and put it in output buffer
            DEPRECATED_ABR_TS_PACKET_PAYLOAD_PORTION payload;
            payload._data = it->_data;
            payload._dataLength = maxSegmentLength;
            buffer.push_back(payload);
            // remove used data from this payload and try again
            it->_data += maxSegmentLength;
            it->_dataLength -= maxSegmentLength;
        } else {
            // already small enough, add to output and move on to next payload
            buffer.push_back(*it);
            ++it;
        }
    }
}

/**
 * Takes list of payload portions combines them so that a target duration is reached
 * @param data List of payload portions, to be batched up
 * @param bitrate Bitrate of data for duration calculations
 * @param targetSegmentDurationMs Target segment duration
 * @param[out] batchedFrames Destination list for batched payload segments
 */
void batchSegments(const legacy_iso13818_1::TS_PAYLOAD_PORTIONS& data, BitsPerSecond bitrate, DurationMs targetSegmentDurationMs, porting::vector<legacy_iso13818_1::TS_PAYLOAD_PORTIONS>& batchedFrames) {
    batchedFrames.clear();
    batchedFrames.push_back(legacy_iso13818_1::TS_PAYLOAD_PORTIONS());
    unsigned long accumulatedLen = 0;
    DurationMs accumulatedMs = 0;
    // add payloads to the latest payload portion until target duration is reached
    for(legacy_iso13818_1::TS_PAYLOAD_PORTIONS::const_iterator payload = data.begin(); payload != data.end(); ++payload) {
        bool startNewBatch = false;
        const DurationMs nextAccumulatedMs = static_cast<DurationMs>((1000 * BITS_IN_BYTE * (accumulatedLen + payload->_dataLength)) / bitrate);
        if(accumulatedMs > 0 && accumulatedMs <= targetSegmentDurationMs && nextAccumulatedMs >= targetSegmentDurationMs) {
            const DurationMs currentDelta = targetSegmentDurationMs - accumulatedMs;
            const DurationMs newDelta = nextAccumulatedMs - targetSegmentDurationMs;
            if(newDelta > currentDelta) {
                startNewBatch = true;
            }
        }

        if(accumulatedMs >= targetSegmentDurationMs) {
            startNewBatch = true;
        }

        if(startNewBatch) {
            batchedFrames.push_back(legacy_iso13818_1::TS_PAYLOAD_PORTIONS());
            accumulatedLen = 0;
        }

        batchedFrames.back().push_back(*payload);
        accumulatedLen += payload->_dataLength;
        
        // Convert length in bytes to duration in milliseconds based on bitrate
        accumulatedMs = static_cast<DurationMs>((1000 * BITS_IN_BYTE * accumulatedLen) / bitrate);
    }

    // remove any empty trailing list
    if((!batchedFrames.empty()) && batchedFrames.back().empty()) {
        batchedFrames.pop_back();
    }
}

AudioSegmentSplitter::AudioSegmentSplitter(bool ID3HeaderStripped) :
    ChunkSegmenter(),
    m_ID3HeaderStripped(ID3HeaderStripped) {
}

void AudioSegmentSplitter::generateSegments(Chunk &chunk) {
    using namespace deliverer::paced;
    static const legacy_iso13818_1::TS_PAYLOAD_PORTIONS emptyPayload;
        
    const DEPRECATED_ABR_CHUNK_INFO& info = chunk;
    const legacy_iso13818_1::PCR startTime(info._info.referencePts, 0);
    DurationMs duration = 0;
    DownloadableSegment::DurationAccuracy accuracy = chunk.getDownloadableSegment()->getSegmentDurationMs(duration);

    if(accuracy != DownloadableSegment::PrescribedDuration) {
        LOG_WARNING("Trying to split audio segments with an inaccurate duration");
    }

    const porting::vector<char>& buffer = chunk.getSubtitleBuffer();
    if(!buffer.empty()) {
        int counter = 0;
        porting::shared_ptr<GroupedSegmentListBase> anonymousTypedSegmentList(new AudioSegment::LIST);
        AudioSegment::LIST &segments = *static_cast<AudioSegment::LIST*>(anonymousTypedSegmentList.get());

        id3::ID3v2Parser parser;
        DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY cb = {const_cast<char*>(&buffer[0]), buffer.size(), NULL, 0, NULL};
        bool hasID3Header = parser.parse(cb);

        if(m_ID3HeaderStripped && hasID3Header) {

            // There is ID3 header and we want to strip it.
            // Remove the headers and then use duration segmentation.
            legacy_iso13818_1::TS_PAYLOAD_PORTIONS data;
            unsigned long offset = parser.getOffset();

            if(cb.buff_length > offset) {  
                // There is no data after the ID3 header, 
                // because the circular buffer is being generated from a single vector.

                // Cisco packager has double ID3 header, one for PTS and one for image
                // Remove any number of extra ID3 headers, assumes the first ID3 header contains the PTS
                // Assume we have a single buffer, needs work to support circular buffer processing 
                while((buffer.size() > offset) && id3::hasID3Tag(&buffer[0] + offset, buffer.size() - offset))
                {
                    id3::ID3v2Parser parser2;
                    DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY cb2 = {const_cast<char*>(&buffer[0] + offset), buffer.size() - offset, NULL, 0, NULL};
                    if(parser2.parse(cb2)) {
                        offset += parser2.getOffset();
                    } else {
                        LOG_WARNING("Removing extra ID3 header failed");
                        break;
                    }
                }
                cb.p_buff += offset;
                cb.buff_length -= offset;

            } else {
                if(cb.p_buff_aux != NULL) {
                    DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY cbWithoutID3Header = {cb.p_buff_aux + offset, 
                                                                    cb.buff_aux_length - offset, 
                                                                    0, 
                                                                    0,
                                                                    0};
                    cb = cbWithoutID3Header;
                }
            }
        }
        // Use duration segmentation for all the cases.
        RoughDurationBasedSegmenter cutter;
        TsSegment::LIST tsSegments;
        cutter.cutBuffer(tsSegments, cb, duration, startTime, RoughRateOfSegments);

        int segmentCount = 0;
        for(TsSegment::LIST::const_iterator seg = tsSegments.begin(); seg != tsSegments.end(); ++seg) {
            ++segmentCount;
        }

        const DurationMs segDuration = (segmentCount > 0) ? (duration / segmentCount) : 0;
        LOG_MESSAGE("Chunk " + chunk.getIdentifyingString() + " duration= " + porting::lexical_cast<porting::string>(duration) + "ms, split into " 
            + porting::lexical_cast<porting::string>(segmentCount) + " segments, duration " + porting::lexical_cast<porting::string>(segDuration));

        segments.push_back(AudioSegment(emptyPayload, startTime, false, Segment::START_OF_CHUNK));
        ++counter;

        for(TsSegment::LIST::const_iterator seg = tsSegments.begin(); seg != tsSegments.end(); ++seg) {    
            legacy_iso13818_1::TS_PAYLOAD_PORTIONS payloadBuffer;
            DEPRECATED_ABR_TS_PACKET_PAYLOAD_PORTION payload;
            payload._data = seg->ts;
            payload._dataLength = seg->tsLength;

            payloadBuffer.push_back(payload);

            AudioSegment s(payloadBuffer, seg->pcr, false, Segment::NORMAL);
            s.m_duration = segDuration;
            segments.push_back(s);
            ++counter;
        }

        segments.push_back(AudioSegment(emptyPayload, startTime + legacy_iso13818_1::PCR().fromMilliseconds(duration), false, Segment::END_OF_CHUNK));
        ++counter;

        // ensure we signal this is the last Audio segment
        if(chunk.isLastSegment()) {
            segments.push_back(AudioSegment(emptyPayload, legacy_iso13818_1::PCR(), false, Segment::END_OF_STREAM));
            ++counter;
        }
        LOG_LOW("Generated " + porting::lexical_cast<porting::string>(counter) + " segments for : " + chunk.getIdentifyingString());
        // point our chunk at the segment list
        chunk.associateSegmentList<AudioSegment::LIST>(anonymousTypedSegmentList);
    } else {
        LOG_ERROR("Failed to generate segments as audio data is empty for chunk: " + chunk.getIdentifyingString());
    }
}


} //namespace legacy_abr

