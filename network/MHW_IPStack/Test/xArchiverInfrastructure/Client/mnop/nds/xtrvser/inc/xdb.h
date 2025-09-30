#ifndef XDBAPI_H
#define XDBAPI_H

/*****************************************/
/* Errors					             */
/*****************************************/

#define W_XDB_INVALID_INDEX		DB_ERR_NO_REC
#define XDB_CFG_MAX_TIME_NO_FLUSH_TO_DISK  (MILI_PER_HOUR*6)

/*****************************************/
/* Databases used in the system          */
/*****************************************/

#define XDB_MAXDBS 10

enum _databases {
	XDB_XINFO					= 1,
    XDB_XCLIENT					= 2,
	XDB_CRIDDB					= 3,
	XDB_PPVMAN					= 4,
	XDB_XSETUP					= 5,
	XDB_XKEYWORDS_CATEGORIES	= 6,
	XDB_XKEYWORDS_CREDITS		= 7,
    XDB_CMDHIST                 = 8,
	XDB_LASTDB
};

/*****************************************/
/* define handles for various DB objects */
/*****************************************/

struct _xdb_table;
typedef struct _xdb_table XDB_TABLE;

struct _xdb_index;
typedef struct _xdb_index XDB_INDEX;

struct _xdb;
typedef struct _xdb XDB;

struct _xdb_client;
typedef struct _xdb_client XDB_CLIENT;

struct _xdb_cursor;
typedef struct _xdb_cursor XDB_CURSOR;

/*******************************/
/* types used to define tables */
/*******************************/

typedef enum _xdb_prop_flags
{
	/* prop flags may include only one of the following base types */

	XDB_PROP_CHAR		= 1,
	XDB_PROP_UCHAR		= 2,
	XDB_PROP_SHORT		= 3,
	XDB_PROP_USHORT		= 4,
	XDB_PROP_LONG		= 5,
	XDB_PROP_ULONG		= 6,


	/* prop flags may also be 'OR'ed with the following */

	XDB_PROP_STRING		= 0x10,		/* treat CHAR field as a null-terminated string      */

	XDB_PROP_PRIMARY	= 0x20,		/* keep this prop cached in RAM at all times		 */

	XDB_PROP_NULLMAP	= 0x40,		/* add one of these as PRIMARY, ULONG and maxlen = 	 */
									/*   (MAXPROPID+2)/32 to use DB_PropIsNull(), 		 */
									/*   DB_AllocRec() and DB_FreeRec() functions		 */

	XDB_PROP_CHECKSUM	= 0x80,		/* add one of these as PRIMARY, ULONG and maxlen =1  */
									/*   to check for CHKSUM errors on records			 */

	XDB_PROP_SEQ		= 0x100,	/* add one of these as PRIMARY, ULONG and maxlen =1  */
									/*   to assign a sequential number to each record	 */

	XDB_PROP_VERSION	= 0x200,	/* add one of these as PRIMARY, USHORT and maxlen =1 */
									/* to assign a version number to each record. See    */
									/* also DB_Commit() ...								 */

	XDB_PROP_INDEX		= 0x400,	/* create an index on this property using the        */
									/* default collating rules							 */

    XDB_PROP_INDEX_AUTO = 0x800    /* the index should automatically update             */

} XDB_PROP_FLAGS;

#define XDB_PROP_FLAGS_BASE_TYPE(f)		(f & 0x0f)
#define XDB_PROP_FLAGS_IS_SPECIAL(f)	(f & (XDB_PROP_VERSION | XDB_PROP_SEQ | XDB_PROP_CHECKSUM | XDB_PROP_NULLMAP))
#define XDB_PROP_FLAGS_IS_NUMERIC(f)	(!(XDB_PROP_FLAGS_IS_SPECIAL(f)) && (!(f & XDB_PROP_STRING)))
#define XDB_PROP_FLAGS_IS_STRING(f)		(!(XDB_PROP_FLAGS_IS_SPECIAL(f)) && (f & XDB_PROP_STRING))
#define XDB_PROP_FLAGS_IS_PRIMARY(f)	(f & XDB_PROP_PRIMARY)
#define XDB_PROP_FLAGS_IS_SECONDARY(f)	(!(f & XDB_PROP_PRIMARY))

#define XDB_PROP_BASE_TYPE(p)			XDB_PROP_FLAGS_BASE_TYPE(p->flags)

typedef struct _xdb_prop
{
	XUCHAR			id;			/* a unique id for this prop */
	XDB_PROP_FLAGS	flags;		/* the type of prop (see DB_PROP_FLAGS) */
	XUSHORT			maxlen;		/* >1 if an array of items is desired */
} XDB_PROP;

typedef struct _xdb_tbl_init
{
	XUSHORT		id;				/* the index of this db within the db */
	XUSHORT		schema;
	XCHAR		filename[32];
	XUCHAR		num_props;
	XDB_PROP	*props;
	XSHORT		max_records;
	XSHORT		max_cached;		/* number of records whose secondary data is cached */
	XUCHAR		max_clients;	/* maximum number of clients opened on the database */
} XDB_TABLE_INIT;

/********************************/
/* types used to define indexes */
/********************************/

typedef int (*XDB_INDEX_SORT)(XDB_INDEX *index, const XUSHORT rec1, const XUSHORT rec2);
typedef int (*XDB_INDEX_FILTER)(XDB_INDEX *index, const XUSHORT rec);

typedef enum _xdb_index_flags
{
    XDB_INDEX_AUTO  =   1
} XDB_INDEX_FLAGS;


/******************************************************
An index
Callback functions do not work efficiently between O-Code
and native code. Therefore, indexes for databases defined
in O-Code will use strings to designate sorting and
filtering. Callback functions are still available for
*******************************************************/

typedef enum _index_flags
{
	INDEX_MANUAL = 0,
	INDEX_AUTO,
	INDEX_SEMI_AUTO
} INDEX_FLAGS;

typedef struct _index_init {
	XUSHORT			id;
	XUSHORT			table_id;
	XCHAR			*sort;
	XCHAR			*filter;
	INDEX_FLAGS		flags;
	XUCHAR			max_clients; /* maximum number of clients opened on this index */
	XDB_TABLE		*_tbl;		 /* leave this as NULL */
} XDB_INDEX_INIT;

/*************************************/
/* types used to define transactions */
/*************************************/

typedef struct _xdb_trans_init {
	XULONG		size;			/* RAM to allocate for transaction logging */
	XCHAR		*file_name;		/* FILE to use for transaction logging */
} XDB_TRANS_INIT;

/*************************************/
/* types used to define the database */
/*************************************/

typedef struct _xdb_rec_id {
	XUSHORT			recnum;
	XULONG			id;
} XDB_REC_ID;

typedef struct _xdb_init {
	XUSHORT			id;
	XULONG			version;
	XDB_TABLE_INIT	*tbl_inits;
	XUSHORT			num_tables;
	XDB_INDEX_INIT	*index_inits;
	XUSHORT			num_indexes;
	XUSHORT			num_cursors;
	XUSHORT			num_clients;
	XDB_TRANS_INIT	*trans_init;
	XLONG			max_lock_milli;	/* maximum time that a lock can stay locked */
	XLONG			flush_milli;	/* flush all changes to disk every flush_milli */
/*	XCHAR			*mem_pool;	*/	/* pointer to pool of memory for use by database */
} XDB_INIT;

XSTATUS XDB_Init(void);

XSTATUS XDB_Term(void);

XSTATUS XDB_Delete(XCHAR *filename);

XSTATUS XDB_DBInit(
	XDB_INIT		*init
);

XSTATUS XDB_DBTerm(
	XUSHORT			xdb_id
);

XSTATUS XDB_DBGetInit(
	XDB_CLIENT		*client,
	XDB_INIT		**init
);

XSTATUS XDB_ClientAdd(
	XUSHORT			xdb_id, 
	XDB_CLIENT		**client,
	XBOOL			multithread
);

XSTATUS XDB_ClientRemove(
	XDB_CLIENT		*client
);

XSTATUS XDB_CursorAdd(
	XDB_CLIENT		*client,
	XDB_CURSOR		**cursor
);

XSTATUS XDB_CursorGetClient(
	XDB_CURSOR		*cursor,
	XDB_CLIENT		**client
);

XSTATUS XDB_CursorRemove(
	XDB_CURSOR		*cursor
);

XSTATUS XDB_CursorSetTable(
	XDB_CURSOR		*cursor,
	XUSHORT			table_id
);

XSTATUS XDB_CursorGetTable(
	XDB_CURSOR		*cursor,
	XUSHORT			*table_id
);

XSTATUS XDB_CursorSetIndex(
	XDB_CURSOR		*cursor,
	XUSHORT			index_id
);

XSTATUS XDB_CursorGetIndex(
	XDB_CURSOR		*cursor,
	XUSHORT			*index_id
);

XSTATUS XDB_CursorSetRecord(
	XDB_CURSOR		*cursor,
	XUSHORT			rownum
);

XSTATUS XDB_CursorGetRecord(
	XDB_CURSOR		*cursor,
	XUSHORT			*rownum
);

XSTATUS XDB_AllocRec(
	XDB_CURSOR		*cursor
);

XSTATUS XDB_FreeRec(
	XDB_CURSOR		*cursor
);

XSTATUS XDB_IsAlloc(
	XDB_CURSOR		*xdb,
	XBOOL			*alloc
);

XSTATUS XDB_IndexGetNumItems(
	XDB_CURSOR		*cursor,
	XUSHORT			*num
);

XSTATUS XDB_IndexSetItem(
	XDB_CURSOR		*cursor,
	XUSHORT			index
);

XSTATUS XDB_IndexGetItem(
	XDB_CURSOR		*cursor,
	XUSHORT			*index
);

XSTATUS XDB_WriteLock(
	XDB_CLIENT		*client
);

#ifdef SEM_DEBUG
PUBFUNC XSTATUS DEBUG_XDB_WriteLock (_in_ char       *File,
                                        _in_ XLONG      Line,
                                        XDB_CLIENT		*client);
#define XDB_WriteLock(_client) DEBUG_XDB_WriteLock(__FILE__, __LINE__, _client)
#endif /* SEM_DEBUG */

XSTATUS XDB_WriteUnlock(
	XDB_CLIENT		*client
);
#ifdef SEM_DEBUG
PUBFUNC XSTATUS DEBUG_XDB_WriteUnlock (_in_ char       *File,
                                        _in_ XLONG      Line,
                                        XDB_CLIENT		*client);
#define XDB_WriteUnlock(_client) DEBUG_XDB_WriteUnlock(__FILE__, __LINE__, _client)
#endif /* SEM_DEBUG */


XSTATUS XDB_ReadLock(
	XDB_CLIENT		*client
);

XSTATUS XDB_ReadUnlock(
	XDB_CLIENT		*client
);

XSTATUS XDB_GetSetProp(
	XDB_CURSOR		*cursor,
	XUCHAR			prop_id,
	XUSHORT			index,
	void			*data,
	XUSHORT			len,
	XBOOL			set
);

XSTATUS XDB_IsPropSet(
	XDB_CURSOR		*cursor,
	XUSHORT			prop_num,
	XBOOL			*alloc
);

XSTATUS XDB_GetPropInfo(
	XDB_CURSOR		*cursor,
	XUCHAR			prop_id,
	XUSHORT			*prop_max_len, 
	XDB_PROP_FLAGS	*prop_flags
); 

XSTATUS XDB_GetSetNumProp(
	XDB_CURSOR		*cursor,
	XUCHAR			prop_id,
	XUSHORT			index,
	XULONG			*data,
	XBOOL			set
);

XSTATUS XDB_GetSetStringProp(
	XDB_CURSOR		*cursor,
	XUCHAR			prop_id,
	XCHAR			*data,
	XBOOL			set
);

XSTATUS XDB_IndexRefresh(
	XDB_CURSOR		*cursor
);

XSTATUS XDB_IndexRefreshAll(
	XDB_CLIENT		*client
);

XSTATUS XDB_Flush(
	XDB_CLIENT		*client
);

/*************************************************
	Friend Functions - Do Not USE !!!
**************************************************/

typedef int (*XDB_SORT)(XDB_CURSOR *cursor, XUSHORT rec1, XUSHORT rec2);
typedef int (*XDB_FILTER)(XDB_CURSOR *cursor, XUSHORT rec);

XSTATUS _XDB_StartFlushThread(void);

XSTATUS _XDB_Dump(
	XDB_CURSOR		*cursor
);

XSTATUS _XDB_DumpProp(
	XDB_CURSOR		*cursor,
	XUCHAR			prop_id
);

XSTATUS _XDB_Fill(
	XDB_CURSOR		*cursor
);

XSTATUS _XDB_IndexSetSort(
	XDB_CURSOR		*cursor,
	XDB_SORT		sort
);

XSTATUS _XDB_IndexGetSort(
	XDB_CURSOR		*cursor,
	XDB_SORT		*sort
);

XSTATUS _XDB_IndexSetFilter(
	XDB_CURSOR		*cursor,
	XDB_FILTER		filter
);

XSTATUS _XDB_IndexGetFilter(
	XDB_CURSOR		*cursor,
	XDB_FILTER		*filter
);

XSTATUS _XDB_IndexSetUserdata(
	XDB_CURSOR		*cursor,
	void			*data
);

XSTATUS _XDB_IndexGetUserdata(
	XDB_CURSOR		*cursor,
	void			**data
);

XSTATUS _XDB_IndexReposition(
	XDB_CURSOR		*cursor
);

XSTATUS _XDB_IndexRepositionAll(
	XDB_CURSOR		*cursor
);

XSTATUS _XDB_DuplicateRec(
	XDB_CURSOR		*cursor
);

int _XDB_CallFilter(
	void			*userdata,
	XDB_FILTER		filter,
	XUSHORT			rownum
);

int _XDB_CallSort(
	void			*userdata,
	XDB_SORT		sort,
	XUSHORT			rownum1,
	XUSHORT			rownum2
);

// this func should be removed...

XSTATUS _XDB_GetSetNumProp(
	XDB_CURSOR		*cursor,
	XUCHAR			prop_id,
	XUSHORT			index,
	XULONG			*data,
	XBOOL			set
);


#endif

