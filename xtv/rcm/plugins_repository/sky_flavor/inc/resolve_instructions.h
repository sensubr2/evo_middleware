/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:

\*****************************************************************************/
#ifndef _RESOLVE_INSTRUCTIONS_H_
#define _RESOLVE_INSTRUCTIONS_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "rm_api.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
typedef enum _RCM_CONFLICT_TYPE
{
	E_RCM_CONFLICT_TYPE_UNDEF = 0,
	E_RCM_CONFLICT_TYPE_TUNER_IMMEDIATE_INTERNAL,
	E_RCM_CONFLICT_TYPE_TUNER_IMMEDIATE_WITH_USER,
	E_RCM_CONFLICT_TYPE_TUNER_IMMEDIATE_B2B_SAME_SERVICE_WITH_LIVE,
	E_RCM_CONFLICT_TYPE_TUNER_BOOKING,
	E_RCM_CONFLICT_TYPE_DISK_IMMEDIATE,
	E_RCM_CONFLICT_TYPE_DISK_BOOKING,
	E_RCM_CONFLICT_TYPE_REMINDER,
#if defined (XTVSER_FEATURE_SIDELOADING_SUPPORT) || defined (XTVSER_FEATURE_STREAMING_SUPPORT)	
    E_RCM_CONFLICT_TYPE_DECODER_IMMEDIATE_INTERNAL,
#endif    
	E_RCM_CONFLICT_TYPE_LAST
}RCM_CONFLICT_TYPE;

#define IS_BIT_SET(VALUE,BITMASK) 			((VALUE & BITMASK) == BITMASK)
#define IS_BIT_OTHER_SET(VALUE,BITMASK) 	((VALUE & ~BITMASK) != 0)
#define BIT_SET(VALUE,BITMASK)				(VALUE |= BITMASK)


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*===========================================================================*/
PUBFUNC XSTATUS RESOLVE_INSTRUCT_BuildStopRecordingInstruction(
                   _in_        XRCM_JOB_HANDLE                 job_handle,
                   _in_        RCM_JOB_FAIL_REASON			   reason,
				   _in_		   XRCM_JOB_HANDLE				   *p_tuner_holders,
				   _in_		   int							   num_of_jobs,
				   _in_		   RCM_CONFLICT_TYPE			   conflict_type,	
                   _out_       RM_COMMIT_RESOLUTION_JOB_INFO   *p_info,
				   _out_	   XBOOL						   *p_is_valid);
/*!<
  \Description: Builds an instruction that can be later passed on to RM to
                stop an active recording job (FG or BG)
  \Parameters:
      \- job_handle : Active recording to stop
      \- reason : The reason for the instruction (see rcm.h)
	  \- p_tuner_holders : List of recording jobs that hold tuner (not including 
	  the stopped recording)
	  \- num_of_jobs : The actual number of tuner holders.
      \- p_info : The instruction built.
	  \- p_is_valid : Indicates whether the instruction is valid or not. Relevant
	  only for conflict-type  E_RCM_CONFLICT_TYPE_TUNER_IMMEDIATE_WITH_USER.
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RESOLVE_INSTRUCT_BuildStopRBInstruction(
                        _in_        XRCM_JOB_HANDLE                 job_handle,
                        _in_        RCM_JOB_FAIL_REASON			    reason,
                        _out_       RM_COMMIT_RESOLUTION_JOB_INFO   *p_info);
/*!<
  \Description: Builds an instruction that can be later passed on to RM to
				stop a Review Buffer job.
  \Parameters:
      \- job_handle : The RB job to stop
      \- p_info : The instruction built
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RESOLVE_INSTRUCT_BuildStopLiveInstruction(
                       _in_        XRCM_JOB_HANDLE                 job_handle,
                       _in_        RCM_JOB_FAIL_REASON			   reason,
					   _in_		   XBOOL						   force_snatch,
                       _out_       RM_COMMIT_RESOLUTION_JOB_INFO   *p_info);
/*!<
	\Description: Builds an instruction that can be later passed on to RM to
	stop a live job.
	\Parameters:
		\- job_handle : Handle of a live job for which instruction is built.
		\- reason : See enum description
		\- force_snatch : XTRUE if instruction should ignore the 
						  F_XPVR_LIVE_STRATEGY_ALLOW_SNATCH strategy, XFALSE 
						  otherwise.
		\- p_info : The instruction built
	\Returns: X_OK or X_ERROR
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS RESOLVE_INSTRUCT_BuildWinInstruction(
		_in_		XRCM_JOB_HANDLE					    winner,
		_in_		XBOOL							    is_in_assign,
		_in_		RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_new_assignment,
		_in_		JR_CONFIG_REQUIREMENT_ID		    new_configuration_id,
		_out_		RM_COMMIT_RESOLUTION_JOB_INFO	    *p_info);

/*!<
  \Description: Builds an instruction regarding the winner of an Immediate
				Conflict. RM decides how to proceed with conflict winner.
  \Parameters: 
      \- winner : Winner of the Immediate Conflict
	  \- is_suppressed : Whether instruction built should be suppressed or not
	  \- p_new_assignment : The job's new assignment
	  \- new_config_id : The configuration id that matches the new assignment
      \- p_info : The instruction send to RM.
  \Returns: X_OK or XERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RESOLVE_INSTRUCT_BuildChannelChangeInstruction(
                   _in_        XRCM_JOB_HANDLE                 job_handle,
                   _in_        RCM_JOB_FAIL_REASON			   reason,
                   _out_       RM_COMMIT_RESOLUTION_JOB_INFO   *p_info);
/*!<
  \Description: 
  \Parameters: 
      \- job_handle : 
      \- reason : 
      \- p_info : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RESOLVE_INSTRUCT_BuildStopDAInstruction(
                       _in_        XRCM_JOB_HANDLE                 job_handle,
                       _in_        RCM_JOB_FAIL_REASON			   reason,
                       _out_       RM_COMMIT_RESOLUTION_JOB_INFO   *p_info);
/*!<
	\Description: Builds an instruction that can be later passed on to RM to
	stop a DA job.
	\Parameters:
		\- job_handle : Handle of a DA job for which instruction is built.
		\- reason : See enum description
		\- p_info : The instruction built
	\Returns: X_OK or X_ERROR
	
\*===========================================================================*/
/*===========================================================================*/
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT 	
PUBFUNC XSTATUS RESOLVE_INSTRUCT_BuildStopTranscodeInstruction(
                   _in_        XRCM_JOB_HANDLE                 job_handle,
                   _in_        RCM_JOB_FAIL_REASON             reason,
                   _in_        XRCM_JOB_HANDLE                 *p_decoders_holders,
                   _in_        int                             num_of_jobs,
                   _in_        RCM_CONFLICT_TYPE               conflict_type,
                   _out_       RM_COMMIT_RESOLUTION_JOB_INFO   *p_info,
                   _out_       XBOOL                           *p_is_valid);
/*!<
  \Description: Builds an instruction that can be later passed on to RM to
                stop Transocde job
  \Parameters:
      \- job_handle : Transcode job to stop
      \- reason : The reason for the instruction (see rcm.h)
	  \- p_tuner_holders : List of recording jobs that hold decoder (not including 
	  the stopped transcoding)
	  \- num_of_jobs : The actual number of tuner decoders.
      \- p_info : The instruction built.
	  \- p_is_valid : Indicates whether the instruction is valid or not. Relevant
	  only for conflict-type  E_RCM_CONFLICT_TYPE_DECODER_IMMEDIATE_INTERNAL.
  \Returns: X_OK or X_ERROR
    
\*===========================================================================*/
/*===========================================================================*/
#endif
#ifdef XTVSER_FEATURE_STREAMING_SUPPORT
PUBFUNC XSTATUS RESOLVE_INSTRUCT_BuildStopContentStreamInstruction(
                       _in_        XRCM_JOB_HANDLE                 job_handle,
                       _in_        RCM_JOB_FAIL_REASON			   reason,
                       _out_       RM_COMMIT_RESOLUTION_JOB_INFO   *p_info);
/*!<
  \Description: Builds an instruction that can be later passed on to RM to
                stop Content stream job
  \Parameters:
      \- job_handle : Content stream job to stop
      \- reason : The reason for the instruction (see rcm.h)
	  \- p_tuner_holders : List of Content stream jobs that hold decoder (not including 
	  the stopped content streaming)
	  \- num_of_jobs : The actual number of tuner decoders.
      \- p_info : The instruction built.
	  \- p_is_valid : Indicates whether the instruction is valid or not. Relevant
	  only for conflict-type  E_RCM_CONFLICT_TYPE_DECODER_IMMEDIATE_INTERNAL.
  \Returns: X_OK or X_ERROR
\*===========================================================================*/
/*===========================================================================*/
#endif /*XTVSER_FEATURE_STREAMING_SUPPORT*/
#endif /* _RESOLVE_INSTRUCTIONS_H_ */
