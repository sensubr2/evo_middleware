/*****************************************************************************
*  Copyright (c) 2022  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : IRIS-IMPL
*  Task/Module Name    : IRIS-MPL-DATA-PES
*  File Name           : iris-mpl-data-pes-collector.c
*  Author              : Karthikeyan
*  Originated          :
*
*  Description         : Implementation of IRIS-MPL-DATA-PES MPL layer implementation
*
******************************************************************************/

/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */
/* standard C library and POSIX includes */

/* External dependencies */
#include "type.h"
#include <string.h>
#include "malloc.h"

#include "iris-impl-types.h"
#include "iris-impl-common.h"
#include "iris-mpl-data-internal.h"
#include "iris-mpl-event.h"

#include "systemutil_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_common.h"
#include "systemitc_internal.h"
#include "systemitc_api.h"
#include "systemtime.h"
#include "systemconfig.h"   /* For SYSTEMCONFIG_* */
#include "ldai_tms.h"

#include "iris-mpl-data-impl.h"
#include "iris-impl-util-thread.h"
#include "iris-mpl-data-serv-disc.h"
#include "iris-mpl-data-serv-api.h"
#include "iris-data-impl-serv-mgr.h"
#include "iris-mpl-infra-probe-impl.h"

/* Internal interfaces being implemented by this file */
#include "iris-data-impl-pes-collector.h"
/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */
#define IRIS_DATA_THREAD_NAME           "IRIS_MPL_DATA"
#define IRIS_DATA_THR_CFG_KEY_PREFIX    IRIS_DATA_THREAD_NAME

#define IRIS_DATA_CONFIG_FILENAME       "iris_impl.cfg"

#define DIAG_SEGMENT_NAME               "MPL_DATA"

#define INVALID_FILTER_HANDLE              -1
#define MSECS_PER_TICK                     (10u)   /* 1 tick per 10 milli seconds */
#define IRIS_PMT_SECTION_SIZE              1024

static SYSTEMUTIL_THR_Thread_t  f_iris_mpl_data_thread = SYSTEMUTIL_THR_INITIALIZER;
static SYSTEMITC_API_QUEUE      f_iris_mpl_data_thr_queue;
static int                      f_irisMpl_data_thr_id;
static int32_t                  f_thr_poll_timeout = SYSTEMITC_API_PEND_FOREVER;

IRIS_IMPL_LOG_uiSegmentId_t g_IRIS_MPL_DATA_logging_id;

typedef struct _PES_MODULE_CONFIG {
    uint32_t        m_pes_device_buffer_size;
    uint32_t        m_pes_user_buffer_size;
    uint32_t        m_pes_poll_timeout;
    uint32_t        m_max_bytes_per_read;
} PES_MODULE_CONFIG;

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */
IRIS_MPL_DATA_PES_PARAMS f_iris_data_pes_params;

static PES_MODULE_CONFIG    f_iris_pes_config;

static XCONNECTION f_active_iris_data_xcon = XCONNECTION_INVALID;
/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */

/* ========================================================================= */
/*                         IRIS-SDK MPL API FUNCTIONS                        */
/* ========================================================================= */

static IRIS_IMPL_STATUS Iris_Mpl_Data_PesReadConfig(void);
static void Iris_Mpl_Data_PushPESData( void );
static void Iris_Mpl_Data_HandlePesCollection(void);
static void *Iris_Mpl_Data_PesCollection_Thread(void *arg);
static IRIS_IMPL_STATUS Iris_Mpl_Data_DestroyPesThread(void);
static IRIS_IMPL_STATUS Iris_Mpl_Data_CreatePesThread(void);
static void Iris_Mpl_DataFeedHandler(IRIS_PES_THREAD_EVENT_PAYLOAD *payload,int32_t *p_poll_timeout);
#if defined(BUILD_TYPE_DEBUG) || defined(BUILD_TYPE_RELEASE_DBG)
static char* Iris_Mpl_Data_EventToString(E_IRIS_MPL_DATA_EVENT_CLASS event);
#endif

/*============================================================================*/

/******************************************************************************
 *  Function Name : IRIS_MPL_DATA_PES_Init
 *****************************************************************************/
 /*!
 *  \brief         Initialize thread of MPL PES Data collection
 *
 *
 *  \return        Returns IRIS_IMPL_STATUS.
 *                      IRIS_IMPL_STATUS_OK - if Init succeed
 *                      IRIS_IMPL_STATUS_FAILED - if Init fails
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_DATA_PES_Init( void )
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_FAILED;

    memset(&f_iris_data_pes_params, 0, sizeof(IRIS_MPL_DATA_PES_PARAMS));

    f_iris_data_pes_params.filter_device_handle = INVALID_FILTER_HANDLE;

    /* Register for diag segments for data */
    status = IRIS_IMPL_UTIL_LOG_RegisterTraceSegment(DIAG_SEGMENT_NAME,
                                             strlen(DIAG_SEGMENT_NAME),
                                             &g_IRIS_MPL_DATA_logging_id);

    IRIS_CHECK_STATUS_AB(status,
                "IRIS_IMPL_UTIL_LOG_RegisterTraceSegment(%s) FAILED, status:0X%X",
                DIAG_SEGMENT_NAME, status);

    /* Read IRIS Data related configuration */
    if(!IRIS_SYSTEM_STATUS_IS_OK(status = Iris_Mpl_Data_PesReadConfig()))
    {
        IRIS_LOG_ERROR(("Iris_Mpl_Data_PesReadConfig Failed %u", status ));
    }
    /* Create common thread for IRIS data collection */
    else if(!IRIS_SYSTEM_STATUS_IS_OK(status = Iris_Mpl_Data_CreatePesThread()))
    {
        IRIS_LOG_ERROR(("Iris_Mpl_Data_CreatePesThread %u", status ));
    }
    else if(!IRIS_SYSTEM_STATUS_IS_OK(status = IRIS_IMPL_UTIL_MEM_CreatePool(&f_iris_data_pes_params.poolHandle,
                                                                              f_iris_pes_config.m_pes_user_buffer_size+IRIS_PMT_SECTION_SIZE)))
    {
        IRIS_LOG_ERROR(("IRIS_IMPL_UTIL_MEM_CreatePool %u", status ));
    }
    else
    {
        status = IRIS_IMPL_UTIL_MEM_AllocateStaticP(f_iris_data_pes_params.poolHandle,
                                              f_iris_pes_config.m_pes_user_buffer_size,
                                              (void*)&f_iris_data_pes_params.p_pes_user_buffer );
        if( status != IRIS_IMPL_STATUS_OK )
        {
            IRIS_LOG_ERROR(("IRIS_IMPL_UTIL_MEM_AllocateStaticP failed %u", status ));
        }
        else
        {
            if (IRIS_IMPL_STATUS_OK != IRIS_IMPL_UTIL_CIRCBUF_SetBuffer( &f_iris_data_pes_params.pes_push_buffer,
                                                                f_iris_data_pes_params.p_pes_user_buffer,
                                                                f_iris_pes_config.m_pes_user_buffer_size))
            {
                status = IRIS_IMPL_STATUS_FAILED;
                IRIS_LOG_ERROR(("IRIS_IMPL_UTIL_CIRCBUF_SetBuffer failed"));
            }
        }
    }

EXIT_POINT:

    return status;
}

/******************************************************************************
 *  Function Name : IRIS_MPL_DATA_PES_Term
 *****************************************************************************/
 /*!
 *  \brief         Term thread of MPL PES Data collection
 *
 *
 *  \return        Returns IRIS_IMPL_STATUS.
 *                      IRIS_IMPL_STATUS_OK - if Init succeed
 *                      IRIS_IMPL_STATUS_FAILED - if Init fails
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_DATA_PES_Term( void )
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_FAILED;

    if(!IRIS_SYSTEM_STATUS_IS_OK(status = Iris_Mpl_Data_DestroyPesThread()))
    {
        IRIS_LOG_ERROR(("Iris_Mpl_Data_DestroyPesThread %u", status ));
    }
    else if(!IRIS_SYSTEM_STATUS_IS_OK(status = IRIS_IMPL_UTIL_LOG_UnregisterTraceSegment(g_IRIS_MPL_DATA_logging_id)))
    {
        IRIS_LOG_ERROR(("IRIS_IMPL_UTIL_LOG_UnregisterTraceSegment(%s) FAILED, status:0X%X",DIAG_SEGMENT_NAME,status));
    }
    else if(!IRIS_SYSTEM_STATUS_IS_OK(status = IRIS_IMPL_UTIL_MEM_FreeStaticP(f_iris_data_pes_params.poolHandle,(void*)f_iris_data_pes_params.p_pes_user_buffer)))
    {
        IRIS_LOG_ERROR(("IRIS_IMPL_UTIL_MEM_FreeStaticP %u", status ));
    }
    else if(!IRIS_SYSTEM_STATUS_IS_OK(status = IRIS_IMPL_UTIL_MEM_DestroyPool(f_iris_data_pes_params.poolHandle)))
    {
        IRIS_LOG_ERROR(("IRIS_IMPL_UTIL_MEM_DestroyPool %u", status ));
    }

    return status;
}


/******************************************************************************
 *  Function Name : IRIS_MPL_DATA_RegisterMpegPesHandler
 *****************************************************************************/
 /*!
 *  \brief         Register for data service to private pes collection
 *
 *
 *  \return        Returns IRIS_IMPL_STATUS.
 *                      IRIS_IMPL_STATUS_OK - if Init succeed
 *                      IRIS_IMPL_STATUS_FAILED - if Init fails
 *
 *****************************************************************************/
IRIS_MPL_STATUS IRIS_MPL_DATA_RegisterMpegPesHandler(
                                IRIS_MPL_TAG                service_tag,
                                IRIS_MPL_PES_FILTER_PARAMS* p_filter_params,
                                IRIS_MPL_DATA_PES_HANDLER   fp_pes_handler,
                                IRIS_MPL_TAG                user_tag)
{
    IRIS_PES_THREAD_EVENT_PAYLOAD payload = {0};
    IRIS_IMPL_STATUS status;
    IRIS_MPL_STATUS ret_stat = IRIS_MPL_STATUS_OK;
    XCONNECTION requested_xconn = (XCONNECTION) service_tag;

    IRIS_LOG_MIL(("IRIS_MPL_DATA_RegisterMpegPesHandler service tag %u pid %u handler %x",
                                                    service_tag,
                                                    p_filter_params->tspid,
                                                    fp_pes_handler ));

    if (NULL == fp_pes_handler)
    {
        IRIS_LOG_ERROR(("fp_pes_handler cannot be NULL !!"));
        ret_stat = IRIS_MPL_STATUS_INVALID_PARAM;
    }
    else if ((XCONNECTION_INVALID == f_active_iris_data_xcon) ||
             (requested_xconn != f_active_iris_data_xcon))
    {
        IRIS_LOG_ERROR(("service_tag %p (XCON %u) not matching active XCON %u !!",
                        service_tag, requested_xconn,
                        f_active_iris_data_xcon));
        ret_stat = IRIS_MPL_STATUS_INVALID_PARAM;
    }
    else
    {
        IRIS_PROBE_IMPL_SCD_STATE(E_SCD_PROBE_STATE_PES_FILTER_CONFIGURING);

        status = IRIS_MPL_DATA_PES_ConfigureDevice( service_tag,
                                                    p_filter_params,
                                                    f_iris_pes_config.m_pes_device_buffer_size,
                                                    &f_iris_data_pes_params.filter_device_handle );
        if( status != IRIS_IMPL_STATUS_OK )
        {
            IRIS_LOG_ERROR(("IRIS_MPL_DATA_PES_ConfigureDevice() FAILED"));
            IRIS_PROBE_IMPL_SCD_STATE(E_SCD_PROBE_STATE_PES_FILTER_CONFIG_FAIL);
            ret_stat = IRIS_MPL_STATUS_FAILURE;
        }
        else
        {
            f_iris_data_pes_params.fp_pes_handler = fp_pes_handler;
            f_iris_data_pes_params.user_tag = user_tag;
            f_iris_data_pes_params.service_tag = service_tag;

            payload.event_type = E_IRIS_MPL_DATA_EVENT_TYPE_START_DATA_FEED;

            status = IRIS_MPL_DATA_PostEventAndWait(E_IRIS_MPL_DATA_EVENT_CLASS_DATA_FEED,
                                                (void *)&payload, sizeof(payload) );
            if( status != IRIS_IMPL_STATUS_OK )
            {
                IRIS_LOG_ERROR(("IRIS_MPL_DATA_PostEventAndWait failed for class[%u] event[%u] stat:%x",
                    E_IRIS_MPL_DATA_EVENT_CLASS_DATA_FEED,
                    E_IRIS_MPL_DATA_EVENT_TYPE_START_DATA_FEED,
                    status));

                ret_stat = IRIS_MPL_STATUS_FAILURE;
            }
        }
    }

    return ret_stat;
}

/******************************************************************************
 *  Function Name : IRIS_MPL_DATA_UnRegisterMpegPesHandler
 *****************************************************************************/
 /*!
 *  \brief         UnRegister for data service to private pes collection
 *
 *
 *  \return        Returns IRIS_MPL_STATUS.
 *                      IRIS_MPL_STATUS_OK - if Init succeed
 *                      IRIS_MPL_STATUS_FAILED - if Init fails
 *
 *****************************************************************************/
IRIS_MPL_STATUS IRIS_MPL_DATA_UnRegisterMpegPesHandler(IRIS_MPL_TAG              service_tag,
                                                    IRIS_MPL_DATA_PES_HANDLER fp_pes_handler,
                                                    IRIS_MPL_TAG              user_tag)
{
    IRIS_MPL_STATUS  ret_stat = IRIS_MPL_STATUS_OK;
    IRIS_PES_THREAD_EVENT_PAYLOAD payload = {0};

    IRIS_LOG_MIL(("IRIS_MPL_DATA_UnRegisterMpegPesHandler service tag %u handler %x",
                service_tag, fp_pes_handler));

    if (NULL == fp_pes_handler)
    {
        IRIS_LOG_ERROR(("fp_pes_handler cannot be NULL !!"));
        ret_stat = IRIS_MPL_STATUS_INVALID_PARAM;
    }
    else if (fp_pes_handler != f_iris_data_pes_params.fp_pes_handler)
    {
        IRIS_LOG_ERROR(("fp_pes_handler %p not matching registered handler %p !!",
                        fp_pes_handler, f_iris_data_pes_params.fp_pes_handler));
        ret_stat = IRIS_MPL_STATUS_INVALID_PARAM;
    }
    else
    {
        payload.event_type = E_IRIS_MPL_DATA_EVENT_TYPE_STOP_DATA_FEED;

        IRIS_MPL_DATA_PostEventAndWait(E_IRIS_MPL_DATA_EVENT_CLASS_DATA_FEED,
                                    (void *)&payload, sizeof(payload) );

        f_iris_data_pes_params.fp_pes_handler = NULL;
        f_iris_data_pes_params.user_tag = 0;
        f_iris_data_pes_params.service_tag = 0;
    }

    return ret_stat;
}

void IRIS_IMPL_PES_COLLECTOR_HandleDataXconStart(XCONNECTION xconn)
{
    /* We only support TIMER from PLAYER MAIN Thread */
    IRIS_ASSERT(GETTID() == f_irisMpl_data_thr_id);

    f_active_iris_data_xcon = xconn;
}

void IRIS_IMPL_PES_COLLECTOR_HandleDataXconStop(XCONNECTION xconn)
{
    /* We only support TIMER from PLAYER MAIN Thread */
    IRIS_ASSERT(GETTID() == f_irisMpl_data_thr_id);

    if (xconn == f_active_iris_data_xcon)
    {
        if (xconn == (XCONNECTION) f_iris_data_pes_params.service_tag)
        {
            Iris_Mpl_Data_CloseActiveSCDFilter();
        }

        f_active_iris_data_xcon = XCONNECTION_INVALID;
    }
}
/******************************************************************************
 *  Function Name : Iris_Mpl_Data_CreatePesThread
 *****************************************************************************/
 /*!
 *  \brief         Create IRIS DATA PES Thread
 *
 *
 *  \return        Returns IRIS_IMPL_STATUS.
 *                      IRIS_IMPL_STATUS_OK - if Term succeed
 *                      IRIS_IMPL_STATUS_FAILED - if Term fails
 *
 *****************************************************************************/
static IRIS_IMPL_STATUS Iris_Mpl_Data_CreatePesThread(void)
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_FAILED;
    SYSTEMUTIL_CTX_Context  iris_mpl_data_context = {0};
    IRIS_PES_THREAD_EVENT_PAYLOAD payload = {0};


    status = SYSTEMITC_API_Init();
    IRIS_XERR_GO(SYSTEM_STATUS_IS_OK(status));

    status = SYSTEMUTIL_THR_Init();
    IRIS_XERR_GO(SYSTEM_STATUS_IS_OK(status));

    /*create event queue*/
    status = SYSTEMITC_API_CreateEventQueue(&f_iris_mpl_data_thr_queue);
    IRIS_XERR_GO(SYSTEM_STATUS_IS_OK(status));

    status = SYSTEMUTIL_THR_SetDetachState(&f_iris_mpl_data_thread,SYSTEMUTIL_THR_STATE_JOINABLE);
    IRIS_XERR_GO(SYSTEM_STATUS_IS_OK(status));

    status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&f_iris_mpl_data_thread,
                                                          IRIS_DATA_CONFIG_FILENAME,
                                                          IRIS_DATA_THR_CFG_KEY_PREFIX);
    IRIS_XERR_GO(SYSTEM_STATUS_IS_OK(status));

    status = SYSTEMUTIL_THR_Create (&f_iris_mpl_data_thread,
                                    IRIS_DATA_THREAD_NAME,
                                    Iris_Mpl_Data_PesCollection_Thread,
                                    NULL,
                                    iris_mpl_data_context);

    IRIS_XERR_GO(SYSTEM_STATUS_IS_OK(status));

    IRIS_LOG_MIL(("Thread Name1:%s Prio:%u Stacksize:%u", IRIS_DATA_THREAD_NAME, f_iris_mpl_data_thread.prio, f_iris_mpl_data_thread.stacksize));

    payload.event_type = E_IRIS_MPL_DATA_EVENT_TYPE_RUN_LEVEL_INITIALIZE;
    status = IRIS_MPL_DATA_PostEventAndWait( E_IRIS_MPL_DATA_EVENT_CLASS_RUN_LEVEL,(void*)&payload,sizeof(payload) );
    if( status != IRIS_IMPL_STATUS_OK )
    {
        IRIS_LOG_ERROR(("IRIS_MPL_DATA_PostEventAndWait failed for class[%u] event[%u] stat:%x",
            E_IRIS_MPL_DATA_EVENT_CLASS_RUN_LEVEL,
            E_IRIS_MPL_DATA_EVENT_TYPE_RUN_LEVEL_INITIALIZE,
            status));
    }

EXIT_POINT:

    if(status != IRIS_IMPL_STATUS_OK)
    {
        status = IRIS_IMPL_STATUS_INTERNAL_ERROR;
    }

    return status;
}

/******************************************************************************
 *  Function Name : Iris_Mpl_Data_DestroyPesThread
 *****************************************************************************/
 /*!
 *  \brief         Destroy IRIS_MPL_DATA Pes Thread
 *
 *
 *  \return        Returns IRIS_IMPL_STATUS.
 *                      IRIS_IMPL_STATUS_OK - if Term succeed
 *                      IRIS_IMPL_STATUS_FAILED - if Term fails
 *
 *****************************************************************************/
static IRIS_IMPL_STATUS Iris_Mpl_Data_DestroyPesThread(void)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_FAILED;
    IRIS_IMPL_STATUS call_stat = IRIS_IMPL_STATUS_FAILED;
    void *thread_return = NULL;
    IRIS_PES_THREAD_EVENT_PAYLOAD payload = {0};


    IRIS_LOG_MIL(("Iris_Mpl_Data_DestroyPesThread"));

    payload.event_type = E_IRIS_MPL_DATA_EVENT_TYPE_RUN_LEVEL_TERMINATE;
    call_stat = IRIS_MPL_DATA_PostEventAndWait( E_IRIS_MPL_DATA_EVENT_CLASS_RUN_LEVEL,(void*)&payload, sizeof(payload) );

    if(call_stat != IRIS_IMPL_STATUS_OK)
    {
        IRIS_LOG_ERROR((" IRIS_MPL_DATA_PostEventAndWait failed stat:0x%08X Class[%u] Event[%u]",
            call_stat,
            E_IRIS_MPL_DATA_EVENT_CLASS_RUN_LEVEL,
            E_IRIS_MPL_DATA_EVENT_TYPE_RUN_LEVEL_TERMINATE));
    }
    else if (!SYSTEM_STATUS_IS_OK((call_stat = SYSTEMUTIL_THR_Join(&f_iris_mpl_data_thread,
                                                                  &thread_return))))
    {
        IRIS_LOG_ERROR(("JoinThread failed with 0x%08X", call_stat));
    }
    else if (!SYSTEM_STATUS_IS_OK((call_stat = SYSTEMITC_API_DeleteEventQueue(&f_iris_mpl_data_thr_queue))))
    {
        IRIS_LOG_ERROR(("DestroyEventQueue failed with 0x%08X", call_stat));
    }
    else
    {
        ret_stat = SYSTEMITC_API_Term();
        IRIS_XERR_GO(SYSTEM_STATUS_IS_OK(ret_stat));

        ret_stat = SYSTEMUTIL_THR_Term();
        IRIS_XERR_GO(SYSTEM_STATUS_IS_OK(ret_stat));

        ret_stat = IRIS_IMPL_STATUS_OK;
    }

    IRIS_LOG_FN_EXIT(ret_stat);

EXIT_POINT:
    return ret_stat;
}


/******************************************************************************
 *  Function Name : Iris_Mpl_Data_PesCollection_Thread
 *****************************************************************************/
 /*!
 *  \brief         Iris PES data collection thread
 *
 *
 *  \return
 *
 *****************************************************************************/
static void *Iris_Mpl_Data_PesCollection_Thread(void *arg)
{
    SYSTEM_STATUS   status = SYSTEMITC_NOT_OK;
    bool irismpl_data_thread_exit = false;
    uintptr_t   itc_event;
    size_t      payload_size;
    IRIS_PES_THREAD_EVENT_PAYLOAD payload = {0};
    E_IRIS_MPL_DATA_EVENT_CLASS iris_mpl_data_event;
    IRIS_IMPL_STATUS          return_status = IRIS_IMPL_STATUS_OK;
    arg = arg; /* Intentional assignment */

    f_irisMpl_data_thr_id = GETTID();

    while(false == irismpl_data_thread_exit)
    {
        status = SYSTEMITC_API_PendEvent(&f_iris_mpl_data_thr_queue, f_thr_poll_timeout);

        if(SYSTEM_STATUS_IS_OK(status))
        {
            payload_size = sizeof(IRIS_PES_THREAD_EVENT_PAYLOAD);

            memset(&payload, 0, payload_size);

            status = SYSTEMITC_API_ReadEvent(&f_iris_mpl_data_thr_queue, &itc_event,
                                             (void *)&payload, &payload_size);
            if (SYSTEM_STATUS_IS_OK(status))
            {
                iris_mpl_data_event = itc_event;
                return_status = IRIS_IMPL_STATUS_OK;

                IRIS_LOG_MIL(("IRIS Data Event %s", Iris_Mpl_Data_EventToString(iris_mpl_data_event)));

                switch(iris_mpl_data_event)
                {
                    case E_IRIS_MPL_DATA_EVENT_CLASS_RUN_LEVEL:
                    {
                        return_status = Iris_Mpl_DataRunLevelHandler(&payload);

                        if(payload.event_type == E_IRIS_MPL_DATA_EVENT_TYPE_RUN_LEVEL_TERMINATE)
                        {
                            irismpl_data_thread_exit = TRUE;
                        }
                    }
                        break;

                    case E_IRIS_MPL_DATA_EVENT_CLASS_SCD:
                    {
                        Iris_Mpl_DataSCDHandler(&payload,&f_thr_poll_timeout);
                    }
                        break;

                    case E_IRIS_MPL_DATA_EVENT_CLASS_DATA_FEED:
                    {
                        Iris_Mpl_DataFeedHandler(&payload,&f_thr_poll_timeout);
                    }
                        break;

                    default:
                        IRIS_LOG_WARN(("Event not handled %d", iris_mpl_data_event));
                        break;
                }
                if(payload.post_on_completion == TRUE)
                {
                    *(payload.p_return_status) = return_status;
                    OSSemPost(payload.p_completion_sem_t);
                }
            }
        }
        else if (SYSTEMITC_TIMEOUT == status)
        {
            IRIS_PROBE_IMPL_SCD_STATE(E_SCD_PROBE_STATE_PES_FILTER_READING);

            Iris_Mpl_Data_HandlePesCollection();

            IRIS_PROBE_IMPL_SCD_STATE(E_SCD_PROBE_STATE_PUSHING_TO_IRIS_CLIENT);

            Iris_Mpl_Data_PushPESData();

            IRIS_PROBE_IMPL_SCD_STATE(E_SCD_PROBE_STATE_FILTERING_IDLE);
        }
    }

    return NULL;
}

/******************************************************************************
 *  Function Name : IRIS_MPL_DATA_PostEventAndWait
 *****************************************************************************/
 /*!
 *  \brief         Post event in synchronize manner
 *
 *
 *  \return
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_DATA_PostEventAndWait (_in_ uintptr_t event,
                                                  _in_ const void *p_payload,
                                                  _in_ size_t payload_size)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_FAILED;
    uint8_t err;
    OS_EVENT        *p_data_sync_sem = NULL;
    IRIS_PES_THREAD_EVENT_PAYLOAD *p_event_payload = (IRIS_PES_THREAD_EVENT_PAYLOAD*)p_payload;
    IRIS_IMPL_STATUS event_return_status = IRIS_IMPL_STATUS_OK;

    p_data_sync_sem = OSSemCreate(0);

    if ( p_data_sync_sem != NULL )
    {
        IRIS_LOG_PARAMS(("event [%u] p_payload [%p] payload_size [%lu]", event, p_payload, payload_size));
        p_event_payload->post_on_completion = TRUE;
        p_event_payload->p_completion_sem_t = p_data_sync_sem;
        p_event_payload->p_return_status = &event_return_status;

        ret_stat = SYSTEMITC_API_PostEvent(&f_iris_mpl_data_thr_queue, event, p_payload, payload_size);
        if (!SYSTEM_STATUS_IS_OK(ret_stat))
        {
            event_return_status = IRIS_IMPL_STATUS_FAILED;
            IRIS_LOG_FATAL(("SYSTEMITC_API_PostEvent failed"));
        }
        else
        {
            OSSemPend(p_data_sync_sem, -1, &err);
            if( OS_NO_ERR == err)
            {
                IRIS_LOG_INFO(("SYSTEMITC_API_PostEvent is successful"));
            }
            else
            {
                IRIS_LOG_ERROR(("OSSemPend is Failed"));
            }
        }

        (void)OSSemDestroy(p_data_sync_sem);
    }
    else
    {
        IRIS_LOG_FATAL(("OSSemCreate failed"));
    }

    return event_return_status;
}

/******************************************************************************
 *  Function Name : IRIS_MPL_DATA_PostEvent
 *****************************************************************************/
 /*!
 *  \brief         Post event in asynchronize manner
 *
 *
 *  \return
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_DATA_PostEvent(         _in_ uintptr_t event,
                                                  _in_ const void *p_payload,
                                                  _in_ size_t payload_size)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_FAILED;
    IRIS_PES_THREAD_EVENT_PAYLOAD *p_event_payload = (IRIS_PES_THREAD_EVENT_PAYLOAD*)p_payload;
    IRIS_IMPL_STATUS event_return_status = IRIS_IMPL_STATUS_OK;

    IRIS_LOG_PARAMS(("event [%u] p_payload [%p] payload_size [%lu]", event, p_payload, payload_size));
    p_event_payload->post_on_completion = FALSE;
    p_event_payload->p_return_status = &event_return_status;

    ret_stat = SYSTEMITC_API_PostEvent(&f_iris_mpl_data_thr_queue, event, p_payload, payload_size);
    if (!SYSTEM_STATUS_IS_OK(ret_stat))
    {
        IRIS_LOG_FATAL(("SYSTEMITC_API_PostEvent failed"));
    }

    return ret_stat;
}

/******************************************************************************
 *  Function Name : Iris_Mpl_Data_HandlePesCollection
 *****************************************************************************/
 /*!
 *  \brief        Handle current live service stopped
 *
 *
 *  \return
 *
 *****************************************************************************/
static void Iris_Mpl_Data_HandlePesCollection(void)
{
    uint32_t        number_of_bytes;
    uint8_t         *p_address;
    uint32_t        number_of_bytes_aux;
    uint8_t         *p_address_aux;
    uint32_t        actual_bytes_read;
    uint32_t        actual_bytes_read_aux;
    IRIS_IMPL_STATUS     status = IRIS_IMPL_STATUS_OK;
    IRIS_IMPL_STATUS circbuf_stat;

    IRIS_IMPL_UTIL_CIRCBUF_GetWritePointers(&f_iris_data_pes_params.pes_push_buffer,
                                 &number_of_bytes,
                                 &p_address,
                                 &number_of_bytes_aux,
                                 &p_address_aux);
    actual_bytes_read     = 0;
    actual_bytes_read_aux = 0;

    /* Limit data to read from filter to avoid system performance */
    if ( f_iris_pes_config.m_max_bytes_per_read )
    {
        if( number_of_bytes > f_iris_pes_config.m_max_bytes_per_read )
        {
            number_of_bytes = f_iris_pes_config.m_max_bytes_per_read;
            number_of_bytes_aux = 0;
        }
        if( number_of_bytes_aux && ( (number_of_bytes + number_of_bytes_aux )> f_iris_pes_config.m_max_bytes_per_read ) )
        {
            number_of_bytes_aux = f_iris_pes_config.m_max_bytes_per_read - number_of_bytes;
        }
    }

    if (number_of_bytes != 0u)
    {
        /* read call to write the PES data into main buffer */
        status = IRIS_MPL_DATA_ReadPESChunk(
                                        f_iris_data_pes_params.filter_device_handle,
                                        number_of_bytes,
                                        &actual_bytes_read,
                                        p_address);
        if (IRIS_IMPL_STATUS_OK != status)
        {
            IRIS_LOG_ERROR(("IRIS_MPL_DATA_ReadPESChunk() failed with 0x%08X",
                            status));
        }
        else if (actual_bytes_read == number_of_bytes)
        {
            if (number_of_bytes_aux != 0u)
            {
                /* read call to write the PES data into aux buffer */
                status = IRIS_MPL_DATA_ReadPESChunk(
                                        f_iris_data_pes_params.filter_device_handle,
                                        number_of_bytes_aux,
                                        &actual_bytes_read_aux,
                                        p_address_aux);
                if (IRIS_IMPL_STATUS_OK != status)
                {
                    actual_bytes_read_aux = 0;
                    IRIS_LOG_ERROR(("IRIS_MPL_DATA_ReadPESChunk() failed with 0x%08X",
                                    status));
                }
            }
        }
    }

    if (IRIS_IMPL_STATUS_OK == status)
    {
        circbuf_stat = IRIS_IMPL_UTIL_CIRCBUF_AdvanceWritePointers(
                                                    &f_iris_data_pes_params.pes_push_buffer,
                                                    (actual_bytes_read + actual_bytes_read_aux));
        if (IRIS_IMPL_STATUS_OK != circbuf_stat)
        {
            IRIS_LOG_ERROR (("IRIS_IMPL_UTIL_CIRCBUF_AdvanceWritePointers() failed with 0x%08X", circbuf_stat));
        }
    }
}

/******************************************************************************
 *  Function Name : Iris_Mpl_Data_PushPESData
 *****************************************************************************/
 /*!
 *  \brief        Push available to above layer
 *
 *
 *  \return
 *
 *****************************************************************************/
static void Iris_Mpl_Data_PushPESData( void )
{
    uint32_t available_bytes;
    IRIS_IMPL_STATUS circbuf_stat;
    uint8_t             *p_where;
    uint8_t             *p_where_aux;
    uint32_t            amount;
    uint32_t            amount_aux;
    IRIS_MPL_DATA_CHUNK pes_chunk = {0};
    uint32_t            bytes_processed = 0;

    available_bytes = IRIS_IMPL_UTIL_CIRCBUF_GetSize (&f_iris_data_pes_params.pes_push_buffer);
    if(available_bytes > 0)
    {
        /* Get the Read Pointers */
        circbuf_stat = IRIS_IMPL_UTIL_CIRCBUF_GetReadPointers(&f_iris_data_pes_params.pes_push_buffer,
                                                  available_bytes,
                                                  0,
                                                  &p_where, &amount,
                                                  &p_where_aux,
                                                  &amount_aux);
        if (IRIS_IMPL_STATUS_OK == circbuf_stat)
        {
            pes_chunk.buffer_size = amount;
            pes_chunk.p_buffer = p_where;

            if (amount_aux > 0)
            {
                pes_chunk.buffer_size_aux = amount_aux;
                pes_chunk.p_buffer_aux = p_where_aux;
            }

            if (NULL != f_iris_data_pes_params.fp_pes_handler)
            {
                f_iris_data_pes_params.fp_pes_handler (f_iris_data_pes_params.user_tag,
                                                                     &pes_chunk,
                                                                     &bytes_processed);
            }
            else
            {
                IRIS_LOG_ERROR(("pes handler is not registered"));
            }

            if (bytes_processed > 0)
            {
                if (IRIS_IMPL_STATUS_OK != (circbuf_stat = IRIS_IMPL_UTIL_CIRCBUF_AdvanceReadPointers(
                                                      &(f_iris_data_pes_params.pes_push_buffer),
                                                          bytes_processed)))
                {
                    IRIS_LOG_ERROR(("IRIS_IMPL_UTIL_CIRCBUF_AdvanceReadPointers failed  %d", circbuf_stat));

                }
            }
        }
        else
        {
            IRIS_LOG_ERROR(("IRIS_IMPL_UTIL_CIRCBUF_GetReadPointers failed  %d", circbuf_stat));
        }
    }
}

#if defined(BUILD_TYPE_DEBUG) || defined(BUILD_TYPE_RELEASE_DBG)
/******************************************************************************
 *  Function Name : Iris_Mpl_Data_EventToString
 *****************************************************************************/
 /*!
 *  \brief         IRIS_MPL_DATA event handler
 *
 * \param[in]      E_IRIS_MPL_DATA_EVENT_CLASS - evnt type
 *
 * \return        Returns event name.
 *****************************************************************************/
static char* Iris_Mpl_Data_EventToString(E_IRIS_MPL_DATA_EVENT_CLASS event)
{
    switch (event)
    {
        case E_IRIS_MPL_DATA_EVENT_CLASS_UNDEF:
            return "UNDEF";
        case E_IRIS_MPL_DATA_EVENT_CLASS_RUN_LEVEL:
            return "RUN LEVEL CLASS";
        case E_IRIS_MPL_DATA_EVENT_CLASS_DATA_FEED:
            return "DATA_FEED CLASS";
        case E_IRIS_MPL_DATA_EVENT_CLASS_SCD:
            return "SCD CLASS";
        case E_IRIS_MPL_DATA_EVENT_CLASS_LAST:
            return "LAST";
    }

    return "UNKNOWN";
}
#endif

/******************************************************************************
 *  Function Name : Iris_Mpl_Data_PesReadConfig
 *****************************************************************************/
 /*!
 *  \brief         reading scd specific configurations
 *
 * \param[in]
 *
 * \return        Returns status
 *****************************************************************************/
static IRIS_IMPL_STATUS Iris_Mpl_Data_PesReadConfig(void)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_OK;
    SYSTEM_STATUS sys_stat = SYSTEMCONFIG_STATUS_NOT_OK;
    SYSTEMCONFIG_HANDLE config_handle = SYSTEMCONFIG_HANDLE_INVALID;

    sys_stat = SYSTEMCONFIG_OpenFile(IRIS_DATA_CONFIG_FILENAME, &config_handle);
    if (!SYSTEM_STATUS_IS_OK(sys_stat))
    {
        IRIS_LOG_ERROR(("SYSTEMCONFIG_OpenFile() FAILED, status 0x%08X",
                        sys_stat));
    }
    else
    {
#if !defined (IRIS_DATA_VIA_REMUX) && !defined (IRIS_DATA_VIA_LIVE_SHARING_REMUX)
        sys_stat = SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                "IRIS_MPL_SCD",
                                                "IRIS_ESFILTER_BUFFER_SIZE",
                                                &f_iris_pes_config.m_pes_device_buffer_size);
        if (!SYSTEM_STATUS_IS_OK(sys_stat))
        {
            IRIS_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue(IRIS_ESFILTER_BUFFER_SIZE) FAILED"));
        }
#else
        sys_stat = SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                "IRIS_MPL_SCD",
                                                "IRIS_DMXOUTPUT_BUFFER_SIZE",
                                                &f_iris_pes_config.m_pes_device_buffer_size);
        if (!SYSTEM_STATUS_IS_OK(sys_stat))
        {
            IRIS_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue(IRIS_DMXOUTPUT_BUFFER_SIZE) FAILED"));
        }

        sys_stat = SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                "IRIS_MPL_SCD",
                                                "MAX_BYTE_PER_READ",
                                                &f_iris_pes_config.m_max_bytes_per_read);
        if (!SYSTEM_STATUS_IS_OK(sys_stat))
        {
            IRIS_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue(MAX_BYTE_PER_READ) FAILED"));
        }
#endif
        sys_stat = SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                "IRIS_MPL_SCD",
                                                "IRIS_USER_BUFFER_SIZE",
                                                &f_iris_pes_config.m_pes_user_buffer_size);
        if (!SYSTEM_STATUS_IS_OK(sys_stat))
        {
            IRIS_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue(IRIS_USER_BUFFER_SIZE) FAILED"));
        }


        sys_stat = SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                "IRIS_MPL_SCD",
                                                "PES_FILTER_READ_INTERVAL_MS",
                                                &f_iris_pes_config.m_pes_poll_timeout);
        if (!SYSTEM_STATUS_IS_OK(sys_stat))
        {
            IRIS_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue(PES_FILTER_READ_INTERVAL_MS) FAILED"));
        }

        IRIS_LOG_MIL(("IRIS_ESFILTER_BUFFER_SIZE/IRIS_DMXOUTPUT_BUFFER_SIZE %u MAX BYTES PER READ %u POLL TIME %u ",
                    f_iris_pes_config.m_pes_device_buffer_size,
                    f_iris_pes_config.m_max_bytes_per_read,
                    f_iris_pes_config.m_pes_poll_timeout));

        sys_stat = SYSTEMCONFIG_CloseFile(config_handle);
        if (!SYSTEM_STATUS_IS_OK(sys_stat))
        {
            IRIS_LOG_ERROR(("SYSTEMCONFIG_CloseFile() FAILED, status 0x%08X",
                            sys_stat));
            ret_stat = IRIS_IMPL_STATUS_FAILED;
        }
    }

    return ret_stat;
}

void Iris_Mpl_Data_CloseActiveSCDFilter(void)
{
    IRIS_IMPL_STATUS  status = IRIS_IMPL_STATUS_OK;

    if ( f_iris_data_pes_params.filter_device_handle != INVALID_FILTER_HANDLE )
    {
        f_thr_poll_timeout = SYSTEMITC_API_PEND_FOREVER;

        IRIS_PROBE_IMPL_SCD_STATE(E_SCD_PROBE_STATE_PES_FILTER_CLOSING);

        status = IRIS_MPL_DATA_PES_CloseDevice(f_iris_data_pes_params.service_tag,
                                               f_iris_data_pes_params.filter_device_handle);
        if( status != IRIS_IMPL_STATUS_OK )
        {
            IRIS_LOG_ERROR(("IRIS_MPL_DATA_PES_CloseDevice %u", status ));
        }
        f_iris_data_pes_params.filter_device_handle = INVALID_FILTER_HANDLE;
    }
}

/******************************************************************************
 *  Function Name : Iris_Mpl_DataFeedHandler
 *****************************************************************************/
 /*!
 *  \brief         Handles all run level notifications for pes collector
 *
 *
 *  \return
 *
 *****************************************************************************/
static void Iris_Mpl_DataFeedHandler(IRIS_PES_THREAD_EVENT_PAYLOAD *payload,int32_t *p_poll_timeout)
{
    switch(payload->event_type)
    {
        case E_IRIS_MPL_DATA_EVENT_TYPE_START_DATA_FEED:
        {
            *p_poll_timeout = f_iris_pes_config.m_pes_poll_timeout;
            IRIS_PROBE_IMPL_SCD_STATE(E_SCD_PROBE_STATE_FILTERING_IDLE);
        }
        break;
        case E_IRIS_MPL_DATA_EVENT_TYPE_STOP_DATA_FEED:
        {
            Iris_Mpl_Data_CloseActiveSCDFilter();
            *p_poll_timeout = SYSTEMITC_API_PEND_FOREVER;
        }
        break;
        default:
        IRIS_LOG_WARN(("Not Handled:%d",payload->event_type));
        break;
    }
}

