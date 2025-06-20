/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

/*===========================================================================*\
    RNC main thread functions
\*===========================================================================*/


/*****************************************************************************\
  Include files
\*****************************************************************************/
#include <poll.h>
#include <time.h>
#include <errno.h>
#include <stdio.h>
#include <pthread.h>

#include "systemitc_api.h"
#include "systemutil_thread.h"
#include "diag_common.h"

#include "rnc_main.h"
#include "rnc_mt.h"
#include "rnc_utils.h"
/* #define RNC_DUMP_MEMORY_USAGE */
#define BG_TRACE false /* true */
#include "rnc_err.h"  

#include "msg_src.h"

/*****************************************************************************\
  Definitions
\*****************************************************************************/
#define CLK_ID    CLOCK_MONOTONIC /*CLOCK_REALTIME*/

#ifndef INFTIM
#define INFTIM (-1)
#endif /* INFTIM */
#define RNC_THREAD_NAME "RNC_THREAD"

/* index of event queue fd, in pollFdInfo array */
#define EVENT_QUEUE_FD_IDX 0U

#define INTERNAL_MSG_ID_Undef            (0U)
#define INTERNAL_MSG_ID_CallMeDataRef    (1U)
#define INTERNAL_MSG_ID_CallMeDataVal    (2U)
#define INTERNAL_MSG_ID_SetTerminateCb   (3U)
#define INTERNAL_MSG_ID_Terminate        (4U)
#define INTERNAL_MSG_ID_Last             (5U)

#define IN_MAIN_THREAD (pthread_equal(pthread_self(), mainLoopData.thrId))

/* inavlid value for fd in pollFdInfo array */
#define INVALID_FD    -1

/*===========================================================================*/
/*                       Global variables                                    */
/*===========================================================================*/
TmcMainLoopData                    g_mainLoopData = {.thrId = 0};

/*===========================================================================*/
/*                       Private variables                                   */
/*===========================================================================*/
static int                        rnc_init_counter = 0;
/* was event queue created */
static bool                        event_queue_active = false;

/* TMC thread handle */
static SYSTEMUTIL_THR_Thread_t    rnc_main_thread = SYSTEMUTIL_THR_INITIALIZER;

/* maximum concurrent fd to poll on */
#define NUM_POLL_FD                        (10U)

/* maximum concurrent delay requests */
#define NUM_DELAYS                        (10u)

/* entry for poll request info */
typedef struct FD_POLL_INFO_TAG {
    int fd;                /* fd requested the poll */
    int events;            /* requested poll events */
    RNC_MT_POLL_CB cb;    /* callback to be called, when poll returns */
    void *data;            /* data to pass, when cb is called */
} FD_POLL_INFO;

/* actions needed to be taken in main thread context */
typedef enum POLL_ACTION_TAG {
    POLL_ACTION_FD_ADD = 1,
    POLL_ACTION_FD_REMOVE,
} POLL_ACTION;

/* entry for delay request info */
typedef struct DELAY_INFO_TAG
{
    RNC_MT_DELAYED_CALL_H delay_handle;    /* delay handle */
/*lint -save -e43*/
    struct timespec timeout;    /* clock timeout */
/*lint -save +e43*/
    RNC_MT_CB cb;                /* callback to be called, when timeout */
    void *data;                    /* data to pass, when cb is called */
    size_t dataLen;                /* len of data ... */
    bool is_by_val;                /* was data passed by ref */
} DELAY_INFO;

#define MSEC_TO_SEC        1000
#define NSEC_TO_MSEC    1000000
#define NSEC_TO_SEC        1000000000

/* ms to be added to current time, when checking ellapsed timeout */
#define GRACE_TIMEOUT_MS 5

/* inavlid value for fd in pollFdInfo array */
#define INVALID_FD    -1

/******************************************************************************\
  \Variables
\******************************************************************************/

/* array saving extar info per fd, which we poll on */
static FD_POLL_INFO  pollFdInfo[NUM_POLL_FD];

/* array saving delay requests info  */
static DELAY_INFO delay_list[NUM_DELAYS];

/* delay handle counter */
static RNC_MT_DELAYED_CALL_H g_delay_handle = 0U; /* ??? */


/* SYSINIT Notification data */
#define PRE_TERM_DATA_LEN 32
static char        termCbData[PRE_TERM_DATA_LEN];
static bool        termCbDataSet = false;
static RNC_SEM_t rnc_mt_start_thread_sem = RNC_SEM_NULL;
static SYSTEMITC_API_QUEUE    rnc_itc_queue_main;

/*===========================================================================*/
/*                       Private functions                                   */
/*===========================================================================*/
static SYSTEM_STATUS RNC_MT_ThreadCreate(SYSTEMUTIL_CTX_Context* context);/*!< @private function that run the main task*/
void* RncMain(void* args);
static void PrepareToPoll(struct pollfd *fds, unsigned int *p_num_fds, int *p_minimum_timeout);
static bool HandlePollResult(const struct pollfd *fds, uint32_t numFd);
static void HandleThreadEvent(bool *p_keep_on);

static void InitPollInfoArray(void);

static void FreeDelayEntry(DELAY_INFO *p_delay_info);

static void CallDelayedCb (void);
static int GetNextTimeout(void);

static void DelayAddMsecs(struct timespec *timeout, int32_t msec);
static int32_t DelayGetTimeDiff(struct timespec time1,struct timespec time2);
static SYSTEM_STATUS DelayedCallRequest(RNC_MT_CB cb, 
                                        const void *data, 
                                        size_t dataLen, 
                                        uint32_t delayMs, 
                                        bool is_by_val, 
                                        /* out */ RNC_MT_DELAYED_CALL_H *pDelayH);

/*===========================================================================*/
/*                       Implementation                                      */
/*===========================================================================*/
RNC_MSG_STAT RNC_MT_Init(SYSTEMUTIL_CTX_Context* context)
{
    RNC_MSG_STAT        stat = RNC_MSG_STATUS_OK;
    int                    event_fd;
    DIAG_DECLARE_FUNCTION("RNC_MT_Init");

    E_CND( 0 <= rnc_init_counter );

    switch( rnc_init_counter )
    {
    case 0:
        E_AB_CND(NULL != context);
        /* init itc */
        stat = SYSTEMITC_API_Init(); E_AB(stat);

        /* realy init */
        InitPollInfoArray();

        memset( &rnc_itc_queue_main, 0, sizeof(rnc_itc_queue_main) );
        /* create event queue */
        stat = SYSTEMITC_API_CreateEventQueue( &rnc_itc_queue_main ); E_AB(stat);
        event_queue_active = true;

        /* get event queue fd */
        stat = SYSTEMITC_API_GetFileDescriptor( &rnc_itc_queue_main, &event_fd ); E_AB(stat);
        DIAG_LOG_INFO(g_rnc_diag_handle, ("Event queue fd: %d", event_fd));

        /* init thread msg queue fd info */
        pollFdInfo[EVENT_QUEUE_FD_IDX].fd = event_fd;
        pollFdInfo[EVENT_QUEUE_FD_IDX].cb = (RNC_MT_POLL_CB)NULL;
        pollFdInfo[EVENT_QUEUE_FD_IDX].events = (int)(((uint32_t)POLLIN) | ((uint32_t)POLLPRI));
        pollFdInfo[EVENT_QUEUE_FD_IDX].data = NULL;
        
        /* create init semaphore */
        stat = RNC_UTILS_CreateSem( &rnc_mt_start_thread_sem );

        /* create main thread */
        stat = RNC_MT_ThreadCreate( context ); E(stat);

        DIAG_LOG_INFO(g_rnc_diag_handle, ("waiting for MT thread started"));
        (void)RNC_UTILS_LockSem( &rnc_mt_start_thread_sem );
        (void)RNC_UTILS_DestroySem( &rnc_mt_start_thread_sem );
    
        termCbDataSet = false;
        rnc_init_counter++;
        break;
    default:
        /* init from IPC clients */
        E_AB_CND(NULL == context);
        rnc_init_counter++;
        break;
    }
E_EXIT:
    LOG_F_ENDED(stat);
    stat = RNC_UTILS_SetRncStat( stat );
    return stat;
}

RNC_MSG_STAT RNC_MT_Term(void)
{
    SYSTEM_STATUS    stat = RNC_MSG_STATUS_OK;
    SYSTEM_STATUS    stat1 = RNC_MSG_STATUS_OK;
    uint8_t            buf[1];
    void*            thread_return = NULL;

    DIAG_DECLARE_FUNCTION("RNC_MT_Term");

    E_CND( 1 <= rnc_init_counter );

    memset( buf, 0, sizeof(buf) );
    switch( rnc_init_counter )
    {
    case 1:
        /* realy terminate. post exit_event to main thread */
        stat |= SYSTEMITC_API_PostEvent( &rnc_itc_queue_main,
                                        INTERNAL_MSG_ID_Terminate, 
                                        buf, sizeof(buf) );

        CALL_EXT_API("SYSTEMUTIL","SYSTEMUTIL_THR_Join");
        stat |= stat1 = SYSTEMUTIL_THR_Join( &rnc_main_thread, &thread_return );
        EXT_API_RET("SYSTEMUTIL","SYSTEMUTIL_THR_Join",stat1);
        DIAG_LOG_INFO(g_rnc_diag_handle, ("finished successfully. Good bye! stat:0x%08X", stat));
        rnc_init_counter--;
        break;
    default:
        /* terminate from IPC clients */
        rnc_init_counter--;
        break;
    }
E_EXIT:
    stat = RNC_UTILS_SetRncStat( stat );
    return stat;
}

SYSTEM_STATUS RNC_MT_CallByRef(RNC_MT_CB cb, const void *data)
{
    SYSTEM_STATUS    stat = RNC_MSG_STATUS_OK;
    uint8_t            buf[sizeof(cb)+ sizeof(void*)];
    uint8_t*        pWrite = buf;
    
    DIAG_DECLARE_FUNCTION("RNC_MT_CallByRef");

    E_AB_CND(event_queue_active == true);
    E_AB_CND(cb != NULL);
    
    /* copy cb */
    (void)memcpy( pWrite, &cb, sizeof(cb) );
    pWrite += sizeof(cb);
    
    /* copy data pointer */
    (void)memcpy( pWrite, &data, sizeof(void*) );

    stat = SYSTEMITC_API_PostEvent( &rnc_itc_queue_main,
                                    INTERNAL_MSG_ID_CallMeDataRef,
                                    buf, sizeof(buf) ); E_AB(stat);
    
E_AB_EXIT_LABEL /* special macro for "no warn" */
    LOG_F_ENDED(stat);
    stat = RNC_UTILS_SetRncStat( stat );
    return stat;
}

SYSTEM_STATUS RNC_MT_CallByVal(RNC_MT_CB cb, const void *data, size_t dataLen)
{
    SYSTEM_STATUS    stat = RNC_MSG_STATUS_OK;
    uint8_t            buf[SYSTEMITC_API_MAX_PAYLOAD_SIZE];
    uint8_t*        pWrite = buf;

    DIAG_DECLARE_FUNCTION("RNC_MT_CallByVal");

    E_AB_CND(event_queue_active == true);
    E_AB_CND(dataLen <= (SYSTEMITC_API_MAX_PAYLOAD_SIZE - sizeof(cb)));
    E_AB_CND(cb != NULL);
    E_AB_CND((NULL == data) == (0u == dataLen));

    /* copy cb */
    (void)memcpy( pWrite, &cb, sizeof(cb) );
    pWrite += sizeof(cb);

    /* copy dataLen */
    (void)memcpy( pWrite, &dataLen, sizeof(size_t) );
    pWrite += sizeof(size_t);

    /* copy data */
    if( NULL != data )
    {
        (void)memcpy( pWrite, data, dataLen );
    }
    
    stat = SYSTEMITC_API_PostEvent( &rnc_itc_queue_main,
                                    INTERNAL_MSG_ID_CallMeDataVal,
                                    buf, sizeof(cb) + dataLen + sizeof(size_t) ); E_AB(stat);

E_AB_EXIT_LABEL /* special macro for "no warn" */
    LOG_F_ENDED(stat);
    stat = RNC_UTILS_SetRncStat( stat );
    return stat;
}

/*===========================================================================*/
SYSTEM_STATUS RNC_MT_DelayedCallByRef(RNC_MT_CB cb, const void *data, uint32_t delayMs, /* out */ RNC_MT_DELAYED_CALL_H *pDelayH)
{
    SYSTEM_STATUS stat;
    DIAG_DECLARE_FUNCTION("RNC_MT_DelayedCallByRef");

    E_AB_SET (IN_RNC_MAIN_THREAD, stat, RNC_MSG_STATUS_FAILURE);

    stat = DelayedCallRequest( cb, data, sizeof(data), delayMs,  false /* is_by_val */, pDelayH );

E_AB_EXIT_LABEL /* special macro for "no warn" */
    return stat;
}

/*===========================================================================*/
#if NEED_THIS
SYSTEM_STATUS RNC_MT_DelayedCallByVal(RNC_MT_CB cb, const void *data, size_t dataLen, uint32_t delayMs, /* out */ RNC_MT_DELAYED_CALL_H *pDelayH)
{
    SYSTEM_STATUS stat;

    DIAG_DECLARE_FUNCTION("RNC_MT_DelayedCallByVal");

    E_AB_SET (IN_RNC_MAIN_THREAD, stat, RNC_MSG_STATUS_FAILURE);

    stat = DelayedCallRequest( cb, data, sizeof(data), delayMs,  true /* is_by_val */, pDelayH );

E_EXIT:

    return stat;
}
#endif
/*===========================================================================*/
void RNC_MT_DelayedCallCancel(RNC_MT_DELAYED_CALL_H *pDelayH, bool isTerm)
{
    uint32_t i;
    DIAG_DECLARE_FUNCTION("RNC_MT_DelayedCallCancel");

    isTerm = isTerm;
    E_AB_CND(IN_RNC_MAIN_THREAD || isTerm);
    
    if( RNC_MT_DELAYED_CALL_NULL != (*pDelayH) )
    {
        for( i = 0U; i < NUM_DELAYS; i++ )
        {
            if( delay_list[ i ].delay_handle == (*pDelayH) )
            {
                DIAG_LOG_INFO(g_rnc_diag_handle, ("delayH:%u at idx:%u cb@%p data%s@%p",
                                                      (*pDelayH), i, delay_list[i].cb,
                                                      (delay_list[i].is_by_val) ? "[by val]" : "", 
                                                      delay_list[i].data));
                FreeDelayEntry( &delay_list[ i ] );
                break;
            }
        }
        /*
        if( i == NUM_DELAYS )
        {
            DIAG_LOG_WARN(g_rnc_diag_handle, ("delay_handle:%u, not found", (*pDelayH)));
        }
        */
        (*pDelayH) = RNC_MT_DELAYED_CALL_NULL;
    }
    
E_AB_EXIT_LABEL /* special macro for "no warn" */
    return;

}


/*===========================================================================*/
SYSTEM_STATUS RNC_MT_SetTerminateCallback(RNC_MT_CB cb, const void *data, size_t dataLen)
{
    SYSTEM_STATUS    stat = RNC_MSG_STATUS_OK;
    uint8_t            buf[SYSTEMITC_API_MAX_PAYLOAD_SIZE];
    uint8_t*        pWrite = buf;

    DIAG_DECLARE_FUNCTION("RNC_MT_SetTerminateCallback");

    E_AB_CND(event_queue_active == true);
    E_AB_CND(dataLen <= (SYSTEMITC_API_MAX_PAYLOAD_SIZE - sizeof(cb)));
    E_AB_CND(cb != NULL);
    E_AB_CND((NULL == data) == (0u == dataLen));

    /* copy cb */
    (void)memcpy( pWrite, &cb, sizeof(cb) );
    pWrite += sizeof(cb);

    /* copy dataLen */
    (void)memcpy( pWrite, &dataLen, sizeof(size_t) );
    pWrite += sizeof(size_t);

    /* copy data */
    if( NULL != data )
    {
        (void)memcpy( pWrite, data, dataLen );
    }
    
    stat = SYSTEMITC_API_PostEvent( &rnc_itc_queue_main,
                                    INTERNAL_MSG_ID_SetTerminateCb,
                                    buf, sizeof(cb) + dataLen + sizeof(size_t) ); E_AB(stat);

E_AB_EXIT_LABEL /* special macro for "no warn" */
    LOG_F_ENDED(stat);
    stat = RNC_UTILS_SetRncStat( stat );
    return stat;
}

SYSTEM_STATUS RNC_MT_PollAdd(int fd, short events, RNC_MT_POLL_CB pollCb, void *data)
{
    SYSTEM_STATUS    stat = RNC_MSG_STATUS_OK;
    uint32_t        i;
    
    DIAG_DECLARE_FUNCTION("RNC_MT_PollAdd");

    E_AB_SET (pollCb != NULL, stat, RNC_MSG_STATUS_FAILURE);
    E_AB_SET (IN_RNC_MAIN_THREAD, stat, RNC_MSG_STATUS_FAILURE);
    
    for( i = 0U; i < NUM_POLL_FD; i++ )
    {
        if( INVALID_FD == pollFdInfo[ i ].fd ) 
        {
            break;
        }
    }
    E_SET( i != NUM_POLL_FD, stat, RNC_MSG_STATUS_FAILURE);

    DIAG_LOG_INFO(g_rnc_diag_handle, ("idx = %u, fd = %d, events = 0x%04X, cb@%p, data@%p", i, fd, events, pollCb, data));

    pollFdInfo[i].cb = pollCb;
    pollFdInfo[i].data = data;
    pollFdInfo[i].events = events;
    pollFdInfo[i].fd = fd;
    
E_EXIT:
    LOG_F_ENDED(stat);
    stat = RNC_UTILS_SetRncStat( stat );
    return stat;
}

void RNC_MT_PollRemove(int fd, short events)
{
    uint32_t i, ev;
    DIAG_DECLARE_FUNCTION("RNC_MT_PollRemove");

    E_AB_CND( IN_RNC_MAIN_THREAD );

    DIAG_LOG_INFO(g_rnc_diag_handle, ("fd = %d, events = 0x%04X", fd, events));

    for( i = 0U ; i < NUM_POLL_FD ; i++)
    {
        if( pollFdInfo[i].fd != fd )
        {
            continue;
        }

        /* if events == -1 then all bits set 0 */
        ev = ((uint32_t)( 
                ((uint32_t)pollFdInfo[i].events) & 
                ((uint32_t)(~((uint32_t)events))) 
                            ));
        pollFdInfo[ i ].events = ((int)ev);

        if( pollFdInfo[i].events == 0 )
        {
            DIAG_LOG_INFO(g_rnc_diag_handle, ("removing %u). fd = %d", i, pollFdInfo[i].fd));
            pollFdInfo[i].fd = INVALID_FD;
        }
    }

E_AB_EXIT_LABEL /* special macro for "no warn" */
    return;
}

/*===========================================================================*/
static SYSTEM_STATUS RNC_MT_ThreadCreate(SYSTEMUTIL_CTX_Context* context)
{
    SYSTEM_STATUS stat = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_MT_ThreadCreate");
    
    E_AB_CND(NULL != context);
    DIAG_LOG_INFO(g_rnc_diag_handle, ("start"));

    stat = SYSTEMUTIL_THR_InitThreadParamFromConfigFile( &rnc_main_thread,
                                                        RNC_CFG_FILE_NAME,
                                                        RNC_THREAD_NAME ); E_AB(stat);
    stat = SYSTEMUTIL_THR_Create( &rnc_main_thread,
                                RNC_THREAD_NAME,
                                RncMain,
                                NULL,
                                *context ); E_AB(stat);
    
E_AB_EXIT_LABEL /* special macro for "no warn" */
    LOG_F_ENDED(stat);
    stat = RNC_UTILS_SetRncStat( stat );
    return stat;
}

/*===========================================================================*/
/**  @brief TMC's main ITC handling thread
  *
  *  @param[in] args - Not used
  *
  *  @return Should run "forever" (pending receipt exit_event), but will return NULL if terminated.
  *
  */
/*===========================================================================*/

void* RncMain(void* args)
{
    bool            keep_on = true;
    int                pollRv;
    struct pollfd    pollFd[NUM_POLL_FD];    /* array to give poll() function */
    uint32_t        numFd = 0u;                    /* number of fd's */
    int                timeout;
    RNC_MT_CB        cb;
    uint8_t*        pData = NULL;
    size_t            dataLen;
    static int        ret_val = 0;

    DIAG_DECLARE_FUNCTION("RncMain");

    g_mainLoopData.thrId = pthread_self();
    /*lint -save -e718 -e746*/
    RNC_OS_GetMonotonic( &g_mainLoopData.timeS );
    /*lint -save +e718 +e746*/

    /* Fix to prevent LINT telling us args should be a const parameter */
    args = args;

    /* release senmaphore for Init */
    (void)RNC_UTILS_UnlockSem( &rnc_mt_start_thread_sem );
    DIAG_LOG_INFO(g_rnc_diag_handle, ("Main loop start!"));

    /* TMC main loop !!! */
    while( keep_on )
    {
        /* initialize requested fd to poll on */
        PrepareToPoll( pollFd, &numFd, &timeout );

        while( ( pollRv = poll( pollFd, (nfds_t)numFd, timeout ) ) < 0 )
        {
            E_CND_PRINT_WARN( EINTR != errno );
        }
/*lint -save -e718*/
        RNC_OS_GetMonotonic(&g_mainLoopData.timeS );
/*lint -save +e718*/

        if( 0 == pollRv )
        {
            /* timeout */
            LOG_BG(("time out"));
        }
        else 
        {
            /* true event */
            keep_on = HandlePollResult( pollFd, numFd );
        } 
        CallDelayedCb();
    }
    /* end of TMC main loop !!! */
    (void)SYSTEMITC_API_DeleteEventQueue( &rnc_itc_queue_main );
    if( true == termCbDataSet )
    {
        /* call to     SYSINIT_API_NotifyRunLevelChanged( handle, notification ) */
        (void)memcpy( &cb, termCbData, sizeof(cb) );
        pData = ((uint8_t*)termCbData) + sizeof(cb);
        (void)memcpy( &dataLen, pData, sizeof(size_t) );
        pData += sizeof(size_t);
        /* call event handler */
        E_AB_CND( NULL != cb );
        cb( pData, dataLen );
E_AB_EXIT_LABEL
        termCbDataSet = false;
    }

    DIAG_LOG_INFO(g_rnc_diag_handle, ("RNC thread finished successfully."));
    /* no warning ! */
    return SYSTEMUTIL_THR_Exit( (void*)&ret_val ), (void*)&ret_val;
}

/*===========================================================================*/
#if NEED_THIS
const struct timespec* RNS_MT_GetLoopTime(void)
{
    DIAG_DECLARE_FUNCTION("RNS_MT_GetLoopTime");
    
    DIAG_LOG_WARN(g_rnc_diag_handle, ("Temporary not check loop time..."));
    /* see TODO 1234 */
    return &(g_mainLoopData.timeS);
}
#endif
/*===========================================================================*/
static void PrepareToPoll(struct pollfd *fds,  unsigned int *p_num_fds,  int *p_minimum_timeout)
{
    uint32_t srcI;
#if NEED_REMOVE_EVENTS /* run this code if remove events need... */
    uint32_t dstI;
    uint32_t ev;
#endif    
    DIAG_DECLARE_FUNCTION("PrepareToPoll");
    
    /* initialize requested fd to poll on */
    *p_num_fds = 0u;
    LOG_BG(("=================================="));
    for( srcI = 0U; srcI < NUM_POLL_FD; srcI++ )
    {
        if( pollFdInfo[ srcI ].fd == INVALID_FD )
        {
            continue;
        }
#if NEED_REMOVE_EVENTS /* run this code if remove events need... */
        for( dstI = 0U ; dstI < *p_num_fds; dstI++ )
        {
            if( fds[ dstI ].fd == pollFdInfo[ srcI ].fd )
            {
                ev = (uint32_t)pollFdInfo[ srcI ].events; 
                ev = ( ((uint32_t)fds[ dstI ].events) | ev );
                fds[ dstI ].events = (int16_t)((uint16_t)ev);
                break;
            }
        }
        if( dstI < *p_num_fds )
        {
            continue;
        }
#endif
        fds[ *p_num_fds ].fd = pollFdInfo[ srcI ].fd;
        fds[ *p_num_fds ].events = (int16_t)((uint16_t)pollFdInfo[ srcI ].events);
        fds[ *p_num_fds ].revents = 0;
        LOG_BG(("%d). add fd: %d to poll input", *p_num_fds, fds[ *p_num_fds ].fd));
        (*p_num_fds)++;
    
    }
    LOG_BG(("=== numFd = %d in poll request ===", *p_num_fds));
    
    *p_minimum_timeout = GetNextTimeout();
    return;
}

/*===========================================================================*/
static void FreeDelayEntry(DELAY_INFO *p_delay_info)
{
    p_delay_info->delay_handle= RNC_MT_DELAYED_CALL_NULL;
#if NEED_THIS
    if( p_delay_info->is_by_val )
    {
        RNC_UTILS_CheckFreeSetNull( (void**)&p_delay_info->data );
    }
#endif
}

/*===========================================================================*/
static int GetNextTimeout(void)
{
    uint32_t            i;
    uint32_t            i_minDiff = 0u;
    struct timespec        curr_time;
    int32_t                minDiff = INFTIM;
    int32_t                tmpDiff;
    bool                delay_requested = false;

    DIAG_DECLARE_FUNCTION("GetNextTimeout");

    RNC_OS_GetMonotonic(&curr_time);

    /* find nearest timeout */
    for(i=0U; i<NUM_DELAYS; i++)
    {
        if(delay_list[i].delay_handle != RNC_MT_DELAYED_CALL_NULL)
        {
            tmpDiff = DelayGetTimeDiff (curr_time, delay_list[i].timeout);
            if ((delay_requested == false) || (tmpDiff < minDiff))
            {
                minDiff = tmpDiff;
                delay_requested = true;
                i_minDiff = i;
            }
        }
    }
    
    if( delay_requested == true )
    {
    if(  minDiff < INFTIM )
        {
            DIAG_LOG_WARN(g_rnc_diag_handle, ("found negative diff=%d at idx=%u returning 1 Sec instead", minDiff, i_minDiff));
            minDiff = MSEC;
        }
        else if( INFTIM == minDiff )
        {
            /* DelayGetTimeDiff() return -1, same as infinity... */
            DIAG_LOG_WARN(g_rnc_diag_handle, ("Infinite timeout at idx=%u returning 1 Sec instead", i_minDiff));
            minDiff = MSEC;
        }
#if (0)
        else
        {
            DIAG_LOG_INFO(g_rnc_diag_handle, ("Regular timeout at idx=%u returning %d", i_minDiff, minDiff));
        }
#endif
    }
    else
    {
        DIAG_LOG_MIL(g_rnc_diag_handle, ("--: Infinite timeout, delay is not required."));
    }
    return minDiff;
}

/*===========================================================================*/

static void CallDelayedCb (void)
{
    uint32_t        i;
    struct timespec    curr_time;
    int32_t            res;
    bool            cbFound;
    DELAY_INFO        cbInfo;

    DIAG_DECLARE_FUNCTION("CallDelayedCb");

    /* loop as long delayed calls are found, because new calls may be added while processing other call */
    do{
        cbFound = false;
        RNC_OS_GetMonotonic(&curr_time);

#if ( 0 )        
        DIAG_LOG_INFO(g_rnc_diag_handle, ("processing at %u.%u", curr_time.tv_sec, curr_time.tv_nsec));
#endif
        DelayAddMsecs( &curr_time, GRACE_TIMEOUT_MS );

        /* find elapsed timeout */
        for(i=0U; i<NUM_DELAYS; i++)
        {
            if(delay_list[i].delay_handle != RNC_MT_DELAYED_CALL_NULL)
            {
                res = DelayGetTimeDiff(curr_time, delay_list[i].timeout);

#if ( 0 )                
                DIAG_LOG_INFO(g_rnc_diag_handle, ("%u(H:%u)] at %u.%u diff=%d", i, delay_list[i].delay_handle,
                                            delay_list[i].timeout.tv_sec, delay_list[i].timeout.tv_nsec, res));
#endif
                if (res <= 0)
                {

#if ( 0 )    
                    DIAG_LOG_INFO(g_rnc_diag_handle, ("calling cb%p delay_handle=%u", delay_list[i].cb, delay_list[i].delay_handle));
#endif                     

                    /* removing the CB from the list, to avoid it being deleted while procesing the CB itself */
                    cbInfo = delay_list[i];
                    delay_list[i].delay_handle = RNC_MT_DELAYED_CALL_NULL;

                    /* call delayed callback */
                    cbInfo.cb( cbInfo.data, cbInfo.dataLen );

                    FreeDelayEntry( &cbInfo );
                    cbFound = true;
                } /* res  <  0 */
            }
        } /* for */
    } while(cbFound); 

    return;
}

/*===========================================================================*/
/*lint -save -e818*/
static void DelayAddMsecs(struct timespec *timeout, int32_t msec)
{
    int32_t sec = msec / MSEC_TO_SEC;
    int32_t msec_left = msec - (sec*MSEC_TO_SEC);
    int32_t nsec_add = msec_left*NSEC_TO_MSEC;


    timeout->tv_sec += sec;
    timeout->tv_nsec += nsec_add;

    if( timeout->tv_nsec >= NSEC_TO_SEC )
    {
        timeout->tv_nsec -= NSEC_TO_SEC;
        timeout->tv_sec += 1;
    }

}
/*lint -save +e818*/

/*===========================================================================*/
static int32_t DelayGetTimeDiff(struct timespec time1,struct timespec time2)
{
    return ((int32_t)((time2.tv_sec - time1.tv_sec)*MSEC_TO_SEC) + (int32_t)((time2.tv_nsec-time1.tv_nsec)/NSEC_TO_MSEC));
}

/*===========================================================================*/
/* delayed call functionality */
static SYSTEM_STATUS DelayedCallRequest(RNC_MT_CB cb, 
                                        const void *data, 
                                        size_t dataLen, 
                                        uint32_t delayMs, 
                                        bool is_by_val, 
                                        /* out */ RNC_MT_DELAYED_CALL_H *pDelayH)
{
    SYSTEM_STATUS    stat = RNC_MSG_STATUS_OK;
    uint32_t        i = 0u;
    bool            memAlloc = false;
    DIAG_DECLARE_FUNCTION("DelayedCallRequest");

    E_AB_CND(cb != NULL);

    *pDelayH = RNC_MT_DELAYED_CALL_NULL;
    
    for( i = 0U; i < NUM_DELAYS; i++ )
    {
        if( delay_list[ i ].delay_handle == RNC_MT_DELAYED_CALL_NULL )
        {
            break;
        }
    }
    E_CND(i != NUM_DELAYS);

    delay_list[i].cb = cb;

    delay_list[i].is_by_val = is_by_val;
#if NEED_THIS
    if( is_by_val )
    {
        delay_list[i].data = RNC_UTILS_Alloc( dataLen );
        E_AB_CND(delay_list[i].data != NULL);
        memAlloc = true;
        memcpy( delay_list[ i ].data, data, dataLen );
    }
    else
#else
    E_AB_CND( !is_by_val );
    {
        delay_list[i].data = (void*)data;
    }
#endif
    delay_list[i].dataLen = dataLen;

    /*    set timeout value */
    RNC_OS_GetMonotonic(&(delay_list[i].timeout) );
    DelayAddMsecs( &(delay_list[i].timeout), (int32_t)delayMs );

    g_delay_handle++;

    delay_list[i].delay_handle = g_delay_handle;
    if( pDelayH )
    {
        *pDelayH = g_delay_handle;
    }

#if ( 0 )
    DIAG_LOG_INFO(g_rnc_diag_handle, ("new timer idx=%u H=%u, cb@%p data%s@%p delay=%umSec expected=%u.%u",
                                        i, delay_list[i].delay_handle, cb, (is_by_val) ? "[by val]" : "", 
                                        delay_list[i].data, delayMs, delay_list[i].timeout.tv_sec, 
                                        delay_list[i].timeout.tv_nsec));

#endif    

    stat = RNC_MSG_STATUS_OK;

E_EXIT:

    /* cleanup in case of error */
    if (stat != RNC_MSG_STATUS_OK)
    {
        if( memAlloc )
        {
            RNC_UTILS_CheckFreeSetNull( (void**)&delay_list[i].data );
            delay_list[i].dataLen = 0u;
        }
    }

    return stat;
}

/*===========================================================================*/
static void InitPollInfoArray (void)
{
    uint32_t i;
    
    for(i=0U; i<NUM_POLL_FD; i++)
    {
        pollFdInfo[i].fd = INVALID_FD;
    }
}

/*===========================================================================*/
static bool HandlePollResult(const struct pollfd *fds, uint32_t numFd)
{
    bool        keepOn = true; /* rv */
    uint32_t    fdI; /* index in polled fd list */
    uint32_t    handlerI /* index in handler list */;
    bool        reventsRead;

    DIAG_DECLARE_FUNCTION("HandlePollResult");
    
    for( fdI = 0U; fdI < numFd; fdI++ )
    {
        if( 0 == fds[ fdI ].revents )
        {
            continue;
        }

        reventsRead = false;

        for( handlerI = 0U; handlerI < NUM_POLL_FD; handlerI++ )
        {
            if( pollFdInfo[ handlerI ].fd != fds[ fdI ].fd )
            {
                continue;
            }

            if( ((uint32_t)pollFdInfo[ handlerI ].events) & ((uint32_t)fds[ fdI ].revents) )
            {
                reventsRead = true;
                DIAG_LOG_INFO(g_rnc_diag_handle, ("%s event. %u). fd:%d, revents:0x%04X",
                                                ( EVENT_QUEUE_FD_IDX == handlerI ) ? "RNC internal" : "callback",
                                                fdI,
                                                fds[fdI].fd,
                                                fds[fdI].revents));

                if( EVENT_QUEUE_FD_IDX == handlerI )
                {
                    HandleThreadEvent( &keepOn );
                }
                else
                {
                    pollFdInfo[ handlerI ].cb( pollFdInfo[ handlerI ].fd, pollFdInfo[ handlerI ].data );
                }
            }
        }

        if( !reventsRead )
        {
            DIAG_LOG_WARN(g_rnc_diag_handle, ("%d). fd:%d, revents:0x%04X not handled by any handler", fdI, fds[fdI].fd, fds[fdI].revents));
        }
    }

    return keepOn;
}

/*===========================================================================*/
static void HandleThreadEvent(bool *p_keep_on)
{
    SYSTEM_STATUS    stat;
    uint8_t            payload [SYSTEMITC_API_MAX_PAYLOAD_SIZE];
#ifdef ENABLE_LP64_SUPPORT
    size_t          payload_size = SYSTEMITC_API_MAX_PAYLOAD_SIZE;
    uintptr_t       event;
#else
    uint32_t        payload_size = SYSTEMITC_API_MAX_PAYLOAD_SIZE;
    uint32_t        event; 
#endif /*ENABLE_LP64_SUPPORT*/
    RNC_MT_CB        cb;
    uint8_t*        pData = NULL;
    size_t            dataLen;        
    DIAG_DECLARE_FUNCTION("HandleThreadEvent");

    /* read event */
    stat = SYSTEMITC_API_ReadEvent( &rnc_itc_queue_main,
                                    &event,
                                    (void*)payload,
                                    &payload_size ); E(stat);

    switch( event )
    {
    case INTERNAL_MSG_ID_CallMeDataRef:
        (void)memcpy( &cb, payload, sizeof(cb) );
        (void)memcpy( &pData, payload + sizeof(cb), sizeof(pData) );
        E_AB_CND(cb!=NULL);
        cb( pData, sizeof(void*) );
        break;

    case INTERNAL_MSG_ID_CallMeDataVal:
        (void)memcpy( &cb, payload, sizeof(cb) );
        pData = payload + sizeof(cb);
        (void)memcpy( &dataLen, pData, sizeof(size_t) );
        pData += sizeof(size_t);
        /* call event handler */
        E_AB_CND(cb!=NULL);
        cb( pData, dataLen );
        break;

    case INTERNAL_MSG_ID_SetTerminateCb:
        E_AB_CND( (sizeof(RNC_MT_CB)+sizeof(size_t)+(2u*sizeof(int))) == payload_size );
        memcpy( termCbData, payload, payload_size );
        termCbDataSet = true;
        break;

    case INTERNAL_MSG_ID_Terminate:
        DIAG_LOG_INFO(g_rnc_diag_handle, ("INTERNAL_MSG_ID_Terminate"));
        *p_keep_on = false;
        break;

    default:
        DIAG_LOG_ERROR(g_rnc_diag_handle, ("unknown event=%u", event));
        break;
    } /* switch event*/
E_EXIT:
    return;
}

/*===========================================================================*/
int RNC_MT_IsFirstInit(void)
{
    return ( 0 == rnc_init_counter );
}

/*===========================================================================*/
/** Object to be used in RNC_MT_AsyncFunc helper below */
typedef struct RNC_MT_AsyncFuncData_Tag
{
    RNC_SEM_t       sem;
    SYSTEM_STATUS   stat;
    void*           data;
    RNC_MT_ASYNC_CB cb;
} RNC_MT_AsyncFuncData;

static void RNC_MT_Deasnychronize_mt(void* data, size_t dataLen)
{
    RNC_MT_AsyncFuncData* fData = data;
    DIAG_DECLARE_FUNCTION("RNC_MT_Deasnychronize_mt");

    E_CND(IN_RNC_MAIN_THREAD);
    fData->stat = fData->cb( fData->data );
    (void)RNC_UTILS_UnlockSem( &(fData->sem) );
E_EXIT:
    return;
}

SYSTEM_STATUS RNC_MT_Deasnychronize_debug(RNC_MT_ASYNC_CB cb, void *data, const char * funcName)
{
    DIAG_DECLARE_FUNCTION("RNC_MT_Deasnychronize");
    if( IN_RNC_MAIN_THREAD )
    {
        return cb(data);
    }
    else
    {
        RNC_MT_AsyncFuncData fData = {.sem = { .pSem = NULL }, .stat = RNC_MSG_STATUS_OK, .data = data, .cb = cb};

        fData.stat = RNC_UTILS_CreateSem( &(fData.sem) ); E( fData.stat );

        RNC_MT_CallByRef( RNC_MT_Deasnychronize_mt, (const void*)&fData );

        (void)RNC_UTILS_LockSem( &(fData.sem) );
E_EXIT:
        if (RNC_UTILS_IsAllocSem( &fData.sem) )
        {
            (void)RNC_UTILS_DestroySem( &(fData.sem) );
        }
        return fData.stat;
    }
}

