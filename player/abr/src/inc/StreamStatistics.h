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
#ifndef STREAMSTATISTICS_H
#define STREAMSTATISTICS_H

#include "PCR.h"
#include "Primitive.h"
#include "StreamTypeMap.h"

namespace abr {

struct ConsumerStatusCallback;

class StreamStatistics;
struct UpdaterFunctor{
    UpdaterFunctor():m_streamStatistics(NULL),m_isValid(true){}
    virtual void operator()(ABR_FEEDBACK_DETAIL& m_feedback)=0;

    bool operator == (const UpdaterFunctor& other )const{
        return this == &other;
    }
    bool operator != (const UpdaterFunctor& other )const{
         return !(*this == other);
    }
    void setStreamStatistics(StreamStatistics* streamStatistics){
        m_streamStatistics = streamStatistics;
    }

    virtual ~UpdaterFunctor(){}
    StreamStatistics* m_streamStatistics;
    bool m_isValid;
};

/**
 * Provides a publication point for each of the exposed stream statistics 
 * allowing querying.
 */
class StreamStatistics : private porting::noncopyable, private NotAllocatable {
public:
    StreamStatistics();

    /**
     * Set the current duration of the ABR buffer.
     * @param duration The duration in milliseconds.
     */
    void setBufferDuration(const DurationMs duration);

    /**
     * Return the current duration of the ABR buffer.
     * @return The ABR buffer duration in milliseconds.
     */
    DurationMs getBufferDuration() const;

    /**
     * Modify the buffer level by the given number of bytes.
     * If the adjustment provided is positive then the buffer is increased, 
     * else it is decreased.
     * @param adjustment The adjustment to the buffer in bytes.
     */
    void adjustBufferLevel(const long adjustment);

    /**
     * Set the most recently observed download bitrate.
     * @param bitrate The bitrate of the most recent download.
     */
    void setObservedBitrate(const BitsPerSecond bitrate);

    /**
     * Set the ID of the current segment being played out, along with its 
     * corrected PCR start value.
     * @param currentSegmentId The ID of the current segment.
     * @param firstPcrInSegment The first PCR in the current segment.
     */
    void setCurrentSegmentId(const unsigned long currentSegmentId, const iso13818_1::PCR &firstPcrInSegment);

    /**
     * Return the current playback position.
     * The playback data returned by reference is the id of the current segment,
     * the first PCR in the segment and the most recently delivered PCR value.
     * @param[out] currentSegmentId The current segment ID being played back.
     * @param[out] firstPcrInSegment The first PCR in the segment.
     */
    void getCurrentPlaybackPosition(unsigned long &currentSegmentId, iso13818_1::PCR &firstPcrInSegment) const;

    /**
     * Set the ID of the current segment being played out, along with its 
     * corrected PCR start value.
     * @param currentSegmentId The ID of the current segment.
     */
    void setCurrentSegmentId(const unsigned long currentSegmentId);

    /**
     * Return the current segment id being played out.
     * @return The current segment ID being played out.
     */
    unsigned long getCurrentSegmentId() const;

    /**
     * Set the bitrate of the of the current segment being delivered.
     * @param bitrate The bitrate of the segment currently being delivered.
     * @return true if the labelled bitrate changed. False otherwise.
     */
    bool setLastSegmentBitrate(const BitsPerSecond bitrate);

    /**
     * Set the uri of the active subchannel for ABR_STREAM_VIDEO
     * @param uri The uri of the subchannel currently in use by BufferReceiver
     */
    void setActiveUri(const porting::string &uri);

    /**
     * Sets the active subchannel uri for the specified stream
     * @param uri The uri of the subchannel currently in use
     * @param streamType The type of stream
     * @param streamId The stream id reported in the refresh subchannels callback
     */
    void setActiveUri(const porting::string &uri, ABR_STREAM_TYPE streamType, porting::uint16_t streamId);

    /**
     * Resets the active subchannel uri for the specified stream, will not be included in the statistics reporting
     * @param streamType The type of stream to clear
     */
    void clearActiveUri(ABR_STREAM_TYPE streamType);

    /**
     * Set the attained playback speed
     * @param attainedPlaybackSpeed Currently attained playback speed.
     */
    void setAttainedPlaybackSpeed(const int attainedPlaybackSpeed);

    /**
     * Set the acquired byte count
     * @param acquiredBytes Total number of acquired bytes
     */
    void setAcquiredByteCount(const unsigned long acquiredBytes);

    void setDownloadedChunkInfo(unsigned long chunkNo, unsigned long chunkSize, unsigned long chunkBitrate);

    void setDecoderChunkInfo(unsigned long chunkNo, unsigned long chunkSize, unsigned long chunkBitrate, unsigned long chunkLabelledBitrate);

    /**
     * Expose the given statistics to the client.
     * @param c The callback interface to use.
     */
    void exposeStats(ConsumerStatusCallback *c);

    /**
     * Clear reported stream statistics.
     * @param c The callback interface to use.
     */
    void reset(ConsumerStatusCallback *const c);

    /**
     * Add a functor to be called when exposing the stats to the host app.
     * @param updaterFunctor fuctor to be added.
     */
    void addUpdaterFunctor(porting::shared_ptr<UpdaterFunctor> updaterFunctor);

    /**
     * Remove a functor from  the list of functors to be called when exposing the stats to the host app.
     * @param updaterFunctor fuctor to be removed.
     */
    bool removeUpdaterFunctor(porting::shared_ptr<UpdaterFunctor> updaterFunctor);

    /**
     * type for the updateFunctors List.
     */
    typedef porting::list<porting::shared_ptr<UpdaterFunctor> > UpdateFunctorsList;

    /**
     * Identify if the observed bitrate has changed. */
    bool hasObservedBitrateChanged();

    /**
     * Add a received custom private header to the list to be sent in the next statistics upload
     * @param streamType The type of stream
     * @param privateHeader The name of the header to be stored
     * @param value The value of the header
     */
    void addPrivateHeader(ABR_STREAM_TYPE streamType, const porting::string &privateHeader, const porting::string &value);

    /*
    * Set active segment range per stream type
    * @param segmentRanges holds segment range [start-end] and validity of the same
    * @param streamCount number of streams[A/V/S]
    */
    void setCurrentSegmentRange(const ABR_SEGMENT_RANGE *segmentRanges, int streamCount);

    /*
    * Set download time taken for stream segment
    * @param streamType The type of stream
    * @param elapsedTime Time taken in download
    */
    void setDownloadElapsedTimePerStream(ABR_STREAM_TYPE streamType, DurationMs elapsedTime);

    /*
    * Set Playlist Stats taken for manifest file
    * @param playlistStats of playing service
    */
    void setPlaylistStats(ABR_PLAYLIST_STATS playlistStats);
private:
    /// Feedback detail published to the client.
    ABR_FEEDBACK_DETAIL m_feedback;
    /// The id of the current segment.
    Primitive<unsigned long> m_currentSegmentId;
    /// The first pcr in the segment.
    iso13818_1::PCR m_firstPcrInSegment;
    /// The current pcr being played out.
    iso13818_1::PCR m_currentPcr;
    /// List of functors to be called for obtaning the stats.
    UpdateFunctorsList m_updaterFunctors;
    /// Current attained playback speed.
    Primitive<int> m_attainedPlaybackSpeed;

    typedef StreamTypeMap<porting::pair<porting::string, porting::uint16_t> > StreamUriMap;
    typedef StreamTypeMap<porting::vector<porting::pair<porting::string, porting::string> > > StreamPrivateHeaderMap;
    /**
     * Active Subchannel URI map to assemble into the active playlist URI list
     * Allows multiple streams to be active at once
     */
    StreamUriMap m_activeStreamUri;

    /**
     * Private header map to assemble the playlist private header list.
     */
    StreamPrivateHeaderMap m_streamPrivateHeaders;

    /// Flag indicating if the observed bitrate has changed since the last report.
    Primitive <bool, false> m_bitrateChanged;

    /**
     * Create a list of headers for the statistics to be sent to the registered clients.
     * @param headers a vector containing the headers to create in to a list
     * @return a pointer to the head of the singerly linked list of headers.
     */
    ABR_FEEDBACK_HEADER* createHeaderList(porting::vector<porting::pair<porting::string, porting::string> >& headers);

    /**
     * Free the header list that was sent in the stastics.
     * @param headers Pointer to the top of the headers list
     */
    void freeHeaderList(ABR_FEEDBACK_HEADER *headers);
};

} // namespace abr

#endif
