#include "mil_xtv_sub_components.h"

#define MS_COMPONENTS_ID 		MS_COMP_XTV  
#define MS_SUB_COMPONENTS_ID 	_MIL_G_PSCM

/* the milestones */
/* all of this milestones require thwe current time to be printed with them !! */
typedef enum XTV_PSCM_MILESTONES_ {

/** EXPIRY **/

	/* An alarm was set for the next event to be expired */	
	ALARM_WAS_SET__PROG_ID_d_TIME_d = 1,
	/* the event was expired and we requested from the catalog to del it */
	EVENT_WAS_EXPIRED__PROG_ID_d,
	/* The expiration time of an event was changed */
	EXPIRATION_TIME_CHANGED__PROG_ID_d_OLD_TIME_d_NEW_TIME_d, 
	
/** SCHED **/

	/*Scheduler update is called */
	SCHEDULER_UPDATE__STATUS_d,
	/*Set timer for a nearest program*/
	SET_TIMER__STATUS_d_PROGRAM_ID_d_START_TIME_s,
	/*Timer call back is called*/
	TIMER_CALLBACK_IS_CALLED__STATUS_d_PROGRAM_ID_d,
	/*Initiate program recording*/
	INITIATE_RECORDING__STATUS_d_PROGRAM_ID_d,
	/*Initiate viewing (reminder)*/
	INITIATE_VIEWING__STATUS_d_PROGRAM_ID_d,
	
/** XQUOTA **/

	/* Define quota */
 	XQUOTA_DEFINITION__QUOTA_ID_d_MAX_SIZE_d,
 	/* Display quota - part 1*/
	XQUOTA_DISPLAY1__QUOTA_ID_d_MAX_SIZE_KB_d_MAX_SIZE_SEC_d_USED_SIZE_KB_d_USED_SIZE_SEC_d,
	/* Display quota - part 2*/
	XQUOTA_DISPLAY2__FREE_SIZE_KB_d_FREE_SIZE_SEC_d_WARNING_LIMIT_KB_d_WARNING_LIMIT_SEC_d,
 	/* Warn RCM */
 	XQUOTA_WARNING_LIMIT_PASSED__QUOTA_ID_d_FREE_SIZE_d_WARNING_LIMIT_d,
 	/* New recording not allowed */
 	XQUOTA_RECORDING_NOT_ALLOWED__QUOTA_ID_d_FREE_SIZE_d_RECORDING_LIMIT_d,
 	
/** XSEMS **/

	/*Start event monitoring in SEMS asked*/
	MONITOR_START__STATUS_d_PROGRAM_HANDLE_d_NUM_MONITORED_EVENTS_d,
	/*SEMS monitoring started*/
	MONITOR_STARTED__STATUS_d_MIDDLEWARE_HANDLE_x,
	/*SEMS monitoring started*/
	MONITOR_ENDED__STATUS_d_MIDDLEWARE_HANDLE_x,
	/*Finish event monitoring in SEMS asked*/
	MONITOR_END__STATUS_d_PROGRAM_HANDLE_d_NUM_MONITORED_EVENTS_d,
	/*Monitor list update started*/
	UPDATE_MONITOR_LIST_STARTED__STATUS_d,
	/*Monitor list update finished*/
	UPDATE_MONITOR_LIST_FINISHED__STATUS_d,
	/*Monitored event changed in SEMS*/
	EVENT_CHANGE__STATUS_d_MIDDLEWARE_HANDLE_x_LOCATOR_EVENT_s_START_TIME_s_DURATION_d_CACHED_INFO_VALID_d_EXTENDED_INFO_VALID_d,
	/*Event change is finished*/
	EVENT_CHANGED__STATUS_d_MIDDLEWARE_HANDLE_x,
	/*Set new data to catalog*/
	SET_TIME_DURATION_TO_CATALOG__STATUS_d_PROGRAM_HANDLE_d_START_TIME_s_DURATION_d,
	/*Set disappeared data to catalog*/
	SET_DISAPPERED_TO_CATALOG__STATUS_d_PROGRAM_HANDLE_d_START_TIME_s

} XTV_PSCM_MILESTONES;	








/** the fuction where we put the MS for Expiry:

 - EXPIRY_SetAlarm - when an alarm was set for the next expired event. params: prog_id, expiration_time, [current_time].
 - EXPIRY_DeleteExpired - the event was expired and we requested from the catalog to del it. params: prog_id, [current_time].
 - XCATALOG_CalculateExpirationDate (should be in expiry) - the expiration time of an event was changed.  params: prog_id, (prog_handle? ), expiration_time, [current_time].
**/ 




/* error codes */
// not all of thoses error are supported in the code right now, they are for illustration
// the numbers of the error codes are just for example, the real numbers are "defines" in the code
/*
struct Milestones_Error MS_Errors[] =
{
	{ALARM_WAS_SET__PROG_ID_d_TIME_d, 0, "OK"},
	{ALARM_WAS_SET__PROG_ID_d_TIME_d, 1, "error"},
	{ALARM_WAS_SET__PROG_ID_d_TIME_d, 2, "no such event"},
	{ALARM_WAS_SET__PROG_ID_d_TIME_d, 3, "no time available"},
	
	{EVENT_WAS_EXPIRED__PROG_ID_d, 0, "OK"},
	{EVENT_WAS_EXPIRED__PROG_ID_d, 1, "error"},
	{EVENT_WAS_EXPIRED__PROG_ID_d, 2, "no such event"},
	{EVENT_WAS_EXPIRED__PROG_ID_d, 3, "event not expired"},
	{EVENT_WAS_EXPIRED__PROG_ID_d, 4, "event is playing"},
	{EVENT_WAS_EXPIRED__PROG_ID_d, 5, "doing recalculation to event"},
	
	{EXPIRATION_TIME_CHANGED__PROG_ID_d_OLD_TIME_d/s_NEW_TIME_d, 0, "OK"},
	{EXPIRATION_TIME_CHANGED__PROG_ID_d_OLD_TIME_d/s_NEW_TIME_d, 1, "error"},
	{EXPIRATION_TIME_CHANGED__PROG_ID_d_OLD_TIME_d/s_NEW_TIME_d, 2, "no such event"},
	{EXPIRATION_TIME_CHANGED__PROG_ID_d_OLD_TIME_d/s_NEW_TIME_d, 3, "wrong policy"},
	{EXPIRATION_TIME_CHANGED__PROG_ID_d_OLD_TIME_d/s_NEW_TIME_d, 4, "problems with dates: fed,med,eed.."},
};
*/
