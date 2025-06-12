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
#ifndef WORKTHREAD_H
#define WORKTHREAD_H

#include "WorkQueue.h"
#include "TimedWorkQueue.h"
#include "SessionLogGuard.h"
#include "AbrCommon.h"

namespace abr {

/**
 * Thread and associated work queue.
 *
 * @tparam Queue WorkQueue or TimedWorkQueue. 
 * Queue must contain pointers to something that is callable (function pointer or implements operator()).
 * Normally uses shared_ptr due to memory use and dereferencing requirements.
 *
 * The thread can be shutdown either by joining the thread (which is the default method) or by 
 * detaching the thread.
 * If the thread is to be detached then it *MUST* be created on the heap, whereas worker threads that will
 * be joined can be created on the stack.
 * Similarly if the thread is to be detached it cannot be assigned to an auto_ptr or shared_ptr since the 
 * detached thread will call its own destructor.
 */
template <class Queue>
class WorkThread : public Queue {
public:
    /** An enum used to track the state of the worker thread, so that it knows how
     * it should shut down. */
    typedef enum _WORKER_STATE {
        ALIVE,
        PAUSED,
        SHUTDOWN_JOIN,
        SHUTDOWN_DETACH
    } WORKER_STATE;

    /* Constructor */
    WorkThread()
        : m_state(SHUTDOWN_JOIN)
        , m_session(NULL)
    {
    }

    /* Destructor */
    virtual ~WorkThread();

    /**
     * This is the thread proc
     */
    void operator()();

    /**
     * Start the thread.
     */
    void start();

    /**
     * Force the  thread to stop
     */
    void shutdown(WORKER_STATE shutdownState = SHUTDOWN_JOIN);

    /**
     * @returns true if called on the work thread (m_thread), false otherwise
     */
    bool isWorkThread() const;
    
    /**
     * Puts thread into inactive mode, no entries will be processed on the queue
     */
    void pause();
    /**
     * Puts thread into active mode, queued entries will be processed
     */
    void resume();

    void setSessionAndName(ABR_SESSION session, const porting::string& name);
private:
    /** A flag to indicate if the thread has been asked to shut down. */
    WORKER_STATE m_state;
    /** mutex to protect state manipulations */
    porting::mutex m_stateMutex;
    /**
     * @returns current state (atomically)
     */
    WORKER_STATE getState();

    /** Thread itself. */
    porting::thread m_thread;

    ABR_SESSION m_session;
    porting::string m_name;
};

/* Destructor. */
template <class Queue>
WorkThread<Queue>::~WorkThread() {
    shutdown();
}

template <class Queue>
void WorkThread<Queue>::setSessionAndName(ABR_SESSION session, const porting::string& name) {
    m_session = session;
    m_name = name;
}

/** Start the thread processing loop. */
template <class Queue>
void WorkThread<Queue>::start() {
    porting::mutex::scoped_lock lock(m_stateMutex);
    m_state = ALIVE;
    porting::thread newThread(&WorkThread::operator(), this);
    m_thread.swap(newThread);
}

/** Request and wait for shutdown of the thread. */
template <class Queue>
void WorkThread<Queue>::shutdown(WORKER_STATE shutdownState) {
    bool wasAlive = false;
    {
        porting::mutex::scoped_lock lock(m_stateMutex);
        if (m_state == ALIVE || m_state == PAUSED)
        {
            wasAlive = true;
            if (shutdownState == SHUTDOWN_DETACH) {
                m_thread.detach();
            }
            m_state = shutdownState;
            Queue::interruptWait();
        }
    }

    if(wasAlive && (shutdownState == SHUTDOWN_JOIN)) {
        m_thread.join();
    }
}

template <class Queue>
void WorkThread<Queue>::pause() {
    porting::mutex::scoped_lock lock(m_stateMutex);
    if(m_state == ALIVE) {
        m_state = PAUSED;
        Queue::interruptWait();
    }
}

template <class Queue>
void WorkThread<Queue>::resume() {
    porting::mutex::scoped_lock lock(m_stateMutex);
    if(m_state == PAUSED) {
        m_state = ALIVE;
        Queue::interruptWait();
    }
}
    
template <class Queue>
typename WorkThread<Queue>::WORKER_STATE WorkThread<Queue>::getState() {
    porting::mutex::scoped_lock lock(m_stateMutex);
    return m_state;
}

template <class Queue>
bool WorkThread<Queue>::isWorkThread() const {
    return porting::this_thread::get_id() == m_thread.get_id();
}

/** Processing loop for the thread. */
template <class Queue>
void WorkThread<Queue>::operator()() {
    const SessionLogGuard logGuard(m_session, m_name);
    bool alive = true;
    while(alive) {
        // wait for work
        switch(getState())
        {
        case ALIVE:
            Queue::waitForWork(Queue::NO_TIMEOUT);
            break;
        case PAUSED:
            Queue::waitNotWorking(Queue::NO_TIMEOUT);
            break;
        case SHUTDOWN_DETACH:
        case SHUTDOWN_JOIN:
            alive = false;
            break;
        };

        // do work
        switch(getState())
        {
        case ALIVE:
            {
                typename Queue::WorkItem workItem_p;
                if (Queue::receive(workItem_p)) {
                    /* Call the received workItem to do the work */
                    (*workItem_p)();
                }
            }
            break;
        case PAUSED:
            // do nothing
            break;
        case SHUTDOWN_DETACH:
        case SHUTDOWN_JOIN:
            alive = false;
            break;
        };
    }
    
    // If the class has been shutdown in detached mode, we are 
    // effectively a zombie and so have to clean up after ourselves...
    if (getState() == SHUTDOWN_DETACH) {
        delete this;
    }
}

template<typename WorkItem>
struct WorkThreadTypes
{
    /// Work Queue which stores items in order posted
    typedef WorkQueue<porting::shared_ptr<WorkItem> > OrderedQueue;
    /// Work Thread which processes items in order posted
    typedef WorkThread<OrderedQueue> OrderedWork;
    /// Work Queue which stores items based on execution time order
    typedef TimedWorkQueue<porting::shared_ptr<WorkItem> > TimedQueue;
    /// Work Thread which processes items based on execution time order
    typedef WorkThread<TimedQueue> TimedWork;
};

} // namespace abr

#endif

