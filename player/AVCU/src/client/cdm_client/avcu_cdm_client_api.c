/*
  Copyright (c) NDS Limited 2016

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the license that you have entered into with NDS Limited.
  Use of this material without an express license from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/


/* Header file inclusion */
#include "diag_log.h"
#include "memman_api.h"
#include "systemconfig.h"

/* AVCU_CDM */
#include "avcu_cdm_common.h"
#include "avcu_cdm_api.h"
#include "avcu_cdm_ipc_common.h"
#include "avcu_cdm_client_ipc.h"

/** AVCU CDM CLIENT segment ID for DIAG */
uint32_t                        gAvcuCdmSegmentId;
#define AVCU_CDM_DIAG_SEG_ID    gAvcuCdmSegmentId

#define AVCU_CDM_CLIENT_DIAG_NAME   ("AVCU_CDM_C") /* @brief DIAG output name for AVCU_CDM_CLIENT */


/* Defines the name for the configuration section in the config file */
#define AVCU_CDM_CONFIG_SECTION_CLIENT_MEMORY_POOL                 ("AVCU_CDM_CLIENT_MEM_POOL")

/* Defines the name for the key of the pool name in the config file */
#define AVCU_CDM_MEMMAN_CLIENT_MEMORY_POOL_NAME_KEY                ("AVCU_CDM_CLIENT_POOL_NAME")

/** @brief Defines the name for the key of the pool creation flags in the config file*/
#define AVCU_CDM_MEMMAN_CLIENT_MEMORY_POOL_FLAGS_KEY               ("AVCU_CDM_CLIENT_POOL_FLAGS")

/** @brief Defines the name for the key of the pool size in the config file*/
#define AVCU_CDM_MEMMAN_CLIENT_MEMORY_POOL_SIZE_KEY                ("AVCU_CDM_CLIENT_POOL_SIZE")

#define AVCU_CDM_MEMMAN_CLIENT_MEMORY_POOL_NAME_LENGTH 64U

#define AVCU_CDM_CLIENT_MEMORY_NAME_DEFAULT "AVCU_CDM_CLIENT_MEMORY"
#define AVCU_CDM_CLIENT_MEMORY_POOL_FLAGS_DEFAULT 0U
#define AVCU_CDM_CLIENT_MEMORY_POOL_SIZE_DEFAULT  4096

/* Defines the name for the configuration section for key system in the config file */
#define AVCU_CDM_CONFIG_SECTION_KEY_SYSTEM_SUPPORTED               ("AVCU_CDM_KEY_SYSTEM_SUPPORTED")

/* Defines the name for the key systems supported count in the config file */
#define AVCU_CDM_KEY_SYSTEM_SUPPORTED_COUNT                        ("KEY_SYSTEM_SUPPORTED_COUNT")

/* Defines the name for the key system in the config file */
#define AVCU_CDM_KEY_SYSTEM_SUPPORTED_NAMES                        ("KEY_SYSTEM_SUPPORTED_TYPE_0")

/* Can support more if required, with the code change */
#define AVCU_CDM_KEY_SYSTEM_SUPPORTED_MAX_COUNT                    (9)

/* Malloc function is different for client and server, so define it here */
#define AVCU_CDM_Cvt_Bin2Hex(pp_buffout, buffin, buffin_length)   \
    AVCU_CDM_Cvt_Bin2Hex_X((pp_buffout), (buffin), (buffin_length), AVCU_CDM_Client_Malloc)

MEMMAN_API_MemoryPoolHandle  *avcu_cdm_client_memory_pool = NULL; /* AVCU CDM client memory pool handle */
static SYSTEMUTIL_CTX_Context       avcu_cdm_client_sysutil_context; /* AVCU CDM client IPC  thread context */
static uint8_t g_clientCountCdm = 0; /* Counter to keep track of number of times init called*/

typedef struct AVCU_CDM_KEY_SYSTEM_SUPPORTED_s
{
    uint32_t            keySystemSupportedCount;
    SYSTEMSTRING_Handle *pKeySystemsSupported;
} AVCU_CDM_KEY_SYSTEM_SUPPORTED;

static AVCU_CDM_KEY_SYSTEM_SUPPORTED g_keySystemSupported = {};

/* Local function declarations */
static SYSTEM_STATUS initCdmClientDiagSegments(void);
static SYSTEM_STATUS termCdmClientDiagSegments(void);
static SYSTEM_STATUS AVCU_CDM_Client_Free(void *ptr);
static void *AVCU_CDM_Client_Malloc(uint32_t size);
static void *AVCU_CDM_Client_Calloc(uint32_t num_elements, uint32_t size_each_element);
static int AVCU_CDM_Client_PrintMsg(char *msg);
static int AVCU_CDM_Client_PrintError(char *msg);

static SYSTEM_STATUS AVCU_CDM_Client_ReadMemoryPoolConfig(char *pool_name, uint32_t pool_name_len, uint32_t *pool_flags, uint32_t *pool_size);

static SYSTEM_STATUS AVCU_CDM_Client_ReadConfigFile(void);

static SYSTEM_STATUS AVCU_CDM_Client_ReadKeySupported(SYSTEMCONFIG_HANDLE fileHandle);

static SYSTEM_STATUS AVCU_CDM_Client_CleanupReadConfigFile(void);

static SYSTEM_STATUS AVCU_CDM_Client_CleanupKeySystemSupported(void);

/* Client side AVCU CDM Initialisation function.This function will be invoked by AVCU CDM clients (currently player is the only client).
 * It is responsible for all the initialisation needed for client AVCU CDM module */
SYSTEM_STATUS AVCU_CDM_API_Init(void)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;
    char pool_name[AVCU_CDM_MEMMAN_CLIENT_MEMORY_POOL_NAME_LENGTH];
    uint32_t pool_flag = AVCU_CDM_CLIENT_MEMORY_POOL_FLAGS_DEFAULT;
    uint32_t pool_size= AVCU_CDM_CLIENT_MEMORY_POOL_SIZE_DEFAULT;
    uint32_t pool_name_len = AVCU_CDM_MEMMAN_CLIENT_MEMORY_POOL_NAME_LENGTH;

    /* For cleanup if initialisation fails */
    enum
    {
        DONE_INIT_DIAGSEG,
        DONE_INIT_SYSSTRING,
        DONE_INIT_SYSCONFIG,
        DONE_INIT_MEMMAN,
        DONE_INIT_THREAD,
        DONE_INIT_RDMEMCONFIG,
        DONE_INIT_MEMPOOL,
        DONE_INIT_RDCONFIG,
        DONE_INIT_CONTEXT,
        DONE_INIT_IPC
    };
    uint32_t done_init_bmask = 0U;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_Init");

    /* Perform initialization only once */
    if(g_clientCountCdm == 0)
    {
        STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
            initCdmClientDiagSegments(),
            done_init_bmask, DONE_INIT_DIAGSEG,
            ("initCdmClientDiagSegments failed, status = 0x%x", status) );

        STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
            SYSTEMSTRING_Init(),
            done_init_bmask, DONE_INIT_SYSSTRING,
            ("SYSTEMSTRING_Init failed with status = 0x%x", status) );

        STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
            SYSTEMCONFIG_Init(),
            done_init_bmask, DONE_INIT_SYSCONFIG,
            ("SYSTEMCONFIG_Init failed with status = 0x%x", status) );

        STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
            MEMMAN_API_Init(),
            done_init_bmask, DONE_INIT_MEMMAN,
            ("MEMMAN_API_Init failed with status = 0x%x", status) );

        STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
            SYSTEMUTIL_THR_Init(),
            done_init_bmask, DONE_INIT_THREAD,
            ("SYSTEMUTIL_THR_Init failed with status = 0x%x", status) );

        STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
            AVCU_CDM_Client_ReadMemoryPoolConfig(pool_name, pool_name_len, &pool_flag, &pool_size),
            done_init_bmask, DONE_INIT_RDMEMCONFIG,
            ("AVCU_CDM_Client_ReadMemoryPoolConfig failed with status = 0x%x", status) );

        /* Create the client side memory pool */
        STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
            MEMMAN_API_MemoryPoolCreateP(
                &avcu_cdm_client_memory_pool,   /* Mem pool handle */
                pool_name,                      /* name of memory pool */
                pool_flag,                      /* flags (reserved for future use) */
                NULL,                           /* Let MemMan decide address */
                pool_size,                      /* chunk size is given size */
                MEMMAN_API_MEMORY_POOL_NO_CHUNK,/* no need to grow */
                0U),
            done_init_bmask, DONE_INIT_MEMPOOL,
            ("MEMMAN_API_MemoryPoolCreateP failed with status = 0x%x", status) );

        STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
            AVCU_CDM_Client_ReadConfigFile(),
            done_init_bmask, DONE_INIT_RDCONFIG,
            ("AVCU_CDM_Client_ReadConfigFile failed with status = 0x%x", status) );

        /* Create the context need for client thread */
        STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
            SYSTEMUTIL_CTX_ContextCreate(&avcu_cdm_client_sysutil_context, AVCU_CDM_Client_Malloc, AVCU_CDM_Client_Free, AVCU_CDM_Client_PrintMsg, AVCU_CDM_Client_PrintError),
            done_init_bmask, DONE_INIT_CONTEXT,
            ("SYSTEMUTIL_CTX_ContextCreate failed with status = 0x%x", status) );

        /* Call client side IPC initialisation function */
        STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
            AVCU_CDM_CLIENT_IPC_Init(avcu_cdm_client_sysutil_context),
            done_init_bmask, DONE_INIT_IPC,
            ("AVCU_CDM_CLIENT_IPC_Init failed with status = 0x%x", status) );

        DIAG_LOG_MIL(gAvcuCdmSegmentId, ("Client initialisation done!!!"));

        if( !SYSTEM_STATUS_IS_OK(status) )
        {
            /* Cleanup on initialisation failure */
            TERM_IF_INITIALISED(done_init_bmask, DONE_INIT_IPC,
                AVCU_CDM_CLIENT_IPC_Term());

            TERM_IF_INITIALISED(done_init_bmask, DONE_INIT_CONTEXT,
                (void) SYSTEMUTIL_CTX_ContextDestroy(avcu_cdm_client_sysutil_context) );

            TERM_IF_INITIALISED(done_init_bmask, DONE_INIT_RDCONFIG,
                (void) AVCU_CDM_Client_CleanupReadConfigFile() );

            TERM_IF_INITIALISED(done_init_bmask, DONE_INIT_MEMPOOL,
                (void) MEMMAN_API_MemoryPoolDestroyP(avcu_cdm_client_memory_pool) );

            /* Cleanup not required for DONE_INIT_RDMEMCONFIG */

            TERM_IF_INITIALISED(done_init_bmask, DONE_INIT_THREAD,
                (void) SYSTEMUTIL_THR_Term() );

            TERM_IF_INITIALISED(done_init_bmask, DONE_INIT_MEMMAN,
                (void) MEMMAN_API_Term() );

            TERM_IF_INITIALISED(done_init_bmask, DONE_INIT_SYSCONFIG,
                (void) SYSTEMCONFIG_Term() );

            TERM_IF_INITIALISED(done_init_bmask, DONE_INIT_SYSSTRING,
                (void) SYSTEMSTRING_Term() );

            TERM_IF_INITIALISED(done_init_bmask, DONE_INIT_DIAGSEG,
                (void) termCdmClientDiagSegments() );

            status = AVCU_CDM_API_STATUS_ERROR;
        }
    }

    if( SYSTEM_STATUS_IS_OK(status) )
    {
        g_clientCountCdm++;

        status = AVCU_CDM_API_STATUS_OK;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);

    return status;
}

/* Called by AVCU CDM clients(currently player) to terminate the AVCU CDM client */
SYSTEM_STATUS AVCU_CDM_API_Term(void)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;

    /* for storing which termination routines failed, 0 means nothing failed */
    enum
    {
        ERR_TERM_IPC,
        ERR_TERM_CONTEXT,
        ERR_TERM_RDCONFIG,
        ERR_TERM_MEMPOOL,
        ERR_TERM_RDMEMCONFIG,
        ERR_TERM_THREAD,
        ERR_TERM_MEMMAN,
        ERR_TERM_SYSCONFIG,
        ERR_TERM_SYSSTRING,
        ERR_TERM_DIAGSEG
    };
    uint32_t err_term_bmask = 0U;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_Term");

    DIAG_LOG_MIL(gAvcuCdmSegmentId, ("Client AVCU_CDM_API_Term called"));

    if(g_clientCountCdm == 1)
    {
        g_clientCountCdm--;

         /* Terminate AVCU CDM CLIENT IPC */
        EXECFN_SETFAILBIT_REPORT_ERR(status,
            AVCU_CDM_CLIENT_IPC_Term(),
            err_term_bmask, ERR_TERM_IPC,
            ("AVCU_CDM_CLIENT_IPC_Term failed with status = 0x%x", status) );

        EXECFN_SETFAILBIT_REPORT_ERR(status,
            SYSTEMUTIL_CTX_ContextDestroy(avcu_cdm_client_sysutil_context),
            err_term_bmask, ERR_TERM_CONTEXT,
            ("SYSTEMUTIL_CTX_ContextDestroy failed with status = 0x%x", status) );

        EXECFN_SETFAILBIT_REPORT_ERR(status,
            AVCU_CDM_Client_CleanupReadConfigFile(),
            err_term_bmask, ERR_TERM_RDCONFIG,
            ("AVCU_CDM_Client_CleanupReadConfigFile failed with status = 0x%x", status) );

        EXECFN_SETFAILBIT_REPORT_ERR(status,
            MEMMAN_API_MemoryPoolDestroyP(avcu_cdm_client_memory_pool),
            err_term_bmask, ERR_TERM_MEMPOOL,
            ("MEMMAN_API_MemoryPoolDestroyP failed with status = 0x%x", status) );

        /* Cleanup not required for ERR_TERM_RDMEMCONFIG */

        EXECFN_SETFAILBIT_REPORT_ERR(status,
            SYSTEMUTIL_THR_Term(),
            err_term_bmask, ERR_TERM_THREAD,
            ("SYSTEMUTIL_THR_Term failed with status = 0x%x", status) );

        EXECFN_SETFAILBIT_REPORT_ERR(status,
            MEMMAN_API_Term(),
            err_term_bmask, ERR_TERM_MEMMAN,
            ("MEMMAN_API_Term failed with status = 0x%x", status) );

        EXECFN_SETFAILBIT_REPORT_ERR(status,
            SYSTEMCONFIG_Term(),
            err_term_bmask, ERR_TERM_SYSCONFIG,
            ("SYSTEMCONFIG_Term failed with status = 0x%x", status) );

        EXECFN_SETFAILBIT_REPORT_ERR(status,
            SYSTEMSTRING_Term(),
            err_term_bmask, ERR_TERM_SYSSTRING,
            ("SYSTEMSTRING_Term failed with status = 0x%x", status) );

        EXECFN_SETFAILBIT_REPORT_ERR(status,
            termCdmClientDiagSegments(),
            err_term_bmask, ERR_TERM_DIAGSEG,
            ("termCdmClientDiagSegments failed with status = 0x%x", status) );

        if(err_term_bmask)
        {
            status = AVCU_CDM_API_STATUS_ERROR;
        }

        DIAG_LOG_MIL(gAvcuCdmSegmentId, ("Client AVCU_CDM_API_Term finished with status = 0x%x", status));
    }
    else if(g_clientCountCdm == 0)
    {
        /* term called without init */
        DIAG_LOG_ERROR(gAvcuCdmSegmentId, ("Error: AVCU_CDM_API_Term called before AVCU_CDM_API_Init"));
        status = AVCU_CDM_API_STATUS_ERROR;
    }
    else
    {
        /* wait for all clients to close */
        g_clientCountCdm--;
    }

    return status;
}

/********************/
/* LOCAL FUNCTIONS */
/********************/
/* Called by sytemutil thread to allocate the memory required for AVCU CDM IPC client thread. */
static void *AVCU_CDM_Client_Malloc(uint32_t size)
{
    return MEMMAN_API_AllocStaticP(avcu_cdm_client_memory_pool, size);
}

/* Allocate zero initialized memory */
static void *AVCU_CDM_Client_Calloc(uint32_t num_elements, uint32_t size_each_element)
{
    return MEMMAN_API_CallocStaticP(avcu_cdm_client_memory_pool, num_elements, size_each_element);
}

/* Called by sytemutil thread to free the memory allocated for the AVCU CDM IPC client thread using the above API */
static SYSTEM_STATUS AVCU_CDM_Client_Free(void *ptr)
{
    return MEMMAN_API_FreeStaticP(avcu_cdm_client_memory_pool, ptr);
}

/* Called by systemutil thread  to print the message related to AVCU CDM IPC client thread */
static int AVCU_CDM_Client_PrintMsg(char *msg)
{
    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Client_PrintMsg");

    AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_CLIENT_SYSTEMUTIL_PrintMsg::[%s]", msg));

    AVCU_CDM_DIAG_LOG_FN_EXIT(0U);
    return 0;
}

/* Called by systemutil thread to print the error messages related to AVCU CDM IPC client thread */
static int AVCU_CDM_Client_PrintError(char *msg)
{
    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Client_PrintError");

    AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_CLIENT_SYSTEMUTIL_PrintError::[%s]", msg));

    AVCU_CDM_DIAG_LOG_FN_EXIT(0U);
    return 0;
}

/* init DIAG segments */
static SYSTEM_STATUS initCdmClientDiagSegments(void)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;

    /* For cleanup if initialisation fails */
    enum
    {
        DONE_INIT_DIAG,
        DONE_INIT_TRACESEG
    };
    uint32_t done_init_bmask = 0;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("initDiagSegments");

    /* Set gAvcuCdmSegmentId to 0, so that "???" is printed on logs if DIAG_Init fails */
    gAvcuCdmSegmentId = 0;

    STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
        DIAG_LOG_Init(),
        done_init_bmask, DONE_INIT_DIAG,
        ("DIAG_LOG_Init failed, status = 0x%x", status) );

    STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
        DIAG_LOG_RegisterTraceSegment(
            AVCU_CDM_CLIENT_DIAG_NAME, strlen(AVCU_CDM_CLIENT_DIAG_NAME),
            NULL /* Irrelevant an RPC table */, &gAvcuCdmSegmentId),
        done_init_bmask, DONE_INIT_TRACESEG,
        ("failed to register AVCU CDM Client trace segment, status = 0x%x", status) );

    if( !SYSTEM_STATUS_IS_OK(status) )
    {
        /* Cleanup on initialisation failure */
        TERM_IF_INITIALISED(done_init_bmask, DONE_INIT_TRACESEG,
            DIAG_LOG_UnregisterTraceSegment(gAvcuCdmSegmentId) );

        TERM_IF_INITIALISED(done_init_bmask, DONE_INIT_DIAG,
            DIAG_LOG_Term() );

        status = AVCU_CDM_API_STATUS_ERROR;
    }
    else
    {
        status = AVCU_CDM_API_STATUS_OK;
    }


    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

/* term DIAG segments */
static SYSTEM_STATUS termCdmClientDiagSegments(void)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;

    /* for storing which termination routines failed, 0 means nothing failed */
    enum
    {
        ERR_TERM_TRACESEG,
        ERR_TERM_DIAG
    };
    uint32_t err_term_bmask = 0;

    DIAG_DECLARE_FUNCTION("termCdmClientDiagSegments");

    EXECFN_SETFAILBIT_REPORT_ERR(status,
        DIAG_LOG_UnregisterTraceSegment(gAvcuCdmSegmentId),
        err_term_bmask, ERR_TERM_TRACESEG,
        ("DIAG_LOG_UnregisterTraceSegment failed with status = 0x%x", status) );

    EXECFN_SETFAILBIT_REPORT_ERR(status,
        DIAG_LOG_Term(),
        err_term_bmask, ERR_TERM_DIAG,
        ("DIAG_LOG_Term failed with status = 0x%x", status) );

    if(err_term_bmask)
    {
        status = AVCU_CDM_API_STATUS_ERROR;
    }
    else
    {
        status = AVCU_CDM_API_STATUS_OK;
    }

    return status;
}

static SYSTEM_STATUS  AVCU_CDM_Client_ReadMemoryPoolConfig(char *pool_name, uint32_t pool_name_len, uint32_t *pool_flags, uint32_t *pool_size)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;
    SYSTEM_STATUS status_closefile = AVCU_CDM_API_STATUS_OK;
    SYSTEMCONFIG_HANDLE fileHandle = SYSTEMCONFIG_HANDLE_INVALID;
    char *configFileSectionName = AVCU_CDM_CONFIG_SECTION_CLIENT_MEMORY_POOL;

    /* For cleanup if initialisation fails */
    enum
    {
        DONE_OPEN_FILE,
        DONE_RD_CONFIG,
        DONE_CLOSE_FILE
    };
    uint32_t done_init_bmask = 0U;

    DIAG_DECLARE_FUNCTION("AVCU_CDM_Client_ReadMemoryPoolConfig");

    STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
        SYSTEMCONFIG_OpenFile(AVCU_CDM_CONFIG_FILE_NAME, &fileHandle),
        done_init_bmask, DONE_OPEN_FILE,
        ("failed to open config file=%s, stat=%#x", AVCU_CDM_CONFIG_FILE_NAME, status) );

    /* Get memory pool parameters */
    STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
        SYSTEMCONFIG_GetStringValue(fileHandle, configFileSectionName, AVCU_CDM_MEMMAN_CLIENT_MEMORY_POOL_NAME_KEY, &pool_name_len, pool_name),
        done_init_bmask, DONE_RD_CONFIG,
        ("failed to get AVCU_CDM_MEMMAN_CLIENT_MEMORY_POOL_NAME_KEY value, status=%#x", status) );

    STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
        SYSTEMCONFIG_GetIntegerValue(fileHandle, configFileSectionName, AVCU_CDM_MEMMAN_CLIENT_MEMORY_POOL_FLAGS_KEY, pool_flags),
        done_init_bmask, DONE_RD_CONFIG,
        ("failed to get AVCU_CDM_MEMMAN_CLIENT_MEMORY_POOL_FLAGS_KEY value, status=%#x", status) );

    STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
        SYSTEMCONFIG_GetIntegerValue(fileHandle, configFileSectionName, AVCU_CDM_MEMMAN_CLIENT_MEMORY_POOL_SIZE_KEY, pool_size),
        done_init_bmask, DONE_RD_CONFIG,
        ("failed to get AVCU_CDM_MEMMAN_CLIENT_MEMORY_POOL_SIZE_KEY value, status=%#x", status) );

    /* Close file handle */
    TERM_IF_INITIALISED(done_init_bmask, DONE_OPEN_FILE,
        EXECFN_SETPASSBIT_REPORT_ERR(status_closefile,
            SYSTEMCONFIG_CloseFile(fileHandle),
            done_init_bmask, DONE_CLOSE_FILE,
            ("failed to close config file, status=%#x", status_closefile) ) );

    if( SYSTEM_STATUS_IS_OK(status) && SYSTEM_STATUS_IS_OK(status_closefile))
    {
        status = AVCU_CDM_API_STATUS_OK;
    }
    else
    {
        status = AVCU_CDM_API_STATUS_ERROR;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

/* Config file read stuff */
static SYSTEM_STATUS  AVCU_CDM_Client_ReadConfigFile(void)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;
    SYSTEM_STATUS status_closefile = AVCU_CDM_API_STATUS_OK;
    SYSTEMCONFIG_HANDLE fileHandle = SYSTEMCONFIG_HANDLE_INVALID;

    /* For cleanup if initialisation fails */
    enum
    {
        DONE_OPEN_FILE,
        DONE_RD_CONFIG_KEY_SUPPORTED,
        DONE_CLOSE_FILE
    };
    uint32_t done_init_bmask = 0U;

    DIAG_DECLARE_FUNCTION("AVCU_CDM_Client_ReadConfigFile");

    STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
        SYSTEMCONFIG_OpenFile(AVCU_CDM_CONFIG_FILE_NAME, &fileHandle),
        done_init_bmask, DONE_OPEN_FILE,
        ("failed to open config file=%s, stat=%#x", AVCU_CDM_CONFIG_FILE_NAME, status) );

    /* Get key system supported parameters */
    STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
        AVCU_CDM_Client_ReadKeySupported(fileHandle),
        done_init_bmask, DONE_RD_CONFIG_KEY_SUPPORTED,
        ("AVCU_CDM_Client_ReadKeySupported failed with status = 0x%x", status) );

    /* Close file handle */
    TERM_IF_INITIALISED(done_init_bmask, DONE_OPEN_FILE,
        EXECFN_SETPASSBIT_REPORT_ERR(status_closefile,
            SYSTEMCONFIG_CloseFile(fileHandle),
            done_init_bmask, DONE_CLOSE_FILE,
            ("failed to close config file, status=%#x", status_closefile) ) );

    if( SYSTEM_STATUS_IS_OK(status) && SYSTEM_STATUS_IS_OK(status_closefile))
    {
        status = AVCU_CDM_API_STATUS_OK;
    }
    else
    {
        status = AVCU_CDM_API_STATUS_ERROR;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}


/* Get key system supported parameters */
static SYSTEM_STATUS AVCU_CDM_Client_ReadKeySupported(SYSTEMCONFIG_HANDLE fileHandle)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    SYSTEM_STATUS call_status = AVCU_CDM_API_STATUS_ERROR;
    uint32_t keySystemSupportedCount = 0U;
    uint32_t keySystemSupportedIdx = 0U;
    uint32_t keySystemSupportedNamesLen = 0U;
    uint32_t keySystemSupportedNamesIdxPos = 0U;
    uint32_t keySystemSupportedValueLen = 0U;
    SYSTEMSTRING_Handle *pKeySystemsSupported = NULL;
    char     keySystemSupportedNames[] = AVCU_CDM_KEY_SYSTEM_SUPPORTED_NAMES;
    char     keySystemSupportedValue[AVCU_CDM_KEY_SYSTEM_SUPPORTED_NAME_MAX_LENGTH] = {};

    DIAG_DECLARE_FUNCTION("AVCU_CDM_Client_ReadKeySupported");

    if(!SYSTEM_STATUS_IS_OK(
            call_status = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                                    AVCU_CDM_CONFIG_SECTION_KEY_SYSTEM_SUPPORTED,
                                                    AVCU_CDM_KEY_SYSTEM_SUPPORTED_COUNT,
                                                    &keySystemSupportedCount)) )
    {
        AVCU_CDM_DIAG_LOG_ERROR(("failed to read %s from config file, status=%#x",
                                AVCU_CDM_KEY_SYSTEM_SUPPORTED_COUNT, call_status));
    }
    else if(keySystemSupportedCount > AVCU_CDM_KEY_SYSTEM_SUPPORTED_MAX_COUNT)
    {
        AVCU_CDM_DIAG_LOG_FATAL(("Invalid KEY_SYSTEM_SUPPORTED_COUNT value: %d", keySystemSupportedCount));
    }
    else if(keySystemSupportedCount == 0U)
    {
        /* 0 key supported is valid, don't update global as its already zero */
        status = AVCU_CDM_API_STATUS_OK;
    }
    else if( NULL == (pKeySystemsSupported = AVCU_CDM_Client_Malloc(keySystemSupportedCount * sizeof(SYSTEMSTRING_Handle))) )
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Unable to allocate memory for storing key system supported"));
    }
    else
    {
        /* Initialize all system strings to SYSTEMSTRING_NULL_HANDLE, so we know none are allocated */
        for(keySystemSupportedIdx=0 ; (keySystemSupportedIdx < keySystemSupportedCount) ; keySystemSupportedIdx++)
        {
            pKeySystemsSupported[keySystemSupportedIdx] = SYSTEMSTRING_NULL_HANDLE;
        }

        /* Idx is at the end */
        keySystemSupportedNamesLen = strlen(AVCU_CDM_KEY_SYSTEM_SUPPORTED_NAMES);
        keySystemSupportedNamesIdxPos = keySystemSupportedNamesLen - 1;

        /* Print key system supported count */
        AVCU_CDM_DIAG_LOG_INFO(("%s: %d", AVCU_CDM_KEY_SYSTEM_SUPPORTED_COUNT, keySystemSupportedCount));

        /* Read all the key system supported from config file */
        for(keySystemSupportedIdx=0 ; (keySystemSupportedIdx < keySystemSupportedCount) ; keySystemSupportedIdx++)
        {
            /* Construct the name such as "KEY_SYSTEM_SUPPORTED_0" by just changing the last character */
            keySystemSupportedNames[keySystemSupportedNamesIdxPos] = keySystemSupportedIdx + '0';

            keySystemSupportedValueLen = AVCU_CDM_KEY_SYSTEM_SUPPORTED_NAME_MAX_LENGTH;

            /* Read from config file */
            if(!SYSTEM_STATUS_IS_OK(
                call_status = SYSTEMCONFIG_GetStringValue(fileHandle,
                                                    AVCU_CDM_CONFIG_SECTION_KEY_SYSTEM_SUPPORTED,
                                                    keySystemSupportedNames,
                                                    &keySystemSupportedValueLen,
                                                    keySystemSupportedValue)) )
            {
                /* Config file read failed */
                AVCU_CDM_DIAG_LOG_ERROR(("Read from config file failed for key: %s, status=%#x", keySystemSupportedNames, call_status));
                break;
            }
            else if( SYSTEMSTRING_STATUS_OK !=
                        (call_status = SYSTEMSTRING_Create( (const uint8_t*)keySystemSupportedValue,
                                                    keySystemSupportedValueLen,
                                                    SYSTEMSTRING_ENCODING_ISO_8859_1,
                                                    SYSTEMLANG_ISO639_any,
                                                    true,
                                                    &pKeySystemsSupported[keySystemSupportedIdx])) )
            {
                /* System string failed */
                AVCU_CDM_DIAG_LOG_ERROR(("SYSTEMSTRING_Create failed at idx: %d, status=%#x", keySystemSupportedIdx, call_status));
                break;
            }
            else
            {
                /* Print key system supported info */
                AVCU_CDM_DIAG_LOG_INFO(("%s: %s",keySystemSupportedNames, keySystemSupportedValue));
            }
        }

        /* Check for failure in for loop */
        if(keySystemSupportedIdx != keySystemSupportedCount)
        {
            /* Some failure in for loop, so free all allocated memory */

            for(keySystemSupportedIdx=0 ;
                (keySystemSupportedIdx < keySystemSupportedCount)
                && (pKeySystemsSupported[keySystemSupportedIdx] != SYSTEMSTRING_NULL_HANDLE);
                keySystemSupportedIdx++)
            {
                (void) SYSTEMSTRING_Destroy(pKeySystemsSupported[keySystemSupportedIdx]);
            }

            AVCU_CDM_Client_Free(pKeySystemsSupported);
        }
        else
        {
            /* All passed */

            /* Store it in global at the end when we know everything passed */
            g_keySystemSupported.keySystemSupportedCount = keySystemSupportedCount;
            g_keySystemSupported.pKeySystemsSupported = pKeySystemsSupported;

            status = AVCU_CDM_API_STATUS_OK;
        }
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS AVCU_CDM_Client_CleanupReadConfigFile(void)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_CDM_Client_CleanupReadConfigFile");

    status = AVCU_CDM_Client_CleanupKeySystemSupported();

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS AVCU_CDM_Client_CleanupKeySystemSupported(void)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;
    uint32_t keySystemSupportedCount = g_keySystemSupported.keySystemSupportedCount;
    SYSTEMSTRING_Handle *pKeySystemsSupported = g_keySystemSupported.pKeySystemsSupported;
    uint32_t keySystemSupportedIdx = 0U;

    DIAG_DECLARE_FUNCTION("AVCU_CDM_Client_CleanupKeySystemSupported");

    if(pKeySystemsSupported)
    {
        for(keySystemSupportedIdx=0 ;
            (keySystemSupportedIdx < keySystemSupportedCount)
            && (pKeySystemsSupported[keySystemSupportedIdx] != SYSTEMSTRING_NULL_HANDLE);
            keySystemSupportedIdx++)
        {
            (void) SYSTEMSTRING_Destroy(pKeySystemsSupported[keySystemSupportedIdx]);
        }

        AVCU_CDM_Client_Free(pKeySystemsSupported);
    }

    /* Update the global */
    g_keySystemSupported.keySystemSupportedCount = 0U;
    g_keySystemSupported.pKeySystemsSupported = NULL;

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

/* Client side create instance API. This a synchronous API and the calling thread will be blocked.
 * This shall return the instance for a CDM Instance. With in this instance there are can be multiple
 * CDM Sessions.
 */
/** @brief Create a CDM instance.
 *  @param[in]  avcuSessionHandle handle for AVCU session
 *  @param[out] pInstanceHandle handle to the new context
 *  @param[in] instanceCallback callback handler that will be notified of licence
 *      error / status notifications.
 *  @retval #AVCU_CDM_API_STATUS_OK if completed successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR if failed
 *  @retval #AVCU_CDM_API_STATUS_NOT_SUPPORTED if the api is not supported.
 */
SYSTEM_STATUS   AVCU_CDM_API_CreateInstance(uint32_t avcuSessionHandle,
                                            AVCU_CDM_API_INSTANCE_HANDLE *pCdmInstanceHandle,
                                            AVCU_CDM_API_InstanceCallback instanceCallback)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    AVCU_CDM_IPC_MESSAGE message = {};

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_CreateInstance");

    if( (pCdmInstanceHandle == NULL) || (avcuSessionHandle == 0U))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_API_CreateInstance(): Invalid params: pCdmInstanceHandle: 0x%x, avcuSessionHandle: 0x%x", pCdmInstanceHandle, avcuSessionHandle));
    }
    else
    {

        message.type.msgToServer_type = AVCU_CDM_IPC_MSG_TO_SVR_CREATE_CDM_INSTANCE;
        message.payload.createInstance.avcuSessionHandle = avcuSessionHandle;
        message.payload.createInstance.cdmInstanceCallback = instanceCallback;

        status = AVCU_CDM_CLIENT_SendMsgToServer(&message, sizeof(AVCU_CDM_IPC_MESSAGE), NULL);

        if(status != AVCU_CDM_API_STATUS_OK)
        {
            AVCU_CDM_DIAG_LOG_ERROR(("Failed to send message to the server status=0x%x", status));
        }
        else
        {
            *pCdmInstanceHandle = message.payload.cdmInstance;
            status = message.status;
            AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_API_CreateInstance(): cdmInstanceHandle: 0x%x",*pCdmInstanceHandle));
        }
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

/* Client side destroy instance API. This is a synchronous API and the calling thread will be blocked.
 * This shall destroy all the resource allocated with the instance and do a clean up.
*/
SYSTEM_STATUS AVCU_CDM_API_DestroyInstance(AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    AVCU_CDM_IPC_MESSAGE message = {};

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_DestroyInstance");

    AVCU_CDM_DIAG_LOG_PARAMS(("AVCU_CDM_API_DestroyInstance(): cdmInstanceHandle: 0x%x", cdmInstanceHandle));

    message.type.msgToServer_type = AVCU_CDM_IPC_MSG_TO_SVR_DESTROY_CDM_INSTANCE;
    message.payload.cdmInstance = cdmInstanceHandle;

    if(cdmInstanceHandle == 0U)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("cdmInstanceHandle is zero."));
    }
    else if(AVCU_CDM_API_STATUS_OK != AVCU_CDM_CLIENT_SendMsgToServer(&message, sizeof(AVCU_CDM_IPC_MESSAGE), NULL))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Failed to send message to the server status=0x%x", status));
    }
    else
    {
        AVCU_CDM_DIAG_LOG_INFO(("Message sent to the server to destroy the CDM instance "));
        status = message.status;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

/* Client side set AVCU session API. This a synchronous API and the calling thread will be blocked.
 * This shall set the corresponding AVCU session with the given CDM instance.
 */
/** @brief Set AVCU session.
 *  @param[in] cdmInstanceHandle handle of CDM instance
 *  @param[in] avcuSessionHandle handle of AVCU session (Valid AVCU session handle: To set
 *                                                  AVCU_API_SESSION_HANDLE_ILLEGAL: To unset)
 *  @retval #AVCU_CDM_API_STATUS_OK if completed successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR if failed
 *  @retval #AVCU_CDM_API_STATUS_NOT_SUPPORTED if the api is not supported.
 */
SYSTEM_STATUS AVCU_CDM_API_SetAVCUSession(AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                            uint32_t avcuSessionHandle)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    AVCU_CDM_IPC_MESSAGE message = {};
    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_SetAVCUSession");

    AVCU_CDM_DIAG_LOG_PARAMS(("cdmInstanceHandle: 0x%x, avcuSessionHandle: 0x%x",
                                                                                                                cdmInstanceHandle, avcuSessionHandle));

    if(cdmInstanceHandle == 0U || avcuSessionHandle == 0U)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid parameter"));
    }
    else
    {
        message.type.msgToServer_type = AVCU_CDM_IPC_MSG_TO_SVR_SET_AVCU_SESSION;
        message.payload.setAvcuSession.cdmInstance = cdmInstanceHandle;
        message.payload.setAvcuSession.avcuSessionHandle = avcuSessionHandle;

        status = AVCU_CDM_CLIENT_SendMsgToServer(&message, sizeof(AVCU_CDM_IPC_MESSAGE), NULL);

        if(status != AVCU_CDM_API_STATUS_OK)
        {
            AVCU_CDM_DIAG_LOG_ERROR(("Failed to send message to the server status=0x%x", status));
        }
        else
        {
            status = message.status;
            AVCU_CDM_DIAG_LOG_INFO(("Set AVCU session successfully, cdmInstanceHandle: 0x%x, avcuSessionHandle: 0x%x",
                                                                                                                cdmInstanceHandle, avcuSessionHandle));
        }

    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

/**
 * @brief Register CDM session callback.
 *
 * Register CDM session callback, to get license/provisioning notification from CDM server.
 *
 * @param[in] cdmDecrypterHandle  - CDM decrypter handle - Session/Decrypter handle for specific initData
 * @param[in] userData            - User Data
 * @param[in] sessionCallback     - A callback from CDM once it generates the Key Request and it handles
 *                                  KeyMessage, KeyReady and KeyError events
 *  @retval #AVCU_CDM_API_STATUS_OK if completed successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR/AVCU_CDM_API_STATUS_IO_ERROR/AVCU_CDM_API_STATUS_OS_FAILURE if failed
 */

SYSTEM_STATUS AVCU_CDM_API_RegisterSessionCallback(AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                       void *userData,
                                       AVCU_CDM_API_SessionCallback sessionCallback)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    AVCU_CDM_IPC_MESSAGE message={};

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_RegisterSessionCallback");

    AVCU_CDM_DIAG_LOG_PARAMS(("CAPI: AVCU_CDM_API_RegisterSessionCallback(): cdmInstanceHandle: 0x%x, sessionCallback=%p",
                                cdmInstanceHandle, sessionCallback));

    if(cdmInstanceHandle == 0U)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("cdmInstanceHandle is zero."));
    }
    else if(sessionCallback==NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR((" session callback is NULL"));
    }
    else
    {
        message.type.msgToServer_type = AVCU_CDM_IPC_MSG_TO_SVR_REGISTER_CDM_SESSION_CALLBACK;
        message.payload.registerCDMSessionInfo.cdmInstanceHandle = cdmInstanceHandle;
        message.payload.registerCDMSessionInfo.userData = userData;
        message.payload.registerCDMSessionInfo.cdmSessionCallback = sessionCallback;

        if(AVCU_CDM_API_STATUS_OK != AVCU_CDM_CLIENT_SendMsgToServerAsynch(&message, sizeof(AVCU_CDM_IPC_MESSAGE)))
        {
            AVCU_CDM_DIAG_LOG_ERROR(("Failed to send message to the server status=0x%x", status));
        }
        else
        {
            AVCU_CDM_DIAG_LOG_INFO(("Message sent to run the key session to the server"));
            status = AVCU_CDM_API_STATUS_OK; /* Async calls cannot return pass/fail from server */
        }
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}


/** @brief Create a decrypter for the CDM instance
 *  @param[in] cdmInstanceHandle handle to the CDM instance
 *  @param[in] mediaKeySystem - Media Key system
 *  @param[in] initData - Initialization data consists of container-specific data used for Key Request generation
 *  @param[in] initDataLen - Size of the initialization data
 *  @param[in] appData - Carries application-specific data with the Key Request
 *  @param[in] appDataLen - Size of the app data
 *  @param[out] pCdmDecrypterHandle handle to the CDM decrypter instance
 *  @retval #AVCU_CDM_API_STATUS_OK if completed successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR/AVCU_CDM_API_STATUS_IO_ERROR/AVCU_CDM_API_STATUS_OS_FAILURE if failed
 */
SYSTEM_STATUS AVCU_CDM_API_CreateDecrypterInstance(AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                                    const uint8_t *mediaKeySystem,
                                                    const uint8_t *initData,
                                                    uint32_t    initDataLen,
                                                    const uint8_t *appData,
                                                    uint32_t    appDataLen,
                                                    AVCU_CDM_API_DECRYPTER_HANDLE *pCdmDecrypterHandle)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    AVCU_CDM_IPC_MESSAGE *pmessage = NULL;
    uint32_t mediaKeyLen = 0U;
    uint32_t ipcMsgLen = 0U;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_CreateDecrypterInstance");
    AVCU_CDM_DIAG_LOG_PARAMS(("AVCU_CDM_API_CreateDecrypterInstance(): cdmInstanceHandle: 0x%x, mediaKeySystem=%s, initData=0x%x, initDataLen=%d, appData=0x%x, appDataLen=%d, pCdmDecrypterHandle=0x%x",
                                cdmInstanceHandle, mediaKeySystem, initData, initDataLen, appData, appDataLen, pCdmDecrypterHandle));

    if(cdmInstanceHandle == 0U)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("cdmInstanceHandle is zero."));
    }
    else if((mediaKeySystem==NULL) || (initData==NULL) || (initDataLen==0U) || (pCdmDecrypterHandle == NULL)
        || (MESSAGE_BUFFER_LENGTH < (mediaKeyLen = strlen((const char *) mediaKeySystem)) )
        || (MESSAGE_BUFFER_LENGTH < initDataLen )
        || (MESSAGE_BUFFER_LENGTH < appDataLen )
        || ( (appData == NULL) && (appDataLen != 0U) )
        )
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid arguments"));
    }
    else
    {
        /* set pCdmDecrypterHandle to return 0 in case it fails */
        *pCdmDecrypterHandle = 0U;

        ipcMsgLen = sizeof(AVCU_CDM_IPC_MESSAGE) + AVCU_CDM_WORD_ALIGNED_SZ(mediaKeyLen) + AVCU_CDM_WORD_ALIGNED_SZ(initDataLen) + AVCU_CDM_WORD_ALIGNED_SZ(appDataLen);

        pmessage = AVCU_CDM_Client_Calloc(1U, ipcMsgLen);
        if(pmessage == NULL)
        {
            AVCU_CDM_DIAG_LOG_ERROR(("Unable to allocate memory for sendig IPC pmessage: %d", ipcMsgLen));
        }
        else
        {
            pmessage->type.msgToServer_type = AVCU_CDM_IPC_MSG_TO_SVR_CREATE_DECRYPTER_INSTANCE;
            pmessage->payload.createDecrypterInfo.cdmInstance = cdmInstanceHandle;

            /* Note: Init order is important. Should be same on both Client and Server */
            AVCU_CDM_IpcInitVarData(&pmessage->payload.createDecrypterInfo.vszMem, ipcMsgLen);
            if(     AVCU_CDM_API_STATUS_OK != AVCU_CDM_IpcStoreVarData( /* mediaKeySytemBuff - first item in buffer */
                                                                    mediaKeySystem,
                                                                    mediaKeyLen,
                                                                    &pmessage->payload.createDecrypterInfo.mediaKeySytemBuff,
                                                                    &pmessage->payload.createDecrypterInfo.vszMem))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to store MediaKey in IPC"));
            }
            else if( AVCU_CDM_API_STATUS_OK != AVCU_CDM_IpcStoreVarData( /* initDataBuff     - second item in buffer */
                                                                    initData,
                                                                    initDataLen,
                                                                    &pmessage->payload.createDecrypterInfo.initDataBuff,
                                                                    &pmessage->payload.createDecrypterInfo.vszMem) )
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to store InitData in IPC"));
            }
            else if( AVCU_CDM_API_STATUS_OK != AVCU_CDM_IpcStoreVarData( /* appDataBuff      - third item in buffer */
                                                                    appData,
                                                                    appDataLen,
                                                                    &pmessage->payload.createDecrypterInfo.appDataBuff,
                                                                    &pmessage->payload.createDecrypterInfo.vszMem) )
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to store AppData in IPC"));
            }
            else if(AVCU_CDM_API_STATUS_OK != AVCU_CDM_IpcMarkClosedVarData(&pmessage->payload.createDecrypterInfo.vszMem) ) /* mark it closed / reset idxVarDataBuf buffer to be read from peer side */
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to close var len IPC"));
            }
            else if (AVCU_CDM_API_STATUS_OK != AVCU_CDM_CLIENT_SendMsgToServer(pmessage, ipcMsgLen, NULL))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to send pmessage to the server"));
            }
            else if( AVCU_CDM_API_STATUS_OK != (status = pmessage->status) )
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Error returned from server (0x%x)", status));
            }
            else
            {
                /* all done successfully */
                *pCdmDecrypterHandle = pmessage->payload.cdmDecrypterHandle;
                AVCU_CDM_DIAG_LOG_INFO(("CAPI: AVCU_CDM_API_CreateDecrypterInstance(): CdmDecrypterHandle: 0x%x, cdmInstanceHandle: 0x%x decrypter created",*pCdmDecrypterHandle, cdmInstanceHandle));
            }

            AVCU_CDM_Client_Free(pmessage);
            pmessage = NULL;
        }
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS AVCU_CDM_API_ProvisionResponseUpdate(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                          const void *userData,
                                          AVCU_CDM_API_SessionCallback sessionCallback,
                                          const uint8_t *provisionResponseData,
                                          uint32_t    provisionResponseDataLen)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    AVCU_CDM_IPC_MESSAGE *pmessage = NULL;
    uint32_t    ipcMsgLen=0U;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_ProvisionResponseUpdate");

    AVCU_CDM_DIAG_LOG_PARAMS(("CAPI: AVCU_CDM_API_ProvisionResponseUpdate(): CdmDecrypterHandle: 0x%x, provisionResponseData: 0x%x, provisionResponseDataLen=: %d, ProvisionData: \"%.10s\"",
                                cdmDecrypterHandle, provisionResponseData, provisionResponseDataLen, (char *) provisionResponseData));

    if((cdmDecrypterHandle == 0U) || (sessionCallback==NULL) || (provisionResponseData==NULL) || (provisionResponseDataLen==0U)
        || (MESSAGE_BUFFER_LENGTH < provisionResponseDataLen ) )
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid arguments"));
    }
    else
    {
        ipcMsgLen = sizeof(AVCU_CDM_IPC_MESSAGE) + AVCU_CDM_WORD_ALIGNED_SZ(provisionResponseDataLen);

        pmessage = AVCU_CDM_Client_Calloc(1U, ipcMsgLen);
        if(pmessage == NULL)
        {
            AVCU_CDM_DIAG_LOG_ERROR(("Unable to allocate memory for sendig IPC pmessage: %d", ipcMsgLen));
        }
        else
        {
            pmessage->type.msgToServer_type = AVCU_CDM_IPC_MSG_TO_SVR_PROVISION_RESPONSE_UPDATE;
            pmessage->payload.provisionResponseUpdateInfo.cdmDecrypterHandle = cdmDecrypterHandle;
            pmessage->payload.provisionResponseUpdateInfo.userData = userData;
            pmessage->payload.provisionResponseUpdateInfo.cdmSessionCallback = sessionCallback;

            AVCU_CDM_IpcInitVarData(&pmessage->payload.provisionResponseUpdateInfo.vszMem, ipcMsgLen);
            if(     AVCU_CDM_API_STATUS_OK != AVCU_CDM_IpcStoreVarData( /* provisionDataBuff */
                                                                provisionResponseData,
                                                                provisionResponseDataLen,
                                                                &pmessage->payload.provisionResponseUpdateInfo.provisionDataBuff,
                                                                &pmessage->payload.provisionResponseUpdateInfo.vszMem) )
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to store license data in IPC"));
            }
            else if( AVCU_CDM_API_STATUS_OK != AVCU_CDM_IpcMarkClosedVarData(&pmessage->payload.provisionResponseUpdateInfo.vszMem) ) /* mark it closed / reset idxVarDataBuf buffer to be read from peer side */
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to close var len IPC data"));
            }
            else if(AVCU_CDM_API_STATUS_OK != AVCU_CDM_CLIENT_SendMsgToServerAsynch(pmessage, ipcMsgLen))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to send pmessage to the server"));
            }
            else
            {
                AVCU_CDM_DIAG_LOG_INFO(("Message sent to the server to update the license info"));
                status = AVCU_CDM_API_STATUS_OK; /* Async calls cannot return pass/fail from server */
            }

            AVCU_CDM_Client_Free(pmessage);
            pmessage = NULL;
        }
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}



/**
 * @brief Generate a key request.
 *
 * CDM Decrypter shall request the Key system for a license using the Key Ids in the initData.
 *
 * @param[in] ui8LDL             - Limited Duration License - whether the license request is limitted or standard
 * @param[in] cdmDecrypterHandle  - CDM decrypter handle - Session/Decrypter handle for specific initData
 * @param[in] userData            - User Data
 * @param[in] sessionCallback     - A callback from CDM once it generates the Key Request and it handles
 *                                  KeyMessage, KeyReady and KeyError events
 *  @retval #AVCU_CDM_API_STATUS_OK if completed successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR/AVCU_CDM_API_STATUS_IO_ERROR/AVCU_CDM_API_STATUS_OS_FAILURE if failed
 */

SYSTEM_STATUS AVCU_CDM_API_GenerateKey(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                       uint8_t ui8LDL,
                                       const void *userData,
                                       AVCU_CDM_API_SessionCallback sessionCallback)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    AVCU_CDM_IPC_MESSAGE message={};

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_GenerateKey");

    AVCU_CDM_DIAG_LOG_PARAMS(("CAPI: AVCU_CDM_API_GenerateKey(): CdmDecrypterHandle: 0x%x, sessionCallback=%p",
                                cdmDecrypterHandle, sessionCallback));

    if((cdmDecrypterHandle == 0U) || (sessionCallback==NULL))
    {
        AVCU_CDM_DIAG_LOG_ERROR((" Invalid params"));
    }
    else
    {
        message.type.msgToServer_type = AVCU_CDM_IPC_MSG_TO_SVR_GENERATE_KEY;
        message.payload.generateKeyInfo.cdmDecrypterHandle = cdmDecrypterHandle;
        message.payload.generateKeyInfo.userData = (uint32_t *) userData;
        message.payload.generateKeyInfo.cdmSessionCallback = sessionCallback;
        message.payload.generateKeyInfo.uint8LDL = ui8LDL;

        if(AVCU_CDM_API_STATUS_OK != AVCU_CDM_CLIENT_SendMsgToServerAsynch(&message, sizeof(AVCU_CDM_IPC_MESSAGE)))
        {
            AVCU_CDM_DIAG_LOG_ERROR(("Failed to send message to the server status=0x%x", status));
        }
        else
        {
            AVCU_CDM_DIAG_LOG_INFO(("Message sent to run the key session to the server"));
            status = AVCU_CDM_API_STATUS_OK; /* Async calls cannot return pass/fail from server */
        }
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

/**
 * @brief Update the key  received as a response to the key request.
 *
 * @param[in] cdmDecrypterHandle  - CDM decrypter handle - Session/Decrypter handle for specific initData
 * @param[in] userData            - User Data
 * @param[in] sessionCallback     - Callback to be called when response to AVCU_CDM_API_MediaKeyUpdate has been received
 * @param[in] licenseResponseData - License Response data (key, policy) to be used by CDM for decryption
 * @param[in] responseDataLen     - Size of the response data
 *  @retval #AVCU_CDM_API_STATUS_OK if completed successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR/AVCU_CDM_API_STATUS_IO_ERROR/AVCU_CDM_API_STATUS_OS_FAILURE if failed
 */
SYSTEM_STATUS AVCU_CDM_API_MediaKeyUpdate(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                          const void *userData,
                                            AVCU_CDM_API_SessionCallback sessionCallback,
                                            const uint8_t *licenseResponseData,
                                            uint32_t    responseDataLen)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    AVCU_CDM_IPC_MESSAGE *pmessage = NULL;
    uint32_t    ipcMsgLen=0U;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_MediaKeyUpdate");

    AVCU_CDM_DIAG_LOG_PARAMS(("CAPI: AVCU_CDM_API_MediaKeyUpdate(): CdmDecrypterHandle: 0x%x, licenseResponseData: 0x%x, responseDataLen=: %d, licenseData: \"%.10s\"",
                                cdmDecrypterHandle, licenseResponseData, responseDataLen, (char *) licenseResponseData));

    if((cdmDecrypterHandle == 0U) || (sessionCallback==NULL) || (licenseResponseData==NULL) || (responseDataLen==0U)
        || (MESSAGE_BUFFER_LENGTH < responseDataLen ) )
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid arguments"));
    }
    else
    {
        ipcMsgLen = sizeof(AVCU_CDM_IPC_MESSAGE) + AVCU_CDM_WORD_ALIGNED_SZ(responseDataLen);

        pmessage = AVCU_CDM_Client_Calloc(1U, ipcMsgLen);
        if(pmessage == NULL)
        {
            AVCU_CDM_DIAG_LOG_ERROR(("Unable to allocate memory for sendig IPC pmessage: %d", ipcMsgLen));
        }
        else
        {
            pmessage->type.msgToServer_type = AVCU_CDM_IPC_MSG_TO_SVR_MEDIA_KEY_UPDATE;
            pmessage->payload.mediaKeyUpdateInfo.cdmDecrypterHandle = cdmDecrypterHandle;
            pmessage->payload.mediaKeyUpdateInfo.userData = (uint32_t *) userData;
            pmessage->payload.mediaKeyUpdateInfo.cdmSessionCallback = sessionCallback;

            AVCU_CDM_IpcInitVarData(&pmessage->payload.mediaKeyUpdateInfo.vszMem, ipcMsgLen);
            if(     AVCU_CDM_API_STATUS_OK != AVCU_CDM_IpcStoreVarData( /* licenseDataBuff */
                                                                licenseResponseData,
                                                                responseDataLen,
                                                                &pmessage->payload.mediaKeyUpdateInfo.licenseDataBuff,
                                                                &pmessage->payload.mediaKeyUpdateInfo.vszMem) )
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to store license data in IPC"));
            }
            else if( AVCU_CDM_API_STATUS_OK != AVCU_CDM_IpcMarkClosedVarData(&pmessage->payload.mediaKeyUpdateInfo.vszMem) ) /* mark it closed / reset idxVarDataBuf buffer to be read from peer side */
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to close var len IPC data"));
            }
            else if(AVCU_CDM_API_STATUS_OK != AVCU_CDM_CLIENT_SendMsgToServerAsynch(pmessage, ipcMsgLen))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to send pmessage to the server"));
            }
            else
            {
                AVCU_CDM_DIAG_LOG_INFO(("Message sent to the server to update the license info"));
                status = AVCU_CDM_API_STATUS_OK; /* Async calls cannot return pass/fail from server */
            }

            AVCU_CDM_Client_Free(pmessage);
            pmessage = NULL;
        }
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

/**
 * @brief Close the media key session.
 *
 * Any resources associated with this media key session is released. Any persistent data
 * should not be released or cleared.
 *
 * @param[in] cdmDecrypterHandle  - CDM decrypter handle - Session/Decrypter handle for specific initData
 *  @retval #AVCU_CDM_API_STATUS_OK if completed successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR/AVCU_CDM_API_STATUS_IO_ERROR/AVCU_CDM_API_STATUS_OS_FAILURE if failed
 */
SYSTEM_STATUS AVCU_CDM_API_MediaKeyClose(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    AVCU_CDM_IPC_MESSAGE message = {};

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_MediaKeyClose");

    AVCU_CDM_DIAG_LOG_PARAMS(("CAPI: AVCU_CDM_API_MediaKeyClose(): CdmDecrypterHandle: 0x%x", cdmDecrypterHandle));

    message.type.msgToServer_type = AVCU_CDM_IPC_MSG_TO_SVR_MEDIA_KEY_CLOSE;
    message.payload.cdmDecrypterHandle = cdmDecrypterHandle;

    if(cdmDecrypterHandle == 0U)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("CdmDecrypterHandle is zero."));
    }
    else if(AVCU_CDM_API_STATUS_OK != AVCU_CDM_CLIENT_SendMsgToServer(&message, sizeof(AVCU_CDM_IPC_MESSAGE), NULL))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Failed to send message to the server status=0x%x", status));
    }
    else
    {
        AVCU_CDM_DIAG_LOG_INFO(("Message sent to the server to close the media key"));
        status = message.status;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

/**
 * @brief Remove the media key session.
 *
 * Any resources associated with this media key session is released. Any persistent data
 * shall now be removed.
 *
 * @param[in] cdmDecrypterHandle  - CDM decrypter handle - Session/Decrypter handle for specific initData
 *  @retval #AVCU_CDM_API_STATUS_OK if completed successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR/AVCU_CDM_API_STATUS_IO_ERROR/AVCU_CDM_API_STATUS_OS_FAILURE if failed
 */
SYSTEM_STATUS AVCU_CDM_API_MediaKeyRemove(
    AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
            const void *userData,
            AVCU_CDM_API_SessionCallback sessionCallback)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    AVCU_CDM_IPC_MESSAGE message = {};

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_MediaKeyRemove");

    AVCU_CDM_DIAG_LOG_PARAMS(("CAPI: AVCU_CDM_API_MediaKeyRemove(): CdmDecrypterHandle: 0x%x", cdmDecrypterHandle));

    message.type.msgToServer_type = AVCU_CDM_IPC_MSG_TO_SVR_MEDIA_KEY_REMOVE;
    message.payload.mediakeyRemoveInfo.cdmDecrypterHandle = cdmDecrypterHandle;
    message.payload.mediakeyRemoveInfo.userData = (uint32_t *) userData;
    message.payload.mediakeyRemoveInfo.cdmSessionCallback = sessionCallback;

    if(cdmDecrypterHandle == 0U)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("CdmDecrypterHandle is zero."));
    }
    else if(AVCU_CDM_API_STATUS_OK != AVCU_CDM_CLIENT_SendMsgToServerAsynch(&message, sizeof(AVCU_CDM_IPC_MESSAGE)))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Failed to send message to the server status=0x%x", status));
    }
    else
    {
        AVCU_CDM_DIAG_LOG_INFO(("Message sent to the server to remove the media key"));
        status = AVCU_CDM_API_STATUS_OK; /* Async calls cannot return pass/fail from server */
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

/**
* @brief Returns the number of Key Systems supported.
*
* @param[out] NbKeySystemsSupported : Number of key system supported.
* @retval PLAYER_API_STATUS_OK on success. PLAYER_API_STATUS_FAILURE in case of error.
*/
SYSTEM_STATUS AVCU_CDM_API_GetNumberKeySystemsSupported(uint32_t* NbKeySystemsSupported)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_GetNumberKeySystemsSupported");

    if(NbKeySystemsSupported == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid Params"));
    }
    else
    {
        *NbKeySystemsSupported = g_keySystemSupported.keySystemSupportedCount;
        status = AVCU_CDM_API_STATUS_OK;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}


/**
* @brief Returns the SYSTEMSTRING from the list of key systems supported indexed by KeySystemIndex. The SYSTEMSTRING belongs to the MW
*               and needs to be cloned if retained by the client.
*
* @param[in] KeySystemIndex -  Index of the key system to get. This index must be a value between 0 and NbKeySystemsSupported - 1.
*                                 NbKeySystemsSupported is obtained using the API PLAYER_API_AVCU_CDM_GetNumberKeySystemsSupported().
* @param[out] KeySystem_p : Pointer to a SYSTEMSTRING Handle containing the requested key system value. This handle belongs to the MW.
* @retval PLAYER_API_STATUS_OK on success. PLAYER_API_STATUS_FAILURE in case of error.

*/
SYSTEM_STATUS AVCU_CDM_API_GetKeySystemByIndex(uint32_t KeySystemIndex, SYSTEMSTRING_Handle * KeySystem_p)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_GetKeySystemByIndex");

    if(g_keySystemSupported.keySystemSupportedCount == 0)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("keySystemSupportedCount is 0"));
    }
    if( (KeySystemIndex >= g_keySystemSupported.keySystemSupportedCount) || (KeySystem_p == NULL) )
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid Params"));
    }
    else
    {
        *KeySystem_p = g_keySystemSupported.pKeySystemsSupported[KeySystemIndex];
        status = AVCU_CDM_API_STATUS_OK;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

/**
 * @brief Handle the secure stop related services as specified in the service type.
 *
 * @param[in] cdmDecrypterHandle  - CDM decrypter handle - Session/Decrypter handle for specific initData
 * @param[in] servicetype         - secure stop service type
 * @param[in] securestopstatus    - secure stop status
 * @param[in] userData            - User Data
 * @param[in] securestopCallback  - Callback to be called when response to SecureStop_Services has been received
 * @param[in] sessionID           - session ID to updated
 * @param[in] sessionIDlength     - Size of the session ID
 *  @retval #AVCU_CDM_API_STATUS_OK if completed successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR/AVCU_CDM_API_STATUS_IO_ERROR/AVCU_CDM_API_STATUS_OS_FAILURE if failed
 */
SYSTEM_STATUS AVCU_CDM_API_HandleSecureStop_Services(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                            AVCU_CDM_API_SECURE_STOP_ServiceType servicetype,
                                            uint32_t    securestopstatus,
                                            const void *userData,
                                            AVCU_CDM_API_SecureStopCallback securestopCallback,
                                            const uint8_t *sessionID,
                                            uint32_t    sessionIDlength)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    AVCU_CDM_IPC_MESSAGE *pmessage = NULL;
    uint32_t    ipcMsgLen=0U;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_HandleSecureStop_Services");

    AVCU_CDM_DIAG_LOG_PARAMS(("CAPI: AVCU_CDM_API_HandleSecureStop_Services(): CdmDecrypterHandle: 0x%x, sessionID: 0x%x, sessionIDlength=: %d",
                                cdmDecrypterHandle, sessionID, sessionIDlength ));

    if((cdmDecrypterHandle == 0U) || (securestopCallback==NULL))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid arguments"));
    }
    else
    {
        ipcMsgLen = sizeof(AVCU_CDM_IPC_MESSAGE) + AVCU_CDM_WORD_ALIGNED_SZ(sessionIDlength);

        pmessage = AVCU_CDM_Client_Calloc(1U, ipcMsgLen);
        if(pmessage == NULL)
        {
            AVCU_CDM_DIAG_LOG_ERROR(("Unable to allocate memory for sendig IPC pmessage: %d", ipcMsgLen));
        }
        else
        {

            pmessage->type.msgToServer_type = AVCU_CDM_IPC_MSG_TO_SVR_SECURE_STOP_SERVICE;
            pmessage->payload.secureStopService.secureStopservicetype = servicetype;
            pmessage->payload.secureStopService.securestopstatus = securestopstatus;
            pmessage->payload.secureStopService.cdmDecrypterHandle = cdmDecrypterHandle;
            pmessage->payload.secureStopService.userData = (uint32_t *) userData;
            pmessage->payload.secureStopService.securestopCallback = securestopCallback;

            AVCU_CDM_IpcInitVarData(&pmessage->payload.secureStopService.vszMem, ipcMsgLen);

            switch ( servicetype )
            {

                case AVCU_CDM_API_SECURE_STOP_ServiceType_DRM_COMMIT_SECURE_STOP:
                case AVCU_CDM_API_SECURE_STOP_ServiceType_DRM_GET_SECURE_STOP:
                    if ( sessionID != NULL && sessionIDlength > 0 )
                    {
                        if( AVCU_CDM_API_STATUS_OK != AVCU_CDM_IpcStoreVarData( /* sessionIDBuff */
                                                                            sessionID,
                                                                            sessionIDlength,
                                                                            &pmessage->payload.secureStopService.sessionIDBuff,
                                                                            &pmessage->payload.secureStopService.vszMem) )
                        {
                            AVCU_CDM_DIAG_LOG_ERROR(("Failed to store secure stop ID in IPC"));
                        }
                        else if( AVCU_CDM_API_STATUS_OK != AVCU_CDM_IpcMarkClosedVarData(&pmessage->payload.secureStopService.vszMem) ) /* mark it closed / reset idxVarDataBuf buffer to be read from peer side */
                        {
                            AVCU_CDM_DIAG_LOG_ERROR(("Failed to close var len IPC data"));
                        }
                    }
                    else
                    {
                        AVCU_CDM_DIAG_LOG_ERROR(("Invalid sessionID or sessionIDlength"));
                    }
                    break;
                default:
                    break;
            }

            if(AVCU_CDM_API_STATUS_OK != AVCU_CDM_CLIENT_SendMsgToServerAsynch(pmessage, ipcMsgLen))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to send pmessage to the server"));
            }
            else
            {
                AVCU_CDM_DIAG_LOG_INFO(("Message sent to the server to update/get sercure stop ID"));
                status = AVCU_CDM_API_STATUS_OK; /* Async calls cannot return pass/fail from server */
            }

            AVCU_CDM_Client_Free(pmessage);
            pmessage = NULL;
        }
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS AVCU_CDM_API_SetCacheDirectory(AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                             SYSTEMLOCATOR_Handle cacheDirLocatorHandle)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_NOT_SUPPORTED;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_API_SetCacheDirectory");

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}
