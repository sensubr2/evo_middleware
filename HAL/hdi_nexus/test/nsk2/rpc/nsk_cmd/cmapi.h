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
=  Task/Module Name		:	NSK2 Content Module Drivers
=  File Name			:	cmapi.h
=  Author				:	Zvika Naparstek
=  Creation Date		:	January 2010
=
=  Description			:	This is the header file for the NSK2 Content Module Drivers API
=
============================================================================*/

#if !defined(H_NSK2CMAPI)
#define H_NSK2CMAPI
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
#define NSK2CMAPI_SOURCE_REL		1

/****************/
/* VER_CLASS_ID */
/****************/
#define NSK2CMAPI_CLASS_ID			1

/**************/
/* BUILD_DATE */
/**************/
/* It's created automatically */
#define BUILD_DATE __DATE__" " __TIME__


#define NSK2CMAPI_VERSION_STR strg(NSK2CMAPI_CLASS_ID) "." strg(NSK2CMAPI_SOURCE_REL)

/***************************************************************************/

NSK2HDI_STATUS _NSK2HDI_Test_AllocateSinglePacketProcessingXConnection (NSK2HDI_HANDLE	CmChannelTable_handle,
																	   NDS_ULONG		*xconn);

NSK2HDI_STATUS _NSK2HDI_Test_DeallocateSinglePacketProcessingXConnection (NDS_ULONG xconn);

NSK2HDI_STATUS _NSK2HDI_Test_ProcessSinglePacket (NDS_ULONG			xconn,
												 const NDS_UBYTE	*inpkt,
												 NDS_UBYTE			*lowerdestpkt,
												 NDS_UBYTE			*upperdestpkt,
												 NDS_ULONG			*outputsvalid);

NSK2HDI_STATUS _NSK2HDI_CaSoCGroupDevice_GetCmChannelTableFromXconnection (NSK2HDI_HANDLE		CaMaster_handle, 
                                                                        NDS_ULONG           x_conn, 
                                                                        NSK2HDI_DEVICE_ID   *CmChannelTable_ID);

NSK2HDI_STATUS _NSK2HDI_CaSoCGroupDevice_Open (NSK2HDI_DEVICE_ID	CaSoCGroup_ID, 
                                               NSK2HDI_HANDLE		*CaSoCGroup_handle);

NSK2HDI_STATUS _NSK2HDI_CaSoCGroupDevice_Close (NSK2HDI_HANDLE CaSoCGroup_handle);

NSK2HDI_STATUS _NSK2HDI_CaSoCGroupDevice_EnumerateChildren (NSK2HDI_HANDLE		CaSoCGroup_handle, 
														   NDS_ULONG            child_device_num, 
														   NDS_ULONG            *actual_child_device_num, 
														   NSK2HDI_CHILD_DEVICE	*child_device);

NSK2HDI_STATUS _NSK2HDI_CaSoCGroupDevice_RegisterEnumerationChangeCB (NSK2HDI_HANDLE					CaSoCGroup_handle, 
																	 HDINSK2_ENUMERATION_CHANGE_CB_FN	*cb_routine, 
																	 void	                            *cookie);

NSK2HDI_STATUS _NSK2HDI_OtpDevice_Open (NSK2HDI_DEVICE_ID	Otp_ID, 
                                        NSK2HDI_HANDLE		*Otp_handle);

NSK2HDI_STATUS _NSK2HDI_OtpDevice_Close (NSK2HDI_HANDLE Otp_handle);

NSK2HDI_STATUS _NSK2HDI_OtpDevice_GetProperties (NSK2HDI_HANDLE	Otp_handle, 
                                                 NDS_ULONG      request_id, 
                                                 NDS_ULONG      desc_size, 
                                                 NDS_ULONG      *actual_desc_size, 
                                                 NDS_UBYTE	    *desc);

NSK2HDI_STATUS _NSK2HDI_CmChannelTableDevice_Open (NSK2HDI_DEVICE_ID	CmChannelTable_ID, 
                                                   NSK2HDI_HANDLE		*CmChannelTable_handle);

NSK2HDI_STATUS _NSK2HDI_CmChannelTableDevice_Close (NSK2HDI_HANDLE CmChannelTable_handle);


NSK2HDI_STATUS _NSK2HDI_CmChannelTableDevice_EnumerateChildren (NSK2HDI_HANDLE			CmChannelTable_handle, 
                                                                NDS_ULONG				group_id, 
                                                                NDS_ULONG				child_device_num, 
                                                                NDS_ULONG				*actual_child_device_num, 
                                                                NSK2HDI_CHILD_DEVICE	*child_device);

NSK2HDI_STATUS _NSK2HDI_CaPIDProxy_Open (NDS_ULONG	xconn, NSK2HDI_HANDLE  *CaPIDProxy_handle);

NSK2HDI_STATUS _NSK2HDI_CaPIDProxy_SetPrimaryStreamPID(NSK2HDI_HANDLE CaPIDProxy_handle, NDS_ULONG es_pid);

NSK2HDI_STATUS _NSK2HDI_CaPIDProxy_SetPrimaryStreamCmChannel(NSK2HDI_HANDLE CaPIDProxy_handle, 
															 NSK2HDI_HANDLE CmChannel_handle);

NSK2HDI_STATUS _NSK2HDI_CaPIDProxy_RemovePrimaryStreamCmChannel(NSK2HDI_HANDLE  CaPIDProxy_handle);

NSK2HDI_STATUS _NSK2HDI_CaPIDProxy_SetSecondaryStream(NSK2HDI_HANDLE	CaPIDProxy_handle, 
                                                      NSK2HDI_HANDLE	CmChannel_handle, 
                                                      NDS_ULONG			es_pid,
                                                      NDS_ULONG			merge_mode);

NSK2HDI_STATUS _NSK2HDI_CaPIDProxy_RemoveSecondaryStream(NSK2HDI_HANDLE CaPIDProxy_handle);

NSK2HDI_STATUS _NSK2HDI_CaPIDProxy_Close (NSK2HDI_HANDLE *CaPIDProxy_handle);

NSK2HDI_STATUS _NSK2HDI_CmChannelDevice_Open (NSK2HDI_DEVICE_ID	CmChannel_ID, 
                                              NSK2HDI_HANDLE	*CmChannel_handle);

NSK2HDI_STATUS _NSK2HDI_CmChannelDevice_Close (NSK2HDI_HANDLE CmChannel_handle);

NSK2HDI_STATUS _NSK2HDI_CmChannelDevice_Configure (NSK2HDI_HANDLE	CmChannel_handle, 
												   NDS_ULONG        esaSelection, 
												   NDS_ULONG        desc_size, 
												   const NDS_UBYTE	*desc);

NSK2HDI_STATUS _NSK2HDI_CmChannelDevice_WriteTransportKey (NSK2HDI_HANDLE	CmChannel_handle, 
														  NDS_UBYTE         scb_in, 
														  NDS_UBYTE         scb_out, 
														  NDS_ULONG			desc_size, 
														  const NDS_UBYTE	*desc);

NSK2HDI_STATUS _NSK2HDI_CmChannelDevice_InvalidateKeys (NSK2HDI_HANDLE CmChannel_handle);

#endif



