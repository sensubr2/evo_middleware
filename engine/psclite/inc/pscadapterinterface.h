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
*  Project Name        :  PSC Lite                                           							*
*  Task/Module Name    :  							                        				*
*  File Name           :  Pscadapterinterface.h                                            				*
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

#ifndef _PSCADAPTERINTERFACE_H_
#define _PSCADAPTERINTERFACE_H_

#define XCATALOG_AddItem PCATALOG_AddItem

/**************************************NVRAM START*******************************************/

typedef enum
    _NVRAM_DATA_ID
    {
        BOOKED_PROGRAM = 1,
        PPV_CARD_SLOT_NUM  = 2,
        PPV_VIEWED_FLAG = 3,
        PPV_EXPIRATION_DATE = 4
    } NVRAM_DATA_ID; 


typedef XSTATUS
		(*PSC_NvramReadService)(UBYTE TypeOfNvramData,USHORT Index,void *data);

typedef XSTATUS
		(*PSC_NvramWriteService)(UBYTE TypeOfNvramData,USHORT Index,void *data);

typedef XSTATUS
		(*PSC_SrvcNameFrmPsChNo)(USHORT chan_num, UBYTE *serv_name,USHORT *size);

typedef XSTATUS (*PSC_SrvcTypeFrmSrvcRef)(SERVICE_REF *serv_ref, UBYTE *serv_type);

typedef void (*PSC_GetPriceString) (ULONG price_value, UBYTE currency_format_num, UBYTE *price_str);

XSTATUS PSCLITE_RegisterNvramReadServices(PSC_NvramReadService nvramGetFunction);

XSTATUS PSCLITE_RegisterNvramWriteServices(PSC_NvramWriteService nvramPutFunction);

XSTATUS PSCLITE_RegisterGetServiceNameFromPseudoChannelNumber(PSC_SrvcNameFrmPsChNo registerFunc);

XSTATUS PSCLITE_RegisterGetServTypeFromServRef(PSC_SrvcTypeFrmSrvcRef registerFunc);

XSTATUS PSCLITE_RegisterGetPriceString(PSC_GetPriceString registerFunction);

/**************************************NVRAM END*******************************************/

XSTATUS PSCLITE_SecondHandler(void);

XSTATUS PSCLITE_TableUpdateHandler(_in_ ULONG event, _in_ void *payload);
	
#endif

