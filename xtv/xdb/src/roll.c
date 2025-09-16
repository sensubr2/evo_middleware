
#include <ctype.h>

/* project include files */
#include "xdebug_ng.h"
#include "xdb_common.h"
#include "xinit_int.h"
#include "xtvfsapi.h"
#include "xutils.h"

XDEBUG_DEFINE_FILE(__FILE__, XDB)

typedef struct _prop_update_info {
	XULONG from_len;
	XULONG to_len;
	XULONG from_offset;
	XULONG to_offset;
	XUSHORT from_nullmap_bit;
	XUSHORT to_nullmap_bit;
} PROP_UPDATE_INFO;


#define TBL_ENGINE4_VERSION 4	/* version of engine4 */

#ifdef XDB_PREVIOUS_ENGINE_VERSION_SUPPORT
#if (XDB_PREVIOUS_ENGINE_VERSION == 2)
typedef struct 
{
	XCHAR		name[TBL_MAX_NAME];		/* name of database */
	XUSHORT	    schema;			/* schema ID for the table */
	XUSHORT		engine_version;	/* database file format version */
	XULONG		prop_offset;	/* offset to prop descriptions */
	XULONG		base_offset;	/* offset till first data byte */
	XULONG      max_records;	/* max number of records */
	XULONG      num_props;		/* number of properties */
	XULONG		endian;			/* contains 0x12345678 */
} TBL_HEADER_PREV_VERSION;

#elif (XDB_PREVIOUS_ENGINE_VERSION == 3)

typedef struct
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
	XUSHORT		disk_primary_len;   /* total length used in the disk for the primary data of a record*/
	XUSHORT		disk_secondary_len;   /* total length used in the disk for the secondary data of a record*/
	XULONG		header_checksum; /* Checksum for header data. */
	XULONG		props_checksum; /* Checksum for property list data */
	
} TBL_HEADER_PREV_VERSION;

#else

#error	Other engine versions are not supported 

#endif

#if ((XDB_PREVIOUS_ENGINE_VERSION == 2) || (XDB_PREVIOUS_ENGINE_VERSION == 3))

typedef struct _xdb_prop_old
{
	XUCHAR	id;			/* a unique id for this prop */
	/* XDB_PROP_FLAGS	flags;	 the type of prop (see DB_PROP_FLAGS) */
	XULONG	flags;		/* the type of prop (see DB_PROP_FLAGS) */
	XUSHORT	maxlen;		/* >1 if an array of items is desired */
} XDB_PROP_OLD;

#else

#error	Other engine versions are not supported 

#endif /*(XDB_PREVIOUS_ENGINE_VERSION == 2 || (XDB_PREVIOUS_ENGINE_VERSION == 3))*/

/*CQ999666 */
#define XDB_ROLLBACK_RECOVERY_SCHEMA (0x8000) /*Mask to set the 16th bit in the header schema for marking the rollback file for recovery at next boot-up*/

#endif

static XSTATUS	TblBuildMap(TBL_INIT	*from_init, XUSHORT from_disk_primary_len, TBL	*to_tbl,
							PROP_UPDATE_INFO *update_info, XUSHORT *from_nullmap_idx, XUSHORT engine_version);
static XSTATUS	TblMapRecord(PROP_UPDATE_INFO *update_info, XUCHAR *src, XUCHAR *dest,
							 XUSHORT from_nullmap_idx);
static void		TblUpdateDefVals(TBL *tbl, XUCHAR *dest);
static XSTATUS	TblReadOldInit(DBPORT_FILE_HANDLE file_handle,
							   TBL_HEADER *header, TBL_INIT *old_init,TBL_INIT *new_init, XDB_DEVICE_TYPE device_type);
#ifdef XDB_PREVIOUS_ENGINE_VERSION_SUPPORT
static XSTATUS TblInitializePrevVersion(TBL *tbl);
static XSTATUS TblMapRecordForPrevVersion(TBL* tbl, XCHAR* rec_data, XCHAR* rec_data2, 
										  XUSHORT old_primary_len, XUSHORT old_secondary_len);
static XSTATUS TblFillOldProps(TBL *tbl, XDB_PROP_OLD **old_props);
static XSTATUS	TBL_CreateNewVersionFiles(TBL *tbl, XUSHORT nVersionID);
static XSTATUS	TBL_CopyDataFromNewVersion(TBL *tbl);
static XSTATUS	TBL_CreatePreviousVersionFile(TBL *tbl);
static XSTATUS	RollFindPrevVersionFile(TBL* pTable, XUSHORT* pnVersionID, XBOOL is_backup);
static void	RollCheckFiles(TBL* pTable, XUSHORT* pnVersionID);
static XSTATUS SynchOldFiles(TBL_INIT* init, XUSHORT *nPrevVersion, XUSHORT nPrevVersionBackup);
static XSTATUS	RollSetForRecoveryAtBootUp(TBL* tbl);
static XSTATUS	TBL_ReadHeaderPrevVersion(DBPORT_FILE_HANDLE file_handle, TBL_HEADER_PREV_VERSION *header, XDB_DEVICE_TYPE device_type);

static XSTATUS	TblCalcOldPropPrmAndSecLengths(XDB_PROP_OLD* props, XUSHORT num_props, XUSHORT *primary_len, XUSHORT *secondary_len);
static void		FixHeaderPrevVersion(XBOOL is_reverse,	TBL_HEADER_PREV_VERSION *pHeader);
static XUSHORT	OldPropTypeSize (XDB_PROP_OLD *prop);
static XSTATUS CleanNewFilesIfNeeded(TBL* pTable, TBL_HEADER_PREV_VERSION* header);

#if(XDB_PREVIOUS_ENGINE_VERSION == 2)

#define DiskSize(x) (XULONG)(x)

#define PrmDiskSize(x) (XULONG)(x)

#define SecDiskSize(x) (XULONG)(x)

#define OLD_ENG_PRIMARY(tbl, recnum) \
	( sizeof(TBL_HEADER_PREV_VERSION) + sizeof(XDB_PROP_OLD) * (XULONG)tbl->num_of_old_props \
		+ recnum * ((XULONG)tbl->old_primary_len + tbl->old_secondary_len))

#elif(XDB_PREVIOUS_ENGINE_VERSION == 3)

#define DiskSize(x) TblMemDiskSize(x)

#define PrmDiskSize(x) TblMemDiskSize((XULONG)x + TBL_CHECKSUM_SIZE)

#define SecDiskSize(x) (x > 0 ? TblMemDiskSize((XULONG)x + TBL_CHECKSUM_SIZE): 0)

#define OLD_ENG_PRIMARY(tbl, recnum) \
	( TblMemDiskSize(sizeof(TBL_HEADER_PREV_VERSION)) + TblMemDiskSize(sizeof(XDB_PROP_OLD) * (XULONG)tbl->num_of_old_props) \
		+ recnum * (PrmDiskSize(tbl->old_primary_len) + SecDiskSize(tbl->old_secondary_len)))
#else

#error	Other engine versions are not supported 

#endif //(XDB_PREVIOUS_ENGINE_VERSION == 2)
#endif

#define XDB_ERR_GO(expression, stat, val) if(expression) {stat = val; goto __XDEBUG_EXIT_LABEL;}
#define XDB_ROLLBACK_SUPPORT_SCHEMA_INCREASE (0x4000)
/* Memory alignment mask to be used for buffers to read/write from disk. */
extern XULONG TblFileMemAlignMask;
/* Sector size to be used for read/write from disk. */
extern XULONG TblFileSectorSize;

extern XDB_DEVICE xdb_dev[XDB_DEVICE_LAST];
/*---------------------------------------------------------------------------*/
/** @brief Update from DB version to another, both are engine 2.
    @param[in] tbl  Structure of table data.
    @param[in] init  Initialization structure of table with new version.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS TblDbUpdate (
	TBL				*tbl,
	TBL_INIT		*init
)
/*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(TblDbUpdate)

	XSTATUS					status = XSTATUS_OK;
	TBL						old_tbl;
	TBL_HEADER				header;
	TBL_INIT				old_init;
	char					filename[TBL_MAX_NAME];
	char					pXdbFileName[TBL_MAX_NAME];
	char					backup_filename[TBL_MAX_NAME];
	XCHAR					*rec_data = XNULL;	// see note
	XCHAR					*rec_data2 = XNULL;	// see note
	static PROP_UPDATE_INFO	update_info[TBL_MAX_PROPS];
	XULONG					offset;
	XUSHORT					recnum;
	DBPORT_FILE_HANDLE		src_h;
   	XUSHORT                 from_nullmap_idx;
	XUSHORT					from_rec_alloc_bit;
	XUSHORT					to_rec_alloc_bit;
	XBOOL					is_alloc, is_exist;
	XCHAR					*nullmap;
	XULONG					rec_data_len = 0, rec_data_len2 = 0; /* Length allocated to rec_data */
	XULONG					checksum = 0; /* checksum of entry */
	XBOOL					reading_from_backup = XFALSE;
	XDB_DEVICE_TYPE			dev_type = XDB_DEVICE_PRIMARY;
#ifdef XDB_PREVIOUS_ENGINE_VERSION_SUPPORT
	char					pPrevVersionFileName[TBL_MAX_NAME];
#endif

/*  note:	Some locals declared static in order not
		to pop the stack!! Possibly better
		to xmalloc() temp space even though
		that requires a free.   */

	XDEBUG_LOW_REPORT_0(0u, "started");

	/* read the existing header */
	status = TblReadOldInit(
		tbl->file_handle,
		&header,
		&old_init,
		init,
		dev_type);
	if(status != XSTATUS_OK){
		reading_from_backup = XTRUE;
		dev_type = XDB_DEVICE_BACKUP;
		status = TblReadOldInit(
			tbl->backup_file_handle,
			&header,
			&old_init,
			init,
			dev_type);
	}
	XERR_OK_GO(status);

	// get current primary and secondary lengths

	status = TblGetPrimaryAndSecondaryLengths(
				&old_init,
				&(old_tbl.primary_len),
				&(old_tbl.secondary_len));
	XERR_OK_GO(status);

	/* If table is before the pre-alignment change - update disk length properties */
	if (header.engine_version < TBL_ENGINE3_VERSION) {
		header.disk_primary_len = old_tbl.primary_len ;
		header.disk_secondary_len = old_tbl.secondary_len ;
	}
	old_tbl.disk_primary_len = header.disk_primary_len;
	old_tbl.disk_secondary_len = header.disk_secondary_len;

	/* obtain the base offset for record data from the header */

	old_tbl.base_offset = header.base_offset;

	// remember the current file
	if(reading_from_backup == XFALSE){
		src_h = tbl->file_handle;
	}
	else{
		src_h = tbl->backup_file_handle;
	}

	// create the new file
	strcpy (filename, (char *)init->filename);
	filename[strlen(filename)-1]='_';

	status = DBPORT_FileCreate(filename, &(tbl->file_handle), XDB_DEVICE_TEMP);
	XERR_OK_GO(status);

	// write the header and fill the data bytes with zeros
	status = TblInitialize(tbl, init, XDB_DEVICE_TEMP);
	XERR_OK_GO(status);

	// build a mapping table from old to new formats
	status = TblBuildMap(
				&old_init,
				old_tbl.disk_primary_len,
				tbl,
				update_info,
				&from_nullmap_idx,
				header.engine_version);
	
	if(status!=X_OK)
	{
		DBPORT_FileClose(src_h, dev_type);
		src_h = DBPORT_FILE_HANDLE_ILLEGAL;
	}

	XDEBUG_LOW_REPORT_1 (0u, "status:%d", status );

		
	XERR_OK_GO(status);

	/* allocating maximum record length aligned + another sector size because the maximum record length is for primary + secondary
	and the alignment is done separately for each */
#ifdef XDB_PREVIOUS_ENGINE_VERSION_SUPPORT
	rec_data_len = DiskSize((XULONG)old_tbl.disk_primary_len + old_tbl.disk_secondary_len) + 
		TblFileMemAlignMask + TblFileSectorSize;
#else
	rec_data_len = TblMemDiskSize((XULONG)old_tbl.disk_primary_len + old_tbl.disk_secondary_len) + 
		TblFileMemAlignMask + TblFileSectorSize;
#endif
	rec_data_len2 = TblMemDiskSize((XULONG)tbl->disk_primary_len + tbl->disk_secondary_len) + 
		TblFileMemAlignMask + TblFileSectorSize;

	/* allocate buffers */
	
	/* important - DO NOT allocate memory until the next DBPORT_Free*/
	rec_data = DBPORT_Calloc ((size_t)rec_data_len, 1);
	rec_data2 = DBPORT_Calloc ((size_t)rec_data_len2, 1);
	if ((rec_data == XNULL) || (rec_data2 == XNULL)) {
		XDEBUG_ASSERT_ZERO ("Failed to allocate buffers");
		XERR_RAISE (status, XDB_ERR_MALLOC_FAILED);
	}

	// loop through all the records and copy the data over
	// data is identical except for the record allocation bit

	for (recnum=0; (recnum < init->max_records) && (recnum < old_init.max_records); recnum++) {
		offset = TBL_DISK_PRIMARY((&(old_tbl)), recnum);

		memset(rec_data, 0, (size_t)rec_data_len);
		status = SeekReadAtomic (
				src_h,
				offset,
				TBL_MEM_ALIGN(rec_data),
				(XULONG)old_tbl.disk_primary_len + old_tbl.disk_secondary_len, dev_type);
		XERR_OK_GO(status);
		memset(rec_data2, 0, (size_t)rec_data_len2);
		
		if(header.engine_version >= TBL_ENGINE3_VERSION){
			memcpy (&checksum, TBL_MEM_ALIGN(rec_data)+old_tbl.primary_len, TBL_CHECKSUM_SIZE);
			if(checksum != TblCalcChecksum(TBL_MEM_ALIGN(rec_data), old_tbl.primary_len)){
    			XDEBUG_WARNING_2(0u, "primary checksum failed. recnum=%d, checksum = 0x%x", recnum, checksum);
				continue;
			}
			memcpy (&checksum, TBL_MEM_ALIGN(rec_data)+old_tbl.disk_primary_len + old_tbl.secondary_len, TBL_CHECKSUM_SIZE);
			if(checksum != TblCalcChecksum(TBL_MEM_ALIGN(rec_data) + old_tbl.disk_primary_len, old_tbl.secondary_len)){
				
				XDEBUG_WARNING_2(0u, "secondary checksum failed. recnum=%d, checksum = 0x%x", recnum, checksum);
				continue;
			}
		}
		

		status = TblMapRecord(update_info, (XUCHAR*)TBL_MEM_ALIGN(rec_data), (XUCHAR*)TBL_MEM_ALIGN(rec_data2), 
			from_nullmap_idx);
		XERR_OK_GO(status);

		// if position of rec_alloc_bit has changed between old_tbl and tbl
		// (this happens if NULL_BIT_MASK is made bigger-roll forward or smaller-roll back	)
		// 1. copy it from old_tbl to tbl in new position
		// 2. clear old position in tbl

		from_rec_alloc_bit = (XUSHORT)(update_info[from_nullmap_idx].from_len)*8-1;
		to_rec_alloc_bit   = (XUSHORT)(update_info[from_nullmap_idx].to_len*8)-1;

		nullmap = TBL_MEM_ALIGN(rec_data) + update_info[from_nullmap_idx].from_offset;
		is_alloc = BitIsSet((XUCHAR*)nullmap, from_rec_alloc_bit);
		if (is_alloc) {
			// go to position of BIT_MASK_PROP
			nullmap = TBL_MEM_ALIGN(rec_data2) + update_info[from_nullmap_idx].to_offset;

			// set record as allocated in new table
			BitSet((XUCHAR*)nullmap, to_rec_alloc_bit);
	
			//if default values exist - copy them into the record
			if(tbl->default_rec != XNULL){
				TblUpdateDefVals(tbl, (XUCHAR*)TBL_MEM_ALIGN(rec_data2));
			}
		}

		/* add checksums to the buffer */
		checksum = TblCalcChecksum (TBL_MEM_ALIGN (rec_data2), tbl->primary_len);
		memcpy( TBL_MEM_ALIGN (rec_data2) + tbl->primary_len, &checksum, TBL_CHECKSUM_SIZE);
		checksum = TblCalcChecksum (TBL_MEM_ALIGN (rec_data2) + tbl->disk_primary_len, tbl->secondary_len);
		memcpy( TBL_MEM_ALIGN (rec_data2) + tbl->disk_primary_len + tbl->secondary_len, &checksum, TBL_CHECKSUM_SIZE);

		offset = TBL_DISK_PRIMARY(tbl, recnum);

		status = SeekWriteAtomic (
				tbl->file_handle,
				offset,
				TBL_MEM_ALIGN(rec_data2),
				(XULONG)tbl->disk_primary_len + tbl->disk_secondary_len,
				XDB_DEVICE_TEMP);
		XERR_OK_GO(status);
	}

	if(rec_data2 != XNULL){
		DBPORT_Free(rec_data2);
	}
	if(rec_data != XNULL){
		DBPORT_Free(rec_data);
	}

	// Flush the output file
	status = DBPORT_FileFlush(tbl->file_handle, XDB_DEVICE_TEMP);
	XERR_OK_GO(status);

	// Close the files

	status = DBPORT_FileClose(tbl->file_handle, XDB_DEVICE_TEMP);
	tbl->file_handle = DBPORT_FILE_HANDLE_ILLEGAL;
	XERR_OK_GO(status);

	status = DBPORT_FileClose(src_h, dev_type);
	src_h = DBPORT_FILE_HANDLE_ILLEGAL;
	XERR_OK_GO(status);

	// Delete the original
	TBL_GetFileName(init->filename, TBL_ENGINE_VERSION, pXdbFileName);
	
	status = DBPORT_FileIsExist(pXdbFileName, XDB_DEVICE_TEMP, &is_exist);
	
	if((status == X_OK) && (is_exist))	{
		status = DBPORT_FileDelete(pXdbFileName, XDB_DEVICE_TEMP);
	}
	XERR_OK_GO(status);

	status = DBPORT_FileRename(filename, pXdbFileName, XDB_DEVICE_TEMP);
	XERR_OK_GO(status);

	// Rename the new version and reopen it
	if(xdb_dev[XDB_DEVICE_TEMP].p_info->handle != xdb_dev[XDB_DEVICE_PRIMARY].p_info->handle){
		status = DBPORT_FileCopy(pXdbFileName, pXdbFileName, XDB_DEVICE_TEMP, XDB_DEVICE_PRIMARY);
	XERR_OK_GO(status);

	if ((TblIsUseBackup == XTRUE) && (init -> is_use_backup == XTRUE)) {
			if(xdb_dev[XDB_DEVICE_TEMP].p_info->handle == xdb_dev[XDB_DEVICE_BACKUP].p_info->handle){
				// Create backup file on TEMP device
				TBL_GetBackupFileName (tbl->init->filename, TBL_ENGINE_VERSION, backup_filename);
				status = DBPORT_FileIsExist(backup_filename, XDB_DEVICE_BACKUP, &is_exist);

				if((status == X_OK) && (is_exist))	{
					// Ignore the return status of XTVFS_Close
					DBPORT_FileClose(tbl->backup_file_handle, XDB_DEVICE_BACKUP);
					tbl->backup_file_handle = DBPORT_FILE_HANDLE_ILLEGAL;
					status = DBPORT_FileDelete(backup_filename, XDB_DEVICE_BACKUP);
				}
	XERR_OK_GO(status);

				status = DBPORT_FileRename(pXdbFileName, backup_filename, XDB_DEVICE_BACKUP);
	XERR_OK_GO(status);
			}
			else{
				status = TblCopyToBackup (tbl, TBL_ENGINE_VERSION);
			}
		}
	}
	else if ((TblIsUseBackup == XTRUE) && (init -> is_use_backup == XTRUE)){
		status = TblCopyToBackup (tbl, TBL_ENGINE_VERSION);
	}

	status = DBPORT_FileOpen(pXdbFileName, &(tbl->file_handle), XTRUE, XDB_DEVICE_PRIMARY);
		XERR_OK_GO(status);

#ifdef XDB_PREVIOUS_ENGINE_VERSION_SUPPORT
	if(status == X_OK)
	{
		TBL_GetFileName(tbl->init->filename, XDB_PREVIOUS_ENGINE_VERSION, pPrevVersionFileName);
		XERR_OK_GO(status);

		if(tbl->prev_version_file_handle != DBPORT_FILE_HANDLE_ILLEGAL)
		{
			status = DBPORT_FileClose(tbl->prev_version_file_handle, XDB_DEVICE_ROLLBACK);
			tbl->prev_version_file_handle = DBPORT_FILE_HANDLE_ILLEGAL;
			XERR_OK_GO(status);
		}

		status = TBL_CreatePreviousVersionFile(tbl);
		XERR_OK_GO(status);

		status = TBL_CopyDataFromNewVersion(tbl);
		XERR_OK_GO(status);
		
	}
#endif

	if (tbl->backup_file_handle != DBPORT_FILE_HANDLE_ILLEGAL){
		status = DBPORT_FileClose(tbl->backup_file_handle, XDB_DEVICE_BACKUP);
		tbl->backup_file_handle = DBPORT_FILE_HANDLE_ILLEGAL;
	}
	XERR_OK_GO(status);

	XDEBUG_EXIT_POINT

 #ifdef XTVSER_FEATURE_SAFE_REMOVAL   
    /*Free memory allocated for old_init.props*/
    if (old_init.props!=XNULL){
        DBPORT_Free(old_init.props);
     }
 #endif
	XDEBUG_LOW_REPORT_1(0u, "finished, status =%d", status);
	return (status);
}


/*---------------------------------------------------------------------------*/
/** @brief Creates a mapping between old and new properties structures.
    @param[in] from_init       The initialization structure of the old schema
	@param[in] from_disk_primary_len    The primary disk length of the old schema
	@param[in] to_init      The initialization structure of the new schema
	@param[in] to_disk_primary_len    The primary disk length of the new schema
    @param[out] update_info         The mapping information
    @param[out] nullmap_idx       The index of the null-map property
	@return #XSTATUS_OK             Upon successful completion.

*/
static XSTATUS TblBuildMap(
	TBL_INIT			*from_init,
	XUSHORT 			from_disk_primary_len,
	TBL					*to_tbl,
	PROP_UPDATE_INFO	*update_info,
    XUSHORT				*from_nullmap_idx,
	XUSHORT				engine_version
)
/*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(TblBuildMap)
	int				i;
	int				len;   /* property length */
	XUSHORT			primary_len; /* accumulative length of primary properties */
	XUSHORT			secondary_len;/* accumulative length of secondary properties */
	XDB_PROP		*prop;      /* current property */
	XDB_PROP_PRIV	*prop_priv;
	XUSHORT 		to_disk_primary_len = to_tbl->disk_primary_len;
	XSTATUS			status = XSTATUS_OK;
	XSTATUS			is_found_status = XSTATUS_OK;
	XULONG			max_old_id = 0, old_props_delta = 0;
        XUCHAR			feature_id;



	XDEBUG_ASSERT (TBL_MAX_PROPS >= from_init->num_props);

	memset (update_info, 0, sizeof(PROP_UPDATE_INFO) * TBL_MAX_PROPS);
    *from_nullmap_idx	= MAX_XUSHORT_VAL;      /* some illogical value */	

	primary_len = secondary_len = 0;

	// figure out where the old props are

	for (	i = 0, prop = from_init->props;
			i < from_init->num_props;
			i++, prop++ ) {
		feature_id = (XUCHAR)XDB_PROP_FEATURE_ID(prop->id);

		if(prop->flags&XDB_PROP_DUMMY_ALIGN){
			continue;
		}
		if(feature_id == OLD_PROPS_FEATURE_ID){
			if(prop->id > max_old_id){
				max_old_id = prop->id;
			}
		}
		else{
			old_props_delta = max_old_id + 1 - i;
			break;
		}
	}

	for (	i = 0, prop = from_init->props;
			i < from_init->num_props;
			i++, prop++ ) {
		feature_id = (XUCHAR)XDB_PROP_FEATURE_ID(prop->id);

		if(prop->flags&XDB_PROP_DUMMY_ALIGN){
			continue;
		}
		if(feature_id == OLD_PROPS_FEATURE_ID){
			update_info[i].from_nullmap_bit = (XUSHORT)prop->id;
		}
		else{			
			update_info[i].from_nullmap_bit = (XUSHORT)old_props_delta + i;
		}

		len =  PropTotalSize(prop);

		update_info[i].from_len = len;

		/* primary properties are aligned one after another so offset of each is at the end of the previous*/
		if (prop->flags & XDB_PROP_PRIMARY) {
			update_info[i].from_offset = primary_len;
			primary_len += len;
		}
		else if(!(prop->flags&XDB_PROP_TERTIARY )){
			/* secondary properties are aligned one after another */
			update_info[i].from_offset = (XULONG)secondary_len + from_disk_primary_len;
			secondary_len += len;
		}
		
		is_found_status = TBL_GetPropPriv(to_tbl, prop->id, &prop_priv);
		
		if(feature_id == OLD_PROPS_FEATURE_ID){
			update_info[i].to_nullmap_bit = (XUSHORT)prop->id;
		}
		else{
		update_info[i].to_nullmap_bit = (XUSHORT)to_tbl->props_delta + prop_priv->prop_seq_id;

		}
		/* store the nullmap index */
		if (prop->flags & XDB_PROP_NULLMAP) {
			XDEBUG_ASSERT(*from_nullmap_idx == MAX_XUSHORT_VAL);  /* only one nullmap property is allowed */
			*from_nullmap_idx = i;
			XDEBUG_ASSERT(is_found_status == X_OK);
			if(is_found_status != X_OK){
				status = is_found_status;
				XERR_OK_GO(status);
			}
		}

		if(is_found_status == X_OK){
			XDB_PROP* to_prop = prop_priv->prop;
			len =  PropTotalSize(to_prop);
			update_info[i].to_len = len;
			if (to_prop->flags & XDB_PROP_PRIMARY) {
					update_info[i].to_offset = prop_priv->offset;
			}
			else if(!(prop->flags&XDB_PROP_TERTIARY )){
			/* secondary properties are aligned one after another */
				update_info[i].to_offset = (XULONG)prop_priv->offset + to_disk_primary_len;
			}
		}
		else{
			feature_id = (XUCHAR)XDB_PROP_FEATURE_ID(prop->id);

			XDEBUG_ASSERT(feature_id != OLD_PROPS_FEATURE_ID || engine_version >= TBL_ENGINE4_VERSION);
			//all old properties must be found when migrating from old db engines!
			if(feature_id == OLD_PROPS_FEATURE_ID && engine_version < TBL_ENGINE4_VERSION){
				status = XSTATUS_ERROR;
				XERR_OK_GO(status);
			}
		}
	}
	for(	i = 0, prop = from_init->props;
			i < from_init->num_props;
			i++, prop++ ){
		len =  PropTotalSize(prop);
		update_info[i].from_len = len;
		if((prop->flags&XDB_PROP_TERTIARY )){
		/* secondary properties are aligned one after another */
			update_info[i].from_offset = (XULONG)secondary_len + from_disk_primary_len;
			secondary_len += len;
		}
		is_found_status = TBL_GetPropPriv(to_tbl, prop->id, &prop_priv);
		if(is_found_status == X_OK){
			XDB_PROP* to_prop = prop_priv->prop;
			len =  PropTotalSize(to_prop);
			update_info[i].to_len = len;
			 if((prop->flags&XDB_PROP_TERTIARY )){
			/* secondary properties are aligned one after another */
				update_info[i].to_offset = (XULONG)prop_priv->offset + to_disk_primary_len;
			}
		}
	}
	XDEBUG_EXIT_POINT
	return (status);
}


/*---------------------------------------------------------------------------*/
/** @brief Copies a record with one schema to a record with another schema.
    @param[in] update_info       The mapping information between schemas.
	@param[in] src    The record to copy from.
 	@param[in] dest    The record to copy to.
	@return #XSTATUS_OK             Upon successful completion.
*/
static XSTATUS TblMapRecord(
	PROP_UPDATE_INFO	*update_info,
	XUCHAR				*src,
	XUCHAR				*dest,
    XUSHORT				from_nullmap_idx)
{
	XSTATUS	status = X_OK;
	XUSHORT	i;
	XULONG	from_nullmap_offset = update_info[from_nullmap_idx].from_offset;
	XULONG	to_nullmap_offset = update_info[from_nullmap_idx].to_offset;

	for (i = 0; i < TBL_MAX_PROPS; i++) {
		if (update_info[i].from_len && update_info[i].to_len && 
			BitIsSet(src + from_nullmap_offset, update_info[i].from_nullmap_bit)) {
				
 			BitSet(dest + to_nullmap_offset, update_info[i].to_nullmap_bit);
			if(i == from_nullmap_idx){
				continue;
			}

			if (update_info[i].from_len  <=  update_info[i].to_len){
     			memcpy(
				    dest + update_info[i].to_offset,
				    src  + update_info[i].from_offset,
				    (size_t)update_info[i].from_len );
			}
			else{
     			memcpy(
				    dest + update_info[i].to_offset,
				    src  + update_info[i].from_offset,
				    (size_t)update_info[i].to_len );
			}
		}
	}
	return (status);
}

/*---------------------------------------------------------------------------*/
/** @brief Copies the default values from the default record into the record
    @param[in] tbl	The table (that contains the the default record)
 	@param[out] dest	The record we copy into.
*/
static void TblUpdateDefVals(
	TBL					*tbl,
	XUCHAR				*dest)
{
	XDEBUG_DEFINE_FUNC(TblUpdateDefVals)
	XUCHAR		i;
	XDB_PROP	*prop;
	
	for (i = 0, prop = tbl->init->props;
	i < tbl->init->num_props;
	i++, prop++ ) {

		XDB_PROP_PRIV	*prop_priv = XNULL;
		XBOOL prop_is_set_in_dest;
		XBOOL prop_is_set_in_defrec;

		TBL_GetPropPriv(tbl, prop->id, &prop_priv);
		prop_is_set_in_dest	= BitIsSet(dest + tbl->nullmap_prop->offset, prop_priv->prop_seq_id);
		prop_is_set_in_defrec	= BitIsSet(tbl->default_rec + tbl->nullmap_prop->offset, prop_priv->prop_seq_id);
		
		//we copy the default value from the default record only if it is set in the default record
		//and not set in the target record.
		if(prop_is_set_in_defrec && !prop_is_set_in_dest){
			XUSHORT			offset = prop_priv->offset; 
			XUSHORT			dest_offset = prop_priv->offset;
			XUSHORT			len = PropTotalSize(prop);

			//if the property is secondary - it appears at the second
			//part of the record
			if(!(prop->flags & XDB_PROP_PRIMARY)){
				dest_offset += tbl->disk_primary_len;
				offset+= tbl->primary_len;
			}

			memcpy(dest + dest_offset,
				tbl->default_rec + offset,
				len);

			//setting the nullmap bit of the record
			BitSet(dest + tbl->nullmap_prop->offset, prop_priv->prop_seq_id);
		}
	}
}

#ifdef XDB_PREVIOUS_ENGINE_VERSION_SUPPORT
static XSTATUS TBL_CreatePreviousVersionFile(TBL *tbl)
{
	XDEBUG_DEFINE_FUNC(TBL_CreatePreviousVersionFile)

	XSTATUS				status = X_OK;
	char				pPrevVersionFileName[TBL_MAX_NAME];
	XBOOL				isExist = XFALSE;

	XDEBUG_LOW_REPORT_0(0u, "started");

	TBL_GetFileName(tbl->init->filename, XDB_PREVIOUS_ENGINE_VERSION,pPrevVersionFileName);

	/* delete the file for case it was corrupted and open did not succeed */
	status = DBPORT_FileIsExist(pPrevVersionFileName, XDB_DEVICE_ROLLBACK, &isExist);

	if((status == X_OK) && (isExist))
	{
		DBPORT_FileDelete(pPrevVersionFileName, XDB_DEVICE_ROLLBACK);
	}

	// create the file
	tbl->prev_version_file_handle = DBPORT_FILE_HANDLE_ILLEGAL;
	status = DBPORT_FileCreate(pPrevVersionFileName, &(tbl->prev_version_file_handle), XDB_DEVICE_ROLLBACK);
	
	XERR_OK_GO(status);

	// write the header and fill the data bytes with zeros
	status = TblInitializePrevVersion(tbl);
	XERR_OK_GO(status);

	XDEBUG_EXIT_POINT
	/* cleanup open files and variables */
	if (status != XSTATUS_OK) 
	{
		if (tbl->prev_version_file_handle != DBPORT_FILE_HANDLE_ILLEGAL) 
		{
			DBPORT_FileClose (tbl->prev_version_file_handle, XDB_DEVICE_ROLLBACK);
			tbl->prev_version_file_handle = DBPORT_FILE_HANDLE_ILLEGAL;
			DBPORT_FileDelete(pPrevVersionFileName, XDB_DEVICE_ROLLBACK);	/*Delete the rollback file if creation is incomplete*/
			XDEBUG_LOW_REPORT_1(0u,"Deleting the rollback file %s",pPrevVersionFileName);
		}
	}

	XDEBUG_LOW_REPORT_1(0u, "finished with status %d", status);

	return (status);
}

static XSTATUS TblFillOldProps(TBL *tbl, XDB_PROP_OLD **old_props)
{
	XSTATUS		status = X_OK;
	XUSHORT		i;
	XUSHORT		prop_num = 0;
	XDB_PROP	*prop;
        XUCHAR		feature_id;

	*old_props = (XDB_PROP_OLD*) DBPORT_Calloc(sizeof(XDB_PROP_OLD) * tbl->num_of_old_props, 1);
	for (i=0, prop=tbl->init->props; i<tbl->init->num_props; i++, prop++) {
		feature_id = (XUCHAR)XDB_PROP_FEATURE_ID(prop->id);

		if(feature_id == OLD_PROPS_FEATURE_ID)
		{
			(*old_props)[prop_num].id		= (XUCHAR)prop->id;
			(*old_props)[prop_num].flags	= prop->flags;
			(*old_props)[prop_num].maxlen	= prop->maxlen;
			prop_num++;
		}
	}

	return	status;
}

static XSTATUS TBL_ReadHeaderPrevVersion(
	DBPORT_FILE_HANDLE	file_handle,
	TBL_HEADER_PREV_VERSION *header,
	XDB_DEVICE_TYPE device_type
)
{
	XDEBUG_DEFINE_FUNC(TBL_ReadHeaderPrevVersion)

	XSTATUS			status = XSTATUS_OK;

	/* read the header */
	status = SeekReadAtomic(
					file_handle,
				 	0,
					header,
					sizeof(TBL_HEADER_PREV_VERSION),
					device_type);
	FixHeaderPrevVersion(I2XBOOL(header->endian != 0x12345678), header);
	return (status);
}

static XSTATUS	TblCalcOldPropPrmAndSecLengths(
	XDB_PROP_OLD* props,
	XUSHORT	num_props,
	XUSHORT *primary_len,
	XUSHORT *secondary_len
)
{
	XDEBUG_DEFINE_FUNC(TblCalcOldPropPrmAndSecLengths)

	XSTATUS status = XSTATUS_OK;
	XUSHORT	i = 0;
	*primary_len	= 0;
	*secondary_len	= 0;

	for (i = 0; i < num_props; i++) {
		if(props[i].flags&XDB_PROP_DUMMY_ALIGN){
			continue;
		}
		if (props[i].flags & XDB_PROP_PRIMARY) {
			*primary_len += OldPropTypeSize(&props[i]) * props[i].maxlen;
		} else {
			*secondary_len += OldPropTypeSize(&props[i]) * props[i].maxlen;
		}

	}
	return status;
}

static XUSHORT OldPropTypeSize (XDB_PROP_OLD *prop)
{
	XDEBUG_DEFINE_FUNC(OldPropTypeSize)

	XUSHORT size = 0;

	switch ( XDB_PROP_BASE_TYPE(prop) ) {

		case XDB_PROP_CHAR:
		case XDB_PROP_UCHAR:
			size = sizeof(XCHAR);
			break;

		case XDB_PROP_SHORT:
		case XDB_PROP_USHORT:
			size = sizeof(XSHORT);
			break;

		case XDB_PROP_LONG:
		case XDB_PROP_ULONG:
			size = sizeof(XLONG);
			break;

		default:
			XDEBUG_ASSERT (XFALSE);
			break;
	}

	return (size);
}

static void FixHeaderPrevVersion(
	XBOOL is_reverse,
	TBL_HEADER_PREV_VERSION *pHeader
)
{
	FixShort(is_reverse, &(pHeader->schema));
	FixShort(is_reverse, &(pHeader->engine_version));
	FixLong(is_reverse, &(pHeader->prop_offset));
	FixLong(is_reverse, &(pHeader->base_offset));
	FixLong(is_reverse, &(pHeader->max_records));
	FixLong(is_reverse, &(pHeader->num_props));
#if (XDB_PREVIOUS_ENGINE_VERSION >= 3)
		FixShort(is_reverse, &(pHeader->disk_primary_len));
		FixShort(is_reverse, &(pHeader->disk_secondary_len));
		FixLong(is_reverse, &(pHeader->header_checksum));
		FixLong(is_reverse, &(pHeader->props_checksum));
#endif
}

static XSTATUS TblInitializePrevVersion(TBL *tbl)
{
	XDEBUG_DEFINE_FUNC(TblInitializePrevVersion)
	TBL_HEADER_PREV_VERSION header;
	XLONG			data_size;
	XSTATUS			status = X_OK;
	XDB_PROP_OLD	*old_props;

	XDEBUG_LOW_REPORT_0(0u, "started");

	status = TblGetPrimaryAndSecondaryLengths(tbl->init, &(tbl->primary_len),
		&(tbl->secondary_len) );

	XDEBUG_LOW_REPORT_3(0u, "Primary length = %d, secondary length = %d, status = %d", 
		tbl->primary_len, tbl->secondary_len, status);
	XERR_OK_GO(status);

	status = TblFillOldProps(tbl, &old_props);
	XERR_OK_GO(status);
	
	strcpy((char *)header.name, (char *)tbl->init->filename);
	header.schema		  = tbl->init->schema + XDB_ROLLBACK_SUPPORT_SCHEMA_INCREASE;
	header.engine_version = XDB_PREVIOUS_ENGINE_VERSION;
	header.prop_offset    = DiskSize(sizeof(TBL_HEADER_PREV_VERSION));
	
	header.base_offset	  =	header.prop_offset + DiskSize(sizeof(XDB_PROP_OLD) * (XULONG)tbl->num_of_old_props);
	header.max_records	  = tbl->init->max_records;
	header.num_props	  = tbl->num_of_old_props;
	header.endian		  = 0x12345678;

	data_size = tbl->init->max_records * ((XULONG)tbl->old_primary_len + tbl->old_secondary_len);

	XDEBUG_LOW_REPORT_1(0u, "Header and properties are wrote to the prev file, status = %d", status);
#if (XDB_PREVIOUS_ENGINE_VERSION == 3)
	
	header.disk_primary_len		= (XUSHORT)PrmDiskSize(tbl->old_primary_len);
	header.disk_secondary_len	= (XUSHORT)SecDiskSize(tbl->old_secondary_len);
	header.props_checksum		= TblCalcChecksum((XCHAR *)old_props, sizeof(XDB_PROP_OLD) * (XULONG)tbl->num_of_old_props);
	header.header_checksum = 0;
	header.header_checksum = TblCalcChecksum(&header, sizeof (TBL_HEADER_PREV_VERSION));
#endif
		
	status = DBPORT_FileWrite(tbl->prev_version_file_handle, (XCHAR *)&header, sizeof(TBL_HEADER_PREV_VERSION), 
		XDB_DEVICE_ROLLBACK);
	XERR_OK_GO(status);

	/*filling with zeros until the next sector. in db2 it does nothing*/
	status = DBPORT_FileWriteZeros(tbl->prev_version_file_handle, 
		DiskSize(sizeof(TBL_HEADER_PREV_VERSION)) - sizeof(TBL_HEADER_PREV_VERSION), XDB_DEVICE_ROLLBACK);
	XERR_OK_GO(status);
	
	status = DBPORT_FileWrite(tbl->prev_version_file_handle, (XCHAR *)old_props, 
		sizeof(XDB_PROP_OLD) * (XULONG)tbl->num_of_old_props, XDB_DEVICE_ROLLBACK);
	XERR_OK_GO(status);

	/*filling with zeros until the next sector. in db2 it does nothing*/
	status = DBPORT_FileWriteZeros(tbl->prev_version_file_handle, 
		DiskSize(sizeof(XDB_PROP_OLD) * (XULONG)tbl->num_of_old_props) - (sizeof(XDB_PROP_OLD) * (XULONG)tbl->num_of_old_props),
		XDB_DEVICE_ROLLBACK);
	XERR_OK_GO(status);

	data_size = tbl->init->max_records * (PrmDiskSize(tbl->old_primary_len) + SecDiskSize(tbl->old_secondary_len));

	XDEBUG_LOW_REPORT_1(0u, "Header and properties are wrote to the prev file, status = %d", status);
	status = DBPORT_FileWriteZeros(tbl->prev_version_file_handle, data_size, XDB_DEVICE_ROLLBACK);

	XERR_OK_GO(status);
	status = DBPORT_FileFlush(tbl->prev_version_file_handle, XDB_DEVICE_ROLLBACK);

	XDEBUG_EXIT_POINT

	if (status != XSTATUS_OK) 
	{
		XBOOL	isExist = XFALSE;
		char	pPrevVersionFileName[TBL_MAX_NAME];		
		
		TBL_GetFileName(tbl->init->filename, XDB_PREVIOUS_ENGINE_VERSION, pPrevVersionFileName);

		DBPORT_FileIsExist(pPrevVersionFileName, XDB_DEVICE_ROLLBACK, &isExist);
		if(isExist)
		{
			if(tbl->prev_version_file_handle != DBPORT_FILE_HANDLE_ILLEGAL){
				DBPORT_FileClose (tbl->prev_version_file_handle, XDB_DEVICE_ROLLBACK);
			}
			DBPORT_FileDelete(pPrevVersionFileName, XDB_DEVICE_ROLLBACK);
			tbl->prev_version_file_handle = DBPORT_FILE_HANDLE_ILLEGAL;
		}
	}
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
    if (old_props != XNULL){
        DBPORT_Free(old_props); 

    }
#endif
	XDEBUG_LOW_REPORT_1(0u, "finished with status %d", status);

	return (status);
}

static XSTATUS TblMapRecordForPrevVersion(TBL* tbl, 
										  XCHAR* rec_data, 
										  XCHAR* rec_data2,
										  XUSHORT old_primary_len,
										  XUSHORT old_secondary_len)
{
	XDEBUG_DEFINE_FUNC(TblMapRecordForPrevVersion)

	if((tbl == XNULL) || (rec_data == XNULL) || (rec_data2 == XNULL))
	{
		XDEBUG_ASSERT_ZERO("Null pointer is given to the function!!!");
		return XDB_ERR_INVALID_PARAMS;
	}	

	memcpy(rec_data2, rec_data, old_primary_len);
	memcpy(rec_data2+PrmDiskSize(old_primary_len), rec_data+tbl->disk_primary_len, old_secondary_len);

	if (XDB_PREVIOUS_ENGINE_VERSION >= 3){
		XULONG checksum = 0;
		
		checksum = TblCalcChecksum (rec_data2, old_primary_len);
		memcpy(rec_data2 + old_primary_len, &checksum, TBL_CHECKSUM_SIZE);
		checksum = TblCalcChecksum (rec_data2 + PrmDiskSize(old_primary_len), old_secondary_len);
		memcpy(rec_data2 + PrmDiskSize(old_primary_len) + old_secondary_len, &checksum, TBL_CHECKSUM_SIZE);
	}

	return X_OK;
}


static XSTATUS CalcOldEngineParams(TBL_INIT* old_init, XUSHORT* num_of_old_props, 
								   XUSHORT* old_primary_len, XUSHORT* old_secondary_len)
{
	XSTATUS		status = X_OK;
	XUSHORT		i, len;

	XDB_PROP*	prop;
        XUCHAR		feature_id;

	*num_of_old_props	= 0;
	*old_primary_len	= 0;
	*old_secondary_len	= 0;

	for(i = 0, prop = old_init->props; i < old_init->num_props; i++, prop++) {
	feature_id = (XUCHAR)XDB_PROP_FEATURE_ID(prop->id);

		if(prop->flags&XDB_PROP_DUMMY_ALIGN){
			continue;
		}
		if(feature_id != OLD_PROPS_FEATURE_ID){
			continue;
		}
		(*num_of_old_props)++;
		len = PropTotalSize(prop);

		if (prop->flags & XDB_PROP_PRIMARY) {
			(*old_primary_len)+= len;
		}
		else {
			(*old_secondary_len)+= len;
		}
	}
	return status;

}

static XSTATUS TBL_CopyDataFromNewVersion(TBL *tbl)
{

	XDEBUG_DEFINE_FUNC(TBL_CopyDataFromNewVersion)

	XSTATUS		status = XSTATUS_OK;
	TBL_HEADER	header;
	TBL_INIT	old_init;
	XCHAR		*rec_data = XNULL;	
	XCHAR		*rec_data2 = XNULL;	
	XULONG		offset=0;
	XULONG		prev_version_base_offset=0;
	XUSHORT		recnum=0;
	XUSHORT		rec_data_len = 0; /* Length allocated to rec_data */
	XUSHORT		rec_data2_len = 0; /* Length allocated to rec_data */
	XUSHORT		num_of_old_props;
	XUSHORT		old_primary_len; 
	XUSHORT		old_secondary_len;
	char		pPrevVersionFileName[TBL_MAX_NAME];

	XDEBUG_LOW_REPORT_0(0u, "started");

	status = TBL_ReadHeader(tbl->file_handle, &header, XDB_DEVICE_PRIMARY);
	XERR_OK_GO(status);

	status = TblReadOldInit(tbl->file_handle, &header, &old_init, tbl->init, XDB_DEVICE_PRIMARY);
	XERR_OK_GO(status);
	
	XDEBUG_LOW_REPORT_3(0u, "header schema is %d, engine_version = %d, status = %d", 
		header.schema, header.engine_version, status);

	if(header.engine_version>XDB_PREVIOUS_ENGINE_VERSION)
	{
		// get current primary and secondary lengths
		status = TblGetPrimaryAndSecondaryLengths(&old_init,&(tbl->primary_len),
			&(tbl->secondary_len));
		XERR_OK_GO(status);

		tbl->disk_primary_len = (XUSHORT)TblMemDiskSize ((XULONG)tbl->primary_len + TBL_CHECKSUM_SIZE) ;
		if (tbl->secondary_len > 0){
			tbl->disk_secondary_len = (XUSHORT)TblMemDiskSize ((XULONG)tbl->secondary_len + TBL_CHECKSUM_SIZE) ;
		} 
		else{
			tbl->disk_secondary_len = 0;
		}

		tbl->base_offset = header.base_offset;

		rec_data_len = (XUSHORT)(TblMemDiskSize((XULONG)tbl->disk_primary_len + tbl->disk_secondary_len) 
			+ TblFileMemAlignMask + TblFileSectorSize);
		
		status = CalcOldEngineParams(&old_init, &num_of_old_props, &old_primary_len, &old_secondary_len);
		XERR_OK_GO(status);

		rec_data2_len = (XUSHORT)(PrmDiskSize(old_primary_len) + SecDiskSize(old_secondary_len) + 
			TblFileMemAlignMask + TblFileSectorSize);
	
		/* important - DO NOT allocate memory until the next DBPORT_Free*/
		rec_data = DBPORT_Calloc (rec_data_len, 1);
		rec_data2 = DBPORT_Calloc (rec_data2_len, 1);
		if((rec_data == XNULL) || (rec_data2 == XNULL))
		{
			XDEBUG_ASSERT_ZERO ("memory allocation failed");
			XERR_RAISE (status, XDB_ERR_MALLOC_FAILED);
		}

		XDEBUG_LOW_REPORT_5(0u, "RecDataLen = %d, primary size = %d, secondary size = %d, \
			base offset = %d, status = %d",
			rec_data_len, tbl->primary_len, tbl->secondary_len, tbl->base_offset, 
			status);

		if (XDB_PREVIOUS_ENGINE_VERSION < TBL_ENGINE4_VERSION) 
		{
			prev_version_base_offset = DiskSize(sizeof(TBL_HEADER_PREV_VERSION)) + 
				DiskSize(sizeof(XDB_PROP_OLD) * (XULONG)num_of_old_props);

			for (recnum=0; (recnum < old_init.max_records) && (status == X_OK); recnum++) 
			{
				// read from the original new format table
				offset = TBL_DISK_PRIMARY(tbl, recnum);

				if (status == X_OK){
					status = SeekReadAtomic (tbl->file_handle, offset, TBL_MEM_ALIGN(rec_data), 
					(XULONG)tbl->disk_primary_len + tbl->disk_secondary_len, XDB_DEVICE_PRIMARY);
				}

				if (status == X_OK) 
				{
					memset(rec_data2, 0, rec_data2_len);
					status = TblMapRecordForPrevVersion(tbl, TBL_MEM_ALIGN(rec_data), TBL_MEM_ALIGN(rec_data2), 
						old_primary_len, old_secondary_len);
				}

				if (status == X_OK)
				{
					XULONG actual_data_len = PrmDiskSize(old_primary_len) + SecDiskSize(old_secondary_len);
					offset = prev_version_base_offset + recnum * actual_data_len;
					status = SeekWriteAtomic (tbl->prev_version_file_handle,
						offset, TBL_MEM_ALIGN(rec_data2), actual_data_len, XDB_DEVICE_ROLLBACK);
				}
			}
		}
		if(rec_data2 != XNULL){
			DBPORT_Free(rec_data2);
		}
		if(rec_data != XNULL){
			DBPORT_Free(rec_data);
		}

		XDEBUG_LOW_REPORT_1(0u, "data wrote, status = %d", status);
	}

	status = DBPORT_FileFlush(tbl->prev_version_file_handle, XDB_DEVICE_ROLLBACK);
	XERR_OK_GO(status);

	XDEBUG_EXIT_POINT
		
	/* cleanup open files and variables */
	if (status != XSTATUS_OK) 
	{
		if (tbl->prev_version_file_handle != DBPORT_FILE_HANDLE_ILLEGAL) 
		{
			TBL_GetFileName(tbl->init->filename, XDB_PREVIOUS_ENGINE_VERSION,pPrevVersionFileName);
			DBPORT_FileClose (tbl->prev_version_file_handle, XDB_DEVICE_ROLLBACK);
			tbl->prev_version_file_handle = DBPORT_FILE_HANDLE_ILLEGAL;
			DBPORT_FileDelete(pPrevVersionFileName, XDB_DEVICE_ROLLBACK);	/*Delete the rollback file in case of error in copying data*/
			XDEBUG_LOW_REPORT_1(0u,"Deleting the rollback file %s",pPrevVersionFileName);
		}
	}

#ifdef XTVSER_FEATURE_SAFE_REMOVAL
    //Free memory allocated for old_init->props inside TblReadOldInit

    if (old_init.props != XNULL){
        DBPORT_Free(old_init.props);
  
    }
#endif
	XDEBUG_LOW_REPORT_1(0u, "finished with status = %d", status);
	return (status);
}


#endif


/*---------------------------------------------------------------------------*/
/** @brief Read old init structure from file.
    @param[in] file_handle  File to read from.
    @param[out] header  Header of DB from file.
    @param[out] old_init  Initialization structure of table in file.
    @param[in] init  Initialization structure of updated table (from code).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
static XSTATUS TblReadOldInit(
	DBPORT_FILE_HANDLE	file_handle,
	TBL_HEADER		*header,
	TBL_INIT		*old_init,
	TBL_INIT			*new_init,
	XDB_DEVICE_TYPE		device_type
)
{
	XDEBUG_DEFINE_FUNC(TblReadOldInit)

	XSTATUS			status = XSTATUS_OK;
	
#ifdef XDB_PREVIOUS_ENGINE_VERSION_SUPPORT
	XUSHORT i;
#endif

	/* read the header */
	status = TBL_ReadHeader(file_handle, header, device_type);
	XERR_OK_GO(status);

	if(header->engine_version >= TBL_ENGINE3_VERSION){		
		XULONG header_checksum = header->header_checksum;
		header->header_checksum = 0;
		/* checksum is relevant only if file is post engine3 changes */
		if ((header->engine_version >= TBL_ENGINE3_VERSION) && (header_checksum != TblCalcChecksum(header, sizeof(TBL_HEADER)))) {
			XDEBUG_WARNING_1(0u, "checksum failed. header_checksum = 0x%x", header_checksum);
			status = XDB_ERR_RECOVERY_FAILED_DISK_ERROR;
		}
	}
	XERR_OK_GO(status);

	/* some init parameters always come from the source code init */

	if (old_init) {
		memcpy(old_init, new_init, sizeof(TBL_INIT));

		old_init->schema		= header->schema;
		old_init->num_props		= (XUCHAR)header->num_props;
		old_init->max_records	= (XSHORT)header->max_records;
		old_init->props = (XDB_PROP *)DBPORT_Calloc(sizeof(XDB_PROP), (size_t)header->num_props);
		XDEBUG_ASSERT (old_init->props);
		if (old_init -> props == XNULL) {
			XERR_RAISE (status, XSTATUS_ERROR);
		}

		/* find the property list according to the file header */
#ifdef XDB_PREVIOUS_ENGINE_VERSION_SUPPORT

		if (header->engine_version < TBL_ENGINE4_VERSION) {
			XDB_PROP_OLD *old_props = (XDB_PROP_OLD *)DBPORT_Calloc(sizeof(XDB_PROP_OLD), (size_t)header->num_props);
			status = SeekReadAtomic(file_handle, header->prop_offset, old_props, 
				sizeof(XDB_PROP_OLD) * header->num_props, device_type);
			XERR_OK_GO(status);
			if ((header->engine_version >= TBL_ENGINE3_VERSION) &&
				header->props_checksum != TblCalcChecksum(old_props, sizeof(XDB_PROP_OLD) * header->num_props)) {
				status = XDB_ERR_RECOVERY_FAILED_DISK_ERROR;
				XDEBUG_WARNING_1(0u, "checksum failed. header.props_checksum = 0x%x", header->props_checksum);
			} 
			XERR_OK_GO(status);
			for(i = 0; i < header->num_props; i++){
				old_init->props[i].id = old_props[i].id;
				old_init->props[i].flags = old_props[i].flags;
				old_init->props[i].maxlen = old_props[i].maxlen;
			}
			DBPORT_Free(old_props);
		}
		else
#endif			
		{
			/* find the property list according to the file header */
			status = SeekReadAtomic(file_handle, header->prop_offset, old_init->props, 
				sizeof(XDB_PROP) * header->num_props, device_type);
			if ((header->engine_version >= TBL_ENGINE3_VERSION) &&
				header->props_checksum != TblCalcChecksum(old_init->props, sizeof(XDB_PROP) * header->num_props)) {
				status = XDB_ERR_RECOVERY_FAILED_DISK_ERROR;
				XDEBUG_WARNING_1(0u, "checksum failed. header.props_checksum = 0x%x", header->props_checksum);
			} 
			XERR_OK_GO(status);
		}
		XERR_OK_GO(status);
	}

	XDEBUG_EXIT_POINT
	return (status);
}

#ifdef XDB_PREVIOUS_ENGINE_VERSION_SUPPORT

static XSTATUS CleanNewFilesIfNeeded(TBL* pTable, TBL_HEADER_PREV_VERSION* header)
{
	XDEBUG_DEFINE_FUNC(CleanNewFilesIfNeeded)

	XSTATUS	status = XSTATUS_OK;
	char pTempName[TBL_MAX_NAME];
	XBOOL	isExist = XFALSE;

	if((header->schema & XDB_ROLLBACK_SUPPORT_SCHEMA_INCREASE) == 0)
	{
		XDEBUG_LOW_REPORT_0(0u, "Cleanup for new files format is required");
		/* we suppose there was roll back and new db version is required */
		TBL_GetFileName(pTable->init->filename, TBL_ENGINE_VERSION ,pTempName);
		status = DBPORT_FileIsExist(pTempName, XDB_DEVICE_PRIMARY, &isExist);
		if((status == X_OK) && (isExist == XTRUE))
		{
			XDEBUG_LOW_REPORT_1(0u, "Going to delete %s main file", pTempName);
			DBPORT_FileDelete(pTempName, XDB_DEVICE_PRIMARY);
		}
		status = DBPORT_FileIsExist(pTempName, XDB_DEVICE_TEMP, &isExist);
		if((status == X_OK) && (isExist == XTRUE))
		{
			XDEBUG_LOW_REPORT_1(0u, "Going to delete %s main file", pTempName);
			DBPORT_FileDelete(pTempName, XDB_DEVICE_TEMP);
		}
		status = DBPORT_FileIsExist(pTempName, XDB_DEVICE_ROLLBACK, &isExist);
		if((status == X_OK) && (isExist == XTRUE))
		{
			XDEBUG_LOW_REPORT_1(0u, "Going to delete %s main file", pTempName);
			DBPORT_FileDelete(pTempName, XDB_DEVICE_ROLLBACK);
		}
		if((TblIsUseBackup == XTRUE) && (pTable->init -> is_use_backup == XTRUE))
		{
		TBL_GetBackupFileName(pTable->init->filename, TBL_ENGINE_VERSION, pTempName);
			status = DBPORT_FileIsExist(pTempName, XDB_DEVICE_BACKUP, &isExist);
		if((status == X_OK) && (isExist == XTRUE))
		{
			XDEBUG_LOW_REPORT_1(0u, "Going to delete %s backup file", pTempName);
				//DBPORT_FileClose()
				DBPORT_FileDelete(pTempName, XDB_DEVICE_BACKUP);
			}
		}
	}
	return status;
}


XSTATUS	RecordWritePrevEng(TBL* tbl, XUSHORT recnum, XBOOL write_secondary)
{	
	XDEBUG_DEFINE_FUNC(RecordWritePrevEng)

	XSTATUS status = XSTATUS_OK;

	
#ifdef XDB_PREVIOUS_ENGINE_VERSION_SUPPORT

#if(XDB_PREVIOUS_ENGINE_VERSION > 3)
#error version not supported
#endif

	// find the record info
	
	TBL_RECORD *record = tbl->records + recnum;

	XULONG offset = OLD_ENG_PRIMARY(tbl, recnum);

	if(XDB_PREVIOUS_ENGINE_VERSION >= TBL_ENGINE3_VERSION)
	{
		XULONG checksum = TblCalcChecksum (TBL_MEM_ALIGN (tbl -> pRead_write_buffer), tbl->old_primary_len);
		memcpy(	TBL_MEM_ALIGN (tbl -> pRead_write_buffer) + tbl->old_primary_len, &checksum, TBL_CHECKSUM_SIZE);
	}
	status = SeekWriteAtomic( tbl->prev_version_file_handle, offset, TBL_MEM_ALIGN (tbl -> pRead_write_buffer), 
		PrmDiskSize(tbl->old_primary_len), XDB_DEVICE_ROLLBACK);
	if((status != X_OK) && XUTIL_IsInCriticalState()) {
		/* Reset fatal error if set as the failure of rollback file write is not critical*/
		XUTIL_SetFatalErrorInfo(X_OK, (XSTRING)"Reset for rollbk db");
		/*Mark the rollback file for recovery at next boot-up*/
		RollSetForRecoveryAtBootUp(tbl);
	}
		
	XERR_OK_GO(status);
	
	if(write_secondary == XTRUE)
	{
		offset+=PrmDiskSize(tbl->old_primary_len);
		if(XDB_PREVIOUS_ENGINE_VERSION >= 3)
		{
			XULONG checksum = TblCalcChecksum (TBL_MEM_ALIGN (tbl -> pRead_write_buffer) + tbl->disk_primary_len,
				tbl->old_secondary_len);
			memcpy(	TBL_MEM_ALIGN (tbl -> pRead_write_buffer) + tbl->disk_primary_len + tbl->old_secondary_len,
				&checksum, TBL_CHECKSUM_SIZE);
		}
		status = SeekWriteAtomic(tbl->prev_version_file_handle, offset, 
			TBL_MEM_ALIGN (tbl -> pRead_write_buffer) + tbl->disk_primary_len, 
			SecDiskSize(tbl->old_secondary_len), XDB_DEVICE_ROLLBACK);
		if((status != X_OK) && XUTIL_IsInCriticalState()) {
			/* Reset fatal error if set as the failure of rollback file write is not critical*/
			XUTIL_SetFatalErrorInfo(X_OK, (XSTRING)"Reset for rollbk db");
			/*Mark the rollback file for recovery at next boot-up*/
			RollSetForRecoveryAtBootUp(tbl);
		}

		XERR_OK_GO(status);
		status = CACHE_SetDirty(tbl->cache, record->cache_handle, XFALSE);
	}

	XDEBUG_EXIT_POINT
	
#endif
	
	return status;
}


static XSTATUS	RollSetForRecoveryAtBootUp(TBL* tbl)
{	
	XDEBUG_DEFINE_FUNC(RollSetForRecoveryAtBootUp)

	XSTATUS status = XSTATUS_OK;
	TBL_HEADER_PREV_VERSION header;

	memset(&header,0,sizeof(TBL_HEADER_PREV_VERSION));
	status = TBL_ReadHeaderPrevVersion(tbl->prev_version_file_handle, &header, XDB_DEVICE_ROLLBACK);
	if((status != X_OK) && XUTIL_IsInCriticalState()) {
		/* Reset fatal error if set as the failure of rollback file write is not critical*/
		XUTIL_SetFatalErrorInfo(X_OK, (XSTRING)"Reset for rollbk db");
	}
	XERR_OK_GO(status);
	/*Mask the header schema to mark the rollback file for recovery at next boot-up*/
	header.schema = header.schema | XDB_ROLLBACK_RECOVERY_SCHEMA;
#if (XDB_PREVIOUS_ENGINE_VERSION >= 3)
	header.header_checksum = 0;
	header.header_checksum = TblCalcChecksum(&header, sizeof (TBL_HEADER_PREV_VERSION));
#endif
	/* Write the modified header schema on to the disk*/
	status = SeekWriteAtomic( tbl->prev_version_file_handle, 0, &header, sizeof(TBL_HEADER_PREV_VERSION), XDB_DEVICE_ROLLBACK);
	if((status != X_OK) && XUTIL_IsInCriticalState()) {
		/* Reset fatal error if set as the failure of rollback file write is not critical*/
		XUTIL_SetFatalErrorInfo(X_OK, (XSTRING)"Reset for rollbk db");
	}
	XERR_OK_GO(status);
	XDEBUG_LOW_REPORT_0(0u,"Rollback file marked for recovery at next boot-up");
	
	XDEBUG_EXIT_POINT
	return status;
}


static XSTATUS RollFindPrevVersionFile(TBL* pTable, XUSHORT* pnVersionID, XBOOL is_backup)
{
	XDEBUG_DEFINE_FUNC(RollFindPrevVersionFile)
		
	XSTATUS status = X_OK;
	char pPrevName[TBL_MAX_NAME];
	XUSHORT i = 0;
	XBOOL isExist = XFALSE;
	XDB_DEVICE_TYPE device_type;
	
	*pnVersionID = XDB_UNSUPPORTED_VERSION;
	for(i=TBL_ENGINE_VERSION-1; i>XDB_UNSUPPORTED_VERSION; i--)
	{
		if(is_backup == XFALSE){
			TBL_GetFileName(pTable->init->filename, i,pPrevName);
			device_type = XDB_DEVICE_ROLLBACK;
		}
		else{
			TBL_GetBackupFileName(pTable->init->filename, i,pPrevName);
			device_type = XDB_DEVICE_BACKUP;
		}
		
		status = DBPORT_FileIsExist(pPrevName, device_type, &isExist);
		
		if((status == X_OK) && (isExist == XTRUE))
		{
			*pnVersionID = i;
			break;
		}
		else
		{
			status = X_OK;
		}
	}
	
	XDEBUG_LOW_REPORT_2(0u, "Previous version = %d, status = %d", *pnVersionID, status);
	
	return status;
}

static void RollCheckFiles(TBL* pTable,
						  XUSHORT* pnVersionID)
{
	XDEBUG_DEFINE_FUNC(RollCheckFiles)
	
	XSTATUS status = X_OK;
	XSTATUS file_status = X_ERROR;
	char pTempName[TBL_MAX_NAME];
	TBL_HEADER_PREV_VERSION header;
	XBOOL is_critical_state = XFALSE;
	XBOOL is_delete_file = XFALSE;
	DBPORT_FILE_HANDLE prev_version_file_handle = DBPORT_FILE_HANDLE_ILLEGAL;
	XDB_PROP_OLD* props;
	XUSHORT primary_len = 0;
	XUSHORT secondary_len = 0;
#if (XDB_PREVIOUS_ENGINE_VERSION >= 3)	
	XULONG	checksum = 0;
#endif
	
	/* we do not want to cause FATAL error if we can repair database from backup copy */
	is_critical_state = XUTIL_IsInCriticalState();

	XUTIL_SetInCriticalState(XFALSE);
	XDEBUG_LOW_REPORT_0(0u, "Check files for inconsistency");

	/* the function should be called only if the previous version file exists
		so we do not check the file existence here once more time*/
	TBL_GetFileName(pTable->init->filename, *pnVersionID,pTempName);
	if(status == X_OK)
	{
		file_status = DBPORT_FileOpen(pTempName, &prev_version_file_handle, XFALSE, XDB_DEVICE_ROLLBACK);
		if(file_status != X_OK)
		{
			status = file_status;
			is_delete_file = XTRUE;
			XERR_OK_GO(status);
		}
	}

	if(status == X_OK)
	{
		XCHAR		*rec_data_rollback = XNULL;   /* buffer to hold record data */
		XULONG		rec_data_len = 0; /* Length allocated to rec_data */
		XULONG offset;

		memset(&header,0,sizeof(TBL_HEADER_PREV_VERSION));
		status = TBL_ReadHeaderPrevVersion(prev_version_file_handle, &header, XDB_DEVICE_ROLLBACK);
		if(status != X_OK) {
			XDEBUG_LOW_REPORT_0(0u, "Failed to read the header");
			is_delete_file = XTRUE;
			XERR_OK_GO(status);
		}
#if (XDB_PREVIOUS_ENGINE_VERSION >= 3)
		checksum = header.header_checksum;
		header.header_checksum = 0;
		if(checksum != TblCalcChecksum(&header, sizeof(TBL_HEADER_PREV_VERSION))) {
			XDEBUG_LOW_REPORT_0(0u, "Header checksum validation failure");
			is_delete_file = XTRUE;
			XERR_GO(status != X_OK);	/*Not an error. Go to end of function*/
		}
#endif
		/*CQ999666*/
		/*Delete the file if the schema in the header is masked for recovery*/
		if((header.schema & XDB_ROLLBACK_RECOVERY_SCHEMA) != 0) {
			XDEBUG_LOW_REPORT_0(0u, "Rollback file marked for recovery");
			is_delete_file = XTRUE;
			XERR_GO(status != X_OK);	/*Not an error. Go to end of function*/
		}
		props = (XDB_PROP_OLD*)DBPORT_Calloc(sizeof(XDB_PROP_OLD), (size_t)header.num_props);
		if (props == XNULL)
		{
			XDEBUG_ASSERT_ZERO ("Failed to allocate buffers");
		}
		status = SeekReadAtomic(prev_version_file_handle, header.prop_offset, props, 
			sizeof(XDB_PROP_OLD) * header.num_props, XDB_DEVICE_ROLLBACK);
		if(status != X_OK) {
			XDEBUG_LOW_REPORT_0(0u, "Failed to read the property list");
			is_delete_file = XTRUE;
			DBPORT_Free(props);
			XERR_OK_GO(status);
		}
#if (XDB_PREVIOUS_ENGINE_VERSION >= 3)		
		if (header.props_checksum != TblCalcChecksum(props, sizeof(XDB_PROP_OLD) * header.num_props))
		{
			XDEBUG_LOW_REPORT_0(0u, "Property checksum validation failure");		
			is_delete_file = XTRUE;
			DBPORT_Free(props);
			XERR_GO(status != X_OK);	/*Not an error. Go to end of function*/
		}
#endif		
		/*Calculate the length of primary and secondary properties using the property list details read from file*/
		status = TblCalcOldPropPrmAndSecLengths(props, header.num_props, &primary_len, &secondary_len);
		if(status != X_OK) {
			XDEBUG_LOW_REPORT_0(0u, "Failed to calculate the primary and secondary lengths");		
			is_delete_file = XTRUE;
			DBPORT_Free(props);
			XERR_OK_GO(status);
		}
		DBPORT_Free(props);
		rec_data_len = TblMemDiskSize(PrmDiskSize(primary_len) + SecDiskSize(secondary_len)) +
				TblFileMemAlignMask + TblFileSectorSize;
		
		rec_data_rollback = DBPORT_Calloc ((size_t)rec_data_len, 1);
		if (rec_data_rollback == XNULL)
		{
			XDEBUG_ASSERT_ZERO ("Failed to allocate buffers");
		}

		memset (rec_data_rollback, 0, (size_t)rec_data_len);
		offset = header.base_offset + ((header.max_records-1) * (PrmDiskSize(primary_len) + SecDiskSize(secondary_len)));

		/* read the last record data from Rollback file */
		status = SeekReadAtomic(prev_version_file_handle, offset, TBL_MEM_ALIGN(rec_data_rollback),
			(PrmDiskSize(primary_len)+SecDiskSize(secondary_len)), XDB_DEVICE_ROLLBACK);
		if(status != X_OK) {
			XDEBUG_LOW_REPORT_0(0u, "Failed to read the last record");
			is_delete_file = XTRUE;
			DBPORT_Free(rec_data_rollback);
			XERR_OK_GO(status);
		}
#if (XDB_PREVIOUS_ENGINE_VERSION >= 3)
		memcpy (&checksum, TBL_MEM_ALIGN(rec_data_rollback)+ primary_len, TBL_CHECKSUM_SIZE);
		if(checksum != TblCalcChecksum(TBL_MEM_ALIGN(rec_data_rollback), primary_len)) {
			XDEBUG_LOW_REPORT_0(0u, "Primary checksum validation failure");		
			is_delete_file = XTRUE;
			DBPORT_Free(rec_data_rollback);
			XERR_GO(status != X_OK);
		}
		memcpy (&checksum, TBL_MEM_ALIGN(rec_data_rollback) + header.disk_primary_len + secondary_len, TBL_CHECKSUM_SIZE);
		if(checksum != TblCalcChecksum(TBL_MEM_ALIGN(rec_data_rollback) + header.disk_primary_len, secondary_len)) {
			XDEBUG_LOW_REPORT_0(0u, "Secondary checksum validation failure");						
			is_delete_file = XTRUE;
			DBPORT_Free(rec_data_rollback);
			XERR_GO(status != X_OK);
		}
#endif
		DBPORT_Free(rec_data_rollback);

	}

	if(status == X_OK)
	{
		XDEBUG_LOW_REPORT_2(0u, "Previous version is %d, Schema number is 0x%x",
			*pnVersionID, header.schema);
		/*removing the new db format files if they are old (before rollback was done)*/
		CleanNewFilesIfNeeded(pTable, &header);
	}

	XDEBUG_EXIT_POINT

	if((file_status == X_OK) && (prev_version_file_handle != DBPORT_FILE_HANDLE_ILLEGAL))
	{
		DBPORT_FileClose (prev_version_file_handle, XDB_DEVICE_ROLLBACK);
		prev_version_file_handle = DBPORT_FILE_HANDLE_ILLEGAL;
	}

	if(is_delete_file == XTRUE){		
		DBPORT_FileDelete(pTempName, XDB_DEVICE_ROLLBACK);
		XDEBUG_LOW_REPORT_1(0u, "Deleting the rollback file %s", pTempName);
		*pnVersionID = XDB_UNSUPPORTED_VERSION;	/*Reset the previous version file found so that it is not opened for synchronization*/
	}

	XUTIL_SetInCriticalState(is_critical_state);
}

#endif

 XSTATUS ROLL_CreateFiles(TBL* tbl, XBOOL *is_found, XBOOL *is_old_format)
{	
	XDEBUG_DEFINE_FUNC(ROLL_CreateFiles)

	XSTATUS status = XSTATUS_OK;
#ifdef XDB_PREVIOUS_ENGINE_VERSION_SUPPORT
	XUSHORT nPrevVersion = XDB_UNSUPPORTED_VERSION, nPrevVersionBackup = XDB_UNSUPPORTED_VERSION;
	XSTATUS previous_version_status = X_OK;
	char pPrevVersionFileName[TBL_MAX_NAME];
#endif

#ifdef XDB_PREVIOUS_ENGINE_VERSION_SUPPORT	
	status = RollFindPrevVersionFile(tbl, &nPrevVersion, XFALSE);
	XERR_OK_GO (status);
	status = RollFindPrevVersionFile(tbl, &nPrevVersionBackup, XTRUE);
	XERR_OK_GO (status);
	
#ifdef XDB_PREVIOUS_ENGINE_VERSION_SUPPORT
        if((XDB_UNSUPPORTED_VERSION != nPrevVersion) && (XDB_PREVIOUS_ENGINE_VERSION != nPrevVersion)){
            XDEBUG_LOW_REPORT_2(0u,"Previous version in the Box = %d not same as the config version =%d",nPrevVersion,XDB_PREVIOUS_ENGINE_VERSION);
           XDEBUG_ASSERT(nPrevVersion == XDB_PREVIOUS_ENGINE_VERSION);
        }
        else{
            XDEBUG_LOW_REPORT_2(0u,"Previous version in the Box = %d , the config version =%d",nPrevVersion,XDB_PREVIOUS_ENGINE_VERSION);
        }
#endif

    if(nPrevVersion != XDB_UNSUPPORTED_VERSION)
	{
		RollCheckFiles(tbl, &nPrevVersion);
	}
#endif	

	/* see if the file already exists */
	*is_found = I2XBOOL(TblOpenFiles (tbl, tbl->init) == XSTATUS_OK);
#ifdef XDB_PREVIOUS_ENGINE_VERSION_SUPPORT	
	if(*is_found == XFALSE)
	{
		status = SynchOldFiles(tbl->init, &nPrevVersion, nPrevVersionBackup);
		XERR_OK_GO (status);
	}
	status = TBL_CheckTimeout();
	XERR_OK_GO (status);
#endif

*is_old_format = XFALSE;

#ifdef XDB_PREVIOUS_ENGINE_VERSION_SUPPORT

	XDEBUG_LOW_REPORT_1(0u, "Previous version %d rollback support is required", XDB_PREVIOUS_ENGINE_VERSION);

	TBL_GetFileName(tbl->init->filename, nPrevVersion, pPrevVersionFileName);

	XDEBUG_LOW_REPORT_1(0u, "Try to open previous version file %s", pPrevVersionFileName);

	tbl->prev_version_file_handle = DBPORT_FILE_HANDLE_ILLEGAL;
	previous_version_status = DBPORT_FileOpen(pPrevVersionFileName, &(tbl->prev_version_file_handle), 
		XFALSE, XDB_DEVICE_ROLLBACK);
	XDEBUG_LOW_REPORT_1(0u, "status is %d", status);
	
	if((previous_version_status == X_OK) && (*is_found == XFALSE))
	{
		status = TBL_CreateNewVersionFiles(tbl, nPrevVersion);

		if(status == X_OK)
		{
			*is_old_format = XTRUE;
			*is_found = XTRUE;
		}
	}
	else if((previous_version_status != X_OK) && (*is_found == XTRUE))
	{
		previous_version_status = TBL_CreatePreviousVersionFile(tbl);
		if(previous_version_status == X_OK)
		{
			previous_version_status = TBL_CopyDataFromNewVersion(tbl);
			XDEBUG_ASSERT(previous_version_status == X_OK);
			/* We do not want to fail a table initialization in release version 
			due to roll back support file creation failure*/
		}
	}
#endif

	XERR_OK_GO (status);
	status = TBL_CheckTimeout();
	XERR_OK_GO (status);

	/* if the file doesn't exist yet, create it and return a warning !!! */
	if (!(*is_found)) {

		XDEBUG_LOW_REPORT_1(0u, "Try to create tables, status = %d", status);

	    MIL_LOG_1(status, DATABASE_CREATE_BEGIN__DATABASE_s, (char *)tbl->init->filename);

		status = TblCreate( tbl, tbl->init);

		XDEBUG_LOW_REPORT_1(0u, "creation finished, status = %d", status);

	    MIL_LOG_1(status, DATABASE_CREATE_FINISH__DATABASE_s, (char *)tbl->init->filename);
#ifdef XDB_PREVIOUS_ENGINE_VERSION_SUPPORT
		if(previous_version_status != X_OK)
		{
			previous_version_status = TBL_CreatePreviousVersionFile(tbl);
			XDEBUG_LOW_REPORT_1(0u, "creation for prev file finished, status = %d", status);
		}

		if(previous_version_status != X_OK)
		{
			tbl->prev_version_file_handle = DBPORT_FILE_HANDLE_ILLEGAL;
		}
#endif
	}

	XDEBUG_EXIT_POINT
	if (status == XDB_ERR_INIT_TIMEOUT) {
		if (tbl->file_handle != DBPORT_FILE_HANDLE_ILLEGAL) {
			DBPORT_FileClose (tbl->file_handle, XDB_DEVICE_PRIMARY);
			tbl->file_handle = DBPORT_FILE_HANDLE_ILLEGAL;
		}
		if (tbl->backup_file_handle != DBPORT_FILE_HANDLE_ILLEGAL) {
			DBPORT_FileClose (tbl->backup_file_handle, XDB_DEVICE_BACKUP);
			tbl->backup_file_handle = DBPORT_FILE_HANDLE_ILLEGAL;
		}
#ifdef XDB_PREVIOUS_ENGINE_VERSION_SUPPORT
		if (tbl->prev_version_file_handle != DBPORT_FILE_HANDLE_ILLEGAL)
		{
			DBPORT_FileClose (tbl->prev_version_file_handle, XDB_DEVICE_ROLLBACK);
			tbl->prev_version_file_handle = DBPORT_FILE_HANDLE_ILLEGAL;
		}
#endif
	}
	return status;
}

#ifdef XDB_PREVIOUS_ENGINE_VERSION_SUPPORT

static XSTATUS SynchOldFiles(TBL_INIT* init, XUSHORT *nPrevVersion, XUSHORT nPrevVersionBackup)
{
	XDEBUG_DEFINE_FUNC(SynchOldFiles)

	XSTATUS stat = X_OK;
	char	pXdbBackupFileName[TBL_MAX_NAME];
	char	pXdbFileName[TBL_MAX_NAME];
	TBL synch_tbl;
	XBOOL isExist = XFALSE;

	TBL_GetBackupFileName(init->filename, nPrevVersionBackup, pXdbBackupFileName);
	TBL_GetFileName(init->filename, *nPrevVersion, pXdbFileName);
	if((nPrevVersionBackup >= 3) || ((*nPrevVersion) >= 3))
	{
		if((*nPrevVersion) > nPrevVersionBackup)
		{
			isExist = XFALSE;
			DBPORT_FileIsExist(pXdbBackupFileName, XDB_DEVICE_BACKUP, &isExist);
			if(isExist)
			{
				stat = DBPORT_FileDelete(pXdbBackupFileName, XDB_DEVICE_BACKUP);
				XERR_OK_GO(stat);
			}
			TBL_GetBackupFileName(init->filename, *nPrevVersion, pXdbBackupFileName);
			stat = DBPORT_FileCopy(pXdbFileName, pXdbBackupFileName, XDB_DEVICE_ROLLBACK, XDB_DEVICE_BACKUP);
			XERR_OK_GO(stat);
		}
		else if((*nPrevVersion) < nPrevVersionBackup)
		{
			isExist = XFALSE;
			DBPORT_FileIsExist(pXdbFileName, XDB_DEVICE_ROLLBACK, &isExist);
			if(isExist)
			{
				stat = DBPORT_FileDelete(pXdbFileName, XDB_DEVICE_ROLLBACK);
				XERR_OK_GO(stat);
			}
			TBL_GetFileName(init->filename, nPrevVersionBackup, pXdbFileName);
			stat = DBPORT_FileCopy(pXdbBackupFileName, pXdbFileName, XDB_DEVICE_BACKUP, XDB_DEVICE_ROLLBACK);
			XERR_OK_GO(stat);
			*nPrevVersion = nPrevVersionBackup;
		}
		stat = DBPORT_FileOpen(pXdbFileName, &(synch_tbl.file_handle), XFALSE, XDB_DEVICE_ROLLBACK);
		XERR_OK_GO(stat);
		stat = DBPORT_FileOpen(pXdbBackupFileName, &(synch_tbl.backup_file_handle), XFALSE, XDB_DEVICE_BACKUP);
		XERR_OK_GO(stat);
		synch_tbl.init = init;
		stat = TblSynchCopies(&synch_tbl, *nPrevVersion);
		XERR_OK_GO(stat);
		stat = DBPORT_FileClose(synch_tbl.backup_file_handle, XDB_DEVICE_BACKUP);
		XERR_OK_GO(stat);
		stat = DBPORT_FileClose(synch_tbl.file_handle, XDB_DEVICE_ROLLBACK);
		XERR_OK_GO(stat);
	}

	XDEBUG_EXIT_POINT
	return stat;
}

static XSTATUS TBL_CreateNewVersionFiles(TBL *tbl, XUSHORT nVersionID)
{
	XDEBUG_DEFINE_FUNC(TBL_CreateNewVersionFiles)

	XSTATUS status = XSTATUS_OK;
	XSTATUS backup_status = XSTATUS_OK;  /* status of backup file */
	char pPrevVersionFileName[TBL_MAX_NAME];
	char pXdbFileName[TBL_MAX_NAME];
	char pBackupFileName[TBL_MAX_NAME];  /* name of backup file */
	XBOOL				isExist = XFALSE;

	XDEBUG_LOW_REPORT_0(0u, "started");

	TBL_GetFileName(tbl->init->filename, nVersionID, pPrevVersionFileName);

	TBL_GetFileName(tbl->init->filename, TBL_ENGINE_VERSION, pXdbFileName);

	XDEBUG_LOW_REPORT_2(0u, "Copy file %s to file %s", pPrevVersionFileName, pXdbFileName);

	status = DBPORT_FileCopy (pPrevVersionFileName, pXdbFileName, XDB_DEVICE_ROLLBACK, XDB_DEVICE_PRIMARY);

	XDEBUG_LOW_REPORT_1(0u, "status = %d", status);

	XERR_OK_GO(status);

	status = DBPORT_FileOpen(pXdbFileName, &(tbl->file_handle), XFALSE, XDB_DEVICE_PRIMARY);

	XDEBUG_LOW_REPORT_2(0u, "File %s opened with status %d", pXdbFileName, status);

	XERR_OK_GO(status);
	if((TblIsUseBackup == XTRUE) && (tbl->init -> is_use_backup == XTRUE))
	{
		TBL_GetBackupFileName(tbl->init->filename, TBL_ENGINE_VERSION, pBackupFileName);
		backup_status = DBPORT_FileCopy (pPrevVersionFileName, pBackupFileName, XDB_DEVICE_ROLLBACK, XDB_DEVICE_BACKUP);
		XERR_OK_GO(backup_status);
		backup_status = DBPORT_FileOpen(pBackupFileName, &(tbl->backup_file_handle), XFALSE, XDB_DEVICE_BACKUP);
		XERR_OK_GO(backup_status);

		XDEBUG_LOW_REPORT_1(0u, "Backup copy created, status = %d", status);
	}
	XDEBUG_EXIT_POINT
	/* cleanup open files and variables */
	if (status != XSTATUS_OK) {
		if (tbl->file_handle != DBPORT_FILE_HANDLE_ILLEGAL) {
			DBPORT_FileClose (tbl->file_handle, XDB_DEVICE_PRIMARY);
			tbl->file_handle = DBPORT_FILE_HANDLE_ILLEGAL;
		}
		if (tbl->backup_file_handle != DBPORT_FILE_HANDLE_ILLEGAL) {
			DBPORT_FileClose (tbl->backup_file_handle, XDB_DEVICE_BACKUP);
			tbl->backup_file_handle = DBPORT_FILE_HANDLE_ILLEGAL;
		}
			/* we have to delete here created with errors files to allow 
			creation of empty files later */

			TBL_GetFileName(tbl->init->filename, TBL_ENGINE_VERSION, pXdbFileName);
			DBPORT_FileIsExist(pXdbFileName, XDB_DEVICE_PRIMARY, &isExist);
			if(isExist)
			{
				DBPORT_FileDelete(pXdbFileName, XDB_DEVICE_PRIMARY);
			}

			isExist = XFALSE;
			TBL_GetBackupFileName(tbl->init->filename, TBL_ENGINE_VERSION, pBackupFileName);
			DBPORT_FileIsExist(pBackupFileName, XDB_DEVICE_BACKUP, &isExist);
			if(isExist)
			{
				DBPORT_FileDelete(pBackupFileName, XDB_DEVICE_BACKUP);
			}
	}
	if (backup_status != XSTATUS_OK) {
		tbl->backup_file_handle = DBPORT_FILE_HANDLE_ILLEGAL;
	}

	XDEBUG_LOW_REPORT_1(0u, "finished with status %d", status);

	return (status);
}



XSTATUS ROLL_SyncRollbackRec(TBL* tbl, XUSHORT recnum, XCHAR *rec_data)
{
	XDEBUG_DEFINE_FUNC(ROLL_SyncRollbackRec)
	
	XSTATUS	stat = X_OK;
	XULONG	offset;	
	offset = OLD_ENG_PRIMARY(tbl, recnum);
	if(XDB_PREVIOUS_ENGINE_VERSION == 3)
	{
		XULONG checksum = TblCalcChecksum (TBL_MEM_ALIGN (rec_data), tbl->old_primary_len);
		memcpy(	TBL_MEM_ALIGN (rec_data) + tbl->old_primary_len, &checksum, TBL_CHECKSUM_SIZE);
	}
	stat = SeekWriteAtomic(tbl->prev_version_file_handle, offset, TBL_MEM_ALIGN(rec_data),
		PrmDiskSize(tbl->old_primary_len), XDB_DEVICE_ROLLBACK);
	XDB_ERR_GO(stat != X_OK, stat, XDB_ERR_RECOVERY_FAILED_DISK_ERROR);
	offset+= PrmDiskSize(tbl->old_primary_len);
	if(XDB_PREVIOUS_ENGINE_VERSION == 3)
	{
		XULONG checksum = TblCalcChecksum (TBL_MEM_ALIGN (rec_data) + tbl->disk_primary_len,
			tbl->old_secondary_len);
		memcpy(	TBL_MEM_ALIGN (rec_data) + tbl->disk_primary_len + tbl->old_secondary_len,
			&checksum, TBL_CHECKSUM_SIZE);
	}
	stat = SeekWriteAtomic(tbl->prev_version_file_handle, offset, 
		TBL_MEM_ALIGN (rec_data) + tbl->disk_primary_len, 
		SecDiskSize(tbl->old_secondary_len), XDB_DEVICE_ROLLBACK);
	XERR_OK_GO(stat);
	
	XDEBUG_EXIT_POINT
		
	return stat;
}

/*---------------------------------------------------------------------------*/
/** @brief Synchronize original and backup records.
    @param[in] tbl  Data of table that needs to be synched.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS ROLL_SynchRollbackRecords(TBL *tbl)
{
	XDEBUG_DEFINE_FUNC(ROLL_SynchRollbackRecords)

	XSTATUS		status = XSTATUS_OK;
	XCHAR		*rec_data = XNULL;    /* buffer for original record data */
	XCHAR		*rec_data_rollback = XNULL;   /* buffer for backup record data */
	XULONG		rec_data_len = 0; /* Length allocated to rec_data */
	XULONG 		i = 0;
	XULONG		checksum = 0;
	TBL_HEADER	header;


	TBL_ReadHeader(tbl->file_handle, &header, XDB_DEVICE_PRIMARY);
	rec_data_len = TblMemDiskSize((XULONG)tbl->disk_primary_len + tbl->disk_secondary_len) + 
		TblFileMemAlignMask + TblFileSectorSize;
	/* allocate buffers */
	
	/* important - DO NOT allocate memory until the next DBPORT_Free*/
	rec_data = DBPORT_Calloc ((size_t)rec_data_len, 1);
	rec_data_rollback = DBPORT_Calloc ((size_t)rec_data_len, 1);
	if ((rec_data == XNULL) || (rec_data_rollback == XNULL)) {
		XDEBUG_ASSERT_ZERO ("Failed to allocate buffers");
		XERR_RAISE (status, XDB_ERR_MALLOC_FAILED);
	}

	/* loop over records */
	for (i=0; i<header.max_records; i++) {
		/* set progress counter */
		status = _XDB_SetSynchProgress (XTRUE, (XUSHORT)i);
		XERR_OK_GO(status);
		memset (rec_data, 0, (size_t)rec_data_len);
		memset (rec_data_rollback, 0, (size_t)rec_data_len);
		/* read record data from original file */
		status = SeekReadAtomic(tbl->file_handle, TBL_DISK_PRIMARY(tbl,i), TBL_MEM_ALIGN(rec_data),
			(XULONG)tbl->disk_primary_len + tbl->disk_secondary_len, XDB_DEVICE_PRIMARY);
		if (status == XSTATUS_OK) {
     XBOOL is_rec_alloc = BitIsSet((XUCHAR*)TBL_MEM_ALIGN(rec_data), 
				(XULONG)tbl->nullmap_prop->offset + tbl->rec_alloc_bit);


			XULONG offset = OLD_ENG_PRIMARY(tbl, i);
			if(is_rec_alloc == XTRUE){
				if(XDB_PREVIOUS_ENGINE_VERSION >= 3)
				{
					checksum = TblCalcChecksum (TBL_MEM_ALIGN (rec_data), tbl->old_primary_len);
					memcpy(	TBL_MEM_ALIGN (rec_data) + tbl->old_primary_len, &checksum, TBL_CHECKSUM_SIZE);
				}
				status = SeekWriteAtomic(tbl->prev_version_file_handle, offset, TBL_MEM_ALIGN(rec_data),
					PrmDiskSize(tbl->old_primary_len), XDB_DEVICE_ROLLBACK);
				XDB_ERR_GO(status != X_OK, status, XDB_ERR_RECOVERY_FAILED_DISK_ERROR);offset+=DiskSize(tbl->old_primary_len);
				if(XDB_PREVIOUS_ENGINE_VERSION >= 3)
				{
					checksum = TblCalcChecksum (TBL_MEM_ALIGN (rec_data) + tbl->disk_primary_len,
						tbl->old_secondary_len);
					memcpy(	TBL_MEM_ALIGN (rec_data) + tbl->disk_primary_len + tbl->old_secondary_len,
						&checksum, TBL_CHECKSUM_SIZE);
				}
				status = SeekWriteAtomic(tbl->prev_version_file_handle, offset, 
					TBL_MEM_ALIGN (rec_data) + tbl->disk_primary_len, SecDiskSize(tbl->old_secondary_len),
					XDB_DEVICE_ROLLBACK);
				XERR_OK_GO(status);
			}
			else{	
				XUSHORT len = PropTotalSize(tbl->nullmap_prop->prop);			
				status = SeekWriteAtomic(tbl->prev_version_file_handle,	offset + tbl->nullmap_prop->offset,
					TBL_MEM_ALIGN(rec_data) + tbl->nullmap_prop->offset, len, XDB_DEVICE_ROLLBACK);
			}
		}
	}
	status = DBPORT_FileFlush(tbl->prev_version_file_handle, XDB_DEVICE_ROLLBACK);
	XERR_OK_GO(status);
	if(rec_data_rollback != XNULL){
		DBPORT_Free(rec_data_rollback);
	}
	if(rec_data != XNULL){
		DBPORT_Free(rec_data);
	}

	XDEBUG_EXIT_POINT
	return (status);
}
#endif

