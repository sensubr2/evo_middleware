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
#ifndef PORTABLEOBJECTSNOBOOST_H
#define PORTABLEOBJECTSNOBOOST_H

#ifdef __GNUC__
#include <sys/time.h>
#else
#include <sys/types.h>
#include <sys/timeb.h>
#endif

#include <stdio.h>
#include <cassert>
#include "Bind.h"

// Visual Studio 2012 provides uintX_t in stdint.h
#if defined __GNUC__ || (defined _MSC_VER && (_MSC_VER >= 1700))
#include <stdint.h>
#endif

#ifndef WINDOWS_SPECIFIC_BUILD
#include <unistd.h>
#include <pthread.h>
#include <errno.h>
#else
#include <errno.h>
#endif

/*
 * Provides an implementation of trivial portable boost-like classes for
 * Windows and Posix used by the ABR library.
 */

namespace legacy_abr {
namespace porting {

#if defined __GNUC__ || (_MSC_VER >= 1700)
typedef ::uint8_t uint8_t;
typedef ::uint16_t uint16_t;
typedef ::uint32_t uint32_t;
typedef ::uint64_t uint64_t;
typedef ::int64_t int64_t;
#else
typedef unsigned __int8 uint8_t;
typedef unsigned __int16 uint16_t;
typedef unsigned __int32 uint32_t;
typedef unsigned __int64 uint64_t;
typedef __int64 int64_t;
#endif

// From boost::posix_time
typedef int milliseconds;

/**
 * Make a class noncopyable and non-assignable.
 */
class noncopyable {
protected:
    /**
     * Only constructable as a base class.
     */
    noncopyable() {}
private:
    /**
     * Unimplemented copy constructor.
     */
    noncopyable(const noncopyable &);
    /**
     * Unimplemented assignment operator.
     */
    void operator = (const noncopyable &);
};

/**
 * A non-template base class for thread functor implementation.
 */
class thread_impl_base {
public:
    /**
     * Virtual destructor for base class.
     */
    virtual ~thread_impl_base() {}

    /**
     * Start thread function.
     */
    virtual void call() = 0;

    /**
     * Static function matching thread function signature.
     * @param p Instance of thread_impl_base to call.
     */
    static void *do_call(void *const p) {
        reinterpret_cast<thread_impl_base*>(p)->call();
        return 0;
    }
};

/**
 * A templated class implementing thread_impl_base implementation for calling member function
 * of a class instance.
 * @param F The member function to call.
 * @param A1 The class instance to call the member function on.
 */
template<typename F, typename A1>
class thread_impl : public thread_impl_base {
public:
    /**
     * Constructor.
     * @param func The member function to call.
     * @param arg The class instance to call the member function on.
     */
    thread_impl(F &func, A1 arg) : m_func(func), m_arg(arg) {
    }

    /**
     * Call the thread operator member function of the specified instance.
     */
    virtual void call() {
        ((m_arg)->*(m_func))();
    }
private:
    /** Member function to call. */
    F m_func;
    /** Class instance to call. */
    A1 m_arg;
};

template<typename T>
class thread_base {
public:
    void swap(T &other) {
        porting::swap(reinterpret_cast<T*>(this)->m_baseThread, other.m_baseThread);
        porting::swap(reinterpret_cast<T*>(this)->m_h, other.m_h);
    }
};

// Forward declaration is needed to use this function below.
template <size_t maxBytes>
int abr_sprintf(char (&buffer)[maxBytes], const char * format, ...);

/**
 * A lexical cast for pointer types to allow logging of pointer parameters
 */
template<typename ToType, typename FromType>
ToType lexical_cast(FromType * const p) {
    char buf[64];
    abr_sprintf(buf, "%p", p);
    return ToType(buf);
}

/**
 * Seriously rubbish! <:D
 * @param ToType The type to convert to.  Must be a string for this implementation.
 * @param FromType The type to convert from.
 * @param v The value to convert.
 */
template<typename ToType, typename FromType>
ToType lexical_cast(const FromType &v) {
    char buf[32];
    long long int val = static_cast<long long int>(v);
    abr_sprintf(buf, "%lld", val);
    return ToType(buf);
}

/**
 * Specialised lexical_cast for unsigned long long to string conversion to avoid conversion to signed value
 * @param v The string value to convert.
 * @return the string output
*/
template<>
porting::string lexical_cast<porting::string, unsigned long long>(const unsigned long long &v);

/**
  * Specialised lexical_cast for string to double conversion
  * @param v The string value to convert.
  * @return the corresponding double value
*/
template<>
double lexical_cast<double, porting::string>(const porting::string &v);

/**
  * Specialised lexical_cast for string to int conversion
  * @param v The string value to convert.
  * @return the corresponding int value
*/
template<>
int lexical_cast<int, porting::string>(const porting::string &v);

/**
  * Specialised lexical_cast for string to long conversion
  * @param v The string value to convert.
  * @return the corresponding long value
*/
template<>
long lexical_cast<long, porting::string>(const porting::string &v);

/**
  * Specialised lexical_cast for double to string conversion
  * @param v The double value to convert.
  * @return the corresponding string value
*/
template<>
porting::string lexical_cast<porting::string, double>(const double &v);

/**
  * Specialised lexical_cast for string to string conversion
  * @param v The string value to convert.
  * @return the same string value
*/
template<>
porting::string lexical_cast<porting::string, porting::string>(const porting::string &v);

#ifndef WINDOWS_SPECIFIC_BUILD
/**
 * Simple implementation of recursive mutex matching interface of boost::mutex.
 */
class recursive_mutex : noncopyable {
private:
    pthread_mutex_t m_m;

public:
    recursive_mutex()  {
        pthread_mutexattr_t attr;
        int ret=0;
        ret=::pthread_mutexattr_init(&attr);
        assert(ret==0);
        ret = ::pthread_mutexattr_settype(&attr,PTHREAD_MUTEX_RECURSIVE);
        assert(ret==0);
        ret = ::pthread_mutex_init(&m_m,&attr);
        assert(ret==0);
        ret = ::pthread_mutexattr_destroy(&attr);
        assert(ret==0);
    }
    ~recursive_mutex() {
        int ret=0;
        ret=::pthread_mutex_destroy(&m_m);
        assert(ret==0);
    }
    inline void lock() {
        int ret=0;
        ret=::pthread_mutex_lock(&m_m);
        assert(ret==0);
    }
    inline void unlock() {
        int ret=0;
        ret = ::pthread_mutex_unlock(&m_m);
        assert(ret==0);
    }
    friend class condition;
    class scoped_lock {
    public:
        scoped_lock(recursive_mutex &m) : m_m(m),m_locked(false) {
            lock();
        }
        ~scoped_lock() {
            unlock();
        }
        recursive_mutex &getMutex() {
            return m_m;
        }
        void lock() {
            if(!m_locked){
                m_m.lock();
                m_locked = true;
            }
        }
        void unlock() {
            if (m_locked){
                m_m.unlock();
                m_locked = false;
            }
        }
    private:
        recursive_mutex &m_m;
        bool m_locked;
    };
};

/**
 * Simple implementation of mutex matching interface of boost::mutex.
 */
class mutex : noncopyable {
private:
    pthread_mutex_t m_m;
    pthread_t m_currentThread;

public:
    mutex():m_currentThread(0)  {
        int ret = 0;
        ret = ::pthread_mutex_init(&m_m, 0);
        assert(ret==0);
    }
    ~mutex() {
        int ret = 0;
        ret = ::pthread_mutex_destroy(&m_m);
        assert(ret==0);
    }
    inline void lock() {
        //
        // If this is happening try to use a recursive_mutex or
        // re-think why the same thread is locking the same mutex twice
        // is this what you really want?
        //
        int ret = 0;
        pthread_t self = ::pthread_self();
        assert(self!=m_currentThread);
        ret = ::pthread_mutex_lock(&m_m);
        assert(ret==0);
        m_currentThread = self;
    }
    inline void unlock() {
        int ret = 0;
        m_currentThread = 0;
        ret = ::pthread_mutex_unlock(&m_m);
        assert(ret==0);

    }
    friend class condition;
    class scoped_lock {
    public:
        scoped_lock(mutex &m) : m_m(m), m_locked(false) {
            lock();
        }
        ~scoped_lock() {
            unlock();
        }
        mutex &getMutex() {
            return m_m;
        }
        void lock() {
            if(!m_locked){
                m_m.lock();
                m_locked = true;
            }
        }
        void unlock() {
            if (m_locked){
                m_m.unlock();
                m_locked = false;
            }
        }
    private:
        mutex &m_m;
        bool m_locked;
    };
};

/**
 * Simple implementation of condition variable matching boost::condition interface.
 */
class condition {
private:
    pthread_cond_t m_c;
public:
    condition() {
        ::pthread_cond_init(&m_c, 0);
    }
    ~condition() {
        ::pthread_cond_destroy(&m_c);
    }
    void notify_one() {
        ::pthread_cond_signal(&m_c);
    }
    void notify_all() {
        pthread_cond_broadcast(&m_c);
    }
    void wait(mutex::scoped_lock &m) {
        ::pthread_cond_wait(&m_c, &m.getMutex().m_m);
    }
    bool timed_wait(mutex::scoped_lock &m, const milliseconds &timeout_ms) {
        uint64_t time_usec = 0;
#ifdef __GNUC__
        struct timeval tv;
        gettimeofday(&tv,0U);
        time_usec = ((uint64_t)tv.tv_sec * 1000000UL) + tv.tv_usec;
#else
        struct _timeb tv;
        _ftime(&tv);
        time_usec = ((uint64_t)tv.time * 1000000UL) + tv.millitm * 1000UL;
#endif
        time_usec += (timeout_ms * 1000);

        struct timespec abstime;
        abstime.tv_sec = static_cast<long>(time_usec / 1000000UL);
        abstime.tv_nsec = static_cast<long>((time_usec - (abstime.tv_sec * 1000000UL)) * 1000);
        /*timespec s;
        s.tv_sec = timeout_ms / 1000;
        s.tv_nsec = (timeout_ms - (s.tv_sec * 1000)) * 1000000;
        */
        return (::pthread_cond_timedwait(&m_c, &m.getMutex().m_m, &abstime) != ETIMEDOUT);
    }
};

typedef condition condition_variable;

/**
 * Implementation of thread object that matches the elements of the
 * boost::thread interface that we use.
 */
class thread : public thread_base<thread> {
    friend class thread_base<thread>;
public:
    thread() : m_h () {
    }

    template<typename F, typename A1>
      thread(F f, A1 a1) : m_h (), m_baseThread(new thread_impl<F, A1>(f, a1)) {

        pthread_attr_t pthreadAttr;
        struct sched_param sParam;


        if (0 == pthread_attr_init(&pthreadAttr))
        {
            sParam.sched_priority=sched_get_priority_min(SCHED_RR)+5;

            pthread_attr_setschedpolicy(&pthreadAttr, SCHED_RR);
            pthread_attr_setschedparam(&pthreadAttr, &sParam );

            pthread_create(&m_h, &pthreadAttr, &thread_impl_base::do_call, m_baseThread.get());

            pthread_attr_destroy(&pthreadAttr);
        }
    }

    void join() {
        if (m_baseThread.get()) {
            void* result = 0;
            (void)pthread_join(m_h, &result);
        }
    }

    void detach() {
        if (m_baseThread.get()) {
            pthread_detach(m_h);
        }
    }
private:
    pthread_t m_h;
    porting::auto_ptr<thread_impl_base> m_baseThread;
};

#else

#ifndef ETIMEDOUT
#  define ETIMEDOUT 10060     /* This is the value in winsock.h. */
#endif

class recursive_mutex : private noncopyable {
private:
    struct detail;
    detail *m_m;
public:
    recursive_mutex ();
    ~recursive_mutex ();
    void lock();
    void unlock();

    friend class condition;
    class scoped_lock {
    public:
        scoped_lock(recursive_mutex  &m);
        ~scoped_lock();
        recursive_mutex  &getMutex();
        void lock();
        void unlock();
    private:
        recursive_mutex  &m_m;
        bool m_locked;
    };
};

class mutex : private noncopyable {
private:
    struct detail;
    detail *m_m;
public:
    mutex();
    ~mutex();
    void lock();
    void unlock();

    friend class condition;
    class scoped_lock {
    public:
        scoped_lock(mutex &m);
        ~scoped_lock();
        mutex &getMutex();
        void lock();
        void unlock();
    private:
        mutex &m_m;
        bool m_locked;
    };
};

class condition : private noncopyable {
public:
    condition();
    ~condition();
    void notify_one();
    void notify_all();
    void wait(mutex::scoped_lock &m);
    bool timed_wait(mutex::scoped_lock &m, const milliseconds &timeout_ms);
private:
    struct detail;
    detail *m_m;
};

typedef condition condition_variable;

class thread : public thread_base<thread> {
    friend class thread_base<thread>;
public:
    thread();
    ~thread();

    template<typename F, typename A1>
    thread(F f, A1 a1) :
        m_baseThread(new thread_impl<F, A1>(f, a1)) {
            initialiseWindowsHandle();
    }

    void join();

    void detach();

private:
    void initialiseWindowsHandle();

    porting::auto_ptr<thread_impl_base> m_baseThread;
    struct detail;
    detail *m_h;
};

#endif // #ifndef WINDOWS_SPECIFIC_BUILD

/**
 * It's important to note that, unlike the official
 * boost shared_ptr implementation, this non-boost
 * implementation is NOT thread safe, since it doesn't
 * provide atomic reference counting.
 */

#if (defined ABR_NO_STL) || (__cplusplus < 199711L)


template<class T>
class shared_ptr {
    friend class PortableObjectsNoBoostTest;

public:
    shared_ptr(T *const theObj = 0) : m_data(theObj != 0 ? new Data(theObj) : 0) {
    }

    shared_ptr(const shared_ptr<T> &rhs) : m_data(rhs.m_data) {
        if(m_data != 0) {
            mutex::scoped_lock lock(m_data->m_dataMutex);
            ++m_data->m_refCount;
        }
    }

    ~shared_ptr() {
        deleteData();
    }

    shared_ptr<T>& operator=(const shared_ptr<T> &rhs) {
        if (rhs.m_data != m_data) {
            deleteData();
            m_data = rhs.m_data;
            if (rhs.m_data) {
                mutex::scoped_lock lock(m_data->m_dataMutex);
                ++m_data->m_refCount;
            }
        }
        return *this;
    }

    void reset(T *p = 0) {
        shared_ptr<T> tmp(p);
        *this = tmp;
    }

    T* operator->() const {
        return m_data ? m_data->m_thePointer : 0;
    }

    const T &operator*() const {
        return *m_data->m_thePointer;
    }

    T &operator*() {
        return *m_data->m_thePointer;
    }

    const T *get() const {
        return m_data ? m_data->m_thePointer : 0;
    }

    T *get() {
        return m_data ? m_data->m_thePointer : 0;
    }

private:
    void deleteData() {
        bool vDeleteData = false;
        if (m_data != 0) {
            mutex::scoped_lock lock(m_data->m_dataMutex);
            if (--m_data->m_refCount == 0) {
                vDeleteData = true;
            }
        }
        if (vDeleteData) {
            delete m_data;
            m_data = 0;
        }
    }

    struct Data {
        Data(T *const p) : m_thePointer(p), m_refCount(1) {
        }

        ~Data() {
            delete m_thePointer;
            m_thePointer = 0;
        }

        T * m_thePointer;
        volatile unsigned int m_refCount;
        mutex m_dataMutex;

    } *m_data;
};


template<typename T>
bool operator!=(const porting::shared_ptr<T>& lhs, const porting::shared_ptr<T>& rhs)
{
   return *lhs != *rhs;
}


template<typename T>
bool operator==(const porting::shared_ptr<T>& lhs, const porting::shared_ptr<T>& rhs)
{
   return *lhs == *rhs;
}

#endif

template<typename T>
class list_of {
public:
  list_of(T t) {
    (*this)(t);
  }

  list_of<T> &operator()(T t) {
    m_content.push_back(t);
    return *this;
  }

  template<typename CT>
  operator CT() const {
    return CT(m_content.begin(), m_content.end());
    }
private:
    porting::list<T> m_content;
};

template<typename K, typename V>
class map_list_of {
public:
    map_list_of(K k, V v) {
        (*this)(k,v);
    }

    map_list_of<K, V> &operator()(K k, V v) {
        m_content[k] = v;
        return *this;
    }

    template<typename CT>
    operator CT() const {
        CT c;
        for (typename porting::map<K, V>::const_iterator i = m_content.begin(); i != m_content.end(); ++i) {
            c[i->first] = i->second;
        }
        return c;
    };
private:
    porting::map<K, V> m_content;
};

template<typename T>
struct reference_wrapper {
    reference_wrapper(T &value) : m_value(value) {
    }

    operator T &() {
      return m_value;
    }
private:
    T &m_value;
};

template<typename T>
reference_wrapper<T> ref(T &v) {
    return reference_wrapper<T>(v);
}

template<typename T>
reference_wrapper<T> cref(const T &v) {
    return reference_wrapper<const T>(v);
}

/**
 *  Generic definition of boost::algorithm::replace_all_copy
 */
template<typename SequenceT, typename Range1T, typename Range2T>
SequenceT replace_all_copy(const SequenceT & Input, const Range1T & Search, const Range2T & Format);

/**
 *  A specialisation of boost::algorithm::replace_all_copy for use with types of porting::string
 */
template<>
porting::string replace_all_copy<porting::string, porting::string, porting::string>(const porting::string &input, const porting::string &search, const porting::string &replace);

/**
 *  Generic definition of boost::algorithm::to_lower_copy
 */
template<typename SequenceT>
SequenceT to_lower_copy(const SequenceT & Input);

/**
 *  A specialisation of boost::algorithm::to_lower_copy for use with types of porting::string
 */
template<>
porting::string to_lower_copy<porting::string>(const porting::string &input);

template<typename SequenceT>
inline void trim(SequenceT& Input);

/**
 *  A specialisation of boost::algorithm::trim for use with types of porting::string
 */
template<>
void trim<porting::string>(porting::string& Input);

// From boost::move
template <class T>
inline T& move(T& x)
{
    return x;
}

} // namespace porting

} // namespace abr

#endif
