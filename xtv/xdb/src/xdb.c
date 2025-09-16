/*
	!!! Some form of security should be added before finalizing an API

	TBD -
	1) Change types -
	NOTE: Internal types may not correspond to API. For example a rownum and
	index internally may be XUSHORT and XULONG externally to simplify calls.

	typedef XDB_ROWID
	typedef XDB_ORDER
	typedef XDB_NUMRECS
	typedef XDB_ID

	!!! Some confusion on who should request the semaphore for the functions
	addDb findDb and removeDb, they or their callers?

	!! Since initial load requires QSORT for each index, the degenerative
	load case is O(worse case QSORT=n^2) * max_records * num_indexes.
	Possibly consider Heapsort which has a much better worse case.

	!!! make sure debug prints don't happen in real thing
*/
//#define MODULE_TEST

/******************************************************************************\
  \Include files
\******************************************************************************/
#include "xdebug_ng.h"
#include "xdb_common.h"
#include "dbpower.h"
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
#include "sam.h"
#endif
#include "xtvfsapi.h"
#include "xdb_version.h"
#include "pscser_common.h"
#include "xinit_int.h"
#ifdef USE_OSAL_INTERFACE_API
#include "osal.h"
#endif

/******************************************************************************\
  \Definitions
\******************************************************************************/

XDEBUG_DEFINE_VAR(XDB)
XDEBUG_DEFINE_FILE(__FILE__, XDB)


#ifdef XDEBUG_LEVEL_FATAL_ENABLED
XULONG		holding_thread = 0xFFFFFFFF;
XTIME		acquisition_time;
#endif

struct _xdb_client {
	XDB			*xdb;			// current database
	XBOOL		inuse;			// client is allocated
	XBOOL		readlock;		// client has read lock
	XBOOL		writelock;		// client has write lock
	XULONG		thread_id;		// locker thread id if supported
	XBOOL		multithread;	// client can be accessed from multiple threads
	XBOOL		is_temporary;   // defined for internal use, don't points to any database
};

struct _xdb_cursor {
	TBL			*table;			// current table
	INDEX		*xdb_index;			// current index
	XUSHORT		rownum;			// current record
	XBOOL		inuse;			// cursor is allocated
	XDB_CLIENT	*client;		// cursor belongs to this client
};

typedef enum _xdb_init_state {
	E_XDB_INIT_STATE_UNDEF = 0,
	E_XDB_INIT_STATE_READY,

	E_XDB_INIT_STATE_LAST
}XDB_INIT_STATE;

struct _xdb {
	XDB_INIT		*init;		// ptr back to init data
	TBL				**tables;	// list of table handles
	INDEX			**indexes;	// list of index handles
	XDB_CLIENT		*clients;	// list of client handles
	XDB_CURSOR		*cursors;	// list of database cursors
	XDB_INIT_STATE  init_state;
#ifdef USE_OSAL_INTERFACE_API
    OSAL_MUTEX      write_mutex; //Read and write both uses access_mutex.
    OSAL_MUTEX      read_mutex;   //GetSetPropXXX only uses, read mutex.
#else
	// semaphore
    void            *write_sem; // database write semaphore
    void            *read_sem;  // database read semaphore
#endif
	XSHORT			read_lock_count;  // number of read lockers
	XSHORT			write_lock_count;  // number of write lockers
};

/* Set in the synch progress counter to signal that there is no synchronization process in progress. */
#define XDB_NO_SYNCH_PROGRESS (0xFFFF)

#define _FILE_NAME_ "XDB_VERSION"
/* version string for WHAT.COM */
const char *XDB_VersionString = XTVSER_VERSION_STRING("XDB", XDB_VERSION);

static XUSHORT	num_inits=0;		// calls to XDB_Init- calls to XDB_Term
static XDB		*g_xdbs[XDB_MAXDBS];// global list of all databases
XDB_DEVICE		xdb_dev[XDB_DEVICE_LAST];
static XDB_DEVICE_INFO	xdb_dev_inf[XDEVMAN_MAX_DEVICES];

#ifdef XTVSER_FEATURE_SAFE_REMOVAL
void* ReadSemList[XDB_MAXDBS+1];
void* WriteSemList[XDB_MAXDBS+1];
#endif

/* Progress counter for backup recovery and synch process */
static XUSHORT XdbSynchProgressCounter = XDB_NO_SYNCH_PROGRESS;
static XUSHORT XdbSynchProgressCurrentDb = XDB_LASTDB;

extern XDB_CLIENT* Xcatalog_Xinfo_Client ;

static XBOOL XdbIsEnabled = XFALSE;
static XBOOL XdbStorageIsAccessible = XFALSE;

#ifdef XTVSER_FEATURE_DB_OVER_SQLITE
static flushSqlite Sqlite_Flush = NULL;
#endif

#ifdef XTVSER_FEATURE_SAFE_REMOVAL
static XULONG	mytime=1; // move it here...used for flushing xdb
static XULONG   shutDownTime=0; // move it here...used for flushing xdb
#endif

PRVFUNC XSTATUS XdbCheckTbl (char *pFile_name);
PRVFUNC XSTATUS XdbSetProgressDbId (XUSHORT db_id);
PRVFUNC XSTATUS XDB_Disable(void);
PRVFUNC XSTATUS XDB_Enable(void);
PRVFUNC XSTATUS XDB_DBTermInternal(XUSHORT xdb_id);

#ifdef USE_OSAL_INTERFACE_API
static XSTATUS XdbAccessLock(OSAL_MUTEX mutex)
{
    XSTATUS status = X_ERROR;
    OSAL_STATUS osal_status = OSAL_STATUS_ERROR;

    osal_status = OSAL_LOCK_MUTEX(mutex);
    if (osal_status == OSAL_STATUS_OK)
    {
        status = X_OK;
    }
    else
    {
        status = X_ERROR;
        XDEBUG_HIGH_REPORT_1(0u, "Acquire db access failed! osal_status = %d\n", osal_status);
    }
    return (status);
}

static XSTATUS XdbAccessUnLock(OSAL_MUTEX mutex)
{
    XSTATUS status = X_ERROR;
    OSAL_STATUS osal_status = OSAL_STATUS_ERROR;

    osal_status = OSAL_UNLOCK_MUTEX(mutex);
    if (osal_status == OSAL_STATUS_OK)
    {
        status = X_OK;
    }
    else
    {
        status = X_ERROR;
        XDEBUG_HIGH_REPORT_1(0u, "Release db access failed! osal_status = %d\n", osal_status);
    }
    return (status);
}

static XSTATUS XdbWriteLock(XDB  *xdb, XBOOL  *has_lock, XULONG  *thread_id )
{
    XDEBUG_DEFINE_FUNC(XdbWriteLock)
    XSTATUS status = X_OK;

    status = XdbAccessLock(xdb->write_mutex);
    if(status == X_OK)
    {
        *has_lock  = XTRUE;
        xdb->write_lock_count++;  // bump the write_lock_count
    }

    return (status);
}

static XSTATUS XdbWriteUnlock(XDB  *xdb, XBOOL  *has_lock, XULONG  *thread_id)
{
    XDEBUG_DEFINE_FUNC(XdbWriteUnlock)
    XSTATUS status = X_OK;

    status = XdbAccessUnLock(xdb->write_mutex);

    if(status == X_OK)
    {
        *has_lock  = XFALSE;
        xdb->write_lock_count--;
    }

    return (status);
}

static XSTATUS XdbReadLock(XDB   *xdb)
{
    XDEBUG_DEFINE_FUNC(XdbReadLock)
    XSTATUS status = X_OK;

    status = XdbAccessLock(xdb->read_mutex);

    if ((status == X_OK) && (xdb->read_lock_count == 0 )) {
        status = XdbAccessLock(xdb->write_mutex);
    }

    xdb->read_lock_count++;  // bump the read_lock_count
    
    XDEBUG_HIGH_REPORT_2(0u, "Locking DB for read id=%d, count=%d\n",xdb->init->id, xdb->read_lock_count);
    
   // release the read lock semaphore
   if (status == X_OK)
       status = XdbAccessUnLock(xdb->read_mutex);

    return (status);
}

static XSTATUS XdbReadUnlock(XDB   *xdb)
{
    XDEBUG_DEFINE_FUNC(XdbReadUnlock)
    XSTATUS status = X_OK;

    status = XdbAccessLock(xdb->read_mutex);
    XDEBUG_ASSERT(xdb->read_lock_count);

    if (status == X_OK) {
        xdb->read_lock_count--; // decrement the read_lock_count

        XDEBUG_HIGH_REPORT_2(0u, "Unlocking DB for read id=%d, count=%d\n",xdb->init->id, xdb->read_lock_count);

        // if the read_lock count becomes 0, there are no more read locks
        // so release the write semaphore so threads can write again

        if (xdb->read_lock_count == 0)
        {
            status = XdbAccessUnLock(xdb->write_mutex);
        }
    }

    // release the read semaphore
    if (status == X_OK)
        status = XdbAccessUnLock(xdb->read_mutex);

    return (status);
}
#else
static XSTATUS XdbWriteLock (XDB *xdb, XBOOL *has_lock, XULONG *thread_id )
{
	XDEBUG_DEFINE_FUNC(XdbWriteLock)

	XSTATUS status = X_OK;

	// if this client doesn't have the write_lock from current thread, request it

    if ( ((*thread_id) != DBPORT_CurrentTaskID())  ||  !(*has_lock) )  {

#ifdef SEM_DEBUG
        if (Xcatalog_Xinfo_Client && xdb == Xcatalog_Xinfo_Client->xdb)
			o_printf ("****locked db = %x task=%x \n", xdb,DBPORT_CurrentTaskID());
#endif

		status = X_NDS_OS_RequestSemaphore (xdb->write_sem);
		*thread_id = DBPORT_CurrentTaskID();
		*has_lock  = XTRUE;

#ifdef XDEBUG_LEVEL_FATAL_ENABLED
		holding_thread = *thread_id;
		TDATE_GetCurrent( &acquisition_time );
#endif

#ifdef SEM_DEBUG
		if (Xcatalog_Xinfo_Client && xdb == Xcatalog_Xinfo_Client->xdb)
			o_printf ("****locked 1 db = %x task=%x \n", xdb,DBPORT_CurrentTaskID());
#endif

	} else {
		XDEBUG_ASSERT (xdb->write_lock_count);
	}

	// note: this global access is protected by the write_sem

	xdb->write_lock_count++;  // bump the write_lock_count

	XDEBUG_HIGH_REPORT_2(0u, "Locking DB for write id=%d, count=%d\n",xdb->init->id, xdb->write_lock_count);

	return (status);
}

static XSTATUS XdbWriteUnlock (XDB *xdb, XBOOL *has_lock, XULONG *thread_id )
{
	XDEBUG_DEFINE_FUNC(XdbWriteUnlock)

	XSTATUS status = X_OK;
	// must have a lock to unlock

	if( *has_lock && xdb->write_lock_count )
	{

		// note: this global access is protected by the write_sem

		xdb->write_lock_count--;	// decrement the write_lock_count

		// if the write_lock count becomes 0, the client has really unlocked
		// so release the resource for other blocking clients

		if (!xdb->write_lock_count) {
			*has_lock = XFALSE;
			*thread_id = (XULONG)-1;
			status = X_NDS_OS_ReleaseSemaphore (xdb->write_sem);

#ifdef SEM_DEBUG
			if (Xcatalog_Xinfo_Client && xdb ==  Xcatalog_Xinfo_Client->xdb)
				o_printf ("****unlocked  db = %x task=%x \n",  xdb,DBPORT_CurrentTaskID());
#endif

#ifdef XDEBUG_LEVEL_FATAL_ENABLED
			holding_thread = 0xFFFFFFFF;
#endif
		}
	}

	XDEBUG_HIGH_REPORT_2(0u, "Unlocking DB after write id=%d, count=%d\n",xdb->init->id, xdb->write_lock_count);

	return (status);
}

static XSTATUS XdbReadLock ( XDB	*xdb )
{
	XDEBUG_DEFINE_FUNC(XdbReadLock)

	XSTATUS	status = X_OK;
	// wait on the read semaphore to make sure this logic is not entered
	// by two threads simultaneously
	status = X_NDS_OS_RequestSemaphore (xdb->read_sem);

	// if the read_lock count is 0, there is no read lock yet
	// so acquire the write semaphore now since nobody should
	// write while there are read locks active

	if (!status && !xdb->read_lock_count) {
		status = X_NDS_OS_RequestSemaphore (xdb->write_sem);

#ifdef XDEBUG_LEVEL_FATAL_ENABLED
		holding_thread = DBPORT_CurrentTaskID();
		TDATE_GetCurrent( &acquisition_time );
#endif
	}

	xdb->read_lock_count++;  // bump the read_lock_count

	XDEBUG_HIGH_REPORT_2(0u, "Locking DB for read id=%d, count=%d\n",xdb->init->id, xdb->read_lock_count);

	// release the read lock semaphore
	if (!status)
		status = X_NDS_OS_ReleaseSemaphore (xdb->read_sem);

	return (status);
}

static XSTATUS XdbReadUnlock (XDB *xdb)
{
	XDEBUG_DEFINE_FUNC(XdbReadUnlock)

	XSTATUS	status = X_OK;

	// wait on the read semaphore to make sure this logic is not entered
	// by two threads simultaneously

	status = X_NDS_OS_RequestSemaphore (xdb->read_sem);

	XDEBUG_ASSERT(xdb->read_lock_count);

	if (!status) {

		xdb->read_lock_count--;	// decrement the read_lock_count

		XDEBUG_HIGH_REPORT_2(0u, "Unlocking DB for read id=%d, count=%d\n",xdb->init->id, xdb->read_lock_count);

		// if the read_lock count becomes 0, there are no more read locks
		// so release the write semaphore so threads can write again

		if (!xdb->read_lock_count)
		{
			status = X_NDS_OS_ReleaseSemaphore (xdb->write_sem);

#ifdef XDEBUG_LEVEL_FATAL_ENABLED
			holding_thread = 0xFFFFFFFF;
#endif
		}
	}

	// release the read semaphore
	if (!status)
		status = X_NDS_OS_ReleaseSemaphore (xdb->read_sem);

	return (status);
}
#endif //USE_OSAL_INTERFACE_API


// flush all the tables of a database to the disk
static XSTATUS XdbFlush
(
	XDB	*xdb
)
{
	XDEBUG_DEFINE_FUNC(XdbFlush)

	XSTATUS status = X_OK;
	XUSHORT i;

	XdbReadLock(xdb);

	if(XdbStorageIsAccessible)
	{
		for (i=0; i<xdb->init->num_tables && !status; i++) {
			status = TBL_Flush( xdb->tables [i]);
			XDEBUG_HIGH_REPORT_1 (0u, "flushed \"%s\" to disk\n",xdb->init->tbl_inits[i].filename);
		}
	}

	XdbReadUnlock(xdb);

	return (status);
}

// The flush thread is responsible for flushing changes to all the various
// databases at intervals specified by the database initialization.

static void FlushNext(void)
{
	XDEBUG_DEFINE_FUNC(FlushNext)

	int				i;
	XDB				*xdb;
	XULONG			flush_milli;
	XULONG  		next;
	XULONG  		remainder;
	XULONG  		min_next = 10000;/* compute the minimal time till the next database flushat minimum, recheck flush every 10 seconds*/

#ifndef XTVSER_FEATURE_SAFE_REMOVAL
	static XULONG	mytime=1;
	static XULONG   shutDownTime=0;
#endif

	XBOOL			already_shutdown=XFALSE;
	XSTATUS			status = X_OK;
	XBOOL			wake_up_is_required = XTRUE;
	XBOOL			forced_wake_up_is_done = XFALSE;
	if(xdb_dev[XDB_DEVICE_PRIMARY].type != XDB_DEVICE_UNDEF)
	{
		if(status != X_OK)
		{
			status = X_OK;/* is used by milestones only, in some builds will give warning if will not be used here*/
		}
#ifdef XTVSER_FEATURE_XDB_NO_FLUSH_TO_DISK_AT_SLEEP
		wake_up_is_required = XFALSE;
#endif
		/* if disk is off for longer then MAX_TIME_NO_FLUSH_TO_DISK  then wake up disk to flush tables to disk*/
		if ((wake_up_is_required)&&(shutDownTime >= XDB_CFG_MAX_TIME_NO_FLUSH_TO_DISK))
		{
			XDEBUG_LOW_REPORT_1(0u, "waking up disk because disk is off for %d minutes\n", shutDownTime/MILI_PER_MIN);
			DBPOWER_ON(XDB_DEVICE_PRIMARY)
			forced_wake_up_is_done = XTRUE;

			MIL_LOG_0(status, WAKEUP_DISK__);
		}

		already_shutdown = I2XBOOL(!(DbPowerIsPowerOn (PRIMARY_DEVICE_HANDLE)));
		XDEBUG_HIGH_REPORT_1(0u, "already_shutdown = %d\n", already_shutdown);

		for (i=0; i<XDB_MAXDBS; i++) {

			// lock out access to XDB globals since we are using them here

			//!!! NOTE: This code assumes that databases will not be closed.
			//!!! Need to change xdb to handles including version number.
			//!!! Need a way to reclaim semaphores.
			//!!! Don't use the Xdb sem for this since this will cause deadlock.

			DBUTIL_GetSem(DBUTIL_DATASEM);
			xdb = g_xdbs[i];
			DBUTIL_ReleaseSem(DBUTIL_DATASEM);

			if (xdb && xdb->init_state == E_XDB_INIT_STATE_READY) {

				flush_milli = xdb->init->flush_milli;

				// compute milli till next flush of this database

				remainder = mytime % flush_milli;
				XDEBUG_HIGH_REPORT_4(0u, "XDB_id = %d, mytime = %d, flush_milli = %d, remainder = %d\n",xdb->init->id, mytime, flush_milli, remainder);

				if (remainder == 0) {
						XdbFlush( xdb );
#ifdef XTVSER_FEATURE_DB_OVER_SQLITE
						if( NULL != Sqlite_Flush )
						{
							if( 0 == strcmp(xdb->init->tbl_inits->filename,"Jopa"))
							{
								XDEBUG_LOW_REPORT_1(0u, "Calling sqlite flush from XDB,filename is %s",xdb->init->tbl_inits->filename);
								(*Sqlite_Flush)();
							}
						}
#endif /** XTVSER_FEATURE_DB_OVER_SQLITE  **/
				}
					next = flush_milli - remainder;
					min_next = XMIN( min_next, next );

			}
		}

		// if we're shutting down,
		//		we've flushed everything and no longer need power

		if (forced_wake_up_is_done == XTRUE) {
			DBPOWER_RESTORE(XDB_DEVICE_PRIMARY)
			forced_wake_up_is_done = XFALSE;
		}

		// sleep until the next flush
		XDEBUG_HIGH_REPORT_1(0u, "going to sleep for %d milli\n",min_next);
	}

	X_NDS_OS_Time_Delay ((X_NDS_OS_Time_Tick_Per_Sec()*min_next)/1000);
	mytime += min_next;

	if (already_shutdown){
		/* calculate time no flush occured because disk is off */
		shutDownTime += min_next;
	} else{
		/* reset shutDownTime */
		shutDownTime = 0;
	}
}


// The flush thread is responsible for flushing changes to all the various
// databases at intervals specified by the database initialization.
static void FlushThread(void *_data)
{
	(void)_data;
	for (;;)
	{
		if(XdbIsEnabled == XTRUE)
		{
			FlushNext();
		}
		else
		{
			X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec() * 3 );
		}
	}
}


// assign a new database to the global list of databases
static XSTATUS AddDb
(
	XDB	*xdb
)
{
	XSTATUS status = X_ERROR;
	XUSHORT	i;

	DBUTIL_GetSem(DBUTIL_DATASEM);

	for (i=0; i<XDB_MAXDBS && status; i++) {
		if ( !g_xdbs[i] ) {
			g_xdbs[i] = xdb;
			status = X_OK;
		}
	}

	DBUTIL_ReleaseSem(DBUTIL_DATASEM);

	return (status);
}

// remove a database from the global list of databases
static XSTATUS RemoveDb
(
	XDB	*xdb
)
{
	XSTATUS status = X_ERROR;
	XUSHORT	i;

	for (i=0; i<XDB_MAXDBS && status; i++) {
		if ( g_xdbs[i] == xdb ) {
			g_xdbs[i] = NULL;
			status = X_OK;
		}
	}

	return (status);
}

// find a database by ID in the global list of databases
// The caller of this function should get the xdb_sem semaphore
static XSTATUS FindDb
(
	XUSHORT	xdb_id,
	XDB		**xdb
)
{
	XSTATUS status = X_ERROR;
	XUSHORT	i;

	for (i=0; i<XDB_MAXDBS && status; i++) {
		if ( g_xdbs[i] && g_xdbs[i]->init && g_xdbs[i]->init->id == xdb_id ) {
			*xdb = g_xdbs[i];
			status = X_OK;
		}
	}

	return (status);
}

static XSTATUS XdbDevicesInit(void)
{
	XSTATUS status = XSTATUS_OK;
	XDB_DEVICE_TYPE dev_idx = XDB_DEVICE_UNDEF;
	XUSHORT i = 0;

	for(dev_idx = XDB_DEVICE_UNDEF; dev_idx < XDB_DEVICE_LAST; dev_idx++){
		xdb_dev[dev_idx].type = XDB_DEVICE_UNDEF;
		xdb_dev[dev_idx].p_info = XNULL;
	}

	for(i=0; i<XDEVMAN_MAX_DEVICES; i++)
	{
		xdb_dev_inf[i].power_ref_count = 0;
		xdb_dev_inf[i].handle = XDEVMAN_ILLEGAL_HANDLE;
		strncpy((char*)xdb_dev_inf[i].drive_letter, "", 1);
	}
	return status;
}

// initalize XDB
XSTATUS XDB_Init()
{
    XDEBUG_DEFINE_FUNC(XDB_Init)

	XSTATUS status = XSTATUS_OK;
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
        int i=0;
#endif
	XDEBUG_APIENTER_0(0u,"(void)");
#ifdef XDEBUG_CONFIG_RUNTIME_SUPPORT
    XDEBUG_REGISTER(XDB, XFALSE, NORMAL_DEBUG, XDB_VersionString, XDEBUG_UNIT_TEST_NONE);
#else
	XDEBUG_REGISTER(XDB, XTRUE, NORMAL_DEBUG, XDB_VersionString, XDEBUG_UNIT_TEST_NONE);
#endif


	/* create a semaphore if it hasn't already been created */
	if (status == XSTATUS_OK){
		status = DBUTIL_Init();
	}

	if (status == XSTATUS_OK){
		status = DBUTIL_GetSem(DBUTIL_DATASEM);
	}

	if(num_inits == 0)
	{
		if (!status){

		if (status == XSTATUS_OK){
			status = XdbDevicesInit();
		}

		if (status == XSTATUS_OK){
			status = _XDB_StartFlushThread();
		}
		}

		XdbIsEnabled = XFALSE;
		XdbStorageIsAccessible = XFALSE;

#ifdef XTVSER_FEATURE_SAFE_REMOVAL
	     for (i=0;i<XDB_MAXDBS ;i++) {

         	  ReadSemList[i]= XNULL;
         	  WriteSemList[i]= XNULL;
       	}
#endif


	}

	num_inits++;

	status = DBUTIL_ReleaseSem(DBUTIL_DATASEM);

	XDEBUG_APIEXIT_1(0u, "status: %d", status);
	return (status);
}



XSTATUS XDB_UseDevice(XDEVMAN_LOGICAL_DEVICE_HANDLE handle, XDB_DEVICE_TYPE dev_type)
{
    XDEBUG_DEFINE_FUNC(XDB_UseDevice)

	XSTATUS						stat = X_OK;
	XDEVMAN_LOGICAL_DEVICE_INFO pDeviceInfo;
	int							i;
	XDEBUG_APIENTER_2(0u,"handle: %d, dev_type %d", handle, dev_type);

	if (stat == XSTATUS_OK){
		stat = DBUTIL_GetSem(DBUTIL_POWERSEM);
	}

	xdb_dev[dev_type].type = dev_type;
	for(i = 0; i < XDEVMAN_MAX_DEVICES; i++){
		if(xdb_dev_inf[i].handle == handle || xdb_dev_inf[i].handle == XDEVMAN_ILLEGAL_HANDLE){
			xdb_dev[dev_type].p_info = &(xdb_dev_inf[i]);
			if(xdb_dev_inf[i].handle == XDEVMAN_ILLEGAL_HANDLE){
				xdb_dev_inf[i].handle = handle;
				xdb_dev_inf[i].power_ref_count = 0;
				xdb_dev_inf[i].last_power_state = XFALSE;

				stat = XDEVMAN_GetDeviceInfo(handle, &pDeviceInfo);
				if(stat == X_OK){
				int drive_letter_len = strlen((char*)pDeviceInfo.deviceSpec.diskInfo.driveLetter);
					strncpy((char*)xdb_dev_inf[i].drive_letter,
						(char*)pDeviceInfo.deviceSpec.diskInfo.driveLetter, drive_letter_len);
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
                    xdb_dev_inf[i].drive_letter[drive_letter_len] = '/';
#else
					xdb_dev_inf[i].drive_letter[drive_letter_len] = '\\';
#endif
					xdb_dev_inf[i].drive_letter[drive_letter_len + 1] = '\0';
				}
			}
			break;
		}
	}
	stat = DBUTIL_ReleaseSem(DBUTIL_POWERSEM);

	XDEBUG_APIEXIT_1(0u, "status: %d", stat);
	return stat;
}

// terminate XDB
// !!! this is not fully implemented
XSTATUS XDB_Term()
{
    XDEBUG_DEFINE_FUNC(XDB_Term)
	XSTATUS status = X_OK;

	XDEBUG_APIENTER_0(0u,"(void)");
	XDEBUG_APIENTER_0(0u,"(void)");
	if (!status)
		status = DBUTIL_GetSem(DBUTIL_DATASEM);

	if (!status)
		num_inits--;

	if (!status)
		status = DBUTIL_ReleaseSem(DBUTIL_DATASEM);

	if (!num_inits && !status) {
		;
		//status = X_NDS_OS_DestroySemaphore(xdb_sem);
	}

	XDEBUG_APIEXIT_1(0u, "status: %d", status);
	XDEBUG_APIEXIT_1(0u, "status: %d", status);
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XDB_EnterMode(XSYSTEM_MODE_BITMASK mode,
							  XSYSTEM_MODE_ACTION action,
							  XINIT_CHANGE_MODE_CALLBACK cb_func,
							  XULONG compTag)
{
	XDEBUG_DEFINE_FUNC(XDB_EnterMode)

	XSTATUS stat = XSTATUS_OK;

	if ((mode & (E_XMODE_DB))==0)
	{
		if (action == E_XMODE_ACTION_RUN)
		{
			stat = XDB_Disable();
			XERR_GO(stat == XSTATUS_OK);
		}
	}
	else
	{
		/* xdb should be ready at Prepare stage due to the XDB_DBInit
		function used by other components in the prepare stage */
		if (action == E_XMODE_ACTION_PREPARE)
		{
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
      	    XdbDevicesInit();
#endif
			stat = XDB_Enable();
			XERR_GO(stat == XSTATUS_OK);
		}
	}

XDEBUG_EXIT_POINT;

	XDEBUG_HIGH_REPORT_3(0u, "mode requested = %d, action = %d, stat = %d", mode, action, stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XDB_StopDeviceActivity(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice,
									   XSTOP_DEVICE_REASON reason,
									   XINIT_STOP_DEVICE_CALLBACK cb_func,
									   XULONG compTag)
{
	XSTATUS status = X_ERROR;
	XSTATUS stat = X_OK;
	XUSHORT	i = 0;
	XUSHORT j = 0;
	XBOOL			forced_wake_up_is_done = XFALSE;

	if (!status)
		status = DBUTIL_GetSem(DBUTIL_DATASEM);

	if(XdbStorageIsAccessible)
	{
		/* temporary patch until merge from Shrek 1 with disk accessibility */
		/* Force wake up function is changed with the merge to main */

			DBPOWER_ON(XDB_DEVICE_PRIMARY)
			forced_wake_up_is_done = XTRUE;

		for (i=0; i<XDB_MAXDBS && (stat == X_OK); i++)
		{
			if ( g_xdbs[i] && g_xdbs[i]->init)
			{
				/*Do not flush the DB if it is not ready (not fully initialized)*/
				if(g_xdbs[i]->init_state == E_XDB_INIT_STATE_READY) {
					if (stat == X_OK)
						stat = XdbFlush(g_xdbs[i]);
				}

				/* free all the tables */
				for (j=0; j<g_xdbs[i]->init->num_tables && !stat; j++)
				{
					/* in the future should be replaced by TBL_StopDeviceActivity */
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
                    stat = TBL_StopDeviceActivity(g_xdbs[i]->tables[j]);
#else
					stat = TBL_Term(g_xdbs[i]->tables[j]);

#endif
				}
			}
		}
		/*Shutdown*/
		if (forced_wake_up_is_done == XTRUE) {
			DBPOWER_RESTORE(XDB_DEVICE_PRIMARY)
			forced_wake_up_is_done = XFALSE;
			}

		XdbStorageIsAccessible = XFALSE;
	}
	if (!status)
		DBUTIL_ReleaseSem(DBUTIL_DATASEM);

	return stat;
}


//the old API
XSTATUS XDB_DBInit(XDB_INIT	*init)
{
	XDEBUG_DEFINE_FUNC(XDB_DBInit)

	XSTATUS		status = X_OK;
	XDEBUG_APIENTER_8(0u,"XDB_INIT:[id: %d, version: %d, num_tables: %d, num_indexes: %d, num_cursors: %d,"
		"num_clients: %d, max_lock_milli: %d, flush_milli: %d]",
		init->id, init->version, init->tbl_inits, init->num_indexes, init->num_cursors, init->num_clients,
		init->max_lock_milli, init->flush_milli);

	if(XdbStorageIsAccessible)
	{
		status = XDB_StartDBInit(init);

		if(X_OK == status){
			status = XDB_FinishDBInit(init);
		}
	}
	else
	{
		XDEBUG_ASSERT_ZERO("Device is not accessible");
		status = X_ERROR;
	}

	XDEBUG_APIEXIT_1(0u, "status: %d", status);
	return status;
}

// Allocate resources. Do a small portion of the tables initialization in order to allow the setting of
// default values
XSTATUS XDB_StartDBInit(
	XDB_INIT	*init
)
{
	XDEBUG_DEFINE_FUNC(XDB_StartDBInit)

	XDB			*xdb;
	XSTATUS		status = X_OK;
	XUSHORT		i;
	XDEBUG_APIENTER_8(0u,"XDB_INIT:[id: %d, version: %d, num_tables: %d, num_indexes: %d, num_cursors: %d,"
		"num_clients: %d, max_lock_milli: %d, flush_milli: %d]",
		init->id, init->version, init->tbl_inits, init->num_indexes, init->num_cursors, init->num_clients,
		init->max_lock_milli, init->flush_milli);

	if(xdb_dev[XDB_DEVICE_PRIMARY].type != XDB_DEVICE_PRIMARY){
		status = X_ERROR;
		XDEBUG_ASSERT(0);
	}

#ifdef XDB_PREVIOUS_ENGINE_VERSION_SUPPORT

	if(xdb_dev[XDB_DEVICE_ROLLBACK].type != XDB_DEVICE_ROLLBACK){
		status = X_ERROR;
		XDEBUG_ASSERT(0);
	}
#endif

	if(xdb_dev[XDB_DEVICE_TEMP].type != XDB_DEVICE_TEMP){
		status = X_ERROR;
		XDEBUG_ASSERT(0);
	}
#ifdef XDB_FEATURE_BACKUP_ENABLED
	for (i=0; i<init->num_tables; i++) {
		if(((init->tbl_inits)+i)->is_use_backup == XTRUE && xdb_dev[XDB_DEVICE_BACKUP].type != XDB_DEVICE_BACKUP){
			status = X_ERROR;
			XDEBUG_ASSERT(0);
		}
	}
#endif

	if(XdbStorageIsAccessible)
	{
		XdbSetProgressDbId (init->id);

		/* allocate memory for the xdb control structure and set to null */

		xdb = (XDB *)DBPORT_Calloc(sizeof(XDB),1);
		xdb->init_state = E_XDB_INIT_STATE_UNDEF;

		/* link it back to the init structure for convenience */

		xdb->init = init;

		/* allocate memory for the tbl handles */

		xdb->tables = (TBL **)DBPORT_Calloc(sizeof(TBL *), init->num_tables);

		/* allocate memory for the index handles */

		xdb->indexes = (INDEX **)DBPORT_Calloc(sizeof(INDEX *), init->num_indexes);

		/* allocate space for database clients */

		xdb->clients = (XDB_CLIENT *)DBPORT_Calloc(sizeof(XDB_CLIENT), init->num_clients);

		/* allocate space for database cursors */

		xdb->cursors = (XDB_CURSOR *)DBPORT_Calloc(sizeof(XDB_CURSOR), init->num_cursors);

		/* allocate all the tables, make sure their IDs are correct */

		for (i=0; i<init->num_tables && !status; i++) {

			/* the ID must be equal to the index of the table in the database */

			XDEBUG_ASSERT (i == init->tbl_inits[i].id);

			status = TBL_StartInit(xdb->tables+i, init->tbl_inits+i);
		}

		/* assign the new database to the global list of databases */

		if (!status) {
			status = AddDb (xdb);
		}
	}
	else
	{
		XDEBUG_ASSERT_ZERO("Device is not accessible");
		status = X_ERROR;
	}
	return status;
}

//Add the default properties values to the default records of each table
XSTATUS XDB_AddDefaultValues(XULONG				*nPropertyIDs,
							 XDB_DEFAULT_VALUE	*pDefaultValues,
							 XULONG				size,
							 XUSHORT			tbl_id,
							 XDB_INIT			*init)
{
	XDEBUG_DEFINE_FUNC(XDB_AddDefaultValues)

	XDB			*xdb;
	XSTATUS		status = X_OK;
	XDEBUG_APIENTER_2(0u,"size: %d, tbl_id: %d", size, tbl_id);

	if(XdbStorageIsAccessible)
	{
		status = FindDb(init->id, &xdb);
		if(!status && size){
			status = TBL_AddDefaultValues(nPropertyIDs, pDefaultValues, size, *(xdb->tables + tbl_id));
		}
	}
	else
	{
		XDEBUG_ASSERT_ZERO("Device is not accessible");
		status = X_ERROR;
	}
		XDEBUG_APIEXIT_1(0u, "status: %d", status);
	return status;
}

//Finish the allocation and initialization of the tables and the index.
XSTATUS XDB_FinishDBInit(
				   XDB_INIT	*init
				   )
{
	XDEBUG_DEFINE_FUNC(XDB_FinishDBInit)

	XDB			*xdb;
	INDEX_INIT	index_init;
	XSTATUS		status = X_OK;
	XUSHORT		i;
	XDEBUG_APIENTER_8(0u,"XDB_INIT:[id: %d, version: %d, num_tables: %d, num_indexes: %d, num_cursors: %d,"
		"num_clients: %d, max_lock_milli: %d, flush_milli: %d]",
		init->id, init->version, init->tbl_inits, init->num_indexes, init->num_cursors, init->num_clients,
		init->max_lock_milli, init->flush_milli);

	if(XdbStorageIsAccessible)
	{
		DBPOWER_ON(XDB_DEVICE_PRIMARY)
#ifdef XDB_FEATURE_BACKUP_ENABLED
	for (i=0; i<init->num_tables; i++) {
		if(((init->tbl_inits)+i)->is_use_backup == XTRUE){
			DBPOWER_ON(XDB_DEVICE_BACKUP)
		}
	}
#endif
#ifdef XDB_PREVIOUS_ENGINE_VERSION_SUPPORT
	DBPOWER_ON(XDB_DEVICE_ROLLBACK)
#endif
	DBPOWER_ON(XDB_DEVICE_TEMP)


		status = FindDb(init->id, &xdb);

		for (i=0; i<init->num_tables && !status; i++) {

			status = TBL_FinishInit(xdb->tables+i);
		}

		/* allocate all the indexes, make sure their IDs are correct */

		for (i=0; i<init->num_indexes && !status; i++) {

			/* the ID must be equal to the index of the index in the database */

			XDEBUG_ASSERT (i == init->index_inits[i].id);

			memcpy(&index_init, init->index_inits+i, sizeof(index_init));
			index_init._tbl = xdb->tables[index_init.table_id];

			status = INDEX_Init(xdb->indexes+i, &index_init);
		}

		/* create semaphores for read and write locking */
		if (!status)
#ifdef USE_OSAL_INTERFACE_API
        {
            if(OSAL_CreateMutex(&xdb->read_mutex,NULL) != OSAL_STATUS_OK)
            {
                status = X_ERROR;
                XDEBUG_HIGH_REPORT_1(0u, "create read mutex failed! osal_status = %d\n", osal_status);
            }
        }
#else
	#ifndef SEM_DEBUG
      #ifdef XTVSER_FEATURE_SAFE_REMOVAL
           if (ReadSemList[init->id] == XNULL){
		status = X_NDS_OS_CreateSemaphore (&(xdb->read_sem), 1);
                ReadSemList[init->id]=xdb->read_sem;

           }else
           {
             xdb->read_sem=ReadSemList[init->id];
           }
      #else
            status = X_NDS_OS_CreateSemaphore (&(xdb->read_sem), 1);
      #endif
	#else
		status = X_NDS_OS_CreateSemaphore (&(xdb->read_sem), 1,"XDB::read_sem");
	#endif
#endif
		if (!status)
#ifdef USE_OSAL_INTERFACE_API
        {
            if(OSAL_CreateMutex(&xdb->write_mutex,NULL) != OSAL_STATUS_OK)
            {
                status = X_ERROR;
                XDEBUG_HIGH_REPORT_1(0u, "create read mutex failed! osal_status = %d\n", osal_status);
            }
        }
#else
	#ifndef SEM_DEBUG
      #ifdef XTVSER_FEATURE_SAFE_REMOVAL
        if (WriteSemList[init->id] == XNULL){
		    status = X_NDS_OS_CreateSemaphore (&(xdb->write_sem), 1);
             WriteSemList[init->id] = xdb->write_sem;
        }
        else
        {
               xdb->write_sem =  WriteSemList[init->id];
        }
      #else
	   status = X_NDS_OS_CreateSemaphore (&(xdb->write_sem), 1);
      #endif
	#else
		status = X_NDS_OS_CreateSemaphore (&(xdb->write_sem), 1,"XDB::write_sem");
	#endif
#endif

		DBPOWER_RESTORE(XDB_DEVICE_PRIMARY)
#ifdef XDB_FEATURE_BACKUP_ENABLED
	for (i=0; i<init->num_tables; i++) {
		if(((init->tbl_inits)+i)->is_use_backup == XTRUE){
			DBPOWER_RESTORE(XDB_DEVICE_BACKUP)
		}
	}
#endif
#ifdef XDB_PREVIOUS_ENGINE_VERSION_SUPPORT
	DBPOWER_RESTORE(XDB_DEVICE_ROLLBACK)
#endif
	DBPOWER_RESTORE(XDB_DEVICE_TEMP)

		/*Set the DB state as READY only in case of successful initialization*/
		if(!status)
			xdb->init_state = E_XDB_INIT_STATE_READY;
	}
	else
	{
		XDEBUG_ASSERT_ZERO("Device is not accessible");
		status = X_ERROR;
	}

	XDEBUG_APIEXIT_1(0u, "status: %d", status);
	return (status);
}

XSTATUS XDB_GetLastAssignedSequenceID(XUSHORT xdb_id,XUSHORT tbl_id,XULONG *pLastSeqID)
{
    XDEBUG_DEFINE_FUNC(XDB_GetLastAssignedSequenceID)
    XSTATUS     status = X_ERROR;
    XDB         *xdb = NULL;
    XDB_INIT    *init = NULL;
    XUSHORT     i;

    if(NULL != pLastSeqID)
    {
        status = FindDb(xdb_id, &xdb);

        if((X_OK == status) && (E_XDB_INIT_STATE_READY == xdb->init_state))
        {
            init = xdb->init;
            for (i=0; i<init->num_tables && !status; i++)
            {
                if(tbl_id == ((init->tbl_inits)+i)->id)
                {
                    *pLastSeqID = (*(xdb->tables+i))->max_sequence;
                }
            }
        }
    }
    return status;
}

// close and free resources associated with a particular database
// !!!not fully implemented

XSTATUS XDB_DBTerm(XUSHORT xdb_id)
{
	XDEBUG_DEFINE_FUNC(XDB_DBTerm)
	XSTATUS status = X_OK;

	DBUTIL_GetSem(DBUTIL_DATASEM);

	status = XDB_DBTermInternal(xdb_id);

	DBUTIL_ReleaseSem(DBUTIL_DATASEM);

	return status;
}

PRVFUNC XSTATUS XDB_DBTermInternal(XUSHORT xdb_id)
{
    XDEBUG_DEFINE_FUNC(XDB_DBTermInternal)

    XSTATUS		status = X_OK;
    XDB         *xdb = NULL;
    XUSHORT     i;
    TBL         *tbl;

    status = FindDb(xdb_id, &xdb);

    /* If db not available can return success as it is already removed. */
    /*	 1) Db open fails because of HDD/Db corruption */
    /*	 2) Box is trying to revert to degraded mode */
    /*	 3) Crashes are seen because of invalid pointers */
    /*	 4) Null pointer check is done to resolve the issue */

    if(status == X_ERROR)
        return X_OK;

	/* remove the database to the global list of databases */

	if (!status)
		status = RemoveDb (xdb);

        /* flush all the tables of a database to the disk */

	if(XdbStorageIsAccessible)
	{
		/*Do not flush the DB if it is not ready (not fully initialized)*/
		if(xdb->init_state == E_XDB_INIT_STATE_READY) {
			if (!status)
				status = XdbFlush(xdb);
		}

		/* free all the tables */
#ifndef XTVSER_FEATURE_SAFE_REMOVAL
		for (i=0; i<xdb->init->num_tables && !status; i++) {
			status = TBL_Term(xdb->tables[i]);
    				DBPORT_Free(xdb->tables[i]);
		}
#endif
	}

#ifdef XTVSER_FEATURE_SAFE_REMOVAL
    /* free all the tables */
    /* moved this loop outside if(XdbStorageIsAccessible)*/
    for (i=0; i<xdb->init->num_tables && !status; i++)
    {
			status = TBL_Term(xdb->tables[i]);
     		DBPORT_Free(xdb->tables[i]);

	}
#endif


	/* free all the indexes */

	for (i=0; i<xdb->init->num_indexes && !status; i++) {
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
		status = INDEX_Term(xdb->indexes[i]);
#else
		status = INDEX_Term();
#endif

		DBPORT_Free(xdb->indexes[i]);
	}

	/* destroy semaphores for read and write locking */
    /* X_NDS_OS_DestroySemaphore (sem) is not defined yet*/
//	if (!status)
//		status = X_NDS_OS_DestroySemaphore (xdb->read_sem);

//	if (!status)
//		status = X_NDS_OS_DestroySemaphore (xdb->write_sem);


	/* free allocated memory */

	DBPORT_Free(xdb->tables);
	DBPORT_Free(xdb->indexes);
	DBPORT_Free(xdb->clients);
	DBPORT_Free(xdb->cursors);
	DBPORT_Free(xdb);

	XDEBUG_APIEXIT_1(0u, "status: %d", status);
	XDEBUG_APIEXIT_1(0u, "status: %d", status);
	return (status);
}

/*===========================================================================*/
XSTATUS XDB_GetSynchProgress(
	XBOOL			*pIs_synch,
	XUSHORT			*pXdb_id,
	XUSHORT			*pRow_num
)
{
	/* NOTE: Function assumes that only one DB is initialized at a time */
	XDEBUG_DEFINE_FUNC(XDB_GetSynchProgress)

	XSTATUS			status = XSTATUS_OK;
	XDEBUG_APIENTER_0(0u, "(only out params)");

	if (XdbSynchProgressCounter != XDB_NO_SYNCH_PROGRESS) {
		*pIs_synch = XTRUE;
		*pXdb_id = XdbSynchProgressCurrentDb;
		*pRow_num = XdbSynchProgressCounter;
	} else {
		*pIs_synch = XFALSE;
	}

	XDEBUG_APIEXIT_4(0u, "XBOOL pIs_synch: %d, pXdb_id: %d, pRow_num: %d, status: %d",
		*pIs_synch, *pXdb_id, *pRow_num, status);
	return status;
}

/*===========================================================================*/
XSTATUS _XDB_SetSynchProgress(
	XBOOL			is_synch,
	XUSHORT			row_num
)
{
	/* NOTE: Function assumes that only one DB is initialized at a time */
	XDEBUG_DEFINE_FUNC(_XDB_SetSynchProgress)

	XSTATUS			status = XSTATUS_OK;

	if (is_synch == XTRUE) {
		XdbSynchProgressCounter = row_num;
	} else {
		XdbSynchProgressCounter = XDB_NO_SYNCH_PROGRESS;
	}

	return status;
}

/*---------------------------------------------------------------------------*/
/** @brief Set current db id being handled.
    @param[in] db_id  Current DB being handled.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PRVFUNC XSTATUS XdbSetProgressDbId (XUSHORT db_id) {
	XdbSynchProgressCurrentDb = db_id;
	return XSTATUS_OK;
}

PUBFUNC XUSHORT XdbGetProgressDbId(XUSHORT *db_id)
{

    XSTATUS stat = X_ERROR;

    if (XdbSynchProgressCurrentDb != XDB_LASTDB)
    {
     *db_id =  XdbSynchProgressCurrentDb;
      stat = X_OK;
    }

    return stat;
}

/*===========================================================================*/
XSTATUS XDB_CheckDbs(void)
{
	XDEBUG_DEFINE_FUNC(XDB_CheckDbs)

	XSTATUS			status = XSTATUS_OK;
	xtvfsStatusObject fs_stat_object; /* FS object containing file information */
	XBOOL is_check_success = XTRUE; /* whether checks have been successful */
	char pExtension[XDB_MAX_EXTENSION_SIZE];
	char pSearchCondition[XDB_MAX_EXTENSION_SIZE+2];
	XDEBUG_APIENTER_0(0u, "(void)");

	/* !!!! PATCH !!!! this code is based on hard-coded file names - should be fixed to call clients and have them do the
	 recovery. Also, it ignores timeout issues. */
	/* loop over all other DB files and check the DB */
	TBL_GetExtension(TBL_ENGINE_VERSION, pExtension);

	sprintf(pSearchCondition,"*.%s",pExtension);
#if (defined XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT) || (defined XTVSER_FEATURE_USE_TMPFS)
    status = SAM_GFirst(XDB_SAM_CLIENT_ID ,&fs_stat_object,pSearchCondition);
#else
	status = XTVFS_GFirst (&fs_stat_object, pSearchCondition);
#endif
	if (status != XSTATUS_OK) {
#if (defined XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT) || (defined XTVSER_FEATURE_USE_TMPFS)
        SAM_GDone(  XDB_SAM_CLIENT_ID, &fs_stat_object);
#else
		XTVFS_GDone (&fs_stat_object);
#endif
	}
	XERR_OK_GO(status);
#if (defined XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT) || (defined XTVSER_FEATURE_USE_TMPFS)
    do {
            status = XdbCheckTbl(fs_stat_object.filename);
            if (status != XSTATUS_OK) {
                is_check_success = XFALSE;
                status = XSTATUS_OK; /* ignore status because we want to continue fixing other DBs */
            }
        } while (SAM_GNext( XDB_SAM_CLIENT_ID,&fs_stat_object) == XSTATUS_OK);
        SAM_GDone (XDB_SAM_CLIENT_ID,&fs_stat_object);
#else
	do {
		status = XdbCheckTbl(fs_stat_object.filename);
		if (status != XSTATUS_OK) {
			is_check_success = XFALSE;
			status = XSTATUS_OK; /* ignore status because we want to continue fixing other DBs */
		}
	} while (XTVFS_GNext(&fs_stat_object) == XSTATUS_OK);
	XTVFS_GDone (&fs_stat_object);
#endif

	XDEBUG_EXIT_POINT;
	if ((status == XSTATUS_OK) && (is_check_success == XFALSE)) {
		status = XDB_ERR_RECOVERY_FAILED;
	}
    XDEBUG_LOW_REPORT_1(0u, "ended. status = 0x%x", status);
	XDEBUG_APIEXIT_1(0u, "status: %d", status);
	return (status);
}

/*---------------------------------------------------------------------------*/
/** @brief Check a single table file for being synchronized.
    @param[in] tbl  Structure of table data.
    @param[in] init  Initialization structure of table with new version.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PRVFUNC XSTATUS XdbCheckTbl (char *pFile_name)
/*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XdbCheckTbl)

	XSTATUS	status = XSTATUS_OK;
	XBOOL	is_tbl_ok = XFALSE;
	int i=0,j=0;

	/* First check if table already opened - if it is, then we can assume it was checked on init and was OK */
	for (i=0; i<XDB_MAXDBS && (!is_tbl_ok); i++) {
		if (g_xdbs[i] != XNULL) {
			for (j = 0; j < g_xdbs[i]->init->num_tables && (!is_tbl_ok); j++) {
				if ((g_xdbs[i]->tables[j] != XNULL) && (TBL_IsFile (g_xdbs[i]->tables[j], pFile_name))) {
					/* if TBL is open for this DB */
					is_tbl_ok = XTRUE;
				}
			}
		}
	}
	/* If not yet opened, check file directly. */
	if (is_tbl_ok == XFALSE) {
		status = TBL_CheckTbl (pFile_name);
		if (status == XSTATUS_OK) {
			is_tbl_ok = XTRUE;
		}
	}
    XDEBUG_LOW_REPORT_3(0u, "ended. is_tbl_ok = %d, pFile_name = %s status = 0x%x", is_tbl_ok, pFile_name, status);
	return status;
}

XSTATUS XDB_Delete(char *filename)
{
    XDEBUG_DEFINE_FUNC(XDB_Term)
	char pTempName[TBL_MAX_NAME];  /* name of backup file */
	XSTATUS status = XSTATUS_OK;
	XBOOL	isExist = XFALSE;
	XDEBUG_APIENTER_1(0u, "filename %s", filename);

#ifdef XDB_PREVIOUS_ENGINE_VERSION_SUPPORT
	TBL_GetFileName(filename, XDB_PREVIOUS_ENGINE_VERSION, pTempName);
	/* delete rollback support file */
    DBPORT_FileIsExist(pTempName, XDB_DEVICE_ROLLBACK, &isExist);
    XDEBUG_LOW_REPORT_2(0u, " filename:%s isExist:%d", pTempName,isExist);
    if(isExist)
    {
    	XDEBUG_LOW_REPORT_1(0u, "deleting filename:%s", pTempName);
	DBPORT_FileDelete(pTempName, XDB_DEVICE_ROLLBACK);
    	isExist = XFALSE;
    }
#endif

#ifdef XDB_FEATURE_BACKUP_ENABLED
	/* delete backup file */
	TBL_GetBackupFileName (filename, TBL_ENGINE_VERSION, pTempName);
    DBPORT_FileIsExist(pTempName, XDB_DEVICE_BACKUP, &isExist);
    XDEBUG_LOW_REPORT_2(0u, " filename:%s isExist:%d", pTempName,isExist);
    if(isExist)
    {
        XDEBUG_LOW_REPORT_1(0u, "deleting filename:%s", pTempName);
	DBPORT_FileDelete(pTempName, XDB_DEVICE_BACKUP);
    	isExist = XFALSE;
	}
#endif

	/* delete original file */
	TBL_GetFileName (filename, TBL_ENGINE_VERSION, pTempName);
    DBPORT_FileIsExist(pTempName, XDB_DEVICE_PRIMARY, &isExist);
    XDEBUG_LOW_REPORT_2(0u, " filename:%s isExist:%d", pTempName,isExist);
    if(isExist)
    {
        XDEBUG_LOW_REPORT_1(0u, "deleting filename:%s", pTempName);
	DBPORT_FileDelete(pTempName, XDB_DEVICE_PRIMARY);
    	isExist = XFALSE;
    }
	XDEBUG_APIEXIT_1(0u, "status: %d", status);
	return status;
}

// return the original database initialization info

XSTATUS XDB_DBGetInit(
	XDB_CLIENT	*client,
	XDB_INIT	**init
)
{
	XDEBUG_DEFINE_FUNC(XDB_DBGetInit)

	XSTATUS status = X_OK;

	XDEBUG_ASSERT (client && client->xdb && init);

	*init = client->xdb->init;

	return (status);
}

XSTATUS XDB_ClientAdd
(
	XUSHORT			xdb_id,
	XDB_CLIENT		**client,
	XBOOL			multithread
)
{
	XDEBUG_DEFINE_FUNC(XDB_ClientAdd)

	XSTATUS status = X_ERROR;
	XDB		*xdb;
	XUSHORT	i;
	XDEBUG_APIENTER_1(0u, "xdb_id: %d", xdb_id);

	XDEBUG_ASSERT(client);

	*client = NULL;

	DBUTIL_GetSem(DBUTIL_DATASEM);

	// find the database by the ID

	status = FindDb( xdb_id, &xdb );

	// find a free client structure on the database

	if (!status) {
		for (i=0; i<xdb->init->num_clients && !(*client); i++) {
			if (!xdb->clients[i].inuse) {
				(*client) = xdb->clients + i;
				(*client)->inuse = XTRUE;
				(*client)->xdb = xdb;
				(*client)->thread_id = DBPORT_CurrentTaskID();
				(*client)->multithread = multithread;
				(*client)->is_temporary = XFALSE;
				status = X_OK;
			}
		}
	}

	if (!*client)
		status = X_ERROR;

	DBUTIL_ReleaseSem(DBUTIL_DATASEM);

	XDEBUG_APIEXIT_1(0u, "status: %d", status);
	return (status);
}

XSTATUS XDB_ClientRemove
(
	XDB_CLIENT		*client
)
{
	XDEBUG_DEFINE_FUNC(XDB_ClientRemove)
	XDEBUG_APIENTER_0(0u, "removing client");

	XDEBUG_ASSERT (client);

#ifdef XDB_THREAD_DEBUG
	client->thread_id = -1;
#endif
	client->inuse = XFALSE;

	XDEBUG_APIEXIT_1(0u, "status: %d", X_OK);
	return (X_OK);
}

XSTATUS XDB_CursorAdd
(
	XDB_CLIENT		*client,
	XDB_CURSOR		**cursor
)
{
	XDEBUG_DEFINE_FUNC(XDB_CursorAdd)

	XSTATUS status = X_OK;
	XDB		*xdb;
	XUSHORT	i;
	XDEBUG_APIENTER_0(0u, "adding cursor");

	XDEBUG_ASSERT (cursor && client);

	XDEBUG_ASSERT (client->xdb);

	*cursor = NULL;
	xdb = client->xdb;

	DBUTIL_GetSem(DBUTIL_DATASEM);

	// find a free cursor structure on the database

	if (!status) {
		for (i=0; i<xdb->init->num_cursors && !(*cursor); i++) {
			if (!xdb->cursors[i].inuse) {
				(*cursor) = xdb->cursors + i;
				(*cursor)->inuse = XTRUE;
				(*cursor)->client = client;
				status = X_OK;
			}
		}
	}

	if (!*cursor)
		status = X_ERROR;

	DBUTIL_ReleaseSem(DBUTIL_DATASEM);

	XDEBUG_APIEXIT_1(0u, "status: %d", status);
	return (status);
}

XSTATUS XDB_CursorGetClient(
	XDB_CURSOR		*cursor,
	XDB_CLIENT		**client
)
{
	XDEBUG_DEFINE_FUNC(XDB_CursorGetClient)
	XSTATUS status = X_OK;
	XDEBUG_APIENTER_0(0u, "getting cursor");

	*client = cursor->client;

	XDEBUG_APIEXIT_1(0u, "status: %d", status);
	return (status);
}

XSTATUS XDB_CursorRemove
(
	XDB_CURSOR		*cursor
)
{
	XDEBUG_DEFINE_FUNC(XDB_CursorRemove)
	XDEBUG_APIENTER_0(0u, "removing cursor");

	XDEBUG_ASSERT(cursor && cursor->client);

	XDEBUG_ASSERT (cursor->client->xdb);

	cursor->inuse = XFALSE;

	XDEBUG_APIEXIT_1(0u, "status: %d", X_OK);
	return (X_OK);
}

XSTATUS XDB_CursorSetTable
(
	XDB_CURSOR		*cursor,
	XUSHORT			table_id
)
{
	XDEBUG_DEFINE_FUNC(XDB_CursorSetTable)

	XSTATUS		status = X_OK;
	XDB_CLIENT	*client;
	XDEBUG_APIENTER_1(0u, "table_id: %d", table_id);

	XDEBUG_ASSERT(cursor && cursor->client);

	client = cursor->client;

	XDEBUG_ASSERT(table_id < client->xdb->init->num_tables);

	cursor->table = client->xdb->tables[table_id];

	XDEBUG_APIEXIT_1(0u, "status: %d", status);
	return (status);
}

XSTATUS XDB_CursorGetTable
(
	XDB_CURSOR		*cursor,
	XUSHORT			*table_id
)
{
	XDEBUG_DEFINE_FUNC(XDB_CursorGetTable)

	XSTATUS		status;
	TBL_INIT	*init;
	XDEBUG_APIENTER_0(0u, "getting table id from cursor");

	XDEBUG_ASSERT(cursor && cursor->table && table_id);

	status = TBL_GetInit(cursor->table, &init);

	*table_id = init->id;

	XDEBUG_APIEXIT_2(0u, "table_id: %d, status: %d", *table_id, status);
	return (status);
}

XSTATUS XDB_CursorSetIndex
(
	XDB_CURSOR		*cursor,
	XUSHORT			index_id
)
{
	XDEBUG_DEFINE_FUNC(XDB_CursorSetIndex)

	XSTATUS		status = X_OK;
	XDB_CLIENT	*client;
	XDEBUG_APIENTER_1(0u, "index_id: %d", index_id);

	XDEBUG_ASSERT(cursor && cursor->client);

	client = cursor->client;

	XDEBUG_ASSERT(index_id < client->xdb->init->num_indexes);

	cursor->xdb_index = client->xdb->indexes[index_id];

INDEX_SetCursor(client->xdb->indexes[index_id], &cursor);

	XDEBUG_APIEXIT_1(0u, "status: %d", status);

	return (status);
}
XSTATUS XDB_CursorResetIndex(XDB_CURSOR		*cursor)
{
	XSTATUS		status = X_OK;
	XDB_CLIENT	*client;
    XUSHORT index_id;

	XDEBUG_ASSERT(cursor && cursor->client);

    client = cursor->client;

    XDB_CursorGetIndex(cursor,&index_id);


    INDEX_ResetCursor(client->xdb->indexes[index_id]);

	return status;

}

XSTATUS XDB_CursorGetIndex
(
	XDB_CURSOR		*cursor,
	XUSHORT			*index_id
)
{
	XDEBUG_DEFINE_FUNC(XDB_CursorGetIndex)

	XSTATUS		status;
	INDEX_INIT	*init;
	XDEBUG_APIENTER_0(0u, "getting cursor index");

	XDEBUG_ASSERT(cursor && cursor->xdb_index && index_id);

	status = INDEX_GetInit(cursor->xdb_index, &init);

	*index_id = init->id;

	XDEBUG_APIEXIT_2(0u, "index_id %d, status: %d", *index_id, status);
	return (status);
}

XSTATUS XDB_CursorSetRecord
(
	XDB_CURSOR		*cursor,
	XUSHORT			rownum
)
{
	XDEBUG_DEFINE_FUNC(XDB_CursorSetRecord)

	XSTATUS status = X_OK;
	XDEBUG_APIENTER_2(0u, "cursor->rownum: %d, rownum %d", cursor->rownum, rownum);

	XDEBUG_ASSERT(cursor);

	cursor->rownum = rownum;

	XDEBUG_APIEXIT_2(0u, "cursor->rownum: %d, status: %d", cursor->rownum, status);
	return (status);
}

XSTATUS XDB_CursorGetRecord
(
	XDB_CURSOR		*cursor,
	XUSHORT			*rownum
)
{
	XDEBUG_DEFINE_FUNC(XDB_CursorGetRecord)

	XSTATUS status = X_OK;
	XDEBUG_APIENTER_1(0u, "cursor->rownum: %d", cursor->rownum);

	XDEBUG_ASSERT(cursor && rownum);

	*rownum = cursor->rownum;

	XDEBUG_APIEXIT_2(0u, "rownum: %d, status: %d", *rownum, status);
	return (status);
}

#ifndef SEM_DEBUG
XSTATUS XDB_WriteLock
(
	XDB_CLIENT		*client
)
#else
PUBFUNC XSTATUS DEBUG_XDB_WriteLock(
		char		*File,
		XLONG		Line,
		XDB_CLIENT	*client
)
#endif
{
	XDEBUG_DEFINE_FUNC(XDB_WriteLock)

	XSTATUS status = X_OK;

	XDEBUG_ASSERT (client);

	XDEBUG_ASSERT (client->xdb);

	if( (status == X_OK) && ((client == XNULL)||(client->xdb == XNULL)) ){
		//TBD- change to an XDB status error, when it avaiable on xt-37.
		//status = XDB_ERR_INVALID_PARAMS;
		status = XSTATUS_INVALID_PARAMS;
	}

	if(status == X_OK)
	{
    	status = XdbWriteLock (client->xdb,&(client->writelock), &(client->thread_id));
	}
/*	MIL_LOG_3(status, DATABASE_WRITE_LOCKED__DATABASE_d_CLIENT_d_THREAD_ID_d,
		client->xdb, client, client->thread_id);
*/
	return (status);
}

#ifdef XTVSER_FEATURE_EMD_SUPPORT

XSTATUS XDB_GetClientLockStatus ( XDB_CLIENT		*client,XBOOL *lock_status)
{

	*lock_status =client->writelock;
	return X_OK;
}

XBOOL XDB_GetSignupLockReleaseCount ( XDB_CLIENT		*client)
{
	if (client->xdb->write_lock_count - 1 == 0)
		return XTRUE;
	return XFALSE;
}
#endif


#ifndef SEM_DEBUG
XSTATUS XDB_WriteUnlock
(
	XDB_CLIENT		*client
)
#else
PUBFUNC XSTATUS DEBUG_XDB_WriteUnlock(
		char		*File,
		XLONG		Line,
		XDB_CLIENT	*client
)
#endif
{
	XDEBUG_DEFINE_FUNC(XDB_WriteUnlock)

	XSTATUS status;

	XDEBUG_ASSERT (client);

	XDEBUG_ASSERT (client->xdb);

	// Note: The order here is important

	status = XdbWriteUnlock (client->xdb, &(client->writelock), &(client->thread_id));

/*	MIL_LOG_3(status, DATABASE_WRITE_UNLOCKED__DATABASE_d_CLIENT_d_THREAD_ID_d,
		client->xdb, client, client->thread_id);
*/
	return (status);
}

XSTATUS XDB_ReadLock
(
	XDB_CLIENT		*client
)
{
	XDEBUG_DEFINE_FUNC(XDB_ReadLock)

	XSTATUS status;

	XDEBUG_ASSERT (client);

	XDEBUG_ASSERT (client->xdb);

	status = XdbReadLock (client->xdb);

/*	MIL_LOG_2(status, DATABASE_READ_LOCKED__DATABASE_d_CLIENT_d,
		client->xdb, client);
*/
	if (!status)
		client->readlock = XTRUE;

	return (status);
}

XSTATUS XDB_ReadUnlock
(
	XDB_CLIENT		*client
)
{
	XDEBUG_DEFINE_FUNC(XDB_ReadUnlock)

	XSTATUS status;

	XDEBUG_ASSERT (client);

	XDEBUG_ASSERT (client->xdb);

	// Note: The order here is important

	status = XdbReadUnlock (client->xdb);

/*	MIL_LOG_2(status, DATABASE_READ_UNLOCKED__DATABASE_d_CLIENT_d,
		client->xdb, client);
*/
	if (!status)
		client->readlock = XFALSE;

	return (status);
}

XSTATUS _XDB_DuplicateRec
(
	XDB_CURSOR		*cursor
)
{
	XDEBUG_DEFINE_FUNC(_XDB_DuplicateRec)

	XSTATUS		status;

	XDEBUG_ASSERT(cursor);

	status = _TBL_Duplicate(cursor->table, cursor->rownum, &(cursor->rownum));

	return (status);
}

XSTATUS XDB_AllocRec
(
	XDB_CURSOR		*cursor
)
{
	XDEBUG_DEFINE_FUNC(XDB_AllocRec)

	XSTATUS status;
	XDEBUG_APIENTER_1(0u, "cursor->rownum: %d", cursor->rownum);

	XDEBUG_ASSERT (cursor && cursor->table);

	XDEBUG_ASSERT (cursor->client->xdb);

	// Check that if writing the client has a writelock or if reading client has read or write lock JP,AF
	XDEBUG_ASSERT (cursor->client->writelock);

	status = TBL_AllocRec(cursor->table, &(cursor->rownum));

	XDEBUG_APIEXIT_1(0u, "status: %d", status);
	return (status);
}

XSTATUS XDB_CopyRec
(
	XDB_CURSOR	*cursor,
	XUSHORT		src_rownum,
	XUSHORT		dst_rownum
	)
{
	XDEBUG_DEFINE_FUNC(XDB_CopyRec)

	XSTATUS status = X_OK;
	XDEBUG_APIENTER_2(0u, "src_rownum: %d, dst_rownum: %d", src_rownum, dst_rownum);

	XDEBUG_ASSERT (cursor && cursor->table);

	XDEBUG_ASSERT (cursor->client->xdb);

	// Check that if writing the client has a writelock or if reading client has read or write lock JP,AF
	XDEBUG_ASSERT (cursor->client->writelock);


	XDEBUG_ASSERT(src_rownum != dst_rownum);

	if(src_rownum == dst_rownum){
		status = X_ERROR;
	}

	if(status == X_OK){
		status = TBL_CopyRec(cursor->table, src_rownum, dst_rownum);
	}

	XDEBUG_APIEXIT_1(0u, "status: %d", status);
	return (status);
}

XSTATUS XDB_IsAlloc
(
	XDB_CURSOR		*cursor,
	XBOOL			*alloc
)
{
	XDEBUG_DEFINE_FUNC(XDB_IsAlloc)

	XSTATUS status;
	XDEBUG_APIENTER_1(0u, "cursor->rownum: %d", cursor->rownum);

	XDEBUG_ASSERT (cursor);


       if (cursor->rownum > cursor->table->init->max_records)
          status = _INDEX_LinkedTbl_isAlloc(cursor->xdb_index,cursor->rownum,alloc);
       else

	    status = TBL_IsAlloc(cursor->table, cursor->rownum, alloc);
	XDEBUG_APIEXIT_2(0u, "alloc %d, status: %d", *alloc, status);
	return (status);
}

XSTATUS XDB_FreeRec(
	XDB_CURSOR		*cursor
)
{
	XDEBUG_DEFINE_FUNC(XDB_FreeRec)

	XSTATUS status;
	XDEBUG_APIENTER_1(0u, "cursor->rownum: %d", cursor->rownum);

	XDEBUG_ASSERT (cursor);

	status = TBL_FreeRec(cursor->table, cursor->rownum);

	XDEBUG_APIEXIT_1(0u, "status: %d", status);
	return (status);
}

#ifdef XTVSER_FEATURE_EMD_SUPPORT

XSTATUS XDB_Set_Emd_Flag(
	XDB_CURSOR		*cursor
)
{
	XDEBUG_DEFINE_FUNC(XDB_Set_Emd_Flag)

	XSTATUS status;
	XDEBUG_APIENTER_1(0u, "cursor->rownum: %d", cursor->rownum);

	XDEBUG_ASSERT (cursor);

	status = TBL_SetEmdUpdateFlag(cursor->table, cursor->rownum);

	XDEBUG_APIEXIT_1(0u, "status: %d", status);
	return (status);
}
#endif

XSTATUS XDB_IsRecordAvailable(XDB_CURSOR  *cursor, XBOOL* pPrim_data_is_available, XBOOL* pSec_data_is_available)
{
	XDEBUG_DEFINE_FUNC(XDB_IsRecordAvailable)
	XSTATUS stat = X_OK;

	XDEBUG_APIENTER_1(0u, "cursor->rownum: %d", cursor->rownum);
         (void)cursor;

	*pPrim_data_is_available = XTRUE;
	*pSec_data_is_available = DbPowerIsPowerOn(PRIMARY_DEVICE_HANDLE);

	XDEBUG_APIEXIT_3(0u, "pPrim_data_is_available %d pSec_data_is_available %d, status: %d",
		*pPrim_data_is_available, *pSec_data_is_available, stat);
	return stat;
}

XSTATUS XDB_GetSetProp
(
	XDB_CURSOR		*cursor,
	XULONG			prop_id,
	XUSHORT			idx,
	void			*data,
	XUSHORT			len,
	XBOOL			set
)
{
	XDEBUG_DEFINE_FUNC(XDB_GetSetProp)

	XSTATUS		status;
	XDB_CLIENT	*client;
    XSTATUS     status2 = X_OK;

	XDEBUG_ASSERT(cursor && cursor->client);

	client = cursor->client;

	/* No assert on data, as it's allowed to be NULL in specific cases. */

	XDEBUG_ASSERT (client->xdb || (client->is_temporary && !set));

	// Check that if writing the client has a writelock or if reading client has read or write lock JP,AF
	XDEBUG_ASSERT ((set && client->writelock) || (!set && (client->writelock || client->readlock)));

	//  Since reading can cause cache access, and multiple simultaneous reads are supported
	//  and cache may be swapped out by another reader, we semaphore all non-exclusive reads.
	//  !! This seems to cause significant slowdown under PC windows...
	//  !! In theory this should be a TBL lock around access of secondary data but that's also
	// non-optimal. Perhaps a callaborative decision between XDB and TBL?
	if (client->readlock)
    {
#ifdef USE_OSAL_INTERFACE_API
        status2 = XdbAccessLock(client->xdb->read_mutex);
#else
		status2 = X_NDS_OS_RequestSemaphore (client->xdb->read_sem);
#endif
    }
	status = TBL_GetSetProp(cursor->table, cursor->rownum, prop_id, idx, data, len, set);

	if (client->readlock && !status2)
    {
#ifdef USE_OSAL_INTERFACE_API
        status2 = XdbAccessUnLock(client->xdb->read_mutex);
#else
		status2 = X_NDS_OS_ReleaseSemaphore (client->xdb->read_sem);
#endif
    }
	return (status);
}

XSTATUS XDB_GetSetNumProp(
	XDB_CURSOR		*cursor,
	XULONG			prop_id,
	XUSHORT			idx,
	XULONG			*data,
	XBOOL			set
)
{
	XDEBUG_DEFINE_FUNC(XDB_GetSetNumProp)

	XSTATUS		status;
	XDB_CLIENT	*client;
    XSTATUS     status2 = X_OK;

	XDEBUG_ASSERT(cursor && cursor->client);

	client = cursor->client;

	XDEBUG_ASSERT (data);

	XDEBUG_ASSERT (client->xdb || (client->is_temporary && !set));

	// Check that if writing the client has a writelock or if reading client has read or write lock JP,AF
	XDEBUG_ASSERT ((set && client->writelock) || (!set && (client->writelock || client->readlock)));

	if (client->readlock)
    {
#ifdef USE_OSAL_INTERFACE_API
		status2 = XdbAccessLock (client->xdb->read_mutex);
#else
		status2 = X_NDS_OS_RequestSemaphore (client->xdb->read_sem);
#endif
     }
	status = TBL_GetSetNumProp(cursor->table, cursor->rownum, prop_id, idx, data, set);

	if (client->readlock && !status2)
    {
#ifdef USE_OSAL_INTERFACE_API
        status2 = XdbAccessUnLock (client->xdb->read_mutex);
#else
		status2 = X_NDS_OS_ReleaseSemaphore (client->xdb->read_sem);
#endif
    }
	return (status);
}

// compatability function. should not be used

XSTATUS _XDB_GetSetNumProp(
	XDB_CURSOR		*cursor,
	XULONG			prop_id,
	XUSHORT			idx,
	XULONG			*data,
	XBOOL			set
)
{
	XDEBUG_DEFINE_FUNC(_XDB_GetSetNumProp)

	XSTATUS status;
	XDB_CLIENT	*client;
    XSTATUS      status2 = X_OK;

	XDEBUG_ASSERT(cursor && cursor->client);

	client = cursor->client;

	XDEBUG_ASSERT (data);

	XDEBUG_ASSERT (client->xdb || (client->is_temporary && !set));

	// Check that if writing the client has a writelock or if reading client has read or write lock JP,AF
	XDEBUG_ASSERT ((set && client->writelock) || (!set && (client->writelock || client->readlock)));
	if (client->readlock)
    {
#ifdef USE_OSAL_INTERFACE_API
        status2 = XdbAccessLock (client->xdb->read_mutex);
#else
		status2 = X_NDS_OS_RequestSemaphore (client->xdb->read_sem);
#endif
    }
	status = TBL_GetSetProp(cursor->table, cursor->rownum, prop_id, idx, data, 1, set);

	if (client->readlock && !status2)
    {
#ifdef USE_OSAL_INTERFACE_API
        status2 = XdbAccessUnLock (client->xdb->read_mutex);
#else
		status2 = X_NDS_OS_ReleaseSemaphore (client->xdb->read_sem);
#endif
    }

	return (status);
}

XSTATUS XDB_GetPropInfo(
	XDB_CURSOR		*cursor,
	XULONG			prop_id,
	XUSHORT			*prop_maxlen,
	XDB_PROP_FLAGS	*prop_flags
)
{
	XDEBUG_DEFINE_FUNC(XDB_GetPropInfo)

	XSTATUS stat = X_OK;
	XDEBUG_APIENTER_1(0u, "prop_id %d", prop_id);

	XDEBUG_ASSERT (cursor);
	XDEBUG_ASSERT (prop_maxlen);
	XDEBUG_ASSERT (prop_flags);

	stat = TBL_GetPropInfo(cursor->table, prop_id, prop_maxlen, prop_flags);
	XDEBUG_APIEXIT_3(0u, "prop_maxlen: %d, prop_flags: %08x, status: %d", *prop_maxlen, *prop_flags, stat);
	return (stat);
}

/*==========================================================================*/
XSTATUS XDB_IsRecovered(
	XDB_CURSOR		*cursor,
	XBOOL			*pIs_recovered
)
{
	XDEBUG_DEFINE_FUNC(XDB_IsRecovered)

	XSTATUS status = XSTATUS_OK;
	XDEBUG_APIENTER_0(0u, "checking if recovered");

	XDEBUG_ASSERT (cursor);
	XDEBUG_ASSERT (pIs_recovered);

	status = TBL_IsRecovered(cursor->table, pIs_recovered);

	XDEBUG_APIEXIT_2(0u, "pIs_recovered: %d, status: %d", *pIs_recovered, status);
	return status;
}

/*==========================================================================*/
XSTATUS XDB_GetSetStringProp
(
	XDB_CURSOR		*cursor,
	XULONG			prop_id,
	XCHAR			*data,
	XBOOL			set
)
{
	XDEBUG_DEFINE_FUNC(XDB_GetSetStringProp)

	XSTATUS status;
	XDB_CLIENT	*client;
    XSTATUS     status2 = X_OK;

	XDEBUG_ASSERT(cursor && cursor->client);

	client = cursor->client;

	XDEBUG_ASSERT (data);

	XDEBUG_ASSERT (client->xdb || (client->is_temporary && !set));

	// Check that if writing the client has a writelock or if reading client has read or write lock JP,AF
	XDEBUG_ASSERT ((set && client->writelock) || (!set && (client->writelock || client->readlock)));

	if (client->readlock)
    {
#ifdef USE_OSAL_INTERFACE_API
        status2 = XdbAccessLock (client->xdb->read_mutex);
#else
		status2 = X_NDS_OS_RequestSemaphore (client->xdb->read_sem);
#endif
    }

	status = TBL_GetSetStringProp(cursor->table, cursor->rownum, prop_id, data, set);

	if (client->readlock && !status2)
    {
#ifdef USE_OSAL_INTERFACE_API
        status2 = XdbAccessUnLock (client->xdb->read_mutex);
#else
		status2 = X_NDS_OS_ReleaseSemaphore (client->xdb->read_sem);
#endif
    }

	return (status);
}

XSTATUS XDB_IsPropSet
(
	XDB_CURSOR		*cursor,
	XULONG			prop_num,
	XBOOL			*alloc
)
{
	XDEBUG_DEFINE_FUNC(XDB_IsPropSet)

	XSTATUS	status;

	XDEBUG_ASSERT (cursor && alloc);

	status = TBL_IsPropSet(
				cursor->table,
				cursor->rownum,
				prop_num,
				alloc);

	return (status);
}

XSTATUS XDB_IndexGetNumItems
(
	XDB_CURSOR		*cursor,
	XUSHORT			*num
)
{
	XDEBUG_DEFINE_FUNC(XDB_IndexGetNumItems)

	XSTATUS status= XSTATUS_ERROR;
	XDEBUG_APIENTER_0(0u, "checking if recovered");
	if(cursor != NULL){

		XDEBUG_ASSERT(cursor && cursor->xdb_index && num);

		status = INDEX_GetNumItems(cursor->xdb_index, num);

		XDEBUG_APIEXIT_2(0u, "num: %d, status: %d", *num, status);
	}
	return (status);
}

XSTATUS XDB_IndexSetItem
(
	XDB_CURSOR		*cursor,
	XUSHORT			num
)
{
	XDEBUG_DEFINE_FUNC(XDB_IndexSetItem)

	XSTATUS status;
	XDEBUG_APIENTER_1(0u, "num: %d", num);

	XDEBUG_ASSERT (cursor && cursor->xdb_index);

	status = INDEX_GetItem(cursor->xdb_index, num, &(cursor->rownum));

	XDEBUG_APIEXIT_1(0u, "status: %d", status);
	return (status);
}

XSTATUS XDB_IndexGetItem
(
	XDB_CURSOR		*cursor,
	XUSHORT			*num
)
{
	XDEBUG_DEFINE_FUNC(XDB_IndexGetItem)

	XSTATUS status;
	XDEBUG_APIENTER_0(0u, "XDB_IndexGetItem");


	XDEBUG_ASSERT (cursor && cursor->xdb_index);

	status = INDEX_GetNum(cursor->xdb_index, cursor->rownum, num);

	XDEBUG_APIEXIT_2(0u, "num: %d, status: %d", *num, status);
	return (status);
}

XSTATUS XDB_IndexSetFirst
(
	XDB_CURSOR		*cursor
)
{
	XDEBUG_DEFINE_FUNC(XDB_IndexSetFirst)

	XSTATUS	status;
	XDEBUG_APIENTER_0(0u, "XDB_IndexSetFirst");

	XDEBUG_ASSERT (cursor && cursor->xdb_index);

	status = INDEX_GetFirst(cursor->xdb_index, &(cursor->rownum));

	XDEBUG_APIEXIT_2(0u, "cursor->rownum: %d, status: %d", cursor->rownum, status);
	return (status);
}

XSTATUS XDB_IndexSetLast
(
	XDB_CURSOR		*cursor
)
{
	XDEBUG_DEFINE_FUNC(XDB_IndexSetLast)

	XSTATUS	status;
	XDEBUG_APIENTER_0(0u, "XDB_IndexSetLast");

	XDEBUG_ASSERT (cursor && cursor->xdb_index);

	status = INDEX_GetLast(cursor->xdb_index, &(cursor->rownum));

	XDEBUG_APIEXIT_2(0u, "cursor->rownum: %d, status: %d", cursor->rownum, status);
	return (status);
}

XSTATUS XDB_IndexSetNext
(
	XDB_CURSOR		*cursor
)
{
	XDEBUG_DEFINE_FUNC(XDB_IndexSetNext)

	XSTATUS	status;
	XDEBUG_APIENTER_0(0u, "XDB_IndexSetNext");

	XDEBUG_ASSERT (cursor && cursor->xdb_index);

	status = INDEX_GetNext(cursor->xdb_index, &(cursor->rownum));

	XDEBUG_APIEXIT_2(0u, "cursor->rownum: %d, status: %d", cursor->rownum, status);
	return (status);
}

XSTATUS XDB_IndexSetPrev
(
	XDB_CURSOR		*cursor
)
{
	XDEBUG_DEFINE_FUNC(XDB_IndexSetPrev)

	XSTATUS	status;
	XDEBUG_APIENTER_0(0u, "XDB_IndexSetPrev");

	XDEBUG_ASSERT (cursor && cursor->xdb_index);

	status = INDEX_GetPrev(cursor->xdb_index, &(cursor->rownum));

	XDEBUG_APIEXIT_2(0u, "cursor->rownum: %d, status: %d", cursor->rownum, status);
	return (status);
}

XSTATUS XDB_Flush
(
	XDB_CLIENT		*client
)
{
	XDEBUG_DEFINE_FUNC(XDB_Flush)

	XSTATUS status;

	XDEBUG_ASSERT (client);

	status = XdbFlush( client->xdb );

	return (status);
}

XSTATUS XDB_IndexRefreshAll
(
	XDB_CLIENT		*client
)
{
	XDEBUG_DEFINE_FUNC(XDB_IndexRefreshAll)

	XSTATUS status = X_OK;
	XUSHORT	i;

	XDEBUG_ASSERT (client && client->xdb);

	for (i=0; i<client->xdb->init->num_indexes && !status; i++) {
		status = INDEX_Refresh(client->xdb->indexes[i]);
	}

	return (status);
}

XSTATUS XDB_IndexRefresh
(
	XDB_CURSOR		*cursor
)
{
	XDEBUG_DEFINE_FUNC(XDB_IndexRefresh)

	XSTATUS status;

	XDEBUG_ASSERT (cursor && cursor->xdb_index);

	status = INDEX_Refresh(cursor->xdb_index);

	return (status);
}


XSTATUS XDB_GetLinkedTbl(XUSHORT xdb_id,XUSHORT tbl_id ,XDB_TABLE **plinked_tbl)
{

   	XDB	*xdb = XNULL;
    XSTATUS status = X_OK;

    /*Find the db to which the table to be linked belongs to */
    status = FindDb(xdb_id,&xdb);
    if (status == X_OK)
    {
        /*Set the address of the table to be linked to plinked_tbl*/
       *plinked_tbl= *(xdb->tables + tbl_id) ;
    }
    else
    {
       *plinked_tbl=XNULL;

    }

    return status;
}

#if 0

/*
	This is a dirty implementation for the following reasons.

	1) It relies on the client being set to a proper index (e.g. one that uses prop_id
	   as an ascending sort order.

	2) ENDIAN fixes are not done at this level.

	3) Requires intimate knowledge of the property type.

*/

XSTATUS _XDB_IndexFindRowByValue(
	XDB_CLIENT		*client,
	XULONG			prop_id,
	void			*val,
	XUSHORT			*rownum,
	XBOOL			*found
)
{
	XSTATUS			status;
	XUSHORT			prop_maxlen, `
	TBL_PROP_FLAGS	prop_flags

	status = XDB_GetPropInfo(client, prop_id, &prop_maxlen, &prop_flags);

	if (!status)
		status = _INDEX_FindRowByValue (
			client->xdb_index,
			val,
			prop_id,
			prop_flags,
			rownum,
			found );

	return (status);
}


XSTATUS _XDB_IndexFindRecord(
	XDB_CLIENT		*client,
	XUCHAR			*props,
	void			**vals,
	XUCHAR			num_vals,
	XUSHORT			*num,
	XBOOL			first,
	XBOOL			*found
)
{
	XSTATUS		status;

	if (first) {
		*num =0;
	} else {
		status = INDEX_GetNum(
					client->xdb_index,
					client->rownum,
					num);
	}

	if (!status) {
		status = _INDEX_FindRecord(
					client->xdb_index,
					*num,
					props,
					vals,
					num_vals,
					found);
	}

	return (status);
}
#endif

XSTATUS _XDB_GetCursorByFilterSort(XDB_CURSOR* cursor, XDB_FILTER filter, XDB_SORT sort, XDB_CURSOR** out_cursor)
{
	XDEBUG_DEFINE_FUNC(_XDB_GetCursorByFilterSort)

	XSTATUS		status = X_OK;
	int i;
	INDEX_SORT sort1;
	INDEX_FILTER filter1;
    XDB_CLIENT	*client;

	*out_cursor = XNULL;



	client = cursor->client;

	for(i=0;i<client->xdb->init->num_cursors && !status;i++)
	{

		if(client->xdb->cursors[i].inuse == XTRUE &&
		(client->xdb->cursors[i].xdb_index != cursor->xdb_index))
		{

			status = _INDEX_GetSort(client->xdb->cursors[i].xdb_index,&sort1);
			if(status == X_OK)
				status = _INDEX_GetFilter(client->xdb->cursors[i].xdb_index,&filter1);

			if((status == X_OK) &&
                (sort1 == (INDEX_SORT)sort)  &&
                (filter1 == (INDEX_FILTER)filter))
			{
				status = INDEX_GetCursor(client->xdb->cursors[i].xdb_index,out_cursor);

				if(status == X_OK)
					break;
			}
		}
	}


	return status;
}


XSTATUS _XDB_IndexRepositionAll
(
	XDB_CURSOR		*cursor
)
{
	XDEBUG_DEFINE_FUNC(_XDB_IndexRepositionAll)

	XSTATUS		status = X_OK;
	XUSHORT		i;
	XDB_CLIENT	*client;
#ifdef XDEBUG_LEVEL_FATAL_ENABLED
	XUSHORT		safe_rownum;
#endif //XDEBUG_LEVEL_FATAL_ENABLED

	XDEBUG_ASSERT(cursor && cursor->client);

	client = cursor->client;

	XDEBUG_ASSERT (client->xdb);

#ifdef XDEBUG_LEVEL_FATAL_ENABLED
	safe_rownum = cursor->rownum;
#endif //XDEBUG_LEVEL_FATAL_ENABLED

	for (i=0; i<client->xdb->init->num_cursors && !status; i++) {

        if(client->xdb->cursors[i].inuse == XTRUE){
		    status = _INDEX_Reposition(client->xdb->cursors[i].xdb_index, cursor->rownum);
		XDEBUG_ASSERT( safe_rownum == cursor->rownum );
	    }
	}

	return (status);
}

XSTATUS _XDB_FilterFromCursor(XDB_CURSOR *cursor, XDB_CURSOR *src_cursor)
{
	XDEBUG_DEFINE_FUNC(_XDB_FilterFromCursor)
	XSTATUS status= X_OK;

	status = _INDEX_FilterFromIndex(cursor->xdb_index,src_cursor->xdb_index);
	return (status);
}

XSTATUS _XDB_CopyFromCursor(XDB_CURSOR *cursor, XDB_CURSOR *src_cursor)
{
	XDEBUG_DEFINE_FUNC(_XDB_CopyFromCursor)
	XSTATUS status= X_OK;

	status = _INDEX_CopyFromIndex(cursor->xdb_index,src_cursor->xdb_index);
	return (status);
}

XSTATUS _XDB_IndexReposition
(
	XDB_CURSOR		*cursor
)
{
	XDEBUG_DEFINE_FUNC(_XDB_IndexReposition)
	XSTATUS status;

	status = _INDEX_Reposition(cursor->xdb_index, cursor->rownum);
	return (status);
}

XSTATUS _XDB_IndexSetSort(
	XDB_CURSOR		*cursor,
	XDB_SORT		sort
)
{
	XSTATUS status;

	status = _INDEX_SetSort(cursor->xdb_index, (INDEX_SORT)sort);
	return (status);
}

XSTATUS _XDB_IndexSetFilter(
	XDB_CURSOR		*cursor,
	XDB_FILTER		filter
)
{
	XSTATUS status;

	status = _INDEX_SetFilter(cursor->xdb_index, (INDEX_FILTER)filter);
	return (status);
}

XSTATUS _XDB_IndexGetSort(
	XDB_CURSOR		*cursor,
	XDB_SORT		*sort
)
{
	XSTATUS status;

	status = _INDEX_GetSort(cursor->xdb_index, (INDEX_SORT *)sort);
	return (status);
}

XSTATUS _XDB_IndexGetFilter(
	XDB_CURSOR		*cursor,
	XDB_FILTER		*filter
)
{
	XSTATUS status;

	status = _INDEX_GetFilter(cursor->xdb_index, (INDEX_FILTER *)filter);
	return (status);
}

XSTATUS _XDB_IndexSetUserdata(
	XDB_CURSOR		*cursor,
	void			*data
)
{
	return (_INDEX_SetUserdata(cursor->xdb_index, data));
}

XSTATUS _XDB_IndexGetUserdata(
	XDB_CURSOR		*cursor,
	void			**data
)
{
	return (_INDEX_GetUserdata(cursor->xdb_index, data));
}

int _XDB_CallFilter(
					void		*userdata,
					XDB_FILTER	filter,
					XUSHORT		rownum
					)
{
	XDEBUG_DEFINE_FUNC(_XDB_CallFilter)

	XSTATUS			status;
	XDB_CURSOR		*cursor;
	INDEX_INIT		*init = XNULL;
	INDEX			*xdb_index = (INDEX *)userdata;

	status = INDEX_GetInit(xdb_index, &init);

	status = INDEX_GetCursor(xdb_index, &cursor);
	XDEBUG_ASSERT(status == X_OK);

		if (cursor->xdb_index == xdb_index)
		{
		        XDEBUG_ASSERT(cursor->table == init->_tbl);
			return (filter(cursor, rownum));
		}

	// Error: cursor defined in appropriate manner for specific index is not found in any existing database
	XDEBUG_ASSERT (XFALSE);
	return 0;

}

int _XDB_CallSort(
				  void			*userdata,
				  XDB_SORT		sort,
				  XUSHORT			rownum1,
				  XUSHORT			rownum2
				  )
{
	XDEBUG_DEFINE_FUNC(_XDB_CallSort)

	XSTATUS			status;
	XDB_CURSOR		*cursor;
	INDEX_INIT		*init = XNULL;
	INDEX			*xdb_index = (INDEX *)userdata;

	XUSHORT			safe_rownum;
	int				res;

	status = INDEX_GetInit(xdb_index, &init);

	status = INDEX_GetCursor(xdb_index, &cursor);
	XDEBUG_ASSERT(status == X_OK);

	if (cursor->xdb_index == xdb_index)
	{
		XDEBUG_ASSERT(cursor->table == init->_tbl);
		safe_rownum = cursor->rownum;
		res = sort(cursor, rownum1, rownum2);
		cursor->rownum = safe_rownum;
		return res;
	}

	// Error: cursor defined in appropriate manner for specific index is not found in any existing database
	XDEBUG_ASSERT (XFALSE);
	return 0;
}

#ifdef _OS_COMP_TASK_DEF_H_
    #define FLUSH_PRIORITY E_XTV_XDBFLUSH_TASK_PRIORITY
#else
    #define FLUSH_PRIORITY X_NDS_OS_PRIORITY_80
#endif/*_OS_COMP_TASK_DEF_H_*/

#ifdef XTVSER_FEATURE_DB_OVER_SQLITE
#define FLUSH_STACK	   32768  /* 32kb */
#else
#define FLUSH_STACK	   8192  /* 8kb */
#endif

XSTATUS _XDB_StartFlushThread(void)
{
	XSTATUS			status = X_OK;
	XULONG			process_handle;
	static XBOOL	called = XFALSE;

	if (!called) {

		called = XTRUE;

		status = X_NDS_OS_CreateProcess (
					"TBL Flusher Thread",
					FlushThread,
					FLUSH_PRIORITY,
					FLUSH_STACK,
					1,	//!! should be 0,0 but workaround for Aron
					4,
					&process_handle);
	}

	return (status);
}

XSTATUS _XDB_DumpProp(
	XDB_CURSOR		*cursor,
	XULONG			prop_id
)
{
	XDEBUG_DEFINE_FUNC(_XDB_DumpProp)

	XSTATUS			status;
	XBOOL			is_set;
	XUSHORT			recnum;
	XUSHORT			prop_max_len;
	XDB_PROP_FLAGS	prop_flag;
	XULONG			val;
	XCHAR			str[1000];


	status = XDB_IsAlloc(
						cursor,
						&is_set );

	if (!status && is_set) {

		// the old DB didn't always set a property bit for the ID ??

		if (prop_id!=0) {
			status = XDB_IsPropSet(
						cursor,
						prop_id,
						&is_set);
		}
	}

	if (!status && is_set)
		status = XDB_CursorGetRecord(
						cursor,
						&recnum);

	if (!status && is_set)
		status = XDB_GetPropInfo(
						cursor,
						prop_id,
						&prop_max_len,
						&prop_flag );

	if (!status && is_set) {

		if (prop_flag & XDB_PROP_STRING) {

			if (!status)
				status = XDB_GetSetStringProp(
							cursor,
							prop_id,
							str,
							XFALSE);
			if (!status){
				XDEBUG_LOW_REPORT_3(0u, "XDUMP: rec=%4d, prop=%2d, val=\"%s\"\n",
							recnum,
							prop_id,
							str);
			}

		} else {

			if (!status)
				status = XDB_GetSetNumProp(
							cursor,
							prop_id,
							0,
							&val,
							XFALSE);

			if (!status){
				XDEBUG_LOW_REPORT_3(0u, "XDUMP: rec=%4d, prop=%2d, val=[%x]\n",
							recnum,
							prop_id,
							val);
			}
		}
	}

	return (status);
}

XSTATUS _XDB_Dump(
	XDB_CURSOR		*cursor
)
{
	XSTATUS			status = X_OK;
	XDB_INIT		*db_init;
	TBL_INIT		*tbl_init;
	XUSHORT			tbl_id;
	XUSHORT			recnum;
	XULONG			prop_id;

	status = XDB_DBGetInit(
				cursor->client,
				&db_init);

	for (tbl_id=0; tbl_id<db_init->num_tables; tbl_id++) {

		if (!status)
			status = XDB_CursorSetTable(
						cursor,
						tbl_id);

		tbl_init = db_init->tbl_inits + tbl_id;

		for (prop_id=0; prop_id<tbl_init->num_props; prop_id++) {

			for (recnum=0; recnum<tbl_init->max_records; recnum++) {

				if (!status)
					status = XDB_CursorSetRecord(
								cursor,
								recnum);

				if (!status)
					status = _XDB_DumpProp(
								cursor,
								prop_id);
			}

		}
	}

	return (status);
}

static XSTATUS XDB_SyncDBs()
{

	int	db_num = 0, tbl_num = 0;
	XDB	*xdb;
	XSTATUS status = X_OK;
	XBOOL sync_backup = XFALSE, is_backup_power_on = XFALSE;
	XBOOL sync_rollback = XFALSE;

#ifdef XDB_FEATURE_BACKUP_ENABLED
	if(xdb_dev[XDB_DEVICE_BACKUP].type == XDB_DEVICE_BACKUP){
		is_backup_power_on = DbPowerIsPowerOn(xdb_dev[XDB_DEVICE_BACKUP].p_info->handle);
	}
#endif

#ifdef XDB_PREVIOUS_ENGINE_VERSION_SUPPORT
	if(xdb_dev[XDB_DEVICE_ROLLBACK].type == XDB_DEVICE_ROLLBACK){
		sync_rollback = DbPowerIsPowerOn(xdb_dev[XDB_DEVICE_ROLLBACK].p_info->handle);
	}
#endif

	if(is_backup_power_on == XTRUE || sync_rollback == XTRUE)
	{
		for (db_num=0; db_num<XDB_MAXDBS; db_num++) {

			// lock out access to XDB globals since we are using them here

			//!!! NOTE: This code assumes that databases will not be closed.
			//!!! Need to change xdb to handles including version number.
			//!!! Need a way to reclaim semaphores.
			//!!! Don't use the Xdb sem for this since this will cause deadlock.

			DBUTIL_GetSem(DBUTIL_DATASEM);
			xdb = g_xdbs[db_num];
			DBUTIL_ReleaseSem(DBUTIL_DATASEM);

			if (xdb && xdb->init_state == E_XDB_INIT_STATE_READY)
			{
				XdbReadLock(xdb);

				for (tbl_num=0; tbl_num < xdb->init->num_tables && !status; tbl_num++) {
					sync_backup = I2XBOOL(xdb->tables[tbl_num]->init->is_use_backup && is_backup_power_on);
					if(sync_rollback == XTRUE || sync_backup == XTRUE){
						status = TBL_SyncDBs( xdb->tables[tbl_num], sync_backup, sync_rollback);
				}
					}

				XdbReadUnlock(xdb);
			}
		}
	}
	return status;
}

/*===========================================================================*/
PUBFUNC XSTATUS XDB_ReceiveMessage (_in_  XMSG  *msg)
{
	XDEBUG_DEFINE_FUNC(XDB_ReceiveMessage)

	XSTATUS stat		= X_OK;
	XBOOL	power_state	= XTRUE;
	XMSG	new_msg;
	XBOOL	last_power_state = XFALSE;

#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
	XDATA dev_val;
	XULONG capable_check;
#endif


	XDEBUG_APIENTER_2(0u,"XMSG:[type:%d, DEV_HANDLE:0x%x]", msg->XTYPE, msg->DEV_HANDLE);

    /* currently we have just one message for XSEMS*/
	switch (msg->XTYPE) {
	case E_PSC_NOTIFY_INTERNAL_XDB_DEVICE_STATE_CHANGE:

#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
	dev_val.data = &capable_check;
	dev_val.length = sizeof(XULONG);

	stat = XDEVMAN_GetLogicalDeviceProp(msg->DEV_HANDLE,XDEVMAN_LOGICAL_DEVICE_PROP_CAPABILITIES_FLAG,&dev_val);

	if((stat == X_OK) && (((capable_check) & XDEVMAN_LD_CAPABILITY_PVR) != 0))
	{
#endif



		power_state = DbPowerIsPowerOn(msg->DEV_HANDLE);
		DBPOWER_Get_last_device_power_state(msg->DEV_HANDLE, &last_power_state);
		if(power_state != last_power_state){
			if((XULONG)msg->DEV_HANDLE == xdb_dev[XDB_DEVICE_PRIMARY].p_info->handle){
				new_msg.XTYPE = E_PSC_NOTIFY_INTERNAL_XDB_POWER_CHANGE;
				new_msg.DISK_POWER_ON = power_state;
				XTV_SendMessage(&new_msg);
			}
			else if (power_state == XTRUE){
				stat = XDB_SyncDBs();
			}
			DBPOWER_Set_last_device_power_state(msg->DEV_HANDLE, power_state);
		}
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
	}
#endif


		break;
	default:
		break;
    } /* switch */

	XDEBUG_APIEXIT_1(0u, "status: %d", stat);
    return stat;
}

XSTATUS _XDB_Fill(
	XDB_CURSOR		*cursor
)
{
	XSTATUS			status;
	XDB_INIT		*db_init;
	TBL_INIT		*tbl_init;
	XUSHORT			tbl_id;
	XUSHORT			recnum;
	XULONG			prop_id;
	XUSHORT			prop_max_len;
	XDB_PROP_FLAGS	prop_flag;
	XCHAR			str[1000];
	XULONG			val;

	status = XDB_DBGetInit(cursor->client, &db_init);

	// enumerate the tables

	for	(tbl_id=0; tbl_id<db_init->num_tables; tbl_id++) {

		tbl_init = db_init->tbl_inits + tbl_id;

		status = XDB_CursorSetTable(cursor, tbl_id);

		// make sure all possible recs are allocated

		for (recnum=0; recnum<tbl_init->max_records; recnum++)
			status = XDB_AllocRec(cursor);

		// enumerate the properties

		for (prop_id=0; prop_id<tbl_init->num_props; prop_id++) {

			// get the property type and length

			status = XDB_GetPropInfo(
							cursor,
							prop_id,
							&prop_max_len,
							&prop_flag );

			if (prop_flag & XDB_PROP_NULLMAP)
				continue;

			// enumerate the records

			for (recnum=0; recnum<tbl_init->max_records; recnum++) {

				status = XDB_CursorSetRecord(cursor, recnum);

				if (prop_flag & XDB_PROP_STRING) {

					sprintf((char *)str,"%x", recnum);

					status = XDB_GetSetStringProp(
										cursor,
										prop_id,
										str,
										XTRUE);

				} else {

					val = recnum;

					status = XDB_GetSetNumProp(
										cursor,
										prop_id,
										0,
										&val,
										XTRUE);

				}
			}
		}
	}

	return (status);
}

#ifdef XTVSER_FEATURE_DB_OVER_SQLITE
XSTATUS XDB_RegisterSqliteCallback(flushSqlite cbfn)
{
	Sqlite_Flush = cbfn;
	return X_OK;
}
#endif /*XTVSER_FEATURE_DB_OVER_SQLITE*/

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XDB_Disable(void)
{
	XSTATUS stat = X_OK;
	XUSHORT i = 0;

	stat = DBUTIL_GetSem(DBUTIL_DATASEM);

	if(XdbIsEnabled == XTRUE)
	{
		for (i=0; i<XDB_MAXDBS; i++)
		{
			if ( g_xdbs[i] && g_xdbs[i]->init)
			{
				XDB_DBTermInternal(g_xdbs[i]->init->id);
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
                 g_xdbs[i] = XNULL;
#endif
			}
		}

		DBPOWER_Term();

		XdbStorageIsAccessible = XFALSE;
		XdbIsEnabled = XFALSE;
	}

	if(stat == X_OK)
	{
		stat = DBUTIL_ReleaseSem(DBUTIL_DATASEM);
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XDB_Enable(void)
{
    XDEBUG_DEFINE_FUNC(XDB_Enable)

    XSTATUS	lock_stat = X_OK;
	XSTATUS status = X_OK;

	lock_stat = DBUTIL_GetSem(DBUTIL_DATASEM);

	if((lock_stat == X_OK) && (XdbIsEnabled == XFALSE))
	{
		/* later it should be checked in Device manager per device*/
		/* this variable should be part of structure initialized by XDB_UseDevice API */
		XdbStorageIsAccessible = XTRUE;

		if (num_inits > 0)
		{
			if (!status)
			{
				status = DBPOWER_Init();
			}
			if (!status)
			{
				status = TBL_InitModule();
			}
		}

		if (status == X_OK)
		{
			XdbIsEnabled = XTRUE;
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
            mytime=1; //  Resetting flush variables
	        shutDownTime=0;// Resetting flush variables
#endif
		}

	}

	if(lock_stat == X_OK)
	{
		DBUTIL_ReleaseSem(DBUTIL_DATASEM);
	}

    return status;
}


#ifdef INWORK

needs to deal with multiple read locks
ergo multiple filenames and line numbers

/*
	The locking thread must unlock the database within the max_lockout_milli
	defined in the TBL_INIT structure. Expiration of max_lockout_milli, will
	cause implicit unlocking. In debugging environments, an ASSERT will also
	be generated as well as an ERROR message describing the offending locker.
*/

#define MAX_LOCKERS 5

XSTATUS XDB_Lock(
	XDB_CLIENT		*client
	XBOOL			lock,
	XBOOL			read,
	char			*_filename,
	int				_line_number
)
{
	XDEBUG_DEFINE_FUNC(XDB_Lock)

	XSTATUS			status = X_OK;
	static XBOOL	locked = XFALSE;	/* TBD - replace with a semaphore */

										/* TBD - move to control */
	static char		*filename[MAX_LOCKERS] = {NULL,NULL,NULL,NULL,NULL};
	static int		line_number[MAX_LOCKERS];

	// locking

	if (!locked && lock) {

		locked		= XTRUE;
		filename    = _filename;
		line_number = _line_number;

		// start timer

	}

	// unlocking

	else if (locked && !lock) {

		locked		= XFALSE;

		// kill timer

	}

	// redundant unlocking (error)

	else if (!locked && !lock) {

		printf("ERROR: [double unlock]: module %s [line:%d]\n", _filename, _line_number);
		XDEBUG_ASSERT (XFALSE);

	}

	return (status);
}
#endif


#ifdef MODULE_TEST

enum _props {
	PROP_NAME = 1,
	PROP_NUMBER,
	PROP_ADDRESS,
	PROP_NULLMAP,
	PROP_SEQ
};

enum _tables {
	TBL_PHONE = 0
};

enum _indexes {
	NDX_NAME = 0,
	NDX_NUMBER
};

//
// databases need to be allocated a number in XDB.h
// temporarily we can fake a number here.
//
enum _my_databases {
	DB_PHONE = XDB_LASTDB + 1
};

/*
	This thread makes sure that all entries are sequential and adds one to each
*/

void Thread1(void *_data)
{
	XSTATUS			status;
	XDB_CLIENT		*client;
	XDB_CURSOR		*cursor;
	XSHORT			delta;
	XUSHORT			lastnum, num, i, items;
	XULONG			count=0;

	status = XDB_ClientAdd ( DB_PHONE, &client, XFALSE);
	status = XDB_CursorAdd ( client, &cursor );
	status = XDB_CursorSetTable ( cursor, TBL_PHONE );
	status = XDB_CursorSetIndex ( cursor, NDX_NUMBER );

	for (;;) {
		XDB_WriteLock(client);
		status = XDB_IndexGetNumItems( cursor, &items );
		for (i=0; i<items; i++) {
			status = XDB_IndexSetItem(cursor, i);
			status = XDB_GetSetProp( cursor, PROP_NUMBER, 0, &num, 1, XFALSE);
			if (i==0) {
				lastnum = num;
				if (num==65000)
					delta=0;
				else
					delta=1;
			} else {
				if ( num-lastnum != 1)
					printf("** ERROR **\n");
				lastnum = num;
			}
			num+=delta;
			status = XDB_GetSetProp( cursor, PROP_NUMBER, 0, &num, 1, XTRUE);
		}
		XDB_WriteUnlock(client);
		printf("Thread1 passed %d items [%ld]\n", items, count++);
	}
}

/*
	This thread makes sure that all entries are sequential and subtract one from each
*/
void Thread2(void *_data)
{
	XSTATUS			status;
	XDB_CLIENT		*client;
	XDB_CURSOR		*cursor;
	XSHORT			delta;
	XUSHORT			lastnum, num, i, items;
	XULONG			count=0;

	status = XDB_ClientAdd ( DB_PHONE, &client, XFALSE);
	status = XDB_CursorAdd ( client, &cursor );
	status = XDB_CursorSetTable ( cursor, TBL_PHONE );
	status = XDB_CursorSetIndex ( cursor, NDX_NUMBER );

	for (;;) {
		XDB_WriteLock(client);
		status = XDB_IndexGetNumItems( cursor, &items );
		for (i=0; i<items; i++) {
			status = XDB_IndexSetItem(cursor, i);
			status = XDB_GetSetProp( cursor, PROP_NUMBER, 0, &num, 1, XFALSE);
			if (i==0) {
				lastnum = num;
				if (num==0)
					delta=0;
				else
					delta=-1;
			} else {
				if ( num-lastnum != 1)
					printf("** ERROR **\n");
				lastnum = num;
			}
			num+=delta;
			status = XDB_GetSetProp( cursor, PROP_NUMBER, 0, &num, 1, XTRUE);
		}
		XDB_WriteUnlock(client);
		printf("Thread2 passed %d items [%ld]\n", items, count++);
	}
}

/*
	This thread just makes sure that all entries are sequential
*/
void Thread3(void *_data)
{
	XSTATUS			status;
	XDB_CLIENT		*client;
	XDB_CURSOR		*cursor;
	XUSHORT			lastnum, num, i, items;
	XULONG			count=0;

	status = XDB_ClientAdd ( DB_PHONE, &client, XFALSE);
	status = XDB_CursorAdd ( client, &cursor );
	status = XDB_CursorSetTable ( cursor, TBL_PHONE );
	status = XDB_CursorSetIndex ( cursor, NDX_NUMBER );

	for (;;) {

		XDB_WriteLock(client);
		//XDB_ReadLock(cursor);

		status = XDB_IndexGetNumItems( cursor, &items );

		for (i=0; i<items; i++) {
			status = XDB_IndexSetItem(cursor, i);
			status = XDB_GetSetProp( cursor, PROP_NUMBER, 0, &num, 1, XFALSE);
			if (i==0) {
				lastnum = num;
			} else {
				if ( num-lastnum != 1)
					printf("** ERROR **\n");
				lastnum = num;
			}
		}
		XDB_WriteUnlock(client);
		//XDB_ReadUnlock(cursor);
		printf("Thread3 passed %d items [%ld]\n", items, count++);
	}
}

static XSTATUS StartTestThreads()
{
	XSTATUS status;
	XULONG	process_handle;

	status = X_NDS_OS_CreateProcess (
				"Test Thread 1",
				Thread1,
				FLUSH_PRIORITY,
				FLUSH_STACK,
				0,
				0,
				&process_handle);

	status = X_NDS_OS_CreateProcess (
				"Test Thread 2",
				Thread2,
				FLUSH_PRIORITY,
				FLUSH_STACK,
				0,
				0,
				&process_handle);

	status = X_NDS_OS_CreateProcess (
				"Test Thread 3",
				Thread3,
				FLUSH_PRIORITY,
				FLUSH_STACK,
				0,
				0,
				&process_handle);

	return (status);
}

XSTATUS XDB_Test()
{
	TBL_PROP props[] = {
		{ PROP_NAME,	TBL_PROP_CHAR	| TBL_PROP_STRING | TBL_PROP_PRIMARY, 40 },
		{ PROP_NUMBER,	TBL_PROP_USHORT	| TBL_PROP_PRIMARY,	3 },
		{ PROP_ADDRESS,	TBL_PROP_CHAR	| TBL_PROP_STRING,	100 },
		{ PROP_NULLMAP, TBL_PROP_ULONG  | TBL_PROP_NULLMAP | TBL_PROP_PRIMARY,	1 },
		{ PROP_SEQ,		TBL_PROP_ULONG  | TBL_PROP_SEQ | TBL_PROP_PRIMARY,	1 }
	};

	TBL_INIT db_init[] = {
		{
			TBL_PHONE,		// XUSHORT		index;
			0,				// XULONG		schema;
			"c:/ttt.dbf",	// XSTRING		filename;
			XELEMS(props),	// XUCHAR		num_props;
			props,			// TBL_PROP		*props;
			100,			// XSHORT		max_records;
			3,				// XSHORT		max_cached;
			5				// XUCHAR		max_listeners;
		}
	};

	char sort1[] = {'P' ,PROP_NAME,		0};
	char sort2[] = {'P' ,PROP_NUMBER,	0};

	INDEX_INIT index_init[] = {
		{
			NDX_NAME,		// index id
			TBL_PHONE,		// table id
			sort1,			// sort string
			NULL,			// filter string
			INDEX_AUTO,		// flags
			5				// max_cursors
		},
		{
			NDX_NUMBER,		// index id
			TBL_PHONE,		// table id
			sort2,			// sort string
			NULL,			// filter string
			INDEX_AUTO,		// flags
			5				// max_cursors
		}
	};

	XDB_INIT init	= {
		TBL_PHONE,			// XUSHORT		id;
		0,					// XULONG		version;
		db_init,			// TBL_INIT		*db_inits;
		XELEMS(db_init),	// XUSHORT		num_tables;
		index_init,			// INDEX_INIT	*index_inits;
		XELEMS(index_init),	// XUSHORT		num_indexes;
		10,					// XUSHORT		num_clients;
		10,					// XUSHORT		num_cursors;
		NULL,				// TRANS_INIT	trans_init;
		5000,				// XLONG		max_lock_milli;
		10000				// XLONG		flush_milli;
	};


	XUSHORT			i, items, num=0, start;
	XULONG			seq;
	XSTATUS			status;
	XDB_CLIENT		*client;
	XDB_CURSOR		*cursor;
	char			dummy[10];
	int nums[] = { 1,3,0,2,4 };

	XCHAR	str[40];

	// Initialize the database(s)

	status = XDB_Init();

	status = XDB_DBInit(&init);

	status = _XDB_StartFlushThread();

	// Initialize the cursor

	status = XDB_ClientAdd ( TBL_PHONE, &client, XFALSE );

	status = XDB_CursorAdd ( client, &cursor );

	status = XDB_CursorSetTable ( cursor, TBL_PHONE );

	status = XDB_CursorSetIndex ( cursor, NDX_NUMBER );

	// Dump what's already there

	status = XDB_IndexGetNumItems( cursor, &items );

	printf("> XDB_TEST Found %d Records:\n", items);

	for (i=0; i<items; i++) {
		status = XDB_IndexSetItem(cursor, i);
		status = XDB_GetSetProp( cursor, PROP_NAME, 0, str, XELEMS(str), XFALSE);
		status = XDB_GetSetProp( cursor, PROP_NUMBER, 0, &num, 1, XFALSE);
		status = XDB_GetSetProp( cursor, PROP_SEQ, 0, &seq, 1, XFALSE);
		printf("XDB_TEST Found: %s %d [seq=%ld]\n", str, num, seq);
	}

	// Add 5 more in order

	start = num;

	printf("> XDB_TEST Adding 5 more in order:\n");

	for (i=0; i<5; i++) {
		num = start +i +1;
		sprintf (str, "Reuven [%d]", num);
		status = XDB_AllocRec( cursor );
		status = XDB_GetSetProp( cursor, PROP_NAME, 0, str, XELEMS(str), XTRUE);
		status = XDB_GetSetProp( cursor, PROP_NUMBER, 0, &num, 1, XTRUE);
	}

#ifdef HUH
	// Dump what's there now

	status = XDB_IndexGetNumItems( cursor, &start );
	printf("> XDB_TEST Found %d Records:\n", start);
	for (i=0; i<start; i++) {
		status = XDB_IndexSetItem(cursor, i);
		status = XDB_GetSetProp( cursor, PROP_NAME, 0, str, XELEMS(str), XFALSE);
		status = XDB_GetSetProp( cursor, PROP_NUMBER, 0, &num, 1, XFALSE);
		printf("XDB_TEST Found: %s %d\n", str, num);
	}

	// test write/read of primary properties. In this test we also make sure
	// that access to primary fields does not cause disk access.

	// Add 5 more, this time out of order

	printf("> XDB_TEST Adding 5 more out of order:\n");

	// first write 5 records
	for (i=0; i<5; i++) {
		num = nums[i]+start;
		sprintf (str, "Reuven [%d]", num);
		status = XDB_AllocRec( cursor );
		status = XDB_GetSetProp( cursor, PROP_NAME, 0, str, XELEMS(str), XTRUE);
		status = XDB_GetSetProp( cursor, PROP_NUMBER, 0, &num, 1, XTRUE);
	}

	status = XDB_IndexGetNumItems( cursor, &start );

	printf("> XDB_TEST Found %d Records:\n", start);

	for (i=0; i<start; i++) {
		status = XDB_IndexSetItem(cursor, i);
		status = XDB_GetSetProp( cursor, PROP_NAME, 0, str, XELEMS(str), XFALSE);
		status = XDB_GetSetProp( cursor, PROP_NUMBER, 0, &num, 1, XFALSE);
		printf("XDB_TEST Found: %s %d\n", str, num);
	}

	// test write/read of secondary properties + cache testing
	// in this test we do sufficient writes and reads to secondary fields
	// so as to be sure that the cache mechanism is working.
	// we also make sure that dirty cache entries are written to disk
	// before they are re-used and that LRU algorithm is working

	// first write 5 records
	for (i=0; i<5; i++) {
		sprintf (str, "%d elm street", i+start);
		status = XDB_AllocRec( cursor );
		status = XDB_GetSetProp( cursor, PROP_ADDRESS, 0, str, XELEMS(str), XTRUE);
	}

	// then read them back backwards
	for (i=4; i<=4; i--) {
		status = XDB_IndexSetItem(cursor, i);
		status = XDB_GetSetProp( cursor, PROP_ADDRESS, 0, str, XELEMS(str), XFALSE);
		printf("XDB_TEST: %s\n", str);
	}

	// general flush testing
	// in this test, we make sure that dirty records are written to disk
	// during a TBL flush

	// NullMap and Sequence test

	// test callback mechanism for changes to primary fields
	//TBL_AddClient(tbl, (void *)123456, cback);
	//status = TBL_GetSetProp( tbl, 2, ADDRESS, 0, "address", 0, XTRUE);
	//status = TBL_GetSetProp( tbl, 2, NAME, 0, "name", 0, XTRUE);

	// in this test, we test basic indexing
	// first write 10 records out of order

	for (i=0; i<10; i++) {
		sprintf (str, "Reuven [%d]", nums[i]+start);
		status = XDB_IndexSetItem(cursor, i);
		status = XDB_GetSetProp( cursor, PROP_NAME, 0, str, XELEMS(str), XTRUE);
	}

	XDB_IndexGetNumItems(cursor, &j);

	// then read them back
	for (i=0; i<j; i++) {
		status = XDB_IndexSetItem(cursor, i+start);
		status = XDB_GetSetProp( cursor, PROP_NAME, 0, str, XELEMS(str), XFALSE);
		printf("XDB_TEST: %s\n", str);
	}

#endif

	gets(dummy);

	StartTestThreads();

	gets(dummy);
	// XDB_Flush(cursor);

	return (status);
}

int main() {
	XDB_Test();
}

#endif

