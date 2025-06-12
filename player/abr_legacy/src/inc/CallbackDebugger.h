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
#ifndef CALLBACKDEBUGGER_H
#define CALLBACKDEBUGGER_H

// Only provide callback debugging when compiled in debug mode.

#include "AbrCommon.h"
#include "CallbackInstance.h"
#include "Primitive.h"
#include "ThreadObject.h"

#ifdef ABR_DEBUG_BUILD

namespace legacy_abr {

/**
 * Registration point for debugging block callbacks.
 */
class CallbackDebugger : private ThreadObject<CallbackDebugger> {
public:
    /**
     * Public destructor.  Constructor is singleton only.
     * Joins the callback debugging thread.
     */
    ~CallbackDebugger();
    
    /**
     * Thread operator function.
     * Polls the registered callbacks every second and checks for blocked callbacks.
     */
    void operator()();

    /**
     * Remove a callback instance for the callback debugger.
     * @param The callback instance to remove.
     */
    static void dequeue(CallbackInstance *const ptr);

    /**
     * Add a callback instance for the callback debugger.
     * @param The callback instance to add.
     */
    static void queue(CallbackInstance *const ptr);
private:
    /**
     * Return the callback debugger singleton instance.
     * @return Singleton instance.
     */
    static CallbackDebugger &getInstance();

    /**
     * Private constructor for singleton.
     * Starts the callback debugger thread.
     */
    CallbackDebugger();

    /**
     * Add a callback instance for this callback debugger instance.
     * @param The callback instance to add.
     */
    void queueCallback(CallbackInstance *const ptr);

    /**
     * Remove a callback instance for this callback debugger instance.
     * @param The callback instance to remove.
     */
    void dequeueCallback(CallbackInstance *const ptr);

    /// A vector of registered callbacks in progress.
    porting::vector<CallbackInstance*> m_queuedCallbacks;

    // A mutex for the queued callbacks vector.
    porting::mutex m_queueMutex;

    /// A shutdown flag.
    Primitive<bool> m_moribund;
};

} // namespace abr

#endif

#endif
