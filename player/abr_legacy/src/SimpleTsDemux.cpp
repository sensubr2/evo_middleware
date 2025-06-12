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
#include "Decoder.h"
#include "SimpleTsDemux.h"

namespace legacy_iso13818_1 {

SimpleTsDemux::SimpleTsDemux(Decoder *const videoDecoder, Decoder *const audioDecoder)
: m_videoDecoder(videoDecoder)
, m_audioDecoder(audioDecoder)
, m_videoPid(0)
, m_audioPid(0) {
}

SimpleTsDemux::~SimpleTsDemux() {
}

void SimpleTsDemux::reset() {
    // Not resetting Pid values as they are set by the host app, and updated only on PMT changes.
    m_deliveryTime.invalidate();
}

void SimpleTsDemux::handleTS(const unsigned char *const ts, const unsigned long tsLength) {
    for(const unsigned char * n = ts;n != ts + tsLength;n += legacy_iso13818_1::TS_PACKET_SIZE) {
        const legacy_iso13818_1::TSPacket pkt(const_cast<unsigned char *>(n));
        (*this)(pkt);
    }
}

void SimpleTsDemux::flush() {
    if(m_audioPid != 0 && m_audioDecoder != 0) {
        m_audioDecoder->flush();
    }
    if(m_videoPid != 0 && m_videoDecoder != 0) {
        m_videoDecoder->flush();
    }
}

void SimpleTsDemux::setPids(const unsigned short videoPid, const unsigned short audioPid) {
    if (videoPid != 0) {
        m_videoPid = videoPid;
    }
    if (audioPid != 0) {
        m_audioPid = audioPid;
    }
}

void SimpleTsDemux::operator() (const legacy_iso13818_1::TSPacket &pkt) {
    legacy_iso13818_1::PCR pts;
    const legacy_iso13818_1::PCR pcr(pkt.getPcr());
    unsigned short size = 0;
    unsigned char type = 0;

    if(pcr.isValid()) {
        m_deliveryTime = pcr;
    }

    pkt.parsePesHeader(&size, &type, &pts);

    if(m_videoPid == pkt.getPID() && m_videoDecoder) {
        m_videoDecoder->handlePacket(pkt, m_deliveryTime, pts);
    } else if(m_audioPid == pkt.getPID() && m_audioDecoder) {
        m_audioDecoder->handlePacket(pkt, m_deliveryTime, pts);
    } else {
        // MISRA compliance
    }
}

abr_uint16_t SimpleTsDemux::getAudioPid() const {
    return m_audioPid;
}

abr_uint16_t SimpleTsDemux::getVideoPid() const {
    return m_videoPid;
}

}

