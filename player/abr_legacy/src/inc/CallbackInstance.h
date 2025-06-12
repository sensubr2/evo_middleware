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
#ifndef CALLBACKINSTANCE_H
#define CALLBACKINSTANCE_H

#include "AbrCommon.h"
#include "SystemCounter.h"

namespace legacy_abr {

/**
 * A callback instance that holds no state and provides no debug logging.
 * Since this class is a stub implementation it can be optimised away by the 
 * compiler.
 */
class NullCallbackInstance : private porting::noncopyable {
public:
    /// A stub inline constructor.
    NullCallbackInstance(const char *const, BaseSystemCounter &, const DurationMs) {}
    /// A stub inline destructor.
    ~NullCallbackInstance() {}
};

// Only provide callback debug logging when compiled in debug mode.
#ifdef ABR_DEBUG_BUILD

/**
 * Provides callback debug logging.
 * When a callback blocks for more than 250ms, on returning a warning message 
 * will be logged.
 * When a callback blocks for more than 10 seconds an error message will be
 * logged asynchronously before the call completes.
 */
class CallbackInstance : private porting::noncopyable {
public:
    /**
     * Log a new callback instance.
     * @param callbackName The name of the callback being made.
     * @param systemCounter The system counter instance for this session.
     */
    CallbackInstance(const char *const callbackName, BaseSystemCounter &systemCounter, const DurationMs blockedCallbackWarningThreshold);

    /**
     * Handle the return from a callback and log a warning message is necessary.
     */
    ~CallbackInstance();

    /**
     * Check if this callback is blocked and log an error message if it is.
     * The error message is issued only once.
     */
    void checkBlocked();
private:
    /// The number of milliseconds a library callback can be blocked before logging an asynchronous warning.
    static const DurationMs m_asyncBlockedCallbackWarningThresholdMs;

    /// The number of milliseconds a library callback can be blocked before logging a warning.
    const DurationMs m_blockedCallbackWarningThresholdMs;

    /// The provided label for the callback.
    const char *const m_callbackName;

    /// A timer for this callback.
    ElapsedSystemTimer m_timer;

    /// A flag to indicate if a thread blocked error message has been issued.
    Primitive<DurationMs> m_asyncBlockedCallbackWarningIssuedTime;
};

#else

/// For release mode provide an inlined stub implementation which can be optimised out by the compiler.
typedef NullCallbackInstance CallbackInstance;

#endif

} // namespace abr

#endif
