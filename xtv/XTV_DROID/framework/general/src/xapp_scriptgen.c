/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

 
  ===========================================================================
   File name: xapp_scriptgen.c    Author: juvarov, agrossman  Date: 21/12/06

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include "xapp.h"

#include <stdarg.h>
#include <time.h>
#include "xapp_scriptgen.h"

/*****************************************************************************\
  \Variables
\*****************************************************************************/

// @@TODO: Add explanations about the algoritm with these 2 flags!
XBOOL print_flag = XTRUE;    //this flag show us if to write this function or this function is called by engine function (we don't print such function)
XBOOL script_started = XFALSE;  //flag for all functions XAPP_SCRIPTGEN_: to write or not into script

// Open 3 files for script file operations. 
#define MAX_SCRIPT_FILES 10

int handle1=1; //file for parameters
int handle2=2; //file for calls to main functions
int handle3=3; //file for the results
int handle4=4; //final file

FILE *ScriptFiles[MAX_SCRIPT_FILES];

// For searchiing place of the channel in this set 
XAPP_CHANNEL_SET	channel_set ;
int channel_index;

// For handling of program, rb and conflict handles
// @@TODO: Add comments about the algoritm!
int prog_index;  	//index for program handles of recordings and reminders (progs_handles)
int rb_index; 	//index for program handles of RB events (rb_handles)

/*we need to handle 2 arrays: for program handles of recordings, for program handles of RB events 
and for  program handles of events that are in conflict (?)*/
XAPP_PROG_SET progs_handles;  //for program hadles of recordings and reminders
XAPP_PROG_SET rb_handles;  //for program handles of RB events

// For converting of value to definition string of an enum
char definition_string [XAPP_MAX_STRING_PROP];   //JU@NDS it is better to use max length that can be 

enum DEFINED_TYPE{
	XAPP_RCM_CLASH = 0 ,
	XRCM_QUERY,
	XBOOL_TYPE,
	XPOSITION_OFFSET_TYPE,
	XDEL_MODE_TYPE,
	XLED_MODE_TYPE,
	XEVENT_STATUS_TYPE,
	XRECORD_REASON_TYPE,
	XRECORD_MAN_FREQUENCY_TYPE
};

// For timing machanism in the script generations
XULONG delay_time; 
XULONG script_start_STB_time;
XLONG time_between_pc_and_stb = 0;
XULONG delay;
XULONG time_correction;
XULONG script_duration;

XSTATUS status;
int cycle;
int delta; //for functions BookingAtDelta(), in minutes

XBOOL print_verification;

//JU@NDS CQ 32841: to save settings of delete_ctlg_type from XAPP_InitScriptGeneration() for XAPP_TermScript()
XBOOL delete_ctlg_state;

//JU@NDS CQ 32856
XBOOL step_back;
XBOOL cancel_live;


//For print of variables
	typedef struct {
		char  type [100];
		char name [100] ;
	} variable;

    int last_variable;

//@@TODO to add to start script cleaning code 
	variable array_of_variables [100];
     
	char file_name1[100];
	char file_name2[100];
	char file_name3[100];
	char final_script_name[100]="None";

/*****************************************************************************\
  \Private Functions Definitions
\*****************************************************************************/
XSTATUS XAPP_ValueToDefine(_in_ int  type, _in_ int value, _out_ char * value_define );
void XAPP_calcDelay (_out_ XULONG *delay);
void XAPP_calcDelta (_in_ XTIME event_start_time, _in_ int cycle, _out_ int * delta);
XSTATUS XAPP_ScriptFileOpen(int handle, char *fileName, char *mode);
XSTATUS XAPP_ScriptFileClose(int handle);
XSTATUS XAPP_InitScriptGeneration(_in_ int channel_set_id, _in_ XBOOL delete_ctlg, _in_ XBOOL stop_xpush);
XSTATUS XAPP_TermScriptGeneration ();

XSTATUS XAPP_GetChannelIndex(_in_  XUSHORT  channel_key, _out_ int * channel_index);
XSTATUS XAPP_GetIndexOfHandle(_in_ int type, _in_ XPROGHANDLE prog_handle, _in_ char * function_name, _out_ int * index);



/*****************************************************************************/
/* General definitions section */


/*****************************************************************************\
  \Functions Implementation
\*****************************************************************************/
/*===========================================================================*/
XSTATUS XAPP_ValueToDefine(_in_ int  type, _in_ int value, _out_ char * value_define )
/*!<
  \Description: convert value to its definition string in enum
  \Parameters:
      \- None      
  \Returns:
      - XSTATUS_OK             Upon successful completion.
\*===========================================================================*/	
{
	//AG@NDS: max size for valuse_define is XAPP_MAX_STRING_PROP as define for the global 'definition_string'

if (type == XAPP_RCM_CLASH) //XAPP_RCM_CLASH_TYPE
{
    switch (value) {
		case XAPP_RCM_CLASH_TYPE_UNDEFINED:
			strcpy_s (value_define,XAPP_MAX_STRING_PROP, "XAPP_RCM_CLASH_TYPE_UNDEFINED");
        	break;
    	case XAPP_RCM_CLASH_TYPE_RECORDING:
        	strcpy_s (value_define,XAPP_MAX_STRING_PROP, "XAPP_RCM_CLASH_TYPE_RECORDING");
        	break;
    	case XAPP_RCM_CLASH_TYPE_REMINDER:
       		strcpy_s (value_define,XAPP_MAX_STRING_PROP, "XAPP_RCM_CLASH_TYPE_REMINDER");
       		break;
    	case XAPP_RCM_CLASH_TYPE_TUNER_IMMEDIATE:
       		strcpy_s (value_define,XAPP_MAX_STRING_PROP, "XAPP_RCM_CLASH_TYPE_TUNER_IMMEDIATE");
        	break;
		case XAPP_RCM_CLASH_TYPE_DISK_BOOKING:
        	strcpy_s (value_define, XAPP_MAX_STRING_PROP,"XAPP_RCM_CLASH_TYPE_DISK_BOOKING");
        	break;
		case XAPP_RCM_CLASH_TYPE_DISK_IMMEDIATE:
        	strcpy_s (value_define, XAPP_MAX_STRING_PROP,"XAPP_RCM_CLASH_TYPE_DISK_IMMEDIATE");
        	break;
		case XAPP_RCM_CLASH_TYPE_ONE_MINUTE_BEFORE:
        	strcpy_s (value_define,XAPP_MAX_STRING_PROP, "XAPP_RCM_CLASH_TYPE_ONE_MINUTE_BEFORE");
        	break;
    	case XAPP_RCM_CLASH_TYPE_LAST:
        	strcpy_s (value_define,XAPP_MAX_STRING_PROP, "XAPP_RCM_CLASH_TYPE_LAST");
        	break;
		default:
			strcpy_s (value_define,XAPP_MAX_STRING_PROP, "XAPP_RCM_CLASH_TYPE: ILLEGAL_VALUE");
	}
}

if (type == XRCM_QUERY) //XRCM_QUERY_TYPE
{
	switch (value) {
		case E_XRCM_QUERY_TYPE_UNDEF:
			strcpy_s (value_define, XAPP_MAX_STRING_PROP,"E_XRCM_QUERY_TYPE_UNDEF");
        	break;
    	case E_XRCM_QUERY_TYPE_BOOKING_RESOLUTION_IGNORE_OVERBOOKED:
       		strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XRCM_QUERY_TYPE_BOOKING_RESOLUTION_IGNORE_OVERBOOKED");
        	break;
    	case E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING_IGNORE_OVERBOOKED:
       		strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING_IGNORE_OVERBOOKED");
        	break;
    	case E_XRCM_QUERY_TYPE_BOOKING_SUFFICIENT_SET:
       		strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XRCM_QUERY_TYPE_BOOKING_SUFFICIENT_SET");
        	break;
		case E_XRCM_QUERY_TYPE_BOOKING_ALL_SUFFICIENT_SETS:
        	strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XRCM_QUERY_TYPE_BOOKING_ALL_SUFFICIENT_SETS");
        	break;
		case E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING:
        	strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING");
        	break;
		case E_XRCM_QUERY_TYPE_WARNING_DISK_SPACE_SINGLE_OFFER:
        	strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XRCM_QUERY_TYPE_WARNING_DISK_SPACE_SINGLE_OFFER");
        	break;
    	case E_XRCM_QUERY_TYPE_QUOTA_FREE_FOR_SAVE_OFFER:
       		strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XRCM_QUERY_TYPE_QUOTA_FREE_FOR_SAVE_OFFER");
        	break;
    	case E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING_REMINDER:
       		strcpy_s (value_define, XAPP_MAX_STRING_PROP,"E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING_REMINDER");
        	break;
		case E_XRCM_QUERY_TYPE_MONITORING_MONITORED:
       		strcpy_s (value_define, XAPP_MAX_STRING_PROP,"E_XRCM_QUERY_TYPE_MONITORING_MONITORED");
        	break;
		case E_XRCM_QUERY_TYPE_MONITORING_AFFECTING:
        	strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XRCM_QUERY_TYPE_MONITORING_AFFECTING");
       		break;
		case E_XRCM_QUERY_TYPE_MONITORING_DEPENDENT:
        	strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XRCM_QUERY_TYPE_MONITORING_DEPENDENT");
        	break;
		case E_XRCM_QUERY_TYPE_INITIATING_JOBS:
       		strcpy_s (value_define, XAPP_MAX_STRING_PROP,"E_XRCM_QUERY_TYPE_INITIATING_JOBS");
        	break;
		case E_XRCM_QUERY_TYPE_MONITORING_TUNE_OPTIONS:
        	strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XRCM_QUERY_TYPE_MONITORING_TUNE_OPTIONS");
        	break;	   
		case E_XRCM_QUERY_TYPE_LAST:
        	strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XRCM_QUERY_TYPE_LAST");
        	break;
		default:
			strcpy_s (value_define,XAPP_MAX_STRING_PROP, "XRCM_QUERY_TYPE: ILLEGAL_VALUE");
	}
}

if (type == XBOOL_TYPE) //XBOOL
{
	switch (value) {
    	case XTRUE:
        	strcpy_s (value_define,XAPP_MAX_STRING_PROP, "XTRUE");
			break;
    	case XFALSE:
			strcpy_s (value_define,XAPP_MAX_STRING_PROP, "XFALSE");
			break;
		default:
			strcpy_s (value_define,XAPP_MAX_STRING_PROP, "XBOOL: ILLEGAL_VALUE");
	}
}

if (type == XPOSITION_OFFSET_TYPE) //XPOSITION_OFFSET
{
	switch (value) {
    	case XPOSITION_OFFSET_START:
        	strcpy_s (value_define,XAPP_MAX_STRING_PROP, "XPOSITION_OFFSET_START");
			break;
    	case XPOSITION_OFFSET_END:
			strcpy_s (value_define,XAPP_MAX_STRING_PROP, "XPOSITION_OFFSET_END");
			break;   
		case XPOSITION_OFFSET_CURRENT:
			strcpy_s (value_define,XAPP_MAX_STRING_PROP, "XPOSITION_OFFSET_CURRENT");
			break;
		default:
			strcpy_s (value_define, XAPP_MAX_STRING_PROP,"XPOSITION_OFFSET: ILLEGAL_VALUE");
	}
}

if (type == XDEL_MODE_TYPE) //XDEL_MODE
{
	switch (value) {
    	case E_XDEL_MODE_AUTO:
        	strcpy_s (value_define, XAPP_MAX_STRING_PROP,"E_XDEL_MODE_AUTO");
			break;
    	case E_XDEL_MODE_WARN:
			strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XDEL_MODE_WARN");
			break;      
		case E_XDEL_MODE_MANUAL:
        	strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XDEL_MODE_MANUAL");
			break;
    	case E_XDEL_MODE_LAST:
			strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XDEL_MODE_LAST");
			break;
		default:
			strcpy_s (value_define,XAPP_MAX_STRING_PROP, "XDEL_MODE: ILLEGAL_VALUE");

	}
}

if (type == XLED_MODE_TYPE) //XLED_MODE
{
	switch (value) {
    	case E_XLED_MODE_OFF:
        	strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XLED_MODE_OFF");
			break;
    	case E_XLED_MODE_NORMAL:
			strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XLED_MODE_NORMAL");
			break;      
		case E_XLED_MODE_DEMO:
        	strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XLED_MODE_DEMO");
			break;
    	case E_XLED_MODE_LAST:
			strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XLED_MODE_LAST");
			break;
		default:
			strcpy_s (value_define,XAPP_MAX_STRING_PROP, "XLED_MODE: ILLEGAL_VALUE");

	}
}

if (type == XEVENT_STATUS_TYPE)  //XEVENT_STATUS
{
	switch (value) {
		case  E_XEVENT_STAT_RECORD:
			strcpy_s (value_define,XAPP_MAX_STRING_PROP, " E_XEVENT_STAT_RECORD");
        	break;
    	case E_XEVENT_STAT_RECORDING:
        	strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XEVENT_STAT_RECORDING");
        	break;
    	case E_XEVENT_STAT_PARTIAL_RECORDING:
       		strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XEVENT_STAT_PARTIAL_RECORDING");
       		break;
    	case E_XEVENT_STAT_FAILED_RECORDING:
       		strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XEVENT_STAT_FAILED_RECORDING");
        	break;
		case E_XEVENT_STAT_RECORDED:
        	strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XEVENT_STAT_RECORDED");
        	break;
		case E_XEVENT_STAT_PARTIAL_RECORDED:
        	strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XEVENT_STAT_PARTIAL_RECORDED");
        	break;
		case E_XEVENT_STAT_REMIND:
        	strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XEVENT_STAT_REMIND");
        	break;
    	case E_XEVENT_STAT_REMINDED:
			strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XEVENT_STAT_REMINDED");
        	break;
		case E_XEVENT_REMIND_STAT_FAILED:
        	strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XEVENT_REMIND_STAT_FAILED");
        	break;
    	case E_XEVENT_AUTOTUNE_STAT_TO_AUTOTUNE:
        	strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XEVENT_AUTOTUNE_STAT_TO_AUTOTUNE");
        	break;
		default:
			strcpy_s (value_define,XAPP_MAX_STRING_PROP, "XEVENT_STATUS: ILLEGAL_VALUE");
	}
}

if (type == XRECORD_REASON_TYPE)  //XRECORD_REASON
{
    switch (value) {
    	case  E_XREC_ERR_REASON_OK:
			strcpy_s (value_define,XAPP_MAX_STRING_PROP, " E_XREC_ERR_REASON_OK");
        	break;
    	case E_XREC_ERR_REASON_REQUESTED:
        	strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XREC_ERR_REASON_REQUESTED");
       		break;	
   		case E_XREC_ERR_REASON_RESTARTED:
       		strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XREC_ERR_REASON_RESTARTED");
       		break;
   		case E_XREC_ERR_REASON_TIME_PASSED:
       		strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XREC_ERR_REASON_TIME_PASSED");
       		break;
		case E_XREC_ERR_REASON_NO_DISK:
       		strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XREC_ERR_REASON_NO_DISK");
			break;
		case E_XREC_ERR_REASON_RESERVED_1:
        	strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XREC_ERR_REASON_RESERVED_1");
        	break;
		case E_XREC_ERR_REASON_RECORD_NEVER_ENDED:
        	strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XREC_ERR_REASON_RECORD_NEVER_ENDED");
        	break;
    	case E_XREC_ERR_REASON_TIMEOUT:
        	strcpy_s (value_define, XAPP_MAX_STRING_PROP,"E_XREC_ERR_REASON_TIMEOUT");
        	break;
		case E_XREC_ERR_REASON_TUNER_NOT_RELEASED:
        	strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XREC_ERR_REASON_TUNER_NOT_RELEASED");
        	break;
    	case E_XREC_ERR_UNREALIZE_FAIL:
        	strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XREC_ERR_UNREALIZE_FAIL");
        	break;
        case E_XREC_ERR_REALIZE_FAIL:
        	strcpy_s (value_define, XAPP_MAX_STRING_PROP,"E_XREC_ERR_REALIZE_FAIL");
        	break;
		case E_XREC_ERR_SVL_FAIL:
        	strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XREC_ERR_SVL_FAIL");
        	break;
    	case E_XREC_ERR_SVL_INDEX_FAIL:
        	strcpy_s (value_define, XAPP_MAX_STRING_PROP,"E_XREC_ERR_SVL_INDEX_FAIL");
        	break;
        case E_XREC_ERR_CURRENT_EVENT_IS_LATER:
        	strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XREC_ERR_CURRENT_EVENT_IS_LATER");
        	break;
		case E_XREC_WARN_REASON_WRONG_TIMING:
        	strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XREC_WARN_REASON_WRONG_TIMING");
        	break;
    	case E_XREC_WARN_REASON_TUNE_FAILED:
        	strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XREC_WARN_REASON_TUNE_FAILED");
        	break;
        case E_XREC_WARN_REASON_SERVICE_FAILED:
        	strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XREC_WARN_REASON_SERVICE_FAILED");
        	break;
		case E_XREC_ERR_REASON_MW_SHUTDOWN:
        	strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XREC_ERR_REASON_MW_SHUTDOWN");
        	break;
    	case E_XREC_WARN_REASON_RECORD_FAILED:
        	strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XREC_WARN_REASON_RECORD_FAILED");
        	break;
        case E_XREC_WARN_REASON_PROGRAM_FAILED:
        	strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XREC_WARN_REASON_PROGRAM_FAILED");
        	break;
		case E_XREC_WARN_REASON_STREAM_FAILED:
        	strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XREC_WARN_REASON_STREAM_FAILED");
        	break;
    	case E_XREC_WARN_REASON_CONFLICT_USER_REQUEST:
        	strcpy_s (value_define, XAPP_MAX_STRING_PROP,"E_XREC_WARN_REASON_CONFLICT_USER_REQUEST");
        	break;
        case E_XREC_WARN_REASON_RECORD_STOPPED:
       		strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XREC_WARN_REASON_RECORD_STOPPED");
       		break;
		case E_XREC_WARN_REASON_CA_NEED_CARD:
       		strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XREC_WARN_REASON_CA_NEED_CARD");
       		break;
   		case E_XREC_WARN_REASON_CA_NO_ALLOW:
       		strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XREC_WARN_REASON_CA_NO_ALLOW");
       		break;
       	case E_XREC_WARN_REASON_CA_UNKNOWN:
       		strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XREC_WARN_REASON_CA_UNKNOWN");
       		break;
		case E_XREC_ERR_REASON_SYSTEM_SIGNAL_LOSS:
       		strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XREC_ERR_REASON_SYSTEM_SIGNAL_LOSS");
       		break;
   		case E_XREC_WARN_REASON_CONFLICT:
       		strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XREC_WARN_REASON_CONFLICT");
       		break;
       	case E_XREC_WARN_REASON_CONFLICT_SCHEDULE_CHANGE:
       		strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XREC_WARN_REASON_CONFLICT_SCHEDULE_CHANGE");
       		break;
		case E_XREC_WARN_REASON_SERVICE_NON_AVAILABLE:
       		strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XREC_WARN_REASON_SERVICE_NON_AVAILABLE");
       		break;
    	case E_XREC_ERR_FILE_LOST:
       		strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XREC_ERR_FILE_LOST");
       		break;
       	case E_XREC_ERR_FILE_CHOP:
       		strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XREC_ERR_FILE_CHOP");
       		break;
		case E_XREC_ERR_REASON_UNSUPPORTED_STREAM_TYPE:
       		strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XREC_ERR_REASON_UNSUPPORTED_STREAM_TYPE");
       		break;
    	case E_XREC_ERR_REASON_DISK_CHECK:
       		strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XREC_ERR_REASON_DISK_CHECK");
       		break;
        case E_XREC_ERR_REASON_UNKNOWN:
        	strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XREC_ERR_REASON_UNKNOWN");
        	break;
		case E_XREC_WARN_REASON_UNKNOWN:
        	strcpy_s (value_define, XAPP_MAX_STRING_PROP,"E_XREC_WARN_REASON_UNKNOWN");
        	break;
    	case E_XREC_WARN_REASON_WRONG_TIER_TABLE:
        	strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XREC_WARN_REASON_WRONG_TIER_TABLE");
        	break;
		default:
			strcpy_s (value_define,XAPP_MAX_STRING_PROP, "XRECORD_REASON: ILLEGAL_VALUE");
	}
}

if (type == XRECORD_MAN_FREQUENCY_TYPE)  //XRECORD_MAN_FREQUENCY
{    
	switch (value) {
    	case  E_XRECORD_MAN_FREQUENCY_ONCE:
			strcpy_s (value_define,XAPP_MAX_STRING_PROP, " E_XRECORD_MAN_FREQUENCY_ONCE");
        	break;
    	case E_XRECORD_MAN_FREQUENCY_DAILY:
        	strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XRECORD_MAN_FREQUENCY_DAILY");
        	break;
    	case E_XRECORD_MAN_FREQUENCY_WEEKLY:
       		strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XRECORD_MAN_FREQUENCY_WEEKLY");
       		break;
    	case E_XRECORD_MAN_FREQUENCY_MON_FRI:
       		strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XRECORD_MAN_FREQUENCY_MON_FRI");
        	break;
		case E_XRECORD_MAN_FREQUENCY_SUN_THUR:
        	strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XRECORD_MAN_FREQUENCY_SUN_THUR");
        	break;
		case E_XRECORD_MAN_FREQUENCY_LAST:
        	strcpy_s (value_define,XAPP_MAX_STRING_PROP, "E_XRECORD_MAN_FREQUENCY_LAST");
        	break;
		default:
			strcpy_s (value_define,XAPP_MAX_STRING_PROP, "XRECORD_MAN_FREQUENCY: ILLEGAL_VALUE");
	}
}

return X_OK;
	
}

/*===========================================================================*/
void XAPP_UpdatePrintFlag (_in_ XBOOL is_main)
/*!<
  \Description: Update print_flag only when the generate a script and this function was called
				from main function.
  \Parameters:
      \- is_main : true if the calling function was "main" function      
  \Returns:
      \- None
\*===========================================================================*/	
{

	if (script_started && is_main){ 
	    print_flag = !print_flag;
	}
}

/*===========================================================================*/
void XAPP_calcDelay (_out_ XULONG *delay)
/*!<
  \Description: Calculate the delay between the script_start_time and the current time (in seconds)
  
  \Parameters:
      - delay : the differance in seconds between the script_start_time and the current time      
  \Returns:
      \- None
\*===========================================================================*/	
{

	time_t current_time;

	time (&current_time);
//JU@NDS added time correction
	*delay =(current_time+time_between_pc_and_stb) - script_start_STB_time; //in seconds

}

/*===========================================================================*/
void XAPP_calcDelta (_in_ XTIME event_start_time, _in_ int cycle, _out_ int * delta)
/*!<
  \Description: In order to calculate the delta from "time T" for booking functions, this  function
 calculates the delta between the script start time and the event start time
 as a multiple of cycle.
  \Parameters:
      - event_start_time : 
      - cycle : event duration
	  - delta : the differance between the script start time and the event start time
 as a multiple of cycle
  \Returns:
      \- None
\*===========================================================================*/	
{

	XLONG temp_time;

	if (script_start_STB_time > event_start_time.time){//book the current event
		*delta = 0;
	}
	else {
		//calc the detla between the time T and the event start time
		temp_time = event_start_time.time - script_start_STB_time; 
		//change the delta from seconds to minutes
		temp_time = temp_time/SEC_PER_MIN;
		//round temp_time to int number of cycles
		temp_time =(temp_time/cycle)+1;
		//clac the delta as a multiple of cycle
		*delta=temp_time*cycle;
	}

}
#if 0
/*===========================================================================*/
XSTATUS XAPP_ScriptFileOpen(int handle, char *fileName, char *mode)
/*!<
  \Description: Open file for Script generation.
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/	
{
	if((fopen_s (&ScriptFiles[handle], fileName, mode )) !=0 ){
		//XAPP_Debug(X_ERROR, "script  file %s failed opening",fileName);
		return(X_ERROR);
	}

	if (handle == handle3){
		fprintf(ScriptFiles[handle],"\n\t/* DESCRIPTION: */\n\t/*              */\n\n");
		fprintf(ScriptFiles[handle],"\n\t/* SCENARIO:*/\n");
		}

	return(X_OK);
}
#endif

/*===========================================================================*/
XSTATUS XAPP_ScriptFileClose(int handle)
/*!<
  \Description: Close file after Script generation.
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/	
{
	//JU@NDS for waiting notification
	if (handle == handle1){
		fprintf(ScriptFiles[handle],"\tint timeout = 10000;\n");
		fprintf(ScriptFiles[handle],"\tint time_depth = 10;\n");
		fprintf(ScriptFiles[handle],"\tint script_duration_sec = %d;\n", script_duration);

		}
	
	if(fclose(ScriptFiles[handle]) != 0) {
        //XAPP_Debug(X_ERROR, "script file %d failed closing\n",handle);
		return(X_ERROR);
	}

	return(X_OK);
}


/*===========================================================================*/
XSTATUS XAPP_InitScriptGeneration(_in_ int channel_set_id, _in_ XBOOL delete_ctlg, _in_ XBOOL stop_xpush)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/	
{
   
	XSTATUS status;
	time_t ltime;
	XUCHAR delete_ctlg_type[50];
	XUCHAR stop_xpush_type[50];
	int i;
	MWARE_TIME	current_time ;

	status = X_OK;
	//JU@NDS CQ 32841: to save settings of delete_ctlg_type from XAPP_InitScriptGeneration() for XAPP_TermScript()
	delete_ctlg_state = delete_ctlg;
	
	//JU@NDS CQ 32856
	step_back = XTRUE;
	cancel_live = XFALSE;

	fprintf(ScriptFiles[handle2],"\t// Script was generated on tree version: %s by: XAPP %s\n\n", tree_version, XAPP_SCRIPTGEN_VERSION);

	fprintf(ScriptFiles[handle2],"\t// Test Initialization: \n\n");

	//Initialization of handles arrays
	for (prog_index = 0; prog_index < XAPP_MAX_PROG_SET; prog_index++){
		progs_handles.progs[prog_index]= XPROGHANDLE_ILLEGAL;  
       	rb_handles.progs[prog_index]= XPROGHANDLE_ILLEGAL;  
    }

	//The 3 indexes should point to current last added program handle. 
	//They are increased before adding a new program handle
    prog_index = -1;  	//for program handles of recordings and reminders (progs_handles)
	rb_index = -1; 	//for program handles of RB events (rb_handles)


	progs_handles.num_progs = 0;  //for program handles of recordings and reminders
    rb_handles.num_progs = 0;  //for program handles of RB events

	//Script_InitHandlesArrays() is implemented in scripts_xapp.c @@TODO: is it the right place?
    fprintf(ScriptFiles[handle2],"\tScript_InitHandlesArrays(); \n\n");
   
    status = XAPP_AUTO_GetChannelSet ( channel_set_id, &channel_set);
	if (status) {
		return status;
	}
	   
	fprintf(ScriptFiles[handle2],"\tstatus = XAPP_AUTO_GetChannelSet ( %d, &channel_set); \n", channel_set_id);   
	fprintf(ScriptFiles[handle2],"\tif (status != XSTATUS_OK) {\n");
	fprintf(ScriptFiles[handle2],"\t\tXAPP_Debug(status, \"XAPP_AUTO_GetChannelSet failed!!!!!!!!.\");\n");
	fprintf(ScriptFiles[handle2],"\t\tverification_ok=XFALSE;\n");
	fprintf(ScriptFiles[handle2],"\t\tSCRIPT_TermScript (script_name);\n");
	fprintf(ScriptFiles[handle2],"\t\treturn status;\n\t}\n\n");
	   
	//Get the cycle of the first channel in the channel in order to set timeT.
	cycle = channel_set.cycle[0];
	script_duration = cycle*SEC_PER_MIN;
	XAPP_ValueToDefine(XBOOL_TYPE, delete_ctlg, definition_string) ;
	strcpy_s(delete_ctlg_type,sizeof(delete_ctlg_type), definition_string);
	XAPP_ValueToDefine(XBOOL_TYPE, stop_xpush, definition_string) ;
	strcpy_s(stop_xpush_type, sizeof (stop_xpush_type), definition_string);
	

	status |= XAPP_PLAY_Stop () ; 
	status |= XAPP_LIVE_Stop () ;   //+ stop RB
#ifdef XTVSER_CONFIG_RB_CLEAN_LATER	//Snigdhad:Support for new 37 API
  	status=CleanReviewBuffer();
#endif
	status |= XAPP_StopRecordings ();

// Remove stop_xpush until PUSH will be implemented correctly
//	if (stop_xpush){
//		status |= XAPP_StopXpush ();
//	}

	if (delete_ctlg){
		status = XAPP_DeleteCatalog ();

		if (status != XSTATUS_OK){ //we didn't succeed to delete Catalog
			fprintf(ScriptFiles[handle2],"\tERORR!!!! XAPP_DeleteCatalog () failed!!! Script Generation is stopped due to it!!!!!!!!! \n\n");
		//	XAPP_Debug(status, "XAPP_DeleteCatalog () failed!!! Script Generation is stopped due to it!!!!!!!!!");
			return status;
		}
	}

	status |= XAPP_SETUP_SetDefault () ;

	//Get the time of start script generation for timing mechanism
	time( &ltime); 

	/*JU@NDS: we decide not to call every time STB time for culculation of delay but to call PC time.
	But we need to add time correction (time_between_pc_and_stb) for correct delay. Other action will be according STB time:
	booking and MR booking.
	*/

	status = XAPP_SCHED_GetCurrentTime ( &current_time ) ;
	script_start_STB_time = current_time.time;

	time_between_pc_and_stb = current_time.time - ltime;
    //XAPP_Debug (XSTATUS_OK, "Time between STB and PC %d", time_between_pc_and_stb) ;

	/* look for the next start of round time according to the given channel */	
	delay_time = 0;

    status |= XAPP_AUTO_GetTimeCorrection (cycle, &time_correction);

	fprintf(ScriptFiles[handle2],"\tstatus = SCRIPT_InitTest ( %d,  %s, %s, %d ); \n", cycle, delete_ctlg_type, stop_xpush_type, time_correction);
	fprintf(ScriptFiles[handle2],"\tif (status != XSTATUS_OK) { \n");  
	fprintf(ScriptFiles[handle2],"\t\tXAPP_Debug(status, \"SCRIPT_InitTest failed!!!!!!!!.\");\n");
	fprintf(ScriptFiles[handle2],"\t\tverification_ok=XFALSE;\n");
	fprintf(ScriptFiles[handle2],"\t\tSCRIPT_TermScript (script_name);\n");
	fprintf(ScriptFiles[handle2],"\t\treturn status;\n\t}\n\n");

	fprintf(ScriptFiles[handle2],"\t// Test Execution: \n\n");
	fprintf(ScriptFiles[handle2],"\tnotification_status = XSTATUS_OK; \n\n");

	//JU@NDS for print of variables
	for (i=0; i <100; i++){
		strcpy_s(array_of_variables[i].name,sizeof (array_of_variables[i].name), "/0");
		strcpy_s(array_of_variables[i].type,sizeof (array_of_variables[i].type),"/0");
		}

	last_variable = -1;
	return X_OK; 
   
}
#if 0
/*===========================================================================*/
XSTATUS XAPP_TermScriptGeneration ()
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/	
{
	
	XUSHORT channel_key=0 ;
	XSTATUS status;
	int i;
	XDATA data_val ;
	XBOOL bool_val ;
	XUCHAR string_val[XAPP_MAX_STRING_PROP] ;
	XULONG num_val ;
	XUCHAR event_status[XAPP_MAX_STRING_STATUS];
	XUCHAR event_keep[XAPP_MAX_STRING_STATUS];
	XUCHAR event_reason[XAPP_MAX_STRING_REASON];
	XLONG duration;
	int sec;
	int min;
	int hour;
	XDURATION real_duration;
	XCATHANDLE	cat_handle ;
#ifdef XTVSER_CONFIG_PROJECT_DVRLITE_SINGLETUNER
	XAPP_SYSTEM_STATE xapp_status;
	XINIT_PVR_STATUS pstatus;
	XAPP_SYSTEM_STATE xapp_stat;
#endif
        //JU@NDS for CQ 32841
	XUCHAR delete_ctlg_type[50];
	int all_events, regular_events, rb_events, reminders, xpush_events, reserved1, reserved2;
	
	status = X_OK;
	fprintf(ScriptFiles[handle3],"\n\t/* TEST RESULTS: */\n");
	fprintf(ScriptFiles[handle2],"\t// Test Verification:\n\n");
	fprintf(ScriptFiles[handle2],  "\tXAPP_Debug(X_OK, \"Starting script verification.\");\n");
    fprintf(ScriptFiles[handle2],  "\tXAPP_Debug(XAPP_REPORT, \"</STEP><STEP name= \\\"Script Verification\\\">\");\n\n");
	
	//JU@NDS for CQ 32841: added new verification 
	fprintf(ScriptFiles[handle2], "\tfunctions_status = status; \n\n");
	//Add delay before verification
 	XAPP_calcDelay (&delay) ;
	fprintf(ScriptFiles[handle2], "\tXAPP_AUTO_WaitUntil (%d); \n\n",delay+time_correction);

	//Test Verification:
   	status = XAPP_LIVE_GetChannel ( &channel_key ) ;
        if (status == X_OK){  // there is live viewing and we need to add verification for live
		XAPP_GetChannelIndex(channel_key, &channel_index);
	
        // channel_index - index of channel that live was on it when script generation was stopped
		fprintf(ScriptFiles[handle2],"\tstatus = XAPP_AUTO_CheckLive ( channel_set.channels[%d], &test_ok ) ; \n\n", channel_index);  
		fprintf(ScriptFiles[handle2],"\tif (!test_ok) { \n");  
        fprintf(ScriptFiles[handle2],"\t	verification_ok = XFALSE; \n\t}\n");

	    //print the results to the result file
	    fprintf(ScriptFiles[handle3],"\t/*Live is on channel [%d]. */\n", channel_index);  
    }
#ifdef XTVSER_CONFIG_PROJECT_DVRLITE_SINGLETUNER
if (XAPP_GetXinitState() == XAPP_SYSTEM_STATE_PVR)
{
#endif

	  // Check if there were recordings or reminder and print into script XAPP_AUTO_CheckProp()
	for (i=0; i < progs_handles.num_progs; i++){

		if (progs_handles.progs[i]!= XPROGHANDLE_ILLEGAL){
		//Get the expected event_status
		status = XAPP_CTLG_GetProperty (progs_handles.progs[i], E_XCATALOG_PROP_EVENT_STATUS, &data_val, &bool_val, string_val, &num_val ) ;
		if (status != X_OK){ //@@TODO: ??
			 //we didn't succeed to get event status from the Catalog
			//fprintf(ScriptFiles[handle2],"\tERORR!!!! XAPP_CTLG_GetProperty() for prog_handel [%d] failed!!! Please check the result of generation and update it if it is needed !!!!!!!!! \n\n", progs_handles.progs[i]);
		//	XAPP_Debug(status, "XAPP_CTLG_GetProperty() for prog_handel [%d] failed!!! Please check the result of generation and update it if it is needed !!!!!!!!!", progs_handles.progs[i]);
			continue;
		}
		XAPP_ValueToDefine(XEVENT_STATUS_TYPE, num_val, definition_string) ; 
		strcpy_s(event_status, sizeof (event_status),definition_string);

		//Get the expected record_reason
		status = XAPP_CTLG_GetProperty (progs_handles.progs[i], E_XCATALOG_PROP_RECORD_REASON, &data_val, &bool_val, string_val, &num_val ) ;
		if (status != X_OK){ //@@TODO: ??
			 //we didn't succeed to get event reason from the Catalog
		//	fprintf(ScriptFiles[handle2],"\tERORR!!!! XAPP_CTLG_GetProperty() for prog_handel [%d] failed!!! Please check the result of generation and update it if it is needed !!!!!!!!! \n\n", progs_handles.progs[i]);
		//	XAPP_Debug(status, "XAPP_CTLG_GetProperty() for prog_handel [%d] failed!!! Please check the result of generation and update it if it is needed !!!!!!!!!", progs_handles.progs[i]);
			continue;
		}
         
		XAPP_ValueToDefine(XRECORD_REASON_TYPE, num_val, definition_string) ; 
		strcpy_s(event_reason,sizeof (event_reason), definition_string);

		//Get the expected keep_event
		status = XAPP_CTLG_GetPropBool (progs_handles.progs[i], E_XCATALOG_PROP_KEEP, &bool_val) ;
		if (status != X_OK){ //@@TODO: ??
			 //we didn't succeed to get event reason from the Catalog
		//	fprintf(ScriptFiles[handle2],"\tERORR!!!! XAPP_CTLG_GetProperty() for prog_handel [%d] failed!!! Please check the result of generation and update it if it is needed !!!!!!!!! \n\n", progs_handles.progs[i]);
		//	XAPP_Debug(status, "XAPP_CTLG_GetProperty() for prog_handel [%d] failed!!! Please check the result of generation and update it if it is needed !!!!!!!!!", progs_handles.progs[i]);
			continue;
		}
		
		XAPP_ValueToDefine(XBOOL_TYPE, bool_val, definition_string) ; 
		strcpy_s(event_keep, sizeof (event_keep), definition_string);

		//status = XAPP_CTLG_GetProperty (progs_handles.progs[i], E_XCATALOG_PROP_DURATION_REAL, &data_val, &bool_val, string_val, &num_val ) ;
		status = XAPP_GetCatalog ( & cat_handle ) ; 
		status = XCATALOG_GetRealDuration ( cat_handle, progs_handles.progs[i], &real_duration  ) ;
	
		fprintf(ScriptFiles[handle2],"\tstatus = XAPP_AUTO_CheckVerification (progs_handles.progs[%d], %s, %s, %d, %s, %d, &test_ok); \n", i, event_status, event_reason, real_duration, event_keep, i);
		fprintf(ScriptFiles[handle2],"\tverification_ok = (verification_ok == XFALSE)? XFALSE : test_ok;\n\n");

	    //print the results to the result file
		duration = real_duration; //in milli seconds
		num_val = real_duration/MILI_PER_SEC;
		hour = num_val/SEC_PER_HOUR;
		min = (num_val%SEC_PER_HOUR)/MIN_PER_HOUR;
		sec = (num_val%SEC_PER_HOUR)%MIN_PER_HOUR;

		fprintf(ScriptFiles[handle3],"\t/*event[%d]: status %s, reason %s, duration %d (%dH:%dM:%dS) */\n", i, event_status, event_reason, duration, hour, min, sec);  
		}
		//@@TODO: implement other information: keep, MR, PPV and etc!!!
	}

	XAPP_ValueToDefine(XBOOL_TYPE, delete_ctlg_state, definition_string) ; 
	strcpy_s(delete_ctlg_type,sizeof (delete_ctlg_type), definition_string);

    status = XAPP_GetCatalogState (&all_events, &regular_events, &rb_events, &reminders, &xpush_events, &reserved1, &reserved2);
	if (status != X_OK){ //we didn't succeed to get state of Catalog
			fprintf(ScriptFiles[handle2],"\tERORR!!!! XAPP_GetCatalogState() failed!!! Please check the result of generation and update it if it is needed !!!!!!!!! \n\n");
	//		XAPP_Debug(status, "XAPP_GetCatalogState() failed!!! Please check the result of generation and update it if it is needed !!!!!!!!!");
	}
	fprintf(ScriptFiles[handle2], "\tstatus = XAPP_AUTO_CheckCatalogState(%d, %d, %d, %d, %d, %d, %d, %s, &catalog_status );\n\n", all_events, regular_events, rb_events, reminders, xpush_events, reserved1, reserved2, delete_ctlg_type);
#ifdef XTVSER_CONFIG_PROJECT_DVRLITE_SINGLETUNER	
}
	
else
{
//Test Verification:
//Check XINIT PVR Status
   	status = XAPP_GetXinitPvrStatus(&pstatus);
        if (status == X_OK){          
		fprintf(ScriptFiles[handle2],"\tstatus = XAPP_AUTO_CheckXinitPvrStatus (%d, &test_ok ) ; \n\n", pstatus);  
		fprintf(ScriptFiles[handle2],"\tif (!test_ok) { \n");  
                fprintf(ScriptFiles[handle2],"\t	verification_ok = XFALSE; \n\t}\n");

	    //print the results to the result file
	   // fprintf(ScriptFiles[handle3],"\t/*Live is on channel [%d]. */\n", channel_index);  
    }
//Check XINIT STATE
xapp_stat=XAPP_GetXinitState();

		fprintf(ScriptFiles[handle2],"\tstatus = XAPP_AUTO_CheckXinitState (%d,&test_ok);\n\n", xapp_stat);  
		fprintf(ScriptFiles[handle2],"\tif (!test_ok) { \n");  
        fprintf(ScriptFiles[handle2],"\t	verification_ok = XFALSE; \n\t}\n");
	

}
#endif
	
	//AG@NDS/ fprintf(ScriptFiles[handle2], "\tSCRIPT_SetScriptStatus (script_name);\n");
	fprintf(ScriptFiles[handle2], "\tSCRIPT_TermScript (script_name);\n");

	//should be generated in the future by the report from the scenario's steps
	//AG@NDS/ fprintf(ScriptFiles[handle2], "\n\tXAPP_Debug (XAPP_REPORT, \"<DESC>Script Description</DESC>\");\n");
	
	//Calculate the max script duration
	XAPP_calcDelay (&delay) ;
	script_duration += delay;
	
	return status;

}
#endif

/*===========================================================================*/
void XAPP_FileCopy (_in_ FILE* file_input, _in_ FILE* file_output)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - 
\*===========================================================================*/	
{
	char  string [256];
	while(fgets(string, 256, file_output) != NULL){
	//	fputs(string, file_input);
		fprintf(file_input,  string);
		}
}

/*===========================================================================*/
#if 0
XSTATUS XAPP_StopScript()
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/	
{

	XSTATUS status;
	XCLIENT_notifyParams params;
	int sec, min, hour;
	
   //Check if script generation was started
	if (!script_started){
		return XSTATUS_IN_USE;
	}
	
	script_started = XFALSE;

	if (print_verification) {
	       status =  XAPP_TermScriptGeneration ();
	}

	status = XAPP_ScriptFileClose(handle1);
	if (status != X_OK)
		return X_ERROR;
	
	status = XAPP_ScriptFileClose(handle2);
	if (status != X_OK)
		return X_ERROR;

	status = XAPP_ScriptFileClose(handle3);
	if (status != X_OK)
		return X_ERROR;

	status = XAPP_ScriptFileOpen (handle3, file_name3, "r");
	XAPP_FileCopy(ScriptFiles[handle4], ScriptFiles[handle3]);
	fprintf(ScriptFiles[handle4],  "\n\t/* SCRIPT : */\n");
	status = XAPP_ScriptFileOpen (handle1, file_name1, "r");
	XAPP_FileCopy(ScriptFiles[handle4], ScriptFiles[handle1]);
	fprintf(ScriptFiles[handle4],  "\n\tSCRIPT_BeforeRunningScript (SCRIPT_VERIFY_LOW_LEVEL);\n");
	fprintf(ScriptFiles[handle4],  "\n\tSCRIPT_PrintScriptName (script_name, SCRIPT_START);\n");
	hour = script_duration/SEC_PER_HOUR;
	min = (script_duration%SEC_PER_HOUR)/MIN_PER_HOUR;
	sec = (script_duration%SEC_PER_HOUR)%MIN_PER_HOUR;
	fprintf(ScriptFiles[handle4],  "\tXAPP_Debug(XSTATUS_OK, \"The max script duration is %dH:%dM:%dS \");\n", hour, min, sec);
	fprintf(ScriptFiles[handle4],  "\tXAPP_Debug(XAPP_REPORT, \"<STEP name= \\\"Init Script\\\">\");\n\n");
	status = XAPP_ScriptFileOpen (handle2, file_name2, "r");
	XAPP_FileCopy(ScriptFiles[handle4], ScriptFiles[handle2]);
	//AG@NDS/ fprintf(ScriptFiles[handle4],  "\n\tSCRIPT_PrintScriptName (script_name, SCRIPT_END);\n");
	//AG@NDS/ fprintf(ScriptFiles[handle4],  "\n\tSCRIPT_AfterRunningScript ();\n");
	fprintf(ScriptFiles[handle4],  "\treturn script_status;\n");
	
	status = XAPP_ScriptFileClose(handle4);
	if (status != X_OK)
		return X_ERROR;

	status = XAPP_ScriptFileClose(handle1);
	if (status != X_OK)
		return X_ERROR;
	
	status = XAPP_ScriptFileClose(handle2);
	if (status != X_OK)
		return X_ERROR;

	status = XAPP_ScriptFileClose(handle3);
	if (status != X_OK)
		return X_ERROR;

	//Delete tmp files
	system ("del ..\\scripts\\scripts_generated\\*.tmp");

	if (!print_verification) 
	//An error occurred during script generation, send a notification to GUI to pop a message to the user.
	{
		params.reason = SCRIPT_GENRATION_ERROR;
		X_NDS_OS_Send_MessageEx ( user_process_handle, &params, sizeof(params) );
	}

	return X_OK;
}

/*===========================================================================*/
XSTATUS XAPP_StartScript(_in_ char *in_script_name, _in_ int channel_set_id, 
						 _in_ XBOOL delete_ctlg, _in_ XBOOL stop_xpush)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/	
{

	char script_name [100] ;
	struct tm t;
   	time_t ltime;
	XSTATUS status;
	char time_format [20];
	
	//Check if script generation was started
        if (script_started){
            return XSTATUS_IN_USE;
        }
	 
        print_flag = XTRUE;

	strcpy_s (final_script_name, sizeof (final_script_name), "None");
	 
	time( &ltime); //time script started recording
        localtime_s (&t, &ltime);
	strftime(time_format, 20, "%y%m%d_%H%M%S", &t);

	//sprintf_s (script_name,sizeof (script_name), "..\\scripts\\scripts_generated\\%s_parm_%s.tmp", in_script_name,time_format);
	status=XAPP_ScriptFileOpen(handle1, script_name, "w");
	if (status != X_OK)
		return X_ERROR;

	strcpy_s(file_name1, sizeof (file_name1), script_name);

	//sprintf_s (script_name,sizeof (script_name), "..\\scripts\\scripts_generated\\%s_main_%s.tmp",in_script_name,time_format);
	status=XAPP_ScriptFileOpen(handle2, script_name, "w");
	if (status !=X_OK)
		return X_ERROR;

	strcpy_s(file_name2,sizeof (file_name2),  script_name);

	//sprintf_s (script_name,sizeof (script_name), "..\\scripts\\scripts_generated\\%s_result_%s.tmp", in_script_name,time_format);
	status=XAPP_ScriptFileOpen(handle3, script_name, "w");
	if (status != X_OK)
		return X_ERROR;

	strcpy_s(file_name3,sizeof (file_name3), script_name);
//JU@NDS for final file
	//sprintf_s (script_name,sizeof (script_name), "..\\scripts\\scripts_generated\\%s_%s.txt", in_script_name,time_format);
	strcpy_s (final_script_name, sizeof (final_script_name), script_name);
	status=XAPP_ScriptFileOpen(handle4, script_name, "a");
	if (status != X_OK)
		return X_ERROR;

	status = XAPP_InitScriptGeneration(channel_set_id,delete_ctlg,stop_xpush);
	if (status) {
		return X_ERROR;
	}

	script_started = XTRUE;
	print_verification = XTRUE;

	return X_OK;
   
}

/*===========================================================================*/
XSTATUS XAPP_StopScriptWithError (_in_ XUCHAR *error_msg)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/	
{
	XSTATUS status = XSTATUS_OK;

	if (!script_started){
		return status;
	}

	fprintf(ScriptFiles[handle2], "ERROR:  %s \n\n", error_msg);
	//XAPP_Debug(X_ERROR, "Script generation was stopped!!") ;
	fprintf(ScriptFiles[handle2],"\n!!!!!! NOTE !!!!!!\n");
	fprintf(ScriptFiles[handle2],"Script generation was stopped!\n");
	fprintf(ScriptFiles[handle2],"!!!!!! NOTE !!!!!!\n\n");
	print_verification = XFALSE;
	status = XAPP_StopScript();
	return status;
}

/*===========================================================================*/
XSTATUS XAPP_GetScriptName (_out_ char *script_name)
/*!<
  \Description: view last generated script 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/	
{

	strcpy_s (script_name, 100, final_script_name);
	return XSTATUS_OK;
}

#endif
/*===========================================================================*/
XSTATUS XAPP_GetChannelIndex(_in_  XUSHORT  channel_key, _out_ int * channel_index)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/	
{

	int i;
	
	for (i= 0; i< channel_set.num_channels; i++){
		if (channel_set.channels[i] == channel_key){
			* channel_index = i ;
		    return X_OK;
		}
	}

	// channel key in not in this channel set
	fprintf(ScriptFiles[handle2], "ERROR:  XAPP_GetChannelIndex: Channel set doesn't include channel %d !!!!!!!!!!!!! \n\n", channel_key);
	//XAPP_Debug(X_ERROR, "XAPP_GetChannelIndex: Channel set doesn't include channel %d", channel_key) ;
	
	return X_ERROR;      
}

/*===========================================================================*/
XSTATUS XAPP_GetIndexOfHandle(_in_ int type, _in_ XPROGHANDLE prog_handle, _in_ char * function_name, _out_ int * index)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/	
{

	int i;
	
	switch (type) {
		case PROG_HANDLE: // for regular programs (record and reminder) and MR
			//JU@NDS we don't call it with SFRB_HANDLE
    //    case SFRB_HANDLE: // when there is SFRB we add event to progs_handles array as new program
			for (i = 0; i < progs_handles.num_progs; i++){
				if (progs_handles.progs[i] == prog_handle){
					* index = i;
					return X_OK;	 	
				}
			}
				
			break;
		case RB_HANDLE: // for rb
			for (i = 0; i < rb_handles.num_progs; i++){
				if (rb_handles.progs[i] == prog_handle){
				* index = i;
				return X_OK;	 	
				}
			}
			break;			
		default:
	       	fprintf(ScriptFiles[handle2], "ERROR: type %d is not handled in this function \n\n", type);
			//XAPP_Debug(X_ERROR, "ERROR: type %d is not handled in this function \n\n", type);
			return X_ERROR;	
	}

			// prog_handle is not in the progs_handles array
			fprintf(ScriptFiles[handle2], "ERROR: %s: something wrong in  process of handling of program handles: prog_handle [%d] isn't found in array  !!!!!!!!!!!!! \n\n", function_name,prog_handle);
			//XAPP_Debug(X_ERROR, "%s: something wrong in  process of handling of program:  handles prog_handle [%d] is not found in array ", function_name,prog_handle);
			return X_ERROR;
	

	return X_OK;
}

#if 0
/*===========================================================================*/
XSTATUS XAPP_GetCatalogState( _out_ int* all_events, _out_ int *regular_events,  _out_ int *rb_events, _out_ int *reminders, _out_ int *xpush_events, _out_ int *reserved1, _out_ int *reserved2 ) 
/*!<
  \Description: Gets the state of Catalog (number of regular events, rb event, xpush events and reminders)
  \Parameters:
  \- all_events :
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
{
    XSTATUS status ; 
	XSORT_FUNC_TYPE		sort; 

    status = XSTATUS_OK;
	sort = E_XSORT_TIME;
	*reserved1 = 0;
	*reserved2 = 0;
	*all_events = 0;
	*xpush_events=0;
	*reminders=0;
	*rb_events=0;
	*regular_events=0;
 
	status |= XAPP_CTLG_SetFilterSort ( E_XFILTER_REVIEW_BUFFER, sort ) ;
	status |= XAPP_CTLG_GetNumItems ( rb_events ) ;

#if !defined (PROJECT_WITHOUT_XPUSH)
/*	
JU@NDS should be immplemented!!!! see bug bug 32841!!!!!!
status |= XAPP_CTLG_SetFilterSort ( E_XFILTER_PULL_VOD, sort ) ;
	status |= XAPP_CTLG_GetNumItems ( xpush_events ) ; */
#endif //end PROJECT_WITHOUT_XPUSH

	status |= XAPP_CTLG_SetFilterSort ( E_XFILTER_REMIND, sort ) ;
	status |= XAPP_CTLG_GetNumItems ( reminders ) ;

	status |= XAPP_CTLG_SetFilterSort (  E_XFILTER_RECORD, sort ) ;
	status |= XAPP_CTLG_GetNumItems ( regular_events ) ;

	status |= XAPP_CTLG_SetFilterSort (  E_XFILTER_EPG_ALL, sort ) ;
	status |= XAPP_CTLG_GetNumItems ( all_events ) ;
	
	return status ; 
}
#endif

/*===========================================================================*/
XSTATUS XAPP_PrintVariable(_in_ char * type, _in_ char * name)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/	
{

	int i;

	for (i=0; i<=last_variable; i++){
		if (!strcmp(array_of_variables[i].name, name)){ //this variable exists already		 	
	          return X_OK;		 	
             }
	}
		//we didn't find such name in the array
		last_variable++;
		if (last_variable==100){
			//we dont have place for next variable
				fprintf(ScriptFiles[handle2], "ERROR:  XAPP_PrintVariable(): array has no place for variable!!!");
			//	XAPP_Debug(X_ERROR, " XAPP_PrintVariable(): array has no place for variable!!! ") ;
			   //@@TODO: return X_ERROR; exit script generation??
		//	return X_ERROR;
			}
		
        strcpy_s(array_of_variables[last_variable].name, sizeof (array_of_variables[last_variable].name),name);
		strcpy_s(array_of_variables[last_variable].type,sizeof (array_of_variables[last_variable].type), type); 
		fprintf(ScriptFiles[handle1],"\t%s  %s ; \n", type, name);
	
	return X_OK;
}

#if 0
/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_SetHandle(_in_ int type, _in_ XPROGHANDLE   prog_handle)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/	
{

	if (!script_started) // Exit if the script generation was not started
 		return X_OK;
 
	if (prog_handle == XPROGHANDLE_ILLEGAL){
		fprintf(ScriptFiles[handle2], "ERROR:  XAPP_SCRIPTGEN_SetHandle: prog_handle is illegal %d !!!!!!!!!!!!! \n\n", prog_handle);
	 //	XAPP_Debug(X_ERROR, "XAPP_SCRIPTGEN_SetHandle: prog_handle is illegal!!  ") ;
	//	@@TODO: return X_ERROR; exit script generation??
	}

	if (progs_handles.num_progs == XAPP_MAX_PROG_SET ||rb_handles.num_progs == XAPP_MAX_PROG_SET ){
		fprintf(ScriptFiles[handle2], "ERROR:  XAPP_SCRIPTGEN_SetHandle: you got MAX limit of programs!!!!!!!!!!!!! \n\n");
//	 	XAPP_Debug(X_ERROR, "XAPP_SCRIPTGEN_SetHandle: you got MAX limit of programs!!") ;
//		XAPP_Debug(X_ERROR, "Script generation was stopped!!") ;
		fprintf(ScriptFiles[handle2],"\n!!!!!! NOTE !!!!!!\n");
		fprintf(ScriptFiles[handle2],"Script generation was stopped!\n");
		fprintf(ScriptFiles[handle2],"!!!!!! NOTE !!!!!!\n\n");
		print_verification = XFALSE;
		status = XAPP_StopScript();
		return X_ERROR;
	}

	switch (type) {
		case PROG_HANDLE: // for regular programs (record and reminder) and MR
        case SFRB_HANDLE: // when there is SFRB we add event to progs_handles array as new program
			prog_index ++ ;
			progs_handles.progs[prog_index] = prog_handle;			
			progs_handles.num_progs++;
	//		XAPP_Debug(XSTATUS_OK, "XAPP_SCRIPTGEN_SetHandle: set  handle %d for the event[%d]", prog_handle, prog_index) ;
			break;
		case RB_HANDLE: // for rb
			rb_index ++ ;
			rb_handles.progs[rb_index] = prog_handle;	
			rb_handles.num_progs++;
//			XAPP_Debug(XSTATUS_OK, "XAPP_SCRIPTGEN_SetHandle: set  handle %d for the RB event[%d]", prog_handle, prog_index) ;
			break;
		default:
			fprintf(ScriptFiles[handle2], "ERROR:  XAPP_SCRIPTGEN_SetHandle: unknown 'type' parametr!!!!!!!!!!!! \n\n");
	// 		XAPP_Debug(X_ERROR, "XAPP_SCRIPTGEN_SetHandle: unknown 'type' parametr!!") ;
		//	XAPP_Debug(X_ERROR, "Script generation was stopped!!") ;
			fprintf(ScriptFiles[handle2],"\n!!!!!! NOTE !!!!!!\n");
			fprintf(ScriptFiles[handle2],"Script generation was stopped!\n");
			fprintf(ScriptFiles[handle2],"!!!!!! NOTE !!!!!!\n\n");
			print_verification = XFALSE;
			status = XAPP_StopScript();
			return X_ERROR;
		}

	return X_OK;
}
#endif

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_NotifyMsg (_in_ int notify_value, _in_ char * notify_msg ) 
/*!<
  \Description: convert notifications to block of functions that sets and waits to this notification.
				convert only needed notifocations as for example E_XRCM_NOTIFY_CONFLICT_OPENED
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/	
{


	XBOOL is_rb_on;
	XDURATION rb_duration;

	//AG@NDS: remove the check about the print_flag
	//if (print_flag &&  script_started){  // to add this function to script 
	if (script_started){  // to add this function to script 
		switch(notify_value)
		{  
		  case E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD:
					status = XAPP_SETUP_GetReviewBufferDuration (&rb_duration);
					/*JU@NDS only on case RB OFF we need to wait notification in the script. In other cases that notification
						is waited in XAPP code itself (in XAPP_RB_Stop and in XAPP_RB_StopReviewBaffer)*/
					if (rb_duration == 0){
						fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
						fprintf(ScriptFiles[handle2],  "\n\tSCRIPT_SetNotifyPayload ( 0, %s , &notify_payload ) ;\n", notify_msg);
					    fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;\n\n");
					}
            break;
			case E_XPVR_NOTIFY_REACHED_BEGIN:
			case E_XPVR_NOTIFY_REACHED_END:
				XAPP_calcDelay (&delay) ;
				fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
				fprintf(ScriptFiles[handle2],  "\n\tSCRIPT_SetNotifyPayload ( 0, %s , &notify_payload ) ;\n", notify_msg);
				status = XAPP_RB_IsActive (&is_rb_on);
				if (is_rb_on) //End/Begin of RB
					fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitNotify ( &notify_payload, timeout+30000, time_depth+30) ;\n\n");
				else		  //End/Begin of PlayBack
					fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;\n\n");
				break;
			//IF@NDS: dtune notifications
#if defined(FOXTEL_IQ2_4SR) || defined(XAPP_USE_DTUNE)
			case E_XPVR_NOTIFY_CREATED_DTUNE:
			case E_XPVR_NOTIFY_START_DTUNE:
			case E_XPVR_NOTIFY_STOP_DTUNE:
			case E_XPVR_NOTIFY_ERR_DTUNE:
			case E_XPVR_NOTIFY_DTUNE_SNATCHED:
			case E_XPVR_NOTIFY_WARN_DTUNE:
			case E_XPVR_NOTIFY_DESTROYED_DTUNE:
#endif
			//split the notifications to 2 groups: immediate notifications and those that we need to wait for
			case E_XPVR_NOTIFY_LIVE_SNATCHED:
			case E_XPVR_NOTIFY_START_RECORD:
			case E_XPVR_NOTIFY_STOP_RECORD:
			/*AG@NDS: NDSqc00136994: add more time to reached end/reached begin notifications
			because cut of RB is done every 30 sec
			case E_XPVR_NOTIFY_REACHED_BEGIN:
			case E_XPVR_NOTIFY_REACHED_END:	*/
			//AG@NDS: reached_new_event notification is not relevant for the scripts
			//case E_XPVR_NOTIFY_REACHED_NEW_EVENT:
			case E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD_SPLIT:
			case E_XRCM_NOTIFY_CONFLICT_OPENED:	
			case E_XCATALOG_NOTIFY_PROGRAM_UPDATED:
			case E_XCATALOG_NOTIFY_PROGRAM_RECORD_FAIL:
			case E_XCATALOG_NOTIFY_PROGRAM_REMINDER:
            case E_XDEVICE_MANAGER_NOTIFY:
#if !defined(XTVSER_CONFIG_XTV_4_2)
			case E_XDEVICEMAN_NOTIFY_POWER_STATE_CHANGED:
#endif
			case E_XPVR_NOTIFY_END_REVIEW_BUFFER://@@TODO: ? immediate or not?
				XAPP_calcDelay (&delay) ;
				fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);

			//AG@NDS: don't wait for those notifications in the scripts, only in the engine after calling to xpvr functions.
			//case E_XPVR_NOTIFY_START_LIVE:   
			//case E_XPVR_NOTIFY_STOP_LIVE:
			//case E_XPVR_NOTIFY_START_PLAY:
			//case E_XPVR_NOTIFY_STOP_PLAY:
			//case E_XPVR_NOTIFY_SPEED:
			//case E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD:
			case E_XCATALOG_NOTIFY_PROGRAM_DELETED:
				fprintf(ScriptFiles[handle2],  "\n\tSCRIPT_SetNotifyPayload ( 0, %s , &notify_payload ) ;\n", notify_msg);
			    fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitNotify ( &notify_payload, timeout, time_depth) ;\n\n");
		break;
	}
	
	//AG@NDS: remove the check about the print_flag
	//*is_main = XTRUE;  
	//XAPP_UpdatePrintFlag (*is_main); 
	//}
	//else{   // this function wasn't called from main function therefore we don't add it to script
	//	*is_main = XFALSE;  
	}

	return X_OK; 
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_PrintScenario (_in_ char * format, ...)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/	
{
	char 	msg[XAPP_MAX_MSG] ;
	char 	scenario_msg[XAPP_MAX_MSG] = "\t";
	char 	report_msg[XAPP_MAX_MSG] = "\n\tXAPP_Debug (XAPP_REPORT, \"</STEP><STEP name=\\\"";
	char 	report_suffix[XAPP_MAX_MSG] = "\\\">\");\n ";
	va_list	args ; 

	va_start ( args, format ) ;
	//vsprintf_s (msg, sizeof ( msg) , format, args ) ;
	va_end ( args ) ;

    //strcat_s (report_msg,sizeof (report_msg),msg);
	//strcat_s (report_msg,sizeof (report_msg), report_suffix);

	strcat(report_msg,msg);
	strcat (report_msg, report_suffix);
	fprintf(ScriptFiles[handle2],report_msg);
	//strcat_s (scenario_msg,sizeof (scenario_msg), msg);
	//strcat_s (scenario_msg,sizeof (scenario_msg), "\n");

	strcat (scenario_msg, msg);
	strcat (scenario_msg, "\n");
	
	fprintf(ScriptFiles[handle3],scenario_msg);

	return X_OK;
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_CTLG_BookRecording ( _out_ XBOOL *is_main, _in_  XUSHORT       channel_key,
                                  _in_ XTIME * time, 
                                  _out_ XPROGHANDLE   prog_handle,
								  _in_  XBOOL			is_hd )
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/	
{
       int time_correction_mins;

	if (print_flag &&  script_started){  // to add this function to script
		
        	XAPP_PrintVariable("XBOOL","is_hd"); 
		XAPP_PrintVariable("int","delta"); 


		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);

		status = XAPP_GetChannelIndex(channel_key, &channel_index);
		if (status != X_OK){
			//XAPP_Debug(X_ERROR, "XAPP_SCRIPTGEN_XAPP_CTLG_BookRecording: XAPP_GetChannelIndex returned an error!!") ;
		//	XAPP_Debug(X_ERROR, "Script generation was stopped!") ;
			fprintf(ScriptFiles[handle2],"\n!!!!!! NOTE !!!!!!\n");
			fprintf(ScriptFiles[handle2],"XAPP_SCRIPTGEN_XAPP_CTLG_BookRecording: XAPP_GetChannelIndex returned an error (%d). \n", status);
			fprintf(ScriptFiles[handle2],"Script generation was stopped!\n");
			fprintf(ScriptFiles[handle2],"!!!!!! NOTE !!!!!!\n\n");
			print_verification = XFALSE;
//			status = XAPP_StopScript();
			return XSTATUS_ERROR;
		}

		
		//get the cycle of the channel_key
		
		cycle = channel_set.cycle[channel_index];

		XAPP_calcDelta (*time, cycle, &delta);  

		//JU@NDS Fix for delta
		// Algorithm: if start time of script > cycle of channel we need to correct delta and this channel isn't channel with the longest duration of events in the set
/* Example: set with ch A (5 mins) and  ch B (30 mins) duration

     |-a--|-b--|-c--|-d--|-e--|---|     ch A
   7:30                                           8:00
                          *start time 7:47

      book event  C
      delta wull be calculate in the XAPP_calcDelta() accoring to start time and will be 0
      but during running of script time T will be X:30 (becuase time T is calculated according to the channel B with 30 mins events)
      So we need to correct delta of event C 
      It sbould be delta=10 and start time of event C will be T+10 
*/
		
        time_correction_mins = time_correction / SEC_PER_MIN;
		
		if (time_correction_mins >= cycle){
			delta=delta + (time_correction_mins/cycle)*cycle;
		}
		
		XAPP_ValueToDefine(XBOOL_TYPE,is_hd, definition_string) ;
   
		fprintf(ScriptFiles[handle2],"\tis_hd  = %s;   \n", definition_string);
		fprintf(ScriptFiles[handle2],"\tdelta = %d;   \n", delta);
	
		XAPP_SCRIPTGEN_PrintScenario ("/* T0+%dsec--Book for recording event[%d] at start_time=T0+[%d]min on channel[%d] */",delay+time_correction, prog_index+1, delta , channel_index);
	
		//this fucntion is called before real adding of handle therefore prog_index isn't  updated. So we need +1
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_CTLG_BookRecordingAtDelta (channel_set.channels[%d], delta,  &progs_handles.progs[%d], is_hd); \n", channel_index, prog_index+1);
		fprintf(ScriptFiles[handle2], "\tprogs_handles.num_progs++; \n ");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  
		XAPP_UpdatePrintFlag (*is_main); 
	}
    else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}

	return X_OK; 

}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_CTLG_BookReminder ( _out_ XBOOL *is_main, _in_  XUSHORT channel_key,                               
                                  _in_  XTIME  * time,                               
                                 _out_ XPROGHANDLE    prog_handle)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/			
{
        int time_correction_mins;

	if (print_flag &&  script_started){  // to add this function to script 
       
		delta = 0;

		XAPP_PrintVariable("int","delta"); 

		status = XAPP_GetChannelIndex(channel_key, &channel_index);
		if (status != X_OK){
			//XAPP_Debug(X_ERROR, "XAPP_SCRIPTGEN_XAPP_CTLG_BookReminder: XAPP_GetChannelIndex returned an error!!") ;
			//XAPP_Debug(X_ERROR, "Script generation was stopped!") ;
			fprintf(ScriptFiles[handle2],"\n!!!!!! NOTE !!!!!!\n");
			fprintf(ScriptFiles[handle2],"XAPP_SCRIPTGEN_XAPP_CTLG_BookReminder: XAPP_GetChannelIndex returned an error (%d). \n", status);
			fprintf(ScriptFiles[handle2],"Script generation was stopped!\n");
			fprintf(ScriptFiles[handle2],"!!!!!! NOTE !!!!!!\n\n");
			print_verification = XFALSE;
//			status = XAPP_StopScript();
			return XSTATUS_ERROR;
		}

		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);

		//get the cycle of the channel_key
		
		cycle = channel_set.cycle[channel_index];


		XAPP_calcDelta (*time, cycle, &delta);
           
//JU@NDS Fix for delta. See details in comments of XAPP_SCRIPTGEN_XAPP_CTLG_BookRecording()
		time_correction_mins = time_correction / SEC_PER_MIN;
		
		if (time_correction_mins >= cycle){
			delta=delta + (time_correction_mins/cycle)*cycle;

		}

		XAPP_SCRIPTGEN_PrintScenario ("/* T0+%dsec--Book for reminder event[%d] at start_time=T0+[%d]min on channel[%d] */ ",delay+time_correction, prog_index+1, delta , channel_index);

		fprintf(ScriptFiles[handle2],"\tdelta = %d;   \n", delta);
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_CTLG_BookReminderAtDelta (channel_set.channels[%d], delta,  &progs_handles.progs[%d]); \n", channel_index, prog_index+1);
		fprintf(ScriptFiles[handle2], "\tprogs_handles.num_progs++; \n ");
		fprintf(ScriptFiles[handle2],  "\n");

 		*is_main = XTRUE;  
		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}

	return X_OK; 
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_CTLG_BookManual (_out_ XBOOL *is_main,  _in_  XUSHORT               channel_key,
                                _in_  XTIME  * time,                              
                               _in_  XBOOKING_STRATEGY     strategy,
                               _in_  XRECORD_MAN_FREQUENCY frequency,                                                                                                                                                                                                                  
							   _in_  XDURATION			   duration, 
                               _out_ XPROGHANDLE         * prog_handle ) 
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/	
{
	
	XULONG manual_delta;

	
	if  (print_flag &&  script_started){  // to add this function to script 

		 XAPP_PrintVariable("XULONG", "manual_delta"); 
		XAPP_PrintVariable("XDURATION","duration"); 		


		status = XAPP_GetChannelIndex(channel_key, &channel_index);
		if (status != X_OK){
			//XAPP_Debug(X_ERROR, "XAPP_SCRIPTGEN_XAPP_CTLG_BookManual: XAPP_GetChannelIndex returned an error!!") ;
		//	XAPP_Debug(X_ERROR, "Script generation was stopped!") ;
			fprintf(ScriptFiles[handle2],"\n!!!!!! NOTE !!!!!!\n");
			fprintf(ScriptFiles[handle2],"XAPP_SCRIPTGEN_XAPP_CTLG_BookManual: XAPP_GetChannelIndex returned an error (%d). \n", status);
			fprintf(ScriptFiles[handle2],"Script generation was stopped!\n");
			fprintf(ScriptFiles[handle2],"!!!!!! NOTE !!!!!!\n\n");
			print_verification = XFALSE;
//			status = XAPP_StopScript();
			return XSTATUS_ERROR;
		}


		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);

		//AG@NDS: calculate the currect delta for MR:
		manual_delta = time->time - script_start_STB_time +time_correction;

		fprintf(ScriptFiles[handle2],"\tmanual_delta = %d;   //manual_delta is in seconds \n", manual_delta);
		fprintf(ScriptFiles[handle2],"\tduration = %d;    \n", duration);
	
		XAPP_ValueToDefine(XRECORD_MAN_FREQUENCY_TYPE, frequency, definition_string) ; 
	
		XAPP_SCRIPTGEN_PrintScenario ("/* T0+%dsec--Book Manual recording event[%d] at start_time=T0+[%d]sec with duration [%d]min on channel[%d] */ ",delay+time_correction, prog_index+1, manual_delta , duration/60000, channel_index);
	
		//@@TODO: JU@NDS I think that we need only F_XBOOKING_STRATEGY_RECORD as strategy for MR
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_CTLG_BookManualAtDelta (channel_set.channels[%d], manual_delta, F_XBOOKING_STRATEGY_RECORD, %s, duration,  &progs_handles.progs[%d]); \n", channel_index, definition_string, prog_index+1);
		fprintf(ScriptFiles[handle2], "\tprogs_handles.num_progs++; \n ");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  
		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}

	return X_OK; 
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_CTLG_FinishProcess ( _out_ XBOOL *is_main, _in_ XPROGHANDLE prog_handle, 
								  _in_ XBOOL do_commit )
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/	
{
	int index;								  

	if (print_flag &&  script_started){  // to add this function to script 	
  	   
		XAPP_PrintVariable("XBOOL","do_commit"); 

		XAPP_ValueToDefine(XBOOL_TYPE,do_commit, definition_string) ;
       	fprintf(ScriptFiles[handle2],"\tdo_commit=%s;   \n", definition_string);
		
		status = XAPP_GetIndexOfHandle(PROG_HANDLE, prog_handle,  "XAPP_SCRIPTGEN_XAPP_CTLG_FinishProcess", &index);
		if (status != X_OK){
			XAPP_Debug(X_ERROR, "XAPP_SCRIPTGEN_XAPP_CTLG_FinishProcess: XAPP_GetIndexOfHandle returned an error!!") ;
			XAPP_Debug(X_ERROR, "Script generation was stopped!") ;
			fprintf(ScriptFiles[handle2],"\n!!!!!! NOTE !!!!!!\n");
			fprintf(ScriptFiles[handle2],"XAPP_SCRIPTGEN_XAPP_CTLG_FinishProcess: XAPP_GetIndexOfHandle returned an error (%d). \n", status);
			fprintf(ScriptFiles[handle2],"Script generation was stopped!\n");
			fprintf(ScriptFiles[handle2],"!!!!!! NOTE !!!!!!\n\n");
//	 		status = XAPP_StopScript();
			return XSTATUS_ERROR;
		}
	 
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_CTLG_FinishProcess (progs_handles.progs[%d], do_commit); \n", index);
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  
		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}

	return X_OK; 
}	

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_RCM_Close  (_out_ XBOOL *is_main)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/	
{

	if (print_flag &&  script_started){  // to add this function to script 
		
		
	//JU@NDS CQ 32856
		if (step_back){
            XAPP_SCRIPTGEN_PrintScenario ("/* T0+%dsec--Conflict resolution: Press back.*/ ",delay+time_correction);
		}else{
			step_back = XTRUE;  // for the next conflict of script
		}

		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_RCM_Close (); \n");
		fprintf(ScriptFiles[handle2],  "\n");

  		*is_main = XTRUE;  
		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}

	return X_OK; 
}	

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_RCM_StartQuery ( _out_ XBOOL *is_main, _in_  XRCM_QUERY_TYPE query_type,
							  _out_ XPROGHANDLE prog_handles [XAPP_RCM_MAX_JOBS],
							  _out_  int * actual_jobs )
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/	
{

	if (print_flag &&  script_started){  // to add this function to script  

		XAPP_ValueToDefine(XRCM_QUERY,query_type, definition_string) ; 

		if (query_type == E_XRCM_QUERY_TYPE_MONITORING_MONITORED)
		{
			cancel_live = XTRUE;
		}

		//we use conflict_handles [XAPP_RCM_MAX_JOBS] in scripts instaed of old XPROGHANDLE prog_handles [XAPP_RCM_MAX_JOBS];
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_RCM_StartQuery (%s, conflict_handles, &actual_jobs); \n", definition_string);
		fprintf(ScriptFiles[handle2],  "\n");


  		*is_main = XTRUE;  
		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}

	return X_OK; 			  
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_RCM_UpdateResolution ( _out_ XBOOL *is_main, _in_ int event_index ) 
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/	
{

	if (print_flag &&  script_started){  // to add this function to script 
	
		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
			
		//@@TODO: JU@NDS I'm not sure that it is enough to send event_index -  I need to check it by testing !!!!!!!!!!!!!!!!!!!
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_RCM_UpdateResolution  (%d); \n", event_index);
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  
		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}

	return X_OK; 
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_RCM_ByNotification (_out_ XBOOL *is_main,  _in_ XRCM_CONFLICT_HANDLE	   conflict_handle )
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/	
{
	
	if (print_flag &&  script_started){  // to add this function to script  

	//This function is called only when notification about conflict arrives. 
		XAPP_calcDelay (&delay) ;
		XAPP_SCRIPTGEN_PrintScenario ("/* T0+%dsec--Conflict opened by notification.*/ ",delay+time_correction);

		//@@TODO: JU@NDS I'm not sure that it is enough - I need to check it by testing !!!!!!!!!!!!!!!!!!! 
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_RCM_ByNotification ( notify_payload.identifier ) ; \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  
		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}

	return X_OK; 
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_RCM_BasicQuery ( _out_ XBOOL *is_main, _out_ XPROGHANDLE prog_handles [XAPP_RCM_MAX_JOBS], 
							  _out_ int *	jobs )
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/	
{

	if (print_flag &&  script_started){  // to add this function to script 
	
		//JU@NDS we use conflict_handles [XAPP_RCM_MAX_JOBS] in scripts instaed of old XPROGHANDLE prog_handles [XAPP_RCM_MAX_JOBS];
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_RCM_BasicQuery (conflict_handles, &actual_jobs); \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  
		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}

	return X_OK; 
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_RCM_CommitAnyway(_out_ XBOOL *is_main,  _out_ XBOOL * is_resolved ) 
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/	
{

	if  (print_flag &&  script_started){  // to add this function to script 
	
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_RCM_CommitAnyway (&is_resolved); \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  
		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}

	return X_OK; 
}

/*===========================================================================*/
XSTATUS  XAPP_SCRIPTGEN_XAPP_RCM_BeginConflictSession(_out_ XBOOL *is_main,  _in_ XAPP_RCM_CLASH_TYPE  clash_type )
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/	
{

	if  (print_flag &&  script_started){  // to add this function to script  
	
		XAPP_calcDelay (&delay) ;
		XAPP_ValueToDefine(XAPP_RCM_CLASH, clash_type, definition_string) ;
		XAPP_SCRIPTGEN_PrintScenario ("/* T0+%dsec--Conflict [%s] opened.*/ ",delay+time_correction, definition_string);
	
		fprintf(ScriptFiles[handle2],  "\tstatus =XAPP_RCM_BeginConflictSession (); \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  
		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}

	return X_OK; 
}
/*===========================================================================*/
XSTATUS  XAPP_SCRIPTGEN_XAPP_RCM_ReleaseConflictHandle(_out_ XBOOL *is_main )
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/	
{

	if  (print_flag &&  script_started){  // to add this function to script  
	
		
		fprintf(ScriptFiles[handle2],  "\tstatus =XAPP_RCM_ReleaseConflictHandle (); \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  
		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}

	return X_OK; 
}

/*===========================================================================*/
XSTATUS  XAPP_SCRIPTGEN_XAPP_RCM_OneMinuteBefore   ( _out_ XBOOL *is_main, _in_  XRCM_CONFLICT_HANDLE conflict_handle ) 
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/	
{

// @@TODO: JU@NDS I think we don't need to implement this function

	if (print_flag &&  script_started){  // to add this function to script 
	
		fprintf(ScriptFiles[handle2],  "ERROR: JU@NDS  if you got this error in your script please inform Julia Uvarov about it!!! \n\n");
		fprintf(ScriptFiles[handle2],  "XAPP_SCRIPTGEN_XAPP_RCM_OneMinuteBefore isn't implemented!!!!!!!!!! \n");
		fprintf(ScriptFiles[handle2],  "\n");

		//XAPP_Debug(X_ERROR, "XAPP_SCRIPTGEN_XAPP_RCM_OneMinuteBefore is not implemented!");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}

	return X_OK; 
}

/*===========================================================================*/
XSTATUS  XAPP_SCRIPTGEN_XAPP_RCM_TunerImmediateForViewing    ( _out_ XBOOL *is_main, _in_ XUSHORT channel_key ,
											    _out_ XBOOL * conflict_exists  )
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/	
{
	if (print_flag &&  script_started){  // to add this function to script 
	
		status = XAPP_GetChannelIndex(channel_key, &channel_index);
		if (status != X_OK){
			//XAPP_Debug(X_ERROR, "XAPP_SCRIPTGEN_XAPP_RCM_TunerImmediateForViewing: XAPP_GetChannelIndex returned an error!!") ;
		//	XAPP_Debug(X_ERROR, "Script generation was stopped!") ;
			fprintf(ScriptFiles[handle2],"\n!!!!!! NOTE !!!!!!\n");
			fprintf(ScriptFiles[handle2],"XAPP_SCRIPTGEN_XAPP_RCM_TunerImmediateForViewing: XAPP_GetChannelIndex returned an error (%d). \n", status);
			fprintf(ScriptFiles[handle2],"Script generation was stopped!\n");
			fprintf(ScriptFiles[handle2],"!!!!!! NOTE !!!!!!\n\n");
			print_verification = XFALSE;
//			status = XAPP_StopScript();
		}

		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
	
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_RCM_TunerImmediateForViewing (channel_set.channels[%d], &conflict_exists); \n", channel_index);
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
	*is_main = XFALSE;  
	}

	return X_OK; 
											    
}

/*===========================================================================*/
XSTATUS  XAPP_SCRIPTGEN_XAPP_RCM_TunerImmediateForEPG    ( _out_ XBOOL *is_main, _out_ XBOOL * conflict_exists  ) 
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/	
{

	if  (print_flag &&  script_started){  // to add this function to script 

		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_RCM_TunerImmediateForEPG (&conflict_exists); \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}

	return X_OK; 
									    
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_RCM_TunerBooking ( _out_ XBOOL *is_main, _in_  XPROGHANDLE		  prog_handle , 								   							   
								   _in_  XAPP_RCM_CLASH_TYPE  clash_type , 
								   _out_ XBOOL				  * conflict_exists ) 
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/	
{

	int index;

	if (print_flag &&  script_started){  // to add this function to script 
		
		status = XAPP_GetIndexOfHandle(PROG_HANDLE, prog_handle,  "XAPP_SCRIPTGEN_XAPP_RCM_DiskBooking", &index);
		if (status != X_OK){
		//	XAPP_Debug(X_ERROR, "XAPP_SCRIPTGEN_XAPP_RCM_TunerBooking: XAPP_GetIndexOfHandle returned an error!!") ;
		//	XAPP_Debug(X_ERROR, "Script generation was stopped!") ;
			fprintf(ScriptFiles[handle2],"\n!!!!!! NOTE !!!!!!\n");
			fprintf(ScriptFiles[handle2],"XAPP_SCRIPTGEN_XAPP_RCM_TunerBooking: XAPP_GetIndexOfHandle returned an error (%d). \n", status);
			fprintf(ScriptFiles[handle2],"Script generation was stopped!\n");
			fprintf(ScriptFiles[handle2],"!!!!!! NOTE !!!!!!\n\n");
			print_verification = XFALSE;
	 	//	status = XAPP_StopScript();
			return XSTATUS_ERROR;
		}

		XAPP_ValueToDefine(XAPP_RCM_CLASH,clash_type, definition_string) ;

		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_RCM_TunerBooking (progs_handles.progs[%d], %s, &conflict_exists); \n", index, definition_string);
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK; 
}

/*===========================================================================*/
XSTATUS  XAPP_SCRIPTGEN_XAPP_RCM_DiskBooking ( _out_ XBOOL *is_main, _in_  XPROGHANDLE		      prog_handle ,							    								
								_out_ XBOOL					* exists  )
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/	
{

	int index;

	if (print_flag &&  script_started){  // to add this function to script 
	
		status = XAPP_GetIndexOfHandle(PROG_HANDLE, prog_handle,  "XAPP_SCRIPTGEN_XAPP_RCM_DiskBooking", &index);
		if (status != X_OK){
			//XAPP_Debug(X_ERROR, "XAPP_SCRIPTGEN_XAPP_RCM_DiskBooking: XAPP_GetIndexOfHandle returned an error!!") ;
		//	XAPP_Debug(X_ERROR, "Script generation was stopped!") ;
			fprintf(ScriptFiles[handle2],"\n!!!!!! NOTE !!!!!!\n");
			fprintf(ScriptFiles[handle2],"XAPP_SCRIPTGEN_XAPP_RCM_DiskBooking: XAPP_GetIndexOfHandle returned an error (%d). \n", status);
			fprintf(ScriptFiles[handle2],"Script generation was stopped!\n");
			fprintf(ScriptFiles[handle2],"!!!!!! NOTE !!!!!!\n\n");
			print_verification = XFALSE;
	 //		status = XAPP_StopScript();
			return XSTATUS_ERROR;
		}

		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_RCM_DiskBooking (progs_handles.progs[%d], &conflict_exists); \n", index);
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK; 
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_RCM_CommitIfResolved ( _out_ XBOOL *is_main, _out_ XBOOL * is_resolved )
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/	
{	   

	if (print_flag &&  script_started){  // to add this function to script 
	
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_RCM_CommitIfResolved (&is_resolved); \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main functiontherefore we don't add it to script
		*is_main = XFALSE;  
	}

	return X_OK; 
}



/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_RCM_IsResolved (_out_ XBOOL *is_main,_out_ XBOOL * is_resolved)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/	
{
	
	if (print_flag &&  script_started){  // to add this function to script 

		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_RCM_IsResolved (&is_resolved); \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_RCM_DeleteEvent (_out_ XBOOL *is_main,_in_  int    event_index ,
							   _out_ XBOOL *is_resolved)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{
	
	if (print_flag &&  script_started){  // to add this function to script 

		XAPP_PrintVariable("int","event_index");

		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		
		fprintf(ScriptFiles[handle2],"\tevent_index=%d;     \n",event_index);

		//JU@NDS CQ 32856
		if (cancel_live){
			XAPP_SCRIPTGEN_PrintScenario ("/* T0+%dsec--Conflict resolution: Cancel live on channel[].*/ ",delay+time_correction);
		    cancel_live = XFALSE;
		}
		else
		{
			XAPP_SCRIPTGEN_PrintScenario ("/* T0+%dsec--Conflict resolution: Cancel event[].*/ ",delay+time_correction);
		}
		
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_RCM_DeleteEvent (event_index, &is_resolved); \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}
	
/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_RCM_CommitResolution (_out_ XBOOL *is_main,_in_  XBOOL only_if_resolved ,
							         _out_ XBOOL *is_resolved )
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{
	
	if (print_flag &&  script_started){  // to add this function to script 

		XAPP_PrintVariable("XBOOL","only_if_resolved");
		
		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		
		XAPP_ValueToDefine(XBOOL_TYPE,only_if_resolved, definition_string) ;
	
		fprintf(ScriptFiles[handle2],"\tonly_if_resolved = %s;   \n", definition_string);
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_RCM_CommitResolution (only_if_resolved, &is_resolved); \n");
		fprintf(ScriptFiles[handle2],  "\n");
      
		//JU@NDS CQ 32856: we don't need to print STPE about back
		step_back = XFALSE;
		
		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}
  

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_LIVE_Viewing ( _out_ XBOOL *is_main, _in_ XUSHORT channel_key )
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{

	if (print_flag &&  script_started){  // to add this function to script 
	
		status = XAPP_GetChannelIndex(channel_key, &channel_index);
		if (status != X_OK){
			//XAPP_Debug(X_ERROR, "XAPP_SCRIPTGEN_XAPP_LIVE_Viewing: XAPP_GetChannelIndex returned an error!!") ;
			//XAPP_Debug(X_ERROR, "Script generation was stopped!") ;
			fprintf(ScriptFiles[handle2],"\n!!!!!! NOTE !!!!!!\n");
			fprintf(ScriptFiles[handle2],"XAPP_SCRIPTGEN_XAPP_LIVE_Viewing: XAPP_GetChannelIndex returned an error (%d). \n", status);
			fprintf(ScriptFiles[handle2],"Script generation was stopped!\n");
			fprintf(ScriptFiles[handle2],"!!!!!! NOTE !!!!!!\n\n");
			print_verification = XFALSE;
//			status = XAPP_StopScript();
		}

		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		XAPP_SCRIPTGEN_PrintScenario ("/* T0+%dsec--Start Live Viewing on channel[%d] */",delay+time_correction, channel_index);	
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_LIVE_Viewing (channel_set.channels[%d]); \n", channel_index);
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}

	return X_OK; 
}
/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_LIVE_Viewing_No_RB_Stop ( _out_ XBOOL *is_main, _in_ XUSHORT channel_key )
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{

	if (print_flag &&  script_started){  // to add this function to script 
	
		status = XAPP_GetChannelIndex(channel_key, &channel_index);
		if (status != X_OK){
			//XAPP_Debug(X_ERROR, "XAPP_SCRIPTGEN_XAPP_LIVE_Viewing_No_RB_Stop: XAPP_GetChannelIndex returned an error!!") ;
			//XAPP_Debug(X_ERROR, "Script generation was stopped!") ;
			fprintf(ScriptFiles[handle2],"\n!!!!!! NOTE !!!!!!\n");
			fprintf(ScriptFiles[handle2],"XAPP_SCRIPTGEN_XAPP_LIVE_Viewing_No_RB_Stop: XAPP_GetChannelIndex returned an error (%d). \n", status);
			fprintf(ScriptFiles[handle2],"Script generation was stopped!\n");
			fprintf(ScriptFiles[handle2],"!!!!!! NOTE !!!!!!\n\n");
			print_verification = XFALSE;
//			status = XAPP_StopScript();
		}

		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		XAPP_SCRIPTGEN_PrintScenario ("/* T0+%dsec--Start Live Viewing on channel[%d] (no_RB_Stop) */",delay+time_correction, channel_index);	
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_LIVE_Viewing_No_RB_Stop (channel_set.channels[%d]); \n", channel_index);
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}

	return X_OK; 
}
/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_LIVE_EPG ( _out_ XBOOL *is_main)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{

	if (print_flag &&  script_started){  // to add this function to script 

		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		XAPP_SCRIPTGEN_PrintScenario ("/* T0+%dsec--Start Live EPG */",delay+time_correction);	
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_LIVE_EPG (); \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}

	return X_OK; 
}
/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_LIVE_Stop_No_RB_Stop ( _out_ XBOOL *is_main ) 
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{

	if (print_flag &&  script_started){  // to add this function to script 

		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		XAPP_SCRIPTGEN_PrintScenario ("/* T0+%dsec--Stop Live Viewing (No_RB_Stop) */",delay+time_correction);	
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_LIVE_Stop_No_RB_Stop (); \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}

	return X_OK; 
}
/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_LIVE_Stop ( _out_ XBOOL *is_main ) 
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{

	if (print_flag &&  script_started){  // to add this function to script 

		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		XAPP_SCRIPTGEN_PrintScenario ("/* T0+%dsec--Stop Live Viewing */",delay+time_correction);	
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_LIVE_Stop (); \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}

	return X_OK; 
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_LIVE_StandBy (_out_ XBOOL *is_main)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{

	
	if (print_flag &&  script_started){  // to add this function to script 

		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		XAPP_SCRIPTGEN_PrintScenario ("/* T0+%dsec--Go to standby */",delay+time_correction);
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_LIVE_StandBy (); \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_PLAY_Start ( _out_ XBOOL *is_main,  _in_ XPROGRAM_ID      prog_id,
                          _in_ XLONG            speed,
                          _in_ XPOSITION_OFFSET origin,
                          _in_ XLONG            position_in_ms ) 
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{

	XPROGHANDLE temp_prog_handle;
    int index;
	 	 
	if (print_flag &&  script_started){  // to add this function to script
	
		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		
		status = XAPP_CTLG_FindById ( prog_id, &temp_prog_handle);
		if (status != X_OK){
			//XAPP_Debug(X_ERROR, "XAPP_SCRIPTGEN_XAPP_PLAY_Start: XAPP_CTLG_FindById returned an error!!") ;
			//XAPP_Debug(X_ERROR, "Script generation was stopped!") ;
			fprintf(ScriptFiles[handle2],"\n!!!!!! NOTE !!!!!!\n");
			fprintf(ScriptFiles[handle2],"XAPP_SCRIPTGEN_XAPP_PLAY_Start: XAPP_CTLG_FindById returned an error (%d). \n", status);
			fprintf(ScriptFiles[handle2],"Script generation was stopped!\n");
			fprintf(ScriptFiles[handle2],"!!!!!! NOTE !!!!!!\n\n");
			print_verification = XFALSE;
//	 		status = XAPP_StopScript();
			return XSTATUS_ERROR;
		}
	 
		status = XAPP_GetIndexOfHandle(PROG_HANDLE, temp_prog_handle,  "XAPP_SCRIPTGEN_XAPP_PLAY_Start", &index);
		if (status != X_OK){
			//XAPP_Debug(X_ERROR, "XAPP_SCRIPTGEN_XAPP_PLAY_Start: XAPP_GetIndexOfHandle returned an error!!") ;
			//XAPP_Debug(X_ERROR, "Script generation was stopped!") ;
			fprintf(ScriptFiles[handle2],"\n!!!!!! NOTE !!!!!!\n");
			fprintf(ScriptFiles[handle2],"XAPP_SCRIPTGEN_XAPP_PLAY_Start: XAPP_GetIndexOfHandle returned an error (%d). \n", status);
			fprintf(ScriptFiles[handle2],"Script generation was stopped!\n");
			fprintf(ScriptFiles[handle2],"!!!!!! NOTE !!!!!!\n\n");
			print_verification = XFALSE;
//	 		status = XAPP_StopScript();
			return XSTATUS_ERROR;
		}

		XAPP_PrintVariable("XPROGRAM_ID","prog_id");
		XAPP_PrintVariable("XLONG","speed");
		XAPP_PrintVariable("XPOSITION_OFFSET","origin");
		XAPP_PrintVariable("XLONG","position_in_ms");

		//parameters for XAPP_CTLG_GetProperty()
		XAPP_PrintVariable("XDATA","data_val");
		XAPP_PrintVariable("XBOOL","bool_val");
		XAPP_PrintVariable("XUCHAR","string_val[XAPP_MAX_STRING_PROP] ");
		
			
		// Get the program id 
		fprintf(ScriptFiles[handle2], "\tstatus |= XAPP_CTLG_GetProperty ( progs_handles.progs[%d] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id); \n ", index); 

		fprintf(ScriptFiles[handle2],"\tspeed=%d;    \n",  speed);
		fprintf(ScriptFiles[handle2],"\torigin=%d;   \n",  origin);
		fprintf(ScriptFiles[handle2],"\tposition_in_ms=%d;    \n",  position_in_ms);
		XAPP_SCRIPTGEN_PrintScenario ("/* T0+%dsec--Start Playback of event[%d], at speed [%d], from [%d]msec */",delay+time_correction, index, speed, position_in_ms);
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}

	return X_OK; 
                          
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_PLAY_Stop ( _out_ XBOOL *is_main )  
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{
	
	if (print_flag &&  script_started){ 

		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		XAPP_SCRIPTGEN_PrintScenario ("/* T0+%dsec--Stop Playback  */",delay+time_correction);
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_PLAY_Stop (); \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}

	return X_OK; 
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_PLAY_SetSpeed (_out_ XBOOL * is_main, _in_ XLONG speed)  
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{

	if (print_flag &&  script_started){ 

		XAPP_PrintVariable("XLONG","speed");
		
		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		fprintf(ScriptFiles[handle2],  "\tspeed=%d;   \n", speed);		
		XAPP_SCRIPTGEN_PrintScenario ("/* T0+%dsec--Set speed of playback to [%d] */",delay+time_correction, speed);
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_PLAY_SetSpeed (speed); \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}

	return X_OK; 
}

/*===========================================================================*/
XSTATUS	XAPP_SCRIPTGEN_XAPP_PLAY_Pause (_out_ XBOOL *is_main)  
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{

	if (print_flag &&  script_started){  // to add this function to script 
	
		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		
		XAPP_SCRIPTGEN_PrintScenario ("/* T0+%dsec--Pause Playback */",delay+time_correction);
		
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_PLAY_Pause  (); \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

/*===========================================================================*/
XSTATUS	XAPP_SCRIPTGEN_XAPP_PLAY_SetPosition (_out_ XBOOL *is_main, _in_ XPOSITION_OFFSET origin,
												_in_ XLONG position_in_ms)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{
	
	if (print_flag &&  script_started){  // to add this function to script 

		XAPP_PrintVariable("XLONG","position_in_ms");
 
		XAPP_ValueToDefine(XPOSITION_OFFSET_TYPE,origin, definition_string) ;

		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		fprintf(ScriptFiles[handle2],"\tposition_in_ms=%d;    \n",position_in_ms);
		XAPP_SCRIPTGEN_PrintScenario ("/* T0+%dsec--Set Playback position to [%d]msec */",delay+time_correction, position_in_ms);
 		fprintf(ScriptFiles[handle2],"\tstatus |= XAPP_PLAY_SetPosition  (%s , position_in_ms); \n", definition_string);
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

/*===========================================================================*/
XSTATUS	XAPP_SCRIPTGEN_XAPP_RB_Stop (_out_ XBOOL *is_main)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{

	if (print_flag &&  script_started){  // to add this function to script 

		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
			
		XAPP_SCRIPTGEN_PrintScenario ("/* T0+%dsec--Stop Review Buffer */",delay+time_correction);
			
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_RB_Stop  (); \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_RB_Start (_out_ XBOOL *is_main)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{
  printf("\n INSide File=%s",__FILE__);
	int i;

	if (print_flag &&  script_started){  // to add this function to script 

       //Clean rb_handles array before RB starts
		for (i = 0; i< XAPP_MAX_PROG_SET; i++){
	       	rb_handles.progs[i]= XPROGHANDLE_ILLEGAL;  
		}
	 
		rb_index = -1; 	//for program handles of RB events (rb_handles)
		rb_handles.num_progs = 0;  //for program handles of RB events

		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		XAPP_SCRIPTGEN_PrintScenario ("/* T0+%dsec--Start Review Buffer recording */",delay+time_correction);			
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_RB_Start (); \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main functiontherefore we don't add it to script
		*is_main = XFALSE;  
	}

	return X_OK; 
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_RB_GetReviewBufferInfo (_out_ XBOOL * is_main)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{
	
	if (print_flag &&  script_started){  // to add this function to script 

		XAPP_PrintVariable("XPVR_RB_INFO","rb_info");

		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
			
		fprintf(ScriptFiles[handle2],  "\tmemset (&rb_info, 0, sizeof(XPVR_RB_INFO));  \n");
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_RB_GetReviewBufferInfo (&rb_info); \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  
	
		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main functiontherefore we don't add it to script
		*is_main = XFALSE;  
	}

	return X_OK; 
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_RB_CATALOG_Open (_out_ XBOOL *is_main, _in_ XUCHAR * cat_name)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{

	if (print_flag &&  script_started){  // to add this function to script 

		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_RB_CATALOG_Open ((XUCHAR*)\"%s\"); \n", cat_name);
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main functiontherefore we don't add it to script
		*is_main = XFALSE;  
	}

	return X_OK; 
	
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_RB_CATALOG_Close  (_out_ XBOOL * is_main)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{
	
	if (print_flag &&  script_started){  // to add this function to script 

		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
			
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_RB_CATALOG_Close ();  \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  
		
		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main functiontherefore we don't add it to script
		*is_main = XFALSE;  
	}

	return X_OK; 
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_RB_GetItem ( _out_ XBOOL * is_main, _in_ int index, 
						  _out_ XPROGHANDLE * prog_handle , 
						  _out_ XUCHAR		* name )
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{

	if (print_flag &&  script_started){  // to add this function to script 

         XAPP_PrintVariable("char","check_name[XAPP_MAX_NAME]");
		//@@TODO: JU@NDS I'm not sure that it is enough - I need to check by testing!!!!!!!!!!!!!!!
		 XAPP_PrintVariable("int","index");

		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
			
		fprintf(ScriptFiles[handle2],"\tindex=%d;    \n", index);
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_RB_GetItem (index, &rb_handles.progs[%d], (XUCHAR*) check_name );  \n", rb_index+1);
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main functiontherefore we don't add it to script
		*is_main = XFALSE;  
	}

	return X_OK; 				  
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_RB_SaveItem ( _out_ XBOOL *is_main,  _in_ XPROGHANDLE prog_handle ) 
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{

	int index;

	if (print_flag &&  script_started){  // to add this function to script 

		status = XAPP_GetIndexOfHandle(RB_HANDLE, prog_handle,  "XAPP_SCRIPTGEN_XAPP_RB_SaveItem", &index);
		if (status !=  X_OK){
			//XAPP_Debug(X_ERROR, "XAPP_SCRIPTGEN_XAPP_RB_SaveItem: XAPP_GetIndexOfHandle returned an error!!") ;
			//XAPP_Debug(X_ERROR, "Script generation was stopped!") ;
			fprintf(ScriptFiles[handle2],"\n!!!!!! NOTE !!!!!!\n");
			fprintf(ScriptFiles[handle2],"XAPP_SCRIPTGEN_XAPP_RB_SaveItem: XAPP_GetIndexOfHandle returned an error (%d). \n", status);
			fprintf(ScriptFiles[handle2],"Script generation was stopped!\n");
			fprintf(ScriptFiles[handle2],"!!!!!! NOTE !!!!!!\n\n");
			print_verification = XFALSE;
//	 		status = XAPP_StopScript();
			return XSTATUS_ERROR;
		}

		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		XAPP_SCRIPTGEN_PrintScenario ("/* T0+%dsec--Save From Reviev Buffer rb_event[%d],as event[%d] */",delay+time_correction, index, prog_index+1);			 
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_RB_SaveItem  (rb_handles.progs[%d]);  \n", index);
		fprintf(ScriptFiles[handle2],  "\tstatus |= SCRIPT_SetHandle  (SFRB_HANDLE, rb_handles.progs[%d]);  \n", index);
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  
	
		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main functiontherefore we don't add it to script
		*is_main = XFALSE;  
	}

	return X_OK; 	
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_RB_SetSpeed (_out_ XBOOL *is_main,_in_ XLONG speed)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{
	
	if (print_flag &&  script_started){  // to add this function to script 

		XAPP_PrintVariable("XLONG","speed");
		
		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		
		fprintf(ScriptFiles[handle2],"\tspeed=%d;     \n",speed);
		XAPP_SCRIPTGEN_PrintScenario ("/* T0+%dsec--Set speed [%d] to playback of Reviev Buffer */",delay+time_correction, speed);
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_RB_SetSpeed (speed); \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_RB_CatchUpToLive (_out_ XBOOL *is_main)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{
	
	if (print_flag &&  script_started){  // to add this function to script 

   		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		XAPP_SCRIPTGEN_PrintScenario ("/* T0+%dsec--Catch up to live */",delay+time_correction);	
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_RB_CatchUpToLive (); \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_RB_LivePause (_out_ XBOOL *is_main)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{
	
	if (print_flag &&  script_started){  // to add this function to script 

	    XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		XAPP_SCRIPTGEN_PrintScenario ("/* T0+%dsec--Start Live Pause */",delay+time_correction);
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_RB_LivePause (); \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_RB_IsActive (_out_ XBOOL *is_main,_out_ XBOOL * is_rb_on)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{
	
	if (print_flag &&  script_started){  // to add this function to script 

		/*@@TODO: we don't need those prints...
		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		
		XAPP_PrintVariable("XBOOL","is_rb_on");
	
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_RB_IsActive (&is_rb_on); \n");
		fprintf(ScriptFiles[handle2],  "\n");*/

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_RB_StopReviewBuffer (_out_ XBOOL *is_main)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{
	
	if (print_flag &&  script_started){  // to add this function to script 

		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		

		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_RB_StopReviewBuffer (); \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

XSTATUS XAPP_SCRIPTGEN_XAPP_RB_StopPlay (_out_ XBOOL *is_main) 
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{

if (print_flag &&  script_started){  // to add this function to script 

		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		

		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_RB_StopPlay (); \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;



}

/*===========================================================================*/
XSTATUS	XAPP_SCRIPTGEN_XAPP_CTLG_DeleteItem (_out_ XBOOL *is_main, _in_ XPROGHANDLE prog_handle )
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{
    int index;	

	if (print_flag &&  script_started){  // to add this function to script 

		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		
		status = XAPP_GetIndexOfHandle(PROG_HANDLE, prog_handle,  "XAPP_SCRIPTGEN_XAPP_CTLG_DeleteItem", &index);
		if (status !=  X_OK){
			//XAPP_Debug(X_ERROR, "XAPP_SCRIPTGEN_XAPP_CTLG_DeleteItem: XAPP_GetIndexOfHandle returned an error!!") ;
			//XAPP_Debug(X_ERROR, "Script generation was stopped!") ;
			fprintf(ScriptFiles[handle2],"\n!!!!!! NOTE !!!!!!\n");
			fprintf(ScriptFiles[handle2],"XAPP_SCRIPTGEN_XAPP_CTLG_DeleteItem: XAPP_GetIndexOfHandle returned an error (%d). \n", status);
			fprintf(ScriptFiles[handle2],"Script generation was stopped!\n");
			fprintf(ScriptFiles[handle2],"!!!!!! NOTE !!!!!!\n\n");
			print_verification = XFALSE;
//	 		status = XAPP_StopScript();
			return XSTATUS_ERROR;
		}
	
		XAPP_SCRIPTGEN_PrintScenario ("/* T0+%dsec--Delete from catalog event[%d] */",delay+time_correction, index);
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_CTLG_DeleteItem  (progs_handles.progs[%d]); \n", index);
		fprintf(ScriptFiles[handle2],  "\n");

		progs_handles.progs[index]= XPROGHANDLE_ILLEGAL;  

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

/*===========================================================================*/
XSTATUS	XAPP_SCRIPTGEN_XAPP_CTLG_DeleteAll (_out_ XBOOL *is_main)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{
		
	if (print_flag &&  script_started){  // to add this function to script 

		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		XAPP_SCRIPTGEN_PrintScenario ("/* T0+%dsec--Delete all events from catalog */",delay+time_correction);	
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_CTLG_DeleteAll  (); \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_CTLG_SetFilterSort (_out_ XBOOL *is_main,_in_ XFILTER_FUNC_TYPE  filter_type,
												  _in_ XSORT_FUNC_TYPE  sort_type)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{

	if (print_flag &&  script_started){  // to add this function to script 


	/*  We don't need it meantime
//@@TODO add XFILTER_FUNC_TYPE and XSORT_FUNC_TYPE to function XAPP_ValueToDefine!//AG@NDS: need to add translation of the enums

	 XAPP_PrintVariable("XFILTER_FUNC_TYPE","filter_type");
	XAPP_PrintVariable("XSORT_FUNC_TYPE","sort_type");	 

	fprintf(ScriptFiles[handle2],"filter_type = %d;  // in  \n", filter_type);
	fprintf(ScriptFiles[handle2],"sort_type = %d;  // in  \n", sort_type);

	fprintf(ScriptFiles[handle2],  "status = XAPP_CTLG_SetFilterSort  (filter_type,sort_type); \n");

	fprintf(ScriptFiles[handle2],  "\n");   */

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_CTLG_StopRecording (_out_ XBOOL *is_main, _in_ XPROGHANDLE prog_handle)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{	    
	int index;

	if (print_flag &&  script_started){  // to add this function to script 

		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		
		status = XAPP_GetIndexOfHandle(PROG_HANDLE, prog_handle,  "XAPP_SCRIPTGEN_XAPP_CTLG_StopRecording", &index);
		if (status !=  X_OK){
			//XAPP_Debug(X_ERROR, "XAPP_SCRIPTGEN_XAPP_CTLG_StopRecording: XAPP_GetIndexOfHandle returned an error!!") ;
			//XAPP_Debug(X_ERROR, "Script generation was stopped!") ;
			fprintf(ScriptFiles[handle2],"\n!!!!!! NOTE !!!!!!\n");
			fprintf(ScriptFiles[handle2],"XAPP_SCRIPTGEN_XAPP_CTLG_StopRecording: XAPP_GetIndexOfHandle returned an error (%d). \n", status);
			fprintf(ScriptFiles[handle2],"Script generation was stopped!\n");
			fprintf(ScriptFiles[handle2],"!!!!!! NOTE !!!!!!\n\n");
			print_verification = XFALSE;
//	 		status = XAPP_StopScript();
		}
	
		XAPP_SCRIPTGEN_PrintScenario ("/* T0+%dsec--Stop recording of event[%d] */",delay+time_correction, index);
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_CTLG_StopRecording  (progs_handles.progs[%d]); \n", index);
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_CTLG_ResumeRecording (_out_ XBOOL *is_main, _in_ XPROGHANDLE prog_handle)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{
	
	int index;

	if (print_flag &&  script_started){  // to add this function to script 

		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
			
		status = XAPP_GetIndexOfHandle(PROG_HANDLE, prog_handle,  "XAPP_SCRIPTGEN_XAPP_CTLG_ResumeRecording", &index);
		if (status !=  X_OK){
			//XAPP_Debug(X_ERROR, "XAPP_SCRIPTGEN_XAPP_CTLG_ResumeRecording: XAPP_GetIndexOfHandle returned an error!!") ;
			//XAPP_Debug(X_ERROR, "Script generation was stopped!") ;
			fprintf(ScriptFiles[handle2],"\n!!!!!! NOTE !!!!!!\n");
			fprintf(ScriptFiles[handle2],"XAPP_SCRIPTGEN_XAPP_CTLG_ResumeRecording: XAPP_GetIndexOfHandle returned an error (%d). \n", status);
			fprintf(ScriptFiles[handle2],"Script generation was stopped!\n");
			fprintf(ScriptFiles[handle2],"!!!!!! NOTE !!!!!!\n\n");
			print_verification = XFALSE;
//	 		status = XAPP_StopScript();
			return XSTATUS_ERROR;
		}

		XAPP_SCRIPTGEN_PrintScenario ("/* T0+%dsec--Resume recording of event[%d] */",delay+time_correction, index);
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_CTLG_ResumeRecording  (progs_handles.progs[%d]); \n", index);
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

/*===========================================================================*/
XSTATUS	XAPP_SCRIPTGEN_XAPP_CTLG_UpgradeReminder (_out_ XBOOL *is_main,_in_ XPROGHANDLE prog_handle ,
													_out_ XAPP_RCM_CLASH_TYPE * book_type)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{

	int index;

	if (print_flag &&  script_started){  // to add this function to script 

		 XAPP_PrintVariable("XAPP_RCM_CLASH_TYPE","book_type");

		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		
		status = XAPP_GetIndexOfHandle(PROG_HANDLE, prog_handle,  "XAPP_SCRIPTGEN_XAPP_CTLG_UpgradeReminder ", &index);
		if (status !=  X_OK){
			//XAPP_Debug(X_ERROR, "XAPP_SCRIPTGEN_XAPP_CTLG_UpgradeReminder: XAPP_GetIndexOfHandle returned an error!!") ;
			//XAPP_Debug(X_ERROR, "Script generation was stopped!") ;
			fprintf(ScriptFiles[handle2],"\n!!!!!! NOTE !!!!!!\n");
			fprintf(ScriptFiles[handle2],"XAPP_SCRIPTGEN_XAPP_CTLG_UpgradeReminder: XAPP_GetIndexOfHandle returned an error (%d). \n", status);
			fprintf(ScriptFiles[handle2],"Script generation was stopped!\n");
			fprintf(ScriptFiles[handle2],"!!!!!! NOTE !!!!!!\n\n");
			print_verification = XFALSE;
//	 		status = XAPP_StopScript();
			return XSTATUS_ERROR;
		}
	
		XAPP_SCRIPTGEN_PrintScenario ("/* T0+%dsec--Upgrade/Downgrade reminder of event[%d] */",delay+time_correction, index);
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_CTLG_UpgradeReminder  (progs_handles.progs[%d], &book_type); \n", index);
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_CTLG_RollbackUpgrade (_out_ XBOOL *is_main, _in_ XPROGHANDLE prog_handle ,
									_in_ XAPP_RCM_CLASH_TYPE  book_type )
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{
	
	int index;
	
	if (print_flag &&  script_started){  // to add this function to script 

		 XAPP_PrintVariable("XPROGHANDLE ","prog_handle");
		 XAPP_PrintVariable("XAPP_RCM_CLASH_TYPE","book_type");

		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
			
		XAPP_ValueToDefine(XAPP_RCM_CLASH,book_type, definition_string) ; 

		fprintf(ScriptFiles[handle2],"\tprog_handle = %d;   \n", prog_handle);
		fprintf(ScriptFiles[handle2],"\tbook_type = %d;   \n" ,book_type);

		status = XAPP_GetIndexOfHandle(PROG_HANDLE, prog_handle,  "XAPP_SCRIPTGEN_XAPP_CTLG_RollbackUpgrade ", &index);
		if (status !=  X_OK){
			//XAPP_Debug(X_ERROR, "XAPP_SCRIPTGEN_XAPP_CTLG_RollbackUpgrade: XAPP_GetIndexOfHandle returned an error!!") ;
			//XAPP_Debug(X_ERROR, "Script generation was stopped!") ;
			fprintf(ScriptFiles[handle2],"\n!!!!!! NOTE !!!!!!\n");
			fprintf(ScriptFiles[handle2],"XAPP_SCRIPTGEN_XAPP_CTLG_RollbackUpgrade: XAPP_GetIndexOfHandle returned an error (%d). \n", status);
			fprintf(ScriptFiles[handle2],"Script generation was stopped!\n");
			fprintf(ScriptFiles[handle2],"!!!!!! NOTE !!!!!!\n\n");
			print_verification = XFALSE;
//	 		status = XAPP_StopScript();
			return XSTATUS_ERROR;
		}
	
		fprintf(ScriptFiles[handle2],  "\tif (book_type != %s) {}", definition_string);
		fprintf(ScriptFiles[handle2],  "\t//exit "); //@@TODO: handle prints - value, and check why exit??

		XAPP_SCRIPTGEN_PrintScenario ("/* T0+%dsec--Rollback Upgrade of event[%d] */",delay+time_correction, index);
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_CTLG_RollbackUpgrade  (progs_handles.progs[%d], book_type); \n", index);
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_CTLG_GetPropNumber (_out_ XBOOL *is_main, _in_ XPROGHANDLE		prog_handle,
								  _in_ XCATALOG_PROP	prop,
								  _out_ XULONG       *num_val)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{

	//int index;
	
	if (print_flag &&  script_started){  // to add this function to script 

/*  We don't need it meantime

      JU@NDS if you open it please rechange fprintf to  XAPP_PrintVariable();!!!!!!!!!!!!!
      
	fprintf(ScriptFiles[handle1],"XPROGHANDLE  prog_handle = %d;  // in  \n", prog_handle);
	fprintf(ScriptFiles[handle1],"XCATALOG_PROP  prop = %d;  // in  \n", prop);
	fprintf(ScriptFiles[handle1],"XULONG  *num_val;  // out  \n");
	
	fprintf(ScriptFiles[handle1],  "\n");
	fprintf(ScriptFiles[handle1],  "\n");

	status = XAPP_GetIndexOfHandle(PROG_HANDLE, prog_handle,  "XAPP_SCRIPTGEN_XAPP_CTLG_GetPropNumber ", &index);
	
	if (status !=  X_OK){
			XAPP_Debug(X_ERROR, "XAPP_SCRIPTGEN_XAPP_CTLG_GetPropNumber: XAPP_GetIndexOfHandle returned an error!!") ;
			XAPP_Debug(X_ERROR, "Script generation was stopped!") ;
			fprintf(ScriptFiles[handle2],"\n!!!!!! NOTE !!!!!!\n");
			fprintf(ScriptFiles[handle2],"XAPP_SCRIPTGEN_XAPP_CTLG_GetPropNumber: XAPP_GetIndexOfHandle returned an error (%d). \n", status);
			fprintf(ScriptFiles[handle2],"Script generation was stopped!\n");
			fprintf(ScriptFiles[handle2],"!!!!!! NOTE !!!!!!\n\n");
			print_verification = XFALSE;
	 		status = XAPP_StopScript();
	}
	
	fprintf(ScriptFiles[handle2],  "status = XAPP_CTLG_GetPropNumber  (progs_handles.progs[%d] , prop, num_val); \n", index);

	fprintf(ScriptFiles[handle2],  "\n"); */

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

//*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_CTLG_GetPropNumberUCHAR (_out_ XBOOL *is_main,_in_ XPROGHANDLE		prog_handle,
								  _in_ XCATALOG_PROP	prop,
								  _out_ XUCHAR       * num_val)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{

	//	int index;
	
	if (print_flag &&  script_started){  // to add this function to script 

/*  We don't need it meantime @@TODO: to remove the code of Get functions??
 

   JU@NDS if you open it please rechange fprintf to  XAPP_PrintVariable();!!!!!!!!!!!!!
   
	//AG@NDS: think how to translate the long enum XCATALOG_PROP. defined in XTVSER\inc\x37_prop.h
	fprintf(ScriptFiles[handle1],"XCATALOG_PROP  prop = %d;  // in  \n", prop);
	fprintf(ScriptFiles[handle1],"XUCHAR  *num_val;  // out  \n");
	
	fprintf(ScriptFiles[handle1],  "\n");
	fprintf(ScriptFiles[handle1],  "\n");

	status = XAPP_GetIndexOfHandle(PROG_HANDLE, prog_handle,  "XAPP_SCRIPTGEN_XAPP_CTLG_GetPropNumberUCHAR ", &index);
	
	if (status !=  X_OK){
			XAPP_Debug(X_ERROR, "XAPP_SCRIPTGEN_XAPP_CTLG_GetPropNumberUCHAR: XAPP_GetIndexOfHandle returned an error!!") ;
			XAPP_Debug(X_ERROR, "Script generation was stopped!") ;
			fprintf(ScriptFiles[handle2],"\n!!!!!! NOTE !!!!!!\n");
			fprintf(ScriptFiles[handle2],"XAPP_SCRIPTGEN_XAPP_CTLG_GetPropNumberUCHAR: XAPP_GetIndexOfHandle returned an error (%d). \n", status);
			fprintf(ScriptFiles[handle2],"Script generation was stopped!\n");
			fprintf(ScriptFiles[handle2],"!!!!!! NOTE !!!!!!\n\n");
			print_verification = XFALSE;
	 		status = XAPP_StopScript();
        }
	
	fprintf(ScriptFiles[handle2],  "status = XAPP_CTLG_GetPropNumberUCHAR  (progs_handles.progs[%d] , prop, num_val); \n", index);

	fprintf(ScriptFiles[handle2],  "\n");   */

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

//*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_CTLG_GetPropNumberUSHORT (_out_ XBOOL *is_main,_in_ XPROGHANDLE		prog_handle,
								  _in_ XCATALOG_PROP	prop,
								  _out_ XUSHORT       * num_val)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{

	//	int index;
	
	if (print_flag &&  script_started){  // to add this function to script 

/*  We don't need it meantime

  JU@NDS if you open it please rechange fprintf to  XAPP_PrintVariable();!!!!!!!!!!!!!
  
	//AG@NDS: think how to translate the long enum XCATALOG_PROP. defined in XTVSER\inc\x37_prop.h
	fprintf(ScriptFiles[handle1],"XCATALOG_PROP  prop = %d;  // in  \n", prop);
	fprintf(ScriptFiles[handle1],"XUSHORT  *num_val;  // out  \n");
	
	fprintf(ScriptFiles[handle1],  "\n");
	fprintf(ScriptFiles[handle1],  "\n");

	status = XAPP_GetIndexOfHandle(PROG_HANDLE, prog_handle,  "XAPP_SCRIPTGEN_XAPP_CTLG_GetPropNumberUSHORT ", &index);
	
	if (status !=  X_OK){
			XAPP_Debug(X_ERROR, "XAPP_SCRIPTGEN_XAPP_CTLG_GetPropNumberUSHORT: XAPP_GetIndexOfHandle returned an error!!") ;
			XAPP_Debug(X_ERROR, "Script generation was stopped!") ;
			fprintf(ScriptFiles[handle2],"\n!!!!!! NOTE !!!!!!\n");
			fprintf(ScriptFiles[handle2],"XAPP_SCRIPTGEN_XAPP_CTLG_GetPropNumberUSHORT: XAPP_GetIndexOfHandle returned an error (%d). \n", status);
			fprintf(ScriptFiles[handle2],"Script generation was stopped!\n");
			fprintf(ScriptFiles[handle2],"!!!!!! NOTE !!!!!!\n\n");
			print_verification = XFALSE;
	 		status = XAPP_StopScript();
       }
	
	fprintf(ScriptFiles[handle2],  "status = XAPP_CTLG_GetPropNumberUSHORT  (progs_handles.progs[%d] , prop, num_val); \n", index);


	fprintf(ScriptFiles[handle2],  "\n");  */

		*is_main = XTRUE;  
	
		XAPP_UpdatePrintFlag (*is_main); 
		}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

//*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_CTLG_SetPropNumber (_out_ XBOOL *is_main,_in_ XPROGHANDLE		prog_handle,
								  _in_ XCATALOG_PROP	prop,
								  _in_ XULONG        num_val)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{

	int index;
	char prop_name [100]="None";
	
	if (print_flag &&  script_started){  // to add this function to script 

		  XAPP_PrintVariable("XCATALOG_PROP","prop");
		   XAPP_PrintVariable("XULONG","num_val");

		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		
		GET_TYPE2STR_Xprop(prop_name ,prop);

		fprintf(ScriptFiles[handle2],"\tprop = %d;   \n", prop);
		fprintf(ScriptFiles[handle2],"\tnum_val= %d;    \n",num_val);

		status = XAPP_GetIndexOfHandle(PROG_HANDLE, prog_handle,  "XAPP_SCRIPTGEN_XAPP_CTLG_SetPropNumber ", &index);
		if (status !=  X_OK){
			//XAPP_Debug(X_ERROR, "XAPP_SCRIPTGEN_XAPP_CTLG_SetPropNumber: XAPP_GetIndexOfHandle returned an error!!") ;
			//XAPP_Debug(X_ERROR, "Script generation was stopped!") ;
			fprintf(ScriptFiles[handle2],"\n!!!!!! NOTE !!!!!!\n");
			fprintf(ScriptFiles[handle2],"XAPP_SCRIPTGEN_XAPP_CTLG_SetPropNumber: XAPP_GetIndexOfHandle returned an error (%d). \n", status);
			fprintf(ScriptFiles[handle2],"Script generation was stopped!\n");
			fprintf(ScriptFiles[handle2],"!!!!!! NOTE !!!!!!\n\n");
			print_verification = XFALSE;
//	 		status = XAPP_StopScript();
			return XSTATUS_ERROR;
		}
	
		XAPP_SCRIPTGEN_PrintScenario ("/* T0+%dsec--Set property [%d=%s] of event [%d] to value [%d] */",delay+time_correction, prop, prop_name, index, num_val);	
	
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_CTLG_SetPropNumber  (progs_handles.progs[%d] , prop, num_val); \n", index);
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main functiontherefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

//*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_CTLG_GetPropString (_out_ XBOOL *is_main,_in_ XPROGHANDLE		prog_handle,
								  _in_ XCATALOG_PROP	prop,
								  _out_ XUCHAR       *string_val)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{

		//	int index;
	
	if (print_flag &&  script_started){  // to add this function to script 
/*  We don't need it meantime


  JU@NDS if you open it please rechange fprintf to  XAPP_PrintVariable();!!!!!!!!!!!!!
  
	//AG@NDS: think how to translate the long enum XCATALOG_PROP. defined in XTVSER\inc\x37_prop.h
	fprintf(ScriptFiles[handle1],"XCATALOG_PROP  prop = %d;  // in  \n", prop);
 JU@NDS should be updated as XUCHAR string_val[MAX......] see XAPP_CTLG_SetPropString!!!!!!!!!!!!!!!!
	fprintf(ScriptFiles[handle1],"XUCHAR *string_val;   // out  \n");
	
	fprintf(ScriptFiles[handle1],  "\n");
	fprintf(ScriptFiles[handle1],  "\n");

	status = XAPP_GetIndexOfHandle(PROG_HANDLE, prog_handle,  "XAPP_SCRIPTGEN_XAPP_CTLG_GetPropString ", &index);
	
	if (status !=  X_OK){
			XAPP_Debug(X_ERROR, "XAPP_SCRIPTGEN_XAPP_CTLG_GetPropString: XAPP_GetIndexOfHandle returned an error!!") ;
			XAPP_Debug(X_ERROR, "Script generation was stopped!") ;
			fprintf(ScriptFiles[handle2],"\n!!!!!! NOTE !!!!!!\n");
			fprintf(ScriptFiles[handle2],"XAPP_SCRIPTGEN_XAPP_CTLG_GetPropString: XAPP_GetIndexOfHandle returned an error (%d). \n", status);
			fprintf(ScriptFiles[handle2],"Script generation was stopped!\n");
			fprintf(ScriptFiles[handle2],"!!!!!! NOTE !!!!!!\n\n");
			print_verification = XFALSE;
	 		status = XAPP_StopScript();
       }
	
	fprintf(ScriptFiles[handle2],  "status = XAPP_CTLG_GetPropString  (progs_handles.progs[%d] , prop, string_val); \n", index);

	fprintf(ScriptFiles[handle2],  "\n");  */

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

//*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_CTLG_SetPropString (_out_ XBOOL *is_main,_in_ XPROGHANDLE		prog_handle,
								  _in_ XCATALOG_PROP	prop,
								  _in_ XUCHAR       *string_val)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{

	int index;
	char prop_name [100]="None";
	
	if (print_flag &&  script_started){  // to add this function to script 

		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		
		  XAPP_PrintVariable("XCATALOG_PROP","prop");
		   XAPP_PrintVariable("XUCHAR","string_val[XAPP_MAX_STRING_PROP]");

		GET_TYPE2STR_Xprop(prop_name ,prop);

		fprintf(ScriptFiles[handle2],"\tprop = %d;   \n", prop);
		fprintf(ScriptFiles[handle2],"\tstrcpy_s(string_val, XAPP_MAX_STRING_PROP, \"%s\");  \n",string_val);
	
		status = XAPP_GetIndexOfHandle(PROG_HANDLE, prog_handle,  "XAPP_SCRIPTGEN_XAPP_CTLG_SetPropString", &index);
		if (status !=  X_OK){
			//XAPP_Debug(X_ERROR, "XAPP_SCRIPTGEN_XAPP_CTLG_SetPropString: XAPP_GetIndexOfHandle returned an error!!") ;
			//XAPP_Debug(X_ERROR, "Script generation was stopped!") ;
			fprintf(ScriptFiles[handle2],"\n!!!!!! NOTE !!!!!!\n");
			fprintf(ScriptFiles[handle2],"XAPP_SCRIPTGEN_XAPP_CTLG_SetPropString: XAPP_GetIndexOfHandle returned an error (%d). \n", status);
			fprintf(ScriptFiles[handle2],"Script generation was stopped!\n");
			fprintf(ScriptFiles[handle2],"!!!!!! NOTE !!!!!!\n\n");
			print_verification = XFALSE;
//	 		status = XAPP_StopScript();
			return XSTATUS_ERROR;
		}
	
		XAPP_SCRIPTGEN_PrintScenario ("/* T0+%dsec--Set property [%d=%s] of event [%d] to value [%s] */",delay+time_correction, prop, prop_name, index, string_val);	
	
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_CTLG_SetPropString  (progs_handles.progs[%d] , prop, string_val); \n", index);
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

//*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_CTLG_GetPropBool (_out_ XBOOL *is_main,_in_ XPROGHANDLE		prog_handle,
								  _in_ XCATALOG_PROP	prop,
								   _out_ XBOOL       *bool_val)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{

//	int index;
	
	if (print_flag &&  script_started){  // to add this function to script 

		/*  We don't need it meantime
		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		
		  JU@NDS if you open it please rechange fprintf to  XAPP_PrintVariable();!!!!!!!!!!!!!
		  
		fprintf(ScriptFiles[handle1],"\tXCATALOG_PROP  prop;  // in  \n");
		fprintf(ScriptFiles[handle1],"\tXBOOL *bool_val;   // out  \n");
		fprintf(ScriptFiles[handle1],  "\n");

		fprintf(ScriptFiles[handle2],"\tprop = %d;   \n", prop);
	
		status = XAPP_GetIndexOfHandle(PROG_HANDLE, prog_handle,  "XAPP_SCRIPTGEN_XAPP_CTLG_GetPropBool", &index);
		if (status !=  X_OK){
			XAPP_Debug(X_ERROR, "XAPP_SCRIPTGEN_XAPP_CTLG_GetPropBool: XAPP_GetIndexOfHandle returned an error!!") ;
			XAPP_Debug(X_ERROR, "Script generation was stopped!") ;
			fprintf(ScriptFiles[handle2],"\n!!!!!! NOTE !!!!!!\n");
			fprintf(ScriptFiles[handle2],"XAPP_SCRIPTGEN_XAPP_CTLG_GetPropBool: XAPP_GetIndexOfHandle returned an error (%d). \n", status);
			fprintf(ScriptFiles[handle2],"Script generation was stopped!\n");
			fprintf(ScriptFiles[handle2],"!!!!!! NOTE !!!!!!\n\n");
			print_verification = XFALSE;
	 		status = XAPP_StopScript();
			return XSTATUS_ERROR;
		}
	
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_CTLG_GetPropBool  (progs_handles.progs[%d] , prop, bool_val); \n", index);
		fprintf(ScriptFiles[handle2],  "\n");
*/
		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_CTLG_SetPropBool (_out_ XBOOL *is_main,_in_ XPROGHANDLE		prog_handle,
								  _in_ XCATALOG_PROP	prop,
								   _in_ XBOOL       bool_val)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{

	int index;
	char prop_name [100]="None";
	
	if (print_flag &&  script_started){  // to add this function to script 

		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		
		
		  XAPP_PrintVariable("XCATALOG_PROP","prop");
		   XAPP_PrintVariable("XBOOL","bool_val");

		XAPP_ValueToDefine(XBOOL_TYPE,bool_val, definition_string) ; 

		GET_TYPE2STR_Xprop(prop_name ,prop);

		fprintf(ScriptFiles[handle2],"\tprop = %d;    \n", prop);
		fprintf(ScriptFiles[handle2],"\tbool_val=%s;   \n",definition_string);
	
		status = XAPP_GetIndexOfHandle(PROG_HANDLE, prog_handle,  "XAPP_SCRIPTGEN_XAPP_CTLG_SetPropBool", &index);
		if (status !=  X_OK){
			//XAPP_Debug(X_ERROR, "XAPP_SCRIPTGEN_XAPP_CTLG_SetPropBool: XAPP_GetIndexOfHandle returned an error!!") ;
			//XAPP_Debug(X_ERROR, "Script generation was stopped!") ;
			fprintf(ScriptFiles[handle2],"\n!!!!!! NOTE !!!!!!\n");
			fprintf(ScriptFiles[handle2],"XAPP_SCRIPTGEN_XAPP_CTLG_SetPropBool: XAPP_GetIndexOfHandle returned an error (%d). \n", status);
			fprintf(ScriptFiles[handle2],"Script generation was stopped!\n");
			fprintf(ScriptFiles[handle2],"!!!!!! NOTE !!!!!!\n\n");
			print_verification = XFALSE;
//	 		status = XAPP_StopScript();
			return XSTATUS_ERROR;
		}
	
		XAPP_SCRIPTGEN_PrintScenario ("/* T0+%dsec--Set property [%d=%s] of event [%d] to value [%s] */",delay+time_correction, prop, prop_name, index, definition_string);	
	
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_CTLG_SetPropBool  (progs_handles.progs[%d] , prop, bool_val); \n", index);
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_CTLG_SetPropData (_out_ XBOOL *is_main,_in_ XPROGHANDLE		prog_handle,
								  _in_ XCATALOG_PROP	prop,
								   _in_out_ XCDATA   * data_val)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{

	int index;
	char prop_name [100]="None";
	   
	if (print_flag &&  script_started){  // to add this function to script 

		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		

		  XAPP_PrintVariable("XCATALOG_PROP","prop");
		   XAPP_PrintVariable("XCDATA","*data_val");

		GET_TYPE2STR_Xprop(prop_name ,prop);

		fprintf(ScriptFiles[handle2],"\tprop = %d;    \n", prop);
		fprintf(ScriptFiles[handle2],"\tdata_val->data=%d;   \n",data_val->data);
		fprintf(ScriptFiles[handle2],"\tdata_val->length=%d;   \n",data_val->length);
		
		status = XAPP_GetIndexOfHandle(PROG_HANDLE, prog_handle,  "XAPP_SCRIPTGEN_XAPP_CTLG_SetPropData", &index);
		if (status !=  X_OK){
			//XAPP_Debug(X_ERROR, "XAPP_SCRIPTGEN_XAPP_CTLG_SetPropData: XAPP_GetIndexOfHandle returned an error!!") ;
			//XAPP_Debug(X_ERROR, "Script generation was stopped!") ;
			fprintf(ScriptFiles[handle2],"\n!!!!!! NOTE !!!!!!\n");
			fprintf(ScriptFiles[handle2],"XAPP_SCRIPTGEN_XAPP_CTLG_SetPropData: XAPP_GetIndexOfHandle returned an error (%d). \n", status);
			fprintf(ScriptFiles[handle2],"Script generation was stopped!\n");
			fprintf(ScriptFiles[handle2],"!!!!!! NOTE !!!!!!\n\n");
			print_verification = XFALSE;
//	 		status = XAPP_StopScript();
			return XSTATUS_ERROR;
		}
	
		XAPP_SCRIPTGEN_PrintScenario ("/* T0+%dsec--Set property [%d=%s] of event [%d] */",delay+time_correction, prop, prop_name, index);	
	
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_CTLG_SetPropData  (progs_handles.progs[%d] , prop, data_val); \n", index);
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_CTLG_GetPropertyInfo (_out_ XBOOL *is_main,_in_ XCATALOG_PROP	prop ,
								    _out_ XUSHORT    *	num_items ,    
									_out_ XPROP_TYPE *	type )
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{

	if (print_flag &&  script_started){  // to add this function to script 


		/*  We don't need it meantime */
	/*	XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		
		 XAPP_PrintVariable("XCATALOG_PROP","prop");
		  XAPP_PrintVariable("XUSHORT","num_items");
		   XAPP_PrintVariable("XPROP_TYPE","type");
	
		//@@TODO:  translate the long enum XCATALOG_PROP. defined in XTVSER\inc\x37_prop.h
		fprintf(ScriptFiles[handle2],"\tprop = %d;   \n", prop);
		
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_CTLG_GetPropertyInfo (prop, &num_items, &type); \n");
		fprintf(ScriptFiles[handle2],  "\n"); */

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_PUSH_SignupOpen  (_out_ XBOOL *is_main, _in_  XUCHAR * app_name )
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{
		
	if (print_flag &&  script_started){  // to add this function to script 

		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
			
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_PUSH_SignupOpen ((XUCHAR*)\"%s\"); \n", app_name);
		fprintf(ScriptFiles[handle2],  "\t// to change ' '  \n"); //@@TODO: what to change??
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_PVR_GetXconnInfo (_out_ XBOOL *is_main,_in_ XCONNECTION xconn ,
								 _out_ XPVR_XCON_INFO * info )
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{

		
	if (print_flag &&  script_started){  // to add this function to script 

	 /*@@TODO: : we don't need those prints in the meantime...
  JU@NDS if you open it please rechange fprintf to  XAPP_PrintVariable();!!!!!!!!!!!!!
	fprintf(ScriptFiles[handle1],"XCONNECTION xconn;   // in  \n");
	fprintf(ScriptFiles[handle1],"XPVR_XCON_INFO * info;   // out  \n");
	fprintf(ScriptFiles[handle1],  "\n");

	fprintf(ScriptFiles[handle2],"xconn=%d;   // in  \n",xconn);
	fprintf(ScriptFiles[handle2],  "\n");
	fprintf(ScriptFiles[handle2],  "status = XAPP_PVR_GetXconnInfo (xconn,info); \n");
	fprintf(ScriptFiles[handle2],  "\n");*/

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_PVR_StopLiveOnDestination(_out_ XBOOL *is_main )
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{

		
	if (print_flag &&  script_started){  // to add this function to script 

		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_PVR_StopLiveOnDestination (); \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}
#if !defined(PROJECT_WITHOUT_XPUSH)
/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_PUSH_RegisterPVOD (_out_ XBOOL *is_main, _in_  XPUSH_XSIGNUP_INFO	 * signup_info ,
								   _out_ XSIGNUP_HANDLE      * signup_handle  )
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{

		
	if (print_flag &&  script_started){  // to add this function to script 

 		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		
		 XAPP_PrintVariable("XPUSH_XSIGNUP_INFO","*signup_info");
		  XAPP_PrintVariable("XSIGNUP_HANDLE","*signup_handle");

		fprintf(ScriptFiles[handle2],"\tsignup_info->crid.buf=%s;    \n",signup_info->crid.buf);
		fprintf(ScriptFiles[handle2],"\tsignup_info->priority=%d;     \n",signup_info->priority);

		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_PUSH_RegisterPVOD (signup_info, signup_handle); \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_PUSH_UnRegisterPVOD (_out_ XBOOL *is_main, _in_ XPUSH_CRID crid )
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{

	if (print_flag &&  script_started){  // to add this function to script 

		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		
		XAPP_PrintVariable("XPUSH_CRID","crid");
	
		fprintf(ScriptFiles[handle2],"\tcrid.buf=%s;    \n",crid.buf);
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_PUSH_UnRegisterPVOD (crid); \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}
#endif
/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_SETUP_SetFavoriteAudioLanguage (_out_ XBOOL *is_main, _in_out_ XDATA * langs)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{
	if (print_flag &&  script_started){  // to add this function to script 

		XAPP_PrintVariable("XDATA","*langs");
	
		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		
		fprintf(ScriptFiles[handle2],"\tlangs->data=%s;   \n",langs->data);
		fprintf(ScriptFiles[handle2],"\tlangs->length=%d;   \n",langs->length);
		XAPP_SCRIPTGEN_PrintScenario ("/* T0+%dsec--FavoriteAudioLanguag=[%s]*/",delay+time_correction, langs->data);
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_SETUP_SetFavoriteAudioLanguage (langs); \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}

	return X_OK;
}

/*===========================================================================*/
XSTATUS	XAPP_SCRIPTGEN_XAPP_SETUP_GetFavoriteAudioLanguage (_out_ XBOOL *is_main, _in_out_ XDATA * langs)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{

	if (print_flag &&  script_started){  // to add this function to script 
/*  We don't need it meantime

  JU@NDS if you open it please rechange fprintf to  XAPP_PrintVariable();!!!!!!!!!!!!!
		fprintf(ScriptFiles[handle1],"XDATA * langs;  // in_out  \n");
		fprintf(ScriptFiles[handle1],  "\n");
	
		fprintf(ScriptFiles[handle2],"langs->data=%s;   \n",langs->data);
		fprintf(ScriptFiles[handle2],"langs->length=%d;   \n",langs->length);
	
		fprintf(ScriptFiles[handle2],  "status = XAPP_SETUP_GetFavoriteAudioLanguage (&langs); \n");
		fprintf(ScriptFiles[handle2],  "\n");  */

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}

	return X_OK;
}

/*===========================================================================*/
XSTATUS	XAPP_SCRIPTGEN_XAPP_SETUP_SetFavoriteSubtitleLanguage (_out_ XBOOL *is_main, _in_out_ XDATA * langs)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{

	if (print_flag &&  script_started){  // to add this function to script 

		XAPP_PrintVariable("XDATA","*langs");
	
		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		
		fprintf(ScriptFiles[handle2],"\tlangs->data=%s;   \n",langs->data);
		fprintf(ScriptFiles[handle2],"\tlangs->length=%d;   \n",langs->length);
			XAPP_SCRIPTGEN_PrintScenario ("/* T0+%dsec--FavoriteSubtitleLanguage=[%s]*/",delay+time_correction, langs->data);
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_SETUP_SetFavoriteSubtitleLanguage (langs); \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}

	return X_OK;
}

/*===========================================================================*/
XSTATUS	XAPP_SCRIPTGEN_XAPP_SETUP_GetFavoriteSubtitleLanguage  (_out_ XBOOL *is_main, _in_out_ XDATA * langs)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{

	if (print_flag &&  script_started){  // to add this function to script 

/*  We don't need it meantime
		XAPP_PrintVariable("XDATA","*langs");
	
		fprintf(ScriptFiles[handle2],"langs->data=%s;   \n",langs->data);
		fprintf(ScriptFiles[handle2],"langs->length=%d;   \n",langs->length);

		fprintf(ScriptFiles[handle2],  "status = XAPP_SETUP_GetFavoriteSubtitleLanguage (langs); \n");
		fprintf(ScriptFiles[handle2],  "\n"); */

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_SETUP_SetClosedCaptions (_out_ XBOOL *is_main, _in_ XBOOL on)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{

	if (print_flag &&  script_started){  // to add this function to script 

		XAPP_PrintVariable("XBOOL","on");

		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		
		XAPP_ValueToDefine(XBOOL_TYPE,on, definition_string) ; 
	
		fprintf(ScriptFiles[handle2],"\ton=%s;    \n",definition_string);

		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_SETUP_SetClosedCaptions  (on); \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_SETUP_GetClosedCaptions (_out_ XBOOL *is_main,  _out_ XBOOL * on ) 
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{	
	if (print_flag &&  script_started){  // to add this function to script 

/*  We don't need it meantime
		XAPP_PrintVariable("XBOOL","on");
	
		fprintf(ScriptFiles[handle2],  "status = XAPP_SETUP_GetClosedCaptions  (on); \n");
		fprintf(ScriptFiles[handle2],  "\n");   */

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_SETUP_SetShowRedundantSubtitle (_out_ XBOOL *is_main, _in_ XBOOL show) 
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{

	if (print_flag &&  script_started){  // to add this function to script 

		XAPP_PrintVariable("XBOOL","show");
	
		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		
		XAPP_ValueToDefine(XBOOL_TYPE,show, definition_string) ; 
   
		fprintf(ScriptFiles[handle2],"\tshow=%s;    \n",definition_string);
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_SETUP_SetShowRedundantSubtitle  (show); \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_SETUP_GetShowRedundantSubtitle (_out_ XBOOL *is_main, _out_ XBOOL * show) 
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{

	if (print_flag &&  script_started){  // to add this function to script  

/*  We don't need it meantime
		XAPP_PrintVariable("XBOOL","show");
	
		fprintf(ScriptFiles[handle2],  "status = XAPP_SETUP_GetShowRedundantSubtitle  (show); \n");
		fprintf(ScriptFiles[handle2],  "\n");   */

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_SETUP_SetTimeBeforeReminder (_out_ XBOOL *is_main, _in_ XDURATION duration) 
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{

	if (print_flag &&  script_started){  // to add this function to script 

		XAPP_PrintVariable("XDURATION","duration");
	
		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		
		fprintf(ScriptFiles[handle2],"\tduration=%d;    \n",duration);
		XAPP_SCRIPTGEN_PrintScenario ("/* T0+%dsec--Time_Before_Reminder=[%d]sec*/",delay+time_correction, duration/1000);
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_SETUP_SetTimeBeforeReminder  (duration); \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_SETUP_GetTimeBeforeReminder (_out_ XBOOL *is_main, _out_ XDURATION * duration ) 
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{	
	if (print_flag &&  script_started){  // to add this function to script 

/*  We don't need it meantime
		XAPP_PrintVariable("XDURATION","duration");
	
		fprintf(ScriptFiles[handle2],  "status = XAPP_SETUP_GetTimeBeforeReminder  (duration); \n");
		fprintf(ScriptFiles[handle2],  "\n");  */

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_SETUP_SetDiskSizeLimit (_out_ XBOOL *is_main, _in_ XDURATION duration ) 
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{

	if (print_flag &&  script_started){  // to add this function to script 

		XAPP_PrintVariable("XDURATION","duration");
	
		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		
		fprintf(ScriptFiles[handle2],"\tduration=%d;   \n",duration);

		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_SETUP_SetDiskSizeLimit  (duration); \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_SETUP_GetDiskSizeLimit (_out_ XBOOL *is_main, _out_ XDURATION * duration ) 
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{

	if (print_flag &&  script_started){  // to add this function to script 

/*  We don't need it meantime
		XAPP_PrintVariable("XDURATION","duration");
	
		fprintf(ScriptFiles[handle2],  "status = XAPP_SETUP_GetDiskSizeLimit  (duration); \n");
		fprintf(ScriptFiles[handle2],  "\n"); */

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	return X_OK;
}
	
/*===========================================================================*/
XSTATUS  XAPP_SCRIPTGEN_XAPP_SETUP_SetDefaultAverageBitrate (_out_ XBOOL *is_main, _in_ XULONG bitrate ) 
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{
	
	if (print_flag &&  script_started){  // to add this function to script 

		XAPP_PrintVariable("XULONG","bitrate");
	
		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		
		fprintf(ScriptFiles[handle2],"\tbitrate=%d;    \n",bitrate);
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_SETUP_SetDefaultAverageBitrate  (bitrate); \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

/*===========================================================================*/
XSTATUS  XAPP_SCRIPTGEN_XAPP_SETUP_GetDefaultAverageBitrate (_out_ XBOOL *is_main, _out_ XULONG * bitrate ) 
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{
	
	if (print_flag &&  script_started){  // to add this function to script 

/*  We don't need it meantime
		XAPP_PrintVariable("XULONG","bitrate");
	
		fprintf(ScriptFiles[handle2],  "status = XAPP_SETUP_GetDefaultAverageBitrate  (bitrate); \n");
		fprintf(ScriptFiles[handle2],  "\n");   */

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main functiontherefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

/*===========================================================================*/
XSTATUS  XAPP_SCRIPTGEN_XAPP_SETUP_SetAllowedLatency (_out_ XBOOL *is_main, _in_ XDURATION duration ) 
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{
	if (print_flag &&  script_started){  // to add this function to script 

		XAPP_PrintVariable("XDURATION","duration");
	
		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);

		fprintf(ScriptFiles[handle2],"\tduration=%d;  \n",duration);
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_SETUP_SetAllowedLatency  (duration); \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}

	return X_OK;
}

/*===========================================================================*/
XSTATUS  XAPP_SCRIPTGEN_XAPP_SETUP_GetAllowedLatency (_out_ XBOOL *is_main, _out_ XDURATION * duration ) 
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{	
	if (print_flag &&  script_started){  // to add this function to script 

/*  We don't need it meantime
		fXAPP_PrintVariable("XDURATION","duration");
	
		fprintf(ScriptFiles[handle2],  "status = XAPP_SETUP_GetAllowedLatency  (duration); \n");
		fprintf(ScriptFiles[handle2],  "\n");  */

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

/*===========================================================================*/
XSTATUS  XAPP_SCRIPTGEN_XAPP_SETUP_SetDeletionMode (_out_ XBOOL *is_main, _in_ XDEL_MODE mode )
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{

	if (print_flag &&  script_started){  // to add this function to script  

		XAPP_PrintVariable("XDEL_MODE","mode");

		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);

		XAPP_ValueToDefine(XDEL_MODE_TYPE,mode, definition_string) ; 
	
		fprintf(ScriptFiles[handle2],"\tmode=%s;    \n",definition_string);
XAPP_SCRIPTGEN_PrintScenario ("/* T0+%dsec--DeletionMode=[%s] */",delay+time_correction, definition_string);
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_SETUP_SetDeletionMode  (mode); \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}

	return X_OK;
}

/*===========================================================================*/
XSTATUS  XAPP_SCRIPTGEN_XAPP_SETUP_GetDeletionMode (_out_ XBOOL *is_main, _out_ XDEL_MODE * mode ) 
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{

	if (print_flag &&  script_started){  // to add this function to script  

/*
		XAPP_PrintVariable("XDEL_MODE","mode");
	
		fprintf(ScriptFiles[handle2],  "status = XAPP_SETUP_GetDeletionMode  (mode); \n");
		fprintf(ScriptFiles[handle2],  "\n");   */
	
		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}

	return X_OK;
}

/*===========================================================================*/
XSTATUS  XAPP_SCRIPTGEN_XAPP_SETUP_SetLedMode (_out_ XBOOL *is_main, _in_ XLED_MODE mode ) 
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{

	if (print_flag &&  script_started){  // to add this function to script  

		XAPP_PrintVariable("XDEL_MODE","mode");

		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		
		XAPP_ValueToDefine(XLED_MODE_TYPE,mode, definition_string) ; 

		fprintf(ScriptFiles[handle2],"\tmode=%s;    \n",definition_string);

		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_SETUP_SetLedMode  (mode); \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}

	return X_OK;
}

/*===========================================================================*/
XSTATUS  XAPP_SCRIPTGEN_XAPP_SETUP_GetLedMode (_out_ XBOOL *is_main, _out_ XLED_MODE * mode ) 
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{

	if (print_flag &&  script_started){  // to add this function to script  

/*
		XAPP_PrintVariable("XDEL_MODE","mode");
	
		fprintf(ScriptFiles[handle2],  "status = XAPP_SETUP_GetLedMode  (*mode); \n");
		fprintf(ScriptFiles[handle2],  "\n");  */

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}

	return X_OK;
}

/*===========================================================================*/
XSTATUS  XAPP_SCRIPTGEN_XAPP_SETUP_SetEndRecordGuardTime (_out_ XBOOL *is_main, _in_ XDURATION duration) 
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{	
	if (print_flag &&  script_started){  // to add this function to script 

		XAPP_PrintVariable("XDURATION","duration");
	
		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		
		fprintf(ScriptFiles[handle2],"\tduration=%d;  \n",duration);
		XAPP_SCRIPTGEN_PrintScenario ("/* T0+%dsec--EGT=[%d]min */",delay+time_correction, duration/60000);
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_SETUP_SetEndRecordGuardTime (duration); \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}

	return X_OK;
}

/*===========================================================================*/
XSTATUS  XAPP_SCRIPTGEN_XAPP_SETUP_GetEndRecordGuardTime (_out_ XBOOL *is_main, _out_ XDURATION * duration  )
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{
		
	if (print_flag &&  script_started){  // to add this function to script 

/*
		XAPP_PrintVariable("XDURATION","duration");
	
		fprintf(ScriptFiles[handle2],  "status = XAPP_SETUP_GetEndRecordGuardTime (duration); \n");
		fprintf(ScriptFiles[handle2],  "\n");  */

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

/*===========================================================================*/
XSTATUS  XAPP_SCRIPTGEN_XAPP_SETUP_SetStartRecordGuardTime (_out_ XBOOL *is_main, _in_ XDURATION duration ) 
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{
	
	if (print_flag &&  script_started){  // to add this function to script 

		XAPP_PrintVariable("XDURATION","duration");
	
		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		
		fprintf(ScriptFiles[handle2],"\tduration=%d;    \n",duration);
		XAPP_SCRIPTGEN_PrintScenario ("/* T0+%dsec--SGT=[%d]min */",delay+time_correction, duration/60000);
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_SETUP_SetStartRecordGuardTime (duration); \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_SETUP_GetStartRecordGuardTime (_out_ XBOOL *is_main, _out_ XDURATION * duration ) 
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{
	
	if (print_flag &&  script_started){  // to add this function to script 

/*  We don't need it meantime
		XAPP_PrintVariable("XDURATION","duration");
	
		fprintf(ScriptFiles[handle2],  "status = XAPP_SETUP_GetStartRecordGuardTime (duration); \n");
		fprintf(ScriptFiles[handle2],  "\n");  */

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

/*===========================================================================*/
XSTATUS  XAPP_SCRIPTGEN_XAPP_SETUP_SetGracePeriod (_out_ XBOOL *is_main, _in_ XDURATION duration ) 
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{
	
	if (print_flag &&  script_started){  // to add this function to script 
   
		XAPP_PrintVariable("XDURATION","duration");
	
		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		
		fprintf(ScriptFiles[handle2],"\tduration=%d;   \n",duration);
XAPP_SCRIPTGEN_PrintScenario ("/* T0+%dsec--GreacePeriod=[%d]sec */",delay+time_correction, duration/1000);
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_SETUP_SetGracePeriod (duration); \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

/*===========================================================================*/
XSTATUS  XAPP_SCRIPTGEN_XAPP_SETUP_GetGracePeriod (_out_ XBOOL *is_main, _out_ XDURATION * duration ) 
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{
	if (print_flag &&  script_started){  // to add this function to script 

/*  We don't need it meantime
		XAPP_PrintVariable("XDURATION","duration");
	
		fprintf(ScriptFiles[handle2],  "status = XAPP_SETUP_GetGracePeriod (duration); \n");
		fprintf(ScriptFiles[handle2],  "\n");  */

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_SETUP_SetReviewBufferDuration (_out_ XBOOL *is_main,  _in_ XDURATION duration )
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{

	if (print_flag &&  script_started){  // to add this function to script 

		XAPP_PrintVariable("XDURATION","duration");
		
		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		
		fprintf(ScriptFiles[handle2], "\tduration=%d;    \n", duration);
		XAPP_SCRIPTGEN_PrintScenario ("/* T0+%dsec--RBS=[%d]min */",delay+time_correction, duration/60000);
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_SETUP_SetReviewBufferDuration(duration); \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
		}

	else {   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK; 

}

/*===========================================================================*/
XSTATUS  XAPP_SCRIPTGEN_XAPP_SETUP_GetReviewBufferDuration (_out_ XBOOL *is_main, _out_ XDURATION * duration ) 
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{
	if (print_flag &&  script_started){  // to add this function to script 

/*  We don't need it meantime
		XAPP_PrintVariable("XDURATION","duration");
	
		fprintf(ScriptFiles[handle2],  "status = XAPP_SETUP_GetReviewBufferDuration (duration); \n");
		fprintf(ScriptFiles[handle2],  "\n");  */

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}

	return X_OK;
}

/*===========================================================================*/
XSTATUS  XAPP_SCRIPTGEN_XAPP_SETUP_SetNumAvailableTuners (_out_ XBOOL *is_main, _in_ XULONG num_tuners ) 
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{

	if (print_flag && script_started){  // to add this function to script 

		XAPP_PrintVariable("XULONG","num_tuners");
		
		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		
		fprintf(ScriptFiles[handle2],"\tnum_tuners=%d;    \n", num_tuners);
XAPP_SCRIPTGEN_PrintScenario ("/* T0+%dsec--NumAvailableTuners=[%d] */",delay+time_correction, num_tuners);
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_SETUP_SetNumAvailableTuners(num_tuners); \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;
		
		XAPP_UpdatePrintFlag (*is_main); 
		}

	else {   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK; 

}

/*===========================================================================*/
XSTATUS  XAPP_SCRIPTGEN_XAPP_SETUP_GetNumAvailableTuners (_out_ XBOOL *is_main, _out_ XULONG * num_tuners )  
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{
	if (print_flag && script_started){  // to add this function to script 

/*  We don't need it meantime
		XAPP_PrintVariable("XULONG","num_tuners");
		
		fprintf(ScriptFiles[handle2],  "status = XAPP_SETUP_GetNumAvailableTuners(num_tuners); \n");
		fprintf(ScriptFiles[handle2],  "\n");   */

		*is_main = XTRUE; 
		
		XAPP_UpdatePrintFlag (*is_main); 
		}

	else {   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK; 

}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_XQUOTA_GetMaxSizeInSeconds (_out_ XBOOL *is_main,_in_ XQUOTA_ID id,
					   _out_ XDURATION* duration)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{

	if (print_flag &&  script_started){  // to add this function to script 

		XAPP_PrintVariable("XQUOTA_ID","id");
		XAPP_PrintVariable("XDURATION","*duration");
		
		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
	
		fprintf(ScriptFiles[handle2],"\tid=%d;    \n",id);
	
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_XQUOTA_GetMaxSizeInSeconds (id,duration); \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_XQUOTA_GetFreeSizeInSeconds (_out_ XBOOL *is_main,_in_ XQUOTA_ID id,
					   _out_ XDURATION* duration)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{
	
	if (print_flag &&  script_started){  // to add this function to script 

		XAPP_PrintVariable("XQUOTA_ID","id");
		XAPP_PrintVariable("XDURATION","*duration");
	
		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		
	
		fprintf(ScriptFiles[handle2],"\tid=%d;  \n",id);

		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_XQUOTA_GetFreeSizeInSeconds (id,duration); \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}

/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_XAPP_DEVICEMAN_SetClientPowerNeed( _out_ XBOOL *is_main, _in_ XBOOL is_power_needed)
/*!<
  \Description: 
  \Parameters:
      - 
   \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  
\*===========================================================================*/
{
	if (print_flag &&  script_started){  // to add this function to script 

		XAPP_PrintVariable("XBOOL","is_power_needed");
	
		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		
	    XAPP_ValueToDefine(XBOOL_TYPE, is_power_needed, definition_string) ;
	
		fprintf(ScriptFiles[handle2],"\tis_power_needed = %s;   \n", definition_string);

		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_DEVICEMAN_SetClientPowerNeed (is_power_needed); \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;

}
/*===========================================================================*/
XSTATUS XAPP_SCRIPTGEN_IsActive ( _out_ XBOOL * is_gen_on ) 
/*!<
  \Description: True if there is script generation active
  \Parameters:
      \- is_gen_on 	             
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{

	*is_gen_on = script_started;

	return X_OK;
}
#ifdef XTVSER_CONFIG_PROJECT_DVRLITE_SINGLETUNER
XSTATUS XAPP_SCRIPTGEN_HDD_SafeRemove(_out_ XBOOL * is_main)

{

        if (print_flag &&  script_started){  // to add this function to script 

		//XAPP_PrintVariable("XDURATION","duration");
	
		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		
	//	fprintf(ScriptFiles[handle2],"\tduration=%d;    \n",duration);
		XAPP_SCRIPTGEN_PrintScenario ("/* T0+%dsec--Safe Remove the External HDD  */",delay+time_correction);	
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_HDD_SafeRemove ( ) ; \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;

}
XSTATUS XAPP_SCRIPTGEN_Simulate_HDD_Disconnect(_out_ XBOOL * is_main)
{
        if (print_flag &&  script_started){  // to add this function to script 

		//XAPP_PrintVariable("XDURATION","duration");
	
		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);
		
	//	fprintf(ScriptFiles[handle2],"\tduration=%d;    \n",duration);
		XAPP_SCRIPTGEN_PrintScenario ("/* T0+%dsec--Simulate External HDD Disconnection */",delay+time_correction);	
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_Simulate_HDD_Disconnect( )  ; \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}
XSTATUS XAPP_SCRIPTGEN_Simulate_HDD_Connect( _out_ XBOOL *is_main) 
{

       if (print_flag &&  script_started){  // to add this function to script 

		//XAPP_PrintVariable("XDURATION","duration");

		XAPP_calcDelay (&delay) ;
		fprintf(ScriptFiles[handle2],  "\tXAPP_AUTO_WaitUntil (%d); \n",delay+time_correction);

	//	fprintf(ScriptFiles[handle2],"\tduration=%d;    \n",duration);
        	XAPP_SCRIPTGEN_PrintScenario ("/* T0+%dsec--Simulate External HDD Insertion */",delay+time_correction);	
		fprintf(ScriptFiles[handle2],  "\tstatus |= XAPP_Simulate_HDD_Connect( )  ; \n");
		fprintf(ScriptFiles[handle2],  "\n");

		*is_main = XTRUE;  

		XAPP_UpdatePrintFlag (*is_main); 
	}
	else{   // this function wasn't called from main function therefore we don't add it to script
		*is_main = XFALSE;  
	}
	
	return X_OK;
}
#endif

