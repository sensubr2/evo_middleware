/*
Copyright (c) NDS Limited 2010

P R O P R I E T A R Y  & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the license that you have entered into with NDS Limited.
Use of this material without an express license from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

/*****************************************************************************\
\Include files
\*****************************************************************************/

/*CRT*/
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include <strings.h>
#include <stdint.h>
#include <stdbool.h>
#include <sys/stat.h>
#include <pthread.h>
#include <errno.h>
#include <unistd.h>
#include <string.h>

/* SYSTEM */
#ifdef AVCU_STANDALONE
#ifdef NDS_BUILD_SYSTEM_FUSION
#include "avcu_wrapper.h"
#endif
#else
#include "diag_log.h"
#endif

/* AVCU */
#include "avcu_api.h"
#include "avcu_common.h"

#define AVCU_COMMON_MS_TO_S (1000L)
#define AVCU_COMMON_NS_TO_S (1000000000L)

static char AVCU_COMMON_tolower(char c);
static char *AVCU_COMMON_strcasechr(const char *s, char c);

SYSTEM_STATUS AVCU_COMMON_Init(void)
{
    return AVCU_API_STATUS_OK;
}

SYSTEM_STATUS AVCU_COMMON_CreateSem(SYSTEMUTIL_SYNC_Sem_t   *p_sem, unsigned int initial_val)
{
    SYSTEM_STATUS stat = AVCU_API_STATUS_OK;
    DIAG_DECLARE_FUNCTION("AVCU_COMMON_CreateSem");

#ifdef AVCU_STANDALONE
    int err=0;

    err = sem_init((sem_t *)p_sem, 0, initial_val);
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((err == 0), stat, AVCU_API_STATUS_FAILURE, ("failed to init semaphore, err=%#x", err));
#else
    stat = SYSTEMUTIL_SYNC_SemInit(p_sem, false, (uint32_t)initial_val);
    STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to init semaphore, stat=%#x", stat));
#endif
    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;

    return stat;
}

SYSTEM_STATUS AVCU_COMMON_DestroySem(SYSTEMUTIL_SYNC_Sem_t  *p_sem)
{
    SYSTEM_STATUS stat = AVCU_API_STATUS_OK;
    DIAG_DECLARE_FUNCTION("AVCU_COMMON_DestroySem");

#ifdef AVCU_STANDALONE
    int err=0;
    err = sem_destroy((sem_t *)p_sem);
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((err == 0), stat, AVCU_API_STATUS_FAILURE, ("failed to destroy semaphore, err=%#x", err));
#else
    stat = SYSTEMUTIL_SYNC_SemDestroy(p_sem);
    STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to destroy semaphore, stat=%#x", stat));
#endif

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;

    return stat;
}

SYSTEM_STATUS AVCU_COMMON_AcquireSem(SYSTEMUTIL_SYNC_Sem_t  *p_sem, uint32_t timeout)
{
#ifdef AVCU_STANDALONE
    int err=0;
    struct timespec ts={0};
#endif
    SYSTEM_STATUS stat = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_COMMON_AcquireSem");

    if(timeout == AVCU_COMMON_SEM_TIMEOUT_INVALID)
    {
#ifdef AVCU_STANDALONE
        do
        {
            err = sem_wait(p_sem);
            if(err != 0)
            {
                DIAG_LOG_INFO(gAvcuSegmentId, ("sem Exit blocking with errno=%d\n", errno));
            }
        /*lint -esym(960,12.4) Suppressing Misra warning 12.4 as errno has no side-effects. */
        }while((err != 0) && (errno == EINTR)); /*lint +esym(960,12.4) Re-enabling Misra warning 12.4. */
        COND_CHECK_ABORT_SET_ERR_REPORT_ERR((err == 0), stat, AVCU_API_STATUS_OS_FAILURE, ("failed to acquire semaphore, err=%#x, errno=%#x", err, errno));
#else
        stat = SYSTEMUTIL_SYNC_SemWait(p_sem);
        STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to acquire semaphore, stat=%#x", stat));
#endif
    }
    else
    {
#ifdef AVCU_STANDALONE
        err = clock_gettime(CLOCK_REALTIME, &ts);
        COND_CHECK_ABORT_SET_ERR_REPORT_ERR((err >= 0), stat, AVCU_API_STATUS_OS_FAILURE, ("failed to get system time, err=%#x, errno=%s", err, strerror(errno)));

        /* set seconds part of timeout */
        ts.tv_sec += ((time_t)timeout/(time_t)AVCU_COMMON_MS_TO_S);

        /* set nano seconds part timeout */
        ts.tv_nsec += (long)( (((long)timeout%AVCU_COMMON_MS_TO_S) * (AVCU_COMMON_NS_TO_S/AVCU_COMMON_MS_TO_S)) % AVCU_COMMON_NS_TO_S );
        ts.tv_sec += (long)( (((long)timeout%AVCU_COMMON_MS_TO_S) * (AVCU_COMMON_NS_TO_S/AVCU_COMMON_MS_TO_S)) / AVCU_COMMON_NS_TO_S );

        do
        {
            err = sem_timedwait(p_sem, &ts);
            if(err != 0)
            {
                DIAG_LOG_INFO(gAvcuSegmentId, ("sem Exit blocking with errno=%d\n", errno));
            }
        /*lint -esym(960,12.4) Suppressing Misra warning 12.4 as errno has no side-effects. */
        }while((err != 0) && (errno == EINTR)); /*lint +esym(960,12.4) Re-enabling Misra warning 12.4. */
#else
        stat = SYSTEMUTIL_SYNC_SemRelTimedWait(p_sem, timeout);
        STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to acquire semaphore, stat=%#x", stat));
#endif

        /*lint -esym(960,12.4) Suppressing Misra warning 12.4 as errno has no side-effects. */
#ifdef AVCU_STANDALONE
        if((err != 0) && (errno == ETIMEDOUT)) /*lint +esym(960,12.4) Re-enabling Misra warning 12.4. */
#else
        if (stat == SYSTEMUTIL_STATUS_TIMEDOUT)
#endif
        {
            /* errno ramains with its value till another error will happens,
               thus handle ETIMEDOUT only when (err != 0) */
            stat = AVCU_API_STATUS_OS_TIMEOUT;
            STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to acquire semaphore BY TIMEOUT"));
        }
        else
        {
#ifdef AVCU_STANDALONE
            COND_CHECK_ABORT_SET_ERR_REPORT_ERR((err == 0), stat, AVCU_API_STATUS_OS_FAILURE, ("failed to acquire semaphore, err=%#x, errno=%#x", err, errno));
#else
            STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to acquire semaphore, stat=%#x", stat));
#endif
        }
    }

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;

    return stat;
}

SYSTEM_STATUS AVCU_COMMON_ReleaseSem(SYSTEMUTIL_SYNC_Sem_t  *p_sem)
{
#ifdef AVCU_STANDALONE
    int err=0;
#endif
    SYSTEM_STATUS stat = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_COMMON_ReleaseSem");

#ifdef AVCU_STANDALONE
    err = sem_post(p_sem);
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((err == 0), stat, AVCU_API_STATUS_OS_FAILURE, ("failed to release semaphore, err=%#x, errno=%#x", err, errno));
#else
    stat = SYSTEMUTIL_SYNC_SemPost(p_sem);
    STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to release semaphore, stat=%#x", stat));
#endif

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;

    return stat;
}

SYSTEM_STATUS AVCU_COMMON_MutexInit(SYSTEMUTIL_THR_Mutex_t * pmutex)
{
#ifdef AVCU_STANDALONE
    int err=0;
#endif
    SYSTEM_STATUS stat = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_COMMON_MutexInit");

#ifdef AVCU_STANDALONE
    err = pthread_mutex_init((pthread_mutex_t *)pmutex, NULL);
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((err == 0), stat, AVCU_API_STATUS_FAILURE, ("failed to init mutex, err=%#x", err));
#else
    stat = SYSTEMUTIL_THR_MutexInit(pmutex, NULL, NULL);
    STAT_CHECK_ABORT_REPORT_ERR(stat, ("Failed to Initialise mutex, stat=%#x", stat));
#endif

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;

    return stat;
}

SYSTEM_STATUS AVCU_COMMON_MutexDestroy(SYSTEMUTIL_THR_Mutex_t * pmutex)
{
#ifdef AVCU_STANDALONE
    int err=0;
#endif
    SYSTEM_STATUS stat = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_COMMON_MutexDestroy");

#ifdef AVCU_STANDALONE
    err = pthread_mutex_destroy((pthread_mutex_t *)pmutex);
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((err == 0), stat, AVCU_API_STATUS_FAILURE, ("failed to init mutex, err=%#x", err));
#else
    stat = SYSTEMUTIL_THR_MutexDestroy(pmutex);
    STAT_CHECK_ABORT_REPORT_ERR(stat, ("Failed to Destroy mutex, stat=%#x", stat));
#endif

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;

    return stat;
}

SYSTEM_STATUS AVCU_COMMON_MutexLock(SYSTEMUTIL_THR_Mutex_t * pmutex)
{
#ifdef AVCU_STANDALONE
    int err=0;
#endif
    SYSTEM_STATUS stat = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_COMMON_MutexLock");

#ifdef AVCU_STANDALONE
    err = pthread_mutex_lock((pthread_mutex_t *)pmutex);
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((err == 0), stat, AVCU_API_STATUS_FAILURE, ("failed to lock mutex, err=%#x", err));
#else
    stat = SYSTEMUTIL_THR_MutexLock(pmutex);
    STAT_CHECK_ABORT_REPORT_ERR(stat, ("Failed to Lock mutex, stat=%#x", stat));
#endif

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;

    return stat;
}

SYSTEM_STATUS AVCU_COMMON_MutexTryLock(SYSTEMUTIL_THR_Mutex_t * pmutex)
{
#ifdef AVCU_STANDALONE
        int err=0;
#endif
        SYSTEM_STATUS stat = AVCU_API_STATUS_OK;

        DIAG_DECLARE_FUNCTION("AVCU_COMMON_MutexTryLock");

#ifdef AVCU_STANDALONE
        err = pthread_mutex_trylock((pthread_mutex_t *)pmutex);
        COND_CHECK_ABORT_SET_ERR_REPORT_ERR((err == 0), stat, AVCU_API_STATUS_FAILURE, ("mutex trylock failed, err=%#x", err));
#else
        stat = SYSTEMUTIL_THR_MutexTrylock(pmutex);
        STAT_CHECK_ABORT_REPORT_ERR(stat, ("mutex trylock Failed, stat=%#x", stat));
#endif

        stat = AVCU_API_STATUS_OK;
        EXCEPTION_HANDLER;

        return stat;
}

SYSTEM_STATUS AVCU_COMMON_MutexUnlock(SYSTEMUTIL_THR_Mutex_t * pmutex)
{
#ifdef AVCU_STANDALONE
    int err=0;
#endif
    SYSTEM_STATUS stat = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_COMMON_MutexUnlock");

#ifdef AVCU_STANDALONE
    err = pthread_mutex_unlock((pthread_mutex_t *)pmutex);
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((err == 0), stat, AVCU_API_STATUS_FAILURE, ("failed to lock mutex, err=%#x", err));
#else
    stat = SYSTEMUTIL_THR_MutexUnlock(pmutex);
    STAT_CHECK_ABORT_REPORT_ERR(stat, ("Failed to Lock mutex, stat=%#x", stat));
#endif

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;

    return stat;
}

SYSTEM_STATUS AVCU_COMMON_CondInit(SYSTEMUTIL_SYNC_Cond_t * pcond)
{
#ifdef AVCU_STANDALONE
    int err=0;
#endif
    SYSTEM_STATUS stat = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_COMMON_CondInit");

#ifdef AVCU_STANDALONE
    err = pthread_cond_init((pthread_cond_t *)pcond, NULL);
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((err == 0), stat, AVCU_API_STATUS_FAILURE, ("failed to init cond, err=%#x", err));
#else
    stat = SYSTEMUTIL_SYNC_CondInit(pcond, false);
    STAT_CHECK_ABORT_REPORT_ERR(stat, ("Failed to Initialise cond, stat=%#x", stat));
#endif

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;

    return stat;
}

SYSTEM_STATUS AVCU_COMMON_CondDestroy(SYSTEMUTIL_SYNC_Cond_t * pcond)
{
#ifdef AVCU_STANDALONE
    int err=0;
#endif
    SYSTEM_STATUS stat = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_COMMON_CondDestroy");

#ifdef AVCU_STANDALONE
    err = pthread_cond_destroy((pthread_cond_t *)pcond);
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((err == 0), stat, AVCU_API_STATUS_FAILURE, ("failed to destroy cond, err=%#x", err));
#else
    stat = SYSTEMUTIL_SYNC_CondDestroy(pcond);
    STAT_CHECK_ABORT_REPORT_ERR(stat, ("Failed to Destroy cond, stat=%#x", stat));
#endif

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;

    return stat;
}

SYSTEM_STATUS AVCU_COMMON_CondTimedWait(SYSTEMUTIL_SYNC_Cond_t * pcond,
                                        SYSTEMUTIL_THR_Mutex_t * pmutex,
                                        uint32_t timeout_ms)
{
    SYSTEM_STATUS stat = AVCU_API_STATUS_OK;
#ifdef AVCU_STANDALONE
    int err=0;
    struct timespec ts={0};
#else
    SYSTEMUTIL_SYNC_timespec abs_timeout;
#endif

    DIAG_DECLARE_FUNCTION("AVCU_COMMON_CondTimedWait");

#ifdef AVCU_STANDALONE
    err = clock_gettime(CLOCK_REALTIME, &ts);
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((err >= 0), stat, AVCU_API_STATUS_OS_FAILURE, ("failed to get system time, err=%#x, errno=%s", err, strerror(errno)));

    /* set seconds part of timeout */
    ts.tv_sec += ((time_t)timeout_ms/(time_t)AVCU_COMMON_MS_TO_S);

    /* set nano seconds part timeout */
    ts.tv_nsec += (long)( (((long)timeout_ms%AVCU_COMMON_MS_TO_S) * (AVCU_COMMON_NS_TO_S/AVCU_COMMON_MS_TO_S)) % AVCU_COMMON_NS_TO_S );
    ts.tv_sec += (long)( (((long)timeout_ms%AVCU_COMMON_MS_TO_S) * (AVCU_COMMON_NS_TO_S/AVCU_COMMON_MS_TO_S)) / AVCU_COMMON_NS_TO_S );

    err = pthread_cond_timedwait((pthread_cond_t *)pcond, (pthread_mutex_t *)pmutex, &ts);

#else
    if (SYSTEMUTIL_SYNC_GetTime(&abs_timeout) == SYSTEMUTIL_STATUS_OK)
    {
      /* set seconds part of timeout */
      abs_timeout.tv_sec += ((time_t)timeout_ms/(time_t)AVCU_COMMON_MS_TO_S);

      /* set nano seconds part timeout */
      abs_timeout.tv_nsec += (long)( (((long)timeout_ms%AVCU_COMMON_MS_TO_S) * (AVCU_COMMON_NS_TO_S/AVCU_COMMON_MS_TO_S)) % AVCU_COMMON_NS_TO_S );
      abs_timeout.tv_sec += (long)( (((long)timeout_ms%AVCU_COMMON_MS_TO_S) * (AVCU_COMMON_NS_TO_S/AVCU_COMMON_MS_TO_S)) / AVCU_COMMON_NS_TO_S );

      stat = SYSTEMUTIL_SYNC_CondTimedWait(pcond, pmutex, &abs_timeout);
  }
#endif

#ifdef AVCU_STANDALONE
    if((err != 0) && (errno == ETIMEDOUT)) /*lint +esym(960,12.4) Re-enabling Misra warning 12.4. */
#else
    if (stat == SYSTEMUTIL_STATUS_TIMEDOUT)
#endif
    {
        /* errno ramains with its value till another error will happens,
       thus handle ETIMEDOUT only when (err != 0) */
        stat = AVCU_API_STATUS_OS_TIMEOUT;
        STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to wait on conditional BY TIMEOUT"));
    }
    else
    {
#ifdef AVCU_STANDALONE
        COND_CHECK_ABORT_SET_ERR_REPORT_ERR((err == 0), stat, AVCU_API_STATUS_OS_FAILURE, ("failed to wait on conditional, err=%#x, errno=%#x", err, errno));
#else
        STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to wait on conditional semaphore, stat=%#x", stat));
#endif
    }

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;

    return stat;
}

SYSTEM_STATUS AVCU_COMMON_CondSignal(SYSTEMUTIL_SYNC_Cond_t * pcond)
{
    SYSTEM_STATUS stat = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_COMMON_CondSignal");

#ifdef AVCU_STANDALONE
    int err=0;

    err = pthread_cond_signal((pthread_cond_t *)pcond);
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((err == 0), stat, AVCU_API_STATUS_FAILURE, ("failed to signal cond, err=%#x", err));
#else
    stat = SYSTEMUTIL_SYNC_CondSignal(pcond);
    STAT_CHECK_ABORT_REPORT_ERR(stat, ("Failed to Signal cond, stat=%#x", stat));
#endif

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;

    return stat;
}

/*
Find sub_str in str, while case sensitive ignored
*/
char* AVCU_COMMON_strcasestr(const char *str, const char *sub_str)
{
    uint32_t substrlen = 0U;
    char *str_occurrence = NULL;

    /* Sanity check for sub_str string */
    if (*sub_str == '\0')
    {
        str_occurrence = (char *)str;
    }

    substrlen = strlen(sub_str);
    while((str != NULL) && (str_occurrence == NULL))
    {
        str = AVCU_COMMON_strcasechr(str, *sub_str);
        if(str != NULL)
        {
            if (strncasecmp(str, sub_str, substrlen) == 0)
            {
                str_occurrence = (char *)str;
                break;
            }
            else
            {
                ++str;
            }
        }
    }

    return str_occurrence;
}

/*
 Convert given char c to lower case
*/
static char AVCU_COMMON_tolower(char c)
{
    if(('A' <= c) && (c <= 'Z'))
    {
        /* If it is an alphabetic character, return its lower case */
        c = 'a' + (c - 'A');
    }
    return c;
}

/*
 Find first occurrance of given char c in string s
 Note : string s MUST be NULL termintated
*/
static char* AVCU_COMMON_strcasechr(const char *s, char c)
{
    char *c_occurrence = NULL;
    char current_c = ' ';
    char lower_c = AVCU_COMMON_tolower(c);

    /*
      Search for character c in string s
      In the end of the loop, s will point to
        The first occurrance of c in s
        Or to the end of s string it if not exists inside
    */
    while((*s) != '\0')
    {
        current_c = AVCU_COMMON_tolower(*s);
        if(current_c == lower_c)
        {
            /* c caracter found, set return string variable, and exit loop */
            c_occurrence = (char *)s;
            break;
        }
        else
        {
            /* move to the next character in string s */
            s++;
        }
    }

    return c_occurrence;
 }

/* @brief Dump the data at address <addr> for size <length> */
void AVCU_COMMON_hexdump(char *desc, const uint8_t *buffer, uint32_t length)
{
    uint32_t buffer_index = 0;
    char temp_buffer[64] = {0};
    char *p_temp_buffer = temp_buffer;

    DIAG_DECLARE_FUNCTION("AVCU_COMMON_hexdump");

    DIAG_LOG_INFO(gAvcuSegmentId, ("%s, buffer %#x Length: %d", desc, buffer, length));

    for(buffer_index = 0; buffer_index < length; buffer_index++)
    {
        if((buffer_index != 0) && (buffer_index % 16 == 0))
        {
            DIAG_LOG_INFO(gAvcuSegmentId, ("%s", temp_buffer));

            memset(temp_buffer, 0, sizeof(temp_buffer));
            p_temp_buffer = temp_buffer;
        }
        p_temp_buffer += snprintf(p_temp_buffer, 64, "%02X ", buffer[buffer_index]);

    }

    if(p_temp_buffer != temp_buffer)
    {
        DIAG_LOG_INFO(gAvcuSegmentId, ("%s", temp_buffer));
    }
}

/**
 * @brief if ABR provides 15-bit stream_id for HLS then As per MPEG standard conversion is required to get 13-bit value.
 * @param[in] abr_stream_id   stream id value from abr refreshstream
 * @param[return] 13-bit converted stream_id.
 */
uint32_t get_ABR_to_MW_StreamId(uint16_t abr_stream_id){
    DIAG_DECLARE_FUNCTION("getABRtoMWStreamId");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);
    uint32_t stream_id = AVCU_API_STREAM_ID_ILLEGAL;
    //TBD to avoid duplicate pids if HLS TS content PMT has same pids as stream_id in range of 0x0000-0x1FFF
    if(abr_stream_id & 0x4000){
        uint32_t factor = abr_stream_id % 0x4000;
        stream_id = 0x1FFF - factor;
        DIAG_LOG_INFO(gAvcuSegmentId, ("using mapped Stream_id: %u", stream_id));
    }else{
        stream_id = abr_stream_id;
    }
    return stream_id;
}

#if defined(AVCU_DEBUG_TO_FILE) || defined(DASH_DEBUG_WITH_PRINTF)
const char* abr_wrapper_get_abr_position_to_string(const enum ABR_POSITION_TYPE abr_position_type)
{
    switch(abr_position_type)
    {
        case ABR_POSITION_INVALID:
            return "ABR_POSITION_INVALID";
        case ABR_POSITION_START_POINT:
            return "ABR_POSITION_START_POINT";
        case ABR_POSITION_END_POINT:
            return "ABR_POSITION_END_POINT";
        case ABR_POSITION_RELATIVE:
            return "ABR_POSITION_RELATIVE";
        case ABR_POSITION_REVIEW_BUFFER_START:
            return "ABR_POSITION_REVIEW_BUFFER_START";
        case ABR_POSITION_RESTART:
            return "ABR_POSITION_RESTART";
        default:
            return "ABR_POSITION_INVALID";
    }
}

const char* abr_wrapper_get_abr_status_to_string(const enum ABR_STATUS abr_status)
{
    switch(abr_status)
    {
        case ABR_STATUS_NOT_A_PROBLEM:
            return "ABR_STATUS_NOT_A_PROBLEM";
        case ABR_STATUS_BANDWIDTH_TOO_LOW:
            return "ABR_STATUS_BANDWIDTH_TOO_LOW";
        case ABR_STATUS_BANDWIDTH_OK:
            return "ABR_STATUS_BANDWIDTH_OK";
        case ABR_STATUS_POINTER_DOWNLOAD_TIMEOUT:
            return "ABR_STATUS_POINTER_DOWNLOAD_TIMEOUT";
        case ABR_STATUS_POINTER_DOWNLOAD_NO_CONNECTION:
            return "ABR_STATUS_POINTER_DOWNLOAD_NO_CONNECTION";
        case ABR_STATUS_POINTER_NOT_FOUND:
            return "ABR_STATUS_POINTER_NOT_FOUND";
        case ABR_STATUS_MALFORMED_URI:
            return "ABR_STATUS_MALFORMED_URI";
        case ABR_STATUS_BUFFER_IS_EMPTY:
            return "ABR_STATUS_BUFFER_IS_EMPTY";
        case ABR_STATUS_BUFFER_HAS_DATA:
            return "ABR_STATUS_BUFFER_HAS_DATA";
        case ABR_STATUS_NO_SUITABLE_BITRATES_AVAILABLE:
            return "ABR_STATUS_NO_SUITABLE_BITRATES_AVAILABLE";
        case ABR_STATUS_CONTENT_NOT_DECRYPTED:
            return "ABR_STATUS_CONTENT_NOT_DECRYPTED";
        case ABR_STATUS_BANDWIDTH_STARVATION:
            return "ABR_STATUS_BANDWIDTH_STARVATION";
        case ABR_STATUS_POINTER_FILE_CORRUPT:
            return "ABR_STATUS_POINTER_FILE_CORRUPT";
        case ABR_STATUS_DOWNLOAD_COMPLETE:
            return "ABR_STATUS_DOWNLOAD_COMPLETE";
        case ABR_STATUS_DOWNLOAD_UNABLE_TO_PERSIST_MANIFEST:
            return "ABR_STATUS_DOWNLOAD_UNABLE_TO_PERSIST_MANIFEST";
        case ABR_STATUS_DOWNLOAD_MANIFEST_FILE_CORRUPT:
            return "ABR_STATUS_DOWNLOAD_MANIFEST_FILE_CORRUPT";
        case ABR_STATUS_DOWNLOAD_UNABLE_TO_PERSIST_SEGMENT:
            return "ABR_STATUS_DOWNLOAD_UNABLE_TO_PERSIST_SEGMENT";
        case ABR_STATUS_OBJECT_NOT_AVAILABLE:
            return "ABR_STATUS_OBJECT_NOT_AVAILABLE";
        case ABR_STATUS_DOWNLOAD_NETWORK_UNAVAILABLE:
            return "ABR_STATUS_DOWNLOAD_NETWORK_UNAVAILABLE";
        case ABR_STATUS_PTR_PROXY_AUTHENTICATION_FAILED:
            return "ABR_STATUS_PTR_PROXY_AUTHENTICATION_FAILED";
        case ABR_STATUS_PTR_SERVER_AUTHENTICATION_FAILED:
            return "ABR_STATUS_PTR_SERVER_AUTHENTICATION_FAILED";
        case ABR_STATUS_OBJECT_PROXY_AUTHENTICATION_FAILED:
            return "ABR_STATUS_OBJECT_PROXY_AUTHENTICATION_FAILED";
        case ABR_STATUS_OBJECT_SERVER_AUTHENTICATION_FAILED:
            return "ABR_STATUS_OBJECT_SERVER_AUTHENTICATION_FAILED";
        case ABR_STATUS_DOWNLOAD_OBJECT_TIMEOUT:
            return "ABR_STATUS_DOWNLOAD_OBJECT_TIMEOUT";
        case ABR_STATUS_EVENT_EXPIRED:
            return "ABR_STATUS_EVENT_EXPIRED";
        case ABR_STATUS_UNSUPPORTED_SEEK_OPERATION:
            return "ABR_STATUS_UNSUPPORTED_SEEK_OPERATION";
        case ABR_STATUS_DOWNLOAD_FAILED_INSUFFICENT_MEMORY:
            return "ABR_STATUS_DOWNLOAD_FAILED_INSUFFICENT_MEMORY";
        case ABR_STATUS_DOWNLOAD_BLOCKED_TOO_MUCH_DATA:
            return "ABR_STATUS_DOWNLOAD_BLOCKED_TOO_MUCH_DATA";
        case ABR_STATUS_QUERY_URI_COMPLETE:
            return "ABR_STATUS_QUERY_URI_COMPLETE";
        case ABR_STATUS_PLAYLIST_LAST_SEGMENT_PDT_REGRESSION:
            return "ABR_STATUS_PLAYLIST_LAST_SEGMENT_PDT_REGRESSION";
        case ABR_STATUS_PLAYLIST_LAST_SEGMENT_SEQUENCE_REGRESSION:
            return "ABR_STATUS_PLAYLIST_LAST_SEGMENT_SEQUENCE_REGRESSION";
        default:
            return "ABR_STATUS_INVALID";
    }
}

const char * getStreamTypeToStream(int stream_type){
    DIAG_DECLARE_FUNCTION("getStreamTypeToStream");

    switch(stream_type){
        case AVCU_API_STREAM_TYPE_VIDEO:
            return "VIDEO";
        case AVCU_API_STREAM_TYPE_AUDIO:
            return "AUDIO";
        case AVCU_API_STREAM_TYPE_SUBTITLE:
            return "SUBTITLE";
        case AVCU_API_STREAM_TYPE_UNDEF:
        case AVCU_API_STREAM_TYPE_LAST:
            return "INVALID";
    }
}

const char * getAbrStreamTypeToStream(ABR_STREAM_TYPE stream_type){
    DIAG_DECLARE_FUNCTION("getAbrStreamTypeToStream");

    switch(stream_type){
        case ABR_STREAM_AUDIO:
            return "AUDIO";
        case ABR_STREAM_VIDEO:
            return "VIDEO";
        case ABR_STREAM_SUBTITLE:
            return "SUBTITLE";
        case ABR_STREAM_TYPE_MAX:
            return "INVALID";
    }
}
#endif
