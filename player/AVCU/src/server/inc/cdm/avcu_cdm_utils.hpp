#ifndef AVCU_CDM_UTILS_H_
#define AVCU_CDM_UTILS_H_ 1

#include "systemutil_thread.h"
#include "systemutil_sync.h"

#define AVCU_CDM_UTILS_SECS_TO_NANOSECS (1000 * 1000 * 1000)
#define AVCU_CDM_UTILS_MILLISECS_TO_NANOSECS (1000 * 1000)

namespace CDMCPP {

    namespace Utils {

        class Semaphore {
            public :
                Semaphore() : m_semaphore() {
                    SYSTEMUTIL_SYNC_SemInit(&m_semaphore, false, 0U);
                }
                ~Semaphore() {
                    SYSTEMUTIL_SYNC_SemDestroy(&m_semaphore);
                }
                inline void wait() {
                    SYSTEMUTIL_SYNC_SemWait(&m_semaphore);
                }
                inline void post() {
                    SYSTEMUTIL_SYNC_SemPost(&m_semaphore);
                }
                inline uint32_t get_value() {
                    uint32_t value;
                    SYSTEMUTIL_SYNC_SemGetValue(&m_semaphore, &value);
                    return value;
                }
            private :
                SYSTEMUTIL_SYNC_Sem_t m_semaphore;
        };

        class Lock {
            public:
                Lock() : m_mutex() {
                    SYSTEMUTIL_THR_MutexInit(&m_mutex, NULL, NULL);
                }
                ~Lock() {
                    SYSTEMUTIL_THR_MutexDestroy(&m_mutex);
                }
                inline void lock() {
                    SYSTEMUTIL_THR_MutexLock(&m_mutex);
                }
                inline void unlock() {
                    SYSTEMUTIL_THR_MutexUnlock(&m_mutex);
                }

                friend class Condition;

                class ScopedLock {
                    public :
                        explicit ScopedLock(Lock &m) : m_mutex(m), m_locked(false) {
                            lock();
                        }
                        ~ScopedLock() {
                            unlock();
                        }
                        void lock() {
                            if (!m_locked) {
                                m_mutex.lock();
                                m_locked = true;
                            }
                        }
                        void unlock() {
                            if (m_locked) {
                                m_mutex.unlock();
                                m_locked = false;
                            }
                        }
                        Lock &get_mutex() {
                            return m_mutex;
                        }
                    private :
                        Lock    &m_mutex;
                        bool    m_locked;
                };

            private:
                SYSTEMUTIL_THR_Mutex_t m_mutex;
        };

        class Condition {
            public :
                Condition() : m_condition() {
                    SYSTEMUTIL_SYNC_CondInit(&m_condition, false);
                }
                ~Condition() {
                    SYSTEMUTIL_SYNC_CondDestroy(&m_condition);
                }
                inline void wait(Lock::ScopedLock &lock) {
                    SYSTEMUTIL_SYNC_CondWait(&m_condition, &lock.get_mutex().m_mutex);
                }
                inline bool timed_wait(Lock::ScopedLock &lock, uint32_t msec) {
                    SYSTEMUTIL_SYNC_timespec abs_timeout;
                    bool timed_out = false;
                    if (SYSTEMUTIL_SYNC_GetTime(&abs_timeout) == SYSTEMUTIL_STATUS_OK) {
                        if (abs_timeout.tv_nsec + (msec * AVCU_CDM_UTILS_MILLISECS_TO_NANOSECS) >= AVCU_CDM_UTILS_SECS_TO_NANOSECS) {
                            // Adding msec millisconds will cause nanoseconds to wrap around
                            abs_timeout.tv_sec++;
                            abs_timeout.tv_nsec = abs_timeout.tv_nsec + (msec * AVCU_CDM_UTILS_MILLISECS_TO_NANOSECS) - AVCU_CDM_UTILS_SECS_TO_NANOSECS;
                        } else {
                            abs_timeout.tv_nsec += (msec * AVCU_CDM_UTILS_MILLISECS_TO_NANOSECS);
                        }
                        if (SYSTEMUTIL_SYNC_CondTimedWait(&m_condition, &lock.get_mutex().m_mutex, &abs_timeout) == SYSTEMUTIL_STATUS_TIMEDOUT) {
                            timed_out = true;
                        } else {
                            timed_out = false;
                        }
                    }
                    return timed_out;
                }
                inline void signal() {
                    SYSTEMUTIL_SYNC_CondSignal(&m_condition);
                }
                
            private :
                SYSTEMUTIL_SYNC_Cond_t  m_condition;
        };    
    }
    
}

#endif // AVCU_CDM_UTILS_H_
