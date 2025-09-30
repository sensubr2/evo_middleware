
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdbool.h>

#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* General includes */
#include "systemstring.h"
#include "system_common.h"
#include "systemutil_thread.h"
#include "systemitc_common.h"
#include "systemitc_api.h"
#include "systemutil_common.h"
#include "systemutil_handle.h"
#include "memman.h"
#include "memman_api.h"

#include "ssm_upnp.h"
#include "ssm_upnp_device.h"

#include "dial_api.h"
#include "dial_server.h"
#include "dial_options.h"
#include "dial_int.h"
#include "dial_debug.h"

#include "hditype.h"
#include "apitype.h"

#include "device.h"
#include "xtv1_037.h"
#include "apievent.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apidev.h"
#include "locator.h"
#include "apidld.h"
#include "coretask.h"
#include "tv_core.h"

#include "apigui.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"

/* Nvram */
#include "memcfg.h"

#include "appbase.h"
#include "streamstate.h"
#include "remoteaction.h"

extern OS_EVENT *APP_EV_QUEUE;

#define DIAL_EVENT_THREAD_NAME                      "DIAL_Thread"
#define DIAL_SERVER_MAX_APP_URL_PROP_SIZE           (128)
#define DIAL_MAX_PAYLOAD_SIZE                       (255)

#define DIAL_MEMPOOL_NAME                           "DAIL_POOL"

#define DIAL_MEM_SIZE_32                            (32)
#define DIAL_MEM_SIZE_64                            (64)
#define DIAL_MEM_SIZE_128                           (128)

/* Pool size is considered based on:
 * Current DIAL_Mallocs allocated was not exceeding 25KB
 * CMCF DIAL_SERVER_MEM_POOL_SIZE is 100KB
 */
#define DIAL_MEMPOOL_SIZE                           (90 * 1024U)

/* @brief defines the dial diag name */
#define DIAL_DIAG_NAME                              "DIAL"

/* @brief defines the dial diag name */
#define DIAL_DIAG_EXTRA_NAME                        "DIAL_EXTRA"

static SYSTEM_STATUS DIAL_DiagInit (void);
static SYSTEM_STATUS DIAL_MemInit (void);
static SYSTEM_STATUS DIAL_MemTerm(void);


static int DIAL_SERVER_PrintMsg(const char* msg);

static int DIAL_SERVER_PrintError(const char * msg);

static void* DIAL_EventThread (void *pdata);

static SYSTEM_STATUS CreateDialEventThread (void);

static SYSTEM_STATUS CreateDialEventQueue(void);

static SYSTEM_STATUS RegisterDialServerWithUPNP (void);

static void DeRegisterDialSeverWithUPNP (void);

static void StartDialServer(void);

static SYSTEM_STATUS DialSSMInit (void);

static DIALStatus netflix_start(DIALServer *ds, const char *appname,
                                const char *payload, const char *additionalDataUrl,
                                DIAL_run_t *run_id, void *callback_data);

static DIALStatus netflix_status(DIALServer *ds, const char *appname,
                                 DIAL_run_t run_id, int* pCanStop, void *callback_data);

static void netflix_stop(DIALServer *ds, const char *appname, DIAL_run_t run_id,
                         void *callback_data);

static BOOLEAN IsNetflixRunning (void);

/* @brief Dial memory pool handle pointer */
static MEMMAN_API_MemoryPoolHandle *f_Dial_MemoryPoolHandle = NULL;
static SYSTEMITC_API_QUEUE      f_dial_ev_queue;
static SYSTEMUTIL_CTX_Context f_dial_server_context = NULL;
static SYSTEMUTIL_THR_Thread_t f_dial_server_thread_handle = SYSTEMUTIL_THR_INITIALIZER;

static DIALServer *f_dial_server = NULL;
static int f_dial_server_port = 0;
static char f_dial_server_ip_addr[INET_ADDRSTRLEN] = "127.0.0.1";
static char f_dial_server_query_param[DIAL_MAX_PAYLOAD+DIAL_MAX_ADDITIONALURL+40];
static BOOLEAN f_dial_server_start = FALSE;
static BOOLEAN f_dial_server_device_start = FALSE;

SSM_UPNP_DeviceHdl f_dial_server_device_handle = SSM_UPNP_DEVICE_HDL_INVALID;
SSM_UPNP_ServiceHdl f_dial_server_service_handle = SSM_UPNP_DEVICE_HDL_INVALID;

static char *defaultLaunchParam = "source_type=12";

/******************************************************************************
 *  Function Name : DIAL_SERVER_Init
 *****************************************************************************/
/*!
 *  \brief        : DIAL_SERVER_Init
 *                  Check if initialized
 *                  Create Dial Thread
 *                  Exit
 *  \param[in]    : NONE
 *  \param[out]   : NONE
 *
 *  \return       : OK/NOT_OK
 *
 *****************************************************************************/
SYSTEM_STATUS DIAL_SERVER_Init (void)
{
    static bool is_initialized = false;
    SYSTEM_STATUS   return_status = SYSTEM_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("DIAL_SERVER_Init");

    if ( is_initialized == true )
    {
        DIAL_DBG_INFO(("DIAL_SERVER_Init() Already Initialized"));
        return_status = SYSTEM_STATUS_OK;
    }
    else if ((return_status = DIAL_MemInit()) != SYSTEM_STATUS_OK )
    {
        printf("\n DIAL_MemInit() failed with 0x%08X\n", return_status);
        /* This statement is to avoid empty block in case of release mode */
        return_status = SYSTEM_STATUS_NOT_OK;
    }
    else if ((return_status = DIAL_DiagInit()) != SYSTEM_STATUS_OK)
    {
        printf("\nDIAG_LOG_Init() failed with 0x%08X\n", return_status);
        /* This statement is to avoid empty block in case of release mode */
        return_status = SYSTEM_STATUS_NOT_OK;
    }
    else if ((return_status = CreateDialEventQueue()) != SYSTEM_STATUS_OK)
    {
        DIAL_DBG_ERROR(("CreateDialEventQueue() failed with 0x%08X", return_status));
        return_status = SYSTEM_STATUS_NOT_OK;
    }
    else if ((return_status = CreateDialEventThread()) != SYSTEM_STATUS_OK)
    {
        DIAL_DBG_ERROR(("CreateDialEventThread() failed with 0x%08X", return_status));
        return_status = SYSTEM_STATUS_NOT_OK;
    }
    else
    {
        DIAL_DBG_INFO(("All components successfully Initialized"));
        return_status = SYSTEM_STATUS_OK;
    }

    DIAL_DBG_FN_EXIT(return_status);

    return return_status;
}

/******************************************************************************
 *  Function Name : DIAL_SERVER_Term
 *****************************************************************************/
/*!
 *  \brief        : DIAL_SERVER_Term
 *
 *  \param[in]    : NONE
 *  \param[out]   : NONE
 *
 *  \return       : OK/NOT_OK
 *****************************************************************************/
SYSTEM_STATUS DIAL_SERVER_Term (void)
{
    return SYSTEM_STATUS_OK;
}

/******************************************************************************
 *  Function Name : DIAL_SERVER_Start
 *****************************************************************************/
/*!
 *  \brief        : DIAL_SERVER_Start
 *
 *  \param[in]    : NONE
 *  \param[out]   : NONE
 *
 *  \return       : OK/NOT_OK
 *****************************************************************************/
SYSTEM_STATUS DIAL_SERVER_Start (void)
{
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_OK;

    DIAL_DBG_FN_ENTRY("DIAL_SERVER_Start Entry");
    if(f_dial_server_start == FALSE) //this is done to start dial server
    {
        sys_status = DIAL_PostEventToDialThread(DIAL_SERVER_EV_START_DIAL_SERVER, NULL, 0);
        f_dial_server_start = TRUE;
    }

    if (f_dial_server_device_start == TRUE) // this is done to register dial server with upnp
    {
        sys_status = DIAL_PostEventToDialThread(DIAL_SERVER_EV_REGISTER_DIAL_WITH_UPNP, NULL, 0);
    }
    return sys_status;
}

SYSTEM_STATUS DIAL_StartService (void)
{
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_OK;
    DIAL_DBG_FN_ENTRY("DIAL_StartService Entry");

    if(f_dial_server_start == FALSE) //this is done to start dial server
   {
        sys_status = DIAL_PostEventToDialThread(DIAL_SERVER_EV_START_DIAL_SERVER, NULL, 0);
        f_dial_server_start = TRUE;
   }

    if ((f_dial_server_start == TRUE) && (f_dial_server_device_start == FALSE)) // this is done to register dial server with upnp
    {
        sys_status = DIAL_PostEventToDialThread(DIAL_SERVER_EV_REGISTER_DIAL_WITH_UPNP, NULL, 0);
        f_dial_server_device_start = TRUE;
    }
    return sys_status;
}

/******************************************************************************
 *  Function Name : DIAL_SERVER_Stop
 *****************************************************************************/
/*!
 *  \brief        : DIAL_SERVER_Stop
 *
 *  \param[in]    : NONE
 *  \param[out]   : NONE
 *
 *  \return       : OK/NOT_OK
 *****************************************************************************/
SYSTEM_STATUS DIAL_SERVER_Stop (void)
{
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_OK;

    DIAL_DBG_FN_ENTRY("DIAL_SERVER_Stop Entry");

    sys_status = DIAL_PostEventToDialThread(DIAL_SERVER_EV_DEREGISTER_DIAL_WITH_UPNP, NULL, 0);

    f_dial_server_start = FALSE;

    return sys_status;
}


SYSTEM_STATUS DIAL_StopService (void)
{
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_OK;

    DIAL_DBG_FN_ENTRY("DIAL_StopService Entry");

    sys_status = DIAL_PostEventToDialThread(DIAL_SERVER_EV_DEREGISTER_DIAL_WITH_UPNP, NULL, 0);

    f_dial_server_device_start = FALSE;

    return sys_status;
}

/******************************************************************************
 *  Function Name : DIAL_PostEventToDialThread
 *****************************************************************************/
/*!
 *  \brief        : DIAL_PostEventToDialThread
 *
 *  \param[in]    : event payload payload_length
 *  \param[out]   : NONE
 *
 *  \return       : OK/NOT_OK
 *****************************************************************************/
SYSTEM_STATUS DIAL_PostEventToDialThread( uint32_t event, 
               const void *payload, uint32_t payload_length)
{
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;

    DIAL_DBG_FN_ENTRY("DIAL_PostEventToDialThread");

    sys_status = SYSTEMITC_API_PostEvent(&f_dial_ev_queue, event, payload,
        payload_length);

    if (SYSTEMITC_OK == sys_status)
    {
        sys_status = SYSTEM_STATUS_OK;
    }
    else
    {
        DIAL_DBG_ERROR(("Posting event Failed with sys_status = %d", sys_status));
        sys_status = SYSTEM_STATUS_NOT_OK;
    }

    DIAL_DBG_FN_EXIT(sys_status);
    return sys_status;
}

/******************************************************************************
 *  Function Name : DIAL_DiagInit
 *****************************************************************************/
/*!
 *  \brief        : DIAL_DiagInit
 *  \param[in]    : NONE
 *  \param[out]   : NONE
 *
 *  \return       : OK/NOT_OK
 *
 *****************************************************************************/
static SYSTEM_STATUS DIAL_DiagInit (void)
{
    SYSTEM_STATUS    status = SYSTEM_STATUS_OK;
    DIAG_LOG_uiSegmentId_t  dial_DiagSegId = 0U;
    DIAG_LOG_uiSegmentId_t  dial_ExtraDiagSegId = 0U;

    if (DIAG_LOG_Init() != DIAG_LOG_STATUS_SUCCESS)
    {
        status = SYSTEM_STATUS_NOT_OK;
    }
    else
    {
        status = DIAG_LOG_RegisterTraceSegment(DIAL_DIAG_NAME,
                (uint32_t)strlen(DIAL_DIAG_NAME),
                NULL,
                &dial_DiagSegId);

        if((status == DIAG_LOG_STATUS_AEXIST_FAILURE) ||
                (status == DIAG_LOG_STATUS_VERSION_FAILURE) ||
                (status == DIAG_LOG_STATUS_ADONE_FAILURE) ||
                (status == DIAG_LOG_STATUS_SUCCESS))
        {
            DIAL_SetDialDiagSegId(dial_DiagSegId);

            status = DIAG_LOG_RegisterTraceSegment(DIAL_DIAG_EXTRA_NAME,
                    (uint32_t)strlen(DIAL_DIAG_EXTRA_NAME),
                    NULL,
                    &dial_ExtraDiagSegId);

            if((status == DIAG_LOG_STATUS_AEXIST_FAILURE) ||
                    (status == DIAG_LOG_STATUS_VERSION_FAILURE) ||
                    (status == DIAG_LOG_STATUS_ADONE_FAILURE) ||
                    (status == DIAG_LOG_STATUS_SUCCESS))
            {
                DIAL_SetDialDiagExtraSegId(dial_ExtraDiagSegId);
                status = SYSTEM_STATUS_OK;
            }
            else
            {
                status = SYSTEM_STATUS_NOT_OK;
            }
        }
        else
        {
            status = SYSTEM_STATUS_NOT_OK;
        }
    }

    return status;
}

/******************************************************************************
 *  Function Name : DIAL_MemInit
 *****************************************************************************/
/*!
 *  \brief        : DIAL_MemInit
 *  \param[in]    : NONE
 *  \param[out]   : NONE
 *
 *  \return       : OK/NOT_OK
 *
 *****************************************************************************/
static SYSTEM_STATUS DIAL_MemInit (void)
{
    SYSTEM_STATUS sys_status = MEMMAN_API_STATUS_FAILURE;
    SYSTEM_STATUS init_status = SYSTEM_STATUS_NOT_OK;

    DIAL_DBG_FN_ENTRY("DIAL_MemInit");

    sys_status = MEMMAN_API_Init();

    if (MEMMAN_API_STATUS_OK == sys_status)
    {
        /* Create the Dial memory pool */
        sys_status = MEMMAN_API_MemoryPoolCreateP(&f_Dial_MemoryPoolHandle,
                (char *)DIAL_MEMPOOL_NAME,
                0U,
                NULL,
                DIAL_MEMPOOL_SIZE,
                (uint32_t)MEMMAN_API_MEMORY_POOL_NO_CHUNK,
                0U);

        if ((sys_status != MEMMAN_API_STATUS_OK) && (sys_status != MEMMAN_API_STATUS_POOL_EXISTS))
        {
            DIAL_DBG_ERROR(("Failed to create Dial mem pool sys_status 0x%X", sys_status));
        }
        else
        {
            DIAL_DBG_INFO(("Mem pool initialized f_Dial_MemoryPoolHandle = %d", f_Dial_MemoryPoolHandle));
            init_status = SYSTEM_STATUS_OK;
        }
    }

    DIAL_DBG_FN_EXIT(init_status);

    return init_status;
}


/******************************************************************************
 *
 *  Function Name : DIAL_MemTerm
 *
 ******************************************************************************/
/*!
 *  \brief         This function will terminate memory pool for DIAL.
 *
 *  \param[in]     None
 *  \param[out]    None
 *
 *  \return        OK/NOT_OK
 *
 ******************************************************************************/
static SYSTEM_STATUS DIAL_MemTerm(void)
{
    SYSTEM_STATUS sys_status = MEMMAN_API_STATUS_FAILURE;
    SYSTEM_STATUS term_status = SYSTEM_STATUS_NOT_OK;

    DIAL_DBG_FN_ENTRY("DIAL_MemTerm");

    sys_status = MEMMAN_API_MemoryPoolDestroyP(f_Dial_MemoryPoolHandle);
    if (MEMMAN_API_STATUS_OK != sys_status)
    {
        DIAL_DBG_ERROR(("MEMMAN_API_MemoryPoolDestroyP failed sys_status 0x%X", sys_status));
    }
    else
    {
        f_Dial_MemoryPoolHandle = NULL;

        sys_status = MEMMAN_API_Term();

        if (MEMMAN_API_STATUS_OK != sys_status)
        {
            DIAL_DBG_ERROR(("MEMMAN_API_Term failed sys_status 0x%X", sys_status));
        }
        else
        {
            term_status = SYSTEM_STATUS_OK;
        }
    }

    DIAL_DBG_FN_EXIT(term_status);
    return(term_status);
}

/******************************************************************************
 *
 *  Function Name : DIAL_Malloc
 *
 ******************************************************************************/
/*!
 *  \brief         This function will allocate memory from DIAL memory pool.
 *
 *  \param[in]     size   -- How much memory needs to be allocated
 *  \param[out]    void * -- Valid if memory allocation is success full
 *
 *  \return        Valid if memory allocation  is success
 *                 NULL pointer incase of failure
 *
 ******************************************************************************/
void *DIAL_Malloc(uint32_t size)
{
    uint32_t *ptr = NULL;

    DIAL_DBG_FN_ENTRY(("DIAL_Malloc"));

    /* Round the allocation size into nearest big size to avoid fragmenation !!!! */
    if(size <= DIAL_MEM_SIZE_32)
    {
        size = DIAL_MEM_SIZE_32;
    }
    else if(size <= DIAL_MEM_SIZE_64)
    {
        size = DIAL_MEM_SIZE_64;
    }
    else if(size <= DIAL_MEM_SIZE_128)
    {
        size = DIAL_MEM_SIZE_128;
    }

    if ((ptr = MEMMAN_API_AllocStaticP(f_Dial_MemoryPoolHandle, size)) == NULL )
    {
        DIAL_DBG_ERROR(("MEMMAN_API_AllocStaticP failed by returning NULL pointer"));
    }
    else
    {
        memset(ptr, 0x0U, size);
    }

    DIAL_DBG_FN_EXIT(("ptr = %p", ptr));

    return (void *)ptr;
}

/******************************************************************************
 *
 *  Function Name : DIAL_Calloc
 *
 ******************************************************************************/
/*!
 *  \brief         This function will allocate memory from DIAL memory pool.
 *
 *  \param[in]     size   -- How much memory needs to be allocated
 *  \param[out]    void * -- Valid if memory allocation is success full
 *
 *  \return        Valid if memory allocation  is success
 *                 NULL pointer incase of failure
 *
 ******************************************************************************/
void *DIAL_Calloc(uint32_t nmemb, uint32_t size)
{
    uint32_t *ptr = NULL;
    uint32_t total = nmemb * size;

    DIAL_DBG_FN_ENTRY(("DIAL_Calloc"));

    ptr = DIAL_Malloc(total);

    DIAL_DBG_FN_EXIT(("ptr = %p", ptr));

    return (void *)ptr;
}


/******************************************************************************
 *
 *  Function Name : DIAL_Free
 *
 ******************************************************************************/
/*!
 *  \brief         This function will deallocate memory from DIAL memory pool.
 *
 *  \param[in]     ptr -- valid pointer which is already allocated via DIAL_Malloc/Calloc
 *  \param[out]    None
 *
 *  \return        OK/NOT_OK
 *
 ******************************************************************************/
SYSTEM_STATUS DIAL_Free(void *ptr)
{
    SYSTEM_STATUS sys_status = MEMMAN_API_STATUS_FAILURE;
    SYSTEM_STATUS free_status = SYSTEM_STATUS_NOT_OK;

    DIAL_DBG_FN_ENTRY(("DIAL_Free"));

    DIAL_DBG_INFO(("ptr = %p", ptr));

    sys_status = MEMMAN_API_FreeStaticP(f_Dial_MemoryPoolHandle, ptr);

    if (MEMMAN_API_STATUS_OK != sys_status)
    {
        DIAL_DBG_ERROR(("Failed to free memory sys_status 0x%X", sys_status));
    }
    else
    {
        ptr = NULL;
        free_status = SYSTEM_STATUS_OK;
    }

    DIAL_DBG_FN_EXIT(free_status);

    return free_status;
}

static int DIAL_SERVER_PrintMsg(const char* msg)
{
    return 0;
}

static int DIAL_SERVER_PrintError(const char * msg)
{
    return 0;
}

void* DIAL_EventThread (void *pdata)
{
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    uint32_t event = 0U;
    uint8_t event_payload[DIAL_MAX_PAYLOAD_SIZE] = { 0U, };
    uint32_t payload_size = 0U;

    DIAG_DECLARE_FUNCTION("DIAL_EventThread");

    do
    {
        sys_status = SYSTEMITC_API_PendEvent(&f_dial_ev_queue, SYSTEMITC_API_PEND_FOREVER);

        if (SYSTEMITC_OK != sys_status)
        {
            DIAL_DBG_ERROR(("Pending on Event Failed. sys_status = 0x%X", sys_status));

            (void)sleep(2U);
            continue;
        }

        DIAL_DBG_INFO(("GOT some EVENT processing it ......"));

        payload_size = DIAL_MAX_PAYLOAD_SIZE;
        sys_status = SYSTEMITC_API_ReadEvent(&f_dial_ev_queue, &event, &event_payload,
                &payload_size);

        if (SYSTEMITC_OK == sys_status)
        {
            switch (event)
            {
                case DIAL_SERVER_EV_REGISTER_DIAL_WITH_UPNP:
                    DIAL_DBG_INFO(("Got Event DIAL_SERVER_EV_START"));

                    sys_status = SYSTEM_STATUS_OK;
                    if (f_dial_server_service_handle == SSM_UPNP_DEVICE_HDL_INVALID)
                    {
                        sys_status = DialSSMInit();
                    }

                    if (sys_status == SYSTEM_STATUS_OK)
                    {
                        if ( (sys_status = RegisterDialServerWithUPNP()) != SYSTEM_STATUS_OK )
                        {
                            DIAL_DBG_ERROR(("RegisterDialServerWithUPNP() failed with status 0x%08X", sys_status));
                        }
                        else
                        {
                            DIAL_DBG_INFO(("RegisterDialServerWithUPNP() Successful"));
                        }
                    }
                    break;

                case DIAL_SERVER_EV_START_DIAL_SERVER:
                    DIAL_DBG_INFO(("Got Event DIAL_SERVER_EV_START_DIAL_SERVER"));
                    StartDialServer();
                    break;

                case DIAL_SERVER_EV_DEREGISTER_DIAL_WITH_UPNP:
                    DIAL_DBG_INFO(("Got Event DIAL_SERVER_EV_DEREGISTER_DIAL_WITH_UPNP"));
                    DeRegisterDialSeverWithUPNP();
                    break;

                default:
                    DIAL_DBG_ERROR(("Unhandled DIAL event: %d", event));
            }
        }
    }while(1);

    return 0;
}

static void StartDialServer(void)
{
    struct DIALAppCallbacks cb_nf = {netflix_start, netflix_stop, netflix_status};
        if (f_dial_server != NULL)
        {
            DIAL_stop(f_dial_server);
            DIAL_unregister_app(f_dial_server, "Netflix");
            DIAL_Free(f_dial_server);
            f_dial_server = NULL;
        }
        f_dial_server = DIAL_create();
        DIAL_register_app(f_dial_server, "Netflix", &cb_nf, NULL, 1, DIAL_ALLOWED_ORIGIN_WHITE_LIST_NETFLIX);
        DIAL_start(f_dial_server);
        f_dial_server_port = DIAL_get_port(f_dial_server);

}

static SYSTEM_STATUS CreateDialEventThread (void)
{
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;

    DIAL_DBG_FN_ENTRY("CreateDialEventThread");

    sys_status = SYSTEMUTIL_CTX_ContextCreate(&f_dial_server_context,
            DIAL_Malloc,
            DIAL_Free,
            (SYSTEMUTIL_CTX_PrintMsgFunc)DIAL_SERVER_PrintMsg,
            (SYSTEMUTIL_CTX_PrintErrFunc)DIAL_SERVER_PrintError);

    if (sys_status == SYSTEMUTIL_STATUS_OK)
    {
        if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_Init())
        {
            DIAL_DBG_INFO(("SYSTEMUTIL_HDL_Init success"));

            if ( SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_SetDetachState(&f_dial_server_thread_handle,
                        SYSTEMUTIL_THR_STATE_JOINABLE) )
            {
                DIAL_DBG_ERROR(("Failed to initialise thread to detatched/joinable state"));
            }
            else
            {
                if( SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_Create( &f_dial_server_thread_handle,
                            DIAL_EVENT_THREAD_NAME,
                            DIAL_EventThread,
                            NULL,
                            f_dial_server_context))
                {
                    DIAL_DBG_ERROR(("Creating Dial Event Thread failed"));
                }
                else
                {
                    DIAL_DBG_INFO(("Thread created"));
                    sys_status = SYSTEM_STATUS_OK;
                }
            }
        }
        else
        {
            DIAL_DBG_ERROR(("HDL init failed"));
        }
    }
    else
    {
        DIAL_DBG_ERROR(("Context Creation Failed"));
    }

    DIAL_DBG_FN_EXIT (sys_status);

    return sys_status;
}

/******************************************************************************
 *  Function Name : CreateDialEventQueue
 ******************************************************************************/
/*!
 *  \brief         This function will create Dial Queue.
 *
 *  \param[in]     None
 *  \param[out]    None
 *
 *  \return        OK/NOT_OK
 ******************************************************************************/
static SYSTEM_STATUS CreateDialEventQueue(void)
{
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;

    DIAL_DBG_FN_ENTRY("CreateDialEventQueue");

    sys_status = SYSTEMITC_API_Init();

    if (SYSTEMITC_OK != sys_status )
    {
        DIAL_DBG_ERROR(("SYSTEMITC_Init failed satus = 0x%x", sys_status));
    }
    else if (SYSTEMITC_OK != (sys_status = SYSTEMITC_API_CreateEventQueue(&f_dial_ev_queue)))
    {
        DIAL_DBG_ERROR(("Queue creation Failed with sys_status = 0x%x", sys_status));
    }
    else
    {
        sys_status = SYSTEM_STATUS_OK;
    }

    DIAL_DBG_FN_EXIT(sys_status);

    return(sys_status);
}


/*
    1. Creates a DIAL device in SSM
    2. Creates a DIAL service and registers the service xml
    3. Sets SSM UPNP Properties - Friendly name, Model, Manufacturer
 */
static SYSTEM_STATUS DialSSMInit (void)
{
    SYSTEM_STATUS sys_status = SSM_UPNP_STATUS_ERROR;
    STATUS status = SYSTEM_STATUS_NOT_OK;

    DIAL_DBG_FN_ENTRY("DialSSMInit");

    sys_status = SSM_UPNP_Device_CreateEx(SSM_UPNP_DeviceType_Dial, &f_dial_server_device_handle);

    if (sys_status == SSM_UPNP_STATUS_OK)
    {
        sys_status = SSM_UPNP_Device_CreateServiceEx(f_dial_server_device_handle,
                                                     "dialdevice.xml",
                                                     "dial-multiscreen-org",
                                                     "dial",
                                                     1,
                                                     &f_dial_server_service_handle);
        if (sys_status == SSM_UPNP_STATUS_OK)
        {
            DIAL_DBG_INFO(("DIAL_SSM_Init. Dial device and service created successfully!!\n"));

            status = SYSTEM_STATUS_OK;
        }
        else
        {
            status = SYSTEM_STATUS_NOT_OK;
            DIAL_DBG_ERROR(("DIAL_SSM_Init. SSM_UPNP_Device_CreateServiceEx failed with status: 0x%x!!\n", sys_status));
        }
    }
    else
    {
        status = SYSTEM_STATUS_NOT_OK;
        DIAL_DBG_ERROR(("DIAL_SSM_Init. SSM_UPNP_Device_CreateEx failed with status: 0x%x!!\n", sys_status));
    }

    DIAL_DBG_FN_EXIT(status);

    return status;
}

static SYSTEM_STATUS RegisterDialServerWithUPNP (void)
{
    UBYTE app_url_prop[DIAL_SERVER_MAX_APP_URL_PROP_SIZE] = { 0U, };
    STATUS status = NOT_OK;
    SYSTEMSTRING_Handle string_handle;
    SYSTEM_STATUS sys_status = SSM_UPNP_STATUS_ERROR;
    struct DIALAppCallbacks cb_nf = {netflix_start, netflix_stop, netflix_status};

        DIAL_DBG_FN_ENTRY("RegisterDialServerWithUPNP");

        (void)UPNP_MGR_GetIPv4AddressAsString(f_dial_server_ip_addr);

        sprintf(app_url_prop, "http://%s:%d/apps/", f_dial_server_ip_addr, f_dial_server_port);

        DIAL_DBG_INFO(("App URL Property: %s", app_url_prop));

        if ( (status = ENGAPICmcUtilGetUtf8SystemStringFromDvbString(app_url_prop,&string_handle)) != ERROR )
        {

            sys_status = SSM_UPNP_Device_SetAdditionalProperty(f_dial_server_device_handle, 
                    SSM_UPNP_Device_AdditionalPropType_AppUrlRespHeader, 
                    string_handle);

            SYSTEMSTRING_Destroy(string_handle);

            if (sys_status != SSM_UPNP_STATUS_OK)
            {
                sys_status = SYSTEM_STATUS_NOT_OK;
                DIAL_DBG_ERROR(("SSM_UPNP_Device_SetAdditionalProperty() Failed to set Additional property\n"));
            }
            else
            {
                sys_status = SSM_UPNP_Device_Enable(f_dial_server_device_handle,SSM_UPNP_DEFAULT_EXPIRY_TIME);
                if (sys_status == SSM_UPNP_STATUS_OK)
                {
                    sys_status = SYSTEM_STATUS_OK;
                    DIAL_DBG_INFO(("DIAL_SSM_Init. SSM_UPNP_Device_Enable succesfull!!\n"));
                }
                else
                {
                    sys_status = SYSTEM_STATUS_NOT_OK;
                    DIAL_DBG_ERROR(("DIAL_SSM_Init. SSM_UPNP_Device_Enable failed: 0x%x!!\n", sys_status));
                }
            }
        }
        else
        {
            sys_status = SYSTEM_STATUS_NOT_OK;
            DIAL_DBG_ERROR(("ENGAPICmcUtilGetUtf8SystemStringFromDvbString failed"));
        }

    DIAL_DBG_FN_EXIT(sys_status);

    return sys_status;
}

static void DeRegisterDialSeverWithUPNP (void)
{
    DIAG_DECLARE_FUNCTION("DeRegisterDialSeverWithUPNP");
    (void)SSM_UPNP_Device_Disable(f_dial_server_device_handle);
}

static DIALStatus netflix_start(DIALServer *ds, const char *appname,
                                const char *payload, const char *additionalDataUrl,
                                DIAL_run_t *run_id, void *callback_data) 
{
    REMOTE_ACTION_PAYLOAD *remote_action_payload = NULL;
    STATUS status = OK;
    DIALStatus dialRunningStatus = kDIALStatusRunning;
    BOOLEAN netflixRunningStatus = TRUE;

    DIAG_DECLARE_FUNCTION("netflix_start\n");

    remote_action_payload = APIMalloc(sizeof(REMOTE_ACTION_PAYLOAD));
    if(remote_action_payload == NULL)
    {
        dialRunningStatus = kDIALStatusStopped;
    }
    else
    {
        netflixRunningStatus = IsNetflixRunning();

        if (FALSE == netflixRunningStatus)
        {
            // construct the payload to determine if it has changed from the previous launch
            memset( f_dial_server_query_param, 0, sizeof(f_dial_server_query_param) );
            strcat( f_dial_server_query_param, defaultLaunchParam );
            if(strlen(payload))
            {
                /* source_type values from payload have the following meaning
                 *  1 - launch from hot key,         2 - launch from menu,
                 *  6 - launch from webbrowser,      9 - launch from banner Ad,
                 * 17 - launch from EPG Guide,      18 - launch from channel number
                 * 22 - launch as boot to suspend
                 */
                if ((!strcmp(payload,"source_type=1"))  || (!strcmp(payload,"source_type=2"))  ||
                    (!strcmp(payload,"source_type=6"))  || (!strcmp(payload,"source_type=9"))  ||
                    (!strcmp(payload,"source_type=17")) || (!strcmp(payload,"source_type=18")) ||
                    (!strcmp(payload,"source_type=22")))
                {
                    strcpy( f_dial_server_query_param, payload);
                }
                else
                {
                    char * pUrlEncodedParams;
                    pUrlEncodedParams = DIAL_UTIL_UrlEncode( payload );
                    if( pUrlEncodedParams )
                    {
                        strcat( f_dial_server_query_param, "&dial=");
                        strcat( f_dial_server_query_param, pUrlEncodedParams );
                        DIAL_Free( pUrlEncodedParams );
                    }
                }
            }
            if(strlen(additionalDataUrl))
            {
                strcat(f_dial_server_query_param, "&");
                strcat(f_dial_server_query_param, additionalDataUrl);
            }
            DIAL_DBG_INFO(("queryParams = %s\n",f_dial_server_query_param ));

            remote_action_payload->action_type = REMOTE_ACTION_LAUNCH_NETFLIX_APPLICATION;
            remote_action_payload->source = REMOTE_ACTION_SOURCE_COMPANION_DEVICE;
            remote_action_payload->data.dial_payload=(UBYTE *)APIMalloc(DIAL_MAX_PAYLOAD+DIAL_MAX_ADDITIONALURL+40);
            if(remote_action_payload->data.dial_payload != NULL)
            {
                strcpy((char *)remote_action_payload->data.dial_payload, f_dial_server_query_param);
                if (OK != (status = OSQEasyPost((void *)&remote_action_payload,
                       (UBYTE) sizeof(REMOTE_ACTION_PAYLOAD *),
                       APP_EV_QUEUE,
                       (UBYTE)OSGetTaskID(),
                       (UBYTE)APP_TASK,(ULONG)EV_DIAL_SERVER_LAUNCH_APP)))
                {
                    dialRunningStatus = kDIALStatusStopped;
                }
            }
            else
            {
                dialRunningStatus = kDIALStatusStopped;
            }
        }
    }
    return dialRunningStatus;
}

static DIALStatus netflix_status(DIALServer *ds, const char *appname,
                                 DIAL_run_t run_id, int* pCanStop, void *callback_data) 
{
    DIALStatus dialNetflixAppStatus = kDIALStatusStopped;
    BOOLEAN netflixRunningStatus = FALSE;

    DIAG_DECLARE_FUNCTION("netflix_status");

    *pCanStop = 1;

    netflixRunningStatus = IsNetflixRunning();

    if (TRUE == netflixRunningStatus)
    {
        dialNetflixAppStatus = kDIALStatusRunning;
    }

    DIAL_DBG_INFO(("Netflix Application Status[%d]", dialNetflixAppStatus));

    return dialNetflixAppStatus;

}

static void netflix_stop(DIALServer *ds, const char *appname, DIAL_run_t run_id,
                         void *callback_data) 
{
    STATUS status = OK;
    REMOTE_ACTION_PAYLOAD *remote_action_payload = NULL;

    DIAG_DECLARE_FUNCTION("netflix_stop");

    remote_action_payload = APIMalloc(sizeof(REMOTE_ACTION_PAYLOAD));

    remote_action_payload->action_type = REMOTE_ACTION_EXIT_NETFLIX_APPLICATION;
    remote_action_payload->source = REMOTE_ACTION_SOURCE_COMPANION_DEVICE;
    remote_action_payload->data.dial_payload = NULL;
    
    if ( OK != (status =OSQEasyPost((void *)&remote_action_payload,
               (UBYTE) sizeof(REMOTE_ACTION_PAYLOAD *),
               APP_EV_QUEUE,
               (UBYTE)OSGetTaskID(),
               (UBYTE)APP_TASK,(ULONG)EV_DIAL_SERVER_EXIT_APP)))
    {
        DIAL_DBG_ERROR(("netflix_stop() Failed to send message to APP_TASK\n"));
    }

    return;
}


static BOOLEAN IsNetflixRunning (void)
{
    BOOLEAN netflixRunningStatus = FALSE;
    STATUS status = ERROR;
    APPMGR_APPLICATION_INFO appInfo;

    DIAG_DECLARE_FUNCTION("IsNetflixRunning");


    memset((void*) &appInfo, 0x0, sizeof(appInfo));

    status = APPMGRGetOverlayApplicationInfo(&appInfo);

    if (OK == status)
    {
        if (APPMGR_ENGINE_TYPE_NETFLIX == appInfo.engine_type)
        {
            if (APPMGR_APP_STATE_ACTIVE_FOCUSSED == appInfo.current_state)
            {
                DIAL_DBG_INFO(("Netflix Application is Already Running."));
                netflixRunningStatus = TRUE;
            }
        }
    }
    else
    {
        /* APPMGRGetOverlayApplicationInfo will return ERROR if the Overlay Application
          is in APPMGR_APP_STATE_UNDEF State. Since this is default state before launching any
          Overlay Application, we can consider the NETFLIX App as not running */
        DIAL_DBG_ERROR(("Failed to Get Netflix Application Info status=%d", status));
    }

    return netflixRunningStatus;
}



