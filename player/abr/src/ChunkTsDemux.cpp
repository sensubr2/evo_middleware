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
#include "ChunkTsDemux.h"
#include "ForEachCircularBufferEntry.h"
#include "Chunk.h"
#include "TSSegmentParser.h"
#include "DownloadableSegment.h"

namespace abr {

namespace deliverer {

namespace demux {

ChunkTsDemux::ChunkTsDemux(const iso13818_1::PCR &delayStart, const bool unpacedDelivererIsUsed)
{
    setDemuxType(CHUNK_AU_DEMUX); // this will initialise SimpleDemux object

#ifdef NO_ISOBMFF_AUDIO_INPUT
    initIsoSilenceSample();
#endif
}

bool ChunkTsDemux::hasCompleteVideoAccessUnit() {
    bool hasVideoAccessUnit;
    if (m_demuxType == CHUNK_AU_DEMUX) {
        hasVideoAccessUnit = m_h264PictureFinder.hasCompleteAccessUnit();
    } else {
        hasVideoAccessUnit = m_simpleVideoFinder->hasCompleteAccessUnit();
    }
    return hasVideoAccessUnit;
}

void ChunkTsDemux::checkPreviousChunkVideoEnded(AccessUnitSegment::LIST &segments, AccessUnitSegment &au) {
    if (m_previousChunksVideo){
        // this audio is paired with video from the previous chunk.
        if(m_remainingVideoFrames > 0){
            // decrement remaining frames
            --m_remainingVideoFrames;
            au.setThisSegmentRequiresPreviousChunk();
        } else {
            // finished with old video, set previous chunks video to false, and create an end the start marker.
            m_previousChunksVideo = false;
            if(!segments.empty()) {
                const AccessUnitSegment endOfChunk(AccessUnitSegment::END_OF_CHUNK, segments.back(), AccessUnitSegment::NEED_PREVIOUS_CHUNK);
                segments.push_back(endOfChunk);
                const AccessUnitSegment startOfChunk(AccessUnitSegment::START_OF_CHUNK, segments.back(), AccessUnitSegment::STORE_THIS_CHUNK);
                segments.push_back(startOfChunk);
            }
            else
            {
                m_addStartEndmarkers = true;
            }
        }
    }
}

void ChunkTsDemux::generateSegments(Chunk &chunk) {
    LOG_MESSAGE("Generating Segments for chunk " + chunk.getIdentifyingString());
    porting::shared_ptr<GroupedSegmentListBase> anonymousTypedSegmentList(new AccessUnitSegment::LIST);
    AccessUnitSegment::LIST &segments = *static_cast<AccessUnitSegment::LIST*>(anonymousTypedSegmentList.get());

    if (chunk.isTsSegment()) {
        processTsSegment(chunk, segments);
    } else {
        processIsoSegment(chunk, segments);
    }

    chunk.associateSegmentList<AccessUnitSegment::LIST>(anonymousTypedSegmentList);
}


void ChunkTsDemux::processTsSegment(Chunk &chunk, AccessUnitSegment::LIST &segments)
{
    if(chunk.isSegmentAvailable()) {
        if (chunk.isFirstSegment()) {
            if (m_demuxType == CHUNK_AU_DEMUX) {
                m_h264PictureFinder.clear();
            } else {
                m_simpleVideoFinder->clear();
            }
            m_remainingVideoFrames = 0;
            m_previousChunksVideo = false;
        }
        abr::forEachCircularBufferEntry(chunk.getSegmentBuffer(), *this);
        m_demux->flush();

        if (hasCompleteVideoAccessUnit() &&
            (chunk.isFirstSegment() || m_discardAudio)) {
            // If we are not following on from a previous usable chunk, set a new start point to sync on.
            if (m_demuxType == CHUNK_AU_DEMUX) {
                m_videoStartPoint = m_h264PictureFinder.peek()->m_pts;
            } else {
                m_videoStartPoint = m_simpleVideoFinder->peek()->m_pts;
            }
            m_discardAudio = false;
        }

        bool socMarkerStatus = false;

        if(chunk.getDownloadableSegment()->IsIFrame()) {
            // don't want any audio data
            m_discardAudio = true;

            porting::auto_ptr<iso13818_1::PES> audioFrame(new iso13818_1::PES);
            audioFrame->m_expectedPesLength = 0;
            audioFrame->m_pcr = m_videoStartPoint;
            audioFrame->m_pts = m_videoStartPoint;

            AccessUnitSegment au(m_videoStartPoint, AccessUnitSegment::NORMAL, AccessUnitSegment::STORE_THIS_CHUNK);
            if (m_demuxType == CHUNK_AU_DEMUX) {
                au.m_demuxed->m_sounds.push_back(*audioFrame);

                while (m_h264PictureFinder.hasCompleteAccessUnit()) {
                    porting::auto_ptr<iso14996_10::PICTURE> videoFrame(m_h264PictureFinder.getLastAccessUnit());
                    checkPreviousChunkVideoEnded(segments, au);
                    au.m_demuxed->m_pictures.push_back(*videoFrame);
                }
                m_h264PictureFinder.clear();
            } else {
                au.m_demuxed->m_pes.push_back(*audioFrame);

                while (m_simpleVideoFinder->hasCompleteAccessUnit()) {
                    porting::auto_ptr<iso13818_1::PES> videoPES(m_simpleVideoFinder->getLastAccessUnit());
                    checkPreviousChunkVideoEnded(segments, au);
                    au.m_demuxed->m_pes.push_back(*videoPES);
                }
                m_simpleVideoFinder->clear();
            }
            segments.push_back(au);


            while(m_audioFinder->hasCompleteAccessUnit()) {
                porting::auto_ptr<iso13818_1::PES> a(m_audioFinder->getLastAccessUnit());
                LOG_MESSAGE("Discarding Audio frame in I-Frame stream");
            }

        } else {
            bool intermediateSOC_MarkerStatus = false;
            // Audio is used for pacing, so only segment if we have audio.
            while(m_audioFinder->hasCompleteAccessUnit()) {
                if((m_remainingVideoFrames > 0) && (m_demuxType != CHUNK_AU_DEMUX)) {
                    intermediateSOC_MarkerStatus = true;
                    socMarkerStatus = true;
                    AccessUnitSegment au(iso13818_1::PCR(0xFFFFFFFFFFFFFFFFULL), AccessUnitSegment::NORMAL, AccessUnitSegment::STORE_THIS_CHUNK);
                    au.m_videoOnly = true;
                    if(m_simpleVideoFinder->hasCompleteAccessUnit()) {
                        porting::auto_ptr<iso13818_1::PES> videoPES(m_simpleVideoFinder->getLastAccessUnit());
                        au.pcr = videoPES->m_pcr;
                        checkPreviousChunkVideoEnded(segments, au);
                        au.m_demuxed->m_pes.push_back(*videoPES);
                    }

                    while (m_simpleVideoFinder->hasCompleteAccessUnit() &&
                          ((m_remainingVideoFrames > 0) )){
                        porting::auto_ptr<iso13818_1::PES> videoPES(m_simpleVideoFinder->getLastAccessUnit());
                        checkPreviousChunkVideoEnded(segments, au);
                        au.m_demuxed->m_pes.push_back(*videoPES);
                    }

                    segments.push_back(au);
                    segments.labelSegment(segments.back(), ABR_STREAM_INFO_AT_END_OF_CHUNK);
                }

                porting::auto_ptr<iso13818_1::PES> audioFrame(m_audioFinder->getLastAccessUnit());
                //discard all audio frames up to the first video frame
                if(!m_videoStartPoint.isValid() || m_videoStartPoint <= audioFrame->m_pts) {
                    m_videoStartPoint.invalidate();

                    //create a segment for each audio frame on the basis that it has stringent
                    //timing requirements and the video does not (reasonable given that the PTS
                    //for video will be out of order and not suitable for reconstructing a clock).
                    AccessUnitSegment au(audioFrame->m_pts, AccessUnitSegment::NORMAL, AccessUnitSegment::STORE_THIS_CHUNK);
                    if(intermediateSOC_MarkerStatus) {
                        segments.labelSegment(au, ABR_STREAM_INFO_AT_START_OF_CHUNK);
                        intermediateSOC_MarkerStatus = false;
                    }

                    if (m_demuxType == CHUNK_AU_DEMUX) {
                        au.m_demuxed->m_sounds.push_back(*audioFrame);

                        // NOTE: For smooth delivery this condition is dependant on no B frames being present in stream.
                        while (m_h264PictureFinder.hasCompleteAccessUnit() &&
                              (m_h264PictureFinder.peek()->m_pts <= au.pcr)) {
                                porting::auto_ptr<iso14996_10::PICTURE> videoFrame(m_h264PictureFinder.getLastAccessUnit());
                                checkPreviousChunkVideoEnded(segments, au);
                                au.m_demuxed->m_pictures.push_back(*videoFrame);
                        }
                    } else {
                        au.m_demuxed->m_pes.push_back(*audioFrame);
                        while (m_simpleVideoFinder->hasCompleteAccessUnit() &&
                              (m_simpleVideoFinder->peek()->m_pts <= au.pcr)) {
                                porting::auto_ptr<iso13818_1::PES> videoPES(m_simpleVideoFinder->getLastAccessUnit());
                                checkPreviousChunkVideoEnded(segments, au);
                                au.m_demuxed->m_pes.push_back(*videoPES);
                        }

                    }
                    segments.push_back(au);
                } else {
                    LOG_MESSAGE("Discarding Audio frame");
                }
            }
        }

        //After using all audio from this chunk, Note how much video we have left for use with the next chunk, so we can place a dependancy.
        if (m_demuxType == CHUNK_AU_DEMUX) {
            m_remainingVideoFrames = m_h264PictureFinder.size();
        } else {
            m_remainingVideoFrames = m_simpleVideoFinder->size();
        }

        if (m_remainingVideoFrames != 0) {
            m_previousChunksVideo = true;
        }
        if(!segments.empty()) {
            if(!socMarkerStatus && (m_demuxType != CHUNK_AU_DEMUX)) {
                segments.labelBoundingSegments(); // label the first and last segments in the list with chunk position flags
                if(m_remainingVideoFrames > 0) {
                    segments.back().m_remainingVideoFramesStatus = true;
                }
            } else if (m_demuxType != CHUNK_AU_DEMUX){
                if(m_remainingVideoFrames == 0) {
                    if(segments.front().m_videoOnly) {
                        segments.labelSegment(segments.back(), ABR_STREAM_INFO_AT_END_OF_CHUNK);
                    } else {
                        segments.labelBoundingSegments(); // label the first and last segments in the list with chunk position flags
                    }
                } else {
                    segments.labelSegment(segments.back(), ABR_STREAM_INFO_AT_END_OF_CHUNK);
                    segments.back().m_remainingVideoFramesStatus = true;
                }
                socMarkerStatus = false;
            } else {
                segments.labelBoundingSegments(); // label the first and last segments in the list with chunk position flags
            }
        } else {
            LOG_WARNING("No segments generated after demultiplexing ");
        }
    } else {
        m_discardAudio = true;
        if (m_demuxType == CHUNK_AU_DEMUX) {
            LOG_MESSAGE("Throwing away " + porting::lexical_cast<porting::string>(m_h264PictureFinder.size()) + " video frames from previous chunk due to a missing chunk");
            m_h264PictureFinder.clear();
        } else {
            LOG_MESSAGE("Throwing away " + porting::lexical_cast<porting::string>(m_simpleVideoFinder->size()) + " video PES packets from previous chunk due to a missing chunk");
            m_simpleVideoFinder->clear();
        }
    }

    DurationMs segmentDuration = 0;
    DownloadableSegment::DurationAccuracy durationAccuracy = chunk.getDownloadableSegment()->getSegmentDurationMs(segmentDuration);

    if (!segments.empty()) {
        //If the video has a pts earlier than the one the segment was created with, use this.
        setLowestTick(segments.front());
        if(chunk.getDownloadableSegment()->IsIFrame()) {
            //if the first chunk after a reset is missing, default to a zero pcr to start.
            if(!m_demux->m_deliveryTime.isValid()) {
                m_demux->m_deliveryTime = iso13818_1::PCR().fromMilliseconds(0);
            }

            const AccessUnitSegment startOfChunk(AccessUnitSegment::START_OF_CHUNK, segments.front(), AccessUnitSegment::STORE_THIS_CHUNK);
            segments.push_front(startOfChunk);
            // increment time before adding end of segment n, and start of segment n+1
            m_demux->m_deliveryTime += iso13818_1::PCR().fromMilliseconds(segmentDuration);
            const AccessUnitSegment endOfChunk(m_demux->m_deliveryTime, AccessUnitSegment::END_OF_CHUNK, AccessUnitSegment::STORE_THIS_CHUNK);
            segments.push_back(endOfChunk);
        } else {
            const DurationMs observedDuration = static_cast<DurationMs>((segments.back().pcr - segments.front().pcr).toMilliseconds());
            if(durationAccuracy <= DownloadableSegment::EstimatedDuration) {
                chunk.getDownloadableSegment()->setSegmentDurationMs(observedDuration, DownloadableSegment::ObservedDuration);
            }
            if(chunk.isFirstSegment()) {
                const AccessUnitSegment startOfChunk(AccessUnitSegment::START_OF_CHUNK, segments.front(), AccessUnitSegment::STORE_THIS_CHUNK);
                segments.push_front(startOfChunk);
            }
            if((m_demuxType == CHUNK_PES_DEMUX) && ((m_remainingVideoFrames == 0) || m_addStartEndmarkers)) {
                m_addStartEndmarkers = false;
                LOG_MESSAGE("Adding Start and End Chunk notification");
                if(!chunk.isFirstSegment()) {
                    const AccessUnitSegment startOfChunk(AccessUnitSegment::START_OF_CHUNK, segments.front(), AccessUnitSegment::STORE_THIS_CHUNK);
                    segments.push_front(startOfChunk);
                }
                const AccessUnitSegment endOfChunk(AccessUnitSegment::END_OF_CHUNK, segments.back(), AccessUnitSegment::STORE_THIS_CHUNK);
                segments.push_back(endOfChunk);
            }
            if(chunk.isLastSegment() && (m_remainingVideoFrames != 0)) {
                const AccessUnitSegment endOfChunk(AccessUnitSegment::END_OF_CHUNK, segments.back(), AccessUnitSegment::STORE_THIS_CHUNK);
                segments.push_back(endOfChunk);
            }
        }
    } else {
        // else why is there nothing demultiplexed?!
        if(hasCompleteVideoAccessUnit()) {
            LOG_WARNING("No segments generated for demultiplexing but there is video being discarded!!!");
            if (m_demuxType == CHUNK_AU_DEMUX) {
                while(m_h264PictureFinder.hasCompleteAccessUnit()) {
                    porting::auto_ptr<iso14996_10::PICTURE> v(m_h264PictureFinder.getLastAccessUnit());
                }
            } else {
                while(m_simpleVideoFinder->hasCompleteAccessUnit()) {
                    porting::auto_ptr<iso13818_1::PES> v(m_simpleVideoFinder->getLastAccessUnit());
                }
            }
        } else {
            LOG_WARNING("No segments generated for demultiplexing");
        }

        //if the first chunk after a reset is missing, default to a zero pcr to start.
        if(!m_demux->m_deliveryTime.isValid()) {
            m_demux->m_deliveryTime = iso13818_1::PCR().fromMilliseconds(0);
        }
        // increment time before adding end of segment n, and start of segment n+1
        m_demux->m_deliveryTime += iso13818_1::PCR().fromMilliseconds(segmentDuration);
        const AccessUnitSegment endOfChunk(m_demux->m_deliveryTime, AccessUnitSegment::END_OF_CHUNK, AccessUnitSegment::STORE_THIS_CHUNK);
        segments.push_back(endOfChunk);

        const AccessUnitSegment startOfChunk(m_demux->m_deliveryTime, AccessUnitSegment::START_OF_CHUNK, AccessUnitSegment::STORE_THIS_CHUNK);
        segments.push_back(startOfChunk);
    }
}


void ChunkTsDemux::setDemuxType(CHUNK_DEMUX_TYPE demuxType)
{
    m_demuxType = demuxType;

    if (demuxType == CHUNK_PES_DEMUX) {
        m_simpleVideoFinder.reset(new iso13818_1::PesFinder);
        m_simpleAudioFinder.reset(new iso13818_1::PesFinder);
        m_audioFinder = m_simpleAudioFinder.get();
        m_demux.reset(new iso13818_1::SimpleTsDemux(m_simpleVideoFinder.get(), m_simpleAudioFinder.get()));
    } else {
        m_audioFinder = static_cast<iso13818_1::PesFinder*>(&m_pesFinder);
        m_demux.reset(new iso13818_1::SimpleTsDemux(&m_h264PictureFinder, &m_pesFinder));
    }
}

bool ChunkTsDemux::usesSoftwareDemux() {
    return true;
}

void ChunkTsDemux::operator() (const iso13818_1::TSPacket &pkt)
{
    (*m_demux)(pkt);
}

bool ChunkTsDemux::ingestSegments(const porting::shared_ptr<Chunk> &chunk, const porting::shared_ptr<Chunk> &previousChunk, AccessUnitSegment::LIST &outputSegments) {

    porting::shared_ptr<GroupedSegmentListBase> chunkSegments =
        chunk->releaseSegmentsList<AccessUnitSegment::LIST>(chunk, previousChunk, chunk->getDownloadableSegment()->isFirstSegmentAfterDiscontinuity(), chunk->getDownloadableSegment()->isFirstSegmentAfterInternalDiscontinuity());

    if(chunkSegments.get() != NULL) {
        AccessUnitSegment::LIST &segments = *static_cast<AccessUnitSegment::LIST*>(chunkSegments.get());
        outputSegments.moveAndAppend(segments);
    }

    return false;
}


void ChunkTsDemux::setLowestTick(AccessUnitSegment &segment) {

    /*  If the first segment has video frames, determine whether audio or video has the lowest PTS, and use that for segments pcr. */
    using abr::porting::min;

    segment.pcr =
        !segment.m_demuxed->m_pictures.empty() &&
        segment.m_demuxed->m_pictures.front().m_pts.isValid() ?
        min<iso13818_1::PCR>(segment.pcr, segment.m_demuxed->m_pictures.front().m_pts) :
        segment.pcr;
}

void ChunkTsDemux::processIsoSegment(Chunk &chunk, AccessUnitSegment::LIST &segments)
{
    Chunk::ChunkType chunkType = chunk.getChunkType();
    if ((chunkType == Chunk::MISSING_VIDEO) || (chunkType == Chunk::MISSING_AUDIO)) {
        /* Do something smart with a MISSING chunk */
        DurationMs segmentDurationMs;
        chunk.getDownloadableSegment()->getSegmentDurationMs(segmentDurationMs);
        m_softPcr.notifyChunksLost(1, segmentDurationMs);

    } else if(chunk.isSegmentAvailable()) {
        if (chunk.isFirstSegment()) {
            /* Zap the stream fifos just in case there's been previous content */
            if (m_demuxType == CHUNK_AU_DEMUX) {
                m_h264PictureFinder.clear();
            } else {
                m_simpleVideoFinder->clear();
            }
            m_softPcr.reset();
        }

        iso14496_12::IsoBmffSegmentParser *isoSegParser =
            static_cast<IsoBmffSegmentParser *>(chunk.getSegmentParser().get());
        iso14496_12::IsoBmffFragment &frag = isoSegParser->getFrag();

        if (ABR_STREAM_VIDEO == frag.getFragmentType()) {
            porting::vector<iso14496_12::SampleEntry> sampleEntries;
            frag.getAvailableSamples(sampleEntries);

            iso14496_12::IsoBmffFragment::AuIterator fragAuIter = frag.begin();
            iso14496_12::IsoBmffFragment::AuIterator fragAuIterEnd = frag.end();

            // Set each sample entry with its CENC structure in order to adjust it later in handleIsoAu
            porting::vector<porting::shared_ptr<iso23001_7::CENC> > vCenc;
            if (chunk.getDownloadableSegment().get() &&
                chunk.getDownloadableSegment()->getPreprocessResult() != PREPROCESSING_SUCCESSFUL) {

                for (size_t i = 0; i < sampleEntries.size(); ++i) {
                    porting::shared_ptr<iso23001_7::CENC> cenc = sampleEntries[i].sampleToCenc();
                    vCenc.push_back(cenc);
                }
            }

            iso13818_1::PCR pts = iso13818_1::PCR();
            iso13818_1::PCR pcr = pts;
            int64_t baseDecodeTime =
                static_cast<int64_t>(frag.getBaseDecodeTime(MicroSecond));
            if (chunk.getChunkType() != Chunk::VIDEO_IFRAME) {
#ifdef ABR_DISABLE_NON_TS_PTS_RESTAMPING
                pcr = iso13818_1::PCR().fromMicroseconds(baseDecodeTime);
#else
                pcr = m_softPcr.convertPCR(iso13818_1::PCR().fromMicroseconds(baseDecodeTime), iso13818_1::PCR().fromMilliseconds(500));
#endif
                pts = pcr;
                LOG_LOW("Processing non VIDEO_IFRAME chunk with pts " + porting::lexical_cast<porting::string>(pts.getBase()));
            } else {
                // In trick modes big discontinuities will happen all the time, trust it!
                pts = iso13818_1::PCR().fromMicroseconds(baseDecodeTime + chunk.getDurationUntilFrameMs() * 1000);
                LOG_LOW("Processing VIDEO_IFRAME chunk with pts " + porting::lexical_cast<porting::string>(pts.getBase()));
            }
#ifndef ABR_DISABLE_NON_TS_PTS_RESTAMPING
            m_softPcr.notifyChunksLost(1, static_cast<DurationMs>(frag.getFragmentDuration(MilliSecond)));
#endif
            iso13818_1::Decoder *decoder;
            decoder = &m_h264PictureFinder;
            if (m_demuxType != CHUNK_AU_DEMUX) {
                decoder = m_simpleVideoFinder.get();
                /* Signal to the AU that for this finder-type we will need to
                 * convert the NALs from length to start delimited format
                 */
                fragAuIter.setCtl(iso14496_12::AccessUnitSample::START_CODE_DELIMIT);
            }

            /* Signal to the AU that we need to inject any available parameter
             * set NALs.
             * NOTE that this is a one-shot which will clear when the AU
             *      iterator increments/decriments.
             */
            fragAuIter.setCtl(iso14496_12::AccessUnitSample::INJECT_PARAMETER_SET);

            iso13818_1::PCR duration;
            iso13818_1::PCR cto;
            if (chunk.getChunkType() != Chunk::VIDEO_IFRAME) {
                for (size_t i = 0; fragAuIter != fragAuIterEnd; ++fragAuIter, ++i) {
                    duration = fragAuIter.duration.toPCR();
                    cto = fragAuIter.cto.toPCR();

                    porting::shared_ptr<iso23001_7::CENC> cenc;
                    if (i < vCenc.size()) {
                        cenc = vCenc[i];
                    }
                    decoder->handleIsoAu(fragAuIter, chunk, pcr, pts + cto, cenc);
                    pcr += duration;
                    pts += duration;
                }
            } else {
                // build from the chunks buffer
                /// @todo test cenc in this case
                porting::shared_ptr<iso23001_7::CENC> cenc;
                if (!vCenc.empty()) {
                    cenc = vCenc[chunk.getEntryNum()];
                }
                decoder->handleIsoAu(fragAuIter, chunk, pcr, pts, cenc);

            }

            /* Make sure to push the last AU through the pipeline. All the AU's
             * in the fragment are self-contained so this should/will push the
             * last one into the decoder FIFO.
             */
            decoder->flush();

            /* The landscape of "segmenter" functionality in the ABR-Client is
             * currently in-flux.  The addition of alternate-audio streams has
             * prompted a rethink of how chunk segmentation is handled.  In the
             * future, segmentation functionality will be linked to the segment
             * type and not provisioned as it is currently.  When this change
             * happens, there will be indepent encapsulators for video, audio,
             * and subtitles.
             *
             * The functionality in this path is specifically aimed at providing
             * a VIDEO-ONLY output stream which will be suitable for the
             * ultimate changeover.
             */

            /* Extract the video segments, batching them up into single "au"
             * entries on/about a 50mSec sequence.
             */
            iso13818_1::PCR batchPcr;
            // Create an empty PES entry - see "empty audio" comments below
            ABR_DATA_PARTICLE emptyParticle;
            emptyParticle._data = NULL;
            emptyParticle._dataLength = 0;
            iso13818_1::PES emptyPes;
            emptyPes.m_expectedPesLength = 0;
            emptyPes.m_data.push_back(emptyParticle);

            if (m_demuxType == CHUNK_AU_DEMUX) {
                while (m_h264PictureFinder.hasCompleteAccessUnit()) {
                    batchPcr = m_h264PictureFinder.peek()->m_pcr;

                    AccessUnitSegment au(batchPcr);

                    /* Add an empty audio PES entry for each au, this will keep
                     * the downstream/deliverer code happy
                     */
                    emptyPes.m_pts = batchPcr;
                    emptyPes.m_pcr = batchPcr;
                    au.m_demuxed->m_sounds.push_back(emptyPes);

                    batchPcr += iso13818_1::PCR().fromMilliseconds(100);
                    while (m_h264PictureFinder.hasCompleteAccessUnit() &&
                           (batchPcr >= m_h264PictureFinder.peek()->m_pcr)) {
                        porting::auto_ptr<iso14996_10::PICTURE>
                            videoFrame(m_h264PictureFinder.getLastAccessUnit());

                        au.m_demuxed->m_pictures.push_back(*videoFrame);
                    }

                    segments.push_back(au);
                }
            } else { // CHUNK_PES_DEMUX

                while (m_simpleVideoFinder->hasCompleteAccessUnit()) {
                    batchPcr = m_simpleVideoFinder->peek()->m_pcr;

                    AccessUnitSegment au(batchPcr);

                    /* Add an empty audio PES entry for each au, this will keep
                     * the downstream/deliverer code happy
                     */
                    emptyPes.m_pts = batchPcr;
                    emptyPes.m_pcr = batchPcr;
                    au.m_demuxed->m_pes.push_back(emptyPes);

                    batchPcr += iso13818_1::PCR().fromMilliseconds(100);
                    while (m_simpleVideoFinder->hasCompleteAccessUnit() &&
                           (batchPcr >= m_simpleVideoFinder->peek()->m_pcr)) {
                        porting::auto_ptr<iso13818_1::PES>
                            videoPES(m_simpleVideoFinder->getLastAccessUnit());
                        au.m_demuxed->m_pes.push_back(*videoPES);
                    }

                    segments.push_back(au);
                }
            }
        }
        segments.labelBoundingSegments(); // label the first and last segments in the list with chunk position flags

        if (!segments.empty()) {
            // Did we generate data? If so, than perform cleanup bookkeeping.
            if (chunk.getChunkType() != Chunk::VIDEO_IFRAME) {
                // this shouldnt be done in trick mode as we will probably only have downloaded part of the content
                DurationMs segmentDuration =
                    static_cast<DurationMs>(frag.getFragmentDuration(MilliSecond));
                chunk.getDownloadableSegment()->setSegmentDurationMs(segmentDuration, DownloadableSegment::ObservedDuration);
            }

            // If the video has a pts earlier than the one the segment was created with, use this.
            setLowestTick(segments.front());

            // Bookend the outbound segments with start and end markers.
            {
                const AccessUnitSegment startOfChunk(AccessUnitSegment::START_OF_CHUNK, segments.front());
                segments.push_front(startOfChunk);
                if( chunk.getChunkType() == Chunk::VIDEO_IFRAME) {
                    const AccessUnitSegment renderTrigger(AccessUnitSegment::RENDER_TRIGGER, segments.back());
                    segments.push_back(renderTrigger);
                }
                const AccessUnitSegment endOfChunk(AccessUnitSegment::END_OF_CHUNK, segments.back());
                segments.push_back(endOfChunk);
            }

            /* If this is the last-of-the-last, than wrap the whole thing up
             * with an EOS
             */
            if (chunk.isLastSegment()) {
                const AccessUnitSegment endOfChunk(AccessUnitSegment::END_OF_STREAM, segments.back());
                segments.push_back(endOfChunk);
            }
        }
    } else {
        // Feed MISRA :(
    }
}


#ifdef NO_ISOBMFF_AUDIO_INPUT
void ChunkTsDemux::initIsoSilenceSample() {
    /* A canned "silent" sample:
     *  - 48kKz sample rate
     *  - 42.667mSec duration
     *
     * This sample was created in stages.  Stage 1 was to craft a silent PCM
     * sample, which was fed through ffmpeg to convert it to a valid "wav" file:
     *     ffmpeg -ar 48000 -acodec pcm_s16le -f s16le -ac 1 -i <(dd if=/dev/zero bs=$((3168)) count=1) silence_33ms.wav
     *
     *     (3168 == (48000/(~33mSec * 16-bits / 2-bytes))
     *
     * This file was then converted to a aac file with a valid adts header, also
     * using ffmpeg:
     *     ffmpeg -i silence_33ms.wav -f adts -acodec aac -strict experimental silence_33ms.aac
     *
     * This char-array is a copy of silence_33ms.aac.  NOTE that the duration
     * and sampling rate were extracted from the "mdhd" box in an mp4 file that
     * was also generated using ffmpeg:
     *     ffmpeg -i silence_33ms.wav -strict experimental -acodec aac -y silence_33ms.mp4
     */
    static uint8_t isoSilentSample[] = {
        0xFF, 0xF1, 0x4C, 0x40, 0x03, 0x9F, 0xFC, 0xDE,
        0x02, 0x00, 0x4C, 0x61, 0x76, 0x63, 0x35, 0x33,
        0x2E, 0x36, 0x31, 0x2E, 0x31, 0x30, 0x30, 0x00,
        0x02, 0x30, 0x40, 0x0E, 0xFF, 0xF1, 0x4C, 0x40,
        0x01, 0x7F, 0xFC, 0x01, 0x18, 0x20, 0x07,
    };

    m_isoSilenceCursor.addBuffer(isoSilentSample, sizeof(isoSilentSample));
    m_isoSilenceCursor.activate();
}


void ChunkTsDemux::fillAudioPipeWithSilentSample() {
    /* The audio support in this loop is bogus - mostly becuase I don't know
     * what this will look like when we have data from two source segments to
     * juggle.  For now, the loop just below is filling the "sounds" fifo with
     * silent audio samples.  We'll iterate through the sound and video segments
     * until we have exhausted the video data from this segment.  At that point
     * we'll exit the loop, leaving any orphaned audio samples to be mated with
     * the next video segment that gets downloaded.
     */
    /* Fill sounds with "silence" audio samples - data taken out of source mp4 */
    porting::shared_ptr<iso14496_12::IsoCodec> mp4aCodec(new iso14496_12::IsoMp4ACodec);
    iso14496_12::AccessUnitSample silenceSample(48000, mp4aCodec, m_isoSilenceCursor);
    silenceSample.duration = 2048;

    iso13818_1::PCR &audPcr = m_audioPCR;
    iso13818_1::PCR  vidPts = audPcr;
    iso13818_1::PCR  audPts = audPcr;
    if (m_demuxType == CHUNK_AU_DEMUX) {
        vidPts = m_h264PictureFinder.back().m_pts;
    } else {
        vidPts = m_simpleVideoFinder->back().m_pts;
    }
    //convertion from double, int32 is better
    int32_t pcrTOptsOffset = (silenceSample.duration.toMicroseconds() * 2);
    audPts += iso13818_1::PCR().fromMicroseconds(pcrTOptsOffset);
    while (true) {
        iso13818_1::PCR duration = silenceSample.duration.toPCR();
        m_audioFinder->handleIsoAu(silenceSample, audPcr, audPts);
        if (audPcr > vidPts) {
            audPcr += duration;
            break;
        }
        audPcr += duration;
        audPts += duration;
    }
}

#endif

abr_uint16_t ChunkTsDemux::getAudioPid() const {
    return m_demux->getAudioPid();
}

abr_uint16_t ChunkTsDemux::getVideoPid() const {
    return m_demux->getVideoPid();
}

void ChunkTsDemux::setPids(uint16_t videoPid, uint16_t audioPid) {
    m_demux->setPids(videoPid, audioPid);
}

} //namespace demux
} //namespace deliverer
} //namespace abr // LCOV_EXCL_LINE
