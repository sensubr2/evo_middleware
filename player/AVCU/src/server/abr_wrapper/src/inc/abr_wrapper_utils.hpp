#ifndef ABR_WRAPPER_UTILS_H_
#define ABR_WRAPPER_UTILS_H_ 1

extern "C"
{
#include "avcu_common.h"
#include "avcu_mem.h"

#include "systemutil_thread.h"
#include "systemutil_sync.h"
#include "systemlang.h"
#include "systemalarm.h"
#include "safe_lib.h"
#include "safec_str_lib.h"
#include "avcu_api.h"
 }
#include "abr_wrapper_common_types.hpp"

#include "avcu_common_porting_stl.h"

#define ABR_WRAPPER_UTILS_SECS_TO_NANOSECS (1000 * 1000 * 1000)
#define ABR_WRAPPER_UTILS_MILLISECS_TO_NANOSECS (1000 * 1000)
#define ABR_WRAPPER_UTILS_SECS_TO_MILLISECS (1000)

using namespace avcu;

namespace AbrWrapper {

    namespace Utils {

        class Semaphore : public AVCUAllocation {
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

        class Lock : public AVCUAllocation {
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

                class ScopedLock : public AVCUAllocation {
                    public :
                        explicit ScopedLock(Lock &m) : m_mutex(m), m_locked(false) {
                            lock();
                        }
                        ~ScopedLock() {
                            unlock();
                        }
                        void lock() {
                            m_mutex.lock();
                            m_locked = true;
                        }
                        void unlock() {
                            m_mutex.unlock();
                            m_locked = false;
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

        class Condition : public AVCUAllocation {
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
                    bool timed_out = true;
                    if (SYSTEMUTIL_SYNC_GetTime(&abs_timeout) == SYSTEMUTIL_STATUS_OK) {
                        time_t s_to_add = msec / ABR_WRAPPER_UTILS_SECS_TO_MILLISECS;
                        long ms_to_add = msec - (s_to_add * ABR_WRAPPER_UTILS_SECS_TO_MILLISECS);
                        abs_timeout.tv_sec += s_to_add;
                        if (abs_timeout.tv_nsec + (ms_to_add * ABR_WRAPPER_UTILS_MILLISECS_TO_NANOSECS) >= ABR_WRAPPER_UTILS_SECS_TO_NANOSECS) {
                            // Adding msec millisconds will cause nanoseconds to wrap around
                            abs_timeout.tv_sec++;
                            abs_timeout.tv_nsec = abs_timeout.tv_nsec + (ms_to_add * ABR_WRAPPER_UTILS_MILLISECS_TO_NANOSECS) - ABR_WRAPPER_UTILS_SECS_TO_NANOSECS;
                        } else {
                            abs_timeout.tv_nsec += (ms_to_add * ABR_WRAPPER_UTILS_MILLISECS_TO_NANOSECS);
                        }

                        if (SYSTEMUTIL_SYNC_CondTimedWait(&m_condition, &(lock.get_mutex().m_mutex), &abs_timeout) == SYSTEMUTIL_STATUS_OK) {
                            timed_out = false;
                        } else {
                            timed_out = true;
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

        /* converting from iso639-1 code to iso639-2 code.
         * E.g. if given language code is iso639-1 code format, it will convert to iso639-2 code format
         * E.g. if given language code is iso639-2 code format, no conversion process.
         */
        inline void convert_to_iso639_2_code( uint8_t *in_lang, uint8_t *out_lang )
        {
            if( ( in_lang != NULL ) && ( out_lang != NULL ) )
            {
                if((in_lang[SYSTEMLANG_BYTES_IN_ISO639_CODE-1] == '\0') ||
                   (in_lang[SYSTEMLANG_BYTES_IN_ISO639_CODE-1] == ' ' ))
                {
                    SYSTEMLANG_ConvertIso639CodeFormat(SYSTEMLANG_ALPHA_FORMAT_ALPHA_2,SYSTEMLANG_ALPHA_FORMAT_ALPHA_3,\
                    (SYSTEMLANG_ISO639_CODE *) in_lang,(SYSTEMLANG_ISO639_CODE *) out_lang);
                }
                else
                {
                    memcpy(out_lang, in_lang, SYSTEMLANG_BYTES_IN_ISO639_CODE+1);
                }
            }

            return;
        }
        /** Fetch the current system time in milliseconds since epoch time */
        uint64_t get_time_in_ms(void);

        /* Parse the PMT information fro HLS-TS asset */
        void parse_pmt(const unsigned char * p_packet, uint32_t packet_length,AVCU_PMT_DATA *p_pmt_data);
    }

}

#endif // ABR_WRAPPER_UTILS_H_
