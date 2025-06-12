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
#include "AbrCommon.h"
#include "Chunk.h"
#include "Segmenter.h"
#include "SoftwarePCR.h"

#include "DownloadableSegment.h"

namespace abr { namespace deliverer { namespace unpaced {

int segmentCount(const TsSegment::LIST &segments);

int segmentCount(const TsSegment::LIST &segments) {
    int count = 0;
    for(TsSegment::LIST::const_iterator it = segments.begin(); it != segments.end(); ++it) {
        ++count;
    }
    return count;
}

Segmenter::Segmenter(const iso13818_1::PCR &delayStart)
    : m_delayStart(delayStart) {
}

Segmenter::~Segmenter() {
}

void Segmenter::generateSegments(Chunk &chunk) {

    bool isVariableSizeCutter = false;
    DurationMs segmentDuration = 0;
    porting::shared_ptr<DownloadableSegment> ownerSegment(chunk.getDownloadableSegment());
    DownloadableSegment::DurationAccuracy durationAccuracy = ownerSegment->getSegmentDurationMs(segmentDuration);

    // I know :(.  But everything can't be a template.
    porting::shared_ptr<GroupedSegmentListBase> anonymousTypedSegmentList(new TsSegment::LIST);
    TsSegment::LIST &segments = *static_cast<TsSegment::LIST*>(anonymousTypedSegmentList.get());

    const iso13818_1::PCR segmentPts = ownerSegment->getSegmentReferencePtsAsPcr();

    DurationMs chunkDurationMs = 0;

    if(chunk.getChunkType() == Chunk::ASSET_CHANGE) {
        LOG_MESSAGE("Asset change: resetting cutter");
        m_cutter.reset();
        m_cutterType = CUTTER_TYPE_NONE;
    }

    // If, for whatever reason, we do not already have a segmenter (first chunk/flush) reset the ECM table Id.
    if (!m_cutter.get()) {
        m_lastEcmTableId.reset();
    }
    //The only type of segment parser that will reach this function is a TSSegmentParser (audio / WebVTT are diverted to
    //different ChunkSegmenter instances). The parser will already have looked at this chunk and will also be aware of
    //the type of ABR protocol in play. If for some reason a mistake is made and chunk is not a TS segment then just
    //pretend that the segment is unusable.
    if(chunk.isTsSegment()) {
        porting::shared_ptr<SegmentParserBase> segmentParser = ownerSegment->getSegmentParser();

        //Decision on use of particular segmenter is dependent upon protocol (specifically, is accurate duration info available
        //without using the PCR).
        //NDS ABR == PCR segmenter (duration is highly variable)
        //HLS + CA == PCR segmenter?
        //HLS + DRM == DURATION
        //This can be simplified by seeing if the duration is prescribed or observed (though observed is unlikely as it is
        //only observed once cut!) or if the PTS is not visible. In either case, the duration based segmenter must be used.
        //Thus, the PCR segmenter is only chosen if PTS is visible and the duration is, at best, an estimate.
        //If we get a weirdly constituted segment we may need to switch from duration based to PCR segmenter. This
        //could happen if we have a segment with low activity video (such as a TS-based radio service) where the I-frame
        //could take up around 50% of the segment - in this case the duration based segmenter will only deliver part of
        //the I-frame which will cause a STB to underflow. To combat this we will check the "lumpiness" of the segment,
        //and will switch to the PCR segmenter if we determine the chunk is lumpy.
        //
        if(ownerSegment->IsIFrame()) {
            if(m_cutterType != CUTTER_TYPE_IFRAME) {
                m_cutterType = CUTTER_TYPE_IFRAME;
                m_cutter.reset(new IFrameSegmenter(m_lastPcr));
            }
        } else {
            if(durationAccuracy >= DownloadableSegment::PrescribedDuration ||
               (!segmentPts.isValid() && chunk.isSegmentDownloaded())) {
                LOG_MESSAGE("Using duration-based segmenter");
                if(m_cutterType != CUTTER_TYPE_DURATION) {
                    m_cutterType = CUTTER_TYPE_DURATION;
                    m_cutter.reset(new RoughDurationBasedSegmenter(m_lastPcr));
                }
            } else {
                switch(m_cutterType.value()) {
                case CUTTER_TYPE_NONE:
                    LOG_MESSAGE("Forcing use of duration-based segmenter for bulk localised content");
                    m_cutterType = CUTTER_TYPE_DURATION;
                    m_cutter.reset(new RoughDurationBasedSegmenter(m_lastPcr));
                    break;
                case CUTTER_TYPE_DURATION:
                    LOG_WARNING("Criteria for duration-based segmenter not met but it was already selected");
                    break;
                default:
                    break;
                }
            }
        }

        isVariableSizeCutter = (m_cutterType == CUTTER_TYPE_PCR) || (m_cutterType == CUTTER_TYPE_PTS);

        //PCR cutter assumes this is a TS packet with no extra padding so check the length is reasonable (what about I-frames?)
        const bool packetLengthGood = (isVariableSizeCutter ? chunk.isPacketAligned() : true);
        //first determine if the chunk has data behind it or not (downloaded)
        if (chunk.isSegmentDownloaded() && packetLengthGood) {
            chunkDurationMs = m_cutter->cut(segments, chunk); //if the chunk has TS data, cut it up
            LOG_LOW("Chunk " + chunk.getIdentifyingString() + " split into " + porting::lexical_cast<porting::string>(segmentCount(segments)) + " segments");
            segments.labelBoundingSegments(); // then label the first and last segments in the list with chunk position flags
        } else {
            LOG_LOW("Can't generate segments for : " + chunk.getIdentifyingString());
        }
    }


    if (!segments.empty()) {
        m_lastPcr = segments.back().pcr;
        const TsSegment startOfChunk(Segment::START_OF_CHUNK, segments.front());
        segments.push_front(startOfChunk);

        if(isVariableSizeCutter) {
            ownerSegment->setSegmentDurationMs(chunkDurationMs, DownloadableSegment::ObservedDuration);
            const DurationMs chunkDurationTolerance = segmentDuration >> 2;
            if (chunkDurationMs < segmentDuration - chunkDurationTolerance) {
                LOG_MESSAGE(
                    "Midget chunk " +
                    chunk.getIdentifyingString() +
                    " contains approximately " +
                    porting::lexical_cast<porting::string>(chunkDurationMs) +
                    "ms of data.  Expected chunk duration is ~" +
                    porting::lexical_cast<porting::string>(segmentDuration) + "ms.");
            } else if (chunkDurationMs > segmentDuration + chunkDurationTolerance) {
                LOG_WARNING(
                    "Obese chunk " +
                    chunk.getIdentifyingString() +
                    " contains approximately " +
                    porting::lexical_cast<porting::string>(chunkDurationMs) +
                    "ms of data.  Expected chunk duration is ~" +
                    porting::lexical_cast<porting::string>(segmentDuration) + "ms.");
            } else {
                LOG_LOW(
                    "Chunk " +
                    chunk.getIdentifyingString() +
                    " contains approximately " +
                    porting::lexical_cast<porting::string>(chunkDurationMs) +
                    "ms of data");
            }
        }

        //Check if the caller has requested delay start to be handled
        //if delay start was specified, see if there was an ECM change. If there was, insert
        //a segment before the start of this chunk and set its time to that of the first segment
        //minus the delay start. Delay start is only applicable if requested by the host AND
        //the PTS of the segment is known.
        if(m_delayStart.isValid() && segmentPts.isValid()) {
            const unsigned char ecmTableId = chunk.getSegmentEcmTableId();

            // We only need to handle ECM switches or switch between clear and encrypted.
            if (ecmTableId || m_lastEcmTableId) {
                bool publishEcmSwitch = false;

                // Handle switch from previously presented clear content to encrypted content.
                if (m_clearContentSeen && ecmTableId && !m_lastEcmTableId) {
                    LOG_MILESTONE("Switch from clear to encrypted content detected in chunk " + chunk.getIdentifyingString());
                    publishEcmSwitch = true;
                // Log that we've found encrypted content in first chunk.  ECMs will be presented with start of content callback.
                } else if (!m_clearContentSeen && ecmTableId && !m_lastEcmTableId) {
                    LOG_MILESTONE("Encrypted content found in chunk " + chunk.getIdentifyingString());
                // Handle switch from encrypted to clear content.
                } else if (m_lastEcmTableId && !ecmTableId) {
                    LOG_MILESTONE("Switch from encrypted to clear content detected in chunk " + chunk.getIdentifyingString());
                // Handle ECM table id change between 2 chunks.
                } else if (ecmTableId && m_lastEcmTableId && ecmTableId != m_lastEcmTableId) {
                    LOG_MILESTONE(
                        "ECM switch from table id " +
                        porting::lexical_cast<porting::string>(m_lastEcmTableId) +
                        " to " +
                        porting::lexical_cast<porting::string>(ecmTableId) +
                        " in chunk " +
                        chunk.getIdentifyingString());
                   publishEcmSwitch = true;
                } else {
                    // MISRA requirement to terminate if-else-if with an unconditional else
                }

                if (publishEcmSwitch) {
                    // A change in table ID indicates that the ECM has changed so trigger delay start handling
                    const ABR_CHUNK_INFO &chunkInfo = chunk;
                    iso13818_1::PCR segmentTime = segments.front().pcr;
                    //adjust this timestamp by the delay start parameter
                    segmentTime -= m_delayStart;
                    if (chunkInfo._ecms && chunkInfo._ecmCount) {
                        const TsSegment ecmSwitch(
                            chunkInfo._ecms[0],
                            chunkInfo._ecmCount * iso13818_1::TS_PACKET_SIZE,
                            TsSegment::Timestamp(isVariableSizeCutter, segmentTime),
                            false,
                            false,
                            Segment::ECM_SWITCH);
                        segments.push_front(ecmSwitch);
                        LOG_LOW("Publishing ECM_SWITCH");
                    } else {
                        LOG_ERROR(
                            "ECM table id is " +
                            porting::lexical_cast<porting::string>(ecmTableId) +
                            " but no ECM's have been found in chunk " +
                            chunk.getIdentifyingString() +
                            ".  Don't expect telly!");
                    }
                }
            }

            // Store the ecm table id for comparison next time.
            m_lastEcmTableId = ecmTableId;

            // If we've just seen a clear content chunk then note that too.
            m_clearContentSeen |= !ecmTableId;
        }

        if(ownerSegment->IsIFrame()) {
            // Add a render trigger
            const TsSegment renderTrigger (Segment::RENDER_TRIGGER, segments.back());
            segments.push_back(renderTrigger);
        }

        if (chunk.isLastSegment() && chunk.isFirstSegment()) {
            // Chunk is First AND Last segment. Append END_OF_CHUNK followed by END_OF_STREAM
            const TsSegment endOfChunk (Segment::END_OF_CHUNK, segments.back());
            segments.push_back(endOfChunk);
            const TsSegment endOfStream (Segment::END_OF_STREAM, segments.back());
            segments.push_back(endOfStream);
        } else {
            const TsSegment endOfChunk(
                !chunk.isLastSegment() ? Segment::END_OF_CHUNK : Segment::END_OF_STREAM,
                segments.back());
            segments.push_back(endOfChunk);
        }

    } else {
        if (segments.empty()) {
            if (chunk.isSegmentAvailable()) {
                LOG_WARNING("No Segments were produced. Chunk is junk.");
            } else {
                LOG_WARNING("Chunk is empty");
            }
        }

        iso13818_1::PCR startTime(m_lastPcr), endTime;
        if (m_cutter.get()) { // If segment is not TS, m_cutter is not set
            m_cutter->deriveStartAndEndSegmentTimes(segmentDuration, startTime, endTime);
        }
        const TsSegment startOfChunk(0,
            0,
            TsSegment::Timestamp(isVariableSizeCutter, startTime),
            true,
            false,
            Segment::START_OF_CHUNK);
        segments.push_back(startOfChunk);

        const TsSegment endOfChunk(0,
            0,
            TsSegment::Timestamp(isVariableSizeCutter, endTime),
            true,
            false,
            !chunk.isLastSegment() ? Segment::END_OF_CHUNK : Segment::END_OF_STREAM);
        segments.push_back(endOfChunk);
        m_lastPcr = endTime;
    }

    if (chunk.isFirstSegment()) {
        TsSegment tuningSegment(Segment::STREAM_RETUNE, segments.front());
        tuningSegment.pcr.invalidate();
        segments.push_front(tuningSegment);
    }

    if(chunk.isBulkLocalised()) {
        // Update segment information with bulk localisation flag
        for(TsSegment::LIST::iterator it = segments.begin(); it != segments.end(); ++it) {
            it->dataIsBulkLocalised = true;
        }
    }

    LOG_LOW("Generated " + porting::lexical_cast<porting::string>(segmentCount(segments)) + " segments for : " + chunk.getIdentifyingString());
    //copy the last segment to ensure that it takes the same timestamp (it's not a reference)
    //this segment triggers the destruction of the underlying chunk

    chunk.associateSegmentList<TsSegment::LIST>(anonymousTypedSegmentList);
}

bool Segmenter::ingestSegments(porting::shared_ptr<Chunk> chunk, porting::shared_ptr<Chunk> previousChunk, TsSegment::LIST &outputSegments) {

    porting::shared_ptr<GroupedSegmentListBase> chunkSegments =
        chunk->releaseSegmentsList<TsSegment::LIST>(chunk, previousChunk, chunk->getDownloadableSegment()->isFirstSegmentAfterDiscontinuity(), chunk->getDownloadableSegment()->isFirstSegmentAfterInternalDiscontinuity());
    if(chunkSegments.get() != NULL) {
        TsSegment::LIST &segments = *static_cast<TsSegment::LIST*>(chunkSegments.get());

        if(chunk->getChunkType() != Chunk::SEGMENT_SUBTITLE && !outputSegments.empty()) {
            //first item in segments will probably overlap the contents of outputSegments if an
            //ECM change was detected
            const TsSegment &ecmChange = segments.front();
            if(ecmChange.type == Segment::ECM_SWITCH) {
                //find the point at which the two segment collections now overlap (the ECM change will lie
                //somewhere in the output collection) and insert it there
                bool ecmInserted = false;
                for(TsSegment::LIST::iterator n = outputSegments.begin(); n!=outputSegments.end() && !ecmInserted; ++n) {
                    if(n->pcr >= ecmChange.pcr) {
                        outputSegments.insert(n, ecmChange);
                        segments.pop_front();
                        ecmInserted = true;
                    }
                }
            }
        }
        outputSegments.moveAndAppend(segments);
    }

    return !outputSegments.empty() && outputSegments.back().type == Segment::END_OF_STREAM;
}

} // namespace unpaced
} // namespace deliverer
} // namespace abr // LCOV_EXCL_LINE
