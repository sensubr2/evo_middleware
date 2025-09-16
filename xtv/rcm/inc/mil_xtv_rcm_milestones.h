#include "mil_xtv_sub_components.h"

#define MS_COMPONENTS_ID	    MS_COMP_XTV  
#define MS_SUB_COMPONENTS_ID	_MIL_G_RCM

typedef enum
{/* Create a live job*/
 CREATE_LIVE_JOB__JOB_x_XLOCATOR_s = 1,
 /* Create a recording job*/	 
 CREATE_RECORDING_JOB__JOB_x_PROG_ID_d,
 /* Create RB job*/
 CREATE_RB_JOB__JOB_x_RB_HANDLE_x,
 /* Destroy job*/
 DESTROY_JOB__JOB_x_JOB_TYPE_d,
/*Check whether a conflict exists*/
 CHECK_FOR_CONFLICT__CONFLICT_TYPE_d_RCM_CLIENT_x_CONFLICT_HANDLE_x_CONFLICT_EXISTS_d,
 /*Commit a resolution*/
 COMMIT_RESOLUTION__CONFLICT_HANDLE_x_IS_RESOLVED_x,
 /*Release conflict*/
 RELEASING_CONFLICT__CONFLICT_HANDLE_x,
 /*Assign resources for a job*/
 ASSIGN_REQUEST__JOB_x_ASSIGNMENT_RESULT_d,
 /* Resoueces Requirement of the job */
 RESOURCES_REQUIREMENT_ID__REQUIREMENT_ID_d,
 /* Tuner can ce assign*/
 TUNER_CAN_BE_ASSIGNED__JOB_x_RESOURCE_INSTANCE_ID_d_RESOURCE_USE_STATE_d_ASSIGN_RESULT_d,
 /* Disk can be assigned*/
 DISK_CAN_BE_ASSIGNED__JOB_x_RESOURCE_INSTANCE_ID_d_RESOURCE_USE_TYPE_d_RESOURCE_USE_STATE_d,
 /* Resource is released*/
 RESOURCE_IS_RELEASED__JOB_x_RESOURCE_TYPE_d_RESOURCE_INSTANCE_ID_d_RESOURCE_USE_d,
 /* Notify a client to retry*/
 RETRY_INSTRUCTION__JOB_x,
 /* Notify UI about tuner immediate conflict. Notify type may be: opened , updated or resolved*/
 NOTIFY_UI_TUNER_IMM_CONFLICT__CONFLICT_HANDLE_x_NOTIFY_TYPE_d,
 /* Notify that a disk conflict is opened*/	
 NOTIFY_UI_DISK_IMM_CONFLICT__CONFLICT_HANDLE_x_NOTIFY_TYPE_d
} XTV_RCM_MILESTONES;
