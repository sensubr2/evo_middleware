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

/**
 * 
 * @file   initerm.c
 * @author Yair Mirsky
 * @date   Thu Sep 21 14:32:00 2006
 * 
 * @brief  Implementation of the Initerm module which coordinates the 
 *         initialization and termination of all Media Streamer modules 
 */


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include <string.h>        /* for memset */

/* project include files */

extern "C"{
#include "ms_xdebug.h"      /* for debug messages */
#include "xporting.h"       /* for semaphores use */
#include "ms_port.h"        /* for semaphores use */
}
#ifdef ENABLE_STACK_CHECK 
#include "ms_utils.hpp"
#endif
#include "initerm.hpp" 

using namespace MSCPP;

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_INITERM_FILE_ID, "INITERM");

void* INITERM::init_sem;
void* INITERM::term_sem;
int   INITERM::modules_counter;
/*****************************************************************************\
  \Public functions implementation 
\*****************************************************************************/

/*============================================================================*/
MS_STATUS INITERM::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("INITERM_Init");

    XDEBUG_TRACE1_0("");
    MS_PORT_CreateSemaphore(&init_sem, 0);

    /* 
       this semaphore is created LOCKED (!!!) so that after all the MS moduls
       will release it - at termination - it will remain locked in the hands
       of the Initerm module
    */
    MS_PORT_CreateSemaphore(&term_sem, 0);

    return MS_STATUS_OK;
}

/*============================================================================*/
void INITERM::ThreadCreated(const char *p_module_name)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("INITERM_ThreadCreated");

    XDEBUG_TRACE1_1("Thread %s created", p_module_name);
    
    /* 
       Request init semaphore. This semaphore will block the caller until the
       created thread lowers it.
    */
    MS_PORT_AcquireSemaphore(init_sem);

    /* 
       each initialized MS module increase the modules counter in order for
       the Initerm module to know how many MS modules need to terminate before
       the entire MS could be declared as terminated
    */
    modules_counter++;
}

/*============================================================================*/
void INITERM::ThreadIsUp(const char *p_module_name, MS_PORT_THREAD_TYPE thread_type)
{   
    XDEBUG_DEFINE_FUNC_INFO_STATIC("INITERM_ThreadIsUp");

    XDEBUG_TRACE1_3("%s is up, pid = %d, thread id = %d",
	   p_module_name,
	   MS_PORT_GetProcessID(),
	   MS_PORT_GetThreadID());
  
#ifdef ENABLE_STACK_CHECK 
    MS_STACKCHECK_AddThread(thread_type);
#endif /* ENABLE_STACK_CHECK */
    
    /* release the semaphore, so that the Init function will return to caller */
    MS_PORT_ReleaseSemaphore(init_sem);
}

/*============================================================================*/
void INITERM::ThreadIsDown(const char *p_module_name)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("INITERM_ThreadIsDown");

    XDEBUG_TRACE1_1("%s was terminated - called INITERM_ThreadIsDown", p_module_name);
    /* 
       each MS module release this semaphore which is previously requested
       modules_counter times, such that the last terminated module will
       release this termmination semaphore completly, and enable to declare
       the end of the MS termination
     */
    MS_PORT_ReleaseSemaphore(term_sem);
}

/*============================================================================*/
void INITERM::Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("INITERM_Term");
    
    int i = 0;
    
    /* 
       request the term semaphore modules_counter times, and wait for all
       the MS modules to release this semaphore modules_counter times in 
       order to know that all the MS modules terminated before the MS could
       be declared as terminated
     */
    XDEBUG_TRACE1_1("Initerm modules_counter=%d", modules_counter);
    for(i = 0; i <  modules_counter; i++)
    {
	MS_PORT_AcquireSemaphore(term_sem);
    }

     XDEBUG_TRACE1_1("after loop: Initerm modules_counter=%d", modules_counter);
   /* 
       release the termination semaphore for the final time after all the  
       MS modules released it already, and the Initerm module gets it
    */
    MS_PORT_ReleaseSemaphore(term_sem);

    modules_counter = 0;

    /* deallocate all common resources */
    XDEBUG_TRACE1_0("Initerm closes init_sem");
    MS_PORT_DestroySemaphore(init_sem);
    init_sem = XNULL;

    XDEBUG_TRACE1_0("Initerm closes term_sem");
    MS_PORT_DestroySemaphore(term_sem);
    term_sem = XNULL;
}


/*************************************************************************/
/********************* C functions inplementation ************************/
/*************************************************************************/
extern "C"{
PUBFUNC void INITERM_ThreadCreated(const char *p_module_name)
{
    INITERM::ThreadCreated(p_module_name);
}
PUBFUNC void INITERM_ThreadIsUp(const char *p_module_name, MS_PORT_THREAD_TYPE thread_type)
{
    INITERM::ThreadIsUp(p_module_name,thread_type);
}

PUBFUNC void INITERM_ThreadIsDown(const char *p_module_name)
{
    INITERM::ThreadIsDown(p_module_name);
}


}
