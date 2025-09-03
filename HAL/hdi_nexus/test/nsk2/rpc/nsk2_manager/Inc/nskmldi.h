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
=  File Name:           nskmldi.h
=  Author:              Michael Burns
=  Creation Date:       19 November 2009
=
=  Description:         NSK2 Manager low-level driver layer           
=
============================================================================*/

#ifndef H_NSKMLDI
#define H_NSKMLDI

#include "ndstypes.h"
#include "nsk2hdi.h"
#include "nsk2ldi.h"

#define NSKMLDI_DEFAULT_CTRL_BLOCK   0U

#define NSKMLDI_DEFAULT_DATA_OFFSET  0U

#define NSKMLDI_NO_INPUT_DATA        0U
#define NSKMLDI_NO_OUTPUT_DATA       0U

/***********************/
/* Function Prototypes */
/***********************/

typedef void NSKMLDI_ASYNCEVENT_FN ( NSK2HDI_HANDLE nsk_handle );

unsigned int NSKMLDI_Init (NSKMLDI_ASYNCEVENT_FN *async_event_callback_fn);

/* Blocking with input/output data and check of GSK errors */
unsigned int NSKMLDI_ExecuteCommand (NSK2HDI_HANDLE	nsk_handle,
                                     unsigned int   command,
                                     unsigned long  control_block,
                                     unsigned int   memory_offset,
                                     unsigned char 	const *input_data,	
                                     unsigned int   input_data_len,	
                                     unsigned int   output_data_len,
                                     unsigned char 	*output_data);

unsigned int NSKMLDI_AcknowledgeKte (NSK2HDI_HANDLE nsk_handle);

unsigned int NSKMLDI_NSKBasicInitializationComplete (NSK2HDI_HANDLE nsk_handle);

void NSKMLDI_ExecuteFlushCommand (NSK2HDI_HANDLE nsk_handle);

unsigned int NSKMLDI_WarmReset (NSK2HDI_HANDLE nsk_handle);

NSKM_BOOLEAN NSKMLDI_IsBlockedCommand (NSK2HDI_HANDLE nsk_handle);

unsigned int NSKMLDI_ReleaseBlockedCommand (NSK2HDI_HANDLE nsk_handle);

unsigned int NSKMLDI_ReadData (NSK2HDI_HANDLE	nsk_handle,
                               unsigned int   	offset,
                               unsigned int   	data_length,
                               unsigned char 	*data);
                              
unsigned int NSKMLDI_WriteData (NSK2HDI_HANDLE	     nsk_handle,
                                unsigned int         offset,
                                unsigned int         data_length,
                                unsigned char const *data);
                               
unsigned int NSKMLDI_WriteRegister (NSK2HDI_HANDLE       nsk_handle,
                                    unsigned int         offset,
                                    unsigned int         data_length,
                                    unsigned long const *data);
                          
unsigned int NSKMLDI_ReadRegister (NSK2HDI_HANDLE nsk_handle,
                                   unsigned int   offset,
                                   unsigned int   data_length,
                                   unsigned long *data);

void NSKMLDI_NskEvenCallback (NSK2HDI_HANDLE NSK_handle, void *cookie, NDS_ULONG reason, NDS_ULONG acpuError);

unsigned int NSKMLDI_GetVtable(void);

unsigned int NSKMLDI_NskOpen(NSK2HDI_DEVICE_ID Nsk_ID, NSK2HDI_HANDLE *Nsk_handle);

unsigned int NSKMLDI_NskRegisterEventCB(NSK2HDI_HANDLE Nsk_handle, HDINSK2_NSKEVENT_CB_FN *cb_routine, void *cookie);

#endif /* #ifndef H_NSKMLDI */
