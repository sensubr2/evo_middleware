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
#ifndef DELIVERYQUEUE_H
#define DELIVERYQUEUE_H

#include "AbrCommon.h"
#include "Primitive.h"
#include "ConsumerCallback.h"

namespace abr {

class Chunk;

class BaseDeliveryQueue {
public:
    virtual ~BaseDeliveryQueue() {}
    /**
     * Publish a segment to the queue.
     * @param chunk The chunk to publish.
     */
    virtual void publish(porting::shared_ptr<Chunk> &chunk) = 0;
    /**
     * Get segments from the queue (they are removed).
     * @param segments Set to a data segment read from the delivery queue.
     * @return true if at least one segment was received.
     */
    virtual bool receive(porting::shared_ptr<Chunk> &segments, DurationMs &estimatedChunkDuration) = 0;

    /**
     * Block the calling thread for up to the given period until a chunk has
     * been published to the delivery queue or the wait is interrupted.
     * @param timeMs The number of milliseconds to block waiting for a chunk, or
     *               until a chunk is queued if the timeout is set to 0.
     * @param assetChunk A chunk from the current asset.  If provided, function
     *                   will not block if chunk count is not available for download.
     */
    virtual bool waitForPublishedChunk(const DurationMs timeMs, const Chunk *const assetChunk = 0) = 0;

    /**
     * Interrupted threads blocked waiting for chunk publication.
     */
    virtual void interruptWait() = 0;

    /**
    * Set the estimated chunk duration memeber variable in this class.
    * @param[in] durationMs the duration of a chunk in Milliseconds.
    */
    virtual void setEstimatedSegmentDuration(const DurationMs durationMs) = 0;
    
    /**
    * Gets the estimated chunk duration in milliseconds.
    * @return the estimated chunk duration in milliseconds.
    */
    virtual DurationMs getEstimatedSegmentDuration() const = 0;

    /**
     * If there has been a delivery failure, it is noted here.
     * @param[in] status The current status of the deliverer.
     */
    virtual void setDeliveryStatus(const ABR_STATUS status) = 0;

    /**
     * Gets whether the required decrypion has failed.
     * @return the current status of the deliverer.
     */
    virtual ABR_STATUS getDelivererStatus() = 0;

    /**
     * Returns whether we are currently in live mode
     * @return Whether we are in live mode.
     */
    virtual bool getIsLive() const = 0;

    /**
     * Sets Whether we are in live mode
     * @param isLive Whether we are in live mode.
     */
    virtual void setIsLive(const bool isLive) = 0;

    /**
     * Returns whether the audio buffer is currently depleted
     * @return Whether audio buffer level is low
     */
    virtual bool getAudioBufferLow() const = 0;

    /**
     * Sets whether the audio buffer is currently depleted
     * @param[in] audioBufferLow Whether audio buffer level is low
     */
    virtual void setAudioBufferLow(const bool audioBufferLow) = 0;
};

/**
 * Thread-safe queue of data received and awaiting delivery.
 */
class DeliveryQueue : public BaseDeliveryQueue, private porting::noncopyable {
public:
    /**
     * Constructor.
     */
    DeliveryQueue();
    /**
     * Destructor.
     */
    ~DeliveryQueue();
    /**
     * Publish a segment to the queue.
     * @param chunk The chunk to publish.
     */
    void publish(porting::shared_ptr<Chunk> &chunk);

    /**
     * Get segments from the queue (they are removed).
     * @param segments Set to a data segment read from the delivery queue.
     * @return true if at least one segment was received.
     */
    bool receive(porting::shared_ptr<Chunk> &segments, DurationMs &estimatedChunkDuration);

    /**
     * Block the calling thread for up to the given period until a chunk has
     * been published to the delivery queue or the wait is interrupted.
     * @param timeMs The number of milliseconds to block waiting for a chunk, or
     *               until a chunk is queued if the timeout is set to 0.
     * @param assetChunk A chunk from the current asset.  If provided, function
     *                   will not block if chunk count is not available for download.
     */
    bool waitForPublishedChunk(const DurationMs timeMs, const Chunk *const assetChunk = 0);

    /**
     * Interrupted threads blocked waiting for chunk publication.
     */
    void interruptWait();

    /**
    * Set the estimated chunk duration memeber variable in this class.
    * @param[in] durationMs the duration of a chunk in Milliseconds.
    */
    void setEstimatedSegmentDuration(const DurationMs durationMs);
    
    /**
    * Gets the estimated chunk duration in milliseconds.
    * @return the estimated chunk duration in milliseconds.
    */
    DurationMs getEstimatedSegmentDuration() const;

    /**
     * If there has been a delivery failure, it is noted here.
     * @param[in] status The current status of the deliverer.
     */
    void setDeliveryStatus(const ABR_STATUS status);

    /**
     * Gets whether the required decrypion has failed.
     * @return the current status of the deliverer.
     */
    ABR_STATUS getDelivererStatus();

    /**
     * Returns whether we are currently in live mode
     * @return Whether we are in live mode.
     */
    bool getIsLive() const;

    /**
     * Sets Whether we are in live mode
     * @param isLive Whether we are in live mode.
     */
    void setIsLive(const bool isLive);

    bool getAudioBufferLow() const;
    void setAudioBufferLow(const bool audioBufferLow);

private:
    /// A list of chunks in the delivery queue awaiting processing.
    porting::list<porting::shared_ptr<Chunk> > m_chunks;
    /// Queue mutex for the chunk list and publication condition.
    mutable porting::mutex m_mutex;
    /// A condition to indicate a chunk has been published to the queue.
    porting::condition m_chunkQueuedCondition;
    /// The approximate duration of a chunk for the current asset in milliseconds.
    DurationMs m_estimatedChunkDurationMs;
    /// has an instance of required encryption failed on the current channel.
    ABR_STATUS m_errorStatus;
    /// Stores whether the current session is running in Live or VOD mode.
    Primitive<bool> m_isLive;
    /// Stores whether the audio buffer is currently depleted.
    Primitive<bool> m_audioBufferLow;
    /// flag to skip any timed wait if we have been interrupted before the wait occurs
    Primitive<bool> m_interrupted;
};

} // namespace abr

#endif
