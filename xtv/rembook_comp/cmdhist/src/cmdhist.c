/*****************************************************************************
*  Copyright (c) 2004  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV
*  Task/Module Name    :  BgBook - Background Booking
*  File Name           :  CmdHist.c
*  Author              :  Michal Kastner
*  Originated          :  22/06/04
*  Description         :  Manages a database of commands.
 *                        Each command has an expiration when it should be deleted from the Database.
******************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xdebug_ng.h"
#include "xtvser_common.h"
#include "xdb.h"
#include "tdate.h"
#include "xtv1_037.h"

/* project include files */
/*#include "bgbook_p.h"*/
#include "cmdhist_p.h"
#include "cmdhist.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE(__FILE__, REMB)

enum _tables
{
    TBL_CMDS = 0,
    TBL_LAST
};
enum _props
{
    E_CMDHIST_PROP_CMD_ID = 0,
    E_CMDHIST_PROP_EXPIRATION,
    /* Add any other property here */
    /* The following 3 properties are mandatory and used by the DB*/
    E_CMDHIST_PROP_NULLMAP,
    E_CMDHIST_PROP_CHECKSUM,
    E_CMDHIST_PROP_SEQ,
    E_CMDHIST_PROP_LAST
};
enum _indexes
{
    IDX_CMD_ID = 0,
    IDX_EXPIRED,
    IDX_ADDITION,
    IDX_LAST
};

#define COMPARE_RESULT_EQUAL            0
#define COMPARE_RESULT_FIRST_GREATER    1
#define COMPARE_RESULT_SECOND_GREATER   (-1)

#define CMDHIST_MAX_SIZE                100

/* This definition is based on the assumption that for each index there is 1 cursor */
#define MAX_CURSORS IDX_LAST

/* define PSC client name */
#define CMDHIST_PSC_CLIENT_NAME "CMDHIST" /* [YS@NDS, 17/08/05] Rollback support */

typedef struct _CMDHIST
{
    XDB_CLIENT* DBclient;
    XDB_CURSOR* cmd_id_non_expired_cursor;
    XDB_CURSOR* expired_cursor;
    XDB_CURSOR* addition_cursor;
	XCLIENT_ID  xclient_id; 	/* [YS@NDS, 17/08/05] Rollback support */
    XSTATUS     xstatus;
} CMDHIST;

typedef int (*XULONG_COMPARE)(XULONG, XULONG);


#define EXIT_XERR_OK_GO(xstatus) \
        { if (xstatus != XSTATUS_OK) \
          { \
            XDEBUG_LOW_REPORT_2(0u, "(%d) return %d", __LINE__, xstatus); \
          } \
        }

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static XDB_PROP CMD_props[] =
{
    { E_CMDHIST_PROP_CMD_ID,          XDB_PROP_PRIMARY | XDB_PROP_ULONG,                        1 },
    { E_CMDHIST_PROP_EXPIRATION,      XDB_PROP_PRIMARY | XDB_PROP_ULONG,                        1 },
    { E_CMDHIST_PROP_NULLMAP,         XDB_PROP_PRIMARY | XDB_PROP_ULONG | XDB_PROP_NULLMAP,     (E_CMDHIST_PROP_LAST + 2)/32 + 1 },
    { E_CMDHIST_PROP_CHECKSUM,        XDB_PROP_PRIMARY | XDB_PROP_ULONG | XDB_PROP_CHECKSUM,    1 },
    { E_CMDHIST_PROP_SEQ,             XDB_PROP_PRIMARY | XDB_PROP_ULONG | XDB_PROP_SEQ,         1 }
};

static XDB_TABLE_INIT CMDHIST_TBLinit[] =
{
   {
        TBL_CMDS,               /* XUSHORT      index;        */
        1,                      /* XULONG       schema;       */
        "cmd.dbf",              /* XSTRING      filename;     */
        XELEMENTS(CMD_props),   /* XUCHAR       num_props;    */
        CMD_props,              /* TBL_PROP     *props;       */
        CMDHIST_MAX_SIZE,       /* XSHORT       max_records;  */
        CMDHIST_MAX_SIZE,       /* XSHORT       max_cached;   */
        5,                      /* XUCHAR       max_listeners;*/
		XTRUE                   /* XBOOL		is_use_backup;*/
    }
};


static XDB_INDEX_INIT CMDHIST_IDXinit[] =
{
    {IDX_CMD_ID,    TBL_CMDS,   NULL,   NULL,   INDEX_MANUAL,   1,  NULL},
    {IDX_EXPIRED,   TBL_CMDS,   NULL,   NULL,   INDEX_MANUAL,   1,  NULL},
    {IDX_ADDITION,  TBL_CMDS,   NULL,   NULL,   INDEX_MANUAL,   1,  NULL},
};

static XDB_INIT CMDHIST_DBinit =
{
    XDB_CMDHIST,                    /* XUSHORT      id;				*/
    CMDHIST_SCHEMA,                 /* XULONG       version;		*/
    CMDHIST_TBLinit,                /* TBL_INIT     *db_inits;		*/
    XELEMENTS(CMDHIST_TBLinit),     /* XUSHORT      num_tables;		*/
    CMDHIST_IDXinit,                /* INDEX_INIT   *index_inits;	*/
    XELEMENTS(CMDHIST_IDXinit),     /* XUSHORT      num_indexes;	*/
    MAX_CURSORS,                    /* XUSHORT      num_cursors;	*/
    1,                              /* XUSHORT      num_clients;	*/
    NULL,                           /* TRANS_INIT   trans_init;		*/
    500,                            /* XLONG        max_lock_milli;	*/
    10000                           /* XLONG        flush_milli;	*/
};

static CMDHIST TheCmdHistInst = {XNULL, XNULL, XNULL, XNULL, 0,XSTATUS_NOT_AVAILABLE};
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PRVFUNC int CompareCommandId( _in_ XULONG, _in_ XULONG);
PRVFUNC int SortByCommandID( _in_ XDB_CURSOR*, _in_ XUSHORT, _in_ XUSHORT);
PRVFUNC int FilterExpired( _in_ XDB_CURSOR*, _in_ XUSHORT);
PRVFUNC int FilterNonExpired( _in_ XDB_CURSOR*, _in_ XUSHORT);

PUBFUNC XSTATUS CMDHIST_Clean(void);
PRVFUNC XSTATUS CMDHIST_CreateView( _in_ XDB_CLIENT*    xdb_client,
                                    _in_ XUSHORT        tbl_id,
                                    _in_ XUSHORT        idx_id,
                                    _in_ XDB_SORT       sort_func,
                                    _in_ XDB_FILTER     filter_func,
                                    _out_ XDB_CURSOR**  created_cursor);

PRVFUNC XSTATUS CMDHIST_BinarySearchXULONG( _in_  XDB_CLIENT*    xdb_client,
                                            _in_  XDB_CURSOR*    xdb_cursor,
                                            _in_  int            prop_id,
                                            _in_  XULONG         key,
                                            _in_  XULONG_COMPARE compare,
                                            _out_ XBOOL*         found,
                                            _out_ XUSHORT*       found_index);

PRVFUNC XSTATUS CMDHIST_PivotLinearSearchXULONGXULONG( _in_  XDB_CLIENT*    xdb_client,
                                                       _in_  XDB_CURSOR*    xdb_cursor,
                                                       _in_  XUSHORT        pivot_index,
                                                       _in_  int            pivot_prop_id,
                                                       _in_  XULONG         pivot_key,
                                                       _in_  XULONG_COMPARE pivot_compare,
                                                       _in_  int            prop_id,
                                                       _in_  XULONG         key,
                                                       _in_  XULONG_COMPARE compare,
                                                       _out_ XBOOL*         found,
                                                       _out_ XUSHORT*       found_item);

/* -- This function shall be removed out of comment when schema version increases -- */

/*PRVFUNC XSTATUS CMDHIST_SchemaChange(XULONG version);*/

#ifdef CMDHIST_CONFIG_DEBUG_ON
PRVFUNC void CMDHIST_PrintView(_in_ XDB_CURSOR* xdb_cursor);
#endif

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================*/
PUBFUNC XSTATUS CMDHIST_Init(void)
{
    XDEBUG_DEFINE_FUNC(CMDHIST_Init)
    static  XBOOL   initialized = XFALSE;
	XULONG			version;

	XDEBUG_APIENTER_0(0u, "(void)");

    if ( !initialized )
    {
        initialized = XTRUE;

        /* Init the command history DB */
        TheCmdHistInst.xstatus = XDB_DBInit(&CMDHIST_DBinit);
        XERR_OK_GO( TheCmdHistInst.xstatus);

        /* Create a client to the command history DB */
        TheCmdHistInst.xstatus = XDB_ClientAdd ( XDB_CMDHIST, &TheCmdHistInst.DBclient, XTRUE );
        XERR_OK_GO(TheCmdHistInst.xstatus);

        /* Create a view sorted by COMMAND_ID and filtered by non-expired commands */
        TheCmdHistInst.xstatus = CMDHIST_CreateView(TheCmdHistInst.DBclient,
                                                      TBL_CMDS, IDX_CMD_ID,
                                                      SortByCommandID, FilterNonExpired,
                                                      &TheCmdHistInst.cmd_id_non_expired_cursor);
        XERR_OK_GO(TheCmdHistInst.xstatus);

        /* Create a view filtered by expiration */
        TheCmdHistInst.xstatus = CMDHIST_CreateView(TheCmdHistInst.DBclient,
                                                      TBL_CMDS, IDX_EXPIRED,
                                                      NULL, FilterExpired,
                                                      &TheCmdHistInst.expired_cursor);
        XERR_OK_GO(TheCmdHistInst.xstatus);

        /* Create a cursor for addition */
        TheCmdHistInst.xstatus = CMDHIST_CreateView(TheCmdHistInst.DBclient,
                                                      TBL_CMDS, IDX_ADDITION,
                                                      NULL, NULL,
                                                      &TheCmdHistInst.addition_cursor);
        XERR_OK_GO(TheCmdHistInst.xstatus);

		/* [YS@NDS, 17/08/05] Rollback support */

		/* Register as a client to XCLIENT in order to store the SCHEMA number */
		TheCmdHistInst.xstatus = XCLIENT_Add((XUCHAR *)CMDHIST_PSC_CLIENT_NAME, &(TheCmdHistInst.xclient_id));
		XERR_OK_GO(TheCmdHistInst.xstatus);
		XDEBUG_LOW_REPORT_1(0u, "client %d was added to xclient db\n",TheCmdHistInst.xclient_id);

		/* Get the client's version */
		TheCmdHistInst.xstatus = XCLIENT_GetPropNumber(TheCmdHistInst.xclient_id, E_XCLIENT_PROP_VERSION, &version);
		XERR_OK_GO(TheCmdHistInst.xstatus);
		/* If the hard coded version is greater than the current version, initialize the new schema */


		/* -- In case of CMDHIST_SCHEMA change, remove comment from the following 'if'
		 *    statement. --

		if (version < CMDHIST_SCHEMA)
		{
			TheCmdHistInst.xstatus = CMDHIST_SchemaChange(version);
		}
		*/

		/* There could be that the schema number was never set */
		if (TheCmdHistInst.xstatus == XSTATUS_NOT_INITIALIZED)
		{
			XERR_RECOVER(TheCmdHistInst.xstatus);
		}
		XERR_OK_GO(TheCmdHistInst.xstatus);

		/* Set the DB the new schema*/
		TheCmdHistInst.xstatus = XCLIENT_SetPropNumber(TheCmdHistInst.xclient_id, E_XCLIENT_PROP_VERSION, CMDHIST_SCHEMA);
		XERR_OK_GO(TheCmdHistInst.xstatus);

		/* -- End of change -- */

#ifdef CMDHIST_CONFIG_DEBUG_ON
        /* Print out all the views */
        CMDHIST_PrintView(TheCmdHistInst.cmd_id_non_expired_cursor);
        CMDHIST_PrintView(TheCmdHistInst.expired_cursor);
        CMDHIST_PrintView(TheCmdHistInst.addition_cursor);
#endif

        TheCmdHistInst.xstatus = CMDHIST_Clean();
        XERR_OK_GO(TheCmdHistInst.xstatus);
    }

XDEBUG_EXIT_POINT;
    /* Dont free resources even if initialization failed */
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", TheCmdHistInst.xstatus);
    return TheCmdHistInst.xstatus;
}

/*===========================================================================*/
/* [YS@NDS, 11/08/05] ShutDown Mechanism fix */
PUBFUNC XSTATUS CMDHIST_Term(void)
{
	XDEBUG_DEFINE_FUNC(CMDHIST_Term)
        /* Note that the returned statuses are not check
         * as we want to perform each call whatsoever.
         */
	XSTATUS xstatus = TheCmdHistInst.xstatus;

	XDEBUG_APIENTER_0(0u, "(void)");

	/* shut off CmdHist database upon termination (invoked upon software download) */
	if (TheCmdHistInst.xstatus != XSTATUS_NOT_AVAILABLE)
	{
		xstatus = XDB_DBTerm(CMDHIST_DBinit.id);
		XERR_OK_GO(xstatus);
	}
	/* Set the TheCmdHistInst to NOT_AVAILABLE, as CmdHist database is not available */
	TheCmdHistInst.xstatus = XSTATUS_NOT_AVAILABLE;

XDEBUG_EXIT_POINT;

	if (xstatus != XSTATUS_OK)
	{
		XDEBUG_LOW_REPORT_0(0u, "CmdHist Database failed to terminate it's session! \n");
		/* If the database failed to shut down - recover, as there is nothing we can do */
		XERR_RECOVER(xstatus);
	}

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", xstatus);
	return xstatus;
}
/*===========================================================================*/
PUBFUNC XSTATUS CMDHIST_FindCommand( _in_ CMDHIST_COMMAND_ID command_id, _in_ CMDHIST_EXPIRATION expiration, _out_ XBOOL *found)
{
    XDEBUG_DEFINE_FUNC(CMDHIST_FindCommand)
    XUSHORT             found_item=0xFFFF;
    XSTATUS             xstatus = TheCmdHistInst.xstatus;

	XDEBUG_APIENTER_2(0u, "(CMDHIST_COMMAND_ID:%d, CMDHIST_EXPIRATION:%d)", command_id, expiration);

    /* If hist_client's state is not OK, exit */
    XERR_OK_GO(TheCmdHistInst.xstatus);

#ifdef CMDHIST_CONFIG_DEBUG_ON
    /* Print out all the views */
    CMDHIST_PrintView(TheCmdHistInst.cmd_id_non_expired_cursor);
    CMDHIST_PrintView(TheCmdHistInst.expired_cursor);
    CMDHIST_PrintView(TheCmdHistInst.addition_cursor);
#endif

    /* use binary search to find the command_id */
    *found = XFALSE;
    xstatus = CMDHIST_BinarySearchXULONG(TheCmdHistInst.DBclient,
                                                      TheCmdHistInst.cmd_id_non_expired_cursor,
                                                      E_CMDHIST_PROP_CMD_ID,
                                                      command_id,
                                                      CompareCommandId,
                                                      found,
                                                      &found_item);
    XERR_OK_GO(xstatus);

    if ( *found )
    {
        /* If a record with the requested command ID was found by the binary search,
        * it is not enough as the key is command_id + expiration.
        * There is a need to check from the found item backwards and forwards whether
        * there are other records with the same command ID that the expiration is as requested */
        xstatus = CMDHIST_PivotLinearSearchXULONGXULONG(TheCmdHistInst.DBclient,
                                                        TheCmdHistInst.cmd_id_non_expired_cursor,
                                                        found_item,
                                                        E_CMDHIST_PROP_CMD_ID,
                                                        command_id,
                                                        CompareCommandId,
                                                        E_CMDHIST_PROP_EXPIRATION,
                                                        expiration,
                                                        CompareCommandId,
                                                        found,
                                                        &found_item);
        XERR_OK_GO(xstatus);
    }

	XDEBUG_EXIT_POINT;
	XDEBUG_APIEXIT_2(0u, "(XSTATUS:%d) _out_:(XBOOL*:%d)", xstatus, *found);
    return xstatus;
}

/*===========================================================================*/
PUBFUNC XSTATUS CMDHIST_AddCommand( _in_ CMDHIST_COMMAND_ID command_id, _in_ CMDHIST_EXPIRATION expiration)
{
    XDEBUG_DEFINE_FUNC(CMDHIST_AddCommand)
    XBOOL   write_lock = XFALSE;
    XSTATUS             xstatus = TheCmdHistInst.xstatus;

	XDEBUG_APIENTER_2(0u, "(CMDHIST_COMMAND_ID:%d, CMDHIST_EXPIRATION:%d)", command_id, expiration);
    /* If hist_client's state is not OK, exit */
    XERR_OK_GO(TheCmdHistInst.xstatus);

    xstatus = XDB_WriteLock(TheCmdHistInst.DBclient);
    XERR_OK_GO(xstatus);
    write_lock = XTRUE;

    xstatus = XDB_AllocRec(TheCmdHistInst.addition_cursor);
    /* If allocation failed, try to clean expired records */
    if ( xstatus != XSTATUS_OK)
    {
        XERR_RECOVER(TheCmdHistInst.xstatus);
        xstatus = CMDHIST_Clean();
        XERR_OK_GO(xstatus);
        xstatus = XDB_AllocRec(TheCmdHistInst.addition_cursor);
        XERR_OK_GO(xstatus);
    }

    /* fill the allocated record */
    xstatus = XDB_GetSetProp(TheCmdHistInst.addition_cursor, E_CMDHIST_PROP_CMD_ID, 0, &command_id, 1, XTRUE);
    XERR_OK_GO(xstatus);
    xstatus = XDB_GetSetProp(TheCmdHistInst.addition_cursor, E_CMDHIST_PROP_EXPIRATION, 0, &expiration, 1, XTRUE);
    XERR_OK_GO(xstatus);

	/*CQ 89465, call XDB_IndexRefreshAll under a locked session */
    /* Unlock the DB */
	/*
    xstatus = XDB_WriteUnlock(TheCmdHistInst.DBclient);
    XERR_OK_GO(xstatus);
    write_lock = XFALSE;
	*/

    /* As all the indexes are defined as MANUAL they should be refreshed  */
    xstatus = XDB_IndexRefreshAll(TheCmdHistInst.DBclient);
    XERR_OK_GO(xstatus);

	/* Unlock the DB */
	xstatus = XDB_WriteUnlock(TheCmdHistInst.DBclient);
    XERR_OK_GO(xstatus);
    write_lock = XFALSE;

#ifdef CMDHIST_CONFIG_DEBUG_ON
    CMDHIST_PrintView(TheCmdHistInst.cmd_id_non_expired_cursor);
    CMDHIST_PrintView(TheCmdHistInst.expired_cursor);
    CMDHIST_PrintView(TheCmdHistInst.addition_cursor);
#endif

XDEBUG_EXIT_POINT;
    if ( write_lock)
    {
        TheCmdHistInst.xstatus = XDB_WriteUnlock(TheCmdHistInst.DBclient);
        EXIT_XERR_OK_GO( TheCmdHistInst.xstatus );
    }
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", xstatus);
    return xstatus;
}

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS CMDHIST_Clean(void)
/*!<
  \Description: Cleans the expired commands from the CMDHIST DB
  \Parameters:  None
  \Returns:     XSTATUS_OK if succesfull, an error value otherwise
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(CMDHIST_Clean)

    XUSHORT     num_items;
    XUSHORT     i;
    XBOOL       write_lock = XFALSE;
    XSTATUS     xstatus = TheCmdHistInst.xstatus;

    /* If hist_client's state is not OK, exit */
    XERR_OK_GO(TheCmdHistInst.xstatus);

    /* Lock the DB */
    xstatus = XDB_WriteLock(TheCmdHistInst.DBclient);
    XERR_OK_GO( xstatus );
    write_lock = XTRUE;

    /* Get the num of items in the specific view */
    xstatus = XDB_IndexGetNumItems(TheCmdHistInst.expired_cursor, &num_items);
    XERR_OK_GO( xstatus );

    /* Loop on the expired items and dlete them */
    for ( i = 0 ; i < num_items ; i++ )
    {
        xstatus = XDB_IndexSetItem(TheCmdHistInst.expired_cursor, i);
        XERR_OK_GO( xstatus );
        xstatus = XDB_FreeRec(TheCmdHistInst.expired_cursor);
        XERR_OK_GO( xstatus );
    }

	/*CQ 89465, call XDB_IndexRefreshAll under a locked session */
    /* Unlock the DB */
    /*
    xstatus = XDB_WriteUnlock(TheCmdHistInst.DBclient);
    XERR_OK_GO( xstatus );
    write_lock = XFALSE;
    */

    /* As all the indexes are defined as MANUAL they should be refreshed  */
    xstatus = XDB_IndexRefreshAll(TheCmdHistInst.DBclient);
    XERR_OK_GO( xstatus );

	/* Unlock the DB */
	xstatus = XDB_WriteUnlock(TheCmdHistInst.DBclient);
    XERR_OK_GO( xstatus );
    write_lock = XFALSE;

#ifdef CMDHIST_CONFIG_DEBUG_ON
/*
 * TODO - handle a mechanism that knows when the DB is locked and not to try to re-lock which causes a dead-lock
    CMDHIST_PrintView(TheCmdHistInst.cmd_id_cursor);
    CMDHIST_PrintView(TheCmdHistInst.expired_cursor);
    CMDHIST_PrintView(TheCmdHistInst.addition_cursor);
 */
#endif

XDEBUG_EXIT_POINT;
    if ( write_lock)
    {
        TheCmdHistInst.xstatus = XDB_WriteUnlock(TheCmdHistInst.DBclient);
        EXIT_XERR_OK_GO( TheCmdHistInst.xstatus );
    }
    return xstatus;
}

/*---------------------------------------------------------------------------*/
PRVFUNC int CompareCommandId( _in_ XULONG xulong1, _in_ XULONG xulong2)
/*!<
  \Description: Compares 2 command ids. Used in the binary search
  \Parameters:
      \- xulong1 : the value of the first command id
      \- xulong1 : the value of the second command id
  \Returns:
      \-  COMPARE_RESULT_FIRST_GREATER if (xulong1 > xulong2)
      \-  COMPARE_RESULT_SECOND_GREATER if (xulong1 < xulong2)
      \-  COMPARE_RESULT_EQUAL if (xulong1 == xulong2)
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(CompareCommandId)
    int result;

    if ( xulong1 > xulong2 )
    {
        result = COMPARE_RESULT_FIRST_GREATER;
    }
    else if ( xulong2 > xulong1 )
    {
        result = COMPARE_RESULT_SECOND_GREATER;
    }
    else
    {
        result = COMPARE_RESULT_EQUAL;
    }

    return result;
}

/*---------------------------------------------------------------------------*/
PRVFUNC int SortByCommandID( _in_ XDB_CURSOR *p_cursor, _in_ XUSHORT rec1, _in_ XUSHORT rec2)
/*!<
  \Description: compares 2 records according to their command_id.
                passed to XDB when creating cmd_id_non_expired_cursor
  \Parameters:  defined by XDB (XDB_SORT)
  \Returns:     defined by XDB (XDB_SORT)
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(SortByCommandID)

    CMDHIST_COMMAND_ID  rec1_command_id;
    CMDHIST_COMMAND_ID  rec2_command_id;
    XSTATUS             xstatus = TheCmdHistInst.xstatus;

    /* If hist_client's state is not OK, exit */
    XERR_OK_GO(TheCmdHistInst.xstatus);

    /* get the command_id of the first record */
    xstatus = XDB_CursorSetRecord(p_cursor, rec1);
    XERR_OK_GO( xstatus );
    xstatus = XDB_GetSetProp(p_cursor, E_CMDHIST_PROP_CMD_ID, 0, &rec1_command_id, 1, XFALSE);
    XERR_OK_GO( xstatus );

    /* get the command_id of the second record */
    xstatus = XDB_CursorSetRecord(p_cursor, rec2);
    XERR_OK_GO( xstatus );
    xstatus = XDB_GetSetProp(p_cursor, E_CMDHIST_PROP_CMD_ID, 0, &rec2_command_id, 1, XFALSE);
    XERR_OK_GO( xstatus );


XDEBUG_EXIT_POINT;
    /* If something went wrong in getting the records' values,
     * the return value is unpredictable */
    if (rec1_command_id > rec2_command_id)
    {
        return COMPARE_RESULT_FIRST_GREATER;
    }
    else if (rec1_command_id < rec2_command_id)
    {
        return COMPARE_RESULT_SECOND_GREATER;
    }
    else
    {
        return COMPARE_RESULT_EQUAL;
    }
}


/*---------------------------------------------------------------------------*/
PRVFUNC int FilterExpired( _in_ XDB_CURSOR *p_cursor, _in_ XUSHORT rec)
/*!<
  \Description: Filters expired records.
                passed to XDB when creating expired_cursor
  \Parameters:  defined by XDB (XDB_FILTER)
  \Returns:     defined by XDB (XDB_FILTER)
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(FilterExpired)

    CMDHIST_EXPIRATION  rec_expiration;
    XTIME               xcurrent_time    = XTIME_ZERO;
	XTIME				xexpiration_time = XTIME_ZERO;
    XSTATUS             xstatus         = TheCmdHistInst.xstatus;
	int					is_expired      = 0;

    /* If hist_client's state is not OK, exit */
    XERR_OK_GO(TheCmdHistInst.xstatus);

    xstatus = TDATE_GetCurrent(&xcurrent_time);
    XERR_OK_GO( xstatus );

    /* get the expiration of the record */
    xstatus = XDB_CursorSetRecord(p_cursor, rec);
    XERR_OK_GO( xstatus );
    xstatus = XDB_GetSetProp(p_cursor, E_CMDHIST_PROP_EXPIRATION, 0, &rec_expiration, 1, XFALSE);
    XERR_OK_GO( xstatus );


XDEBUG_EXIT_POINT;
    /* return TRUE if ( (rec_expiration + (SEC_PER_DAY - SEC_PER_MIN)) < current_time) and FALSE otherwise */
    /* If something went wrong in getting the records' values, the return value is unpredictable */
	xexpiration_time.time = rec_expiration + (SEC_PER_DAY - SEC_PER_MIN);
	/* We add 24-hour period since an event is considered expired only at midnight */
	is_expired = TDATE_Compare(xexpiration_time, xcurrent_time);
	return ((is_expired == (-1)) ? 1 : 0);

}

/*---------------------------------------------------------------------------*/
PRVFUNC int FilterNonExpired( _in_ XDB_CURSOR *p_cursor, _in_ XUSHORT rec)
/*!<
  \Description: Filters non-expired records.
                passed to XDB when creating cmd_id_non_expired_cursor
  \Parameters:  defined by XDB (XDB_FILTER)
  \Returns:     defined by XDB (XDB_FILTER)
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(FilterNonExpired)

    CMDHIST_EXPIRATION  rec_expiration  = 0;
    XTIME               xcurrent_time    = XTIME_ZERO;
	XTIME				xexpiration_time = XTIME_ZERO;
    XSTATUS             xstatus         = TheCmdHistInst.xstatus;
	int					is_expired      = 0;

    /* If hist_client's state is not OK, exit */
    XERR_OK_GO(TheCmdHistInst.xstatus);

    xstatus = TDATE_GetCurrent(&xcurrent_time);
    XERR_OK_GO( xstatus );

    /* get the expiration of the record */
    xstatus = XDB_CursorSetRecord(p_cursor, rec);
    XERR_OK_GO( xstatus );
    xstatus = XDB_GetSetProp(p_cursor, E_CMDHIST_PROP_EXPIRATION, 0, &rec_expiration, 1, XFALSE);
    XERR_OK_GO( xstatus );

XDEBUG_EXIT_POINT;
    /* return TRUE if (rec_expiration + (SEC_PER_DAY - SEC_PER_MIN) >= current_time) and FALSE otherwise */
    /* If something went wrong in getting the records' values, the return is FALSE */
	xexpiration_time.time = rec_expiration + (SEC_PER_DAY - SEC_PER_MIN);
	/* We add 24-hour period since an event is considered expired only at midnight */
	is_expired = TDATE_Compare(xexpiration_time, xcurrent_time);
	return ((is_expired != (-1)) ? 1 : 0);

}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CMDHIST_CreateView( _in_ XDB_CLIENT* xdb_client,
                                    _in_ XUSHORT tbl_id, _in_ XUSHORT idx_id,
                                    _in_ XDB_SORT xdb_sort, _in_ XDB_FILTER xdb_filter,
                                    _out_ XDB_CURSOR** pp_cursor)
/*!<
  \Description: Creates a view sorted and filtered
                according to the recieved parameters.
  \Parameters:
      \- xdb_client :  the DB client
      \- tbl_id :      the ID of the table to be viewed
      \- idx_id :      the index to be sorted and filtered
      \- xdb_sort :    the sort function
      \- xdb_filter :  the filter function
      \- pp_cursor :   the created cursor
  \Returns:     XSTATUS_OK if succesfull, an error value otherwise
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(CMDHIST_CreateView)

	XBOOL   write_lock   = XFALSE;
    XBOOL   cursor_added = XFALSE;
    XSTATUS xstatus      = TheCmdHistInst.xstatus;

    /* If hist_client's state is not OK, exit */
    XERR_OK_GO(TheCmdHistInst.xstatus);

    /* Add a cursor to the DB */
    xstatus = XDB_CursorAdd (xdb_client, pp_cursor);
    XERR_OK_GO(xstatus);
    cursor_added = XTRUE;

    /* Attach a table to the cursor */
    xstatus = XDB_CursorSetTable(*pp_cursor, tbl_id);
    XERR_OK_GO(xstatus);

    /* Attach an index to the cursor */
    xstatus = XDB_CursorSetIndex(*pp_cursor, idx_id);
    XERR_OK_GO(xstatus);

    /* Attach a sort function to the cursor */
    if ( xdb_sort )
    {
        xstatus = _XDB_IndexSetSort(*pp_cursor, xdb_sort);
        XERR_OK_GO(xstatus);
    }

    /* Attach a filter function to the cursor */
    if ( xdb_filter )
    {
        xstatus = _XDB_IndexSetFilter(*pp_cursor, xdb_filter);
        XERR_OK_GO(xstatus);
    }

	/*CQ 89465, call XDB_IndexRefreshAll under a locked session */
	xstatus = XDB_WriteLock(TheCmdHistInst.DBclient);
    XERR_OK_GO(xstatus);
    write_lock = XTRUE;
    
    /* Refresh the cursor */
    xstatus = XDB_IndexRefresh(*pp_cursor);
    XERR_OK_GO(xstatus);

	/* Unlock the DB */
	xstatus = XDB_WriteUnlock(TheCmdHistInst.DBclient);
    XERR_OK_GO(xstatus);
    write_lock = XFALSE;

XDEBUG_EXIT_POINT;
    /* If a cursor failed to be created, free all used resources */
    if ( xstatus != XSTATUS_OK)
    {
        if ( cursor_added )
        {
            TheCmdHistInst.xstatus = XDB_CursorRemove(*pp_cursor);
            EXIT_XERR_OK_GO(TheCmdHistInst.xstatus);
        }
	
		if ( write_lock)
		{
			TheCmdHistInst.xstatus = XDB_WriteUnlock(TheCmdHistInst.DBclient);
			EXIT_XERR_OK_GO( TheCmdHistInst.xstatus );
		}
    }
	
    return xstatus;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CMDHIST_BinarySearchXULONG( _in_  XDB_CLIENT*    xdb_client,
                                        _in_  XDB_CURSOR*    xdb_cursor,
                                        _in_  int            prop_id,
                                        _in_  XULONG         key,
                                        _in_  XULONG_COMPARE compare,
                                        _out_ XBOOL*         found,
                                        _out_ XUSHORT*       found_item)
/*!<
  \Description: Performs a binary search on a view (which assumed to be sorted)
                according to a specific property of type XULONG.
  \Parameters:
      \- xdb_client :  the DB client
      \- xdb_cursor :  the cursor on the view to be searched
      \- prop_id :     the property to be used in the search
      \- key :         the searched key
      \- compare :     the comparison function
      \- found :       XTRUE if a record was found XFALSE otherwise
      \- found_item :  the index of the found record (within the view)
  \Returns:     XSTATUS_OK if succesfull, an error value otherwise
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(CMDHIST_BinarySearchXULONG)

    XUSHORT first_item      = 0;
    XUSHORT num_items;
    XULONG  found_property;
    int     compare_result;
    XBOOL   read_lock       = XFALSE;
    XSTATUS xstatus         = TheCmdHistInst.xstatus;

    /* If hist_client's state is not OK, exit */
    XERR_OK_GO(TheCmdHistInst.xstatus);

    *found = XFALSE;

    /* Lock the DB */
    xstatus = XDB_ReadLock(xdb_client);
    XERR_OK_GO(xstatus);
    read_lock = XTRUE;

    /* get the number of items */
    xstatus = XDB_IndexGetNumItems(xdb_cursor, &num_items);
    XERR_OK_GO(xstatus);

    while ( !(*found) )
    {
        if ( num_items == 0)
        {
            break;
        }
        else if ( num_items == 1 )
        {
            /* compare first item with key */
            xstatus = XDB_IndexSetItem(xdb_cursor, first_item);
            XERR_OK_GO(xstatus);
            xstatus = XDB_GetSetProp(xdb_cursor, prop_id, 0, &found_property, 1, XFALSE);
            XERR_OK_GO(xstatus);

            compare_result = compare(found_property, key);
            if ( compare_result == COMPARE_RESULT_EQUAL)
            {
                *found = XTRUE;
                *found_item = first_item;
            }
            break;
        }
        else
        {
            /* compare middle item with key */
            xstatus = XDB_IndexSetItem(xdb_cursor, first_item + num_items/2);
            XERR_OK_GO(xstatus);
            xstatus = XDB_GetSetProp(xdb_cursor, prop_id, 0, &found_property, 1, XFALSE);
            XERR_OK_GO(xstatus);

            compare_result = compare(found_property, key);
            if ( compare_result == COMPARE_RESULT_EQUAL )
            {
                *found = XTRUE;
                *found_item = first_item + num_items/2;
                break;
            }
            else if ( compare_result == COMPARE_RESULT_SECOND_GREATER )
            {
                first_item = first_item + num_items/2;
                num_items = num_items - num_items/2;
            }
            else
            {
                num_items = num_items/2;
            }
        }
    }

XDEBUG_EXIT_POINT;
    /* Unlock the DB */
    if ( read_lock)
    {
        TheCmdHistInst.xstatus = XDB_ReadUnlock(xdb_client);
        EXIT_XERR_OK_GO(TheCmdHistInst.xstatus);
    }
    return xstatus;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CMDHIST_PivotLinearSearchXULONGXULONG( _in_  XDB_CLIENT*    xdb_client,
                                                       _in_  XDB_CURSOR*    xdb_cursor,
                                                       _in_  XUSHORT        pivot_index,
                                                       _in_  int            pivot_prop_id,
                                                       _in_  XULONG         pivot_key,
                                                       _in_  XULONG_COMPARE pivot_compare,
                                                       _in_  int            prop_id,
                                                       _in_  XULONG         key,
                                                       _in_  XULONG_COMPARE compare,
                                                       _out_ XBOOL*         found,
                                                       _out_ XUSHORT*       found_item)
/*!<
  \Description: Performs a Linear search on a view (which assumed to be sorted)
                from a specified pivot index, backwards and forwards to find
                a record that equals to the pivot key and key.
  \Parameters:
      \- xdb_client :    the DB client
      \- xdb_cursor :    the cursor on the view to be searched
      \- pivot_index :   the index to start the search from
      \- pivot_prop_id : the pivot property to be used in the search
      \- pivot key :     the searched key (XULOMG)
      \- pivot_compare : the pivot comparison function
      \- prop_id :       the property to be used in the search
      \- key :           the searched key (XULOMG)
      \- compare :       the comparison function
      \- found :         XTRUE if a record was found XFALSE otherwise
      \- found_item :    the index of the found record (within the view)
  \Returns:     XSTATUS_OK if succesfull, an error value otherwise
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(CMDHIST_PivotLinearSearchXULONGXULONG)

    int     i;
    XUSHORT num_items;
    XULONG  found_property;
    int     compare_result;
    XBOOL   read_lock       = XFALSE;
    XSTATUS xstatus         = TheCmdHistInst.xstatus;

    /* If hist_client's state is not OK, exit */
    XERR_OK_GO(TheCmdHistInst.xstatus);

    *found = XFALSE;

    /* Lock the DB */
    xstatus = XDB_ReadLock(xdb_client);
    XERR_OK_GO(xstatus);
    read_lock = XTRUE;

    /* get the number of items */
    xstatus = XDB_IndexGetNumItems(xdb_cursor, &num_items);
    XERR_OK_GO(xstatus);

    if (pivot_index < num_items) /*pivot_index is defined as XUSHORT so we assume it always >=0*/
    {
        /* search current and backwards */
        for ( i = pivot_index ; (i >= 0) && (!(*found)) ; --i)
        {
            /* set the cursor on the relevant entry */
            xstatus = XDB_IndexSetItem(xdb_cursor, i);
            XERR_OK_GO(xstatus);

            /* get the pivot value */
            xstatus = XDB_GetSetProp(xdb_cursor, pivot_prop_id, 0, &found_property, 1, XFALSE);
            XERR_OK_GO(xstatus);

            compare_result = pivot_compare(found_property, pivot_key);
            if ( compare_result == COMPARE_RESULT_EQUAL )
            {
                /* get the key value */
                xstatus = XDB_GetSetProp(xdb_cursor, prop_id, 0, &found_property, 1, XFALSE);
                XERR_OK_GO(xstatus);

                compare_result = compare(found_property, key);
                if ( compare_result == COMPARE_RESULT_EQUAL )
                {
                    *found = XTRUE;
                    *found_item = i;
                }
            }
            else
            {
                /* since the view is sorted according to the pivot, if the found pivot property is not equal
                    * to the pivot key, the backo0ward linear search should be stopped*/
                break;
            }
        }
        /* if not found search forward */
        if ( !(*found))
        {
            for ( i = pivot_index + 1 ; (i < num_items) && (!(*found)) ; ++i)
            {
                /* set the cursor on the relevant entry */
                xstatus = XDB_IndexSetItem(xdb_cursor, i);
                XERR_OK_GO(xstatus);

                /* get the pivot value */
                xstatus = XDB_GetSetProp(xdb_cursor, pivot_prop_id, 0, &found_property, 1, XFALSE);
                XERR_OK_GO(xstatus);

                compare_result = pivot_compare(found_property, pivot_key);
                if ( compare_result == COMPARE_RESULT_EQUAL )
                {
                    /* get the key value */
                    xstatus = XDB_GetSetProp(xdb_cursor, prop_id, 0, &found_property, 1, XFALSE);
                    XERR_OK_GO(xstatus);

                    compare_result = compare(found_property, key);
                    if ( compare_result == COMPARE_RESULT_EQUAL )
                    {
                        *found = XTRUE;
                        *found_item = i;
                    }
                }
                else
                {
                    /* since the view is sorted according to the pivot, if the found pivot property is not equal
                        * to the pivot key, the forward linear search should be stopped*/
                    break;
                }
            }
        }
    }


XDEBUG_EXIT_POINT;
    /* Unlock the DB */
    if ( read_lock)
    {
        TheCmdHistInst.xstatus = XDB_ReadUnlock(xdb_client);
        EXIT_XERR_OK_GO(TheCmdHistInst.xstatus);
    }
    return xstatus;
}
/*---------------------------------------------------------------------------*/
/* [YS@NDS, 17/08/05] Rollback support. 

 * -- This function shall be removed out of comment when schema version increases -- */

 /* PRVFUNC XSTATUS CMDHIST_SchemaChange(XULONG version) */
/*!<
\Description: init relevant properties
\Parameters: 
\Returns: 
\*---------------------------------------------------------------------------*/
/* 
{
	XDEBUG_DEFINE_FUNC(CMDHIST_SchemaChange)
	XSTATUS xstatus = X_OK;

	return xstatus;
}
*/

#ifdef CMDHIST_CONFIG_DEBUG_ON
/*---------------------------------------------------------------------------*/
PRVFUNC void CMDHIST_PrintView(_in_ XDB_CURSOR* xdb_cursor)
/*!<
  \Description: Prints the requested view.
                NOTE - DO NOT call this function when the DB is locked,
                as it performs lock and it will cause dead-lock.
  \Parameters:
      \- xdb_cursor :  the cursor on the view to be printed
  \Returns:     XSTATUS_OK if succesfull, an error value otherwise
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(CMDHIST_PrintView)

    XTIME               xtime;
    TDATE_GREGORIAN     gregorian;
    XUSHORT             num_items;
    int                 i;
    CMDHIST_COMMAND_ID  command_id;
    CMDHIST_EXPIRATION  expiration;
    char*               title_sorted_by;
    char*               title_filtered_by;
    XBOOL               read_lock = XFALSE;
    XSTATUS             xstatus   = TheCmdHistInst.xstatus;

    /* If hist_client's state is not OK, exit */
    XERR_OK_GO(TheCmdHistInst.xstatus);

    /* Print out an appropriate title */
    if ( xdb_cursor == TheCmdHistInst.cmd_id_non_expired_cursor )
    {
        title_sorted_by = "COMMAND ID";
        title_filtered_by = "NON EXPIRED";
    }
    else if ( xdb_cursor == TheCmdHistInst.expired_cursor )
    {
        title_sorted_by = "NO SORT";
        title_filtered_by = "EXPIRED";
    }
    else  /* xdb_cursor == TheCmdHistInst.addition_cursor */
    {
        title_sorted_by = "NO SORT";
        title_filtered_by = "NO FILTER";
    }

    XDEBUG_LOW_REPORT_0(0u, "---------------------------------------------------------- \n");
    XDEBUG_LOW_REPORT_2(0u, "CMDHIST DB sorted by %s and filtered by %s \n", title_sorted_by, title_filtered_by);
    XDEBUG_LOW_REPORT_0(0u, "---------------------------------------------------------- \n");


    /* Lock the DB */
    xstatus = XDB_ReadLock(TheCmdHistInst.DBclient);
    XERR_OK_GO( xstatus );
    read_lock = XTRUE;

    /* Get the num of items in the specific view */
    xstatus = XDB_IndexGetNumItems(xdb_cursor, &num_items);
    XERR_OK_GO( xstatus );

    /* Loop on the items and print them out */
    for ( i = 0 ; i < num_items ; i++ )
    {
        xstatus = XDB_IndexSetItem(xdb_cursor, i);
        XERR_OK_GO( xstatus );
        xstatus = XDB_GetSetProp(xdb_cursor, E_CMDHIST_PROP_CMD_ID, 0, &command_id, 1, XFALSE);
        XERR_OK_GO( xstatus );
        xstatus = XDB_GetSetProp(xdb_cursor, E_CMDHIST_PROP_EXPIRATION, 0, &expiration, 1, XFALSE);
        XERR_OK_GO( xstatus );

        /* convert XTIME to gregorian for a better presentation */
        xtime.time = expiration;
        xtime.milli = 0;
        xstatus = TDATE_ToGregorian(xtime, &gregorian);
        XERR_OK_GO( xstatus );

        XDEBUG_LOW_REPORT_5(0u, "%03d\t%ld\t%02d/%02d/%04d \n", i + 1, command_id, gregorian.day, gregorian.month, gregorian.year);
    }

    XDEBUG_LOW_REPORT_0(0u, "---------------------------------------------------------- \n");

XDEBUG_EXIT_POINT;
    /* Unlock the DB */
    if ( read_lock)
    {
        xstatus = XDB_ReadUnlock(TheCmdHistInst.DBclient);
        EXIT_XERR_OK_GO( xstatus );
    }
}
#endif


