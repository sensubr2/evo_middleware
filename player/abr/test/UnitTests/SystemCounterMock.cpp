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

#include "AbrCommon.h"
#include "SystemCounterMock.h"
#include "DelivererContextLoop.h"

#include <errno.h>

#ifdef WIN32
#include <windows.h> // Needed for timeGetTime
#if (defined WINAPI_FAMILY) && ((WINAPI_FAMILY & WINAPI_FAMILY_APP) == WINAPI_FAMILY_APP)
#include <synchapi.h> // Needed for Windows 8 App syncing
#else
#include <mmsystem.h>
#endif
#endif


namespace abr {

class DeliveryQueue;


struct SystemCounterMockInfo
{
    SystemCounterMockInfo():staticCounter(0),hasToStop(false),defaultValue(100){}

	unsigned long staticCounter;
	porting::mutex systemCounterMutex;
	porting::mutex systemCounterTimeMutex;
	porting::condition systemCounterCondition;
	porting::shared_ptr<porting::vector<DurationMs> > times;
	bool hasToStop;
	DurationMs defaultValue;

};

SystemCounterMockInfo systemCounterMockInfo;

namespace deliverer {




	DelivererContextLoop::DelivererContextLoop()
	{
        porting::mutex::scoped_lock lock(systemCounterMockInfo.systemCounterMutex);
        if(systemCounterMockInfo.hasToStop) {
            LOG_MESSAGE("Stopping Deliverer Execution ");
            systemCounterMockInfo.systemCounterCondition.wait(lock, porting::make_until_false(systemCounterMockInfo.hasToStop));
            LOG_MESSAGE("Resuming Deliverer Execution ");
        }
    }
	DelivererContextLoop::~DelivererContextLoop()
	{
		porting::mutex::scoped_lock lock(systemCounterMockInfo.systemCounterTimeMutex);
		// get the two last values, the difference will be the duration of the segment
		// so let move the clock almost (-1) to this point, to avoid increase the deliveryTimeClock after the sleep
        if (systemCounterMockInfo.times.get() && systemCounterMockInfo.times->size()>1){
            DurationMs d = systemCounterMockInfo.times->back();
            systemCounterMockInfo.times->pop_back();
            d = (systemCounterMockInfo.times->back()-d)-1;
            systemCounterMockInfo.staticCounter += d>0?d:0;
        }
        else {
            DurationMs d = systemCounterMockInfo.defaultValue;
            systemCounterMockInfo.staticCounter+=d;
        }
	}

}
namespace test{

void resumeExecution(){
	porting::mutex::scoped_lock lock(systemCounterMockInfo.systemCounterMutex);
    LOG_MESSAGE("Setting stop flag to False");
	systemCounterMockInfo.hasToStop = false;
    systemCounterMockInfo.systemCounterCondition.notify_one();
}
void stopExecution(){
	porting::mutex::scoped_lock lock(systemCounterMockInfo.systemCounterMutex);
    LOG_MESSAGE("Setting stop flag to True");
	systemCounterMockInfo.hasToStop = true;
    systemCounterMockInfo.systemCounterCondition.notify_one();
}

void setTimeIncrements(porting::shared_ptr<porting::vector<DurationMs> > vector){
	porting::mutex::scoped_lock lock(systemCounterMockInfo.systemCounterTimeMutex);
	systemCounterMockInfo.times = vector;
	porting::vector<DurationMs>::reverse_iterator rit = vector->rbegin();
	int null_times =0;
	while (*rit<1){
		rit++;
		null_times++;
	}
	DurationMs d1 = *rit;
	DurationMs d2 = vector->front();
	DurationMs d3 = (d2-d1)/(vector->size()-null_times);
    systemCounterMockInfo.defaultValue = (d3<100)?d3:systemCounterMockInfo.defaultValue;
}

}
void deliverySleep(BaseDeliveryQueue &q, const DurationMs sleepyTime, const bool isSegmentDriven) {
	porting::mutex::scoped_lock lock(systemCounterMockInfo.systemCounterMutex);
    if(systemCounterMockInfo.hasToStop) {
        LOG_MESSAGE("Stopping Deliverer Execution ");
        systemCounterMockInfo.systemCounterCondition.wait(lock, porting::make_until_false(systemCounterMockInfo.hasToStop));
        LOG_MESSAGE("Resuming Deliverer Execution ");
    }
}

SystemCounter::SystemCounter(SystemCounterCallback *callback)
  : m_callback(callback)
{
}

SystemCounter::~SystemCounter() {
}

AbsoluteTimeValue SystemCounter::get(const bool requestSystemClock) {
    return systemCounterMockInfo.staticCounter;
}

AbsoluteTimeValue SystemCounter::getSystemTime() {

#ifndef __GNUC__
#if (defined WINAPI_FAMILY) && ((WINAPI_FAMILY & WINAPI_FAMILY_APP) == WINAPI_FAMILY_APP)
    porting::uint64_t unbiasedTime;
    QueryUnbiasedInterruptTime(&unbiasedTime);
    // UnbiasedInterruptTime is in 100 ns units, so divide by 10000 to convert to ms
    m_mostRecentSystemClockTime = static_cast<AbsoluteTimeValue>(unbiasedTime / 10000);
#else
    m_mostRecentSystemClockTime = ::timeGetTime();
#endif
#else
    timeval currentTime;
    if (gettimeofday(&currentTime, 0) == 0) {
        m_mostRecentSystemClockTime = static_cast<AbsoluteTimeValue>(currentTime.tv_sec * 1000 + currentTime.tv_usec / 1000);
    } else {
        LOG_ERROR("System clock query call failed. errno=" + porting::lexical_cast<porting::string>(errno));
    }
#endif
    return m_mostRecentSystemClockTime;
}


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
    m_state.m_ptsClockNeedsReseed = SystemCounterState::RESEED_REQUIRED;
}

ElapsedSystemTimer::ElapsedSystemTimer(BaseSystemCounter &systemCounter) :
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

ElapsedSystemTime::ElapsedSystemTime(BaseSystemCounter &systemCounter) :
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

