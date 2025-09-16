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
*  File Name           :  event booker
*  Author              :
*  Originated          :  15/05/02  09:00:00
*
*  Description         : books events
*					   :
*                      : 
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 4 $$Author: Mkraus $$Date: 11/18/02 3:52p $
*
******************************************************************************/


/****************************************************************
*							VSS									*
*****************************************************************
*$Archive: /Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE/XTVSer/Series/inc/evbook.h $						
*$Author: Mkraus $ 	mkrause											
*$Date: 11/18/02 3:52p $ 						
*$Modtime: 11/17/02 3:19p $ 	
*$Revision: 4 $ 	VSS version number							
*$Workfile: evbook.h $ 	File name										
*$History: evbook.h $ 	File history, VSS format						
 * 
 * *****************  Version 4  *****************
 * User: Mkraus       Date: 11/18/02   Time: 3:52p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE/XTVSer/Series/inc
 * added book counter functions
 * 
 * *****************  Version 3  *****************
 * User: Mkraus       Date: 8/22/02    Time: 12:25p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/Series/inc
 * added bits to client
 * 
 * *****************  Version 2  *****************
 * User: Mkraus       Date: 7/31/02    Time: 5:36p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/Series/inc
 * new db :
 * no rec handle, a new client handle
 * write lock and read lock
 * series calls crid res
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
 * *****************  Version 2  *****************
 * User: Mkraus       Date: 5/20/02    Time: 4:33p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/XVOD/inc
 * new enviroment:
 * seq and evbook replace cmanager
 * only xpcl digi
 * no event info
 * one client to crid resolver
 * 
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 5/19/02    Time: 1:16p
 * Created in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/XVOD/inc
 * xvod-series engine
 * 
 * ***********/

#ifndef EVBOOK_H
#define EVBOOK_H

typedef enum {
	E_PSC_SER_BIT_RESOLVED=0
} E_PSC_SER_BIT;

/*was event resolved bit macros'*/
#define SER_PSC_SET_RESOLVED(val)	X_SET_BIT(val,E_PSC_SER_BIT_RESOLVED)
#define SER_PSC_CLR_RESOLVED(val)	X_CLR_BIT(val,E_PSC_SER_BIT_RESOLVED)
#define SER_PSC_IS_RESOLVED(val)	X_IS_BIT_SET(val,E_PSC_SER_BIT_RESOLVED)


/*===========================================================================*/
PKGFUNC XSTATUS EVBOOK_HandleEvent (_in_ CDBHANDLE *cdb_handle,
								   _in_ XLOCATOR *locator,
								   _in_ XTIME *time);
/*!<
  \Description: Handle Event Resolution
  \Parameters: 
      \- cdb_handle : db handle
      \- locator : event locator
      \- time : time of event
  \Returns: 
\*===========================================================================*/


/*===========================================================================*/
PKGFUNC void EVBOOK_ResetBookCounter (void);
/*!<
  \Description: reset book counter to 0
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
PKGFUNC XBOOL EVBOOK_IsMaxBookCounter (void);
/*!<
  \Description: return true if maximum booking was done
  \Returns: true if maximum booking was done
\*===========================================================================*/

#endif
