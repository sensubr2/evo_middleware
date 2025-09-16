#ifndef XDBAPI_H
#define XDBAPI_H

#include "x37_deviceman.h"
#include "x37_xdevman.h"
/*****************************************/
/* Errors					             */
/*****************************************/

/* for compatibilty with old code */
#if defined (XTVSER_CONFIG_PROJECT_DIRECTV)
#define _COMP_ID_XDB _DBASE_MODULE
#endif /* XTVSER_CONFIG_PROJECT_DIRECTV */

#define XSTATUS_MALLOC_FAILED ((XSTATUS)120)
#define XSTATUS_RECOVERY_FAILED ((XSTATUS)121)
#define XSTATUS_INIT_TIMEOUT_OVER ((XSTATUS)122)
#define XSTATUS_RECOVERY_FAILED_DISK_ERROR ((XSTATUS)150)
#define XDB_ERR_MALLOC_FAILED (X_ERR_CREATE(_COMP_ID_XDB,XSTATUS_MALLOC_FAILED,"Failed to allocate memory"))
#define XDB_ERR_RECOVERY_FAILED (X_ERR_CREATE(_COMP_ID_XDB,XSTATUS_RECOVERY_FAILED,"Failed to recover from backup file"))
#define XDB_ERR_INIT_TIMEOUT (X_ERR_CREATE(_COMP_ID_XDB,XSTATUS_INIT_TIMEOUT_OVER,"Initialization timeout was over"))
#define XDB_ERR_RECOVERY_FAILED_DISK_ERROR (X_ERR_CREATE(_COMP_ID_XDB,XSTATUS_RECOVERY_FAILED_DISK_ERROR,"Failed to recover due to a disk error"))

#define W_XDB_INVALID_INDEX		DB_ERR_NO_REC
#define XDB_CFG_MAX_TIME_NO_FLUSH_TO_DISK  (MILI_PER_HOUR*6)

/*****************************************/
/* Databases used in the system          */
/*****************************************/

#ifdef XTVSER_CONFIG_DBT_ON
#define XDB_MAXDBS 25
#else
#define XDB_MAXDBS 10
#endif

enum _databases {
	XDB_XINFO					= 1,
    XDB_XCLIENT					= 2,
	XDB_CRIDDB					= 3,
	XDB_PPVMAN					= 4,
	XDB_XSETUP					= 5,
	XDB_XKEYWORDS_CATEGORIES	= 6,
	XDB_XKEYWORDS_CREDITS		= 7,
	XDB_SUPPRESS				= 8,
    XDB_CMDHIST                 = 9,
    XDB_SIGNUP                  = 10,
	XDB_TAG						= 11,
	XDB_TRANSCODE 				= 12,
    XDB_LASTDB
};

typedef union XDB_DEFAULT_VALUE_UNION_
{
	XCHAR	xchar;
	XUCHAR	xuchar;
	XSHORT	xshort;
	XUSHORT	xushort;
	XLONG	xlong;
	XULONG	xulong;
	void*	pdata;
}XDB_DEFAULT_VALUE_UNION;

typedef enum XDB_PROPERTY_TYPE_  {
    XDB_PROPERTY_UNDEF      = 0x0000,
	XDB_PROPERTY_UCHAR      = 0x0010,
	XDB_PROPERTY_CHAR       = 0x0011,
	XDB_PROPERTY_USHORT     = 0x0020,
	XDB_PROPERTY_SHORT      = 0x0021,
	XDB_PROPERTY_ULONG      = 0x0040,
	XDB_PROPERTY_LONG       = 0x0041,
	XDB_PROPERTY_PTR_UCHAR  = 0x1010,
	XDB_PROPERTY_PTR_CHAR   = 0x1011,
	XDB_PROPERTY_PTR_USHORT = 0x1020,
	XDB_PROPERTY_PTR_SHORT  = 0x1021,
	XDB_PROPERTY_PTR_ULONG  = 0x1040,
	XDB_PROPERTY_PTR_LONG   = 0x1041
} XDB_PROPERTY_TYPE;

#define XDB_PROPERTY_PTR 0x1000
#define XDB_IS_PROPERTY_PTR(_p) ((_p) & XDB_PROPERTY_PTR)

#define XDB_NO_LINK 0xffff //NOT linked to any db

typedef struct XDB_DEFAULT_VALUE_
{
	XDB_PROPERTY_TYPE type;
	XUSHORT nSize;
	XDB_DEFAULT_VALUE_UNION value;
}XDB_DEFAULT_VALUE;

//macros written for the client, to let it update the values into the XDB_DEFAULT_VALUE struct
#define XDB_SET_DEF_VAL_UCHAR(	_p, _v) _p.type = XDB_PROPERTY_UCHAR;	_p.nSize = 1;	_p.value.xuchar = _v;
#define XDB_SET_DEF_VAL_CHAR(	_p, _v) _p.type = XDB_PROPERTY_CHAR;	_p.nSize = 1;	_p.value.xchar = _v;
#define XDB_SET_DEF_VAL_USHORT(	_p, _v) _p.type = XDB_PROPERTY_USHORT;	_p.nSize = 1;	_p.value.xushort = _v;
#define XDB_SET_DEF_VAL_SHORT(	_p, _v) _p.type = XDB_PROPERTY_SHORT;	_p.nSize = 1;	_p.value.xshort = _v;
#define XDB_SET_DEF_VAL_ULONG(	_p, _v) _p.type = XDB_PROPERTY_ULONG;	_p.nSize = 1;	_p.value.xulong = _v;
#define XDB_SET_DEF_VAL_LONG(	_p, _v) _p.type = XDB_PROPERTY_LONG;	_p.nSize = 1;	_p.value.xlong = _v;
#define XDB_SET_DEF_VAL_PTR_UCHAR(	_p, _s, _v) _p.type = XDB_PROPERTY_PTR_UCHAR;	_p.nSize = _s;	_p.value.pdata = _v;
#define XDB_SET_DEF_VAL_PTR_CHAR(	_p, _s, _v) _p.type = XDB_PROPERTY_PTR_CHAR;	_p.nSize = _s;	_p.value.pdata = _v;
#define XDB_SET_DEF_VAL_PTR_USHORT(	_p, _s, _v) _p.type = XDB_PROPERTY_PTR_USHORT;	_p.nSize = _s;	_p.value.pdata = _v;
#define XDB_SET_DEF_VAL_PTR_SHORT(	_p, _s, _v) _p.type = XDB_PROPERTY_PTR_SHORT;	_p.nSize = _s;	_p.value.pdata = _v;
#define XDB_SET_DEF_VAL_PTR_ULONG(	_p, _s, _v) _p.type = XDB_PROPERTY_PTR_ULONG;	_p.nSize = _s;	_p.value.pdata = _v;
#define XDB_SET_DEF_VAL_PTR_LONG(	_p, _s, _v) _p.type = XDB_PROPERTY_PTR_LONG;	_p.nSize = _s;	_p.value.pdata = _v;

typedef enum XDB_DEVICE_TYPE_  {
    XDB_DEVICE_UNDEF      = 0,
	XDB_DEVICE_PRIMARY,
	XDB_DEVICE_BACKUP,
#ifndef XTVSER_FEATURE_REMOVE_PREV_ENG_VER_SUPPORT
	XDB_DEVICE_ROLLBACK,
#endif
	XDB_DEVICE_TEMP,
	XDB_DEVICE_LAST
} XDB_DEVICE_TYPE;

#define XDB_MAX_DRIVE_LETTER_LENGTH (XDEVMAN_MAX_DRIVE_LETTER_LENGTH+1)
typedef struct XDB_DEVICE_INFO_
{
	XCHAR							power_ref_count;
	XDEVMAN_LOGICAL_DEVICE_HANDLE	handle;
	XUCHAR							drive_letter[XDB_MAX_DRIVE_LETTER_LENGTH];
	XBOOL							last_power_state;
}XDB_DEVICE_INFO;

typedef struct XDB_DEVICE_
{
	XDB_DEVICE_TYPE type;
	XDB_DEVICE_INFO	*p_info;
}XDB_DEVICE;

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
    XDB_PROP_UNDEF = 0,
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

    XDB_PROP_INDEX_AUTO = 0x800,    /* the index should automatically update             */

    XDB_PROP_DUMMY_ALIGN = 0x1000,    /* INTERNAL for use by XDB only for upgrading from non-sector
										aligned code */
	XDB_PROP_TERTIARY	= 0x2000,	/* Tertiary property */
    XDB_PROP_LAST

} XDB_PROP_FLAGS;

#define XDB_PROP_FLAGS_BASE_TYPE(f)		(f & 0x0f)

/*if ppvr db is enabled, then program id should be set.program id is a sequential property*/
#ifdef XTVSER_FEATURE_EMD_SUPPORT
#define XDB_PROP_FLAGS_IS_SPECIAL(f)	(f & (XDB_PROP_VERSION | XDB_PROP_CHECKSUM | XDB_PROP_NULLMAP))
#else
#define XDB_PROP_FLAGS_IS_SPECIAL(f)	(f & (XDB_PROP_VERSION | XDB_PROP_SEQ | XDB_PROP_CHECKSUM | XDB_PROP_NULLMAP))
#endif


#define XDB_PROP_FLAGS_IS_NUMERIC(f)	(!(XDB_PROP_FLAGS_IS_SPECIAL(f)) && (!(f & XDB_PROP_STRING)))
#define XDB_PROP_FLAGS_IS_STRING(f)		(!(XDB_PROP_FLAGS_IS_SPECIAL(f)) && (f & XDB_PROP_STRING))
#define XDB_PROP_FLAGS_IS_PRIMARY(f)	(f & XDB_PROP_PRIMARY)
#define XDB_PROP_FLAGS_IS_SECONDARY(f)	(!(f & XDB_PROP_PRIMARY))

#define XDB_PROP_BASE_TYPE(p)			XDB_PROP_FLAGS_BASE_TYPE(p->flags)

typedef struct _xdb_prop
{
	XULONG	id;			/* a unique id for this prop */
/*      XDB_PROP_FLAGS	flags;	 the type of prop (see DB_PROP_FLAGS) */
	XULONG	flags;		/* the type of prop (see DB_PROP_FLAGS) */
	XUSHORT	maxlen;		/* >1 if an array of items is desired */
} XDB_PROP;

#define XDB_PROP_FEATURE_ID(f)		((f & 0x00ff0000)>>16)
#define XDB_PROP_ID(f)		(f & 0x0000ffff)

typedef enum _xdb_relation_type
{
    XDB_TYPE_FLAT,
    XDB_TYPE_PARENT,
    XDB_TYPE_CHILD


}XDB_RELATION_TYPE;

typedef struct _xdb_tbl_init
{
	XUSHORT		id;				/* the index of this db within the db */
	XUSHORT		schema;
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
	char		filename[128];
#else
	char		filename[32];
#endif
	XUCHAR		num_props;
	XDB_PROP	*props;
	XSHORT		max_records;
	XSHORT		max_secondary_cached;		/* number of records whose secondary data is cached */
	XSHORT		max_tertiary_cached;		/* number of tertiary records catched*/
	XUCHAR		max_clients;	/* maximum number of clients opened on the database */
	XBOOL		is_use_backup; /* whether backup file should be used for that table */
    /*id of the database to which this table belongs to*/
    XDB_RELATION_TYPE    typeOfDb;
} XDB_TABLE_INIT;

/********************************/
/* types used to define indexes */
/********************************/

typedef int (*XDB_INDEX_SORT)(XDB_INDEX *xdb_index, const XUSHORT rec1, const XUSHORT rec2);
typedef int (*XDB_INDEX_FILTER)(XDB_INDEX *xdb_index, const XUSHORT rec);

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
    XUSHORT          linked_db_id; /*Database to which this index is additionally linked*/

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


/*************************************/
/* types used in MSDB - sqlite */
/*************************************/
#ifdef XTVSER_FEATURE_DB_OVER_SQLITE

typedef void (*flushSqlite)(void);

#endif

/* Specific values for storing progress when reading header and property list data. */
#define XDB_PROGRESS_REPORT_HEADER_DATA 0xFFFE
#define XDB_PROGRESS_REPORT_SCHEMA_DATA 0xFFFD


XSTATUS XDB_Init(void);

XSTATUS XDB_Term(void);

XSTATUS XDB_Delete(char *filename);

/*===========================================================================*/
/** @brief Inits the the XDB structure. Calls the XDB_StartDBInit and the
XDB_FinishDBInit functions.

	@param[in] init XDB_INIT struct.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS XDB_DBInit(XDB_INIT	*init);

/*===========================================================================*/
/** @brief Allocates resources. Executes a small portion of the tables initialization
in order to allow the setting of default values.

	@param[in] init XDB_INIT struct.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS XDB_StartDBInit(XDB_INIT	*init);

/*===========================================================================*/
/** @brief Sets the supplied default values in the default record. Can be called
multiple times. If a value is stored multiple times, only the last one will be
saved in the default record.

	@param[in] nPropertyIDs XUCHAR array - the properties' ids.
	@param[in] pDefaultValues XDB_DEFAULT_VALUE array - the default values.
	@param[in] size XULONG - the size of the last two arrays.
	@param[in] tbl_id XUSHORT - table's id (currently there is only one table
	per XDB structure, so it should be 0).
	@param[in] init XDB_INIT struct.
	@return #XSTATUS_OK             Upon successful completion.
	@return #XDB_ERR_INVALID_PARAMS value if an inconsistency error occurred.
*/
XSTATUS XDB_AddDefaultValues(XULONG				*nPropertyIDs,
							 XDB_DEFAULT_VALUE	*pDefaultValues,
							 XULONG				size,
							 XUSHORT			tbl_id,
							 XDB_INIT			*init);

/*===========================================================================*/
/** @brief Finish the allocation and initialization of the tables and the index.
Performs the roll-fwd/bwd if needed, including the update of the default values
in case they were defined.

	@param[in] init XDB_INIT struct.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS XDB_FinishDBInit(XDB_INIT	*init);

/*===========================================================================*/
/** @brief Retrieves the last assigned sequence for the requested table in DB.
This function should be called only after XDB_FinishDBInit() is completed.

    @param[in] xdb_id DB id
    @param[in] tbl_id Table id
    @param[out] pLastSeqID The last assigned sequence ID for the given table.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS XDB_GetLastAssignedSequenceID(XUSHORT xdb_id,XUSHORT tbl_id,XULONG *pLastSeqID);
/*===========================================================================*/

XSTATUS XDB_DBTerm(
	XUSHORT			xdb_id
);

/*===========================================================================*/
/** @brief Retrieves DB synchronization progress.

	@param[out] pIs_recovery Whether any synchronization process is in progress.
	@param[out] pXdb_id ID of database currently being synchronized.
	@param[out] pRow_num Number of row currrently synchronized. Special values for header data being synchronized -
				XDB_PROGRESS_REPORT_HEADER_DATA, XDB_PROGRESS_REPORT_SCHEMA_DATA
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS XDB_GetSynchProgress(
	XBOOL			*pIs_synch,
	XUSHORT			*pXdb_id,
	XUSHORT			*pRow_num
);
/*===========================================================================*/
/*===========================================================================*/
/** @brief Verify DB files are in correct state.

    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS XDB_CheckDbs(void);
/*===========================================================================*/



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


XSTATUS XDB_CopyRec(
	XDB_CURSOR	*cursor,
	XUSHORT		src_rownum,
	XUSHORT		dst_rownum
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
	XUSHORT			idx
);

XSTATUS XDB_IndexGetItem(
	XDB_CURSOR		*cursor,
	XUSHORT			*idx
);

XSTATUS XDB_IndexSetNext
(
	XDB_CURSOR		*cursor
);

XSTATUS XDB_IndexSetPrev
(
	XDB_CURSOR		*cursor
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
	XULONG			prop_id,
	XUSHORT			idx,
	void			*data,
	XUSHORT			len,
	XBOOL			set
);

XSTATUS XDB_IsPropSet(
	XDB_CURSOR		*cursor,
	XULONG			prop_num,
	XBOOL			*alloc
);

/*===========================================================================*/
/** @brief Checks whetehr recovery was done for this database.

	@param[in] cursor Cursor of database to check
	@param[out] pIs_recovered Whether any recovery action was done for this database.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS XDB_IsRecovered(
	XDB_CURSOR		*cursor,
	XBOOL			*pIs_recovered
);
/*==========================================================================*/

XSTATUS XDB_GetPropInfo(
	XDB_CURSOR		*cursor,
	XULONG			prop_id,
	XUSHORT			*prop_max_len,
	XDB_PROP_FLAGS	*prop_flags
);

XSTATUS XDB_GetSetNumProp(
	XDB_CURSOR		*cursor,
	XULONG			prop_id,
	XUSHORT			idx,
	XULONG			*data,
	XBOOL			set
);

XSTATUS XDB_GetSetStringProp(
	XDB_CURSOR		*cursor,
	XULONG			prop_id,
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
	XULONG			prop_id
);

XSTATUS _XDB_Fill(
	XDB_CURSOR		*cursor
);

XSTATUS _XDB_GetCursorByFilterSort(XDB_CURSOR* cursor, XDB_FILTER filter, XDB_SORT sort, XDB_CURSOR** out_cursor);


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

XSTATUS _XDB_FilterFromCursor(XDB_CURSOR *cursor, XDB_CURSOR *src_cursor);

XSTATUS _XDB_CopyFromCursor(XDB_CURSOR *cursor, XDB_CURSOR *src_cursor);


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
	XULONG			prop_id,
	XUSHORT			idx,
	XULONG			*data,
	XBOOL			set
);
XSTATUS XDB_CursorResetIndex(XDB_CURSOR		*cursor);

/*===========================================================================*/
/** @brief Set synchronization progress.

	@param[in] is_synch Whether any synchronization is in progress.
	@param[in] row_num Number of row currrently synchronized. Special values for header data being synchronized -
				XDB_PROGRESS_REPORT_HEADER_DATA, XDB_PROGRESS_REPORT_SCHEMA_DATA
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS _XDB_SetSynchProgress(
	XBOOL			is_synch,
	XUSHORT			row_num
);

/*===========================================================================*/
XSTATUS XDB_IndexSetFirst(XDB_CURSOR *cursor);

XSTATUS XDB_IndexSetLast(XDB_CURSOR *cursor);

XSTATUS XDB_IsRecordAvailable(XDB_CURSOR  *cursor, XBOOL* pPrim_data_is_available, XBOOL* pSec_data_is_available);

/*===========================================================================*/
/**  @brief Notifies XDB that device is going to disconnected
  *
  *  @param[in] hDevice the device handle
  *  @param[in] reason
  *  @param[in] cb_func
  *  @param[in] compTag
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise
  */
PUBFUNC XSTATUS XDB_StopDeviceActivity(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice,
									   XSTOP_DEVICE_REASON reason,
									   XINIT_STOP_DEVICE_CALLBACK cb_func,
									   XULONG compTag);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Commands XDB to enter LIVE/PVR mode.
  *         This API will be called after for each device the was a call to
  *			XDB_StopDeviceActivity, and thus nothing needs to be done here.
  *
  *  @param[in] mode LIVE/PVR mode.
  *  @param[in] action PREPARE/RUN.
  *  @param[in] cb_func
  *  @param[in] compTag
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise
  */
PUBFUNC XSTATUS XDB_EnterMode(XSYSTEM_MODE_BITMASK mode,
							  XSYSTEM_MODE_ACTION action,
							  XINIT_CHANGE_MODE_CALLBACK cb_func,
							  XULONG compTag);
/*===========================================================================*/
XSTATUS XDB_UseDevice(XDEVMAN_LOGICAL_DEVICE_HANDLE handle, XDB_DEVICE_TYPE dev_type);

XSTATUS XDB_ReceiveMessage (_in_ XMSG *msg);

#ifdef XTVSER_FEATURE_DB_OVER_SQLITE

XSTATUS XDB_RegisterSqliteCallback(flushSqlite cbfn);

#endif /* XTVSER_FEATURE_DB_OVER_SQLITE */
XSTATUS XDB_GetLinkedTbl(XUSHORT xdb_id,XUSHORT tbl_id ,XDB_TABLE **plinked_tbl);

PUBFUNC XUSHORT XdbGetProgressDbId(XUSHORT *db_id);

#ifdef XTVSER_FEATURE_EMD_SUPPORT
XSTATUS XDB_GetClientLockStatus ( XDB_CLIENT		*client,XBOOL *lock_status);
XBOOL XDB_GetSignupLockReleaseCount ( XDB_CLIENT		*client);
XSTATUS XDB_Set_Emd_Flag( XDB_CURSOR		*cursor);
#endif

#endif

