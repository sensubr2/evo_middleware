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
*  File Name           :  criddoc-crid document structure
*  Author              :
*  Originated          :  10/03/02  11:00:00
*
*  Description         : Analyze Series DTD
*					   :
*                      : 
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 15 $$Author: Mkraus $$Date: 1/15/04 8:56p $
*
******************************************************************************/


/****************************************************************
*							VSS									*
*****************************************************************
*$Archive: /Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3.1/XTVSer/Series/src/criddoc.c $						
*$Author: Mkraus $ 	mkrause											
*$Date: 1/15/04 8:56p $ 						
*$Modtime: 1/13/04 5:28p $ 	
*$Revision: 15 $ 	VSS version number							
*$Workfile: criddoc.c $ 	File name										
*$History: criddoc.c $ 	File history, VSS format						
 */
#include "xdebug_ng.h"
#include "xvod_p.h"

XDEBUG_DEFINE_FILE(__FILE__, SERS)

#define MJD_DAY						(SEC_PER_DAY)
#define MJD_HALF_DAY				(MJD_DAY/2)
#define MJD_MAX_USHORT_PLUS_ONE		(65536) /*MAX_USHORT+1*/

/*--------------------------------------------------
parse a string to few locators
-------------------------------------------------*/
PRVFUNC XSTATUS CRIDDOC_LocatorsParser (XCRID_CONTEXT  *context  _in_,
										XUCHAR *str _in_,
										XLOCATION  *locations  _out_,
										XULONG *size _out_
										);
/*--------------------------------------------------
parse a string to location
-------------------------------------------------*/
PRVFUNC XSTATUS CRIDDOC_ParseLocation (XCRID_CONTEXT  *context  _in_,
									   XSTRING locate_str _in_,
								XLOCATION *location _out_);
/*------------------------------
parse mjd time
------------------------------*/
PRVFUNC XSTATUS CRIDDOC_ParseMjdTimeHex (XSTRING time_str _in_,
										XUSHORT offset,
										XBOOL with_day_time,
										XTIME *time _out_);
/*------------------------------
parse mjd time
------------------------------*/
PRVFUNC XSTATUS CRIDDOC_ParseMjdTimeB64 (XSTRING time_str _in_,
										XUSHORT offset,
										XBOOL with_day_time,
										XTIME *time _out_);

/*================================================*/
/*--------------------------------------
convert char to hexa
--------------------------------------*/
PKGFUNC int CharToHexa (char c){

	int val=-1;
	if ((c>='0')&&(c<='9')){
		val=c-'0';
	}
	else if ((c>='a')&&(c<='f')){
		val=c-'a'+10;
	}
	else if ((c>='A')&&(c<='F')){
		val=c-'A'+10;
	}
	return val;
}
/*----------------------------
char to hexa value
-------------------------*/
PKGFUNC XUSHORT HexStrToXushort (XCHAR *str,XUSHORT offset){
	
	int i;
	XUSHORT size;
	XUSHORT len;
	XUSHORT res=0;
	size =sizeof (XUSHORT);
	size=size*2;			/*as char size is 16 bit and byte is 32*/
	
	len=xstrlen ((char *)str);
	if (size>len)
		size=len;

	for (i=0;i<size;i++){
		res=res*16+CharToHexa (str [offset+i]);
	}
	return res;
}
/*----------------------------
char to hexa value
-------------------------*/
PKGFUNC XULONG HexStrToXulong (XCHAR *str,XUSHORT offset){
	int i;
	XUSHORT size;
	XUSHORT len;
	XULONG res=0;
	size =sizeof (XULONG);
	size=size*2;			/*as char size is 16 bit and byte is 32*/
	
	len=xstrlen ((char *)str);
	if (size>len)
		size=len;

	for (i=0;i<size;i++){
		res=res*16+CharToHexa (str [offset+i]);
	}
	return res;
}
/*========================================================
FUNCTIONS CODE
=========================================================*/



/*--------------------------
get series info-
for series node
note:some properties aren't used, 
as they aren't used in psc
------------------------*/
PKGFUNC XSTATUS CRIDDOC_EventLocations (XCRID_CONTEXT  *context  _in_,	/*the document context*/
								XCRID_NODE *node _in_,				/*the event node*/
								XLOCATION list [MAX_LOCATIONS] _out_,/*locators*/
								XULONG *num	_out_					/*size*/
								){

	XDEBUG_DEFINE_FUNC(CRIDDOC_EventLocations)
	XCHAR locators_str	[LOCATORS_ATT_SIZE];					/*locators*/
	XSTATUS stat=XSTATUS_OK;											/*function status*/
	
	/*get locators*/
	if (stat==XSTATUS_OK){
		stat=CRIDDOM_elementAttribute (context,node,(XCHAR *)LOCATORS_ATT,locators_str);
	}
	if (stat==XSTATUS_OK){
		stat=CRIDDOC_LocatorsParser (context,(XUCHAR *)locators_str,list,num);
	}

	if ((CRIDDOM_IsErr (stat)==XTRUE)||( (*num)==0 ) ){
		XDEBUG_HIGH_REPORT_1(0u, "LOCATORS:att:%10s,are missing\n",LOCATORS_ATT);
		stat=E_CRIDDOM_WRONG_DTD;
	}
	return stat;
}
/*---------------------------------
convert location string to locator
---------------------------------*/
PUBFUNC XSTATUS CRIDDOC_GetExpiration (XCRID_CONTEXT  *context  _in_,	/*the document context*/
								XCRID_NODE *node _in_,
								XTIME *time _out_){

	//XDEBUG_DEFINE_FUNC_INFO_N ("CRIDDOC_GetExpiration");
	
	XUCHAR exp_str [EXPIRY_ATT_SIZE];
	XSTATUS stat=XSTATUS_OK;

	if (stat==XSTATUS_OK){
		stat=CRIDDOM_elementAttribute (context,node,(XCHAR *)EXPIRY_ATT,(XCHAR *)exp_str);
	}
	if (stat==XSTATUS_OK){
		stat=CRIDDOC_ParseMjdTimeHex (exp_str,0,XFALSE,time);
	}
	return stat;
}
/*-----------------
Get Series ID
--------------------*/
PUBFUNC XSTATUS CRIDDOC_GetID  (XCRID_CONTEXT *context,XCRID_NODE *node _in_,XCRID_ID *ser_id){

	XDEBUG_DEFINE_FUNC(CRIDDOC_GetID)

	XCHAR cridstr [CRID_STR_SIZE+1];	/*crid str*/
	XSTATUS stat=XSTATUS_OK;

	if (stat==XSTATUS_OK){
		stat=CRIDDOM_elementAttribute(context,node,(XCHAR *)SER_ID_ATT,cridstr);
	}
	if (stat==XSTATUS_OK){
		XDEBUG_HIGH_REPORT_1(0u, "str:%s\n",cridstr);
		stat=CRID_FromString (ser_id,cridstr);
	}
	return stat;
}
/*---------------------------------
convert location string to locator
---------------------------------*/
PRVFUNC XSTATUS CRIDDOC_ParseMjdTimeHex (XSTRING time_str _in_,
										XUSHORT first_offset,
										XBOOL with_day_time,
								XTIME *time _out_){

	XDEBUG_DEFINE_FUNC(CRIDDOC_ParseMjdTimeHex)
	
	TDATE_MODIFIED_JULIAN_DATE mjd_time;
	XUSHORT start_time2=0;
	XUSHORT offset;
	XSTATUS stat=XSTATUS_OK;

#ifdef SERIES_CONFIG_XVOD_DEBUG_ON
	TDATE_GREGORIAN gtime;
#endif /*SERIES_CONFIG_XVOD_DEBUG_ON*/

	/*note : start time 2 :
	if start time 2 is today and after: its time=real_time/2 i.e. real_time=time*2

	if its from yesterday or bfore , its time=MJD_MAX_USHORT_PLUS_ONE-(real_time+1)/2
	i.e. real_time= MJD_MAX_USHORT_PLUS_ONE*2 -time*2-1-but that's how far it is from yesterday.
	I think if yesterday, what needs to be done is get today 0:0:0 and do delete of day_time*2*1000
  For mean while assume its today onwards since:
  in expiration you need to care for day only 
  in locators its only from today onwards.
  note:its in mili seconds
	*/
	
	XDEBUG_HIGH_REPORT_1(0u, "time_str:%10s\n",time_str);
	
	mjd_time.mjd=0;

	offset=first_offset;
	
	mjd_time.mjd=HexStrToXushort ((XCHAR *)time_str,offset);

	if (with_day_time==XTRUE){
		offset=offset+4;
		start_time2=HexStrToXushort ((XCHAR *)time_str,offset);
	
		if(start_time2 < MJD_HALF_DAY) /* today */
		{
			mjd_time.day_time = ((XLONG) start_time2) * 2;
		}
		else /* yesterday */
		{
			/*should mjd be mjd-- ?*/
			mjd_time.day_time = MJD_DAY - ( (MJD_MAX_USHORT_PLUS_ONE - ((XLONG)start_time2) ) * 2) +1;
		}
	}
	else {
		mjd_time.day_time=0;
	}
	stat=TDATE_FromMJD (&mjd_time,time);

#ifdef SERIES_CONFIG_XVOD_DEBUG_ON
	TDATE_ToGregorian (*time,&gtime);
	XDEBUG_HIGH_REPORT_6(0u, "%d-%d-%d %d:%d:%d\n",
		gtime.year,gtime.month,gtime.day,
		gtime.hours,gtime.mins,gtime.secs);
#endif
	return stat;
}
/*---------------------------------
convert location string to locator
---------------------------------*/
PRVFUNC XSTATUS CRIDDOC_ParseMjdTimeB64 (XSTRING time_str _in_,
										XUSHORT first_offset,
										XBOOL with_day_time,
								XTIME *time _out_){

	XDEBUG_DEFINE_FUNC(CRIDDOC_ParseMjdTimeB64)

	
	TDATE_MODIFIED_JULIAN_DATE mjd_time;
	XUSHORT start_time2=0;
	XCHAR *p_str;
	XSTATUS stat=XSTATUS_OK;

#ifdef SERIES_CONFIG_XVOD_DEBUG_ON
	TDATE_GREGORIAN gtime;
#endif /*SERIES_CONFIG_XVOD_DEBUG_ON*/


	/*note : start time 2 :
	if start time 2 is today and after: its time=real_time/2 i.e. real_time=time*2

	if its from yesterday or bfore , its time=MJD_MAX_USHORT_PLUS_ONE-(real_time+1)/2
	i.e. real_time= MJD_MAX_USHORT_PLUS_ONE*2 -time*2-1-but that's how far it is from yesterday.
	I think if yesterday, what needs to be done is get today 0:0:0 and do delete of day_time*2*1000
  For mean while assume its today onwards since:
  in expiration you need to care for day only 
  in locators its only from today onwards.
  note:its in mili seconds
	*/
	
	
	p_str=(XCHAR *)time_str;
	p_str+=first_offset;
	memcpy_to_short (&mjd_time.mjd,(XUCHAR *)p_str);

	p_str+=sizeof (XUSHORT);

	if (with_day_time==XTRUE){
		memcpy_to_short (&start_time2,(XUCHAR *)p_str);
		*p_str+=sizeof (XUSHORT);

		if(start_time2 < MJD_HALF_DAY) /* today */
		{
			mjd_time.day_time = ((XLONG) start_time2) * 2;
		}
		else /* yesterday */
		{
			/*should mjd be mjd-- ?*/
			mjd_time.day_time = MJD_DAY - ((MJD_MAX_USHORT_PLUS_ONE - ((XLONG)start_time2) ) * 2) +1;
		}
	}
	else {
		mjd_time.day_time=0;
	}
	stat=TDATE_FromMJD (&mjd_time,time);

#ifdef SERIES_CONFIG_XVOD_DEBUG_ON
	TDATE_ToGregorian (*time,&gtime);
	XDEBUG_HIGH_REPORT_6(0u, "%d-%d-%d %d:%d:%d\n",
		gtime.year,gtime.month,gtime.day,
		gtime.hours,gtime.mins,gtime.secs);
#endif
	return stat;
}

/*---------------------------------
convert location string to locator
---------------------------------*/
PRVFUNC XSTATUS CRIDDOC_ParseLocation (XCRID_CONTEXT  *context  _in_,
									   XSTRING locate_str_org _in_,
										XLOCATION *location _out_){

	XDEBUG_DEFINE_FUNC(CRIDDOC_ParseLocation)


	XCHAR locate_str [LOCATOR_SIZE_BINARY+1];
	int locate_str_len;
	MW_EVENT_REF mw_ev;
	XCHAR *p_str;
	XSTATUS stat=XSTATUS_OK;
#ifdef SERIES_CONFIG_SERIES_QC_TEST
	XCRID_ID crid;
#endif

	memset (&mw_ev,0,sizeof (MW_EVENT_REF));

	/*init*/
	location->time.time=0;
	location->time.milli=0;
	location->duration=0;
	/*base64 changing*/
	if (stat==XSTATUS_OK){
		b64_decode ((char *)locate_str_org, strlen ((char *)locate_str_org),(char *) locate_str,&locate_str_len);
		locate_str [locate_str_len]='\0';
		p_str=locate_str;
	}
	/*get locator*/
	if (stat==XSTATUS_OK){
		memcpy_to_short (&(mw_ev.service_ref.channel_key),(XUCHAR *)p_str);
		p_str=p_str+sizeof (XUSHORT);
		memcpy_to_short (&(mw_ev.event_id),(XUCHAR *)p_str);
		p_str=p_str+sizeof (XUSHORT);
		mw_ev.service_ref.svl_id= ASTRA_SVL_ID;

#ifdef SERIES_CONFIG_SERIES_QC_TEST
		CRIDDOC_GetID (context,&(context->crid_node),&crid);
		XDEBUG_HIGH_REPORT_6(0u, "LOCATOR:0x%8s:<%15s>,[%d][%d,%d:%d]\n",
			crid.buf,
			locate_str_org,
			mw_ev.service_ref.flags,
			mw_ev.service_ref.channel_key,
			mw_ev.service_ref.svl_id,
			mw_ev.event_id);
#endif

		stat=XMW_LOCATOR_MakeEvent (XTRUE,mw_ev,&(location->locator));
	}
	/*get time*/
	if (stat==XSTATUS_OK)
		stat=CRIDDOC_ParseMjdTimeB64 ((XSTRING) locate_str,2*sizeof (XUSHORT),XTRUE,&(location->time));
	/*get duration-duration isn't sent so it will be calulated as half an hour*/	
	if (stat==XSTATUS_OK){
		location->duration=30*MILI_PER_MIN;
	}
	return stat;

}
/*----------------------------------------
parse a string of locators as locators come one after the other:
for example:
assume locators are:
A: channel 1, event id 15, day is 9 mjd and time is 0 
B: channel 1, event id 16, day is 10 mjd and time is 0 
string will be:
"010E0900010F0A00"
----------------------------------------*/
PRVFUNC XSTATUS CRIDDOC_LocatorsParser (XCRID_CONTEXT  *context  _in_,
										XUCHAR *str _in_,
							  XLOCATION  *locations _out_,
							  XULONG *size
							 ){

	XDEBUG_DEFINE_FUNC(CRIDDOC_LocatorsParser)

	int i=0;
	int j=0;
	int len=0;
	/*int modu=0;*/
	XULONG count_words=0;
	XUCHAR locate_str [LOCATOR_SIZE+2];
	XSTATUS stat=XSTATUS_OK;

	*size=0;
	len=xstrlen ((char *)str);
	/*ignore last \0--seems len already not include it*/
	/*modu=((len)%(LOCATOR_SIZE));*/
	

	/*XDEBUG_HIGH_REPORT_3(0u, "len=%d,size=%d,modu=%d\n",len,LOCATOR_SIZE,modu);*/
	j=0; 
	for (i=0;i<len;i++){
		locate_str [j]=str[i];
		j++;
		if (j==LOCATOR_SIZE){
			locate_str [LOCATOR_SIZE]='\0';
			XDEBUG_HIGH_REPORT_2(0u, "---%d:%s\n",count_words,str);
			stat=CRIDDOC_ParseLocation (context,locate_str,&(locations [count_words]));
			count_words++;
			j=0;
		}
	}
	*size=count_words;
	return stat;
}
/*-------------------------------------
Find Index of a locator in a list
-------------------------------------*/
PKGFUNC XSTATUS CRIDDOC_FindLocationIndex (XLOCATION *location _in_,
											XLOCATION  *locations  _in_,
											XULONG size _in_,
											XULONG *pIndex){
	//XDEBUG_DEFINE_FUNC_INFO_N ("CRIDDOC_FindLocationIndex");

	int i=0;
	int len=(int) size;
	XSTATUS stat=XSTATUS_OK;

	*pIndex=MAX_LOCATIONS+1;
	/*find according to locator only-ignores time and duration*/
	for (i=0;i<len;i++){
		if (XLOCATOR_Cmp (location->locator,locations[i].locator)==0){
			*pIndex=(XULONG) i;
			break;
		}
	}
	return stat;
}
/*===========================================================================*/
/*								EOF:criddoc									 */
/*===========================================================================*/
