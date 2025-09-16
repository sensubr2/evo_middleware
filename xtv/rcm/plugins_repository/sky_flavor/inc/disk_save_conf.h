/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:

\*****************************************************************************/


#ifndef _DISK_SAVE_CONF_H_
#define _DISK_SAVE_CONF_H_


/* Buffer of resolution buffers to be supplied to the conflict sessions.
 * The resolution buffer is the session's "drawing board" where jobs can be
 * cancelled and restored as part of a conflict resolution */
typedef struct _DISK_SAVE_RESOLUTION_BUFFER
{
	XBOOL							is_occupied;
    SESSION_RESOLUTION_INSTRUCTION  buffer[MAX_DISK_SAVE_QUERY_SIZE];
} DISK_SAVE_RESOLUTION_BUFFER;


struct _DISK_SAVE_CONFLICT
{
	/* Interface */
    CONFLICT                    abstract_conflict;

	/* Private data */
    XQUOTA_ID                   target_quota;
    XQUOTA_PART_HANDLE          target_quota_part_handle;
	RCM_RESOURCE_INSTANCE_ID	target_instance_id;
    XRCM_JOB_HANDLE             job_to_save;
    QUERY_RELEASE_OFFER         delete_offer_set; /* delete offer list */
    int                         buff_entry;
    XRCM_QUERY_HANDLE           initiating_query;
    XCLIENT_ID                  initiating_client;
	XRCM_JOB_HANDLE				initiating_job;
    DISK_SAVE_RESOLUTION_BUFFER resolutions_buffer[MAX_CONF_SESSIONS];
};


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void DISK_SAVE_InitVT(_out_ CONFLICT_VIRTUAL_TABLE *p_vt);
/*!<
  \Description: Sets the conflict virtual functions
  \Parameters:
 \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void DISK_SAVE_Init(void);
/*!<
  \Description: Class initializations: init static, register to messages etc.
  \Parameters: None
  \Returns:    None
\*===========================================================================*/


#endif /* _DISK_SAVE_CONF_H_ */

