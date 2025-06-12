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
#include "PesFinder.h"


namespace legacy_iso13818_1 {

void PesFinder::handlePacket(const legacy_iso13818_1::TSPacket &pkt, const legacy_iso13818_1::PCR &pcr, const legacy_iso13818_1::PCR &pts) {
    bool pesHeaderRetrieved = false;
    unsigned int pesHeaderDataLength = 0;

    if(pts.isValid()) {
        onCompletedPes(&pts);
        push()->m_pts = pts;
        unsigned short sizeOfPes = 0;
        pesHeaderRetrieved = pkt.parsePesHeader(&sizeOfPes, 0, 0, 0, &pesHeaderDataLength);
        //ph must be valid else the pts would be invalid ...
        current()->m_expectedPesLength = sizeOfPes;
    }

    if(hasCurrentAccessUnit()) {
        //ensure that pcr is updated on access unit if it was invalid (edge case where PCR packet is after PES header).
        if(!current()->m_pcr.isValid()) {
            current()->m_pcr = pcr;
        }
        unsigned short sizeOfPayload = 0;
        unsigned char * payload = pkt.getPacketPayload(&sizeOfPayload);
        if(payload != 0 && sizeOfPayload> 0) {
            if(pesHeaderRetrieved) {
                //startcode (4), pes length (2), pes flags (2), pes header length (1)
                payload += 9 + pesHeaderDataLength;
                sizeOfPayload -= 9 + pesHeaderDataLength;
            }
            DEPRECATED_ABR_TS_PACKET_PAYLOAD_PORTION portion;
            portion._data = payload;
            portion._dataLength = static_cast<unsigned char>(sizeOfPayload);
            current()->m_data.push_back(portion);
        }
    }
}

void PesFinder::flush() {
    //gb: let's be wary of this ... the audio must be cut on PES for this to work.
    if(hasCurrentAccessUnit()) {
        if(current()->m_expectedPesLength != 0) {
            if(current()->m_expectedPesLength != legacy_iso13818_1::accumulatePayloadLength<unsigned short>(current()->m_data)) {
                LOG_WARNING("Pes length mismatch on flush may result in glitches");
            }
        }
        onCompletedPes(0);
        push(0);
    }
}

void PesFinder::onCompletedPes(const legacy_iso13818_1::PCR *nextPTS) {
    //the default action is to do nothing whatsoever ...
}

} //namespace iso13818_1

