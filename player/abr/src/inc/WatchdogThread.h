/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef WATCHDOG_THREAD_H
#define WATCHDOG_THREAD_H

#include "AbrCommon.h"
#include "Primitive.h"

namespace abr {

    /**
     * Watchdog class calls function if not stopped before timelimit is reached
     */
    class WatchdogThread
    {
    public:
        typedef void (*WatchdogExpiredFunc)();
    private:
        const unsigned long m_timeout;
        WatchdogExpiredFunc m_watchdogExpiredFunc;
        Primitive<bool, false> m_endThread;
        Primitive<bool, true> m_running;

        porting::mutex m_mutex;
        porting::condition m_condition;
        porting::thread m_thread;

        void run() {
            porting::mutex::scoped_lock lock(m_mutex);
            if(!m_condition.timed_wait(lock, porting::milliseconds(m_timeout), porting::make_until_true(m_endThread))) {
                // watchdog triggered - timeout
                m_running = false;
                lock.unlock();
                // trigger callback outside of lock - allowing callback to restart watchdog
                LOG_ERROR("WATCHDOG timer expired!!");
                m_watchdogExpiredFunc();
            } else {
                // Ending thread
                m_running = false;
            }
        }

        void startThread() {
            if(m_timeout > 0) {
                porting::mutex::scoped_lock lock(m_mutex);
                m_running = true;
                m_endThread = false;
                porting::thread newThread(&WatchdogThread::run, this);
                m_thread.swap(newThread);
            } else {
                LOG_LOW("Watchdog disabled");
            }
        }

        void stopAndWaitForThreadExit() {
            if(m_timeout > 0) {
                stop();
                m_thread.join();
            }
        }

    public:
        /**
         * Constructor, starts background watchdog thread
         * @param timeout Maximum time (in milliseconds) to wait before watchdog expires
         * @param expiredFunc Function to call if watchdog expires
         */
        WatchdogThread(unsigned long timeout, WatchdogExpiredFunc expiredFunc)
            : m_timeout(timeout)
            , m_watchdogExpiredFunc(expiredFunc)
        {
            startThread();
        }
        /**
         * Destructor, stops background watchdog thread
         */
        ~WatchdogThread() {
            stopAndWaitForThreadExit();
        }
        /**
         * Ends current wait and restarts, resetting timeout
         */
        void restart() {
            stopAndWaitForThreadExit();
            startThread();
        }
        /**
         * Signals to background thread that the watchdog can stop
         */
        void stop() {
            porting::mutex::scoped_lock lock(m_mutex);
            m_endThread = true;
            m_condition.notify_all();
        }
    };
} // namespace abr

#endif // WATCHDOG_THREAD_H
