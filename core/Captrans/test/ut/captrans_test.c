/*
    Copyright (c) NDS Limited 2005

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/*
 * CAPTRANS's IPC functions */

#include "captrans_test_internal.h"

#ifdef CAPTRANS_TEST_FAKE_IO
#include <stdio.h>
#include <sys/stat.h>
#include <sys/types.h>

#undef open
#undef fopen
#undef chmod
#undef mkfifo
#undef unlink

int fake_open(const char *pathname, int flags,...)
{
    char relative_path[256] = ".";

    strcpy(&relative_path[1], pathname);
    /* Some evil injected code goes here. */

    return open(relative_path,flags);
}

FILE *fake_fopen(const char *path, const char *mode)
{
    char relative_path[256] = ".";

    strcpy(&relative_path[1], path);
    return fopen(relative_path, mode);
}

int fake_chmod(const char *pathname, mode_t mode)
{
    char relative_path[256] = ".";

    strcpy(&relative_path[1], pathname);
    return chmod(relative_path, mode);
}

int fake_mkfifo(const char *pathname, mode_t mode)
{
    char relative_path[256] = ".";

    mkdir("./fifo/", 0777);

    strcpy(&relative_path[1], pathname);
    return mkfifo(relative_path, mode);
}

int fake_unlink(const char *pathname)
{
    char relative_path[256] = ".";

    strcpy(&relative_path[1], pathname);
    return unlink(relative_path);
}
#endif

SYSINIT_ComponentHandle g_component_handle = (SYSINIT_ComponentHandle)0xF00DF00D;
int g_captrans_test_errorReturn = 0;

DIAG_LOG_uiSegmentId_t              CAPTRANS_TEST_LogID;
MEMMAN_API_MemoryPoolHandle*        p_captrans_test_mem_pool_handle;


/* Local prototypes */
static SYSTEM_STATUS CAPTRANS_TEST_InitDiag(void);

static SYSTEM_STATUS CAPTRANS_TEST_InitOther(void);

static SYSTEM_STATUS CAPTRANS_TEST_InitMemman(void);

static SYSTEM_STATUS CAPTRANS_TEST_Term(void);

int CAPTRANS_TEST_main(void)
{
    if (CAPTRANS_TEST_Init() == CAPTRANS_STATUS_OK)
    {
        (void)CAPTRANS_TEST_Term();
    }
    return g_captrans_test_errorReturn;
}

/** @brief Wait for specified number of seconds on supplied semaphore */
int CAPTRANS_TEST_waitOnsem(sem_t * const sem, const time_t seconds)
{
    struct timespec l_timeout_time;

    (void)clock_gettime(CLOCK_REALTIME, &l_timeout_time);
    l_timeout_time.tv_sec += seconds;
    return sem_timedwait(sem, &l_timeout_time);
}

SYSTEM_STATUS CAPTRANS_TEST_Initialise(void)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    status = CAPTRANS_Initialise();

    return status;
}
/*===========================================================================*/
/**  @brief Initialises the CAPTRANS_TEST functionality
  *  @return CAPTRANS_STATUS_OK upon successful completion,
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  *  @post The CAPTRANS server side component will have been initialised.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_TEST_Init(void)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;

    /* Initialise logging */
    if (CAPTRANS_TEST_InitDiag() != DIAG_LOG_STATUS_SUCCESS)
    {
        /* We're in trouble, and can't even tell anyone about it... bah! */
        status = CAPTRANS_STATUS_NOT_OK;
    }
    else
    {
        status = CAPTRANS_TEST_InitOther();
    }

    return status;
}


/*===========================================================================*/
/**  @brief Set up diagnostic logging
  *  @params[out] logging_id Set to the logging ID for our component
 */
/*===========================================================================*/
static SYSTEM_STATUS CAPTRANS_TEST_InitDiag(void)
{
    SYSTEM_STATUS status = DIAG_LOG_STATUS_FAILURE;

    if (DIAG_LOG_Init() == DIAG_LOG_STATUS_SUCCESS)
    {
        if (DIAG_LOG_RegisterTraceSegment((const char *)CAPTRANS_TEST_NAME,
                                          (uint32_t)strlen((const char *)CAPTRANS_TEST_NAME),
                                          NULL,
                                          &CAPTRANS_TEST_LogID) == DIAG_LOG_STATUS_SUCCESS)
        {
            if (DIAG_LOG_SetTraceSettings(CAPTRANS_TEST_LogID, TRACE_ALL) == DIAG_LOG_STATUS_SUCCESS)
            {
                status = DIAG_LOG_STATUS_SUCCESS;
            }
        }
    }

    return status;
}


/*===========================================================================*/
/**  @brief Initialises the remaining CAPTRANS_TEST functionality once
  *  DIAG has been enabled
  *  @return CAPTRANS_STATUS_OK upon successful completion,
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
 */
/*===========================================================================*/
static SYSTEM_STATUS CAPTRANS_TEST_InitOther(void)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;

    DIAG_DECLARE_FUNCTION("CAPTRANS_TEST_InitOther");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    /* Get values from config file */
    if (CAPTRANS_TEST_InitMemman() != CAPTRANS_STATUS_OK)
    {
        DIAG_LOG_FATAL(CAPTRANS_TEST_LogID, ("Failed to initialise MEMMAN"));
        return CAPTRANS_STATUS_NOT_OK;
    }

    /* Init system locator */
    if((SYSTEMLOCATOR_Init() != SYSTEMLOCATOR_STATUS_OK))
    {
        DIAG_LOG_FATAL(CAPTRANS_TEST_LogID, ("Failed to initialise SYSTEMLOCATOR"));
        return CAPTRANS_STATUS_NOT_OK;
    }

    CAPTRANS_TEST_RegisterMPMMocks();

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, status);
    return (status);
}


/*===========================================================================*/
/**  @brief Reads the CAPTRANS configuration parameters from the "captrans.cfg"
  *  configuration file. The required section names and keyword names are
  *  listed in the config_element array along with the name of each variable
  *  that the data must be read into.
  *  @return CAPTRANS_STATUS_OK upon successful completion,
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
static SYSTEM_STATUS CAPTRANS_TEST_InitMemman(void)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    SYSTEM_STATUS mem_status;
    SYSTEMCONFIG_HANDLE config_handle;
    char poolName[MEMMAN_API_MAX_POOL_NAME_LEN];
    uint32_t poolNameLen = (uint32_t) MEMMAN_API_MAX_POOL_NAME_LEN;
    uint32_t poolSize = 0U;
    uint32_t poolFlags = 0U;

    DIAG_DECLARE_FUNCTION("CAPTRANS_TEST_InitMemman");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    if (MEMMAN_API_Init() != MEMMAN_API_STATUS_OK)
    {
        DIAG_LOG_ERROR(CAPTRANS_TEST_LogID, ("MEMMAN_API_Init Failed"));
        status = CAPTRANS_STATUS_NOT_OK;
    }
    else
    {
        /* Read all the values from the config file first... */
        if (SYSTEMCONFIG_OpenFile("captrans.cfg", &config_handle) != SYSTEMCONFIG_STATUS_OK)
        {
            DIAG_LOG_ERROR(CAPTRANS_TEST_LogID, ("Failed to open captrans_test config file"));
        }
        else
        {
            if (SYSTEMCONFIG_GetStringValue(config_handle,
                                            "MEMORY_CONFIGURATION",
                                            "POOL_NAME_CAPTRANS_TEST",
                                            &poolNameLen,
                                            poolName) != SYSTEMCONFIG_STATUS_OK)
            {
                DIAG_LOG_ERROR(CAPTRANS_TEST_LogID, ("Failed to get POOL_NAME_CAPTRANS_TEST value from config file"));
            }
            else if (SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                  "MEMORY_CONFIGURATION",
                                                  "POOL_SIZE_CAPTRANS_TEST",
                                                  &poolSize) != SYSTEMCONFIG_STATUS_OK)
            {
                DIAG_LOG_ERROR(CAPTRANS_TEST_LogID, ("Failed to get POOL_SIZE_CAPTRANS_TEST value from config file"));
            }
            else if (SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                  "MEMORY_CONFIGURATION",
                                                  "POOL_FLAGS_CAPTRANS_TEST",
                                                  &poolFlags) != SYSTEMCONFIG_STATUS_OK)
            {
                DIAG_LOG_ERROR(CAPTRANS_TEST_LogID, ("Failed to get POOL_FLAGS_CAPTRANS_TEST value from config file"));
            }
            else
            {
                DIAG_LOG_INFO(CAPTRANS_TEST_LogID, ("poolName is %s", poolName));
                DIAG_LOG_INFO(CAPTRANS_TEST_LogID, ("poolSize is %d", poolSize));
                mem_status = MEMMAN_API_MemoryPoolCreateP(&p_captrans_test_mem_pool_handle,   /* Mem pool handle */
                                                          poolName,                                 /* pool name from cfg file */
                                                          poolFlags,                                /* flags */
                                                          NULL,                                     /* Let MemMan decide address */
                                                          poolSize,                                 /* size from cfg file */
                                                          MEMMAN_API_MEMORY_POOL_NO_CHUNK,          /* Pool is not growable */
                                                          0U);

                if ((mem_status != MEMMAN_API_STATUS_OK) &&
                    (mem_status != MEMMAN_API_STATUS_POOL_EXISTS))
                {
                    DIAG_LOG_ERROR(CAPTRANS_TEST_LogID, ("Failed to create MEMMAN pool"));
                }
                else
                {
                    DIAG_LOG_INFO(CAPTRANS_TEST_LogID, ("MEMMAN_API_MemoryPoolCreateP returns %d", status));
                    status =  CAPTRANS_STATUS_OK;
                }
            }

            if (SYSTEMCONFIG_CloseFile(config_handle) != SYSTEMCONFIG_STATUS_OK)
            {
                DIAG_LOG_ERROR(CAPTRANS_TEST_LogID, ("Failed to close config file"));
            }
        }
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, status);
    return status;
}


/*===========================================================================*/
/**  @brief Terminates the CAPTRANS server functionality. Note that this still
  *  needs some attention.
  *  @return CAPTRANS_STATUS_OK upon successful completion,
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  *  @post The CAPTRANS server side component will have been terminated.
  */
/*===========================================================================*/
static SYSTEM_STATUS CAPTRANS_TEST_Term(void)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;

    (void)MEMMAN_API_MemoryPoolDestroyP(p_captrans_test_mem_pool_handle);

    return status;
}


/*****************************************************************************
 Common funcs to set things up
******************************************************************************/
void CAPTRANS_TEST_common_start( SYSTEMLOCATOR_Handle *source,
                                                SYSTEMLOCATOR_Handle *destination,
                                                SYSTEMLOCATOR_Handle *content,
                                                bool ttml)
{
    char *expected_ip = "192.168.0.111";
    char *expected_mime = (ttml) ? "application/ttml+xml"
                                 : "text/vtt";


    CAPTRANS_TEST_SetCurrentStreamTime(MCM_MEDIACONN_HANDLE_INVALID, 0U, 0U, true);

    (void)SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_DVB, SYSTEMLOCATOR_TYPE_SERVICE, source);
    (void)SYSTEMLOCATOR_SetIntegerProperty(*source, SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID, 1U);
    (void)SYSTEMLOCATOR_SetIntegerProperty(*source, SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID, 2U);
    (void)SYSTEMLOCATOR_SetIntegerProperty(*source, SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID, 3U);
    (void)SYSTEMLOCATOR_SetIntegerProperty(*source, SYSTEMLOCATOR_PROPID_I_SERVICE_ID, 4U);

    (void)SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_LOCAL, SYSTEMLOCATOR_TYPE_NETWORK_DESTINATION, destination);
    (void)SYSTEMLOCATOR_SetIntegerProperty(*destination, SYSTEMLOCATOR_PROPID_I_CONNECTION_MANAGER_ID, 1U);
    (void)SYSTEMLOCATOR_SetStringProperty(*destination, SYSTEMLOCATOR_PROPID_S_DESTINATION_IP_ADDRESS, (uint8_t*)expected_ip);

    (void)SYSTEMLOCATOR_Clone(*source,content);

    test_HTTPSERVER_reset();
    test_HTTPSERVER_setDestIP(expected_ip);
}


void CAPTRANS_TEST_common_end( SYSTEMLOCATOR_Handle source,
                                              SYSTEMLOCATOR_Handle destination,
                                              SYSTEMLOCATOR_Handle content)
{
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("CAPTRANS_END2END_TEST_common_end");

    (void)SYSTEMLOCATOR_Delete(content);
    (void)SYSTEMLOCATOR_Delete(source);
    (void)SYSTEMLOCATOR_Delete(destination);
}


