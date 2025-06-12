/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "Chunk.h"
#include "PCR.h"
#include "DownloadableSegment.h"

#include "AudioSegmentParser.h"
#include "ID3TagParser.h"
#include "TSPacketNonModifiable.h"
#include "TSPacketSC.h"

namespace abr {

AudioSegmentParser::AudioSegmentParser(abr::ChunkSegmenter &delivererSplitter, bool ID3HeaderStripped) :
    SegmentParserBase(delivererSplitter),
    m_splitter(ID3HeaderStripped) {
}

void AudioSegmentParser::parse(const ScatterCursor &cursor,
                                  ABR_CHUNK_INFO &downloadableSegmentInfo,
                                  bool &isValid,
                                  bool isFirstSegment)
{
    ScatterCursor audioBuffer = cursor;

    m_firstPTS.invalidate();
    isValid = false;
    if(audioBuffer.getRemainingBytes() > 0) {
        bool clearTsContent = ((*audioBuffer.getCurrentAddress()) == iso13818_1::SYNC_BYTE);
        if(downloadableSegmentInfo._info.referencePts == ABR_PTS_90_KHZ_UNDEFINED) {
            if(!clearTsContent) {
                // No TS, assume AAC with an ID3 tag
                id3::ID3v2Parser parser;
                if (parser.hasID3Tag(audioBuffer)) {
                    LOG_LOW("Using id3::ID3v2Parser to parse the PTS");
                    if(parser.parse(audioBuffer)) {
                        // has an ID3 tag, get the PTS from that
                        m_firstPTS = parser.getPTS();
                        isValid = true;
                    } else {
                        LOG_ERROR("id3::ID3v2Parser Failed to parse the PTS");
                    }
                } else {
                    LOG_LOW("No TS sync byte and failed to find ID3 tag");
                }
            } else {
                while(audioBuffer.getRemainingBytes() >= iso13818_1::TS_PACKET_SIZE) {
                    iso13818_1::TSPacketSC packet(audioBuffer);
                    unsigned short size;
                    unsigned char streamType;
                    iso13818_1::PCR pts;
                    if(packet.parsePesHeader(&size, &streamType, &pts)) {
                        if(pts.isValid()) {
                            LOG_LOW("Found a valid first PTS.");
                            m_firstPTS = pts;
                            isValid = true;
                            break;
                        }
                    }
                    audioBuffer.move(iso13818_1::TS_PACKET_SIZE);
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
            m_firstPTS = iso13818_1::PCR(downloadableSegmentInfo._info.referencePts, 0);
            isValid = true;
        }
        if (clearTsContent) {
            // get the pat and pmt info
            ScatterCursor patpmtSearch = cursor;
            StreamAnalysisData saData;
            while (!saData.isPmtDiscovered() && patpmtSearch.getRemainingBytes() >= iso13818_1::TS_PACKET_SIZE) {
                ScatterListEntry sle = patpmtSearch.getContiguousBlock();
                unsigned char* cursorStart = const_cast<unsigned char*>(sle.m_basePointer);
                saData.analyse(cursorStart, static_cast<size_t>(sle.m_length));
                if (saData.isPmtDiscovered()) {
                    downloadableSegmentInfo._pmt = cursorStart + saData.getPmtByteOffset();
                    // This doesnt really hold up if the PMT is greater than 1 packet
                    // I believe this is one of our input constraints, and we assume this elsewhere in the code
                    downloadableSegmentInfo._pmtLength = iso13818_1::TS_PACKET_SIZE;
                    downloadableSegmentInfo._pat = cursorStart + saData.getPatByteOffset();
                    downloadableSegmentInfo._patLength = iso13818_1::TS_PACKET_SIZE;
                }
                patpmtSearch.move(sle.m_length);
            }
        }
    } else {
        LOG_ERROR("Audio segment is empty.")
    }


    if (isValid) {
        // update the first PTS in segment info
        downloadableSegmentInfo._firstPTS = m_firstPTS.getBase();
    }
}

iso13818_1::PCR AudioSegmentParser::getFirstPtsFromParsing() {
    return m_firstPTS;
}

ChunkSegmenter &AudioSegmentParser::getSplitter() {
    return m_splitter;
}

} // namespace abr // LCOV_EXCL_LINE

#endif // #ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

