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
*  File Name           :  Pcatalog.h                                            							*
*  Author              :  Pranay Jain                                       							*
*  Originated          :                                                      								*
*                                                                             								*
*  Description         :  								                  					*
*                      :                                                      								*
*                                                                             								*
*****************************************************************************
*                                                                             								*
*  Last Modification  (Ref. PVCS for Modification History)                    					*
*  -------------------------------------------------------                    		*
*  $Revision:   1.0  $$Author:   pranayj  $$Date:   May 25 2009 16:01:58  $ 				*
*                                                                             								*
****************************************************************************/

#ifndef _PCATALOG_H_
#define _PCATALOG_H_

typedef enum
	_CATALOG_ID
	{
		CATALOG_GENERAL_ID = 0,
		CATALOG_FILTER_ID,
		CATALOG_HIDDEN_ID,
		CATALOG_BOOKED_ID,
		CATALOG_RCM_ID,
		CATALOG_PCDB_ID,
		CATALOG_MAX_ID
	}CATALOG_ID;

#define PSC_ILLEGAL_CATALOG_ID 				(CATALOG_MAX_ID)
#define PSC_ILLEGAL_CATALOG_ITEM_INDEX 		(0xFFFF)
#define PSC_ILLEGAL_NVRAM_SLOT         		(0xFF)
#define PSC_PURCHASE_SLOT_INVALID         	(0xFF)
#define PSC_CARD_SLOT_INVALID				(0XFF)


#define PSC_ILLEGAL_BYTE_VALUE         	(0xFE)
#define PSC_ILLEGAL_SHORT_VALUE        	(0xFFFE)
#define PSC_ILLEGAL_LONG_VALUE         	(0xFFFFFFFE)

#define PSC_ILLEGAL_PROG_HANDLE				(PSC_ILLEGAL_SHORT_VALUE)
#define PSC_ILLEGAL_PPV_SLOT					(PSC_ILLEGAL_BYTE_VALUE)
#define PSC_ILLEGAL_BOOKING_STATUS			(PSC_ILLEGAL_SHORT_VALUE)
#define PSC_ILLEGAL_EVENT_ID					(PSC_ILLEGAL_SHORT_VALUE)
#define PSC_ILLEGAL_SERVICE_ID					(PSC_ILLEGAL_SHORT_VALUE)
#define PSC_ILLEGAL_TRANSPORT_STREAM_ID		(PSC_ILLEGAL_SHORT_VALUE)
#define PSC_ILLEGAL_ORIGINAL_NETWORK_ID		(PSC_ILLEGAL_SHORT_VALUE)
#define PSC_ILLEGAL_PSEUDO_CHANNEL			(PSC_ILLEGAL_SHORT_VALUE)
#define PSC_ILLEGAL_RATING						(PSC_ILLEGAL_BYTE_VALUE)
#define PSC_ILLEGAL_CONTENT					(PSC_ILLEGAL_BYTE_VALUE)
#define PSC_ILLEGAL_BOOKING_FLAG				(PSC_ILLEGAL_SHORT_VALUE)
#define PSC_ILLEGAL_START_DATE				((USHORT)0)
#define PSC_ILLEGAL_DURATION					((USHORT)0)
#define PSC_ILLEGAL_START_TIME					((LONG)0)
#define PSC_ILLEGAL_CURRENCY_FORMAT_NUM		(PSC_ILLEGAL_BYTE_VALUE)
#define PSC_ILLEGAL_PRICE_VALUE				(PSC_ILLEGAL_LONG_VALUE)


#define PROG_HANDLE_TO_NVRAM_SLOT(prog_handle) (prog_handle-1)

#define NVRAM_SLOT_TO_PROG_HANDLE(nvram_slot) (nvram_slot+1)


XSTATUS PSCLITE_SetPropData(_in_ XCATHANDLE     cat_handle,_in_ XPROGHANDLE prog_handle,_in_ XCATALOG_PROP prop_num,_in_out_ XDATA         *pData);

XSTATUS PSCLITE_SetPropString(_in_ XCATHANDLE     cat_handle,_in_ XPROGHANDLE prog_handle,_in_ XCATALOG_PROP prop_num,_in_ XUCHAR *str);

XSTATUS PSCLITE_SetPropNumber(_in_ XCATHANDLE     cat_handle,_in_ XPROGHANDLE prog_handle,_in_ XCATALOG_PROP prop_num,XULONG val);

XSTATUS PSCLITE_SetPropBool(_in_ XCATHANDLE     cat_handle,_in_ XPROGHANDLE prog_handle,_in_ XCATALOG_PROP prop_num,XBOOL val);

XSTATUS PSCLITE_GetPropData(_in_  XCATHANDLE     cat_handle,_in_  XPROGHANDLE prog_handle,_in_  XCATALOG_PROP prop_num,_in_out_ XDATA *pData);

XSTATUS PSCLITE_GetPropString(_in_  XCATHANDLE     cat_handle,_in_  XPROGHANDLE prog_handle,_in_  XCATALOG_PROP prop_num,_in_out_ XUCHAR *str);

XSTATUS PSCLITE_GetPropNumber(_in_ XCATHANDLE cat_handle,_in_ XPROGHANDLE prog_handle,_in_ XCATALOG_PROP prop_num,_in_out_ XULONG *pVal);

XSTATUS PSCLITE_GetPropBool(_in_ XCATHANDLE cat_handle,_in_ XPROGHANDLE prog_handle,_in_ XCATALOG_PROP prop_num,XBOOL *pVal);

XCATHANDLE PSCLITE_GetCatalogHandle(CATALOG_ID Catalog_id);

XSTATUS PSCLITE_GetNVRAMSlot(_in_ XCATHANDLE Xcat_handle, _in_ XPROGHANDLE xProg_handle, _out_ USHORT *nvram_slot);

XSTATUS PSCLITE_RemoveItemFromCatalog(_in_ USHORT nvram_slot);

#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
XSTATUS PSCLITE_InitLock( void );
#endif

#endif
