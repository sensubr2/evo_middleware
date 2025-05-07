#include "stdio.h"
#include "stdint.h"
#include "mcm_common.h"
#include "svm_captrans_esdecode.h"
#include "hnsm_api.h"
#include "apitype.h"
#include "xstd.h"
#include "zconf.h"
#include "zlib.h"
#include "type.h"
#include "systemutil_thread.h"
#include "systemalarm.h"

//typedef signed long long xint64_t;
//typedef unsigned long long xuint64_t;

static ClockValue f_current_stc = {0U, 22500U};   /* Corresponds to 250ms */
static ClockValue f_alarm_stc = {0U, 0U};
static SVM_CAPTRANS_STC_ALARM f_alarm_func = NULL;
static SVM_CAPTRANS_STC_TAG f_alarm_tag = 0U;
static SVM_CAPTRANS_STC_USER_COOKIE f_alarm_user_cookie = 0U;
static SYSTEMUTIL_THR_Mutex_t f_stc_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;


static SVM_CAPTRANS_STC_TAG f_stc_tag = 0U;
static ULONG ConvertPtsToMilliSeconds(ClockValue val);
static ULONG CalculateDelay(ClockValue pts, ClockValue stc );
static void TimerCallback(ULONG tag, ULONG handle);

#if 0
#define xint64_t_cmp(pval_a, pval_b) ( ((*pval_a) > (*pval_b)) ? 1 :          \
                                       (((*pval_a) == (*pval_b)) ? 0 : -1) )
#define xint64_t_sub(pval_a, pval_b) ( (*pval_a) - (*pval_b) )
#define xint64_t_add(pval_a, pval_b) ( (*pval_a) + (*pval_b) )
#define xint64_t_div(pval_a, pval_b) ( (*pval_a) / (*pval_b) )
#define xint64_t_mult(pval_a, pval_b)( (*pval_a) * (*pval_b) )

#define i32_to_xint64_t(high, low)   ( (((xint64_t) high) << 32U) | (xint64_t)low )
#define xint64_t_high(pval)          ( (long) ((*pval) >> 32) )
#define xint64_t_low(pval)           ( (unsigned long) (*pval) )
const xint64_t i64minus_one = -1;
#endif

SYSTEM_STATUS SVM_CAPTRANS_ESDECODE_RegisterEx(
                                      SVM_CAPTRANS_ESDECODE_COMPONENT_HANDLE comp_handle,
                                      SVM_CAPTRANS_ESDECODE_SET_LOCATORS          pfn_set_locators)
{
    return OK;
}


SYSTEM_STATUS SVM_CAPTRANS_ESDECODE_RegisterMCType(MCM_MEDIACONN_TYPE            mc_type,
                                          ULONG                      supported_types,
                                          SVM_CAPTRANS_ESDECODE_OPEN             pfn_open,
                                          SVM_CAPTRANS_ESDECODE_CONFIGURE        pfn_configure,
                                          SVM_CAPTRANS_ESDECODE_START_FILTERING  pfn_start_filtering,
                                          SVM_CAPTRANS_ESDECODE_START_DECODING   pfn_start_decoding,
                                          SVM_CAPTRANS_ESDECODE_FLUSH_BUFFER     pfn_flush_buffer,
                                          SVM_CAPTRANS_ESDECODE_STOP_FILTERING   pfn_stop_filtering,
                                          SVM_CAPTRANS_ESDECODE_STOP_DECODING    pfn_stop_decoding,
                                          SVM_CAPTRANS_ESDECODE_CLOSE            pfn_close,
                                          SVM_CAPTRANS_ESDECODE_STREAM_HANDLE *comp_handle)
{
    return OK;
}

SYSTEM_STATUS SVM_CAPTRANS_ESDECODE_UnRegister(SVM_CAPTRANS_ESDECODE_COMPONENT_HANDLE comp_handle)
{
     return OK;
}

SYSTEM_STATUS SVM_CAPTRANS_STC_SetPtsAlarm(MCM_MEDIACONN_HANDLE  mc_handle,
                                  ClockValue            pts,
                                  SVM_CAPTRANS_STC_ALARM         alarm_func,
                                  SVM_CAPTRANS_STC_USER_COOKIE   user_cookie,
                                  SVM_CAPTRANS_STC_TAG           *tag)
{
    SYSTEM_STATUS status = NOT_OK;
    ULONG delay;
    SYSTEMALARM_ALARM_HANDLE handle = SYSTEMALARM_HANDLE_ILLEGAL;
    ClockValue stc;
    //MOCK_ALARM_INSTANCE alarm_instance = {0};
   // ES_DECODER_INSTANCE *es_decoder_instance = NULL;

    SVM_CAPTRANS_STC_GetCurrentStreamTime(mc_handle,&stc);
    delay = CalculateDelay(pts, stc);

    //printf("\n RSH: SVM_CAPTRANS_STC_SetPtsAlarm: delay is %d , sleep at %d ticks ",delay, OSTimeGet());
    sleep(delay);
    //printf("\n RSH: Woken up after sleep.. Time now is %d ticks \n", OSTimeGet());
    *tag = 1;

    printf("Calling alarm callback \n");
    alarm_func(*tag,pts,user_cookie);
    return status;
}

static void TimerCallback(ULONG tag, ULONG handle)
{

}

static ULONG ConvertPtsToMilliSeconds(ClockValue val)
{
    ULONG millis;

    /* There are 90 PTS ticks per millisecond. This function works by first
    doing a right shift on the ClockValue, thereby allowing it to fit into
    a uint32_t, and then dividing the result by 45 to give a total division
    factor of 90. */

    millis = (val.low >> 1U) & 0x7FFFFFFFU; /* ensures that bit 31 = 0 as bits introduced by right shifted are undefined */
    millis |= (val.high << 31U); /* Ensure that bit 31 is set if val.high LSB is set */

    millis /= 45U;

    return millis;
}

static ULONG CalculateDelay(ClockValue pts, ClockValue stc )
{
    ULONG diff;
    ULONG pts_milli;
    ULONG stc_milli;
    ULONG diff_ms = 0;

    /* High part may only be 0 or 1 - raise an error if it isn't */
    if ((pts.high > 1U) || (stc.high > 1U))
    {
        //TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"pts or","  stc out of range"));
    }
    else
    {
        pts_milli = ConvertPtsToMilliSeconds(pts);
        stc_milli = ConvertPtsToMilliSeconds(stc);

        if (pts_milli > stc_milli)
        {
            diff = pts_milli - stc_milli;
                diff_ms = (int32_t)diff;
        }
        else
        {
            diff = stc_milli - pts_milli;
            diff_ms = (0 - (int32_t)diff);
        }
    }
  //  TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CalculateDelay: "," Delay is %ld",diff_ms));
    return diff_ms;
}

SYSTEM_STATUS SVM_CAPTRANS_STC_GetCurrentStreamTime(MCM_MEDIACONN_HANDLE mc_handle,
                                           ClockValue           *stc)
{
    ClockValue local_stc;

    /*
    Initially, f_current_stc_low is set to 250ms.
    Current_stc_low is reset to 250ms when fresh PES data is loaded at the start of each test.
    */
    (void)SYSTEMUTIL_THR_MutexLock(&f_stc_mutex);

    local_stc.high = f_current_stc.high;
    local_stc.low  = f_current_stc.low;       /* Initially set to 250ms */

    *stc = local_stc;

    (void)SYSTEMUTIL_THR_MutexUnlock(&f_stc_mutex);

    return OK;
}

SYSTEM_STATUS SVM_CAPTRANS_STC_AbortPtsAlarm(SVM_CAPTRANS_STC_TAG tag)
{
    return OK;
}

SYSTEM_STATUS SVM_CAPTRANS_ESDECODE_RegisterLocatorConfigForTransfer(
                                      SVM_CAPTRANS_ESDECODE_SET_LOCATORS          pfn_set_locators)
{
    return OK;
}

STATUS HNSMS_SessionGetXconnBySessionHandle(HNSMS_SESSION_HANDLE playSessionID, XCONNECTION *xconn)
{
    *xconn = 5;
    return OK;
}

#if 0
int ZEXPORT deflateInit2_(strm, level, method, windowBits, memLevel, strategy,
  version, stream_size)
{
    return Z_OK;
}

uLong ZEXPORT deflateBound(strm, sourceLen)
{
    return Z_OK;
}

int ZEXPORT deflate (strm, flush)
{
    return Z_OK;
}

int ZEXPORT deflateEnd (strm)
{
    return Z_OK;
}
#endif

ULONG OSTimeGet(void)
{
    return 12345;
}

void OSEnterCritical(void)
{
}

void OSExitCritical(void)
{
}

void *PseudoMalloc (size_t size)
{
    return(malloc(size));
}

void PseudoFree(void *ptr)
{
    free(ptr);
}

