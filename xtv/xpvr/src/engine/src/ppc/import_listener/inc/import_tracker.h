#ifndef _IMPORT_TRACKER_H
#define _IMPORT_TRACKER_H

#include "xtvtypes.h"
#include "pscser_common.h"
#include "xi64api.h"

#define IMPORT_TRACKER_ERR_UNINITIALIZED			X_ERR_CREATE(_PVR_MODULE, XSTATUS_PVR_NOT_ENABLED,"")
#define IMPORT_TRACKER_ERR_TRANSFER_NOT_RUNNING		X_ERR_CREATE(_PVR_MODULE, XSTATUS_IS_CLOSED,"")
#define IMPORT_TRACKER_ERR_TRANSFER_NOT_CONNECTED	X_ERR_CREATE(_PVR_MODULE, XSTATUS_CONNECTION_ISNT_USED, "")

typedef struct _IMPORT_PROGRESS_DATA {
  XDURATION First_time_stamp;
	XDURATION	Curr_time_stamp;
	XDURATION	Prev_time_stamp;
	XI64		Curr_byte_count;
	XI64		Prev_byte_count;
	XI64		File_byte_count;
} IMPORT_PROGRESS_DATA;


PUBFUNC XSTATUS ImportTracker_Init(void);
PUBFUNC XSTATUS ImportTracker_Term(void);

PUBFUNC XSTATUS ImportTracker_Notify(
					_in_ E_PSC_EVENT event,
					_in_ PSC_EVENT_DATA *pEventData);

/* 
 * Get progress data if available. If not, pData's contents 
 * are zeroed, and XSTATUS value is set to something other 
 * than X_OK. Progress data is available until download
 * is stopped.
 */
PUBFUNC XSTATUS ImportTracker_GetProgress(
					XPROGRAM_ID prog_id,
					IMPORT_PROGRESS_DATA *pData);

PUBFUNC XSTATUS ImportTracker_GetImportBitrate(
					XPROGRAM_ID	prog_id,
					XULONG		elapsedSeconds,
					XULONG		*pBytesPerSecond,
					XULONG		*pActualElapsedSeconds);
PUBFUNC XSTATUS ImportTracker_GetTransferBitrate(
						XPROGRAM_ID	prog_id,
						XULONG		elapsedSeconds,
						XULONG		*pBytesPerSecond,
						XULONG		*pActualElapsedSeconds);

#endif
