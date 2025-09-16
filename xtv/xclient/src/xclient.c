/*****************************************************************************\
Copyright (C) 2003  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Implementation details:

===========================================================================
VSS file:    $Workfile: xclient.c $    $Revision: 48 $
VSS last change:    $Author: Sarmon $    $Date: 7/12/04 6:43p $    $Modtime: 7/12/04 12:15p $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */

#include "xdebug_ng.h"
#include "xclient_common.h"
#include "xutils.h"
#include "xclient_version.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define LACK_OF_MEMORY

enum _indexes {     /* NEW DB */
    NDX_XCLIENT = 0,
    NDX_LAST                 /* Dummy - indicates last prop. */
} INDEXES ;

enum _tables {
    TBL_XCLIENT = 0,
    TBL_LAST                 /* Dummy - indicates last prop. */
} TABLES;

typedef struct XCLIENT_ENTRY_
{
    XCLIENT_ID	clientID;
    XUSHORT	clientDBHandle;
    XCLIENT_notifyFUNC	notifyFunc;     /* Notify function of client */
    XCLIENT_NOTIFY_TYPE notifyType;		/* Notify type of client*/
    XBOOL	isOpen;			/* If true - client is running*/
}
XCLIENT_ENTRY;

typedef struct XCLIENT_BROADCAST_ENTRY_
{
	XUCHAR				clientName[XCLIENT_MAX_NAME_LEN+1]; /* Unique name of the client */
    XCLIENT_notifyFUNC	notifyFunc;							/* Notify function of client */
    XCLIENT_NOTIFY_TYPE notifyType;							/* Notify type of client*/
	XBOOL				isFree;								/* Whether the entry is free */
	XBOOL				isActive;							/* Whether the broadcast mechanism for this client is currently active */
} XCLIENT_BROADCAST_ENTRY;

/*internal property map - hide internal properties*/
typedef enum XCLIENT_PROP_INTERNAL_ {
    E_XCLIENT_PROP_DB_NULLMAP = E_XCLIENT_PROP_RESERVED_5    /* DB nullmap */
} XCLIENT_PROP_INTERNAL;

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* version string for WHAT.COM */
const char* XCLT_VersionString = XTVSER_VERSION_STRING("XCLT", XCLIENT_VERSION);

/*****************************************************************************\
  \Variables
\*****************************************************************************/
XDEBUG_DEFINE_VAR(XCLT)
XDEBUG_DEFINE_FILE(__FILE__, XCLT)

static XDB_PROP Props[] = {
                              { E_XCLIENT_PROP_ID, XDB_PROP_ULONG | XDB_PROP_PRIMARY | XDB_PROP_SEQ, 1 },
                              { E_XCLIENT_PROP_NAME, XDB_PROP_CHAR | XDB_PROP_STRING | XDB_PROP_PRIMARY, XCLIENT_MAX_NAME_LEN },
                              { E_XCLIENT_PROP_MAX_PRIORITY, XDB_PROP_ULONG | XDB_PROP_PRIMARY, 1 },
                              { E_XCLIENT_PROP_MIN_PRIORITY, XDB_PROP_ULONG | XDB_PROP_PRIMARY, 1 },
                              { E_XCLIENT_PROP_BOOKING_PRIORITY, XDB_PROP_ULONG | XDB_PROP_PRIMARY, 1 },
                              { E_XCLIENT_PROP_EVENT_MASK_ALL_ITEMS, XDB_PROP_ULONG | XDB_PROP_PRIMARY, 1 },
                              { E_XCLIENT_PROP_EVENT_MASK_PRIVATE_ITEMS, XDB_PROP_ULONG | XDB_PROP_PRIMARY, 1 },
                              { E_XCLIENT_PROP_VERSION, XDB_PROP_ULONG | XDB_PROP_PRIMARY, 1 },
                              { E_XCLIENT_PROP_EVENT_MASK_XCON_DESTINATION, XDB_PROP_ULONG | XDB_PROP_PRIMARY, 1 },
                              { E_XCLIENT_PROP_RESERVED_1, XDB_PROP_ULONG | XDB_PROP_PRIMARY, 1 },
                              { E_XCLIENT_PROP_RESERVED_2, XDB_PROP_ULONG | XDB_PROP_PRIMARY, 1 },
                              { E_XCLIENT_PROP_RESERVED_3, XDB_PROP_ULONG | XDB_PROP_PRIMARY, 1 },
                              { E_XCLIENT_PROP_RESERVED_4, XDB_PROP_ULONG | XDB_PROP_PRIMARY, 1 },
                              { E_XCLIENT_PROP_APP_DATA_CACHED, XDB_PROP_UCHAR | XDB_PROP_PRIMARY, XCLIENT_APP_DATA_CACHED_LEN },
                              { E_XCLIENT_PROP_DB_NULLMAP, XDB_PROP_ULONG | XDB_PROP_NULLMAP | XDB_PROP_PRIMARY, 1 },
#ifndef LACK_OF_MEMORY
                              { E_XCLIENT_PROP_APP_DATA_EXTENDED, XDB_PROP_UCHAR , XCLIENT_APP_DATA_EXTENDED_LEN }
#endif
                          };

static XDB_INDEX_INIT Index_init[] = {
                                         {
                                             NDX_XCLIENT,      // index id
                                             TBL_XCLIENT,      // table id
                                             NULL,             // sort string
                                             NULL,             // filter string
                                             INDEX_AUTO,   	 // flags
                                             1,               // max_clients
											 NULL,
											 XDB_NO_LINK
											 
                                         }
                                     };


static XDB_TABLE_INIT Tbl_init[] = {
                                       {
                                           TBL_XCLIENT,          // XUSHORT      index;
                                           2,                    // XULONG       schema;
                                           XCLIENT_DB_FILE_NAME,   // XCHAR[32]    filename;
                                           XELEMENTS(Props),     // XUCHAR       num_props;
                                           Props,                // TBL_PROP     *props;
                                           XCLIENT_MAX_CLIENT_NUM,       // XSHORT       max_records;
                                           XCLIENT_MAX_CLIENT_NUM,       // XSHORT       max_cached;
                                           0,
                                           5,                   // XUCHAR       max_listeners;
										   XTRUE ,              // XBOOL		is_use_backup;
                                           XDB_TYPE_FLAT
                                       }
                                   };

static XDB_INIT Db_init = {
                              XDB_XCLIENT,             // XUSHORT      id;
                              0,                       // XULONG       version;
                              Tbl_init,                // TBL_INIT     *db_inits;
                              XELEMENTS(Tbl_init),     // XUSHORT      num_tables;
                              Index_init,              // INDEX_INIT   *index_inits;
                              XELEMENTS(Index_init),   // XUSHORT      num_indexes;
                              1,   						// XUSHORT      num_cursors;
                              1,   						// XUSHORT      num_clients;
                              NULL,                    // TRANS_INIT   trans_init;
                              5000,                    // XLONG        max_lock_milli;
                              3000                  // XLONG        flush_milli; !!!
                          };

/* DB client and cursor */
static XDB_CLIENT *XclientDbClient = XNULL;
static XDB_CURSOR *XclientDbCursor = XNULL;


static XCLIENT_ENTRY ClientEntries[XCLIENT_MAX_CLIENT_NUM];  /* Entries of registered clients. */

static XCLIENT_BROADCAST_ENTRY BroadcastEntries[XCLIENT_MAX_CLIENT_NUM]; /* Entries of broadcast-registered clients. */

static XLOCATOR destinations[XPVR_MAX_XCLIENT_DESTINATIONS];

/*default event notification functions*/
static XCLIENT_notifyFUNC DefaultFunctions[E_XCLIENT_NOTIFY_TYPE_LAST];

/* stored fatal status of xclient module */
static XSTATUS Xclient_fatal_stat = X_ERROR;

static XBOOL Is_XclientDB_Active = XFALSE;

static XULONG	Is_event_group_active = 0xFFFFFFFF; /* set all groups active by default */

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS XCLIENT_FillList(void);

PRVFUNC XSTATUS XCLIENT_CheckDb(void);

PRVFUNC XSTATUS XCLIENT_NewClient(_in_ XSTRING clientName,
                                  _out_ XCLIENT_ID *pClientID);

PRVFUNC XSTATUS XCLIENT_FindByNameInDB(_in_ XUCHAR *clientName,
                                       _out_ XCLIENT_ENTRY* pClientEntry);

PRVFUNC XSTATUS XCLIENT_AddToDB(_in_ XUCHAR *clientName,
                                _out_ XCLIENT_ENTRY* pClientEntry);

PRVFUNC XSTATUS XCLIENT_RemoveFromDB(_in_ XCLIENT_ENTRY clientEntry);

PRVFUNC XSTATUS XCLIENT_GetIndexByClientID(_in_ XCLIENT_ID clientID,
        _out_ XLONG *pIndex);

PRVFUNC XSTATUS XCLIENT_EntryIsValid(_in_ XCLIENT_ID clientID,
                                     _out_ XBOOL* pBusy);

PRVFUNC XSTATUS XCLIENT_FreeEntry(_in_ XCLIENT_ID clientID);

PRVFUNC XSTATUS XCLIENT_GetEventGroup(_in_ XUSHORT event,
                                      _in_ XCLIENT_EVENT_MASK *pEventGroup);

PRVFUNC XSTATUS XCLIENT_GenerateMsg(_in_ XUSHORT event,
                                    _in_ XULONG id,
                                    _in_ XULONG msg_param,
                                    _out_ XCLIENT_notifyParams *pNotifyParams);

PRVFUNC XSTATUS XCLIENT_CleanupResources(_in_ XCLIENT_ID client_id);

PRVFUNC XSTATUS XCLIENT_CheckDestination(XCLIENT_ID clientID,
										 XLOCATOR	*pDestination,
										 XBOOL* pbDestinationInClient,
										 XCLIENT_EVENT_MASK* pMaskDestination);

PRVFUNC XSTATUS XCLIENT_IsPropSet( _in_ XCLIENT_ID clientID,
								  _in_ XCLIENT_PROP prop_num,
								  _out_ XBOOL* pIsSet );

PRVFUNC XSTATUS XCLIENT_IsNotify(XCLIENT_ID clientID,
								 XCLIENT_EVENT_MASK eventGroup,
								 XCLIENT_NOTIFY_FILTER_DATA* pNotify_filter_data,
								 XBOOL* pIsNotify);

PRVFUNC XSTATUS XCLIENT_SetFatalErrorInfo (XSTATUS fatal_stat);
PRVFUNC XSTATUS XCLIENT_GetFatalError (void);

PRVFUNC XSTATUS XCLIENT_FindBroadcastClientByName (_in_		XUCHAR *clientName,
												   _out_	XCLIENT_BROADCAST_ENTRY** pBroadcastEntry);

PRVFUNC XSTATUS XCLIENT_NewBroadcastClient (_in_		XUCHAR *clientName,
											_in_		XCLIENT_NOTIFY_TYPE notify_type,
											_in_		XCLIENT_notifyFUNC func,
											_out_		XCLIENT_BROADCAST_ENTRY** pBroadcastEntry);

PRVFUNC XSTATUS XCLIENT_TermPvrMode (void);

PRVFUNC XBOOL XCLIENT_IsMsgGroupActive ( _in_ XCLIENT_MSG_GROUP msg_group );

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_Init (void)
{
    XDEBUG_DEFINE_FUNC(XCLIENT_Init)

	XLONG i;
    XSTATUS stat = X_OK;

	#ifdef XDEBUG_CONFIG_RUNTIME_SUPPORT
		stat = XDEBUG_REGISTER(XCLT, XFALSE, NORMAL_DEBUG, XCLT_VersionString, XDEBUG_UNIT_TEST_NONE);
	#else
		stat = XDEBUG_REGISTER(XCLT, XTRUE, NORMAL_DEBUG, XCLT_VersionString, XDEBUG_UNIT_TEST_NONE);
	#endif
	if (stat != XSTATUS_OK)
	{
		XDEBUG_WARNING_1(0u, "XCLIENT_Init: XDEBUG_REGISTER failed (status = %d)", stat);
		stat = XSTATUS_OK;
	}

	XDEBUG_APIENTER_0(0u, "Started");

	XCLIENT_SetFatalErrorInfo (X_OK);

    /*clear arrays*/
    for ( i = 0; i < XCLIENT_MAX_CLIENT_NUM; i++) {
        ClientEntries[i].clientID = XCLIENT_ILLEGAL_ID;
        ClientEntries[i].notifyFunc = XNULL;
        ClientEntries[i].notifyType = E_XCLIENT_NOTIFY_TYPE_NONE;
        ClientEntries[i].isOpen = XFALSE;

		BroadcastEntries[i].clientName[0] = '\0';
		BroadcastEntries[i].notifyFunc = XNULL;
		BroadcastEntries[i].notifyType = E_XCLIENT_NOTIFY_TYPE_NONE;
		BroadcastEntries[i].isFree = XTRUE;
    }

    for (i = 0;i < E_XCLIENT_NOTIFY_TYPE_LAST;i++) {
        DefaultFunctions[i] = XNULL;
    }

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", (XLONG)stat);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_StopDeviceActivity(
	_in_	XDEVMAN_LOGICAL_DEVICE_HANDLE	hDevice,
	_in_	XSTOP_DEVICE_REASON				reason,
	_in_	XINIT_STOP_DEVICE_CALLBACK		cb_func,
	_in_	XULONG							compTag)
{
    XDEBUG_DEFINE_FUNC(XCLIENT_StopDeviceActivity)
	XSTATUS stat = X_OK;

	/* currently, do nothing. The closure is done in EnterMode function, 
	when moving from PVR mode to LIVE mode. */

	XDEBUG_HIGH_REPORT_1(0u,"XCLIENT_StopDeviceActivity finished stat=%d\n",(XLONG)stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_EnterMode(
	_in_	XSYSTEM_MODE_BITMASK	mode,
	_in_	XSYSTEM_MODE_ACTION 	action,
	_in_ XINIT_CHANGE_MODE_CALLBACK cb, 
	_in_ XULONG tag)
{
    XDEBUG_DEFINE_FUNC(XCLIENT_EnterMode)

	XSTATUS stat = X_OK;
    XCLIENT_ENTRY clientEntry;   /* entry of the default client. */
	int i;
	XCLIENT_NOTIFY_FILTER_DATA notify_filter_data;
	NOTIFY_RESULT	msg_result;

	switch (mode) {
		case SYSTEM_MODE_LIVE_ONLY:
			if (action == E_XMODE_ACTION_PREPARE) {
				/* Terminate PVR mode if needed */
				if (Is_XclientDB_Active) {
					stat = XCLIENT_TermPvrMode();
					Is_XclientDB_Active = XFALSE;
				}

				/* Start broadcast mechanism for all clients the already registered for broadcast */
				for ( i = 0; i < XCLIENT_MAX_CLIENT_NUM; i++) {
					if (!(BroadcastEntries[i].isFree)) {
						BroadcastEntries[i].isActive = XTRUE;
					}
				}

				XDEBUG_HIGH_REPORT_0(0u,"XCLIENT_EnterMode(SYSTEM_MODE_LIVE_ONLY): starting broadcast mechanism\n");

				/* Notify to all clients that disk is currently not available */
				notify_filter_data.type = XCLIENT_NOTIFY_FILTER_TYPE_UNDEF;
				msg_result.unsigned_val = 0;
				msg_result.unsigned_char_val[0] = 0; /* indicates no disk */
				stat = XCLIENT_SendNotification(XCLIENT_ILLEGAL_ID, XCLIENT_ILLEGAL_ID,
					E_XCLIENT_NOTIFY_STORAGE_MODE, 0, msg_result.unsigned_val, &notify_filter_data);
			}
			
			break;
		case SYSTEM_MODE_FULL_PVR:
			if (action == E_XMODE_ACTION_PREPARE) {
				/* Initialize client DB */
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
				
				for ( i = 0; i < XCLIENT_MAX_CLIENT_NUM; i++) {
					ClientEntries[i].clientID = XCLIENT_ILLEGAL_ID;
					ClientEntries[i].notifyFunc = XNULL;
					ClientEntries[i].notifyType = E_XCLIENT_NOTIFY_TYPE_NONE;
					ClientEntries[i].isOpen = XFALSE;
				}
#endif
				if (stat == X_OK)
					stat = XDB_DBInit(&Db_init);

				if (stat == X_OK) {
					stat = XDB_ClientAdd ( XDB_XCLIENT, &XclientDbClient, XTRUE);
				}
				if (stat == X_OK) {
					stat = XDB_CursorAdd ( XclientDbClient, &XclientDbCursor );
				}

				if (stat == X_OK) {
					stat = XDB_CursorSetTable ( XclientDbCursor, TBL_XCLIENT );
				}

				if (stat == X_OK) {
					stat = XDB_CursorSetIndex ( XclientDbCursor, NDX_XCLIENT );
				}

				if (stat == X_OK)
					stat = XCLIENT_CheckDb();

				/* fills ClientEntries with IDs of registered clients and stores DBHandles for them */
				if (stat == X_OK)
					stat = XCLIENT_FillList();

				/* Search for default client in XCLIENT DB ... */
				if (stat == X_OK)
					stat = XCLIENT_FindByNameInDB((XUCHAR*)(XCLIENT_DEFAULT_CLIENT_NAME), &clientEntry);

				/* ... if not found - add it and set default properties */
				if (stat == XCLIENT_ERR_NOT_IN_DB) {
						stat = XCLIENT_Add((XUCHAR*)(XCLIENT_DEFAULT_CLIENT_NAME), &(clientEntry.clientID));

					if (stat == X_OK)
						stat = XCLIENT_SetPropNumber(clientEntry.clientID,
													 E_XCLIENT_PROP_MIN_PRIORITY, XCLIENT_MIN_PRIORITY);

					if (stat == X_OK)
						stat = XCLIENT_SetPropNumber(clientEntry.clientID,
													 E_XCLIENT_PROP_MAX_PRIORITY, XCLIENT_MIN_PRIORITY); /* not E_XPRIORITY_HIGH */
					if (stat == X_OK)
						stat = XCLIENT_SetPropNumber(clientEntry.clientID,
													 E_XCLIENT_PROP_BOOKING_PRIORITY, XCLIENT_MIN_PRIORITY);
				}
				/*open default client*/
				if (stat == X_OK) {
					stat = XCLIENT_Open(clientEntry.clientID, E_XCLIENT_NOTIFY_TYPE_NONE, XNULL);
					Is_XclientDB_Active = XTRUE;

					XDEBUG_HIGH_REPORT_0(0u,"XCLIENT_EnterMode(SYSTEM_MODE_FULL_PVR): starting Xclient-DB mechanism\n");

					/* Notify to all clients (still by broadcast) that a disk is now available */
					notify_filter_data.type = XCLIENT_NOTIFY_FILTER_TYPE_UNDEF;
					msg_result.unsigned_val = 0;
					msg_result.unsigned_char_val[0] = 1; /* indicates that a disk is available */
					stat = XCLIENT_SendNotification(XCLIENT_ILLEGAL_ID, XCLIENT_ILLEGAL_ID,
						E_XCLIENT_NOTIFY_STORAGE_MODE, 0, msg_result.unsigned_val, &notify_filter_data);
				}

				if (stat != X_OK) {
					XCLIENT_SetFatalErrorInfo (stat);
				}
			}
			break;
	}

	XDEBUG_HIGH_REPORT_1(0u,"XCLIENT_EnterMode finished stat=%d\n",(XLONG)stat);
	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_Term(void)
{
    XDEBUG_DEFINE_FUNC(XCLIENT_Term)

    XSTATUS stat=X_OK;
    int i;
    XBOOL isValid;
	XBOOL isOpen;

	XDEBUG_APIENTER_0(0u, "Started");

    /*Need to close all entries before termination. Search opened clients in the list*/
    for ( i = 0;i < XCLIENT_MAX_CLIENT_NUM;i++) {
        /* if entry is invalid don`t enter to other checks*/
        XCLIENT_EntryIsValid(ClientEntries[i].clientID, &isValid);
        if (isValid) {
			if (stat == X_OK)
				stat = XCLIENT_IsOpen(ClientEntries[i].clientID,&isOpen);
            if (stat == X_OK && isOpen)
                stat = XCLIENT_Close(ClientEntries[i].clientID);
        }
    }


    /*terminates database*/
	if(stat == X_OK)
		/*don`t get stat from this function, because return is X_ERROR*/
		XDB_DBTerm(Db_init.id);

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", (XLONG)stat);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_Display(void)
{
    XDEBUG_DEFINE_FUNC(XCLIENT_Display)

    XSTATUS stat = X_OK;
    int i;
    XCHAR client_name[XCLIENT_MAX_NAME_LEN];
    XULONG max_priority, min_priority, booking_priority;
    XCLIENT_EVENT_MASK mask_all = 0, mask_private = 0, mask_destination = 0;
    XULONG	version;
    XBOOL	isValid;

	XDEBUG_APIENTER_0(0u, "Started");

    XDEBUG_HIGH_REPORT_0(0u, "============================== CLIENT_Display begin =======================\n");
    for (i = 0;i < XCLIENT_MAX_CLIENT_NUM;i++) {
        XCLIENT_EntryIsValid(ClientEntries[i].clientID, &isValid);
        if (isValid) {

            if (stat == X_OK)
                stat = XCLIENT_GetPropString(ClientEntries[i].clientID,
                                             E_XCLIENT_PROP_NAME, (XUCHAR*)client_name);

            if (stat == X_OK)
                stat = XCLIENT_GetPropNumber(ClientEntries[i].clientID,
                                             E_XCLIENT_PROP_MAX_PRIORITY, (XULONG *) & max_priority);

            if (stat == X_OK)
                stat = XCLIENT_GetPropNumber(ClientEntries[i].clientID,
                                             E_XCLIENT_PROP_MIN_PRIORITY, (XULONG *) & min_priority);

            if (stat == X_OK)
                stat = XCLIENT_GetPropNumber(ClientEntries[i].clientID,
                                             E_XCLIENT_PROP_BOOKING_PRIORITY, (XULONG *) & booking_priority);

            if (stat == X_OK)
                stat = XCLIENT_GetPropNumber(ClientEntries[i].clientID,
                                             E_XCLIENT_PROP_EVENT_MASK_ALL_ITEMS, &mask_all);

            if (stat == X_OK)
                stat = XCLIENT_GetPropNumber(ClientEntries[i].clientID,
                                             E_XCLIENT_PROP_EVENT_MASK_PRIVATE_ITEMS, &mask_private);

            if (stat == X_OK)
                stat = XCLIENT_GetPropNumber(ClientEntries[i].clientID,
                                             E_XCLIENT_PROP_EVENT_MASK_XCON_DESTINATION, &mask_destination);

            if (stat == X_OK)
                stat = XCLIENT_GetPropNumber(ClientEntries[i].clientID,
                                             E_XCLIENT_PROP_VERSION, &version);


            XDEBUG_HIGH_REPORT_6(0u, "Client %d: id=[%d],name=[%s],priority range:[%d,%d],booking priority:%d\n",
                            i, ClientEntries[i].clientID, client_name, min_priority,
                            max_priority, booking_priority);

            XDEBUG_HIGH_REPORT_4(0u, "Notify mask: all=0x%x, client only=0x%x, destination = 0x%x, notify function=0x%x\n",
                            mask_all, mask_private, mask_destination, ClientEntries[i].notifyFunc);

            XDEBUG_HIGH_REPORT_1(0u, "Version: %d\n", version);

        }
    } /* For i */

    XDEBUG_HIGH_REPORT_0(0u, "============================== CLIENT_Display end   =======================\n");

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", (XLONG)stat);

    return stat;

}

/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_SendNotification(_in_ XCLIENT_ID from_client_id,
										 _in_ XCLIENT_ID to_client_id,
										 _in_ XUSHORT event,
										 _in_ XULONG identifier,
										 _in_ XULONG result,
										 _in_ XCLIENT_NOTIFY_FILTER_DATA* pNotify_filter_data)
{
    XDEBUG_DEFINE_FUNC(XCLIENT_SendNotification)

    XSTATUS stat = X_OK;
    XSTATUS fatal_stat = X_OK;
    XCLIENT_EVENT_MASK eventGroup;
    XCLIENT_notifyParams notifyParams;
    XLONG i;
    XBOOL	isValid; /*entry is valid or not*/
    XCLIENT_notifyFUNC	notifyFunc;
	XBOOL bNotify = XFALSE;
	XBOOL bEventGroupActive = XTRUE;

	XDEBUG_EAPIENTER_6(0u,"From client id = %d, To client id = %d, Event = %d, Identifier = %d, Result = result, Pointer to notify filter data = 0x%x", 
		from_client_id, to_client_id, event, identifier, result, pNotify_filter_data);

	if(from_client_id != XCLIENT_ILLEGAL_ID)
	{
		/* warning cleanup */
	}

    /*get event group for current notification*/
    if (stat == X_OK)
        stat = XCLIENT_GetEventGroup(event, &eventGroup);

	if ( stat == X_OK )
	{
		if ( F_XCLIENT_MSG_GROUP_NONE != (XCLIENT_MSG_GROUP)eventGroup )
		{
		bEventGroupActive = XCLIENT_IsMsgGroupActive ( (XCLIENT_MSG_GROUP)eventGroup );
		}	
	}

	if ( bEventGroupActive )
	{
    /*prepare params for client notify function call */
    if (stat == X_OK)
        stat = XCLIENT_GenerateMsg(event, identifier, result, &notifyParams);

	/* for each client in broadcast array - if broadcast mechanism is active, send it the notification */
	for ( i = 0; i < XCLIENT_MAX_CLIENT_NUM;i++) {
		if ((!(BroadcastEntries[i].isFree)) && (BroadcastEntries[i].isActive)) {

            /* check if the client set its notify function */
            notifyFunc = BroadcastEntries[i].notifyFunc;

            /* use default notify function for this notify type if notifyFunc==XNULL*/
            if (notifyFunc == XNULL)
                notifyFunc = DefaultFunctions[BroadcastEntries[i].notifyType];

            if (notifyFunc != XNULL)
			{
                /*call notify function if present*/
                notifyFunc(XCLIENT_ILLEGAL_ID, &notifyParams);
            }
		}
	}

    /*check if in fatal error */
    if (stat == X_OK) {
        fatal_stat = XUTIL_GetFatalError();
	}
    if ((stat == X_OK) && (fatal_stat == X_OK) && (Is_XclientDB_Active)) {
        /* check all clients on this notification*/
        for ( i = 0; i < XCLIENT_MAX_CLIENT_NUM;i++) {
            /*if entry is invalid don`t enter to other checks*/
            stat = XCLIENT_EntryIsValid(ClientEntries[i].clientID, &isValid);
            if (isValid) {
                /*check range of notify type*/
                if (ClientEntries[i].notifyType >= E_XCLIENT_NOTIFY_TYPE_LAST) {
                    stat = XCLIENT_ERR_OUT_OF_RANGE;
                }

				/* if to_client_id is illegal. then the notification implied to all clients,
					else only to the given client */
                if ((stat == X_OK) && ((to_client_id == XCLIENT_ILLEGAL_ID)||
					(to_client_id == ClientEntries[i].clientID)))
				{
                    /* check if the client set its notify function */
                    notifyFunc = ClientEntries[i].notifyFunc;

                    /* use default notify function for this notify type if notifyFunc==XNULL*/
                    if (notifyFunc == XNULL)
                        notifyFunc = DefaultFunctions[ClientEntries[i].notifyType];

                    /* if it is not E_XCLIENT_NOTIFY_TYPE_FUNCTION
                    set for this client default function */
                    if (ClientEntries[i].notifyType != E_XCLIENT_NOTIFY_TYPE_FUNCTION)
					{
                        notifyFunc = DefaultFunctions[ClientEntries[i].notifyType];
                    }

                    if (notifyFunc != XNULL)
					{
						/* Check if the client should be notified */
						if(stat == X_OK)
						{
							bNotify = XFALSE;
							stat = XCLIENT_IsNotify(ClientEntries[i].clientID, eventGroup, pNotify_filter_data, &bNotify);
						}
						if((stat == X_OK)&&(bNotify == XTRUE))
						{
                            /*call notify function if present*/
                            notifyFunc(ClientEntries[i].clientID, &notifyParams);
                        }

                    }
                }
            }
        } /* for */
    } else if (fatal_stat != X_OK) { /* in case of fatal error - notify default client about live viewing */
		/* get the default notify function */
   		if (stat == X_OK) {
        	notifyFunc = DefaultFunctions[E_XCLIENT_NOTIFY_TYPE_NONE];
			/* SARA: by default pass only live viewing notifications and XUTILS for now */
			if ((stat == X_OK) && (notifyFunc != XNULL) && 
				((eventGroup & F_XCLIENT_MSG_GROUP_PVR_TUNE) || (eventGroup & F_XCLIENT_MSG_GROUP_XUTIL_EVENTS)
#ifdef XTVSER_FEATURE_SUPPORT_PLAY_IN_LIVE				
				|| (eventGroup & F_XCLIENT_MSG_GROUP_PVR_PLAY)
#endif /* XTVSER_FEATURE_SUPPORT_PLAY_IN_LIVE */				 
				 )) 
			{
				notifyFunc(XCLIENT_ILLEGAL_ID, &notifyParams);
			}
		}
		}
	}

	XDEBUG_EAPIEXIT_1(0u, "Finished with status = %d", stat);

	XDEBUG_ASSERT(stat == X_OK);

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XCLIENT_IsPropSet( _in_ XCLIENT_ID clientID,
								   _in_ XCLIENT_PROP prop_num,
								   _out_ XBOOL* pIsSet )
/*!<
   \Description:
   \Parameters:
	 \- clientID :
	 \- prop_num :
   \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XCLIENT_IsPropSet)

	XSTATUS stat = X_OK;
	XLONG client_index;

	/* get index in list for this client id*/
	if( stat == X_OK )
		stat = XCLIENT_GetIndexByClientID( clientID, &client_index );

	/* set db cursor to required record*/
	if( stat == X_OK )
		stat = XDB_CursorSetRecord( XclientDbCursor, ClientEntries[ client_index ].clientDBHandle );

	if( stat == X_OK )
		stat = XDB_IsPropSet( XclientDbCursor, prop_num, pIsSet );

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XCLIENT_IsNotify(XCLIENT_ID clientID,
								 XCLIENT_EVENT_MASK eventGroup,
								 XCLIENT_NOTIFY_FILTER_DATA* pNotify_filter_data,
								 XBOOL* pIsNotify)
/*!<
  \Description:
  \Parameters:
      \- clientID :
      \- eventGroup :
      \- pNotify_filter_data :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XCLIENT_IsNotify)

    XSTATUS stat = X_OK;
    XCLIENT_EVENT_MASK currentMaskAll = 0, currentMaskPrivate = 0, currentMaskDestination = 0;
	XBOOL bDestinationInClient = XFALSE;
	XBOOL bIsNotNewClient = XFALSE;

	*pIsNotify = XFALSE;

    if (stat == X_OK) {
		stat = XCLIENT_GetFatalError();
	}

	/* Check if this not start set default properties for new client */
	if( stat == X_OK )
	{
        stat = XCLIENT_IsPropSet( clientID,
						E_XCLIENT_PROP_EVENT_MASK_ALL_ITEMS, &bIsNotNewClient );
		if( ( stat == X_OK ) && ( bIsNotNewClient == XTRUE ) )
		{
			stat = XCLIENT_IsPropSet( clientID,
							E_XCLIENT_PROP_EVENT_MASK_PRIVATE_ITEMS, &bIsNotNewClient );
		}
	}

	if( bIsNotNewClient == XFALSE )
	{
		/* this start set default properties for new client. No notify!!! */
		return stat;
	}

    /* Check if this message group is monitored by this client*/
    if (stat == X_OK)
	{
        stat = XCLIENT_GetPropNumber(clientID,
			E_XCLIENT_PROP_EVENT_MASK_ALL_ITEMS, &currentMaskAll);
    }
    if (stat == X_OK)
	{
        stat = XCLIENT_GetPropNumber(clientID,
			E_XCLIENT_PROP_EVENT_MASK_PRIVATE_ITEMS, &currentMaskPrivate);
    }
	if ((stat == X_OK) && (pNotify_filter_data->type == XCLIENT_NOTIFY_FILTER_TYPE_DESTINATION))
	{
		stat = XCLIENT_CheckDestination(clientID,
			pNotify_filter_data->filter_data.destination, &bDestinationInClient, &currentMaskDestination);
	}

	/* Send notification if at least one of the conditions is true:
		1. the eventGroup in the "all items mask" of the current client.
		2. the notification is implied only for booking client and
			the current client is the booking cliet and
			the eventGroup is in the "private mask" of the current client.
		3. the notification is implied only for given destination and
			the destination is related to the client and
			the eventGroup in the "destination mask" of the current client*/
    if ((stat == X_OK)&&((currentMaskAll & eventGroup) ||
		((pNotify_filter_data->type == XCLIENT_NOTIFY_FILTER_TYPE_BOOKING_CLIENT) &&
		(clientID == pNotify_filter_data->filter_data.booking_client_id) &&
		(currentMaskPrivate & eventGroup))||
		((pNotify_filter_data->type == XCLIENT_NOTIFY_FILTER_TYPE_DESTINATION) &&
		(bDestinationInClient == XTRUE) && (currentMaskDestination & eventGroup))))
	{
		*pIsNotify = XTRUE;
    }

	XDEBUG_ASSERT(stat == X_OK);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_NotifyEvent(_in_ XUSHORT event,
                                    _in_ XULONG id,
                                    _in_ XULONG msg_param,
                                    _in_ XULONG clientId)
{
    XDEBUG_DEFINE_FUNC(XCLIENT_NotifyEvent)

    XSTATUS stat = X_OK;
	XCLIENT_NOTIFY_FILTER_DATA notify_filter_data;

	XDEBUG_HIGH_REPORT_4(0u, "Event = %d, Identifier = %d, Message parameter = %d, Client id = %d",
		event, id, msg_param, clientId);

	notify_filter_data.type = XCLIENT_NOTIFY_FILTER_TYPE_BOOKING_CLIENT;
	notify_filter_data.filter_data.booking_client_id = clientId;

	if(stat == X_OK)
	{
		stat = XCLIENT_SendNotification(XCLIENT_ILLEGAL_ID, XCLIENT_ILLEGAL_ID, event, id, msg_param, &notify_filter_data);
	}

	XDEBUG_HIGH_REPORT_1(0u, "Finished with status = %d", (XLONG)stat);

    return stat;

}


/*===========================================================================*/
/*PUBFUNC XSTATUS XCLIENT_GetEventNotifyFunction(_in_ XCLIENT_ID client_id,
        _out_ XCLIENT_NOTIFY_TYPE *pNotify_type,
        _out_ XCLIENT_notifyFUNC *pFunc)
{
    XDEBUG_DEFINE_FUNC(XCLIENT_GetEventNotifyFunction)

    XSTATUS stat = X_OK;
    XLONG index;

    if (stat == X_OK)
        XDEBUG_CHECK1( (stat = XCLIENT_GetIndexByClientID(client_id, &index)) == X_OK );

    if (stat == X_OK) {
        *pNotify_type = ClientEntries[index].notifyType;
        *pFunc = ClientEntries[index].notifyFunc;
    }

	XDEBUG_HIGH_REPORT_1(0u, "XCLIENT_GetEventNotifyFunction finished stat=%d\n",(XLONG)stat);

    return stat;
}
*/
/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_SetDefaultEventNotifyFunction(_in_ XCLIENT_NOTIFY_TYPE notify_type,
        _in_ XCLIENT_notifyFUNC func)
{
    XDEBUG_DEFINE_FUNC(XCLIENT_SetDefaultEventNotifyFunction)

    XSTATUS stat = X_OK;

	XDEBUG_APIENTER_2(0u, "Notify type = %d, Function pointer = 0x%x", notify_type, func);

    /*if notify type not in range - error*/
    if (! XDEBUG_CHECK1( notify_type <= E_XCLIENT_NOTIFY_TYPE_LAST) ) {
        stat = XCLIENT_ERR_OUT_OF_RANGE;
    }

    DefaultFunctions[notify_type] = func;

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", (XLONG)stat);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_GetDefaultEventNotifyFunction(_in_ XCLIENT_NOTIFY_TYPE notify_type,
        _out_ XCLIENT_notifyFUNC* pFunc)
{
    XDEBUG_DEFINE_FUNC(XCLIENT_GetDefaultEventNotifyFunction)

    XSTATUS stat = X_OK;

	XDEBUG_APIENTER_2(0u, "Notify type = %d, Pointer to function pointer = 0x%x", notify_type, pFunc);

    /*if notify type not in range - error*/
    if (notify_type >= E_XCLIENT_NOTIFY_TYPE_LAST) {
        stat = XCLIENT_ERR_OUT_OF_RANGE;
    }

    *pFunc = DefaultFunctions[notify_type];

	XDEBUG_APIEXIT_2(0u, "Finished with status = %d, Function pointer = 0x%x", (XLONG)stat, *pFunc);

    return stat;
}


/*---------------------------------------------------------------------------*\
	X_037 interface Implementation
\*---------------------------------------------------------------------------*/

/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_RegisterBroadcast(_in_ XUCHAR * client_name,
										_in_ XCLIENT_NOTIFY_TYPE notify_type,
										_in_ XCLIENT_notifyFUNC func)
{
    XDEBUG_DEFINE_FUNC(XCLIENT_RegisterBroadcast)

    XSTATUS stat = X_OK;
	XCLIENT_BROADCAST_ENTRY* pBroadcastEntry;

    if (stat == X_OK) {
		stat = XCLIENT_GetFatalError();
	}

	/*search for existing client, if found just return its client id*/
	if (stat == X_OK) {
        stat = XCLIENT_FindBroadcastClientByName(client_name, &pBroadcastEntry);
		if (stat == XSTATUS_NO_MATCH) {
			/* the client is not yet registered to broadcast. add it now. */		
			stat = XCLIENT_NewBroadcastClient(client_name, notify_type, func, &pBroadcastEntry);		
		}
	}

	XDEBUG_HIGH_REPORT_1(0u, "XCLIENT_RegisterBroadcast finished stat=%d\n",(XLONG)stat);
	
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_UnRegisterBroadcast(_in_ XUCHAR * client_name)
{
    XDEBUG_DEFINE_FUNC(XCLIENT_UnRegisterBroadcast)

    XSTATUS stat = X_OK;
	XCLIENT_BROADCAST_ENTRY* pBroadcastEntry;

	/*search for the specified client. if found delete it from broadcast array */
    stat = XCLIENT_FindBroadcastClientByName(client_name, &pBroadcastEntry);
	if (stat == X_OK) {
		pBroadcastEntry->isFree = XTRUE;
	}

	XDEBUG_HIGH_REPORT_1(0u, "XCLIENT_UnRegisterBroadcast finished stat=%d\n",(XLONG)stat);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_Add(_in_  XUCHAR * client_name,
                            _out_ XCLIENT_ID *pClient_id)
{
    XDEBUG_DEFINE_FUNC(XCLIENT_Add)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	XCLIENT_NOTIFY_FILTER_DATA notify_filter_data;

	XDEBUG_EAPIENTER_2(0u,"Client name = %s, Client ID pointer = 0x%x", client_name, pClient_id);

    if (stat == X_OK) {
		stat = XCLIENT_GetFatalError();
	}

    if (stat == X_OK) {
        lock_stat = XCLIENT_Lock();
        stat = lock_stat;
    }

	/*search for exist client, if found just return its client id*/
    if (stat == X_OK)
        stat = XCLIENT_FindByName(client_name, pClient_id);

    /*if not found - create new one*/
    if (stat == XCLIENT_ERR_NOT_FOUND) {
        stat = XCLIENT_NewClient(client_name, pClient_id);
    }

	/* Notify to all clients that a new client was added */
	if (stat == X_OK)
	{
		notify_filter_data.type = XCLIENT_NOTIFY_FILTER_TYPE_UNDEF;
		stat = XCLIENT_SendNotification(XCLIENT_ILLEGAL_ID, XCLIENT_ILLEGAL_ID,
			E_XCLIENT_NOTIFY_CLIENT_ADDED, *pClient_id, 0, &notify_filter_data);
	}

    if (lock_stat == X_OK)
        lock_stat = XCLIENT_Unlock();

    if (stat == X_OK)
        stat = lock_stat;

	XDEBUG_EAPIEXIT_2(0u, "Finished with status = %d, client id = %d", stat, *pClient_id);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_Delete(_in_ XCLIENT_ID client_id)
{

    XDEBUG_DEFINE_FUNC(XCLIENT_Delete)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
    XCLIENT_ID defaultClientID;
    XLONG client_index;
	XCLIENT_NOTIFY_FILTER_DATA notify_filter_data;

	XDEBUG_EAPIENTER_1(0u,"Client ID = %d", client_id);

    if (stat == X_OK) {
		stat = XCLIENT_GetFatalError();
	}

    if (stat == X_OK) {
        lock_stat = XCLIENT_Lock();
        stat = lock_stat;
    }

    /*search for client*/
    if (stat == X_OK)
        stat = XCLIENT_FindByName((XUCHAR*)(XCLIENT_DEFAULT_CLIENT_NAME), &defaultClientID);

    /* PSC doesn't allow deleting of default client. */
    if ((stat == X_OK) && (client_id == defaultClientID)) {
        stat = XCLIENT_ERR_BAD_CLIENT;
        XDEBUG_HIGH_REPORT_0(0u, "Try to delete default client!");
    }

	/* get index in the ClientEntries array for this client */
    if (stat == X_OK)
        XDEBUG_CHECK1( (stat = XCLIENT_GetIndexByClientID(client_id, &client_index)) == X_OK);

	/* close it and clean up resources */
	if (stat == X_OK)
        stat = XCLIENT_Close(client_id);

	/* notify to all clients that the client is being deleted */
	if (stat == X_OK)
	{
		notify_filter_data.type = XCLIENT_NOTIFY_FILTER_TYPE_UNDEF;
		stat = XCLIENT_SendNotification(XCLIENT_ILLEGAL_ID, XCLIENT_ILLEGAL_ID,
			E_XCLIENT_NOTIFY_CLIENT_DELETING, client_id, 0, &notify_filter_data);
	}

	/* remove this client permanently from DB*/
    if (stat == X_OK)
        XDEBUG_CHECK1( (stat = XCLIENT_RemoveFromDB(ClientEntries[client_index])) == X_OK);

	/* free entry in ClientEntries array */
    if (stat == X_OK)
        stat = XCLIENT_FreeEntry(client_id);

    if (lock_stat == X_OK)
        lock_stat = XCLIENT_Unlock();

    if (stat == X_OK)
        stat = lock_stat;

	XDEBUG_EAPIEXIT_1(0u, "Finished with status = %d", stat);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_FindByName(_in_ XUCHAR * client_name,
                                   _out_ XCLIENT_ID *pClient_id)
{
    XDEBUG_DEFINE_FUNC(XCLIENT_FindByName)

    XSTATUS stat = X_OK;
    XCHAR tempClientName[XCLIENT_MAX_NAME_LEN];
    XLONG i;
    XCLIENT_ID tempClientID = XCLIENT_ILLEGAL_ID;
    XBOOL isValid; /* entry is valid or not */

	XDEBUG_EAPIENTER_2(0u,"Client name = %s, Client ID pointer = 0x%x", client_name, pClient_id);

    if (stat == X_OK) {
		stat = XCLIENT_GetFatalError();
	}

    /*search for in whole list*/
    for ( i = 0;i < XCLIENT_MAX_CLIENT_NUM;i++) {
        /* if entry is invalid don`t enter to other checks*/
        XCLIENT_EntryIsValid(ClientEntries[i].clientID, &isValid);
        if (isValid)
		{
            tempClientID = ClientEntries[i].clientID;

            if (stat == X_OK) {
                XDEBUG_CHECK1( (stat = XCLIENT_GetPropString(tempClientID,
                                       E_XCLIENT_PROP_NAME, (XUCHAR*)tempClientName)) == X_OK);
            }

			/* if found - exit from the loop */
            if ((stat == X_OK) && (!strncmp((char *)client_name,
				(char *)tempClientName, XCLIENT_MAX_NAME_LEN)))
			{
                break;
            }
        }
    }

    if ((i >= XCLIENT_MAX_CLIENT_NUM) || (tempClientID == XCLIENT_ILLEGAL_ID))
	{
        /*not found*/
        stat = XCLIENT_ERR_NOT_FOUND;
		*pClient_id = XCLIENT_ILLEGAL_ID;
	}
    if (stat == X_OK)
        /*client found*/
        *pClient_id = tempClientID;

	XDEBUG_EAPIEXIT_2(0u, "Finished with status = %d, client id = %d", stat, *pClient_id);

    return stat;

}

/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_Open(_in_ XCLIENT_ID client_id,
							 _in_ XCLIENT_NOTIFY_TYPE notify_type,
							 _in_ XCLIENT_notifyFUNC func)
{
    XDEBUG_DEFINE_FUNC(XCLIENT_Open)

    XSTATUS stat=X_OK;
    XLONG client_index=0;
	XBOOL isOpen = XFALSE;
	XCLIENT_NOTIFY_FILTER_DATA notify_filter_data;
	XCLIENT_BROADCAST_ENTRY* pBroadcastEntry;
    XCHAR client_name[XCLIENT_MAX_NAME_LEN];

	XDEBUG_EAPIENTER_3(0u,"Client id = %d, Notify type = %d, Notify function = 0x%x", client_id, notify_type, func);

    if (stat == X_OK) {
		stat = XCLIENT_GetFatalError();
	}

	/* if client already opened - return error */
	if (stat == X_OK)
		XCLIENT_IsOpen(client_id,&isOpen);

	if ((stat == X_OK) && (isOpen))
	{
		XDEBUG_ERROR_0(0u, "Client already opened!");
		stat = XCLIENT_ERR_ALREADY_OPENED;
	}
	if (stat == X_OK)
    XDEBUG_CHECK1( (stat = XCLIENT_GetIndexByClientID(client_id, &client_index)) == X_OK);

    /*if notify type not in range - error*/
    if (notify_type >= E_XCLIENT_NOTIFY_TYPE_LAST) {
        stat = XCLIENT_ERR_OUT_OF_RANGE;
    }

    /* do not allow callback function pointers for other notify types */
    if ((notify_type != E_XCLIENT_NOTIFY_TYPE_FUNCTION) && (func != XNULL))
        stat = XCLIENT_ERR_INVALID_PARAM;

	/* set callback function and type and open the client */
    if (stat == X_OK)
	{
        ClientEntries[client_index].notifyType = notify_type;
        ClientEntries[client_index].notifyFunc = func;
        ClientEntries[client_index].isOpen = XTRUE;

		/* if this client registered to broadcast - disable broadcast mechanism for it */
        stat = XCLIENT_GetPropString(client_id,
                                     E_XCLIENT_PROP_NAME, (XUCHAR*)client_name);

		if (stat == X_OK) {
			stat = XCLIENT_FindBroadcastClientByName((XUCHAR *)client_name, &pBroadcastEntry);
			if (stat == X_OK) {
				pBroadcastEntry->isActive = XFALSE;
			}
			/* Ignore error status from XCLIENT_FindBroadcastClientByName */
			stat = X_OK;
		}
    }

	/* Notify to all clients that the client was opened */
	if (stat == X_OK)
	{
		notify_filter_data.type = XCLIENT_NOTIFY_FILTER_TYPE_UNDEF;
		stat = XCLIENT_SendNotification(XCLIENT_ILLEGAL_ID, XCLIENT_ILLEGAL_ID,
			E_XCLIENT_NOTIFY_CLIENT_OPENED, client_id, 0, &notify_filter_data);
	}

	XDEBUG_EAPIEXIT_1(0u, "Finished with status = %d", stat);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_Close(_in_ XCLIENT_ID client_id)
{
    XDEBUG_DEFINE_FUNC(XCLIENT_Close)

    XSTATUS stat = X_OK;
    XLONG client_index = -1;
	XBOOL isOpen = XFALSE;
	XCLIENT_NOTIFY_FILTER_DATA notify_filter_data;

	XDEBUG_EAPIENTER_1(0u,"Client ID = %d", client_id);

    if (stat == X_OK) {
		stat = XCLIENT_GetFatalError();
	}

	/* if client is opened  - free resources and close it */
	if (stat == X_OK)
		XCLIENT_IsOpen(client_id,&isOpen);

	if ((stat == X_OK) && (isOpen))
    XDEBUG_CHECK1( (stat = XCLIENT_GetIndexByClientID(client_id, &client_index)) == X_OK);

	/* Notify to all clients that the client is being closed */
	if(stat == X_OK)
	{
		notify_filter_data.type = XCLIENT_NOTIFY_FILTER_TYPE_UNDEF;
		stat = XCLIENT_SendNotification(XCLIENT_ILLEGAL_ID, XCLIENT_ILLEGAL_ID,
			E_XCLIENT_NOTIFY_CLIENT_CLOSING, client_id, 0, &notify_filter_data);
	}

	if ((stat == X_OK)&&(isOpen))
		stat = XCLIENT_CleanupResources(client_id);

    if ((stat == X_OK)&&(isOpen)) {
        ClientEntries[client_index].isOpen = XFALSE;
    }

	XDEBUG_EAPIEXIT_1(0u, "Finished with status = %d", stat);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_IsOpen(_in_ XCLIENT_ID client_id,
                               _out_ XBOOL *pIsOpen)
{
    XDEBUG_DEFINE_FUNC(XCLIENT_IsOpen)

    XSTATUS stat = X_OK;
    XLONG client_index = -1;

	XDEBUG_EAPIENTER_2(0u,"Client ID = %d, Is open pointer = 0x%x", client_id, pIsOpen);

    if (stat == X_OK) {
		stat = XCLIENT_GetFatalError();
	}

	/* get client_index of the client in Client Entries */
	if (stat == X_OK) {
		XDEBUG_CHECK1( (stat = XCLIENT_GetIndexByClientID(client_id, &client_index)) == X_OK);
	}

    if (stat == X_OK) {
        *pIsOpen = ClientEntries[client_index].isOpen;
    }

	XDEBUG_EAPIEXIT_2(0u, "Finished with status = %d, Is open = %d", stat, *pIsOpen);

    return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_SetPropNumber(_in_ XCLIENT_ID client_id,
                                      _in_ XCLIENT_PROP prop_num,
                                      _in_ XULONG val)
{
    XDEBUG_DEFINE_FUNC(XCLIENT_SetPropNumber)

    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    XLONG client_index;
    XBOOL is_alloc;
	XCLIENT_NOTIFY_FILTER_DATA notify_filter_data;

	XDEBUG_EAPIENTER_3(0u,"Client ID = %d, Property number = %d, Value = %d", client_id, prop_num, val);

    if (stat == X_OK) {
		stat = XCLIENT_GetFatalError();
	}

    if (stat == X_OK) {
        lock_stat = XCLIENT_Lock();
        stat = lock_stat;
    }

    /* get index in list for this client id*/
    if (stat == X_OK)
        XDEBUG_CHECK1( (stat = XCLIENT_GetIndexByClientID(client_id, &client_index)) == X_OK);

    /* set db cursor to required record*/
    if (stat == X_OK)
        stat = XDB_CursorSetRecord(XclientDbCursor, ClientEntries[client_index].clientDBHandle);

    /* check if record exist*/
    if (stat == X_OK)
        XDEBUG_CHECK1( (stat = XDB_IsAlloc(XclientDbCursor, &is_alloc)) == X_OK);

    /*set new property to DB*/
    if ((stat == X_OK) && is_alloc)
        XDEBUG_CHECK_ABORT( (stat = XDB_GetSetNumProp(XclientDbCursor, prop_num, 0, &val, XTRUE)) == X_OK);

	/* Notify all clients about the change of the property */
	if ((stat == X_OK) && is_alloc)
	{
		notify_filter_data.type = XCLIENT_NOTIFY_FILTER_TYPE_UNDEF;
		stat = XCLIENT_SendNotification(XCLIENT_ILLEGAL_ID, XCLIENT_ILLEGAL_ID,
			E_XCLIENT_NOTIFY_CLIENT_PROPERTY_CHANGED, client_id, prop_num, &notify_filter_data);
	}

	/* if record is not allocated - return error */
    if (!is_alloc)
        stat = XCLIENT_ERR_NO_DB_ENTRY;

    if (lock_stat == X_OK)
        lock_stat = XCLIENT_Unlock();

    if (stat == X_OK)
        stat = lock_stat;

	XDEBUG_EAPIEXIT_1(0u, "Finished with status = %d", stat);

    return stat;

}

/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_GetPropNumber(_in_ XCLIENT_ID client_id,
                                      _in_ XCLIENT_PROP prop_num,
                                      _out_ XULONG *pVal)
{
    XDEBUG_DEFINE_FUNC(XCLIENT_GetPropNumber)

    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    XLONG client_index;
    XBOOL is_alloc;

	XDEBUG_HIGH_REPORT_3(0u,"Client ID = %d, Property number = %d, Pointer to value = 0x%x", client_id, prop_num, pVal);

    if (stat == X_OK) {
		stat = XCLIENT_GetFatalError();
	}

    if (stat == X_OK) {
        lock_stat = XCLIENT_Lock();
        stat = lock_stat;
    }

    /* get client_index in list for this client id*/
    if (stat == X_OK)      /* NEW DB */
        XDEBUG_CHECK1( (stat = XCLIENT_GetIndexByClientID(client_id, &client_index)) == X_OK);

    /* set db cursor to required record*/
    if (stat == X_OK)
        stat = XDB_CursorSetRecord(XclientDbCursor, ClientEntries[client_index].clientDBHandle);

    /* check if record exist*/
    if (stat == X_OK)
        XDEBUG_CHECK1( (stat = XDB_IsAlloc(XclientDbCursor, &is_alloc)) == X_OK);

    /*get property from DB*/
    if ((stat == X_OK) && is_alloc)
        XDEBUG_CHECK_ABORT( (stat = XDB_GetSetNumProp(XclientDbCursor, prop_num, 0, pVal, XFALSE)) == X_OK);

	/* if record is not allocated - return error */
    if (!is_alloc)
        stat = XCLIENT_ERR_NO_DB_ENTRY;

    if (lock_stat == X_OK)
        lock_stat = XCLIENT_Unlock();

    if (stat == X_OK)
        stat = lock_stat;

	XDEBUG_HIGH_REPORT_2(0u, "Finished with status = %d, Value = %d", stat, *pVal);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_SetPropString( _in_ XCLIENT_ID client_id,
                                       _in_ XCLIENT_PROP prop_num,
                                       _in_ XUCHAR *str)
{
    XDEBUG_DEFINE_FUNC(XCLIENT_SetPropString)

    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    XLONG client_index;
    XBOOL is_alloc;
	XCLIENT_NOTIFY_FILTER_DATA notify_filter_data;

	XDEBUG_EAPIENTER_3(0u,"Client ID = %d, Property number = %d, Value = %s", client_id, prop_num, str);

    if (stat == X_OK) {
		stat = XCLIENT_GetFatalError();
	}

    if (stat == X_OK) {
        lock_stat = XCLIENT_Lock();
        stat = lock_stat;
    }

    /* get client_index in list for this client id*/
    if (stat == X_OK)
        XDEBUG_CHECK1( (stat = XCLIENT_GetIndexByClientID(client_id, &client_index)) == X_OK);

    /* set db cursor to required record*/
    if (stat == X_OK)
        stat = XDB_CursorSetRecord(XclientDbCursor, ClientEntries[client_index].clientDBHandle);

    /* check if record exist*/
    if (stat == X_OK)
        XDEBUG_CHECK1( (stat = XDB_IsAlloc(XclientDbCursor, &is_alloc)) == X_OK);

    /*set new property to DB*/
    if ((stat == X_OK) && is_alloc)
        XDEBUG_CHECK_ABORT( (stat = XDB_GetSetStringProp(XclientDbCursor, prop_num, (XCHAR*)str, XTRUE)) == X_OK);

	/* Notify all clients about the change of the property */
	if ((stat == X_OK) && is_alloc)
	{
		notify_filter_data.type = XCLIENT_NOTIFY_FILTER_TYPE_UNDEF;
		stat = XCLIENT_SendNotification(XCLIENT_ILLEGAL_ID, XCLIENT_ILLEGAL_ID,
			E_XCLIENT_NOTIFY_CLIENT_PROPERTY_CHANGED, client_id, prop_num, &notify_filter_data);
	}

	/* if record is not allocated - return error */
    if (!is_alloc)
        stat = XCLIENT_ERR_NO_DB_ENTRY;

    if (lock_stat == X_OK)
        lock_stat = XCLIENT_Unlock();

    if (stat == X_OK)
        stat = lock_stat;

	XDEBUG_EAPIEXIT_1(0u, "Finished with status = %d", stat);

    return stat;

}

/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_GetPropString(_in_ XCLIENT_ID client_id,
                                      _in_ XCLIENT_PROP prop_num,
                                      _out_ XUCHAR *pStr)
{
    XDEBUG_DEFINE_FUNC(XCLIENT_GetPropString)

    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    XLONG client_index;
    XBOOL is_alloc;

	XDEBUG_HIGH_REPORT_3(0u,"Client ID = %d, Property number = %d, Pointer to value = 0x%x", client_id, prop_num, pStr);

    if (stat == X_OK) {
		stat = XCLIENT_GetFatalError();
	}

    if (stat == X_OK) {
        lock_stat = XCLIENT_Lock();
        stat = lock_stat;
    }

    /* get index in list for this client id*/
    if (stat == X_OK)
        XDEBUG_CHECK1( (stat = XCLIENT_GetIndexByClientID(client_id, &client_index)) == X_OK);

    /* set db cursor to required record*/
    if (stat == X_OK)
        stat = XDB_CursorSetRecord(XclientDbCursor, ClientEntries[client_index].clientDBHandle);

    /* check if record exist*/
    if (stat == X_OK)
        XDEBUG_CHECK1( (stat = XDB_IsAlloc(XclientDbCursor, &is_alloc)) == X_OK);

    /*get property from DB*/
    if ((stat == X_OK) && is_alloc)
        XDEBUG_CHECK_ABORT( (stat = XDB_GetSetStringProp(XclientDbCursor, prop_num, (XCHAR*)pStr, XFALSE)) == X_OK);

	/* if record is not allocated - return error */
    if (!is_alloc)
        stat = XCLIENT_ERR_NO_DB_ENTRY;

    if (lock_stat == X_OK)
        lock_stat = XCLIENT_Unlock();

    if (stat == X_OK)
        stat = lock_stat;

	XDEBUG_HIGH_REPORT_2(0u, "Finished with status = %d, String = %s", stat, pStr);

    return stat;

}

/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_SetPropData( _in_ XCLIENT_ID client_id,
                                     _in_ XCLIENT_PROP	prop_num,
                                     _in_ XCDATA	*pData)
{
    XDEBUG_DEFINE_FUNC(XCLIENT_SetPropData)

    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    XLONG client_index;
    XBOOL is_alloc;
    XUSHORT propMaxLen = 0;
    XDB_PROP_FLAGS propFlags = XDB_PROP_UNDEF;
	XCLIENT_NOTIFY_FILTER_DATA notify_filter_data;

	XDEBUG_EAPIENTER_3(0u,"Client ID = %d, Property number = %d, Pointer to value = 0x%x", client_id, prop_num, pData);

    if (stat == X_OK) {
		stat = XCLIENT_GetFatalError();
	}

#ifdef LACK_OF_MEMORY
	if (prop_num == E_XCLIENT_PROP_APP_DATA_EXTENDED)
	{
		XDEBUG_ASSERT_ZERO("Extended data not implemented!");
	}
#endif
	if (stat == X_OK) {
        lock_stat = XCLIENT_Lock();
        stat = lock_stat;
    }

    /* get client_index in list for this client id*/
    if (stat == X_OK)
        XDEBUG_CHECK1( (stat = XCLIENT_GetIndexByClientID(client_id, &client_index)) == X_OK);

    /* set db cursor to required record*/
    if (stat == X_OK)
        stat = XDB_CursorSetRecord(XclientDbCursor, ClientEntries[client_index].clientDBHandle);

    /* check if record exist*/
    if (stat == X_OK)
        XDEBUG_CHECK1( (stat = XDB_IsAlloc(XclientDbCursor, &is_alloc)) == X_OK);

	/* retrieve info about a property */
    if ((stat == X_OK) && (is_alloc == XTRUE)) {
        XDEBUG_CHECK1( (stat = XDB_GetPropInfo(XclientDbCursor, prop_num, &propMaxLen, &propFlags)) == X_OK);
    }
	/* if possible size of the property less then needed for setting it - return error*/
    if ((stat == X_OK) && (propMaxLen < pData->length)) {
        stat = XCLIENT_ERR_INVALID_PARAM;
    }
    /*set new property to DB*/
    if ((stat == X_OK) && (is_alloc == XTRUE)) {
        XDEBUG_CHECK_ABORT( (stat = XDB_GetSetProp(XclientDbCursor, prop_num, 0,
                                              (void*)(pData->data), pData->length, XTRUE)) == X_OK);
    }

	/* Notify all clients about the change of the property */
	if ((stat == X_OK) && is_alloc)
	{
		notify_filter_data.type = XCLIENT_NOTIFY_FILTER_TYPE_UNDEF;
		stat = XCLIENT_SendNotification(XCLIENT_ILLEGAL_ID, XCLIENT_ILLEGAL_ID,
			E_XCLIENT_NOTIFY_CLIENT_PROPERTY_CHANGED, client_id, prop_num, &notify_filter_data);
	}

	/* if record is not allocated - return error */
    if (!is_alloc)
        stat = XCLIENT_ERR_NO_DB_ENTRY;

    if (lock_stat == X_OK)
        lock_stat = XCLIENT_Unlock();

    if (stat == X_OK)
        stat = lock_stat;

	XDEBUG_EAPIEXIT_1(0u, "Finished with status = %d", stat);

    return stat;

}

/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_GetPropData(_in_ XCLIENT_ID client_id,
                                    _in_ XCLIENT_PROP prop_num,
                                    _out_ XDATA *pData)
{
    XDEBUG_DEFINE_FUNC(XCLIENT_GetPropData)

    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    XLONG client_index;
    XBOOL is_alloc;
    XUSHORT propMaxLen = 0;
    XDB_PROP_FLAGS propFlags = XDB_PROP_UNDEF;

	XDEBUG_EAPIENTER_3(0u,"Client ID = %d, Property number = %d, Pointer to value = 0x%x", client_id, prop_num, pData);

    if (stat == X_OK) {
		stat = XCLIENT_GetFatalError();
	}

#ifdef LACK_OF_MEMORY
	if (prop_num == E_XCLIENT_PROP_APP_DATA_EXTENDED)
	{
		XDEBUG_ASSERT_ZERO("Extended data not implemented!");
	}
#endif
    if (stat == X_OK) {
        lock_stat = XCLIENT_Lock();
        stat = lock_stat;
    }

    /* get client_index in list for this client id*/
    if (stat == X_OK)
        XDEBUG_CHECK1( (stat = XCLIENT_GetIndexByClientID(client_id, &client_index)) == X_OK);

    /* set db cursor to required record*/
    if (stat == X_OK)
        stat = XDB_CursorSetRecord(XclientDbCursor, ClientEntries[client_index].clientDBHandle);

    /* check if record exist*/
    if (stat == X_OK)
        XDEBUG_CHECK1( (stat = XDB_IsAlloc(XclientDbCursor, &is_alloc)) == X_OK);

	/* retrieve info about a property */
    if ((stat == X_OK) && (is_alloc == XTRUE)) {
        XDEBUG_CHECK1( (stat = XDB_GetPropInfo(XclientDbCursor, prop_num,
                                               &propMaxLen, &propFlags)) == X_OK);
    }

	/* if required length of the data is 0 - return error */
    if (pData->length == 0)
        stat = XCLIENT_ERR_INVALID_PARAM;

	/* if the required size of the property more then possible for it - return error*/
    if (pData->length > propMaxLen)
        stat = XCLIENT_ERR_INVALID_PARAM;

    /*get property from DB*/
    if ((stat == X_OK) && (is_alloc == XTRUE)) {
        XDEBUG_CHECK_ABORT( (stat = XDB_GetSetProp(XclientDbCursor, prop_num, 0,
                                              pData->data, pData->length, XFALSE)) == X_OK);
    }

	/* if record is not allocated - return error */
    if (!is_alloc)
        stat = XCLIENT_ERR_NO_DB_ENTRY;

    if (lock_stat == X_OK)
        lock_stat = XCLIENT_Unlock();

    if (stat == X_OK)
        stat = lock_stat;

	XDEBUG_EAPIEXIT_1(0u, "Finished with status = %d", stat);

    return stat;

}

/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_Lock(void)
{
    XDEBUG_DEFINE_FUNC(XCLIENT_Lock)

    XSTATUS stat = X_OK;

	XDEBUG_HIGH_REPORT_0(0u,"Started");

    if (stat == X_OK) {
		stat = XCLIENT_GetFatalError();
	}

    if (stat == X_OK) {

		/*Sometimes before Is_XclientDB_Active sem was created XCLIENT_Lock was requested 
		  so XclientDbClient NULL check was added */
		  
		if(XclientDbClient != XNULL) 
		{
			stat = XDB_WriteLock(XclientDbClient);   /* NEW DB */
    	}
		else
		{
			stat = XSTATUS_NOT_INITIALIZED;
		}
    }

	XDEBUG_HIGH_REPORT_1(0u, "Finished with status = %d", stat);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_Unlock(void)
{
    XDEBUG_DEFINE_FUNC(XCLIENT_Unlock)

    XSTATUS stat = X_OK;

	XDEBUG_HIGH_REPORT_0(0u,"Started");

    if (stat == X_OK) {
		stat = XCLIENT_GetFatalError();
	}

    if (stat == X_OK) {
		stat = XDB_WriteUnlock(XclientDbClient);   /* NEW DB */
    }

	XDEBUG_HIGH_REPORT_1(0u, "Finished with status = %d", stat);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_GetPropertyInfo (_in_ XCLIENT_PROP prop_num,
        _out_ XUSHORT *pNum_items,
        _out_ XPROP_TYPE *pProp_type)
{
    XDEBUG_DEFINE_FUNC(XCLIENT_GetPropertyInfo )

    XSTATUS stat = X_OK;
    XDB_PROP_FLAGS prop_flags = XDB_PROP_UNDEF;
    XSTATUS lock_stat = X_ERROR;

	XDEBUG_EAPIENTER_3(0u,"Property number = %d, Pointer to items number= 0x%x, Pointer to property type = 0x%x", prop_num, pNum_items, pProp_type);

    if (stat == X_OK) {
		stat = XCLIENT_GetFatalError();
	}

    if (stat == X_OK) {
        lock_stat = XCLIENT_Lock();
        stat = lock_stat;
    }

    /*get prop information*/
    if (stat == X_OK) {
        XDEBUG_CHECK1( (stat = XDB_GetPropInfo(XclientDbCursor, prop_num, pNum_items, &prop_flags)) == X_OK);
    }

    /* convert DB flags to property type enum*/
    if (stat == X_OK) {
        if (prop_flags & XDB_PROP_CHAR) {
            *pProp_type = E_XPROP_TYPE_CHAR;
        }
        if (prop_flags & XDB_PROP_UCHAR) {
            *pProp_type = E_XPROP_TYPE_UCHAR;
        }
        if (prop_flags & XDB_PROP_SHORT) {
            *pProp_type = E_XPROP_TYPE_SHORT;
        }
        if (prop_flags & XDB_PROP_USHORT) {
            *pProp_type = E_XPROP_TYPE_USHORT;
        }
        if (prop_flags & XDB_PROP_LONG) {
            *pProp_type = E_XPROP_TYPE_LONG;
        }
        if (prop_flags & XDB_PROP_ULONG) {
            *pProp_type = E_XPROP_TYPE_ULONG;
        }
    }

    if (lock_stat == X_OK)
        lock_stat = XCLIENT_Unlock();

    if (stat == X_OK)
        stat = lock_stat;

	XDEBUG_EAPIEXIT_3(0u, "Finished with status = %d, Num items = %d, Property type = %d", stat, *pNum_items, *pProp_type);

    return stat;

}

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS XCLIENT_ActivateMsgGroup ( _in_ XCLIENT_MSG_GROUP msg_group, _in_ XBOOL activate )
{
	XDEBUG_DEFINE_FUNC(XCLIENT_ActivateMsgGroup)
	XSTATUS stat = X_OK;

	if ( activate )
		Is_event_group_active |= (XULONG)msg_group;		/* Set the bit correspoding to the message group to mention it is active */
	else
		Is_event_group_active &= (~(XULONG)msg_group);		/* Reset the bit correspoding to the message group to mention it is inactive */

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL XCLIENT_IsMsgGroupActive ( _in_ XCLIENT_MSG_GROUP msg_group )
/*!<
  \Description: To check whether the message group is active or not
  \Parameters:
		msg_group - message group that needs to be checked
		active_flag - to store the flag whether the group is active or not
		
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XCLIENT_IsMsgGroupActive)

	if ( (Is_event_group_active & msg_group) == 0 )
		return XFALSE;
	else
		return XTRUE;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XCLIENT_SetFatalErrorInfo (XSTATUS fatal_stat)
/*!<
  \Description: set fatal error status
  \Parameters:
		stat - status code of fatal error.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XCLIENT_SetFatalErrorInfo)

    XSTATUS stat = X_OK;
    /*same state*/
    if (Xclient_fatal_stat == fatal_stat)
        return stat;
    /*another fatal error*/
    if ((Xclient_fatal_stat != X_OK) && (fatal_stat != X_OK)) {
        XDEBUG_ERROR_1(0u, "MORE-FATAL-ERROR:[0x%x]\n", fatal_stat);
        return stat;
    }

    if (fatal_stat != X_OK) {
        Xclient_fatal_stat = fatal_stat;
        XDEBUG_ERROR_1(0u, "QC:FATAL-ERROR:[0x%x]\n", fatal_stat);
		stat = XUTIL_SetFatalErrorInfo (fatal_stat, (XUCHAR *)"XCLIENT FATAL");
    }
    else {
        Xclient_fatal_stat = X_OK;
        XDEBUG_LOW_REPORT_1(0u, "FATAL-SOLVED:[%d]\n", fatal_stat);
    }
    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XCLIENT_GetFatalError (void)
/*!<
  \Description: Returns fatal error status.
  \Parameters:
		- void.
  \Returns: status of fatal error if exist , or X_OK
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XCLIENT_GetFatalError)

    if (Xclient_fatal_stat != X_OK) {
        XDEBUG_ERROR_2(0u, "XCLIENT IN FATAL ERROR:[%d=0x%x]\n", Xclient_fatal_stat, Xclient_fatal_stat);
    }
    return Xclient_fatal_stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XCLIENT_CleanupResources(_in_ XCLIENT_ID client_id)
/*!<
  \Description: Frees resources associated with a client
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XCLIENT_CleanupResources)

    XSTATUS stat = X_OK;

	if(client_id != XCLIENT_ILLEGAL_ID)
	{
		/*warning clean up*/
	}

	XDEBUG_HIGH_REPORT_1(0u, "XCLIENT_CleanupResources finished stat=%d\n",(XLONG)stat);

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XCLIENT_FillList(void)
/*!<
  \Description: fills ClientEntries with IDs of registered clients
				and stores DB handles for each of them
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XCLIENT_FillList)

    XULONG i;
    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    XUSHORT num;

    if (stat == X_OK) {
        lock_stat = XCLIENT_Lock();
        stat = lock_stat;
    }

    /*get number records in db*/
    if (stat == X_OK) {
        stat = XDB_IndexGetNumItems(XclientDbCursor, &num);
    }

    for (i = 0; i < num && !stat; i++) {

        stat = XDB_IndexSetItem(XclientDbCursor, (XUSHORT)i);

        /*get data to all clients from DB*/
        if (stat == X_OK) {
            XDEBUG_CHECK_ABORT( (stat = XDB_GetSetNumProp(XclientDbCursor,
                                   E_XCLIENT_PROP_ID, 0, &(ClientEntries[i].clientID), XFALSE)) == X_OK);
			/* store DB handle of the client for future use */
            if (stat == X_OK)
                XDEBUG_CHECK1( (stat = XDB_CursorGetRecord( XclientDbCursor,
                                       &(ClientEntries[i].clientDBHandle))) == X_OK);
        }
    }

    if (lock_stat == X_OK)
        lock_stat = XCLIENT_Unlock();

    if (stat == X_OK)
        stat = lock_stat;

	XDEBUG_HIGH_REPORT_1(0u, "XCLIENT_FillList finished stat=%d\n",(XLONG)stat);

    return stat;


}



/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XCLIENT_CheckDb(void)
/*!<
  \Description: 
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XCLIENT_CheckDb)

    XULONG i;
    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    XUSHORT num;
	XCHAR tempClientName[XCLIENT_MAX_NAME_LEN];
	XCLIENT_ID tempClientID = XCLIENT_ILLEGAL_ID;

    if (stat == X_OK) {
        lock_stat = XCLIENT_Lock();
        stat = lock_stat;
    }

    /*get number records in db*/
    if (stat == X_OK) {
        stat = XDB_IndexGetNumItems(XclientDbCursor, &num);
    }

    for (i = 0; i < num; i++) {

        stat = XDB_IndexSetItem(XclientDbCursor, (XUSHORT)i);

        if (stat == X_OK)
            XDEBUG_CHECK_ABORT( (stat = XDB_GetSetNumProp(XclientDbCursor,
                                   E_XCLIENT_PROP_ID, 0, &tempClientID, XFALSE)) == X_OK);

		if ((stat == X_OK) &&(tempClientID != XCLIENT_ILLEGAL_ID))
			XDEBUG_CHECK_ABORT( (stat = XDB_GetSetStringProp(XclientDbCursor,
                                   E_XCLIENT_PROP_NAME, tempClientName, XFALSE)) == X_OK);

		if (stat != X_OK)
		{
			tempClientID = XCLIENT_ILLEGAL_ID;
          
			XDEBUG_CHECK_ABORT( (stat = XDB_GetSetNumProp(XclientDbCursor,
                                   E_XCLIENT_PROP_ID, 0, &tempClientID, XTRUE)) == X_OK);
			XDEBUG_ERROR_1(0u, "XCLIENT_CheckDb error reading client prop name for client id =%d\n",tempClientID);
		}
    }

    if (lock_stat == X_OK)
        lock_stat = XCLIENT_Unlock();

    if (stat == X_OK)
        stat = lock_stat;

    return stat;

}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XCLIENT_NewClient(_in_ XSTRING clientName,
                                  _out_ XCLIENT_ID *pClientID)
/*!<
  \Description:
  \Parameters:
      \- clientName :
      \- pClientID :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XCLIENT_NewClient)

    XSTATUS stat = X_OK, lock_stat = X_ERROR, default_stat = X_ERROR;
    XLONG i;
    XULONG defaultMaxPriority, defaultMinPriority, defaultBookingPriority;
    XCLIENT_ID defaultClientID;
    XUCHAR charBuffer[XCLIENT_APP_DATA_EXTENDED_LEN];
    XDATA zeroData;
    XBOOL isValid; /* entry is valid or not */

    /*init default buffer for cached and extended data*/
    zeroData.data = charBuffer;
    zeroData.length = XCLIENT_APP_DATA_EXTENDED_LEN;

    memset(zeroData.data, 0, zeroData.length);

    /*check on deadlock*/
    if (stat == X_OK) {
        lock_stat = XCLIENT_Lock();
        stat = lock_stat;
    }

    /*find id of default client*/
    if (stat == X_OK)
	{
        default_stat = XCLIENT_FindByName((XUCHAR*)(XCLIENT_DEFAULT_CLIENT_NAME), &defaultClientID);
	}


    for ( i = 0;i < XCLIENT_MAX_CLIENT_NUM;i++) {
        /* find first empty entry*/
        XCLIENT_EntryIsValid(ClientEntries[i].clientID, &isValid);
        if (!isValid)
            break;
    }

	/* if here isn`t place for new client - return error */
    if (i >= XCLIENT_MAX_CLIENT_NUM)
        stat = XCLIENT_ERR_LIST_FULL;

    /*check if the client exist in DB*/
    if (stat == X_OK)
        stat = XCLIENT_FindByNameInDB(clientName, &(ClientEntries[i]));

    /*if not exist*/
    if (stat == XCLIENT_ERR_NOT_IN_DB) {
        /*add new record*/
        XDEBUG_CHECK1( (stat = XCLIENT_AddToDB(clientName, &(ClientEntries[i]))) == X_OK);

        /*set default properties for new client*/
        if (stat == X_OK) {
            XDEBUG_CHECK1( (stat = XCLIENT_SetPropNumber(ClientEntries[i].clientID,
                                   E_XCLIENT_PROP_EVENT_MASK_ALL_ITEMS, 0)) == X_OK);
        }
        if (stat == X_OK) {
            XDEBUG_CHECK1( (stat = XCLIENT_SetPropNumber(ClientEntries[i].clientID,
                                   E_XCLIENT_PROP_EVENT_MASK_PRIVATE_ITEMS, 0)) == X_OK);
        }
        if (stat == X_OK) {
            XDEBUG_CHECK1( (stat = XCLIENT_SetPropNumber(ClientEntries[i].clientID,
                                   E_XCLIENT_PROP_EVENT_MASK_XCON_DESTINATION, 0)) == X_OK);
        }
        if (stat == X_OK) {
            XDEBUG_CHECK1( (stat = XCLIENT_SetPropNumber(ClientEntries[i].clientID,
                                   E_XCLIENT_PROP_VERSION, 0)) == X_OK);
        }

        if (stat == X_OK) {
            zeroData.length = XCLIENT_APP_DATA_CACHED_LEN;
            XDEBUG_CHECK1( (stat = XCLIENT_SetPropData(ClientEntries[i].clientID,
                                   E_XCLIENT_PROP_APP_DATA_CACHED, (XCDATA*)(&zeroData))) == X_OK);
        }

#ifndef LACK_OF_MEMORY
        if (stat == X_OK)
		{
            zeroData.length = XCLIENT_APP_DATA_EXTENDED_LEN;
            XDEBUG_CHECK1( (stat = XCLIENT_SetPropData(ClientEntries[i].clientID,
                                   E_XCLIENT_PROP_APP_DATA_EXTENDED, (XCDATA*)(&zeroData))) == X_OK);
        }
#endif
        /*some of properties have to be read from default client*/
        if ((default_stat==X_OK)&&(ClientEntries[i].clientID != defaultClientID))
		{
            if (stat == X_OK) {
                XDEBUG_CHECK1( (stat = XCLIENT_GetPropNumber(defaultClientID,
                                       E_XCLIENT_PROP_MAX_PRIORITY, (XULONG *) & defaultMaxPriority)) == X_OK);
            }
            if (stat == X_OK) {
                XDEBUG_CHECK1( (stat = XCLIENT_SetPropNumber(ClientEntries[i].clientID,
                                       E_XCLIENT_PROP_MAX_PRIORITY, defaultMaxPriority)) == X_OK);
            }
            if (stat == X_OK) {
                XDEBUG_CHECK1( (stat = XCLIENT_GetPropNumber(defaultClientID,
                                       E_XCLIENT_PROP_MIN_PRIORITY, (XULONG *) & defaultMinPriority)) == X_OK);
            }
            if (stat == X_OK) {
                XDEBUG_CHECK1( (stat = XCLIENT_SetPropNumber(ClientEntries[i].clientID,
                                       E_XCLIENT_PROP_MIN_PRIORITY, defaultMinPriority)) == X_OK);
            }
            if (stat == X_OK) {
                XDEBUG_CHECK1( (stat = XCLIENT_GetPropNumber(defaultClientID,
                                       E_XCLIENT_PROP_BOOKING_PRIORITY, (XULONG *) & defaultBookingPriority)) == X_OK);
            }
            if (stat == X_OK) {
                XDEBUG_CHECK1( (stat = XCLIENT_SetPropNumber(ClientEntries[i].clientID,
                                       E_XCLIENT_PROP_BOOKING_PRIORITY, defaultBookingPriority)) == X_OK);
            }

        }
    }

    if (stat == X_OK)
        *pClientID = ClientEntries[i].clientID;

    /* Set defaults for client`s entry in the array. */
    if (stat == X_OK) {
        /* No notifications */
        ClientEntries[i].notifyFunc = XNULL;
        ClientEntries[i].notifyType = E_XCLIENT_NOTIFY_TYPE_NONE;
        ClientEntries[i].isOpen = XFALSE;
    }
    else
		if(i<XCLIENT_MAX_CLIENT_NUM)
			ClientEntries[i].clientID = XCLIENT_ILLEGAL_ID;

    if (lock_stat == X_OK)
        lock_stat = XCLIENT_Unlock();

	if (stat == X_OK)
		stat = lock_stat;

	XDEBUG_HIGH_REPORT_1(0u, "XCLIENT_NewClient finished stat=%d\n",(XLONG)stat);

    return stat;

}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XCLIENT_FindByNameInDB(_in_ XUCHAR *clientName,
                                       _out_ XCLIENT_ENTRY* pClientEntry)
/*!<
  \Description: Finds client ID and client DB handle by name
  \Parameters:
      \- clientName : client name, that we need to find
      \- pClientEntry : entry to put results of the search , if success
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XCLIENT_FindByNameInDB)

    XULONG i;
    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    XUSHORT num;
    XBOOL found = XFALSE;
    XCHAR tempClientName[XCLIENT_MAX_NAME_LEN];

    if (stat == X_OK) {
        lock_stat = XCLIENT_Lock();
        stat = lock_stat;
    }

    if (stat == X_OK) {
        stat = XDB_IndexGetNumItems(XclientDbCursor, &num);   /* NEW DB */
    }

    /*search through all records in db*/
    for (i = 0; i < num && !found && !stat; i++) {
        stat = XDB_IndexSetItem(XclientDbCursor, (XUSHORT)i);

        if (stat == X_OK)
            XDEBUG_CHECK_ABORT( (stat = XDB_GetSetStringProp(XclientDbCursor, E_XCLIENT_PROP_NAME,
                                   tempClientName, XFALSE)) == X_OK);

        if ((stat == X_OK) &&
                !strncmp((char *)clientName, (char *)tempClientName,
                         XCLIENT_MAX_NAME_LEN) ) {
            found = XTRUE;
            break;
        }
    }

    /*if found - get client id*/
    if (found && (stat == X_OK)) {
        XDEBUG_CHECK_ABORT( (stat = XDB_GetSetNumProp(XclientDbCursor, E_XCLIENT_PROP_ID, 0,
                               &(pClientEntry->clientID), XFALSE)) == X_OK);

        XDEBUG_CHECK1( (stat = XDB_CursorGetRecord( XclientDbCursor,
                               &(pClientEntry->clientDBHandle))) == X_OK);
    }
    else
        stat = XCLIENT_ERR_NOT_IN_DB;

    if (lock_stat == X_OK)
        lock_stat = XCLIENT_Unlock();

    if (stat == X_OK)
        stat = lock_stat;

	XDEBUG_HIGH_REPORT_1(0u, "XCLIENT_FindByNameInDB finished stat=%d\n",(XLONG)stat);

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XCLIENT_AddToDB(_in_ XUCHAR *clientName,
                                _out_ XCLIENT_ENTRY* pClientEntry)
/*!<
  \Description: Add a record to the client DB
  \Parameters:
      \- clientName :
      \- pClientEntry : set client id and DB handle of a new record
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XCLIENT_AddToDB)

    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;

    if (stat == X_OK) {
        lock_stat = XCLIENT_Lock();
        stat = lock_stat;
    }

    /* create new record */
    if (stat == X_OK) {
        XDEBUG_CHECK1( (stat = XDB_AllocRec( XclientDbCursor )) == X_OK);
    }

    /* save new record handle in clients` list*/
    if (stat == X_OK)
        XDEBUG_CHECK1( (stat = XDB_CursorGetRecord(XclientDbCursor,
                               &(pClientEntry->clientDBHandle))) == X_OK);

    /*set name of the new client*/
    if (stat == X_OK)
        XDEBUG_CHECK_ABORT( (stat = XDB_GetSetStringProp(XclientDbCursor, E_XCLIENT_PROP_NAME,
                               (XCHAR *)clientName, XTRUE)) == X_OK);

    /*get new lient id*/
    if (stat == X_OK)
        XDEBUG_CHECK_ABORT( (stat = XDB_GetSetNumProp(XclientDbCursor, E_XCLIENT_PROP_ID, 0,
                               &(pClientEntry->clientID), XFALSE)) == X_OK);

    if (lock_stat == X_OK)
        lock_stat = XCLIENT_Unlock();

    if (stat == X_OK)
        stat = lock_stat;

	XDEBUG_HIGH_REPORT_1(0u, "XCLIENT_AddToDB finished stat=%d\n",(XLONG)stat);

    return stat;

}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XCLIENT_RemoveFromDB(_in_ XCLIENT_ENTRY clientEntry)
/*!<
  \Description: removes client from DB permanently
  \Parameters:
      \- clientID : id of client to delete
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XCLIENT_RemoveFromDB)

    XSTATUS stat;   /* function return status */
    XSTATUS lockStat;   /* lock status */

    stat = X_OK;
    lockStat = X_ERROR;

    if (stat == X_OK) {
        lockStat = XCLIENT_Lock();
        stat = lockStat;
    }

    if (stat == X_OK) {
        XDEBUG_CHECK1( (stat = XDB_CursorSetRecord(XclientDbCursor,
                               clientEntry.clientDBHandle)) == X_OK);
    }
    if (stat == X_OK) {
        XDEBUG_CHECK1( (stat = XDB_FreeRec(XclientDbCursor)) == X_OK);
    }

    if (lockStat == X_OK) {
        lockStat = XCLIENT_Unlock();
    }

	XDEBUG_HIGH_REPORT_1(0u, "XCLIENT_RemoveFromDB finished stat=%d\n",(XLONG)stat);

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XCLIENT_GetIndexByClientID(_in_ XCLIENT_ID clientID,
        _out_ XLONG *pIndex)
/*!<
  \Description: Get index in array from client id
  \Parameters:
      \- clientID :
      \- pIndex :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XCLIENT_GetIndexByClientID)

    XSTATUS stat = X_OK;
    int i;

	/* search for the client in array */
    for (i = 0;i < XCLIENT_MAX_CLIENT_NUM;i++) {
        if (ClientEntries[i].clientID == clientID)
            break;
    }

	/* if is not found - return error */
    if (i >= XCLIENT_MAX_CLIENT_NUM)
        stat = XCLIENT_ERR_BAD_CLIENT;
    else
        *pIndex = i;

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XCLIENT_EntryIsValid(_in_ XCLIENT_ID clientID,
                                     _out_ XBOOL* pBusy)
/*!<
  \Description: checks if entry is busy
  \Parameters:
      \- clientID :
      \- pBusy :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XCLIENT_EntryIsValid)

    XSTATUS stat = X_OK;
    XLONG client_index = -1;

    XDEBUG_CHECK1( (stat = XCLIENT_GetIndexByClientID(clientID, &client_index)) == X_OK);

    if (stat == X_OK) {
        *pBusy = (ClientEntries[client_index].clientID != XCLIENT_ILLEGAL_ID) ? XTRUE : XFALSE;
    }

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XCLIENT_FreeEntry(_in_ XCLIENT_ID clientID)
/*!<
  \Description: frees entry (convert it to invalid)
  \Parameters:
      \- clientID : entry need to free
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XCLIENT_FreeEntry)

    XSTATUS stat = X_OK;
    XLONG client_index = -1;

    XDEBUG_CHECK1( (stat = XCLIENT_GetIndexByClientID(clientID, &client_index)) == X_OK);

    if (stat == X_OK) {
        ClientEntries[client_index].clientID = XCLIENT_ILLEGAL_ID;
    }

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XCLIENT_GetEventGroup(_in_ XUSHORT event,
                                      _in_ XCLIENT_EVENT_MASK *pEventGroup)
/*!<
  \Description: Find the event group for that event.
  \Parameters:
      \- event :
      \- pEventGroup :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XCLIENT_GetEventGroup)

    XSTATUS stat = X_OK;

    switch ( event) {
    case E_XCATALOG_NOTIFY_PROGRAM_DELETED:
        *pEventGroup = F_XCLIENT_MSG_GROUP_CATALOG_DELETE;
        break;

    case E_XCATALOG_NOTIFY_PROGRAM_ADDED:
        *pEventGroup = F_XCLIENT_MSG_GROUP_CATALOG_ADD;
        break;

    case E_XCATALOG_NOTIFY_PROGRAM_UPDATED:
        *pEventGroup = F_XCLIENT_MSG_GROUP_CATALOG_UPDATE;
        break;

    case E_XCATALOG_NOTIFY_PROGRAM_REMINDER:
        *pEventGroup = F_XCLIENT_MSG_GROUP_CATALOG_REMINDER;
        break;

    case E_XCATALOG_NOTIFY_PROGRAM_RECORD_START:
    case E_XCATALOG_NOTIFY_PROGRAM_RECORD_STOP:
    case E_XCATALOG_NOTIFY_PROGRAM_RECORD_FAIL:
        *pEventGroup =  F_XCLIENT_MSG_GROUP_CATALOG_RECORD;
        break;
    case E_XCATALOG_NOTIFY_PROPERTY_SET_UPDATED:
        *pEventGroup = F_XCLIENT_MSG_GROUP_CATALOG_PROPERTY_SET_CHANGED;
        break;
    case E_XPVR_NOTIFY_CREATED_RECORD:
    case E_XPVR_NOTIFY_START_RECORD:
    case E_XPVR_NOTIFY_STOP_RECORD:
    case E_XPVR_NOTIFY_DESTROYED_RECORD:
        *pEventGroup = F_XCLIENT_MSG_GROUP_PVR_RECORD;
        break;

    case E_XPVR_NOTIFY_CREATED_LIVE:
    case E_XPVR_NOTIFY_START_LIVE:
    case E_XPVR_NOTIFY_STOP_LIVE:
    case E_XPVR_NOTIFY_DESTROYED_LIVE:
    case E_XPVR_NOTIFY_LIVE_SNATCHED:
	case E_XPVR_NOTIFY_END_LIVE:
    case E_XPVR_NOTIFY_SERVER_BUFFER_DEPTH_EXPIRED:
	/* cq 2381319 - in LIVE suspended cases, to cleanup the RB of previous service, 
					WARN_LIVE is also notified to EPGEngine. 
					For more details refer to CQ details */
	case E_XPVR_NOTIFY_WARN_LIVE:
        *pEventGroup = F_XCLIENT_MSG_GROUP_PVR_TUNE;
        break;

    case E_XPVR_NOTIFY_TUNING_STATE_CHANGED:
	case E_XPVR_NOTIFY_ENABLE:
    case E_XPVR_NOTIFY_OFFSET_REACHED:        
        *pEventGroup = F_XCLIENT_MSG_GROUP_PVR_GENERAL;
        break;

    case E_XPVR_NOTIFY_CREATED_PLAY:
    case E_XPVR_NOTIFY_START_PLAY:
    case E_XPVR_NOTIFY_STOP_PLAY:
    case E_XPVR_NOTIFY_DESTROYED_PLAY:
    case E_XPVR_NOTIFY_SPEED:
    case E_XPVR_NOTIFY_OFFSET:
    case E_XPVR_NOTIFY_REACHED_BEGIN:
    case E_XPVR_NOTIFY_REACHED_END:
    case E_XPVR_NOTIFY_REACHED_INTERRUPTION:
    case E_XPVR_NOTIFY_REACHED_NEW_EVENT:
    case E_XPVR_NOTIFY_REACHED_CONTENT_INFO:
	case E_XPVR_NOTIFY_WARN_PLAY:	/*MR-DVR: Playback reached end of buffer due to network bandwidth issue at client side*/
        *pEventGroup = F_XCLIENT_MSG_GROUP_PVR_PLAY;
        break;

    case E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD:
    case E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD:
	case E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD_SPLIT:
	case E_XPVR_NOTIFY_END_REVIEW_BUFFER:
       case E_XPVR_NOTIFY_RB_EVENT_CUT_AND_SAVED:
	case E_XPVR_NOTIFY_CLEANEDUP_REVIEW_BUFFER_FILE:	   	
		*pEventGroup = F_XCLIENT_MSG_GROUP_PVR_REVIEW_BUFFER;
		break;

    case E_XCONFLICT_NOTIFY_OCCURRED:
        *pEventGroup = F_XCLIENT_MSG_GROUP_CONFLICT_OCCURRED;
        break;

    case E_XCONFLICT_NOTIFY_RESOLVED:
        *pEventGroup = F_XCLIENT_MSG_GROUP_CONFLICT_RESOLVED;
        break;

	case E_XRCM_NOTIFY_CONFLICT_OPENED:
	case E_XRCM_NOTIFY_CONFLICT_RESOLVED:
	case E_XRCM_NOTIFY_CONFLICT_UPDATED:
        *pEventGroup = F_XCLIENT_MSG_GROUP_XRCM_CONFLICT_OCCURRED;
        break;

	case E_XCLIENT_NOTIFY_CLIENT_ADDED:
	case E_XCLIENT_NOTIFY_CLIENT_DELETING:
	case E_XCLIENT_NOTIFY_CLIENT_PROPERTY_CHANGED:
	case E_XCLIENT_NOTIFY_CLIENT_OPENED:
	case E_XCLIENT_NOTIFY_CLIENT_CLOSING:
		*pEventGroup = F_XCLIENT_MSG_GROUP_XCLIENT_EVENTS;
		break;

	case E_XSETUP_NOTIFY_VALUE_CHANGED:
		*pEventGroup = F_XCLIENT_MSG_GROUP_XSETUP_EVENTS;
		break;
        case E_XPUSH_NOTIFY_READY:
		*pEventGroup = F_XCLIENT_MSG_GROUP_XPUSH_EVENTS;
		break;
	
	case E_XUTIL_NOTIFY_DISK_CHECK_RESULT:
		*pEventGroup = F_XCLIENT_MSG_GROUP_XUTIL_EVENTS;
		break;

	case E_XPVR_NOTIFY_CREATED_DTUNE:
        *pEventGroup =  F_XCLIENT_MSG_GROUP_PVR_DTUNE;
        break;

	case E_XPVR_NOTIFY_START_DTUNE:
        *pEventGroup =  F_XCLIENT_MSG_GROUP_PVR_DTUNE;
        break;

	case E_XPVR_NOTIFY_STOP_DTUNE:
        *pEventGroup =  F_XCLIENT_MSG_GROUP_PVR_DTUNE;
        break;

	case E_XPVR_NOTIFY_DESTROYED_DTUNE:
        *pEventGroup =  F_XCLIENT_MSG_GROUP_PVR_DTUNE;
        break;

	case E_XPVR_NOTIFY_DTUNE_SNATCHED:
        *pEventGroup =  F_XCLIENT_MSG_GROUP_PVR_DTUNE;
        break;

	case E_XPVR_NOTIFY_WARN_DTUNE:
        *pEventGroup =  F_XCLIENT_MSG_GROUP_PVR_DTUNE;
        break;
	
	case E_XPVR_NOTIFY_ERR_DTUNE:
        *pEventGroup =  F_XCLIENT_MSG_GROUP_PVR_DTUNE;
        break;

	case E_XDEVICE_MANAGER_NOTIFY:
	case E_XDEVMAN_NOTIFY_DEVICE_ACTIVITY:
	case E_XDEVICEMAN_NOTIFY_POWER_STATE_CHANGED:
	/*
	 *For HDD extender, expansion hdd active notification will be send in PVR mode also.
	 *so add activation state change also in the event group. Not sure if
	 *its a right place to provide the fix
	 */	
#ifdef XTVSER_FEATURE_HDD_EXTENDER
	case E_XDEVMAN_NOTIFY_ACTIVATION_STATE_CHANGED:
#endif /*XTVSER_FEATURE_HDD_EXTENDER*/
		*pEventGroup =  F_XCLIENT_MSG_GROUP_XDEVICEMAN_EVENTS;
		break;

	case E_XPVR_NOTIFY_CTRANSFER_PLAYBACK_POSSIBLE_MONITOR_EVENT:
		*pEventGroup =  F_XCLIENT_MSG_GROUP_PVR_CTRANSFER;
		break;
/* Notify clients when a signup is added/deleted */
    case E_XPUSH_NOTIFY_ADDED:
    case E_XPUSH_NOTIFY_DELETED:
	case E_XPUSH_NOTIFY_DELETED_TRANSCODE:	
	case E_XPUSH_NOTIFY_SIGNUP_UPDATED  :
	case E_XPUSH_NOTIFY_PROP_PROPAGATED  :	
        *pEventGroup = F_XCLIENT_MSG_GROUP_XSIGNUP_EVENTS;
        break;
#ifdef XTVSER_FEATURE_XTAG
	case E_XTAG_NOTIFY_ADDED:
	case E_XTAG_NOTIFY_DELETE:
	case E_XTAG_NOTIFY_PROP_UPDATED:
		*pEventGroup = F_XCLIENT_MSG_GROUP_XTAG_EVENTS;
		break;
#endif
#ifdef XTVSER_FEATURE_HDD_EXTENDER
	case E_eHDDMGR_NOTIFY_eHDD_ACTIVITY:
		*pEventGroup = F_XCLIENT_MSG_GROUP_eHDDMGR;
		break;
#endif /*XTVSER_FEATURE_HDD_EXTENDER*/

#ifdef XTVSER_DAI_BDL_DELIVERY
	case E_BDL_NOTIFY_REBOOK_ASSET:
	case E_BDL_NOTIFY_SCHEDULE_UPDATED:
		*pEventGroup = F_XCLIENT_MSG_GROUP_BDL_EVENTS;
		break;
#endif /*XTVSER_DAI_BDL_DELIVERY*/

    default:
		if ((event >= E_EXTERNAL_NOTIFY_RESERVED_RANGE_START) &&
			(event <= E_EXTERNAL_NOTIFY_RESERVED_RANGE_END))
		{
			*pEventGroup = F_XCLIENT_MSG_GROUP_EXTERNAL_COMPONENTS_EVENTS;
		}
		else if (event > E_XNOTIFY_TYPE_EXTERNAL_LAST) 
		{
			/* currently all out of range notifications will be considered as epg internal events */
        	*pEventGroup = F_XCLIENT_MSG_GROUP_EPG_APP_EVENTS;
		} 
		else 
		{
        	*pEventGroup = F_XCLIENT_MSG_GROUP_NONE;
		}
        break;
    } /* switch */

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XCLIENT_GenerateMsg(_in_ XUSHORT event,
                                    _in_ XULONG id,
                                    _in_ XULONG msg_param,
                                    _out_ XCLIENT_notifyParams *pNotifyParams)
/*!<
  \Description: Copy message parts to the XMSG structure
  \Parameters:
      \- event :
      \- id :
      \- msg_param :
      \- pNotifyParams :
  \Returns:

\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XCLIENT_GenerateMsg)

    XSTATUS stat = X_OK;

    pNotifyParams->reason = event;
    pNotifyParams->identifier = id;
    pNotifyParams->result.unsigned_val = msg_param;

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XCLIENT_CheckDestination(XCLIENT_ID clientID,
										 XLOCATOR	*pDestination,
										 XBOOL* pbDestinationInClient,
										 XCLIENT_EVENT_MASK* pMaskDestination)
/*!<
  \Description:
  \Parameters:
      \- clientID :
      \- pDestination :
      \- pbDestinationInClient :
      \- pMaskDestination :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XCLIENT_CheckDestination)

    XSTATUS stat = X_OK;
	int num_dest = 0;
	int i =0;
	XBOOL isSame = XFALSE;

	*pbDestinationInClient = XFALSE;
	*pMaskDestination = 0;

	if(stat == X_OK)
	{
		stat = XPVR_GetClientDestinations(clientID, &num_dest,destinations);
	}

	for(i=0; i<num_dest && stat == X_OK; i++)
	{
		stat = XMW_LOCATOR_IsSame(&(destinations[i]), pDestination, &isSame);

		if((stat == X_OK) && (isSame == XTRUE))
		{
			*pbDestinationInClient = XTRUE;
			break;
		}
	}

	if((stat == X_OK)&&(*pbDestinationInClient == XTRUE))
	{
		/* If the mask will be done per link "Destination - Client", then here should get the mask for the link.
			Currently, all destinations in a client have the same mask */
        stat = XCLIENT_GetPropNumber(clientID, E_XCLIENT_PROP_EVENT_MASK_XCON_DESTINATION, pMaskDestination);

	}

	XDEBUG_ASSERT(stat == X_OK);

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XCLIENT_FindBroadcastClientByName  (_in_		XUCHAR *clientName,
												    _out_		XCLIENT_BROADCAST_ENTRY** pBroadcastEntry)
/*!<
  \Description: Finds XCLIENT_BROADCAST_ENTRY by clientName - if exists.
  \Parameters:
      \- clientName : client name, that we need to find
      \- pBroadcastEntry : pointer to the found entry in BroadcastEntries array, or XNULL if client was not found
  \Returns:
  XSTATUS_OK - if the client was found in BroadcastEntries array.
  XSTATUS_NO_MATCH - If the client was not found in BroadcastEntries array.
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XCLIENT_FindBroadcastClientByName)

    XULONG i;
    XSTATUS stat = X_OK;
    XBOOL found = XFALSE;

	XDEBUG_ASSERT(pBroadcastEntry != XNULL);

	*pBroadcastEntry = XNULL;

	for (i=0; i<XCLIENT_MAX_CLIENT_NUM; i++) {
		if ((!(BroadcastEntries[i].isFree)) && (!strncmp((char *)BroadcastEntries[i].clientName, (char *)clientName, XCLIENT_MAX_NAME_LEN)) ) {
			found = XTRUE;
			*pBroadcastEntry = BroadcastEntries+i;
			break;
		}
	}

	if (!found) {
		stat = XSTATUS_NO_MATCH;
	}

	XDEBUG_HIGH_REPORT_1(0u, "XCLIENT_FindBroadcastClientByName finished stat=%d\n",(XLONG)stat);
	return stat;
}

PRVFUNC XSTATUS XCLIENT_NewBroadcastClient (_in_		XUCHAR *clientName,
											_in_		XCLIENT_NOTIFY_TYPE notify_type,
											_in_		XCLIENT_notifyFUNC func,
											_out_		XCLIENT_BROADCAST_ENTRY** pBroadcastEntry)
{
    XDEBUG_DEFINE_FUNC(XCLIENT_NewBroadcastClient)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	XLONG i;
	XCLIENT_ID client_id;

	XDEBUG_ASSERT(pBroadcastEntry != XNULL);

	*pBroadcastEntry = XNULL;

    for ( i = 0;i < XCLIENT_MAX_CLIENT_NUM;i++) {
        /* find first empty entry*/
		if (BroadcastEntries[i].isFree)
			break;
    }

	/* if there isn`t place for new client - return error */
	if (i >= XCLIENT_MAX_CLIENT_NUM) {
        stat = XCLIENT_ERR_LIST_FULL;
	}
	else {
		BroadcastEntries[i].isFree = XFALSE;
		strncpy((char *)BroadcastEntries[i].clientName, (char *)clientName, XCLIENT_MAX_NAME_LEN);
		BroadcastEntries[i].notifyType = notify_type;
		BroadcastEntries[i].notifyFunc = func;
		*pBroadcastEntry = BroadcastEntries + i;
	}

	if (Is_XclientDB_Active) {
		/* check if this client is also registered in the DB. If yes - don't activate the broadcast mechanism for it. */
		stat = XCLIENT_GetFatalError();

		if (stat == X_OK) {
			lock_stat = XCLIENT_Lock();
			stat = lock_stat;
		}

		/*search for exist client, if found just return its client id*/
		if (stat == X_OK)
			stat = XCLIENT_FindByName(clientName, &client_id);

		/*if not found - activate broadcast */
		if (stat == XCLIENT_ERR_NOT_FOUND) {
			BroadcastEntries[i].isActive = XTRUE;
			stat = X_OK;
		}
		else {
			BroadcastEntries[i].isActive = XFALSE;
			XDEBUG_HIGH_REPORT_1(0u, "Client is also in DB (client_id=%d). Broadcast is currently not active\n",client_id);
		}

		if (lock_stat == X_OK)
			lock_stat = XCLIENT_Unlock();

		if (stat == X_OK)
			stat = lock_stat;
	}
	else {
		/* if no DB - activate the broadcast mechanism for this client */
		BroadcastEntries[i].isActive = XTRUE;
	}

	XDEBUG_HIGH_REPORT_2(0u, "XCLIENT_NewBroadcastClient finished stat=%d. isBroadcastActive=%d\n",(XLONG)stat, BroadcastEntries[i].isActive);

    return stat;	
}

PRVFUNC XSTATUS XCLIENT_TermPvrMode (void)
{
    XDEBUG_DEFINE_FUNC(XCLIENT_TermPvrMode)

    XSTATUS stat=X_OK;
    int i;
    XBOOL isValid;
	XBOOL isOpen;

	/* This function should terminate the PVR functionality in XClient. This means closure of all 
	DB-dependent objects, but not general data-structures that are needed also in live-mode. */

    /*Need to close all entries of db-clients. Search opened clients in the list*/
    for ( i = 0;i < XCLIENT_MAX_CLIENT_NUM;i++) {
        /* if entry is invalid don`t enter to other checks*/
        XCLIENT_EntryIsValid(ClientEntries[i].clientID, &isValid);
        if (isValid) {
			if (stat == X_OK)
				stat = XCLIENT_IsOpen(ClientEntries[i].clientID,&isOpen);
            if (stat == X_OK && isOpen)
                stat = XCLIENT_Close(ClientEntries[i].clientID);
        }
    }


    /*terminates database*/
	if(stat == X_OK)
		/*don`t get stat from this function, because return is X_ERROR*/
		XDB_DBTerm(Db_init.id);

	XDEBUG_HIGH_REPORT_1(0u, "XCLIENT_TermPvrMode finished stat=%d\n",(XLONG)stat);
	
    return stat;
}
