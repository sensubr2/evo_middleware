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
*  File Name           :  cmanager
*  Author              :
*  Originated          :  21/08/01  09:00:00
*
*  Description         : Control Manager
*					   :
*                      : 
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 3 $$Author: Mkraus $$Date: 3/27/03 3:30p $
*
******************************************************************************/


/****************************************************************
*							VSS									*
*****************************************************************
*$Archive: /Tree/MODULES/XTVSer/Series_Phase3/inc/SEQ.h $						
*$Author: Mkraus $ 	mkrause											
*$Date: 3/27/03 3:30p $ 						
*$Modtime: 3/26/03 5:23p $ 	
*$Revision: 3 $ 	VSS version number							
*$Workfile: SEQ.h $ 	File name										
*$History: SEQ.h $ 	File history, VSS format						
 * 
 * *****************  Version 3  *****************
 * User: Mkraus       Date: 3/27/03    Time: 3:30p
 * Updated in $/Tree/MODULES/XTVSer/Series_Phase3/inc
 * pvr2 and new bdom merge
 * 
 * *****************  Version 3  *****************
 * User: Mkraus       Date: 3/18/03    Time: 2:48p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_NewbDOM/XTVSer/Series/inc
 * merge with pvr2 and bug fixes
 * 
 * *****************  Version 3  *****************
 * User: Mkraus       Date: 3/05/03    Time: 5:20p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/ST5514_OpenTV_PACE_SeriesLink/xtvser/Series/inc
 * PVR2-added space at end of file and void
 * 
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 7/07/02    Time: 12:21p
 * Created in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/Series/inc
 * 
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 7/07/02    Time: 11:02a
 * Created in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/inc
 * 
 * *****************  Version 2  *****************
 * User: Mkraus       Date: 6/12/02    Time: 7:30p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/inc
 * added SEQ_Init,SEQ_Run,SEQ_Term
 * add SEQ_send msg failed error
 * 
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 5/20/02    Time: 6:14p
 * Created in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/inc
 * 
 * *****************  Version 1  *****************
 * User: Admin        Date: 5/20/02    Time: 5:58p
 * Created in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/XVOD/inc
 * 
 * *****************  Version 1  *****************
 * User: Admin        Date: 5/20/02    Time: 5:56p
 * Created in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/XVOD/inc
 * 
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 5/20/02    Time: 5:41p
 * Created in $/XVOD/inc
 * 
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 5/20/02    Time: 5:28p
 * Created in $/XVOD/inc
 * 
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 5/20/02    Time: 4:58p
 * Created in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/INC
 * 
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 5/20/02    Time: 4:41p
 * Created in $/XVOD/inc
 * 
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 5/19/02    Time: 1:16p
 * Created in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/XVOD/inc
 * xvod-series engine
 * 
 * *****************  Version 6  *****************
 * User: Mkraus       Date: 1/21/02    Time: 4:58p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * 
 * *****************  Version 5  *****************
 * User: Mkraus       Date: 1/17/02    Time: 5:44p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * changed SEQ_CLIENT_ID to XVOD_CLIENT_ID
 * 
 * *****************  Version 4  *****************
 * User: Mkraus       Date: 11/21/01   Time: 9:38a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * 8.1.3 - REMOVED use of SscanfExtended, as it seems to cause exception.
 * added fatal error to cmanager
 * removed un-needed functions
 * 
 * *****************  Version 3  *****************
 * User: Mkraus       Date: 9/23/01    Time: 6:19p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * added control manager client id
 * 
 * *****************  Version 2  *****************
 * User: Mkraus       Date: 9/12/01    Time: 6:06p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * xpcl calls clever refresh
 * xpcl bug fixes
 * 
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 9/09/01    Time: 11:56a
 * Created in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * 
 * *****************  Version 11  *****************
 * User: Mkraus       Date: 9/05/01    Time: 4:25p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * added bdom things into enviroment
 * 
 * *****************  Version 10  *****************
 * User: Mkraus       Date: 9/04/01    Time: 10:00a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * fixed bugs for full env
 * 
 * *****************  Version 9  *****************
 * User: Mkraus       Date: 9/02/01    Time: 4:48p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * evinfo use notify functions
 * relate to sky condition
 * fix few bugs
 * 
 * *****************  Version 8  *****************
 * User: Mkraus       Date: 9/02/01    Time: 10:36a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * code added for a-synch info receiving
 * 
 * *****************  Version 7  *****************
 * User: Mkraus       Date: 8/29/01    Time: 7:23p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * prepare work without task
 * 
 * *****************  Version 6  *****************
 * User: Mkraus       Date: 8/28/01    Time: 3:15p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * changed notification management
 * 
 * *****************  Version 5  *****************
 * User: Mkraus       Date: 8/26/01    Time: 3:27p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * more code to handle handles
 * 
 * *****************  Version 4  *****************
 * User: Mkraus       Date: 8/26/01    Time: 1:58p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * cmanager is a seperate task
 * preperation for work with testapp
 * 
 * *****************  Version 3  *****************
 * User: Mkraus       Date: 8/23/01    Time: 7:23p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * added files to complete enviroment
 * check when record stopped if failed
 * 
 * *****************  Version 2  *****************
 * User: Mkraus       Date: 8/22/01    Time: 7:28p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * code does minimum booking
 */



#ifndef SEQ_H
#define SEQ_H

#define _SEQ_MODULE	101
#define E_SEQ_SEND_MSG_FAILED		X_ERR_CREATE(_SEQ_MODULE,XSTATUS_SENT_MSG_FAILED,"SEQ Send message failed")

#define SEQ_NOTIFY_CLASS XVOD_NOTIFY_CLASS

#define SEQ_MSG_HANDLE info.l[0]
#define SEQ_MSG_OTHER	info.l[1]


#define XVOD_CLIENT_ID 1	/*client of control manager for notifications*/


/*===========================================================================*/
PKGFUNC XSTATUS SEQ_Notify (_in_ XNOTIFY *notify);
/*!<
  \Description: notify Sequencer Task
  \Parameters: 
      \- notify : message
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XBOOL	SEQ_IsRunning (void);
/*!<
  \Description: Is sequencer task running
  \Returns: true if task running , flase else
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS SEQ_GetCatalogHandle (_in_ XCATHANDLE *cat_handle);
/*!<
  \Description: get sequncer catalog handle
  \Parameters: 
      \- cat_handle : catalog handle
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS SEQ_Init (void);
/*!<
  \Description:Init Sequncer 
  \Returns: 
\*===========================================================================*/
/**/
/*===========================================================================*/
PKGFUNC XSTATUS SEQ_Run (void);
/*!<
  \Description: fire up task
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
PKGFUNC XSTATUS SEQ_RunTask (void);
/*!<
  \Description: After task starts- its initlization
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
PKGFUNC XSTATUS SEQ_Term (void);
/*!<
  \Description: terminate sequncer
  \Parameters: 
      \- void : 
  \Returns: 
\*===========================================================================*/

#endif
