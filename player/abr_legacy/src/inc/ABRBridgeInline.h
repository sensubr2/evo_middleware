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
#ifndef ABRBRIDGEINLINE_H
#define ABRBRIDGEINLINE_H

#include "ABRBridgeBase.h"

#include "Casts.h"
#include "CallbackInstance.h"
#include "Casts.h"

namespace legacy_abr {

template<typename CallbackInstanceType, typename Func>
void AbrBridgeBase::execCallback(const char *const callbackName, const int maxDurationMs, Func f) {
    CallbackLogger logCall(callbackName, union_cast<void*>(f));
    if (f) {
        CallbackInstanceType callbackInstance(callbackName, m_systemCounter, maxDurationMs);
        f();
    }
}

template<typename CallbackInstanceType, typename Func, typename Arg1>
void AbrBridgeBase::execCallback(const char *const callbackName, const int maxDurationMs, Func f, Arg1 a1) {
    CallbackLogger logCall(callbackName, union_cast<void*>(f), a1);
    if (f) {
        CallbackInstanceType callbackInstance(callbackName, m_systemCounter, maxDurationMs);
        f(a1);
    }
}

template<typename CallbackInstanceType, typename Func, typename Arg1, typename Arg2>
void AbrBridgeBase::execCallback(const char *const callbackName, const int maxDurationMs, Func f, Arg1 a1, Arg2 a2) {
    CallbackLogger logCall(callbackName, union_cast<void*>(f), a1, a2);
    if (f) {
        CallbackInstanceType callbackInstance(callbackName, m_systemCounter, maxDurationMs);
        f(a1, a2);
    }
}

template<typename CallbackInstanceType, typename Func, typename Arg1, typename Arg2, typename Arg3>
void AbrBridgeBase::execCallback(const char *const callbackName, const int maxDurationMs, Func f, Arg1 a1, Arg2 a2, Arg3 a3) {
    CallbackLogger logCall(callbackName, union_cast<void*>(f), a1, a2, a3);
    if (f) {
        CallbackInstanceType callbackInstance(callbackName, m_systemCounter, maxDurationMs);
        f(a1, a2, a3);
    }
}

template<typename CallbackInstanceType, typename Func, typename Arg1, typename Arg2, typename Arg3, typename Arg4>
void AbrBridgeBase::execCallback(const char *const callbackName, const int maxDurationMs, Func f, Arg1 a1, Arg2 a2, Arg3 a3, Arg4 a4) {
    CallbackLogger logCall(callbackName, union_cast<void*>(f), a1, a2, a3, a4);
    if (f) {
        CallbackInstanceType callbackInstance(callbackName, m_systemCounter, maxDurationMs);
        f(a1, a2, a3, a4);
    }
}

template<typename CallbackInstanceType, typename Func, typename ReturnType>
ReturnType AbrBridgeBase::execNonVoidCallback(const char *const callbackName, const int maxDurationMs, Func f, ReturnType defaultReturnValue) {
    CallbackLogger logCall(callbackName, union_cast<void*>(f));
    ReturnType rv = defaultReturnValue;
    if (f) {
        CallbackInstanceType callbackInstance(callbackName, m_systemCounter, maxDurationMs);
        rv = f();
    }
    return logCall.returnValue(rv);
}

template<typename CallbackInstanceType, typename Func, typename ReturnType, typename Arg1>
ReturnType AbrBridgeBase::execNonVoidCallback(const char *const callbackName, const int maxDurationMs, Func f, ReturnType defaultReturnValue, Arg1 a1) {
    CallbackLogger logCall(callbackName, union_cast<void*>(f), a1);
    ReturnType rv = defaultReturnValue;
    if (f) {
        CallbackInstanceType callbackInstance(callbackName, m_systemCounter, maxDurationMs);
        rv = f(a1);
    }
    return logCall.returnValue(rv);
}

template<typename CallbackInstanceType, typename Func, typename ReturnType, typename Arg1, typename Arg2>
ReturnType AbrBridgeBase::execNonVoidCallback(const char *const callbackName, const int maxDurationMs, Func f, ReturnType defaultReturnValue, Arg1 a1, Arg2 a2) {
    CallbackLogger logCall(callbackName, union_cast<void*>(f), a1, a2);
    ReturnType rv = defaultReturnValue;
    if (f) {
        CallbackInstanceType callbackInstance(callbackName, m_systemCounter, maxDurationMs);
        rv = f(a1, a2);
    }
    return logCall.returnValue(rv);
}

template<typename CallbackInstanceType, typename Func, typename ReturnType, typename Arg1, typename Arg2, typename Arg3>
ReturnType AbrBridgeBase::execNonVoidCallback(const char *const callbackName, const int maxDurationMs, Func f, ReturnType defaultReturnValue, Arg1 a1, Arg2 a2, Arg3 a3) {
    CallbackLogger logCall(callbackName, union_cast<void*>(f), a1, a2, a3);
    ReturnType rv = defaultReturnValue;
    if (f) {
        CallbackInstanceType callbackInstance(callbackName, m_systemCounter, maxDurationMs);
        rv = f(a1, a2, a3);
    }
    return logCall.returnValue(rv);
}

template<typename CallbackInstanceType, typename Func, typename ReturnType, typename Arg1, typename Arg2, typename Arg3, typename Arg4>
ReturnType AbrBridgeBase::execNonVoidCallback(const char *const callbackName, const int maxDurationMs, Func f, ReturnType defaultReturnValue, Arg1 a1, Arg2 a2, Arg3 a3, Arg4 a4) {
    CallbackLogger logCall(callbackName, union_cast<void*>(f), a1, a2, a3, a4);
    ReturnType rv = defaultReturnValue;
    if (f) {
        CallbackInstanceType callbackInstance(callbackName, m_systemCounter, maxDurationMs);
        rv = f(a1, a2, a3, a4);
    }
    return logCall.returnValue(rv);
}

template<typename CallbackInstanceType, typename Func, typename ReturnType, typename Arg1, typename Arg2, typename Arg3, typename Arg4, typename Arg5>
ReturnType AbrBridgeBase::execNonVoidCallback(const char *const callbackName, const int maxDurationMs, Func f, ReturnType defaultReturnValue, Arg1 a1, Arg2 a2, Arg3 a3, Arg4 a4, Arg5 a5) {
    CallbackLogger logCall(callbackName, union_cast<void*>(f), a1, a2, a3, a4, a5);
    ReturnType rv = defaultReturnValue;
    if (f) {
        CallbackInstanceType callbackInstance(callbackName, m_systemCounter, maxDurationMs);
        rv = f(a1, a2, a3, a4, a5);
    }
    return logCall.returnValue(rv);
}

template<typename CallbackInstanceType, typename Func, typename ReturnType, typename Arg1, typename Arg2, typename Arg3, typename Arg4, typename Arg5, typename Arg6>
ReturnType AbrBridgeBase::execNonVoidCallback(const char *const callbackName, const int maxDurationMs, Func f, ReturnType defaultReturnValue, Arg1 a1, Arg2 a2, Arg3 a3, Arg4 a4, Arg5 a5, Arg6 a6) {
    CallbackLogger logCall(callbackName, union_cast<void*>(f), a1, a2, a3, a4, a5, a6);
    ReturnType rv = defaultReturnValue;
    if (f) {
        CallbackInstanceType callbackInstance(callbackName, m_systemCounter, maxDurationMs);
        rv = f(a1, a2, a3, a4, a5, a6);
    }
    return logCall.returnValue(rv);
}

template<typename CallbackInstanceType, typename Func, typename ReturnType, typename Arg1, typename Arg2, typename Arg3, typename Arg4, typename Arg5, typename Arg6, typename Arg7>
ReturnType AbrBridgeBase::execNonVoidCallback(const char *const callbackName, const int maxDurationMs, Func f, ReturnType defaultReturnValue, Arg1 a1, Arg2 a2, Arg3 a3, Arg4 a4, Arg5 a5, Arg6 a6, Arg7 a7) {
    CallbackLogger logCall(callbackName, union_cast<void*>(f), a1, a2, a3, a4, a5, a6, a7);
    ReturnType rv = defaultReturnValue;
    if (f) {
        CallbackInstanceType callbackInstance(callbackName, m_systemCounter, maxDurationMs);
        rv = f(a1, a2, a3, a4, a5, a6, a7);
    }
    return logCall.returnValue(rv);
}



} // namespace legacy_abr

#endif

