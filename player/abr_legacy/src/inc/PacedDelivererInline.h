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
#ifndef PACEDDELIVERERINLINE_H
#define PACEDDELIVERERINLINE_H

#include "PacedDeliverer.h"

#include "AbrCommon.h"
#include "Chunk.h"
#include "DownloadableSegment.h"
#include "Segment.h"
#include "SystemCounter.h"
#include "Casts.h"

static const int AUDIO_DELAY = 0; ///< allow audio to be delivered earlier than expected time (positive = earlier)
static const DurationMs AUDIO_LOW_WATERMARK = 5000; ///< arbitrary point to signal audio buffer depleted (not used for much)
static const DurationMs SUBTITLE_HIGH_WATERMARK = 200000; ///< arbitrary point to start freeing data while video data is missing

namespace legacy_abr { 
namespace deliverer {

template<typename InstanceType, typename SegmentType, typename StreamDecision>
const int PacedDeliverer<InstanceType, SegmentType, StreamDecision>::m_minimumWakeupIntervalMs = 100;

struct NullConsumerStatusCallback : public ConsumerStatusCallback
{
    virtual void handleStatusNotification(const DEPRECATED_ABR_STATUS status) {}
    virtual void handleStatistics(DEPRECATED_ABR_FEEDBACK_DETAIL &feedback) {}
    virtual int checkUrlProximity(const char *url, int *localThreshold) { return 0; }
    virtual DEPRECATED_ABR_HANDLE_PROXIMITY_CHANGE_RETURNS handleProximityChange(const int oldProximity, const int newProximity) { return DEPRECATED_ABR_HANDLE_PROXIMITY_CHANGE_CONTINUE_PLAYBACK; }
};

// we don't want to tell the host that the audio or subtitle queue is empty, only notify on empty video/audio queue
extern NullConsumerStatusCallback emptyPacedDelivererQueueCallback;

template<typename InstanceType, typename SegmentType, typename StreamDecision>
PacedDeliverer<InstanceType, SegmentType, StreamDecision>::PacedDeliverer(
    BaseSystemCounter &systemCounter, 
    BaseBandwidthPolicy &bandwidthPolicy, 
    DeliveryClock &deliveryClock,
    BaseDeliveryQueue &deliveryQueue, 
    StreamStatistics &streamStatistics, 
    DeliveryMode &deliveryMode, 
    DelivererCallback &callback, 
    const short ptsBurstAdaptationMs, 
    const legacy_iso13818_1::PCR &delayStart)
    : BufferDeliverer(bandwidthPolicy, deliveryClock, deliveryQueue, streamStatistics, callback)
    , m_segmenter(delayStart)
    , m_deliveryMode(deliveryMode)
    , m_systemCounter(systemCounter)
    , m_deliveryPointAcquirer(legacy_iso13818_1::PCR(0) /* seek pcr offset in chunk */, ptsBurstAdaptationMs)
    , m_segments(callback)
    , m_audioSegments(emptyPacedDelivererQueueCallback)
    , m_subtitleSegments(emptyPacedDelivererQueueCallback)
    , m_streamCount(0)
    , m_delayStart(delayStart)
    , m_currentChunkPtr(0){
    //, m_feedbackUpdater(m_segments) {
    deliveryMode.addListener(*this);

    //
    // inheriting from the updaterFucntor to give the necesary scope
    // for doing the update of the information
    //
    //----------------------------------------------------------------------------------------//
    // Base class for the rest of functors
    class ChunkInfoUpdater: UpdaterFunctor{
    public:
        ChunkInfoUpdater(ListPopulationProxy<typename SegmentType::LIST>& segments):m_segments(segments){}
        ListPopulationProxy<typename SegmentType::LIST>& m_segments;
    };

    //----------------------------------------------------------------------------------------//
    class InitialBufferingAmountMsUpdater: UpdaterFunctor{
    public:
        InitialBufferingAmountMsUpdater(Primitive<unsigned long>& value):m_value(value){}
        void operator()(DEPRECATED_ABR_FEEDBACK_DETAIL& m_feedback){
            m_feedback._initialBufferingAmountMs = m_value;
        }
        const Primitive<unsigned long>& m_value;
    };
    m_initialBufferingAmountMsUpdater.reset((UpdaterFunctor*)new InitialBufferingAmountMsUpdater(m_initialBufferingAmountMs));
    // adding the actual updater to the list of updater to becalled by streamStatictics when exposing itsef to the host app.
    streamStatistics.addUpdaterFunctor(m_initialBufferingAmountMsUpdater);

    //----------------------------------------------------------------------------------------//

    class DownloadedChunkNoUpdater: ChunkInfoUpdater{
    public:
        DownloadedChunkNoUpdater(ListPopulationProxy<typename SegmentType::LIST>& segments):ChunkInfoUpdater(segments){}
        void operator()(DEPRECATED_ABR_FEEDBACK_DETAIL& m_feedback){
            const Chunk *const chunk = this->m_segments->empty() ? 0 : this->m_segments->back().getChunk();
            if (chunk) {
                m_feedback._downloadedChunkNo = chunk->getSegmentId();
            }
        }
    };
    m_downloadedChunkNoUpdater.reset((UpdaterFunctor*)new DownloadedChunkNoUpdater(m_segments));
    streamStatistics.addUpdaterFunctor(m_downloadedChunkNoUpdater);

    //----------------------------------------------------------------------------------------//

    class DownloadedChunkSizeUpdater: ChunkInfoUpdater{
    public:
        DownloadedChunkSizeUpdater(ListPopulationProxy<typename SegmentType::LIST>& segments):ChunkInfoUpdater(segments){}
        void operator()(DEPRECATED_ABR_FEEDBACK_DETAIL& m_feedback){
            const Chunk *const chunk = this->m_segments->empty() ? 0 : this->m_segments->back().getChunk();
            if (chunk) {
                m_feedback._downloadedChunkSize = chunk->getSegmentBufferUsage();
            }
        }
    };
    m_downloadedChunkSizeUpdater.reset((UpdaterFunctor*)new DownloadedChunkSizeUpdater(m_segments));
    streamStatistics.addUpdaterFunctor(m_downloadedChunkSizeUpdater);

    //----------------------------------------------------------------------------------------//

    class DownloadedChunkObservedBitrateUpdater: ChunkInfoUpdater{
    public:
        DownloadedChunkObservedBitrateUpdater(ListPopulationProxy<typename SegmentType::LIST>& segments):ChunkInfoUpdater(segments){}
        void operator()(DEPRECATED_ABR_FEEDBACK_DETAIL& m_feedback){
            const Chunk *const chunk = this->m_segments->empty() ? 0 : this->m_segments->back().getChunk();
            if (chunk) {
                m_feedback._downloadedChunkObservedBitrate = saturating_cast<unsigned long>(chunk->getDownloadableSegment()->getBitrate());
            }
        }
    };
    m_downloadedChunkObservedBitrateUpdater.reset((UpdaterFunctor*)new DownloadedChunkNoUpdater(m_segments));
    streamStatistics.addUpdaterFunctor(m_downloadedChunkObservedBitrateUpdater);

    //----------------------------------------------------------------------------------------//

    class DecoderChunkNoUpdater: ChunkInfoUpdater{
    public:
        DecoderChunkNoUpdater(ListPopulationProxy<typename SegmentType::LIST>& segments):ChunkInfoUpdater(segments){}
        void operator()(DEPRECATED_ABR_FEEDBACK_DETAIL& m_feedback){
            const Chunk *const chunk = this->m_segments->empty() ? 0 : this->m_segments->front().getChunk();
            if (chunk) {
                m_feedback._decoderChunkNo = chunk->getSegmentId();
            }
        }
    };
    m_decoderChunkNoUpdater.reset((UpdaterFunctor*)new DecoderChunkNoUpdater(m_segments));
    streamStatistics.addUpdaterFunctor(m_decoderChunkNoUpdater);

    //----------------------------------------------------------------------------------------//

    class DecoderChunkSizeUpdater: ChunkInfoUpdater{
    public:
        DecoderChunkSizeUpdater(ListPopulationProxy<typename SegmentType::LIST>& segments):ChunkInfoUpdater(segments){}
        void operator()(DEPRECATED_ABR_FEEDBACK_DETAIL& m_feedback){
            const Chunk *const chunk = this->m_segments->empty() ? 0 : this->m_segments->front().getChunk();
            if (chunk) {
                m_feedback._decoderChunkSize = chunk->getSegmentBufferUsage();
            }
        }
    };
    m_decoderChunkSizeUpdater.reset((UpdaterFunctor*)new DecoderChunkSizeUpdater(m_segments));
    streamStatistics.addUpdaterFunctor(m_decoderChunkSizeUpdater);

    //----------------------------------------------------------------------------------------//

    class DecoderChunkBitrateUpdater: ChunkInfoUpdater{
    public:
        DecoderChunkBitrateUpdater(ListPopulationProxy<typename SegmentType::LIST>& segments):ChunkInfoUpdater(segments){}
        void operator()(DEPRECATED_ABR_FEEDBACK_DETAIL& m_feedback){
            const Chunk *const chunk = this->m_segments->empty() ? 0 : this->m_segments->front().getChunk();
            if (chunk) {
                m_feedback._decoderChunkBitrate = saturating_cast<unsigned long>(chunk->getDownloadableSegment()->getLabelledBitrateAsBitsPerSecond());
            }
        }
    };
    m_decoderChunkBitrateUpdater.reset((UpdaterFunctor*)new DecoderChunkBitrateUpdater(m_segments));
    streamStatistics.addUpdaterFunctor(m_decoderChunkBitrateUpdater);

    //----------------------------------------------------------------------------------------//

    class DecoderChunkObservedBitrateUpdater: ChunkInfoUpdater{
    public:
        DecoderChunkObservedBitrateUpdater(ListPopulationProxy<typename SegmentType::LIST>& segments):ChunkInfoUpdater(segments){}
        void operator()(DEPRECATED_ABR_FEEDBACK_DETAIL& m_feedback){
            const Chunk *const chunk = this->m_segments->empty() ? 0 : this->m_segments->front().getChunk();
            if (chunk) {
                m_feedback._decoderChunkObservedBitrate = saturating_cast<unsigned long>(chunk->getDownloadableSegment()->getBitrate());
            }
        }
    };
    m_decoderChunkObservedBitrateUpdater.reset((UpdaterFunctor*)new DecoderChunkObservedBitrateUpdater(m_segments));
    streamStatistics.addUpdaterFunctor(m_decoderChunkObservedBitrateUpdater);


}

template<typename InstanceType, typename SegmentType, typename StreamDecision>
bool PacedDeliverer<InstanceType, SegmentType, StreamDecision>::deliverVideoSegment(bool &continueDelivery, bool &nextSleepPcrNeedsUpdating) {
    bool keepSegment = false;
    bool discardAllSegments = false;
    using legacy_abr::deliverer::paced::Segment;

    typename SegmentType::LIST::iterator s = (*m_segments)->begin();
    // Stream retune doesnt have pacing data, so ignore these.
    if (s->getChunk() != m_currentChunkPtr && s->type != Segment::STREAM_RETUNE) {
        m_currentChunkPtr = s->getChunk();
        if (s->type == Segment::ECM_SWITCH) {
            LOG_MESSAGE("Now delivering ECM from chunk " + s->getChunk()->getIdentifyingString());
        } else {
            if (s->getChunk()->isSegmentDownloaded()) {
                LOG_MESSAGE("Now delivering from chunk " + s->getChunk()->getIdentifyingString() + " seg PCR=" + porting::lexical_cast<porting::string>(s->pcr.getBase()));
            } else {
                LOG_MESSAGE("Now delivering from missing chunk " + s->getChunk()->getIdentifyingString());
            }
        }
        m_streamStatistics.setCurrentSegmentId(s->getChunk()->getSegmentId(), s->pcr);
    }

    switch(s->type) {
    case Segment::NORMAL:
        if(static_cast<InstanceType*>(this)->isReadyToDeliverSegment(s)) {
            // Normal case.  Deliver.
            bool freeFirst = false;
            // Gobble up all the segments from this chunk that are ready to be delivered.
            typename SegmentType::LIST::iterator nextElementIter;

            bool deliverAnother = false;

            do {
                if (freeFirst) {
                    (*m_segments)->pop_front();
                    s = (*m_segments)->begin();
                }

                if (m_acknowledgedDeliveryMode == DEPRECATED_ABR_DELIVERY_MODE_DELIVERING) {
                    // Currently running and segment is ready to deliver, so deliver segment.
                    m_streamStatistics.adjustBufferLevel(
                        -static_cast<long>(static_cast<InstanceType*>(this)->deliverSegment(*s)));
                    freeFirst = true;
                    nextSleepPcrNeedsUpdating = true;
                } else {
                    // Paused or not ready to discard segment.  Keep the segment and try again next.
                    // Default sleep of 100ms will be applied.
                    keepSegment = true;
                }

                // Reference next element to see if we should continue in while loop
                nextElementIter = (*m_segments)->begin();
                ++nextElementIter;

                if (getTrickModeConfiguration().m_trickModeType == DEPRECATED_ABR_TRICK_MODE_TYPE_IFRAME) {
                    // I-frame trick mode.  Deliver everything from this GOP.
                    deliverAnother =
                        !keepSegment &&
                        nextElementIter != (*m_segments)->end() &&
                        nextElementIter->type == Segment::NORMAL &&
                        !nextElementIter->gopBoundary;
                } else {
                    // Not I-frame trick mode.  Deliver everything that is late.
                    deliverAnother = 
                        !keepSegment && 
                        nextElementIter != (*m_segments)->end() && 
                        nextElementIter->type == Segment::NORMAL && 
                        static_cast<InstanceType*>(this)->isReadyToDeliverSegment(nextElementIter);
                }
            } while (deliverAnother);
        } else {
            keepSegment = !m_discardGopToBeginDelivery;
            LOG_LOW("Not yet ready to deliver segment.");
        }
        break;
    case Segment::START_OF_CHUNK:
        {
            const AbsoluteTimeValue currentTime = m_systemCounter.get(true);
            if (s->getChunk() == m_lastDeliveredEcmDetails.m_chunkPtr && currentTime < m_lastDeliveredEcmDetails.m_time + m_delayStart.toMilliseconds()) {
                keepSegment = true;
                const DurationMs deltaTimeMs = m_lastDeliveredEcmDetails.m_time + m_delayStart.toMilliseconds() - currentTime;

                LOG_WARNING(
                    "Delaying chunk delivery of " + formatSegmentNumber<porting::string>(s->getChunk()->getSegmentId()) +
                    " for " + porting::lexical_cast<porting::string>(deltaTimeMs) +
                    "ms because delay start presentation gap of " + porting::lexical_cast<porting::string>(m_delayStart.toMilliseconds()) +
                    "ms for this chunk has not yet passed.");

                m_nextSleepPcr = m_deliveryClock.getDeliveryTime() + legacy_iso13818_1::PCR().fromMilliseconds(deltaTimeMs);
            } else {
                if (!s->getChunk()->isSegmentDownloaded()) { // if the segment is missing
                    m_deliveryPointAcquirer.handleMissingChunk();
                    m_burstDurationMs.reset();
                    if (!m_deliveryClock.isValid()) {
                        //We must set a valid PCR in the case that there is initial chunk loss
                        //In the normal case, the initialisation time will be worked out from the stream
                        m_deliveryClock.initialiseDeliveryTime(s->pcr, legacy_iso13818_1::PCR(0));
                    }

                    if (!m_dataFoundSinceFlush) {
                        m_callback.handleInitialContentUnavailable();
                    }
                } else { // if the segment is not missing
                    if(!m_dataFound && !m_audioSegments->empty()) {
                        // first video data, discard all audio data that ends before it
                        legacy_iso13818_1::PCR discardPoint = s->pcr - legacy_iso13818_1::PCR().fromMilliseconds(AUDIO_DELAY);
                        LOG_LOW("Discarding audio ending before first video: " + porting::lexical_cast<porting::string>(discardPoint.getBase()));
                        // if GOP ends before this point then discard it
                        while(!(*m_audioSegments)->empty()) {
                            GroupedSegmentList<paced::AudioSegment>::SegmentListType& gop = (*m_audioSegments)->frontGop();
                            legacy_iso13818_1::PCR lastPCR = gop.back().pcr;
                            if(lastPCR < discardPoint) {
                                LOG_MESSAGE("Discarding an audio GOP containing " + porting::lexical_cast<porting::string>(lastPCR.toMilliseconds() - gop.front().pcr.toMilliseconds()) + " ms of data");
                                (*m_audioSegments)->discardGop(true);
                                if(!m_audioSegments->empty() && m_audioSegments->front().type == Segment::END_OF_CHUNK) {
                                    m_callback.handleEndOfChunk();
                                    LOG_WARNING("DISCARDING Audio: " + m_audioSegments->front().getChunk()->getIdentifyingString());
                                    (*m_audioSegments)->pop_front();
                                }
                            } else {
                                break;
                            }
                        } 
                        m_audioBufferLevel = 0;
                        for (paced::AudioSegment::LIST::iterator i = (*m_audioSegments)->begin(); i != (*m_audioSegments)->end(); ++i) {
                            m_audioBufferLevel += i->m_duration;
                        }
                        m_deliveryQueue.setAudioBufferLow(m_audioBufferLevel < AUDIO_LOW_WATERMARK);
                    }

                    m_dataFound = true;
                    m_dataFoundSinceFlush = true;
                }

                m_nextSleepPcrIsMissedChunk = !s->getChunk()->isSegmentDownloaded();
                if(m_acknowledgedDeliveryMode == DEPRECATED_ABR_DELIVERY_MODE_NOT_DELIVERING) {
                    if (m_dataFound) {
                        static_cast<InstanceType*>(this)->isReadyToDeliverSegment(s);
                        keepSegment = true;
                    }
                } else {
                    //not necessary to "pace" this callback as it's advantageous to get it downstream
                    //as quickly as possible
                    if (m_dataFound) {
                        if (s->getChunk()->isSegmentDownloaded()) {
                            const DEPRECATED_ABR_CHUNK_INFO& chunkInfo = *(s->getChunk());
                            m_callback.handleStartOfChunk(&chunkInfo);
                        } else {
                            m_callback.handleStartOfChunk(NULL);
                        }
                    }
                }

                if (m_nextSleepPcrIsMissedChunk) {
                    calculateMissingChunkSleepPcr();
                    // Now we have a target sleep duration discard the start of chunk.
                    keepSegment = false;
                } else {
                    nextSleepPcrNeedsUpdating = true;
                }
            }
        }
        break;
    case Segment::END_OF_CHUNK:
        // If we're not handling a missing chunk currently, or the duration of the missing chunk
        // has passed, then we should dispatch the queued data and handle the end of chunk.  Else,
        // we should keep the end of chunk segment, attempt to refine our target sleep pcr and 
        // wait a while before trying again.
        LOG_LOW("Handling end of chunk.");
        if (!m_nextSleepPcr.isValid()) {
            LOG_MILESTONE("No sleep pcr is calculated for end of chunk.  Calculating one now.");
            updateNextSleepPcr();
        }
        if (!m_nextSleepPcrIsMissedChunk 
            || m_nextSleepPcr <= m_deliveryClock.getDeliveryTime()) {
                LOG_LOW(
                    "Handling end of chunk (" 
                    "m_nextSleepPcr(isMissedChunk=" + porting::lexical_cast<porting::string>(m_nextSleepPcrIsMissedChunk) + ", "
                    "isValid()=" + porting::lexical_cast<porting::string>(m_nextSleepPcr.isValid()) + ", "
                    "pcrBase=" + porting::lexical_cast<porting::string>(m_nextSleepPcr.getBase()) + "), "
                    "m_deliveryClock(isValid()=" + porting::lexical_cast<porting::string>(m_deliveryClock.isValid()) + ", "
                    "pcrBase=" + porting::lexical_cast<porting::string>(m_deliveryClock.getDeliveryTime().getBase()) + ")");
                // We must ensure that all references to the segment have been dispatched
                // before releasing it.
                static_cast<InstanceType*>(this)->dispatchSegments();
                // Only deliver end of chunk notifications if we're not discarding and we've found data.
                // This matches the start of data behaviour.


                if (m_dataFound) {
                    m_callback.handleEndOfChunk();
                }
                releaseSegment(*s);
        } else {
            LOG_LOW(
                "Not discarding end of chunk yet (" 
                "m_nextSleepPcr(isMissedChunk=" + porting::lexical_cast<porting::string>(m_nextSleepPcrIsMissedChunk) + ", "
                "isValid()=" + porting::lexical_cast<porting::string>(m_nextSleepPcr.isValid()) + ", "
                "pcrBase=" + porting::lexical_cast<porting::string>(m_nextSleepPcr.getBase()) + "), "
                "m_deliveryClock(isValid()=" + porting::lexical_cast<porting::string>(m_deliveryClock.isValid()) + ", "
                "pcrBase=" + porting::lexical_cast<porting::string>(m_deliveryClock.getDeliveryTime().getBase()) + ")");
            // Not yet, cowboy!
            calculateMissingChunkSleepPcr();

            if(m_nextSleepPcrIsMissedChunk && (!m_audioSegments->empty() || !m_subtitleSegments->empty())) {
                if(m_dataFound) { // If we have successfully delivered one not missing chunk

                    legacy_iso13818_1::PCR discardPoint = s->pcr - legacy_iso13818_1::PCR().fromMilliseconds(AUDIO_DELAY);
                    LOG_LOW("Discarding (due to missing chunk) before " + porting::lexical_cast<porting::string>(discardPoint.getBase()));
                    // if GOP ends before this point then discard it
                    while(!(*m_audioSegments)->empty()) {
                        GroupedSegmentList<paced::AudioSegment>::SegmentListType& gop = (*m_audioSegments)->frontGop();
                        legacy_iso13818_1::PCR lastPCR = gop.back().pcr;
                        if(lastPCR < discardPoint) {
                            LOG_MESSAGE("Discarding an audio GOP containing " + porting::lexical_cast<porting::string>(lastPCR.toMilliseconds() - gop.front().pcr.toMilliseconds()) + " ms of data");
                            (*m_audioSegments)->discardGop(true);
                            if(!m_audioSegments->empty() && m_audioSegments->front().type == Segment::END_OF_CHUNK) {
                                m_callback.handleEndOfChunk();
                                LOG_WARNING("DISCARDING Audio: " + m_audioSegments->front().getChunk()->getIdentifyingString());
                                (*m_audioSegments)->pop_front();
                            }
                        } else {
                            break;
                        }
                    }

                    (*m_subtitleSegments)->discardExpiredContent(discardPoint);
                } else { // If we haven't delivered any not missing chunk
                    if(!(*m_subtitleSegments)->empty()) {
                        DurationMs queuedSubtitleData = ((*m_subtitleSegments)->back().pcr - (*m_subtitleSegments)->front().pcr).toMilliseconds();
                        if(queuedSubtitleData > SUBTITLE_HIGH_WATERMARK) {
                            LOG_LOW("Discarding (due to missing chunk) with too much subtitle data queued: " + porting::lexical_cast<porting::string>(queuedSubtitleData));
                            LOG_WARNING("DISCARDING Subtitle: " + m_subtitleSegments->front().getChunk()->getIdentifyingString());
                            (*m_subtitleSegments)->pop_front();
                        }
                    }
                }

                m_audioBufferLevel = 0;
                for (paced::AudioSegment::LIST::iterator i = (*m_audioSegments)->begin(); i != (*m_audioSegments)->end(); ++i) {
                    m_audioBufferLevel += i->m_duration;
                }
                m_deliveryQueue.setAudioBufferLow(m_audioBufferLevel < AUDIO_LOW_WATERMARK);
            }

            keepSegment = true;
        }
        break;
    case Segment::ECM_SWITCH:
        if (static_cast<InstanceType*>(this)->isReadyToDeliverSegment(s)) {
            // ECM will be provided through streaming ready callback.
            if (m_acknowledgedDeliveryMode != DEPRECATED_ABR_DELIVERY_MODE_NOT_DELIVERING) {
                m_lastDeliveredEcmDetails = EcmDetails(m_systemCounter.get(true), s->getChunk(), s->getChunk()->getSegmentEcmTableId());
                if(!m_callback.handleDelayStart(*s->getChunk())) {
                    // It is not necessary to deal with continuity count errors in the ECM PIDs as continuity count is not tracked nor corrected
                    static_cast<InstanceType*>(this)->deliverSegment(*s);
                }
            }
        } else {
            keepSegment = true;
            if (m_discardGopToBeginDelivery) {
                // If we can't deliver this segment we don't want to get stuck, so we have to discard the whole queue of segments 
                // and reset any ECM table values we're tracking to avoid sending out data with the wrong control word set.
                prepareForNewDelivery();
                LOG_MILESTONE("Discarding segments and forcing retune due to undeliverable ECM_SWITCH at PCR " + porting::lexical_cast<porting::string>(s->pcr.getValue()));
                discardAllSegments = true;
            }
        }
        break;
    case Segment::STREAM_RETUNE:
        prepareForNewDelivery();
        m_deliveryClock.invalidateDeliveryTime();
        m_dataFound = false;
        LOG_MILESTONE("Retuned to channel at PCR " + porting::lexical_cast<porting::string>(s->pcr.getValue()));
        break;
    case Segment::END_OF_STREAM:
        --m_streamCount;
        //fall through 
    default:
        //these cases result in the thread exiting
        static_cast<InstanceType*>(this)->dispatchSegments();
        releaseSegment(*s);
        continueDelivery = false;
        break;
    }

    if (!keepSegment) {
        (*m_segments)->pop_front();   
    }
    return discardAllSegments;
}

template<typename InstanceType, typename SegmentType, typename StreamDecision>
bool PacedDeliverer<InstanceType, SegmentType, StreamDecision>::deliverFirstSegment() {
    bool continueDelivery = true;
    bool discardAllSegments = false;
    using legacy_abr::deliverer::paced::Segment;

    // If we have delivered the first segment, then set this flag to recalculate
    // the sleep duration based on the presentation time of the next segment.
    // In chunk loss we recalculate next sleep pcr ourselves, not based on first 
    // pcr value in stream so this is not the same as !keepSegment.
    bool nextSleepPcrNeedsUpdating = false;

    bool dataWasDiscarded = false;

    if (m_deliveryQueue.getIsLive() && m_acknowledgedDeliveryMode == DEPRECATED_ABR_DELIVERY_MODE_NOT_DELIVERING && m_deliveryPointAcquirer.readyForDelivery()) {
        typename SegmentType::LIST::iterator s = (*m_segments)->begin();
        if (s->type == Segment::ECM_SWITCH) {
            LOG_MESSAGE("Next segment is ECM_SWITCH. "
                        "Old ECM table is " + porting::lexical_cast<porting::string>(m_lastDeliveredEcmDetails.m_tableId) + ", "
                        "new ECM table id is " + porting::lexical_cast<porting::string>(s->getChunk()->getSegmentEcmTableId()));
        }

        // If we've already acquired the delivery point, then on ECM or PSI 
        // change we should re-raise streaming ready.
        // Search the segments that should have been delivered by now for
        // START_OF_CHUNK and ECM_SWITCH segments. We want the last 
        // matching segment which is still eligable for delivery.
        typename SegmentType::LIST::iterator lastMatchingSegment = (*m_segments)->end();
        for (
            typename SegmentType::LIST::iterator currentSeg = (*m_segments)->begin();
            currentSeg != (*m_segments)->end() &&
            (!currentSeg->pcr.isValid() || 
            currentSeg->pcr <= m_deliveryClock.getDeliveryTime());
            ++currentSeg) {
            if (currentSeg->type == Segment::ECM_SWITCH && m_lastDeliveredEcmDetails.m_tableId != currentSeg->getChunk()->getSegmentEcmTableId()) {
                lastMatchingSegment = currentSeg;
                LOG_MESSAGE("ECM_SWITCH segment found");
            }
        }

        // If we found a segment then raise streaming ready.
        if (lastMatchingSegment != (*m_segments)->end()) {
            
            if (lastMatchingSegment->type == Segment::ECM_SWITCH) {
                LOG_MESSAGE(
                    "Re-raising streaming ready because of ECM switch. "
                    "Old ECM table is " + porting::lexical_cast<porting::string>(m_lastDeliveredEcmDetails.m_tableId) + ", "
                "new ECM table id is " + porting::lexical_cast<porting::string>(lastMatchingSegment->getChunk()->getSegmentEcmTableId()));
            } else {
                LOG_MESSAGE("Re-raising streaming ready because of PSI change.");
            }
            // Re-raise streaming ready.
            static_cast<InstanceType*>(this)->deliverStreamingReady(m_segments, lastMatchingSegment, m_streamingReadyFollowsFlush, true);
        }

        // Check to see if we need to discard an expired GOP.
        legacy_iso13818_1::PCR discardPoint = m_deliveryClock.getDeliveryTime() - m_deliveryPointAcquirer.getTotalFirstBurstPcr();
        LOG_LOW("Discarding before " + porting::lexical_cast<porting::string>(discardPoint.getBase()));
        dataWasDiscarded = (*m_segments)->discardExpiredContent(discardPoint);
        dataWasDiscarded |= (*m_audioSegments)->discardExpiredContent(discardPoint);
        dataWasDiscarded |= (*m_subtitleSegments)->discardExpiredContent(discardPoint);

        m_audioBufferLevel = 0;
        for (paced::AudioSegment::LIST::iterator i = (*m_audioSegments)->begin(); i != (*m_audioSegments)->end(); ++i) {
            m_audioBufferLevel += i->m_duration;
        }
    }

    if (!dataWasDiscarded) {
        if (m_deliveryPointAcquirer.readyForDelivery()) {
            // We have a delivery point, see if VIDEO, AUDIO or SUBTITLES is the next to be delivered
            switch(getFrontSegmentStatus(m_deliveryClock.getDeliveryTime())) 
            {
            case SEGMENT_VIDEO_READY:
                {
                    LOG_LOW("Delivering video: audio buffer level = " + porting::lexical_cast<porting::string>(m_audioBufferLevel.value()));
                    discardAllSegments = deliverVideoSegment(continueDelivery, nextSleepPcrNeedsUpdating);
                }
                break;
            case SEGMENT_AUDIO_READY:
                {
                    LOG_LOW("Delivering audio: audio buffer level = " + porting::lexical_cast<porting::string>(m_audioBufferLevel.value()));
                    bool keepSegment = false;
                    paced::AudioSegment::LIST::iterator s = (*m_audioSegments)->begin();
                    switch(s->type) {
                    case Segment::START_OF_CHUNK:
                        {
                            if (s->getChunk()->isSegmentDownloaded()) {
                                const DEPRECATED_ABR_CHUNK_INFO& chunkInfo = *(s->getChunk());
                                m_callback.handleStartOfChunk(&chunkInfo);
                                LOG_MESSAGE("Now delivering Audio from chunk " + s->getChunk()->getIdentifyingString() + " seg PCR=" + porting::lexical_cast<porting::string>(s->pcr.getBase()));
                            } else {
                                m_callback.handleStartOfChunk(NULL);
                                LOG_WARNING("Chunk is not downloaded. handleStartOfChunk(NULL) will be called.");
                            }
                        }
                        break;
                    case Segment::NORMAL:
                        {
                            legacy_iso13818_1::PCR deliveryTime = m_deliveryClock.getDeliveryTime();
                            keepSegment = true;
                            while(s != (*m_audioSegments)->end() && s->type == Segment::NORMAL && (s->pcr - legacy_iso13818_1::PCR().fromMilliseconds(AUDIO_DELAY)) < deliveryTime && getFrontSegmentStatus(deliveryTime) == SEGMENT_AUDIO_READY) {
                                if (m_acknowledgedDeliveryMode == DEPRECATED_ABR_DELIVERY_MODE_DELIVERING) {
                                    s->deliverSegment(m_callback);

                                    m_audioBufferLevel -= s->m_duration;

                                    (*m_audioSegments)->pop_front();
                                    s = (*m_audioSegments)->begin();
                                } else {
                                    // discard data instead of delivering it
                                    m_audioBufferLevel -= (*m_audioSegments)->front().m_duration;
                                    (*m_audioSegments)->pop_front();
                                    s = (*m_audioSegments)->begin();
                                }
                            }
                            m_deliveryQueue.setAudioBufferLow(m_audioBufferLevel < AUDIO_LOW_WATERMARK);
                        }
                        break;
                    case Segment::END_OF_CHUNK:
                        {
                            m_callback.handleEndOfChunk();
                        }
                        break;
                    default:
                        break;
                    }
                    if(!keepSegment) {
                        m_audioBufferLevel -= (*m_audioSegments)->front().m_duration;
                        (*m_audioSegments)->pop_front();
                    }
                    nextSleepPcrNeedsUpdating = true;
                }
                break;
            case SEGMENT_SUBTITLE_READY:
                {
                    paced::WebVTTSegment::LIST::iterator s = (*m_subtitleSegments)->begin();
                    LOG_MESSAGE("Now delivering WebVTT subtitles from chunk " + s->getChunk()->getIdentifyingString());
                    switch(s->type) {
                    case Segment::WEBVTT_TIMEREF:
                        s->deliverSegment(m_callback);
                        break;
                    default:
                        LOG_ERROR("Incorrect segment type for subtitles: " + porting::lexical_cast<porting::string>(s->type));
                        break;
                    }
                    (*m_subtitleSegments)->pop_front();
                    nextSleepPcrNeedsUpdating = true;
                }
                break;
            case SEGMENT_NOT_READY:
            default:
                nextSleepPcrNeedsUpdating = true;
                break;
            }
        } else {
            if(!m_segments->empty()) {
                LOG_LOW("Delivering video - no delivery point");
                // no delivery point yet, just look at video data until we find a delivery point
                discardAllSegments = deliverVideoSegment(continueDelivery, nextSleepPcrNeedsUpdating);
            } else {
                // we have either audio or subtitle segments available, but are waiting for video segments
                // don't think we will update the Sleep Pcr, but might as well try
                nextSleepPcrNeedsUpdating = true;
            }
        }

        if (discardAllSegments) {
            discardEverything();
        }
        updateBufferDuration();
        if (nextSleepPcrNeedsUpdating) {
            updateNextSleepPcr();
        }
    }

    // if we have nothing else to deliver, stop the delivery clock progressing so it doesn't get ahead.
    if (m_segments->empty() && m_audioSegments->empty() && m_subtitleSegments->empty()) {
        if(m_deliveryClock.isValid()) {
            if(m_elapsedTimeSinceDelivererPaused.get() == NULL) {
                LOG_MESSAGE("Stopping clocks progression as there is nothing to deliver.");
                m_elapsedTimeSinceDelivererPaused.reset(new ElapsedSystemTime(m_systemCounter));
                m_deliveryClock.setDeliveryRate(0, legacy_iso13818_1::PCR());
                m_previousChunkPointer.reset();
            } else {
                //The clock was paused already so log the elapsed time (note that a side-effect of disabling logging
                //is that the mark() function will not be called but this is benign; the end position will be marked correctly).            
                LOG_MESSAGE("Clock has been paused for " + porting::lexical_cast<porting::string>(m_elapsedTimeSinceDelivererPaused->mark()));
            }
        } else {
            LOG_MESSAGE("Nothing to deliver and clock is invalid");
        }
    }

    return continueDelivery;
}

template<typename InstanceType, typename SegmentType, typename StreamDecision>
void PacedDeliverer<InstanceType, SegmentType, StreamDecision>::discardEverything() {
    m_previousChunkPointer.reset();
    releaseSegments();
}

template<typename InstanceType, typename SegmentType, typename StreamDecision>
void PacedDeliverer<InstanceType, SegmentType, StreamDecision>::flush() {
    prepareForNewDelivery();
    m_nextSleepPcrIsMissedChunk = false;
    m_nextSleepPcr.invalidate();
    // Used to indicate initial chunk loss only.
    m_dataFoundSinceFlush = false;
    // If we are discarding, then redeliver data is available after the flush.
    // This allows the streaming ready to be notified twice.  Once after the
    // AbrStop() call, and the second time after a channel change or seek
    // request is processed.
    // Flag after PAUSED is required by MS after seek, so allowed here.
    if (m_acknowledgedDeliveryMode == DEPRECATED_ABR_DELIVERY_MODE_NOT_DELIVERING || m_acknowledgedDeliveryMode == DEPRECATED_ABR_DELIVERY_MODE_PAUSED) {
        m_streamingReadyFollowsFlush = true;
    }
}

template<typename InstanceType, typename SegmentType, typename StreamDecision>
void PacedDeliverer<InstanceType, SegmentType, StreamDecision>::assetChanged() {
    if (m_hostHasHandledStartOfData) {
        m_callback.handleEndOfData();
        m_hostHasHandledStartOfData = false;
    }
}

template<typename InstanceType, typename SegmentType, typename StreamDecision>
bool PacedDeliverer<InstanceType, SegmentType, StreamDecision>::handleDeliveryModeChanged(const DEPRECATED_ABR_DELIVERY_MODE oldDeliveryMode, const DEPRECATED_ABR_DELIVERY_MODE newDeliveryMode) {

    if (newDeliveryMode == DEPRECATED_ABR_DELIVERY_MODE_PAUSED) {
        m_deliveryClock.setDeliveryRate(0, legacy_iso13818_1::PCR());
    } else {
        m_deliveryClock.setDeliveryRate(trick_mode::TRICK_MODE_SINGLE_SPEED_MULTIPLIER, legacy_iso13818_1::PCR());
    }

    // If we are going to transition, then wake up the delivery thread if it is
    // blocking on the delivery queue in the following cases:
    //  - If we are moving to running, then we need to calculate the delivery
    //    time of the next content delivery.
    //  - If we are moving to discarding then we must wake up incase we are 
    //    awaiting further content to determine the delivery point.
    //  - If we are moving to paused then we must wake up to deliver any pending
    //    content and acknowledge the delivery mode change.

    // Wakey wakey, sleepy thread!
    m_deliveryQueue.interruptWait();

    return true;    // no delivery modes which we do not allow changes between currently.
}

template<typename InstanceType, typename SegmentType, typename StreamDecision>
void PacedDeliverer<InstanceType, SegmentType, StreamDecision>::waitForDeliveryModeChangeCompletion() {
    porting::mutex::scoped_lock changeLock(m_deliveryModeChangedAcknowledgementMutex);

    if (m_acknowledgedDeliveryMode != m_deliveryMode) {
        LOG_LOW("Waiting for change completion notification.");
        m_deliveryModeChangedAcknowledgementCondition.wait(changeLock);
        LOG_MILESTONE("Change completion notification received.");
    }
}

template<typename InstanceType, typename SegmentType, typename StreamDecision>
void PacedDeliverer<InstanceType, SegmentType, StreamDecision>::calculateMissingChunkSleepPcr() {
    // When we receive start of chunk for a missing chunk we must check if there is anything
    // else in the segment queue to pace from.  In both cases we must sleep the correct period
    // of time in order to pace the receiver correctly.
    //  - If there is data in the queue, we can free the current chunk at the delta between
    //    the current delivery clock and the first pcr value, divided by the number of missing
    //    chunks at the head of the queue.
    //  - If there is no data, we can discard the first chunk after the estimated chunk 
    //    duration has elapsed.

    // Firstly, see if we are already handling a missing chunk and need only
    // refine our sleep pcr estimate.
    const bool currentIsMissingChunk = m_segments->empty() ? false : m_segments->front().type == deliverer::paced::Segment::END_OF_CHUNK && !m_segments->front().getChunk()->isSegmentDownloaded();
    int missingChunksFound = currentIsMissingChunk ? 1 : 0;

    //
    // Find the first valid PCR associated with deliverable data in the stream if 
    // one exists.
    //
    legacy_iso13818_1::PCR firstPcr;
    for (typename SegmentType::LIST::const_iterator i = m_segments->begin(); i != m_segments->end() && !firstPcr.isValid(); ++i) {
        if (i->type == deliverer::paced::Segment::START_OF_CHUNK) {
            if (i->getChunk()->isSegmentDownloaded()) {
                firstPcr = i->pcr;
            } else {
                ++missingChunksFound;
            }
        }
    }

    if (firstPcr.isValid()) {
        // We found a PCR associated with deliverable content!

        // Only log some nice messages the first time we find a missing chunk, else we'll spamulate the log every 100ms.
        if (!currentIsMissingChunk) {
            LOG_LOW("Start of missing chunk found.  " + porting::lexical_cast<porting::string>(missingChunksFound) + " missing chunks before next deliverable content.");
        }

        legacy_iso13818_1::PCR firstBurstPcr(m_deliveryPointAcquirer.getTotalFirstBurstPcr().isValid() ? m_deliveryPointAcquirer.getTotalFirstBurstPcr() : legacy_iso13818_1::PCR(0));
        // If we only have a single missing chunk or a presentation time of an existing 
        // missing chunk is beyond the first deliverable content in the stream, then
        // use PCR as the presentation time of the missing chunk.
        if (missingChunksFound == 1 || (currentIsMissingChunk && firstPcr + firstBurstPcr < m_nextSleepPcr)) {
            // We should sleep until the PCR of the first content segment + first burst, then
            // wake up and free the chunk.  The last chunk will provide an exact sleep time 
            // until the presentation of the next successfully downloaded chunk.
            m_nextSleepPcr = firstPcr + firstBurstPcr;

        // If we're already handling a chunk then there is no need to refine our 
        // current chunk estimate and we can still use the sleep PCR we calculated last time,
        // but if we've only just stumbled across some missing chunks, then the next 'else
        // if' is especially for you!
        } else if (!currentIsMissingChunk && missingChunksFound) {
            // We should sleep until the PCR of the first content segment divided by the
            // number of missing chunks found before it.
            m_nextSleepPcr = m_deliveryClock.getDeliveryTime();
            // Check if everything is arriving just in time...
            if (m_nextSleepPcr < firstPcr + firstBurstPcr) {
                legacy_iso13818_1::PCR deliveryTimeDelta = firstPcr - m_nextSleepPcr + firstBurstPcr;
                m_nextSleepPcr += legacy_iso13818_1::PCR(deliveryTimeDelta.getValue() / missingChunksFound);
            } else {
                m_nextSleepPcr = firstPcr + firstBurstPcr;
            }
        } else {
            // MISRA requirement to terminate if-else-if with an unconditional else
        }
    // If we have no PCR and we have already calculated a missing chunk presentation
    // time, then use it since we can't do any better.
    } else if (!currentIsMissingChunk) {
        // Handle no PCR found -- buffer only contains empty chunks.
        // We should sleep for the estimated chunk duration and then free the front chunk
        // from the queue in order to pace the receiver.
        LOG_LOW("Start of missing chunk found.  " + porting::lexical_cast<porting::string>(missingChunksFound) + " missing chunks and no deliverable content in queue.");

        m_nextSleepPcr = m_deliveryClock.getDeliveryTime() + legacy_iso13818_1::PCR().fromMilliseconds(m_deliveryQueue.getEstimatedSegmentDuration());
    // We have no valid PCR in the stream (no upcoming content) and we're 
    // handing a missing chunk already. Check the presentation time is not in 
    // the past, if it is wait 100ms for some content.
    } else if (m_nextSleepPcr < m_deliveryClock.getDeliveryTime()) {
        m_nextSleepPcr = m_deliveryClock.getDeliveryTime() + legacy_iso13818_1::PCR().fromMilliseconds(m_minimumWakeupIntervalMs);
    } else {
        // MISRA requirement to terminate if-else-if with an unconditional else
    }
}

template<typename InstanceType, typename SegmentType, typename StreamDecision>
void PacedDeliverer<InstanceType, SegmentType, StreamDecision>::work() {
    //
    // Acknowledge any delivery mode changes.
    //
    if (m_deliveryMode != m_acknowledgedDeliveryMode) {
        porting::mutex::scoped_lock changeLock(m_deliveryModeChangedAcknowledgementMutex);

        const DEPRECATED_ABR_DELIVERY_MODE previousDeliveryMode = m_acknowledgedDeliveryMode;
        m_acknowledgedDeliveryMode = m_deliveryMode;

        //
        // If we've moved to discarding, then prepare for new delivery.
        //
        if (m_acknowledgedDeliveryMode == DEPRECATED_ABR_DELIVERY_MODE_NOT_DELIVERING) {
            prepareForNewDelivery();
        }

        //
        // If we've moved to discarding or paused, then deliver all content
        // queued for dispatch.
        //
        if (m_acknowledgedDeliveryMode == DEPRECATED_ABR_DELIVERY_MODE_NOT_DELIVERING || m_acknowledgedDeliveryMode == DEPRECATED_ABR_DELIVERY_MODE_PAUSED) {
            static_cast<InstanceType*>(this)->dispatchSegments();
        }

        //
        // Notify any threads blocked on delivery mode change that the
        // transition is now complete.
        //
        m_deliveryModeChangedAcknowledgementCondition.notify_all();

        LOG_LOW("Delivery state change acknowledged, new state is " + DeliveryMode::toString(m_acknowledgedDeliveryMode));
        m_callback.handleDeliveryModeChangeCompleteNotification(previousDeliveryMode, m_acknowledgedDeliveryMode);
    }

    if (!m_nextSleepPcrIsMissedChunk) {
        m_nextSleepPcr.invalidate();
    }
    
    if(!m_segments->empty() || !m_audioSegments->empty() || !m_subtitleSegments->empty()) {
        if(!deliverFirstSegment()) {
            prepareForNewDelivery();
            m_deliveryClock.invalidateDeliveryTime();

            if (m_hostHasHandledStartOfData) {
                m_callback.handleEndOfData();
                m_hostHasHandledStartOfData = false;
            }
        }
        m_segments.commitState();
        m_audioSegments.commitState();
        m_subtitleSegments.commitState();
    }
}

template<typename InstanceType, typename SegmentType, typename StreamDecision>
bool PacedDeliverer<InstanceType, SegmentType, StreamDecision>::rest() {

    using legacy_abr::porting::min;

    const int nextDeliveryWarnDistanceMs = 500;

    // If we have a target PCR to sleep to, then calculate the delta time and
    // sleep to it if its in the future, else sleep for minimumWakeupIntervalMs.
    // Also use minimum wakeup period during pause and dispatch, else we will 
    // always wake up at the next pcr presentation time.  This will cause us to
    // spin if we are in DISCARDING but the buffer is not full (and we do not 
    // discard yet).

    // force a zero delivery rate to be treated as paused for sleeping to ensure we sleep for the minimal wakeup period
    // this should also trigger an underflow check
    const bool pausedDelivery = (m_acknowledgedDeliveryMode != DEPRECATED_ABR_DELIVERY_MODE_DELIVERING) || (m_deliveryClock.getDeliveryRate() == 0);

    const int sleepyTime = 
        m_nextSleepPcr.isValid() && !pausedDelivery && !(m_segments->empty() && m_audioSegments->empty() && m_subtitleSegments->empty()) ?
        m_deliveryClock.calculateDeliveryTimeDelta(m_nextSleepPcr) : m_minimumWakeupIntervalMs;

    if (sleepyTime > 0) {

        if (m_deliveryPointAcquirer.readyForDelivery() && m_deliveryPointTimeSelector == USE_FIRST_SEGMENT_PRESENTATION_TIME) {
            static_cast<InstanceType*>(this)->dispatchSegments();
        }

        if (sleepyTime > nextDeliveryWarnDistanceMs) {
            LOG_WARNING("Next delivery is in " + porting::lexical_cast<porting::string>(sleepyTime) + "ms");
        }

        legacy_abr::deliverySleep(
            m_deliveryQueue,
            min<int>(
                m_minimumWakeupIntervalMs, sleepyTime),
                m_nextSleepPcr.isValid());

        //Check for underflow (segment queues empty) and exhaustion of burst data in decoder buffer
        //Raises OSD "no signal" notification once our buffer and decoder buffer is empty
        if (m_segments->empty() && m_audioSegments->empty() && m_subtitleSegments->empty()) {
            if(m_elapsedTimeSinceDelivererPaused.get() != NULL) {
                //Mark the time elapsed
                m_elapsedTimeSinceDelivererPaused->mark();
                //Generate a burst using zero as the reference point so that it can be added onto the delivery clock
                const legacy_iso13818_1::PCR adjustedDeliveryPosition = m_deliveryPointAcquirer.calculateCappedBurstPosition(
                    legacy_iso13818_1::PCR(0), 
                    legacy_iso13818_1::PCR().fromMilliseconds(*m_elapsedTimeSinceDelivererPaused), 
                    m_deliveryQueue.getEstimatedSegmentDuration());
                //Practically speaking, the burst duration member must be non-NULL to be able enter this condition (i.e. the clock was paused
                //after delivery began). In this case, initialise last burst to zero and treat this case as requiring a new streamingReady interaction
                const DurationMs lastBurst = (m_burstDurationMs.get() != NULL ? *m_burstDurationMs : 0);
                //Pauses of less than 100ms are handled when next chunk arrives
                if(adjustedDeliveryPosition.toMilliseconds() >  porting::max<DurationMs>(m_minimumWakeupIntervalMs, lastBurst)) {
                    LOG_WARNING("Forcing fresh burst as pipeline has been stalled for too long: " + 
                        porting::lexical_cast<porting::string>(adjustedDeliveryPosition.toMilliseconds()) + 
                        porting::string(", ") + 
                        porting::lexical_cast<porting::string>(lastBurst));
                    //The adjustment is insufficient to replenish the burst so need to tell the host to go again
                    //Indicate to the delivery point acquirer that a new burst is required
                    m_deliveryPointAcquirer.handleMissingChunk();
                    //Clear the previous burst
                    m_burstDurationMs.reset();

                    m_deliveryClock.invalidateDeliveryTime();

                    LOG_MESSAGE("Invalidating delivery clock and restoring rate to normal");
                    m_deliveryClock.setDeliveryRate(getTrickModeConfiguration().m_trickModeSpeedDirection, legacy_iso13818_1::PCR());

                    //create a NULL entry so that missing chunk is signalled to the host
                    m_callback.handleStartOfChunk(NULL);
                    m_elapsedTimeSinceDelivererPaused.reset();
                }
            }
        }
    } else if (getTrickModeConfiguration().m_trickModeType == DEPRECATED_ABR_TRICK_MODE_TYPE_IFRAME) {
        static_cast<InstanceType*>(this)->dispatchSegments();
    } else {
        // MISRA requirement to terminate if-else-if with an unconditional else
    }
    return sleepyTime > 0;
}

template<typename InstanceType, typename SegmentType, typename StreamDecision>
void PacedDeliverer<InstanceType, SegmentType, StreamDecision>::tick() {
    legacy_iso13818_1::PCR nextDelivery = getFrontSegmentPCR();
    if (nextDelivery.isValid()) {
        LOG_MESSAGE(
            "DELIVERING" + ((m_deliveryClock.getDeliveryRate() == 0) ? " (clock paused)" : "") + " in " +
            porting::lexical_cast<porting::string>(m_deliveryClock.calculateDeliveryTimeDelta(nextDelivery)) +
            "ms: Buffer contains " +
            porting::lexical_cast<porting::string>(m_streamStatistics.getBufferDuration()) +
            "ms + " + 
            porting::lexical_cast<porting::string>(m_audioBufferLevel) +
            "ms of audio");
    } else {
        if (!m_segments->empty()) {
            LOG_MESSAGE(
                "NOT DELIVERING" + ((m_deliveryClock.getDeliveryRate() == 0) ? " (clock paused)" : "") + " from " 
                + m_segments->front().getChunk()->getSegmentPath() + " (missing chunk). Buffer contains " +
                porting::lexical_cast<porting::string>(m_streamStatistics.getBufferDuration()) +
                "ms + " + 
                porting::lexical_cast<porting::string>(m_audioBufferLevel) +
                "ms of audio");
        }
    }
}

template<typename InstanceType, typename SegmentType, typename StreamDecision>
void PacedDeliverer<InstanceType, SegmentType, StreamDecision>::updateBufferDuration(const DurationMs pendingBufferDurationToRemoveMs) {

    DurationMs duration = 0;
    //if there are additional streams in the queue, calculate the duration of each otherwise
    //just use the difference between the first and last entry.
    if(m_streamCount == 0) {
        if(!m_segments->empty()) {
            // Find the first and last segments with a valid PCR.
            // Segments currently do not have a valid PCR if they are
            // associated with a missing chunk. This ensures we don't
            // have junk values in the duration.

            typename SegmentType::LIST::reverse_iterator backIter = (*m_segments)->rbegin();
            while (backIter != (*m_segments)->rend() && !backIter->pcr.isValid()) {
                ++backIter;
            }

            if (backIter != (*m_segments)->rend()) {
                const legacy_iso13818_1::PCR deliveryClockTime = m_deliveryClock.getDeliveryTime();
                if (deliveryClockTime.isValid()) {
                    // if we will receive a negative buffer duration, default to zero.
                    if (backIter->pcr >= deliveryClockTime) {
                        duration = static_cast<DurationMs>((backIter->pcr - deliveryClockTime).toMilliseconds());
                    }
                } else {
                    typename SegmentType::LIST::const_iterator frontIter = m_segments->begin();
                    while (frontIter != m_segments->end() && !frontIter->pcr.isValid()) {
                        ++frontIter;
                    }
                    if (backIter->pcr >= frontIter->pcr) {
                        duration = static_cast<DurationMs>((backIter->pcr - frontIter->pcr).toMilliseconds());
                    }
                }
            }
        }
    } else {
        legacy_iso13818_1::PCR startPCR;
        legacy_iso13818_1::PCR endPCR;
        typename SegmentType::LIST::const_iterator segmentIterator;
        for(segmentIterator = m_segments->begin(); segmentIterator != m_segments->end(); ++segmentIterator) {
            if (!startPCR.isValid()) {
                startPCR = segmentIterator->pcr;
            }
            if (segmentIterator->pcr.isValid()) {
                endPCR = segmentIterator->pcr;
            }
            if (segmentIterator->type == legacy_abr::deliverer::paced::Segment::END_OF_STREAM) {
                if (endPCR.isValid() && startPCR.isValid()) {
                    duration += (endPCR - startPCR).toMilliseconds();
                }
                startPCR.invalidate();
                endPCR.invalidate();
            }
        }
        if (endPCR.isValid() && startPCR.isValid()) {
            duration += (endPCR - startPCR).toMilliseconds();
        }
    }
    
    setBufferDuration(duration, pendingBufferDurationToRemoveMs);
}

template<typename InstanceType, typename SegmentType, typename StreamDecision>
void PacedDeliverer<InstanceType, SegmentType, StreamDecision>::releaseSegment(SegmentType &s) {
    if(m_acknowledgedDeliveryMode == DEPRECATED_ABR_DELIVERY_MODE_NOT_DELIVERING) {
        LOG_WARNING("DISCARDING: " + s.getChunk()->getIdentifyingString());
    }
}

template<typename InstanceType, typename SegmentType, typename StreamDecision>
void PacedDeliverer<InstanceType, SegmentType, StreamDecision>::releaseSegments() {
    for (typename SegmentType::LIST::iterator i = (*m_segments)->begin(); i != (*m_segments)->end(); ++i) {
        if(i->type == legacy_abr::deliverer::paced::Segment::END_OF_CHUNK || i->type == legacy_abr::deliverer::paced::Segment::END_OF_STREAM) {
            releaseSegment(*i);
        }
    }
    (*m_segments)->clear();

    if(m_acknowledgedDeliveryMode == DEPRECATED_ABR_DELIVERY_MODE_NOT_DELIVERING) {
        for (paced::AudioSegment::LIST::iterator i = (*m_audioSegments)->begin(); i != (*m_audioSegments)->end(); ++i) {
            if(i->type == legacy_abr::deliverer::paced::Segment::END_OF_CHUNK || i->type == legacy_abr::deliverer::paced::Segment::END_OF_STREAM) {
                LOG_WARNING("DISCARDING Audio: " + i->getChunk()->getIdentifyingString());
            }
        }
    }
    (*m_audioSegments)->clear();
    m_audioBufferLevel = 0;
    m_deliveryQueue.setAudioBufferLow(false);

    if(m_acknowledgedDeliveryMode == DEPRECATED_ABR_DELIVERY_MODE_NOT_DELIVERING) {
        for (paced::WebVTTSegment::LIST::iterator i = (*m_subtitleSegments)->begin(); i != (*m_subtitleSegments)->end(); ++i) {
            LOG_WARNING("DISCARDING Subtitles: " + i->getChunk()->getIdentifyingString());
        }
    }
    (*m_subtitleSegments)->clear();
}

template<typename InstanceType, typename SegmentType, typename StreamDecision>
void PacedDeliverer<InstanceType, SegmentType, StreamDecision>::handleThreadExit() {
    if (m_hostHasHandledStartOfData) {
        m_callback.handleEndOfData();
        m_hostHasHandledStartOfData = false;
    }
    releaseSegments();
}

template<typename InstanceType, typename SegmentType, typename StreamDecision>
void PacedDeliverer<InstanceType, SegmentType, StreamDecision>::handleChunk(porting::shared_ptr<Chunk> chunk) {
    if(chunk->isFirstSegment()) {
        //if this is the first chunk then notify the host
        if(!m_hostHasHandledStartOfData) {
            m_callback.handleStartOfData();
            m_hostHasHandledStartOfData = true;
        }
    }
    if (chunk->getChunkType() != Chunk::SEGMENT_SUBTITLE && chunk->getChunkType() != Chunk::SEGMENT_AUDIO) {
        porting::shared_ptr<DownloadableSegment> segment(chunk->getDownloadableSegment());
        if(chunk->getChunkType() == Chunk::MISSING_VIDEO) {
            segment->invalidate();
        }
        if (chunk->isSegmentDownloaded()) {
            segment->calculateAccurateBitrate();// cannot be done until chunk is segmented for accurate duration.
            m_bandwidthPolicy.setContentBitrate(segment->getLabelledBitrate(), segment->getBitrate());
        }
        LOG_LOW("Ingesting segments from chunk " + chunk->getIdentifyingString());
        // If the chunks content is already contributing to the pendingBuffer, remove it.
        if(chunk->getChunkType() != Chunk::MISSING_VIDEO) {
            porting::shared_ptr<Chunk> previousChunkPointer = m_previousChunkPointer;

            // return value indicates if the end of stream was reached.
            if(m_segmenter.ingestSegments(chunk, previousChunkPointer, **m_segments)) {
                ++m_streamCount;
            }

            if(m_elapsedTimeSinceDelivererPaused.get() != NULL) {
                //Mark the time elapsed
                m_elapsedTimeSinceDelivererPaused->mark();
                //Generate a burst using zero as the reference point so that it can be added onto the delivery clock
                const legacy_iso13818_1::PCR adjustedDeliveryPosition = m_deliveryPointAcquirer.calculateCappedBurstPosition(
                    legacy_iso13818_1::PCR(0), 
                    legacy_iso13818_1::PCR().fromMilliseconds(*m_elapsedTimeSinceDelivererPaused), 
                    m_deliveryQueue.getEstimatedSegmentDuration());
                //Practically speaking, the burst duration member must be non-NULL to be able enter this condition (i.e. the clock was paused
                //after delivery began). In this case, initialise last burst to zero and treat this case as requiring a new streamingReady interaction
                const DurationMs lastBurst = m_burstDurationMs.get() != NULL ? *m_burstDurationMs : 0;
                if(lastBurst == 0 || adjustedDeliveryPosition.toMilliseconds() > lastBurst) {
                    // this shouldn't happen, because rest() function should have already triggered another burst
                    if(m_deliveryClock.getDeliveryRate() == 0) {
                        LOG_MESSAGE("Letting clock progress as normal again");
                        m_deliveryClock.setDeliveryRate(getTrickModeConfiguration().m_trickModeSpeedDirection, legacy_iso13818_1::PCR());
                    }
                } else {
                    LOG_MESSAGE("Letting clock progress as normal again with adjustment: " + porting::lexical_cast<porting::string>(adjustedDeliveryPosition.toMilliseconds()));
                    m_deliveryClock.setDeliveryRate(getTrickModeConfiguration().m_trickModeSpeedDirection, adjustedDeliveryPosition);
                }
                m_elapsedTimeSinceDelivererPaused.reset();
            }
        } else {
            if(m_elapsedTimeSinceDelivererPaused.get() != NULL) {
                // either we will wait longer than the burst duration in rest() and trigger the missing chunk notification
                // or we will get some more video before that happens and don't need to trigger the missing chunk notificatio
                // don't need to trigger missing chunk notification here
                LOG_MESSAGE("MISSING_VIDEO while clock is paused, still paused");
            } else {
                porting::shared_ptr<Chunk> previousChunkPointer = m_previousChunkPointer;

                // return value indicates if the end of stream was reached.
                if(m_segmenter.ingestSegments(chunk, previousChunkPointer, **m_segments)) {
                    ++m_streamCount;
                }
                LOG_LOW("MISSING_VIDEO added to queued data");
            }
        }
        updateBufferDuration(segment->getAmountAlreadyInBuffer());

        DurationMs durationMs = 0;
        if (segment->getSegmentDurationMs(durationMs) != DownloadableSegment::UnknownDuration) {
            m_bandwidthPolicy.setObservedChunkDurationMs(durationMs);
        }
        m_previousChunkPointer = chunk;
    } else {
        if(chunk->getChunkType() == Chunk::SEGMENT_SUBTITLE) {
            LOG_LOW("Ingesting subtitle segments from chunk " + chunk->getIdentifyingString());
            porting::shared_ptr<Chunk> previousChunkPointer; // subtitles never cross chunk boundaries
            porting::shared_ptr<GroupedSegmentListBase> chunkSegments = chunk->releaseSegmentsList<paced::WebVTTSegment::LIST>(chunk, previousChunkPointer);
            paced::WebVTTSegment::LIST &segments = *static_cast<paced::WebVTTSegment::LIST*>(chunkSegments.get());
            legacy_iso13818_1::PCR refPcr = chunk->getReferencePcr();
            for(paced::WebVTTSegment::LIST::const_iterator seg = segments.begin(); seg != segments.end(); ++seg) {
                seg->pcr -= refPcr;
            }
            (**m_subtitleSegments).moveAndAppend(segments);
        }
        if(chunk->getChunkType() == Chunk::SEGMENT_AUDIO) {
            LOG_LOW("Ingesting audio segments from chunk " + chunk->getIdentifyingString());
            porting::shared_ptr<Chunk> previousChunkPointer; // subtitles never cross chunk boundaries
            porting::shared_ptr<GroupedSegmentListBase> chunkSegments = chunk->releaseSegmentsList<paced::AudioSegment::LIST>(chunk, previousChunkPointer);
            paced::AudioSegment::LIST &segments = *static_cast<paced::AudioSegment::LIST*>(chunkSegments.get());
            DurationMs duration = 0;
            legacy_iso13818_1::PCR refPcr = chunk->getReferencePcr();
            for(paced::AudioSegment::LIST::const_iterator seg = segments.begin(); seg != segments.end(); ++seg) {
                seg->pcr -= refPcr;
                duration += seg->m_duration;
            }
            LOG_LOW("Ingested "+ porting::lexical_cast<porting::string>(duration) +"ms of audio from chunk " + chunk->getIdentifyingString());
            m_audioBufferLevel += duration;
            LOG_LOW("Audio buffer now "+ porting::lexical_cast<porting::string>(m_audioBufferLevel) +"ms of audio");
            m_deliveryQueue.setAudioBufferLow(m_audioBufferLevel < AUDIO_LOW_WATERMARK);
            (**m_audioSegments).moveAndAppend(segments);
        }
    }
    LOG_LOW("Finished ingesting chunk " + chunk->getIdentifyingString());
}

template<typename InstanceType, typename SegmentType, typename StreamDecision>
void PacedDeliverer<InstanceType, SegmentType, StreamDecision>::deliverStreamingReady(const typename SegmentType::LIST &s, const typename SegmentType::LIST::iterator &i, const bool followingFlush, const bool followingEcmPsiChange) {
    m_streamingReadyFollowsFlush = false;
    // Only enforce delay start gap between streaming ready callback and data delivery after streaming ready if we have an ECM in the chunk.
    if (i->getChunk()->getSegmentEcmTableId()) {
        m_lastDeliveredEcmDetails = EcmDetails(m_systemCounter.get(true), i->getChunk(), i->getChunk()->getSegmentEcmTableId());
    }
}

template<typename InstanceType, typename SegmentType, typename StreamDecision>
void PacedDeliverer<InstanceType, SegmentType, StreamDecision>::updateNextSleepPcr() {
    if (!(m_segments->empty() && m_audioSegments->empty() && m_subtitleSegments->empty()) && m_acknowledgedDeliveryMode != DEPRECATED_ABR_DELIVERY_MODE_NOT_DELIVERING) {
        legacy_iso13818_1::PCR firstPCR = getFrontSegmentPCR();
        switch (static_cast<DeliveryPointTimeSelector>(m_deliveryPointTimeSelector)) {
            case USE_DELIVERY_POINT_PRESENTATION_TIME:
                {
                    const legacy_iso13818_1::PCR deliveryClockInitPoint = m_deliveryPointAcquirer.getDeliveryClockInitializationPoint();
                    if (deliveryClockInitPoint.isValid() && deliveryClockInitPoint > firstPCR) {
                        m_nextSleepPcr = deliveryClockInitPoint;
                    } else {
                        m_deliveryPointTimeSelector = USE_FIRST_SEGMENT_PRESENTATION_TIME;
                        m_nextSleepPcr = firstPCR;
                    }
                }
                break;
            case USE_FIRST_SEGMENT_PRESENTATION_TIME:
                m_nextSleepPcr = firstPCR;
                break;
            default:
                // default case required for MISRA compliance - if this is an error it needs to be handled as such
                break;
        }
    }
}

template<typename InstanceType, typename SegmentType, typename StreamDecision>
legacy_iso13818_1::PCR PacedDeliverer<InstanceType, SegmentType, StreamDecision>::getSegmentPCR(const typename SegmentType::LIST::iterator video, const paced::AudioSegment::LIST::iterator audio, const paced::WebVTTSegment::LIST::iterator subtitles) {
    legacy_iso13818_1::PCR videoPCR;
    legacy_iso13818_1::PCR audioPCR;
    legacy_iso13818_1::PCR subtitlesPCR;

    if(video != (*m_segments)->end()) {
        videoPCR = video->pcr;
    }
    if(audio != (*m_audioSegments)->end()) {
        audioPCR = audio->pcr - legacy_iso13818_1::PCR().fromMilliseconds(AUDIO_DELAY);
    }
    if(subtitles != (*m_subtitleSegments)->end()) {
        subtitlesPCR = subtitles->pcr;
    }

    return legacy_iso13818_1::getEarliestTime(videoPCR, audioPCR, subtitlesPCR);
}

template<typename InstanceType, typename SegmentType, typename StreamDecision>
legacy_iso13818_1::PCR PacedDeliverer<InstanceType, SegmentType, StreamDecision>::getFrontSegmentPCR() {
    return getSegmentPCR((*m_segments)->begin(), (*m_audioSegments)->begin(), (*m_subtitleSegments)->begin());
}

template<typename InstanceType, typename SegmentType, typename StreamDecision>
MultiStreamSegmentDeliveryState PacedDeliverer<InstanceType, SegmentType, StreamDecision>::getSegmentStatus(
    const legacy_iso13818_1::PCR& checkTime, 
    const typename SegmentType::LIST::iterator video, 
    const paced::AudioSegment::LIST::iterator audio, 
    const paced::WebVTTSegment::LIST::iterator subtitles)
{
    using legacy_abr::deliverer::paced::Segment;
    MultiStreamSegmentDeliveryState state = SEGMENT_NOT_READY;
    
    if(video != (*m_segments)->end() && (video->type == Segment::STREAM_RETUNE || video->type == Segment::END_OF_STREAM)) {
        // ignore timing and and deliver these segment types as soon as possible
        state = SEGMENT_VIDEO_READY;
    } else {
        if(checkTime.isValid()) {
            legacy_iso13818_1::PCR videoPCR;
            legacy_iso13818_1::PCR audioPCR;
            legacy_iso13818_1::PCR subtitlesPCR;

            if(video != (*m_segments)->end()) {
                videoPCR = video->pcr;
            }
            if(audio != (*m_audioSegments)->end()) {
                audioPCR = audio->pcr - legacy_iso13818_1::PCR().fromMilliseconds(AUDIO_DELAY);
            }
            if(subtitles != (*m_subtitleSegments)->end()) {
                subtitlesPCR = subtitles->pcr;
            }

            legacy_iso13818_1::PCR firstPCR = legacy_iso13818_1::getEarliestTime(videoPCR, audioPCR, subtitlesPCR);
            if(firstPCR.isValid() && firstPCR <= checkTime) {
                if(firstPCR == videoPCR) {
                    state = SEGMENT_VIDEO_READY;
                } else if(firstPCR == audioPCR) {
                    state = SEGMENT_AUDIO_READY;
                } else if(firstPCR == subtitlesPCR) {
                    state = SEGMENT_SUBTITLE_READY;
                } else {
                    // not possible
                    state = SEGMENT_NOT_READY;
                }
            }
        }
    }
    return state;
}
    
template<typename InstanceType, typename SegmentType, typename StreamDecision>
MultiStreamSegmentDeliveryState PacedDeliverer<InstanceType, SegmentType, StreamDecision>::getFrontSegmentStatus(const legacy_iso13818_1::PCR& checkTime) {
    return getSegmentStatus(checkTime, (*m_segments)->begin(), (*m_audioSegments)->begin(), (*m_subtitleSegments)->begin());
}

template<typename InstanceType, typename SegmentType, typename StreamDecision>
bool PacedDeliverer<InstanceType, SegmentType, StreamDecision>::isReadyToDeliverSegment(const typename SegmentType::LIST::iterator &s) {
    legacy_iso13818_1::PCR checkTime;

    updateNextSleepPcr();

    m_discardGopToBeginDelivery = false;

    //if the stream is flowing, don't need to process it just read the clock
    if(m_deliveryPointAcquirer.readyForDelivery()) {
        checkTime = m_deliveryClock.getDeliveryTime();
    } else {
        typename DeliveryPointAcquirerType::HandleSegmentResult result = DeliveryPointAcquirerType::PROVIDE_NEXT_SEGMENT;
        
        m_deliveryPointAcquirer.setTrickModeConfiguration(getTrickModeConfiguration());

        //
        // Retrieve the last content segment in the segment list which has a 
        // valid pcr value. We'll use this to provide to the delivery point 
        // acquirer so that it can determine how much useable data is available.
        //
        typename SegmentType::LIST::reverse_iterator backSegmentIter = (*m_segments)->rbegin();
        while (backSegmentIter != (*m_segments)->rend() && (!backSegmentIter->pcr.isValid() || 
                                  !backSegmentIter->getChunk()->isSegmentDownloaded() || 
                                  backSegmentIter->type != paced::Segment::NORMAL)) {
            ++backSegmentIter;
        }

        typename SegmentType::LIST::iterator currSeg = s;

        //
        // If we found a deliverable segment, then incrementally provide the 
        // segments in the available list to the delivery point acquirer until
        // it indicates we can begin delivery, has insufficient data to deliver
        // or we run out of content to present.
        //
        bool segmentIsDeliverable = true;
        if (backSegmentIter != (*m_segments)->rend()) {
            while (result == DeliveryPointAcquirerType::PROVIDE_NEXT_SEGMENT && currSeg != (*m_segments)->end()) {
                if (currSeg->pcr.isValid() && currSeg->type == paced::Segment::NORMAL) {
                    bool containsEndOfStream = false;
                    for (typename SegmentType::LIST::iterator i = (*m_segments)->begin(); i != (*m_segments)->end(); ++i) {
                        if (i->type == deliverer::paced::Segment::END_OF_STREAM) {
                            containsEndOfStream = true;
                            break;
                        }
                    }

                    result = m_deliveryPointAcquirer.handleSegment(*currSeg, *backSegmentIter, m_deliveryQueue.getEstimatedSegmentDuration(), segmentIsDeliverable, containsEndOfStream);

                }

                if (result == DeliveryPointAcquirerType::PROVIDE_NEXT_SEGMENT) {
                    ++currSeg;
                }
            }
        }

        if (result == DeliveryPointAcquirerType::NEED_MORE_SEGMENTS || !segmentIsDeliverable) {
            // We need more data to resume playback.  Block the deliverer until we have it.
            LOG_MESSAGE("Waiting for more chunks before we can attain the delivery point.");
            
            if (!s->getChunk()) {
                LOG_WARNING("Segment type " + porting::lexical_cast<porting::string>(s->type) + " unexpectedly has no associated chunk.  May block until flush!");
            }
            
            if (!m_deliveryQueue.waitForPublishedChunk(0, s->getChunk())) {
                LOG_MESSAGE("No chunk found whilst waiting for publication of chunk to delivery queue.");
                // We couldn't download a chunk or we've been interrupted.
                // Deliver the content in the queue if we have enough data
                // to start playing at all, of reset the delivery point 
                // acquirer if not.
                if (m_deliveryPointAcquirer.handleNoMoreData()) {
                    LOG_MESSAGE("Will discard a gop because there is insufficient data to start delivery and video buffer is full.");
                    m_discardGopToBeginDelivery = true;
                }
            }
        }else if (result == DeliveryPointAcquirerType::READY_FOR_DELIVERY){
            m_initialBufferingAmountMs = m_bandwidthPolicy.getBufferDuration();
        } else {
            // MISRA requirement to terminate if-else-if with an unconditional else
        }

        // Check the moribund flag so we don't try to deliver after being asked to shutdown!
        if (m_deliveryPointAcquirer.readyForDelivery() && !m_moribund) {
            //
            // Ensure the delivery clock is initialized.
            //
            if (!m_deliveryClock.isValid()) {
                static_cast<InstanceType*>(this)->initialiseDeliveryClock(*currSeg, m_deliveryPointAcquirer.getDeliveryClockInitializationPoint(), m_deliveryPointAcquirer.getTotalFirstBurstPcr());
                m_burstDurationMs.reset(new DurationMs(-m_deliveryClock.calculateDeliveryTimeDelta(s->pcr)));
                LOG_MILESTONE("Bursting " + porting::lexical_cast<porting::string>(*m_burstDurationMs) + "ms");
            }

            {
                typename SegmentType::LIST::const_iterator lastBurstSegment = m_segments->begin();

                while (lastBurstSegment != m_segments->end() && (!lastBurstSegment->pcr.isValid() || lastBurstSegment->pcr <= m_deliveryPointAcquirer.getDeliveryClockInitializationPoint())) {
                    ++lastBurstSegment;
                }

                if (lastBurstSegment != m_segments->begin()) {
                    // We're currently pointing at the first segment that won't be delivered, so roll back.
                    --lastBurstSegment;
                }

                LOG_MILESTONE(
                    "Burst delivery calculated range from chunk " +
                    formatSegmentNumber<porting::string>(m_segments->front().getChunk()->getSegmentId()) + 
                    " (pcr " + porting::lexical_cast<porting::string>(m_segments->front().pcr.getValue()) +
                    ") to chunk " +
                    formatSegmentNumber<porting::string>(lastBurstSegment->getChunk()->getSegmentId()) +
                    " (pcr " +
                    porting::lexical_cast<porting::string>(lastBurstSegment->pcr.getValue()) +
                    ")");
            }

            //
            //mark the first segment with a discontinuity
            //
            for(
                typename SegmentType::LIST::const_iterator segmentIterator = m_segments->begin();
                segmentIterator != m_segments->end() && !markSegmentDiscontinuity(const_cast<SegmentType &>(*segmentIterator));
                ++segmentIterator) {
            }

            checkTime = m_deliveryClock.getDeliveryTime();

            m_nextSleepPcr = m_deliveryPointAcquirer.getDeliveryClockInitializationPoint();

            // Raise streaming ready.
            // The implementation of deliverStreamingReady() must ensure that the chunk is available
            // prior to an attempt to use it.
            static_cast<InstanceType*>(this)->deliverStreamingReady(m_segments, s, m_streamingReadyFollowsFlush, false);
        }
    }

    if(!m_deliveryPointAcquirer.readyForDelivery()) {
        // just check video until we have a delivery point
        return checkTime.isValid() && 
            getSegmentStatus(checkTime, s, (*m_audioSegments)->end(), (*m_subtitleSegments)->end()) == SEGMENT_VIDEO_READY;

    } else {

        return checkTime.isValid() && 
            getSegmentStatus(checkTime, s, (*m_audioSegments)->begin(), (*m_subtitleSegments)->begin()) == SEGMENT_VIDEO_READY;
    }
}

template<typename InstanceType, typename SegmentType, typename StreamDecision>
const typename SegmentType::LIST &PacedDeliverer<InstanceType, SegmentType, StreamDecision>::getSegmentsList() const {
    return m_segments;
}


template<typename InstanceType, typename SegmentType, typename StreamDecision>
ChunkSegmenter &PacedDeliverer<InstanceType, SegmentType, StreamDecision>::getChunkSegmenter() {
    return m_segmenter;
}

template<typename InstanceType, typename SegmentType, typename StreamDecision>
void PacedDeliverer<InstanceType, SegmentType, StreamDecision>::prepareForNewDelivery() {
    m_deliveryPointAcquirer.reset();
    m_deliveryPointTimeSelector = USE_DELIVERY_POINT_PRESENTATION_TIME;
    // Reset last ECM seen and related chunk.  First ECM should be delivered by streaming ready.
    m_lastDeliveredEcmDetails = EcmDetails();
}

template<typename InstanceType, typename SegmentType, typename StreamDecision>
DEPRECATED_ABR_DELIVERY_MODE PacedDeliverer<InstanceType, SegmentType, StreamDecision>::getAcknowledgedDeliveryMode() const {
    return m_acknowledgedDeliveryMode;
}

template<typename InstanceType, typename SegmentType, typename StreamDecision>
BaseSystemCounter & PacedDeliverer<InstanceType, SegmentType, StreamDecision>::getSystemCounter() const{
    return m_systemCounter;
}

} // namespace deliverer

} // namespace abr

#endif
