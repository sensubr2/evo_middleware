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

namespace legacy_abr {

struct ConsumerStatusCallback;

class StreamStatistics;
struct UpdaterFunctor{
    UpdaterFunctor():m_streamStatistics(NULL),m_isValid(true){}
    virtual void operator()(DEPRECATED_ABR_FEEDBACK_DETAIL& m_feedback)=0;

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
     * Modify the buffer level by the given number of milliseconds.
     * If the adjustment provided is positive then the buffer is increased, 
     * else it is decreased.
     * @param adjustment The adjustment to the buffer in milliseconds.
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
    void setCurrentSegmentId(const unsigned long currentSegmentId, const legacy_iso13818_1::PCR &firstPcrInSegment);

    /**
     * Return the current playback position.
     * The playback data returned by reference is the id of the current segment,
     * the first PCR in the segment and the most recently delivered PCR value.
     * @param[out] currentSegmentId The current segment ID being played back.
     * @param[out] firstPcrInSegment The first PCR in the segment.
     */
    void getCurrentPlaybackPosition(unsigned long &currentSegmentId, legacy_iso13818_1::PCR &firstPcrInSegment) const;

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
     */
    void setLastSegmentBitrate(const BitsPerSecond bitrate);

    /**
     * Set the uri of the active subchannel
     * @param uri The uri of the subchannel currently in use by BufferReceiver
     */
    void setActiveUri(const porting::string &uri);
   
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
    bool removeUpdaterFuctor(porting::shared_ptr<UpdaterFunctor> updaterFunctor);

    /**
     * type for the updateFunctors List.
     */
    typedef porting::list<porting::shared_ptr<UpdaterFunctor> > UpdateFuctorsList;


private:
    /// Feedback detail published to the client.
    DEPRECATED_ABR_FEEDBACK_DETAIL m_feedback;
    /// The id of the current segment.
    Primitive<unsigned long> m_currentSegmentId;
    /// The first pcr in the segment.
    legacy_iso13818_1::PCR m_firstPcrInSegment;
    /// The current pcr being played out.
    legacy_iso13818_1::PCR m_currentPcr;
    /// List of functors to be called for obtaning the stats.
    UpdateFuctorsList m_updaterFunctors;
    /* Active Subchannel URI to assemble into the active playlist URI list
     * this will need expanding when multiple streams are implemented */
    porting::string m_activeSubchannelUri;
};

} // namespace abr

#endif
