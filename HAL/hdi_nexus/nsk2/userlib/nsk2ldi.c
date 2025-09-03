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
=  Project Name 		:	NSK2 
=  Task/Module Name		:	NSK2 Low Level Drivers
=  File Name			:	nsk2ldi.c
=  Author				:	Zvika Naparstek
=  Creation Date		:	September 2010
=
=  Description			:	This file contains the Low Level Drivers for NSK2
=
============================================================================*/
#include <stdio.h>
#include <string.h>
#include "ndstypes.h"
#include "nsk2hdi.h"
#include "nsk2ldi.h"
/*
#include "nsk2hal.h"
*/

HDINSK2_NSKEVENT_CB_FN * NskEventCB = NULL;

NSK2HDI_HANDLE harm_nsk_handle;
 

/***************************************************************************
* Function name		: HALNskEventCB
* Description	    : 
* Return type		: void 
* Argument			: NSK2HDI_HANDLE NSK_handle
* Argument			: void *cookie
***************************************************************************/
void HALNskEventCB(NSK2HDI_HANDLE NSK_handle, void *cookie)
{
	NDS_ULONG acpuError, reason;
	NDS_ULONG mask;

/*	printf("************Enter HALNskEventCB(): At line %d of %s \n", __LINE__,__FILE__);	*/

	NSK2HAL_NskDevice_Read32(NSK_handle, NSK2_ACPUINT_REGISTER, 1, &reason);

	/* By writing with bits set, we clear the interrupt */
    reason &= NSK2_INTERRUPT_KTE_VALID_FLAG |
			  NSK2_INTERRUPT_HANG_FLAG | NSK2_INTERRUPT_RESET_FLAG |
			  NSK2_INTERRUPT_ILLEGAL_ACCESS_FLAG | NSK2_INTERRUPT_ILLEGAL_COMMAND_FLAG |
			  NSK2_INTERRUPT_ASYNC_EVENT_FLAG | NSK2_INTERRUPT_COMMAND_EXIT_FLAG;

	/* Clear all interrupts that we just captured */
	NSK2HAL_NskDevice_Write32(NSK_handle, NSK2_ACPUINT_REGISTER, 1, &reason);

	NSK2HAL_NskDevice_Read32(NSK_handle, NSK2_ACPUERROR_REGISTER, 1, &acpuError);
	
	mask = ( 1U<<31) | NSK2_INTERRUPT_KTE_VALID_FLAG | NSK2_INTERRUPT_HANG_FLAG | 
						   NSK2_INTERRUPT_ILLEGAL_COMMAND_FLAG | NSK2_INTERRUPT_ASYNC_EVENT_FLAG | 
						   NSK2_INTERRUPT_COMMAND_EXIT_FLAG;

	NSK2HAL_NskDevice_Write32(NSK_handle, NSK2_ACPUINT_REGISTER, 1, &mask);

	if(NskEventCB)
		NskEventCB(NSK_handle, cookie, reason, acpuError);

}

/***************************************************************************
* Function name		: NSK2HDI_NskDevice_Open
* Description	    : 
* Return type		: NSK2HDI_STATUS 
* Argument			: NSK2HDI_DEVICE_ID     Nsk_ID
* Argument			: NSK2HDI_HANDLE       *Nsk_handle
***************************************************************************/
NSK2HDI_STATUS Nsk2hdi_NskDevice_Open (NSK2HDI_DEVICE_ID Nsk_ID, NSK2HDI_HANDLE  *Nsk_handle)
{
	NSK2HDI_STATUS	status = NSK2HDI_STATUS_OK;

	NDS_ULONG		mask = ( 1U<<31) | NSK2_INTERRUPT_KTE_VALID_FLAG | NSK2_INTERRUPT_HANG_FLAG | 
						   NSK2_INTERRUPT_ILLEGAL_COMMAND_FLAG | NSK2_INTERRUPT_ASYNC_EVENT_FLAG | 
						   NSK2_INTERRUPT_COMMAND_EXIT_FLAG;


	status = NSK2HAL_NskDevice_Open(Nsk_ID, Nsk_handle);

	printf("NSK2HAL_NskDevice_Open: Nsk_ID = %d, Nsk_handle = %p, return status = %x\n", Nsk_ID, *Nsk_handle, status);

	if(status == NSK2HDI_STATUS_OK) {

		/* for harmonizer usage */
		/*
		harm_nsk_handle = *Nsk_handle;
		*/

		status = NSK2HAL_NskDevice_RegisterEventCB(*Nsk_handle, HALNskEventCB, NULL);

		if(status == NSK2HDI_STATUS_OK) {
			
			/* unmask all interrupts */
			
		NSK2HAL_NskDevice_Write32(*Nsk_handle, NSK2_ACPUINT_REGISTER, 1, &mask);
		}
	}

	return status;
}

/***************************************************************************
* Function name		: NSK2HDI_NskDevice_Close
* Description	    : 
* Return type		: NSK2HDI_STATUS
* Argument			: NSK2HDI_HANDLE NSK_handle
***************************************************************************/
NSK2HDI_STATUS Nsk2hdi_NskDevice_Close (NSK2HDI_HANDLE Nsk_handle)
{
	
	NDS_ULONG mask = ( 1U<<31);

	/* disable all interrupts */
	NSK2HAL_NskDevice_Write32(Nsk_handle, NSK2_ACPUINT_REGISTER, 1, &mask);


	return NSK2HAL_NskDevice_Close(Nsk_handle);
}

/***************************************************************************
* Function name		: NSK2HDI_NskDevice_Read8	
* Description	    : 
* Return type		: NSK2HDI_STATUS
* Argument			: NSK2HDI_HANDLE	Nsk_handle
* Argument			: NDS_ULONG			register_offset
* Argument			: NDS_ULONG			data_size
* Argument			: NDS_UBYTE			*data
***************************************************************************/
NSK2HDI_STATUS Nsk2hdi_NskDevice_Read8 (NSK2HDI_HANDLE      Nsk_handle, 
                                         NDS_ULONG		register_offset,
                                         NDS_ULONG		data_size,
                                         NDS_UBYTE		*data)
{
	return NSK2HAL_NskDevice_Read8(Nsk_handle, register_offset, data_size, data);
}

/***************************************************************************
* Function name		: NSK2HDI_NskDevice_Write8 
* Description	    : 
* Return type		: NSK2HDI_STATUS 
* Argument			: NSK2HDI_HANDLE	Nsk_handle
* Argument			: NDS_ULONG			register_offset
* Argument			: NDS_ULONG			data_size
* Argument			: const NDS_UBYTE	*data
***************************************************************************/
NSK2HDI_STATUS Nsk2hdi_NskDevice_Write8 (NSK2HDI_HANDLE     Nsk_handle, 
                                          NDS_ULONG         register_offset,
                                          NDS_ULONG         data_size,
                                          const NDS_UBYTE	*data)
{
	return NSK2HAL_NskDevice_Write8(Nsk_handle, register_offset, data_size, data);
}

/***************************************************************************
* Function name		: NSK2HDI_NskDevice_Read32 
* Description	    : 
* Return type		: NSK2HDI_STATUS
* Argument			: NSK2HDI_HANDLE	Nsk_handle
* Argument			: NDS_ULONG			register_offset
* Argument			: NDS_ULONG			data_size
* Argument			: NDS_ULONG			*data
***************************************************************************/
NSK2HDI_STATUS Nsk2hdi_NskDevice_Read32 (NSK2HDI_HANDLE     Nsk_handle, 
                                          NDS_ULONG			register_offset,
                                          NDS_ULONG			data_size,
                                          NDS_ULONG			*data)
{
	return NSK2HAL_NskDevice_Read32(Nsk_handle, register_offset, data_size, data);
}

/***************************************************************************
* Function name		: NSK2HDI_NskDevice_Write32
* Description	    : 
* Return type		: NSK2HDI_STATUS 
* Argument			: NSK2HDI_HANDLE	Nsk_handle
* Argument			: NDS_ULONG			register_offset
* Argument			: NDS_ULONG			data_size
* Argument			: const NDS_ULONG	*data
***************************************************************************/
NSK2HDI_STATUS Nsk2hdi_NskDevice_Write32 (NSK2HDI_HANDLE     Nsk_handle, 
										   NDS_ULONG        register_offset,
                                           NDS_ULONG        data_size,
                                           const NDS_ULONG	*data)
{
	return NSK2HAL_NskDevice_Write32(Nsk_handle, register_offset, data_size, data);
}

/***************************************************************************
* Function name		: NSK2HDI_NskDevice_ExecuteCmd
* Description	    : 
* Return type		: NSK2HDI_STATUS 
* Argument			: NSK2HDI_HANDLE	Nsk_handle
* Argument			: NDS_ULONG         command
* Argument			: NDS_ULONG		    control
* Argument			: NDS_ULONG         register_offset
* Argument			: NDS_ULONG         data_size
* Argument			: const NDS_UBYTE	*data
***************************************************************************/
NSK2HDI_STATUS Nsk2hdi_NskDevice_ExecuteCmd (NSK2HDI_HANDLE     Nsk_handle,
                                              NDS_ULONG          command,  
                                              NDS_ULONG		     control,  
                                              NDS_ULONG          register_offset,
                                              NDS_ULONG          data_size,  
                                              const NDS_UBYTE	 *data)
{

	NSK2HDI_STATUS status = NSK2HDI_STATUS_OK;
	
	if(data_size)
		status = NSK2HAL_NskDevice_Write8 ( Nsk_handle, register_offset, data_size, data );

	status |= NSK2HAL_NskDevice_Write32 ( Nsk_handle, NSK2_ACPUCTRLBLOCK_REGISTER, 1, &control );
    
	status |= NSK2HAL_NskDevice_Write32 ( Nsk_handle, NSK2_ACPUCMD_REGISTER, 1, &command );

	return status;
}

/***************************************************************************
* Function name		: NSK2HDI_NskDevice_RegisterEventCB
* Description	    : 
* Return type		: NSK2HDI_STATUS
* Argument			: NSK2HDI_HANDLE            Nsk_handle
* Argument			: HDINSK2_NSKEVENT_CB_FN	*cb_routine
* Argument			: void						*cookie
***************************************************************************/
NSK2HDI_STATUS Nsk2hdi_NskDevice_RegisterEventCB ( NSK2HDI_HANDLE            Nsk_handle, 
                                                            HDINSK2_NSKEVENT_CB_FN		cb_routine, 
                                                   void						*cookie)
{
	if(!NskEventCB)
		NskEventCB = cb_routine;

	return NSK2HDI_STATUS_OK;
}

/***************************************************************************
* Function name		: NSK2HDI_NskDevice_AcknowledgeKte
* Description	    : 
* Return type		: NSK2HDI_STATUS
* Argument			: NSK2HDI_HANDLE Nsk_handle
***************************************************************************/
NSK2HDI_STATUS Nsk2hdi_NskDevice_AcknowledgeKte(NSK2HDI_HANDLE Nsk_handle)
{
	return NSK2HAL_NskDevice_AcknowledgeKte(Nsk_handle);
}

/***************************************************************************
* Function name		: NSK2HDI_NskDevice_BasicInitializationComplete
* Description	    : 
* Return type		: NSK2HDI_STATUS
* Argument			: NSK2HDI_HANDLE Nsk_handle
***************************************************************************/
NSK2HDI_STATUS Nsk2hdi_NskDevice_BasicInitializationComplete( NSK2HDI_HANDLE Nsk_handle, NDS_ULONG stage)
{

	return NSK2HAL_NskDevice_BasicInitializationComplete(Nsk_handle, stage);
}
