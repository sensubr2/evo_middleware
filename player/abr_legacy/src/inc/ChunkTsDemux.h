/*
 * Copyright (c) 2013: NDS Limited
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
#ifndef __CHUNK_TS_DEMUX_H__
#define __CHUNK_TS_DEMUX_H__

#include "AbrCommon.h"
#include "ChunkSegmenter.h"
#include "SimpleTsDemux.h"
#include "AccessUnitSegment.h"
#include "H264PictureFinder.h"
#include "AdtsFinder.h"
#include "IndexReadingManager.h"

namespace legacy_abr { class Chunk; }

namespace legacy_abr { namespace deliverer { namespace demux {

/**
 * Demultiplexing interface for AccessUnitDeliverer.
 * This object is the demultiplexer and will produce a list of segments for each chunk.
 */
class ChunkTsDemux : public ChunkSegmenter {
public:
    /**
     * Constructor
     * @param[in] delayStart This is needed to fulfil the template usage but is unused in this class.
     */
    ChunkTsDemux(const legacy_iso13818_1::PCR &delayStart);

	/**
     * Remove the segments associated with a chunk and append them to another list.
     * @param chunk The chunk to consume.
     * @param estimatedChunkDuration The estimated duration of a chunk in milliseconds.
     * @param outputSegments The output list to append to.
     */
    bool ingestSegments(const porting::shared_ptr<Chunk> &chunk, const porting::shared_ptr<Chunk> &previousChunk, AccessUnitSegment::LIST &outputSegments);

    /**
     * @see {ChunkSegmenter::generateSegments}.
     */
    virtual void generateSegments(Chunk &chunk);

    /**
     * @returns true for AccessUnitSegmenter, otherwise false
     */
    virtual bool usesSoftwareDemux();

    /**
     * Enum to control demux type to use.
     */
    typedef enum {
        CHUNK_AU_DEMUX,
        CHUNK_PES_DEMUX
    } CHUNK_DEMUX_TYPE;

    /** 
     * Set whether the demux should be done based on access units or PES packets
     */
    void setDemuxType(CHUNK_DEMUX_TYPE demuxType);
 
    void operator() (const legacy_iso13818_1::TSPacket &pkt);

	// Getters for the selected pids.
    abr_uint16_t getAudioPid() const;
    abr_uint16_t getVideoPid() const;

private:

    /**
     * Check if the segment has any video frames, if it does, and it has a usable PTS,
     * use the lowest between the first video PTS and the segments PCR for this segment.
     * @param segment The segment we are checking
     */
    static void setLowestTick(AccessUnitSegment &segment);

    /** 
     * Check is there is a complete video access unit for the currently selected demux type.
     */  
    bool hasCompleteVideoAccessUnit();

    /**
     * Check whether there is segmented video data from a previous chunk that needs to be added
     * to the audio data for the current chunk.
     * @param[in] segments Reference to segment list.
     * @param[in] au Reference to current segment.
     */
    void checkPreviousChunkVideoEnded(AccessUnitSegment::LIST &segments, AccessUnitSegment &au);

    ///The type of demux to use - can be either PES based or Access Unit based depending on platform configuration.
    porting::auto_ptr<legacy_iso13818_1::SimpleTsDemux> m_demux;

    ///Used to search for video elementary stream packets within an MPEG-2 transport stream.
    porting::auto_ptr<legacy_iso13818_1::PesFinder> m_simpleVideoFinder;
    ///Used to search for audio elementary stream packets within an MPEG-2 transport stream.
    porting::auto_ptr<legacy_iso13818_1::PesFinder> m_simpleAudioFinder;

    ///Used to search through the H264 video elementary stream and split into NAL units per picture
    iso14996_10::H264PictureFinder m_h264PictureFinder;
    ///Used to search through the audio elementary stream and cut on ES boundaries (i.e. remove PES header)
    legacy_abr::demux::AdtsFinder m_pesFinder;
    ///Start of video
    legacy_iso13818_1::PCR m_videoStartPoint;
    ///Discard audio until the next video start point.
    Primitive<bool, false> m_discardAudio;
    ///Are we still processing video from the previous chunk.
    Primitive<bool, false> m_previousChunksVideo;
    ///The number of video frames to be processed before adding the end/start of chunk segments.
    Primitive<unsigned long, 0> m_remainingVideoFrames;
    ///The type of demux to use
    Primitive<CHUNK_DEMUX_TYPE, CHUNK_AU_DEMUX> m_demuxType;

    legacy_iso13818_1::PesFinder* m_audioFinder;
};

} //namespace demux
} //namespace deliverer
} //namespace abr

#endif
