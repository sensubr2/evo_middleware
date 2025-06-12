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
static void addNal(const unsigned char *const payload, const unsigned long size, NALS &destinationNals) {
    NAL nal;
    nal.m_nalTypeByte = *payload;
    /* Protect against the potential to add a zero-length portion */
    if (size > 1) {
        ABR_DATA_PARTICLE portion;
        portion._data = payload + 1;
        portion._dataLength = size - 1;
        nal.m_data.push_back(portion);
    }
    destinationNals.push_back(nal);
}

void H264PictureFinder::handleTSPacket(const iso13818_1::TSPacket &pkt, const iso13818_1::PCR &pcr, const iso13818_1::PCR &pts) {
    if(pkt.getTransportScramblingControl() == iso13818_1::TSPacket::TSC_Clear) {
        //assume PES per picture
        if(pts.isValid()) {
            push()->m_pts = pts;
        }
        if(hasCurrentAccessUnit()) {
            //ensure that pcr is updated on access unit if it was invalid (edge case where PCR packet is after PES header).
            if(!current()->m_pcr.isValid()) {
                current()->m_pcr = pcr;
            }
            unsigned short sizeOfPacketPayload = 0;
            if (pkt.parsePesHeader(&sizeOfPacketPayload)) {
                m_startCodeFinder.nextStartCodeIsPesHeader();
            }
            const unsigned char *payload = pkt.getPacketPayload(&sizeOfPacketPayload);
            if (payload != 0 && sizeOfPacketPayload > 0) {
                // Note that this payload can include the PES header, which is treated as a NAL by this code!
                unsigned long sizeOfPayload = sizeOfPacketPayload;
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

void H264PictureFinder::handlePayload(const unsigned char *payload, unsigned long &sizeOfPayload) {
    if(!hasCurrentAccessUnit()) {
        push();
    }
    
    NALS &nals = current()->m_nals;
    const unsigned long originalPayloadLength = sizeOfPayload;
    const unsigned char * payloadStart = payload;
    unsigned long startCodeLen = 0;
    //First find the position of the first start code in the packet payload.
    if(m_startCodeFinder.findNextStartCode(payload, sizeOfPayload, startCodeLen)) {
        //A start code was found so work out how to add all the data up to that
        //position to the existing NAL
        if(!nals.empty()) {
            //everything up to the new NAL is to be appended to the last one
            size_t dataBeforeStartCode = payload - payloadStart;
            if(dataBeforeStartCode > startCodeLen) {
                //the new start code is entirely in this packet
                ABR_DATA_PARTICLE portion;
                portion._data = payloadStart;
                portion._dataLength = dataBeforeStartCode - startCodeLen;
                nals.back().m_data.push_back(portion);
            } else {
                //part of the new start code is in the last packet so trim down
                // the sizeOfPayload of the last NAL
                unsigned long residue = startCodeLen - dataBeforeStartCode;
                while (residue > 0 && !nals.back().m_data.empty()) {
                    ABR_DATA_PARTICLE &last = nals.back().m_data.back();
                    if (residue < last._dataLength) {
                        last._dataLength -= residue;
                        residue = 0;
                    } else {
                        residue -= last._dataLength;
                        nals.back().m_data.pop_back();
                    }
                }
                if (nals.back().m_data.empty()) {
                    // no normal NALs have no payload?
                    LOG_ERROR("Created Empty Nal DATA_PARTICLE after subtracting residue");
                }
            }
        }
        //having updated the last NAL, create a new one for the start code that was found
        addNal(payload, sizeOfPayload, nals);
        payloadStart = payload + 1;
        //now iterate over the remainder of the packet adjusting the previous NAL length
        //and creating new entries as necessary.
        while(sizeOfPayload > 0 && m_startCodeFinder.findNextStartCode(payload, sizeOfPayload, startCodeLen)) {
            //update the last NAL length
            // Can't have an empty m_data here, since we have found another start code after calling addNal
            LOG_ASSERT(!nals.back().m_data.empty(), "Empty Nal DATA_PARTICLE");
            ABR_DATA_PARTICLE &last = nals.back().m_data.back();
            last._dataLength = payload - payloadStart - startCodeLen;
            if (last._dataLength == 0) {
                nals.back().m_data.pop_back();
            }
            if (nals.back().m_data.empty()) {
                // no normal NALs have no payload?
                LOG_WARNING("Created Empty Nal DATA_PARTICLE after adjusting length");
            }
            //insert the new NAL
            addNal(payload, sizeOfPayload, nals);
            payloadStart = payload + 1;
        }
    } else {
        //no nals in this packet so add to the last seen NAL (it is a continuation)
        if(!nals.empty()) {
            ABR_DATA_PARTICLE portion;
            portion._data = payloadStart;
            portion._dataLength = originalPayloadLength;
            nals.back().m_data.push_back(portion);
        } else {
            //this can occur if parsing began before the first PES header is found
            LOG_WARNING("Discarding video data until next PES header is found");
        }
    }
}

void H264PictureFinder::handleIsoAu(iso14496_12::AccessUnitSample& auSamp,
                                    const abr::Chunk& chunk,
                                    const iso13818_1::PCR &pcr,
                                    const iso13818_1::PCR &pts,
                                    abr::porting::shared_ptr<iso23001_7::CENC> cenc) {
    // Initialize new current entry
    push();

    // Make sure a new current was allocated - protect against memory starvation
    if (hasCurrentAccessUnit()) {
        // Initialize PTS and PCR values for new AU
        current()->m_pts = pts;
        current()->m_pcr = pcr;
        NALS &nals = current()->m_nals;

        /* The outbound NAL stream for TS utilizes the first NAL entry to
         * payload a/the PES header for the video content. This position needs
         * to be filled in the ISO case, else we'll loose a valid NAL when
         * deliverSegment() is executed as our first NAL will be shunted aside
         * as a PES header. See AccessUnitDeliverer()::deliverSegment()
         */
        {
            NAL emptyNal;
            ABR_DATA_PARTICLE emptyParticle;
            emptyParticle._data = NULL;
            emptyParticle._dataLength = 0;
            emptyNal.m_data.push_back(emptyParticle);
            nals.push_back(emptyNal);
        }

        /* Iterate through NALS in this AU, extracting the nalTypeByte and
         * forming a NALS entry for each instance.
         */
        iso14496_12::ScatterCursor nalCursor;
        iso14496_12::ScatterListEntry contigBlk;
        while (auSamp.getNextNal(nalCursor)) {

            NAL nal;
            nal.m_nalTypeByte = nalCursor.get8();
            while (nalCursor.getRemainingBytes() > 0) {
                ABR_DATA_PARTICLE nalPortion;

                contigBlk = nalCursor.getContiguousBlock();
                nalPortion._data = contigBlk.m_basePointer;
                nalPortion._dataLength =
                                     static_cast<uint32_t>(contigBlk.m_length);
                nalCursor.move(contigBlk.m_length);
                nal.m_data.push_back(nalPortion);
            }

            nals.push_back(nal);
        }
    }
}

} //namespace iso14496_10 // LCOV_EXCL_LINE

