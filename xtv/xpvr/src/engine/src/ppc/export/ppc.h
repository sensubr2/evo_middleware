/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: PPC Interface include file
			This file for use by XTVServices to operate PPC functionality

  ===========================================================================
  \File       : ppc.h
  \Created    : Dec 18, 2007
  \Author     : M.Pfeffer
  ===========================================================================
  \*****************************************************************************/
#ifndef _PPC_H
#define _PPC_H
#include "pvr_common.h"
#include "pbag.h"

/* TEMP */
#define _PPC_MODULE (5678)

/** @brief PPC could not allocate an object for the request */
#define PPC_ERR_CANT_ALLOCATE		X_ERR_CREATE(_PPC_MODULE,XSTATUS_LIST_FULL,"")
/** @brief Feature not implemented */
#define PPC_ERR_NOT_IMPLEMENTED		X_ERR_CREATE(_PPC_MODULE,XSTATUS_NOT_SUPPORTED,"")
/** @brief Illegal handle used as a parameter */
#define PPC_ERR_INVALID_HANDLE		X_ERR_CREATE(_PPC_MODULE,XSTATUS_INVALID_HANDLE,"")
/** @brief Invalid values given to function parameter, which breaks some condition */
#define PPC_ERR_INVALID_PARAMS		X_ERR_CREATE(_PPC_MODULE,XSTATUS_INVALID_PARAMS,"")
/** @brief Program not appropriate for PPC */
//#define PPC_ERR_PROGRAM_NOT_SUPPORTED	X_ERR_CREATE(_PPC_MODULE,XSTATUS_PROGRAM_NOT_SUPPORTED,"")
#define PPC_ERR_PROGRAM_NOT_SUPPORTED	X_ERR_CREATE(_PPC_MODULE,XSTATUS_INVALID_PARAMS,"")
/** @brief Program does not exist */
#define PPC_ERR_NO_SUCH_PROG		X_ERR_CREATE(_PPC_MODULE,XSTATUS_NO_SUCH_PROG,"")
/** @brief Requested entity not found */
#define PPC_ERR_NO_MATCH			X_ERR_CREATE(_PPC_MODULE,XSTATUS_NO_MATCH, "")

/** @brief Handle that identifies a PPC monitoring session */
typedef XUSHORT PPC_MONITOR_HANDLE;
#define PPC_MONITOR_HANDLE_ILLEGAL 0

/** @brief PPC State Queries.
State queries can be made on any program or download supported by the PPC
@see PPC_StateQuery
*/
typedef enum _PPC_STATE_QUERY {
	PPC_STATE_QUERY_ILLEGAL,
	PPC_STATE_QUERY_ENOUGH_CONTENT_TO_PLAY,
	PPC_STATE_QUERY_LAST
} PPC_STATE_QUERY;

/** @brief PPC States
Value indicating the PPC result
@see PPC_StateQuery
*/
typedef enum _PPC_STATE {
	PPC_STATE_ILLEGAL,
	PPC_STATE_ENOUGH_CONTENT,
	PPC_STATE_NOT_ENOUGH_CONTENT,
	PPC_STATE_PRE_T0,
	PPC_STATE_PRE_TR,
	PPC_STATE_LAST
} PPC_STATE;

/* Module control */

/*===========================================================================*/
/**
	@brief Initialize the PPC.

	@return XSTATUS_OK Upon successful completion.
	@return Other XSTATUS values if an error occurred.

	@pre CTM, ImpExp, Import Tracker, and Import Listener need to be initialized first.
*/
PUBFUNC XSTATUS PPC_Init(void);

/*===========================================================================*/
/**
	@brief Terminate the PPC.

	@return XSTATUS_OK Upon successful completion.
	@return Other XSTATUS values if an error occurred.

	@pre CTM, ImpExp, Import Tracker and Import Listener should be terminated after.
*/
PUBFUNC XSTATUS PPC_Term(void);

/* Information APIs */
/*===========================================================================*/
/**
	@brief Query the PPC State of a program.

	State queries can only be made about PDL-related programs (those which are
	progressively downloaded or imported.)

	@param[in] state_query State query being made about a program.
	@param[in] prog_id The program to be examined.
	@param[in] pbag_handle Parameter bag for configuring the state query
	@param[out] pState State of the PPC for the program.
	@return XSTATUS_OK Upon successful completion.
	@return PPC_ERR_NO_SUCH_PROG Program not found
	@return PPC_ERR_PROGRAM_NOT_SUPPORTED Program not supported by PPC
	@return Other XSTATUS values if an error occurred.

	@pre Caller has set required values in the parameter bag.

	Optional parameters:
		None
*/
PUBFUNC XSTATUS PPC_StateQuery(PPC_STATE_QUERY state_query, XPROGRAM_ID prog_id, PBAG_HANDLE pbag_handle, PPC_STATE *pState);


/*===========================================================================*/
/**
	@brief Query approximate time of playback notifications.


	@param[in] monitor_handle Handle for which program id is requested.
	@param[out] pbTimeInMs Time of playback notification in Milli seconds.
	@return XSTATUS_OK Upon successful completion.
	@return Other XSTATUS values if an error occurred.


	Optional parameters:
		None
*/

PUBFUNC XSTATUS PPC_GetTimetoReadyForPlayback (
						PPC_MONITOR_HANDLE monitor_handle,
						XDURATION 	*pbTimeInMs );



/*===========================================================================*/
/**
	@brief Look up the Program Id associated with a PPC handle.

	@param[in] monitor_handle Handle for which program id is requested.
	@param[out] pProg_id The associated program.
	@return XSTATUS_OK Upon successful completion.
	@return PPC_ERR_INVALID_HANDLE Handle not valid
	@return Other XSTATUS values if an error occurred.

*/
PUBFUNC XSTATUS PPC_GetProgramByMonitorHandle(PPC_MONITOR_HANDLE monitor_handle, XPROGRAM_ID *pProg_id);

/* Request APIs */
/*===========================================================================*/
/**
	@brief Register a Progressive Playback Control Progress Monitor.

	Progress monitors can only be registered for PDL programs.

	@param[in] prog_id Program to monitor.
	@param[in] pbag_handle Parameter bag for configuring the monitor.
	@param[in] pdest Destination locator associated with the requesting EPG.
	@param[out] pMonitor_handle Unique handle to identify the monitor.
	@return XSTATUS_OK Upon successful completion.
	@return PPC_ERR_CANT_ALLOCATE Monitor could not be added
	@return Other XSTATUS values if an error occurred.

	@pre Caller has set required values in the parameter bag.

	Optional parameters:
		none

*/
PUBFUNC XSTATUS PPC_StartMonitoringDownload(
					XPROGRAM_ID prog_id,
					PBAG_HANDLE pbag_handle,
					XLOCATOR *pDest,
					PPC_MONITOR_HANDLE *pMonitor_handle);

/*===========================================================================*/
/**
	@brief Release a monitor.

	@param[in] monitor_handle Handle to the monitor to stop.
	@return XSTATUS_OK Upon successful completion.
	@return PPC_ERR_INVALID_HANDLE In case the monitor handle is invalid
	@return Other XSTATUS values if an error occurred.
*/
PUBFUNC XSTATUS PPC_StopMonitoringDownload(PPC_MONITOR_HANDLE monitor_handle);
#endif
