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

namespace legacy_abr { namespace deliverer { namespace demux {

ChunkTsDemux::ChunkTsDemux(const legacy_iso13818_1::PCR &delayStart)
{
    setDemuxType(CHUNK_AU_DEMUX); // this will initialise SimpleDemux object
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
            au.setPreviousChunkRequirement(true);
        }else { 
            // finished with old video, set previous chunks video to false, and create an end the start marker.
            m_previousChunksVideo = false;
            if(!segments.empty()) {
                //
                AccessUnitSegment endOfChunk(AccessUnitSegment::END_OF_CHUNK, segments.back());
                endOfChunk.setPreviousChunkRequirement(true);
                segments.push_back(endOfChunk);
                const AccessUnitSegment startOfChunk(AccessUnitSegment::START_OF_CHUNK, segments.back());
                segments.push_back(startOfChunk);
            }
        }
    }
}

void ChunkTsDemux::generateSegments(Chunk &chunk) {
    
    LOG_MESSAGE("Generating Segments for chunk " + chunk.getIdentifyingString());
    // I know :(.  But everything can't be a template.
    porting::shared_ptr<GroupedSegmentListBase> anonymousTypedSegmentList(new AccessUnitSegment::LIST);
    AccessUnitSegment::LIST &segments = *static_cast<AccessUnitSegment::LIST*>(anonymousTypedSegmentList.get());
    
    porting::shared_ptr<SegmentParserBase> segmentParser =
        chunk.getDownloadableSegment()->getSegmentParser();

    TSSegmentParser *parser = static_cast<TSSegmentParser *>(segmentParser.get());
    if(parser != NULL && parser->getMultipleStreamContext()->selectionHasChanged()) {
        unsigned short videoPid = 0;
        unsigned short audioPid = 0;
        parser->getPids(videoPid, audioPid);
        m_demux->setPids(videoPid, audioPid);
    }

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
        legacy_abr::forEachCircularBufferEntry(chunk.getSegmentBuffer(), *this);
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

        // Audio is used for pacing, so only segment if we have audio.
        while(m_audioFinder->hasCompleteAccessUnit()) {
            porting::auto_ptr<legacy_iso13818_1::PES> audioFrame(m_audioFinder->getLastAccessUnit());
            //discard all audio frames up to the first video frame
            if(!m_videoStartPoint.isValid() || m_videoStartPoint <= audioFrame->m_pts) {
                m_videoStartPoint.invalidate();

                //create a segment for each audio frame on the basis that it has stringent
                //timing requirements and the video does not (reasonable given that the PTS
                //for video will be out of order and not suitable for reconstructing a clock).
                AccessUnitSegment au(audioFrame->m_pts);

                if (m_demuxType == CHUNK_AU_DEMUX) {
                    au.m_demuxed->m_sounds.push_back(*audioFrame);

                    // NOTE: For smooth delivery this condition is dependant on no B frames being present in stream.
                    while (m_h264PictureFinder.hasCompleteAccessUnit() && 
                            (m_h264PictureFinder.peek()->m_pts <= au.pcr)){
                        porting::auto_ptr<iso14996_10::PICTURE> videoFrame(m_h264PictureFinder.getLastAccessUnit());
                        checkPreviousChunkVideoEnded(segments, au);
                        au.m_demuxed->m_pictures.push_back(*videoFrame);
                    }
                } else {
                    au.m_demuxed->m_pes.push_back(*audioFrame);
                    while (m_simpleVideoFinder->hasCompleteAccessUnit() && 
                            (m_simpleVideoFinder->peek()->m_pts <= au.pcr)){
                        porting::auto_ptr<legacy_iso13818_1::PES> videoPES(m_simpleVideoFinder->getLastAccessUnit());
                        checkPreviousChunkVideoEnded(segments, au);
                        au.m_demuxed->m_pes.push_back(*videoPES);
                    }

                }
                segments.push_back(au);
            }else{
                LOG_MESSAGE("Discarding Audio frame");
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
    }else {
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
        const DurationMs observedDuration = static_cast<DurationMs>((segments.back().pcr - segments.front().pcr).toMilliseconds());
        if(durationAccuracy <= DownloadableSegment::EstimatedDuration) {
            chunk.getDownloadableSegment()->setSegmentDurationMs(observedDuration, DownloadableSegment::ObservedDuration);
        }
        //If the video has a pts earlier than the one the segment was created with, use this.   
        setLowestTick(segments.front());
        if(chunk.isFirstSegment()) {
            const AccessUnitSegment startOfChunk(AccessUnitSegment::START_OF_CHUNK, segments.front());
            segments.push_front(startOfChunk);
        }
        if(chunk.isLastSegment()) {
            const AccessUnitSegment endOfChunk(AccessUnitSegment::END_OF_STREAM, segments.back());
            segments.push_back(endOfChunk);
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
                    porting::auto_ptr<legacy_iso13818_1::PES> v(m_simpleVideoFinder->getLastAccessUnit());
                }                
            }
        } else {
            LOG_WARNING("No segments generated for demultiplexing");
        }

        //if the first chunk after a reset is missing, default to a zero pcr to start.
        if(!m_demux->m_deliveryTime.isValid()) {
            m_demux->m_deliveryTime = legacy_iso13818_1::PCR().fromMilliseconds(0);
        }
        // increment time before adding end of segment n, and start of segment n+1
        m_demux->m_deliveryTime += legacy_iso13818_1::PCR().fromMilliseconds(segmentDuration);
        const AccessUnitSegment endOfChunk(m_demux->m_deliveryTime, AccessUnitSegment::END_OF_CHUNK);
        segments.push_back(endOfChunk);

        const AccessUnitSegment startOfChunk(m_demux->m_deliveryTime, AccessUnitSegment::START_OF_CHUNK);
        segments.push_back(startOfChunk);
    }

    chunk.associateSegmentList<AccessUnitSegment::LIST>(anonymousTypedSegmentList);
}


void ChunkTsDemux::setDemuxType(CHUNK_DEMUX_TYPE demuxType)
{
    m_demuxType = demuxType;

    if (demuxType == CHUNK_PES_DEMUX) {
        m_simpleVideoFinder.reset(new legacy_iso13818_1::PesFinder);
        m_simpleAudioFinder.reset(new legacy_iso13818_1::PesFinder);
        m_audioFinder = m_simpleAudioFinder.get();
        m_demux.reset(new legacy_iso13818_1::SimpleTsDemux(m_simpleVideoFinder.get(), m_simpleAudioFinder.get()));
    } else {
        m_audioFinder = static_cast<legacy_iso13818_1::PesFinder*>(&m_pesFinder);
        m_demux.reset(new legacy_iso13818_1::SimpleTsDemux(&m_h264PictureFinder, &m_pesFinder));
    }
} 

bool ChunkTsDemux::usesSoftwareDemux() {
    return true;
}

void ChunkTsDemux::operator() (const legacy_iso13818_1::TSPacket &pkt) 
{
    (*m_demux)(pkt);
}

bool ChunkTsDemux::ingestSegments(const porting::shared_ptr<Chunk> &chunk, const porting::shared_ptr<Chunk> &previousChunk, AccessUnitSegment::LIST &outputSegments) {

    porting::shared_ptr<GroupedSegmentListBase> chunkSegments = chunk->releaseSegmentsList<AccessUnitSegment::LIST>(chunk, previousChunk);
    AccessUnitSegment::LIST &segments = *static_cast<AccessUnitSegment::LIST*>(chunkSegments.get());
    outputSegments.moveAndAppend(segments);

    return false;
}

void ChunkTsDemux::setLowestTick(AccessUnitSegment &segment) {

    /*  If the first segment has video frames, determine whether audio or video has the lowest PTS, and use that for segments pcr. */
    using legacy_abr::porting::min;

    segment.pcr =
        !segment.m_demuxed->m_pictures.empty() &&
        segment.m_demuxed->m_pictures.front().m_pts.isValid() ?
        min<legacy_iso13818_1::PCR>(segment.pcr, segment.m_demuxed->m_pictures.front().m_pts) :
        segment.pcr;
}

abr_uint16_t ChunkTsDemux::getAudioPid() const {
    return m_demux->getAudioPid();
}

abr_uint16_t ChunkTsDemux::getVideoPid() const {
    return m_demux->getVideoPid();
}

} //namespace demux
} //namespace deliverer
} //namespace legacy_abr
