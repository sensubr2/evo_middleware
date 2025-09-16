/******************************************************************************
 *
 * msm_utl.c -- MSM utilities source file
 *
 * Copyright (C) 2007 NDS.  All rights reserved.
 *
 *
 ******************************************************************************/
#include <string.h>
#include <stdlib.h>

#include "memman_api.h"
#include "xdebug.h"
#include "msm_util.h"
#include "mfs_low.h"
#include "porting.h"
#include "msm_control_common.h"

#include "systemconfig.h"
#include "msm_deviceman_int.h" /* required for MSM_DEVICEMAN_MAX_LEGACY_PLAY_CONTEXTS */
#include "xi64_conversion.h"


XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MSM_UTIL_FILE_ID, "MSM_UTIL");

/******************************* DEFINITIONS **********************************/

/*
  The memory pool includes the MDI/Rasp high/msm dispather tasks, semaphores
  and MSM IPC allocations.
  meta_sup - stack 8000, queue 100, max msg size 24 -> total 10400
  meta_utl - max 17 semaphores -> total
  meta_rsp/meta_stb/rsph_cdi - stack 8000, queue 400, max msg size 48,
							   1 semaphore -> 27200
  msm_dispatcher - stack 8000, queue 50, max msg size 20, 1 semaphore,
				   IPC 10000, 100 spare -> total 15100
  -> total - ~59000

  for some reason an allocation of 59000 wasn't enough so we change it to the current size
  additional debug prints were added to investigate way it is happen.
  more investigation is required
 */
//#ifdef FUSION_MSM_MEMORY_POOL_SIZE
#define FUSION_MSM_MEMORYPOOL_SIZE			158 * 1024 /* FUSION_MSM_MEMORY_POOL_SIZE * 1024 */
//#endif

/* Defines the name for the configuration section in the config file */
#define MD_CONFIG_SECTION_MEMORY_POOL ("MSM_COMMON_POOL")

/* Defines the name for the key of the pool name in the config file */
#define MD_MEMMAN_MEMORY_POOL_NAME_KEY	     "POOL_NAME"

/* Defines the maximum lenght for the pool name */
#define MD_MEMMAN_MAX_POOL_NAME_LENGTH        64u

/** @brief Defines the name for the key of the pool creation flags in the config file*/
#define MD_MEMMAN_MEMORY_POOL_FLAGS_KEY	      "POOL_FLAGS"

#define	MD_MEMORY_POOL_DEFAULT_FLAGS  (0u)

/** @brief Defines the name for the key of the pool size in the config file*/
#define MD_MEMMAN_MEMORY_POOL_SIZE_KEY	     "POOL_SIZE"

/* for memman */
#define POOL_NAME					"MSM_COMMON_POOL"

#define MSM_CONFIG_SECTION_EXPORT_IMPORT_NFF "MSM_EXPORT_IMPORT_NFF"
#define MSM_MAX_MDI_IMPORT_SIZE "MAX_MDI_IMPORT_SIZE"

#define MSM_CONFIG_FILE_NAME "fusion_msm.cfg"

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

static bool fieldIsZero	(const uint8_t				   *pField,
						 uint32_t					fieldLength);


/*********************************** VARIABLES ********************************/

/* for memman */
static MEMMAN_API_MemoryPoolHandle *pMemPool;

/******************** GLOBAL FUNCTIONS ****************************************/

/*===========================================================================*/
SYSTEM_STATUS MSMUTL_Init(void)
{
	SYSTEM_STATUS       filestat;
    SYSTEM_STATUS       sysStatus = MSM_STATUS_OK;
    SYSTEMCONFIG_HANDLE fileHandle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t            flags                 = 0u;
	uint32_t			poolSize			  = 0u;
    uint32_t            poolNameLen           = MD_MEMMAN_MAX_POOL_NAME_LENGTH + 1U;
    char               *configFileSectionName = MD_CONFIG_SECTION_MEMORY_POOL;
    char                poolName[MD_MEMMAN_MAX_POOL_NAME_LENGTH + 1U] = {'\0',};
    uint32_t			i;
	XBOOL				cfg_file_opened       = XFALSE;

	XDEBUG_DEFINE_FUNC_INFO("MSMUTL_Init");



    XDEBUG_PRINT_0(XDEBUG_LEVEL_ERROR, "XDEBUG_PRINT_0 PRINT COMES FROM FUSIONWRAPPER");
    XDEBUG_ERR1_0("XDEBUG_ERR1_0 PRINT COMES FROM FUSIONWRAPPER");
    XDEBUG_ERR2_0("XDEBUG_ERR2_0 PRINT COMES FROM FUSIONWRAPPER");
    XDEBUG_WARN1_0("XDEBUG_WARN1_0 PRINT COMES FROM FUSIONWRAPPER");
    XDEBUG_WARN2_0("XDEBUG_WARN2_0 PRINT COMES FROM FUSIONWRAPPER");
    XDEBUG_TRACE1_0("XDEBUG_TRACE1_0 PRINT COMES FROM FUSIONWRAPPER");
    XDEBUG_TRACE2_0("XDEBUG_TRACE2_0 PRINT COMES FROM FUSIONWRAPPER");
    XDEBUG_TRACE3_0("XDEBUG_TRACE3_0 PRINT COMES FROM FUSIONWRAPPER");
	/*
	Try to extract pool parameters from config file.
	In case msm.cfg don't exists, we need to exit routine with an error
	In case msm.cfg exists, but pool parameters is missing, we will use the default parameters and continue normally.
	*/

	if(SYSTEM_STATUS_IS_OK(sysStatus))
	{
		/* Open config file */
		filestat = 	SYSTEMCONFIG_OpenFile(MSM_CONFIG_FILE_NAME, &fileHandle);

		if (!SYSTEM_STATUS_IS_OK(filestat))
		{
			XDEBUG_ERR1_1("Can't open MSM config file, filestat = 0x%x", filestat);
			sysStatus = MSM_STATUS_NOT_OK;
		}
		else
		{
			cfg_file_opened = XTRUE;
		}
	}
	/* Get pool name */
	if(SYSTEM_STATUS_IS_OK(sysStatus))
	{
		sysStatus = SYSTEMCONFIG_GetStringValue(fileHandle,
							   configFileSectionName,
							   MD_MEMMAN_MEMORY_POOL_NAME_KEY,
							   &poolNameLen,
							   poolName);

		if (!SYSTEM_STATUS_IS_OK(sysStatus))
		{
			XDEBUG_ERR1_2("Unable read section: %s ,Key: %s. Using Default",
					configFileSectionName,
					MD_MEMMAN_MEMORY_POOL_NAME_KEY);

			strncpy(poolName, (char*)POOL_NAME,sizeof(POOL_NAME));
			poolName[MD_MEMMAN_MAX_POOL_NAME_LENGTH] = '\0';
			sysStatus = MSM_STATUS_OK;
		}
	}

	/* Get pool creation flags*/
	if(SYSTEM_STATUS_IS_OK(sysStatus))
	{
		sysStatus = SYSTEMCONFIG_GetIntegerValue(fileHandle,
							configFileSectionName,
							MD_MEMMAN_MEMORY_POOL_FLAGS_KEY,
							&flags);

		if (!SYSTEM_STATUS_IS_OK(sysStatus))
		{
			XDEBUG_ERR1_2("Unable read section: %s ,Key: %s. Using Default",
					configFileSectionName,
					MD_MEMMAN_MEMORY_POOL_NAME_KEY);

			flags = 0U;
			sysStatus = MSM_STATUS_OK;
		}
	}

	/* Get pool size*/
	if(SYSTEM_STATUS_IS_OK(sysStatus))
	{
		sysStatus = SYSTEMCONFIG_GetIntegerValue(fileHandle,
							configFileSectionName,
							MD_MEMMAN_MEMORY_POOL_SIZE_KEY,
							&poolSize);

		if (!SYSTEM_STATUS_IS_OK(sysStatus))
		{
			XDEBUG_ERR1_2("Unable read section: %s ,Key: %s. Using Default",
					configFileSectionName,
					MD_MEMMAN_MEMORY_POOL_NAME_KEY);

			poolSize = FUSION_MSM_MEMORYPOOL_SIZE;
			sysStatus = MSM_STATUS_OK;
		}
	}

	/* Create the memory pool */
	if(SYSTEM_STATUS_IS_OK(sysStatus))
	{
		sysStatus = MEMMAN_API_MemoryPoolCreateP(
			&pMemPool,			      	     /* Mem pool handle */
			poolName,                        /* name of memory pool */
			flags,                           /* flags (reserved for future use) */
			NULL,                    	     /* Let MemMan decide address */
			poolSize,                /* chunk size is given size */
			MEMMAN_API_MEMORY_POOL_NO_CHUNK, /* no need to grow */
			0U);		                         /* given size is max size */
		if (!SYSTEM_STATUS_IS_OK(sysStatus))
		{
			XDEBUG_ERR1_2("failed to create the MSM memory pool, poolSize = %u, sysStatus = 0x%x", poolSize, sysStatus);
			sysStatus = MSM_STATUS_NOT_OK;
		}
	}

	/* Close the CFG file if was opened, if there is an error - ignore it as we don't want to fail the init becuase of it */
	if (cfg_file_opened == XTRUE)
	{
		filestat = 	SYSTEMCONFIG_CloseFile(fileHandle);
		if (!SYSTEM_STATUS_IS_OK(filestat))
		{
			/* Keep misra happy */
			XDEBUG_WARN1_1("failed to close the MSM CFG file - but ignore this error, filestat = 0x%x", filestat);
		}
	}

	return(sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MSMUTL_Term(void)
{
    SYSTEM_STATUS sysStatus = MSM_SP_STATUS_OK;
	XDEBUG_DEFINE_FUNC_INFO("MSMUTL_Term");


    XDEBUG_TRACE1_0("called");

    return sysStatus;
}

/*===========================================================================*/
SYSTEM_STATUS MSMUTL_memAlloc	(uint32_t	size,
								 void	  **ppBuffer)
{
	SYSTEM_STATUS	sysStatus;
	void		   *item;

	XDEBUG_DEFINE_FUNC_INFO("memAlloc");

	XDEBUG_TRACE1_1("request to allocate <%u>", size);

	item = MEMMAN_API_AllocStaticP (pMemPool, size);

	*ppBuffer = item;

	if (item == NULL)
	{
		sysStatus = MSM_STATUS_NOT_OK;
		XDEBUG_ERR1_1("Failed to allocate memory of size %u!", size);
	}
	else
	{
		sysStatus = MSM_STATUS_OK;
	}

	return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MSMUTL_memFree(void	 **ppBuffer)
{
	SYSTEM_STATUS	sysStatus;
	void		   *item;

	XDEBUG_DEFINE_FUNC_INFO("memFree");

	item = *ppBuffer;

	sysStatus = MEMMAN_API_FreeStaticP(pMemPool, item);

	if (!SYSTEM_STATUS_IS_OK(sysStatus))
	{
		sysStatus = MSM_STATUS_NOT_OK;
		XDEBUG_ERR1_0("Failed to release memory");
	}
	else
	{
		sysStatus = MSM_STATUS_OK;
		*ppBuffer = NULL;
	}

	return(sysStatus);
}


/*===========================================================================*/
SYSTEM_STATUS MSMUTL_GetShrecIdByShrecLocator (SYSTEMLOCATOR_Handle      shrecLocator,
                                             uint32_t   				  *pShrecId)
{
#if defined(MSM_DEBUG) || defined(ENABLE_MILESTONE_RELEASE_DBG)
    SYSTEM_STATUS       sysStatus = MSM_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MSMUTL_GetShrecIdByShrecLocator");
    XDEBUG_TRACE2_1(" is starting for shrecLoc=%u", shrecLocator);

    if (SYSTEMLOCATOR_GetIntegerProperty(shrecLocator,
        SYSTEMLOCATOR_PROPID_I_ITEM_ID,
        (uint32_t *)pShrecId) != SYSTEMLOCATOR_STATUS_OK)
    {
        sysStatus = MSM_STATUS_OK;
        XDEBUG_ERR2_1("SYSTEMLOCATOR_GetIntegerProperty failed for shrec locator %u",
            shrecLocator);
    }
    else
    {
        XDEBUG_TRACE2_2("SYSTEMLOCATOR_GetIntegerProperty returned shrecId=%#x for shrec locator %#x",
            *pShrecId, shrecLocator);
    }

    return sysStatus;
#else
	*pShrecId = 0U;
	return MSM_STATUS_OK;
#endif
}

SYSTEM_STATUS MSMUTL_GetShrecIdAndVfileIdByVfileLocator(SYSTEMLOCATOR_Handle      vfileLocator,
                                                	  uint32_t    			   *pShrecId,
                                                	  uint32_t    			   *pVfileId)
{
#if defined(MSM_DEBUG) || defined(ENABLE_MILESTONE_RELEASE_DBG)
    SYSTEM_STATUS       sysStatus = MSM_STATUS_OK;
    MFS_LOW_FILE_NAME   vfileName;
    char                idStr[MFS_LOW_MAX_FILE_NAME];
    XBOOL               bFoundShrecPrefix = XFALSE;
	XBOOL				bFoundVfilePrefix = XFALSE;
    unsigned int        vfileNameLen;
    unsigned int        i;

    XDEBUG_DEFINE_FUNC_INFO("MSMUTL_GetShrecIdAndVfileIdByVfileLocator");
    XDEBUG_TRACE1_1(" Starts for vfileLoc=%u", vfileLocator);

    if (SYSTEMLOCATOR_GetStringProperty(vfileLocator,
        SYSTEMLOCATOR_PROPID_S_VIRTUAL_FILE,
        MFS_LOW_MAX_FILE_NAME,
        (uint8_t *)vfileName) != SYSTEMLOCATOR_STATUS_OK)
    {
        sysStatus = MSM_STATUS_NOT_OK;
        XDEBUG_ERR2_1("SYSTEMLOCATOR_GetStringProperty failed for vfile locator %u",
            vfileLocator);
    }
    else
    {
        XDEBUG_TRACE1_2("SYSTEMLOCATOR_GetStringProperty returned vfileName = %s for vfile locator %u",
            vfileName,
            vfileLocator);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        vfileNameLen = strlen((const char*)vfileName);
        i = 0U;

        while((i < vfileNameLen) && (bFoundVfilePrefix == XFALSE))
        {
            /* Looking for the shrec prefix which is just before the shrecID. */
            if (strncmp((const char *)(vfileName+i), (const char*)"v" , 1U) == 0)
            {
                bFoundVfilePrefix = XTRUE;
            }
            else
            {
                i++;
            }
        }

        /* immediatly after the shrec prefix, there is the shrec id. */
        if(bFoundVfilePrefix == XTRUE)
        {
            i++;
            strncpy(idStr, (const char*)(vfileName+i), (vfileNameLen-i) );
            idStr[vfileNameLen-i] = '\0';

            *pVfileId = (uint32_t)atoi(idStr);
        }
        else
        {
            XDEBUG_ERR2_1(" failed to find the shrec id, invalid vfile name %s",
                vfileName);

            sysStatus = MSM_STATUS_NOT_OK;
        }

		/* in case shrec prefix has found, search for vfile prefix. */
		if(bFoundVfilePrefix == XTRUE)
		{
			memset((void*)idStr, 0, MFS_LOW_MAX_FILE_NAME);

	        while((i < vfileNameLen) && (bFoundShrecPrefix == XFALSE))
	        {
	            /* Looking for the vfile prefix which is just before the shrecID. */
	            if (strncmp((const char *)(vfileName+i), (const char*)"s" , 1U) == 0)
	            {
	                bFoundShrecPrefix = XTRUE;
	            }
	            else
	            {
	                i++;
	            }
	        }

			/* immediatly after the shrec prefix, there is the shrec id. */
			if(bFoundShrecPrefix == XTRUE)
			{
				i++;
				strncpy(idStr, (const char*)(vfileName+i), (vfileNameLen-i) );

				*pShrecId = (uint32_t)atoi(idStr);
			}
			else
			{
				XDEBUG_ERR2_1(" failed to find the vfile id, invalid vfile name %s",
					vfileName);

				sysStatus = MSM_STATUS_NOT_OK;
			}
		}
    }

    return sysStatus;
#else
	*pShrecId = 0U;
	*pVfileId = 0U;
	return MSM_STATUS_OK;
#endif
}

/******************************************************************************
 *
 * fieldIsZero -- check whether field contains all zeros
 *
 * This function is called to determine whether or not all the bytes in a field
 * are zero.
 *
 * INPUTS
 *		pField					-> field to check
 *		fieldLength				number of bytes in the field
 *
 * OUTPUTS
 *		returns				True if the bytes are all zero,
 *							False if not
 *
 ******************************************************************************/

static bool fieldIsZero	(const uint8_t				   *pField,
						 uint32_t					fieldLength)
{
	bool	isAllZero = true;


	while (   (fieldLength-- > 0U)
		   && (isAllZero == true))
	{
		if (*(pField++) != (uint8_t)'\0')
		{
			isAllZero = false;
		}
	}

	return(isAllZero);
}

int XI64_to_xint64_t(const XI64 *p_xi64, xint64_t *p_xint64_t)
{
    XLONG       high_val_64;
    XULONG      low_val_64;
    int32_t     high;
    uint32_t    low;

    if (p_xi64 == NULL || p_xint64_t == NULL)
    {
        return -1;
    }

    XI64GetLong(p_xi64, &high_val_64, &low_val_64);
    high    = (int32_t)high_val_64;
    low     = (uint32_t)low_val_64;

    *p_xint64_t = i32_to_xint64_t(high, low);
    return 0;
}

int xint64_t_to_XI64(const xint64_t *p_xint64_t, XI64 *p_xi64)
{
    XLONG       high_val_64;
    XULONG      low_val_64;
    int32_t     high;
    uint32_t    low;

    if (p_xint64_t == NULL || p_xi64 == NULL)
    {
        return -1;
    }

    high = xint64_t_high(p_xint64_t);
    low = xint64_t_low(p_xint64_t);

    high_val_64 = (XLONG)high;
    low_val_64  = (XULONG)low;

    XI64SetLong(p_xi64, high_val_64, low_val_64);
    return 0;
}

char*   xint64_tToChar(const xint64_t *p_xint64_t, XINT64_T_STR xint64_t_str)
{
    int32_t     high;
    uint32_t    low;

    if(p_xint64_t)
    {
        high = xint64_t_high(p_xint64_t);
        low = xint64_t_low(p_xint64_t);
        sprintf(xint64_t_str,"(%ld, %lu)", (long int)high, (unsigned long int)low);
    }
    else
    {
        strcpy(xint64_t_str, "00");
    }
    return (xint64_t_str);
}

