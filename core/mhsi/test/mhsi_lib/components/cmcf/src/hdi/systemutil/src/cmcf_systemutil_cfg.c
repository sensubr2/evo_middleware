/*****************************************************************************
* Copyright (c) NDS Limited 2005
*
* P R O P R I E T A R Y  & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with NDS Limited.
* Use of this material without an express licence from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
* Project Name     : MH Core
* Task/Module Name : Common Middleware Components Framework.
* File Name        : cmcf_systemutil_thread.c
* Author           : SriLakshmiKanthi.S
* Originated       :
*
* Description      : Thread management(specific to HDI).
*
******************************************************************************/
/* ANSI includes */
#include <stdint.h>
#include <stdio.h>
#include "stdbool.h"

/* Intramodule includes */

#include "ucos.h"

/* Intermodule includes */
#include "system_common.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemutil_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"

/*===========================================================================*/
/**
 * \brief Initialize an object thread from a configuration file.
 *
 * \param[in] thread            New thread object.
 * \param[in] filename          Name of the configuration file.
 * \param[in] thread_name       Name of the thread to be initialized.
 *
 * \retval #SYSTEMUTIL_STATUS_OK successful.
 * \retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer.
 * \retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER invalid or incorrect configuration file.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMUTIL_THR_InitThreadParamFromConfigFile (
                        SYSTEMUTIL_THR_Thread_t* thread,
                        const char* filename,
                        const char* thread_name )
{
    SYSTEM_STATUS       status = SYSTEMUTIL_STATUS_FAILED;
    SYSTEMCONFIG_HANDLE cfg_file;
    char                tmp[128];
    uint32_t            prio;
    uint32_t            stacksize;

    do
    {
        if((NULL == thread) ||
           (NULL == filename) ||
           (NULL == thread_name))
        {
            status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;
            break;
        }

        status = SYSTEMCONFIG_OpenFile(filename, &cfg_file);
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            break;
        }

        /* Get stacksize from config file */
        snprintf(tmp, 127, "%s_STACKSIZE", thread_name);
        status = SYSTEMCONFIG_GetIntegerValue(cfg_file,
                                              CFG_SECTION_NAME,
                                              tmp,
                                              &stacksize);

        if ((SYSTEMCONFIG_STATUS_OK == status) &&
            (stacksize >= SYSTEMUTIL_THR_STACK_SIZE_DEFAULT))
        {
            thread->stacksize = stacksize;

        }
        else
        {
            /* Failed to read from config file or Given stack size is Invalid.
             * Set default stack size
             */
            thread->stacksize = SYSTEMUTIL_THR_STACK_SIZE_DEFAULT;
        }

        /* Get priority from config file */
        snprintf(tmp, 127, "%s_PRIO", thread_name);
        status = SYSTEMCONFIG_GetIntegerValue(cfg_file,
                                              CFG_SECTION_NAME,
                                              tmp,
                                              &prio);
        if ((SYSTEMCONFIG_STATUS_OK == status) &&
            (prio <= SYSTEMUTIL_THR_PRIORITY_MAX))
        {
            /* If user's priority is valid */
            thread->prio = prio;
            status = SYSTEMUTIL_STATUS_OK;
        }

        (void)SYSTEMCONFIG_CloseFile(cfg_file);

    }while(false);

    return (status);
}
