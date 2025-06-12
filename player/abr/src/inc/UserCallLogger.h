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

/**
 * Represent a char* as a string.
 * Since we can't tell from the type 'char*' if the value is null-terminated
 * we need a hint from the type-system to select the right paramToStr() implementation
 * Normal 'char*' values just print the pointer value
 * LogCharPtrAsString values print the string representation too.
 */
struct LogCharPtrAsString
{
    explicit LogCharPtrAsString(const char* const ptr) : m_ptr(ptr) {}
    // allow access to wrapped string
    operator const char* const() const { return m_ptr; }
private:
    const char* const m_ptr;
};

#ifdef ABR_ENABLE_LOGGING

/**
 * Lets be honest, the better logs are the better the finger pointing will be.
 * There is nothing worse than spinning the wheel of blame, only to find that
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
abr::porting::string paramToStr(T v);
template<typename T, typename U>
abr::porting::string paramToStrArray(T n, U v);
template<typename T>
abr::porting::string ParamToStrDereference(T v);

/** Forward declarations for specialisations */
template <> abr::porting::string paramToStr<ABR_CALLBACKS>(ABR_CALLBACKS v);
template <> abr::porting::string paramToStr<ABR_SESSION_CONFIG>(ABR_SESSION_CONFIG v);
template <> abr::porting::string paramToStr<ABR_CONFIG_QUIRKS>(ABR_CONFIG_QUIRKS v);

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
struct OutParamStorageBase : public abr::Allocatable {
    /**
     * Virtual destructor for virtual base class.
     */
    virtual ~OutParamStorageBase() {}
    /**
     * Return this storage instance as a string, please.
     * @return A string representation of the stored value.
     */
    virtual abr::porting::string str() const = 0;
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
    OutParamStorage(const abr::porting::string &paramName, const T &v) : m_name(paramName), m_value(v) {
    }

    /**
     * Return a string representation of this storage in the format of
     * name=value.
     * @return String representation of the stored parameter.
     */
    virtual abr::porting::string str() const {
        return m_name + "=" + paramToStr(m_value);
    }
private:
    /// The name of this parameter.
    const abr::porting::string m_name;
    /// A reference to the value of this parameter.
    const T &m_value;
};

/**
 * Templatised child class of OutParamStorageBase that provides storage by
 * pointer to a pointer, along with its associated parameter name.
 */
template<typename T>
struct OutParamPointerStorage : OutParamStorageBase {
    /**
     * Create storage containing a name/value pair of a parameter.
     * @param paramName The name of the parameter being stored.
     * @param v A pointer to the pointer that will be updated.
     * @param logPointerAsString Set to true if *v should be logged as a null-terminated string, eg for T=char.
     */
    OutParamPointerStorage(const abr::porting::string &paramName, const T** v, bool logPointerAsString) : m_name(paramName), m_value(v), m_logPointerAsString(logPointerAsString) {
    }

    /**
     * Return a string representation of this storage in the format of
     * name=value.
     * @return String representation of the stored parameter.
     */
    virtual abr::porting::string str() const {
        return m_name + "=" + ParamToStrDereference(m_value);
    }
private:
    /// The name of this parameter.
    const abr::porting::string m_name;
    /// A reference to the value of this parameter.
    const T** m_value;
    /// Sometimes a char* can be treated as a string, and the value logged
    const bool m_logPointerAsString;
};

/**
 * Template specialization to treat char* as null-terminated strings if m_logPointerAsString is true
 */
template<>
inline abr::porting::string OutParamPointerStorage<char>::str() const {
    abr::porting::string s;
    s = paramToStr(static_cast<const void *>(m_value));
    if(m_value) {
        s += abr::porting::string(" (*") + s + "=" + 
            (m_logPointerAsString ? paramToStr(LogCharPtrAsString(*m_value)) : paramToStr(*m_value))
            + ")";
    }
    return m_name + "=" + s;
}

/**
 * Store a reference parameter for later logging.
 * It's stored as an instance of OutParamStorage.  We can pass it around by
 * copy, but still reference a single storage.  Neato!
 */
struct OutParam : public abr::Allocatable {
public:
    /**
     * Templatised constructor which stores the parameter pair in an
     * appropriate type.
     * @param paramName The name of the parameter.
     * @param v A reference to the parameter value.
     */
    template<typename T>
    OutParam(const abr::porting::string& paramName, const T &v) : m_storage(new OutParamStorage<T>(paramName, v)) {
    }
    /**
     * Templatised constructor which stores the parameter pair in an
     * appropriate type.
     * @param paramName The name of the parameter.
     * @param v A pointer to a pointer to the parameter value.
     * @param derefStr Set to true if *v should be logged as a null-terminated string, eg for T=char.
     */
    template<typename T>
    OutParam(const abr::porting::string& paramName, const T** v, bool derefStr) : m_storage(new OutParamPointerStorage<T>(paramName, v, derefStr)) {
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
    abr::porting::string str() const {
        return m_storage->str();
    }
private:
    /** Storage for the, errr, storage. */
    mutable abr::porting::shared_ptr<OutParamStorageBase> m_storage;
};

/**
 * Helper for using OutParam with CallbackLogger
 * Allows original value to be passed to callback function while logging output
 */
template<typename T, bool logPointerAsString>
struct OutParamWrapper
{
    OutParamWrapper(const abr::porting::string& paramName, const T** const v)
        : value(v)
        , outParam(paramName, v, logPointerAsString)
    {}
    
    operator const OutParam&() const { return outParam; }
    operator const T**() const { return value; }
private:
    const T** const value;
    OutParam outParam;
};

/**
 * Defines an OutParam that can be used in callback functions and should be logged as a string value
 */
typedef OutParamWrapper<char, true> OutParamStr;
 
namespace detail {
    /// Quote marks are added around str
    abr::porting::string quoteString(const abr::porting::string& str);
    abr::porting::string quoteString(const char* str);

    abr::porting::string printAsHex(const abr::porting::uint64_t& v);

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
        static abr::porting::string toString(typename R<T>::ConstRef v);
    };

    template<typename T>
    struct paramToStrHelper<T, false> {
        static abr::porting::string toString(typename R<T>::ConstRef v) {
            return abr::porting::lexical_cast<abr::porting::string>(v);
        }
    };
    
    /**
     * Convert void pointer to a string.
     * @param v The value to convert to a string.
     * @return String representation of v.
     */
    template<>
    struct paramToStrHelper<const void*, true> {
        static abr::porting::string toString(const void* v) {
            return abr::porting::lexical_cast<abr::porting::string>(v);
        }
    };

    template<typename T, typename U>
    struct IsSameType { static const bool VALUE = false; };
    template<typename T> struct IsSameType<T, T> { static const bool VALUE = true; };
    
    // Pointers to generic types are printed as void*.
    template<typename T, bool Duplicate = false> struct ShouldDereference { static const bool VALUE = false; };
    // Unlike generic types, numerical types are safe to dereference and print.
    template<> struct ShouldDereference<abr::porting::uint64_t*> { static const bool VALUE = true; };
    template<> struct ShouldDereference<abr::porting::int64_t*> { static const bool VALUE = true; };
    template<> struct ShouldDereference<const abr::porting::uint64_t*> { static const bool VALUE = true; };
    template<> struct ShouldDereference<const abr::porting::int64_t*> { static const bool VALUE = true; };
    // Want to support long, long long and abr::porting::int64_t but abr::porting::int64_t is probably a typedef for one of the others
    // Can't just have all three types in ShouldDereference as one will be seen as a duplicate declaration, typedef types are aliases, not new types
    // Whenever we have a duplicate type, IsSameType will set Duplicate to true instead of false and that specialization will be ignored
    template<> struct ShouldDereference<unsigned long*, IsSameType<abr::porting::uint64_t*, unsigned long*>::VALUE > { static const bool VALUE = true; };
    template<> struct ShouldDereference<unsigned long long*, IsSameType<abr::porting::uint64_t*, unsigned long long*>::VALUE > { static const bool VALUE = true; };
    template<> struct ShouldDereference<long*, IsSameType<abr::porting::int64_t*, long*>::VALUE > { static const bool VALUE = true; };
    template<> struct ShouldDereference<long long*, IsSameType<abr::porting::int64_t*, long long*>::VALUE > { static const bool VALUE = true; };
    template<> struct ShouldDereference<const unsigned long*, IsSameType<abr::porting::uint64_t*, unsigned long*>::VALUE > { static const bool VALUE = true; };
    template<> struct ShouldDereference<const unsigned long long*, IsSameType<abr::porting::uint64_t*, unsigned long long*>::VALUE > { static const bool VALUE = true; };
    template<> struct ShouldDereference<const long*, IsSameType<abr::porting::int64_t*, long*>::VALUE > { static const bool VALUE = true; };
    template<> struct ShouldDereference<const long long*, IsSameType<abr::porting::int64_t*, long long*>::VALUE > { static const bool VALUE = true; };

    template<> struct ShouldDereference<unsigned int*> { static const bool VALUE = true; };
    template<> struct ShouldDereference<int*> { static const bool VALUE = true; };
    template<> struct ShouldDereference<unsigned short*> { static const bool VALUE = true; };
    template<> struct ShouldDereference<short*> { static const bool VALUE = true; };
    template<> struct ShouldDereference<const unsigned int*> { static const bool VALUE = true; };
    template<> struct ShouldDereference<const int*> { static const bool VALUE = true; };
    template<> struct ShouldDereference<const unsigned short*> { static const bool VALUE = true; };
    template<> struct ShouldDereference<const short*> { static const bool VALUE = true; };
    
    // Pointers to generic types are printed as void*.
    template<typename T, bool>
    struct pointerToStrHelper {
        static abr::porting::string toString(const T v) {
            return paramToStrHelper<const void*, true>::toString(v);
        }
    };
    // Unlike generic types, numerical types are safe to dereference and print.
    template<typename T>
    struct pointerToStrHelper<T, true> {
        static abr::porting::string toString(const T v) {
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
        static abr::porting::string toString(const T v) {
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
        static abr::porting::string toString(T** v) {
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
        static abr::porting::string toString(const char v) {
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
        static abr::porting::string toString(const unsigned char v) {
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
        static abr::porting::string toString(const signed char v) {
            return paramToStrHelper<int, false>::toString(v);
        }
    };

    /**
     * Convert uint64_t to a string. (As a hex string)
     * @param v The value to convert to a string.
     * @return String representation of v.
     */
    template<>
    struct paramToStrHelper<abr::porting::uint64_t, false> {
        static abr::porting::string toString(const abr::porting::uint64_t& v) {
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
        static abr::porting::string toString(const OutParam& v) {
            return v.str();
        }
    };
     
    template<typename T>
    struct paramToStrHelper<OutParamWrapper<T, true>, false> {
        static abr::porting::string toString(const OutParamWrapper<T, true>& v) {
            return paramToStrHelper<OutParam, false>::toString(v);
        }
    };
    template<typename T>
    struct paramToStrHelper<OutParamWrapper<T, false>, false> {
        static abr::porting::string toString(const OutParamWrapper<T, false>& v) {
            return paramToStrHelper<OutParam, false>::toString(v);
        }
    };

    /**
     * Represent a string as a string.
     * Puts quotes around the string for nicer printing.
     * @param v The string to represent as a string.
     * @return The string v represented as a string.
     */
    template<>
    struct paramToStrHelper<abr::porting::string, false> {
        static abr::porting::string toString(const abr::porting::string& v) {
            return quoteString(v);
        }
    };
    
    /**
     * Represent a char* as a string.
     * Puts quotes around the string for nicer printing.
     * @param v The string to represent as a string.
     * @return The string v represented as a string.
     */
    template<>
    struct paramToStrHelper<LogCharPtrAsString, false> {
        static abr::porting::string toString(const LogCharPtrAsString& v) {
            abr::porting::string s;
            const char* const ptr = v;
            s = paramToStr(ptr);
            if (ptr) {
                s += abr::porting::string(" (*") + s + "=" + quoteString(ptr) + ")";
            }
            return s;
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
abr::porting::string paramToStr(T v) {
    return ::detail::paramToStrHelper<T, IsPointer<T>::VALUE >::toString(v);
}

/**
 * Represent a void* convertable type as a string.
 * If the void* type is not null, then display the pointer value, but also
 * dereference it and display the underlying value.
 * @param v The pointer value to display as a string.
 * @return String representation of v.
 */
template<typename T>
abr::porting::string ParamToStrDereference(T v) {
    abr::porting::string s;
    s = paramToStr(static_cast<const void *>(v));
    if (v) {
        s += abr::porting::string(" (*") + s + "=" + paramToStr(*v) + ")";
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
struct StoreHelper : public abr::Allocatable {
    /**
     * Store t in vector l (except don't).
     * @param l The storage vector.
     * @param t The value to store, or not to store in this case.
     */
    void operator()(abr::porting::vector<OutParam> &l, T t) const {}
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
    void operator()(abr::porting::vector<OutParam> &l, OutParam t) const {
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

        abr::porting::string outValStr;

        if (!m_returnValue.empty()) {
            outValStr += abr::porting::string("return=") + m_returnValue;
        }

        for (abr::porting::vector<OutParam>::const_iterator i = m_outParams.begin(); i != m_outParams.end(); ++i) {
            if (!outValStr.empty()) {
                outValStr += ", ";
            }
            outValStr += i->str();
        }

        if (!outValStr.empty()) {
            outValStr = abr::porting::string(" (") + outValStr + ")";
        }

        CallType::doLog(abr::porting::string("Call ") + m_callName + " completed" + outValStr);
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
     * We want to unwrap any OutParamWrapper types and get at the OutParam within
     * Slightly complicated by the extra dereference parameter on the template
     */
    template<typename T>
    CallLogger<CallType> &operator()(const OutParamWrapper<T, true>& t) {
        StoreHelper<OutParam>()(m_outParams, t);
        return *this;
    }
    template<typename T>
    CallLogger<CallType> &operator()(const OutParamWrapper<T, false>& t) {
        StoreHelper<OutParam>()(m_outParams, t);
        return *this;
    }

    /**
     * More helpers which logs a call with a given prefix and parameter set.
     * @param params The string representation of the parameters to log.
     */
    void logCall(const abr::porting::string params) const {
        CallType::doLog(abr::porting::string(CallType::m_logPrefix) + " " + m_callName + "(" + params + ")");
    }

    /// The name of the call being logged.
    abr::porting::string m_callName;
    /// Storage for the call return value between the return and stack unwinding.
    abr::porting::string m_returnValue;
    /// Storage for parameters passed to the constructor by reference.
    abr::porting::vector<OutParam> m_outParams;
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
    void doLog(abr::porting::string logMessage) const;
};

/**
 * There's a lot in common between calls we receive from the application and
 * callbacks we make to the application.  However, how we log them is not one
 * of them.  For them to make sense, the log message should be worded
 * differently and logged at the appropriate level.
 *
 * Calls from the application are infrequent and logged at a higher production log level.
 * This is a policy class for implementing these differences for user calls.
 */
struct UserCallProd {
    /// Static string for user call log prefixes.
    static const char *const m_logPrefix;

    /**
     * Log a message at user call production log level.
     * @param logMessage The log message to log.
     */
    void doLog(abr::porting::string logMessage) const;
};

/**
 * There's a lot in common between calls we receive from the application and
 * callbacks we make to the application.  However, how we log them is not one
 * of them.  For them to make sense, the log message should be worded
 * differently and logged at the appropriate level.
 *
 * Some calls come more often are are logged at a lower level
 */
struct FrequentUserCall {
    /// Static string for user call log prefixes.
    static const char *const m_logPrefix;

    /**
     * Log a message at user call log level.
     * @param logMessage The log message to log.
     */
    void doLog(abr::porting::string logMessage) const;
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
    void doLog(abr::porting::string logMessage) const;
};

/// A typedef for logging user calls.
typedef CallLogger<UserCall> UserCallLogger;
/// A typedef for logging user calls with production logging
typedef CallLogger<UserCallProd> UserCallProdLogger;
/// A typedef for logging frequent user calls.
typedef CallLogger<FrequentUserCall> FrequentUserCallLogger;
/// A typedef for callbacks.
typedef CallLogger<Callback> CallbackLogger;

#else

/**
 * A stub implementation of the call logger interface that can be easily 
 * optimized out by the compiler.
 */
struct NullCallLogger : public abr::Allocatable {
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
/// Don't log production logs.
typedef NullCallLogger UserCallProdLogger;
/// Don't log http calls.
typedef NullCallLogger FrequentUserCallLogger;
/// Don't lock callbacks.
typedef NullCallLogger CallbackLogger;

/**
 * A stub implementation of OutParam.
 * Since a null logger provides no output, this is just the call stubs that 
 * need to be present to be compatible with the full implementation.
 */
struct OutParam : public abr::Allocatable {
public:
    /**
     * Do nothing.
     * @param paramName The name of the parameter.
     * @param v A reference to the parameter value.
     */
    template<typename T>
    OutParam(const abr::porting::string paramName, const T &v) {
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
    abr::porting::string str() const {
        return "";
    }
};

/**
 * Helper for using OutParam with CallbackLogger
 * Allows original value to be passed to callback function while logging output
 */
template<typename T, bool derefStr>
struct OutParamWrapper
{
    OutParamWrapper(const abr::porting::string& paramName, const T** const v)
        : value(v)
        , outParam(paramName, v)
    {}
    
    operator const OutParam&() const { return outParam; }
    operator const T**() const { return value; }
private:
    const T** const value;
    OutParam outParam;
};

typedef OutParamWrapper<char, true> OutParamStr;

#endif // ifdef ABR_ENABLE_LOGGING

#endif // ifdef USERCALLLOGGER_H
