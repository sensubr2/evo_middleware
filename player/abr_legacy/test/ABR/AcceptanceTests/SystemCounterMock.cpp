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

#include "SystemCounterMock.h"

#include "Sequence.h"

namespace abr {

class DeliveryQueue;

    static test::Sequence *m_activeSequence = 0;

namespace test {
    void setActiveSequence(Sequence *const sequence) {
        m_activeSequence = sequence;
    }
}


void deliverySleep(DeliveryQueue &q, const DurationMs sleepyTime, const bool isSegmentDriven) {
    if(m_activeSequence != 0 && isSegmentDriven) {
        m_activeSequence->advanceTime(sleepyTime);
    } else {
        abr::porting::sleep(sleepyTime);
    }
}

SystemCounter::SystemCounter(SystemCounterCallback *callback) 
: m_callback(callback)
{
}

SystemCounter::~SystemCounter() {
}

AbsoluteTimeValue SystemCounter::get(const bool requestSystemClock) {
    return m_callback ? static_cast<AbsoluteTimeValue>(m_callback->getLastDisplayPts()) : 0;
}

#ifdef ABR_USE_DECODER_CLOCK

void SystemCounter::disableCallbacks() {
	porting::mutex::scoped_lock lock(m_accessorMutex);
	m_callbacksEnabled = false;
}

void SystemCounter::enableCallbacks() {
	porting::mutex::scoped_lock lock(m_accessorMutex);
	m_callbacksEnabled = true;
}
void SystemCounter::resetCallback() {
    porting::mutex::scoped_lock lock(m_accessorMutex);
    LOG_MILESTONE("Requiring decoder clock reseed.");
    m_ptsClockNeedsReseed = RESEED_REQUIRED;
}

#endif



ElapsedSystemTimer::ElapsedSystemTimer(SystemCounter &systemCounter) :
m_mark(systemCounter.get()),
m_systemCounter(systemCounter) {
}

void ElapsedSystemTimer::restart()
{
    m_mark = m_systemCounter.get();
}

DurationMs ElapsedSystemTimer::elapsed() const
{
    return m_systemCounter.get() - m_mark;
}

ElapsedSystemTime::ElapsedSystemTime(SystemCounter &systemCounter) :
	m_systemCounter(systemCounter),
    m_constructionTime(m_systemCounter.get()),
    m_elapsed(0) {
}

DurationMs ElapsedSystemTime::mark() {
    m_elapsed = m_systemCounter.get() - m_constructionTime;
    return m_elapsed;
}

ElapsedSystemTime::operator DurationMs() const {
    return m_elapsed;
}


} //namespace abr

