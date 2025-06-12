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
#include "AbrCommon.h"


namespace legacy_abr {

/** Abstract unctor base class for use with WorkThread. */
class WorkFunctor
{
public:
    /* Virtual destructor. */
    virtual ~WorkFunctor() {};

    /* Pure virtual operator() member function. Dervied classes should
     * override this to do their work. */
    virtual void operator()() = 0;
};


/**
 * Thread and associated work queue.
 *
 * @tparam workItem Pointer type of items for queue. Must point to something that
 *                  is callable (function pointer or implements operator()).
 */
template <class workItem_ptr>
class WorkThread : public WorkQueue<workItem_ptr> {
public:
    /* Constructor */
    WorkThread() : m_moribund(false) {
    };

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
    void shutdown();

private:
    /** A flag to indicate if the thread has been asked to shut down. */
    volatile bool m_moribund;

    /** Thread itself. */
    porting::thread m_thread;
};

/* Destructor. */
template <class workItem_ptr>
WorkThread<workItem_ptr>::~WorkThread() {
    shutdown();
}

/** Start the thread processing loop. */
template <class workItem_ptr>
void WorkThread<workItem_ptr>::start() {
	m_moribund = false;
    porting::thread newThread(&WorkThread::operator(), this);
    m_thread.swap(newThread);
}

/** Request and wait for shutdown of the thread. */
template <class workItem_ptr>
void WorkThread<workItem_ptr>::shutdown() {
    if (!m_moribund)
    {
        m_moribund = true;
        WorkQueue<workItem_ptr>::interruptWait();
        m_thread.join();
    }
}

/** Processing loop for the thread. */
template <class workItem_ptr>
void WorkThread<workItem_ptr>::operator()() {
    while(!m_moribund) {
        WorkQueue<workItem_ptr>::waitForWork(WorkQueue<workItem_ptr>::NO_TIMEOUT);

        workItem_ptr workItem_p;
        if (receive(workItem_p)) {
            /* Call the received workItem to do the work */
            if(!m_moribund) {
                (*workItem_p)();
            }
        }
    }
}

} // namespace abr

#endif

