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
#ifndef __SIMPLE_TS_DEMUX_H__
#define __SIMPLE_TS_DEMUX_H__

#include "ABR_legacy.h"
#include "AccessUnitFifo.h"
#include "TSPacket.h"

namespace legacy_iso13818_1 {
//interface used for demultiplexed data
class Decoder;
/**
 * Latches to the first A/V packets seen (based on PES header stream type).
 * This is simple as it ignores the PSI (no PAT/PMT parsing).
 * It searches packets to find PES headers and checks the stream type of that header.
 * When it first matches a stream type of audio or video, it records the PID for that PES header.
 * All data of that type (i.e. all packets of that PID) are then fed to the appropriate decoder interface.
 */
class SimpleTsDemux : public legacy_abr::Allocatable {
public:
    /**
     * Constructor.
     * @param[in] videoDecoder Handles data on the first found video PID.
     * @param[in] audioDecoder Handles data on the first found audio PID.
     */
    SimpleTsDemux(Decoder *const videoDecoder, Decoder *const audioDecoder);
    /**
     * Destructor.
     */
    ~SimpleTsDemux();
    /**
     * Handle a TS represented as an array of bytes.
     * @param[in] ts Pointer to a MPEG-2 TS in memory.
     * @param[in] tsLength The number of bytes in the TS.
     */
    void handleTS(const unsigned char *const ts, const unsigned long tsLength);
    /**
     * Used by algorithm to process each packet in a TS.
     * @param[in] pkt The packet to process.
     * @param[in] markerPacketOffset: used in PCR segmentation. always zero in this implimentation.
     */
    void operator()(const legacy_iso13818_1::TSPacket &pkt);
    /**
     * Reset the demultiplexer.
     */
    void reset();
    /**
     * Flush the current access units out of the decoders
     */
    void flush();

    /**
     * Set the A/V Pids
     * @param[in] videoPid  Value to set for m_videoPid. If 0, do not change existing value.
     * @param[in] audioPid  Value to set for m_audioPid. If 0, do not change existing value.
     */
    void setPids(const unsigned short videoPid, const unsigned short audioPid);

    // Getters for the selected pids.
    abr_uint16_t getAudioPid() const;
    abr_uint16_t getVideoPid() const;

    ///Value of last PCR seen in TS.
    legacy_iso13818_1::PCR m_deliveryTime;
private:
    ///Object used to handle packets containing video data
    Decoder *const m_videoDecoder;
    ///Object used to handle packets containing audio data
    Decoder *const m_audioDecoder;
    ///Value of the video PID
    unsigned short m_videoPid;
    ///Value of the audio PID
    unsigned short m_audioPid;
};

} //namespace iso13818_1


#endif
