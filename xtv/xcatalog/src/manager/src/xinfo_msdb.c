/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: xinfo.c $    $Revision: 31 $
  VSS last change:    $Author: Rnimrod $    $Date: 7/26/04 3:00p $    $Modtime: 7/25/04 5:01p $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdebug_ng.h"
#include "catalog_common.h"
#include "xdb.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, CTLG)

/*****************************************************************************/
/* XDB properties types */

#define XINFO_PRIME_UL  (XDB_PROP_FLAGS)(XDB_PROP_ULONG | XDB_PROP_PRIMARY)
#define XINFO_PRIME_L   (XDB_PROP_FLAGS)(XDB_PROP_LONG  | XDB_PROP_PRIMARY)
#define XINFO_PRIME_US  (XDB_PROP_FLAGS)(XDB_PROP_USHORT| XDB_PROP_PRIMARY)
#define XINFO_PRIME_S   (XDB_PROP_FLAGS)(XDB_PROP_SHORT | XDB_PROP_PRIMARY)
#define XINFO_PRIME_UC  (XDB_PROP_FLAGS)(XDB_PROP_UCHAR | XDB_PROP_PRIMARY)
#define XINFO_PRIME_C   (XDB_PROP_FLAGS)(XDB_PROP_CHAR  | XDB_PROP_PRIMARY)
#define XINFO_PRIME_STR (XDB_PROP_FLAGS)(XDB_PROP_CHAR  | XDB_PROP_STRING | XDB_PROP_PRIMARY)
#define XINFO_PRIME_USTR (XDB_PROP_FLAGS)(XDB_PROP_UCHAR | XDB_PROP_STRING | XDB_PROP_PRIMARY)
#define XINFO_SEC_UL	(XDB_PROP_FLAGS)(XDB_PROP_ULONG)
#define XINFO_SEC_L		(XDB_PROP_FLAGS)(XDB_PROP_LONG)
#define XINFO_SEC_US	(XDB_PROP_FLAGS)(XDB_PROP_USHORT)
#define XINFO_SEC_S		(XDB_PROP_FLAGS)(XDB_PROP_SHORT)
#define XINFO_SEC_UC	(XDB_PROP_FLAGS)(XDB_PROP_UCHAR)
#define XINFO_SEC_C		(XDB_PROP_FLAGS)(XDB_PROP_CHAR)
#define XINFO_SEC_STR	(XDB_PROP_FLAGS)(XDB_PROP_CHAR  | XDB_PROP_STRING)
#define XINFO_SEC_USTR	(XDB_PROP_FLAGS)(XDB_PROP_UCHAR | XDB_PROP_STRING)


/*****************************************************************************/
/* macros for XCATALOG to XINFO property conversion */

#define XINFO_ILLEGAL_BOOL_BIT	0xff

#define XINFO_CONVERT_PROP(xcatalog_prop, xinfo_prop)	case xcatalog_prop:	*pInfoProp =	xinfo_prop; break
#define XINFO_CONVERT_PROP_BIT(xcatalog_prop, xinfo_prop, bit)	case xcatalog_prop: *pInfoProp = xinfo_prop; *pBit= (XUCHAR) bit; break

/*****************************************************************************/
/* per-project XINFO schema properties list and conversion functions */
#include "xca.h"	/* needed for the definition of E_XCA_RECORDING_COMPATIBILITY_INFO_MAX_LENGTH
					  	 which is the length of the E_XCATALOG_PROP_CA_COMPATIBILTY_KEY property*/
#include "xtv_project_xinfo.h"


/*****************************************************************************/

#define MILLI_PER_MIN			(1000*60L)
#define MILLI_PER_DAY			(MILLI_PER_MIN*60*24)

#define MAX_INFO_CLIENTS		1
#define MAX_INFO_CURSORS		MAX_INDEXES

#define XDURATION_SIZE			sizeof(XDURATION)

#define XINFO_ILLEGAL_HANDLE	((XINFOPROGHANDLE) (-1))

#define CHECK_PROG_HANDLE(x)	if (x==XINFO_ILLEGAL_HANDLE) return (W_XDB_INVALID_INDEX);
#define FIX_PROG_HANDLE(x)		if (status) (*x)=XINFO_ILLEGAL_HANDLE;

//Must be zero for backwards compatability but 0 should be a legal value !!
//#define XINFO_ILLEGAL_SKIP	(-1)
#define XINFO_ILLEGAL_SKIP		(0)

#define XINFO_CURSOR			(XDB_CURSOR *)db_cursor

#define XINFO_ILLEGAL			((XINFOCURSOR)-1)

#define XELEMS(a)				(sizeof(a)/sizeof(a[0]))
#define XMIN(x,y)				(((x) < (y)) ? (x) : (y))


typedef enum XINFO_TABLES_ {
	TBL_XINFO = 0
} XINFO_TABLES;


//#define XDB_CALL_SUPPORTED

static int testCtlg = 1;

//#define myprintf //printf

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/


/*****************************************************************************/
/* XINFO table definition */

static XDB_TABLE_INIT Tbl_init[] = {
	{
		TBL_XINFO,		// XUSHORT		indx;
		XTV_PROJECT_XINFO_SCHEMA_VERSION,				// XUSHORT		schema;
		"Jopa",			// XSTRING		filename;
		XELEMS(XTV_PROJECT_XINFO_Props),	// XUCHAR		num_props;
		XTV_PROJECT_XINFO_Props,			// TBL_PROP		*Props;
		XCATALOG_MAX_SIZE,			// XSHORT		max_records;
		30,				// XSHORT		max_cached;
		5,				// XUCHAR		max_listeners;
		XTRUE           // XBOOL		is_use_backup;
	}
};


/*****************************************************************************/
/* XINFO DB definition */

static XDB_INDEX_INIT Index_init[MAX_INDEXES];

static XDB_INIT Db_init	= {
		XDB_XINFO,			// XUSHORT		id;
		0,					// XULONG		version;
		Tbl_init,			// TBL_INIT		*db_inits;
		XELEMS(Tbl_init),	// XUSHORT		num_tables;
		Index_init,			// INDEX_INIT	*index_inits;
		XELEMS(Index_init),	// XUSHORT		num_indexes;
		MAX_INFO_CURSORS,	// XUSHORT		num_cursors;
		MAX_INFO_CLIENTS,	// XUSHORT		num_clients;
		NULL,				// TRANS_INIT	trans_init;
		3000,				// XLONG		max_lock_milli;
		3000				// XLONG		flush_milli; !!!
};


/*****************************************************************************/

static void	*Xinfo_sem = NULL;		// semaphore for access to XINFO globals

static XBOOL	IndexFreeList[MAX_INDEXES];

#ifdef SEM_DEBUG
static int	HandleNumLocks = 0;
#endif /* SEM_DEBUG */


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS XINFO_Get_Prop_Len_Internal(XINFOCURSOR	db_cursor,
											XINFO_PROP xinfo_prop_num,
											XUSHORT	*prop_max_len,
											XDB_PROP_FLAGS *prop_flags);

PRVFUNC XSTATUS XINFO_Is_Initialized_Internal(XINFOCURSOR db_cursor,
											  XINFOPROGHANDLE prog_handle,
											  XINFO_PROP xinfo_prop_num,
											  XBOOL *what);

PRVFUNC XSTATUS XINFO_Read_Prop_Num_Internal(XINFOCURSOR db_cursor,
											 XINFOPROGHANDLE prog_handle,
											 XINFO_PROP xinfo_prop_num,
											 XULONG *val,
											 XBOOL use_longs);

PRVFUNC XSTATUS XINFO_Write_Prop_Num_Internal(XINFOCURSOR db_cursor,
											  XINFOPROGHANDLE prog_handle,
											  XINFO_PROP xinfo_prop_num,
											  XULONG val);

PRVFUNC XSTATUS XINFO_Write_Prop_Str_Internal(XINFOCURSOR db_cursor,
											  XINFOPROGHANDLE prog_handle,
											  XINFO_PROP xinfo_prop_num,
											  XUCHAR *str);

PRVFUNC XSTATUS XINFO_Read_Prop_Str_Internal(XINFOCURSOR db_cursor,
											 XINFOPROGHANDLE prog_handle,
											 XINFO_PROP xinfo_prop_num,
											 XUCHAR *str);

PRVFUNC XSTATUS XINFO_Read_Prop_Data_Internal(XINFOCURSOR db_cursor,
											  XINFOPROGHANDLE prog_handle,
											  XINFO_PROP xinfo_prop_num,
											  XDATA *val);

PRVFUNC XSTATUS XINFO_Read_Prop_XI64_Internal(XINFOCURSOR db_cursor,
											  XINFOPROGHANDLE prog_handle,
											  XINFO_PROP xinfo_prop_num,
											  XI64 *val);

PRVFUNC XSTATUS XINFO_Write_Prop_Data_Internal(XINFOCURSOR db_cursor,
											   XINFOPROGHANDLE prog_handle,
											   XINFO_PROP xinfo_prop_num,
											   XDATA *val);

PRVFUNC XSTATUS XINFO_Write_Prop_XI64_Internal(XINFOCURSOR db_cursor,
											   XINFOPROGHANDLE prog_handle,
											   XINFO_PROP xinfo_prop_num,
											   XI64*	val);

PRVFUNC XSTATUS XINFO_Read_Prop_Bool_Internal(XINFOCURSOR db_cursor,
											  XINFOPROGHANDLE prog_handle,
											  XINFO_PROP xinfo_prop_num,
											  XUCHAR bit,
											  XBOOL *val);

PRVFUNC XSTATUS XINFO_Write_Prop_Bool_Internal(XINFOCURSOR db_cursor,
											   XINFOPROGHANDLE prog_handle,
											   XINFO_PROP xinfo_prop_num,
											   XUCHAR bit,
											   XBOOL val);

PRVFUNC XSTATUS XINFO_GetNumPropByCursor(XINFOCURSOR	db_cursor,
									  XINFO_PROP	xinfo_prop_num,
									  XUSHORT		indx,
									  XULONG		*val,
									  XBOOL			use_longs);

PRVFUNC XSTATUS XINFO_GetStringPropByCursor(XINFOCURSOR db_cursor,
										 XINFO_PROP	 xinfo_prop_num,
										 XUCHAR		 *str);

PRVFUNC XSTATUS XINFO_GetDataPropByCursor(XINFOCURSOR	db_cursor,
									   XINFO_PROP	xinfo_prop_num,
									   XUSHORT		indx,
									   void			*data,
									   XUSHORT		len);

PRVFUNC XSTATUS XINFO_FreeIndex(XUSHORT indx);

PRVFUNC XSTATUS XINFO_AllocIndex(XUSHORT *indx);

PRVFUNC XSTATUS XINFO_DebugValidateIllegalBit(XUCHAR bit,XCATALOG_PROP xcat_prop_num);

PRVFUNC XSTATUS XINFO_Sqlite_Get_Prop_Len_Internal(XINFO_PROP xinfo_prop_num,
												   XUSHORT	*prop_max_len,
												   XDB_PROP_FLAGS *prop_flags);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Init(void)
{
    XDEBUG_DEFINE_FUNC(XINFO_Init)
	XUSHORT			i;
	XSTATUS			status = X_OK;

	if (!Xinfo_sem) {

		//!!! testing
		//status = XINFO_Delete("");

#ifndef SEM_DEBUG
	X_NDS_OS_CreateSemaphore(&(Xinfo_sem), 1);
#else
	X_NDS_OS_CreateSemaphore(&(Xinfo_sem), 1,"XINFO::Xinfo_sem");
#endif

		X_NDS_OS_RequestSemaphore (Xinfo_sem);

		for (i=0; i<MAX_INDEXES; i++) {
			memset(Index_init+i,0,sizeof(XDB_INDEX_INIT));
			Index_init[i].filter = NULL;
			Index_init[i].flags = INDEX_MANUAL;
			Index_init[i].id = i;
			Index_init[i].max_clients = 1;
			Index_init[i].table_id = TBL_XINFO;
			IndexFreeList[i]=XTRUE;
		}

		/* status = XDB_Init();		XDB is supposed to be initialized by now */

		if( (status == X_OK) && (XINFO_PROP_LAST > (XINFO_BIT_MASK_PROP_SIZE*8)) ){
			/* TBD- change this to XINFO error status*/
			status = XCATALOG_ERR_PROP_UNINIT;
			XDEBUG_ASSERT_ZERO("Nullmap property is not big enough to hold bit per property");
		}

		if(status == X_OK)
			status = XDB_DBInit(&Db_init);

		X_NDS_OS_ReleaseSemaphore (Xinfo_sem);
	}
	//myprintf("\nIn function XINFO_Init,retval=%d\n",status);
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Term(void)
{
    XDEBUG_DEFINE_FUNC(XINFO_Term)

	XSTATUS			status = X_OK;

	if (!status)
		status = XDB_DBTerm(Db_init.id);
	//myprintf("\nIn function XINFO_Term,retval=%d\n",status);
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Open(XINFOCURSOR *db_cursor)
{
    XDEBUG_DEFINE_FUNC(XINFO_Open)

	XSTATUS			status = X_OK;
	XINFOCLIENT		client;

	// Initialize the client

	status = XINFO_ClientAdd(&client);
#ifdef XDB_CALL_SUPPORTED
	if (!status)
		status = XDB_CursorAdd ( client, &cursor );

	if (!status)
		status = XDB_CursorSetTable ( cursor, TBL_XINFO );

	if (!status)
		status = XINFO_AllocIndex ( &indx );

	if (!status)
		status = XDB_CursorSetIndex ( cursor, indx );

	*db_cursor = (XINFOCURSOR)cursor;
#endif //XDB_CALL_SUPPORTED
	//myprintf("\nIn function XINFO_Open,retval=%d\n",status);
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Close(XINFOCURSOR db_cursor)
{
    XDEBUG_DEFINE_FUNC(XINFO_Close)

	XSTATUS			status;
	// !! Clean the filters for this indx since XDB does not really
	// support closing indexes so indx will continue to update

	status = XINFO_Clean_Filter( db_cursor, XTRUE, XTRUE);
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_ClientAdd(XINFOCLIENT *client)
{
    XDEBUG_DEFINE_FUNC(XINFO_ClientAdd)
#ifdef XDB_CALL_SUPPORTED
	return (XDB_ClientAdd(XDB_XINFO,(XDB_CLIENT **)client, XTRUE));
#else
	return X_OK;
#endif //XDB_CALL_SUPPORTED
}

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_ClientRemove(XINFOCLIENT client)
{
    XDEBUG_DEFINE_FUNC(XINFO_ClientRemove)
#ifdef XDB_CALL_SUPPORTED
	return (XDB_ClientRemove(client));
#else
	return X_OK;
#endif //XDB_CALL_SUPPORTED
}

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_CursorAdd(XINFOCLIENT client, XINFOCURSOR *cursor)
{
    XDEBUG_DEFINE_FUNC(XINFO_CursorAdd)
	*cursor = (testCtlg*10);
	testCtlg++;
	return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_CursorRemove(XINFOCURSOR cursor)
{
    XDEBUG_DEFINE_FUNC(XINFO_CursorRemove)
#ifdef XDB_CALL_SUPPORTED
	return (XDB_CursorRemove(cursor));
#else
	return X_OK;
#endif //XDB_CALL_SUPPORTED
}

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_CursorGetClient(XINFOCURSOR cursor,
									  XINFOCLIENT *client)
{
    XDEBUG_DEFINE_FUNC(XINFO_CursorGetClient)
#ifdef XDB_CALL_SUPPORTED
	return (XDB_CursorGetClient(cursor, (XDB_CLIENT **)client));
#else
	return X_OK;
#endif //XDB_CALL_SUPPORTED
}

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_SetIndex(XINFOCURSOR cursor, XUSHORT index_id)
{
    XDEBUG_DEFINE_FUNC(XINFO_SetIndex)
#ifdef XDB_CALL_SUPPORTED
	return (XDB_CursorSetIndex (cursor, index_id));
#else
	return X_OK;
#endif //XDB_CALL_SUPPORTED
}

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_GetIndex(XINFOCURSOR cursor, XUSHORT *index_id)
{
    XDEBUG_DEFINE_FUNC(XINFO_GetIndex)
#ifdef XDB_CALL_SUPPORTED
	return (XDB_CursorGetIndex (cursor, index_id));
#else
	return X_OK;
#endif //XDB_CALL_SUPPORTED
}

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Close_Program_Handles(XINFOCURSOR	db_cursor)
{
    XDEBUG_DEFINE_FUNC(XINFO_Close_Program_Handles)

	return (X_OK);
}

/*===========================================================================*/
#ifndef SEM_DEBUG
PUBFUNC XSTATUS XINFO_Lock(
	XINFOCLIENT	client
)
#else
PUBFUNC XSTATUS DEBUG_XINFO_Lock(
		char		*File,
		XLONG		Line,
		XINFOCLIENT	client
)
#endif
{

    XDEBUG_DEFINE_FUNC(XINFO_Lock)

	XSTATUS		status = X_OK;

#ifndef SEM_DEBUG
	status = XDB_WriteLock (client);
#else
	status = DEBUG_XDB_WriteLock (File, Line, client);
#endif

#ifdef SEM_DEBUG
	SaveLockStat(File,Line,(XULONG)client,HandleNumLocks,7,0);
#endif
	//myprintf("\nIn function XINFO_Lock,retval=%d\n",status);
	return (status);
}

/*===========================================================================*/
#ifndef SEM_DEBUG
PUBFUNC XSTATUS XINFO_Unlock(
	XINFOCLIENT	client
)
#else
PUBFUNC XSTATUS DEBUG_XINFO_Unlock(
	char		*File,
	XLONG		Line,
	XINFOCLIENT	client
)
#endif
{
    XDEBUG_DEFINE_FUNC(XINFO_Unlock)

	XSTATUS		status = X_OK;

#ifndef SEM_DEBUG
	status = XDB_WriteUnlock (client);
#else
	status = DEBUG_XDB_WriteUnlock (File, Line, client);
#endif

#ifdef SEM_DEBUG
	SaveLockStat(File,Line,(XULONG)client,HandleNumLocks,7,0);
	XDEBUG_LOW_REPORT_1(0u, "retval=%d\n",status);
#endif
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_New_Program(XINFOCURSOR db_cursor,
								  XINFOPROGHANDLE *prog_handle)
{
    XDEBUG_DEFINE_FUNC(XINFO_New_Program)
	XSTATUS status = X_OK;
	return (status);
}

/*===========================================================================*/
XSTATUS XINFO_Get_Num_Items(XINFOCURSOR db_cursor,
							XULONG *num)
{
    XDEBUG_DEFINE_FUNC(XINFO_Get_Num_Items)

	XSTATUS				status = X_OK;
	XULONG sqliteNum  = 0;
#ifdef XDB_CALL_SUPPORTED
	status = XDB_IndexGetNumItems( XINFO_CURSOR, &num_items );
	*num = num_items;
#endif //XDB_CALL_SUPPORTED
	if( X_OK == status )
	{
		XCATALOG_SqliteGetNumItem(db_cursor,&sqliteNum);
		//myprintf("\nFrom XINFO_Get_Num_Items, xinfo told %d,sqlite told %d\n",num_items,sqliteNum);
	}
#ifndef XDB_CALL_SUPPORTED
	*num = sqliteNum;
#endif //XDB_CALL_SUPPORTED
	return (status);

}

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Get_Item(XINFOCURSOR db_cursor,
							   XINFOPROGHANDLE *prog_handle,
							   XULONG num)
{
    XDEBUG_DEFINE_FUNC(XINFO_Get_Item)

	XSTATUS status = X_OK;
	XSHORT sqlitePrgHndl = 0;
#ifdef XDB_CALL_SUPPORTED
	status = XDB_IndexSetItem(XINFO_CURSOR, (XUSHORT)num);

	if (!status)
		status = XDB_CursorGetRecord(XINFO_CURSOR, &rec_handle);

	if (!status)
		*prog_handle = rec_handle;

	FIX_PROG_HANDLE(prog_handle);
#endif //XDB_CALL_SUPPORTED
	if( X_OK == status )
	{
		status = XCATALOG_SqliteGetItem(db_cursor,&sqlitePrgHndl,num);
		//myprintf("\nFrom XINFO_Get_Item, xinfo told %d,sqlite told %d,num=%d\n",*prog_handle,sqlitePrgHndl,num);
		if( X_OK == status )
		{
			*prog_handle= sqlitePrgHndl;
		}
	}
	XDEBUG_HIGH_REPORT_2(0u, "retval=%d,*prog_handle=%d\n",status,*prog_handle);
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Free_Program_Handle(XINFOCURSOR db_cursor,
								  XINFOPROGHANDLE prog_handle)
{
    XDEBUG_DEFINE_FUNC(XINFO_Free_Program_Handle)

	return (X_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Delete(XCHAR *name)
{
    XDEBUG_DEFINE_FUNC(XINFO_Delete)
#ifdef XDB_CALL_SUPPORTED
	return (XDB_Delete(Tbl_init[TBL_XINFO].filename));
#else
	return (X_OK);
#endif //XDB_CALL_SUPPORTED
}

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Commit_Delete_Program(XINFOCURSOR db_cursor,
									XINFOPROGHANDLE prog_handle)
{
    XDEBUG_DEFINE_FUNC(XINFO_Commit_Delete_Program)

	XSTATUS status = X_OK;

	CHECK_PROG_HANDLE(prog_handle);
#ifdef XDB_CALL_SUPPORTED
	status = XDB_CursorSetRecord(XINFO_CURSOR, prog_handle);

	if(status == X_OK)
		status = XDB_FreeRec(XINFO_CURSOR);
#endif //XDB_CALL_SUPPORTED
	if( X_OK == status )
	{
		XDEBUG_LOW_REPORT_1(0u, "Let's delete the program from sqlite db id=%d\n",prog_handle);
		CATALOG_DeleteProgramFromSqlDb(prog_handle);
	}
	//myprintf("\nIn function XINFO_Commit_Delete_Program,retval=%d\n",status);
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Delete_Program(XINFOCURSOR db_cursor,
							 XINFOPROGHANDLE prog_handle)
{
    XDEBUG_DEFINE_FUNC(XINFO_Delete_Program)

	XSTATUS status = X_OK;
	XUCHAR	deleted = (XUCHAR)XTRUE;
	XBOOL	isPrimary = XFALSE;

	CHECK_PROG_HANDLE(prog_handle);
#ifdef XDB_CALL_SUPPORTED
	status = XDB_CursorSetRecord(XINFO_CURSOR, prog_handle);

	if(!status)
		status = XDB_GetSetProp(XINFO_CURSOR, XINFO_DELETED, 0, &deleted, 1, XTRUE);
#endif //XDB_CALL_SUPPORTED
	if( X_OK == status)
	{
		//myprintf("\nSetting deleted from XINFO_Delete_Program = %d\n",deleted);
		if( X_OK == CATALOG_SqliteIsPrimaryProperty(E_XCATALOG_PROP_INFO_DELETED,&isPrimary))
		{
			if( XTRUE == isPrimary )
			{
				CATALOG_SqliteSetNumPropFromRamTable(prog_handle,E_XCATALOG_PROP_INFO_DELETED,(XULONG)deleted);
			}
			else
			{
				CATALOG_UpdateSqlProperty(prog_handle,E_XCATALOG_PROP_INFO_DELETED,(XULONG)deleted);
			}
		}
		else
		{
			CATALOG_UpdateSqlProperty(prog_handle,E_XCATALOG_PROP_INFO_DELETED,(XULONG)deleted);
		}

		/* TODO: Empty If ..  */
		if(( XTRUE == CATALOG_IsCommitSort(E_XCATALOG_PROP_INFO_DELETED))||( XTRUE == CATALOG_IsCommitFilter(E_XCATALOG_PROP_INFO_DELETED)))
		{
			XDEBUG_LOW_REPORT_0(0u, "Calling CATALOG_RefreshCatalogueInformation from CATALOG_UpdateSqlProperty");
			//CATALOG_RefreshCatalogueInformation(prog_handle,E_XCATALOG_PROP_INFO_DELETED,E_COMMIT_CHANGE_SORT);
		}
	}
	//myprintf("\nIn function XINFO_Delete_Program,retval=%d\n",status);
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Undelete_Program(XINFOCURSOR db_cursor,
							   XINFOPROGHANDLE prog_handle)
{
    XDEBUG_DEFINE_FUNC(XINFO_Undelete_Program)

	XSTATUS status = X_OK;
	XUCHAR	deleted = 0;
	XBOOL	isPrimary = XFALSE;

	CHECK_PROG_HANDLE(prog_handle);
#ifdef XDB_CALL_SUPPORTED
	status = XDB_CursorSetRecord(XINFO_CURSOR, prog_handle);

	if(status == X_OK)
		status = XDB_GetSetProp(XINFO_CURSOR, XINFO_DELETED, 0, &deleted, 1, XTRUE);
#endif //XDB_CALL_SUPPORTED
	if( X_OK == status )
	{
		if( X_OK == CATALOG_SqliteIsPrimaryProperty(E_XCATALOG_PROP_INFO_DELETED,&isPrimary))
		{
			if( XTRUE == isPrimary )
			{
				CATALOG_SqliteSetNumPropFromRamTable(prog_handle,E_XCATALOG_PROP_INFO_DELETED,(XULONG)deleted);
			}
			else
			{
				CATALOG_UpdateSqlProperty(prog_handle,E_XCATALOG_PROP_INFO_DELETED,(XULONG)deleted);
			}
		}
		else
		{
			CATALOG_UpdateSqlProperty(prog_handle,E_XCATALOG_PROP_INFO_DELETED,(XULONG)deleted);
		}
		if(( XTRUE == CATALOG_IsCommitSort(E_XCATALOG_PROP_INFO_DELETED))||( XTRUE == CATALOG_IsCommitFilter(E_XCATALOG_PROP_INFO_DELETED)))
		{
			//myprintf("\nCalling CATALOG_RefreshCatalogueInformation from CATALOG_UpdateSqlProperty");
			//CATALOG_RefreshCatalogueInformation(prog_handle,E_XCATALOG_PROP_INFO_DELETED,E_COMMIT_CHANGE_SORT);
		}
	}
	//myprintf("\nIn function XINFO_Undelete_Program,retval=%d\n",status);
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Is_Delete(XINFOCURSOR db_cursor,
						XINFOPROGHANDLE prog_handle,
						XBOOL *val)
{
    XDEBUG_DEFINE_FUNC(XINFO_Is_Delete)

	XSTATUS status = X_OK;
	XUCHAR	deleted = 0;
	XULONG isDeleted = 0;

	CHECK_PROG_HANDLE(prog_handle);
#ifdef XDB_CALL_SUPPORTED
	status = XDB_CursorSetRecord(XINFO_CURSOR, prog_handle);

	if (status == X_OK)
		status = XINFO_GetDataPropByCursor(XINFO_CURSOR, XINFO_DELETED, 0, &deleted, 1);
#endif //XDB_CALL_SUPPORTED
	//isDeleted = deleted;
	//myprintf("\nCalling from XINFO_Is_Delete,deleted=%d\n",deleted);
	if( X_OK == CATALOG_SqliteGetNumPropFromRamTable(prog_handle,
					E_XCATALOG_PROP_INFO_DELETED,&isDeleted))
	{
		//myprintf("\nSuccesful in getting deleted for is deleted, values is %d\n",isDeleted);
		deleted = isDeleted;
	}
	else
	{
		status = W_CATALOG_NO_INDEX;
	}


	if (!status)
		*val = (deleted) ? XTRUE : XFALSE;
	//myprintf("\nIn function XINFO_Is_Delete,retval=%d\n",status);
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Simple_Refresh(XINFOCURSOR db_cursor)
{
    XDEBUG_DEFINE_FUNC(XINFO_Simple_Refresh)
#ifdef XDB_CALL_SUPPORTED
	return (XDB_IndexRefresh(XINFO_CURSOR));
#else
	return X_OK;
#endif //XDB_CALL_SUPPORTED
}

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Refresh(XINFOCURSOR db_cursor)
{
    XDEBUG_DEFINE_FUNC(XINFO_Refresh)
#ifdef XDB_CALL_SUPPORTED
	return (XINFO_Simple_Refresh(db_cursor));
#else
	return X_OK;
#endif //XDB_CALL_SUPPORTED
}

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Clever_Refresh(XINFOCURSOR db_cursor,
									 XINFOPROGHANDLE prog_handle,
									 XCHAR action)
{
    XDEBUG_DEFINE_FUNC(XINFO_Clever_Refresh)

	XSTATUS status = X_OK;

	CHECK_PROG_HANDLE(prog_handle);
#ifdef XDB_CALL_SUPPORTED
	status = XDB_CursorSetRecord(XINFO_CURSOR, prog_handle);

	if(status == X_OK)
		status = _XDB_IndexRepositionAll(XINFO_CURSOR);
#endif //XDB_CALL_SUPPORTED

	/*Currently I am doing it for delet and add, this is not good implementation
	  actually, and need to figure out a better way*/
	  if(( E_COMMIT_ADD == action )||( E_COMMIT_DEL == action ))
	  {
		  XDEBUG_HIGH_REPORT_0(0u, "CATALOG_RefreshCatalogueInformation from here");
		  /*Passing XCATALOG_PROP_ILLEGAL as an placehoder, the same function will
		  	be used to refresh catalogue even case of variable update, so property
		  	is required. NOw prop num is not required for add/delete*/
		  CATALOG_RefreshCatalogueInformation(prog_handle,XCATALOG_PROP_ILLEGAL,
		  									  action);
	  }
	//myprintf("\nIn function XINFO_Clever_Refresh,retval=%d\n",status);
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Clean_Filter(XINFOCURSOR db_cursor,
								   XBOOL f,
								   XBOOL s)
{
    XDEBUG_DEFINE_FUNC(XINFO_Clean_Filter)

	XSTATUS status = X_OK;
#ifdef XDB_CALL_SUPPORTED
	if (f)
		status = _XDB_IndexSetFilter(XINFO_CURSOR, NULL);

	if (!status && s)
		status = _XDB_IndexSetSort(XINFO_CURSOR, NULL);

	if (!status)
		status = XDB_IndexRefresh(XINFO_CURSOR);
#endif //XDB_CALL_SUPPORTED
	//myprintf("\nCalling CATALOG_RefreshCatalogueInfoOnFilterSortChange from XINFO_Clean_Filter\n");
	/*Now Sqlite Implementation,this is imcomplete implementation*/
	if(( XTRUE == f )&&( XTRUE == s ))
	{
		CATALOG_RefreshCatalogueInfoOnFilterSortChange(db_cursor,NULL,NULL);
	}
	//myprintf("\nIn function XINFO_Clean_Filter,retval=%d\n",status);
    return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Filter_Sort(XINFOCURSOR db_cursor,
								  filterFUNC filter,
								  sortFUNC sort)
{
    XDEBUG_DEFINE_FUNC(XINFO_Filter_Sort)

	XSTATUS status = X_OK;
#ifdef XDB_CALL_SUPPORTED
	status = _XDB_IndexSetFilter(XINFO_CURSOR, (XDB_FILTER) filter);

	if (!status)
		status = _XDB_IndexSetSort(XINFO_CURSOR, (XDB_SORT) sort);

	if (!status)
		status = XDB_IndexRefresh(XINFO_CURSOR);

	/*Now call sqlite function*/
	/*myprintf("\nCalling CATALOG_RefreshCatalogueInfoOnFilterSortChange from XINFO_Filter_Sort\n");
	CATALOG_RefreshCatalogueInfoOnFilterSortChange(db_cursor,filter,sort);*/
#endif //XDB_CALL_SUPPORTED
	//myprintf("\nIn function XINFO_Filter_Sort,retval=%d\n",status);
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Get_Filter_Sort(XINFOCURSOR db_cursor,
									  filterFUNC *filter,
									  sortFUNC *sort)
{
    XDEBUG_DEFINE_FUNC(XINFO_Get_Filter_Sort)

	XSTATUS status = X_OK;
#ifdef XDB_CALL_SUPPORTED
	if (filter)
	    status = _XDB_IndexGetFilter(XINFO_CURSOR, (XDB_FILTER *) filter);

	if (!status && sort)
	    status = _XDB_IndexGetSort(XINFO_CURSOR, (XDB_SORT *) sort);
#endif //XDB_CALL_SUPPORTED
	 if( X_OK == status )
	 {
		 CATALOG_GetFilterSortContextInfo(db_cursor,filter,sort);
	 }
	//myprintf("\nIn function XINFO_Get_Filter_Sort,retval=%d\n",status);
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Set_Filter_Sort(XINFOCURSOR db_cursor,
									  filterFUNC filter,
									  sortFUNC sort)
{
    XDEBUG_DEFINE_FUNC(XINFO_Set_Filter_Sort)

	XSTATUS status = X_OK;
#ifdef XDB_CALL_SUPPORTED
	status = _XDB_IndexSetFilter(XINFO_CURSOR, (XDB_FILTER) filter);

	if (!status)
		status = _XDB_IndexSetSort(XINFO_CURSOR, (XDB_SORT) sort);
#endif //XDB_CALL_SUPPORTED
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Is_Initialized(XINFOCURSOR db_cursor,
									 XINFOPROGHANDLE prog_handle,
									 XCATALOG_PROP xcat_prop_num,
									 XBOOL *what)
{
    XDEBUG_DEFINE_FUNC(XINFO_Is_Initialized)

	XSTATUS status = X_OK;
	*what = XTRUE;
	status = X_OK;
	return (status);
}

/*===========================================================================*/
XSTATUS XINFO_Find_By_Id(XINFOCURSOR db_cursor,
						 XINFOPROGHANDLE *prog_handle,
						 XPROGRAM_ID id)
{
    XDEBUG_DEFINE_FUNC(XINFO_Find_By_Id)
	XSTATUS		status = X_OK;
	XINFOPROGHANDLE sqliteprghndl = 0;
	if( X_OK == CATALOG_GetSqliteHndlFrmID((XSHORT *)&sqliteprghndl,id))
	{
	}
	*prog_handle = sqliteprghndl;
	return (status);
}

/*===========================================================================*/
XSTATUS XINFO_Get_Id(XINFOCURSOR db_cursor, XULONG *num)
{
    XDEBUG_DEFINE_FUNC(XINFO_Get_Id)
	XSTATUS				status = X_OK;
	XULONG sqliteData = 0;
	CATALOG_SqliteGetFilterData(db_cursor,&sqliteData);
#ifdef XDB_CALL_SUPPORTED
	status = _XDB_IndexGetUserdata(XINFO_CURSOR,(void **)num);
	myprintf("\nIn function XINFO_Get_Id, XINFO gave=%d,Sql gave %d\n",*num,sqliteData);
#else
	*num = sqliteData;
#endif //XDB_CALL_SUPPORTED
	//myprintf("\nIn function XINFO_Find_By_Id,retval=%d\n",status);
	return status;
}

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Set_Id(XINFOCURSOR db_cursor,XULONG num)
{
    XDEBUG_DEFINE_FUNC(XINFO_Set_Id)
	CATALOG_SqliteSetFilterData(db_cursor,num);
	return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Find_First(XINFOCURSOR db_cursor,
								 sortFUNC sort,
								 XINFOPROGHANDLE *rec_h)
{
    XDEBUG_DEFINE_FUNC(XINFO_Find_First)

	XSTATUS				status = X_OK;
	XSORT_FUNC_TYPE 	sort_type;
	XPROGHANDLE sqliteProgHandle = 0;

	// search through all filter items for the smallest
/* TODO: Error handling. Status returned is always OK now */
	if( X_OK == status )
	{
		if( X_OK == APPFUNC_GetTypeBySort(sort,&sort_type))
		{
			if( X_OK != CATALOG_FindEntryInRequestedOrder(db_cursor,sort,
												E_XCATALOG_SQLITE_FIND_FIRST,
												sort_type,0,
												&sqliteProgHandle) )
			{
				XDEBUG_WARNING_0(0u, "CATALOG_FindEntryInRequestedOrder is not ok.");
			}
		}
		else
		{
			XDEBUG_WARNING_0(0u, " APPFUNC_GetTypeBySort is not ok");
		}
	}
	else
	{
		XDEBUG_WARNING_0(0u, " status is not ok");
	}
#ifndef XDB_CALL_SUPPORTED
	*rec_h = sqliteProgHandle;
#endif //XDB_CALL_SUPPORTED
	return (status);
}

/*===========================================================================*/
XSTATUS XINFO_Find_Next(XINFOCURSOR db_cursor,
						sortFUNC sort,
						XINFOPROGHANDLE rec_old,
						XINFOPROGHANDLE *rec_new)
{
    XDEBUG_DEFINE_FUNC(XINFO_Find_Next)
	XSTATUS				status = X_OK;
	XSORT_FUNC_TYPE 	sort_type;
	XPROGHANDLE sqliteProgHandle = 0;

	CHECK_PROG_HANDLE(rec_old);

	// search through all filter items for the smallest
	// but only consider programs that are greater than rec_old
#ifdef XDB_CALL_SUPPORTED
	status = XDB_IndexGetNumItems(XINFO_CURSOR, &num);

	for (i=0; i<num && !status; i++) {

		status = XINFO_Get_Item(db_cursor, &prog_handle, i);

	// only consider programs that are greater than rec_old

		if (!status) {
			val = sort(db_cursor, prog_handle, rec_old);
			if (val <= 0)
				continue;
		}


		if (!found && !status) {
			*rec_new = prog_handle;
			found = XTRUE;
		} else {
			val = sort(db_cursor, prog_handle, *rec_new);
			if (val < 0) {
				*rec_new = prog_handle;
			}
		}
	}

	if (!found)
		status = XINFO_ERR_NO_SUCH_PROG;

	FIX_PROG_HANDLE(rec_new);
#endif//XDB_CALL_SUPPORTED
	if( X_OK == status )
	{
		if( X_OK == APPFUNC_GetTypeBySort(sort,&sort_type))
		{
			/* TODO: Empty if - remove when XDB_CALL_SUPPORTED is removed */
			if( X_OK == CATALOG_FindEntryInRequestedOrder(db_cursor,sort,
												E_XCATALOG_SQLITE_FIND_NEXT,
												sort_type,rec_old,
												&sqliteProgHandle) )
			{
				//myprintf("\nIN Function XINFO_Find_Next,XINFO gave=%d,Sqlite gave %d\n",*rec_new,sqliteProgHandle);
			}
		}
	}
#ifndef XDB_CALL_SUPPORTED
	*rec_new = sqliteProgHandle;
#endif //XDB_CALL_SUPPORTED
	//myprintf("\nIn function XINFO_Find_Next,retval=%d\n",status);
	return (status);
}

/*===========================================================================*/
XSTATUS XINFO_Find_Prev(XINFOCURSOR db_cursor,
						sortFUNC sort,
						XINFOPROGHANDLE rec_old,
						XINFOPROGHANDLE *rec_new)
{
    XDEBUG_DEFINE_FUNC(XINFO_Find_Prev)

	XSTATUS				status = X_OK;
	XSORT_FUNC_TYPE 	sort_type;
	XPROGHANDLE sqliteProgHandle = 0;

	CHECK_PROG_HANDLE(rec_old);
#ifdef XDB_CALL_SUPPORTED
	// search through all filter items for the smallest
	// but only consider programs that are greater than rec_old

	if(status == X_OK)
	{
		status = XDB_IndexGetNumItems(XINFO_CURSOR, &num);
	}

	for (i=0; i<num && status == X_OK; i++)
	{
		status = XINFO_Get_Item(db_cursor, &prog_handle, i);

	// only consider programs that are less than rec_old

		if (status == X_OK) {
			val = sort(db_cursor, prog_handle, rec_old);
			if (val >= 0)
				continue;
		}


		if (!found && !status) {
			*rec_new = prog_handle;
			found = XTRUE;
		} else {
			val = sort(db_cursor, prog_handle, *rec_new);
			if (val > 0) {
				*rec_new = prog_handle;
			}
		}
	}

	if (!found)
		status = XINFO_ERR_NO_SUCH_PROG;

	FIX_PROG_HANDLE(rec_new);
#endif//XDB_CALL_SUPPORTED
	if( X_OK == status )
	{
		if( X_OK == APPFUNC_GetTypeBySort(sort,&sort_type))
		{
		/* TODO: Empty if - remove when XDB_CALL_SUPPORTED is removed */
			if( X_OK == CATALOG_FindEntryInRequestedOrder(db_cursor,sort,
												E_XCATALOG_SQLITE_FIND_PREV,
												sort_type,rec_old,
												&sqliteProgHandle) )
			{
				//myprintf("\nIN Function XINFO_Find_Prev,XINFO gave=%d,Sqlite gave %d\n",*rec_new,sqliteProgHandle);
			}
		}
	}
#ifndef XDB_CALL_SUPPORTED
	*rec_new = sqliteProgHandle;
#endif //XDB_CALL_SUPPORTED
	//myprintf("\nIn function XINFO_Find_Prev,retval=%d\n",status);
	return (status);
}


/*===========================================================================*/
PUBFUNC XSTATUS XINFO_GetItemIndex(XINFOCURSOR db_cursor,
								   XINFOPROGHANDLE prog_handle,
								   XUSHORT* pIndex)
{
    XDEBUG_DEFINE_FUNC(XINFO_GetItemIndex)

	XSTATUS status = X_OK;
	XUSHORT sqliteIndex = 0;

	CHECK_PROG_HANDLE(prog_handle);
#ifdef XDB_CALL_SUPPORTED
	if (status == X_OK)
	{
		status = XDB_CursorSetRecord(XINFO_CURSOR, prog_handle);
	}

	if (status == X_OK)
	{
		status = XDB_IsAlloc(XINFO_CURSOR, &is_alloc);
	}

	if (status == X_OK && is_alloc)
	{
		status = XDB_IndexGetItem(XINFO_CURSOR, pIndex);
		if(status != X_OK)
		{
			status = XINFO_ERR_NO_SUCH_PROG;
		}
	}
	else if(status == X_OK)
	{
		status = XINFO_ERR_NO_SUCH_PROG;
	}
#endif //XDB_CALL_SUPPORTED
	/* TODO: Empty if - remove when XDB_CALL_SUPPORTED is removed */

	if( X_OK == CATALOG_GetSqliteItemIndex(db_cursor,prog_handle,
											&sqliteIndex))
	{
//		myprintf("\nIn XINFO_GetItemIndex,XINFO gave %d,Sqlite gave %d\n",prog_handle,sqliteIndex);
	}
#ifndef XDB_CALL_SUPPORTED
	*pIndex = sqliteIndex;
#endif //XDB_CALL_SUPPORTED
	//myprintf("\nIn function XINFO_GetItemIndex,retval=%d\n",status);
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_GetNextItem(XINFOCURSOR db_cursor,
								  XINFOPROGHANDLE prog_handle,
								  XINFOPROGHANDLE *pNext_prog_handle)
{
    XDEBUG_DEFINE_FUNC(XINFO_GetNextItem)

	XSTATUS status = X_OK;
	XSHORT sqlitePrgHndl = 0;

	CHECK_PROG_HANDLE(prog_handle);
	*pNext_prog_handle = XINFO_ILLEGAL_HANDLE;
#ifdef XDB_CALL_SUPPORTED
	if (status == X_OK)
	{
		status = XDB_CursorSetRecord(XINFO_CURSOR, prog_handle);
	}

	if (status == X_OK)
	{
		status = XDB_IsAlloc(XINFO_CURSOR, &is_alloc);
	}

	if (status == X_OK && is_alloc)
	{
		status = XDB_IndexSetNext(XINFO_CURSOR);

		if(status != X_OK)
		{
			status = XINFO_ERR_NO_SUCH_PROG;
		}
	}
	else if(status == X_OK)
	{
		status = XINFO_ERR_NO_SUCH_PROG;
	}

	if (status == X_OK)
	{
		status = XDB_CursorGetRecord(XINFO_CURSOR, &rec_handle);
	}

	if (status == X_OK)
	{
		*pNext_prog_handle = rec_handle;
	}
#endif //XDB_CALL_SUPPORTED
	/* TODO: Empty if - remove when XDB_CALL_SUPPORTED is removed */

	if( X_OK == XCATALOG_SqliteGetNextPrevItem(db_cursor,prog_handle,
											XTRUE,&sqlitePrgHndl))
	{
//		myprintf("\nIn XINFO_GetNextItem,XINFO gave %d,Sqlite gave %d\n",*pNext_prog_handle,sqlitePrgHndl);
	}
#ifndef XDB_CALL_SUPPORTED
	*pNext_prog_handle = sqlitePrgHndl;
#endif //XDB_CALL_SUPPORTED
	//myprintf("\nIn function XINFO_GetNextItem,retval=%d\n",status);
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_GetPrevItem(XINFOCURSOR db_cursor,
								  XINFOPROGHANDLE prog_handle,
								  XINFOPROGHANDLE *pNext_prog_handle)
{
    XDEBUG_DEFINE_FUNC(XINFO_GetPrevItem)

	XSTATUS status = X_OK;
	XSHORT sqlitePrgHndl = 0;

	CHECK_PROG_HANDLE(prog_handle);
	*pNext_prog_handle = XINFO_ILLEGAL_HANDLE;


	if( X_OK == XCATALOG_SqliteGetNextPrevItem(db_cursor,prog_handle,
												XFALSE,&sqlitePrgHndl))
	{
//		myprintf("\nIn XINFO_GetPrevItem,XINFO gave %d,Sqlite gave %d\n",*pNext_prog_handle,sqlitePrgHndl);
	}
#ifndef XDB_CALL_SUPPORTED
	*pNext_prog_handle = sqlitePrgHndl;
#endif //XDB_CALL_SUPPORTED
	//myprintf("\nIn function XINFO_GetPrevItem,retval=%d\n",status);
	return (status);
}


/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Get_Prop_Len(XINFOCURSOR	db_cursor,
								   XCATALOG_PROP xcat_prop_num,
								   XUSHORT	*prop_max_len,
								   XDB_PROP_FLAGS *prop_flags)
{
    XDEBUG_DEFINE_FUNC(XINFO_Get_Prop_Len)

	XSTATUS status = X_OK;
	XINFO_PROP xinfo_prop_num;
	XUCHAR bit = XINFO_ILLEGAL_BOOL_BIT;

	status = XINFO_ConvertProperty(xcat_prop_num,&xinfo_prop_num,&bit);

	if (status == X_OK)
	{
		status=XINFO_Get_Prop_Len_Internal(db_cursor,xinfo_prop_num,
			prop_max_len, prop_flags);
	}
//	myprintf("\nIn function XINFO_Get_Prop_Len,retval=%d\n",status);
	return status;
}

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Read_Prop_Num(XINFOCURSOR db_cursor,
									XINFOPROGHANDLE prog_handle,
									XCATALOG_PROP xcat_prop_num,
									XULONG *val)
{
    XDEBUG_DEFINE_FUNC(XINFO_Read_Prop_Num)

	XSTATUS status = X_OK;
	XBOOL		isPrimary = XFALSE;
	XULONG tempVal=0;
	XPROP_TYPE prop_type=E_XPROP_TYPE_UNDEF;
	XUSHORT prop_size =0;
	if (status == X_OK)
	{
		if( X_OK == CATALOG_SqliteIsPrimaryProperty(xcat_prop_num,&isPrimary))
		{
			 if( XTRUE == isPrimary )
			 {

				    if( X_OK != CATALOG_SqliteGetNumPropFromRamTable(prog_handle,
												xcat_prop_num,&tempVal))


				    {
					        return W_CATALOG_NO_INDEX;

				    }


			}
    		else
			{
				if( X_OK != XCATALOG_GetSqlitePropNumberValue(prog_handle,
															xcat_prop_num,&tempVal))

				{
					return W_CATALOG_NO_INDEX;
				}
			}

	    }



	   status = XCATALOG_GetPropertyInfo(db_cursor,xcat_prop_num , &prop_size, &prop_type);

	  if (prop_type ==E_XPROP_TYPE_UCHAR  || prop_type ==E_XPROP_TYPE_CHAR )
	  {

 	     *((XUCHAR*)val)=(XUCHAR)tempVal;
	  }
	  else
	  {

		 if (prop_type ==E_XPROP_TYPE_USHORT	|| prop_type ==E_XPROP_TYPE_SHORT ){
			*((XUSHORT*)val)=(XUSHORT)tempVal;
		 }
		 else
		 {
			*val = tempVal;
		 }


	  }

    }
	return status;
}

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Read_Prop_Num2(XINFOCURSOR db_cursor,
							 XINFOPROGHANDLE prog_handle,
							 XCATALOG_PROP xcat_prop_num,
							 XULONG *val)
{
    XDEBUG_DEFINE_FUNC(XINFO_Read_Prop_Num2)

	XSTATUS status = X_OK;

#ifdef XDB_CALL_SUPPORTED
	status=XINFO_ConvertProperty(xcat_prop_num,&xinfo_prop_num,&bit);

	/* bit should be uninitialized for numeric properties */
	XINFO_DebugValidateIllegalBit(bit,xcat_prop_num);

	if (status == X_OK)
	{
		status=XINFO_Read_Prop_Num_Internal(db_cursor,prog_handle,
			xinfo_prop_num,val,XTRUE);
		if( X_OK == status )
		{
/* TODO remove the if-defed block after dec / int complete */
#ifdef XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
			if( E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY == xcat_prop_num )
			{
		//		myprintf("\nEXT_FLAGS_TEMPORARY from XINFO_Read_Prop_Num2 is %d\n", *val);
			}
#endif
		}
#ifdef XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
		else
		{
			XDEBUG_WARNING_1(0u, "Status = %d is not ok here", status);
		}
#endif
	}
#endif //XDB_CALL_SUPPORTED
	//myprintf("\nIn function XINFO_Read_Prop_Num2,retval=%d\n",status);
	return status;
}

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Write_Prop_Num(XINFOCURSOR db_cursor,
									 XINFOPROGHANDLE prog_handle,
									 XCATALOG_PROP xcat_prop_num,
									 XULONG val)
{
    XDEBUG_DEFINE_FUNC(XINFO_Write_Prop_Num)

	XSTATUS		status = X_OK;
	XBOOL		isPrimary = XFALSE;

#ifdef XDB_CALL_SUPPORTED
	status=XINFO_ConvertProperty(xcat_prop_num,&xinfo_prop_num,&bit);

	/* bit should be uninitialized for numeric properties */
	XINFO_DebugValidateIllegalBit(bit,xcat_prop_num);
#endif

	if (status == X_OK)
	{
#ifdef XDB_CALL_SUPPORTED
		status = XINFO_Write_Prop_Num_Internal(db_cursor, prog_handle,
			xinfo_prop_num,	val);
#endif //XDB_CALL_SUPPORTED

	/* TODO remove the if-defed block after dec / int complete */
#ifdef XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
		if( E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY == xcat_prop_num )
		{
		//	myprintf("\nEXT_FLAGS_TEMPORARY written in XINFO_Write_Prop_Num is %d\n",val);
		}
#endif
		if( X_OK == CATALOG_SqliteIsPrimaryProperty(xcat_prop_num,&isPrimary))
		{
			if( XTRUE == isPrimary )
			{
				CATALOG_SqliteSetNumPropFromRamTable(prog_handle,xcat_prop_num,val);
			}
			else
			{
				CATALOG_UpdateSqlProperty(prog_handle,xcat_prop_num,val);
			}
		}
		else
		{
			CATALOG_UpdateSqlProperty(prog_handle,xcat_prop_num,val);
		}
		/* TODO: remove empty if - if there is no need to call refresh here */
		if(( XTRUE == CATALOG_IsCommitSort(xcat_prop_num))||( XTRUE == CATALOG_IsCommitFilter(xcat_prop_num)))
		{
			//myprintf("\nCalling CATALOG_RefreshCatalogueInformation from CATALOG_UpdateSqlProperty");
			//CATALOG_RefreshCatalogueInformation(prog_handle,xcat_prop_num,E_COMMIT_CHANGE_SORT);
		}
	}
	//myprintf("\nIn function XINFO_Write_Prop_Num,retval=%d\n",status);
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Read_Prop_Str(XINFOCURSOR db_cursor,
									XINFOPROGHANDLE prog_handle,
									XCATALOG_PROP xcat_prop_num,
									XUCHAR *str)
{
    XDEBUG_DEFINE_FUNC(XINFO_Read_Prop_Str)

	XSTATUS status =  X_OK;
	XBOOL isPrimary = XFALSE;

	if (status == X_OK)
	{
		if( X_OK == CATALOG_SqliteIsPrimaryProperty(xcat_prop_num,&isPrimary))
		{
			if( XTRUE == isPrimary )
			{
				CATALOG_SqliteGetStringPropFromRamTable(prog_handle,xcat_prop_num,
														str);
			}
			else
			{
				XCATALOG_GetSqlitePropStringValue(prog_handle,xcat_prop_num,
														str);
			}
		}
	}
	return status;
}

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Write_Prop_Str(XINFOCURSOR db_cursor,
									 XINFOPROGHANDLE prog_handle,
									 XCATALOG_PROP xcat_prop_num,
									 XUCHAR *str)
{
    XDEBUG_DEFINE_FUNC(XINFO_Write_Prop_Str)

	XSTATUS		status = X_OK;
	XBOOL isPrimary = XFALSE;
	XINFO_PROP xinfo_prop_num;

	if (status == X_OK)
	{
		if( X_OK == CATALOG_SqliteIsPrimaryProperty(xcat_prop_num,&isPrimary))
		{
			if( XTRUE == isPrimary )
			{
				CATALOG_SqliteSetStringToRamTable(prog_handle,xcat_prop_num,
														str);
			}
			else
			{
				CATALOG_UpdateSqlStringProperty(prog_handle,xcat_prop_num,str);
			}
		}
		else
		{
			CATALOG_UpdateSqlStringProperty(prog_handle,xinfo_prop_num,str);
		}
	}
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Read_Prop_Data(XINFOCURSOR db_cursor,
							 XINFOPROGHANDLE prog_handle,
							 XCATALOG_PROP xcat_prop_num,
							 XDATA *val)
{
    XDEBUG_DEFINE_FUNC(XINFO_Read_Prop_Data)

	XSTATUS			status = X_OK;
	XBOOL isPrimary = XFALSE;

	if (status == X_OK)
	{
		if( X_OK == CATALOG_SqliteIsPrimaryProperty(xcat_prop_num,&isPrimary))
		{
			if( XTRUE == isPrimary )
			{
				XCATALOG_GetSqlitePropDataFromRAMTable(prog_handle,
														xcat_prop_num,
												      val);
			}
			else
			{
				XCATALOG_GetSqlitePropDataValue(prog_handle,xcat_prop_num,
												val);
			}
		}
	}
	//myprintf("\nIn function XINFO_Read_Prop_Data,retval=%d\n",status);
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Read_Prop_XI64(XINFOCURSOR db_cursor,
									 XINFOPROGHANDLE prog_handle,
									 XCATALOG_PROP xcat_prop_num,
									 XI64 *val)
{
	XDEBUG_DEFINE_FUNC(XINFO_Read_Prop_XI64)

	XSTATUS			status = X_OK;
	XULONG  sqliteVallow = 0;
	XLONG   sqliteValHigh = 0;

	if (status == X_OK)
	{
		XI64GetLong(val,&sqliteValHigh,&sqliteVallow);
		status = XINFO_Read_Prop_Num(db_cursor,prog_handle,xcat_prop_num,&sqliteVallow);
		if( X_OK == status )
		{
			XI64SetLong(val,sqliteValHigh,sqliteVallow);
		}
	}
	return (status);
}
/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Write_Prop_Data(XINFOCURSOR db_cursor,
									  XINFOPROGHANDLE prog_handle,
									  XCATALOG_PROP xcat_prop_num,
									  XDATA *val)
{
    XDEBUG_DEFINE_FUNC(XINFO_Write_Prop_Data)

	XSTATUS			status = X_OK;
	XBOOL isPrimary = XFALSE;

	if (status == X_OK)
	{
		if( X_OK == CATALOG_SqliteIsPrimaryProperty(xcat_prop_num,&isPrimary))
		{
			if( XTRUE == isPrimary )
			{
				CATALOG_SqliteSetBlobToRamTable(prog_handle,xcat_prop_num,
												val);
			}
			else
				{
				CATALOG_UpdateSqlBlobProperty(prog_handle, xcat_prop_num,val);
			}
		}
		else
		{
			CATALOG_UpdateSqlBlobProperty(prog_handle, xcat_prop_num,val);
		}
	}
//TODO: empty if - remove after dev / int complete
	if(( XTRUE == CATALOG_IsCommitSort(xcat_prop_num))||( XTRUE == CATALOG_IsCommitFilter(xcat_prop_num)))
	{
	}
	return (status);
}
/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Write_Prop_XI64(XINFOCURSOR db_cursor,
									  XINFOPROGHANDLE prog_handle,
									  XCATALOG_PROP xcat_prop_num,
									  XI64*	val)
{
	XDEBUG_DEFINE_FUNC(XINFO_Write_Prop_XI64)

	XSTATUS			status = X_OK;
	XULONG  		sqliteVallow = 0;
	XLONG  			sqliteValHigh = 0;
	if (status == X_OK)
	{
		XI64GetLong(val,&sqliteValHigh,&sqliteVallow);
		status = XINFO_Write_Prop_Num(db_cursor,prog_handle,xcat_prop_num,sqliteVallow);
	}
	return (status);
}
/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Read_Prop_Bool(XINFOCURSOR db_cursor,
									 XINFOPROGHANDLE prog_handle,
									 XCATALOG_PROP	xcat_prop_num,
									 XBOOL *val)
{
    XDEBUG_DEFINE_FUNC(XINFO_Read_Prop_Bool)
	XSTATUS	status = X_OK;
	XBOOL isPrimary = XFALSE;
	XULONG sqliteVal = 0;

	if (status == X_OK)
	{
		if( X_OK == CATALOG_SqliteIsPrimaryProperty(xcat_prop_num,&isPrimary))
		{
			if( XTRUE == isPrimary )
			{
				sqliteVal = (*val);
				if( X_OK == CATALOG_SqliteGetNumPropFromRamTable(prog_handle,
														xcat_prop_num,&sqliteVal))
				{
					*val = (XBOOL)sqliteVal;
				}
				else
				{
					return W_CATALOG_NO_INDEX;
				}
			}
			else
			{
				sqliteVal = (*val);
				if( X_OK == XCATALOG_GetSqlitePropNumberValue(prog_handle,
														xcat_prop_num,&sqliteVal))
				{
					*val = (XBOOL)sqliteVal;
				}
			}
		}
	}
	//myprintf("\nIn function XINFO_Read_Prop_Bool,retval=%d\n",status);
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Write_Prop_Bool(XINFOCURSOR db_cursor,
							  XINFOPROGHANDLE prog_handle,
							  XCATALOG_PROP xcat_prop_num,
							  XBOOL	val)
{
    XDEBUG_DEFINE_FUNC(XINFO_Write_Prop_Bool)

	XSTATUS status = X_OK;
	XBOOL isPrimary = XFALSE;

	if( X_OK == CATALOG_SqliteIsPrimaryProperty(xcat_prop_num,&isPrimary))
	{
		if( XTRUE == isPrimary )
		{
			CATALOG_SqliteSetNumPropFromRamTable(prog_handle,xcat_prop_num,val);
		}
		else
		{
			CATALOG_UpdateSqlProperty(prog_handle,xcat_prop_num,val);
		}
	}
	else
	{
		CATALOG_UpdateSqlProperty(prog_handle,xcat_prop_num,val);
	}
	//TODO: empty if - remove after dev / int complete
	if(( XTRUE == CATALOG_IsCommitSort(xcat_prop_num))||( XTRUE == CATALOG_IsCommitFilter(xcat_prop_num)))
	{
	//			myprintf("\nCalling CATALOG_RefreshCatalogueInformation from CATALOG_UpdateSqlProperty");
		//CATALOG_RefreshCatalogueInformation(prog_handle,xcat_prop_num,E_COMMIT_CHANGE_SORT);
	}
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Disk_Write(XINFOCURSOR db_cursor)
{
    XDEBUG_DEFINE_FUNC(XINFO_Disk_Write)

	//!! Why is this being called explicitly?
	//!!! problem re: who is supposed to lock. caller or this function

	return X_OK;
	//return XDB_Flush(XINFO_CURSOR);
}

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Skip_Point_Num(XINFOCURSOR db_cursor,
									 XINFOPROGHANDLE prog_handle,
									 XLONG *num)
{
    XDEBUG_DEFINE_FUNC(XINFO_Skip_Point_Num)
	XSTATUS status = X_OK;

	CHECK_PROG_HANDLE(prog_handle);
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Skip_Point_Get(XINFOCURSOR db_cursor,
									 XINFOPROGHANDLE prog_handle,
									 XULONG indx,
									 XDURATION *dur)
{
    XDEBUG_DEFINE_FUNC(XINFO_Skip_Point_Get)

	XSTATUS status = X_OK;

	CHECK_PROG_HANDLE(prog_handle);
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Skip_Point_Remove(XINFOCURSOR db_cursor,
										XINFOPROGHANDLE prog_handle,
										XLONG indx)
{
    XDEBUG_DEFINE_FUNC(XINFO_Skip_Point_Remove)

	XSTATUS status = X_OK;

	CHECK_PROG_HANDLE(prog_handle);
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Skip_Point_Add(XINFOCURSOR db_cursor,
									 XINFOPROGHANDLE prog_handle,
									 XDURATION current)
{
    XDEBUG_DEFINE_FUNC(XINFO_Skip_Point_Add)

	XSTATUS status = X_OK;
	CHECK_PROG_HANDLE(prog_handle);
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Skip_Point_Get_Next(XINFOCURSOR db_cursor,
										  XINFOPROGHANDLE prog_handle,
										  XULONG current,// !!should have been XDURATION
										  XULONG *offset,// !!should have been XDURATION
										  XLONG	*indx)
{
    XDEBUG_DEFINE_FUNC(XINFO_Skip_Point_Get_Next)
	XSTATUS status = X_OK;
	CHECK_PROG_HANDLE(prog_handle);
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Skip_Point_Get_Previous(XINFOCURSOR db_cursor,
											  XINFOPROGHANDLE prog_handle,
											  XULONG current,// !!should have been XDURATION
											  XULONG *offset,// !!should have been XDURATION
											  XLONG *indx)
{
    XDEBUG_DEFINE_FUNC(XINFO_Skip_Point_Get_Previous)


	XSTATUS status = X_OK;


	CHECK_PROG_HANDLE(prog_handle);

	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_GetPropInfo(XINFOCURSOR	db_cursor,
								  XCATALOG_PROP xcat_prop_num,
								  XUSHORT	*prop_max_len,
								  XPROP_TYPE *prop_type){

	XDEBUG_DEFINE_FUNC(XINFO_GetPropInfo)

	XSTATUS stat = X_OK;
	XINFO_PROP xinfo_prop_num;
	XUCHAR bit = XINFO_ILLEGAL_BOOL_BIT;
	XDB_PROP_FLAGS prop_flags = (XDB_PROP_FLAGS)0;


	*prop_type = E_XPROP_TYPE_UNDEF;
	stat = XINFO_ConvertProperty(xcat_prop_num,&xinfo_prop_num,&bit);

	if (stat == X_OK) {
        stat = XINFO_Get_Prop_Len_Internal(db_cursor, xinfo_prop_num, prop_max_len, &prop_flags);
    }
	if (stat == X_OK) {
		if (bit != XINFO_ILLEGAL_BOOL_BIT) {
			*prop_type = E_XPROP_TYPE_BOOLEAN;
			*prop_max_len = 1;
		}
        else if (XDB_PROP_FLAGS_BASE_TYPE(prop_flags) == XDB_PROP_CHAR) {
			if (prop_flags & XDB_PROP_STRING)
				*prop_type = E_XPROP_TYPE_STRING;
			else
				*prop_type = E_XPROP_TYPE_CHAR;
        }
        else if (XDB_PROP_FLAGS_BASE_TYPE(prop_flags) == XDB_PROP_UCHAR) {
            if (prop_flags & XDB_PROP_STRING)
				*prop_type = E_XPROP_TYPE_STRING;
			else
				*prop_type = E_XPROP_TYPE_UCHAR;
        }
        else if (XDB_PROP_FLAGS_BASE_TYPE(prop_flags) == XDB_PROP_SHORT) {
            *prop_type = E_XPROP_TYPE_SHORT;
        }
        else if (XDB_PROP_FLAGS_BASE_TYPE(prop_flags) == XDB_PROP_USHORT) {
            *prop_type = E_XPROP_TYPE_USHORT;
        }
        else if (XDB_PROP_FLAGS_BASE_TYPE(prop_flags) == XDB_PROP_LONG) {
            *prop_type = E_XPROP_TYPE_LONG;
        }
        else if (XDB_PROP_FLAGS_BASE_TYPE(prop_flags) == XDB_PROP_ULONG) {
            *prop_type = E_XPROP_TYPE_ULONG;
        }
    }
	//myprintf("\nIn function XINFO_GetPropInfo,retval=%d\n",stat);
	return stat;

}
/*===========================================================================*/
PUBFUNC XSTATUS XINFO_IsRecordAvailable(XINFOCURSOR db_cursor,
								        XINFOPROGHANDLE prog_handle,
                                        XBOOL* pPrim_data_is_available,
                                        XBOOL* pSec_data_is_available)
{
    XDEBUG_DEFINE_FUNC(XINFO_IsRecordAvailable)

	XSTATUS status = X_OK;

    CHECK_PROG_HANDLE(prog_handle);
	*pPrim_data_is_available = XTRUE;
	*pSec_data_is_available = XTRUE;
	//myprintf("\nIn function XINFO_IsRecordAvailable,retval=%d\n",status);
    return status;

}

/*---------------------------------------------------------------------------*/
/*		Internal functions uses XCATALOG_PROP to get or set properties			 */
/*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XINFO_Is_Initialized_Internal(XINFOCURSOR db_cursor,
											  XINFOPROGHANDLE prog_handle,
											  XINFO_PROP xinfo_prop_num,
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
    XDEBUG_DEFINE_FUNC(XINFO_Is_Initialized_Internal)

	XSTATUS status = X_OK;

	CHECK_PROG_HANDLE(prog_handle);
	*what = XTRUE;
	return (status);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XINFO_Get_Prop_Len_Internal(XINFOCURSOR	db_cursor,
											XINFO_PROP xinfo_prop_num,
											XUSHORT	*prop_max_len,
											XDB_PROP_FLAGS *prop_flags)
/*!<
  \Description: Get property length and flags
  \Parameters:
      \- db_cursor :
      \- xinfo_prop_num :
      \- prop_max_len :
      \- prop_flags :
  \Returns:		X_OK if successful,
				failure status if not
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XINFO_Get_Prop_Len_Internal)

	XSTATUS status = X_OK;

	XUSHORT sqliteLength = 0;
	XDB_PROP_FLAGS sqliteFlgs = 0;
	// Some more hokey engine1 support !!
	// XINFO_FLAGS neeeded to be extended to 32 bits from the original 16
	if (xinfo_prop_num == XINFO_FLAGS)
	{
		*prop_max_len = 1;
		*prop_flags = XINFO_PRIME_UL;
		return (X_OK);
	}

	if( X_OK == XINFO_Sqlite_Get_Prop_Len_Internal(xinfo_prop_num,&sqliteLength,&sqliteFlgs))
	{
		//myprintf("\nIn XINFO_Get_Prop_Len_Internal,XINFO gave len=%d,flgs=%d\n",*prop_max_len,*prop_flags);
		//myprintf("\nIn XINFO_Get_Prop_Len_Internal,Sqlite gave len=%d,flgs=%d\n",sqliteLength,sqliteFlgs);
	}

	*prop_max_len = sqliteLength;
	*prop_flags = sqliteFlgs;
	//myprintf("\nIn function XINFO_Get_Prop_Len_Internal,retval=%d\n",status);
	return status;
}


PRVFUNC XSTATUS XINFO_Sqlite_Get_Prop_Len_Internal(XINFO_PROP xinfo_prop_num,
												   XUSHORT	*prop_max_len,
												   XDB_PROP_FLAGS *prop_flags)
{
	XDEBUG_DEFINE_FUNC(XINFO_Sqlite_Get_Prop_Len_Internal)
	XUSHORT counter = 0;
	XUSHORT MaxNum = (sizeof(XTV_PROJECT_XINFO_Props)/sizeof(XTV_PROJECT_XINFO_Props[0]));
	XUCHAR isFound = 0;
	if(( NULL == prop_max_len )||( NULL == prop_flags ))
	{
		XDEBUG_ERROR_0(0u, "Failed in XINFO_Sqlite_Get_Prop_Len_Internal");
		return X_ERROR;
	}

	for( counter = 0; counter < MaxNum;counter++)
	{
		if( XTV_PROJECT_XINFO_Props[counter].id == xinfo_prop_num )
		{
			isFound = 1;
			break;
		}
	}

	if( 1 == isFound )
	{
		*prop_max_len = XTV_PROJECT_XINFO_Props[counter].maxlen;
		*prop_flags = XTV_PROJECT_XINFO_Props[counter].flags;
	}
	return X_OK;

}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XINFO_Read_Prop_Num_Internal(XINFOCURSOR db_cursor,
											 XINFOPROGHANDLE prog_handle,
											 XINFO_PROP xinfo_prop_num,
											 XULONG *val,
											 XBOOL use_longs)
/*!<
  \Description: reads the number property from the Data Base
  \Parameters:
      \- db_cursor :
      \- prog_handle :
      \- xinfo_prop_num :
      \- val :
      \- use_longs :
  \Returns:		X_OK if successful,
				failure status if not
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XINFO_Read_Prop_Num_Internal)

	XSTATUS			status = X_OK;

	CHECK_PROG_HANDLE(prog_handle);
	return (status);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XINFO_Write_Prop_Num_Internal(XINFOCURSOR db_cursor,
											  XINFOPROGHANDLE prog_handle,
											  XINFO_PROP xinfo_prop_num,
											  XULONG val)
/*!<
  \Description: This function writes the number property
  \Parameters:
      \- db_cursor :
      \- prog_handle :
      \- xinfo_prop_num :
      \- val :
  \Returns:		X_OK if successful,
				failure status if not
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XINFO__Write_Prop_Num_Internal)

	XSTATUS		status = X_OK;

	CHECK_PROG_HANDLE(prog_handle);
	return (status);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XINFO_Read_Prop_Str_Internal(XINFOCURSOR db_cursor,
											 XINFOPROGHANDLE prog_handle,
											 XINFO_PROP xinfo_prop_num,
											 XUCHAR *str)
/*!<
  \Description: This function reads the string property
  \Parameters:
      \- db_cursor :
      \- prog_handle :
      \- xinfo_prop_num :
      \- str :
  \Returns:		X_OK if successful,
				failure status if not
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XINFO_Read_Prop_Str_Internal)

	XSTATUS status = X_OK;

	CHECK_PROG_HANDLE(prog_handle);

//!!! Application bug workaround. To be fixed.
	if (xinfo_prop_num == XINFO_CA_SERV_DATA_LENGTH) {
		XDEBUG_ASSERT_ZERO("Numeric property in Read property string!");
	}
//!!! END workaround
	return (status);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XINFO_Write_Prop_Str_Internal(XINFOCURSOR db_cursor,
											  XINFOPROGHANDLE prog_handle,
											  XINFO_PROP xinfo_prop_num,
											  XUCHAR *str)
/*!<
  \Description: This function writes the string property
  \Parameters:
      \- db_cursor :
      \- prog_handle :
      \- xinfo_prop_num :
      \- str :
  \Returns:		X_OK if successful,
				failure status if not
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XINFO_Write_Prop_Str_Internal)

	XSTATUS		status = X_OK;

	CHECK_PROG_HANDLE(prog_handle);
	return (status);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XINFO_Read_Prop_Data_Internal(XINFOCURSOR db_cursor,
											  XINFOPROGHANDLE prog_handle,
											  XINFO_PROP xinfo_prop_num,
											  XDATA *val)
/*!<
  \Description: reads the data property from the Data Base
  \Parameters:
      \- db_cursor :
      \- prog_handle :
      \- xinfo_prop_num :
      \- val :
  \Returns:		X_OK if successful,
				failure status if not
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XINFO_Read_Prop_Data_Internal)

	XSTATUS			status = X_OK;

	CHECK_PROG_HANDLE(prog_handle);
	return (status);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XINFO_Read_Prop_XI64_Internal(XINFOCURSOR db_cursor,
											  XINFOPROGHANDLE prog_handle,
											  XINFO_PROP xinfo_prop_num,
											  XI64 *val)
/*!<
  \Description: reads the XI64 property from the Data Base
  \Parameters:
      \- db_cursor :
      \- prog_handle :
      \- xinfo_prop_num :
      \- val :
  \Returns:		X_OK if successful,
				failure status if not
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XINFO_Read_Prop_XI64_Internal)

	XSTATUS			status = X_OK;
	XBOOL			is_alloc;
	XUSHORT			max_prop_len;
	XDB_PROP_FLAGS	prop_flags;
	XULONG			val_array[2]; /*array to get the 2 XI64 longs from DB */

	CHECK_PROG_HANDLE(prog_handle);

	status = XDB_CursorSetRecord(XINFO_CURSOR, prog_handle);

	if (status == X_OK) {
		status = XDB_IsAlloc(XINFO_CURSOR, &is_alloc);
	}

	if (status == X_OK && is_alloc)
	{
		status=XINFO_Get_Prop_Len_Internal(db_cursor,xinfo_prop_num,&max_prop_len,&prop_flags);

		/* For XI64 property- make sure it's a XULONG with size 2 */
		if ((status == X_OK) &&  !(prop_flags & XDB_PROP_ULONG) && (max_prop_len != 2) ) {
			XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG,
				"XI64 property prop_flags should be XULONG and size = 2, xinfo_prop_num = %d",xinfo_prop_num);
			XDEBUG_ASSERT_ZERO("XI64 property prop_flags should be XULONG and size = 2");
			status = XSTATUS_PARAM_ERROR;
		}

		if (status == X_OK)
		{
			status = XINFO_GetDataPropByCursor(db_cursor,xinfo_prop_num,0,val_array,2);
			XI64SetLong(val, (XLONG)val_array[0], val_array[1]);

		}
	}
	else
	{
		status = XINFO_ERR_NO_SUCH_PROG;
	}

//	myprintf("\nIn function XINFO_Read_Prop_XI64_Internal,retval=%d\n",status);
	return (status);
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XINFO_Write_Prop_Data_Internal(XINFOCURSOR db_cursor,
											   XINFOPROGHANDLE prog_handle,
											   XINFO_PROP xinfo_prop_num,
											   XDATA *val)
/*!<
  \Description: This function writes the number property
  \Parameters:
      \- db_cursor :
      \- prog_handle :
      \- xinfo_prop_num :
      \- val :
  \Returns:		X_OK if successful,
				failure status if not
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XINFO_Write_Prop_Data_Internal)

	XSTATUS			status = X_OK;;

	CHECK_PROG_HANDLE(prog_handle);
	return (status);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XINFO_Write_Prop_XI64_Internal(XINFOCURSOR db_cursor,
											   XINFOPROGHANDLE prog_handle,
											   XINFO_PROP xinfo_prop_num,
											   XI64*	val)
/*!<
  \Description: This function writes the XI64 property
  \Parameters:
      \- db_cursor :
      \- prog_handle :
      \- xinfo_prop_num :
      \- val :
  \Returns:		X_OK if successful,
				failure status if not
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XINFO_Write_Prop_XI64_Internal)

	XSTATUS			status = X_OK;

	CHECK_PROG_HANDLE(prog_handle);
	return (status);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XINFO_Read_Prop_Bool_Internal(XINFOCURSOR db_cursor,
											  XINFOPROGHANDLE prog_handle,
											  XINFO_PROP xinfo_prop_num,
											  XUCHAR bit,
											  XBOOL *val)
/*!<
  \Description: reads boolean property from DB
  \Parameters:
      \- db_cursor :
      \- prog_handle :
      \- xinfo_prop_num :
      \- bit :
      \- val :
  \Returns:		X_OK if successful,
				failure status if not
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XINFO_Read_Prop_Bool_Internal)
	XSTATUS	status = X_OK;
	CHECK_PROG_HANDLE(prog_handle);
	XDEBUG_ASSERT( bit != XINFO_ILLEGAL_BOOL_BIT && bit < (sizeof(XULONG)*8) );
	return (status);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XINFO_Write_Prop_Bool_Internal(XINFOCURSOR db_cursor,
											   XINFOPROGHANDLE prog_handle,
											   XINFO_PROP xinfo_prop_num,
											   XUCHAR bit,
											   XBOOL val)
/*!<
  \Description: writes boolean property to DB
  \Parameters:
      \- db_cursor :
      \- prog_handle :
      \- xinfo_prop_num :
      \- bit :
      \- val :
  \Returns:		X_OK if successful,
				failure status if not
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XINFO_Write_Prop_Bool_Internal)

	XSTATUS status = X_OK;

	CHECK_PROG_HANDLE(prog_handle);

	XDEBUG_ASSERT( bit != XINFO_ILLEGAL_BOOL_BIT && bit < (sizeof(XULONG)*8) );
	return (status);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XINFO_FreeIndex(XUSHORT indx)
/*!<
  \Description:
  \Parameters:
      \- indx :
  \Returns:		X_OK if successful,
				failure status if not
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XINFO_FreeIndex)

	XSTATUS	status = X_OK;

	X_NDS_OS_RequestSemaphore (Xinfo_sem);
#ifdef XDB_CALL_SUPPORTED
	if (indx >= MAX_INDEXES) {
		status = X_ERROR;
	} else {
		IndexFreeList[indx] = XTRUE;
	}
#endif //XDB_CALL_SUPPORTED
	X_NDS_OS_ReleaseSemaphore (Xinfo_sem);
	//myprintf("\nIn function XINFO_FreeIndex,retval=%d\n",status);
	return (status);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XINFO_AllocIndex(XUSHORT *indx)
/*!<
  \Description:
  \Parameters:
      \- indx :
  \Returns:		X_OK if successful,
				failure status if not
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XINFO_AllocIndex)

	XSTATUS	status = X_OK;

	X_NDS_OS_RequestSemaphore (Xinfo_sem);
#ifdef XDB_CALL_SUPPORTED
	for (*indx=0; (*indx < MAX_INDEXES) && !(IndexFreeList[*indx]); (*indx)++)
		;

	if (*indx >= MAX_INDEXES) {
		status = X_ERROR;
	} else {
		IndexFreeList[*indx] = XFALSE;
	}
#endif //XDB_CALL_SUPPORTED
	X_NDS_OS_ReleaseSemaphore (Xinfo_sem);

	return (status);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XINFO_DebugValidateIllegalBit(XUCHAR bit,XCATALOG_PROP xcat_prop_num)
	/*!<
	\Description: Debug function. Make sure bit is illegal.
	\Parameters:
	\- indx :
	\Returns:		X_OK if successful,
	failure status if not
	\*---------------------------------------------------------------------------*/
{
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)	/* if some debug code needs to be generated */
	XDEBUG_DEFINE_FUNC(XINFO_DebugValidateIllegalBit)

	if(bit != (XUCHAR)(XINFO_ILLEGAL_BOOL_BIT)){
		XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG,
			"Illegal convert of a boolean property, prop_number = %d",xcat_prop_num);
		XDEBUG_ASSERT_ZERO("Illegal convert of a boolean property");
	}

#endif /* (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)	*/

	return X_OK;
}

//Shlomi
PRVFUNC XSTATUS XINFO_GetNumPropByCursor(XINFOCURSOR	db_cursor,
									  XINFO_PROP	xinfo_prop_num,
									  XUSHORT		indx,
									  XULONG		*val,
									  XBOOL			use_longs)
{
	XDEBUG_DEFINE_FUNC(XINFO_GetNumPropByCursor)
	XSTATUS			status = X_OK;
	return (status);

}

PRVFUNC XSTATUS XINFO_GetStringPropByCursor(XINFOCURSOR	db_cursor,
										 XINFO_PROP		xinfo_prop_num,
										 XUCHAR			*str)
{
	XDEBUG_DEFINE_FUNC(XINFO_GetStringPropByCursor)

	XSTATUS status = X_OK;
#ifdef XDB_CALL_SUPPORTED
	status = XDB_GetSetStringProp(XINFO_CURSOR, xinfo_prop_num, (XCHAR *) str, XFALSE);

	if (status == XSTATUS_NOT_INITIALIZED){
		strcpy((char*)str,"");

		XDEBUG_HIGH_REPORT_1(0u,"property = %d not initialized", xinfo_prop_num);
		status = X_OK;
	}
#endif //XDB_CALL_SUPPORTED
	return (status);

}



PRVFUNC XSTATUS XINFO_GetDataPropByCursor(XINFOCURSOR	db_cursor,
										XINFO_PROP	xinfo_prop_num,
										XUSHORT		indx,
										void		*data,
										XUSHORT		len)
{
	XDEBUG_DEFINE_FUNC(XINFO_GetDataPropByCursor)

	XSTATUS status = X_OK;
#ifdef XDB_CALL_SUPPORTED
	status = XDB_GetSetProp(XINFO_CURSOR, xinfo_prop_num, indx, data, len,XFALSE);

	if (status == XSTATUS_NOT_INITIALIZED){

		data = XNULL;
		len = 0;

		XDEBUG_HIGH_REPORT_1(0u,"property = %d not initialized", xinfo_prop_num);
		status = X_OK;
	}
#endif //XDB_CALL_SUPPORTED
	return (status);

}





/*****************************************************************************/
/*			Check functions													 */
/*****************************************************************************/

#ifdef XINFO_RECOVER

#define XINFO_PRINT		o_printf /* debug print - should be replaced bu XDEBUG calls later */

static void		XinfoCheck();
static int		XinfoCheckCallback(char *path, xtvfsStatusObject* pstat);
static XSTATUS	XinfoValidateProgram(XPROGRAM_ID	id);

static XINFOCURSOR	check_handle;

/*
	First open the catalog (DB). For each .str file found, the callback will
	query the DB, and print the results (found/not).
	traverse file system, searching only for directories.
	start with just 2 levels here, to reach all .str files in
	directories sitting in the root. In the future try a higher level
	of traversal...
*/

static void XinfoCheck()
{
	XSTATUS			status;

	status = XINFO_Open (&check_handle);

	if (!status)
		status = XINFO_Lock (check_handle);

	if (!status)
		status = XTVFS_Enumerate("\\", XTVFS_MATCH_FILES, "*.str", 99, XINFO_CheckCallback);

	if (!status)
		status = XINFO_Unlock (check_handle);

    if (!status)
		status = XINFO_Close (check_handle);
}

static int XinfoCheckCallback(char *path, xtvfsStatusObject* pstat)
{
	XSTATUS         status;
	XPROGHANDLE	prog_handle;
	XLONG           prog_id;

	/* convert pstat->fname from hex to decimal */
	sscanf( pstat->fname, "%x", &prog_id);
	status = XinfoValidateProgram(prog_id);
	return X_OK; /* so that enumeration continues */
}

//
// check for the existence of a video file reference in the DB
// if not found, build a dummy entry for it
//
static XSTATUS XinfoValidateProgram(
	XPROGRAM_ID			id
)
{
	XBOOL				is_new;
	XSTATUS				status;
	XINFOPROGHANDLE		prog_handle;
	XCHAR				name[100];

	XDEBUG_DEFINE_FUNC(XinfoValidateProgram)

	status = XINFO_Find_By_Id(
		check_handle,
		&prog_handle,
		id);

	if (!status) {
		is_new = XFALSE;
		XDEBUG_HIGH_REPORT_1(0u,"Validation: Found %x in DB\n", id);
	} else {
		is_new = XTRUE;
		XDEBUG_HIGH_REPORT_1(0u,"Validation: Did not find %x in DB... Creating Dummy...\n", id);
		status = XINFO_New_Program(check_handle, &prog_handle);
	}

	if (is_new) {

#define DO_NUM(x,y) status = XINFO_Write_Prop_Num_Internal(check_handle, prog_handle, x ,y);
#define DO_STR(x,y) status = XINFO_Write_Prop_Str_Internal(check_handle, prog_handle, x ,y);

		sprintf(name,"File %x", id);

        DO_NUM(XINFO_PROGRAM_ID, id);
        DO_NUM(XINFO_TIME, 1029848400);
        DO_NUM(XINFO_TIME_REAL, 1029850153);
        DO_STR(XINFO_INFO_NAME, "");
        DO_NUM(XINFO_DURATION, 3600000);
        DO_NUM(XINFO_DURATION_REAL, 6010);
        DO_NUM(XINFO_EVENT_STATUS, 7);
        DO_NUM(XINFO_EVENT_EXT_STATUS, 20);
        DO_NUM(XINFO_COPY_INDEX, 7);
        DO_NUM(XINFO_BOOKING_STRATEGY, 1);
#ifdef SKY_TEMPORARY_PROPERTIES
        DO_NUM(XINFO_NETWORK_ID, 2);
        DO_NUM(XINFO_TRANSPORT_ID, 102);
        DO_NUM(XINFO_SERVICE_ID, 11);
#endif
        DO_STR(XINFO_EVENT_NAME, name);
        DO_STR(XINFO_CHANNEL_NAME, "Recovered");
        DO_NUM(XINFO_GENRE, 241);
        DO_NUM(XINFO_SUBGENRE, 7);
        DO_NUM(XINFO_RATING, 0);
        DO_NUM(XINFO_FECM_ID, 0);
        DO_NUM(XINFO_CA_FLAGS, 0);
        DO_NUM(XINFO_CONFLICT_RESOLVED, 7);
        DO_STR(XINFO_LANG_NAME, "eng1Mx2Dig_Ent");
        DO_NUM(XINFO_PRIORITY, 5);
        DO_NUM(XINFO_LOGIC_CHANNEL_SKY, 111);
        DO_NUM(XINFO_UPDATES, 0);
        DO_NUM(XINFO_SHOW_ITEM, 1);
        DO_NUM(XINFO_RENTAL_PERIOD, 172800000);
        DO_NUM(XINFO_FED_PERIOD, 604800000);
        DO_NUM(XINFO_DELETION_TIME_ENDED, 0);
        DO_NUM(XINFO_INTERNAL_RECORD_STATUS, 5);
#ifdef XTVSER_CONFIG_PROJECT_SKY_PLUS
        DO_NUM(XINFO_LINK_ID, 0);
        DO_NUM(XINFO_ADDED_AS_LINKED, 0);
#endif
        DO_STR(XINFO_INFO_NAME, "");
        DO_NUM(XINFO_RECORD_REASON, 20);

        DO_NUM(XINFO_LAST_POSITION, 0);
        DO_NUM(XINFO_EXT_FLAGS, 0);
	}



	return (status);
}
#endif


/*****************************************************************************/
/* module testing code */

#ifdef MODULE_TEST

XSTATUS LockByCursor(
	XINFOCURSOR	cursor
)
{
	XSTATUS		status;
	XINFOCLIENT	client;

	status = XINFO_CursorGetClient(cursor, &client);

	if (!status)
#ifndef	SEM_DEBUG
		status = XINFO_Lock(client);
#else
		status = XINFO_Lock(__FILE__,__LINE__,client);
#endif

	return (status);
}

XSTATUS UnlockByCursor(
	XINFOCURSOR	cursor
)
{
	XSTATUS		status;
	XINFOCLIENT	client;

	status = XINFO_CursorGetClient(cursor, &client);

	if (!status)
#ifndef	SEM_DEBUG
		status = XINFO_Unlock(client);
#else
		status = XINFO_Unlock(__FILE__,__LINE__,client);
#endif

	return (status);
}


/*

  In this test,

  client1 sets a filter for items whose properties are odd
  client2 sets a filter for items whose properties are even

  thread1
  1) locks the DB
  2) confirms

*/

static void Thread1(void *_data);
static void Thread2(void *_data);
static void Thread3(void *_data);

XINFOCURSOR	Handles[MAX_INFO_CLIENTS];

#define PAUSE		{ char dummy[100]; gets(dummy); }
#define MAX_TIMERS	5

XULONG starts[MAX_TIMERS];
XULONG totals[MAX_TIMERS] = { 0,0,0,0,0 } ;

void StartTimer(int indx)
{
	starts[indx] = X_NDS_OS_Get_Time_In_Ticks();
}

void StopTimer(int indx)
{
	totals[indx] += X_NDS_OS_Get_Time_In_Ticks() - starts[indx];
}

void DumpTimers()
{
	int i;

	XDEBUG_DEFINE_FUNC(DumpTimers)

	for (i=0; i<MAX_TIMERS; i++) {
		XDEBUG_HIGH_REPORT_2(0u,"Timer %d = %ld milli\n", i, totals[i]*1000/X_NDS_OS_Time_Tick_Per_Sec());
	}
}

XULONG LoopVals(
	XINFOCURSOR		db_cursor,
	XRECHANDLE		prog_handle,
	XLONG			offset,			// if <> 0, change values
	XBOOL			primary_only	// only look at primary fields
)
{
	XULONG			val;
	XSTATUS			status;
	XULONG			lastval;
	XBOOL			lastval_set = XFALSE;
	XUCHAR			prop_num;
	XUSHORT			prop_max_len;
	XDB_PROP_FLAGS	prop_flags;
	XBOOL			is_alloc;
	XCHAR			str[1000];

	XDEBUG_ASSERT(db_cursor);

	for (prop_num=0; prop_num<Tbl_init[0].num_props; prop_num++) {

		status = XINFO_Get_Prop_Len_Internal(
					db_cursor,
					prop_num,
					&prop_max_len,
					&prop_flags);

		if (status)
			continue;

		status = XINFO_Is_Initialized_Internal(
							db_cursor,
							prog_handle,
							prop_num,
							&is_alloc);

		if (primary_only && (!(XDB_PROP_FLAGS_IS_PRIMARY(prop_flags))))
			continue;

		if (XDB_PROP_FLAGS_IS_SPECIAL(prop_flags))
			continue;

		if (prop_num == XINFO_FLAGS2)
			continue;

		val = 0;

		if (!status && is_alloc) {

			if (XDB_PROP_FLAGS_IS_NUMERIC(prop_flags)) {

				status = XINFO_Read_Prop_Num_Internal(
							db_cursor,
							prog_handle,
							prop_num,
							&val, XTRUE);


			} else {

				status = XINFO_Read_Prop_Str_Internal(
							db_cursor,
							prog_handle,
							prop_num,
							str);

				val = atoi(str);
			}

			if (lastval_set) {
				XDEBUG_ASSERT(lastval == val);
			} else {
				lastval = val;
				lastval_set = XTRUE;
			}
		}

		if (!status && offset) {

			val += offset;

			if ( (val < 10) || (val > 100) )
				val -= (2*offset);

			if (XDB_PROP_FLAGS_IS_NUMERIC(prop_flags)) {

				status = XINFO_Write_Prop_Num_Internal(
							db_cursor,
							prog_handle,
							prop_num,
							val);

			} else {

				sprintf(str,"%d",val);

				status = XINFO_Write_Prop_Str_Internal(
							db_cursor,
							prog_handle,
							prop_num,
							str);

			}

		}

	}

	return (val);
}

XBOOL filter(

	XINFOCURSOR		db_cursor,
	XRECHANDLE		prog_handle,
	XBOOL			filter_even
)
{
	XULONG	val;
	XBOOL	is_even;

	XDEBUG_ASSERT(db_cursor);

	val = LoopVals(db_cursor, prog_handle,	0, XTRUE);

	is_even = ((val % 2)==0);

	if (filter_even)
		return (is_even);
	else
		return (!is_even);
}

XBOOL filterOdd(
	XINFOCURSOR		db_cursor,
	XRECHANDLE		prog_handle
)
{
	return (filter(db_cursor,prog_handle,XFALSE));
}

XBOOL filterEven(
	XINFOCURSOR		db_cursor,
	XRECHANDLE		prog_handle
)
{
	return (filter(db_cursor,prog_handle,XTRUE));
}

XBOOL filterNone(
	XINFOCURSOR		db_cursor,
	XRECHANDLE		prog_handle
)
{
	return (XTRUE);
}

XLONG sort(
	XINFOCURSOR		db_cursor,
	XRECHANDLE		prog1,
	XRECHANDLE		prog2
)
{
	XULONG			val1, val2;

	XDEBUG_ASSERT(db_cursor);

	val1 = LoopVals(db_cursor, prog1, 0, XTRUE);
	val2 = LoopVals(db_cursor, prog2, 0, XTRUE);

	return (val1 < val2);
}

void LoopAllVals(
	XINFOCURSOR		db_cursor,
	XLONG			offset
)
{
	XSTATUS			status;
	XINFOPROGHANDLE prog_handle;
	XULONG			num;
	XULONG			val;
	XULONG			i;


	XDEBUG_DEFINE_FUNC(LoopAllVals)

	status = LockByCursor(db_cursor);

	status = XINFO_Get_Num_Items(db_cursor, &num);

	XDEBUG_HIGH_REPORT_3(0u,"Records = %d, Offset = %d, SortFilter=%s\n", num, offset, offset==1 ? "ODD" : "EVEN");

	for (i=0; i<num && !status; i++) {

		status = XINFO_Get_Item(db_cursor, &prog_handle, 0);

		if (!status)
			val = LoopVals(db_cursor, prog_handle, offset, XFALSE);

		//myprintf ("NewVal = %d\n", val);

		if (!status)
			status = XINFO_Clever_Refresh(db_cursor, prog_handle, 0);
	}

	status = UnlockByCursor(db_cursor);
}

void FillDB()
{
}

void Thread1(void *_data)
{
	for (;;)
		LoopAllVals(Handles[0], 1);
}

void Thread2(void *_data)
{
	for (;;)
		LoopAllVals(Handles[1], -1);
}

void Thread3(void *_data)
{
	for (;;)
		LoopAllVals(Handles[2], 0);
}

static XSTATUS StartTestThreads()
{
	XSTATUS status;
	XULONG	process_handle;

	status = X_NDS_OS_CreateProcess (
				"Test Thread 1",
				Thread1,
				X_NDS_OS_PRIORITY_01,
				10000,
				0,
				0,
				&process_handle);

	status = X_NDS_OS_CreateProcess (
				"Test Thread 2",
				Thread2,
				X_NDS_OS_PRIORITY_01,
				10000,
				0,
				0,
				&process_handle);

	status = X_NDS_OS_CreateProcess (
				"Test Thread 3",
				Thread3,
				X_NDS_OS_PRIORITY_01,
				10000,
				0,
				0,
				&process_handle);

	return (status);
}

void Test2()
{
	XSTATUS				status;
	XLONG				recnum;
	XINFOCURSOR			db_cursor;
	XINFOPROGHANDLE		prog_handle;
	XULONG				val;

//	status = XINFO_Delete("");

	status = XINFO_Init();

	status = XINFO_Open(&db_cursor);

#if 0
	for (recnum=0; recnum<Tbl_init[0].max_records; recnum++) {
		status = XINFO_New_Program(db_cursor, &prog_handle);
		if (!status)
			val = LoopVals(db_cursor, prog_handle, recnum%100, XFALSE);
	}
#endif

	status = _XDB_Dump (XINFO_CURSOR);
}

void Test1()
{
	XSTATUS				status;
	XLONG				recnum;
	XINFOPROGHANDLE		prog_handle;
	XULONG				val;

	status = XINFO_Delete("");

	status = XINFO_Init();

	status = XINFO_Open(&(Handles[0]));
	status = XINFO_Open(&(Handles[1]));
	status = XINFO_Open(&(Handles[2]));

	status = LockByCursor(Handles[0]);

	XDEBUG_ASSERT (!status);

	if (!status) {
		status = XINFO_Filter_Sort(Handles[0], filterOdd,  sort);
		status = XINFO_Filter_Sort(Handles[1], filterEven, sort);
		status = XINFO_Filter_Sort(Handles[2], filterNone, sort);
		XDEBUG_ASSERT (!status);
	}

	for (recnum=0; recnum<Tbl_init[0].max_records; recnum++) {
		status = XINFO_New_Program(Handles[0], &prog_handle);
		val = LoopVals(Handles[0], prog_handle, 50+recnum%10, XFALSE);
		status = XINFO_Clever_Refresh(Handles[0], prog_handle, 0);
	}

	status = UnlockByCursor(Handles[0]);

	StartTestThreads();
}

//TBD-move test code to appropriate file.
int main(int argc, char **argv)
{
//	Test1();
	Test2();
	PAUSE;
	return (0);
}

#endif

