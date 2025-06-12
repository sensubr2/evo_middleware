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


namespace iso13818_1 {

void PesFinder::handleTSPacket(const iso13818_1::TSPacket &pkt, const iso13818_1::PCR &pcr, const iso13818_1::PCR &pts) {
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
                sizeOfPayload = static_cast<unsigned short>(sizeOfPayload - (9 + pesHeaderDataLength));
            }
            ABR_DATA_PARTICLE portion;
            portion._data = payload;
            portion._dataLength = sizeOfPayload;
            current()->m_data.push_back(portion);
        }
    }
}

void PesFinder::flush() {
    //gb: let's be wary of this ... the audio must be cut on PES for this to work.
    if(hasCurrentAccessUnit()) {
        if(current()->m_expectedPesLength != 0) {
            if(current()->m_expectedPesLength != iso13818_1::accumulatePayloadLength<unsigned short>(current()->m_data)) {
                LOG_WARNING("Pes length mismatch on flush may result in glitches");
            }
        }
        onCompletedPes(0);
        push(0);
    }
}

void PesFinder::onCompletedPes(const iso13818_1::PCR *nextPTS) {
    //the default action is to do nothing whatsoever ...
}

void PesFinder::handleIsoAu(iso14496_12::AccessUnitSample &auSamp,
                            const abr::Chunk& chunk,
                            const iso13818_1::PCR &pcr,
                            const iso13818_1::PCR &pts,
                            abr::porting::shared_ptr<iso23001_7::CENC> cenc)
{
    /* Initialize new current entry */
    push();

    /* Make sure a new current was allocated - protect against memory starvation */
    if (hasCurrentAccessUnit()) {
        /* Initialize PTS and PCR values for new AU */
        current()->m_pts = pts;
        current()->m_pcr = pcr;

        /* Based on the assumption that the first sample is always an IDR frame:-
         * a. INJECT_PARAMETER_SET ctl flag is set only for the first sample
         * b. forcefully mark the first AUSample as iFrame;
         * c. for other AUSamples, mark it based on the actual sample_flag present in trun/sdtp
         */
        if(auSamp.chkCtl(iso14496_12::AccessUnitSample::INJECT_PARAMETER_SET)) {
            current()->isIFrame = true;
        } else {
            current()->isIFrame = auSamp.isIFrame();
        }

        iso14496_12::ScatterCursor auCursor;
        auSamp.setCenc(cenc.get());

        if (chunk.getChunkType() == abr::Chunk::VIDEO_IFRAME) {
            ABR_CIRCULAR_BUFFER_ENTRY entry = chunk.getChunkBuffer();
            auCursor.addBuffer(reinterpret_cast<uint8_t*>(entry.p_buff), entry.buff_length);
            if (entry.buff_aux_length != 0 && entry.p_buff_aux != NULL) {
                auCursor.addBuffer(reinterpret_cast<uint8_t*>(entry.p_buff_aux), entry.buff_aux_length);
            }
            auCursor = auSamp.injectParamNals(auCursor);
            auCursor = auSamp.startCodeConvert(auCursor);
        } else {
            auCursor = auSamp.getAuCursor();
        }

        /* Break up the continuous regions of this AU into ABR_DATA_PARTICLES */
        while (auCursor.getRemainingBytes() > 0) {
            /* Create ABR_DATA_PARTICLES for each continuous byte region that
             * makes up this AU.
             */
            iso14496_12::ScatterListEntry contigBlk = auCursor.getContiguousBlock();
            ABR_DATA_PARTICLE portion;
            portion._data = contigBlk.m_basePointer;
            portion._dataLength = static_cast<uint32_t>(contigBlk.m_length);

            auCursor.move(contigBlk.m_length);
            current()->m_data.push_back(portion);
        }
        if (auSamp.getCenc() != NULL) {
            // Now that Cenc is complete, set the Nal types that haven't been set
            auSamp.getCenc()->setNalTypes(auSamp.getCodec(), auCursor);
            current()->m_cenc.reset(new iso23001_7::CENC(*auSamp.getCenc()));
        }
    }
}

} //namespace iso13818_1 // LCOV_EXCL_LINE

