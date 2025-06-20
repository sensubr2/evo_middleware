/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Karakatoa
*  Task/Module Name    :  VM
*  File Name           :  platform.c
*  Author              :  James Wilson
*  Originated          :  Win32 startup code from HP
*
*  Description         :  Implementation of VM platform interface to NDS CORE
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.41  $$Author:   amits  $$Date:   Jan 17 2007 15:28:48  $
*
******************************************************************************/


#include <stddef.h>
#include <setjmp.h>

#include "mchai.h"
#include "vm_defs.h"
#include "platform.h"
#include "load.h"
#ifdef FEATURE_JAVA_REFLECTION
#include "mchai_reflect.h"
#endif

#ifdef __JAVA_PROFILE__
#include <sys/time.h>
#include <time.h>
#endif
/* The basefdr.h file is an array initialised with the bytes of the base freezedry file.
   basefdr_with_names.h is the same as basefdr.h with the addition of the symbolic name trees which is
   useless in a STB build so only include this version on a simulator build to save FLASH space in a STB. */
#ifdef _WIN32
#include "basefdr_with_names.h"
#elif defined _DEBUG
    #if defined (CPU_BIG_ENDIAN)
    #include "base_be_with_names.h"
    #elif defined (CPU_LITTLE_ENDIAN)
    #include "base_le_with_names.h"
    #else
    #error "CPU endianness not defined in mchai.bd!"
    #endif
#else
    #if defined (CPU_BIG_ENDIAN)
    #include "base_be.h"
    #elif defined (CPU_LITTLE_ENDIAN)
    #include "base_le.h"
    #else
    #error "CPU endianness not defined in mchai.bd!"
    #endif
#endif

#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <time.h>

#ifdef WIN32
    #include "windows.h"
    #ifdef _MSC_VER
        #include <tchar.h>
        #define vsnprintf _vsnprintf
    #endif
/*Redefination of ERROR in WIN32 platform need to be undef*/
    #undef ERROR
#endif

#include "type.h"
#include "hditype.h"
#include "apitype.h"
#include "apirtc.h"
#include "api_cmm.h"
#include "apigui.h"
#include "api_dvci.h"
#include "nds_comm.h"
#include "mch_intf.h"
#include "startup.h"
#include "applog.h"


#include "appmgrevent.h"

#include "qrcode.h"

#ifdef ENABLE_FAST_DEBUG_TRACES
extern void JavaLogDataToRAM(char * key_identifier);
#endif

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)   EPGE_MCHAI_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/* This defines how accuratly the timers operate. Lower values will
   tend to swamp the box. Specified in OS ticks. */
#ifdef CUSTOM_ALARM_CALL_RELOAD
#define ALARM_CALL_RELOAD CUSTOM_ALARM_CALL_RELOAD   /* Mala (NDS): 20ms is the lowest possible time to trigger check timer queue*/
#else                                                /*             which defines the lowest possible Sleep() time for any thread*/
#define ALARM_CALL_RELOAD (5)   /* 50ms */
#endif
#define ALARM_CALL_PERIOD (ALARM_CALL_RELOAD*10)

#define SECONDS_IN_A_DAY    (60*60*24)

extern void InteractiveSendRs232Info(UBYTE *debug_str);
extern jmp_buf gLongjmpBuf;

/* current time in seconds since 1st jan 1970. initialised on platform
   startup and incremented every second */
ULONG f_secs=0;

/* current milliseconds value. updated every 50ms on an alarm call */
ULONG f_msecs=0;
static ULONG start_tick = 0;
static ULONG start_time = 0;

/* VMEngine register itself with App manager as Alarm client & client handle is Unique identification. */
ULONG g_vm_alarm_client_handle;

#if defined (WIN32)
static FILE *f_log_fd=NULL;
#endif

/* Call back function Alarm call */
static STATUS AlarmCallHandler(void);

#ifdef JDWP_USERMSG
    /* declare callback for processing JDWP UserMsg */
    void _System_processMsg(int len, unsigned char *msg);
#endif
#if MEM_DEBUG==0
    void *
    PDalloc(u32 num_bytes)
    {
        void *ptr;
        ptr = APIMalloc((size_t)num_bytes);
        if (ptr == NULL)
        {
            EPGE_ERROR_DBG(("\nPDalloc : failed to allocate %d bytes",num_bytes));
        }
        return ptr;
    }

    void
    PDfree(void *mem)
    {
        if (mem != NULL)
        {
            APIFree(mem);
        }
    }
#endif /* !MEM_DEBUG */

#ifdef WIN32
/* The Windows simulator provides an error output window */
extern void PrintErrorLine(const char*);
#endif

#ifdef STBS
void PrintErrorLine(const char * msg)
{
    printf(msg);
}
#endif

void
PDdbg_msg(const char *msg, ...)
{
    static char debug_str[DEBUG_STR_LEN];
    va_list args;
    debug_str[0] = '\0';
    /* I'd like to use vsnprintf but can't as it's not ANSI :-( */
    va_start (args, msg);
    vsprintf ((char *)debug_str,msg,args);
    va_end(args);

    PDdbg_out_string(debug_str);
}

void PDdbg_out_string(const char *msg)
{

#ifdef ENABLE_FAST_DEBUG_TRACES
    if(msg[0] == '`')
     {
       JavaLogDataToRAM(msg);
     }
#endif

#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
#ifndef _WINDOWS
    InteractiveSendRs232Info((UBYTE *)msg);
#endif
#endif
#if ( defined DROID_DEBUG || defined ENABLE_GENIE_PRINT)
        printf("%s\n",msg);
#else
    #if defined(_WINDOWS)
        PrintErrorLine(msg);
    #elif defined(_DEBUG)
        InteractiveSendRs232Info((UBYTE *)msg);
    #elif defined(F2_IEX_DEBUG)
        InteractiveSendRs232Info((UBYTE *)msg);
    #elif  (defined ENG_IEX_LOGS || defined EPG_IEX_LOGS)
        printf("%s\n",msg);
    #endif
#endif /* DROID_DEBUG */
}

/* ******************** Error string conversion *********************** */

static struct
{
    u16 code;
    const char *text;
} errorTextStrings[] = { {OK,                                                                      "Okay"},
                                       {ERR_DAVINCI_NOMEM,                                           "Davinci_NoMem"},
                                       {ERR_DAVINCI_NOFONT,                                          "Davinci_NoFont"},
                                       {ERR_DAVINCI_SCREENSIZE,                                   "Davinci_ScreenSize"},
                                       {ERR_DAVINCI_BADPARAM,                                      "Davinci_BadParam"},
                                       {ERR_DAVINCI_BADDRIVER,                                     "Davinci_BadDriver"},
                                       {ERR_DAVINCI_IMAGE_DECODE,                               "Davinci_ImageDecodeError"},
                                       {ERR_DAVINCI_ILLEGAL_SIZE,                                  "Davinci_Illegal_ImageData_Size"},
                                       {ERR_DAVINCI_BLIT_ROTATION_NOT_SUPPORTED,    "Davinci_Rotate_Or_Flip_UnImplemented"},
                                       {ERR_DAVINCI_BLIT_SOURCE_SIZE_ERROR,              "Davinci_BlitSource_Invalid"},
                                       {ERR_DAVINCI_BLIT_SCALING_NOT_SUPPORTED,      "Davinci_Blit_ScalingNotSupported"},
                                       {ERROR,                                                                   "General Error" }
                            };   /* This is the default code, and should be last in the list */

const char *platform_GetErrorString( u16 code )
{
    int i = 0;
    while ( errorTextStrings[i].code != ERROR )
    {
        if ( errorTextStrings[i].code == code ) break;
        i++;
    }
    return errorTextStrings[i].text;
}

/* ****************** END Error string conversion ********************* */

void platform_shutdown(Globals *gp)
{
    /* Add calls here to shut-down individual native class implementations */
    com_nds_core_coremain_shutdown();   /* must be first, call app stop() method (if any) before killing platform */
    com_nds_core_daVinci_XtreamPlay_shutdown();
    java_util_Timer_shutdown();
    com_nds_core_services_shutdown();
    com_nds_core_event_eventman_shutdown();
    com_nds_core_stillplane_shutdown();
#ifdef RETURN_PATH_SUPPORTED
    com_nds_core_rpath_shutdown();
#endif /* RETURN_PATH_SUPPORTED */
#ifdef FEATURE_IVG
    com_nds_core_ivideoguard_ivgcastatus_shutdown();
#endif /* FEATURE_IVG */
#ifndef DIRECTV
    com_nds_core_servenq_shutdown();
#endif /*DIRECTV*/
    com_nds_core_vod_shutdown();
    com_nds_core_vod_vod2shutdown();
    com_nds_core_daVinci_shutdown();
#ifdef FEATURE_IP_SUPPORT
    java_net_socket_shutdown();
    com_nds_core_ip_shutdown();
#endif /* FEATURE_IP_SUPPORT*/
    com_nds_core_core_file_clear_pending_list();
    com_nds_core_coreaudio_shutdown();
    com_nds_core_corefile_shutdown(gp);
#ifdef FEATURE_BDOM
    com_nds_core_dom_shutdown();
#endif
#ifdef FEATURE_ANIMAGIK
    com_nds_core_epg_graphics_animation_shutdown();
#endif
    com_nds_core_graphicobject_shutdown();
#ifdef FEATURE_JAVA_REFLECTION
    java_lang_reflect_shutdown ();
#endif
#ifdef FEATURE_OVERLAY_APP
    com_nds_core_appmgr_shutdown();
#endif /* FEATURE_OVERLAY_APP */
#ifdef FEATURE_MEDIA_EXTENDER
    com_nds_core_dlna_shutdown(gp);
#endif
    com_nds_core_media_shutdown();
#ifdef FEATURE_APPSTORE
    com_nds_core_appstore_shutdown();
#endif
#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
    com_nds_core_wifi_shutdown();
#endif
    com_nds_core_davinci_async_image_decoder_shutdown();

#ifdef FEATURE_KARAOKE
    com_nds_core_karaokeman_shutdown();
#endif /*FEATURE_KARAOKE*/

#ifdef FEATURE_PLUGGABLE_DEVICE
        com_nds_core_pluggable_device_shutdown();
    com_nds_core_pluggable_micdevice_shutdown();
#endif /* FEATURE_PLUGGABLE_DEVICE */
#ifdef EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING
    com_nds_core_xtvdevicevalidation_shutdown();
#endif /* EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING */

#ifdef FEATURE_VOICE_RECOGNITION
    com_nds_core_voice_shutdown();
#endif /* FEATURE_VOICE_RECOGNITION */

#ifdef FEATURE_GENERIC_QR_CODE_SUPPORT
    /* making the Shutdown call with QR_CODE_REQ_TYPE_UNDEFINED */
    com_nds_core_QRCodeResponse_shutdown(QR_CODE_REQ_TYPE_UNDEFINED);
#endif /* FEATURE_GENERIC_QR_CODE_SUPPORT */

#ifdef FEATURE_REMOTE_QUICKSET
    com_nds_core_rcuconfig_shutdown();
#endif /* FEATURE_REMOTE_QUICKSET */
}

void
PDabort(const char *msg)
{
    EPGE_DBG(("%s aborting :: %s\n", VM_PUBLIC_NAME,  msg));
    /* In the event of a critical VM error this function is called. In this instance it is not safe to
       execute any more Java code - just clean up the native platform and set the global context poniter
       to NULL to ensure that no Java shutdown hooks are executed. */
    uChaiRunFinalizersOnExit( g_mchai_gp );     /* NATIVE_FINALIZERS: */
    mchai_cleanup(g_mchai_gp);
    g_mchai_gp = NULL;
    longjmp(gLongjmpBuf, -1);
}

void PDstartup(void)
{
    NDS_TIME ndstime;
    UBYTE engine_tag = MicroChai_GetApplicationEngineTag();

    com_nds_core_coremain_startup();
    #ifdef FEATURE_ANIMAGIK
    com_nds_core_epg_graphics_animation_startup();
    #endif
    /* Initialise the second counter to current time */
    APIGetUtcNdsCurrentTime(&ndstime);                     /* get UTC */
    f_secs = NDS_COMM_ConvertNDSTimeToJavaTime(&ndstime);

    /* Register with App Manager as a client. Use the Engine tag as
    the client id for Engine */
    APPMGRRegisterForAlarmEvent(engine_tag, AlarmCallHandler,&g_vm_alarm_client_handle);

    APPMGRSetAlarmCall(g_vm_alarm_client_handle, ALARM_CALL_RELOAD);
}

STATUS TimeSecondTick( ULONG event, void *payload )
{
    f_secs++;
    f_msecs = 0;

#ifdef GIRGIT_RE_FUSION
        /*****************************************************************************
                       --- ONLY FOR GIRGIT OVER FUSION ---
          For Girgit over Fusion project (GRE), the lower layer resource handles
          are associated with the java  objects, so that the further query from
          top layers (Application) shall be processed easily with these handles.
          As these handles are part of the java objects,  the resources that
          are asociated with lower layer shall be released only upon GC invocation.
          Currently it is planned to invoke  GC  every 5 seconds,  only for GRE.
        ******************************************************************************/
        if ((f_secs % 5) == 0)
        {
			if(g_mchai_gp != NULL)
			{
            	collect_garbage(g_mchai_gp);
			}
        }
#endif /* GIRGIT_RE_FUSION */
    return STATUS_CONTINUE;
}

static STATUS AlarmCallHandler(void)
{
    f_msecs+=ALARM_CALL_PERIOD;

    APPMGRSetAlarmCall(g_vm_alarm_client_handle, ALARM_CALL_RELOAD);

    timerWakeup();

#ifdef  MC_THREADING
    if (g_mchai_gp != NULL)
        TriggerCheckTimerQueue(g_mchai_gp);
#endif
#ifdef JDWP_USERMSG
    /* SPA: drives usermsg callback: use atomic test/set lock */
    if(g_mchai_gp && g_mchai_gp->usr_msglock++ == 0) {
        if(g_mchai_gp->usr_msglen) {
            _System_processMsg(g_mchai_gp->usr_msglen, g_mchai_gp->usr_msg);
            g_mchai_gp->usr_msglen = 0;
        }
        g_mchai_gp->usr_msglock--;
    }
#endif
    return OK;
}

/*
Returns the Coordinated Universal Time (UTC) as the number of seconds and
microseconds elapsed since January 1, 1970
*/
void
PDget_curr_time(void *gp, u32 *psec, u32 *pusec)
{
    STATUS status;
    ULONG cur_tick = 0;
    ULONG diff_tick = 0;

    status = APIGetOSTime(&cur_tick);
    if(status == OK)
    {
        diff_tick = cur_tick - start_tick;
        *psec = start_time + (diff_tick*10)/1000;
        *pusec = ((diff_tick*10)%1000)*1000;
    }
    else
    {
        *psec  = f_secs;
        *pusec = f_msecs * 1000;
    }

    return;
}


/*
PDget_calendar_time returns the time since Epoch,
as required by System.currentTimeMillis().
It will try to combine time returned by system calendar
(GetSystemTime) and current tick count (GetTickCount).
The resulting value may be very accurate because these
two timers will sometimes go out of sync in case
of suspend/resume, wrap-around and just normal timer
drift). One report in a news group mentioned tick count
being 3 seconds behind system time after 5 minutes.
Therefore, it is necesary to resynchronize clocks
at least once per minute (if anybody calling
PDget_calendar_time).
*/
void
PDget_calendar_time(void *gp, u32 *psec, u32 *pusec)
{
    PDget_curr_time (gp, psec, pusec);
}

/*
Returns true if and only if the local timezone supports daylight saving.
It always sets offset to the local timezone offset (without daylight saving)
*/
i32
PDget_timezone(i32 *offset)
{
    /* Copied from prmjtime.c (Javascript engine) rev 1.7 */
    NDS_TIME ndstimeLocal, ndstimeUTC;
    STATUS status;

    if (offset != NULL)
    {
        *offset = 0;    /* default to 0 */
        status = APIGetUtcNdsCurrentTime(&ndstimeUTC);
        if (status==OK)
        {
            ndstimeLocal.mutc=ndstimeUTC.mutc;
            ndstimeLocal.mjd=ndstimeUTC.mjd;
            status = APIConvertUtcTimeToLocalTime(&ndstimeLocal);
            if (status==OK)
            {
                /* SushovanS: CQ94656: In eastern countries just after local time 12:00(mid night)
                   date will get changed, but in GMT date will still be same because GMT hasn't
                   reached 12:00(mid night) at that moment. So, dates are different for some time
                   between GMT and eastern country. Now if we calculate offset between
                   GMT and the eastern country only using time(with out considering date) will give
                   wrong offset. Here we need to consider date also.
                 */
                *offset=(time_t)(((i32) ((i32) ndstimeUTC.mjd -(i32)  ndstimeLocal.mjd) * SECONDS_IN_A_DAY) +(i32)( (i32)ndstimeUTC.mutc - (i32) ndstimeLocal.mutc));
            }
        }
    }
    /* JCW : Do not have access to DST info from the CORE so ALWAYS return 0 (false) */
    return 0;
}

/* JCW added for uChai 1.2 code (copied from Win32 platform.c sample) */
/*
Given the name of a file, return a pointer to the contents of that file,
and also return the size of its contents.  Used to support Class.getResourceAsStream().
It is implementation specific as to how the data file is located.
However, typically some kind of classpath is searched for the requested file
*/
u8 *
PDget_data_file(u8 *fname, u32 *fsize)
{
    return NULL;
}

u8 *
PDget_base_FD_file(void)
{
    if (gFdrMinorVersion >= 4)
    {
        /* for >= 2.4 version FDR files we support incremental loading, so initialise the
           base FDR */
        return (u8 *)fd_rom_data; /* from auto-generated basefdr.h */
    }
    else
    {
        return NULL;
    }
}

void PDyield (i32 sec, i32 usec)
{
}

/*
typedef struct _long {
    u32 lo; // unsigned part
    u32 hi; // signed part
} i64;
*/

i64 I64_MAKE(u32 lo, u32 hi)
{
    i64 tmp;
    tmp.hi = hi;
    tmp.lo = lo;
    return tmp;
}

i32 I64_HI(i64 l)
{
    return l.hi;
}

i32 I64_LO(i64 l)
{
    return l.lo;
}

i64 I64_ADD(i64 a, i64 b)
{
    i64 ret;
    ret.lo = a.lo + b.lo;
    ret.hi = a.hi + b.hi;
    if (ret.lo < b.lo)
    {
        ret.hi++;
    }
    return ret;
}

i64 I64_SUB(i64 a, i64 b)
{
    i64 ret;
    /* subtract LS word */
    ret.lo = a.lo - b.lo;
    if (a.lo < b.lo)
    {
        /* subtract MS word with carry */
        ret.hi = (i32)a.hi - (i32)b.hi - 1;
    }
    else
    {
        /* subtract MS word */
        ret.hi = a.hi - b.hi;
    }
    return ret;
}

i64 I64_NEG(i64 a)
{
    i64 ret;
    ret.lo = (u32)(-(i32)a.lo);
    if (ret.lo != 0)
    {
        ret.hi = (u32)(-(i32)a.hi - 1);
    }
    else
    {
        ret.hi = (u32)(-(i32)a.hi);
    }
    return ret;
}

static void mul32 (i64 *res, u32 a, u32 b)
{
    u32 a_hi, a_lo;
    u32 b_hi, b_lo;
    u32 y0,y1,y2,y3;
    a_hi = a >> 16;
    a_lo = a & 0xFFFF;
    b_hi = b >> 16;
    b_lo = b & 0xFFFF;
    y0 = a_lo * b_lo;
    y1 = a_lo * b_hi;
    y2 = a_hi * b_lo;
    y3 = a_hi * b_hi;
    y1 += (y0 >> 16);
    y1 += y2;
    if (y1 < y2)
    {
        y3 += 0x00010000;
    }
    res->lo = ((y1&0xFFFF) << 16) + (y0&0xFFFF);
    res->hi = y3 + (y1 >> 16);
}

i64 I64_MUL(i64 a, i64 b)
{
    i64 ret;

    if ( b.hi == 0 )
    {
        switch( b.lo )
        {
        case 2:         ret = I64_SHL( a, 1 );  break;
        case 256:       ret = I64_SHL( a, 8 );  break;
        case 512:       ret = I64_SHL( a, 9 );  break;
        case 32768:     ret = I64_SHL( a, 15 ); break;
        case 65536:     ret = I64_SHL( a, 16 ); break;
        default:
            mul32 (&ret,a.lo,b.lo);
            ret.hi += ((a.hi * b.lo) + (a.lo * b.hi));
            break;
        }
    } else {
        mul32 (&ret,a.lo,b.lo);
        ret.hi += ((a.hi * b.lo) + (a.lo * b.hi));
    }
    return ret;
}

/****************************************************************************
***** Following code 'borrowed' from Mozilla JS engine
****************************************************************************/
/*
** Divide 64-bit a by 32-bit b, which must be normalized so its high bit is 1.
*/
static void norm_udivmod32(u32 *qp, u32 *rp, i64 a, u32 b)
{
    u32 d1, d0, q1, q0;
    u32 r1, r0, m;

    d1 = b >> 16;
    d0 = b & 0xFFFF;
    r1 = a.hi % d1;
    q1 = a.hi / d1;
    m = q1 * d0;
    r1 = (r1 << 16) | (a.lo >> 16);
    if (r1 < m) {
        q1--, r1 += b;
        if (r1 >= b /* i.e., we didn't get a carry when adding to r1 */
        && r1 < m) {
        q1--, r1 += b;
    }
    }
    r1 -= m;
    r0 = r1 % d1;
    q0 = r1 / d1;
    m = q0 * d0;
    r0 = (r0 << 16) | (a.lo & 0xFFFF);
    if (r0 < m) {
        q0--, r0 += b;
        if (r0 >= b
        && r0 < m) {
        q0--, r0 += b;
    }
    }
    *qp = (q1 << 16) | q0;
    *rp = r0 - m;
}

static u32 CountLeadingZeros(u32 a)
{
    u32 t;
    u32 r = 32;

    if ((t = a >> 16) != 0)
        r -= 16, a = t;
    if ((t = a >> 8) != 0)
        r -= 8, a = t;
    if ((t = a >> 4) != 0)
        r -= 4, a = t;
    if ((t = a >> 2) != 0)
        r -= 2, a = t;
    if ((t = a >> 1) != 0)
        r -= 1, a = t;
    if (a & 1)
        r--;
    return r;
}

static void udivmod64(i64 *qp, i64 *rp, i64 a, i64 b)
{
    u32 n0, n1, n2;
    u32 q0, q1;
    u32 rsh, lsh;

    n0 = a.lo;
    n1 = a.hi;

    if (b.hi == 0)
    {
        if (b.lo > n1)
        {
            /* (0 q0) = (n1 n0) / (0 D0) */
            lsh = CountLeadingZeros(b.lo);
            if (lsh)
            {
                /*
                 * Normalize, i.e. make the most significant bit of the
                 * denominator be set.
                 */
                b.lo = b.lo << lsh;
                n1 = (n1 << lsh) | (n0 >> (32 - lsh));
                n0 = n0 << lsh;
            }
            a.lo = n0, a.hi = n1;
            norm_udivmod32(&q0, &n0, a, b.lo);
            q1 = 0;
            /* remainder is in n0 >> lsh */
        }
        else
        {
            /* (q1 q0) = (n1 n0) / (0 d0) */

           /*  if (b.lo == 0)       user wants to divide by zero! */
           /*  b.lo = 1 /b.lo ;    so go ahead and crash */

            lsh = CountLeadingZeros(b.lo);

            if (lsh == 0)
            {
                /*
                 * From (n1 >= b.lo)
                 *   && (the most significant bit of b.lo is set),
                 * conclude that
                 *  (the most significant bit of n1 is set)
                 *   && (the leading quotient digit q1 = 1).
                 *
                 * This special case is necessary, not an optimization
                 * (Shifts counts of 32 are undefined).
                 */
                n1 -= b.lo;
                q1 = 1;
            }
            else
            {
                /*
                 * Normalize.
                 */
                rsh = 32 - lsh;

                b.lo = b.lo << lsh;
                n2 = n1 >> rsh;
                n1 = (n1 << lsh) | (n0 >> rsh);
                n0 = n0 << lsh;

                a.lo = n1, a.hi = n2;
                norm_udivmod32(&q1, &n1, a, b.lo);
            }
            /* n1 != b.lo... */
            a.lo = n0, a.hi = n1;
            norm_udivmod32(&q0, &n0, a, b.lo);
            /* remainder in n0 >> lsh */
        }

        if (rp)
        {
            rp->lo = n0 >> lsh;
            rp->hi = 0;
        }
    }
    else
    {
        if (b.hi > n1)
        {
            /* (0 0) = (n1 n0) / (D1 d0) */

            q0 = 0;
            q1 = 0;

            /* remainder in (n1 n0) */
            if (rp) {
                rp->lo = n0;
                rp->hi = n1;
            }
        }
        else
        {
            /* (0 q0) = (n1 n0) / (d1 d0) */
            lsh = CountLeadingZeros(b.hi);
            if (lsh == 0)
            {
                /*
                 * From (n1 >= b.hi)
                 *   && (the most significant bit of b.hi is set),
                 * conclude that
                 *      (the most significant bit of n1 is set)
                 *   && (the quotient digit q0 = 0 or 1).
                 *
                 * This special case is necessary, not an optimization.
                 */

                /*
                 * The condition on the next line takes advantage of that
                 * n1 >= b.hi (true due to control flow).
                 */
                if (n1 > b.hi || n0 >= b.lo)
                {
                    q0 = 1;
                    a.lo = n0, a.hi = n1;
                    /*JSLL_SUB(a, a, b);*/
                    a = I64_SUB(a,b);
                }
                else
                {
                    q0 = 0;
                }
                q1 = 0;

                if (rp)
                {
                    rp->lo = n0;
                    rp->hi = n1;
                }
            }
            else
            {
                i64 m;
                /*
                 * Normalize.
                 */
                rsh = 32 - lsh;

                b.hi = (b.hi << lsh) | (b.lo >> rsh);
                b.lo = b.lo << lsh;
                n2 = n1 >> rsh;
                n1 = (n1 << lsh) | (n0 >> rsh);
                n0 = n0 << lsh;

                a.lo = n1, a.hi = n2;
                norm_udivmod32(&q0, &n1, a, b.hi);
                /*JSLL_MUL32(m, q0, b.lo);*/
                mul32 (&m,q0,b.lo);

                if ((m.hi > n1) || ((m.hi == n1) && (m.lo > n0))) {
                    q0--;
                    /*JSLL_SUB(m, m, b);*/
                    m = I64_SUB(m,b);
                }

                q1 = 0;

                /* Remainder is ((n1 n0) - (m1 m0)) >> lsh */
                if (rp)
                {
                    a.lo = n0, a.hi = n1;
                    /*JSLL_SUB(a, a, m);*/
                    a = I64_SUB(a,m);
                    rp->lo = (a.hi << rsh) | (a.lo >> lsh);
                    rp->hi = a.hi >> lsh;
                }
            }
        }
    }

    if (qp)
    {
        qp->lo = q0;
        qp->hi = q1;
    }
}

i64 I64_DIV(i64 a, i64 b)
{
    i64 ret;
    i64 _a, _b;
    u32 negative = (i32)a.hi < 0;
    int done = 0;

    if ( b.hi == 0 )
    {
        switch( b.lo )
        {
        case 2:         ret = I64_SHR( a, 1 );      done = 1;   break;
        case 256:       ret = I64_SHR( a, 8 );      done = 1;   break;
        case 512:       ret = I64_SHR( a, 9 );      done = 1;   break;
        case 32768:     ret = I64_SHR( a, 15 );     done = 1;   break;
        case 65536:     ret = I64_SHR( a, 16 );     done = 1;   break;
        }
    }

    if ( done == 0 )
    {
        if (negative)
        {
            _a = I64_NEG(a);
        }
        else
        {
            _a = a;
        }
        if ((i32)b.hi < 0)
        {
            negative ^= 1;
            _b = I64_NEG(b);
        }
        else
        {
            _b = b;
        }
        udivmod64 (&ret,NULL,_a,_b);
        if (negative)
        {
            ret = I64_NEG(ret);
        }
    }
    return ret;
}

i64 I64_REM(i64 a, i64 b)
{
    i64 ret;
    i64 _a, _b;
    u32 negative = (i32)a.hi < 0;
    if (negative)
    {
        _a = I64_NEG(a);
    }
    else
    {
        _a = a;
    }
    if ((i32)b.hi < 0)
    {
        _b = I64_NEG(b);
    }
    else
    {
        _b = b;
    }
    udivmod64 (NULL,&ret,_a,_b);
    if (negative)
    {
        ret = I64_NEG(ret);
    }
    return ret;
}

i64 I64_SHL(i64 a, i32 b)
{
    i64 ret;
    u32 utmp;       /*un-signed 32 bit*/
    if (b!=0)
    {
        if (b < 32)
        {
            /* shift bits in LS word */
            ret.lo = a.lo << b;
            /* shift bits in MS word */
            ret.hi = a.hi << b;
            /* insert bits shifted out of LS word into MS word */
            utmp = a.lo >> (32-b);
            ret.hi = ret.hi | utmp;
        }
        else if (b == 32)
        {
            ret.lo = 0;
            ret.hi = a.lo;
        }
        else
        {
            /* shifting more than 31 bits will lose any bits in LS word */
            ret.lo = 0;
            /* shift bits in MS word */
            ret.hi = a.lo << (b&31);
        }
    }
    else
    {
        /* shl by 0 is output=input */
        ret.hi = a.hi;
        ret.lo = a.lo;
    }
    return ret;
}

i64 I64_USHR(i64 a, i32 b)
{
    i64 ret;
    u32 utmp;       /* un-signed 32 bit */
    if (b!=0)
    {
        if (b < 32)
        {
            /* shift bits in MS word as un-signed integer */
            ret.hi = a.hi >> b;
            /* shift bits in LS word */
            ret.lo = a.lo >> b;
            /* insert bits shifted out of MS word into LS word */
            utmp = a.hi << (32-b);
            ret.lo = ret.lo | utmp;
        }
        else if (b == 32)
        {
            ret.hi = 0;
            ret.lo = a.hi;
        }
        else
        {
            /* shifting more than 31 bits will lose any bits in MS word */
            ret.hi = 0;
            /* shift bits in LS word */
            ret.lo = a.hi >> (b&31);
        }
    }
    else
    {
        /* shr by 0 is output=input */
        ret.hi = a.hi;
        ret.lo = a.lo;
    }
    return ret;
}

i64 I64_AND(i64 a, i64 b)
{
    i64 ret;
    ret.hi = a.hi & b.hi;
    ret.lo = a.lo & b.lo;
    return ret;
}

i64 I64_OR(i64 a, i64 b)
{
    i64 ret;
    ret.hi = a.hi | b.hi;
    ret.lo = a.lo | b.lo;
    return ret;
}

i64 I64_XOR(i64 a, i64 b)
{
    i64 ret;
    ret.hi = a.hi ^ b.hi;
    ret.lo = a.lo ^ b.lo;
    return ret;
}

i64 I64_SHR(i64 a, i32 b)
{
    i64 ret;
    i32 stmp;       /*signed 32 bit*/
    u32 utmp;       /*un-signed 32 bit*/
    if (b!=0)
    {
        if (b < 32)
        {
            /* shift bits in MS word as signed integer */
            stmp = (i32)a.hi;
            ret.hi = (u32)(stmp >> b);
            /* shift bits in LS word */
            ret.lo = a.lo >> b;
            /* insert bits shifted out of MS word into LS word */
            utmp = a.hi << (32-b);
            ret.lo = ret.lo | utmp;
        }
        else if (b == 32)
        {
            if (a.hi&0x80000000)
            {
                ret.hi = 0xFFFFFFFF;
            }
            else
            {
                ret.hi = 0x0;
            }
            ret.lo = a.hi;
        }
        else
        {
            /* shifting more than 31 bits will lose any bits in MS word */
            if (a.hi&0x80000000)
            {
                ret.hi = 0xFFFFFFFF;
            }
            else
            {
                ret.hi = 0x0;
            }
            /* shift bits in LS word */
            ret.lo = a.lo >> (b&31);
        }
    }
    else
    {
        /* shr by 0 is output=input */
        ret.hi = a.hi;
        ret.lo = a.lo;
    }
    return ret;
}

i32 I64_CMP(i64 a, i64 b)
{
    i32 ret;
    if ((a.hi==b.hi) && (a.lo==b.lo))
    {
        /* a == b */
        ret = 0;
    }
    else if (((i32)a.hi < (i32)b.hi)            /* check MS word as signed 32 bit */
             || ((a.hi==b.hi) && (a.lo < b.lo))
            )
    {
        /* a < b */
        ret = -1;
    }
    else
    {
        /* a > b */
        ret = 1;
    }
    return ret;
}

i32 I64_CMPZ(i64 a)
{
    i32 ret;
    i32 hi,lo;
    if ((a.hi==0) && (a.lo==0))
    {
        /* a==0 */
        ret = 0;
    }
    else
    {
        hi=(i32)a.hi;
        lo=(i32)a.lo;
        if ((hi < 0)
            || ((hi==0) && (lo < 0))
            )
        {
            /* a < 0 */
            ret = -1;
        }
        else
        {
            /* a > 0 */
            ret = 1;
        }
    }
    return ret;
}

void PDwrite_log_file(const char *msg, ...)
{
#if defined (_WIN32)
    static char debug_str[DEBUG_STR_LEN];
    va_list args;
    debug_str[0] = '\0';
    /* I'd like to use vsnprintf but can't as it's not ANSI :-( */
    va_start (args, msg);
    vsprintf ((char *)debug_str,msg,args);
    va_end(args);
    if (f_log_fd == NULL)
    {
        f_log_fd = fopen (LOG_FILE_NAME,"a");
    }
    if (f_log_fd != NULL)
    {
        fwrite (debug_str,strlen(debug_str),1,f_log_fd);
        fflush(f_log_fd);
    }
#endif
}

void PDclose_log_file(void)
{
#ifdef _WIN32
    if (f_log_fd != NULL)
    {
        fclose(f_log_fd);
        f_log_fd = NULL;
    }
#endif
}

void PDstart_logging(void)
{
#ifdef _WIN32
    struct tm *the_tm;
    char time_string[100];
    the_tm = localtime(&f_secs);
    /* asctime() returns \n on end of string. remove it now. */
    strcpy (time_string,asctime(the_tm));
    time_string[strlen(time_string)-1] = '\0';
    sprintf (tempStringBuffer,"--- Log started %s ---\n",time_string);
    PDwrite_log_file(tempStringBuffer);
#endif /*_WIN32*/
}

void PDstop_logging(void)
{
#ifdef _WIN32
    struct tm *the_tm;
    char time_string[100];
    the_tm = localtime(&f_secs);
    /* asctime() returns \n on end of string. remove it now. */
    strcpy (time_string,asctime(the_tm));
    time_string[strlen(time_string)-1] = '\0';
    sprintf (tempStringBuffer,"--- Log stopped %s ---\n",time_string);
    PDwrite_log_file(tempStringBuffer);
#endif /*_WIN32*/
}

#if defined JAVA_PROFILE

/* Set by methods in com.nds.lang.Runtime.EnableProfiling(boolean enable) */
u8 gbProfilingEnabled = 0;
u8 gbDumpProfile = 0;

#define LONGLONG long long
#define MAXLONGLONG ((long long)((unsigned long long)~0 >> 1))


static FILE *f_profile_fd = NULL;

static void writeProfileFile(const char *msg, ...)
{
    static char debug_str[DEBUG_STR_LEN];
    va_list args;
    debug_str[0] = '\0';
    /* I'd like to use vsnprintf but can't as it's not ANSI :-( */
    va_start (args, msg);
    vsprintf ((char *)debug_str,msg,args);
    va_end(args);
    if (f_profile_fd == NULL)
    {
        f_profile_fd = fopen (PROFILE_FILE_NAME,"w");
    }
    if (f_profile_fd != NULL)
    {
        fwrite (debug_str,strlen(debug_str),1,f_profile_fd);
    }
}

static void closeProfileLog(void)
{
    if (f_profile_fd != NULL)
    {
        fclose (f_profile_fd);
        f_profile_fd = NULL;
    }
}

struct MethodInfo {
    i32 m_call_count;
    LONGLONG m_time_min;
    LONGLONG m_time_max;
    LONGLONG m_time_total;
};

NameTree            s_coverage_tree;
NameBuffer          s_coverage_name_buffer;
struct MethodInfo   *s_method_infos = NULL;
int                 s_coverage_tree_init = 0;

#define NUM_MAX_COVERAGE_NODES 0x7fff

void
PDmethod_called(u8 *cls_name, u8 *meth_name, u8 *meth_desc,
                i32 time_sec, i32 time_usec)
{
    int len_cls = strlen((char*)cls_name);
    int len_name = strlen((char*)meth_name);
    int len_desc = strlen((char*)meth_desc);
    u16 node_index;
    u8  *name = (u8 *)malloc(len_cls + len_name + len_desc + 2);
    int i;

    memcpy(name + 0, cls_name, len_cls);
    name[len_cls++] = '.';
    memcpy(name + len_cls, meth_name, len_name);
    memcpy(name + len_cls + len_name, meth_desc, len_desc+1);

    if(!s_coverage_tree_init)
    {
        s_coverage_tree_init = 1;
        s_coverage_name_buffer.base_data = NULL;
        s_coverage_name_buffer.data = malloc(16*1024);
        s_coverage_name_buffer.size = 16*1024;
        s_coverage_name_buffer.used = 0;
        init_tree(&s_coverage_tree, &s_coverage_name_buffer, (u16)NUM_MAX_COVERAGE_NODES);
        s_method_infos = (struct MethodInfo*)malloc(NUM_MAX_COVERAGE_NODES * sizeof(struct MethodInfo));
        memset (s_method_infos, 0, NUM_MAX_COVERAGE_NODES * sizeof(struct MethodInfo));
        for(i = 0; i < NUM_MAX_COVERAGE_NODES; i++)
        {
            s_method_infos[i].m_time_min = MAXLONGLONG;
        }
    }
    node_index = add_tree_node(&s_coverage_tree, name);
    if(node_index != INVALID_ID_U16)
    {
        struct MethodInfo * info = &s_method_infos[node_index];

        LONGLONG time = (((LONGLONG)time_sec) * 1000000) + (((LONGLONG)time_usec));
        if(info->m_time_min > time)
        {
            info->m_time_min = time;
        }
        if(((LONGLONG)info->m_time_max) < time)
        {
            info->m_time_max = time;
        }
        info->m_time_total += time;
        info->m_call_count++;
    }
    free (name);
}

void PDdump_profile()
{
    u16 *stack;
    int top = -1;
    if(!s_coverage_tree_init)
    {
        return;
    }

    /* Use malloc and free to leave the API heap in the same state as a STB build (which does
       not have profiling support enabled). The coverage tree is also constructed with malloc, so best
       to stick with this as it gets freed in this file */
    stack = (u16*)malloc(sizeof(u16)*(s_coverage_tree.used_nodes+1));
    if (stack != NULL)
    {
        writeProfileFile("VM Engine profile results (all times in micro seconds):\n");
        writeProfileFile("Method name,total hits,total time,average time,min time,max time\n");
        writeProfileFile("----------------------------------------------------------------\n");
        stack[++top] = s_coverage_tree.top_node;
        while(1)
        {
            if(stack[top] == INVALID_ID_U16)
            {
                struct MethodInfo * info;

                if(--top < 0)
                {
                    break;
                }
                info = &s_method_infos[stack[top]];
                /* JamesW, CQ20243 : no change to the access of nodes->offset here as its built on the fly and
                   not read frm the FDR */
                writeProfileFile("%s,%d,%I64d,%I64d,%I64d,%I64d\n",
                                 s_coverage_tree.buf->data +
                                 s_coverage_tree.nodes[stack[top]].offset,
                                 info->m_call_count,
                                 info->m_time_total,
                                 (info->m_call_count > 0)?info->m_time_total/info->m_call_count : 0,
                                 info->m_time_min,
                                 info->m_time_max);
                stack[top] = s_coverage_tree.nodes[stack[top]].right;
            }
            else
            {
                stack[top+1] = s_coverage_tree.nodes[stack[top]].left;
                top++;
            }
        }
        free(stack);
    } /* if (stack != NULL) */
    free(s_coverage_tree.nodes);
    free(s_coverage_name_buffer.data);
    free(s_method_infos);
    s_coverage_tree.nodes = NULL;
    s_coverage_name_buffer.data = NULL;
    s_coverage_tree_init = 0;
    s_method_infos = NULL;
    closeProfileLog();
}

/* ONLY used by the iADK on a PC to get accurate profiling times */
void
PDget_profiling_time(i32 *psec, i32 *pusec)
{
#ifndef __JAVA_PROFILE__
    SYSTEMTIME sysTime;
    LARGE_INTEGER pc;
    static LARGE_INTEGER pf;
    static LARGE_INTEGER init_pc;
    static BOOLEAN first_time=TRUE;
    static BOOLEAN usePerformanceCounter = FALSE;
    if (first_time)
    {
        if (QueryPerformanceCounter(&init_pc))
        {
            if (QueryPerformanceFrequency(&pf))
            {
                usePerformanceCounter = TRUE;
            }
        }
        first_time=FALSE;
    }
    if (usePerformanceCounter)
    {
        QueryPerformanceCounter(&pc);
        *pusec = (u32)((pc.QuadPart - init_pc.QuadPart) / (pf.QuadPart/1000000));
        *psec = (u32)*pusec/1000000;
        *pusec %= 1000000;
    }
    else
    {
        GetSystemTime (&sysTime);
        *psec = sysTime.wSecond;
        *pusec = sysTime.wMilliseconds*1000;
    }
#else
    struct timeval sysTime;
    {
        gettimeofday (&sysTime, NULL);
        *psec = sysTime.tv_sec;
        *pusec = sysTime.tv_usec;
    }
#endif
}

#endif /* JAVA_PROFILE */


void PDSetTimeAndTick(void)
{
    NDS_TIME ndstime;
    STATUS status =  ERROR;

    status = APIGetUtcNdsCurrentTime(&ndstime);

    APIGetOSTime(&start_tick);

    /* If RTC is not initialized, then APIGetUtcNdsCurrentTime will return ERROR
       in which case, we need to initialize the time to the current system time
       by getting it from the OS */
    if (status == OK)
    {
        start_time = NDS_COMM_ConvertNDSTimeToJavaTime(&ndstime);
    }
    else
    {
        start_time  = f_secs;
    }
}

void PDPrintMemoryStatus(void)
{
    ULONG total_size = 0;
    CMM_STATS cmm_stats = {0};
    ULONG current_free_mem = 0, largest_block_size = 0;

    APIGetTotalModuleMemory(APP_AND_ENG_MODULE, &total_size);

    APIMemoryGetStats(&cmm_stats);

    EPGE_DBG(("\n\n\n---------------------------------------------\n"));
    EPGE_DBG(("CMM Total CMI Memory (APP_AND_ENG_MODULE) = %ld \n", total_size));

    EPGE_DBG(("CMM Unfragmented Memory (TOTAL) = %ld \n", cmm_stats.unfrag_memory));
    EPGE_DBG(("CMM Total Free Memory   (TOTAL) = %ld \n", cmm_stats.total_free_memory));

    APIHeapGetTotalMemory(&total_size);
    APIHeapGetMemStats(&current_free_mem, &largest_block_size);

    EPGE_DBG(("HEAP Total Size                   = %ld \n", total_size));
    EPGE_DBG(("HEAP Current Free Memory Size     = %ld \n", current_free_mem));
    EPGE_DBG(("HEAP Largest Available Block Size = %ld \n", largest_block_size));

    EPGE_DBG(("---------------------------------------------\n\n\n\n"));

}


void RestartTimers(void)
{
    if (g_vm_alarm_client_handle != 0)
    {
        APPMGRSetAlarmCall(g_vm_alarm_client_handle, ALARM_CALL_RELOAD);
        f_msecs = 0;
    }
}

