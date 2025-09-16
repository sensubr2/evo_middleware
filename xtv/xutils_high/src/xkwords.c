/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:
  All API (public) functions are protected by a semaphore. Furthermore the
  data base is write locked (protected by xdb semaphore) before every call to
  it. The data base locks are always requested while in a xkeywords semaphore
  lock. This order, first xkw lock and then xdb lock, assures us that we will
  not get stuck in a deadlock.
  The only problem that could theoretically arise would be if someone external
  to the xkeywords module, requests a xdb lock before the API function got the
  xkw lock, then if the external user attempts to call a xkw API call we would
  have a deadlock.
  This is avoided by the fact that a xdb lock is request per specific
  xdb_client, and all the clients used by xkeywords are internal to xkeywords
  i.e. hidden from outside users. This assures us that the xdb lock on
  xkeywords tables can only be performed from within a xkw API call.

  ===========================================================================
  VSS file:    $Workfile: xkwords.c $    $Revision: 9 $
  VSS last change:    $Author: Azentner $    $Date: 7/21/04 1:24p $    $Modtime: 7/21/04 1:24p $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdio.h>		/* for debug prints */

/* project include files */
#include "xdebug_ng.h"
#include "xtv1_037.h"
#include "xporting.h"
#include "xutils_common.h"
#include "xdb.h"
#include "xkwords.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, UTLH)

/*---------------------------------------------------------------------------*/
/* common definitions */
#define XKEYWORDS_DEFAULT_TABLE_ID			0	/* set to 0 as long as we have one table per DB */
#define XKEYWORDS_MAX_CLIENTS				1
#define XKEYWORDS_MAX_INDICES_PER_TABLE		5
#define XKEYWORDS_MAX_CURSORS_PER_INDEX		2
#define XKEYWORDS_MAX_CURSORS_PER_TABLE		(XKEYWORDS_MAX_INDICES_PER_TABLE * XKEYWORDS_MAX_CURSORS_PER_INDEX)
#define XKEYWORDS_MAX_LISTENERS				XKEYWORDS_MAX_CURSORS_PER_TABLE
#define XKEYWORDS_SET						XTRUE
#define XKEYWORDS_GET						XFALSE
/* macro to retrieve the max of two numeric values */
#define XKEYWORDS_MAX(x,y)	((x) > (y) ? (x) : (y))
/* type used for C language functions */
typedef char*		CSTRING;

/* combined struct which encapsules both the filter and sort data */
typedef struct _XKEYWORDS_FILTER_AND_SORT_DATA {
	XKEYWORDS_TABLE			table;
	XKEYWORDS_FILTER_DATA	filter;
	XKEYWORDS_SORT_DATA		sort;
} XKEYWORDS_FILTER_AND_SORT_DATA;

/* comparator funcion */
typedef XCHAR (*XKEYWORD_DATA_COMP)(	_in_	XDB_CURSOR		*p_cursor,
					_in_	XKEYWORDS_DATA			*p_first_keyword,
					_in_	XKEYWORDS_DATA			*p_second_keyword);

/* struct which holds all information about an open "view" */
typedef struct _XKEYWORDS_INDEX_DATA {
	XKEYWORDS_TABLE			table;			/* table */
	XUSHORT					id;				/* the index ID */
	XBOOL					is_free;		/* is index allocated or not */
	XDB_CURSOR				*p_cursor;		/* pointer to cursor into index */
	XDB_CURSOR				*p_iterator_cursor;	/* pointer to cursor used only for iterations */
	XKEYWORDS_FILTER_AND_SORT_DATA	fil_sort_data;	/* current filter and sort */
	XCHAR					name[25];		/* name for debug */
} XKEYWORDS_INDEX_DATA;

/* struct which holds information about an open data-base (table) */
typedef struct _XKEYWORDS_DB_INIT {
	XDB_INIT	*p_db_init;		/* pointer to XDB_INIT struct */
	XDB_CLIENT	*p_only_client;	/* pointer to (single) client */
	/* array of all indices ("views") for this table */
	XKEYWORDS_INDEX_DATA	indices[XKEYWORDS_MAX_INDICES_PER_TABLE];
	/* index of various properties, assumes only these three exist */
	XUCHAR		key_prop;		/* index of key property */
	XUCHAR		numeric_prop;	/* index of numerical data property */
	XUCHAR		string_prop;	/* index of textual data property */
} XKEYWORDS_DB_INIT;


/*---------------------------------------------------------------------------*/
/* definitions for E_XKEYWORDS_TABLE_CATEGORY */
#define XKEYWORDS_CATEGORY_DB_FILE_NAME		"xcatgry.dbf"


typedef enum _XKEYWORDS_CATEGORY_PROPS {
	E_CATEGORY_LABEL_INDEX,
	E_CATEGORY_LABEL_STRING,
	E_CATEGORY_PROP_DB_NULLMAP,
	E_CATEGORY_PROP_LAST			/* Dummy - indicates last prop. */
} XKEYWORDS_CATEGORY_PROPS;


/*---------------------------------------------------------------------------*/
/* definitions for E_XKEYWORDS_TABLE_CREDIT */

#define XKEYWORDS_CREDIT_DB_FILE_NAME		"xcredit.dbf"

typedef enum _XKEYWORDS_CREDIT_PROPS {
	E_NAME_TEXT_INDEX,
	E_NAME_LABEL_INDEX,
	E_NAME_TEXT,
	E_CREDIT_PROP_DB_NULLMAP,
	E_CREDIT_PROP_LAST			/* Dummy - indicates last prop. */
} XKEYWORDS_CREDIT_PROPS;

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
/* XDB Init structs for E_XKEYWORDS_TABLE_CATEGORY */
static XDB_PROP CategoryProps[] = {
	{ E_CATEGORY_LABEL_INDEX,	XDB_PROP_USHORT | XDB_PROP_PRIMARY, 1 },
	{ E_CATEGORY_LABEL_STRING,	XDB_PROP_CHAR	| XDB_PROP_STRING
	| XDB_PROP_PRIMARY, XKEYWORDS_CATEGORY_LABEL_STRING_MAX },
	{ E_CATEGORY_PROP_DB_NULLMAP, XDB_PROP_ULONG | XDB_PROP_NULLMAP | XDB_PROP_PRIMARY, 1 }
};

static XDB_TABLE_INIT CategoryTableInit[] = {
	{
		XKEYWORDS_DEFAULT_TABLE_ID,         // XUSHORT      index;
		1,									// XULONG       schema;
		XKEYWORDS_CATEGORY_DB_FILE_NAME,	// XCHAR[32]    filename;
		XELEMENTS(CategoryProps),			// XUCHAR       num_props;
        CategoryProps,						// TBL_PROP     *props;
        XKEYWORDS_MAX_CATEGORY_RECORDS,     // XSHORT       max_records;
        XKEYWORDS_MAX_CATEGORY_RECORDS,     // XSHORT       max_cached;
		0,
	    XKEYWORDS_MAX_LISTENERS,            // XUCHAR       max_listeners;
		XTRUE                               // XBOOL		is_use_backup;
     }
};

static XDB_INDEX_INIT CategoryIndexInit[XKEYWORDS_MAX_INDICES_PER_TABLE];

static XDB_INIT CategoryDbInit = {
	XDB_XKEYWORDS_CATEGORIES,		// XUSHORT      id;
	0,								// XULONG       version;
	CategoryTableInit,				// TBL_INIT     *db_inits;
	XELEMENTS(CategoryTableInit),	// XUSHORT      num_tables;
	CategoryIndexInit,				// INDEX_INIT   *index_inits;
	XELEMENTS(CategoryIndexInit),	// XUSHORT      num_indexes;
	XKEYWORDS_MAX_CURSORS_PER_TABLE,// XUSHORT      num_cursors;
	XKEYWORDS_MAX_CLIENTS,			// XUSHORT      num_clients;
	XNULL,							// TRANS_INIT   trans_init;
	5000,							// XLONG        max_lock_milli;
	3000							// XLONG        flush_milli; !!!
};


/*---------------------------------------------------------------------------*/
/* XDB Init structs for E_XKEYWORDS_TABLE_CREDIT */
static XDB_PROP CreditProps[] = {
	{ E_NAME_TEXT_INDEX, XDB_PROP_USHORT | XDB_PROP_PRIMARY | XDB_PROP_SEQ, 1 },
    { E_NAME_LABEL_INDEX, XDB_PROP_USHORT | XDB_PROP_PRIMARY, 1 },
	{ E_NAME_TEXT, XDB_PROP_CHAR | XDB_PROP_STRING | XDB_PROP_PRIMARY,
	XKEYWORDS_TBL_CREDIT_NAME_TEXT_MAX },
	{ E_CREDIT_PROP_DB_NULLMAP, XDB_PROP_ULONG | XDB_PROP_NULLMAP | XDB_PROP_PRIMARY, 1 }
};

static XDB_TABLE_INIT CreditTableInit[] = {
    {
        XKEYWORDS_DEFAULT_TABLE_ID,			// XUSHORT      index;
        1,									// XULONG       schema;
        XKEYWORDS_CREDIT_DB_FILE_NAME,		// XCHAR[32]    filename;
        XELEMENTS(CreditProps),				// XUCHAR       num_props;
        CreditProps,						// TBL_PROP     *props;
        XKEYWORDS_MAX_CREDIT_RECORDS,     // XSHORT       max_records;
        XKEYWORDS_MAX_CREDIT_RECORDS,     // XSHORT       max_cached;
        XKEYWORDS_MAX_LISTENERS,          // XUCHAR       max_listeners;
		XTRUE                             // XBOOL		is_use_backup;
    }
};

static XDB_INDEX_INIT CreditIndexInit[XKEYWORDS_MAX_INDICES_PER_TABLE];

static XDB_INIT CreditDbInit = {
	XDB_XKEYWORDS_CREDITS,			// XUSHORT      id;
	0,								// XULONG       version;
	CreditTableInit,				// TBL_INIT     *db_inits;
	XELEMENTS(CreditTableInit),		// XUSHORT      num_tables;
	CreditIndexInit,				// INDEX_INIT   *index_inits;
	XELEMENTS(CreditIndexInit),		// XUSHORT      num_indexes;
	XKEYWORDS_MAX_CURSORS_PER_TABLE,// XUSHORT      num_cursors;
	XKEYWORDS_MAX_CLIENTS,			// XUSHORT      num_clients;
	XNULL,							// TRANS_INIT   trans_init;
	5000,							// XLONG        max_lock_milli;
	3000							// XLONG        flush_milli; !!!
};


/*---------------------------------------------------------------------------*/
/* The information about all DBs is kept in this array */
static XKEYWORDS_DB_INIT DataBases[E_XKEYWORDS_TABLE_LAST];

/* A semaphore used for protecting xkeywords internal structures,
	it also flags if Init(void) was called */
static void *XkwSem = 0;

/* variable used to signal if DB init succeeded (will fail if disk format was unsuccessful) */
static XBOOL DbInitialized = XTRUE;

/* debug variables */
static char DebugString[XDEBUG_MAX_MSG_LEN];

static CSTRING KeywordsTableStrings[] = {
	"E_XKEYWORDS_TABLE_UNDEF",
	"E_XKEYWORDS_TABLE_CATEGORY",
	"E_XKEYWORDS_TABLE_CREDIT",
	"E_XKEYWORDS_TABLE_LAST"
};

static CSTRING FilterTypeStrings[] = {
	"E_XKEYWORDS_FILTER_TYPE_UNDEF",
	"E_XKEYWORDS_FILTER_STRING_STARTS_WITH",
	"E_XKEYWORDS_FILTER_NUMBER_EQUALS"
};

static CSTRING SortTypeStrings[] = {
	"E_XKEYWORDS_SORT_TYPE_UNDEF",
	"E_XKEYWORDS_SORT_TYPE_AB",
	"E_XKEYWORDS_SORT_TYPE_NUMERICALLY"
};


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS RequestXkwSem(void);

PRVFUNC XSTATUS ReleaseXkwSem(void);

PRVFUNC XKEYWORDS_INDEX_DATA *FindFreeIndex(_in_ XKEYWORDS_TABLE table);

PRVFUNC void SetPtrToKey( _in_		XKEYWORDS_KEY	*p_keyword_key,
						  _in_out_	void			**pp_key_value);

PRVFUNC void SetPtrToData( _in_		XKEYWORDS_DATA	*p_keyword_data,
						   _in_out_ void			**pp_data_num_value,
						   _in_out_ XCHAR			**p_data_string_value );

PRVFUNC XSTATUS GetKeyAtCursor(_in_		XDB_CURSOR			*p_cursor,
							   _out_	XKEYWORDS_KEY		*p_keyword_key);

PRVFUNC XSTATUS GetSetDataAtCursor(_in_		XDB_CURSOR			*p_cursor,
									_out_	XKEYWORDS_DATA		*p_keyword_data,
									_in_	XBOOL				get_set);

PRVFUNC XSTATUS FindKeywordRecordByKey(_in_	XKEYWORDS_INDEX_DATA	*p_index_data,
							_in_	XKEYWORDS_KEY		*p_keyword_key,
							_out_	XUSHORT				*p_index_record);

PRVFUNC XSTATUS FindKeywordRecordByData(_in_	XKEYWORDS_INDEX_DATA	*p_index_data,
										_in_	XKEYWORDS_DATA		*p_keyword_data,
										_out_	XUSHORT				*p_index_record);

PRVFUNC XSTATUS LinearFindByKey(_in_	XDB_CURSOR		*p_cursor,
								_in_	XKEYWORDS_KEY	*p_keyword_key,
								_out_	XUSHORT			*p_index_record);

PRVFUNC XSTATUS BinaryFindByKey(_in_	XDB_CURSOR		*p_cursor,
								_in_	XKEYWORDS_KEY	*p_given_keyword_key,
								_out_	XUSHORT			*p_index_record);

PRVFUNC XSTATUS LinearFindByData(_in_	XDB_CURSOR		*p_cursor,
								 _in_	XKEYWORDS_DATA	*p_given_keyword_data,
								 _out_	XUSHORT			*p_index_record);

PRVFUNC XSTATUS BinaryFindByData(_in_	XDB_CURSOR			*p_cursor,
								_in_	XKEYWORDS_DATA		*p_given_keyword_data,
								_in_	XKEYWORDS_SORT_TYPE	sort_type,
								_out_	XUSHORT				*p_index_record);

PRVFUNC XCHAR CompareKeys(_in_	XDB_CURSOR		*p_cursor,
						_in_	XKEYWORDS_KEY	*p_first_keyword_key,
						_in_	XKEYWORDS_KEY	*p_second_keyword_key);

PRVFUNC XCHAR CompareNumericData(_in_	XDB_CURSOR		*p_cursor,
							   _in_	XKEYWORDS_DATA	*p_first_keyword_data,
							   _in_	XKEYWORDS_DATA	*p_second_keyword_data);

PRVFUNC XCHAR CompareStringData(_in_	XDB_CURSOR		*p_cursor,
							   _in_	XKEYWORDS_DATA	*p_first_keyword_data,
							   _in_	XKEYWORDS_DATA	*p_second_keyword_data);

PRVFUNC XCHAR CaseInsensitiveStringCompare(_in_	XCHAR	*string1,
										 _in_	XCHAR	*string2);

PRVFUNC int FilterFunc(	_in_ XDB_CURSOR *p_cursor,
						_in_ XUSHORT rec_num);

PRVFUNC int SortFunc(	_in_ XDB_CURSOR *p_cursor,
						_in_ XUSHORT rec1,
						_in_ XUSHORT rec2);


/*---------------------------------------------------------------------------*/
/* debugging functions */
#if (XDEBUG_CONFIG_COMPILE_LEVEL+1 >= XDEBUG_LEVEL_TRACE2+1)
PRVFUNC char *KeywordToString(_in_	XKEYWORDS_KEY	*p_key,
							   _in_		XKEYWORDS_DATA	*p_data,
							   _out_	XCHAR			*string);
#endif/*(XDEBUG_CONFIG_COMPILE_LEVEL >= XDEBUG_LEVEL_TRACE2)*/

PRVFUNC void XKEYWORDS_DisplayView(_in_ XKEYWORDS_INDEX_DATA *p_index_data);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

PUBFUNC XSTATUS XKEYWORDS_Init (void)
{
	XDEBUG_DEFINE_FUNC("XKEYWORDS_Init")

	XSTATUS     stat = X_OK;
	XUSHORT		table, i;
	XKEYWORDS_INDEX_DATA	*p_index_data = XNULL;
	XKEYWORDS_DB_INIT		*p_db_init;
	XDB_INDEX_INIT			*p_index_init;

	/* make sure xkeywords was not already initialized */
	XDEBUG_ASSERT(XkwSem == XNULL);

	/* make sure string size definitions haven't changed */
	XDEBUG_ASSERT( XKEYWORDS_STRING_MAX ==
		XKEYWORDS_MAX(XKEYWORDS_CATEGORY_LABEL_STRING_MAX,
		XKEYWORDS_TBL_CREDIT_NAME_TEXT_MAX) );

	/* create semaphore for xkeywords */
#ifndef SEM_DEBUG
	if(X_NDS_OS_CreateSemaphore (&XkwSem, 1) != X_NDS_OS_STATUS_OK)
#else
	if(X_NDS_OS_CreateSemaphore (&XkwSem, 1,"XkwSem") != X_NDS_OS_STATUS_OK)
#endif /*SEM_DEBUG*/
	{
		stat = X_ERROR;
	}

	if (stat == X_OK) {
		/* initialize the array of XKEYWORDS_DB_INIT structs */
		/* for table XKEYWORDS_TABLE_CATEGORY */
		p_db_init = &DataBases[E_XKEYWORDS_TABLE_UNDEF];
		p_db_init->p_db_init	= XNULL;					/* DB_INIT struct */
		p_db_init->numeric_prop = 0xff;						/* numeric property */
		p_db_init->string_prop	= 0xff;						/* string property */

		/* for table XKEYWORDS_TABLE_CATEGORY */
		p_db_init = &DataBases[E_XKEYWORDS_TABLE_CATEGORY];
		p_db_init->p_db_init	= &CategoryDbInit;			/* DB_INIT struct */
		p_db_init->numeric_prop = E_CATEGORY_LABEL_INDEX;	/* numeric property */
		p_db_init->string_prop	= E_CATEGORY_LABEL_STRING;	/* string property */

		/* for table XKEYWORDS_TABLE_CREDIT */
		p_db_init = &DataBases[E_XKEYWORDS_TABLE_CREDIT];
		p_db_init->p_db_init	= &CreditDbInit;			/* DB_INIT struct */
		p_db_init->numeric_prop = E_NAME_LABEL_INDEX;		/* numeric property */
		p_db_init->string_prop	= E_NAME_TEXT;				/* string property */



		/* initialise the data-bases and add one client per data-base */
		for (table = (E_XKEYWORDS_TABLE_UNDEF+1);
			(table < E_XKEYWORDS_TABLE_LAST) && (stat == X_OK);
			table++) {

			p_db_init = &DataBases[table];
			if (stat == X_OK) {	/* initialize indices */
				for (i=0; i<XKEYWORDS_MAX_INDICES_PER_TABLE; i++) {
					/* initialize index_data structs */
					p_index_data = &(p_db_init->indices[i]);
					p_index_data->id = i;
					p_index_data->is_free = XTRUE;
					p_index_data->fil_sort_data.table		= E_XKEYWORDS_TABLE_UNDEF;
					p_index_data->fil_sort_data.filter.type = E_XKEYWORDS_FILTER_TYPE_UNDEF;
					p_index_data->fil_sort_data.sort.type	= E_XKEYWORDS_SORT_TYPE_UNDEF;

					/* initialize index_init structs */
					p_index_init = &(p_db_init->p_db_init->index_inits[i]);
					p_index_init->id		= i;
					p_index_init->table_id	= XKEYWORDS_DEFAULT_TABLE_ID;
					p_index_init->sort		= XNULL;
					p_index_init->filter	= XNULL;
					p_index_init->flags		= INDEX_AUTO;
					p_index_init->max_clients = XKEYWORDS_MAX_CLIENTS;
				}	/* end indices for */
			}

			if (stat == X_OK) {	/* Initialize DBs */
				stat = XDB_DBInit(p_db_init->p_db_init);
				if (stat != X_OK) {	/* error when trying to open DB */
					DbInitialized = XFALSE;
					XDEBUG_ERROR_0(0u, "******* Couldn't open DB, check disk!!! ***********\n");
					XDEBUG_ERROR_0(0u, "******* Couldn't open DB, check disk!!! ***********\n");
					XDEBUG_ERROR_0(0u, "******* Couldn't open DB, check disk!!! ***********\n");
				}
			}

			if (stat == X_OK) {	/* add one client */
				stat = XDB_ClientAdd (p_db_init->p_db_init->id,	/* database id */
										&(p_db_init->p_only_client),	/* pointer to client */
										XTRUE);/* with multi threading */
			}
		}/* end tables for */
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XKEYWORDS_Term (void)
{
	XDEBUG_DEFINE_FUNC("XKEYWORDS_Term")

	XUSHORT table;
	XSTATUS stat = X_OK ;
	XSTATUS xkw_lock_stat = X_ERROR;
	XDB_CLIENT *p_client;

	XDEBUG_HIGH_REPORT_0(0u, "");
	/*make sure DB was initialized */
	if (! XDEBUG_CHECK1(DbInitialized == XTRUE)) {
		stat = X_ERROR;
	}

	/* request xkw semaphore to protect XKEYWORDS structs */
	if (stat == X_OK) {
		xkw_lock_stat = RequestXkwSem();
		XDEBUG_ASSERT(xkw_lock_stat == X_OK);
	}

	for (table=(E_XKEYWORDS_TABLE_UNDEF+1);
		table<E_XKEYWORDS_TABLE_LAST;
		table++) {

		p_client = DataBases[table].p_only_client;

		if (stat == X_OK) {
			stat = XDB_Flush(p_client);
		}

		if (stat == X_OK) {
			/*terminates database*/
			stat = XDB_ClientRemove(p_client);
			XDEBUG_ASSERT(stat == X_OK);
			/* nullify pointer to client */
			DataBases[table].p_only_client = XNULL;
		}

		/* terminate data base table */
		XDB_DBTerm((DataBases[table]).p_db_init->id);
	}

	/* release xkw semaphore */
	if (xkw_lock_stat == X_OK) {
		xkw_lock_stat = ReleaseXkwSem();
		XDEBUG_ASSERT(xkw_lock_stat == X_OK);
	}

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XKEYWORDS_Open ( _in_	XKEYWORDS_TABLE		table,
                                _out_	XKEYWORDS_HANDLE	*p_keywords_handle,
                                _in_	XCHAR				*name){

	XDEBUG_DEFINE_FUNC("XKEYWORDS_Open")

    XSTATUS stat = X_OK;
	XSTATUS xdb_lock_stat = X_ERROR;
	XSTATUS xkw_lock_stat = X_ERROR;
	XKEYWORDS_INDEX_DATA	*p_index_data = XNULL;
	XDB_CLIENT *p_client = DataBases[table].p_only_client;
	XDB_CURSOR *p_cursor = XNULL;
	XDB_CURSOR *p_iterator_cursor = XNULL;

	/* make sure DB was initialized */
	if (! XDEBUG_CHECK1(DbInitialized == XTRUE)) {
		stat = X_ERROR;
	}

	XDEBUG_HIGH_REPORT_3(0u, "IN: table=%s, pointer to handle = %p, name = %s",
		KeywordsTableStrings[table], p_keywords_handle, name);

	/* request xkw semaphore to protect XKEYWORDS structs */
	if (stat == X_OK) {
		xkw_lock_stat = RequestXkwSem();
		XDEBUG_ASSERT(xkw_lock_stat == X_OK);
	}

	if (stat == X_OK) {
		/* find free index for this database */
		p_index_data = FindFreeIndex(table);
		if (p_index_data == XNULL) {
			stat = X_ERROR;
			XDEBUG_ERROR_3(0u, "Can't create keywords view %s for table %s,"
				" max number of views per table is: %d",
				name, KeywordsTableStrings[table], XKEYWORDS_MAX_INDICES_PER_TABLE);
		}
	}

	if (stat == X_OK) {	/* lock table */
        xdb_lock_stat = XDB_WriteLock(p_client);
		XDEBUG_ASSERT(xdb_lock_stat == X_OK);
		stat = xdb_lock_stat;
    }

	/* add general cursor for insertion/deletion/finding */
	if (stat == X_OK) {	/* add cursor */
		stat = XDB_CursorAdd(p_client, &p_cursor);
		XDEBUG_ASSERT(stat == X_OK);
	}

	if (stat == X_OK) {	/* set the cursor to the requested table */
		stat = XDB_CursorSetTable (p_cursor, XKEYWORDS_DEFAULT_TABLE_ID);
		XDEBUG_ASSERT(stat == X_OK);
	}

	if (stat == X_OK) {	/* set an index */
        stat = XDB_CursorSetIndex (p_cursor, p_index_data->id);
		XDEBUG_ASSERT(stat == X_OK);
    }

	/* add iteration cursor, used only for iterations */
	if (stat == X_OK) {	/* add cursor */
		stat = XDB_CursorAdd(p_client, &p_iterator_cursor);
		XDEBUG_ASSERT(stat == X_OK);
	}

	if (stat == X_OK) {	/* set the cursor to the requested table */
		stat = XDB_CursorSetTable (p_iterator_cursor, XKEYWORDS_DEFAULT_TABLE_ID);
		XDEBUG_ASSERT(stat == X_OK);
	}

	if (stat == X_OK) {	/* set an index */
        stat = XDB_CursorSetIndex (p_iterator_cursor, p_index_data->id);
		XDEBUG_ASSERT(stat == X_OK);
    }

	if (stat == X_OK) {
		/* set keywords_handle_node data */
		p_index_data->is_free = XFALSE;					/* signal that index is used */
		p_index_data->p_cursor = p_cursor;				/* set cursor basic cursor */
		p_index_data->p_iterator_cursor = p_iterator_cursor; /* set iteration cursor */
		p_index_data->table = table;	/* set table */
		*p_keywords_handle = (void *)p_index_data;		/* set the handle */
		strcpy((CSTRING)(p_index_data->name),(CSTRING)name);
	}
	else {
		*p_keywords_handle = XNULL;
	}

	XDEBUG_HIGH_REPORT_4(0u, "OUT: view_name=%s, table=%s, handle=%p, status=%s",
		name, KeywordsTableStrings[table], *p_keywords_handle, stat==X_OK?"X_OK":"X_ERROR");

	/* release xkw semaphore */
	if (xkw_lock_stat == X_OK) {
		xkw_lock_stat = ReleaseXkwSem();
		XDEBUG_ASSERT(xkw_lock_stat == X_OK);
	}

	if ((xkw_lock_stat != X_OK) && (stat == X_OK)) {
        stat = xkw_lock_stat;
	}


	/* unlock data base table */
	if (xdb_lock_stat == X_OK) {	/* unlock table */
        xdb_lock_stat = XDB_WriteUnlock(p_client);
		XDEBUG_ASSERT(xdb_lock_stat == X_OK);
	}

	if ((xdb_lock_stat != X_OK) && (stat == X_OK)) {
        stat = xdb_lock_stat;
	}

	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS XKEYWORDS_Close ( _in_ XKEYWORDS_HANDLE keywords_handle){

	XDEBUG_DEFINE_FUNC("XKEYWORDS_Close")

	XSTATUS stat = X_OK;
	XSTATUS xkw_lock_stat = X_ERROR;
	XSTATUS xdb_lock_stat = X_ERROR;
	XKEYWORDS_INDEX_DATA	*p_index_data;
	XDB_CLIENT *p_client;

	/* make sure DB was initialized */
	if (! XDEBUG_CHECK1(DbInitialized == XTRUE)) {
		stat = X_ERROR;
	}

	XDEBUG_HIGH_REPORT_1(0u, "IN: handle = %p", keywords_handle);

	/* assert that handle isn't null */
	XDEBUG_ASSERT( keywords_handle != XKEYWORDS_HANDLE_ILLEGAL );

	p_index_data = (XKEYWORDS_INDEX_DATA *)keywords_handle;

	/* request xkw semaphore to protect XKEYWORDS structs */
	if (stat == X_OK) {
		xkw_lock_stat = RequestXkwSem();
		XDEBUG_ASSERT(xkw_lock_stat == X_OK);
	}

	/* make sure that struct hasn't been freed in the mean time */
	XDEBUG_ASSERT( ! p_index_data->is_free);

	/* set pointer to client */
	p_client = DataBases[p_index_data->table].p_only_client;

	/* lock db client */
	if (stat == X_OK) {
        xdb_lock_stat = XDB_WriteLock (p_client);
		XDEBUG_ASSERT(xdb_lock_stat == X_OK);
        stat = xdb_lock_stat;
    }

	if (stat == X_OK) {
		p_index_data->is_free = XTRUE;	/* signal that index is free */
		/* initialize other fields */
		p_index_data->table = E_XKEYWORDS_TABLE_UNDEF;
		p_index_data->fil_sort_data.table = E_XKEYWORDS_TABLE_UNDEF;
		p_index_data->fil_sort_data.filter.type = E_XKEYWORDS_FILTER_TYPE_UNDEF;
		p_index_data->fil_sort_data.sort.type	= E_XKEYWORDS_SORT_TYPE_UNDEF;

		stat = XDB_CursorRemove(p_index_data->p_cursor);
		if (stat == X_OK) {
			stat = XDB_CursorRemove(p_index_data->p_iterator_cursor);
		}
		XDEBUG_ASSERT(stat == X_OK);
	}

	XDEBUG_HIGH_REPORT_3(0u, "OUT: view_name=%s, handle=%p, status=%s",
		p_index_data->name, keywords_handle, stat==X_OK?"X_OK":"X_ERROR");

	/* release xkw semaphore */
	if (xkw_lock_stat == X_OK) {
		xkw_lock_stat = ReleaseXkwSem();
		XDEBUG_ASSERT(xkw_lock_stat == X_OK);
	}

	if ((xkw_lock_stat != X_OK) && (stat == X_OK)) {
        stat = xkw_lock_stat;
	}

	if (xdb_lock_stat == X_OK) {
        xdb_lock_stat = XDB_WriteUnlock (p_client);
		XDEBUG_ASSERT(xdb_lock_stat == X_OK);
	}
    if ((xdb_lock_stat != X_OK) && (stat == X_OK))
        stat = xdb_lock_stat;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XKEYWORDS_SetFilterSortData(
			_in_ XKEYWORDS_HANDLE	keywords_handle,
			_in_ XKEYWORDS_FILTER_DATA	*p_filter_data,
			_in_ XKEYWORDS_SORT_DATA	*p_sort_data) {


	XDEBUG_DEFINE_FUNC("XKEYWORDS_SetFilterSortData")

    XSTATUS		stat = X_OK;
	XSTATUS xkw_lock_stat = X_ERROR;
	XSTATUS		xdb_lock_stat = X_ERROR;
	XKEYWORDS_INDEX_DATA	*p_index_data;
	XDB_CLIENT				*p_client;
	XDB_SORT				sort_func;
	XDB_FILTER				filter_func;

	/* make sure DB was initialized */
	if (! XDEBUG_CHECK1(DbInitialized == XTRUE)) {
		stat = X_ERROR;
	}

	XDEBUG_HIGH_REPORT_1(0u, "IN: handle = %p", keywords_handle);

	/* assert that handle isn't null */
	XDEBUG_ASSERT( keywords_handle != XKEYWORDS_HANDLE_ILLEGAL );

	p_index_data = (XKEYWORDS_INDEX_DATA *)keywords_handle;

	/* request xkw semaphore to protect XKEYWORDS structs */
	if (stat == X_OK) {
		xkw_lock_stat = RequestXkwSem();
		XDEBUG_ASSERT(xkw_lock_stat == X_OK);
	}

	/* make sure that struct hasn't been freed in the mean time */
	XDEBUG_ASSERT( ! p_index_data->is_free);

	/* set pointer to client */
	p_client = DataBases[p_index_data->table].p_only_client;

	/* lock database table */
	if (stat == X_OK) {
        xdb_lock_stat = XDB_WriteLock(p_client);
		XDEBUG_ASSERT(xdb_lock_stat == X_OK);
        stat = xdb_lock_stat;
    }

	if (p_filter_data->type == E_XKEYWORDS_FILTER_TYPE_UNDEF) {
		filter_func = XNULL;		/* no filtering */
	}
	else {
		filter_func = FilterFunc;	/* default filtering function */
	}

	if (p_sort_data->type == E_XKEYWORDS_SORT_TYPE_UNDEF) {
		sort_func = XNULL;			/* no sorting */
	}
	else {
		sort_func = SortFunc;		/* default sorting function */
	}

	/* set index user-data to given data for future reference */
	if (stat == X_OK) {
		/* keep the filter data in a static struct */
		p_index_data->fil_sort_data.table = p_index_data->table;
		p_index_data->fil_sort_data.filter = *p_filter_data;
		p_index_data->fil_sort_data.sort = *p_sort_data;
		/* set it as the index user-data */
		stat = _XDB_IndexSetUserdata(p_index_data->p_cursor,
			&(p_index_data->fil_sort_data));
		XDEBUG_ASSERT(stat == X_OK);
	}

	/* set sort and filter functions */
	if (stat == X_OK) {
		stat = _XDB_IndexSetSort(p_index_data->p_cursor, sort_func);
		XDEBUG_ASSERT(stat == X_OK);
	}
	if (stat == X_OK) {
		stat = _XDB_IndexSetFilter(p_index_data->p_cursor, filter_func);
		XDEBUG_ASSERT(stat == X_OK);

	}

	/* refresh the index */
	if (stat == X_OK) {
		stat = XDB_IndexRefresh(p_index_data->p_cursor);
		XDEBUG_ASSERT(stat == X_OK);
	}

	/* debug prints */
	sprintf(DebugString, "filter_type=%s, sort_type=%s",
			FilterTypeStrings[p_filter_data->type],
			SortTypeStrings[p_sort_data->type]);

	XDEBUG_HIGH_REPORT_3(0u, "OUT: view_name=%s, %s status=%s",
		p_index_data->name,	DebugString, stat==X_OK?"X_OK":"X_ERROR");

	/* release semaphore */
	if (xkw_lock_stat == X_OK) {
		xkw_lock_stat = ReleaseXkwSem();
		XDEBUG_ASSERT(xkw_lock_stat == X_OK);
	}

	if ((xkw_lock_stat != X_OK) && (stat == X_OK)) {
        stat = xkw_lock_stat;
	}

	if (xdb_lock_stat == X_OK) {
        xdb_lock_stat = XDB_WriteUnlock(p_client);
		XDEBUG_ASSERT(xdb_lock_stat == X_OK);
	}
    if ((xdb_lock_stat != X_OK) && (stat == X_OK))
        stat = xdb_lock_stat;

	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS XKEYWORDS_AddKeyword (
			_in_	XKEYWORDS_HANDLE	keywords_handle,
			_in_	XKEYWORDS_DATA		*p_keyword_data,
			_out_	XKEYWORDS_KEY		*p_keyword_key)
{

    XDEBUG_DEFINE_FUNC("XKEYWORDS_AddKeyword")

    XSTATUS					stat = X_OK;
	XSTATUS xkw_lock_stat = X_ERROR;
    XSTATUS					xdb_lock_stat = X_ERROR;
	XUSHORT					index_record;
	XKEYWORDS_INDEX_DATA	*p_index_data;
	XDB_CLIENT				*p_client;
	XDB_CURSOR				*p_cursor;

	/* assert that handle isn't null */
	XDEBUG_ASSERT( keywords_handle != XKEYWORDS_HANDLE_ILLEGAL );

	p_index_data = (XKEYWORDS_INDEX_DATA *)keywords_handle;

	/* make sure DB was initialized */
	if (! XDEBUG_CHECK1(DbInitialized == XTRUE)) {
		stat = X_ERROR;
	}

	XDEBUG_HIGH_REPORT_2(0u, "IN: handle = %p, keyword = %s",
		(char*)keywords_handle,
		KeywordToString(XNULL, p_keyword_data, (XCHAR*)DebugString));

	/* request xkw semaphore to protect XKEYWORDS structs */
	if (stat == X_OK) {
		xkw_lock_stat = RequestXkwSem();
		XDEBUG_ASSERT(xkw_lock_stat == X_OK);
	}

	/* make sure that struct hasn't been freed in the mean time */
	XDEBUG_ASSERT( ! p_index_data->is_free);

	/* assert that handle and keyword refer to the same table */
	XDEBUG_ASSERT( p_keyword_data->table == p_index_data->table);

	/* set pointer to client */
	p_client = DataBases[p_index_data->table].p_only_client;

	/* set pointer to general cursor */
	p_cursor = p_index_data->p_cursor;

	/* lock table */
    if (stat == X_OK) {
        xdb_lock_stat = XDB_WriteLock(p_client);
		XDEBUG_ASSERT(xdb_lock_stat == X_OK);
        stat = xdb_lock_stat;
    }

	if (stat == X_OK) {
		/* search for the keyword_data */
		stat = FindKeywordRecordByData(p_index_data, p_keyword_data, &index_record);
		/* returns XKEYWORDS_ERR_NO_SUCH_KEYWORD if keyword doesn't exist */
	}

	if (stat == XKEYWORDS_ERR_NO_SUCH_KEYWORD) {	/* keyword doesn't exist */
		stat = X_OK;	/* fix the error status */
	}
	else if (stat == X_OK) {	/* keyword exists already */
		stat = XKEYWORDS_ERR_KEYWORD_EXISTS;
	}

	/* create new record */
	if (stat == X_OK) {
		stat = XDB_AllocRec(p_cursor);
		XDEBUG_ASSERT(stat == X_OK);
	}

	if (stat == X_OK) {
		stat = GetSetDataAtCursor(p_cursor, p_keyword_data, XKEYWORDS_SET);
		XDEBUG_ASSERT(stat == X_OK);
	}

	if (stat == X_OK) {
		/* initialy set key table, for internal function */
		p_keyword_key->table = p_index_data->table;
		stat = GetKeyAtCursor(p_cursor, p_keyword_key);
		XDEBUG_ASSERT(stat == X_OK);
	}

	if (stat != X_OK) {
		/* signal failure by invalidating table */
		XKEYWORDS_KEY_INVALIDATE((*p_keyword_key));
	}

	XDEBUG_HIGH_REPORT_3(0u, "OUT: view_name=%s, %s, status=%s",
		(char*)p_index_data->name,
		KeywordToString(p_keyword_key, p_keyword_data, (XCHAR*)DebugString),
		stat==X_OK?"X_OK":
		stat==XKEYWORDS_ERR_KEYWORD_EXISTS?"XKEYWORDS_ERR_KEYWORD_EXISTS":
		stat==XKEYWORDS_ERR_NO_SUCH_KEYWORD?"XKEYWORDS_ERR_NO_SUCH_KEYWORD":
		"XERROR");

	/* release xkw semaphore */
	if (xkw_lock_stat == X_OK) {
		xkw_lock_stat = ReleaseXkwSem();
		XDEBUG_ASSERT(xkw_lock_stat == X_OK);
	}

	if ((xkw_lock_stat != X_OK) && (stat == X_OK)) {
        stat = xkw_lock_stat;
	}

    if (xdb_lock_stat == X_OK) {
        xdb_lock_stat = XDB_WriteUnlock(p_client);
		XDEBUG_ASSERT(xdb_lock_stat == X_OK);
	}

    if (stat == X_OK)
        stat = xdb_lock_stat;

    return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS XKEYWORDS_GetKeyword (
			_in_	XKEYWORDS_HANDLE	keywords_handle,
			_in_	XKEYWORDS_KEY		*p_keyword_key,
			_out_	XKEYWORDS_DATA		*p_keyword_data)
{

	XDEBUG_DEFINE_FUNC("XKEYWORDS_GetKeyword")

	XSTATUS stat = X_OK;
	XSTATUS xkw_lock_stat = X_ERROR;
	XSTATUS xdb_lock_stat = X_ERROR;
	XUSHORT index_record;
	XKEYWORDS_INDEX_DATA	*p_index_data;
	XDB_CLIENT				*p_client;
	XDB_CURSOR				*p_cursor;

	/* assert that handle isn't null */
	XDEBUG_ASSERT( keywords_handle != XKEYWORDS_HANDLE_ILLEGAL );

	/* make sure DB was initialized */
	if (! XDEBUG_CHECK1(DbInitialized == XTRUE)) {
		stat = X_ERROR;
	}

	XDEBUG_HIGH_REPORT_2(0u, "IN: handle = %p, keyword = %s",
		keywords_handle,
		KeywordToString(p_keyword_key, XNULL, (XCHAR*)DebugString));

	p_index_data = (XKEYWORDS_INDEX_DATA *)keywords_handle;

	/* request xkw semaphore to protect XKEYWORDS structs */
	if (stat == X_OK) {
		xkw_lock_stat = RequestXkwSem();
		XDEBUG_ASSERT(xkw_lock_stat == X_OK);
	}

	/* make sure that struct hasn't been freed in the mean time */
	XDEBUG_ASSERT( ! p_index_data->is_free);

	/* assert that handle and keyword refer to the same table */
	XDEBUG_ASSERT( p_keyword_key->table == p_index_data->table);

	/* set pointer to client */
	p_client = DataBases[p_index_data->table].p_only_client;

	/* set pointer to general cursor */
	p_cursor = p_index_data->p_cursor;

	/* lock data base table */
    if (stat == X_OK) {
        xdb_lock_stat = XDB_WriteLock(p_client);
		XDEBUG_ASSERT(xdb_lock_stat == X_OK);
        stat = xdb_lock_stat;
    }

	if (stat == X_OK) {	/* find the index record of given keyword, if exists */
		stat = FindKeywordRecordByKey(p_index_data, p_keyword_key, &index_record);
		/* returns XKEYWORDS_ERR_NO_SUCH_KEYWORD if keyword doesn't exist */
	}

	if (stat == XKEYWORDS_ERR_NO_SUCH_KEYWORD) {	/* key doesn't exists */
		XKEYWORDS_DATA_INVALIDATE((*p_keyword_data));
	}

	if (stat == X_OK) {	/* found keyword, and cursor is already set to the record */
		/* set initialy for use of internal function */
		p_keyword_data->table = p_index_data->table;
		stat = GetSetDataAtCursor(p_cursor, p_keyword_data, XKEYWORDS_GET);
		XDEBUG_ASSERT(stat == X_OK);
	}

	XDEBUG_HIGH_REPORT_3(0u, "OUT: view_name=%s, %s, status=%s",
		(char*)p_index_data->name,
		KeywordToString(p_keyword_key, p_keyword_data, (XCHAR*)DebugString),
		stat==X_OK?"X_OK":
		stat==XKEYWORDS_ERR_KEYWORD_EXISTS?"XKEYWORDS_ERR_KEYWORD_EXISTS":
		stat==XKEYWORDS_ERR_NO_SUCH_KEYWORD?"XKEYWORDS_ERR_NO_SUCH_KEYWORD":
		"XERROR");

	/* release xkw semaphore */
	if (xkw_lock_stat == X_OK) {
		xkw_lock_stat = ReleaseXkwSem();
		XDEBUG_ASSERT(xkw_lock_stat == X_OK);
	}

	if ((xkw_lock_stat != X_OK) && (stat == X_OK)) {
        stat = xkw_lock_stat;
	}

	/* unlock data base table */
	if (xdb_lock_stat == X_OK) {
        xdb_lock_stat = XDB_WriteUnlock(p_client);
		XDEBUG_ASSERT(xdb_lock_stat == X_OK);
	}

    if (stat == X_OK) {
        stat = xdb_lock_stat;
	}

	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS  XKEYWORDS_FindNextInView (
			_in_  XKEYWORDS_HANDLE	keywords_handle,
			_in_  XKEYWORDS_KEY		*p_prev_keyword_key,
			_out_ XKEYWORDS_KEY		*p_next_keyword_key,
			_out_ XKEYWORDS_DATA	*p_next_keyword_data) {

	XDEBUG_DEFINE_FUNC("XKEYWORDS_FindNextInView")

	XSTATUS					stat = X_OK;
	XSTATUS xkw_lock_stat = X_ERROR;
	XSTATUS					xdb_lock_stat = X_ERROR;
	XUSHORT					num_items = 0;
	XUSHORT					index_record = 0;	/* default to first record in index */
	XBOOL					isAlloc = XFALSE;	/* flag if cursor points to allocated record */
	XBOOL					isPrev = XFALSE;	/* flag if cursor points to prev key */
	XKEYWORDS_INDEX_DATA	*p_index_data;
	XDB_CLIENT				*p_client;
	XDB_CURSOR				*p_iterator_cursor;

	/* assert that handle isn't null */
	XDEBUG_ASSERT( keywords_handle != XKEYWORDS_HANDLE_ILLEGAL );

	/* make sure DB was initialized */
	if (! XDEBUG_CHECK1(DbInitialized == XTRUE)) {
		stat = X_ERROR;
	}

	XDEBUG_HIGH_REPORT_2(0u, "IN: handle = %p, previous keyword = %s",
		keywords_handle,
		KeywordToString(p_prev_keyword_key, XNULL, (XCHAR*)DebugString));

	p_index_data = (XKEYWORDS_INDEX_DATA *)keywords_handle;

	/* request xkw semaphore to protect XKEYWORDS structs */
	if (stat == X_OK) {
		xkw_lock_stat = RequestXkwSem();
		XDEBUG_ASSERT(xkw_lock_stat == X_OK);
	}

	/* make sure that struct hasn't been freed in the mean time */
	XDEBUG_ASSERT( ! p_index_data->is_free);

	/* assert that handle and keyword refer to the same table */
	XDEBUG_ASSERT( (! XKEYWORDS_KEY_IS_VALID(*p_prev_keyword_key))
				|| (p_prev_keyword_key->table == p_index_data->table) );

	/* set pointer to client */
	p_client = DataBases[p_index_data->table].p_only_client;

	/* set pointer to iteration cursor */
	p_iterator_cursor = p_index_data->p_iterator_cursor;

	/* lock database table */
    if (stat == X_OK) {
        xdb_lock_stat = XDB_WriteLock(p_client);
		XDEBUG_ASSERT(xdb_lock_stat == X_OK);
        stat = xdb_lock_stat;
    }

	if (stat == X_OK) {	/* get number of items in this view */
		stat = XDB_IndexGetNumItems(p_iterator_cursor, &num_items);
		XDEBUG_ASSERT(stat == X_OK);
	}

	if (stat == X_OK) {	/* get index of record in view */
		if (! XKEYWORDS_KEY_IS_VALID((*p_prev_keyword_key))) {
			/* get first record in this view */
			index_record = 0;
		}
		else {

			if (stat == X_OK) {	/* keyword is valid, check that record wasn't deleted */
				stat = XDB_IsAlloc(p_iterator_cursor, &isAlloc);
				XDEBUG_ASSERT(stat == X_OK);
			}

			if ((stat == X_OK) && isAlloc) { /* record is allocated, get key from DB */
				/* set table, for use of internal functions */
				p_next_keyword_key->table = p_prev_keyword_key->table;
				/* check current position of cursor */
				stat = GetKeyAtCursor(p_iterator_cursor, p_next_keyword_key);
				/* may return XSTATUS_NOT_INITIALIZED */
				XDEBUG_ASSERT((stat == X_OK) || (stat == XSTATUS_NOT_INITIALIZED));

				if (stat == X_OK) { /* cursor points to a valid key,
					* check if cursor points to prev_keyword_key */
					if ( CompareKeys(p_iterator_cursor,
						p_prev_keyword_key, p_next_keyword_key) == 0 ) {
						isPrev = XTRUE;
						/* cursor is pointing to position of prev_keyword_key */
						stat = XDB_IndexGetItem(p_iterator_cursor, &index_record);
						XDEBUG_ASSERT(stat == X_OK);
					}	/* CompareKeys */
				}
			}

			if ((stat == XSTATUS_NOT_INITIALIZED) ||
				((stat == X_OK) && (!isAlloc || !isPrev))) { /* record was deleted or
										cursor is not pointing to correct position */
				/* Find position of prev_keyword_key */
				stat = FindKeywordRecordByKey(p_index_data,
					p_prev_keyword_key, &index_record);
				XDEBUG_ASSERT((stat == X_OK) ||
					(stat == XKEYWORDS_ERR_NO_SUCH_KEYWORD));
			}

			if (stat == X_OK) { /* prev_key has been found */
				index_record++;
			}
		}
	}

	if (stat == X_OK) {	/* point cursor to the record */
		if (index_record < num_items) {	/* haven't reached end of view */
			stat = XDB_IndexSetItem(p_iterator_cursor, index_record);
			XDEBUG_ASSERT(stat == X_OK);

			if (stat == X_OK) {	/* get the keyword key */
				/* set initialy for use of internal function */
				p_next_keyword_key->table = p_index_data->table;
				stat = GetKeyAtCursor(p_iterator_cursor, p_next_keyword_key);
				XDEBUG_ASSERT(stat == X_OK);
			}

			if (stat == X_OK) {	/* get the keyword data */
				/* set initialy for use of internal function */
				p_next_keyword_data->table = p_index_data->table;
				stat = GetSetDataAtCursor(p_iterator_cursor, p_next_keyword_data,
					XKEYWORDS_GET);
				XDEBUG_ASSERT(stat == X_OK);
			}
		}
		else {	/* reached end of view */
			XKEYWORDS_KEY_INVALIDATE((*p_next_keyword_key));	/* signal that reached end */
			XKEYWORDS_DATA_INVALIDATE((*p_next_keyword_data));	/* signal that reached end */
		}
	}

	XDEBUG_HIGH_REPORT_3(0u, "OUT: view_name=%s, next keyword = %s, status=%s",
		(char*)p_index_data->name,
		KeywordToString(p_next_keyword_key, p_next_keyword_data, (XCHAR*)DebugString),
		stat==X_OK?"X_OK":
		stat==XKEYWORDS_ERR_KEYWORD_EXISTS?"XKEYWORDS_ERR_KEYWORD_EXISTS":
		stat==XKEYWORDS_ERR_NO_SUCH_KEYWORD?"XKEYWORDS_ERR_NO_SUCH_KEYWORD":
		"XERROR");

	/* release xkw semaphore */
	if (xkw_lock_stat == X_OK) {
		xkw_lock_stat = ReleaseXkwSem();
		XDEBUG_ASSERT(xkw_lock_stat == X_OK);
	}

	if ((xkw_lock_stat != X_OK) && (stat == X_OK)) {
        stat = xkw_lock_stat;
	}

	/* unlock data base table */
	if (xdb_lock_stat == X_OK) {
        xdb_lock_stat = XDB_WriteUnlock(p_client);
		XDEBUG_ASSERT(xdb_lock_stat == X_OK);
	}

    if (stat == X_OK)
        stat = xdb_lock_stat;

	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS XKEYWORDS_DeleteKeyword (
			_in_	XKEYWORDS_HANDLE	keywords_handle,
			_in_	XKEYWORDS_KEY		*p_keyword_key)
{

	XDEBUG_DEFINE_FUNC("XKEYWORDS_DeleteKeyword")

	XSTATUS stat = X_OK;
	XSTATUS xkw_lock_stat = X_ERROR;
	XSTATUS xdb_lock_stat = X_ERROR;
	XUSHORT index_record = 0;
	XKEYWORDS_INDEX_DATA	*p_index_data;
	XDB_CLIENT				*p_client;
	XDB_CURSOR				*p_cursor;

	/* assert that handle isn't null */
	XDEBUG_ASSERT( keywords_handle != XKEYWORDS_HANDLE_ILLEGAL );

	/* make sure DB was initialized */
	if (! XDEBUG_CHECK1(DbInitialized == XTRUE)) {
		stat = X_ERROR;
	}

	XDEBUG_HIGH_REPORT_2(0u, "IN: handle = %p, keyword key = %s",
		keywords_handle,
		KeywordToString(p_keyword_key, XNULL, (XCHAR*)DebugString));

	p_index_data = (XKEYWORDS_INDEX_DATA *)keywords_handle;

	/* request xkw semaphore to protect XKEYWORDS structs */
	if (stat == X_OK) {
		xkw_lock_stat = RequestXkwSem();
		XDEBUG_ASSERT(xkw_lock_stat == X_OK);
	}

	/* make sure that struct hasn't been freed in the mean time */
	XDEBUG_ASSERT( ! p_index_data->is_free);

	/* assert that handle and keyword refer to the same table */
	XDEBUG_ASSERT( p_keyword_key->table == p_index_data->table);

	/* set pointer to client */
	p_client = DataBases[p_index_data->table].p_only_client;

	/* set pointer to general cursor */
	p_cursor = p_index_data->p_cursor;

    /* lock database table */
	if (stat == X_OK) {
        xdb_lock_stat = XDB_WriteLock(p_client);
		XDEBUG_ASSERT(xdb_lock_stat == X_OK);
        stat = xdb_lock_stat;
    }

	if (stat == X_OK) {
		stat = FindKeywordRecordByKey(p_index_data, p_keyword_key, &index_record);
		/* returns XKEYWORDS_ERR_NO_SUCH_KEYWORD if keyword doesn't exist */
	}

	if (stat == X_OK) {
		stat = XDB_IndexSetItem(p_cursor, index_record);
		XDEBUG_ASSERT(stat == X_OK);
	}

	if (stat == X_OK) {
		stat = XDB_FreeRec(p_cursor);
		XDEBUG_ASSERT(stat == X_OK);
	}

	XDEBUG_HIGH_REPORT_3(0u, "OUT: view_name=%s, %s, status=%s",
		(char*)p_index_data->name,
		KeywordToString(p_keyword_key, XNULL, (XCHAR*)DebugString),
		stat==X_OK?"X_OK":
		stat==XKEYWORDS_ERR_KEYWORD_EXISTS?"XKEYWORDS_ERR_KEYWORD_EXISTS":
		stat==XKEYWORDS_ERR_NO_SUCH_KEYWORD?"XKEYWORDS_ERR_NO_SUCH_KEYWORD":
		"XERROR");

	/* release xkw semaphore */
	if (xkw_lock_stat == X_OK) {
		xkw_lock_stat = ReleaseXkwSem();
		XDEBUG_ASSERT(xkw_lock_stat == X_OK);
	}

	if ((xkw_lock_stat != X_OK) && (stat == X_OK)) {
        stat = xkw_lock_stat;
	}

	/* unlock data base table */
	if (xdb_lock_stat == X_OK) {
        xdb_lock_stat = XDB_WriteUnlock(p_client);
		XDEBUG_ASSERT(xdb_lock_stat == X_OK);
	}

    if (stat == X_OK) {
        stat = xdb_lock_stat;
	}

	return stat;

}



/*===========================================================================*/
PUBFUNC void XKEYWORDS_DisplayAll(void){

	XDEBUG_DEFINE_FUNC("XKEYWORDS_DisplayAll")

	XUSHORT table, view;
	XKEYWORDS_DB_INIT			*p_db_init;
	XKEYWORDS_INDEX_DATA		*p_index_data;

	XDEBUG_HIGH_REPORT_0(0u, "---------  Dumping Keywords tables ------------\n");
	for (table = (E_XKEYWORDS_TABLE_UNDEF+1); table < E_XKEYWORDS_TABLE_LAST; table++) {
		sprintf(DebugString, "^^^^^ Views for table %s ^^^^^", KeywordsTableStrings[table]);
		XDEBUG_HIGH_REPORT_0(0u, DebugString);

		p_db_init = &(DataBases[table]);
		for (view=0; view < XKEYWORDS_MAX_INDICES_PER_TABLE; view++) {
			p_index_data = &(p_db_init->indices[view]);
			if (!(p_index_data->is_free)) {
				XKEYWORDS_DisplayView(p_index_data);
			}
		}
	}
	XDEBUG_HIGH_REPORT_0(0u, "---------  End of Keywords dump ------------\n");
}

/*=======================Private functions===================================*/

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RequestXkwSem(void) {
/*!<
  \Description: Requests a semaphore
  \Parameters:
      \-  :
  \Returns: X_OK if succeeded, other XSTATUS if failed
\*---------------------------------------------------------------------------*/
	int		os_stat = X_NDS_OS_STATUS_OK;
	XSTATUS stat = X_OK;

	XDEBUG_DEFINE_FUNC("RequestXkwSem")
	XDEBUG_HIGH_REPORT_0(0u, "");

	/* check that Init(void) was called */
	XDEBUG_ASSERT(XkwSem);

	if (os_stat == X_NDS_OS_STATUS_OK) {
		os_stat = X_NDS_OS_RequestSemaphore(XkwSem);
		XDEBUG_ASSERT(os_stat == X_NDS_OS_STATUS_OK);
	}

	if (os_stat != X_NDS_OS_STATUS_OK) {
		stat = X_ERROR;
	}

	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS ReleaseXkwSem(void) {
/*!<
  \Description: Release a semaphore
  \Parameters:
      \-  :
  \Returns: X_OK if succeeded, other XSTATUS if failed
\*---------------------------------------------------------------------------*/
	int		os_stat = X_NDS_OS_STATUS_OK;
	XSTATUS stat = X_OK;

	XDEBUG_DEFINE_FUNC("ReleaseXkwSem")

	if (os_stat == X_NDS_OS_STATUS_OK) {
		os_stat = X_NDS_OS_ReleaseSemaphore(XkwSem);
		XDEBUG_ASSERT(os_stat == X_NDS_OS_STATUS_OK);
	}

	if (os_stat != X_NDS_OS_STATUS_OK) {
		stat = X_ERROR;
	}

	XDEBUG_HIGH_REPORT_0(0u, "");

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XKEYWORDS_INDEX_DATA *FindFreeIndex(_in_ XKEYWORDS_TABLE table) {
/*!<
  \Description: Finds a free index on a given table, if such exists
  \Parameters:
      \- table: The given table
  \Returns: pointer to free index_data struct, or XNULL if none are free
\*---------------------------------------------------------------------------*/
	XUSHORT		i;
	XKEYWORDS_INDEX_DATA *p_index_data = XNULL;

	for (i=0; i<XKEYWORDS_MAX_INDICES_PER_TABLE; i++) {
		if (DataBases[table].indices[i].is_free == XTRUE) {
			p_index_data = &(DataBases[table].indices[i]);
			break;
		}
	}

	return p_index_data;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void SetPtrToKey( _in_		XKEYWORDS_KEY	*p_keyword_key,
						  _in_out_	void			**pp_key_value) {
/*!<
  \Description: Sets an external pointer to point at the key field of the given
				keyword_key.
  \Parameters:
      \- p_keyword_key : Pointer to the keword key struct
      \- pp_key_value : Pointer to the external pointer
  \Returns:
\*---------------------------------------------------------------------------*/
	XDEBUG_DEFINE_FUNC("SetPtrToKey")

	switch(p_keyword_key->table) {

		case E_XKEYWORDS_TABLE_CATEGORY:
			*pp_key_value = &(p_keyword_key->key_type.category_key.category_label_index);
			break;

		case E_XKEYWORDS_TABLE_CREDIT:
			*pp_key_value = &(p_keyword_key->key_type.credit_key.name_text_index);
			break;

		default:
			*pp_key_value = XNULL;
			XDEBUG_ASSERT_ZERO("Undefined keywords table");
	}
}

/*---------------------------------------------------------------------------*/
PRVFUNC void SetPtrToData( _in_		XKEYWORDS_DATA	*p_keyword_data,
						   _in_out_ void			**pp_data_num_value,
						   _in_out_ XCHAR			**p_data_string_value ) {
/*!<
  \Description: Sets external pointers to point at the data fields of the given
				keyword_data.
  \Parameters:
      \- p_keyword_key		: Pointer to the keword data struct
      \- pp_data_num_value	: Pointer to the external pointer for numeric data,
								or XNULL if not needed
      \- p_data_string_value: Pointer to the external pointer for string data,
								or XNULL if not needed
  \Returns:
\*---------------------------------------------------------------------------*/
	XDEBUG_DEFINE_FUNC("SetPtrToData")

	switch(p_keyword_data->table) {

		case E_XKEYWORDS_TABLE_CATEGORY:
			if (p_data_string_value != XNULL)  {
				*p_data_string_value = p_keyword_data->key_data.category_data.category_label_string;
			}
			if (pp_data_num_value != XNULL)  {
				*pp_data_num_value = &(p_keyword_data->key_data.category_data.category_label_index);
			}
			break;

		case E_XKEYWORDS_TABLE_CREDIT:
			if (p_data_string_value != XNULL)  {
				*p_data_string_value = p_keyword_data->key_data.credit_data.name_text;
			}
			if (pp_data_num_value != XNULL)  {
				*pp_data_num_value = &(p_keyword_data->key_data.credit_data.name_label_index);
			}
			break;

		default:
			*pp_data_num_value = XNULL;
			*p_data_string_value = XNULL;
			XDEBUG_ASSERT_ZERO("Undefined keywords table");
	}
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS GetKeyAtCursor(_in_		XDB_CURSOR			*p_cursor,
								_in_out_	XKEYWORDS_KEY		*p_keyword_key) {
/*!<
  \Description: Gets key from DB record pointed to by cursor, and inserts it
				into keyword_key
  \Parameters:
	  \- p_index_data: handle to keyword view
      \- p_keyword_key : the key struct which will hold the key, initialy
					p_keyword_key->table needs to be set to the right table
  \Returns: X_OK if all went well, other XSTATUS otherwise
\*---------------------------------------------------------------------------*/
	XSTATUS					stat = X_OK;
	XULONG					temp_long = 0;	/* used for type conversions */
	XUSHORT					prop_length = 0;
	XDB_PROP_FLAGS			prop_flags = XDB_PROP_UNDEF;
	void					*p_key_field = XNULL;

	XDEBUG_DEFINE_FUNC("GetKeyAtCursor")

	if (stat == X_OK) {

		/* set external pointer to keyword_key key field */
		SetPtrToKey(p_keyword_key, &p_key_field);

		/* retrieve key value from data base, and store it in temporary long */
		stat = XDB_GetSetNumProp(p_cursor,
			DataBases[p_keyword_key->table].key_prop, 0,
			&temp_long, XKEYWORDS_GET);
		XDEBUG_ASSERT((stat == X_OK) || (stat == XSTATUS_NOT_INITIALIZED));
	}

	if (stat == X_OK) {
		/* check property type, for casting purposes */
		stat = XDB_GetPropInfo(p_cursor,
			DataBases[p_keyword_key->table].key_prop, &prop_length, &prop_flags);
		XDEBUG_ASSERT(stat == X_OK);
	}

	if (stat == X_OK) {
		/* perform casting if necessary */
		if (XDB_PROP_FLAGS_BASE_TYPE(prop_flags) == XDB_PROP_USHORT) {
			/* cast to USHORT */
			*(XUSHORT*)p_key_field = (XUSHORT)temp_long;
		}
		else {	/* type is XULONG no need for casting */
			*(XULONG*)p_key_field = temp_long;
		}
	}

	/* set the keyword_key table again, according to final status */
	if (stat != X_OK) {
		/* signal that operation failed */
		XKEYWORDS_KEY_INVALIDATE(*p_keyword_key);
	}

	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS GetSetDataAtCursor(_in_			XDB_CURSOR			*p_cursor,
									_in_out_	XKEYWORDS_DATA		*p_keyword_data,
									_in_		XBOOL				get_set) {
/*!<
  \Description: Gets data from DB record pointed to by cursor, and inserts it
				into p_keyword_data, or does the reverse
  \Parameters:
	  \- p_index_data: handle to keyword view
      \- p_keyword_data : the keyword_data struct which will hold the data
	  \- get_set		: flag if to get data or set it.
  \Returns: X_OK if all went well, other XSTATUS otherwise
\*---------------------------------------------------------------------------*/
	XSTATUS					stat = X_OK;
	XULONG					temp_long = 0;	/* used for type conversion */
	XUSHORT					prop_length = 0;
	XDB_PROP_FLAGS			prop_flags = XDB_PROP_UNDEF;
	void					*p_num_field = XNULL;
	XCHAR					*p_string_field = XNULL;


	XDEBUG_DEFINE_FUNC("GetSetDataAtCursor")

	if (stat == X_OK) {

		/* set external pointers to keyword_data's numeric and string fields */
		SetPtrToData(p_keyword_data, &p_num_field, &p_string_field);

		/* check that there indeed is a string property */
		if (p_string_field != XNULL) {
			/* get/set string property from DB record */
			stat = XDB_GetSetStringProp(p_cursor,
				DataBases[p_keyword_data->table].string_prop,
				p_string_field, get_set);
			XDEBUG_ASSERT((stat == X_OK) || (stat == XSTATUS_NOT_INITIALIZED));
		}/* end	if (p_string_field != XNULL) */
	}

	/* check that there indeed is a numeric property */
	if (p_num_field != XNULL) {
		if ((stat == X_OK) || (stat == XSTATUS_NOT_INITIALIZED)) {
			/* check property type, for casting purposes */
			stat = XDB_GetPropInfo(p_cursor,
				DataBases[p_keyword_data->table].numeric_prop,
				&prop_length, &prop_flags);
			XDEBUG_ASSERT((stat == X_OK) || (stat == XSTATUS_NOT_INITIALIZED));
		}

		if (get_set==XKEYWORDS_SET &&
			((stat == X_OK) || (stat == XSTATUS_NOT_INITIALIZED))) {
			/* copy number from keyword_data and perform casting if necessary */
			if (XDB_PROP_FLAGS_BASE_TYPE(prop_flags) == XDB_PROP_USHORT) {
				/* cast to USHORT */
				temp_long = *(XUSHORT*)p_num_field;
			}
			else {	/* type is ULONG no need for casing*/
				temp_long = *(XULONG*)p_num_field;
			}
		}

		if ((stat == X_OK) || (stat == XSTATUS_NOT_INITIALIZED)) {
			/* get/set num property from DB record */
			stat = XDB_GetSetNumProp(p_cursor,
				DataBases[p_keyword_data->table].numeric_prop, 0,
				&temp_long, get_set);
			XDEBUG_ASSERT((stat == X_OK) || (stat == XSTATUS_NOT_INITIALIZED));
		}

		if (get_set==XKEYWORDS_GET &&
			((stat == X_OK) || (stat == XSTATUS_NOT_INITIALIZED))) {
			/* copy number into keyword_data and perform casting if necessary */
	if (XDB_PROP_FLAGS_BASE_TYPE(prop_flags) == XDB_PROP_USHORT) {
				/* cast to USHORT */
				*(XUSHORT*)p_num_field = (XUSHORT)temp_long;
			}
			else {	/* type is ULONG no need for casing*/
				*(XULONG*)p_num_field = temp_long;
			}
		}
	}/* end	if (p_num_field != XNULL) */


	/* set the keyword_data table */
	if (stat != X_OK) {
		/* signal that operation failed */
		XKEYWORDS_KEY_INVALIDATE(*p_keyword_data);
	}

	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC int FilterFunc(	_in_ XDB_CURSOR *p_cursor,
						_in_ XUSHORT rec_num) {
/*!<
  \Description: The filter callback function, is called for every record being
				filtered.
  \Parameters:
      \- cursor : pointer to cursor
      \- rec_num : number of record being filtered
  \Returns: 1 if record should be in view, 0 if not.
\*---------------------------------------------------------------------------*/

	XSTATUS stat = X_OK;

	XULONG							temp_long_num = 0;		/* used for type conversion */
	XKEYWORDS_FILTER_AND_SORT_DATA	*p_fil_sort_data = XNULL;
    void ** temp = XNULL;
	XKEYWORDS_FILTER_DATA			*p_filter_data = XNULL;
	XCHAR							temp_string[XKEYWORDS_STRING_MAX];
	XUSHORT							prop_length;
	XDB_PROP_FLAGS					prop_flags = XDB_PROP_UNDEF;
	XCHAR								ret_val = 0;

	XDEBUG_DEFINE_FUNC("FilterFunc")

	/* set cursor to given record */
	if (stat == X_OK) {
		stat = XDB_CursorSetRecord(p_cursor, rec_num);
		XDEBUG_ASSERT(stat == X_OK);
	}

	/* retrieve index user data */
	if (stat == X_OK) {
		stat = _XDB_IndexGetUserdata(p_cursor, temp);
        p_fil_sort_data = * temp;
		XDEBUG_ASSERT(stat == X_OK);
	}

	/* extract filter data */
	if (stat == X_OK) {
		p_filter_data = &(p_fil_sort_data->filter);
	}

	switch(p_filter_data->type) {
		case E_XKEYWORDS_FILTER_TYPE_UNDEF:		/* undefined filter returns all records */
			ret_val = 1;
			break;

		case E_XKEYWORDS_FILTER_STRING_STARTS_WITH:		/* string starts with */
			/* retrieve string from data base */
			if (stat == X_OK) {
				stat = XDB_GetSetStringProp(p_cursor,
					DataBases[p_fil_sort_data->table].string_prop,
					(XCHAR*)temp_string, XKEYWORDS_GET);
				if (stat == XSTATUS_NOT_INITIALIZED) {
					/* ignore uninitialized since this is inevitable
					when using INDEX_AUTO and adding new records*/
					stat = X_OK;
				}
				XDEBUG_ASSERT(stat == X_OK);
			}
			/* compare sub-string to begining of other string */
			if (stat == X_OK) {
				if ( strlen((CSTRING)(p_filter_data->data.string)) >
					strlen((CSTRING)temp_string) ) {
					/* sub-string is longer than other string */
					ret_val = 0;
				}
				else {
					/* chop big string to length of sub-string */
					temp_string[strlen((CSTRING)(p_filter_data->data.string))] = '\0';
					/* compared the chopped strings case insensitive */
					ret_val = (XCHAR)( CaseInsensitiveStringCompare(
						p_filter_data->data.string, temp_string) == 0 );
				}
			}
			break;

		case E_XKEYWORDS_FILTER_NUMBER_EQUALS:			/* number equals */
			if (stat == X_OK) {
				stat = XDB_GetSetNumProp(p_cursor,
					DataBases[p_fil_sort_data->table].numeric_prop,
					0, &temp_long_num, XKEYWORDS_GET);
				if (stat == XSTATUS_NOT_INITIALIZED) {
					/* ignore uninitialized since this is inevitable
					when using INDEX_AUTO and adding new records*/
					stat = X_OK;
				}
				XDEBUG_ASSERT(stat == X_OK);
			}

			if (stat == X_OK) {
			/* check property type, for casting purposes */
				stat = XDB_GetPropInfo(p_cursor,
					DataBases[p_fil_sort_data->table].numeric_prop,
					&prop_length, &prop_flags);
				XDEBUG_ASSERT(stat == X_OK);
			}

			if (stat == X_OK) {
				if (XDB_PROP_FLAGS_BASE_TYPE(prop_flags) == XDB_PROP_USHORT) {
					/* cast to USHORT and compare */
					ret_val = (XCHAR)((XUSHORT)temp_long_num == p_filter_data->data.number);
				}
				else {	/* no casting needed */
					/* compare the numbers */
					ret_val = (XCHAR)(temp_long_num == p_filter_data->data.number);
				}
			}
			break;

		default:
			XDEBUG_ASSERT_ZERO("Filter type unknown");
	}

	return ret_val;
}


/*---------------------------------------------------------------------------*/
PRVFUNC int SortFunc(	_in_ XDB_CURSOR *p_cursor,
						_in_ XUSHORT rec1,
						_in_ XUSHORT rec2) {
/*!<
  \Description: Sorts two records of a given table according to the sort type
  that was set in the index user data:
			E_XKEYWORDS_SORT_TYPE_AB,
			E_XKEYWORDS_SORT_TYPE_NUMERICALLY,
  and the data will be sorted in reverse if "do_reverse" was set to XTRUE

  \Parameters:
      \- p_cursor : pointer to cursor
      \- rec1 : first record to be compared
      \- rec2 : second record to be compared
  \Returns: 1 if rec1 > rec2, -1 if rec1 < rec2 and 0 if rec1 = rec2
\*---------------------------------------------------------------------------*/

	XSTATUS stat = X_OK;

	XKEYWORDS_DATA	keyword_data1, keyword_data2;
	XKEYWORDS_FILTER_AND_SORT_DATA	*p_fil_sort_data = XNULL;
    void ** temp = XNULL;
	XKEYWORDS_SORT_DATA				*p_sort_data = XNULL;
	XCHAR								ret_val = 0;

	XDEBUG_DEFINE_FUNC("SortFunc")

	/* retrieve index user data */
	if (stat == X_OK) {
		stat = _XDB_IndexGetUserdata(p_cursor, temp );
        p_fil_sort_data = * temp ;
		XDEBUG_ASSERT(stat == X_OK);
	}

	/* extract sort data */
	if (stat == X_OK) {
		p_sort_data = &(p_fil_sort_data->sort);
		/* set table initialy, for use of internal function */
		keyword_data1.table = p_fil_sort_data->table;
		keyword_data2.table = p_fil_sort_data->table;
	}

	/* set cursor to first record */
	if (stat == X_OK) {
		stat = XDB_CursorSetRecord(p_cursor, rec1);
		XDEBUG_ASSERT(stat == X_OK);
	}

	/* get the first keyword_data */
	if (stat == X_OK) {
		stat = GetSetDataAtCursor(p_cursor, &keyword_data1, XKEYWORDS_GET);
		/* ignore uninitialized since this is inevitable
			when using INDEX_AUTO and adding new records*/
		XDEBUG_ASSERT((stat == X_OK) || (stat == XSTATUS_NOT_INITIALIZED));
	}

	/* set cursor to second record */
	if (stat == X_OK) {
		stat = XDB_CursorSetRecord(p_cursor, rec2);
		XDEBUG_ASSERT(stat == X_OK);
	}

	/* get the second keyword_data */
	if (stat == X_OK) {
		stat = GetSetDataAtCursor(p_cursor, &keyword_data2, XKEYWORDS_GET);
		/* ignore uninitialized since this is inevitable
			when using INDEX_AUTO and adding new records*/
		XDEBUG_ASSERT((stat == X_OK) || (stat == XSTATUS_NOT_INITIALIZED));
	}

	/* set index sorting function */
	switch(p_sort_data->type) {
		case E_XKEYWORDS_SORT_TYPE_UNDEF:
			ret_val = 0;
			break;

		case E_XKEYWORDS_SORT_TYPE_AB:
			/* compare datum, first by string and then by number */
			if (stat == X_OK) {
				ret_val = CompareStringData(p_cursor, &keyword_data1, &keyword_data2);
				if (ret_val == 0) {	/* strings are equal */
					ret_val = CompareNumericData(p_cursor, &keyword_data1, &keyword_data2);
				}
			}
			break;

		case E_XKEYWORDS_SORT_TYPE_NUMERICALLY:
			/* compare datum, first by number and then by string */
			if (stat == X_OK) {
				ret_val = CompareNumericData(p_cursor, &keyword_data1, &keyword_data2);
				if (ret_val == 0) {	/* numbers are equal */
					ret_val = CompareStringData(p_cursor, &keyword_data1, &keyword_data2);
				}
			}
			break;

		default:
			XDEBUG_ASSERT_ZERO("Sort type unknown");
	}	/* end switch */

	/* check if we need to reverse the sorting */
	if (p_fil_sort_data->sort.data.do_reverse) {
		ret_val = (XCHAR)((-1)*ret_val);
	}

	return ret_val;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS FindKeywordRecordByKey( _in_	XKEYWORDS_INDEX_DATA	*p_index_data,
										_in_	XKEYWORDS_KEY			*p_keyword_key,
										_out_	XUSHORT					*p_index_record) {
/*!<
  \Description: Find a given keyword record in a keyword table.
				NOTE: Assumes that the key is a number and not string.
  \Parameters:
      \- p_index_data : Handle to the keyword table
      \- p_keyword_key	 : The keyword's key.
	  \- p_index_record	 : Points to the index record number if found
  \Returns: XSTATUS_OK             upon successful completion
			XKEYWORDS_ERR_NO_SUCH_KEYWORD	if keyword not found
			other XSTATUS value if other error occured
\*---------------------------------------------------------------------------*/

	XSTATUS		stat = X_OK;	/* return stat */
	XDB_CURSOR	*p_cursor;		/* cursor on current index */


	XDEBUG_DEFINE_FUNC("FindKeywordRecordByKey")

	/* point to general use cursor */
	p_cursor = p_index_data->p_cursor;
	/* make sure handle, and keyword refer to the same table */
	XDEBUG_ASSERT(p_keyword_key->table == p_index_data->table);

	if (stat == X_OK) {
		/* Check if view is sorted or not, and then search for key */
		switch(p_index_data->fil_sort_data.sort.type) {

			case E_XKEYWORDS_SORT_TYPE_UNDEF:	/* not sorted, perform linear search */
			case E_XKEYWORDS_SORT_TYPE_AB:		/* sorted by string, doesn't help us for key search */
				stat = LinearFindByKey(p_cursor, p_keyword_key, p_index_record);
				/* returns XKEYWORDS_ERR_NO_SUCH_KEYWORD if keyword doesn't exist */
				break;

			case E_XKEYWORDS_SORT_TYPE_NUMERICALLY:	/* sorted, perform binary search */
				if (DataBases[p_index_data->table].key_prop ==
					DataBases[p_index_data->table].numeric_prop) {
					stat = BinaryFindByKey(p_cursor, p_keyword_key, p_index_record);
					/* returns XKEYWORDS_ERR_NO_SUCH_KEYWORD if keyword doesn't exist */
				}
				else {
					stat = LinearFindByKey(p_cursor, p_keyword_key, p_index_record);
					/* returns XKEYWORDS_ERR_NO_SUCH_KEYWORD if keyword doesn't exist */
				}
				break;

			default:
				stat = X_ERROR;
				XDEBUG_ASSERT_ZERO("Undefined key sort type");
		}
	}

	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS LinearFindByKey(_in_	XDB_CURSOR		*p_cursor,
								_in_	XKEYWORDS_KEY	*p_given_keyword_key,
								_out_	XUSHORT			*p_index_record) {
/*!<
  \Description: Finds the index record of a keyword, by comparing it's key
  \Parameters:
      \- p_cursor : Cursor into the index
      \- p_given_keyword_key : Pointer to the given keyword key to compare
      \- p_index_record : The index record number of the keyword if found
  \Returns: XSTATUS_OK             upon successful completion
			XKEYWORDS_ERR_NO_SUCH_KEYWORD	if keyword not found
			other XSTATUS value if other error occured
\*---------------------------------------------------------------------------*/

	XDEBUG_DEFINE_FUNC("LinearFindByKey")

	XSTATUS		stat = X_OK;	/* return stat */
	XUSHORT		num = 0;		/* used to hold number of items in index */
	XKEYWORDS_KEY	compared_key;
	XUSHORT		i;				/* iteration index */
	XBOOL		found = XFALSE;/* flag if keyword was found, to end iteration */

	if (stat == X_OK) {
        stat = XDB_IndexGetNumItems(p_cursor, &num);
		XDEBUG_ASSERT(stat == X_OK);
    }

	if (stat == X_OK) {
		/* set table initialy, for use of internal function */
		compared_key.table = p_given_keyword_key->table;

		/* iterate over index entries */
		for (i=0; (i<num && !found && stat==X_OK); i++){

			if (stat == X_OK) {
				/* point cursor to current entries in index */
				stat = XDB_IndexSetItem(p_cursor, i);
				XDEBUG_ASSERT(stat == X_OK);
			}

			/* retrieve key from DB */
			if (stat == X_OK){
				stat = GetKeyAtCursor(p_cursor, &compared_key);
				XDEBUG_ASSERT(stat == X_OK);
			}
			/* compare keys */
			if (stat == X_OK) {
				found = (CompareKeys(p_cursor, p_given_keyword_key, &compared_key) == 0) ? XTRUE : XFALSE;
			}

			if (found == XTRUE) {
				*p_index_record = i;
			}

		}/* end for */
	}

	if (stat==X_OK && !found) {	/* not found */
		stat = XKEYWORDS_ERR_NO_SUCH_KEYWORD;
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS BinaryFindByKey(_in_	XDB_CURSOR		*p_cursor,
								_in_	XKEYWORDS_KEY	*p_given_keyword_key,
								_out_	XUSHORT			*p_index_record) {
/*!<
  \Description: Finds the index record of a keyword, by comparing it's key
  \Parameters:
      \- p_cursor : Cursor into the index
      \- p_given_keyword_key : Pointer to the given keyword key to compare
      \- p_index_record : The index record number of the keyword if found
  \Returns: XSTATUS_OK             upon successful completion
			XKEYWORDS_ERR_NO_SUCH_KEYWORD	if keyword not found
			other XSTATUS value if other error occured
\*---------------------------------------------------------------------------*/

	XDEBUG_DEFINE_FUNC("BinaryFindByKey")

	XSTATUS			stat = X_OK;	/* return stat */
	XKEYWORDS_KEY	compared_key;
	XUSHORT			num = 0;			/* number of items in view */
	XCHAR				comp_res = 0;		/* comparison result */
    XUSHORT			low, high, mid = 0;	/* search cursors */
	XBOOL			found = XFALSE;	/* flag if keyword was found, to end iteration */


	if (stat == X_OK) {
        stat = XDB_IndexGetNumItems(p_cursor, &num);
		XDEBUG_ASSERT(stat == X_OK);
    }

	if (stat == X_OK) {
		/* set table initialy, for use of internal function */
		compared_key.table = p_given_keyword_key->table;
		/* set search cursors initial value */
		low = 0;
		high = (XUSHORT)(num - 1);
		/* search loop */
		while ((stat==X_OK) && (low <= high) && (!found)) {
			/* set middle cursor */
			mid = (XUSHORT)((low+high) / 2);

			if (stat == X_OK) {
				/* point cursor to current entries in index */
				stat = XDB_IndexSetItem(p_cursor, mid);
				XDEBUG_ASSERT(stat == X_OK);
			}

			/* retrieve key from DB */
			if (stat == X_OK){
				stat = GetKeyAtCursor(p_cursor, &compared_key);
				XDEBUG_ASSERT(stat == X_OK);
			}

			/* compare keys */
			if (stat == X_OK) {
				comp_res = CompareKeys(p_cursor, p_given_keyword_key, &compared_key);
			}

			/* decide where to move search cursors */
			if (comp_res < 0) {
				high = (XUSHORT)(mid - 1);
			}
			else if (comp_res > 0) {
				low = (XUSHORT)(mid + 1);
			}
			else {
				/* found the requested key */
				*p_index_record = mid;
				found = XTRUE;
			}
		}
	}

	if (stat==X_OK && !found) {	/* not found */
		stat = XKEYWORDS_ERR_NO_SUCH_KEYWORD;
	}

	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XCHAR CompareKeys(_in_	XDB_CURSOR		*p_cursor,
						_in_	XKEYWORDS_KEY	*p_first_keyword_key,
						_in_	XKEYWORDS_KEY	*p_second_keyword_key) {
/*!<
  \Description: Compares two keyword keys.
				NOTE: Assumes that the key values are numbers
  \Parameters:
	  \- p_cursor : cursor into current index
      \- p_first_keyword_key : pointer to first key to compare
      \- p_second_keyword_key : pointer to second key to compare
  \Returns: 1 if first_key is bigger, -1 if second_key is bigger, 0 if equal
\*---------------------------------------------------------------------------*/

	XDEBUG_DEFINE_FUNC("CompareKeys")

	XSTATUS			stat = X_OK;
	void			*p_first_key_value;
	void			*p_second_key_value;
	XUSHORT			prop_length = 0;
	XDB_PROP_FLAGS	prop_flags = XDB_PROP_UNDEF;
	XCHAR				ret_val = 0;

	XDEBUG_ASSERT(p_first_keyword_key->table == p_second_keyword_key->table);

	if (stat == X_OK) {
		/* check property type, for casting purposes */
		stat = XDB_GetPropInfo(p_cursor,
			DataBases[p_first_keyword_key->table].key_prop, &prop_length, &prop_flags);
		XDEBUG_ASSERT(stat == X_OK);
	}

	if (stat == X_OK) {
		/* set external pointers to internal key values */
		SetPtrToKey(p_first_keyword_key, &p_first_key_value);
		SetPtrToKey(p_second_keyword_key, &p_second_key_value);

		/* perform casting, and compare */
		if (XDB_PROP_FLAGS_BASE_TYPE(prop_flags) == XDB_PROP_USHORT) {
			/* cast to USHORT */
			if (*(XUSHORT*)p_first_key_value > *(XUSHORT*)p_second_key_value) {
				ret_val = 1;
			}
			else if (*(XUSHORT*)p_first_key_value < *(XUSHORT*)p_second_key_value) {
				ret_val = -1;
			}
			else {
				ret_val = 0;
			}
		}
		else {
			/* cast to ULONG */
			if (*(XULONG*)p_first_key_value > *(XULONG*)p_second_key_value) {
				ret_val = 1;
			}
			else if (*(XULONG*)p_first_key_value < *(XULONG*)p_second_key_value) {
				ret_val = -1;
			}
			else {
				ret_val = 0;
			}
		}
	}

	return ret_val;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS FindKeywordRecordByData(_in_	XKEYWORDS_INDEX_DATA	*p_index_data,
										_in_	XKEYWORDS_DATA			*p_keyword_data,
										_out_	XUSHORT					*p_index_record) {
/*!<

  \Description: Find a given keyword record in a keyword table, by searching for data
  \Parameters:
      \- p_index_data : Handle to the keyword table
      \- p_keyword_data : The keyword's data.
	  \- p_index_record: Points to the record number if found
  \Returns: XSTATUS_OK             upon successful completion
			XKEYWORDS_ERR_NO_SUCH_KEYWORD if keyword not found
			other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/

	XSTATUS		stat = X_OK;						/* return stat */
	XDB_CURSOR	*p_cursor;

	XDEBUG_DEFINE_FUNC("FindKeywordRecordByData")

	/* set pointer to cursor */
	p_cursor = p_index_data->p_cursor;

	/* make sure handle, and keyword refer to the same table */
	XDEBUG_ASSERT(p_keyword_data->table == p_index_data->table);

	if (stat == X_OK) {
		/* Check if view is sorted or not, and then search for key */
		switch(p_index_data->fil_sort_data.sort.type) {

			case E_XKEYWORDS_SORT_TYPE_UNDEF:	/* not sorted, perform linear search */
				stat = LinearFindByData(p_cursor, p_keyword_data, p_index_record);
				/* returns XKEYWORDS_ERR_NO_SUCH_KEYWORD if keyword doesn't exist */
				break;

			case E_XKEYWORDS_SORT_TYPE_NUMERICALLY:	/* sorted, perform binary search */
			case E_XKEYWORDS_SORT_TYPE_AB:			/* sorted, perform binary search */
				stat = BinaryFindByData(p_cursor, p_keyword_data,
					 p_index_data->fil_sort_data.sort.type, p_index_record);
				/* returns XKEYWORDS_ERR_NO_SUCH_KEYWORD if keyword doesn't exist */
				break;

			default:
				stat = X_ERROR;
				XDEBUG_ASSERT_ZERO("Undefined data sort type");
		}
	}

	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS LinearFindByData(_in_	XDB_CURSOR		*p_cursor,
								 _in_	XKEYWORDS_DATA	*p_given_keyword_data,
								 _out_	XUSHORT			*p_index_record) {
/*!<
  \Description: Finds the index record of a keyword, by comparing it's data
  \Parameters:
      \- p_cursor : Cursor into the index
      \- p_given_keyword_data : Pointer to the given keyword data to compare
      \- p_index_record : The index record number of the keyword if found
  \Returns: XSTATUS_OK             upon successful completion
			XKEYWORDS_ERR_NO_SUCH_KEYWORD	if keyword not found
			other XSTATUS value if other error occured
\*---------------------------------------------------------------------------*/

	XDEBUG_DEFINE_FUNC("LinearFindByData")

	XSTATUS			stat = X_OK;	/* return stat */
	XUSHORT			num = 0;		/* used to hold number of items in index */
	XKEYWORDS_DATA	compared_data;
	XUSHORT			i;				/* iteration index */
	XBOOL			found = XFALSE;/* flag if keyword was found, to end iteration */


	if (stat == X_OK) {
        stat = XDB_IndexGetNumItems(p_cursor, &num);
		XDEBUG_ASSERT(stat == X_OK);
    }

	if (stat == X_OK) {
		/* set table initialy, for use of internal function */
		compared_data.table = p_given_keyword_data->table;

		/* iterate over index entries */
		for (i=0; (i<num && !found && stat==X_OK); i++){

			if (stat == X_OK) {
				/* point cursor to current entries in index */
				stat = XDB_IndexSetItem(p_cursor, i);
				XDEBUG_ASSERT(stat == X_OK);
			}

			/* retrieve key from DB */
			if (stat == X_OK){
				stat = GetSetDataAtCursor(p_cursor, &compared_data, XKEYWORDS_GET);
				XDEBUG_ASSERT(stat == X_OK);
			}

			/* compare data */
			if (stat == X_OK) {
				/* check if one of the data fields is also a (unique) key */
				if (DataBases[p_given_keyword_data->table].key_prop ==
					DataBases[p_given_keyword_data->table].numeric_prop) {
					/* numeric data field should be unique */
					found = ( CompareNumericData(
						p_cursor, p_given_keyword_data, &compared_data) == 0 ) ? XTRUE : XFALSE;
				}
				else if (DataBases[p_given_keyword_data->table].key_prop ==
					DataBases[p_given_keyword_data->table].string_prop) {
					/* string data field should be unique */
					found = ( CompareStringData(
						p_cursor, p_given_keyword_data, &compared_data) == 0 ) ? XTRUE : XFALSE;
				}
				else {
					/* combination of all data fields should be unique */
					found =	( CompareNumericData(
						p_cursor, p_given_keyword_data, &compared_data)==0
						&& CompareStringData(
						p_cursor, p_given_keyword_data, &compared_data)==0 ) ? XTRUE : XFALSE;
				}
			}

			if (found == XTRUE) {
				*p_index_record = i;
			}

		}/* end for */
	}

	if (stat==X_OK && !found) {	/* not found */
		stat = XKEYWORDS_ERR_NO_SUCH_KEYWORD;
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS BinaryFindByData(_in_	XDB_CURSOR			*p_cursor,
								_in_	XKEYWORDS_DATA		*p_given_keyword_data,
								_in_	XKEYWORDS_SORT_TYPE	sort_type,
								_out_	XUSHORT				*p_index_record) {
/*!<
  \Description: Finds the index record of a keyword, by comparing it's key
  \Parameters:
      \- p_cursor : Cursor into the index
      \- p_given_keyword_data : Pointer to the given keyword data to compare
      \- p_index_record : The index record number of the keyword if found
  \Returns: XSTATUS_OK             upon successful completion
			XKEYWORDS_ERR_NO_SUCH_KEYWORD	if keyword not found
			other XSTATUS value if other error occured
\*---------------------------------------------------------------------------*/

	XDEBUG_DEFINE_FUNC("BinaryFindByData")

	XSTATUS			stat = X_OK;		/* return stat */
	XKEYWORDS_DATA	compared_data;
	XUSHORT			num = 0;			/* number of items in view */
	XKEYWORD_DATA_COMP	comp = XNULL;		/* comparator function to use */
	XCHAR			comp_res = 0;		/* comparison result */
    XUSHORT			low, high, mid;		/* search cursors */
	XBOOL			found = XFALSE;		/* flag if keyword was found, to end iteration */


	/* decide which comparator to use (numeric or string) */
	switch (sort_type) {
		case E_XKEYWORDS_SORT_TYPE_AB:
			comp = CompareStringData;
			break;

		case E_XKEYWORDS_SORT_TYPE_NUMERICALLY:
			comp = CompareNumericData;
			break;

		default:
			stat = X_ERROR;
			XDEBUG_ASSERT_ZERO("Undefined data sort type");
	}

	if (stat == X_OK) {
        stat = XDB_IndexGetNumItems(p_cursor, &num);
		XDEBUG_ASSERT(stat == X_OK);
    }

	if (stat == X_OK) {
		/* set table initialy, for use of internal function */
		compared_data.table = p_given_keyword_data->table;
		/* set search cursors initial value */
		low = 0;
		high = (XUSHORT)(num - 1);
		/* search loop */
		while ((stat==X_OK) && (low <= high) && (!found)) {
			/* set middle cursor */
			mid = (XUSHORT)((low+high) / 2);

			if (stat == X_OK) {
				/* point cursor to current entries in index */
				stat = XDB_IndexSetItem(p_cursor, mid);
				XDEBUG_ASSERT(stat == X_OK);
			}

			/* retrieve data from DB */
			if (stat == X_OK){
				stat = GetSetDataAtCursor(p_cursor, &compared_data, XKEYWORDS_GET);
				XDEBUG_ASSERT(stat == X_OK);
			}

			/* compare dataum */
			if (stat == X_OK) {
				comp_res = comp(p_cursor, p_given_keyword_data, &compared_data);
			}

			/* decide where to move search cursors */
			if (comp_res < 0) {
				high = (XUSHORT)(mid - 1);
			}
			else if (comp_res > 0) {
				low = (XUSHORT)(mid + 1);
			}
			else {
				/* found the requested key */
				*p_index_record = mid;
				found = XTRUE;
			}
		}
	}

	if (stat==X_OK && !found) {	/* not found */
		stat = XKEYWORDS_ERR_NO_SUCH_KEYWORD;
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XCHAR CompareNumericData(_in_	XDB_CURSOR		*p_cursor,
							   _in_	XKEYWORDS_DATA	*p_first_keyword_data,
							   _in_	XKEYWORDS_DATA	*p_second_keyword_data) {
/*!<
  \Description: Compares two keywords numerical datum.
  \Parameters:
	  \- p_cursor : cursor into current index
      \- p_first_keyword_data : pointer to first keyword data to compare
      \- p_second_keyword_data : pointer to second keyword data to compare
  \Returns: 1 if first_keyword numerical data is bigger,
			-1 if second_keyword numerical data is bigger, 0 if equal
\*---------------------------------------------------------------------------*/

	XDEBUG_DEFINE_FUNC("CompareNumericData")

	XSTATUS			stat = X_OK;
	void			*p_first_num_value;		/* pointer to internal numeric data field */
	void			*p_second_num_value;	/* pointer to internal numeric data field */
	XUSHORT			prop_length;
	XDB_PROP_FLAGS	prop_flags;
	XCHAR				ret_val = 0;			/* data is equal until proven otherwise */

	XDEBUG_ASSERT(p_first_keyword_data->table == p_second_keyword_data->table);

	/* check property type, for casting purposes */
	stat = XDB_GetPropInfo(p_cursor,
		DataBases[p_first_keyword_data->table].numeric_prop,
		&prop_length, &prop_flags);
	XDEBUG_ASSERT(stat == X_OK);

	if (stat == X_OK) {
		/* set external pointers to internal numeric data values */
		SetPtrToData(p_first_keyword_data, &p_first_num_value, XNULL);
		SetPtrToData(p_second_keyword_data, &p_second_num_value, XNULL);

		/* check that indeed there is a numeric value in this keyword */
		if ( (p_first_num_value != XNULL) && (p_second_num_value != XNULL) ) {
			/* perform casting, and compare */
			if (XDB_PROP_FLAGS_BASE_TYPE(prop_flags) == XDB_PROP_USHORT) {
				/* cast to USHORT */
				if (*(XUSHORT*)p_first_num_value > *(XUSHORT*)p_second_num_value) {
					ret_val = 1;
				}
				else if (*(XUSHORT*)p_first_num_value < *(XUSHORT*)p_second_num_value) {
					ret_val = -1;
				}
				else {
					ret_val = 0;
				}
			}
			else {
				/* cast to ULONG */
				if (*(XULONG*)p_first_num_value > *(XULONG*)p_second_num_value) {
					ret_val = 1;
				}
				else if (*(XULONG*)p_first_num_value < *(XULONG*)p_second_num_value) {
					ret_val = -1;
				}
				else {
					ret_val = 0;
				}
			}
		}/* end if (p_first_num_value != XNULL) */
	}

	return ret_val;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XCHAR CompareStringData(_in_	XDB_CURSOR		*p_cursor,
								_in_	XKEYWORDS_DATA	*p_first_keyword_data,
								_in_	XKEYWORDS_DATA	*p_second_keyword_data) {
/*!<
  \Description: Compares two keywords data by string.
  \Parameters:
	  \- p_cursor : cursor into current index
      \- p_first_keyword_data : pointer to first keyword data to compare
      \- p_second_keyword_data : pointer to second keyword data to compare
  \Returns: 1 if first_keyword string data is lexicographically bigger,
			-1 if second_keyword string data is lexicographically bigger,
			0 if equal
\*---------------------------------------------------------------------------*/

	XDEBUG_DEFINE_FUNC("CompareStringData")

	XCHAR		*first_string_value;	/* pointer to internal numeric data field */
	XCHAR		*second_string_value;	/* pointer to internal numeric data field */
	XCHAR		ret_val = 0;			/* strings are equal until proven otherwise */
	XUSHORT		num = 0;

	XDB_IndexGetNumItems(p_cursor, &num);
	num++;

	XDEBUG_ASSERT(p_first_keyword_data->table == p_second_keyword_data->table);

	/* set external pointers to internal string data values */
	SetPtrToData(p_first_keyword_data, XNULL, &first_string_value);
	SetPtrToData(p_second_keyword_data, XNULL, &second_string_value);

	/* make sure that these keywords have a string property */
	if ( (first_string_value != XNULL) && (second_string_value != XNULL) ) {
		/* compare strings */
		ret_val = CaseInsensitiveStringCompare(first_string_value, second_string_value);
	}

	return ret_val;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XCHAR CaseInsensitiveStringCompare(_in_	XCHAR	*string1,
										 _in_	XCHAR	*string2) {
/*!<
  \Description: Compares two strings insensitive to their case
  \Parameters:
      \- string1 : first string to compare
      \- string2 : second string to compare
  \Returns: 1 if string1 is lexicographically bigger than string2,
		   -1 if string1 is lexicographically smaller than string2,
		    0 if both strings are lexicographically equal
\*---------------------------------------------------------------------------*/
	XUCHAR	i = 0;
	XUCHAR	length = (XUCHAR)strlen((CSTRING)string1);	/* length of one of the strings */
	XCHAR	ret_val = 0;		/* all strings are equal until proven otherwise */


	for (i=0; i<=length; i++) {
		if ( (ret_val = (XCHAR)((XUCHAR)toupper(string1[i]) - (XUCHAR)toupper(string2[i]))) != 0) {
			return ret_val;
		}
	}

	return 0;
}

/*---------------------------------------------------------------------------*/
/* Debug Functions */

/*---------------------------------------------------------------------------*/
PRVFUNC void XKEYWORDS_DisplayView(_in_ XKEYWORDS_INDEX_DATA *p_index_data){
/*!<
  \Description: Prints out the contents of an xkeyword database
  \Parameters:
      \- p_index_data : handle to the keyword
  \Returns: nothing
\*---------------------------------------------------------------------------*/

	XDEBUG_DEFINE_FUNC("XKEYWORDS_DisplayView")

	XSTATUS stat = X_OK;
	XUSHORT num = 0;
	XDB_CURSOR *p_cursor;
	XKEYWORDS_KEY prev_key, next_key;
	XKEYWORDS_DATA next_data;

	XDEBUG_ASSERT(p_index_data);	/* assert that handle isn't null */

	p_cursor = p_index_data->p_cursor;

	if (stat == X_OK) {
        stat = XDB_IndexGetNumItems(p_cursor, &num);
		XDEBUG_ASSERT(stat == X_OK);
    }

	sprintf(DebugString, "======== View: %s, num_entries = %u ========",
		p_index_data->name, num);
	XDEBUG_HIGH_REPORT_0(0u, DebugString);

	sprintf(DebugString, "Filter type=%s, Sort type=%s",
		FilterTypeStrings[p_index_data->fil_sort_data.filter.type],
		SortTypeStrings[p_index_data->fil_sort_data.sort.type]);
	XDEBUG_HIGH_REPORT_0(0u, DebugString);

	sprintf(DebugString, "      KEYS      \t          DATUM          ");
	XDEBUG_HIGH_REPORT_0(0u, DebugString);


	if (stat == X_OK) {
		XKEYWORDS_KEY_INVALIDATE(prev_key);
		stat = XKEYWORDS_FindNextInView(p_index_data, &prev_key, &next_key, &next_data);

		while ((stat == X_OK) && XKEYWORDS_KEY_IS_VALID(next_key)) {
			XDEBUG_HIGH_REPORT_0(0u, KeywordToString(&next_key, &next_data, (XCHAR*)DebugString));
			prev_key = next_key;
			stat = XKEYWORDS_FindNextInView(p_index_data, &prev_key, &next_key, &next_data);
		}
	}
}


/*---------------------------------------------------------------------------*/
#if (XDEBUG_CONFIG_COMPILE_LEVEL+1 >= XDEBUG_LEVEL_TRACE2+1)
PRVFUNC char *KeywordToString(_in_		XKEYWORDS_KEY	*p_key,
							   _in_		XKEYWORDS_DATA	*p_data,
							   _out_	XCHAR			*string) {
/*!<
  \Description: formats and prints the keyword into a given string
  \Parameters:
      \- p_key : pointer to keyword key
      \- p_data : pointer to keyword data
      \- string : string in which to print the keyword
				NOTE: string must be long enough, overflow is not checked!
  \Returns: the given string
\*---------------------------------------------------------------------------*/

	XDEBUG_DEFINE_FUNC("KeywordToString")

	XKEYWORDS_TABLE		table = E_XKEYWORDS_TABLE_UNDEF;

	if (p_key != XNULL) {
		table = p_key->table;
	}
	else if (p_data != XNULL) {
		table = p_data->table;
	}
	else {
		sprintf((CSTRING)string, "NULL keyword key and data");
	}

	switch(table) {
		case E_XKEYWORDS_TABLE_UNDEF:
			sprintf((CSTRING)string, "Invalid keyword");
			break;

		case E_XKEYWORDS_TABLE_CATEGORY:
			sprintf((CSTRING)string, "Category_key = %d,\tCategory_data = {%d, %s}",
				p_key==XNULL?-1: !XKEYWORDS_KEY_IS_VALID(*p_key)?-1:
					p_key->key_type.category_key.category_label_index,

				p_data==XNULL?-1: !XKEYWORDS_DATA_IS_VALID(*p_data)?-1:
					p_data->key_data.category_data.category_label_index,

				p_data==XNULL?"XNULL": !XKEYWORDS_DATA_IS_VALID(*p_data)?"invalid":
					(CSTRING)p_data->key_data.category_data.category_label_string);
			break;

		case E_XKEYWORDS_TABLE_CREDIT:
			sprintf((CSTRING)string, "Credit_key = %u,\tCredit_data = {%d, %s}",
				p_key==XNULL?-1: !XKEYWORDS_KEY_IS_VALID(*p_key)?-1:
					p_key->key_type.credit_key.name_text_index,

				p_data==XNULL?-1: !XKEYWORDS_DATA_IS_VALID(*p_data)?-1:
					p_data->key_data.credit_data.name_label_index,

				p_data==XNULL?"XNULL": !XKEYWORDS_DATA_IS_VALID(*p_data)?"invalid":
					(CSTRING)p_data->key_data.credit_data.name_text);
			break;

		default:
			sprintf((CSTRING)string, "UNDEFINED TABLE");
			XDEBUG_ASSERT_ZERO("Undefined xkeywords table");
		break;
	}

	return (char*)string;
}
#endif /*(XDEBUG_CONFIG_COMPILE_LEVEL >= XDEBUG_LEVEL_TRACE2)*/

/*===========================================================================*/
PUBFUNC XSTATUS XKEYWORDS_Test(void)
{
	XDEBUG_DEFINE_FUNC("XKEYWORDS_Test")

	XSTATUS					stat = X_OK;
	int i = 0;

	/* category handles */
	XKEYWORDS_HANDLE	h_all_categories=XNULL, h_number_sorted_categories=XNULL,
						h_name_sorted_categories=XNULL, h_name_filtered_categories=XNULL,
						h_number_filtered_categories;

	/* credit handles */
	XKEYWORDS_HANDLE	h_all_credits=XNULL,h_name_sorted_credits=XNULL,
						h_number_sorted_credits=XNULL,h_name_filtered_credits=XNULL,
						h_number_filtered_credits=XNULL;

	/* keywords for insertion and deletion */
	XKEYWORDS_DATA		temp_data;
	XKEYWORDS_KEY		temp_key ,keyword_key1,keyword_key2,keyword_key3,
		keyword_key4,keyword_key5,keyword_key6,keyword_key7,keyword_key8;

	/* keywords for iteration */
	XKEYWORDS_KEY		prev_key, next_key;
	XKEYWORDS_DATA		next_data;

	/* filter and sort structs */
	XKEYWORDS_FILTER_DATA	filter;
	XKEYWORDS_SORT_DATA		sort;

	/*---------------------------------------------------------------------------*/

	memset(&temp_data, 0, sizeof(temp_data));
	memset(&temp_key, 0, sizeof(temp_key));
	memset(&keyword_key1, 0, sizeof(keyword_key1));
	memset(&keyword_key2, 0, sizeof(keyword_key2));
	memset(&keyword_key3, 0, sizeof(keyword_key3));
	memset(&keyword_key4, 0, sizeof(keyword_key4));
	memset(&keyword_key5, 0, sizeof(keyword_key5));
	memset(&keyword_key6, 0, sizeof(keyword_key6));
	memset(&keyword_key7, 0, sizeof(keyword_key7));
	memset(&keyword_key8, 0, sizeof(keyword_key8));
	memset(&prev_key, 0, sizeof(prev_key));
	memset(&next_key, 0, sizeof(next_key));
	memset(&next_data, 0, sizeof(next_data));
	memset(&filter, 0, sizeof(filter));
	memset(&sort, 0, sizeof(sort));

	for (i=0; i<20; i++) {
		/* open all_category view */
		if (stat == X_OK) {
			stat = XKEYWORDS_Open ( E_XKEYWORDS_TABLE_CATEGORY,
									&h_all_categories,
									(XCHAR*)"all_categories");
		}
		if (stat == X_OK) {
			stat = XKEYWORDS_Close (h_all_categories);
		}
		XDEBUG_ASSERT(stat == X_OK);
	}


	/* open all_category view */
	if (stat == X_OK) {
		stat = XKEYWORDS_Open ( E_XKEYWORDS_TABLE_CATEGORY,
									&h_all_categories,
									(XCHAR*)"all_categories");
	}
	filter.type = E_XKEYWORDS_FILTER_TYPE_UNDEF;
	sort.type = E_XKEYWORDS_SORT_TYPE_UNDEF;
	sort.data.do_reverse = XFALSE;
	if (stat == X_OK) {
		stat = XKEYWORDS_SetFilterSortData(h_all_categories, &filter, &sort);
	}

	/* open number_sorted_category view */
	if (stat == X_OK) {
		stat = XKEYWORDS_Open ( E_XKEYWORDS_TABLE_CATEGORY,
									&h_number_sorted_categories,
									(XCHAR*)"number_sorted_categories");
	}
	filter.type = E_XKEYWORDS_FILTER_TYPE_UNDEF;
	sort.type = E_XKEYWORDS_SORT_TYPE_NUMERICALLY;
	sort.data.do_reverse = XFALSE;
	if (stat == X_OK) {
		stat = XKEYWORDS_SetFilterSortData(h_number_sorted_categories, &filter, &sort);
	}


	/* open name_sorted_category view */
	if (stat == X_OK) {
		stat = XKEYWORDS_Open ( E_XKEYWORDS_TABLE_CATEGORY,
									&h_name_sorted_categories,
									(XCHAR*)"name_sorted_categories");
	}
	filter.type = E_XKEYWORDS_FILTER_TYPE_UNDEF;
	sort.type = E_XKEYWORDS_SORT_TYPE_AB;
	sort.data.do_reverse = XFALSE;
	if (stat == X_OK) {
		stat = XKEYWORDS_SetFilterSortData(h_name_sorted_categories, &filter, &sort);
	}


	/* open name filtered_category view */
	if (stat == X_OK) {
		stat = XKEYWORDS_Open ( E_XKEYWORDS_TABLE_CATEGORY,
									&h_name_filtered_categories,
									(XCHAR*)"name_filtered_categories");
	}
	filter.type = E_XKEYWORDS_FILTER_STRING_STARTS_WITH;
	strcpy((CSTRING)filter.data.string, "inter");
	sort.type = E_XKEYWORDS_SORT_TYPE_AB;
	sort.data.do_reverse = XFALSE;
	if (stat == X_OK) {
		stat = XKEYWORDS_SetFilterSortData(h_name_filtered_categories, &filter, &sort);
	}

	/* open number filtered_category view */
	if (stat == X_OK) {
		stat = XKEYWORDS_Open ( E_XKEYWORDS_TABLE_CATEGORY,
									&h_number_filtered_categories,
									(XCHAR*)"number_filtered_categories");
	}
	filter.type = E_XKEYWORDS_FILTER_NUMBER_EQUALS;
	filter.data.number = 1;
	sort.type = E_XKEYWORDS_SORT_TYPE_NUMERICALLY;
	sort.data.do_reverse = XFALSE;
	if (stat == X_OK) {
		stat = XKEYWORDS_SetFilterSortData(h_number_filtered_categories, &filter, &sort);
	}

	/* dump all keywords tables */
	XKEYWORDS_DisplayAll();

	/* delete old records */
	if (stat == X_OK) {
		XKEYWORDS_KEY_INVALIDATE(prev_key);
		stat = XKEYWORDS_FindNextInView(h_all_categories, &prev_key, &next_key, &next_data);

		while (stat==X_OK && XKEYWORDS_KEY_IS_VALID(next_key) ) {
			stat = XKEYWORDS_DeleteKeyword(h_all_categories, &next_key);
			if (stat == X_OK) {
				XKEYWORDS_KEY_INVALIDATE(prev_key);
				stat = XKEYWORDS_FindNextInView(h_all_categories, &prev_key, &next_key, &next_data);
			}
		}
	}

	XKEYWORDS_DisplayAll();

	/* set category keyword */
	temp_data.table = E_XKEYWORDS_TABLE_CATEGORY;
	temp_data.key_data.category_data.category_label_index = 1;
	strcpy((CSTRING)temp_data.key_data.category_data.category_label_string, "Movies");
	/* add keyword to all_category view */
	if (stat == X_OK) {
		stat =XKEYWORDS_AddKeyword(h_all_categories,&temp_data,&keyword_key1);
	}

	/* set category keyword */
	temp_data.table = E_XKEYWORDS_TABLE_CATEGORY;
	temp_data.key_data.category_data.category_label_index = 2;
	strcpy((CSTRING)temp_data.key_data.category_data.category_label_string, "Sports");
	/* add keyword to all_category view */
	if (stat == X_OK || stat==XKEYWORDS_ERR_KEYWORD_EXISTS) {
		stat = X_OK;
		stat =XKEYWORDS_AddKeyword(h_all_categories,&temp_data,&keyword_key2);
	}

	/* set category keyword */
	temp_data.table = E_XKEYWORDS_TABLE_CATEGORY;
	temp_data.key_data.category_data.category_label_index = 3;
	strcpy((CSTRING)temp_data.key_data.category_data.category_label_string, "Interests");
	/* add keyword to all_category view */
	if (stat == X_OK || stat==XKEYWORDS_ERR_KEYWORD_EXISTS) {
		stat = X_OK;
		stat =XKEYWORDS_AddKeyword(h_all_categories,&temp_data,&keyword_key3);
	}

	/* set category keyword */
	temp_data.table = E_XKEYWORDS_TABLE_CATEGORY;
	temp_data.key_data.category_data.category_label_index = 4;
	strcpy((CSTRING)temp_data.key_data.category_data.category_label_string, "Lifestyles");
	/* add keyword to all_category view */
	if (stat == X_OK || stat==XKEYWORDS_ERR_KEYWORD_EXISTS) {
		stat = X_OK;
		stat =XKEYWORDS_AddKeyword(h_all_categories,&temp_data,&keyword_key4);
	}



	/* test iteration */
	prev_key = keyword_key4;
	if (stat == X_OK) {
		stat = XKEYWORDS_FindNextInView(
			h_name_sorted_categories, &prev_key, &next_key, &temp_data );
		prev_key = next_key;
	}

	if (stat == X_OK) {
		stat = XKEYWORDS_FindNextInView(
			h_name_sorted_categories, &prev_key, &next_key, &temp_data );
		prev_key = next_key;
	}

	if (stat == X_OK) {
		stat = XKEYWORDS_FindNextInView(
			h_name_sorted_categories, &prev_key, &next_key, &temp_data );
		prev_key = next_key;
	}

	if (stat == X_OK) {
		stat = XKEYWORDS_FindNextInView(
			h_name_sorted_categories, &prev_key, &next_key, &temp_data );
	}


	/* set category keyword */
	temp_data.table = E_XKEYWORDS_TABLE_CATEGORY;
	temp_data.key_data.category_data.category_label_index = 6;
	strcpy((CSTRING)temp_data.key_data.category_data.category_label_string, "Aboriginies");

	/* add keyword to name_sorted_category view */
	if (stat == X_OK || stat==XKEYWORDS_ERR_KEYWORD_EXISTS) {
		stat = X_OK;
		stat =XKEYWORDS_AddKeyword(h_name_sorted_categories,&temp_data,&keyword_key6);
	}


	/* set category keyword */
	temp_data.table = E_XKEYWORDS_TABLE_CATEGORY;
	temp_data.key_data.category_data.category_label_index = 7;
	strcpy((CSTRING)temp_data.key_data.category_data.category_label_string, "Magpies");
	/* add keyword to name_sorted_category view */
	if (stat == X_OK || stat==XKEYWORDS_ERR_KEYWORD_EXISTS) {
		stat = X_OK;
		stat =XKEYWORDS_AddKeyword(h_name_sorted_categories,&temp_data,&keyword_key7);
	}


	/* set category keyword */
	temp_data.table = E_XKEYWORDS_TABLE_CATEGORY;
	temp_data.key_data.category_data.category_label_index = 8;
	strcpy((CSTRING)temp_data.key_data.category_data.category_label_string, "human eyes");
	/* add keyword to name_sorted_category view */
	if (stat == X_OK || stat==XKEYWORDS_ERR_KEYWORD_EXISTS) {
		stat = X_OK;
		stat =XKEYWORDS_AddKeyword(h_name_sorted_categories,&temp_data,&keyword_key8);
	}


	XKEYWORDS_DisplayAll();


	/* delete an existing keyword from all_categories */
	if (stat == X_OK) {
		stat = XKEYWORDS_DeleteKeyword(h_all_categories, &keyword_key4);
	}


	XKEYWORDS_DisplayAll();

	/* delete a non-existing keyword from all_categories */
	if (stat == X_OK) {
		stat = XKEYWORDS_DeleteKeyword(h_all_categories, &keyword_key4);
	}

	if (stat == XKEYWORDS_ERR_NO_SUCH_KEYWORD) {
		stat = X_OK;
	}

	XKEYWORDS_DisplayAll();

	/* get keyword data */
	if (stat == X_OK) {
		stat = XKEYWORDS_GetKeyword (h_all_categories,&keyword_key3,&temp_data);
	}
	if (stat == X_OK && XKEYWORDS_KEY_IS_VALID(temp_data) ) {

		XDEBUG_HIGH_REPORT_1(0u, "Got keyword, the data is: %s\n", temp_data.key_data.category_data.category_label_string);
	}

	/* add duplicate keyword */
	if (stat == X_OK) {
		stat =XKEYWORDS_AddKeyword(h_all_categories,&temp_data,&temp_key);
		if (stat == XKEYWORDS_ERR_KEYWORD_EXISTS) {	/* found the duplicity */
			stat = X_OK;	/* for rest of tests */
		}
	}

	XKEYWORDS_DisplayAll();

	/* set category keyword */
	temp_data.table = E_XKEYWORDS_TABLE_CATEGORY;
	temp_data.key_data.category_data.category_label_index = 5;
	strcpy((CSTRING)temp_data.key_data.category_data.category_label_string, "Internet Games");
	/* add new keyword to sorted_categories */
	if (stat == X_OK) {
		stat =XKEYWORDS_AddKeyword(h_name_sorted_categories,&temp_data,&keyword_key5);
	}

	XKEYWORDS_DisplayAll();

	/* delete a keyword from sorted_categories */
	if (stat == X_OK) {
		XKEYWORDS_DeleteKeyword(h_name_sorted_categories, &keyword_key3);
	}

	XKEYWORDS_DisplayAll();


	if(stat == X_OK) {
		stat = XKEYWORDS_Close ( h_all_categories);
	}

	if(stat == X_OK) {
		stat = XKEYWORDS_Close ( h_name_sorted_categories);
	}

	if(stat == X_OK) {
		stat = XKEYWORDS_Close ( h_number_sorted_categories);
	}

	if(stat == X_OK) {
		stat = XKEYWORDS_Close ( h_name_filtered_categories);
	}

	if(stat == X_OK) {
		stat = XKEYWORDS_Close ( h_number_filtered_categories);
	}

	XKEYWORDS_DisplayAll();

/*---------------------------------------------------------------------------*/
/* tests for credits */

/* open all_credit view */
	if (stat == X_OK) {
		stat = XKEYWORDS_Open ( E_XKEYWORDS_TABLE_CREDIT,
									&h_all_credits,
									(XCHAR*)"all_credits");
	}

	filter.type = E_XKEYWORDS_FILTER_TYPE_UNDEF;
	sort.type = E_XKEYWORDS_SORT_TYPE_UNDEF;
	sort.data.do_reverse = XFALSE;
	if (stat == X_OK) {
		stat = XKEYWORDS_SetFilterSortData(h_all_credits, &filter, &sort);
	}

	/* open name_sorted_credit view */
	if (stat == X_OK) {
		stat = XKEYWORDS_Open ( E_XKEYWORDS_TABLE_CREDIT,
									&h_name_sorted_credits,
									(XCHAR*)"name_sorted_credits");
	}
	filter.type = E_XKEYWORDS_FILTER_TYPE_UNDEF;
	sort.type = E_XKEYWORDS_SORT_TYPE_AB;
	sort.data.do_reverse = XFALSE;
	if (stat == X_OK) {
		stat = XKEYWORDS_SetFilterSortData(h_name_sorted_credits, &filter, &sort);
	}

	/* open number_sorted_credit view */
	if (stat == X_OK) {
		stat = XKEYWORDS_Open ( E_XKEYWORDS_TABLE_CREDIT,
									&h_number_sorted_credits,
									(XCHAR*)"number_sorted_credits");
	}
	filter.type = E_XKEYWORDS_FILTER_TYPE_UNDEF;
	sort.type = E_XKEYWORDS_SORT_TYPE_NUMERICALLY;
	sort.data.do_reverse = XFALSE;
	if (stat == X_OK) {
		stat = XKEYWORDS_SetFilterSortData(h_number_sorted_credits, &filter, &sort);
	}

	/* open name filtered_credit view */
	if (stat == X_OK) {
		stat = XKEYWORDS_Open ( E_XKEYWORDS_TABLE_CREDIT,
									&h_name_filtered_credits,
									(XCHAR*)"name_filtered_credits");
	}
	filter.type = E_XKEYWORDS_FILTER_STRING_STARTS_WITH;
	strcpy((CSTRING)filter.data.string, "rob");
	sort.type = E_XKEYWORDS_SORT_TYPE_NUMERICALLY;
	sort.data.do_reverse = XFALSE;
	if (stat == X_OK) {
		stat = XKEYWORDS_SetFilterSortData(h_name_filtered_credits, &filter, &sort);
	}

	/* open number filtered_credit view */
	if (stat == X_OK) {
		stat = XKEYWORDS_Open ( E_XKEYWORDS_TABLE_CREDIT,
									&h_number_filtered_credits,
									(XCHAR*)"number_filtered_credits");
	}
	filter.type = E_XKEYWORDS_FILTER_NUMBER_EQUALS;
	filter.data.number = 1;
	sort.type = E_XKEYWORDS_SORT_TYPE_NUMERICALLY;
	sort.data.do_reverse = XFALSE;
	if (stat == X_OK) {
		stat = XKEYWORDS_SetFilterSortData(h_number_filtered_credits, &filter, &sort);
	}

	XKEYWORDS_DisplayAll();

	/* delete old records */
	if (stat == X_OK) {
		XKEYWORDS_KEY_INVALIDATE(prev_key);
		stat = XKEYWORDS_FindNextInView(h_all_credits, &prev_key, &next_key, &next_data);

		while (stat == X_OK && XKEYWORDS_KEY_IS_VALID(next_key)) {
			stat = XKEYWORDS_DeleteKeyword(h_all_credits, &next_key);
			if (stat == X_OK) {
				XKEYWORDS_KEY_INVALIDATE(prev_key);
				stat = XKEYWORDS_FindNextInView(h_all_credits, &prev_key, &next_key, &next_data);
			}
		}
	}

	if (stat == XKEYWORDS_ERR_NO_SUCH_KEYWORD) {	/* probably reached end of iteration */
		stat = X_OK;
	}

	XKEYWORDS_DisplayAll();

	/* add some credits to all_category view */
	/* set credit keyword */
	temp_data.table = E_XKEYWORDS_TABLE_CREDIT;
	temp_data.key_data.credit_data.name_label_index = 1;
	strcpy((CSTRING)temp_data.key_data.credit_data.name_text, "Quentin Tarantino");
	/* add to all_credits view */
	if (stat == X_OK) {
		stat =XKEYWORDS_AddKeyword(h_all_credits,&temp_data,&keyword_key1);
	}

	/* set credit keyword */
	temp_data.table = E_XKEYWORDS_TABLE_CREDIT;
	temp_data.key_data.credit_data.name_label_index = 1;
	strcpy((CSTRING)temp_data.key_data.credit_data.name_text, "robert De-Niro");
	/* add to all_credits view */
	if (stat == X_OK || stat==XKEYWORDS_ERR_KEYWORD_EXISTS) {
		stat = X_OK;
		stat =XKEYWORDS_AddKeyword(h_all_credits,&temp_data,&keyword_key2);
	}

	/* set credit keyword */
	temp_data.table = E_XKEYWORDS_TABLE_CREDIT;
	temp_data.key_data.credit_data.name_label_index = 3;
	strcpy((CSTRING)temp_data.key_data.credit_data.name_text, "Sharon Stone");
	/* add to all_credits view */
	if (stat == X_OK || stat==XKEYWORDS_ERR_KEYWORD_EXISTS) {
		stat = X_OK;
		stat =XKEYWORDS_AddKeyword(h_all_credits,&temp_data,&keyword_key3);
	}

	/* set credit keyword */
	temp_data.table = E_XKEYWORDS_TABLE_CREDIT;
	temp_data.key_data.credit_data.name_label_index = 4;
	strcpy((CSTRING)temp_data.key_data.credit_data.name_text, "Dykla Bogoch Zentner");
	/* add to all_credits view */
	if (stat == X_OK || stat==XKEYWORDS_ERR_KEYWORD_EXISTS) {
		stat = X_OK;
		stat =XKEYWORDS_AddKeyword(h_all_credits,&temp_data,&keyword_key4);
	}

	/* set credit keyword */
	temp_data.table = E_XKEYWORDS_TABLE_CREDIT;
	temp_data.key_data.credit_data.name_label_index = 3;
	strcpy((CSTRING)temp_data.key_data.credit_data.name_text, "robert De-Niro");
	/* add to all_credits view */
	if (stat == X_OK || stat==XKEYWORDS_ERR_KEYWORD_EXISTS) {
		stat = X_OK;
		stat =XKEYWORDS_AddKeyword(h_all_credits,&temp_data,&keyword_key6);
	}

	/* set credit keyword */
	temp_data.table = E_XKEYWORDS_TABLE_CREDIT;
	temp_data.key_data.credit_data.name_label_index = 4;
	strcpy((CSTRING)temp_data.key_data.credit_data.name_text, "Sharon Stone");
	/* add to all_credits view */
	if (stat == X_OK || stat==XKEYWORDS_ERR_KEYWORD_EXISTS) {
		stat = X_OK;
		stat =XKEYWORDS_AddKeyword(h_all_credits,&temp_data,&keyword_key7);
	}


	XKEYWORDS_DisplayAll();

	/* delete a keyword from all_credits */
	if (stat == X_OK) {
		stat = XKEYWORDS_DeleteKeyword(h_all_credits, &keyword_key4);
	}

	XKEYWORDS_DisplayAll();

	/* delete a non-existing keyword from all_categories */
	if (stat == X_OK) {
		stat = XKEYWORDS_DeleteKeyword(h_all_credits, &keyword_key4);
	}

	if (stat == XKEYWORDS_ERR_NO_SUCH_KEYWORD) {
		stat = X_OK;
	}

	XKEYWORDS_DisplayAll();

	if (stat == X_OK) {
		stat = XKEYWORDS_GetKeyword (h_all_credits,&keyword_key3,&temp_data);
	}
	if (stat == X_OK && XKEYWORDS_KEY_IS_VALID(temp_data) ) {

		XDEBUG_HIGH_REPORT_1(0u, "Got keyword, the data is: %s\n", temp_data.key_data.credit_data.name_text);
	}

	/* add duplicate keyword */
	if (stat == X_OK) {
		stat =XKEYWORDS_AddKeyword(h_all_credits,&temp_data,&temp_key);
		if (stat == XKEYWORDS_ERR_KEYWORD_EXISTS) {	/* found the duplicity */
			stat = X_OK;	/* for rest of tests */
		}
	}


	XKEYWORDS_DisplayAll();

	/* set credit keyword */
	temp_data.table = E_XKEYWORDS_TABLE_CREDIT;
	temp_data.key_data.credit_data.name_label_index = 5;
	strcpy((CSTRING)temp_data.key_data.credit_data.name_text, "ROBERT Benini");
	/* add new keyword to sorted_credits */
	if (stat == X_OK) {
		stat =XKEYWORDS_AddKeyword(h_name_sorted_credits,&temp_data,&keyword_key5);
	}

	XKEYWORDS_DisplayAll();

	/* delete a keyword from sorted_credits */
	if (stat == X_OK) {
		XKEYWORDS_DeleteKeyword(h_name_sorted_credits, &keyword_key3);
	}


	/* dump all keywords tables */

	XKEYWORDS_DisplayAll();


	if(stat == X_OK) {
		stat = XKEYWORDS_Close ( h_all_credits);
	}

	if(stat == X_OK) {
		stat = XKEYWORDS_Close ( h_name_sorted_credits);
	}

	if(stat == X_OK) {
		stat = XKEYWORDS_Close ( h_number_sorted_credits);
	}

	if(stat == X_OK) {
		stat = XKEYWORDS_Close ( h_name_filtered_credits);
	}

	if(stat == X_OK) {
		stat = XKEYWORDS_Close ( h_number_filtered_credits);
	}

	/* dump all keywords tables */
	XKEYWORDS_DisplayAll();

	if(stat == X_OK) {
		stat = XKEYWORDS_Term();
	}

	/* dump all keywords tables */
	XKEYWORDS_DisplayAll();


	return stat;
}
