/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================


\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


#include "xdebug_ng.h"
#include "pscser_common.h"
#include "transcode_db.h"
#include "ctlg_transcode.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, CTLG)

/*****************************************************************************/
/* XDB properties types */

#define TRANSCODE_DB_PRIME_UL  (XDB_PROP_FLAGS)(XDB_PROP_ULONG | XDB_PROP_PRIMARY)
#define TRANSCODE_DB_PRIME_L   (XDB_PROP_FLAGS)(XDB_PROP_LONG  | XDB_PROP_PRIMARY)
#define TRANSCODE_DB_PRIME_US  (XDB_PROP_FLAGS)(XDB_PROP_USHORT| XDB_PROP_PRIMARY)
#define TRANSCODE_DB_PRIME_S   (XDB_PROP_FLAGS)(XDB_PROP_SHORT | XDB_PROP_PRIMARY)
#define TRANSCODE_DB_PRIME_UC  (XDB_PROP_FLAGS)(XDB_PROP_UCHAR | XDB_PROP_PRIMARY)
#define TRANSCODE_DB_PRIME_C   (XDB_PROP_FLAGS)(XDB_PROP_CHAR  | XDB_PROP_PRIMARY)
#define TRANSCODE_DB_PRIME_STR (XDB_PROP_FLAGS)(XDB_PROP_CHAR  | XDB_PROP_STRING | XDB_PROP_PRIMARY)
#define TRANSCODE_DB_PRIME_USTR (XDB_PROP_FLAGS)(XDB_PROP_UCHAR | XDB_PROP_STRING | XDB_PROP_PRIMARY)
#define TRANSCODE_DB_SEC_UL	(XDB_PROP_FLAGS)(XDB_PROP_ULONG)
#define TRANSCODE_DB_SEC_L		(XDB_PROP_FLAGS)(XDB_PROP_LONG)
#define TRANSCODE_DB_SEC_US	(XDB_PROP_FLAGS)(XDB_PROP_USHORT)
#define TRANSCODE_DB_SEC_S		(XDB_PROP_FLAGS)(XDB_PROP_SHORT)
#define TRANSCODE_DB_SEC_UC	(XDB_PROP_FLAGS)(XDB_PROP_UCHAR)
#define TRANSCODE_DB_SEC_C		(XDB_PROP_FLAGS)(XDB_PROP_CHAR)
#define TRANSCODE_DB_SEC_STR	(XDB_PROP_FLAGS)(XDB_PROP_CHAR  | XDB_PROP_STRING)
#define TRANSCODE_DB_SEC_USTR	(XDB_PROP_FLAGS)(XDB_PROP_UCHAR | XDB_PROP_STRING)


/*****************************************************************************/
/* macros for XCATALOG to XINFO property conversion */

#define TRANSCODE_DB_ILLEGAL_BOOL_BIT	0xff

#define TRANSCODE_DB_CONVERT_PROP(xcatalog_prop, xinfo_prop)	case xcatalog_prop:	*pIntProp =	xinfo_prop; break
#define TRANSCODE_DB_CONVERT_PROP_BIT(xcatalog_prop, xinfo_prop, bit)	case xcatalog_prop: *pIntProp = xinfo_prop; *pBit= (XUCHAR) bit; break

/*****************************************************************************/

/*****************************************************************************/




#define TRANSCODE_DB_CURSOR			(XDB_CURSOR *)db_cursor
#define MAX_TRANS_CURSORS MAX_TRANSCODE_INDEXES						      /*Maximum  cursors supported*/
#define	MAX_TRANS_CLIENTS 2 						      /*Maximum  clients supported*/


/*To be moved to appropriate places*/


#define XELEMS(a)			(sizeof(a)/sizeof(a[0]))
#define TRANSCODE_DB_ERR_NO_SUCH_PROG 0


#define TRANSCODE_DB_ILLEGAL_HANDLE	((TRANSCODE_DBPROGHANDLE) (-1))
#define CHECK_PROG_HANDLE(x)	if (x==TRANSCODE_DB_ILLEGAL_HANDLE) return (W_XDB_INVALID_INDEX);
#define FIX_PROG_HANDLE(x)		if (status) (*x)=TRANSCODE_DB_ILLEGAL_HANDLE;




/*semaphore for access to TRANSCODE_DB globals*/
static void	*TRANSCODE_DB_sem = NULL;

typedef enum TRANSCODE_DB_TABLES_
{
	TBL_TRANSCODE_DB = 0
} TRANSCODE_DB_TABLES;


static XDB_PROP XTV_PROJECT_TRANSCODE_DB_Props[] =
{

	{ E_TRANSCODE_PROP_INTERNAL_PROGRAM_ID,(XDB_PROP_FLAGS)(TRANSCODE_DB_PRIME_UL | XDB_PROP_SEQ), 1 },
	{ E_TRANSCODE_PROP_INTERNAL_NULLMAP,(XDB_PROP_FLAGS)(TRANSCODE_DB_PRIME_UC | XDB_PROP_NULLMAP), XTRANSCODE_NULLMAP_SIZE},
	{ E_TRANSCODE_PROP_INTERNAL_BOOL_PROPERTIES,(XDB_PROP_FLAGS)(TRANSCODE_DB_PRIME_UL), 1},
	{ E_TRANSCODE_PROP_SOURCE_REC_PROG_ID,(XDB_PROP_FLAGS)(TRANSCODE_DB_PRIME_UL), 1},
    { E_TRANSCODE_PROP_SOURCE_PROG_HANDLE, (XDB_PROP_FLAGS)(TRANSCODE_DB_PRIME_US),1},
    { E_TRANSCODE_PROP_PROFILE_ID,(XDB_PROP_FLAGS)(TRANSCODE_DB_SEC_UC), 1},
	{ E_TRANSCODE_PROP_BOOKING_CLIENT_NAME,(XDB_PROP_FLAGS)(TRANSCODE_DB_SEC_USTR),TRANSCODE_MAX_CLIENT_NAME},
    { E_TRANSCODE_PROP_BOOKING_CLIENT_ID,(XDB_PROP_FLAGS)(TRANSCODE_DB_PRIME_UL),1},
	{ E_TRANSCODE_PROP_BOOKING_STATUS,(XDB_PROP_FLAGS)(TRANSCODE_DB_PRIME_US),1},
	{ E_TRANSCODE_PROP_ERROR_REASON,(XDB_PROP_FLAGS)(TRANSCODE_DB_PRIME_UL),1},
	{ E_TRANSCODE_PROP_LAST_POSITION,(XDB_PROP_FLAGS)(TRANSCODE_DB_SEC_UL),1},
	{ E_TRANSCODE_PROP_PROGRAM_SIZE_KB,(XDB_PROP_FLAGS)(TRANSCODE_DB_PRIME_UL),1},
	{ E_TRANSCODE_PROP_LICENSE_BLOB,(XDB_PROP_FLAGS)(TRANSCODE_DB_SEC_UC),TRANSCODE_MAX_LICENSE_BLOB_LEN},
    { E_TRANSCODE_PROP_LICENSE_BLOB_LENGTH,(XDB_PROP_FLAGS)(TRANSCODE_DB_PRIME_US),1},
    { E_TRANSCODE_PROP_SUB_LICENSE_INDEX,(XDB_PROP_FLAGS)(TRANSCODE_DB_SEC_UC),TRANSCODE_MAX_SUB_LICENSE_BLOB_LEN},
    { E_TRANSCODE_PROP_SUB_LICENSE_INDEX_LENGTH,(XDB_PROP_FLAGS)(TRANSCODE_DB_PRIME_US),1},
    { E_TRANSCODE_PROP_TOTAL_TRANSFER_COUNT,(XDB_PROP_FLAGS)(TRANSCODE_DB_PRIME_UL),1},
	{ E_TRANSCODE_PROP_TRANSFERRING_CLIENTS,(XDB_PROP_FLAGS)(TRANSCODE_DB_PRIME_US),1},
	{ E_TRANSCODE_PROP_DURATION_REAL,(XDB_PROP_FLAGS)(TRANSCODE_DB_PRIME_L),1},
	{ E_TRANSCODE_PROP_BOOKING_TIME,(XDB_PROP_FLAGS)(TRANSCODE_DB_PRIME_UL),1},
	{ E_TRANSCODE_PROP_BOOKING_TYPE,(XDB_PROP_FLAGS)(TRANSCODE_DB_PRIME_UL),1},
	{ E_TRANSCODE_PROP_DISK_QUOTA_ID, (XDB_PROP_FLAGS)(TRANSCODE_DB_PRIME_UL),1},
	{ E_TARNSCODE_PROP_DISK_LABEL, (XDB_PROP_FLAGS)(TRANSCODE_DB_SEC_USTR), XCATALOG_DISK_LABEL_LEN},
	{ E_TRANSCODE_PROP_FILE_NAME, (XDB_PROP_FLAGS)(TRANSCODE_DB_PRIME_USTR), XFILE_NAME_MAX_LEN},
	{ E_TRANSCODE_PROP_UNIQUE_DISK_ID, (XDB_PROP_FLAGS)(TRANSCODE_DB_SEC_USTR), XCATALOG_DISK_ID_LEN},
	{ E_TRANSCODE_PROP_EXPIRATION_TIME, (XDB_PROP_FLAGS)(TRANSCODE_DB_PRIME_UL),1},
    { E_TRANSCODE_PROP_MSP_SESSION_CONFIG_OPTIONS, (XDB_PROP_FLAGS)(TRANSCODE_DB_PRIME_US),1},
    { E_TRANSCODE_PROP_MSP_LIST_POSITION, (XDB_PROP_FLAGS)(TRANSCODE_DB_SEC_UL),1},
    { E_TRANSCODE_PROP_MSP_SESSION_TYPE, (XDB_PROP_FLAGS)(TRANSCODE_DB_SEC_UL),1},
    { E_TRANSCODE_PROP_MSP_SESSION_SUSPEND_REASON, (XDB_PROP_FLAGS)(TRANSCODE_DB_SEC_UL),1},
    { E_TRANSCODE_PROP_MSP_SESSION_RESUME_ORDER, (XDB_PROP_FLAGS)(TRANSCODE_DB_SEC_UL),1},
    { E_TRANSCODE_PROP_MSP_SESSION_LAST_ERROR, (XDB_PROP_FLAGS)(TRANSCODE_DB_SEC_UL),1},
    { E_TRANSCODE_PROP_MSP_SESSION_STATE, (XDB_PROP_FLAGS)(TRANSCODE_DB_SEC_UC),1},
    { E_TRANSCODE_PROP_CONTENT_PARTIAL_STATUS,(XDB_PROP_FLAGS)(TRANSCODE_DB_PRIME_UL),1},
    { E_TRANSCODE_LICENSE_EXPIRATION_TIME,(XDB_PROP_FLAGS)(TRANSCODE_DB_PRIME_UL),1},
    { E_TRANSCODE_PROP_AUDIO_LANGUAGE,(XDB_PROP_FLAGS)(TRANSCODE_DB_SEC_USTR),TRANSCODE_MAX_LANG_SIZE},
    { E_TRANSCODE_PROP_AUDIO_ENCODING_TYPE,(XDB_PROP_FLAGS)(TRANSCODE_DB_SEC_UC),1},
    { E_TRANSCODE_PROP_TRANSFERRED_TO_DEVICE,(XDB_PROP_FLAGS)(TRANSCODE_DB_PRIME_USTR),32},
    { E_TRANSCODE_PROP_TRANSFORM_COMPLETION_TIME ,(XDB_PROP_FLAGS)TRANSCODE_DB_PRIME_UL,1},
    { E_TRANSCODE_PROP_MSP_SCHEDULE_REASON,(XDB_PROP_FLAGS)(TRANSCODE_DB_PRIME_UC),1},
    { E_TRANSCODE_PROP_CURRENT_TRANSFER_COUNT,(XDB_PROP_FLAGS)(TRANSCODE_DB_PRIME_US),1} ,
    { E_TRANSCODE_PROP_MSP_REORDER_STATUS,(XDB_PROP_FLAGS)(TRANSCODE_DB_PRIME_UL),1} ,
    { E_TRANSCODE_PROP_TRANSFORM_PERCENTAGE,(XDB_PROP_FLAGS)(TRANSCODE_DB_PRIME_UL),1},
    { E_TRANSCODE_PROP_SUBTITLE_LANGUAGE,(XDB_PROP_FLAGS)(TRANSCODE_DB_SEC_USTR),TRANSCODE_MAX_LANG_SIZE},
    { E_TRANSCODE_PROP_SUBTITLE_ENCODING_TYPE,(XDB_PROP_FLAGS)(TRANSCODE_DB_SEC_UC),1},
    { E_TRANSCODE_PROP_TRANSCODE_SIGNUP_ID,(XDB_PROP_FLAGS)(TRANSCODE_DB_SEC_UL), 1},
    { E_TRANSCODE_PROP_SERIES_ID,(XDB_PROP_FLAGS)(TRANSCODE_DB_SEC_UL), 1}
};

static XDB_TABLE_INIT Tbl_init[] =
{
	{
		TBL_TRANSCODE_DB,									/* XUSHORT	indx;*/
		XTV_PROJECT_TRANSCODE_DB_SCHEMA_VERSION,			/* XUSHORT	schema;*/
		"trans",											/* XSTRING	filename;*/
		XELEMS(XTV_PROJECT_TRANSCODE_DB_Props),				/* XUCHAR	num_props;*/
		XTV_PROJECT_TRANSCODE_DB_Props,						/* TBL_PROP	*Props;*/
		TRANSCODE_DB_MAX_RECORDS,			         		/* XSHORT	max_records;*/
		10,												/* XSHORT	max_cached;*/
		0,
		5,												/* XUCHAR	max_listeners;*/
		XTRUE ,         									/* XBOOL	is_use_backup;*/
		XDB_TYPE_CHILD
	}
};

/*****************************************************************************/
/* XINFO DB definition */

static XDB_INDEX_INIT Index_init[MAX_TRANSCODE_INDEXES];

static XDB_INIT Db_init	=
{
		XDB_TRANSCODE,			// XUSHORT		id;
		0,					// XULONG		version;
		Tbl_init,			// TBL_INIT		*db_inits;
		XELEMS(Tbl_init),	// XUSHORT		num_tables;
		Index_init,			// INDEX_INIT	*index_inits;
		XELEMS(Index_init),	// XUSHORT		num_indexes;
		MAX_TRANS_CURSORS,	// XUSHORT		num_cursors;
		MAX_TRANS_CLIENTS,	// XUSHORT		num_clients;
		NULL,				// TRANS_INIT	trans_init;
		3000,				// XLONG		max_lock_milli;
		3000				// XLONG		flush_milli; !!!
};

static XBOOL	IndexFreeList[MAX_TRANSCODE_INDEXES];

//PRVFUNC XSTATUS TRANSCODE_DB_AllocIndex(XUSHORT *indx);

PRVFUNC XSTATUS TRANSCODE_DB_Read_Prop_Num_Internal(TRANSCODE_DBCURSOR db_cursor,
											 	TRANSCODE_DBPROGHANDLE prog_handle,
											 	TRANSCODE_DB_INTERNAL_PROP TransDb_prop_num,
											 	 XULONG *val,
 										 	 	 XBOOL use_longs);


PRVFUNC XSTATUS TRANSCODE_DB_GetNumPropByCursor	 (TRANSCODE_DBCURSOR db_cursor,
											 TRANSCODE_DB_INTERNAL_PROP  TransDb_prop_num,
											  XUSHORT	 indx,
											  XULONG *val,
											  XBOOL  use_longs);



PRVFUNC XSTATUS TRANSCODE_DB_Write_Prop_Num_Internal(TRANSCODE_DBCURSOR db_cursor,
											  TRANSCODE_DBPROGHANDLE prog_handle,
											  TRANSCODE_DB_INTERNAL_PROP TransDb_prop_num,
											  XULONG val);
PRVFUNC XSTATUS TRANSCODE_DB_Write_Prop_Num_Internal(TRANSCODE_DBCURSOR db_cursor,
											TRANSCODE_DBPROGHANDLE prog_handle,
											TRANSCODE_DB_INTERNAL_PROP TransDb_prop_num,
											 XULONG val);
PRVFUNC XSTATUS TRANSCODE_DB_Read_Prop_Bool_Internal(TRANSCODE_DBCURSOR db_cursor,
											TRANSCODE_DBPROGHANDLE prog_handle,
											TRANSCODE_DB_INTERNAL_PROP TransDb_prop_num,
											XUCHAR bit,
											XBOOL *val);

PRVFUNC XSTATUS TRANSCODE_DB_Read_Prop_Str_Internal(TRANSCODE_DBCURSOR db_cursor,
										   TRANSCODE_DBPROGHANDLE prog_handle,
										   TRANSCODE_DB_INTERNAL_PROP TransDb_prop_num,
											XUCHAR *str);
PRVFUNC XSTATUS TRANSCODE_DB_Write_Prop_Str_Internal(TRANSCODE_DBCURSOR db_cursor,
											 TRANSCODE_DBPROGHANDLE prog_handle,
											 TRANSCODE_DB_PROP TransDb_prop_num,
											 XUCHAR *str);

PRVFUNC XSTATUS TRANSCODE_DB_Read_Prop_Data_Internal(TRANSCODE_DBCURSOR db_cursor,
											  TRANSCODE_DBPROGHANDLE prog_handle,
											  TRANSCODE_DB_INTERNAL_PROP TransDb_prop_num,
											  XDATA *val);

PRVFUNC XSTATUS TRANSCODE_DB_Get_Prop_Len_Internal(TRANSCODE_DBCURSOR	 db_cursor,
											TRANSCODE_DB_INTERNAL_PROP TransDb_prop_num,
											XUSHORT  *prop_max_len,
											XDB_PROP_FLAGS *prop_flags);

PRVFUNC XSTATUS TRANSCODE_DB_Write_Prop_Data_Internal(TRANSCODE_DBCURSOR db_cursor,
											 TRANSCODE_DBPROGHANDLE prog_handle,
		                        			 TRANSCODE_DB_INTERNAL_PROP TransDb_prop_num,
												 XDATA *val);

 PRVFUNC XSTATUS TRANSCODE_DB_Write_Prop_XI64_Internal(TRANSCODE_DBCURSOR db_cursor,
												TRANSCODE_DBPROGHANDLE prog_handle,
												TRANSCODE_DB_INTERNAL_PROP TransDb_prop_num,
												XI64*	 val);

 PRVFUNC XSTATUS TRANSCODE_DB_Read_Prop_XI64_Internal(TRANSCODE_DBCURSOR db_cursor,
											   TRANSCODE_DBPROGHANDLE prog_handle,
											   TRANSCODE_DB_INTERNAL_PROP TransDb_prop_num,
											   XI64 *val);

 PRVFUNC XSTATUS TRANSCODE_DB_GetStringPropByCursor(TRANSCODE_DBCURSOR	 db_cursor,
										  TRANSCODE_DB_INTERNAL_PROP	 TransDb_prop_num,
										  XUCHAR		 *str);
 PRVFUNC XSTATUS TRANSCODE_DB_Write_Prop_Bool_Internal(TRANSCODE_DBCURSOR db_cursor,
												TRANSCODE_DBPROGHANDLE prog_handle,
												TRANSCODE_DB_INTERNAL_PROP TransDb_prop_num,
												XUCHAR bit,
												XBOOL val);
 PRVFUNC XSTATUS TRANSCODE_DB_GetNumPropByCursor 	 (TRANSCODE_DBCURSOR db_cursor,
												 TRANSCODE_DB_INTERNAL_PROP  TransDb_prop_num,
												  XUSHORT	 indx,
												  XULONG *val,
												  XBOOL  use_longs);



 PRVFUNC XSTATUS TRANSCODE_DB_Write_Prop_Num_Internal(TRANSCODE_DBCURSOR db_cursor,
												  TRANSCODE_DBPROGHANDLE prog_handle,
												  TRANSCODE_DB_INTERNAL_PROP TransDb_prop_num,
												  XULONG val);
 PRVFUNC XSTATUS TRANSCODE_DB_Write_Prop_Num_Internal(TRANSCODE_DBCURSOR db_cursor,
												TRANSCODE_DBPROGHANDLE prog_handle,
												TRANSCODE_DB_INTERNAL_PROP TransDb_prop_num,
												 XULONG val);
 PRVFUNC XSTATUS TRANSCODE_DB_Read_Prop_Bool_Internal(TRANSCODE_DBCURSOR db_cursor,
												TRANSCODE_DBPROGHANDLE prog_handle,
												TRANSCODE_DB_INTERNAL_PROP TransDb_prop_num,
												XUCHAR bit,
												XBOOL *val);

 PRVFUNC XSTATUS TRANSCODE_DB_Read_Prop_Str_Internal(TRANSCODE_DBCURSOR db_cursor,
											   TRANSCODE_DBPROGHANDLE prog_handle,
											   TRANSCODE_DB_INTERNAL_PROP TransDb_prop_num,
												XUCHAR *str);
 PRVFUNC XSTATUS TRANSCODE_DB_Write_Prop_Str_Internal(TRANSCODE_DBCURSOR db_cursor,
												 TRANSCODE_DBPROGHANDLE prog_handle,
												 TRANSCODE_DB_PROP TransDb_prop_num,
												 XUCHAR *str);

 PRVFUNC XSTATUS TRANSCODE_DB_Read_Prop_Data_Internal(TRANSCODE_DBCURSOR db_cursor,
												  TRANSCODE_DBPROGHANDLE prog_handle,
												  TRANSCODE_DB_INTERNAL_PROP TransDb_prop_num,
												  XDATA *val);

 PRVFUNC XSTATUS TRANSCODE_DB_Get_Prop_Len_Internal(TRANSCODE_DBCURSOR	 db_cursor,
												TRANSCODE_DB_INTERNAL_PROP TransDb_prop_num,
												XUSHORT  *prop_max_len,
												XDB_PROP_FLAGS *prop_flags);

 PRVFUNC XSTATUS TRANSCODE_DB_Write_Prop_Data_Internal(TRANSCODE_DBCURSOR db_cursor,
												 TRANSCODE_DBPROGHANDLE prog_handle,
												 TRANSCODE_DB_INTERNAL_PROP TransDb_prop_num,
												 XDATA *val);

 PRVFUNC XSTATUS TRANSCODE_DB_Write_Prop_XI64_Internal(TRANSCODE_DBCURSOR db_cursor,
												TRANSCODE_DBPROGHANDLE prog_handle,
												TRANSCODE_DB_INTERNAL_PROP TransDb_prop_num,
												XI64*	 val);

 PRVFUNC XSTATUS TRANSCODE_DB_Read_Prop_XI64_Internal(TRANSCODE_DBCURSOR db_cursor,
											   TRANSCODE_DBPROGHANDLE prog_handle,
											   TRANSCODE_DB_INTERNAL_PROP TransDb_prop_num,
											   XI64 *val);

 PRVFUNC XSTATUS TRANSCODE_DB_GetStringPropByCursor(TRANSCODE_DBCURSOR	 db_cursor,
										  TRANSCODE_DB_INTERNAL_PROP	 TransDb_prop_num,
										  XUCHAR		 *str);
 PRVFUNC XSTATUS TRANSCODE_DB_Write_Prop_Bool_Internal(TRANSCODE_DBCURSOR db_cursor,
												TRANSCODE_DBPROGHANDLE prog_handle,
												TRANSCODE_DB_INTERNAL_PROP TransDb_prop_num,
												XUCHAR bit,
												XBOOL val);

PRVFUNC XSTATUS TRANSCODE_DB_GetDataPropByCursor(TRANSCODE_DBCURSOR	db_cursor,
										TRANSCODE_DB_INTERNAL_PROP		TransDb_prop_num,
										XUSHORT		indx,
										void		*data,
										XUSHORT		len);
PRVFUNC XSTATUS TRANSCODE_DB_Is_Initialized_Internal(TRANSCODE_DBCURSOR db_cursor,
											   TRANSCODE_DBPROGHANDLE prog_handle,
											  TRANSCODE_DB_INTERNAL_PROP		TransDb_prop_num,
											  XBOOL *what);

// PRVFUNC XSTATUS TRANSCODE_DB_FreeIndex(XUSHORT indx);

 /*****************************************************************************\
   \Functions bodies
 \*****************************************************************************/


 /*===========================================================================*/
 PUBFUNC XSTATUS TRANSCODE_DB_Init(void)
 {
	 XDEBUG_DEFINE_FUNC(TRANSCODE_DB_Init)
	 XUSHORT		 i;
	 XSTATUS		 status = X_OK;

	 if (!TRANSCODE_DB_sem)
	 {


	 X_NDS_OS_CreateSemaphore(&(TRANSCODE_DB_sem), 1);

	 }

		 X_NDS_OS_RequestSemaphore (TRANSCODE_DB_sem);

		 for (i=0; i<MAX_TRANSCODE_INDEXES; i++)
			 {
			 memset(Index_init+i,0,sizeof(XDB_INDEX_INIT));
			 Index_init[i].filter = NULL;
			 Index_init[i].flags = INDEX_MANUAL;
			 Index_init[i].id = i;
			 Index_init[i].max_clients = 1;
			 Index_init[i].table_id = TBL_TRANSCODE_DB;

             Index_init[i].linked_db_id =XDB_NO_LINK;

			 IndexFreeList[i]=XTRUE;
		 }

		 if(status == X_OK)
			 status = XDB_DBInit(&Db_init);

		 X_NDS_OS_ReleaseSemaphore (TRANSCODE_DB_sem);


	 return (status);
 }

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_Term(void)
{
    XDEBUG_DEFINE_FUNC(TRANSCODE_DB_Term)

	XSTATUS			status = X_OK;

	if (!status)
		status = XDB_DBTerm(Db_init.id);

	return (status);
}

#if 0

PRVFUNC XSTATUS TRANSCODE_DB_AllocIndex(XUSHORT *indx)

{
    XDEBUG_DEFINE_FUNC(TRANSCODE_DB_AllocIndex)

	XSTATUS	status = X_OK;

	X_NDS_OS_RequestSemaphore (TRANSCODE_DB_sem);

	for (*indx=0; (*indx < MAX_TRANSCODE_INDEXES) && !(IndexFreeList[*indx]); (*indx)++)
		;

	if (*indx >= MAX_TRANSCODE_INDEXES) {
		status = X_ERROR;
	} else {
		IndexFreeList[*indx] = XFALSE;
	}

	X_NDS_OS_ReleaseSemaphore (TRANSCODE_DB_sem);

	return (status);
}


#endif

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_ClientAdd(TRANSCODE_DBCLIENT *client)
{
    XDEBUG_DEFINE_FUNC(TRANSCODE_DB_ClientAdd)

	return (XDB_ClientAdd(XDB_TRANSCODE,(XDB_CLIENT **)client, XTRUE));
}

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_ClientRemove(TRANSCODE_DBCLIENT client)
{
    XDEBUG_DEFINE_FUNC(TRANSCODE_DB_ClientRemove)

	return (XDB_ClientRemove(client));
}


/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_CursorAdd(TRANSCODE_DBCLIENT client, TRANSCODE_DBCURSOR *cursor)
{
    XDEBUG_DEFINE_FUNC(TRANSCODE_DB_CursorAdd)

	XSTATUS	status;

	status= XDB_CursorAdd(client, (XDB_CURSOR **)cursor);

	if (!status)
		status = XDB_CursorSetTable ( *cursor, TBL_TRANSCODE_DB );

	return (status);
}
/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_CursorRemove(TRANSCODE_DBCURSOR cursor)
{
    XDEBUG_DEFINE_FUNC(TRANSCODE_DB_CursorRemove)

	return (XDB_CursorRemove(cursor));
}

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_CursorGetClient(TRANSCODE_DBCURSOR cursor,
									  TRANSCODE_DBCLIENT *client)
{
    XDEBUG_DEFINE_FUNC(TRANSCODE_DB_CursorGetClient)

	return (XDB_CursorGetClient(cursor, (XDB_CLIENT **)client));
}

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_SetIndex(TRANSCODE_DBCURSOR cursor, XUSHORT index_id)
{
    XDEBUG_DEFINE_FUNC(TRANSCODE_DB_SetIndex)

	return (XDB_CursorSetIndex (cursor, index_id));
}

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_GetIndex(TRANSCODE_DBCURSOR cursor, XUSHORT *index_id)
{
    XDEBUG_DEFINE_FUNC(TRANSCODE_DB_GetIndex)

	return (XDB_CursorGetIndex (cursor, index_id));
}

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_Lock(
	TRANSCODE_DBCLIENT	client
)

{

    XDEBUG_DEFINE_FUNC(TRANSCODE_DB_Lock)

	XSTATUS		status;
	status = XDB_WriteLock (client);
	return (status);
}

/*===========================================================================*/


PUBFUNC XSTATUS TRANSCODE_DB_Unlock(
	TRANSCODE_DBCLIENT	client
)
{
    XDEBUG_DEFINE_FUNC(TRANSCODE_DB_Unlock)

	XSTATUS		status;
	status = XDB_WriteUnlock (client);
	return (status);
}


/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_New_Program(TRANSCODE_DBCURSOR db_cursor,
								  TRANSCODE_DBPROGHANDLE *prog_handle)
{
    XDEBUG_DEFINE_FUNC(TRANSCODE_DB_New_Program)

	XSTATUS status;
	XUSHORT rec_handle;

	/* create new record */

	status = XDB_AllocRec( TRANSCODE_DB_CURSOR );

	if (!status)
		status = XDB_CursorGetRecord(TRANSCODE_DB_CURSOR, &rec_handle);

	if (!status)
		*prog_handle = rec_handle;


    XDEBUG_LOW_REPORT_2(0u," TRANSCODE_DB_New_Program proghandle %d, rechandle%d ",*prog_handle , rec_handle);

	FIX_PROG_HANDLE(prog_handle);

	return (status);
}
/*===========================================================================*/
XSTATUS TRANSCODE_DB_Get_Num_Items(TRANSCODE_DBCURSOR db_cursor,
							XULONG *num)
{
    XDEBUG_DEFINE_FUNC(TRANSCODE_DB_Get_Num_Items)

	XSTATUS				status;
	XUSHORT				num_items;

	status = XDB_IndexGetNumItems( TRANSCODE_DB_CURSOR, &num_items );
	*num = num_items;

	return (status);

}

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_Get_Item(TRANSCODE_DBCURSOR db_cursor,
							   TRANSCODE_DBPROGHANDLE *prog_handle,
							   XULONG num)
{
    XDEBUG_DEFINE_FUNC(TRANSCODE_DB_Get_Item)

	XSTATUS status;
	XUSHORT rec_handle;

	status = XDB_IndexSetItem(TRANSCODE_DB_CURSOR, (XUSHORT)num);

	if (!status)
		status = XDB_CursorGetRecord(TRANSCODE_DB_CURSOR, &rec_handle);

	if (!status)
		*prog_handle = rec_handle;

	FIX_PROG_HANDLE(prog_handle);

	return (status);
}



PUBFUNC XSTATUS TRANSCODE_DB_Delete(TRANSCODE_DBCURSOR db_cursor,TRANSCODE_DBPROGHANDLE prog_handle)
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_DB_Delete)
	XSTATUS stat = X_OK;
	stat = XDB_CursorSetRecord(db_cursor,prog_handle);
	if(stat == X_OK)
		stat= XDB_FreeRec(db_cursor);

	return (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_Clever_Refresh(TRANSCODE_DBCURSOR db_cursor,
									 TRANSCODE_DBPROGHANDLE prog_handle)
{
    XDEBUG_DEFINE_FUNC(TRANSCODE_DB_Clever_Refresh)

	XSTATUS status = X_OK;

	CHECK_PROG_HANDLE(prog_handle);

	status = XDB_CursorSetRecord(TRANSCODE_DB_CURSOR, prog_handle);

	if(status == X_OK)
		status = _XDB_IndexRepositionAll(TRANSCODE_DB_CURSOR);

	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_Is_Initialized(TRANSCODE_DBCURSOR db_cursor,
									 TRANSCODE_DBPROGHANDLE prog_handle,
									 TRANSCODE_PROP Transcode_prop_num,
									 XBOOL *what)
{
    XDEBUG_DEFINE_FUNC(TRANSCODE_DB_Is_Initialized)

	XSTATUS status;
	TRANSCODE_DB_INTERNAL_PROP		internal_prop_num;
	XUCHAR			bit = TRANSCODE_DB_ILLEGAL_BOOL_BIT;

	status=TRANSCODE_ConvertProperty(Transcode_prop_num,&internal_prop_num,&bit);
	if(status == X_OK)
	{
		status=TRANSCODE_DB_Is_Initialized_Internal(db_cursor, prog_handle,
			internal_prop_num, what);
	}
	return (status);
}



/*Get and set functions*/
PUBFUNC XSTATUS TRANSCODE_ConvertProperty(TRANSCODE_PROP catProp,
									  TRANSCODE_DB_PROP* pIntProp,
									  XUCHAR* pBit)
/*!<
  \Description: convert XCATALOG property number to TRANSCODE_DB property number
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_ConvertProperty)
	*pBit=(XUCHAR)(TRANSCODE_DB_ILLEGAL_BOOL_BIT);
	switch(catProp)
	{
		TRANSCODE_DB_CONVERT_PROP(E_XCATALOG_PROP_PROGRAM_ID,E_TRANSCODE_PROP_INTERNAL_PROGRAM_ID);
		TRANSCODE_DB_CONVERT_PROP(E_XCATALOG_PROP_DURATION_REAL,E_TRANSCODE_PROP_DURATION_REAL);
		TRANSCODE_DB_CONVERT_PROP(E_XCATALOG_PROP_BOOKING_CLIENT_ID,E_TRANSCODE_PROP_BOOKING_CLIENT_ID);
        TRANSCODE_DB_CONVERT_PROP(E_XCATALOG_PROP_TRANSCODE_ERROR_REASON,E_TRANSCODE_PROP_ERROR_REASON);
		TRANSCODE_DB_CONVERT_PROP(E_XCATALOG_PROP_PROGRAM_SIZE_KB,E_TRANSCODE_PROP_PROGRAM_SIZE_KB);
		TRANSCODE_DB_CONVERT_PROP(E_XCATALOG_PROP_DISK_QUOTA_ID,E_TRANSCODE_PROP_DISK_QUOTA_ID);
		TRANSCODE_DB_CONVERT_PROP_BIT(E_XCATALOG_PROP_PLAYING,E_TRANSCODE_PROP_INTERNAL_BOOL_PROPERTIES,BIT_PROP_IS_PLAYING);
		TRANSCODE_DB_CONVERT_PROP(E_XCATALOG_PROP_LAST_POSITION,E_TRANSCODE_PROP_LAST_POSITION);
		TRANSCODE_DB_CONVERT_PROP(E_XCATALOG_PROP_EXPIRATION_TIME,E_TRANSCODE_PROP_EXPIRATION_TIME);
		TRANSCODE_DB_CONVERT_PROP(E_XCATALOG_PROP_BOOKING_TYPE,E_TRANSCODE_PROP_BOOKING_TYPE);
		TRANSCODE_DB_CONVERT_PROP_BIT(E_XCATALOG_PROP_IS_DELETED,E_TRANSCODE_PROP_INTERNAL_BOOL_PROPERTIES,BIT_PROP_IS_DELETED);
		TRANSCODE_DB_CONVERT_PROP(E_XCATALOG_PROP_BOOKING_TIME,E_TRANSCODE_PROP_BOOKING_TIME);
		TRANSCODE_DB_CONVERT_PROP(E_XCATALOG_PROP_DISK_LABEL,E_TARNSCODE_PROP_DISK_LABEL);
		TRANSCODE_DB_CONVERT_PROP(E_XCATALOG_PROP_FILE_NAME,E_TRANSCODE_PROP_FILE_NAME);
		TRANSCODE_DB_CONVERT_PROP(E_XCATALOG_PROP_UNIQUE_DISK_ID,E_TRANSCODE_PROP_UNIQUE_DISK_ID);
		TRANSCODE_DB_CONVERT_PROP_BIT(E_XCATALOG_PROP_IS_TO_BE_REMOVED,E_TRANSCODE_PROP_INTERNAL_BOOL_PROPERTIES,BIT_PROP_IS_TO_BE_REMOVED);


		TRANSCODE_DB_CONVERT_PROP(E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS,E_TRANSCODE_PROP_MSP_SESSION_CONFIG_OPTIONS);
		TRANSCODE_DB_CONVERT_PROP(E_XCATALOG_PROP_MSP_LIST_POSITION,E_TRANSCODE_PROP_MSP_LIST_POSITION);
        TRANSCODE_DB_CONVERT_PROP(E_XCATALOG_PROP_MSP_SESSION_TYPE,E_TRANSCODE_PROP_MSP_SESSION_TYPE);
		TRANSCODE_DB_CONVERT_PROP(E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER,E_TRANSCODE_PROP_MSP_SESSION_RESUME_ORDER);
        TRANSCODE_DB_CONVERT_PROP(E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR,E_TRANSCODE_PROP_MSP_SESSION_LAST_ERROR);
		TRANSCODE_DB_CONVERT_PROP(E_XCATALOG_PROP_MSP_SESSION_STATE,E_TRANSCODE_PROP_MSP_SESSION_STATE);


        TRANSCODE_DB_CONVERT_PROP_BIT(E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_RESUMED,E_TRANSCODE_PROP_INTERNAL_BOOL_PROPERTIES,BIT_PROP_IS_SESSION_TO_BE_RESUMED);

            TRANSCODE_DB_CONVERT_PROP_BIT(E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED,E_TRANSCODE_PROP_INTERNAL_BOOL_PROPERTIES,BIT_PROP_IS_MSP_SESSION_TO_BE_STARTED);

        TRANSCODE_DB_CONVERT_PROP(E_XCATALOG_PROP_SOURCE_PROG_ID,E_TRANSCODE_PROP_SOURCE_REC_PROG_ID);
		TRANSCODE_DB_CONVERT_PROP(E_XCATALOG_PROP_TRANSCODE_PROFILE_ID,E_TRANSCODE_PROP_PROFILE_ID);


        TRANSCODE_DB_CONVERT_PROP_BIT(E_XCATALOG_PROP_STRATEGY_TRANSCODE,E_TRANSCODE_PROP_INTERNAL_BOOL_PROPERTIES,BIT_PROP_STRATEGY_TRANSCODE);
		TRANSCODE_DB_CONVERT_PROP(E_XCATALOG_PROP_BOOKING_CLIENT_NAME,E_TRANSCODE_PROP_BOOKING_CLIENT_NAME);
		TRANSCODE_DB_CONVERT_PROP(E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS,E_TRANSCODE_PROP_BOOKING_STATUS);
		TRANSCODE_DB_CONVERT_PROP(E_XCATALOG_PROP_LICENSE_BLOB,E_TRANSCODE_PROP_LICENSE_BLOB);
		TRANSCODE_DB_CONVERT_PROP(E_XCATALOG_PROP_LICENSE_BLOB_LENGTH,E_TRANSCODE_PROP_LICENSE_BLOB_LENGTH);
		TRANSCODE_DB_CONVERT_PROP(E_XCATALOG_PROP_SUB_LICENSE_BLOB,E_TRANSCODE_PROP_SUB_LICENSE_INDEX);
		TRANSCODE_DB_CONVERT_PROP(E_XCATALOG_PROP_SUB_LICENSE_BLOB_LENGTH,E_TRANSCODE_PROP_SUB_LICENSE_INDEX_LENGTH);
		TRANSCODE_DB_CONVERT_PROP_BIT(E_XCATALOG_PROP_IS_QUOTA_RESERVED,E_TRANSCODE_PROP_INTERNAL_BOOL_PROPERTIES,BIT_PROP_IS_QUOTA_RESERVED);
		TRANSCODE_DB_CONVERT_PROP_BIT(E_XCATALOG_PROP_IS_FAILED,E_TRANSCODE_PROP_INTERNAL_BOOL_PROPERTIES,BIT_PROP_IS_FAILED);
		TRANSCODE_DB_CONVERT_PROP(E_XCATALOG_PROP_SOURCE_PROG_HANDLE,E_TRANSCODE_PROP_SOURCE_PROG_HANDLE);

		TRANSCODE_DB_CONVERT_PROP(E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON,E_TRANSCODE_PROP_MSP_SESSION_SUSPEND_REASON);

		TRANSCODE_DB_CONVERT_PROP(E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS,E_TRANSCODE_PROP_CONTENT_PARTIAL_STATUS);
		TRANSCODE_DB_CONVERT_PROP(E_XCATALOG_LICENSE_EXPIRATION_TIME,E_TRANSCODE_LICENSE_EXPIRATION_TIME);
		TRANSCODE_DB_CONVERT_PROP_BIT(E_XCATALOG_PROP_IS_BEING_TRANSFERRED ,E_TRANSCODE_PROP_INTERNAL_BOOL_PROPERTIES,BIT_PROP_IS_BEING_TRANSFERRED);
             TRANSCODE_DB_CONVERT_PROP(E_XCATALOG_PROP_TOTAL_TRANSFER_COUNT,E_TRANSCODE_PROP_TOTAL_TRANSFER_COUNT);
     	TRANSCODE_DB_CONVERT_PROP(E_XCATALOG_PROP_CURRENT_TRANSFER_COUNT,E_TRANSCODE_PROP_CURRENT_TRANSFER_COUNT);

        TRANSCODE_DB_CONVERT_PROP(E_XCATALOG_PROP_TRANSCODE_AUDIO_ENCODING_TYPE ,E_TRANSCODE_PROP_AUDIO_ENCODING_TYPE);
        TRANSCODE_DB_CONVERT_PROP(E_XCATALOG_PROP_TRANSCODE_AUDIO_LANGUAGE , E_TRANSCODE_PROP_AUDIO_LANGUAGE);
        TRANSCODE_DB_CONVERT_PROP(E_XCATALOG_PROP_TRANSFERRED_TO_DEVICE , E_TRANSCODE_PROP_TRANSFERRED_TO_DEVICE);
        TRANSCODE_DB_CONVERT_PROP(E_XCATALOG_PROP_TRANSFORM_COMPLETION_TIME ,E_TRANSCODE_PROP_TRANSFORM_COMPLETION_TIME);
        TRANSCODE_DB_CONVERT_PROP(E_XCATALOG_PROP_MSP_SCHEDULE_REASON,E_TRANSCODE_PROP_MSP_SCHEDULE_REASON);
        TRANSCODE_DB_CONVERT_PROP(E_XCATALOG_PROP_MSP_REORDER_STATUS,E_TRANSCODE_PROP_MSP_REORDER_STATUS);

        TRANSCODE_DB_CONVERT_PROP(E_XCATALOG_PROP_TRANSFORM_PERCENTAGE,E_TRANSCODE_PROP_TRANSFORM_PERCENTAGE);
        TRANSCODE_DB_CONVERT_PROP(E_XCATALOG_PROP_TRANSCODE_SUBTITLE_ENCODING_TYPE, E_TRANSCODE_PROP_SUBTITLE_ENCODING_TYPE);
        TRANSCODE_DB_CONVERT_PROP(E_XCATALOG_PROP_TRANSCODE_SUBTITLE_LANGUAGE, E_TRANSCODE_PROP_SUBTITLE_LANGUAGE);
        TRANSCODE_DB_CONVERT_PROP(E_XCATALOG_PROP_TRANSCODE_SIGNUP_ID, E_TRANSCODE_PROP_TRANSCODE_SIGNUP_ID);
        TRANSCODE_DB_CONVERT_PROP(E_XCATALOG_PROP_TRANSCODE_SERIES_ID, E_TRANSCODE_PROP_SERIES_ID);
        TRANSCODE_DB_CONVERT_PROP_BIT(E_XCATALOG_PROP_TRANSCODE_IS_LINKED_TO_SERIES ,E_TRANSCODE_PROP_INTERNAL_BOOL_PROPERTIES,BIT_PROP_IS_LINKED_TO_SERIES);
        TRANSCODE_DB_CONVERT_PROP_BIT(E_XCATALOG_PROP_TRANSCODE_RB_EVENT_TRANSCODE,E_TRANSCODE_PROP_INTERNAL_BOOL_PROPERTIES,BIT_PROP_IS_RB_EVENT_TRANSCODE);

		default:
		XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG,
					"convert of undefined XTRANSCODE property, number = %d",catProp);
		XDEBUG_ASSERT_ZERO("convert of undefined XTRANSCODE property");
		XDEBUG_LOW_REPORT_1(0u,"returning error TRANSCODE_ConvertProperty %d",X_ERROR);
		return X_ERROR;
	}
	/*Write your conversion code here*/
	return X_OK;
}

PUBFUNC XSTATUS TRANSCODE_DB_Read_Prop_Num(TRANSCODE_DBCURSOR cursor,
									TRANSCODE_DBPROGHANDLE prog_handle,
									TRANSCODE_PROP Transcode_prop_num,
									XULONG *val)
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_DB_Read_Prop_Num)

	XSTATUS			status;
	TRANSCODE_DB_INTERNAL_PROP	TransDb_prop_num=0;
	XUCHAR		bit = TRANSCODE_DB_ILLEGAL_BOOL_BIT;

	status=TRANSCODE_ConvertProperty(Transcode_prop_num,&TransDb_prop_num,&bit);

	if(status == X_OK)
		status = TRANSCODE_DB_Read_Prop_Num_Internal(cursor,prog_handle,TransDb_prop_num,val,XFALSE);
	return status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TRANSCODE_DB_Read_Prop_Num_Internal(TRANSCODE_DBCURSOR db_cursor,
											 TRANSCODE_DBPROGHANDLE prog_handle,
											 TRANSCODE_DB_INTERNAL_PROP TransDb_prop_num,
											 XULONG *val,
 										   XBOOL use_longs)
{
    XDEBUG_DEFINE_FUNC(TRANSCODE_DB_Read_Prop_Num_Internal)

	XSTATUS			status;
	XBOOL			is_alloc;

	CHECK_PROG_HANDLE(prog_handle);

	status = XDB_CursorSetRecord(TRANSCODE_DB_CURSOR, prog_handle);

	if (!status)
	{
		status = XDB_IsAlloc(TRANSCODE_DB_CURSOR, &is_alloc);
	}

	if ((status == X_OK) && (is_alloc))
	{

		status =  TRANSCODE_DB_GetNumPropByCursor(db_cursor,TransDb_prop_num,0,val,use_longs);

	}
	else
	{
		status = TRANSCODE_DB_ERR_NO_SUCH_PROG;
	}

	return (status);
}

PRVFUNC XSTATUS TRANSCODE_DB_GetNumPropByCursor(TRANSCODE_DBCURSOR	db_cursor,
									  TRANSCODE_DB_INTERNAL_PROP	TransDb_prop_num,
									  XUSHORT		indx,
									  XULONG		*val,
									  XBOOL			use_longs)
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_DB_GetNumPropByCursor)

	XSTATUS			status;
	XSTATUS			stat = X_OK;
	XDB_PROP_FLAGS	prop_flags = (XDB_PROP_FLAGS)0;
	XUSHORT			prop_size = 0;

	status = _XDB_GetSetNumProp(TRANSCODE_DB_CURSOR, TransDb_prop_num, indx, val, XFALSE);


	if(status == XSTATUS_NOT_INITIALIZED)
	{
	    if (stat == X_OK)
		{
			stat = XDB_GetPropInfo(TRANSCODE_DB_CURSOR, TransDb_prop_num, &prop_size, &prop_flags);
		}

		XDEBUG_ASSERT(stat == X_OK);

		if (stat == X_OK)
		{
			if ((XDB_PROP_FLAGS_BASE_TYPE(prop_flags) == XDB_PROP_CHAR)||
					(XDB_PROP_FLAGS_BASE_TYPE(prop_flags) == XDB_PROP_UCHAR))
			{
				*((XUCHAR*)val) = (XUCHAR)0;
			}
			if ((XDB_PROP_FLAGS_BASE_TYPE(prop_flags) == XDB_PROP_SHORT)||
					(XDB_PROP_FLAGS_BASE_TYPE(prop_flags) == XDB_PROP_USHORT))
			{
				*((XUSHORT*)val) = (XUSHORT)0;
			}
			if ((XDB_PROP_FLAGS_BASE_TYPE(prop_flags) == XDB_PROP_LONG)||
					(XDB_PROP_FLAGS_BASE_TYPE(prop_flags) == XDB_PROP_ULONG))
			{
				*val = 0;
			}

			XDEBUG_HIGH_REPORT_1(0u,"property = %d not initialized", TransDb_prop_num);
			status = X_OK;

		}
	}
	return (status);

}

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_Write_Prop_Num(TRANSCODE_DBCURSOR db_cursor,
									 TRANSCODE_DBPROGHANDLE prog_handle,
									 TRANSCODE_PROP Transcode_prop_num,
									 XULONG val)
{
    XDEBUG_DEFINE_FUNC(TRANSCODE_DBWrite_Prop_Num)

	XSTATUS		status;
	TRANSCODE_DB_INTERNAL_PROP	TransDb_prop_num;
	XUCHAR		bit = TRANSCODE_DB_ILLEGAL_BOOL_BIT;

	status=TRANSCODE_ConvertProperty(Transcode_prop_num,&TransDb_prop_num,&bit);

	if (status == X_OK)
	{
		status = TRANSCODE_DB_Write_Prop_Num_Internal(db_cursor, prog_handle,
			TransDb_prop_num,	val);
	}

	return (status);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TRANSCODE_DB_Write_Prop_Num_Internal(TRANSCODE_DBCURSOR db_cursor,
											  TRANSCODE_DBPROGHANDLE prog_handle,
											  TRANSCODE_DB_INTERNAL_PROP TransDb_prop_num,
											  XULONG val)
/*!<
  \Description: This function writes the number property
  \Parameters:
      \- db_cursor :
      \- prog_handle :
      \- TransDb_prop_num :
      \- val :
  \Returns:		X_OK if successful,
				failure status if not
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(TRANSCODE_DB__Write_Prop_Num_Internal)

	XSTATUS		status;
	XBOOL		is_alloc;

	CHECK_PROG_HANDLE(prog_handle);

	status = XDB_CursorSetRecord(TRANSCODE_DB_CURSOR, prog_handle);

	if (!status)
	{
		status = XDB_IsAlloc(TRANSCODE_DB_CURSOR, &is_alloc);

	}

	if (status == X_OK && is_alloc)
	{
		status = XDB_GetSetNumProp(TRANSCODE_DB_CURSOR, TransDb_prop_num, 0, &val, XTRUE);

	}
	else
	{
		status = TRANSCODE_DB_ERR_NO_SUCH_PROG;
	}

	return (status);
}


/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_Read_Prop_Bool(TRANSCODE_DBCURSOR db_cursor,
									 TRANSCODE_DBPROGHANDLE prog_handle,
									TRANSCODE_PROP	Transcode_prop_num,
									 XBOOL *val)
{
    XDEBUG_DEFINE_FUNC(TRANSCODE_DB_Read_Prop_Bool)
	XSTATUS	status;
	TRANSCODE_DB_INTERNAL_PROP	TransDb_prop_num=0;

	XUCHAR	bit=TRANSCODE_DB_ILLEGAL_BOOL_BIT;

	status = TRANSCODE_ConvertProperty(Transcode_prop_num,&TransDb_prop_num,&bit);

	if(status == X_OK)
	{
		status = TRANSCODE_DB_Read_Prop_Bool_Internal(db_cursor, prog_handle,
			TransDb_prop_num,bit,val);
	}

	return (status);
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TRANSCODE_DB_Read_Prop_Bool_Internal(TRANSCODE_DBCURSOR db_cursor,
											  TRANSCODE_DBPROGHANDLE prog_handle,
											  TRANSCODE_DB_INTERNAL_PROP TransDb_prop_num,
											  XUCHAR bit,
											  XBOOL *val)
/*!<
  \Description: reads boolean property from DB
  \Parameters:
      \- db_cursor :
      \- prog_handle :
      \- TransDb_prop_num :
      \- bit :
      \- val :
  \Returns:		X_OK if successful,
				failure status if not
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(TRANSCODE_DB_Read_Prop_Bool_Internal)
	XSTATUS	status = X_OK;
	XBOOL	is_alloc=XFALSE;
	XULONG	bits=0;

	CHECK_PROG_HANDLE(prog_handle);

	XDEBUG_ASSERT( bit != TRANSCODE_DB_ILLEGAL_BOOL_BIT && bit < (sizeof(XULONG)*8) );


	status = XDB_CursorSetRecord(TRANSCODE_DB_CURSOR, prog_handle);

	if (status == X_OK)
	{
		status = XDB_IsAlloc(TRANSCODE_DB_CURSOR, &is_alloc);
	}

	if( status == X_OK &&is_alloc)
	{
		status = TRANSCODE_DB_GetNumPropByCursor(TRANSCODE_DB_CURSOR, TransDb_prop_num,
			0, (XULONG*)(&bits), XTRUE);
	}
	else
	{
		status = TRANSCODE_DB_ERR_NO_SUCH_PROG;
	}

	if (status == X_OK)
	{
		*val= (XBOOL)X_IS_BIT_SET(bits,bit);
	}


	if (status == XSTATUS_NOT_INITIALIZED)
	{

		*val = XFALSE;

		XDEBUG_HIGH_REPORT_1(0u,"property = %d not initialized", TransDb_prop_num);
		status = X_OK;
	}
	return (status);
}


/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_Write_Prop_Bool(TRANSCODE_DBCURSOR db_cursor,
							  TRANSCODE_DBPROGHANDLE prog_handle,
							  TRANSCODE_PROP Transcode_prop_num,
							  XBOOL	val)
{
    XDEBUG_DEFINE_FUNC(TRANSCODE_DB_Write_Prop_Bool)

	XSTATUS status;
	TRANSCODE_DB_INTERNAL_PROP TransDb_prop_num = 0xffffffff;
	XUCHAR bit=TRANSCODE_DB_ILLEGAL_BOOL_BIT;

	status = TRANSCODE_ConvertProperty(Transcode_prop_num,&TransDb_prop_num,&bit);

	if(status == X_OK)
	{
		status = TRANSCODE_DB_Write_Prop_Bool_Internal(db_cursor, prog_handle,
			TransDb_prop_num, bit, val);
	}


	return (status);
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TRANSCODE_DB_Write_Prop_Bool_Internal(TRANSCODE_DBCURSOR db_cursor,
											   TRANSCODE_DBPROGHANDLE prog_handle,
											   TRANSCODE_DB_INTERNAL_PROP TransDb_prop_num,
											   XUCHAR bit,
											   XBOOL val)
/*!<
  \Description: writes boolean property to DB
  \Parameters:
      \- db_cursor :
      \- prog_handle :
      \- TransDb_prop_num :
      \- bit :
      \- val :
  \Returns:		X_OK if successful,
				failure status if not
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(TRANSCODE_DB_Write_Prop_Bool_Internal)

	XSTATUS status = X_OK;
	XBOOL	is_alloc;
	XULONG	bits;

	CHECK_PROG_HANDLE(prog_handle);

	XDEBUG_ASSERT( bit != TRANSCODE_DB_ILLEGAL_BOOL_BIT && bit < (sizeof(XULONG)*8) );


	if (status == X_OK)
	{
		status = XDB_CursorSetRecord(TRANSCODE_DB_CURSOR, prog_handle);
	}

	if (status == X_OK)
	{
		status = XDB_IsAlloc(TRANSCODE_DB_CURSOR, &is_alloc);
	}

	if (status == X_OK && is_alloc)
	{
		status = TRANSCODE_DB_GetNumPropByCursor(TRANSCODE_DB_CURSOR, TransDb_prop_num, 0, (XULONG*)(&bits), XTRUE);
	}
	else
	{
		status = TRANSCODE_DB_ERR_NO_SUCH_PROG;
	}

	if (status == X_OK)
	{
		if (val == XTRUE)
		{
			X_SET_BIT(bits,bit)
		}
		else
		{
			X_CLR_BIT(bits,bit)
		}
		status = XDB_GetSetNumProp(TRANSCODE_DB_CURSOR, TransDb_prop_num, 0, &bits, XTRUE);
	}

	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_Read_Prop_Str(TRANSCODE_DBCURSOR db_cursor,
									TRANSCODE_DBPROGHANDLE prog_handle,
									TRANSCODE_PROP Transcode_prop_num,
									XUCHAR *str)
{
    XDEBUG_DEFINE_FUNC(TRANSCODE_DB_Read_Prop_Str)

	XSTATUS status;
	TRANSCODE_DB_INTERNAL_PROP TransDb_prop_num=0;

	XUCHAR		bit = TRANSCODE_DB_ILLEGAL_BOOL_BIT;

	status=TRANSCODE_ConvertProperty(Transcode_prop_num,&TransDb_prop_num,&bit);

	if (status == X_OK)
	{
	    status = TRANSCODE_DB_Read_Prop_Str_Internal(db_cursor, prog_handle,
			TransDb_prop_num, str);
	}

	return status;
}



/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_Write_Prop_Str(TRANSCODE_DBCURSOR db_cursor,
									 TRANSCODE_DBPROGHANDLE prog_handle,
									 TRANSCODE_PROP Transcode_prop_num,
									 XUCHAR *str)
{
    XDEBUG_DEFINE_FUNC(TRANSCODE_DB_Write_Prop_Str)

	XSTATUS		status;
	TRANSCODE_DB_INTERNAL_PROP TransDb_prop_num=0;

	XUCHAR		bit = TRANSCODE_DB_ILLEGAL_BOOL_BIT;

	status=TRANSCODE_ConvertProperty(Transcode_prop_num,&TransDb_prop_num,&bit);

	if (status == X_OK)
	{
	    status = TRANSCODE_DB_Write_Prop_Str_Internal(db_cursor,prog_handle,
			TransDb_prop_num, str);
	}

	return (status);
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TRANSCODE_DB_Read_Prop_Str_Internal(TRANSCODE_DBCURSOR db_cursor,
											 TRANSCODE_DBPROGHANDLE prog_handle,
											 TRANSCODE_DB_INTERNAL_PROP TransDb_prop_num,
											 XUCHAR *str)
/*!<
  \Description: This function reads the string property
  \Parameters:
      \- db_cursor :
      \- prog_handle :
      \- TransDb_prop_num :
      \- str :
  \Returns:		X_OK if successful,
				failure status if not
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(TRANSCODE_DB_Read_Prop_Str_Internal)

	XSTATUS status;
	XBOOL	is_alloc;

	CHECK_PROG_HANDLE(prog_handle);

	status = XDB_CursorSetRecord(TRANSCODE_DB_CURSOR, prog_handle);

	if (!status)
	{
		status = XDB_IsAlloc(TRANSCODE_DB_CURSOR, &is_alloc);
	}

	if (status == X_OK && is_alloc)
	{
	    status = TRANSCODE_DB_GetStringPropByCursor(db_cursor,TransDb_prop_num,str);
	}
	else
	{
		status = TRANSCODE_DB_ERR_NO_SUCH_PROG;
	}

	return (status);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TRANSCODE_DB_Write_Prop_Str_Internal(TRANSCODE_DBCURSOR db_cursor,
											  TRANSCODE_DBPROGHANDLE prog_handle,
											  TRANSCODE_DB_PROP TransDb_prop_num,
											  XUCHAR *str)
/*!<
  \Description: This function writes the string property
  \Parameters:
      \- db_cursor :
      \- prog_handle :
      \- TransDb_prop_num :
      \- str :
  \Returns:		X_OK if successful,
				failure status if not
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(TRANSCODE_DB_Write_Prop_Str_Internal)

	XSTATUS		status;
	XBOOL		is_alloc;

	CHECK_PROG_HANDLE(prog_handle);

	status = XDB_CursorSetRecord(TRANSCODE_DB_CURSOR, prog_handle);

	if (!status)
	{
		status = XDB_IsAlloc(TRANSCODE_DB_CURSOR, &is_alloc);
	}

	if (status == X_OK && is_alloc)
	{
	    status = XDB_GetSetStringProp(TRANSCODE_DB_CURSOR, TransDb_prop_num, (XCHAR *) str, XTRUE);
	}
	else
	{
		status = TRANSCODE_DB_ERR_NO_SUCH_PROG;
	}

	return (status);
}
/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_Read_Prop_Data(TRANSCODE_DBCURSOR db_cursor,
							 TRANSCODE_DBPROGHANDLE prog_handle,
							 TRANSCODE_PROP  Transcode_prop_num,
							 XDATA *val)
{
    XDEBUG_DEFINE_FUNC(TRANSCODE_DB_Read_Prop_Data)

	XSTATUS			status;
	TRANSCODE_DB_INTERNAL_PROP	TransDb_prop_num;
	XUCHAR		bit = TRANSCODE_DB_ILLEGAL_BOOL_BIT;

	status=TRANSCODE_ConvertProperty(Transcode_prop_num,&TransDb_prop_num,&bit);

	if (status == X_OK)
	{
		status = TRANSCODE_DB_Read_Prop_Data_Internal(db_cursor, prog_handle,
			TransDb_prop_num, val);
	}

	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_Write_Prop_Data(TRANSCODE_DBCURSOR db_cursor,
									  TRANSCODE_DBPROGHANDLE prog_handle,
									  TRANSCODE_PROP Transcode_prop_num,
									  XDATA *val)
{
    XDEBUG_DEFINE_FUNC(TRANSCODE_DB_Write_Prop_Data)

	XSTATUS			status;
	TRANSCODE_DB_INTERNAL_PROP		TransDb_prop_num;
	XUCHAR			bit = TRANSCODE_DB_ILLEGAL_BOOL_BIT;

	status=TRANSCODE_ConvertProperty(Transcode_prop_num,&TransDb_prop_num,&bit);

	if (status == X_OK)
	{
		status = TRANSCODE_DB_Write_Prop_Data_Internal(db_cursor, prog_handle,
				TransDb_prop_num, val);
	}

	return (status);
}

PRVFUNC XSTATUS TRANSCODE_DB_Read_Prop_Data_Internal(TRANSCODE_DBCURSOR db_cursor,
											  TRANSCODE_DBPROGHANDLE prog_handle,
											  TRANSCODE_DB_INTERNAL_PROP TransDb_prop_num,
											  XDATA *val)
/*!<
  \Description: reads the data property from the Data Base
  \Parameters:
      \- db_cursor :
      \- prog_handle :
      \- TransDb_prop_num :
      \- val :
  \Returns:		X_OK if successful,
				failure status if not
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(TRANSCODE_DB_Read_Prop_Data_Internal)

	XSTATUS			status;
	XBOOL			is_alloc;
	XUSHORT			max_prop_len;
	XDB_PROP_FLAGS	prop_flags;

	CHECK_PROG_HANDLE(prog_handle);

	status = XDB_CursorSetRecord(TRANSCODE_DB_CURSOR, prog_handle);

	if (status == X_OK)
	{
		status = XDB_IsAlloc(TRANSCODE_DB_CURSOR, &is_alloc);
	}

	if (status == X_OK && is_alloc)
	{
		status=TRANSCODE_DB_Get_Prop_Len_Internal(db_cursor,TransDb_prop_num,&max_prop_len,&prop_flags);
		if (status == X_OK)
		{
			XDEBUG_ASSERT(val->length <= max_prop_len);
		}

		if (status == X_OK)
		{
			status = TRANSCODE_DB_GetDataPropByCursor(db_cursor,TransDb_prop_num,0,val->data,val->length);
		}
	}
	else
	{
		status = TRANSCODE_DB_ERR_NO_SUCH_PROG;
	}


	return (status);
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TRANSCODE_DB_Write_Prop_Data_Internal(TRANSCODE_DBCURSOR db_cursor,
											   TRANSCODE_DBPROGHANDLE prog_handle,
											   TRANSCODE_DB_INTERNAL_PROP TransDb_prop_num,
											   XDATA *val)
/*!<
  \Description: This function writes the number property
  \Parameters:
      \- db_cursor :
      \- prog_handle :
      \- TransDb_prop_num :
      \- val :
  \Returns:		X_OK if successful,
				failure status if not
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(TRANSCODE_DB_Write_Prop_Data_Internal)

	XSTATUS			status;
	XBOOL			is_alloc;
	XUSHORT			max_prop_len;
	XDB_PROP_FLAGS	prop_flags;

	CHECK_PROG_HANDLE(prog_handle);

	status = XDB_CursorSetRecord(TRANSCODE_DB_CURSOR, prog_handle);

	if (status == X_OK)
	{
		status = XDB_IsAlloc(TRANSCODE_DB_CURSOR, &is_alloc);
	}

	if (status == X_OK && is_alloc)
	{
		status=TRANSCODE_DB_Get_Prop_Len_Internal(db_cursor,TransDb_prop_num,&max_prop_len,&prop_flags);
		if (status == X_OK)
		{
			XDEBUG_ASSERT(val->length <= max_prop_len);
		}
		if (status == X_OK)
		{
			status = XDB_GetSetProp(TRANSCODE_DB_CURSOR, TransDb_prop_num, 0, val->data, val->length, XTRUE);
		}
	}
	else
	{
		status = TRANSCODE_DB_ERR_NO_SUCH_PROG;
	}

	return (status);
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TRANSCODE_DB_Get_Prop_Len_Internal(TRANSCODE_DBCURSOR	db_cursor,
											TRANSCODE_DB_INTERNAL_PROP TransDb_prop_num,
											XUSHORT	*prop_max_len,
											XDB_PROP_FLAGS *prop_flags)
/*------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(TRANSCODE_DB_Get_Prop_Len_Internal)

	XSTATUS status;

	status = XDB_GetPropInfo(TRANSCODE_DB_CURSOR, TransDb_prop_num, prop_max_len, prop_flags);

	if (status != X_OK)
	{
		*prop_max_len=0;
	}
	return status;
}
/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_Write_Prop_XI64(TRANSCODE_DBCURSOR db_cursor,
									  TRANSCODE_DBPROGHANDLE prog_handle,
									  TRANSCODE_PROP Transcode_prop_num,
									  XI64*	val)
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_DB_Write_Prop_XI64)

	XSTATUS			status;
	TRANSCODE_DB_INTERNAL_PROP		TransDb_prop_num;
	XUCHAR			bit = TRANSCODE_DB_ILLEGAL_BOOL_BIT;

	status=TRANSCODE_ConvertProperty(Transcode_prop_num,&TransDb_prop_num,&bit);

	if (status == X_OK)
	{
		status = TRANSCODE_DB_Write_Prop_XI64_Internal(db_cursor, prog_handle,
			TransDb_prop_num, val);
	}

	return (status);
}

PUBFUNC XSTATUS TRANSCODE_DB_Read_Prop_XI64(TRANSCODE_DBCURSOR db_cursor,
									 TRANSCODE_DBPROGHANDLE prog_handle,
									 TRANSCODE_PROP Transcode_prop_num,
									 XI64 *val)
{

	XDEBUG_DEFINE_FUNC(TRANSCODE_DB_Read_Prop_XI64)

	XSTATUS			status;
	TRANSCODE_DB_INTERNAL_PROP		TransDb_prop_num;
	XUCHAR		bit = TRANSCODE_DB_ILLEGAL_BOOL_BIT;

	status=TRANSCODE_ConvertProperty(Transcode_prop_num,&TransDb_prop_num,&bit);

	if (status == X_OK)
	{
		status = TRANSCODE_DB_Read_Prop_XI64_Internal(db_cursor, prog_handle,
			TransDb_prop_num, val);
	}

	return (status);
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TRANSCODE_DB_Write_Prop_XI64_Internal(TRANSCODE_DBCURSOR db_cursor,
											   TRANSCODE_DBPROGHANDLE prog_handle,
											   TRANSCODE_DB_INTERNAL_PROP TransDb_prop_num,
											   XI64*	val)
/*!<
  \Description: This function writes the XI64 property
  \Parameters:
      \- db_cursor :
      \- prog_handle :
      \- TransDb_prop_num :
      \- val :
  \Returns:		X_OK if successful,
				failure status if not
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(TRANSCODE_DBWrite_Prop_XI64_Internal)

	XSTATUS			status;
	XBOOL			is_alloc;
	XUSHORT			max_prop_len;
	XDB_PROP_FLAGS	prop_flags;
	XULONG			val_array[2]; /*array to set the 2 XI64 longs on DB */

	CHECK_PROG_HANDLE(prog_handle);

	status = XDB_CursorSetRecord(TRANSCODE_DB_CURSOR, prog_handle);

	if (status == X_OK)
	{
		status = XDB_IsAlloc(TRANSCODE_DB_CURSOR, &is_alloc);
	}

	if (status == X_OK && is_alloc)
	{
		status=TRANSCODE_DB_Get_Prop_Len_Internal(db_cursor,TransDb_prop_num,&max_prop_len,&prop_flags);

		/* For XI64 property- make sure it's a XULONG with size 2 */
		if ((status == X_OK) &&  !(prop_flags & XDB_PROP_ULONG) && (max_prop_len != 2) )
		{
			XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG,
				"XI64 property prop_flags should be XULONG and size = 2, TransDb_prop_num = %d",TransDb_prop_num);
			XDEBUG_ASSERT_ZERO("XI64 property prop_flags should be XULONG and size = 2");
			status = XSTATUS_PARAM_ERROR;
		}

		if (status == X_OK)
		{
			XI64GetLong(val, (XLONG*)&val_array[0], &val_array[1]);

			status = XDB_GetSetProp(TRANSCODE_DB_CURSOR, TransDb_prop_num, 0, val_array, 2, XTRUE);
		}
	}
	else
	{
		status = TRANSCODE_DB_ERR_NO_SUCH_PROG;
	}

	return (status);
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TRANSCODE_DB_Read_Prop_XI64_Internal(TRANSCODE_DBCURSOR db_cursor,
											  TRANSCODE_DBPROGHANDLE prog_handle,
											  TRANSCODE_DB_INTERNAL_PROP TransDb_prop_num,
											  XI64 *val)
/*!<
  \Description: reads the XI64 property from the Data Base
  \Parameters:
      \- db_cursor :
      \- prog_handle :
      \- TransDb_prop_num :
      \- val :
  \Returns:		X_OK if successful,
				failure status if not
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(TRANSCODE_DB_Read_Prop_XI64_Internal)

	XSTATUS			status;
	XBOOL			is_alloc;
	XUSHORT			max_prop_len;
	XDB_PROP_FLAGS	prop_flags;
	XULONG			val_array[2]; /*array to get the 2 XI64 longs from DB */

	CHECK_PROG_HANDLE(prog_handle);

	status = XDB_CursorSetRecord(TRANSCODE_DB_CURSOR, prog_handle);

	if (status == X_OK)
	{
		status = XDB_IsAlloc(TRANSCODE_DB_CURSOR, &is_alloc);
	}

	if (status == X_OK && is_alloc)
	{
		status=TRANSCODE_DB_Get_Prop_Len_Internal(db_cursor,TransDb_prop_num,&max_prop_len,&prop_flags);

		/* For XI64 property- make sure it's a XULONG with size 2 */
		if ((status == X_OK) &&  !(prop_flags & XDB_PROP_ULONG) && (max_prop_len != 2) )
		{
			XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG,
				"XI64 property prop_flags should be XULONG and size = 2, TransDb_prop_num = %d",TransDb_prop_num);
			XDEBUG_ASSERT_ZERO("XI64 property prop_flags should be XULONG and size = 2");
			status = XSTATUS_PARAM_ERROR;
		}

		if (status == X_OK)
		{
			status = TRANSCODE_DB_GetDataPropByCursor(db_cursor,TransDb_prop_num,0,val_array,2);
			XI64SetLong(val, (XLONG)val_array[0], val_array[1]);

		}
	}
	else
	{
		status = TRANSCODE_DB_ERR_NO_SUCH_PROG;
	}


	return (status);
}
PRVFUNC XSTATUS TRANSCODE_DB_GetStringPropByCursor(TRANSCODE_DBCURSOR	db_cursor,
										 TRANSCODE_DB_INTERNAL_PROP		TransDb_prop_num,
										 XUCHAR			*str)
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_DB_GetStringPropByCursor)

	XSTATUS status;

	status = XDB_GetSetStringProp(TRANSCODE_DB_CURSOR, TransDb_prop_num, (XCHAR *) str, XFALSE);

	if (status == XSTATUS_NOT_INITIALIZED)
	{
		strcpy((char*)str,"");

		XDEBUG_HIGH_REPORT_1(0u,"property = %d not initialized", TransDb_prop_num);
		status = X_OK;
	}

	return (status);

}
/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_GetPropInfo(TRANSCODE_DBCURSOR	db_cursor,
								  TRANSCODE_PROP Transcode_prop_num,
								  XUSHORT	*prop_max_len,
								  XPROP_TYPE *prop_type)
{

	XDEBUG_DEFINE_FUNC(TRANSCODE_DB_GetPropInfo)

	XSTATUS stat;
	TRANSCODE_DB_INTERNAL_PROP	 TransDb_prop_num;
	XUCHAR bit = TRANSCODE_DB_ILLEGAL_BOOL_BIT;
	XDB_PROP_FLAGS prop_flags = (XDB_PROP_FLAGS)0;


	*prop_type = E_XPROP_TYPE_UNDEF;

	stat = TRANSCODE_ConvertProperty(Transcode_prop_num,&TransDb_prop_num,&bit);

	if (stat == X_OK)
	{
        stat = TRANSCODE_DB_Get_Prop_Len_Internal(db_cursor, TransDb_prop_num, prop_max_len, &prop_flags);
    }
	if (stat == X_OK)
	{
		if (bit != TRANSCODE_DB_ILLEGAL_BOOL_BIT)
		{
			*prop_type = E_XPROP_TYPE_BOOLEAN;
			*prop_max_len = 1;

		}
        else if (XDB_PROP_FLAGS_BASE_TYPE(prop_flags) == XDB_PROP_CHAR)
		{
			if (prop_flags & XDB_PROP_STRING)
				*prop_type = E_XPROP_TYPE_STRING;
			else
				*prop_type = E_XPROP_TYPE_CHAR;
        }
        else if (XDB_PROP_FLAGS_BASE_TYPE(prop_flags) == XDB_PROP_UCHAR)
		{
            if (prop_flags & XDB_PROP_STRING)
				*prop_type = E_XPROP_TYPE_STRING;
			else
				*prop_type = E_XPROP_TYPE_UCHAR;
        }
        else if (XDB_PROP_FLAGS_BASE_TYPE(prop_flags) == XDB_PROP_SHORT)
		{
            *prop_type = E_XPROP_TYPE_SHORT;
        }
        else if (XDB_PROP_FLAGS_BASE_TYPE(prop_flags) == XDB_PROP_USHORT)
		{
            *prop_type = E_XPROP_TYPE_USHORT;
        }
        else if (XDB_PROP_FLAGS_BASE_TYPE(prop_flags) == XDB_PROP_LONG)
		{
            *prop_type = E_XPROP_TYPE_LONG;
        }
        else if (XDB_PROP_FLAGS_BASE_TYPE(prop_flags) == XDB_PROP_ULONG)
		{
            *prop_type = E_XPROP_TYPE_ULONG;
        }
    }
	return stat;

}

PRVFUNC XSTATUS TRANSCODE_DB_GetDataPropByCursor(TRANSCODE_DBCURSOR	db_cursor,
										TRANSCODE_DB_INTERNAL_PROP		TransDb_prop_num,
										XUSHORT		indx,
										void		*data,
										XUSHORT		len)
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_DB_GetDataPropByCursor)

	XSTATUS status;

	status = XDB_GetSetProp(TRANSCODE_DB_CURSOR, TransDb_prop_num, indx, data, len,XFALSE);

	if (status == XSTATUS_NOT_INITIALIZED){

		data = XNULL;
		len = 0;

		XDEBUG_HIGH_REPORT_1(0u,"property = %d not initialized", TransDb_prop_num);
		status = X_OK;
	}

	return (status);

}
/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_Filter_Sort(TRANSCODE_DBCURSOR db_cursor,
								  filterFUNC filter,
								  sortFUNC sort)
{
    XDEBUG_DEFINE_FUNC(XINFO_Filter_Sort)

	XSTATUS status;

	status = _XDB_IndexSetFilter(TRANSCODE_DB_CURSOR, (XDB_FILTER) filter);

	if (!status)
		status = _XDB_IndexSetSort(TRANSCODE_DB_CURSOR, (XDB_SORT) sort);

	if (!status)
		status = XDB_IndexRefresh(TRANSCODE_DB_CURSOR);

	return (status);
}

PUBFUNC XSTATUS TRANSCODE_DB_Clean_Filter(TRANSCODE_DBCURSOR db_cursor,
								   XBOOL f,
								   XBOOL s)
{
    XDEBUG_DEFINE_FUNC(TRANSCODE_DB_Clean_Filter)

	XSTATUS status = X_OK;

	if (f)
		status = _XDB_IndexSetFilter(TRANSCODE_DB_CURSOR, NULL);

	if (!status && s)
		status = _XDB_IndexSetSort(TRANSCODE_DB_CURSOR, NULL);

	if (!status)
		status = XDB_IndexRefresh(TRANSCODE_DB_CURSOR);

    return (status);
}
/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_Get_Id(TRANSCODE_DBCURSOR db_cursor, XULONG *num)
{
    XDEBUG_DEFINE_FUNC(TRANSCODE_DB_Get_Id)

	return (_XDB_IndexGetUserdata(TRANSCODE_DB_CURSOR,(void **)num));
}

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_Set_Id(TRANSCODE_DBCURSOR db_cursor,XULONG num)
{
    XDEBUG_DEFINE_FUNC(TRANSCODE_DB_Set_Id)

	return (_XDB_IndexSetUserdata(TRANSCODE_DB_CURSOR,(void *)num));
}

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_Get_Filter_Sort(TRANSCODE_DBCURSOR db_cursor,
									  filterFUNC *filter,
									  sortFUNC *sort)
{
    XDEBUG_DEFINE_FUNC(TRANSCODE_DB_Get_Filter_Sort)

	XSTATUS status = X_OK;

	if (filter)
	    status = _XDB_IndexGetFilter(TRANSCODE_DB_CURSOR, (XDB_FILTER *) filter);

	if (!status && sort)
	    status = _XDB_IndexGetSort(TRANSCODE_DB_CURSOR, (XDB_SORT *) sort);

	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_Set_Filter_Sort(TRANSCODE_DBCURSOR db_cursor,
									  filterFUNC filter,
									  sortFUNC sort)
{
    XDEBUG_DEFINE_FUNC(TRANSCODE_DBSet_Filter_Sort)

	XSTATUS status;

	status = _XDB_IndexSetFilter(TRANSCODE_DB_CURSOR, (XDB_FILTER) filter);

	if (!status)
		status = _XDB_IndexSetSort(TRANSCODE_DB_CURSOR, (XDB_SORT) sort);

	return (status);
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TRANSCODE_DB_Is_Initialized_Internal(TRANSCODE_DBCURSOR db_cursor,
											   TRANSCODE_DBPROGHANDLE prog_handle,
											  TRANSCODE_DB_INTERNAL_PROP		TransDb_prop_num,
											  XBOOL *what)
/*!<
  \Description: This function tells whether the property
				of a record is initialized
  \Parameters:
      \- db_cursor :
      \- prog_handle :
      \- xinfo_prop_num :
      \- what :
  \Returns:		X_OK if successful,
				failure status if not
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(TRANSCODE_DB_Is_Initialized_Internal)

	XSTATUS status;

	CHECK_PROG_HANDLE(prog_handle);

	status = XDB_CursorSetRecord(TRANSCODE_DB_CURSOR, prog_handle);

	if(status == X_OK)
		status = XDB_IsPropSet(TRANSCODE_DB_CURSOR, TransDb_prop_num, what);

	return (status);
}
#if 0
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TRANSCODE_DB_FreeIndex(XUSHORT indx)
/*!<
  \Description:
  \Parameters:
      \- indx :
  \Returns:		X_OK if successful,
				failure status if not
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(TRANSCODE_DB_FreeIndex)

	XSTATUS	status = X_OK;

	X_NDS_OS_RequestSemaphore (TRANSCODE_DB_sem);

	if (indx >= MAX_TRANSCODE_INDEXES) {
		status = X_ERROR;
	} else {
		IndexFreeList[indx] = XTRUE;
	}

	X_NDS_OS_ReleaseSemaphore (TRANSCODE_DB_sem);

	return (status);
}
#endif

