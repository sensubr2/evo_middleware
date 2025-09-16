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
*  File Name           :  criddom
*  Author              :
*  Originated          :  21/08/01  09:00:00
*
*  Description         : CRID DOM API
*					   :
*                      : 
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 12 $$Author: Mkraus $$Date: 6/25/03 11:57a $
*
******************************************************************************/


/****************************************************************
*							VSS									*
*****************************************************************
*$Archive: /Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3/XTVSer/Series/src/criddom.c $						
*$Author: Mkraus $ 	mkrause											
*$Date: 6/25/03 11:57a $ 						
*$Modtime: 6/24/03 7:46p $ 	
*$Revision: 12 $ 	VSS version number							
*$Workfile: criddom.c $ 	File name										
*$History: criddom.c $ 	File history, VSS format						
 * 
 * *****************  Version 12  *****************
 * User: Mkraus       Date: 6/25/03    Time: 11:57a
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3/XTVSer/Series/src
 * changed defines
 * 
 * *****************  Version 11  *****************
 * User: Mkraus       Date: 3/27/03    Time: 3:29p
 * Updated in $/Tree/MODULES/XTVSer/Series_Phase3/src
 * pvr2 and new bdom merge
 * 
 * *****************  Version 12  *****************
 * User: Mkraus       Date: 3/18/03    Time: 2:48p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_NewbDOM/XTVSer/Series/src
 * merge with pvr2 and bug fixes
 * 
 * *****************  Version 11  *****************
 * User: Mkraus       Date: 3/05/03    Time: 5:24p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/ST5514_OpenTV_PACE_SeriesLink/xtvser/Series/src
 * PVR2-cast callback functions to void*
 * 
 * *****************  Version 9  *****************
 * User: Mkraus       Date: 10/09/02   Time: 10:50a
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE/XTVSer/Series/src
 * remove bdom_on flag
 * 
 * *****************  Version 8  *****************
 * User: Mkraus       Date: 9/30/02    Time: 5:58p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE/XTVSer/Series/src
 * sl patch fix-if dem arrives before series task is on, open document on
 * run
 * 
 * *****************  Version 9  *****************
 * User: Mkraus       Date: 9/29/02    Time: 7:15p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_SL_PATCH/XTVSer/Series/src
 * in cridres run, id dem is already loaded- open file
 * in criddom opn-open only if not open yet
 * 
 * *****************  Version 7  *****************
 * User: Mkraus       Date: 9/04/02    Time: 6:43p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE/XTVSer/Series/src
 * added XVOD@NDS to criddom debug
 * 
 * *****************  Version 6  *****************
 * User: Mkraus       Date: 8/18/02    Time: 2:23p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/Series/src
 * fixed traverse debug
 * 
 * *****************  Version 5  *****************
 * User: Mkraus       Date: 8/13/02    Time: 5:22p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/Series/src
 * 
 * *****************  Version 4  *****************
 * User: Mkraus       Date: 8/13/02    Time: 10:54a
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_SeriesLink/XTVSer/Series/src
 * added function to check CRIDDOM_ContextStatus
 * fixed CRIDDOM_NodeStatus
 * added DocumentLock/Unlock
 * 
 * *****************  Version 3  *****************
 * User: Mkraus       Date: 8/11/02    Time: 1:49p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/Series/src
 * request new module by asking its tag name
 * if module doesn't exist , ask it again outside of lock
 * 
 * *****************  Version 2  *****************
 * User: Mkraus       Date: 8/07/02    Time: 5:55p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/Series/src
 * no more max id
 * 
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 7/07/02    Time: 12:20p
 * Created in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/Series/src
 * 
 * *****************  Version 3  *****************
 * User: Mkraus       Date: 6/12/02    Time: 7:26p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/src
 * 
 * *****************  Version 2  *****************
 * User: Mkraus       Date: 5/23/02    Time: 11:39a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/src
 * fixed criddom simulate update
 * 
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 5/20/02    Time: 6:13p
 * Created in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/src
 * 
 * *****************  Version 1  *****************
 * User: Admin        Date: 5/20/02    Time: 5:59p
 * Created in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/XVOD/src
 * 
 * *****************  Version 1  *****************
 * User: Admin        Date: 5/20/02    Time: 5:56p
 * Created in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/XVOD/src
 * 
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 5/20/02    Time: 5:41p
 * Created in $/XVOD/src
 * 
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 5/20/02    Time: 5:28p
 * Created in $/XVOD/src
 * 
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 5/19/02    Time: 1:18p
 * Created in $/XVOD/src
 * 
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 5/19/02    Time: 1:16p
 * Created in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/XVOD/src
 * xvod-series engine
 * 
 * *****************  Version 23  *****************
 * User: Mkraus       Date: 5/15/02    Time: 3:34p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * fixed debug
 * 
 * *****************  Version 22  *****************
 * User: Mkraus       Date: 5/08/02    Time: 6:01p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * 
 * *****************  Version 21  *****************
 * User: Mkraus       Date: 5/05/02    Time: 5:48p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * added CRIDDOM_DocLock to lock entire document
 * crid status return ok if bdom status return more then DOM_STATUS_OK
 * 
 * *****************  Version 20  *****************
 * User: Mkraus       Date: 5/05/02    Time: 9:23a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * criddom status includes context and node
 * 
 * *****************  Version 19  *****************
 * User: Mkraus       Date: 4/28/02    Time: 9:48a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * criddom:added more to context-the state machine
 * criddom:functions:first last child,next prev
 * sibling,watch,minimize,clone
 * 
 * *****************  Version 18  *****************
 * User: Mkraus       Date: 3/19/02    Time: 8:32p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * added CRIDDOM_nodeChildren
 * 
 * *****************  Version 17  *****************
 * User: Mkraus       Date: 3/12/02    Time: 11:52a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * new fs
 * more changes to support series
 * 
 * *****************  Version 16  *****************
 * User: Mkraus       Date: 3/05/02    Time: 4:32p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * added CRIDDOM_NodeRelease stub
 * 
 * *****************  Version 15  *****************
 * User: Mkraus       Date: 2/17/02    Time: 3:20p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * 13.1.1
 * new functions to parse numbers from a string (depends on base)
 * XSTRING_NumParser
 * upid and crid size becomes 8 char instead of 64
 * check updates even with real bdom
 * 
 * *****************  Version 14  *****************
 * User: Mkraus       Date: 2/14/02    Time: 1:58p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * crid dom contain errors checking
 * crid db open at cridres_init
 * BUG:if expiration year is 2001 it is changed to 2003
 * handle DATA LOADED
 * 
 * *****************  Version 13  *****************
 * User: Mkraus       Date: 1/31/02    Time: 6:27p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * 13.0.0
 * support bdom from disk on stb (yair's bdom)
 * open works with callback function
 * cridres run is after cmanager init task
 * preperation to crid handeling from air
 * 
 * *****************  Version 12  *****************
 * User: Mkraus       Date: 1/24/02    Time: 11:47a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * Dom elemtn attirbute returns legth of element value
 * 
 * *****************  Version 11  *****************
 * User: Mkraus       Date: 1/02/02    Time: 6:48p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * criddom contains listener functions 
 * 
 * *****************  Version 10  *****************
 * User: Mkraus       Date: 1/02/02    Time: 12:39p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * resolve process work by checking if item exist and has locators
 * 
 * *****************  Version 9  *****************
 * User: Mkraus       Date: 1/02/02    Time: 10:40a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * change functions names:
 * EVINFO_Request and Retrieve
 * SERCRIDRES_FindLocators to TraverseLocators
 * Traverse work with node functions
 * fixed bug in HISTORY_addNewItem
 * 
 * *****************  Version 8  *****************
 * User: Mkraus       Date: 11/26/01   Time: 1:00p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * check new works with new algorithm
 * 
 * *****************  Version 7  *****************
 * User: Mkraus       Date: 10/16/01   Time: 2:47p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * fixed booker code
 * fixed crid tags
 * 
 * *****************  Version 6  *****************
 * User: Mkraus       Date: 9/30/01    Time: 6:49p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * findLocators return value
 * 
 * *****************  Version 5  *****************
 * User: Mkraus       Date: 9/30/01    Time: 6:15p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * fixed nodeListLength
 * 
 * *****************  Version 4  *****************
 * User: Mkraus       Date: 9/30/01    Time: 3:49p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * crid string is in an appropriate size
 * 
 * *****************  Version 3  *****************
 * User: Mkraus       Date: 9/30/01    Time: 11:29a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * bdom strings are copied in criddom
 * 
 * *****************  Version 2  *****************
 * User: Mkraus       Date: 9/25/01    Time: 5:02p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 * prepare criddom
 * cmanager calls crid res
 * add crid res search func:find locators
 */


/*
crid dom api-for now use bdom
in futre needs to  be the special db
*/

/*get crid table root
NOTE:assume this function return synchroniclly as it assume dom already exist-
in bdom or in db*/

#include "xdebug_ng.h"
#include "xvod_p.h"
#include "bdomapi.h"

XDEBUG_DEFINE_FILE(__FILE__, SERS)


#ifdef DUMMY_BDOM_FROM_AIR
#include "mlcdummy\carousel_api.h"
#endif

#ifdef SERIES_CONFIG_XVOD_DEBUG_ON
static int watchCounter=0;
#endif
/*check receiving updates of docs*/
#ifdef BDOM_STUB_UPDATE
static XBOOL first_open=XTRUE;
static ALARM_REL bdom_updater;
#endif
/*check a-synch module loading*/
#ifdef CHECK_ASYNCH_DOM
static int	first_child_counter=1;
#endif

PRVFUNC XSTATUS CRIDDOM_ContextStatus (XCRID_CONTEXT *context,XCHAR *str,int bdom_stat);

PRVFUNC XSTATUS CRIDDOM_NodeStatus (XCRID_CONTEXT *context,XCRID_NODE *node,XCHAR *str,int bdom_stat);

/*----------------------------------------------
convert bdom status to crid dom err
-----------------------------------------------*/
PRVFUNC XSTATUS CRIDDOM_ContextStatus (XCRID_CONTEXT *context,XCHAR *str,int bdom_stat){
	XDEBUG_DEFINE_FUNC(CRIDDOM_ContextStatus)

	XSTATUS stat=XSTATUS_OK;
	
	switch (bdom_stat){
	case DOM_STATUS_OK:
		stat=XSTATUS_OK;
		break;
	case DOM_ERROR:
		stat=E_CRIDDOM_BDOM_ERR;
		break;
	case DOM_DATA_NOT_AVAILABLE:
		stat=E_CRIDDOM_DATA_UNAVAILABLE;
		break;
	case DOM_DATA_ACCESS_ERROR :
		stat=E_CRIDDOM_ACCESS_ERR;
		break;
	default:
		if (bdom_stat<DOM_STATUS_OK){
			stat=E_CRIDDOM_BDOM_ERR;
		}
		else {
			stat=XSTATUS_OK;
		}
		break;
	}
/*some bdom errors should be just a warning*/
	if ((stat ==E_CRIDDOM_DATA_UNAVAILABLE)
		|| (stat ==E_CRIDDOM_BDOM_ERR)) {
		XDEBUG_WARNING_3(0u, "<%s>bdom:<0x%x>,stat:0x%x\n",str,bdom_stat,stat);
	}
	else if (stat!=XSTATUS_OK) {
		XDEBUG_ERROR_3(0u, "<%s>bdom:<0x%x>,stat:0x%x\n",str,bdom_stat,stat);
	}

	return stat;
}
/*----------------------------------------------
convert bdom status to crid dom err
-----------------------------------------------*/
PRVFUNC XSTATUS CRIDDOM_NodeStatus (XCRID_CONTEXT *context,XCRID_NODE *node,XCHAR *str,int bdom_stat){

	XDEBUG_DEFINE_FUNC(CRIDDOM_NodeStatus)

	XSTATUS stat=XSTATUS_OK;

	/*!!!!!!!!!!!!!!!
	the debug section below MUST use bdom directlly 
	otherwise it might get into an endless recursion-
	if the criddom functions fail
	!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!*/
#ifdef SERIES_CONFIG_XVOD_DEBUG_ON
	XCHAR   *type;
	XCHAR *title;
	int bdom_stat2;
	XSTATUS stat2=XSTATUS_OK;

	if ( (context !=XNULL)&&(node!=XNULL)&&(bdom_stat<DOM_STATUS_OK) ){
	    bdom_stat2=DOM_elementTagName (context->bdom,node,(char **)&type);
		if (bdom_stat2 !=DOM_STATUS_OK){
			XDEBUG_HIGH_REPORT_2(0u, "can't show tag name,0x%x\n",type,bdom_stat);
		}
		else {
			XDEBUG_HIGH_REPORT_2(0u, "%10s,0x%x\n",type,bdom_stat);
			if (xstrcmp ((char *)type,SERIES_TAG)==0){
				stat2=DOM_elementAttribute (context->bdom,node,SER_ID_ATT,(char **)&title);
				if (stat2!=XSTATUS_OK){
					xstrcpy ((char *)title,"no id");
				}
				XDEBUG_ERROR_2(0u, "%10s:id:%10s\n",type,title);
			}
			else if (xstrcmp ((char *)type,CONTAIN_TAG)==0){
				XDEBUG_HIGH_REPORT_1(0u, "container:%10s\n",type);
			}
			else if (xstrcmp ((char *)type,SERIES_MODULE_TAG)==0){
				XDEBUG_HIGH_REPORT_1(0u, "ser:%10s\n",type);
			}
			else {
				XDEBUG_ERROR_1(0u, "TYPE:%10s\n",type);
			}
		}
	}
#endif

	switch (bdom_stat){
	case DOM_STATUS_OK:
		stat=XSTATUS_OK;
		break;
	case DOM_ERROR:
		stat=E_CRIDDOM_BDOM_ERR;
		break;
	case DOM_DATA_NOT_AVAILABLE:
		stat=E_CRIDDOM_DATA_UNAVAILABLE;
		break;
	case DOM_DATA_ACCESS_ERROR :
		stat=E_CRIDDOM_ACCESS_ERR;
		break;
	default:
		if (bdom_stat<DOM_STATUS_OK){
			stat=E_CRIDDOM_BDOM_ERR;
		}
		else {
			stat=XSTATUS_OK;
		}
		break;
	}

	/*some bdom errors should be just a warning*/
	if ((stat ==E_CRIDDOM_DATA_UNAVAILABLE)
		|| (stat ==E_CRIDDOM_BDOM_ERR)) {
		XDEBUG_HIGH_REPORT_3(0u, "<%s>bdom:<0x%x>,stat:0x%x\n",str,bdom_stat,stat);
	}
	else if (stat!=XSTATUS_OK) {
		XDEBUG_ERROR_3(0u, "<%s>bdom:<0x%x>,stat:0x%x\n",str,bdom_stat,stat);
	}

	return stat;
}
/*----------------------------------------------
convert bdom status to crid dom err
-----------------------------------------------*/
PUBFUNC XBOOL CRIDDOM_IsErr (XSTATUS stat){
	//XDEBUG_DEFINE_FUNC_INFO_N ("CRIDDOM_IsErr");


	XBOOL is_err=XFALSE;

	switch (stat){

	case E_CRIDDOM_BDOM_ERR:
		is_err=XTRUE;
		break;
	case E_CRIDDOM_DATA_UNAVAILABLE:
		is_err=XTRUE;
		break;
	case E_CRIDDOM_ACCESS_ERR:
		is_err=XTRUE;
		break;
	default:
		break;
	}
	return is_err;
}

/*-------------------------------
stub updater to update bdom
-----------------------------*/
XSTATUS bdom_stub_updater (ALARM_REL *timer){
#ifdef BDOM_STUB_UPDATE
	XDEBUG_DEFINE_FUNC(bdom_stub_updater)

	XDEBUG_HIGH_REPORT_0(0u, "$$$$$$$$$$$$$$$$$$$$$$$BDOM UPDATE$$$$$$$$$$$$$$$\n");
	SERCRIDRES_FullupdateSimulate (XNULL);
#endif
	return XSTATUS_OK;
}
/*-------------------------------------*/
PKGFUNC XSTATUS CRIDDOM_Init (XCRID_CONTEXT  *context  _in_out_){
	XDEBUG_DEFINE_FUNC(CRIDDOM_Init)

	int bdom_stat=DOM_STATUS_OK;
	XSTATUS stat=XSTATUS_OK;
	XSTATUS lock_stat=X_ERROR;

	if (stat==XSTATUS_OK)
		lock_stat=CRIDDOM_Lock (context);
	if ((lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;

	if (stat==XSTATUS_OK){
		stat=CRIDDOM_NodeStatus (context,XNULL,(XCHAR *)"Init",bdom_stat);
	}
	if(stat!=XSTATUS_OK){
		XDEBUG_ERROR_1(0u, "id=%d",bdom_stat);
	}
	if (lock_stat==XSTATUS_OK)
		lock_stat=CRIDDOM_Unlock (context);
	if ((lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;

	return stat;
}

/*-------------------------------------*/
XSTATUS CRIDDOM_Term (XCRID_CONTEXT  *context  _in_out_){
	//XDEBUG_DEFINE_FUNC_INFO_N ("CRIDDOM_Term");

	XSTATUS stat=XSTATUS_OK;
	
	return stat;
}
/*-------------------
open dom document
------------------*/
XSTATUS CRIDDOM_Open (XCRID_CONTEXT  *context  _in_out_,
					  XCHAR *carousel_str _in_,
					  XCHAR *mem_allocation _in_,
					  XCHAR *name _in_,
					  int updatable _in_,
					  int fulldoc _in_,
					  bDOM_callback app_callback, 
					  void *user_info){

	//XDEBUG_DEFINE_FUNC_INFO_N ("CRIDDOM_Open");


	XSTATUS stat=XSTATUS_OK;
	XSTATUS lock_stat=X_ERROR;


	/*lock*/
	if (stat==XSTATUS_OK)
		lock_stat=CRIDDOM_Lock (context);
	if ((lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;
	/*open bdom*/
	if (stat==XSTATUS_OK){
		context->bdom=bDOM_open((char *)carousel_str,(char *)mem_allocation,(char *)name,updatable,fulldoc,app_callback,user_info);
		if(context->bdom==NULL){
			stat=E_CRIDDOM_BDOM_ERR;
		}
	}
	/*unlock*/
	if (lock_stat==XSTATUS_OK)
		lock_stat=CRIDDOM_Unlock (context);
	if ((lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;
#ifdef BDOM_STUB_UPDATE
	if (first_open==XTRUE){
		bdom_updater.milli=1000*60;
		bdom_updater.repeat=XTRUE;
		bdom_updater.timer_proc=bdom_stub_updater;
		ALARM_SetREL(&bdom_updater);
		first_open=XFALSE;
	}
#endif

	return stat;
}
/*--------------------
close dom
-----------------------*/
XSTATUS CRIDDOM_Close (XCRID_CONTEXT  *context  _in_out_){

	//XDEBUG_DEFINE_FUNC_INFO_N ("CRIDDOM_Close");

	int bdom_stat=DOM_STATUS_OK;
	XSTATUS stat=XSTATUS_OK;
	XSTATUS lock_stat=X_ERROR;
	/*lock*/
	if (stat==XSTATUS_OK)
		lock_stat=CRIDDOM_Lock (context);
	if ((lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;
	/*close if open*/
	if (stat==XSTATUS_OK){
		bdom_stat=bDOM_close(context->bdom);
		stat=CRIDDOM_NodeStatus (context,XNULL,(XCHAR *)"Close",bdom_stat);
	}
	/*unlock*/
	if (lock_stat==XSTATUS_OK)
		lock_stat=CRIDDOM_Unlock (context);
	if ((lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;
	return stat;
}
/*--------------------
add listener
-----------------------*/
XSTATUS CRIDDOM_addListener(XCRID_CONTEXT  *context  _in_,
							XCRID_NODE *el _in_,
							XCRID_BDOM_ID type _in_,
							XCRID_LISTNER_FUNC func _in_,
							int capture _in_){

	//XDEBUG_DEFINE_FUNC_INFO_N ("CRIDDOM_addListener");

	int bdom_stat=DOM_STATUS_OK;
	XSTATUS stat=XSTATUS_OK;
	XSTATUS lock_stat=X_ERROR;
	/*lock*/
	if (stat==XSTATUS_OK)
		lock_stat=CRIDDOM_Lock (context);
	if ((lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;
	if (stat==XSTATUS_OK){
		bdom_stat=DOM_addListener(context->bdom,el,type,(void *)func,capture);
		stat=CRIDDOM_NodeStatus (context,el,(XCHAR *)"addListener",bdom_stat);
	}
	if (lock_stat==XSTATUS_OK)
		lock_stat=CRIDDOM_Unlock (context);
	if ((lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;
	return stat;
}
/*--------------------
add listener
-----------------------*/
XSTATUS CRIDDOM_removeListener(XCRID_CONTEXT  *context  _in_,
							XCRID_NODE *el _in_,
							XCRID_BDOM_ID type _in_,
							XCRID_LISTNER_FUNC func _in_,
							int capture _in_){

	//XDEBUG_DEFINE_FUNC_INFO_N ("CRIDDOM_removeListener");

	int bdom_stat=DOM_STATUS_OK;
	XSTATUS stat=XSTATUS_OK;
	XSTATUS lock_stat=X_ERROR;
	/*lock*/
	if (stat==XSTATUS_OK)
		lock_stat=CRIDDOM_Lock (context);
	if ((lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;
	if (stat==XSTATUS_OK){
		bdom_stat=DOM_removeListener(context->bdom,el,type,(void *)func,capture);
		stat=CRIDDOM_NodeStatus (context,el,(XCHAR *)"removeListener",bdom_stat);
	}
	if (lock_stat==XSTATUS_OK)
		lock_stat=CRIDDOM_Unlock (context);
	if ((lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;
	return stat;
}
/*--------------------------------------------
add watch from node
---------------------------------------------*/
XSTATUS CRIDDOM_addWatch (XCRID_CONTEXT  *context  _in_,
						  XCRID_NODE *el _in_){

	XDEBUG_DEFINE_FUNC(CRIDDOM_addWatch)

	int bdom_stat=DOM_STATUS_OK;
	XSTATUS stat=XSTATUS_OK;
	XSTATUS lock_stat=X_ERROR;
#ifdef SERIES_CONFIG_XVOD_DEBUG_ON
	XCHAR type  [15];
#endif

	/*lock*/
	if (stat==XSTATUS_OK)
		lock_stat=CRIDDOM_Lock (context);
	if ((lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;
	if (stat==XSTATUS_OK){
		bdom_stat=DOM_addWatch(context->bdom,el);
		stat=CRIDDOM_NodeStatus (context,el,(XCHAR *)"CRIDDOM_addWatch",bdom_stat);
	}
	if (lock_stat==XSTATUS_OK)
		lock_stat=CRIDDOM_Unlock (context);
	if ((lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;
#ifdef SERIES_CONFIG_XVOD_DEBUG_ON
	watchCounter++;
	if (watchCounter>1){
		CRIDDOM_elementTagName (context,el,type);
		XDEBUG_HIGH_REPORT_2(0u, "num watch:%d:ERROR:%10s\n",watchCounter,type);
	}
#endif
	return stat;
}
/*--------------------------------------------
remove watch from node
---------------------------------------------*/
XSTATUS CRIDDOM_removeWatch (XCRID_CONTEXT  *context  _in_,
							 XCRID_NODE *el _in_){

		XDEBUG_DEFINE_FUNC(CRIDDOM_removeWatch)

		int bdom_stat=DOM_STATUS_OK;
	XSTATUS stat=XSTATUS_OK;
	XSTATUS lock_stat=X_ERROR;
#ifdef SERIES_CONFIG_XVOD_DEBUG_ON
	XCHAR type  [15];
#endif
	/*lock*/
	if (stat==XSTATUS_OK)
		lock_stat=CRIDDOM_Lock (context);
	if ((lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;
	if (stat==XSTATUS_OK){
		bdom_stat=DOM_removeWatch(context->bdom,el);
		stat=CRIDDOM_NodeStatus (context,el,(XCHAR *)"CRIDDOM_removeWatch",bdom_stat);
	}
	if (lock_stat==XSTATUS_OK)
		lock_stat=CRIDDOM_Unlock (context);
	if ((lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;
#ifdef SERIES_CONFIG_XVOD_DEBUG_ON
	watchCounter--;
	if (watchCounter<0){
		CRIDDOM_elementTagName (context,el,type);
		XDEBUG_HIGH_REPORT_2(0u, ":num watch:%d:ERROR:%10s\n",watchCounter,type);
	}
#endif
	return stat;
}
/*---------------
lock
-----------------*/
XSTATUS CRIDDOM_Lock (XCRID_CONTEXT  *context  _in_){
	//XDEBUG_DEFINE_FUNC_INFO_N ("CRIDDOM_Lock");

	return XSTATUS_OK;
}
/*---------------
unlock
-----------------*/
XSTATUS CRIDDOM_Unlock (XCRID_CONTEXT  *context  _in_){
	//XDEBUG_DEFINE_FUNC_INFO_N ("CRIDDOM_Unlock");

	return XSTATUS_OK;
}
/*---------------
lock
-----------------*/
XSTATUS CRIDDOM_DocLock (XCRID_CONTEXT  *context  _in_){
	//XDEBUG_DEFINE_FUNC_INFO_N ("CRIDDOM_DocLock");

	int bdom_stat=-1;
	XSTATUS stat=XSTATUS_OK;
	bdom_stat=bDOM_lockDocument (context->bdom);
	stat=CRIDDOM_ContextStatus (context,(XCHAR *)"DocLock",bdom_stat);
	return stat;
}
/*---------------
unlock
-----------------*/
XSTATUS CRIDDOM_DocUnlock (XCRID_CONTEXT  *context  _in_){

	//XDEBUG_DEFINE_FUNC_INFO_N ("CRIDDOM_DocUnlock");

	int bdom_stat=-1;
	XSTATUS stat=XSTATUS_OK;
	bdom_stat=bDOM_unlockDocument (context->bdom);
	stat=CRIDDOM_ContextStatus (context,(XCHAR *)"DocUnlock",bdom_stat);
	return stat;
}

/*--------------------------------------------
clone nodes
---------------------------------------------*/
XSTATUS CRIDDOM_Clone (XCRID_CONTEXT  *context  _in_,
								 XCRID_NODE *target _out_,
								 XCRID_NODE *source _in_){

	//XDEBUG_DEFINE_FUNC_INFO_N ("CRIDDOM_Clone");


	int bdom_stat=DOM_STATUS_OK;
	XSTATUS stat=XSTATUS_OK;
	XSTATUS lock_stat=X_ERROR;
	/*lock*/
	if (stat==XSTATUS_OK)
		lock_stat=CRIDDOM_Lock (context);
	if ((lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;
	/*copy node source to target*/
	if (stat==XSTATUS_OK){
		bdom_stat=bDOM_copyNode(target,source);
		stat=CRIDDOM_NodeStatus (context,source,(XCHAR *)"clone",bdom_stat);
	}
	/*unlock*/
	if (lock_stat==XSTATUS_OK)
		lock_stat=CRIDDOM_Unlock (context);
	if ((lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;
	return stat;
}
/*--------------------------------------------
get root element
---------------------------------------------*/
XSTATUS CRIDDOM_documentElement (XCRID_CONTEXT  *context  _in_,
								 XCRID_NODE *root _out_){
	//XDEBUG_DEFINE_FUNC_INFO_N ("CRIDDOM_documentElement");

	int bdom_stat=DOM_STATUS_OK;
	XSTATUS stat=XSTATUS_OK;
	XSTATUS lock_stat=X_ERROR;

	if (stat==XSTATUS_OK)
		lock_stat=CRIDDOM_Lock (context);
	if ((lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;
	if (stat==XSTATUS_OK){
		bdom_stat=DOM_documentElement (context->bdom,root);
		stat=CRIDDOM_NodeStatus (context,XNULL,(XCHAR *)"documentElement",bdom_stat);
	}
	if (lock_stat==XSTATUS_OK)
		lock_stat=CRIDDOM_Unlock (context);
	if ((lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;

#ifdef CHECK_ASYNCH_DOM
	first_child_counter=1;
#endif
	return stat;
}
/*--------------------------------------------
find a specific element by its id
---------------------------------------------*/
XSTATUS CRIDDOM_getElementById (XCRID_CONTEXT  *context  _in_,
								XCHAR *idnum _in_,
								XCRID_NODE *el _out_){

	//XDEBUG_DEFINE_FUNC_INFO_N ("CRIDDOM_getElementById");

	int bdom_stat=DOM_STATUS_OK;
	XSTATUS stat=XSTATUS_OK;
	XSTATUS lock_stat=X_ERROR;

	if (stat==XSTATUS_OK)
		lock_stat=CRIDDOM_Lock (context);
	if ((lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;
	if (stat==XSTATUS_OK){
		bdom_stat=DOM_getElementByID(context->bdom,(char *)idnum,el);
		stat=CRIDDOM_NodeStatus (context,XNULL,(XCHAR *)"getElementById",bdom_stat);
	}
	if (lock_stat==XSTATUS_OK)
		lock_stat=CRIDDOM_Unlock (context);
	if ((lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;
	return stat;
}
/*--------------------------------------------
get all elements with a specific tag name 
under el sub-tree 
---------------------------------------------*/
XSTATUS CRIDDOM_getElementsByTagName (XCRID_CONTEXT  *context  _in_,
								  XCRID_NODE *el _in_,
								  XCHAR* name _in_,
								  XCRID_NODES *nl _out_){

	//XDEBUG_DEFINE_FUNC_INFO_N ("CRIDDOM_getElementsByTagName");

	int bdom_stat=DOM_STATUS_OK;
	XSTATUS stat=XSTATUS_OK;
	XSTATUS lock_stat=X_ERROR;

	if (stat==XSTATUS_OK)
		lock_stat=CRIDDOM_Lock (context);
	if ((lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;
	if (stat==XSTATUS_OK){
		bdom_stat=DOM_getElementsByTagName (context->bdom,el,(char *)name,nl);
		stat=CRIDDOM_NodeStatus (context,XNULL,(XCHAR *)"getElementsByTagName",bdom_stat);
	}
	if (lock_stat==XSTATUS_OK)
		lock_stat=CRIDDOM_Unlock (context);
	if ((lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;
	return stat;
}
/*--------------------------------------------
return item (by index) from a node list
---------------------------------------------*/
XSTATUS CRIDDOM_nodeChildren (_in_ XCRID_CONTEXT  *context ,
							  _in_ XCRID_NODE *el ,
							  _out_ XCRID_NODES *nl ){

	//XDEBUG_DEFINE_FUNC_INFO_N ("CRIDDOM_nodeChildren");

	int bdom_stat=DOM_STATUS_OK;
	XSTATUS stat=XSTATUS_OK;
	XSTATUS lock_stat=X_ERROR;

	if (stat==XSTATUS_OK)
		lock_stat=CRIDDOM_Lock (context);
	if ((lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;
	if (stat==XSTATUS_OK){
		bdom_stat=DOM_nodeChildren (context->bdom,el,nl);
		stat=CRIDDOM_NodeStatus (context,el,(XCHAR *)"nodeListItem",bdom_stat);
	}
	if (lock_stat==XSTATUS_OK)
		lock_stat=CRIDDOM_Unlock (context);
	if ((lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;
	return stat;

}

/*--------------------------------------------
return length of a node list
---------------------------------------------*/
XSTATUS CRIDDOM_nodeListLength (XCRID_CONTEXT  *context _in_,
								  XCRID_NODES *nl _in_,
								  XULONG *len _out_){

	//XDEBUG_DEFINE_FUNC_INFO_N ("CRIDDOM_nodeListLength");

	int bdom_stat=DOM_STATUS_OK;
	XSTATUS stat=XSTATUS_OK;
	XSTATUS lock_stat=X_ERROR;

	*len=0;
	if (stat==XSTATUS_OK)
		lock_stat=CRIDDOM_Lock (context);
	if ((lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;
	if (stat==XSTATUS_OK){
		bdom_stat=DOM_nodeListLength (context,nl);
		if (bdom_stat>=0){
			*len=(XULONG) bdom_stat;
		}
		else {
			stat=CRIDDOM_NodeStatus (context,XNULL,(XCHAR *)"nodeListLength",bdom_stat);
		}
	}
	if (lock_stat==XSTATUS_OK)
		lock_stat=CRIDDOM_Unlock (context);
	if ((lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;


	return stat;
}
/*--------------------------------------------
return item (by index) from a node list
---------------------------------------------*/
XSTATUS CRIDDOM_nodeListItem (XCRID_CONTEXT  *context _in_,
								  XCRID_NODES *nl _in_,
								  XULONG index _in_,
								  XCRID_NODE *el _out_){

	//XDEBUG_DEFINE_FUNC_INFO_N ("CRIDDOM_nodeListItem");

	int bdom_stat=DOM_STATUS_OK;
	XSTATUS stat=XSTATUS_OK;
	XSTATUS lock_stat=X_ERROR;

	if (stat==XSTATUS_OK)
		lock_stat=CRIDDOM_Lock (context);
	if ((lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;
	if (stat==XSTATUS_OK){
		bdom_stat=DOM_nodeListItem (context->bdom,nl,(bDOMid)index,el);
		stat=CRIDDOM_NodeStatus (context,XNULL,(XCHAR *)"nodeListItem",bdom_stat);
	}
	if (lock_stat==XSTATUS_OK)
		lock_stat=CRIDDOM_Unlock (context);
	if ((lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;
	return stat;

}
/*--------------------------------------------
return element tag name
---------------------------------------------*/
XSTATUS CRIDDOM_elementTagName(XCRID_CONTEXT  *context  _in_,
							   XCRID_NODE *el _in_,
							   XCHAR* val _out_){

	//XDEBUG_DEFINE_FUNC_INFO_N ("CRIDDOM_elementTagName");

	int bdom_stat=DOM_STATUS_OK;
	XCHAR   *val2;
	XSTATUS stat=XSTATUS_OK;
	XSTATUS lock_stat=X_ERROR;

	if (stat==XSTATUS_OK)
		lock_stat=CRIDDOM_Lock (context);
	if ((lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;

	if (stat==XSTATUS_OK){
		bdom_stat=DOM_elementTagName (context->bdom,el,(char **)&val2);
		stat=CRIDDOM_NodeStatus (context,el,(XCHAR *)"elementTagName",bdom_stat);
		if (stat==XSTATUS_OK){
			xstrcpy ((char *)val,(char *)val2);
		}
	
	}
	
	if (lock_stat==XSTATUS_OK)
		lock_stat=CRIDDOM_Unlock (context);
	if ((lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;
	return stat;

}
/*--------------------------------------------
return element attribute
---------------------------------------------*/
XSTATUS CRIDDOM_elementAttribute (XCRID_CONTEXT  *context  _in_,
							   XCRID_NODE *el _in_,
							   XCHAR* name _in_,
							   XCHAR* val _out_){

	//XDEBUG_DEFINE_FUNC_INFO_N ("CRIDDOM_elementAttribute");

	int bdom_stat=DOM_STATUS_OK;
	XCHAR   *val2;
	XSTATUS stat=XSTATUS_OK;
	XSTATUS lock_stat=X_ERROR;

	if (stat==XSTATUS_OK)
		lock_stat=CRIDDOM_Lock (context);
	if ((lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;
	if (stat==XSTATUS_OK){
		/*dom returns error <DOM_STATUS_OK or the length of string*/
		bdom_stat=DOM_elementAttribute (context->bdom,el,(char *)name,(char **)&val2);
		if (bdom_stat<DOM_STATUS_OK){
			stat=CRIDDOM_NodeStatus (context,el,(XCHAR *)"elementAttribute",bdom_stat);
		}
		if (stat==XSTATUS_OK){
			xstrcpy ((char *)val,(char *)val2);
		}
	}
	if (lock_stat==XSTATUS_OK)
		lock_stat=CRIDDOM_Unlock (context);
	if ((lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;
	return stat;

}
/*--------------------------------------------
return element parent
---------------------------------------------*/
XSTATUS CRIDDOM_nodeParent (XCRID_CONTEXT  *context _in_,
							   XCRID_NODE *el _in_,
							   XCRID_NODE *parent _out_){


	//XDEBUG_DEFINE_FUNC_INFO_N ("CRIDDOM_nodeParent");

	int bdom_stat=DOM_STATUS_OK;
	XSTATUS stat=XSTATUS_OK;
	XSTATUS lock_stat=X_ERROR;

	if (stat==XSTATUS_OK)
		lock_stat=CRIDDOM_Lock (context);
	if ((lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;
	if (stat==XSTATUS_OK){
		bdom_stat=DOM_nodeParent(context->bdom,el,parent);
		stat=CRIDDOM_NodeStatus (context,el,(XCHAR *)"nodeParent",bdom_stat);
	}
	if (lock_stat==XSTATUS_OK)
		lock_stat=CRIDDOM_Unlock (context);
	if ((lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;
	return stat;
}
/*--------------------------------
return node first child
----------------------------*/
XSTATUS CRIDDOM_nodeFirstChild(XCRID_CONTEXT *context,XCRID_NODE *el,XCRID_NODE *child){

	XDEBUG_DEFINE_FUNC(CRIDDOM_nodeFirstChild)

	int bdom_stat=DOM_STATUS_OK;
	XSTATUS stat=XSTATUS_OK;
	XSTATUS lock_stat=X_ERROR;
#ifdef SERIES_CONFIG_XVOD_DEBUG_ON
	XCHAR type  [15];
	XCHAR title [15];
	XSTATUS stat2=XSTATUS_OK;
#endif

#ifdef CHECK_ASYNCH_DOM
	XMSG msg;
#endif

	if (stat==XSTATUS_OK)
		lock_stat=CRIDDOM_Lock (context);
	if ((lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;
	if (stat==XSTATUS_OK){
		bdom_stat=DOM_nodeFirstChild(context->bdom,el,child);
		stat=CRIDDOM_NodeStatus (context,el,(XCHAR *)"nodeFirstChild",bdom_stat);
	}
	if (lock_stat==XSTATUS_OK)
		lock_stat=CRIDDOM_Unlock (context);
	if ((lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;

#ifdef SERIES_CONFIG_XVOD_DEBUG_ON
	stat2=CRIDDOM_elementTagName (context,child,type);
	if ((stat2==XSTATUS_OK)&&(xstrcmp ((char *)type,SERIES_TAG)==0)){
		stat2=CRIDDOM_elementAttribute (context,child,(XCHAR *)SER_ID_ATT,title);
		if (stat2!=XSTATUS_OK){
			xstrcpy ((char *)title,"no id");
		}
		XDEBUG_HIGH_REPORT_2(0u, "TYPE SER: %10s: id:%10s\n",type,title);
	}
	else if (stat2==XSTATUS_OK){
		XDEBUG_HIGH_REPORT_1(0u, "TYPE::%10s\n",type);
	}
	else {
		XDEBUG_HIGH_REPORT_0(0u, "NO TYPE\n");
	}
#endif

#ifdef CHECK_ASYNCH_DOM
	first_child_counter++;
	if (first_child_counter==3){
		stat=E_CRIDDOM_DATA_UNAVAILABLE;
	}
	else if (first_child_counter==4){
		stat=E_CRIDDOM_DATA_UNAVAILABLE;
		first_child_counter=0;
	}
	if ((stat!=XSTATUS_OK)&&(first_child_counter==0)){
        msg.XCLASS = BGTASK_MSG_CLASS_SERIES;
		msg.XTYPE=CRID_TABLE_DATA_LOADED;
		msg.XCRID_CONTEXT_DOC=(XLONG) context->bdom;
		SERCRIDRES_Notify (&msg);
	}
#endif
	return stat;
}
/*--------------------------------
return node last child
----------------------------*/
XSTATUS CRIDDOM_nodeLastChild(XCRID_CONTEXT *context,XCRID_NODE *el,XCRID_NODE *child){

	//XDEBUG_DEFINE_FUNC_INFO_N ("CRIDDOM_nodeLastChild");


	int bdom_stat=DOM_STATUS_OK;
	XSTATUS stat=XSTATUS_OK;
	XSTATUS lock_stat=X_ERROR;

	if (stat==XSTATUS_OK)
		lock_stat=CRIDDOM_Lock (context);
	if ((lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;
	if (stat==XSTATUS_OK){
		bdom_stat=DOM_nodeLastChild(context->bdom,el,child);
		stat=CRIDDOM_NodeStatus (context,el,(XCHAR *)"nodeLastChild",bdom_stat);
	}
	if (lock_stat==XSTATUS_OK)
		lock_stat=CRIDDOM_Unlock (context);
	if ((lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;
	return stat;
}
/*--------------------------------
return node next sibling
----------------------------*/
XSTATUS CRIDDOM_nodeNextSibling(XCRID_CONTEXT *context,XCRID_NODE *el,XCRID_NODE *sibling){

	XDEBUG_DEFINE_FUNC(CRIDDOM_nodeNextSibling)

	int bdom_stat=DOM_STATUS_OK;
	XSTATUS stat=XSTATUS_OK;
	XSTATUS lock_stat=X_ERROR;

#ifdef SERIES_CONFIG_XVOD_DEBUG_ON
	XCHAR type  [15];
	XCHAR title [15];
	XSTATUS stat2=XSTATUS_OK;
#endif
/*lock*/
	if (stat==XSTATUS_OK){
		lock_stat=CRIDDOM_Lock (context);
	}
	if ((lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK)){
		stat=lock_stat;
	}
	/*get next sibling*/
	if (stat==XSTATUS_OK){
		bdom_stat=DOM_nodeNextSibling(context->bdom,el,sibling);
		stat=CRIDDOM_NodeStatus (context,el,(XCHAR *)"nodeNextSibling",bdom_stat);
	}
	/*unlock*/
	if (lock_stat==XSTATUS_OK){
		lock_stat=CRIDDOM_Unlock (context);
	}
	if ((lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK)){
		stat=lock_stat;
	}
/*debug*/
#ifdef SERIES_CONFIG_XVOD_DEBUG_ON
	if (stat==XSTATUS_OK){
		CRIDDOM_elementTagName (context,sibling,type);
		if (xstrcmp ((char *)type,SERIES_MODULE_TAG)==0){
			stat2=CRIDDOM_elementAttribute (context,sibling,(XCHAR *)MAX_SERIES_ID_ATT,title);
			if (stat2!=XSTATUS_OK){
				xstrcpy ((char *)title,"no id");
			}
			XDEBUG_HIGH_REPORT_2(0u, "%10s:max id:%10s\n",type,title);
		}
		else if (xstrcmp ((char *)type,SERIES_TAG)==0){
			stat2=CRIDDOM_elementAttribute (context,sibling,(XCHAR *)SER_ID_ATT,title);
			if (stat2!=XSTATUS_OK){
				xstrcpy ((char *)title,"no id");
			}
			XDEBUG_HIGH_REPORT_2(0u, "%10s:id:%10s\n",type,title);
		}
		else {
			XDEBUG_HIGH_REPORT_1(0u, "unknown:%10s\n",type);
		}
	}
#endif
	return stat;
}
/*--------------------------------
return node prev sibling
----------------------------*/
XSTATUS CRIDDOM_nodePrevSibling(XCRID_CONTEXT *context,XCRID_NODE *el,XCRID_NODE *sibling){

	//XDEBUG_DEFINE_FUNC_INFO_N ("CRIDDOM_nodePrevSibling");

	int bdom_stat=DOM_STATUS_OK;
	XSTATUS stat=XSTATUS_OK;
	XSTATUS lock_stat=X_ERROR;

	if (stat==XSTATUS_OK)
		lock_stat=CRIDDOM_Lock (context);
	if ((lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;
	if (stat==XSTATUS_OK){
		bdom_stat=DOM_nodePrevSibling(context->bdom,el,sibling);
		stat=CRIDDOM_NodeStatus (context,el,(XCHAR *)"nodePrevSibling",bdom_stat);
	}
	if (lock_stat==XSTATUS_OK)
		lock_stat=CRIDDOM_Unlock (context);
	if ((lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;
	return stat;

}
/*------------------------------------------------------------------------
minimize-release all modules besides those used by index,root, and watches.
---------------------------------------------------------------------*/
XSTATUS CRIDDOM_nodeRelease (XCRID_CONTEXT  *context _in_,
							 XCRID_NODE *el _in_){

	//XDEBUG_DEFINE_FUNC_INFO_N ("CRIDDOM_nodeRelease");

int bdom_stat=DOM_STATUS_OK;
	XSTATUS stat=XSTATUS_OK;
	XSTATUS lock_stat=X_ERROR;

	if (stat==XSTATUS_OK)
		lock_stat=CRIDDOM_Lock (context);
	if ((lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;
	if (stat==XSTATUS_OK){
		bdom_stat=DOM_STATUS_OK;
		stat=CRIDDOM_NodeStatus (context,el,(XCHAR *)"nodeRelease",bdom_stat);
	}
	if (lock_stat==XSTATUS_OK)
		lock_stat=CRIDDOM_Unlock (context);
	if ((lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;
	return stat;


}
/*--------------------------------------------
release node:
currentlly a stub to release nodes in nds core-
or will call minimize
---------------------------------------------*/
XSTATUS CRIDDOM_minimize (XCRID_CONTEXT  *context _in_){

	//XDEBUG_DEFINE_FUNC_INFO_N ("CRIDDOM_minimize");


int bdom_stat=DOM_STATUS_OK;
	XSTATUS stat=XSTATUS_OK;
	XSTATUS lock_stat=X_ERROR;

	if (stat==XSTATUS_OK)
		lock_stat=CRIDDOM_Lock (context);
	if ((lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;
	if (stat==XSTATUS_OK){
		bdom_stat=bDOM_minimize (context->bdom);
		stat=CRIDDOM_NodeStatus (context,XNULL,(XCHAR *)"minimize",bdom_stat);
	}
	if (lock_stat==XSTATUS_OK)
		lock_stat=CRIDDOM_Unlock (context);
	if ((lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;
	return stat;


}
/*===========================================================================*/
/*								EOF:criddom									 */
/*===========================================================================*/
