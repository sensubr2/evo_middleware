/*
 * Copyright (c) 2012: NDS Limited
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
#ifdef ABR_CANNED_IFRAME_TRICKMODES
#include "IFrameTrickModeFilter.h"

#include "ContiguousBuffer.h"
#include "H264Parser.h"
#include "IndexReadingManager.h"

namespace legacy_abr {

namespace trick_mode {

bool searchForNextIndexEntryType(
    legacy_abr::porting::vector<IndexData::Index> &indexes,
    legacy_abr::porting::vector<IndexData::Index>::const_iterator &i,
    size_t &idxOffset,
    const IndexEntryType indexEntryType,
    const bool incrementIfAlreadyOnIndexEntryType) {

    bool incrementedYet = false;

    while (
        // Still in index range and either
        i != indexes.end() && 
        // We aren't pointing at an iframe start index or
        (i->m_indexEntries[idxOffset].m_fields.get<legacy_abr::IndexData::Index::IndexEntry::INDEX_ENTRY_TYPE>()().m_value != indexEntryType || 
        // We are pointing at an iframe start index but we should increment
        // if we start on an iframe start and havent incremented yet
        (incrementIfAlreadyOnIndexEntryType && !incrementedYet))
        ) {
        // Increment the index offset and check if we are moving out of the current index set.
        if (++idxOffset == i->m_indexEntries.size()) {
            // Reset the index offset and move to the next index set.
            idxOffset = 0;
            ++i;
        }
        incrementedYet = true;
    }

    return i != indexes.end();
}

void FilterIFrames::operator()(const int speed, const size_t packetCount, IFrameTrickModeFilterData &filterData, bitstream::BitstreamRandomAccessor<bitstream::BitstreamBuffer<char *>, legacy_iso13818_1::ts_packet::Type, bitstream::EmptyDecodingProfile> &tsPacket, legacy_abr::porting::vector<IndexData::Index> &indexes) {

    enum {
        NULL_PID = 0x1fff
    };

    bool pidChanged = false;

    legacy_iso13818_1::TSPacket pkt(reinterpret_cast<unsigned char *>(tsPacket.getBuffer().getData()));
    // Insert end of sequence in packet after iframe end and unset PUSI,
    // For other non-frame packets:
    //  - Change PCR packets to AF only
    //  - Null other non-iframe packets
    // Correct CC for remaining packets.

    bool shouldModifyPacket = true;

    if (m_indexParsedStatus == INDICES_NOT_EXAMINED) {
        m_idxIter = indexes.begin();
        m_idxCount = 0;

        bool doneWithIndices = !searchForNextIndexEntryType(
            indexes, m_idxIter, m_idxCount, IET_IFrame_Start, false);

        m_iframeStartIter = m_idxIter;
        m_iframeStartOfs = m_idxCount;

        if (!doneWithIndices) {
            doneWithIndices = !searchForNextIndexEntryType(
                indexes, m_idxIter, m_idxCount, IET_IFrame_End, true);
        }

        if (doneWithIndices) {
            m_indexParsedStatus = INDICES_PARSED;
        } else {
            m_indexParsedStatus = INDICES_BEING_PARSED;
        }
    }

    bool updateIndexParsedStatus = true;

    if (m_indexParsedStatus == INDICES_BEING_PARSED) {
        size_t startOfs = m_iframeStartIter->m_indexEntries[m_iframeStartOfs].m_fields.get<legacy_abr::IndexData::Index::IndexEntry::INDEX_PACKET_OFFSET>()().m_value;
        size_t endOfs = m_idxIter->m_indexEntries[m_idxCount].m_fields.get<legacy_abr::IndexData::Index::IndexEntry::INDEX_PACKET_OFFSET>()().m_value;

        if (packetCount == startOfs) {
            shouldModifyPacket = false;
            updateIndexParsedStatus = false;
            m_afterIFrameAction = ACTION_NOT_AFTER_IFRAME;
            unsigned short payloadSize = 0;
            unsigned char *payload = pkt.getPacketPayload(&payloadSize);
            H264Parser::parse(payload, payloadSize);
        } else if (packetCount > startOfs && packetCount < endOfs) {
            // In i-frame.  Don't modify the packet.
            shouldModifyPacket = false;
            updateIndexParsedStatus = false;
            m_afterIFrameAction = ACTION_NOT_AFTER_IFRAME;
        } else if (packetCount == endOfs) {
            // After i-frame.
            shouldModifyPacket = false;
            updateIndexParsedStatus = false;
            m_afterIFrameAction = ACTION_NOT_AFTER_IFRAME;
            //insertEndOfSequenceNext = true;

            //
            // Find the next index pair.
            //
            if (!searchForNextIndexEntryType(indexes, m_idxIter, m_idxCount, IET_IFrame_Start, true)) {
                m_indexParsedStatus = INDICES_PARSED;
            }

            m_iframeStartIter = m_idxIter;
            m_iframeStartOfs = m_idxCount;

            if (m_indexParsedStatus == INDICES_BEING_PARSED) {
                if (!searchForNextIndexEntryType(indexes, m_idxIter, m_idxCount, IET_IFrame_End, true)) {
                    m_indexParsedStatus = INDICES_PARSED;
                }
            }
        }
    }

    if (updateIndexParsedStatus) {
        switch (static_cast<AfterIFrameAction>(m_afterIFrameAction)) {
            case ACTION_NOT_AFTER_IFRAME:
                m_afterIFrameAction = ACTION_WAIT_FOR_PUSI;
                break;
            case ACTION_WAIT_FOR_PUSI:
                if (pkt.isPUSISet()) {
                    m_afterIFrameAction = ACTION_BLANK;//ACTION_INSERT_END_OF_SEQUENCE;//ACTION_BLANK;//
                }
                break;
            case ACTION_INSERT_END_OF_SEQUENCE:
                m_afterIFrameAction = ACTION_BLANK;
                break;
            case ACTION_BLANK:
                // Do nothing.
                break;
        }
    }

    enum {
        CC_DONT_CORRECT,
        CC_INCREMENT_AND_CORRECT,
        CC_CORRECT_DONT_INCREMENT
    } ccAction = CC_DONT_CORRECT;

    switch (static_cast<AfterIFrameAction>(m_afterIFrameAction)) {
        case ACTION_INSERT_END_OF_SEQUENCE:
            ccAction = CC_INCREMENT_AND_CORRECT;

            pkt.updatePUSI(false);

            {
                unsigned short dataLength = 0;
                unsigned char *payload = pkt.getPacketPayload(&dataLength);
                //insert end of sequence and then filler data
                if(payload != 0 && dataLength >= 8) {
                    /*
                    *payload++ = 0;
                    *payload++ = 0;
                    *payload++ = 1;
                    *payload++ = 10;
                    *payload++ = 0;
                    *payload++ = 0;
                    *payload++ = 1;
                    *payload++ = 12;
                    dataLength -= 8;
                    
                    *payload++ = 0;
                    *payload++ = 0;
                    *payload++ = 1;
                    *payload++ = 6;
                    *payload++ = 13;
                    *payload++ = 1;
                    *payload++ = 0x2 << 5; // length
                    dataLength -= 7;
                    *payload++ = 0;
                    *payload++ = 0;
                    *payload++ = 1;
                    *payload++ = 10;
                    *payload++ = 0;
                    *payload++ = 0;
                    *payload++ = 1;
                    *payload++ = 12;
                    dataLength -= 8;*/

                    while(dataLength--) {
                        *payload++ = 0xFF;
                    }
                }
            }
            break;
        case ACTION_BLANK:
            if (pkt.getPCR().isValid()) {
                //  - Change PCR packets to AF only
                 pkt.setAdaptationFieldControl(legacy_iso13818_1::TSPacket::AF_AdaptationOnly);
                ccAction = CC_CORRECT_DONT_INCREMENT;
            } else {
                // Null out packet.
                pkt.setPID(NULL_PID);
                pidChanged = true;
                pkt.setAdaptationFieldControl(legacy_iso13818_1::TSPacket::AF_PayloadOnly);
            }
            break;
        default:
            if (pkt.getAdaptationFieldControl() == legacy_iso13818_1::TSPacket::AF_AdaptationOnly) {
                ccAction = CC_CORRECT_DONT_INCREMENT;
            } else {
                // Correct continuity counter.
                ccAction = CC_INCREMENT_AND_CORRECT;
            }
    }

    switch (ccAction) {
        case CC_INCREMENT_AND_CORRECT:
            filterData.m_continuityCounter = (filterData.m_continuityCounter + 1) & 0xf /* @TODO: max CC value. */;
            // Intentionally fall through.
        case CC_CORRECT_DONT_INCREMENT:
            pkt.setContinuityCounter(filterData.m_continuityCounter);
            break;
        default:
            // Do nothing.
            break;
    }

    if (!pidChanged) {
        RestampPtsDts::operator()(speed, packetCount, filterData, tsPacket, indexes);
    }
}

} // namespace trick_mode

} // namespace legacy_abr

#endif
