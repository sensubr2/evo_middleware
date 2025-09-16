/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV PSC
*  Task/Module Name    :
*  File Name           :  chstat
*  Author              :
*  Originated          :  8/21/01 5:50p   
*
*  Description         : Change program status
*					   :
*                      : 
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 15 $$Author: Dkharito $$Date: 3/08/04 4:14p $
*
******************************************************************************/


/****************************************************************
*							VSS									*
*****************************************************************
*$Archive: /Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3.1/XTVSer/Series/src/CHSTAT.c $						
*$Author: Dkharito $ 	mkrause											
*$Date: 3/08/04 4:14p $ 						
*$Modtime: 3/08/04 2:25p $ 	
*$Revision: 15 $ 	VSS version number							
*$Workfile: CHSTAT.c $ 	File name										
*$History: CHSTAT.c $ 	File history, VSS format						
 */


#include "xdebug_ng.h"
#include "xvod_p.h"
#include "chstat.h"

XDEBUG_DEFINE_FILE(__FILE__, SERS)

/*==================================================================*/
/*-------------------------
handle event become recorded
-----------------------------*/
XSTATUS CHSTAT_HandleStartRecord(CDBHANDLE *cdb_handle,			 
								 XCATHANDLE cat_handle,
										 XPROGHANDLE prog_handle,
										 XBOOL	*is_del _out_){
	XDEBUG_DEFINE_FUNC(CHSTAT_HandleStartRecord)

	XSTATUS stat=XSTATUS_OK;
	*is_del=XFALSE;
	XDEBUG_HIGH_REPORT_2(0u, "prog:%d,0x%x\n",prog_handle,stat);

	return stat;
}
/*-------------------------
handle event become recorded
-----------------------------*/
XSTATUS CHSTAT_HandleStopRecord(CDBHANDLE *cdb_handle,		 
								XCATHANDLE cat_handle,
										 XPROGHANDLE prog_handle,
										 XBOOL	*is_del _out_){

	//XDEBUG_DEFINE_FUNC_INFO_N("CHSTAT_HandleStopRecord");

	XSTATUS stat=XSTATUS_OK;
	stat=SERIES_HandleStopRecord (cdb_handle,cat_handle,prog_handle,is_del);
	return stat;
}
/*-------------------------
handle event become failed
-----------------------------*/
XSTATUS CHSTAT_HandleFailed (CDBHANDLE *cdb_handle,			
							 XCATHANDLE cat_handle,
							 XPROGHANDLE prog_handle,
							 XBOOL	*is_del _out_){

	//XDEBUG_DEFINE_FUNC_INFO_N("CHSTAT_HandleFailed");

	XSTATUS stat=XSTATUS_OK;
	
	stat=SERIES_HandleFailed (cdb_handle,cat_handle,prog_handle,is_del);
	return stat;
}
/*-------------------------
handle event become failed
-----------------------------*/
XSTATUS CHSTAT_HandleProp (				 CDBHANDLE *cdb_handle,
		                                 XCATHANDLE cat_handle,
										 XPROGHANDLE prog_handle,
										 XCATALOG_PROP prop_type,
										 XBOOL	*is_del _out_){

	//XDEBUG_DEFINE_FUNC_INFO_N("CHSTAT_HandleProp");


	XSTATUS stat=XSTATUS_OK;
	switch (prop_type){
	case E_XCATALOG_PROP_PROGRAM_ID :
	break;
	case E_XCATALOG_PROP_START_TIME:        
	break;
	case E_XCATALOG_PROP_RECORD_TIME:
	break;
	case E_XCATALOG_PROP_DURATION:
	break;
	case E_XCATALOG_PROP_DURATION_REAL:
	break;
	case E_XCATALOG_PROP_EVENT_STATUS:
	break;
	case E_XCATALOG_PROP_COPY_INDEX:
	break;
	case E_XCATALOG_PROP_EVENT_NAME:
	break;
	case E_XCATALOG_PROP_CHANNEL_NAME:
	break;
	case E_XCATALOG_PROP_GENRE:
	break;
	case E_XCATALOG_PROP_RATING:
	break;
	case E_XCATALOG_PROP_BUY_WIN_START:
	break;
	case E_XCATALOG_PROP_BUY_WIN_END:
	break;
	case E_XCATALOG_PROP_PROGRAM_SIZE_KB:
	break;
	case E_XCATALOG_PROP_FECM_ID:
	break;
    case E_XCATALOG_PROP_MANUAL_RECORD_FREQUENCY:
	break;
	case E_XCATALOG_PROP_FLAGS:
	break;
	case E_XCATALOG_PROP_CA_FLAGS:
	break;
	case E_XCATALOG_PROP_PRIORITY:
	break;
	case E_XCATALOG_PROP_LOGICAL_CHANNEL:
	break;
	case E_XCATALOG_PROP_SHOW_ITEM:
	break;
	case E_XCATALOG_PROP_RENTAL_PERIOD:
	break;
    case E_XCATALOG_PROP_EXPIRATION_TIME:
	break;
	case E_XCATALOG_PROP_LINK_ID:
	break;
	case E_XCATALOG_PROP_ADDED_AS_LINKED:
	break;
	case E_XCATALOG_PROP_INFO_NAME:
	break;
	case E_XCATALOG_PROP_RECORD_REASON:
	break;
	case E_XCATALOG_PROP_LAST_POSITION:
	break;
	case E_XCATALOG_PROP_VIDEO_PLUS_CODE:
	break;
	case E_XCATALOG_PROP_SPECIAL_MSG:
	break;
	case E_XCATALOG_PROP_EXT_EVENT_DESCR:
	break;
	case E_XCATALOG_PROP_CA_SERV_DATA:
	break;
	case E_XCATALOG_PROP_CA_SERV_DATA_LENGTH:
	break;
#ifdef PURCHASE_FROM_DISK
    case E_XCATALOG_PROP_CA_PURCHASE_PACKET:
	break;
    case E_XCATALOG_PROP_CA_PURCHASE_PACKET_LENGTH:
	break;
#endif
    case E_XCATALOG_PROP_WIN_PRICE:
	break;
    case E_XCATALOG_PROP_BOOKING_CLIENT_ID:
	break;
    case E_XCATALOG_PROP_CLIENT_BITS:
	break;
#ifdef XTVMULTI
	case E_XCATALOG_PROP_LAST:
	break;	
#endif
	default:
	break;
	}
	/*XDEBUG_HIGH_REPORT_2(0u, "%d,0x%x\n",prop_type,stat);*/
	return stat;
}
/*===========================================================================*/
/*								EOF:serbook									 */
/*===========================================================================*/
