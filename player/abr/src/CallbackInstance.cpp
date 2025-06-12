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
#include "EnableLogging.h"
#ifdef ABR_DEBUG_BUILD

#include "CallbackInstance.h"
#include "CallbackDebugger.h"
#include "SystemCounter.h"

namespace abr {

const DurationMs CallbackInstance::m_asyncBlockedCallbackWarningThresholdMs = 10000;

CallbackInstance::CallbackInstance(const char *const callbackName, BaseSystemCounter &systemCounter, const DurationMs blockedCallbackWarningThreshold) :
    m_blockedCallbackWarningThresholdMs(blockedCallbackWarningThreshold),
    m_callbackName(callbackName),
    m_timer(systemCounter) {
    CallbackDebugger::queue(this);
}

CallbackInstance::~CallbackInstance() {
    CallbackDebugger::dequeue(this);
    if (m_asyncBlockedCallbackWarningIssuedTime != 0) {
        LOG_ERROR("Blocked callback " + m_callbackName + " returned after " + porting::lexical_cast<porting::string>(m_timer.elapsed()) + "ms");
    } else if (m_callbackName && m_timer.elapsed() > m_blockedCallbackWarningThresholdMs) {
        LOG_WARNING("Callback " + m_callbackName + " blocked for " + porting::lexical_cast<porting::string>(m_timer.elapsed()) + "ms");
    } else {
        // MISRA requirement to terminate if-else-if with an unconditional else
    }
}

void CallbackInstance::checkBlocked() {
    if (m_timer.elapsed() > m_asyncBlockedCallbackWarningThresholdMs) {
        if (m_asyncBlockedCallbackWarningIssuedTime == 0) {
            m_asyncBlockedCallbackWarningIssuedTime = m_timer.elapsed();
            LOG_ERROR("Callback " + m_callbackName + " has not returned for " + porting::lexical_cast<porting::string>(m_timer.elapsed()) + "ms.  Thread is blocked!");
        } else if (m_timer.elapsed() - m_asyncBlockedCallbackWarningIssuedTime >= m_asyncBlockedCallbackWarningThresholdMs) { 
            m_asyncBlockedCallbackWarningIssuedTime = m_timer.elapsed();
            LOG_ERROR("Callback " + m_callbackName + " has not returned for " + porting::lexical_cast<porting::string>(m_timer.elapsed()) + "ms.  Thread is still blocked!");
        } else {
            // MISRA requirement to terminate if-else-if with an unconditional else
        }
    }
}

} // namespace abr // LCOV_EXCL_LINE

#endif
