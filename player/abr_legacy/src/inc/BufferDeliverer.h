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
#ifndef BUFFERDELIVERER_H
#define BUFFERDELIVERER_H

#include "BandwidthPolicy.h"
#include "ConsumerCallback.h"
#include "ContiguousBuffer.h"
#include "DeliveryClock.h"
#include "DeliveryMode.h"
#include "DeliveryModeChangeListener.h"
#include "DeliveryQueue.h"
#include "IndexReadingManager.h"
#include "Primitive.h"
#include "StreamStatistics.h"
#include "ThreadObject.h"
#include "TSFlowController.h"
#include "Chunk.h"

namespace legacy_abr {

class Chunk;
class ChunkSegmenter;

namespace deliverer {

/**
 * Base class for delivery of data out of the library.
 */
class BufferDeliverer : public Allocatable, private ThreadObject<BufferDeliverer> {
public:
    /**
     * Construct a new buffer deliverer.
     * @param systemCounter The system counter clock source instance.
     * @param bandwidthPolicy The bandwidth policy to publish buffer duration to.
     * @param deliveryClock The delivery clock to use for pacing delivery.
     * @param deliveryQueue The delivery queue to retrieve chunks from.
     * @param streamStatistics The stream statistics to publish delivery stats to.
     * @param callback The interface to use for delivery callbacks.
     */
    BufferDeliverer(
        BaseBandwidthPolicy &bandwidthPolicy,
        DeliveryClock &deliveryClock,
        BaseDeliveryQueue &deliveryQueue,
        StreamStatistics &streamStatistics,
        DelivererCallback &callback);

    /**
     * Virtual destructor for abstract base class.
     */
    virtual ~BufferDeliverer();

    /**
     * This is the thread proc
     */
    void operator()();

    /**
     * Start the buffer deliverer.
     */
    void start();

    /**
     * Force the delivery thread to stop
     */
    void shutdown();

    /**
     * Return the chunk segmenter to use for this delivery type.
     * @return The chunk segmenter to use for this delivery type.
     */
    virtual ChunkSegmenter &getChunkSegmenter() = 0;

protected:
    /**
     * Set the duration of the buffer in milliseconds.
     * Derived classes shall call this as frequently as possible to update the current buffer level.
     * @param duration The new duration.
     * @param pendingBufferDurationToRemoveMs The amount of pending buffer duration to remove from the bandwidth policy in milliseconds.
     */
    void setBufferDuration(const DurationMs duration, const DurationMs pendingBufferDurationToRemoveMs = 0);

    void setBufferFullnessPercentage(const DurationMs duration, const DurationMs pendingBufferDurationToRemoveMs = 0);

    /**
     * Get chunks from the delivery queue.
     */
    void receiveChunks();

    /**
     * Receive one chunk
     * @param chunk The chunk that has just been extracted from the delivery queue
     */
    virtual void receiveOneChunk(porting::shared_ptr<Chunk> &chunk);

    /**
     * Update the clock used to control delivery.
     */
    void updateDeliveryTime();

    /**
     * Ask the derived class to do some work.
     * This should involve delivering TS data.
     */
    virtual void work() = 0;

    /** 
     * Ask the derived class to go to sleep for an appropriate amount of time (according
     * to its delivery schedule).
     * @return did sleep or not
     */
    virtual bool rest() = 0;

    /**
     * Notify the derived class of a loop around the delivery thread (use for logging).
     */
    virtual void tick() = 0;

    /**
     * Handle a flush chunk from the receiver.
     */
    virtual void flush() = 0;

    /**
     * Ask the derived class to handle a change of asset.
     */
    virtual void assetChanged() = 0;

    /**
     * Ask the derived class to do something useful with a chunk.
     */
    virtual void handleChunk(const porting::shared_ptr<Chunk> chunk) = 0;

    /**
     * Allow the derived class to cleanup prior to thread exiting.
     */ 
    virtual void handleThreadExit() = 0;

    /**
     * Instruct the derived class to discard all data buffered in its collections immediately.
     */
    virtual void discardEverything() = 0;


    /**
     * Return the current trick mode configuration.
     */
    const trick_mode::TrickModeConfiguration &getTrickModeConfiguration() const;

    /// A reference to the queue to receive deliverable content from.
    BaseDeliveryQueue &m_deliveryQueue;
    /// A place to publish delivery statistics.
    StreamStatistics &m_streamStatistics;
    /// The interface for delivery callbacks to use.
    DelivererCallback &m_callback;
    /// The delivery clock instance to use for pacing delivery.
    DeliveryClock &m_deliveryClock;
    /// The bandwidth policy to publish current buffer levels to.
    BaseBandwidthPolicy &m_bandwidthPolicy;
    /** A flag to indicate if the deliverer has been asked to shut down. */
    volatile bool m_moribund;
private:
    /** The trick mode being applied. */
    trick_mode::TrickModeConfiguration m_trickModeConfiguration;
    /** The delivery mode for the processed chunks */
    Chunk::ChunkDeliveryMode m_chunkDeliveryMode;
};

} // namespace deliverer
} // namespace abr

#endif
