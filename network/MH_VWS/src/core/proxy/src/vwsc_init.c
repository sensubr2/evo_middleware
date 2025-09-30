/*
Copyright (c) Cisco Systems, Inc. 2013

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
Cisco and may not be used except in accordance with the terms
of the licence that you have entered into with Cisco.
Use of this material without an express licence from Cisco
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

 Scope: Implementation of Videoscape Web Service Client API
 ======

 History
 ========

 +----------+-------------+---------------------------------------------------------+
 |  Author  |   Date      |  Comments                                               |
 +----------+-------------+---------------------------------------------------------+
 | Y. CHEN  | 14/02/2013  | CQ xxxxxx : Creation                                    |
 +----------+-------------+---------------------------------------------------------+


 PUBLIC FUNCTIONS :
 =================
  VWSC_API_Init()                   : Initialize VWSC component
  VWSC_API_Terminate()              : Terminate VWSC component


 INTERNAL FUNCTIONS :
 ==================
  VWSC_Main_Event_Thread()                : Main Event Thread

*/

/*########################## INCLUDE ######################*/

#include "vwsc_api.h"
#include "vwsc_common.h"

#include "vwsc_util.h"
#include "vwsc_api_rest.h"
#include "vwsc_uhe_api.h"
#include "vwsc_config.h"
#include "vwsc_provisioning.h"
#include "vwsc_householdData.h"
#include "string.h"
#include "systemconfig.h"
#ifdef CSDS_SUPPORT_ENABLED
#include "csdsc.h"
#endif /* CSDS_SUPPORT_ENABLED */
#ifdef ALIGN_WITH_OVP
#include "dbus_adaptor_bridge.h"
#endif
/*########################## TYPES ########################*/


/*########################## MACROS #######################*/

#define VWSC_MAIN_THREAD_NAME   "VWSC_HANDLE_EVENTS"

/*#################### INTERNAL FUNCTIONS ##################*/
/** @brief Thread Event Handler */
VWSC_STATIC void * VWSC_Main_Event_Thread (void *p);

VWSC_STATIC SYSTEM_STATUS VWSC_InitItc(void);

VWSC_STATIC SYSTEM_STATUS VWSC_InitDiag(void);

/*########################## LOCAL VARIABLE DECLARATIONS ###################*/

VWSC_API_Ctxt_t  VWSC_API_Ctxt;      /** @brief VWSC Internal Context */

/** @brief semaphore used to prevent concurrent access */
SYSTEMUTIL_THR_Mutex_t  VWSC_Sem_lock = SYSTEMUTIL_THR_MUTEX_INITIALIZER;

/* Videoscape Web Service Instance */
VWSC_STATIC uint32_t gInitVwsCounter = 0U;

/** -------------------------------------------------------------------------------- **/
/**  @brief Initialises all components related to the Videoscape Web Service.
     This function must be called once only during initialisation.

     @retval VWS_STATUS_OK if the call is successful.
     @retval VWS_STATUS_ERROR if an error occurred during Videoscape Web Service initialisation.
*/
SYSTEM_STATUS VWSC_API_Init(void)
{
    SYSTEM_STATUS status = VWS_STATUS_OK;

    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_API_Init()"));

    VWSC_DIAG_LOG_INFO(("VWSC_API_Init"));

    VWSC_LOCK();

    if (0u != gInitVwsCounter)
    {
        gInitVwsCounter++;
        VWSC_DIAG_LOG_INFO(("Already done"));
    }
    else
    {
        /* Reset the structure */
        memset(&VWSC_API_Ctxt, 0, sizeof(VWSC_API_Ctxt_t));

        /* Explicitly initialise values */

        /* Initialize DIALOG component to use it */
        if(!SYSTEM_STATUS_IS_OK(VWSC_InitDiag()))
        {
            status =  VWS_STATUS_ERROR;
            VWSC_DIAG_LOG_ERROR(("VWSC_InitDiag returned error !!!"));
        }
        else
        {
            if(!SYSTEM_STATUS_IS_OK(VWSC_InitItc()))
            {
                status =  VWS_STATUS_ERROR;
                VWSC_DIAG_LOG_ERROR(("VWSC_InitItc returned error !!!"));
            }
#ifdef SESSION_GUARD_ENABLED
            if(!SYSTEM_STATUS_IS_OK(VWSC_SG_Init()))
            {
               status =  VWS_STATUS_ERROR;
                VWSC_DIAG_LOG_ERROR(("VWSC_SG_Init returned error !!!"));
            }

            if(!SYSTEM_STATUS_IS_OK(VWSC_OAUTH_Init()))
            {
                status = VWS_STATUS_ERROR;
                VWSC_DIAG_LOG_ERROR(("VWSC_OAUTH_Init returned error !!!"));
            }
#endif
#ifdef CSDS_SUPPORT_ENABLED
            if(!SYSTEM_STATUS_IS_OK(CSDSC_Init()))
            {
                status =  VWS_STATUS_ERROR;
                VWSC_DIAG_LOG_ERROR(("CSDSC_Init returned error !!!"));
            }
#endif /* CSDS_SUPPORT_ENABLED */
#ifdef ALIGN_WITH_OVP
            if (!SYSTEM_STATUS_IS_OK(VWS_Dbus_Init()))
            {
                status =  VWS_STATUS_ERROR;
                VWSC_DIAG_LOG_ERROR(("Failed to create dbus thread !!!"));
            }
#endif /* ALIGN_WITH_OVP */
        }
    }

    VWSC_UNLOCK();

    return status;
}

/* ---------------------------------------------------------------------------------- */



/** -------------------------------------------------------------------------------- **/
/**  @brief terminates all components related to the AnyTime Guide.
     This function must be called when terminatinf the component.

     @retval VWS_STATUS_OK if the call is successful.
     @retval VWS_STATUS_ERROR if an error occurred during AnyTime Guide end phase.
*/
SYSTEM_STATUS VWSC_API_Terminate(void)
{
    SYSTEM_STATUS status      = VWS_STATUS_OK;   /**< General error of this function    **/

    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_API_Terminate()"));

    VWSC_DIAG_LOG_INFO(("VWSC_API_Terminate"));

    VWSC_LOCK();

    if (gInitVwsCounter > 1u)
    {
        gInitVwsCounter --;
    }
    else if (1u == gInitVwsCounter)
    {
        /* Reset the context */
        gInitVwsCounter = 0u;

        if (VWSC_GET_GW_PROVISIONING_ENABLE())
        {
            (void)VWSC_PROVISIONING_Term();
        }

        (void)VWSC_HOUSEHOLD_DATA_Term();

        /* Terminate the thread loop */
        VWSC_SET_THREAD_ALIVE(false);

        /* Post a message in order to terminate the thread */
        (void) SYSTEMITC_API_PostEvent(&VWSC_GET_MSG_QUEUE(),
                                     0U, /* Event Type*/
                                     NULL, /* Payload */
                                     0U ); /* Payload Size */

        (void) SYSTEMUTIL_THR_Join(&VWSC_GET_THREAD_HDL(), NULL);

        (void) SYSTEMITC_API_DeleteEventQueue(&VWSC_GET_MSG_QUEUE());

        (void) SYSTEMITC_API_Term();

        (void) VWSC_HTTPSERVER_Term();

        /* free internal allocated memory */
        VWSC_Free_ConfigValues();

        (void) VWSC_HTTP_Term();

#ifdef CSDS_SUPPORT_ENABLED
        (void) CSDSC_Term();
#endif /* CSDS_SUPPORT_ENABLED */

        (void) SYSTEMCONFIG_Term();

        (void) SYSTEMUTIL_CTX_ContextDestroy(VWSC_GET_SYSTEMUTIL_CONTEXT());

        (void) DIAG_LOG_UnregisterTraceSegment(VWSC_GET_DIAG_SEG_ID());

        (void) DIAG_LOG_UnregisterTraceSegment(VWSC_GET_DIAG_MEM_SEG_ID());

        (void) DIAG_LOG_Term();

        (void) MEMMAN_API_MemoryPoolDestroyP(VWSC_GET_POOL_ID());

        (void) MEMMAN_API_Term();
    }
    else
    {
        status = VWS_STATUS_ERROR;
    }

    VWSC_UNLOCK();

    return status;
}


/** -------------------------------------------------------------------------------- **/
/** @brief Thread Event Handler */
VWSC_STATIC void * VWSC_Main_Event_Thread (void *p)
{
#ifdef ENABLE_LP64_SUPPORT
    size_t                         payloadSize;                                  /**< data payload size */
    uintptr_t                      event = 0U;                                   /**< received event */
#else
    uint32_t                       payloadSize;                                  /**< data payload size */
    uint32_t                       event = 0U;                                   /**< received event */
#endif /*ENABLE_LP64_SUPPORT*/
    SYSTEM_STATUS                  system_status;                                /**< system status */
    VWSC_Msg_Data_t                *myMessage;                                    /**< received message */
    uint8_t                        payloadBuffer[SYSTEMITC_API_MAX_PAYLOAD_SIZE];

    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_Main_Event_Thread()"));

    (void) p;

    VWSC_DIAG_LOG_INFO(("Entering VWSC_Main_Event_Thread"));

    while (VWSC_GET_IS_THREAD_ALIVE())
    {
        /* waiting for an event posted into the ITC queue */
        system_status = SYSTEMITC_API_PendEvent(&VWSC_GET_MSG_QUEUE(),
                                              SYSTEMITC_API_PEND_FOREVER);

        if( !SYSTEM_STATUS_IS_OK(system_status) )
        {
            VWSC_DIAG_LOG_ERROR(("Error in  SYSTEMITC_API_PendEvent() !!"));
        }

        if (false == VWSC_GET_IS_THREAD_ALIVE())
        {
            VWSC_DIAG_LOG_INFO(("The thread will be terminated !! "));
            goto exit;
        }

        payloadSize = SYSTEMITC_API_MAX_PAYLOAD_SIZE;

        system_status = SYSTEMITC_API_ReadEvent(&VWSC_GET_MSG_QUEUE(),
                                              &event,
                                              &payloadBuffer,
                                              &payloadSize);

        if( !SYSTEM_STATUS_IS_OK(system_status) )
        {
            VWSC_DIAG_LOG_ERROR(("Failed to read event queue"));
        }

        VWSC_DIAG_LOG_INFO(("VWSC_Main_Event_Thread: event %u", event));
        /* According to event type */
        switch(event)
        {
        case VWSC_HTTPSERVER_REQUEST_RECEIVED_EVENT:
            myMessage = (VWSC_Msg_Data_t*)&payloadBuffer;
            VWSC_Process_HTTP_Request(myMessage->httpserver_connection);
            break;

        case VWSC_HTTPSERVER_RESPONSE_SENT_EVENT:
            myMessage = (VWSC_Msg_Data_t*)&payloadBuffer;
            VWSC_Process_HTTP_Response_Sent(myMessage->httpserver_connection);
            break;

        case VWSC_PROVISIONING_UPDATE_EVENT:
            VWSC_PROVISIONING_ProcessUpdate();
            break;

        case VWSC_HTTPSERVER_REDIRECT_REQUEST_EVENT:
              myMessage = (VWSC_Msg_Data_t*)&payloadBuffer;
              VWSC_Process_Redirect_Request(myMessage->httpserver_connection, myMessage->redirectData.method, myMessage->redirectData.uri, myMessage->redirectData.uriLength);
              break;
        case VWSC_HTTPSERVER_CLOSE_CONNECTION:
            myMessage = (VWSC_Msg_Data_t*)&payloadBuffer;
            /*
                qml/qtih will call this api over dbus to close http connection and
                to abort libcurl requests
                when qml aborts the request. lighttpd server is not notifying to vws
                proxy to release connection object to do cleanup. so do clean up qtih
                will call this api by passing request id over dbus to do clean up
            */
            VWSC_HTTPSERVER_CloseConnection(myMessage->close_connection_data);
            break;
        default:
            VWSC_DIAG_LOG_ERROR(("Unknown message received: %d", event));
            break;
        } /* end of switch  */
    }

exit:
    VWSC_DIAG_LOG_ERROR(("Exiting VWSC_Main_Event_Thread"));

    VWSC_DIAG_LOG_FN_EXIT(0);

    return 0;
}


VWSC_STATIC SYSTEM_STATUS VWSC_InitDiag(void)
{
    SYSTEM_STATUS status    = VWS_STATUS_OK;

    DIAG_DECLARE_FUNCTION("VWSC_InitDiag()");

    /* Initialize DIALOG component to use it */
    if (!SYSTEM_STATUS_IS_OK(DIAG_LOG_Init()))
    {
        status =  VWS_STATUS_ERROR;
        VWSC_DIAG_LOG_ERROR(("Can't intialize DIAG !!!"));
    }

    /* Register trace to DIAG */
    if (!SYSTEM_STATUS_IS_OK(DIAG_LOG_RegisterTraceSegment( (const char *) "VWSC_API",
                                                       (uint32_t) strlen("VWSC_API"),
                                                       (DIAG_CMN_tRPCTable_t *)NULL,
                                                       &VWSC_GET_DIAG_SEG_ID())))
    {
        status =  VWS_STATUS_ERROR;
        VWSC_DIAG_LOG_ERROR(("ERROR in DIAG_LOG_RegisterTraceSegment!!!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(DIAG_LOG_FormatTraceSegment(VWSC_GET_DIAG_SEG_ID(), "","","%p %t %f@%l")))
    {
        status =  VWS_STATUS_ERROR;
        VWSC_DIAG_LOG_ERROR(("ERROR in DIAG_LOG_FormatTraceSegment !!!"));
    }
    /* Register memory trace to DIAG */
    else if (!SYSTEM_STATUS_IS_OK(DIAG_LOG_RegisterTraceSegment( (const char *) "VWSC_MEM",
                                                       (uint32_t) strlen("VWSC_MEM"),
                                                       (DIAG_CMN_tRPCTable_t *)NULL,
                                                       &VWSC_GET_DIAG_MEM_SEG_ID())))
    {
        status =  VWS_STATUS_ERROR;
        VWSC_DIAG_LOG_ERROR(("ERROR in DIAG_LOG_RegisterTraceSegment!!!"));
    }
    else
    {
        if(!SYSTEM_STATUS_IS_OK(DIAG_LOG_RegisterTraceSegment( (const char *) "VWSC_LOCK",
                                                       (uint32_t) strlen("VWSC_LOCK"),
                                                       (DIAG_CMN_tRPCTable_t *)NULL,
                                                       &VWSC_GET_DIAG_LOCK_SEG_ID())))
        {
            status =  VWS_STATUS_ERROR;
            VWSC_DIAG_LOG_ERROR(("ERROR in DIAG_LOG_RegisterTraceSegment!!!"));
        }
    }

    VWSC_DIAG_LOG_FN_EXIT(status);
    return (status);

}


VWSC_STATIC SYSTEM_STATUS VWSC_InitItc(void)
{
    SYSTEM_STATUS system_status;
    SYSTEM_STATUS status    = VWS_STATUS_OK;

    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_InitItc()"));

    VWSC_DIAG_LOG_INFO(("VWSC_InitItc"));

    /* MEMMAN Initialization */
    if (!SYSTEM_STATUS_IS_OK(MEMMAN_API_Init()))
    {
        status =  VWS_STATUS_ERROR;
        VWSC_DIAG_LOG_ERROR(("ERROR in MEMMAN_API_Init() !!!"));
    }

    /* SYSTEMCONFIG intialization */
    if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_Init()))
    {
        status =  VWS_STATUS_ERROR;
        VWSC_DIAG_LOG_ERROR(("ERROR in SYSTEMCONFIG_Init() !!!"));
    }

    /* Read memory_configuration and list_configuration sections from vws.cfg */
    if (!SYSTEM_STATUS_IS_OK(VWSC_Read_InitialisationValues()))
    {
        status =  VWS_STATUS_ERROR;
        VWSC_DIAG_LOG_ERROR(("VWSC_Read_InitialisationValues failed !!!"));
    }
    else
    {
        system_status = MEMMAN_API_MemoryPoolCreateP(&VWSC_GET_POOL_ID(),
                                                     (char*)VWSC_GET_MEM_POOL_NAME(),
                                                     VWSC_GET_MEM_POOL_FLAG(), NULL,
                                                     VWSC_GET_MEM_POOL_SIZE(),
                                                     MEMMAN_API_MEMORY_POOL_NO_CHUNK,
                                                     0u );

        if ( (MEMMAN_API_STATUS_POOL_EXISTS != system_status)  && (MEMMAN_API_STATUS_OK != system_status ))
        {
            VWSC_DIAG_LOG_ERROR(("Failed to create memory pool"));
            status = VWS_STATUS_ERROR;
        }
    }

    /*       ITC Management       */
    if (!SYSTEM_STATUS_IS_OK(SYSTEMITC_API_Init()))
    {
        status =  VWS_STATUS_ERROR;
        VWSC_DIAG_LOG_ERROR(("ERROR in SYSTEMITC_API_Init !!!"));
    }

    if (!SYSTEM_STATUS_IS_OK(SYSTEMITC_API_CreateEventQueue(&VWSC_GET_MSG_QUEUE())))
    {
        status =  VWS_STATUS_ERROR;
        VWSC_DIAG_LOG_ERROR(("ERROR in SYSTEMITC_API_CreateEventQueue !!!"));
    }

    /* SYSTEMUTIL CTX INIT */
    system_status = SYSTEMUTIL_CTX_ContextCreate(&VWSC_GET_SYSTEMUTIL_CONTEXT(),
                                                 (SYSTEMUTIL_CTX_AllocMemFunc) VWSC_Util_Alloc_for_sysutil_context,
                                                 (SYSTEMUTIL_CTX_FreeMemFunc)  VWSC_Util_Free_for_sysutil_context,
                                                 (SYSTEMUTIL_CTX_PrintMsgFunc) VWSC_Util_PrintInfo,
                                                 (SYSTEMUTIL_CTX_PrintErrFunc) VWSC_Util_PrintError);

    if (!SYSTEM_STATUS_IS_OK(system_status))
    {
        status =  VWS_STATUS_ERROR;
        VWSC_DIAG_LOG_ERROR(("SYSTEMUTIL_CTX_ContextCreate failed !"));
    }

    if (!SYSTEM_STATUS_IS_OK(VWSC_Read_RestfulConfiguration()))
    {
        status =  VWS_STATUS_ERROR;
        VWSC_DIAG_LOG_ERROR(("VWSC_Read_RestfulConfiguration failed !!!"));
    }

    if (VWSC_GET_UHE_PROVISIONING_ENABLE())
    {
        VWSC_DIAG_LOG_INFO(("Initiating provisioning"));
        if (!SYSTEM_STATUS_IS_OK(VWSC_PROVISIONING_Init()))
        {
            status =  VWS_STATUS_ERROR;
            VWSC_DIAG_LOG_ERROR(("VWSC_PROVISIONING_Init failed !!!"));
        }
    }
    if ( ! VWSC_GET_GW_PROVISIONING_ENABLE())
    {
        VWSC_DIAG_LOG_INFO(("GW provisioning not enabled, initializing HTTP with config values"));
        if (!SYSTEM_STATUS_IS_OK(VWSC_HTTP_Init()))
        {
            status =  VWS_STATUS_ERROR;
            VWSC_DIAG_LOG_ERROR(("VWSC_HTTP_Init failed !"));
        }
        if (!SYSTEM_STATUS_IS_OK(VWSC_HTTPSERVER_Init()))
        {
            status =  VWS_STATUS_ERROR;
            VWSC_DIAG_LOG_ERROR(("VWSC_HTTPSERVER_Init failed !"));
        }
    }

    if (!SYSTEM_STATUS_IS_OK(VWSC_HOUSEHOLD_DATA_Init()))
    {
        status =  VWS_STATUS_ERROR;
        VWSC_DIAG_LOG_ERROR(("VWSC_HOUSEHOLD_DATA_Init failed !!!"));
    }

    /*     Thread Management    */
    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_Init()))
    {
        status =  VWS_STATUS_ERROR;
        VWSC_DIAG_LOG_ERROR(("SYSTEMUTIL_THR_Init() failed !"));
    }

    /* Thread initialization, from config file */
    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&VWSC_GET_THREAD_HDL(),
                                                                           VWSC_DEFAULT_PATHNAME,
                                                                           VWSC_MAIN_THREAD_NAME)))
    {
        status =  VWS_STATUS_ERROR;
        VWSC_DIAG_LOG_ERROR(("ERROR in SYSTEMUTIL_THR_InitThreadParamFromConfigFile !!!"));
    }

    /* Thread is alive */
    VWSC_SET_THREAD_ALIVE(true);

    /* Set the joinable status of the tread */
    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_SetDetachState(&VWSC_GET_THREAD_HDL(),
                                                            SYSTEMUTIL_THR_STATE_JOINABLE)))
    {
        status =  VWS_STATUS_ERROR;
        VWSC_DIAG_LOG_ERROR(("ERROR in SYSTEMUTIL_THR_SetDetachState !!!"));
    }

    VWSC_DIAG_LOG_INFO(("Create Thread !!!"));

    /* Thread creation */
    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_Create(&VWSC_GET_THREAD_HDL(),
                                              VWSC_MAIN_THREAD_NAME,
                                              VWSC_Main_Event_Thread,
                                              NULL,
                                              VWSC_GET_SYSTEMUTIL_CONTEXT())))
    {
        status =  VWS_STATUS_ERROR;
        VWSC_DIAG_LOG_ERROR(("ERROR in SYSTEMUTIL_THR_Create !!!"));
    }

    VWSC_DIAG_LOG_FN_EXIT(status);
    return (status);
}
