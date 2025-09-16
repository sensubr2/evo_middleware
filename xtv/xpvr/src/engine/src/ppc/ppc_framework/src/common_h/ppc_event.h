/*********************************************************/
/*						  Events						 */
/*********************************************************/
#ifndef _PPC_EVENT_H
#define _PPC_EVENT_H

/******************************************************************************\
  \Include files
\******************************************************************************/
#include "xtvtypes.h"
#include "pbag.h"
#include "ppc.h"					/* Declares PPC public types */
#include "import_listener.h"

#include "pbag.h"

/*****************************************************************************\
  Definitions
\*****************************************************************************/


/*----------------------------------------------------------*/
/*						PPC Request events					*/
/*----------------------------------------------------------*/
typedef enum {
	PPC_REQUEST_EVENT_START_MONITORING_DOWNLOAD,
	PPC_REQUEST_EVENT_STOP_MONITORING_DOWNLOAD
} PPC_REQUEST_EVENT_CODE;

typedef struct _PPC_REQUEST_EVENT_START_MONITORING_DOWNLOAD_DATA {
	XPROGRAM_ID prog_id;
	PBAG_HANDLE pbag_handle;
	XLOCATOR	*pDest;
} PPC_REQUEST_EVENT_START_MONITORING_DOWNLOAD_DATA;

typedef struct _PPC_REQUEST_EVENT_STOP_MONITORING_DOWNLOAD_DATA {
	void *nothing;
} PPC_REQUEST_EVENT_STOP_MONITORING_DOWNLOAD_DATA;

typedef union _PPC_REQUEST_EVENT_DATA {
	PPC_REQUEST_EVENT_START_MONITORING_DOWNLOAD_DATA	monitor_download;
	PPC_REQUEST_EVENT_STOP_MONITORING_DOWNLOAD_DATA		stop_monitoring_download;
} PPC_REQUEST_EVENT_DATA;

typedef struct _PPC_REQUEST {
	PPC_MONITOR_HANDLE				monitor_handle;	/* Key */
	PPC_REQUEST_EVENT_CODE			event_code;
	PPC_REQUEST_EVENT_DATA			data;
} PPC_REQUEST_EVENT;


/*----------------------------------------------------------*/
/*						Import Listener events				*/
/*----------------------------------------------------------*/
typedef enum {
	PPC_IMPORT_LISTENER_EVENT_TRANSFER_STARTED,
	PPC_IMPORT_LISTENER_EVENT_TRANSFER_STOPPED,
	PPC_IMPORT_LISTENER_EVENT_TRANSFER_PROGRESS
} PPC_IMPORT_LISTENER_EVENT_CODE;

typedef struct _PPC_IMPORT_LISTENER_TRANSFER_STARTED_DATA {
	IMPORT_LISTENER_USER_DATA	user_data;
} PPC_IMPORT_LISTENER_TRANSFER_STARTED_DATA;

typedef struct _PPC_IMPORT_LISTENER_TRANSFER_STOPPED_DATA {
	IMPORT_LISTENER_USER_DATA	user_data;
} PPC_IMPORT_LISTENER_TRANSFER_STOPPED_DATA;

typedef struct _PPC_IMPORT_LISTENER_TRANSFER_PROGRESS_DATA {
	IMPORT_LISTENER_USER_DATA	user_data;
} PPC_IMPORT_LISTENER_TRANSFER_PROGRESS_DATA;

typedef union _PPC_IMPORT_LISTENER_EVENT_DATA {
	PPC_IMPORT_LISTENER_TRANSFER_STARTED_DATA	transfer_started;
	PPC_IMPORT_LISTENER_TRANSFER_STOPPED_DATA	transfer_stopped;
	PPC_IMPORT_LISTENER_TRANSFER_PROGRESS_DATA  transfer_progress;
} PPC_IMPORT_LISTENER_EVENT_DATA;

typedef struct _PPC_IMPORT_LISTENER_EVENT {
	XPROGRAM_ID						prog_id;		/* Key */
	PPC_IMPORT_LISTENER_EVENT_CODE	event_code;
	PPC_IMPORT_LISTENER_EVENT_DATA	data;
} PPC_IMPORT_LISTENER_EVENT;

/*----------------------------------------------------------------------------*/

PKGFUNC XSTATUS PpcEVENT_TriggerFromImportListener(PPC_IMPORT_LISTENER_EVENT event);

/*----------------------------------------------------------------------------*/

PKGFUNC XSTATUS PpcEVENT_TriggerFromRequest(PPC_REQUEST_EVENT event);

/*----------------------------------------------------------------------------*/

PKGFUNC XSTATUS PpcEVENT_GetProgramByMonitorHandle(
					PPC_MONITOR_HANDLE monitor_handle,
					XPROGRAM_ID *pProg_id);


/* Framework function - do not change. */
PKGFUNC XSTATUS PpcEVENT_StateQuery(
					PPC_STATE_QUERY state_query,
					XPROGRAM_ID prog_id,
					PBAG_HANDLE pbag_handle,
					PPC_STATE *pAnswer);


PKGFUNC XSTATUS PpcEVENT_GetTimeForReadyForPB(
					PPC_MONITOR_HANDLE monitor_handle,
					XDURATION	*readforpbinMs);


#endif
