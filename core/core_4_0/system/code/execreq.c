/*****************************************************************************
*  Copyright (c) 1996-1999  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Generic
*  Task/Module Name    : SYSTEM
*  File Name           : execreq.c
*  Author              : Felix J
*  Originated          :
*
*  Description         : This file implements a generic set of functions that
*                        allow the caller to obtain an execution context from
*                        the requested task.
*
*
******************************************************************************/

/* General includes */
#include <string.h>
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apixdbg.h"

/* Intermodule includes */
#include "cmi_cmm.h"
#include "coredbg.h"
#include "execreq.h"

/* CAUTION - This function cannot be used within Alarm callbacks within RTC context,
             as it involves memory allocation, which inturn takes semaphores etc.
             which may delay the RTC. If it has to be used, then use it with no
             exec_func_params */
STATUS EXECCONTEXT_Request(UBYTE exec_context_id,
                           OS_EVENT *event_queue,
                           FUNC_TO_EXECUTE exec_func,
                           void *exec_func_params,
                           ULONG exec_func_params_size)
{
    STATUS status = NOT_OK;
    MEMORY_TAG p_tag_in = NULL;
    void *mem_ptr = NULL;

    PL_EXECUTION_CONTEXT_REQUEST pl_exec_context_request;

    EXECREQ_MSG((CORE_SEVERITY_NONE,
                 INS_FILE_LINE,
                 "EXECCONTEXT_Request",
                 "Entered "));


    if((NULL != exec_func_params) && (exec_func_params_size > 0))
    {
        if(OK == CMIMemoryRequest(&p_tag_in, NO_DISCARD, exec_func_params_size))
        {
            if(OK == CMIMemoryLock(p_tag_in, (void **)&mem_ptr))
            {
                memset(mem_ptr, 0, exec_func_params_size);

                memcpy(mem_ptr, exec_func_params, exec_func_params_size);

                CMIMemoryUnlock(p_tag_in);

                status = OK;
            }
            else
            {
                 EXECREQ_MSG((CORE_SEVERITY_CRITICAL,
                              INS_FILE_LINE,
                              "EXECCONTEXT_Request",
                              "ERROR !!! Memory Lock Failure Status = %d ", status));

                 CMIMemoryRelease(&p_tag_in);
            }
        }
        else
        {
            EXECREQ_MSG((CORE_SEVERITY_CRITICAL,
                         INS_FILE_LINE,
                         "EXECCONTEXT_Request",
                         "ERROR !!! Memory Allocation Failure Status = %d ", status));
        }
    }
    else
    {
       status = OK;
    }

    pl_exec_context_request.exec_func = exec_func;
    pl_exec_context_request.exec_func_params_cmm_tag = p_tag_in;

    if(OK == status)
    {
        status = OSQEasyPost((void *)&pl_exec_context_request,
                             sizeof(pl_exec_context_request),
                             event_queue,
                             OSGetTaskID(),
                             exec_context_id,
                             EV_EXECUTION_CONTEXT_REQUEST);
    }

    EXECREQ_MSG((CORE_SEVERITY_EXIT,
                 INS_FILE_LINE,
                 "EXECCONTEXT_Request",
                 "Return Status = %d ", status));

    return status;
}

