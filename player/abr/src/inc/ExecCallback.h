/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifndef EXECCALLBACK_H
#define EXECCALLBACK_H

#include "UserCallLogger.h"
#include "CallbackInstance.h"
#include "Casts.h"

namespace abr
{
    template<typename CallbackInstanceType, typename Func>
    static void execCallback(const char *const callbackName, SystemCounter& counter, const int maxDurationMs, Func f) {
        CallbackLogger logCall(callbackName, union_cast<void*>(f));
        if (f) {
            CallbackInstanceType callbackInstance(callbackName, counter, maxDurationMs);
            f();
        }
    }

    template<typename CallbackInstanceType, typename Func, typename Arg1>
    static void execCallback(const char *const callbackName, SystemCounter& counter, const int maxDurationMs, Func f, Arg1 a1) {
        CallbackLogger logCall(callbackName, union_cast<void*>(f), a1);
        if (f) {
            CallbackInstanceType callbackInstance(callbackName, counter, maxDurationMs);
            f(a1);
        }
    }

    template<typename CallbackInstanceType, typename Func, typename Arg1, typename Arg2>
    static void execCallback(const char *const callbackName, SystemCounter& counter, const int maxDurationMs, Func f, Arg1 a1, Arg2 a2) {
        CallbackLogger logCall(callbackName, union_cast<void*>(f), a1, a2);
        if (f) {
            CallbackInstanceType callbackInstance(callbackName, counter, maxDurationMs);
            f(a1, a2);
        }
    }

    template<typename CallbackInstanceType, typename Func, typename Arg1, typename Arg2, typename Arg3>
    static void execCallback(const char *const callbackName, SystemCounter& counter, const int maxDurationMs, Func f, Arg1 a1, Arg2 a2, Arg3 a3) {
        CallbackLogger logCall(callbackName, union_cast<void*>(f), a1, a2, a3);
        if (f) {
            CallbackInstanceType callbackInstance(callbackName, counter, maxDurationMs);
            f(a1, a2, a3);
        }
    }

    template<typename CallbackInstanceType, typename Func, typename Arg1, typename Arg2, typename Arg3, typename Arg4>
    static void execCallback(const char *const callbackName, SystemCounter& counter, const int maxDurationMs, Func f, Arg1 a1, Arg2 a2, Arg3 a3, Arg4 a4) {
        CallbackLogger logCall(callbackName, union_cast<void*>(f), a1, a2, a3, a4);
        if (f) {
            CallbackInstanceType callbackInstance(callbackName, counter, maxDurationMs);
            f(a1, a2, a3, a4);
        }
    }

    template<typename CallbackInstanceType, typename Func, typename Arg1, typename Arg2, typename Arg3, typename Arg4, typename Arg5>
    static void execCallback(const char *const callbackName, SystemCounter& counter, const int maxDurationMs, Func f, Arg1 a1, Arg2 a2, Arg3 a3, Arg4 a4, Arg5 a5) {
        CallbackLogger logCall(callbackName, union_cast<void*>(f), a1, a2, a3, a4, a5);
        if (f) {
            CallbackInstanceType callbackInstance(callbackName, counter, maxDurationMs);
            f(a1, a2, a3, a4, a5);
        }
    }

    template<typename CallbackInstanceType, typename Func, typename Arg1, typename Arg2, typename Arg3, typename Arg4, typename Arg5, typename Arg6>
    static void execCallback(const char *const callbackName, SystemCounter& counter, const int maxDurationMs, Func f, Arg1 a1, Arg2 a2, Arg3 a3, Arg4 a4, Arg5 a5, Arg6 a6) {
        CallbackLogger logCall(callbackName, union_cast<void*>(f), a1, a2, a3, a4, a5, a6);
        if (f) {
            CallbackInstanceType callbackInstance(callbackName, counter, maxDurationMs);
            f(a1, a2, a3, a4, a5, a6);
        }
    }

    template<typename CallbackInstanceType, typename Func, typename Arg1, typename Arg2, typename Arg3, typename Arg4, typename Arg5, typename Arg6, typename Arg7>
    static void execCallback(const char *const callbackName, SystemCounter& counter, const int maxDurationMs, Func f, Arg1 a1, Arg2 a2, Arg3 a3, Arg4 a4, Arg5 a5, Arg6 a6, Arg7 a7) {
        CallbackLogger logCall(callbackName, union_cast<void*>(f), a1, a2, a3, a4, a5, a6, a7);
        if (f) {
            CallbackInstanceType callbackInstance(callbackName, counter, maxDurationMs);
            f(a1, a2, a3, a4, a5, a6, a7);
        }
    }

    template<typename CallbackInstanceType, typename Func, typename Arg1, typename Arg2, typename Arg3, typename Arg4, typename Arg5, typename Arg6, typename Arg7, typename Arg8>
    static void execCallback(const char *const callbackName, SystemCounter& counter, const int maxDurationMs, Func f, Arg1 a1, Arg2 a2, Arg3 a3, Arg4 a4, Arg5 a5, Arg6 a6, Arg7 a7, Arg8 a8) {
        CallbackLogger logCall(callbackName, union_cast<void*>(f), a1, a2, a3, a4, a5, a6, a7, a8);
        if (f) {
            CallbackInstanceType callbackInstance(callbackName, counter, maxDurationMs);
            f(a1, a2, a3, a4, a5, a6, a7, a8);
        }
    }

    template<typename CallbackInstanceType, typename Func, typename ReturnType>
    static ReturnType execNonVoidCallback(const char *const callbackName, SystemCounter& counter, const int maxDurationMs, Func f, ReturnType defaultReturnValue) {
        CallbackLogger logCall(callbackName, union_cast<void*>(f));
        ReturnType rv = defaultReturnValue;
        if (f) {
            CallbackInstanceType callbackInstance(callbackName, counter, maxDurationMs);
            rv = f();
        }
        return logCall.returnValue(rv);
    }

    template<typename CallbackInstanceType, typename Func, typename ReturnType, typename Arg1>
    static ReturnType execNonVoidCallback(const char *const callbackName, SystemCounter& counter, const int maxDurationMs, Func f, ReturnType defaultReturnValue, Arg1 a1) {
        CallbackLogger logCall(callbackName, union_cast<void*>(f), a1);
        ReturnType rv = defaultReturnValue;
        if (f) {
            CallbackInstanceType callbackInstance(callbackName, counter, maxDurationMs);
            rv = f(a1);
        }
        return logCall.returnValue(rv);
    }

    template<typename CallbackInstanceType, typename Func, typename ReturnType, typename Arg1, typename Arg2>
    static ReturnType execNonVoidCallback(const char *const callbackName, SystemCounter& counter, const int maxDurationMs, Func f, ReturnType defaultReturnValue, Arg1 a1, Arg2 a2) {
        CallbackLogger logCall(callbackName, union_cast<void*>(f), a1, a2);
        ReturnType rv = defaultReturnValue;
        if (f) {
            CallbackInstanceType callbackInstance(callbackName, counter, maxDurationMs);
            rv = f(a1, a2);
        }
        return logCall.returnValue(rv);
    }

    template<typename CallbackInstanceType, typename Func, typename ReturnType, typename Arg1, typename Arg2, typename Arg3>
    static ReturnType execNonVoidCallback(const char *const callbackName, SystemCounter& counter, const int maxDurationMs, Func f, ReturnType defaultReturnValue, Arg1 a1, Arg2 a2, Arg3 a3) {
        CallbackLogger logCall(callbackName, union_cast<void*>(f), a1, a2, a3);
        ReturnType rv = defaultReturnValue;
        if (f) {
            CallbackInstanceType callbackInstance(callbackName, counter, maxDurationMs);
            rv = f(a1, a2, a3);
        }
        return logCall.returnValue(rv);
    }

    template<typename CallbackInstanceType, typename Func, typename ReturnType, typename Arg1, typename Arg2, typename Arg3, typename Arg4>
    static ReturnType execNonVoidCallback(const char *const callbackName, SystemCounter& counter, const int maxDurationMs, Func f, ReturnType defaultReturnValue, Arg1 a1, Arg2 a2, Arg3 a3, Arg4 a4) {
        CallbackLogger logCall(callbackName, union_cast<void*>(f), a1, a2, a3, a4);
        ReturnType rv = defaultReturnValue;
        if (f) {
            CallbackInstanceType callbackInstance(callbackName, counter, maxDurationMs);
            rv = f(a1, a2, a3, a4);
        }
        return logCall.returnValue(rv);
    }

    template<typename CallbackInstanceType, typename Func, typename ReturnType, typename Arg1, typename Arg2, typename Arg3, typename Arg4, typename Arg5>
    static ReturnType execNonVoidCallback(const char *const callbackName, SystemCounter& counter, const int maxDurationMs, Func f, ReturnType defaultReturnValue, Arg1 a1, Arg2 a2, Arg3 a3, Arg4 a4, Arg5 a5) {
        CallbackLogger logCall(callbackName, union_cast<void*>(f), a1, a2, a3, a4, a5);
        ReturnType rv = defaultReturnValue;
        if (f) {
            CallbackInstanceType callbackInstance(callbackName, counter, maxDurationMs);
            rv = f(a1, a2, a3, a4, a5);
        }
        return logCall.returnValue(rv);
    }

    template<typename CallbackInstanceType, typename Func, typename ReturnType, typename Arg1, typename Arg2, typename Arg3, typename Arg4, typename Arg5, typename Arg6>
    static ReturnType execNonVoidCallback(const char *const callbackName, SystemCounter& counter, const int maxDurationMs, Func f, ReturnType defaultReturnValue, Arg1 a1, Arg2 a2, Arg3 a3, Arg4 a4, Arg5 a5, Arg6 a6) {
        CallbackLogger logCall(callbackName, union_cast<void*>(f), a1, a2, a3, a4, a5, a6);
        ReturnType rv = defaultReturnValue;
        if (f) {
            CallbackInstanceType callbackInstance(callbackName, counter, maxDurationMs);
            rv = f(a1, a2, a3, a4, a5, a6);
        }
        return logCall.returnValue(rv);
    }

    template<typename CallbackInstanceType, typename Func, typename ReturnType, typename Arg1, typename Arg2, typename Arg3, typename Arg4, typename Arg5, typename Arg6, typename Arg7>
    static ReturnType execNonVoidCallback(const char *const callbackName, SystemCounter& counter, const int maxDurationMs, Func f, ReturnType defaultReturnValue, Arg1 a1, Arg2 a2, Arg3 a3, Arg4 a4, Arg5 a5, Arg6 a6, Arg7 a7) {
        CallbackLogger logCall(callbackName, union_cast<void*>(f), a1, a2, a3, a4, a5, a6, a7);
        ReturnType rv = defaultReturnValue;
        if (f) {
            CallbackInstanceType callbackInstance(callbackName, counter, maxDurationMs);
            rv = f(a1, a2, a3, a4, a5, a6, a7);
        }
        return logCall.returnValue(rv);
    }

    template<typename CallbackInstanceType, typename Func, typename ReturnType, typename Arg1, typename Arg2, typename Arg3, typename Arg4, typename Arg5, typename Arg6, typename Arg7, typename Arg8>
    static ReturnType execNonVoidCallback(const char *const callbackName, SystemCounter& counter, const int maxDurationMs, Func f, ReturnType defaultReturnValue, Arg1 a1, Arg2 a2, Arg3 a3, Arg4 a4, Arg5 a5, Arg6 a6, Arg7 a7, Arg8 a8) {
        CallbackLogger logCall(callbackName, union_cast<void*>(f), a1, a2, a3, a4, a5, a6, a7, a8);
        ReturnType rv = defaultReturnValue;
        if (f) {
            CallbackInstanceType callbackInstance(callbackName, counter, maxDurationMs);
            rv = f(a1, a2, a3, a4, a5, a6, a7, a8);
        }
        return logCall.returnValue(rv);
    }

} // namespace abr

#endif // EXECCALLBACK_H
