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
#include "IsoBmffSegmentParser.h"

#include "SoftwarePCR.h"

namespace abr { class Chunk; }

namespace abr { namespace deliverer { namespace demux {

/**
 * Demultiplexing interface for AccessUnitDeliverer.
 * This object is the demultiplexer and will produce a list of segments for each chunk.
 */
class ChunkTsDemux : public ChunkSegmenter {
public:
    /**
     * Constructor
     * @param[in] delayStart This is needed to fulfil the template usage but is unused in this class.
     * @param[in] unpacedDelivererIsUsed is true if the deliverer is unpaced. False if it is paced.
     */
    ChunkTsDemux(const iso13818_1::PCR &delayStart, const bool unpacedDelivererIsUsed = false);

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
 
    void operator() (const iso13818_1::TSPacket &pkt);

    // Getters for the selected pids.
    abr_uint16_t getAudioPid() const;
    abr_uint16_t getVideoPid() const;

    // Setter for updating the internal pids.
    void setPids(uint16_t newVideoPid, uint16_t newAudioPid);

    virtual porting::string getSegmenterName() const { return "ChunkTsDemux"; };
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

    /// Process TS segment data into an output AccessUnitSegment stream
    void processTsSegment(Chunk &chunk, AccessUnitSegment::LIST &segments);

    /// Process DASH IsoBmff segment data into an output AccessUnitSegment stream
    void processIsoSegment(Chunk &chunk, AccessUnitSegment::LIST &segments);

    ///The type of demux to use - can be either PES based or Access Unit based depending on platform configuration.
    porting::auto_ptr<iso13818_1::SimpleTsDemux> m_demux;

    ///Used to search for video elementary stream packets within an MPEG-2 transport stream.
    porting::auto_ptr<iso13818_1::PesFinder> m_simpleVideoFinder;
    ///Used to search for audio elementary stream packets within an MPEG-2 transport stream.
    porting::auto_ptr<iso13818_1::PesFinder> m_simpleAudioFinder;

    ///Used to search through the H264 video elementary stream and split into NAL units per picture
    iso14996_10::H264PictureFinder m_h264PictureFinder;
    ///Used to search through the audio elementary stream and cut on ES boundaries (i.e. remove PES header)
    abr::demux::AdtsFinder m_pesFinder;
    ///Start of video
    iso13818_1::PCR m_videoStartPoint;
    ///Discard audio until the next video start point.
    Primitive<bool, false> m_discardAudio;
    ///Are we still processing video from the previous chunk.
    Primitive<bool, false> m_previousChunksVideo;
    ///The number of video frames to be processed before adding the end/start of chunk segments.
    Primitive<size_t, 0> m_remainingVideoFrames;
    ///The type of demux to use
    Primitive<CHUNK_DEMUX_TYPE, CHUNK_AU_DEMUX> m_demuxType;
    /// Handler for jumps in PTS values
    SoftwarePCR m_softPcr;

    iso13818_1::PesFinder* m_audioFinder;
    // if this true sends start and endchunk notification
    Primitive<bool, false> m_addStartEndmarkers;
#ifdef NO_ISOBMFF_AUDIO_INPUT
    iso13818_1::PCR           m_audioPCR;
    iso14496_12::ScatterCursor  m_isoSilenceCursor;
    void     initIsoSilenceSample();
    void     fillAudioPipeWithSilentSample();
#endif
};

} //namespace demux
} //namespace deliverer
} //namespace abr

#endif
