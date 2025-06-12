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
#include "H264PictureFinder.h"

namespace iso14996_10 {

void H264PictureFinder::flush() {
    if(hasCurrentAccessUnit()) {
        push(0);
    }
    m_hasLoggedEncryptedContentWarning = false;
}

/**
 * Helper function for adding a NAL to the NAL collection.
 * @param[in] payload Position of NAL type byte.
 * @param[in] size Number of bytes remaining in payload including NAL type byte.
 * @param[in] destinationNals The target collection.
 */
static void addNal(const unsigned char *const payload, const unsigned short size, NALS &destinationNals) {
    NAL nal;
    DEPRECATED_ABR_TS_PACKET_PAYLOAD_PORTION portion;
    nal.m_nalTypeByte = *payload;
    portion._data = payload + 1;
    portion._dataLength = size - 1;
    nal.m_data.push_back(portion);
    destinationNals.push_back(nal);
}

void H264PictureFinder::handlePacket(const legacy_iso13818_1::TSPacket &pkt, const legacy_iso13818_1::PCR &pcr, const legacy_iso13818_1::PCR &pts) {
    if(pkt.getTransportScramblingControl() == legacy_iso13818_1::TSPacket::TSC_Clear) {
        //assume PES per picture
        if(pts.isValid()) {
            push()->m_pts = pts;
        }
        if(hasCurrentAccessUnit()) {
            //ensure that pcr is updated on access unit if it was invalid (edge case where PCR packet is after PES header).
            if(!current()->m_pcr.isValid()) {
                current()->m_pcr = pcr;
            }
            unsigned short sizeOfPayload = 0;
            const unsigned char *payload = pkt.getPacketPayload(&sizeOfPayload);
            if(payload != 0 && sizeOfPayload > 0) {
                handlePayload(payload, sizeOfPayload);
            }
        }
    } else if(!m_hasLoggedEncryptedContentWarning) {
        LOG_ERROR("Cannot parse content that is encrypted!!");
        m_hasLoggedEncryptedContentWarning = true;
    } else {
        // MISRA compliance
    }
}

void H264PictureFinder::handlePayload(const unsigned char *payload, unsigned short &sizeOfPayload) {
    if(!hasCurrentAccessUnit()) {
        push();
    }

    NALS &nals = current()->m_nals;
    const unsigned char * payloadStart = payload;
    const unsigned short originalPayloadLength = sizeOfPayload;
    //First find the position of the first start code in the packet payload.
    if(m_startCodeFinder.findNextStartCode(payload, sizeOfPayload)) {
        //A start code was found so work out how to add all the data up to that
        //position to the existing NAL
        if(!nals.empty()) {
            //everything up to the new NAL is to be appended to the last one
            if(originalPayloadLength >= (sizeOfPayload + legacy_iso13818_1::START_CODE_LENGTH)) {
                //the new start code is entirely in this packet
                DEPRECATED_ABR_TS_PACKET_PAYLOAD_PORTION portion;
                portion._data = payloadStart;
                portion._dataLength = originalPayloadLength - (sizeOfPayload + legacy_iso13818_1::START_CODE_LENGTH);
                nals.back().m_data.push_back(portion);
            } else {
                //part of the new start code is in the last packet so trim down the sizeOfPayload of the
                //last NAL
                const unsigned short residue = (sizeOfPayload + legacy_iso13818_1::START_CODE_LENGTH - originalPayloadLength);
                nals.back().m_data.back()._dataLength -= residue;
            }
        }
        //having updated the last NAL, create a new one for the start code that was found
        addNal(payload, sizeOfPayload, nals);
        payloadStart = payload + 1;
        //now iterate over the remainder of the packet adjusting the previous NAL length
        //and creating new entries as necessary.
        while(sizeOfPayload > 0 && m_startCodeFinder.findNextStartCode(payload, sizeOfPayload)) {
            //update the last NAL length
            DEPRECATED_ABR_TS_PACKET_PAYLOAD_PORTION &last = nals.back().m_data.back();
            last._dataLength = payload - payloadStart - legacy_iso13818_1::START_CODE_LENGTH;
            //insert the new NAL
            addNal(payload, sizeOfPayload, nals);
            payloadStart = payload + 1;
        }
    } else {
        //no nals in this packet so add to the last seen NAL (it is a continuation)
        if(!nals.empty()) {
            DEPRECATED_ABR_TS_PACKET_PAYLOAD_PORTION portion;
            portion._data = payload;
            portion._dataLength = static_cast<unsigned char>(sizeOfPayload);
            nals.back().m_data.push_back(portion);
        } else {
            //this can occur if parsing began before the first PES header is found
            LOG_WARNING("Discarding video data until next PES header is found");
        }
    }
}

} //namespace iso14496_10

