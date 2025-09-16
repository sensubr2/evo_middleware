#ifndef  TBL_H
#define  TBL_H

#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
#define TBL_MAX_NAME 128
#else
#define TBL_MAX_NAME 32
#endif
typedef struct _tbl_header
{
	XCHAR		name[TBL_MAX_NAME];		/* name of database */
	XUSHORT	    schema;			/* schema ID for the table */
	XUSHORT		engine_version;	/* database file format version */
	XULONG		prop_offset;	/* offset to prop descriptions */
	XULONG		base_offset;	/* offset till first data byte */
	XULONG      max_records;	/* max number of records */
	XULONG      num_props;		/* number of properties */
	XULONG		endian;			/* contains 0x12345678 */
	/* record disk length is stored in the header because it's not the same as the sum of properties because of alignment requirements. */
	XUSHORT		disk_primary_len;	/* total length used in the disk for the primary data of a record*/
	XUSHORT		disk_secondary_len;	/* total length used in the disk for the secondary data of a record*/
	XULONG		header_checksum;/* Checksum for header data. */
	XULONG		props_checksum; /* Checksum for property list data */

} TBL_HEADER;

#define TBL_ENGINE3_VERSION 3	/* version of engine3 */
#define TBL_MAX_PROPS	   250	/* maximum number of properties per record */
#define OLD_PROPS_FEATURE_ID 0
/* size of checksum */
#define  TBL_CHECKSUM_SIZE (sizeof(XULONG))


/* Whether backup mechanism is to be used or not. */
#ifdef XTVSER_FEATURE_XDB_BACKUP_ENABLED
#define TblIsUseBackup (XTRUE)
#else
#define TblIsUseBackup (XFALSE)
#endif /* XTVSER_FEATURE_XDB_BACKUP_ENABLED*/

/* Compute a memory aligned buffer at given pointer */

#define TBL_MEM_ALIGN(buff)									\
		((XCHAR *)(((XULONG)(buff) + TblFileMemAlignMask) & (~TblFileMemAlignMask)))

// Computes the disk offset of a record

#define TBL_DISK_PRIMARY(tbl,recnum)								\
	( tbl->base_offset										\
		  + recnum * ((XULONG)tbl->disk_primary_len + tbl->disk_secondary_len) )
/************************************************************************************/
/************************************************************************************/
/**										-------									   **/
/**										WARNING									   **/
/**										-------									   **/
/**			THE FOLLOWING FUNCTIONS ARE INTERNAL TO XDB.   DO NOT USE!!			   **/
/************************************************************************************/
/************************************************************************************/

typedef enum _tbl_rec_flags
{
    TBL_REC_DIRTY	= 1,	/* primary or secondary data needs flushing */
    TBL_REC_CACHED	= 2,	/* secondary data is currently cached */
    TBL_REC_LOCKED	= 4,	/* -- not currently used -- */
    TBL_REC_ALLOC	= 8,		/* -- not currently used -- */
    TBL_REC_TERTIARY_CACHED = 16,	/* Flag for tertiary property set */
    TBL_REC_EMD_UPDATE = 32	/* Flag for emd property update*/
} TBL_REC_FLAGS;
/* Some run-time information we want to associate with each record */

typedef struct _tbl_record
{
	TBL_REC_FLAGS	flags;
	CACHE_HANDLE	cache_handle;
} TBL_RECORD;

/* Some run-time information we want to associate with each property */

typedef struct _tbl_prop_private
{
	XUSHORT			offset;		/* offset in bytes into the primary or secondary info */
	XUSHORT			prop_seq_id;
	XDB_PROP		*prop;		/* pointer back to the main prop description */
} XDB_PROP_PRIV;

typedef struct _tbl_prop_private_arr
{
	XUSHORT			from;		/* offset in bytes into the primary or secondary info */
	XUSHORT			to;		/* offset in bytes into the primary or secondary info */
	XDB_PROP_PRIV	*prop_priv;		/* pointer back to the main prop description */
} XDB_PROP_PRIV_ARR;

typedef struct _tbl_tertiary_cache
{
	XBOOL	is_dirty;
	XUSHORT	cached_rec_num;
	XCHAR	*tertiary_data;	/* pointer to tertiary data */
	
} TBL_TERTIARY_RECORD;

typedef XSTATUS (*TBL_CALLBACK)(void *userdata, XUSHORT recnum);

struct _xdb_table
{
	TBL_INIT		*init;			/* pointer back to the table init info */
	CACHE			*cache;			/* used for caching recently used secondary props */
	XCHAR			*pRead_write_buffer;  /* Used for reading and writing - each entry is written first to the buffer, to ensure
										  alignment is correct. */
	XUSHORT 		read_write_buffer_len; /* size of the read/write buffer */
	XULONG			base_offset;	/* offset in file of first data byte on the disk file */
	XUSHORT			primary_len;	/* total length of primary props in a record */
	XUSHORT			disk_primary_len;   /* total length used in the disk for the primary data of a record*/
	XUSHORT			secondary_len;	/* total length of secondary props in a record */
	XUSHORT			disk_secondary_len;   /* total length used in the disk for the secondary data of a record*/
	XUSHORT			tertiary_len;		/* total length of tertiary proepries in the record */
	XBOOL 			TertiaryCacheEnable; /* Tertiary cache enabled status*/
	XCHAR			*primary_data;	/* pointer in memory to base of primary data */
	XULONG			max_sequence;	/* the greatest sequence id found in the table */
	TBL_RECORD		*records;		/* information about each record */
	TBL_TERTIARY_RECORD *tertiary_record;
	XDB_PROP_PRIV_ARR	*prop_privs;		/* information about each prop */
	XDB_PROP_PRIV	*seq_prop;		/* quick pointer to sequence property info */
	XDB_PROP_PRIV	*nullmap_prop;  /* quick pointer to nullmap property info */
	XUSHORT			rec_alloc_bit;	/* the index of the record-alloced bit in nullmap */
	XBOOL			is_dirty;		/* does this table require flushing */
	DBPORT_FILE_HANDLE file_handle;	/* handle to the open file */
	DBPORT_FILE_HANDLE backup_file_handle;	/* handle to the open backup file */
	XUCHAR			*backup_dirty_recs;
#ifdef XDB_PREVIOUS_ENGINE_VERSION_SUPPORT
	DBPORT_FILE_HANDLE prev_version_file_handle;
	XUCHAR			*prev_ver_dirty_recs;
#endif
	TBL_CALLBACK	*callbacks;		/* client callbacks */
	void			**userdatas;	/* userdatas for each callback */
	XUSHORT			*free_list;		/* linked list of free records */
	XUSHORT			num_recs;		/* number of records allocated in the table */
	XUSHORT			first_free;		/* head of the free list */
	XUSHORT			schema;			/* quick lookup of current schema */
	XBOOL			reverse;		/* true if file endian is reverse of native */
	XBOOL			is_recovered;	/* Whether table had been recovered by using backup copy or not. */
	XUCHAR			*default_rec;	/* default record - used for the default values initialization*/
	XUCHAR			max_feature_id; 
	XUSHORT			num_of_old_props; 
	XUSHORT			old_primary_len; 
	XUSHORT			old_secondary_len;
	XULONG			props_delta;
	XUSHORT 		db_id;         /*id of the database to which this table belongs*/
};

typedef XSTATUS (*TBL_FLUSHCALLBACK)(void);

/*===========================================================================*/
/** @brief Initialize the module.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS TBL_InitModule( void );

/*===========================================================================*/
/** @brief Starts the initialization of the table. Allocates memory and fills 
the prop_priv structure (the structure in the table that stores the properties' 
locations within the record)

	@param[out] tbl TBL struct.
	@param[in] init TBL_INIT struct.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS TBL_StartInit(TBL **tbl, TBL_INIT *init);

/*===========================================================================*/
/** @brief Creates the default record and fills it with default properties.
	@param[in] nPropertyIDs XUCHAR array - the properties' ids.
	@param[in] pDefaultValues XDB_DEFAULT_VALUE array - the default values.
	@param[in] size XULONG - the size of the last two arrays.
	@param[in] tbl TBL struct.
	@param[out] tbl TBL struct.
    @return #XSTATUS_OK             Upon successful completion.
    @return #XDB_ERR_INVALID_PARAMS value if an inconsistency error occurred.
*/
XSTATUS TBL_AddDefaultValues(XULONG				*nPropertyIDs, 
							 XDB_DEFAULT_VALUE	*pDefaultValues, 
							 XULONG				size, 
							 TBL				*tbl);

/*===========================================================================*/
/** @brief Finishes the initialization of the table. Looks for a backup file if 
needed, runs the roll-fwd/bwd,

	@param[in] tbl TBL struct.
	@param[out] tbl TBL struct.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS TBL_FinishInit(TBL **tbl);

XSTATUS TBL_Term(
	TBL *tbl
);
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
XSTATUS TBL_StopDeviceActivity(TBL *tbl);
#endif
/*XSTATUS TBL_SetFlushCallback(
	TBL_FLUSHCALLBACK	cb
);*/

#define TBL_Lock(tbl,lock) \
	_TBL_Lock(tbl, lock, __FILE__, __LINE__)

XSTATUS TBL_GetSetNumProp(
	TBL			*tbl,
	XUSHORT		recnum,
	XULONG		prop_id,
	XUSHORT		idx,
	XULONG		*data,
	XBOOL		set
);

XSTATUS TBL_GetSetStringProp(
	TBL			*tbl,
	XUSHORT		recnum,
	XULONG		prop_id,
	XCHAR		*data,
	XBOOL		set
);

XSTATUS TBL_GetSetProp
(
	TBL			*tbl,
	XUSHORT		recnum,
	XULONG		prop_id,
	XUSHORT		idx,
	void		*data,
	XUSHORT		len,
	XBOOL		set
);

XSTATUS TBL_AddClient(
	TBL			*tbl,
	void		*userdata,
	TBL_CALLBACK cb
);

XSTATUS TBL_AllocRec(
	TBL			*tbl,
	XUSHORT		*recnum
);

XSTATUS TBL_CopyRec(
	TBL			*tbl,
	XUSHORT		src_recnum,
	XUSHORT		dst_recnum
);

XSTATUS TBL_IsAlloc(
	TBL			*tbl,
	XUSHORT		recnum,
	XBOOL		*alloc
);

XSTATUS TBL_IsPropSet
(
	TBL			*tbl,
	XUSHORT		recnum,
	XULONG		prop_num,
	XBOOL		*alloc
);

XSTATUS TBL_FreeRec(
	TBL			*tbl,
	XUSHORT		recnum
);

XSTATUS TBL_GetInit(
	TBL			*tbl,
	TBL_INIT	**init
);

XSTATUS TBL_GetPropInfo(
	TBL				*tbl,
	XULONG			prop_id,
	XUSHORT			*prop_max_len,
	XDB_PROP_FLAGS	*prop_flags
);

XSTATUS TBL_GetNumRecords(
	TBL			*tbl,
	XUSHORT		*num
);

XSTATUS TBL_GetMaxRecords(
	TBL			*tbl,
	XUSHORT		*num
);

/*===========================================================================*/
/** @brief Checks whether recovery was done for this table.

	@param[in] tbl Table to check
	@param[out] pIs_recovered Whether any recovery action was done for this table.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS TBL_IsRecovered(
	TBL			*tbl,
	XBOOL		*pIs_recovered
);
/*==========================================================================*/

XSTATUS TBL_Flush(
	TBL			*tbl
);

/* The following are 'friend' functions only -- do not use */

XCHAR *_TBL_GetPrimary(
	TBL			*tbl,
	XUSHORT		recnum,
	XULONG		prop_id
);

XSTATUS _TBL_CompareData(
	TBL			*tbl,
	XCHAR		*data1,
	XCHAR		*data2,
	XULONG		prop_id,
	int			*result
);

XSTATUS _TBL_Duplicate
(
	TBL			*tbl,
	XUSHORT		recnum,
	XUSHORT		*new_recnum
);

/*===========================================================================*/
/** @brief  Calculate the name of the backup file.
    @param[in] pFile_name    The original file name.
    @param[out] pBackup_file_name  The backup file name. Should be at least of size TBL_MAX_NAME.
    @return void.
*/
void	TBL_GetBackupFileName (char *pFile_name, XUSHORT nVersionID, char *pBackup_file_name);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Check whether timeout passed.
    @return XSTATUS_OK if timeout didn't pass.
    @return XDB_ERR_INIT_TIMEOUT if timeout passed.
*/
XSTATUS TBL_CheckTimeout(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Check whether this file is opened by the table.
    @param[in] tbl    The table to check.
    @param[in] pFile_name    The file name to check ALL UPPERCASE.
    @return XTRUE if file is opened.
    @return XFALSE otherwise
*/
XBOOL TBL_IsFile(TBL *tbl,char *pFile_name);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  synchronize with backup the table of this file.
    @param[in] pFile_name    The file name to synchronize.
    @return XSTATUS_OK if synchronization is successful.
    @return XSTATUS_ERROR otherwise
*/
XSTATUS TBL_CheckTbl(char *pFile_name);
/*===========================================================================*/

void	TBL_GetExtension(const XUSHORT nVersionID, char *pExtension);

void TBL_GetFileName (const char *pFileName, XUSHORT nVersionID, char *pXdbFileName);

void TBL_GetTempFileName (const char *pFileName, const char* drive_letter, char *pXdbFileName);

XSTATUS	TblCopyToBackup(TBL *tbl, XUSHORT nVersionID);

XSTATUS	TblInitialize(TBL *tbl, TBL_INIT *init, XDB_DEVICE_TYPE dev_type);

XSTATUS	TblGetPrimaryAndSecondaryLengths(TBL_INIT *init, XUSHORT *primary_len, XUSHORT *secondary_len);

int		SeekWriteAtomic(DBPORT_FILE_HANDLE file_handle, XULONG offset, void *data, XULONG len, XDB_DEVICE_TYPE device_type);
int		SeekReadAtomic(DBPORT_FILE_HANDLE file_handle, XULONG offset, void *data, XULONG len, XDB_DEVICE_TYPE device_type);

XSTATUS	TBL_GetPropPriv(TBL* tbl, XULONG unique_prop_id, XDB_PROP_PRIV **prop_priv);

void	BitSet(XUCHAR *map, XULONG idx);

XBOOL	BitIsSet(XUCHAR *map, XULONG idx);

XULONG	TblCalcChecksum(const void *pData, XULONG data_size);

XULONG	TblMemDiskSize (XULONG memory_size);

XUSHORT	PropTotalSize (XDB_PROP *prop);

XSTATUS	TBL_ReadHeader(DBPORT_FILE_HANDLE file_handle, TBL_HEADER *header, XDB_DEVICE_TYPE device_type);

XSTATUS TblCreate(TBL *tbl, TBL_INIT *init);

XSTATUS	TblOpenFiles(TBL *tbl, TBL_INIT *init);

XSTATUS TBL_SyncDBs(TBL* tbl, XBOOL sync_backup, XBOOL sync_prev_ver);

XSTATUS TBL_SyncDBs(TBL* tbl, XBOOL sync_backup, XBOOL sync_prev_ver);

XSTATUS	TblSynchCopies(TBL *tbl, XUSHORT nVersionID);
XSTATUS TBL_SetEmdUpdateFlag ( TBL *tbl, XUSHORT	recnum);

void	FixShort(XBOOL is_reverse, XUSHORT *s);
void	FixLong(XBOOL is_reverse, XULONG *l);

#endif
