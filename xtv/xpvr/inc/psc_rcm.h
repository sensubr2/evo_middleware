/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Play module API

  ===========================================================================
  VSS file:    $Workfile: psc_rcm.h $    $Revision: 4 $
  VSS last change:    $Author: Snovogro $    $Date: 3/30/04 6:27p $    $Modtime: 3/30/04 2:19p $

\*****************************************************************************/

#ifndef _PSC_RCM_H_
#define _PSC_RCM_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "dtune.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* error codes */
#define PSC_RCM_MODULE 49

#if defined (XTVSER_FEATURE_TRANSCODE_SUPPORT) || defined (XTVSER_FEATURE_CSTREAMING_SUPPORT)
#define XSTATUS_DECODER_FAIL 201
#define XSTATUS_WAIT_CODEC_RETRY 203
#endif

#ifdef XTVSER_FEATURE_TRANSCODE_SUPPORT
#define XSTATUS_WAIT_DISK_RETRY 202
#endif

#define PSC_RCM_ERR_NOT_FOUND   X_ERR_CREATE(PSC_RCM_MODULE, XSTATUS_NO_MATCH, "psc_rcm: no matching handle found in RCM")
#define PSC_RCM_ERR_NO_DISK   	X_ERR_CREATE(PSC_RCM_MODULE, XSTATUS_DISK_FAIL, "psc_rcm: request failed because there is no disk available")
#define PSC_RCM_ERR_RELEASING	X_ERR_CREATE(PSC_RCM_MODULE, XSTATUS_RELEASING_RESOURCES, "psc_rcm: request failed because RCM job is awaiting release")

#if defined (XTVSER_FEATURE_TRANSCODE_SUPPORT) || defined (XTVSER_FEATURE_CSTREAMING_SUPPORT)
#define PSC_RCM_ERR_NO_DECODER  X_ERR_CREATE(PSC_RCM_MODULE, XSTATUS_DECODER_FAIL, "psc_rcm: request failed because there is no decoder available")
#define PSC_RCM_ERR_WAIT_CODEC_RETRY X_ERR_CREATE(PSC_RCM_MODULE, XSTATUS_WAIT_CODEC_RETRY, "psc_rcm: wait for retry notification for CODEC" )
#endif

#ifdef XTVSER_FEATURE_TRANSCODE_SUPPORT
#define PSC_RCM_ERR_WAIT_DISK_RETRY  X_ERR_CREATE(PSC_RCM_MODULE, XSTATUS_WAIT_DISK_RETRY, "psc_rcm: wait for retry notification on disk")
#endif

typedef struct LIVE_TYPE_CHANGE_INFO_
{
	PSC_RCM_JOB_HANDLE job_handle;
	XLONG			   live_type;
}LIVE_TYPE_CHANGE_INFO;
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_Init(void);
/*!<
  \Description: Initialize module
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_Run(void);
/*!<
  \Description: Perform the initialization part that needs to be done after the catalog
				is initialized.
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_TimeArrived(void);
/*!<
  \Description: Perform the initialization part that needs to be done after there
				is time in the system.
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_Term(void);
/*!<
  \Description: Terminate module
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/

#ifdef ENABLE_LP64_SUPPORT
PUBFUNC XSTATUS PSC_RCM_ResetTimer(void);
#endif /* ENABLE_LP64_SUPPORT */

PUBFUNC XSTATUS PSC_RCM_DebugDisplay(void);
/*!<
  \Description: Print module debug info
  \Parameters:
      \- void :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_Notify(_in_  E_PSC_EVENT event,
							_in_  PSC_EVENT_DATA * pEventData);
/*!<
  \Description: Notify the module about an event
  \Parameters:
      \- event : event
      \- eventData : event data
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_ReceiveMsg (_in_  XMSG *pMsg);
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- pMsg : the message to the PSC_RCM module
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_CreateRecordJob( _in_ XPROGRAM_ID prog_id, _out_ PSC_RCM_JOB_HANDLE *pJob_handle);
/*!<
  \Description: Create a job for recording.
				Should be called for all programs in the catalog, regardless of whether they are booked for recording
  \Parameters:
      \- prog_id : program to create a job for
      \- pJob_handle : handle to the created job
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

#ifdef XTVSER_FEATURE_TRANSCODE_SUPPORT
/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_CreateTranscodeJob( _in_ XPROGRAM_ID prog_id, _out_ PSC_RCM_JOB_HANDLE *pJob_handle);
/*!<
  \Description: Create a job for transcoding.
  \Parameters:
      \- prog_id : program to create a job for
      \- pJob_handle : handle to the created job
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/
#endif

#ifdef XTVSER_FEATURE_CSTREAMING_SUPPORT
PUBFUNC XSTATUS PSC_RCM_CreateCstreamingJob( _in_ XPROGRAM_ID prog_id, _out_ PSC_RCM_JOB_HANDLE *pJob_handle);
/*!<
  \Description: Create a job for content streaming.
  \Parameters:
      \- prog_id : program to create a job for
      \- pJob_handle : handle to the created job
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/
#endif

/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_CreateLiveJob( _in_ LIVE_HANDLE live_handle, _out_ PSC_RCM_JOB_HANDLE *pJob_handle);
/*!<
  \Description: Create a job for live viewing
  \Parameters:
      \- live_handle : handle to live object to create a job for
      \- pJob_handle : handle to the created job
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/

PUBFUNC XSTATUS PSC_RCM_CreateLiveHttpStreamingJob( _in_ XLOCATOR *psrclocator, _in_ XLOCATOR *pdstlocator,
                                                _in_ XFRONTEND_TYPE frontend_type, _out_ PSC_RCM_JOB_HANDLE *pJob_handle);
/*!<
  \Description: Create a job for live to HTTP Streaming
  \Parameters:
      \- psrclocator : Source locator for the streaming
      \- pdstlocator : destination locator of the streaming
      \- frontend_type : type of front end needed for streaming
      \- pJob_handle : handle to the created job
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
PUBFUNC XSTATUS PSC_RCM_CreateRBJob( _in_ XPVR_RB_HANDLE rb_handle, _in_ XPVR_RB_CLIENT_PROFILE ClientProfile, _out_ PSC_RCM_JOB_HANDLE *pJob_handle);
#else
PUBFUNC XSTATUS PSC_RCM_CreateRBJob( _in_ XPVR_RB_HANDLE rb_handle, _out_ PSC_RCM_JOB_HANDLE *pJob_handle);
#endif

/*!<
  \Description: Create a job for review buffer
  \Parameters:
      \- rb_handle : handle to rb object to create a job for
      \- pJob_handle : handle to the created job
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_CreateDTuneJob( _in_ DTUNE_HANDLE hDTune, _out_ PSC_RCM_JOB_HANDLE *pJob_handle);
/*!<
  \Description: Create a job for review buffer
  \Parameters:
      \- hDTune : handle to DTune object to create a job for
      \- pJob_handle : handle to the created job
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_DestroyJob( _in_ PSC_RCM_JOB_HANDLE job_handle);
/*!<
  \Description: Destroy a job
  \Parameters:
      \- job_handle : handle of job to destroy
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_TransferJobOwnership(_in_ XRCM_JOB_HANDLE job_handle,
			   								 _out_ PSC_RCM_JOB_HANDLE *pNew_PscRcm_job_handle);
/*!<
  \Description: Transfer a job to PSC_RCM control
  \Parameters:
      \- job_handle : handle of job to transfer to PSC_RCM
	  \- pNew_PscRcm_job_handle: PSC_RCM_JOB_HANDLE resulting from the transfer.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_AssignTuner( _in_ PSC_RCM_JOB_HANDLE job_handle,
             				_out_ XCONNID *pXconn_id, _out_ XBOOL *pIs_wait );
/*!<
  \Description: Assign tuner for a job that requires tuner
  \Parameters:
      \- job_handle : handle of job to assign a tuner for
      \- pXconn_id : conn_id, if a tuner was allocated
      \- pIs_wait : if the request in the RCM is still waiting for allocation
  \Returns: XSTATUS_OK on successful completion
		XSTATUS_CONFLICT if tuner cannot be allocated due to conflict
		other XSTATUS value if error occured
\*===========================================================================*/

#ifdef XTVSER_FEATURE_TRANSCODE_SUPPORT
/*===========================================================================*/
PUBFUNC XSTATUS  PSC_RCM_AssignTranscodeResources( _in_ PSC_RCM_JOB_HANDLE job_handle,_out_ XCONNID *pXconn_id,_out_ XQUOTA_PART_HANDLE *pPart_handle);
/*!<
  \Description: Assign decoder and disk resources required for transcoding job.
  \Parameters:
      \- job_handle : handle of job
      \- pXconn_id : conn_id, if a decoder was allocated
      \- pPart_handle : part handle of quota if disk was allocated
  \Returns: XSTATUS_OK on successful completion
		XSTATUS_CONFLICT if tuner cannot be allocated due to conflict
		other XSTATUS value if error occured
\*===========================================================================*/
#endif

#ifdef XTVSER_FEATURE_CSTREAMING_SUPPORT
XSTATUS PSC_RCM_AssignCstreamingResources( _in_ PSC_RCM_JOB_HANDLE job_handle,_out_ XCONNID *pXconn_id );
/*!<
  \Description: Assign codec resource for content streaming job.
  \Parameters:
      \- job_handle : handle of job
      \- pXconn_id : conn_id, if a decoder was allocated
  \Returns: XSTATUS_OK on successful completion
		PSC_RCM_ERR_NO_DECODER CODEC can't be allocated at all
		PSC_RCM_ERR_WAIT_CODEC_RETRY if CODEC can't be allocated immediately but will be allocated after stopping some low priority acitvity
		other XSTATUS value if error occured
\*===========================================================================*/
#endif


/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_LiveRunningSignal( _in_ PSC_RCM_JOB_HANDLE job_handle );
/*!<
  \Description: Signal to RCM the tuner is running ( Live only )
  \Parameters:
      \- job_handle : handle of job
  \Returns: XSTATUS_OK on successful completion
		other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_AssignDisk( _in_ PSC_RCM_JOB_HANDLE job_handle, _out_ XBOOL *pIs_disk_available, _in_out_ XQUOTA_PART_HANDLE *pPart_handle );
/*!<
  \Description: Assign disk for a record job. It is assumed a tuner was already allocated for a job.
  \Parameters:
      \- job_handle : handle of job to assign disk for
      \- pIs_disk_available : whether disk was available for recording the job
      \- pPart_handle : quota part handle to assign in case PVR chooses specific quota on specific disk.
                        should be XQUOTA_PART_ILLEGAL when RCM should decide.
  \Returns: XSTATUS_OK on successful completion
		other XSTATUS value if error occured
\*===========================================================================*/

#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_SetForeground( _in_	PSC_RCM_JOB_HANDLE psc_rcm_job_handle,
                                                _in_ XBOOL is_foreground);
/*!<
  \Description: Set ForeGround property for a job.
  \Parameters:
      \- job_handle : handle of job to assign disk for
      \- is_foreground : is foreground
  \Returns: XSTATUS_OK on successful completion
		other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_SetUserPriority( _in_	PSC_RCM_JOB_HANDLE psc_rcm_job_handle,
                                                _in_ XULONG  priority);
/*!<
  \Description: Set user priority property for a job.
  \Parameters:
      \- job_handle : handle of job to assign disk for
      \- priority : use priority
  \Returns: XSTATUS_OK on successful completion
		other XSTATUS value if error occured
\*===========================================================================*/
#endif

/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_ReleaseTuner ( _in_ PSC_RCM_JOB_HANDLE job_handle);
/*!<
  \Description: Release tuner resources allocated for the job (and also disk open-credit).
  \Parameters:
      \- job_handle : handle of job to release tuner for
  \Returns: XSTATUS_OK on successful completion
		other XSTATUS value if error occured
\*===========================================================================*/

#ifdef XTVSER_FEATURE_TRANSCODE_SUPPORT
/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_ReleaseTranscodeResources( _in_ PSC_RCM_JOB_HANDLE job_handle, XBOOL is_begin);
/*!<
  \Description: Release resources allocated for the transcode job (exceprt disk reservation).
  \Parameters:
      \- job_handle : handle of job to release tuner for
      \- is_begin : is release begin/end
  \Returns: XSTATUS_OK on successful completion
		other XSTATUS value if error occured
\*===========================================================================*/
#endif

#ifdef XTVSER_FEATURE_CSTREAMING_SUPPORT
XSTATUS PSC_RCM_ReleaseCstreamingResources( _in_ PSC_RCM_JOB_HANDLE job_handle, XBOOL is_begin);
/*!<
  \Description: Release resources allocated for the content streaming job (exceprt disk reservation).
  \Parameters:
      \- job_handle : handle of job to release tuner for
      \- is_begin : is release begin/end
  \Returns: XSTATUS_OK on successful completion
		other XSTATUS value if error occured
\*===========================================================================*/
#endif


/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_ReleaseDisk ( _in_ PSC_RCM_JOB_HANDLE job_handle);
/*!<
  \Description: Release fixed disk resources allocated for the job.
  \Parameters:
      \- job_handle : handle of job to release fixed disk for
  \Returns: XSTATUS_OK on successful completion
		other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_SetPriority( _in_ PSC_RCM_JOB_HANDLE job_handle, E_JOB_PRIORITY priority );
/*!<
  \Description: set new priority of job.
  \Parameters:
      \- job_handle : handle of job
	  \- priority : new priority of job
  \Returns: XSTATUS_OK on successful completion
		other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_SetStrategy( _in_ PSC_RCM_JOB_HANDLE job_handle, XULONG strategy );
/*!<
  \Description: set new strategy of job.
  \Parameters:
      \- job_handle : handle of job
	  \- strategy : new strategy of job
  \Returns: XSTATUS_OK on successful completion
		other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_FindRecordJobByProgId( _in_ XPROGRAM_ID prog_id, _out_ PSC_RCM_JOB_HANDLE *pJob_handle);
/*!<
  \Description: Find the job of a recording program
  \Parameters:
      \- prog_id : program to search its job
      \- pJob_handle : handle to the job
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_FindRbXconnId( _in_ XPVR_RB_HANDLE rb_handle, _out_ XCONNID *pXconn_id);
/*!<
  \Description: Find the con_id of a RB. It is expected that the RB module will assign resources to the RB job, before
				this call is made.
  \Parameters:
      \- rb_handle : the review buffer to search the con_id for.
      \- pXconn_id : the con_id of the review buffer. XCONNID_ILLEGAL if there is no xcon_id for that RB.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_ComparePriority( _in_ XPROGRAM_ID prog_id1, _in_ RECORD_STATE record_state1, _in_ XPROGRAM_ID prog_id2,
             							_in_ RECORD_STATE record_state2, _out_ int *pResult);
/*!<
  \Description: Compare priorities of recording programs
  \Parameters:
      \- prog_id1 : first program to compare
      \- record_state1 : recording state of first program to compare
      \- prog_id2 : second program to compare
      \- record_state2 : recording state of second program to compare
      \- pResult : result of comaprison - 0 - if both programs are equal, <0 if prog1 < prog2, >0 if prog1 > prog2.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_GetHighestPriorityRecording( _in_ XLOCATOR *pDestination, _out_ XPROGRAM_ID *pProg_id);
/*!<
  \Description: Find the highest priority recording on a given destination
  \Parameters:
      \- pDestination : destination for searching
      \- pProg_id : id of the highest priority program
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_GetTunerId ( _in_ PSC_RCM_JOB_HANDLE job_handle, _out_ XULONG *pTuner_id);
/*!<
  \Description: Obtain the id of the tuner allocated for the job.
  \Parameters:
      \- job_handle : handle of job to get tuner id for
      \- pTuner_id : tuner id of the job, if no tuner is allocated, it will be set to 0
  \Returns: XSTATUS_OK on successful completion
		other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_GetPartHandle ( _in_ XPROGRAM_ID prog_id, _out_ XQUOTA_PART_HANDLE *pPart_handle);
/*!<
  \Description: Obtain part handle from program id.
  \Parameters:
      \- prog_id : program id.
      \- pPart_handle : part handle for the given prog id.
  \Returns: XSTATUS_OK on successful completion
		other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_ActiveSFRBExist(_in_ PSC_RCM_JOB_HANDLE psc_rcm_job_handle,
										_out_ XBOOL *is_Active_SFRB_exists);
/*!<
  \Description: Returns if current RB event booked for recording
  \Parameters:
	  \- psc_rcm_job_handle: handle to RB job
	  \- is_Active_SFRB_exists  : buffer to store SFRB status
  \Returns: XSTATUS_OK on successful completion
		other XSTATUS value if error occured
\*===========================================================================*/
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
XSTATUS PSC_RCM_FreeRecordJobs(void);

/*!<
  \Description: Free the Record jobs created
  \Parameters:

 \*===========================================================================*/

#endif
#endif /* _PSC_RCM_H_ */
