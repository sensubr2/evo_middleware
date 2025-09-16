/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Live module include file. Revision for DualTV and HomeNetwork.

  ===========================================================================
  \File       : dtune.h
  \Created    : Mar 6, 2007 15:48:35
  \Author     : L.Rosin
  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  $History: $
\*****************************************************************************/

#ifndef _DTUNE_H_
#define _DTUNE_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "pscser_common.h"
#include "rcm.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*====================================================*/

/* a DTUNE handle */
typedef int	DTUNE_HANDLE;
#define DTUNE_HANDLE_ILLEGAL ((DTUNE_HANDLE)0xffffffff)	/* illegal DTUNE handle value */

/*****************************************************************************/
#define DTUNE_MAX_NUM_OF_HANDLES XPVR_MAX_DTUNE_HANDLES

typedef enum DTUNE_GET_PARAM_
{
	E_DTUNE_GET_NONE,
    E_DTUNE_GET_SOURCE,
    E_DTUNE_GET_PSOURCE,
/*	E_DTUNE_GET_REQUEST_ID, */
	E_DTUNE_GET_PRIORITY,
	E_DTUNE_GET_XCONNID,
	E_DTUNE_GET_XCONN,
    E_DTUNE_GET_PSC_RCM_JOB_HANDLE,
/*	E_DTUNE_GET_STATE, */
/*	E_DTUNE_GET_FSM_HANDLE, */
	E_DTUNE_GET_LAST
} DTUNE_GET_PARAM;

typedef enum DTUNE_RCM_INSTRUCTION_
{
	E_DTUNE_RCM_NONE,
	E_DTUNE_RCM_RETRY,
	E_DTUNE_RCM_SNATCH,
	E_DTUNE_RCM_LAST
} DTUNE_RCM_INSTRUCTION;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*===========================================================================*/
PUBFUNC XSTATUS DTUNE_Init( void );
/*!<
  \Description: Initialize the DTUNE module
  \Parameters:
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS DTUNE_Term( void );
/*!<
  \Description: Terminate the Live module
  \Parameters:
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS DTUNE_DebugDisplay(void);
/*!<
  \Description: Print module debug info
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS DTUNE_Notify( _in_ E_PSC_EVENT event, _in_ PSC_EVENT_DATA * pEventData );
/*!<
  \Description: This function should be called by PSC to pass over
                to receive module notifications.
  \Parameters:
    \- event : event notification
    \- pEventData : pointer to data for the notifications
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS DTUNE_RcmInstruction( _in_ PSC_RCM_JOB_HANDLE job_handle,
									 _in_ DTUNE_RCM_INSTRUCTION instr );
/*!<
  \Description: This function should be called by RCM to pass over
                RCM instruction to DTUNE module.
  \Parameters:
    \- job_handle : job handle
    \- instr : instruction
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS DTUNE_ReceiveMessage( _in_ XMSG *pMsg );
/*!<
  \Description: This function should be called by PSC to pass over
                DTUNE messages that were receive on the PSC msg loop
  \Parameters:
      \- pMsg : pointer to the message
  \Returns: none (X_OK forever)
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS DTUNE_Start( _in_ XLOCATOR		*pSrc,
							_in_ E_JOB_PRIORITY	priority,
							_out_ DTUNE_HANDLE	*pDTune_handle );
/*!<
  \Description:		This call will allocate the tuner for the DTUNE
				request, if a tuner is available, it will configure the
				DTUNE connection, if a tuner is not available,
				it will trigger the conflict resolution mechanism.
  \Parameters:
    \- pSrc				: pointer to source locator
	\- priority			: priority
	\- pDTune_handle	: pointer to DTUNE handle
  \Returns: X_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS DTUNE_Stop( _in_ DTUNE_HANDLE hDTune );
/*!<
  \Description: This call is stop the live viewing.
  \Parameters:
	\- hDTune	: DTUNE handle
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*\
	Search for a specific DTUNE request
\*===========================================================================*/
/*===========================================================================*/
PUBFUNC XSTATUS DTUNE_FindByXcon(	_in_ XCONNECTION	xconn,
									_out_ DTUNE_HANDLE	*pDTune_handle );
/*!<
  \Description: Find Live handle per this XConnection.
  \Parameters:
    \- xconn : XConnection
    \- pDTune_handle : pointer DTUNE handle
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*\
	Get dtune request data
\*===========================================================================*/
/*===========================================================================*/
PUBFUNC XSTATUS DTUNE_GetInfo(	_in_ DTUNE_HANDLE		hDTune,
								_in_ DTUNE_GET_PARAM	param,
								_in_out_ size_t			*pSize_of_result,
								_out_ void				*pResult );
/*!<
  \Description: Get XSI parameters.
  \Parameters:
    \- hDTune : DTUNE handle
    \- param : index of requested parameter
	\- pSize_of_result : in -- size of buffer pResult, out -- realy size of result
    \- pResult	: pointer to result
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*\
	Set XSI request data
\*===========================================================================*/
/*===========================================================================*/
PUBFUNC XSTATUS DTUNE_SetPriority(	_in_ DTUNE_HANDLE	hDTune,
									_in_ E_JOB_PRIORITY	priority );
/*!<
  \Description: Set DTUNE priority.
  \Parameters:
    \- hDTune : DTUNE handle
    \- priority : new priority
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*\
	API for EPG to retrieve data from DTUNE via PBAGS
\*===========================================================================*/
PUBFUNC XSTATUS DTUNE_GetHandles(
								_in_ int max,
								_in_out_ DTUNE_HANDLE *pBuf,
								_out_ int *pCount );
/*!<
  \Description: Get all DTUNE handles 
  \Parameters:
    \- max : size of array ( recommended greater than or equal DTUNE_MAX_NUM_OF_HANDLES )
	\- pBuf : pointer to array
    \- pCount : the real counter of filled cells of array
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS DTUNE_CreateInfoBag( _in_ DTUNE_HANDLE dtune_handle,
									_out_ PBAG_HANDLE *pPbag_handle );
/*!<
  \Description: Create Info Bag for dtune handle
  \Parameters:
    \- dtune_handle : dtune handle
    \- pPbag_handle : pointer to pbag handle
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
#endif /* _DTUNE_H_ */
/* EOF */

