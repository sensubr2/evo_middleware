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
*  File Name           :  Event Booker
*  Author              :
*  Originated          :  01/02/02 5:50p   
*
*  Description         : Books an event
*					   :
*                      : 
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 49 $$Author: Dkharito $$Date: 2/23/04 4:33p $
*
******************************************************************************/
#include "xdebug_ng.h"
#include "xvod_p.h"
#include "type2str.h"

#define TIME_STR_SIZE  26	/*was:36 size of time debug strings -if time is good we can set for less*/


XDEBUG_DEFINE_FILE(__FILE__, SERS)

/*amount of time series can be inactive without being deleted*/
#define MAX_SERIES_INACTIVE_DURATION (MILI_PER_DAY*7) 

typedef struct _XMETA {
	XBOOL do_activate;
	XBOOL was_reminder;
	XBOOL is_reminder;
	XBOOL is_record;
	XBOOL is_keep;
    XBOOL is_parental_lock;
    XBOOL is_parent_event_valid;
    XUSHORT parent_channel_key;
    XULONG end_guard_time_ext;
}XMETA;

typedef struct _EVBOOK {
	XMETA meta;				/*meta data of events or crids*/
	XCRID_ID crid;			/*crid of event*/
    XCRID_TYPE crid_type;
	XSERIES_NUM ser_id;		/*series id of program-equal to crid but in diffrent format*/
    E_SER_TYPE  ser_type;
	CDBHANDLE *cdb_handle;	/*crid db handle*/
	XCATHANDLE cat_handle;	/*psc db handle*/
	XSTATUS fatal_error;	/*fatal error in module*/
	XCHAR cridstr [CRID_STR_SIZE+1]; /*for debug: crid string*/
} EVBOOK;

static EVBOOK evbook_this;

/*How many bookings we can do per one series document*/
#define MAX_BOOKING_PER_DOC 12

#define EVBOOK_DEF_DURATION ((XULONG) MILI_PER_SEC*1234)
#define EVBOOK_DEF_CHANNEL_NUM (1)

static int book_counter;

/*------------
return this object
----------------*/
PRVFUNC EVBOOK *EVBOOK_getThis (void);
/*------------
get fatal error
----------------*/
PRVFUNC XSTATUS EVBOOK_getFatalError (void);
/*-----------------------
 increase booking counter 
-----------------------*/
/*PRVFUNC void EVBOOK_IncreaseBookCounter (void);*/

/*----------------------------------
handle event that can be booked based on previous test
-----------------------------------*/
PRVFUNC XSTATUS EVBOOK_HandleBookableEvent (EVBOOK *this,
											CDBHANDLE *cdb_handle,
											XLOCATOR *locator,
											XTIME *time
								   );
/*----------------------------------------------------
check if event was booked as a series.
if it was, actiavte series.
if it is inactive, merge event and series properties
--------------------------------------------------*/
PRVFUNC XSTATUS EVBOOK_CheckIfEventIsBookedAsSeries  (EVBOOK * this,/*evbooker*/
		                                      XPROGHANDLE prog_handle _in_ , /*program handle*/
                                             XLOCATOR *locator _in_ ,/*event locator*/
                                             XTIME* time _in_  /* event start time */
			                                 );
/*---------------------------------------
If Series Is Active 
---------------------------------------*/
PRVFUNC XSTATUS EVBOOK_IfSeriesIsActive		(EVBOOK * this,
								   XLOCATOR *locator,
								   XTIME *time
								   );
/*---------------------------------------
If Series Isn't Active 
---------------------------------------*/
PRVFUNC XSTATUS EVBOOK_IfSeriesIsntActive		(EVBOOK * this,
								   XLOCATOR *locator,
								   XTIME *time
								   );
/*----------------------------------------
override properties of an exist booking
------------------------------------------*/
PRVFUNC XSTATUS EVBOOK_OverrideExistItem	(EVBOOK * this,
								   XPROGHANDLE prog_handle,
                                   XLOCATOR *locator,
                                   XTIME*   time
								   );
/*----------------------------------------
handle an existing item
------------------------------------------*/
PRVFUNC XSTATUS EVBOOK_FoundItem	(EVBOOK * this,
								   XPROGHANDLE prog_handle,
                                   XLOCATOR *locator,
                                   XTIME*   time,
								   XBOOL check_resolve
								   );
/*----------------------------------------
book new item into PSC
------------------------------------------*/
PRVFUNC XSTATUS EVBOOK_NewItem	(EVBOOK * this,
								   XPROGHANDLE prog_handle,
								   XLOCATOR *locator
								   );
/*----------------------------------------
set strategy of series db
------------------------------------------*/
PRVFUNC XSTATUS EVBOOK_SetStrategy (EVBOOK * this);

/*----------------------------------------
get strategy of series db
------------------------------------------*/
PRVFUNC XSTATUS EVBOOK_GetStrategy (EVBOOK * this);
/*----------------------------------------
merge psc startegy with series strategy-based on higher
------------------------------------------*/
PRVFUNC XSTATUS EVBOOK_MergeStrategy (_in_ EVBOOK * this,/*this object*/
								   _in_ XPROGHANDLE prog_handle /*program handle*/
								   );
/*----------------------------------------
merge psc startegy with series strategy for tracking series
------------------------------------------*/
PRVFUNC XSTATUS EVBOOK_MergeTrackStrategy (_in_ EVBOOK * this,/*this object*/
								   _in_ XPROGHANDLE prog_handle /*program handle*/
								   );

/*-------------------------------
if series is too old in-active, delete it
-----------------------------------------*/
PRVFUNC XSTATUS EVBOOK_DeleteIfSeriesOldInactive (EVBOOK *this);
/*---------------------------------------------------
idea:
-return 2 if one of the following occur:
1-there is a past event. 
	in this case need to copy its properties to series db-
	or to merge them?
2-no future events of series
-----------------------------------------------------*/
PRVFUNC XSTATUS EVBOOK_IsPassed (EVBOOK * this,			/*this object*/
								 XTIME new_event_time,/*the time of event in document*/
								XBOOL *is_passed      /*is time passed and series should be activated*/
								   );
/*-----------------------
book reminder
-----------------------*/
#ifdef DIGIBOX_REMINDER
PRVFUNC XSTATUS EVBOOK_Reminder	   (EVBOOK *this,
									XLOCATOR *locator,
									XBOOL to_book);
#endif /*DIGIBOX_REMINDER*/

/*NA@NDS added 27/10/2008 for Foxtel CR38*/
PRVFUNC XSTATUS EVBOOK_SetEventGuardTimeExt (_in_ EVBOOK * this,
													XPROGHANDLE prog_handle _in_/*program handle*/);
PRVFUNC XSTATUS EVBOOK_GetEventGuardTimeExt (_in_ EVBOOK * this,
													XPROGHANDLE prog_handle _in_/*program handle*/);
/*end of adding*/
/*========================================================*/
/*------------
get fatal error
----------------*/
PRVFUNC XSTATUS EVBOOK_getFatalError (void){
	//XDEBUG_DEFINE_FUNC_INFO_N("EVBOOK_getFatalError");

	return evbook_this.fatal_error;
}
/*------------
get fatal error
----------------*/
PRVFUNC EVBOOK *EVBOOK_getThis (void){
	//XDEBUG_DEFINE_FUNC_INFO_N("EVBOOK_getThis");

	return (&evbook_this);
}
/*-----------------------
  set booking counter equals to zero
-----------------------*/
void EVBOOK_ResetBookCounter (void){
	//XDEBUG_DEFINE_FUNC_INFO_N("EVBOOK_ResetBookCounter");
	book_counter=0;
}
/*-----------------------
 increase booking counter 
-----------------------*/
/*PRVFUNC void EVBOOK_IncreaseBookCounter (void){
	//XDEBUG_DEFINE_FUNC_INFO_N("EVBOOK_IncreaseBookCounter");

	book_counter++;
}
*/
/*-----------------------
  return true if maximum booking was done
-----------------------*/
XBOOL EVBOOK_IsMaxBookCounter (void){
	//XDEBUG_DEFINE_FUNC_INFO_N("EVBOOK_IsMaxBookCounter");

	if (book_counter>=MAX_BOOKING_PER_DOC){
		return XTRUE;
	}
	return XFALSE;
}
/*-----------------------
  time stamp for preformance test
-----------------------*/

static void EVBOOK_TimeStamp (XUCHAR *str){
#ifdef SERIES_CONFIG_TEST_PREFORMANCE
	static int old_ticks=0;
	static int new_ticks;
	int ticks_range=0;
	new_ticks=X_NDS_OS_Get_Time_In_Ticks ();
	ticks_range=new_ticks-old_ticks;
	old_ticks=new_ticks;
	o_printf ("EVBOOK:<%s>%d:%d,range=%d\n",str,new_ticks,old_ticks,ticks_range);
#endif /*SERIES_CONFIG_TEST_PREFORMANCE*/
}
/*----------------------------------
handle event, when resolved
-----------------------------------*/
PKGFUNC XSTATUS EVBOOK_HandleEvent (CDBHANDLE *cdb_handle,
								   XLOCATOR *locator,
								   XTIME *time
								   ){

	XDEBUG_DEFINE_FUNC(EVBOOK_HandleEvent)

	XSTATUS stat=XSTATUS_OK;
	EVBOOK * this;
	XBOOL to_continue=XTRUE;
	XTIME current_time={0,0};
	

#ifdef SERIES_CONFIG_CHECK_IF_BOOKABLE
	XLOCATOR_EVENT locator_event;
	XBOOL is_bookable = XTRUE;
#endif /*SERIES_CONFIG_CHECK_IF_BOOKABLE*/
	
#ifdef TYPE_TO_STRING_ON 
	XUCHAR time_str [TIME_STR_SIZE]; 
	XUCHAR loc_str [PSCTYPE_MAX_LOCATOR_STRING_LEN];
#endif /*TYPE_TO_STRING_ON */
	

	this=EVBOOK_getThis ();
	/*check fatal error*/
	stat=EVBOOK_getFatalError();

	
/*###########get crid and type###################*/
	if (stat==XSTATUS_OK){
        stat = CRIDDB_GetCridID (cdb_handle,&(this->crid));
	}
	if (stat==XSTATUS_OK){
        stat = CRIDDB_GetCridType (cdb_handle,&(this->crid_type));
	}
	
	if (stat==XSTATUS_OK){
        stat=SERIES_FromCrid (this->crid, this->crid_type, &this->ser_id, &this->ser_type);
	}
	if (stat==XSTATUS_OK){
		stat=CRID_ToString (this->crid,this->cridstr);
	}
		
/*#############debug locator and time#################*/
#ifdef TYPE_TO_STRING_ON 
	
	if (stat==XSTATUS_OK){
			TYPE2STR_Xlocator (locator,loc_str);
			TYPE2STR_Xtime (*time,time_str);
			XDEBUG_LOW_REPORT_2(0u, "[0x%8s],[%15s]\n",this->cridstr,loc_str);
			XDEBUG_LOW_REPORT_1(0u, "[%20s]\n",time_str);
	}
	else {
		xstrcpy ((char*)loc_str,"bad locator");
	}
#ifdef SERIES_CONFIG_MILESTONES
	 MIL_LOG_4 (stat,SERIES_RESOLVE_EVENT__SER_ID_d_TYPE_d_LOCATOR_s_TIME_d,
		 this->ser_id, this->ser_type,loc_str,time->time);

#endif /*SERIES_CONFIG_MILESTONES*/
#endif /* TYPE_TO_STRING_ON */

	XDEBUG_HIGH_REPORT_3(0u, "0:%d<%8s>,0x%x\n",to_continue,this->cridstr,stat);


/*############check if event is bookable###############*/
#ifdef SERIES_CONFIG_CHECK_IF_BOOKABLE
	if ((stat == X_OK)&&(to_continue==XTRUE)){
		stat = XMW_LOCATOR_EVENT_MakeFromLocator(locator, &locator_event); /* convert locator to locator event */
		if (stat == X_OK){
			stat = XMW_LOCATOR_EVENT_IsEventBookable(&locator_event, &is_bookable);
		}
		if ( (stat == X_OK && is_bookable == XFALSE) || (stat == XSTATUS_NOT_AVAILABLE) ) {
			/* the event is not bookable (out of bouquet etc.) OR the staus was wrong because svl is in transition or something like that */
			XDEBUG_LOW_REPORT_1(0u, "event will not be booked. stat=0x%x\n",stat);
#ifdef TYPE_TO_STRING_ON 
				XDEBUG_ERROR_2(0u, "not booked due to MW:[%20s],[%15s]\n",time_str,loc_str);
#endif /*TYPE_TO_STRING_ON*/
			stat = X_OK; 
			to_continue=XFALSE;	
		}
	}
#endif /*SERIES_CONFIG_CHECK_IF_BOOKABLE*/


	XDEBUG_HIGH_REPORT_3(0u, "1:%d<%8s>,0x%x\n",to_continue,this->cridstr,stat);

/*###########check event is future###############*/
	if ((stat == X_OK)&&(to_continue==XTRUE)){
		stat=TDATE_GetCurrent (&current_time);
		if ( (stat==X_OK) &&  (TDATE_Diff (current_time,(*time)) >=0) ){
			XDEBUG_ERROR_2(0u, "<%8s>,locator has already started:0x%x\n",this->cridstr,stat);
#ifdef TYPE_TO_STRING_ON 
			XDEBUG_ERROR_2(0u, "not booked due to time:[%20s],[%15s]\n",time_str,loc_str);
#endif /* TYPE_TO_STRING_ON */
			to_continue=XFALSE;
		}/*stat of get current*/
	}/*check event is future*/

	XDEBUG_HIGH_REPORT_3(0u, "2:%d<%8s>,0x%x\n",to_continue,this->cridstr,stat);

	/*if event can be booked, try and book/override it*/
	if ((stat == X_OK)&&(to_continue==XTRUE)){
		stat=EVBOOK_HandleBookableEvent (this,cdb_handle,locator,time);
	}

	XDEBUG_HIGH_REPORT_2(0u, "3<%8s>,0x%x\n",this->cridstr,stat);

	return stat;
	}
/*----------------------------------
handle event that can be booked based on previous test
-----------------------------------*/
PRVFUNC XSTATUS EVBOOK_HandleBookableEvent (EVBOOK *this,
											CDBHANDLE *cdb_handle,
											XLOCATOR *locator,
											XTIME *time
								   ){

	XDEBUG_DEFINE_FUNC(EVBOOK_HandleBookableEvent)
	XBOOL is_active=XTRUE;
	XSTATUS stat=XSTATUS_OK;
	XSTATUS cat_lock_stat=X_ERROR;

	
	/*get psc and db handles handles*/
	if (stat==XSTATUS_OK){
		this->cdb_handle=cdb_handle;
		stat=SEQ_GetCatalogHandle (&(this->cat_handle));
	}
	XDEBUG_HIGH_REPORT_1(0u, "1:0x%x\n",stat);
	

	this->meta.was_reminder=XFALSE;
	this->meta.is_reminder=XFALSE;
	this->meta.is_record=XFALSE;
	this->meta.is_keep=XFALSE;
    this->meta.is_parental_lock=XFALSE;
    this->meta.is_parent_event_valid=XFALSE;
    this->meta.parent_channel_key = 0;
    this->meta.end_guard_time_ext =0;

	
	EVBOOK_TimeStamp ("--start---");

	/*lock catalog*/
	if (stat==XSTATUS_OK){
		cat_lock_stat=XCATALOG_Lock (this->cat_handle);
		if ((cat_lock_stat !=XSTATUS_OK)&&(stat==XSTATUS_OK)){
			stat=cat_lock_stat;
		}
	}

	EVBOOK_TimeStamp ("start");


	if (stat==XSTATUS_OK){
		stat=EVBOOK_GetStrategy (this);
	}
	XDEBUG_HIGH_REPORT_2(0u, "2:<%8s>,0x%x\n",this->cridstr,stat);

    /* delete previous events of the same series */
	if (stat==XSTATUS_OK){
        stat = SERIES_DeletePreviousTrackedEvents(this->cat_handle, locator, this->ser_id);
	}

	/*check if active or not*/
	if (stat==XSTATUS_OK) {
		stat=SERIES_IsBit (cdb_handle,E_SER_BIT_ACTIVE,&is_active);
	}
	if (stat==XSTATUS_OK){
		if (is_active==XTRUE){
			XDEBUG_LOW_REPORT_2(0u, "series is active:<%8s>,0x%x\n",this->cridstr,stat);
			stat=EVBOOK_IfSeriesIsActive (this,locator,time);
		}
		else {
			XDEBUG_LOW_REPORT_2(0u, "series isn't active:<%8s>,0x%x\n",this->cridstr,stat);
			stat=EVBOOK_IfSeriesIsntActive (this,locator,time);
		}
	}
	XDEBUG_HIGH_REPORT_2(0u, "4:<%8s>,0x%x\n",this->cridstr,stat);

	EVBOOK_TimeStamp ("end");

	/*unlock*/
	if (cat_lock_stat ==XSTATUS_OK){
		cat_lock_stat=XCATALOG_Unlock (this->cat_handle);
		if ((cat_lock_stat !=XSTATUS_OK)&&(stat==XSTATUS_OK)){
			stat=cat_lock_stat;
		}
	}
	EVBOOK_TimeStamp ("--end---");


	XDEBUG_HIGH_REPORT_2(0u, "5:<%8s>,0x%x\n",this->cridstr,stat);

	return stat; 
	/* NOTE: this function has another exit point if event is not bookable
	-see SERIES_CONFIG_CHECK_IF_BOOKABLE*/
}
/*----------------------------------------
When series is active -handle booking events
------------------------------------------*/

PRVFUNC XSTATUS EVBOOK_IfSeriesIsActive		(EVBOOK * this,
								   XLOCATOR *locator,
								   XTIME *time
								   ){

	XDEBUG_DEFINE_FUNC(EVBOOK_IfSeriesIsActive)

	XPROGHANDLE prog_handle;				/*program handle of program*/
	XBOOKING_STRATEGY strategy=0;			/*startegy of program*/
	XBOOL valid_event_id;					/*is event valid, when converting locator*/
	MW_EVENT_REF mw_ev;						/*locator as MW event ref*/
	XLOCATOR_EVENT loc_ev;					/*locator event*/
	XSTATUS stat=XSTATUS_OK;						/*function status*/
	XSTATUS handle_stat=X_ERROR;			/*program handle status*/

#ifdef SERIES_CONFIG_MILESTONES
			MIL_LOG_2 (stat,SERIES_RESOLVE_SERIES_IS_ACTIVE__SER_ID_d_TYPE_d,
			this->ser_id, this->ser_type);
#endif /*SERIES_CONFIG_MILESTONES*/

	memset (&mw_ev,0,sizeof (MW_EVENT_REF));

	XDEBUG_HIGH_REPORT_2(0u, "1:<%8s>,0x%x\n",this->cridstr,stat);

	/*no need to do activating for series-its already activated*/
	this->meta.do_activate=XFALSE;
	/*prepare strategy-to be used when adding new event*/
	if (stat==XSTATUS_OK){
		stat=X_ERROR;
		if (this->meta.is_record==XTRUE){
			strategy=strategy | F_XBOOKING_STRATEGY_RECORD;
		}
		if (this->meta.is_reminder==XTRUE){
			strategy=strategy | F_XBOOKING_STRATEGY_REMIND;
		}
		stat=XSTATUS_OK;
	}
	XDEBUG_HIGH_REPORT_2(0u, "2:<%8s>,0x%x\n",this->cridstr,stat);

	/*create mw ref from locator,and locator event then check if in PSC*/
	if (stat==XSTATUS_OK){
		stat=XMW_LOCATOR_ReadEvent(locator,
                                    &valid_event_id,
                                    &mw_ev);
	}
	if (stat==XSTATUS_OK){
		stat=XMW_LOCATOR_EVENT_Make (valid_event_id,mw_ev,&loc_ev);
	}
	XDEBUG_HIGH_REPORT_2(0u, "3:<%8s>,0x%x\n",this->cridstr,stat);


	if (stat==XSTATUS_OK){
		handle_stat=XCATALOG_FindByRef (this->cat_handle,&prog_handle,&loc_ev,time);
	}
	if ((handle_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK)){
		stat=handle_stat;
	}
	XDEBUG_HIGH_REPORT_2(0u, "4:<%8s>,0x%x\n",this->cridstr,stat);


	/******************************
	A:if program exist:
		go to found item
	B:if program doesn't exist:
		book it
	*******************************/
		if (stat==XSTATUS_OK){
		XDEBUG_LOW_REPORT_0(0u, "4:item was already booked\n");
		stat=EVBOOK_FoundItem (this,prog_handle,locator,time,XTRUE);
	}/*(stat==XSTATUS_OK)*/
	/*if program wasn't found need to add it*/
	else if (stat==XCATALOG_WARN_DIDNT_FIND_BY_REF){
			XDEBUG_HIGH_REPORT_0(0u, "5:item isn't booked-need to book it\n");
			stat=XSTATUS_OK;
			handle_stat=XCATALOG_AddItem (this->cat_handle,&prog_handle,&loc_ev,time,EVBOOK_DEF_DURATION,strategy);
			
			if ((handle_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK)){
				stat=handle_stat;
			}
			if (stat==XSTATUS_OK){
                stat = EVBOOK_NewItem (this,prog_handle,locator);
			}
	}/*(stat==XCATALOG_WARN_DIDNT_FIND_BY_REF)*/

	XDEBUG_HIGH_REPORT_2(0u, "6:<%8s>,0x%x\n",this->cridstr,stat);
	
	if (handle_stat==XSTATUS_OK){
		handle_stat=XCATALOG_FreeProgramHandle (this->cat_handle,prog_handle);
		if ((handle_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
			stat=handle_stat;
	}

	XDEBUG_HIGH_REPORT_2(0u, "7:<%8s>,0x%x\n",this->cridstr,stat);

	return stat;
}
/*----------------------------------------
new item was added to psc-
need to set it properties.
------------------------------------------*/
PRVFUNC XSTATUS EVBOOK_NewItem	(EVBOOK * this,
								   XPROGHANDLE prog_handle,
								   XLOCATOR *locator
								   ){
	XDEBUG_DEFINE_FUNC(EVBOOK_NewItem)

	XCLIENT_ID client_id=XCLIENT_ILLEGAL_ID;
	XUSHORT ser_bits=0;						/*series private bits*/
	XSTATUS stat=XSTATUS_OK;						/*function status*/

#ifdef SERIES_CONFIG_MILESTONES
	XPROGRAM_ID prog_id=XPROGRAM_ID_ILLEGAL;
#endif /*SERIES_CONFIG_MILESTONES*/


	o_printf ("EVBOOK:New Item\n");

	/*set client*/
	if (stat==XSTATUS_OK)
	{
        stat = XCLIENT_FindByName((XUCHAR *)XVOD_PSC_CLIENT_NAME, &client_id);
		if (stat==XSTATUS_OK){
			stat = XCATALOG_SetPropNumber (this->cat_handle, prog_handle,E_XCATALOG_PROP_BOOKING_CLIENT_ID, client_id);
		}
	}
	XDEBUG_HIGH_REPORT_2(0u, "0:<%8s>,0x%x\n",this->cridstr,stat);
	/*book event duration*/
	if (stat==XSTATUS_OK){
		stat = XCATALOG_SetPropNumber (this->cat_handle, prog_handle,E_XCATALOG_PROP_DURATION,(XULONG) MILI_PER_SEC*1234);
	}
	XDEBUG_HIGH_REPORT_2(0u, "1:<%8s>,0x%x\n",this->cridstr,stat);
    /*set link and series/track flags according to series type*/
    switch ( this->ser_type )
    {
        case E_SER_TYPE_REGULAR :
	if (stat==XSTATUS_OK){
		stat=XCATALOG_SetPropBool (this->cat_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_LINK,XTRUE);
	}
	if (stat==XSTATUS_OK){
		stat=XCATALOG_SetPropBool (this->cat_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_SERIES,XTRUE);
	}
            /*set client bits*/
            /* A tracked event should not be resolved as it's start time may always be changed and should be tracked. */
            if (stat==XSTATUS_OK){
                stat = XCATALOG_GetPropNumber (this->cat_handle, prog_handle,E_XCATALOG_PROP_CLIENT_BITS,(XULONG *)&ser_bits);
            }
            if (stat==XSTATUS_OK){
                SER_PSC_SET_RESOLVED (ser_bits);
                stat = XCATALOG_SetPropNumber (this->cat_handle, prog_handle,E_XCATALOG_PROP_CLIENT_BITS,ser_bits);
            }
            break;
        case E_SER_TYPE_TRACKING :
            if (stat==XSTATUS_OK){
                stat=XCATALOG_SetPropBool (this->cat_handle,prog_handle,E_XCATALOG_PROP_IS_EVENT_TRACKED,XTRUE);
            }
            break;
    }

	XDEBUG_HIGH_REPORT_2(0u, "2:<%8s>,0x%x\n",this->cridstr,stat);

	/*!!!!! should be removed at all!!!*/
	if (stat==XSTATUS_OK){
		stat = XCATALOG_SetPropNumber (this->cat_handle, prog_handle,E_XCATALOG_PROP_LOGICAL_CHANNEL,(XULONG)1);			
	}

	XDEBUG_HIGH_REPORT_2(0u, "3:<%8s>,0x%x\n",this->cridstr,stat);
	/*turn on psc flags*/
	if (stat==XSTATUS_OK){
		stat = SERIES_SetPsc (this->cat_handle, prog_handle,this->ser_id);			
	}
	XDEBUG_HIGH_REPORT_2(0u, "4:<%8s>,0x%x\n",this->cridstr,stat);
	/*turn on the set as linked property, since event was booked as if it was a linked event*/
    /* Michal - This should be set only for regular series. Not clear what is this property */
	if (stat==XSTATUS_OK){
		stat = XCATALOG_SetPropNumber (this->cat_handle, prog_handle,E_XCATALOG_PROP_ADDED_AS_LINKED,XTRUE);			
	}
	XDEBUG_HIGH_REPORT_2(0u, "5:<%8s>,0x%x\n",this->cridstr,stat);

	/*if keep set high priority and keep
	Note:not sure if need to copy current extended status, 
	as it suppose to copy them for future event and non-booked*/
	if (this->meta.is_keep==XTRUE){
		if (stat==XSTATUS_OK)
			stat = XCATALOG_SetPropNumber (this->cat_handle, prog_handle,E_XCATALOG_PROP_PRIORITY,E_XSERIES_PRIORITY_HIGH);			
		if (stat==XSTATUS_OK){
			stat=XCATALOG_SetPropBool (this->cat_handle, prog_handle,E_XCATALOG_PROP_KEEP,XTRUE);
		}
	}
	/*mika added 08/10/02-if no keep set normal priority*/
	else {
		if (stat==XSTATUS_OK){
			stat = XCATALOG_SetPropNumber (this->cat_handle, prog_handle,E_XCATALOG_PROP_PRIORITY,E_XSERIES_PRIORITY_MID);			
		}
	}
	
	XDEBUG_HIGH_REPORT_2(0u, "6:<%8s>,0x%x\n",this->cridstr,stat);

	/* !!! mika wrote 14/11/2002 Since today series only include non-PPV programs, 
	which are always allowed to do taping (since taping allowed is FECM connected),
	I'm setting taping allowed to be on, so copy process will work.
	Note:taping allowed bit is needed to do copy to VCR*/
	
	if (stat==XSTATUS_OK){
		stat=XCATALOG_SetPropBool (this->cat_handle, prog_handle,E_XCATALOG_PROP_TAPING_ALLOWED,XTRUE);
	}
    if (stat==XSTATUS_OK){
		stat = XCATALOG_SetPropBool (this->cat_handle, prog_handle,E_XCATALOG_PROP_PARENTAL_LOCK,this->meta.is_parental_lock);			
	}
    if (stat==XSTATUS_OK){
        stat = XCATALOG_SetPropBool (this->cat_handle, prog_handle,E_XCATALOG_PROP_PARENT_EVENT_VALID,this->meta.is_parent_event_valid);
	}
    if (stat==XSTATUS_OK){
        stat = XCATALOG_SetPropNumber (this->cat_handle, prog_handle,E_XCATALOG_PROP_PARENT_CHANNEL_KEY,this->meta.parent_channel_key);
	}
/*NA@NDS added 27/10/2008 for Foxtel CR38*/
    /*Set the guard time of the current event*/
    if (stat == XSTATUS_OK)
    {
        stat = EVBOOK_SetEventGuardTimeExt(this, prog_handle);
    }
/*end of adding*/

	/*finish process-finish booking to PSC*/
	XDEBUG_HIGH_REPORT_2(0u, "7:<%8s>,0x%x\n",this->cridstr,stat);
	if (stat==XSTATUS_OK){
		stat=XCATALOG_FinishProcess (this->cat_handle,prog_handle, XTRUE);
	}
	XDEBUG_HIGH_REPORT_2(0u, "8:<%8s>,0x%x\n",this->cridstr,stat);
	
#ifdef DIGIBOX_REMINDER
	if (stat==XSTATUS_OK){
	if (this->meta.is_reminder==XTRUE){
			XDEBUG_HIGH_REPORT_2(0u, "7.1:reminder:<%8s>,0x%x\n",this->cridstr,stat);
			stat=EVBOOK_Reminder (this,locator,XTRUE);
		}
	}
#endif
	XDEBUG_HIGH_REPORT_2(0u, "9:<%8s>,0x%x\n",this->cridstr,stat);

#ifdef SERIES_CONFIG_MILESTONES
	if (stat==XSTATUS_OK){
		XCATALOG_GetPropNumber (this->cat_handle,prog_handle,E_XCATALOG_PROP_PROGRAM_ID,&prog_id);
	}
	MIL_LOG_3 (stat,SERIES_NEW_EVENT_BOOKED__SER_ID_d_TYPE_d_PROG_ID_d,
				this->ser_id, this->ser_type,prog_id);
#endif /*SERIES_CONFIG_MILESTONES*/

	return stat;
}

/*----------------------------------------
if program exist:
		if  ghost - do nothing.
		if deleted-do nothing 
		if resolved-do nothing
		if none of the above need to set startegy and do match,
------------------------------------------*/

PRVFUNC XSTATUS EVBOOK_FoundItem	(EVBOOK * this,
								   XPROGHANDLE prog_handle,
								   XLOCATOR *locator,
								   XTIME *time,
								   XBOOL check_resolve){


	XDEBUG_DEFINE_FUNC(EVBOOK_FoundItem)

	XUSHORT ser_bits=0;						/*is event resolved*/
	XSTATUS stat=XSTATUS_OK;				/*function status*/
	XBOOL marked_to_delete=XFALSE;			/*if program was already booked and deleted*/
	XBOOL to_continue=XTRUE;				/*steps to do if program already booked*/


	XDEBUG_LOW_REPORT_0(0u, "0:item was already booked\n");
	/*check if event is ghost-i.e. inactive*/
	if ((stat==XSTATUS_OK)&&(to_continue==XTRUE)){
		if ( (stat==XSTATUS_OK) && (SERIES_IsInactiveEvent (this->cat_handle,prog_handle)==XTRUE) ){
			XDEBUG_LOW_REPORT_0(0u, "stop:item is ghost\n");
			to_continue=XFALSE;
		}
	}/*((stat==XSTATUS_OK)&&(to_continue==XTRUE))*/
	XDEBUG_HIGH_REPORT_2(0u, "1:after ghost check:continue:%d,stat:0x%x\n",to_continue,stat);
	
	/*MF@NDS 29/07/2007 cq 136437
	if event is already marked to be deleted-ignore it*/
	if ( (stat==XSTATUS_OK) &&(to_continue==XTRUE) ){
		stat=XCATALOG_GetPropBool (this->cat_handle,prog_handle,E_XCATALOG_PROP_IS_DELETED,&marked_to_delete);
		if ( (stat==XSTATUS_OK)&&(marked_to_delete==XTRUE) ){
			XDEBUG_LOW_REPORT_0(0u, "stop:item is marked to delete\n");
			to_continue=XFALSE;
		}
	}/*((stat==XSTATUS_OK) &&(to_continue==XTRUE))*/
	XDEBUG_HIGH_REPORT_2(0u, "2:after delete check:continue:%d,stat:0x%x\n",to_continue,stat);
    
	/* if event is already resolved-ignore*/
	if ( (stat==XSTATUS_OK) &&(to_continue==XTRUE) &&(check_resolve==XTRUE) ){
		stat=XCATALOG_GetPropNumber (this->cat_handle,prog_handle,E_XCATALOG_PROP_CLIENT_BITS,(XULONG *)&ser_bits);
		if ( (stat==XSTATUS_OK) &&(SER_PSC_IS_RESOLVED(ser_bits)==XTRUE) ){				
			XDEBUG_HIGH_REPORT_0(0u, "stop:item was resolved\n");
			to_continue=XFALSE;
		}
	}/*((stat==XSTATUS_OK) &&(to_continue==XTRUE))*/
	if (check_resolve==XTRUE){
	XDEBUG_HIGH_REPORT_2(0u, "3:after resolve check:continue:%d,stat:0x%x\n",to_continue,stat);
	}
	else{
		XDEBUG_HIGH_REPORT_2(0u, "3:no resolve check:continue:%d,stat:0x%x\n",to_continue,stat);
	}
	/*if item is booked, and not ghost, marked to delete or resolve- call exist item to override it
	 no matter if is part of series/tracking or not
     (if it was resolved it is part of a series/tracking) */
	if ( (stat==XSTATUS_OK) &&(to_continue==XTRUE) ){
		XDEBUG_HIGH_REPORT_0(0u, "should set new strategy etc\n");
		stat = EVBOOK_OverrideExistItem (this,prog_handle,locator,time);
		to_continue=XFALSE;
	}
	XDEBUG_HIGH_REPORT_2(0u, "4:after roverride:continue:%d,stat:0x%x\n",to_continue,stat);

	return stat;
}
/*----------------------------------------
set for an existing event crid, client name 
------------------------------------------*/

PRVFUNC XSTATUS EVBOOK_OverrideExistItem	(EVBOOK * this,
								   XPROGHANDLE prog_handle,
								   XLOCATOR *locator,
								   XTIME *time){
	XDEBUG_DEFINE_FUNC(EVBOOK_OverrideExistItem)

	XCLIENT_ID client_id=XCLIENT_ILLEGAL_ID;/*client id*/
	XUSHORT ser_bits=0;						/*series private bits*/
	XSTATUS stat=XSTATUS_OK;						/*function status*/

	o_printf ("EVBOOK:exist Item\n");

	/*start process*/
	if (stat==XSTATUS_OK){
		stat=XCATALOG_StartProcess (this->cat_handle,prog_handle);
	}
	XDEBUG_HIGH_REPORT_2(0u, "1:<%8s>,0x%x\n",this->cridstr,stat);
	/*set client bits*/
	if (stat==XSTATUS_OK){
		stat = XCATALOG_GetPropNumber (this->cat_handle, prog_handle,E_XCATALOG_PROP_CLIENT_BITS,(XULONG *)&ser_bits);			
	}
	if (stat==XSTATUS_OK){
		SER_PSC_SET_RESOLVED (ser_bits);
		stat = XCATALOG_SetPropNumber (this->cat_handle, prog_handle,E_XCATALOG_PROP_CLIENT_BITS,ser_bits);			
	}	
	/*set crid in psc db*/
	if (stat==XSTATUS_OK){
		stat = SERIES_SetPsc (this->cat_handle, prog_handle,this->ser_id);			
	}
	XDEBUG_HIGH_REPORT_2(0u, "2:<%8s>,0x%x\n",this->cridstr,stat);

	/*set client*/
	if (stat==XSTATUS_OK)
	{
        stat = XCLIENT_FindByName((XUCHAR *)XVOD_PSC_CLIENT_NAME, &client_id);
		if (stat==XSTATUS_OK){
			stat = XCATALOG_SetPropNumber (this->cat_handle, prog_handle,E_XCATALOG_PROP_BOOKING_CLIENT_ID, client_id);
		}
	}
	/*set added as link flag*/
    /* Michal - check if this property is used */
	if (stat==XSTATUS_OK){
		stat = XCATALOG_SetPropNumber (this->cat_handle, prog_handle,E_XCATALOG_PROP_ADDED_AS_LINKED,XTRUE);			
	}
	XDEBUG_HIGH_REPORT_2(0u, "3:<%8s>,0x%x\n",this->cridstr,stat);

	/*merge strategies and set them in psc*/
    switch ( this->ser_type )
    {
        case E_SER_TYPE_REGULAR :
            if (stat==XSTATUS_OK){
                stat=XCATALOG_SetPropBool (this->cat_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_LINK,XTRUE);
            }
            if (stat==XSTATUS_OK){
                stat=XCATALOG_SetPropBool (this->cat_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_SERIES,XTRUE);
            }
            if (stat==XSTATUS_OK){
                /* This function checks the event's and series's properties, but set only the event's */
                stat = EVBOOK_MergeStrategy (this,prog_handle);
            }
		XDEBUG_HIGH_REPORT_2(0u, "4:Ser:<%8s>,0x%x\n",this->cridstr,stat);

            break;
        case E_SER_TYPE_TRACKING :
            if (stat==XSTATUS_OK){
                stat=XCATALOG_SetPropBool (this->cat_handle,prog_handle,E_XCATALOG_PROP_IS_EVENT_TRACKED,XTRUE);
            }

            if (stat==XSTATUS_OK){
                stat=XCATALOG_SetPropNumber (this->cat_handle,prog_handle,E_XCATALOG_PROP_START_TIME, time->time);
            }
            if (stat==XSTATUS_OK){
                /*  */
                stat = EVBOOK_MergeTrackStrategy (this,prog_handle);
            }
		XDEBUG_HIGH_REPORT_2(0u, "4:Track:<%8s>,0x%x\n",this->cridstr,stat);
            break;
	}
	/*finish process*/
	XDEBUG_HIGH_REPORT_2(0u, "5:<%8s>,0x%x\n",this->cridstr,stat);
	if (stat==XSTATUS_OK){
		stat=XCATALOG_FinishProcess (this->cat_handle,prog_handle, XTRUE);
	}
	XDEBUG_HIGH_REPORT_2(0u, "6:<%8s>,0x%x\n",this->cridstr,stat);
	/*copy new strategy to series db
	NOTE:this si done out of merge, I prefer to do it outside of changing psc db*/	
	if (stat==XSTATUS_OK){
        /* This function sets the series properties from the this
         * that is prepared in EVBOOK_MergeStrategy or EVBOOK_MergeTrackStrategy*/
        stat = EVBOOK_SetStrategy (this);
	}

	XDEBUG_HIGH_REPORT_2(0u, "7:<%8s>,0x%x\n",this->cridstr,stat);
		
#ifdef DIGIBOX_REMINDER
	if (stat==XSTATUS_OK){
	if (this->meta.was_reminder==XTRUE){
			XDEBUG_HIGH_REPORT_2(0u, "8.1:reminder:<%8s>,0x%x\n",this->cridstr,stat);
			stat=EVBOOK_Reminder (this,locator,XFALSE);
		}
	}
#endif
	XDEBUG_HIGH_REPORT_2(0u, "8:<%8s>,0x%x\n",this->cridstr,stat);

	return stat;
}
/*----------------------------------------
Book Reminder
------------------------------------------*/
#ifdef DIGIBOX_REMINDER
PRVFUNC XSTATUS EVBOOK_Reminder	   (EVBOOK *this,
										XLOCATOR *locator,
										XBOOL to_book){
	XDEBUG_DEFINE_FUNC(EVBOOK_Reminder)


	XMSG msg;
	XSTATUS stat=XSTATUS_OK;
	/*for the moment assume no pop-up !!!*/
	msg.info.s[0]=locator->service_ref.channel_key;
	msg.info.s[1]=locator->event_id;
	msg.info.l[1]=this->crid.id;
#ifndef PC_ENV
	app_post_message (&msg);
#endif
	return stat;
}
#endif
/*----------------------------------------
When series is active -handle booking events
------------------------------------------*/

PRVFUNC XSTATUS EVBOOK_IfSeriesIsntActive		(EVBOOK * this,
								   XLOCATOR *locator,
								   XTIME *time
								   ){
	XDEBUG_DEFINE_FUNC(EVBOOK_IfSeriesIsntActive)

	XPROGHANDLE prog_handle;				/*program handle of program*/
	XBOOKING_STRATEGY strategy=0;			/*startegy of program*/
	XBOOL valid_event_id;					/*is event valid, when converting locator*/
	MW_EVENT_REF mw_ev;						/*mw event ref*/
	XLOCATOR_EVENT	loc_ev;					/*locator event*/
	XPROGRAM_ID prog_id=XPROGRAM_ID_ILLEGAL;/*program id*/
	XBOOL is_passed=XFALSE;					/*is there is an event , which its time has passed*/
	XBOOL was_found=XTRUE;					/*was program found in psc*/	
	XSTATUS stat=XSTATUS_OK;						/*function status*/
	XSTATUS handle_stat=X_ERROR;			/*program handle status*/

#ifdef SERIES_CONFIG_MILESTONES
			MIL_LOG_2 (stat,SERIES_RESOLVE_SERIES_ISNT_ACTIVE__SER_ID_d_TYPE_d,
				this->ser_id, this->ser_type);
#endif /*SERIES_CONFIG_MILESTONES*/
	memset (&mw_ev,0,sizeof (MW_EVENT_REF));


	XDEBUG_HIGH_REPORT_2(0u, "1:<%8s>,0x%x\n",this->cridstr,stat);
		
	/*initilize it to no actiavation-if needed, we will activate series.*/
	this->meta.do_activate=XFALSE;
			
	/*create mw ref from locator,and locator event then check if in PSC*/
	if (stat==XSTATUS_OK){
		stat=XMW_LOCATOR_ReadEvent(locator,
                                   &valid_event_id,
                                    &mw_ev);
	}
	if (stat==XSTATUS_OK){
		stat=XMW_LOCATOR_EVENT_Make (valid_event_id,mw_ev,&loc_ev);
	}
	XDEBUG_HIGH_REPORT_2(0u, "2:<%8s>,0x%x\n",this->cridstr,stat);
	if (stat==XSTATUS_OK){
		handle_stat=XCATALOG_FindByRef (this->cat_handle,&prog_handle,&loc_ev,time);
	}
	if ((handle_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK)){
		stat=handle_stat;
	}
	XDEBUG_HIGH_REPORT_2(0u, "3:<%8s>,0x%x\n",this->cridstr,stat);
		
	/*if this program exist in psc, with series id on, 
	need to activate series, and if event is active - merge series and event*/
	if (stat==XSTATUS_OK){
        stat=EVBOOK_CheckIfEventIsBookedAsSeries (this,prog_handle,locator, time);
	}
	/*if event wasn't found set status to be ok, but mark that we have no event*/
	else if (stat==XCATALOG_WARN_DIDNT_FIND_BY_REF){
		was_found=XFALSE;
		stat=XSTATUS_OK;
	}
	else {
		XDEBUG_LOW_REPORT_1(0u, "Wrong status:0x%x\n",stat);
	}
	/*if this program wasn't booked as series,
	but one of the 2 occured:
	an event of this series exist, and new event in doc comes after 
	need to activate series
	afterwards need to copy fields to series db*/
	
	if 	((stat==XSTATUS_OK)&&(this->meta.do_activate==XFALSE)){
		stat=EVBOOK_IsPassed (this,*time,&is_passed);
		if ((stat==XSTATUS_OK)&&(is_passed==XTRUE)){
				XDEBUG_HIGH_REPORT_0(0u, "4.2: series needs to be activated\n");
				/*series should be activated*/
				this->meta.do_activate=XTRUE;
				if (stat==XSTATUS_OK){
					stat=SERIES_SetBit (this->cdb_handle,E_SER_BIT_ACTIVE,this->meta.do_activate);
				}
				/*if event is new - book new event*/
				if (was_found==XFALSE){
					XDEBUG_HIGH_REPORT_2(0u, "4.2.1 :item isn't booked-strategy:0x%x, stat:0x%x\n",strategy,stat);
					/*prepare strategy-to be used when adding new event*/
					if (this->meta.is_record==XTRUE){
						strategy=strategy | F_XBOOKING_STRATEGY_RECORD;
					}
					if (this->meta.is_reminder==XTRUE){
						strategy=strategy | F_XBOOKING_STRATEGY_REMIND;
					}
					/*book new event*/
					handle_stat=XCATALOG_AddItem (this->cat_handle,&prog_handle,&loc_ev,time,EVBOOK_DEF_DURATION,strategy);
		
					if ((handle_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK)){
						stat=handle_stat;
					}
					if (stat==XSTATUS_OK){
						stat=EVBOOK_NewItem (this,prog_handle,locator);
					}
				}
				/*event was found, but wasn't series*/
				else {
					if (stat==X_OK){
						stat=XCATALOG_GetPropNumber (this->cat_handle,prog_handle,E_XCATALOG_PROP_PROGRAM_ID,&prog_id);
					}
					XDEBUG_HIGH_REPORT_1(0u, "4.2.2:item %d was already booked, should activate series\n",prog_id);
					/*if event is inactive-do nothing,
					else merge properties*/
					if  (stat==XSTATUS_OK){
                        stat=EVBOOK_FoundItem (this,prog_handle,locator, time, XFALSE);
					}

				}
			}/*series had a past event*/
	}/*if 	((stat==XSTATUS_OK)&&(this->meta.do_activate==XFALSE))*/
	XDEBUG_HIGH_REPORT_2(0u, "5:<%8s>,0x%x\n",this->cridstr,stat);
	
	if (handle_stat==XSTATUS_OK){
		handle_stat=XCATALOG_FreeProgramHandle (this->cat_handle,prog_handle);
		if ((handle_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
			stat=handle_stat;
	}
	/*if series wasn't activated and too old, delete it*/
	if (stat==XSTATUS_OK){
		stat=EVBOOK_DeleteIfSeriesOldInactive (this);
	}
	XDEBUG_HIGH_REPORT_3(0u, "6:<%8s>,was activated:%d,0x%x\n",this->cridstr,this->meta.do_activate,stat);

	return stat;
}
/*----------------------------------------------------
check if event was booked as a series.
if it was, actiavte series.
if it isn't inactive, merge event and series properties
--------------------------------------------------*/
PRVFUNC XSTATUS EVBOOK_CheckIfEventIsBookedAsSeries  (EVBOOK * this,/*evbooker*/
		                                      XPROGHANDLE prog_handle _in_ , /*program handle*/
                                             XLOCATOR *locator _in_ ,/*event locator*/
                                             XTIME* time _in_ /* event's start time */
			                                 ){
	XDEBUG_DEFINE_FUNC(EVBOOK_CheckIfEventIsBookedAsSeries)

	XSERIES_NUM prog_ser_id;				/*program crid*/
	XPROGRAM_ID prog_id=XPROGRAM_ID_ILLEGAL;/*program id*/
	XBOOL is_series=XFALSE;					/*is program part of series*/
	XSTATUS stat=XSTATUS_OK;						/*function status*/
	
	stat=SERIES_GetPsc (this->cat_handle,prog_handle,&prog_ser_id);
	if (stat==XSTATUS_OK){
		stat=XCATALOG_GetPropBool (this->cat_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_SERIES,&is_series);
	}
	if ((stat==XSTATUS_OK)&&
		(this->ser_id==prog_ser_id)&&
		(is_series==XTRUE)){
		/*series needs to be activated*/
		this->meta.do_activate=XTRUE;
		stat=XCATALOG_GetPropNumber (this->cat_handle,prog_handle, E_XCATALOG_PROP_PROGRAM_ID,&prog_id);
	    XDEBUG_HIGH_REPORT_1(0u, "4.1:item %d was already booked, should activate series\n",prog_id);
		if (stat==XSTATUS_OK){
			stat=SERIES_SetBit (this->cdb_handle,E_SER_BIT_ACTIVE,this->meta.do_activate);
		}
		if  (stat==XSTATUS_OK){
			XDEBUG_HIGH_REPORT_1(0u, "4.1.1:item %d was already booked,if active and not deleted,merge properties\n",prog_id);

            stat=EVBOOK_FoundItem (this,prog_handle,locator, time, XFALSE);
		}
	}
	return stat;
}
/*-------------------------------
if series is too old in-active, delete it
-----------------------------------------*/
PRVFUNC XSTATUS EVBOOK_DeleteIfSeriesOldInactive (EVBOOK *this){
	XDEBUG_DEFINE_FUNC(EVBOOK_DeleteIfSeriesOldInactive)

	XBOOL is_active=XFALSE;					/*if series is active*/
	XTIME current_time;						/*current time*/
	XTIME book_time;						/*series booking time*/
	XSTATUS stat=XSTATUS_OK;						/*function status*/


	if (stat==XSTATUS_OK)
		stat=SERIES_IsBit (this->cdb_handle,E_SER_BIT_ACTIVE,&is_active);
	if ((stat==XSTATUS_OK)&&(is_active==XFALSE)){
		stat=TDATE_GetCurrent (&current_time);
		if (stat==XSTATUS_OK)
			stat=CRIDDB_GetBookingTime (this->cdb_handle,&book_time);
		if ((stat==XSTATUS_OK)&& 
			(TDATE_Diff (current_time,book_time)>MAX_SERIES_INACTIVE_DURATION)){

#ifdef SERIES_CONFIG_MILESTONES
	MIL_LOG_3 (stat,SERIES_DELETE_OLD_INACTIVE_SERIES__SER_ID_d_BOOKING_TIME_d_CURRENT_TIME_d,
			this->ser_id,book_time.time,current_time.time);
#endif /*SERIES_CONFIG_MILESTONES */
	
			
			/*!!!!!!!!!force series delete-maybe simple delete will work?*/
			XDEBUG_HIGH_REPORT_1(0u, "Series [%8s] wasn't active and too old, to be deleted\n",this->cridstr);
			stat=CRIDDB_ItemRemove (this->cdb_handle);
		}
	}
	return stat;
}
/*---------------------------------------------------
idea:
-return 2 if one of the following occur:
1-there is a past event. 
	in this case need to copy its properties to series db-
	or to merge them?
2-no future events of series
-----------------------------------------------------*/
PRVFUNC XSTATUS EVBOOK_IsPassed (EVBOOK * this,
								 XTIME event_time, /*the time of new event in doc*/
								XBOOL *is_passed	/*is time passed and series hsould get activated*/
								   ){
	XDEBUG_DEFINE_FUNC(EVBOOK_IsPassed)

	XPROGHANDLE prog_handle;				/*program handle*/
	XSERIES_NUM prog_ser_id;				/*program crid*/
	XULONG size;							/*size of psc*/
	int num,i;								/*loop counter and size*/
	XTIME current_time;						/*current time*/
	XTIME prog_time;						/*program time*/
	XTIME book_time;						/*activation time*/
	XBOOL is_series=XFALSE;					/*is program part of series*/
	XSTATUS stat=XSTATUS_OK;						/*function status*/
	XSTATUS handle_stat=X_ERROR;			/*program handle status*/
	
	if (stat==XSTATUS_OK){
		stat=TDATE_GetCurrent (&current_time);
	}
	if (stat==XSTATUS_OK){
		stat=XCATALOG_GetNumItems (this->cat_handle,&size);
	}
	if (stat==XSTATUS_OK){
		stat=CRIDDB_GetBookingTime (this->cdb_handle,&book_time);
	}
	/*run on psc programs to find a lost activated event*/
	if (stat==XSTATUS_OK){
		num=(int) size;
		for (i=0;i<num;i++){
			/*get program handle*/
			if (stat==XSTATUS_OK)
				handle_stat=XCATALOG_GetItem (this->cat_handle,&prog_handle,i);
			if ((handle_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
				stat=handle_stat;
			/*get program series engine props*/	
			if (stat==XSTATUS_OK){
				stat=SERIES_GetPsc (this->cat_handle,prog_handle,&prog_ser_id);
			}
			if (stat==XSTATUS_OK){
				stat=XCATALOG_GetPropBool (this->cat_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_SERIES,&is_series);
			}
			/*check if event is an activation event which has past*/
			if ((stat==XSTATUS_OK)
				&&(this->ser_id==prog_ser_id)
				&&(is_series==XTRUE)){
				/*get program time*/
				if (stat==XSTATUS_OK){
					prog_time.milli=0;
					stat=XCATALOG_GetPropNumber (this->cat_handle,prog_handle,E_XCATALOG_PROP_START_TIME,&(prog_time.time));
				}
				/*if event is in past but after booking time of crid,
				or new event comes after booked event in psc*/
				if ((TDATE_Diff (book_time,prog_time)<=0)&&
					( (TDATE_Diff (current_time,prog_time)>=0)||
					  (TDATE_Diff (event_time,prog_time)>=0) ) ){
					*is_passed=XTRUE;
					break;
				}
			}
			/*free program handle*/
			if (handle_stat==XSTATUS_OK)
				handle_stat=XCATALOG_FreeProgramHandle (this->cat_handle,prog_handle);
			if ((handle_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
				stat=handle_stat;
		}
	}

	XDEBUG_HIGH_REPORT_3(0u, "%d<%8s>,0x%x\n",
		(*is_passed),
		this->cridstr,stat);

	return stat;
}
/*------------------------------------------------------
and copy flags of series from event.
-----------------------------------------------------*/
PRVFUNC XSTATUS EVBOOK_SetStrategy (EVBOOK * this){
	XDEBUG_DEFINE_FUNC(EVBOOK_SetStrategy)

	XSTATUS stat=XSTATUS_OK;

	XDEBUG_HIGH_REPORT_6(0u, "rec:%d,rem:%d,keep:%d,parental lock:%d, parent event valid:%d parent_channel_key:%d\n",
					this->meta.is_record,
					this->meta.is_reminder,
					this->meta.is_keep,
                    this->meta.is_parental_lock,
                    this->meta.is_parent_event_valid,
                    this->meta.parent_channel_key);

	if (stat==XSTATUS_OK){
		stat=SERIES_SetBit (this->cdb_handle,E_SER_BIT_RECORD,this->meta.is_record);
	}
	if (stat==XSTATUS_OK){
		stat=SERIES_SetBit (this->cdb_handle,E_SER_BIT_REMINDER,this->meta.is_reminder);
	}
	if (stat==XSTATUS_OK){
		stat=SERIES_SetBit (this->cdb_handle,E_SER_BIT_KEEP,this->meta.is_keep);
	}

    if (stat==XSTATUS_OK){
		stat=SERIES_SetBit (this->cdb_handle,E_SER_BIT_PARENTAL_LOCK,this->meta.is_parental_lock);
	}
    if (stat==XSTATUS_OK){
        stat=SERIES_SetBit (this->cdb_handle,E_SER_BIT_PARENT_EVENT_VALID,this->meta.is_parent_event_valid);
	}
    if (stat==XSTATUS_OK){
        stat = CRIDDB_SetParentChannelKey (this->cdb_handle,&(this->meta.parent_channel_key));
	}
/*NA@NDS added 27/10/2008 for Foxtel CR38*/
        /*Set the guard time extension in the series as in the current event*/
        if (stat == XSTATUS_OK)
        {
            stat = SERIES_SetSeriesEndGuardTimeExt(this->cdb_handle,this->meta.end_guard_time_ext);
        }
/*end of adding*/
	return stat;
}
/*------------------------------------------------------
set series to active 
and copy flags of series from event.
-----------------------------------------------------*/
PRVFUNC XSTATUS EVBOOK_GetStrategy (EVBOOK * this){
	//XDEBUG_DEFINE_FUNC_INFO_N ("EVBOOK_GetStrategy")

	XSTATUS stat=XSTATUS_OK;

	if (stat==XSTATUS_OK){
		stat=SERIES_IsBit (this->cdb_handle,E_SER_BIT_RECORD,&(this->meta.is_record));
	}
	if (stat==XSTATUS_OK){
		stat=SERIES_IsBit (this->cdb_handle,E_SER_BIT_REMINDER,&(this->meta.is_reminder));
	}
	if (stat==XSTATUS_OK){
		stat=SERIES_IsBit (this->cdb_handle,E_SER_BIT_KEEP,&(this->meta.is_keep));
	}
    if (stat==XSTATUS_OK){
		stat=SERIES_IsBit (this->cdb_handle,E_SER_BIT_PARENTAL_LOCK,&(this->meta.is_parental_lock));
	}
    if (stat==XSTATUS_OK){
        stat=SERIES_IsBit (this->cdb_handle,E_SER_BIT_PARENT_EVENT_VALID,&(this->meta.is_parent_event_valid));
	}
    if (stat==XSTATUS_OK){
        stat=CRIDDB_GetParentChannelKey (this->cdb_handle, &(this->meta.parent_channel_key));
	}
/*NA@NDS added 27/10/2008 for Foxtel CR38*/
        /*Get the guard time extension in the series as in the current event*/
        if (stat == XSTATUS_OK)
        {
            stat = SERIES_GetSeriesEndGuardTimeExt(this->cdb_handle,&(this->meta.end_guard_time_ext));
        }
/*end of adding*/


	return stat;
}
/*--------------------------------
merge strategy of psc and series DB,
and set result in psc db.
NOTE:I haven't set here properties in series db yet,
as psc needs to do finish process and 
I preffered not to access both db's at the same time.
series db is set in function:EVBOOK_SetStrategy
------------------------------------*/
XSTATUS EVBOOK_MergeStrategy (_in_ EVBOOK * this,
								   _in_ XPROGHANDLE prog_handle){
	XDEBUG_DEFINE_FUNC(EVBOOK_MergeStrategy)

	XSTATUS stat=XSTATUS_OK;
	XBOOL is_remind;
	XBOOL is_record;
	XBOOL is_keep;
    XBOOL parental_lock;

#ifdef SERIES_CONFIG_MILESTONES
	XPROGRAM_ID prog_id=XPROGRAM_ID_ILLEGAL;
#endif /*SERIES_CONFIG_MILESTONES*/
   /*get properties*/

	if (stat==XSTATUS_OK){
		stat = XCATALOG_GetPropBool (this->cat_handle,prog_handle,E_XCATALOG_PROP_KEEP,&is_keep);			
	}
	if (stat==XSTATUS_OK){
		stat = XCATALOG_GetPropBool (this->cat_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_REMIND,&is_remind);			
	}
	if (stat==XSTATUS_OK){
		stat = XCATALOG_GetPropBool (this->cat_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_RECORD,&is_record);			
	}

    if (stat==XSTATUS_OK){
        stat=XCATALOG_GetPropBool (this->cat_handle,prog_handle,E_XCATALOG_PROP_PARENTAL_LOCK,(XBOOL *)&parental_lock);
    }

/*debug before merge*/
	XDEBUG_HIGH_REPORT_8(0u, "0: strategy:[%d,%d,%d,%d],ser:[%d,%d,%d,%d]\n",
		is_record,
		is_remind,
		is_keep,
        parental_lock,
		this->meta.is_record,
		this->meta.is_reminder,
		this->meta.is_keep,
        this->meta.is_parental_lock
		);

    if (stat==XSTATUS_OK){
		if ((parental_lock==XTRUE)||
			(this->meta.is_parental_lock==XTRUE) ){
			parental_lock=XTRUE;
			this->meta.is_parental_lock=XTRUE;
		}
	}

	/*merge keep*/
	XDEBUG_HIGH_REPORT_2(0u, "1:<%8s>,0x%x\n",this->cridstr,stat);

	if (stat==XSTATUS_OK){
		if ( ((is_keep)==XTRUE)||
			(this->meta.is_keep==XTRUE) ){
			is_keep=XTRUE;
			this->meta.is_keep=XTRUE;
		}
	}

	XDEBUG_HIGH_REPORT_2(0u, "2:<%8s>,0x%x\n",this->cridstr,stat);

	/*RECORD/REMINDER:as record wins reminder, 
	if series strategy or event strategy was record , 
	all become record*/
	if (stat==XSTATUS_OK){
		/*if series is record and event was reminder set was reminder*/
		if ( (is_remind==XTRUE)
			&&(this->meta.is_record==XTRUE))	{
			this->meta.was_reminder=XTRUE;
		}
		/*if one of the things is xtv then set on xtv*/
		if ( (is_record==XTRUE)
			|| (this->meta.is_record==XTRUE) ){
			is_record=XTRUE;
			is_remind=XFALSE;
			this->meta.is_record=XTRUE;
			this->meta.is_reminder=XFALSE;
		}
		/*else if any prog is reminder set reminder*/
		else if ((is_remind)==XTRUE){
			this->meta.is_reminder=XTRUE;
		}
		
	}
/*debug after merge*/
	XDEBUG_HIGH_REPORT_9(0u, "3: strategy:[%d,%d,%d,%d],ser:[%d,%d,%d,%d]was:%d\n",is_record,is_remind,is_keep,parental_lock,
		this->meta.is_record,this->meta.is_reminder,this->meta.is_keep,this->meta.is_parental_lock,this->meta.was_reminder);

	/*set properties in psc db*/
	XDEBUG_HIGH_REPORT_2(0u, "4:<%8s>,0x%x\n",this->cridstr,stat);
    if (stat==XSTATUS_OK){
		stat = XCATALOG_SetPropBool (this->cat_handle, prog_handle,E_XCATALOG_PROP_PARENTAL_LOCK,parental_lock);			
	}
	

	XDEBUG_HIGH_REPORT_2(0u, "5:<%8s>,0x%x\n",this->cridstr,stat);

	/*set keep*/
	if (stat==XSTATUS_OK){
		stat = XCATALOG_SetPropBool (this->cat_handle, prog_handle,E_XCATALOG_PROP_KEEP,is_keep);			
	}
	if (stat==XSTATUS_OK){
		if (is_keep==XTRUE){
			stat = XCATALOG_SetPropNumber (this->cat_handle, prog_handle,E_XCATALOG_PROP_PRIORITY,E_XSERIES_PRIORITY_HIGH);			
		}
		/*mika 08/10/02- no need to set priority else because it was already set*/
	}

	XDEBUG_HIGH_REPORT_2(0u, "6<%8s>,0x%x\n",this->cridstr,stat);

	/*set reminder and record
	NOTE: since we can only move from reminder to record we must unset reminder before setting record
	therefore its important to set in this order*/
	if (stat==XSTATUS_OK){
		stat = XCATALOG_SetPropBool (this->cat_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_REMIND,is_remind);			
	}
	if (stat==XSTATUS_OK){
		stat = XCATALOG_SetPropBool (this->cat_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_RECORD,is_record);			
	}
/*NA@NDS added 27/10/2008 for Foxtel CR38*/
    /*Set the guard time of the current event*/
    if (stat == XSTATUS_OK)
    {
        stat = EVBOOK_SetEventGuardTimeExt(this, prog_handle);
    }
/*end of adding*/

#ifdef SERIES_CONFIG_MILESTONES
	if (stat==XSTATUS_OK){
		XCATALOG_GetPropNumber (this->cat_handle,prog_handle,E_XCATALOG_PROP_PROGRAM_ID,&prog_id);
	}
	MIL_LOG_6 (stat,SERIES_MERGE_SERIES__SER_ID_d_PROG_ID_d_IS_KEEP_d_IS_RECORD_d_IS_REMINDER_d_IS_PLOCK_d,
				this->ser_id, prog_id,this->meta.is_keep,this->meta.is_record,this->meta.is_reminder,this->meta.is_parental_lock);

#endif /*SERIES_CONFIG_MILESTONES*/

	return stat;
}
/*--------------------------------
merge strategy of psc and series DB,
and set result in psc db.
NOTE:I haven't set here properties in series db yet,
as psc needs to do finish process and 
I preffered not to access both db's at the same time.
series db is set in function:EVBOOK_SetStrategy
------------------------------------*/
XSTATUS EVBOOK_MergeTrackStrategy (_in_ EVBOOK * this,
                                   _in_ XPROGHANDLE prog_handle)
{

	XDEBUG_DEFINE_FUNC(EVBOOK_MergeTrackStrategy)

	XSTATUS stat=XSTATUS_OK;

#ifdef SERIES_CONFIG_MILESTONES
	XPROGRAM_ID prog_id=XPROGRAM_ID_ILLEGAL;
#endif /*SERIES_CONFIG_MILESTONES*/

/*debug before merge*/
   XDEBUG_HIGH_REPORT_6(0u, "2[%d,%d,%d,%d,%d,%d]\n",
		this->meta.is_record,
		this->meta.is_reminder,
		this->meta.is_keep,
        this->meta.is_parental_lock,
        this->meta.is_parent_event_valid,
        this->meta.parent_channel_key
		);

   /*get properties*/

	if (stat==XSTATUS_OK){
        stat = XCATALOG_GetPropBool (this->cat_handle,prog_handle,E_XCATALOG_PROP_KEEP,&(this->meta.is_keep));
	}
	if (stat==XSTATUS_OK){
        stat = XCATALOG_GetPropBool (this->cat_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_REMIND,&(this->meta.is_reminder));
	}
	if (stat==XSTATUS_OK){
        stat = XCATALOG_GetPropBool (this->cat_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_RECORD,&(this->meta.is_record));
	}

    if (stat==XSTATUS_OK){
        stat=XCATALOG_GetPropBool (this->cat_handle,prog_handle,E_XCATALOG_PROP_PARENTAL_LOCK,(XBOOL *)&(this->meta.is_parental_lock));
    }

    if (stat==XSTATUS_OK){
        stat=XCATALOG_GetPropBool (this->cat_handle,prog_handle,E_XCATALOG_PROP_PARENT_EVENT_VALID,(XBOOL *)&(this->meta.is_parent_event_valid));
    }

    if (stat==XSTATUS_OK){
        stat=XCATALOG_GetPropNumber (this->cat_handle,prog_handle,E_XCATALOG_PROP_PARENT_CHANNEL_KEY,(XULONG *)&(this->meta.parent_channel_key));
    }

/*NA@NDS added 27/10/2008 for Foxtel CR38*/
    /*Get the guard time extension from the event*/
    if (stat == XSTATUS_OK)
    {
        stat = EVBOOK_GetEventGuardTimeExt(this, prog_handle);
    }
/*end of adding*/

/*debug after merge*/
    XDEBUG_HIGH_REPORT_6(0u, "3: ser:[%d,%d,%d,%d,%d,%d] \n",
		this->meta.is_record,
		this->meta.is_reminder,
		this->meta.is_keep,
        this->meta.is_parental_lock,
        this->meta.is_parent_event_valid,
        this->meta.parent_channel_key
		);

#ifdef SERIES_CONFIG_MILESTONES

	if (stat==XSTATUS_OK){
		XCATALOG_GetPropNumber (this->cat_handle,prog_handle,E_XCATALOG_PROP_PROGRAM_ID,&prog_id);
	}
	MIL_LOG_8 (stat, SERIES_MERGE_TRACK__SER_ID_d_PROG_ID_d_IS_KEEP_d_IS_RECORD_d_IS_REMINDER_d_IS_PLOCK_d_IS_PARENT_d_PARENT_CH_KEY_d,
				this->ser_id, prog_id,
				this->meta.is_keep,this->meta.is_record,this->meta.is_reminder,
				this->meta.is_parental_lock,
				this->meta.is_parent_event_valid,this->meta.parent_channel_key);

#endif /*SERIES_CONFIG_MILESTONES*/


	return stat;
}

/*NA@NDS added 27/10/2008 for Foxtel CR38*/
PRVFUNC XSTATUS EVBOOK_SetEventGuardTimeExt (_in_ EVBOOK * this,
													XPROGHANDLE prog_handle _in_/*program handle*/)
{
    XDEBUG_DEFINE_FUNC(EVBOOK_SetEventGuardTimeExt)
    XSTATUS stat=XSTATUS_OK;
#ifdef XTVSER_FEATURE_EGT_EXTENSION
	/*TODO: check if it is flaged as uninitialized don't set the property*/
    if(this->meta.end_guard_time_ext != UNINITIALIZE_GUARD_TIME_EXT)
    {
        /*Set the guard time from the series*/
	    stat = XCATALOG_SetPropNumber (this->cat_handle,prog_handle,E_XCATALOG_PROP_END_GUARD_TIME_EXTENSION,this->meta.end_guard_time_ext);
        XDEBUG_LOW_REPORT_2(0u, " end_guard_time_ext:%d , status:%d\n",this->meta.end_guard_time_ext, stat);
    }
       
#endif
    return stat;
}
/*end of adding*/

/*NA@NDS added 27/10/2008 for Foxtel CR38*/
PRVFUNC XSTATUS EVBOOK_GetEventGuardTimeExt (_in_ EVBOOK * this,
													XPROGHANDLE prog_handle _in_/*program handle*/)
{
    XDEBUG_DEFINE_FUNC(EVBOOK_GetEventGuardTimeExt)
    XSTATUS stat=XSTATUS_OK;
#ifdef XTVSER_FEATURE_EGT_EXTENSION
    XBOOL is_initialized = XFALSE;

	/*TODO: check if it is initialized and if not flag it accordingly*/
	stat = XCATALOG_IsPropInitialized(this->cat_handle,prog_handle,E_XCATALOG_PROP_END_GUARD_TIME_EXTENSION,&is_initialized);
    if(is_initialized == XTRUE)
    {
        /*Set the guard time from the series*/
	    stat = XCATALOG_GetPropNumber (this->cat_handle,prog_handle,E_XCATALOG_PROP_END_GUARD_TIME_EXTENSION,&this->meta.end_guard_time_ext);
        XDEBUG_LOW_REPORT_2(0u, " end_guard_time_ext:%d , status:%d\n",this->meta.end_guard_time_ext, stat);  
    }
#endif
    return stat;
}
/*end of adding*/
/*===========================================================================*/
/*								EOF:evbook									 */
/*===========================================================================*/
