/*
 * Copyright (c) 2014: NDS Limited 
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any 
 * other associated intellectual property rights are vested in NDS Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with NDS Limited. Use of this material without an express
 * licence from NDS Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 */

#ifndef __PACED_DELIVERER_TEST_H__
#define __PACED_DELIVERER_TEST_H__

#include "Chunk.h"
#include "ChunkSegmenter.h"
#include "PacedDeliverer.h"
#include "Segment.h"
#include "DeliveryClock.h"
#include "SimpleFlowController.h"

#include "gtest/gtest.h"

namespace abr {

namespace deliverer {

namespace paced {


struct ImaginarySplitter;

/**
 * In order to test delivery aspects independently of stream type, define a completely arbitrary segment type that doesn't do anything.
 */
struct UnrealSegment : unpaced::Segment {
    typedef GroupedSegmentList<UnrealSegment> LIST;
    typedef ImaginarySplitter GENERATOR;
    UnrealSegment(const iso13818_1::PCR &thePcr, const TYPE theType) : Segment(thePcr, theType) {
    }
};

/**
 * Even things that aren't real need to be marked as discontinuous.
 * The implementation does nothing.
 */
bool markSegmentDiscontinuity(UnrealSegment& f);

/**
 * Unreal segments call for imaginary splitting capabilities.
 */
struct ImaginarySplitter : public ChunkSegmenter {
    iso13818_1::PCR lastPcr;
    ImaginarySplitter(const iso13818_1::PCR &notUsed, const bool unpacedDelivererIsUsed) : lastPcr(0) {
    }
    /**
     * The input chunk is not real so create 5 arbitrary segments to cover its time range and put a start and end around them.
     */
    bool ingestSegments(porting::shared_ptr<Chunk> chunk, porting::shared_ptr<Chunk> previousChunk, UnrealSegment::LIST &outputSegments) {
        if(chunk->getChunkType() != Chunk::MISSING_VIDEO) {
            DurationMs segmentDurationMs= 0;
            (void)chunk->getDownloadableSegment()->getSegmentDurationMs(segmentDurationMs);
            //insert 5 segments to cover the full time range and book end with start and end
            UnrealSegment start(lastPcr, unpaced::Segment::START_OF_CHUNK);
            start.setChunk(chunk);
            outputSegments.push_back(start);
            for(int x=0;x<5;++x) {
                UnrealSegment s(lastPcr + iso13818_1::PCR().fromMilliseconds(segmentDurationMs * x / 4), unpaced::Segment::NORMAL);
                s.setChunk(chunk);
                outputSegments.push_back(s);
            }
            UnrealSegment end(outputSegments.back().pcr, unpaced::Segment::END_OF_CHUNK);
            end.setChunk(chunk);
            outputSegments.push_back(end);
            lastPcr = outputSegments.back().pcr;
        } else {
            // Missing video chunks only have the start of chunk and end of chunk segments, to set the duration of the chunk
            // see Segmenter::generateSegments()
            DurationMs segmentDurationMs= 0;
            (void)chunk->getDownloadableSegment()->getSegmentDurationMs(segmentDurationMs);
            //Just the start and end!
            UnrealSegment start(lastPcr, unpaced::Segment::START_OF_CHUNK);
            start.setChunk(chunk);
            outputSegments.push_back(start);
            UnrealSegment end(lastPcr + iso13818_1::PCR().fromMilliseconds(segmentDurationMs), unpaced::Segment::END_OF_CHUNK);
            end.setChunk(chunk);
            outputSegments.push_back(end);
            lastPcr = outputSegments.back().pcr;
        }
        return false;
    }
    /**
     * The input chunk is not real so there is nothing to generate (all done at ingest time).
     */
    virtual void generateSegments(Chunk &chunk) {
    }
    virtual porting::string getSegmenterName() const { return "ImaginarySplitter"; };
};

/**
 * Handler for all the deliverer callbacks in this figment of imagination.
 * I have granted a waiver not to document all of the empty methods in this class :)
 */
struct PacedDeliverCallbackHandler : public abr::DelivererCallback {
    ///Used to store the pointers provided in start of chunk callbacks (gives both number of calls and their data)
    porting::vector<const ABR_CHUNK_INFO *> m_startOfChunkCalls;
    virtual void handleStartOfData() {
    }
    virtual void handleStartOfChunk(const ABR_CHUNK_INFO *segmentInfo) {
        m_startOfChunkCalls.push_back(segmentInfo);
    }
    virtual void handleData(const unsigned char *const ts, const unsigned long tsLength, const unsigned int streamFlags) {
    }
    virtual void renderData(const ABR_RENDER_TYPE renderData) {
    }
    virtual void handleEndOfChunk() {
    }
    virtual void handleEndOfData() {
    }
    virtual void handleStreamingReady(const ABR_CHUNK_INFO &chunkInfo, const bool followingFlush, const bool followingEcmPsiChange) {
    }
    virtual void handleInitialContentUnavailable() {
    }
    virtual void handleDeliveryModeChangeCompleteNotification(const ABR_DELIVERY_MODE oldDeliveryMode, const ABR_DELIVERY_MODE newDeliveryMode) {
    }
    virtual void handleFlushCompleteNotification() {
    }
    virtual bool handleDelayStart(const ABR_CHUNK_INFO &chunkInfo) {
        return false;
    }
    virtual void handleFlushChunkTokens(ABR_CHUNK_TOKEN_ENTRY *tokens, const int tokenCount) {
        for(int i = 0; i < tokenCount; ++i) {
            tokens[i].flushResult = ABR_CHUNK_TOKEN_ENTRY::Flushed;
        }
    }
    virtual void handleStatusNotification(const ABR_STATUS status) {
    }
    virtual void handleStatistics(ABR_FEEDBACK_DETAIL &feedback){
    }
    virtual int checkUrlProximity(const char *url, int *localThreshold) {
        return 0;
    }
    virtual ABR_HANDLE_PROXIMITY_CHANGE_RETURNS handleProximityChange(const int oldProximity, const int newProximity) {
        return ABR_HANDLE_PROXIMITY_CHANGE_STOP_PLAYBACK;
    }
    virtual void handleAudio(const ABR_PES *const pes, const unsigned int streamFlags) {
    }
    virtual void handleDemuxDataAvailable(const ABR_H264_NAL *const nals, const unsigned long nalCount, const ABR_AUDIO_SPECIFIC_CONFIG *const audioSpecificConfig) {
    }
    virtual void handleH264Video(const ABR_PES *const pes, const ABR_H264_NAL *const nals, const unsigned long nalCount) {
    }
    virtual void handleTick(const ABR_PTS_90_KHZ tick) {
    }
    virtual void handleAllPes(const ABR_PES *const pes, const unsigned int streamFlags) {
    }
    virtual void selectionStateChangeNotification(SelectionState oldState, SelectionState newState) {}
};

/**
 * Defeat the NotAllocatable base class with this wrapper to allocate on the heap.
 */
template<typename T>
class NotAllocatableWrapper : private abr::porting::noncopyable {
public:
    NotAllocatableWrapper() : m_contained(0) {
    }
    template<typename T1>
    NotAllocatableWrapper(T1 &t) : m_contained(t) {
    }
    template<typename T1, typename T2, typename T3>
    NotAllocatableWrapper(T1 &t1, T2 &t2, T3 &t3) : m_contained(t1, t2, t3) {
    }
    template<typename T1, typename T2, typename T3, typename T4>
    NotAllocatableWrapper(T1& t1, T2& t2, T3& t3, T4& t4) : m_contained(t1, t2, t3, t4) {
    }
    operator T &() {
        return m_contained;
    }

    T & operator *() {
        return m_contained;
    }
private:
    T m_contained;
};

/**
 * Exercises the PacedDeliverer template class in an imaginary domain of unreal segments.
 */
class PacedDelivererTest : public ::testing::Test {
public:
    static const DurationMs m_duration = 5000;
    virtual void SetUp();
    virtual void TearDown();

protected:
    friend class Fixture;
    /**
     * Useful inner class which extends the PacedDeliverer template (under test)
     */
    class Fixture : public PacedDeliverer<Fixture, UnrealSegment, SimpleFlowController<UnrealSegment> > {
    public:
        Fixture(PacedDelivererTest &parent) : 
            PacedDeliverer<Fixture, UnrealSegment, SimpleFlowController<UnrealSegment> >(
                NULL,
                parent.m_systemCounter, 
                *parent.m_bandwidthPolicy, 
                *parent.m_deliveryClock, 
                parent.m_deliveryQueue, 
                parent.m_streamStatistics, 
                parent.m_deliveryMode, 
                parent.m_callbacks, 
                parent.getBurstSize(), 
                iso13818_1::PCR(),
                0u),
            m_parent(parent) {
        }
        void dispatchSegments(bool finishedWithChunk = false) {
        }
        unsigned long deliverSegment(const UnrealSegment &s) {
            LOG_MESSAGE("Delivering unreal segment: " + porting::lexical_cast<porting::string>(s.pcr.toMilliseconds()));
            return 0;
        }

        virtual void handleChunk(const porting::shared_ptr<abr::Chunk> chunk) {
            PacedDeliverer<Fixture, UnrealSegment, SimpleFlowController<UnrealSegment> >::handleChunk(chunk);
        }
        void deliverStreamingReady(const UnrealSegment::LIST &s, const UnrealSegment::LIST::iterator &i, const bool followingFlush, const bool followingEcmPsiChange) {
        }
        virtual void initialiseDeliveryClock(const UnrealSegment &s, const iso13818_1::PCR &flowTransitionPoint, const iso13818_1::PCR &totalFirstBurstPcr) {
            //Delegate the initialisation call to the delivery clock
            m_deliveryClock.initialiseDeliveryTime(flowTransitionPoint, totalFirstBurstPcr);
        }
    private:
        PacedDelivererTest &m_parent;
    };
    ///Object under test
    porting::auto_ptr<Fixture> m_deliverer;
    ///{
    ///@group friend functions to access private members of the object under test
    ElapsedSystemTime *getElapsedTimerSincePause() const {
        return m_deliverer->m_elapsedTimeSinceDelivererPaused.get();
    }
    /**
     * @see PacedDeliverer::deliverFirstSegment().
     */
    bool deliverFirstSegment() {
        return m_deliverer->deliverFirstSegment();
    }
    /**
     * @see BufferDeliverer::work()
     */
    void work() {
        m_deliverer->work();
    }
    /**
     * Advance the delivery clock by the amount specified to simulate time advancing.
     */
    void advanceClock(const DurationMs amount) {
        m_systemCounter.m_msTick += amount;
        m_deliverer->updateDeliveryTime();
        m_deliverer->rest();
    }
    /**
     * Checks if the initialization state is DISCARDING_SEEK.
     */ 
    template<typename FlowControllerType, typename SegmentType>
    bool isInInitializationState() {
        return m_deliverer->m_deliveryPointAcquirer.m_initializationState == 
            DeliveryPointAcquirer<FlowControllerType,SegmentType>::DISCARDING_SEEK;
    }
    /**
     * Inject a chunk into the object under test.
     */
    void injectChunk() {
        m_deliverer->handleChunk(m_chunk);
    }
    /**
     * Inject a chunk into the object under test.
     */
    void injectMissingChunk() {
        m_deliverer->handleChunk(m_missingChunk);
    }

    /** 
     * Signal an underflow from the client.
     */
    void handleUnderflow() {
        m_deliverer->handleUnderflow();
    }
    ///@}
    /**
     * Allows derived classes to override the burst size.
     */
    virtual DurationMs getBurstSize() const {
        return 0;
    }

    /**
     * Time is also imaginary in this world; controlled by the test itself.
     */ 
    struct UnrealSystemCounter : public abr::BaseSystemCounter {
        virtual AbsoluteTimeValue get(const bool requestSystemClock) {
            return m_msTick;
        }
        Primitive<AbsoluteTimeValue> m_msTick;
    };
    ///A delivery queue
    abr::DeliveryQueue m_deliveryQueue;
    ///Imaginary time
    UnrealSystemCounter m_systemCounter;
    ///The bandwidth policy
    porting::auto_ptr<NotAllocatableWrapper<abr::BandwidthPolicy> > m_bandwidthPolicy;
    ///The delivery clock
    porting::auto_ptr<NotAllocatableWrapper<abr::deliverer::DeliveryClock> > m_deliveryClock;
    ///The stream statistics
    abr::StreamStatistics m_streamStatistics;
    ///The delivery mode
    abr::DeliveryMode m_deliveryMode;
    ///Handler for callbacks made from the object under test
    PacedDeliverCallbackHandler m_callbacks;
    ///A segment counter used to satisfy the DownloadableSegment interface
    abr::porting::shared_ptr<SegmentCount> m_counter;
    ///A downloadable segment used to satisfy the Chunk interface
    porting::shared_ptr<DownloadableSegment> m_segment;
    ///The chunk to inject into the deliverer
    porting::shared_ptr<Chunk> m_chunk;
    ///The MISSING_VIDEO chunk to inject into the deliverer
    porting::shared_ptr<Chunk> m_missingChunk;

};

} //namespace test
} //namespace abr
}

#endif //__PACED_DELIVERER_TEST_H__
