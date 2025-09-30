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
*  File Name           :  xvod
*  Author              :
*  Originated          :  8/21/01 17:50
*
*  Description         : xvod main include file
*					   :
*                      :
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 11 $$Author: Sarmon $$Date: 5/24/04 3:34p $
*
******************************************************************************/


/****************************************************************
*							VSS									*
*****************************************************************
*$Archive: /Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3.1/XTVSer/INC/XVOD.H $
*$Author: Sarmon $ 	mkrause
*$Date: 5/24/04 3:34p $
*$Modtime: 5/23/04 7:19p $
*$Revision: 11 $ 	VSS version number
*$Workfile: XVOD.H $ 	File name
*$History: XVOD.H $ 	File history, VSS format
 *
 * *****************  Version 11  *****************
 * User: Sarmon       Date: 5/24/04    Time: 3:34p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3.1/XTVSer/INC
 *
 * *****************  Version 10  *****************
 * User: Dkharito     Date: 1/28/04    Time: 8:21p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3.1/XTVSer/INC
 *
 * *****************  Version 6  *****************
 * User: Mkraus       Date: 8/08/02    Time: 3:05p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/INC
 * crid buf size to 9
 *
 * *****************  Version 5  *****************
 * User: Mkraus       Date: 7/25/02    Time: 11:38a
 * Updated in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/INC
 * added EPG client
 *
 * *****************  Version 4  *****************
 * User: Mkraus       Date: 7/14/02    Time: 4:16p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/INC
 * vss string moves to xvod_p.h
 *
 * *****************  Version 3  *****************
 * User: Mkraus       Date: 7/08/02    Time: 11:12a
 * Updated in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/INC
 * fixed version to work
 *
 * *****************  Version 2  *****************
 * User: Mkraus       Date: 7/07/02    Time: 4:28p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/INC
 * new enviroment
 *
 * *****************  Version 1  *****************
 * User: Admin        Date: 7/04/02    Time: 4:56p
 * Created in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/INC
 *
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 7/04/02    Time: 2:49p
 * Created in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_MultiClientPSC/XTVSer/INC
 *
 * *****************  Version 12  *****************
 * User: Mkraus       Date: 7/01/02    Time: 6:49p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/inc
 * 23.0.1
 * fixed SEQ_Filter
 * SERBOOK:fixed locks
 * changed test functions in main
 * criddom.h:removed un needed stuff from context
 *
 * *****************  Version 11  *****************
 * User: Mkraus       Date: 6/27/02    Time: 5:38p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/inc
 *
 * *****************  Version 10  *****************
 * User: Mkraus       Date: 6/26/02    Time: 5:16p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/inc
 * SeriesBooker add and delete
 * EventBooker
 * crid booker
 * no need to handle failed property change
 * removed properties: series id, episode number, num of episodes
 * default crid handeling
 * no crid db monitoring
 *
 * *****************  Version 9  *****************
 * User: Mkraus       Date: 6/19/02    Time: 11:02a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/inc
 * 22.1.0
 * chstat:removed un-needed functions,
 * and doesn't relate to owner
 * added serbook
 * added PERS_StoreXsi to store xsi locator
 * added PERS_BookNext - to immitate key msg
 * CRIDRES:new functions:CRID_GetDBHandle,CRID_FindCridHandle
 * SEQ:use all pvr messages,don't use owner
 *
 * *****************  Version 8  *****************
 * User: Mkraus       Date: 6/12/02    Time: 7:32p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/inc
 * 22.0.0
 * integration with PSC:
 * chastat-if event has no meta-data and failed delete it
 * use new locator type-added XLOCATOR_Cmp
 * no use of logical channel id
 * use new client api
 * added XVOD_Init,XVOD_Run and XVOD_Term
 * added SEQ_Init,SEQ_Run,SEQ_Term
 * add SEQ_send msg failed error
 * replace msg.info.vp with msg.info.l
 *
 * *****************  Version 7  *****************
 * User: Mkraus       Date: 5/26/02    Time: 5:07p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/inc
 * 21.2.0
 * crid became a buffer not a number
 * series api use crid directlly
 * changes to store crid as buffer in all functions.
 * debug use just cridstr.
 * added CRID_To/FromDocstr
 *
 * *****************  Version 6  *****************
 * User: Mkraus       Date: 5/26/02    Time: 2:22p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/inc
 * crid became a buffer not a number
 * series api use crid directlly
 * changes to store crid as buffer in all functions.
 * debug use just cridstr.
 *
 * *****************  Version 5  *****************
 * User: Mkraus       Date: 5/23/02    Time: 1:59p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/inc
 * 21.1.1
 * run is done from task
 *
 * *****************  Version 4  *****************
 * User: Mkraus       Date: 5/23/02    Time: 11:42a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/inc
 * 21.1.0
 * crid res search-check if process should stop-in current version it
 * shouldn't
 * use activation time and expiration time
 * delete is done depends on expiration date
 * when full update arrives-no work after calling to re-open doc.
 * started code for reminder
 * diffrentiate between booking new events and converting booked to series
 * removed db_hist
 * fixed criddom simulate update
 * changed doc name from ctable to serdoc
 * changed crid strategy to policy
 * moved crid open to run
 *
 * *****************  Version 3  *****************
 * User: Mkraus       Date: 5/21/02    Time: 5:39p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/inc
 * crid res search-check if process should stop-in current version it
 * shouldn't
 * use activation time and expiration time
 * delete is done depends on expiration date
 * when full update arrives-no work after calling to re-open doc.
 * started code for reminder
 * diffrentiate between booking new events and converting booked to series
 * removed db_hist
 *
 * *****************  Version 2  *****************
 * User: Mkraus       Date: 5/20/02    Time: 7:24p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/inc
 * enviroment setted
 *
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 5/20/02    Time: 6:14p
 * Created in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/inc
 *
*/

/*******************************
include for all include files
**********************************/


#ifndef XVOD_H
#define XVOD_H


#ifdef XTVSER_CONFIG_PROJECT_SKY_PLUS

#include "xtvtypes.h"
#include "xtv1_037.h"

/*crid buffer size-hexa of 4 bytes +null terminator*/
#define CRID_BUF_SIZE 9

/*names of psc clients*/
#define XVOD_PSC_CLIENT_NAME	"XVOD"
#define DEF_PSC_CLIENT_NAME		"Default"
#define EPG_PSC_CLIENT_NAME		"EPG"

#define CRID_DEF_ID "0000"

typedef struct _XCRID_ID {
	XUCHAR buf [CRID_BUF_SIZE];
} XCRID_ID;

typedef XUCHAR XCRID_TYPE;
/*program priorities used by series engine*/
#define E_XSERIES_PRIORITY_LOW E_XPRIORITY_LOW
#define E_XSERIES_PRIORITY_MID E_XPRIORITY_MID
#define E_XSERIES_PRIORITY_HIGH E_XPRIORITY_HIGH


/*===========================================================================*/
XSTATUS XVOD_Init (void);
/*!<
  \Description: Init the XVOD-Series engine
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
XSTATUS XVOD_Run (void);
/*!<
  \Description: Start Running the XVOD-Series engine
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
XSTATUS XVOD_Term (void);
/*!<
  \Description: Terminate the XVOD-Series engine
  \Returns: 
\*===========================================================================*/

/* The following definitions and API are for the testing tool */
typedef struct _XSERIES_STRUCT{
    XUSHORT     row;
    XULONG      ser_id;
    XUSHORT     ser_type;
    XTIME       booking_time;
    XTIME       exp_time;
    XBOOL       active;
    XBOOL       reminder;
    XBOOL       record;
    XBOOL       keep;
    XBOOL       parental_lock;
    XBOOL       parent_event_valid;
    XUSHORT     parent_channel_key;
} XSERIES_STRUCT;

XSTATUS XSERIES_Find (XULONG id, XUSHORT *row);
XSTATUS XSERIES_DEBUG_Current(XUSHORT row, XSERIES_STRUCT *ser);
XSTATUS XSERIES_DEBUG_First (XSERIES_STRUCT *ser);
XSTATUS XSERIES_DEBUG_Next (XUSHORT row, XSERIES_STRUCT *ser);

#else

#include "xpush_types.h"

#endif	/*XTVSER_CONFIG_PROJECT_SKY_PLUS*/

#endif


