/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: ppvman.c $    $Revision: 18 $
  VSS last change:    $Author: Sarmon $    $Date: 7/12/04 6:43p $    $Modtime: 7/12/04 12:03p $

\*****************************************************************************/

/******************************************************************************\
  \Include Files
\******************************************************************************/

/* project include files */
#include "xdebug_ng.h" 
#include "catalog_common.h"
#include "xsetup.h"
#include "xutils.h"
#include "xinit_int.h"
#include "xdb.h"
#include "xca.h"
#include "ppvman.h"
#include "type2str.h"
#include "mil_xtv_xcatalog_milestones.h"
#include "mil_debug_api.h"
#include "rental_expiry.h"



/******************************************************************************\
  \Definitions
\******************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, CTLG)

/*****************************************************************************/
/* PPV event status flags */

typedef enum PPVMAN_FLAGS_ {
	E_PPVMAN_FLAGS_VIEWED = 0,     /* Whether event is viewed */
	E_PPVMAN_FLAGS_CANCELLED,      /* Whether event was cancelled */
	E_PPVMAN_FLAGS_VALID,          /* Whether event is valid */
	E_PPVMAN_FLAGS_CA_INITIALIZED  /* Whether event data was updated from card */
} PPVMAN_FLAGS;

#define PPVMAN_FLAGS_IS_VIEWED(val)   		X_IS_BIT_SET(val, E_PPVMAN_FLAGS_VIEWED)
#define PPVMAN_FLAGS_IS_CANCELLED(val)   	X_IS_BIT_SET(val, E_PPVMAN_FLAGS_CANCELLED)
#define PPVMAN_FLAGS_IS_VALID(val)   		X_IS_BIT_SET(val, E_PPVMAN_FLAGS_VALID)
#define PPVMAN_FLAGS_IS_CA_INITIALIZED(val)   		X_IS_BIT_SET(val, E_PPVMAN_FLAGS_CA_INITIALIZED)

#define PPVMAN_FLAGS_SET_VIEWED(val)   		X_SET_BIT(val, E_PPVMAN_FLAGS_VIEWED)
#define PPVMAN_FLAGS_SET_CANCELLED(val)   	X_SET_BIT(val, E_PPVMAN_FLAGS_CANCELLED)
#define PPVMAN_FLAGS_SET_VALID(val)   		X_SET_BIT(val, E_PPVMAN_FLAGS_VALID)
#define PPVMAN_FLAGS_SET_CA_INITIALIZED(val)   		X_SET_BIT(val, E_PPVMAN_FLAGS_CA_INITIALIZED)

#define PPVMAN_FLAGS_CLR_VIEWED(val)   		X_CLR_BIT(val, E_PPVMAN_FLAGS_VIEWED)
#define PPVMAN_FLAGS_CLR_CANCELLED(val)   	X_CLR_BIT(val, E_PPVMAN_FLAGS_CANCELLED)
#define PPVMAN_FLAGS_CLR_VALID(val)   		X_CLR_BIT(val, E_PPVMAN_FLAGS_VALID)
#define PPVMAN_FLAGS_CLR_CA_INITIALIZED(val)   		X_CLR_BIT(val, E_PPVMAN_FLAGS_CA_INITIALIZED)


/*****************************************************************************/

enum _indexes {
    NDX_PPVMAN = 0
};

enum _tables {
    TBL_PPVMAN = 0
};

/* maximum items in ppv manager db */
#define PPVMAN_MAX_ITEMS 100
#define PPVMAN_DB_MAX_CURSORS		3			/*maximum cursors of ppvman db*/
#define PPVMAN_DB_MAX_INDEXES			(PPVMAN_DB_MAX_CURSORS) /*maximum number of indexes*/
#define PPVMAN_DB_MAX_CLIENTS			1			/*maximum clients of ppvman db*/

#define PPVMAN_LIST_MAX_NAME_SIZE 	8

#define XPPVMAN_DB_CURSOR_CAST (XDB_CURSOR *)db_cursor


/*****************************************************************************/

/* Position of next item in msg payload */
#define MSG_NEXT_ITEM	info.l[0]

/* Number of items when msg was sent (if it changed then we restart checking). */
#define MSG_NUM_ITEMS	info.l[1]

/* Delay between update msg and starting test (in milli seconds) */
#define UPDATE_DELAY (5 * MILI_PER_SEC)


/******************************************************************************\
  \Constants
\******************************************************************************/


/******************************************************************************\
  \Variables
\******************************************************************************/

static XDB_PROP Props[] = {
        { E_PPVMAN_P_PROP_ID,						XDB_PROP_ULONG | XDB_PROP_PRIMARY | XDB_PROP_SEQ,   1 },
        { E_PPVMAN_P_PROP_SERV_DATA,				XDB_PROP_CHAR | XDB_PROP_PRIMARY, XCA_SERV_DATA_MAX_LEN },
        { E_PPVMAN_P_PROP_SERV_DATA_LENGTH,		   	XDB_PROP_USHORT  | XDB_PROP_PRIMARY, 1 },
        { E_PPVMAN_P_PROP_EXPIRATION_TIME,			XDB_PROP_ULONG  | XDB_PROP_PRIMARY, 1 },
        { E_PPVMAN_P_PROP_EVENT_STATUS,				XDB_PROP_ULONG  | XDB_PROP_PRIMARY, 1 },
        { E_PPVMAN_P_PROP_PROGRAM_COUNT,			XDB_PROP_USHORT  | XDB_PROP_PRIMARY, 1 },
#if ((defined (XTV_PROJECT_GETSD_PVR)) || (defined (DBS_SDPVR_XTV_ROLLFORWARD_SUPPORT)))        
		{ E_PPVMAN_P_PROP_GMT_CORRECTED_GP,			XDB_PROP_ULONG  | XDB_PROP_PRIMARY, 1 },        	
#endif         
        { E_PPVMAN_P_PROP_RESERVED_1,				XDB_PROP_ULONG  | XDB_PROP_PRIMARY, 1 },
        { E_PPVMAN_P_PROP_RESERVED_2,				XDB_PROP_ULONG  | XDB_PROP_PRIMARY, 1 },
        { E_PPVMAN_P_PROP_RESERVED_3,				XDB_PROP_ULONG  | XDB_PROP_PRIMARY, 1 },
		{ E_PPVMAN_P_PROP_NULLMAP,					XDB_PROP_ULONG | XDB_PROP_NULLMAP | XDB_PROP_PRIMARY,	1 }
};

static XDB_INDEX_INIT IndexInit[PPVMAN_DB_MAX_INDEXES];

static XDB_TABLE_INIT TblInit[] = {
    {
        TBL_PPVMAN,      		// XUSHORT      index;

#if ((defined (XTV_PROJECT_GETSD_PVR)) || (defined (DBS_SDPVR_XTV_ROLLFORWARD_SUPPORT)))        
        2,              		// XULONG       schema;
#else
        1,                      // XULONG       schema;
#endif /* XTV_PROJECT_GETSD_PVR */
      
        PPVMAN_DB_FILE_NAME,  	// XCHAR[32]    filename;
        XELEMENTS(Props),  		// XUCHAR       num_props;
        Props,          		// TBL_PROP     *props;
        PPVMAN_MAX_ITEMS,		// XSHORT       max_records;
        PPVMAN_MAX_ITEMS,       // XSHORT       max_cached - all items are cached since this is a small table.
		0,
        5,               		// XUCHAR       max_listeners;
		XTRUE ,                  // XBOOL		is_use_backup;
		 XDB_TYPE_FLAT
    }
};

static XDB_INIT DbInit    = {
        XDB_PPVMAN,        	// XUSHORT      id;
        0,                  // XULONG       version;
        TblInit,           // TBL_INIT     *db_inits;
        XELEMENTS(TblInit),   // XUSHORT      num_tables;
        IndexInit,         // INDEX_INIT   *index_inits;
        XELEMENTS(IndexInit), // XUSHORT      num_indexes;
        PPVMAN_DB_MAX_CURSORS,					// XUSHORT      num_cursors;
        PPVMAN_DB_MAX_CLIENTS,					// XUSHORT      num_clients;
        NULL,               // TRANS_INIT   trans_init;
        5000,               // XLONG        max_lock_milli;
        3000               // XLONG        flush_milli; !!!
};

typedef struct _XPPVMAN_ENTRY
{
	XPPVMAN_LIST_HANDLE ppvman_list_handle;
	XUCHAR name [PPVMAN_LIST_MAX_NAME_SIZE];
}XPPVMAN_ENTRY;

/* DB client and cursor */
static PPV_DB_CLIENT PpvManDbClient = XNULL;
static XPPVMAN_LIST_HANDLE PpvManDbCursor = XNULL;

/* Timer for delaying update */
static ALARM_REL PpvManUpdateTimer;

static XBOOL PpvmanIsChanged = XFALSE;
static void	*ppvman_db_sem = NULL;		// semaphore for access to ppvman globals
static XPPVMAN_ENTRY open_ppvmanLists[PPVMAN_DB_MAX_INDEXES];
static XBOOL IndexFreeList[PPVMAN_DB_MAX_INDEXES];
#ifdef XTVSER_FEATURE_EXTERNAL_DRIVE_PLAYABILITY
static XBOOL IsCACompatible;
#endif



/******************************************************************************\
  \Functions prototypes
\******************************************************************************/

PRVFUNC XSTATUS PpvManHandlePpvUpdateMsg (XMSG *msg);
PRVFUNC XSTATUS PpvManHandleCheckNextMsg (XMSG *msg);
PRVFUNC XSTATUS PpvManSendCheckNextMsg (XULONG indx);
PRVFUNC XSTATUS PpvManUpdateTimerCallback (ALARM_REL *alarm);
PRVFUNC XSTATUS PpvManUpdateEvent (XPPVMAN_LIST_HANDLE ppvman_list_handle, PPVMAN_HANDLE ppvManHandle);
PRVFUNC XSTATUS PpvManFindByCaHandle (XPPVMAN_LIST_HANDLE ppvman_list_handle,XCA_HANDLE_TYPE xcaHandle, PPVMAN_HANDLE *ppvManHandle);
PRVFUNC XSTATUS PpvManAddExistingProgram (XPPVMAN_LIST_HANDLE ppvman_list_handle, PPVMAN_HANDLE ppvManHandle);
PRVFUNC XSTATUS PpvManRemoveProgram (XPPVMAN_LIST_HANDLE ppvman_list_handle, PPVMAN_HANDLE ppvManHandle);
PRVFUNC XSTATUS PpvManRemoveEntry (XPPVMAN_LIST_HANDLE ppvman_list_handle, PPVMAN_HANDLE ppvManHandle);
PRVFUNC XSTATUS PpvManAddNewProgram (XPPVMAN_LIST_HANDLE ppvman_list_handle, XCA_HANDLE_TYPE xcaHandle, PPVMAN_HANDLE *ppvManHandle);
PRVFUNC XSTATUS PpvManActualRemove (XPPVMAN_LIST_HANDLE ppvman_list_handle, PPVMAN_HANDLE ppvManHandle);
PRVFUNC XSTATUS PpvManIsCaInitialized (XPPVMAN_LIST_HANDLE ppvman_list_handle,  _in_ PPVMAN_HANDLE ppvManHandle, _out_ XBOOL *isCaInitialized );
PRVFUNC XSTATUS PpvManDisplayItem (XPPVMAN_LIST_HANDLE ppvman_list_handle, PPVMAN_HANDLE ppvManHandle);
PRVFUNC XSTATUS PPVMAN_Prepare (void);
PRVFUNC XSTATUS PpvManTermDB (void);
PRVFUNC XSTATUS PpvManLock (void);
PRVFUNC XSTATUS PpvManUnlock (void);
PRVFUNC XSTATUS PpvManSetPropNumber(XPPVMAN_LIST_HANDLE ppvman_list_handle, PPVMAN_HANDLE ppvManHandle, PPVMAN_P_PROP propNum, XULONG propVal);
PRVFUNC XSTATUS PpvManGetPropNumber(XPPVMAN_LIST_HANDLE ppvman_list_handle, PPVMAN_HANDLE ppvManHandle, PPVMAN_P_PROP propNum, XULONG *propVal);
PRVFUNC XSTATUS PpvManSetPropData(XPPVMAN_LIST_HANDLE ppvman_list_handle, PPVMAN_HANDLE ppvManHandle, PPVMAN_P_PROP propNum, XUCHAR *propVal, XULONG propLen);
PRVFUNC XSTATUS PpvManGetPropData(XPPVMAN_LIST_HANDLE ppvman_list_handle, PPVMAN_HANDLE ppvManHandle, PPVMAN_P_PROP propNum, XUCHAR *propVal, XULONG *propLen);
PRVFUNC XSTATUS PpvManGetNumItems(XPPVMAN_LIST_HANDLE ppvman_list_handle, XUSHORT *numItems);
PRVFUNC XSTATUS PpvManGetItem(XPPVMAN_LIST_HANDLE ppvman_list_handle, XULONG indx, PPVMAN_HANDLE *ppvManHandle);
PRVFUNC XSTATUS PpvManFreeHandle(PPVMAN_HANDLE ppvManHandle);
PRVFUNC	XSTATUS	PpvManUpdateVersion(_in_ XUCHAR currentVersion, _in_ XUCHAR prevVersion);
#ifdef SUPPORT_ROLL_FORWARD_PPVMAN_PROPERTIES_CORRECTION
PRVFUNC	XSTATUS	PpvManUpdateNewVersionMOR1471 (void);
#endif
PRVFUNC XSTATUS Ppvman_storeNewview(_in_ XPPVMAN_LIST_HANDLE ppvman_list_handle, _in_ const XUCHAR *name);
PRVFUNC XSTATUS Ppvman_GetViewName(XPPVMAN_LIST_HANDLE ppvman_list_handle ,XUCHAR* handle_name);
PRVFUNC XSTATUS Ppvman_DB_FilterSort(PPV_DB_CURSOR db_cursor, FILTER_FUNC filter, SORT_FUNC sort);
PRVFUNC XSTATUS Ppvman_DB_CursorAdd(PPV_DB_CLIENT client, PPV_DB_CURSOR *cursor);
PRVFUNC XSTATUS Ppvman_DB_ClientAdd(PPV_DB_CLIENT *client);
PRVFUNC XSTATUS Ppvman_DB_Clever_Refresh(PPV_DB_CURSOR db_cursor,PPVMAN_HANDLE ppvman_handle);


/******************************************************************************\
  \Functions bodies
\******************************************************************************/

/*============================================================================*/
PKGFUNC XSTATUS PPVMAN_Init( void )
{

	XDEBUG_DEFINE_FUNC(PPVMAN_Init)

	XSTATUS stat;     /* function return status */
	XPPVMAN_LIST_HANDLE ppvman_list_handle;

	stat = X_OK;

	/* Initialize PPV DB */
	if (stat == X_OK) {
		stat = PPVMAN_Prepare();
	}

	/* ULive00762778 - Moved the opening ppvman list from PPVMAN_Run to here, because
	 * ppvman DB is getting used by RB cleanup before pscca entermode action run*/
	if (stat == X_OK) {
		stat = Ppvman_DB_ClientAdd ( &PpvManDbClient);
	}

	if ( stat == X_OK )	{
		stat = PPVMAN_DB_OpenInternal(&ppvman_list_handle, XNULL, XNULL, (XUCHAR *)"PPV_INTERNAL");
	}

	if (stat == X_OK){
		PpvManDbCursor = ppvman_list_handle;
	}

	PpvmanIsChanged = XFALSE;

	XDEBUG_HIGH_REPORT_1(0u,"finished stat = 0x%x\n", stat);

	return stat;
}

/*============================================================================*/
PKGFUNC XSTATUS PPVMAN_Shut( void )
{

	XDEBUG_DEFINE_FUNC(PPVMAN_Shut)

	XSTATUS stat;   /* function return status */

	stat = X_OK;

#ifdef XTVSER_FEATURE_SAFE_REMOVAL
	ALARM_ClearREL(&PpvManUpdateTimer);
#endif

	/* Terminate PPV DB */
	if (stat == X_OK) {
		stat = PpvManTermDB();
	}

   	XDEBUG_HIGH_REPORT_1(0u,"finished stat = 0x%x\n", stat);


	return stat;
}

/*============================================================================*/
PUBFUNC XSTATUS PPVMAN_GetPropNumber (XPPVMAN_LIST_HANDLE ppvman_list_handle, _in_ PPVMAN_HANDLE ppvManHandle, _in_ E_PPVMAN_PROP propNum, _out_ XULONG *propVal )
{

    XDEBUG_DEFINE_FUNC(PPVMAN_GetPropNumber)

	XSTATUS stat;        /* function return status */
	PPVMAN_P_PROP internalPropNum; /* Internal property that should be read. */
	XULONG internalPropVal;          /* Value of internal property. */
	XBOOL isCaInitialized;

	stat = X_OK;
	isCaInitialized = XFALSE;

	stat = PSC_GetFatalError();

	/* for card properties, check if entry has updated data */
	if ((stat == X_OK) && ((propNum == E_PPVMAN_PROP_EXPIRATION_TIME) || (propNum == E_PPVMAN_PROP_IS_VIEWED))) {
        stat = PpvManIsCaInitialized (ppvman_list_handle, ppvManHandle, &isCaInitialized);
		if (isCaInitialized == XFALSE) {
			stat = PPVMAN_ERR_NOT_CA_INITIALIZED;
		}
	}
	/* Decide which internal property to read */
	switch (propNum) {
		case E_PPVMAN_PROP_CA_SERV_DATA_LENGTH:
			internalPropNum =  E_PPVMAN_P_PROP_SERV_DATA_LENGTH;
			break;
		case E_PPVMAN_PROP_EXPIRATION_TIME:
			internalPropNum =  E_PPVMAN_P_PROP_EXPIRATION_TIME;
			break;
		case E_PPVMAN_PROP_IS_VIEWED:
			internalPropNum =  E_PPVMAN_P_PROP_EVENT_STATUS;
			break;
		case E_PPVMAN_PROP_NUM_PROGRAMS:
			internalPropNum =  E_PPVMAN_P_PROP_PROGRAM_COUNT;
			break;
		default:
			stat = PPVMAN_ERR_PARAM_ERROR;
			break;
	}

	/* Read internal property */
	if (stat == X_OK) {
        stat = PpvManGetPropNumber (ppvman_list_handle, ppvManHandle, internalPropNum, &internalPropVal);
	}

	/* Set return value */
	if (stat == X_OK) {
		switch (propNum) {
			case E_PPVMAN_PROP_IS_VIEWED:
				*propVal = PPVMAN_FLAGS_IS_VIEWED (internalPropVal);
				break;
			default:
				 *propVal = internalPropVal;
				 break;
		}
	}

	XDEBUG_HIGH_REPORT_4(0u,"finished ppvManHandle = %d, propNum = %d, propVal = %d, stat = 0x%x\n",
			ppvManHandle, propNum, *propVal, stat);

	return stat;
}

/*============================================================================*/
PUBFUNC XSTATUS PPVMAN_SetPropNumber (XPPVMAN_LIST_HANDLE ppvman_list_handle, _in_ PPVMAN_HANDLE ppvManHandle,_in_ E_PPVMAN_PROP propNum, _in_ XULONG propVal )
{

    XDEBUG_DEFINE_FUNC(PPVMAN_SetPropNumber)

	XSTATUS stat;      /* function return status */
	PPVMAN_P_PROP internalPropNum;   /* Internal property that should be written. */
	XULONG internalPropVal = 0;        /* Value of internal property. */

	stat = X_OK;

	stat = PSC_GetFatalError();

	/* Write protected property */
	if (stat == X_OK) {
		switch (propNum) {
			case E_PPVMAN_PROP_NUM_PROGRAMS:
			case E_PPVMAN_PROP_EXPIRATION_TIME:
			case E_PPVMAN_PROP_IS_VIEWED:
				stat = PPVMAN_ERR_CANT_SET_PROP;
				break;
			default:
				break;
		}
	}


	/* Set internal property value. */
	if (stat == X_OK) {
		internalPropVal = propVal;
	}

	/* Decide which internal property to write */
	switch (propNum) {
		case E_PPVMAN_PROP_CA_SERV_DATA_LENGTH:
			internalPropNum =  E_PPVMAN_P_PROP_SERV_DATA_LENGTH;
			break;
		default:
			stat = PPVMAN_ERR_PARAM_ERROR;
			break;
	}

	/* Write internal property */
	if (stat == X_OK) {
        stat = PpvManSetPropNumber (ppvman_list_handle, ppvManHandle, internalPropNum, internalPropVal);
	}

	XDEBUG_HIGH_REPORT_4(0u,"finished ppvManHandle = %d, propNum = %d, propVal = %d, stat = 0x%x\n",
			ppvManHandle, propNum, propVal, stat);

	return stat;
}

/*============================================================================*/
PUBFUNC XSTATUS PPVMAN_GetPropData (XPPVMAN_LIST_HANDLE ppvman_list_handle, _in_ PPVMAN_HANDLE ppvManHandle , _in_ E_PPVMAN_PROP propNum , _out_ XDATA *propVal )
{

    XDEBUG_DEFINE_FUNC(PPVMAN_GetPropData)

	XSTATUS stat;        /* function return status */
	PPVMAN_P_PROP internalPropNum; /* Internal property that should be read. */
	XULONG len;  /* length of property */

	stat = X_OK;
	len = 0;

	stat = PSC_GetFatalError();

	/* Decide which internal property to read */
	switch (propNum) {
		case E_PPVMAN_PROP_CA_SERV_DATA:
			internalPropNum =  E_PPVMAN_P_PROP_SERV_DATA;
			break;
		default:
			stat = PPVMAN_ERR_PARAM_ERROR;
			break;
	}

	/* Read internal property */
	if (stat == X_OK) {
        stat = PpvManGetPropData (ppvman_list_handle, ppvManHandle, internalPropNum, propVal->data, &len);
		propVal->length = len;
	}


	XDEBUG_HIGH_REPORT_3(0u,"finished ppvManHandle = %d, propNum = %d, stat = 0x%x\n",
			ppvManHandle, propNum, stat);

	return stat;
}

/*============================================================================*/
PUBFUNC XSTATUS PPVMAN_SetPropData (XPPVMAN_LIST_HANDLE ppvman_list_handle, _in_ PPVMAN_HANDLE ppvManHandle ,_in_ E_PPVMAN_PROP propNum ,_in_ XCDATA *propVal )
{

    XDEBUG_DEFINE_FUNC(PPVMAN_SetPropData)

	XSTATUS stat;        /* function return status */
	PPVMAN_P_PROP internalPropNum; /* Internal property that should be read. */

	stat = X_OK;

	/* Decide which internal property to read */
	switch (propNum) {
		case E_PPVMAN_PROP_CA_SERV_DATA:
			internalPropNum =  E_PPVMAN_P_PROP_SERV_DATA;
			break;
		default:
			stat = PPVMAN_ERR_PARAM_ERROR;
			break;
	}

	/* Read internal property */
	if (stat == X_OK) {
        stat = PpvManSetPropData (ppvman_list_handle ,ppvManHandle, internalPropNum, (XUCHAR *)propVal->data, propVal->length);
	}

	XDEBUG_HIGH_REPORT_3(0u,"finished ppvManHandle = %d, propNum = %d, stat = 0x%x\n",
			ppvManHandle, propNum, stat);

	return stat;
}

/*============================================================================*/
PUBFUNC XSTATUS PPVMAN_GetId (XPPVMAN_LIST_HANDLE ppvman_list_handle, PPVMAN_HANDLE ppvManHandle,  PPVMAN_ID *ppvManId)
{

    XDEBUG_DEFINE_FUNC(PPVMAN_GetId)

	XSTATUS stat;        /* function return status */

	stat = X_OK;

	stat = PSC_GetFatalError();

	/* Read id property */
	if (stat == X_OK) {
        stat = PpvManGetPropNumber (ppvman_list_handle, ppvManHandle, E_PPVMAN_P_PROP_ID, ppvManId);
	}

	XDEBUG_HIGH_REPORT_3(0u,"finished ppvManHandle = %d, id = %d, stat = 0x%x\n",
			ppvManHandle, *ppvManId, stat);

	return stat;
}

/*============================================================================*/
PUBFUNC XSTATUS PPVMAN_FindByCaServiceId (XPPVMAN_LIST_HANDLE ppvman_list_handle, _in_ XUCHAR *caServiceId , _out_ PPVMAN_HANDLE *ppvManHandle )
{

    XDEBUG_DEFINE_FUNC(PPVMAN_FindByCaServiceId)

	XSTATUS stat;  /* function return status */
	XSTATUS lockStat;  /* lock status */
	XSTATUS ppvManStat; /* status of ppv manager handle */
	XCA_HANDLE_TYPE xcaHandle;  /* ca record handle of event */
	XUSHORT numItems;   /* number of items in ppv manager db */
	XULONG indx;  /* index in Db */
	PPVMAN_HANDLE tempHandle; /* temporary handle - used for reading db */
	XULONG tempLen;    /* length of current event read */
	XBOOL isEqualId;   /* Whether event has the same ca service id as searched for. */

	stat = X_OK;

	stat = PSC_GetFatalError();

	lockStat = X_ERROR;
	ppvManStat = X_ERROR;
	numItems = 0;
	tempHandle = PPVMAN_ILLEGAL_HANDLE;
	isEqualId = XFALSE;

	/* Lock PPVMAN DB */
	if (stat == X_OK) {
        lockStat = PpvManLock ();
		stat = lockStat;
	}

/* Search through DB */
	if (stat == X_OK) {
        stat = PpvManGetNumItems (ppvman_list_handle, &numItems);
	}

	for ( indx = 0; indx < numItems; indx++) {
		ppvManStat = X_ERROR;
		if (stat == X_OK) {
            ppvManStat = PpvManGetItem (ppvman_list_handle, indx, &tempHandle);
			stat = ppvManStat;
		}
		if (stat == X_OK) {
            stat = PpvManGetPropData (ppvman_list_handle, tempHandle, E_PPVMAN_P_PROP_SERV_DATA, xcaHandle.ca_info, &tempLen);
			xcaHandle.ca_info_length = tempLen;
		}
		if (stat == X_OK) {
			stat = XCA_IsEqualServiceId (xcaHandle, caServiceId, &isEqualId);
		}
		if (stat == X_OK) {
			if (isEqualId == XTRUE)	{
				break;
			} else {
				if (ppvManStat == X_OK) {
                    ppvManStat = PpvManFreeHandle (tempHandle);
				}
				tempHandle = PPVMAN_ILLEGAL_HANDLE;
			}

		}
	}  /* For */

	/* return handle or error status */
	if (stat == X_OK) {
		*ppvManHandle = tempHandle;
	}

	if ((stat == X_OK) && (isEqualId == XFALSE)) {
		stat = PPVMAN_ERR_NOT_FOUND;
	}

	/* UnLock PPVMAN DB */
	if (lockStat == X_OK) {
        lockStat = PpvManUnlock ();
	}

	XDEBUG_HIGH_REPORT_6(0u,"finished ppvManHandle = %d, caServiceId = 0x%02x%02x%02x%02x, stat = 0x%x\n",
			*ppvManHandle, caServiceId[0], caServiceId[1], caServiceId[2], caServiceId[3], stat);

	return stat;
}

/*============================================================================*/
PUBFUNC XSTATUS PPVMAN_FindById (XPPVMAN_LIST_HANDLE ppvman_list_handle, _in_ PPVMAN_ID ppvManId , _out_ PPVMAN_HANDLE *ppvManHandle )
{

    XDEBUG_DEFINE_FUNC(PPVMAN_FindById)

	XSTATUS stat; /* function return status */
	XSTATUS lockStat; /* lock status */
	XSTATUS ppvManStat; /* status of ppv manager handle */
	XUSHORT numItems; /* number of items in db */
	XULONG indx;      /* index of item */
	PPVMAN_HANDLE tempHandle;  /* handle of current event in db */
	PPVMAN_ID tempId;   /* id of current event */

	stat = X_OK;

	stat = PSC_GetFatalError();

	lockStat = X_ERROR;
	ppvManStat = X_ERROR;
	numItems = 0;
	tempHandle = PPVMAN_ILLEGAL_HANDLE;
	tempId = PPVMAN_ILLEGAL_ID;

	/* Lock PPVMAN DB */
	if (stat == X_OK) {
        lockStat = PpvManLock ();
		stat = lockStat;
	}

	/* Search in DB */
	if (stat == X_OK) {
        stat = PpvManGetNumItems (ppvman_list_handle, &numItems);
	}

	for ( indx = 0; indx < numItems; indx++) {
		ppvManStat = X_ERROR;
		if (stat == X_OK) {
            ppvManStat = PpvManGetItem (ppvman_list_handle, indx, &tempHandle);
			stat = ppvManStat;
		}
		if (stat == X_OK) {
            stat = PpvManGetPropNumber (ppvman_list_handle,tempHandle, E_PPVMAN_P_PROP_ID, &tempId);
		}
		if (stat == X_OK) {
			if (tempId == ppvManId) {
				break;
			} else {
				if (ppvManStat == X_OK) {
                    ppvManStat = PpvManFreeHandle (tempHandle);
				}
				tempHandle = PPVMAN_ILLEGAL_HANDLE;
			}
		}
	}  /* For */

	/* return handle or error */
	if (stat == X_OK) {
		*ppvManHandle = tempHandle;
	}

	if ((stat == X_OK) && (tempId != ppvManId)) {
		stat = PPVMAN_ERR_NOT_FOUND;
	}

	/* UnLock PPVMAN DB */
	if (lockStat == X_OK) {
        lockStat = PpvManUnlock ();
	}

	XDEBUG_HIGH_REPORT_3(0u,"finished ppvManHandle = %d, id = %d, stat = 0x%x\n",
			*ppvManHandle, ppvManId, stat);

	return stat;
}

 /*============================================================================*/
 PUBFUNC XSTATUS PPVMAN_FreeHandle (_in_ PPVMAN_HANDLE ppvManHandle )
 {

    XDEBUG_DEFINE_FUNC(PPVMAN_FreeHandle)

	XSTATUS stat; /* function return status */

	stat = X_OK;

	stat = PSC_GetFatalError();

	if (stat == X_OK) {
        stat = PpvManFreeHandle (ppvManHandle);
	}

	return stat;
 }
/*============================================================================*/
PKGFUNC XSTATUS PPVMAN_AddCaEvent (XPPVMAN_LIST_HANDLE ppvman_list_handle, _in_ XCA_HANDLE_TYPE xcaHandle , _out_ PPVMAN_HANDLE *ppvManHandle )
{

	XDEBUG_DEFINE_FUNC(PPVMAN_AddCaEvent)

	XSTATUS stat;  /* function return status */
	XSTATUS lockStat;  /* lock status */

	stat = X_OK;
	lockStat = X_ERROR;

	/* Lock PPVMAN DB */
	if (stat == X_OK) {
        lockStat = PpvManLock ();
		stat = lockStat;
	}

	/* Search if event is already added if it is - return the handle of that entry. */
	if (stat == X_OK) {
        stat=PpvManFindByCaHandle (ppvman_list_handle, xcaHandle, ppvManHandle);
	}

	if (stat == X_OK) {
		/* If event already exist, refresh its status */
        stat = PpvManAddExistingProgram (ppvman_list_handle, *ppvManHandle);
	} else 	if (stat == PPVMAN_ERR_NOT_FOUND) {
		/* If event doesn't exist - create new entry */
        stat = PpvManAddNewProgram (ppvman_list_handle, xcaHandle, ppvManHandle);
	}

	if (stat == X_OK) {
		stat = PPVMAN_CommitItem ( ppvman_list_handle, *ppvManHandle);
	}

	/* UnLock PPVMAN DB */
	if (lockStat == X_OK) {
        lockStat = PpvManUnlock ();
	}

	MIL_LOG_2(stat, ADD_CA_EVENT__PPVMAN_HANDLE_x_STATUS_d,*ppvManHandle, stat);
	XDEBUG_LOW_REPORT_2(0u,"finished ppvManHandle = %d, stat = 0x%x\n", *ppvManHandle, stat);

	return stat;
}

/*============================================================================*/
PKGFUNC XSTATUS PPVMAN_RemoveCaEvent (XPPVMAN_LIST_HANDLE ppvman_list_handle,  _in_ PPVMAN_HANDLE ppvManHandle)
{

	XDEBUG_DEFINE_FUNC(PPVMAN_RemoveCaEvent)

	XSTATUS stat;  /* function return status */

	stat = X_OK;

	/* Signal that entry referencing this ppv service has been removed. */
	if (stat == X_OK) {
        stat = PpvManRemoveProgram (ppvman_list_handle, ppvManHandle);
	}

	MIL_LOG_2(stat,	REMOVE_CA_EVENT__PPVMAN_HANDLE_x_STATUS_d, ppvManHandle, stat);
	XDEBUG_LOW_REPORT_2(0u,"finished ppvManHandle = %d, stat = 0x%x\n", ppvManHandle, stat);
	return stat;
}

/*============================================================================*/
PKGFUNC XSTATUS PPVMAN_ReceiveMessage (XMSG *msg _in_)
{

	XDEBUG_DEFINE_FUNC(PPVMAN_ReceiveMessage)

	XSTATUS stat;  /* function return status */

	stat = X_OK;

	/* Dispatch message to internal handling functions, according to type. */
	switch (msg->XTYPE) {
	case E_PSC_NOTIFY_INTERNAL_XCA_PPV_UPDATE:
        stat = PpvManHandlePpvUpdateMsg (msg);
		break;
    case E_PSC_NOTIFY_INTERNAL_PPVMAN_CHECK_NEXT:
        stat = PpvManHandleCheckNextMsg (msg);
        break;
    default:
		break;
	}

	return stat;
}

/*============================================================================*/
PKGFUNC XSTATUS PPVMAN_Run (void)
{

	XDEBUG_DEFINE_FUNC(PPVMAN_Run)

	XSTATUS stat = X_OK;        /* function return status */
    XBOOL is_changed = XFALSE;
    XUCHAR currentVersion, prevVersion;
#ifdef XTVSER_FEATURE_EXTERNAL_DRIVE_PLAYABILITY
	XCATHANDLE cat_handle;
	XPROGHANDLE prog_handle; /*program handel*/
	XBOOL is_compatible;
	XULONG size,i;
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/
    
    
	IsCACompatible = XTRUE;
    /* roll forward, if xtv_version has been changed */
	if(stat == X_OK)
	{
		stat = CATALOG_GetInternalHandle(&cat_handle);
	}
	
	if (stat == X_OK)
		cat_lock_stat = XCATALOG_Lock (cat_handle);
	if ((cat_lock_stat != X_OK) && (stat == X_OK))
		stat = cat_lock_stat;
	   
	if(stat == X_OK)
	{		
		stat = XCATALOG_GetNumItems (cat_handle, (XULONG *) & size);
	}
	if((stat == X_OK)){
		for(i=0;i<size;i++){
		stat = XCATALOG_GetItem (cat_handle, &prog_handle, i);
        
		if(stat == X_OK){
			stat = XCATALOG_IsCACompatible(cat_handle, prog_handle, &is_compatible);
			}
		if((stat == X_OK)&&(is_compatible == XFALSE)){
			IsCACompatible = XFALSE;
			break;
			}
		}
	}
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;
#endif
    if (stat == X_OK)
	{
		stat = XSETUP_IsXTVVersionChanged( &currentVersion, &prevVersion, &is_changed );
	}

	if( ( stat == X_OK ) && (  is_changed == XTRUE ) )
	{
		stat = PpvManUpdateVersion( currentVersion, prevVersion );
	}

	/* Send msg to start checking DB entries in order to update them. */
	if (stat == X_OK) {
        stat = PpvManSendCheckNextMsg (0);
	}

	return stat;
}
/*============================================================================*/
PKGFUNC XSTATUS PPVMAN_RefreshProgramsCounter (void)
{

	XDEBUG_DEFINE_FUNC(PPVMAN_RefreshProgramsCounter)

	XSTATUS stat;  /* function return status */
	XSTATUS lockStat;  /* lock status */
	XULONG indx;
	PPVMAN_HANDLE ppvManHandle;
	XSTATUS ppvManStat;
	XUSHORT numItems;
	XPPVMAN_LIST_HANDLE ppvman_list_handle;

	stat = X_OK;
	lockStat = X_ERROR;
	ppvManStat = X_ERROR;
	numItems = 0;

	stat = PPVMAN_GetInternalHandle (&ppvman_list_handle);
		
	/* Lock PPVMAN DB */
	if (stat == X_OK) {
        lockStat = PpvManLock ();
		stat = lockStat;
	}

	/* Loop over all programs in PPV manager DB */
	if (stat == X_OK) {
        stat = PpvManGetNumItems (ppvman_list_handle, &numItems);
	}

	for (indx = 0; indx < numItems; indx++) {
		if (stat == X_OK) {
            ppvManStat = PpvManGetItem (ppvman_list_handle, indx, &ppvManHandle);
			stat = ppvManStat;
		}
		/* reset programs counter to 0 */
		if (stat == X_OK) {
            stat = PpvManSetPropNumber (ppvman_list_handle, ppvManHandle, E_PPVMAN_P_PROP_PROGRAM_COUNT, 0);
		}
		if (ppvManStat == X_OK) {
            ppvManStat = PpvManFreeHandle (ppvManHandle);
			ppvManStat = X_ERROR;
		}
	}

	/* UnLock PPVMAN DB */
	if (lockStat == X_OK) {
        lockStat = PpvManUnlock ();
	}

	return stat;
}

/*============================================================================*/
PKGFUNC XSTATUS PPVMAN_AddProgramRef (XPPVMAN_LIST_HANDLE ppvman_list_handle, _in_ PPVMAN_HANDLE ppvManHandle)
{

	XDEBUG_DEFINE_FUNC(PPVMAN_AddProgramRef)

	XSTATUS stat; /* function return status */

	stat = X_OK;

	/* Update program */
	if (stat == X_OK) {
        stat = PpvManAddExistingProgram (ppvman_list_handle, ppvManHandle);
	}

	return stat;
}

/*============================================================================*/
PKGFUNC XSTATUS PPVMAN_Display (XPPVMAN_LIST_HANDLE ppvman_list_handle)
{

	XDEBUG_DEFINE_FUNC(PPVMAN_Display)

	XSTATUS stat;  /* function return status */
	XSTATUS lockStat;  /* lock status */
	XULONG indx;
	PPVMAN_HANDLE ppvManHandle;
	XSTATUS ppvManStat;
	XUSHORT numItems;
	XUCHAR time_str [40];
	XUCHAR handle_str[PPVMAN_LIST_MAX_NAME_SIZE];	
	XTIME current_time = XTIME_NULL;	

	stat = X_OK;
	lockStat = X_ERROR;
	ppvManStat = X_ERROR;
	numItems = 0;
	time_str[0] = '\0';  	
	handle_str[0] = '\0';

	/*get time*/
	if (stat == X_OK)
	    stat = TDATE_GetCurrent (&current_time);
	if (stat == X_OK) {
		stat = TYPE2STR_Xtime (current_time, time_str);
	}
	else {
	    strcpy ((char*)time_str, "time unavaialble");
	    stat = X_OK;
	}

	stat = Ppvman_GetViewName( ppvman_list_handle, handle_str);

	/* Lock PPVMAN DB */
	if (stat == X_OK) {
        lockStat = PpvManLock ();
		stat = lockStat;
	}

	/* Print all programs in PPV manager DB */
	if (stat == X_OK) {
        stat = PpvManGetNumItems (ppvman_list_handle, &numItems);
	}

	MIL_LOG_1(stat, DISPLAY_PPVMAN_TBL_SIZE__SIZE_d, numItems);
	XDEBUG_LOW_REPORT_3(0u,"=======Begin:PPV_MANAGER_DB_DISPLAY size: %d  name:[%s] time: [%s]======\n", numItems, handle_str, time_str);
	for (indx = 0; indx < numItems; indx++) {
		if (stat == X_OK) {
            ppvManStat = PpvManGetItem (ppvman_list_handle, indx, &ppvManHandle);
			stat = ppvManStat;
		}
		if (stat == X_OK) {
            stat = PpvManDisplayItem (ppvman_list_handle, ppvManHandle);
		}
		if (ppvManStat == X_OK) {
            ppvManStat = PpvManFreeHandle (ppvManHandle);
			ppvManStat = X_ERROR;
		}
	}
	XDEBUG_LOW_REPORT_1(0u,"=======End: PPV_MANAGER_DB_DISPLAY  time: [%s]======\n", time_str);

	/* UnLock PPVMAN DB */
	if (lockStat == X_OK) {
        lockStat = PpvManUnlock ();
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PPVMAN_IsValid (XPPVMAN_LIST_HANDLE ppvman_list_handle, _in_ PPVMAN_HANDLE ppvManHandle, 
								XBOOL* pIsValid)
{
	XDEBUG_DEFINE_FUNC(PPVMAN_IsValid)

	XSTATUS stat = X_OK; /* function return status */
	XULONG eventStatus;         /* Original event status */

	*pIsValid = XFALSE;

	if (stat == X_OK) 
	{
        stat = PpvManGetPropNumber (ppvman_list_handle, ppvManHandle, 
			E_PPVMAN_P_PROP_EVENT_STATUS, &eventStatus);
	}
	
	if (stat == X_OK)
	{
		*pIsValid = (XBOOL)PPVMAN_FLAGS_IS_VALID(eventStatus);
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PUBFUNC XSTATUS PPVMAN_DB_OpenInternal(  _out_ XPPVMAN_LIST_HANDLE *ppvman_list_handle,
									  	 _in_ filterFUNC filter,
									  	 _in_ sortFUNC sort,
										  _in_ const XUCHAR *view_name)
/*
  Description: Opens a new ppv manager view.
  Returns	 : X_OK on success, error code on failure.
  Paremeters : None.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(PPVMAN_DB_OpenInternal)
	XSTATUS stat = X_OK, open_stat = X_ERROR, lock_stat = X_ERROR;
	XUSHORT			xindex;
	int i;

	/*lock the ppvman*/
	if (stat == X_OK) {
		lock_stat = PpvManLock();
		stat = lock_stat;
	}

	/* Open a new cursor using the client */
	if (stat == X_OK) {
		open_stat = Ppvman_DB_CursorAdd(PpvManDbClient, (PPV_DB_CURSOR*) ppvman_list_handle);
	}
	if ((stat == X_OK) && (open_stat != X_OK)) {
		stat = open_stat;
	}
	for (i = 0; i < PPVMAN_DB_MAX_INDEXES; i++) {
		if (IndexFreeList[i] == XFALSE) {
			xindex = i;
			break;
		}
	}

	if (i >= PPVMAN_DB_MAX_INDEXES) {
		stat = X_ERROR;
	}
	
	if (stat == X_OK) {
		stat = Ppvman_storeNewview(*ppvman_list_handle,view_name);
	}

	if (stat == X_OK) {
		stat = XDB_CursorSetIndex ( *ppvman_list_handle, xindex );
		IndexFreeList[xindex] = XTRUE;		
	}

	if (stat == X_OK) {
		stat = Ppvman_DB_FilterSort (*ppvman_list_handle, filter, sort );
	}

	XDEBUG_LOW_REPORT_2(0u,"QC:ppvman handle Opened:handle: 0x%x, status: 0x%x, size:%d\n", *ppvman_list_handle, stat);

	/* If there was an error after opening the ppvman view. */
	if ((stat != X_OK) && (open_stat == X_OK)) {
		PPVMAN_Close(*ppvman_list_handle);
		*ppvman_list_handle = XCATHANDLE_ILLEGAL;
	}

	/*unlock ppvman*/
	if (lock_stat == X_OK)
		lock_stat = PpvManUnlock();
	if ((lock_stat != X_OK) && (stat == X_OK))
		stat = lock_stat;

	return (stat);
}

/*----------------------------------------------------------------------------*/
PUBFUNC XSTATUS PPVMAN_Close (XPPVMAN_LIST_HANDLE ppvman_list_handle)
/*
  Description: close the opened ppvman list view
  Returns	 : X_OK on success, error code on failure.
  Paremeters : ppvman_list_handle - The handle for the ppvman list. 
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(PPVMAN_Close)

	XSTATUS stat = X_OK, lock_stat = X_ERROR;
	XLONG i = -1;
	XUSHORT xindex = -1;

	stat = PSC_GetFatalError();

	/*lock */
	if (stat == X_OK) {
		lock_stat = PpvManLock ();
		stat = lock_stat;
	}
	
	/*close resources*/
	if (stat == X_OK) {
		for ( i = 0; i < PPVMAN_DB_MAX_INDEXES;i++) {
			if (open_ppvmanLists[i].ppvman_list_handle == ppvman_list_handle) {
				break;
			}
		}

		if ((i >= PPVMAN_DB_MAX_INDEXES) && (stat == X_OK)) {
			stat = X_ERROR;
		}
		
		/*release list*/
		if (stat == X_OK) {
			open_ppvmanLists[i].ppvman_list_handle = XPPVLIST_HANDLE_ILLEGAL;
		}
	}	

	if (stat == X_OK) {
	    stat = XDB_CursorGetIndex  (ppvman_list_handle, &xindex);
	}

	if (stat == X_OK) {
	    IndexFreeList[xindex] = XFALSE;
	    stat = XDB_CursorRemove(ppvman_list_handle);
	}
	
	/*unlock ppvman*/
	if (lock_stat == X_OK)
		lock_stat = PpvManUnlock ();
	if ((lock_stat != X_OK) && (stat == X_OK))
		stat = lock_stat;
	
	return stat;

}

/*----------------------------------------------------------------------------*/
PUBFUNC XSTATUS PPVMAN_Lock(void)
/*
Description: Locks the entire ppvman db, preventing other tasks from accessing the ppvman db. 
Returns	 : X_OK on success, error code on failure.
Paremeters : none
\*----------------------------------------------------------------------------*/
{
	return PpvManLock();
}

/*----------------------------------------------------------------------------*/
PUBFUNC XSTATUS PPVMAN_UnLock(void)
/*
Description: Unlocks the entire ppvman db, allowing other tasks to access the ppvman db. 
Returns	 : X_OK on success, error code on failure.
Paremeters : none
\*----------------------------------------------------------------------------*/
{
	return PpvManUnlock();
}

/*----------------------------------------------------------------------------*/
PUBFUNC XSTATUS PPVMAN_GetItem(XPPVMAN_LIST_HANDLE ppvman_list_handle, PPVMAN_HANDLE *ppvManHandle, XULONG indx)
/*
  Description: Retrieves an item at a given index in the ppvman list handle.
  Returns	 : X_OK on success, error code on failure.
  Paremeters : ppvman_list_handle - The handle for the ppvman list.
				ppvManHandle - The handle for the item at the given 'indx'.
				indx - The index of the item in this ppvman list handle.
\*----------------------------------------------------------------------------*/
{
	return PpvManGetItem(ppvman_list_handle, indx, ppvManHandle);

}

/*----------------------------------------------------------------------------*/
PUBFUNC XSTATUS PPVMAN_GetInternalHandle (_out_ XPPVMAN_LIST_HANDLE *ppvman_list_handle )
/*
  Description: Get the internal handle
  Returns	 : X_OK on success, error code on failure.
  Paremeters : ppvman_list_handle - The handle for the ppvman list.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(PPVMAN_GetInternalHandle)

	XSTATUS stat = X_OK;

	if (PpvManDbCursor != XPPVLIST_HANDLE_ILLEGAL) {
		*ppvman_list_handle = PpvManDbCursor;
	}
	else {
		stat = E_CATALOG_NULL_POINTER;
	}
	return stat;
}
/*----------------------------------------------------------------------------*/
PUBFUNC XSTATUS PPVMAN_CommitItem (XPPVMAN_LIST_HANDLE ppvman_list_handle,
                                    							   PPVMAN_HANDLE ppvManHandle)
/*
  Description: Commit changes in ppvman db for one program
  Returns	 : X_OK on success, error code on failure.
  Paremeters : ppvman_list_handle - The handle for the ppvman list. 
				 ppvManHandle - prog handle for that program
\*----------------------------------------------------------------------------*/								                               
{
	XDEBUG_DEFINE_FUNC(PPVMAN_CommitItem)
	XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR; 

	/*lock */
	if (stat == X_OK) {
		lock_stat = PpvManLock();
		stat = lock_stat;
	}

	if (stat == X_OK) {
		stat = Ppvman_DB_Clever_Refresh (ppvman_list_handle, ppvManHandle);
	}

	XDEBUG_LOW_REPORT_2(0u,"(clever refresh):ppvman_list_handle:[0x%x],stat[0x%x]\n", ppvman_list_handle, stat);

	if (lock_stat == X_OK)
		lock_stat = PpvManUnlock();
	if ((lock_stat != X_OK) && (stat == X_OK))
		stat = lock_stat;

	return stat;

}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PpvManHandlePpvUpdateMsg (XMSG *msg)
/*
  Description: Handling updates that come from the card, trigger check next loop.
  Returns    : X_OK on success, error code on failure.
  Paremeters : msg - the msg that was received from xca module.
\*----------------------------------------------------------------------------*/

{

	XDEBUG_DEFINE_FUNC(PpvManHandlePpvUpdateMsg)

	XSTATUS stat;        /* function return status */

	stat = X_OK;

	/* Set timer to begin updating PSC in a short time - not done immediately, for perfomance reasons.*/
	PpvManUpdateTimer.milli = UPDATE_DELAY;
	PpvManUpdateTimer.repeat = XFALSE;
	PpvManUpdateTimer.timer_proc = PpvManUpdateTimerCallback;
	PpvManUpdateTimer.userdata = 0;

	stat = ALARM_SetREL(&PpvManUpdateTimer);

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PpvManHandleCheckNextMsg (XMSG *msg)
/*
  Description: Checking next item in DB for updates.
  Returns    : X_OK on success, error code on failure.
  Paremeters : msg - the msg that was sent internally from the ppvman module.
\*----------------------------------------------------------------------------*/
{

	XDEBUG_DEFINE_FUNC(PpvManHandleCheckNextMsg)

	XSTATUS stat; /* function return status */
	PPVMAN_HANDLE ppvManHandle; /* Handle of event to check */
	XSTATUS lockStat;   /* lock status */
	XUSHORT numItems;   /* Number of db items - to compare with data in message */
	XULONG currentIndex; /* The index in the DB currently being checked */

	stat = X_OK;
	lockStat = X_ERROR;
	numItems = 0;
	currentIndex = msg->MSG_NEXT_ITEM;

	/* Lock PPVMAN DB */
	if (stat == X_OK) {
        lockStat = PpvManLock ();
		stat = lockStat;
	}

	if (stat == X_OK) {
        stat = PpvManGetNumItems (PpvManDbCursor, &numItems);
	}
	/* Out of synch, so we restart checking */
	if ((stat == X_OK) && (numItems != msg->MSG_NUM_ITEMS)) {
		currentIndex = 0;
	}

	if ((stat == X_OK) && (PpvmanIsChanged == XTRUE))
	{
		PpvmanIsChanged = XFALSE;
		currentIndex = 0;
	}

	/* Fetch the item from the DB. If past last item this call will return error. */
	if (stat == X_OK) {
        stat = PpvManGetItem (PpvManDbCursor, currentIndex, &ppvManHandle);
	}

	/* Update event data from the card, if changed */
	if (stat == X_OK) {
        stat = PpvManUpdateEvent (PpvManDbCursor, ppvManHandle);
	}

	/* Trigger checking next. */
	if (stat == X_OK) {
        stat = PpvManSendCheckNextMsg (currentIndex + 1);
	}

	/* UnLock PPVMAN DB */
	if (lockStat == X_OK) {
        lockStat = PpvManUnlock ();
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PpvManSendCheckNextMsg (XULONG indx)
/*
  Description: Send msg to check next item in db.
  Returns    : X_OK on success, error code on failure.
  Paremeters : indx - index of next event to check.
\*----------------------------------------------------------------------------*/

{

	XDEBUG_DEFINE_FUNC(PpvManSendCheckNextMsg)

	XSTATUS stat;        /* function return status */
	XMSG	msg;  /* Message for sending to ppvman to iterate DB */
	XUSHORT numItems; /* Number of items in DB, in order to compare to actual number when message is received */

	stat = X_OK;
	numItems = 0;

	if (stat == X_OK) {
        stat = PpvManGetNumItems (PpvManDbCursor, &numItems);
	}

	if (stat == X_OK) {
		msg.XCLASS = PSC_MSG_CLASS;
		msg.XTYPE = E_PSC_NOTIFY_INTERNAL_PPVMAN_CHECK_NEXT;
		msg.MSG_NEXT_ITEM = indx;
		msg.MSG_NUM_ITEMS = numItems;

    	stat = XTV_SendMessage(&msg);
	}

	return stat;;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PpvManUpdateTimerCallback (ALARM_REL *alarm)
/*
  Description: Handling update timer (send msg to start checking updates).
  Returns    : X_OK on success, error code on failure.
  Paremeters : alarm - the alarm that triggered the callback..
\*----------------------------------------------------------------------------*/
{

	XDEBUG_DEFINE_FUNC(PpvManUpdateTimerCallback)

	XSTATUS stat;
	XMSG	msg;  /* Message for sending to ppvman to begin iterating DB */

	stat = X_OK;

	if (stat == X_OK) {
		msg.XCLASS = PSC_MSG_CLASS;
		msg.XTYPE = E_PSC_NOTIFY_INTERNAL_PPVMAN_CHECK_NEXT;
		msg.MSG_NEXT_ITEM = 0;
		/* use 0 value here in order to avoid accessing DB in timer context. */
		msg.MSG_NUM_ITEMS = 0;

    	stat = XTV_SendMessage(&msg);
	}

	return stat;;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PpvManUpdateEvent (XPPVMAN_LIST_HANDLE ppvman_list_handle, PPVMAN_HANDLE ppvManHandle)
/*
  Description: Query item information and update if required.
  Returns    : X_OK on success, error code on failure.
  Paremeters : ppvManHandle - handle of item to update.
\*----------------------------------------------------------------------------*/
{

	XDEBUG_DEFINE_FUNC(PpvManUpdateEvent)

	XSTATUS stat;   /* function return status */
	XSTATUS lockStat;   /* lock status */
	XCA_INFO itemCaInfo;  /* Event ca information as received from card */
	XBOOL isChanged;      /* Whether event has changed */
	XCA_HANDLE_TYPE xcaHandle; /* Handle for xca module */
	XULONG eventStatus;         /* Original event status */
	XULONG newEventStatus;      /* New event status */
	XTIME expirationTime;       /* Original expiration date */
	PPVMAN_ID ppvManId;         /* ID of ppv manager entry. */
	XMSG msg;                     /* msg to be sent in case of update */
	XULONG tempLen;

	stat = X_OK;
	lockStat = X_ERROR;
	isChanged = XFALSE;
	expirationTime.time = 0;
	expirationTime.milli = 0;
	tempLen = 0;
	ppvManId = PPVMAN_ILLEGAL_ID;

	if (stat == X_OK) {
        stat = PpvManGetPropData (ppvman_list_handle, ppvManHandle, E_PPVMAN_P_PROP_SERV_DATA, xcaHandle.ca_info, &tempLen);
		xcaHandle.ca_info_length = tempLen;
	}	
	/* Obtain event information from ca module */
	if (stat == X_OK) {
        stat = XCA_GetEventInfo (xcaHandle, &itemCaInfo);
    }

	/* Lock PPVMAN DB */
	if (stat == X_OK) {
        lockStat = PpvManLock ();
		stat = lockStat;
	}

	/* Update status changes */
	if (stat == X_OK) {
        stat = PpvManGetPropNumber (ppvman_list_handle, ppvManHandle, E_PPVMAN_P_PROP_EVENT_STATUS, &eventStatus);
	}
	if (stat == X_OK) {
		newEventStatus = eventStatus;

		if (itemCaInfo.isViewed == XTRUE) {
			PPVMAN_FLAGS_SET_VIEWED (newEventStatus);
		} else {
			PPVMAN_FLAGS_CLR_VIEWED (newEventStatus);
		}
#ifdef XTVSER_FEATURE_EXTERNAL_DRIVE_PLAYABILITY
		if(IsCACompatible == XTRUE){
#endif

		if (itemCaInfo.isCancelled == XTRUE) {
			PPVMAN_FLAGS_SET_CANCELLED (newEventStatus);
		} else {
			PPVMAN_FLAGS_CLR_CANCELLED (newEventStatus);
		}
		if (itemCaInfo.isValid == XTRUE) {
			PPVMAN_FLAGS_SET_VALID (newEventStatus);
		} else {
			PPVMAN_FLAGS_CLR_VALID (newEventStatus);
		}
#ifdef XTVSER_FEATURE_EXTERNAL_DRIVE_PLAYABILITY
		}
#endif
	}
	if ((stat == X_OK) && (eventStatus != newEventStatus)) {
		isChanged = XTRUE;
	}

	if (stat == X_OK) {
		PPVMAN_FLAGS_SET_CA_INITIALIZED (newEventStatus);
        stat = PpvManSetPropNumber (ppvman_list_handle, ppvManHandle, E_PPVMAN_P_PROP_EVENT_STATUS, newEventStatus);
	}

	/* Update expiration time changes */
	if (stat == X_OK) {
        stat = PpvManGetPropNumber (ppvman_list_handle, ppvManHandle, E_PPVMAN_P_PROP_EXPIRATION_TIME, &(expirationTime.time));
	}

	/* If event entry is invalid set expiration time to illegal value. */
#ifdef XTVSER_FEATURE_EXTERNAL_DRIVE_PLAYABILITY
	if(IsCACompatible == XTRUE){
#endif
	if ((stat == X_OK) && (itemCaInfo.isValid == XFALSE)) {
		itemCaInfo.expirationTime.time = BAD_EXPIRATION_DATE;
	}
	if ((stat == X_OK) && (itemCaInfo.expirationTime.time != expirationTime.time)) {
			isChanged = XTRUE;
        	stat = PpvManSetPropNumber (ppvman_list_handle, ppvManHandle, E_PPVMAN_P_PROP_EXPIRATION_TIME, itemCaInfo.expirationTime.time);
	}
#ifdef XTVSER_FEATURE_EXTERNAL_DRIVE_PLAYABILITY
	}
#endif

	/* Check if entry needs to be removed. */
	if (stat == X_OK) {
        stat = PpvManRemoveEntry (ppvman_list_handle, ppvManHandle);
	}

	/* Send update notification */
	if ((stat ==X_OK) && (isChanged == XTRUE) && (PpvmanIsChanged == XFALSE)) {
	/* Read id property */
        stat = PpvManGetPropNumber (ppvman_list_handle, ppvManHandle, E_PPVMAN_P_PROP_ID, &ppvManId);
		if (stat == X_OK) {
			msg.XCLASS=PSC_MSG_CLASS;
			msg.XTYPE=E_PSC_NOTIFY_INTERNAL_PPVMAN_EVENT_CHANGE;
			msg.MSG_PPVMAN_ID=ppvManId;
			stat=XTV_SendMessage(&msg);
		}
	}

	if (stat == X_OK) {
		stat = PPVMAN_CommitItem (ppvman_list_handle, ppvManHandle);
	}	

	/* UnLock PPVMAN DB */
	if (lockStat == X_OK) {
        lockStat = PpvManUnlock ();
	}

	MIL_LOG_3(stat, EVENT_UPDATE_FROM_CARD__PPVMAN_HANDLE_x_IS_CHANGED_d_STATUS_d, ppvManHandle, isChanged, stat);
	XDEBUG_HIGH_REPORT_3(0u,"finished ppvManHandle = %d, isChanged = %d, stat = 0x%x\n", ppvManHandle, isChanged, stat);
    return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PpvManFindByCaHandle (XPPVMAN_LIST_HANDLE ppvman_list_handle, XCA_HANDLE_TYPE xcaHandle, PPVMAN_HANDLE *ppvManHandle)
/*
  Description: Search for item, using ca record handle.
  Returns    : X_OK on success, error code on failure.
  Paremeters : 	xcaHandle - handle to search for.
				ppvManHandle - handle of item in ppv man db.
\*----------------------------------------------------------------------------*/
{

	XDEBUG_DEFINE_FUNC(PpvManFindByCaHandle)

	XSTATUS stat; /* function return status */
	XSTATUS lockStat;   /* lock status */
	XSTATUS ppvManStat; /* status of ppv manager handle */
	XCA_HANDLE_TYPE tempXcaHandle; /* ca handle of current event */
	XUSHORT numItems;  /* number of items in db */
	XULONG indx;  /* index of current item in db */
	PPVMAN_HANDLE tempHandle; /* handle of current event */
	XULONG tempLen;   /* length of current event ca handle */
	XBOOL isEqualHandle;  /* Whether current event ca handle equals handle searched for. */

	stat = X_OK;
	lockStat = X_ERROR;
	ppvManStat = X_ERROR;
	numItems = 0;
	tempHandle = PPVMAN_ILLEGAL_HANDLE;
	isEqualHandle = XFALSE;

	/* Lock PPVMAN DB */
	if (stat == X_OK) {
        lockStat = PpvManLock ();
		stat = lockStat;
	}

	/* Search in Db */
	if (stat == X_OK) {
        stat = PpvManGetNumItems (ppvman_list_handle, &numItems);
	}

	for ( indx = 0; indx < numItems; indx++) {
		ppvManStat = X_ERROR;
		if (stat == X_OK) {
            ppvManStat = PpvManGetItem (ppvman_list_handle, indx, &tempHandle);
			stat = ppvManStat;
		}
		if (stat == X_OK) {
            stat = PpvManGetPropData (ppvman_list_handle, tempHandle, E_PPVMAN_P_PROP_SERV_DATA, tempXcaHandle.ca_info, &tempLen);
			tempXcaHandle.ca_info_length = tempLen;
		}
		if (stat == X_OK) {
			if ((tempXcaHandle.ca_info_length == xcaHandle.ca_info_length) &&
				(!memcmp (tempXcaHandle.ca_info, xcaHandle.ca_info, tempXcaHandle.ca_info_length)))	{
				isEqualHandle = XTRUE;
				break;
			} else {
				if (ppvManStat == X_OK) {
                    ppvManStat = PpvManFreeHandle (tempHandle);
				}
				tempHandle = PPVMAN_ILLEGAL_HANDLE;
			}

		}
	}  /* For */

	/* UnLock PPVMAN DB */
	if (lockStat == X_OK) {
        lockStat = PpvManUnlock ();
	}

	/* return handle or error status */
	if (stat == X_OK) {
		*ppvManHandle = tempHandle;
	}

	if ((stat == X_OK) && (isEqualHandle == XFALSE)) {
		stat = PPVMAN_ERR_NOT_FOUND;
	}

	XDEBUG_HIGH_REPORT_2(0u,"finished ppvManHandle = %d,  stat = 0x%x\n",
			*ppvManHandle,  stat);

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PpvManAddExistingProgram (XPPVMAN_LIST_HANDLE ppvman_list_handle, PPVMAN_HANDLE ppvManHandle)
/*
  Description: Mark that a program was booked in the PSC for that entry.
  Returns    : X_OK on success, error code on failure.
  Paremeters : ppvManHandle -  handle to entry in ppvman db.
\*----------------------------------------------------------------------------*/
{

	XDEBUG_DEFINE_FUNC(PpvManAddExistingProgram)

	XSTATUS stat; /* function return status */
	XULONG numPrograms;  /* number of programs pointing to that ppv entry */
	XSTATUS lockStat;   /* lock status */

	stat = X_OK;
	lockStat = X_ERROR;

	/* Lock PPVMAN DB */
	if (stat == X_OK) {
        lockStat = PpvManLock ();
		stat = lockStat;
	}

	if (stat == X_OK) {
        stat = PpvManGetPropNumber (ppvman_list_handle, ppvManHandle, E_PPVMAN_P_PROP_PROGRAM_COUNT, &numPrograms);
	}
	if (stat == X_OK) {
		numPrograms++;
        stat = PpvManSetPropNumber (ppvman_list_handle, ppvManHandle, E_PPVMAN_P_PROP_PROGRAM_COUNT, numPrograms);
	}

	/* UnLock PPVMAN DB */
	if (lockStat == X_OK) {
        lockStat = PpvManUnlock ();
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PpvManRemoveProgram (XPPVMAN_LIST_HANDLE ppvman_list_handle, PPVMAN_HANDLE ppvManHandle)
/*
  Description: 	Mark that a program was removed in the PSC for that entry.
				If required, remove entry from ppv manager db.
  Returns    : X_OK on success, error code on failure.
  Paremeters : ppvManHandle -  handle to entry in ppvman db.
\*----------------------------------------------------------------------------*/
{

	XDEBUG_DEFINE_FUNC(PpvManRemoveProgram)

	XSTATUS stat;  /* function return status */
	XULONG numPrograms; /* number of programs pointing to that ppv entry */
	XSTATUS lockStat;   /* lock status */

	stat = X_OK;
	lockStat = X_ERROR;

	/* Lock PPVMAN DB */
	if (stat == X_OK) {
        lockStat = PpvManLock ();
		stat = lockStat;
	}

	if (stat == X_OK) {
        stat = PpvManGetPropNumber (ppvman_list_handle, ppvManHandle, E_PPVMAN_P_PROP_PROGRAM_COUNT, &numPrograms);
	}
	XDEBUG_ASSERT (numPrograms > 0);
	if (stat == X_OK) {
        if(numPrograms > 0)
		    numPrograms--;
        stat = PpvManSetPropNumber (ppvman_list_handle, ppvManHandle, E_PPVMAN_P_PROP_PROGRAM_COUNT, numPrograms);
	}

	/* UnLock PPVMAN DB */
	if (lockStat == X_OK) {
        lockStat = PpvManUnlock ();
	}

	if (numPrograms == 0) {
        stat = PpvManRemoveEntry (ppvman_list_handle, ppvManHandle);
	}

	if (stat == X_OK) {
		stat = PPVMAN_CommitItem ( ppvman_list_handle, ppvManHandle);
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PpvManRemoveEntry (XPPVMAN_LIST_HANDLE ppvman_list_handle, PPVMAN_HANDLE ppvManHandle)
/*
  Description: 	Checks whether entry can be removed from the db and if it is,
				removes it.
  Returns    : X_OK on success, error code on failure.
  Paremeters : ppvManHandle -  handle to entry in ppvman db.
\*----------------------------------------------------------------------------*/
{

	XDEBUG_DEFINE_FUNC(PpvManRemoveEntry)

	XSTATUS stat;    /* function return status */
	XBOOL isToDelete; /* whether entry needs to be removed */
	XULONG numPrograms;   /* number of programs pointing to that ppv entry */
	XTIME expirationTime;  /* expiration time of entry */
	XTIME currentTime;    /* current time - used for checking if event expired */
	XULONG eventStatus;   /* status of entry */

	stat = X_OK;
	isToDelete = XTRUE;
	numPrograms = 0;
	expirationTime.time = 0;
	expirationTime.milli = 0;
	eventStatus = 0;

	/* Check if number of programs == 0, if not - don't delete */
	if (stat == X_OK) {
        stat = PpvManGetPropNumber (ppvman_list_handle, ppvManHandle, E_PPVMAN_P_PROP_PROGRAM_COUNT, &numPrograms);
	}
	if ((stat == X_OK) && (isToDelete == XTRUE)) {
		if (numPrograms > 0) {
			isToDelete = XFALSE;
		}
	}

	/* if event is valid and not cancelled and not expired - don't delete */
	if ((stat == X_OK) && (isToDelete == XTRUE)) {
        stat = PpvManGetPropNumber (ppvman_list_handle, ppvManHandle, E_PPVMAN_P_PROP_EXPIRATION_TIME, &(expirationTime.time));
	}
	if ((stat == X_OK) && (isToDelete == XTRUE)) {
		stat = TDATE_GetCurrent (&currentTime);
		if (stat != X_OK) {
			stat = X_OK;
			currentTime.time = 0;
		}
	}

	if ((stat == X_OK) && (isToDelete == XTRUE)) {
        stat = PpvManGetPropNumber (ppvman_list_handle, ppvManHandle, E_PPVMAN_P_PROP_EVENT_STATUS, &eventStatus);
	}
	if ((stat == X_OK) && (isToDelete == XTRUE)) {
		isToDelete = XFALSE;
		if ((PPVMAN_FLAGS_IS_CANCELLED (eventStatus)) ||
			(!PPVMAN_FLAGS_IS_VALID (eventStatus)) ||
			(TDATE_Compare (expirationTime, currentTime) < 0)) {

			isToDelete = XTRUE;
		}
	}
	/* If event qualifies for deletion - remove it. */
	if ((stat == X_OK) && (isToDelete == XTRUE)) {
        stat = PpvManActualRemove (ppvman_list_handle, ppvManHandle);
	}
	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PpvManAddNewProgram (XPPVMAN_LIST_HANDLE ppvman_list_handle, XCA_HANDLE_TYPE xcaHandle, PPVMAN_HANDLE *ppvManHandle)
/*
  Description: Create a new entry in the ppvman db.
  Returns    : X_OK on success, error code on failure.
  Paremeters :  xcaHandle - ca record handle of new event.
 				ppvManHandle -  handle to new entry in ppvman db.
\*----------------------------------------------------------------------------*/
{

	XDEBUG_DEFINE_FUNC(PpvManAddNewProgram)

	XSTATUS stat;   /* function return status */
	XSTATUS lockStat;   /* lock status */
	XULONG eventStatus;  /* status of new event - used for initializing */
	XUSHORT newDbEntry;  /* new entry created in DB */

	stat = X_OK;
	eventStatus = 0;
	lockStat = X_ERROR;

	/* Lock PPVMAN DB */
	if (stat == X_OK) {
        lockStat = PpvManLock ();
		stat = lockStat;
	}

    /* create new record */
	if (stat == X_OK) {
    	stat = XDB_AllocRec(ppvman_list_handle);
	}
    if (stat == X_OK) {
        stat = XDB_CursorGetRecord (ppvman_list_handle, &newDbEntry);
	}
    if (stat == X_OK) {
		*ppvManHandle = newDbEntry;
	}

	/* Initialize properties */
	if (stat==X_OK) {
        stat = PpvManSetPropData (ppvman_list_handle, *ppvManHandle, E_PPVMAN_P_PROP_SERV_DATA, xcaHandle.ca_info, xcaHandle.ca_info_length);
	}
	if (stat==X_OK) {
		PPVMAN_FLAGS_SET_VALID	(eventStatus);
        stat = PpvManSetPropNumber (ppvman_list_handle, *ppvManHandle, E_PPVMAN_P_PROP_EVENT_STATUS, eventStatus);
	}
	if (stat==X_OK) {
        stat = PpvManSetPropNumber (ppvman_list_handle, *ppvManHandle, E_PPVMAN_P_PROP_PROGRAM_COUNT, 1);
	}
	if (stat==X_OK) {
        stat = PpvManSetPropNumber (ppvman_list_handle, *ppvManHandle, E_PPVMAN_P_PROP_EXPIRATION_TIME, 0);
	}

	if (stat == X_OK)
	{
		PpvmanIsChanged = XTRUE;
	}

	/* UnLock PPVMAN DB */
	if (lockStat == X_OK) {
        lockStat = PpvManUnlock ();
	}

	/* obtain correct data from verifier - ignore status returned from verifier. */
	if (stat==X_OK) {
        PpvManUpdateEvent(ppvman_list_handle, *ppvManHandle);
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PpvManIsCaInitialized (XPPVMAN_LIST_HANDLE ppvman_list_handle, PPVMAN_HANDLE ppvManHandle _in_, XBOOL *isCaInitialized _out_)
/*
  Description: Check whether event card data has been initialized.
  Returns    : X_OK on success, error code on failure.
  Paremeters : 	ppvManHandle -  handle of entry to check for.
				isCaInitialized - Whether card data was initialized
\*----------------------------------------------------------------------------*/
{

	XDEBUG_DEFINE_FUNC(PpvManIsCaInitialized)

	XSTATUS stat; /* function return status */
	XULONG eventStatus;  /* status of event - for checking if event is ca initialized. */

	stat = X_OK;

	/* Check program status */
	if (stat == X_OK) {
        stat = PpvManGetPropNumber (ppvman_list_handle, ppvManHandle, E_PPVMAN_P_PROP_EVENT_STATUS, &eventStatus);
	}

	*isCaInitialized = (XBOOL)PPVMAN_FLAGS_IS_CA_INITIALIZED (eventStatus);

	return stat;
}
/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PpvManActualRemove (XPPVMAN_LIST_HANDLE ppvman_list_handle, PPVMAN_HANDLE ppvManHandle)
/*
  Description: 	Remove entry from prog manager db
  Returns    : X_OK on success, error code on failure.
  Paremeters : ppvManHandle -  handle of entry to remove.
\*----------------------------------------------------------------------------*/
{

	XDEBUG_DEFINE_FUNC(PpvManActualRemove)

	XSTATUS stat;   /* function return status */
	XSTATUS lockStat;   /* lock status */

	stat = X_OK;
	lockStat = X_ERROR;

	/* Lock PPVMAN DB */
	if (stat == X_OK) {
        lockStat = PpvManLock ();
		stat = lockStat;
	}

	if (stat == X_OK) {
		stat = XDB_CursorSetRecord(ppvman_list_handle, ppvManHandle);
	}
	if (stat == X_OK) {
		stat = XDB_FreeRec(ppvman_list_handle);
	}

	if (stat == X_OK)
	{
		PpvmanIsChanged = XTRUE;
	}

	/* UnLock PPVMAN DB */
	if (lockStat == X_OK) {
        lockStat = PpvManUnlock ();
	}

	XDEBUG_LOW_REPORT_2(0u,"finished ppvManHandle = %d,  stat = 0x%x\n",
		ppvManHandle,  stat);

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PpvManDisplayItem (XPPVMAN_LIST_HANDLE ppvman_list_handle, PPVMAN_HANDLE ppvManHandle)
/*
  Description: 	Print content of entry in prog manager db
  Returns    : X_OK on success, error code on failure.
  Paremeters : ppvManHandle -  handle of entry to display.
\*----------------------------------------------------------------------------*/
{

	XDEBUG_DEFINE_FUNC(PpvManDisplayItem)

	XSTATUS stat;  /* function return status */
	XULONG programCount;
	XCA_HANDLE_TYPE xcaHandle;
	XTIME expirationTime;
	XULONG eventStatus;
	PPVMAN_ID ppvManId;
	XULONG tempLen;
	XULONG i;
	XUCHAR timeStr[30];
	char ca_handle_str[49];

	stat = X_OK;
	programCount = 0;
	expirationTime.time = 0;
	expirationTime.milli = 0;
	eventStatus = 0;
	ppvManId = PPVMAN_ILLEGAL_ID;
	tempLen = 0;

	if (stat == X_OK) {
        stat = PpvManGetPropData (ppvman_list_handle, ppvManHandle, E_PPVMAN_P_PROP_SERV_DATA, xcaHandle.ca_info, &tempLen);
		xcaHandle.ca_info_length = tempLen;
	}
	if (stat == X_OK) {
        stat = PpvManGetPropNumber (ppvman_list_handle, ppvManHandle, E_PPVMAN_P_PROP_ID, &ppvManId);
	}
	if (stat == X_OK) {
        stat = PpvManGetPropNumber (ppvman_list_handle, ppvManHandle, E_PPVMAN_P_PROP_EXPIRATION_TIME, &(expirationTime.time));
	}
	if (stat == X_OK) {
		stat = TYPE2STR_Xtime (expirationTime, timeStr);
	}
	if (stat == X_OK) {
        stat = PpvManGetPropNumber (ppvman_list_handle, ppvManHandle, E_PPVMAN_P_PROP_EVENT_STATUS, &eventStatus);
	}
	if (stat == X_OK) {
        stat = PpvManGetPropNumber (ppvman_list_handle, ppvManHandle, E_PPVMAN_P_PROP_PROGRAM_COUNT, &programCount);
	}
	XDEBUG_LOW_REPORT_4(0u,"id:%d, handle:%d, expiration time:0x%x=%s \n",
			ppvManId, ppvManHandle, expirationTime.time, timeStr);

	XDEBUG_LOW_REPORT_4(0u,"id:%d, event status: 0x%x, program count:%d, ca handle length:%d\n",
			ppvManId, eventStatus, programCount, xcaHandle.ca_info_length);
	
	memset (ca_handle_str, 0, sizeof (ca_handle_str));
	for ( i = 0; i < xcaHandle.ca_info_length; i++) {
		sprintf (ca_handle_str + (i * 3), "%02x_", xcaHandle.ca_info[i]);
	}

	MIL_LOG_8(stat,
	DISPLAY_EVENT_INFO__PPVMAN_ID_d_PPVMAN_HANDLE_x_EXPIRATION_TIME_d_EXPIRATION_TIME_STR_s_EVENT_STATUS_d_PROGRAM_COUNT_d_CA_HANDLE_INFO_STR_s_CA_HANDLE_LENGTH_d,
	ppvManId, ppvManHandle, expirationTime.time, timeStr, eventStatus, programCount, ca_handle_str, xcaHandle.ca_info_length);

	XDEBUG_LOW_REPORT_1(0u,"ca handle: %s\n", ca_handle_str);
	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PPVMAN_Prepare (void)
/*
  Description: Initialize ppv manager db.
  Returns    : X_OK on success, error code on failure.
  Paremeters : None.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(PPVMAN_Prepare)

	XSTATUS stat = X_OK;   /* function return status */
	int os_stat= X_NDS_OS_STATUS_OK;
	int i;

	/* Initialize DB */
	if (!ppvman_db_sem ) 
	{

#ifndef SEM_DEBUG
		os_stat=X_NDS_OS_CreateSemaphore(&(ppvman_db_sem), 1);
#else
		os_stat=X_NDS_OS_CreateSemaphore(&(ppvman_db_sem), 1,"PPVMAN_DB::ppvman_db_sem");
#endif
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
	}
#endif
		if (os_stat==X_NDS_OS_STATUS_OK){
			os_stat= X_NDS_OS_RequestSemaphore (ppvman_db_sem);
		}
		if ((stat==X_OK)&&(os_stat !=X_NDS_OS_STATUS_OK)){
			stat=X_ERROR;
		}
		/*incase request failed in an error, 
		"free" semaphore"*/
		if (os_stat !=X_NDS_OS_STATUS_OK){
			ppvman_db_sem=NULL;
		}
		
		if (stat == X_OK) {
				for (i=0; i<PPVMAN_DB_MAX_INDEXES; i++) {
					memset(IndexInit+i,0,sizeof(XDB_INDEX_INIT));
					IndexInit[i].filter = NULL;
					IndexInit[i].flags = INDEX_MANUAL;
					IndexInit[i].id = i;
					IndexInit[i].max_clients = 1;
					IndexInit[i].table_id = TBL_PPVMAN;

                    IndexInit[i].linked_db_id =XDB_NO_LINK;
					IndexFreeList[i]=XFALSE;
					/* initialize ppv list */				
					open_ppvmanLists[i].ppvman_list_handle = XPPVLIST_HANDLE_ILLEGAL;				
				}
		}

		if (stat == X_OK) {
				stat = XDB_DBInit(&DbInit);
		}

		if (os_stat==X_OK){
			os_stat=(XSTATUS) X_NDS_OS_ReleaseSemaphore (ppvman_db_sem);
		}
		if ((stat==X_OK)&&(os_stat !=X_NDS_OS_STATUS_OK)){
			stat=X_ERROR;
		}
#ifndef XTVSER_FEATURE_SAFE_REMOVAL
	}
#endif
	
	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PpvManTermDB (void)
/*
  Description: Terminate ppv manager db.
  Returns    : X_OK on success, error code on failure.
  Paremeters : None.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(PpvManTermDB)

	XSTATUS stat = X_OK;   /* function return status */


	/* Terminate DB */

    if (stat == X_OK) {
		stat = XDB_DBTerm (DbInit.id);
	}

	return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS Ppvman_storeNewview(_in_ XPPVMAN_LIST_HANDLE ppvman_list_handle,
										_in_ const XUCHAR *name)
/*
Description: Store newly openend view and connect it to
				the default client.
Returns	 : X_OK on success, error code on failure.
Paremeters : 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(Ppvman_storeNewview)

	XLONG xindex = -1;
	XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR; 

	/*lock */
	if (stat == X_OK) {
		lock_stat = PpvManLock();
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat = lock_stat;
	}

	if (stat == X_OK) {
		for ( xindex = 0; xindex < PPVMAN_DB_MAX_INDEXES;xindex++) {
			if (open_ppvmanLists[xindex].ppvman_list_handle == XPPVLIST_HANDLE_ILLEGAL) {
				open_ppvmanLists[xindex].ppvman_list_handle = ppvman_list_handle;
				strncpy((char *)open_ppvmanLists[xindex].name, (char *)name, PPVMAN_LIST_MAX_NAME_SIZE);
				open_ppvmanLists[xindex].name[PPVMAN_LIST_MAX_NAME_SIZE - 1] = 0;
				break;
			}
		}
	}

	XDEBUG_HIGH_REPORT_1 (0u, "ppvman view:%d\n",xindex);
	/*unlock */
	if (lock_stat == X_OK)
		lock_stat = PpvManUnlock();
	if ((lock_stat != X_OK) && (stat == X_OK))
		stat = lock_stat;

	if ((xindex >= PPVMAN_DB_MAX_INDEXES) && (stat == X_OK)) {
		stat = X_ERROR;
	}
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS Ppvman_GetViewName(XPPVMAN_LIST_HANDLE ppvman_list_handle ,XUCHAR* handle_name)
/*
Description:
Returns  : X_OK on success, error code on failure.
Paremeters : 
\*---------------------------------------------------------------------------*/
{
	XSTATUS stat = X_OK;
	int indx = 0;

	if((stat == X_OK) && (handle_name == XNULL)){
		stat = E_CATALOG_NULL_POINTER;
	}

	if (stat == X_OK) {
		for ( indx = 0; indx < PPVMAN_DB_MAX_INDEXES;indx++) {
			if (open_ppvmanLists[indx].ppvman_list_handle == ppvman_list_handle) {
				strcpy((char *)handle_name ,(char *)open_ppvmanLists[indx].name);
				break;
			}
		}
	}

	if((stat == X_OK) && (indx == PPVMAN_DB_MAX_INDEXES)){ /* the cat_handle wasn't find */
		stat = PPVMAN_ERR_PARAM_ERROR;		
	}

	return stat; 
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS Ppvman_DB_FilterSort(PPV_DB_CURSOR db_cursor,
								  FILTER_FUNC filter,
								  SORT_FUNC sort)
/*
Description:
Returns  : X_OK on success, error code on failure.
Paremeters : 
\*---------------------------------------------------------------------------*/								  
{
	XDEBUG_DEFINE_FUNC(Ppvman_DB_FilterSort)

	XSTATUS stat=X_OK;

	stat = _XDB_IndexSetFilter(XPPVMAN_DB_CURSOR_CAST, (XDB_FILTER) filter);

	if (stat==X_OK){
	    stat = _XDB_IndexSetSort(XPPVMAN_DB_CURSOR_CAST, (XDB_SORT) sort);
	}
	    if (stat==X_OK){
		stat = XDB_IndexRefresh(XPPVMAN_DB_CURSOR_CAST);
	    }
	return (stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS Ppvman_DB_ClientAdd(PPV_DB_CLIENT *client)
/*
  Description: Unlock ppv manager db.
  Returns	 : X_OK on success, error code on failure.
  Paremeters : None.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(Ppvman_DB_ClientAdd)
	return (XDB_ClientAdd ( XDB_PPVMAN, (XDB_CLIENT **)client, XTRUE));
}	

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS Ppvman_DB_CursorAdd(PPV_DB_CLIENT client, PPV_DB_CURSOR *cursor)
/*
  Description: Unlock ppv manager db.
  Returns	 : X_OK on success, error code on failure.
  Paremeters : None.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(Ppvman_DB_CursorAdd)

	XSTATUS	status;

	status= XDB_CursorAdd(client, (XDB_CURSOR **)cursor);

	if (!status)
		status = XDB_CursorSetTable ( *cursor, TBL_PPVMAN );

	return (status);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS Ppvman_DB_Clever_Refresh(PPV_DB_CURSOR db_cursor,
									 PPVMAN_HANDLE ppvman_handle)
/*
  Description: 
  Returns	 : X_OK on success, error code on failure.
  Paremeters : None.
\*----------------------------------------------------------------------------*/									 
{
    XDEBUG_DEFINE_FUNC(Ppvman_DB_Clever_Refresh)

	XSTATUS stat = X_OK;

	stat = XDB_CursorSetRecord(XPPVMAN_DB_CURSOR_CAST, ppvman_handle);

	if(stat == X_OK)
		stat = _XDB_IndexRepositionAll(XPPVMAN_DB_CURSOR_CAST);

	return (stat);
}

/*----------------------------------------------------------------------------*/
PUBFUNC XSTATUS Ppvman_notifyPropertyChanged(XPPVMAN_LIST_HANDLE ppvman_list_handle,
											  PPVMAN_HANDLE prog_handle,
											  PPVMAN_P_PROP prop_num,
											  XBOOL notify_clients)
/*
  Description: 
  Returns	 : X_OK on success, error code on failure.
  Paremeters : None.
\*----------------------------------------------------------------------------*/									 
{
	XDEBUG_DEFINE_FUNC(Ppvman_notifyPropertyChanged)
	XSTATUS stat = X_OK;
	XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;
	PPVMAN_P_PROP ex_prop_num;
	PSC_EVENT_DATA event_data; 


	stat = PPVMAN_GetId(ppvman_list_handle, prog_handle, &prog_id);

	if (stat == X_OK) {
		switch (prop_num) {
		case E_PPVMAN_P_PROP_SERV_DATA_LENGTH:
			ex_prop_num =  E_PPVMAN_PROP_CA_SERV_DATA_LENGTH;
			break;
		case E_PPVMAN_P_PROP_SERV_DATA:
			ex_prop_num =  E_PPVMAN_PROP_CA_SERV_DATA;
			break;			
		case E_PPVMAN_P_PROP_EXPIRATION_TIME:
			ex_prop_num =  E_PPVMAN_PROP_EXPIRATION_TIME;
			break;
		case E_PPVMAN_P_PROP_EVENT_STATUS:
			ex_prop_num =  E_PPVMAN_PROP_IS_VIEWED;
			break;
		case E_PPVMAN_P_PROP_PROGRAM_COUNT:
			ex_prop_num =  E_PPVMAN_PROP_NUM_PROGRAMS;
			break;
		default:
			ex_prop_num = prop_num;
			break;			
		}	

		/* send internal notification to other psc modules */
		event_data.catalog_data.prog_id = prog_id;
		event_data.catalog_data.prop_num = ex_prop_num;
		XDEBUG_LOW_REPORT_2(0u," Notify to XTV prog_id = %d prop_num = %d changed\n", prog_id, ex_prop_num);		

		/* NOTE: This Ppvman_notifyPropertyChanged() funtion is called inside PPVMANlock(). 
		  * So whoever wants to handle PPVMAN property update while also dealing with cataloglock(), 
		  * should post a message into their own task and handle it there.
		  * Otherwise the order of PPVMANlock() and Cataloglock() would change and result in a deadlock(as 
		  * other clients always lock catalog first and then the other semaphores like PPVMAN).
		  */
		  
	  	stat = RENTAL_EXPIRY_Notify(E_PSC_EVENT_PPVMAN_PROP_CHANGED,&event_data);
	
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PpvManLock (void)
/*
  Description: Lock ppv manager db.
  Returns    : X_OK on success, error code on failure.
  Paremeters : None.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(PpvManLock)

	XSTATUS stat;  /* function return status */

	stat = X_OK;

	if (stat == X_OK) {
		stat = XDB_WriteLock(PpvManDbClient);
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PpvManUnlock (void)
/*
  Description: Unlock ppv manager db.
  Returns    : X_OK on success, error code on failure.
  Paremeters : None.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(PpvManUnlock)

	XSTATUS stat; /* function return status */

	stat = X_OK;

	if (stat == X_OK) {
		stat = XDB_WriteUnlock(PpvManDbClient);
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PpvManSetPropNumber(XPPVMAN_LIST_HANDLE ppvman_list_handle, PPVMAN_HANDLE ppvManHandle, PPVMAN_P_PROP propNum, XULONG propVal)
/*
  Description: Set numeric property in ppv manager db.
  Returns    : X_OK on success, error code on failure.
  Paremeters : 	ppvManHandle - handle to ppv manager db.
				propNum - number of property to set.
				propVal - value to set for property.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(PpvManSetPropNumber)

	XSTATUS stat;   /* function return status */
	XBOOL isAlloc;  /* Whether db record is allocated (valid) */
	XSTATUS lockStat;   /* lock status */

	stat = X_OK;
	lockStat = X_ERROR;

	/* Lock PPVMAN DB */
	if (stat == X_OK) {
        lockStat = PpvManLock ();
		stat = lockStat;
	}

	if (stat == X_OK) {
		stat = XDB_CursorSetRecord(ppvman_list_handle, ppvManHandle);
	}
	if (stat == X_OK) {
		stat = XDB_IsAlloc(ppvman_list_handle, &isAlloc);
	}
	if ((stat == X_OK) && (isAlloc == XTRUE)) {
		stat = XDB_GetSetNumProp(ppvman_list_handle, propNum, 0, &propVal, XTRUE);
	}

	/* notify clients property has changed */	
	if (stat == X_OK) 
	{
		switch (propNum) {
			case E_PPVMAN_P_PROP_EXPIRATION_TIME:
				stat = PPVMAN_CommitItem (ppvman_list_handle, ppvManHandle);
				break;
			default:
				break;
		}
	}
	
	if (stat == X_OK)
		stat = Ppvman_notifyPropertyChanged(ppvman_list_handle, ppvManHandle, propNum, XFALSE);
	
	if (isAlloc == XFALSE) {
		stat = PPVMAN_ERR_INVALID_HANDLE;
	}

	/* UnLock PPVMAN DB */
	if (lockStat == X_OK) {
        lockStat = PpvManUnlock ();
	}

	return stat;
}


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PpvManGetPropNumber(XPPVMAN_LIST_HANDLE ppvman_list_handle, PPVMAN_HANDLE ppvManHandle, PPVMAN_P_PROP propNum, XULONG *propVal)
/*
  Description: Get numeric property from ppv manager db.
  Returns    : X_OK on success, error code on failure.
  Paremeters : 	ppvManHandle - handle to ppv manager db.
				propNum - number of property to get.
				propVal - value to get for property.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(PpvManGetPropNumber)

	XSTATUS stat;   /* function return status */
	XBOOL isAlloc;    /* Whether db record is allocated (valid) */
	XSTATUS lockStat;   /* lock status */

	stat = X_OK;
	lockStat = X_ERROR;

	/* Lock PPVMAN DB */
	if (stat == X_OK) {
        lockStat = PpvManLock ();
		stat = lockStat;
	}

	if (stat == X_OK) {
		stat = XDB_CursorSetRecord(ppvman_list_handle, ppvManHandle);
	}
	if (stat == X_OK) {
		stat=XDB_IsAlloc(ppvman_list_handle, &isAlloc);
	}
	if ((stat == X_OK) && (isAlloc == XTRUE)) {
		stat = XDB_GetSetNumProp(ppvman_list_handle, propNum, 0, propVal, XFALSE);
	}
	if (isAlloc == XFALSE) {
		stat = PPVMAN_ERR_INVALID_HANDLE;
	}

	XDEBUG_ASSERT(stat != XSTATUS_NOT_INITIALIZED);

	/* UnLock PPVMAN DB */
	if (lockStat == X_OK) {
        lockStat = PpvManUnlock ();
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PpvManSetPropData(XPPVMAN_LIST_HANDLE ppvman_list_handle, PPVMAN_HANDLE ppvManHandle, PPVMAN_P_PROP propNum, XUCHAR *propVal, XULONG propLen)
/*
  Description: Set data property in ppv manager db.
  Returns    : X_OK on success, error code on failure.
  Paremeters : 	ppvManHandle - handle to ppv manager db.
				propNum - number of property to set.
				propVal - value to set for property.
				propLen - length of data.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(PpvManSetPropData)

	XSTATUS stat;  /* function return status */
	XBOOL isAlloc; /* Whether db record is allocated (valid) */
	XUSHORT  propMaxLen;
	XDB_PROP_FLAGS  propFlags;
	XSTATUS lockStat;   /* lock status */

	stat = X_OK;
	propMaxLen = 0;
	propFlags = (XDB_PROP_FLAGS)0;
	lockStat = X_ERROR;

	/* Lock PPVMAN DB */
	if (stat == X_OK) {
        lockStat = PpvManLock ();
		stat = lockStat;
	}

	if (stat == X_OK) {
		stat = XDB_CursorSetRecord(ppvman_list_handle, ppvManHandle);
	}
	if (stat == X_OK) {
		stat=XDB_IsAlloc(ppvman_list_handle, &isAlloc);
	}
	if ((stat == X_OK) && (isAlloc == XTRUE)) {
		stat = XDB_GetPropInfo(ppvman_list_handle, propNum, &propMaxLen, &propFlags);
	}
	if ((stat == X_OK) && (propMaxLen < propLen)) {
		stat = PPVMAN_ERR_PARAM_ERROR;
	}
	if ((stat == X_OK) && (isAlloc == XTRUE)) {
		stat = XDB_GetSetProp(ppvman_list_handle, propNum, 0, propVal, propLen, XTRUE);
	}
	/* for ca record handle - set length field as well */
	if ((stat == X_OK) && (isAlloc == XTRUE) && (propNum == E_PPVMAN_P_PROP_SERV_DATA)) {
        stat = PpvManSetPropNumber (ppvman_list_handle, ppvManHandle, E_PPVMAN_P_PROP_SERV_DATA_LENGTH, propLen);
	}
	
	if (stat == X_OK)
		stat = Ppvman_notifyPropertyChanged(ppvman_list_handle, ppvManHandle, propNum, XFALSE);
	
	if (isAlloc == XFALSE) {
		stat = PPVMAN_ERR_INVALID_HANDLE;
	}

	/* UnLock PPVMAN DB */
	if (lockStat == X_OK) {
        lockStat = PpvManUnlock ();
	}

	return stat;
}


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PpvManGetPropData(XPPVMAN_LIST_HANDLE ppvman_list_handle,  PPVMAN_HANDLE ppvManHandle, PPVMAN_P_PROP propNum, XUCHAR *propVal, XULONG *propLen)
/*
  Description: Get data property from ppv manager db.
  Returns    : X_OK on success, error code on failure.
  Paremeters : 	ppvManHandle - handle to ppv manager db.
				propNum - number of property to get.
				propVal - value to get for property.
				propLen - length of data.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(PpvManGetPropData)

	XSTATUS stat;  /* function return status */
	XBOOL isAlloc;  /* Whether db record is allocated (valid) */
	XULONG len;   /* length of property stored */
	XSTATUS lockStat;   /* lock status */

	stat = X_OK;
	len = 1;
	lockStat = X_ERROR;

	/* Lock PPVMAN DB */
	if (stat == X_OK) {
        lockStat = PpvManLock ();
		stat = lockStat;
	}

	if (stat == X_OK) {
		stat = XDB_CursorSetRecord(ppvman_list_handle, ppvManHandle);
	}
	if (stat == X_OK) {
		stat=XDB_IsAlloc(ppvman_list_handle, &isAlloc);
	}
	/* for ca record handle used store length from db (no other data properties) */
	if ((stat == X_OK) && (isAlloc == XTRUE)) {
		if (propNum == E_PPVMAN_P_PROP_SERV_DATA) {
            stat = PpvManGetPropNumber (ppvman_list_handle, ppvManHandle, E_PPVMAN_P_PROP_SERV_DATA_LENGTH, &len);
		}
		*propLen = len;
	}
	if ((stat == X_OK) && (isAlloc == XTRUE)) {
		stat = XDB_GetSetProp(ppvman_list_handle, propNum, 0, propVal, *propLen, XFALSE);
	}
	if (isAlloc == XFALSE) {
		stat = PPVMAN_ERR_INVALID_HANDLE;
	}

	XDEBUG_ASSERT(stat != XSTATUS_NOT_INITIALIZED);

	/* UnLock PPVMAN DB */
	if (lockStat == X_OK) {
        lockStat = PpvManUnlock ();
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PpvManGetNumItems(XPPVMAN_LIST_HANDLE ppvman_list_handle, XUSHORT *numItems)
/*
  Description: Get number of items in ppv manager db.
  Returns    : X_OK on success, error code on failure.
  Paremeters : 	numItems - number of items in ppv manager db.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(PpvManGetNumItems)

	XSTATUS stat; /* function return status */
	XSTATUS lockStat;   /* lock status */

	stat = X_OK;
	lockStat = X_ERROR;

	/* Lock PPVMAN DB */
	if (stat == X_OK) {
        lockStat = PpvManLock ();
		stat = lockStat;
	}

	if (stat == X_OK) {
    	stat = XDB_IndexGetNumItems(ppvman_list_handle, numItems);
	}

	/* UnLock PPVMAN DB */
	if (lockStat == X_OK) {
        lockStat = PpvManUnlock ();
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PpvManGetItem(XPPVMAN_LIST_HANDLE ppvman_list_handle, XULONG indx, PPVMAN_HANDLE *ppvManHandle)
/*
  Description: Get item in specific index in ppvman db.
  Returns    : X_OK on success, error code on failure.
  Paremeters : 	indx - index of item in ppv manager db.
				ppvManHandle - handle to that event in db, set to illegal if
								not found.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(PpvManGetItem)

	XSTATUS stat;  /* function return status */
	XUSHORT dbEntry;  /* record number from db */
	XSTATUS lockStat;   /* lock status */

	stat = X_OK;
	lockStat = X_ERROR;

	/* Lock PPVMAN DB */
	if (stat == X_OK) {
        lockStat = PpvManLock ();
		stat = lockStat;
	}

	if (stat == X_OK) {
        stat = XDB_IndexSetItem(ppvman_list_handle, (XUSHORT)indx);
	}

	if (stat == X_OK) {
		stat = XDB_CursorGetRecord(ppvman_list_handle, &dbEntry);
	}
	if (stat == X_OK) {
		*ppvManHandle = dbEntry;
	} else {
		*ppvManHandle = PPVMAN_ILLEGAL_HANDLE;
	}

	/* UnLock PPVMAN DB */
	if (lockStat == X_OK) {
        lockStat = PpvManUnlock ();
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PpvManFreeHandle(PPVMAN_HANDLE ppvManHandle)
/*
  Description: Free handle to ppvman db.
  Returns    : X_OK on success, error code on failure.
  Paremeters : 	ppvManHandle - handle to free.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(PpvManFreeHandle)

	XSTATUS stat; /* function return status */

	stat = X_OK;

	return stat;
}



/*----------------------------------------------------------------------------*/
PRVFUNC	XSTATUS	PpvManUpdateVersion(_in_ XUCHAR currentVersion,
                                     _in_ XUCHAR prevVersion)
                                     /*
  Description: 
  Returns    : 
  Paremeters : 
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(PpvManUpdateVersion)


    XSTATUS	stat = X_OK;
	    XDEBUG_HIGH_REPORT_2(0u,"old=%d,new=%d\n",	prevVersion, currentVersion);


#ifdef SUPPORT_ROLL_FORWARD_PPVMAN_PROPERTIES_CORRECTION

    if(( stat == X_OK )	&& ( prevVersion < (XTV_CATALOG_VERSION_MOR_PRIORITY_UPDATE)) && (currentVersion>=(XTV_CATALOG_VERSION_MOR_PRIORITY_UPDATE)))
    {
        stat = PpvManUpdateNewVersionMOR1471();
    }
#endif /*SUPPORT_ROLL_FORWARD_PPVMAN_PROPERTIES_CORRECTION*/

    return CATALOG_DEBUG_RETURN	(stat);
}
/*---------------------------------------------------------------------------*/
#ifdef SUPPORT_ROLL_FORWARD_PPVMAN_PROPERTIES_CORRECTION
PRVFUNC	XSTATUS	PpvManUpdateNewVersionMOR1471 (void)
/*!<
\Description: Updates PPV events entries. 
              Ugly patch for a very ugly bug. DO NOT REUSE THIS CODE. It fixes a very SPECIFIC bug (CQ57569 & CQ57103)
			  When rolling forward from MOR-Viasat ER17 to ER22 etc... need to fix PPV properties
              in the PPVman database because these properties were set incorrectly by the EPG.
			  In order to detect whether the data in the DB is incorrect, we need to check if EED is BAD_EXPIRATION_DATE (=1)
			  The following needs to therefore be changed:
			    1. exp date 
                2. revert ca_service_data 
                3. set ppv_is_valid to true 

\Parameters:
\Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(PpvManUpdateNewVersionMOR1471)

    XSTATUS	stat = X_OK;
    XSTATUS	item_stat =	X_OK;
    XCATHANDLE cat_handle =	XCATHANDLE_ILLEGAL;
    XSTATUS	cat_lock_stat =	X_ERROR;					/*catalog lock*/
    XSTATUS ppv_lock_stat = X_ERROR;                    /*ppv lock*/
    XPROGHANDLE	prog_handle	= XPROGHANDLE_ILLEGAL;		/* program handle */
    PPVMAN_HANDLE ppvManHandle = PPVMAN_ILLEGAL_HANDLE;
    PPVMAN_ID ppvManId = PPVMAN_ILLEGAL_ID;
    XULONG i = 0, num =	0; /* searching	on catalog */
    XULONG eventStatus = 0;

    XTIME eed_time = XTIME_NULL;			/* EED */
    XTIME exp_time = XTIME_NULL;			/* EXP */

    XDATA ca_data;                          /*original ca service id */
    XDATA new_ca_data;
    XUCHAR ca_data_array[XCA_SERV_DATA_MAX_LEN];
    XUCHAR new_ca_data_array[XCA_SERV_DATA_MAX_LEN];
    XUSHORT ca_length = 0;                  /*length of service id*/        
    XPPVMAN_LIST_HANDLE ppvman_list_handle = XPPVLIST_HANDLE_ILLEGAL;	

    ca_data.data = (XUCHAR*)ca_data_array;
    new_ca_data.data = (XUCHAR*)new_ca_data_array;

    if (stat ==	X_OK) {
        stat = CATALOG_GetInternalHandle(&cat_handle);
	 stat = PPVMAN_GetInternalHandle(&ppvman_list_handle);
    }
    /* Lock catalog DB */
    if (stat ==	X_OK) {
        cat_lock_stat =	XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    /* Lock PPVMAN DB */
    if (stat == X_OK) {
        ppv_lock_stat = PpvManLock ();
        stat = ppv_lock_stat;
    }

    if (stat ==	X_OK) {
        stat = XCATALOG_GetNumItems(cat_handle,	&num);
    }

    if (stat ==	X_OK) 
    {
        for	(i = 0 ; i < num ; i++)	{

            /*reset item_stat*/
            item_stat = X_OK;

            item_stat = XCATALOG_GetItem (cat_handle,&prog_handle, i);


            if(item_stat !=	X_OK)
                continue;

            /* Get EED (virtual catalog property which is from the PPVman) */
            if(item_stat ==	X_OK) {
                item_stat =	 XCATALOG_GetPropNumber	(cat_handle,prog_handle, E_XCATALOG_PROP_DELETION_TIME_ENDED,(XULONG*)&(eed_time.time));
            }

            /* Get EXP */
            if(item_stat ==	X_OK) {
                item_stat =	XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_EXPIRATION_TIME,(XULONG*)&(exp_time.time));
            }

            /* Get program ppv manager id */
            if (item_stat == X_OK) {
                item_stat = XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_PPVMAN_ID,&ppvManId);
            }

            /* Find entry in ppv manager interface */
            if ((item_stat == X_OK) && (ppvManId != PPVMAN_ILLEGAL_ID)) {
                item_stat = PPVMAN_FindById (ppvman_list_handle, ppvManId, &ppvManHandle);
            }

            /* if it's a ppv event */
            if ((item_stat==X_OK) && (ppvManHandle != PPVMAN_ILLEGAL_HANDLE))
            {
                /* if EED is BAD and EXP is	not	bad - 
                need to change
                1. exp date
                2. revert ca_service_data 
                3. set ppv_is_valid to true */
                if ((eed_time.time == BAD_EXPIRATION_DATE) && (exp_time.time != BAD_EXPIRATION_DATE) && (exp_time.time != 0))
                {
                    /* Set expiration time to EXP from ctlg db (use internal function) */
                    if (item_stat == X_OK) 
                    {
                        item_stat = PpvManSetPropNumber (ppvman_list_handle, ppvManHandle, E_PPVMAN_P_PROP_EXPIRATION_TIME, exp_time.time);
                    }


                    /*In ER17 ca_service was set incorrectly by the EPG, needs to be fixed */
                    item_stat = X_OK;

                    /*get CA data length from ctlg db, because in ppvman for some reason it's not updated */                
                    item_stat = XINFO_Read_Prop_Num (cat_handle, prog_handle,
                        E_XCATALOG_PROP_CA_SERV_DATA_LENGTH, (XULONG *) & ca_length);

                    if ((item_stat == X_OK) && (ca_length > 0)) 
                    {
                        XDEBUG_ASSERT(ca_length<=XCA_SERV_DATA_MAX_LEN);
                        ca_data.length = ca_length;
                        item_stat = XINFO_Read_Prop_Data (cat_handle, prog_handle,
                            E_XCATALOG_PROP_CA_SERV_DATA, &ca_data);

                        /*debug*/
                        XDEBUG_HIGH_REPORT_8(0u,"CA_HANDLE OLD = %d %d %d %d %d %d %d %d",
                            ca_data.data[0], ca_data.data[1], ca_data.data[2], ca_data.data[3],
                            ca_data.data[4], ca_data.data[5], ca_data.data[6], ca_data.data[7] );


                        /* Fix ca data and write in db's */
                        if (item_stat == X_OK)
                        {
                            new_ca_data.length = ca_data.length;

                            /* copy first 2 bits without changing */
                            new_ca_data.data[0] = ca_data.data[0];
                            new_ca_data.data[1] = ca_data.data[1];

                            /* revert 2 places of slot id (2,3 -> 3,2) */
                            new_ca_data.data[2] = ca_data.data[3];
                            new_ca_data.data[3] = ca_data.data[2];

                            /* revert 4 last places of ca service id (4,5,6,7 -> 7,6,5,4) */
                            new_ca_data.data[4] = ca_data.data[7];
                            new_ca_data.data[5] = ca_data.data[6];
                            new_ca_data.data[6] = ca_data.data[5];
                            new_ca_data.data[7] = ca_data.data[4];

                            /*debug - TEMP*/
                            XDEBUG_HIGH_REPORT_8(0u,"CA_HANDLE NEW = %d %d %d %d %d %d %d %d",
                                new_ca_data.data[0], new_ca_data.data[1], new_ca_data.data[2], new_ca_data.data[3],
                                new_ca_data.data[4], new_ca_data.data[5], new_ca_data.data[6], new_ca_data.data[7] );                    

#ifdef SUPPORT_OLD_XCA

                            /* write in catalog DB */
                            item_stat = XINFO_Write_Prop_Data (cat_handle, prog_handle,
                                E_XCATALOG_PROP_CA_SERV_DATA, &new_ca_data);

#endif

                            /* write in ppvman db */
                            if (item_stat == X_OK) {
                                item_stat = PpvManSetPropData(ppvman_list_handle, ppvManHandle, E_PPVMAN_P_PROP_SERV_DATA, new_ca_data.data, new_ca_data.length);
                            }


                            /* Set is_valid to true only after reverting the ca_service data, because now we know that the service data is OK  */
                            if (item_stat == X_OK) {
                                item_stat = PpvManGetPropNumber (ppvman_list_handle, ppvManHandle, E_PPVMAN_P_PROP_EVENT_STATUS, &eventStatus);

                                if(item_stat == X_OK){
                                    PPVMAN_FLAGS_SET_VALID(eventStatus);
                                    item_stat = PpvManSetPropNumber (ppvman_list_handle, ppvManHandle, E_PPVMAN_P_PROP_EVENT_STATUS, eventStatus);
                                }
                            }
                        }
                    }/* if ca_data_len >0 */

                    /* debug */                      
                    CATALOG_ShortDisplayProg(cat_handle,prog_handle);
                }/* eed time is bad */
            } /* if ppv event */





            if (item_stat != X_OK) {
                if (stat ==	X_OK)
                    stat = item_stat; /* keep the error	in stat	(the func returned value) */

                XDEBUG_HIGH_REPORT_3(0u,"PPVMAN NEW VERSION MOR 1471 PROGRAMS:	update failed: prog_handle=%d, index=%d, stat=0x%x\n",
                    prog_handle, i,	stat);
            }
        } /* for loop */


    } /* if stat ==X_OK */
            /* UnLock PPVMAN DB */
            if (ppv_lock_stat == X_OK) 
                ppv_lock_stat = PpvManUnlock ();
            if ((ppv_lock_stat != X_OK)	&& (stat ==	X_OK))
                stat = ppv_lock_stat;

            /*unlock catalog*/
            if (cat_lock_stat == X_OK)
                cat_lock_stat =	XCATALOG_Unlock	(cat_handle);
            if ((cat_lock_stat != X_OK)	&& (stat ==	X_OK))
                stat = cat_lock_stat;

            XDEBUG_HIGH_REPORT_1(0u,"PPVman MOR update finished:	stat=%d\n",	stat);
            
            return CATALOG_DEBUG_RETURN	(stat);
}
#endif /* SUPPORT_ROLL_FORWARD_PPVMAN_PROPERTIES_CORRECTION */
/*************************\
 END OF FILE:  ppvman.c
\*************************/

