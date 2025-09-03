/*============================================================================
=  Copyright (c) 1995 - 2010 : NDS Limited
=
=  P R O P R I E T A R Y & C O N F I D E N T I A L
=
=  The copyright of this code and related documentation is vested in NDS
=  Limited and may not be used except in accordance with the terms of the
=  license that you have entered into with NDS Limited.
=  Use of this material without an express license from NDS Limited shall be
=  an infringement of copyright and any other intellectual property rights
=  that may be incorporated with this material.
=  This software is intended for internal use only and is supplied "AS-IS"
=  with no other warranty expressed or implied.
==============================================================================
=
=  Project Name :       NSK2
=  Component Name:      NSK2 Manager
=  File Name:           nskmldi.c
=  Author:              Michael Burns
=  Creation Date:       19 November 2009
=
=  Description:         NSK2 Manager low-level driver layer. 
=                       The primary purpose is to provide a blocking routine
=                       to execute a command. In addition, this layer wraps the 
=                       low-level driver for the purpose of debug logging. 
=                       TBD whether the latter should be in the final version
=
============================================================================*/

/*lint -esym(750, C_NSKMLDI) suppress lint information message that macro was not used */
#define C_NSKMLDI

#include <stdlib.h>
#include "ndstypes.h"
#include "porting.h"
#include "gskdefs.h"
#include "nskmdbg.h"
#include "nskmapi.h"
#include "nskmldi.h"
#include "nsk2hdi.h"
#include "highhdi282.h"

/*lint -esym(550, nsk_handle) TBD remove line and handle multiple handles */

/*********************/
/* Local Definitions */
/*********************/

/* Special values reported in the first byte of the output data which is reserved for errors */
#define NCPU_ERROR_COMMAND_HARD_FLUSH  0xFFU   /* Flush command using the GSK exponentiator */
#define NCPU_ERROR_COMMAND_SOFT_FLUSH  0xFEU   /* Flush before NPCU could read the command reg */

/* Handle of semaphore used for synchronization with NSK2 command execution. 
   TBD needs to be an array for multiple NSK handles */
static void *nskm_ldi_cmd_sync_sem;

/* Handle of semaphore used for synchronization with NSK2 reset processing. Could have used 
   same semaphore as is used for command synchronization. However, wanted to avoid situation 
   where the thread that executed the command continues to execute before the reset processing 
   has determined the NSK state. This could lead to situation that another command start to be 
   executed before reset handling is complete. Using this semaphore it is possible to wait 
   until the reset handling is complete before allowing the command execution thread to continue.  
   TBD needs to be an array for multiple NSK handles */
static void *nskm_ldi_reset_sync_sem;

/* Used to save the reason for the command complete interrupt. 
   TBD needs to be an array for multiple NSK handles */
static unsigned long command_complete_reason;

/* Used to save the error for the command complete interrupt. 
   TBD needs to be an array for multiple NSK handles */
static unsigned long command_complete_error;

/* Flag used to indicate when waiting for NSK2 to finish processing.
   TBD needs to be an array for multiple NSK handles */
static NSKM_BOOLEAN waiting_for_cmd_exit;

/* Flag used to indicate when waiting for NSK2 to finish reset processing.
   TBD needs to be an array for multiple NSK handles */
static NSKM_BOOLEAN waiting_for_reset_exit;

/* Count of expected command termination notifications  */
/*lint -esym(551, unexpected_cmd_exit_cnt, cmd_sync_sem_rqst_cnt, cmd_sync_sem_rel_cnt)
  suppress lint warning message that variable was not accessed */
static unsigned long unexpected_cmd_exit_cnt;
static unsigned long cmd_sync_sem_rqst_cnt;
static unsigned long cmd_sync_sem_rel_cnt;
static unsigned long flush_cnt;

static NSKMLDI_ASYNCEVENT_FN *nskmldi_notify_event = NULL;

NSK2HDI_FTABLE nskm_vtable;

/* Diagnostics */
#ifdef NSKM_LDI_EXEC_LOGGING
static NSKM_EXEC_LOG_T ldi_exec_log;
static NSKM_EXEC_LOG_ENTRY_T ldi_exec_log_entry;
#endif

/********************************/
/* Prototypes of local routines */
/********************************/

static unsigned int NSKMLDI_ExecuteCmd (NSK2HDI_HANDLE		nsk_handle, 
                                        unsigned long       command, 
                                        unsigned long       control, 
                                        unsigned char const *input_data,
                                        unsigned int        data_length,
                                        unsigned int        memory_offset);
static unsigned int LdiToNskmError (NSK2HDI_STATUS ldi_status);

/* ---------------------------------------------------------------------------------------------- */

unsigned int NSKMLDI_Init (NSKMLDI_ASYNCEVENT_FN *async_event_callback_fn)
{
   NSK2HDI_STATUS ldi_status = NSK2HDI_STATUS_OK;
   int cmd_os_status, reset_os_status;

   cmd_os_status   = X_NDS_OS_CreateSemaphore (&nskm_ldi_cmd_sync_sem, 0);
   reset_os_status = X_NDS_OS_CreateSemaphore (&nskm_ldi_reset_sync_sem, 0);
   
   if ((cmd_os_status == NDS_OS_STATUS_OK) && (reset_os_status == NDS_OS_STATUS_OK))
   {
      #ifdef NSKM_LDI_EXEC_LOGGING
      NSKM_InitExecLog (&ldi_exec_log, "NSKMLDI");
      #endif
      
	  nskmldi_notify_event = async_event_callback_fn;
      waiting_for_cmd_exit = NSKM_FALSE;
      waiting_for_reset_exit = NSKM_FALSE;
      unexpected_cmd_exit_cnt = 0;
      cmd_sync_sem_rqst_cnt = 0;
      cmd_sync_sem_rel_cnt = 0;
      flush_cnt = 0;
   }
   else
   {
      #ifdef NSKM_DEBUG_OUTPUT_ON
      NSKM_DebugPrintf ("NSKMLDI_Init:  ERROR UNABLE TO CREATE SEMAPHORE");
      #endif
	  ldi_status = NSK2HDI_STATUS_FAILED;
   }

   #ifdef NSKM_DEBUG_LDI_TRACE
   NSKM_DebugPrintf ("NSKMLDI_Init: ldistat=%u, cmd-os-stat=%d, reset-os-stat=%d", 
                     ldi_status, cmd_os_status, reset_os_status);
   #endif  
   
   return LdiToNskmError (ldi_status);
}

/* ---------------------------------------------------------------------------------------------- */

unsigned int NSKMLDI_ExecuteCommand (NSK2HDI_HANDLE		nsk_handle,
                                     unsigned int   	command,
                                     unsigned long  	control_block,
                                     unsigned int   	memory_offset,
                                     unsigned char 		const *input_data,	
                                     unsigned int   	input_data_len,	
                                     unsigned int   	output_data_len,
                                     unsigned char 		*output_data)
{
   unsigned int status;

#ifdef NSKM_DEBUG_OUTPUT_ON
    NSKM_DebugPrintf ("Entered NSKMLDI_ExecuteCommand\n");
#endif

   do /* Loop to avoid deep nesting and have single function exit point. All paths must exit */ 
   {
      int os_status;
 
      waiting_for_cmd_exit = NSKM_TRUE;     
      status = NSKMLDI_ExecuteCmd (nsk_handle,
                                   command, 
                                   control_block, 
                                   input_data,
                                   input_data_len,
                                   memory_offset);
      if (status != NSKM_STATUS_OK)
      {
         waiting_for_cmd_exit = NSKM_FALSE;      
         break;
      }

      #ifdef NSKM_DEBUG_OUTPUT_ON
      NSKM_DebugPrintf ("NSKMLDI_ExecuteCommand: wait for command complete\n");
      #endif
      /* Wait for command complete */
      os_status = X_NDS_OS_RequestSemaphore (nskm_ldi_cmd_sync_sem);

      if (os_status != NDS_OS_STATUS_OK)
      {
         #ifdef NSKM_DEBUG_OUTPUT_ON
         NSKM_DebugPrintf ("NSKMLDI_ExecuteCommand: SEMAPHORE ERROR\n");
         #endif
         waiting_for_cmd_exit = NSKM_FALSE;      
         status = NSKM_STATUS_FAILED;
         break;
      }

      cmd_sync_sem_rqst_cnt++;

      if ((command_complete_reason & NSK_REASON_COMMAND_EXIT) == NSK_REASON_COMMAND_EXIT)
      {
         unsigned long gsk_errors;

         if (command_complete_reason != NSK_REASON_COMMAND_EXIT)
         {
            NSKM_DebugPrintf("command_complete_reason %d - we used to treat this as an ERROR!\n", command_complete_reason);
         }

         #ifdef NSKM_LDI_EXEC_LOGGING   
         NSKM_UpdateExecLog (&ldi_exec_log, &ldi_exec_log_entry, status);
         NSKM_PrintExecLog (&ldi_exec_log);
         #endif

#ifdef NSKM_DEBUG_OUTPUT_ON
         NSKM_DebugPrintf ("command_complete_reason == NSK_REASON_COMMAND_EXIT\n");
#endif

         
#if 0	/* This code is unused since we read the error register while executing a command */
		// and getting an interrupt of comamnd exit 
         status = NSKMLDI_ReadRegister (nsk_handle, GSK_ACPU_ERROR_REG_ADDR, 1U, &gsk_errors);
         if (status != NSKM_STATUS_OK)
         {
            break;
         }    
         
		 if (gsk_errors != 0)
         {
            status = NSKM_STATUS_FAIL_GSK_ERROR;
            break;              
         }
#endif

         if (command_complete_error != 0)
         {
            status = NSKM_STATUS_FAIL_GSK_ERROR;
            break;              
         }
         
         if (output_data_len > 0)
         {
            status = NSKMLDI_ReadData (nsk_handle, memory_offset, output_data_len, output_data);
            if (status != NSKM_STATUS_OK)
            {
               break;
            }
            
            if ((*output_data == NCPU_ERROR_COMMAND_HARD_FLUSH) || 
                (*output_data == NCPU_ERROR_COMMAND_SOFT_FLUSH))
            {
               status = NSKM_STATUS_FAIL_RELEASE_RQST;               
            }
            else if (*output_data != 0)
            {
#ifdef NSKM_DEBUG_OUTPUT_ON
                NSKM_DebugPrintf ("*output_data != 0 (0x%x)- set status to NSKM_STATUS_FAIL_NCPU_ERROR - WHY???\n", *output_data);
#endif
#ifdef NSKM_DEBUG_OUTPUT_ON
              {
                  NDS_ULONG acpuError,ExceptionCause, itemp;

                  NSKMLDI_ReadRegister(nsk_handle, NSK2_ACPUERROR_REGISTER, 1, &acpuError);
                  NSKM_DebugPrintf ("IMC/Zvika - acpuError(0x%08x) = 0x%08x \n ",NSK2_ACPUERROR_REGISTER,acpuError);

                  NSKMLDI_ReadRegister(nsk_handle, NSK2_ACPUINT_REGISTER, 1, &itemp);
                  NSKM_DebugPrintf ("IMC/Zvika - acpuint(0x%08x) = 0x%08x \n ",NSK2_ACPUINT_REGISTER,itemp);

                  NSKMLDI_ReadRegister(nsk_handle, NSK2_ACPUWARNING_REGISTER, 1, &itemp);
                  NSKM_DebugPrintf ("IMC/Zvika - acpuwarning(0x%08x) = 0x%08x \n ",NSK2_ACPUWARNING_REGISTER,itemp);

                  NSKMLDI_ReadRegister(nsk_handle, NSK2_ACPUCMD_REGISTER, 1, &itemp);
                  NSKM_DebugPrintf ("IMC/Zvika - acpucmd(0x%08x) = 0x%08x \n ",NSK2_ACPUCMD_REGISTER,itemp);

                  NSKMLDI_ReadRegister(nsk_handle, NSK2_CONFPARAM1_REGISTER, 1, &itemp);
                  NSKM_DebugPrintf ("IMC/Zvika - confparam1(0x%08x) = 0x%08x \n ",NSK2_CONFPARAM1_REGISTER,itemp);

                  NSKMLDI_ReadRegister(nsk_handle, NSK2_CONFPARAM2_REGISTER, 1, &itemp);
                  NSKM_DebugPrintf ("IMC/Zvika - confparam2(0x%08x) = 0x%08x \n ",NSK2_CONFPARAM2_REGISTER,itemp);

                  NSKMLDI_ReadRegister(nsk_handle, NSK2_EXCEPTIONCAUSE_REGISTER, 1, &ExceptionCause);
                  NSKM_DebugPrintf ("IMC/Zvika - ExceptionCause(0x%08x) = 0x%08x \n ",NSK2_EXCEPTIONCAUSE_REGISTER,ExceptionCause);

             }
#endif

               status = NSKM_STATUS_FAIL_NCPU_ERROR;      
            }
            else
            {
               ; /* OK nothing to do */
            }
         }
      }
      else if (command_complete_reason & NSK_REASON_NCPU_HANG)
      {
         #ifdef NSKM_DEBUG_OUTPUT_ON
         {
            NSKM_DebugPrintf ("NSKMLDI_ExecuteCommand: UNEXPECTED COMMAND TERMINATION, reason=NSK_REASON_NCPU_HANG\n");
         }
         #endif
         status = NSKM_STATUS_FAIL_NSK2_HANG;               
      }
      else if (command_complete_reason & NSK_REASON_NSK2_RESET)
      {
         #ifdef NSKM_DEBUG_OUTPUT_ON
         NSKM_DebugPrintf ("NSKMLDI_ExecuteCommand: UNEXPECTED COMMAND TERMINATION, reason=NSK_REASON_NSK2_RESET\n");
         #endif
         status = NSKM_STATUS_FAIL_NSK2_RESET;               
      }
      else if (command_complete_reason == NSK_REASON_KTE_VALID)
      {
#ifdef NSKM_DEBUG_OUTPUT_ON
         NSKM_DebugPrintf ("NSKMLDI_ExecuteCommand: UNEXPECTED COMMAND TERMINATION, reason=NSK_REASON_KTE_VALID\n");
#endif
         status = NSKM_STATUS_FAIL_KTE_VALID;               
      }
      else if (command_complete_reason == NSK_REASON_COMMAND_ILLEGAL)
      {
#ifdef NSKM_DEBUG_OUTPUT_ON
          NSKM_DebugPrintf ("NSKMLDI_ExecuteCommand: UNEXPECTED COMMAND TERMINATION - command_complete_reason == NSK_REASON_COMMAND_ILLEGAL\n");
#endif
         status = NSKM_STATUS_FAIL_ILLEGAL_CMD;               
      }
      else if (command_complete_reason & NSK_REASON_ILLEGAL_ACCESS)
      {
#ifdef NSKM_DEBUG_OUTPUT_ON
         NSKM_DebugPrintf ("NSKMLDI_ExecuteCommand: UNEXPECTED COMMAND TERMINATION - command_complete_reason == NSK_REASON_ILLEGAL_ACCESS\n");
#endif
         status = NSKM_STATUS_FAIL_ILLEGAL_ACCESS;               
      }
      else
      {
         #ifdef NSKM_DEBUG_OUTPUT_ON
         NSKM_DebugPrintf ("NSKMLDI_ExecuteCommand: UNEXPECTED COMMAND TERMINATION, reason=%X\n", 
                           command_complete_reason);
         #endif
         status = NSKM_STATUS_FAILED;         
      }

   } while (0);

#ifdef NSKM_DEBUG_OUTPUT_ON
         NSKM_DebugPrintf ("Exit NSKMLDI_ExecuteCommand\n");
#endif

   return status;
}

/* ---------------------------------------------------------------------------------------------- */

unsigned int NSKMLDI_NSKBasicInitializationComplete (NSK2HDI_HANDLE nsk_handle)
{
	NSK2HDI_STATUS ldi_status = NSK2HDI_STATUS_OK;

    ldi_status = Nsk2hdi_NskDevice_BasicInitializationComplete(nsk_handle, NSK2HDI_INITIALIZATION_STAGE_ONE);

	return LdiToNskmError (ldi_status);
}

/* ---------------------------------------------------------------------------------------------- */

unsigned int NSKMLDI_AcknowledgeKte (NSK2HDI_HANDLE nsk_handle)
{
	NSK2HDI_STATUS ldi_status = NSK2HDI_STATUS_OK;

    ldi_status = Nsk2hdi_NskDevice_AcknowledgeKte(nsk_handle);

	return LdiToNskmError (ldi_status); 
}

/* ---------------------------------------------------------------------------------------------- */

void NSKMLDI_ExecuteFlushCommand (NSK2HDI_HANDLE nsk_handle)
{
   if (waiting_for_cmd_exit)
   {
      unsigned long reg_value = GSK_FLUSH_CMD;
      (void) NSKMLDI_WriteRegister (nsk_handle, GSK_ACPU_CMD_REG_ADDR, 1U, &reg_value);
      flush_cnt++;
   }
}

/* ---------------------------------------------------------------------------------------------- */

unsigned int NSKMLDI_WarmReset (NSK2HDI_HANDLE nsk_handle)
{
   unsigned long reg_value;
   unsigned int status;

   /* First check boot permission */
   status = NSKMLDI_ReadRegister (nsk_handle, GSK_BOOT_PERMIT_REG_ADDR, 1U, &reg_value);
   if ((status == NSKM_STATUS_OK) && ((reg_value & GSK_BOOT_PERMIT_MASK) != GSK_BOOT_PERMIT_MASK))
   {
      status = NSKM_BOOT_NOT_PERMITTED;
   }
   
   if (status == NSKM_STATUS_OK)
   {
      /* According to NSK-REQ-250 the value written must be one less than current value */
      status = NSKMLDI_ReadRegister (nsk_handle, GSK_CONF_PARAM2_REG_ADDR, 1U, &reg_value);
      if (status == NSKM_STATUS_OK)
      {
         reg_value &= GSK_CONFPARAM2_BOOT_CNT_MASK;
         if (reg_value == 0)
         {
            status = NSKM_BOOT_NOT_PERMITTED;
         }
      }
   }
  
   if (status == NSKM_STATUS_OK)
   {
      reg_value--;
      waiting_for_reset_exit = NSKM_TRUE;      
      /* Non-writable bits are ignored, so can simply write the new boot count value */
      status = NSKMLDI_WriteRegister (nsk_handle, GSK_CONF_PARAM2_REG_ADDR, 1U, &reg_value);
      if (status == NSKM_STATUS_OK)
      {
         int os_status;
         /* Wait for reset exit */
         os_status = X_NDS_OS_RequestSemaphore (nskm_ldi_reset_sync_sem);
         if (os_status == NDS_OS_STATUS_OK)
         {
            if ((command_complete_reason & NSK_REASON_RESET_TERM_MASK) != NSK_REASON_RESET_TERM_MASK)
            {
               #ifdef NSKM_DEBUG_OUTPUT_ON
               NSKM_DebugPrintf ("NSKM_WarmReset: UNEXPECTED RESET TERMINATION, reason=%X", 
                                 command_complete_reason);
               #endif
            }
         }
         else
         {
            #ifdef NSKM_DEBUG_OUTPUT_ON
            NSKM_DebugPrintf ("NSKMLDI_WarmReset: SEMAPHORE ERROR");
            #endif
            waiting_for_reset_exit = NSKM_FALSE;      
            status = NSKM_STATUS_FAILED;
         }
      }
      else
      {
         waiting_for_reset_exit = NSKM_FALSE;      
      }
   }
   
   if (status == NSKM_STATUS_OK)
   {
      status = NSKMLDI_ReadRegister (nsk_handle, GSK_AUTH_STATE_REG_ADDR, 1U, &reg_value);
      if ((status == NSKM_STATUS_OK) &&
          ((reg_value & GSK_AUTH_STATE_MASK) != GSK_AUTH_STATE_PRE_CONF))
      {
         #ifdef NSKM_DEBUG_OUTPUT_ON
         NSKM_DebugPrintf ("NSKM_WarmReset: ERROR NSK2 NOT IN INITIAL STATE");
         #endif
         status = NSKM_STATUS_FAILED;
      }
   }
   
   return status;
}

/* ---------------------------------------------------------------------------------------------- */

NSKM_BOOLEAN NSKMLDI_IsBlockedCommand (NSK2HDI_HANDLE nsk_handle)
{
   /* TBD remove this next line and handle multiple handles */
   nsk_handle = 0;
   return (waiting_for_cmd_exit);
}

/* ---------------------------------------------------------------------------------------------- */

unsigned int NSKMLDI_ReleaseBlockedCommand (NSK2HDI_HANDLE nsk_handle)
{
   unsigned int status;
   /* TBD remove this next line and handle multiple handles */
   nsk_handle = 0;
   
   /* This flag is checked by both this routine and the command completion notification routine. 
      In theory, this code should be thread-safe. In practice, the two should not coincide. Playing
      on the safe side...NDS OS critical section is often implemented by disabling interrupts. 
      TBD if to use mutex instead */
   X_NDS_OS_Enter_Critical ();
   if (waiting_for_cmd_exit)
   {
      waiting_for_cmd_exit = NSKM_FALSE;
      command_complete_reason = NSK_REASON_RESET_TERM_MASK;
      #ifdef NSKM_DEBUG_OUTPUT_ON
      cmd_sync_sem_rel_cnt++;
      #endif
      X_NDS_OS_Exit_Critical ();
      (void) X_NDS_OS_ReleaseSemaphore (nskm_ldi_cmd_sync_sem);
      status = NSKM_STATUS_OK;
   }
   else
   {
      X_NDS_OS_Exit_Critical ();
      status = NSKM_STATUS_FAILED;
      
      #ifdef NSKM_DEBUG_OUTPUT_ON
      NSKM_DebugPrintf ("NSKMLDI_ReleaseBlockedCommand: CHEATING!! ILLEGAL USE OF RESET BY-PASS");
      #endif
   }
   
   return status;
}

/* ---------------------------------------------------------------------------------------------- */

unsigned int NSKMLDI_ReadData (NSK2HDI_HANDLE 	nsk_handle,
                               unsigned int		offset,
                               unsigned int   	data_length,
                               unsigned char 	*data)
{
   NSK2HDI_STATUS ldi_status;
   
   ldi_status = Nsk2hdi_NskDevice_Read8(nsk_handle, offset, data_length, data);
   
   #ifdef NSKM_DEBUG_LDI_TRACE
   {
      char const text[] = "NSKMLDI_ReadData:      data";
      NSKM_DebugPrintf ("%-22.17s off=%X, len=%u, stat=%u", 
         text, offset, data_length, ldi_status);
      if (ldi_status == NSK2HDI_STATUS_OK)
      {
         NSKM_DebugPrintArray (text, data, data_length);
      }
   }
   #endif

   return LdiToNskmError (ldi_status);
}                       

/* ---------------------------------------------------------------------------------------------- */

unsigned int NSKMLDI_WriteData (NSK2HDI_HANDLE      nsk_handle,
                                unsigned int        offset,
                                unsigned int        data_length,
                                unsigned char const	*data)
{
   NSK2HDI_STATUS ldi_status;

   /* Note that there is no software check for illegal access. NSK2 will generate interrupt on 
      illegal access and it is important that the low-level driver provide a means to log and 
      report this event */
   ldi_status = Nsk2hdi_NskDevice_Write8(nsk_handle, offset, data_length, data);
   
   #ifdef NSKM_DEBUG_LDI_TRACE
   {
      char const text[] = "NSKMLDI_WriteData:     data";
      NSKM_DebugPrintf ("%-22.18s off=%X, len=%u, stat=%u", 
                        text, offset, data_length, ldi_status);
      if (ldi_status == NSK2HDI_STATUS_OK)
      {
         NSKM_DebugPrintArray (text, data, data_length);
      }
   }
   #endif

   return LdiToNskmError (ldi_status);
}                        

/* ---------------------------------------------------------------------------------------------- */

unsigned int NSKMLDI_WriteRegister (NSK2HDI_HANDLE      nsk_handle,
                                    unsigned int        offset,
                                    unsigned int        data_length,
                                    unsigned long const *data)
{
   NSK2HDI_STATUS ldi_status;
   
   /* Note that there is no software check for illegal access. NSK2 will generate interrupt on 
      illegal access and it is important that the low-level driver provide a means to log and 
      report this event */
   ldi_status = Nsk2hdi_NskDevice_Write32(nsk_handle, offset, data_length, data);
   
   #ifdef NSKM_DEBUG_LDI_TRACE
   NSKM_DebugPrintf ("NSKMLDI_WriteRegister: off=%X, len=%u, stat=%u", 
                     offset, data_length, ldi_status);
   if (ldi_status == NSK2HDI_STATUS_OK)
   {
      unsigned int i;
      for (i = 0; i < data_length; ++i)
      {
         NSKM_DebugPrintf ("NSKMLDI_WriteRegister: data[%d]=%08lX", i, data[i]);
      }
   }
   #endif
   
   return LdiToNskmError (ldi_status);
}                          

/* ---------------------------------------------------------------------------------------------- */

unsigned int NSKMLDI_ReadRegister (NSK2HDI_HANDLE	nsk_handle,
                                   unsigned int   	offset,
                                   unsigned int   	data_length,
                                   unsigned long 	*data)
{
   NSK2HDI_STATUS ldi_status;
   
   ldi_status = Nsk2hdi_NskDevice_Read32(nsk_handle, offset, data_length, data);

   #ifdef NSKM_DEBUG_LDI_TRACE
   NSKM_DebugPrintf ("NSKMLDI_ReadRegister:  off=%X, len=%u, stat=%u", 
                     offset, data_length, ldi_status);
   if (ldi_status == NSK2HDI_STATUS_OK)
   {
      unsigned int i;
      for (i = 0; i < data_length; ++i)
      {
         NSKM_DebugPrintf ("NSKMLDI_ReadRegister:  data[%d]=%08lX", i, data[i]);
      }
   }
   #endif

   return LdiToNskmError (ldi_status);
}                         

/* ---------------------------------------------------------------------------------------------- */

void NSKMLDI_NskEvenCallback (NSK2HDI_HANDLE NSK_handle, void *cookie, NDS_ULONG reason, NDS_ULONG acpuError)
{

     #ifdef NSKM_DEBUG_OUTPUT_ON
     /*NSKM_DebugPrintf ("NSKMLDI_NskEvenCallback: reason = %04x, acpuError = %04x", reason, acpuError); */
	 #endif

    if(reason & NSK2_INTERRUPT_ASYNC_EVENT_FLAG) {

		nskmldi_notify_event(NSK_handle);
	}
  
	if( (reason & NSK2_INTERRUPT_COMMAND_EXIT_FLAG) || (reason & NSK2_INTERRUPT_KTE_VALID_FLAG) ||
		(reason & NSK2_INTERRUPT_HANG_FLAG) || (reason & NSK2_INTERRUPT_ILLEGAL_COMMAND_FLAG) || 
		(reason & NSK2_INTERRUPT_RESET_FLAG) ) {

		if (waiting_for_reset_exit)
	   {
		  waiting_for_reset_exit = NSKM_FALSE;      
		  command_complete_reason = reason;
		  (void) X_NDS_OS_ReleaseSemaphore (nskm_ldi_reset_sync_sem); 
	   }
	   else
	   {
		  /* This flag is checked by both this routine and the routine to release a blocked command. 
			 In theory, this should be thread-safe. In practice, the two should not coincide. Playing on 
			 the safe side...NDS OS critical section is often implemented by disabling interrupts. 
			 TBD if to use mutex instead */
		  X_NDS_OS_Enter_Critical ();
		  if (waiting_for_cmd_exit)
		  {
			 waiting_for_cmd_exit = NSKM_FALSE;
			 command_complete_reason = reason;
			 command_complete_error = acpuError;

             #ifdef NSKM_DEBUG_OUTPUT_ON
			 cmd_sync_sem_rel_cnt++;
			 #endif
			 X_NDS_OS_Exit_Critical ();         
			 (void) X_NDS_OS_ReleaseSemaphore (nskm_ldi_cmd_sync_sem); 
		  }
		  else
		  {
			 X_NDS_OS_Exit_Critical ();         
			 unexpected_cmd_exit_cnt++;           
		  }
	   }
	}

}

/* ---------------------------------------------------------------------------------------------- */

static unsigned int NSKMLDI_ExecuteCmd (NSK2HDI_HANDLE  nsk_handle, 
                                        unsigned long   command, 
                                        unsigned long   control, 
                                        unsigned char 	const *input_data,
                                        unsigned int    data_length,
                                        unsigned int    memory_offset)
{
   NSK2HDI_STATUS ldi_status;

   #ifdef NSKM_LDI_EXEC_LOGGING   
   NSKM_RecordExecStart (&ldi_exec_log_entry, command);
   #endif

   ldi_status = Nsk2hdi_NskDevice_ExecuteCmd(nsk_handle, command, control, memory_offset, data_length, input_data);
 
   #ifdef NSKM_DEBUG_LDI_TRACE
   {
      char const text[] = "NSKMLDI_ExecuteCmd:    data";
      NSKM_DebugPrintf ("%-22.19s cmd=%lX, ctrl=%lX, dlen=%u, off=%X, cnt=[%lX,%lX,%lX,%lX] stat=%u",
                        text, command, control, data_length, memory_offset, unexpected_cmd_exit_cnt, 
						cmd_sync_sem_rqst_cnt, cmd_sync_sem_rel_cnt, flush_cnt, ldi_status);
      if (ldi_status == NSK2HDI_STATUS_OK)
      {
         NSKM_DebugPrintArray (text, input_data, data_length);
      }
   }
   #endif

   return LdiToNskmError (ldi_status);
}                          

/* ---------------------------------------------------------------------------------------------- */

static unsigned int LdiToNskmError (NSK2HDI_STATUS ldi_status)
{
   if (ldi_status == NSK2HDI_STATUS_OK)
   {
      return NSKM_STATUS_OK;
   }
   else
   {
      return NSKM_STATUS_FAILED;   
   }
}

/* ---------------------------------------------------------------------------------------------- */

unsigned int NSKMLDI_NskOpen(NSK2HDI_DEVICE_ID Nsk_ID, NSK2HDI_HANDLE *Nsk_handle)
{
	NSK2HDI_STATUS ldi_status = NSK2HDI_STATUS_OK;

	ldi_status = Nsk2hdi_NskDevice_Open(Nsk_ID, Nsk_handle);

	return LdiToNskmError (ldi_status);
}

/* ---------------------------------------------------------------------------------------------- */

unsigned int NSKMLDI_NskRegisterEventCB(NSK2HDI_HANDLE Nsk_handle, HDINSK2_NSKEVENT_CB_FN *cb_routine, void *cookie)
{
	NSK2HDI_STATUS ldi_status = NSK2HDI_STATUS_OK;

	ldi_status = Nsk2hdi_NskDevice_RegisterEventCB(Nsk_handle, cb_routine, cookie);

	return LdiToNskmError (ldi_status);
}

/* ---------------------------------------------------------------------------------------------- */

unsigned int NSKMLDI_GetVtable(void)
{
	NSK2HDI_STATUS ldi_status = NSK2HDI_STATUS_OK;

	NSK2HDI_GetVtable(&nskm_vtable); /* Obtain the vtable */

	return LdiToNskmError (ldi_status);
}

/* ---------------------------------------------------------------------------------------------- */
