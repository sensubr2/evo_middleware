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

#ifndef DOWNLOADCOMMON_H
#define DOWNLOADCOMMON_H

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "DownloadM3u8FileParser.h"
#include "M3u8MediaSourceSet.h"
#include "Primitive.h"
#include "DownloadableSegment.h"

namespace legacy_abr {

namespace m3u8 {


class DownloadProgress {
public:
    static const porting::uint64_t m_millisecondsInOneSecond = 1000;
    
    /**
     * Constructor
     * @param receiverCallback The receiver callback structure
     * @param fileParser the current fileparser that is used for downloading
     * @param bitRate The bitrate corresponding to the representation to be downloaded
     * @param systemTime The current system time in ms
     * @param labelledBirRate the current subchannel
     */
    DownloadProgress( const porting::shared_ptr<FileParserBase>& fileParser,
                     const unsigned long systemTimeMs,
                     const porting::string& labelledBitrate);



    /**
     * @brief persistManifest
     * @param functor
     */
    void persistManifest(ProcessTextRepr& functor);

    /**
     * @brief persistPlaylist
     * @param functor
     * @param streamLabel
     */
    void persistPlaylist(ProcessTextRepr& functor, porting::string& streamLabel);

    /**
     * Access the current seek position in ms
     * @return the current seek position
     */
    porting::uint64_t getSeekPositionMs(porting::string labeledBitRate, int segmentNumber = -1);
    
    /**
     * Access the current segment index
     * @return The current segment index
     */
     unsigned int getSegmentIndex() const;
    
    
    /**
     * return the total asset duration as specified by the timeline of the dash xml doc
     * @return the total asset duration as specified by the timeline of the dash xml doc
     */
    unsigned int getTotalAssetDuration() const;


    /**
     * populate an ABR_DOWNLOAD_PROGRESS structure for the PersistFullSegment callback
     * @param[out] abrDownloadProgress The ABR_DOWNLOAD_PROGRESS structure to be populated
     * @param[in] timeNow The current system time in ms
     */
    void populateABRDownloadProgress(DEPRECATED_ABR_DOWNLOAD_PROGRESS &abrDownloadProgress, porting::shared_ptr<DownloadableSegment>& downloadableSegement,
                                     const unsigned long timeNowMs, Chunk::ChunkType type);
    

    
private:
        
    /// The current segment index
    Primitive<unsigned int> m_segmentIndex;
    /// The firts segment seqNumber
    Primitive<unsigned int,0> m_firstSegmentIndex;

    /// The seek pos to the current segment
    Primitive<porting::uint64_t> m_seekPos;
    
    /// Session data - These are set on construction and do not change during the download session
    

    /// The bitrate selected for download
    const Primitive<unsigned int> m_bitRate;
    /// The start time of the download session so we can work out the rate of acquisition
    const Primitive<unsigned long> m_startTimeMs;
    /// The average chunk duration
    Primitive<DurationMs> m_averageChunkDuration;
    /// The total number of chunks in the asset
    Primitive<unsigned int> m_totalObjectsCount;
    /// The duration of the asset that was already downloaded when this session began
    Primitive<DurationMs> m_acquiredDurationAtStart;
    ///
    Primitive<DurationMs> m_currentAcquiredDuration;
    /// A flag indicating that SegmentTimeline info in the mpd is accurate
    Primitive<bool, false> m_accurateTimeline;
    /// The total duration of this asset as calculated from SegmentTimeline
    Primitive<unsigned int> m_totalAssetDuration;

    /// the file parser used in the bufferReceiver
    const porting::shared_ptr<FileParserBase>& m_fileParser;

};

}   // namespace dash

}   // namespace abr

#endif
#endif
