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
#include "asm_memman.h"
#include "asm_debug.h"
#include "asm_common_internal.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/** @brief Defines the name for the key of the pool name in the config file*/
#define ASM_MEMMAN_MEMORY_POOL_NAME_KEY			  "POOL_NAME"
/** @brief Defines the name for the key of the pool size in the config file*/
#define ASM_MEMMAN_MEMORY_POOL_SIZE_KEY			  "POOL_SIZE"
/** @brief Defines the name for the key of the pool chunk size in the config file*/
#define ASM_MEMMAN_MEMORY_POOL_CHUNK_SIZE_KEY	  "POOL_CHUNK_SIZE"
/** @brief Defines the name for the key of the pool creation flags in the config file*/
#define ASM_MEMMAN_MEMORY_POOL_FLAGS_KEY		  "POOL_FLAGS"

/* Contain the config params for a memory pool */
typedef struct ASM_MEMMAN_MEMORY_POOL_PARAMS_ {
	char  * pool_name;
	uint32_t flags;
	uint32_t initialSize;
	uint32_t chunkSize;
} ASM_MEMMAN_MEMORY_POOL_PARAMS;

ASM_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* ASM memory pool variables */
static MEMMAN_API_MemoryPoolHandle* AsmMemoryPoolHandle = NULL;
static int AsmMemmanInitCalls = 0;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static SYSTEM_STATUS AsmMemman_ReadConfigFileMemoryParams(const char *configFileSectionName,
														  const ASM_MEMMAN_MEMORY_POOL_PARAMS *pDefaultValues,
														  ASM_MEMMAN_MEMORY_POOL_PARAMS *pActualValues);



/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS ASM_MEMMAN_InitAsmMemoryPool(const char *configFileSectionName,
										   char * defaultPoolName,
										   uint32_t defaultPoolflags,
										   uint32_t defaultPoolSize,
										   uint32_t defaultChunkSize)
{
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
	ASM_MEMMAN_MEMORY_POOL_PARAMS defualtPoolParams;
	ASM_MEMMAN_MEMORY_POOL_PARAMS actualPoolParams;
	char  poolNameBuffer[MEMMAN_API_MAX_POOL_NAME_LEN + 1U];

	DIAG_DECLARE_FUNCTION("ASM_MEMMAN_InitAsmMemoryPool");
  ASM_LOG_FN_ENTRY();

	if (AsmMemmanInitCalls++ > 0) {
    ASM_LOG_LOW_REPORT_1("AsmMemmanInitCalls=%d, pool already created, returning from func", AsmMemmanInitCalls);
		return ASM_COMMON_STATUS_OK;
	}

	/* initilize the actual param struct */
	actualPoolParams.flags			= 0U;
	actualPoolParams.pool_name		= poolNameBuffer;
	actualPoolParams.initialSize	= 0U;
	actualPoolParams.chunkSize		= 0U;

	/* Setting the default param struct */
	defualtPoolParams.flags			= defaultPoolflags;
	defualtPoolParams.pool_name		= defaultPoolName;
	defualtPoolParams.initialSize	= defaultPoolSize;
	defualtPoolParams.chunkSize		= defaultChunkSize;

	/* Read the Memory params from asm config file*/
	stat = AsmMemman_ReadConfigFileMemoryParams(configFileSectionName,
												&defualtPoolParams,
												&actualPoolParams);

    /* create memory pool */
	if ( SYSTEM_STATUS_IS_OK(stat) )
	{
		stat = MEMMAN_API_MemoryPoolCreateP(&AsmMemoryPoolHandle,
			actualPoolParams.pool_name,
			actualPoolParams.flags, /* flags, reserved for future use */
			NULL, /* use the default memory space */
			actualPoolParams.initialSize,
			actualPoolParams.chunkSize,
			MEMMAN_API_MEMORY_POOL_NO_LIMIT);
	}
	
	if ( SYSTEM_STATUS_IS_OK(stat) )
	{
        ASM_LOG_HIGH_REPORT_4("Memory pool created,handle:[%p], name:[%s], size:[%d], stat:[0x%x]",
                                    AsmMemoryPoolHandle,
                                    actualPoolParams.pool_name,
                                    actualPoolParams.initialSize,
                                    stat);
	}
	else
	{
		ASM_LOG_ERROR_1("Fail to create memory pool for %s", configFileSectionName);
	}
  ASM_LOG_FN_EXIT(stat);
	return stat;
}

/*===========================================================================*/
MEMMAN_API_MemoryPoolHandle* ASM_MEMMAN_GetAsmMemoryPoolHandle()
{
	DIAG_DECLARE_FUNCTION("ASM_MEMMAN_GetAsmMemoryPoolHandle");
	if(AsmMemoryPoolHandle == NULL) 
	{ 
		ASM_LOG_FATAL_0("ASM memory pool was not created yet!");
	}

	return AsmMemoryPoolHandle;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MEMMAN_TermAsmMemoryPool()
{
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
	uint32_t poolTotalSize = 0u;
	uint32_t poolFreeSize = 0u;
	char poolName[MEMMAN_API_MAX_POOL_NAME_LEN];

	DIAG_DECLARE_FUNCTION("ASM_MEMMAN_TermAsmMemoryPool");
	ASM_LOG_FN_ENTRY();

	if (--AsmMemmanInitCalls > 0) 
	{
		ASM_LOG_LOW_REPORT_1("AsmMemmanInitCalls=%d, returning without destroying the pool", AsmMemmanInitCalls);
		return ASM_COMMON_STATUS_OK;
	}

	/* get pool name */
	if (!SYSTEM_STATUS_IS_OK(MEMMAN_API_MemoryPoolGetNameP(AsmMemoryPoolHandle, poolName))){
		poolName[0]='\0';
	}

	poolTotalSize = MEMMAN_API_GetMemorySizeP(AsmMemoryPoolHandle, MEMMAN_API_MemInfoPoolTotalSize);
	poolFreeSize = MEMMAN_API_GetMemorySizeP(AsmMemoryPoolHandle, MEMMAN_API_MemInfoPoolFreeSize);

	/* print pool parameters */
	ASM_LOG_LOW_REPORT_4("Before destroying pool[%s], total pool size=%u, free size=%u, max allocated size (memory usage peak)=%u",
		poolName, poolTotalSize, poolFreeSize,
		MEMMAN_API_GetMemorySizeP(AsmMemoryPoolHandle, MEMMAN_API_MemInfoMaxAllocatedSize));

	/* check if there are any memory leaks */
	if (poolTotalSize!=poolFreeSize){
        ASM_LOG_ERROR_0("there is a possible memory leak in this pool (there is still allocated memory)");
	}

	/* destroy the pool */
	stat = MEMMAN_API_MemoryPoolDestroyP(AsmMemoryPoolHandle);

  ASM_LOG_FN_EXIT(stat);
	return stat;
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS AsmMemman_ReadConfigFileMemoryParams(const char *configFileSectionName,
														  const ASM_MEMMAN_MEMORY_POOL_PARAMS *pDefaultValues,
														  ASM_MEMMAN_MEMORY_POOL_PARAMS *pActualValues)
/*!<
  \Description: Read the Memory pool params form the config file (ASM_CONFIG_FILENAME).
  \Parameters:
    \- configFileSectionName:	pointer to source locator
	\- pDefaultValues:			The default parameters for config the memory pool.
	\- pActualValues:			Actucal parameters (taken from config file or default).
  \Returns: ASM_JOB_STATUS_OK if request is legal, other if no.
\*---------------------------------------------------------------------------*/
{
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
	SYSTEM_STATUS fileStat = ASM_COMMON_STATUS_OK;
	SYSTEMCONFIG_HANDLE		fileHandle = SYSTEMCONFIG_HANDLE_INVALID;
	uint32_t	poolNameLen = MEMMAN_API_MAX_POOL_NAME_LEN;

	DIAG_DECLARE_FUNCTION("AsmMemman_ReadConfigFileMemoryParams");
  ASM_LOG_FN_ENTRY();

  /*TBD - should we call SYSTEMCONFIG_Init here ?*/
	/* Open config file */
	fileStat = SYSTEMCONFIG_OpenFile(ASM_CONFIG_FILENAME, &fileHandle);

	if (!SYSTEM_STATUS_IS_OK(fileStat))
	{
		ASM_LOG_WARNING_2("Unable to open file %s, 0x%x",	ASM_CONFIG_FILENAME, fileStat);
	}

	/* Get pool name */
	if (SYSTEM_STATUS_IS_OK(fileStat))
	{
		stat = SYSTEMCONFIG_GetStringValue(fileHandle, 
                                        configFileSectionName, 
                                        ASM_MEMMAN_MEMORY_POOL_NAME_KEY,
                                        &poolNameLen,
                                        pActualValues->pool_name);
	}

	if (!SYSTEM_STATUS_IS_OK(fileStat) || !SYSTEM_STATUS_IS_OK(stat))
	{
		ASM_LOG_WARNING_3("Unable read section: %s ,Key: %s, 0x%x. Using Default",
						configFileSectionName,
						ASM_MEMMAN_MEMORY_POOL_NAME_KEY,
						stat);
		pActualValues->pool_name = pDefaultValues->pool_name;
		stat = ASM_COMMON_STATUS_OK;

	}

	/* Get pool creation flags*/
	if (SYSTEM_STATUS_IS_OK(fileStat))
	{
		stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                        configFileSectionName, 
                                        ASM_MEMMAN_MEMORY_POOL_FLAGS_KEY,
                                        &pActualValues->flags);
	}

	if (!SYSTEM_STATUS_IS_OK(fileStat) || !SYSTEM_STATUS_IS_OK(stat))
	{
    ASM_LOG_WARNING_3("Unable read section: %s ,Key: %s, 0x%x. Using Default",
						configFileSectionName,
						ASM_MEMMAN_MEMORY_POOL_FLAGS_KEY,
						stat);
		pActualValues->flags = pDefaultValues->flags;
		stat = ASM_COMMON_STATUS_OK;
	}

	/* Get pool size*/
	if (SYSTEM_STATUS_IS_OK(fileStat))
	{
		stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                        configFileSectionName, 
                                        ASM_MEMMAN_MEMORY_POOL_SIZE_KEY,
                                        &pActualValues->initialSize);
	}

	if (!SYSTEM_STATUS_IS_OK(fileStat) || !SYSTEM_STATUS_IS_OK(stat))
	{
    ASM_LOG_WARNING_3("Unable read section: %s ,Key: %s, 0x%x. Using Default",
						configFileSectionName,
						ASM_MEMMAN_MEMORY_POOL_SIZE_KEY,
						stat);
		pActualValues->initialSize = pDefaultValues->initialSize;
		stat = ASM_COMMON_STATUS_OK;
	}

	/* Get pool chunk size*/
	if (SYSTEM_STATUS_IS_OK(fileStat)) 
	{
		stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                        configFileSectionName, 
                                        ASM_MEMMAN_MEMORY_POOL_CHUNK_SIZE_KEY,
                                        &pActualValues->chunkSize);
	}

	if (!SYSTEM_STATUS_IS_OK(fileStat) || !SYSTEM_STATUS_IS_OK(stat))
	{
    ASM_LOG_WARNING_3("Unable read section: %s ,Key: %s, 0x%x. Using Default",
						configFileSectionName,
						ASM_MEMMAN_MEMORY_POOL_CHUNK_SIZE_KEY,
						stat);
		pActualValues->chunkSize = pDefaultValues->chunkSize;
		stat = ASM_COMMON_STATUS_OK;
	}

	/* Close config file */
	if (SYSTEM_STATUS_IS_OK(fileStat))
	{
        (void)SYSTEMCONFIG_CloseFile(fileHandle);
	}
  
  ASM_LOG_FN_EXIT(stat);
	return stat;
}


/*---------------------------------------------------------------------------*/
/* frees memory from asm memman pool */
SYSTEM_STATUS ASM_MEMMAN_FreeStaticP(void *ptr)
{
	return MEMMAN_API_FreeStaticP(ASM_MEMMAN_GetAsmMemoryPoolHandle(), ptr);
}


