
/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: manual re-occuring code

  ===========================================================================
  VSS file:    $Workfile: ManRec.c $    $Revision: 34 $
  VSS last change:    $Author: Mfriedma $    $Date: 11/03/04 3:16p $    $Modtime: 11/02/04 3:50p $
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */

#include "xtvtypes.h"
#include "tdate.h"
#ifdef XPUSH_CONFIG_MANREC
#include "xpushcommon_common.h"
#include "xstring.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/




XDEBUG_DEFINE_FILE(__FILE__, XPSH)

#define MANREC_RESOLVE_DURATION (MILI_PER_MIN)
//#define MANREC_RESOLVE_DURATION (MILI_PER_DAY)


typedef enum  {
E_MANREC_REOCCUR_SUN=0,
E_MANREC_REOCCUR_MON=1,
E_MANREC_REOCCUR_TUES=2,
E_MANREC_REOCCUR_WED=3,
E_MANREC_REOCCUR_THURS=4,
E_MANREC_REOCCUR_FRI=5,
E_MANREC_REOCCUR_SAT=6,
E_MANREC_REOCCUR_DAILY=7,
E_MANREC_REOCCUR_WKDAY=8,
E_MANREC_REOCCUR_WKEND=9,
E_MANREC_REOCCUR_SELECT_DAYS=10,
E_MANREC_REOCCUR_LAST=11
}E_MANREC_REOCCUR_;
typedef XUCHAR E_MANREC_REOCCUR;

typedef enum {
E_MANREC_PARSER_CRID=0,
E_MANREC_PARSER_COMMA1,
E_MANREC_PARSER_COMMA2,
E_MANREC_PARSER_MANUAL,
E_MANREC_PARSER_CHANNEL,
E_MANREC_PARSER_RECURRANCE,
E_MANREC_PARSER_FIRST_DATE,
E_MANREC_PARSER_START_TIME,
E_MANREC_PARSER_DURATION,
E_MANREC_PARSER_LAST
} E_MANREC_PARSER;

typedef struct _MANREC {
	XSIGNUP_LIST_HANDLE man_handle;
	XCATHANDLE cat_handle;
	XSTATUS fatal_error;
} MANREC;

static MANREC manrec_this;
/*****************************************************************************\
  \Functions Declarations
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
PRVFUNC MANREC* MANREC_GetThis (void);
/*!<
  \Description: return manrec object
  \Returns: 
\*---------------------------------------------------------------------------*/


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS 	MANREC_ParseLocator (_in_ XSTRING str ,_out_ XLOCATOR *pLocator);
/*!<
  \Description: parse the reoccur string
  \Parameters: 
      \- str : string 
      \- pLocator : locator
  \Returns: 
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS 	MANREC_ParseReoccur (_in_ XSTRING str ,_out_ E_MANREC_REOCCUR *pReoccur);
/*!<
  \Description: parse the reoccur string
  \Parameters: 
      \- str : string 
      \- pReoccur : frequency
  \Returns: 
\*---------------------------------------------------------------------------*/


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS MANREC_ResolveSignup (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
							_in_ XSIGNUP_HANDLE signup_handle);
/*!<
  \Description: 
  \Parameters: 
      \- signup_list_handle : db view
      \- signup_handle : handle to signup
  \Returns: 
\*---------------------------------------------------------------------------*/


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS MANREC_SetReoccur (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
								_in_ XSIGNUP_HANDLE signup_handle,
								_in_ XUCHAR freq,
								_in_ XUCHAR hours,
								_in_ XUCHAR mins,
								_in_ XUCHAR secs);
/*!<
  \Description: 
  \Parameters: 
      \- signup_list_handle : db view
      \- signup_handle : the specific signup
      \- freq : frequncy
      \- hours : hours
      \- mins : minutes
      \- secs : seconds
  \Returns: 
\*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
PRVFUNC  XSTATUS MANREC_GetReoccur (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
								_in_ XSIGNUP_HANDLE signup_handle,
								_out_ XUCHAR *pReoccur,
								_out_ XUCHAR *pHours,
								_out_ XUCHAR *pMins,
								_out_ XUCHAR *pSecs);
/*!<
  \Description: 
  \Parameters: 
      \- signup_list_handle : db view
      \- signup_handle : the specific signup
      \- freq : frequncy
      \- hours : hours
      \- mins : minutes
      \- secs : seconds
  \Returns: 
\*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS MANREC_Parse (_in_ XPUSH_CRID crid,
							_out_ TDATE_GREGORIAN *pGreg,
							_out_ XLONG *pDuration,
							_out_ E_MANREC_REOCCUR *pReoccur,
			                _out_ XLOCATOR *pLocator);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS MANREC_ToLocal (_in_ XTIME base_time,_out_ XTIME *pLocal); 
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS MANREC_DayInReoccur (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
							_in_ XSIGNUP_HANDLE signup_handle,
							_in_ E_MANREC_REOCCUR freq,
							_in_ XUCHAR wkday,
							_out_ XBOOL*is_book);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS MANREC_BookEvent (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
							_in_ XSIGNUP_HANDLE signup_handle,
							_in_ XCATHANDLE cat_handle,
							_in_ XLOCATOR *pLocator,
							_in_ XTIME *pTime,
							_in_ XTIME current_time,
							_in_ XLONG duration);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS MANREC_SetToBeginningOfDay(_in_out_ XTIME* date_time);
/*---------------------------------------------------------------------------*/
XSTATUS TDATE_GetDST_DiffEx( _in_  XTIME from_future_utc_time,
						     _in_  XTIME to_future_utc_time,
                             _out_ XLONG *pDST_Diff,
							 _out_ XBOOL *is_missing_hour);
/*****************************************************************************\
  \Functions Implementations
\*****************************************************************************/

PRVFUNC MANREC* MANREC_GetThis (void){
	return (&manrec_this);
}
/*===========================================================================*/
PKGFUNC XSTATUS MANREC_Init (XCATHANDLE cat_handle){
	XDEBUG_DEFINE_FUNC(MANREC_Init)
	XSTATUS stat=X_OK;
	MANREC *this;
	

	this=MANREC_GetThis ();
	this->cat_handle=cat_handle;

	if (stat==X_OK){
		stat=XSIGNUP_OpenInternal (&(this->man_handle),(XSTRING)"MANREC",XSIGNUP_FILTER_MANUAL_REC,XSIGNUP_SORT_EXPIRATION_TIME);
	}
	
	this->fatal_error=stat;
	return (stat);
}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS MANREC_Resolve (void){
/*!<
  \Description: to be called by timer-resolve all manual record crids
  \Returns: 
\*---------------------------------------------------------------------------*/

	XDEBUG_DEFINE_FUNC(MANREC_Resolve)
	XSTATUS stat=X_OK;						/*function status*/
	XSTATUS lock_stat=X_ERROR;				/*lock status*/
	MANREC *this;							/*this object*/
	XBOOL is_del=XFALSE;					/*is signup deleted*/
	XBOOL is_temp=XFALSE;					/*is signup temporary*/
	XSIGNUP_LIST_HANDLE signup_list_handle;	/*signup view*/
	XSIGNUP_HANDLE new_handle;				/*current handle in loop*/
	XSIGNUP_HANDLE old_handle;				/*previous handlein loop*/
	XTIME current_time = {0,0}; 			/*current time*/

	this=MANREC_GetThis ();
	stat=this->fatal_error;
	

	if (stat==X_OK){
		stat=TDATE_GetCurrent (&current_time);
	}

	/*first-out of loop -can be locked*/
	if (stat==X_OK){
		signup_list_handle=this->man_handle;
		stat=XSIGNUP_FindFirst(signup_list_handle,&new_handle);
	}

	if (stat !=X_OK){
		XDEBUG_LOW_REPORT_3(0u, "[%d,%d],0x%x\n",new_handle.id,new_handle.row,stat);
	}
	/*loop: each time we do write lock, check if handle is valid,and if so, check if needs to be deleted.
	after wards, skip to next handle and delete if needed*/
	while (stat==X_OK){
		is_del=XFALSE;
		is_temp=XFALSE;
		/*lock on every iteration*/
		if (stat==X_OK){
			lock_stat=XSIGNUP_WriteLock (signup_list_handle);
		}
		if ((lock_stat!=X_OK)&&(stat==X_OK)){
			stat=lock_stat;
		}
		/*check if signup handle is valid*/
		if (stat==X_OK){
			stat=XSIGNUP_DB_SetHandle (signup_list_handle,new_handle);
		}
		/*check if needs to be deleted by condition*/
		if (stat==X_OK){
			stat=XSIGNUP_IsDel (signup_list_handle,new_handle,&is_del);
		}
		/*check if needs to be deleted by condition*/
		if (stat==X_OK){
			stat=XSIGNUP_GetPropBoolInternal (signup_list_handle,new_handle,E_XSIGNUP_PACK_PROP_TEMP,&is_temp);
		}
		/*if not del needs to resolve*/
		if ((stat==X_OK)&&(is_del==XFALSE)&&(is_temp==XFALSE)){
			stat=MANREC_ResolveSignup (signup_list_handle,new_handle);
			/* don't let an error in one signup, kill all of the others */
			if (stat != X_OK) {
				XDEBUG_LOW_REPORT_1(0u, "ERROR %d in MANREC_ResolveSignup", stat);
				stat = X_OK;
			}
		}
		/*find next*/
		if (stat==X_OK){
			old_handle=new_handle;
			stat=XSIGNUP_FindNextInternal (signup_list_handle,old_handle,&new_handle);
		}
		if (stat !=X_OK){
			XDEBUG_LOW_REPORT_3(0u, "[%d,%d],0x%x",new_handle.id,new_handle.row,stat);
		}
		/*unlock before loop iteration*/
		if (lock_stat==X_OK){
			lock_stat=XSIGNUP_WriteUnlock (signup_list_handle);
		}
		if ((lock_stat!=X_OK)&&(stat==X_OK)){
			stat=lock_stat;
		}
	}/*end of loop*/
	if (stat==W_XSIGNUP_NO_ITEM){
		stat=X_OK;
	}

#ifdef XPUSH_CONFIG_LIMIT_FUTURE_BOOKINGS
	if (stat == X_OK) {
		stat = XPUSHBOOKER_MakeSpaceinToDo(XPUSH_MAX_BACKGROUND_TODO_PROGRAMS);
	/* nothing to do if trimming ToDo list failed */
	if ((stat == W_XSIGNUP_OVER_SIZE) || (stat == W_XSIGNUP_CANT_DEL))
	{
		stat = X_OK;
	}
	}
#endif /* XPUSH_CONFIG_LIMIT_FUTURE_BOOKINGS */

	return stat;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS MANREC_SetManrec (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
								 _in_ XSIGNUP_HANDLE signup_handle){
/*!<
  \Description: set signup to manrec
  \Parameters: 
      \- signup_list_handle : db view
      \- signup_handle : the signup handle
  \Returns: 
\*---------------------------------------------------------------------------*/

	XSTATUS stat=X_OK;
	stat=XSIGNUP_SetPropBoolInternal (signup_list_handle,signup_handle,
		E_XSIGNUP_PACK_PROP_MANREC,XTRUE);
	return stat;
}
/*===========================================================================*/
PKGFUNC XSTATUS MANREC_IsManrec (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
								 _in_ XSIGNUP_HANDLE signup_handle,
								 _out_ XBOOL *pIsManrec){

	XSTATUS stat=X_OK;
	stat=XSIGNUP_GetPropBoolInternal (signup_list_handle,signup_handle,
		E_XSIGNUP_PACK_PROP_MANREC,pIsManrec);
	return stat;
}

/*===========================================================================*/
PKGFUNC XSTATUS MANREC_Add (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
							_in_ XSIGNUP_HANDLE signup_handle){

		XDEBUG_DEFINE_FUNC(MANREC_Add)
		XSTATUS stat=X_OK;		/*function status*/
		XTIME current_time = {0,0};	/*current time*/
		XTIME local_time   = {0,0};	/*current local time*/
		TDATE_GREGORIAN greg;	/*gregorian time*/
		TDATE_GREGORIAN local_greg;	/*gregorian time*/
		XLONG diff=0;			/*diff between times*/
		XUCHAR hours=0;			/*store*/
		XUCHAR mins=0;			/*store*/
		XUCHAR secs=0;			/*store*/
		XLONG duration=0;		/*duration*/
		XBOOL is_book		= XFALSE;	/*needs to be booked at that day*/
		E_MANREC_REOCCUR freq = E_MANREC_REOCCUR_LAST;	/*recurrence*/
		XLOCATOR locator;		/*locator of event*/
		XDATA data;				/*data*/
		MANREC* this;			/*this object*/
		XPUSH_CRID crid;		/*crid of signup*/
		XTIME	   utc_start_time = {0,0}; /* first booked start time in UTC */
#ifdef XTVSER_FEATURE_TBR_CHECK_END_TIME
		XTIME	   end_time = {0,0}; /* first booked end time */
#endif		
		XULONG	   features;
		XLONG offset	= 0;

		this=MANREC_GetThis ();
		
		/*set feature -manrec*/
		if (stat==X_OK){
			stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_SUPPORTED_FEATURES,&features);
		}
		if (stat==X_OK){
			features = features | E_XPUSH_FEATURES_MANREC;
			stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_SUPPORTED_FEATURES,features);
		}
		/*get crid- from disk !!!*/
		if (stat==X_OK){
			stat=XSIGNUP_GetPropCridInternal (signup_list_handle,signup_handle,&crid);
		}
		if (stat==X_OK){
			stat=TDATE_GetCurrent (&current_time);
		}
	
		/*do we need to parse here man rec? */
		if(stat==X_OK){
			stat=MANREC_Parse (crid,&greg,&duration,&freq,&locator);
		}

		/*AddSignup
first_res = today, hh:mm:ss
if ( first_res < now )
	first_res += 1day
if ( booking_day( local( first_res ) ) )
	add_manual_booking( first_res )
last_manual_res = first_res*/

		
		if (stat==X_OK){
			stat=TDATE_FromGregorian (&greg,&utc_start_time);
		}
		
		XDEBUG_LOW_REPORT_7(0u, "before local:[%d,%d,%d],week:%d,[%d,%d,%d]\n",
			greg.day,greg.month,greg.year,
			greg.wkday,
			greg.hours,greg.mins,greg.secs);

		if (stat == X_OK)
		{
#ifdef XTVSER_FEATURE_TBR_CHECK_END_TIME
			end_time = TDATE_Add(utc_start_time, duration);
			diff = TDATE_Diff (end_time,current_time);
			XDEBUG_LOW_REPORT_0 (0u,"Check end time");
			/* check if first scheduled event is in the past */
#else
			diff = TDATE_Diff (utc_start_time,current_time);
			XDEBUG_LOW_REPORT_0 (0u,"Check start time");
			/* check if first scheduling date is in the past */
#endif
			if (diff < 0) 
			{
				utc_start_time = TDATE_Add(utc_start_time,MILI_PER_DAY);
		}
			}
		/*change to local*/
		if (stat==X_OK){
					stat= MANREC_ToLocal (utc_start_time,&local_time);
		}
		if (stat==X_OK){
			offset = TDATE_Diff(local_time, utc_start_time);
		}

		if (stat==X_OK){
			stat=TDATE_ToGregorian (local_time,&local_greg);
		}
		XDEBUG_LOW_REPORT_7 (0u, "after local:[%d,%d,%d],week:%d,[%d,%d,%d]\n",
			local_greg.day,local_greg.month,local_greg.year,
			local_greg.wkday,
			local_greg.hours,local_greg.mins,local_greg.secs);

		if (stat==X_OK){
			/*To get the wkday, as it is not set by MANREC_Parse() */
			stat=TDATE_ToGregorian (utc_start_time,&greg);
		}
		if(stat == X_OK){
			/*If the booking is for Weekdays(Mon-Fri), use the weekday from local time, *
			  *as there may be change in day between UTC start time and local start time*/
			if(freq == E_MANREC_REOCCUR_WKDAY){
				greg.wkday = local_greg.wkday;
			}
		}
		if (stat==X_OK){
			stat=MANREC_DayInReoccur (signup_list_handle, signup_handle, freq,greg.wkday,&is_book);
		}
		/*NOT IMPLEMENTED YET- we need to check if in sched time?*/
		if ((stat==X_OK)&&(is_book==XTRUE)){
			stat=MANREC_BookEvent (signup_list_handle,signup_handle,
						this->cat_handle,&locator,&utc_start_time,current_time,duration);
		}
		if (stat == X_OK){
			stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_MANREC_TIME,utc_start_time.time);
		}
		if (stat==X_OK){
			stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_UTC_OFFSET_LAST_BOOK, offset);
			XDEBUG_LOW_REPORT_1 (0u, "E_XSIGNUP_PACK_PROP_UTC_OFFSET_LAST_BOOK set to %d", offset);
		}		
		if (stat==X_OK){
			stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_MANREC_DURATION,duration);
		}
		if (stat==X_OK){
			data.length=SIGNUP_XLOCATOR_SIZE;
			data.data=(void *)&locator;
			stat=XSIGNUP_SetPropDataInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_MANREC_LOCATOR,&data);
		}
		if (stat==X_OK){
			stat=MANREC_SetReoccur (signup_list_handle,signup_handle,freq,hours,mins,secs);
		}
		/* call MANREC_ResolveSignup() to start resolve future bookings */
		if(stat==X_OK){
			stat=MANREC_ResolveSignup (signup_list_handle,signup_handle);
		}

#ifdef XPUSH_CONFIG_LIMIT_FUTURE_BOOKINGS
		if (stat == X_OK) {
			stat = XPUSHBOOKER_MakeSpaceinToDo(XPUSH_MAX_BACKGROUND_TODO_PROGRAMS);
	/* nothing to do if trimming ToDo list failed */
		if ((stat == W_XSIGNUP_OVER_SIZE) || (stat == W_XSIGNUP_CANT_DEL))
		{
			stat = X_OK;
		}	
		}
#endif /* XPUSH_CONFIG_LIMIT_FUTURE_BOOKINGS */
		return (stat);
}
/*===========================================================================*/
PRVFUNC XSTATUS MANREC_SetReoccur (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
								_in_ XSIGNUP_HANDLE signup_handle,
								_in_ XUCHAR freq,
								_in_ XUCHAR hours,
								_in_ XUCHAR mins,
								_in_ XUCHAR secs){

	XDEBUG_DEFINE_FUNC(MANREC_SetReoccur)
	XSTATUS stat=X_OK;
	XUCHAR  buf [4];
	XDATA	data;

	if (stat==X_OK){
		buf [0]=freq;
		buf [1]=hours;
		buf [2]=mins;
		buf [3]=secs;
	}
	if (stat==X_OK){
		data.data=(void *) buf;
		data.length=MANREC_REOCCUR_SIZE;
		stat=XSIGNUP_SetPropDataInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_MANREC_REOCCUR,&data);
	}
	XDEBUG_LOW_REPORT_5(0u, "freq:%d,hours:%d,mins:%d,secs:%d,0x%x\n",freq,hours,mins,secs,stat);


	return stat;
}
/*===========================================================================*/
PRVFUNC XSTATUS MANREC_GetReoccur (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
								_in_ XSIGNUP_HANDLE signup_handle,
								_out_ XUCHAR *pReoccur,
								_out_ XUCHAR *pHours,
								_out_ XUCHAR *pMins,
								_out_ XUCHAR *pSecs){

	
	XDEBUG_DEFINE_FUNC(MANREC_GetReoccur)
	XSTATUS stat=X_OK;
	XUCHAR  buf [4];
	XDATA   data;

	if (stat==X_OK){
		data.data=(void *)buf;
		data.length=4;
		stat=XSIGNUP_GetPropDataInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_MANREC_REOCCUR,&data);
	}
	if (stat==X_OK){
		*pReoccur= data.data [0];
		*pHours= data.data [1];
		*pMins= data.data [2];
		*pSecs=data.data [3];
	}

	return stat;
}
/*
	<channel>[/<recurrence>]/<first_date>/<start_time>/<duration>
where <channel> is the channel number in mmm.nnn (major and minor numbers), 
<first_date> has the format mmdd, <start_time> has the format hhmm, 
<duration> has the format mmmm (the number of minutes to record) 
and <recurrence> is one of: 
- Sunday 
- Monday 
- Tuesday 
- Wednesday 
- Thursday 
- Friday 
- Saturday 
- Every day
- Weekday
*/
/* in mor: CRID:///MANUAL/007000560001/EVERYDAY/0224/1040/0010 */
/* in dtv: CRID:///MANUAL/0000155C00001D/EVERYDAY/0803/0930/0045*/
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS MANREC_Parse (_in_ XPUSH_CRID crid,
							_out_ TDATE_GREGORIAN *pGreg,
							_out_ XLONG *pDuration,
							_out_ E_MANREC_REOCCUR *pReoccur,
			                _out_ XLOCATOR *pLocator){
/*!<
  \Description: 
  \Parameters: 
      \- crid : the crid to be analyzed
      \- pHours : hours of event
      \- pMins : 
      \- pSecs :
	  \- pDuration :
      \- pLocator : 
  \Returns: 
\*---------------------------------------------------------------------------*/

	XDEBUG_DEFINE_FUNC(MANREC_Parse)
	XSTATUS stat=X_OK;
	XUCHAR list_str [E_MANREC_PARSER_LAST] [PARSED_STRING_SIZE];
	XUSHORT numWords=0;
	XTIME current_time = {0,0};
	XULONG num_to_time=0;
	int i=0;

	
	*pDuration=(MILI_PER_MIN)*30;
	*pReoccur=E_MANREC_REOCCUR_WKDAY;
	

	/*default-time is now*/
	stat=TDATE_GetCurrent (&current_time);
	if (stat==X_OK){
		stat=TDATE_ToGregorian (current_time,pGreg);
	}
	/*parse string*/
	stat=XSTRING_StringParser (crid.buf,'/',list_str ,&numWords);
// CRID:///MANUAL/0000155C00001D/EVERYDAY/0803/0930/0045
	XDEBUG_LOW_REPORT_2(0u, "num:%d<%15s>\n",numWords,crid.buf);
	for (i=0;i<numWords;i++){
		XDEBUG_LOW_REPORT_2(0u, "[%d]<%15s>\n",i,list_str [i]);
	}


	/*read locator */
	if (stat==X_OK){
		stat=MANREC_ParseLocator (list_str [E_MANREC_PARSER_CHANNEL],pLocator);
	}
	/*parse freq*/
	if (stat==X_OK){
		stat=MANREC_ParseReoccur (list_str [E_MANREC_PARSER_RECURRANCE],pReoccur);
	}
	/*read date*/
	if (stat==X_OK){
		num_to_time=0;
		/*pGreg->year is current year-leave it*/
		for (i=0;i<=1;i++){
			num_to_time=num_to_time*10+(list_str [E_MANREC_PARSER_FIRST_DATE][i]-'0');
		}

		/* MSCQ673306: if the given month is less than current month we should consider that 
		   month is on next year*/
#ifdef XTVSER_FEATURE_TBR_BOOKING_WITH_DATE
		if (num_to_time < pGreg->month){
			pGreg->year = (pGreg->year +1); 		
		}	
#endif /* XTVSER_FEATURE_TBR_BOOKING_WITH_DATE */

		pGreg->month=(XUCHAR) num_to_time;

		num_to_time=0;
		for (i=2;i<=3;i++){
			num_to_time=num_to_time*10+(list_str [E_MANREC_PARSER_FIRST_DATE][i]-'0');
		}
		pGreg->day=(XUCHAR) num_to_time;
	}

	/*read time-hours and minutes*/
	if (stat==X_OK){
		num_to_time=0;
		pGreg->secs=0;
		for (i=0;i<=1;i++){
			num_to_time=num_to_time*10+(list_str [E_MANREC_PARSER_START_TIME][i]-'0');
		}
		pGreg->hours=(XUCHAR) num_to_time;
		num_to_time=0;
		for (i=2;i<=3;i++){
			num_to_time=num_to_time*10+(list_str [E_MANREC_PARSER_START_TIME][i]-'0');
		}
		pGreg->mins=(XUCHAR) num_to_time;
	}
	/*read duration*/
	if (stat==X_OK){
		num_to_time=0;
		for (i=0;i<=3;i++){
			num_to_time=num_to_time*10+(list_str [E_MANREC_PARSER_DURATION][i]-'0');
		}
		*pDuration=num_to_time*(MILI_PER_MIN);
	}
	return stat;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS MANREC_RebookManRec (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
								 _in_ XSIGNUP_HANDLE signup_handle,
								 _in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle){
/*!<
  \Description: I am about to delete a recurring manual booking to make space in the todo list.
       Update the signup DB to make sure that this event will be rebooked.
  \Parameters: 
      \- signup_list_handle
      \- signup_handle
      \- cat_handle
	  \- proghandle
  \Returns: 
\*---------------------------------------------------------------------------*/
	XDEBUG_DEFINE_FUNC(MANREC_RebookManRec)
	XSTATUS stat=X_OK;
	XTIME   last_time  = {0,0};
	XTIME   start_time = {0,0};
	
#ifdef XPUSH_CONFIG_DEBUG_ON
	TDATE_GREGORIAN greg;	/*gregorian date*/
#endif /*XPUSH_CONFIG_DEBUG_ON*/

	XTIME   prev_start_time = {0,0}; /* former start time, taking under account DST difference */
	XLONG   dst_diff = 0; 
	XBOOL   is_missing_hour = XFALSE;
	XLONG 	offset_last_book = 0;
	XTIME	current_time = {0,0};
	XLONG	utc_diff = 0;
	long 	i = 0;
	XULONG	num_todo_ctlg = 0;
	XTIME	loop_start_time = {0,0};
	XPROGHANDLE loop_prog_handle;
	XULONG	signup_handle_id;

	int		time_cmp = 0;
	XLONG	offset_ctlg = 0;
	if (stat == X_OK)
	{
		stat = TDATE_GetCurrent(&current_time);
	}
	if (stat == X_OK)
	{
        stat = XCATALOG_GetPropNumber(cat_handle,
			prog_handle, E_XCATALOG_PROP_START_TIME, (XULONG*)&(start_time.time));
	}
	if (stat==X_OK){
		stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_MANREC_TIME,&last_time.time);
	}
	if (stat==X_OK){
		stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_UTC_OFFSET_LAST_BOOK, (XULONG*)&offset_last_book);
		#ifdef XPUSH_CONFIG_MOR_FAMILY 	
		/* ULive00887302,ULive 880277: To make the signup DB available 
		   without RF(time unavailable) on boot up if E_XSIGNUP_PACK_PROP_UTC_OFFSET_LAST_BOOK
		   is not set, set the value as XPUSH_DEFAULT_UTC_OFFSET */

		if( offset_last_book == XPUSH_DEFAULT_UTC_OFFSET)
		{
		   stat = TDATE_GetTimeZone(&offset_last_book);
		   if (stat==X_OK){		
			stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_UTC_OFFSET_LAST_BOOK,offset_last_book);
		  }
		   else
		   {
			XDEBUG_ERROR_1(0u, "TDATE_GetTimeZone failed: stat %d",stat);
		   }
		}
		#endif	
	}
	/* subtract a day in order to rebook the manual item when there is place in TODO list.
	 * adjust DST changes */
	if (stat == X_OK) 
	{
		prev_start_time = TDATE_Add (start_time,(-1)*MILI_PER_DAY);
		utc_diff = TDATE_Diff(prev_start_time, current_time);
		/* If the prev_start_time is in the future, dst difference can be found out, but if it is in the past, core will not have the previous *
		     offset, so get the previous episode start time using the signup ID */
	if(utc_diff >=0)
	{
		stat = TDATE_GetDST_DiffEx(start_time,prev_start_time,&dst_diff,&is_missing_hour);
	/* When moving to DST, there is a missing hour (02:00a.m - 03:00a.m). 
	* If the manual recurring's start time is set between these hours, 
	* skip the booking. In such case subtract 48 hours + DST diff */
	if (is_missing_hour == XTRUE)
	{
		prev_start_time = TDATE_Add (prev_start_time,(-1)*MILI_PER_DAY);
	}
	if ((stat == X_OK) && (dst_diff != 0))
	{
		prev_start_time = TDATE_Add (prev_start_time,-dst_diff);
				offset_last_book += dst_diff;
				XDEBUG_LOW_REPORT_1 (0u, "DST changes!!! DST diff is: %d \n",dst_diff);
			}
		}
		else{
			stat=XCATALOG_GetNumItems (cat_handle,&num_todo_ctlg);
			if(stat == X_OK){
				for (i=(long)(num_todo_ctlg - 1); (stat == X_OK) && i>=0 ;i--){	
					stat=XCATALOG_GetItem (cat_handle,&loop_prog_handle,i);
					if (stat == X_OK) {
						stat = XCATALOG_GetPropNumber(cat_handle,loop_prog_handle, E_XCATALOG_PROP_SIGNUP_HANDLE_ID, &signup_handle_id);
					}
					if(stat == X_OK){
						if( signup_handle.id == signup_handle_id){
							stat = XCATALOG_GetPropNumber(cat_handle,loop_prog_handle, E_XCATALOG_PROP_START_TIME, (XULONG*)&loop_start_time.time);
							if(stat == X_OK){
								time_cmp = TDATE_Compare(start_time, loop_start_time);
								if(time_cmp != 0){
									XDEBUG_LOW_REPORT_0 (0u, "Start time got from previous episode\n");
									prev_start_time.time = loop_start_time.time;
									stat = XCATALOG_GetPropNumber(cat_handle,loop_prog_handle, E_XCATALOG_PROP_UTC_OFFSET_AT_START_TIME, (XULONG*)&offset_ctlg);
									if(stat == X_OK){
										XDEBUG_LOW_REPORT_0 (0u, "Offset got from previous episode\n");
										offset_last_book = offset_ctlg;
									}
									break;
								}
							}
						}
					}
				}
			}	
		}
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_MANREC_TIME,prev_start_time.time);
	}
	if (stat==X_OK){		
		stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_UTC_OFFSET_LAST_BOOK, offset_last_book);
	}
#ifdef XPUSH_CONFIG_DEBUG_ON
	if (stat==X_OK){
		stat=TDATE_ToGregorian (start_time,&greg);
		XDEBUG_LOW_REPORT_7(0u, "start_time:[%d,%d,%d],week:%d,[%d,%d,%d]\n",
			greg.day,greg.month,greg.year,
			greg.wkday,
			greg.hours,greg.mins,greg.secs);
		stat=TDATE_ToGregorian (last_time,&greg);
		XDEBUG_LOW_REPORT_7(0u, "old value of MANREC_TIME:[%d,%d,%d],week:%d,[%d,%d,%d]\n",
			greg.day,greg.month,greg.year,
			greg.wkday,
			greg.hours,greg.mins,greg.secs);
		stat=TDATE_ToGregorian (prev_start_time,&greg);
		XDEBUG_LOW_REPORT_7(0u, "new value of MANREC_TIME:[%d,%d,%d],week:%d,[%d,%d,%d]\n",
			greg.day,greg.month,greg.year,
			greg.wkday,
			greg.hours,greg.mins,greg.secs);
		XDEBUG_LOW_REPORT_1 (0u, "new value of E_XSIGNUP_PACK_PROP_UTC_OFFSET_LAST_BOOK = %d", offset_last_book);
	}
#endif /* XPUSH_CONFIG_DEBUG_ON */	
	if (stat==X_OK){
		stat=XSIGNUP_CommitItem (signup_list_handle,signup_handle);
	}
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS 	MANREC_ParseLocator (_in_ XSTRING str ,_out_ XLOCATOR *pLocator){
/*!<
  \Description: parse the reoccur string
  \Parameters: 
      \- str : string 
      \- pLocator : locator
  \Returns: 
\*---------------------------------------------------------------------------*/
	XDEBUG_DEFINE_FUNC(MANREC_ParseLocator)
	XSTATUS stat=X_OK;
	XLOCATOR_EVENT loc_ev;
	

	stat=CRIDChannelToXLocator (str, &loc_ev);
	if (stat==X_OK){
		XMW_LOCATOR_MakeFromLocatorEvent (&loc_ev,pLocator);
	}

	XDEBUG_LOW_REPORT_2(0u, "<%s>0x%x\n",str,stat);
	return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS 	MANREC_ParseReoccur (_in_ XSTRING str ,_out_ E_MANREC_REOCCUR *pReoccur){
/*!<
  \Description: parse the reoccur string
  \Parameters: 
      \- str : string 
      \- pReoccur : frequency
  \Returns: 
\*---------------------------------------------------------------------------*/

	XDEBUG_DEFINE_FUNC(MANREC_ParseReoccur)
	XSTATUS stat=X_OK;
	*pReoccur=E_MANREC_REOCCUR_LAST;

	if (strcmp ("SUNDAY",(const char*)str)==0){
		*pReoccur=E_MANREC_REOCCUR_SUN;
	}
	else if (strcmp ("MONDAY",(const char*)str)==0){
		*pReoccur=E_MANREC_REOCCUR_MON;
	}
	else if(strcmp ("TUESDAY",(const char*)str)==0){
		*pReoccur=E_MANREC_REOCCUR_TUES;
	}
	else if(strcmp ("WEDNESDAY",(const char*)str)==0){
		*pReoccur=E_MANREC_REOCCUR_WED;
	}
	else if(strcmp ("THURSDAY",(const char*)str)==0){
		*pReoccur=E_MANREC_REOCCUR_THURS;
	}
	else if(strcmp ("FRIDAY",(const char*)str)==0){
		*pReoccur=E_MANREC_REOCCUR_FRI;
	}
	else if(strcmp ("SATURDAY",(const char*)str)==0){
		*pReoccur=E_MANREC_REOCCUR_SAT;
	}
	else if (strcmp ("EVERYDAY",(const char*)str)==0){
		*pReoccur=E_MANREC_REOCCUR_DAILY;
	}
	else if (strcmp ("WEEKDAY",(const char*)str)==0){
		*pReoccur=E_MANREC_REOCCUR_WKDAY;
	}
	else if (strcmp ("WEEKEND",(const char*)str)==0){
		*pReoccur=E_MANREC_REOCCUR_WKEND;
	}
	else if (strcmp ("SELECTDAYS",(const char*)str)==0){
		*pReoccur=E_MANREC_REOCCUR_SELECT_DAYS;
	}

	XDEBUG_LOW_REPORT_3(0u, "<%s>,%d,0x%x\n",str,(*pReoccur),stat);
	return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS MANREC_DayInReoccur (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
							_in_ XSIGNUP_HANDLE signup_handle,
							_in_ E_MANREC_REOCCUR freq,
							_in_ XUCHAR wkday,
							_out_ XBOOL*pIs_book){
/*!<
  \Description: 
  \Parameters: 
      \- signup_list_handle : signup db view
      \- signup_handle : signup handle 
      \- locator : program locator
      \- time : time of event
      \- last_time : last time signup has booked
  \Returns: 
\*---------------------------------------------------------------------------*/

	XDEBUG_DEFINE_FUNC(MANREC_DayInReoccur)
	XSTATUS stat=X_OK;	
	XULONG	temp_long = 0;
	XUCHAR	specific_day = 0;
	*pIs_book=XFALSE;
	switch (freq) {
        case E_MANREC_REOCCUR_DAILY:
            *pIs_book=XTRUE;
            break;
        case E_MANREC_REOCCUR_WKDAY:
			#ifdef XTVSER_CONFIG_WEEKDAYS_SUNDAY_TO_THURSDAY
            if ((wkday>=(XUCHAR) E_MANREC_REOCCUR_SUN)&&
				(wkday<=(XUCHAR) E_MANREC_REOCCUR_THURS)){
				*pIs_book=XTRUE;
			}
			#else
            if ((wkday>=(XUCHAR) E_MANREC_REOCCUR_MON)&&
				(wkday<=(XUCHAR) E_MANREC_REOCCUR_FRI)){
				*pIs_book=XTRUE;
			}			
			#endif
            break;
		case E_MANREC_REOCCUR_WKEND:
			#ifdef XTVSER_CONFIG_WEEKDAYS_SUNDAY_TO_THURSDAY
            if ((wkday==(XUCHAR) E_MANREC_REOCCUR_FRI)||
				(wkday==(XUCHAR) E_MANREC_REOCCUR_SAT)){
				*pIs_book=XTRUE;
			}
			#else
            if ((wkday==(XUCHAR) E_MANREC_REOCCUR_SAT)||
				(wkday==(XUCHAR) E_MANREC_REOCCUR_SUN)){
				*pIs_book=XTRUE;
			}			
			#endif
            break;
		case E_MANREC_REOCCUR_SELECT_DAYS:
			stat=XSIGNUP_GetPropNumberInternal (signup_list_handle, signup_handle, E_XSIGNUP_PROP_MANREC_REOCCUR_SELECT_DAYS, &temp_long);
			if(stat == X_OK) {
				specific_day = (XUCHAR)temp_long;
				*pIs_book = X_IS_BIT_SET(specific_day, wkday);
			}
			break;
		default:
			if (wkday==(XUCHAR) freq){
				*pIs_book=XTRUE;
			}
			break;
	}
	return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS MANREC_BookEvent (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
							_in_ XSIGNUP_HANDLE signup_handle,
							_in_ XCATHANDLE cat_handle,
							_in_ XLOCATOR *pLocator,
							_in_ XTIME *pTime,
							_in_ XTIME current_time,
							_in_ XLONG duration){
/*!<
  \Description: 
  \Parameters: 
      \- signup_list_handle : signup db view
      \- signup_handle : signup handle 
      \- locator : program locator
      \- time : time of event
      \- last_time : last time signup has booked
  \Returns: 
\*---------------------------------------------------------------------------*/

	XDEBUG_DEFINE_FUNC(MANREC_BookEvent)	
	XSTATUS stat=X_OK;
	XLONG dif=0;
	XPROGHANDLE new_prog_handle=XPROGHANDLE_ILLEGAL;			/*old prog handle*/
	MW_EVENT_REF mw_ev;											/*middleware event ref*/
	XBOOL valid_event_id=0;										/*is event valid, when converting locator*/
	XLOCATOR_EVENT	loc_ev;										/*locator event*/
	XBOOKING_STRATEGY strategy=0;								/*strategy*/
	XUCHAR title [SIGNUP_SHORT_NAME_SIZE] ={0};                 /*signup name*/
	XULONG temp_long;											/*read properties*/
	XSTATUS cat_lock_stat=X_ERROR;									/*lock status*/
	XSIGNUP_OBJ* this;				/*XSIGNUP object*/
	XSIGNUP_GET_SERVICE_INFO_FUNC func;	/*callback func to get LCN and channel name*/
	XSIGNUP_SERVICE_INFO manrec_service_info;
	XTIME local_time   = {0,0};
	XLONG offset = 0;
#ifdef XTVSER_FEATURE_TBR_CHECK_END_TIME
	XTIME	   end_time = {0,0}; /* booking end time */
#endif


#ifndef XTVSER_FEATURE_TBR_CHECK_END_TIME
	dif=TDATE_Diff (*pTime,current_time);
	XDEBUG_LOW_REPORT_2(0u, "0-[%d]stat0x%x\n",dif,stat);
#else
	end_time = TDATE_Add(*pTime, duration);
	dif=TDATE_Diff (end_time,current_time);
	XDEBUG_LOW_REPORT_2 (0u, "end stat 0-[%d]stat0x%x\n",dif,stat);
#endif
	
	if (dif>0){	
		if (stat==X_OK){
			cat_lock_stat=XCATALOG_Lock (cat_handle);
		}
		if ((cat_lock_stat!=X_OK)&&(stat==X_OK)){
			stat=cat_lock_stat;
		}
		/*get event locator*/
		if (stat==X_OK){
			memset (&mw_ev,0,sizeof (MW_EVENT_REF));
			stat=XMW_LOCATOR_ReadEvent(pLocator,
	                                  &valid_event_id,
	                                   &mw_ev);
		}
		/*get strategy*/
		if (stat==X_OK){
		    stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,
				E_XSIGNUP_PROP_BOOKING_STRATEGY,(XULONG *)&temp_long);
			if (stat==X_OK){
				strategy=(XBOOKING_STRATEGY) temp_long;
			}
		}
		if (stat==X_OK){
			stat=XMW_LOCATOR_EVENT_Make (valid_event_id,mw_ev,&loc_ev);
		}

		/* shlomo added - check to see if already booked. */
		stat=XCATALOG_FindByRef (cat_handle,&new_prog_handle,&loc_ev,pTime);
		if (stat==X_OK){
			XDEBUG_LOW_REPORT_0(0u, "Event was already booked\n");
		}
		if (stat==XCATALOG_WARN_DIDNT_FIND_BY_REF){

            /* Add the new item to xcatalog along with the progid */
#ifdef XTVSER_FEATURE_EMD_SUPPORT
            /*Get the program id from ppvr db*/
            /*Add the entry to ppvr db*/
            XULONG ppvrProgID = 0;
            /*Get the program id from ppvr db*/
            /*Add the entry to ppvr db*/
            /*Get the signup id from the ppvr database*/
            /* if (stat = X_OK) */
            stat =  DBP_GetPlannerProgramID(&ppvrProgID);

            if (stat == X_OK)
                stat=DBP_AddProgram(PVRDB_DB_TYPE_PLANNER,1,&ppvrProgID);

            stat=XCATALOG_AddManualItemEx (cat_handle,ppvrProgID,&new_prog_handle,&loc_ev,
                    pTime,duration,strategy,E_XRECORD_MAN_FREQUENCY_ONCE);
            /*add item*/
#else
			stat=XCATALOG_AddManualItem (cat_handle,&new_prog_handle,&loc_ev,
				pTime,duration,strategy,E_XRECORD_MAN_FREQUENCY_ONCE);
#endif

			if (stat==X_OK){
				stat= MANREC_ToLocal (*pTime,&local_time);
			}
			if (stat == X_OK){
				offset=TDATE_Diff(local_time,*pTime);
				stat=XCATALOG_SetPropNumber(cat_handle,new_prog_handle,E_XCATALOG_PROP_UTC_OFFSET_AT_START_TIME,offset);
				XDEBUG_LOW_REPORT_2 (0u, "Booked with offset %d for prog_handle: %d\n", offset, new_prog_handle);
			}
		}
		XDEBUG_LOW_REPORT_2(0u, "1-new prog handle:%d,stat:0x%x\n",new_prog_handle,stat);
	
		/*set duration*/
		if (stat==X_OK){
		    stat=XCATALOG_SetPropNumber (cat_handle,new_prog_handle,E_XCATALOG_PROP_DURATION,duration);
		}
		
		if (stat==X_OK){
			stat=XSIGNUP_GetPropStringInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_SHORT_NAME, title);
			if (stat==X_OK){
				if (strlen((char*)title) > MW_MAX_EVENT_NAME)
				{
					title[MW_MAX_EVENT_NAME-1] = '\0';
				}
				stat = XCATALOG_SetPropString (cat_handle,new_prog_handle,E_XCATALOG_PROP_EVENT_NAME,title);
				if (stat == X_OK)
				{
				stat = XCATALOG_SetPropBool(cat_handle, new_prog_handle, E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE, XTRUE);
				}
			}
			else if (stat==XSTATUS_NOT_INITIALIZED){
				XDEBUG_LOW_REPORT_2(0u, "no title for man rec[%d,%d]\n",signup_handle.id,signup_handle.row);
				stat=X_OK;
			}
		}
	
		/* fix for CQ 280788 (clone of CQ272289): In Astro phase 2B, when a recurring TBR was booked, the channel number was coming as zero,
		  * when moving to the planner right after recurring TBD was booked (This was the requirement). It is a synchronisation issue, 
		  * the EPGE is setting the channel number for the event once it gets the "event added" notification for  the events added in the catalog. 
		  * The notification is coming with a delay, before that the event list for the screen is created for the first time.
		  * The fix : the EPGE registers a callback fuction get_service_info_func, which is called from here, to get the LCN and the channel name for the 
		  * booked events and set them at this point. 
 		  */
	
		this=XSIGNUP_GetThis ();
		func=this->table.get_service_info_func;
		if (( stat==X_OK) && func != XNULL )
 		{
 			stat = func (new_prog_handle, &manrec_service_info);
 			if (stat == X_OK)
 			{
 				/* if the service info is available then set it */
 				stat = XCATALOG_SetPropNumber (cat_handle, new_prog_handle,  E_XCATALOG_PROP_LOGICAL_CHANNEL, manrec_service_info.channel_number);
 				if (stat == X_OK)
 				{
 					stat= XCATALOG_SetPropString(cat_handle, new_prog_handle, E_XCATALOG_PROP_CHANNEL_NAME, manrec_service_info.channel_name);
 				}
 			}
 		}


		/*set properties*/
		if (stat==X_OK){
			stat=XPUSHBOOKER_CopyProps (signup_list_handle,signup_handle,cat_handle,new_prog_handle);
		}

		if (stat==X_OK){
		    stat=XCATALOG_FinishProcess (cat_handle,new_prog_handle,XTRUE);
		}
#ifdef XPUSH_CONFIG_MILESTONE_DEBUG
		MIL_LOG_1(stat,XPUSH_MANREC_BOOK_MANUAL_EVENT__PROGRAM_HANDLE_d,new_prog_handle);
#endif /*XPUSH_CONFIG_MILESTONE_DEBUG*/
		XDEBUG_LOW_REPORT_2(0u, "2-new prog handle:%d,stat:0x%x\n",new_prog_handle,stat);

		if (cat_lock_stat==X_OK){
			cat_lock_stat=XCATALOG_Unlock (cat_handle);
		}
		if ((cat_lock_stat!=X_OK)&&(stat==X_OK)){
			stat=cat_lock_stat;
		}
	}
	
	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS MANREC_ResolveSignup (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
							_in_ XSIGNUP_HANDLE signup_handle){
/*!<
  \Description: 
  \Parameters: 
      \- today_time : today with the correct hours and minutes
      \- wkday : the week day we need to set event to
      \- pNew_time : new time to set
      \- pUseToday : if today time needs to be booked too
  \Returns: 
\*---------------------------------------------------------------------------*/

		XDEBUG_DEFINE_FUNC(MANREC_ResolveSignup)
		XSTATUS stat=X_OK;		      /*function status            */
		TDATE_GREGORIAN greg;	/*gregorian date*/
		TDATE_GREGORIAN local_greg;	/*gregorian date*/
		XTIME current_time   = {0,0}; /*current time               */
		XTIME last_res_time_utc      = {0,0}; /*last time of resolution in UTC */
		XTIME max_sched_time = {0,0}; /*maximum time of sched depth*/
		XTIME res_time       = {0,0}; /*new time to set            */
		XTIME local_time     = {0,0}; /*local time                 */
		XUCHAR hours;			/*hours*/
		XUCHAR mins;			/*minutes*/
		XUCHAR secs;			/*seconds*/
		E_MANREC_REOCCUR freq= E_MANREC_REOCCUR_LAST;	/*frequency of record*/
		XLOCATOR locator;		/*locator (channel) of event*/
		XULONG duration;			/*duration of recording*/
		XLONG dif_current;		/*dif from current time*/
		XLONG dif_last;			/*diff from last time*/
		XDATA data;				/*data*/
		XBOOL is_book;			/*should book by day*/
		MANREC* this;			/*this object*/
		int i=0;					  /*for debug                  */
		XLONG dst_diff = 0; 
		XTIME next_res_time_utc	  = {0,0}; /* next start time in UTC, taking under account DST difference */
		XBOOL is_missing_hour = XFALSE;
		XBOOL skip_day		  = XFALSE;
		XUCHAR time_str [TIME_STR_SIZE];
		XLONG offset_last_book= 0;
		XTIME res_time_local       = {0,0};
		XTIME next_res_time_local  = {0,0};
		XLONG utc_diff = 0;
		XBOOL is_future = XFALSE;
	
		this=MANREC_GetThis ();
	
		if (stat==X_OK){
			stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_MANREC_DURATION,&duration);
		}
		XDEBUG_LOW_REPORT_1(0u, "duration-stat0x%x\n",stat);

		if (stat==X_OK){
			data.data=(void *) &locator;
			data.length=SIGNUP_XLOCATOR_SIZE;
			stat=XSIGNUP_GetPropDataInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_MANREC_LOCATOR,&data);
		}
		if (stat==X_OK){
			stat=MANREC_GetReoccur (signup_list_handle,signup_handle,&freq,&hours,&mins,&secs);
		}
		XDEBUG_LOW_REPORT_1(0u, "reoccur-stat0x%x\n",stat);

		if (stat==X_OK){
			stat=TDATE_GetCurrent (&current_time);
		}
		if (stat==X_OK){
			last_res_time_utc.milli=0;
			stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_MANREC_TIME,&last_res_time_utc.time);
		}
		if (stat==X_OK){
			stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_UTC_OFFSET_LAST_BOOK,(XULONG*)&offset_last_book);
#ifdef XPUSH_CONFIG_MOR_FAMILY 	
		/* ULive00887302,ULive 880277: To make the signup DB available 
		without RF(time unavailable) on boot up if 
		E_XSIGNUP_PACK_PROP_UTC_OFFSET_LAST_BOOK
		is not set, set the value as XPUSH_DEFAULT_UTC_OFFSET */
			if( offset_last_book == XPUSH_DEFAULT_UTC_OFFSET)
			{
			   stat = TDATE_GetTimeZone(&offset_last_book);
			   if (stat==X_OK){		
				stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_UTC_OFFSET_LAST_BOOK,offset_last_book);
			  }
			   else
			   {
				XDEBUG_ERROR_1(0u, "TDATE_GetTimeZone failed: stat %d",stat);
			   }
			}
#endif	
		}
		XDEBUG_LOW_REPORT_1(0u, "time-stat0x%x\n",stat);

		/*two weeks - add duration twice*/
		if (stat == X_OK)
		{
			max_sched_time=current_time;
#ifndef XTVSER_CONFIG_PROJECT_MOR /*based on yuval shiloah mail and cq 243408*/
			max_sched_time=TDATE_Add (max_sched_time,7*(MILI_PER_DAY));
#endif /*XTVSER_CONFIG_PROJECT_MOR*/
            /*change to 6 by NA@NDS 30.5.2005 because I modified the loop and there we book a one day after the maximum time*/
			max_sched_time=TDATE_Add (max_sched_time,6*(MILI_PER_DAY));
			}
		if (stat == X_OK)
		{
			/* CQ 104859: set max_schedule_time to the beginning of the day. This is done in 
			* order to prevent booking 15 events in case the start time < current time.
			* such an addition would have happened on reboot or timer */
			stat = MANREC_SetToBeginningOfDay(&max_sched_time);

			TYPE2STR_XtimeDate (max_sched_time,time_str);
			XDEBUG_LOW_REPORT_1(0u, "max:<%15s>\n",time_str);

		}
		XDEBUG_LOW_REPORT_1(0u, "begining of day-stat0x%x\n",stat);

/*
		Resolve
	for (res = last_manual_res; res < now + sched_depth; res = UTC(1 day + local(res) ) )
	{
		if ( res > last_manual_res && res > now && booking_day( local (res) ) )
		add_manual_booking(res)
	}
	last_manual_resolution = res*/

		if (stat==X_OK){
			memcpy (&res_time,&last_res_time_utc,(sizeof(XTIME)));
		}
		//debug
		if (stat==X_OK){
			stat=TDATE_ToGregorian (res_time,&greg);
		}
		XDEBUG_LOW_REPORT_7(0u, "before loop:[%d,%d,%d],week:%d,[%d,%d,%d]\n",
			greg.day,greg.month,greg.year,
			greg.wkday,
			greg.hours,greg.mins,greg.secs);

		XDEBUG_LOW_REPORT_3(0u, "res:%d,max:%d,stat:0x%x\n",res_time.time,max_sched_time.time,stat);
		i=0;
		while ((stat==X_OK)&& 
			(TDATE_Diff (res_time,max_sched_time)<0)){
			i++;
			dst_diff = 0;
		
			/* Add a day to res_time taking under account DST changes */
			if (stat == X_OK)
			{
				next_res_time_utc = TDATE_Add(res_time,MILI_PER_DAY);
				if (skip_day == XTRUE)
				{
					next_res_time_utc = TDATE_Add(next_res_time_utc,MILI_PER_DAY);
					skip_day = XFALSE;
					/*If next_res_time_utc is now beyond max_sched_time, do not continue
					 * the booking now */
					if (TDATE_Diff (next_res_time_utc,max_sched_time) > 0)
					{
						break;
					}
				}
			}
			if (stat == X_OK)
			{
		        res_time_local = TDATE_Add(res_time, offset_last_book);
				stat = MANREC_ToLocal (next_res_time_utc, &next_res_time_local);
			}	
			if (stat == X_OK)
			{
				/* To understand:
			       future_local_time2  = future_utc_time2  + TimeZone + DSTnext
			       future_local_time1 = future_utc_time1 + TimeZone + DSTcurrent
			       DeltaDST = DSTfuture2 - DSTfuture1
			                = future_local_time2 - future_utc_time2 - future_local_time1 + future_utc_time1 */
			    dst_diff  = TDATE_Diff(next_res_time_local, next_res_time_utc);
				dst_diff -= TDATE_Diff(res_time_local, res_time);
				utc_diff = TDATE_Diff (next_res_time_utc,current_time);
           		if (utc_diff != 0)
				{
					is_future = (utc_diff > 0)? XTRUE : XFALSE;
					/* check if we are missing the required local hour. This can happen when 
					 * moving to DST and to_future_local_time is set between 02:00 and 03:00 */
			 		stat = IsMissingHour(next_res_time_utc,next_res_time_local,is_future,&is_missing_hour);
					XDEBUG_LOW_REPORT_1 (0u, "is_missing_hour : %d \n",is_missing_hour);
				}		
			}
			/* When moving to DST, there is a missing hour (02:00a.m - 03:00a.m). If the 
			 * manual recurring's start time is set between these hours, skip the booking */
			if (stat == X_OK) 
			{
				if(is_missing_hour == XFALSE)
				{
					if((stat == X_OK) && (dst_diff != 0))
					{
						next_res_time_utc = TDATE_Add(next_res_time_utc, -dst_diff);
						XDEBUG_LOW_REPORT_1(0u, "DST changes!!! DST diff is: %d \n",dst_diff);
			}

					/* if next_res_time_utc is a day that shall be resolved for this signup,
					* then book the next manual item with start time = next_res_time_utc */
					
					if (stat == X_OK)
					{
						stat = MANREC_ToLocal(next_res_time_utc,&local_time);
			}
			
					if (stat==X_OK)
					{
						stat=TDATE_ToGregorian (local_time,&local_greg);
	
						XDEBUG_LOW_REPORT_7 (0u, "greg local:[%d,%d,%d],week:%d,[%d,%d,%d]\n",
										local_greg.day,local_greg.month,local_greg.year,local_greg.wkday,local_greg.hours,local_greg.mins,local_greg.secs);

					}
					
					if (stat==X_OK)	{
						/*To get the wkday to check against the frequency*/
						stat=TDATE_ToGregorian (next_res_time_utc,&greg);
					}
					if(stat == X_OK){			
						/*If the booking is for Weekdays(Mon-Fri), use the weekday from local time, *
						  *as there may be change in day between UTC start time and local start time*/
						if(freq == E_MANREC_REOCCUR_WKDAY){
							greg.wkday = local_greg.wkday;
						}
					}
					if (stat==X_OK)
					{
				stat=MANREC_DayInReoccur (signup_list_handle,signup_handle, freq,greg.wkday,&is_book);
			}
					/* check that next_res_time_utc is in the future and after the last 
					 * resolution taken place */
					if (stat == X_OK)
					{
						dif_current= TDATE_Diff (next_res_time_utc,current_time);
						dif_last   = TDATE_Diff (next_res_time_utc,last_res_time_utc);
					}
					if (stat==X_OK)
					{
						if ((is_book==XTRUE)&&(dif_current>0)&&(dif_last>0))
						{
							XDEBUG_LOW_REPORT_7(0u, "will book: %d,week:%d,freq:%d,is:%d[%d,%d]0x%x\n",
								i,greg.wkday,freq,is_book,dif_current,dif_last,stat);
				stat=MANREC_BookEvent (signup_list_handle,signup_handle,this->cat_handle,
												&locator,&next_res_time_utc,current_time,duration);
			}
			else {
							XDEBUG_LOW_REPORT_7(0u, "will NOT book: %d,week:%d,freq:%d,is:%d[%d,%d]0x%x\n",
				i,greg.wkday,freq,is_book,dif_current,dif_last,stat);
			}
			}
					memcpy (&res_time,&next_res_time_utc,(sizeof(XTIME))); /* proceed to next */
					offset_last_book += dst_diff;
				}
				else  /* (is_missing_hour == XFALSE) */	
				{
					skip_day = XTRUE;
				}
			} /* (stat == X_OK) */
		}/*while*/
		/*set last_res_time_utc*/
		if (stat==X_OK){
			memcpy (&last_res_time_utc,&res_time,(sizeof(XTIME)));
			stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_MANREC_TIME,last_res_time_utc.time);
		}
		if (stat==X_OK){
			stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_UTC_OFFSET_LAST_BOOK,offset_last_book);
			XDEBUG_LOW_REPORT_1 (0u, "E_XSIGNUP_PACK_PROP_UTC_OFFSET_LAST_BOOK set to %d", offset_last_book);
		}
		/*commit-should we? on one hand this doesn't effect any current sorts or filters-
		but what if will sort by last time? better have it*/
		if (stat==X_OK){
			stat=XSIGNUP_CommitItem (signup_list_handle,signup_handle);
		}
		return stat;

}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS MANREC_ToLocal (_in_ XTIME base_time,XTIME *pLocal){ 
/*!<
  \Description:convert time to local time
  \Parameters: 
      \- time : time 
      \- pLocal : local time
  \Returns: 
\*---------------------------------------------------------------------------*/
	XSTATUS stat=X_OK;
	stat=XMW_TIME_ConvertToLocal (base_time,pLocal);
	return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS MANREC_SetToBeginningOfDay(_in_out_ XTIME* date_time)
/*!<
\Description:set the given time to the beginning of the day
\Parameters: 
\- date_time : XTIME to set to the beginning of the day
\Returns: X_OK if set successfully, otherwise X_ERROR
\*---------------------------------------------------------------------------*/
{
	XSTATUS stat = X_OK;
	TDATE_GREGORIAN gregorian;	/*gregorian date*/

	if (stat == X_OK)
	{
		stat = TDATE_ToGregorian ((*date_time),&gregorian);
	}
	if (stat == X_OK)
	{
		gregorian.hours = 0;
		gregorian.mins  = 0;
		gregorian.secs  = 0;
		gregorian.milli = 0;
	}
	if (stat == X_OK)
	{
		stat = TDATE_FromGregorian(&gregorian, date_time);
	}	
	return (stat);
}
#endif /*do manual re-occuring*/
