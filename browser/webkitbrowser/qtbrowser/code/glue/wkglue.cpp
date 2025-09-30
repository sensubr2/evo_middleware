#include <stdbool.h>
#include <sys/time.h>
#include <time.h>
#include <stdlib.h>
#include <string.h>
extern "C"
{
#include "type.h"
#include "hditype.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "xtv1_037.h"

#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apievent.h"
#include "apiplay.h"
#include "apigfx.h"
#include "apiofs.h"
#include "apirtc.h"
#include "apioig.h"
#include "apiprov.h"
#include "apierror.h"
#include "appmgr.h"
#include "appmgrevent.h"
#include "davinciapi.h"
#include "api_dvci.h"
#include "apiscrmn.h"
#include "system_common.h"
#include "systemtime.h"
}

#include "wkcfg.h"
#include "wkdebug.h"
#include "wkglue.h"
#include "wkmemory.h"
#include "wkengine.h"

#define EVO_GRAPHICS_CLIENT_BYTES_PER_PIXEL     (4)
#define EVO_GRAPHICS_CLIENT_PIXEL_DEPTH         (32)


typedef enum _EvoGraphicsClientContextType {
    EvoGraphicsClientContextType_WindowSurface,
    EvoGraphicsClientContextType_PixmapBuffer
} EvoGraphicsClientContextType;

typedef struct _EvoRect
{
    int x;
    int y;
    unsigned int width;
    unsigned int height;
}EvoRect;

#ifdef ENABLE_MULTI_PROCESS
extern "C" {
#include "gfx_clientapi.h"
}
typedef void* EvoNativePixmapType;
typedef CLIENT_PIXEL_FORMAT EvoNativePixmapFormat;
#else
typedef DavinciCanvas* EvoNativePixmapType;
typedef unsigned int EvoNativePixmapFormat;
#endif

typedef struct _EvoGraphicsClientContext {
    EvoGraphicsClientContextType contextType;
    EvoNativePixmapType contextHandle;
    void *dataPtr;
    unsigned long width;
    unsigned long height;
    unsigned long bytesPerLine;
    unsigned long pixelDepth;
    EvoNativePixmapFormat  pixelFormat;
    unsigned int lockCount;
    EvoRect dirtyRect;
} EvoGraphicsClientContext;


/* Graphics Glue API's */

/* Window Surface */
static int WKGLUE_GetCompositionSurfaceSize(int *width, int *height);
static unsigned int  WKGLUE_WindowSurfaceCreate(int x, int y, int width, int height, int zorder, int xres, int yres);
static int WKGLUE_WindowSurfaceDestroy(unsigned int userdata);
static int WKGLUE_WindowSurfaceGetInfo(unsigned int userdata, void **dataptr, unsigned int *bpl, short *x, short *y, unsigned short *width, unsigned short *height);
static int WKGLUE_WindowSurfaceSetBounds(unsigned int userdata, int x, int y, unsigned int aWidth, unsigned int aHeight);
static int WKGLUE_WindowSurfaceInvalidate(unsigned int userdata, int x, int y, unsigned int width, unsigned int height);
static int WKGLUE_WindowSurfaceLock(unsigned int scene_id);
static int WKGLUE_WindowSurfaceUnlock(unsigned int scene_id);
static int WKGLUE_WindowSurfaceToFront(unsigned int userdata);
static int WKGLUE_WindowSurfaceToBack(unsigned int userdata);
static int WKGLUE_WindowSurfaceSetVisible(unsigned int userdata, bool visible);
static int WKGLUE_WindowSurfaceRequestBlend(unsigned int userdata);

/* Pixmap */
static void* WKGLUE_CreatePixmapMemory(unsigned int aWidth, unsigned int aHeight, unsigned int pixelFormat);
static void WKGLUE_DestroyPixmap(void *ptr);

/* Common for Pixmap and Window Surface */
static void* WKGLUE_ContextGetDataPtr(void *ptr);
static unsigned int WKGLUE_ContextGetBytesPerLine(void *ptr);

/* Blitter */
static unsigned int WKGLUE_BlitterCreateList(void);
static void WKGLUE_BlitterFlushList(unsigned int list_id);
static void WKGLUE_BlitterDestroyList(unsigned int list_id);
static void WKGLUE_BlitterFill(unsigned int list_id, void *sdata, int x, int y, int w, int h, unsigned int color_value);
static void WKGLUE_BlitterShade(unsigned int list_id, void *sdata, int x, int y, int w, int h, unsigned int color_value);
static void WKGLUE_BlitterCopy(unsigned int list_id, void *src_sdata, int src_x, int src_y, int src_w, int src_h, void *dst_sdata, int dst_x, int dst_y, unsigned char opacity);
static void WKGLUE_BlitterResize(unsigned int list_id, void *src_sdata, int src_x, int src_y, int src_w, int src_h, void *dst_sdata, int dst_x, int dst_y, int dst_w, int dst_h, unsigned char opacity);
static void WKGLUE_BlitterResizeAndBlend(unsigned int list_id, void *src_sdata, int src_x, int src_y, int src_w, int src_h, void *dst_sdata, int dst_x, int dst_y, int dst_w, int dst_h, unsigned char opacity);

/* End of Graphics Glue API's */
#define WK_DBG(x) WK_GLUE_DBG(x)

#ifndef NUM_SECONDS_IN_A_DAY
#define NUM_SECONDS_IN_A_DAY                (86400)
#endif
#ifndef NUMBER_OF_MONTHS_IN_A_YEAR
#define NUMBER_OF_MONTHS_IN_A_YEAR          (12)
#endif
#ifdef ENABLE_QT5
#define PLUGIN_NAME_BLITTER                 "eglfs_evo"
#define PLUGIN_NAME_NO_BLITTER              "eglfs_evo"
#else
#define PLUGIN_NAME_BLITTER                 "Fusion"
#define PLUGIN_NAME_NO_BLITTER              "Fusion_No_Blitter"
#endif /* ENABLE_QT5 */


#define IS_LEAP_YEAR(year)  (year%4 == 0) ? 1 : 0

typedef enum _EvoGlueDayOffset {
    EvoGlueDayOffset_Jan = 0,
    EvoGlueDayOffset_Feb = 31,
    EvoGlueDayOffset_Mar = (28 + EvoGlueDayOffset_Feb),
    EvoGlueDayOffset_Apr = (31 + EvoGlueDayOffset_Mar),
    EvoGlueDayOffset_May = (30 + EvoGlueDayOffset_Apr),
    EvoGlueDayOffset_Jun = (31 + EvoGlueDayOffset_May),
    EvoGlueDayOffset_Jul = (30 + EvoGlueDayOffset_Jun),
    EvoGlueDayOffset_Aug = (31 + EvoGlueDayOffset_Jul),
    EvoGlueDayOffset_Sep = (31 + EvoGlueDayOffset_Aug),
    EvoGlueDayOffset_Oct = (30 + EvoGlueDayOffset_Sep),
    EvoGlueDayOffset_Nov = (31 + EvoGlueDayOffset_Oct),
    EvoGlueDayOffset_Dec = (30 + EvoGlueDayOffset_Nov)
}EvoGlueDayOffset;


static EvoGlueDayOffset f_dayOffsetLookupTable[NUMBER_OF_MONTHS_IN_A_YEAR] =
{
    EvoGlueDayOffset_Jan,
    EvoGlueDayOffset_Feb,
    EvoGlueDayOffset_Mar,
    EvoGlueDayOffset_Apr,
    EvoGlueDayOffset_May,
    EvoGlueDayOffset_Jun,
    EvoGlueDayOffset_Jul,
    EvoGlueDayOffset_Aug,
    EvoGlueDayOffset_Sep,
    EvoGlueDayOffset_Oct,
    EvoGlueDayOffset_Nov,
    EvoGlueDayOffset_Dec
};

#ifdef ENABLE_MULTI_PROCESS
#include "wkglue_mpf.cpp"
#else
#include "wkglue_dv3.cpp"
#endif


#if QTGLUE_VERSION >= QTGLUE_MAKE_VERSION(0, 9, 3)
static void (*f_memory_threshold_callback)(unsigned int totalBytes) = 0;
#endif

static bool IsHwAccEnabled(void)
{
    char *value = NULL;
    value = getenv("HW_ACC");
    if (value) {
        if (!strcmp((const char*) value, "off")) {
            WK_DBG(("HwAcc Disabled"));
            return false;
        } else {
            WK_DBG(("HwAcc Enabled"));
            return true;
        }
    }
    return true;
}

static void WKGLUE_Log(int loglevel, const char *logstr)
{
    WK_DBG((" --->"));
    switch (loglevel) {
        case 0: /* ERROR */
            WK_DBG((logstr));
            break;

        case 1: /* WARNING */
            WK_DBG((logstr));
            break;

        case 2: /* INFO */
        default:
            WK_DBG((logstr));
            break;
    }
}

void WKGLUE_BrowserGetCurrentTime(unsigned int *sec, unsigned int *usec)
{
    SYSTEM_STATUS cmcfStatus = SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE;
    SYSTEMTIME_TIMEDATE  systemTime = 0;
    uint32_t milliSeconds = 0;
    struct timeval tv;

    WK_ENTRY_DBG();

    if((NULL != sec) && (NULL != usec)) {
        cmcfStatus = SYSTEMTIME_GetTimeMillis(&systemTime, &milliSeconds);
        WK_DBG(("SYSTEMTIME_GetTimeMillis: status %d", cmcfStatus));
        if(SYSTEMTIME_STATUS_OK == cmcfStatus) {
            WK_DBG(("SYSTEMTIME_GetTimeMillis: sys time [%lu], ms [%lu]", systemTime, milliSeconds));
            *sec = systemTime;
            *usec = milliSeconds * 1000;
        } else  {
            // Error in M/W Time
            WK_ERROR_DBG(("SYSTEMTIME_GetTimeMillis: failed - status %d", cmcfStatus));
            WK_ERROR_DBG(("MW Time not available: using getimeofday posix call"));
            gettimeofday(&tv, NULL);
            *sec = tv.tv_sec;
            *usec = tv.tv_usec;
        }
    } else {
        WK_ERROR_DBG(("Null Parameter"));
    }

    WK_EXIT_DBG();
    return;
}

/************************************************************
 * In the function below, the Browser passes local time which
 * it gets using time(0) Posix Call. Hence instead of using timeSec,
 * MW apis should be used to get the current time,convert to
 * 'struct tm' format and send it.
 *************************************************************/
void WKGLUE_BrowserGetCurrentLocalTime(time_t *timeSec, struct tm *timeTM)
{
    SYSTEM_STATUS cmcfStatus = SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE;
    SYSTEMTIME_TIMEDATE  systemTime = 0;
    SYSTEMTIME_CLOCK_CALENDAR clockCalendar;

    WK_ENTRY_DBG();

    if ((NULL != timeTM) && (NULL != timeSec)) {
        systemTime = (SYSTEMTIME_TIMEDATE) *timeSec;

        cmcfStatus = SYSTEMTIME_UtcToLocal(&systemTime);
        WK_DBG(("SYSTEMTIME_UtcToLocal: cmcfStatus %d", cmcfStatus));
        if (SYSTEMTIME_STATUS_OK == cmcfStatus) {
            WK_DBG(("SYSTEMTIME_UtcToLocal: sys time [%lu]", systemTime));
            cmcfStatus = SYSTEMTIME_ConvertTimeDateToClockCalendar(systemTime, &clockCalendar);
            if (SYSTEMTIME_STATUS_OK == cmcfStatus) {
                WK_DBG(("SYSTEMTIME_ConvertTimeDateToClockCalendar: cmcfStatus %d", cmcfStatus));
                timeTM->tm_sec  = clockCalendar.second;
                timeTM->tm_min  = clockCalendar.minute;
                timeTM->tm_hour = clockCalendar.hour;
                timeTM->tm_mday = clockCalendar.day;
                timeTM->tm_mon  = clockCalendar.month;
                timeTM->tm_year = clockCalendar.year;
                timeTM->tm_wday = clockCalendar.day_of_week;
                /* calculate the day of year - add the day of month and the day offset from the lookup */
                timeTM->tm_yday = clockCalendar.day + f_dayOffsetLookupTable[clockCalendar.month - 1];
                if (IS_LEAP_YEAR(clockCalendar.year)) {
                    timeTM->tm_yday = timeTM->tm_yday + 1;
                }
                /* as of now dst is already offset is already included in TDT table */
                timeTM->tm_isdst = 0;
                WK_DBG(("sec [%lu], min [%lu], hr [%lu], day [%lu], mon [%lu], year [%lu], wday [%lu] yday [%lu]\n",
                    timeTM->tm_sec, timeTM->tm_min, timeTM->tm_hour, timeTM->tm_mday, timeTM->tm_mon,
                    timeTM->tm_year,  timeTM->tm_wday, timeTM->tm_yday));
            } else {
                WK_ERROR_DBG(("SYSTEMTIME_ConvertTimeDateToClockCalendar failed - cmcfStatus [%d]", cmcfStatus));
            }
        } else {
            WK_ERROR_DBG(("SYSTEMTIME_GetLocalTime failed - cmcfStatus [%d]", cmcfStatus));

        }

        /* If cmcf status is not ok, then retrive using linux api */
        if (SYSTEMTIME_STATUS_OK != cmcfStatus) {
            localtime_r(timeSec, timeTM);
        }

    } else {
        WK_ERROR_DBG(("Null Parameter"));
    }

    WK_EXIT_DBG();
    return;
}

#if QTGLUE_VERSION >= QTGLUE_MAKE_VERSION(0, 9, 3)
static void WKGLUE_TriggerMemoryThresholdReached(unsigned int totalBytes)
{
    WK_ENTRY_DBG();

    if (f_memory_threshold_callback)
        f_memory_threshold_callback(totalBytes);
    else
        WK_DBG(("Memory threshold reached: %d KB\n", totalBytes >> 10));

    WK_EXIT_DBG();
}
#endif


/**********/
/* Export */
/**********/
QTGLUE_ParamTable_t f_qtglue_paramtable;

char* WKGLUE_GetPlatform(void)
{
    char platformParam[32];
    const char *pluginName = PLUGIN_NAME_BLITTER;
    /* Initialize param table */
    f_qtglue_paramtable.version = QTGLUE_VERSION;
    f_qtglue_paramtable.structsize = sizeof(QTGLUE_ParamTable_t);
    f_qtglue_paramtable.QTGLUE_SurfaceCreateFromMemory       = &WKGLUE_CreatePixmapMemory;
    f_qtglue_paramtable.QTGLUE_DestroySurface                = &WKGLUE_DestroyPixmap;
    f_qtglue_paramtable.QTGLUE_SurfaceGetData                = &WKGLUE_ContextGetDataPtr;
    f_qtglue_paramtable.QTGLUE_Blitter_CreateList            = &WKGLUE_BlitterCreateList;
    f_qtglue_paramtable.QTGLUE_Blitter_FlushList             = &WKGLUE_BlitterFlushList;
    f_qtglue_paramtable.QTGLUE_Blitter_DestroyList           = &WKGLUE_BlitterDestroyList;
    f_qtglue_paramtable.QTGLUE_Blitter_Fill                  = &WKGLUE_BlitterFill;
    f_qtglue_paramtable.QTGLUE_Blitter_Shade                 = &WKGLUE_BlitterShade;
    f_qtglue_paramtable.QTGLUE_Blitter_Copy                  = &WKGLUE_BlitterCopy;
    f_qtglue_paramtable.QTGLUE_Blitter_Resize                = &WKGLUE_BlitterResize;
    f_qtglue_paramtable.QTGLUE_Blitter_ResizeAndBlend        = &WKGLUE_BlitterResizeAndBlend;
    f_qtglue_paramtable.QTGLUE_GetCompoSurfaceSize           = &WKGLUE_GetCompositionSurfaceSize;
    f_qtglue_paramtable.QTGLUE_WindowSurface_Create          = &WKGLUE_WindowSurfaceCreate;
    f_qtglue_paramtable.QTGLUE_WindowSurface_Destroy         = &WKGLUE_WindowSurfaceDestroy;
    f_qtglue_paramtable.QTGLUE_WindowSurface_GetSurfaceInfos = &WKGLUE_WindowSurfaceGetInfo;
    f_qtglue_paramtable.QTGLUE_WindowSurface_SetBounds       = &WKGLUE_WindowSurfaceSetBounds;
    f_qtglue_paramtable.QTGLUE_WindowSurface_Invalidate      = &WKGLUE_WindowSurfaceInvalidate;
    f_qtglue_paramtable.QTGLUE_WindowSurface_Lock            = &WKGLUE_WindowSurfaceLock;
    f_qtglue_paramtable.QTGLUE_WindowSurface_Unlock          = &WKGLUE_WindowSurfaceUnlock;
    f_qtglue_paramtable.QTGLUE_WindowSurface_ToFront         = &WKGLUE_WindowSurfaceToFront;
    f_qtglue_paramtable.QTGLUE_WindowSurface_ToBack          = &WKGLUE_WindowSurfaceToBack;
    f_qtglue_paramtable.QTGLUE_WindowSurface_SetVisible      = &WKGLUE_WindowSurfaceSetVisible;
    f_qtglue_paramtable.QTGLUE_WindowSurface_RequestBlend    = &WKGLUE_WindowSurfaceRequestBlend;
    f_qtglue_paramtable.QTGLUE_Log                           = &WKGLUE_Log;
    f_qtglue_paramtable.QTGLUE_BrowserGetCurrentTime         = &WKGLUE_BrowserGetCurrentTime;
    f_qtglue_paramtable.QTGLUE_BrowserGetCurrentLocalTime    = &WKGLUE_BrowserGetCurrentLocalTime;
    f_qtglue_paramtable.QTGLUE_SurfaceGetNbp                 = &WKGLUE_ContextGetBytesPerLine;
#if QTGLUE_VERSION >= QTGLUE_MAKE_VERSION(0, 9, 3)
    f_qtglue_paramtable.QTGLUE_TriggerMemoryThresholdReached = &WKGLUE_TriggerMemoryThresholdReached;
    f_qtglue_paramtable.QTGLUE_API_GetMemoryUsageInfo        = 0;
    f_qtglue_paramtable.QTGLUE_API_SetMemoryThreshold        = 0;
#endif

    WK_ENTRY_DBG();
    memset(platformParam, 0, sizeof(platformParam));

    if(getenv("QT_QPA_PLATFORM")) { // If env present, take from there
        pluginName = getenv("QT_QPA_PLATFORM");
        snprintf(platformParam, sizeof(platformParam) - 1, "%s", pluginName);
    } else {
        if(!IsHwAccEnabled()) {
            pluginName = PLUGIN_NAME_NO_BLITTER;
         }
        // Build platform parameter string
        snprintf(platformParam, sizeof(platformParam) - 1, "%s:%p", pluginName,  &f_qtglue_paramtable);
    }

    WK_DBG(("Returning platform parameter string '%s'", platformParam));
    WK_EXIT_DBG();

    return strdup(platformParam);
}

void WKGLUE_GetMemoryUsageInfo(QTGLUE_MemoryInstrumentation_t *memInfo)
{
    WK_ENTRY_DBG();
#if QTGLUE_VERSION >= QTGLUE_MAKE_VERSION(0, 9, 3)
    if (!memInfo) {
        WK_DBG(("memInfo is NULL"));
        return;
    }

    memset(memInfo, 0, sizeof(QTGLUE_MemoryInstrumentation_t));

    if (f_qtglue_paramtable.QTGLUE_API_GetMemoryUsageInfo)
        f_qtglue_paramtable.QTGLUE_API_GetMemoryUsageInfo(memInfo);
    else
        WK_DBG(("Memory instrumentation API is not initialized"));
#else
    WK_DBG(("Memory instrumentation is not available for Fusion Qt Glue versions < 0.9.3"));
#endif
    WK_EXIT_DBG();
}

void WKGLUE_SetMemoryThreshold(unsigned int maxBytes, int triggerMilliseconds, void (*triggerCallBack)(unsigned int totalBytes))
{
    WK_ENTRY_DBG();
#if QTGLUE_VERSION >= QTGLUE_MAKE_VERSION(0, 9, 3)
    if (f_qtglue_paramtable.QTGLUE_API_SetMemoryThreshold) {
        f_qtglue_paramtable.QTGLUE_API_SetMemoryThreshold(maxBytes, triggerMilliseconds);
        f_memory_threshold_callback = triggerCallBack;
    } else {
        WK_DBG(("Memory instrumentation API is not initialized"));
    }
#else
    WK_DBG(("Memory instrumentation is not available for Fusion Qt Glue versions < 0.9.3"));
#endif
    WK_EXIT_DBG();
}

// END OF FILE
