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
#ifndef __H264_PICTURE_FINDER_H__
#define __H264_PICTURE_FINDER_H__

#include "AccessUnitFifo.h"
#include "Decoder.h"
#include "Primitive.h"
#include "StartCodeFinder.h"

namespace iso14996_10 {

/**
 * Network abstraction layer.
 * As defined in section 7.4.1 of iso14996:10 (h264 video specification).
 * In a TS, it is build from a start code (0, 0, 1) followed by the "nal type byte".
 * This byte is actually comprised of 3 bits (forbidden zero bit followed by nal_ref_idc) and then
 * the type (5 bits).
 * In an RTP stream, the start code is ommitted.
 */
struct NAL {
    unsigned char m_nalTypeByte; ///<The first byte following the startcode
    iso13818_1::TS_PAYLOAD_PORTIONS m_data; ///<The remaining bytes in the NAL
};

typedef abr::porting::list<NAL> NALS;

/**
 * This is the minimal representation of a complete H264 picture (comprising multiple NALs).
 * It is assumed that PES per picture is used (i.e. the PTS is valid for every picture).
 */
struct PICTURE {
    iso13818_1::PCR m_pts;///<The presentation time of the picture
    iso13818_1::PCR m_pcr;///<The earliest PCR time associated with the picture
    NALS m_nals;///<The NALs comprising this picture.
};

/**
 * Splits each H264 picture (access unit) into NALs.
 */
class H264PictureFinder : public iso13818_1::Decoder, public iso13818_1::AccessUnitFifo<PICTURE> {
public:
    /**
     * Search the packet specified for NAL.
     * @see SimpleTsDemux::Decoder::handleTSPacket() for parameter definition.
     */
    virtual void handleTSPacket(const iso13818_1::TSPacket &pkt, const iso13818_1::PCR &pcr, const iso13818_1::PCR &pts);
    /**
     * Push the current picture (as it is complete).
     */
    virtual void flush();

    void handlePayload(const unsigned char *payload, unsigned long &sizeOfPayload);

    /**
     * Convert the NAL's contained in the given AU into a format that can be
     * relayed through to the deliverer
     * @see Decoder::handleIsoAu() for parameter definition.
     */
    virtual void handleIsoAu(iso14496_12::AccessUnitSample& auSamp,
                             const abr::Chunk& chunk, 
                             const iso13818_1::PCR &pcr, 
                             const iso13818_1::PCR &pts,
                             abr::porting::shared_ptr<iso23001_7::CENC> cenc = abr::porting::shared_ptr<iso23001_7::CENC>());

private:
    ///Finds start codes
    iso13818_1::StartCodeFinder m_startCodeFinder;
    /** Limit encrypted entry log to once per chunk */
    Primitive<bool> m_hasLoggedEncryptedContentWarning;
};

}

#endif
