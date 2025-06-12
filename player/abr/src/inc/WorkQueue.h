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

namespace abr {

namespace PriorityQueue {
    /// Priority levels for use with WorkQueue<xxx>::post()
    enum priority{
        PRIO_LOW, ///< Items are placed at the back of queue and picked on FIFO basis.
        PRIO_HIGH ///< Picked up earlier than items with LOW priority.
    };
}

/** Abstract functor base class for use with WorkQueue. */
class WorkFunctor
{
public:
    /* Virtual destructor. */
    virtual ~WorkFunctor() {};

    /* Pure virtual operator() member function. Derived classes should
     * override this to do their work. */
    virtual void operator()() = 0;
};

/**
 * Thread-safe queue of work to process.
 *
 * This code is based on the DeliveryQueue. When it's all working, the
 * DevliveryQueue could be implemented in terms of this.
 */
template <class queueItem>
class WorkQueue : private porting::noncopyable {
public:
    typedef queueItem WorkItem;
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
     * @param prio decides the item postion in the queue
     * if HIGH prio item then will be added before LOW pririty items
     * else push back in the queue
     */
    void post(queueItem& item, PriorityQueue::priority prio = PriorityQueue::PRIO_LOW);

    /**
     * Get segments from the queue (they are removed).
     * @return true if a queue item was received.
     */
    bool receive(queueItem & item);

    /**
     * Block the calling thread for up to the given period until a work item has
     * been added to the queue or the wait is interrupted.
     * @warning may wake up before the timeout has elapsed due to spurious interruptions
     * @param timeMs The number of milliseconds to block waiting or NO_TIMEOUT.
     * @returns true if there is new work available
     */
    virtual bool waitForWork(const int timeMs);

    /**
     * Interrupted threads blocked waiting for work.
     */
    void interruptWait();

    /**
     * Block the calling thread for up to the given period until the wait is interrupted.
     * @warning may wake up before the timeout has elapsed due to spurious interruptions
     * @param timeMs The number of milliseconds to block waiting or NO_TIMEOUT.
     */
    void waitNotWorking(const int timeMs);

    /**
     * Block the calling thread for up to the given period until the work queue is empty.
     * Wait is not interruptable, will only return once queue is empty.
     * @returns true if the queue had items queued at the start of this call
     */
    bool waitUntilDrained();

protected:

    typedef struct {
        queueItem item;
        PriorityQueue::priority  prio;
    }PriorityQueueItem;

    /// A list of chunks in the delivery queue awaiting processing.
    porting::list<PriorityQueueItem> m_workItems;
    /// Queue mutex for the chunk list and publication condition.
    mutable porting::mutex m_mutex;
    /// A condition to indicate a chunk has been published to the queue.
    porting::condition m_conditionAdded;
    porting::condition m_conditionRemoved;
    Primitive<bool,false> m_waitInterrupted;
};


template <class queueItem>
WorkQueue<queueItem>::~WorkQueue() {
    m_workItems.clear();
}

template <class queueItem>
void WorkQueue<queueItem>::post(queueItem& item, PriorityQueue::priority prio) {
    porting::mutex::scoped_lock lock(m_mutex);
    PriorityQueueItem pItem = {item, prio};
    if (pItem.prio == PriorityQueue::PRIO_HIGH && !m_workItems.empty()) {
       typename porting::list<PriorityQueueItem>::iterator it = m_workItems.begin();
       while (it != m_workItems.end()) {
            if (it->prio == PriorityQueue::PRIO_LOW)
                break;
            ++it;
        }
        m_workItems.insert(it, pItem);
    } else {
        m_workItems.push_back(pItem);
    }
    m_conditionAdded.notify_one();
}

template <class queueItem>
bool WorkQueue<queueItem>::receive(queueItem & chunk) {
    porting::mutex::scoped_lock lock(m_mutex);

    const bool hadSegment = !m_workItems.empty();

    if (!m_workItems.empty()) {
        PriorityQueueItem iTem = m_workItems.front();
        chunk = iTem.item;
        m_workItems.pop_front();
        m_conditionRemoved.notify_one();
    }

    return hadSegment;
}

template <class queueItem>
bool WorkQueue<queueItem>::waitForWork(const int timeMs) {

    porting::mutex::scoped_lock lock(m_mutex);

    struct predicate : public porting::ConditionPredicate::Predicate {
           const WorkQueue<queueItem>& self;
           predicate(const WorkQueue<queueItem>& _self):self(_self) {}
           bool operator ()() {
               return !self.m_workItems.empty() || self.m_waitInterrupted;
           }
       };
    predicate p(*this);
    
    if (timeMs != NO_TIMEOUT) {
        m_conditionAdded.timed_wait(lock, porting::milliseconds(timeMs), porting::ConditionPredicate(p));
    } else {
        m_conditionAdded.wait(lock, porting::ConditionPredicate(p));
    }
    m_waitInterrupted = false;
    return !m_workItems.empty();
}

template <class queueItem>
void WorkQueue<queueItem>::interruptWait() {
    porting::mutex::scoped_lock lock(m_mutex);
    m_waitInterrupted = true;
    m_conditionAdded.notify_all();
}

template <class queueItem>
void WorkQueue<queueItem>::waitNotWorking(const int timeMs) {
    porting::mutex::scoped_lock lock(m_mutex);

    struct predicate : public porting::ConditionPredicate::Predicate {
           const WorkQueue<queueItem>& self;
           predicate(const WorkQueue<queueItem>& _self):self(_self) {}
           bool operator ()() {
               return self.m_waitInterrupted;
           }
       };
    predicate p(*this);
    
    if (timeMs != NO_TIMEOUT) {
        m_conditionAdded.timed_wait(lock, porting::milliseconds(timeMs), porting::ConditionPredicate(p));
    } else {
        m_conditionAdded.wait(lock, porting::ConditionPredicate(p));
    }
    m_waitInterrupted = false;
}

template <class queueItem>
bool WorkQueue<queueItem>::waitUntilDrained() {
    porting::mutex::scoped_lock lock(m_mutex);
    const bool hadSegment = !m_workItems.empty();
    m_conditionRemoved.wait(lock, porting::make_until_empty(m_workItems));
    return hadSegment;
}



} // namespace abr

#endif
