#ifndef _XPVR_BDL_TYPES_H_
#define _XPVR_BDL_TYPES_H_

#include "chunk_stat.h"

#define XPVR_BDL_HANDLE_INVALID 0
#define XPVR_BDL_MAX_HANDLE_NUMBER		(0x7FFFFFFF)	/* The max size of the XFC_HANDLE number(31 bit) */

/* maximal number of CE's in a TE */
#define XPVR_BDL_MAX_CE_NUMBER 	1

/* maximal number of simultaneous TE recording requests */
#define XPVR_BDL_MAX_TE_NUMBER  4


typedef XULONG XPVR_BDL_HANDLE;

typedef enum _XPVR_BDL_CE_AV_CONTENT_STATUS
{
    XPVR_BDL_CE_AV_CONTENT_STATUS_INVALID = 0,  /*!< @brief Invalid value (don't use it)*/  
    XPVR_BDL_CE_AV_CONTENT_STATUS_STARTING,    /*!< @brief  Sent XPVR_BDL_UPDATE_CE_ADD request, wait for callback  */
    XPVR_BDL_CE_AV_CONTENT_STATUS_STARTED,    /*!< @brief The CE was allocated a space on disk successfully */
    XPVR_BDL_CE_AV_CONTENT_STATUS_COMPLETED,    /*!< @brief The CE was completely recorded successfully */
	XPVR_BDL_CE_AV_CONTENT_STATUS_STOPPING,     /*!< @brief Sent XPVR_BDL_UPDATE_CE_REMOVE request, wait for callback */
    XPVR_BDL_CE_AV_CONTENT_STATUS_STOPPED,      /*!< @brief The CE is no longer being recorded, as per client request */
    XPVR_BDL_CE_AV_CONTENT_STATUS_ERROR,        /*!< @brief an error has occurred that prevents recording the CE */
    XPVR_BDL_CE_AV_CONTENT_STATUS_LAST          /*!< @brief Last value (don't use it) */

} XPVR_BDL_CE_AV_CONTENT_STATUS;


typedef enum _XPVR_BDL_UPDATE_CE   
{
    XPVR_BDL_UPDATE_CE_INVALID = 0, /*!< @brief Invalid value (don't use it)*/  
    XPVR_BDL_UPDATE_CE_ADD,         /*!< @brief Add the CE to the list of CEs to record */
    XPVR_BDL_UPDATE_CE_REMOVE,      /*!< @brief Remove the CE from the list of CEs to record */
    XPVR_BDL_UPDATE_CE_LAST         /*!< @brief Last value (don't use it)*/

} XPVR_BDL_UPDATE_CE;


typedef enum _XPVR_BDL_STATUS
{
    XPVR_BDL_STATUS_OK = 0,
    XPVR_BDL_STATUS_ERROR
} XPVR_BDL_STATUS;

/* actions for management of BDLM<->XPVR sessions, sent by XPVR */
typedef enum _XPVR_BDLMGR_SESSION_ACTION {
	XPVR_BDLMGR_SESSION_ACTION_NONE = 0,
		XPVR_BDLMGR_SESSION_ACTION_PREPARE,
		XPVR_BDLMGR_SESSION_ACTION_FAIL,
		XPVR_BDLMGR_SESSION_ACTION_OPEN,
		XPVR_BDLMGR_SESSION_ACTION_CLOSE,
		XPVR_BDLMGR_SESSION_ACTION_SUSPEND,
		XPVR_BDLMGR_SESSION_ACTION_RESUME,
		XPVR_BDLMGR_SESSION_ACTION_LAST
} XPVR_BDLMGR_SESSION_ACTION;


/* notifications for management of BDLM<->XPVR sessions, 
sent by BDLM/kept for tracking by XPVR */
typedef enum _XPVR_BDLMGR_SESSION_STATUS {
	XPVR_BDLMGR_SESSION_STATUS_NONE = 0,
		XPVR_BDLMGR_SESSION_STATUS_PREPARED, /* XPVR keeps when sent "prepare session" request to BDLM - sync */
		XPVR_BDLMGR_SESSION_STATUS_OPENED, /* XPVR keeps when sent "open session" request to BDLM - sync */
		XPVR_BDLMGR_SESSION_STATUS_CLOSING, /* XPVR keeps when sent "close session" request to BDLM - async */
		XPVR_BDLMGR_SESSION_STATUS_CLOSED, /* XPVR got "closed session" notif. from BDLM */
		XPVR_BDLMGR_SESSION_STATUS_ENDED, /* XPVR got "ended session" notif. from BDLM */
		XPVR_BDLMGR_SESSION_STATUS_SUSPENDED, /* XPVR keeps when sent "suspend session" request to BDLM */
		XPVR_BDLMGR_SESSION_STATUS_RESUMED, /* XPVR keeps when sent "resume session" request to BDLM */
		XPVR_BDLMGR_SESSION_STATUS_LAST
} XPVR_BDLMGR_SESSION_STATUS;



/* final recording status of CE */
typedef enum _XPVR_BDLMGR_CE_RECORDING_STATUS {
	XPVR_BDLMGR_CE_RECORDING_STATUS_NONE = 0,
		XPVR_BDLMGR_CE_RECORDING_STATUS_SUCCESSFUL,
		XPVR_BDLMGR_CE_RECORDING_STATUS_PARTIAL,
		XPVR_BDLMGR_CE_RECORDING_STATUS_FAILED,
		XPVR_BDLMGR_CE_RECORDING_STATUS_SUSPENDED,
		XPVR_BDLMGR_CE_RECORDING_STATUS_LAST
} XPVR_BDLMGR_CE_RECORDING_STATUS;



/* callback function to MS for notifying that the session was opened or closed */
typedef void (*XPVRNFY_MS_SessionNfy)(XPVR_BDL_HANDLE    handle,
				   XBOOL              is_opened,
				   void*              p_user_data,
				   XPVR_BDL_STATUS    status);

/* callback function to MS for updating that a cid should be added/removed
   from the list of CIDs to be recorded */
/* NOTE: file_name and file_size are valid only in ADD operation,
   and should be NULL otherwise */
typedef void (*XPVRNFY_MS_ContentEventUpdate)(XPVR_BDL_HANDLE     handle,
					   XULONG              cid,
					   void*               p_user_data,
					   XPVR_BDL_UPDATE_CE  update_operation,
					   XI64                *file_size,
					   XUCHAR                *file_name);

#endif /* _XPVR_BDL_TYPES_H_ */
