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
#ifndef INTERRUPTIBLESLEEP_H
#define INTERRUPTIBLESLEEP_H

#ifndef __GNUC__
#pragma warning(push)
#pragma warning(disable:4267)
#pragma warning(pop)
#endif

namespace legacy_abr {



/**
 * Allow a thread to sleep but for another thread to wake it from the sleeping state prematurely.
 */
class InterruptibleSleepBase {
public:
    /**
     * Put the calling thread to sleep for @param timeoutMs milliseconds.
     * @return true if the sleep was completed fully.
     */
    virtual bool sleep(const unsigned long timeoutMs) = 0;
    /**
     * Allow any thread to abort a pending sleep operation.
     */
    virtual void interrupt() = 0;

};



/**
 * Allow a thread to sleep but for another thread to wake it from the sleeping state prematurely.
 */
class InterruptibleSleep: public InterruptibleSleepBase, private NotAllocatable {
public:
    InterruptibleSleep();
    ~InterruptibleSleep();
    /**
     * Put the calling thread to sleep for @param timeoutMs milliseconds.
     * @return true if the sleep was completed fully.
     */
    bool sleep(const unsigned long timeoutMs);
    /**
     * Allow any thread to abort a pending sleep operation.
     */
    void interrupt();
private:
    porting::mutex m_m;
    porting::condition m_c;
};

} // namespace abr

#endif

