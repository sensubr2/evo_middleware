/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:




  ===========================================================================
   File name: XAPP_scriptgen.h    Author: juvarov, agrossma Date: 21/12/06

\*****************************************************************************/

#ifndef __XAPP_SCRIPTGEN_H__
#define __XAPP_SCRIPTGEN_H__

/*****************************************************************************\
  \Include files
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define XAPP_SCRIPTGEN_VERSION "2.0.32"


/*****************************************************************************/
/* General definitions section */

#define SCRIPT_GENRATION_ERROR 9900
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

// General functions for Script Generation
/*===========================================================================*/
void XAPP_UpdatePrintFlag (_in_ XBOOL is_main) ;

XSTATUS XAPP_StartScript(_in_ char *in_script_name, _in_ int channel_set_id, _in_ XBOOL delete_ctlg, _in_ XBOOL stop_xpush);

XSTATUS XAPP_StopScript();

XSTATUS XAPP_GetScriptName(_out_ char *script_name);

XSTATUS XAPP_StopScriptWithError(_in_ XUCHAR *error_msg);


XSTATUS XAPP_SCRIPTGEN_SetHandle(_in_ int type, _in_ XPROGHANDLE   prog_handle);


// XAPP_SCRIPTGEN_XAPP_CTLG functions
/*===========================================================================*/

XSTATUS XAPP_SCRIPTGEN_XAPP_CTLG_BookRecording ( _out_ XBOOL * is_main, _in_  XUSHORT   channel_key,
                                  _in_  XTIME   *   time,
                                  _out_ XPROGHANDLE  prog_handle,
								  _in_  XBOOL			is_hd ) ;

XSTATUS XAPP_SCRIPTGEN_XAPP_CTLG_BookReminder ( _out_ XBOOL * is_main, _in_  XUSHORT         channel_key,
                                  _in_  XTIME *  time,
                                 _out_ XPROGHANDLE    prog_handle);

XSTATUS XAPP_SCRIPTGEN_XAPP_CTLG_BookManual (_out_ XBOOL * is_main,  _in_  XUSHORT               channel_key,
                                _in_  XTIME * time,
                               _in_  XBOOKING_STRATEGY     strategy,
                               _in_  XRECORD_MAN_FREQUENCY frequency,
							   _in_  XDURATION			   duration,
                               _out_ XPROGHANDLE         * prog_handle );

XSTATUS XAPP_SCRIPTGEN_XAPP_CTLG_FinishProcess ( _out_ XBOOL * is_main, _in_ XPROGHANDLE prog_handle,
								  _in_ XBOOL do_commit );

XSTATUS	XAPP_SCRIPTGEN_XAPP_CTLG_DeleteItem (_out_ XBOOL *is_main, _in_ XPROGHANDLE prog_handle );

XSTATUS	XAPP_SCRIPTGEN_XAPP_CTLG_DeleteAll (_out_ XBOOL *is_main);

XSTATUS XAPP_SCRIPTGEN_XAPP_CTLG_SetFilterSort (_out_ XBOOL *is_main,_in_ XFILTER_FUNC_TYPE  filter_type,
												  _in_ XSORT_FUNC_TYPE  sort_type);

XSTATUS XAPP_SCRIPTGEN_XAPP_CTLG_StopRecording (_out_ XBOOL *is_main, _in_ XPROGHANDLE prog_handle);

XSTATUS XAPP_SCRIPTGEN_XAPP_CTLG_ResumeRecording (_out_ XBOOL *is_main, _in_ XPROGHANDLE prog_handle);

XSTATUS	XAPP_SCRIPTGEN_XAPP_CTLG_UpgradeReminder (_out_ XBOOL *is_main,_in_ XPROGHANDLE prog_handle,
													_out_ XAPP_RCM_CLASH_TYPE *book_type);

XSTATUS XAPP_SCRIPTGEN_XAPP_CTLG_RollbackUpgrade (_out_ XBOOL *is_main, _in_ XPROGHANDLE prog_handle ,
									_in_ XAPP_RCM_CLASH_TYPE  book_type );

XSTATUS XAPP_SCRIPTGEN_XAPP_CTLG_GetPropNumber (_out_ XBOOL *is_main, _in_ XPROGHANDLE		prog_handle,
								  _in_ XCATALOG_PROP	prop,
								  _out_ XULONG       *num_val);

XSTATUS XAPP_SCRIPTGEN_XAPP_CTLG_GetPropNumberUCHAR (_out_ XBOOL *is_main,_in_ XPROGHANDLE		prog_handle,
								  _in_ XCATALOG_PROP	prop,
								  _out_ XUCHAR       * num_val);

XSTATUS XAPP_SCRIPTGEN_XAPP_CTLG_GetPropNumberUSHORT (_out_ XBOOL *is_main,_in_ XPROGHANDLE		prog_handle,
								  _in_ XCATALOG_PROP	prop,
								  _out_ XUSHORT       * num_val);

XSTATUS XAPP_SCRIPTGEN_XAPP_CTLG_SetPropNumber (_out_ XBOOL *is_main,_in_ XPROGHANDLE		prog_handle,
								  _in_ XCATALOG_PROP	prop,
								  _in_ XULONG        num_val);

XSTATUS XAPP_SCRIPTGEN_XAPP_CTLG_GetPropString (_out_ XBOOL *is_main,_in_ XPROGHANDLE		prog_handle,
								  _in_ XCATALOG_PROP	prop,
								  _out_ XUCHAR       *string_val);

XSTATUS XAPP_SCRIPTGEN_XAPP_CTLG_SetPropString (_out_ XBOOL *is_main,_in_ XPROGHANDLE		prog_handle,
								  _in_ XCATALOG_PROP	prop,
								  _in_ XUCHAR       *string_val);

XSTATUS XAPP_SCRIPTGEN_XAPP_CTLG_GetPropBool (_out_ XBOOL *is_main,_in_ XPROGHANDLE		prog_handle,
								  _in_ XCATALOG_PROP	prop,
								   _out_ XBOOL       *bool_val);

XSTATUS XAPP_SCRIPTGEN_XAPP_CTLG_SetPropBool (_out_ XBOOL *is_main,_in_ XPROGHANDLE		prog_handle,
								  _in_ XCATALOG_PROP	prop,
								   _in_ XBOOL       bool_val);

XSTATUS XAPP_SCRIPTGEN_XAPP_CTLG_SetPropData (_out_ XBOOL *is_main,_in_ XPROGHANDLE		prog_handle,
								  _in_ XCATALOG_PROP	prop,
								   _in_out_ XCDATA   * data_val);

XSTATUS XAPP_SCRIPTGEN_XAPP_CTLG_GetPropertyInfo (_out_ XBOOL *is_main,_in_ XCATALOG_PROP	prop ,
								    _out_ XUSHORT    *	num_items ,
									_out_ XPROP_TYPE *	type );

// XAPP_SCRIPTGEN_XAPP_RCM functions
/*===========================================================================*/

XSTATUS XAPP_SCRIPTGEN_XAPP_RCM_TunerBooking ( _out_ XBOOL * is_main, _in_  XPROGHANDLE		  prog_handle ,
								   _in_  XAPP_RCM_CLASH_TYPE  clash_type ,
								   _out_ XBOOL				  * conflict_exists )  ;

XSTATUS XAPP_SCRIPTGEN_XAPP_RCM_Close(_out_ XBOOL * is_main )  ;

XSTATUS XAPP_SCRIPTGEN_XAPP_RCM_UpdateResolution ( _out_ XBOOL * is_main, _in_ int event_index ) ;

XSTATUS XAPP_SCRIPTGEN_XAPP_RCM_StartQuery ( _out_ XBOOL * is_main, _in_  XRCM_QUERY_TYPE query_type,
							  _out_ XPROGHANDLE prog_handles [XAPP_RCM_MAX_JOBS],
							  _out_  int * actual_jobs ) ;

XSTATUS XAPP_SCRIPTGEN_XAPP_RCM_ByNotification ( _out_ XBOOL * is_main, _in_ XRCM_CONFLICT_HANDLE	   conflict_handle ) ;

XSTATUS XAPP_SCRIPTGEN_XAPP_RCM_BasicQuery ( _out_ XBOOL * is_main, _out_ XPROGHANDLE prog_handles [XAPP_RCM_MAX_JOBS],
							  _out_ int *	jobs ) ;

XSTATUS XAPP_SCRIPTGEN_XAPP_RCM_CommitAnyway( _out_ XBOOL * is_main, _out_ XBOOL * is_resolved ) ;

XSTATUS XAPP_SCRIPTGEN_XAPP_RCM_BeginConflictSession(_out_ XBOOL * is_main, _in_ XAPP_RCM_CLASH_TYPE  clash_type );

XSTATUS XAPP_SCRIPTGEN_XAPP_RCM_ReleaseConflictHandle(_out_ XBOOL * is_main );

XSTATUS XAPP_SCRIPTGEN_XAPP_RCM_OneMinuteBefore   ( _out_ XBOOL * is_main, _in_  XRCM_CONFLICT_HANDLE conflict_handle );

XSTATUS XAPP_SCRIPTGEN_XAPP_RCM_TunerImmediateForViewing    ( _out_ XBOOL * is_main, _in_ XUSHORT channel_key ,
											    _out_ XBOOL * conflict_exists  );

XSTATUS XAPP_SCRIPTGEN_XAPP_RCM_TunerImmediateForEPG    ( _out_ XBOOL * is_main, _out_ XBOOL * conflict_exists  ) ;

XSTATUS XAPP_SCRIPTGEN_XAPP_RCM_DiskBooking ( _out_ XBOOL * is_main, _in_  XPROGHANDLE		      prog_handle ,
								_out_ XBOOL					* exists  ) ;

XSTATUS XAPP_SCRIPTGEN_XAPP_RCM_CommitIfResolved ( _out_ XBOOL * is_main, _out_ XBOOL * is_resolved );

XSTATUS XAPP_SCRIPTGEN_XAPP_RCM_IsResolved (_out_ XBOOL *is_main,_out_ XBOOL * is_resolved);

XSTATUS XAPP_SCRIPTGEN_XAPP_RCM_DeleteEvent (_out_ XBOOL *is_main,_in_  int    event_index ,
							   _out_ XBOOL *is_resolved);

XSTATUS XAPP_SCRIPTGEN_XAPP_RCM_CommitResolution (_out_ XBOOL *is_main,_in_  XBOOL only_if_resolved ,
							         _out_ XBOOL *is_resolved );

// XAPP_SCRIPTGEN_XAPP_LIVE functions
/*===========================================================================*/

XSTATUS XAPP_SCRIPTGEN_XAPP_LIVE_Viewing ( _out_ XBOOL * is_main, _in_ XUSHORT channel_key );

XSTATUS XAPP_SCRIPTGEN_XAPP_LIVE_Viewing_No_RB_Stop ( _out_ XBOOL * is_main, _in_ XUSHORT channel_key );

XSTATUS XAPP_SCRIPTGEN_XAPP_LIVE_EPG ( _out_ XBOOL *is_main);

XSTATUS XAPP_SCRIPTGEN_XAPP_LIVE_Stop ( _out_ XBOOL * is_main ) ;

XSTATUS XAPP_SCRIPTGEN_XAPP_LIVE_Stop_No_RB_Stop ( _out_ XBOOL * is_main ) ;

XSTATUS XAPP_SCRIPTGEN_XAPP_LIVE_StandBy (_out_ XBOOL *is_main);

// XAPP_SCRIPTGEN_XAPP_PLAY functions
/*===========================================================================*/

XSTATUS XAPP_SCRIPTGEN_XAPP_PLAY_Start ( _out_ XBOOL * is_main, _in_ XPROGRAM_ID      prog_id,
                          _in_ XLONG            speed,
                          _in_ XPOSITION_OFFSET origin,
                          _in_ XLONG            position_in_ms )  ;

XSTATUS XAPP_SCRIPTGEN_XAPP_PLAY_Stop ( _out_ XBOOL * is_main) ;

XSTATUS XAPP_SCRIPTGEN_XAPP_PLAY_SetSpeed (_out_ XBOOL * is_main, _in_ XLONG speed);

XSTATUS	XAPP_SCRIPTGEN_XAPP_PLAY_SetPosition (_out_ XBOOL *is_main, _in_ XPOSITION_OFFSET origin, _in_ XLONG position_in_ms);

XSTATUS	XAPP_SCRIPTGEN_XAPP_PLAY_Pause (_out_ XBOOL *is_main);


// XAPP_SCRIPTGEN_XAPP_RB functions
/*===========================================================================*/

XSTATUS XAPP_SCRIPTGEN_XAPP_RB_Start ( _out_ XBOOL * is_main);

XSTATUS XAPP_SCRIPTGEN_XAPP_RB_GetReviewBufferInfo (_out_ XBOOL *  is_main);

XSTATUS XAPP_SCRIPTGEN_XAPP_RB_CATALOG_Open (_out_ XBOOL *is_main, _in_ XUCHAR * cat_name);

XSTATUS XAPP_SCRIPTGEN_XAPP_RB_CATALOG_Close  (_out_ XBOOL * is_main);

XSTATUS XAPP_SCRIPTGEN_XAPP_RB_GetItem ( _out_ XBOOL * is_main, _in_ int index,
						  _out_ XPROGHANDLE * prog_handle ,
						  _out_ XUCHAR		* name );

XSTATUS XAPP_SCRIPTGEN_XAPP_RB_SaveItem ( _out_ XBOOL *is_main,  _in_ XPROGHANDLE prog_handle );

XSTATUS	XAPP_SCRIPTGEN_XAPP_RB_Stop (_out_ XBOOL *is_main);

XSTATUS XAPP_SCRIPTGEN_XAPP_RB_SetSpeed (_out_ XBOOL *is_main,_in_ XLONG speed);

XSTATUS XAPP_SCRIPTGEN_XAPP_RB_CatchUpToLive (_out_ XBOOL *is_main);

XSTATUS XAPP_SCRIPTGEN_XAPP_RB_LivePause (_out_ XBOOL *is_main);

XSTATUS XAPP_SCRIPTGEN_XAPP_RB_IsActive (_out_ XBOOL *is_main,_out_ XBOOL * is_rb_on);

XSTATUS XAPP_SCRIPTGEN_XAPP_RB_StopReviewBuffer (_out_ XBOOL *is_main);
XSTATUS XAPP_SCRIPTGEN_XAPP_RB_StopPlay (_out_ XBOOL *is_main) ; 


// XAPP_SCRIPTGEN_XAPP_SETUP functions
/*===========================================================================*/

XSTATUS XAPP_SCRIPTGEN_XAPP_SETUP_SetFavoriteAudioLanguage (_out_ XBOOL *is_main, _in_out_ XDATA * langs);

XSTATUS	XAPP_SCRIPTGEN_XAPP_SETUP_GetFavoriteAudioLanguage (_out_ XBOOL *is_main, _in_out_ XDATA * langs);

XSTATUS	XAPP_SCRIPTGEN_XAPP_SETUP_SetFavoriteSubtitleLanguage (_out_ XBOOL *is_main, _in_out_ XDATA * langs);

XSTATUS	XAPP_SCRIPTGEN_XAPP_SETUP_GetFavoriteSubtitleLanguage  (_out_ XBOOL *is_main, _in_out_ XDATA * langs);

XSTATUS XAPP_SCRIPTGEN_XAPP_SETUP_SetClosedCaptions (_out_ XBOOL *is_main, _in_ XBOOL on);

XSTATUS XAPP_SCRIPTGEN_XAPP_SETUP_GetClosedCaptions (_out_ XBOOL *is_main, _in_ XBOOL * on);

XSTATUS XAPP_SCRIPTGEN_XAPP_SETUP_SetShowRedundantSubtitle (_out_ XBOOL *is_main, _in_ XBOOL show);

XSTATUS XAPP_SCRIPTGEN_XAPP_SETUP_GetShowRedundantSubtitle (_out_ XBOOL *is_main, _out_ XBOOL * show);

XSTATUS XAPP_SCRIPTGEN_XAPP_SETUP_SetTimeBeforeReminder (_out_ XBOOL *is_main, _in_ XDURATION duration);

XSTATUS XAPP_SCRIPTGEN_XAPP_SETUP_GetTimeBeforeReminder (_out_ XBOOL *is_main, _out_ XDURATION * duration );

XSTATUS XAPP_SCRIPTGEN_XAPP_SETUP_SetDiskSizeLimit (_out_ XBOOL *is_main, _in_ XDURATION duration );

XSTATUS XAPP_SCRIPTGEN_XAPP_SETUP_GetDiskSizeLimit (_out_ XBOOL *is_main, _out_ XDURATION * duration );

XSTATUS XAPP_SCRIPTGEN_XAPP_SETUP_SetDefaultAverageBitrate (_out_ XBOOL *is_main, _in_ XULONG bitrate );

XSTATUS XAPP_SCRIPTGEN_XAPP_SETUP_GetDefaultAverageBitrate (_out_ XBOOL *is_main, _out_ XULONG * bitrate );

XSTATUS XAPP_SCRIPTGEN_XAPP_SETUP_SetAllowedLatency (_out_ XBOOL *is_main, _in_ XDURATION duration );

XSTATUS XAPP_SCRIPTGEN_XAPP_SETUP_GetAllowedLatency (_out_ XBOOL *is_main, _out_ XDURATION * duration );

XSTATUS XAPP_SCRIPTGEN_XAPP_SETUP_SetDeletionMode (_out_ XBOOL *is_main, _in_ XDEL_MODE mode );

XSTATUS XAPP_SCRIPTGEN_XAPP_SETUP_GetDeletionMode (_out_ XBOOL *is_main, _out_ XDEL_MODE * mode );

XSTATUS XAPP_SCRIPTGEN_XAPP_SETUP_SetLedMode (_out_ XBOOL *is_main, _in_ XLED_MODE mode );

XSTATUS XAPP_SCRIPTGEN_XAPP_SETUP_GetLedMode (_out_ XBOOL *is_main, _out_ XLED_MODE * mode );

XSTATUS XAPP_SCRIPTGEN_XAPP_SETUP_SetEndRecordGuardTime (_out_ XBOOL *is_main, _in_ XDURATION duration);

XSTATUS XAPP_SCRIPTGEN_XAPP_SETUP_GetEndRecordGuardTime (_out_ XBOOL *is_main, _out_ XDURATION * duration  );

XSTATUS XAPP_SCRIPTGEN_XAPP_SETUP_SetStartRecordGuardTime (_out_ XBOOL *is_main, _in_ XDURATION duration );

XSTATUS XAPP_SCRIPTGEN_XAPP_SETUP_GetStartRecordGuardTime (_out_ XBOOL *is_main, _out_ XDURATION * duration );

XSTATUS XAPP_SCRIPTGEN_XAPP_SETUP_SetGracePeriod (_out_ XBOOL *is_main, _in_ XDURATION duration );

XSTATUS XAPP_SCRIPTGEN_XAPP_SETUP_GetGracePeriod (_out_ XBOOL *is_main, _out_ XDURATION * duration );

XSTATUS XAPP_SCRIPTGEN_XAPP_SETUP_SetReviewBufferDuration (_out_ XBOOL *is_main,  _in_ XDURATION duration );

XSTATUS XAPP_SCRIPTGEN_XAPP_SETUP_GetReviewBufferDuration (_out_ XBOOL *is_main, _out_ XDURATION * duration );

XSTATUS XAPP_SCRIPTGEN_XAPP_SETUP_SetNumAvailableTuners (_out_ XBOOL *is_main, _in_ XULONG num_tuners );

XSTATUS XAPP_SCRIPTGEN_XAPP_SETUP_GetNumAvailableTuners (_out_ XBOOL *is_main, _out_ XULONG * num_tuners );


// XAPP_SCRIPTGEN_XAPP_PVR functions
/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_PVR_GetXconnInfo (_out_ XBOOL *is_main,_in_ XCONNECTION xconn ,
								 _out_ XPVR_XCON_INFO * info );

XSTATUS XAPP_SCRIPTGEN_XAPP_PVR_StopLiveOnDestination (_out_ XBOOL *is_main );


// XAPP_SCRIPTGEN_XAPP_XQUOTA functions
/*===========================================================================*/

XSTATUS XAPP_SCRIPTGEN_XAPP_XQUOTA_GetMaxSizeInSeconds (_out_ XBOOL *is_main,_in_ XQUOTA_ID id,
					   _out_ XDURATION* duration);

XSTATUS XAPP_SCRIPTGEN_XAPP_XQUOTA_GetFreeSizeInSeconds (_out_ XBOOL *is_main,_in_ XQUOTA_ID id,
					   _out_ XDURATION* duration);


// XAPP_SCRIPTGEN_XAPP_PUSH functions
/*===========================================================================*/

#if !defined(PROJECT_WITHOUT_XPUSH)
XSTATUS XAPP_SCRIPTGEN_XAPP_PUSH_SignupOpen  (_out_ XBOOL *is_main, _in_  XUCHAR * app_name );

XSTATUS XAPP_SCRIPTGEN_XAPP_PUSH_RegisterPVOD (_out_ XBOOL *is_main, _in_  XPUSH_XSIGNUP_INFO	 * signup_info ,
								   _out_ XSIGNUP_HANDLE      * signup_handle  );

XSTATUS XAPP_SCRIPTGEN_XAPP_PUSH_UnRegisterPVOD (_out_ XBOOL *is_main, _in_ XPUSH_CRID crid );
#endif /* PROJECT_WITHOUT_XPUSH */
//XAPP_SCRIPTGEN_XAPP_DEVICEMAN functions
/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_DEVICEMAN_SetClientPowerNeed( _in_ XBOOL IsPowerNeeded) ;
#ifdef XTVSER_CONFIG_PROJECT_DVRLITE_SINGLETUNER

XSTATUS XAPP_SCRIPTGEN_HDD_SafeRemove(_out_ XBOOL *is_main ) ;
XSTATUS XAPP_SCRIPTGEN_Simulate_HDD_Disconnect(_out_ XBOOL *is_main ) ;
XSTATUS XAPP_SCRIPTGEN_Simulate_HDD_Connect( _out_ XBOOL *is_main) ;

#endif
// XAPP_SCRIPTGEN_XAPP_GENERAL functions
/*===========================================================================*/

XSTATUS XAPP_SCRIPTGEN_XAPP_NotifyMsg (_in_ int notify_value, _in_ char * notify_msg );

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_IsActive ( _out_ XBOOL * is_gen_on ) ;
/*!<
  \Description: True if there is script generation active
  \Parameters:
      \- is_gen_on 	             
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_GetCatalogState( _out_ int* all_events, _out_ int* regular_events,  _out_ int* rb_events, _out_ int* reminders, _out_ int* xpush_events, _out_ int* reserved1, _out_ int* reserved2 ) ;
/*!<
  \Description: Gets the state of Catalog (number of regular events, rb event, xpush events and reminders)
  \Parameters:
      \- regular_events :	  
	  \- rb_events :
	  \- reminders :
	  \- xpush_events :
	  \- reserved1 :
	  \- reserved2 :

  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
#endif /* __XAPP_SCRIPTGEN_H__ */

