/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

   \- Assumptions:
    1. The destination is set by XAPP_SetDestination, and is 0 by default
    2. There is one svl_handle and one xsi_client_handle 
	3. There is one client and one catalog handle for xapp
	4. All handles (i.e, RB handle, playback connection, etc) are kept by xapp 
	   and therefore not passed as arguments in any of the APIs.
	   They can all be reached by calling the APIs that retrieve them.

  \- open issues:

     - We might need some additional APIs for result and system status checking
	 - As for now, all variables are kept as in a single decoder system. 
	   In order to support DD they would all have to change
     


  ===========================================================================
   File name: XAPP.h    Author: eorian  Date: 23/02/06

\*****************************************************************************/

#ifndef __XAPP_H__
#define __XAPP_H__

/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include <stdio.h>
#include <time.h>

#include "xtv1_037.h"
#include "xt_t048.h"
#include "xtvtypes.h"
//JU@NDS for XTV6 : xtv1_037.h include #include "x37_gen.h and #include "x37_proj.h, there isn't x37_prop.h more
#ifdef XAPP_PROJECT_XTV6
#include "rcm_proj_defs.h"
#else
#include "x37_prop.h"
#endif
#include "xporting.h"
#include "epg_bridge.h"
#include "middleware.h"
#include "tvcorewrapper.h"
#if !defined(PROJECT_WITHOUT_XPUSH) ||defined(XTVSER_CONFIG_PROJECT_MOR)
#include "xsignup.h"
#include "xvod.h"
#endif
#include "rpc_utils.h"
#include "xapp_config.h"
#include "utilities.h"

#include "DBNLmsgs.h"

#include "scripts_xapp.h"
#ifdef XTVSER_CONFIG_PROJECT_DVRLITE_SINGLETUNER
#include "x37_init.h"
#endif
/*****************************************************************************\
  \Variables
\*****************************************************************************/
extern unsigned long user_process_handle;//in order to send the GUI notifications from xapp_scriptgen.c

//Global communication variables
extern int monitor_port;
extern int xapp_log_port;
extern int stb_log_port;
extern int stb_com_port;
extern char stb_ip[16];
extern char stb_name[11];
extern char stb_log_com [6];
extern char log_folder [100];
extern char image_project [25];
extern char image_platform [25];
extern char tree_version [25];
extern char xtv_version [25];
extern char xapp_run_date[20];

//JU@NDS time fix CQ 32839, see algorithm in the bug
extern XBOOL script_is_run;
extern XLONG correction_pc_stb_time;

extern int xapp_state;
extern char curr_running_script [100];
extern char curr_running_set [100];
//variables to notify xprocess when a script finished running 
extern char script_ended_name [100];
extern char script_ended_path [110];
extern XBOOL script_ended_flag;
//JU@NDS
extern unsigned int DeviceManClient;

/*JU@NDS added for handle state when we have RB OFF and get notification STOP_RB. We want to know
that STB already stopped RB when we call XAPP_RB_STOP()
*/
extern	XBOOL stop_rb;
#ifdef XTVSER_CONFIG_RB_CLEAN_LATER
extern	XBOOL RB_Active_But_Not_Cleaned;//Snigdha Added for new API support
extern	XBOOL We_Need_To_Clean;//Snigdhad: Added for new API support
#endif
extern  XBOOL Standby;//Snigdhad:Added to fix standby crash
#ifdef XTVSER_CONFIG_PROJECT_MOR
extern  XBOOL is_manual; //Snigdhad:For MR implementation
#endif
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************/
/* General definitions section */

#define XAPP_CAT_NAME "xapp_cat"    //JU@NDS it is initial name!!! we add after 0, 1 and etc accoring to number of NUM_DESTINATIONS
#define XAPP_CLIENT_NAME "xapp_client"  //JU@NDS it is initial name!!! we add after 0, 1 and etc accoring to number of NUM_DESTINATIONS

//#define SKY_SVL_ID               2
#define	SEC_PER_MINUTE			60
#define	MILLI_PER_SEC			1000

#define XAPP_RCM_MAX_JOBS		20
#define	XAPP_ILLEGAL_CHANNEL	-1
#define	XAPP_MAX_MSG			256
#define XAPP_MAX_RB_ITEMS	1000
#define XAPP_MAX_NAME		32
#define XAPP_MAX_CHANNEL_SET	10
#define XAPP_ILLEGAL_CHANEL 	0xffffffff
#define XAPP_MAX_LINE_LENGTH	512
#define XAPP_MAX_PROG_SET		1000

#define XAPP_ERROR				X_ERROR
//JU@NDS define warning level
//#define XAPP_WARNING            2

#define XAPP_MAX_NOTICATIONS	10000
#define XAPP_MAX_UNEXEPECTED	100
/*JU@NDS fix for bug NDSqc00137683 we need to define MAX length for event property of string type and use it in all places
The biggest length of this property it is MAX_EVENT_SYNOPSIS . I suggest to use it as MAX length. I need to know what about MAX_EVENT_EXT_SYNOPSIS  */
#define XAPP_MAX_STRING_PROP MAX_EVENT_SYNOPSIS
#define XAPP_MAX_STRING_REASON XCATALOG_REASON_TEXT_MAX_LEN 
#define XAPP_MAX_STRING_STATUS 50

//AG@NDS: for notification status
#define XSTATUS_NOTIFY_NOT_ARRIVED 150
#define XSTATUS_REPORT 151
#define XSTATUS_NOTIFY_NOT_ARRIVED_ERROR 152

#define _XAPP_MODULE 50
#define XAPP_WARN_NOTIFY_NOT_ARRIVED X_WARN_CREATE (_XAPP_MODULE, XSTATUS_NOTIFY_NOT_ARRIVED, "")
#define XAPP_ERR_NOTIFY_NOT_ARRIVED X_ERR_CREATE (_XAPP_MODULE, XSTATUS_NOTIFY_NOT_ARRIVED_ERROR, "")
#define XAPP_REPORT X_WARN_CREATE (_XAPP_MODULE, XSTATUS_REPORT, "")
#define XAPP_WARNING X_WARN_CREATE (_XAPP_MODULE, 152, "")

#ifdef XTVSER_CONFIG_PROJECT_MOR//Snigdhad:For MR oo MOR:we cant include type.h which causes error 'redefination of Boolean in winnt.h
#define  MAX_SERIES_EVENT_NAME  (65)
#define NUM_MILLISECOND_IN_A_MINUTE     (60000)
typedef unsigned long  int  ULONG;  
typedef unsigned short int  USHORT;  
typedef unsigned char UBYTE;
#endif
#ifdef XTVSER_CONFIG_PROJECT_DVRLITE_SINGLETUNER
typedef enum
	XAPP_SYSTEM_STATE_
	{
		XAPP_SYSTEM_STATE_NONE = 0,
		XAPP_SYSTEM_STATE_LIVE,	
		XAPP_SYSTEM_STATE_PVR 		
	} XAPP_SYSTEM_STATE;

typedef struct 
	_PL_XTV_PVR_STATUS
	{
		XINIT_PVR_STATUS 	pvr_status;
		XULONG 				payload;
		XULONG 				user_data;
	}PL_XTV_PVR_STATUS;
//XAPP_SYSTEM_STATE xapp_system_state;
extern int xapp_state;
#endif
extern XSTATUS notification_status;

//typedef bool BOOL;


enum SCRIPT_VERIFY_LEVEL{
	SCRIPT_VERIFY_LOW_LEVEL=0,
	SCRIPT_VERIFY_MIDDLE_LEVEL,
	SCRIPT_VERIFY_HIGH_LEVEL
};

//JU@NDS add for scripts
extern XRCM_CONFLICT_HANDLE temp_xapp_conflict_handle;

extern int script_verification_level;

#define LOCAL_HOST "127.0.0.1"
#define PROCESS_PORT 42000

//enum for function XAPP_SCRIPTGEN_SetHandle()
enum HANDLE_TYPE{
	PROG_HANDLE=0,
	RB_HANDLE,
	SFRB_HANDLE
};


typedef enum _XAPP_LIVE_TYPE 
{
	XAPP_LIVE_TYPE_UNDEFINED = 0,
	XAPP_LIVE_TYPE_VIEWING ,
	XAPP_LIVE_TYPE_EPG ,
	XAPP_LIVE_TYPE_IAPP ,
	XAPP_LIVE_TYPE_STANDBY ,
	XAPP_LIVE_TYPE_PLAYBACK,
	XAPP_LIVE_TYPE_HIDDEN ,

	XAPP_LIVE_TYPE_LAST

} XAPP_LIVE_TYPE ;


typedef enum _XAPP_RECORD_TYPE 
{
	XAPP_RECORD_TYPE_UNDEFINED = 0,
	XAPP_RECORD_TYPE_REGULAR,	
	XAPP_RECORD_TYPE_PPV,
	XAPP_RECORD_TYPE_XPUSH,
	XAPP_RECORD_TYPE_RB,

	XAPP_RECORD_TYPE_LAST

} XAPP_RECORD_TYPE ;


typedef enum _XAPP_RECORD_STATE
{
	XAPP_RECORD_STATE_UNDEFINED = 0,
	XAPP_RECORD_STATE_BODY,
	XAPP_RECORD_STATE_SGT,
	XAPP_RECORD_STATE_EGT,
	XAPP_RECORD_STATE_PPT,

	XAPP_RECORD_STATE_LAST ,

} XAPP_RECORD_STATE ;


typedef enum _XAPP_RECORD_EVENT_STATUS
{
	XAPP_RECORD_STATUS_UNDEFINED = 0,
	
	XAPP_RECORD_STATUS_RECORDED,
	XAPP_RECORD_STATUS_PART_REC,
	XAPP_RECORD_STATUS_FAIL,
	XAPP_RECORD_STATUS_TO_RECORD,
	XAPP_RECORD_STATUS_CLASHED,
	XAPP_RECORD_STATUS_RECORDING,
	
	XAPP_RECORD_STATUS_LAST

} XAPP_RECORD_EVENT_STATUS ;

typedef enum _XAPP_RCM_CLASH_TYPE
{
	XAPP_RCM_CLASH_TYPE_UNDEFINED = 0 ,
	XAPP_RCM_CLASH_TYPE_RECORDING ,           /* Tuner+Disk booking clash of a recording */			
	XAPP_RCM_CLASH_TYPE_REMINDER ,            /* Tuner+Disk booking clash of a reminder  */			
	XAPP_RCM_CLASH_TYPE_TUNER_IMMEDIATE ,     /* When trying to start live  */			
	XAPP_RCM_CLASH_TYPE_DISK_BOOKING,       
	XAPP_RCM_CLASH_TYPE_DISK_IMMEDIATE,       /* By notification */			
	XAPP_RCM_CLASH_TYPE_ONE_MINUTE_BEFORE ,   /* By notification */	

	XAPP_RCM_CLASH_TYPE_LAST

} XAPP_RCM_CLASH_TYPE ;

typedef enum _XAPP_AUTO_MSG 
{
	XAPP_AUTO_MSG_UNDEFINED = 0,
	XAPP_AUTO_MSG_NOTIFY ,

	XAPP_AUTO_MSG_LAST

} XAPP_AUTO_MSG ;

enum XAPP_STATE{
	NONE=0,
	RUNNING,
	CLOSING,
	PROCESSING
};

typedef struct _XAPP_TIME
{	
	int minutes ;
	int seconds ;
	int milli ;

} XAPP_TIME ;

typedef struct _XAPP_CHANNEL_SET
{
	XUSHORT channels [XAPP_MAX_CHANNEL_SET] ;
	XUSHORT cycle [XAPP_MAX_CHANNEL_SET] ;
	int		num_channels ;

} XAPP_CHANNEL_SET ;


typedef struct _XAPP_PROG_SET
{
	XPROGHANDLE progs [XAPP_MAX_PROG_SET] ;
	int			num_progs ;

} XAPP_PROG_SET ;

typedef struct _XAPP_NOTIFICATION
{
	XNOTIFY_PAYLOAD notify ;
	XTIME		time ;

} XAPP_NOTIFICATION ;

typedef struct _XAPP_UNEXPECTED_NOTIFY
{
	XULONG notify_type ; 	/*from type XNOTIFY_TYPE */
	XULONG counter ; 
} XAPP_UNEXPECTED_NOTIFY;

typedef struct _AUTO_MESSAGE
{
	XAPP_AUTO_MSG	message_id;
	XAPP_NOTIFICATION	data;	
}AUTO_MESSAGE;
	

#ifdef XTVSER_CONFIG_PROJECT_MOR //Snigdhad:For MR implementation on MOR

#define XSIGNUP_READY	(0)
#define XSIGNUP_READY_ACTION_PENDING	(W_XSIGNUP_NOT_READY_YET)

#define SIGNUP_LIST_HANDLE_NAME "ENGINE_SIGNUP_LIST_SERIES_HANDLE"
#define SIGNUP_LIST_PUSH_HANDLE_NAME "ENGINE_SIGNUP_LIST_PUSH_HANDLE"



typedef enum 
    _XTV_COLLECTION_TYPE
    {
        XTV_COLLECTION_TYPE_NONE									= -1,
        XTV_COLLECTION_TYPE_SERIES									= 0,
        XTV_COLLECTION_TYPE_XPUSH									= 1,
		XTV_COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE				= 2,
		XTV_COLLECTION_TYPE_SERIES_PLUS_MANUAL_RECORD_RECURRENCE	= 3
    }XTV_COLLECTION_TYPE;

typedef struct 
	_XTV_SIGNUP_PROP
	{
		ULONG			group_id;
		ULONG			collection_exp_date;		
		XUCHAR			collection_name[MAX_SERIES_EVENT_NAME];
		XBOOL			pin_protected;
		XLONG			start_extension;
		XLONG			end_extension;
		XULONG			signup_priority;
		ULONG			signup_prop_type;
		ULONG 			disk_quota_type;
		ULONG 			deletion_action;
		ULONG 			booking_deletion_criteria;
		ULONG 			signup_visibility_flag;
		ULONG 			planner_visibility_flag;
		ULONG 			booking_play_flag;
		ULONG 			booking_strategy;
		ULONG 			num_content;
		ULONG 			dont_book_critereia;
		XTV_COLLECTION_TYPE collection_type;
		//LOCATOR 		locator; //Engine uses this
	}XTV_SIGNUP_PROP;




typedef struct _MANUAL_RECORD_BOOKING_OPTION
    {
        XULONG  manual_record_start_time                ;
        XULONG  manual_record_duration                  ;
        XULONG  manual_record_end_time                  ;
        XUSHORT manual_record_frequency                 ;       
        XUSHORT number_of_recordings_on_disk            ;   
        XUCHAR  manual_record_title[32];
    } MANUAL_RECORD_BOOKING;
	

typedef enum 
    _MANUAL_RECORD_FREQUENCY
    {
        MANUAL_RECORD_FREQUENCY_ONCE                = 0,
        MANUAL_RECORD_FREQUENCY_WEEKLY              = 1,
        MANUAL_RECORD_FREQUENCY_MONDAY_TO_FRIDAY    = 2,
        MANUAL_RECORD_FREQUENCY_SUNDAY_TO_THURSDAY  = 3,
        MANUAL_RECORD_FREQUENCY_DAILY               = 4
    } MANUAL_RECORD_FREQUENCY ;

typedef enum 
    _MANUAL_RECORD_FREQUENCY_WEEKLY_DAY
    {
        MANUAL_RECORD_FREQUENCY_WEEKLY_DAY_SUNDAY       = 0,
        MANUAL_RECORD_FREQUENCY_WEEKLY_DAY_MONDAY       = 1,
        MANUAL_RECORD_FREQUENCY_WEEKLY_DAY_TUESDAY      = 2,
        MANUAL_RECORD_FREQUENCY_WEEKLY_DAY_WEDNESDAY    = 3,
        MANUAL_RECORD_FREQUENCY_WEEKLY_DAY_THURSDAY     = 4,
        MANUAL_RECORD_FREQUENCY_WEEKLY_DAY_FRIDAY       = 5,
        MANUAL_RECORD_FREQUENCY_WEEKLY_DAY_SATURDAY     = 6
    } MANUAL_RECORD_FREQUENCY_WEEKLY_DAY ;

#endif



//for xml scripts report
extern FILE *xml_file;
extern XBOOL xml_file_exist;
extern char xml_file_name [100] ;
	

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*===========================================================================*/
/* Live functions section */

/*===========================================================================*/
XSTATUS XAPP_LIVE_Init ( void ) ;
/*!<
  \Description: Initializes the XAPP_LIVE module
  \Parameters:
      \- None      
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_LIVE_Viewing ( _in_ XUSHORT channel_key ) ;
/*!<
  \Description: Start live
  \Parameters:
      \- channel_key     The handle for the catalog.      
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_LIVE_EPG ( void ) ;
/*!<
  \Description: Start live on EPG service
  \Parameters:
      \- None      
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_LIVE_Iapp ( _in_ XUSHORT channel_key ) ;
/*!<
  \Description: 
  \Parameters:
      \- channel_key     The handle for the catalog.            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_LIVE_StandBy ( void ) ; 
/*!<
  \Description: 
  \Parameters:
      \- None            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_LIVE_OnPlayback ( void ) ;
/*!<
  \Description: 
  \Parameters:
      \- None            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_LIVE_HiddenScreen ( void ) ;
/*!<
  \Description: 
  \Parameters:
      \- None            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/



/* OR, instead of the above live APIs, have this single API: */

/*===========================================================================*/
XSTATUS XAPP_LIVE_Start ( _in_ XUSHORT   channel_key, 
					      _in_ XAPP_LIVE_TYPE type ) ;
/*!<
  \Description: 
  \Parameters:
      \- channel_key
	  \- type	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_LIVE_Stop ( void ) ; 
/*!<
  \Description: 
  \Parameters:
      \- None            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_LIVE_Stop_No_RB_Stop ( void ) ;
/*!<
  \Description: 
  \Parameters:
      \- None            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_LIVE_Viewing_No_RB_Stop ( _in_ XUSHORT channel_key );
/*!<
  \Description: Start live, no checking conflicts
  \Parameters:
      \- channel_key     The handle for the catalog.      
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_LIVE_GetTuner ( _out_ XULONG * tuner_num ) ;
/*!<
  \Description: This is usefull for result testing 
				- to see where the current live is
  \Parameters:
      \- tuner_num 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_LIVE_GetChannel ( _out_ XUSHORT * channel_key ) ;
/*!<
  \Description: 
  \Parameters:
      \- channel_key             
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_LIVE_GetLastChannelkey( _out_ XUSHORT *last_channel_key);
/*!<
  \Description: 
  \Parameters:
      \- last_channel_key             
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
/*===========================================================================*/
XSTATUS XAPP_LIVE_GetLastLiveConfig( _out_ XPVR_LIVE_CONFIG *last_live_config ) ;
/*!<
  \Description: 
  \Parameters:
      \- last_live_config             
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
/*===========================================================================*/
XSTATUS XAPP_LIVE_SetLastChannelkey( _in_ XLONG last_channel_key);
/*!<
  \Description: 
  \Parameters:
      \- last_channel_key             
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
/*===========================================================================*/
XSTATUS XAPP_LIVE_SetLastLiveConfig( _in_ XPVR_LIVE_CONFIG *last_live_config );
/*!<
  \Description: 
  \Parameters:
      \- last_live_config             
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
/* RB functions section */

/*===========================================================================*/
XSTATUS XAPP_RB_Init ( void ) ;
/*!<
  \Description: Inits the XAPP_RB module
  \Parameters:
      \- None      
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_RB_Start ( void ) ;
/*!<
  \Description: Starts the RB on the current live channel.
				If there is no active live, return XSTATUS_ERROR.
				If there is already RB on, returns XSTATUS_ERROR.
  \Parameters:
      \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred, or there is no live, 
		or there is alrready an active RB.
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_RB_Stop ( void ) ;
/*!<
  \Description: Stops the current RB recording if it exists. 
				If there is no RB - returns XSTATUS_ERROR.
  \Parameters:
      \- None            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
/*===========================================================================*/
XSTATUS XAPP_RB_StartPlay ( _in_ XLONG            speed ,  
                            _in_ XPOSITION_OFFSET origin , 
                            _in_ XLONG            position_in_ms ) ;
/*!<
  \Description: Starts play the RB file at a specific speed
  \Parameters:
      \- speed
	  \- origion
	  \- position_in_ms	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_RB_StopPlay ( void ) ;
/*!<
  \Description: Stops the active RB playback
  \Parameters:
      \- None            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_RB_SetSpeed ( _in_ XLONG speed ) ;
/*!<
  \Description: Sets the RB speed
  \Parameters:
      \- speed            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
XSTATUS XAPP_RB_GetReviewBufferLocatorType (_out_ XUCHAR *  locator_type ) ;
/*!<
  \Description: 
  \Parameters:
      \- None            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_RB_GetSpeed (_out_ XLONG * speed) ;
/*!<
  \Description: Retrieves the RB speed
  \Parameters:
      \- speed            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_RB_SetPosition ( _in_ XPOSITION_OFFSET  origin, 
                              _in_ XLONG             position_in_ms) ;
/*!<
  \Description: Sets the RB position
  \Parameters:
      \- origin
	  \- position_in_ms            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_RB_GetPosition ( _out_ XLONG             * position_in_ms) ;
/*!<
  \Description: Retrieves the RB position, relative to the beginning of file
  \Parameters:      
	  \- position_in_ms            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_RB_CatchUpToLive ( void ) ;
/*!<
  \Description: Stops the RB playback and starts the live viewing
  \Parameters:
      \- None            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_RB_LivePause ( void ) ;
/*!<
  \Description: Sets the RB playback speed to 0. If there is no playback active -
				Starts the RB playback and then sets the speed to 0.
  \Parameters:
      \- None            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_RB_SaveItem ( _in_ XPROGHANDLE prog_handle ) ;

/*!<
  \Description: 
  \Parameters:
      \- prog_handle	           
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_RB_GetReviewBufferInfo ( _out_ XPVR_RB_INFO * info ) ;

/*!<
  \Description: 
  \Parameters:
      \- info
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_RB_CATALOG_Open ( _in_ XUCHAR * cat_name) ;
/*!<
  \Description: 
  \Parameters:
      \- cat_name
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_RB_GetAllItems ( _out_ XPROGHANDLE * handles , 
						      _out_ XUCHAR		* names[XAPP_MAX_NAME]) ;
/*!<
  \Description: 
  \Parameters:
      \- handles
	  \- names
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_RB_GetItem ( _in_ int index, 
						  _out_ XPROGHANDLE * prog_handle , 
						  _out_ XUCHAR		* name ) ;
/*!<
  \Description: 
  \Parameters:
      \- prog_handle
	  \- name
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_RB_CATALOG_Close ( void ) ;
/*!<
  \Description: 
  \Parameters:
      \- None	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_RB_IsActive ( _out_ XBOOL * is_rb_on ) ;
/*!<
  \Description: 
  \Parameters:
      \- is_rb_on 	             
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_RB_GetCurrentPlayingEvent ( _out_ XUSHORT * event_id ) ;
/*!<
  \Description: 
  \Parameters:
      \- event_id 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_RB_GetHandle ( _out_ XPVR_RB_HANDLE * rb_handle ) ;
/*!<
  \Description: 
  \Parameters:
      \- event_id 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_RB_PauseSpeedLed ( void  ) ;
/*!<
  \Description: pause spinning led when reached the begin/end of RB
  \Parameters:         
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
/*===========================================================================*/
XSTATUS XAPP_RB_IsPlayBackActive ( _out_ XBOOL * is_rb_on  ) ;
/*!<
  \Description: 
  \Parameters:         
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
/*===========================================================================*/
XSTATUS XAPP_RB_StopReviewBuffer ( void ) ;
/*!<
  \Description: 
  \Parameters:         
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
/*===========================================================================*/
/* Playback functions section */

/*===========================================================================*/
XSTATUS XAPP_PLAY_Init ( void ) ;
/*!<
  \Description: Inits the XAPP_PLAY module
  \Parameters:
      \- None      
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_PLAY_Start ( _in_ XPROGRAM_ID      prog_id,
                          _in_ XLONG            speed,
						  _in_ XPOSITION_OFFSET origin,
						  _in_ XLONG            position_in_ms ) ;
/*!<
  \Description: Starts playback of a specific program
  \Parameters:
      \- prog_id
	  \- speed
	  \- origin
	  \- position_in_ms            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_PLAY_Stop ( void ) ; 
/*!<
  \Description: Stops the active playback if it exists. 
  \Parameters:
      \- None            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_PLAY_SetPosition ( _in_ XPOSITION_OFFSET origin,
                                _in_ XLONG            position_in_ms ) ; 
/*!<
  \Description: Sets the playback position if it exists
  \Parameters:
      \- origin
	  \- position_in_ms            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_PLAY_GetRecordTime ( _out_ XTIME * time) ;
/*!<
  \Description: 
  \Parameters:
      \- time            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_PLAY_SetSpeed ( _in_ XLONG       speed ) ;
/*!<
  \Description: Sets the current playback speed (if it exists)
  \Parameters:
      \- speed            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_PLAY_GetSpeed ( _in_ XLONG       * speed ) ;
/*!<
  \Description: 
  \Parameters:
      \- speed            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_PLAY_Pause  ( void ) ; 
/*!<
  \Description: Sets the current playback speed to 0 
  \Parameters:
      \- None            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_PLAY_StartEx ( _in_ XPROGRAM_ID      prog_id,
                            _in_ XLONG            speed,
                            _in_ XPOSITION_OFFSET origin,
                            _in_ XLONG            position_in_ms ,
                            _in_ XBOOL            is_preview_mode ) ;
/*!<
  \Description: 
  \Parameters:
      \- prog_id
	  \- speed
	  \- origin
	  \- position_in_ms
	  \- is_preview_mode	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_PLAY_IsActive ( _out_ XBOOL * is_playback ) ;
/*!<
  \Description: Determines whether there is an active playback or not
  \Parameters:
      \- is_playback 	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_PLAY_PauseSpeedLed ( void );  
/*!<
  \Description: pause spinning led when reached the begin/end of playback
  \Parameters:    
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/


/*===========================================================================*/
/* Catalog functions section */

/*===========================================================================*/
XSTATUS XAPP_CTLG_Init ( void ) ; 
/*!<
  \Description: Initializes the XAPP_CTLG module
  \Parameters:
      \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_CTLG_Open ( _in_ XUCHAR         * cat_name, 
                         _in_out_ XCATHANDLE * cat_handle ) ; 
/*!<
  \Description: Opens a catalog
  \Parameters:
      \- cat_name
	  \- cat_handle            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_CTLG_Close ( _in_ XCATHANDLE cat_handle ) ; 
/*!<
  \Description: Closes a catalog
  \Parameters:
      \- cat_handle             
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_CTLG_GetNumItems ( _out_ XULONG    * num_items) ;
/*!<
  \Description: Retrieves the number of entries in the catalog
  \Parameters:
      \- num_items		The number of items in the catalog, according to the filter            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_CTLG_GetItem ( _in_  XULONG        index,
                            _out_ XPROGHANDLE * prog_handle ) ; 
/*!<
  \Description: 
  \Parameters:      
	  \- index
	  \- prog_handle            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_CTLG_DeleteItem ( _in_ XPROGHANDLE prog_handle ) ; 
/*!<
  \Description: Delete the given program from the catalog
  \Parameters:
      \- prog_handle             
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_CTLG_DeleteAll ( void ) ; 
/*!<
  \Description: Deletes all entries from the catalog
  \Parameters:
      \- None   
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_CTLG_SetFilterSort ( _in_ XFILTER_FUNC_TYPE  filter_type,
                                _in_ XSORT_FUNC_TYPE    sort_type ) ; 
/*!<
  \Description: 
  \Parameters:
      \- filter_type
	  \- sort_type            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_CTLG_StopRecording ( _in_ XPROGHANDLE prog_handle ) ; 
/*!<
  \Description: Stops the recording of the given program
  \Parameters:
      \- prog_handle            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_CTLG_ResumeRecording ( _in_ XPROGHANDLE prog_handle ) ;
/*!<
  \Description: 
  \Parameters:
      \- prog_handle             
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_CTLG_UpgradeReminder ( _in_ XPROGHANDLE prog_handle ,
								    _out_ XAPP_RCM_CLASH_TYPE * book_type ) ;
/*!<
  \Description: 
  \Parameters:
      \- prog_handle 
	  \- book_type
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_CTLG_DowngradeRecording ( _in_ XPROGHANDLE prog_handle ,
									   _out_ XAPP_RCM_CLASH_TYPE * book_type ) ;
/*!<
  \Description: 
  \Parameters:
      \- prog_handle             
	  \- book_type             
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_CTLG_RollbackUpgrade ( _in_ XPROGHANDLE prog_handle ,
									_in_ XAPP_RCM_CLASH_TYPE  book_type ) ;
/*!<
  \Description: 
  \Parameters:
      \- prog_handle
	  \- book_type	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_CTLG_GetProperty ( _in_  XPROGHANDLE     prog_handle, 
								_in_  XCATALOG_PROP   prop_num,                              
								_out_ XDATA        * data_val,
								_out_ XBOOL         * bool_val,
								_out_ XUCHAR        * string_val,
								_out_ XULONG        * number_val ) ;
/*!<
  \Description: 
  \Parameters:
      \- prop_num
	  \- data_val
	  \- bool_val
	  \- string_val
	  \- number_val            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_CTLG_SetProperty (_in_ XCATALOG_PROP   prop_num,
                             _out_ XUCHAR       * val ) ;
/*!<
  \Description: Sets the property accoring to the given value. 
                       Converts the given val to the 
  \Parameters:      
      \- prog_num      The handle for the item to be updated.
      \- val               The property to set - in a string representation
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_CTLG_GetEventStatus ( _in_  XPROGHANDLE    prog_handle,                                 
                                 _out_ XAPP_RECORD_EVENT_STATUS * val ) ;
/*!<
  \Description: 
  \Parameters:      
      \- prog_handle       
      \- val               
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_CTLG_GetRecordReason ( _in_  XUSHORT          event_id,                                 
                                  _out_ XRECORD_REASON * val ) ;
/*!<
  \Description: 
  \Parameters:      
      \- prog_handle       
      \- val               
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_CTLG_IsEventInPlanner ( _in_  XUSHORT event_id,                                 
                                   _out_ XBOOL * in_planner ) ;
/*!<
  \Description: 
  \Parameters:      
      \- prog_handle       
      \- val               
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_CTLG_IsEventDisappeared ( _in_  XUSHORT event_id,                                 
                                     _out_ XBOOL * in_disappeared ) ;
/*!<
  \Description: 
  \Parameters:      
      \- prog_handle       
      \- val               
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_CTLG_GetRealDuration (  _in_  int			index,
									 _out_ XDURATION  *	real_duration ) ;
/*!<
  \Description: 
  \Parameters:      
      \- index 
      \- duration 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_CTLG_ApproxedFreeDisk (  _in_  XBOOL	add_deleted ,
									  _in_  XBOOL  	remove_booked ,
									  _out_ XULONG * size ) ;
/*!<
  \Description: 
  \Parameters:      
      \- add_deleted 
      \- remove_booked
	  \- size
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_CTLG_GetPropNumber ( _in_ XPROGHANDLE		prog_handle,
								  _in_ XCATALOG_PROP	prop,
								  _out_ XULONG       *	num_val ) ;
/*!<
  \Description: 
  \Parameters:
      \- prog_id
	  \- prog_handle
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
/*===========================================================================*/
XSTATUS XAPP_CTLG_GetPropNumberUCHAR ( _in_ XPROGHANDLE		prog_handle,
								  _in_ XCATALOG_PROP	prop,
								  _out_ XUCHAR       *	num_val ) ;
/*!<
  \Description: 
  \Parameters:
      \- prog_id
	  \- prog_handle
	  \- num_val
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
/*===========================================================================*/
XSTATUS XAPP_CTLG_GetPropNumberUSHORT ( _in_ XPROGHANDLE		prog_handle,
								  _in_ XCATALOG_PROP	prop,
								  _out_ XUSHORT       *	num_val ) ;
/*!<
  \Description: 
  \Parameters:
      \- prog_id
	  \- prog_handle
	  \- num_val
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
/*===========================================================================*/
XSTATUS XAPP_CTLG_SetPropNumber ( _in_ XPROGHANDLE		prog_handle,
								  _in_ XCATALOG_PROP	prop,
								  _in_ XULONG       	num_val ) ;
/*!<
  \Description: 
  \Parameters:
      \- prog_id
	  \- prog_handle
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_CTLG_GetPropString ( _in_ XPROGHANDLE		prog_handle,
								  _in_ XCATALOG_PROP	prop,
								  _out_ XUCHAR       *	string_val ) ;
/*!<
  \Description: 
  \Parameters:
      \- prog_id
	  \- prog_handle
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_CTLG_SetPropString ( _in_ XPROGHANDLE		prog_handle,
								  _in_ XCATALOG_PROP	prop,
								  _in_ XUCHAR       *	string_val ) ;
/*!<
  \Description: 
  \Parameters:
      \- prog_id
	  \- prog_handle
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_CTLG_GetPropBool ( _in_ XPROGHANDLE	prog_handle,
								_in_ XCATALOG_PROP	prop,
								_out_ XBOOL       *	bool_val ) ;
/*!<
  \Description: 
  \Parameters:
	  \- prog_handle
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_CTLG_SetPropBool ( _in_ XPROGHANDLE	prog_handle,
								_in_ XCATALOG_PROP	prop,
								_in_ XBOOL       	bool_val ) ;
/*!<
  \Description: 
  \Parameters:
	  \- prog_handle
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_CTLG_GetPropData ( _in_ XPROGHANDLE	prog_handle,
								_in_ XCATALOG_PROP	prop,
								_in_out_ XDATA    * data_val ) ;
/*!<
  \Description: 
  \Parameters:
	  \- prog_handle
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_CTLG_SetPropData ( _in_ XPROGHANDLE	prog_handle,
								_in_ XCATALOG_PROP	prop,
								_in_out_ XCDATA   * data_val ) ;
/*!<
  \Description: 
  \Parameters:
	  \- prog_handle
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_CTLG_GetPropertyInfo ( _in_ XCATALOG_PROP	 prop ,
								    _out_ XUSHORT	   * num_items ,  
								    _out_ XPROP_TYPE   * type ) ;
/*!<
  \Description: 
  \Parameters:
	  \- prop
	  \- num_items
	  \- type
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/* Booking */

/*===========================================================================*/
XSTATUS XAPP_CTLG_BookReminder ( _in_ XUSHORT          channel_key,                               
                                 _in_  XTIME         * time,                                
                                 _out_ XPROGHANDLE   * prog_handle) ;
/*!<
  \Description: 
  \Parameters:
      \- channel_key
	  \- time
	  \- prog_handle            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_CTLG_BookRecording ( _in_  XUSHORT        channel_key,
                                  _in_  XTIME        * time, 
                                  _out_ XPROGHANDLE  * prog_handle,
								  _in_  XBOOL			is_hd ) ;
/*!<
  \Description: 
  \Parameters:
      \- channel_key
	  \- time		 - time between the event's start time and end time					
	  \- prog_handle            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_CTLG_BookRecordingAtDelta ( _in_  XUSHORT       channel_key ,										 
										 _in_  int			 delta ,
                                         _out_ XPROGHANDLE * prog_handle,
										 _in_  XBOOL		 is_hd) ;
/*!<
  \Description: Books the event at time T + delta for recording
  \Parameters:
      \- channel_key				
	  \- delta			- time in minutes
	  \- prog_handle            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_CTLG_BookReminderAtDelta ( _in_  XUSHORT       channel_key,
									    _in_   int			delta , 
                                        _out_ XPROGHANDLE * prog_handle ) ;
/*!<
  \Description: Books the event at time T + delta for reminder
  \Parameters:
      \- channel_key	
	  \- delta
	  \- prog_handle            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
/*===========================================================================*/
XSTATUS XAPP_CTLG_BookManualAtDelta ( _in_  XUSHORT               channel_key,
                               _in_  XULONG  delta,                             
                               _in_  XBOOKING_STRATEGY     strategy,
                               _in_  XRECORD_MAN_FREQUENCY frequency,                                                                                                                                                                                                                  
				   _in_  XDURATION			   duration, 
                               _out_ XPROGHANDLE         * prog_handle ) ;
/*!<
  \Description: 
  \Parameters:
      \- channel_key
	  \- delta
	  \- strategy
	  \- frequency
	  \- duration
	  \- prog handle            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/


/*===========================================================================*/
XSTATUS XAPP_CTLG_BookManual ( _in_  XUSHORT               channel_key,
                               _in_  XTIME                 time,                             
                               _in_  XBOOKING_STRATEGY     strategy,
                               _in_  XRECORD_MAN_FREQUENCY frequency,                                                                                                                                                                                                                  
							   _in_  XDURATION			   duration, 
                               _out_ XPROGHANDLE         * prog_handle ) ;
/*!<
  \Description: 
  \Parameters:
      \- channel_key
	  \- time
	  \- strategy
	  \- frequency
	  \- duration
	  \- prog handle           
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_CTLG_BookChildEvent ( _in_  XUSHORT        channel_key,
                                   _in_  XTIME        * time,                                                                                                                                                                                    
                                   _out_ XPROGHANDLE  * prog_handle) ;
/*!<
  \Description: 
  \Parameters:
      \- channel_key
	  \- time
	  \- prog_handle            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_CTLG_AddItemFromRB  ( _in_ XPROGHANDLE prog_handle ) ;
/*!<
  \Description: 
  \Parameters:
      \- prog_handle            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_CTLG_Commit ( _in_ XPROGHANDLE prog_handle ) ;
/*!<
  \Description: 
  \Parameters:
      \- prog_handle            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_CTLG_Rollback ( _in_ XPROGHANDLE prog_handle ) ;
/*!<
  \Description: 
  \Parameters:
      \- prog_handle            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_CTLG_StartProcess ( _in_ XPROGHANDLE prog_handle ) ;
/*!<
  \Description: calls XCATALOG_StartProcess 
  \Parameters:
      \- prog_handle            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_CTLG_FinishProcess ( _in_ XPROGHANDLE prog_handle , 
								  _in_ XBOOL do_commit ) ; 
/*!<
  \Description: calls XCATALOG_FinishProcess with do_commit	
  \Parameters:
	  \- prog_handle
      \- do_commit 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_CTLG_FindById ( _in_ XPROGRAM_ID prog_id ,
							 _out_ XPROGHANDLE * prog_handle ) ;
/*!<
  \Description: 
  \Parameters:
      \- prog_id
	  \- prog_handle
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_CTLG_Lock ( void ) ;
/*!<
  \Description: 
  \Parameters:
      \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_CTLG_Unlock ( void ) ;
/*!<
  \Description: 
  \Parameters:
      \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/


/*===========================================================================*/
/* Setup functions section */


/*===========================================================================*/
XSTATUS XAPP_SETUP_Init ( void ) ;
/*!<
  \Description: 
  \Parameters:
      \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_SETUP_SetDefault ( void ) ;
/*!<
  \Description: 
  \Parameters:
      \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_SETUP_SetFavoriteAudioLanguage ( _in_out_ XDATA * langs ) ;
/*!<
  \Description: 
  \Parameters:
      \- langs
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_SETUP_GetFavoriteAudioLanguage ( _in_out_ XDATA * langs ) ;
/*!<
  \Description: 
  \Parameters:
      \- langs
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_SETUP_SetFavoriteSubtitleLanguage ( _in_out_ XDATA * langs ) ;
/*!<
  \Description: 
  \Parameters:
      \- langs 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_SETUP_GetFavoriteSubtitleLanguage ( _in_out_ XDATA * langs ) ;
/*!<
  \Description: 
  \Parameters:
      \- langs
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_SETUP_SetClosedCaptions ( _in_ XBOOL on  ) ;
/*!<
  \Description: 
  \Parameters:
      \- on
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_SETUP_GetClosedCaptions ( _out_ XBOOL * on  ) ;
/*!<
  \Description: 
  \Parameters:
      \- on
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_SETUP_SetShowRedundantSubtitle ( _in_ XBOOL show ) ;
/*!<
  \Description: 
  \Parameters:
      \- show	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_SETUP_GetShowRedundantSubtitle ( _out_ XBOOL * show ) ;
/*!<
  \Description: 
  \Parameters:
      \- show	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_SETUP_SetTimeBeforeReminder ( _in_ XDURATION duration ) ;
/*!<
  \Description: 
  \Parameters:
      \- duration
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_SETUP_GetTimeBeforeReminder ( _out_ XDURATION * duration ) ;
/*!<
  \Description: 
  \Parameters:
      \- duration
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_SETUP_SetDiskSizeLimit ( _in_ XDURATION duration ) ;
/*!<
  \Description: 
  \Parameters:
      \- duration
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_SETUP_GetDiskSizeLimit ( _out_ XDURATION * duration ) ;
/*!<
  \Description: 
  \Parameters:
      \- duration
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_SETUP_SetDefaultAverageBitrate ( _in_ XULONG bitrate ) ;
/*!<
  \Description: 
  \Parameters:
      \- bitrate 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_SETUP_GetDefaultAverageBitrate ( _out_ XULONG * bitrate ) ;
/*!<
  \Description: 
  \Parameters:
      \- bitrate	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_SETUP_SetAllowedLatency ( _in_ XDURATION duration ) ;
/*!<
  \Description: 
  \Parameters:
      \- duration	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_SETUP_GetAllowedLatency ( _out_ XDURATION * duration ) ;
/*!<
  \Description: 
  \Parameters:
      \- duration
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_SETUP_SetDeletionMode ( _in_ XDEL_MODE mode ) ;
/*!<
  \Description: 
  \Parameters:
      \- mode	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_SETUP_GetDeletionMode ( _out_ XDEL_MODE * mode ) ;
/*!<
  \Description: 
  \Parameters:
      \- mode  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_SETUP_SetLedMode ( _in_ XLED_MODE mode ) ;
/*!<
  \Description: 
  \Parameters:
      \- mode	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_SETUP_GetLedMode ( _out_ XLED_MODE * mode ) ;
/*!<
  \Description: 
  \Parameters:
      \- mode	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_SETUP_GetLastPlayedProg ( _out_ XPROGRAM_ID * prog_id ) ;
/*!<
  \Description: 
  \Parameters:
      \- prog_id
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_SETUP_SetEndRecordGuardTime ( _in_ XDURATION duration) ;
/*!<
  \Description: 
  \Parameters:
      \- duration
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_SETUP_GetEndRecordGuardTime ( _out_ XDURATION * duration  ) ;
/*!<
  \Description: 
  \Parameters:
      \- duration
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_SETUP_SetStartRecordGuardTime ( _in_ XDURATION duration ) ;
/*!<
  \Description: 
  \Parameters:
      \- duration
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_SETUP_GetStartRecordGuardTime ( _out_ XDURATION * duration ) ;
/*!<
  \Description: 
  \Parameters:
      \- 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_SETUP_SetGracePeriod ( _in_ XDURATION duration ) ;
/*!<
  \Description: 
  \Parameters:
      \- duration
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_SETUP_GetGracePeriod ( _out_ XDURATION * duration ) ;
/*!<
  \Description: 
  \Parameters:
      \- duration
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_SETUP_SetReviewBufferDuration ( _in_ XDURATION duration ) ;
/*!<
  \Description: 
  \Parameters:
      \- duration
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_SETUP_GetReviewBufferDuration ( _out_ XDURATION * duration ) ;
/*!<
  \Description: 
  \Parameters:
      \- duration
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_SETUP_SetNumAvailableTuners ( _in_ XULONG num_tuners ) ;
/*!<
  \Description: 
  \Parameters:
      \- num_tuners
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_SETUP_GetNumAvailableTuners ( _out_ XULONG * num_tuners ) ;
/*!<
  \Description: 
  \Parameters:
      \- num_tuners
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
/* Schedule information functions section */

/*===========================================================================*/
XSTATUS XAPP_SCHED_Init ( void ) ;
/*!<
  \Description: Inits the XAPP_SCHED module
  \Parameters:
      \- None      
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_SCHED_GetServiceName ( _in_	MWARE_SERVICE_REF	* service_ref,
									_out_	XUCHAR				* service_name ) ;
/*!<
  \Description: 
  \Parameters:
      \- service_ref
	  \- service_name
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_SCHED_GetServiceType ( _in_	MWARE_SERVICE_REF	* service_ref,
									_out_	XUSHORT				* service_type ) ;
/*!<
  \Description: 
  \Parameters:
      \- service_ref
	  \- service_type
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_SCHED_ServiceToChannel  ( _in_  MWARE_SERVICE_REF	* service_ref,
									   _out_ XULONG				* channel_key ) ;
/*!<
  \Description: 
  \Parameters:
      \- service_ref
	  \- channel_key 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_SCHED_GetServiceRef  ( _in_	XULONG				channel_key, 
							        _out_	MWARE_SERVICE_REF	*service_ref ) ;
/*!<
  \Description: 
  \Parameters:
      \- cahnnel_key
	  \- service_ref 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_SCHED_GetNumberOfServices ( _out_ XUSHORT	* num_services );
/*!<
  \Description: 
  \Parameters:
      \- num_services            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_SCHED_GetEventInfo (  _in_	MWARE_SERVICE_REF * service_ref,
							  _in_	MWARE_TIME		  * time,
							  _in_	MWARE_PF		    present_following,
							  _out_	MWARE_EVENT_INFO  * event_info ) ;
/*!<
  \Description: 
  \Parameters:
      \- service_ref
	  \- time
	  \- present_following
	  \- event_info            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_SCHED_GetCurrentTime ( _out_ MWARE_TIME * current_time ) ;
/*!<
  \Description: 
  \Parameters:
      \- current_time            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_SCHED_GetChannelKey ( _in_ int index, 
				                   _out_ XUSHORT * channel_key) ;
/*!<
  \Description:     
  \Parameters:
      \- index
	  \- channel_key
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_SCHED_ConvertMwTimeToAnsiTimeGMT ( _in_ MWARE_TIME * mw_time,
								        	 _out_ struct tm * ansi_time ) ;
/*!<
  \Description:     
  \Parameters:
      \- mw_time
	  \- ansi_time
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_SCHED_ConvertMwTimeToAnsiTimeLocal ( _in_ MWARE_TIME * mw_time,
								        	 _out_ struct tm * ansi_time ) ;
/*!<
  \Description:     
  \Parameters:
      \- mw_time
	  \- ansi_time
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_SCHED_GetLiveService ( _out_ XUSHORT * channel_key ) ;
/*!<
  \Description:     Retrieves the channel that the live is currently on,
					Or XAPP_ILLEGAL_CHANNEL if there is no live
  \Parameters:
      \- channel_key	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_SCHED_GetLogicalChannelId ( _in_	MWARE_SERVICE_REF * service_ref,
										 _out_	int				  * channel_id ) ;
/*!<
  \Description:     Retrieves the channel that the live is currently on,
					Or XAPP_ILLEGAL_CHANNEL if there is no live
  \Parameters:
      \- service_ref	  
	  \- channel_id
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_SCHED_IsEventPPV ( _in_	MWARE_SERVICE_REF	* service_ref,
								_in_	MWARE_TIME			* time,
								_in_	MWARE_PF			  present_following,
								_out_	XBOOL				* is_ppv ) ;
/*!<
  \Description:     Retrieves the channel that the live is currently on,
					Or XAPP_ILLEGAL_CHANNEL if there is no live
  \Parameters:
      \- service_ref	  
	  \- time	  
	  \- present_following	  
	  \- is_ppv	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
 

/*===========================================================================*/
/* Client functions section */

/*===========================================================================*/
XSTATUS  XAPP_CLIENT_Open ( _in_ XUCHAR      * client_name,
					  _out_ XCLIENT_ID * client_id ) ;
/*!<
  \Description: 
  \Parameters:
      \- client_name
	  \- client_id            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_CLIENT_AddNotifications ( _in_ int msg_group ) ;
/*!<
  \Description: 
  \Parameters:
      \- msg_group            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_CLIENT_Close ( _in_ XCLIENT_ID client_id ) ;
/*!<
  \Description: 
  \Parameters:
      \- client_id            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/


/*===========================================================================*/
/* RCM functions section */

/*===========================================================================*/
XSTATUS XAPP_RCM_Init ( void ) ;
/*!<
  \Description:  Initialized the XAPP_RCM module
  \Parameters:
      \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_RCM_GetSessionHandle ( _out_ XRCM_SESSION_HANDLE * session_handle ) ;
/*!<
  \Description: 
  \Parameters:
      \- session_handle            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_RCM_BeginConflictSession ( void ) ;
/*!<
  \Description: Should be called only after a conflict handle exists, i.e, after the user 
				called XRCM_GetConflictHandle, or a notification had arrived regarding a conflict,
				and one of the following were called XAPP_RCM_TunerBooking, XAPP_RCM_OneMinuteBefore,
				XAPP_RCM_DiskBooking, XAPP_RCM_DiskImmediate, XAPP_RCM_TunerImmediate.
				Must call XAPP_RCM_Close after calling this function to close the conflict 
				session and release the conflict handle.
  \Parameters:
      \- None            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_RCM_EndConflictSession ( void ) ;
/*!<
  \Description: 
  \Parameters:
      \- None            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_RCM_ReleaseConflictHandle ( void ) ;
/*!<
  \Description: 
  \Parameters:
      \- None            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_RCM_GetTuneOptions (  _out_	XRCM_TUNE_OPTIONS	* tune_options ) ; 
/*!<
  \Description: 
  \Parameters:
      \- tune_options - pointer to array of channel keys, which can be tuned to.
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_RCM_GetCatalogItemProgId ( _in_ int index, 
								         _out_ XPROGRAM_ID * prog_id ) ;
/*!<
  \Description: 
  \Parameters:
      \- job
	  \- prog_id            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_RCM_IsTunerBookingConflict ( _out_ XBOOL * exists ) ;
/*!<
  \Description: 
  \Parameters:
      \- exists            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_RCM_IsTunerImmediateConflict (_in_  XUSHORT channel_key,  
									        _out_ XBOOL   * exists ) ;
/*!<
  \Description: 
  \Parameters:
      \- channel_key
      \- exists            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_RCM_IsDiskBookingConflict ( _out_ XBOOL * exists ) ;
/*!<
  \Description: 
  \Parameters:
      \- exists             
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_RCM_TunerBooking   ( _in_  XPROGHANDLE		  prog_handle ,  								   
								   _in_  XAPP_RCM_CLASH_TYPE clash_type , 
								   _out_ XBOOL				* exists ) ;
/*!<
  \Description: 
  \Parameters:
      \- prog_handle
	  \- clash_type
      \- exists            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS   XAPP_RCM_OneMinuteBefore   ( _in_  XRCM_CONFLICT_HANDLE conflict_handle ) ;
/*!<
  \Description: 
  \Parameters:
      \- conflict_handle	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_RCM_TunerImmediate   ( _in_ XUSHORT channel_key , 
									 _in_  XPVR_LIVE_STRATEGY strategy , 
									 _in_  XPRIORITY priority ,
									 _out_ XBOOL * conflict_exists  ) ;
/*!<
  \Description: 
  \Parameters:
	  \-  channel_key
	  \-  strategy
	  \-  priority     
	  \-  conflict_exists      
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_RCM_TunerImmediateForViewing    ( _in_ XUSHORT channel_key ,
											    _out_ XBOOL * conflict_exists  ) ;
/*!<
  \Description: 
  \Parameters:
	  \-  channel_key
	  \-  conflict_exists      
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_RCM_TunerImmediateForEPG ( _out_ XBOOL * conflict_exists  ) ;
/*!<
  \Description: 
  \Parameters:
	  \-  conflict_exists      
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_RCM_Close ( void ) ;
/*!<
  \Description: 
  \Parameters:
      \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_RCM_DiskBooking ( _in_  XPROGHANDLE		  prog_handle , 
								_out_ XBOOL				* exists  ) ;
/*!<
  \Description: 
  \Parameters:
      \- prog_handle
      \- exists     
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_RCM_DiskImmediate ( _in_  XRCM_CONFLICT_HANDLE conflict_handle ) ;
/*!<
  \Description: 
  \Parameters:
      \- 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

#ifdef XAPP_PROJECT_XTV6

/*===========================================================================*/
XSTATUS XAPP_RCM_GetDiskConflictMode ( _out_ E_XRCM_DISK_CONF_MODE *p_disk_conf_mode) ;
/*!<
/*!<
  \Description:  
  \Parameters:
      \- p_disk_conf_mode,
  \Returns:
      - XSTATUS_OK            Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/


/*===========================================================================*/
XSTATUS XAPP_RCM_GetConflictType ( _out_ XRCM_CONFLICT_TYPE  *p_conflict_type) ; 
/*!<
  \Description:  
  \Parameters:
      \- p_conflict_type,
  \Returns:
      - XSTATUS_OK            Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

#else //if NOT XTV6
/*===========================================================================*/
XSTATUS  XAPP_RCM_GetConflictInfo ( _out_ XRCM_CONFLICT_INFO * p_info ) ;
/*!<
  \Description: 
  \Parameters:
      \- p_info            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

#endif //end if XAPP_PROJECT_XTV6

/*===========================================================================*/
XSTATUS  XAPP_RCM_IsResolved ( _out_ XBOOL * is_resolved ) ;
/*!<
  \Description: 
  \Parameters:
      \- is_resolved    
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_RCM_BasicQuery  ( _out_ XPROGHANDLE prog_handles [XAPP_RCM_MAX_JOBS], 
							    _out_ int *	jobs ) ;
/*!<
  \Description: 
  \Parameters:
	  \- prog_handle            
      \- jobs            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_RCM_AdvancedQuery ( _out_ XPROGHANDLE prog_handles [XAPP_RCM_MAX_JOBS] , 
							      _out_ int *	jobs ) ;
/*!<
  \Description: 
  \Parameters:
      \- jobs            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_RCM_MonitorQuery ( _out_ XPROGHANDLE prog_handles [XAPP_RCM_MAX_JOBS] , 
							     _out_ int *	jobs  ) ;
/*!<
  \Description: 
  \Parameters:
      \- prog_handles           
	  \- jobs
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_RCM_AffectingQuery ( _out_ XPROGHANDLE prog_handles [XAPP_RCM_MAX_JOBS] , 
							       _out_ int *	jobs   ) ;
/*!<
  \Description: 
  \Parameters:
       \- prog_handles            
	  \- jobs           
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_RCM_DependentQuery ( _out_ XPROGHANDLE prog_handles [XAPP_RCM_MAX_JOBS] , 
							       _out_ int *	jobs   ) ;
/*!<
  \Description: 
  \Parameters:
      \- prog_handles            
	  \- jobs 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_RCM_UpdateResolution ( _in_ int event_index )  ;
/*!<
  \Description: 
  \Parameters:
      \- event_index   
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_RCM_CommitAnyway( _out_ XBOOL * is_resolved ) ; 
/*!<
  \Description: 
  \Parameters:
      \- is_resolved
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_RCM_CommitIfResolved ( _out_ XBOOL * is_resolved ) ;
/*!<
  \Description: 
  \Parameters:
      \- is_resolved            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_RCM_TestResolution ( void ) ;
/*!<
  \Description: 
  \Parameters:
      \- None            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS  XAPP_RCM_CheckConflicts ( _in_ XPROGHANDLE prog_handle , 
								   _in_ XAPP_RCM_CLASH_TYPE clash_type ,
								   _out_ XBOOL * do_commit) ;
/*!<
  \Description: 
  \Parameters:
      \- prog_handle
	  \- clash_type
	  \- do_commit
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_RCM_CheckImmediateConflicts ( _in_ XLOCATOR    locator ,										   
								           _in_ XAPP_RCM_CLASH_TYPE clash_type,
										   _in_ XPVR_LIVE_STRATEGY strategy ,
										   _in_ XPRIORITY priority , 
								           _out_ XBOOL * do_tune ) ;
/*!<
  \Description: 
  \Parameters:
      \- prog_handle
	  \- clash_type
	  \- do_tune
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_RCM_DeleteEvent ( _in_  int    event_index ,
							   _out_ XBOOL * is_resolved ) ; 
/*!<
  \Description: 
  \Parameters:
      \- event_index
	  \- is_resolved	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_RCM_CommitResolution  ( _in_  XBOOL only_if_resolved ,
							         _out_ XBOOL *is_resolved ) ;
/*!<
  \Description: in case of XAPP_RCM_CLASH_TYPE_REMINDER, it should never be updated.
				return XSTATUS_ERROR 
  \Parameters:
      \- only_if_resolved
	  \- is_resolved	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_RCM_StartQuery ( _in_  XRCM_QUERY_TYPE query_type,
							  _out_ XPROGHANDLE prog_handles [XAPP_RCM_MAX_JOBS],
							  _out_  int * actual_jobs ) ; 
/*!<
  \Description: in case of XAPP_RCM_CLASH_TYPE_REMINDER, it should never be updated.
				return XSTATUS_ERROR 
  \Parameters:
      \- query_type 	  
	  \- prog_handles 	  
	  \- actual_jobs 	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_RCM_OpenQuery ( _in_ XRCM_QUERY_TYPE query_type,
							 _in_ XBOOL consider_resolution ) ;
/*!<
  \Description: in case of XAPP_RCM_CLASH_TYPE_REMINDER, it should never be updated.
				return XSTATUS_ERROR 
  \Parameters:
      \- query_type 
	  \- consider_resolution
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_RCM_QueryGetNextJobs ( void ) ; 
/*!<
  \Description: in case of XAPP_RCM_CLASH_TYPE_REMINDER, it should never be updated.
				return XSTATUS_ERROR 
  \Parameters:
      \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_RCM_CloseQuery ( void ) ;
/*!<
  \Description: in case of XAPP_RCM_CLASH_TYPE_REMINDER, it should never be updated.
				return XSTATUS_ERROR 
  \Parameters:
      \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_RCM_GetClashType ( _out_ XAPP_RCM_CLASH_TYPE * clash_type )  ;
/*!<
  \Description:  Initialized the XAPP_RCM module
  \Parameters:
      \- clash_type 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_RCM_ByNotification ( _in_ XRCM_CONFLICT_HANDLE	 conflict_handle ) ;
/*!<
  \Description: 
  \Parameters:
      \- conflict_handle 	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/


/*===========================================================================*/
/* XAPP General functions section */

/*===========================================================================*/
XSTATUS XAPP_Init (  ) ;
/*!<
  \Description: opens client and catalog for xapp and inits xapp modules
  \Parameters:
      \- none            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_Infra_Init ( _in_ char * ip, _in_ int com_port , _in_ char *xapp_path) ; 
/*!<
  \Description: initializes XRPC and xremote_msg, creates folders and inits xprocess
  \Parameters:
      \- stb_ip
      \- com_port            
	  \- xapp_path
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/


/*===========================================================================*/
XSTATUS XAPP_StopRecordings ( void ) ;
/*!<
  \Description: Stop all recordings, 
  \Parameters:
      \- None     
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_DeleteCatalog ( void ) ;
/*!<
  \Description: Empty catalog, 
  \Parameters:
      \- None     
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_StopXpush ( void ) ;
/*!<
  \Description: stop xpush 
  \Parameters:
      \- None     
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
//JU@NDS parameter should be XULONG if we want to support long delay
XSTATUS XAPP_Delay ( _in_ XULONG milli ) ;
/*!<
  \Description: 
  \Parameters:
      \- milli	the number of milli seconds to delay
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_GetClient ( _out_ XCLIENT_ID * client_id ) ;
/*!<
  \Description: 
  \Parameters:
      \- client_id            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_SetClient ( _in_ XCLIENT_ID client_id ) ;
/*!<
  \Description: 
  \Parameters:
      \- client_id            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_SetCatalog ( _in_ XCATHANDLE cat_handle ) ;
/*!<
  \Description: 
  \Parameters:
      \- cat_handle            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_GetCatalog ( _out_ XCATHANDLE * cat_handle ) ;
/*!<
  \Description: 
  \Parameters:
      \- cat_handle            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_OpenClientAndCatalog ( _in_ XUCHAR         * cat_name, 
							        _in_ XUCHAR         * client_name ) ;
/*!<
  \Description: 
  \Parameters:
      \- cat_name	  
	  \- client_name	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_CloseClientAndCatalog ( void ) ;
/*!<
  \Description: 
  \Parameters:
      \- None	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_Shut( void ) ;
/*!<
  \Description:  close the client and catalog, stop listening to notifiactions, etc
  \Parameters:
      \- None            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_GetLiveTuner ( _out_ XULONG * tuner_num ) ;
/*!<
  \Description: 
  \Parameters:
      \- tuner_num            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_GetRecordingProgId ( _in_ XULONG		   tuner_num, 
								  _out_ XPROGRAM_ID * prog_id )  ; 
/*!< 
  \Description: 
  \Parameters:
      \- tuner_num    
	  \- prog_id
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_GetRecordingProgHandle ( _in_ XULONG		   tuner_num, 
								      _out_ XPROGHANDLE  * prog_handle ) ; 
/*!< 
  \Description: 
  \Parameters:
      \- tuner_num
	  \- prog_handle 	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_GetRecordingChannel ( _in_ XULONG		   tuner_num, 
	   					           _out_ XULONG     * channel_key )  ;
/*!< 
  \Description: 
  \Parameters:
      \- tuner_num
	  \- channel_key 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_GetPlaybackInfo ( _out_ XBOOL		* is_rb,
							   _out_ XUCHAR     * event_name,  
							   _out_ XULONG     * channel_key ) ;
/*!< 
  \Description: 
  \Parameters:
      \- event_name
	  \- channel_key 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_GetRbHandle ( _out_ XPVR_RB_HANDLE * rb_handle ) ;
/*!<
  \Description: 
  \Parameters:
      \- rb_handle             
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_GetPlaybackConnection ( _out_ XCONNECTION * play_xcon ) ;
/*!<
  \Description: 
  \Parameters:
      \- play_xcon            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_GetRbPlaybackConnection ( _out_ XCONNECTION * rb_handle ) ;
/*!<
  \Description: 
  \Parameters:
      \- rb_handle            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_GetLiveConnection ( _out_ XCONNECTION * live_connection ) ;
/*!<
  \Description: 
  \Parameters:
      \- live_connection            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_GetRecordingType ( _in_  XULONG           tuner_num, 
						        _out_ XAPP_RECORD_TYPE * recording_type) ;
/*!<
  \Description: 
  \Parameters:
      \- tuner_num
	  \- recording_type            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/	  

/*===========================================================================*/
XSTATUS XAPP_GetRecordingState ( _in_ XULONG tuner_num, 
						         _out_ XAPP_RECORD_STATE * recording_state );
/*!<
  \Description: 
  \Parameters:
      \- tuner_num
	  \- recording_state            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/						  
XSTATUS XAPP_GetFreeDiskSpace ( _out_ XDURATION * duration ) ; 
/*!<
  \Description: 
  \Parameters:
      \- duration            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_GetTuningState ( _out_ XPVR_TUNING_STATE * tuning_state, 
                              _out_ XDURATION         * duration ) ;
/*!<
  \Description: 
  \Parameters:
      \- tuning_state
	  \- duration            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_Debug ( _in_ XSTATUS status, 
					 _in_ char * format, ...) ; 
/*!<
  \Description: 
  \Parameters:
      \- status
      \- format
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_SetDelay ( _in_ int milli ) ; 
/*!<
  \Description: 
  \Parameters:
      \- milli      
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_Assert ( _in_ XBOOL  expression,
					  _in_ char * msg ) ;
/*!<
  \Description: 
  \Parameters:
      \- expression
	  \- msg           
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_SetDestination ( _in_ int destination ) ;
/*!<
  \Description: 
  \Parameters:
      \- destination	The destination that the xapp should now refer to , 
	                    until next time it is changed	     
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_GetDestination ( _out_ int * destination ) ;
/*!<
  \Description: 
  \Parameters:
      \- destination	The destination that the xapp is currently refering to.
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_Register ( _in_ unsigned long handle ) ;
/*!<
  \Description:  
  \Parameters:      
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_GetImageVersions ( void ) ;
/*!<
  \Description:  Get details about the image: project, platform, tree version and xtv version
  \Parameters:      
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/


/*===========================================================================*/
/* Notifications functions section */

/*===========================================================================*/
XSTATUS XAPP_ReceiveNotification ( _in_ XCLIENT_ID client_id ,
								   _in_ XCLIENT_notifyParams *params ) ;
/*!<
  \Description: 
  \Parameters:
      \- params            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_NotifyMsg ( _in_ char * notify_msg ) ;
/*!<
  \Description: 
  \Parameters:
      \- notify_msg 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
/*===========================================================================*/
void type2str_xapp_notification ( _in_ XULONG notify_reason, _out_ char* notify_str ) ;
/*!<
  \Description: 
  \Parameters:
      \- notify_reason 
	  \- notify_str
  \Returns:
 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_CreateXAPPLOGSFolders ( );
/*!<
  \Description: Create the XAPP_LOGS folders for the current STB, if they don't exist
  \Parameters:
      \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
/* util functions section */

/*===========================================================================*/
XSTATUS XAPP_UTIL_Init ( void ) ;
/*!<
  \Description: Initializes the XAPP_UTIL module
  \Parameters:
      \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_UTIL_DiskFreeSizeInSeconds ( _out_ XDURATION * duration ) ;
/*!<
  \Description: 
  \Parameters:
      \- duration
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/


/*===========================================================================*/
/* pvr functions section */

/*===========================================================================*/
XSTATUS XAPP_PVR_Init ( void ) ;
/*!<
  \Description: Initializes the XAPP_UTIL module
  \Parameters:
      \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_PVR_GetXconnConnId ( _in_	XCONNID		  xconn_id ,
								  _out_ XCONNECTION * active_xconn ,
								  _out_ XCONNECTION * pending_xconn ) ;
/*!<
  \Description: 
  \Parameters:
      \- xconn_id
	  \- active_xconn
	  \- pending_xconn
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_PVR_GetXconnInfo  ( _in_ XCONNECTION		xconn ,
								 _out_ XPVR_XCON_INFO * info ) ;
/*!<
  \Description: 
  \Parameters:
	  \- xconn
	  \- info
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_PVR_IsInReviewBufferDepth  (	_in_ XCONNECTION rb_play_xconn,
											_out_ XBOOL * pb_IsInRBDepth   ) ;
/*!<
  \Description: 
  \Parameters:
	  \- rb_play_xconn
	  \- pb_IsInRBDepth
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
/*===========================================================================*/
XSTATUS XAPP_PVR_StopLiveOnDestination(void)  ;
/*!<
  \Description: 
  \Parameters:
	  \- pDest
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
/* auto functions section */
/*===========================================================================*/
XSTATUS XAPP_AUTO_Init ( void ) ;
/*!<
  \Description: Initializes the XAPP_AUTO module
  \Parameters:
      \- time	The time T of the scenario, which all times in the scenario 
				will be relative to	
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_AUTO_SetTimeT ( _in_ int cycle, _out_ int * time_to_wait ) ;
/*!<
  \Description: Sets the time T for running a scenario, should be called at
				the beginning of an automatic test to configure the absolute time
				to be used. All the other times in the scenario are relative to it.				
  \Parameters:
      \- cycle	Cycle time of the service to be used in minutes 
				(e.g, 60 when using a 1 hour events at most)	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_AUTO_GetTimeT ( _out_ XTIME * time_t ) ;
/*!<
  \Description: Retrieved time T of the running scenario.
				It is the responsibility of the user to set time T 
				at the beginning of the test.
  \Parameters:
      \- time_t
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
//JU@NDS We desided to change this function and to send parameter in seconds instead of milliseconds
//for  delay in milliseconds you can use the function XAPP_Delay();
//parameter should be XLONG if we want to support long waiting
XSTATUS XAPP_AUTO_Wait ( _in_   XLONG  time_to_wait);  
/*!<
  \Description: Causes the XAPP to wait as long as the given time
  \Parameters:
      \- time_to_wait - Time to wait in seconds
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
//JU@NDS parameter should be XLONG if we want to support long waiting
XSTATUS XAPP_AUTO_WaitUntil ( _in_ XLONG delta) ;
/*!<
  \Description: Causes the XAPP to wait until time T + delta arrives
  \Parameters:
      \- delta	Time to wait for in seconds
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_AUTO_GetChannelSet ( _in_	int		set_id , 
								  _out_ XAPP_CHANNEL_SET * channel_set ) ;
/*!<
  \Description: Causes the XAPP to wait until time T + delta arrives
  \Parameters:
      \- set_id
	  \- channel_set
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_AUTO_CheckProp ( _in_  XPROGHANDLE		prog_handle , 
		          			  _in_  XCATALOG_PROP	prop , 
							  _in_  XULONG			value ,
							  _out_ XBOOL		  *	is_same ) ;
/*!<
  \Description: Checks that the actual value (XULONG) of the property of the given program 
                is equal to the given value. Used for verification of entries in the catalog.
  \Parameters:
      \- prog_handle :
	  \- prop :
	  \- value :
	  \- is_same :
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_AUTO_CheckPropBool ( _in_  XPROGHANDLE		prog_handle , 
		          			  _in_  XCATALOG_PROP	prop , 
							  _in_  XBOOL			value ,
							  _out_ XBOOL		  *	is_same ) ;
/*!<
  \Description: Checks that the actual value (XBOOL) of the property of the given program 
                is equal to the given value. Used for verification of entries in the catalog.
  \Parameters:
      \- prog_handle :
	  \- prop :
	  \- value :
	  \- is_same :
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/


/*===========================================================================*/
XSTATUS XAPP_AUTO_CheckLive ( _in_  XUSHORT    channel , 
		          			  _out_ XBOOL  *   is_same ) ;
/*!<
  \Description: Checks that the actual live is equal to the given channel.
				Used for verification after starting the live start.
  \Parameters:
      \- channel :	  
	  \- is_same :
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
//JU@NDS I changed timeout from int to XULONG
XSTATUS XAPP_AUTO_WaitNotify ( _in_ XNOTIFY_PAYLOAD *  notificaiton,
		          			   _in_ XULONG			   timeout, 
							   _in_ int				   past_time_window) ; 
/*!<
  \Description: Waits until the notification arrives. 
  \Parameters:
      \- notificaiton	  :	 notification payload
	  \- timeout		  :  timeout in milliseconds to the notification
	  \- past_time_window :  time in the past that the function will check if 
							 the specific notification already arrived.
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred, or the timeout arrived.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_AUTO_StartNotifyMonitor ( void ) ;
		          				   
/*!<
  \Description: 
  \Parameters:
      \- none :	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_AUTO_SetUnexpectedNotify ( _in_ XNOTIFY_TYPE * u_notify_list,
									    _in_ int			u_number ) ;		          				   
/*!<
  \Description: Sets the List of Unexpected notifications. Usually this function 
				should be called at the beginningo of a test.
  \Parameters:
      \- notify_list :	Pointer to the list of the unexpected notification
	  \- number		 :  Lenght of the list of unexpected notifications. 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_AUTO_GetUnexpectedNotify ( _in_out_ XNOTIFY_TYPE  *  u_notify_list[XAPP_MAX_UNEXEPECTED],
									    _out_ int			*  notify_type_counter) ;
/*!<
  \Description: Gets the Unexpected notifications arrived since the last 
				XAPP_AUTO_SetUnexpectedNotify() call. 
  \Parameters:
      \- notify_list		 :	 Pointer to the list of notifications and 
							 :   number of arrivals for each type.
	  \- notify_type_counter :   Number of different types of unexpected notifications
							 :   arrived.
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
/*===========================================================================*/
XSTATUS XAPP_AUTO_CheckVerification ( _in_  XPROGHANDLE		prog_handle , 
							_in_  XULONG			event_status_val ,
							_in_  XULONG			record_reason_val ,
							_in_  XULONG event_duration,
							_in_	  XBOOL  keep_event,
							_in_	int event_number,
		          			_out_ XBOOL  *   verification_ok ) ;
/*!<
  \Description: Checks verification of event. 
	Gets as an input the program handle and the expected values of properties: 
	event_status and record_reason. Returns as output parameter if the verification 
	was ok for those properties. 
  \Parameters:
      \- prog_handle :	
	  \- event_status_val :
	  \- record_reason_val :
	  \- event_duration:
	  \- keep_event:
	  \- event_number:
	  \- verification_ok :
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
/*===========================================================================*/
/* xquota functions section */

/*===========================================================================*/
/*===========================================================================*/
PUBFUNC XSTATUS XAPP_XQUOTA_GetMaxSizeInSeconds(_in_ XQUOTA_ID id,
					   _out_ XDURATION* duration );
/*!<
  \Description     Retrieves the maximum size of a space in the quota in seconds.
  \Parameters
      \in id 		The identifier for the quota.
      \out pDuration  The maximum duration of the quota (estimation in seconds).
  \Returns
      - #XSTATUS_OK             Upon successful completion.
	  - XQUOTA_ERR_INVALID_PARAMS if quota is not present.
      - Other #XSTATUS value if an error occurred.

*//*=========================================================================*/
/*===========================================================================*/
PUBFUNC XSTATUS XAPP_XQUOTA_GetFreeSizeInSeconds(_in_ XQUOTA_ID id,
					   _out_ XDURATION* duration );
/*!<
  \Description     Retrieves the maximum size of a space in the quota in seconds.
  \Parameters
      \in id 		The identifier for the quota.
      \out pDuration  The maximum duration of the quota (estimation in seconds).
  \Returns
      - #XSTATUS_OK             Upon successful completion.
	  - XQUOTA_ERR_INVALID_PARAMS if quota is not present.
      - Other #XSTATUS value if an error occurred.

*//*=========================================================================*/
/*===========================================================================*/
PUBFUNC XSTATUS XAPP_XQUOTA_IsPresent(XQUOTA_ID quota_id,
									  _out_ XBOOL* pIs_present);
/*!<
  \Description     Retrieves the maximum size of a space in the quota in seconds.
  \Parameters
      \in id 		The identifier for the quota.
      \out pDuration  The maximum duration of the quota (estimation in seconds).
  \Returns
      - #XSTATUS_OK             Upon successful completion.
	  - XQUOTA_ERR_INVALID_PARAMS if quota is not present.
      - Other #XSTATUS value if an error occurred.

*//*=========================================================================*/
/*===========================================================================*/
/* push functions section */
#if !defined(PROJECT_WITHOUT_XPUSH)
/*===========================================================================*/
XSTATUS XAPP_PUSH_Init ( void ) ;
/*!<
  \Description: Initializes the XAPP_PUSH module: Finds the xpush client id, 
				opens a catalog, and sets the XPUSH client to be its' client.
				The catalog's filter is set to be E_XFILTER_CLIENT, so that the 
				events viewed in it are only XPUSH events.
  \Parameters:
      \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_PUSH_SignupOpen ( _in_  XUCHAR * app_name ) ;
/*!<
  \Description: 
  \Parameters:
      \- app_name 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_PUSH_RegisterPVOD ( _in_  XPUSH_XSIGNUP_INFO	 * signup_info ,
								   _out_ XSIGNUP_HANDLE      * signup_handle ) ;
/*!<
  \Description:  
  \Parameters:
      \- signup_info 
	  \- signup_handle 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_PUSH_UnRegisterPVOD ( _in_ XPUSH_CRID      crid ) ;
/*!<
  \Description:  
  \Parameters:
	  \- crid
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_PUSH_SetReadyFunc ( _in_ XSIGNUP_READY_FUNC func ) ;
/*!<
  \Description:  
  \Parameters:
      \- func
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_PUSH_FilterSortType (  _in_ XSIGNUP_FILTER_FUNC_TYPE filter_type ,
									_in_ XSIGNUP_SORT_FUNC_TYPE   sort_type ) ;
/*!<
  \Description:  
  \Parameters:
      \- filter_type 
	  \- sort_type 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_PUSH_GetProgram (  _in_  int			index ,
						        _out_ XPROGHANDLE * prog_handle ) ;
/*!<
  \Description:  Gets a PVOD program in the catalog according to index
  \Parameters:
      \- index
	  \- prog_handle
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_PUSH_GetNumItems ( _out_ XULONG * num_items ) ;
/*!<
  \Description:  Retrieves the number of PUSH events that are currently in the catalog,
				 by setting a filter of E_XFILTER_CLIENT of the PUSH catalog handle
  \Parameters:
      \- num_items 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_PUSH_SaveEvent ( _in_ XPROGHANDLE prog_handle ) ;
/*!<
  \Description:  Sets the given program to be saved if it is indeed a PUSH entry
  \Parameters:
      \- prog_handle
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_PUSH_SaveEvent ( _in_ XPROGHANDLE prog_handle ) ;
/*!<
  \Description:  Sets the given program to be saved if it is indeed a PUSH entry
  \Parameters:
      \- prog_handle
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
/*===========================================================================*/
PUBFUNC XSTATUS XAPP_PUSH_PropagateProperty (_in_ XCATHANDLE cat_handle,
										   _in_ XSIGNUP_HANDLE signup_handle,
										   _in_ E_XSIGNUP_PROP prop);
/*!<
  \Description:  
  \Parameters:
      \- func
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
/*===========================================================================*/
XSTATUS XAPP_PUSH_GetCatalog ( _out_ XCATHANDLE * cat_handle ) ;
/*!<
  \Description: Get the catalog handle of the xapp_push sub-component
  \Parameters:
      \- prog_handle
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_PUSH_Term ( void ) ;
/*!<
  \Description: End the XAPP_PUSH (close its catalog)
  \Parameters:
      \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_PUSH_SignupFindById ( _out_ XSIGNUP_HANDLE * signup_handle ,
                                   _in_  XSIGNUP_ID    id ) ;
/*!<
  \Description: 
  \Parameters:
      \- signup_handle 
	  \- id
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_PUSH_SignupCommitDeleteItem ( XSIGNUP_HANDLE signup_handle ) ;
/*!<
  \Description: 
  \Parameters:
      \- signup_handle 	
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_PUSH_SignupDeleteAll ( void ) ;
/*!<
  \Description: 
  \Parameters:
      \- None 	
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
#endif /* PROJECT_WITHOUT_XPUSH */

/*===========================================================================*/
XSTATUS XAPP_AUTO_Report_Notification( _in_ XAPP_NOTIFICATION notification );
/*!<
  \Description: Notifies a notification. This function usually is called by the 
				notififcation handler, but in theory can be callec by anyone.
  \Parameters:
      \- notification		 :	 Notification
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

#if !defined(PROJECT_WITHOUT_XPUSH)
/*===========================================================================*/
XSTATUS XAPP_PUSH_SignupClose ( void ) ;
/*!<
  \Description: 
  \Parameters:
      \- None 	
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
XSTATUS XAPP_PUSH_GetPropertyInfo (
								_in_ E_XSIGNUP_PROP prop_num,
								_out_ XUSHORT *num_items ,                                                         
								_out_ XPROP_TYPE *prop_type );
/*!<
  \Description: 
  \Parameters:
      \- prop_num    : IN   The property for which information is requested
      \- num_items  : OUT  Number of items the property contains
      \- prop_type  : OUT  type of property.
  \Returns:
      XSTATUS_OK             upon successful completion
      XSTATUS_PARAM_ERROR    if one of the parameters was incorrect
      XSTATUS_ERROR          otherwise
\*===========================================================================*/
/*===========================================================================*/
XSTATUS XAPP_PUSH_FindFirst ( _out_ XSIGNUP_HANDLE   *signup_handle ) ;
/*!<
  \Description: 
  \Parameters:
      \- signup_list_handle  : IN   The handle for the signup list
      \- pSignup_handle: OUT  The first item in the signup list.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_PUSH_FindNext (
            _in_  XSIGNUP_HANDLE   signup_old,
            _out_ XSIGNUP_HANDLE   *signup_new ) ;
/*!<
  \Description: 
  \Parameters:
       \- signup_old  : IN   The previous item in the sort order
      \- pSignup_new : OUT  The next item in the sort order
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_PUSH_IsPvodEntry ( _in_ XPROGHANDLE	prog_handle , 
							    _out_ XBOOL		  * is_pvod ) ;
/*!<
  \Description: 
  \Parameters:
      \- prog_handle	
	  \- is_pvod
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_PUSH_SignupGetNumItems ( _out_ XULONG * num_items ) ;
/*!<
  \Description: 
  \Parameters:
      \- num_items 
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
/*===========================================================================*/
XSTATUS XAPP_PUSH_SignupGetPropBool(
            _in_  XSIGNUP_HANDLE signup_handle,
            _in_  E_XSIGNUP_PROP     prop_num,
            _out_ XBOOL         *val);
/*!<
  \Description: 
  \Parameters:
      \- signup_handle: IN   The handle of the item to be updated
      \- prop_num   : IN   The property to get.
      \- pVal       : OUT  The current data for that property.
  \Returns:
      XSTATUS_OK             upon successful completion
      XSTATUS_PARAM_ERROR    if one of the parameters was incorrect
      XSTATUS_ERROR          otherwise
\*===========================================================================*/
/*===========================================================================*/
XSTATUS XAPP_PUSH_SignupGetPropString(
            _in_ XSIGNUP_HANDLE			signup_handle,
            _in_ E_XSIGNUP_PROP     prop_num,
            _out_ XSTRING str       );
/*!<
  \Description: 
  \Parameters:
      \- signup_handle: IN   The handle of the item to be updated
      \- prop_num   : IN   The property to get.
      \- str        : IN   The current data for that property (max length depends on the property)
  \Returns:
      XSTATUS_OK             upon successful completion
      XSTATUS_PARAM_ERROR    if one of the parameters was incorrect
      XSTATUS_ERROR          otherwise
\*===========================================================================*/
/*===========================================================================*/
XSTATUS XAPP_PUSH_SignupGetPropNumber(
            _in_  XSIGNUP_HANDLE signup_handle,
            _in_  E_XSIGNUP_PROP     prop_num,
            _out_ XULONG         *val  );
/*!<
  \Description: 
  \Parameters:
      \- signup_handle: IN   The handle of the item to be updated
      \- prop_num   : IN   The property to get.
      \- pVal       : OUT  The current data for that property.
  \Returns:
      XSTATUS_OK             upon successful completion
      XSTATUS_PARAM_ERROR    if one of the parameters was incorrect
      XSTATUS_ERROR          otherwise
\*===========================================================================*/
/*===========================================================================*/
XSTATUS XAPP_PUSH_Signup_Add (
                                  _in_ XPUSH_CRID				*crid,
                                  _out_ XSIGNUP_HANDLE 	*signup_handle
);
/*!<
  \Description: 
  \Parameters:
    \- crid : crid added
    \- signup_policy : signup policy-if null use default
    \- expiry date : expiray date- if 
    \- private_data : signup private data , to be used by application
    \- signup_handle : unique signup id in db
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_PUSH_SignupSetPropBool(
        _in_ XSIGNUP_HANDLE			signup_handle,
        _in_ E_XSIGNUP_PROP     prop_num,
        _in_ XBOOL					val);
/*!<
  \Description: Set a bool property for the signup handle given.
  \Parameters:
      \- signup_list_handle : IN   The handle for the signup list
      \- signup_handle: IN   The handle of the item to be updated
      \- prop_num   : IN   The property to set.
      \- val        : IN   The new data for that property.
  \Returns:
      XSTATUS_OK             upon successful completion
      XSTATUS_PARAM_ERROR    if one of the parameters was incorrect
      XSTATUS_ERROR          otherwise
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_PUSH_SignupSetPropString(
            _in_ XSIGNUP_HANDLE			signup_handle,
            _in_ E_XSIGNUP_PROP     prop_num,
            _out_ XSTRING str       );
/*!<
  \Description: 
  \Parameters:
      \- signup_handle: IN   The handle of the item to be updated
      \- prop_num   : IN   The property to get.
      \- str        : IN   The current data for that property (max length depends on the property)
  \Returns:
      XSTATUS_OK             upon successful completion
      XSTATUS_PARAM_ERROR    if one of the parameters was incorrect
      XSTATUS_ERROR          otherwise
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_PUSH_SignupSetPropNumber(
            _in_  XSIGNUP_HANDLE signup_handle,
            _in_  E_XSIGNUP_PROP     prop_num,
            _out_ XULONG         val  );
/*!<
  \Description: 
  \Parameters:
      \- signup_handle: IN   The handle of the item to be updated
      \- prop_num   : IN   The property to get.
      \- val       : OUT  The current data for that property.
  \Returns:
      XSTATUS_OK             upon successful completion
      XSTATUS_PARAM_ERROR    if one of the parameters was incorrect
      XSTATUS_ERROR          otherwise
\*===========================================================================*/
#endif /* PROJECT_WITHOUT_XPUSH */
/*===========================================================================*/
XSTATUS XAPP_CTLG_BookPVOD ( _in_  XUSHORT        channel_key,
                                  _in_  XTIME        * time, 
                                  _out_ XPROGHANDLE  * prog_handle ) ;
/*!<
  \Description: 
  \Parameters:
      \- channel_key
	  \- time
	  \- prog handle            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_AUTO_GetTimeCorrection ( _in_ int cycle, _out_ XULONG * time_correction) ;
/*!<
  \Description: 
  \Parameters:
      \- cycle
	  \- time_correction
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

//JU@NDS
/*===========================================================================*/
XSTATUS XAPP_AUTO_CorrectTimeT ( _in_  int cycle) ;
/*!<
  \Description: Correct time T (time T - cycle) 
  \Parameters:
      \- cycle :	
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/						  
XSTATUS 	XAPP_PrintToLogOfSTB ( _in_ XUCHAR * message ) ;  
/*!<
  \Description: 
  \Parameters:
      \- message           
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/						  
XSTATUS 	XAPP_PrintMILtoSTB ( _in_ XUCHAR * message,
								_in_ int type) ;  
/*!<
  \Description: 
  \Parameters:
      \- message  
	  \- type of milestone: 1- START_SCRIPT , 2- STOP_SCRIPT , 3- START_SERVICE

  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/



/*===========================================================================*/						  
XSTATUS 	XAPP_OpenEZLogTool (  ) ;  
/*!<
  \Description: to open IP connection for printing tool's log to EzLog via IP connection
  \Parameters:      
      \- None           
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/						  
XSTATUS 	XAPP_CloseEZLogTool (  ) ;  
/*!<
  \Description: to close IP connection
  \Parameters:      
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
/*===========================================================================*/
/* REMOTE functions section */

/*===========================================================================*/	
XSTATUS XAPP_REMOTE_InitXProcessComm (  ) ;
/*!<
  \Description: 
  \Parameters:
      \- None           
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
/*===========================================================================*/
//XSTATUS XAPP_REMOTE_InitXMonitorListener (  ); 
/*!<
  \Description: 
  \Parameters:
      \-             
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_REMOTE_CloseXProcessComm (  ) ;
/*!<
  \Description: 
  \Parameters:
      \-  None        
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

//XSTATUS XAPP_REMOTE_TermXProcessComm (  );

/*===========================================================================*/
XSTATUS XAPP_AUTO_CheckCatalogState( _in_ int all_events, _in_ int regular_events,  _in_ int rb_events, _in_ int reminders, _in_ int xpush_events, _in_ int reserved1, _in_ int reserved2, _in_ XBOOL catalog_deleted, 
		          			  _out_ XSTATUS  *result ); 
/*!<
  \Description: Checks that the actual state of Catalog the same that is expected
  \Parameters:
  \- all_events;
      \- regular_events :	  
	  \- rb_events :
	  \- reminders :
	  \- xpush_events :
	  \- reserved1 :
	  \- reserved2 :
	  \- catalog_deleted :
	  \- result:
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_DEVICEMAN_SetClientPowerNeed( _in_ XBOOL IsPowerNeeded); 
/*!<
  \Description: 
  \Parameters:
      \- isPowerNeeded
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_DEVICEMAN_GetClientPowerNeed(_out_ XBOOL* IsPowerNeeded) ;
/*!<
  \Description: 
  \Parameters:
      \- isPowerNeeded
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XAPP_DEVICEMAN_Init();
/*!<
  \Description: 
  \Parameters:
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*==========================================================================*/

XSTATUS GetChannelByXlocator (_out_ XUSHORT * channel, _in_ XLOCATOR xloc);
/*!<
  \Description: Return channel key accoring to xlocator
  \Parameters:
		\- channel
		\- xloc
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*==========================================================================*/


XSTATUS GetChannelByXlocatorEvent (_out_ XUSHORT * channel, _in_ XLOCATOR_EVENT xloc_event);
/*!<
  \Description: Return channel key accoring to xlocator event
  \Parameters:
		\- channel
		\- xloc_event
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*==========================================================================*/

/*JU@NDS for MOR only, but may be it is can be used on streams that have different channel key and servies id */
XSTATUS GetPseudoChannelByXlocator (_out_ XUSHORT * channel, _in_ XLOCATOR xloc);

//JU@NDS for MOR: should be called only via script running
XLONG Map_Speeds(_in_ XLONG speed);

//by Snigdha: fix for conflict when XTV doesn't send more notification E_XRCM_NOTIFY_CONFLICT_RESOLVED if user deleted event
XSTATUS User_Deleted_Item (int event);
#ifdef XTVSER_CONFIG_PROJECT_MOR //Snigdhad:For MR implementation on MOR
XSTATUS XAPP_XTVSIGNUP_Init(void);
/*************************************************************************/
/* Function:	 XAPP_XTVSIGNUP_Init                                          */
/*																		 */
/* Description:  Initialize the sign up process and opens a sign up list */
/*               handle                                                  */
/*                                                                       */
/*                                                                       */
/* Returns:																 */
/*				XSTATUS XSTATUS_OK - On successful init,                 */
/*              XSTATUS_ERROR otherwise                                  */
/*																		 */
/* Parameters:															 */
/*                                                                       */
/*************************************************************************/
//static XSTATUS SetReadyFuncClbk();
XSTATUS XAPP_CTLG_BookManuaL_Recurrence(MWARE_SERVICE_REF srv_ref,MANUAL_RECORD_BOOKING  *manual_option);
/*************************************************************************/
/* Function:     XAPP_CTLG_BookManuaL_Recurrence						 */
/*                                                                       */
/* Description:  To Book the Once Manual Record                          */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On successful Booking,              */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters:                                                           */
/*               _in_ MWARE_SERVICE_REF srv_ref                          */
/*               _in_ MANUAL_RECORD_BOOKING  *manual_option				 */                           
/*																		 */
/*                                                                       */
/*************************************************************************/

static void XAPP_CreateManualRecordCrid(MWARE_SERVICE_REF srv_ref,MANUAL_RECORD_BOOKING *manual_option,XPUSH_CRID *crid);
/*************************************************************************/
/* Function:     XAPP_CreateManualRecordCrid						 */
/*                                                                       */
/* Description:  Create a Crid Structure                         */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On successful Booking,              */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters:                                                           */
/*               _in_ MWARE_SERVICE_REF srv_ref                          */
/*               _in_ MANUAL_RECORD_BOOKING  *manual_option				 */                           
/*				 -out_XPUSH_CRID												 */
/*                                                                       */
/*************************************************************************/


static void XAPP_AddFrequencyInManualRecordCrid(_in_ _out_ XPUSH_CRID *crid, _in_ MANUAL_RECORD_BOOKING *manual_record_option,
                                            _in_ struct tm *nds_ansi_tm);
/*************************************************************************/
/* Function:     XAPP_AddFrequencyInManualRecordCrid						 */
/*                                                                       */
/* Description:  Add frequency in Crid Structure                         */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On successful Booking,              */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters:                                                           */
/*				 -in_ XPUSH_CRID                         */
/*               _in_ MANUAL_RECORD_BOOKING  *manual_option				 */                           
/*				 _in_ time												 */
/*                                                                       */
/*************************************************************************/



static void XAPP_AddStartTimeInManualRecordCrid(_in_out_ XPUSH_CRID *crid, _in_ MANUAL_RECORD_BOOKING*manual_record_option,
                                            _in_ struct tm *nds_ansi_tm);

/*************************************************************************/
/* Function:     XAPP_AddStartTimeInManualRecordCrid						 */
/*                                                                       */
/* Description:  Add StartTime in Crid Structure                         */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On successful Booking,              */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters:                                                           */
/*				 -in_ XPUSH_CRID                         */
/*               _in_ MANUAL_RECORD_BOOKING  *manual_option				 */                           
/*				 _in_ time												 */
/*                                                                       */
/*************************************************************************/

static void  XAPP_AddDurationInManualRecordCrid(_in_out_ XPUSH_CRID *crid, _in_ MANUAL_RECORD_BOOKING *manual_record_option);
/*************************************************************************/
/* Function:     XAPP_AddDurationInManualRecordCrid						 */
/*                                                                       */
/* Description:  Add Duration in Crid Structure                         */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On successful Booking,              */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters:                                                           */
/*				 -in_out_ XPUSH_CRID                         */
/*               _in_ MANUAL_RECORD_BOOKING  *manual_option				 */                           
/*															 */
/*                                                                       */
/*************************************************************************/

XSIGNUP_LIST_HANDLE XAPP_XTVSIGNUP_GetCleanPrioritizerSignupListHandle(void);
/*************************************************************************/
/* Function:     XAPP_XTVSIGNUP_GetCleanPrioritizerSignupListHandle						 */
/* Description:  Delete all temporarily items from signup list           */
/*                                                                       */
/*                                                                       */
/* Returns:																 */
/*				XSIGNUP_LIST_HANDLE - On successful get,                 */
/*              XSTATUS_ERROR otherwise                                  */
/*																		 */
/* Parameters:	                                                    */
/*				                           
/*															 */
/*                                                                       */
/*************************************************************************/


XSIGNUP_LIST_HANDLE XAPP_XTVSIGNUP_GetFilterSignupListHandle(_in_ XTV_COLLECTION_TYPE collection_type);
/*************************************************************************/
/* Function:     XAPP_XTVSIGNUP_XTVSIGNUP_GetFilterSignupListHandle						 */
/*                                                                       */
/* Description:  Get the filtered sign up list handle according to the   */
/*               collection type                                         */
/*                                                                       */
/* Returns:																 */
/*				XSIGNUP_LIST_HANDLE - On successful get,                 */
/*              XSTATUS_ERROR otherwise                                  */
/*																		 */
/* Parameters:															 */
/*              _in_ XTV_COLLECTION_TYPE collection_type,                */
/*              _out_ XSIGNUP_ID *signup_id                                                         */
/*				                           
/*															 */
/*                                                                       */
/*************************************************************************/

XSTATUS XAPP_SignupCreateSignupProperties(XTV_SIGNUP_PROP *signup_prop );
/*************************************************************************/
/* Function:	 XAPP_SignupCreateSignupProperties	                 */
/*																		 */
/* Description:  Create the sign-up id list cache                        */
/*                                                                       */
/*                                                                       */
/* Returns:																 */
/*				XSTATUS XSTATUS_OK - On successful retrieval,            */
/*              XSTATUS_ERROR otherwise                                  */
/*																		 */
/* Parameters:															 */
/*              _out_ ULONG *num_of_signup                               */
/*              _in_ XTV_COLLECTION_TYPE collection_type                 */
/*************************************************************************/

XSTATUS XAPP_SignupProcessSignupAction(_in_ XTV_SIGNUP_PROP *signup_prop, _in_ XSIGNUP_HANDLE signup_handle);
/*************************************************************************/
/* Function:	 XAPP_SignupProcessSignupAction
/*																		 */
/* Description:  Set the signup property 						         */
/*                                                                       */
/*                                                                       */
/* Returns:																 */
/*				XSTATUS XSTATUS_OK - On successful get,                  */
/*              XSTATUS_ERROR otherwise                                  */
/*																		 */
/* Parameters:															 */
/*              _in_ XTV_SIGNUP_PROP *signup_prop,                       */
/*              _out_ XSIGNUP_HANDLE *signup_handle                      */
/*                                                                       */
/*************************************************************************/


static XSTATUS XAPP_Xsignup_Open_Signup_handle();
/*************************************************************************/
/* Function:	 XAPP_Xsignup_Open_Signup_handle
/*																		 */
/* Description:  Opens a signup handle						            */
/*                                                                       */
/*                                                                       */
/* Returns:																 */
/*																		 */
/*																		 */
/* Parameters:															 */
/*																		 */
/*																		 */
/*                                                                       */
/*************************************************************************/


XSTATUS	 XAPP_SetServiceInformation( XPROGHANDLE program_handle);
/*************************************************************************/
/* Function:     XAPP_SetServiceInformation						 */
/*                                                                       */
/* Description:  To Set Service Information( channel number,		 */
/*				 service name) for Recurrence Manual Record				 */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On successful						 */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters:                                                           */
/*													                     */
/*               _in_ XPROGHANDLE program_handle						 */
/*																		 */
/*                                                                       */
/*************************************************************************/
XSTATUS	XAPP_SetService_and_channel(ULONG xtv_prog_id);
/*************************************************************************/
/* Function:     	XAPP_SetService_and_channel					         */
/*                                                                       */
/* Description:		Calls XAPP_SetServiceInformation													 */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On successful						 */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters:                                                           */
/*													                     */
/*               _in_ prog_id					 */
/*																		 */
/*                                                                       */
/*************************************************************************/

//XSTATUS APIXLocatorEventRead( const XLOCATOR_EVENT *p_xloc_event,XBOOL *p_valid_event_id,MW_EVENT_REF *p_dvb_event_ref);
#endif
#ifdef XTVSER_CONFIG_PROJECT_DVRLITE_SINGLETUNER
void 				type2str_xapp_Xinitstatus ( _in_ XINIT_PVR_STATUS pvr_status, _out_ char* notify_str ) ;
XSTATUS				XAPP_StopPVR_BeforeSafeRemove (  ) ;
XSTATUS				XAPP_HDD_SafeRemove (  ) ;
XINIT_PVR_STATUS                XAPP_Simulate_HDD_Disconnect ( ) ;
XINIT_PVR_STATUS         	XAPP_Simulate_HDD_Connect ( ) ;
XAPP_SYSTEM_STATE       	XAPP_GetXinitState(); 
XSTATUS				XAPP_GetXinitPvrStatus(XINIT_PVR_STATUS *pstatus);
XSTATUS				XAPP_AUTO_Wait_XinitNotify (XULONG	timeout,_in_ XINIT_PVR_STATUS pvr_status) ; 
XSTATUS				XAPP_RebootBox();
XSTATUS 			XAPP_AUTO_CheckXinitPvrStatus ( _in_  XUSHORT channel ,_out_ XBOOL  *   is_same ) ;
XSTATUS 			XAPP_AUTO_CheckXinitState( _in_  XUSHORT channel ,_out_ XBOOL  *   is_same ) ;
#endif
/* JU@NNDS 2 utiliti functions (not RCM!) that keep\get conflict_handle from notification for case if script misses this notification */
XSTATUS SetXappConflictHandle (_in_ XULONG conflict_handle);
XSTATUS GetXappConflictHandle (_out_ XRCM_CONFLICT_HANDLE * conflict_handle);

/* ==========================================================================*/
#if defined (XAPP_USE_DTUNE)
XSTATUS XAPP_Dtune_GetTuner( _out_ XULONG * pTuner_num );
/*!<
  \Description: Get the number of the tuner , that DTune on.
  \Parameters:
  \- pTuner_num;
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
#endif
XSTATUS XAPP_Download_D2D_Files ( _in_ char *log_path ); 
/*!<
  \Description: Download D2D files via xdebug ip.
  \Parameters:
  \- pTuner_num;
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
XSTATUS XAPP_Delete_D2D_Files ( void ); 
/*!<
  \Description: delete all D2D files from disk.
  \Parameters:
  \- pTuner_num;
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
	XSTATUS CleanReviewBuffer();

#endif /* __XAPP_H__ */

