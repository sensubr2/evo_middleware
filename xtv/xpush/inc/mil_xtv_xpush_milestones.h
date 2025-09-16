#include "mil_xtv_sub_components.h"

#define MS_COMPONENTS_ID	    MS_COMP_XTV  
#define MS_SUB_COMPONENTS_ID	_MIL_G_XPSH

typedef enum
{/*initialization completed successfully*/
 XPUSH_INITIALIZATION__=1,
 /*start booking resolved ucrid*/
 XPUSH_BOOKING_ALGORITHM_START_BOOKING__SIGNUP_ID_d_SIGNUP_ROW_d_UCRID_d_START_TIME_s_DURATION_d,
 /*end booking of resolved ucrid with rejection reason*/
 XPUSH_BOOKING_ALGORITHM_END_BOOKING__SIGNUP_ID_d_SIGNUP_ROW_d_LOCATOR_s_UCRID_d_REASON_s,
 /*deletion of a program with the reason*/
 XPUSH_DELETE_PROGRAM__PROG_ID_d_REASON_s,
 /*received notification from the PSC*/
 XPUSH_PVR_NOTIFICATION__PROG_ID_d_REASON_s,
 /*crid added to the signup database*/
 XPUSH_ADD_CRID__CRID_s,
 /*crid deleted from the signup database*/
 XPUSH_DELETE_CRID__CRID_s,
 /*a signup property change is propagated to its associated content*/
 XPUSH_PROPAGATE_PROPERTY__PROPERTY_d_VALUE_d,
 /*Recording of the event has finished.'on demand' flag is set*/
 XPUSH_LIFE_CYCLE_RECORING_ENDED__PROGRAM_HANDLE_d,
 /*visibility window has been updated*/
 XPUSH_LIFE_CYCLE_VISIBILITY_WINDOW_UPDATE__PROGRAM_HANDLE_d,
 /*Program has expired*/
 XPUSH_LIFE_CYCLE_WINDOW_UPDATE_PROGRAM_EXPIRED__PROGRAM_HANDLE_d,
 /*Program enters its expiry window*/
 XPUSH_LIFE_CYCLE_WINDOW_UPDATE_ENTER_EXPIRY_WINDOW__PROGRAM_HANDLE_d,
  /*Program enters its visibility window*/
 XPUSH_LIFE_CYCLE_WINDOW_UPDATE_ENTER_VISIBILITY_WINDOW__PROGRAM_HANDLE_d,
 /*Program has been recorded successfully*/
 XPUSH_LIFE_CYCLE_WINDOW_UPDATE_RECORDED_SUCCESSFULLY__PROGRAM_HANDLE_d,
 /*A ucrid has been added to suppression list*/
 XPUSH_SUPPRESSION_UCRID_ADDED__UCRID_d_EXPIRATION_s,
 /*Booking manual recurring event*/
 XPUSH_MANREC_BOOK_MANUAL_EVENT__PROGRAM_HANDLE_d
} XTV_XPSH_MILESTONES;
