/******************************************************************************\

  Copyright (C) 2007: NDS Ltd.

  P R O P R I E T A R Y   C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted,
  or reproduced in any form or disclosed or issued to any third party

  ==============================================================================
  Module Name   	: ppc.c
  Originated by  	: Moshe Pfeffer
  Origination Date  : 12/2007
  ==============================================================================
  \Implementation Details: This module implements the PPC API for use within
  XTVServices. Primarily, this will be used by the XT37 API. It includes
  PPC Query, PPC Monitor Start and Stop, and data lookup functions (e.g. get prog id).

  Initialization & Termination. This module's PPC_Init and PPC_Term API's
  perform all the PPC module initialization and termination. The PPC
  depends on CTM, IMPEXP, CATALOG, and IMPORT_LISTENER, which should be
  initialized first and terminated last.

 \******************************************************************************/

/******************************************************************************\
  \Include files
\******************************************************************************/
#include "pvr_common.h"
#include "xtvtypes.h"
#include "pbag.h"
#include "ppc.h"
#include "ppc_event.h"
#include "ppc_source_key.h"
#include "ppc_event_key.h"
#include "ppc_logic_interface.h"
#include "ppc_pbag.h"
#ifdef XTVSER_FEATURE_PMON_ON
#include "pmon_perf.h"
#endif
/*****************************************************************************\
  Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("PPC", PVR)

/*****************************************************************/

/******************************************************************************\
  \Variables
\******************************************************************************/

/******************************************************************************\
  \Constants
\******************************************************************************/

/******************************************************************************\
  \Function prototypes
\******************************************************************************/
PRVFUNC PPC_MONITOR_HANDLE PpcGenerateMonitorHandle(void);

/******************************************************************************\
  \Function bodies
\******************************************************************************/

/**************************************************************************/

/*----------------------------------------------------------------------------*/

PUBFUNC XSTATUS PPC_Init(void)
{
	XDEBUG_DEFINE_FUNC("PPC_Init")
	/* API call to the PPC implementation */
	return PpcLogic_Initialize();
}

/*----------------------------------------------------------------------------*/

PUBFUNC XSTATUS PPC_Term(void)
{
	XDEBUG_DEFINE_FUNC("PPC_Term")
	/* API call to the PPC implementation */
	return PpcLogic_Terminate();
}

/*----------------------------------------------------------------------------*/

PUBFUNC XSTATUS PPC_StateQuery(
						PPC_STATE_QUERY state_query,
						XPROGRAM_ID prog_id,
						PBAG_HANDLE pbag_handle,
						PPC_STATE *pAnswer)
{
	XDEBUG_DEFINE_FUNC("PPC_StateQuery")
	/* Make a synchronous query to the PPC Framework */
	return PpcEVENT_StateQuery(state_query, prog_id, pbag_handle, pAnswer);
}


 

PUBFUNC XSTATUS PPC_GetTimetoReadyForPlayback (
						PPC_MONITOR_HANDLE monitor_handle,
						XDURATION 	*pbTimeInMs )
{
	XDEBUG_DEFINE_FUNC("PPC_GetTimetoReadyForPlayback")
	return PpcEVENT_GetTimeForReadyForPB(monitor_handle, pbTimeInMs);
}

/*----------------------------------------------------------------------------*/

PUBFUNC XSTATUS PPC_GetProgramByMonitorHandle(
						PPC_MONITOR_HANDLE monitor_handle,
						XPROGRAM_ID *pProg_id)
{
	XDEBUG_DEFINE_FUNC("PPC_GetProgramByMonitorHandle")
	/* Make a synchronous lookup to the PPC Framework */
	return PpcEVENT_GetProgramByMonitorHandle(monitor_handle, pProg_id);
}

/* Request APIs */
/*----------------------------------------------------------------------------*/

PUBFUNC XSTATUS PPC_StartMonitoringDownload(
					XPROGRAM_ID prog_id,
					PBAG_HANDLE pbag_handle,
					XLOCATOR *pDest,
					PPC_MONITOR_HANDLE *pMonitor_handle)
{
	XDEBUG_DEFINE_FUNC("PPC_StartMonitoringDownload")
	XSTATUS stat = X_OK;
	PPC_REQUEST_EVENT request_event;

	/*
	 * Translate the call to a PPC "REQUEST EVENT" data format.
	 * See ppc_event.h"
	 */

	request_event.event_code = PPC_REQUEST_EVENT_START_MONITORING_DOWNLOAD;

	request_event.monitor_handle  = PpcGenerateMonitorHandle();

	request_event.data.monitor_download.prog_id		= prog_id;
	request_event.data.monitor_download.pbag_handle = pbag_handle;
	request_event.data.monitor_download.pDest		= pDest;


	/* Retrieve PBAG inputs for PMON usage*/
	{
		XDURATION DesiredPlayPoint_MSec = 0; /* Position_in_ms */
		XDURATION MinPlayDuration_MSec = 0;
		XDURATION MinPlayFutureDuration_MSec = 0;
		XDURATION minDownloadDuration_ms = 0;

		PPC_PlaybackPossible_Pbag_GetAll(pbag_handle,
						XNULL,							 	/* Mode: Not used in the "logic". */
						XNULL,							 	/* Origin: only XOFFSET_START supported. */
						&DesiredPlayPoint_MSec, 			/* Position_in_ms */
						&MinPlayDuration_MSec,
						&MinPlayFutureDuration_MSec,
						&minDownloadDuration_ms) ;
	
	
	/* PMON call can be here - this function suppose to be only once */
	#ifdef XTVSER_FEATURE_PMON_ON
	PMON_PERF_PPC_MONITOR_INFO(prog_id, minDownloadDuration_ms, MinPlayDuration_MSec, MinPlayFutureDuration_MSec);
	PMON_PERF_PPC_MONITOR_SET(prog_id);
	#endif
	}	


	stat = PpcEVENT_TriggerFromRequest(request_event);

	*pMonitor_handle = request_event.monitor_handle;

	return stat;
}

/*----------------------------------------------------------------------------*/

PUBFUNC XSTATUS PPC_StopMonitoringDownload(PPC_MONITOR_HANDLE monitor_handle)
{
	XDEBUG_DEFINE_FUNC("PPC_StopMonitoringDownload")
	XSTATUS stat = X_OK;
	PPC_REQUEST_EVENT request_event;

	/*
	 * Translate the call to a PPC "REQUEST EVENT" data format.
	 * See ppc_event.h"
	 */
	request_event.event_code = PPC_REQUEST_EVENT_STOP_MONITORING_DOWNLOAD;
	request_event.monitor_handle = monitor_handle;

	stat = PpcEVENT_TriggerFromRequest(request_event);
	return stat;
}

/*----------------------------------------------------------------------------*/

PRVFUNC PPC_MONITOR_HANDLE PpcGenerateMonitorHandle(void)
{
	XDEBUG_DEFINE_FUNC("PpcGenerateMonitorHandle")
	static PPC_MONITOR_HANDLE last_monitor_handle = PPC_MONITOR_HANDLE_ILLEGAL;
	last_monitor_handle++;
	if (last_monitor_handle == PPC_MONITOR_HANDLE_ILLEGAL)
		last_monitor_handle++;

	return last_monitor_handle;
}
