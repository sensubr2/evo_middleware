/* 
   Copyright (c) NDS Limited 2005 
   P R O P R I E T A R Y  & C O N F I D E N T I A L 
   The copyright of this code and related documentation together with 
   any other associated intellectual property rights are vested in 
   NDS Limited and may not be used except in accordance with the terms 
   of the licence that you have entered into with NDS Limited. 
   Use of this material without an express licence from NDS Limited 
   shall be an infringement of copyright and any other intellectual 
   property rights that may be incorporated with this material. 
*/
 
/** @addtogroup sd_initerm sd_initerm
 * @{
 */
/**
 * 
 * @file   sd_initerm.c
 * @author Keren Tal
 * @date   Tue Dec  9 21:00:42 2008
 * 
 * @brief  This module is used for synchronize the init and termination of 
 *         SD component's threads.
 * 
 */

/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/
/* system include files */							    

/* project include files */						    
#include "asmlib_sd_initerm.h"
#include "asm_debug.h"     
#include "asmlib_sd_os_port.h"      
#include "asmlib_sd_common.h"

/*****************************************************************************\
\Definitions								    
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* 
   semaphore used to protect the MS modules initiaed counter
*/

sem_t     init_sem;

/* 
   semaphore used to coordinate the termination of MS modules
*/

sem_t      term_sem;

/*
  counter used to count the initialized MS modules that should be 
  terminated later on
*/
static int modules_counter = 0;

ASM_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Public functions implementation 
\*****************************************************************************/

/*============================================================================*/
SYSTEM_STATUS SD_INITERM_Init(void)
{
	SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("SD_INITERM_Init");

    ASM_LOG_LOW_REPORT_0("");
	status=SD_OS_PORT_CreateSemaphore(&init_sem, 1u);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_LOW_REPORT_0("Aquiring init_sem");
	status=SD_OS_PORT_AcquireSemaphore(&init_sem);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

    /* 
       this semaphore is created LOCKED (!!!) so that after all the moduls
       will release it - at termination - it will remain locked in the hands
       of the Initerm module
    */
	status=SD_OS_PORT_CreateSemaphore(&term_sem, 1u);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_LOW_REPORT_0("Aquiring term_sem");
	status=SD_OS_PORT_AcquireSemaphore(&term_sem);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

	ASM_EXIT_POINT

    return status;
}

/*============================================================================*/
void SD_INITERM_ThreadCreated(const char *p_module_name)
{
    DIAG_DECLARE_FUNCTION("SD_INITERM_ThreadCreated");

    ASM_LOG_LOW_REPORT_1("Thread %s created", p_module_name);
    
    /* 
       Request init semaphore. This semaphore will block the caller until the
       created thread lowers it.
    */
	ASM_LOG_LOW_REPORT_0("Aquiring init_sem");
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(SD_OS_PORT_AcquireSemaphore(&init_sem)));

    /* 
       each initialized MS module increase the modules counter in order for
       the Initerm module to know how many MS modules need to terminate before
       the entire MS could be declared as terminated
    */
	ASM_EXIT_POINT
	
    modules_counter++;
}

/*============================================================================*/
void SD_INITERM_ThreadIsUp(const char *p_module_name)
{   
    DIAG_DECLARE_FUNCTION("SD_INITERM_ThreadIsUp");

    ASM_LOG_LOW_REPORT_2("%s is up, thread id = %d",
		    p_module_name,
		    SD_OS_PORT_GetThreadID());
                
    /* release the semaphore, so that the Init function will return to caller */
	ASM_LOG_LOW_REPORT_0("Releasing init_sem");
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(SD_OS_PORT_ReleaseSemaphore(&init_sem)));

	ASM_EXIT_POINT

	return;
	
}

/*============================================================================*/
void SD_INITERM_ThreadIsDown(const char *p_module_name)
{
    DIAG_DECLARE_FUNCTION("SD_INITERM_ThreadIsDown");

    ASM_LOG_HIGH_REPORT_1("%s was terminated - called INITERM_ThreadIsDown", p_module_name);
    /* 
       each MS module release this semaphore which is previously requested
       modules_counter times, such that the last terminated module will
       release this termmination semaphore completly, and enable to declare
       the end of the MS termination
    */
	ASM_LOG_LOW_REPORT_0("Releasing term_sem");
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(SD_OS_PORT_ReleaseSemaphore(&term_sem)));

	ASM_EXIT_POINT

	return;
	
}

/*============================================================================*/
void SD_INITERM_Term(void)
{   
    int i = 0;
 
	DIAG_DECLARE_FUNCTION("SD_INITERM_Term");

    /* 
       request the term semaphore modules_counter times, and wait for all
       the MS modules to release this semaphore modules_counter times in 
       order to know that all the MS modules terminated before the MS could
       be declared as terminated
    */
    for(i = 0; i <  modules_counter; i++)
    {
	ASM_LOG_HIGH_REPORT_1("term_sem acquired %d times", i);
    }

    /* 
       release the termination semaphore for the final time after all the  
       MS modules released it already, and the Initerm module gets it
    */
	ASM_LOG_LOW_REPORT_0("Releasing term_sem");
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(SD_OS_PORT_ReleaseSemaphore(&term_sem)));

    modules_counter = 0;

    /* deallocate all common resources */
    ASM_LOG_HIGH_REPORT_0("Initerm closes init_sem");
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(SD_OS_PORT_DestroySemaphore(&init_sem)));


    ASM_LOG_HIGH_REPORT_0("Initerm closes term_sem");
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(SD_OS_PORT_DestroySemaphore(&term_sem)));

	ASM_EXIT_POINT

	return;

}

/** @} end addtogroup sd_initerm
 */
