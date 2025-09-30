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
* Description      : Thread management(specific to CDI).
*                    Wrapper apis to posix calls.
******************************************************************************/
/* ANSI includes */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "stdbool.h"

/* Intramodule includes */

#include "ucos.h"
/*lint -e652 -e10 -e49 -e101 -e601 -e19 -e129 -e132 */
#include <pthread.h>
#include "ucos_ii.h"
/*lint +e652 +e10 +e49 +e101 +e601 +e19 +e129 +e132 */

/* Intermodule includes */
#include "system_common.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemutil_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"

#define DEFAULT_PROCESS_NAME "<unknown>"
#define DEFAULT_PROCESS_NAME_LEN strlen(DEFAULT_PROCESS_NAME)
static char g_pname[SYSTEMUTIL_THR_MAX_PROCESS_NAME_LEN];
static uint32_t g_pname_len;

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

/*===========================================================================*/
/**
 * \brief Set thread creation priority. Must be called _before_ creation.
 *
 * \param[in]  thread         Initialized thread object.
 * \param[in]  priority         Value in the range [ 0 ; 255 ] included.
 *
 * \retval #SYSTEMUTIL_STATUS_OK successful.
 * \retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer.
 * \retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER invalid priority.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMUTIL_THR_SetPriority(
                        SYSTEMUTIL_THR_Thread_t* thread,
                        uint32_t priority)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;

    if (NULL == thread)
    {
        status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }
    else if (priority > SYSTEMUTIL_THR_PRIORITY_MAX)
    {
        status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }
    else
    {
        thread->prio = priority;
    }

    return (status);
}


/*===========================================================================*/
/**
 * \brief Set thread creation stack. Must be called _before_ creation. This function has no effect if thread is detached.
 *
 * \param[in]  thread           Initialized thread object.
 * \param[in]  stacksize        Stack size in bytes.
 * \param[in]  stackaddr        Stack address (lowest addressable byte). This address shall be aligned on 8 bytes.
 *
 * \retval #SYSTEMUTIL_STATUS_OK successful.
 * \retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMUTIL_THR_SetStack(
                            SYSTEMUTIL_THR_Thread_t* thread,
                            uint32_t stacksize,
                            void* stackaddr)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;

    if ((NULL == thread) || (NULL == stackaddr))
    {
        status =  SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }
    else if(stacksize >= SYSTEMUTIL_THR_STACK_SIZE_DEFAULT)
    {
        thread->stacksize = stacksize;
        thread->stackbase = (uint32_t *)stackaddr;
    }
    else /* Given stack size is Invalid. Set default stack size */
    {
        thread->stacksize = SYSTEMUTIL_THR_STACK_SIZE_DEFAULT;
        thread->stackbase = (uint32_t *)stackaddr;
    }

    return (status);
}

/*===========================================================================*/
/**
 * \brief Set thread creation state. Must be called _before_ creation.
 *        Note:: Stub for evolution.
 * \param[in]  thread         Initialized thread object.
 * \param[in]  state          #SYSTEMUTIL_THR_STATE_JOINABLE or
 *                            #SYSTEMUTIL_THR_STATE_DETACHED.
 *
 * \retval #SYSTEMUTIL_STATUS_OK successful.
 * \retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer.
 * \retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER state is invalid.
 * \retval #SYSTEMUTIL_STATUS_FAILED internal error.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMUTIL_THR_SetDetachState(SYSTEMUTIL_THR_Thread_t* thread,
                                                       uint32_t state)
{
    (void) thread;
    (void) state;
    return(SYSTEMUTIL_STATUS_OK);
}

/*===========================================================================*/
/**
* \brief Return an identifier corresponding to the calling process.
*
* \retval #uint32_t identifier of called process.
*/
/*===========================================================================*/
uint32_t SYSTEMUTIL_THR_GetTid(void)
{
    return ((uint32_t)OSGetTaskID());
}
/*===========================================================================*/
/**
* \brief Always Return STATUS_OK.
*/
/*===========================================================================*/
SYSTEM_STATUS SYSTEMUTIL_THR_Init()
{
    return SYSTEMUTIL_STATUS_OK;
}

/*===========================================================================*/
/**
* \brief Always Return STATUS_OK.
*/
/*===========================================================================*/
SYSTEM_STATUS SYSTEMUTIL_THR_Term()

{
    return SYSTEMUTIL_STATUS_OK;
}


/*===========================================================================*/
/**
* \brief      Create a named thread with default parameters (detached state, stack
*             & scheduling priority), but with support of duplicate priority value
*             for the new threads.
*
* \param[out] thread           New thread object.
* \param[in]  start_routine    Routine that will be executed after the thread creation.
* \param[in]  arg              Argument passed to start_routine.
* \param[in]  thread_name      Name of the thread.
* \param[in]  ctx              System Util Context.
*
* \retval #SYSTEMUTIL_STATUS_OK successful.
* \retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer.
* \retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER invalid context.
* \retval #SYSTEMUTIL_STATUS_FAILED thread creation failed.
*
*/
/*===========================================================================*/
SYSTEM_STATUS SYSTEMUTIL_THR_Create ( SYSTEMUTIL_THR_Thread_t* thread,
                                      const char* thread_name,
                                      void* (*start_routine) (void* arg),
                                      void* arg,
                                      SYSTEMUTIL_CTX_Context ctx )
{
    SYSTEM_STATUS  system_status = SYSTEMUTIL_STATUS_FAILED;
    OS_STATUS      os_return_status;
    /*
     * This was used to avoid compilation error in ARM.
     * Dont do any optionmization to this varriable (ansi_time).
     */
    ULONG*         stack_base = NULL;

    (void) ctx;
    (void) arg;

    /* arg can be NULL. ctx not used .*/
    if ((NULL == thread) || (NULL == thread_name) || (NULL == start_routine))
    {
        system_status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }
    else
    {

        stack_base = (ULONG*)thread->stackbase;

        os_return_status = OSTaskCreate(
                                (void (*)(void *))start_routine,
                                (pthread_t *)&(thread->oThreadId),
                                (uint8_t)thread->prio,
                                arg,
                                stack_base,
                                thread->stacksize);

        if(OS_NO_ERR == os_return_status)
        {
            system_status = SYSTEMUTIL_STATUS_OK;
        }
    }
    return (system_status);
}

/*===========================================================================*/
/*
 * \brief   This function returns self information of the calling thread.
 *          Note: Stack information is not maintained at SysUtil/UCOS-Wrapper.
 *          Hence default values will be returned.
 *
 * \param[in]   None
 *
 * \retval #SYSTEMUTIL_THR_Thread_t Calling thread's information/details
 */
/*============================================================================*/
SYSTEMUTIL_THR_Thread_t SYSTEMUTIL_THR_Self(void)
{
    SYSTEMUTIL_THR_Thread_t thread;

    /* Fetch Thread ID of current task */
    thread.oThreadId = OSThreadSelf();
    /* UCos priority value of current task */
    thread.prio = OSGetTaskID();

    /* Stack information is not maintained at SysUtil/UCOS-Wrapper. Hence returning default values */
    thread.stacksize = 0;
    thread.stackbase = NULL;

    return thread;
}
/*===========================================================================*/
/**
 * \brief Wait for thread termination
 *       (only when thread was created with SYSTEMUTIL_THR_STATE_JOINABLE).
 *       Note::Stub for evolution
 * \param[in]  thread           Thread object.
 * \param[out] thread_return    Value passed to SYSTEMUTIL_THR_Exit.
 *
 * \retval #SYSTEMUTIL_STATUS_OK successful.
 * \retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer.
 * \retval #SYSTEMUTIL_STATUS_FAILED internal error.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMUTIL_THR_Join(SYSTEMUTIL_THR_Thread_t* thread, void** thread_return)
{
    /* POSIX Pthread compliant implmentation */
    SYSTEM_STATUS retVal = SYSTEMUTIL_STATUS_FAILED;

    if (NULL == thread)
    {
        return SYSTEMUTIL_STATUS_NULL_POINTER;
    }

    /* Join thread */
    retVal = OSThreadJoin(thread->oThreadId, thread_return);

    if(OS_NO_ERR == retVal)
    {
        retVal = SYSTEMUTIL_STATUS_OK;
    }

    return retVal;
}

/*===========================================================================*/
/**
 * \brief Set the thread stack size. Must be called _before_ creation.
 *
 * \param[in]  thread           Initialized thread object.
 * \param[in]  stacksize        Stack size in bytes.
 *
 * \retval #SYSTEMUTIL_STATUS_OK : Operation completed successfully
 * \retval #SYSTEMUTIL_STATUS_NULL_POINTER : Passed argument is NULL
 * \retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER : invalid param
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMUTIL_THR_SetStackSize(SYSTEMUTIL_THR_Thread_t * thread, uint32_t stacksize)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;

    if (NULL == thread)
    {
        status =  SYSTEMUTIL_STATUS_NULL_POINTER;
    }
    else
    {
        if(stacksize >= SYSTEMUTIL_THR_STACK_SIZE_DEFAULT)
        {
            thread->stacksize = stacksize;
        }
        else /* Given stack size is Invalid. Set default stack size */
        {
            thread->stacksize = SYSTEMUTIL_THR_STACK_SIZE_DEFAULT;
        }

        status = SYSTEMUTIL_STATUS_OK;
    }

    return (status);
}

/*===========================================================================*/
/**
 * \brief Initialize a thread attributes object with default values
 *
 * \param[in] thread            thread object.
 *
 * \retval #SYSTEMUTIL_STATUS_OK : Operation completed successfully
 * \retval #SYSTEMUTIL_STATUS_NULL_POINTER : Passed argument is NULL
 * \retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER : invalid param
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMUTIL_THR_InitThreadParam (SYSTEMUTIL_THR_Thread_t * thread)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;

    if(NULL != thread)
    {
        thread->stacksize = SYSTEMUTIL_THR_STACK_SIZE_DEFAULT;
        thread->stackbase = NULL;
        thread->prio = 0;
        thread->oThreadId = 0;
        status = SYSTEMUTIL_STATUS_OK;
    }
    else
    {
        status = SYSTEMUTIL_STATUS_NULL_POINTER;
    }

    return (status);
}


/*===========================================================================*/
/* ULive01131650
 * \brief   This Terminates the calling thread.
 *
 * \param[in] ret_val   Value that will be available to any successful SYSTEMUTIL_THR_Join().
 *
 * Note : This interface has to be used only for any CMC module termination case.
 * Threads must not be created dynamically and destroyed. HTTP wrapper is one exception for this.
 */
/*============================================================================*/

void SYSTEMUTIL_THR_Exit(void * ret_val)
{
    pthread_t tid;

    /* CQ 1256705 */
    tid = OSThreadSelf();

    (void)OSThreadExit(tid, ret_val);

}


/*===========================================================================*/
/**
 * \brief   Set the name of the current process.
 *
 * \param[in]   name    process name. Null-terminated string of maximum length #SYSTEMUTIL_THR_MAX_PROCESS_NAME_LEN.
 * \param[in]   length  process name length, not including the terminating null character.
 *
 * \note This function may only be called once in each process.
 *
 * \warning Spaces within pool name are substituted with underscores ('_').
 *
 * \retval #SYSTEMUTIL_STATUS_OK : Operation completed successfully
 * \retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer.
 * \retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER length is 0.
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMUTIL_THR_SetProcessName(const char *name, uint32_t length)
{
    uint32_t pos;
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;

    if (NULL == name)
    {
         status = SYSTEMUTIL_STATUS_NULL_POINTER;
    }
    else if (0U == length)
    {
        status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }
    else
    {
        if (length >= SYSTEMUTIL_THR_MAX_PROCESS_NAME_LEN)
        {
            g_pname_len = SYSTEMUTIL_THR_MAX_PROCESS_NAME_LEN ;
        }
        else
        {
            g_pname_len = length ;
        }

        /*lint -e(668) */ /* name has been checked */
        strncpy(g_pname, name, (size_t) g_pname_len);

        for (pos = 0U; pos < (g_pname_len-1U); pos++)
        {
            if (g_pname[pos] == ' ')
            {
                g_pname[pos] = '_';
            }
        }

        if (g_pname_len >= SYSTEMUTIL_THR_MAX_PROCESS_NAME_LEN)
        {
            g_pname_len = SYSTEMUTIL_THR_MAX_PROCESS_NAME_LEN-1U;
        }

        g_pname[g_pname_len] = '\0';
    }

    return status;
}


/*===========================================================================*/
/**
 * \brief   Get a null-terminated string giving the name of the current process.
 *
 * \param[in]       buffer  buffer to store the process name in.
 * \param[in/out]   length  length of the buffer (in) and number of bytes written to the buffer (out).
 *
 *
 * \retval #SYSTEMUTIL_STATUS_OK : Operation completed successfully
 * \retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer.
 * \retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER length is 0.
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMUTIL_THR_GetProcessName(char* buffer, uint32_t *length)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;

    if ((NULL == buffer) || (NULL == length))
    {
        status = SYSTEMUTIL_STATUS_NULL_POINTER;
    }
    else if (0U == *length)
    {
        status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }
    else
    {
        if (*length < g_pname_len)
        {
            strncpy(buffer, g_pname, (size_t) *length);
            buffer[*length-1U] = '\0';
        }
        else
        {
            if (0U == g_pname_len)
            {
                /* Process Name is empty so setting default name <UNKNOWN> as Process Name */
                status = SYSTEMUTIL_THR_SetProcessName(DEFAULT_PROCESS_NAME,DEFAULT_PROCESS_NAME_LEN);
            }
            if (SYSTEMUTIL_STATUS_OK == status )
            {
                *length = g_pname_len;

                strncpy(buffer, g_pname, (size_t) *length);
                buffer[*length] = '\0';
                (*length)++;
            }
        }
    }

    return status;
}



/*===========================================================================*/
/**
 * \brief   check whether the thread objects are same.
 *
 * \param[in]       thread1,thread2   thread object .
 *
 *
 * \retval #SYSTEMUTIL_STATUS_OK : Thread ids are equal
 * \retval #SYSTEMUTIL_STATUS_FAILED : Thread ids are not equal
 * \retval #SYSTEMUTIL_STATUS_NULL_POINTER : Atleast one of the input parameter is NULL pointer
 */
/*===========================================================================*/

SYSTEM_STATUS SYSTEMUTIL_THR_Equal(SYSTEMUTIL_THR_Thread_t * thread1, SYSTEMUTIL_THR_Thread_t * thread2)
{
  SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;
  
  if ((NULL == thread1) || (NULL == thread2))
  {
    status = SYSTEMUTIL_STATUS_NULL_POINTER;
  }
  else if (thread1->oThreadId ==  thread2->oThreadId)
  {
    status = SYSTEMUTIL_STATUS_OK;
  }
  return status;
  
}