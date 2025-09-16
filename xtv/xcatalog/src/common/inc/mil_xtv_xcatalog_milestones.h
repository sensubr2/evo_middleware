#ifndef _MIL_XCATALOG_DEBUG_H
#define _MIL_XCATALOG_DEBUG_H
/* XCATALOG Milestones */
/* Version: 0.1   */
#include "mil_xtv_sub_components.h"


#define MS_COMPONENTS_ID	    MS_COMP_XTV  
#define MS_SUB_COMPONENTS_ID	_MIL_G_CTLG

typedef enum
{
	/** CATALOG MILSTONES **/
	/* Adding an event to Catalog is requested */
	EVENT_BOOKED__XCATHANDLE_x_XPROGRAM_ID_d_STATUS_d = 1,
	/* Adding a manual recording event to Catalog is requested*/
	MANUAL_RECORD_ITEM_BOOKED__XCATHANDLE_x_XPROGRAM_ID_d_STATUS_d,
	/* Finish process of adding event to Catalog. Begin of function */
	ADD_EVENT_FINISH_PROCESS_BEGIN__,
	/* Finish process of adding event to Catalog. End of function */
	ADD_EVENT_FINISHED__XCATHANDLE_x_XPROGRAM_ID_d_DO_COMMIT_d_STATUS_d, 
	/* Delete Event from Catalog */
	EVENT_DELETED__XCATHANDLE_x_XPROGRAM_ID_d_STATUS_d,
	/* Actual delete event from Catalog. Assuming program is not currently during usage of another componnet,
	for example during record or playback.*/
	EVENT_ACTUAL_DELETE__XPROGRAM_ID_d_STATUS_d,
	/* Actual delete event from DataBase*/
	EVENT_DELETE_FROM_DB__XPROGRAM_ID_d_STATUS_d,
	/* Book an event for recording */
	SET_EVENT_STRATEGY_RECORD__XPROGRAM_ID_d_STATUS_d_IS_RECORD_d,
	/* Book an event for a reminder */
	SET_EVENT_STRATEGY_REMIND__XPROGRAM_ID_d_STATUS_d_IS_REMIND_d,
	/* Resume the recording of an event */
	SET_EVENT_STRATEGY_RESUME__XPROGRAM_ID_d_STATUS_d_IS_RESUME_d,


	/** PPVMAN MILSTONES **/
	/* Add a CA event to PPVMAN table */
	ADD_CA_EVENT__PPVMAN_HANDLE_x_STATUS_d,
	/* Remove a CA event from PPVMAN table */
	REMOVE_CA_EVENT__PPVMAN_HANDLE_x_STATUS_d,
	/* Prints amount of current purchases on PPVMAN table */
	DISPLAY_PPVMAN_TBL_SIZE__SIZE_d,
	/* Display information of a CA event (PPVMAN item) */
	EVENT_UPDATE_FROM_CARD__PPVMAN_HANDLE_x_IS_CHANGED_d_STATUS_d,
	/* An update from the smart card slot received */
	DISPLAY_EVENT_INFO__PPVMAN_ID_d_PPVMAN_HANDLE_x_EXPIRATION_TIME_d_EXPIRATION_TIME_STR_s_EVENT_STATUS_d_PROGRAM_COUNT_d_CA_HANDLE_INFO_STR_s_CA_HANDLE_LENGTH_d

} XTV_XCATALOG_MILESTONES;
#endif
