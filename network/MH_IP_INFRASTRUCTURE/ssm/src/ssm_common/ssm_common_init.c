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

    Description:    This file contains the functionality necessary to init the
                    ssm common subcomponent

    Change History

    Date        Author      Description
    07/04/06    N. Garbett  Added header to file
    03/05/06    Y. Pasquali Added the memory pool usage

*************************************************************************/


#include <stdint.h> /* definition of uint8_t, uint16_t, uint32_t... */
#include <string.h>
#include <pthread.h>
#include "ssm_CommonPrivateHeader.h"
//#include "sysinit_common.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "ssm_common.h"
#include "ssm_debug.h"
//#include "diag_log.h"

#ifdef SSM_MEMWATCH
#include "memwatch.h"
#include "memwatch_memman_fake.h"
#endif

/*madhu*/
//#include "ipc_diag.h"

#define DIAG_LOG_uiSegmentId_t unsigned int
#define DIAG_LOG_STATUS_SUCCESS 0x0U
#define false 0
#define true 1
#define DIAG_LOG_INVALID_SEGMENTID   (0x00BEDEADUL)


/* @brief defines the ssm common diag name */
#define SSM_COMMON_DIAG_NAME    "SSM_COMMON"

static pthread_mutex_t SSM_COMMON_Init_Mutex = (pthread_mutex_t)PTHREAD_MUTEX_INITIALIZER;


/** @brief Initialise diagnostics for the ssm common
  */
SYSTEM_STATUS SSM_COMMON_DiagInit(void)
{
    SYSTEM_STATUS  status = SSM_STATUS_OK;

    return status;
}


/** @brief Terminate diagnostics for the ssm common
  */

SYSTEM_STATUS SSM_COMMON_DiagTerm(void)
{
    SYSTEM_STATUS status = SSM_STATUS_OK;

    return status;
}


/** @brief This function returns an SSM pool name and its size
  * @param[out] name SSM pool name read from the config file (can be NULL)
  * @param[in] name_key Memory pool name key in config file
  * @param[in] size_key Memory pool size key in config file
  * @param[in] flags_key Memory pool flags key in config file
  * @param[in] maxNameLength maximum length for the SSM pool name
  * @param[out] size SSM pool size in byte
  * @param[out] flags Memory pool flags
  * @return SSM_API_STATUS_OK or SSM_STATUS_ERROR
  */
SYSTEM_STATUS SSM_ReadMemoryPoolConfiguration(const char *filename,
                                              char *name,
                                              const char* name_key,
                                              const char* size_key,
                                              const char* flags_key,
                                              uint32_t maxNameLength,
                                              uint32_t* size,
                                              uint32_t* flags)
{
    SYSTEM_STATUS       status = SSM_STATUS_OK;
    SYSTEMCONFIG_HANDLE fileHandle;
    bool                configFileOpened = false;
    char                poolName[SSM_MEMORY_POOL_MAX_POOL_NAME_LENGTH + 1U];
    uint32_t           poolNameLen = SSM_MEMORY_POOL_MAX_POOL_NAME_LENGTH;

    SSM_COMMON_DBG_FN_ENTRY("SSM_ReadMemoryPoolConfiguration");

    /* try to open the config file */
    if (SYSTEMCONFIG_OpenFile(filename, &fileHandle) != SYSTEMCONFIG_STATUS_OK)
    {
        SSM_COMMON_DBG_ERROR(("unable to open config file. %s",filename));
        status = SSM_STATUS_ERROR;
    }
    else
    {
        configFileOpened = true;
        SSM_COMMON_DBG_INFO(("config file opened!"));

        if (SYSTEMCONFIG_GetStringValue(fileHandle,
                                        SSM_MEMORY_POOL_SECTION_NAME,
                                        name_key,
                                        &poolNameLen,
                                        poolName)
                                        != SYSTEMCONFIG_STATUS_OK)
        {
            SSM_COMMON_DBG_ERROR(("unable to read the pool name from the config file."));
            status = SSM_STATUS_ERROR;
        }
        /* store the name in the returned string */
        else if ((name != NULL) && (maxNameLength > poolNameLen))
        {
            /* The 3rd parameter is supposed to be the max lengh of "name",
             * which is defined by the caller of this interface. Be careful it
             * CAN vary. */
            SSM_COMMON_StringCopy(name, poolName, (size_t)SSM_MEMORY_POOL_MAX_POOL_NAME_LENGTH);

            if (SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                             SSM_MEMORY_POOL_SECTION_NAME,
                                             size_key,
                                             size)
                                             != SYSTEMCONFIG_STATUS_OK)
            {
                SSM_COMMON_DBG_ERROR(("unable to read the pool size from the config file."));
                status = SSM_STATUS_ERROR;
            }
            else
            {
                SSM_COMMON_DBG_INFO(("Pool name: %s", poolName));
                SSM_COMMON_DBG_INFO(("Pool size: %lu", *size));

                if (SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                                 SSM_MEMORY_POOL_SECTION_NAME,
                                                 flags_key,
                                                 flags)
                                                 != SYSTEMCONFIG_STATUS_OK)
                {
                    SSM_COMMON_DBG_ERROR(("unable to read the pool flags from the config file."));
                    status = SSM_STATUS_ERROR;
                }
                else
                {
                    SSM_COMMON_DBG_INFO(("Pool flags: %lu", *flags));
                }
            }
        }
        else
        {
            SSM_COMMON_DBG_ERROR(("unable to return the pool name"));
            status = SSM_STATUS_ERROR;
        }
    }

    /* Close the file if succesfully opened */
    if (configFileOpened == true)
    {
        if (SYSTEMCONFIG_CloseFile(fileHandle) != SYSTEMCONFIG_STATUS_OK)
        {
            SSM_COMMON_DBG_ERROR(("unable to close config file"));
            status = SSM_STATUS_ERROR;
        }
    }

    SSM_COMMON_DBG_FN_EXIT(status);

    return status;
}


