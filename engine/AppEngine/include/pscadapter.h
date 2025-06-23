/****************************************************************************
*           Copyright (c) 2009       : NDS - News Digital Systems             					*
*                                                                             								*
*            P R O P R I E T A R Y       C O N F I D E N T I A L              						*
*****************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       				*
* without whose prior written permission its contents must not be published,  				*
* adapted or reproduced in any form or disclosed or issued to any third party.			*
*****************************************************************************
*                                                                             								*
*  Project Name        :  AppEngine                                           						*
*  Task/Module Name    :  							                        				*
*  File Name           :  Pscadapter.h                                            						*
*  Author              :  Pranay Jain                                       							*
*  Originated          :                                                      								*
*                                                                             								*
*  Description         :  								                  					*
*                      :                                                      								*
*                                                                             								*
*****************************************************************************
*                                                                             								*
*  Last Modification  (Ref. ClearCase for Modification History)                 					*
*  -------------------------------------------------------                    		*
*  $Revision:   1.0  $$Author:   pranayj  $$Date:   May 25 2009 16:01:58  $ 				*
*                                                                             								*
****************************************************************************/

#ifndef _PSCADAPTER_H_
#define _PSCADAPTER_H_

XSTATUS NvramReadService(UBYTE TypeOfNvramData,USHORT Index,void *data);

XSTATUS NvramWriteService(UBYTE TypeOfNvramData,USHORT Index,void *data);

XSTATUS PSCAdapter_SecondHandler(_in_ ULONG event, _in_ void *payload);

XSTATUS PSCAdapter_Init(void);

XSTATUS PSCAdapter_TableUpdateHandler(_in_ ULONG event, _in_ void *payload);

XSTATUS PSCAdapterGetServiceNameFromPseudoChannelNumber(_in_ SERVICE_CHANNEL_NUM chan_num, _out_ UBYTE *serv_name,_in_out_ USHORT *size);

XSTATUS PSCAdapterGetServTypeFromServRef( _in_ SERVICE_REF *serv_ref, _out_ UBYTE *serv_type);

void PSCAdapterGetPriceString(_in_ ULONG price_value, _in_ UBYTE currency_format_num, _out_ UBYTE *price_str);

#endif

