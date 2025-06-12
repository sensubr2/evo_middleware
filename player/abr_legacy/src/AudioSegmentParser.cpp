/*
 * Copyright (c) 2014: Cisco Systems Ltd 
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any 
 * other associated intellectual property rights are vested in Cisco Systems Ltd and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with Cisco Systems Ltd. Use of this material without an express
 * licence from Cisco Systems Ltd shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "Chunk.h"
#include "PCR.h"
#include "DownloadableSegment.h"

#include "AudioSegmentParser.h"
#include "ID3TagParser.h"

namespace legacy_abr {

AudioSegmentParser::AudioSegmentParser(legacy_abr::ChunkSegmenter &delivererSplitter, bool ID3HeaderStripped) :
    SegmentParserBase(delivererSplitter),
    m_splitter(ID3HeaderStripped) {
}

void AudioSegmentParser::parse(const porting::vector<char> &audioBuffer,
                                  DEPRECATED_ABR_CHUNK_INFO &downloadableSegmentInfo,
                                  bool &isValid)
{
    m_firstPTS.invalidate();
    isValid = false;
    if(!audioBuffer.empty()) {
        if(downloadableSegmentInfo._info.referencePts == DEPRECATED_ABR_PTS_90_KHZ_UNDEFINED) {
            // preprocessing didn't set the referencePts, probably clear content
            bool clearTsContent = audioBuffer[0] == legacy_iso13818_1::SYNC_BYTE;
            if(!clearTsContent) {
                // No TS, assume AAC with an ID3 tag
                LOG_LOW("Using id3::ID3v2Parser to parse the PTS");
                id3::ID3v2Parser parser;
                DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY cb = {const_cast<char*>(&audioBuffer[0]), audioBuffer.size(), NULL, 0, NULL};
                if(parser.parse(cb)) {
                    // has an ID3 tag, get the PTS from that
                    m_firstPTS = parser.getPTS();
                    isValid = true;
                } else {
                    LOG_ERROR("id3::ID3v2Parser Failed to parse the PTS");
                }
            } else {
                unsigned long remainingSize = audioBuffer.size();
                unsigned long offset = 0;
                // find the first TS packet with a PTS value
                while(remainingSize >= legacy_iso13818_1::TS_PACKET_SIZE) {
                    legacy_iso13818_1::TSPacketNonModifiable packet(reinterpret_cast<const unsigned char*>(&audioBuffer[offset]));
                    unsigned short size;
                    unsigned char streamType;
                    legacy_iso13818_1::PCR pts;
                    if(packet.parsePesHeader(&size, &streamType, &pts)) {
                        if(pts.isValid()) {
                            LOG_LOW("Found a valid first PTS.");
                            m_firstPTS = pts;
                            isValid = true;
                            break;
                        }
                    }
                    offset += legacy_iso13818_1::TS_PACKET_SIZE;
                    remainingSize -= legacy_iso13818_1::TS_PACKET_SIZE;
                }
            }
            if(m_firstPTS.isValid()) {
                // update the referencePts now we have found it
                downloadableSegmentInfo._info.referencePts = m_firstPTS.getBase();
            } else {
                isValid = false;
                LOG_ERROR("Cannot get a valid First PTS.");
            }
        } else {
            // preprocessing set the referencePts, probably localised encrypted content but we just want this PTS
            LOG_LOW("Getting First PTS from the preprocessing");
            m_firstPTS = legacy_iso13818_1::PCR(downloadableSegmentInfo._info.referencePts, 0);
            isValid = true;
        }
    } else {
        LOG_ERROR("Audio segment is empty.")
    }


    if (isValid) {
        // update the first PTS in segment info
        downloadableSegmentInfo._firstPTS = m_firstPTS.getBase();
    }
}

legacy_iso13818_1::PCR AudioSegmentParser::getFirstPtsFromParsing() {
    return m_firstPTS;
}

ChunkSegmenter &AudioSegmentParser::getSplitter() {
    return m_splitter;
}

} // namespace legacy_abr {

#endif // #ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

