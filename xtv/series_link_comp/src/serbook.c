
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
*  File Name           :  SerBooker
*  Author              :
*  Originated          :  21/08/01  09:00:00
*
*  Description         : Series Booker- handle all series management.
*					   :
*                      : 
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 61 $$Author: Dkharito $$Date: 3/04/04 4:02p $
*
******************************************************************************/

#include "xdebug_ng.h"
#include "xvod_p.h"
#include "serbook.h"
#include "series_link_version.h"

#ifdef TYPE_TO_STRING_ON
    #include "type2str.h"
#endif /* TYPE_TO_STRING_ON */

XDEBUG_DEFINE_FILE(__FILE__, SERS)

/*default expiration for a series. This is used for current events only because:
when booking a series using a current event, its immidietlly being activated, 
so incase we book the series, and immedietlly close the box, and series is expired,
series won't be deleted because-there is no expiration for the series, 
and it is active, so it won't be deleted just because there it was never activated
NOTE:this value should be the opposite of MAX_PAST_DURATION_RANGE-
since it means for how long can we still assume series id points on the same series
*/ 
#define DEF_EXPIRATION_FROM_NOW (MAX_PAST_DURATION_RANGE*(-1)) /*was:(MILI_PER_DAY*8)*/


#define NONE_SER_ID CRID_DEF_ID

/*debug time strings size*/
#define TIME_STR_SIZE  26	/*was:36 size of time debug strings -if time is good we can set for less*/

/*setting delays in code , just to avoid watcdog task to shut the box.
watchdog doesn't allow any task to run for 3 seconds without interruptions
Aharon said we need about 50 msec , so I set 100 msec to be sure*/
#define WATCHDOG_Sleep_Duration (X_NDS_OS_Time_Tick_Per_Sec ()/10)
#define WATCHDOG_Sleep_Delay	X_NDS_OS_Time_Delay

typedef struct {
	XCATHANDLE cat_handle;			/*psc catalog handle*/
	XSTATUS fatal_error;			/*series fatal error*/
} SERIES_OBJ;

static SERIES_OBJ ser_this;


/* [SY@NDS, 30/06/05] Warnings removal */
/*****************************************************************************\
\Extern Functions
\*****************************************************************************/
/* TODO: This declaration shall be removed once these functions are exported to 
* the XTVSer/inc library */
/*****************************************************************************\
\Functions Declarations
\*****************************************************************************/
/*------------------------------------------------------
debug times of strings for past event bookings
------------------------------------------------------*/
#ifdef SERIES_CONFIG_BOOK_FROM_PAST_EVENT
#ifdef TYPE_TO_STRING_ON
PRVFUNC XSTATUS SERIES_DebugTimeStrings (XTIME current_time,XTIME max_past_time,XTIME prog_time) ;
#endif /*SERIES_CONFIG_BOOK_FROM_PAST_EVENT*/
#endif /*TYPE_TO_STRING_ON*/


/*-------------------------------------------------------------
display in which features series supports
--------------------------------------------------------------*/
PRVFUNC XSTATUS SERIES_DisplayFeatures (void);

/*-------------------------------------------------------------
if series entry exist- check if it needs to be activated
--------------------------------------------------------------*/
PRVFUNC XSTATUS SERIES_HandleExistEntry (CDBHANDLE *cdb_handle _in_,
										 XULONG ser_id _in_,
										 E_SER_TYPE ser_type _in_, 
											 XCATHANDLE cat_handle _in_ ,
											 XTIME prog_time _in_,
											 XTIME current_time _in_,
											  XBOOL *pIs_active _out_ );

/*-------------------------------------------------------------
if series entry doesn't exist-create new entry 
NOTE: prog handle can't be used since handle was released!
--------------------------------------------------------------*/
PRVFUNC XSTATUS SERIES_HandleNewEntry	(CDBHANDLE *cdb_handle,
										 XULONG ser_id _in_ ,
										E_SER_TYPE ser_type _in_, 
										XCRID_ID crid _in_,
										XCRID_TYPE crid_type _in_,
										XCATHANDLE cat_handle _in_ ,
										XTIME  prog_time _in_,
										XTIME current_time _in_,
										XBOOL is_past_event _in_,
										XBOOL *pIs_active _in_out_ ) ;

/*----------------------------------------
set properties based on the activation event
or on booking event if no activation one
-----------------------------------------*/
PRVFUNC XSTATUS SERIES_InitlizePropsBasedOnEvent  (CDBHANDLE *cdb_handle,
												   XULONG ser_id _in_ , 
												   E_SER_TYPE ser_type _in_, 
											  XCATHANDLE cat_handle _in_ ,
											  XPROGRAM_ID prog_id _in_,
											  XTIME current_time _in_,
											  XBOOL is_active _in_, 
											  XBOOL series_already_booked _in_ ,
											  XBOOL is_past_event _in_,
											  XPROGRAM_ID *pActivation_prog_id _out_) ;
/*------------------------------------------------------
can series be booked based on booking event start time
------------------------------------------------------*/
PRVFUNC XSTATUS SERIES_IsSeriesBookableByTime (XULONG ser_id _in_, 
											  E_SER_TYPE ser_type _in_, 
											  XCATHANDLE cat_handle _in_ , 
											  XPROGHANDLE prog_handle _in_,
											  XTIME current_time _in_,									
											  XBOOL *pIs_past_event _out_) ;

/*-------------------------------------------------------------
set catalog bits for booking event , based on series type
--------------------------------------------------------------*/
PRVFUNC XSTATUS SERIES_SetCatalogTypeBits	(XULONG ser_id _in_, 
											E_SER_TYPE ser_type _in_, 
											XCATHANDLE cat_handle _in_ , 
											XPROGHANDLE prog_handle _in_);

/*-------------------------------------------------------------
get default expiry time (futrue or past range)
--------------------------------------------------------------*/
PRVFUNC XSTATUS SERIES_GetDefaultExpiryTime (XTIME current_time _in_, 
											 XBOOL is_future _in_, 
											 XTIME *pDef_exp_time _out_ );
/*----------------------------------------------
Adds a new series according to its type
----------------------------------------------*/
PRVFUNC XSTATUS SERIES_AddInternal(XULONG ser_id _in_,
                                E_SER_TYPE ser_type _in_,
                                XPROGRAM_ID prog_id _in_);
/*----------------------------------------------
Changes a series
----------------------------------------------*/
PRVFUNC XSTATUS SERIES_ChangeInternal(XULONG ser_id _in_,
                                E_SER_TYPE ser_type _in_,
                                XPROGRAM_ID prog_id _in_);
/*----------------------------------------------
Deletes a series
----------------------------------------------*/
PRVFUNC XSTATUS SERIES_DeleteInternal(XULONG ser_id _in_,
                                E_SER_TYPE ser_type _in_,
                                XPROGRAM_ID prog_id _in_);

/*----------------------------------------------
return series crid res client handle
----------------------------------------------*/
PRVFUNC XSTATUS SERIES_GetFatalError (void);
/*----------------------------------------------
return series crid res client handle
----------------------------------------------*/
PRVFUNC XSTATUS SERIES_GetDBHandle (CDBHANDLE **cdb_handle);
/*---------------------------------------
get series psc handle
---------------------------------------*/
PRVFUNC XSTATUS SERIES_GetCatalogHandle (XCATHANDLE *cat_handle);
/*----------------------------------------------
activate a series if an old event has passed 
NOTE:This function must be called inside an CRIDB_WriteLock Section
----------------------------------------------*/
PRVFUNC XSTATUS SERIES_ActivateByOldEvent (CDBHANDLE *cdb_handle,
								   XCATHANDLE cat_handle,
								   XPROGHANDLE prog_handle);
/*------------------------------------------
  handle failed internally
  --------------------------------------*/
PRVFUNC XSTATUS SERIES_HandleFailedInternal (CDBHANDLE *cdb_handle _in_,
											 XCATHANDLE cat_handle _in_,
										 XPROGHANDLE prog_handle _in_,
										 XBOOL do_activation_check _in_ , /*check if series needs to be activatedt*/
										 XBOOL	*is_del _out_);
/*----------------------------------------
for next event , check if event is a next-future or current
-----------------------------------------*/
PRVFUNC XSTATUS SERIES_CheckIsEventNext (XCATHANDLE cat_handle,
										XPROGHANDLE prog_handle,
										XTIME current_time,
										XBOOL include_current,
										XBOOL *is_event_a_future_event);
/*----------------------------------------
for next event , check if event strategy is valid as a next event
-----------------------------------------*/
PRVFUNC XSTATUS SERIES_CheckIsEventValid (XCATHANDLE cat_handle,
										XPROGHANDLE prog_handle,
										XBOOL include_inactive,
			                            XBOOL *is_valid);
/*---------------------------------------------------------
for next event , check if event is a valid event (not inactive
----------------------------------------------------------*/
PRVFUNC XSTATUS SERIES_FindNextEvent (XSERIES_NUM ser_id _in_,/*series id of program*/
		                              XCATHANDLE cat_handle _in_,/*catalog handle*/
									  XTIME current_time _in_,/*current time*/
			                          XBOOL include_current _in_,/*include current events when searching*/
									  XBOOL include_inactive _in_,/*include inactive events in search*/
									  XPROGHANDLE *prog_handle_found _out_/*progrgram handle of next event */
									  );

/*----------------------------------------
take properties from event and set them to series
-----------------------------------------*/
PRVFUNC XSTATUS SERIES_SetSeriesBitsBasedOnEvent (XCATHANDLE cat_handle _in_,/*catalog handle*/
													XPROGHANDLE prog_handle _in_,/*program handle*/
													CDBHANDLE *cdb_handle_in_,	/*db handle*/
													XBOOL is_active _in_ /*is series needs to be active*/
													);
/*---------------------------------------------------------------
Series  Delete failed -delete failed events 
This function use few loops,
since we don't want to lock the psc for along time.
First loop stores handles for all programs which needs to be processed
Second loop process handles. 
First loop should be quick, and therefore locked.
Second loop lock each iteration
-------------------------------------------------------------*/
PRVFUNC XSTATUS SERIES_DeleteFailed (XCATHANDLE cat_handle);
/*---------------------------------------------------------------
Series  Schema Change - Handles CRID DB when its schema has changed
-------------------------------------------------------------*/
PRVFUNC XSTATUS SERIES_SchemaChange (XULONG old_version);
/*---------------------------------------------------------------
 Initialize uninitiated record's properties in criddb that were 
   inherited from previous versions
-------------------------------------------------------------*/
PRVFUNC XSTATUS SERIES_InitUninitiatedProps(void);
/*---------------------------------------------------------------
   Initialize new properties that were added for HPF 
-------------------------------------------------------------*/
PRVFUNC XSTATUS SERIES_SetHPFProps(CDBHANDLE  *cdb_handle);

/*NA@NDS added 27/10/2008 for Foxtel CR38*/
PRVFUNC XSTATUS SERIES_SetSeriesGuardTimeExtFromEvent (XCATHANDLE cat_handle _in_,/*catalog handle*/
													XPROGHANDLE prog_handle _in_,/*program handle*/
													CDBHANDLE *cdb_handle _in_	/*db handle*/);
/*End of adding*/
/*----------------------------------------------
return series crid res client handle
----------------------------------------------*/
XSTATUS SERIES_GetFatalError (void){
  XDEBUG_DEFINE_FUNC(GetFatalError)

	if (ser_this.fatal_error !=XSTATUS_OK){
		XDEBUG_ERROR_1(0u, "0x%x\n",ser_this.fatal_error);
	}
	return (ser_this.fatal_error);
}
/*----------------------------------------------
return series crid res client handle
----------------------------------------------*/
PRVFUNC XSTATUS SERIES_GetDBHandle (CDBHANDLE **cdb_handle){
  //XDEBUG_DEFINE_FUNC_INFO_N ("SERIES_GetDBHandle")

	XSTATUS stat=XSTATUS_OK;
	stat=SERCRIDRES_GetDBClient (cdb_handle);
	return stat;
}
/*--------------------------------------------------------------------
activate a series if an old event has passed 
NOTE:This function must be called inside an CRIDB_WriteLock Section
----------------------------------------------------------------------*/
XSTATUS SERIES_ActivateByOldEvent (CDBHANDLE *cdb_handle,
								   XCATHANDLE cat_handle,
								   XPROGHANDLE prog_handle){
	
	//XDEBUG_DEFINE_FUNC_INFO_N ("SERIES_ActivateByOldEvent")


	XSERIES_NUM ser_id;						/*series id*/
	E_SER_TYPE ser_type= (E_SER_TYPE) 0;	/*series TYPE*/
	XCRID_ID crid;							/*crid of program*/
	XCRID_TYPE crid_type=(XCRID_TYPE) 0;					/*crid of program*/
	XTIME prog_time;						/*program start time*/
	XTIME book_time;						/*booking time of series*/
	XBOOL is_active=XTRUE;					/*is series active*/
	XSTATUS stat=XSTATUS_OK;						/*function status*/

#ifdef SERIES_CONFIG_MILESTONES
	XPROGRAM_ID prog_id=XPROGRAM_ID_ILLEGAL;
#endif /*SERIES_CONFIG_MILESTONES*/

	if (stat==XSTATUS_OK)
	    stat=SERIES_GetPsc (cat_handle,prog_handle,&ser_id); /* must change this function to get the series type!!! */
	if (stat==XSTATUS_OK)
        stat=SERIES_ToCrid (ser_id,ser_type, &crid, &crid_type);
	if (stat==XSTATUS_OK){
		prog_time.milli=0;
		stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_START_TIME,(XULONG *)&(prog_time.time));
	}
	/*find crid handle*/
	if (stat==XSTATUS_OK){
		stat=SERCRIDRES_FindByID(cdb_handle,&crid);
	}
	if (stat==XSTATUS_OK){
		stat=SERIES_IsBit (cdb_handle,E_SER_BIT_ACTIVE,&is_active);
	}
	if ((stat==XSTATUS_OK)&&(is_active==XFALSE)){
		if (stat==XSTATUS_OK)
			stat=CRIDDB_GetBookingTime (cdb_handle,&book_time);
		if ((stat==XSTATUS_OK)&&
			(TDATE_Diff (prog_time,book_time)>=0)){
				stat=SERIES_SetBit (cdb_handle,E_SER_BIT_ACTIVE,XTRUE);

#ifdef SERIES_CONFIG_MILESTONES
				if (stat==XSTATUS_OK){
					XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_PROGRAM_ID,&prog_id);
				}
				MIL_LOG_2 (stat,SERIES_ACTIVATE_BY_OLD_EVENT__SER_ID_d_PROG_ID_d,
					ser_id,prog_id);
#endif /*SERIES_CONFIG_MILESTONES*/
		}
	}
	if (stat==W_CRIDDB_NO_ITEM){
		stat=XSTATUS_OK;
	}
	return stat;
}
/*---------------------------------------------------------------
Series  Delete failed -delete failed events 
This function use few loops,
since we don't want to lock the psc for along time.
First loop stores handles for all programs which needs to be processed
Second loop process handles. 
First loop should be quick, and therefore locked.
Second loop lock each iteration
-------------------------------------------------------------*/
PRVFUNC XSTATUS SERIES_DeleteFailed (XCATHANDLE cat_handle){

	XDEBUG_DEFINE_FUNC (SERIES_DeleteFailed)


	static XPROG_REF prog_list [XCATALOG_MAX_SIZE]; /*static list to store program handles*/
	CDBHANDLE *cdb_handle;					/*crid db handle*/
	XPROGHANDLE prog_handle;				/*program handle*/
	XEVENT_STATUS event_status;				/*event status of program*/
	XULONG size=0;							/*num items*/
	int i=0,num=0;							/*counters*/
	XBOOL is_del=XFALSE;					/*was program deleted*/
	XCLIENT_ID xvod_client_id;				/*xvod client id*/
	XCLIENT_ID client_id;					/*prog client id*/
	XBOOL is_series=XFALSE;					/*is program part of series*/
	XBOOL prog_handle_valid=XFALSE;			/*check ifprogram handle stillrefers to the same program*/
	XPROGRAM_ID prog_id;					/*programid of current program*/
	int prog_counter=0;						/*count program we store for the loop*/
	XSTATUS stat=XSTATUS_OK;						/*function status*/
	XSTATUS free_handle_stat=XSTATUS_OK;			/*program handle status*/
	XSTATUS cat_lock_stat=X_ERROR;			/*program handle status*/
	XSTATUS crid_lock_stat=X_ERROR;			/*criddb lock status*/
	int delay_counter=0;					/*counter to delay once in a while*/
	XULONG ticks_start;
	XULONG ticks_range;
	XULONG max_range=10;

	
	/*get crid and psc db*/
	if (stat==XSTATUS_OK){
		stat=SERIES_GetDBHandle (&cdb_handle);
	}
	
	/*get client id name*/
	if (stat==XSTATUS_OK)
	{
		stat=XCLIENT_FindByName((XUCHAR *)XVOD_PSC_CLIENT_NAME, &xvod_client_id);
	}
	XDEBUG_HIGH_REPORT_1(0u, "1-0x%x\n",stat);

	/*lock catalog - before first loop*/
	if (stat==XSTATUS_OK){
		cat_lock_stat=XCATALOG_Lock (cat_handle);
	}
	if ((cat_lock_stat !=XSTATUS_OK)&&(stat==XSTATUS_OK)){
		stat=cat_lock_stat;
	}
	/*initilize loop*/
	if (stat==XSTATUS_OK){
		stat=XCATALOG_GetNumItems (cat_handle,&size);
	}
	/*First loop-for all events in psc, 
	if they belong to a series, 
	and are failed with no meta-data, 
	store thier handles*/
	if (stat==XSTATUS_OK){
		num=(int) size;
		for (i=0;i<num;i++){
			/*get catalog item*/
			if (stat==XSTATUS_OK){
				stat=XCATALOG_GetItem (cat_handle,&prog_handle,i);
			}
			/*get client*/
			if (stat==XSTATUS_OK){
				stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_BOOKING_CLIENT_ID,(XULONG *)&client_id);
			}
			/*if event belongs to series client*/
			if ((stat==XSTATUS_OK)&&
				(client_id==xvod_client_id)){
				/*get event status*/
				if (stat==XSTATUS_OK){
					stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_EVENT_STATUS,(XULONG *)&event_status);
				}
				/*is flaged as series */
				if (stat==XSTATUS_OK){
					stat=XCATALOG_GetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_SERIES,&is_series);
				}
				/*we store all series failed programs*/
				if ((stat==XSTATUS_OK)&&
					(is_series==XTRUE)&&
					(event_status==E_XEVENT_STAT_FAILED_RECORDING)){
					stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_PROGRAM_ID,&prog_id);

						if (stat==XSTATUS_OK){
							prog_list [prog_counter].prog_handle=prog_handle;
							prog_list [prog_counter].prog_id=prog_id;
							prog_counter++;
						}
					}/*is event failed*/
			}/*is event belongs to xvod client*/
		}/*end of for loop 1*/
	}/*if status*/

	/*unlock catalog-after loop*/
	if (cat_lock_stat==XSTATUS_OK){
		cat_lock_stat=XCATALOG_Unlock (cat_handle);
	}
	if ((cat_lock_stat !=XSTATUS_OK)&&(stat==XSTATUS_OK)){
		stat=cat_lock_stat;
	}

	XDEBUG_HIGH_REPORT_1(0u, "2-0x%x\n",stat);

	/*Second loop - for all handles, if handle validate 
	(i.e. prog handle id is the same as listed), call handle failed.
	note:even if stat is wrong , handle must be released*/
	if (stat==XSTATUS_OK){
		for (i=0;i<prog_counter;i++){
			prog_handle_valid=XFALSE;
			is_del=XFALSE;
			stat=XSTATUS_OK;	
			/*lock criddb-always before psc*/
			if (stat==XSTATUS_OK){
				crid_lock_stat=CRIDDB_WriteLock (cdb_handle);
			}
			if ((crid_lock_stat !=XSTATUS_OK)&&(stat==XSTATUS_OK)){
				stat=crid_lock_stat;
			}
			/*lock catalog-inside second loop*/
			if (stat==XSTATUS_OK){
				cat_lock_stat=XCATALOG_Lock (cat_handle);
			}
			if ((cat_lock_stat !=XSTATUS_OK)&&(stat==XSTATUS_OK)){
				stat=cat_lock_stat;
			}
			/*compute length of action inside lock*/
			ticks_start=X_NDS_OS_Get_Time_In_Ticks ();
			/*get program id, to check handle validation*/
			if (stat==XSTATUS_OK){
				stat=XCATALOG_GetPropNumber (cat_handle,prog_list [i].prog_handle, E_XCATALOG_PROP_PROGRAM_ID,&prog_id);
			}
			/*check if program id of handle is same as the one stored*/ 
			if (stat==XSTATUS_OK){
				if (prog_list[i].prog_id==prog_id){
					prog_handle_valid=XTRUE;
				}
			}
			/*if program handle is valid , process it*/
			if ((stat==XSTATUS_OK)&&(prog_handle_valid==XTRUE)){
                stat = SERIES_HandleFailedInternal (cdb_handle,cat_handle,prog_list [i].prog_handle,XFALSE,&is_del);
			}
			if ((stat !=XSTATUS_OK)||(prog_handle_valid !=XTRUE)) {
				XDEBUG_ERROR_3(0u, "!!!!!prog was wrong or stat was bad-prog:%d:%d,0x%x\n",
					prog_id,prog_handle_valid,stat);
			}
			/*free program handle-no matter what is the status*/
			free_handle_stat=XCATALOG_FreeProgramHandle (cat_handle,prog_list [i].prog_handle);
			if ((free_handle_stat !=XSTATUS_OK)&&(stat==XSTATUS_OK)){
					stat=free_handle_stat;
			}	
			/*compute length of action inside lock*/
			ticks_range=(X_NDS_OS_Get_Time_In_Ticks ())-ticks_start;
			/*unlock catalog-insdie second loop*/
			if (cat_lock_stat==XSTATUS_OK){
				cat_lock_stat=XCATALOG_Unlock (cat_handle);
			}
			if ((cat_lock_stat !=XSTATUS_OK)&&(stat==XSTATUS_OK)){
				stat=cat_lock_stat;
			}
			/*criddb unlock always after psc unlock*/
			if (crid_lock_stat==XSTATUS_OK){
				crid_lock_stat=CRIDDB_WriteUnlock (cdb_handle);
			}
			if ((crid_lock_stat !=XSTATUS_OK)&&(stat==XSTATUS_OK)){
				stat=crid_lock_stat;
			}
			/*set max range*/
			if (ticks_range>max_range){
				max_range=ticks_range;
			}
			delay_counter++;
			/*add some sleep to avoid watch dog problems*/
			if (((is_del==XTRUE)||(delay_counter==10))){
				WATCHDOG_Sleep_Delay (WATCHDOG_Sleep_Duration);
				delay_counter=0;
			}
			if (stat !=XSTATUS_OK){
				XDEBUG_ERROR_2(0u, "prog:%d,err:0x%x\n",prog_id,stat);
				stat=XSTATUS_OK;
			}
		}/*end of second loop*/
	}
	
	XDEBUG_HIGH_REPORT_2(0u, "max=%d mili,0x%x\n",max_range*10,stat);

	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SERIES_SetHPFProps(CDBHANDLE  *cdb_handle)
/*!<
  \Description: set hpf properties
  \Parameters: 
	\cdb_handle-series db handle
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	//XDEBUG_DEFINE_FUNC_INFO_N ("SERIES_SetHPFProps")

	XSTATUS     stat = XSTATUS_OK;      /*function status*/
	XUSHORT     parent_channel_key = 0;

	if (stat == XSTATUS_OK)
	{
		stat = SERIES_SetSeriesType(cdb_handle, E_SER_TYPE_REGULAR);
	}
	if (stat == XSTATUS_OK)
	{
		stat = SERIES_SetBit(cdb_handle,E_SER_BIT_PARENT_EVENT_VALID, XFALSE);
	}
	if (stat == XSTATUS_OK)
	{
		stat = CRIDDB_SetParentChannelKey (cdb_handle,&parent_channel_key);
	}
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SERIES_SchemaChange (XULONG old_version)
/*!<
  \Description: change schema from old version to new
  \Parameters: 
      \- old_version : old version number
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	//XDEBUG_DEFINE_FUNC_INFO_N ("SERIES_SchemaChange")

    XSTATUS     stat = XSTATUS_OK;                      /*function status*/
	CDBHANDLE   *cdb_handle;					/*crid db handle*/
	XSTATUS     crid_lock_stat=X_ERROR;			/*criddb lock status*/
	XULONG      i;

    /*get crid db*/
    if (stat == XSTATUS_OK){
        stat = SERIES_GetDBHandle (&cdb_handle);
	}
    /* lock crid db */
    if (stat == XSTATUS_OK){
        crid_lock_stat = CRIDDB_WriteLock (cdb_handle);
    }
    if ((crid_lock_stat !=XSTATUS_OK)&&(stat==XSTATUS_OK)){
        stat = crid_lock_stat;
    }

    /* go through all schemas and update the CRID DB accordingly */
    for ( i = old_version ; i < CRIDDB_SCHEMA ; ++i)
    {
        switch (i)
        {
            case 1:
                /* Go through all events and set series type to regular, parent_event_valid to false 
				   and parent_channel_key to zero */
                if (stat == XSTATUS_OK)
				{
                    stat=CRIDDB_First (cdb_handle);
				}
                while (stat == XSTATUS_OK)
                {
					/* initialize new properties that were added for HPF */
					stat = SERIES_SetHPFProps(cdb_handle);
                    /*get next in loop*/
                    if (stat == XSTATUS_OK)
					{
                        stat=CRIDDB_Next (cdb_handle);
                    }
                }
                break;
            default:
                /* in all other schema changes there is nothing to do */
                break;
        }
    }
	if (stat==W_CRIDDB_NO_ITEM){
		stat=XSTATUS_OK;
	}
    /* unlock crid db */
    if (crid_lock_stat == XSTATUS_OK){
        crid_lock_stat = CRIDDB_WriteUnlock (cdb_handle);
    }
	return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SERIES_InitUninitiatedProps(void) 
/*!<
  \Description: 
  \Parameters: 
      \- void : 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(SERIES_InitUninitiatedProps)

	XSTATUS     stat		   = XSTATUS_OK;           /*function status*/
	XSTATUS     crid_lock_stat = X_ERROR;	   	 /*criddb lock status*/
	XBOOL		is_set		   = XFALSE;		 /*indicator for an uninitiated property*/
	CDBHANDLE   *cdb_handle;					 /*crid db handle*/
	XCRID_ID    crid;							 /*crid*/

	/*get crid db*/
	if (stat == XSTATUS_OK)
	{
		stat = SERIES_GetDBHandle (&cdb_handle);
	}
	/* lock crid db */
	if (stat == XSTATUS_OK)
	{
		crid_lock_stat = CRIDDB_WriteLock (cdb_handle);
	}
	if ( (crid_lock_stat != XSTATUS_OK) && (stat == XSTATUS_OK) )
	{
		stat = crid_lock_stat;
	}
	/* Go through all event in the db and for each inherited event, from previous versions,
	   that contains uninitiated properties - initialize its new properties. */
	if (stat == XSTATUS_OK)
	{
		stat = CRIDDB_First (cdb_handle);
	}
	while (stat == XSTATUS_OK)
	{
		stat = CRIDDB_IsParentChannelKeySet (cdb_handle, &is_set);
		/*Initialize new properties that were added for HPF */
		if ( (stat == XSTATUS_OK) && (!is_set) )
		{
			stat = SERIES_SetHPFProps(cdb_handle);
			if (stat == XSTATUS_OK)
			{		
				stat = SERIES_GetSeriesID (cdb_handle,&crid);
				XDEBUG_HIGH_REPORT_1(0u, "Uninitiated properties for event: [%5s] \n", crid.buf);
			}
		}
		/* get next in loop */
		if (stat == XSTATUS_OK)
		{
			stat=CRIDDB_Next (cdb_handle);
		}
	}
	if (stat==W_CRIDDB_NO_ITEM)
	{
		stat = XSTATUS_OK;
	}
	/* unlock crid db */
	if (crid_lock_stat == XSTATUS_OK)
	{
		crid_lock_stat = CRIDDB_WriteUnlock (cdb_handle);
	}
	return stat;
}
/*----------------------------------------
This function is called by the FindNext function.
since sometimes we want a future event, 
and sometimes we want a current or future event,
we give this function a boolean:
if include_current is true, 
	we return true if program is current or future 
if include_current is false, 
	we return true if program is future 
comment:we can replace it by using EVENT functions from psc,
if they aren't static
-----------------------------------------*/
PRVFUNC XSTATUS SERIES_CheckIsEventNext (XCATHANDLE cat_handle,
										XPROGHANDLE prog_handle,
										XTIME current_time,
										XBOOL include_current,
										XBOOL *is_event_a_future_event){
	
	//XDEBUG_DEFINE_FUNC_INFO_N("SERIES_CheckIsEventNext");


	XTIME prog_time;										/*prog time*/
	XDURATION prog_duration=0;								/*prog duration in mili seconds*/
	XTIME prog_end_time;										/*prog end time=prog_time+duration*/	
	XSTATUS stat=XSTATUS_OK;

	*is_event_a_future_event=XFALSE;
	/*get program time*/
	if (stat==XSTATUS_OK){
		prog_time.milli=0;
		stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_START_TIME,&(prog_time.time));
	}
	/*if include current, check if current time <prog_time+duration,
	else check if current_time<prog_time
	*/
	if (include_current==XTRUE){/*check current and future events*/
		if (stat==XSTATUS_OK){
			stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_DURATION,(XULONG *)&prog_duration);
		}
		if (stat==XSTATUS_OK){
			prog_end_time=TDATE_Add (prog_time,prog_duration);
		}
		if ((stat==XSTATUS_OK)&&(TDATE_Diff (current_time,prog_end_time)<0)){
			*is_event_a_future_event=XTRUE;
		}
	}
	else {/*check only future events*/
		if ((stat==XSTATUS_OK)&&(TDATE_Diff (current_time,prog_time)<0)){
			*is_event_a_future_event=XTRUE;
		}
	}
	return stat;
}
/*---------------------------------------------------------
for next event , we should decide do we include inactive events or not.
if we don't want to include inactive event, and event is inactive,
return false. 
else -return true.

----------------------------------------------------------*/
PRVFUNC XSTATUS SERIES_CheckIsEventValid (XCATHANDLE cat_handle,
										XPROGHANDLE prog_handle,
										XBOOL include_inactive,
										XBOOL *event_is_valid_as_a_next_event){
/*if we include inactive events too, don't check strategy,
						else check if not inactive
						*/
	//XDEBUG_DEFINE_FUNC_INFO_N("SERIES_CheckIsEventIsValid");

	XSTATUS stat=XSTATUS_OK;

	*event_is_valid_as_a_next_event=XTRUE;
	if (include_inactive==XFALSE){
		if (SERIES_IsInactiveEvent (cat_handle,prog_handle)==XTRUE){
			*event_is_valid_as_a_next_event=XFALSE;
		}
	}
	return stat;
}	
/*--------------------------------------
Find next series event
---------------------------------------*/
PRVFUNC XSTATUS SERIES_FindNextEvent (XSERIES_NUM ser_id _in_,/*series id of program*/
		                              XCATHANDLE cat_handle _in_,/*catalog handle*/
									  XTIME current_time _in_,/*current time*/
			                          XBOOL include_current _in_,/*include current events when searching*/
									  XBOOL include_inactive _in_,/*include inactive events in search*/
									  XPROGHANDLE *prog_handle_found _out_/*progrgram handle of next event */
									){

	XDEBUG_DEFINE_FUNC(SERIES_FindNextEvent)

	XULONG size;											/*num of events in the PSC*/
	int i,num;												/*loopcounter*/
	XSERIES_NUM prog_ser_id;								/*program series id*/
	XPROGHANDLE prog_handle;								/*program handle*/
	XBOOL is_remind=XFALSE;									/*is already booked event a reminder*/
	XBOOL is_record=XFALSE;									/*is already booked event a recording*/
	XBOOL is_exist=XFALSE;									/*is program exist*/
	XBOOL is_series=XFALSE;									/*is program part of series*/
    XBOOL is_tracking=XFALSE;                                 /*is program part of tracking series*/
	XBOOL is_event_a_future_event=XFALSE;					/*is event a future (or future current)*/
	XBOOL event_is_valid_as_a_next_event=XFALSE;			/*is event valid as a next*/
	XSTATUS stat=XSTATUS_OK;										/*function status*/
	XSTATUS handle_stat=X_ERROR;							/*status of program*/
	XPROGRAM_ID prog_id=XPROGRAM_ID_ILLEGAL;

	if (stat==XSTATUS_OK){
		stat=XCATALOG_GetNumItems (cat_handle,&size);
	}
	if (stat==XSTATUS_OK){
		num=(int)size;
		for (i=0;i<num;i++){
			handle_stat=XCATALOG_GetItem (cat_handle,&prog_handle,i);
			if ((handle_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK)){
				stat=handle_stat;
			}
			if (stat==XSTATUS_OK){
				stat=XCATALOG_GetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_REMIND,&is_remind);
			}
			if (stat==XSTATUS_OK){
				stat=XCATALOG_GetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_RECORD,&is_record);
			}		
			/*is flaged as series */
			if (stat==XSTATUS_OK){
				stat=XCATALOG_GetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_SERIES,&is_series);
			}
            /*is flaged as tracking */
			if (stat==XSTATUS_OK){
                stat=XCATALOG_GetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_IS_EVENT_TRACKED,&is_tracking);
			}
			if (stat==XSTATUS_OK){
				stat=SERIES_GetPsc (cat_handle,prog_handle,&prog_ser_id);
			}
			if (stat==XSTATUS_OK){
					/*is event belongs to this series, and flg is on*/
                if ((ser_id==prog_ser_id)&& ( (is_series==XTRUE) || (is_tracking==XTRUE))) {
							/*is event a next by time*/
							stat=SERIES_CheckIsEventNext (cat_handle,
														prog_handle,
														current_time,
														include_current,
														&is_event_a_future_event);
							/*if we include inactive events too, don't check strategy,
							else check if not inactive
							*/
							if (stat==XSTATUS_OK){
								stat=SERIES_CheckIsEventValid (cat_handle,
														prog_handle,
														include_inactive,
														&event_is_valid_as_a_next_event);
							}
							/*if event in series , and is future, and strategy is valid*/
							if ((stat==XSTATUS_OK)&&
								(event_is_valid_as_a_next_event==XTRUE)
								&&(is_event_a_future_event==XTRUE)){
									stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_PROGRAM_ID,&prog_id);
									*prog_handle_found=prog_handle;
									XDEBUG_LOW_REPORT_4(0u, "id:%d,handle:%d current%d,inactive:%d\n",prog_id,prog_handle,include_current,include_inactive);
									is_exist=XTRUE;
                                    break;
					}/*if event in series , and is future, and strategy is valid*/
				}/*if ((ser_id==prog_ser_id)&&	(is_series==XTRUE)) */
			}/*stat==XSTATUS_OK*/
			if (handle_stat==XSTATUS_OK){
				handle_stat=XCATALOG_FreeProgramHandle (cat_handle,prog_handle);
			}
			if ((handle_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK)){
				stat=handle_stat;
	}
		}/*for loop*/
	}/*stat==XSTATUS_OK*/
	if ((stat==XSTATUS_OK)&&(is_exist==XFALSE)){
		stat=E_SER_NO_PROGRAM;
	}
	return stat;
}
/*----------------------------------------
take properties from event and set them to series.
Note:use event properties, only if event is an active event
-----------------------------------------*/
PRVFUNC XSTATUS SERIES_SetSeriesBitsBasedOnEvent (XCATHANDLE cat_handle _in_,/*catalog handle*/
													XPROGHANDLE prog_handle _in_,/*program handle*/
													CDBHANDLE *cdb_handle _in_,	/*db handle*/
													XBOOL is_active _in_ /*is series needs to be active*/){

	//XDEBUG_DEFINE_FUNC_INFO_N ("SERIES_SetSeriesBitsBasedOnEvent");


	XUCHAR bits [CRIDDB_PRIV_RAM_SIZE]; /*bits setted for series*/
	XBOOL is_reminder=XFALSE;			/*is reminder*/
	XBOOL is_record=XFALSE;				/*is record*/
	XBOOL is_keep=XFALSE;				/*is keep*/
    XUSHORT             parent_channel_key;
    XBOOL is_parental_lock;             /*is parental lock*/
    XBOOL               is_parent_event_valid;             /*is parental lock*/
	XBOOL is_event_inactive=XTRUE;		/*is event inactive*/
	XSTATUS stat=XSTATUS_OK;
	
	memset (bits,0,CRIDDB_PRIV_RAM_SIZE);
	if (stat==XSTATUS_OK){
		stat=XCATALOG_GetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_REMIND,&is_reminder);
	}
	if (stat==XSTATUS_OK){
		stat=XCATALOG_GetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_RECORD,&is_record);
	}
	if (stat==XSTATUS_OK){
		is_event_inactive=SERIES_IsInactiveEvent (cat_handle,prog_handle);
	}
	if (stat==XSTATUS_OK){
		stat=XCATALOG_GetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_KEEP,&is_keep);
	}

    if (stat==XSTATUS_OK){
        stat=XCATALOG_GetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_PARENTAL_LOCK,(XBOOL *)&is_parental_lock);
    }

    if (stat==XSTATUS_OK){
        stat=XCATALOG_GetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_PARENT_EVENT_VALID,(XBOOL *)&is_parent_event_valid);
    }

    if (stat==XSTATUS_OK){
        stat = XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_PARENT_CHANNEL_KEY, (XULONG *)&parent_channel_key);
    }
	/* set bits to series, only if event is an active event*/
	if ((stat==XSTATUS_OK)&&(is_event_inactive==XFALSE)){
		if (is_active !=XFALSE){
			 X_SET_BIT(bits[0],E_SER_BIT_ACTIVE);
		}
		else {
		    X_CLR_BIT(bits[0],E_SER_BIT_ACTIVE);
		}
		if (is_reminder !=XFALSE){
		    X_SET_BIT(bits[0],E_SER_BIT_REMINDER);
		}	
		else {
			X_CLR_BIT(bits[0],E_SER_BIT_REMINDER);
		}	
		if (is_record !=XFALSE){
			X_SET_BIT(bits[0],E_SER_BIT_RECORD);
		}	
		else {
			X_CLR_BIT(bits[0],E_SER_BIT_RECORD);
		}	
		if (is_keep !=XFALSE){
			X_SET_BIT(bits[0],E_SER_BIT_KEEP);
		}
		else {
		    X_CLR_BIT(bits[0],E_SER_BIT_KEEP);
		}

        if (is_parental_lock !=XFALSE){
            X_SET_BIT(bits[0],E_SER_BIT_PARENTAL_LOCK);
        }
        else {
            X_CLR_BIT(bits[0],E_SER_BIT_PARENTAL_LOCK);
        }

        if (is_parent_event_valid != XFALSE){
            X_SET_BIT(bits[0],E_SER_BIT_PARENT_EVENT_VALID);
		}
        else {
            X_CLR_BIT(bits[0],E_SER_BIT_PARENT_EVENT_VALID);
        }

        stat = CRIDDB_SetPrivDataRam (cdb_handle,bits);
        if (stat == XSTATUS_OK)
        {
            stat = CRIDDB_SetParentChannelKey (cdb_handle, &parent_channel_key);
        }
/*NA@NDS added 27/10/2008 for Foxtel CR38*/
        /*Set the guard time extension in the series as in the current event*/
        if (stat == XSTATUS_OK)
        {
            stat = SERIES_SetSeriesGuardTimeExtFromEvent(cat_handle, prog_handle, cdb_handle);
        }
/*end of adding*/

	}/*end of if ((stat==XSTATUS_OK)&&(is_event_inactive==XFALSE))*/

#ifdef SERIES_CONFIG_CQ123416
	/*MF@NDS , added 15/04/2007 , cq 123416
	if event is inactive , only set the series activation*/
	else if ((stat==XSTATUS_OK)&&(is_event_inactive==XTRUE)){
		stat = CRIDDB_GetPrivDataRam (cdb_handle,bits);
		XDEBUG_LOW_REPORT_3(0u, "before:bits[0]=0x%x,bits[1]=0x%x,stat\n",bits[0],bits[1],stat);
		if (stat==XSTATUS_OK){
			if (is_active !=XFALSE){
				 X_SET_BIT(bits[0],E_SER_BIT_ACTIVE);
			}
			else {
			    X_CLR_BIT(bits[0],E_SER_BIT_ACTIVE);
			}
		}
		XDEBUG_LOW_REPORT_3(0u, "after:bits[0]=0x%x,bits[1]=0x%x,stat\n",bits[0],bits[1],stat);
		if (stat==XSTATUS_OK){
			stat = CRIDDB_SetPrivDataRam (cdb_handle,bits);
		}
	}/*end of else if ((stat==XSTATUS_OK)&&(is_event_inactive==XTRUE))*/
#endif
	return stat;
}
/*NA@NDS added 27/10/2008 for Foxtel CR38*/
PRVFUNC XSTATUS SERIES_SetSeriesGuardTimeExtFromEvent (XCATHANDLE cat_handle _in_,/*catalog handle*/
													XPROGHANDLE prog_handle _in_,/*program handle*/
													CDBHANDLE *cdb_handle _in_	/*db handle*/)
{
    XDEBUG_DEFINE_FUNC(SERIES_SetSeriesGuardTimeExtFromEvent)
    XSTATUS stat=XSTATUS_OK;
#ifdef XTVSER_FEATURE_EGT_EXTENSION
    XULONG end_guard_time_ext=0;
    XBOOL is_initialized = XFALSE;
	
 
    /*if the guard time extension is relevant*/
    if (stat==XSTATUS_OK)
    {
    /*TODO: check if it is initialized and if not return*/
        stat = XCATALOG_IsPropInitialized(cat_handle,prog_handle,E_XCATALOG_PROP_END_GUARD_TIME_EXTENSION,&is_initialized);
        if(is_initialized == XTRUE)
        {
		    stat = XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_END_GUARD_TIME_EXTENSION,&end_guard_time_ext);
            if (stat == XSTATUS_OK)
            {
		        stat = SERIES_SetSeriesEndGuardTimeExt (cdb_handle, end_guard_time_ext);
                XDEBUG_LOW_REPORT_3(0u, "prog_handle:0x%x end_guard_time_ext:%d , status:%d\n",prog_handle,end_guard_time_ext, stat);
            }
        }
    }
#endif
    return stat;
}

PKGFUNC XSTATUS SERIES_SetSeriesEndGuardTimeExt (CDBHANDLE *cdb_handle _in_,	/*db handle*/
                                              XULONG end_guard_time_ext _in_)
{
    XDEBUG_DEFINE_FUNC(SERIES_SetSeriesEndGuardTimeExt)
    XSTATUS stat=XSTATUS_OK;
#ifdef XTVSER_FEATURE_EGT_EXTENSION
 
    /*TODO: check if it is initialized and if not don't set property*/
    if(end_guard_time_ext != UNINITIALIZE_GUARD_TIME_EXT)
    {
        /*Set the guard time in CRIDDB*/
        stat = CRIDDB_SetEndGuardTimeExtension (cdb_handle, &end_guard_time_ext);
        XDEBUG_LOW_REPORT_2(0u, " end_guard_time_ext:%d , status:%d\n",end_guard_time_ext, stat);
    }
     
#endif
    return stat;
}

PKGFUNC XSTATUS SERIES_GetSeriesEndGuardTimeExt (CDBHANDLE *cdb_handle _in_,	/*db handle*/
                                              XULONG *end_guard_time_ext _out_)
{
    XDEBUG_DEFINE_FUNC(SERIES_GetSeriesEndGuardTimeExt)
    XSTATUS stat=XSTATUS_OK;
#ifdef XTVSER_FEATURE_EGT_EXTENSION
    XBOOL is_initialized = XFALSE;
    
    /*Set the guard time in CRIDDB*/
    stat = CRIDDB_IsEndGuardTimeExtensionSet(cdb_handle ,&is_initialized);
    if(is_initialized == XTRUE)
    {
        stat = CRIDDB_GetEndGuardTimeExtension (cdb_handle, end_guard_time_ext);
        XDEBUG_LOW_REPORT_2(0u, " end_guard_time_ext:%d , status:%d\n", *end_guard_time_ext, stat);
    }
     
#endif
    return stat;
}
/*end of adding*/

/*------------------------------
get Series id
-------------------------------*/
XSTATUS SERIES_GetSeriesID (CDBHANDLE *cdb_handle _in_,
							XCRID_ID *ser_id){

	//XDEBUG_DEFINE_FUNC_INFO_N ("SERIES_GetSeriesID");

	XSTATUS stat=XSTATUS_OK;

	stat=CRIDDB_GetCridID (cdb_handle,ser_id);
	return stat;
}

/*------------------------------
get Series type
-------------------------------*/
XSTATUS SERIES_GetSeriesType (CDBHANDLE *cdb_handle _in_,
                            E_SER_TYPE *ser_type){

	//XDEBUG_DEFINE_FUNC_INFO_N ("SERIES_SetBit");
	XSTATUS stat=XSTATUS_OK;
    XCRID_TYPE  crid_type=(XCRID_TYPE) 0;
    XCRID_ID    crid;
    XSERIES_NUM series;

	xstrcpy ((char *)crid.buf,"");
    stat = CRIDDB_GetCridType (cdb_handle, &crid_type);
    if ( stat == XSTATUS_OK)
    {
        stat = SERIES_FromCrid (crid, crid_type, &series, ser_type);
    }
	return stat;
}

/*------------------------------
set Series type
-------------------------------*/
XSTATUS SERIES_SetSeriesType (CDBHANDLE *cdb_handle _in_,
                            E_SER_TYPE ser_type){

   	//XDEBUG_DEFINE_FUNC_INFO_N ("SERIES_SetBit");
	XSTATUS     stat = XSTATUS_OK;
    XCRID_TYPE  crid_type=(XCRID_TYPE) 0;
    XCRID_ID    crid;

    stat = SERIES_ToCrid (0, ser_type, &crid, &crid_type);
    if ( stat == XSTATUS_OK)
    {
        stat = CRIDDB_SetCridType (cdb_handle, &crid_type);
    }
	return stat;
}
/*------------------------------
set bit in Series 
-------------------------------*/
XSTATUS SERIES_SetBit (	CDBHANDLE *cdb_handle _in_,
						E_SER_BIT bit_num _in_,
						XBOOL value  _in_){

	XDEBUG_DEFINE_FUNC(SERIES_SetBit)

	XSTATUS stat=XSTATUS_OK;
#ifdef SERIES_CONFIG_SERIES_QC_TEST
	XCRID_ID ser_id; 
#endif 
	if (stat==XSTATUS_OK){
		stat=CRIDDB_SetRamPrivBit (cdb_handle,bit_num,value); 
	}
#ifdef SERIES_CONFIG_SERIES_QC_TEST
	if ((stat==XSTATUS_OK)&&(bit_num==E_SER_BIT_ACTIVE)){
		stat=SERIES_GetSeriesID (cdb_handle,&ser_id);
		if (value==XTRUE){
			XDEBUG_HIGH_REPORT_1(0u, "SER_ON:0x%8s\n",ser_id.buf);
		}
		else {
			XDEBUG_HIGH_REPORT_1(0u, "SER_OFF:0x%8s\n",ser_id.buf);
		}
	}
#endif
	return stat;
}
/*------------------------------
set bit in Series 
-------------------------------*/
XSTATUS SERIES_IsBit (	CDBHANDLE *cdb_handle _in_,
						E_SER_BIT bit_num _in_,
						XBOOL *value  _out_){

	//XDEBUG_DEFINE_FUNC_INFO_N ("SERIES_IsBit");
	XSTATUS stat=XSTATUS_OK;

	if (stat==XSTATUS_OK){
		stat=CRIDDB_GetRamPrivBit (cdb_handle,bit_num,value); 
	}
	return stat;
}
/*----------------------------------
return if strategy of an event is inactive
-------------------------------------*/
XBOOL SERIES_IsInactiveEvent (XCATHANDLE cat_handle,XPROGHANDLE prog_handle){
	
	//XDEBUG_DEFINE_FUNC_INFO_N ("SERIES_IsInactiveEvent");


	XBOOL ret=XFALSE;
	XBOOL is_remind;
	XBOOL is_record;
	XSTATUS stat=XSTATUS_OK;

	if (stat==XSTATUS_OK){
		stat=XCATALOG_GetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_REMIND,&is_remind);
	}
	if (stat==XSTATUS_OK){
		stat=XCATALOG_GetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_RECORD,&is_record);
	}
	XDEBUG_ASSERT (stat==XSTATUS_OK);

	if ( (is_remind==XFALSE) && (is_record==XFALSE) ){
		ret=XTRUE;
	}
	return ret;
}
/*-------------------------
handle event become recorded
-----------------------------*/
XSTATUS SERIES_HandleStopRecord(CDBHANDLE *cdb_handle,
								XCATHANDLE cat_handle,
										 XPROGHANDLE prog_handle,
										 XBOOL	*is_del _out_){

	XDEBUG_DEFINE_FUNC(SERIES_HandleStopRecord)
    
	XEVENT_STATUS event_status;
	XSTATUS stat=XSTATUS_OK;

	*is_del=XFALSE;
	stat=SERIES_GetFatalError ();
	if (stat==XSTATUS_OK){
		stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_EVENT_STATUS,(XULONG *)&event_status);
	}
	XDEBUG_HIGH_REPORT_1(0u, "event status:%d\n",event_status);


	/*if series isn't active and event start time is greater 
	then series book time active flag should become true*/
	if (stat==XSTATUS_OK){
		if ((event_status==E_XEVENT_STAT_RECORDED)||
			(event_status==E_XEVENT_STAT_PARTIAL_RECORDED))
		{
			stat=SERIES_ActivateByOldEvent (cdb_handle,cat_handle,prog_handle);
		}
	}
	return stat;
}
/*-------------------------
handle event become failed
-----------------------------*/
PRVFUNC XSTATUS SERIES_HandleFailedInternal (CDBHANDLE *cdb_handle,			
											 XCATHANDLE cat_handle,
										 XPROGHANDLE prog_handle,
										 XBOOL do_activation_check _in_ , /*check if series needs to be activatedt*/
										 XBOOL	*is_del _out_){
	XBOOL has_metadata=XTRUE;/*does program metadata exist*/
	XSTATUS stat=XSTATUS_OK;
	
#ifdef SERIES_CONFIG_MILESTONES
	XULONG ser_id=0;
	XPROGRAM_ID prog_id=XPROGRAM_ID_ILLEGAL;
#endif /*SERIES_CONFIG_MILESTONES*/
	
	*is_del=XFALSE;

	if (do_activation_check==XTRUE){
		stat=SERIES_ActivateByOldEvent (cdb_handle,cat_handle,prog_handle);
	}
	if (stat==XSTATUS_OK){
		stat=XCATALOG_GetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE,&has_metadata);
	}
	/*if we don't have event name or we don't have channel name*/
	if((stat==XSTATUS_OK)&& (has_metadata==XFALSE)){	

#ifdef SERIES_CONFIG_MILESTONES
	if (stat==XSTATUS_OK){
		SERIES_GetPsc (cat_handle,prog_handle,&ser_id);
	}
	if (stat==XSTATUS_OK){
		XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_PROGRAM_ID,&prog_id);
	}
	MIL_LOG_2 (stat,SERIES_DELETE_FAILED_SEARCHING_EVENT__SER_ID_d_PROG_ID_d,
			ser_id,prog_id);
#endif /*SERIES_CONFIG_MILESTONES */
		
		stat=XCATALOG_CommitDeleteItem (cat_handle,prog_handle);
		*is_del=XTRUE;
	}
	return stat;
}
/*-------------------------
handle event become failed
-----------------------------*/
XSTATUS SERIES_HandleFailed (CDBHANDLE *cdb_handle,			
							 XCATHANDLE cat_handle,
							 XPROGHANDLE prog_handle,
							 XBOOL	*is_del _out_){
	XSTATUS stat=XSTATUS_OK;
	*is_del=XFALSE;

	/*!!!!!!!!!!!!! should be generic*/
	stat=SERIES_GetFatalError ();
	if (stat==XSTATUS_OK)
	    stat=SERIES_HandleFailedInternal (cdb_handle,cat_handle,prog_handle,XTRUE,is_del);
	return stat;
}
/*-------------------------
handle event before deleting it-
if needed activate it.
-----------------------------*/
XSTATUS SERIES_HandleDeleted (XNOTIFY_PAYLOAD *payload){

    XDEBUG_DEFINE_FUNC(SERIES_HandleDeleted)

	XCATHANDLE cat_handle;				/*catalog handle*/
	XPROGHANDLE prog_handle;			/*program handle*/
	XTIME prog_time;					/*program start time*/
	XTIME current_time;					/*current time*/
	CDBHANDLE *cdb_handle;				/*crid db handle*/
	XSTATUS stat=XSTATUS_OK;					/*function status*/
	XSTATUS crid_lock_stat=X_ERROR;		/*crid db lock status*/
	XSTATUS cat_lock_stat=X_ERROR;		/*catalog lock status*/

	stat=SERIES_GetFatalError ();

	XDEBUG_LOW_REPORT_2(0u, "%d,0x%x",payload->identifier,stat);

	if (stat==XSTATUS_OK){
		stat=SERIES_GetDBHandle (&cdb_handle);
	}
	if (stat==XSTATUS_OK){
		stat=SERIES_GetCatalogHandle (&cat_handle);
	}
	if (stat==XSTATUS_OK)
		stat=TDATE_GetCurrent (&current_time);

	/*lock crid db*/
	if (stat==XSTATUS_OK)
		crid_lock_stat=CRIDDB_WriteLock (cdb_handle);
	if ((crid_lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=crid_lock_stat;

	XDEBUG_LOW_REPORT_1(0u, "lock:criddb-locked 0x%x\n",stat);

	if (stat==XSTATUS_OK)
		cat_lock_stat=XCATALOG_Lock (cat_handle);
	if ((cat_lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=cat_lock_stat;

	XDEBUG_LOW_REPORT_1(0u, "lock:catalog-locked 0x%x\n",stat);

	/*find prog*/
	if (stat==XSTATUS_OK)
		stat=XCATALOG_FindById (cat_handle,&prog_handle,payload->identifier);
	/*get program time*/
	if (stat==XSTATUS_OK){
		prog_time.milli=0;
		stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_START_TIME,(XULONG *)&prog_time.time);
	}
	/*if program belongs to series*/
	if ((stat==XSTATUS_OK)&&
		(TDATE_Diff (current_time,prog_time)>=0)){
		stat=SERIES_ActivateByOldEvent (cdb_handle,cat_handle,prog_handle);
	}


	if (cat_lock_stat==XSTATUS_OK)
		cat_lock_stat=XCATALOG_Unlock (cat_handle);
	if ((cat_lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=cat_lock_stat;

	XDEBUG_LOW_REPORT_1(0u, "lock:catalog-unlocked 0x%x\n",stat);

	/*unlock crid db*/
	if (crid_lock_stat==XSTATUS_OK)
		crid_lock_stat=CRIDDB_WriteUnlock (cdb_handle);
	if ((crid_lock_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=crid_lock_stat;

	XDEBUG_LOW_REPORT_1(0u, "lock:criddb-unlocked 0x%x\n",stat);

	return stat;

}
/*------------------------------------------------------
get default catalog handle to be used in sl
------------------------------------------------------*/
XSTATUS SERIES_GetCatalogHandle (XCATHANDLE *cat_handle){
    //XDEBUG_DEFINE_FUNC_INFO_N("SERIES_GetCatalogHandle");

	XSTATUS stat=XSTATUS_OK;
	*cat_handle=ser_this.cat_handle;
	return stat;
}
/*------------------------------------------------------
debug times of strings for past event bookings
------------------------------------------------------*/
#ifdef SERIES_CONFIG_BOOK_FROM_PAST_EVENT
#ifdef TYPE_TO_STRING_ON
PRVFUNC XSTATUS SERIES_DebugTimeStrings (XTIME current_time,XTIME max_past_time,XTIME prog_time) {
	
	XDEBUG_DEFINE_FUNC(SERIES_DebugTimeStrings)

	XSTATUS stat=XSTATUS_OK;			
	XSTATUS debug_stat=XSTATUS_OK;
	XUCHAR time_str [TIME_STR_SIZE];


	debug_stat=TYPE2STR_Xtime (current_time,time_str);
	if (debug_stat==XSTATUS_OK){
		XDEBUG_LOW_REPORT_2(0u, "current[%s][0x%x]\n",time_str,debug_stat);
	}
	else {
		XDEBUG_LOW_REPORT_1(0u, "[0x%x]\n",debug_stat);
	}
	debug_stat=TYPE2STR_Xtime (max_past_time,time_str);
	if (debug_stat==XSTATUS_OK){
		XDEBUG_LOW_REPORT_2(0u, "past[%s][0x%x]\n",time_str,debug_stat);
	}
	else {
		XDEBUG_LOW_REPORT_1(0u, "[0x%x]\n",debug_stat);
	}
	debug_stat=TYPE2STR_Xtime (prog_time,time_str);
	if (debug_stat==XSTATUS_OK){
		XDEBUG_LOW_REPORT_2(0u, "prog [%s][0x%x]\n",time_str,debug_stat);
	}
	else {
		XDEBUG_LOW_REPORT_1(0u, "[0x%x]\n",debug_stat);
	}
	return stat;
}
#endif /*TYPE_TO_STRING_ON*/
#endif /*SERIES_CONFIG_BOOK_FROM_PAST_EVENT*/

/*------------------------------------------------------
can series be booked based on booking event start time
------------------------------------------------------*/
PRVFUNC XSTATUS SERIES_IsSeriesBookableByTime (XULONG ser_id _in_, 
											  E_SER_TYPE ser_type _in_, 
											  XCATHANDLE cat_handle _in_ , 
											  XPROGHANDLE prog_handle _in_,
											  XTIME current_time _in_,									
											  XBOOL *pIs_past_event _out_) {
	
	XDEBUG_DEFINE_FUNC(SERIES_IsSeriesBookableByTime)

	XSTATUS stat=XSTATUS_OK;
	XTIME prog_time;									/*program time*/
	XDURATION prog_duration=0;							/*prog duration in mili seconds*/
	XTIME prog_end_time;								/*prog end time=prog_time+duration*/	
	XPROGRAM_ID prog_id=XPROGRAM_ID_ILLEGAL;
#ifdef SERIES_CONFIG_BOOK_FROM_PAST_EVENT
	XTIME max_past_time;								/*counter to calculate time*/	
#endif /*SERIES_CONFIG_BOOK_FROM_PAST_EVENT*/


	*pIs_past_event=XFALSE;

	/*get program time*/
	if (stat==XSTATUS_OK){
		prog_time.milli=0;
		stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_START_TIME,(XULONG *) &(prog_time.time));
	}
	/*check if event is still current/future event-if not return an error*/
	if (stat==XSTATUS_OK){
		stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_DURATION,(XULONG *)&prog_duration);
	}
	if (stat==XSTATUS_OK){
		prog_end_time=TDATE_Add (prog_time,prog_duration);
	}
	/*get program id*/
	if (stat==XSTATUS_OK){
		stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_PROGRAM_ID,(XULONG *)&prog_id);
	}

#ifndef SERIES_CONFIG_BOOK_FROM_PAST_EVENT
	if ((stat==XSTATUS_OK)&&(TDATE_Diff (current_time,prog_end_time)>0)){
		stat=E_SER_EVENT_TIME_FOR_THIS_ACTION_HAS_PASSED;
	}
#else /*SERIES_CONFIG_BOOK_FROM_PAST_EVENT*/
	if (stat==XSTATUS_OK){
        switch ( ser_type)
        {
			case E_SER_TYPE_REGULAR:
				/*if event is in past -set past flag*/
				if (TDATE_Diff (current_time,prog_end_time)>0){
					*pIs_past_event=XTRUE;
					stat=SERIES_GetDefaultExpiryTime (current_time,XFALSE,&max_past_time);
#ifdef TYPE_TO_STRING_ON
					if (stat==XSTATUS_OK){
						stat=SERIES_DebugTimeStrings (current_time,max_past_time,prog_time);
					}
#endif /*TYPE_TO_STRING_ON*/
					/*if event start time is before max past time-return an error*/
					if (TDATE_Diff (max_past_time,prog_time)>0){
						XDEBUG_LOW_REPORT_2(0u, "Series_id:0x%x can't be booked by Program_id:0x%x -beyond limit\n", ser_id, prog_id);
						stat=E_SER_EVENT_TIME_FOR_THIS_ACTION_HAS_PASSED;
					}
					else {
						XDEBUG_LOW_REPORT_2(0u, "Series_id:0x%x is booked by past Program_id:0x%x \n", ser_id, prog_id);
					}/*not too past*/

				}/*is past*/
				/*event is current future*/
				else {
					XDEBUG_LOW_REPORT_2(0u, "Series_id:0x%x is booked by current/future Program_id:0x%x \n", ser_id, prog_id);
				}
	        break;
            case E_SER_TYPE_TRACKING:
				if (TDATE_Diff (current_time,prog_end_time)>0){
					XDEBUG_LOW_REPORT_2(0u, "tracking_id:0x%x can't be booked by Program_id:0x%x -beyond limit\n", ser_id, prog_id);
					stat=E_SER_EVENT_TIME_FOR_THIS_ACTION_HAS_PASSED;
				}
			break;
			default:
				XDEBUG_ASSERT_ZERO ("IsSeriesBookableByTime:no such series type");
			break;
			
        }
	}
#endif /*SERIES_CONFIG_BOOK_FROM_PAST_EVENT*/
	return stat;
}
/*-------------------------------------------------------------
set catalog bits for booking event , based on series type
--------------------------------------------------------------*/
PRVFUNC XSTATUS SERIES_SetCatalogTypeBits (XULONG ser_id _in_, 
										   E_SER_TYPE ser_type _in_, 
											  XCATHANDLE cat_handle _in_ , 
											  XPROGHANDLE prog_handle _in_)
{
	XSTATUS stat=XSTATUS_OK;

	/*set bits in catalog based on type*/
	if (stat==XSTATUS_OK){
        switch ( ser_type)
        {
            case E_SER_TYPE_REGULAR:
				if (stat==XSTATUS_OK){
					stat=XCATALOG_SetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_LINK,XTRUE);
				}
				if (stat==XSTATUS_OK){
					stat=XCATALOG_SetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_SERIES,XTRUE);
				}
                break;
            case E_SER_TYPE_TRACKING:
				if (stat==XSTATUS_OK){
                    stat=XCATALOG_SetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_IS_EVENT_TRACKED,XTRUE);
				}
                break;
			default:
				XDEBUG_ASSERT_ZERO ("SetCatalogTypeBits:no such series type");
				break;
        }
	}
	return stat;
}
/*-------------------------------------------------------------
get default expiry time (futrue or past range)
note: since duration is long, and limited, 
we add it 4 times
--------------------------------------------------------------*/
PRVFUNC XSTATUS SERIES_GetDefaultExpiryTime (XTIME current_time _in_, 
											 XBOOL is_future _in_,
											 XTIME *pDef_exp_time _out_ ){
	XSTATUS stat=XSTATUS_OK;
	int i=0;

	*pDef_exp_time=current_time;
	for (i=0;i<MAX_PAST_DURATION_MULTIPLY;i++){
		if (is_future==XTRUE){
			*pDef_exp_time=TDATE_Add ((*pDef_exp_time),DEF_EXPIRATION_FROM_NOW);
		}
		else {
			*pDef_exp_time=TDATE_Add ((*pDef_exp_time),MAX_PAST_DURATION_RANGE);
		}
	}
	return stat;
}
/*-------------------------------------------------------------
if series entry exist- check if it needs to be activated
NOTE: prog handle can't be used since handle was released!
--------------------------------------------------------------*/
PRVFUNC XSTATUS SERIES_HandleExistEntry (CDBHANDLE *cdb_handle _in_,
										 XULONG ser_id _in_,
										 E_SER_TYPE ser_type _in_, 
											 XCATHANDLE cat_handle _in_ ,
											 XTIME prog_time _in_,
											 XTIME current_time _in_,
											  XBOOL *pIs_active _out_ ) {


	XDEBUG_DEFINE_FUNC(SERIES_HandleExistEntry)
	XSTATUS stat=XSTATUS_OK;					/*function status*/
	E_SER_TYPE  found_ser_type;			/*series type in db*/

	*pIs_active=XFALSE;
	
	/*check series type*/
	if (stat==XSTATUS_OK){
		stat = SERIES_GetSeriesType(cdb_handle, &found_ser_type);
        if ( (stat == XSTATUS_OK) && (ser_type != found_ser_type) )
        {
			XDEBUG_ASSERT(ser_type == found_ser_type);
            stat = E_SER_BAD_SER_TYPE;
        }
		/*if event is current/past*/
        if ( stat == XSTATUS_OK) {
			if (TDATE_Diff (current_time,prog_time)>=0){
				*pIs_active=XTRUE;
   				XDEBUG_LOW_REPORT_2(0u, "series [0x%x] already booked,should be active:%d\n",ser_id,(*pIs_active) );
			}
			else {
				stat=SERIES_IsBit (cdb_handle,E_SER_BIT_ACTIVE,pIs_active);
				XDEBUG_LOW_REPORT_2(0u, "series [0x%x] already booked,active:%d\n",ser_id,(*pIs_active));
			}
		}/*current / past*/
	}/*stat*/
	return stat;
}
/*-------------------------------------------------------------
if series entry doesn't exist-create new entry 
NOTE: prog handle can't be used since handle was released!
--------------------------------------------------------------*/
PRVFUNC XSTATUS SERIES_HandleNewEntry	(CDBHANDLE *cdb_handle,
										 XULONG ser_id _in_ ,
										E_SER_TYPE ser_type _in_, 
										XCRID_ID crid _in_,
										XCRID_TYPE crid_type _in_,
										XCATHANDLE cat_handle _in_ ,
										XTIME  prog_time _in_,
										XTIME current_time _in_,
										XBOOL is_past_event _in_,
										XBOOL *pIs_active _in_out_ ) {

	XDEBUG_DEFINE_FUNC(SERIES_HandleNewEntry)

	XSTATUS stat=XSTATUS_OK;
	XTIME def_exp_time;
	XUCHAR bits [CRIDDB_PRIV_RAM_SIZE]; /*bits setted for series*/
	XTIME base_time;

	/* If the series is a tracking series or the time of the activation event has passed, the series should be active */	
	if (stat==XSTATUS_OK){
		if ( (ser_type == E_SER_TYPE_TRACKING) || (TDATE_Diff (current_time,prog_time)>=0) ){
			*pIs_active=XTRUE;
			XDEBUG_LOW_REPORT_2(0u, "series [0x%x] new, should be active:%d\n",ser_id,(*pIs_active));
		}
		else {
		   *pIs_active=XFALSE;
			XDEBUG_LOW_REPORT_2(0u, "series [0x%x] new,shoud be deactive:%d\n",ser_id,(*pIs_active));
		}
	}
	/*add default  as an expiration time.*/ 
	if (stat==XSTATUS_OK){
		if (is_past_event==XTRUE){
			base_time=prog_time;
			XDEBUG_LOW_REPORT_2(0u, "series 0x%x is booked by past event-set base time by it:%d\n",ser_id,base_time.time);
		}
		else {
			base_time=current_time;
			XDEBUG_LOW_REPORT_2(0u, "series 0x%x is booked by current/future event-set base time by it:%d\n",ser_id,base_time.time);
		}
	}
	if (stat==XSTATUS_OK){
		stat=SERIES_GetDefaultExpiryTime (base_time,XTRUE,&def_exp_time);
	}
	if (stat==XSTATUS_OK){
		memset (bits,0,CRIDDB_PRIV_RAM_SIZE);
        stat=SERCRIDRES_Add(cdb_handle,&crid, &crid_type, &current_time,&def_exp_time,bits,XNULL);
	}
	return stat;
}
/*----------------------------------------
set properties based on the activation event
or on booking event if no activation one
-----------------------------------------*/
PRVFUNC XSTATUS SERIES_InitlizePropsBasedOnEvent  (CDBHANDLE *cdb_handle,
												   XULONG ser_id _in_ , 
												   E_SER_TYPE ser_type _in_, 
											  XCATHANDLE cat_handle _in_ ,
											  XPROGRAM_ID prog_id _in_,
											  XTIME current_time _in_,
											  XBOOL is_active _in_, 
											  XBOOL series_already_booked _in_ ,
											  XBOOL is_past_event _in_,
											  XPROGRAM_ID *pActivation_prog_id _out_) {
	  
	XDEBUG_DEFINE_FUNC(SERIES_InitlizePropsBasedOnEvent)

	XSTATUS stat=XSTATUS_OK;
	XSTATUS prog_handle_stat=X_ERROR;
	XPROGHANDLE prog_handle ;

#ifdef SERIES_CONFIG_BOOK_FROM_PAST_EVENT
	XBOOL is_inactive=XFALSE;
#endif /*SERIES_CONFIG_BOOK_FROM_PAST_EVENT*/

	*pActivation_prog_id=XPROGRAM_ID_ILLEGAL;

#ifndef SERIES_CONFIG_BOOK_FROM_PAST_EVENT
		if (stat==XSTATUS_OK){
		    prog_handle_stat = SERIES_FindNextEvent (ser_id,
													cat_handle,
													current_time,
													XTRUE,/*include current*/
													XTRUE,/*include inactive events*/
													&prog_handle);
		}
		if ((prog_handle_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK)){
			stat=prog_handle_stat;
		}
		XDEBUG_LOW_REPORT_2(0u, "next prog handle:%d,0x%x\n",prog_handle,stat);
		/*set series bits based on event strategy*/
		if (stat==XSTATUS_OK){
		    stat = SERIES_SetSeriesBitsBasedOnEvent (cat_handle,prog_handle,cdb_handle,is_active);
		}
		if (stat==XSTATUS_OK){
			stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_PROGRAM_ID,pActivation_prog_id);
		}
		/*free handle*/
		if (prog_handle_stat==XSTATUS_OK){
			prog_handle_stat=XCATALOG_FreeProgramHandle (cat_handle,prog_handle);
		}
		if ((prog_handle_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK)){
			stat=prog_handle_stat;
		}

#else /*SERIES_CONFIG_BOOK_FROM_PAST_EVENT*/

	/*if series is booked using a past event -we may have no activation event
	In this case -if this is the first booking of series -we take the properties from this event.
	Otherwise , we do nothing
	NOTE:series can be booked by past event only if not tracking*/
	if ((stat==XSTATUS_OK)&&(series_already_booked==XTRUE) && (is_past_event==XTRUE)){
			stat=SERIES_SetBit (cdb_handle,E_SER_BIT_ACTIVE,XTRUE);
			XDEBUG_LOW_REPORT_2(0u, "series 0x%x was booked,re booking by past event only activate it,is_active:%d\n",ser_id,is_active);
	}
	/*booking was made from a future event,or its a first booking of series*/
	else if (stat==XSTATUS_OK) {
		/*set the properties (rec,reminder,keep) based on next program- include current ,ignore inactive*/
		if (stat==XSTATUS_OK){
		    prog_handle_stat = SERIES_FindNextEvent (ser_id,
													cat_handle,
													current_time,
													XTRUE,/*include current*/
													XTRUE,/*include inactive events*/
													&prog_handle);
		}
		/*!!!!!!!!!!!debug!!!!!!!!!!*/
		/*the state below can happen if there is still a current event for series*/
		if ((prog_handle_stat ==XSTATUS_OK)&&(is_past_event==XTRUE)){
			XDEBUG_LOW_REPORT_1(0u, "!!!!!!found activation event,when doing first booking from past:%d-can happen if current exist\n",prog_handle);
		}
		else if ((prog_handle_stat !=XSTATUS_OK)&&(is_past_event==XFALSE)){
			XDEBUG_ERROR_1(0u, "didn't found activation event,when doing booking from current/future id:%d\n",prog_id);
			XDEBUG_ASSERT_ZERO ("didn't found activation event,when doing booking from future");
		}
		/*!!!!!!!!!!!debug!!!!!!!!!!!*/

		/*if booking is made by past event we may have no future activation item*/
		if ((prog_handle_stat==E_SER_NO_PROGRAM)&&(is_past_event==XTRUE)){
			prog_handle_stat =XCATALOG_FindById (cat_handle,&prog_handle,prog_id);
		}
		/*MF@NDS added 9/8/2007 cq cq138888 & cq138728 incase there is a ghost event as activation event*/
		else if ((prog_handle_stat==X_OK)&&(series_already_booked==XFALSE)){
			is_inactive=SERIES_IsInactiveEvent (cat_handle,prog_handle);
			if (is_inactive==XTRUE){
				XDEBUG_LOW_REPORT_2(0u, "!!!!! new series activation event was ghost:%d-use event with which series is booked-id:%d\n",prog_handle,prog_id);
				prog_handle_stat =XCATALOG_FindById (cat_handle,&prog_handle,prog_id);
				XDEBUG_LOW_REPORT_2(0u, "!!!!! new  handle is:%d-use event with which series is booked-id:%d\n",prog_handle,prog_id);
			}
		}
		/*end MF@NDS added 9/8/2007 cq cq138888 & cq138728 incase there is a ghost event as activation event*/

		if ((prog_handle_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK)){
			stat=prog_handle_stat;
		}
		/*set series bits based on event strategy*/
		if (stat==XSTATUS_OK){
		    stat = SERIES_SetSeriesBitsBasedOnEvent (cat_handle,prog_handle,cdb_handle,is_active);
		}
		if (stat==XSTATUS_OK){
			stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_PROGRAM_ID,pActivation_prog_id);
		}
		/*free handle*/
		if (prog_handle_stat==XSTATUS_OK){
			prog_handle_stat=XCATALOG_FreeProgramHandle (cat_handle,prog_handle);
		}
		if ((prog_handle_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK)){
			stat=prog_handle_stat;
		}
	}/*check_properties*/
#endif /*SERIES_CONFIG_BOOK_FROM_PAST_EVENT*/
	return stat;
}
/*------------------------------------------------*/

		/* check if series is exist in db
	if series was booked before{
		if event is current-
			set series active
		else 
			take the current value of active bit
		}
	else if series wasn't booked yet:{
		if event is current, 
			set series active, 
		else 
			set series to be not active
		set expiration to be DEF_EXPIRATYION_FROM_NOW
		and book a new entry in crid db
	}*/
/*------------------------------------------------*/

PRVFUNC XSTATUS SERIES_AddInternal(XULONG ser_id _in_, E_SER_TYPE ser_type _in_, XPROGRAM_ID prog_id _in_)
{
    XDEBUG_DEFINE_FUNC(SERIES_AddInternal)

	XSTATUS stat=XSTATUS_OK;					/*stat*/
	XSTATUS crid_lock_stat=X_ERROR;		/*lock stat-db*/
	XSTATUS psc_lock_stat=X_ERROR;		/*lock stat-db*/
	XCRID_ID crid;						/*crid*/
    XCRID_TYPE crid_type=(XCRID_TYPE) 0;               /*crid_type*/
	CDBHANDLE *cdb_handle;				/*db handle*/
	XCATHANDLE cat_handle;				/*catalog_handle*/
	XPROGHANDLE prog_handle;			/*program handle*/
	XTIME current_time;					/*current time*/
	XTIME prog_time;					/*program time*/
	XCLIENT_ID client_id;					/*client id of program*/
	XBOOL is_active=XFALSE;				/*should series be activated*/
	XUCHAR bits [CRIDDB_PRIV_RAM_SIZE]; /*bits setted for series*/
	XSTATUS prog_handle_stat=X_ERROR;	/*prog handle stat*/
	XBOOL is_past_event=XFALSE;			/*is series booked using a past event*/
	XBOOL series_already_booked=XFALSE; /*was series already booked*/
	XPROGRAM_ID act_prog_id=XPROGRAM_ID_ILLEGAL;	/*activation program id*/
	XBOOL is_reminder=XFALSE;			/*is series set to record*/	
	XBOOL is_record=XFALSE;				/*is series set to reminder*/

#ifdef SERIES_CONFIG_MILESTONES
	XBOOL is_keep=XFALSE;
	XBOOL is_plock=XFALSE;
	XBOOL is_parent=XFALSE;
	XUSHORT parent_channel_key=0;
#endif /*SERIES_CONFIG_MILESTONES*/

    XDEBUG_LOW_REPORT_2(0u, "Series_id:0x%x Program_id:0x%x \n", ser_id, prog_id);
	stat=SERIES_GetFatalError ();
	if (stat==XSTATUS_OK){
		memset (bits,0,CRIDDB_PRIV_RAM_SIZE);
	}
	/*get crid and psc db*/
	if (stat==XSTATUS_OK){
		stat=SERIES_GetDBHandle (&cdb_handle);
	}
	if (stat==XSTATUS_OK){
		stat=SERIES_GetCatalogHandle (&cat_handle);
	}
	/*get current time*/
	if (stat==XSTATUS_OK){
		stat=TDATE_GetCurrent (&current_time);
	}
	/*get series id*/
	if (stat==XSTATUS_OK){
        stat=SERIES_ToCrid (ser_id, ser_type, &crid, &crid_type);
	}
	/*lock crid db and psc db*/
	if (stat==XSTATUS_OK){
		crid_lock_stat=CRIDDB_WriteLock (cdb_handle);
	}
	if ((crid_lock_stat !=XSTATUS_OK)&&(stat==XSTATUS_OK)){
		stat=crid_lock_stat;
	}
	if (stat==XSTATUS_OK){
		psc_lock_stat=XCATALOG_Lock (cat_handle);
	}
	if ((psc_lock_stat !=XSTATUS_OK)&&(stat==XSTATUS_OK)){
		stat=psc_lock_stat;
	}

	/*set series engine and strategy bit in program*/
	if (stat==XSTATUS_OK){
		prog_handle_stat=XCATALOG_FindById (cat_handle,&prog_handle,prog_id);
	}
	if ((prog_handle_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK)){
		stat=prog_handle_stat;
	}
	/*check if event is still future event-if not return an error*/
	if (stat==XSTATUS_OK){
		prog_time.milli=0;
		stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_START_TIME,(XULONG *) &(prog_time.time));
	}
	if (stat==XSTATUS_OK){
		stat=SERIES_IsSeriesBookableByTime (ser_id,ser_type,cat_handle,prog_handle,current_time,&is_past_event);
	}
	/*set bits in catalog based on type*/
	if (stat==XSTATUS_OK){
        stat=SERIES_SetCatalogTypeBits (ser_id ,ser_type ,cat_handle ,prog_handle );
	}
	/*set client to be series engine*/
	if (stat==XSTATUS_OK){
		stat=XCLIENT_FindByName((XUCHAR *)XVOD_PSC_CLIENT_NAME,&client_id);
		if (stat==XSTATUS_OK){
			stat=XCATALOG_SetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_BOOKING_CLIENT_ID,client_id);
		}
	}
	/*free handle*/
	if (prog_handle_stat==XSTATUS_OK)
		prog_handle_stat=XCATALOG_FreeProgramHandle (cat_handle,prog_handle);
	if ((prog_handle_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=prog_handle_stat;
	/*check if series was already booked*/
	if (stat==XSTATUS_OK){
		stat=SERCRIDRES_FindByID (cdb_handle,&crid);
	}
	/*series was booked before-need to check if its same type, and should it be activated*/
	if (stat==XSTATUS_OK){
		series_already_booked=XTRUE;
		stat=SERIES_HandleExistEntry (cdb_handle,ser_id,ser_type,cat_handle,prog_time,current_time,&is_active);
	}
	/*series wasn't booked before-create new entry*/
	else if (stat==W_CRIDDB_NO_ITEM){
        stat=SERIES_HandleNewEntry (cdb_handle,ser_id,ser_type,crid,crid_type,cat_handle,prog_time,current_time,is_past_event,&is_active);
	}
	/*set series properties based on event*/
	if (stat==XSTATUS_OK){
		stat=SERIES_InitlizePropsBasedOnEvent (cdb_handle,ser_id,ser_type,
												cat_handle,prog_id,current_time,
												is_active,series_already_booked,is_past_event,&act_prog_id);
	}

/*MF@NDS added 9/8/2007 cq138888 & cq138728 to check series is valid*/
	if (stat==X_OK){
		SERIES_IsBit (cdb_handle,E_SER_BIT_REMINDER,&is_reminder);
		SERIES_IsBit (cdb_handle,E_SER_BIT_RECORD,&is_record);
		if ((is_record==XFALSE)&&(is_reminder==XFALSE)){
			XDEBUG_ASSERT_ZERO ("series isn't set to record or reminder");
		}
		else if ((is_record==XTRUE)&&(is_reminder==XTRUE)){
			XDEBUG_ASSERT_ZERO ("series is set both record and reminder");
		}
	}
	/*end MF@NDS added 9/8/2007 cq138888 & cq138728 to check series is valid*/

#ifdef SERIES_CONFIG_MILESTONES

	if (stat==XSTATUS_OK){
		SERIES_IsBit (cdb_handle,E_SER_BIT_ACTIVE,&is_active);
		SERIES_IsBit (cdb_handle,E_SER_BIT_REMINDER,&is_reminder);
		SERIES_IsBit (cdb_handle,E_SER_BIT_RECORD,&is_record);
		SERIES_IsBit (cdb_handle,E_SER_BIT_KEEP,&is_keep);
		SERIES_IsBit (cdb_handle,E_SER_BIT_PARENTAL_LOCK,&is_plock);
		SERIES_IsBit (cdb_handle,E_SER_BIT_PARENT_EVENT_VALID,&is_parent);
		CRIDDB_GetParentChannelKey (cdb_handle,&parent_channel_key);
	}
	 

	MIL_LOG_4 (stat, SERIES_ADD__SER_ID_d_TYPE_d_PROG_ID_d_ACT_PROG_ID_d,
		 ser_id,ser_type,prog_id,act_prog_id);

	MIL_LOG_8 (stat,SERIES_ADD_PROPS__SER_ID_d_IS_ACTIVE_d_IS_KEEP_d_IS_RECORD_d_IS_REMINDER_d_IS_PLOCK_d_IS_PARENT_d_PARENT_CH_KEY_d,
		 ser_id,is_active,is_keep,is_record,is_reminder,is_plock,is_parent,parent_channel_key);

#endif /*SERIES_CONFIG_MILESTONES*/

	/*unlock psc and crid handle*/
	if (psc_lock_stat==XSTATUS_OK){
		psc_lock_stat=XCATALOG_Unlock (cat_handle);
	}
	if ((psc_lock_stat !=XSTATUS_OK)&&(stat==XSTATUS_OK)){
		stat=psc_lock_stat;
	}
	if (crid_lock_stat==XSTATUS_OK){
		crid_lock_stat=CRIDDB_WriteUnlock (cdb_handle);
	}
	if ((crid_lock_stat !=XSTATUS_OK)&&(stat==XSTATUS_OK)){
		stat=crid_lock_stat;
	}

#ifdef SERIES_CONFIG_SERIES_QC_TEST
    XDEBUG_LOW_REPORT_2(0u, "SERIES_AddInternal:0x%x:stat:0x%x\n",ser_id,stat);
	SERIES_DisplayInternal (cdb_handle);
#endif 

	return stat;
}

/*------------------------------------------------*/
XSTATUS SERIES_DeleteInternal (XULONG ser_id _in_, E_SER_TYPE ser_type, XPROGRAM_ID prog_id _in_)
{
    XDEBUG_DEFINE_FUNC(SERIES_DeleteInternal)

    XCRID_ID crid;                      /*crid*/
    XCRID_TYPE crid_type=(XCRID_TYPE) 0;                      /*crid*/
	CDBHANDLE *cdb_handle;				/*db handle*/
	XCATHANDLE cat_handle;				/*catalog_handle*/
	XPROGHANDLE prog_handle;			/*program handle*/
	XTIME current_time;					/*current time*/
	XTIME prog_time;					/*program time*/
	XCLIENT_ID client_id=0;				/*psc client id*/
	XSTATUS stat=XSTATUS_OK;					/*stat*/
	XSTATUS crid_lock_stat=X_ERROR;		/*lock stat-db*/
	XSTATUS psc_lock_stat=X_ERROR;		/*lock stat-db*/
	XSTATUS prog_handle_stat=X_ERROR;	/*prog handle stat*/
   	E_SER_TYPE  found_ser_type;
	XBOOL is_deleted=XFALSE;

#ifdef SERIES_CONFIG_MILESTONES
	XBOOL is_active=XTRUE;
#endif /*SERIES_CONFIG_MILESTONES*/


	XBOOL is_tracked; /* check if an event is marked as a tracking event in the catalog.	*/
	
	XDEBUG_LOW_REPORT_2(0u, "Series_id:0x%x Program_id:0x%x\n",ser_id,prog_id);

	stat=SERIES_GetFatalError ();
	/*get crid and psc db*/
	if (stat==XSTATUS_OK){
		stat=SERIES_GetDBHandle (&cdb_handle);
	}
	if (stat==XSTATUS_OK)
		stat=SERIES_GetCatalogHandle (&cat_handle);
	/*get current time*/
	if (stat==XSTATUS_OK)
		stat=TDATE_GetCurrent (&current_time);
	/*get series id*/
	if (stat==XSTATUS_OK)
        stat=SERIES_ToCrid (ser_id, ser_type, &crid, &crid_type);
	/*lock crid db and psc db*/
	if (stat==XSTATUS_OK)
		crid_lock_stat=CRIDDB_WriteLock (cdb_handle);
	if ((crid_lock_stat !=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=crid_lock_stat;
	if (stat==XSTATUS_OK)
		psc_lock_stat=XCATALOG_Lock (cat_handle);
	if ((psc_lock_stat !=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=psc_lock_stat;

	/*clear series engine bit in program and strategy*/
	if ((stat==XSTATUS_OK)&&(prog_id !=XPROGRAM_ID_ILLEGAL)){
		prog_handle_stat=XCATALOG_FindById (cat_handle,&prog_handle,prog_id);
		if ((prog_handle_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK)){
			stat=prog_handle_stat;
		}
		/*check if event is still future event-if not return an error*/
		if (stat==XSTATUS_OK){
			prog_time.milli=0;
			stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_START_TIME,(XULONG *) &(prog_time.time));
		}
		if ((stat==XSTATUS_OK)&&(TDATE_Diff (current_time,prog_time)>0)){
			stat=E_SER_EVENT_TIME_FOR_THIS_ACTION_HAS_PASSED;
		}
		/*  --- THIS CODE RELATES TO INTRODUCTION OF TRACKING EVENTS IN THE SYSTEM (roll forward to tracking) ---

		   Check if the event's type appears in the catalog as REGULAR and in the series db
		   as TRACKING. If so, change the ser_type to TRACKING and continue the delete as 
		   if TRACK_DELETE was called. 
		   This scenario may occur only after rolloing forward to HPF, back from HPF and again 
		   rolling forward to HPF. In this case, a tracking event that was added in a prior 
		   HPF will be marked as a series in the catalog */

		/* Enter this section only if SERIES_Delete was invoked */
		if ( (stat == XSTATUS_OK) && (ser_type == E_SER_TYPE_REGULAR) )
		{
			/* Check if series exist in series db and it's type */
			stat=SERCRIDRES_FindByID(cdb_handle,&crid);
			if (stat == XSTATUS_OK)
			{
				stat = SERIES_GetSeriesType (cdb_handle, &found_ser_type);
			}
			if ( (stat == XSTATUS_OK) && (found_ser_type == E_SER_TYPE_TRACKING) )
			{
				/* Check if the event's type in the catalog is different */
				stat = XCATALOG_GetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_IS_EVENT_TRACKED,&is_tracked);
				if ( (stat == XSTATUS_OK) && (!is_tracked) )
				{
					/* Continue the deleting process as if TRACK_Delete was invoked */
					ser_type = E_SER_TYPE_TRACKING;			
				}		
			}
		}

	/*  --- THIS CODE RELATES TO INTRODUCTION OF TRACKING EVENTS IN THE SYSTEM (roll forward to tracking) ---*/

        /*set client to be default client
         * (NOTE!!! - currently we dont have the original client,
         * it could be that the event was originally booked by remote booking or any other possible client....) */
		if (stat==XSTATUS_OK){
			stat=XCLIENT_FindByName((XUCHAR *)DEF_PSC_CLIENT_NAME,&client_id);
			if (stat==XSTATUS_OK){
				stat=XCATALOG_SetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_BOOKING_CLIENT_ID,client_id);
			}
		}
		/*unset catalog bits*/
        switch ( ser_type){
            case E_SER_TYPE_REGULAR:
			if (stat==XSTATUS_OK){
				stat=XCATALOG_SetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_LINK,XFALSE);
			}
			if (stat==XSTATUS_OK){
				stat=XCATALOG_SetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_SERIES,XFALSE);
			}
            break;
            case E_SER_TYPE_TRACKING:
            if (stat==XSTATUS_OK){
                 stat=XCATALOG_SetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_IS_EVENT_TRACKED,XFALSE);
            }
            break;
		}/*switch*/

		/*free handle*/
		if (prog_handle_stat==XSTATUS_OK){
			prog_handle_stat=XCATALOG_FreeProgramHandle (cat_handle,prog_handle);
		}
		if ((prog_handle_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK)){
			stat=prog_handle_stat;
		}
	}/*	((stat==XSTATUS_OK)&&(prog_id !=XPROGRAM_ID_ILLEGAL))*/

	/*check if series exist in series db*/
	if (stat==XSTATUS_OK){
		stat=SERCRIDRES_FindByID(cdb_handle,&crid);
	}

	/*check if there is a future event in PSC, only future events (not current), without inactive events.*/
	if (stat==XSTATUS_OK){
        /* Check that the type of the series is the same as the request */
        stat = SERIES_GetSeriesType(cdb_handle, &found_ser_type);
        if ( stat == XSTATUS_OK && (ser_type != found_ser_type) ) {
			stat = E_SER_BAD_SER_TYPE;
        }
        if ( stat == XSTATUS_OK) {
            prog_handle_stat =SERIES_FindNextEvent (ser_id,
										cat_handle,
										current_time,
										XFALSE,/*not current*/
										XTRUE,/*include inactive events*/
										&prog_handle);
		}
		XDEBUG_LOW_REPORT_3(0u, "handle:%d,prog stat0x%x,stat:0x%x\n",prog_handle,prog_handle_stat,stat);
    }
	if ((prog_handle_stat!=XSTATUS_OK)&&(prog_handle_stat!=E_SER_NO_PROGRAM)&&(stat==XSTATUS_OK)){
			stat=prog_handle_stat;
	}
	/*
    If the series is not Tracking Series 
	and there is at least one future event with this series_id in the PSC
	Set the ACTIVE flag to false , and set properties by next event
	Else, delete series from db
	*/

	if (stat==XSTATUS_OK){
		/*series isn't treacking, and there is a next event*/
		if ((ser_type != E_SER_TYPE_TRACKING) && (prog_handle_stat==XSTATUS_OK) ){
			XDEBUG_LOW_REPORT_3(0u, "type:%d,found next event is handle:%d,prog stat0x%x\n",ser_type,prog_handle,prog_handle_stat);

			if (stat==XSTATUS_OK){
				stat=SERIES_SetSeriesBitsBasedOnEvent (cat_handle,prog_handle,cdb_handle,XFALSE);
			}
			if (stat==XSTATUS_OK){
				stat=CRIDDB_SetBookingTime (cdb_handle,current_time);
			}
			/*free program handle*/
			if (prog_handle_stat==XSTATUS_OK){
				prog_handle_stat=XCATALOG_FreeProgramHandle (cat_handle,prog_handle);
			}
			if ((prog_handle_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK)){
				stat=prog_handle_stat;
			}
		}/*		((ser_type != E_SER_TYPE_TRACKING) && (prog_handle_stat==XSTATUS_OK) )*/
		
		 /* If the series is a Tracking series or there is no future event with this series_id set in the PSC
		Delete the entry from the Series Database
		*/
		else if ((ser_type == E_SER_TYPE_TRACKING) || (prog_handle_stat==E_SER_NO_PROGRAM)){
			is_deleted=XTRUE;
			stat=SERCRIDRES_Delete (cdb_handle,&crid);
		}
		else {
			if (is_deleted==XTRUE){
				XDEBUG_LOW_REPORT_3(0u, "how did we get here:ser_id:%d,type:%d,prog_handle:%d deleted\n",ser_id,ser_type,prog_handle);
			}
			else {
				XDEBUG_LOW_REPORT_3(0u, "how did we get here:ser_id:%d,type:%d,prog_handle:%d,not_deleted\n",ser_id,ser_type,prog_handle);
			}
			XDEBUG_ASSERT_ZERO ("SERIES_DeleteInternal:unknown condition");

		}
	}

#ifdef SERIES_CONFIG_MILESTONES

	if (stat==XSTATUS_OK){
		SERIES_IsBit (cdb_handle,E_SER_BIT_ACTIVE,&is_active);
	}
	 MIL_LOG_5 (stat, SERIES_DELETE__SER_ID_d_TYPE_d_PROG_ID_d_WAS_DELETED_d_IS_ACTIVE_d ,
		 ser_id,ser_type,prog_id, is_deleted,is_active);

#endif /*SERIES_CONFIG_MILESTONES*/

	/*unlock psc and crid handle*/
	if (psc_lock_stat==XSTATUS_OK)
		psc_lock_stat=XCATALOG_Unlock (cat_handle);
	if ((psc_lock_stat !=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=psc_lock_stat;
	if (crid_lock_stat==XSTATUS_OK)
		crid_lock_stat=CRIDDB_WriteUnlock (cdb_handle);
	if ((crid_lock_stat !=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=crid_lock_stat;

#ifdef SERIES_CONFIG_SERIES_QC_TEST
    XDEBUG_LOW_REPORT_2(0u, "0x%x:stat:0x%x\n",ser_id,stat);
	SERIES_DisplayInternal (cdb_handle);
#endif
	return stat;
}

/*------------------------------------------------*/
PRVFUNC XSTATUS SERIES_ChangeInternal(XULONG ser_id _in_, E_SER_TYPE ser_type, XPROGRAM_ID prog_id _in_)
{
    XDEBUG_DEFINE_FUNC(SERIES_ChangeInternal)

	XCRID_ID crid;						/*crid id*/		
    XCRID_TYPE crid_type=(XCRID_TYPE) 0;                      /*crid id*/
	CDBHANDLE *cdb_handle;				/*db handle*/
	XCATHANDLE cat_handle;				/*catalog_handle*/
	XPROGHANDLE prog_handle;			/*program handle*/
	XBOOL is_active=XFALSE;				/*is series active*/
	XTIME current_time;					/*current time*/
	XTIME prog_time;					/*program time*/	
	XSTATUS stat=XSTATUS_OK;					/*stat*/
	XSTATUS crid_lock_stat=X_ERROR;		/*lock stat-db*/
	XSTATUS psc_lock_stat=X_ERROR;		/*lock stat-db*/
	XSTATUS prog_handle_stat=X_ERROR;	/*prog handle stat*/
    E_SER_TYPE  found_ser_type;

#ifdef SERIES_CONFIG_MILESTONES
	//XBOOL is_active;
	XBOOL is_reminder=XFALSE;
	XBOOL is_record=XFALSE;
	XBOOL is_keep=XFALSE;
	XBOOL is_plock=XFALSE;
	XBOOL is_parent=XFALSE;
	XUSHORT parent_channel_key=0;
	XPROGRAM_ID act_prog_id=XPROGRAM_ID_ILLEGAL;
#endif /*SERIES_CONFIG_MILESTONES*/

    XDEBUG_LOW_REPORT_2(0u, "Series_id:0x%x Program_id:0x%x\n",ser_id,prog_id);

	stat=SERIES_GetFatalError ();
	/*get crid and psc db*/
	if (stat==XSTATUS_OK){
		stat=SERIES_GetDBHandle (&cdb_handle);
	}
	if (stat==XSTATUS_OK){
		stat=SERIES_GetCatalogHandle (&cat_handle);
	}
	/*get current time*/
	if (stat==XSTATUS_OK){
		stat=TDATE_GetCurrent (&current_time);
	}
	/*get series id*/
	if (stat==XSTATUS_OK){
        stat=SERIES_ToCrid (ser_id, ser_type, &crid, &crid_type);
	}
	/*lock crid db and psc db*/
	if (stat==XSTATUS_OK){
		crid_lock_stat=CRIDDB_WriteLock (cdb_handle);
	}
	if ((crid_lock_stat !=XSTATUS_OK)&&(stat==XSTATUS_OK)){
		stat=crid_lock_stat;
	}
	if (stat==XSTATUS_OK){
		psc_lock_stat=XCATALOG_Lock (cat_handle);
	}
	if ((psc_lock_stat !=XSTATUS_OK)&&(stat==XSTATUS_OK)){
		stat=psc_lock_stat;
	}
	/*to check if event is still future event-find event in psc*/
	if (stat==XSTATUS_OK){
		prog_handle_stat=XCATALOG_FindById (cat_handle,&prog_handle,prog_id);
	}
	if ((prog_handle_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK)){
		stat=prog_handle_stat;
	}
	/*check if event is still future event-if not return an error*/
	if (stat==XSTATUS_OK){
		prog_time.milli=0;
		stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_START_TIME,(XULONG *) &(prog_time.time));
	}
	if ((stat==XSTATUS_OK)&&(TDATE_Diff (current_time,prog_time)>0)){
		stat=E_SER_EVENT_TIME_FOR_THIS_ACTION_HAS_PASSED;
	}
	/*free progrma handle*/
	if (prog_handle_stat==XSTATUS_OK){
		prog_handle_stat=XCATALOG_FreeProgramHandle (cat_handle,prog_handle);
	}
	if ((prog_handle_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK)){
		stat=prog_handle_stat;
	}
	/*check if series is active*/
	if (stat==XSTATUS_OK){
		stat=SERCRIDRES_FindByID (cdb_handle,&crid);
	}

	/*find next event, and copy its fields to series DB*/
	if (stat==XSTATUS_OK){
    /* If the changed series already exist, check that the type is the same */
        stat = SERIES_GetSeriesType(cdb_handle, &found_ser_type);
        if ( stat == XSTATUS_OK && (ser_type != found_ser_type) )
        {
            stat = E_SER_BAD_SER_TYPE;
        }
        if ( stat==XSTATUS_OK)
        {
		prog_handle_stat=SERIES_FindNextEvent (ser_id,
												cat_handle,
												current_time,
												XFALSE,/*only future events*/
												XTRUE,/*include inactive events*/
												&prog_handle);
	}
	}
	if ((prog_handle_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK)){
		stat=prog_handle_stat;
	}
	/*copy handle properties to db properties*/
	if (stat==XSTATUS_OK){
		stat=SERIES_IsBit (cdb_handle,E_SER_BIT_ACTIVE,&is_active);	
	}
	if (stat==XSTATUS_OK){
        stat = SERIES_SetSeriesBitsBasedOnEvent (cat_handle,prog_handle,cdb_handle,is_active);
	}
#ifdef SERIES_CONFIG_MILESTONES
	if (stat==XSTATUS_OK){
		stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_PROGRAM_ID,&act_prog_id);
	}
#endif /*SERIES_CONFIG_MILESTONES*/

	/*free program handle*/
	if (prog_handle_stat==XSTATUS_OK){
		prog_handle_stat=XCATALOG_FreeProgramHandle (cat_handle,prog_handle);
	}
	if ((prog_handle_stat!=XSTATUS_OK)&&(stat==XSTATUS_OK)){
		stat=prog_handle_stat;
	}
#ifdef SERIES_CONFIG_MILESTONES

	if (stat==XSTATUS_OK){
		//SERIES_IsBit (cdb_handle,E_SER_BIT_ACTIVE,&is_active);
		SERIES_IsBit (cdb_handle,E_SER_BIT_REMINDER,&is_reminder);
		SERIES_IsBit (cdb_handle,E_SER_BIT_RECORD,&is_record);
		SERIES_IsBit (cdb_handle,E_SER_BIT_KEEP,&is_keep);
		SERIES_IsBit (cdb_handle,E_SER_BIT_PARENTAL_LOCK,&is_plock);
		SERIES_IsBit (cdb_handle,E_SER_BIT_PARENT_EVENT_VALID,&is_parent);
		CRIDDB_GetParentChannelKey (cdb_handle,&parent_channel_key);
	}
	 MIL_LOG_4 (stat,SERIES_CHANGE__SER_ID_d_TYPE_d_PROG_ID_d_ACT_PROG_ID_d,
		 ser_id,ser_type,prog_id,act_prog_id);

	MIL_LOG_7 (stat,SERIES_CHANGE_PROPS__SER_ID_d_IS_KEEP_d_IS_RECORD_d_IS_REMINDER_d_IS_PLOCK_d_IS_PARENT_d_PARENT_CH_KEY_d,
		 ser_id,
		 is_keep,is_record,is_reminder,
		 is_plock,is_parent,parent_channel_key);


#endif /*SERIES_CONFIG_MILESTONES*/


	/*unlock psc and crid handle*/
	if (psc_lock_stat==XSTATUS_OK){
		psc_lock_stat=XCATALOG_Unlock (cat_handle);
	}
	if ((psc_lock_stat !=XSTATUS_OK)&&(stat==XSTATUS_OK)){
		stat=psc_lock_stat;
	}
	if (crid_lock_stat==XSTATUS_OK){
		crid_lock_stat=CRIDDB_WriteUnlock (cdb_handle);
	}
	if ((crid_lock_stat !=XSTATUS_OK)&&(stat==XSTATUS_OK)){
		stat=crid_lock_stat;
	}

#ifdef SERIES_CONFIG_SERIES_QC_TEST
    XDEBUG_HIGH_REPORT_2(0u, "0x%x,stat:0x%x\n",ser_id,stat);
	SERIES_DisplayInternal (cdb_handle);
#endif
	return stat;
}

/*============================================
PUBLIC FUNCS
=============================================*/
PRVFUNC XSTATUS SERIES_DisplayFeatures (void){
    XDEBUG_DEFINE_FUNC(SERIES_DisplayFeatures)

#ifdef DIGIBOX_REMINDER
	XDEBUG_LOW_REPORT_0(0u, "support:DIGIBOX_REMINDER\n");
#else /*DIGIBOX_REMINDER*/
	XDEBUG_LOW_REPORT_0(0u, "NOT support:DIGIBOX_REMINDER\n");
#endif /*DIGIBOX_REMINDER*/

/*cq is: if you delete a series and next ewent is a ghost event, then series stays active*/
#ifdef SERIES_CONFIG_CQ123416
	XDEBUG_LOW_REPORT_0(0u, "support:SERIES_CONFIG_CQ123416\n");
#else /*SERIES_CONFIG_CQ123416*/
	XDEBUG_LOW_REPORT_0(0u, "NOT support:SERIES_CONFIG_CQ123416\n");
#endif /*SERIES_CONFIG_CQ123416*/

#ifdef SERIES_CONFIG_BOOK_FROM_PAST_EVENT
	XDEBUG_LOW_REPORT_0(0u, "support:SERIES_CONFIG_BOOK_FROM_PAST_EVENT\n");
#else /*SERIES_CONFIG_BOOK_FROM_PAST_EVENT*/
	XDEBUG_LOW_REPORT_0(0u, "NOT support:SERIES_CONFIG_BOOK_FROM_PAST_EVENT\n");
#endif /*SERIES_CONFIG_BOOK_FROM_PAST_EVENT*/

#ifdef SERIES_CONFIG_CHECK_NEXT_EVENT
	XDEBUG_LOW_REPORT_0(0u, "support:SERIES_CONFIG_CHECK_NEXT_EVENT\n");
#else /*SERIES_CONFIG_CHECK_NEXT_EVENT*/
	XDEBUG_LOW_REPORT_0(0u, "NOT support:SERIES_CONFIG_CHECK_NEXT_EVENT\n");
#endif /*SERIES_CONFIG_CHECK_NEXT_EVENT*/


#ifdef SERIES_CONFIG_SERIES_QC_TEST
	XDEBUG_LOW_REPORT_0(0u, "support:SERIES_CONFIG_SERIES_QC_TEST\n");
#else /*SERIES_CONFIG_SERIES_QC_TEST*/
	XDEBUG_LOW_REPORT_0(0u, "NOT support:SERIES_CONFIG_SERIES_QC_TEST\n");
#endif /*SERIES_CONFIG_SERIES_QC_TEST*/

#ifdef SERIES_CONFIG_MILESTONES
	XDEBUG_LOW_REPORT_0(0u, "support:SERIES_CONFIG_MILESTONES\n");
#else /*SERIES_CONFIG_MILESTONES*/
	XDEBUG_LOW_REPORT_0(0u, "NOT support:SERIES_CONFIG_MILESTONES\n");
#endif /*SERIES_CONFIG_MILESTONES*/

#ifdef SERIES_CONFIG_CHECK_IF_BOOKABLE
	XDEBUG_LOW_REPORT_0(0u, "support:SERIES_CONFIG_CHECK_IF_BOOKABLE\n");
#else /*SERIES_CONFIG_CHECK_IF_BOOKABLE*/
	XDEBUG_LOW_REPORT_0(0u, "NOT support:SERIES_CONFIG_CHECK_IF_BOOKABLE\n");
#endif /*SERIES_CONFIG_CHECK_IF_BOOKABLE*/

#ifdef TIMEOUT_8_MINUTES_PLUS_LED
	XDEBUG_LOW_REPORT_0(0u, "support:TIMEOUT_8_MINUTES_PLUS_LED\n");
#else /*TIMEOUT_8_MINUTES_PLUS_LED*/
	XDEBUG_LOW_REPORT_0(0u, "NOT support:TIMEOUT_8_MINUTES_PLUS_LED\n");
#endif /*TIMEOUT_8_MINUTES_PLUS_LED*/

#ifdef XTVSER_CONFIG_MLC_XTVCRSL_SUPPORTED
	XDEBUG_LOW_REPORT_0(0u, "support:XTVSER_CONFIG_MLC_XTVCRSL_SUPPORTED\n");
#else /*XTVSER_CONFIG_MLC_XTVCRSL_SUPPORTED*/
	XDEBUG_LOW_REPORT_0(0u, "NOT support:XTVSER_CONFIG_MLC_XTVCRSL_SUPPORTED\n");
#endif /*XTVSER_CONFIG_MLC_XTVCRSL_SUPPORTED*/

	return X_OK;



}
/*---------------------------------------------------------------
Series  Init
-------------------------------------------------------------*/
XSTATUS SERIES_Init (void){
    //XDEBUG_DEFINE_FUNC_INFO_N("SERIES_Init");

    /*ser_this.cdb_handle->db_handle=XNULL;*/
/*if none exist create new one*/
    ser_this.cat_handle=(XCATHANDLE ) XNULL;
    ser_this.fatal_error=E_SER_NOT_READY_YET;
    return XSTATUS_OK;
}
/*---------------------------------------------------------------
Series  Term
-------------------------------------------------------------*/
/* [YS@NDS, 11/08/05] ShutDown Mechanism fix */
XSTATUS SERIES_Term(void)
{
	XDEBUG_DEFINE_FUNC(SERIES_Term)
        /* We do not check the return status in the following calles as we shall 
         * perform each one whatsoever 
         */	

	XSTATUS stat=XSTATUS_OK;
	stat = SERIES_GetFatalError ();

	/* Set the Series Engine to NOT_AVAILABLE, as from now on we stop processing messages */
	 ser_this.fatal_error = XSTATUS_NOT_AVAILABLE;
	XDEBUG_LOW_REPORT_1(0u, "0x%x\n",stat);

	return (stat);
}
/*---------------------------------------------------------------
Series  run
-------------------------------------------------------------*/
XSTATUS SERIES_Run (XCLIENT_ID client_ID _in_,XCATHANDLE outside_cat_handle _in_){

    XDEBUG_DEFINE_FUNC(SERIES_Run)
	XSTATUS stat=XSTATUS_OK;
    XULONG  version;

    stat=SERIES_DisplayFeatures ();
    /* Get the client's version */
    if (stat == XSTATUS_OK){
        stat = XCLIENT_GetPropNumber(client_ID, E_XCLIENT_PROP_VERSION, &version);
	}

  	if (stat == XSTATUS_OK) {
		/* If the hard coded version is greater than the current version, initialize the new scheme */
		if (version < CRIDDB_SCHEMA)
		{
			stat = SERIES_SchemaChange(version);
		}
		/* [Sternbach Yaron, 6/6/05] Initialize uninitiated record's properties in criddb 
		   that were inherited from previous versions. Handles a case were we roll forward
		   then backward. Some tracking related properties shall be initialized here
		   since we had a bug that before tracking events in the system, the schema version
		   of criddb was never set in XCLIENT database
		   
		*/
		else 
		{
			stat = SERIES_InitUninitiatedProps();
		}
	}

    /* Set the DB the new scheme (do I need to do it only if the schema change was handled?) */
    if (stat == XSTATUS_OK){
        stat = XCLIENT_SetPropNumber(client_ID, E_XCLIENT_PROP_VERSION, CRIDDB_SCHEMA);
	}

	/*!!!!!!!!!!!!!!!!!!!!!!!!!!!init series -epg-task handle
	  and connect series catalog handle to series client*/
	if (stat==XSTATUS_OK){
		stat=XCATALOG_Open (&(ser_this.cat_handle),(XUCHAR *)"SER");
	}
	if (stat==XSTATUS_OK){
		stat=XCATALOG_FilterSortType (ser_this.cat_handle,E_XFILTER_SCHEDULE_EVENTS,E_XSORT_TIME);
	}
	if (stat==XSTATUS_OK){
		stat=XCATALOG_SetClient (ser_this.cat_handle,client_ID);
	}
	ser_this.fatal_error=stat;

	/*mika changed 24/11/2002 we need to fix fatal error because:
	delete failed call commit delete which calls series_handledelete ,
	which check fatal error status*/
	if (stat==XSTATUS_OK){
		stat=SERIES_DeleteFailed (outside_cat_handle);
	}

	XDEBUG_LOW_REPORT_1(0u, "0x%x\n",stat);
	ser_this.fatal_error=stat;
	return stat;
}

/*********************************************************************/
/* Function: SERIES_Add							                     */
/* Clinet:EPG                                                        */
/* Description: adds a regular series to series db                   */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */

/*   XSERIES_NUM  IN   The series id of the series              */
/*	 XPROGRAM_ID	   IN	The event on which action is preformed   */
/*********************************************************************/
PUBFUNC XSTATUS SERIES_Add (XULONG ser_id _in_, XPROGRAM_ID prog_id _in_)
{
    XDEBUG_DEFINE_FUNC(SERIES_Add)
    XSTATUS xstatus=XSTATUS_OK;

	XDEBUG_APIENTER_2(0u, "(XULONG:%d, XPROGRAM_ID:%d)", ser_id, prog_id);
    xstatus = SERIES_AddInternal(ser_id, E_SER_TYPE_REGULAR, prog_id);

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", xstatus);
    return xstatus;
}
/*********************************************************************/
/* Function: TRACK_Add                                              */
/* Clinet:EPG                                                        */
/* Description: adds a tracking series to series db                   */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */

/*   XSERIES_NUM  IN   The series id of the series              */
/*	 XPROGRAM_ID	   IN	The event on which action is preformed   */
/*********************************************************************/
PUBFUNC XSTATUS TRACK_Add (XULONG ser_id _in_, XPROGRAM_ID prog_id _in_)
{
    XDEBUG_DEFINE_FUNC(TRACK_Add)
    XSTATUS xstatus=XSTATUS_OK;

	XDEBUG_APIENTER_2(0u, "(XULONG:%d, XPROGRAM_ID:%d)", ser_id, prog_id);
    xstatus = SERIES_AddInternal(ser_id, E_SER_TYPE_TRACKING, prog_id);

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", xstatus);
    return xstatus;
}

/*********************************************************************/
/* Function: SERIES_Delete							                 */
/* Clinet:EPG                                                        */
/* Description: deletes a regular series from series db,             */
/*                      or de-activate it                            */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   XSERIES_NUM  IN   The series id of the series              */
/*	 XPROGRAM_ID	   IN	The event on which action is preformed   */
/*********************************************************************/
PUBFUNC XSTATUS SERIES_Delete (XULONG ser_id _in_, XPROGRAM_ID prog_id _in_)
{
	XDEBUG_DEFINE_FUNC(SERIES_Delete)

    XSTATUS xstatus=XSTATUS_OK;

	XDEBUG_APIENTER_2(0u, "(XULONG:%d, XPROGRAM_ID:%d)", ser_id, prog_id);
    xstatus = SERIES_DeleteInternal(ser_id, E_SER_TYPE_REGULAR, prog_id);

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", xstatus);
    return xstatus;
}

/*********************************************************************/
/* Function: TRACK_Delete                                           */
/* Clinet:EPG                                                        */
/* Description: deletes a tracking series from series db             */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   XSERIES_NUM  IN   The series id of the series              */
/*	 XPROGRAM_ID	   IN	The event on which action is preformed   */
/*********************************************************************/
PUBFUNC XSTATUS TRACK_Delete (XULONG ser_id _in_, XPROGRAM_ID prog_id _in_)
{
	XDEBUG_DEFINE_FUNC(TRACK_Delete)

    XSTATUS xstatus=XSTATUS_OK;

	XDEBUG_APIENTER_2(0u, "(XULONG:%d, XPROGRAM_ID:%d)", ser_id, prog_id);
    xstatus = SERIES_DeleteInternal(ser_id, E_SER_TYPE_TRACKING, prog_id);

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", xstatus);
    return xstatus;
}

/*********************************************************************/
/* Function: SERIES_Change							                 */
/* Clinet:EPG                                                        */
/* Description: changes regular series properties                    */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   XSERIES_NUM  IN   The series id of the series              */
/*	 XPROGRAM_ID	   IN	The event on which action is preformed   */
/*********************************************************************/
PUBFUNC XSTATUS SERIES_Change (XULONG ser_id _in_, XPROGRAM_ID prog_id _in_)
{
	XDEBUG_DEFINE_FUNC(SERIES_Change)

    XSTATUS xstatus=XSTATUS_OK;

	XDEBUG_APIENTER_2(0u, "(XULONG:%d, XPROGRAM_ID:%d)", ser_id, prog_id);
    xstatus = SERIES_ChangeInternal(ser_id, E_SER_TYPE_REGULAR, prog_id);

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", xstatus);
    return xstatus;
}

/*********************************************************************/
/* Function: TRACK_Change                                            */
/* Clinet:EPG                                                        */
/* Description: changes tracking series properties                   */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   XSERIES_NUM  IN   The series id of the series              */
/*	 XPROGRAM_ID	   IN	The event on which action is preformed   */
/*********************************************************************/
PUBFUNC XSTATUS TRACK_Change (XULONG ser_id _in_, XPROGRAM_ID prog_id _in_)
{
	XDEBUG_DEFINE_FUNC(TRACK_Change)

    XSTATUS xstatus=XSTATUS_OK;

	XDEBUG_APIENTER_2(0u, "(XULONG:%d, XPROGRAM_ID:%d)", ser_id, prog_id);
    xstatus = SERIES_ChangeInternal(ser_id, E_SER_TYPE_TRACKING, prog_id);

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", xstatus);
    return xstatus;
}

/*----------------------------------------
convert Series to  EPG format  
Client:EPG,SERIES_ENGINE
-----------------------------------------*/
XSTATUS SERIES_FromCrid (XCRID_ID crid _in_, XCRID_TYPE crid_type _in_,
                         XSERIES_NUM *ser_id _out_, E_SER_TYPE *ser_type _out_){
  //XDEBUG_DEFINE_FUNC_INFO_N("SERIES_FromCrid");

	XSTATUS stat=XSTATUS_OK;
    *ser_id = HexStrToXulong ((XCHAR *)crid.buf,0);
    *ser_type = (E_SER_TYPE)crid_type;
	return stat;
}
/*----------------------------------------
convert EPG format to Series 
Client:EPG,SERIES_ENGINE
-----------------------------------------*/
XSTATUS SERIES_ToCrid (XSERIES_NUM ser_id _in_, E_SER_TYPE ser_type _in_,
                       XCRID_ID *crid _out_, XCRID_TYPE* crid_type _out_ ){
	//XDEBUG_DEFINE_FUNC_INFO_N("SERIES_ToCrid");

	XSTATUS stat=XSTATUS_OK;

	sprintf ((char *)crid->buf,"%x",ser_id);

    *crid_type = (XCRID_TYPE)ser_type;

	return stat;
}
/*----------------------------------------
set series in PSC 
Client:EPG,SERIES_ENGINE
-----------------------------------------*/
XSTATUS SERIES_SetPsc (XCATHANDLE cat_handle,
					  XPROGHANDLE prog_handle,
					  XSERIES_NUM ser_id _in_){
	//XDEBUG_DEFINE_FUNC_INFO_N("SERIES_SetPsc");
	XSTATUS stat=XSTATUS_OK;		
	stat=XCATALOG_SetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_SERIES_ID,ser_id);
	return stat;
}
/*----------------------------------------
get series from PSC 
Client:EPG,SERIES_ENGINE
-----------------------------------------*/
XSTATUS SERIES_GetPsc (XCATHANDLE cat_handle,
						XPROGHANDLE prog_handle,
						XSERIES_NUM *ser_id _out_){
	//XDEBUG_DEFINE_FUNC_INFO_N("SERIES_GetPsc");
	XSTATUS stat=XSTATUS_OK;		
	stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_SERIES_ID,ser_id);
	return stat;
}
/*-------------------------------------
display Series DB
--------------------------------------*/
XSTATUS SERIES_Display (void)
{
    XDEBUG_DEFINE_FUNC(SERIES_Display)
	CDBHANDLE *cdb_handle;						/*crid db*/
	XSTATUS stat=XSTATUS_OK;

	XDEBUG_APIENTER_0(0u, "(void)");

	stat=SERIES_GetFatalError ();
	/*get crid and psc db*/
	if (stat==XSTATUS_OK){

		stat=SERIES_GetDBHandle (&cdb_handle);
	}
	if (stat==XSTATUS_OK){
		stat=SERIES_DisplayInternal (cdb_handle);
	}
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return stat;
}
/*-------------------------------------
display Series DB
--------------------------------------*/
XSTATUS SERIES_DisplayInternal (CDBHANDLE *cdb_handle){

    XDEBUG_DEFINE_FUNC(SERIES_DisplayInternal)

	XSTATUS stat=XSTATUS_OK;

#ifdef SERIES_CONFIG_SERIES_QC_TEST
	int i=0;								/*loop counters*/
	XCRID_ID crid;								/*crid*/
	XBOOL is_active;							/*is series active*/
	XBOOL is_reminder;							/*is series to use reminders*/
	XBOOL is_record;							/*is series to recording*/
	XBOOL is_keep;								/*is series to be kept*/
    XBOOL is_parental_lock;						/*is parental locked*/
	XBOOL is_parent_event_valid;				/*is parental event valid*/
	XUSHORT parent_channel_key;					/*parent channel key*/
	E_SER_TYPE ser_type =(E_SER_TYPE) 0;		/*series type*/
	XTIME act_time;								/*activation time*/
	XTIME exp_time;								/*expiray time*/
	XUCHAR act_time_str [24];					/*time str*/
	XUCHAR exp_time_str [24];					/*time str*/
	XSTATUS crid_lock_stat=X_ERROR;				/*crid db lock status*/
    XULONG end_guard_time_ext = 0;
    XBOOL is_guard_time_ext_available = XFALSE;

	stat=SERIES_GetFatalError ();
	
	

	if (stat==XSTATUS_OK)
		crid_lock_stat=CRIDDB_WriteLock (cdb_handle);
	if ((crid_lock_stat !=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=crid_lock_stat;

	XDEBUG_LOW_REPORT_0(XDEBUG_LABU_MSG_FLAG ,"=========SERIES_DB=========\n");
	XDEBUG_LOW_REPORT_0(XDEBUG_LABU_MSG_FLAG ," SERIES A-Time      E-Time        ACT  REM  REC  KEEP PARENT END_GRD_TM_EXT\n");
	
	if (stat==XSTATUS_OK){
		stat=CRIDDB_First (cdb_handle);
	}
	while (stat==XSTATUS_OK){
		i++;
		if (stat==XSTATUS_OK)
            stat = SERIES_GetSeriesID (cdb_handle,&crid);
		if (stat==XSTATUS_OK)
            stat = SERIES_GetSeriesType (cdb_handle,&ser_type);
		if (stat==XSTATUS_OK)
			stat=SERIES_IsBit (cdb_handle,E_SER_BIT_ACTIVE,&is_active);
		if (stat==XSTATUS_OK)
			stat=SERIES_IsBit (cdb_handle,E_SER_BIT_REMINDER,&is_reminder);
		if (stat==XSTATUS_OK)
			stat=SERIES_IsBit (cdb_handle,E_SER_BIT_RECORD,&is_record);
		if (stat==XSTATUS_OK)
			stat=SERIES_IsBit (cdb_handle,E_SER_BIT_KEEP,&is_keep);
        if (stat==XSTATUS_OK)
			stat=SERIES_IsBit (cdb_handle,E_SER_BIT_PARENTAL_LOCK,&is_parental_lock);
		if (stat==XSTATUS_OK)
            stat=SERIES_IsBit (cdb_handle,E_SER_BIT_PARENT_EVENT_VALID,&is_parent_event_valid);
		if (stat==XSTATUS_OK)
			stat=CRIDDB_GetBookingTime (cdb_handle,&act_time);
		if (stat==XSTATUS_OK)
#ifdef TYPE_TO_STRING_ON
			stat=TYPE2STR_Xtime (act_time,act_time_str);
#else /*not  TYPE_TO_STRING_ON */
            strcpy(act_time_str,"TYPE2STR not availble");
#endif /* TYPE_TO_STRING_ON */

		if (stat==XSTATUS_OK)
			stat=CRIDDB_GetExpireTime (cdb_handle,&exp_time);
		if (stat==XSTATUS_OK)
#ifdef TYPE_TO_STRING_ON
			stat=TYPE2STR_Xtime (exp_time,exp_time_str);
#else /*not  TYPE_TO_STRING_ON */
            strcpy(exp_time_str,"TYPE2STR not availble");
#endif /* TYPE_TO_STRING_ON */

		if ((stat==XSTATUS_OK) && (is_parent_event_valid))
            stat=CRIDDB_GetParentChannelKey(cdb_handle ,&parent_channel_key);
        if (stat==XSTATUS_OK)
            stat=CRIDDB_IsEndGuardTimeExtensionSet(cdb_handle ,&is_guard_time_ext_available);
        if ((stat==XSTATUS_OK) && (is_guard_time_ext_available))
            stat=CRIDDB_GetEndGuardTimeExtension(cdb_handle ,&end_guard_time_ext);
		if (stat==XSTATUS_OK){
            XDEBUG_LOW_REPORT_5(XDEBUG_LABU_MSG_FLAG ,"%2d [%5s][%8s][%22s][%22s]\n", 
			i,
			crid.buf,
            (ser_type == E_SER_TYPE_REGULAR)? "REGULAR":"TRACKING",
			act_time_str,
			exp_time_str);
			if (is_parent_event_valid)
			{
				XDEBUG_LOW_REPORT_8(XDEBUG_LABU_MSG_FLAG ,"\t %d,%4d%4d%4d%4d,%4d %4d  %d\n",
					is_active,
					is_reminder,
					is_record,
					is_keep,
					is_parental_lock,
					is_parent_event_valid,
					parent_channel_key,
                    end_guard_time_ext);
			}
			else 
			{
				XDEBUG_LOW_REPORT_7(XDEBUG_LABU_MSG_FLAG ,"\t %d,%4d%4d%4d%4d,%4d --- %d \n",
					is_active,
					is_reminder,
					is_record,
					is_keep,
					is_parental_lock,
					is_parent_event_valid,
                    end_guard_time_ext);
			}
			
		}
		else {
			XDEBUG_LOW_REPORT_3(XDEBUG_LABU_MSG_FLAG ,"%2d [%5s][ERROR::0x%x\n",
			i,
			crid.buf,
			stat);
		}
		/*get next in loop*/
		if (stat==XSTATUS_OK){
			stat=CRIDDB_Next (cdb_handle);
		}
	}
	XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG ,"=========SERIES_DB:%d=========\n",i);

	if (stat==W_CRIDDB_NO_ITEM){
		stat=XSTATUS_OK;
	}

	if (crid_lock_stat==XSTATUS_OK)
		crid_lock_stat=CRIDDB_WriteUnlock (cdb_handle);
	if ((crid_lock_stat !=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=crid_lock_stat;

#endif /*SERIES_CONFIG_SERIES_QC_TEST*/
	return stat;
}

/*---------------------------------------------------------------------------*/
XSTATUS SERIES_DeletePreviousTrackedEvents (XCATHANDLE cat_handle, XLOCATOR* resolved_locator, XSERIES_NUM resolved_track_id)
/*!<
  \Description: delete previous tracked events
  \Parameters: 
      \- cat_handle : catalog handle
      \- resolved_locator : new resolved locator
      \- resolved_track_id : new resolved track id
  \Returns: 
\*---------------------------------------------------------------------------*/
{
    //XDEBUG_DEFINE_FUNC_INFO_N("SERIES_DeletePreviousTrackedEvents")

	XSTATUS stat=XSTATUS_OK;						/*function status*/
	XCLIENT_ID xvod_client_id;				/*xvod client id*/
	XCLIENT_ID client_id;					/*prog client id*/
	XSTATUS cat_lock_stat=X_ERROR;			/*program handle status*/
	XULONG size=0;							/*num items*/
	int i=0,num=0;							/*counters*/
	XPROGHANDLE prog_handle;				/*program handle*/
    XBOOL event_is_tracked = XFALSE;        /*is program part of series*/
    XTIME   current_time;
    XTIME   event_start_time;
    XTIME   event_end_time;                /* event end time = event_time + duration */
    XDURATION event_duration = 0;          /* event duration in mili seconds*/
    XLOCATOR_EVENT    event_locator;
    XLOCATOR    locator;
    XDATA       data;
    XBOOL       is_locator_identical = XFALSE;
    XSERIES_NUM event_track_id;
    XLONG   time_diff;

    /*get client id name*/
	if (stat==XSTATUS_OK)
	{
		stat=XCLIENT_FindByName((XUCHAR *)XVOD_PSC_CLIENT_NAME, &xvod_client_id);
	}

    /* get current time */
	if (stat==XSTATUS_OK)
		stat=TDATE_GetCurrent (&current_time);

    /*lock catalog - before first loop*/
	if (stat==XSTATUS_OK){
		cat_lock_stat=XCATALOG_Lock (cat_handle);
	}
	if ((cat_lock_stat !=XSTATUS_OK)&&(stat==XSTATUS_OK)){
		stat=cat_lock_stat;
	}
	/*initilize loop*/
	if (stat==XSTATUS_OK){
		stat=XCATALOG_GetNumItems (cat_handle,&size);
	}
	if (stat==XSTATUS_OK){
        num = (int) size;
        for (i=0;i<num;i++)
        {
			/*get catalog item*/
			if (stat==XSTATUS_OK){
				stat=XCATALOG_GetItem (cat_handle,&prog_handle,i);
			}
			/*get client*/
			if (stat==XSTATUS_OK){
				stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_BOOKING_CLIENT_ID,(XULONG *)&client_id);
			}
			/*if event belongs to series client*/
			if ((stat==XSTATUS_OK)&&
                (client_id == xvod_client_id)){

                /* get event's start time and duration */
				if (stat==XSTATUS_OK){
                    stat = XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_START_TIME,(XULONG *)&(event_start_time.time));
				}
				if (stat==XSTATUS_OK){
                    stat = XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_DURATION,(XULONG *)&event_duration);
				}

                if (stat==XSTATUS_OK){
                    event_end_time = TDATE_Add (event_start_time, event_duration);
                }

                if (stat==XSTATUS_OK){
                    time_diff = TDATE_Diff (current_time, event_end_time);
                }

				/*is flaged as series */
				if (stat==XSTATUS_OK){
                    stat = XCATALOG_GetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_IS_EVENT_TRACKED,&event_is_tracked);
				}

                /* get series id */
                if ( (stat==XSTATUS_OK) && (event_is_tracked)){
                    stat = XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_SERIES_ID,&event_track_id);
				}

                /*get the locator */
				if (stat==XSTATUS_OK){
                    data.data = (XUCHAR*)&event_locator;
                    data.length = sizeof(event_locator);
                    stat = XCATALOG_GetPropData (cat_handle,prog_handle,E_XCATALOG_PROP_LOCATOR_EVENT,&data);
				}

                /* compare resolved locator with found event's locator */
				if (stat==XSTATUS_OK){
                    XMW_LOCATOR_MakeFromLocatorEvent(&event_locator,&locator);
                    stat = XMW_LOCATOR_IsSame (&locator, resolved_locator, &is_locator_identical);
				}
				/*we store all series failed programs*/
                if ((stat == XSTATUS_OK) &&
                    (event_is_tracked) &&
                    (event_track_id == resolved_track_id) &&
                    (!is_locator_identical) &&
                    (time_diff > 0))
                {
                    /* delete the event from catalog */
                    stat = XCATALOG_CommitDeleteItem(cat_handle, prog_handle);
                }
            }/* is event belongs to xvod client */
        }/* end of for loop */
	}/*if status*/

	/*unlock catalog-after loop*/
	if (cat_lock_stat==XSTATUS_OK){
		cat_lock_stat=XCATALOG_Unlock (cat_handle);
	}
	if ((cat_lock_stat !=XSTATUS_OK)&&(stat==XSTATUS_OK)){
		stat=cat_lock_stat;
	}
    return stat;
}


/*---------------------------------------------------------------------------*/
XSTATUS XSERIES_Find (XSERIES_NUM ser_id, XUSHORT *row)
/*!<
  \Description: find row of a specific series
  \Parameters: 
      \- ser_id : series id
      \- row : row of this series in db
  \Returns: 
\*---------------------------------------------------------------------------*/
{

    //XDEBUG_DEFINE_FUNC_INFO_N("XSERIES_Find")

    XSTATUS     xstatus = XSTATUS_OK;
    XSTATUS     cdb_lock_stat = X_ERROR;
    CDBHANDLE*  cdb_handle;
    XCRID_ID    crid_id;
    XCRID_TYPE  crid_type=(XCRID_TYPE) 0;
    E_SER_TYPE  ser_type;


    /* get the cdb handle */
    if (xstatus == XSTATUS_OK){
        xstatus = SERIES_GetDBHandle(&cdb_handle);
    }

    /* Lock the cdb */
    if ( xstatus == XSTATUS_OK){
        cdb_lock_stat = CRIDDB_WriteLock (cdb_handle);
	}
    if ((cdb_lock_stat !=XSTATUS_OK)&&(xstatus == XSTATUS_OK)){
        xstatus = cdb_lock_stat;
	}

    /* Get the series' type */
    if (xstatus == XSTATUS_OK){
        xstatus = SERIES_GetSeriesType(cdb_handle, &ser_type);
    }

    /* convert series to CRID */
    if (xstatus == XSTATUS_OK){
        xstatus = SERIES_ToCrid(ser_id, ser_type, &crid_id, &crid_type);
    }

    /* find the entry in the CRID db */
    if (xstatus == XSTATUS_OK)
        xstatus = CRIDDB_FindByID (cdb_handle, &crid_id);

    /* if found, get its row */
    if ( xstatus == XSTATUS_OK )
    {
        xstatus = XDB_CursorGetRecord(cdb_handle->db_handle, row);
    }

    /* unlock the crid db */
    if (cdb_lock_stat == XSTATUS_OK){
        cdb_lock_stat = CRIDDB_WriteUnlock (cdb_handle);
	}
    if ((cdb_lock_stat != XSTATUS_OK)&&(xstatus == XSTATUS_OK)){
        xstatus = cdb_lock_stat;
	}

    return xstatus;
}

/*---------------------------------------------------------------------------*/
XSTATUS XSERIES_DEBUG_Current(XUSHORT row, XSERIES_STRUCT *ser)
/*!<
  \Description:get properties of current row 
  \Parameters: 
      \- row : row to look for
      \- ser : structure with all parameters
  \Returns: 
\*---------------------------------------------------------------------------*/
{

   //XDEBUG_DEFINE_FUNC_INFO_N("XSERIES_DEBUG_Current")

    XSTATUS xstatus=XSTATUS_OK;
    XSTATUS     cdb_lock_stat = X_ERROR;
    CDBHANDLE*  cdb_handle;
    XCRID_ID	crid;
    XCRID_TYPE	crid_type=(XCRID_TYPE) 0;
    E_SER_TYPE  ser_type=(E_SER_TYPE)0 ;

    /* get the cdb handle */
    if (xstatus == XSTATUS_OK){
        xstatus = SERIES_GetDBHandle(&cdb_handle);
    }

    /* Lock the cdb */
    if ( xstatus == XSTATUS_OK){
        cdb_lock_stat = CRIDDB_WriteLock (cdb_handle);
	}
    if ((cdb_lock_stat !=XSTATUS_OK)&&(xstatus == XSTATUS_OK)){
        xstatus = cdb_lock_stat;
	}

    /* set the cursor to the relevant row */
    if ( xstatus == XSTATUS_OK){
        xstatus = XDB_CursorSetRecord (cdb_handle->db_handle, row);
	}

    /* fill the XSERIES_STRUCT with the series info */
    if ( xstatus == XSTATUS_OK)
    {
        ser->row = row;

        /* get the crid ID and convert it to series_id*/
        if ( xstatus == XSTATUS_OK){
            xstatus = SERIES_GetSeriesID (cdb_handle, &crid);
        }

        /* get the crid ID and convert it to series_id*/
        if ( xstatus == XSTATUS_OK){
            xstatus = SERIES_GetSeriesID (cdb_handle, &crid);
        }
        /* This call converts the crid that was retrieved above to series_id, but the type is garbage
         * That's why we need to get the type again */
        if ( xstatus == XSTATUS_OK){
            xstatus = SERIES_FromCrid (crid, crid_type, &(ser->ser_id), (E_SER_TYPE*)&(ser->ser_type));
        }
        if ( xstatus == XSTATUS_OK){
            xstatus = SERIES_GetSeriesType (cdb_handle, &ser_type);
        }
        if ( xstatus == XSTATUS_OK){
            ser->ser_type = ser_type;
        }

        /* get the booking time */
        if ( xstatus == XSTATUS_OK){
            xstatus = CRIDDB_GetBookingTime (cdb_handle, &(ser->booking_time));
        }

        /* get the expiration time */
        if ( xstatus == XSTATUS_OK){
            xstatus = CRIDDB_GetExpireTime (cdb_handle, &(ser->exp_time));
        }

        /* get the series' bits */
        if ( xstatus == XSTATUS_OK){
            xstatus = SERIES_IsBit (cdb_handle,E_SER_BIT_ACTIVE,&(ser->active));
        }
        if ( xstatus == XSTATUS_OK){
            xstatus = SERIES_IsBit (cdb_handle,E_SER_BIT_RECORD,&(ser->record));
        }
        if ( xstatus == XSTATUS_OK){
            xstatus = SERIES_IsBit (cdb_handle,E_SER_BIT_REMINDER,&(ser->reminder));
        }
        if ( xstatus == XSTATUS_OK){
            xstatus = SERIES_IsBit (cdb_handle,E_SER_BIT_KEEP,&(ser->keep));
        }
        if ( xstatus == XSTATUS_OK){
            xstatus = SERIES_IsBit (cdb_handle,E_SER_BIT_PARENTAL_LOCK,&(ser->parental_lock));
        }
        if ( xstatus == XSTATUS_OK){
            xstatus = SERIES_IsBit (cdb_handle,E_SER_BIT_PARENT_EVENT_VALID,&(ser->parent_event_valid));
        }

        /* get the parent channel key time */
        if ( xstatus == XSTATUS_OK){
            xstatus = CRIDDB_GetParentChannelKey (cdb_handle, &(ser->parent_channel_key));
        }
	}

    /* unlock the crid db */
    if (cdb_lock_stat == XSTATUS_OK){
        cdb_lock_stat = CRIDDB_WriteUnlock (cdb_handle);
	}
    if ((cdb_lock_stat != XSTATUS_OK)&&(xstatus == XSTATUS_OK)){
        xstatus = cdb_lock_stat;
	}

    return xstatus;
}

/*---------------------------------------------------------------------------*/
XSTATUS XSERIES_DEBUG_First (XSERIES_STRUCT *ser)
/*!<
  \Description: set db cursor to point on first series
  \Parameters: 
      \- ser : staructre with series properties
  \Returns: 
\*---------------------------------------------------------------------------*/
{

   //XDEBUG_DEFINE_FUNC_INFO_N("XSERIES_DEBUG_First")

    XSTATUS xstatus = XSTATUS_OK;
    XSTATUS     cdb_lock_stat = X_ERROR;
    CDBHANDLE*  cdb_handle;
    XUSHORT row;

    /* get the cdb handle */
    if (xstatus == XSTATUS_OK){
        xstatus = SERIES_GetDBHandle(&cdb_handle);
    }

    /* Lock the cdb */
    if ( xstatus == XSTATUS_OK){
        cdb_lock_stat = CRIDDB_WriteLock (cdb_handle);
	}
    if ((cdb_lock_stat !=XSTATUS_OK)&&(xstatus == XSTATUS_OK)){
        xstatus = cdb_lock_stat;
	}

    /* get the first entry in the CRID db */
    if (xstatus == XSTATUS_OK){
        xstatus = CRIDDB_First(cdb_handle);
    }

    /* set the cursor to the relevant row */
    if ( xstatus == XSTATUS_OK){
        xstatus = XDB_CursorGetRecord (cdb_handle->db_handle, &row);
	}

    /* Get the row's info */
    if (xstatus == XSTATUS_OK){
        xstatus = XSERIES_DEBUG_Current(row, ser);
    }

    /* unlock the crid db */
    if (cdb_lock_stat == XSTATUS_OK){
        cdb_lock_stat = CRIDDB_WriteUnlock (cdb_handle);
	}
    if ((cdb_lock_stat != XSTATUS_OK)&&(xstatus == XSTATUS_OK)){
        xstatus = cdb_lock_stat;
	}
    return xstatus;
}

/*---------------------------------------------------------------------------*/
XSTATUS XSERIES_DEBUG_Next (XUSHORT row, XSERIES_STRUCT *ser)
/*!<
  \Description: set db cursor to point on next row
  \Parameters: 
      \- row : row of current entry
      \- ser : structure of next series parameters
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	//XDEBUG_DEFINE_FUNC_INFO_N("XSERIES_DEBUG_Next")

    XSTATUS     xstatus=XSTATUS_OK;
    XSTATUS     cdb_lock_stat = X_ERROR;
    CDBHANDLE*  cdb_handle;
    XUSHORT     new_row;

    /* get the cdb handle */
    if (xstatus == XSTATUS_OK){
        xstatus = SERIES_GetDBHandle(&cdb_handle);
    }

    /* Lock the cdb */
    if ( xstatus == XSTATUS_OK){
        cdb_lock_stat = CRIDDB_WriteLock (cdb_handle);
	}
    if ((cdb_lock_stat !=XSTATUS_OK)&&(xstatus == XSTATUS_OK)){
        xstatus = cdb_lock_stat;
	}

    /* set the cursor to the relevant row */
    if ( xstatus == XSTATUS_OK){
        xstatus = XDB_CursorSetRecord (cdb_handle->db_handle, row);
	}

    /* set the cursor to the next entry in CRID db */
    if ( xstatus == XSTATUS_OK){
        xstatus = CRIDDB_Next (cdb_handle);
	}

    /* get the new row */
    if ( xstatus == XSTATUS_OK){
        xstatus = XDB_CursorGetRecord (cdb_handle->db_handle, &new_row);
	}

    /* get the info of the new row */
    if (xstatus == XSTATUS_OK){
        xstatus = XSERIES_DEBUG_Current(new_row, ser);
    }

    /* unlock the crid db */
    if (cdb_lock_stat == XSTATUS_OK){
        cdb_lock_stat = CRIDDB_WriteUnlock (cdb_handle);
	}
    if ((cdb_lock_stat != XSTATUS_OK)&&(xstatus == XSTATUS_OK)){
        xstatus = cdb_lock_stat;
	}

    return xstatus;
}

#ifdef SERIES_CONFIG_CHECK_NEXT_EVENT
/*==========================================================================
this function should be added for hot
here added for compile and testing only
============================================================================*/
PUBFUNC XSTATUS SERIES_IsThisNextEvent (XSERIES_NUM ser_id _in_,/*series id of program*/
				XPROGRAM_ID prog_id,/*program id of the program we check*/
				XBOOL *pIs_next){

	XDEBUG_DEFINE_FUNC(SERIES_IsThisNextEvent)
	XSTATUS stat=XSTATUS_OK;								/*function status*/
	XSTATUS crid_lock_stat=X_ERROR;					/*lock stat-db*/
	XSTATUS psc_lock_stat=X_ERROR;					/*lock stat-db*/
	XPROGRAM_ID next_prog_id=XPROGRAM_ID_ILLEGAL;	/*next event */
	XPROGHANDLE prog_handle;						/*program handle*/
	XTIME current_time;								/*current time*/
	XCATHANDLE cat_handle;							/*catalog handle*/
	CDBHANDLE *cdb_handle;							/*crid db handle*/
	E_SER_TYPE ser_type =(E_SER_TYPE) 0;			/*series type*/
	XCRID_TYPE crid_type=(XCRID_TYPE) 0;							/*crid type*/
	XCRID_ID crid;									/*crid*/

	XDEBUG_APIENTER_2(0u, "(XSERIES_NUM:%d, XPROGRAM_ID:%d)", ser_id, prog_id);

	*pIs_next=XFALSE;
	stat=SERIES_GetFatalError ();
	/*get crid and psc db*/
	if (stat==XSTATUS_OK){
		stat=SERIES_GetDBHandle (&cdb_handle);
	}
	if (stat==XSTATUS_OK){
		stat=SERIES_GetCatalogHandle (&cat_handle);
	}
	/*get current time*/
	if (stat==XSTATUS_OK){
		stat=TDATE_GetCurrent (&current_time);
	}
	/*get series id*/
	if (stat==XSTATUS_OK){
        stat=SERIES_ToCrid (ser_id, ser_type, &crid, &crid_type);
	}
	/*lock crid db and psc db*/
	if (stat==XSTATUS_OK){
		crid_lock_stat=CRIDDB_WriteLock (cdb_handle);
	}
	if ((crid_lock_stat !=XSTATUS_OK)&&(stat==XSTATUS_OK)){
		stat=crid_lock_stat;
	}
	if (stat==XSTATUS_OK){
		psc_lock_stat=XCATALOG_Lock (cat_handle);
	}
	if ((psc_lock_stat !=XSTATUS_OK)&&(stat==XSTATUS_OK)){
		stat=psc_lock_stat;
	}
	if (stat==XSTATUS_OK){
		stat=SERIES_FindNextEvent (ser_id,cat_handle,current_time,XFALSE,XTRUE,&prog_handle);
	}
	if (stat==E_SER_NO_PROGRAM){
		/*very wierd ! how can this program belong to series, and there is no next event for the series?*/
		XDEBUG_LOW_REPORT_2(0u, "ser:0x%x:no next event for series\n",ser_id,stat);
		stat=XSTATUS_OK;
	}
	else if (stat==XSTATUS_OK){
		stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_PROGRAM_ID,&next_prog_id);
		if ((stat==XSTATUS_OK)&&(next_prog_id==prog_id)){
			*pIs_next=XTRUE;
		}
	}

	XDEBUG_LOW_REPORT_5(0u, "ser:0x%x,prog:%d,next:%d,is:%d,stat:0x%x\n",ser_id,prog_id,next_prog_id,(*pIs_next),stat);

	if (psc_lock_stat==XSTATUS_OK){
		psc_lock_stat=XCATALOG_Unlock (cat_handle);
	}
	if ((psc_lock_stat !=XSTATUS_OK)&&(stat==XSTATUS_OK)){
		stat=psc_lock_stat;
	}
	if (crid_lock_stat==XSTATUS_OK){
		crid_lock_stat=CRIDDB_WriteUnlock (cdb_handle);
	}
	if ((crid_lock_stat !=XSTATUS_OK)&&(stat==XSTATUS_OK)){
		stat=crid_lock_stat;
	}
	XDEBUG_APIEXIT_2(0u, "(XSTATUS:%d) _out_:(XBOOL*:%d)", stat, *pIs_next);
	return stat;
}
#endif /*SERIES_CONFIG_CHECK_NEXT_EVENT*/




/*===========================================================================*/
/*								EOF:serbook									 */
/*===========================================================================*/


