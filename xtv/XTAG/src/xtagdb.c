/*****************************************************************************\
  Copyright (C) 2011  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
 
  ===========================================================================
  \Implementation details:

  ===========================================================================

\*****************************************************************************/

/******************************************************************************\
  \Include Files
\******************************************************************************/

#include "xtagdb.h"
#include "xtag.h"

XDEBUG_DEFINE_FILE("xtagdb", XTAG)

static XDB_PROP Props[] = {
        { E_XTAG_PROP_INTERNAL_AUTO_ID,				XDB_PROP_ULONG | XDB_PROP_PRIMARY | XDB_PROP_SEQ,  		1 },
		{ E_XTAG_PROP_INTERNAL_NULLMAP,				XDB_PROP_ULONG | XDB_PROP_NULLMAP | XDB_PROP_PRIMARY,	1 },
        { E_XTAG_PROP_INTERNAL_TAGNAME, 				XDB_PROP_UCHAR	| XDB_PROP_STRING | XDB_PROP_PRIMARY,			XTAG_MAX_TAG_NAME_LENGTH },
		/*For boolean properties will handle separately latter*/
		
		{ E_XTAG_PROP_INTERNAL_AUTOTAG_CRITERIA,		XDB_PROP_USHORT | XDB_PROP_PRIMARY,						1 },
        { E_XTAG_PROP_INTERNAL_AUTOTAG_GENRE,		XDB_PROP_ULONG | XDB_PROP_PRIMARY,						1 },
        { E_XTAG_PROP_INTERNAL_AUTOTAG_SIGNUPID, 	XDB_PROP_ULONG | XDB_PROP_PRIMARY,						1 },
        { E_XTAG_PROP_INTERNAL_BOOL_PROPERTIES,     XDB_PROP_ULONG | XDB_PROP_PRIMARY,                      1 },
        { E_XTAG_PROP_INTERNAL_CREATE_TIME,			XDB_PROP_ULONG | XDB_PROP_PRIMARY,						1 },
        
        { E_XTAG_PROP_INTERNAL_DELETE_STRATEGY,		XDB_PROP_USHORT | XDB_PROP_PRIMARY,						1 },
        { E_XTAG_PROP_INTERNAL_DELETE_STAGE, 		XDB_PROP_USHORT | XDB_PROP_PRIMARY,						1 },
        { E_XTAG_PROP_INTERNAL_DELETE_TIME,			XDB_PROP_ULONG | XDB_PROP_PRIMARY,						1 },
        { E_XTAG_PROP_INTERNAL_AUTOTAG_PREVBOOKINGS,	XDB_PROP_USHORT | XDB_PROP_PRIMARY,					1 },
        { E_XTAG_PROP_INTERNAL_LOCK_COUNT,			XDB_PROP_USHORT | XDB_PROP_PRIMARY,						1 }		
};

static XDB_TABLE_INIT TblInit[] = {
    {
        TBL_XTAG,      		// XUSHORT      index;

        XTAG_DB_VERSION,                      // XULONG       schema;   
        XTAG_DB_FILE_NAME,  	// XCHAR[32]    filename;
        XELEMENTS(Props),  		// XUCHAR       num_props;
        Props,          		// TBL_PROP     *props;
        XTAG_MAX_TAGS,		// XSHORT       max_records;
        64,       // XSHORT       max_cached - all items are cached since this is a small table.
        0,
		XTAG_DB_MAX_CLIENTS,               		// XUCHAR       max_listeners;
		XTRUE,                   // XBOOL		is_use_backup;
        XDB_TYPE_FLAT
        
    }
};
static XDB_INDEX_INIT IndexInit[XTAG_DB_MAX_INDEXES];
static	XBOOL IndexFreeList       [XTAG_DB_MAX_INDEXES];


static XDB_INIT DbInit    = {
        XDB_TAG,        	// XUSHORT      id;
        0,                  // XULONG       version;
        TblInit,           // TBL_INIT     *db_inits;
        XELEMENTS(TblInit),   // XUSHORT      num_tables;
        IndexInit,         // INDEX_INIT   *index_inits;
        XELEMENTS(IndexInit), // XUSHORT      num_indexes;
        XTAG_DB_MAX_CURSORS,					// XUSHORT      num_cursors;
        XTAG_DB_MAX_CLIENTS,					// XUSHORT      num_clients;
        NULL,               // TRANS_INIT   trans_init;
        XTAG_DB_MAX_LOCK,               // XLONG        max_lock_milli;
        XTAG_DB_FLUSH		// XLONG        flush_milli; !!!
};
static void	*xtag_db_sem = NULL;		// semaphore for access to ppvman globals

#define XTAG_DB_CURSOR_CAST (XDB_CURSOR *)db_cursor


PUBFUNC XSTATUS XTAG_DB_ClientAdd(XTAG_DB_CLIENT *client)
{
    XDEBUG_DEFINE_FUNC(XTAG_DB_ClientAdd)
	return (XDB_ClientAdd(XDB_TAG,(XDB_CLIENT **)client, XTRUE));
}

PUBFUNC XSTATUS XTAG_DB_WriteLock (_in_ XTAG_DB_CLIENT client){
	XDEBUG_DEFINE_FUNC(XTAG_DB_WriteLock)
	XSTATUS stat=X_OK;
	if (stat == X_OK)
	{
	stat=XDB_WriteLock (client);
	}
	return stat;
}
PUBFUNC XSTATUS XTAG_DB_WriteUnlock (_in_ XTAG_DB_CLIENT client){
	XDEBUG_DEFINE_FUNC(XTAG_DB_WriteUnlock)
	XSTATUS stat = X_OK;
	if(stat == X_OK)
	{
	stat = XDB_WriteUnlock(client);
	}
	return(stat);
}

PUBFUNC XSTATUS XTAG_DB_ReadLock (_in_ XTAG_DB_CLIENT client){
	XDEBUG_DEFINE_FUNC(XTAG_DB_WriteLock)
	XSTATUS stat=X_OK;
	if (stat == X_OK)
	{
	stat=XDB_ReadLock (client);
	}
	return stat;
}
PUBFUNC XSTATUS XTAG_DB_ReadUnlock (_in_ XTAG_DB_CLIENT client){
	XDEBUG_DEFINE_FUNC(XTAG_DB_ReadUnlock)
	XSTATUS stat=X_OK;
	if (stat == X_OK)
	{
	stat=XDB_ReadUnlock (client);
	}
	return stat;
}

PUBFUNC XSTATUS XTAG_DB_CursorAdd(XTAG_DB_CLIENT client, XTAG_DB_CURSOR *cursor)
{
    XDEBUG_DEFINE_FUNC(XTAG_DB_CursorAdd)
	XSTATUS	stat;

	stat= XDB_CursorAdd(client, (XDB_CURSOR **)cursor);

	if (stat==X_OK)
		stat = XDB_CursorSetTable ( *cursor, TBL_XTAG );

	return (stat);
}
PUBFUNC XSTATUS XTAG_DB_SetIndex(XTAG_DB_CURSOR cursor, XUSHORT index_id)
{
    XDEBUG_DEFINE_FUNC(XTAG_DB_SetIndex)
	return (XDB_CursorSetIndex (cursor, index_id));
}
PUBFUNC XSTATUS XTAG_DB_GetIndex(XTAG_DB_CURSOR cursor, XUSHORT *index_id)
{
    XDEBUG_DEFINE_FUNC(XTAG_DB_GetIndex)
	return (XDB_CursorGetIndex (cursor, index_id));
}
PUBFUNC XSTATUS XTAG_DB_CursorRemove(XTAG_DB_CURSOR cursor)
{
    XDEBUG_DEFINE_FUNC(XTAG_DB_CursorRemove)
	return (XDB_CursorRemove(cursor));
}


PUBFUNC XSTATUS XTAG_DB_Filter_Sort(XTAG_DB_CURSOR db_cursor,
								  FILTERFUNC filter,
								  SORTFUNC sort)
{
   XDEBUG_DEFINE_FUNC(XTAG_DB_Filter_Sort)
	XSTATUS stat=X_OK;

	stat = _XDB_IndexSetFilter(XTAG_DB_CURSOR_CAST, (XDB_FILTER) filter);
	if (stat==X_OK){
	    stat = _XDB_IndexSetSort(XTAG_DB_CURSOR_CAST, (XDB_SORT) sort);		
	}
	if (stat==X_OK){
		stat = XDB_IndexRefresh(XTAG_DB_CURSOR_CAST);
	}
	return (stat);
}

PUBFUNC XSTATUS XTAG_DB_Prepare (void)
{


	XDEBUG_DEFINE_FUNC(XTAG_DB_Prepare)
	XSTATUS stat=X_OK;
	XSTATUS os_stat= X_OK;//X_NDS_OS_STATUS_OK
	XSTATUS sem_lock = X_OK;
	int i;
	// Initialize the database(s)


	if (!xtag_db_sem) {

#ifndef SEM_DEBUG
		os_stat=X_NDS_OS_CreateSemaphore(&(xtag_db_sem), 1);
#else
		os_stat=X_NDS_OS_CreateSemaphore(&(xtag_db_sem), 1,"XTAG_DB::xtag_db_sem");
#endif
	}
	if (os_stat !=X_OK){ //X_NDS_OS_STATUS_OK
		stat=os_stat;
	}
	
		if(stat == X_OK){
			if (sem_lock==X_OK){ //X_NDS_OS_STATUS_OK
				sem_lock= X_NDS_OS_RequestSemaphore (xtag_db_sem);
			}
			if (sem_lock !=X_OK){ //X_NDS_OS_STATUS_OK
				stat=sem_lock;
			}
		/*incase request failed in an error, 
		"free" semaphore"*/
		
			if (stat==X_OK){
				for (i=0; i<XTAG_DB_MAX_INDEXES; i++) {
					memset(IndexInit+i,0,sizeof(XDB_INDEX_INIT));
					IndexInit[i].filter = NULL;
					IndexInit[i].flags = INDEX_MANUAL;
					IndexInit[i].id = i;
					IndexInit[i].max_clients = 1;
					IndexInit[i].table_id = TBL_XTAG;
					IndexInit[i].linked_db_id = XDB_NO_LINK;
					IndexFreeList[i]=XTRUE;
				}
			}
			if (stat==X_OK){
				stat = XDB_DBInit(&DbInit);
			}
			if (sem_lock==X_OK){
				sem_lock=(XSTATUS) X_NDS_OS_ReleaseSemaphore (xtag_db_sem);
			}
			if ((stat==X_OK)&&(sem_lock !=X_OK)){ 	//X_NDS_OS_STATUS_OK
				stat=sem_lock;
			}
		}/*if semaphore not exist*/
	if (stat==X_OK){
		XDEBUG_LOW_REPORT_2(0u, "old version:%d,new version%d\n",DbInit.tbl_inits [0].schema,XTAG_DB_VERSION);
		DbInit.version=XTAG_DB_VERSION;
		DbInit.tbl_inits [0].schema=XTAG_DB_VERSION;
	}
	
	return stat;
}

PUBFUNC XSTATUS XTAG_DB_Term(void)
{
    XDEBUG_DEFINE_FUNC(XTAG_DB_Term)	
	XSTATUS stat=X_OK;

	if (xtag_db_sem ){
		stat = XDB_DBTerm(DbInit.id);
		if (stat != X_OK){
			XDEBUG_LOW_REPORT_0(0u, "XTAGDatabase failed to terminate session! \n");
		}
		/*NOTE: there is no real destructor to semaphore*/
		//xtag_db_sem = NULL;
	}
	return (X_OK);
}
PUBFUNC XSTATUS XTAG_DB_ItemNew (XTAG_DB_CURSOR tag_list_handle)
{
	XDEBUG_DEFINE_FUNC(XTAG_DB_ItemNew)
	XSTATUS stat = X_OK;
	XULONG 	val = 0;
	
	if(stat == X_OK){
		stat = XDB_AllocRec(tag_list_handle); 
	}
	if(stat == X_ERROR){
		stat = XTAG_ERR_DB_FULL;
	}
	if(stat == X_OK){
		stat = XDB_GetSetNumProp(tag_list_handle, E_XTAG_PROP_INTERNAL_BOOL_PROPERTIES, 0, &val, XTRUE);
	}

	return stat;
}
PUBFUNC XSTATUS XTAG_DB_NumItems(_in_ XTAG_DB_CURSOR tag_list_handle,_out_ XUSHORT *pNum)
{
	XDEBUG_DEFINE_FUNC(XTAG_DB_NumItems)
	XSTATUS stat = X_OK;
	
	if(stat == X_OK)
	{
		stat=XDB_IndexGetNumItems (tag_list_handle,pNum);
	}
	return stat;
}
PUBFUNC XSTATUS XTAG_DB_Get_Item(XTAG_DB_CURSOR db_cursor, XTAG_TAG_HANDLE *tag_handle, XULONG num)
{
	XDEBUG_DEFINE_FUNC(XTAG_DB_Get_Item)
	XSTATUS stat = X_OK;
	XUSHORT handle;
	
	if(stat == X_OK){
		stat = XDB_IndexSetItem(XTAG_DB_CURSOR_CAST,(XUSHORT)num);
	}
	if(stat == X_OK){
		stat = XDB_CursorGetRecord(XTAG_DB_CURSOR_CAST,&handle);
	}
	if (stat == X_OK)
		*tag_handle = handle;
	return stat;
}
PUBFUNC XSTATUS XTAG_DB_First (XTAG_DB_CURSOR tag_list_handle)
{
	XDEBUG_DEFINE_FUNC(XTAG_DB_First)
	XSTATUS stat = X_OK;
	
	if (stat==X_OK){
		stat=XDB_IndexSetFirst (tag_list_handle);
	}
	return stat;
}
PUBFUNC XSTATUS XTAG_DB_GetHandle (XTAG_DB_CURSOR tag_list_handle,XTAG_TAG_HANDLE *tag_handle)
{
	XDEBUG_DEFINE_FUNC(XTAG_DB_GetHandle)
	XSTATUS stat = X_OK;
	if (stat==X_OK){
		stat=XDB_CursorGetRecord (tag_list_handle,tag_handle);
	}
	return stat;
}
PUBFUNC XSTATUS XTAG_DB_SetHandle (XTAG_DB_CURSOR tag_list_handle,XTAG_TAG_HANDLE tag_handle)
{
	XDEBUG_DEFINE_FUNC(XTAG_DB_SetHandle)
	XSTATUS stat = X_OK;
	
	if (stat==X_OK){
		stat=XDB_CursorSetRecord (tag_list_handle,tag_handle);
	}
	return stat;
}
PUBFUNC XSTATUS XTAG_DB_Next (XTAG_DB_CURSOR tag_list_handle)
{
	XDEBUG_DEFINE_FUNC(XTAG_DB_Next)
	XSTATUS stat = X_OK;
	if (stat==X_OK)
		stat=XDB_IndexSetNext (tag_list_handle);
	return stat;
}
PUBFUNC XSTATUS XTAG_DB_Delete(XTAG_DB_CURSOR tag_list_handle,XTAG_TAG_HANDLE tag_handle)
{
	XDEBUG_DEFINE_FUNC(XTAG_DB_Delete)
	XSTATUS stat = X_OK;
	stat = XDB_CursorSetRecord(tag_list_handle,tag_handle);
	if(stat == X_OK)
		stat= XDB_FreeRec(tag_list_handle);

	return (stat);
}
PUBFUNC XSTATUS XTAG_DB_Clever_Refresh (XTAG_DB_CURSOR db_cursor,XTAG_TAG_HANDLE tag_handle)
{
	XDEBUG_DEFINE_FUNC(XTAG_DB_Clever_Refresh)
	XSTATUS stat = X_OK;
	
	if (stat==X_OK){
		stat = XDB_CursorSetRecord(XTAG_DB_CURSOR_CAST, tag_handle);
	}
	if(stat == X_OK){
		stat = _XDB_IndexRepositionAll(XTAG_DB_CURSOR_CAST);
	}
	return (stat);

}

PUBFUNC XSTATUS	XTAG_DB_IsExists(XTAG_DB_CURSOR tag_list_handle,XTAG_TAG_HANDLE tag_handle,XBOOL *is_exists)
{
	XDEBUG_DEFINE_FUNC(XTAG_DB_IsExists)
	XSTATUS stat = X_OK;
	XBOOL	is_alloc = XFALSE;
	*is_exists = XFALSE;
	
	if (stat==X_OK){
		stat=XDB_CursorSetRecord (tag_list_handle,tag_handle);
	}
	
	if(stat == X_OK){
		stat = XDB_IsAlloc(tag_list_handle,&is_alloc);
	}
	if((stat == X_OK)&&(is_alloc == XTRUE)){
		*is_exists = XTRUE;
	}
	else if(stat == X_OK){	
		*is_exists = XFALSE;
	}
	return stat;
}

PUBFUNC XSTATUS XTAG_DB_GetPropLen(XTAG_DB_CURSOR tag_list_handle,E_XTAG_INTERNAL_PROP tag_intern_prop,XUSHORT *prop_max_len)
{
		XDEBUG_DEFINE_FUNC(XTAG_DB_GetPropLen)
		
		XSTATUS stat = X_OK;
		XDB_PROP_FLAGS prop_flags;
		
		stat = XDB_GetPropInfo(tag_list_handle, tag_intern_prop, prop_max_len, &prop_flags);
		if (stat != X_OK)
		{
			*prop_max_len=0;
		}
		return stat;
}

