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

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "DownloadProgress.h"
#include "ConsumerCallback.h"
#include "PCR.h"
#include "DownloadableSegment.h"

namespace legacy_abr {

namespace m3u8 {

DownloadProgress::DownloadProgress(const porting::shared_ptr<FileParserBase>& fileParser,
                                   const unsigned long systemTimeMs,
                                   const porting::string& labelledBitrate) :

    m_startTimeMs(systemTimeMs),
    m_fileParser(fileParser) {

    unsigned long startChunk = 0;
    unsigned long endChunk = 0;
    m_fileParser->getSegmentRange(startChunk, endChunk, labelledBitrate);
    m_averageChunkDuration = m_fileParser->getSegmentLengthMs(labelledBitrate);
    m_totalObjectsCount = endChunk - startChunk + 1;
    m_segmentIndex = startChunk;
    m_firstSegmentIndex = startChunk;
    m_totalAssetDuration = m_averageChunkDuration * m_totalObjectsCount;

}


void DownloadProgress::persistManifest(ProcessTextRepr& functor) {
    static_cast<const DownloadM3u8FileParser*>(m_fileParser.get())->toTextFile(functor,DownloadM3u8FileParser::MAIN_MANIFEST);
}

void DownloadProgress::persistPlaylist(ProcessTextRepr& functor, porting::string& streamLabel) {
    static_cast<const DownloadM3u8FileParser*>(m_fileParser.get())->toTextFile(functor,streamLabel,m_segmentIndex);
}


porting::uint64_t DownloadProgress::getSeekPositionMs(porting::string labeledBitRate, int segmentNumber)  {

    DurationMs pos = 0;
    const int lastSegment = (segmentNumber == -1 )
            ? static_cast<const DownloadM3u8FileParser*>(m_fileParser.get())->getLastDownloadedSegment(labeledBitRate)
            : segmentNumber -1;
    if (lastSegment  > -1 ) {
        static_cast<const DownloadM3u8FileParser*>(m_fileParser.get())->getTimeUntilSegment(labeledBitRate,lastSegment+1,pos);
        m_segmentIndex = lastSegment +1;
        m_seekPos = pos;
        m_acquiredDurationAtStart = pos;
        m_currentAcquiredDuration = pos ;
    }
    return pos;

}

unsigned int DownloadProgress::getSegmentIndex() const {
    return m_segmentIndex;
}


unsigned int DownloadProgress::getTotalAssetDuration() const {
    return m_totalAssetDuration;
}



void DownloadProgress::populateABRDownloadProgress(DEPRECATED_ABR_DOWNLOAD_PROGRESS &abrDownloadProgress,
                                                   porting::shared_ptr<DownloadableSegment> &downloadableSegement,
                                                   const unsigned long timeNowMs, Chunk::ChunkType type) {
    
    // Get the total object count
    abrDownloadProgress._totalObjectsCount = m_totalObjectsCount;
    
    m_segmentIndex = downloadableSegement->getSegmentId();
    // Get the number of objects acquired so far in total
    abrDownloadProgress._acquiredObjectsCount = m_segmentIndex + 1 - m_firstSegmentIndex;

    // Calculate the total asset duration
    abrDownloadProgress._totalDurationMs = getTotalAssetDuration();


    // Calculate the asset duration acquired so far in total
    DurationMs segmentDurationMs;
    downloadableSegement->getSegmentDurationMs(segmentDurationMs);
    if (type == Chunk::SEGMENT_VIDEO_END) {
        m_currentAcquiredDuration = m_currentAcquiredDuration +  segmentDurationMs;
    }
    abrDownloadProgress._acquiredDurationMs = m_currentAcquiredDuration;

    // Work out the acquired duration so far this download session
    const unsigned long acquiredDurationThisSessionMs = m_currentAcquiredDuration - static_cast<int>(m_seekPos);
    
    // Calculate the average acquisition rate this session
    const unsigned long maxValue = -1;
    const unsigned long sessionTimeMs = timeNowMs > m_startTimeMs ?
                                  timeNowMs - m_startTimeMs :
                                  maxValue - m_startTimeMs + timeNowMs + 1;
    abrDownloadProgress._acquisitionRate = (acquiredDurationThisSessionMs * m_millisecondsInOneSecond ) / sessionTimeMs;
}


} // namespace dash

} // namespace legacy_abr

#endif
