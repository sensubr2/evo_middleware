/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "systemconfig.h"

/* project include files */
#include "atm_memman.h"
#include "atm_debug.h"
#include "atm_common.h"
#include "atm_wrapper.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/** @brief Defines the maximum lenght for the pool name*/
#define ATM_MEMMAN_MAX_POOL_NAME_LENGTH            64U
/** @brief Defines the name for the key of the pool name in the config file*/
#define ATM_MEMMAN_MEMORY_POOL_NAME_KEY			  "POOL_NAME"
/** @brief Defines the name for the key of the pool size in the config file*/
#define ATM_MEMMAN_MEMORY_POOL_SIZE_KEY			  "POOL_SIZE"
/** @brief Defines the name for the key of the pool chunk size in the config file*/
#define ATM_MEMMAN_MEMORY_POOL_CHUNK_SIZE_KEY	  "POOL_CHUNK_SIZE"
/** @brief Defines the name for the key of the pool creation flags in the config file*/
#define ATM_MEMMAN_MEMORY_POOL_FLAGS_KEY		  "POOL_FLAGS"

/* Contain the config params for a memory pool */
typedef struct ATM_MEMMAN_MEMORY_POOL_PARAMS_ {
	char  * pool_name;
	uint32_t flags;
	uint32_t initialSize;
	uint32_t chunkSize;
} ATM_MEMMAN_MEMORY_POOL_PARAMS;

ATM_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* ATM memory pool variables */
static MEMMAN_API_MemoryPoolHandle* AtmMemoryPoolHandle = NULL;
static int AtmMemmanInitCalls = 0;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static SYSTEM_STATUS AtmMemman_ReadConfigFileMemoryParams(const char *configFileSectionName,
														  const ATM_MEMMAN_MEMORY_POOL_PARAMS *pDefaultValues,
														  ATM_MEMMAN_MEMORY_POOL_PARAMS *pActualValues);



/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS ATM_MEMMAN_InitAtmMemoryPool(const char *configFileSectionName,
										   char * defaultPoolName,
										   uint32_t defaultPoolflags,
										   uint32_t defaultPoolSize,
										   uint32_t defaultChunkSize)
{
	SYSTEM_STATUS stat = ATM_STATUS_OK;
	ATM_MEMMAN_MEMORY_POOL_PARAMS defaultPoolParams;
	ATM_MEMMAN_MEMORY_POOL_PARAMS actualPoolParams;
	char  poolNameBuffer[ATM_MEMMAN_MAX_POOL_NAME_LENGTH + 1U];

	DIAG_DECLARE_FUNCTION("ATM_MEMMAN_InitAtmMemoryPool");
    ATM_LOG_FN_ENTRY();

	if (AtmMemmanInitCalls++ > 0) {
    ATM_LOG_LOW_REPORT_1("AtmMemmanInitCalls=%d, pool already created, returning from func", AtmMemmanInitCalls);
		return ATM_STATUS_OK;
	}

	/* initialize the actual param struct */
	actualPoolParams.flags			= 0U;
	actualPoolParams.pool_name		= poolNameBuffer;
	actualPoolParams.initialSize	= 0U;
	actualPoolParams.chunkSize		= 0U;

	/* Setting the default param struct */
	defaultPoolParams.flags			= defaultPoolflags;
	defaultPoolParams.pool_name		= defaultPoolName;
	defaultPoolParams.initialSize	= defaultPoolSize;
	defaultPoolParams.chunkSize		= defaultChunkSize;

	/* Read the Memory params from atm config file*/
	stat = AtmMemman_ReadConfigFileMemoryParams(configFileSectionName,
												&defaultPoolParams,
												&actualPoolParams);

    /* create memory pool */
	if ( SYSTEM_STATUS_IS_OK(stat) )
	{
		stat = MEMMAN_API_MemoryPoolCreateP(&AtmMemoryPoolHandle,
			actualPoolParams.pool_name,
			actualPoolParams.flags, /* flags, reserved for future use */
			NULL, /* use the default memory space */
			actualPoolParams.initialSize,
			actualPoolParams.chunkSize,
			MEMMAN_API_MEMORY_POOL_NO_LIMIT);
	}
	
	if ( SYSTEM_STATUS_IS_OK(stat) )
	{
        ATM_LOG_HIGH_REPORT_4("Memory pool created,handle:[%p], name:[%s], size:[%d], stat:[0x%x]",
                                    AtmMemoryPoolHandle,
                                    actualPoolParams.pool_name,
                                    actualPoolParams.initialSize,
                                    stat);
	}
	else
	{
		ATM_LOG_ERROR_1("Fail to create memory pool for %s", configFileSectionName);
	}
    ATM_LOG_FN_EXIT(stat);
    return stat;
}

/*===========================================================================*/
MEMMAN_API_MemoryPoolHandle* ATM_MEMMAN_GetAtmMemoryPoolHandle(void)
{
	DIAG_DECLARE_FUNCTION("ATM_MEMMAN_GetAtmMemoryPoolHandle");
	if(AtmMemoryPoolHandle == NULL) 
    { 
        ATM_LOG_FATAL_0("ATM memory pool was not created yet!");
	}

	return AtmMemoryPoolHandle;
}

/*===========================================================================*/
SYSTEM_STATUS ATM_MEMMAN_TermAtmMemoryPool(void)
{
	SYSTEM_STATUS stat = ATM_STATUS_OK;
	uint32_t poolTotalSize = 0u;
	uint32_t poolFreeSize = 0u;
	char poolName[MEMMAN_API_MAX_POOL_NAME_LEN];

	DIAG_DECLARE_FUNCTION("ATM_MEMMAN_TermAtmMemoryPool");
    ATM_LOG_FN_ENTRY();

	if (--AtmMemmanInitCalls > 0) 
    {
        ATM_LOG_LOW_REPORT_1("AtmMemmanInitCalls=%d, returning without destroying the pool", AtmMemmanInitCalls);
	    return ATM_STATUS_OK;
	}

	/* get pool name */
	if (!SYSTEM_STATUS_IS_OK(MEMMAN_API_MemoryPoolGetNameP(AtmMemoryPoolHandle, poolName))){
		poolName[0]='\0';
	}

	poolTotalSize = MEMMAN_API_GetMemorySizeP(AtmMemoryPoolHandle, MEMMAN_API_MemInfoPoolTotalSize);
	poolFreeSize  = MEMMAN_API_GetMemorySizeP(AtmMemoryPoolHandle, MEMMAN_API_MemInfoPoolFreeSize);

	/* print pool parameters */
	ATM_LOG_LOW_REPORT_4("Before destroying pool[%s], total pool size=%u, free size=%u, max allocated size (memory usage peak)=%u",
		poolName, poolTotalSize, poolFreeSize,
		MEMMAN_API_GetMemorySizeP(AtmMemoryPoolHandle, MEMMAN_API_MemInfoMaxAllocatedSize));

	/* check if there are any memory leaks */
	if (poolTotalSize!=poolFreeSize){
        ATM_LOG_ERROR_0("there is a possible memory leak in this pool (there is still allocated memory)");
	}

	/* destroy the pool */
	stat = MEMMAN_API_MemoryPoolDestroyP(AtmMemoryPoolHandle);

  ATM_LOG_FN_EXIT(stat);
	return stat;
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS AtmMemman_ReadConfigFileMemoryParams(const char *configFileSectionName,
														  const ATM_MEMMAN_MEMORY_POOL_PARAMS *pDefaultValues,
														  ATM_MEMMAN_MEMORY_POOL_PARAMS *pActualValues)
/*!<
  \Description: Read the Memory pool params form the config file (ATM_CONFIG_FILE_NAME).
  \Parameters:
    \- configFileSectionName:	pointer to source locator
	\- pDefaultValues:			The default parameters for config the memory pool.
	\- pActualValues:			Actucal parameters (taken from config file or default).
  \Returns: ATM_JOB_STATUS_OK if request is legal, other if no.
\*---------------------------------------------------------------------------*/
{
	SYSTEM_STATUS stat = ATM_STATUS_OK;
	SYSTEM_STATUS fileStat = ATM_STATUS_OK;
	SYSTEMCONFIG_HANDLE		fileHandle = SYSTEMCONFIG_HANDLE_INVALID;
	uint32_t	poolNameLen = ATM_MEMMAN_MAX_POOL_NAME_LENGTH;

	DIAG_DECLARE_FUNCTION("AtmMemman_ReadConfigFileMemoryParams");
    ATM_LOG_FN_ENTRY();

  /*TBD - should we call SYSTEMCONFIG_Init here ?*/
	/* Open config file */
	fileStat = SYSTEMCONFIG_OpenFile(ATM_CONFIG_FILE_NAME, &fileHandle);

	if (!SYSTEM_STATUS_IS_OK(fileStat))
	{
		ATM_LOG_WARNING_2("Unable to open file %s, 0x%x",	ATM_CONFIG_FILE_NAME, fileStat);
	}

	/* Get pool name */
	if (SYSTEM_STATUS_IS_OK(fileStat))
	{
		stat = SYSTEMCONFIG_GetStringValue(fileHandle, 
                                        configFileSectionName, 
                                        ATM_MEMMAN_MEMORY_POOL_NAME_KEY,
                                        &poolNameLen,
                                        pActualValues->pool_name);
	}

	if (!SYSTEM_STATUS_IS_OK(fileStat) || !SYSTEM_STATUS_IS_OK(stat))
	{
		ATM_LOG_WARNING_3("Unable read section: %s ,Key: %s, 0x%x. Using Default",
						configFileSectionName,
						ATM_MEMMAN_MEMORY_POOL_NAME_KEY,
						stat);
		pActualValues->pool_name = pDefaultValues->pool_name;
		stat = ATM_STATUS_OK;

	}

	/* Get pool creation flags*/
	if (SYSTEM_STATUS_IS_OK(fileStat))
	{
		stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                        configFileSectionName, 
                                        ATM_MEMMAN_MEMORY_POOL_FLAGS_KEY,
                                        &pActualValues->flags);
	}

	if (!SYSTEM_STATUS_IS_OK(fileStat) || !SYSTEM_STATUS_IS_OK(stat))
	{
    ATM_LOG_WARNING_3("Unable read section: %s ,Key: %s, 0x%x. Using Default",
						configFileSectionName,
						ATM_MEMMAN_MEMORY_POOL_FLAGS_KEY,
						stat);
		pActualValues->flags = pDefaultValues->flags;
		stat = ATM_STATUS_OK;
	}

	/* Get pool size*/
	if (SYSTEM_STATUS_IS_OK(fileStat))
	{
		stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                        configFileSectionName, 
                                        ATM_MEMMAN_MEMORY_POOL_SIZE_KEY,
                                        &pActualValues->initialSize);
	}

	if (!SYSTEM_STATUS_IS_OK(fileStat) || !SYSTEM_STATUS_IS_OK(stat))
	{
    ATM_LOG_WARNING_3("Unable read section: %s ,Key: %s, 0x%x. Using Default",
						configFileSectionName,
						ATM_MEMMAN_MEMORY_POOL_SIZE_KEY,
						stat);
		pActualValues->initialSize = pDefaultValues->initialSize;
		stat = ATM_STATUS_OK;
	}

	/* Get pool chunk size*/
	if (SYSTEM_STATUS_IS_OK(stat))
	{
		stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                        configFileSectionName, 
                                        ATM_MEMMAN_MEMORY_POOL_CHUNK_SIZE_KEY,
                                        &pActualValues->chunkSize);
	}

	if (!SYSTEM_STATUS_IS_OK(fileStat) || !SYSTEM_STATUS_IS_OK(stat))
	{
    ATM_LOG_WARNING_3("Unable read section: %s ,Key: %s, 0x%x. Using Default",
						configFileSectionName,
						ATM_MEMMAN_MEMORY_POOL_CHUNK_SIZE_KEY,
						stat);
		pActualValues->chunkSize = pDefaultValues->chunkSize;
		stat = ATM_STATUS_OK;
	}

	/* Close config file */
	if (SYSTEM_STATUS_IS_OK(fileStat))
	{
		(void)SYSTEMCONFIG_CloseFile(fileHandle);
	}
  
	return stat;
}


/*---------------------------------------------------------------------------*/
/* frees memory from atm memman pool */
SYSTEM_STATUS ATM_MEMMAN_FreeStaticP(void *ptr)
{
	return MEMMAN_API_FreeStaticP(ATM_MEMMAN_GetAtmMemoryPoolHandle(), ptr);
}


