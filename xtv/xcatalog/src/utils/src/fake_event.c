/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:	XCATALOG properties util functions.

  ===========================================================================
  VSS file:    $Workfile: fake_event.c $    $Revision: 1 $
  VSS last change:    $Author: ydamari $    $Date: 14/1/07 4:59p $    $Modtime: 14/1/07 4:59p $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xdebug_ng.h"
#include "catalog_common.h"
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
#include "sam.h"
#endif
#include "xtvfsapi.h"
#include "type2str.h"
#include "meta_def.h"
#include "meta_tst.h"
#include "xt_t048.h"
#include "rcm.h"
#include "x37_client.h"
#include "xpush_types.h"
#include "x37_psched.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, CTLG)


/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* Unique channel name for fake events */
#define FAKE_EVENT_CHANNEL_NAME "FE_channel"

/* Unique service list id for event locator */
#ifdef XTVSER_CONFIG_PROJECT_MOR
#define FAKE_EVENT_SVL_ID 0xFE
#else
#define FAKE_EVENT_SVL_ID ASTRA_SVL_ID /* needs to be 2 for validity of locator */
#endif

#define XCATALOG_SAM_CLIENT_ID (14)
/* Unique channel key for event locator */
#define FAKE_EVENT_CHANNEL_KEY 0xFE

/* Default start time of event */
#define FAKE_EVENT_DEFAULT_START_TIME 1281571200		/*20/12/2009*/

/*Default expiration time for PVOD events */
#define FAKE_EVENT_DEFAULT_PVOD_EXP_TIME 1325397600		/*01/01/2012*/

/*Expiration time for PVOD events, in seconds*/
#define FAKE_EVENT_PVOD_EXP_TIME	(365*TD_DAY)			/*365 days*/

/* 24h*60min*60sec*1000ms */
#define  DAY_DURATION_IN_MS	(86400000) 

/* MB per second */
#define FAKE_EVENT_STREAM_MBPS 0.4

/* minimum file duration (in seconds) */
#define MIN_FILE_DURATION (10 * MILI_PER_SEC)

/* file name format is 8.3 */
#define FAKE_EVENT_FILE_NAME_LEN (13)

#define FILE_NAME_PREFIX       "YFE"

#define BYTES_IN_KB 1024
#define BYTES_IN_MB 1024*1024

/* num of events added in each iteration */
#define NUM_EVENTS_ADDED_PER_ITERATION 10

/*default file size in Bytes*/
//#define FAKE_EVENT_DEFAULT_FILE_SIZE 51306496	 // 50MB
//#define FAKE_EVENT_DEFAULT_FILE_SIZE 104857600 //100MB
#define FAKE_EVENT_DEFAULT_FILE_SIZE 419430400 //400MB
//#define FAKE_EVENT_DEFAULT_FILE_SIZE 524288000 //500MB

typedef struct FAKE_EVENTS_IN_QUOTA_
{
	XQUOTA_ID quota_id;				/*quota which will store the fake events*/
	XULONG num_events_to_add;	    /*num of events requested to add*/
	XULONG num_events_added;		/*num of events actually added*/
	XSTATUS status;					/*status != 0 if no more space on disk or ctlg*/
}FAKE_EVENTS_IN_QUOTA;

typedef struct FAKE_EVENT_INFO_
{
	XUCHAR event_name[MW_MAX_EVENT_NAME];
	XUCHAR file_name[FAKE_EVENT_FILE_NAME_LEN];
	XULONG file_size;
	XDURATION duration;
	XQUOTA_ID quota_id;	
}FAKE_EVENT_INFO;

/*array for batch insertion*/
FAKE_EVENTS_IN_QUOTA batch_insertion_array[XQUOTA_MAX_QUOTAS];

static XLOCATOR_EVENT global_fe_locator_event;

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*sequential number for event id in locator event*/  
static XUSHORT fake_event_id_seq = 0;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS IsFreeSpaceInQuota(XQUOTA_ID quota_id, XULONG file_size, XBOOL *is_space_in_quota);
PRVFUNC XSTATUS GetLastFakeRecordLocatorID(XUSHORT * last_fake_event_id);
PRVFUNC XSTATUS CreateFakeFile(_in_out_ char* file_name, _in_out_ XULONG * file_size);
PRVFUNC XSTATUS CreateAndAllocateStreamFile(_in_ char* file_name, _in_out_ XULONG * file_size);
PRVFUNC XSTATUS CreateMDIFiles(char* file_name, XDURATION duration);
PRVFUNC void CreateFakeEventUniqueID(void);
PRVFUNC void CreateLocatorFakeEvent(XLOCATOR_EVENT *locator_event);
PRVFUNC void GetStartTime(XTIME *start_time);
PRVFUNC void GetDuration(_in_ XULONG file_size, _out_ XDURATION * event_duration);
PRVFUNC XSTATUS SetProperties(_in_ XCATHANDLE  cat_handle, 
							  _in_ XPROGHANDLE prog_handle, 
							  _in_ FAKE_EVENT_INFO* fake_event_info);
PRVFUNC XSTATUS SetQuota(_in_ XCATHANDLE  cat_handle,
						 _in_ XPROGHANDLE prog_handle, 
						 _in_ XQUOTA_ID quota_id);
PRVFUNC XSTATUS AssignRcmJobResources(_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
PUBFUNC void XCATALOG_FakeEventInit()
{
	int i;

	/*reset array*/
	for (i=0; i<XQUOTA_MAX_QUOTAS; i++)
	{
		batch_insertion_array[i].quota_id = 0;
		batch_insertion_array[i].num_events_to_add = 0;
		batch_insertion_array[i].num_events_added = 0;
		batch_insertion_array[i].status = X_OK;

	}

    /*create global locator event for comparison. see XCATALOG_IsFakeEvent()*/
    CreateLocatorFakeEvent(&global_fe_locator_event);
}
/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_AddFakeEvent(_in_  XCATHANDLE			 cat_handle,
									  _out_ XPROGHANDLE			 *prog_handle,
                                      _in_out_  XULONG           *file_size,
                                      _in_  XQUOTA_ID            quota_id,
                                      _in_  char*                event_name)
{
    XDEBUG_DEFINE_FUNC(XCATALOG_AddFakeEvent)
    
    XSTATUS status;
	XSTATUS	temp_stat;
	XBOOL	is_lock = XFALSE;
    XLOCATOR_EVENT locator_event;                           /*locator event*/
    XTIME start_time = XTIME_NULL;                          /*start time*/
    XBOOL is_space_in_quota = XFALSE;
    FAKE_EVENT_INFO fake_event_info;
	XUCHAR locator_str[PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";/*locator string (for debug)*/
    XUCHAR start_time_str[20] = "";                         /*start time str (for debug)*/
      
    *prog_handle = XPROGHANDLE_ILLEGAL;

	/*check quota_id validity*/
	XERR_CHECK_RAISE(((quota_id > XQUOTA_ID_DEFAULT) && (quota_id < XQUOTA_MAX_QUOTAS)), status, XSTATUS_OUT_OF_RANGE);

	/*lock the catalog*/
	LOCK_XCATALOG(status, cat_handle, is_lock);	
    XERR_GO(status == XSTATUS_OK);
    
	/*create unique event id (used in locator & names)*/
	CreateFakeEventUniqueID();
    
    /*check if there is space in quota*/
    status = IsFreeSpaceInQuota(quota_id, *file_size, &is_space_in_quota);
    XERR_GO(status == XSTATUS_OK);
   // XERR_CHECK_RAISE((is_space_in_quota == XTRUE), status, X_ERROR); //TBD - need error for this!!!
         
	/*create file*/
	status = CreateFakeFile((char *)(fake_event_info.file_name), file_size);
	XERR_GO(status == XSTATUS_OK);
	XERR_GO(*file_size > 0);
	fake_event_info.file_size = *file_size;
	
	/*create event locator*/
    CreateLocatorFakeEvent(&locator_event);

    /*start time*/
	GetStartTime(&start_time);
  
    /*duration*/
	GetDuration(*file_size, &(fake_event_info.duration));

	/*add item to catalog*/
    status = CATALOG_AddItemInternal(cat_handle, prog_handle, &locator_event, &start_time, fake_event_info.duration, F_XBOOKING_STRATEGY_RECORD, XPVR_RB_HANDLE_ILLEGAL);
    XERR_GO(status == XSTATUS_OK);

	/*copy quota to event_info struct*/
	fake_event_info.quota_id = quota_id;

	/*copy event name*/
	strncpy((char *)fake_event_info.event_name, event_name, FAKE_EVENT_FILE_NAME_LEN);
	
	/*set properties in catalog*/
	status = SetProperties(cat_handle, *prog_handle, &fake_event_info);
	XERR_GO(status == XSTATUS_OK);
	 
	/*create MDI files*/
	CreateMDIFiles((char*)fake_event_info.file_name, fake_event_info.duration);
	XERR_GO(status == XSTATUS_OK);
	
	TYPE2STR_Xtime (start_time, start_time_str);
    TYPE2STR_XlocatorEvent(&locator_event, locator_str);

    XDEBUG_HIGH_REPORT_7(0u, "Fake event added:prog:[%d],name:[%s],locator:[%s],start_time:[%s],quota:[%d],file_name:[%s],file_size(bytes):[%d]",
                    *prog_handle, fake_event_info.event_name ,locator_str, start_time_str, quota_id, fake_event_info.file_name, fake_event_info.file_size);
   
    XDEBUG_EXIT_POINT;
	//TBD - cleanup
	//if set_props/additem failed - delete folder
	//if set_props failed - delete item
	//delte mdi items (included in deleting folder)
    
    /*unlock the catalog*/
    UNLOCK_XCATALOG(temp_stat, cat_handle, is_lock);
	status = (status == XSTATUS_OK) ? temp_stat : status;

    return CATALOG_DEBUG_RETURN (status);
}
/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_AddNumFakeEvents(XQUOTA_ID quota_id, XULONG num_of_events)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_AddNumFakeEvents)

	XSTATUS status = X_OK;
	XMSG msg;
	
	/*check quota_id validity*/
	XERR_CHECK_RAISE(((quota_id > XQUOTA_ID_DEFAULT) && (quota_id < XQUOTA_MAX_QUOTAS)), status, XSTATUS_OUT_OF_RANGE);
	
	batch_insertion_array[quota_id].quota_id = quota_id;
	batch_insertion_array[quota_id].num_events_to_add = num_of_events;
	batch_insertion_array[quota_id].num_events_added = 0;

	XDEBUG_LOW_REPORT_2(0u,"FE_ADD_START: Num of events to add:[%d],quota[%d]",
                         batch_insertion_array[quota_id].num_events_to_add,
						 batch_insertion_array[quota_id].quota_id);   
   	
	/*send message for adding events asynchronously*/
          msg.XCLASS = PSC_MSG_CLASS;
          msg.XTYPE = E_PSC_NOTIFY_INTERNAL_CATALOG_ADD_FAKE_EVENT;
		  msg.CATALOG_MSG_FAKE_EVENT_QUOTA_ID = quota_id ;
	      CATALOG_SendMessage(&msg);

	XDEBUG_EXIT_POINT;
	return(status);
}
/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_SetNumFakeEvents(XULONG numOfPlannerEvents, XULONG numOfPVODEvents)
{
	XDEBUG_DEFINE_FUNC(SetNumFakeEvents)
	XSTATUS status = X_OK;
	
	XDEBUG_WARNING_0(0u, "Do not call this function");	

	status = XCATALOG_AddNumFakeEvents(XQUOTA_ID_USER, numOfPlannerEvents);
	XERR_GO(status == XSTATUS_OK);

	status = XCATALOG_AddNumFakeEvents(XQUOTA_ID_NETWORK, numOfPVODEvents);
	XERR_GO(status == XSTATUS_OK);
	
	XDEBUG_EXIT_POINT;
	return status;
}
/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_IsFakeEvent(_in_ XCATHANDLE			cat_handle,
									 _in_ XPROGHANDLE			prog_handle,
                                     _out_ XBOOL *is_fake_event)
{
    XDEBUG_DEFINE_FUNC(IsFakeEvent)
    XSTATUS status = X_OK;
    XLOCATOR_EVENT event_ref;
    XBOOL is_same_service = XFALSE;
    
    *is_fake_event = XFALSE;
    
    status = CATALOG_GetEventRef (cat_handle, prog_handle, &event_ref);
    XERR_GO(status == XSTATUS_OK);

    status = XMW_LOCATOR_IsSameService(&event_ref, &global_fe_locator_event, &is_same_service);
    XERR_GO(status == XSTATUS_OK);
    XJMP_GO_S(is_same_service == XTRUE);
    *is_fake_event = XTRUE;
    
    XDEBUG_EXIT_POINT;
    return status;
}
/*===========================================================================*/
PUBFUNC void XCATALOG_AddFakeEventAsync(XQUOTA_ID quota_id)
{
    XDEBUG_DEFINE_FUNC(AddFakeEventAsync)
    
    XSTATUS status = X_OK;
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
    XSTATUS	temp_stat;
	XBOOL	is_lock = XFALSE;
	XPROGHANDLE prog_handle = XPROGRAM_ID_ILLEGAL;
    XULONG file_size;
    XMSG msg;
    int i;
    
    status = CATALOG_GetInternalHandle(&cat_handle);
	XERR_GO_P(status, XSTATUS_OK); 

	/*lock the catalog*/
    LOCK_XCATALOG(status, cat_handle, is_lock);	
    XERR_GO(status == XSTATUS_OK);

    
	for(i=0; (i<NUM_EVENTS_ADDED_PER_ITERATION) && (batch_insertion_array[quota_id].status == X_OK); i++)
	{
        if (batch_insertion_array[quota_id].num_events_added < batch_insertion_array[quota_id].num_events_to_add)
        {
			 /*reset file size*/ 
			 file_size = FAKE_EVENT_DEFAULT_FILE_SIZE;
				
			 /*add fake event*/
             batch_insertion_array[quota_id].status = XCATALOG_AddFakeEvent(cat_handle, &prog_handle, &file_size, quota_id, "");

			if (batch_insertion_array[quota_id].status == X_OK)
			{
				batch_insertion_array[quota_id].num_events_added++;
			}
        }
        else
        {
            batch_insertion_array[quota_id].status = X_ERROR;
		} 
	} /*for*/ 
	
    /*unlock the catalog*/
    UNLOCK_XCATALOG(temp_stat, cat_handle, is_lock);
	status = (status == XSTATUS_OK) ? temp_stat : status;
       
	/*send message if there were no errors & there are still more events to add*/
	if (batch_insertion_array[quota_id].status == X_OK)
	{
		 /*send message for adding more events*/
          msg.XCLASS = PSC_MSG_CLASS;
          msg.XTYPE = E_PSC_NOTIFY_INTERNAL_CATALOG_ADD_FAKE_EVENT;
		  msg.CATALOG_MSG_FAKE_EVENT_QUOTA_ID = quota_id ;
	      CATALOG_SendMessage(&msg);
	}
	
	if ((status != X_OK) ||
		(batch_insertion_array[quota_id].status != X_OK) ||
		(batch_insertion_array[quota_id].num_events_added == batch_insertion_array[quota_id].num_events_to_add))
	{          
		XDEBUG_LOW_REPORT_3(0u,"FE_ADD_END: Num of events added:[%d],quota[%d],status:[%d]",
                         batch_insertion_array[quota_id].num_events_added,
						 batch_insertion_array[quota_id].quota_id,
						 status);
	}

	XDEBUG_EXIT_POINT;
}

/*============================================================================
                  PRIVATE FUNCTIONS
=============================================================================*/

PRVFUNC XSTATUS GetLastFakeRecordLocatorID(_out_ XUSHORT * last_fake_event_id)
{
    XDEBUG_DEFINE_FUNC(GetLastFakeRecordLocatorID)

    XSTATUS status;
	XSTATUS	temp_stat;
	XBOOL	is_lock = XFALSE;
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
  	XULONG num_items = 0;                           /*num of items in catalog*/
    int i = 0;
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;  /*prog handle*/
    XLOCATOR_EVENT event_ref;                       /*locator event*/
	MW_EVENT_REF mw_event_ref;
	XBOOL dummy;
       
    *last_fake_event_id = 0;

    /*get Catalog handle*/
	status = CATALOG_GetInternalHandle(&cat_handle); 
    XERR_GO(status == XSTATUS_OK);

	/*lock the catalog*/
    LOCK_XCATALOG(status, cat_handle, is_lock);	
    XERR_GO(status == XSTATUS_OK);

    status = XCATALOG_GetNumItems(cat_handle, &num_items);
    XERR_GO(status == XSTATUS_OK);
    
    for (i=0; i < num_items; i++)
    {
        status = XCATALOG_GetItem (cat_handle, &prog_handle, i);
        XERR_GO(status == XSTATUS_OK);

        status = CATALOG_GetEventRef(cat_handle, prog_handle, &event_ref);
        XERR_GO(status == XSTATUS_OK);

		XMW_LOCATOR_EVENT_Read(&event_ref, &dummy, &mw_event_ref);

#ifdef XTVSER_CONFIG_PROJECT_MOR
		 if(mw_event_ref.transport_stream_id == FAKE_EVENT_CHANNEL_KEY)
#else 
		 if(mw_event_ref.service_ref.channel_key == FAKE_EVENT_CHANNEL_KEY) 
#endif
		 {
			 if(mw_event_ref.event_id > *last_fake_event_id)
			 {            
				 *last_fake_event_id = mw_event_ref.event_id;
			 }
		 }
           
    }/*end for*/ 

    XDEBUG_EXIT_POINT;
    
    /*unlock the catalog*/
    UNLOCK_XCATALOG(temp_stat, cat_handle, is_lock);
	status = (status == XSTATUS_OK) ? temp_stat : status;
       
    return status;
}

/*===========================================================================*/
PRVFUNC void CreateFakeEventUniqueID(void)
{
	XDEBUG_DEFINE_FUNC(CreateFakeEventUniqueID)

	XSTATUS status = XSTATUS_OK;      /*function status*/
	static XBOOL isFirst = XTRUE;     /*indicates whether this is the first event added in the lifetime of the image */
	XUSHORT last_fake_event_id = 0;
	
    /*find latest locator event id, only if this is the first time*/
    if (isFirst == XTRUE)
    {
        status = GetLastFakeRecordLocatorID(&last_fake_event_id);
        XERR_GO(status == XSTATUS_OK);

        /*increment fake event id sequential number*/
        fake_event_id_seq = last_fake_event_id+1;
        
        /*reset isFirst to false*/
        isFirst = XFALSE;      
    }
    else 
    {
        fake_event_id_seq++;
    }

	XDEBUG_EXIT_POINT;
	//wht to do if status error???
}
/*===========================================================================*/

PRVFUNC XSTATUS IsFreeSpaceInQuota(XQUOTA_ID quota_id, XULONG file_size, XBOOL *is_space_in_quota)
{
    XDEBUG_DEFINE_FUNC(IsFreeSpaceInQuota)
    XSTATUS status = XSTATUS_OK;      /*function status*/
    static XULONG free_size_in_quota;
    static XBOOL	Flg;

	/*no need to get the quota free size eveytime */
	if (Flg!= XTRUE) {
	    status = XQUOTA_GetFreeSizeInKB(quota_id, &free_size_in_quota);
	    XERR_GO(status == XSTATUS_OK);
	    Flg= XTRUE;
    }

    /*convert file_size into KB*/
    file_size = file_size/BYTES_IN_KB;

    free_size_in_quota = (free_size_in_quota-(file_size/BYTES_IN_KB));
	
    *is_space_in_quota = XFALSE;
        
    if (file_size < free_size_in_quota)
    {
        *is_space_in_quota = XTRUE;
    }

    XDEBUG_EXIT_POINT;
    return status;
}
/*===========================================================================*/   
PRVFUNC void CreateLocatorFakeEvent(XLOCATOR_EVENT *locator_event)
{
	MW_EVENT_REF mw_event_ref;

	memset (&mw_event_ref,0,sizeof(MW_EVENT_REF));

#ifdef XTVSER_CONFIG_PROJECT_MOR
	mw_event_ref.service_id = FAKE_EVENT_SVL_ID;
	mw_event_ref.transport_stream_id = FAKE_EVENT_CHANNEL_KEY;
	mw_event_ref.original_network_id = FAKE_EVENT_CHANNEL_KEY;
#else
	mw_event_ref.service_ref.channel_key = FAKE_EVENT_CHANNEL_KEY;
	mw_event_ref.service_ref.svl_id = FAKE_EVENT_SVL_ID;
	mw_event_ref.service_ref.flags = XLOCATOR_FLAGS_NONE;
#endif
	
	mw_event_ref.event_id = fake_event_id_seq;
	
	XMW_LOCATOR_EVENT_Make(XTRUE, mw_event_ref, locator_event);
}
/*===========================================================================*/
PRVFUNC void GetStartTime(XTIME *start_time)
{
	XDEBUG_DEFINE_FUNC(GetStartTime)

    XSTATUS status = XSTATUS_OK;                  /*function status*/
	XTIME current_time = XTIME_NULL;   			  /*current time*/
	
    status = TDATE_GetCurrent(&current_time);
    
    /*if time is available - set time to yesterday*/
    if (status == X_OK)
    {
        *start_time = TDATE_Add(current_time, (0-DAY_DURATION_IN_MS));
    }
    /*otherwise - set default time*/
    else 
    {
        start_time->milli = 0;
        start_time->time = FAKE_EVENT_DEFAULT_START_TIME;
    } 
}
/*===========================================================================*/
PRVFUNC void GetDuration(_in_ XULONG file_size, _out_ XDURATION * event_duration)
{
	XULONG file_size_in_mb = 0;                             /*size of file in MB*/
	
    file_size_in_mb = (file_size)/(BYTES_IN_MB);
    *event_duration = ((file_size_in_mb)/(FAKE_EVENT_STREAM_MBPS)) * MILI_PER_SEC;
    
    if (*event_duration < MIN_FILE_DURATION)
    {
        *event_duration = MIN_FILE_DURATION+1;
    }
}
/*===========================================================================*/
PRVFUNC XSTATUS SetProperties(_in_ XCATHANDLE  cat_handle, 
							  _in_ XPROGHANDLE prog_handle, 
							  _in_ FAKE_EVENT_INFO* fake_event_info)
{
	XDEBUG_DEFINE_FUNC(SetProperties)

    XSTATUS status;
	XSTATUS	temp_stat;
	XBOOL	is_lock = XFALSE;
	XUCHAR fake_event_synopsis[MW_MAX_EVENT_SYNOPSIS];  /*synopsis*/
   
	/*lock the catalog*/
    LOCK_XCATALOG(status, cat_handle, is_lock);	
    XERR_GO(status == XSTATUS_OK);
		
    /*set manual recording - in order to avoid adding this event to xsems*/
    status = CATALOG_SetPropBooleanInternal (cat_handle, prog_handle, E_XCATALOG_PROP_MANUAL_RECORD, XTRUE, XTRUE);
    XERR_GO(status == XSTATUS_OK);
    
    /*event name*/
    /*if event name is not set, will be e.g. FE_<num> (num = locator's event_id)*/
    if (fake_event_info->event_name[0] == '\0')
    {
         sprintf((char *)(fake_event_info->event_name), "FE_%d", fake_event_id_seq);
    }
          
    status = XCATALOG_SetPropString(cat_handle, prog_handle, E_XCATALOG_PROP_EVENT_NAME,(XUCHAR*)fake_event_info->event_name);
    XERR_GO(status == XSTATUS_OK);

    /*channel name*/
    status = XCATALOG_SetPropString(cat_handle, prog_handle, E_XCATALOG_PROP_CHANNEL_NAME, (XUCHAR*)FAKE_EVENT_CHANNEL_NAME);
    XERR_GO(status == XSTATUS_OK);

    /*synopsis*/
    sprintf((char *)fake_event_synopsis, "Fake event #%d. Cannot view this event", fake_event_id_seq);
    status = XCATALOG_SetPropString(cat_handle, prog_handle, E_XCATALOG_PROP_EXT_EVENT_DESCR, fake_event_synopsis);
    XERR_GO(status == XSTATUS_OK);

    /*event status*/
    status = XCATALOG_SetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_EVENT_STATUS, E_XEVENT_STAT_RECORDED);
    XERR_GO(status == XSTATUS_OK);//tbd - check what are the haslacoht of this!!!!

    /*booking status*/
    status = XCATALOG_SetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_RECORD_BOOKING_STATUS, E_XRECORD_BOOKING_STATUS_ENDED);
    XERR_GO(status == XSTATUS_OK);
        
    /*real duration*/
    status = XCATALOG_SetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_DURATION_REAL, fake_event_info->duration);
    XERR_GO(status == XSTATUS_OK);
    
    /*file name*/
    status = XCATALOG_SetPropString (cat_handle, prog_handle, E_XCATALOG_PROP_FILE_NAME, fake_event_info->file_name);
    XERR_GO(status == XSTATUS_OK);

    /*file size in kb*/
    status = XCATALOG_SetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_PROGRAM_SIZE_KB, (fake_event_info->file_size)/BYTES_IN_KB);
    XERR_GO(status == XSTATUS_OK);
 
    status = XCATALOG_SetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, E_INTERNAL_REC_RECORDED);
    XERR_GO(status == XSTATUS_OK);

    status = XCATALOG_SetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_RECORD_REASON, E_XREC_ERR_REASON_OK);
    XERR_GO(status == XSTATUS_OK);
    
    /*finish process - before setting quota & assigning job in RCM, because we do not want the event to be TEMP*/
	status = XCATALOG_FinishProcess (cat_handle,prog_handle, XTRUE);
	XERR_GO(status == XSTATUS_OK);

    /*remove manual recording flag*/
    status = CATALOG_SetPropBooleanInternal (cat_handle, prog_handle, E_XCATALOG_PROP_MANUAL_RECORD, XFALSE, XTRUE);
    XERR_GO(status == XSTATUS_OK);

    status = AssignRcmJobResources(cat_handle, prog_handle);
    XERR_GO(status == XSTATUS_OK);
   
    /*set quota after assigning job resources in RCM*/
	status = SetQuota(cat_handle, prog_handle, fake_event_info->quota_id);
	XERR_GO(status == XSTATUS_OK);
	
    XDEBUG_HIGH_REPORT_5(0u, "prog:[%d],name:[%s],quota:[%d],file_name:[%s],file_size(MB):[%d]",
                    prog_handle, fake_event_info->event_name, fake_event_info->quota_id, 
					fake_event_info->file_name, fake_event_info->file_size);

	XDEBUG_EXIT_POINT;

	/*unlock the catalog*/
    UNLOCK_XCATALOG(temp_stat, cat_handle, is_lock);
	status = (status == XSTATUS_OK) ? temp_stat : status;
       
	return status;
}
/*===========================================================================*/
PRVFUNC XSTATUS CreateMDIFiles(char* file_name, XDURATION duration)
{
	XDEBUG_DEFINE_FUNC(CreateMDIFiles)

	XSTATUS status = XSTATUS_OK;

	META_TIME mt_duration;

	XI64SetLong((XI64*)&mt_duration, 0x0L, duration);
	
	status = (META_STATUS)MetaTstCreateRecForGetDuration ((META_FILE_DIR)file_name, mt_duration);
	XERR_GO(status == XSTATUS_OK);

	XDEBUG_EXIT_POINT;
	return status;
}
/*===========================================================================*/
PRVFUNC XSTATUS SetQuota(_in_ XCATHANDLE  cat_handle,
						 _in_ XPROGHANDLE prog_handle, 
						 _in_ XQUOTA_ID quota_id)
{
	XDEBUG_DEFINE_FUNC(SetQuota)
	
	XSTATUS status = XSTATUS_OK;
	XTIME pvod_exp_time = XTIME_NULL;     /*pvod expiration time*/
	XTIME current_time = XTIME_NULL;
    XCLIENT_ID client_id = XCLIENT_ILLEGAL_ID;
	
	switch (quota_id) {
	case XQUOTA_ID_NETWORK:
        /* for Anytime filter*/
        status = XCATALOG_SetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_PLANNER_FLAGS, F_XPLANNER_FLAGS_ON_DEMAND_PLANNER);
        XERR_GO(status == XSTATUS_OK);

        /*PVOD expiration policy*/
        status = XCATALOG_SetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_EXPIRATION_POLICY, F_XEXPIRATION_POLICY_PVOD);
        XERR_GO(status == XSTATUS_OK);

        status = XCATALOG_SetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_IN_PVOD_EXPIRY_WINDOW, XTRUE);
        XERR_GO(status == XSTATUS_OK);

        /*PVOD expiration time*/
        current_time.milli = 0;
        current_time.time = 0;
        
        status = TDATE_GetCurrent(&current_time);
                        
        /*if time is available - set pvod exp time to 'FAKE_EVENT_PVOD_EXP_TIME' days from today*/
		if (status == X_OK)
		{
            pvod_exp_time.time = current_time.time + FAKE_EVENT_PVOD_EXP_TIME;
        }
        /*otherwise - set PVOD exp time*/
        else 
        {
            pvod_exp_time.milli = 0;
            pvod_exp_time.time = FAKE_EVENT_DEFAULT_PVOD_EXP_TIME;
            status = X_OK;
        }

        status = XCATALOG_SetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_EXPIRATION_TIME, pvod_exp_time.time);
        XERR_GO(status == XSTATUS_OK);

        status = XCATALOG_SetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_PVOD_EXPIRATION_TIME, pvod_exp_time.time);
        XERR_GO(status == XSTATUS_OK);
		
#ifdef E_XCATALOG_PROP_HEADEND_PVOD_EXPIRATION_TIME 
        status = XCATALOG_SetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_HEADEND_PVOD_EXPIRATION_TIME, pvod_exp_time.time);
        XERR_GO(status == XSTATUS_OK);
#endif /*E_XCATALOG_PROP_HEADEND_PVOD_EXPIRATION_TIME*/

        status = XCLIENT_FindByName(XPUSH_XCLIENT_NAME, &client_id);             
        XERR_GO(status == XSTATUS_OK);

        status = XCATALOG_SetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_BOOKING_CLIENT_ID, client_id);
        XERR_GO(status == XSTATUS_OK);
        		
		break;

	case XQUOTA_ID_USER:
		/*user events should be 'keep'*/

        status = CATALOG_SetPropBooleanInternal (cat_handle, prog_handle, E_XCATALOG_PROP_KEEP, XTRUE, XFALSE);
        XERR_GO(status == XSTATUS_OK);
		
		break;
	
	default:

		/*no default value for quota because it will mess-up the batch-insertion array*/
		XDEBUG_ERROR_1(0u,"NO such quota", quota_id);
		XDEBUG_ASSERT_ZERO("NO such quota");
		
		break;
	}

    status = XCATALOG_SetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_DISK_QUOTA_ID, quota_id);
    XERR_GO(status == XSTATUS_OK);

	XDEBUG_EXIT_POINT;
	return status;
}        
/*===========================================================================*/
PRVFUNC XSTATUS AssignRcmJobResources(_in_ XCATHANDLE  cat_handle,
						              _in_ XPROGHANDLE prog_handle)
{
    XDEBUG_DEFINE_FUNC(AssignRcmJobResources)
	
	XSTATUS status = XSTATUS_OK;
    XPROGRAM_ID    prog_id = XPROGRAM_ID_ILLEGAL;			/*program id*/
    XRCM_JOB_HANDLE    rcm_job_handle;                      /*job handle*/
    RCM_RESOURCE_USES_ASSIGNMENT_SET	rcm_resource_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		rcm_request_status;
	RCM_JOB_FAIL_REASON_INFO			rcm_fail_reason;
    
    status = XCATALOG_GetProgramId(cat_handle, prog_handle, &prog_id);
    XERR_GO(status == XSTATUS_OK);

	status = XRCM_GetRecordJobByProgId(prog_id,&rcm_job_handle);
    XERR_GO(status == XSTATUS_OK);

    status = RCM_AssignJobResources(rcm_job_handle, &rcm_resource_assignment, &rcm_request_status, &rcm_fail_reason);
    XERR_GO(status == XSTATUS_OK);
    
    XDEBUG_EXIT_POINT;
	return status;
}
/*===========================================================================*/
PRVFUNC XSTATUS CreateFakeFile(_in_out_ char* file_name, _in_out_ XULONG * file_size)
{
    XDEBUG_DEFINE_FUNC(CreateFakeFile)

    XSTATUS stat = XSTATUS_OK;                      /*function status*/
    char dir_name[FAKE_EVENT_FILE_NAME_LEN+6];	    /*folder name*/
#ifdef XTVSER_CONFIG_PROJECT_MOR
    XLOCATOR_FILE	file_locator;
    XCDATA			xcdata_file_name;
#else
    int file_stat = XSTATUS_OK;                     /*status for open/close file*/   
    XBOOL is_exist;
#endif
	   
	XERR_CHECK_RAISE((*file_size>0), stat, XSTATUS_INVALID_PARAMS);

    /*folder name*/
    sprintf((char *)file_name, "%s%d", FILE_NAME_PREFIX, fake_event_id_seq);
    file_name[FAKE_EVENT_FILE_NAME_LEN-1] = '\0';

    /*might need to change this define to OTV*/
#ifdef XTVSER_CONFIG_PROJECT_MOR
    
    strcpy (dir_name, file_name);
    xcdata_file_name.data = dir_name;
	xcdata_file_name.length = strlen((char *)dir_name);
	
	stat = XMW_LOCATOR_FILE_Make(&xcdata_file_name, XFILE_OPEN_MODE_LINEAR_APPEND, &file_locator);
    XERR_GO(stat == XSTATUS_OK);

    stat = XMW_PROGRAM_Create (&file_locator);
    XERR_GO(stat == XSTATUS_OK);
#else 
    /*for OTV*/
   	stat = PANEL_IsFileExist((XUCHAR*)file_name, &is_exist);
	XERR_GO(stat == XSTATUS_OK);
	XERR_CHECK_RAISE((is_exist == XFALSE), stat, XSTATUS_ALREADY_EXIST);

	/*create directory*/
	strcpy (dir_name,  "/hdd0/");
	strcat (dir_name, file_name);

	file_stat = o_file_open ( dir_name, 
		OTV_O_CREAT | OTV_O_TRUNC | OTV_O_STREAM, 
		STREAM_FLAG | OTV_WORLD_READ_WRITE_PERMISSION,
		0xFFFFFFFF);
	XERR_CHECK_RAISE((file_stat >= 0), stat, XSTATUS_ERROR);
	
	file_stat = o_fh_close(file_stat); 
#endif

    /*create stream file*/
	stat = CreateAndAllocateStreamFile(file_name, file_size);
	XERR_GO(stat == XSTATUS_OK);
	
    XDEBUG_EXIT_POINT; 
	//TBD - delete folder if failed!!!
    return stat;
}
/*===========================================================================*/
PRVFUNC XSTATUS CreateAndAllocateStreamFile(_in_ char* file_name, _in_out_ XULONG * file_size)
{
    XDEBUG_DEFINE_FUNC(CreateAndAllocateStreamFile)

    XSTATUS stat = XSTATUS_OK;
    int file_stat = XSTATUS_OK;                   /*status for open/close file*/
    char file_name_str[FAKE_EVENT_FILE_NAME_LEN*2]; /*stream file name*/
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
    samFileHandle       handle;
    SAMXTVFSFileStatus  file_info;
#else
    xtvfsFile handle;                               /*file handle*/
    XTVFSFileStatus file_info;                    /*file info*/
#endif
	LBA lba;                                      /*dummy*/
    XLONG cluster_size = 0;                       /*cluster size*/
    XI64 x_size;                                  /*size in xi64 format*/
    XI64 x_sub_size;                              /*sub size in x64 format*/
    XLONG high;                                   /*for xi64 func*/

    /*stream file under folder e.g. "YFE_1234\YFE_1234.str"*/
	strncpy((char*)file_name_str, (char*)file_name, FAKE_EVENT_FILE_NAME_LEN);
	strcat((char*)file_name_str, "\\");
	strcat((char*)file_name_str, (char*)file_name);
	strcat(file_name_str, ".STR");

#ifdef  XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
    file_stat = SAM_Open(XCATALOG_SAM_CLIENT_ID, file_name_str, SAM_MODE_RDWR | SAM_MODE_CREATE | SAM_MODE_VFS, 0, &handle);
#else
    file_stat = XTVFS_Open(file_name_str, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS, 0, &handle); 
#endif
    
    if (file_stat != X_OK)
    { 
		*file_size = 0;
        stat = XSTATUS_FILE_OPEN_FAIL;
        XERR_GO(0);
	}
 #ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
   stat = SAM_Stat(XCATALOG_SAM_CLIENT_ID, file_name_str, &file_info);
 #else
   stat = XTVFS_stat(file_name_str, &file_info);
 #endif
   XERR_GO(stat == XSTATUS_OK);
   cluster_size = file_info.st_blksize;
   XERR_GO(cluster_size > 0);
  
   /* round file_size to be multiple of xtvfs allocation unit (cluster_size)*/
   *file_size = (*file_size)/(cluster_size);
   *file_size = (*file_size)*(cluster_size);
            
   /*minimum size of file = 2 clusters*/
   if ((*file_size) < 2*cluster_size)
   {
       *file_size = 2*cluster_size;
   }
      
    /*allocate file */   
    /*convert size into XI64*/
    XI64SetLong(&x_size, 0, *file_size);

    while ((!XI64Equal0(&x_size)) && (stat == X_OK))
    {
        XI64Set(&x_sub_size, &x_size);
		stat = XTVFS_GetFreeContiguousBlocks(handle, &x_sub_size, &lba, 0);
		XI64Sub(&x_size, &x_size, &x_sub_size);
    }
   
    /*get file size and convert to long*/
#ifdef  XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
    stat = SAM_GetSize(XCATALOG_SAM_CLIENT_ID,handle,&x_size);
#else
    stat = XTVFS_GetSize(handle,&x_size);
#endif
       
    /*if size is non-zero*/
    if ((stat == X_OK) && (XI64Equal0(&x_size) == XFALSE))
    {
        XI64GetLong(&x_size, &high, file_size);
    }
    else
    { 
        *file_size = 0;
        stat = X_ERROR;//TBD: need better error status
    }
    
    /*close file*/
    if (file_stat == X_OK)
    {    
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
    file_stat = SAM_Close( XCATALOG_SAM_CLIENT_ID, handle);
#else
        file_stat = XTVFS_Close(handle);
#endif
        stat = file_stat | stat;
    }

    XDEBUG_EXIT_POINT; 
	//TBD - delete file if failed!!!
    return stat;
}


