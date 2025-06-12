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
#ifndef WORKQUEUE_H
#define WORKQUEUE_H

#include "AbrCommon.h"
#include "Primitive.h"


namespace legacy_abr {


/**
 * Thread-safe queue of work to process.
 *
 * This code is based on the DeliveryQueue. When it's all working, the
 * DevliveryQueue could be implemented in terms of this.
 */
template <class queueItem>
class WorkQueue : private porting::noncopyable {
public:
    /** Value indicating a wait should be as long as necessary. */
    enum { NO_TIMEOUT = 0 };

    /**
     * Constructor.
     */
    WorkQueue() {};
    /**
     * Destructor.
     */
    virtual ~WorkQueue();
    /**
     * Post work to the queue.
     * @param item The item to post.
     */
    void post(queueItem & item);
    /**
     * Get segments from the queue (they are removed).
     * @return true if a queue item was received.
     */
    bool receive(queueItem & item);

    /**
     * Block the calling thread for up to the given period until a work item has
     * been added to the queue or the wait is interrupted.
     * @param timeMs The number of milliseconds to block waiting or NO_TIMEOUT.
     */
    bool waitForWork(const int timeMs);

    /**
     * Interrupted threads blocked waiting for work.
     */
    void interruptWait();

    /**
     * Block the calling thread for up to the given period until the work queue is empty.
     * Wait is not interruptable, will only return once queue is empty.
     * @returns true if the queue had items queued at the start of this call
     */
    bool waitUntilDrained();

private:
    /// A list of chunks in the delivery queue awaiting processing.
    porting::list<queueItem> m_workItems;
    /// Queue mutex for the chunk list and publication condition.
    mutable porting::mutex m_mutex;
    /// A condition to indicate a chunk has been published to the queue.
    porting::condition m_conditionAdded;
    porting::condition m_conditionRemoved;
};


template <class queueItem>
WorkQueue<queueItem>::~WorkQueue() {
    m_workItems.clear();
}

template <class queueItem>
void WorkQueue<queueItem>::post(queueItem & item) {
    porting::mutex::scoped_lock lock(m_mutex);
    m_workItems.push_back(item);
    m_conditionAdded.notify_one();
}

template <class queueItem>
bool WorkQueue<queueItem>::receive(queueItem & chunk) {
    porting::mutex::scoped_lock lock(m_mutex);

    const bool hadSegment = !m_workItems.empty();

    if (!m_workItems.empty()) {
        chunk = m_workItems.front();
        m_workItems.pop_front();
        m_conditionRemoved.notify_one();
    }

    return hadSegment;
}

template <class queueItem>
bool WorkQueue<queueItem>::waitForWork(const int timeMs) {
    porting::mutex::scoped_lock lock(m_mutex);

    if (m_workItems.empty()) {
        if (timeMs != NO_TIMEOUT) {
            m_conditionAdded.timed_wait(lock, porting::milliseconds(timeMs));
        } else {
            m_conditionAdded.wait(lock);
        }
    }

    return !m_workItems.empty();
}

template <class queueItem>
void WorkQueue<queueItem>::interruptWait() {
    porting::mutex::scoped_lock lock(m_mutex);
    m_conditionAdded.notify_one();
}

template <class queueItem>
bool WorkQueue<queueItem>::waitUntilDrained() {
    porting::mutex::scoped_lock lock(m_mutex);

    const bool hadSegment = !m_workItems.empty();

    while (!m_workItems.empty()) {
        m_conditionRemoved.wait(lock);
    }

    return hadSegment;
}



} // namespace abr

#endif
