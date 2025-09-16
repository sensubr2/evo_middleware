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
*  File Name           :  crid
*  Author              :
*  Originated          :  01/02/02  09:00:00
*
*  Description         : Crid functionality
*					   :
*                      : 
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 6 $$Author: Mkraus $$Date: 3/27/03 3:30p $
*
******************************************************************************/


/****************************************************************
*							VSS									*
*****************************************************************
*$Archive: /Tree/MODULES/XTVSer/Series_Phase3/inc/crid.h $						
*$Author: Mkraus $ 	mkrause											
*$Date: 3/27/03 3:30p $ 						
*$Modtime: 3/26/03 5:23p $ 	
*$Revision: 6 $ 	VSS version number							
*$Workfile: crid.h $ 	File name										
*$History: crid.h $ 	File history, VSS format						
 * 
 * *****************  Version 6  *****************
 * User: Mkraus       Date: 3/27/03    Time: 3:30p
 * Updated in $/Tree/MODULES/XTVSer/Series_Phase3/inc
 * pvr2 and new bdom merge
 * 
 * *****************  Version 6  *****************
 * User: Mkraus       Date: 3/18/03    Time: 2:48p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_NewbDOM/XTVSer/Series/inc
 * merge with pvr2 and bug fixes
 * 
 * *****************  Version 6  *****************
 * User: Mkraus       Date: 3/05/03    Time: 5:19p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/ST5514_OpenTV_PACE_SeriesLink/xtvser/Series/inc
 * PVR2-added space at end of file
 * 
 * *****************  Version 4  *****************
 * User: Mkraus       Date: 8/08/02    Time: 10:53a
 * Updated in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/Series/inc
 * size of crid is 9 (ulong in hexa + null terminator)
 * 
 * *****************  Version 3  *****************
 * User: Mkraus       Date: 7/25/02    Time: 11:35a
 * Updated in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/Series/inc
 * crid_str_size to 5
 * 
 * *****************  Version 2  *****************
 * User: Mkraus       Date: 7/07/02    Time: 2:22p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/Series/inc
 * 
 * *****************  Version 5  *****************
 * User: Mkraus       Date: 6/26/02    Time: 5:14p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/inc
 * default crid handeling
 * 
 * *****************  Version 4  *****************
 * User: Mkraus       Date: 5/26/02    Time: 5:05p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/inc
 * added CRDI_To/FromDocstr
 * fixed crid_cmp
 * 
 * *****************  Version 3  *****************
 * User: Mkraus       Date: 5/26/02    Time: 2:22p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/inc
 * crid became a buffer not a number
 * series api use crid directlly
 * changes to store crid as buffer in all functions.
 * debug use just cridstr.
 * 
 * *****************  Version 2  *****************
 * User: Mkraus       Date: 5/23/02    Time: 2:03p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/inc
 * no more xpids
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
 * ***********/
#ifndef CRID_H
#define CRID_H 


#define E_CRID_INVALID 131

#define CRID_STR_SIZE		9 /*for hexa decimal of xulong + null termintaion*/
#define ILLEGAL_CRID_ID		0

/*===========================================================================*/
PKGFUNC XSTATUS CRID_ToString  (_in_ XCRID_ID crid,_out_ XCHAR *pStr );
/*!<
  \Description: convert crid to string
  \Parameters: 
      \- crid : crid
      \- pStr : string
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
PKGFUNC XSTATUS CRID_FromString  (_out_ XCRID_ID *pCrid ,_in_ XCHAR *str);
/*!<
  \Description: convert string to crid
  \Parameters: 
      \- pCrid crid: 
      \- str : string
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
PKGFUNC XSTATUS CRID_ToBuffer  (_in_ XCRID_ID *crid,_out_ XUCHAR *pBuf );
/*!<
  \Description: convert crid to buffer
  \Parameters: 
      \- crid : crid 
      \- pBuf : buffer
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS CRID_FromBuffer  (_out_ XCRID_ID *pCrid,_in_ XUCHAR *buf);
/*!<
  \Description: convert buffer to crid
  \Parameters: 
      \- pCrid : 
      \- buf : buffer
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS CRID_Clone  (_out_ XCRID_ID *pTarget ,_in_ XCRID_ID source );
/*!<
  \Description: clone source crid to target crid
  \Parameters: 
      \- pTarget : new crid
      \- source : old crid
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XLONG CRID_Cmp  (_in_ XCRID_ID crid1,_in_ XCRID_ID crid2);
/*!<
  \Description: compare two crids
  \Parameters: 
      \- crid1 : first crid
      \- crid2 : second crid
  \Returns: 0 if equal , char diffrence else
\*===========================================================================*/


#endif

