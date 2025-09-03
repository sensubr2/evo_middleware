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
=  File Name			:	nsk2ldi.h
=  Author				:	Zvika Naparstek
=  Creation Date		:	September 2010
=
=  Description			:	This is the header file for the NSK2 low level drivers
=
============================================================================*/

#if !defined(H_NSK2LDI)
#define H_NSK2LDI
/***************************************************************************/
/***************************************************************************/
/*                    Version Control                                      */

#ifndef strg
	#define strg1(x) #x
	#define strg(x) strg1(x)
#endif


/******************/
/* VER_SOURCE_REL */
/******************/
#define NSK2LDI_SOURCE_REL      1

/****************/
/* VER_CLASS_ID */
/****************/
#define NSK2LDI_CLASS_ID		1

/**************/
/* BUILD_DATE */
/**************/
/* It's created automatically */
#define BUILD_DATE __DATE__" " __TIME__

#define NSK2LDI_VERSION_STR strg(NSK2LDI_CLASS_ID) "." strg(NSK2LDI_SOURCE_REL)


/***************************************************************************/
/***************************************************************************/
#include "ndstypes.h"
#include "nsk2hdi.h"
/* #include "highhdi282.h" */

#define MAX_DATA_SIZE						1024

/* 				ACPU Accessible Registers			*/
#define NSK2_CONFPARAM2_REGISTER			0x0000FDFC
#define NSK2_CONFPARAM1_REGISTER			0x0000FDF8
#define NSK2_CONFBOUND_REGISTER				0x0000FDF4
#define NSK2_CONFEXCEPTMASK_REGISTER		0x0000FDF0
#define NSK2_CONFGENPURB_REGISTER			0x0000FD80
#define NSK2_OTPVALID_REGISTER				0x0000FC78
#define NSK2_PACKVERS_REGISTER				0x0000FC70
#define NSK2_EXCEPTIONPC_REGISTER			0x0000FC6C
#define NSK2_EXCEPTIONCAUSE_REGISTER		0x0000FC68
#define NSK2_EXCEPTIONCOUNT_REGISTER		0x0000FC64
#define NSK2_OTPPUB_REGISTER				0x0000FC54
#define NSK2_GENERALOUTPUT_REGISTER			0x0000FC50
#define NSK2_KTEVALID_REGISTER				0x0000FC4C
#define NSK2_KTESWITCHES_REGISTER			0x0000FC40
#define NSK2_AUTHSTATE_REGISTER				0x0000FC34
#define NSK2_BOOTPERMIT_REGISTER			0x0000FC30
#define NSK2_MATCHPAT_REGISTER				0x0000FC18
#define NSK2_TIMEEVENT_REGISTER				0x0000FC14
#define NSK2_ACPUERROR_REGISTER				0x0000FC10
#define NSK2_ACPUCTRLBLOCK_REGISTER			0x0000FC0C
#define NSK2_ACPUINT_REGISTER				0x0000FC08
#define NSK2_ACPUWARNING_REGISTER			0x0000FC04
#define NSK2_ACPUCMD_REGISTER				0x0000FC00
#define NSK2_MAILBOX_REGISTER				0x00000000

/*				Interrupt bit definitions			*/
#define NSK2_INTERRUPT_MASKING				0x80000000
#define NSK2_INTERRUPT_KTE_VALID_FLAG		0x00000040
#define NSK2_INTERRUPT_HANG_FLAG			0x00000020
#define NSK2_INTERRUPT_RESET_FLAG			0x00000010
#define NSK2_INTERRUPT_ILLEGAL_ACCESS_FLAG	0x00000008
#define NSK2_INTERRUPT_ILLEGAL_COMMAND_FLAG	0x00000004
#define NSK2_INTERRUPT_ASYNC_EVENT_FLAG		0x00000002
#define NSK2_INTERRUPT_COMMAND_EXIT_FLAG	0x00000001

NSK2HDI_STATUS Nsk2hdi_NskDevice_Open (NSK2HDI_DEVICE_ID Nsk_ID, NSK2HDI_HANDLE *Nsk_handle);
NSK2HDI_STATUS Nsk2hdi_NskDevice_Close (NSK2HDI_HANDLE Nsk_handle);
NSK2HDI_STATUS Nsk2hdi_NskDevice_Read8 (NSK2HDI_HANDLE	Nsk_handle, NDS_ULONG register_offset, NDS_ULONG data_size, NDS_UBYTE *data);
NSK2HDI_STATUS Nsk2hdi_NskDevice_Write8 (NSK2HDI_HANDLE Nsk_handle, NDS_ULONG register_offset, NDS_ULONG data_size, const NDS_UBYTE *data);
NSK2HDI_STATUS Nsk2hdi_NskDevice_Read32 (NSK2HDI_HANDLE Nsk_handle, NDS_ULONG register_offset, NDS_ULONG data_size, NDS_ULONG *data);
NSK2HDI_STATUS Nsk2hdi_NskDevice_Write32 (NSK2HDI_HANDLE Nsk_handle, NDS_ULONG register_offset, NDS_ULONG data_size, const NDS_ULONG *data);
NSK2HDI_STATUS Nsk2hdi_NskDevice_ExecuteCmd (NSK2HDI_HANDLE Nsk_handle, NDS_ULONG command, NDS_ULONG control, NDS_ULONG register_offset, NDS_ULONG data_size, const NDS_UBYTE *data);
NSK2HDI_STATUS Nsk2hdi_NskDevice_RegisterEventCB (NSK2HDI_HANDLE Nsk_handle, HDINSK2_NSKEVENT_CB_FN *cb_routine, void *cookie);
NSK2HDI_STATUS Nsk2hdi_NskDevice_AcknowledgeKte (NSK2HDI_HANDLE Nsk_handle);
NSK2HDI_STATUS Nsk2hdi_NskDevice_BasicInitializationComplete( NSK2HDI_HANDLE Nsk_handle, NDS_ULONG stage);

#endif // H_NSK2LDI
