// Copyright 2014 Cisco Systems. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Overriding time related APIs like clock_gettime(), gettimeofday(), etc to
// to take the time from the MW shared memory instead of system time. MW shared
// memory will be updated when a new TDT/TOT table is available from headend.
// If MW shared memory is not available, it would fallback to the default glibc
// implementation to read system time.

#include <dlfcn.h>
#include <unistd.h>
#include <stdint.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <stdio.h>
#include <malloc.h>
#include <time.h>
#include <sys/time.h>
#include <string.h>
#include <pthread.h>
#include <errno.h>
#include <semaphore.h>
#include <cstdlib>
#include <iostream>


/* Set __DEBUG__ to enable debug logs */
#define __DEBUG__ 0
#define LOG_ASSERT(cond, msg) \
    {if(!cond){ std::cout << "ERROR!!!: " << msg << std::endl; }}
#define LOG \
    if(!__DEBUG__) {} \
    else std::cout

#define SECONDS_PER_DAY   (60 * 60 * 24)
#define MJD_01JAN1970     (40587)   //Modified Julian Date representation
#define FIRSTJAN1900      (15020)   //MJD for 1 Jan 1900
#define FIRSTMAR          (31 + 28)
#define FOURYEARS         ((365*4)+1)
/* CLOCK_REALTIME_COARSE is not defined in system headers. But is
 * supported by kernel. NodeJs prefers to use CLOCK_REALTIME_COARSE
 * over CLOCK_REALTIME
 */
#define CLOCK_REALTIME_COARSE   5



/* Shared memory structure used by middleware */
/* TODO: Make sure the same structure is used on both the sides.
 * It has to be in separate header file, which has to be included by both
 * browser as well as m/w processes.
 */
#ifdef ENABLE_LP64_SUPPORT
typedef struct {
    uint32_t utc_time;
    uint32_t local_time;
    uint32_t dst_change_timestamp;
    uint32_t is_time_available;
    uint32_t  milli_seconds_offset;
    int32_t  offset;
    int32_t  next_offset;
} MiddlewareTime;
#else
typedef struct {
    uint32_t utc_time;
    uint32_t local_time;
    uint32_t dst_change_timestamp;
    uint32_t is_time_available;
    int  milli_seconds_offset;
    int  offset;
    int  next_offset;
} MiddlewareTime;
#endif /* ENABLE_LP64_SUPPORT */

/* Typedef of overridden libc & pthread function pointers */
typedef int (*PthreadCondTimedwaitFunction)(pthread_cond_t* cond,
                                           pthread_mutex_t* mutex,
                                           const struct timespec* abstime);
typedef int (*ClockGetTimeFunction)(clockid_t clk_id,
                                    struct timespec* tp);
typedef int (*GettimeofdayFunction)(struct timeval* tv,
                                    struct timezone* tz);
typedef time_t (*TimeFunction)(time_t* tloc);
typedef struct tm* (*GmtimeRFunction)(const time_t* timep,
                                      struct tm* result);
typedef struct tm* (*GmtimeFunction)(const time_t* timep);
typedef struct tm* (*LocaltimeFunction)(const time_t* timep);
typedef struct tm* (*LocaltimeRFunction)(const time_t* timep,
                                         struct tm* result);



/* pointers of overridden libc & pthread functions */
PthreadCondTimedwaitFunction g_pthread_cond_timedwait;
ClockGetTimeFunction g_libc_clock_gettime;
GettimeofdayFunction g_libc_gettimeofday;
TimeFunction g_libc_time;
GmtimeRFunction g_libc_gmtime_r;
GmtimeFunction g_libc_gmtime;
LocaltimeFunction g_libc_localtime;
LocaltimeRFunction g_libc_localtime_r;

/* Execution delay in sec. to reach our overidden function at worst case */
const uint32_t kMaxLatency = 30;
const uint32_t kDaysInMonth[] =
    {31, 30, 31, 30, 31, 31, 30, 31, 30, 31, 31, 29};
/*  Mar Apr May Jun Jul Aug Sep Oct Nov Dec Jan Feb */

/* Shared memory variable to read current time information */
MiddlewareTime const volatile* g_mpf_shared_time_info = NULL;

/* Guard variable to ensure module is initialized once per process */
pthread_once_t g_libc_funcs_guard = PTHREAD_ONCE_INIT;

/* Note: localtime() and gmtime() call needs to return a struct tm pointer.
 * These functions are not threadsafe and original libc/misc/time/time.c
 * implimentation is similar to the one below.
 *
 * Global shared by gmtime() and localtime()
 */
struct tm g_local_time;




/*********************** Utility function declaration *************************/
static inline bool IsMwTimeAvailable(void);
static int SharedMemoryInit(void);
static void InitMiddlewareTime(void);
static int UserToSystemWaitableTime(const struct timespec* user_abstime,
                                    struct timespec* system_abstime);
static void MjdToYMDWDYD(uint32_t mjd,
                         uint32_t* year,
                         uint8_t* month,
                         uint8_t* day,
                         uint8_t* weekday,
                         uint32_t* yearday);
static int ConvertTimeStampToAnsiTime(uint32_t time_stamp,
                                      struct tm* ansi_time);

/********************** Overridden function declaration ***********************/
__attribute__ ((__visibility__("default")))
int pthread_cond_timedwait(pthread_cond_t* cond,
            pthread_mutex_t* mutex,
            const struct timespec* abstime) __asm__("pthread_cond_timedwait");

__attribute__ ((__visibility__("default")))
int clock_gettime(clockid_t clk_id,
                  struct timespec* tp) __asm__("clock_gettime");

__attribute__ ((__visibility__("default")))
int gettimeofday(struct timeval* tv,
                 struct timezone* tz) throw () __asm__("gettimeofday");

__attribute__ ((__visibility__("default")))
time_t time(time_t* tloc) __asm__("time");

__attribute__ ((__visibility__("default")))
struct tm* gmtime_r(const time_t* timep,
                    struct tm* result) __asm__("gmtime_r");

__attribute__ ((__visibility__("default")))
struct tm* gmtime(const time_t* timep,
                  struct tm* result) __asm__("gmtime");

__attribute__ ((__visibility__("default")))
struct tm* localtime(const time_t* timep) __asm__("localtime");

__attribute__ ((__visibility__("default")))
struct tm* localtime_r(const time_t* timep,
                       struct tm* result) __asm__("localtime_r");





/********************** Utility functions implementatios **********************/
static inline bool IsMwTimeAvailable() {
    return g_mpf_shared_time_info && g_mpf_shared_time_info->is_time_available;
}

static int SharedMemoryInit() {
    const char* kShmName = "CMCF_Time_Information";
    bool status = false;

    const char* kUseLinuxTime = getenv("CTAP_USE_LINUX_TIME");
    if (!kUseLinuxTime || kUseLinuxTime[0] != '1') {
        int fd = shm_open(kShmName,
                O_RDONLY,
                S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IWGRP |
                S_IXGRP | S_IROTH | S_IWOTH | S_IXOTH);
        if (fd == -1) {
            LOG << "Failed to open " << kShmName << "\n";
        } else {
            void* memory =
                mmap(0, sizeof(MiddlewareTime), PROT_READ, MAP_SHARED, fd, 0);
            if (MAP_FAILED == memory) {
                close(fd);
                LOG << "mmap failed, closing the fd: " << fd << "\n";
            } else {
                g_mpf_shared_time_info = static_cast<MiddlewareTime*>(memory);
                status = true;
                LOG << "Shared memory has been created: " << kShmName << "\n";
            }
        }
    }
    return status;
}

static void InitMiddlewareTime() {
    SharedMemoryInit();

    // Library functions
    g_pthread_cond_timedwait =
        (PthreadCondTimedwaitFunction) dlsym(RTLD_NEXT, "pthread_cond_timedwait");
    LOG_ASSERT((g_pthread_cond_timedwait != NULL),
            "Failed to get pthread_cond_timedwait() function ptr using dlsym()");

    g_libc_clock_gettime =
        (ClockGetTimeFunction) dlsym(RTLD_NEXT, "clock_gettime");
    LOG_ASSERT((g_libc_clock_gettime != NULL),
            "Failed to get clock_gettime() function ptr using dlsym()");

    g_libc_gettimeofday = (GettimeofdayFunction) dlsym(RTLD_NEXT, "gettimeofday");
    LOG_ASSERT((g_libc_gettimeofday != NULL),
            "Failed to get gettimeofday() function ptr using dlsym()");

    g_libc_time = (TimeFunction) dlsym(RTLD_NEXT, "time");
    LOG_ASSERT((g_libc_time != NULL),
            "Failed to get time() function ptr using dlsym()");

    g_libc_gmtime_r = (GmtimeRFunction) dlsym(RTLD_NEXT, "gmtime_r");
    LOG_ASSERT((g_libc_gmtime_r != NULL),
            "Failed to get gmtime_r() function ptr using dlsym()");

    g_libc_gmtime = (GmtimeFunction) dlsym(RTLD_NEXT, "gmtime");
    LOG_ASSERT((g_libc_gmtime != NULL),
            "Failed to get gmtime() function ptr using dlsym()");

    g_libc_localtime = (LocaltimeFunction) dlsym(RTLD_NEXT, "localtime");
    LOG_ASSERT((g_libc_localtime != NULL),
            "Failed to get localtime() function ptr using dlsym()");

    g_libc_localtime_r = (LocaltimeRFunction) dlsym(RTLD_NEXT, "localtime_r");
    LOG_ASSERT((g_libc_localtime_r != NULL),
            "Failed to get localtime_r() function ptr using dlsym()");
}

/* This function first calculates the offset and then adds the same to
 * System time.
 * offset = (user_time - Curr MW time)
 * offset > 0 :Send   System_time + offset.
 * 0ffset <= 0 : TIMEOUT ERROR
 * offset < ( 30, Latecy) In this case return the value passed. As
 * user would have passed the System Time base value ( from 1970)
 */
static int UserToSystemWaitableTime(const struct timespec* user_abstime,
                                    struct timespec* system_abstime) {
    if (IsMwTimeAvailable()) {
        struct timeval libc_tv;
        struct timezone tz;
        uint32_t utc_time = g_mpf_shared_time_info->utc_time;
        uint32_t ms_offset = g_mpf_shared_time_info->milli_seconds_offset;

        // Check for invalid user_abstime. tv_nsec is "long"
        // This is taken from libc implementation
        if (user_abstime->tv_nsec < 0 || user_abstime->tv_nsec >= 1000000000)
            return EINVAL;

        g_libc_gettimeofday(&libc_tv, &tz);

        if (((uint32_t)user_abstime->tv_sec >= utc_time)) {
            if (((uint32_t)user_abstime->tv_sec == utc_time) &&
                    (user_abstime->tv_nsec <= libc_tv.tv_usec * 1000)) {
                // Passed time is a middleware time, but we have already timed out
                return ETIMEDOUT;
            } else {
                // Passed time is a middleware time, so get the delta and add the delta
                // with the linux time
                int tv_nsec_delta;
                time_t tv_sec_delta;
                tv_sec_delta = user_abstime->tv_sec - utc_time;
                tv_nsec_delta = user_abstime->tv_nsec - (ms_offset * 1000000);
                system_abstime->tv_sec = libc_tv.tv_sec + tv_sec_delta;
                system_abstime->tv_nsec = (libc_tv.tv_usec * 1000) + tv_nsec_delta;
            }
        } else if ((utc_time - user_abstime->tv_sec) <= kMaxLatency) {
            // Passed time is a middleware time, but we have already timedout due to
            // exucution latency to reach this function
            return ETIMEDOUT;
        } else {
            // Passed time is linux time, so dont convert it
            system_abstime->tv_sec = user_abstime->tv_sec;
            system_abstime->tv_nsec = user_abstime->tv_nsec;
        }
    } else {
        // Time info isnt available with us, so assume that we are operating on
        // linux time
        system_abstime->tv_sec = user_abstime->tv_sec;
        system_abstime->tv_nsec = user_abstime->tv_nsec;
    }

    return 0;
}

static void MjdToYMDWDYD(uint32_t mjd,
                         uint32_t* year,
                         uint8_t* month,
                         uint8_t* day,
                         uint8_t* weekday,
                         uint32_t* yearday) {
    uint32_t temp, temp2;
    uint32_t tmpmjd = mjd;

    tmpmjd -= FIRSTJAN1900;
    tmpmjd -= FIRSTMAR;        // adjust to make things easier
    temp = tmpmjd / FOURYEARS;
    tmpmjd -= temp * FOURYEARS;

    if ((*year = tmpmjd/365) > 3) {
        *year = 3;
    }

    tmpmjd = tmpmjd - (*year * 365);
    *year += temp * 4;

    for (temp = 0; temp < 12; temp++) {
        if (tmpmjd < kDaysInMonth[temp]) {
            break;
        } else {
            tmpmjd -= kDaysInMonth[temp];
        }
    }

    *day = (uint8_t)(tmpmjd + 1);
    if ((temp += 3) > 12) {
        temp -= 12;
        (*year)++;
    }

    // months from 0  for compatibility with struct tm
    *month = ((uint8_t)temp - 1);

    // calculate wday this is calculated using the DVB spec Annex C formulae
    // NB: the DVB spec states wday to be between 1 and 7, and ANSI spec
    // between 0 and 6
    *weekday  = ((mjd + 2) %7) + 1;
    if ( *weekday == 7 ) {
        *weekday = 0;  // ANSI states Sunday as 0, not seven as in DVB spec
    }

    // equation for calculating mjd from year Y, month M, date D is:
    // if M = 1 or M = 2 then L = 1; else L = 0
    // MJD=14956 + D + int[(Y-L) * 365.25] + int[(M + 1 + (L*12)) * 30.6001]

    // to calc the day of year, calc the MJD for the 1st Jan XXXX
    // and subtract this from the current MJD for year XXXX
    temp = ((*year - 1) * 36525) / 100;
    temp2 = ((1 + 1 + (1 * 12)) * 306001) / 10000;
    temp = temp + 14956 + 1 + temp2;

    *yearday = mjd - temp;
}

static int ConvertTimeStampToAnsiTime(uint32_t time_stamp,
                                      struct tm* ansi_time) {
    uint32_t year;
    uint32_t yday;
    uint8_t month;
    uint8_t day;
    uint8_t wday;
    uint32_t mjd, mutc;

    mjd = (time_stamp / SECONDS_PER_DAY) + MJD_01JAN1970;
    mutc = time_stamp % SECONDS_PER_DAY;
    ansi_time->tm_sec = (uint8_t)(mutc % 60);  // changes time
    ansi_time->tm_min = (uint8_t)((mutc % 3600) / 60);
    ansi_time->tm_hour = (uint8_t)(mutc / 3600);

    // calculate year/month/day/weekday/yearday from mjd
    MjdToYMDWDYD(mjd, &year, &month, &day, &wday, &yday);
    ansi_time->tm_mday = day;
    ansi_time->tm_mon  = month;
    ansi_time->tm_year = year;
    ansi_time->tm_wday = wday;
    ansi_time->tm_yday = yday;
    ansi_time->tm_isdst = -1;  // -1 indicates information not available
    ansi_time->tm_gmtoff = g_mpf_shared_time_info->offset;
    ansi_time->tm_zone = "";  // This info isnt available from middleware

    return 1;
}




/********************* Overridden function implementation *********************/

/****************** Overridding sem_timedwait() **********************/
/* Note: Exprimented with overridding sem_timedwait() also. Since this function
 * uses gettimeofday() internally (end up with our implementation), so it will
 * use middleware time to calculate the time delta. so we no need to override
 * this function.
 */

/****************** Overridding pthread_cond_timedwait() **********************/
__attribute__ ((__visibility__("default")))
int pthread_cond_timedwait(pthread_cond_t* cond,
            pthread_mutex_t* mutex,
            const struct timespec* abstime) {
    struct timespec target_time;
    pthread_once(&g_libc_funcs_guard, InitMiddlewareTime);
    int err = UserToSystemWaitableTime(abstime, &target_time);
    if (err)
        return err;

    return g_pthread_cond_timedwait(cond, mutex, &target_time);
}


/*********************** Overridding clock_gettime() **************************/
__attribute__ ((__visibility__("default")))
int clock_gettime(clockid_t clk_id,
                  struct timespec* tp) {

    pthread_once(&g_libc_funcs_guard, InitMiddlewareTime);

    if (((clk_id == CLOCK_REALTIME) || (clk_id == CLOCK_REALTIME_COARSE)) &&
        IsMwTimeAvailable()) {
        tp->tv_sec = g_mpf_shared_time_info->utc_time;
        tp->tv_nsec = g_mpf_shared_time_info->milli_seconds_offset * 1000000;
        return 0;
    } else {
        // Use default libc implementation
        return g_libc_clock_gettime(clk_id, tp);
    }
}

/*********************** Overridding gettimeofday() ***************************/
__attribute__ ((__visibility__("default")))
int gettimeofday(struct timeval* tv,
                 struct timezone* tz) throw (){
    int status = -1;

    pthread_once(&g_libc_funcs_guard, InitMiddlewareTime);

    if (IsMwTimeAvailable()) {
        if (tv != NULL) {
            tv->tv_sec = g_mpf_shared_time_info->utc_time;
            tv->tv_usec = g_mpf_shared_time_info->milli_seconds_offset * 1000;
            status = 0;
        }
        return status;
    } else {  // Use default implementation
        return g_libc_gettimeofday(tv, tz);
    }
}

/*************************** Overridding time() *******************************/
__attribute__ ((__visibility__("default")))
time_t time(time_t* tloc) {
    time_t l_time = 0;

    pthread_once(&g_libc_funcs_guard, InitMiddlewareTime);

    if (IsMwTimeAvailable()) {
        l_time = g_mpf_shared_time_info->utc_time;
        if (tloc) {
            *tloc = l_time;
        }
        return l_time;
    } else {  // Use default libc implementation
        return g_libc_time(tloc);
    }
}

/************************* Overridding gmtime_r() *****************************/
__attribute__ ((__visibility__("default")))
struct tm* gmtime_r(const time_t* timep,
                    struct tm* result) {

    pthread_once(&g_libc_funcs_guard, InitMiddlewareTime);

    if (IsMwTimeAvailable()) {
        if (timep && result) {
            ConvertTimeStampToAnsiTime(*timep, result);
        }
        return result;
    } else {
        // Use default libc implementation
        return g_libc_gmtime_r(timep, result);
    }
}

/************************* Overridding gmtime() *******************************/
__attribute__ ((__visibility__("default")))
struct tm* gmtime(const time_t* timep,
                  struct tm* result) {

    pthread_once(&g_libc_funcs_guard, InitMiddlewareTime);

    if (IsMwTimeAvailable()) {
        if (timep) {
            ConvertTimeStampToAnsiTime(*timep, &g_local_time);
        }
        return &g_local_time;
    } else {
        // Use default libc implementation
        return g_libc_gmtime(timep);
    }
}

/************************* Overridding localtime() ****************************/
__attribute__ ((__visibility__("default")))
struct tm* localtime(const time_t* timep) {

    pthread_once(&g_libc_funcs_guard, InitMiddlewareTime);

    if (IsMwTimeAvailable()) {
        time_t time = *timep;
        time += g_mpf_shared_time_info->offset;
        ConvertTimeStampToAnsiTime((uint32_t)time, &g_local_time);
        return &g_local_time;
    } else {
        // Use default libc implementation
        return g_libc_localtime(timep);
    }
}

/************************* Overridding localtime_r() **************************/
__attribute__ ((__visibility__("default")))
struct tm* localtime_r(const time_t* timep,
                       struct tm* result) {

    pthread_once(&g_libc_funcs_guard, InitMiddlewareTime);

    if (IsMwTimeAvailable()) {
        time_t time = *timep;
        time += g_mpf_shared_time_info->offset;
        ConvertTimeStampToAnsiTime((uint32_t)time, result);
        return result;
    } else {
        // Use default libc implementation
        return g_libc_localtime_r(timep, result);
    }
}


