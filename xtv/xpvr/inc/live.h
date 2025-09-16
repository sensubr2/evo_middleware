/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Live module include file. Revision for DualTV and HomeNetwork.

  ===========================================================================
  \File       : live.h
  \Created    : November 23, 2004 16:48:35
  \Author     : L.Rosin
  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  $History: $
\*****************************************************************************/

#ifndef _LIVE_H_
#define _LIVE_H_

#ifdef _XLIVE_P_H_
#error "delete old live module from your project!!!"
#endif

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "live_pbag.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* a playback handle */
typedef int	LIVE_HANDLE;
#define LIVE_HANDLE_ILLEGAL ((LIVE_HANDLE)0xffffffff)	/* illegal live handle value */

/* error codes */
#define LIVE_MODULE (64)
#define LIVE_ERR_PARAM_ERROR X_ERR_CREATE(LIVE_MODULE, XSTATUS_INVALID_PARAMS, "live: Bad parameters")
#define LIVE_ERR_NOT_RUNNING   X_ERR_CREATE(LIVE_MODULE, XSTATUS_CONNECTION_ISNT_USED, "live: connection is not running")


/*****************************************************************************/
/* PSC definitions, all per destination */
#define LIVE_NUM_WAITING_REQUESTS		1
#define LIVE_NUM_WAITING_RCM_REQUESTS	1
#define LIVE_NUM_QUERIED_REQUESTS		1
#define LIVE_MAX_CONFIGURED_REQUESTS	1

/* per STB */
#define LIVE_NUM_ADDITION		(1+2) /* NDSqc00136805 + NDSqc00137060 */
/*****************************************************************************/

/* maximum number of live requests */
#define LIVE_MAX_NUM_OF_HANDLES_PER_DEST \
						( LIVE_MAX_CONFIGURED_REQUESTS + \
						 MW_MAX_PENDING_XCONNECTIONS + \
						 LIVE_NUM_WAITING_REQUESTS + \
						 LIVE_NUM_WAITING_RCM_REQUESTS + \
						 LIVE_NUM_QUERIED_REQUESTS + \
						 LIVE_NUM_ADDITION )
#define LIVE_MAX_NUM_OF_HANDLES \
					( MW_MAX_DECODERS * LIVE_MAX_NUM_OF_HANDLES_PER_DEST )

/* Possible Live states (for external use) */
/* DELETE this enum after delete func. TYPE2STR_LiveState(...) from type2str.c file */
typedef enum LIVE_STATE_ {
	E_LIVE_STATE_NONE = 0,
	E_LIVE_STATE_STARTING,
	E_LIVE_STATE_RESOURCES_QUERIED,
	E_LIVE_STATE_ALLOCATED,
	E_LIVE_STATE_WAIT_CONFIG,
	E_LIVE_STATE_CONFIGURED,
	E_LIVE_STATE_WAIT_RUN,
	E_LIVE_STATE_RUN,
	E_LIVE_STATE_WAIT_STOP,
	E_LIVE_STATE_STOPPED,
	E_LIVE_STATE_LAST
} LIVE_STATE;

typedef enum LIVE_RCM_INSTRUCTION_
{
	E_LIVE_RCM_NONE,
	E_LIVE_RCM_RETRY,
	E_LIVE_RCM_SNATCH,
	E_LIVE_RCM_LAST
} LIVE_RCM_INSTRUCTION;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*===========================================================================*/
PUBFUNC XSTATUS LIVE_Init( void );
/*!<
  \Description: Initialize the Live module
  \Parameters:
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS LIVE_Term( void );
/*!<
  \Description: Terminate the Live module
  \Parameters:
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS LIVE_DebugDisplay(void);
/*!<
  \Description: Print module debug info
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS LIVE_Notify(
							_in_ E_PSC_EVENT event,
							_in_ PSC_EVENT_DATA * pEventData );
/*!<
  \Description: This function should be called by PSC to pass over
                to receive module notifications.
  \Parameters:
    \- event : event notification
    \- pEventData : pointer to data for the notifications
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS LIVE_RcmInstruction( _in_ PSC_RCM_JOB_HANDLE job_handle,
									 _in_ LIVE_RCM_INSTRUCTION instr );
/*!<
  \Description: This function should be called by RCM to pass over
                RCM instruction to Live module.
  \Parameters:
    \- job_handle : job handle
    \- instr : instruction
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS LIVE_ReceiveMessage( _in_ XMSG *pMsg );
/*!<
  \Description: This function should be called by PSC to pass over
                live messages that were receive on the PSC msg loop
  \Parameters:
      \- pMsg : pointer to the message
  \Returns: none (X_OK forever)
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS LIVE_Start(	_in_ XLOCATOR			*pSrc,
							_in_ XLOCATOR			*pDest,
							_in_ PBAG_HANDLE		hPbag,
							_out_ LIVE_HANDLE		*pLive_handle );
/*!<
  \Description:		This call will allocate the tuner for the live viewing
				request, if a tuner is available, it will configure the
				live viewing connection, if a tuner is not available,
				it will trigger the conflict resolution mechanism.
				If a live viewing request for the same destination
				already exists, the old live viewing will be terminated.
  \Parameters:
    \- pSrc		: pointer to source locator
	\- pDest	: pointer to destination locator
	\- hPbag	: pbag with Live viewing start configuration parametres
	\- pLive_handle	: pointer to live handle
  \Returns: X_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS LIVE_Stop( _in_ LIVE_HANDLE	live_handle );
/*!<
  \Description: This call is stop the live viewing.
  \Parameters:
	\- live_handle	: live handle
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

PUBFUNC XSTATUS LIVE_ConfigUpdate(XCONNECTION xconn, LIVE_HANDLE live_handle, PBAG_HANDLE pbag_handle);
/*!<
  \Description: This call updates live viewing configuration.
  \Parameters:
	\- xconn : xconnection of live
	\- live_handle : live handle to configure, if no xconn given
	\- pbag_handle : pbag handle containing configuration updates
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*\
	Get live request data
\*===========================================================================*/
/*===========================================================================*/
PUBFUNC XSTATUS LIVE_GetInfo(
							_in_ LIVE_HANDLE		live_handle,
							_out_ XLOCATOR			*pSrc,
							_out_ XLOCATOR			*pDest,
							_out_ XPVR_LIVE_CONFIG	*pLiveConfiguration,
							_out_ XBOOL		       	*pIsRunningPriorityValid,
							_out_ E_JOB_PRIORITY   	*pRunningPriority,
							_out_ XULONG            *plive_type);
/*!<
  \Description: Get Live parameters.
  \Parameters:
    \- live_handle : Live handle
    \- pSrc		: pointer to source locator
	\- pDest	: pointer to destination locator
	\- pLiveConfiguration	: pointer to Live viewing start configuration struct
	\- pIsRunningPriorityValid : pointer to IsRunningPriorityValid
	\- pRunningPriority : pointer to running priority
	\- plive_type : Type of live connection ( normal/dummy live ( for RB)

  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS LIVE_GetXcon(
							_in_	LIVE_HANDLE	live_handle,
							_out_	XCONNECTION	*pXconn );
/*!<
  \Description: Get Live XConnection.
  \Parameters:
    \- live_handle : Live handle
    \- pXconn : pointer to XConnection
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS LIVE_GetJobHandle(	_in_	LIVE_HANDLE			live_handle,
									_out_	PSC_RCM_JOB_HANDLE	*pJob_handle );

/*!<
  \Description: Get Live Job handle.
  \Parameters:
    \- live_handle : Live handle
    \- pJob_handle : pointer to Job handle
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*\
	Search for a specific live viewing request
\*===========================================================================*/
PUBFUNC XSTATUS LIVE_FindByDest( _in_ XLOCATOR		*pDest,
								 _out_ XULONG		*pNum_live_handles,
								 _out_ LIVE_HANDLE	*pLive_handle_buf );
/*!<
  \Description: Find all Live handles per this destination.
  \Parameters:
    \- pDest : pointer to destination
	\- pNum_live_handles : pointer to number of finded live handles
    \- pLive_handle_buf : pointer to result array
	  Array is allocated by the caller and its size must be at least
	  LIVE_MAX_NUM_OF_HANDLES_PER_DEST
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS LIVE_FindBySrc(
								_in_ XLOCATOR		*pSrc,
								_out_ XLONG			*pNum_live_handles,
								_out_ LIVE_HANDLE	*pLive_handle_buf );
/*!<
  \Description: Find all Live handles per this source.
  \Parameters:
    \- pSrc : pointer to source
	\- pNum_live_handles : pointer to number of finded live handles
    \- pLive_handle_buf : pointer to result array.
	  Array is allocated by the caller and its size must be at least
		LIVE_MAX_NUM_OF_HANDLES
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS LIVE_FindByConId( _in_ XCONNID   xconn_id,
                                    _out_ LIVE_HANDLE   *pLive_handle );
/*!<
  \Description: Find Live handle per this XConnection.
  \Parameters:
    \- xconn : XConnection
    \- pLive_handle : pointer Live handle
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS LIVE_FindByXcon(	_in_ XCONNECTION	xconn,
									_out_ LIVE_HANDLE	*pLive_handle );
/*!<
  \Description: Find Live handle per this XConnection.
  \Parameters:
    \- xconn : XConnection
    \- pLive_handle : pointer Live handle
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS LIVE_FindByJobHandle(	_in_ PSC_RCM_JOB_HANDLE job_handle,
										_out_ LIVE_HANDLE	*pLive_handle );
/*!<
  \Description: Find Live handle per this Job handle.
  \Parameters:
    \- job_handle : Job handle
    \- pLive_handle : pointer Live handle
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*\
	API for EPG to retrieve data from LIVE via PBAGS
\*===========================================================================*/
PUBFUNC XSTATUS LIVE_GetHandles(
								_in_ int max,
								_in_out_ LIVE_HANDLE *pBuf,
								_out_ int *pCount );
/*!<
  \Description: Get all Live handles 
  \Parameters:
    \- max : size of array ( recommended greater than or equal LIVE_MAX_NUM_OF_HANDLES )
	\- pBuf : pointer to array
    \- pCount : the real counter of filled cells of array
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS LIVE_CreateInfoBag(	_in_ LIVE_HANDLE live_handle,
									_out_ PBAG_HANDLE *pPbag_handle );
/*!<
  \Description: Create Info Bag for LIVE handle
  \Parameters:
    \- live_handle : live handle
    \- pPbag_handle : pointer to pbag handle
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS LIVE_GetContext ( _in_ XCONNECTION xcon, _out_ XUSHORT *p_context_id );
/*!<
  \Description: Get context of given xcon
  \Parameters:
    \- xcon : xconnection no
    \- p_context_id : output context
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS LIVE_SetPriority(	_in_ LIVE_HANDLE 	hLive,
									_in_ E_JOB_PRIORITY priority );

/*!<
  \Description: Set the priority when Live is running
  \Parameters:
    \- live_handle : live handle
    \- priority: live job priority
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS LIVE_SetStrategy(	_in_ LIVE_HANDLE 	hLive,
									_in_ XULONG	strategy);

/*!<
  \Description: Set the strategy when Live is running
  \Parameters:
    \- live_handle : live handle
    \- strategy: live job strategy
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS LIVE_GetStartOffsetAndPosition(
									_in_ LIVE_HANDLE		hLive,
									_out_ XPOSITION_OFFSET	*pOffsetType,
									_out_ XDURATION 		*pOffset);
/*!<
  \Description: Get the position and speed is running
  \Parameters:
	\- live_handle : live handle
	\- strategy: live job strategy
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/


PUBFUNC XSTATUS Live_SetPosition(_in_  LIVE_HANDLE live_handle,
 						_in_  XPOSITION_OFFSET pos_origin,_in_  XDURATION  pos_in_ms);

/*!<
  \Description: Set the live  position for ABR live viewing
  \Parameters:
      \- live_handle : live handle
      \- pos_origin : position origin
      \- pos_in_ms : position offset from origin, in millisecs
  \Returns: XSTATUS_OK on successful completion
        XSTATUS_ASYNCHRONOUS if the action will be performed asynchronously
        other XSTATUS value if error occured

\*===========================================================================*/


PUBFUNC XSTATUS Live_SetSpeed(_in_  LIVE_HANDLE live_handle,_in_  XLONG  speed);


/*!<
  \Description: Set the live speed for ABR live viewing
  \Parameters:
      \- live_handle : live handle
      \- speed : speed
  \Returns: XSTATUS_OK on successful completion
        XSTATUS_ASYNCHRONOUS if the action will be performed asynchronously
        other XSTATUS value if error occured

\*===========================================================================*/

PUBFUNC XSTATUS Live_GetPosition(_in_  LIVE_HANDLE live_handle,_out_  XDURATION  *pPos_in_ms);

/*!<
  \Description: Get the live  position for IP live viewing
  \Parameters:
      \- live_handle : live handle
      \- pPos_in_ms : position offset from origin, in millisecs
  \Returns: XSTATUS_OK on successful completion
        XSTATUS_ASYNCHRONOUS if the action will be performed asynchronously
        other XSTATUS value if error occured

\*===========================================================================*/

PUBFUNC XSTATUS Live_GetOffsetBasedPosition(_in_  LIVE_HANDLE live_handle,
                 _in_ XPOSITION_OFFSET from_where,_out_ XDURATION  *pPosition_in_ms);
/*!<
  \Description: Get the live  position for IP live viewing
  \Parameters:
      \- live_handle : live handle
      \- from_where: offset from which position is requested.
      \- pPos_in_ms : position offset from origin, in millisecs
  \Returns: XSTATUS_OK on successful completion
        XSTATUS_ASYNCHRONOUS if the action will be performed asynchronously
        other XSTATUS value if error occured

\*===========================================================================*/

PUBFUNC XSTATUS Live_GetSpeed(_in_  LIVE_HANDLE live_handle,_out_  XLONG*  pSpeed);


/*!<
  \Description: Get the live speed for IP live viewing
  \Parameters:
      \- live_handle : live handle
      \- pSpeed : speed
  \Returns: XSTATUS_OK on successful completion
        XSTATUS_ASYNCHRONOUS if the action will be performed asynchronously
        other XSTATUS value if error occured

\*===========================================================================*/

#ifdef XTVSER_FEATURE_FAST_CHANNEL_ZAP

/*===========================================================================*/
PUBFUNC XSTATUS LIVE_GetWaitForJobHandle(	_in_	LIVE_HANDLE			live_handle,
									_out_	PSC_RCM_JOB_HANDLE	*pJob_handle );

/*!<
  \Description: Get Live Job handle.
  \Parameters:
    \- live_handle : Live handle
    \- pJob_handle : pointer to the wait for Job handle
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/


/*===========================================================================*/	
PUBFUNC XSTATUS LIVE_FindByWaitForXcon( _in_ XCONNECTION	xconn,_in_ int max,
										_out_ LIVE_HANDLE	*pLive_handle, _out_ XUSHORT *pCount );
/*!<
  \Description: Get the Live whose wait_for_xcon matches with the given xcon
  \Parameters:
      \- xconn - the xconnection to be matched
      \- max : size of arry pointed by pLive_handle
      \- pLive_handle : pointer to result array
      \- pCount : pointer to number of finded live handles
	Array is allocated by the caller and its size must be at max

  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured

\*===========================================================================*/

/*===========================================================================*/

PUBFUNC XSTATUS LIVE_FindByWaitForJobHandle(PSC_RCM_JOB_HANDLE job_handle,_in_ int max,
									_out_ LIVE_HANDLE	*pLive_handle, _out_ XUSHORT *pCount );
/*!<
  \Description: Find Live handles waiting for this Job handle.
  \Parameters:
    \- job_handle : Job handle
    \- max : Maximum number of live handles that can be stored in pLive_handle
    \- pLive_handle : pointer to result array
    \- pCount : The no of handles    
	 Array is allocated by the caller and its size must be at least max
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/

PUBFUNC XBOOL LIVE_CanCallBeginReleasingTuner(_in_ LIVE_HANDLE Live_handle);
/*!<
  \Description: check whether this live will be able to call PscRcmBeginReleasingTuner later 
  on the job it is owning.
  \Parameters:
    \- Live_handle : Live handle
    \Returns: XTRUE if it can else return XFALSE
\*===========================================================================*/

#endif

PUBFUNC XSTATUS LIVE_SwapLiveContext(_in_ XPVR_LIVE_SWAP_INFO* p_context_first, _in_ XPVR_LIVE_SWAP_INFO* p_context_second );

/*===========================================================================*/

PUBFUNC XSTATUS LIVE_GetDecoderType(
                                    _in_ LIVE_HANDLE        hLive,
                                    _out_ XDECODER_TYPE *pDecoderType);

/*===========================================================================*/

#endif /* _LIVE_H_ */
/* EOF */

