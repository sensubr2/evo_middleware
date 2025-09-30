/*
    Copyright (c) BSKYB Limited 2008

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    BSKYB Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with BSKYB Limited.
    Use of this material without an express licence from BSKYB Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/
/**
 * @mainpage PPPD - point to point protocol development
 *
 * pppd memman
 * This file API definations related to memman for pppd server and pppd client.
 *
 * @author Karim sayed
 * @version 1.0.0 Draft A
 * @date 22/07/2008
 *
 * @modification history
 * @author
 * @version
 * @date
 */

#include <string.h>
#include <ssm_api_componentrecord.h>
#include <pppd_messages.h>
#include <pppd_log.h>
#include <pppd_memman.h>
#include <pppd_messages.h>
#include <diag.h>
#include <diag_log.h>
#include <sysinit_api.h>
#include <systemconfig.h>
#include <systemconfig_common.h>
#include <memman_api.h>

static char PPPD_memoryPoolName[MEMMAN_API_MAX_POOL_NAME_LEN];
static uint32_t PPPD_memoryPoolSize =0;
static uint32_t PPPD_memoryPoolFlags = 0;

/******************************************************************************************/
/**  @brief PPPD_server_readconfigfile function
  *
  *  This function reads the pppd configuration file details
  *
  *  @return PPPD_STATUS_OK if successful 
  *  @return PPPD_STATUS_FAILURE if failure 
  */
/******************************************************************************************/
static SYSTEM_STATUS PPPD_server_readconfigfile(void)
{
	PPPD_LOG_FN_ENTRY((__FUNCTION__));
	SYSTEM_STATUS eStatus = PPPD_STATUS_FAILURE;
	SYSTEMCONFIG_HANDLE lconfigHandle;
	uint32_t lmemoryPoolNameLength = (uint32_t)MEMMAN_API_MAX_POOL_NAME_LEN;

	/* Read the config file */
	eStatus = SYSTEMCONFIG_OpenFile(PPPD_CONFIG_FILE_NAME, &lconfigHandle);
	if(eStatus != SYSTEMCONFIG_STATUS_OK) 
	{
		PPPD_LOG_ERROR(("Failed to open config file = %s \n", PPPD_CONFIG_FILE_NAME));
		return eStatus;
	}

	/* Get the name of PPPD memory pool */
	eStatus = SYSTEMCONFIG_GetStringValue(lconfigHandle,
			PPPD_MEMORY_POOL_SECTION_NAME,
			PPPD_SERVER_MEMORY_POOL_NAME,
			&lmemoryPoolNameLength, PPPD_memoryPoolName);
	if(eStatus == SYSTEMCONFIG_STATUS_OK) 
	{
		PPPD_LOG_INFO(("PPPD MEMORY POOL NAME : %s \n", PPPD_memoryPoolName));
		/* Get the size of PPPD memory pool */
		eStatus = SYSTEMCONFIG_GetIntegerValue(lconfigHandle,
				PPPD_MEMORY_POOL_SECTION_NAME,
				PPPD_SERVER_MEMORY_POOL_SIZE,
				&PPPD_memoryPoolSize);
		if(eStatus == SYSTEMCONFIG_STATUS_OK)
		{ 
			PPPD_LOG_INFO(("PPPD MEMORY POOL SIZE : %d \n", PPPD_memoryPoolSize));
			/* Get the flags of PPPD memory pool */
			eStatus = SYSTEMCONFIG_GetIntegerValue(lconfigHandle,
					PPPD_MEMORY_POOL_SECTION_NAME,
					PPPD_SERVER_MEMORY_POOL_FLAGS,
					&PPPD_memoryPoolFlags);
			if(eStatus != SYSTEMCONFIG_STATUS_OK)
			{
				PPPD_LOG_ERROR(("PPPD MEMORY POOL FLAGS failed"));
			}
			else
			{
				PPPD_LOG_INFO(("PPPD MEMORY POOL FLAGS : %d \n", PPPD_memoryPoolFlags));
			}
				
		}	
	}
	if(eStatus != SYSTEMCONFIG_STATUS_OK)
	{
		eStatus = PPPD_STATUS_FAILURE;
	}
	else
	{
		eStatus = PPPD_STATUS_OK;
	}
	/* Close the file PPPD_CONFIG_FILE_NAME */
	if(SYSTEMCONFIG_CloseFile(lconfigHandle) != SYSTEMCONFIG_STATUS_OK) 
	{
		PPPD_LOG_ERROR(("Failed to close PPPD config file %s \n", PPPD_CONFIG_FILE_NAME));
	}
	else
	{
		PPPD_LOG_INFO((" Success to close = %s \n", PPPD_CONFIG_FILE_NAME));
	}
		PPPD_LOG_FN_EXIT(eStatus);
		return eStatus;
}

/******************************************************************************************/
/**  @brief PPPD_server_memman_init function
  *
  *  This function does the initialisation of the memory pool system MEMMAN
  *
  *  @return PPPD_STATUS_OK if success
  *  @return PPPD_STATUS_FAILURE if failure
  */
/******************************************************************************************/
SYSTEM_STATUS PPPD_server_memman_init(void)
{
	/* Initialisation of the memory pool system MEMMAN */
	SYSTEM_STATUS lret = PPPD_STATUS_FAILURE;

	PPPD_LOG_FN_ENTRY((__FUNCTION__));

	lret = PPPD_server_readconfigfile();
	if(lret != PPPD_STATUS_OK) 
	{
		PPPD_LOG_ERROR(("PPPD_server_readconfigfile failed \n"));
		return lret;
	}
	PPPD_LOG_INFO((("PPPD_server_readconfigfile success \n")));
	lret = MEMMAN_API_Init();
	if(lret == MEMMAN_API_STATUS_OK)
	{
		lret = MEMMAN_API_MemoryPoolCreateP(
				&PPPD_SERVER_MemoryPool,
				PPPD_memoryPoolName,
				PPPD_memoryPoolFlags,
				NULL,
				PPPD_memoryPoolSize,
				MEMMAN_API_MEMORY_POOL_NO_CHUNK,
				(uint32_t)0UL);
		PPPD_LOG_INFO(("MEMMAN_API_MemoryPoolCreateP ::\
					name= %s size= %d flags= %d\n",PPPD_memoryPoolName,
					PPPD_memoryPoolSize,PPPD_memoryPoolFlags));

		if (lret == MEMMAN_API_STATUS_OK)
        	{
	        	PPPD_LOG_INFO(("MEMMAN_API_MemoryPoolCreateP success pool:: \
				name= %s size= %d flags= %d\n",
				PPPD_memoryPoolName, PPPD_memoryPoolSize,PPPD_memoryPoolFlags));
			lret = PPPD_STATUS_OK;
		}
		else
		{
			PPPD_LOG_ERROR(("MEMMAN_API_MemoryPoolCreateP failed \n"));
			if(MEMMAN_API_Term() != MEMMAN_API_STATUS_OK) 
			{
				PPPD_LOG_ERROR(("MEMMAN_API_Term failed \n"));
			}
			else 
			{
				PPPD_LOG_INFO(("MEMMAN_API_Term success \n"));
			}
			lret = PPPD_STATUS_FAILURE;
		}
	}
	else 
	{
		PPPD_LOG_ERROR(("MEMMAN_API_Init failed \n"));
	}
	return lret;
}


/******************************************************************************************/
/**  @brief PPPD_server_memman_term
  *
  *  This function does the Termination of the memory pool system MEMMAN
  *
  *  @return PPPD_STATUS_OK if success
  *  @return PPPD_STATUS_FAILURE if failure
  */
/******************************************************************************************/
SYSTEM_STATUS PPPD_server_memman_term(void)
{
	SYSTEM_STATUS lret;
	PPPD_LOG_FN_ENTRY((__FUNCTION__));

	/* Termination of the memory pool system MEMMAN */
	lret = MEMMAN_API_MemoryPoolDestroyP(PPPD_SERVER_MemoryPool);
	if(lret == MEMMAN_API_STATUS_OK) 
	{
		PPPD_LOG_INFO(("MEMMAN_API_MemoryPooldestroy success\n"));
	}
	else 
	{
		PPPD_LOG_ERROR(("MEMMAN_API_MemoryPooldestroy fails\n"));
	}

	if(MEMMAN_API_Term() != MEMMAN_API_STATUS_OK) 
	{
		PPPD_LOG_ERROR(("MEMMAN_API_Term failed \n"));
	}
	else 
	{
		PPPD_LOG_INFO(("MEMMAN_API_Term success \n"));
	}
	return PPPD_STATUS_OK;
}
