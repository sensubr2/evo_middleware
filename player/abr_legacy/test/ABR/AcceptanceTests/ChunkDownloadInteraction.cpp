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

#include "CancelDownloadExpectation.h"
#include "ChunkDownloadInteraction.h"
#include "DownloadCyclicObjectExpectation.h"
#include "EndOfChunkExpectation.h"
#include "FreeCyclicObjectExpectation.h"
#include "HandleDataExpectation.h"
#include "Sequence.h"
#include "SetRequestTimeoutExpectation.h"
#include "StartOfChunkExpectation.h"

namespace abr {
namespace test {

std::string formatSegmentNumber(const unsigned long chunkNumber) {
    char tmp[16];
    ::sprintf(tmp, "%08X", chunkNumber);
    return std::string(tmp);
}

ChunkDownloadInteraction::ChunkDownloadInteraction(const std::string &baseURI, const std::string &subchannel, const unsigned long chunkNumber, const ABR_DOWNLOAD_STATUS downloadResult, const TsGenerator::Detail *const ts, const int isDataDelivered, const int requestTimeout) 
: m_requestURI(baseURI + "/" + subchannel + "/" + formatSegmentNumber(chunkNumber) + ".ts") 
, m_ts(ts)
, m_downloadResult(downloadResult)
, m_isDataDelivered(isDataDelivered)
, m_requestTimeout(requestTimeout) {
}

ChunkDownloadInteraction::~ChunkDownloadInteraction() {
    delete m_ts;
}

Expectation * ChunkDownloadInteraction::addToSequence(abr::test::Sequence *sequence) {
    //first set the timeout for the chunk
    sequence->addNetworkFacingEvent(new SetRequestTimeoutExpectation(m_requestTimeout));
    //then the chunk is requested
    DownloadCyclicObjectExpectation *chunk = new DownloadCyclicObjectExpectation(m_requestURI);
    if(m_downloadResult == ABR_DOWNLOAD_COMPLETE) {
        chunk->setReturnCode(ABR_DOWNLOAD_COMPLETE);
        ABR_CIRCULAR_BUFFER_ENTRY entry;
        ::memset(&entry, 0, sizeof(entry));
        if(m_ts != 0) {
            entry.p_buff = const_cast<char *>(reinterpret_cast<char *>(m_ts->m_ts->operator unsigned char *()));
            entry.buff_length = m_ts->m_ts->size() * iso13818_1::TS_PACKET_SIZE;
        }
        chunk->setEntry(entry);
        sequence->addNetworkFacingEvent(chunk);
        if(m_isDataDelivered > 0) {
            if(!m_ts->m_requiresDemux) {
                //passing info is only safe whilst pointers are compared ... when more validation is added
                //this needs to become a member of something to ensure its lifetime is correct
                ABR_CHUNK_INFO info;
                //there is a start of chunk callback with valid chunk info structure
                sequence->addDemuxFacingEvent(new StartOfChunkExpectation(&info));
                for(TsGenerator::Detail::S::const_iterator n = m_ts->m_segments.begin();n!=m_ts->m_segments.end();++n) {
                    const TsGenerator::Detail::Segment &s = *n;
                    //one callback per segment
                    sequence->addDemuxFacingEvent(new HandleDataExpectation(s.m_pcr, s.m_packetCount));
                }
            } else {
                for(TsGenerator::Detail::S::const_iterator n = m_ts->m_segments.begin();n!=m_ts->m_segments.end();++n) {
                    const TsGenerator::Detail::Segment &s = *n;
                    //one callback per segment
                    sequence->addDemuxFacingEvent(new HandleDataExpectation(s.m_pcr, 0));
                }
            }
            //end of chunk callback
            sequence->addDemuxFacingEvent(new EndOfChunkExpectation);
        } else if(m_isDataDelivered == 0) {
            //passing info is only safe whilst pointers are compared ... when more validation is added
            //this needs to become a member of something to ensure its lifetime is correct
            ABR_CHUNK_INFO info;
            //there is a start of chunk callback with valid chunk info structure
            sequence->addDemuxFacingEvent(new StartOfChunkExpectation(&info));
            ///@HACK!!!! Need to link this to guarded event below?
            sequence->addStop(5960);
        }
        //finally, the memory allocated in the download is freed.
        sequence->addDemuxFacingEvent(new FreeCyclicObjectExpectation(entry));
    } else {
        chunk->setReturnCode(m_downloadResult);
        sequence->addNetworkFacingEvent(chunk, m_downloadResult == ABR_DOWNLOAD_CANCELLED);
        if(m_downloadResult == ABR_DOWNLOAD_CANCELLED) {
            sequence->addNetworkFacingEvent(new CancelDownloadExpectation);
        }
    }
    return chunk;
}

} //namespace test
} //namespace abr

