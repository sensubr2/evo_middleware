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
#ifndef __PACED_DELIVERER_H__
#define __PACED_DELIVERER_H__

#include "BufferDeliverer.h"
#include "DeliveryModeChangeListener.h"
#include "DeliveryPointAcquirer.h"
#include "EcmDetails.h"
#include "ListPopulationProxy.h"
#include "AudioSegment.h"
#include "WebVTTSegment.h"

namespace legacy_abr { 

namespace deliverer {
    class DeliveryClock;
    
namespace paced {
    class SegmentDelivererTest;
    class IsoBmffFileDelivererTest;
    class PacedDelivererTest;
}

/// Indicator for which queue to deliver from next
enum MultiStreamSegmentDeliveryState {
    SEGMENT_NOT_READY,
    SEGMENT_VIDEO_READY,
    SEGMENT_AUDIO_READY,
    SEGMENT_SUBTITLE_READY
};
/**
 * This class is responsible for the timely deliver of data based on its internal timing.
 * There is no public interface on this class (other than the interface exposed by BufferDeliverer).
 * Derive from this class to achieve paced delivery of segments (specified by the template).
 * The derived class shall implement the pure virtual methods of this class to provide the specific 
 * task of delivery of data (the timing of that delivery is the responsibility of this class).
 */
template<typename InstanceType, typename SegmentType, typename StreamDecision>
class PacedDeliverer : public BufferDeliverer, public DeliveryModeChangeListener {
    friend class legacy_abr::deliverer::paced::SegmentDelivererTest;
    friend class legacy_abr::deliverer::paced::IsoBmffFileDelivererTest;
    friend class legacy_abr::deliverer::paced::PacedDelivererTest;
public:
    /**
     * @see {BufferDeliverer::getChunkSegmenter}.
     */
    virtual ChunkSegmenter &getChunkSegmenter();
protected:
    /**
     * Protected constructor only accessible to derived classes.
     * @see BufferDeliverer::BufferDeliverer() for parameter list.
     */
    PacedDeliverer(BaseSystemCounter &systemCounter, BaseBandwidthPolicy &bandwidthPolicy, DeliveryClock &deliveryClock, BaseDeliveryQueue &deliveryQueue, StreamStatistics &streamStatistics, DeliveryMode &deliveryMode, DelivererCallback &callback, const short ptsBurstAdaptationMs, const legacy_iso13818_1::PCR &delayStart);
    /**
     * Use the segmenter to cut the chunk into segments.
     * @todo Consider move back to private and work out a better way of conveying estimatedChunkDuration to derived classes.
     * @param[in] schunk: shared pointer to the chunk.
     */
    virtual void handleChunk(const porting::shared_ptr<Chunk> schunk);
    /**
     * @see BufferDeliverer::discardEverything().
     */
    virtual void discardEverything();
    /**
     * @see BufferDeliverer::flush().
     */
    virtual void flush();
    /**
     * @see BufferDeliverer::assetChanged().
     */
    virtual void assetChanged();
    /**
     * @see {DeliveryModeChangeListener::handleDeliveryModeChanged}.
     */
    virtual bool handleDeliveryModeChanged(const DEPRECATED_ABR_DELIVERY_MODE oldDeliveryMode, const DEPRECATED_ABR_DELIVERY_MODE newDeliveryMode);
    /**
     * @see {DeliveryModeChangeListener::waitForDeliveryModeChangeCompletion}.
     */
    virtual void waitForDeliveryModeChangeCompletion();

protected:
    ///@{
    ///@name Interface for derived classes to provide
    /**
     * Deliver notification to the host app that data is ready.
     */
    void deliverStreamingReady(const typename SegmentType::LIST &s, const typename SegmentType::LIST::iterator &i, const bool followingFlush, const bool followingEcmPsiChange);

    ///@}

    ///@{
    ///@name Implementation of interface required by BufferDeliverer base class.
    /**
     * Paced delivery will work on any items in the segment list.
     */
    virtual void work();
    /**
     * Calculate how much time there is until the first segment is to be delivered and sleep for that time.
     * @return true If the calling thread slept during this call, false if it returned immediately.
     */
    virtual bool rest();
    /**
     * Log some stats about the queue.
     */
    virtual void tick();
    /**
     * Before the thread exits, release all of the segments so that memory is released back to the host app.
     */
    virtual void handleThreadExit();
    ///@}
    /**
     * Calculate the duration of the buffer and update the base class.
     * @param pendingBufferDurationToRemove The amount of ms to remove from the pending buffer durations.
     */
    void updateBufferDuration(const DurationMs pendingBufferDurationToRemoveMs = 0);

    /**
     * Get the currently acknowledged delivery mode.
     * @return The current delivery mode.
     */
    DEPRECATED_ABR_DELIVERY_MODE getAcknowledgedDeliveryMode() const;

    /**
     * Return a reference to the segment list.
     * @return A reference to the segment list.
     */
    const typename SegmentType::LIST &getSegmentsList() const;

    /**
     * Indicates whether or not the time of the first item in the list has elapsed.
     *
     * The logic controlling this is two-fold:
     * 1) decide if enough of the stream is available to allow streaming to begin
     * 2) if the stream is ready, is the time of the first segment now in the past?
     *
     * The decision about the stream is made through a separate (template) interface.
     * As the object behind this interface may change, this function is not const.
     * @param[in] s The segment against which the decision is made.
     * @return true if the segment can be delivered.
     */
    bool isReadyToDeliverSegment(const typename SegmentType::LIST::iterator &s);

    /**
     * Access for derived classes to the SystmCounter
     * @return The system counter
     */
    BaseSystemCounter &getSystemCounter() const;

    ///Used for splitting incoming Chunk objects into segments
    typename SegmentType::GENERATOR m_segmenter;

private:
    /**
     * Used to determine if we should be delivering the next chunk. Useful following missing chunks where we estimate the duration.
     * @return Whether we should now be delivering content from the next chunk.
     */
    bool shouldBeDeliveringNextChunk() const;

    /**
     * A reference to the sessions delivery mode as seen by the host app.
     */
    const DeliveryMode &m_deliveryMode;

    /* 
     * The currently acknowledged delivery mode.
     */
    Primitive<DEPRECATED_ABR_DELIVERY_MODE, DEPRECATED_ABR_DELIVERY_MODE_NOT_DELIVERING> m_acknowledgedDeliveryMode;

    enum DeliveryPointTimeSelector{
        /// The calculation for whether to deliver the next segment should be 
        /// based on the delivery point acquirer initialization time.
        USE_DELIVERY_POINT_PRESENTATION_TIME,
        /// The calculation for whether to deliver the next segment should be
        /// based on the timestamp of the first segment.
        USE_FIRST_SEGMENT_PRESENTATION_TIME
    };

    ///Indicates if we should use the first segment or the delivery clock point in deciding if a segment is deliverable.
    Primitive<DeliveryPointTimeSelector, USE_DELIVERY_POINT_PRESENTATION_TIME> m_deliveryPointTimeSelector;

    /**
     * Typedef for the type of the delivery point acquirer.
     */
    typedef DeliveryPointAcquirer<StreamDecision, SegmentType> DeliveryPointAcquirerType;

    /**
     * Updates the next PCR to sleep until.
     */
    void updateNextSleepPcr();

    /**
     * Take the first segment from the queue and check if it is ready for delivery.
     * If it is and the host application is RUNNING then deliver the segment.
     * If it is but the host application is DISCARDING and the buffer is full then discard the segment.
     * @return true if there is more data to deliver, false if end-of-stream or error.
     */
    bool deliverFirstSegment();
    /**
     * Release the segment specified.
     */
    void releaseSegment(SegmentType &s);
    /**
     * Release all of the segments in the queue.
     */
    void releaseSegments();
    /**
     * Calculate the PCR of the delivery time of a missing chunk.
     */
    void calculateMissingChunkSleepPcr();

    /**
     * Prepare the deliverer for delivery of a new section of content.
     */
    void prepareForNewDelivery();

    ///The system counter to use.
    BaseSystemCounter &m_systemCounter;
    ///Determines whether or not enough data is available to begin delivery
    DeliveryPointAcquirerType m_deliveryPointAcquirer;
    ///Time-ordered queue of segments for delivery
    ListPopulationProxy<typename SegmentType::LIST> m_segments;
    ///Time-ordered queue of audio segments for delivery
    ListPopulationProxy<paced::AudioSegment::LIST> m_audioSegments;
    Primitive<DurationMs> m_audioBufferLevel;
    ///Time-ordered queue of subtitle segments for delivery
    ListPopulationProxy<paced::WebVTTSegment::LIST> m_subtitleSegments;
    ///Number of distinct streams held in the queue (i.e. number of EOS)
    unsigned long m_streamCount;
    ///The delay start value.
    const legacy_iso13818_1::PCR m_delayStart;
    ///Indicates whether the host has handled the very start of each stream of data or not
    Primitive<bool> m_hostHasHandledStartOfData;
    ///The PCR we shall sleep until when resting.
    legacy_iso13818_1::PCR m_nextSleepPcr;
    ///A flag to indicate if the next sleep PCR is a missed chunk.
    Primitive<bool> m_nextSleepPcrIsMissedChunk;
    ///A flag to indicate if we have found some data yet.
    Primitive<bool> m_dataFound;
    ///A flag to indicate if any data has been found since the last seek.
    Primitive<bool> m_dataFoundSinceFlush;
    ///A flag to indicate that the next streaming ready callback is after a flush request.
    Primitive<bool> m_streamingReadyFollowsFlush;
    ///A flag to indicate if we should discard a gop to allow content delivery.
    Primitive<bool> m_discardGopToBeginDelivery;
    ///The current chunk being delivered from (stored to log only chunk switch).
    const Chunk *m_currentChunkPtr;
    /// Details about the last presented ECM.
    EcmDetails m_lastDeliveredEcmDetails;
    /// A mutex for signalling m_deliveryModeChangedAcknowledgementCondition.
    porting::mutex m_deliveryModeChangedAcknowledgementMutex;
    /// A mutex to make the deliverer synchronous for delivery mode changes.
    porting::condition m_deliveryModeChangedAcknowledgementCondition;
    
    /// The maximum amount of time to sleep for before waking in for delivery.
    static const int m_minimumWakeupIntervalMs;
    ///pointer to the previous chunk (if applicable).
    porting::shared_ptr<Chunk> m_previousChunkPointer;
    // Used to measure the elapsed time since the delivery clock was paused (if NULL, hasn't been paused).
    porting::auto_ptr<ElapsedSystemTime> m_elapsedTimeSinceDelivererPaused;
    // If not NULL, this is the duration of the last burst
    porting::auto_ptr<DurationMs> m_burstDurationMs;
    // The value of the buffer in Ms when we started to delivering.
    Primitive<unsigned long> m_initialBufferingAmountMs;
    // Functor to be added to StreamStatistics for updating InitialBufferingAmountMs
    porting::shared_ptr<UpdaterFunctor> m_initialBufferingAmountMsUpdater;
    // Functor to be added to StreamStatistics for updating downloadedChunkNoUpdater
    porting::shared_ptr<UpdaterFunctor> m_downloadedChunkNoUpdater;
    // Functor to be added to StreamStatistics for updating downloadedChunkSize
    porting::shared_ptr<UpdaterFunctor> m_downloadedChunkSizeUpdater;
    // Functor to be added to StreamStatistics for updating downloadedChunkObservedBitrate
    porting::shared_ptr<UpdaterFunctor> m_downloadedChunkObservedBitrateUpdater;
    // Functor to be added to StreamStatistics for updating decoderChunkNoUpdater
    porting::shared_ptr<UpdaterFunctor> m_decoderChunkNoUpdater;
    // Functor to be added to StreamStatistics for updating decoderChunkSizeUpdater
    porting::shared_ptr<UpdaterFunctor> m_decoderChunkSizeUpdater;
    // Functor to be added to StreamStatistics for updating decoderChunkBitrateUpdater
    porting::shared_ptr<UpdaterFunctor> m_decoderChunkBitrateUpdater;
    // Functor to be added to StreamStatistics for updating decoderChunkObservedBitrate
    porting::shared_ptr<UpdaterFunctor> m_decoderChunkObservedBitrateUpdater;
    
    /**
     * @returns the earliest PCR from the three segments given (end iterators are treated as invalid PCR values)
     * @param video Iterator into m_segments
     * @param audio Iterator into m_audioSegments
     * @param subtitles Iterator into m_subtitlesSegments
     */
    legacy_iso13818_1::PCR getSegmentPCR(const typename SegmentType::LIST::iterator video, const paced::AudioSegment::LIST::iterator audio, const paced::WebVTTSegment::LIST::iterator subtitles);
    /**
     * @returns the earliest PCR from the front of the three segment lists
     */
    legacy_iso13818_1::PCR getFrontSegmentPCR();

    /**
     * Compares the segment delivery time to the given checkTime for the entry from each segment list
     * @returns a state enum indicating which list, if any, should be used for delivery next
     * @param checkTime Delivery time to compare to
     * @param video Iterator into m_segments
     * @param audio Iterator into m_audioSegments
     * @param subtitles Iterator into m_subtitlesSegments
     */
    MultiStreamSegmentDeliveryState getSegmentStatus(const legacy_iso13818_1::PCR& checkTime, const typename SegmentType::LIST::iterator video, const paced::AudioSegment::LIST::iterator audio, const paced::WebVTTSegment::LIST::iterator subtitles);
    /**
     * Compares the segment delivery time to the given checkTime for the front of the three segment lists
     * @returns a state enum indicating which list, if any, should be used for delivery next
     * @param checkTime Delivery time to compare to
     */
    MultiStreamSegmentDeliveryState getFrontSegmentStatus(const legacy_iso13818_1::PCR& checkTime);

    /**
     * Handles all the delivery logic for the different types of video segments
     * @param continueDelivery set to false if delivery should end
     * @param nextSleepPcrNeedsUpdating set to true if the next sleep Pcr needs to be updated
     * @returns true to signal discarding all segments
     */
    bool deliverVideoSegment(bool &continueDelivery, bool &nextSleepPcrNeedsUpdating);
};

} // namespace deliverer
} // namespace abr

#include "PacedDelivererInline.h"

#endif
