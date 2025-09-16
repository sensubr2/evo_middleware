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

#ifndef _XTAG_DB_H_
#define _XTAG_DB_H_


#include "xtag.h"
enum _tables {
	TBL_XTAG = 0
};

typedef XDB_CURSOR *XTAG_DB_CURSOR;



#define XTAG_DB_MAX_CURSORS		10			/*maximum cursors of ppvman db*/
#define XTAG_DB_MAX_INDEXES			(XTAG_DB_MAX_CURSORS) /*maximum number of indexes*/
#define XTAG_DB_MAX_CLIENTS			1			/*maximum clients of ppvman db*/

#define XTAG_DB_VERSION			1
#define XTAG_DB_FILE_NAME  "xtag"

typedef enum{
	E_XTAG_PROP_INTERNAL_AUTO_ID,
	E_XTAG_PROP_INTERNAL_NULLMAP,
	E_XTAG_PROP_INTERNAL_TAGNAME,
	E_XTAG_PROP_INTERNAL_BOOL_PROPERTIES,
	E_XTAG_PROP_INTERNAL_AUTOTAG_CRITERIA,
	E_XTAG_PROP_INTERNAL_AUTOTAG_GENRE,
	E_XTAG_PROP_INTERNAL_AUTOTAG_SIGNUPID,
	E_XTAG_PROP_INTERNAL_CREATE_TIME,
	E_XTAG_PROP_INTERNAL_DELETE_STRATEGY,
	E_XTAG_PROP_INTERNAL_DELETE_STAGE,
	E_XTAG_PROP_INTERNAL_DELETE_TIME,
	E_XTAG_PROP_INTERNAL_AUTOTAG_PREVBOOKINGS,
	E_XTAG_PROP_INTERNAL_LOCK_COUNT,
	E_XTAG_PROP_INTERNAL_LAST
}E_XTAG_INTERNAL_PROP;

typedef enum _BOOL_BITS_BITMASK {
	BIT_PROP_AUTOTAG_ENABLED = 0,
	BIT_PROP_PROPOGATE_LOCK =1,
	BIT_PROP_IS_DELETED =2,
	BIT_PROP_IS_TEMP = 3
} BOOL_BITS_BITMASK;

PUBFUNC XSTATUS XTAG_DB_ClientAdd(XTAG_DB_CLIENT *client);
PUBFUNC XSTATUS XTAG_DB_ReadLock (_in_ XTAG_DB_CLIENT client);
PUBFUNC XSTATUS XTAG_DB_ReadUnlock (_in_ XTAG_DB_CLIENT client);
PUBFUNC XSTATUS XTAG_DB_WriteLock (_in_ XTAG_DB_CLIENT client);
PUBFUNC XSTATUS XTAG_DB_WriteUnlock (_in_ XTAG_DB_CLIENT client);
PUBFUNC XSTATUS XTAG_DB_CursorAdd(XTAG_DB_CLIENT client, XTAG_DB_CURSOR *cursor);
PUBFUNC XSTATUS XTAG_DB_SetIndex(XTAG_DB_CURSOR cursor, XUSHORT index_id);
PUBFUNC XSTATUS XTAG_DB_GetIndex(XTAG_DB_CURSOR cursor, XUSHORT *index_id);
PUBFUNC XSTATUS XTAG_DB_CursorRemove(XTAG_DB_CURSOR cursor);
PUBFUNC XSTATUS XTAG_DB_Filter_Sort(XTAG_DB_CURSOR db_cursor,
								  FILTERFUNC filter,
								  SORTFUNC sort);
PUBFUNC XSTATUS XTAG_DB_Prepare (void);
PUBFUNC XSTATUS XTAG_DB_ItemNew (XTAG_DB_CURSOR tag_list_handle);
PUBFUNC XSTATUS XTAG_DB_NumItems(_in_ XTAG_DB_CURSOR tag_list_handle,_out_ XUSHORT *pNum);
PUBFUNC XSTATUS XTAG_DB_Get_Item(XTAG_DB_CURSOR tag_list_handle, XTAG_TAG_HANDLE *tag_handle, XULONG num);
PUBFUNC XSTATUS XTAG_DB_Term(void);
PUBFUNC XSTATUS XTAG_DB_First (XTAG_DB_CURSOR tag_list_handle);
PUBFUNC XSTATUS XTAG_DB_GetHandle (XTAG_DB_CURSOR tag_list_handle,XTAG_TAG_HANDLE *tag_handle);
PUBFUNC XSTATUS XTAG_DB_SetHandle (XTAG_DB_CURSOR tag_list_handle,XTAG_TAG_HANDLE tag_handle);
PUBFUNC XSTATUS XTAG_DB_Next (XTAG_DB_CURSOR tag_list_handle);
PUBFUNC XSTATUS XTAG_DB_Delete(XTAG_DB_CURSOR tag_list_handle,XTAG_TAG_HANDLE tag_handle);
PUBFUNC XSTATUS XTAG_DB_Clever_Refresh (XTAG_DB_CURSOR tag_list_handle,XTAG_TAG_HANDLE tag_handle);
PUBFUNC XSTATUS	XTAG_DB_IsExists(XTAG_DB_CURSOR tag_list_handle,XTAG_TAG_HANDLE tag_handle,XBOOL *is_exists);

PUBFUNC XSTATUS XTAG_DB_GetPropLen(XTAG_DB_CURSOR tag_list_handle,E_XTAG_INTERNAL_PROP tag_intern_prop,XUSHORT *prop_max_len);
#endif //_XTAG_DB_H_
