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


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* !!! temp definition - remove after RCM is inserted */
typedef XULONG			RCM_JOB_HANDLE;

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
PUBFUNC XSTATUS PSC_RCM_Term(void);
/*!<
  \Description: Terminate module
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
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
PUBFUNC XSTATUS PSC_RCM_ReceiveMsg (_in_  XMSG *msg);
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_CreateRecordJob( _in_ XPROGRAM_ID prog_id, _out_ RCM_JOB_HANDLE *pJob_handle);
/*!<
  \Description: Create a job for recording
  \Parameters:
      \- prog_id : program to create a job for
      \- pJob_handle : handle to the created job
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_CreateLiveJob( _in_ LIVE_HANDLE live_handle, _out_ RCM_JOB_HANDLE *pJob_handle);
/*!<
  \Description: Create a job for live viewing
  \Parameters:
      \- live_handle : handle to live object to create a job for
      \- pJob_handle : handle to the created job
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_DestroyJob( _in_ RCM_JOB_HANDLE job_handle);
/*!<
  \Description: Destroy a job
  \Parameters:
      \- job_handle : handle of job to destroy
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS PSC_RCM_AssignTuner( _in_ RCM_JOB_HANDLE job_handle,
             				_out_ XCONNID *pXconn_id, _out_ XBOOL *pIs_wait );
/*!<
  \Description: Assign tuner for a live / record job
  \Parameters:
      \- job_handle : handle of job to assign a tuner for
      \- pXconn_id : conn_id, if a tuner was allocated
      \- pIs_wait : if the request in the RCM is still waiting for allocation
  \Returns: XSTATUS_OK on successful completion
		XSTATUS_CONFLICT if tuner cannot be allocated due to conflict
		other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS PSC_RCM_AssignDisk( _in_ RCM_JOB_HANDLE job_handle, _out_ XBOOL *pIs_disk_available );
/*!<
  \Description: Assign disk for a record job. It is assumed a tuner was already allocated for a job.
  \Parameters:
      \- job_handle : handle of job to assign disk for
      \- pIs_disk_available : whether disk was available for recording the job
  \Returns: XSTATUS_OK on successful completion
		other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS PSC_RCM_Release ( _in_ RCM_JOB_HANDLE job_handle);
/*!<
  \Description: Release resources allocated for the job.
  \Parameters:
      \- job_handle : handle of job to release resources for
  \Returns: XSTATUS_OK on successful completion
		other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_FindRecordJobByProgID( _in_ XPROGRAM_ID prog_id, _out_ RCM_JOB_HANDLE *pJob_handle);
/*!<
  \Description: Find the job of a recording program
  \Parameters:
      \- prog_id : program to search its job
      \- pJob_handle : handle to the job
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
PUBFUNC XSTATUS PSC_RCM_GetHighestPriorityRecording( _in_ XCONNID xconn_id, _out_ XPROGRAM_ID *pProg_id);
/*!<
  \Description: Find the highest priority recording on a given conn_id
  \Parameters:
      \- xconn_id : xconn_id for searching
      \- pProg_id : id of the highest priority program
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/


#endif /* _PSC_RCM_H_ */
