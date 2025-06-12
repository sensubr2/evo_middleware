
#include "abr_wrapper_throttler.hpp"

extern "C" {
    #include "avcu_common.h"
    #include "avcu_config.h"

}

namespace AbrWrapper {

void EnabledThrottler::delayFlushToDiskIfRequired()
{
    uint64_t current_time = Utils::get_time_in_ms();

    DIAG_DECLARE_FUNCTION("ThrottlerFactory::delayFlushToDiskIfRequired");

    if ((m_last_flush_time != 0) && (current_time > m_last_flush_time))
    {
        if ((current_time - m_last_flush_time) < m_delay_beetwen_flushes)
        {
            Utils::Lock::ScopedLock lock(m_lock);
            Utils::Condition condition;

            uint64_t msec_to_wait = (m_last_flush_time + m_delay_beetwen_flushes) - current_time;

            DIAG_LOG_INFO(gAvcuSegmentId, ("Delaying flushing to disk by %llu ms", msec_to_wait));

            condition.timed_wait(lock, msec_to_wait);
        }
    }
}

void EnabledThrottler::signalFlushToDiskCompleted()
{
    m_last_flush_time = Utils::get_time_in_ms();
}

Throttler* ThrottlerFactory::createThrottlerInstance(size_t buffer_size, ABR_STREAM_TYPE streamType)
{
    DIAG_DECLARE_FUNCTION("ThrottlerFactory::createThrottlerInstance");

    if (AVCU_CONFIG_UseThrottler())
    {
        uint32_t limit = 0u;

        switch(streamType)
        {
            case ABR_STREAM_AUDIO:
                limit = AVCU_CONFIG_ThrottlerGetLimit(AVCU_CONFIG_THROTTLER_STREAM_TYPE_AUDIO);
            break;

            case ABR_STREAM_VIDEO:
                limit = AVCU_CONFIG_ThrottlerGetLimit(AVCU_CONFIG_THROTTLER_STREAM_TYPE_VIDEO);
            break;

            case ABR_STREAM_SUBTITLE:
                limit = AVCU_CONFIG_ThrottlerGetLimit(AVCU_CONFIG_THROTTLER_STREAM_TYPE_SUBTITLE);
            break;

            default:
                DIAG_LOG_WARN(gAvcuSegmentId, ("Unknown stream type: %d", streamType));
            break;
        }

        return new EnabledThrottler(buffer_size, limit); 
    }

    return new DisabledThrottler(); 
}

}; // namespace AbrWrapper
