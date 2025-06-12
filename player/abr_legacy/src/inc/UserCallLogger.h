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
#ifndef USERCALLLOGGER_H
#define USERCALLLOGGER_H

#include "AbrCommon.h"

#include <cstdio>

#include <string.h> // For memset

#include "IsPointer.h"

#ifdef ABR_ENABLE_LOGGING

/**
 * Lets be honest, the better logs are the better the finger pointing will be.
 * There is nothing worse that spinning the wheel of blame, only to find that
 * you have made a very big boo boo and, with much glee and gloating, it is
 * spun right back your way.
 *
 * That's why logging is important.  It's not for finding problems, but instead
 * for correct allocation of blame.  The more detailed the logs the more
 * certain we can be when we point the finger as the accuser.  Obviously some
 * kind of sequence diagram would be better, but given no such technology
 * exists, we should log not only the received calls and callbacks, but also
 * their associated parameters.
 *
 * Herein lies a load of junk solely for the purpose of logging.
 */
/* Some gcc compilers (seen on GCC 4.7.3) are expecting forward declarations of
	 * lots of stuff.
	 */
template<typename T>
legacy_abr::porting::string paramToStr(T v);
template<typename T>
legacy_abr::porting::string ParamToStrDereference(T v);

/**
 * What the hell is this!?  Well, if it were at the bottom it would be easier
 * to explain, but since we need it shortly, and I don't want to forward and
 * declare in the same file, I'm putting it here.
 *
 * In short we need a way to log parameters that are intended as out
 * parameters.  I.e. Those passed by reference, which are potentially provided
 * as input and output to a function.  But we also need to be able to treat
 * them generically, and have some way of stringifying them without STL
 * streaming operators.  So this is a base class for just that.  Unlike its
 * only child class it is not templatised, so we can store them in a list as a
 * single type.
 */
struct OutParamStorageBase : public legacy_abr::Allocatable {
    /**
     * Virtual destructor for virtual base class.
     */
    virtual ~OutParamStorageBase() {}
    /**
     * Return this storage instance as a string, please.
     * @return A string representation of the stored value.
     */
    virtual legacy_abr::porting::string str() const = 0;
};

/**
 * Templatised child class of OutParamStorageBase that provides storage by
 * reference of a value, along with its associated parameter name.
 */
template<typename T>
struct OutParamStorage : OutParamStorageBase {
    /**
     * Create storage containing a name/value pair of a parameter.
     * @param paramName The name of the parameter being stored.
     * @param v A reference to the value being stored.
     */
    OutParamStorage(const legacy_abr::porting::string &paramName, const T &v) : m_name(paramName), m_value(v) {
    }

    /**
     * Return a string representation of this storage in the format of
     * name=value.
     * @return String representation of the stored parameter.
     */
    virtual legacy_abr::porting::string str() const {
        return m_name + "=" + paramToStr(m_value);
    }
private:
    /// The name of this parameter.
    const legacy_abr::porting::string m_name;
    /// A reference to the value of this parameter.
    const T &m_value;
};

/**
 * Store a reference parameter for later logging.
 * It's stored as an instance of OutParamStorage.  We can pass it around by
 * copy, but still reference a single storage.  Neato!
 */
struct OutParam : public legacy_abr::Allocatable {
public:
    /**
     * Templatised constructor which stores the parameter pair in an
     * appropriate type.
     * @param paramName The name of the parameter.
     * @param v A reference to the parameter value.
     */
    template<typename T>
    OutParam(const legacy_abr::porting::string paramName, const T &v) : m_storage(new OutParamStorage<T>(paramName, v)) {
    }

    /**
     * Assignment operator which allows other to be const.
     * @param other The value to assign.
     * @return Reference to *this.
     */
    OutParam &operator=(const OutParam &other) {
        m_storage = other.m_storage;
        return *this;
    }


    /**
     * Return the parameter name/value as a string representation.
     * Delegated to storage.
     * @return String represetnation of parameter name/value pair.
     */
    legacy_abr::porting::string str() const {
        return m_storage->str();
    }
private:
    /** Storage for the, errr, storage. */
    mutable legacy_abr::porting::shared_ptr<OutParamStorageBase> m_storage;
};

namespace detail {
    
    legacy_abr::porting::string printAsHex(const legacy_abr::porting::uint64_t& v);

    /// template helper to get a const reference to the given type
    template<typename T>
    struct R {
        typedef T& Ref;
        typedef T const& ConstRef;
    };
    // specialisation for reference types to get a const reference type
    template<typename T>
    struct R<T&> {
        typedef T& Ref;
        typedef T const& ConstRef;
    };
    
    /**
     * Main Helper struct that we can specialise based on the type being a pointer
     * Default operation for non-pointers is to call lexical_cast
     * if boost is unavailable this must be an integer type
     */
    template<typename T, bool is_pointer>
    struct paramToStrHelper {
        static legacy_abr::porting::string toString(typename R<T>::ConstRef v);
    };

    template<typename T>
    struct paramToStrHelper<T, false> {
        static legacy_abr::porting::string toString(typename R<T>::ConstRef v) {
            return legacy_abr::porting::lexical_cast<legacy_abr::porting::string>(v);
        }
    };
    
    /**
     * Convert void pointer to a string.
     * @param v The value to convert to a string.
     * @return String representation of v.
     */
    template<>
    struct paramToStrHelper<const void*, true> {
        static legacy_abr::porting::string toString(const void* v) {
            return legacy_abr::porting::lexical_cast<legacy_abr::porting::string>(v);
        }
    };

    template<typename T, typename U>
    struct IsSameType { static const bool VALUE = false; };
    template<typename T> struct IsSameType<T, T> { static const bool VALUE = true; };
    
    // Pointers to generic types are printed as void*.
    template<typename T> struct ShouldDereference { static const bool VALUE = false; };
    // Unlike generic types, numerical types are safe to dereference and print.
    template<> struct ShouldDereference<legacy_abr::porting::uint64_t*> { static const bool VALUE = true; };
    template<> struct ShouldDereference<legacy_abr::porting::int64_t*> { static const bool VALUE = true; };
    // Want to support long, long long and legacy_abr::porting::int64_t but legacy_abr::porting::int64_t is probably a typedef for one of the others
    // Needs smarter checks, currently assume Microsoft compiler -> long != int64_t, GCC use __LP64__ to detect if long is 64-bits
#if defined(_MSC_VER) || !defined(__LP64__)
    template<> struct ShouldDereference<unsigned long*> { static const bool VALUE = true; };
    template<> struct ShouldDereference<long*> { static const bool VALUE = true; };
#else
    template<> struct ShouldDereference<unsigned long long*> { static const bool VALUE = true; };
    template<> struct ShouldDereference<long long*> { static const bool VALUE = true; };
#endif
    template<> struct ShouldDereference<unsigned int*> { static const bool VALUE = true; };
    template<> struct ShouldDereference<int*> { static const bool VALUE = true; };
    template<> struct ShouldDereference<unsigned short*> { static const bool VALUE = true; };
    template<> struct ShouldDereference<short*> { static const bool VALUE = true; };
    
    // Pointers to generic types are printed as void*.
    template<typename T, bool>
    struct pointerToStrHelper {
        static legacy_abr::porting::string toString(const T v) {
            return paramToStrHelper<const void*, true>::toString(v);
        }
    };
    // Unlike generic types, numerical types are safe to dereference and print.
    template<typename T>
    struct pointerToStrHelper<T, true> {
        static legacy_abr::porting::string toString(const T v) {
            return ParamToStrDereference(v);
        }
    };

    /**
     * Partially specialised template for pointer types
     * Most pointers just have their addresses printed, pointers to integer types
     * are dereferenced and the integer value is also printed
     */
    template<typename T>
    struct paramToStrHelper<T, true> {
        static legacy_abr::porting::string toString(const T v) {
            return pointerToStrHelper<T, ShouldDereference<T>::VALUE>::toString(v);
        }
    };
    
    /**
     * Convert pointer to pointer to type to a string.
     * Unlike generic types, T** can be dereferenced to print value of T*.
     * @param v The value to convert to a string.
     * @return String representation of v.
     */
    template<typename T>
    struct paramToStrHelper<T**, true> {
        static legacy_abr::porting::string toString(T** v) {
            return ParamToStrDereference(v);
        }
    };
        
    /**
     * Convert char to a string.
     * Unlike default string processing, converts to integer representation, not ASCII representation.
     * @param v The value to convert to a string.
     * @return String representation of v.
     */
    template<>
    struct paramToStrHelper<char, false> {
        static legacy_abr::porting::string toString(const char v) {
            return paramToStrHelper<int, false>::toString(v);
        }
    };
    /**
     * Convert unsigned char to a string.
     * Unlike default string processing, converts to integer representation, not ASCII representation.
     * @param v The value to convert to a string.
     * @return String representation of v.
     */
    template<>
    struct paramToStrHelper<unsigned char, false> {
        static legacy_abr::porting::string toString(const unsigned char v) {
            return paramToStrHelper<int, false>::toString(v);
        }
    };
    /**
     * Convert signed char to a string.
     * Unlike default string processing, converts to integer representation, not ASCII representation.
     * @param v The value to convert to a string.
     * @return String representation of v.
     */
    template<>
    struct paramToStrHelper<signed char, false> {
        static legacy_abr::porting::string toString(const signed char v) {
            return paramToStrHelper<int, false>::toString(v);
        }
    };

    /**
     * Convert uint64_t to a string. (As a hex string)
     * @param v The value to convert to a string.
     * @return String representation of v.
     */
    template<>
    struct paramToStrHelper<legacy_abr::porting::uint64_t, false> {
        static legacy_abr::porting::string toString(const legacy_abr::porting::uint64_t& v) {
            return printAsHex(v);
        }
    };
   
    /**
     * Convert reference parameter type to a string.
     * @param v The value to convert to a string.
     * @return String representation of v.
     */
    template<>
    struct paramToStrHelper<OutParam, false> {
        static legacy_abr::porting::string toString(const OutParam& v) {
            return v.str();
        }
    };
    /**
     * Represent a string as a string.
     * Puts quotes around the string for nicer printing.
     * @param v The string to represent as a string.
     * @return The string v represented as a string.
     */
    template<>
    struct paramToStrHelper<legacy_abr::porting::string, false> {
        static const legacy_abr::porting::string quote;

        static legacy_abr::porting::string toString(const legacy_abr::porting::string& v) {
            return quote + v + quote;
        }
    };
}

/**
 * Convert some typed value to a string.
 * There are lots of types we need to print and many more we could print.
 * But of all the types we print, the most common are an integer or a pointer,
 * so we will select between the two possiblities and treat pointers as a 
 * pointer to void and everything else as an integer and override the other types
 * we want to make more sense of.  The implementation of lexical_cast assumes 
 * integer type or a type which is convertable to an integer.
 * @param v The value to return as a string, assuming it's an integer type of
 *          some kind.
 * @return A string representation of v.
 */
template<typename T>
legacy_abr::porting::string paramToStr(T v) {
    return detail::paramToStrHelper<T, IsPointer<T>::VALUE >::toString(v);
}

/**
 * Represent a void* convertable type as a string.
 * If the void* type is not null, then display the pointer value, but also
 * dereference it and display the underlying value.
 * @param v The pointer value to display as a string.
 * @return String representation of v.
 */
template<typename T>
legacy_abr::porting::string ParamToStrDereference(T v) {
    legacy_abr::porting::string s;
    s = paramToStr(static_cast<const void *>(v));
    if (v) {
        s += legacy_abr::porting::string(" (*") + s + "=" + paramToStr(*v) + ")";
    }
    return s;
}

/**
 * We need to store some values but not others.  Actually, we only need to
 * store types derived from OutParam, but we need to be able to store any
 * type from a template function, without inspecting its actual type.
 * So we have two options:
 *  - Either we specialise every possible combination of OutParam and
 *    non-OutParam constructor argument, or
 *  - We use a template function with a specialisation.
 *
 * I went with the second one, mostly because I'm pretty lazy and it would have
 * eaten into my holiday time in India, but also because not being able to
 * partially specialise templatised member functions makes the first option
 * a little impractical, if only when you try to get two different compilers to
 * understand it.
 *
 * Ideally this should be a member function specialisation but gcc made a
 * mess of trying to understand it, so a storage helper struct is a good
 * alternative.
 */
template<typename T>
struct StoreHelper : public legacy_abr::Allocatable {
    /**
     * Store t in vector l (except don't).
     * @param l The storage vector.
     * @param t The value to store, or not to store in this case.
     */
    void operator()(legacy_abr::porting::vector<OutParam> &l, T t) const {}
};

/**
 * A specialisation of StoreHelper for OutParam that actual stored the value.
 */
template<>
struct StoreHelper<OutParam> {
    /**
     * Store t in l, and this time actual do store it.
     * @param l The list to store in.
     * @param t The parameter to store.
     */
    void operator()(legacy_abr::porting::vector<OutParam> &l, OutParam t) const {
        l.push_back(t);
    }
};

/**
 * A call logger class which logs calls and their parameters.
 * This could be compiled out simply by replacing with a stub implementation
 * and inlining all member functions.
 * On construction we log the call name and parameters.
 * On destruction we log the call name, return value and reference parameters.
 */
template<typename CallType>
struct CallLogger : private CallType {
public:
    /**
     * Log a call with no parameters.
     * @param callName The name of the call.
     */
    CallLogger(const char *const callName) : m_callName(callName) {
        logCall("");
    }

    /**
     * Log a call with one parameter.
     * @param callName The name of the call.
     * @param p1 The first parameter.
     */
    template<typename T1>
    CallLogger(const char *const callName, T1 p1) : m_callName(callName) {
        (*this)(p1);
        logCall(paramToStr(p1));
    }

    /**
     * Log a call with two parameters.
     * @param callName The name of the call.
     * @param p1 The first parameter.
     * @param p2 The second parameter.
     */
    template<typename T1, typename T2>
    CallLogger(const char *const callName, T1 p1, T2 p2) : m_callName(callName) {
        (*this)(p1)(p2);
        logCall(paramToStr(p1) + ", " + paramToStr(p2));
    }

    /**
     * Log a call with three parameters.
     * @param callName The name of the call.
     * @param p1 The first parameter.
     * @param p2 The second parameter.
     * @param p3 The third parameter.
     */
    template<typename T1, typename T2, typename T3>
    CallLogger(const char *const callName, T1 p1, T2 p2, T3 p3) : m_callName(callName) {
        (*this)(p1)(p2)(p3);
        logCall(paramToStr(p1) + ", " + paramToStr(p2) + ", " + paramToStr(p3));
    }

    /**
     * Log a call with four parameters.
     * @param callName The name of the call.
     * @param p1 The first parameter.
     * @param p2 The second parameter.
     * @param p3 The third parameter.
     * @param p4 The fourth parameter.
     */
    template<typename T1, typename T2, typename T3, typename T4>
    CallLogger(const char *const callName, T1 p1, T2 p2, T3 p3, T4 p4) : m_callName(callName) {
        (*this)(p1)(p2)(p3)(p4);
        logCall(paramToStr(p1) + ", " + paramToStr(p2) + ", " + paramToStr(p3) + ", " + paramToStr(p4));
    }

    /**
     * Log a call with five parameters.
     * @param callName The name of the call.
     * @param p1 The first parameter.
     * @param p2 The second parameter.
     * @param p3 The third parameter.
     * @param p4 The fourth parameter.
     * @param p5 The fifth parameter.
     */
    template<typename T1, typename T2, typename T3, typename T4, typename T5>
    CallLogger(const char *const callName, T1 p1, T2 p2, T3 p3, T4 p4, T5 p5) : m_callName(callName) {
        (*this)(p1)(p2)(p3)(p4)(p5);
        logCall(paramToStr(p1) + ", " + paramToStr(p2) + ", " + paramToStr(p3) + ", " + paramToStr(p4) + ", " + paramToStr(p5));
    }

    /**
     * Log a call with six parameters.
     * @param callName The name of the call.
     * @param p1 The first parameter.
     * @param p2 The second parameter.
     * @param p3 The third parameter.
     * @param p4 The fourth parameter.
     * @param p5 The fifth parameter.
     * @param p6 You get the idea.
     */
    template<typename T1, typename T2, typename T3, typename T4, typename T5, typename T6>
    CallLogger(const char *const callName, T1 p1, T2 p2, T3 p3, T4 p4, T5 p5, T6 p6) : m_callName(callName) {
        (*this)(p1)(p2)(p3)(p4)(p5)(p6);
        logCall(paramToStr(p1) + ", " + paramToStr(p2) + ", " + paramToStr(p3) + ", " + paramToStr(p4) + ", " + paramToStr(p5) + ", " + paramToStr(p6));
    }

    /**
     * Log a call with seven parameters.
     * @param callName The name of the call.
     * @param p1 The first parameter.
     * @param p2 The second parameter.
     * @param p3 The third parameter.
     * @param p4 The fourth parameter.
     * @param p5 The fifth parameter.
     * @param p6 You get the idea.
     * @param p7 You get the idea.
     */
    template<typename T1, typename T2, typename T3, typename T4, typename T5, typename T6, typename T7>
    CallLogger(const char *const callName, T1 p1, T2 p2, T3 p3, T4 p4, T5 p5, T6 p6, T7 p7) : m_callName(callName) {
        (*this)(p1)(p2)(p3)(p4)(p5)(p6)(p7);
        logCall(paramToStr(p1) + ", " + paramToStr(p2) + ", " + paramToStr(p3) + ", " + paramToStr(p4) + ", " + paramToStr(p5) + ", " + paramToStr(p6) + ", " + paramToStr(p7));
    }

    /**
     * Log a call with eight parameters.
     * @param callName The name of the call.
     * @param p1 The first parameter.
     * @param p2 The second parameter.
     * @param p3 The third parameter.
     * @param p4 The fourth parameter.
     * @param p5 The fifth parameter.
     * @param p6 You get the idea.
     * @param p7 You get the idea.
     * @param p8 You get the idea.
     */
    template<typename T1, typename T2, typename T3, typename T4, typename T5, typename T6, typename T7, typename T8>
    CallLogger(const char *const callName, T1 p1, T2 p2, T3 p3, T4 p4, T5 p5, T6 p6, T7 p7, T8 p8) : m_callName(callName) {
        (*this)(p1)(p2)(p3)(p4)(p5)(p6)(p7)(p8);
        logCall(paramToStr(p1) + ", " + paramToStr(p2) + ", " + paramToStr(p3) + ", " + paramToStr(p4) + ", " + paramToStr(p5) + ", " + paramToStr(p6) + ", " + paramToStr(p7) + ", " + paramToStr(p8));
    }

    /**
     * Log the call return, its return value and and reference parameters.
     */
    ~CallLogger() {

        legacy_abr::porting::string outValStr;

        if (!m_returnValue.empty()) {
            outValStr += legacy_abr::porting::string("return=") + m_returnValue;
        }

        for (legacy_abr::porting::vector<OutParam>::const_iterator i = m_outParams.begin(); i != m_outParams.end(); ++i) {
            if (!outValStr.empty()) {
                outValStr += ", ";
            }
            outValStr += i->str();
        }

        if (!outValStr.empty()) {
            outValStr = legacy_abr::porting::string(" (") + outValStr + ")";
        }

        CallType::doLog(legacy_abr::porting::string("Call ") + m_callName + " completed" + outValStr);
    }

    /**
     * Store the return value for later logging.
     * @param t The return value.
     */
    template<typename T>
    T returnValue(T t) {
        m_returnValue = paramToStr(t);
        return t;
    }

private:
    /**
     * A template function to store a parameter with a storage helper.
     * We could use the storage helper directly, but this tidies up the
     * repetitive constructor code.
     */
    template<typename T>
    CallLogger<CallType> &operator()(T t) {
        StoreHelper<T>()(m_outParams, t);
        return *this;
    }

    /**
     * More helpers which logs a call with a given prefix and parameter set.
     * @param params The string representation of the parameters to log.
     */
    void logCall(const legacy_abr::porting::string params) const {
        CallType::doLog(legacy_abr::porting::string(CallType::m_logPrefix) + " " + m_callName + "(" + params + ")");
    }

    /// The name of the call being logged.
    legacy_abr::porting::string m_callName;
    /// Storage for the call return value between the return and stack unwinding.
    legacy_abr::porting::string m_returnValue;
    /// Storage for parameters passed to the constructor by reference.
    legacy_abr::porting::vector<OutParam> m_outParams;
};

/**
 * There's a lot in common between calls we receive from the application and
 * callbacks we make to the application.  However, how we log them is not one
 * of them.  For them to make sense, the log message should be worded
 * differently and logged at the appropriate level.
 *
 * Calls from the application are infrequent and logged at a higher log level.
 * This is a policy class for implementing these differences for user calls.
 */
struct UserCall {
    /// Static string for user call log prefixes.
    static const char *const m_logPrefix;

    /**
     * Log a message at user call log level.
     * @param logMessage The log message to log.
     */
    void doLog(legacy_abr::porting::string logMessage) const;
};

/**
 * Callbacks tothe application are very frequent and logged at a lower level.
 * This is a policy class for implementing these differences for user callbacks.
 */
struct Callback {
    /// Static string for callback log prefixes.
    static const char *const m_logPrefix;

    /**
     * Log a message at callback log level.
     * @param logMessage The log message to log.
     */
    void doLog(legacy_abr::porting::string logMessage) const;
};

/// A typedef for logging user calls.
typedef CallLogger<UserCall> UserCallLogger;
/// A typedef for callbacks.
typedef CallLogger<Callback> CallbackLogger;

#else

/**
 * A stub implementation of the call logger interface that can be easily 
 * optimized out by the compiler.
 */
struct NullCallLogger : public legacy_abr::Allocatable {
    /**
     * Do nothing.
     * @param callName Not used.
     */
    NullCallLogger(const char *const callName) {
    }

    /**
     * Do nothing.
     * @param callName The name of the call.
     * @param p1 The first parameter.
     */
    template<typename T1>
    NullCallLogger(const char *const callName, T1 p1) {
    }

    /**
     * Do nothing.
     * @param callName The name of the call.
     * @param p1 The first parameter.
     * @param p2 The second parameter.
     */
    template<typename T1, typename T2>
    NullCallLogger(const char *const callName, T1 p1, T2 p2) {
    }

    /**
     * Do nothing.
     * @param callName The name of the call.
     * @param p1 The first parameter.
     * @param p2 The second parameter.
     * @param p3 The third parameter.
     */
    template<typename T1, typename T2, typename T3>
    NullCallLogger(const char *const callName, T1 p1, T2 p2, T3 p3) {
    }

    /**
     * Do nothing.
     * @param callName The name of the call.
     * @param p1 The first parameter.
     * @param p2 The second parameter.
     * @param p3 The third parameter.
     * @param p4 The fourth parameter.
     */
    template<typename T1, typename T2, typename T3, typename T4>
    NullCallLogger(const char *const callName, T1 p1, T2 p2, T3 p3, T4 p4) {
    }

    /**
     * Do nothing.
     * @param callName The name of the call.
     * @param p1 The first parameter.
     * @param p2 The second parameter.
     * @param p3 The third parameter.
     * @param p4 The fourth parameter.
     * @param p5 The fifth parameter.
     */
    template<typename T1, typename T2, typename T3, typename T4, typename T5>
    NullCallLogger(const char *const callName, T1 p1, T2 p2, T3 p3, T4 p4, T5 p5) {
    }

    /**
     * Do nothing.
     * @param callName The name of the call.
     * @param p1 The first parameter.
     * @param p2 The second parameter.
     * @param p3 The third parameter.
     * @param p4 The fourth parameter.
     * @param p5 The fifth parameter.
     * @param p6 You get the idea.
     */
    template<typename T1, typename T2, typename T3, typename T4, typename T5, typename T6>
    NullCallLogger(const char *const callName, T1 p1, T2 p2, T3 p3, T4 p4, T5 p5, T6 p6) {
    }

    /**
     * Do nothing.
     * @param callName The name of the call.
     * @param p1 The first parameter.
     * @param p2 The second parameter.
     * @param p3 The third parameter.
     * @param p4 The fourth parameter.
     * @param p5 The fifth parameter.
     * @param p6 You get the idea.
     * @param p7 You get the idea.
     */
    template<typename T1, typename T2, typename T3, typename T4, typename T5, typename T6, typename T7>
    NullCallLogger(const char *const callName, T1 p1, T2 p2, T3 p3, T4 p4, T5 p5, T6 p6, T7 p7) {
    }

    /**
     * Do nothing.
     * @param callName The name of the call.
     * @param p1 The first parameter.
     * @param p2 The second parameter.
     * @param p3 The third parameter.
     * @param p4 The fourth parameter.
     * @param p5 The fifth parameter.
     * @param p6 You get the idea.
     * @param p7 You get the idea.
     * @param p8 You get the idea.
     */
    template<typename T1, typename T2, typename T3, typename T4, typename T5, typename T6, typename T7, typename T8>
    NullCallLogger(const char *const callName, T1 p1, T2 p2, T3 p3, T4 p4, T5 p5, T6 p6, T7 p7, T8 p8) {
    }

    /**
     * Do nothing.
     */
    ~NullCallLogger() {
    }

    /**
     * Return the return value.
     * @param t The return value.
     */
    template<typename T>
    T returnValue(T t) {
        return t;
    }


};

/// Don't log user calls.
typedef NullCallLogger UserCallLogger;
/// Don't lock callbacks.
typedef NullCallLogger CallbackLogger;

/**
 * A stub implementation of OutParam.
 * Since a null logger provides no output, this is just the call stubs that 
 * need to be present to be compatible with the full implementation.
 */
struct OutParam : public legacy_abr::Allocatable {
public:
    /**
     * Do nothing.
     * @param paramName The name of the parameter.
     * @param v A reference to the parameter value.
     */
    template<typename T>
    OutParam(const legacy_abr::porting::string paramName, const T &v) {
    }

    /**
     * Do nothing.
     * @param other The value to assign.
     * @return Reference to *this.
     */
    OutParam &operator=(const OutParam &other) {
        return *this;
    }


    /**
     * Do nothing.
     * @return String represetnation of parameter name/value pair.
     */
    legacy_abr::porting::string str() const {
        return "";
    }
};


#endif // ifdef ABR_ENABLE_LOGGING

#endif // ifdef USERCALLLOGGER_H
