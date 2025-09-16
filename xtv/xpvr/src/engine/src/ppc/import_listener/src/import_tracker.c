/******************************************************************************\

  Copyright (C) 2007: NDS Ltd.

  P R O P R I E T A R Y   C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted,
  or reproduced in any form or disclosed or issued to any third party

  ==============================================================================
  Module Name   	: import_tracker.c
  Originated by  	: Moshe Pfeffer
  Origination Date  : 12/2007
  ==============================================================================
  \Implementation Details: This module is responsible for monitoring downloads
  and keeping track of download progress information.

  The module uses the CATALOG property E_XCATALOG_PROP_IMPEXP_STATE_CONT to
  dicate that state of each import monitor. When the property indicates
  that a download of content is starting, a connection is made to CTM to 
  track the transfer. When the property indicates taht download of content is
  stopped, the connection to CTM is severed and the tracking data erased.
  
  Note that CTM may indicate that it is stopping it's transfer notifications
  before the property above indicates an end of transfer state. In this case,
  the tracking data is also erased.

  This module cooperates with "import_monitor" via an internal callback named
  "ImportTracker_Callback" declared in "import_tracker_package.h" and implemented
  within "import_monitor" module. Whenever an event occurs (download start, stop
  or progress), the callback is called to inform the import_monitor so that it may
  notify it's clients.

  Presently only one transfer per progId is supported. If CTM in the future is
  upgraded to support multiple transfers per progId simultaneously, this module
  will require conceptual redesign, since currently "import" and "transfer" are
  one-to-one, and this concept would change.

  Transfer Bit Rate API.

  A generic transfer bit rate API is provided, but not implemented. There is a design
  for it, but currently only the PPC needs it in a specific case and it was done there.

  Initialization & Termination. This module is needed by import_listener.
  ImportListener_Init() should be called after ImportTracker_Init.
  ImportListener_Term() should be called before ImportTracker_Term().

 \******************************************************************************/

/******************************************************************************\
  \Include files
\******************************************************************************/
/* system include files */
#include "pvr_common.h"
#include "pvr_utils.h"

/* project include files */
#include "xinfo.h"
#include "ctlg.h"
#include "impexp.h"
#include "ctm_listener.h"
#include "import_tracker.h"
#include "import_tracker_package.h"
#include "pvr.h"
#include "xutils.h"
#include "xinit_int.h"

/******************************************************************************\
  \Definitions
\******************************************************************************/

typedef struct _IMPORT_TRACKER {
	XPROGRAM_ID				prog_id;		/* Key: Only set at creation */
	CTM_LISTENER_HANDLE		listener_handle;
	CTM_TRANSFER_HANDLE		transfer_handle;
	IMPORT_PROGRESS_DATA	progress_data;
} IMPORT_TRACKER;

#define IMPORT_TRACKER_INDEX_MAX		2	/* Corresponds to maximum number of simultaneous downloads */
#define IMPORT_TRACKER_INDEX_ILLEGAL	IMPORT_TRACKER_INDEX_MAX

#ifndef UNUSED_ARG
#define UNUSED_ARG(a) {(void)(a);}
#endif
/*--------------------------------------------------------------------------*/
/***********************************************************/
/* Definitions for Debug printouts */

/* File name */
XDEBUG_DEFINE_FILE("IMPORT_TRACKER", PVR)

/******************************************************************************\
  \Constants
\******************************************************************************/


/******************************************************************************\
  \Function prototypes
\******************************************************************************/
/* --- Progress Notifications Callback --- */
PRVFUNC void				 ImportTracker_CTM_PROGRESS_NOTIFY(
								CTM_TRANSFER_HANDLE transfer_handle,
								CTM_LISTENER_PROGRESS_NOTIFY_EVENT event,
								CTM_LISTENER_NOTIFY_PARAMS_HANDLE handle);

/* --- Catalog Property Notifications --- */
PRVFUNC void				 ImportTrackerHandlePropChange(_in_  PSC_EVENT_DATA * pEventData);

/* --- ImpExp Notification Handlers --- */
PRVFUNC void				 ImportTrackerHandleContentTransferStarted(XPROGRAM_ID prog_id);
PRVFUNC void				 ImportTrackerHandleContentTransferStopped(XPROGRAM_ID prog_id);

/* --- Tracker Activation/Deactivation --- */
PRVFUNC XBOOL				 ImportTrackerConnect(XUSHORT ppc_index);
PRVFUNC void				 ImportTrackerDisconnect(XUSHORT ppc_index);
PRVFUNC XBOOL				 ImportTrackerIsConnected(XUSHORT ppc_index);

/* --- Tracker Lookup --- */
PRVFUNC XUSHORT				 ImportTrackerGetIndexByProgId(XPROGRAM_ID prog_id);

/* --- Tracker Set/Gets --- */

/* Sets */
PRVFUNC void				 ImportTrackerSetListenerHandle(
								XUSHORT ppc_index,
								CTM_LISTENER_HANDLE listener_handle);

PRVFUNC void				 ImportTrackerSetTransferHandle(
								XUSHORT ppc_index,
								CTM_TRANSFER_HANDLE transfer_handle);

PRVFUNC void				 ImportTrackerSetProgressData(
								XUSHORT ppc_index,
								IMPORT_PROGRESS_DATA *pProgressData);

PRVFUNC void				 ImportTrackerResetProgressData(
								XUSHORT ppc_index,
								IMPORT_PROGRESS_DATA *pProgressData);

PRVFUNC void				ImportTrackerClearProgressData(XUSHORT ppc_index);

/* Gets */
PRVFUNC XPROGRAM_ID			 ImportTrackerGetProgId		   (XUSHORT ppc_index);
PRVFUNC CTM_LISTENER_HANDLE	 ImportTrackerGetListenerHandle (XUSHORT ppc_index);
PRVFUNC CTM_TRANSFER_HANDLE	 ImportTrackerGetTransferHandle (XUSHORT ppc_index);
PRVFUNC IMPORT_PROGRESS_DATA ImportTrackerGetProgressData(XUSHORT ppc_index);

/*--------------------------------------------------------------------------*/

/* --- Tracker Object Creation/Destruction --- */
PRVFUNC XUSHORT				ImportTrackerCreate(XPROGRAM_ID prog_id);
PRVFUNC void				ImportTrackerDestroy(XUSHORT ppc_index);

/* --- Tracker Allocation --- */
PRVFUNC XUSHORT				ImportTrackerAllocateEntry		(XPROGRAM_ID prog_id);
PRVFUNC void				ImportTrackerDeallocateEntry	(XUSHORT ppc_index);
PRVFUNC XBOOL				ImportTrackerAllocated			(XUSHORT ppc_index);

/* --- Tracker Validation --- */
PRVFUNC XBOOL				ImportTrackerValidateIndex		(XUSHORT ppc_index);

/* ---- Tracker Module Locking ---- */
PRVFUNC XSTATUS ImportTrackerLock(void);
PRVFUNC XSTATUS ImportTrackerUnlock(void);
/*--------------------------------------------------------------------------*/
/******************************************************************************\
  \Variables
\******************************************************************************/

DEFINE_UNUSED_FUNCTION_VARIABLE_NAME;

/* Tracker Storage Pool */
IMPORT_TRACKER tracker[IMPORT_TRACKER_INDEX_MAX];

/* Tracker Active/Inactive Flag */
static XBOOL ImportTrackerActive = XFALSE;

/* Empty import progress */
static IMPORT_PROGRESS_DATA ImportProgressDataNull;

/******************************************************************************\
  \Function bodies
\******************************************************************************/

/*--------------------------------------------------------------------------*/
/*----------------------------------------------------------------------------*\
  External functions
\*----------------------------------------------------------------------------*/

PUBFUNC XSTATUS ImportTracker_Init(void)
{
	XDEBUG_DEFINE_FUNC("ImportTracker_Init")
	XSTATUS stat = X_OK;
	XUSHORT ppc_index;

	/* Initialize allocation pool. */
	for (ppc_index = 0; ppc_index < IMPORT_TRACKER_INDEX_MAX; ppc_index++)
		ImportTrackerDeallocateEntry(ppc_index);

	/* Build the "Null" Import progress data. */
  ImportProgressDataNull.First_time_stamp = XDURATION_NULL;
	ImportProgressDataNull.Curr_time_stamp = XDURATION_NULL;
	ImportProgressDataNull.Prev_time_stamp = XDURATION_NULL;
	XI64SetLong(&ImportProgressDataNull.Curr_byte_count, 0, 0);
	XI64SetLong(&ImportProgressDataNull.Prev_byte_count, 0, 0);
	XI64SetLong(&ImportProgressDataNull.File_byte_count, 0, 0);

	ImportTrackerActive = XTRUE;

	return stat;
}

/*--------------------------------------------------------------------------*/

PUBFUNC XSTATUS ImportTracker_Term(void) {
	XDEBUG_DEFINE_FUNC("ImportTracker_Term")
	XSTATUS stat = X_OK;
	XSTATUS lock_stat;
	XUSHORT ppc_index;

	lock_stat = ImportTrackerLock();
	stat	  = lock_stat;
	if (stat == X_OK) {
		/*
		 * Prevent further processing while destroying resources 
		 * and CTM listeners.
		 */
		ImportTrackerActive = XFALSE;

		for (ppc_index = 0; ppc_index < IMPORT_TRACKER_INDEX_MAX; ppc_index++) {
			if (ImportTrackerAllocated(ppc_index)) {
				ImportTrackerDestroy(ppc_index);
			}
		}
	}

	if (lock_stat == X_OK) {
		lock_stat = ImportTrackerUnlock();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

	return stat;
}

/*--------------------------------------------------------------------------*/

PUBFUNC XSTATUS ImportTracker_Notify(_in_ E_PSC_EVENT event,
									 _in_ PSC_EVENT_DATA *pEventData)
{
	XDEBUG_DEFINE_FUNC("ImportTracker_Notify")
	XSTATUS stat = X_OK;
	XSTATUS lock_stat;

	lock_stat = ImportTrackerLock();
	stat	  = lock_stat;
	if (stat == X_OK) {	
		/* Only process events if the tracker is initialized. */
		if (ImportTrackerActive) {
			switch (event) {

				case E_PSC_EVENT_CATALOG_PROP_CHANGED:
					ImportTrackerHandlePropChange(pEventData);
					break;

				default:
					break;
			}
		}
	}

	if (lock_stat == X_OK) {
		lock_stat = ImportTrackerUnlock();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

	/* Always return OK since notify mechanism can't handle any errors. */
	return X_OK;
}

/*--------------------------------------------------------------------------*/

PUBFUNC XSTATUS ImportTracker_GetProgress(
					XPROGRAM_ID prog_id, IMPORT_PROGRESS_DATA *pData)
{
	XDEBUG_DEFINE_FUNC("ImportTracker_GetProgress")
	XSTATUS stat = X_OK;
	XSTATUS lock_stat;
	XUSHORT ppc_index = IMPORT_TRACKER_INDEX_ILLEGAL;

	lock_stat = ImportTrackerLock();
	stat	  = lock_stat;

	*pData = ImportProgressDataNull;

	if (stat == X_OK) {
		/* Only return progress if download is active and connected to the tracker */
		if (ImportTrackerActive) {
			ppc_index = ImportTrackerGetIndexByProgId(prog_id);
			if (ppc_index != IMPORT_TRACKER_INDEX_ILLEGAL) {
				if (ImportTrackerIsConnected(ppc_index))
					*pData = ImportTrackerGetProgressData(ppc_index);
				else
					stat = IMPORT_TRACKER_ERR_TRANSFER_NOT_CONNECTED;
			} else {
				stat = IMPORT_TRACKER_ERR_TRANSFER_NOT_RUNNING;
			}
		} else {
			stat = IMPORT_TRACKER_ERR_UNINITIALIZED;
		}
	}

	if (lock_stat == X_OK) {
		lock_stat = ImportTrackerUnlock();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

	return stat;
}

/*--------------------------------------------------------------------------*/

PUBFUNC XSTATUS ImportTracker_GetTransferBitrate(
						XPROGRAM_ID	prog_id,
						XULONG		elapsedSeconds,
						XULONG		*pBytesPerSecond,
						XULONG		*pActualElapsedSeconds)
{
	XDEBUG_DEFINE_FUNC("ImportTracker_GetTransferBitrate")
	XDEBUG_ASSERT_ZERO("Not implemented.");
	return X_ERROR;
}

/*----------------------------------------------------------------------------*\
  Internal functions
\*----------------------------------------------------------------------------*/

/*--------------------------------------------------------------------------*/
/* Progress Notifications Callback */

PRVFUNC void ImportTracker_CTM_PROGRESS_NOTIFY(
				CTM_TRANSFER_HANDLE transfer_handle,
				CTM_LISTENER_PROGRESS_NOTIFY_EVENT event,
				CTM_LISTENER_NOTIFY_PARAMS_HANDLE handle)
{
	XDEBUG_DEFINE_FUNC("ImportTracker_CTM_PROGRESS_NOTIFY")
	XSTATUS							stat = X_OK;
	XSTATUS							lock_stat;

	XULONG							user_data;
	XUSHORT							ppc_index;
	IMPORT_PROGRESS_DATA			progress_data;
  XCHAR	curr_byte[50];
  XCHAR	prev_byte[50];
  XCHAR	file_byte[50];
	
	UNUSED_ARG(transfer_handle)

	lock_stat = ImportTrackerLock();
	stat	  = lock_stat;

	if (stat == X_OK) {
		stat  = CTM_LISTENER_GetUserData(handle, &user_data);
		ppc_index = (XUSHORT) user_data;
		/*
		 * Safety check: user_data should reference an allocated tracker.
		 */
		if (ImportTrackerValidateIndex(ppc_index)) {
			switch (event) {
			case E_CTM_LISTENER_PROGRESS_NOTIFY_EV_REPORT:
				/* 
				 * Only deliver progress reports if the tracker is active and running.
				 * During shutdown, ignore CTM progress reports.
				 */
				if (ImportTrackerActive) {
					/* Ignore stat */
					stat = CTM_LISTENER_GetCurrTimeStamp(handle,
									&progress_data.Curr_time_stamp);
					stat = CTM_LISTENER_GetPrevTimeStamp(handle,
									&progress_data.Prev_time_stamp);
					stat = CTM_LISTENER_GetCurrByteCount(handle,
									&progress_data.Curr_byte_count);
					stat = CTM_LISTENER_GetPrevByteCount(handle,
									&progress_data.Prev_byte_count);
					stat = CTM_LISTENER_GetFileByteCount(handle,
									&progress_data.File_byte_count);

          sprintf((char *)curr_byte, "%s", XI64ToChar(&(progress_data.Curr_byte_count)));
          sprintf((char *)prev_byte, "%s", XI64ToChar(&(progress_data.Prev_byte_count)));
          sprintf((char *)file_byte, "%s", XI64ToChar(&(progress_data.File_byte_count)));

          XDEBUG_HIGH_REPORT_5(0u,"Progress received: Curr ppc_time= %ld, Prev ppc_time= %ld, Curr bytes= %s, Prev bytes= %s, File bytes= %s", 
                            progress_data.Curr_time_stamp, progress_data.Prev_time_stamp, curr_byte, prev_byte, file_byte);
					ImportTrackerSetProgressData(ppc_index, &progress_data);
					ImportTracker_Callback(
						ImportTrackerGetProgId(ppc_index),
						IMPORT_TRACKER_EVENT_TRANSFER_PROGRESS);
				}
				break;

			case E_CTM_LISTENER_PROGRESS_NOTIFY_EV_STOPPED:
				/*
				 * In contrast to progress reports, allow "STOPPED" events to be processed
				 * even when ImportTrackerActive is XFALSE, so that CTM resources are
				 * freed, even while tracker is shutting down.
				 */
				ImportTrackerDisconnect(ppc_index);
				break;
			default:
				XDEBUG_ASSERT_ZERO("Unknown CTM progress listener event.");
				break;
			}
		} else {
      /* The assert is commented out since the CTM may call the callback on an invalid tracker ppc_index.
         The detach process in the CTM is asynchronous,i.e., tracker request to detach, CTM receive 
         this request and send a message to himself. Between the ppc_time CTM send the internal message 
         and handles it another callback takes place regarding this tracker ppc_index.  
      */
			/* XDEBUG_ASSERT_ZERO("Invalid tracker ppc_index from CTM"); */
      XDEBUG_CAUTION_0(0u,"Invalid tracker ppc_index from CTM");
      
		}
	}

	if (lock_stat == X_OK) {
		lock_stat = ImportTrackerUnlock();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}
	return;
}

/*--------------------------------------------------------------------------*/
/* Catalog Property Notifications */

PRVFUNC void ImportTrackerHandlePropChange(_in_  PSC_EVENT_DATA *pEventData)
{
	XDEBUG_DEFINE_FUNC("ImportTrackerHandlePropChange")
	XSTATUS					stat				= X_OK;
	XSTATUS					catalog_lock_stat	= X_ERROR;
	XSTATUS					handle_stat			= X_ERROR;
	XCATHANDLE				cat_handle			= XCATHANDLE_ILLEGAL;
	XPROGHANDLE				prog_handle			= XPROGHANDLE_ILLEGAL;
	IMPEXP_CONT_STATE		download_state		= E_IMPEXP_CONT_STATE_LAST;
  XUCHAR          temp_download_state = E_IMPEXP_CONT_STATE_LAST;
	XPROGRAM_ID				prog_id				= XPROGRAM_ID_ILLEGAL;
	switch (pEventData -> catalog_data.prop_num) {
	case E_XCATALOG_PROP_IMPEXP_STATE_CONT:
		prog_id = pEventData->catalog_data.prog_id;
		XPVR_STAT_GO( PVR_GetCatalogHandle(&cat_handle) );
		XPVR_STAT_GO( catalog_lock_stat = XCATALOG_Lock (cat_handle) );
		XPVR_STAT_GO( handle_stat = 
						XCATALOG_FindById (cat_handle, &prog_handle, prog_id) );
		XPVR_STAT_GO( XCATALOG_GetPropU8 (cat_handle, prog_handle,
			E_XCATALOG_PROP_IMPEXP_STATE_CONT, &temp_download_state) );

    download_state = (IMPEXP_CONT_STATE)temp_download_state;
    XDEBUG_HIGH_REPORT_1(0u,"download_state =%d",download_state);
		/* See: IMPEXP Content State Property state machine document. */
		switch (download_state) {
			case E_IMPEXP_CONT_STATE_IMPORTING:	/* When download started */
				ImportTrackerHandleContentTransferStarted(prog_id);
				break;

			case E_IMPEXP_CONT_STATE_STOPPED:	/* When download suspended */
				ImportTrackerHandleContentTransferStopped(prog_id);
				break;

			case E_IMPEXP_CONT_STATE_IMPORT_COMPLETE:	/* When all content downloaded. */
				ImportTrackerHandleContentTransferStopped(prog_id);
				break;
			default:
				break;
		}
		default:
			break;
	}

XPVR_EXIT_POINT;
	if (handle_stat == X_OK) {
		handle_stat = XCATALOG_FreeProgramHandle(cat_handle, prog_handle);
		XPVR_STAT_UPDATE(handle_stat);
	}
	if (catalog_lock_stat == X_OK) {
		catalog_lock_stat = XCATALOG_Unlock(cat_handle);
		XPVR_STAT_UPDATE(catalog_lock_stat);
	}
	return;
}

/*--------------------------------------------------------------------------*/
/* Tracker Event Handlers */

PRVFUNC void ImportTrackerHandleContentTransferStarted(XPROGRAM_ID prog_id)
{
	XDEBUG_DEFINE_FUNC("ImportTrackerHandleContentTransferStarted")
	XUSHORT	ppc_index;
	XBOOL isOpened;

	/* If tracker doesn't exist, create it and connect to CTM. */
	ppc_index = ImportTrackerGetIndexByProgId(prog_id);
	if (ppc_index == IMPORT_TRACKER_INDEX_ILLEGAL) {
		ppc_index = ImportTrackerCreate(prog_id);

	/* Else: If tracker exists, but not currently connected to CTM, connect it. */
	} else {
		if (!ImportTrackerIsConnected(ppc_index)) {
			isOpened = ImportTrackerConnect(ppc_index);
			if (!isOpened) {
				ImportTrackerDeallocateEntry(ppc_index);
				ppc_index = IMPORT_TRACKER_INDEX_ILLEGAL;
			}
		}
	}

	if (ppc_index != IMPORT_TRACKER_INDEX_ILLEGAL) {
		/* Notify proxy that is download starting. */
		ImportTracker_Callback(prog_id, IMPORT_TRACKER_EVENT_TRANSFER_STARTED);
	}

	return;
}

/*--------------------------------------------------------------------------*/

PRVFUNC void ImportTrackerHandleContentTransferStopped(XPROGRAM_ID prog_id)
{
	XDEBUG_DEFINE_FUNC("ImportTrackerHandleContentTransferStopped")
	XUSHORT	ppc_index;

	/*
	 * Safety check: Prevent duplicate Proxy callbacks in case property
	 * update repeated.
	 */
	ppc_index = ImportTrackerGetIndexByProgId(prog_id);
	if ( ppc_index != IMPORT_TRACKER_INDEX_ILLEGAL) {
		ImportTrackerDestroy(ppc_index);

		ImportTracker_Callback(prog_id, IMPORT_TRACKER_EVENT_TRANSFER_STOPPED);
	}

	return;
}

/*--------------------------------------------------------------------------*/
/* Tracker Activation/Deactivation */
PRVFUNC XBOOL ImportTrackerConnect(XUSHORT ppc_index)
{
	XDEBUG_DEFINE_FUNC("ImportTrackerConnect")
	/* Calling assumption: no tracker on this prog id. */

	XSTATUS								stat			= X_OK;
	XPROGRAM_ID							prog_id			= XPROGRAM_ID_ILLEGAL;
	CTM_SESSION_HANDLE					session_handle  = CTM_SESSION_HANDLE_ILLEGAL;
	CTM_TRANSFER_HANDLE					transfer_handle = CTM_TRANSFER_HANDLE_ILLEGAL;
	CTM_LISTENER_REQUEST_PARAMS_HANDLE	params_handle   = CTM_LISTENER_REQUEST_PARAMS_HANDLE_ILLEGAL;
	CTM_LISTENER_HANDLE					listener_handle = CTM_LISTENER_HANDLE_ILLEGAL;
	XBOOL								isRequestParams = XFALSE;
  XULONG byte_threshold = 0X7FFFFFF;

	int									count = 0;

	prog_id = ImportTrackerGetProgId(ppc_index);

	XPVR_STAT_GO( IMPEXP_GetProgressHandle(prog_id, &session_handle) );

	XPVR_STAT_GO( CTM_SessionFindTransferByType(
						session_handle,
						E_CTM_CONTENT_TYPE_STREAM,
						&transfer_handle, 1, &count) );

	if (count > 1) {
		XDEBUG_ASSERT_ZERO("CTM fatal: multiple transfers unexpected");
	}

	XPVR_STAT_GO( CTM_LISTENER_RequestParamsCreate(&params_handle) );
	isRequestParams = XTRUE;

	/* Change bytes threshold to 1 MB */
	byte_threshold = ( 1024 * 1024 );
	
  /* Set byte threshold */
  XPVR_STAT_GO( CTM_LISTENER_RequestParamsSetByteThreshold(params_handle, byte_threshold) );

	/* Progress report every two seconds minimum 1.5Min maximum. */
	/* Set maximum interval for notification to 1.5 Mins */
	XPVR_STAT_GO( CTM_LISTENER_RequestParamsSetMaxDuration(params_handle, 90000) );
	XPVR_STAT_GO( CTM_LISTENER_RequestParamsSetMinDuration(params_handle, 2000) );

	XPVR_STAT_GO( CTM_LISTENER_RequestParamsSetUserData(params_handle, ppc_index) );

	XPVR_STAT_GO( CTM_LISTENER_AttachProgressListener(
					transfer_handle,
					ImportTracker_CTM_PROGRESS_NOTIFY,
					params_handle,
					&listener_handle) );

	ImportTrackerSetListenerHandle(ppc_index, listener_handle);
	ImportTrackerSetTransferHandle(ppc_index, transfer_handle);
	ImportTrackerClearProgressData(ppc_index);

XPVR_EXIT_POINT;
	#ifdef XDEBUG_FLD_COMPILE_LEVEL
		switch (stat) {
			case CTM_ERR_INVALID_HANDLE:
				XDEBUG_ASSERT_ZERO(
					"Tracker Fatal: Property value E_IMPEXP_CONT_STATE_IMPORTING, "
					"but IMPEXP gave CTM session handle that CTM claims is invalid.");
				break;
			case CTM_ERR_CANT_ALLOCATE:
				XDEBUG_ASSERT_ZERO(
					"Tracker Fatal: CTM cant allocate another listener.");
				break;
			default:
				break;
		}
	#endif

	if (isRequestParams) {
		CTM_LISTENER_RequestParamsDestroy(params_handle);
	}

	return (stat == X_OK) ? XTRUE : XFALSE;
}

PRVFUNC void ImportTrackerDisconnect(XUSHORT ppc_index)
{
	XDEBUG_DEFINE_FUNC("ImportTrackerDisconnect")
	CTM_LISTENER_HANDLE listener_handle = ImportTrackerGetListenerHandle(ppc_index);

	/* Ignore stat */
	(void) CTM_LISTENER_Detach(listener_handle);
	ImportTrackerSetListenerHandle(ppc_index, CTM_LISTENER_HANDLE_ILLEGAL);
}

PRVFUNC XBOOL ImportTrackerIsConnected(XUSHORT ppc_index) {
	/* XBOOL is enum - to prevent warning must return explict value of enum */
	return (ImportTrackerGetListenerHandle(ppc_index) != CTM_LISTENER_HANDLE_ILLEGAL) ?
					XTRUE : XFALSE;
}

/*--------------------------------------------------------------------------*/
/* Tracker Lookup */

PRVFUNC XUSHORT ImportTrackerGetIndexByProgId(XPROGRAM_ID prog_id)
{
	XDEBUG_DEFINE_FUNC("ImportTrackerGetIndexByProgId")
	XUSHORT ppc_index;
	XBOOL	found = XFALSE;

	for (ppc_index = 0; ppc_index < IMPORT_TRACKER_INDEX_MAX; ppc_index++)
	{
		if (ImportTrackerAllocated(ppc_index)) {
			if (ImportTrackerGetProgId(ppc_index) == prog_id) {
				found = XTRUE;
				break;
			}
		}
	}

	if (!found)
		ppc_index = IMPORT_TRACKER_INDEX_ILLEGAL;

	return ppc_index;
}

/*--------------------------------------------------------------------------*/
/* Tracker Set/Gets */

PRVFUNC void ImportTrackerSetListenerHandle(
				XUSHORT ppc_index,
				CTM_LISTENER_HANDLE listener_handle) {
	tracker[ppc_index].listener_handle = listener_handle;
	return;
}

PRVFUNC void ImportTrackerSetTransferHandle(
				XUSHORT ppc_index,
				CTM_TRANSFER_HANDLE transfer_handle) {
	tracker[ppc_index].transfer_handle = transfer_handle;
	return;
}

PRVFUNC void ImportTrackerSetProgressData(
				XUSHORT ppc_index,
				IMPORT_PROGRESS_DATA *pProgressData) {
	/*tracker[ppc_index].progress_data = *pProgressData;*/
  tracker[ppc_index].progress_data.Curr_byte_count = pProgressData->Curr_byte_count;
  tracker[ppc_index].progress_data.Prev_byte_count = pProgressData->Prev_byte_count;
  tracker[ppc_index].progress_data.File_byte_count = pProgressData->File_byte_count;
  tracker[ppc_index].progress_data.Curr_time_stamp = pProgressData->Curr_time_stamp;
  tracker[ppc_index].progress_data.Prev_time_stamp = pProgressData->Prev_time_stamp;
  if (tracker[ppc_index].progress_data.First_time_stamp == 0)
    tracker[ppc_index].progress_data.First_time_stamp = pProgressData->Curr_time_stamp;
	return;
}

PRVFUNC void ImportTrackerResetProgressData(
				XUSHORT ppc_index,
				IMPORT_PROGRESS_DATA *pProgressData) {
	tracker[ppc_index].progress_data = *pProgressData;
	return;
}

PRVFUNC void ImportTrackerClearProgressData(XUSHORT ppc_index)
{
	static IMPORT_PROGRESS_DATA	zero;
	static XBOOL			zero_init = XFALSE;

	if (!zero_init) {
    zero.First_time_stamp = 0;
		zero.Curr_time_stamp = 0;
		zero.Prev_time_stamp = 0;
		XI64SetLong(&zero.Curr_byte_count, 0, 0);
		XI64SetLong(&zero.Prev_byte_count, 0, 0);
		XI64SetLong(&zero.File_byte_count, 0, 0);
		zero_init = XTRUE;
	}
	ImportTrackerResetProgressData(ppc_index, &zero);
}

PRVFUNC XPROGRAM_ID ImportTrackerGetProgId(XUSHORT ppc_index) {
	return tracker[ppc_index].prog_id;
}
PRVFUNC CTM_LISTENER_HANDLE ImportTrackerGetListenerHandle(XUSHORT ppc_index) {
	return tracker[ppc_index].listener_handle;
}
PRVFUNC CTM_TRANSFER_HANDLE ImportTrackerGetTransferHandle(XUSHORT ppc_index) {
	REMOVE_UNUSED_FUNCTION_WARNING(ImportTrackerGetTransferHandle);
	return tracker[ppc_index].transfer_handle;
}

PRVFUNC IMPORT_PROGRESS_DATA ImportTrackerGetProgressData(XUSHORT ppc_index) {
	return tracker[ppc_index].progress_data;
}
/*--------------------------------------------------------------------------*/

/* Tracker Object Creation/Destruction */
PRVFUNC XUSHORT ImportTrackerCreate(XPROGRAM_ID prog_id)
{
	XDEBUG_DEFINE_FUNC("ImportTrackerCreate")
	XUSHORT ppc_index;
	XBOOL	isOpened;
	ppc_index = ImportTrackerAllocateEntry(prog_id);
	if (ppc_index != IMPORT_TRACKER_INDEX_ILLEGAL) {
		isOpened = ImportTrackerConnect(ppc_index);
		if (!isOpened) {
			ImportTrackerDeallocateEntry(ppc_index);
			ppc_index = IMPORT_TRACKER_INDEX_ILLEGAL;
		}
	}
	return ppc_index;
}

PRVFUNC void ImportTrackerDestroy(XUSHORT ppc_index)
{
	XDEBUG_DEFINE_FUNC("ImportTrackerDestroy")
	if (ImportTrackerIsConnected(ppc_index)) {
		ImportTrackerDisconnect(ppc_index);
	}

	ImportTrackerDeallocateEntry(ppc_index);
}

/* Tracker Allocation */
PRVFUNC XUSHORT ImportTrackerAllocateEntry(XPROGRAM_ID prog_id)
{
	XUSHORT ppc_index;
	XBOOL	found = XFALSE;

	for (ppc_index = 0; ppc_index < IMPORT_TRACKER_INDEX_MAX; ppc_index++)
	{
		if (! ImportTrackerAllocated(ppc_index) ) {
			tracker[ppc_index].prog_id =  prog_id;
			found = XTRUE;
			break;
		}
	}

	if (!found)
		ppc_index = IMPORT_TRACKER_INDEX_ILLEGAL;

	return ppc_index;
}

PRVFUNC void ImportTrackerDeallocateEntry(XUSHORT ppc_index) {
	tracker[ppc_index].prog_id = XPROGRAM_ID_ILLEGAL;
}

	
PRVFUNC XBOOL ImportTrackerAllocated(XUSHORT ppc_index) {
	/* XBOOL is enum - to prevent warning must return explict value of enum */
	return (ImportTrackerGetProgId(ppc_index) != XPROGRAM_ID_ILLEGAL) ?
				XTRUE : XFALSE;
}

/* Tracker Validation */
PRVFUNC XBOOL ImportTrackerValidateIndex(XUSHORT ppc_index) {
	XBOOL isValid = XFALSE;
	if (ppc_index < IMPORT_TRACKER_INDEX_MAX)
		if (ImportTrackerAllocated(ppc_index))
			isValid = XTRUE;

	return isValid;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS ImportTrackerLock(void)
/*!<
  \Description: Locks the module
  \Parameters:
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("ImportTrackerLock")

	XSTATUS	stat = X_OK;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;

	/* Obtain a catalog handle. */
	if (stat == X_OK) {
        stat = PVR_GetCatalogHandle (&cat_handle);
	}
	/* Lock */
	if (stat == X_OK) {
        stat = XCATALOG_Lock (cat_handle);
	}

	if (stat != X_OK) {
		PSC_SetFatalErrorInfo (stat, (XUCHAR *)"ImportTrackerLock");
	}
	XDEBUG_ASSERT (stat == X_OK);
	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS ImportTrackerUnlock(void)
/*!<
  \Description: Unlocks the module
  \Parameters:
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("ImportTrackerUnlock")

	XSTATUS	stat = X_OK;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;

	/* Obtain a catalog handle. */
	if (stat == X_OK) {
        stat = PVR_GetCatalogHandle (&cat_handle);
	}
	/* Unlock the module data. */
	if (stat == X_OK) {
        stat = XCATALOG_Unlock (cat_handle);
	}

	if (stat != X_OK) {
		PSC_SetFatalErrorInfo (stat, (XUCHAR *)"ImportTrackerUnlock");
	}
	XDEBUG_ASSERT (stat == X_OK);
	return stat;
}
