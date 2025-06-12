#ifndef ABR_WRAPPER_THROTTLER_H_
#define ABR_WRAPPER_THROTTLER_H_ 1

#include <iostream>
#include "abr_wrapper_utils.hpp"
extern "C" {
    #include "ABR.h"
}

namespace AbrWrapper {


class Throttler
{
    public:
        virtual ~Throttler() {}

        virtual void delayFlushToDiskIfRequired() = 0;
        virtual void signalFlushToDiskCompleted() = 0;

};

class DisabledThrottler : public Throttler
{
    public:
        void delayFlushToDiskIfRequired() {

        }
        void signalFlushToDiskCompleted() {

        }
};

class EnabledThrottler : public Throttler
{
    private:
        Utils::Lock m_lock;

        uint64_t m_last_flush_time;
        uint64_t m_delay_beetwen_flushes;

    public:
        EnabledThrottler(uint32_t buffer_size, uint32_t limit_in_bytes_per_second) : m_last_flush_time(0), m_delay_beetwen_flushes(0)
        {
            /* Examples:
             *      1) Given buffer size is 2048 bytes and limit is 5120 Bps, then frequency of flushing to disk should be limited to 0.4s
             *      2) Given buffer size is 5120 bytes and limit is 2048 Bps, then frequency of flushing to disk should be limited to 2.5s
             */
            if (limit_in_bytes_per_second > 0)
            {
                m_delay_beetwen_flushes = (double(buffer_size) / double(limit_in_bytes_per_second)) * 1000;
            }
        }

        void delayFlushToDiskIfRequired();
        void signalFlushToDiskCompleted();
};

class ThrottlerFactory
{
    public:
        static Throttler* createThrottlerInstance(size_t buffer_size, ABR_STREAM_TYPE streamType);
};

};

#endif
