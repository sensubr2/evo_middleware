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
*  File Name           : execreq.h
*  Author              : Felix J
*  Originated          :
*
*  Description         : File contains definitions of generic macro
*                        which allow the caller to do a context switch from the
*                        requested task.
*
*
******************************************************************************/
#ifndef EXEC_REQUEST_H
#define EXEC_REQUEST_H

/* FELIXJ - TODO - Need to verify that this event value is not
   used by any other task in CORE */
#define EV_EXECUTION_CONTEXT_REQUEST (0x1345234)

typedef STATUS (*FUNC_TO_EXECUTE)(void *exec_func_params);

typedef struct _pl_execution_context_request
{
    FUNC_TO_EXECUTE exec_func;
    MEMORY_TAG exec_func_params_cmm_tag;
}PL_EXECUTION_CONTEXT_REQUEST;

STATUS EXECCONTEXT_Request(UBYTE exec_context_id,
                           OS_EVENT *event_queue,
                           FUNC_TO_EXECUTE exec_func,
                           void *exec_func_params,
                           ULONG exec_func_params_size);



#define EXECCONTEXT_DELEGATE_HANDLER(msg_payload) \
        EV_EXECUTION_CONTEXT_REQUEST: \
        if(msg_payload != NULL) \
        { \
             void *exec_func_params_ptr = NULL; \
             if(((PL_EXECUTION_CONTEXT_REQUEST *)msg_payload)->exec_func_params_cmm_tag != NULL) \
             {\
                 if(OK == CMIMemoryLock(((PL_EXECUTION_CONTEXT_REQUEST *)msg_payload)->exec_func_params_cmm_tag, &exec_func_params_ptr)) \
                 { \
                      if(NULL != (((PL_EXECUTION_CONTEXT_REQUEST *)msg_payload)->exec_func)) \
                      { \
                           ((PL_EXECUTION_CONTEXT_REQUEST *)msg_payload)->exec_func(exec_func_params_ptr); \
                      } \
                     CMIMemoryUnlock(((PL_EXECUTION_CONTEXT_REQUEST *)msg_payload)->exec_func_params_cmm_tag); \
                 } \
                 \
                 CMIMemoryRelease(&(((PL_EXECUTION_CONTEXT_REQUEST *)msg_payload)->exec_func_params_cmm_tag)); \
             } \
             else if(NULL != (((PL_EXECUTION_CONTEXT_REQUEST *)msg_payload)->exec_func)) \
             { \
               ((PL_EXECUTION_CONTEXT_REQUEST *)msg_payload)->exec_func(exec_func_params_ptr); \
             } \
        }
#endif


