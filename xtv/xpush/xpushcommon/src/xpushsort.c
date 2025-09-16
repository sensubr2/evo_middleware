/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: sort functions

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xpushcommon_common.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, XPSH)

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*Unicode*/
XLONG  ASCIIKoreanUNIcodeCharSort(XUCHAR *name1, XUCHAR *name2);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PKGFUNC int XPUSHSORT_Priority (XSIGNUP_LIST_HANDLE signup_list_handle, XUSHORT row1, XUSHORT row2){

XDEBUG_DEFINE_FUNC(XPUSHSORT_Priority) 	XSTATUS stat=X_OK;
	XSIGNUP_HANDLE signup_handle1;
	XSIGNUP_HANDLE signup_handle2;
	XULONG priority1=0;
	XULONG priority2=0;
	int ret=0;

	signup_handle1.id=0;
	signup_handle1.row=0;
	signup_handle2.id=0;
	signup_handle2.row=0;

TRACEMSG("");
	/*set rows*/
	if (stat==X_OK){
		stat=XSIGNUP_DB_RowToHandle (signup_list_handle,row1,&signup_handle1);
	}
	if (stat==X_OK){
		stat=XSIGNUP_DB_RowToHandle (signup_list_handle,row2,&signup_handle2);
	}
	/*get prioirties*/
	if (stat==X_OK){
		stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle1,E_XSIGNUP_PROP_BOOKING_PRIORITY,&priority1);
	}
	if (stat==X_OK){
		stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle2,E_XSIGNUP_PROP_BOOKING_PRIORITY,&priority2);
	}
	if (stat==X_OK){
		ret=(int)(priority1-priority2);
        /*NA@NDS changed as part of CQ60596*/
        ret=-ret;
        /*end of change*/
	}
	else {
		ret=0;
	}
	if (ret==0){
	    ret=(int) XSIGNUP_HandleCmp (signup_handle1,signup_handle2);
	}
 
	return (ret);
}
/*===========================================================================*/
PKGFUNC int XPUSHSORT_ExpirationTime (XSIGNUP_LIST_HANDLE signup_list_handle, XUSHORT row1, XUSHORT row2){
	XSTATUS stat=X_OK;
	XSIGNUP_HANDLE signup_handle1 = {0,0};
	XSIGNUP_HANDLE signup_handle2 = {0,0};
	XTIME		   time1		  = {0,0};
	XTIME		   time2		  = {0,0};
	int ret=0;

	/*set rows*/
	if (stat==X_OK){
		stat=XSIGNUP_DB_RowToHandle (signup_list_handle,row1,&signup_handle1);
	}
	if (stat==X_OK){
		stat=XSIGNUP_DB_RowToHandle (signup_list_handle,row2,&signup_handle2);
	}
	/*get prioirties*/
	if (stat==X_OK){
		stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle1,E_XSIGNUP_PROP_EXPIRE_TIME,&(time1.time));
	}
	if (stat==X_OK){
		stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle2,E_XSIGNUP_PROP_EXPIRE_TIME,&(time2.time));
	}
	if (stat==X_OK){
		ret=(int) TDATE_Diff (time1,time2);
	}
	else {
		ret=0;
	}
	if (ret==0){
	    ret=(int) XSIGNUP_HandleCmp (signup_handle1,signup_handle2);
	}
	return (ret);
}
/*===========================================================================*/
/*Unicode*/
/* XLONG  ASCIIKoreanUNIcodeCharSort(XUCHAR *name1, XUCHAR *name2);  <- already declared on top*/

PKGFUNC int XPUSHSORT_Name (XSIGNUP_LIST_HANDLE signup_list_handle, XUSHORT row1, XUSHORT row2){
	XSTATUS stat=X_OK;
	XSIGNUP_HANDLE signup_handle1;
	XSIGNUP_HANDLE signup_handle2;
	XUCHAR name1 [SIGNUP_SHORT_NAME_SIZE];
	XUCHAR name2 [SIGNUP_SHORT_NAME_SIZE];
	int ret=0;

	signup_handle1.id=0;
	signup_handle1.row=0;
	signup_handle2.id=0;
	signup_handle2.row=0;

	/*set rows*/
	if (stat==X_OK){
		stat=XSIGNUP_DB_RowToHandle (signup_list_handle,row1,&signup_handle1);
	}
	if (stat==X_OK){
		stat=XSIGNUP_DB_RowToHandle (signup_list_handle,row2,&signup_handle2);
	}
	/*get prioirties*/
	if (stat==X_OK){
		stat=XSIGNUP_GetPropStringInternal (signup_list_handle,signup_handle1,E_XSIGNUP_PROP_SHORT_NAME,name1);
	}
	if (stat==X_OK){
		stat=XSIGNUP_GetPropStringInternal (signup_list_handle,signup_handle2,E_XSIGNUP_PROP_SHORT_NAME,name2);
	}
	if (stat==X_OK){
#ifndef XTVSER_CONFIG_PROJECT_SKYLIFE
		ret=xstrcmp ((char *)name1,(char *)name2);
#else/*Unicode*/
		ret = ASCIIKoreanUNIcodeCharSort((XUCHAR *)name1, (XUCHAR *)name2);
#endif

	}
	else {
		ret=0;
	}
	if (ret==0){
	    ret=(int) XSIGNUP_HandleCmp (signup_handle1,signup_handle2);
	}
	return (ret);
}

/*===========================================================================*/
/* [SY@NDS, 30/06/05] Added for SkyLA */
PKGFUNC int XPUSHSORT_BookingTime  (XSIGNUP_LIST_HANDLE signup_list_handle, XUSHORT row1, XUSHORT row2)
{
	XSTATUS		   stat = X_OK;
	XSIGNUP_HANDLE signup_handle1 = {0,0};
	XSIGNUP_HANDLE signup_handle2 = {0,0};
	XTIME		   booking_time1  = {0,0};
	XTIME	       booking_time2  = {0,0};
	int			   ret = 0;

	/* Set rows */
	if (stat == X_OK)
	{
		stat = XSIGNUP_DB_RowToHandle (signup_list_handle,row1,&signup_handle1);
	}
	if (stat == X_OK)
	{
		stat = XSIGNUP_DB_RowToHandle (signup_list_handle,row2,&signup_handle2);
	}
	/* Get booking times */
	if (stat == X_OK)
	{
		stat = XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle1,E_XSIGNUP_PROP_BOOKING_TIME,&(booking_time1.time));
	}
	if (stat == X_OK)
	{
		stat = XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle2,E_XSIGNUP_PROP_BOOKING_TIME,&(booking_time2.time));
	}
	/* Compare booking times. In case they are not available, compare signup handles */
	if (stat == X_OK)
	{
		ret = (int) TDATE_Diff (booking_time1,booking_time2);
	}
	if (ret == 0)
	{
		ret = (int) XSIGNUP_HandleCmp (signup_handle1,signup_handle2);
	}

	return (ret);
}
/* -- End of change -- */

/*===========================================================================*/
PKGFUNC int XPUSHSORT_BookingTime_Reverse  (XSIGNUP_LIST_HANDLE signup_list_handle, XUSHORT row1, XUSHORT row2)
{
	XSTATUS		   stat = X_OK;
	XSIGNUP_HANDLE signup_handle1 = {0,0};
	XSIGNUP_HANDLE signup_handle2 = {0,0};
	XTIME		   booking_time1  = {0,0};
	XTIME	       booking_time2  = {0,0};
	int			   ret = 0;

	/* Set rows */
	if (stat == X_OK)
	{
		stat = XSIGNUP_DB_RowToHandle (signup_list_handle,row1,&signup_handle1);
	}
	if (stat == X_OK)
	{
		stat = XSIGNUP_DB_RowToHandle (signup_list_handle,row2,&signup_handle2);
	}
	/* Get booking times */
	if (stat == X_OK)
	{
		stat = XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle1,E_XSIGNUP_PROP_BOOKING_TIME,&(booking_time1.time));
	}
	if (stat == X_OK)
	{
		stat = XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle2,E_XSIGNUP_PROP_BOOKING_TIME,&(booking_time2.time));
	}
	/* Compare booking times. In case they are not available, compare signup handles */
	if (stat == X_OK)
	{
		ret = (int) TDATE_Diff (booking_time1,booking_time2);
	}
	if (ret == 0)
	{
		ret = (int) XSIGNUP_HandleCmp (signup_handle1,signup_handle2);
	}
       /*for making the booking time Reverse*/
	ret=-ret;

	return (ret);
}
/********************************** EOF **********************************************/
