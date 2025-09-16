/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Defines an Immediate Decoder Conflict, and builds and supplies API
  for it's construction.
  In addition, the relevant conflict information for Decoder Immediate Conflicts
  is defined here.

\*****************************************************************************/
#ifndef __DECODER_IMM_CONF_H__
#define __DECODER_IMM_CONF_H__

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
/* project include files */
#include "rcm_common.h"
#include "rcm_proj_defs.h"
#include "conflict_private.h"
#include "xtv1_037.h"
#include "views_manager.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* The resolution buffer this conflict supplies it's sessions.
This is the session's "drawing board" where jobs can be cancelled and restored
as part of a conflict resolution.*/
typedef struct _DECODER_IMM_RESOLUTION_BUFFER
{
   XBOOL                            is_occupied;
   SESSION_RESOLUTION_INSTRUCTION   buffer[MAX_JOBS_IN_DECODER_IMM_RESOLUTION];
} DECODER_IMM_RESOLUTION_BUFFER;

/* The conflict information a Tuner Immediate Conflict holds */
typedef struct _DECODER_IMM_CONF_INFO
{

   /* indicates that the conflict started as result of assign request for decoder that failed.
	 (It will not be set if the reason for the failure is pre assign hooks) */
   XBOOL                decoder_denied;

   /* If the conflict was created as result of AssignJobResources action,
	the next field holds the handle of the job in the assignment process */
   XRCM_JOB_HANDLE      job_in_assign;

   /* in case job_in_assigned is defined, this is its type */
   RCM_JOB_TYPE         job_in_assign_type;

   int                  current_use_handle;
   OBC                  obc;
} DECODER_IMM_CONF_INFO;

typedef enum _E_DECODER_CONFLICT_STATE
{
   E_DECODER_CONFLICT_STATE_UNDEF               = 0,

   /* The conflict can be referenced by external resolver, and the conflict
	situation still exists */
   E_DECODER_CONFLICT_STATE_REFERENCED_EXISTS,

   /* The conflict can be referenced by external resolver, the conflict
	situation still exists and the monitored job is not protected anymore. */
   E_DECODER_CONFLICT_STATE_REFERENCED_MONITORED,

   /* The conflict can NOT be referenced by external resolver, the conflict
	is still monitored by RCM in case the conflict situation will end.
	The conflict situation still exists and the monitored job is not protected anymore. */
   E_DECODER_CONFLICT_STATE_MONITORED,

   /* The conflcit can be referenced by external resolver, the user cancelled the live
	so it is not protected by RCM any more.*/
   E_DECODER_CONFLICT_STATE_REFERENCED_RESOLVED,

   /* The conflict is not valid anymore */
   E_DECODER_CONFLICT_STATE_TERMINATED,

   E_CONFLICT_STATE_LAST
} E_DECODER_CONFLICT_STATE;

/* A Tuner Immediate Conflict Object */
typedef struct _DECODER_IMM_CONFLICT
{
   /* Base class */
   CONFLICT                      abstract_conflict;

   /* Private data */
   DECODER_IMM_CONF_INFO         conf_info;

   /* Resolutions array */
   DECODER_IMM_RESOLUTION_BUFFER resolutions_buffer[MAX_CONF_SESSIONS];

   E_DECODER_CONFLICT_STATE      state;
} DECODER_IMM_CONFLICT;

typedef struct _DECODER_IMM_CONF_VIEW_DATA
{
   /* the correct section of property for a specific conflict. */
   PROP_USE_HANDLE   prop_handle;

   XUCHAR            info_flag;
} DECODER_IMM_CONF_VIEW_DATA;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*===========================================================================*/
PUBFUNC void   DECODER_IMM_CONF_Init(_out_ CONFLICT_VIRTUAL_TABLE* p_decoder_imm_vt);

/*!<
  \Description: Initialize the static Virtual Table used by all Decoder Immediate
  Conflicts. Register the decoder_conflict as a client of the RCM, in order to
  enable the decoder_conflict to create a dummy job in XRCM_GetconflictHandle
  context.
  This function is called by the decoder immediate factory.
  \Parameters:
      \- p_decoder_imm_vt : The virtual table to be initialized.
  \Returns:
\*===========================================================================*/
#endif /* __DECODER_IMM_CONF_H__ */
