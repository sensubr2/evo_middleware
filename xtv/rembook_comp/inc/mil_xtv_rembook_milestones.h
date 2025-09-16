#include "mil_xtv_sub_components.h"

#define MS_COMPONENTS_ID	    MS_COMP_XTV  
#define MS_SUB_COMPONENTS_ID	_MIL_G_REMB

typedef enum
{/*Broadcast notification arrived*/
 REMBOOK_BROADCAST_NOTIFICATION_ARRIVED__MESSAGE_EVENT_d=1,
 /*Command id and expiration*/
 REMBOOK_COMMAND_ID_AND_EXPIRATION__CMD_ID_d_CMD_EXP_YEAR_d_CMD_EXP_MONTH_d_CMD_EXP_DAY_d,
 /*Locator of the booked event*/
 REMBOOK_EVENT_LOCATOR__SERVICE_KEY_d_EVENT_ID_d_START_TIME_s_DURATION_d,
 /*An error has occurred while booking an event */
 REMBOOK_BOOKING_FAILED__
} XTV_REMB_MILESTONES;
