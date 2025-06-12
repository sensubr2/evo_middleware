/*
* Copyright (c) 2014: Cisco Systems Limited
*
* P R O P R I E T A R Y  &  C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with any
* other associated intellectual property rights are vested in Cisco Systems Limited and
* may not be used except in accordance with the terms of the licence that you
* have entered into with Cisco Limited. Use of this material without an express
* licence from Cisco Systems Limited shall be an infringement of copyright and any other
* intellectual property rights that may be incorporated with this material.
*
* $Id: $
*/


#ifndef STREAM_SELECTION_INTERFACE
#define STREAM_SELECTION_INTERFACE

#include "ExtMediaStreamData.h"
#include "PCR.h"

namespace legacy_abr {

/// Interface for ChunkPreprocessor to pass information back to BufferReceiver
class ISelectedStreamPublishingInterface {
public:
    /**
     * After streams have been selected or de-selected by the Host app, this call passes the selection information back to the downloader
     * @param extMediaData Array of streams, with their selected flag updated
     */
    virtual void passSelectedStreams(porting::vector<ExtMediaStreamData>& extMediaData) = 0;
    
    /**
     * If the first available video segment and first available audio/subtitle segment have no overlapping timing information
     * This call can be made to request a different subtitle segment is acquired
     * @param labelledBitrate The label for the audio/subtitle stream
     * @param segmentId The audio/subtitle segment that was tested
     * @param offByMs The difference that must be corrected for
     * @returns true if another segment is being acquired
     */
    virtual bool ptsOutOfSync(const porting::string& labelledBitrate, const unsigned long segmentId, const DurationMs offByMs) = 0;

    /**
     * If the first available video segment and an available audio/subtitle segment have been found to be synced
     * Downloader can update tracking for future downloads based on this information
     * @param labelledBitrate The label for the audio/subtitle stream
     * @param offByMs The difference from a perfect sync
     * @param droppedDuration The amount of downloaded segments that were dropped before sync was found
     */
    virtual void syncedStreamPts(const porting::string& labelledBitrate, const DurationMs offByMs, const DurationMs droppedDuration) = 0;

    /**
     * Provides information about PTS values for chunks delivered from Preprocessor
     * Downloader can update tracking for future downloads based on this information
     * @param labelledBitrate The label for the audio/subtitle stream
     * @param pts The most recent starting PTS for a delivered chunk in this stream
     */
    virtual void deliveredPTS(const porting::string& labelledBitrate, const legacy_iso13818_1::PCR& pts) = 0;

    /**
     * Notifies the downloader that syncing has failed and needs to be kicked/flushed
     */
    virtual void triggerStuckNotification() = 0;

};

} //abr


#endif
