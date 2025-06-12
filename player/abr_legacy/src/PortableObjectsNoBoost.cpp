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

#ifdef ABR_NO_BOOST

#ifdef WINDOWS_SPECIFIC_BUILD
#include <Windows.h>
#endif

#include "AbrCommon.h"
#include "PortableObjectsNoBoost.h"

#include <stdlib.h>

namespace legacy_abr {

namespace porting {

template<>
porting::string lexical_cast<porting::string, unsigned long long>(const unsigned long long &v) {
    char buf[32];
    abr_sprintf(buf, "%llu", v);
    return porting::string(buf);
}

template<>
double lexical_cast<double, porting::string>(const porting::string &v) {
    return strtod(v.c_str(), NULL);
}

template<>
int lexical_cast<int, porting::string>(const porting::string &v) {
    return atoi(v.c_str());
}

template<>
long lexical_cast<long, porting::string>(const porting::string &v) {
    return atol(v.c_str());
}

template<>
porting::string lexical_cast<porting::string, double>(const double &v) {
    char buffer[256];
    abr_sprintf(buffer, "%f", v);
    return porting::string(buffer);
}

template<>
porting::string lexical_cast<porting::string, porting::string>(const porting::string &v) {
    return v;
}

template<> 
porting::string replace_all_copy<porting::string, porting::string, porting::string>(const porting::string &input, const porting::string &search, const porting::string &replace) {

    // Initialise the result string
    porting::string result;

    // Setup some stuff for the replace loop
    size_t searchLen = search.length();
    size_t start = 0;
    size_t end = 0;
    while (end != porting::string::npos) {

        // Find the next substring
        end = input.find(search.c_str(), start);
        if (end != porting::string::npos) {
            
            // Copy the string up to this point
            result += input.substr(start, end - start);
            
            // Copy in the replacement string
            result += replace;
            
            // Update the pointers
            end += searchLen;
            start = end;
        }
    }
    
    // Copy the last bit of the source string
    result += input.substr(start);
    return result;
}

template<> 
porting::string to_lower_copy<porting::string>(const porting::string &input) {
    const int upperLowerDiff = 'Z' - 'z';
    const size_t len = input.length();
    porting::string lowered;
    lowered.reserve(len);
    for (size_t i = 0; i < len; i++)  {
        char c = input.at(i);
        if(c <= 'Z' && c >= 'A') {
            c -= upperLowerDiff;
        }
        lowered += c;
    }
    return lowered;
}

template<>
void trim(porting::string& input) {
    size_t start = 0;
    size_t end = input.size();
    size_t i = 0;
    //find first non-whitespace
    for(i=0;i<end;++i) {
        char c = input.at(i);
        if(c != ' ' && c != '\t') {
            start = i;
            break;
        }
    }
    for(i=end - 1;i>start;--i) {
        char c = input.at(i);
        if(c != ' ' && c != '\t') {
            end = i + 1;
            break;
        }
    }
    if(start > 0 || end < input.size()) {
        input = input.substr(start, end - start);
    }
}

#ifdef WINDOWS_SPECIFIC_BUILD

struct recursive_mutex::detail {
    CRITICAL_SECTION lock;
};

recursive_mutex::recursive_mutex () : m_m(new detail) {
    ::InitializeCriticalSection(&m_m->lock);
}

recursive_mutex::~recursive_mutex () {
    ::DeleteCriticalSection(&m_m->lock);
    delete m_m;
}
void recursive_mutex::lock() {
    ::EnterCriticalSection(&m_m->lock);
}

void recursive_mutex::unlock() {
    ::LeaveCriticalSection(&m_m->lock);
}

recursive_mutex::scoped_lock::scoped_lock(recursive_mutex  &m) : m_m(m), m_locked(false) {
    lock();
}
recursive_mutex::scoped_lock::~scoped_lock() {
    unlock();
}
recursive_mutex  &recursive_mutex::scoped_lock::getMutex() {
    return m_m;
}
void recursive_mutex::scoped_lock::lock() {
    if(!m_locked){
        m_m.lock();
        m_locked = true;
    }
}

void recursive_mutex::scoped_lock::unlock() {
    if(m_locked){
        m_m.unlock();
        m_locked = false;
    }
}

struct mutex::detail {
    DWORD threadId;
    CRITICAL_SECTION lock;
};

mutex::mutex():m_m(new detail) {
    ::InitializeCriticalSection(&m_m->lock);
    m_m->threadId = 0;
}
mutex::~mutex() {
    ::DeleteCriticalSection(&m_m->lock);
    delete m_m;
}
void mutex::lock() {
    //
    // If this is happening try to use a recursive_mutex or
    // re-think why the same thread is locking the same mutex twice
    // is this what you really want?
    //
    assert(m_m->threadId!=::GetCurrentThreadId());
    ::EnterCriticalSection(&m_m->lock);
    m_m->threadId = ::GetCurrentThreadId();
}

void mutex::unlock() {
    m_m->threadId = 0;
    ::LeaveCriticalSection(&m_m->lock);
}

mutex::scoped_lock::scoped_lock(mutex &m) : m_m(m), m_locked(false) {
    lock();
}
mutex::scoped_lock::~scoped_lock() {
    unlock();
}
mutex &mutex::scoped_lock::getMutex() {
    return m_m;
}
void mutex::scoped_lock::lock() {
    if(!m_locked){
        m_m.lock();
        m_locked = true;
    }
}

void mutex::scoped_lock::unlock() {
    if(m_locked){
        m_m.unlock();
        m_locked = false;
    }
}

struct condition::detail {
#if _MSC_VER >= 1700
    CONDITION_VARIABLE c;
#else
#error("The Windows specific version of condition variable is not available on this version of VS. Please use boost.")
#endif
};

condition::condition() : m_m(new detail) {
    ::InitializeConditionVariable(&m_m->c);
}
condition::~condition() {
    delete m_m;
}
void condition::notify_one() {
    ::WakeConditionVariable(&m_m->c);
}
void condition::notify_all() {
    ::WakeAllConditionVariable(&m_m->c);
}
void condition::wait(mutex::scoped_lock &m) {
    timed_wait(m, INFINITE);
}
bool condition::timed_wait(mutex::scoped_lock &m, const milliseconds &timeout_ms) {
    return TRUE == ::SleepConditionVariableCS(&m_m->c, &m.getMutex().m_m->lock, timeout_ms);
}

struct thread::detail {
    HANDLE h;
    detail() : h(INVALID_HANDLE_VALUE) {
    }
};

thread::thread() : m_h(new detail) {
}

thread::~thread() {
    delete m_h;
}

static DWORD WINAPI thread_proc_for_pthread(LPVOID p) {
    return reinterpret_cast<DWORD>(thread_impl_base::do_call(p));
}

void thread::initialiseWindowsHandle() {
    m_h = new detail;
    m_h->h = ::CreateThread(0, 0, &thread_proc_for_pthread, m_baseThread.get(), 0, 0);
}

void thread::join() {
    if (m_baseThread.get()) {
        ::WaitForSingleObject(m_h->h, INFINITE);
        ::CloseHandle(m_h->h);
    }
}

void thread::detach() {
    if (m_baseThread.get()) {
        ::CloseHandle(m_h->h);
    }
}

#endif // #ifndef WINDOWS_SPECIFIC_BUILD

} // namespace porting

} // namespace legacy_abr

#if (defined WINAPI_FAMILY) && ((WINAPI_FAMILY & WINAPI_FAMILY_APP) == WINAPI_FAMILY_APP)
/** Conditional variable used for synchronisation in windows APP conditions */
static CONDITION_VARIABLE sleepCond = CONDITION_VARIABLE_INIT; 

/** Slim Read Write lock for locking the conditional variable */
static SRWLOCK sleepLock = SRWLOCK_INIT;
#endif

void portableSleep(const unsigned long sleepyTime) {
// If we're not building for desktop (i.e. *only* if we're building for an app) we want to use
// a mocked up version of sleep.
#ifdef WIN32
#if (defined WINAPI_FAMILY) && ((WINAPI_FAMILY & WINAPI_FAMILY_APP) == WINAPI_FAMILY_APP)
    AcquireSRWLockShared(&sleepLock);
    SleepConditionVariableSRW(&sleepCond, &sleepLock, sleepyTime, CONDITION_VARIABLE_LOCKMODE_SHARED);
    ReleaseSRWLockShared(&sleepLock);
#else
    ::Sleep(sleepyTime);
#endif
#else
    usleep(sleepyTime * 1000);
#endif
}

#endif

