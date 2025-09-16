/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: TUNER_INSTANCE derived from RESOURCE_INSTANCE.
  It represents a tuner instance in the system.

\*****************************************************************************/

#ifndef _TUNER_INSTANCE_
#define _TUNER_INSTANCE_
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "resource_instance.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
typedef struct _TUNER_INSTANCE_
{
	RESOURCE_INSTANCE	generic_info;
	XFRONTEND_TYPE		tuner_type;
}TUNER_INSTANCE;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS TUNER_INSTANCE_Init(
					_in_	RCM_RESOURCE_USES_ASSIGNMENT	*p_tuner,
					_out_	TUNER_INSTANCE					*_this);
/*!<
  \Description: Initializes the resource instance. Sets its virtual functions
  and its data fields.
  \Parameters:
      \- p_tuner : Holds information that can identify the resource.instance.
      \- _this : Pointer to the instance itself.
  \Returns: X_OK when no problems occurred,
			X_ERROR otherwise.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TUNER_INSTANCE_CanShareInstance(
				_in_		XRCM_JOB_HANDLE			requesting_job,
				_in_		XRCM_JOB_HANDLE			holding_job,
				_out_		XBOOL					*can_share);
/*!<
  \Description: Check if the requesting_job and holding job can share the
  same tuner.
  \Parameters:
      \- requesting_job : Job that requests tuner.
      \- holding_job : Job that already holds teh tuner.
      \- can_share : True if both jobs can use the same tuner, false otherwise.
  \Returns: X_OK when no problems occurred,
			X_ERROR otherwise.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC	XSTATUS TUNER_PrintInstance(
								_in_	TUNER_INSTANCE		*p_tuner);
/*!<
  \Description: Print instance details.For debugging.
  \Parameters:
      \- p_tuner : Pointer to tuner instacnce.
  \Returns: X_OK when no problems occurred,
			X_ERROR otherwise.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL TUNER_IsExclusiveRecording(_in_ RCM_JOB *p_job);
/*!<
	\Description: Returns XTRUE if p_job is a recording job that requires an
	exclusive tuner.
	\Parameters:
		\- p_job : job to check
	\Returns: X_OK or X_ERROR
\*===========================================================================*/

#ifdef FEATURE_EXCLUDE_PIP_LIVE_FROM_MONITORING_AND_SHARING
/*===========================================================================*/
PUBFUNC XSTATUS TUNER_INSTANCE_IsPIPLive(_in_ RCM_JOB *p_job, XBOOL *is_pip_live);
/*!<
  \Description: Check if the requesting_job is PIP LIVE.
  \Parameters:
      \- - p_job : job to check
      \- is_pip_live : TRUE if job is PIP LIVE and FALSE otherwise
  \Returns: X_OK when no problems occurred,
            X_ERROR otherwise.
\*===========================================================================*/
#endif /* FEATURE_EXCLUDE_PIP_LIVE_FROM_MONITORING_AND_SHARING */

#endif/*TUNER_INSTANCE*/
