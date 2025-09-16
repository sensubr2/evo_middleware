/*****************************************************************************\
  Copyright (C) 2013  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
     


  ===========================================================================
   File name: xapp_series.c   Author: XTV_QC Date: 23/04/13

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include"xapp.h"
#include <stdio.h>
#include "xapp_series.h"



DVB_EVENT_REF dvb_event_ref;

 XCATHANDLE XAPP_CTLG_BookSeries( _in_  XUSHORT channel_key,_in_  XTIME                 time,                             
                               _in_  XBOOKING_STRATEGY     strategy,
                             _out_ XPROGHANDLE         * prog_handle ,
                             _in_ XBOOL is_hd)
{
   XSTATUS status=X_ERROR;
   XCATHANDLE cat_handle;
   MWARE_SERVICE_REF service_ref;
   MW_EVENT_REF event_ref;
   MWARE_TIME			m_time;
   XBOOL				is_ppv;
   XUCHAR 				service_name [MAX_SERVICE_NAME] ;
   MWARE_EVENT_INFO	event_info ;
   XPROGRAM_ID			prog_id;
   MWARE_PF		present_following;
   XLOCATOR_EVENT	   event;

	status = XAPP_GetCatalog ( &cat_handle ) ; 
	
	status = XAPP_SCHED_GetServiceRef ( channel_key , &service_ref ) ; 
	m_time.time = time.time ;
	m_time.milli = time.milli ;
	
	status = XAPP_SCHED_GetEventInfo( &service_ref,
								      &m_time,
								      E_MWARE_PF_PRESENT,
								      &event_info ) ;
	    
	time.time  = event_info.startTime.time ;
	time.milli = event_info.startTime.milli ;

	status = MW_EVENT_REF_WRAPPER ( service_ref, time, event_info.eventId, &event_ref ) ;
	  
	status = XMW_LOCATOR_EVENT_Make ( XTRUE, event_ref,&event ) ;

	  dvb_event_ref.event_id=event_info.eventId;
	  dvb_event_ref.service_id=service_ref.service_id;
	  dvb_event_ref.transport_stream_id=service_ref.transport_id;
	  dvb_event_ref.original_network_id=service_ref.network_id;

//	status = XMW_LOCATOR_MakeEvent ( XTRUE, event_ref,&xloc ) ;
	
	//status = XMW_LOCATOR_EVENT_Make ( XFALSE, event_ref,&xloc ) ;
    status = XCATALOG_AddItem(cat_handle,prog_handle,&event,&time,event_info.duration * 1000,strategy);
   printf("\nthe return status of XCATALOG_AddItem=%d\n",status);
	
	/* get the program ID */
	status = XAPP_CTLG_GetPropNumber ( *prog_handle , E_XCATALOG_PROP_PROGRAM_ID, &prog_id);
    	
	/*Set the recent title */
    status = XAPP_CTLG_SetPropString ( *prog_handle, E_XCATALOG_PROP_EVENT_NAME, event_info.eventName);
     
	/* set the service name*/
	status = XAPP_SCHED_GetServiceName	( &service_ref, service_name );
	
	status = XAPP_CTLG_SetPropString ( *prog_handle, E_XCATALOG_PROP_CHANNEL_NAME, service_name);
     
	/*Set the INFO_AVAILABLE flag*/
	status = XAPP_CTLG_SetPropBool ( *prog_handle , E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE, XTRUE);
	  
	/* Check if it is a PPV event. If so - set E_XCATALOG_PROP_IPPV to true */
	m_time.time = event_info.startTime.time ;
	m_time.milli = event_info.startTime.milli ;

	status = XAPP_SCHED_IsEventPPV ( &service_ref, &m_time, E_MWARE_PF_PRESENT, &is_ppv ) ;
	
	status = XAPP_CTLG_SetPropBool ( *prog_handle , E_XCATALOG_PROP_IPPV , is_ppv ) ;
	
	status = XAPP_CTLG_SetPropNumber (*prog_handle, E_XCATALOG_PROP_PRIORITY, 5 ) ;	
	  
	status = XAPP_CTLG_GetPropNumber (*prog_handle, E_XCATALOG_PROP_PRIORITY,&is_hd);
	  
	//added by snigdha
	status = XAPP_CTLG_SetPropNumber (*prog_handle, E_XCATALOG_PROP_BOOKING_TYPE,F_XBOOKING_TYPE_SERIES|F_XBOOKING_TYPE_RECURRING);

	
	/* set HD SD flag */

	if (is_hd)
	{
		status = XAPP_CTLG_SetPropNumber ( *prog_handle ,E_XCATALOG_PROP_STREAM_DEFINITION_TYPE, (XULONG) XSTREAM_DEFINITION_TYPE_VIDEO_HD);
	}
	else
	{
		status = XAPP_CTLG_SetPropNumber ( *prog_handle ,E_XCATALOG_PROP_STREAM_DEFINITION_TYPE, (XULONG) XSTREAM_DEFINITION_TYPE_VIDEO_SD);
	}
	/* check conflicts */

	status = XAPP_CTLG_GetPropNumber ( *prog_handle ,E_XCATALOG_PROP_STREAM_DEFINITION_TYPE, &is_hd);
	
	return cat_handle;
}
XSTATUS Droid_SignupCreateSignupProperties(XTV_SIGNUP_PROP * signup_prop,_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle )
{
     XSTATUS 		xstatus = XSTATUS_OK;
	 CRID_INFO       crid_info   = {0};
	 
	 XUSHORT		 length 		 = 0;
     switch(signup_prop->collection_type)
        {
            case XTV_COLLECTION_TYPE_SERIES:
                signup_prop->signup_prop_type           = (F_XBOOKING_TYPE_SERIES | F_XBOOKING_TYPE_RECURRING);
                signup_prop->disk_quota_type            = XQUOTA_ID_USER;
                signup_prop->deletion_action            = E_XSIGNUP_DELETION_ACTION_BOOKED;
                signup_prop->booking_deletion_criteria  = F_XSIGNUP_BOOKING_DELETION_CRITERIA_FAILED;
                signup_prop->signup_visibility_flag     = F_XSIGNUP_VISIBILITY_FLAGS_PRIORITIZER;
                signup_prop->planner_visibility_flag    = E_XPLANNER_VISIBILITY_NONE;
                signup_prop->booking_play_flag          = F_XPLANNER_FLAGS_PLANNER;
                signup_prop->booking_strategy           = F_XBOOKING_STRATEGY_RECORD;
                signup_prop->num_content                = MAX_NUM_CONTENT_ALL;
                signup_prop->dont_book_critereia        = F_XSIGNUP_DONT_BOOK_CRITERIA_IF_SUPPRESS;
				if(xstatus == XSTATUS_OK && program_handle != XPROGHANDLE_ILLEGAL)
                {
                    xstatus = Droid_GetXTVEventCridInfo(catalog_handle, program_handle, &crid_info);
				
                }
                if(xstatus == XSTATUS_OK)
                {
                    signup_prop->group_id           = crid_info.series_id;
                    /*In case of Series Engine need to set expiry date 0 and XTV will take correct Expiry date from Core */
                    signup_prop->collection_exp_date    = 0;

                    
                   // xstatus= XCATALOG_GetPropData(catalog_handle,program_handle,E_XCATALOG_PROP_LOCATOR_EVENT,&(signup_prop->locator));
                    length  = MW_MAX_EVENT_NAME;
                    /* we store the event name as it is in signup collection property & group name parsing will be done at
                                     the time of retrival*/
                   
       //             xstatus=XCATALOG_GetPropChar(catalog_handle,program_handle,E_XCATALOG_PROP_EVENT_NAME,&signup_prop->collection_name);
                    /* Get the default disk storing type for this explicitly booked event */
                     xstatus=XCATALOG_SetPropBool(catalog_handle,program_handle,E_XCATALOG_PROP_KEEP,0);
                    /* Get the start and end guard time set for all kind of booking */
                    XAPP_SETUP_SetStartRecordGuardTime(0);
					XAPP_SETUP_SetEndRecordGuardTime(0);

                   
                  
				xstatus= XSTATUS_OK;
				break;
     	}
 
  }
	  return xstatus;
}
XSTATUS Droid_CTLG_Series_Recurrence(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ XSIGNUP_HANDLE *signup_handle)
{

    CRID_INFO          crid            = {{0}};
   
	XSIGNUP_LIST_HANDLE signup_list_handle  = XSIGNUP_LIST_ILLEGAL;
	XSTATUS             xstatus             = XSTATUS_OK;//to be changed to ERROR
	XUCHAR              *title              = NULL;
	XTV_SIGNUP_PROP     signup_prop         = {0};
	XUCHAR		    event_name [MAX_EVENT_NAME];
        int                 title_length        = 0;
	XSIGNUP_HANDLE xsignup = XSIGNUP_ILLEGAL_HANDLE;
	
	
	XAPP_XTVSIGNUP_GetCleanPrioritizerSignupListHandle();
	
	signup_list_handle = XAPP_XTVSIGNUP_GetFilterSignupListHandle(XTV_COLLECTION_TYPE_SERIES);
	xstatus=APISchGetSeriesCridInfo(dvb_event_ref, &crid);
	
	xstatus=Droid_SetXTVEventCridInfo(catalog_handle,program_handle,&crid);
	
     xstatus=XSTATUS_OK;
	if((xstatus == XSTATUS_OK))
			{
				xstatus=XAPP_CTLG_GetPropString(program_handle,E_XCATALOG_PROP_EVENT_NAME,event_name);
				title = event_name;
				title_length=strlen(title);
				strncpy((UBYTE *)&(signup_prop.collection_name),title,title_length);
				signup_prop.collection_type = XTV_COLLECTION_TYPE_SERIES;
				xstatus=Droid_SignupCreateSignupProperties(&signup_prop,catalog_handle,program_handle );
				
			}
	
	xstatus= Droid_CreateCrid(&crid, signup_prop.group_id,signup_prop.collection_type);
	
	if(xstatus == XSTATUS_OK)
	{
		xstatus = XSIGNUP_Add (signup_list_handle, &crid,&xsignup);

		if(xstatus == XSTATUS_OK)
        {
            xstatus = Droid_SignupProcessSignupAction(&signup_prop,xsignup);
		}
		printf("\n signup id =%u\n",xsignup.id);
	  (*signup_handle).id= xsignup.id;
	   (*signup_handle).row= xsignup.row;
	
	}

return xstatus;
	
}

 XSTATUS Droid_CreateCrid(XPUSH_CRID *crid, ULONG group_id, XTV_COLLECTION_TYPE collection_type)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    switch (collection_type)
    {
        case XTV_COLLECTION_TYPE_SERIES:
            sprintf((char*)crid->buf, "%s%lu",CRID_SERIES_START, group_id);
            xstatus = XSTATUS_OK;
        break;
#ifdef FEATURE_XPUSH
        case XTV_COLLECTION_TYPE_XPUSH:
            sprintf((char*)crid->buf, "%s%lu",CRID_XPUSH_START, group_id);
            xstatus = XSTATUS_OK;
        break;
#endif
        default:
            xstatus = XSTATUS_ERROR;
            break;
    }
    return xstatus;
}

XSTATUS
    Droid_GetXTVEventCridInfo(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ CRID_INFO *crid_info)
    {
        XSTATUS     status         = X_ERROR;
        NDS_TIME    nds_time        = {0}           ;
        XULONG      ansi_exp_time   = 0             ;
        ULONG       series_id       = 0             ;

        if(catalog_handle != XCATHANDLE_ILLEGAL && program_handle != XPROGHANDLE_ILLEGAL )
        {
            
			status=XCATALOG_GetPropNumber(catalog_handle,program_handle,E_XCATALOG_PROP_UCRID,&(crid_info->upid));
            status=XCATALOG_GetPropNumber(catalog_handle,program_handle,E_XCATALOG_PROP_UCRID_EXPIRY_DATE,&ansi_exp_time);
           
            APIAnsiTimeTypeToNdsTime(&ansi_exp_time, &nds_time);
            crid_info->upid_exp_date = nds_time.mjd;
            status=XCATALOG_GetPropNumber(catalog_handle,program_handle,E_XCATALOG_PROP_SERIES_ID,&series_id);
           
            crid_info->series_id = (USHORT)series_id;
           
        }

        return status;
    }

	XSTATUS Droid_SignupProcessSignupAction(_in_ XTV_SIGNUP_PROP *signup_prop, _in_ XSIGNUP_HANDLE signup_handle)
		{
			XSTATUS 			xstatus 			= XSTATUS_ERROR;
			XSIGNUP_LIST_HANDLE signup_list_handle	= XSIGNUP_LIST_ILLEGAL;
			ULONG				temp_storage		= 0;
			XBOOL				is_guard_time_on	= XFALSE;
			
		
			
			XAPP_XTVSIGNUP_GetCleanPrioritizerSignupListHandle();	
			signup_list_handle = XAPP_XTVSIGNUP_GetFilterSignupListHandle(signup_prop->collection_type);//TODO:IMAPLEMENT THIS FUNCTION
			//signup_list_handle		=	f_prioritizer_xsignup_list_handle;// NOT CORRECT
			if (signup_list_handle != XSIGNUP_LIST_ILLEGAL)
			{
				XSIGNUP_StartProcess(signup_list_handle,signup_handle);
				xstatus = XSIGNUP_SetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_TYPE,signup_prop->signup_prop_type);
				xstatus |= XSIGNUP_SetPropString(signup_list_handle, signup_handle, E_XSIGNUP_PROP_SHORT_NAME, (signup_prop->collection_name));
				xstatus |= XSIGNUP_SetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_DELETION_ACTION, (signup_prop->deletion_action));
				xstatus |= XSIGNUP_SetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_BOOKING_DELETION_CRITERIA,(signup_prop->booking_deletion_criteria));
				xstatus |= XSIGNUP_SetPropNumber (signup_list_handle, signup_handle, E_XSIGNUP_PROP_START_EXT, (signup_prop->start_extension));
				xstatus |= XSIGNUP_SetPropNumber (signup_list_handle, signup_handle, E_XSIGNUP_PROP_END_EXT, (signup_prop->end_extension));
				if((signup_prop->start_extension > 0) || (signup_prop->end_extension > 0))
				{
					is_guard_time_on = XTRUE;
				}
				xstatus |= XSIGNUP_SetPropBool(signup_list_handle, signup_handle, E_XSIGNUP_PROP_IS_GUARD_TIME_ON, is_guard_time_on);			
				xstatus |= XSIGNUP_SetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_DONT_BOOK_CRITERIA, signup_prop->dont_book_critereia);
				/*if(signup_prop->num_content !=0)//TODO:
				{
					xstatus |= XSIGNUP_SetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_NUM_CONTENT, (signup_prop->num_content) );
				}*/
	
			
				temp_storage = signup_prop->signup_priority + (signup_handle.id % RECURRING_PRIORITY_RANGE);
				xstatus |= XSIGNUP_SetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_BOOKING_PRIORITY, temp_storage);
				xstatus |= XSIGNUP_SetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_BOOKING_STRATEGY, (signup_prop->booking_strategy) );
				xstatus |= XSIGNUP_SetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_SIGNUP_VISIBILITY_FLAGS, (signup_prop->signup_visibility_flag) );
				xstatus |= XSIGNUP_SetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_PLANNER_VISIBILITY, (signup_prop->planner_visibility_flag) );
				xstatus |= XSIGNUP_SetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_DISK_QUOTA,(signup_prop->disk_quota_type));
				/* set the pin protection flag *///TODO:
				/*if ( signup_prop->pin_protected == TRUE )
				{
					xstatus |= XSIGNUP_SetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_BOOKING_SAVE, E_XSIGNUP_BOOKING_SAVE_TILL_USER_DELETE);
				}
				else
				{
					xstatus |= XSIGNUP_SetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_BOOKING_SAVE, E_XSIGNUP_BOOKING_SAVE_TILL_DISK_FULL);
				}*/
	
				xstatus |= XSIGNUP_SetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_BOOKING_SAVE, E_XSIGNUP_BOOKING_SAVE_TILL_DISK_FULL);
				xstatus |= XSIGNUP_SetPropBool(signup_list_handle, signup_handle, E_XSIGNUP_PROP_RESOLVE, (XBOOL) XTRUE);
				xstatus |= XSIGNUP_SetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_BOOKING_PLAY_FLAGS, (signup_prop->booking_play_flag));
				xstatus |= XSIGNUP_SetPropBool(signup_list_handle, signup_handle, E_XSIGNUP_PROP_IS_RECORD_LED_ON,XTRUE);
				/* Finish the Sign up process which has been initiated */
				xstatus |= XSIGNUP_FinishProcess (signup_list_handle, signup_handle, XTRUE);
	
			}
			else
			{
				
			}
	
			
			
			
			return xstatus;
		}

		XSTATUS
			Droid_SetXTVEventCridInfo(_in_ XCATHANDLE catalog_handle,
				_in_ XPROGHANDLE program_handle, _in_ CRID_INFO *crid_info)
			{
				XSTATUS 	xstatus 		= XSTATUS_ERROR ;
				NDS_TIME	nds_time		= {0}			;
				XULONG		ansi_exp_time	= 0 			;
		
				if(catalog_handle != XCATHANDLE_ILLEGAL && program_handle != XPROGHANDLE_ILLEGAL )
				{
					
					
						xstatus =XCATALOG_SetPropNumber(catalog_handle,program_handle,E_XCATALOG_PROP_UCRID,(crid_info->upid));
		
						nds_time.mjd  = crid_info->upid_exp_date;
						nds_time.mutc = 0;
						APINdsTimeToAnsiTimeType(&nds_time, &ansi_exp_time);
					
						xstatus |= XCATALOG_SetPropNumber(catalog_handle, program_handle,
										E_XCATALOG_PROP_UCRID_EXPIRY_DATE, ansi_exp_time);
		
						xstatus |= XCATALOG_SetPropNumber(catalog_handle, program_handle,
										E_XCATALOG_PROP_SERIES_ID, crid_info->series_id);
						printf("\nSeries ID=%d \n",crid_info->series_id);
		
					
				}
		
				return xstatus;
			}



	XSTATUS
    Droid_APIXtvSeriesDeleteSeries(_in_ XSIGNUP_ID signup_id, _in_ E_XSIGNUP_DELETION_ACTION cancel_option)
	{
	      XSTATUS                     xstatus          = X_ERROR;
        XSIGNUP_HANDLE              signup_handle    = XSIGNUP_ILLEGAL_HANDLE;
        E_XSIGNUP_DELETION_ACTION   signup_del_type  = E_XSIGNUP_DELETION_ACTION_NONE;
        XSIGNUP_LIST_HANDLE xsignup_list_handle =XSIGNUP_LIST_ILLEGAL;
		XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;

        
        
            XAPP_XTVSIGNUP_GetCleanPrioritizerSignupListHandle();
            xsignup_list_handle = XAPP_XTVSIGNUP_GetFilterSignupListHandle(XTV_COLLECTION_TYPE_SERIES);
            xstatus = XSIGNUP_FindById (xsignup_list_handle, &signup_handle, signup_id);
 
			        switch (cancel_option)
						{
							case E_XSIGNUP_DELETION_ACTION_BOOKED:
							
			 
								signup_del_type = E_XSIGNUP_DELETION_ACTION_BOOKED;
								break;
			 
							case E_XSIGNUP_DELETION_ACTION_ALL:
								
								signup_del_type = E_XSIGNUP_DELETION_ACTION_ALL;
								break;
								default:
								
								break;
						}
			 
						xstatus = XSIGNUP_SetPropNumber(xsignup_list_handle, signup_handle,
								E_XSIGNUP_PROP_DELETION_ACTION, signup_del_type);
						
						if(xstatus == X_OK)
						{
						  xstatus=XSIGNUP_LockDB(xsignup_list_handle);
                          xstatus = XSIGNUP_CommitDeleteItem(xsignup_list_handle,signup_handle);
						  xstatus=XSIGNUP_UnlockDB(xsignup_list_handle);
						
						}
		return xstatus;
    }

