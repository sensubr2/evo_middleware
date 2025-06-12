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

#include "CallbackDebugger.h"

namespace abr {

#ifndef __GNUC__
#pragma warning (push)
// Disable warning for use of 'this' in member initialization list.
#pragma warning (disable : 4355)
#endif

CallbackDebugger::CallbackDebugger() {
    ThreadObject<CallbackDebugger>::start(*this);
}

#ifndef __GNUC__
#pragma warning (pop)
#endif

CallbackDebugger::~CallbackDebugger() {
    m_moribund = true;
    ThreadObject<CallbackDebugger>::join();
}

void CallbackDebugger::operator()() {
    while (!m_moribund) {
        porting::sleep(1000);
        porting::mutex::scoped_lock lock(m_queueMutex);

        for (porting::vector<CallbackInstance*>::const_iterator i = m_queuedCallbacks.begin(); i != m_queuedCallbacks.end(); ++i) {
            // Elements can be null after dequeue of an item where there are
            // multiple callbacks in progress.
            if (*i) {
                (*i)->checkBlocked();
            }
        }
    }
}

CallbackDebugger &CallbackDebugger::getInstance() {
    static CallbackDebugger instance;
    return instance;
}

void CallbackDebugger::queue(CallbackInstance *const ptr) {
    getInstance().queueCallback(ptr);
}

void CallbackDebugger::dequeue(CallbackInstance *const ptr) {
    getInstance().dequeueCallback(ptr);
}

void CallbackDebugger::queueCallback(CallbackInstance *const ptr) {
    porting::mutex::scoped_lock lock(m_queueMutex);
    m_queuedCallbacks.push_back(ptr);
}

void CallbackDebugger::dequeueCallback(CallbackInstance *const ptr) {
    porting::mutex::scoped_lock lock(m_queueMutex);
    
    bool beginShift = false;
    for (size_t count = 0; count < m_queuedCallbacks.size(); ++count) {
        if (m_queuedCallbacks[count] == ptr) {
            m_queuedCallbacks[count] = 0;
            beginShift = true;
        } else if (beginShift) {
            m_queuedCallbacks[count - 1] = m_queuedCallbacks[count];
        } else {
            // MISRA requirement to terminate if-else-if with an unconditional else
        }
    }

    if (beginShift) {
        m_queuedCallbacks.pop_back();
    }
}

} // namespace abr // LCOV_EXCL_LINE

#endif
