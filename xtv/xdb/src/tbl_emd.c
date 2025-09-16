
/*****************************************************************************\
Copyright (c) NDS Limited 2005

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
/*****************************************************************************\
  \Implementation Details:

	NOTES:

	1) Idea re: some sort of feature to prevent any client from locking the TBL too long.
	2) Add a module test function that completely excercises this module
	3) Tbl filename should just be changed to "name"
	4) Deal with the XINFO_FLAGS issue

	CHECKSUM is done only for disk data - it is set when writing to disk and verified when
	reading to disk. Currently checksum is not done on memory.

	Tbl records are written on file sector boundaries. This takes advantage
	of the fact that a sector write cannot half succeed, speeds up performance
 	and handles bad sectors better.

	Some of the typedef fields could use renaming.

	Record locking adds quite a bit of complexity. Suggest leaving this for a future
	version.

	Various "special" properties can be added incrementally.

	Perhaps TBL_GetSet should also compute the record offset and GetSet should use it.
	That way a record offset for a "record build buffer" could be passed in order to
	put together a record outside the main database memory.

	There seems to be some code duplication between CacheUse and CacheFetch
	regarding making a new MRU entry. Centralize it. - TBD -

	Record Allocation, Free etc. needs thinking. Suggest linear search now and optimize later
	if needed.

	At TBL_Open, any record without fields set will be considered free.

	The database should run in it's own thread. Probably an NDS thread. Consider also
	that whatever layer is expose to o-code needs to have short paramater lists, no array
	pointers, endian conscious?, etc.

	If SetGet() was divided into 2 parts. One that finds the data pointer in RAM and one
	that memcpy to/from it, we could do some small optimizations for direct internal
	manipulations (e.g. nullmap)

	Make a client_info structure to include the callback, userdata, and any other future
	client specific params.

	Perhaps the best solution is to make GetSetProp into GetSetPropS and require that
	linked-properties be written and read atomically. Alternately, that linked-properties
	must be defined as single prop.

	AllocRec can be optimized with a free list.

	TO DO LIST

	version number
	support for update/callback only after commiting full record changes

	Notifyclient would run faster for less clients if the list was squeezed whenever
	a client was removed. NotifyClients and compares are being invoked way too often.

	NOTE: this module does not support endian portability (e.g. it assumes the TBL is
	written and read on CPUs with the same endian.

	Could support an option whereby a write that writes the same values as already there will
	not set the dirty flag.

	!!! Using XUSHORT internally could be a good idea but the APIs should probably use
	XULONG or TBL_INT to be compatable with other APIs.

	TO DO

	Add last 2 bytes of prog id to ProgHandle to guarantee validity
	Cache validity check somewhere so it only happens if current handle changes.
		-- Hmm... not good enough for comparison callbacks - need another solution

	Investigate if a semaphore is being acquire on every getProp and why?
	Was this for cache protection?

	!!! Possible unprotected cache access via RecordWrite. Will flushThread

\*****************************************************************************/


/******************************************************************************\
  \Include files
\******************************************************************************/
/* system include files */
#include <ctype.h>

/* project include files */
#include "xdebug_ng.h"
#include "xdb_common.h"
#include "xinit_int.h"
#include "xtvfsapi.h"
#include "xutils.h"
#include "xstring.h"

#ifdef XTVSER_FEATURE_EMD_SUPPORT
#include "system_common.h"
#include "type.h"
#include "dp_api.h"
#include "apitype.h"
#include "dp_db_planner.h"
#include "dp_xtvutil.h"
#include "xsignup.h"
#include "dp_query.h"

#include "sqlite3.h"
#include "pvr_db.h"
#include "dp_db_util.h"
#endif
/******************************************************************************\
  \Definitions
\******************************************************************************/

//////////////////////////////////////////////////////////////////////////////
//
// compilation define options
//

/* flush callback is triggered when this percentage of cache records remain undirty */

XDEBUG_DEFINE_FILE(__FILE__, XDB)
#define TBL_CFG_WATERMARK_PRECENTAGE	0

#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
#define TBL_MAX_RECORD_LEN 3600	/* maximum length of primary + secondary data */
#elif defined XTVSER_CONFIG_PROJECT_MOR
#define TBL_MAX_RECORD_LEN 23552 /* maximum length of primary + secondary data */
/* this is increased to 8200 from the previous 6144 for the 4KByte property. The exact value of
	record length in TC schema now is pri: 501 + sec: 7593. CQ479610. */
#else
#define TBL_MAX_RECORD_LEN 3000 /* maximum length of primary + secondary data */
#endif

#define TBL_MAX_FEATURE_ID 20   /* maximal id allowed */
#define TBL_MAX_DIFF_ALLOWED_BETWEEN_PROP_IDS 0x100
								/* maximal difference allowed between two prop ids of the same feature */



/*CQ483379*/

#ifdef XTVSER_FEATURE_XDB_FAST_BOOT

#define PRIM_READ_CHUNCK_LENGTH (512*1024)
#define PRIM_READ_MAX_BURST_LEN 	(PRIM_READ_CHUNCK_LENGTH + ((tbl->disk_primary_len + tbl->disk_secondary_len) - (PRIM_READ_CHUNCK_LENGTH % (tbl->disk_primary_len + tbl->disk_secondary_len))))

#define TBL_SYNC_CHUNCK_LENGTH (256*1024)
#define TBL_SYNC_READ_MAX_BURST_LEN 	(TBL_SYNC_CHUNCK_LENGTH + ((tbl->disk_primary_len +  tbl->disk_secondary_len) - (TBL_SYNC_CHUNCK_LENGTH % (tbl->disk_primary_len +  tbl->disk_secondary_len))))


#else /*XTVSER_FEATURE_XDB_FAST_BOOT*/

#define PRIM_READ_MAX_BURST_LEN (tbl->disk_primary_len +  (XULONG)tbl->disk_secondary_len)
#define TBL_SYNC_READ_MAX_BURST_LEN (tbl->disk_primary_len +  (XULONG)tbl->disk_secondary_len)

#endif /*XTVSER_CONFIG_INIT_SPEEDUP*/



#define REC_ALLOC_BIT(tbl) (tbl->rec_alloc_bit)

/* Bit access macros for up to 32 bits */

#define TBL_SET_BIT(n,i)	(*(n)) |= (1 << i);
#define TBL_CLR_BIT(n,i)	(*(n)) &= ~(1 << i);
#define TBL_IS_SET_BIT(n,i)	((*(n)) & (1 << i))
#define TBL_EOL	0xffff	/* constant used to delimit the end of a list */


#define MAX_PROGID_TRANSCODE (0x0FFFFFFF|(((XULONG)XDB_TRANSCODE)<<28))

// Computes the disk offset of a record's secondary data
#define TBL_DISK_SECONDARY(tbl,recnum)								\
		( TBL_DISK_PRIMARY(tbl,recnum)  							\
		  + tbl->disk_primary_len )

// Compute the RAM offset of a record's primary data

#define ENG2_RAM(tbl,recnum)									\
		(tbl->primary_data + recnum * (tbl->primary_len))


#define XDB_ERR_GO(expression, stat, val) if(expression) {stat = val; goto __XDEBUG_EXIT_LABEL;}
/* --------------------------------------------------- */

/* Memory alignment mask to be used for buffers to read/write from disk. */
XULONG TblFileMemAlignMask = 0;
/* Sector size to be used for read/write from disk. */
XULONG TblFileSectorSize = 0;

extern XDB_DEVICE xdb_dev[XDB_DEVICE_LAST];

/* Some run-time information we want to associate with each database */

#define XDB_ROLLBACK_SUPPORT_MASK (0x3FFF)

#ifndef min
	#define min(a,b)	((a)>(b)?(b):(a))
#endif

#if (XDEBUG_CONFIG_COMPILE_LEVEL > 0)	/* if some debug code needs to be generated */
	#define TBL_DEBUG_CHECK_SCHEMA_NUMBER(tbl,init) TBL_DebugCheckSchemaNumber(tbl,init)
#else
	#define TBL_DEBUG_CHECK_SCHEMA_NUMBER(tbl,init)
#endif  /* (XDEBUG_CONFIG_COMPILE_LEVEL > 0) */
/******************************************************************************\
  \Constants
\******************************************************************************/


/******************************************************************************\
  \Variables
\******************************************************************************/

/* time for timeout value in ticks */
static XULONG TblTimeoutTicks = XINIT_UNLIMITED_TIMEOUT;
/* number of ticks elapsed since timeout was set */
static XULONG TblElapsedTicks = 0;
/* last tick count retrieved */
static XULONG TblLastTickCount = 0;

/* Collects the program id requiring commit updates */

#ifdef XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE
static XULONG UpdatePrgIdList[XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE];
#else /* XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE */
static XULONG UpdatePrgIdList[1000];
#endif /* XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE */

 /* size of UpdateListSize */
static XULONG  UpdateListSize =0;

/******************************************************************************\
  \Functions prototypes
\******************************************************************************/

static void		FixHeader(XBOOL is_reverse,	TBL_HEADER	*pHeader);
static XUSHORT	PropLen (XDB_PROP *prop);
static XUSHORT	PropTypeSize (XDB_PROP *prop);
static void		BitClear(XUCHAR *map, XULONG idx);
static XSTATUS	RecordWrite(TBL *tbl, XUSHORT recnum, XBOOL	is_backup_awake, XBOOL	is_rollback_awake);
static XSTATUS	NotifyClients(TBL *tbl, XUSHORT recnum);
static XSTATUS	PropBit(TBL *tbl, XUSHORT recnum, XULONG prop_num, XBOOL *alloc, XBOOL set, XBOOL clear);

static XSTATUS	CheckAndSetIfCompatible(XDB_DEFAULT_VALUE *pDefaultValue, TBL *tbl, XULONG prop_id);

static XSTATUS	TBL_DeletePreviousEnginesObsoleteFiles(TBL *tbl);
static XSTATUS	DeleteFileFromAllDevices( char* fn);

static XSTATUS	TblSynchHeader(TBL *tbl,	TBL_HEADER *pHeader, XUSHORT nVersionID);
static XSTATUS	TblSynchProps(TBL *tbl, TBL_HEADER header, XUSHORT nVersionID);
static XSTATUS	TblSynchRecords(TBL *tbl, TBL_HEADER header);
static XSTATUS TblValidaterecord(	TBL *tbl,	XCHAR	*rec_data, XCHAR	*rec_data_backup, XULONG 	chunk_rec_idx,XULONG 	file_rec_index,XBOOL	is_orig_ok,XBOOL	is_backup_ok);
static XSTATUS	TblCreateBackup(TBL *tbl, XUSHORT nVersionID);
static XSTATUS	TblCopyFromBackup(TBL *tbl, XUSHORT nVersionID);

static XSTATUS	TblStartTimeout(void);
static XSTATUS	TblUpdateTimeout(void);
static XSTATUS	TBL_GetMainName(const char *pFileName,char *pMainName);
static XSTATUS	TBL_CreateOriginalName(const char *pFileName, char *pXdbFileName);
static XSTATUS	TblInitPropPrivs(TBL* tbl);
static XSTATUS CacheFlushCallback(void);
static XSTATUS CacheSwapoutCallback(CACHE	*cache, TBL	*tbl, CACHE_HANDLE handle);
static XSTATUS	TblSetPowerNeeds(XBOOL is_prim_pow_state_on, XBOOL is_backup_pow_state_on,
								 XBOOL is_rollback_pow_state_on, XBOOL is_power_needed);
static XSTATUS CACHE_GetTertiaryCahe(TBL *tbl, XUSHORT recnum, XBOOL is_null);
static XSTATUS CACHE_TertiaryAdd(TBL *tbl,XUSHORT recnum,XBOOL is_null);
static XSTATUS CACHE_TertiarySwap(TBL *tbl);

#ifdef XTVSER_FEATURE_GPM
static XSTATUS CacheSwapoutSpinDownCallback(CACHE	*cache, TBL	*tbl, CACHE_HANDLE handle);
static XSTATUS CacheSwapoutTertiarySpinDown(TBL *tbl);
#endif

#if (XDEBUG_CONFIG_COMPILE_LEVEL > 0)	/* if some debug code needs to be generated */
static void TBL_DebugCheckSchemaNumber(_in_ TBL *tbl,_in_ TBL_INIT *init);
#endif /* (XDEBUG_CONFIG_COMPILE_LEVEL > 0)	*/


static XSTATUS TBL_SetDatabaseIdField(TBL* tbl);
static XSTATUS TBL_Flush_UpdateDP( TBL	*tbl, int i);
static XSTATUS Tbl_CommitUpdateToDP(_in_ XULONG program_id);
static XSTATUS Tbl_CommitUpdateToTransDP(_in_ XULONG program_id);
static XSTATUS Tbl_CommitUpdateToSignupDB(_in_ XULONG program_id);
static XSTATUS UpdateDPOnFlushCompletion(TBL* tbl);
static XSTATUS AddProgramIdToUpdateList(XULONG program_id);

/******************************************************************************\
  \Functions bodies
\******************************************************************************/

// Functions to manipulate bitsmasks of any size

XBOOL BitIsSet(XUCHAR *map, XULONG idx)
{
	return (XBOOL)(TBL_IS_SET_BIT(map + idx/8, idx % 8)>0);
}

void BitSet(XUCHAR *map, XULONG idx)
{
	TBL_SET_BIT(map + idx/8, idx % 8);
}

static void BitClear(XUCHAR *map, XULONG idx)
{
	TBL_CLR_BIT(map + idx/8, idx % 8);
}

/*---------------------------------------------------------------------------*/
/** @brief Calculate checksum over given data.
    @param[in] pData  Data to be calculated.
    @param[in] data_size  Size of data.
    @return calculated checksum.
*/
XULONG TblCalcChecksum(const void *pData, XULONG data_size)
{
	XDEBUG_DEFINE_FUNC(TblCalcChecksum)

	XULONG checksum = 0; /* calculated checksum */
	XULONG i = 0;
	const XUCHAR *pChar_data = XNULL;

	pChar_data = pData;

	for (i=0; i<data_size; i++) {
		checksum += pChar_data[i];
	}

	/* if array is all zeros then don't add data_size */
	if (checksum != 0) {
		checksum += data_size;
	}

	return checksum;
}


// Return the size (in bytes) of the base type of a given property

static XUSHORT PropTypeSize (XDB_PROP *prop)
{
	XDEBUG_DEFINE_FUNC(PropTypeSize)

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

// Return the number of elements for a given property

static XUSHORT PropLen (XDB_PROP *prop)
{
	return (prop->maxlen);
}

// Return the total size (in bytes) for a given property

XUSHORT PropTotalSize (XDB_PROP *prop)
{
	return (PropTypeSize(prop) * prop->maxlen);
}

// Swaps the endian order of a short if needed

void FixShort(
	XBOOL is_reverse,
	XUSHORT		*s
)
{
	XDEBUG_DEFINE_FUNC(FixShort)

	XUCHAR ch;
	XUCHAR *c = (XUCHAR *)s;

	XDEBUG_ASSERT(s);

	if (is_reverse) {
		ch = *c;
		*c = *(c+1);
		*(c+1) = ch;
	}
}

// Swaps the endian order of a long if needed

void FixLong(
	XBOOL is_reverse,
	XULONG		*l
)
{
	XDEBUG_DEFINE_FUNC(FixLong)

	XUCHAR ch;
	XUCHAR *c = (XUCHAR *)l;

	XDEBUG_ASSERT(l);

	if (is_reverse) {
		ch = *c;
		*c = *(c+3);
		*(c+3) = ch;
		ch = *(c+1);
		*(c+1) = *(c+2);
		*(c+2) = ch;
	}
}

/*---------------------------------------------------------------------------*/
/** @brief Fix endian of header.
    @param[in] is_reverse  Whether header endian is reverse of CPU endian.
    @param[in,out] pHeader  Header to be fixed.
    @return void.
*/
static void FixHeader(
	XBOOL is_reverse,
	TBL_HEADER	*pHeader
)
{
	FixShort(is_reverse, &(pHeader->schema));
	FixShort(is_reverse, &(pHeader->engine_version));
	FixLong(is_reverse, &(pHeader->prop_offset));
	FixLong(is_reverse, &(pHeader->base_offset));
	FixLong(is_reverse, &(pHeader->max_records));
	FixLong(is_reverse, &(pHeader->num_props));
	FixShort(is_reverse, &(pHeader->disk_primary_len));
	FixShort(is_reverse, &(pHeader->disk_secondary_len));
	FixLong(is_reverse, &(pHeader->header_checksum));
	FixLong(is_reverse, &(pHeader->props_checksum));
	return;
}

// Write to disk. Don't allow anyone to interrupt.

int SeekWriteAtomic
(
	DBPORT_FILE_HANDLE	file_handle,
	XULONG				offset,
	void    			*data,
	XULONG				len,
	XDB_DEVICE_TYPE		device_type
)
{
	int 	retval;

	DBUTIL_GetSem(DBUTIL_DISKSEM);


	retval = DBPORT_FileSeek(file_handle, offset, device_type);

	if (!retval)
		retval = DBPORT_FileWrite(file_handle, data, len, device_type);


	DBUTIL_ReleaseSem(DBUTIL_DISKSEM);

	return (retval);
}

// Read from disk. Don't allow anyone to interrupt.

int SeekReadAtomic
(
	DBPORT_FILE_HANDLE	file_handle,
	XULONG				offset,
	void    			*data,
	XULONG				len,
	XDB_DEVICE_TYPE		device_type
)
{
	int 	retval;

	DBUTIL_GetSem(DBUTIL_DISKSEM);

	retval = DBPORT_FileSeek(file_handle, offset, device_type);

	if (!retval)
		retval = DBPORT_FileRead(file_handle, data, len, device_type);

	DBUTIL_ReleaseSem(DBUTIL_DISKSEM);

	return (retval);
}






static XSTATUS ReadChunks(TBL *tbl, XULONG chunk_len, XUCHAR *my_pRead_write_buffer)
{
	XDEBUG_DEFINE_FUNC(ReadChunks)

	XSTATUS	stat = X_OK;
	XULONG	offset, recnum = 0, idx, records_read, disk_checksum;
	XCHAR	*data;
	XULONG	read_len;
	XULONG	max_records = tbl->init->max_records;
	XULONG	record_total_disk_len = tbl->disk_primary_len +  (XULONG)tbl->disk_secondary_len;
	XULONG	len = record_total_disk_len * max_records;
	int		retval;

	while (recnum < max_records)
	{
		/* read data from disk */
		offset = TBL_DISK_PRIMARY(tbl, recnum);
		read_len = min(len - record_total_disk_len * recnum, chunk_len);

		retval = SeekReadAtomic(tbl->file_handle, offset, TBL_MEM_ALIGN(my_pRead_write_buffer), read_len, XDB_DEVICE_PRIMARY);
		records_read = read_len / record_total_disk_len;

		if(!retval)
		{

			for(idx = 0; idx < records_read; recnum++, idx++)
			{
				data = ENG2_RAM(tbl, recnum);

				memcpy (data, TBL_MEM_ALIGN(my_pRead_write_buffer) + idx * record_total_disk_len,
					tbl->primary_len);

				memcpy (&disk_checksum, TBL_MEM_ALIGN(my_pRead_write_buffer) + idx * record_total_disk_len + tbl->primary_len,
					TBL_CHECKSUM_SIZE);
				FixLong (tbl->reverse, &disk_checksum);
				XDEBUG_ASSERT (disk_checksum == TblCalcChecksum (data, tbl->primary_len));
			}
		}
		else if(record_total_disk_len < PRIM_READ_MAX_BURST_LEN)
		{
			/*we add this condition since if record_total_disk_len is equal to PRIM_READ_MAX_BURST_LEN - then
			we are already reading each record separately*/
			XDEBUG_ERROR_2(0u, "could not load records %d - %d trying to load one by one",
				recnum, recnum + records_read);
			for(idx = 0; idx < records_read; recnum++, idx++)
			{
				offset = TBL_DISK_PRIMARY(tbl, recnum);
				retval = SeekReadAtomic(tbl->file_handle, offset, TBL_MEM_ALIGN(my_pRead_write_buffer),
					record_total_disk_len, XDB_DEVICE_PRIMARY);
				data = ENG2_RAM(tbl, recnum);
				if(!retval){

					memcpy (data, TBL_MEM_ALIGN(my_pRead_write_buffer), tbl->primary_len);
					memcpy (&disk_checksum, TBL_MEM_ALIGN(my_pRead_write_buffer) + tbl->primary_len,
						TBL_CHECKSUM_SIZE);
					FixLong (tbl->reverse, &disk_checksum);
					XDEBUG_ASSERT (disk_checksum == TblCalcChecksum (data, tbl->primary_len));
				}
				else{
					XDEBUG_ERROR_1(0u, "could not load record %d. read failed", recnum);
					memset(data, 0, (size_t)record_total_disk_len);
				}
			}
		}
		else{
			XDEBUG_ERROR_1(0u, "could not load record %d. read failed", recnum);
			data = ENG2_RAM(tbl, recnum);
			memset(data, 0, (size_t)record_total_disk_len);
			recnum++;
		}
	}
	return stat;
}

// Read the primary data from disk to RAM for a specified record
static XSTATUS PrimaryRead(TBL *tbl)
{
	XDEBUG_DEFINE_FUNC(PrimaryRead)

	XUCHAR		*my_pRead_write_buffer = XNULL ;
	XULONG		max_records = tbl->init->max_records;
    XULONG		max_burst_read_len = PRIM_READ_MAX_BURST_LEN;
    XULONG		chunk_len = 0;
	XULONG		record_total_disk_len = tbl->disk_primary_len + (XULONG)tbl->disk_secondary_len;
	XULONG		len = record_total_disk_len * max_records;
	XSTATUS		status = X_OK;


	if( (len + TblFileMemAlignMask) < max_burst_read_len)
	{
		chunk_len = len;
	}
	else /*total length of table is greater that single burst length*/
	{
        /*check if single record length is greater that max burst*/
		if(record_total_disk_len > max_burst_read_len)
		{
			chunk_len = record_total_disk_len;
		}
		else
		{
			chunk_len = max_burst_read_len;
		}

	}
	my_pRead_write_buffer  = DBPORT_Calloc((size_t)chunk_len + (size_t)TblFileMemAlignMask, 1);

	status = ReadChunks(tbl, chunk_len, my_pRead_write_buffer);

	DBPORT_Free(my_pRead_write_buffer);

	return (status);
}
// Read the primary data from disk to RAM for all records

static XSTATUS PrimaryLoad
(
 	TBL				*tbl
)
{
	XSTATUS status = X_OK;

	status = PrimaryRead(tbl);
	return (status);
}



// Read secondary properties into the cache for a specified record.
// Return a handle for that data.

static XSTATUS CacheAdd
(
	TBL				*tbl,
	XUSHORT			recnum,
	CACHE_HANDLE	*handle,
	XBOOL			is_null
)
{
	XDEBUG_DEFINE_FUNC(CacheAdd)

	XSTATUS		status = X_OK;
	XULONG		offset;
	XCHAR		*data;
	XULONG 		disk_checksum = 0; /* checksum from disk */
	XBOOL		is_device_spin_down = XFALSE;

	XDEBUG_HIGH_REPORT_1(0u,"cache add is null %d",is_null);
#ifdef XTVSER_FEATURE_GPM
	is_device_spin_down =	(!DbPowerIsPowerOn(PRIMARY_DEVICE_HANDLE));

	if(is_device_spin_down == XFALSE)
	{
		CACHE_ReplaceSwapCB(&(tbl->cache), (CACHE_SWAPOUTCALLBACK)CacheSwapoutCallback);
	}
	else
	{
		CACHE_ReplaceSwapCB(&(tbl->cache), (CACHE_SWAPOUTCALLBACK)CacheSwapoutSpinDownCallback);
	}
#endif

	/*Cache_Add can fail here if read/write fails due to unsafe removal*/
	status = CACHE_Add(tbl->cache, handle, is_device_spin_down);

	if (!status)
		status = CACHE_GetPtr(tbl->cache, *handle, &data);

	if (!status)
		status = CACHE_SetClientHandle(tbl->cache, *handle, recnum);

	if (!status) {

			if (is_null) {
				if(tbl->default_rec){
					XDEBUG_HIGH_REPORT_1(0u," tertiary length %d ",tbl->tertiary_len);
					memcpy(data, tbl->default_rec + tbl->primary_len, tbl->secondary_len - tbl->tertiary_len);//copying the default values
					status = CACHE_SetDirty(tbl->cache, *handle, XTRUE);//setting it to dirty since values might have changed.
				}
				else{
					memset ( data, 0, tbl->secondary_len - tbl->tertiary_len);
				}
		} else
		{
				offset = TBL_DISK_SECONDARY(tbl,recnum);
				status = SeekReadAtomic(tbl->file_handle, offset, TBL_MEM_ALIGN(tbl -> pRead_write_buffer),
					tbl->disk_secondary_len, XDB_DEVICE_PRIMARY);

			/*SABITHA changing for unsafe removal */
			/*need to handle the return value of SeekReadAtomic  */
#ifdef XTVSER_SUPPORT_UNSAFE_REMOVAL_NO_REBOOT
if(status == X_OK)
			{
#endif
				memcpy (data, TBL_MEM_ALIGN(tbl -> pRead_write_buffer), tbl->secondary_len - tbl->tertiary_len);
				/* Checking checksum - currently done only for validation and debug but not for real */
				memcpy (&disk_checksum, TBL_MEM_ALIGN(tbl -> pRead_write_buffer) + tbl->secondary_len, TBL_CHECKSUM_SIZE);
				FixLong (tbl->reverse, &disk_checksum);
#ifdef XTVSER_SUPPORT_UNSAFE_REMOVAL_NO_REBOOT
			}
#endif
			if(TblCalcChecksum (TBL_MEM_ALIGN(tbl -> pRead_write_buffer), tbl->secondary_len) != disk_checksum)
			{
					/*Read the record from backup copy(if available) in case of checksum validation failure*/
				if((TblIsUseBackup == XTRUE) && (tbl->init->is_use_backup == XTRUE))
				{
						XDEBUG_LOW_REPORT_0(0u,"Getting the record from backup DB");
					status = SeekReadAtomic(tbl->backup_file_handle, offset,
							TBL_MEM_ALIGN(tbl -> pRead_write_buffer),
							tbl->disk_secondary_len, XDB_DEVICE_BACKUP);
#ifdef XTVSER_SUPPORT_UNSAFE_REMOVAL_NO_REBOOT
					if(status == X_OK)
					{
#endif
						memcpy (data, TBL_MEM_ALIGN(tbl -> pRead_write_buffer),
								tbl->secondary_len - tbl->tertiary_len);
						memcpy (&disk_checksum, TBL_MEM_ALIGN(tbl -> pRead_write_buffer) + tbl->secondary_len,
								TBL_CHECKSUM_SIZE);
						FixLong (tbl->reverse, &disk_checksum);
						if(TblCalcChecksum (TBL_MEM_ALIGN(tbl -> pRead_write_buffer), tbl->secondary_len) !=
								disk_checksum)
						{
							XDEBUG_ASSERT_ZERO("Checksum mismatch in both Primary and Backup DB");
						}
						else
						{
							if(!status)
							{
								/* Set cache as dirty, so that the correct record cached from backup is updated in the primary copy during flush*/
								status = CACHE_SetDirty(tbl->cache, *handle, XTRUE);
							}
						}
#ifdef XTVSER_SUPPORT_UNSAFE_REMOVAL_NO_REBOOT
					}
					else
					{
						/*do nothing*/
						/*there is a checksum failure for the record in the primary database
						 * and attempt to read it from the secondary db has failed  (HDD may not be present )*/
					}
#endif
					}
					else {

                        #ifndef XTVSER_SUPPORT_UNSAFE_REMOVAL_NO_REBOOT
                        /*SABITHA:unsafe removal can result in checksum failures,and if backup db is not present, can assert here*/

						XDEBUG_ASSERT_ZERO("Checksum mismatch in Primary DB");

                        #endif
	}
			}
		}
	}

#ifdef XDB_DEBUG
	XDEBUG_LOW_REPORT_1(0u,"XDB_DEBUG: Reading record %d into cache\n", recnum);
#endif

	return (status);
}


// Get a handle to the cached secondary props for recnum.
// If they are not in the cache, fetch them into the cache now.

static XSTATUS CacheGetHandle
(
	TBL				*tbl,
	XUSHORT			recnum,
	CACHE_HANDLE	*handle,
	XBOOL			is_null
)
{
	XSTATUS			status = X_OK;
	TBL_RECORD		*record;

	record = tbl->records + recnum;

	if (!(record->flags & TBL_REC_CACHED)) {

	    MIL_LOG_0(status, FETCH_RECORD_INTO_CACHE__);
		/*UNSAFE REMOVAL :CacheAdd can return failure*/
		status = CacheAdd (	tbl, recnum, &(record->cache_handle), is_null );
		record->flags |= TBL_REC_CACHED;
	}

	*handle = record->cache_handle;

	return (status);
}


/*static TBL_FLUSHCALLBACK TblFlushCallback;*/


static XSTATUS CacheFlushCallback(void)
{
	return (X_OK);

}


/* // Function called by cache library before it discards data to make room for new data. */
// This function checks if the discard data is dirty and flushes it.

static XSTATUS CacheSwapoutCallback(
	CACHE	*cache,
	TBL				*tbl,
	CACHE_HANDLE	handle
)
{
	XSTATUS		status = X_OK;
	XUSHORT		recnum;
	TBL_RECORD	*record;
	XBOOL		dirty;
	XBOOL		is_backup_pow_state_on = XFALSE;
	XBOOL		is_rollback_pow_state_on = XFALSE;

	status = CACHE_GetClientHandle(cache, handle, &recnum);

	if (!status) {
		status = CACHE_GetDirty(cache, handle, &dirty);
	}

	if (!status) {
		if (dirty){if((TblIsUseBackup == XTRUE) && (tbl->init->is_use_backup == XTRUE)) {
			is_backup_pow_state_on = DbPowerIsPowerOn(BACKUP_DEVICE_HANDLE);
		}
#ifdef XDB_PREVIOUS_ENGINE_VERSION_SUPPORT
		is_rollback_pow_state_on = DbPowerIsPowerOn(ROLLBACK_DEVICE_HANDLE);
#endif
		TblSetPowerNeeds(XTRUE, is_backup_pow_state_on, is_rollback_pow_state_on, XTRUE);

#ifndef XTVSER_SUPPORT_UNSAFE_REMOVAL_NO_REBOOT
		RecordWrite(tbl, recnum, is_backup_pow_state_on, is_rollback_pow_state_on);
#endif
#ifdef XTVSER_SUPPORT_UNSAFE_REMOVAL_NO_REBOOT
		/*SABITHA ,here RecordWrite should return failure only for the primary database, any failure for the
		 * roll back and back up database are not critical failures here */
		status = RecordWrite(tbl, recnum, is_backup_pow_state_on, is_rollback_pow_state_on);
#endif
		TblSetPowerNeeds(XTRUE, is_backup_pow_state_on, is_rollback_pow_state_on, XFALSE);
		}
	}

#ifndef XTVSER_SUPPORT_UNSAFE_REMOVAL_NO_REBOOT
	record = tbl->records + recnum;
	record->flags &= (~TBL_REC_CACHED);
#endif
#ifdef XTVSER_SUPPORT_UNSAFE_REMOVAL_NO_REBOOT
/*SABITHA: mark the record as noncached only after writing the record */
	if (!status) {
		record = tbl->records + recnum;
		record->flags &= (~TBL_REC_CACHED);
	}

#endif

	return (status);
}

#ifdef XTVSER_FEATURE_GPM
XSTATUS CacheSwapoutSpinDownCallback(
									 CACHE	*cache,
									 TBL				*tbl,
									 CACHE_HANDLE	handle
									 )
{
	XSTATUS		status = X_OK;
	XUSHORT		recnum;
	TBL_RECORD	*record;

	if(handle == CACHE_EOL)
	{
		DBPOWER_ON(XDB_DEVICE_PRIMARY)
		TBL_Flush(tbl);
		DBPOWER_RESTORE(XDB_DEVICE_PRIMARY)
	}

	status = CACHE_GetClientHandle(cache, handle, &recnum);

	record = tbl->records + recnum;
	record->flags &= (~TBL_REC_CACHED);

	return (status);
}
#endif

/*
!!! strlen in general should be replaced with a function such as this
for the sake of robustness. Alternately should Assert an overrun. Can
also be used by GetSetProp to allow a string field to not have to support
memory for the extra null terminator. This affects the API so should be
closed!!!
*/

static int _strnlen( char *str, int maxlen )
{
	int i=0;

	while (*str && i<maxlen) {
		i++;
		str++;
	}

	return (i);
}

//copying the primary properties from the default record and setting the
//appropriate flags
static XSTATUS SetPrimaryProps(
	TBL				*tbl,
	XUSHORT			recnum
	)
{
	XDEBUG_DEFINE_FUNC(SetPrimaryProps)

	XSTATUS			status = X_OK;
	TBL_RECORD		*record;
	XULONG			offset;
	XDEBUG_ASSERT(tbl->default_rec);

	record = tbl->records + recnum;
	offset = (XULONG)tbl->primary_len * recnum;

	memcpy (tbl->primary_data + offset, tbl->default_rec, tbl->primary_len);
	record->flags |= TBL_REC_DIRTY;
	tbl->is_dirty = XTRUE;

	return (status);
}

static XSTATUS GetSetProp
(
	TBL				*tbl,
	XUSHORT			recnum,
	XDB_PROP_PRIV	*prop_priv,
	XUSHORT			idx,		// start index within prop to set
	void			*data,		// values to set/get
	XUSHORT			len,		// number of values
	XBOOL			set			// TRUE=set, FALSE=get
)
{
	XDEBUG_DEFINE_FUNC(GetSetProp)

	XSTATUS			status = X_OK;
	CACHE_HANDLE	handle;
	XDB_PROP		*prop;
	TBL_RECORD		*record;
	XULONG			offset;
	XCHAR			*cache_data;
	XUCHAR feature_id;


	XDEBUG_ASSERT (recnum < tbl->init->max_records);

	prop		= prop_priv->prop;
	record		= tbl->records + recnum;
	feature_id	= (XUCHAR)XDB_PROP_FEATURE_ID(prop->id);

	// for strings, figure out len

	if ( (prop->flags & XDB_PROP_STRING) && (len==0) ) {
		if (set) {
#ifndef XTVSER_CHAR_SET_UNICODE
			len = XMIN(_strnlen(data, prop->maxlen) + 1, prop->maxlen);
#else
			len = XMIN(XSTRING_StrNLenInBytes(data, prop->maxlen) + XSTRING_SizeofNull(data), prop->maxlen);
#ifndef XSTRING_UNIT_TEST
			{
				XUSHORT orig_len = XMIN(_strnlen(data, prop->maxlen) + 1, prop->maxlen);
				if (len != orig_len){
					XDEBUG_ERROR_3(0u, "XSTRING ERROR!: len=%d, orig_len=%d, maxlen=%d.\n", len, orig_len, prop->maxlen);
				}
			}
#endif
#endif
		} else {
			len = prop->maxlen;	//!! revisit this
		}
	}

	// make sure we're not overruning the array

	if((idx+len) > prop->maxlen){
		XDEBUG_ERROR_3(0u, "idx %d len %d prop->maxlen %d", idx,len, prop->maxlen);
	}
	XDEBUG_ASSERT ( (idx+len) <= prop->maxlen);

	// setting a primary field

	if (prop->flags & XDB_PROP_PRIMARY) {

		offset =	(XULONG)tbl->primary_len * recnum
					+ prop_priv->offset
					+ (XULONG)idx * PropTypeSize(prop);

		if (set) {
			memcpy (tbl->primary_data + offset, data, len * PropTypeSize(prop));
			record->flags |= TBL_REC_DIRTY;
			tbl->is_dirty = XTRUE;
			/* nullmap handling */
			if(feature_id == OLD_PROPS_FEATURE_ID){
				status = PropBit(tbl, recnum, prop_priv->prop->id, XNULL, XTRUE, XFALSE);
			}
			else
			{
				status = PropBit(tbl, recnum, tbl->props_delta + prop_priv->prop_seq_id, XNULL, XTRUE, XFALSE);
			}
		}
		else {
			memcpy (data, tbl->primary_data + offset, len * PropTypeSize(prop));
		}

		//!!! Checksum handling here? TBD

	}
	else  if(!(prop->flags&XDB_PROP_TERTIARY )) {

		// this is a secondary field

		// make sure the record is cached and/or update it to be the most recently used
		// lock out any other cache access to make sure, another process doesn't
		// swap us out while we're at it


		(void)DBUTIL_GetSem(DBUTIL_DATASEM);
		/*UNSAFE_REMOVAL SUPPORT */
		/*CacheGetHandle can fail here, if cache is full and record read/write fails due to unavailability of HDD*/

		if (!status)
			status = CacheGetHandle(tbl, recnum, &handle, XFALSE);

		offset = prop_priv->offset + (XULONG)idx * PropTypeSize(prop);

		if (!status)
			status = CACHE_GetPtr(
						tbl->cache,
						handle,
						&cache_data);
		if (set) {

			if (!status)
				memcpy(cache_data + offset, data, len * PropTypeSize(prop));

			if (!status)
				status = CACHE_SetDirty(tbl->cache, handle, XTRUE);

			record->flags |= TBL_REC_DIRTY;
			tbl->is_dirty = XTRUE;

			if (!status){ /* nullmap handling */
				if(feature_id == OLD_PROPS_FEATURE_ID){
					status = PropBit( tbl, recnum, prop_priv->prop->id, XNULL, XTRUE, XFALSE);
				}
				else{
					status = PropBit( tbl, recnum, tbl->props_delta + prop_priv->prop_seq_id, XNULL, XTRUE, XFALSE);
				}
			}
		}


		else {

			// nullmap get bit handling here - TBD

			if (!status)
				memcpy(data, cache_data + offset, len * PropTypeSize(prop));

		}

		(void)DBUTIL_ReleaseSem(DBUTIL_DATASEM);

		//!!! Checksum handling here? TBD

	}
	else if(tbl->TertiaryCacheEnable){
		(void)DBUTIL_GetSem(DBUTIL_DATASEM);
				if (!status)
				status = CACHE_GetTertiaryCahe(tbl,recnum,XFALSE);
				offset = prop_priv->offset + (XULONG)idx * PropTypeSize(prop)- (tbl->secondary_len - tbl->tertiary_len);
				XDEBUG_HIGH_REPORT_4(0u," property offset %d for record no %d tertiary length %d secondary length %d",prop_priv->offset,recnum,tbl->tertiary_len,tbl->secondary_len);
				XDEBUG_HIGH_REPORT_4(0u," for rec num %d tertiary property offset %d print property id %d status %d",recnum,offset,prop_priv->prop->id,status);
				if(set){

					if (!status)
					memcpy(tbl->tertiary_record->tertiary_data + offset, data, len * PropTypeSize(prop));




			tbl->tertiary_record->is_dirty = XTRUE;
			tbl->is_dirty = XTRUE;
			record->flags |= TBL_REC_DIRTY;

			if (!status){ /* nullmap handling */
				if(feature_id == OLD_PROPS_FEATURE_ID){
					status = PropBit( tbl, recnum, prop_priv->prop->id, XNULL, XTRUE, XFALSE);
				}
				else{
					status = PropBit( tbl, recnum, tbl->props_delta + prop_priv->prop_seq_id, XNULL, XTRUE, XFALSE);
				}
			}
		}
		else {

			// nullmap get bit handling here - TBD

			if (!status)
				memcpy(data, tbl->tertiary_record->tertiary_data + offset, len * PropTypeSize(prop));

		}
		(void)DBUTIL_ReleaseSem(DBUTIL_DATASEM);
	}

	return (status);
}

/* Write a record to the database file. This function will ensure that primary and
   secondary changes will always be written out together and significantly reduces
   the possibility of field integrity problems during power out. */

static XSTATUS RecordWrite
(
	TBL			*tbl,
	XUSHORT	recnum,
	XBOOL	is_backup_awake,
	XBOOL	is_rollback_awake
)
{
	XDEBUG_DEFINE_FUNC(RecordWrite)

	XSTATUS		status = XSTATUS_OK;
	XBOOL		write_secondary;
	XULONG		offset;
	TBL_RECORD	*record;			/* information about the record */
	int			len;
	XULONG 		checksum = 0;

	// find the record info

	record = tbl->records + recnum;

	// we only need to flush if either the primary or secondary values have changed

	if ((record->flags & TBL_REC_DIRTY) && !(record->flags & TBL_REC_ALLOC)) {
		/* Clear read-write buffer */
		memset (tbl -> pRead_write_buffer, 0, tbl -> read_write_buffer_len);


		// copy the primary data into a temp buffer

		memcpy(	TBL_MEM_ALIGN (tbl -> pRead_write_buffer),
				tbl->primary_data + recnum * (tbl->primary_len),
				tbl->primary_len );
		/* add checksum to the buffer */
		checksum = TblCalcChecksum (TBL_MEM_ALIGN (tbl -> pRead_write_buffer), tbl->primary_len);
		memcpy(	TBL_MEM_ALIGN (tbl -> pRead_write_buffer) + tbl->primary_len, &checksum, sizeof(XULONG));
		/* disk_primary_len already set to include place for checksum */
		len = tbl->disk_primary_len;

		// copy the secondary data too if cached and dirty

		write_secondary = XFALSE;

		if (record->flags & TBL_REC_CACHED) {

			status = CACHE_GetDirty( tbl->cache, record->cache_handle, &write_secondary);
			// copy the secondary data into the temp buffer if dirty
		   	XERR_OK_GO(status);

			if (write_secondary == XTRUE) {
				status = CACHE_CopyFrom(
							tbl->cache,
							record->cache_handle,
							0,
							TBL_MEM_ALIGN (tbl -> pRead_write_buffer) + tbl->disk_primary_len,
							tbl->secondary_len - tbl->tertiary_len );
		   		XERR_OK_GO(status);
				/* add checksum to the buffer */
				if(tbl->TertiaryCacheEnable){
				XDEBUG_LOW_REPORT_0(0u,"tertiary enabled  in record write ");
				if(record->flags & TBL_REC_TERTIARY_CACHED){
					XDEBUG_LOW_REPORT_0(0u,"tertiary is cached ");
					memcpy(	TBL_MEM_ALIGN (tbl -> pRead_write_buffer)+ (tbl->disk_primary_len+tbl->secondary_len - tbl->tertiary_len),
							tbl->tertiary_record->tertiary_data,
							tbl->tertiary_len );
					tbl->tertiary_record->is_dirty = XFALSE;
				}
				else{
					//seekatomicread
					XDEBUG_LOW_REPORT_0(0u,"reading from the disk the value ");
					offset = TBL_DISK_SECONDARY(tbl,recnum)+tbl->secondary_len-tbl->tertiary_len;
						status = SeekReadAtomic(tbl->file_handle, offset,
								TBL_MEM_ALIGN(tbl -> pRead_write_buffer)+(tbl->disk_primary_len+tbl->secondary_len - tbl->tertiary_len),
								tbl->tertiary_len,
								XDB_DEVICE_PRIMARY);
				}
			}
				checksum = TblCalcChecksum (TBL_MEM_ALIGN (tbl -> pRead_write_buffer) + tbl->disk_primary_len,
						tbl->secondary_len);
				XDEBUG_LOW_REPORT_2(0u,"calculation of chek sum for secondary %d rec num %d",checksum,recnum);
				memcpy(	TBL_MEM_ALIGN (tbl -> pRead_write_buffer) + tbl->disk_primary_len + tbl->secondary_len,
						&checksum, sizeof(XULONG));
				/* disk_secondary_len already set to include place for checksum */
				len += tbl->disk_secondary_len;
				status = CACHE_SetDirty(tbl->cache, record->cache_handle, XFALSE);
			}
		}
		if(tbl->TertiaryCacheEnable){
		if(record->flags & TBL_REC_TERTIARY_CACHED){
				if(tbl->tertiary_record->is_dirty){
				XDEBUG_LOW_REPORT_0(0u,"tertiary enabled  in record write and dirty is set ");
					if (record->flags & TBL_REC_CACHED){
						XDEBUG_LOW_REPORT_0(0u,"  secondary id cached for tertiary dirty ");
						status = CACHE_CopyFrom(
							tbl->cache,
							record->cache_handle,
							0,
							TBL_MEM_ALIGN (tbl -> pRead_write_buffer) + tbl->disk_primary_len,
							tbl->secondary_len - tbl->tertiary_len );
					}
					else{
						XDEBUG_LOW_REPORT_0(0u,"reading from the disk the secondary data ");
						offset = TBL_DISK_SECONDARY(tbl,recnum);
						status = SeekReadAtomic(tbl->file_handle,
								offset,
								TBL_MEM_ALIGN(tbl -> pRead_write_buffer)+(tbl->disk_primary_len),
								tbl->secondary_len - tbl->tertiary_len,
								XDB_DEVICE_PRIMARY);
					}


				memcpy(	TBL_MEM_ALIGN (tbl -> pRead_write_buffer)+ (tbl->disk_primary_len+tbl->secondary_len - tbl->tertiary_len),
							tbl->tertiary_record->tertiary_data,
							tbl->tertiary_len );
					checksum = TblCalcChecksum (TBL_MEM_ALIGN (tbl -> pRead_write_buffer) + tbl->disk_primary_len,
							tbl->secondary_len);
				XDEBUG_LOW_REPORT_1(0u,"calculating the check sum for terti %d ",checksum);
					memcpy(	TBL_MEM_ALIGN (tbl -> pRead_write_buffer) + tbl->disk_primary_len + tbl->secondary_len,
							&checksum,
							sizeof(XULONG));
				/* disk_secondary_len already set to include place for checksum */
				len += tbl->disk_secondary_len;
				tbl->tertiary_record->is_dirty = XFALSE;
		}
	}
	}
		/*SABITHA, initiate a write only if the previous read has been successful only*/
		/*TODO for teritiary properties*/
		offset = TBL_DISK_PRIMARY(tbl,recnum);
		status = SeekWriteAtomic( tbl->file_handle, offset, TBL_MEM_ALIGN (tbl -> pRead_write_buffer),
			len, XDB_DEVICE_PRIMARY);
		/* SARA: ignore return status for now to maintain b/w compatibility */

		/* SABITHA capture the return status for UNSAFE_REMOVAL_SUPPORT.need to propagate the error code*/
#ifndef XTVSER_SUPPORT_UNSAFE_REMOVAL_NO_REBOOT
		status = XSTATUS_OK ;
/*SABITHA should i set a fatal error here*/
#endif
		if (tbl->backup_file_handle != DBPORT_FILE_HANDLE_ILLEGAL
			&& (TblIsUseBackup == XTRUE) && (tbl->init->is_use_backup == XTRUE)) {
			if(is_backup_awake == XTRUE){
				status = SeekWriteAtomic( tbl->backup_file_handle, offset, TBL_MEM_ALIGN (tbl -> pRead_write_buffer),
					len, XDB_DEVICE_BACKUP);
				if((status != X_OK) && XUTIL_IsInCriticalState()) {
					/* Reset fatal error if set as the failure of backup file write is not critical. Synch will be done at next boot-up*/
					XUTIL_SetFatalErrorInfo(X_OK, (XSTRING)"Reset for bkup db");
				}
			}
			else{
				BitSet(tbl->backup_dirty_recs, recnum);
			}
		}
#ifdef XDB_PREVIOUS_ENGINE_VERSION_SUPPORT
		//writing the record into previous engine format db file
		if(is_rollback_awake) {
			status = RecordWritePrevEng(tbl, recnum, write_secondary);
			XERR_OK_GO(status);
		}
		else{
			BitSet(tbl->prev_ver_dirty_recs, recnum);
		}
#endif

		// unset any dirty flags for this record
		record->flags &= ~(TBL_REC_DIRTY);
		XERR_OK_GO(status);

#ifdef XDB_DEBUG
		if (write_secondary)
			XDEBUG_LOW_REPORT_1(0u,"XDB_DEBUG: Writing primary+secondary to disk [recnum = %d]\n", recnum);
		else
			XDEBUG_LOW_REPORT_1(0u,"XDB_DEBUG: Writing primary to disk [recnum = %d]\n", recnum);
#endif
	}

	XDEBUG_EXIT_POINT
	return (status);
}

static XSTATUS NotifyClients(
	TBL			*tbl,
	XUSHORT		recnum
)
{
	XSTATUS status = X_OK;
	int		i;

	for (i=0; i<tbl->init->max_clients; i++) {
		if (tbl->callbacks[i] != XNULL) {
			if (!status)
				status = tbl->callbacks[i](tbl->userdatas[i], recnum);
		}
	}
	return (status);
}

static XSTATUS PropBit
(
	TBL				*tbl,
	XUSHORT			recnum,
	XULONG			prop_num,
	XBOOL			*alloc,		// return the current value
	XBOOL			set,		// set the specified bit
	XBOOL			clear		// clear the specified bit
)
{
	XDEBUG_DEFINE_FUNC(PropBit)

	XSTATUS			status = X_OK;
	XBOOL			changed = XFALSE;
	XBOOL			is_set;
	XUCHAR			nullmap[(TBL_MAX_PROPS+1)/8];

	//!! this can be rewritten to access the target byte directly
	//!! and eliminate the need for hard-coded MAX here

	XDEBUG_ASSERT (tbl);
	XDEBUG_ASSERT (!(set && clear));

	// if no nullmap property was specified, we can't know if prop is set

	if (!tbl->nullmap_prop) {
		status = X_ERROR;
	}

	if (!status) {

		// get the nullmap property

		status = GetSetProp (
			tbl,
			recnum,
			tbl->nullmap_prop,
			0,
			nullmap,
			tbl->nullmap_prop->prop->maxlen,
			XFALSE);

		// see if the desired bit is set

		is_set = BitIsSet(nullmap, prop_num);

		// clear it if desired
		if (is_set && clear) {
			changed = XTRUE;
			BitClear(nullmap, prop_num);
		}

		// set it if desired
		if (!is_set && set) {
			changed = XTRUE;
			BitSet(nullmap, prop_num);
		}

		// put it back if it's changed
		if (changed) {

			status = GetSetProp (
				tbl,
				recnum,
				tbl->nullmap_prop,
				0,
				nullmap,
				tbl->nullmap_prop->prop->maxlen,
				XTRUE);
		}

		if (alloc)
			*alloc = is_set;
	}

	return (status);
}

/*---------------------------------------------------------------------------*/
/** @brief  Calculate the size on disk for a memory buffer that needs to be written
 			to disk. The size in disk is calculated to be sector-aligned.
    @param[in] memory_size    The size in memory of the buffer.
    @return The size required in the disk.
*/
XULONG	TblMemDiskSize (XULONG memory_size)
/*---------------------------------------------------------------------------*/
{
	XULONG disk_size = 0;

	/* Calculate sector alignment */
	if ((memory_size % TblFileSectorSize) == 0) {
		disk_size = memory_size;
	} else {
		disk_size = ((memory_size + TblFileSectorSize) / TblFileSectorSize) * TblFileSectorSize;
	}

	return disk_size;
}

XSTATUS TblGetPrimaryAndSecondaryLengths
(
	TBL_INIT		*init,
	XUSHORT			*primary_len,
	XUSHORT			*secondary_len
)
{
	XSTATUS		status = XSTATUS_OK;
	XUSHORT		i;
	XDB_PROP	*prop;

	*primary_len	= 0;
	*secondary_len	= 0;

	for (	i = 0, prop = init->props;
			i < init->num_props;
			i++, prop++ ) {

		if(prop->flags&XDB_PROP_DUMMY_ALIGN){
			continue;
		}
		if (prop->flags & XDB_PROP_PRIMARY) {
			*primary_len += PropTotalSize(prop);
		} else {
			*secondary_len += PropTotalSize(prop);
		}

	}

	return (status);
}

/*---------------------------------------------------------------------------*/
/** @brief Initialize an empty table and write to disk header and schema information.
    @param[in] tbl       The table to write
	@param[in] init    Initialization structure of the table
	@return #XSTATUS_OK             Upon successful completion.

*/
XSTATUS TblInitialize(
	TBL				*tbl,
	TBL_INIT		*init,
	XDB_DEVICE_TYPE	dev_type
)
/*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(TblInitialize)

	TBL_HEADER		header;   /* Header data to be written to new table */
	XLONG			data_size;  /* Size of table data on disk. */
	XSTATUS			status = XSTATUS_OK;
	static XCHAR	*pWrite_buffer = XNULL;  /* Buffer for writing the data into before writing to disk. */
	static XULONG	write_buffer_len = 0;  /* The length of the write buffer. */
	XULONG			header_disk_size = 0;  /* The size the header is taking in the disk. */
	XULONG			props_disk_size = 0;  /* The size the properties header is taking in the disk. */
	int 			num_props = 0; /* number of properties in the init structure */

   header_disk_size	 = TblMemDiskSize(sizeof(TBL_HEADER));

	/* Allocate the write buffer if this is the first time entering this function. */
	if (pWrite_buffer == XNULL) {
		write_buffer_len = TblMemDiskSize (sizeof(XDB_PROP) * TBL_MAX_PROPS);
		write_buffer_len += header_disk_size;
		write_buffer_len += TblFileMemAlignMask;
		pWrite_buffer = DBPORT_Calloc ((size_t)write_buffer_len, 1);
		if (pWrite_buffer == XNULL) {
			XDEBUG_ASSERT_ZERO ("Failed to allocate buffer");
			XERR_RAISE (status, XDB_ERR_MALLOC_FAILED);
		}
	}
	memset (pWrite_buffer, 0, (size_t)write_buffer_len);

	/* calculate table record length */
	status = TblGetPrimaryAndSecondaryLengths(
					init,
					&(tbl->primary_len),
					&(tbl->secondary_len));
	XERR_OK_GO(status);

	tbl->disk_primary_len = (XUSHORT)TblMemDiskSize ((XULONG)tbl->primary_len + TBL_CHECKSUM_SIZE) ;
	if (tbl->secondary_len > 0) {
		tbl->disk_secondary_len = (XUSHORT)TblMemDiskSize ((XULONG)tbl->secondary_len + TBL_CHECKSUM_SIZE) ;
	} else {
		tbl->disk_secondary_len = 0;
	}

	/* Calculate number of properties */
	num_props = init->num_props;

	props_disk_size = TblMemDiskSize(sizeof(XDB_PROP) * (XULONG)num_props);

		// set up a header for the TBL file

		strcpy((char *)header.name, (char *)init->filename);
		header.schema		  = init->schema;
		header.engine_version = TBL_ENGINE_VERSION;
	header.prop_offset    = header_disk_size;
	header.base_offset	  =	header_disk_size + props_disk_size;
		header.max_records	  = init->max_records;
	header.num_props	  = num_props;
		header.endian		  = 0x12345678;
	header.disk_primary_len = tbl->disk_primary_len;
	header.disk_secondary_len = tbl->disk_secondary_len;

		tbl->base_offset      = header.base_offset;

	/* write the properties data */
	memcpy (TBL_MEM_ALIGN(pWrite_buffer) + header_disk_size, init->props, sizeof(XDB_PROP) * init->num_props);
	/* set property list checksum */
	header.props_checksum = TblCalcChecksum(TBL_MEM_ALIGN(pWrite_buffer) + header_disk_size, sizeof(XDB_PROP) *
		(XULONG)num_props);
	/* checksum doesn't include checksum itself */
	header.header_checksum = 0;
	header.header_checksum = TblCalcChecksum(&header, sizeof (TBL_HEADER));

	/* Write the header and property list to the file */
	memcpy (TBL_MEM_ALIGN(pWrite_buffer), &header, sizeof(TBL_HEADER));
	status = DBPORT_FileWrite(
					tbl->file_handle,
					TBL_MEM_ALIGN(pWrite_buffer),
					header_disk_size + props_disk_size, dev_type);
	XERR_OK_GO(status);

	/* set all records to 0 */
	data_size = init->max_records * ((XULONG)tbl->disk_primary_len + tbl->disk_secondary_len);
			status = DBPORT_FileWriteZeros(
						tbl->file_handle,
						data_size, dev_type);
	XERR_OK_GO(status);

	/* flush the file */
	status = DBPORT_FileFlush(tbl->file_handle, dev_type);
	XERR_OK_GO(status);

	XDEBUG_EXIT_POINT
	return (status);
}

XSTATUS TblCreate(
	TBL				*tbl,
	TBL_INIT		*init
)
{
	XSTATUS				status;
	char				filename[TBL_MAX_NAME];
	char				pXdbFileName[TBL_MAX_NAME];

	// create the new file

	strcpy (filename, (char *)init->filename);
	filename[strlen(filename)-1]='_';

	// create the file using the temporary name

	status = DBPORT_FileCreate(filename, &(tbl->file_handle), XDB_DEVICE_PRIMARY);

	// write the header and fill the data bytes with zeros

	if (!status)
		status = TblInitialize(tbl, init, XDB_DEVICE_PRIMARY);

	// close the file, rename it then reopen it

	if (!status)
		status = DBPORT_FileClose(tbl->file_handle, XDB_DEVICE_PRIMARY);

	if (!status)
	{
		tbl->file_handle = DBPORT_FILE_HANDLE_ILLEGAL;
		TBL_GetFileName ((char *)init->filename, TBL_ENGINE_VERSION, pXdbFileName);

		status = DBPORT_FileRename(filename, pXdbFileName, XDB_DEVICE_PRIMARY);
	}

	if (!status)
		status = DBPORT_FileOpen(pXdbFileName, &(tbl->file_handle), XFALSE, XDB_DEVICE_PRIMARY);

	if ((TblIsUseBackup == XTRUE) && (init -> is_use_backup == XTRUE)) {
		/* create backup file */
		TBL_GetBackupFileName (init->filename, TBL_ENGINE_VERSION, filename);
		if (!status)
			status = DBPORT_FileCopy(pXdbFileName, filename, XDB_DEVICE_PRIMARY, XDB_DEVICE_BACKUP);
		if (!status)
			status = DBPORT_FileOpen(filename, &(tbl->backup_file_handle), XFALSE, XDB_DEVICE_BACKUP);
	}
	return (status);
}

XSTATUS TBL_ReadHeader(
	DBPORT_FILE_HANDLE	file_handle,
	TBL_HEADER		*header,
	XDB_DEVICE_TYPE device_type
)
{
	XDEBUG_DEFINE_FUNC(TBL_ReadHeader)

	XSTATUS			status = XSTATUS_OK;

	/* read the header */
	status = SeekReadAtomic(
					file_handle,
				 	0,
					header,
					sizeof(TBL_HEADER),
					device_type);
	FixHeader (I2XBOOL(header->endian != 0x12345678), header);
	return (status);
}

/*---------------------------------------------------------------------------*/
/** @brief Open files for table.
    @param[in,out] tbl  Structure of table data.
    @param[in] init  Initialization structure of table.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS TblOpenFiles(
	TBL				*tbl,
	TBL_INIT		*init
)
{
	XDEBUG_DEFINE_FUNC(TblOpenFiles)

	XSTATUS status = XSTATUS_OK;
	XSTATUS backup_status = XSTATUS_OK;  /* status of backup file */
	char pXdbFileName[TBL_MAX_NAME];
	char backup_filename[TBL_MAX_NAME];  /* name of backup file */

	XDEBUG_LOW_REPORT_0(0u, "started");

	/* attempt to open orignial file */
	TBL_GetFileName(init->filename, TBL_ENGINE_VERSION, pXdbFileName);
	if(xdb_dev[XDB_DEVICE_TEMP].p_info->handle != xdb_dev[XDB_DEVICE_PRIMARY].p_info->handle)
	{
		XBOOL temp_is_exist;
		status = DBPORT_FileIsExist(pXdbFileName, XDB_DEVICE_TEMP, &temp_is_exist);
		XERR_OK_GO(status);
		if(temp_is_exist == XTRUE){
			status = DBPORT_FileCopy(pXdbFileName, pXdbFileName, XDB_DEVICE_TEMP, XDB_DEVICE_PRIMARY);
			XERR_OK_GO(status);
			status = DBPORT_FileDelete(pXdbFileName, XDB_DEVICE_TEMP);
			XERR_OK_GO(status);
		}
	}
	status = DBPORT_FileOpen(pXdbFileName, &(tbl->file_handle), XFALSE, XDB_DEVICE_PRIMARY);
	/* attempt to open backup file */
	if ((TblIsUseBackup == XTRUE) && (init -> is_use_backup == XTRUE))
	{
		TBL_GetBackupFileName (init->filename, TBL_ENGINE_VERSION, backup_filename);
		backup_status = DBPORT_FileOpen(backup_filename, &(tbl->backup_file_handle), XFALSE, XDB_DEVICE_BACKUP);
	} else {
		backup_status = XSTATUS_OK;
		tbl->backup_file_handle = DBPORT_FILE_HANDLE_ILLEGAL;
	}

#ifdef XDB_PREVIOUS_ENGINE_VERSION_SUPPORT

	if (status != XSTATUS_OK && xdb_dev[XDB_DEVICE_ROLLBACK].p_info->handle != xdb_dev[XDB_DEVICE_PRIMARY].p_info->handle) {
		XBOOL rollback_is_exist;
		DBPORT_FileIsExist(pXdbFileName, XDB_DEVICE_ROLLBACK, &rollback_is_exist);
		if(rollback_is_exist == XTRUE){
			status = DBPORT_FileCopy(pXdbFileName, pXdbFileName, XDB_DEVICE_ROLLBACK, XDB_DEVICE_PRIMARY);
			XERR_OK_GO(status);
			status = DBPORT_FileDelete(pXdbFileName, XDB_DEVICE_ROLLBACK);
			XERR_OK_GO(status);
		}
	}
#endif

	/* if original file doesn't exists and we have backup file then use backup file */
	if (status != XSTATUS_OK) {
		if ((backup_status == XSTATUS_OK) && (tbl->backup_file_handle != DBPORT_FILE_HANDLE_ILLEGAL)) {
			status = DBPORT_FileCopy (backup_filename, pXdbFileName, XDB_DEVICE_BACKUP, XDB_DEVICE_PRIMARY);
			XERR_OK_GO(status);
			status = DBPORT_FileOpen(pXdbFileName, &(tbl->file_handle), XFALSE, XDB_DEVICE_PRIMARY);
			XERR_OK_GO(status);
			tbl->is_recovered = XTRUE;
		}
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
	}
	if (backup_status != XSTATUS_OK) {
		tbl->backup_file_handle = DBPORT_FILE_HANDLE_ILLEGAL;
	}

	XDEBUG_LOW_REPORT_1(0u, "finished, status = %d", status);

	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS TBL_InitModule( void )
{
	XDEBUG_DEFINE_FUNC(TBL_InitModule)

	XSTATUS status = XSTATUS_OK;

	/* Set FS-related globals */
	status = DBPORT_GetFileMemoryAlignment (&TblFileMemAlignMask);
	XERR_OK_GO(status);

	status = DBPORT_GetFileSectorSize (&TblFileSectorSize);
	XERR_OK_GO(status);

	XDEBUG_EXIT_POINT

	return status;
}


/*initializing the tbl->prop_privs struct. Going over all the features
and getting their ids, for each feature we create a separate array of
prop_priv that holds a pointer to its properties and later shall enable
fast access to the property.*/
static XSTATUS TblInitPropPrivs(TBL* tbl)
{
	XDEBUG_DEFINE_FUNC(TblInitPropPrivs)

	XSTATUS		status = XSTATUS_OK;
	XDB_PROP	*prop;
	XUSHORT		i;
	XUCHAR		last_feature_id = 0;
	XULONG		max_old_id = 0;

	/* compute the highest prop id */
	tbl->max_feature_id = 0;
	tbl->props_delta = 0;

	/*calculating the highest id, in order to know the allocation size*/
	for (i=0, prop=tbl->init->props; i<tbl->init->num_props; i++, prop++) {
		XUCHAR current_feature_id = (XUCHAR)XDB_PROP_FEATURE_ID(prop->id);
		if(current_feature_id > tbl->max_feature_id){
			tbl->max_feature_id = (XUCHAR)XDB_PROP_FEATURE_ID(prop->id);
		}
		XDEBUG_ASSERT(last_feature_id == 0 || current_feature_id != 0); /* we want all the old props to be in one block */
		if(last_feature_id != 0 && current_feature_id == 0){
			status = X_ERROR;
			XERR_OK_GO(status);
		}
		last_feature_id = current_feature_id;
	}
	XDEBUG_ASSERT(tbl->max_feature_id <= TBL_MAX_FEATURE_ID);

	for (i=0, prop=tbl->init->props; i<tbl->init->num_props; i++, prop++) {
		XUCHAR feature_id = (XUCHAR)XDB_PROP_FEATURE_ID(prop->id);
		if(feature_id == OLD_PROPS_FEATURE_ID){
			if(prop->id > max_old_id){
				max_old_id = (XUSHORT)prop->id;
			}
		}
		else{
			tbl->props_delta = max_old_id + 1 - i;
			break;
		}
	}

	tbl->prop_privs =
		(XDB_PROP_PRIV_ARR*)DBPORT_Calloc(sizeof(XDB_PROP_PRIV_ARR), tbl->max_feature_id + 1);

	XDEBUG_ASSERT (tbl->prop_privs);
	if(tbl->prop_privs == XNULL){
		status = XSTATUS_MALLOC_FAILED;
	}
	/* we save the number of old properties (=id 0) for rollback purposes*/
	tbl->num_of_old_props	= 0;
	if(status == XSTATUS_OK){
		for (i = 0; i <= tbl->max_feature_id; i++) {
			tbl->prop_privs[i].from =		0xffff;
			tbl->prop_privs[i].to =			0;
			tbl->prop_privs[i].prop_priv =	XNULL;
		}
		/*for each feature id we calculate the range of its props' ids*/
		for (i=0, prop=tbl->init->props; i<tbl->init->num_props; i++, prop++) {
			XUCHAR feature_id = (XUCHAR)XDB_PROP_FEATURE_ID(prop->id);
			if(tbl->prop_privs[feature_id].from > XDB_PROP_ID(prop->id))
			{
				tbl->prop_privs[feature_id].from = (XUSHORT)XDB_PROP_ID(prop->id);
			}
			if(tbl->prop_privs[feature_id].to < XDB_PROP_ID(prop->id))
			{
				tbl->prop_privs[feature_id].to = (XUSHORT)XDB_PROP_ID(prop->id);
			}
			if(feature_id == OLD_PROPS_FEATURE_ID)
			{
				tbl->num_of_old_props++;
			}
		}
	}

	for (i = 0; i <= tbl->max_feature_id && status == XSTATUS_OK; i++) {
		if(tbl->prop_privs[i].from <= tbl->prop_privs[i].to)
		{
			XUSHORT diff = tbl->prop_privs[i].to  - tbl->prop_privs[i].from;
			/*we don't want the props' ids range to be sparse in order not to waste memory*/
			XDEBUG_ASSERT(diff <= TBL_MAX_DIFF_ALLOWED_BETWEEN_PROP_IDS);
			tbl->prop_privs[i].prop_priv =
				(XDB_PROP_PRIV*)DBPORT_Calloc(sizeof(XDB_PROP_PRIV), diff + 1);
			XDEBUG_ASSERT (tbl->prop_privs[i].prop_priv);
			if(tbl->prop_privs[i].prop_priv == XNULL)
			{
				status = XSTATUS_MALLOC_FAILED;
			}
			XERR_OK_GO(status);
		}
	}

	tbl->primary_len = 0;
	tbl->secondary_len = 0;
	tbl->old_primary_len	= 0;
	tbl->old_secondary_len	= 0;
	tbl->tertiary_len =0;

	/*filling the prop_priv array for each feature plus the seq_prop and nullmap
	structs*/
	for (i=0, prop=tbl->init->props; i<tbl->init->num_props; i++, prop++) {
		XUCHAR feature_id = (XUCHAR)XDB_PROP_FEATURE_ID(prop->id);
		XUSHORT prop_id = (XUSHORT)XDB_PROP_ID(prop->id);
		XUSHORT loc = prop_id - tbl->prop_privs[feature_id].from;
		XDB_PROP_PRIV* prop_priv = tbl->prop_privs[feature_id].prop_priv + loc;
		XUSHORT len = PropTotalSize(prop);
		prop_priv->prop = prop;
		prop_priv->prop_seq_id = i;

		if (prop->flags & XDB_PROP_NULLMAP) {
			XDEBUG_ASSERT ( prop->flags & XDB_PROP_PRIMARY);
			tbl->nullmap_prop = prop_priv;
			tbl->rec_alloc_bit = PropTotalSize(prop)*8 - 1;
		}

		/* if it's a SEQUENCE prop, make sure it was defined correctly
		   and make it easy to find */

		if (prop->flags & XDB_PROP_SEQ) {
			XDEBUG_ASSERT ( (len == sizeof(XULONG)) ||
				         (len == sizeof(XUSHORT)) );
			XDEBUG_ASSERT ( (XDB_PROP_BASE_TYPE(prop) == XDB_PROP_ULONG) ||
				         (XDB_PROP_BASE_TYPE(prop) == XDB_PROP_USHORT) );
			XDEBUG_ASSERT ( prop->flags & XDB_PROP_PRIMARY);
			tbl->seq_prop = prop_priv;
		}

		if (prop->flags & XDB_PROP_PRIMARY) {
			prop_priv->offset = tbl->primary_len;
			tbl->primary_len += len;
			if(feature_id == OLD_PROPS_FEATURE_ID){
				(tbl->old_primary_len)+= len;
			}
		}
		else if(!(prop->flags & XDB_PROP_TERTIARY)){
			prop_priv->offset = tbl->secondary_len;
			tbl->secondary_len += len;
			if(feature_id == OLD_PROPS_FEATURE_ID){
				(tbl->old_secondary_len)+= len;
			}
		}
	}
	tbl->TertiaryCacheEnable = XFALSE;
	for(i=0, prop=tbl->init->props; i<tbl->init->num_props; i++, prop++) {
		XUCHAR feature_id = (XUCHAR)XDB_PROP_FEATURE_ID(prop->id);
		XUSHORT prop_id = (XUSHORT)XDB_PROP_ID(prop->id);
		XUSHORT loc = prop_id - tbl->prop_privs[feature_id].from;
		XDB_PROP_PRIV* prop_priv = tbl->prop_privs[feature_id].prop_priv + loc;
		XUSHORT len = PropTotalSize(prop);
		prop_priv->prop = prop;
		prop_priv->prop_seq_id = i;

		if(prop->flags & XDB_PROP_TERTIARY){
		prop_priv->offset = tbl->secondary_len;
		tbl->secondary_len+=len;
		tbl->tertiary_len+=len;
		tbl->TertiaryCacheEnable = XTRUE;
		XDEBUG_LOW_REPORT_3(0u,"tertiary property is enabled offset for property %d tertiary length %d secondary length %d ",prop_priv->offset,tbl->secondary_len,tbl->tertiary_len);
		}
	}

	XDEBUG_EXIT_POINT
	return status;
}

//Allocating the table, and initializing the prop_priv structure - which stores
//the locations of the properties within the record.
/*===========================================================================*/
XSTATUS TBL_StartInit(
	TBL				**ret_tbl,
	TBL_INIT		*init
)
{
	XDEBUG_DEFINE_FUNC(TBL_StartInit)

	TBL					*tbl = XNULL;
	XSTATUS				status = XSTATUS_OK;

	status = TblStartTimeout();
	XERR_OK_GO(status);
	/* allocate memory for the TABLE object structure */
	*ret_tbl = tbl = (TBL *)DBPORT_Calloc(sizeof(TBL), 1);

	XDEBUG_ASSERT (tbl);
	tbl->default_rec = XNULL;

	/* link the tbl object back to the init structure for convenience */
	tbl->init = init;

	XDEBUG_ASSERT (TBL_MAX_PROPS >= init->num_props);

	/* allocate memory for property data */
	status = TblInitPropPrivs(tbl);

    status = TBL_SetDatabaseIdField(tbl);
	if((TblIsUseBackup == XTRUE) && (tbl->init->is_use_backup == XTRUE)){
	tbl->backup_dirty_recs = (XUCHAR *)DBPORT_Calloc(sizeof(XUCHAR), init->max_records/sizeof(XUCHAR) + 1);
	memset (tbl->backup_dirty_recs, 0, init->max_records/sizeof(XUCHAR) + 1);
	}
	else{
		tbl->backup_dirty_recs = XNULL;
	}
#ifdef XDB_PREVIOUS_ENGINE_VERSION_SUPPORT
	tbl->prev_ver_dirty_recs = (XUCHAR *)DBPORT_Calloc(sizeof(XUCHAR), init->max_records/sizeof(XUCHAR) + 1);
	memset (tbl->prev_ver_dirty_recs, 0, init->max_records/sizeof(XUCHAR) + 1);
#endif

	XDEBUG_ASSERT(tbl->prop_privs);

	XDEBUG_EXIT_POINT

	return (status);
}

/*getting the the property based on its unique id*/
XSTATUS TBL_GetPropPriv(TBL* tbl, XULONG unique_prop_id, XDB_PROP_PRIV **prop_priv)
{
	XDEBUG_DEFINE_FUNC(TBL_GetPropPriv)

	XSTATUS	status = X_OK;
	XUCHAR feature_id = (XUCHAR)XDB_PROP_FEATURE_ID(unique_prop_id);
	XUSHORT prop_id = (XUSHORT)XDB_PROP_ID(unique_prop_id);

	if(tbl->max_feature_id < feature_id || tbl->prop_privs[feature_id].prop_priv == XNULL){
		status = XDB_ERR_INVALID_PARAMS;
	}
	if(status == X_OK){
		if(tbl->prop_privs[feature_id].to >= prop_id){
			XUSHORT loc = prop_id - tbl->prop_privs[feature_id].from;
			*prop_priv = tbl->prop_privs[feature_id].prop_priv + loc;
			if(*prop_priv == XNULL){
				status = XDB_ERR_INVALID_PARAMS;
		}
		}
		else {
			status = XDB_ERR_INVALID_PARAMS;
		}
	}

	return	status;
}

static XSTATUS TBL_SetDatabaseIdField(TBL* tbl)

{

    XDEBUG_DEFINE_FUNC(TBL_SetDatabaseIdField)
    XSTATUS status = X_OK;
    XUSHORT  db_id = XDB_LASTDB;

    status =  XdbGetProgressDbId(&db_id);
    XDEBUG_ASSERT(status == X_OK);

    tbl->db_id = db_id;

    return status;


}
//check if the default value suits the property's characteristics (type, length)
//if affirmative - update it in the default record. Otherwise - return XDB_ERR_INVALID_PARAMS
//status code.
static XSTATUS CheckAndSetIfCompatible(XDB_DEFAULT_VALUE	*pDefaultValue,
									   TBL					*tbl,
									   XULONG				prop_id)
{
	XDEBUG_DEFINE_FUNC(CheckAndSetIfCompatible)

	XSTATUS			status = X_OK;
	XUSHORT			prop_type_size = 0, is_property_ptr = 0;
	XDB_PROP_PRIV	*prop_priv = XNULL;
	XDB_PROP        *prop = XNULL;
	XUSHORT			offset = 0;

	status = TBL_GetPropPriv(tbl, prop_id, &prop_priv);
	prop	= prop_priv->prop;

	if(status != X_OK){
		//the lengths of the properties do not suit
		if(prop->maxlen < pDefaultValue->nSize){
			status = XDB_ERR_INVALID_PARAMS;
		}

		//there is a mask bit that tells us if it is a pointer
		is_property_ptr = XDB_IS_PROPERTY_PTR(pDefaultValue->type);
		//if the length is > 1, we expect to find a pointer
		if(pDefaultValue->nSize > 1 && !is_property_ptr){
			status = XDB_ERR_INVALID_PARAMS;
		}
	}


	if(status != X_OK){
		offset		= prop_priv->offset;

		if(!XDB_PROP_FLAGS_IS_PRIMARY(prop_priv->prop->flags)){
			offset+= tbl->primary_len;
		}

		//checking whether the types suit and setting the value of the property in the default record
		//in case it is not a pointer
		switch (XDB_PROP_BASE_TYPE(prop)) {

		case XDB_PROP_CHAR:
			if(pDefaultValue->type != XDB_PROPERTY_CHAR && pDefaultValue->type != XDB_PROPERTY_PTR_CHAR)
				status = XDB_ERR_INVALID_PARAMS;
			else{
				prop_type_size = sizeof(XCHAR);
				if(!is_property_ptr){
					memcpy(tbl->default_rec + offset, &(pDefaultValue->value.xchar), prop_type_size);
				}
			}
			break;

		case XDB_PROP_UCHAR:
			if(pDefaultValue->type != XDB_PROPERTY_UCHAR && pDefaultValue->type != XDB_PROPERTY_PTR_UCHAR)
				status = XDB_ERR_INVALID_PARAMS;
			else{
				prop_type_size = sizeof(XUCHAR);
				if(!is_property_ptr){
					memcpy(tbl->default_rec + offset, &(pDefaultValue->value.xuchar), prop_type_size);
				}
			}
			break;

		case XDB_PROP_SHORT:
			if(pDefaultValue->type != XDB_PROPERTY_SHORT && pDefaultValue->type != XDB_PROPERTY_PTR_SHORT)
				status = XDB_ERR_INVALID_PARAMS;
			else{
				prop_type_size = sizeof(XSHORT);
				if(!is_property_ptr){
					memcpy(tbl->default_rec + offset, &(pDefaultValue->value.xshort), prop_type_size);
				}
			}
			break;

		case XDB_PROP_USHORT:
			if(pDefaultValue->type != XDB_PROPERTY_USHORT && pDefaultValue->type != XDB_PROPERTY_PTR_USHORT)
				status = XDB_ERR_INVALID_PARAMS;
			else{
				prop_type_size = sizeof(XUSHORT);
				if(!is_property_ptr){
					memcpy(tbl->default_rec + offset, &(pDefaultValue->value.xushort), prop_type_size);
				}
			}
			break;

		case XDB_PROP_LONG:
			if(pDefaultValue->type != XDB_PROPERTY_LONG && pDefaultValue->type != XDB_PROPERTY_PTR_LONG)
				status = XDB_ERR_INVALID_PARAMS;
			else{
				prop_type_size = sizeof(XLONG);
				if(!is_property_ptr){
					memcpy(tbl->default_rec + offset, &(pDefaultValue->value.xlong), prop_type_size);
				}
			}
			break;

		case XDB_PROP_ULONG:
			if(pDefaultValue->type != XDB_PROPERTY_ULONG && pDefaultValue->type != XDB_PROPERTY_PTR_ULONG)
				status = XDB_ERR_INVALID_PARAMS;
			else{
				prop_type_size = sizeof(XULONG);
				if(!is_property_ptr){
					memcpy(tbl->default_rec + offset, &(pDefaultValue->value.xulong), prop_type_size);
				}
			}
			break;
		}
	}

	//setting the value of the property in the default record in case it is a pointer (~ pDefaultValue->nSize > 1)
	if(X_OK == status && is_property_ptr){
		memcpy(tbl->default_rec + offset, pDefaultValue->value.pdata, pDefaultValue->nSize * prop_type_size);
	}
	//setting the appropriate nullmap bit of the record
	if(X_OK == status){
		BitSet(tbl->default_rec + tbl->nullmap_prop->offset, prop_priv->prop_seq_id);
	}

	if(X_OK != status){
		XDEBUG_CAUTION_3(0u, "Incompatible default value for prop_id %d, expecting %d found %d\n",
			prop_id, XDB_PROP_BASE_TYPE(prop), pDefaultValue->type);
	}

	return status;
}

//in this function we allocate the default record (if not already allocated)
//and updates the supplied default values into it. If one of the values was
//not updated due to type/length inconsistency returns XDB_ERR_INVALID_PARAMS.
//If the default record allocation failed return
XSTATUS TBL_AddDefaultValues(XULONG				*nPropertyIDs,
							 XDB_DEFAULT_VALUE	*pDefaultValues,
							 XULONG				size,
							 TBL				*tbl)
{
	XDEBUG_DEFINE_FUNC(TBL_AddDefaultValues)

	XUSHORT	i;
	XSTATUS	status = X_OK;

	//check that time didn't pass
	status = TBL_CheckTimeout();
	XERR_OK_GO (status);

	//if tbl->default_rec == XNULL - create a default record and memset it to 0
	if(tbl->default_rec == XNULL){
		tbl->default_rec = (XUCHAR*)DBPORT_Calloc(tbl->primary_len + tbl->secondary_len, 1);
		XDEBUG_ASSERT (tbl->default_rec);

		memset (tbl->default_rec, 0, tbl->primary_len + tbl->secondary_len);
		//set the record as allocated
		BitSet(tbl->default_rec + tbl->nullmap_prop->offset, REC_ALLOC_BIT(tbl));
	}

	//check that the default value suits the property's type and size
	//set the default value into the default record, using prop_priv->offset
	for(i = 0; i < size; i++){
		XSTATUS	local_status;
		XULONG prop_id = nPropertyIDs[i];
		local_status = CheckAndSetIfCompatible(pDefaultValues + i, tbl, prop_id);

		XDEBUG_ASSERT(X_OK == local_status);

		//even if we failed to update one of the default values, we still want to
		//update the others.
		if(X_OK == status){
			status = local_status;
		}
	}

	XDEBUG_EXIT_POINT

	return status;
}

/*===========================================================================*/
/** @brief Finishes the initialization of the table. Looks for a backup file if
needed, run the roll-fwd/bwd,

	@param[in] tbl TBL struct.
	@param[out] tbl TBL struct.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS TBL_FinishInit(TBL** ret_tbl)
{
	XDEBUG_DEFINE_FUNC(TBL_FinishInit)

	TBL_HEADER			header;
	CACHE_INIT			cache_init;
	XSTATUS				status = XSTATUS_OK;
	XUSHORT				i;
	XULONG				seq;
	XBOOL				is_alloc;
	XBOOL				is_found;
	XBOOL				is_old_format = XFALSE;
	TBL					*tbl = *ret_tbl;

    XULONG max_seq = 0;


	//check that time didn't pass
	status = TBL_CheckTimeout();
	XERR_OK_GO (status);

	ROLL_CreateFiles(tbl, &is_found, &is_old_format);

	tbl->is_recovered = XFALSE;
	if ((!status) && (!is_old_format) && (TblIsUseBackup == XTRUE) && (tbl->init->is_use_backup == XTRUE)) {
		status = TblSynchCopies(tbl, TBL_ENGINE_VERSION);
	}

	/* verify that timeout didn't pass */
	XERR_OK_GO (status);
	status = TBL_CheckTimeout();
	XERR_OK_GO (status);

	/* examine the file header for information */

	if (!status) {
		status = TBL_ReadHeader(tbl->file_handle, &header, XDB_DEVICE_PRIMARY);
		if(status == X_OK){
		tbl->reverse = I2XBOOL(header.endian != 0x12345678);
		if(is_old_format)
		{
			tbl->schema = header.schema & XDB_ROLLBACK_SUPPORT_MASK;
		}
		else
		{
			tbl->schema = header.schema;
		}
		tbl->base_offset = header.base_offset;
	}
	}

	/* verify that timeout didn't pass */
	XERR_OK_GO (status);
	status = TBL_CheckTimeout();
	XERR_OK_GO (status);

	/* if a table already existed, see if it's the right version */

	if (is_found) {

		TBL_DEBUG_CHECK_SCHEMA_NUMBER(tbl,tbl->init);

		/*	If the existing file schema is older than the one we expect, we need to call
			auto-upgrade code. A policy needs to be established on this. */

		if (( tbl->schema < tbl->init->schema ) || (is_old_format == XTRUE)) {

    	    MIL_LOG_3(status, DATABASE_ROLL_FORWARD_BEGIN__DATABASE_s_PREV_SCHEMA_d_CUR_SCHEMA_d,
				(char *)tbl->init->filename, tbl->schema, tbl->init->schema);

			if (!status)
				status = TblDbUpdate(tbl, tbl->init);

			if (!status) {
				status = TBL_ReadHeader(tbl->file_handle, &header, XDB_DEVICE_PRIMARY);
				tbl->schema = header.schema;
			}

    	    MIL_LOG_1(status, DATABASE_ROLL_FORWARD_FINISH__DATABASE_s, (char *)tbl->init->filename);
		}

		/*  If the existing file schema is newer than the one we expect ,
			we roll back to older schema version. */

		else if ( tbl->schema > tbl->init->schema ) {

    	    MIL_LOG_3(status, DATABASE_ROLL_BACK_BEGIN__DATABASE_s_PREV_SCHEMA_d_CUR_SCHEMA_d,
				(char *)tbl->init->filename, tbl->schema, tbl->init->schema);

			/* roll back to older schema version */
			if (!status)
				status = TblDbUpdate(tbl, tbl->init);

			if (!status) {
				status = TBL_ReadHeader(tbl->file_handle, &header,XDB_DEVICE_PRIMARY);
				tbl->schema = header.schema;
			}

		MIL_LOG_1(status, DATABASE_ROLL_BACK_FINISH__DATABASE_s, (char *)tbl->init->filename);
		}
		#ifdef XDB_PREVIOUS_ENGINE_VERSION_SUPPORT
			else if(xdb_dev[XDB_DEVICE_ROLLBACK].p_info->handle != xdb_dev[XDB_DEVICE_PRIMARY].p_info->handle)
			{
				/* CQ776934 synch rollback database only if it is on a different device */
				status = ROLL_SynchRollbackRecords(tbl);
				XERR_OK_GO (status);
				status = TBL_CheckTimeout();
				XERR_OK_GO (status);
			}
		#endif

	}


	/*deleting previous engine backup file and all older than
	previous engine files*/
	status = TBL_DeletePreviousEnginesObsoleteFiles(tbl);
	XERR_OK_GO(status);

	XERR_OK_GO (status);
	/* verify that timeout didn't pass */
	status = TBL_CheckTimeout();
	XERR_OK_GO (status);

	/* updated data from header */
	tbl->reverse = I2XBOOL(header.endian != 0x12345678);
	tbl->schema = header.schema;
	tbl->base_offset = header.base_offset;


	XDEBUG_ASSERT (TBL_MAX_RECORD_LEN >= (tbl->primary_len + tbl->secondary_len));

	/* allocate memory for primary data, secondary data, and info about records */

	tbl->primary_data	= (XCHAR *)DBPORT_Calloc( tbl->primary_len, tbl->init->max_records);
	tbl->records		= (TBL_RECORD *)DBPORT_Calloc(sizeof(TBL_RECORD), tbl->init->max_records);

	XDEBUG_ASSERT(tbl->primary_data && tbl->records);

	/* Calculate length of record in disk and allocate read/write buffer. */
	if (!status) {
		tbl->disk_primary_len = header.disk_primary_len;
		tbl->disk_secondary_len = header.disk_secondary_len;
		tbl->read_write_buffer_len = (XUSHORT)tbl->disk_primary_len + tbl->disk_secondary_len + (XUSHORT)TblFileMemAlignMask;
		tbl->pRead_write_buffer = DBPORT_Calloc(tbl->read_write_buffer_len, 1);

		if (tbl->pRead_write_buffer == XNULL) {
			XDEBUG_ASSERT_ZERO ("Failed to allocate tbl->pRead_write_buffer");
			status = XDB_ERR_MALLOC_FAILED;
		}
	}
	/* initialize a cache for cached secondary data */

	cache_init.callback = (CACHE_SWAPOUTCALLBACK) CacheSwapoutCallback;

	cache_init.flags	= CACHE_FLAGS_LRU;
	cache_init.num_recs = tbl->init->max_secondary_cached;
	if(tbl->TertiaryCacheEnable)
	cache_init.rec_len	= tbl->secondary_len - tbl->tertiary_len;
	else
	cache_init.rec_len	= tbl->secondary_len;

	cache_init.user_data = tbl;

	cache_init.flush_callback   = (CACHE_FLUSHCALLBACK) CacheFlushCallback;
	cache_init.num_records_left = tbl->init->max_secondary_cached * TBL_CFG_WATERMARK_PRECENTAGE / 100;

	if (!status)
		status = CACHE_Init( &(tbl->cache), &cache_init);

	/* allocate a list of client callbacks to be notified on TBL changes */
	if((!status)&&(tbl->TertiaryCacheEnable)){
		XDEBUG_LOW_REPORT_0(0u," tertiary data is enabled and set the memory");
		tbl->tertiary_record	= (TBL_TERTIARY_RECORD *)DBPORT_Calloc( sizeof(TBL_TERTIARY_RECORD), 1);
		XDEBUG_ASSERT(tbl->tertiary_record);
		tbl->tertiary_record->is_dirty = XFALSE;
		tbl->tertiary_record->cached_rec_num = 0;
		if(tbl->tertiary_record!=NULL){
		tbl->tertiary_record->tertiary_data = (XCHAR*)DBPORT_Calloc(tbl->tertiary_len,tbl->init->max_tertiary_cached);
		XDEBUG_ASSERT(tbl->tertiary_record->tertiary_data);
		}
	}
	tbl->callbacks = (TBL_CALLBACK *)DBPORT_Calloc(sizeof(TBL_CALLBACK), tbl->init->max_clients);
	tbl->userdatas = (void **)DBPORT_Calloc(sizeof(void *), tbl->init->max_records);

	XDEBUG_ASSERT(tbl->callbacks && tbl->userdatas);

	/* !!! need to deal with existing but incomplete or corrupted */


	/* load the primary records into RAM */

	if (!status)
		status = PrimaryLoad(tbl);

	/* allocate and create a free list, also compute number of allocated recs */

	if (!status) {
		tbl->free_list = (XUSHORT *)DBPORT_Calloc(sizeof(XUSHORT), tbl->init->max_records);
		tbl->first_free = TBL_EOL;
		for (i=0; i<tbl->init->max_records && !status; i++) {
			status = TBL_IsAlloc(tbl, i, &is_alloc);
			if (!is_alloc) {
				tbl->free_list[i] = tbl->first_free;
				tbl->first_free = i;
			} else {
				tbl->num_recs++;
			}
		}
	}

	/* finally, if there's a sequence property, find the greatest value */

	if (tbl->seq_prop) {
		for (i=0; i<tbl->init->max_records && !status; i++) {
			status = TBL_IsAlloc(tbl, i, &is_alloc);
			if (!status && is_alloc) {
				status = GetSetProp(tbl, i, tbl->seq_prop, 0, &seq, 1, XFALSE);
				if (!status)
					tbl->max_sequence = XMAX(tbl->max_sequence, seq);
			}
		}
	}

    /*To be under feature define for Transcoding*/
    if ((tbl->max_sequence == 0) && (tbl->init->typeOfDb== XDB_TYPE_CHILD))
    {

       max_seq = (unsigned long)tbl->db_id;
       tbl->max_sequence = max_seq<<28;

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
	TblUpdateTimeout();
	return (status);
}

static XSTATUS DeleteFileFromAllDevices(char* fn)
{
	XDEBUG_DEFINE_FUNC(DeleteBackupFileFromAllDevices)
	XBOOL	isExist = XFALSE;
	XSTATUS	status = X_OK;
	XDB_DEVICE_TYPE dev_type;

	for(dev_type = XDB_DEVICE_UNDEF; dev_type < XDB_DEVICE_LAST; dev_type++){
		if(xdb_dev[dev_type].type != XDB_DEVICE_UNDEF){
			DBPORT_FileIsExist(fn, dev_type, &isExist);
			if(isExist){
				DBPORT_FileDelete(fn, dev_type);
			}
		}
	}
	return status;
}

static XSTATUS TBL_DeletePreviousEnginesObsoleteFiles(TBL *tbl)
{
	XDEBUG_DEFINE_FUNC(TBL_DeletePreviousEnginesObsoleteFiles)
	XSTATUS status = X_OK;
	XUSHORT	nVersionID;
	char pXdbFileName[TBL_MAX_NAME];

	XDEBUG_LOW_REPORT_0(0u, "started");

#ifdef XDB_PREVIOUS_ENGINE_VERSION_SUPPORT
		nVersionID = XDB_PREVIOUS_ENGINE_VERSION - 1;
		TBL_GetBackupFileName((char *)tbl->init->filename, XDB_PREVIOUS_ENGINE_VERSION, pXdbFileName);
		status = DeleteFileFromAllDevices(pXdbFileName);
		XERR_OK_GO(status);

#else
		/*Delete  the previous engine version files, if any*/
		nVersionID = TBL_ENGINE_VERSION - 1;
#endif


	for(; nVersionID > XDB_UNSUPPORTED_VERSION; nVersionID--)
	{
		TBL_GetBackupFileName((char *)tbl->init->filename, nVersionID, pXdbFileName);
		status = DeleteFileFromAllDevices(pXdbFileName);
		XERR_OK_GO(status);
		TBL_GetFileName((char *)tbl->init->filename, nVersionID, pXdbFileName);
		status = DeleteFileFromAllDevices(pXdbFileName);
		XERR_OK_GO(status);
	}

	XDEBUG_EXIT_POINT
		return status;
}


#ifdef XTVSER_FEATURE_SAFE_REMOVAL
XSTATUS TBL_StopDeviceActivity(TBL *tbl)

{


	XDEBUG_DEFINE_FUNC(TBL_StopDeviceActivity)
	int i =0;
	XSTATUS 			status = X_OK;

	XDEBUG_ASSERT (tbl);


	if (tbl->file_handle != DBPORT_FILE_HANDLE_ILLEGAL) {
		status = DBPORT_FileClose(tbl->file_handle, XDB_DEVICE_PRIMARY);
		tbl->file_handle = DBPORT_FILE_HANDLE_ILLEGAL;
		XERR_OK_GO(status);
	}


	if (tbl->backup_file_handle != DBPORT_FILE_HANDLE_ILLEGAL) {
		status = DBPORT_FileClose(tbl->backup_file_handle, XDB_DEVICE_BACKUP);
		tbl->backup_file_handle = DBPORT_FILE_HANDLE_ILLEGAL;
		XERR_OK_GO(status);
	}




    XDEBUG_EXIT_POINT
    return status;


}
#endif


XSTATUS TBL_Term(
	TBL *tbl
)
{
	XDEBUG_DEFINE_FUNC(TBL_Term)
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
	int i =0;
#endif
	XSTATUS				status = X_OK;

    XDEBUG_ASSERT (tbl);

	if (tbl->file_handle != DBPORT_FILE_HANDLE_ILLEGAL) {
		status = DBPORT_FileClose(tbl->file_handle, XDB_DEVICE_PRIMARY);
		tbl->file_handle = DBPORT_FILE_HANDLE_ILLEGAL;

#ifdef XTVSER_SUPPORT_UNSAFE_REMOVAL_NO_REBOOT
		/*XTVFS can return error because of unavailability of hard disk.Ignore the error here*/
		status = X_OK;
#endif

		XERR_OK_GO(status);
	}

	if (tbl->backup_file_handle != DBPORT_FILE_HANDLE_ILLEGAL) {
		status = DBPORT_FileClose(tbl->backup_file_handle, XDB_DEVICE_BACKUP);
		tbl->backup_file_handle = DBPORT_FILE_HANDLE_ILLEGAL;
#ifdef XTVSER_SUPPORT_UNSAFE_REMOVAL_NO_REBOOT
		/*XTVFS can return error because of unavailability of hard disk.Ignore the error here*/
		status = X_OK;
#endif
		XERR_OK_GO(status);
	}

#ifdef XDB_PREVIOUS_ENGINE_VERSION_SUPPORT
	if (tbl->prev_version_file_handle != DBPORT_FILE_HANDLE_ILLEGAL)
	{
		status = DBPORT_FileClose(tbl->prev_version_file_handle,XDB_DEVICE_ROLLBACK);
		tbl->prev_version_file_handle = DBPORT_FILE_HANDLE_ILLEGAL;
#ifdef XTVSER_SUPPORT_UNSAFE_REMOVAL_NO_REBOOT
		/*XTVFS can return error because of unavailability of hard disk.Ignore the error here*/
		status = X_OK;
#endif
		XERR_OK_GO(status);
	}
#endif

#ifdef XTVSER_FEATURE_SAFE_REMOVAL
	/*Freeing all the memory allocated for tbl*/

	if (tbl->pRead_write_buffer != XNULL){
		DBPORT_Free(tbl->pRead_write_buffer);

	}

	if (tbl->primary_data != XNULL){
		DBPORT_Free(tbl->primary_data);
	}
	if (tbl->records != XNULL){
		DBPORT_Free(tbl->records);

	}

	if (tbl->backup_dirty_recs != XNULL){
		DBPORT_Free(tbl->backup_dirty_recs);
	}


#ifdef XDB_PREVIOUS_ENGINE_VERSION_SUPPORT
	if (tbl->prev_ver_dirty_recs != XNULL){
		DBPORT_Free(tbl->prev_ver_dirty_recs);
	}

#endif


	if (tbl->free_list != XNULL){
		DBPORT_Free(tbl->free_list);

	}
	if (tbl->default_rec != XNULL){
		DBPORT_Free(tbl->default_rec);

	}


	for (i = 0; i <= tbl->max_feature_id;  i++){
		if(tbl->prop_privs[i].from <= tbl->prop_privs[i].to){
			if(tbl->prop_privs[i].prop_priv != XNULL){
				DBPORT_Free(tbl->prop_privs[i].prop_priv);
    		}
		}
	}

	if (tbl->prop_privs != XNULL){
		DBPORT_Free(tbl->prop_privs);
	}

	if (tbl->callbacks != XNULL){

		DBPORT_Free(tbl->callbacks);

	}

	if (tbl->userdatas != XNULL){

        DBPORT_Free(tbl->userdatas);

	}

	CACHE_Term(tbl->cache);

	DBPORT_Free(tbl->cache);
#endif

	if(tbl->TertiaryCacheEnable){
		if(tbl->tertiary_record->tertiary_data!=NULL){
			DBPORT_Free(tbl->tertiary_record->tertiary_data);
		}
		if(tbl->tertiary_record != NULL){
			DBPORT_Free(tbl->tertiary_record);
		}
	}
	XDEBUG_EXIT_POINT
	return status;
}

XSTATUS TBL_IsPropSet
(
	TBL				*tbl,
	XUSHORT			recnum,
	XULONG			prop_num,
	XBOOL			*alloc
)
{
	XDEBUG_DEFINE_FUNC(TBL_IsPropSet)

	XSTATUS stat = X_OK;
	XUCHAR feature_id	= (XUCHAR)XDB_PROP_FEATURE_ID(prop_num);

	XDEBUG_ASSERT (tbl && alloc);
	XDEBUG_ASSERT (recnum < tbl->init->max_records);
	if(feature_id == OLD_PROPS_FEATURE_ID){
		stat = PropBit(tbl, recnum, prop_num, alloc, XFALSE, XFALSE);
	}
	else{
		XDB_PROP_PRIV *prop_priv;
		stat = TBL_GetPropPriv(tbl, prop_num, &prop_priv);
		if(stat == X_OK){
			stat = PropBit(tbl, recnum, tbl->props_delta + prop_priv->prop_seq_id, alloc, XFALSE, XFALSE);
		}
	}
	return stat;
}

XSTATUS TBL_GetPropInfo(
	TBL				*tbl,
	XULONG			prop_id,
	XUSHORT			*prop_max_len,
	XDB_PROP_FLAGS	*prop_flags
)
{
	XSTATUS			status = X_OK;
	XDB_PROP_PRIV	*prop_priv;

	TBL_GetPropPriv(tbl, prop_id, &prop_priv);

	/* may be getting info on an enum that was not actually used */

	if (!prop_priv->prop) {
		*prop_flags   = XDB_PROP_UNDEF;
		*prop_max_len = 0;
		status = X_ERROR;
	}
	else {
		*prop_flags   = (XDB_PROP_FLAGS)(prop_priv->prop->flags);
		*prop_max_len = prop_priv->prop->maxlen;
	}

	return status;
}

XSTATUS _TBL_Duplicate
(
	TBL			*tbl,
	XUSHORT		recnum,
	XUSHORT		*new_recnum
)
{
	XDEBUG_DEFINE_FUNC(_TBL_Duplicate)

	XSTATUS			status;
	XULONG			seq;
	XCHAR			*src, *dest;
	CACHE_HANDLE	src_h, dest_h;

	// The algorithm assumes cache space for at least 2 items

	XDEBUG_ASSERT (tbl->init->max_secondary_cached > 1);

	status = TBL_AllocRec(tbl, new_recnum);

	// remember the sequence if any

	if (!status) {
		if (tbl->seq_prop) {
			status = GetSetProp(tbl, (*new_recnum), tbl->seq_prop, 0, &seq, 1, XFALSE);
		}
	}

	// copy over all primary properties

	if (!status) {
		src  = tbl->primary_data + recnum * (tbl->primary_len);
		dest = tbl->primary_data + (*new_recnum) * (tbl->primary_len);
		memcpy(dest, src, tbl->primary_len);
	}

	// copy over all secondary properties

	if (!status)
		status = CacheGetHandle( tbl, recnum, &src_h, XFALSE );

	if (!status)
		status = CACHE_GetPtr(tbl->cache, src_h, &src);

	if (!status)
		status = CacheGetHandle( tbl, (*new_recnum), &dest_h, XFALSE);

	if (!status)
		status = CACHE_GetPtr(tbl->cache, dest_h, &dest);

	if (!status)
		memcpy(dest, src, tbl->secondary_len);

	if (!status)
		status = CACHE_SetDirty(tbl->cache, dest_h, XTRUE);

	// restore the sequence if any

	if (!status) {
		if (tbl->seq_prop) {
			status = GetSetProp(tbl, recnum, tbl->seq_prop, 0, &seq, 1, XTRUE);
		}
	}

	return (status);
}

XSTATUS TBL_GetSetProp
(
	TBL			*tbl,
	XUSHORT		recnum,
	XULONG		prop_id,
	XUSHORT		idx,		// start index within prop to set
	void		*data,		// values to set
	XUSHORT		len,		// number of values
	XBOOL		set			// TRUE=set, FALSE=get
)
{
	XDEBUG_DEFINE_FUNC(TBL_GetSetProp)

	XDB_PROP_PRIV	*prop_priv;
	XBOOL			is_set;
	XSTATUS			status = X_OK;

	XDEBUG_ASSERT (tbl);
	XDEBUG_ASSERT (recnum < tbl->init->max_records);

	TBL_GetPropPriv(tbl, prop_id, &prop_priv);

	/*Don't allow setting of special type properties*/

	XDEBUG_ASSERT ( (!set) || (!XDB_PROP_FLAGS_IS_SPECIAL(prop_priv->prop->flags)) );

	/* Don't allow setting of "empty" property (data=XNULL)
	 except of data property (not sring with maxlen > 1) with actually len=0.
     In this case we actually don't set anything and return X_OK */

	if (data == XNULL) {
		if (  !(set && (len == 0) && (prop_priv->prop->flags != XDB_PROP_STRING) &&
			(prop_priv->prop->maxlen > 1))   ){
             XDEBUG_ASSERT (data);    /* moved down from XDB layer */
		}
		else
             return (X_OK);
    }

    // Don't allow getting of uninitialized properties except SEQ_PROP
	// (for backward compatibility)
	if (!set && !(prop_priv->prop->flags & XDB_PROP_SEQ)) {  // get, except SEQ_PROP
		status = TBL_IsPropSet (tbl, recnum, prop_priv->prop->id ,&is_set);
		if (!is_set && !status) {
			//return zero value and error status
			status = X_UNINITIALIZED;
			memset (data, 0, len * PropTypeSize(prop_priv->prop));
        }
    }

    if (!status)
	status = GetSetProp(tbl, recnum, prop_priv, idx, data, len, set);

	// For set: do client callbacks too

    if ( set && !status )
	status = NotifyClients( tbl, recnum );

	return (status);
}

XSTATUS TBL_AddClient
(
	TBL			*tbl,
	void		*userdata,
	TBL_CALLBACK cb
)
{
	XDEBUG_DEFINE_FUNC(TBL_AddClient)

	XSTATUS status = X_ERROR;
	int		i;

	for (i=0; i<tbl->init->max_clients; i++) {
		if (tbl->callbacks[i]==XNULL) {
			tbl->callbacks[i]=cb;
			tbl->userdatas[i]=userdata;
			status = X_OK;
			break;
		}
	}

	XDEBUG_ASSERT (status == X_OK);

	return (status);
}

XSTATUS TBL_AllocRec
(
	TBL			*tbl,
	XUSHORT		*recnum
)
{
	XDEBUG_DEFINE_FUNC(TBL_AllocRec)

	XSTATUS status = X_OK;
	XBOOL	found = XTRUE;
	XUSHORT	rec_alloc_bit;
	XULONG	nullmap[(TBL_MAX_PROPS+1)/32];
	CACHE_HANDLE	handle;
	TBL_RECORD *record = XNULL;

	XDEBUG_ASSERT (tbl && recnum);


	XDEBUG_LOW_REPORT_1(0u, "Null map size = %d", (TBL_MAX_PROPS+1)/32);

	// if the free list is empty, we can't find a free one
	if (tbl->first_free == TBL_EOL)
		found = XFALSE;

	// get a record from the free list
	if (found) {

		*recnum = tbl->first_free;
		tbl->first_free = tbl->free_list[*recnum];

		//setting the record flags and handle to be zero, as they might be
		//dirty since the last time we used them.
		record = tbl->records + *recnum;
		memset(record, 0, sizeof(TBL_RECORD));
		record->flags |= TBL_REC_ALLOC;
	}

	// re-initialize the nullmap_prop

	if (found && tbl->nullmap_prop) {

		if(!tbl->default_rec){
			memset(nullmap,0,sizeof(nullmap));
			status = GetSetProp(tbl, *recnum, tbl->nullmap_prop, 0, nullmap, PropLen(tbl->nullmap_prop->prop), XTRUE);
		}
		else{
			//copying the primary props from the default record
			status = SetPrimaryProps(tbl, *recnum);
		}
	}

	// if there is a sequence field for this table, set that first

	if (found && tbl->seq_prop) {

		if ( (XDB_PROP_BASE_TYPE((tbl->seq_prop)->prop) == XDB_PROP_USHORT) &&
			 (tbl->max_sequence == MAX_XUSHORT_VAL) )
		{

           		tbl->max_sequence = 0;
		}
		else
        {

			/*Currently restricting the max progid supported by jopa to MAX_PROGID_28BIT to maintain unique program id's across
			jopa and transcode db.*/
            if ((tbl->max_sequence == MAX_SEQNUM_28BIT) &&
                (tbl->init->typeOfDb == XDB_TYPE_PARENT ))

            {
            	tbl->max_sequence = 0;

            }
            else if ((tbl->max_sequence == (XULONG)(0x0FFFFFFF |(((XULONG)tbl->db_id)<<28))) &&
                (tbl->init->typeOfDb == XDB_TYPE_CHILD ))
			{

      			tbl->max_sequence = ((XULONG)tbl->db_id)<<28;

            }
            else
			{
		   		tbl->max_sequence++;
            }



		}
		/*SABITHA	 for ppvr db , do not generate the program id here*/
		/*TODO : MAKE sure that entries internally added by xtv also has a program id*/
		/*for entries added by xtv, make sure that program id is set from catalog level*/
		/*For all databases other than jopa,signup  xdb will continue to generate the program ids*/

#ifdef XTVSER_FEATURE_EMD_SUPPORT
		if ( (strcmp(tbl->init->filename,"Jopa") !=0 ) &&
                       (strcmp(tbl->init->filename,"signup.dbf") !=0 ) &&
                       (strcmp(tbl->init->filename,"trans") !=0 ))
		{
			/* code */
		status = GetSetProp(tbl, *recnum, tbl->seq_prop, 0, &(tbl->max_sequence), 1, XTRUE);
			/* code */
	}
#else
			status = GetSetProp(tbl, *recnum, tbl->seq_prop, 0, &(tbl->max_sequence), 1, XTRUE);

#endif
	}

	// finally, set the record allocation bit, increase the count and notify clients

	if (found) {

			// use a bit beyond max_prop to indicate record allocated
			rec_alloc_bit = REC_ALLOC_BIT(tbl);
			status = PropBit (tbl, *recnum, rec_alloc_bit, XNULL, XTRUE, XFALSE);

		// update the count of allocated records
		tbl->num_recs++;
		status = NotifyClients( tbl, *recnum );
	}

	if (!found){
		status = X_ERROR;
	}

	// if no disk power, force a null cache entry so disk won't be accessed
	if (!status /* && !tbl->no_disk_power */){
		status = CacheGetHandle (tbl, *recnum, &handle, XTRUE);
		record->flags &= (~TBL_REC_ALLOC);
	}
	if ((!status)&&(tbl->TertiaryCacheEnable)){
		status = CACHE_GetTertiaryCahe (tbl, *recnum,XTRUE);
		XDEBUG_LOW_REPORT_0(0u,"cache add from alloc");
		record->flags &= (~TBL_REC_ALLOC);

	}

	return (status);
}

XSTATUS TBL_CopyRec(
	TBL			*tbl,
	XUSHORT		src_recnum,
	XUSHORT		dst_recnum
	)
{
	XDEBUG_DEFINE_FUNC(TBL_CopyRec)

	XSTATUS			status = X_OK;
	CACHE_HANDLE	src_handle;
	CACHE_HANDLE	dst_handle;
	TBL_RECORD		*dst_record = XNULL;
	XCHAR			*src_cache_data;
	XCHAR			*dst_cache_data;
	XULONG			src_offset;
	XULONG			dst_offset;
	XBOOL			src_is_alloc;
	XBOOL			dst_is_alloc;
	XULONG			dst_sequence;

	XDEBUG_ASSERT (src_recnum < tbl->init->max_records && dst_recnum < tbl->init->max_records);

	status = TBL_IsAlloc(tbl, src_recnum, &src_is_alloc);
	if(status == X_OK){
		status = TBL_IsAlloc(tbl, dst_recnum, &dst_is_alloc);
	}

	XDEBUG_ASSERT (dst_is_alloc && src_is_alloc);
	if(!dst_is_alloc || !src_is_alloc)
		status = X_ERROR;

	if(status == X_OK){
		dst_record		= tbl->records + dst_recnum;

		// copying the primary fields

		src_offset = (XULONG)tbl->primary_len * src_recnum;
		dst_offset = (XULONG)tbl->primary_len * dst_recnum;


		if (tbl->seq_prop) {
			status = GetSetProp(tbl, dst_recnum, tbl->seq_prop, 0, &dst_sequence, 1, XFALSE);
		}
	}

	if(status == X_OK){
		memcpy (tbl->primary_data + dst_offset, tbl->primary_data + src_offset, tbl->primary_len);
		if (tbl->seq_prop) {
			status = GetSetProp(tbl, dst_recnum, tbl->seq_prop, 0, &dst_sequence, 1, XTRUE);
		}
	}

	// copying the secondary fields

	(void)DBUTIL_GetSem(DBUTIL_DATASEM);

	if(status == X_OK){
		status = CacheGetHandle(tbl, src_recnum, &src_handle, XFALSE);
	}
	if(status == X_OK){
		status = CacheGetHandle(tbl, dst_recnum, &dst_handle, XFALSE);
	}
	if(status == X_OK){
		status = CACHE_GetPtr(tbl->cache, src_handle, &src_cache_data);
	}
	if(status == X_OK){
		status = CACHE_GetPtr(tbl->cache, dst_handle, &dst_cache_data);
	}

	if(status == X_OK){
		memcpy(dst_cache_data, src_cache_data, tbl->secondary_len);
	}

	if(status == X_OK){
		status = CACHE_SetDirty(tbl->cache, dst_handle, XTRUE);
	}

	if(status == X_OK){
		dst_record->flags |= TBL_REC_DIRTY;
		tbl->is_dirty = XTRUE;
	}

	(void)DBUTIL_ReleaseSem(DBUTIL_DATASEM);

	return (status);
}

XSTATUS TBL_FreeRec
(
	TBL			*tbl,
	XUSHORT		recnum
)
{
	XDEBUG_DEFINE_FUNC(TBL_FreeRec)

	XSTATUS status;
	XUSHORT	rec_alloc_bit;
	XBOOL	is_alloc;
	TBL_RECORD *record;

	status = TBL_IsAlloc(tbl, recnum, &is_alloc);
	XDEBUG_ASSERT (!status && is_alloc);

	tbl->num_recs--;

		// use a bit beyond max_prop to indicate record allocated
		rec_alloc_bit = REC_ALLOC_BIT(tbl);
		status = PropBit (tbl, recnum, rec_alloc_bit, XNULL, XFALSE, XTRUE);


	// add it to the free list
	//!! adding to the start of the free list could expose bugs
	// where a new record is confused with an old one.
	// not sure if this is good or bad??

	tbl->free_list[recnum] = tbl->first_free;
	tbl->first_free = recnum;

	if (!status)
		status = NotifyClients( tbl, recnum );

	if (!status){
		record = tbl->records + recnum;
		if(record->flags & TBL_REC_CACHED)
			status = CACHE_Remove(tbl->cache, record->cache_handle);
	}

	return (status);
}

#ifdef XTVSER_FEATURE_EMD_SUPPORT

XSTATUS TBL_SetEmdUpdateFlag
(
	TBL				*tbl,
	XUSHORT			recnum
)
{
	XSTATUS			status = X_OK;
	TBL_RECORD		*record;
	record = tbl->records + recnum;

	if (!(record->flags & TBL_REC_EMD_UPDATE)) {
		record->flags |= TBL_REC_EMD_UPDATE ;
	}

	return (status);
}

#endif

XSTATUS TBL_GetNumRecords(
	TBL			*tbl,
	XUSHORT		*num
)
{
	XDEBUG_DEFINE_FUNC(TBL_GetNumRecords)

	XSTATUS status = X_OK;

	XDEBUG_ASSERT (tbl && num);
	*num = tbl->num_recs;

	return (status);
}


XSTATUS TBL_GetMaxRecords(
	TBL			*tbl,
	XUSHORT		*num
)
{
	XDEBUG_DEFINE_FUNC(TBL_GetMaxRecords)

	XSTATUS status = X_OK;

	XDEBUG_ASSERT (tbl && num);
	*num = tbl->init->max_records;

	return (status);
}

/*==========================================================================*/
XSTATUS TBL_IsRecovered(
	TBL			*tbl,
	XBOOL		*pIs_recovered
)
{
	XDEBUG_DEFINE_FUNC(TBL_IsRecovered)

	XSTATUS status = XSTATUS_OK;

	XDEBUG_ASSERT (tbl && pIs_recovered);
	*pIs_recovered = tbl->is_recovered;

	return (status);
}

/*==========================================================================*/
XSTATUS TBL_IsAlloc(
	TBL			*tbl,
	XUSHORT		recnum,
	XBOOL		*alloc
)
{
	XDEBUG_DEFINE_FUNC(TBL_IsAlloc)

	XSTATUS status = X_OK;
	XUSHORT	rec_alloc_bit;

	XDEBUG_ASSERT (tbl && alloc);
	XDEBUG_ASSERT (recnum < tbl->init->max_records);

		// use a bit beyond max_prop to indicate record allocated
		// and see if that bit is set

		rec_alloc_bit = REC_ALLOC_BIT(tbl);
		status = PropBit (tbl, recnum, rec_alloc_bit, alloc, XFALSE, XFALSE);

	return (status);
}

XSTATUS TBL_GetInit(
	TBL			*tbl,
	TBL_INIT	**init
)
{
	XDEBUG_DEFINE_FUNC(TBL_GetInit)

	XSTATUS status = X_OK;

	XDEBUG_ASSERT (tbl && init);

	*init = tbl->init;

	return (status);
}


XSTATUS TBL_GetSetNumProp(
	TBL			*tbl,
	XUSHORT		recnum,
	XULONG		prop_id,
	XUSHORT		idx,
	XULONG		*data,
	XBOOL		set
)
{
	XDEBUG_DEFINE_FUNC(TBL_GetSetNumProp)

	XSTATUS			status = X_OK;
	XDB_PROP		*prop;
	XDB_PROP_PRIV	*prop_priv;
	XCHAR			ch;
	XSHORT			sh;

	XDEBUG_ASSERT (recnum < tbl->init->max_records);
	XDEBUG_ASSERT (data);

	TBL_GetPropPriv(tbl, prop_id, &prop_priv);
	prop		= prop_priv->prop;

	switch (XDB_PROP_BASE_TYPE(prop)) {

		case XDB_PROP_CHAR:
			XDEBUG_ASSERT (!(prop->flags & XDB_PROP_STRING));
			ch = (XCHAR)(*data);
			status = TBL_GetSetProp(tbl, recnum, prop_id, idx, &ch, 1, set);
			*data = ch;
			break;

		case XDB_PROP_UCHAR:
			XDEBUG_ASSERT (!(prop->flags & XDB_PROP_STRING));
			ch = (XUCHAR)(*data);
			status = TBL_GetSetProp(tbl, recnum, prop_id, idx, &ch, 1, set);
			*data = (XUCHAR)ch;
			break;

		case XDB_PROP_SHORT:
			if (set) {
				sh = (XSHORT)(*data);
				FixShort(tbl->reverse, (XUSHORT *)&sh);
			}
			status = TBL_GetSetProp(tbl, recnum, prop_id, idx, &sh, 1, set);
			if (!set) {
				FixShort(tbl->reverse,(XUSHORT *)&sh);
				*data = sh;
			}
			break;

		case XDB_PROP_USHORT:
			if (set) {
				sh = (XUSHORT)(*data);
				FixShort(tbl->reverse, (XUSHORT *)&sh);
			}
			status = TBL_GetSetProp(tbl, recnum, prop_id, idx, &sh, 1, set);
			if (!set) {
				FixShort(tbl->reverse, (XUSHORT *)&sh);
				*data = (XUSHORT)sh;
			}
			break;

		case XDB_PROP_LONG:
		case XDB_PROP_ULONG:
			if (set)
				FixLong(tbl->reverse, data);
			status = TBL_GetSetProp(tbl, recnum, prop_id, idx, data, 1, set);
			if (!set)
				FixLong(tbl->reverse, data);
			break;
	}

	return (status);
}

XSTATUS TBL_GetSetStringProp(
	TBL			*tbl,
	XUSHORT		recnum,
	XULONG		prop_id,
	XCHAR		*data,
	XBOOL		set
)
{
	XDEBUG_DEFINE_FUNC(TBL_GetSetStringProp)

	XSTATUS			status = X_OK;
	XDB_PROP		*prop;
	XDB_PROP_PRIV	*prop_priv;

	XDEBUG_ASSERT (recnum < tbl->init->max_records);
	XDEBUG_ASSERT (data);

	TBL_GetPropPriv(tbl, prop_id, &prop_priv);
	prop		= prop_priv->prop;

	switch (XDB_PROP_BASE_TYPE(prop)) {

		case XDB_PROP_CHAR:
		case XDB_PROP_UCHAR:
			status = TBL_GetSetProp(tbl, recnum, prop_id, 0, data, 0, set);
			break;

		default:
			XDEBUG_ASSERT (XFALSE);
			break;
	}

	return (status);
}

static XSTATUS TblSetPowerNeeds(XBOOL is_prim_pow_state_on, XBOOL is_backup_pow_state_on, XBOOL is_rollback_pow_state_on,
						 XBOOL is_power_needed)
{
	XSTATUS stat= X_OK;
	if(is_power_needed == XTRUE){
		if(is_prim_pow_state_on == XTRUE){
			DBPOWER_ON(XDB_DEVICE_PRIMARY)
		}
		if(is_backup_pow_state_on == XTRUE){
			DBPOWER_ON(XDB_DEVICE_BACKUP)
		}

#ifdef XDB_PREVIOUS_ENGINE_VERSION_SUPPORT
		if(is_rollback_pow_state_on == XTRUE){
			DBPOWER_ON(XDB_DEVICE_ROLLBACK)
		}
#endif

	}
	else{
		if(is_prim_pow_state_on == XTRUE){
			DBPOWER_RESTORE(XDB_DEVICE_PRIMARY)
		}
		if(is_backup_pow_state_on == XTRUE){
			DBPOWER_RESTORE(XDB_DEVICE_BACKUP)
		}

#ifdef XDB_PREVIOUS_ENGINE_VERSION_SUPPORT
		if(is_rollback_pow_state_on == XTRUE){
			DBPOWER_RESTORE(XDB_DEVICE_ROLLBACK)
		}
#endif

	}

	return stat;
}

XSTATUS TBL_Flush(
	TBL			*tbl
)
{
	XDEBUG_DEFINE_FUNC(TBL_Flush)

	XSTATUS	status = X_OK;
	XUSHORT	i;
	XBOOL is_prim_pow_state_on = XFALSE;
	XBOOL is_backup_pow_state_on = XFALSE;
	XBOOL is_rollback_pow_state_on = XFALSE;

	XDEBUG_ASSERT (tbl);

	// write out all dirty records

	if (tbl->is_dirty) {
		is_prim_pow_state_on = DbPowerIsPowerOn(PRIMARY_DEVICE_HANDLE);
		if((TblIsUseBackup == XTRUE) && (tbl->init->is_use_backup == XTRUE)) {
			is_backup_pow_state_on = DbPowerIsPowerOn(BACKUP_DEVICE_HANDLE);
		}
#ifdef XDB_PREVIOUS_ENGINE_VERSION_SUPPORT
		is_rollback_pow_state_on = DbPowerIsPowerOn(ROLLBACK_DEVICE_HANDLE);
#endif
		/*SABITHA :no need to add return values to TblSetPowerNeeds() ,rely on the is_prim_pow_state_on */
		TblSetPowerNeeds(is_prim_pow_state_on, is_backup_pow_state_on, is_rollback_pow_state_on, XTRUE);
        if((status == X_OK) && (is_prim_pow_state_on == XTRUE)){

            /* Reset the size of update list to 0 */
            UpdateListSize =0;

            for (i=0; i<tbl->init->max_records; i++) {

                /* Do a sync between dataprovider and xdb */
                (void)TBL_Flush_UpdateDP(tbl,i);
                RecordWrite(tbl, i, is_backup_pow_state_on, is_rollback_pow_state_on);
            }
            /*Not required to capture the error of DBPORT_FileFlush here*/
            DBPORT_FileFlush(tbl->file_handle, XDB_DEVICE_PRIMARY);

            UpdateDPOnFlushCompletion(tbl);

            /* Do the updates to DP */

            if ((tbl->backup_file_handle != DBPORT_FILE_HANDLE_ILLEGAL)
                    &&(TblIsUseBackup == XTRUE) && (tbl->init->is_use_backup == XTRUE)
                    && (is_backup_pow_state_on == XTRUE)) {
                /*UNSAFE REMOVAL: Not required to handle the return value of DBPORT_FileFlush .*/
                DBPORT_FileFlush(tbl->backup_file_handle, XDB_DEVICE_BACKUP);
            }

#ifdef XDB_PREVIOUS_ENGINE_VERSION_SUPPORT
            if((tbl->prev_version_file_handle != DBPORT_FILE_HANDLE_ILLEGAL) && (is_rollback_pow_state_on == XTRUE))
            {
                DBPORT_FileFlush(tbl->prev_version_file_handle, XDB_DEVICE_ROLLBACK);
            }
#endif

#ifdef DEBUG
            XDEBUG_LOW_REPORT_1(0u, "AF@NDS TBL_Flush flushed \"%s\" to disk because table was dirty\n",tbl->init->filename);
#endif

            tbl->is_dirty = XFALSE;
        }
		TblSetPowerNeeds(is_prim_pow_state_on, is_backup_pow_state_on, is_rollback_pow_state_on, XFALSE);
	}

	return (status);
}

XCHAR *_TBL_GetPrimary(
	TBL			*tbl,
	XUSHORT		recnum,
	XULONG		prop_id
)
{
	XDEBUG_DEFINE_FUNC(_TBL_GetPrimary)

	XDB_PROP_PRIV	*prop_priv;
	XCHAR			*offset;

	XDEBUG_ASSERT (tbl);
	XDEBUG_ASSERT (recnum < tbl->init->max_records);

	TBL_GetPropPriv(tbl, prop_id, &prop_priv);

	XDEBUG_ASSERT(prop_priv->prop->flags & XDB_PROP_PRIMARY);

	offset = tbl->primary_data
			 + tbl->primary_len * recnum
			 + prop_priv->offset;

	return (offset);
}

XSTATUS _TBL_CompareData(
	TBL			*tbl,
	XCHAR		*data1,
	XCHAR		*data2,
	XULONG		prop_id,
	int			*result
)
{
	XDB_PROP_PRIV	*prop_priv;
	XDB_PROP		*prop;
	XSTATUS			status = X_OK;
	XCHAR			ch1, ch2;
	XSHORT			sh1, sh2;
	XLONG			l1,l2;
	int				res = 0;
	int				i;

	TBL_GetPropPriv(tbl, prop_id, &prop_priv);
	prop		= prop_priv->prop;

	switch (XDB_PROP_BASE_TYPE(prop)) {

		case XDB_PROP_CHAR:
			if (prop->flags & XDB_PROP_STRING) {
				res = strncmp((char *)data1, (char *)data2, prop->maxlen);
			} else {
				for (i=0; i<prop->maxlen && !res; i++) {
					memcpy(&ch1, data1++, 1);
					memcpy(&ch2, data2++, 1);
					res = ch1 - ch2;
				}
			}
			break;

		case XDB_PROP_UCHAR:
			for (i=0; i<prop->maxlen && !res; i++) {
				memcpy(&ch1, data1++, 1);
				memcpy(&ch2, data2++, 1);
				res = (XUCHAR)ch1 - (XUCHAR)ch2;
			}
			break;

		case XDB_PROP_SHORT:
			for (i=0; i<prop->maxlen && !res; i++) {
				memcpy(&sh1, data1, 2); data1+=2;
				memcpy(&sh2, data2, 2); data2+=2;
				res = sh1 - sh2;
			}
			break;

		case XDB_PROP_USHORT:
			for (i=0; i<prop->maxlen && !res; i++) {
				memcpy(&sh1, data1, 2); data1+=2;
				memcpy(&sh2, data2, 2); data2+=2;
				res = (XUSHORT)sh1 - (XUSHORT)sh2;
			}
			break;

		case XDB_PROP_LONG:
			for (i=0; i<prop->maxlen && !res; i++) {
				memcpy(&l1, data1, 4); data1+=4;
				memcpy(&l2, data2, 4); data2+=4;
				res = (int)(l1 - l2);
			}
			break;

		case XDB_PROP_ULONG:
			for (i=0; i<prop->maxlen && !res; i++) {
				memcpy(&l1, data1, 4); data1+=4;
				memcpy(&l2, data2, 4); data2+=4;
				if ((XULONG)l1 > (XULONG)l2) res = 1;
				else if ((XULONG)l2 > (XULONG)l1) res = -1;
			}
			break;
	}

	*result = (int)res;

	return (status);
}

void TBL_GetExtension(const XUSHORT nVersionID,
					  char *pExtension)
{
	if(nVersionID<3)
	{
		strncpy(pExtension, "dbf",XDB_MAX_EXTENSION_SIZE);
	}
	else if(nVersionID<0xF)
	{
		sprintf(pExtension,"db%x",nVersionID);
	}
	else
	{
		sprintf(pExtension,"d%x",nVersionID);
	}
}

/*===========================================================================*/
void TBL_GetFileName (const char *pFileName,
					  XUSHORT nVersionID,
					  char *pXdbFileName)
{
	XDEBUG_DEFINE_FUNC(TBL_GetFileName)

	char pMainName[XDB_MAX_FILE_NAME_SIZE];
	char pExtension[XDB_MAX_EXTENSION_SIZE];

	/* version above 256 are not supported in the file name creation */
	XDEBUG_ASSERT(nVersionID<0x100);

	if(nVersionID >0xFF)
	{
		strcpy(pXdbFileName,"");
	}
	/* until version 3 the version id does not enter the name of database */
	else if(nVersionID<3)
	{
		strncpy(pXdbFileName, pFileName, TBL_MAX_NAME);
	}
	else
	{
		if(TBL_GetMainName(pFileName, pMainName)==X_OK)
		{
			TBL_GetExtension(nVersionID, pExtension);
			sprintf(pXdbFileName, "%s.%s", pMainName, pExtension);
		}
		else
		{
			strcpy(pXdbFileName,"");
		}
	}
	return;
}

static XSTATUS TBL_GetMainName(const char *pFileName,
						char *pMainName)
{
	XDEBUG_DEFINE_FUNC(TBL_GetMainName)

	char* pPointPos=XNULL;
	int nFileNameSize = 0;

	pPointPos = strchr(pFileName,'.');

	if(pPointPos != XNULL)
	{
		nFileNameSize = pPointPos - pFileName;
	}
	else
	{
		nFileNameSize = strlen(pFileName);
	}

	/* File name size should be less than XDB_MAX_FILE_NAME_SIZE for one additional '\0' symbol*/
	if((nFileNameSize>0) && (nFileNameSize<XDB_MAX_FILE_NAME_SIZE))
	{
		strncpy(pMainName,pFileName,nFileNameSize);
		pMainName[nFileNameSize]='\0';
	}
	else
	{
		if(nFileNameSize>0)
			XDEBUG_ASSERT_ZERO("Unexpected filename size > XDB_MAX_FILE_NAME_SIZE!!!");
		else
		XDEBUG_ASSERT_ZERO("Unexpected filename size = 0!!!");
		strcpy(pMainName,"");
		return XDB_ERR_INVALID_PARAMS;
	}
	return X_OK;
}


static XSTATUS TBL_CreateOriginalName(const char *pFileName,
									  char *pXdbFileName)
{
	char pMainName[XDB_MAX_FILE_NAME_SIZE];
	char pExtension[XDB_MAX_EXTENSION_SIZE];

	if(TBL_GetMainName(pFileName, pMainName)==X_OK)
	{
		if(strcmp(pMainName,"JOPA")==0)
		{
			strcpy(pXdbFileName,pMainName);
		}
		else
		{
			TBL_GetExtension(2,pExtension);
			sprintf(pXdbFileName, "%s.%s", pMainName, pExtension);
		}
	}
	else
	{
		strcpy(pXdbFileName,"");
		return XDB_ERR_INVALID_PARAMS;
	}

	return X_OK;
}
/*===========================================================================*/
void TBL_GetBackupFileName (char *pFile_name, XUSHORT nVersionID, char *pBackup_file_name)
{
	char pXdbFileName[TBL_MAX_NAME];

	TBL_GetFileName(pFile_name, nVersionID, pXdbFileName);
	/* create backup file name */
	strncpy (pBackup_file_name + 1, pXdbFileName, TBL_MAX_NAME-1);
	pBackup_file_name[TBL_MAX_NAME-1]='\0';
	pBackup_file_name[0]='_';
}

/*===========================================================================*/
XSTATUS TBL_CheckTimeout(void)
{
	XDEBUG_DEFINE_FUNC(TBL_CheckTimeout)

	XSTATUS	status = XSTATUS_OK;
	XULONG 	current_ticks = 0;

	current_ticks = DBPORT_GetCurrentTicks();
	/* update elapsed ticks - support for roll-over (a single time) */
	if (current_ticks >= TblLastTickCount) {
		TblElapsedTicks += (current_ticks - TblLastTickCount);
	} else {
		TblElapsedTicks += ((0xFFFFFFFF - TblLastTickCount) + current_ticks);
	}
	TblLastTickCount = current_ticks;
	if ((TblTimeoutTicks!= XINIT_UNLIMITED_TIMEOUT) && (TblElapsedTicks > TblTimeoutTicks)) {
		XDEBUG_ERROR_1(0u, "TblTimeoutTicks = %d", TblTimeoutTicks);
		status = XDB_ERR_INIT_TIMEOUT;
	}

    XDEBUG_LOW_REPORT_3(0u, "ended. current_ticks = %d, TblElapsedTicks = %d, status = 0x%x", current_ticks, TblElapsedTicks, status);
	return status;
}

/*===========================================================================*/
XBOOL TBL_IsFile(TBL *tbl,char *pFile_name)
{
	XDEBUG_DEFINE_FUNC(TBL_IsFile)

	XBOOL result = XFALSE;
	char tbl_filename[32];
	char pXdbFileName[32];
	int i=0;

	XDEBUG_ASSERT (tbl);

	/* switch table file name to upper case for comparison */
	for ( i=0; i<32; i++) {
		tbl_filename[i]=toupper ((XUCHAR)tbl->init->filename[i]);
	}

	TBL_GetFileName(tbl_filename, TBL_ENGINE_VERSION, pXdbFileName);
	/* check if this is the same file and if the file is opened */
	if ((!strncmp (pXdbFileName, pFile_name, 32)) &&
		(tbl->file_handle != DBPORT_FILE_HANDLE_ILLEGAL)) {
		result = XTRUE;
	}
	return result;
}

/*===========================================================================*/
XSTATUS TBL_CheckTbl(char *pFile_name)
{
	XDEBUG_DEFINE_FUNC(TBL_CheckTbl)

	XSTATUS status = XSTATUS_OK;
	TBL					*tbl = XNULL;

	/* check this is not backup file */
	if (pFile_name[0] != '_') {
		/* create dummy tbl structure */
		tbl = (TBL *)DBPORT_Calloc(sizeof(TBL), 1);
		XERR_AB (tbl);
		tbl->is_recovered = XFALSE;
		tbl->file_handle = DBPORT_FILE_HANDLE_ILLEGAL;
		tbl->backup_file_handle = DBPORT_FILE_HANDLE_ILLEGAL;
		tbl->init = (TBL_INIT *)DBPORT_Calloc(sizeof(TBL_INIT), 1);
		XERR_AB (tbl->init);
		tbl->init->is_use_backup = XTRUE;
		status = TBL_CreateOriginalName(pFile_name, tbl->init->filename);
		XERR_OK_GO (status);
		/* start timeout running in order for check timeout to work correctly */
		status = TblStartTimeout();
		XERR_OK_GO (status);
		/* open files */
		status = TblOpenFiles (tbl, tbl->init);
		if(status != X_OK){
			status = TblCreate(tbl, tbl->init);
		}
		XERR_OK_GO (status);
		status = TblSynchCopies (tbl, TBL_ENGINE_VERSION);
		XERR_OK_GO (status);
		status = TblUpdateTimeout();
		XERR_OK_GO (status);
	}
	XDEBUG_EXIT_POINT
	if (tbl != XNULL) {
		if (tbl->file_handle != DBPORT_FILE_HANDLE_ILLEGAL)
		{
			DBPORT_FileClose(tbl->file_handle, XDB_DEVICE_PRIMARY);
			tbl->file_handle = DBPORT_FILE_HANDLE_ILLEGAL;
		}
		if (tbl->backup_file_handle != DBPORT_FILE_HANDLE_ILLEGAL)
		{
			DBPORT_FileClose(tbl->backup_file_handle, XDB_DEVICE_BACKUP);
			tbl->backup_file_handle = DBPORT_FILE_HANDLE_ILLEGAL;
		}
	}

#ifdef XTVSER_FEATURE_SAFE_REMOVAL
    //free the memory allocated for tbl
    if(tbl != XNULL){

        if(tbl->init  != XNULL){
             DBPORT_Free(tbl->init);
        }
        DBPORT_Free(tbl);
    }
#endif
	return status;
}

/*---------------------------------------------------------------------------*/
/** @brief Synchronize original and backup file.
    @param[in] tbl  Data of table that needs to be synched.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS TblSynchCopies(TBL *tbl, XUSHORT nVersionID)
{
	XDEBUG_DEFINE_FUNC(TblSynchCopies)

	XSTATUS			status = XSTATUS_OK;
	TBL_HEADER		header; /* Header of table from disk. */
	XBOOL is_critical_state = XFALSE;

	/* we do not want to cause FATAL error if we can repair database from backup copy */
	is_critical_state = XUTIL_IsInCriticalState();

	XUTIL_SetInCriticalState(XFALSE);

	/* if backup file doesn't exist, then create it */
	if (tbl->backup_file_handle == DBPORT_FILE_HANDLE_ILLEGAL) {
		status = TblCreateBackup (tbl, nVersionID);
		XERR_OK_GO(status);
	}
	/* synchronize data between files */
	status = TblSynchHeader(tbl, &header, nVersionID);
	XERR_OK_GO(status);
	/* Synchornizing the rest of the data is only relevant from engine3 and future */
	if (header.engine_version >= TBL_ENGINE3_VERSION) {
		status = TblSynchProps (tbl, header, nVersionID);
		XERR_OK_GO(status);
		status = TblSynchRecords (tbl, header);
		XERR_OK_GO(status);
		/* if recovery occurred then flush the results */
		if (tbl->is_recovered) {
			status = DBPORT_FileFlush(tbl->file_handle, XDB_DEVICE_PRIMARY);
			XERR_OK_GO(status);
			status = DBPORT_FileFlush(tbl->backup_file_handle, XDB_DEVICE_BACKUP);
			XERR_OK_GO(status);
		}
	}
	/* turn off progress reports */
	status = _XDB_SetSynchProgress (XFALSE, 0xFFFF);
	XERR_OK_GO(status);

	XDEBUG_EXIT_POINT

	XUTIL_SetInCriticalState(is_critical_state);

    XDEBUG_LOW_REPORT_1(0u, "ended. status = 0x%x", status);
	return (status);
}
/*---------------------------------------------------------------------------*/
/** @brief Synchronize original and backup db header.
    @param[in] tbl  Data of table that needs to be synched.
    @param[out] pHeader  Header of table from disk.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
static XSTATUS TblSynchHeader(
	TBL					*tbl,
	TBL_HEADER		*pHeader, XUSHORT nVersionID
)
{
	XDEBUG_DEFINE_FUNC(TblSynchHeader)

	XSTATUS			status = XSTATUS_OK;
	TBL_HEADER		backup_header; /* header from backup file */
	XULONG			header_checksum = 0; /* header checksum */
	XBOOL			is_orig_ok = XTRUE; /* whether original file data is correct */
	XBOOL			is_backup_ok = XTRUE; /* whether backup file data is correct */
	XBOOL			is_orig_read_ok = XTRUE; /* whether original file data is read correct */
	XBOOL			is_backup_read_ok = XTRUE; /* whether backup file data is read correct */

	/* set progress counter */
	status = _XDB_SetSynchProgress (XTRUE, XDB_PROGRESS_REPORT_HEADER_DATA);
	XERR_OK_GO(status);

	/* read original header */
	status = SeekReadAtomic(tbl->file_handle, 0, pHeader, sizeof(TBL_HEADER), XDB_DEVICE_PRIMARY);
	FixHeader (I2XBOOL(pHeader->endian != 0x12345678), pHeader);
	if (status != XSTATUS_OK) {
		is_orig_ok = XFALSE;
		is_orig_read_ok = XFALSE;
    	XDEBUG_WARNING_1(0u, "failed to read original. status = 0x%x", status);
		status = XSTATUS_OK;
	} else {
		/* verify header checksum */
		header_checksum = pHeader->header_checksum;
		pHeader->header_checksum = 0;
		/* checksum is relevant only if file is post engine3 changes */
		if ((pHeader->engine_version >= TBL_ENGINE3_VERSION) && (header_checksum != TblCalcChecksum(pHeader, sizeof(TBL_HEADER)))) {
			is_orig_ok = XFALSE;
    		XDEBUG_WARNING_1(0u, "original checksum failed. header_checksum = 0x%x", header_checksum);
		}
	}
	/* verify that timeout didn't pass */
	status = TBL_CheckTimeout();
	XERR_OK_GO (status);

	/* Read backup header */
	status = SeekReadAtomic(tbl->backup_file_handle, 0, &backup_header, sizeof(TBL_HEADER), XDB_DEVICE_BACKUP);
	FixHeader (I2XBOOL(backup_header.endian != 0x12345678), &backup_header);
	if (status != XSTATUS_OK) {
		is_backup_ok = XFALSE;
		is_backup_read_ok = XFALSE;
    	XDEBUG_WARNING_1(0u, "failed to read backup. status = 0x%x", status);
		status = XSTATUS_OK;
	} else {
		/* verify header checksum */
		header_checksum = backup_header.header_checksum;
		backup_header.header_checksum = 0;
		/* checksum is relevant only if file is post engine3 changes */
		if ((backup_header.engine_version >= TBL_ENGINE3_VERSION) && (header_checksum != TblCalcChecksum(&backup_header, sizeof(TBL_HEADER)))) {
    		XDEBUG_WARNING_1(0u, "backup checksum failed. header.header_checksum = 0x%x", header_checksum);
			is_backup_ok = XFALSE;
		}
	}
	/* verify that timeout didn't pass */
	status = TBL_CheckTimeout();
	XERR_OK_GO (status);
	if ((is_orig_ok == XTRUE) && (is_backup_ok == XTRUE)) {
		/* if both headers are correct then compare them */
		if (memcmp (pHeader, &backup_header, sizeof (TBL_HEADER)) != 0) {
			/* if headers are not the same, copy original file over backup file */
    		XDEBUG_WARNING_0(0u, "original and backup are different");
			status = TblCopyToBackup (tbl, nVersionID);
			XDB_ERR_GO(status != X_OK, status, XDB_ERR_RECOVERY_FAILED_DISK_ERROR);
		}
	} else if ((is_orig_ok == XFALSE) && (is_backup_ok == XTRUE)) {
		/* if original file is wrong - copy backup file over original file and re-read the header */
		status =  TblCopyFromBackup(tbl, nVersionID);
		tbl->is_recovered = XTRUE;
		XDB_ERR_GO(status != X_OK, status, XDB_ERR_RECOVERY_FAILED_DISK_ERROR);
		status = SeekReadAtomic(tbl->file_handle, 0, pHeader, sizeof(TBL_HEADER), XDB_DEVICE_PRIMARY);
		FixHeader (I2XBOOL(pHeader->endian != 0x12345678), pHeader);
		XDB_ERR_GO(status != X_OK, status, XDB_ERR_RECOVERY_FAILED_DISK_ERROR);
		/* verify that timeout didn't pass */
		status = TBL_CheckTimeout();
		XERR_OK_GO (status);
	} else if ((is_orig_ok == XTRUE) && (is_backup_ok == XFALSE)) {
		/* if backup file is wrong - copy original file over backup file */
		status = TblCopyToBackup (tbl, nVersionID);
		XDB_ERR_GO(status != X_OK, status, XDB_ERR_RECOVERY_FAILED_DISK_ERROR);
	} else {
		/* if both files failed then raise error */
		XDB_ERR_GO(((is_backup_read_ok == XFALSE) || (is_orig_read_ok == XFALSE)),
			status, XDB_ERR_RECOVERY_FAILED_DISK_ERROR);
		XERR_RAISE (status, XDB_ERR_RECOVERY_FAILED);
	}

	XDEBUG_EXIT_POINT
	return (status);
}

/*---------------------------------------------------------------------------*/
/** @brief Synchronize original and backup db property list.
    @param[in] tbl  Data of table that needs to be synched.
    @param[in] header  table header from file.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
static XSTATUS TblSynchProps(
	TBL					*tbl,
	TBL_HEADER		header, XUSHORT nVersionID
)
{
	XDEBUG_DEFINE_FUNC(TblSynchProps)

	XSTATUS			status = XSTATUS_OK;
	static XUCHAR	*pProps_buffer = XNULL;  /* property list from original file */
	static XUCHAR	*pProps_backup_buffer = XNULL; /* property list from backup file */
	XBOOL			is_orig_ok = XTRUE; /* whether original file data is correct */
	XBOOL			is_backup_ok = XTRUE; /* whether original file data is correct */
	XBOOL			is_orig_read_ok = XTRUE; /* whether original file data is read correct */
	XBOOL			is_backup_read_ok = XTRUE; /* whether backup file data is read correct */
	XDB_PROP		*prop = XNULL;      /* for looping over props array */
	XDB_PROP		*props_array = XNULL; /* for casting props buffer to XDB_PROP */
	XULONG			i = 0;

	/* allocate props buffer */
	if (pProps_buffer == XNULL) {
		pProps_buffer = DBPORT_Calloc (sizeof (XDB_PROP) * TBL_MAX_PROPS, 1);
		pProps_backup_buffer = DBPORT_Calloc (sizeof (XDB_PROP) * TBL_MAX_PROPS, 1);
		if ((pProps_buffer == XNULL) || ((pProps_backup_buffer == XNULL))) {
			XDEBUG_ASSERT_ZERO ("memory allocation failed");
			XERR_RAISE (status, XDB_ERR_MALLOC_FAILED);
		}
	}
	memset (pProps_buffer, 0, sizeof (XDB_PROP) * TBL_MAX_PROPS);
	memset (pProps_backup_buffer, 0, sizeof (XDB_PROP) * TBL_MAX_PROPS);

	/* set progress counter */
	status = _XDB_SetSynchProgress (XTRUE, XDB_PROGRESS_REPORT_SCHEMA_DATA);
	XERR_OK_GO(status);

	/* read property list from original file and verify checksum */
	status = SeekReadAtomic(tbl->file_handle, header.prop_offset, pProps_buffer,
		sizeof(XDB_PROP) * header.num_props, XDB_DEVICE_PRIMARY);
	if (status != XSTATUS_OK) {
		is_orig_ok = XFALSE;
		is_orig_read_ok = XFALSE;
    	XDEBUG_WARNING_1(0u, "failed to read original. status = 0x%x", status);
		status = XSTATUS_OK;
	} else if (header.props_checksum != TblCalcChecksum(pProps_buffer, sizeof(XDB_PROP) * header.num_props)) {
			is_orig_ok = XFALSE;
    		XDEBUG_WARNING_1(0u, "original checksum failed. header.props_checksum = 0x%x", header.props_checksum);
	} else {
		/* empty */
	}
	/* verify that timeout didn't pass */
	status = TBL_CheckTimeout();
	XERR_OK_GO (status);
	/* read property list from backup file and verify checksum */
	status = SeekReadAtomic(tbl->backup_file_handle, header.prop_offset, pProps_backup_buffer,
		sizeof(XDB_PROP) * header.num_props, XDB_DEVICE_BACKUP);
	if (status != XSTATUS_OK) {
		is_backup_ok = XFALSE;
		is_backup_read_ok = XFALSE;
    	XDEBUG_WARNING_1(0u, "failed to read backup. status = 0x%x", status);
		status = XSTATUS_OK;
	} else if (header.props_checksum != TblCalcChecksum(pProps_backup_buffer, sizeof(XDB_PROP) * header.num_props)) {
			is_backup_ok = XFALSE;
    		XDEBUG_WARNING_1(0u, "backup checksum failed. header.props_checksum = 0x%x", header.props_checksum);
	} else {
		/* empty */
	}
	/* verify that timeout didn't pass */
	status = TBL_CheckTimeout();
	XERR_OK_GO (status);
	if ((is_orig_ok == XTRUE) && (is_backup_ok == XTRUE)) {
		/* if both property lists are correct then compare them */
		if (memcmp (pProps_buffer, pProps_backup_buffer, sizeof(XDB_PROP) * (size_t)header.num_props) != 0) {
    		XDEBUG_WARNING_0(0u, "original and backup are different");
			/* if property lists  are not the same, copy original file over backup file */
			status = TblCopyToBackup (tbl, nVersionID);
			XDB_ERR_GO(status != X_OK, status, XDB_ERR_RECOVERY_FAILED_DISK_ERROR);
		}
	} else if ((is_orig_ok == XFALSE) && (is_backup_ok == XTRUE)) {
		/* if original file is wrong - copy backup file over original file and re-read the property list */
		status =  TblCopyFromBackup(tbl, nVersionID);
		tbl->is_recovered = XTRUE;
		XDB_ERR_GO(status != X_OK, status, XDB_ERR_RECOVERY_FAILED_DISK_ERROR);
		status = SeekReadAtomic(tbl->file_handle, header.prop_offset, pProps_buffer,
			sizeof(XDB_PROP) * header.num_props, XDB_DEVICE_PRIMARY);
		XDB_ERR_GO(status != X_OK, status, XDB_ERR_RECOVERY_FAILED_DISK_ERROR);
		/* verify that timeout didn't pass */
		status = TBL_CheckTimeout();
		XERR_OK_GO (status);
	} else if ((is_orig_ok == XTRUE) && (is_backup_ok == XFALSE)) {
		/* if backup file is wrong - copy original file over backup file */
		status = TblCopyToBackup (tbl, nVersionID);
		XDB_ERR_GO(status != X_OK, status, XDB_ERR_RECOVERY_FAILED_DISK_ERROR);
	} else {
		/* if both files failed then raise error */
		XDB_ERR_GO(((is_backup_read_ok == XFALSE) || (is_orig_read_ok == XFALSE)),
			status, XDB_ERR_RECOVERY_FAILED_DISK_ERROR);
		XERR_RAISE (status, XDB_ERR_RECOVERY_FAILED);
	}
	/* fill in table data */
	XERR_OK_GO(status);

	/* set primary and secondary length */
	props_array = (XDB_PROP *)pProps_buffer;
	tbl->primary_len = 0;
	tbl->secondary_len = 0;

	for (i = 0, prop = props_array; i < header.num_props; i++, prop++ ) {
		if(prop->flags&XDB_PROP_DUMMY_ALIGN){
			continue;
		}
		if (prop->flags & XDB_PROP_PRIMARY) {
			tbl->primary_len += PropTotalSize(prop);
		} else {
			tbl->secondary_len += PropTotalSize(prop);
		}
	}

	tbl->reverse = I2XBOOL(header.endian != 0x12345678);
	tbl->disk_primary_len = header.disk_primary_len;
	tbl->disk_secondary_len = header.disk_secondary_len;
	tbl->base_offset = header.base_offset;

	XDEBUG_EXIT_POINT
	return (status);
}

static void ReadOnlyOneRecord(DBPORT_FILE_HANDLE f_handle, XULONG offset, XCHAR* rec_data,
							  XULONG record_total_disk_len, XULONG idx, XBOOL *is_ok, XDB_DEVICE_TYPE dev_type)
{
	int		retval;
	if(*is_ok == XFALSE){
		retval = SeekReadAtomic(f_handle, offset, rec_data, record_total_disk_len, dev_type);

		if (retval != XSTATUS_OK) {
			*is_ok = XFALSE;
		}
	}
	else{
		if(idx != 0){
			memcpy(rec_data, rec_data + idx * record_total_disk_len, (size_t)record_total_disk_len);
		}
	}
}
static XSTATUS TblValidaterecord(
	TBL		*tbl,
	XCHAR	*rec_data,
	XCHAR	*rec_data_backup,
	XULONG 	chunk_rec_idx,
	XULONG 	file_rec_index,
	XBOOL	is_orig_ok,
	XBOOL	is_backup_ok
)
{
	XDEBUG_DEFINE_FUNC(TblValidaterecord)

	XULONG	checksum				= 0;
	XSTATUS	status					= XSTATUS_OK;
	XULONG	record_total_disk_len	= tbl->disk_primary_len + (XULONG)tbl->disk_secondary_len;
	XULONG	sec_data_chcksm_loc		= tbl->disk_primary_len + (XULONG)tbl->secondary_len;

	if(is_orig_ok == XTRUE){

		memcpy (&checksum, TBL_MEM_ALIGN(rec_data) + chunk_rec_idx * record_total_disk_len + tbl->primary_len, TBL_CHECKSUM_SIZE);
		FixLong(tbl->reverse, &checksum);

		if (checksum != TblCalcChecksum (TBL_MEM_ALIGN(rec_data) + chunk_rec_idx * record_total_disk_len, tbl->primary_len)) {
			is_orig_ok = XFALSE;
		}

		/* check secondary checksum */
		if  (tbl->secondary_len > 0) {

			checksum = 0;
			memcpy (&checksum, TBL_MEM_ALIGN(rec_data) + chunk_rec_idx * record_total_disk_len + sec_data_chcksm_loc,
				TBL_CHECKSUM_SIZE);
			FixLong(tbl->reverse, &checksum);
			if (checksum != TblCalcChecksum (TBL_MEM_ALIGN(rec_data) + chunk_rec_idx * record_total_disk_len + tbl->disk_primary_len, tbl->secondary_len)) {
				is_orig_ok = XFALSE;
			}
		}
	}

	if(is_backup_ok == XTRUE){
		/* check primary checksum */

		checksum = 0;

		memcpy (&checksum, TBL_MEM_ALIGN(rec_data_backup) + chunk_rec_idx * record_total_disk_len + tbl->primary_len, TBL_CHECKSUM_SIZE);
		FixLong(tbl->reverse, &checksum);
		if (checksum != TblCalcChecksum (TBL_MEM_ALIGN(rec_data_backup) + chunk_rec_idx * record_total_disk_len, tbl->primary_len)) {
			is_backup_ok = XFALSE;
		}
		if  (tbl->secondary_len > 0) {
			/* check secondary checksum */

			checksum = 0;
			memcpy (&checksum, TBL_MEM_ALIGN(rec_data_backup) + chunk_rec_idx * record_total_disk_len + sec_data_chcksm_loc,
				TBL_CHECKSUM_SIZE);
			FixLong(tbl->reverse, &checksum);
			if (checksum != TblCalcChecksum (TBL_MEM_ALIGN(rec_data_backup) + chunk_rec_idx * record_total_disk_len + tbl->disk_primary_len, tbl->secondary_len)) {
				is_backup_ok = XFALSE;
			}
		}
	}

	/* verify that timeout didn't pass */
	status = TBL_CheckTimeout();
	XERR_OK_GO (status);

		if ((is_orig_ok == XTRUE) && (is_backup_ok == XTRUE)) {
			/* if both records are correct then compare them */
		if (memcmp (TBL_MEM_ALIGN(rec_data) +  chunk_rec_idx * record_total_disk_len,
			TBL_MEM_ALIGN(rec_data_backup) +  chunk_rec_idx * record_total_disk_len, (size_t)record_total_disk_len) != 0) {

				/* if records  are not the same, copy record from original file over record from backup file */
			status = SeekWriteAtomic(tbl->backup_file_handle, TBL_DISK_PRIMARY(tbl,file_rec_index),
				TBL_MEM_ALIGN(rec_data) + chunk_rec_idx * record_total_disk_len, record_total_disk_len, XDB_DEVICE_BACKUP);
			XERR_OK_GO(status);
			}
		} else if ((is_orig_ok == XFALSE) && (is_backup_ok == XTRUE)) {
			/* if original file is wrong - copy record from backup file over record from original file */
		status = SeekWriteAtomic(tbl->file_handle, TBL_DISK_PRIMARY(tbl,file_rec_index),
			TBL_MEM_ALIGN(rec_data_backup) + chunk_rec_idx * record_total_disk_len,	record_total_disk_len, XDB_DEVICE_PRIMARY);
			tbl->is_recovered = XTRUE;
		XERR_OK_GO(status);
		} else if ((is_orig_ok == XTRUE) && (is_backup_ok == XFALSE)) {
			/* if backup file is wrong - copy record from original file over record from backup file */
		status = SeekWriteAtomic(tbl->backup_file_handle, TBL_DISK_PRIMARY(tbl,file_rec_index),
			TBL_MEM_ALIGN(rec_data) + chunk_rec_idx * record_total_disk_len, record_total_disk_len, XDB_DEVICE_BACKUP);
		XERR_OK_GO(status);
		} else {
			/* if both files failed then clear record */
			tbl->is_recovered = XTRUE;
		memset (TBL_MEM_ALIGN(rec_data), 0, (size_t)record_total_disk_len);

		status = SeekWriteAtomic(tbl->file_handle, TBL_DISK_PRIMARY(tbl,file_rec_index),
			TBL_MEM_ALIGN(rec_data), record_total_disk_len, XDB_DEVICE_PRIMARY);
		XERR_OK_GO(status);

		status = SeekWriteAtomic(tbl->backup_file_handle, TBL_DISK_PRIMARY(tbl,file_rec_index),
			TBL_MEM_ALIGN(rec_data), record_total_disk_len, XDB_DEVICE_BACKUP);
		XERR_OK_GO(status);
	}


	XDEBUG_EXIT_POINT;

	return (status);

}

static XSTATUS SyncChunks(TBL* tbl, XCHAR* rec_data, XCHAR* rec_data_backup, XULONG chunk_len, XULONG	max_records)
{
	XDEBUG_DEFINE_FUNC(SyncChunks)

	XSTATUS	status = X_OK;
	XULONG	recnum = 0, records_read, idx, offset, read_len;
	XULONG	record_total_disk_len = tbl->disk_primary_len +  (XULONG)tbl->disk_secondary_len;
	XULONG	len = record_total_disk_len * max_records;
	XBOOL	is_orig_ok = XTRUE;
	XBOOL	is_backup_ok = XTRUE;
	int		retval;

	while (recnum < max_records)
	{
		offset = TBL_DISK_PRIMARY(tbl, recnum);
		read_len = min(len - record_total_disk_len * recnum, chunk_len);
		retval = SeekReadAtomic(tbl->file_handle, offset, TBL_MEM_ALIGN(rec_data), read_len, XDB_DEVICE_PRIMARY);
		records_read = read_len / record_total_disk_len;

		if (retval != XSTATUS_OK) {
			XDEBUG_WARNING_3 (0u, "failed to read original. i=%d - %d status = 0x%x", recnum, recnum + records_read, status);
			is_orig_ok = XFALSE;
		}

		retval = SeekReadAtomic(tbl->backup_file_handle, offset, TBL_MEM_ALIGN(rec_data_backup), read_len, XDB_DEVICE_BACKUP);

		if (retval!= XSTATUS_OK) {
			XDEBUG_WARNING_3 (0u, "failed to read backup. i=%d - %d status = 0x%x", recnum, recnum + records_read, status);
			is_backup_ok = XFALSE;
		}

		for(idx = 0; idx < records_read; recnum++, idx++)
		{
			/* set progress counter */
			status = _XDB_SetSynchProgress (XTRUE, (XUSHORT)recnum);
			XERR_OK_GO(status);
			if((is_orig_ok == XFALSE || is_backup_ok == XFALSE) && chunk_len > record_total_disk_len){
				//cannot read the whole chunk, reading each record separately
				offset = TBL_DISK_PRIMARY(tbl, recnum);
				ReadOnlyOneRecord(tbl->file_handle, offset, TBL_MEM_ALIGN(rec_data),
					record_total_disk_len, idx, &is_orig_ok, XDB_DEVICE_PRIMARY);
				if(is_orig_ok == XFALSE){
					XDEBUG_WARNING_2 (0u, "failed to read original. i=%d status = 0x%x", recnum, is_orig_ok);
				}
				ReadOnlyOneRecord(tbl->backup_file_handle, offset, TBL_MEM_ALIGN(rec_data_backup),
					record_total_disk_len, idx, &is_backup_ok, XDB_DEVICE_BACKUP);
				if(is_backup_ok == XFALSE){
					XDEBUG_WARNING_2 (0u, "failed to read backup. i=%d status = 0x%x", recnum, is_backup_ok);
				}
				status = TblValidaterecord(tbl, rec_data, rec_data_backup, 0, recnum, is_orig_ok, is_backup_ok);
			}
			else{
				status = TblValidaterecord(tbl, rec_data, rec_data_backup, idx, recnum, is_orig_ok, is_backup_ok);
			}
		}
	}

	XDEBUG_EXIT_POINT

	return status;
}


/*---------------------------------------------------------------------------*/
/** @brief Synchronize original and backup records.
    @param[in] tbl  Data of table that needs to be synched.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
static XSTATUS TblSynchRecords(
	TBL			*tbl,
	TBL_HEADER	header)
{
	XDEBUG_DEFINE_FUNC(TblSynchRecords)

	XSTATUS	status = XSTATUS_OK;
	XCHAR	*rec_data = XNULL;    /* buffer for original record data */
	XCHAR	*rec_data_backup = XNULL;   /* buffer for backup record data */
	XULONG	rec_data_len = 0; /* Length allocated to rec_data */
	XULONG	record_total_disk_len = tbl->disk_primary_len +  (XULONG)tbl->disk_secondary_len;
	XULONG	len = record_total_disk_len * header.max_records;

	if((len + TblFileMemAlignMask) < TBL_SYNC_READ_MAX_BURST_LEN)
	{
		rec_data_len = len;
	}
	else /*total length of table is greater that single burst length*/
	{
        /*check if single record length is greater that max burst*/
	    if(record_total_disk_len > TBL_SYNC_READ_MAX_BURST_LEN)
		{
			rec_data_len = record_total_disk_len;
		}
	    else
		{
			rec_data_len = TBL_SYNC_READ_MAX_BURST_LEN;
		}
	}

	/* first time entering this function - allocate buffers */
	if (rec_data == XNULL) {
		rec_data = DBPORT_Calloc ((size_t)rec_data_len + (size_t)TblFileMemAlignMask, 1);

		rec_data_backup = DBPORT_Calloc ((size_t)rec_data_len + (size_t)TblFileMemAlignMask, 1);
		if ((rec_data == XNULL) || (rec_data_backup == XNULL)) {
			XDEBUG_ASSERT_ZERO ("Failed to allocate buffers");
			XERR_RAISE (status, XDB_ERR_MALLOC_FAILED);
		}
	}

	status = SyncChunks(tbl, rec_data, rec_data_backup, rec_data_len, header.max_records);

    DBPORT_Free(rec_data);
    rec_data = NULL;

		DBPORT_Free(rec_data_backup);
    rec_data_backup = NULL;

	XDEBUG_EXIT_POINT;


	return (status);
}
/*---------------------------------------------------------------------------*/
/** @brief Create backup copy for table.
    @param[in] tbl  Data of table that needs to be synched.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
static XSTATUS TblCreateBackup(TBL *tbl, XUSHORT nVersionID)
{
	XDEBUG_DEFINE_FUNC(TblCreateBackup)

	XSTATUS			status = XSTATUS_OK;
	char			backup_filename[TBL_MAX_NAME];
	char			pXdbFileName[TBL_MAX_NAME];

	TBL_GetFileName(tbl->init->filename, nVersionID, pXdbFileName);
	TBL_GetBackupFileName (tbl->init->filename, nVersionID, backup_filename);
	status = DBPORT_FileCopy(pXdbFileName, backup_filename, XDB_DEVICE_PRIMARY, XDB_DEVICE_BACKUP);
	XERR_OK_GO(status);
	status = DBPORT_FileOpen(backup_filename, &(tbl->backup_file_handle),XFALSE, XDB_DEVICE_BACKUP);
	XERR_OK_GO(status);

	XDEBUG_EXIT_POINT
	XDEBUG_LOW_REPORT_1(0u, "ended. status = 0x%x", status);
	return (status);
}

/*---------------------------------------------------------------------------*/
/** @brief Copy complete backup file over original file.
    @param[in] tbl  Data of table that needs to be synched.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
static XSTATUS TblCopyFromBackup(TBL *tbl, XUSHORT nVersionID)
{
	XDEBUG_DEFINE_FUNC(TblCopyFromBackup)

	XSTATUS			status = XSTATUS_OK;
	char			backup_filename[TBL_MAX_NAME];
	char			pXdbFileName[TBL_MAX_NAME];

	TBL_GetFileName(tbl->init->filename, nVersionID, pXdbFileName);
	TBL_GetBackupFileName (tbl->init->filename, nVersionID, backup_filename);
	/* copy backup file to original file */
	if(tbl->file_handle != DBPORT_FILE_HANDLE_ILLEGAL)
	{
	status = DBPORT_FileClose(tbl->file_handle, XDB_DEVICE_PRIMARY);
		tbl->file_handle = DBPORT_FILE_HANDLE_ILLEGAL;
	}
	XERR_OK_GO(status);
	status = DBPORT_FileCopy(backup_filename, pXdbFileName, XDB_DEVICE_BACKUP, XDB_DEVICE_PRIMARY);
	XERR_OK_GO(status);
	status = DBPORT_FileOpen(pXdbFileName, &(tbl->file_handle), XFALSE, XDB_DEVICE_PRIMARY);
	XERR_OK_GO(status);

	XDEBUG_EXIT_POINT
    XDEBUG_LOW_REPORT_1(0u, "ended. status = 0x%x", status);
	return (status);
}

/*---------------------------------------------------------------------------*/
/** @brief Copy complete original file over backup file.
    @param[in] tbl  Data of table that needs to be synched.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS TblCopyToBackup(TBL	*tbl, XUSHORT nVersionID)
{
	XDEBUG_DEFINE_FUNC(TblCopyToBackup)

	XSTATUS			status = XSTATUS_OK;
	char			backup_filename[TBL_MAX_NAME];
	char			pXdbFileName[TBL_MAX_NAME];

	TBL_GetFileName(tbl->init->filename, nVersionID, pXdbFileName);
	TBL_GetBackupFileName (tbl->init->filename, nVersionID, backup_filename);
	/* copy backup file to original file */
	if(tbl->backup_file_handle != DBPORT_FILE_HANDLE_ILLEGAL)
	{
	status = DBPORT_FileClose(tbl->backup_file_handle, XDB_DEVICE_BACKUP);
		tbl->backup_file_handle = DBPORT_FILE_HANDLE_ILLEGAL;
	}
	XERR_OK_GO(status);
	status = DBPORT_FileCopy(pXdbFileName, backup_filename, XDB_DEVICE_PRIMARY, XDB_DEVICE_BACKUP);
	XERR_OK_GO(status);
	status = DBPORT_FileOpen(backup_filename, &(tbl->backup_file_handle), XFALSE, XDB_DEVICE_BACKUP);
	XERR_OK_GO(status);

	XDEBUG_EXIT_POINT
    XDEBUG_LOW_REPORT_1(0u, "ended. status = 0x%x", status);
	return (status);
}

/*---------------------------------------------------------------------------*/
/** @brief Start timeout running.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
static XSTATUS TblStartTimeout(void)
{
	XDEBUG_DEFINE_FUNC(TblStartTimeout)

	XSTATUS		status = XSTATUS_OK;
	XDURATION	timeout_in_msec = 0;

	TblElapsedTicks = 0;
	TblLastTickCount = DBPORT_GetCurrentTicks();
	status = XINIT_GetTimeout(&timeout_in_msec);
	XERR_OK_GO(status);
	if (timeout_in_msec == XINIT_UNLIMITED_TIMEOUT) {
		TblTimeoutTicks = XINIT_UNLIMITED_TIMEOUT;
	} else {
		TblTimeoutTicks = timeout_in_msec / MILI_PER_SEC * DBPORT_GetTicksPerSecond();
	}
	XDEBUG_EXIT_POINT
    XDEBUG_LOW_REPORT_3(0u, "ended. timeout_in_msec = %d, status = 0x%x, TicksPerSec = %d",
		timeout_in_msec, status, DBPORT_GetTicksPerSecond());
	return (status);
}

static XSTATUS CACHE_GetTertiaryCahe(TBL *tbl, XUSHORT recnum, XBOOL is_null)
{
	XDEBUG_DEFINE_FUNC(CACHE_GetTertiaryCahe)
	XSTATUS			status = X_OK;
	TBL_RECORD		*record;

	record = tbl->records + recnum;

	if (!(record->flags & TBL_REC_TERTIARY_CACHED)) {

	    MIL_LOG_0(status, FETCH_RECORD_INTO_TERTIARY_CACHE__);

		status = CACHE_TertiaryAdd(	tbl, recnum,is_null);
		if(status == X_OK)
			record->flags |= TBL_REC_TERTIARY_CACHED;

	}

	return (status);
}

static XSTATUS CACHE_TertiaryAdd(TBL *tbl,XUSHORT recnum,XBOOL is_null)
{
	XDEBUG_DEFINE_FUNC(CACHE_TertiaryAdd)
	XSTATUS status = X_OK;
	TBL_RECORD		*record;

	XULONG		offset;
	XULONG 		disk_checksum = 0; /* checksum from disk */
	XULONG 		calculatechks = 0;
#ifdef XTVSER_FEATURE_GPM
	XBOOL		is_device_spin_down = XFALSE;
#endif

	record = tbl->records + recnum;

#ifdef XTVSER_FEATURE_GPM
	is_device_spin_down =	(!DbPowerIsPowerOn(PRIMARY_DEVICE_HANDLE));
	if(is_device_spin_down == XFALSE)
	{
		status = CACHE_TertiarySwap(tbl);
	}
	else
	{
		status = CacheSwapoutTertiarySpinDown(tbl);
	}
#endif

	if(status == X_OK)
	status = CACHE_TertiarySwap(tbl);

	XDEBUG_LOW_REPORT_1(0u," adding the tertiary for rec num %d ",recnum);
	tbl->tertiary_record->cached_rec_num = recnum;
	tbl->tertiary_record->is_dirty = XFALSE;
	if(!status){
		if(is_null){
				if(tbl->default_rec){
					memcpy(tbl->tertiary_record->tertiary_data, tbl->default_rec + tbl->primary_len+tbl->secondary_len-tbl->tertiary_len,tbl->tertiary_len);//copying the default values
					tbl->tertiary_record->is_dirty = XTRUE;//setting it to dirty since values might have changed.
					XDEBUG_LOW_REPORT_0(0u," setting the value of default rec ");
				}
				else{
					memset ( tbl->tertiary_record->tertiary_data, 0, tbl->tertiary_len );
					XDEBUG_LOW_REPORT_0(0u," setting the value to zeros ");
				}
		}
		else{
				offset = TBL_DISK_SECONDARY(tbl,recnum);
				status = SeekReadAtomic(tbl->file_handle, offset, TBL_MEM_ALIGN(tbl -> pRead_write_buffer),
					tbl->disk_secondary_len, XDB_DEVICE_PRIMARY);
				memcpy (tbl->tertiary_record->tertiary_data, TBL_MEM_ALIGN(tbl -> pRead_write_buffer)+tbl->secondary_len - tbl->tertiary_len, tbl->tertiary_len);
				/* Checking checksum - currently done only for validation and debug but not for real */
				memcpy (&disk_checksum, TBL_MEM_ALIGN(tbl -> pRead_write_buffer) + tbl->secondary_len, TBL_CHECKSUM_SIZE);
				calculatechks = TblCalcChecksum (TBL_MEM_ALIGN(tbl -> pRead_write_buffer), tbl->secondary_len);
				XDEBUG_LOW_REPORT_2(0u,"check sum stored in the disk %d calculated chksum %d ",disk_checksum,calculatechks);
				FixLong (tbl->reverse, &disk_checksum);
				if(TblCalcChecksum (TBL_MEM_ALIGN(tbl -> pRead_write_buffer), tbl->secondary_len) != disk_checksum) {
					/*Read the record from backup copy(if available) in case of checksum validation failure*/
					if((TblIsUseBackup == XTRUE) && (tbl->init->is_use_backup == XTRUE)) {
						XDEBUG_LOW_REPORT_0(0u,"Getting the record from backup DB");
						status = SeekReadAtomic(tbl->backup_file_handle, offset, TBL_MEM_ALIGN(tbl -> pRead_write_buffer),
							tbl->disk_secondary_len, XDB_DEVICE_BACKUP);
						memcpy (tbl->tertiary_record->tertiary_data, TBL_MEM_ALIGN(tbl -> pRead_write_buffer)+tbl->secondary_len - tbl->tertiary_len, tbl->tertiary_len);
						memcpy (&disk_checksum, TBL_MEM_ALIGN(tbl -> pRead_write_buffer) + tbl->secondary_len, TBL_CHECKSUM_SIZE);
						FixLong (tbl->reverse, &disk_checksum);
						XDEBUG_LOW_REPORT_1(0u,"check sum cal from back up %d ",disk_checksum);
						if(TblCalcChecksum (TBL_MEM_ALIGN(tbl -> pRead_write_buffer), tbl->secondary_len) != disk_checksum) {
							XDEBUG_ASSERT_ZERO("Checksum mismatch in both Primary and Backup DB");
						}
						else {
							if(!status) {
								/* Set cache as dirty, so that the correct record cached from backup is updated in the primary copy during flush*/
								tbl->tertiary_record->is_dirty = XTRUE;
							}
						}
					}
					else {
						XDEBUG_ASSERT_ZERO("Checksum mismatch in Primary DB");
					}
				}
		}
	}
	return status;
}

static XSTATUS CACHE_TertiarySwap(TBL *tbl)
{
	XDEBUG_DEFINE_FUNC(CACHE_TertiarySwap)
	XSTATUS		status = X_OK;
	XUSHORT		recnum;
	TBL_RECORD	*record;
	XBOOL		dirty;
	XBOOL		is_backup_pow_state_on = XFALSE;
	XBOOL		is_rollback_pow_state_on = XFALSE;

	recnum = tbl->tertiary_record->cached_rec_num;
	dirty = tbl->tertiary_record->is_dirty;
	XDEBUG_LOW_REPORT_2(0u,"tertiary swap for record sum %d is dirty %d",recnum,dirty);
	if (!status) {
		if (dirty){
			if((TblIsUseBackup == XTRUE) && (tbl->init->is_use_backup == XTRUE)) {
			is_backup_pow_state_on = DbPowerIsPowerOn(BACKUP_DEVICE_HANDLE);
		}
#ifdef XDB_PREVIOUS_ENGINE_VERSION_SUPPORT
			is_rollback_pow_state_on = DbPowerIsPowerOn(ROLLBACK_DEVICE_HANDLE);
#endif
			TblSetPowerNeeds(XTRUE, is_backup_pow_state_on, is_rollback_pow_state_on, XTRUE);
			RecordWrite(tbl, recnum, is_backup_pow_state_on, is_rollback_pow_state_on);
			TblSetPowerNeeds(XTRUE, is_backup_pow_state_on, is_rollback_pow_state_on, XFALSE);
		}
	}
	record = tbl->records + recnum;
	record->flags &= (~TBL_REC_TERTIARY_CACHED);
	return status;
}
#ifdef XTVSER_FEATURE_GPM
static XSTATUS CacheSwapoutTertiarySpinDown(TBL *tbl)
{
	XSTATUS		status = X_OK;
	XUSHORT		recnum;
	TBL_RECORD	*record;


		DBPOWER_ON(XDB_DEVICE_PRIMARY)
		TBL_Flush(tbl);
		DBPOWER_RESTORE(XDB_DEVICE_PRIMARY)

	recnum = tbl->tertiary_record->cached_rec_num;

	record = tbl->records + recnum;
	record->flags &= (~TBL_REC_TERTIARY_CACHED);

	return (status);

}
#endif
/*---------------------------------------------------------------------------*/
/** @brief Update XINIT with elapsed time.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
static XSTATUS TblUpdateTimeout(void)
{
	XDEBUG_DEFINE_FUNC(TblUpdateTimeout)

	XSTATUS	status = XSTATUS_OK;

	/* run the calculate timeout to set elapsed ticks correctly */
	status = TBL_CheckTimeout();
	if ((status == XSTATUS_OK) || (status == XDB_ERR_INIT_TIMEOUT)) {
		status = XINIT_SetTimeElapsed ((TblElapsedTicks * 1000) / DBPORT_GetTicksPerSecond());
	}
    XDEBUG_LOW_REPORT_2(0u, "ended. TblElapsedTicks = %d, status = 0x%x", TblElapsedTicks, status);
	return status;
}

static XSTATUS TblSyncBackupRec(TBL* tbl, XUSHORT recnum, XCHAR *rec_data)
{
	XSTATUS stat = X_OK;

	//copying all the record
	stat = SeekWriteAtomic(tbl->backup_file_handle, TBL_DISK_PRIMARY(tbl,recnum), TBL_MEM_ALIGN(rec_data),
		(XULONG)tbl->disk_primary_len + tbl->disk_secondary_len, XDB_DEVICE_BACKUP);

	return stat;
}

XSTATUS TBL_SyncDBs(TBL* tbl, XBOOL sync_backup, XBOOL sync_prev_ver)
{
	XDEBUG_DEFINE_FUNC(TBL_SyncDBs)

	XSTATUS stat = X_OK;
	XUSHORT	recnum = 0;
	XCHAR	*rec_data = XNULL;    /* buffer for original record data */
	XULONG	rec_data_len = 0; /* Length allocated to rec_data */

	rec_data_len = TblMemDiskSize((XULONG)tbl->disk_primary_len + tbl->disk_secondary_len) +
		TblFileMemAlignMask + TblFileSectorSize;

	rec_data = DBPORT_Calloc ((size_t)rec_data_len, 1);
	if (rec_data == XNULL) {
		XDEBUG_ASSERT_ZERO ("Failed to allocate buffers");
		XERR_RAISE (stat, XDB_ERR_MALLOC_FAILED);
	}
	memset (rec_data, 0, (size_t)rec_data_len);

	for (recnum = 0; recnum<tbl->init->max_records; recnum++){
		XBOOL backup_needs_sync = BitIsSet(tbl->backup_dirty_recs, recnum);
#ifdef XDB_PREVIOUS_ENGINE_VERSION_SUPPORT
		XBOOL prev_ver_needs_sync = BitIsSet(tbl->prev_ver_dirty_recs, recnum);
#endif
		if(((sync_backup == XTRUE) && (backup_needs_sync == XTRUE))
#ifdef XDB_PREVIOUS_ENGINE_VERSION_SUPPORT
			|| ((sync_prev_ver == XTRUE) && (prev_ver_needs_sync == XTRUE))
#endif
			)
		{
			/* read record data from original file */
			stat = SeekReadAtomic(tbl->file_handle, TBL_DISK_PRIMARY(tbl,recnum), TBL_MEM_ALIGN(rec_data),
				(XULONG)tbl->disk_primary_len + tbl->disk_secondary_len, XDB_DEVICE_PRIMARY);
			if((sync_backup == XTRUE) && (backup_needs_sync == XTRUE)){
				stat = TblSyncBackupRec(tbl, recnum, rec_data);
			}
#ifdef XDB_PREVIOUS_ENGINE_VERSION_SUPPORT
			if((sync_prev_ver == XTRUE) && (prev_ver_needs_sync == XTRUE))
			{
				stat = ROLL_SyncRollbackRec(tbl, recnum, rec_data);
			}
#endif
		}
	}

	if(sync_backup == XTRUE){
		DBPORT_FileFlush(tbl->backup_file_handle, XDB_DEVICE_BACKUP);
	}

#ifdef XDB_PREVIOUS_ENGINE_VERSION_SUPPORT
	if(sync_prev_ver == XTRUE){
		DBPORT_FileFlush(tbl->prev_version_file_handle, XDB_DEVICE_ROLLBACK);
	}
#endif

	DBPORT_Free(rec_data);

	XDEBUG_EXIT_POINT

	return stat;
}

#if (XDEBUG_CONFIG_COMPILE_LEVEL > 0)
static void TBL_DebugCheckSchemaNumber(_in_ TBL *tbl,_in_ TBL_INIT *init)
{
	XDEBUG_DEFINE_FUNC(TBL_DebugCheckSchemaNumber)
	TBL_HEADER			header;
	int i = 0; /*index for loop on properties list */
	XSTATUS stat = X_OK; /* status */
	XUCHAR	*pProps_buffer = XNULL;  /* property list from original file */
	XDB_PROP		*props_array = XNULL;
	XDB_PROP *prop =XNULL;


	/* if schema number is different between version on disk and version on code, rollback/roll forward will be done*/
	if(tbl->schema != init->schema){
		XERR_GO(stat != XSTATUS_OK); /* go to end of the function. This is not an error!*/;
	}

	/** The schema number is equal, validate that the schema itself is identical. **/
	stat = TBL_ReadHeader(tbl->file_handle, &header, XDB_DEVICE_PRIMARY);
	XERR_OK_GO(stat);
	/* Check amount of properties */
	if((header.num_props) != init->num_props)
	{
		XDEBUG_LOW_REPORT_3(0u,"Schema numbers equals, but number of property is not. filename=%s,Num Prop on disk=%d,code=%d",init->filename,header.num_props,init->num_props);
		XDEBUG_ASSERT_ZERO("FORMAT the disk or change schema number");

	}

	/*Read the property from disk*/

	/* allocate props buffer */
	if (pProps_buffer == XNULL) {
		pProps_buffer = DBPORT_Calloc (sizeof (XDB_PROP) * TBL_MAX_PROPS, 1);
		if (pProps_buffer == XNULL)  {
			XDEBUG_ASSERT_ZERO ("memory allocation failed");
		}
	}
	memset (pProps_buffer, 0, sizeof (XDB_PROP) * TBL_MAX_PROPS);

	/* read property list from original file */
	stat = SeekReadAtomic(tbl->file_handle, header.prop_offset, pProps_buffer,
		sizeof(XDB_PROP) * header.num_props, XDB_DEVICE_PRIMARY);
	if (stat != XSTATUS_OK) {
    	XDEBUG_WARNING_1(0u, "failed to read original. status = 0x%x", stat);
	}
	else
	{

			/*table checksum required?*/
			props_array = (XDB_PROP *)pProps_buffer;
			/* If amount of property is the same, check that properties size is the same */

			for (i = 0, prop = props_array; i < header.num_props; i++, prop++ ) {

				if(PropTotalSize((XDB_PROP*)(prop)) != PropTotalSize((XDB_PROP*)(init->props + i)) ){
					XDEBUG_LOW_REPORT_2(0u,"Schema numbers equals, but size of property is not. filename=%s,prop_num=%i",init->filename,i);
					XDEBUG_ASSERT_ZERO("FORMAT the disk or change schema number");
				}
			}

	}
	DBPORT_Free(pProps_buffer);

	XDEBUG_EXIT_POINT;
	return;
}
#endif

#ifdef XTVSER_FEATURE_EMD_SUPPORT


/* 1.  If the record is dirty and is to be delted, Delete the entry from data provider */
/* 2.  If xdb has committed any property updates to harddisk in this thread, set the */

static XSTATUS TBL_Flush_UpdateDP( TBL	*tbl, int i)
{

    XDEBUG_DEFINE_FUNC(Tbl_Flush_UpdateDP)
        TBL_RECORD	*record       = NULL;			/* information about the record */
    XULONG prog_id            = 0;
    XBOOL is_alloc            = XTRUE;
    XSTATUS stat              = X_OK;

    record = tbl->records + i;

    /* Do this only for the jopa database now */
    if  ((strcmp(tbl->init->filename,"Jopa") ==0 ) ||
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
            (strcmp(tbl->init->filename,"trans") ==0 ) ||
#endif
            (strcmp(tbl->init->filename,"signup.dbf") ==0 ))
    {
        /* If the record is dirty */
        if (record->flags & TBL_REC_DIRTY)
        {
            /* Check the record allocation bit to see if the entry is to deleted or not */
            TBL_IsAlloc(tbl, i, &is_alloc);

            if (!is_alloc) {

                /* This is an entry which will be deleted now */
                /* Initiate a delete from data provider here */

                /* Get the program id for the record */
                stat = GetSetProp(tbl, i, tbl->seq_prop, 0, &prog_id, 1, XFALSE);

                XDEBUG_LOW_REPORT_1(0u,"Program Id of entry to be deleted %d  ",prog_id);
            }
            else {

                /* This is a dirty and allocated record,which will be flushed to disk because of updates */
                /* Update DP that this entry is committed to disk now */
                /* EDGECASE:TODO :the commit is notified to DP, but before XDB updated the entry to hdd, there is a power failure */

                if (record->flags & TBL_REC_EMD_UPDATE) {
                    stat = GetSetProp(tbl, i, tbl->seq_prop, 0, &prog_id, 1, XFALSE);
                    /* Add this program id to the list to be updated */
                    (void)AddProgramIdToUpdateList(prog_id);
                    record->flags &= (~TBL_REC_EMD_UPDATE);
                }

            }
        }
    }

    /* Flush thread need not  propagate the error , if any */
    /* returns ok */
    return X_OK;
}

/*---------------------------------------------------------------------------*/
/** @brief Updates the E_XCATALOG_PROP_XDB_DP_SYNC for the progid in DP
  @param[in] program_id  program id of the entry flushed now
  @return #XSTATUS_OK             Upon successful completion.
  @return Other #XSTATUS value if an error occurred.
  */

static XSTATUS Tbl_CommitUpdateToDP(_in_ XULONG program_id)
{

    XDEBUG_DEFINE_FUNC(Tbl_CommitUpdateToDP)

        SYSTEM_STATUS   status                         = DP_API_STATUS_NOT_OK;
    ULONG           prop_index                     = 0;
    DBP_CONTENT_ELEMENT     filter_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_ELEMENT     update_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    filter_property[1]     = {INITIALIZE_DBP_CONTENT_PROPERTY};
    EMD_PLANNER_PROP        dp_planner_prop        = EMD_PLANNER_PROP_MAX;
    DBP_CONTENT_PROPERTY    update_prop[1]         = {INITIALIZE_DBP_CONTENT_PROPERTY};

    filter_content_element.content_property = &filter_property[0];
    DBP_UPDATE_INT_CONTENT_PROP(filter_property, EMD_PLANNER_PROP_PROGRAMID,
              program_id, filter_content_element.num_of_properties);

    /* Link the properties */
    update_content_element.num_of_properties = 1;
    update_content_element.content_property  = &update_prop[0];

    dp_planner_prop = DP_DB_GetPropertyID(PVRDB_DB_TYPE_PLANNER, E_XCATALOG_PROP_XDB_DP_SYNC);

    DBP_UPDATE_INT_CONTENT_PROP(update_prop, dp_planner_prop, XTRUE, prop_index);
    status = DBP_UpdateDVRContent(&filter_content_element, &update_content_element, 1);

    /* To update in PPVR - end */
    if (status != DP_API_STATUS_OK) {
        XDEBUG_LOW_REPORT_1(0u,"Setting E_XCATALOG_PROP_XDB_DP_SYNC failed for program id %d ",program_id);
    }

    return status;
}


static XSTATUS AddProgramIdToUpdateList(XULONG program_id)
{
    UpdatePrgIdList[UpdateListSize++] = program_id;
    return X_OK;
}

/* 1.  If the record is dirty and is to be delted, Delete the entry from data provider */
/* 2.  If xdb has committed any property updates to harddisk in this thread, set the commit flag in DP */

static XSTATUS UpdateDPOnFlushCompletion(TBL *tbl)
{

    XDEBUG_DEFINE_FUNC(UpdateDPOnFlushCompletion)
        XPROGRAM_ID prog_id;
    XSTATUS  stat = X_OK;
    int i =0;

    for (i = 0; i < UpdateListSize; i++) {

        prog_id = UpdatePrgIdList[i];
        if  (strcmp(tbl->init->filename,"Jopa") ==0 )
        {
            stat = Tbl_CommitUpdateToDP(prog_id);
        }
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
        else if (strcmp(tbl->init->filename,"trans") ==0 )
        {
            stat = Tbl_CommitUpdateToTransDP(prog_id);
        }
#endif
        else if  (strcmp(tbl->init->filename,"signup.dbf") ==0 )
        {
            stat =Tbl_CommitUpdateToSignupDB(prog_id);

            /* update should go to signup db */
        }
        XDEBUG_LOW_REPORT_2(0u,"Updated commit flag for  %d  ,status =%d ",prog_id,stat);
    }

    /* Always return ok, as the error is not propagated */
    return X_OK;
}

static XSTATUS Tbl_CommitUpdateToSignupDB(_in_ XULONG program_id)
{


    XULONG  PVRDB_SignUpSessionHandle = DBP_INVALID_SESSION_HANDLE ;
    DBP_XTV_CONTENT_PROPERTY content_list;
    DBP_XTV_CONTENT_ELEMENT property_content;
    XSTATUS stat = X_ERROR;

    stat = DBP_CreateSession(PVRDB_DB_TYPE_SIGNUP,&PVRDB_SignUpSessionHandle);

    if ((stat == X_OK) && (DBP_INVALID_SESSION_HANDLE  != PVRDB_SignUpSessionHandle))
    {
        /*fill up the property list */
        content_list.property_value.integer_value = XTRUE;
        content_list.pvr_property_id = E_XSIGNUP_PROP_XDB_DP_SYNC;
        property_content.num_of_properties = 1;
        property_content.content_property = &content_list;
        stat = DBP_UpdatePropertyInSession(PVRDB_SignUpSessionHandle,program_id,&property_content);
    }

    stat = DBP_CloseSession(PVRDB_SignUpSessionHandle, XTRUE);

    return stat;
}

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT

/*---------------------------------------------------------------------------*/
/** @brief Updates the E_XCATALOG_PROP_XDB_DP_SYNC for the Trans progid in Trans DP
  @param[in] program_id  program id of the entry flushed now
  @return #XSTATUS_OK			  Upon successful completion.
  @return Other #XSTATUS value if an error occurred.
  */
static XSTATUS Tbl_CommitUpdateToTransDP(_in_ XULONG program_id)
{

	XDEBUG_DEFINE_FUNC(Tbl_CommitUpdateToTransDP)

	SYSTEM_STATUS	status						   = DP_API_STATUS_NOT_OK;
	ULONG			prop_index					   = 0;
	DBP_CONTENT_ELEMENT 	filter_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
	DBP_CONTENT_ELEMENT 	update_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
	DBP_CONTENT_PROPERTY	filter_property[1]	   = {INITIALIZE_DBP_CONTENT_PROPERTY};
	EMD_PLANNER_PROP		dp_planner_prop 	   = EMD_TRANSCODE_PROP_MAX;
	DBP_CONTENT_PROPERTY	update_prop[1]		   = {INITIALIZE_DBP_CONTENT_PROPERTY};

	filter_content_element.content_property = &filter_property[0];
	DBP_UPDATE_INT_CONTENT_PROP(filter_property, EMD_TRANSCODE_PROP_TRANSCODEID,
			  program_id, filter_content_element.num_of_properties);

	/* Link the properties */
	update_content_element.num_of_properties = 1;
	update_content_element.content_property  = &update_prop[0];

	dp_planner_prop = DP_DB_GetPropertyID(PVRDB_DB_TYPE_TRANSCODE, E_XCATALOG_PROP_XDB_DP_SYNC);

	DBP_UPDATE_INT_CONTENT_PROP(update_prop, dp_planner_prop, XTRUE, prop_index);
	status = DBP_UpdateTranscodeData(&filter_content_element, &update_content_element, 1);

	/* To update in PPVR - end */
	if (status != DP_API_STATUS_OK) {
		XDEBUG_LOW_REPORT_1(0u,"Setting E_XCATALOG_PROP_XDB_DP_SYNC failed for program id %d ",program_id);
	}

	return status;
}
#endif /* XTVSER_FEATURE_SIDELOADING_SUPPORT */

#endif /* XTVSER_FEATURE_EMD_SUPPORT */
