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
*  Originated          :  01/02/02 5:50p   
*
*  Description         : CRID API
*					   :
*                      : 
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 2 $$Author: Mkraus $$Date: 8/08/02 10:50a $
*
******************************************************************************/


/****************************************************************
*							VSS									*
*****************************************************************
*$Archive: /Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/Series/src/crid.c $						
*$Author: Mkraus $ 	mkrause											
*$Date: 8/08/02 10:50a $ 						
*$Modtime: 8/07/02 6:36p $ 	
*$Revision: 2 $ 	VSS version number							
*$Workfile: crid.c $ 	File name										
*$History: crid.c $ 	File history, VSS format						
 * 
 * *****************  Version 2  *****************
 * User: Mkraus       Date: 8/08/02    Time: 10:50a
 * Updated in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/Series/src
 * 
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 7/07/02    Time: 12:20p
 * Created in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/Series/src
 * 
 * *****************  Version 5  *****************
 * User: Mkraus       Date: 7/04/02    Time: 5:02p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/src
 * for new vss
 * 
 * *****************  Version 4  *****************
 * User: Mkraus       Date: 6/26/02    Time: 5:14p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/src
 * default crid handeling
 * 
 * *****************  Version 3  *****************
 * User: Mkraus       Date: 5/26/02    Time: 5:05p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/src
 * added CRDI_To/FromDocstr
 * fixed crid_cmp
 * 
 * *****************  Version 2  *****************
 * User: Mkraus       Date: 5/26/02    Time: 2:22p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/src
 * crid became a buffer not a number
 * series api use crid directlly
 * changes to store crid as buffer in all functions.
 * debug use just cridstr.
 * 
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 5/20/02    Time: 6:13p
 * Created in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/src
 * 
 * *****************  Version 1  *****************
 * User: Admin        Date: 5/20/02    Time: 5:58p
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
 */
#include "xdebug_ng.h"
#include "xvod_p.h"


#define CRID_BASE 16
/*-----------------
convert item to string
--------------------*/
PKGFUNC XSTATUS CRID_ToString  (XCRID_ID item _in_,XCHAR *str _out_){
	//XDEBUG_DEFINE_FUNC_INFO_N("CRID_ToString");

	XSTATUS stat=XSTATUS_OK;
	/*
	for (i=0;i<(CRID_BUF_SIZE*2-1);i++){
		str[i]=item.buf[i/2];
	}
	*/
	xstrcpy ((char *)str,(char *)item.buf);
	return stat;
}
/*-----------------
convert item to string
--------------------*/
PKGFUNC XSTATUS CRID_FromString  (XCRID_ID *item _out_,XCHAR *str _in_){
	//XDEBUG_DEFINE_FUNC_INFO_N("CRID_FromString");

	XSTATUS stat=XSTATUS_OK;
	xstrcpy ((char *)item->buf,(char *)str);
	return stat;
}
/*-------------------
convert item to buffer-
buffer must be size of CRID_BUF_SIZE
--------------------*/
PKGFUNC XSTATUS CRID_ToBuffer  (XCRID_ID *item _in_,XUCHAR *buf _out_){
	//XDEBUG_DEFINE_FUNC_INFO_N("CRID_ToBuffer");

	XSTATUS stat=XSTATUS_OK;
	xmemcpy (buf,item,sizeof (XCRID_ID));

	/*XDEBUG_HIGH_REPORT_5(0u, "[%c,%c,%c,%c,%c]\n",
				buf[0],buf [1],buf[2],buf[3],buf[4]);
				*/
	return stat;
}
/*-----------------
convert item to string
--------------------*/
PKGFUNC XSTATUS CRID_FromBuffer  (XCRID_ID *item _out_,XUCHAR *buf _in_){
	//XDEBUG_DEFINE_FUNC_INFO_N("CRID_FromBuffer")

	XSTATUS stat=XSTATUS_OK;
	xmemcpy (item,buf,sizeof (XCRID_ID));

	/*XDEBUG_HIGH_REPORT_5(0u, "[%x][%c,%c,%c,%c,%c]\n",
				buf[0],buf [1],buf[2],buf[3],buf[4]);*/

	return stat;
}
/*-----------------
compare Crids
--------------------*/
PKGFUNC XSTATUS CRID_Clone (XCRID_ID *target _out_,XCRID_ID source _in_){
	//XDEBUG_DEFINE_FUNC_INFO_N("CRID_Clone");

	XSTATUS stat=XSTATUS_OK;
	*target=source;
	return stat;
}
/*-----------------
compare Crids
--------------------*/
PKGFUNC XLONG CRID_Cmp  (XCRID_ID target _in_,XCRID_ID source _in_){
	//XDEBUG_DEFINE_FUNC_INFO_N("CRID_Cmp");

	XLONG dif;
	dif = (XLONG) xstrcmp ((char *)target.buf,(char *)source.buf);
	return dif;
}
/*===========================================================================*/
/*								EOF:crid								     */
/*===========================================================================*/



