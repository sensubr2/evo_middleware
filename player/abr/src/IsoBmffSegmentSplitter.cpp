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
 */

#include "IsoBmffSegmentParser.h"
#include "IsoBmffSegmentSplitter.h"
#include "DownloadableSegment.h"
#include "WebVTTSegment.h"

namespace abr {

void IsoBmffAudioSegmentSplitter::addContiguousBlocks(iso14496_12::AccessUnitSample &auSamp,
                                                      iso13818_1::TS_PAYLOAD_PORTIONS &data,
                                                      iso23001_7::CENC* cenc)
{
    auSamp.setCenc(cenc);
    iso14496_12::ScatterCursor auCursor(auSamp.getAuCursor());
    while (auCursor.getRemainingBytes() > 0) {
        /* Create ABR_DATA_PARTICLES for each continuous byte region that makes
         * up this AU.
         */
        iso14496_12::ScatterListEntry contigBlk =
            auCursor.getContiguousBlock();
        ABR_DATA_PARTICLE portion;
        portion._data = contigBlk.m_basePointer;
        /* No portion will ever exceed 4Gig */
        portion._dataLength = static_cast<uint32_t>(contigBlk.m_length);
        auCursor.move(contigBlk.m_length);
        data.push_back(portion);
    }
}

void IsoBmffAudioSegmentSplitter::generateSegments(Chunk &chunk) {
    using namespace deliverer::unpaced;
    LOG_MESSAGE("Generating audio segments for chunk " +
                chunk.getIdentifyingString());

    static const iso13818_1::TS_PAYLOAD_PORTIONS emptyPayload;

    porting::shared_ptr<GroupedSegmentListBase> anonymousTypedSegmentList(
                                     new AudioSegment::LIST);

    AudioSegment::LIST &segments = *static_cast<AudioSegment::LIST *>(
                                              anonymousTypedSegmentList.get());
    uint32_t segmentCount = 0;

    if (chunk.getChunkType() == Chunk::MISSING_AUDIO) {
        /* Do something smart with missing audio */
        DurationMs segmentDurationMs;
        chunk.getDownloadableSegment()->getSegmentDurationMs(segmentDurationMs);
        m_softPcr.notifyChunksLost(1, segmentDurationMs);
    } else {
        if (chunk.isFirstSegment()) {
            m_softPcr.reset();
        }
        IsoBmffSegmentParser *isoSegParser =
            reinterpret_cast<IsoBmffSegmentParser *>(chunk.getSegmentParser().get());
        iso14496_12::IsoBmffFragment &frag = isoSegParser->getFrag();

        porting::vector<iso14496_12::SampleEntry> sampleEntries;
        frag.getAvailableSamples(sampleEntries);

        iso14496_12::IsoBmffFragment::AuIterator fragAuIter = frag.begin();
        iso14496_12::IsoBmffFragment::AuIterator fragAuIterEnd = frag.end();

        /* Find out if the preprocess callback has been successfully used. If it has, the chunk
        * should be decrypted and we'll put multiple ABR_DATA_PARTICLES into an audio segment.
        * Otherwise a CENC structure will be used per ABR_DATA_PARTICLES and we'll put only one
        * ABR_DATA_PARTICLES in every audio segment.
        */
        bool preprocessCallbackUsed = false;
        if (chunk.getDownloadableSegment().get() &&
            chunk.getDownloadableSegment()->getPreprocessResult() == PREPROCESSING_SUCCESSFUL) {
            preprocessCallbackUsed = true;
        }

        // Set each sample entry with its CENC structure in order to adjust it later in handleIsoAu
        porting::vector<iso23001_7::CENC> vCenc;
        if (!preprocessCallbackUsed) {
            for (size_t i = 0; i < sampleEntries.size(); ++i) {
                porting::shared_ptr<iso23001_7::CENC> cenc = sampleEntries[i].sampleToCenc();
                vCenc.push_back(*cenc);
            }
        }

        int64_t baseDecodeTime = static_cast<int64_t>(frag.getBaseDecodeTime(MicroSecond));
#ifdef ABR_DISABLE_NON_TS_PTS_RESTAMPING
        iso13818_1::PCR pcr = iso13818_1::PCR().fromMicroseconds(baseDecodeTime);
#else
        iso13818_1::PCR pcr = m_softPcr.convertPCR(iso13818_1::PCR().fromMicroseconds(baseDecodeTime), iso13818_1::PCR().fromMilliseconds(500));
        m_softPcr.notifyChunksLost(1, static_cast<DurationMs>(frag.getFragmentDuration(MilliSecond)));
#endif
        iso13818_1::PCR pts = pcr;
        LOG_MESSAGE("Processing  chunk with pts " + porting::lexical_cast<porting::string>(pts.getBase()));

        if (fragAuIter.getCodec()->ShouldAddADTSHeader()) {
            /* Signal to the AU that for this finder-type we will need to
             * convert the NALs from length to start delimited format
             */
            fragAuIter.setCtl(iso14496_12::AccessUnitSample::PREPEND_ADTS_HEADER);
        }
        iso13818_1::PCR startPts = pts;
        iso13818_1::PCR remainingDuration =
            iso13818_1::PCR().fromMicroseconds(static_cast<int64_t>(frag.getFragmentDuration(MicroSecond)));
        iso13818_1::PCR endPts = startPts + remainingDuration;

        if (!isoSegParser->isAudioBatching()) { /* Assign one audio sample per segment pushed to the segment queue */

            iso23001_7::CENC* cenc = NULL;
            iso13818_1::TS_PAYLOAD_PORTIONS particles;
            size_t i = 0;

            for (; fragAuIter != fragAuIterEnd; ++fragAuIter, ++i) {
                iso13818_1::PCR sampleDuration = fragAuIter.duration.toPCR();

                if (!preprocessCallbackUsed && i < vCenc.size()) {
                    cenc = &vCenc[i];
                }

                addContiguousBlocks(fragAuIter, particles, cenc);
                AudioSegment s(particles, pts, false, Segment::NORMAL, cenc, 1);
                segments.push_back(s);
                ++segmentCount;
                pts += sampleDuration;
                particles.clear();
            }
        }
        else { /* Batch up a few audio samples into each segment pushed to the segment queue */

            iso13818_1::PCR batchTime = iso13818_1::PCR().fromMilliseconds(100);
            iso13818_1::PCR batchPts = (pts + batchTime);
            iso13818_1::PCR batchDuration = iso13818_1::PCR(0);

            iso13818_1::TS_PAYLOAD_PORTIONS segBatch;
            iso23001_7::CENC* cenc = NULL;

            size_t cencCount = 0;
            size_t i = 0;
            for (; fragAuIter != fragAuIterEnd; ++fragAuIter, ++i) {
                iso13818_1::PCR duration = fragAuIter.duration.toPCR();

                if (!preprocessCallbackUsed && i < vCenc.size()) {
                    cenc = &vCenc[i];
                }

                /* Save off the continuous regions of this AU into
                * ABR_DATA_PARTICLES
                */
                addContiguousBlocks(fragAuIter, segBatch, cenc);

                pts += duration;
                batchDuration += duration;

                if (batchPts <= pts) {
                    batchPts -= batchTime;
                    iso23001_7::CENC* firstCenc = (cenc != NULL) ? &vCenc[cencCount] : NULL;
                    unsigned int cencNumber = (firstCenc != NULL) ? static_cast<unsigned int>(i - cencCount + 1) : 0;
                    AudioSegment s(segBatch, batchPts, false, Segment::NORMAL, firstCenc, cencNumber);

                    cencCount = i + 1;
                    s.m_duration = static_cast<DurationMs>(batchDuration.toMilliseconds());
                    remainingDuration -= batchDuration;
                    segments.push_back(s);
                    ++segmentCount;

                    segBatch.clear();

                    batchPts = pts + batchTime;
                    batchDuration = iso13818_1::PCR(0);
                }
            }

            /* Make sure to push the last data into the segment list */
            if (!segBatch.empty()) {
                batchPts -= batchTime;

                if (!preprocessCallbackUsed) {
                    if (i < vCenc.size()) {
                        cenc = &vCenc[i];
                    } else {
                        i = vCenc.size() - 1;
                    }
                }
                iso23001_7::CENC* firstCenc = (cenc != NULL) ? &vCenc[cencCount] : NULL;
                unsigned int cencNumber = (firstCenc != NULL) ? static_cast<unsigned int>(i - cencCount + 1) : 0;

                AudioSegment s(segBatch, batchPts, false, Segment::NORMAL, firstCenc, cencNumber);
                s.m_duration = static_cast<DurationMs>(remainingDuration.toMilliseconds());
                segments.push_back(s);
                ++segmentCount;
            }
        }

        segments.labelBoundingSegments();
        /* Bookend the audio output stream with empty START_OF_CHUNK and
         * END_OF_CHUNK segments.
         */
        segments.push_front(AudioSegment(emptyPayload, startPts, true, Segment::START_OF_CHUNK));
        segments.push_back(AudioSegment(emptyPayload, endPts, false, Segment::END_OF_CHUNK));
    }

    if (segments.empty()) {
        LOG_ERROR("Failed to generate segments as audio data is empty "
                  "for chunk: " + chunk.getIdentifyingString());
    } else {
        /* Ensure we signal this is the last Audio segment */
        if (chunk.isLastSegment()) {
            segments.push_back(AudioSegment(emptyPayload, iso13818_1::PCR(),
                                            false, Segment::END_OF_STREAM));
        }

        LOG_LOW("Generated " +
                porting::lexical_cast<porting::string>(segmentCount) +
                " segments for : " + chunk.getIdentifyingString());

        /* point our chunk at the segment list */
        chunk.associateSegmentList<AudioSegment::LIST>(anonymousTypedSegmentList);
    }
}

void IsoBmffSubtitleSegmentSplitter::addContiguousBlocks(
    iso14496_12::AccessUnitSample &auSamp,
    iso13818_1::TS_PAYLOAD_PORTIONS &data)
{
    iso14496_12::ScatterCursor auCursor(auSamp.getAuCursor());
    while (auCursor.getRemainingBytes() > 0) {
        /* Create ABR_DATA_PARTICLES for each continuous byte region that makes
        * up this AU.
        */
        iso14496_12::ScatterListEntry contigBlk =
            auCursor.getContiguousBlock();
        ABR_DATA_PARTICLE portion;
        portion._data = contigBlk.m_basePointer;
        /* No portion will ever exceed 4Gig */
        portion._dataLength = static_cast<uint32_t>(contigBlk.m_length);
        auCursor.move(contigBlk.m_length);
        data.push_back(portion);
    }
}

void IsoBmffSubtitleSegmentSplitter::generateSegments(Chunk &chunk) {
    using namespace deliverer::unpaced;
    LOG_MESSAGE("Generating subtitle segments for chunk " + chunk.getIdentifyingString());

    static const iso13818_1::TS_PAYLOAD_PORTIONS emptyPayload;

    porting::shared_ptr<GroupedSegmentListBase> anonymousTypedSegmentList(
        new WebVTTSegment::LIST);

    WebVTTSegment::LIST &segments = *static_cast<WebVTTSegment::LIST *>(
            anonymousTypedSegmentList.get());
    uint32_t batchCount = 0;

    if (chunk.getChunkType() != Chunk::SEGMENT_SUBTITLE) {
        DurationMs segmentDurationMs;
        chunk.getDownloadableSegment()->getSegmentDurationMs(segmentDurationMs);
        m_softPcr.notifyChunksLost(1, segmentDurationMs);
    } else {
        //If it is first segment or first segment post seek, reset softPCR.
        if ((chunk.isFirstSegment())||(chunk.getDownloadableSegment()->isFirstSegmentAfterInternalDiscontinuity())) {
            m_softPcr.reset();
        }
        IsoBmffSegmentParser *isoSegParser =
            reinterpret_cast<IsoBmffSegmentParser *>(chunk.getSegmentParser().get());
        iso14496_12::IsoBmffFragment &frag = isoSegParser->getFrag();

        int64_t baseDecodeTime = static_cast<int64_t>(frag.getBaseDecodeTime(MicroSecond));
#ifdef ABR_DISABLE_NON_TS_PTS_RESTAMPING
        iso13818_1::PCR pcr =iso13818_1::PCR().fromMicroseconds(baseDecodeTime);
#else
        iso13818_1::PCR pcr = m_softPcr.convertPCR(iso13818_1::PCR().fromMicroseconds(baseDecodeTime), iso13818_1::PCR().fromMilliseconds(500));
        m_softPcr.notifyChunksLost(1, static_cast<DurationMs>(frag.getFragmentDuration(MilliSecond)));
#endif
        iso13818_1::PCR pts = pcr;

        LOG_MESSAGE("Processing  chunk with pts " + porting::lexical_cast<porting::string>(pts.getBase()));

        iso13818_1::PCR startPts = pts;
        iso13818_1::PCR remainingDuration =
            iso13818_1::PCR().fromMicroseconds(static_cast<int64_t>(frag.getFragmentDuration(MicroSecond)));
        iso13818_1::PCR endPts = startPts + remainingDuration;

        segments.push_back(WebVTTSegment(startPts, true, Segment::WEBVTT_TIMEREF));
        ++batchCount;

        ScatterCursor mdatSC = frag.getFirstBoxWithName<iso14496_12::Mdat>("mdat")->getCursor(8);
        ScatterCursor segment = chunk.getDownloadableSegment()->getSegmentCursor();
        uint64_t mdatStart = segment.getOffsetOf(mdatSC);
        chunk.getDownloadableSegment()->trimSegmentData((unsigned int)mdatStart, 0);

        segments.labelBoundingSegments();
        segments.push_front(WebVTTSegment(startPts, true, Segment::START_OF_CHUNK));
        segments.push_back(WebVTTSegment(endPts, false, Segment::END_OF_CHUNK));
    }

    if (segments.empty()) {
        LOG_ERROR("Failed to generate segments as subtitle data is empty "
                  "for chunk: " + chunk.getIdentifyingString());
    } else {
        if (chunk.isLastSegment()) {
            segments.push_back(WebVTTSegment(iso13818_1::PCR(),
                                            false, Segment::END_OF_STREAM));
        }

        LOG_LOW("Generated " +
                porting::lexical_cast<porting::string>(batchCount) +
                " segments for : " + chunk.getIdentifyingString());

        /* point our chunk at the segment list */
        chunk.associateSegmentList<WebVTTSegment::LIST>(anonymousTypedSegmentList);
    }
}

} //namespace abr // LCOV_EXCL_LINE
