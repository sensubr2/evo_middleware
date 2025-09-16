#include "mil_xtv_sub_components.h"

#define MS_COMPONENTS_ID	    MS_COMP_XTV

#define MS_SUB_COMPONENTS_ID	_MIL_G_MDI

typedef enum
{

/* Initializing MDI */
INIT_MDI__MESSAGE_LEVEL_d = 1,
/* Terminating MDI (only in PVOD) */
TERMINATE_MDI__,

/*NOTE: in the following - the parameter OPERATION:
		in Unified it can be CAMETA_READ or CAMETA_WRITE, 
		in PVOD it would be INVALID_OPERATION*/

/* Announce an ECM Stream for a Context */
ADD_CA_COMPONENT__CONTEXT_HANDLE_x_OPERATION_d_CA_PID_d, 
/* Remove an ECM Stream for a Context */
REMOVE_CA_COMPONENT__CONTEXT_HANDLE_x_OPERATION_d_CA_PID_d,

/* Coupling an Elementary Stream with an ECM stream */
ADD_STREAM_COMPONENT__CONTEXT_HANDLE_x_OPERATION_d_ES_PID_d_CA_PID_d,
/* Remove an Elementary Stream for a Context (decoupling) */
REMOVE_STREAM_COMPONENT__CONTEXT_HANDLE_x_OPERATION_d_ES_PID_d_CA_PID_d,

/* request Verifier Context Handle */
REQUEST_CA_HANDLE__PIPE_d_OPERATION_d_CA_PID_d,

/* Store PECM */
STORE_CONTROL_PACKET__CONTEXT_HANDLE_x_CA_PID_d_ECM_POLARITY_d,

/* Start recording (_CONTEXT_HANDLE_x is an output param)*/
START_RECORD__DIRECTORY_HANDLE_s_PIPE_d_APPEND_OFFSET_s_CONTEXT_HANDLE_x,
/* Stop recording */
STOP_RECORD__CONTEXT_HANDLE_x,

/* Start playback (_CONTEXT_HANDLE_x is an output param)*/
START_PLAYBACK__DIRECTORY_HANDLE_s_PIPE_d_CONTEXT_HANDLE_x,
/* Stop playback */
STOP_PLAYBACK__CONTEXT_HANDLE_x,

/* Save PMT	*/
SAVE_PMT__CONTEXT_HANDLE_x_DATA_LENGTH_d_START_PACKET_s,
/* Get PMT */
PMT_NOTIFY__CONTEXT_HANDLE_x_PIPE_d,

/* Start PECM conversion (_CONTEXT_HANDLE_x is an output param)*/
START_PECM_CONVERSION__DIRECTORY_HANDLE_s_CONTEXT_HANDLE_x,
/* Stop PECM conversion */
STOP_PECM_CONVERSION__CONTEXT_HANDLE_x,

/* Convert File Time Offset to Packet Offset 
in order to compute the position 
at which a Review Buffer is to be Cut or Divided */
TIME_TO_PACKET_BY_DIRECTORY__DIRECTORY_HANDLE_s_TIME_OFFSET_s_FROM_d, 
/* Convert File Time Offset to Packet Offset 
in order to compute the position 
at which a Review Buffer is to be Cut or Divided */
TIME_TO_PACKET_BY_CONTEXT__CONTEXT_HANDLE_x_TIME_OFFSET_s_FROM_d, 

/* Cut a RB	*/
CUT_REVIEW_BUFFER__DIRECTORY_HANDLE_s_PACKET_OFFSET_s,

/* Divide a RB */
DIVIDE_REVIEW_BUFFER__SOURCE_DIRECTORY_s_DEST_DIRECTORY_s_PACKET_OFFSET_s,

/* Set a recording's Time Base to the current start of the recording . Used when divide is not needed */
RESET_TIME_BASE__DIRECTORY_HANDLE_s,

/* Set playback speed and direction */
SET_SPEED__CONTEXT_HANDLE_x_SPEED_d,

/* Get time duration of the file */
GET_DURATION__DIRECTORY_HANDLE_s,

/* Get playable range */
REQUEST_RANGE__CONTEXT_HANDLE_x_START_PACKET_s_END_PACKET_s,

/* A control word has been prepared (or: verifier fails to prepare CW) */
KEY_PREPARED__VERIFIER_HANDLE_x_PACKET_s_CA_PID_d_CW_STATUS_d



} MDI_MILESTONES;
