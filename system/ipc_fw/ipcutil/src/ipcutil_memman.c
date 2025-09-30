/*****************************************************************************
*  Copyright (c) 2006  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the licence that you have entered into with NDS Limited.
*  Use of this material without an express licence from NDS Limited
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name        :  NDS IPC Util memory manager
*  Task/Module Name    :
*  File Name           :  ipcutil_memman.c
*  Author              :
*  Originated          :
*
*  Description         :
*
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:     $$Date:   Jan 29 2012 16:26:10  $
*
******************************************************************************/

/*****************************************************************************
 Includes
 ****************************************************************************/
/* system include files */
#include "memman_api.h"

/* project include files */
#include "ipcutil_memman.h"
#include "systemconfig.h"
#include "systemutil_common.h"
#include "diag_log.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"

/*****************************************************************************
 Defines
 ****************************************************************************/
#define IPCUTIL_CONFIG_FILENAME                        (uint8_t *)"ipc.cfg"

/** Defines the maximum lenght for the pool name*/
#define IPCUTIL_MEMMAN_MAX_POOL_NAME_LENGTH             64U

/** Defines the name for the key of the pool name in the config file*/
#define IPCUTIL_MEMMAN_MEMORY_POOL_NAME_KEY             "POOL_NAME"

/** Defines the name for the key of the pool size in the config file*/
#define IPCUTIL_MEMMAN_MEMORY_POOL_SIZE_KEY             "POOL_SIZE"

/** Defines the name for the key of the pool chunk size in the config file*/
#define IPCUTIL_MEMMAN_MEMORY_POOL_CHUNK_SIZE_KEY       "POOL_CHUNK_SIZE"

/** Defines the name for the key of the pool creation flags in the config file*/
#define IPCUTIL_MEMMAN_MEMORY_POOL_FLAGS_KEY            "POOL_FLAGS"

/** @brief Defines the memory delta for each client in client memory pool */
#define MEMORY_DELTA_PER_BOOKING_CLIENT                 8u

/** Defines the memory delta for each server in client memory pool */
#define MEMORY_DELTA_PER_BOOKING_SERVER                 478u

/** Defines the default max num of bookings */
#define DEFAULT_MAX_NUM_OF_BOOKING                      1000u

/*****************************************************************************
 Structure and enums
 ****************************************************************************/
/* Contain the config params for a memory pool */
typedef struct IPCUTIL_MEMMAN_MEMORY_POOL_PARAMS_
{
    char    *pool_name;
    uint32_t initialSize;
    uint32_t chunkSize;
} IPCUTIL_MEMMAN_MEMORY_POOL_PARAMS;

/*****************************************************************************
 static Variables
 ****************************************************************************/
/* MHC memory pool variables */
static MEMMAN_API_MemoryPoolHandle* IPCUtilMemoryPoolHandler = NULL;

/*****************************************************************************
 static Function prototype
 ****************************************************************************/
static SYSTEM_STATUS ReadConfigFileMemoryParams(const char *configFileSectionName,
    const IPCUTIL_MEMMAN_MEMORY_POOL_PARAMS *pDefaultValues, IPCUTIL_MEMMAN_MEMORY_POOL_PARAMS *pActualValues);

/*****************************************************************************
 External Variables
 ****************************************************************************/
/** @brief DIAG_LOG segment handle */
extern DIAG_LOG_uiSegmentId_t g_IPCUTIL_segment;

/*****************************************************************************
 Function definition
 ****************************************************************************/
SYSTEM_STATUS IPCUtil_MEMMAN_InitMemoryPool(const char *configFileSectionName,
    char * defaultPoolName, uint32_t defaultPoolSize, uint32_t defaultChunkSize)
{
    static int ipcutil_memman_initialized = 0;
    SYSTEM_STATUS status = MEMMAN_API_STATUS_OK;
    IPCUTIL_MEMMAN_MEMORY_POOL_PARAMS defualtPoolParams;
    IPCUTIL_MEMMAN_MEMORY_POOL_PARAMS actualPoolParams;
    char  poolNameBuffer[IPCUTIL_MEMMAN_MAX_POOL_NAME_LENGTH + 1U];

    IPC_UTIL_DBG_DECLARE("IPCUtil_MEMMAN_InitMemoryPool\n");

    if (ipcutil_memman_initialized > 0)
    {
        IPC_UTIL_DBG_INFO(("ipcutil_memman_initialized=%d, pool already created, returning from func",
            ipcutil_memman_initialized));
        return MEMMAN_API_STATUS_OK;
    }
    ipcutil_memman_initialized++;

    /* initilize the actual param struct */
    actualPoolParams.pool_name      = poolNameBuffer;
    actualPoolParams.initialSize    = 0U;
    actualPoolParams.chunkSize      = 0U;

    /* Setting the default param struct */
    defualtPoolParams.pool_name     = defaultPoolName;
    defualtPoolParams.initialSize   = defaultPoolSize;
    defualtPoolParams.chunkSize     = defaultChunkSize;

    /* Read the Memory params from ipc config file*/

    status = ReadConfigFileMemoryParams(configFileSectionName, &defualtPoolParams,
        &actualPoolParams);

    /* create memory pool */
    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MEMMAN_API_MemoryPoolCreateP(&IPCUtilMemoryPoolHandler,
            actualPoolParams.pool_name, actualPoolParams.flags, /* flags, reserved for future use */
            NULL /* use the default memory space */, actualPoolParams.initialSize,
            actualPoolParams.chunkSize, MEMMAN_API_MEMORY_POOL_NO_LIMIT);
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
#if 0
        IPC_UTIL_DBG_INFO(
            ("Succefuly created memory pool [%s] flags: 0x%x, initialSize: %d, chunkSize: %d",
            actualPoolParams.pool_name, actualPoolParams.flags, actualPoolParams.initialSize,
            actualPoolParams.chunkSize));
#endif
    }
    else
    {
        IPC_UTIL_DBG_ERROR(("Fail create memory pool for %s\n", configFileSectionName));
    }

    return status;
}

/*===========================================================================*/
MEMMAN_API_MemoryPoolHandle *IPCUtil_MEMMAN_GetMemoryPoolHandle(void)
{
    IPC_UTIL_DBG_DECLARE("IPCUtil_MEMMAN_GetMemoryPoolHandle\n");

    if(IPCUtilMemoryPoolHandler == NULL)
    {
        IPC_UTIL_DBG_FATAL(("MHC memory pool was not created yet!!!!!"));
    }

    return IPCUtilMemoryPoolHandler;
}

/*===========================================================================*/
SYSTEM_STATUS IPCUtil_MEMMAN_TermMemoryPool(void)
{
    SYSTEM_STATUS status = MEMMAN_API_STATUS_OK;
    uint32_t poolTotalSize = 0u;
    uint32_t poolFreeSize = 0u;
#if 0 //Nitin Soni
    char poolName[MEMMAN_API_MAX_POOL_NAME_LEN];
#endif

    IPC_UTIL_DBG_DECLARE("IPCUtil_MEMMAN_TermMemoryPool");

#if 0 //Nitin Soni
    /* get pool name */
    if (MEMMAN_API_STATUS_OK != MEMMAN_API_MemoryPoolGetNameP(IPCUtilMemoryPoolHandler, poolName)){
        poolName[0]='\0';
    }
#endif

    poolTotalSize = MEMMAN_API_GetMemorySizeP(IPCUtilMemoryPoolHandler, MEMMAN_API_MemInfoPoolTotalSize);
    poolFreeSize = MEMMAN_API_GetMemorySizeP(IPCUtilMemoryPoolHandler, MEMMAN_API_MemInfoPoolFreeSize);

#if 0 //Nitin Soni
    /* print pool parameters */
    IPC_UTIL_DBG_INFO(("Before destroying pool[%s], total pool size=%u, free size=%u, max allocated size (memory usage peak)=%u",
        poolName, poolTotalSize, poolFreeSize,
        MEMMAN_API_GetMemorySizeP(IPCUtilMemoryPoolHandler, MEMMAN_API_MemInfoMaxAllocatedSize)));
#endif

    /* check if there are any memory leaks */
    if (poolTotalSize != poolFreeSize)
    {
        IPC_UTIL_DBG_ERROR(("there is a possible memory leak in this pool (there is still allocated memory)\n"));
    }

    /* destroy the pool */
    status = MEMMAN_API_MemoryPoolDestroyP(IPCUtilMemoryPoolHandler);

    return status;
}
/*---------------------------------------------------------------------------*/

void *IPCUtil_MEMMAN_AllocStaticP(uint32_t size)
{
    return MEMMAN_API_AllocStaticP(IPCUtilMemoryPoolHandler, size);
}


/*---------------------------------------------------------------------------*/
/* frees memory from vrm memman pool */
SYSTEM_STATUS IPCUtil_MEMMAN_FreeStaticP(void *ptr)
{
    return MEMMAN_API_FreeStaticP(IPCUtil_MEMMAN_GetMemoryPoolHandle(), ptr);
}

/*---------------------------------------------------------------------------*/
/*!<
  \Description: Read the Memory pool params form the config file (MHC_CONFIG_FILENAME).
  \Parameters:
    \- configFileSectionName:   pointer to source locator
    \- pDefaultValues:          The default parameters for config the memory pool.
    \- pActualValues:           Actucal parameters (taken from config file or default).
  \Returns: MHC_JOB_STATUS_OK if request is legal, other if no.
\*---------------------------------------------------------------------------*/
static SYSTEM_STATUS ReadConfigFileMemoryParams(const char *configFileSectionName,
    const IPCUTIL_MEMMAN_MEMORY_POOL_PARAMS *pDefaultValues, IPCUTIL_MEMMAN_MEMORY_POOL_PARAMS *pActualValues)
{
    SYSTEM_STATUS status = MEMMAN_API_STATUS_OK;
#if 0
    SYSTEM_STATUS fileStat = MEMMAN_API_STATUS_OK;
    SYSTEMCONFIG_HANDLE fileHandle;
    uint32_t poolNameLen = IPCUTIL_MEMMAN_MAX_POOL_NAME_LENGTH;
    uint32_t num_of_bookings_to_add = 0u;
#endif /* 0 */

    IPC_UTIL_DBG_DECLARE("IPCUtilMemman_ReadConfigFileMemoryParams");

    pActualValues->pool_name      = pDefaultValues->pool_name;
    pActualValues->initialSize    = pDefaultValues->initialSize;
    pActualValues->chunkSize      = pDefaultValues->chunkSize;

#if 0
   /* Open config file */
    fileStat = SYSTEMCONFIG_OpenFile(MHC_CONFIG_FILENAME, &fileHandle);

    if (!SYSTEM_STATUS_IS_OK(fileStat))
    {
        IPC_UTIL_DBG_WARN(("Unable to open file %s, %s",
            MHC_CONFIG_FILENAME, MHC_TYPE2STR_SystemStatus(fileStat)));
    }

    /* Get pool name */
    if (SYSTEM_STATUS_IS_OK(fileStat))
    {
        status = SYSTEMCONFIG_GetStringValue(fileHandle,  configFileSectionName,
            IPCUTIL_MEMMAN_MEMORY_POOL_NAME_KEY, &poolNameLen, pActualValues->pool_name);
    }

    if (!SYSTEM_STATUS_IS_OK(fileStat) || !SYSTEM_STATUS_IS_OK(status))
    {
        IPC_UTIL_DBG_WARN(("Unable read section: %s ,Key: %s, %s. Using Default",
            configFileSectionName, IPCUTIL_MEMMAN_MEMORY_POOL_NAME_KEY,
            MHC_TYPE2STR_SystemStatus(status)) );
        pActualValues->pool_name = pDefaultValues->pool_name;
        status = MEMMAN_API_STATUS_OK;

    }

    /* Get pool creation flags*/
    if (SYSTEM_STATUS_IS_OK(fileStat))
    {
        status = SYSTEMCONFIG_GetIntegerValue(fileHandle, configFileSectionName,
            IPCUTIL_MEMMAN_MEMORY_POOL_FLAGS_KEY, &pActualValues->flags);
    }

    if (!SYSTEM_STATUS_IS_OK(fileStat) || !SYSTEM_STATUS_IS_OK(status))
    {
        IPC_UTIL_DBG_WARN(("Unable read section: %s ,Key: %s, %s. Using Default",
            configFileSectionName, IPCUTIL_MEMMAN_MEMORY_POOL_FLAGS_KEY,
            MHC_TYPE2STR_SystemStatus(status)) );
        pActualValues->flags = pDefaultValues->flags;
        status = MEMMAN_API_STATUS_OK;
    }

    /* Get pool size*/
    if (SYSTEM_STATUS_IS_OK(fileStat))
    {
        status = SYSTEMCONFIG_GetIntegerValue(fileHandle, configFileSectionName,
            IPCUTIL_MEMMAN_MEMORY_POOL_SIZE_KEY, &pActualValues->initialSize);
    }

    if (!SYSTEM_STATUS_IS_OK(fileStat) || !SYSTEM_STATUS_IS_OK(status))
    {
        IPC_UTIL_DBG_WARN(("Unable read section: %s ,Key: %s, %s. Using Default",
            configFileSectionName, IPCUTIL_MEMMAN_MEMORY_POOL_SIZE_KEY,
            MHC_TYPE2STR_SystemStatus(status)) );
        pActualValues->initialSize = pDefaultValues->initialSize;
        status = MEMMAN_API_STATUS_OK;
    }

    /* Get pool chunk size*/
    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = SYSTEMCONFIG_GetIntegerValue(fileHandle, configFileSectionName,
            IPCUTIL_MEMMAN_MEMORY_POOL_CHUNK_SIZE_KEY,
            &pActualValues->chunkSize);
    }

    if (!SYSTEM_STATUS_IS_OK(fileStat) || !SYSTEM_STATUS_IS_OK(status))
    {
        IPC_UTIL_DBG_WARN(("Unable read section: %s ,Key: %s, %s. Using Default",
            configFileSectionName, IPCUTIL_MEMMAN_MEMORY_POOL_CHUNK_SIZE_KEY,
            MHC_TYPE2STR_SystemStatus(status)) );
        pActualValues->chunkSize = pDefaultValues->chunkSize;
        status = MEMMAN_API_STATUS_OK;
    }
    else
    {

        num_of_bookings_to_add = pActualValues->maxBookings - DEFAULT_MAX_NUM_OF_BOOKING;

        if ( num_of_bookings_to_add > 0u ){

			if (strcmp(configFileSectionName,"MHC_SERVER_MEMORY") == 0){
				pActualValues->initialSize += num_of_bookings_to_add * MEMORY_DELTA_PER_BOOKING_SERVER;
			}
			else if (strcmp(configFileSectionName,"MHC_CLIENT_MEMORY") == 0){
				pActualValues->initialSize += num_of_bookings_to_add * MEMORY_DELTA_PER_BOOKING_CLIENT;
			}
			else{
				IPC_UTIL_DBG_WARN(("error in section name"));
			}
		}
	}
	/* Close config file */
	if (SYSTEM_STATUS_IS_OK(fileStat))
	{
		fileStat = SYSTEMCONFIG_CloseFile(fileHandle);
	}

#endif

	return status;
}


