/*============================================================================
=  Copyright (c) 1995 - 2005 : NDS Limited
=
=  P R O P R I E T A R Y	&	 C O N F I D E N T I A L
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
=  Project Name 		:	NSK 
=  Task/Module Name		:	NSK Low Level Drivers
=  File Name			:	nskldi.c
=  Author				:	Josh Kamins
=  Creation Date		:	25 March 2005
=
=  Description			:	This file contains the Low Level Drivers for NSK
=
============================================================================*/

#define C_NSKLDI

#include <string.h>
#include "porting.h"
#include "xporting.h"

#ifdef MODULE_QC_LDI
#include "XDFG_nskldi.h"
#else
#include "nskldi.h"
#endif

#ifdef MODULE_QC_HAL
#include "XDFG_nskhal.h"
#else
#include "nskhal.h"
#endif


/*#include "umdrv.h" */
#include <sys/ioctl.h>

const char _nskldi_RcsId[] = "@@NSKLDI@ObjectNSK@" NSKLDI_VERSION_STR" "BUILD_DATE"@";

/***************************************************/
/***************************************************/
/* 				Register Types					   */
#define NSK_COMMAND_REGISTER	BCMD_NSK_ERROR1_REG_COMMAND_REG                  
#define NSK_ERROR_REGISTER			BCMD_NSK_ERROR1_REG_COMMAND_REG                 
#define NSK_WARNING_REGISTER	BCMD_NSK_WARNING_REG_CLEAR_WARNING_REG           
#define NSK_INTERRUPT_REGISTER	BCMD_NSK_INTERRUPT_REG_CLEAR_INTERRUPT_REG       
#define NSK_STATUS_REGISTER		BCMD_NSK_STATUS_REG_RESERVED_REG                 
#define NSK_CONTROL_REGISTER		BCMD_NSK_CONTROL_REG_CONTROL_REG                 
#define NSK_DATA_INOUT_REGISTER BCMD_NSK_IO_REG_IO_REG     


/* Comments for variables */
static volatile int				current_stage, stage_processed;
static NSK_CMD_BLOCK	*nsk_cmd_pipe_ptr;
static unsigned short	pipeline_status;

static NSK_INFO_REGS    pipe_chk_info;
unsigned int     InterruptFlag = 0;


static unsigned short HDI_ExecutePLCmd (unsigned long instance, NSK_CMD_BLOCK *nsk_cmd);


/* Semaphore for Pipeline and Execute Routines*/
static void *SVPHDI_CMD_Wait_sem;

unsigned short SVPHDI_Init ( unsigned long instance )
{
	unsigned short	status;

    status = X_NDS_OS_CreateSemaphore (&SVPHDI_CMD_Wait_sem, 0);

	return(status);
}

void HALHDI_InitSVP_HW ( unsigned long instance )
{
	unsigned short	status;
	unsigned long	interrupt_set;
  
	interrupt_set = NSK_INTERRUPT_MASKING | NSK_INTERRUPT_BAD_REG_ACC_FLAG |
					NSK_INTERRUPT_TIMER_FLAG | NSK_INTERRUPT_NSK_SECTION_FLAG |
					NSK_INTERRUPT_CMD_COMPLETE_FLAG;

#ifdef MODULE_QC_HAL
	status = DFG_HDIHAL_WriteNSKReg ( instance, NSK_INTERRUPT_REGISTER, NSK_INTERRUPT_SIZE, 
							&interrupt_set );
#else
	status = HDIHAL_WriteNSKReg ( instance, NSK_INTERRUPT_REGISTER, NSK_INTERRUPT_SIZE, 
							&interrupt_set );
#endif

#ifdef MODULE_QC_LDI
	DFG_HDISVP_InitSVP_HW();
#else
	HDISVP_InitSVP_HW();
#endif
}

unsigned short  SVPHDI_ReadInfoNSK (unsigned long instance, unsigned char info_type, NSK_INFO_REGS *info_out)
{
    NSK_INFO_REGS local_info_regs;

    if ( instance != 0)
    {
        return(NSK_INVALID_INSTANCE);
    }

	if ( info_out == NULL) 
	{
		return(NSK_STATUS_ERROR);
	}

	if (info_type & 0xf0)
	{
		return(NSK_INVALID_INFO_TYPE);
	}

    memset(((void *) &local_info_regs), 0, sizeof local_info_regs);

    memset(info_out, 0, sizeof(local_info_regs));

    if (info_type & NSK_ERR_FLAG)
	{
#ifdef MODULE_QC_HAL
        DFG_HDIHAL_ReadNSKReg ( instance, NSK_ERROR_REGISTER, NSK_ERROR_SIZE, 
							local_info_regs.err );
#else
        HDIHAL_ReadNSKReg ( instance, NSK_ERROR_REGISTER, NSK_ERROR_SIZE, 
							local_info_regs.err );
#endif
        memcpy (info_out->err, (&local_info_regs.err), sizeof(local_info_regs.err));
	}

    if (info_type & NSK_WARNING_FLAG)
	{
#ifdef MODULE_QC_HAL
       DFG_HDIHAL_ReadNSKReg ( instance, NSK_WARNING_REGISTER, NSK_WARNING_SIZE, 
							&local_info_regs.warning );
#else
       HDIHAL_ReadNSKReg ( instance, NSK_WARNING_REGISTER, NSK_WARNING_SIZE, 
							&local_info_regs.warning );
#endif
       info_out->warning = local_info_regs.warning;
	}
    if (info_type & NSK_STATUS_FLAG)
	{
#ifdef MODULE_QC_HAL
        DFG_HDIHAL_ReadNSKReg ( instance, NSK_STATUS_REGISTER, NSK_STATUS_SIZE, 
							local_info_regs.status );
#else
        HDIHAL_ReadNSKReg ( instance, NSK_STATUS_REGISTER, NSK_STATUS_SIZE, 
							local_info_regs.status );
#endif
        memcpy (info_out->status, (&local_info_regs.status),
                    sizeof(local_info_regs.status));
	}
    if (info_type & NSK_CTRL_FLAG)
	{
#ifdef MODULE_QC_HAL
        DFG_HDIHAL_ReadNSKReg ( instance, NSK_CONTROL_REGISTER, NSK_CTRL_SIZE, 
							&local_info_regs.ctrl_out );
#else
        HDIHAL_ReadNSKReg ( instance, NSK_CONTROL_REGISTER, NSK_CTRL_SIZE, 
							&local_info_regs.ctrl_out );
#endif
        info_out->ctrl_out = local_info_regs.ctrl_out;
	}


    return(NSK_STATUS_OK);
}

unsigned short SVPHDI_PipelineCmds (unsigned long instance, NSK_CMD_BLOCK *nsk_cmd_pipe,
                                    int *number_of_stages)
{
unsigned short		status;



	/* Need for error indication */
	stage_processed		= 1;
	status  = NSK_STATUS_OK;



	if (instance != 0)
	{
        status = NSK_INVALID_INSTANCE;
	}

    if (number_of_stages == NULL				  ||
		*number_of_stages > NSK_MAX_PIPELINE_CMDS || 
		*number_of_stages <= 0		)
	{
        status = NSK_MAX_PIPELINE_EXCEED;
	}


	if ( nsk_cmd_pipe == NULL )
	{
        status = NSK_STATUS_ERROR;
	}


    if ( status == NSK_STATUS_OK )
	{

		current_stage		= *number_of_stages;
		nsk_cmd_pipe_ptr	= nsk_cmd_pipe;
		pipeline_status		= NSK_STATUS_OK;


		status = HDI_ExecutePLCmd( instance, nsk_cmd_pipe_ptr);

		/* If execute first pipepline command wait for pipeline*/
		if (status == NSK_STATUS_OK)
		{
			/* wait for pipeline to complete  */
            X_NDS_OS_RequestSemaphore (SVPHDI_CMD_Wait_sem);

			
			if ( current_stage == 0)
			{
				/* success during pipeline command */
				*number_of_stages = 0;
			}
			else
			{
				/* Failure during any pipline command but the first*/
				status			  = pipeline_status;
				*number_of_stages = stage_processed;
			}
		}
		else
		{
				/* Failed on the first pipepline cmd */
				*number_of_stages = stage_processed;
		}
	}
	else
	{
		/* If error on input data, return failure stage of 1. */
		if (number_of_stages != NULL) 
		{
			*number_of_stages = 1;
		}
	}

	return(status);
}


unsigned short SVPHDI_ExecuteCmd (unsigned long instance, NSK_CMD_BLOCK *nsk_cmd)
{
unsigned short	status;
int				int_data_len;

    status = NSK_STATUS_OK;

	if (instance != 0)
	{
        status = NSK_INVALID_INSTANCE;
	}

	if ( nsk_cmd == NULL )
	{
        status = NSK_STATUS_ERROR;
	}
	else
	{
		if (nsk_cmd->data_length > NSK_MAX_DATA)
		{
			status = NSK_INVALID_LENGTH_REQUEST;
		}
	}

	if (status == NSK_STATUS_OK)
	{
		if (nsk_cmd->command != FLUSH) 
		{
			/* IF read or RW command, used to return read data in interrupt */
			current_stage = 0;
			nsk_cmd_pipe_ptr = nsk_cmd;
		}
		
		switch(nsk_cmd->direction)
		{
			case NSK_WRITE_CMD:
			case NSK_RW_CMD:
				if ( (nsk_cmd->data_length > 0) && (nsk_cmd->data != NULL) )
				{
					int_data_len = nsk_cmd->data_length;
				}
				else
				{
					status = NSK_STATUS_ERROR;
				}
				break;

			case NSK_READ_CMD:
				if ((nsk_cmd->data_length > 0) && (nsk_cmd->data != NULL)) 
				{
					int_data_len = 0;
				}
				else
				{
					status = NSK_STATUS_ERROR;
				}
				break;

			case NSK_NODATA_CMD:
					int_data_len = 0;
				break;

			default:
				status = NSK_STATUS_ERROR;
				break;
		}

	}



    if ( status == NSK_STATUS_OK )
	{
		
#ifdef MODULE_QC_HAL
        status = DFG_HDIHAL_WriteNSKReg ( instance, NSK_CONTROL_REGISTER, NSK_CTRL_SIZE, 
							&nsk_cmd->control );
#else
        status = HDIHAL_WriteNSKReg ( instance, NSK_CONTROL_REGISTER, NSK_CTRL_SIZE, 
							&nsk_cmd->control );
#endif
		if (int_data_len > 0)
		{
#ifdef MODULE_QC_HAL
			status = DFG_HDIHAL_WriteNSKData ( instance, NSK_DATA_INOUT_REGISTER, int_data_len, 
								 nsk_cmd->data );
#else
			status = HDIHAL_WriteNSKData ( instance, NSK_DATA_INOUT_REGISTER, int_data_len, 
								 nsk_cmd->data );
#endif
		}
#ifdef MODULE_QC_HAL
        status = DFG_HDIHAL_WriteNSKReg ( instance, NSK_COMMAND_REGISTER, NSK_CMD_SIZE, 
							&nsk_cmd->command );
#else
        status = HDIHAL_WriteNSKReg ( instance, NSK_COMMAND_REGISTER, NSK_CMD_SIZE, 
							&nsk_cmd->command );
#endif

		
	}

	return(status);
}

/*************************************************************************************/
/*   Due to the fact that the calls to execute a command in the intrrupt routine	 */
/*   can't be a blocking call, HDI_ExecutePLCmd is used by Pipeline to execute    */
/*	 a command.	The actual read from NSK is done in the context of the interrupt     */

static unsigned short HDI_ExecutePLCmd (unsigned long instance, NSK_CMD_BLOCK *nsk_cmd)
{
int				int_data_len;
unsigned short	status;



    status = NSK_STATUS_OK;

	if (nsk_cmd->data_length > NSK_MAX_DATA)
	{
        return (NSK_INVALID_LENGTH_REQUEST);
	}


	switch(nsk_cmd->direction)
	{
		case NSK_WRITE_CMD:
		case NSK_RW_CMD:
			if ( (nsk_cmd->data_length > 0) && (nsk_cmd->data != NULL) )
			{
				int_data_len = nsk_cmd->data_length;
			}
			else
			{
				status = NSK_STATUS_ERROR;
			}
			break;

		case NSK_READ_CMD:
			if ((nsk_cmd->data_length > 0) && (nsk_cmd->data != NULL)) 
			{
				int_data_len = 0;
			}
			else
			{
				status = NSK_STATUS_ERROR;
			}
			break;

		case NSK_NODATA_CMD:
				int_data_len = 0;
			break;

		default:
			status = NSK_STATUS_ERROR;
			break;
	}


    if ( status == NSK_STATUS_OK )
	{
#ifdef MODULE_QC_HAL
        status = DFG_HDIHAL_WriteNSKReg ( instance, NSK_CONTROL_REGISTER, NSK_CTRL_SIZE, 
							&nsk_cmd->control );
#else
        status = HDIHAL_WriteNSKReg ( instance, NSK_CONTROL_REGISTER, NSK_CTRL_SIZE, 
							&nsk_cmd->control );
#endif
		if (int_data_len > 0) 
		{
#ifdef MODULE_QC_HAL
        status = DFG_HDIHAL_WriteNSKData ( instance, NSK_DATA_INOUT_REGISTER, int_data_len, 
							 nsk_cmd->data );
#else
        status = HDIHAL_WriteNSKData ( instance, NSK_DATA_INOUT_REGISTER, int_data_len, 
							 nsk_cmd->data );
#endif
		}
#ifdef MODULE_QC_HAL
        status = DFG_HDIHAL_WriteNSKReg ( instance, NSK_COMMAND_REGISTER, NSK_CMD_SIZE, 
							&nsk_cmd->command );
#else
        status = HDIHAL_WriteNSKReg ( instance, NSK_COMMAND_REGISTER, NSK_CMD_SIZE, 
							&nsk_cmd->command );
#endif
	}

	return(status);
}

unsigned short SVPHDI_ReadNSKData (unsigned long instance, unsigned char *data, int len)
{

	unsigned short		status;

	status = NSK_STATUS_OK;

	if( instance != SVP_DEFAULT_INSTANCE)
	{
        status = NSK_INVALID_INSTANCE;
	}
	else
	{
		if( data == NULL )
		{
       		status = NSK_STATUS_ERROR;
		} 
		else	
		{
			if ( (len > 0) && (len <= NSK_MAX_DATA) )
	{
#ifdef MODULE_QC_HAL
		status = DFG_HDIHAL_ReadNSKData ( instance, NSK_DATA_INOUT_REGISTER, len,  data );
#else
		status = HDIHAL_ReadNSKData ( instance, NSK_DATA_INOUT_REGISTER, len,  data );
#endif
			}
			else
			{
				status = NSK_INVALID_LENGTH_REQUEST;
			}
		}
	}
	return(status);
	
}

/****************************************************************************/
/****************************************************************************/
/*           The following drivers are for chip simulation purposes         */

unsigned short HALHDI_InterruptServiceRoutine (unsigned long instance, unsigned long interrupt_source)
{
	unsigned long warnings_reg;
	unsigned long tmp_timer_flag;

    tmp_timer_flag = 0;
    warnings_reg   = 0;

    if ( instance != 0)
    {
        return(NSK_INVALID_INSTANCE);
    }

    /* By writing with bits set, we clear the interrupt */
    interrupt_source &= NSK_INTERRUPT_CMD_COMPLETE_FLAG | NSK_INTERRUPT_NSK_SECTION_FLAG |
					   NSK_INTERRUPT_TIMER_FLAG | NSK_INTERRUPT_BAD_REG_ACC_FLAG;

	/* Clear all interrupts that we just captured */
	/* May need to move this to the end of routine*/
#ifdef MODULE_QC_HAL
   DFG_HDIHAL_WriteNSKReg (instance, NSK_INTERRUPT_REGISTER, NSK_INTERRUPT_SIZE, &interrupt_source);
#else
   HDIHAL_WriteNSKReg (instance, NSK_INTERRUPT_REGISTER, NSK_INTERRUPT_SIZE, &interrupt_source);
#endif

   /* get the the secondary reason for the interrupt */
#ifdef MODULE_QC_HAL
   DFG_HDIHAL_ReadNSKReg ( instance, NSK_WARNING_REGISTER, NSK_WARNING_SIZE, &warnings_reg );
#else
   HDIHAL_ReadNSKReg ( instance, NSK_WARNING_REGISTER, NSK_WARNING_SIZE, &warnings_reg );
#endif

   if ( interrupt_source& NSK_INTERRUPT_TIMER_FLAG)
    {

            if (warnings_reg & NSK_PERIOD_KEY_GENERATION)
            {
                /* Set flag to inidicate Period Key Timer Expired */
                tmp_timer_flag = NSK_PERIOD_KEY_GENERATION;
            }
            if (warnings_reg & NSK_ASYNC_TQ_DECREASE)
            {
                /* Set flag to inidicate Time Quality Automatically Decreased */
                tmp_timer_flag |= NSK_ASYNC_TQ_DECREASE;
            }
            if (warnings_reg &  NSK_CRL_GRACE_PERIOD)
            {
                /* Set flag to inidicate CRL Grace Period  */
                tmp_timer_flag |= NSK_CRL_GRACE_PERIOD;
            }
            if (warnings_reg & NSK_ABSOLUTE_TIME_OVERFLOW)
            {
                /* Set flag to inidicate Absolute Time Overflow  */
                tmp_timer_flag |= NSK_ABSOLUTE_TIME_OVERFLOW;
            }
    }

    if (interrupt_source & NSK_INTERRUPT_NSK_SECTION_FLAG	) 
	{
	   if ( !(warnings_reg & NSK_LKGI_UPDATED_FROM_CRL_SECTION) ) 
	   {
			tmp_timer_flag |= NSK_SECTION_TO_SVP_MODE;
	   }
	   else
	   {
        /* Set flag to inidicate GI Updated from CRL Section*/
			tmp_timer_flag |= NSK_LKGI_UPDATED_FROM_CRL_SECTION;
	   }
	}   

	/* Clear warnings here, because HAL may clear input data*/
#ifdef MODULE_QC_HAL
	DFG_HDIHAL_WriteNSKReg (instance, NSK_WARNING_REGISTER, NSK_WARNING_SIZE, &warnings_reg);
#else
	HDIHAL_WriteNSKReg (instance, NSK_WARNING_REGISTER, NSK_WARNING_SIZE, &warnings_reg);
#endif


	if ( interrupt_source & NSK_INTERRUPT_CMD_COMPLETE_FLAG )
	{
		/*********************************************************************************/
		/*********************************************************************************/
		/*                     Command complete processing                               */
		do{

			/* status used for processing and not returned */
			unsigned short status;

#ifdef MODULE_QC_HAL
			DFG_HDIHAL_ReadNSKReg ( instance, NSK_ERROR_REGISTER, NSK_ERROR_SIZE, 
							pipe_chk_info.err );
#else
			HDIHAL_ReadNSKReg ( instance, NSK_ERROR_REGISTER, NSK_ERROR_SIZE, 
							pipe_chk_info.err );
#endif
#ifdef MODULE_QC_HAL
			DFG_HDIHAL_ReadNSKReg ( instance, NSK_WARNING_REGISTER, NSK_WARNING_SIZE, 
							&pipe_chk_info.warning );
#else
			HDIHAL_ReadNSKReg ( instance, NSK_WARNING_REGISTER, NSK_WARNING_SIZE, 
							&pipe_chk_info.warning );
#endif
#ifdef MODULE_QC_HAL
			DFG_HDIHAL_ReadNSKReg ( instance, NSK_STATUS_REGISTER, NSK_STATUS_SIZE, 
							pipe_chk_info.status );
#else
			HDIHAL_ReadNSKReg ( instance, NSK_STATUS_REGISTER, NSK_STATUS_SIZE, 
							pipe_chk_info.status );
#endif
#ifdef MODULE_QC_HAL
	        DFG_HDIHAL_ReadNSKReg ( instance, NSK_CONTROL_REGISTER, NSK_CTRL_SIZE, 
							&pipe_chk_info.ctrl_out );
#else
	        HDIHAL_ReadNSKReg ( instance, NSK_CONTROL_REGISTER, NSK_CTRL_SIZE, 
							&pipe_chk_info.ctrl_out );
#endif

			/* If the command failed, stop processing the pipline */
			if ( ( pipe_chk_info.err[0]  & NSK_GENERAL_ERROR) ||
				 ( pipe_chk_info.warning & 
				   (NSK_OUT_OF_TIME_WINDOW_WARNING		| NSK_INSUFFICIENT_TQ_WARNING	  |
					NSK_INVALID_TIME_GI_WARNING			| NSK_INSUFFICIENT_FP_QUALITY_WARNING |
					NSK_MACROVISION_NOT_SUPPORT_WARNING | NSK_UNSUPPORTED_ESA_WARNING |
					NSK_INVALID_ESA_KEY_WARNING			| NSK_COMMAND_HALTED_WARNING))
				   )
			{
				status = NSK_STATUS_FAILED;
			}
			else
			{
				status = NSK_STATUS_OK;
			}


			/* If stage is zero at this point, it was an execute command */
			if ( current_stage == 0 )
			{
			   HDISVP_Notify_ExecuteComplete (instance, status,  &pipe_chk_info);
			   break;
			}


			/***********************************************************************************/
			/*                  Continue processing if Pipeline command                        */


			if (status != NSK_STATUS_OK)
			{
				/* NSK CMD Failed */
			   pipeline_status = NSK_STATUS_FAILED;
			   X_NDS_OS_ReleaseSemaphore (SVPHDI_CMD_Wait_sem);
			   break;
			}


			if (status == NSK_STATUS_OK) 
			{
				/* NSK CMD Passed */

				if ((nsk_cmd_pipe_ptr->direction & NSK_READ_CMD)	&&
					(nsk_cmd_pipe_ptr->data_length > 0)				&&
						 (nsk_cmd_pipe_ptr->data != NULL) )
				{
				/* Read Command */
#ifdef MODULE_QC_HAL
			        status = DFG_HDIHAL_ReadNSKData ( instance, NSK_DATA_INOUT_REGISTER, 
										nsk_cmd_pipe_ptr->data_length, 
										nsk_cmd_pipe_ptr->data );
#else
			        status = HDIHAL_ReadNSKData ( instance, NSK_DATA_INOUT_REGISTER, 
										nsk_cmd_pipe_ptr->data_length, 
										nsk_cmd_pipe_ptr->data );
#endif
				}
			}

			/* Countdown stage to zero */
			current_stage--;

			/* Release the semaphore if no more stages to execute */
			if ( current_stage == 0 )
			{
			   X_NDS_OS_ReleaseSemaphore (SVPHDI_CMD_Wait_sem);
			   break;
			}


			/* move the pointer to the next command */
			nsk_cmd_pipe_ptr++;

			/* Need for error indication */
			stage_processed++;

			status = HDI_ExecutePLCmd( 0, nsk_cmd_pipe_ptr);
			if (status != NSK_STATUS_OK)
			{
			   pipeline_status = status;
			   X_NDS_OS_ReleaseSemaphore (SVPHDI_CMD_Wait_sem);
			}
		}while(0); /* to allow the use of breaks in the middle of the code */
		
		/*						End of Command Complete								     */
		/*********************************************************************************/
		/*********************************************************************************/
	}

	if ( interrupt_source & (NSK_INTERRUPT_NSK_SECTION_FLAG | NSK_INTERRUPT_TIMER_FLAG) )
	{
		/* Call the Async callback function */
#ifdef MODULE_QC_LDI
		DFG_HDISVP_Notify_AsyncEvent(instance, tmp_timer_flag);
#else
		HDISVP_Notify_AsyncEvent(instance, tmp_timer_flag);
#endif
  }
  

	return(NSK_STATUS_OK);
}


