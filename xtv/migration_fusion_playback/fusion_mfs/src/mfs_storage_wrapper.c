/*
   Copyright (c) NDS Limited 2006

   P R O P R I E T A R Y  & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */


/******************************************************************************\
  \Include files
\******************************************************************************/

#include <stdlib.h>
#include <string.h>

#include "systemutil_thread.h"
#include "dbengine_api.h"

#include "nds/xstd.h"
#include "xtvfsapi.h"

#include "mfs_storage.h"
#include "mfs_storage_wrapper.h"
#include "mfs_util.h"

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MFS_STORAGE_WRAPPER_FILE_ID, "MFS_STORAGE_WRAPPER");

/******************************************************************************\
  \Definitions
\******************************************************************************/
typedef enum MFS_STATEMENT_
{
    MFS_EXISTS =0,
    MFS_SET_VERSION,
    MFS_GET_VERSION,
    MFS_GET_ROLLBACK_SCRIPT,
    MFS_CREATE_SHREC_ENTITY,
    MFS_CREATE_VFILE_ENTITY,
    MFS_SET_SHREC_DATA,
    MFS_SET_VFILE_DATA,
    MFS_GET_SHREC_DATA,
    MFS_GET_VFILE_DATA,
    MFS_SET_SHREC_PROPERTIES,
    MFS_SET_VFILE_PROPERTIES,
    MFS_SET_SHREC_COUNTER,
    MFS_SET_VFILE_COUNTER,
    MFS_GET_NEXT_SHREC_ID1,
    MFS_GET_NEXT_SHREC_ID2,
    MFS_GET_NEXT_SHREC_ID3,
    MFS_GET_NEXT_VFILE_ID1,
    MFS_GET_NEXT_VFILE_ID2,
    MFS_GET_NEXT_VFILE_ID3,
    MFS_DELETE_SHREC,
    MFS_DELETE_VFILE,
    MFS_GET_NUM_VFILE_TEMPORARY,
    MFS_GET_ALL_VFILE_TEMPORARY,
    MFS_GET_OVERLAPPING_VFILES,
    MFS_GET_NUM_OVERLAPPING_VFILES,
    MFS_GET_ALL_SHRECS_DATA,
    MFS_GET_VFILE_DATA_OF_SHREC,
    MFS_GET_VFILES_WITHOUT_SHREC,
    MFS_IS_SHREC_TO_BE_DELETED,
    MFS_GET_NUM_SHRECS_TO_BE_DELETED,
    MFS_GET_ALL_SHRECS_TO_BE_DELETED,
    MFS_STORE_DELETED_SEGMENT,
    MFS_GET_GC_HISTORY_DATA,
    MFS_CLEAN_GC_HISTORY,
    MFS_BEGIN_TRANSACTION,
    MFS_END_TRANSACTION,
    MFS_ROLLBACK_TRANSACTION,
    MFS_SELECT_CHANGES,
    MFS_GET_NUM_SHREC_VFILES,
    MFS_GET_GC_VFILES_LIST,
    MFS_GET_NUM_ALL_SHREC,
    MFS_GET_NUM_ALL_VFILES,
    MFS_GET_ALL_VFILES_DATA,
    MFS_GET_NUM_VFILES_OF_SHREC_WHERE_VEND_GREATER_THAN_OFFSET,
    MFS_GET_VFILES_OF_SHREC_WHERE_VEND_GREATER_THAN_OFFSET,
    MFS_SET_STATUS_VFILES_WITHOUT_SHREC,
    MFS_SET_STATUS_VFILES_OF_SHREC,
    MFS_DELETE_SHRECS_WITH_SPECIFIED_STATUS,
    MFS_DELETE_VFILES_WITH_SPECIFIED_STATUS,
    MFS_CREATE_NEW_SHREC_SEGMENT,
    MFS_GET_CUR_SHREC_SEGMENT_ID,
    MFS_DELETE_SHREC_SEGMENT,
    MFS_DELETE_ALL_SEGMENT_OF_SHREC,
    MFS_UPDATE_SHREC_SEGMENT_PROP,
    MFS_GET_NUM_SEGMENTS_OF_SHREC,
    MFS_GET_SEGMENTS_OF_SHREC_ORDERED_BY_TIME,
    MFS_SET_SHREC_SOURCE_LOC,
    MFS_GET_SHREC_SOURCE_LOC,
    MFS_IS_SHREC_SOURCE_LOC_UPDATE_REQUIRED,
    MFS_IS_SHREC_A_SOURCE_LOC_MATCH,
    MFS_LAST_STATEMENT
} MFS_STATEMENT;

typedef enum MFS_STATEMENT_STRING_INDEX_
{
    GET_NUM_VFILE_TEMPORARY_STRING_INDEX,
    GET_NUM_OVERLAPPING_VFILES_STRING_INDEX,
    GET_NUM_SHRECS_TO_BE_DELETED_STRING_INDEX,
    GET_NUM_SHREC_VFILES_STRING_INDEX,
    GET_NUM_ALL_SHREC_STRING_INDEX,
    GET_NUM_ALL_VFILES_STRING_INDEX,
    GET_NUM_SEGMENTS_OF_SHREC_STRING_INDEX,
    UNKNOWN_STATEMENT_STRING_INDEX
} MFS_STATEMENT_STRING_INDEX;

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
static char *MFS_STATEMENT_STR[] =
{
    "MFS_GET_NUM_VFILE_TEMPORARY",
    "MFS_GET_NUM_OVERLAPPING_VFILES",
    "MFS_GET_NUM_SHRECS_TO_BE_DELETED",
    "MFS_GET_NUM_SHREC_VFILES",
    "MFS_GET_NUM_ALL_SHREC",
    "MFS_GET_NUM_ALL_VFILES",
    "MFS_GET_NUM_SEGMENTS_OF_SHREC",
    "UNKNOWN STATEMENT"
};
#endif

/******************************************************************************\
  \Constants
\******************************************************************************/
#define MFS_DATABASE_FILE           "MFS.DB"
#define MFS_MAX_DB_NAME_LENGTH      6U
/* RONNI - is this long enough? */
#define MFS_MAX_DB_PATH_LENGTH      64U

#define MFS_15_SECOND_IN_MS         (15U * 1000U)

typedef struct
{
    XBOOL                    bInUse;
    DBENGINE_API_DbContext  *mfs_db;
    DBENGINE_API_Stmt       *mfs_prepared[MFS_LAST_STATEMENT];
    int                     inTransaction;
    bool                    inExternalTransaction;
    char                    mfsDbPath[MFS_MAX_DB_PATH_LENGTH+MFS_MAX_DB_NAME_LENGTH];
}MFS_DB_CONTEXT;


/* In the past here was a DB context for each thread but only one disk.
   After that, the same context was used for all the threads.
   Now there is a context foro all the threads but per disk activated.*/
#define MFS_MAX_DISK_ACTIVATED    2

#undef MFS_USE_SQLITE_PROFILER
//#define MFS_USE_SQLITE_PROFILER

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)  /* debug code for this level needs to be generated */
#define CHECK_IF_NULL(pStmt, paramName, status)  CheckIfNull((pStmt), (paramName), &(status))
#else
#define CHECK_IF_NULL(pStmt, paramName, status)  CheckIfNull((pStmt), "", &(status))
#endif


#if (XDEBUG_CONFIG_COMPILE_LEVEL >= XDEBUG_LEVEL_ERR1)      /* debug code for this level needs to be generated */
#define CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId, status, msg)  MFSDBWRAP_CheckForNotOkSystemStatus((dbConId), (status), (msg))
#define CHECK_FOR_NOT_DONE_SYSTEM_STATUS(dbConId, status, msg)  MFSDBWRAP_CheckForNotDoneSystemStatus((dbConId), (status), (msg))
#define CHECK_FOR_NOT_ROW_SYSTEM_STATUS(dbConId, status, msg)  MFSDBWRAP_CheckForNotRowSystemStatus((dbConId), (status), (msg))
#define CHECK_FOR_NOT_OK_SYSTEM_STATUS_BY_MFSDB(mfs_db, status, msg) MFSDBWRAP_CheckForNotOkSystemStatusByMfsDb((mfs_db), (status), (msg))
#else
#define CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId, status, msg)
#define CHECK_FOR_NOT_DONE_SYSTEM_STATUS(dbConId, status, msg)
#define CHECK_FOR_NOT_ROW_SYSTEM_STATUS(dbConId, status, msg)
#define CHECK_FOR_NOT_OK_SYSTEM_STATUS_BY_MFSDB(mfs_db, status, msg)
#endif

void ConvertSystemStatusToMfsStatus(SYSTEM_STATUS sysStatus, MFS_STATUS *mfsStatus);
#define CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus)     ConvertSystemStatusToMfsStatus((sysStatus), &(mfsStatus))

void ConvertSystemStatusToMfsStatus(SYSTEM_STATUS sysStatus, MFS_STATUS *mfsStatus)
{
    if (*mfsStatus == MFS_STATUS_OK)
    {
        if ((!SYSTEM_STATUS_IS_OK(sysStatus)) &&
            (sysStatus!=DBENGINE_API_STATUS_DONE) &&
            (sysStatus!=DBENGINE_API_STATUS_ROW))
        {
            *mfsStatus = MFS_STATUS_ERROR;
        }
    }
}

#define  MFS_DBENGINE_API_ColumnInt(pStmt, index, isExist, dbConId, msg) \
            sysStatus = DBENGINE_API_ColumnInt((pStmt),(index), (isExist)); \
            CHECK_FOR_NOT_OK_SYSTEM_STATUS((dbConId), (sysStatus),  (msg))

#define  MFS_DBENGINE_API_BindInt(pStmt, index, field, dbConId, msg) \
        sysStatus = DBENGINE_API_BindInt((pStmt), (int)(index), (int)(field)); \
        CHECK_FOR_NOT_OK_SYSTEM_STATUS((dbConId), (sysStatus), (msg))

#define  MFS_DBENGINE_API_ColumnText(pStmt, index, text, dbConId, msg) \
            sysStatus = DBENGINE_API_ColumnText((pStmt), (int)(index), (char**)(text)); \
            CHECK_FOR_NOT_OK_SYSTEM_STATUS((dbConId), (sysStatus), (msg))

#define  MFS_DBENGINE_API_BindText(pStmt, index, string, stringlen, dbConId, msg) \
        sysStatus = DBENGINE_API_BindText((pStmt), (int)(index), (char*)(string), (int)(stringlen)); \
        CHECK_FOR_NOT_OK_SYSTEM_STATUS((dbConId), (sysStatus), (msg))

/******************************************************************************\
  \Functions prototypes
\******************************************************************************/

void MFS_DBENGINE_API_Errmsg(DBENGINE_API_DbContext* dbContext,  char **errmsg);
void MFS_DBENGINE_API_Free(char *errmsg);
void MFSDBWRAP_CheckForNotOkSystemStatus(MFS_STORAGE_DB_CONTEXT_ID             dbConId,
                                         SYSTEM_STATUS status, const char  *msg);
void MFSDBWRAP_CheckForNotOkSystemStatusByMfsDb(DBENGINE_API_DbContext  *mfs_db,
                                           SYSTEM_STATUS status, const char  *msg);
void MFSDBWRAP_CheckForNotDoneSystemStatus(MFS_STORAGE_DB_CONTEXT_ID             dbConId,
                                           SYSTEM_STATUS status, const char *msg);
void MFSDBWRAP_CheckForNotRowSystemStatus(MFS_STORAGE_DB_CONTEXT_ID             dbConId,
                                          SYSTEM_STATUS status, const char *msg);

static MFS_STATUS MFSDBWRAP_GetDbContext(MFS_STORAGE_DB_CONTEXT_ID             dbConId,
                                         MFS_DB_CONTEXT **ppContext);

static MFS_STATUS MFSDBWRAP_InitDbContext (SYSTEMCOMMON_DEVICE_HANDLE             deviceHandle,
                                           MFS_DB_CONTEXT                       **ppContext,
                                           MFS_STORAGE_DB_CONTEXT_ID             *pDbConId);

static MFS_STATUS MFSDBWRAP_ReleaseDbContext (MFS_STORAGE_DB_CONTEXT_ID             dbConId);

static MFS_STATUS MFSDBWRAP_PrepareStatements(MFS_STORAGE_DB_CONTEXT_ID             dbConId);

static DBENGINE_API_Stmt *MFSDBWRAP_GetPrepared(MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                                MFS_STATEMENT statement_num);

static DBENGINE_API_Stmt *MFSDBWRAP_GetPreparedByRequestType(MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                                             MFS_STORAGE_REQUEST_TYPE  reqType,
                                                             MFS_STATEMENT_STRING_INDEX *pStrIndex,
                                                             MFS_STATEMENT *pStmtNum);

static SYSTEM_STATUS MFSDBWRAP_ResetFinalize(MFS_STORAGE_DB_CONTEXT_ID      dbConId,
                                             MFS_STATEMENT                  statement_num);


static MFS_STATUS MFSDBWRAP_BeginTransaction(MFS_STORAGE_DB_CONTEXT_ID       dbConId,
                                             MFS_DB_CONTEXT                 *pContext,
                                             bool                            isInternal);

static MFS_STATUS MFSDBWRAP_EndTransaction(MFS_STORAGE_DB_CONTEXT_ID     dbConId,
                                           MFS_DB_CONTEXT               *pContext,
                                           bool                          isInternal);

static void MFSDBWRAP_RollbackTransaction(MFS_STORAGE_DB_CONTEXT_ID      dbConId,
                                          MFS_DB_CONTEXT                *pContext,
                                          bool                           isInternal);

static void MFSDBWRAP_OverlapHiLowFunc(
                            DBENGINE_API_DbContext *pContext,
                            int argc,
                            DBENGINE_API_Value **argv
                            );

static MFS_STATUS MFSDBWRAP_GetShrecDataFromSqlResult(MFS_STORAGE_DB_CONTEXT_ID          dbConId,
                                                      MFS_STORAGE_SHREC_DATA *pShrecData,
                                                      DBENGINE_API_Stmt *pStmt);

static MFS_STATUS MFSDBWRAP_GetVfileDataFromSqlResult(MFS_STORAGE_DB_CONTEXT_ID          dbConId,
                                                      MFS_STORAGE_VFILE_DATA *pVfileData,
                                                      DBENGINE_API_Stmt *pStmt);

static MFS_STATUS MFSDBWRAP_GetGCHistoryDataFromSqlResult(MFS_STORAGE_DB_CONTEXT_ID          dbConId,
                                                          MFS_STORAGE_GC_HISTORY_DATA  *pGCHistoryData,
                                                          DBENGINE_API_Stmt               *pStmt);

static MFS_STATUS MFSDBWRAP_BindShrecData(MFS_STORAGE_DB_CONTEXT_ID          dbConId,
                                          const MFS_STORAGE_SHREC_DATA      *pShrecData,
                                          DBENGINE_API_Stmt                 *pStmt,
                                          int                                startColumn);

static MFS_STATUS MFSDBWRAP_BindVfileData(MFS_STORAGE_DB_CONTEXT_ID          dbConId,
                                          const MFS_STORAGE_VFILE_DATA      *pVfileData,
                                          DBENGINE_API_Stmt                 *pStmt,
                                          int                                startColumn);

static MFS_STATUS MFSDBWRAP_BindGCHistoryData(MFS_STORAGE_DB_CONTEXT_ID          dbConId,
                                              const MFS_STORAGE_GC_HISTORY_DATA  *pGCHistoryData,
                                              DBENGINE_API_Stmt                  *pStmt,
                                              int                                startColumn);

static MFS_STATUS MFSDBWRAP_BindShrecSegmentData(MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                                 const MFS_STORAGE_SHREC_SEGMENT_DATA *pShrecSegmentData,
                                                 DBENGINE_API_Stmt                    *pStmt,
                                                 int                                  startColumn);

static MFS_STATUS MFSDBWRAP_GetSegmentDataFromSqlResult(MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                                        MFS_STORAGE_SHREC_SEGMENT_DATA  *pShrecSegmentData,
                                                        DBENGINE_API_Stmt   *pStmt);

static MFS_STATUS MFSDBWRAP_RollbackSchema(MFS_STORAGE_DB_CONTEXT_ID             dbConId);
static void CheckIfNull(const void *pStmt, const char *paramName, MFS_STATUS *status);

#ifndef FUSION_PVR_PLAYBACK_SUPPORT
static DBENGINE_API_BACKUP_POLICY MFS_STORAGE_getDBEngineBackupPolicy(void);
#endif /* FUSION_PVR_PLAYBACK_SUPPORT */

#ifdef MFS_USE_SQLITE_PROFILER
static void sqlProfileCallback(
                                void*           stam,
                                const char*     sqlString,
                                unsigned long   milliSeconds
                                );

extern void *sqlite3_profile(DBENGINE_API_DbContext *db,
                             void (*xProfile)(void* p1,const char* p2,unsigned long p3),
                             void *pArg);
#endif


/* This is number of columns in shrec table excluding isToBeDeleted */
#define NUM_OF_SHREC_COLUMNS   (10)   /* doesn't include "sourceLoc" field */

/* This is number of columns in vfile table */
#define NUM_OF_VFILE_COLUMNS   (12)

/******************************************************************************\
 \MODULE-LEVEL DATA
\******************************************************************************/

/*
    Three tables are created with mfsDatabaseSchemaInit:
    MFS_VERSION - stores the version of the current DB
    MFS_SHREC - stores all the shrec info
    MFS_VFILE - stores all the vfile info

    Since some of the information is 64 bit, those fields are split up into
    two columns in the database: high and low.

    The database only deals with SIGNED integers, so if the value 0xFFFFFFFF
    is inserted, it will relate to it as -1.  This must be taken into
    consideration when performing any operations on the data in the DB, and
    a workaround to meet the needs of having an unsigned low value may be
    necessary.

    MFS_VERSION will always have only one row.  Any SetVersion will remove
    the current row and insert one in its place.

    MFS_SHREC and MFS_VFILE have their respective Id's as their primary key.

*/
static char *mfsDatabaseSchemaInit[] = {
    "CREATE TABLE MFS_VERSION("
        "versionMajor INTEGER NOT NULL,"
        "versionMinor INTEGER NOT NULL,"
        "versionRollbackScript TEXT) ;",
    "INSERT INTO MFS_VERSION VALUES (1, 1, NULL) ;",
    "CREATE TABLE MFS_SHREC ("
        "shrecId INTEGER PRIMARY KEY AUTOINCREMENT NOT NULL,"
        "shrecMdiEndTimeHigh INTEGER,"
        "shrecMdiEndTimeLow INTEGER,"
        "shrecMdiEndBytesHigh INTEGER,"
        "shrecMdiEndBytesLow INTEGER,"
        "pfilePath TEXT, "
        "isToBeDeleted INTEGER,"
        "shrecStatus INTEGER,"
        "shrecType INTEGER,"
        "isGcNeeded INTEGER,"
        "acqStatus INTEGER,"
        "sourceLoc TEXT);",
    "CREATE TABLE MFS_VFILE ("
        "vfileId INTEGER PRIMARY KEY AUTOINCREMENT NOT NULL,"
        "vfileShrecId INTEGER,"
        "vfileMdiStartTimeHigh INTEGER ,"
        "vfileMdiStartTimeLow INTEGER ,"
        "vfileMdiEndTimeHigh INTEGER ,"
        "vfileMdiEndTimeLow INTEGER ,"
        "vfileMdiStartBytesHigh INTEGER ,"
        "vfileMdiStartBytesLow INTEGER ,"
        "vfileMdiEndBytesHigh INTEGER ,"
        "vfileMdiEndBytesLow INTEGER ,"
        "isTemp INTEGER ,"
        "vfileStatus INTEGER );",

    "CREATE TABLE MFS_GC_HISTORY ("
        "shrecId INTEGER PRIMARY KEY AUTOINCREMENT NOT NULL,"
        "holeStartTimeHigh INTEGER,"
        "holeStartTimeLow INTEGER,"
        "holeStartBytesHigh INTEGER,"
        "holeStartBytesLow INTEGER,"
        "holeEndTimeHigh INTEGER,"
        "holeEndTimeLow INTEGER,"
        "holeEndBytesHigh INTEGER,"
        "holeEndBytesLow INTEGER) ;",

    "CREATE TABLE MFS_SHRECS_SEG ("
        "segmentId INTEGER PRIMARY KEY AUTOINCREMENT NOT NULL,"
        "shrecId INTEGER,"
        "segStartTimeHigh INTEGER,"
        "segStartTimeLow INTEGER,"
        "segStartBytesHigh INTEGER,"
        "segStartBytesLow INTEGER,"
        "segEndTimeHigh INTEGER,"
        "segEndTimeLow INTEGER,"
        "segEndBytesHigh INTEGER,"
        "segEndBytesLow INTEGER) ;",

    "CREATE INDEX VFILE_SHRECID_INDEX "
        "on MFS_VFILE (vfileShrecId) ",

    "CREATE INDEX SEGMENT_SHRECID_INDEX "
        "on MFS_SHRECS_SEG (shrecId) ",

    "CREATE TRIGGER MFS_VFILE_DELETE_TRIGGER AFTER DELETE "
        "ON MFS_VFILE "
        "BEGIN "
        "UPDATE MFS_SHREC "
        "set isToBeDeleted=1 "
        "WHERE shrecId = old.vfileShrecId "
        "AND "
        "0=(SELECT COUNT(1) FROM MFS_VFILE "
        "WHERE vfileShrecId=old.vfileShrecId); "
        "END",

    "CREATE TRIGGER MFS_VFILE_CREATE_TRIGGER AFTER INSERT "
        "ON MFS_VFILE "
        "BEGIN "
        "UPDATE MFS_SHREC "
        "set isToBeDeleted=0 "
        "WHERE shrecId = new.vfileShrecId ;"
        "END",
    NULL };



typedef struct _MFS_SCHEMA_UPGRADE
{
    int minor_version;
    char **sqlStmtArray;

} MFS_SCHEMA_UPGRADE;

static char *mfsVer1UpgradeScript[] = {
    "ALTER TABLE MFS_SHREC ADD COLUMN acqStatus INTEGER",
    NULL };

static char *mfsVer2UpgradeScript[] = {
    "ALTER TABLE MFS_SHREC ADD COLUMN sourceLoc INTEGER",
    NULL };

static MFS_SCHEMA_UPGRADE f_mfsDbUpgradeSchemaVersion[] = {
    {1, mfsVer1UpgradeScript}, /* upgrade from version 1 to 2 */
    {2, mfsVer2UpgradeScript}, /* upgrade from version 2 to 3 */
    {0, NULL}
}; /* end of upgrades */



/*
    The following array contains the various SQL statements for all the
    actions performed on the database.

    MFS_EXISTS - This checks whether or not the database exists.  It does
                so by checking the "master" table to see if the MFS_VERSION
                table exists.  It is assumed that if the MFS_VERSION table
                exists, then the entire DB exists and is ok.
    MFS_SET_VERSION - This sets the version of the database.
    MFS_GET_VERSION - This gets the version of the database.
    MFS_GET_ROLLBACK_SCRIPT - this scripts extracts the rollback script
    MFS_CREATE_SHREC_ENTITY - This creates a row in the MFS_SHREC table
                with data for every column.
    MFS_CREATE_VFILE_ENTITY - This creates a row in the MFS_VFILE table
                with data for every colunm.
    MFS_SET_SHREC_DATA - This sets all the columns in an existing row in the
                MFS_SHREC table based on the shrecId.
    MFS_SET_VFILE_DATA - This sets all the columns in an existing row in the
                MFS_VFILE table based on the vfileId.
    MFS_GET_SHREC_DATA - This gets all the columns in an existing row in the
                MFS_SHREC table based on the shrecId.
    MFS_GET_VFILE_DATA - This gets all the columns in an existing row in the
                MFS_VFILE table based on the vfileId.
    MFS_SET_SHREC_PROPERTIES - This sets specific columns in an existing row
                in the MFS_SHREC table based on the shrecId.  The other
                columns remain as they were previously.
    MFS_SET_VFILE_PROPERTIES - This sets specific columns in an existing row
                in the MFS_SHREC table based on the vfileId.  The other
                columns remain as they were previously.
    MFS_SET_SHREC_COUNTER - This sets the shrecId field base value.
                ShrecIds after this will be incremental from this value.
    MFS_SET_VFILE_COUNTER - This sets the vfileId field base value.
                ShrecIds after this will be incremental from this value.
    MFS_GET_NEXT_SHREC_ID1 - This is the first in the set of three statements
                used to get the next shrecId. This statement performs a
                dummy insert into the MFS_SHREC table, which will increment
                the counter of the shrecId.
    MFS_GET_NEXT_SHREC_ID2 - This is the second in the set of three statements
                used to get the next shrecId.  This statement deletes the
                dummy row previously inserted into the MFS_SHREC table.
    MFS_GET_NEXT_SHREC_ID3 - This is the last in the set of three statements
                used to get the next shrecId.  This statement returns the
                new value of the counter to be used as the new unique shrecId.
    MFS_GET_NEXT_VFILE_ID1 - This is the first in the set of three statements
                used to get the next vfileId. This statement performs a
                dummy insert into the MFS_VFILE table, which will increment
                the counter of the shrecId.
    MFS_GET_NEXT_VFILE_ID2 - This is the second in the set of three statements
                used to get the next vfileId.  This statement deletes the
                dummy row previously inserted into the MFS_VFILE table.
    MFS_GET_NEXT_VFILE_ID3 - This is the last in the set of three statements
                used to get the next vfileId.  This statement returns the
                new value of the counter to be used as the new unique vfileId.
    MFS_DELETE_SHREC - This deletes a row from the MFS_SHREC table based on
                shrecId.
    MFS_DELETE_VFILE - This deletes a row from the MFS_VFILE table based on
                vfileId.
    MFS_GET_NUM_VFILE_TEMPORARY - Returnes the number of vfile with isTemp=1.
    MFS_GET_ALL_VFILE_TEMPORARY - Returnes all the vfiles with isTemp=1.
    MFS_GET_OVERLAPPING_VFILES - This retrieves the id, startBytes, and
                endBytes of all the vfiles on whose bytes overlap the given
                vfile's bytes and whose vfileShrecId is the same as the
                given vfile's vfileShrecId.
                'Overlap' is defined as having any bytes in common, beginning
                with startBytes and ending with endBytes. The 'overlap'
                function takes into account the fact that the 'low' column is
                stored as a signed integer even though it should be interpreted
                as unsigned.
                The rows returned are ordered ascending by startBytes.
    MFS_GET_NUM_OVERLAPPING_VFILES - This retrieves number of overlapping vfiles
                as would be returned by the previous statement.
    MFS_GET_ALL_SHRECS_DATA - This retrieves all the rows of MFS_SHREC.  This
                is used for printint out the DB.
    MFS_GET_VFILE_DATA_OF_SHREC - This retrieves all the rows of MFS_VFILE
                with the given shrecId.  This is used for printing out the
                DB.
    MFS_GET_VFILES_WITHOUT_SHREC - This retrieves all the rows of MFS_VFILE
                whose shrecId is not found in the MFS_SHREC table.  This is
                used for printing out the DB.
    MFS_SET_SHREC_SOURCE_LOC - Sets the sourceLoc field in the shrec table.
    MFS_GET_SHREC_SOURCE_LOC - Gets the sourceLoc field from the shrec table.
    MFS_IS_SHREC_SOURCE_LOC_UPDATE_REQUIRED - Discovers if one of the regular/legacy shrecs has a NULL sourceLoc.
    MFS_IS_SHREC_A_SOURCE_LOC_MATCH - Discovers if one the shrec matches the sourceLoc.
    MFS_LAST_STATEMENT
*/
static char *mfsStatements[] ={
/* MFS_EXISTS */
    "SELECT 1 FROM SQLITE_MASTER WHERE NAME=\"MFS_VERSION\"",
/* MFS_SET_VERSION */
    "DELETE FROM MFS_VERSION; INSERT INTO MFS_VERSION(versionMajor, versionMinor)"
        " VALUES (%lu, %lu)",
/* MFS_GET_VERSION */
    "SELECT versionMajor, versionMinor FROM MFS_VERSION",
/* MFS_GET_ROLLBACK_SCRIPT */
    "SELECT versionRollbackScript FROM MFS_VERSION",
/* MFS_CREATE_SHREC_ENTITY */
    "INSERT INTO MFS_SHREC ("
        "shrecId,"
        "shrecMdiEndTimeHigh,"
        "shrecMdiEndTimeLow,"
        "shrecMdiEndBytesHigh,"
        "shrecMdiEndBytesLow,"
        "pfilePath,"
        "isToBeDeleted,"
        "shrecStatus,"
        "shrecType,"
        "isGcNeeded,"
        "acqStatus)"
        " VALUES (:A,:B,:C,:D,:E,:F,1,:G,:H,:I,:J)",
/* MFS_CREATE_VFILE_ENTITY */
    "INSERT INTO MFS_VFILE ("
        "vfileId ,"
        "vfileShrecId,"
        "vfileMdiStartTimeHigh,"
        "vfileMdiStartTimeLow,"
        "vfileMdiEndTimeHigh,"
        "vfileMdiEndTimeLow,"
        "vfileMdiStartBytesHigh,"
        "vfileMdiStartBytesLow,"
        "vfileMdiEndBytesHigh,"
        "vfileMdiEndBytesLow,"
        "isTemp,"
        "vfileStatus)"
        "VALUES (:A,:B,:C,:D,:E,:F,:G,:H,:I,:J,:K,:L)",
/* MFS_SET_SHREC_DATA */
        "UPDATE MFS_SHREC "
        "SET shrecMdiEndTimeHigh = :A,"
        "shrecMdiEndTimeLow = :B,"
        "shrecMdiEndBytesHigh = :C,"
        "shrecMdiEndBytesLow = :D,"
        "pfilePath = :E,"
        "shrecStatus = :F,"
        "shrecType = :G,"
        "isGcNeeded = :H,"
        "acqStatus = :I"
        " WHERE shrecId = :J",
/* MFS_SET_VFILE_DATA */
    "UPDATE MFS_VFILE "
        "SET vfileShrecId =:A,"
        "vfileMdiStartTimeHigh = :B,"
        "vfileMdiStartTimeLow = :C,"
        "vfileMdiEndTimeHigh = :D,"
        "vfileMdiEndTimeLow = :E,"
        "vfileMdiStartBytesHigh = :F,"
        "vfileMdiStartBytesLow = :G,"
        "vfileMdiEndBytesHigh = :H,"
        "vfileMdiEndBytesLow = :I,"
        "isTemp = :J,"
        "vfileStatus = :K"
        " WHERE vfileId = :L",
/* MFS_GET_SHREC_DATA */
    "SELECT shrecId,"
        "shrecMdiEndTimeHigh,"
        "shrecMdiEndTimeLow,"
        "shrecMdiEndBytesHigh,"
        "shrecMdiEndBytesLow,"
        "pfilePath,"
        "shrecStatus,"
        "shrecType,"
        "isGcNeeded,"
        "acqStatus"
        " FROM MFS_SHREC"
        " WHERE shrecId = :A",
/* MFS_GET_VFILE_DATA */
    "SELECT vfileId ,"
        "vfileShrecId,"
        "vfileMdiStartTimeHigh,"
        "vfileMdiStartTimeLow,"
        "vfileMdiEndTimeHigh,"
        "vfileMdiEndTimeLow,"
        "vfileMdiStartBytesHigh,"
        "vfileMdiStartBytesLow,"
        "vfileMdiEndBytesHigh,"
        "vfileMdiEndBytesLow,"
        "isTemp,"
        "vfileStatus "
        "FROM MFS_VFILE "
        "WHERE vfileId = :A",
/* MFS_SET_SHREC_PROPERTIES */
    "UPDATE MFS_SHREC "
        /* if a specific property has not been set (so it is
        null), then use its current value */
        /* ifnull returns the first non-null value */
        "SET shrecMdiEndTimeHigh = ifnull(:A,shrecMdiEndTimeHigh),"
        "shrecMdiEndTimeLow = ifnull(:B,shrecMdiEndTimeLow),"
        "shrecMdiEndBytesHigh = ifnull(:C,shrecMdiEndBytesHigh),"
        "shrecMdiEndBytesLow = ifnull(:D,shrecMdiEndBytesLow),"
        "pfilePath = ifnull(:E,pfilePath),"
        "shrecStatus = ifnull(:F,shrecStatus),"
        "shrecType = ifnull(:G,shrecType),"
        "isGcNeeded = ifnull(:H,isGcNeeded),"
        "acqStatus = ifnull(:I,acqStatus)"
        " WHERE shrecId = :J",
/* MFS_SET_VFILE_PROPERTIES */
    "UPDATE MFS_VFILE "
        /* if a specific property has not been set (so it is
        null), then use its current value */
        /* ifnull returns the first non-null value */
        "SET vfileShrecId =ifnull(:A,vfileShrecId),"
        "vfileMdiStartTimeHigh = ifnull(:B,vfileMdiStartTimeHigh),"
        "vfileMdiStartTimeLow = ifnull(:C,vfileMdiStartTimeLow),"
        "vfileMdiEndTimeHigh = ifnull(:D,vfileMdiEndTimeHigh),"
        "vfileMdiEndTimeLow = ifnull(:E,vfileMdiEndTimeLow),"
        "vfileMdiStartBytesHigh = ifnull(:F,vfileMdiStartBytesHigh),"
        "vfileMdiStartBytesLow = ifnull(:G,vfileMdiStartBytesLow),"
        "vfileMdiEndBytesHigh = ifnull(:H,vfileMdiEndBytesHigh),"
        "vfileMdiEndBytesLow = ifnull(:I,vfileMdiEndBytesLow),"
        "isTemp = ifnull(:J,isTemp),"
        "vfileStatus = ifnull(:K,vfileStatus)"
        " WHERE vfileId = :L",
/* MFS_SET_SHREC_COUNTER */
    "INSERT INTO MFS_SHREC (shrecId) VALUES (%lu); "
    "DELETE FROM MFS_SHREC WHERE shrecId=%lu",
/* MFS_SET_VFILE_COUNTER */
    "INSERT INTO MFS_VFILE (vfileId) VALUES (%lu); "
    "DELETE FROM MFS_VFILE WHERE vfileId=%lu",
/* MFS_GET_NEXT_SHREC_ID1 */
    "INSERT INTO MFS_SHREC(shrecId) "
    "SELECT seq+1 FROM SQLITE_SEQUENCE WHERE name =\'MFS_SHREC\';",
/* MFS_GET_NEXT_SHREC_ID2 */
    "DELETE FROM MFS_SHREC "
    "WHERE shrecId="
    "(SELECT seq FROM SQLITE_SEQUENCE WHERE name =\'MFS_SHREC\');",
/* MFS_GET_NEXT_SHREC_ID3 */
    "SELECT seq FROM SQLITE_SEQUENCE "
    "WHERE name =\'MFS_SHREC\';",
/* MFS_GET_NEXT_VFILE_ID1 */
    "INSERT INTO MFS_VFILE(vfileId) "
    "SELECT seq+1 FROM SQLITE_SEQUENCE WHERE name =\'MFS_VFILE\';",
/* MFS_GET_NEXT_VFILE_ID2 */
    "DELETE FROM MFS_VFILE "
    "WHERE vfileId="
    "(SELECT seq FROM SQLITE_SEQUENCE WHERE name =\'MFS_VFILE\');",
/* MFS_GET_NEXT_VFILE_ID3 */
    "SELECT seq FROM SQLITE_SEQUENCE "
    "WHERE name =\'MFS_VFILE\';",
/* MFS_DELETE_SHREC */
    "DELETE FROM MFS_SHREC WHERE shrecId = :A",
/* MFS_DELETE_VFILE */
    "DELETE FROM MFS_VFILE WHERE vfileId = :A",
/* MFS_GET_NUM_VFILE_TEMPORARY */
    "SELECT COUNT(1) FROM MFS_VFILE "
        "WHERE isTemp = 1",
/* MFS_GET_ALL_VFILE_TEMPORARY */
    "SELECT vfileId ,"
        "vfileShrecId,"
        "vfileMdiStartTimeHigh,"
        "vfileMdiStartTimeLow,"
        "vfileMdiEndTimeHigh,"
        "vfileMdiEndTimeLow,"
        "vfileMdiStartBytesHigh,"
        "vfileMdiStartBytesLow,"
        "vfileMdiEndBytesHigh,"
        "vfileMdiEndBytesLow,"
        "isTemp,"
        "vfileStatus "
        "FROM MFS_VFILE "
        "WHERE isTemp = 1",
/*  MFS_GET_OVERLAPPING_VFILES */
    "SELECT  ALL2COMPARE.vfileId,"
    "ALL2COMPARE.vfileMdiStartBytesHigh,"
    "ALL2COMPARE.vfileMdiStartBytesLow, "
    "ALL2COMPARE.vfileMdiEndBytesHigh,"
    "ALL2COMPARE.vfileMdiEndBytesLow "
    "FROM MFS_VFILE REF, MFS_VFILE ALL2COMPARE "
    "WHERE REF.vfileId = :A "
    /* Where the shrec id is the same */
    "AND ALL2COMPARE.vfileShrecId = REF.vfileShrecId "
    /* And do not return this vfile */
    "AND ALL2COMPARE.vfileId != REF.vfileId "
    /* And the bytes overlap*/
    "AND overlapHiLow(REF.vfileMdiStartBytesHigh,"
    "REF.vfileMdiStartBytesLow,REF.vfileMdiEndBytesHigh,"
    "REF.vfileMdiEndBytesLow,"
    "ALL2COMPARE.vfileMdiStartBytesHigh,ALL2COMPARE.vfileMdiStartBytesLow,"
    "ALL2COMPARE.vfileMdiEndBytesHigh,ALL2COMPARE.vfileMdiEndBytesLow) "
    /* Order ascending by startBytes, taking into
    account that it is made up of High/Low and that
    the low is stored as signed even though it should
    be interpreted as unsigned. */
    "ORDER BY ALL2COMPARE.vfileMdiStartBytesHigh ASC, "
    "(ALL2COMPARE.vfileMdiStartBytesLow<0) ASC, "
    "ALL2COMPARE.vfileMdiStartBytesLow ASC",
/*  MFS_GET_NUM_OVERLAPPING_VFILES */
    "SELECT  COUNT(1) "
    "FROM MFS_VFILE REF, MFS_VFILE ALL2COMPARE "
    "WHERE REF.vfileId = :A "
    /* Where the shrec id is the same */
    "AND ALL2COMPARE.vfileShrecId = REF.vfileShrecId "
    /* And do not return this vfile */
    "AND ALL2COMPARE.vfileId != REF.vfileId "
    /* And the bytes overlap*/
    "AND overlapHiLow(REF.vfileMdiStartBytesHigh,"
    "REF.vfileMdiStartBytesLow,REF.vfileMdiEndBytesHigh,"
    "REF.vfileMdiEndBytesLow,"
    "ALL2COMPARE.vfileMdiStartBytesHigh,ALL2COMPARE.vfileMdiStartBytesLow,"
    "ALL2COMPARE.vfileMdiEndBytesHigh,ALL2COMPARE.vfileMdiEndBytesLow) "
    /* Order ascending by startBytes, taking into
    account that it is made up of High/Low and that
    the low is stored as signed even though it should
    be interpreted as unsigned. */
    "ORDER BY ALL2COMPARE.vfileMdiStartBytesHigh ASC, "
    "(ALL2COMPARE.vfileMdiStartBytesLow<0) ASC, "
    "ALL2COMPARE.vfileMdiStartBytesLow ASC",
/* MFS_GET_ALL_SHRECS_DATA,*/
    "SELECT shrecId ,"
        "shrecMdiEndTimeHigh,"
        "shrecMdiEndTimeLow ,"
        "shrecMdiEndBytesHigh,"
        "shrecMdiEndBytesLow,"
        "pfilePath,"
        "shrecStatus,"
        "shrecType,"
        "isGcNeeded, "
        "acqStatus "
        "FROM MFS_SHREC ",
/* MFS_GET_VFILE_DATA_OF_SHREC,*/
    "SELECT vfileId ,"
        "vfileShrecId,"
        "vfileMdiStartTimeHigh,"
        "vfileMdiStartTimeLow,"
        "vfileMdiEndTimeHigh,"
        "vfileMdiEndTimeLow,"
        "vfileMdiStartBytesHigh,"
        "vfileMdiStartBytesLow,"
        "vfileMdiEndBytesHigh,"
        "vfileMdiEndBytesLow,"
        "isTemp,"
        "vfileStatus "
        "FROM MFS_VFILE "
        "WHERE vfileShrecId = :A",
/*  MFS_GET_VFILES_WITHOUT_SHREC,*/
    "SELECT vfileId ,"
        "vfileShrecId,"
        "vfileMdiStartTimeHigh,"
        "vfileMdiStartTimeLow,"
        "vfileMdiEndTimeHigh,"
        "vfileMdiEndTimeLow,"
        "vfileMdiStartBytesHigh,"
        "vfileMdiStartBytesLow,"
        "vfileMdiEndBytesHigh,"
        "vfileMdiEndBytesLow,"
        "isTemp,"
        "vfileStatus "
        "FROM MFS_VFILE "
        "WHERE vfileShrecId NOT IN (SELECT shrecId FROM MFS_SHREC)",
/* MFS_IS_SHREC_TO_BE_DELETED */ /* 15 */
        "SELECT isToBeDeleted FROM MFS_SHREC WHERE shrecId =:A",
/* MFS_GET_NUM_SHRECS_TO_BE_DELETED */
        "SELECT COUNT(1) FROM MFS_SHREC "
        "WHERE isToBeDeleted=1",
/* MFS_GET_ALL_SHRECS_TO_BE_DELETED */
        "SELECT shrecId, pfilePath FROM MFS_SHREC "
        "WHERE isToBeDeleted=1",
/* MFS_STORE_DELETED_SEGMENT */
    "INSERT INTO MFS_GC_HISTORY ("
        "shrecId,"
        "holeStartTimeHigh,"
        "holeStartTimeLow,"
        "holeStartBytesHigh,"
        "holeStartBytesLow,"
        "holeEndTimeHigh,"
        "holeEndTimeLow,"
        "holeEndBytesHigh,"
        "holeEndBytesLow )"
        "VALUES (:A,:B,:C,:D,:E,:F,:G,:H,:I)",
/* MFS_GET_GC_HISTORY_DATA */
    "SELECT * FROM MFS_GC_HISTORY ",
/* MFS_CLEAN_GC_HISTORY */
    "DELETE FROM MFS_GC_HISTORY",
/* MFS_BEGIN_TRANSACTION */
        "BEGIN IMMEDIATE TRANSACTION",
/* MFS_END_TRANSACTION */
        "END TRANSACTION",
/* MFS_ROLLBACK_TRANSACTION */
        "ROLLBACK TRANSACTION",
/* MFS_SELECT_CHANGES */
        "SELECT changes()",
/*  MFS_GET_NUM_SHREC_VFILES */
    "SELECT  COUNT(1) "
    "FROM MFS_VFILE "
  "WHERE vfileShrecId = :A ",
/* MFS_GET_GC_VFILES_LIST */
    "SELECT vfileMdiStartTimeHigh,"
    "vfileMdiStartTimeLow,"
    "vfileMdiEndTimeHigh,"
    "vfileMdiEndTimeLow,"
    "vfileMdiStartBytesHigh,"
    "vfileMdiStartBytesLow,"
    "vfileMdiEndBytesHigh,"
    "vfileMdiEndBytesLow "
    "FROM MFS_VFILE "
    "WHERE vfileShrecId = :A "
    /* Order ascending by startBytes, taking into   account that it is made up of
  High/Low and that the low is stored as signed even though it should
    be interpreted as unsigned. */
  "ORDER BY vfileMdiStartBytesHigh ASC, "
    "(vfileMdiStartBytesLow<0) ASC, "
    "vfileMdiStartBytesLow ASC",
/* MFS_GET_NUM_ALL_SHREC */
    "SELECT COUNT(1) FROM MFS_SHREC ",
/* MFS_GET_NUM_ALL_VFILES */
    "SELECT COUNT(1) FROM MFS_VFILE ",
/* MFS_GET_ALL_VFILES_DATA */
    "SELECT vfileId ,"
        "vfileShrecId,"
        "vfileMdiStartTimeHigh,"
        "vfileMdiStartTimeLow,"
        "vfileMdiEndTimeHigh,"
        "vfileMdiEndTimeLow,"
        "vfileMdiStartBytesHigh,"
        "vfileMdiStartBytesLow,"
        "vfileMdiEndBytesHigh,"
        "vfileMdiEndBytesLow,"
        "isTemp,"
        "vfileStatus "
        "FROM MFS_VFILE ",
/* MFS_GET_NUM_VFILES_OF_SHREC_WHERE_VEND_GREATER_THAN_OFFSET */
    "SELECT COUNT(1) FROM MFS_VFILE "
        "WHERE vfileShrecId = :A "
        "AND ( (vfileMdiEndBytesHigh > :B) OR ((vfileMdiEndBytesHigh = :B) AND ( "
        "   ((vfileMdiEndBytesLow >= 0) AND (:C >= 0) AND (vfileMdiEndBytesLow > :C)) "
        "OR ((vfileMdiEndBytesLow < 0) AND (:C < 0) AND (vfileMdiEndBytesLow > :C)) "
        "OR ((vfileMdiEndBytesLow < 0) AND (:C >= 0)) )))",
/* MFS_GET_VFILES_OF_SHREC_WHERE_VEND_GREATER_THAN_OFFSET */
    "SELECT vfileId ,"
        "vfileShrecId,"
        "vfileMdiStartTimeHigh,"
        "vfileMdiStartTimeLow,"
        "vfileMdiEndTimeHigh,"
        "vfileMdiEndTimeLow,"
        "vfileMdiStartBytesHigh,"
        "vfileMdiStartBytesLow,"
        "vfileMdiEndBytesHigh,"
        "vfileMdiEndBytesLow,"
        "isTemp,"
        "vfileStatus "
        "FROM MFS_VFILE "
        "WHERE vfileShrecId = :A "
        "AND ( (vfileMdiEndBytesHigh > :B) OR ((vfileMdiEndBytesHigh = :B) AND ( "
        "   ((vfileMdiEndBytesLow >= 0) AND (:C >= 0) AND (vfileMdiEndBytesLow > :C)) "
        "OR ((vfileMdiEndBytesLow < 0) AND (:C < 0) AND (vfileMdiEndBytesLow > :C)) "
        "OR ((vfileMdiEndBytesLow < 0) AND (:C >= 0)) )))",
/* MFS_SET_STATUS_VFILES_WITHOUT_SHREC */
    "UPDATE MFS_VFILE "
        "SET vfileStatus = :A "
        "WHERE vfileShrecId NOT IN (SELECT shrecId FROM MFS_SHREC)",
/* MFS_SET_STATUS_VFILES_OF_SHREC */
    "UPDATE MFS_VFILE "
        "SET vfileStatus = :A "
        "WHERE vfileShrecId = :B",
/* MFS_DELETE_SHRECS_WITH_SPECIFIED_STATUS */
    "DELETE FROM MFS_SHREC WHERE shrecStatus = :A",
/* MFS_DELETE_VFILES_WITH_SPECIFIED_STATUS */
    "DELETE FROM MFS_VFILE WHERE vfileStatus = :A",
/* MFS_CREATE_NEW_SHREC_SEGMENT */
    "INSERT INTO MFS_SHRECS_SEG ("
        "shrecId ,"
        "segStartTimeHigh,"
        "segStartTimeLow ,"
        "segStartBytesHigh,"
        "segStartBytesLow,"
        "segEndTimeHigh,"
        "segEndTimeLow,"
        "segEndBytesHigh,"
        "segEndBytesLow)"
        "VALUES (:A,:B,:C,:D,:E,:F,:G,:H,:I);",
/* MFS_GET_CUR_SHREC_SEGMENT_ID */
     "SELECT seq FROM SQLITE_SEQUENCE WHERE name= \'MFS_SHRECS_SEG\'",
/* MFS_DELETE_SHREC_SEGMENT */
    "DELETE FROM MFS_SHRECS_SEG WHERE segmentId = :A",

/* MFS_DELETE_ALL_SEGMENT_OF_SHREC */
    "DELETE FROM MFS_SHRECS_SEG WHERE shrecId = :A",

/* MFS_UPDATE_SHREC_SEGMENT_PROP */
    "UPDATE MFS_SHRECS_SEG "
        "SET segStartTimeHigh =:A,"
        "segStartTimeLow = :B,"
        "segStartBytesHigh = :C,"
        "segStartBytesLow = :D,"
        "segEndTimeHigh = :E,"
        "segEndTimeLow = :F,"
        "segEndBytesHigh = :G,"
        "segEndBytesLow = :H"
        " WHERE segmentId = :I",

/* MFS_GET_NUM_SEGMENTS_OF_SHREC */
    "SELECT COUNT(1) FROM MFS_SHRECS_SEG "
    "WHERE shrecId = :A ",

/* MFS_GET_SEGMENTS_OF_SHREC_ORDERED_BY_TIME */
    "SELECT segmentId,"
        "shrecId,"
        "segStartTimeHigh,"
        "segStartTimeLow ,"
        "segStartBytesHigh,"
        "segStartBytesLow,"
        "segEndTimeHigh,"
        "segEndTimeLow,"
        "segEndBytesHigh,"
        "segEndBytesLow"
    " FROM MFS_SHRECS_SEG"
    " WHERE shrecId = :A"
/* Order ascending by segStartTimeLow, taking into  account that it is made up of
High/Low and that the low is stored as signed even though it should
be interpreted as unsigned. */
  " ORDER BY segStartTimeHigh ASC, "
    "(segStartTimeLow<0) ASC, "
    "segStartTimeLow ASC",

/* MFS_SET_SHREC_SOURCE_LOC */
    "UPDATE MFS_SHREC"
    " SET sourceLoc = :A"
    " WHERE shrecId = :B",
/* MFS_GET_SHREC_SOURCE_LOC */
    "SELECT sourceLoc"
    " FROM MFS_SHREC"
    " WHERE shrecId = :A",
/* MFS_IS_SHREC_SOURCE_LOC_UPDATE_REQUIRED */
"SELECT EXISTS (SELECT 1 FROM MFS_SHREC WHERE sourceLoc IS NULL AND shrecType IN (:A,:B))",

/* MFS_IS_SHREC_A_SOURCE_LOC_MATCH */
"SELECT EXISTS (SELECT 1 FROM MFS_SHREC WHERE shrecId = :A AND sourceLoc = :B)",

/* END OF LIST*/
    NULL
} ;


#define MFS_STMT_FLAG_NONE                      0x00U /* No special handling of statement */
#define MFS_STMT_FLAG_FINALIZE_AFTER_USE        0x01U /* Finalize after each use */
#define MFS_STMT_FLAG_FINALIZE_AFTER_STARTUP    0x02U /* Finalize statement after startup */

uint8_t mfs_stmt_flags[MFS_LAST_STATEMENT] =
{
    MFS_STMT_FLAG_FINALIZE_AFTER_STARTUP,               /* MFS_EXISTS */
    MFS_STMT_FLAG_FINALIZE_AFTER_STARTUP,               /* MFS_SET_VERSION */
    MFS_STMT_FLAG_FINALIZE_AFTER_STARTUP,               /* MFS_GET_VERSION */
    MFS_STMT_FLAG_FINALIZE_AFTER_STARTUP,               /* MFS_GET_ROLLBACK_SCRIPT */
    MFS_STMT_FLAG_NONE,                                 /* MFS_CREATE_SHREC_ENTITY */
    MFS_STMT_FLAG_NONE,                                 /* MFS_CREATE_VFILE_ENTITY */
    MFS_STMT_FLAG_NONE,                                 /* MFS_SET_SHREC_DATA */
    MFS_STMT_FLAG_NONE,                                 /* MFS_SET_VFILE_DATA */
    MFS_STMT_FLAG_NONE,                                 /* MFS_GET_SHREC_DATA */
    MFS_STMT_FLAG_NONE,                                 /* MFS_GET_VFILE_DATA */
    MFS_STMT_FLAG_NONE,                                 /* MFS_SET_SHREC_PROPERTIES */
    MFS_STMT_FLAG_NONE,                                 /* MFS_SET_VFILE_PROPERTIES */
    MFS_STMT_FLAG_FINALIZE_AFTER_STARTUP,               /* MFS_SET_SHREC_COUNTER */
    MFS_STMT_FLAG_FINALIZE_AFTER_STARTUP,               /* MFS_SET_VFILE_COUNTER */
    MFS_STMT_FLAG_NONE,                                 /* MFS_GET_NEXT_SHREC_ID1 */
    MFS_STMT_FLAG_NONE,                                 /* MFS_GET_NEXT_SHREC_ID2 */
    MFS_STMT_FLAG_NONE,                                 /* MFS_GET_NEXT_SHREC_ID3 */
    MFS_STMT_FLAG_NONE,                                 /* MFS_GET_NEXT_VFILE_ID1 */
    MFS_STMT_FLAG_NONE,                                 /* MFS_GET_NEXT_VFILE_ID2 */
    MFS_STMT_FLAG_NONE,                                 /* MFS_GET_NEXT_VFILE_ID3 */
    MFS_STMT_FLAG_NONE,                                 /* MFS_DELETE_SHREC */
    MFS_STMT_FLAG_NONE,                                 /* MFS_DELETE_VFILE */
    MFS_STMT_FLAG_FINALIZE_AFTER_STARTUP,               /* MFS_GET_NUM_VFILE_TEMPORARY */
    MFS_STMT_FLAG_FINALIZE_AFTER_STARTUP,               /* MFS_GET_ALL_VFILE_TEMPORARY */
    MFS_STMT_FLAG_NONE,                                 /* MFS_GET_OVERLAPPING_VFILES */
    MFS_STMT_FLAG_NONE,                                 /* MFS_GET_NUM_OVERLAPPING_VFILES */
    MFS_STMT_FLAG_FINALIZE_AFTER_STARTUP,               /* MFS_GET_ALL_SHRECS_DATA */
    MFS_STMT_FLAG_FINALIZE_AFTER_STARTUP,               /* MFS_GET_VFILE_DATA_OF_SHREC */
    MFS_STMT_FLAG_FINALIZE_AFTER_STARTUP,               /* MFS_GET_VFILES_WITHOUT_SHREC */
    MFS_STMT_FLAG_NONE,                                 /* MFS_IS_SHREC_TO_BE_DELETED */
    MFS_STMT_FLAG_FINALIZE_AFTER_STARTUP,               /* MFS_GET_NUM_SHRECS_TO_BE_DELETED */
    MFS_STMT_FLAG_FINALIZE_AFTER_STARTUP,               /* MFS_GET_ALL_SHRECS_TO_BE_DELETED */
    MFS_STMT_FLAG_NONE,                                 /* MFS_STORE_DELETED_SEGMENT */
    MFS_STMT_FLAG_FINALIZE_AFTER_STARTUP,               /* MFS_GET_GC_HISTORY_DATA */
    MFS_STMT_FLAG_NONE,                                 /* MFS_CLEAN_GC_HISTORY */
    MFS_STMT_FLAG_NONE,                                 /* MFS_BEGIN_TRANSACTION */
    MFS_STMT_FLAG_NONE,                                 /* MFS_END_TRANSACTION */
    MFS_STMT_FLAG_FINALIZE_AFTER_USE,                   /* MFS_ROLLBACK_TRANSACTION */
    MFS_STMT_FLAG_NONE,                                 /* MFS_SELECT_CHANGES */
    MFS_STMT_FLAG_NONE,                                 /* MFS_GET_NUM_SHREC_VFILES */
    MFS_STMT_FLAG_NONE,                                 /* MFS_GET_GC_VFILES_LIST */
    MFS_STMT_FLAG_FINALIZE_AFTER_STARTUP,               /* MFS_GET_NUM_ALL_SHREC */
    MFS_STMT_FLAG_FINALIZE_AFTER_STARTUP,               /* MFS_GET_NUM_ALL_VFILES */
    MFS_STMT_FLAG_FINALIZE_AFTER_STARTUP,               /* MFS_GET_ALL_VFILES_DATA */
    MFS_STMT_FLAG_FINALIZE_AFTER_STARTUP,               /* MFS_GET_NUM_VFILES_OF_SHREC_WHERE_VEND_GREATER_THAN_OFFSET */
    MFS_STMT_FLAG_FINALIZE_AFTER_STARTUP,               /* MFS_GET_VFILES_OF_SHREC_WHERE_VEND_GREATER_THAN_OFFSET */
    MFS_STMT_FLAG_FINALIZE_AFTER_STARTUP,               /* MFS_SET_STATUS_VFILES_WITHOUT_SHREC */
    MFS_STMT_FLAG_FINALIZE_AFTER_STARTUP,               /* MFS_SET_STATUS_VFILES_OF_SHREC */
    MFS_STMT_FLAG_FINALIZE_AFTER_STARTUP,               /* MFS_DELETE_SHRECS_WITH_SPECIFIED_STATUS */
    MFS_STMT_FLAG_FINALIZE_AFTER_STARTUP,               /* MFS_DELETE_VFILES_WITH_SPECIFIED_STATUS */
    MFS_STMT_FLAG_NONE,                                 /* MFS_CREATE_NEW_SHREC_SEGMENT */
    MFS_STMT_FLAG_NONE,                                 /* MFS_GET_CUR_SHREC_SEGMENT_ID */
    MFS_STMT_FLAG_NONE,                                 /* MFS_DELETE_SHREC_SEGMENT */
    MFS_STMT_FLAG_NONE,                                 /* MFS_DELETE_ALL_SEGMENT_OF_SHREC */
    MFS_STMT_FLAG_NONE,                                 /* MFS_UPDATE_SHREC_SEGMENT_PROP */
    MFS_STMT_FLAG_NONE,                                 /* MFS_GET_NUM_SEGMENTS_OF_SHREC */
    MFS_STMT_FLAG_NONE,                                 /* MFS_GET_SEGMENTS_OF_SHREC_ORDERED_BY_TIME */
    MFS_STMT_FLAG_NONE,                                 /* MFS_SET_SHREC_SOURCE_LOC */
    MFS_STMT_FLAG_NONE,                                 /* MFS_GET_SHREC_SOURCE_LOC */
    MFS_STMT_FLAG_FINALIZE_AFTER_USE,                   /* MFS_IS_SHREC_SOURCE_LOC_UPDATE_REQUIRED */
    MFS_STMT_FLAG_NONE                                  /* MFS_IS_SHREC_A_SOURCE_LOC_MATCH */
};


static MFS_DB_CONTEXT       db_contexts_array[MFS_MAX_DISK_ACTIVATED];

static uint8_t              mountPoint[MFS_MAX_DB_PATH_LENGTH];

static  int  wrapperRequestVfileDataCount = 0;
static  int  wrapperRequestShrecDataCount = 0;

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

static void CheckIfNull(const void *pStmt, const char *paramName, MFS_STATUS *status)
{
    XDEBUG_DEFINE_FUNC_INFO("CheckIfNull");

    if (pStmt == NULL)
    {
        *status = MFS_STATUS_ERROR;
        XDEBUG_ERR2_1("%s is NULL", paramName);
    }
}

static MFS_STATUS MFSDBWRAP_RollbackSchema(MFS_STORAGE_DB_CONTEXT_ID             dbConId)
{
    SYSTEM_STATUS       sysStatus       = DBENGINE_API_STATUS_OK;
    MFS_STATUS          mfsStatus       = MFS_STATUS_OK, transStatus;
    SYSTEM_STATUS       resetSysStatus;
    DBENGINE_API_Stmt   *pStmt          = NULL;
    char                *rollbackScript = NULL;
    char                *pErrMsg        = NULL;
    MFS_DB_CONTEXT      *pContext       = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MFSDBWRAP_RollbackSchema");

    XDEBUG_TRACE1_0("Starting to rollback schema");

    if (mfsStatus == MFS_STATUS_OK)
    {
        mfsStatus = MFSDBWRAP_GetDbContext(dbConId, &pContext);
        CHECK_IF_NULL(pContext, "context",mfsStatus);

        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_GET_ROLLBACK_SCRIPT);
        CHECK_IF_NULL(pStmt,"pStmt MFS_GET_ROLLBACK_SCRIPT",mfsStatus);
    }

    if (mfsStatus == MFS_STATUS_OK)
    {
        /* Execute the SQL statement */
        sysStatus = DBENGINE_API_Step(pStmt);
        CHECK_FOR_NOT_ROW_SYSTEM_STATUS(dbConId, sysStatus, "MFS_GET_ROLLBACK_SCRIPT");
    }

    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        /* Get the result from the SQL statement */
        sysStatus = DBENGINE_API_ColumnText(pStmt,0, &rollbackScript);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId, sysStatus, "DBENGINE_API_ColumnText rollbackScript");
    }

    if (pStmt)
    {
        resetSysStatus = MFSDBWRAP_ResetFinalize(dbConId, MFS_GET_ROLLBACK_SCRIPT);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId,resetSysStatus, "MFSDBWRAP_ResetFinalize MFS_GET_ROLLBACK_SCRIPT");
    }



    if ((rollbackScript != NULL) && (SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        if (strlen(rollbackScript) > 0U)
        {
            transStatus = MFSDBWRAP_BeginTransaction(dbConId, pContext, true);

            XDEBUG_WARN2_1("Executing rollback script: %s", rollbackScript);

            /* Execute the rollback script */
            sysStatus = DBENGINE_API_Exec(pContext->mfs_db, rollbackScript,
                0, 0, &pErrMsg);
            XDEBUG_IF_ERROR_2(sysStatus, "DBENGINE_API_Exec rollbackScript returned %#x, %s", sysStatus, pErrMsg ? pErrMsg : "");
            /* Free the error message */
            MFS_DBENGINE_API_Free(pErrMsg);

            if (!SYSTEM_STATUS_IS_OK(sysStatus) && (transStatus == MFS_STATUS_OK))
            {
                XDEBUG_ERR1_0("Rolling back the transaction of schema rollback");
                MFSDBWRAP_RollbackTransaction(dbConId, pContext, true);
            }

            if(SYSTEM_STATUS_IS_OK(sysStatus) && SYSTEM_STATUS_IS_OK(transStatus))
            {
                mfsStatus = MFSDBWRAP_EndTransaction(dbConId, pContext, true);
                if (mfsStatus != MFS_STATUS_OK)
                {
                    XDEBUG_ERR2_0("MFSDBWRAP_EndTransaction for schema downgrade failed");
                }
            }

            /* At the end of rollback reset rollback script in DB to NULL */
            if (SYSTEM_STATUS_IS_OK(sysStatus) && (mfsStatus == MFS_STATUS_OK))
            {
                sysStatus = DBENGINE_API_Exec(pContext->mfs_db,
                    "UPDATE MFS_VERSION SET versionRollbackScript = NULL",
                    0, 0, &pErrMsg);
                XDEBUG_IF_ERROR_2(sysStatus, "Reset of rollbackScript returned %#x, %s",
                    sysStatus, pErrMsg ? pErrMsg : "");
                /* Free the error message */
                MFS_DBENGINE_API_Free(pErrMsg);

                sysStatus = MSM_MFS_STATUS_OK;  /* Set status to OK anyway */
            }
        }
    }


    /* Free memory allocated by dbengine if needed */
    MFS_DBENGINE_API_Free(rollbackScript);

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

    return(mfsStatus);
}

/*---------------------------------------------------------------------------*\
  mfs_storage_wrapper.h functions
\*---------------------------------------------------------------------------*/

/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_Init(void)
{

    SYSTEM_STATUS       sysStatus = DBENGINE_API_STATUS_OK;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    int                 i, j;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_Init");
    XDEBUG_TRACE1_0("start");

        /* initialize the db_contexts_array. */
    for(i = 0; i < MFS_MAX_DISK_ACTIVATED; i++)
    {
        db_contexts_array[i].bInUse = XFALSE;
        db_contexts_array[i].mfs_db = NULL;
        db_contexts_array[i].inTransaction = 0;
        db_contexts_array[i].inExternalTransaction = false;

        for (j = 0; j < (int)MFS_LAST_STATEMENT; j++)
        {
            db_contexts_array[i].mfs_prepared[j] = NULL;
        }
    }

    /* Initialize the DBENGINE */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        /*sysStatus = DBENGINE_API_Init();
        if(sysStatus != DBENGINE_API_STATUS_OK)
        {
            XDEBUG_ERR1_1(" failed to initialize DBENGINE: status=%x !", sysStatus);
        }*/
    }


    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus, mfsStatus);

    return(mfsStatus) ;
}

/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_InitDbContext(int                                majorVersion,
                                             int                                minorVersion,
                                             MFS_STORAGE_ENTITY_ID              vfileBase,
                                             MFS_STORAGE_ENTITY_ID              shrecBase,
                                             SYSTEMCOMMON_DEVICE_HANDLE         deviceHandle,
                                             MFS_STORAGE_DB_CONTEXT_ID         *pDbConId)
{

    SYSTEM_STATUS       sysStatus = DBENGINE_API_STATUS_OK;
    SYSTEM_STATUS       resetSysStatus;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    char                *pErrMsg2 = NULL;
    int                 oldVerMajor, oldVerMinor;
    int                 bIsExists = 0;
    char                aStmt2[500];
    DBENGINE_API_Stmt  *pStmt = NULL;
    MFS_DB_CONTEXT     *pContext = NULL;
    int                 i, j;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_InitDbContext");

    XDEBUG_TRACE1_4("start: version=%d,%d, vfileBase=%d, shrecBase=%d",
        majorVersion, minorVersion, vfileBase, shrecBase);

    /* The DB stores INTEGER as signed, so there is a problem with
    the counter for the shrecIds and vfileIds if they have the msb
    set.  Current workaround is not to allow the base to have the
    msb set. */
    if (vfileBase >= 0x80000000)
    {
        XDEBUG_ERR2_1("vfileBase=%#x is too big", vfileBase);
        mfsStatus = MFS_STATUS_ERROR;
    }

    if (mfsStatus == MFS_STATUS_OK)
    {
        if (shrecBase >= 0x80000000)
        {
            XDEBUG_ERR2_1("shrecBase %#x is too big", shrecBase);
            mfsStatus = MFS_STATUS_ERROR;
        }
    }

    /* init the first context in the array */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        mfsStatus = MFSDBWRAP_InitDbContext (deviceHandle, &pContext, pDbConId);
    }

    /* Check if the DB exists */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(*pDbConId, MFS_EXISTS) ;
        CHECK_IF_NULL(pStmt,"pStmt MFS_EXISTS", mfsStatus);
    }

    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        /* Execute the SQL statement */
        sysStatus = DBENGINE_API_Step(pStmt);
        CHECK_FOR_NOT_ROW_SYSTEM_STATUS(*pDbConId, sysStatus, "MFS_EXISTS");
        if (sysStatus == DBENGINE_API_STATUS_ROW)
        {
            /* check that it returned the value 1 */
            MFS_DBENGINE_API_ColumnInt(pStmt,0, (int32_t *)&bIsExists, *pDbConId, "DBENGINE_API_ColumnInt MFS_EXISTS");
            if (bIsExists !=1)
            {
                bIsExists = 0;
            }
            /* init this to OK so that it will pass below in the for loop */
            /* RONNI - TBD - make this nicer!!!*/
            sysStatus = DBENGINE_API_STATUS_OK;
        }
        else
        {
            if (sysStatus != DBENGINE_API_STATUS_DONE)
            {
                /* Got an unexpected return value from checking if */
                /* the DB exists */
                XDEBUG_TRACE1_1("DBENGINE_API_Step of MFS_EXISTS returned %#x,",sysStatus);
                mfsStatus = MFS_STATUS_ERROR;
            }
            else
            {
                /* DB does not exist */
                bIsExists = 0;
                /* init this to OK so that it will pass below in the for loop*/
                /* RONNI - TBD - make this nicer!!!*/
                sysStatus = DBENGINE_API_STATUS_OK;
            }
        }
    }

    /* Reset the statement so the END_TRANSACTION later will work */
    if (pStmt != NULL)
    {
        resetSysStatus = MFSDBWRAP_ResetFinalize(*pDbConId, MFS_EXISTS);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(*pDbConId, resetSysStatus, "MFSDBWRAP_ResetFinalize MFS_EXISTS");
    }

    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (!bIsExists))
    {
        /* BEGIN TRANSACTION */
        mfsStatus = MFSDBWRAP_BeginTransaction(*pDbConId, pContext, true);

        if (MFS_STATUS_OK == mfsStatus)
        {
            /* The db did not exist, so create it now.  Create the tables one by one */
            for(i=0;mfsDatabaseSchemaInit[i] && SYSTEM_STATUS_IS_OK(sysStatus);i++)
            {
                /* Execute the SQL statement to create the table */
                sysStatus = DBENGINE_API_Exec( pContext->mfs_db,
                    (const char *)mfsDatabaseSchemaInit[i],
                    0, 0, &pErrMsg2);

                XDEBUG_IF_ERROR_3(sysStatus, "DBENGINE_API_Exec mfsDatabaseSchemaInit[%d] returned %#x, %s",
                        i,sysStatus, pErrMsg2 ? pErrMsg2 : "");

                /* Free the error message */
                MFS_DBENGINE_API_Free(pErrMsg2);

            }/* for */


            /* Initialize shrec counter */
            if(SYSTEM_STATUS_IS_OK(sysStatus))
            {
                /* put the base into the SQL statement */
                (void) sprintf(aStmt2, mfsStatements[MFS_SET_SHREC_COUNTER], shrecBase-1U, shrecBase-1U);
                /* Execute the SQL statement */
                sysStatus = DBENGINE_API_Exec(pContext->mfs_db, aStmt2,0,0,&pErrMsg2) ;

                XDEBUG_IF_ERROR_2(sysStatus, "DBENGINE_API_Exec MFS_SET_SHREC_COUNTER ""returned %#x, %s",
                    sysStatus, pErrMsg2);

                MFS_DBENGINE_API_Free(pErrMsg2);
            }

            /* Initialize vfile counter */
            if(SYSTEM_STATUS_IS_OK(sysStatus))
            {
                /* put the base into the SQL statement */
                (void) sprintf(aStmt2, mfsStatements[MFS_SET_VFILE_COUNTER], vfileBase-1U, vfileBase-1U );
                /* Execute the SQL statement */
                sysStatus = DBENGINE_API_Exec(pContext->mfs_db, aStmt2,0,0,&pErrMsg2);
                XDEBUG_IF_ERROR_2(sysStatus, "DBENGINE_API_Exec MFS_SET_VFILE_COUNTER returned %#x, %s",
                    sysStatus, pErrMsg2);

                MFS_DBENGINE_API_Free(pErrMsg2);
            }

            /* Set the version */
            if (SYSTEM_STATUS_IS_OK(sysStatus))
            {
                mfsStatus = MFS_STORAGE_WRAPPER_SetVersion(*pDbConId, majorVersion, minorVersion);
            }
            if (SYSTEM_STATUS_IS_OK(sysStatus) && (MFS_STATUS_OK == mfsStatus))
            {
                /* commit the changes */
                mfsStatus = MFSDBWRAP_EndTransaction(*pDbConId, pContext, true);
            }
            else
            {
                /* it may have failed in the middle of the transaction so rollback the transaction */
                MFSDBWRAP_RollbackTransaction(*pDbConId, pContext, true);
            }
        }

    }/*if (!bIsExists)*/


    /* At this point, the DB exists, whether it existed before or was just created. */


    /* Check the need for rollback/upgrade */
    if (bIsExists)
    {
        if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
        {
            /* Get old version */
            mfsStatus = MFS_STORAGE_WRAPPER_GetVersion(*pDbConId, &oldVerMajor, &oldVerMinor);
        }

        if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
        {
            if (oldVerMajor != majorVersion)     /* compare major versions */
            {
                XDEBUG_ERR1_2("Major version mismatch. Old=%d, New=%d", oldVerMajor, majorVersion);
                mfsStatus = MFS_STATUS_ERROR;
            }
        }

        if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
        {
            if (minorVersion > oldVerMinor)     /* compare minor versions */
            {
                /* BEGIN TRANSACTION */
                mfsStatus = MFSDBWRAP_BeginTransaction(*pDbConId, pContext, true);

                if (MFS_STATUS_OK == mfsStatus)
                {
                    /* We need to upgrade */
                    for (i=0; f_mfsDbUpgradeSchemaVersion[i].minor_version != 0; i++)
                    {
                        if (f_mfsDbUpgradeSchemaVersion[i].minor_version  >=  oldVerMinor)
                        {
                            for (j=0; (NULL != f_mfsDbUpgradeSchemaVersion[i].sqlStmtArray[j]) && SYSTEM_STATUS_IS_OK(sysStatus); j++)
                            {
                                XDEBUG_WARN2_3("[%d,%d] Schema upgrade. Statement: %s", i, j, f_mfsDbUpgradeSchemaVersion[i].sqlStmtArray[j]);
                                /* Execute the SQL statement to create the table */
                                sysStatus = DBENGINE_API_Exec( pContext->mfs_db,
                                    f_mfsDbUpgradeSchemaVersion[i].sqlStmtArray[j],
                                    0, 0, &pErrMsg2);

                                XDEBUG_IF_ERROR_3(sysStatus, "DBENGINE_API_Exec mfsDatabaseSchemaUpgrade[%d] returned %#x, %s",
                                    j, sysStatus, pErrMsg2 ? pErrMsg2 : "");

                                /* Free the error message */
                                MFS_DBENGINE_API_Free(pErrMsg2);

                            }/* for */
                        }
                    }/* for */

                    if (SYSTEM_STATUS_IS_OK(sysStatus))
                    {
                        mfsStatus = MFS_STORAGE_WRAPPER_SetVersion(*pDbConId, majorVersion, minorVersion);
                    }

                    if (SYSTEM_STATUS_IS_OK(sysStatus) && (MFS_STATUS_OK == mfsStatus))
                    {
                        /* commit the changes */
                        mfsStatus = MFSDBWRAP_EndTransaction(*pDbConId, pContext, true);
                    }
                    else
                    {
                        /* it may have failed in the middle of the transaction so rollback the transaction */
                        MFSDBWRAP_RollbackTransaction(*pDbConId, pContext, true);
                    }
                }
            }

            if (minorVersion < oldVerMinor)
            {
                /* We need to rollback */
                mfsStatus = MFSDBWRAP_RollbackSchema(*pDbConId);
            }
        }
    }

    /* Prepare SQL statements that can be prepared in advance (any schema upgrade must be done first) */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        mfsStatus = MFSDBWRAP_PrepareStatements(*pDbConId);
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus, mfsStatus);

    return(mfsStatus);
}

/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_ReleaseDbContext (MFS_STORAGE_DB_CONTEXT_ID          dbConId)
{
    return(MFSDBWRAP_ReleaseDbContext (dbConId));
}

/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_Term(void)
{
    MFS_STATUS                          mfsStatus = MFS_STATUS_OK;
    MFS_STORAGE_DB_CONTEXT_ID           dbConId;
    int                                 j;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_Term");

    XDEBUG_TRACE1_0("start:");

    for (j=0; j<MFS_MAX_DISK_ACTIVATED; j++)
    {
        dbConId = j;
        mfsStatus = MFSDBWRAP_ReleaseDbContext (dbConId);
    }

    return(mfsStatus) ;
}


/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_SetVersion (MFS_STORAGE_DB_CONTEXT_ID         dbConId,
                                           int majorVersion,
                                           int minorVersion)
{
    SYSTEM_STATUS   sysStatus = DBENGINE_API_STATUS_OK;
    MFS_STATUS      mfsStatus = MFS_STATUS_OK;
    char            aStmtBuf[100] ;
    char            *pErrMsg = NULL;
    MFS_DB_CONTEXT  *pContext = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_SetVersion");

    XDEBUG_TRACE1_3("start: dbConId=%d, version=%d,%d", dbConId, majorVersion, minorVersion);

    mfsStatus = MFSDBWRAP_GetDbContext(dbConId, &pContext);

    /* put the version into the SQL statement */
    (void) sprintf(aStmtBuf,mfsStatements[MFS_SET_VERSION], majorVersion, minorVersion) ;

    /* Execute the SQL statement */
    sysStatus = DBENGINE_API_Exec(pContext->mfs_db,aStmtBuf,0,0,&pErrMsg);

    CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId, sysStatus, "DBENGINE_API_Exec MFS_SET_VERSION");

    MFS_DBENGINE_API_Free(pErrMsg);

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

    return(mfsStatus) ;
}



/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_GetVersion(MFS_STORAGE_DB_CONTEXT_ID         dbConId,
                                          int *majorVer,
                                          int *minorVer)
{
    SYSTEM_STATUS       sysStatus = DBENGINE_API_STATUS_OK, resetSysStatus;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    DBENGINE_API_Stmt   *pStmt = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_GetVersion");

    XDEBUG_TRACE1_0("start");

    CHECK_IF_NULL(majorVer, "majorVer", mfsStatus);
    CHECK_IF_NULL(minorVer, "minorVer", mfsStatus);

    if (mfsStatus == MFS_STATUS_OK)
    {
        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_GET_VERSION) ;
        CHECK_IF_NULL(pStmt,"pStmt MFS_GET_VERSION",mfsStatus);
    }

    if (mfsStatus == MFS_STATUS_OK)
    {
        /* Execute the SQL statement */
        sysStatus = DBENGINE_API_Step(pStmt);
        CHECK_FOR_NOT_ROW_SYSTEM_STATUS(dbConId, sysStatus, "MFS_GET_VERSION");
    }

    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        /* Get the result from the SQL statement */
        MFS_DBENGINE_API_ColumnInt(pStmt,0, (int32_t *)majorVer, dbConId, "DBENGINE_API_ColumnInt major");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        /* Get the result from the SQL statement */
        MFS_DBENGINE_API_ColumnInt(pStmt,1, (int32_t *)minorVer, dbConId, "DBENGINE_API_ColumnInt minor");
    }

    /* Reset the statement so the END_TRANSACTION later will work */
    if (pStmt != NULL)
    {
        resetSysStatus = MFSDBWRAP_ResetFinalize(dbConId, MFS_GET_VERSION);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId, resetSysStatus, "MFSDBWRAP_ResetFinalize MFS_GET_VERSION");
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

    return(mfsStatus);
}


/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_CreateShrecEntity(MFS_STORAGE_DB_CONTEXT_ID              dbConId,
                                                 const MFS_STORAGE_SHREC_DATA          *pShrecData)
{
    SYSTEM_STATUS           sysStatus = DBENGINE_API_STATUS_OK;
    MFS_STATUS              mfsStatus = MFS_STATUS_OK;
    DBENGINE_API_Stmt      *pStmt = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_CreateShrecEntity");

    XDEBUG_TRACE1_0("start");

    CHECK_IF_NULL(pShrecData, "pShrecData", mfsStatus);
    if (mfsStatus == MFS_STATUS_OK)
    {
        CHECK_IF_NULL(pShrecData->pfilePath, "pShrecData->pfilePath", mfsStatus);
    }
    if (mfsStatus == MFS_STATUS_OK)
    {
        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_CREATE_SHREC_ENTITY) ;
        CHECK_IF_NULL(pStmt,"pStmt MFS_CREATE_SHREC_ENTITY",mfsStatus);
    }

    /* Bind parameters to SQL query*/
    if (mfsStatus == MFS_STATUS_OK)
    {
        MFS_DBENGINE_API_BindInt(pStmt,1, (int )pShrecData->shrecId, dbConId, "DBENGINE_API_BindInt shrecId");
    }

    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        mfsStatus = MFSDBWRAP_BindShrecData(dbConId, pShrecData,pStmt,2);
    }

    /* Execute the SQL statement */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        sysStatus = DBENGINE_API_Step(pStmt);
        CHECK_FOR_NOT_DONE_SYSTEM_STATUS(dbConId, sysStatus, "MFS_CREATE_SHREC_ENTITY");
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

    XDEBUG_TRACE1_2("exit mfsStatus=%d shrecId=%#x",mfsStatus, pShrecData->shrecId);
    return(mfsStatus) ;
}


/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_CreateVfileEntity(MFS_STORAGE_DB_CONTEXT_ID              dbConId,
                                                 const MFS_STORAGE_VFILE_DATA          *pVfileData)
{
    SYSTEM_STATUS       sysStatus = DBENGINE_API_STATUS_OK;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    DBENGINE_API_Stmt   *pStmt = NULL;
    int                 currentColumn;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_CreateVfileEntity");

    XDEBUG_TRACE1_0("start");

    CHECK_IF_NULL(pVfileData, "pVfileData", mfsStatus);

    if (mfsStatus == MFS_STATUS_OK)
    {
        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_CREATE_VFILE_ENTITY) ;
        CHECK_IF_NULL(pStmt,"pStmt MFS_CREATE_VFILE_ENTITY",mfsStatus);
    }

    /* Bind parameters to SQL query*/
    if (mfsStatus == MFS_STATUS_OK)
    {
        currentColumn = 1;
        MFS_DBENGINE_API_BindInt(pStmt,currentColumn, (int )pVfileData->vfileId, dbConId, "DBENGINE_API_BindInt shrecId");
    }

    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        mfsStatus = MFSDBWRAP_BindVfileData(dbConId, pVfileData,pStmt,2);
    }

    /* Execute the SQL statement */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        sysStatus = DBENGINE_API_Step(pStmt);
        CHECK_FOR_NOT_DONE_SYSTEM_STATUS(dbConId, sysStatus, "MFS_CREATE_VFILE_ENTITY");
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

    XDEBUG_TRACE1_2("exit mfsStatus=%d vfileId=%#x",mfsStatus, pVfileData->vfileId);
    return(mfsStatus) ;
}

/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_SetShrecData(MFS_STORAGE_DB_CONTEXT_ID               dbConId,
                                            const MFS_STORAGE_SHREC_DATA          *pShrecData)
{
    SYSTEM_STATUS       sysStatus;
    SYSTEM_STATUS       resetSysStatus;
    MFS_STATUS          mfsStatus;
    DBENGINE_API_Stmt   *pStmt = NULL;
    int32_t             numChanges = 0;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_SetShrecData");

    sysStatus   = DBENGINE_API_STATUS_OK;
    mfsStatus   = MFS_STATUS_OK;

    pStmt       = NULL;

    XDEBUG_TRACE1_1("start shrecId=%#x", pShrecData->shrecId);

    CHECK_IF_NULL(pShrecData, "pShrecData", mfsStatus);
    if (mfsStatus == MFS_STATUS_OK)
    {
        CHECK_IF_NULL(pShrecData->pfilePath, "pShrecData->pfilePath", mfsStatus);
    }

    if (mfsStatus == MFS_STATUS_OK)
    {
        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_SET_SHREC_DATA) ;
        CHECK_IF_NULL(pStmt,"pStmt MFS_SET_SHREC_DATA",mfsStatus);
    }

    /* Bind parameters to SQL query*/
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        mfsStatus = MFSDBWRAP_BindShrecData(dbConId, pShrecData,pStmt,1);
    }

    if (mfsStatus == MFS_STATUS_OK)
    {
        MFS_DBENGINE_API_BindInt(pStmt,NUM_OF_SHREC_COLUMNS,(int )(pShrecData->shrecId), dbConId, "DBENGINE_API_BindInt shrecId");
    }

    /* Execute the SQL statement */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        sysStatus = DBENGINE_API_Step(pStmt);
        CHECK_FOR_NOT_DONE_SYSTEM_STATUS(dbConId, sysStatus, "MFS_SET_SHREC_DATA");
    }

    /* check if any changes were made to the db based on the INSERT
    statement in order to know if the row was found or not */
    if ((sysStatus == DBENGINE_API_STATUS_DONE) && (mfsStatus == MFS_STATUS_OK))
    {
        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_SELECT_CHANGES) ;
        CHECK_IF_NULL(pStmt,"pStmt MFS_SELECT_CHANGES",mfsStatus);
    }
    if ((sysStatus == DBENGINE_API_STATUS_DONE) && (mfsStatus == MFS_STATUS_OK))
    {
        sysStatus = DBENGINE_API_Step(pStmt);
        CHECK_FOR_NOT_ROW_SYSTEM_STATUS(dbConId, sysStatus, "MFS_SELECT_CHANGES");
    }

    if ((sysStatus == DBENGINE_API_STATUS_ROW) && (mfsStatus == MFS_STATUS_OK))
    {
        /* Get the result */
        /* The result is the number of changes made in the DB
        by the last call.  We want to see that it is not 0,
        since if it is 0 that means that it didn't find the
        row and that the shrec doesn't exist in the DB */
        MFS_DBENGINE_API_ColumnInt(pStmt,0, &numChanges, dbConId, "DBENGINE_API_ColumnInt numChanges");
    }

    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        if (numChanges == 0)
        {
            mfsStatus = MFS_STATUS_ENTITY_NOT_FOUND;
        }
    }

    /* Reset the statement so the END_TRANSACTION later will work */
    if (pStmt != NULL)
    {
        resetSysStatus = MFSDBWRAP_ResetFinalize(dbConId, MFS_SELECT_CHANGES);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId, resetSysStatus, "MFSDBWRAP_ResetFinalize MFS_SELECT_CHANGES");
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

    XDEBUG_TRACE1_2("exit mfsStatus=%d shrecId=%#x", mfsStatus, pShrecData->shrecId);
    return(mfsStatus) ;
}

/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_SetVFileData(MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                            const MFS_STORAGE_VFILE_DATA        *pVFileData)
{
    SYSTEM_STATUS       sysStatus;
    SYSTEM_STATUS       resetSysStatus;
    MFS_STATUS          mfsStatus;
    DBENGINE_API_Stmt   *pStmt = NULL;
    int32_t             numChanges = 0;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_SetVFileData");

    sysStatus   = DBENGINE_API_STATUS_OK;
    mfsStatus   = MFS_STATUS_OK;

    pStmt       = NULL;

    XDEBUG_TRACE1_1("start VfileId=%#x", pVFileData->vfileId);

    CHECK_IF_NULL(pVFileData, "pVFileData", mfsStatus);

    if (mfsStatus == MFS_STATUS_OK)
    {
        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_SET_VFILE_DATA) ;
        CHECK_IF_NULL(pStmt,"pStmt MFS_SET_VFILE_DATA",mfsStatus);
    }

    /* Bind parameters to SQL query*/
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        mfsStatus = MFSDBWRAP_BindVfileData(dbConId, pVFileData,pStmt,1);
    }

    if (mfsStatus == MFS_STATUS_OK)
    {
        MFS_DBENGINE_API_BindInt(pStmt,NUM_OF_VFILE_COLUMNS,(int )pVFileData->vfileId, dbConId, "DBENGINE_API_BindInt vfileId");
    }
    /* Execute the SQL statement */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        sysStatus = DBENGINE_API_Step(pStmt);
        CHECK_FOR_NOT_DONE_SYSTEM_STATUS(dbConId, sysStatus, "MFS_SET_VFILE_DATA");
    }

    /* check if any changes were made to the db based on the INSERT
    statement in order to know if the row was found or not */
    if ((sysStatus == DBENGINE_API_STATUS_DONE) && (mfsStatus == MFS_STATUS_OK))
    {
        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_SELECT_CHANGES) ;
        CHECK_IF_NULL(pStmt,"pStmt MFS_SELECT_CHANGES",mfsStatus);
    }
    if ((sysStatus == DBENGINE_API_STATUS_DONE) && (mfsStatus == MFS_STATUS_OK))
    {
        sysStatus = DBENGINE_API_Step(pStmt);
        CHECK_FOR_NOT_ROW_SYSTEM_STATUS(dbConId, sysStatus, "MFS_SELECT_CHANGES");
    }

    if ((sysStatus == DBENGINE_API_STATUS_ROW) && (mfsStatus == MFS_STATUS_OK))
    {
        /* Get the result */
        /* The result is the number of changes made in the DB
        by the last call.  We want to see that it is not 0,
        since if it is 0 that means that it didn't find the
        row and that the shrec doesn't exist in the DB */
        MFS_DBENGINE_API_ColumnInt(pStmt,0, &numChanges, dbConId, "DBENGINE_API_ColumnInt numChanges");
    }

    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        if (numChanges == 0)
        {
            mfsStatus = MFS_STATUS_ENTITY_NOT_FOUND;
        }

    }

    /* Reset the statement so the END_TRANSACTION later will work */
    if (pStmt != NULL)
    {
        resetSysStatus = MFSDBWRAP_ResetFinalize(dbConId, MFS_SELECT_CHANGES);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId, resetSysStatus,
            "MFSDBWRAP_ResetFinalize MFS_SELECT_CHANGES");
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

    XDEBUG_TRACE1_2("exit mfsStatus=%d VfileId=%#x", mfsStatus, pVFileData->vfileId);
    return(mfsStatus) ;
}


/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_GetShrecData(MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                            MFS_STORAGE_ENTITY_ID               shrecId,
                                            MFS_STORAGE_SHREC_DATA             *pShrecData)
{
    SYSTEM_STATUS       sysStatus = DBENGINE_API_STATUS_OK;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    SYSTEM_STATUS       resetSysStatus;
    DBENGINE_API_Stmt   *pStmt = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_GetShrecData");

    XDEBUG_TRACE2_1("start: shrecId=%#x",shrecId);

    wrapperRequestShrecDataCount++;
    XDEBUG_TRACE1_2("wrapperRequestShrecDataCount = %d, total = %d ",
        wrapperRequestShrecDataCount,
        wrapperRequestShrecDataCount+wrapperRequestVfileDataCount);

    CHECK_IF_NULL(pShrecData, "pShrecData", mfsStatus);

    if (mfsStatus == MFS_STATUS_OK)
    {
        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_GET_SHREC_DATA) ;
        CHECK_IF_NULL(pStmt,"pStmt MFS_GET_SHREC_DATA",mfsStatus);
    }

    /* Bind parameters to SQL query*/
    if (mfsStatus == MFS_STATUS_OK)
    {
        MFS_DBENGINE_API_BindInt(pStmt,1,shrecId, dbConId, "DBENGINE_API_BindInt shrecId");
    }

    /* Execute the SQL statement */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        sysStatus = DBENGINE_API_Step(pStmt);
        CHECK_FOR_NOT_ROW_SYSTEM_STATUS(dbConId, sysStatus, "MFS_GET_SHREC_DATA");
    }

    /* Get result of SQL query */
    if ((sysStatus == DBENGINE_API_STATUS_ROW) && (mfsStatus == MFS_STATUS_OK))
    {
        mfsStatus = MFSDBWRAP_GetShrecDataFromSqlResult(dbConId, pShrecData,pStmt);
    }
    else
    {
        if (sysStatus == DBENGINE_API_STATUS_DONE)
        {
            /* this means it didn't find the vfile*/
            mfsStatus = MFS_STATUS_ENTITY_NOT_FOUND;
        }
        else
        {
            mfsStatus = MFS_STATUS_ERROR;
        }
    }

    /* Reset the statement so the END_TRANSACTION later will work */
    if (pStmt != NULL)
    {
        resetSysStatus = MFSDBWRAP_ResetFinalize(dbConId, MFS_GET_SHREC_DATA);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId, resetSysStatus,
            "MFSDBWRAP_ResetFinalize MFS_GET_SHREC_DATA");
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus, mfsStatus);

    XDEBUG_TRACE2_2("exit: mfsStatus=%d shrecId=%#x", mfsStatus, shrecId);
    return(mfsStatus) ;
}


/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_GetVFileData(MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                            MFS_STORAGE_ENTITY_ID               vfileId,
                                            MFS_STORAGE_VFILE_DATA             *pVFileData)
{
    SYSTEM_STATUS       sysStatus = DBENGINE_API_STATUS_OK;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    SYSTEM_STATUS       resetSysStatus;
    DBENGINE_API_Stmt   *pStmt = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_GetVFileData");

    CHECK_IF_NULL(pVFileData, "pVFileData", mfsStatus);

    wrapperRequestVfileDataCount++;
    XDEBUG_TRACE1_2("wrapperRequestVfileDataCount = %d, total = %d ",
        wrapperRequestVfileDataCount,
        wrapperRequestShrecDataCount+wrapperRequestVfileDataCount);

    if (mfsStatus == MFS_STATUS_OK)
    {
        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_GET_VFILE_DATA) ;
        CHECK_IF_NULL(pStmt,"pStmt MFS_GET_VFILE_DATA",mfsStatus);
    }

    /* Bind parameters to SQL query*/
    if (mfsStatus == MFS_STATUS_OK)
    {
        MFS_DBENGINE_API_BindInt(pStmt,1,vfileId, dbConId, "DBENGINE_API_BindInt vfileId");
    }

    /* Execute the SQL statement */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        sysStatus = DBENGINE_API_Step(pStmt);
        CHECK_FOR_NOT_ROW_SYSTEM_STATUS(dbConId, sysStatus, "MFS_GET_VFILE_DATA");
    }

    /* Get result of SQL query */
    if ((sysStatus == DBENGINE_API_STATUS_ROW) && (mfsStatus == MFS_STATUS_OK))
    {
        mfsStatus = MFSDBWRAP_GetVfileDataFromSqlResult(dbConId, pVFileData,pStmt);
    }
    else
    {
        if (sysStatus == DBENGINE_API_STATUS_DONE)
        {
            /* this means it didn't find the vfile*/
            mfsStatus = MFS_STATUS_ENTITY_NOT_FOUND;
        }
        else
        {
            mfsStatus = MFS_STATUS_ERROR;
        }
    }

    /* Reset the statement so the END_TRANSACTION later will work */
    if (pStmt != NULL)
    {
        resetSysStatus = MFSDBWRAP_ResetFinalize(dbConId, MFS_GET_VFILE_DATA);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId, resetSysStatus,
            "MFSDBWRAP_ResetFinalize MFS_GET_VFILE_DATA");
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus, mfsStatus);

    XDEBUG_TRACE1_2("exit: mfsStatus=%d vfileId=%#x", mfsStatus, vfileId);
    return(mfsStatus) ;
}


/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_SetShrecProperties(MFS_STORAGE_DB_CONTEXT_ID             dbConId,
                                                  MFS_STORAGE_ENTITY_ID                 shrecId,
                                                  const MFS_STORAGE_PROP_DATA          *pPropArray,
                                                  int                                   arrLen)
{
    SYSTEM_STATUS       sysStatus = DBENGINE_API_STATUS_OK;
    SYSTEM_STATUS       resetSysStatus;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    DBENGINE_API_Stmt   *pStmt = NULL;
    int                 i;
    XLONG               high;
    XULONG              low;
    int32_t             numChanges = 0;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_SetShrecProperties");

    XDEBUG_TRACE2_2("start: shrecId=%#x, arrLen=%d",shrecId, arrLen);

    CHECK_IF_NULL(pPropArray, "pPropArray", mfsStatus);

    /* Get the previously prepared SQL statement */
    if (mfsStatus == MFS_STATUS_OK)
    {
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_SET_SHREC_PROPERTIES) ;
        CHECK_IF_NULL(pStmt,"pStmt MFS_SET_SHREC_PROPERTIES",mfsStatus);
    }

    /* Bind NULL to all variables so the variables that we don't  */
    /* want to change will stay the same */
    for (i=1; i< NUM_OF_SHREC_COLUMNS; i++)
    {
        sysStatus = DBENGINE_API_BindNull(pStmt, i);
        if (!SYSTEM_STATUS_IS_OK(sysStatus))
        {
            XDEBUG_ERR2_2(
                "DBENGINE_API_BindNull of MFS_SET_SHREC_PROPERTIES %d"
                "returned %#x",
                i,
                sysStatus
                );
        }
    }

    /* Bind parameters to SQL query*/
    if (mfsStatus == MFS_STATUS_OK)
    {
        MFS_DBENGINE_API_BindInt(pStmt,NUM_OF_SHREC_COLUMNS,(int )shrecId, dbConId, "DBENGINE_API_BindInt shrecId");
    }

    /* Go thru properties array and bind parameters to SQL query*/
    for (i=0; i<arrLen; i++)
    {
        if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
        {
            switch(pPropArray[i].propId)
            {
            case MFS_STORAGE_PROP_SHREC_ID:
                XDEBUG_ERR2_0("Cannot set shrecId");
                mfsStatus = MFS_STATUS_ERROR;
                break;
            case MFS_STORAGE_PROP_SHREC_MDI_END_TIME:
                XI64GetLong(&(pPropArray[i].propValue.xi64Val), &high, &low);

                MFS_DBENGINE_API_BindInt(pStmt,1, (int )high, dbConId, "DBENGINE_API_BindInt shrecMdiEndTimeHigh");
                if (    (SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
                {
                    MFS_DBENGINE_API_BindInt(pStmt,2, (int )low, dbConId, "DBENGINE_API_BindInt shrecMdiEndTimeLow");
                }
                break;
            case MFS_STORAGE_PROP_SHREC_MDI_END_BYTES:
                XI64GetLong(&(pPropArray[i].propValue.xi64Val), &high, &low);

                MFS_DBENGINE_API_BindInt(pStmt,3, (int )high, dbConId, "DBENGINE_API_BindInt shrecMdiEndBytesHigh");
                if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
                {
                    MFS_DBENGINE_API_BindInt(pStmt,4, (int )low, dbConId, "DBENGINE_API_BindInt shrecMdiEndBytesLow");
                }
                break;
            case MFS_STORAGE_PROP_SHREC_PFILE_PATH:
                sysStatus = DBENGINE_API_BindText(
                    pStmt,
                    5,
                    (char *)pPropArray[i].propValue.bufVal.buff,
                    (int)strlen((char *)pPropArray[i].propValue.bufVal.buff)
                    );
                CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId, sysStatus, "DBENGINE_API_BindText pfilePath");
                break;
            case MFS_STORAGE_PROP_SHREC_STATUS:
                MFS_DBENGINE_API_BindInt(pStmt,6, (int )pPropArray[i].propValue.xulongVal, dbConId, "DBENGINE_API_BindInt shrecStatus");
                break;
            case MFS_STORAGE_PROP_SHREC_TYPE:
                MFS_DBENGINE_API_BindInt(pStmt,7, (int )pPropArray[i].propValue.xulongVal, dbConId, "DBENGINE_API_BindInt shrecType");
                break;
            case MFS_STORAGE_PROP_SHREC_IS_GC_NEEDED:
                MFS_DBENGINE_API_BindInt(pStmt,8, (int )pPropArray[i].propValue.xulongVal, dbConId, "DBENGINE_API_BindInt isGcNeeded");
                break;
            case MFS_STORAGE_PROP_SHREC_ACQ_STATUS:
                MFS_DBENGINE_API_BindInt(pStmt,9, (int )pPropArray[i].propValue.xulongVal, dbConId, "DBENGINE_API_BindInt acqStatus");
                break;
            default:
                XDEBUG_ERR2_2("Got unknown propId %d in pPropArray %d",pPropArray[i].propId,i);
                mfsStatus = MFS_STATUS_INVALID_PROPERTY;
                break;
            }/*switch*/
        }/*if */
    }/*for*/

    /* At this point, all properties in array are bound to sql statement */
    /* Execute the SQL statement */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        sysStatus = DBENGINE_API_Step(pStmt);
        CHECK_FOR_NOT_DONE_SYSTEM_STATUS(dbConId, sysStatus, "MFS_SET_SHREC_PROPERTIES");
    }

    /* check if any changes were made to the db based on the UPDATE
    statement in order to know if the row was found or not */
    if ((sysStatus == DBENGINE_API_STATUS_DONE) && (mfsStatus == MFS_STATUS_OK))
    {
        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_SELECT_CHANGES);
        CHECK_IF_NULL(pStmt,"pStmt MFS_SELECT_CHANGES",mfsStatus);
    }
    if ((sysStatus == DBENGINE_API_STATUS_DONE) && (mfsStatus == MFS_STATUS_OK))
    {
        sysStatus = DBENGINE_API_Step(pStmt);
        CHECK_FOR_NOT_ROW_SYSTEM_STATUS(dbConId, sysStatus, "MFS_SELECT_CHANGES");
    }

    if ((sysStatus == DBENGINE_API_STATUS_ROW) && (mfsStatus == MFS_STATUS_OK))
    {
        /* Get the result */
        /* The result is the number of changes made in the DB
        by the last call.  We want to see that it is not 0,
        since if it is 0 that means that it didn't find the
        row and that the shrec doesn't exist in the DB */
        MFS_DBENGINE_API_ColumnInt(pStmt,0, &numChanges, dbConId, "DBENGINE_API_ColumnInt numChanges");
    }

    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        if (numChanges == 0)
        {
            mfsStatus = MFS_STATUS_ENTITY_NOT_FOUND;
        }

    }

    /* Reset the statement so the END_TRANSACTION later will work */
    if (pStmt != NULL)
    {
        resetSysStatus = MFSDBWRAP_ResetFinalize(dbConId, MFS_SELECT_CHANGES);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId, resetSysStatus,
            "MFSDBWRAP_ResetFinalize MFS_SELECT_CHANGES");
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

    XDEBUG_TRACE2_2("exit: mfsStatus=%d, shrecId=%#x",mfsStatus, shrecId);
    return(mfsStatus) ;
}


/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_SetVfileProperties(MFS_STORAGE_DB_CONTEXT_ID             dbConId,
                                                  MFS_STORAGE_ENTITY_ID                 vfileId,
                                                  const MFS_STORAGE_PROP_DATA          *pPropArray,
                                                  int                                   arrLen)
{
    SYSTEM_STATUS       sysStatus = DBENGINE_API_STATUS_OK;
    SYSTEM_STATUS       resetSysStatus;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    DBENGINE_API_Stmt   *pStmt = NULL;
    int                 i;
    XLONG               high;
    XULONG              low;
    int32_t             numChanges = 0;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_SetVfileProperties");

    XDEBUG_TRACE1_2("start: vfileId=%#x, arrLen=%d",vfileId, arrLen);

    CHECK_IF_NULL(pPropArray, "pPropArray", mfsStatus);

    if (mfsStatus == MFS_STATUS_OK)
    {
        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_SET_VFILE_PROPERTIES) ;
        CHECK_IF_NULL(pStmt,"pStmt MFS_SET_VFILE_PROPERTIES",mfsStatus);
    }

    /* Bind NULL to all variables so the variables that we don't  */
    /* want to change will stay the same */
    for (i=1; i<NUM_OF_VFILE_COLUMNS; i++)
    {
        sysStatus = DBENGINE_API_BindNull(pStmt, i);
        if (!SYSTEM_STATUS_IS_OK(sysStatus))
        {
            XDEBUG_ERR2_2(
                "DBENGINE_API_BindNull of MFS_SET_SHREC_PROPERTIES %d"
                "returned %#x",
                i,
                sysStatus
                );
        }
    }

    /* Bind parameters to SQL query*/
    if (mfsStatus == MFS_STATUS_OK)
    {
        MFS_DBENGINE_API_BindInt(pStmt,NUM_OF_VFILE_COLUMNS,(int )vfileId, dbConId, "DBENGINE_API_BindInt vfileId");
    }

    /* Go thru properties array and bind parameters to SQL query*/
    for (i=0; i<arrLen; i++)
    {
        if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
        {
            switch(pPropArray[i].propId)
            {
            case MFS_STORAGE_PROP_VFILE_ID:
                XDEBUG_ERR2_0("Cannot set vfileId");
                mfsStatus = MFS_STATUS_ERROR;
                break;
            case MFS_STORAGE_PROP_VFILE_SHREC_ID:
                MFS_DBENGINE_API_BindInt(pStmt,1, (int )pPropArray[i].propValue.xulongVal, dbConId, "DBENGINE_API_BindInt vfileShrecId");
                break;
            case MFS_STORAGE_PROP_VFILE_MDI_START_TIME:
                XI64GetLong(&(pPropArray[i].propValue.xi64Val), &high, &low);

                MFS_DBENGINE_API_BindInt(pStmt, 2, (int )high, dbConId, "DBENGINE_API_BindInt vfileMdiStartTimeHigh");
                if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
                {
                    MFS_DBENGINE_API_BindInt(pStmt, 3, (int )low, dbConId, "DBENGINE_API_BindInt vfileMdiStartTimeLow");
                }
                break;
            case MFS_STORAGE_PROP_VFILE_MDI_END_TIME:
                XI64GetLong(&(pPropArray[i].propValue.xi64Val), &high, &low);

                MFS_DBENGINE_API_BindInt(pStmt, 4, (int )high, dbConId, "DBENGINE_API_BindInt vfileMdiEndTimeHigh");
                if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
                {
                    MFS_DBENGINE_API_BindInt(pStmt, 5, (int )low, dbConId, "DBENGINE_API_BindInt vfileMdiStartTimeLow");
                }
                break;
            case MFS_STORAGE_PROP_VFILE_MDI_START_BYTES:
                XI64GetLong(&(pPropArray[i].propValue.xi64Val), &high, &low);

                MFS_DBENGINE_API_BindInt(pStmt, 6, (int )high, dbConId, "DBENGINE_API_BindInt vfileMdiStartBytesHigh");
                if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
                {
                    MFS_DBENGINE_API_BindInt(pStmt, 7, (int )low, dbConId, "DBENGINE_API_BindInt vfileMdiStartBytesLow");
                }
                break;
            case MFS_STORAGE_PROP_VFILE_MDI_END_BYTES:
                XI64GetLong(&(pPropArray[i].propValue.xi64Val), &high, &low);

                MFS_DBENGINE_API_BindInt(pStmt, 8, (int )high, dbConId, "DBENGINE_API_BindInt vfileMdiEndBytesHigh");
                if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
                {
                    MFS_DBENGINE_API_BindInt(pStmt, 9, (int )low, dbConId, "DBENGINE_API_BindInt vfileMdiEndBytesLow");
                }
                break;
            case MFS_STORAGE_PROP_VFILE_IS_TEMP:
                MFS_DBENGINE_API_BindInt(pStmt,10, (int )pPropArray[i].propValue.xulongVal, dbConId,
                    "DBENGINE_API_BindInt isTemp");
                break;
            case MFS_STORAGE_PROP_VFILE_STATUS:
                MFS_DBENGINE_API_BindInt(pStmt,11, (int )pPropArray[i].propValue.xulongVal, dbConId,
                    "DBENGINE_API_BindInt vfileStatus");
                break;
            default:
                XDEBUG_ERR2_1("Unknown property=%d", pPropArray[i].propId);
                mfsStatus = MFS_STATUS_INVALID_PROPERTY;
                break;
            }/*switch*/
        }/*if */
    }/*for*/


    /* At this point, all properties in array are bound to sql statement */
    /* Execute the SQL statement */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        sysStatus = DBENGINE_API_Step(pStmt);
        CHECK_FOR_NOT_DONE_SYSTEM_STATUS(dbConId, sysStatus, "MFS_SET_VFILE_PROPERTIES");
    }

    /* check if any changes were made to the db based on the UPDATE
    statement in order to know if the row was found or not */
    if ((sysStatus == DBENGINE_API_STATUS_DONE) && (mfsStatus == MFS_STATUS_OK))
    {
        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_SELECT_CHANGES) ;
        CHECK_IF_NULL(pStmt,"pStmt MFS_SELECT_CHANGES",mfsStatus);
    }
    if ((sysStatus == DBENGINE_API_STATUS_DONE) && (mfsStatus == MFS_STATUS_OK))
    {
        sysStatus = DBENGINE_API_Step(pStmt);
        CHECK_FOR_NOT_ROW_SYSTEM_STATUS(dbConId, sysStatus, "MFS_SELECT_CHANGES");
    }

    if ((sysStatus == DBENGINE_API_STATUS_ROW) && (mfsStatus == MFS_STATUS_OK))
    {
        /* Get the result */
        /* The result is the number of changes made in the DB
        by the last call.  We want to see that it is not 0,
        since if it is 0 that means that it didn't find the
        row and that the shrec doesn't exist in the DB */
        MFS_DBENGINE_API_ColumnInt(pStmt,0, &numChanges, dbConId, "DBENGINE_API_ColumnInt numChanges");
    }

    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        if (numChanges == 0)
        {
            mfsStatus = MFS_STATUS_ENTITY_NOT_FOUND;
        }

    }

    /* Reset the statement so the END_TRANSACTION later will work */
    if (pStmt != NULL)
    {
        resetSysStatus = MFSDBWRAP_ResetFinalize(dbConId, MFS_SELECT_CHANGES);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId, resetSysStatus,
            "MFSDBWRAP_ResetFinalize MFS_SELECT_CHANGES");
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

    return(mfsStatus) ;
}

/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_GetNextShrecId (MFS_STORAGE_DB_CONTEXT_ID                dbConId,
                                               MFS_STORAGE_ENTITY_ID                    *pShrecId)
{
    SYSTEM_STATUS       sysStatus = DBENGINE_API_STATUS_OK;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    SYSTEM_STATUS       resetSysStatus;
    DBENGINE_API_Stmt   *pStmt = NULL;
    int                 newShrecId = 0;
    MFS_DB_CONTEXT      *pContext = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_GetNextShrecId");

    XDEBUG_TRACE1_0("start");

    CHECK_IF_NULL(pShrecId, "pShrecId", mfsStatus);

    if (mfsStatus == MFS_STATUS_OK)
    {
        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_GET_NEXT_SHREC_ID1) ;
        CHECK_IF_NULL(pStmt, "pStmt MFS_GET_NEXT_SHREC_ID1", mfsStatus);
    }

    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        mfsStatus = MFSDBWRAP_GetDbContext(dbConId, &pContext);
    }

    /* Execute the first SQL statement */
    if (mfsStatus == MFS_STATUS_OK)
    {
        sysStatus = DBENGINE_API_Step(pStmt);
        CHECK_FOR_NOT_DONE_SYSTEM_STATUS(dbConId, sysStatus, "MFS_GET_NEXT_SHREC_ID1");
    }

    if ((sysStatus == DBENGINE_API_STATUS_DONE) &&
        (mfsStatus == MFS_STATUS_OK))
    {
        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_GET_NEXT_SHREC_ID2) ;
        CHECK_IF_NULL(pStmt, "pStmt MFS_GET_NEXT_SHREC_ID2", mfsStatus);
    }

    /* Execute the second SQL statement */
    if ((sysStatus == DBENGINE_API_STATUS_DONE) && (mfsStatus == MFS_STATUS_OK))
    {
        sysStatus = DBENGINE_API_Step(pStmt);
        CHECK_FOR_NOT_DONE_SYSTEM_STATUS(dbConId, sysStatus, "MFS_GET_NEXT_SHREC_ID2");
    }
    if ((sysStatus == DBENGINE_API_STATUS_DONE) && (mfsStatus == MFS_STATUS_OK))
    {
        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_GET_NEXT_SHREC_ID3) ;
        CHECK_IF_NULL(pStmt, "pStmt MFS_GET_NEXT_SHREC_ID3", mfsStatus);
    }

    /* Execute the third and final SQL statement */
    if ((sysStatus == DBENGINE_API_STATUS_DONE) && (mfsStatus == MFS_STATUS_OK))
    {
        sysStatus = DBENGINE_API_Step(pStmt);
        CHECK_FOR_NOT_ROW_SYSTEM_STATUS(dbConId, sysStatus, "MFS_GET_NEXT_SHREC_ID3");
    }

    if ((sysStatus == DBENGINE_API_STATUS_ROW) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_ColumnInt(pStmt,0, (int32_t *)&newShrecId, dbConId, "DBENGINE_API_ColumnInt newShrecId");
    }

    /* Transaction can't end with SQL statements in progress */
    /* So reset the statement                                */
    if (pStmt != NULL)
    {
        resetSysStatus = MFSDBWRAP_ResetFinalize(dbConId, MFS_GET_NEXT_SHREC_ID3);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId, resetSysStatus,
            "MFSDBWRAP_ResetFinalize MFS_GET_NEXT_SHREC_ID3");
    }

    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        XDEBUG_TRACE1_1("next shrecId is %#x", newShrecId);
        *pShrecId = (MFS_STORAGE_ENTITY_ID)newShrecId;
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus, mfsStatus);

    XDEBUG_TRACE1_3("exit mfsStatus=%d, dbConId=%d, pShrecId=%#x",mfsStatus, dbConId, *pShrecId);

    return(mfsStatus);
}


/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_GetNextVfileId(MFS_STORAGE_DB_CONTEXT_ID             dbConId,
                                              MFS_STORAGE_ENTITY_ID *pVfileId)
{
    SYSTEM_STATUS       sysStatus = DBENGINE_API_STATUS_OK;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    SYSTEM_STATUS       resetSysStatus;
    DBENGINE_API_Stmt   *pStmt = NULL;
    int                 newVfileId = 0;
    MFS_DB_CONTEXT      *pContext = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_GetNextVfileId");

    XDEBUG_TRACE1_0("start");

    CHECK_IF_NULL(pVfileId, "pVfileId", mfsStatus);

    if (mfsStatus == MFS_STATUS_OK)
    {
        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_GET_NEXT_VFILE_ID1) ;
        CHECK_IF_NULL(pStmt, "pStmt MFS_GET_NEXT_VFILE_ID1", mfsStatus);
    }

    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        mfsStatus = MFSDBWRAP_GetDbContext(dbConId, &pContext);
    }

    /* Execute the first SQL statement */
    if (mfsStatus == MFS_STATUS_OK)
    {
        sysStatus = DBENGINE_API_Step(pStmt);
        CHECK_FOR_NOT_DONE_SYSTEM_STATUS(dbConId, sysStatus, "MFS_GET_NEXT_VFILE_ID1");
    }

    if ((sysStatus == DBENGINE_API_STATUS_DONE) && (mfsStatus == MFS_STATUS_OK))
    {
        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_GET_NEXT_VFILE_ID2) ;
        CHECK_IF_NULL(pStmt, "pStmt MFS_GET_NEXT_VFILE_ID2", mfsStatus);
    }

    /* Execute the second SQL statement */
    if ((sysStatus == DBENGINE_API_STATUS_DONE) && (mfsStatus == MFS_STATUS_OK))
    {
        sysStatus = DBENGINE_API_Step(pStmt);
        CHECK_FOR_NOT_DONE_SYSTEM_STATUS(dbConId, sysStatus, "MFS_GET_NEXT_VFILE_ID2");
    }
    if ((sysStatus == DBENGINE_API_STATUS_DONE) && (mfsStatus == MFS_STATUS_OK))
    {
        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_GET_NEXT_VFILE_ID3) ;
        CHECK_IF_NULL(pStmt, "pStmt MFS_GET_NEXT_VFILE_ID3", mfsStatus);
    }

    /* Execute the third SQL statement */
    if ((sysStatus == DBENGINE_API_STATUS_DONE) && (mfsStatus == MFS_STATUS_OK))
    {
        sysStatus = DBENGINE_API_Step(pStmt);
        CHECK_FOR_NOT_ROW_SYSTEM_STATUS(dbConId, sysStatus, "MFS_GET_NEXT_VFILE_ID3");
    }

    if ((sysStatus == DBENGINE_API_STATUS_ROW) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_ColumnInt(pStmt,0, (int32_t *)&newVfileId, dbConId, "DBENGINE_API_ColumnInt newVfileId");
    }

    /* Transaction can't end with SQL statements in progress */
    /* So reset the statement                                */
    if (pStmt != NULL)
    {
        resetSysStatus = MFSDBWRAP_ResetFinalize(dbConId, MFS_GET_NEXT_VFILE_ID3);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId, resetSysStatus,
            "MFSDBWRAP_ResetFinalize MFS_GET_NEXT_VFILE_ID3");
    }

    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        XDEBUG_TRACE1_1("next vfileId is %#x", newVfileId);
        *pVfileId = (MFS_STORAGE_ENTITY_ID)newVfileId;
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus, mfsStatus);

    XDEBUG_TRACE1_2("exit mfsStatus=%d, pVfileId=%#x",mfsStatus, *pVfileId);
    return(mfsStatus);
}



/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_DeleteShrec(MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                           MFS_STORAGE_ENTITY_ID                shrecId)
{
    SYSTEM_STATUS       sysStatus;
    SYSTEM_STATUS       resetSysStatus;
    MFS_STATUS          mfsStatus;
    DBENGINE_API_Stmt   *pStmt = NULL;
    int32_t             numChanges = 0;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_DeleteShrec");

    sysStatus   = DBENGINE_API_STATUS_OK;
    mfsStatus   = MFS_STATUS_OK;

    XDEBUG_TRACE1_1("start: shrecId=%#x",shrecId);
    pStmt       = NULL;

    XDEBUG_TRACE1_1("start: shrecId=%#x",shrecId);

    /* Delete the row from the table */

    /* Get the previously prepared SQL statement */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_DELETE_SHREC) ;
        CHECK_IF_NULL(pStmt,"pStmt MFS_DELETE_SHREC",mfsStatus);
    }

    /* Bind the parameters*/
    if (mfsStatus == MFS_STATUS_OK)
    {
        MFS_DBENGINE_API_BindInt(pStmt,1,shrecId, dbConId, "DBENGINE_API_BindInt shrecId");
    }

    /* Execute the SQL statement */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        sysStatus = DBENGINE_API_Step(pStmt);
        CHECK_FOR_NOT_DONE_SYSTEM_STATUS(dbConId, sysStatus, "MFS_DELETE_SHREC");
    }

    /* check if any changes were made to the db based on the DELETE
    statement in order to know if the row was found or not */
    if ((sysStatus == DBENGINE_API_STATUS_DONE) && (mfsStatus == MFS_STATUS_OK))
    {
        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_SELECT_CHANGES) ;
        CHECK_IF_NULL(pStmt,"pStmt MFS_SELECT_CHANGES",mfsStatus);
    }
    if ((sysStatus == DBENGINE_API_STATUS_DONE) && (mfsStatus == MFS_STATUS_OK))
    {
        sysStatus = DBENGINE_API_Step(pStmt);
        CHECK_FOR_NOT_ROW_SYSTEM_STATUS(dbConId, sysStatus, "MFS_SELECT_CHANGES");
    }

    if ((sysStatus == DBENGINE_API_STATUS_ROW) && (mfsStatus == MFS_STATUS_OK))
    {
        /* Get the result */
        /* The result is the number of changes made in the DB
        by the last call.  We want to see that it is not 0,
        since if it is 0 that means that it didn't find the
        row and that the shrec doesn't exist in the DB */
        MFS_DBENGINE_API_ColumnInt(pStmt,0, &numChanges, dbConId, "DBENGINE_API_ColumnInt numChanges");
    }

    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        if (numChanges == 0)
        {
            mfsStatus = MFS_STATUS_ENTITY_NOT_FOUND;
        }
    }

    /* Reset the statement so the END_TRANSACTION later will work */
    if (pStmt != NULL)
    {
        resetSysStatus = MFSDBWRAP_ResetFinalize(dbConId,MFS_SELECT_CHANGES);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId,resetSysStatus, "MFSDBWRAP_ResetFinalize MFS_SELECT_CHANGES");
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

    XDEBUG_TRACE1_2("exit: mfsStatus=%d shrecId=%#x", mfsStatus, shrecId);
    return(mfsStatus);
}

/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_DeleteVfile(MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                           MFS_STORAGE_ENTITY_ID                vfileId,
                                           MFS_STORAGE_ENTITY_ID                vfileShrecId,
                                           XBOOL                               *bDeleteShrec)
{
    SYSTEM_STATUS       sysStatus;
    SYSTEM_STATUS       resetSysStatus;
    MFS_STATUS          mfsStatus;
    DBENGINE_API_Stmt   *pStmt = NULL;
    int32_t             toBeDeleted = 0;
    int32_t             numChanges = 0;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_DeleteVfile");

    sysStatus   = DBENGINE_API_STATUS_OK;
    mfsStatus   = MFS_STATUS_OK;
    pStmt       = NULL;

    XDEBUG_TRACE1_2("start: vfileId=%#x vfileShrecId=%#x",vfileId, vfileShrecId);

    /* Get the previously prepared SQL statement */
    pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_DELETE_VFILE) ;
    CHECK_IF_NULL(pStmt,"pStmt MFS_DELETE_VFILE",mfsStatus);

    /* Bind the parameters*/
    if (mfsStatus == MFS_STATUS_OK)
    {
        MFS_DBENGINE_API_BindInt(pStmt,1,vfileId, dbConId, "DBENGINE_API_BindInt vfileId");
    }

    /* Execute the SQL statement */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        sysStatus = DBENGINE_API_Step(pStmt);
        CHECK_FOR_NOT_DONE_SYSTEM_STATUS(dbConId, sysStatus, "MFS_DELETE_VFILE");
    }

    /* check if any changes were made to the db based on the DELETE
    statement in order to know if the row was found or not */
    if ((sysStatus == DBENGINE_API_STATUS_DONE) && (mfsStatus == MFS_STATUS_OK))
    {
        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_SELECT_CHANGES) ;
        CHECK_IF_NULL(pStmt,"pStmt MFS_SELECT_CHANGES",mfsStatus);
    }
    if ((sysStatus == DBENGINE_API_STATUS_DONE) && (mfsStatus == MFS_STATUS_OK))
    {
        sysStatus = DBENGINE_API_Step(pStmt);
        CHECK_FOR_NOT_ROW_SYSTEM_STATUS(dbConId, sysStatus, "MFS_SELECT_CHANGES");
    }

    if ((sysStatus == DBENGINE_API_STATUS_ROW) && (mfsStatus == MFS_STATUS_OK))
    {
        /* Get the result */
        /* The result is the number of changes made in the DB
        by the last call.  We want to see that it is not 0,
        since if it is 0 that means that it didn't find the
        row and that the shrec doesn't exist in the DB */
        MFS_DBENGINE_API_ColumnInt(pStmt,0, &numChanges, dbConId, "DBENGINE_API_ColumnInt numChanges");
    }

    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        if (numChanges == 0)
        {
            mfsStatus = MFS_STATUS_ENTITY_NOT_FOUND;
        }
    }

    /* Reset the statement so the END_TRANSACTION later will work */
    if (pStmt != NULL)
    {
        resetSysStatus = MFSDBWRAP_ResetFinalize(dbConId,MFS_SELECT_CHANGES);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId,resetSysStatus, "MFSDBWRAP_ResetFinalize MFS_SELECT_CHANGES");
    }

    /*
    If it was the last vfile, so the shrec is automatically
    marked to be deleted    */

    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_IS_SHREC_TO_BE_DELETED) ;
        CHECK_IF_NULL(pStmt, "pStmt MFS_IS_SHREC_TO_BE_DELETED", mfsStatus);
    }

    /* Bind the parameters */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_BindInt(pStmt,1,vfileShrecId, dbConId, "DBENGINE_API_BindInt shrecId");
    }

    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        /* Execute the SQL statement */
        sysStatus = DBENGINE_API_Step(pStmt);
        CHECK_FOR_NOT_ROW_SYSTEM_STATUS(dbConId, sysStatus, "MFS_IS_SHREC_TO_BE_DELETED");
    }
    if ((sysStatus== DBENGINE_API_STATUS_ROW) && (mfsStatus == MFS_STATUS_OK))
    {
        /* Get Result */
        MFS_DBENGINE_API_ColumnInt(pStmt, 0, &toBeDeleted, dbConId, "DBENGINE_API_ColumnInt toBeDeleted");
    }

    *bDeleteShrec =  ((toBeDeleted == 0) ? XFALSE: XTRUE);

    /* Reset the statement so the END_TRANSACTION later will work */
    if (pStmt != NULL)
    {
        resetSysStatus = MFSDBWRAP_ResetFinalize(dbConId,MFS_IS_SHREC_TO_BE_DELETED);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId,resetSysStatus, "MFSDBWRAP_ResetFinalize MFS_IS_SHREC_TO_BE_DELETED");
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus, mfsStatus);

    XDEBUG_TRACE1_2("exit: mfsStatus=%d vfileId=%#x", mfsStatus, vfileId);
    return(mfsStatus);
}

/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_GetOverlappingVfilesInfo(MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                                        MFS_STORAGE_ENTITY_ID               vfileId,
                                                        int                                *numOverlappingVfiles,
                                                        MFS_STORAGE_VFILE_BYTES_INFO       *pVFileBytesInfo)
{
    SYSTEM_STATUS           sysStatus = DBENGINE_API_STATUS_OK;
    MFS_STATUS              mfsStatus = MFS_STATUS_OK;
    SYSTEM_STATUS           resetSysStatus;
    DBENGINE_API_Stmt       *pStmt = NULL;
    XLONG                   high;
    XULONG                  low;
    MFS_STORAGE_ENTITY_ID   newVfileId;
    int                     currentColumn;
    XI64                    startBytes;
    XI64                    endBytes;
    int                     numOverlappingVfilesFound = 0;
#ifdef MFS_XDEBUG
    MFS_HEX64               buf,buf2;
#endif

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_GetOverlappingVfilesInfo");

    CHECK_IF_NULL(numOverlappingVfiles,"numOverlappingVfiles",mfsStatus);
    if (mfsStatus == MFS_STATUS_OK)
    {
        CHECK_IF_NULL(pVFileBytesInfo,"pVFileBytesInfo",mfsStatus);
    }

    if (mfsStatus == MFS_STATUS_OK)
    {
        XDEBUG_TRACE1_2("start: vfileID=%#x, *numOverlappingVfiles=%u",vfileId, *numOverlappingVfiles);
        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_GET_OVERLAPPING_VFILES) ;
        CHECK_IF_NULL(pStmt, "pStmt MFS_GET_OVERLAPPING_VFILES", mfsStatus);
    }

    /* Bind the parameters */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_BindInt(pStmt,1,vfileId, dbConId, "DBENGINE_API_BindInt vfileId");
    }

    /* Execute SQL query*/
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        /* Get one row at a time */
        /* Execute the SQL statement */
        sysStatus = DBENGINE_API_Step(pStmt);
        while ((sysStatus == DBENGINE_API_STATUS_ROW)
            &&  (numOverlappingVfilesFound< *numOverlappingVfiles))
        {
            currentColumn = 0;
            if ((sysStatus == DBENGINE_API_STATUS_ROW) && (mfsStatus == MFS_STATUS_OK))
            {
                MFS_DBENGINE_API_ColumnInt(pStmt, currentColumn++,(int32_t *)&newVfileId, dbConId, "DBENGINE_API_ColumnInt newVfileId");
            }
            if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
            {
                MFS_DBENGINE_API_ColumnInt(pStmt, currentColumn++,(int32_t *)&high, dbConId, "DBENGINE_API_ColumnInt vfileMdiStartBytesHigh");
            }
            if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
            {
                MFS_DBENGINE_API_ColumnInt(pStmt, currentColumn++,(int32_t *)&low, dbConId, "DBENGINE_API_ColumnInt vfileMdiStartBytesLow");
            }
            if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
            {
                /* Convert back to XI64*/
                XI64SetLong(&(startBytes), high, low);
            }
            if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
            {
                MFS_DBENGINE_API_ColumnInt(pStmt, currentColumn++,(int32_t *)&high, dbConId, "DBENGINE_API_ColumnInt vfileMdiEndBytesHigh");
            }
            if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
            {
                MFS_DBENGINE_API_ColumnInt(pStmt, currentColumn++,(int32_t *)&low, dbConId, "DBENGINE_API_ColumnInt vfileMdiEndBytesLow");
            }
            if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
            {
                /* Convert back to XI64*/
                XI64SetLong(&(endBytes), high, low);
            }
            if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
            {
                /* print out results */
                XDEBUG_TRACE1_3(
                    "Found overlapping vfile %#x,"
                    "StartBytes = %s, EndBytes = %s",
                    newVfileId,
                    MFS_UTIL_XI64ToChar(&startBytes, buf),
                    MFS_UTIL_XI64ToChar(&endBytes, buf2)
                    );
            }
            if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
            {
                /* put results in array */
                /* set:
                pVFileBytesInfo[numOverlappingVfilesFound].vFileMdiStartBytes
                = startBytes */
                XI64Set(&(pVFileBytesInfo[numOverlappingVfilesFound].vFileMdiStartBytes),
                    &startBytes);
                    /* set: pVFileBytesInfo[numOverlappingVfilesFound].vFileMdiEndBytes
                = endBytes */
                XI64Set(&(pVFileBytesInfo[numOverlappingVfilesFound]).vFileMdiEndBytes,
                    &endBytes);
                numOverlappingVfilesFound++;
            }
            /* RONNI - does this need to be in:
            if ((SYSTEM_STATUS_IS_OK(sysStatus))*/
            /* Execute the SQL statement */
            sysStatus = DBENGINE_API_Step(pStmt);
        } /* while*/

          /* if we got here and
          (numOverlappingVfilesFound>=(*numOverlappingVfiles)))
          and the last step statement also retunred ROW,
          that means there are more overlapping vfiles but we didn't return them
        b/c there was no place allocated for them in the array */
        if ((numOverlappingVfilesFound>= *numOverlappingVfiles)
            &&  (sysStatus == DBENGINE_API_STATUS_ROW))
        {
            XDEBUG_ERR2_1(
                "More overlapping vfiles were found but not returned"
                " since there was no room for them in the array of %d. Results"
                " of TotalBytes calculations thus may not be accurrate. ",
                numOverlappingVfilesFound
                );
            /* RONNI - should we return a bad return code? */
        }

        *numOverlappingVfiles = numOverlappingVfilesFound;
    }



    /* Reset the statement so the END_TRANSACTION later will work */
    if (pStmt != NULL)
    {
        resetSysStatus = MFSDBWRAP_ResetFinalize(dbConId,MFS_GET_OVERLAPPING_VFILES);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId,resetSysStatus, "MFSDBWRAP_ResetFinalize MFS_GET_OVERLAPPING_VFILES");
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

    XDEBUG_TRACE1_2("exit: mfsStatus=%d vfileId=%#x", mfsStatus, vfileId);
    return(mfsStatus) ;
}

/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_GetNumForRequestById(MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                                    MFS_STORAGE_ENTITY_ID           entityId,
                                                    MFS_STORAGE_REQUEST_TYPE        reqType,
                                                    int                            *pNumEntities)
{
    SYSTEM_STATUS               sysStatus = DBENGINE_API_STATUS_OK;
    MFS_STATUS                  mfsStatus = MFS_STATUS_OK;
    SYSTEM_STATUS               resetSysStatus = DBENGINE_API_STATUS_OK;
    DBENGINE_API_Stmt          *pStmt = NULL;
    int                         numEntities = 0;
    MFS_STATEMENT_STRING_INDEX  strIndex = UNKNOWN_STATEMENT_STRING_INDEX;
    MFS_STATEMENT               statement_num;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_GetNumForRequestById");

    CHECK_IF_NULL(pNumEntities,"pNumEntities",mfsStatus);

    XDEBUG_TRACE1_2("start: entityID=%#x, requestType=%d", entityId, reqType);

    if (mfsStatus == MFS_STATUS_OK)
    {
        /* Get the prepared SQL statement according to the request type */
        pStmt = MFSDBWRAP_GetPreparedByRequestType(dbConId, reqType, &strIndex, &statement_num) ;
        CHECK_IF_NULL(pStmt, MFS_STATEMENT_STR[strIndex], mfsStatus);
    }

    /* Bind the parameters */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_BindInt(pStmt,1,entityId, dbConId, "DBENGINE_API_BindInt entityId");
    }

    /* Execute SQL query*/
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        /* Execute the SQL statement */
        sysStatus = DBENGINE_API_Step(pStmt);
        CHECK_FOR_NOT_ROW_SYSTEM_STATUS(dbConId, sysStatus, MFS_STATEMENT_STR[strIndex]);
    }
    if ((sysStatus == DBENGINE_API_STATUS_ROW) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_ColumnInt(pStmt, 0,(int32_t *)&numEntities, dbConId, "DBENGINE_API_ColumnInt COUNT");
    }

    *pNumEntities = numEntities;

    /* Reset the statement so the END_TRANSACTION later will work */
    if (pStmt != NULL)
    {
        resetSysStatus = MFSDBWRAP_ResetFinalize(dbConId,statement_num);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId,resetSysStatus, "MFSDBWRAP_ResetFinalize");
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

    XDEBUG_TRACE1_4("exit: mfsStatus=%d entityId=%#x, requestType= %d - %s", mfsStatus, entityId, reqType, MFS_STATEMENT_STR[strIndex]);
    return(mfsStatus) ;

}

/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_GetNumForRequest(MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                                MFS_STORAGE_REQUEST_TYPE  reqType,
                                                int                      *pNumEntities)
{
    SYSTEM_STATUS               sysStatus = DBENGINE_API_STATUS_OK;
    MFS_STATUS                  mfsStatus = MFS_STATUS_OK;
    SYSTEM_STATUS               resetSysStatus = DBENGINE_API_STATUS_OK;
    DBENGINE_API_Stmt          *pStmt = NULL;
    int                         numEntities = 0;
    MFS_STATEMENT_STRING_INDEX  strIndex = UNKNOWN_STATEMENT_STRING_INDEX;
    MFS_STATEMENT               statement_num;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_GetNumForRequest");

    CHECK_IF_NULL(pNumEntities,"pNumEntities",mfsStatus);

    XDEBUG_TRACE1_1("start: requestType=%d", reqType);

    if (mfsStatus == MFS_STATUS_OK)
    {
        /* Get the prepared SQL statement according to the request type */
        pStmt = MFSDBWRAP_GetPreparedByRequestType(dbConId, reqType, &strIndex, &statement_num) ;
        CHECK_IF_NULL(pStmt, MFS_STATEMENT_STR[strIndex], mfsStatus);
    }

    /* Execute SQL query*/
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        /* Execute the SQL statement */
        sysStatus = DBENGINE_API_Step(pStmt);
        CHECK_FOR_NOT_ROW_SYSTEM_STATUS(dbConId, sysStatus, MFS_STATEMENT_STR[strIndex]);
    }
    if ((sysStatus == DBENGINE_API_STATUS_ROW) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_ColumnInt(pStmt, 0,(int32_t *)&numEntities, dbConId, "DBENGINE_API_ColumnInt COUNT");
    }

    *pNumEntities = numEntities;

    /* Reset the statement so the END_TRANSACTION later will work */
    if (pStmt != NULL)
    {
        resetSysStatus = MFSDBWRAP_ResetFinalize(dbConId,statement_num);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId,resetSysStatus, "MFSDBWRAP_ResetFinalize");
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

    XDEBUG_TRACE1_3("exit: mfsStatus=%d, requestType= %d - %s", mfsStatus, reqType, MFS_STATEMENT_STR[strIndex]);
    return(mfsStatus) ;
}


/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_GetShrecsToBeDeleted(MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                                    int                                 *numShrecsToBeDeleted,
                                                    MFS_STORAGE_SHREC_TO_DELETE_INFO    *pShrecsToBeDeleted)
{
    SYSTEM_STATUS           sysStatus;
    MFS_STATUS              mfsStatus;
    SYSTEM_STATUS           resetSysStatus;
    DBENGINE_API_Stmt       *pStmt = NULL;
    int                     numShrecsFound;
    char                    *pShrecPath = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_GetShrecsToBeDeleted");

    sysStatus   = DBENGINE_API_STATUS_OK;
    mfsStatus   = MFS_STATUS_OK;

    pStmt       = NULL;
    numShrecsFound = 0;

    CHECK_IF_NULL(numShrecsToBeDeleted,"numShrecsToBeDeleted",mfsStatus);

    XDEBUG_TRACE1_1("start: *numShrecsToBeDeleted=%d",*numShrecsToBeDeleted);
    if (mfsStatus == MFS_STATUS_OK)
    {
        CHECK_IF_NULL(pShrecsToBeDeleted,"pShrecsToBeDeleted",mfsStatus);
    }

    if (mfsStatus == MFS_STATUS_OK)
    {
        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_GET_ALL_SHRECS_TO_BE_DELETED);
        CHECK_IF_NULL(pStmt, "pStmt MFS_GET_ALL_SHRECS_TO_BE_DELETED", mfsStatus);
    }

    /* Execute SQL query*/
    if (mfsStatus == MFS_STATUS_OK)
    {
        /* Get one row at a time */
        /* Execute the SQL statement */
        sysStatus = DBENGINE_API_Step(pStmt);
        CHECK_FOR_NOT_ROW_SYSTEM_STATUS(dbConId, sysStatus, "DBENGINE_API_ColumnInt pShrecPath");
    }
    while ((sysStatus == DBENGINE_API_STATUS_ROW) &&  (mfsStatus == MFS_STATUS_OK)
        &&  (numShrecsFound<(*numShrecsToBeDeleted)))
    {
        if ((sysStatus == DBENGINE_API_STATUS_ROW) && (mfsStatus == MFS_STATUS_OK))
        {
            MFS_DBENGINE_API_ColumnInt(pStmt, 0,(int32_t *)&(pShrecsToBeDeleted[numShrecsFound].shrecId), dbConId, "DBENGINE_API_ColumnInt shrecId");
        }
        if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
        {
            sysStatus = DBENGINE_API_ColumnText(pStmt, 1,&pShrecPath);
            CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId, sysStatus, "DBENGINE_API_ColumnText pShrecPath");
        }
        if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK) && pShrecPath)
        {
            strcpy((char *)(pShrecsToBeDeleted[numShrecsFound].pFilePath), pShrecPath);
            MFS_DBENGINE_API_Free(pShrecPath);

            numShrecsFound++;
        }
        /* RONNI - does this need to be in:
        if ((SYSTEM_STATUS_IS_OK(sysStatus))*/
        /* Execute the SQL statement */
        sysStatus = DBENGINE_API_Step(pStmt);
    } /* while*/

      /* if we got here and
      (numShrecsFound>=(*numShrecsToBeDeleted)))
      and the last step statement also retunred ROW,
      that means there are more overlapping vfiles but we didn't return them
    b/c there was no place allocated for them in the array */
    if ((sysStatus == DBENGINE_API_STATUS_ROW) &&  (mfsStatus == MFS_STATUS_OK)
        &&  (numShrecsFound==(*numShrecsToBeDeleted)))
    {
        XDEBUG_ERR2_1(
            "More shrecs to be deleted were found but not returned"
            " since there was no room for them in the array of %d. Results"
            " of TotalBytes calculations thus may not be accurrate. ",
            numShrecsFound);
        /* RONNI - should we return a bad return code? */
    }

    *numShrecsToBeDeleted = numShrecsFound;

    /* Reset the statement so the END_TRANSACTION later will work */
    if (pStmt != NULL)
    {
        resetSysStatus = MFSDBWRAP_ResetFinalize(dbConId,MFS_GET_ALL_SHRECS_TO_BE_DELETED);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId,resetSysStatus, "MFSDBWRAP_ResetFinalize MFS_GET_ALL_SHRECS_TO_BE_DELETED");
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

    XDEBUG_TRACE1_1("exit: mfsStatus=%d", mfsStatus);

    return mfsStatus;
}

/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_IsShrecToBeDeleted(MFS_STORAGE_DB_CONTEXT_ID         dbConId,
                                                  MFS_STORAGE_ENTITY_ID shrecId,
                                                  XBOOL                 *bDeleteShrec)
{
    SYSTEM_STATUS           sysStatus = DBENGINE_API_STATUS_OK;
    MFS_STATUS              mfsStatus = MFS_STATUS_OK;
    SYSTEM_STATUS           resetSysStatus;
    DBENGINE_API_Stmt       *pStmt = NULL;
    int32_t                 toBeDeleted = 0;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_IsShrecToBeDeleted");

    CHECK_IF_NULL(bDeleteShrec,"bDeleteShrec",mfsStatus);

    XDEBUG_TRACE1_1("start: shrecId=%#x",shrecId);

    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_IS_SHREC_TO_BE_DELETED) ;
        CHECK_IF_NULL(pStmt, "pStmt MFS_IS_SHREC_TO_BE_DELETED", mfsStatus);
    }

    /* Bind the parameters */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_BindInt(pStmt,1,shrecId, dbConId, "DBENGINE_API_BindInt shrecId");
    }

    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        /* Execute the SQL statement */
        sysStatus = DBENGINE_API_Step(pStmt);
        CHECK_FOR_NOT_ROW_SYSTEM_STATUS(dbConId, sysStatus, "MFS_IS_SHREC_TO_BE_DELETED");

    }
    if ((sysStatus== DBENGINE_API_STATUS_ROW) && (mfsStatus == MFS_STATUS_OK))
    {
        /* Get Result */
        MFS_DBENGINE_API_ColumnInt(pStmt, 0, &toBeDeleted, dbConId, "DBENGINE_API_ColumnInt toBeDeleted");
    }

    *bDeleteShrec =  ((toBeDeleted == 0) ? XFALSE: XTRUE);

    /* Reset the statement so the END_TRANSACTION later will work */
    if (pStmt != NULL)
    {
        resetSysStatus = MFSDBWRAP_ResetFinalize(dbConId,MFS_IS_SHREC_TO_BE_DELETED);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId,resetSysStatus, "MFSDBWRAP_ResetFinalize MFS_IS_SHREC_TO_BE_DELETED");
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus, mfsStatus);

    XDEBUG_TRACE1_2("exit: mfsStatus=%d shrecId=%#x", mfsStatus, shrecId);
    return(mfsStatus) ;
}

/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_StoreGCHistoryData (MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                                   const MFS_STORAGE_GC_HISTORY_DATA *pGCHistoryData)
{

    SYSTEM_STATUS       sysStatus = DBENGINE_API_STATUS_OK;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    DBENGINE_API_Stmt   *pStmt = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_StoreGCHistoryData");

    XDEBUG_TRACE1_0("start");

    CHECK_IF_NULL(pGCHistoryData, "pGCHistoryData", mfsStatus);

    if (mfsStatus == MFS_STATUS_OK)
    {
        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_STORE_DELETED_SEGMENT) ;
        CHECK_IF_NULL(pStmt,"pStmt MFS_STORE_DELETED_SEGMENT",mfsStatus);
    }

    /* Bind parameters to SQL query*/
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        mfsStatus = MFSDBWRAP_BindGCHistoryData(dbConId, pGCHistoryData,pStmt,1);
    }

    /* Execute the SQL statement */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        sysStatus = DBENGINE_API_Step(pStmt);
        CHECK_FOR_NOT_DONE_SYSTEM_STATUS(dbConId, sysStatus, "MFS_STORE_DELETED_SEGMENT");
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

    XDEBUG_TRACE1_2("exit mfsStatus=%d shrecId=%#x",mfsStatus, pGCHistoryData->shrecId);
    return(mfsStatus) ;
}

/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_GetGCHistoryData (MFS_STORAGE_DB_CONTEXT_ID          dbConId,
                                                 MFS_STORAGE_GC_HISTORY_DATA *pGCHistoryData)
{
    SYSTEM_STATUS       sysStatus   = DBENGINE_API_STATUS_OK;
    MFS_STATUS          mfsStatus   = MFS_STATUS_OK;
    SYSTEM_STATUS       resetSysStatus;
    DBENGINE_API_Stmt   *pStmt = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_GetGCHistoryData");

    CHECK_IF_NULL(pGCHistoryData, "pGCHistoryData", mfsStatus);

    if (mfsStatus == MFS_STATUS_OK)
    {
        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_GET_GC_HISTORY_DATA) ;
        CHECK_IF_NULL(pStmt,"pStmt MFS_GET_GC_HISTORY_DATA",mfsStatus);
    }

    /* Execute the SQL statement */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        sysStatus = DBENGINE_API_Step(pStmt);
        CHECK_FOR_NOT_ROW_SYSTEM_STATUS(dbConId, sysStatus, "MFS_GET_GC_HISTORY_DATA");
    }

    /* Get result of SQL query */
    if ((sysStatus == DBENGINE_API_STATUS_ROW) && (mfsStatus == MFS_STATUS_OK))
    {
        mfsStatus = MFSDBWRAP_GetGCHistoryDataFromSqlResult(dbConId, pGCHistoryData,pStmt);
        sysStatus = DBENGINE_API_Step(pStmt);
        if(sysStatus == DBENGINE_API_STATUS_ROW)
        {
            XDEBUG_ERR2_0("there is more than one row in MFS_GC_HISTORY");
        }
    }
    else
    {
        if (sysStatus == DBENGINE_API_STATUS_DONE)
        {
            /* this means it didn't find the vfile*/
            mfsStatus = MFS_STATUS_ENTITY_NOT_FOUND;
        }
        else
        {
            mfsStatus = MFS_STATUS_ERROR;
        }
    }

    /* Reset the statement so the END_TRANSACTION later will work */
    if (pStmt != NULL)
    {
        resetSysStatus = MFSDBWRAP_ResetFinalize(dbConId,MFS_GET_GC_HISTORY_DATA);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId,resetSysStatus,
            "MFSDBWRAP_ResetFinalize MFS_GET_GC_HISTORY_DATA");
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus, mfsStatus);

    XDEBUG_TRACE1_1("exit: mfsStatus=%d ", mfsStatus);
    return(mfsStatus) ;
}

/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_RemoveGCHistoryData(MFS_STORAGE_DB_CONTEXT_ID            dbConId)
{
    SYSTEM_STATUS       sysStatus   = DBENGINE_API_STATUS_OK;
    SYSTEM_STATUS       resetSysStatus;
    MFS_STATUS          mfsStatus   = MFS_STATUS_OK;
    DBENGINE_API_Stmt   *pStmt = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_RemoveGCHistoryData");

    XDEBUG_TRACE1_0("start");

    /* Delete the row from the table */

    /* Get the previously prepared SQL statement */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_CLEAN_GC_HISTORY) ;
        CHECK_IF_NULL(pStmt,"pStmt MFS_CLEAN_GC_HISTORY",mfsStatus);
    }

    /* Execute the SQL statement */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        sysStatus = DBENGINE_API_Step(pStmt);
        CHECK_FOR_NOT_DONE_SYSTEM_STATUS(dbConId, sysStatus, "MFS_CLEAN_GC_HISTORY");
    }

    /* Reset the statement so the END_TRANSACTION later will work */
    if (pStmt != NULL)
    {
        resetSysStatus = MFSDBWRAP_ResetFinalize(dbConId,MFS_CLEAN_GC_HISTORY);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId,resetSysStatus, "MFSDBWRAP_ResetFinalize MFS_CLEAN_GC_HISTORY");
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

    XDEBUG_TRACE1_1("exit: mfsStatus=%d", mfsStatus);
    return mfsStatus;
}

/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_CreateShrecSegment(MFS_STORAGE_DB_CONTEXT_ID             dbConId,
                                                  MFS_STORAGE_SHREC_SEGMENT_DATA       *pShrecSegData)
{

    SYSTEM_STATUS       sysStatus = DBENGINE_API_STATUS_OK;
    SYSTEM_STATUS       resetSysStatus;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    DBENGINE_API_Stmt   *pStmt = NULL;
    int                 currentColumn;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_CreateShrecSegment");

    XDEBUG_TRACE1_0("start");

    CHECK_IF_NULL(pShrecSegData, "pShrecSegData", mfsStatus);

    if (mfsStatus == MFS_STATUS_OK)
    {
        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_CREATE_NEW_SHREC_SEGMENT) ;
        CHECK_IF_NULL(pStmt,"pStmt MFS_CREATE_NEW_SHREC_SEGMENT",mfsStatus);
    }

    /* Bind parameters to SQL query*/
    if (mfsStatus == MFS_STATUS_OK)
    {
        currentColumn = 1;
        MFS_DBENGINE_API_BindInt(pStmt,currentColumn, (int )pShrecSegData->segShrecId, dbConId, "DBENGINE_API_BindInt segShrecId");
    }

    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        mfsStatus = MFSDBWRAP_BindShrecSegmentData(dbConId, pShrecSegData,pStmt,2);
    }

    /* Execute the SQL statement */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        sysStatus = DBENGINE_API_Step(pStmt);
        CHECK_FOR_NOT_DONE_SYSTEM_STATUS(dbConId, sysStatus, "MFS_CREATE_NEW_SHREC_SEGMENT");
    }

    /* Reset the statement so the END_TRANSACTION later will work */
    if (pStmt != NULL)
    {
        resetSysStatus = MFSDBWRAP_ResetFinalize(dbConId,MFS_CREATE_NEW_SHREC_SEGMENT);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId,resetSysStatus, "MFSDBWRAP_ResetFinalize MFS_CREATE_NEW_SHREC_SEGMENT");
    }

    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_GET_CUR_SHREC_SEGMENT_ID) ;
        CHECK_IF_NULL(pStmt,"pStmt MFS_GET_CUR_SHREC_SEGMENT_ID",mfsStatus);
    }

     /* Execute the SQL statement */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        sysStatus = DBENGINE_API_Step(pStmt);
        CHECK_FOR_NOT_ROW_SYSTEM_STATUS(dbConId, sysStatus, "MFS_GET_CUR_SHREC_SEGMENT_ID");
    }


    /* Return the segmentId of the new created segment */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_ColumnInt(pStmt,0, (int32_t *)&pShrecSegData->segmentId, dbConId, "DBENGINE_API_ColumnInt segmentId");
    }

    /* Reset the statement so the END_TRANSACTION later will work */
    if (pStmt != NULL)
    {
        resetSysStatus = MFSDBWRAP_ResetFinalize(dbConId,MFS_GET_CUR_SHREC_SEGMENT_ID);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId,resetSysStatus, "MFSDBWRAP_ResetFinalize MFS_GET_CUR_SHREC_SEGMENT_ID");
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

    XDEBUG_TRACE1_2("exit mfsStatus=%d segmentId=%#x",mfsStatus, pShrecSegData->segmentId);
    return(mfsStatus) ;

}

/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_UpdateShrecSegmentData (MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                                       const MFS_STORAGE_SHREC_SEGMENT_DATA *pShrecSegData)
{
    SYSTEM_STATUS       sysStatus = DBENGINE_API_STATUS_OK;
    SYSTEM_STATUS       resetSysStatus;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    DBENGINE_API_Stmt   *pStmt = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_UpdateShrecSegmentData");

    XDEBUG_TRACE1_0("start");

    CHECK_IF_NULL(pShrecSegData, "pShrecSegData", mfsStatus);

    if (mfsStatus == MFS_STATUS_OK)
    {
        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_UPDATE_SHREC_SEGMENT_PROP) ;
        CHECK_IF_NULL(pStmt,"pStmt MFS_UPDATE_SHREC_SEGMENT_PROP",mfsStatus);
    }

    /* Bind parameters to SQL query*/
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        mfsStatus = MFSDBWRAP_BindShrecSegmentData(dbConId, pShrecSegData,pStmt,1);
    }

    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_BindInt(pStmt,9,(int )(pShrecSegData->segmentId), dbConId, "DBENGINE_API_BindInt segmentId");
    }

    /* Execute the SQL statement */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        sysStatus = DBENGINE_API_Step(pStmt);
        CHECK_FOR_NOT_DONE_SYSTEM_STATUS(dbConId, sysStatus, "MFS_UPDATE_SHREC_SEGMENT_PROP");
    }

    /* Reset the statement so the END_TRANSACTION later will work */
    if (pStmt != NULL)
    {
        resetSysStatus = MFSDBWRAP_ResetFinalize(dbConId, MFS_UPDATE_SHREC_SEGMENT_PROP);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId, resetSysStatus, "MFSDBWRAP_ResetFinalize MFS_UPDATE_SHREC_SEGMENT_PROP");
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

    XDEBUG_TRACE1_1("exit mfsStatus=%d",mfsStatus);
    return(mfsStatus) ;

}

/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_DeleteShrecSegmentById (MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                                       MFS_STORAGE_ENTITY_ID                segmentId)
{

    SYSTEM_STATUS       sysStatus = DBENGINE_API_STATUS_OK;
    SYSTEM_STATUS       resetSysStatus;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    DBENGINE_API_Stmt   *pStmt = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_DeleteShrecSegmentById");

    XDEBUG_TRACE1_0("start");

    if (mfsStatus == MFS_STATUS_OK)
    {
        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_DELETE_SHREC_SEGMENT) ;
        CHECK_IF_NULL(pStmt,"pStmt MFS_DELETE_SHREC_SEGMENT",mfsStatus);
    }

    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_BindInt(pStmt,1,(int )(segmentId), dbConId, "DBENGINE_API_BindInt segmentId");
    }

    /* Execute the SQL statement */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        sysStatus = DBENGINE_API_Step(pStmt);
        CHECK_FOR_NOT_DONE_SYSTEM_STATUS(dbConId, sysStatus, "MFS_DELETE_SHREC_SEGMENT");
    }

    /* Reset the statement so the END_TRANSACTION later will work */
    if (pStmt != NULL)
    {
        resetSysStatus = MFSDBWRAP_ResetFinalize(dbConId, MFS_DELETE_SHREC_SEGMENT);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId, resetSysStatus, "MFSDBWRAP_ResetFinalize MFS_DELETE_SHREC_SEGMENT");
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

    XDEBUG_TRACE1_1("exit mfsStatus=%d",mfsStatus);
    return(mfsStatus) ;
}

/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_DeleteAllSegmentsOfShrec (MFS_STORAGE_DB_CONTEXT_ID          dbConId,
                                                         MFS_STORAGE_ENTITY_ID              shrecId)
{

    SYSTEM_STATUS       sysStatus = DBENGINE_API_STATUS_OK;
    SYSTEM_STATUS       resetSysStatus;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    DBENGINE_API_Stmt   *pStmt = NULL;


    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_DeleteAllSegmentsOfShrec");

    XDEBUG_TRACE1_0("start");

    if (mfsStatus == MFS_STATUS_OK)
    {
        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_DELETE_ALL_SEGMENT_OF_SHREC) ;
        CHECK_IF_NULL(pStmt,"pStmt MFS_DELETE_ALL_SEGMENT_OF_SHREC",mfsStatus);
    }

    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_BindInt(pStmt,1,(int )(shrecId), dbConId, "DBENGINE_API_BindInt segmentId");
    }

    /* Execute the SQL statement */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        sysStatus = DBENGINE_API_Step(pStmt);
        CHECK_FOR_NOT_DONE_SYSTEM_STATUS(dbConId, sysStatus, "MFS_DELETE_ALL_SEGMENT_OF_SHREC");
    }

    /* Reset the statement so the END_TRANSACTION later will work */
    if (pStmt != NULL)
    {
        resetSysStatus = MFSDBWRAP_ResetFinalize(dbConId, MFS_DELETE_ALL_SEGMENT_OF_SHREC);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId, resetSysStatus, "MFSDBWRAP_ResetFinalize MFS_DELETE_ALL_SEGMENT_OF_SHREC");
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

    XDEBUG_TRACE1_1("exit mfsStatus=%d",mfsStatus);
    return(mfsStatus) ;

}

/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_GetSegmentsOfShrecOrderedByTime(MFS_STORAGE_DB_CONTEXT_ID          dbConId,
                                                               MFS_STORAGE_ENTITY_ID              shrecId,
                                                               int                                numSegments,
                                                               MFS_STORAGE_SHREC_SEGMENT_DATA     *pShrecSegData,
                                                               int                                *pActualNumSegments)
{
    SYSTEM_STATUS           sysStatus = DBENGINE_API_STATUS_OK;
    MFS_STATUS              mfsStatus = MFS_STATUS_OK;
    SYSTEM_STATUS           resetSysStatus;
    DBENGINE_API_Stmt       *pStmt = NULL;
    int                     i = 0;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_GetSegmentsOfShrecOrderedByTime");

    XDEBUG_TRACE1_0("start");

    *pActualNumSegments = 0;
    pStmt       = NULL;

    if (mfsStatus == MFS_STATUS_OK)
    {
        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_GET_SEGMENTS_OF_SHREC_ORDERED_BY_TIME) ;
        CHECK_IF_NULL(pStmt, "pStmt MFS_GET_SEGMENTS_OF_SHREC_ORDERED_BY_TIME", mfsStatus);
    }

     /* Bind the parameters */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_BindInt(pStmt,1, shrecId, dbConId, "DBENGINE_API_BindInt shrecId");
    }

    /* get each shrec one by one, for each shrec get vfiles */
    if (mfsStatus == MFS_STATUS_OK)
    {
        /* Execute the SQL statement */
        sysStatus = DBENGINE_API_Step(pStmt);
        if (sysStatus == DBENGINE_API_STATUS_DONE)
        {
            XDEBUG_TRACE1_1("There is no segments for the shrec %d in the DB", shrecId);
        }
        else if (sysStatus == DBENGINE_API_STATUS_ROW)
        {
            i=0;
            while (  (sysStatus == DBENGINE_API_STATUS_ROW)
                  && (mfsStatus == MFS_STATUS_OK)
                  && (i<numSegments))
            {
                mfsStatus = MFSDBWRAP_GetSegmentDataFromSqlResult(dbConId, &pShrecSegData[i], pStmt);
                if(mfsStatus != MFS_STATUS_OK)
                {
                    XDEBUG_ERR2_1("MFSDBWRAP_GetSegmentDataFromSqlResult failed for i = #%d!",
                        i);
                }

                /* get next row of shrec table */
                sysStatus = DBENGINE_API_Step(pStmt);
                i++;
            }/*while*/

            if(   (sysStatus == DBENGINE_API_STATUS_ROW)
                && (i == numSegments))
            {
                XDEBUG_TRACE1_2(" More shrecs than numSegments=%d (loop iteration = %d) !",
                        numSegments,
                        i);

                /* more items than expected - need more memory for results */
                mfsStatus = MFS_STATUS_INSUFFICIENT_STORAGE;
            }

            *pActualNumSegments = i; /* store number of items retrieved */

        }
        else
        {
            XDEBUG_ERR2_0("Execution of MFS_GET_SEGMENTS_OF_SHREC_ORDERED_BY_TIME failed !");

            mfsStatus = MFS_STATUS_ERROR;
        }
    }

    /* Reset the statement so the END_TRANSACTION later will work */
    if (pStmt != NULL)
    {
        resetSysStatus = MFSDBWRAP_ResetFinalize(dbConId, MFS_GET_SEGMENTS_OF_SHREC_ORDERED_BY_TIME);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId, resetSysStatus, "MFSDBWRAP_ResetFinalize MFS_GET_SEGMENTS_OF_SHREC_ORDERED_BY_TIME");
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

    XDEBUG_TRACE1_1("exit: mfsStatus=%d", mfsStatus);
    return(mfsStatus) ;
}


/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_GetTempVfiles(MFS_STORAGE_DB_CONTEXT_ID          dbConId,
                                             int                         numTempVfiles,
                                             MFS_STORAGE_VFILE_DATA     *pVfileDataArr)
{
    SYSTEM_STATUS           sysStatus= DBENGINE_API_STATUS_OK;
    MFS_STATUS              mfsStatus= MFS_STATUS_OK;
    SYSTEM_STATUS           resetSysStatus;
    DBENGINE_API_Stmt       *pStmt = NULL;
    int                     i=0;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_GetTempVfiles");
    XDEBUG_TRACE1_0("start");

    pStmt       = NULL;

    if (mfsStatus == MFS_STATUS_OK)
    {
        /* get all temp vfiles */
        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_GET_ALL_VFILE_TEMPORARY) ;
        CHECK_IF_NULL(pStmt,
                      "pStmt MFS_GET_ALL_VFILE_TEMPORARY",
                      mfsStatus);
    }

    XDEBUG_TRACE3_0(" finished to prepare the statement");

    /* Execute SQL query*/
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        /* get one row at a time */
        /* Execute the SQL statement */
        sysStatus = DBENGINE_API_Step(pStmt);
        if (sysStatus == DBENGINE_API_STATUS_DONE)
        {
            XDEBUG_TRACE1_0("There is no temp vfile");
        }
        else if (sysStatus == DBENGINE_API_STATUS_ROW)
        {
            i=0;
            while (  (sysStatus == DBENGINE_API_STATUS_ROW)
                  && (mfsStatus == MFS_STATUS_OK)
                  && (i<numTempVfiles))
            {
                mfsStatus = MFSDBWRAP_GetVfileDataFromSqlResult(dbConId, &pVfileDataArr[i], pStmt);

                if (mfsStatus != MFS_STATUS_OK)
                {
                    XDEBUG_ERR2_1("MFSDBWRAP_GetVfileDataFromSqlResult failed, loop iteration=%d",i);
                }
                else
                {
                    /* get next vfile of this shrec*/
                    sysStatus = DBENGINE_API_Step(pStmt);
                    XDEBUG_TRACE3_1(" finished row #%d", i);
                    i++;
                }
            }/* while */

            if(   (sysStatus == DBENGINE_API_STATUS_ROW)
                && (i == numTempVfiles))
            {
                XDEBUG_WARN1_2(" More shrec vfiles than numTempVfiles=%d (loop iteration = %d) !",
                        numTempVfiles,
                        i);
            }
        }
        else
        {
            XDEBUG_ERR2_0("Execution of MFS_GET_ALL_VFILE_TEMPORARY failed ");

            mfsStatus = MFS_STATUS_ERROR;
        }
    }

    XDEBUG_TRACE3_0(" finished to execute the statement");

     /* Reset the statement so the END_TRANSACTION later will work */
    if (pStmt != NULL)
    {
        resetSysStatus = MFSDBWRAP_ResetFinalize(dbConId, MFS_GET_ALL_VFILE_TEMPORARY);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId, resetSysStatus, "MFSDBWRAP_ResetFinalize MFS_GET_ALL_VFILE_TEMPORARY");
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

    XDEBUG_TRACE1_1("exit: mfsStatus=%d", mfsStatus);

    return(mfsStatus);

}


#ifdef CUNIT_METADATA_MOCKS
/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_DumpDb(MFS_STORAGE_DB_CONTEXT_ID         dbConId)
{
    SYSTEM_STATUS           sysStatus = DBENGINE_API_STATUS_OK;
    MFS_STATUS              mfsStatus = MFS_STATUS_OK;
    SYSTEM_STATUS           resetSysStatus;
    DBENGINE_API_Stmt       *pStmt = NULL;
    DBENGINE_API_Stmt       *pStmt2 = NULL;
    DBENGINE_API_Stmt       *pStmt3 = NULL;
    MFS_STORAGE_SHREC_DATA  shrecData;
    MFS_STORAGE_VFILE_DATA  vfileData;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_DumpDb");

    XDEBUG_TRACE1_0("start:");

    if (mfsStatus == MFS_STATUS_OK)
    {
        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_GET_ALL_SHRECS_DATA) ;
        CHECK_IF_NULL(pStmt, "pStmt MFS_GET_ALL_SHRECS_DATA", mfsStatus);
    }

    /* get each shrec one by one, for each shrec get vfiles */
    if (mfsStatus == MFS_STATUS_OK)
    {
        /* Execute the SQL statement */
        sysStatus = DBENGINE_API_Step(pStmt);
        if (sysStatus == DBENGINE_API_STATUS_DONE)
        {
            XDEBUG_TRACE1_0("There are no shrecs in the DB");
        }
        if (sysStatus == DBENGINE_API_STATUS_ROW)
        {
            sysStatus = MFS_STORAGE_PrintShrecDataHeader();
            if(!SYSTEM_STATUS_IS_OK(sysStatus))
            {
                mfsStatus = MFS_STATUS_ERROR;
            }
        }
        while ((sysStatus == DBENGINE_API_STATUS_ROW)&& (mfsStatus == MFS_STATUS_OK))
        {
            mfsStatus = MFSDBWRAP_GetShrecDataFromSqlResult(dbConId, &shrecData, pStmt);
            if (mfsStatus == MFS_STATUS_OK)
            {
                sysStatus = MFS_STORAGE_PrintShrecData(&shrecData);
                if(!SYSTEM_STATUS_IS_OK(sysStatus))
                {
                    mfsStatus = MFS_STATUS_ERROR;
                }
            }
            if (mfsStatus == MFS_STATUS_OK)
            {
                /* get all vfiles on this shrec */
                /* Get the previously prepared SQL statement */
                pStmt2 = MFSDBWRAP_GetPrepared(dbConId, MFS_GET_VFILE_DATA_OF_SHREC) ;
                CHECK_IF_NULL(
                    pStmt2,
                    "pStmt2 MFS_GET_VFILE_DATA_OF_SHREC",
                    mfsStatus
                    );
            }
            if (mfsStatus == MFS_STATUS_OK)
            {
                /* Bind the parameters */
                MFS_DBENGINE_API_BindInt(pStmt2,1,shrecData.shrecId, dbConId, "DBENGINE_API_BindInt shrecData.shrecId");
            }
            /* Execute SQL query*/
            if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
            {
                /* get one row at a time */
                /* Execute the SQL statement */
                sysStatus = DBENGINE_API_Step(pStmt2);
                while ((sysStatus == DBENGINE_API_STATUS_ROW) &&    (mfsStatus == MFS_STATUS_OK))
                {
                    mfsStatus = MFSDBWRAP_GetVfileDataFromSqlResult(dbConId, &vfileData, pStmt2);
                    if (mfsStatus == MFS_STATUS_OK)
                    {
                        sysStatus = MFS_STORAGE_PrintVfileData(&vfileData);
                        if(!SYSTEM_STATUS_IS_OK(sysStatus))
                        {
                            mfsStatus = MFS_STATUS_ERROR;
                        }
                    }
                    if (mfsStatus == MFS_STATUS_OK)
                    {
                        /* get next vfile of this shrec*/
                        sysStatus = DBENGINE_API_Step(pStmt2);
                    }
                }/* while */
            }

            /* get next row of shrec table */
            sysStatus = DBENGINE_API_Step(pStmt);

        }/*while*/

        /* Now printed all shrecs and their related vfiles have been printed */
        /* Print now vfiles without shrec */
        if (mfsStatus == MFS_STATUS_OK)
        {
            /* Get the previously prepared SQL statement */
            pStmt3 = MFSDBWRAP_GetPrepared(dbConId, MFS_GET_VFILES_WITHOUT_SHREC) ;
            CHECK_IF_NULL(pStmt3,
                "pStmt MFS_GET_VFILES_WITHOUT_SHREC",
                mfsStatus);
        }
        if (mfsStatus == MFS_STATUS_OK)
        {
            /* Execute the SQL statement */
            sysStatus = DBENGINE_API_Step(pStmt3);
            if (sysStatus == DBENGINE_API_STATUS_ROW)
            {
                XDEBUG_TRACE1_0("The following vfiles do not have their shrec in the DB");
            }
            while (sysStatus == DBENGINE_API_STATUS_ROW)
            {
                /* each row here is a vfile without a shrec! */
                mfsStatus = MFSDBWRAP_GetVfileDataFromSqlResult(dbConId, &vfileData, pStmt3);
                if (mfsStatus == MFS_STATUS_OK)
                {
                    sysStatus = MFS_STORAGE_PrintVfileData(&vfileData);
                    if(!SYSTEM_STATUS_IS_OK(sysStatus))
                    {
                        mfsStatus = MFS_STATUS_ERROR;
                    }
                }
                if (mfsStatus == MFS_STATUS_OK)
                {
                    /* get next vfile of this shrec*/
                    sysStatus = DBENGINE_API_Step(pStmt3);
                }
            }
        }
    }

    /* Reset the statement so the END_TRANSACTION later will work */
    if (pStmt != NULL)
    {
        resetSysStatus = MFSDBWRAP_ResetFinalize(dbConId, MFS_GET_ALL_SHRECS_DATA);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId, resetSysStatus, "MFSDBWRAP_ResetFinalize MFS_GET_ALL_SHRECS_DATA");
    }

    /* Reset the statement so the END_TRANSACTION later will work */
    if (pStmt2 != NULL)
    {
        resetSysStatus = MFSDBWRAP_ResetFinalize(dbConId, MFS_GET_VFILE_DATA_OF_SHREC);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId, resetSysStatus, "MFSDBWRAP_ResetFinalize MFS_GET_VFILE_DATA_OF_SHREC");
    }

    /* Reset the statement so the END_TRANSACTION later will work */
    if (pStmt3 != NULL)
    {
        resetSysStatus = MFSDBWRAP_ResetFinalize(dbConId, MFS_GET_VFILES_WITHOUT_SHREC);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId, resetSysStatus, "MFSDBWRAP_ResetFinalize MFS_GET_VFILES_WITHOUT_SHREC");
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

    XDEBUG_TRACE1_1("exit: mfsStatus=%d", mfsStatus);
    return(mfsStatus) ;
}
#endif

/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_BeginDBTransaction(MFS_STORAGE_DB_CONTEXT_ID  dbConId, bool isInternal)
{
    MFS_STATUS              mfsStatus = MFS_STATUS_OK;
    MFS_DB_CONTEXT         *pContext = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_BeginDBTransaction");
    XDEBUG_TRACE1_2("start for dbConId = %d, isInternal=%d", dbConId, isInternal);

    mfsStatus = MFSDBWRAP_GetDbContext(dbConId, &pContext);

    if (mfsStatus == MFS_STATUS_OK)
    {
        /* The function BeginTransacation updates inExternalTransaction to true */
        mfsStatus = MFSDBWRAP_BeginTransaction(dbConId, pContext, isInternal);
    }

    return (mfsStatus);
}

/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_EndDBTransaction(MFS_STORAGE_DB_CONTEXT_ID  dbConId, bool isInternal)
{
    MFS_STATUS              mfsStatus = MFS_STATUS_OK;
    MFS_DB_CONTEXT         *pContext = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_EndDBTransaction");
    XDEBUG_TRACE1_2("start for dbConId=%d, isInternal=%d", dbConId, isInternal);

    mfsStatus = MFSDBWRAP_GetDbContext(dbConId, &pContext);

    if (mfsStatus == MFS_STATUS_OK)
    {
        /* The function BeginTransacation updates inExternalTransaction to false */
        mfsStatus = MFSDBWRAP_EndTransaction(dbConId, pContext, isInternal);
    }

    return (mfsStatus);
}

MFS_STATUS MFS_STORAGE_WRAPPER_RollbackDBTransaction(MFS_STORAGE_DB_CONTEXT_ID  dbConId, bool isInternal)
{
    MFS_STATUS              mfsStatus = MFS_STATUS_OK;
    MFS_DB_CONTEXT         *pContext = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_RollbackDBTransaction");
    XDEBUG_TRACE1_2("start for dbConId=%d, isInternal=%d", dbConId, isInternal);

    mfsStatus = MFSDBWRAP_GetDbContext(dbConId, &pContext);

    if (mfsStatus == MFS_STATUS_OK)
    {
        /* The function BeginTransacation updates inExternalTransaction to false */
        MFSDBWRAP_RollbackTransaction(dbConId, pContext, isInternal);
    }

    return (mfsStatus);
}


/*----------------------------------------------------------------------------*\
mfs_storage_wrapper.c local functions
\*----------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
/**   @brief The function return the db context of the thread which
             is calling. If there is no context for this thread

      @param[in] dbConId - The context ID. Currently this is the index in the
                           contexts array.
      @param[out] ppContext - the context of the thread

      @return MFS_STATUS_OK on success
      @return MFS_STATUS_ERROR when error occurs
 */
/*---------------------------------------------------------------------------*/
static MFS_STATUS MFSDBWRAP_GetDbContext(MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                         MFS_DB_CONTEXT                     **ppContext)
{
    MFS_STATUS                  mfsStatus = MFS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFSDBWRAP_GetDbContext");
    XDEBUG_TRACE2_1("start: dbConId=%d", dbConId);


    /* the dbConId is the index into the db context array,
       so we can directly access it.
       First check that the context is really in use.
       If not this is a bug.
    */
    if (db_contexts_array[dbConId].bInUse == XFALSE)
    {
        XDEBUG_ERR2_0("No free slots for contextes.  Returning the first one");
        mfsStatus = MFS_STATUS_ERROR;
    }
    else
    {
        *ppContext = &db_contexts_array[dbConId];
    }

    return mfsStatus;
}

/*---------------------------------------------------------------------------*/
/**   @brief The function initializes and returns a new context for
             the thread which is calling. The first free context in the array
             is initialized and returned.
             If there is already a context for the thread, the function will
             return it but it should not occur.

      @param[out] ppContext - the new context
      @param[out] pDbConId - the context ID

      @return MFS_STATUS_OK on success
      @return MFS_STATUS_ERROR when error occurs
 */
/*---------------------------------------------------------------------------*/
static MFS_STATUS MFSDBWRAP_InitDbContext (SYSTEMCOMMON_DEVICE_HANDLE            deviceHandle,
                                           MFS_DB_CONTEXT                       **ppContext,
                                           MFS_STORAGE_DB_CONTEXT_ID             *pDbConId)
{
    MFS_STATUS                  mfsStatus = MFS_STATUS_OK;
    SYSTEM_STATUS               sysStatus = DBENGINE_API_STATUS_OK;
    size_t                      bufferSize = MFS_MAX_DB_PATH_LENGTH;
    XBOOL                       isFound = XFALSE;
    int                         i;
    MFS_DB_CONTEXT              *pContext;

    XDEBUG_DEFINE_FUNC_INFO("MFSDBWRAP_InitDbContext");
    XDEBUG_TRACE1_0("start:");

    /* Find an unused context in the array */
    for (i=0; (i < MFS_MAX_DISK_ACTIVATED) && (isFound == XFALSE); i++)
    {
        pContext = &db_contexts_array[i];
        if(pContext->bInUse == XFALSE)
        {
            *ppContext = pContext;
            *pDbConId = i;
            isFound = XTRUE;
        }
    }
    if (isFound == XFALSE)
    {
        XDEBUG_ERR2_0("No free slots for contexts !");
        mfsStatus = MFS_STATUS_ERROR;
    }


    /*RONNI - TBD - move the "DATA" from hard coded into config file */
    if (mfsStatus == MFS_STATUS_OK)
    {
        /* Get the file path */
        sysStatus = MFS_DISKMAN_GetMountPoint(deviceHandle, (uint8_t *)MFS_DEFAULT_DATA_PARTITION, (uint8_t *)mountPoint, bufferSize);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_DISKMAN_GetMountPoint for DATA partition failed. devHandle=%d", deviceHandle);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus) && (mfsStatus == MFS_STATUS_OK))
    {
        /* if zapper check sub dir "/mfs" exists and create it if not */
        if (MFS_DISKMAN_GetIsZapper() && (SYSTEMCOMMON_DEVICE_HANDLE_INVALID == deviceHandle))
        {
            XBOOL dir_exist = XFALSE;
            sysStatus = MFSUTIL_IsDirExist((XCHAR*)mountPoint, &dir_exist);

            if (SYSTEM_STATUS_IS_OK(sysStatus) && (XFALSE == dir_exist))
            {
                if (XTVFS_SUCCEED != XTVFS_MkDir((char*)mountPoint))
                {
                    XDEBUG_ERR2_1("failed to create the directory with path: %s", mountPoint);
                    mfsStatus = MFS_STATUS_ERROR;
                }
            }
        }

        /* Note that if the file does not exist then DBENGINE creates it */
        /* sqlite knows how to take care of the direction of the slash/backslash */
#ifndef FUSION_PVR_PLAYBACK_SUPPORT
        (void) snprintf(pContext->mfsDbPath, sizeof(pContext->mfsDbPath), "%s/%s", (char *)mountPoint, MFS_DATABASE_FILE);
#else
        (void) snprintf(pContext->mfsDbPath, sizeof(pContext->mfsDbPath), "xfs://%s", MFS_DATABASE_FILE);
#endif /* FUSION_PVR_PLAYBACK_SUPPORT */

        /*RONNI - TBD - move the "mfs.db" from hard coded into config file */
        XDEBUG_TRACE1_1("Opening database file %s",pContext->mfsDbPath);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus) && (mfsStatus == MFS_STATUS_OK))
    {
        sysStatus = DBENGINE_API_Open(pContext->mfsDbPath,&(pContext->mfs_db));

        if(!SYSTEM_STATUS_IS_OK(sysStatus))
        {
            XDEBUG_ERR2_1("DBENGINE_API_Open returned status: %#x", sysStatus);
        }
        else
        {
#ifndef FUSION_PVR_PLAYBACK_SUPPORT
            /* Set the DBEngine so that it will retry if a DB is locked. This has happened when Backups are enabled. */
            sysStatus = DBENGINE_API_SetBusyTimeout(pContext->mfs_db, MFS_15_SECOND_IN_MS);
            XDEBUG_IF_ERROR_1(sysStatus, "DBENGINE_API_SetBusyTimeout %#x", sysStatus);

            if(SYSTEM_STATUS_IS_OK(sysStatus))
            {
                /* Set the DBEngine to use the default busy handler. */
                sysStatus = DBENGINE_API_EnableBusyHandler(pContext->mfs_db);
                XDEBUG_IF_ERROR_1(sysStatus, "DBENGINE_API_EnableBusyHandler %#x", sysStatus);
            }

            if(SYSTEM_STATUS_IS_OK(sysStatus))
            {
                DBENGINE_API_BackupPolicy bk_policy;

                bk_policy.frequency = 0U;
                bk_policy.policy = MFS_STORAGE_getDBEngineBackupPolicy();

                if (bk_policy.policy != DBENGINE_API_BACKUP_POLICY_UNDEF)
                {
                    if (DBENGINE_API_STATUS_OK != DBENGINE_API_RegisterBackup(pContext->mfsDbPath,"DATA",bk_policy,0U,NULL))
                    {
                        XDEBUG_WARN1_1("DBENGINE_API_RegisterBackup failed for file %s", pContext->mfsDbPath);
                    }
                }
                else
                {
                    XDEBUG_TRACE1_0("No backup policy set");
                }
            }
#endif /* FUSION_PVR_PLAYBACK_SUPPORT */
        }
    }

    /* Create user defined function for determining overlap of hi/low */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        sysStatus = DBENGINE_API_Create_Function(
            pContext->mfs_db,
            "overlapHiLow",
            8,
            DBENGINE_API_ENCODING_UTF8,
            NULL,
            MFSDBWRAP_OverlapHiLowFunc,
            NULL,
            NULL);
        if(!SYSTEM_STATUS_IS_OK(sysStatus))
        {
            XDEBUG_ERR2_1("DBENGINE_API_Create_Function returned status: %#x", sysStatus);
        }
    }

    /* Finally, if all the context initialization is completed successfully,
       mark the context "in use"
     */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        pContext->bInUse = XTRUE;

#ifdef MFS_USE_SQLITE_PROFILER
        /* register a function for profiling */
        sqlite3_profile(pContext->mfs_db, sqlProfileCallback, NULL);
#endif
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus, mfsStatus);

    return(mfsStatus) ;
}

static MFS_STATUS MFSDBWRAP_ReleaseDbContext (MFS_STORAGE_DB_CONTEXT_ID             dbConId)
{
    MFS_STATUS                  mfsStatus = MFS_STATUS_OK;
    SYSTEM_STATUS               sysStatus = DBENGINE_API_STATUS_OK;
    MFS_DB_CONTEXT              *pContext;
    int                         i;

    XDEBUG_DEFINE_FUNC_INFO("MFSDBWRAP_InitDbContext");
    XDEBUG_TRACE1_0("start:");

    pContext = &db_contexts_array[dbConId];

    if(pContext->bInUse != XFALSE)
    {
    /* Finalize all the previously prepared statements
        for this context.*/
        for (i=0; i<(int)MFS_LAST_STATEMENT;i++)
        {
            if (pContext->mfs_prepared[i])
            {
                sysStatus = DBENGINE_API_Finalize(pContext->mfs_prepared[i]) ;
                if (!(SYSTEM_STATUS_IS_OK(sysStatus)))
                {
                    XDEBUG_ERR2_2("DBENGINE_API_Finalize mfs_prepared[%d] ""returned %#x",
                        i, sysStatus);
                }

                pContext->mfs_prepared[i] = NULL;
            }
        } /* for */

#ifndef FUSION_PVR_PLAYBACK_SUPPORT
        /* Unregister backup */
        {
            DBENGINE_API_BackupPolicy bk_policy;

            bk_policy.frequency = 0U;
            bk_policy.policy = MFS_STORAGE_getDBEngineBackupPolicy();

            /* You only need to call DBENGINE_API_UnregisterBackup() if you registered with
             * DBENGINE_API_BACKUP_POLICY_DISK_SPIN_DOWN or DBENGINE_API_BACKUP_POLICY_PERIODIC.
             * As we don't support DBENGINE_API_BACKUP_POLICY_PERIODIC so no need to check if that has been set. */
            if (bk_policy.policy == DBENGINE_API_BACKUP_POLICY_DISK_SPIN_DOWN)
            {
                if (DBENGINE_API_STATUS_OK != DBENGINE_API_UnregisterBackup(pContext->mfsDbPath,bk_policy))
                {
                    XDEBUG_WARN2_1("DBENGINE_API_UnregisterBackup failed for file %s", pContext->mfsDbPath);
                }
            }
        }
#endif /* FUSION_PVR_PLAYBACK_SUPPORT */

        /* Close the database anyway if the previous operations failed or succeeded. */
        sysStatus = DBENGINE_API_Close(pContext->mfs_db);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId, sysStatus, "DBENGINE_API_Close");

        pContext->bInUse = XFALSE;
    }

    else
    {
        XDEBUG_WARN1_1("No active DB context with dbConId=%d",dbConId);
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus, mfsStatus);
    return(mfsStatus) ;
}

/*---------------------------------------------------------------------------*/
/**   @brief Function to prepare SQL statements that can be prepared in
             advance.  These are statements from the array that don't have
             a '%' in them.

      @return MFS_STATUS_OK on success
      @return MFS_STATUS_ERROR when error occurs
 */
/*---------------------------------------------------------------------------*/
static MFS_STATUS MFSDBWRAP_PrepareStatements(MFS_STORAGE_DB_CONTEXT_ID             dbConId)
{
    SYSTEM_STATUS       sysStatus = DBENGINE_API_STATUS_OK;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    int                 i;
    MFS_DB_CONTEXT  *pContext = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MFSDBWRAP_PrepareStatements");

    XDEBUG_TRACE1_0("start:");

    mfsStatus = MFSDBWRAP_GetDbContext(dbConId, &pContext);

    for (i=1;
    ((i< (int)MFS_LAST_STATEMENT) &&  (SYSTEM_STATUS_IS_OK(sysStatus))
        &&  (pContext->mfs_prepared[i]==NULL));
    i++)
    {
        /* if the statement has '%' in it, it can't be prepared in advance */
        /* before use, a value must be put in it with sprintf, and this value
        is only known during runtime */
        if (strchr(mfsStatements[i],'%') == NULL)
        {
            sysStatus = DBENGINE_API_Prepare(
                pContext->mfs_db,
                mfsStatements[i],
                -1, /* numBytes in SQL; -1 = null_terminated*/
                &(pContext->mfs_prepared[i]),
                0) ;/* OUT: Pointer to unused part of zSql - N/A */
            if (!SYSTEM_STATUS_IS_OK(sysStatus))
            {
                char *pErrMsg;
                SYSTEM_STATUS tmpStatus;
                tmpStatus = DBENGINE_API_Errmsg(pContext->mfs_db, &pErrMsg);
                XDEBUG_IF_ERROR_0(tmpStatus, "DBENGINE_API_Errmsg failed");
                XDEBUG_ERR2_4("DBENGINE_API_Prepare (#%d) %s returned %#x: %s",
                    i, mfsStatements[i], sysStatus,pErrMsg ? pErrMsg : "none");
                MFS_DBENGINE_API_Free(pErrMsg);
            }
        }
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

    XDEBUG_TRACE1_1("exit: mfsStatus=%d", mfsStatus);
    return(mfsStatus) ;
}

/*---------------------------------------------------------------------------*/
/**   @brief Function to get a pointer to a previously prepared SQL query
                or to prepare it if it has not yet been prepared
      @param[in] dbConId - the db context id
      @param[in] statement_num - the number of the desired statement

      @return a pointer to the prepared statement on success,
      @return NULL when error occurs
 */
/*---------------------------------------------------------------------------*/
static DBENGINE_API_Stmt *MFSDBWRAP_GetPrepared(MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                                MFS_STATEMENT                        statement_num)
{
    SYSTEM_STATUS       sysStatus = DBENGINE_API_STATUS_OK;
    MFS_STATUS          mfsStatus;
    DBENGINE_API_Stmt   *pReturnStatement = NULL;
    MFS_DB_CONTEXT      *pContext = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MFSDBWRAP_GetPrepared");

    XDEBUG_TRACE2_0("start");

    if (statement_num < MFS_LAST_STATEMENT)
    {
        mfsStatus = MFSDBWRAP_GetDbContext(dbConId, &pContext);

        if (mfsStatus == MFS_STATUS_OK)
        {
            if (!(pContext->mfs_prepared[statement_num]))
            {
                sysStatus = DBENGINE_API_Prepare(
                    pContext->mfs_db,
                    mfsStatements[statement_num],
                    -1, /* numBytes in SQL string; -1 = null_terminated*/
                    &(pContext->mfs_prepared[statement_num]),
                    0) ;/* OUT: Pointer to unused portion of zSql - N/A */
                CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId, sysStatus, "DBENGINE_API_Prepare");
            }
            else
            {
                sysStatus = DBENGINE_API_Reset(pContext->mfs_prepared[statement_num]);
                CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId, sysStatus, "DBENGINE_API_Reset");
            }

            if (sysStatus != DBENGINE_API_STATUS_OK)
            {
                pReturnStatement = NULL;
                XDEBUG_ERR2_1("could not prepare sql statement %s", mfsStatements[statement_num]);
            }
            else
            {
                pReturnStatement = pContext->mfs_prepared[statement_num];
            }
        }
        else
        {
            XDEBUG_ERR2_0("MFSDBWRAP_GetDbContext failed");
        }
    }
    else
    {
        XDEBUG_ERR2_1("Invalid value passed in variable statement_num=%d",statement_num);

        mfsStatus = MFS_STATUS_ERROR;
    }

    XDEBUG_TRACE2_0("exit");
    return(pReturnStatement);
}

/*---------------------------------------------------------------------------*/
/**   @brief Prepare the statement according to the requestType
      @param[in] reqType - the request type for which to prepare the statement
      @param[out] pStrIndex - the index of the string in MFS_STATEMENT_STR
      @param[out] pStmtNum - the MFS_STATEMENT type

      @return a pointer to the prepared statement on success,
      @return NULL when error occurs
 */
/*---------------------------------------------------------------------------*/
static DBENGINE_API_Stmt *MFSDBWRAP_GetPreparedByRequestType(MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                                             MFS_STORAGE_REQUEST_TYPE  reqType,
                                                             MFS_STATEMENT_STRING_INDEX *pStrIndex,
                                                             MFS_STATEMENT *pStmtNum)
{
    DBENGINE_API_Stmt   *pStmt          = NULL;
    MFS_STATUS          mfsStatus       = MFS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFSDBWRAP_GetPreparedByRequestType");


    switch (reqType)
    {
    case MFS_STORAGE_REQUEST_TYPE_OVERLAP_VFILES:

        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_GET_NUM_OVERLAPPING_VFILES);
        CHECK_IF_NULL(pStmt,"pStmt MFS_GET_NUM_OVERLAPPING_VFILES",mfsStatus);

        *pStmtNum = MFS_GET_NUM_OVERLAPPING_VFILES;
        *pStrIndex = GET_NUM_OVERLAPPING_VFILES_STRING_INDEX;

        break;
    case MFS_STORAGE_REQUEST_TYPE_SHREC_VFILES:

        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_GET_NUM_SHREC_VFILES);
        CHECK_IF_NULL(pStmt,"pStmt MFS_GET_NUM_SHREC_VFILES",mfsStatus);

        *pStmtNum = MFS_GET_NUM_SHREC_VFILES;
        *pStrIndex = GET_NUM_SHREC_VFILES_STRING_INDEX;

        break;
    case MFS_STORAGE_REQUEST_TYPE_SHREC_SEGMENTS:

        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_GET_NUM_SEGMENTS_OF_SHREC);
        CHECK_IF_NULL(pStmt,"pStmt MFS_GET_NUM_SEGMENTS_OF_SHREC",mfsStatus);

        *pStmtNum = MFS_GET_NUM_SEGMENTS_OF_SHREC;
        *pStrIndex = GET_NUM_SEGMENTS_OF_SHREC_STRING_INDEX;

        break;
    case MFS_STORAGE_REQUEST_TYPE_ALL_SHRECS:

        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_GET_NUM_ALL_SHREC);
        CHECK_IF_NULL(pStmt,"pStmt MFS_GET_NUM_ALL_SHREC",mfsStatus);

        *pStmtNum = MFS_GET_NUM_ALL_SHREC;
        *pStrIndex = GET_NUM_ALL_SHREC_STRING_INDEX;

        break;
    case MFS_STORAGE_REQUEST_TYPE_ALL_VFILES:

        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_GET_NUM_ALL_VFILES);
        CHECK_IF_NULL(pStmt,"pStmt MFS_GET_NUM_ALL_VFILES",mfsStatus);

        *pStmtNum = MFS_GET_NUM_ALL_VFILES;
        *pStrIndex = GET_NUM_ALL_VFILES_STRING_INDEX;

        break;
    case MFS_STORAGE_REQUEST_TYPE_TEMP_VFILES:

        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_GET_NUM_VFILE_TEMPORARY);
        CHECK_IF_NULL(pStmt,"pStmt MFS_GET_NUM_VFILE_TEMPORARY",mfsStatus);

        *pStmtNum = MFS_GET_NUM_VFILE_TEMPORARY;
        *pStrIndex = GET_NUM_VFILE_TEMPORARY_STRING_INDEX;

        break;
    case MFS_STORAGE_REQUEST_TYPE_SHRECS_TO_DELETE:

        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_GET_NUM_SHRECS_TO_BE_DELETED);
        CHECK_IF_NULL(pStmt,"pStmt MFS_GET_NUM_SHRECS_TO_BE_DELETED",mfsStatus);

        *pStmtNum = MFS_GET_NUM_SHRECS_TO_BE_DELETED;
        *pStrIndex = GET_NUM_SHRECS_TO_BE_DELETED_STRING_INDEX;

        break;
    default:
        XDEBUG_ERR2_1(" wrong request type: reqType=%d", reqType);
        pStmt = NULL;
        *pStmtNum = MFS_LAST_STATEMENT;
        *pStrIndex = UNKNOWN_STATEMENT_STRING_INDEX;
        break;
    }

    return pStmt;
}


/*---------------------------------------------------------------------------*/
/**   @brief Reset or Finalize the prepared statement according to the type.
      @param[in] statement_num - the MFS_STATEMENT

      @return A SYSTEM_STATUS value
      @retval DBENGINE_API_STATUS_OK on success
      @retval DBENGINE_API_STATUS_ERROR when error occurs
 */
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS MFSDBWRAP_ResetFinalize(MFS_STORAGE_DB_CONTEXT_ID      dbConId,
                                             MFS_STATEMENT                  statement_num)
{
    SYSTEM_STATUS       sysStatus = DBENGINE_API_STATUS_ERROR;
    MFS_DB_CONTEXT      *pContext = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MFSDBWRAP_ResetFinalize");

    if ((MFS_STATUS_OK == MFSDBWRAP_GetDbContext(dbConId, &pContext)) &&
        (statement_num < MFS_LAST_STATEMENT))
    {
        if (NULL != pContext->mfs_prepared[statement_num])
        {
            /* if statement is flagged to be finalized after use */
            if (0U != (MFS_STMT_FLAG_FINALIZE_AFTER_USE & mfs_stmt_flags[statement_num]))
            {
                sysStatus = DBENGINE_API_Finalize(pContext->mfs_prepared[statement_num]);
                CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId, sysStatus, "DBENGINE_API_Finalize");

                pContext->mfs_prepared[statement_num] = NULL;
            }
            else
            {
                sysStatus = DBENGINE_API_Reset(pContext->mfs_prepared[statement_num]);
                CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId, sysStatus, "DBENGINE_API_Reset");
            }
        }
    }

    XDEBUG_TRACE1_1("exit sysStatus=%#x", sysStatus);
    return (sysStatus);
}


/*---------------------------------------------------------------------------*/
/**   @brief Finalize prepared statements that are used mostly during startup.

      @return #MFS_STATUS_OK on success,
      @return #MFS_STATUS_ERROR when error occurs
 */
/*---------------------------------------------------------------------------*/
MFS_STATUS MFS_STORAGE_WRAPPER_FinalizeStartupStmts(void)
{
    SYSTEM_STATUS                   sysStatus = DBENGINE_API_STATUS_OK;
    MFS_DB_CONTEXT                  *pContext = NULL;
    MFS_STATUS                      mfsStatus = MFS_STATUS_OK;
    MFS_STORAGE_DB_CONTEXT_ID       dbConId;
    int i = 0;
    int j = 0;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_FinalizeStartupStmts");

    for (j=0; j<MFS_MAX_DISK_ACTIVATED; j++)
    {
        pContext = &db_contexts_array[j];
        /* The dbConId is the index into the db_contexts_array */
        dbConId = j;
        if(pContext->bInUse != XFALSE)
        {
            for (i=0; ((i<(int)MFS_LAST_STATEMENT) && SYSTEM_STATUS_IS_OK(sysStatus)); i++)
            {
                /* if statement is flagged to be finalized after startup */
                if (0U != (MFS_STMT_FLAG_FINALIZE_AFTER_STARTUP & mfs_stmt_flags[i]))
                {
                    /* Set the flag so it will be finalized after each use from now on */
                    mfs_stmt_flags[i] |= MFS_STMT_FLAG_FINALIZE_AFTER_USE;

                    if (NULL != (pContext->mfs_prepared[i]))
                    {
                        /* Finalize the prepared statement. */
                        sysStatus = DBENGINE_API_Finalize(pContext->mfs_prepared[i]);
                        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId, sysStatus, "DBENGINE_API_Finalize");

                        pContext->mfs_prepared[i] = NULL;
                    }
                }
            }
        }
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus, mfsStatus);
    XDEBUG_TRACE1_1("exit mfsStatus=%d", mfsStatus);
    return (mfsStatus);
}


/*---------------------------------------------------------------------------*/
/**   @brief function to begin a SQL transaction

      @return #STATUS_OK on success,
      @return #MFS_STATUS_ERROR when error occurs
 */
/*---------------------------------------------------------------------------*/
static MFS_STATUS MFSDBWRAP_BeginTransaction(MFS_STORAGE_DB_CONTEXT_ID       dbConId,
                                             MFS_DB_CONTEXT                 *pContext,
                                             bool                            isInternal)
{
    SYSTEM_STATUS       sysStatus = DBENGINE_API_STATUS_OK;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    DBENGINE_API_Stmt   *pStmt = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MFSDBWRAP_BeginTransaction");

    if (!(pContext->inTransaction))
    {
        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_BEGIN_TRANSACTION) ;
        CHECK_IF_NULL(pStmt,"pStmt MFS_BEGIN_TRANSACTION", mfsStatus);

        if (mfsStatus == MFS_STATUS_OK)
        {
            /* Execute the SQL statement */
            sysStatus = DBENGINE_API_Step(pStmt);
            CHECK_FOR_NOT_DONE_SYSTEM_STATUS(dbConId, sysStatus, "MFS_BEGIN_TRANSACTION");
        }

        if (SYSTEM_STATUS_IS_OK(sysStatus) && (mfsStatus == MFS_STATUS_OK))
        {
            pContext->inTransaction = 1;
            if(isInternal == false)
            {
                pContext->inExternalTransaction = true;
            }
        }
    }

    else if(pContext->inExternalTransaction == false)
    {
        XDEBUG_ERR2_2(" the context is already in a local transaction (isInternal=%d, inExternalTransaction=%d) !",
                isInternal,
                pContext->inExternalTransaction);

        mfsStatus = MFS_STATUS_ERROR;
    }
    else
    {
        XDEBUG_TRACE1_2(" the context is in an external transaction, no need for a local one (isInternal=%d, inExternalTransaction=%d) !",
                isInternal,
                pContext->inExternalTransaction);

        mfsStatus = MFS_STATUS_OK;
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

    XDEBUG_TRACE1_1("exit mfsStatus=%d", mfsStatus);
    return (mfsStatus);
}


/*---------------------------------------------------------------------------*/
/**   @brief function to end a SQL transaction

      @return #STATUS_OK on success,
      @return #MFS_STATUS_ERROR when error occurs
 */
/*---------------------------------------------------------------------------*/
static MFS_STATUS MFSDBWRAP_EndTransaction(MFS_STORAGE_DB_CONTEXT_ID       dbConId,
                                           MFS_DB_CONTEXT                   *pContext,
                                           bool                          isInternal)
{
    SYSTEM_STATUS       sysStatus = DBENGINE_API_STATUS_OK;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    DBENGINE_API_Stmt   *pStmt = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MFSDBWRAP_EndTransaction");

    XDEBUG_TRACE1_0("start ");

    if (pContext->inTransaction)
    {
        if( (isInternal == true) && (pContext->inExternalTransaction == true))
        {
            XDEBUG_TRACE1_2( "into external transaction. local one doesn't need to close it ! (isInternal/inExternal=%d/%d)",
                isInternal,
                pContext->inExternalTransaction);
        }

        else if ((isInternal == false) && (pContext->inExternalTransaction == false))
        {
            XDEBUG_ERR2_2( " can't close an external transaction which was not open ! (isInternal/inExternal=%d/%d)",
                isInternal,
                pContext->inExternalTransaction);

            mfsStatus = MFS_STATUS_ERROR;
        }

        else
        {
            /* Get the previously prepared SQL statement */
            pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_END_TRANSACTION) ;
            CHECK_IF_NULL(pStmt,"pStmt MFS_END_TRANSACTION", mfsStatus);

            if (mfsStatus == MFS_STATUS_OK)
            {
                /* Execute the SQL statement */
                sysStatus = DBENGINE_API_Step(pStmt);
                CHECK_FOR_NOT_DONE_SYSTEM_STATUS(dbConId, sysStatus, "MFS_END_TRANSACTION");
            }

            if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
            {
                pContext->inTransaction = 0;

                if(isInternal == false)
                {
                    pContext->inExternalTransaction = false;
                }
            }
        }
    }
    else
    {
        XDEBUG_ERR2_1(" the context isn't in a transaction (isInternal=%d)!",
            isInternal);
        mfsStatus = MFS_STATUS_ERROR;
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

    XDEBUG_TRACE1_1("exit mfsStatus=%d", mfsStatus);
    return (mfsStatus);
}


/*---------------------------------------------------------------------------*/
/**   @brief function to rollback a SQL transaction

      @return #STATUS_OK on success,
      @return #MFS_STATUS_ERROR when error occurs
 */
/*---------------------------------------------------------------------------*/
static void MFSDBWRAP_RollbackTransaction(MFS_STORAGE_DB_CONTEXT_ID       dbConId,
                                          MFS_DB_CONTEXT                    *pContext,
                                          bool                           isInternal)
{
    SYSTEM_STATUS       sysStatus = DBENGINE_API_STATUS_OK;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    DBENGINE_API_Stmt   *pStmt = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MFSDBWRAP_RollbackTransaction");

    XDEBUG_TRACE1_0("start");

    if (pContext->inTransaction)
    {
        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_ROLLBACK_TRANSACTION) ;
        CHECK_IF_NULL(pStmt,"pStmt MFS_ROLLBACK_TRANSACTION", mfsStatus);

        if (mfsStatus == MFS_STATUS_OK)
        {
            /* Execute the SQL statement */
            sysStatus = DBENGINE_API_Step(pStmt);
            CHECK_FOR_NOT_DONE_SYSTEM_STATUS(dbConId, sysStatus, "MFS_ROLLBACK_TRANSACTION");
        }

        if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
        {
            pContext->inTransaction = 0;
        }
    }
    else
    {
        XDEBUG_ERR2_0(" the context isn't in a transaction !");
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

    XDEBUG_WARN2_1("exit mfsStatus=%d", mfsStatus);
}

/*---------------------------------------------------------------------------*/
/**   @brief function to check if there is overlap given start and end
        with two numbers made up of high and low

        Overlap will be checked as follows:
        if start2 is between start1 and end1                    OR
        if end2 is between start1 and end1                      OR
        if start2 is before start1 and end2 is after end1

      @param[in] pContext - UNUSED
      @param[in] argc - the number of arguments passed to this function
      @param[in] argv - array of argc values passed to this function

      Will return 1 to the SQL query if there is overlap
        Will return 0 to the SQL query if there is no overlap
 */
/*---------------------------------------------------------------------------*/
static void MFSDBWRAP_OverlapHiLowFunc(
                             DBENGINE_API_DbContext *pContext,
                             int argc,
                             DBENGINE_API_Value **argv
                             )
{
    unsigned long   startHi1;
    unsigned long   startLow1;
    unsigned long   endHi1;
    unsigned long   endLow1;
    unsigned long   startHi2;
    unsigned long   startLow2;
    unsigned long   endHi2;
    unsigned long   endLow2;
    SYSTEM_STATUS   sysStatus;
    uint32_t        overlap;

    XDEBUG_DEFINE_FUNC_INFO("MFSDBWRAP_OverlapHiLowFunc");

    XDEBUG_TRACE1_0("start");
    overlap = 0U;

    if( argc==8)
    {
        /* Get all the values passed to this function into local variables */
        sysStatus = DBENGINE_API_GetIntValue(
            (argv[0]),
            (int32_t *)(&startHi1)
            );
        CHECK_FOR_NOT_OK_SYSTEM_STATUS_BY_MFSDB(pContext, sysStatus, "DBENGINE_API_GetIntValue");
        sysStatus = DBENGINE_API_GetIntValue(
            (argv[1]),
            (int32_t *)(&startLow1)
            );
        CHECK_FOR_NOT_OK_SYSTEM_STATUS_BY_MFSDB(pContext, sysStatus, "DBENGINE_API_GetIntValue");
        sysStatus = DBENGINE_API_GetIntValue(
            (argv[2]),
            (int32_t *)(&endHi1)
            );
        CHECK_FOR_NOT_OK_SYSTEM_STATUS_BY_MFSDB(pContext, sysStatus, "DBENGINE_API_GetIntValue");
        sysStatus = DBENGINE_API_GetIntValue(
            (argv[3]),
            (int32_t *)(&endLow1)
            );
        CHECK_FOR_NOT_OK_SYSTEM_STATUS_BY_MFSDB(pContext, sysStatus, "DBENGINE_API_GetIntValue");
        sysStatus = DBENGINE_API_GetIntValue(
            (argv[4]),
            (int32_t *)(&startHi2)
            );
        CHECK_FOR_NOT_OK_SYSTEM_STATUS_BY_MFSDB(pContext, sysStatus, "DBENGINE_API_GetIntValue");
        sysStatus = DBENGINE_API_GetIntValue(
            (argv[5]),
            (int32_t *)(&startLow2)
            );
        CHECK_FOR_NOT_OK_SYSTEM_STATUS_BY_MFSDB(pContext, sysStatus, "DBENGINE_API_GetIntValue");
        sysStatus = DBENGINE_API_GetIntValue(
            (argv[6]),
            (int32_t *)(&endHi2)
            );
        CHECK_FOR_NOT_OK_SYSTEM_STATUS_BY_MFSDB(pContext, sysStatus, "DBENGINE_API_GetIntValue");
        sysStatus = DBENGINE_API_GetIntValue(
            (argv[7]),
            (int32_t *)(&endLow2)
            );
        CHECK_FOR_NOT_OK_SYSTEM_STATUS_BY_MFSDB(pContext, sysStatus, "DBENGINE_API_GetIntValue");

        /* check if start2 is between start1 and end1 */
        if (    (   (startHi2 > startHi1)
            ||  (   (startHi2 == startHi1)
            &&  (startLow2 >= startLow1)
            )
            )
            &&  (   (startHi2 < endHi1)
            ||  (   (startHi2 == endHi1)
            &&  (startLow2 <= endLow1)
            )
            )
            )
        {
            overlap = 1U;
        }
        if (    (   (endHi2 > startHi1)
            ||  (   (endHi2 == startHi1)
            &&  (endLow2 >= startLow1)
            )
            )
            &&
            (   (endHi2 < endHi1)
            ||  (   (endHi2 == endHi1)
            &&  (endLow2 <= endLow1)
            )
            )
            )
        {
            overlap = 1U;
        }
        if (    (   (startHi2 < startHi1)
            ||  (   (startHi2 == startHi1)
            &&  (startLow2 <= startLow1)
            )
            )
            &&
            (   (endHi2 > endHi1)
            ||  (   (endHi2 == endHi1)
            &&  (endLow2 >= endLow1)
            )
            )
            )
        {
            overlap = 1U;
        }

        /* Set the result of this function */
        sysStatus = DBENGINE_API_SetIntResult(pContext, overlap);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS_BY_MFSDB(pContext, sysStatus, "DBENGINE_API_SetIntResult");
    }
    else
    {
        XDEBUG_ERR2_1("MFSDBWRAP_OverlapHiLowFunc got %d parameters, expecting 8",argc);
    }
    XDEBUG_TRACE1_0("exit");
}


/*---------------------------------------------------------------------------*/
/**   @brief function to perform all the GetColumn statements on an sql
        statement that has already been executed to get the shrecData

      @param[out] pShrecData - the resulting data from the sql statement
      @param[in] pStmt - prepared sql statement from which to get the resulting
                        data

  @return MFS_STATUS_OK on success
      @return MFS_STATUS_ERROR if error occurs
 */
/*---------------------------------------------------------------------------*/
static MFS_STATUS MFSDBWRAP_GetShrecDataFromSqlResult(MFS_STORAGE_DB_CONTEXT_ID          dbConId,
                                                      MFS_STORAGE_SHREC_DATA *pShrecData,
                                                      DBENGINE_API_Stmt *pStmt)
{
    SYSTEM_STATUS       sysStatus = DBENGINE_API_STATUS_OK;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    XLONG               high;
    XULONG              low;
    char                *pShrecPath = NULL;
    int                 currentColumn;

    XDEBUG_DEFINE_FUNC_INFO("MFSDBWRAP_GetShrecDataFromSqlResult");

    XDEBUG_TRACE1_0("start");
    currentColumn = 0;

    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_ColumnInt(pStmt,currentColumn++, (int32_t *)&pShrecData->shrecId, dbConId, "DBENGINE_API_ColumnInt shrecId");
    }

    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_ColumnInt(pStmt, currentColumn++,(int32_t *)&high, dbConId, "DBENGINE_API_ColumnInt shrecMdiEndTimeHigh");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_ColumnInt(pStmt, currentColumn++,(int32_t *)&low, dbConId, "DBENGINE_API_ColumnInt shrecMdiEndTimeLow");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        /* Convert back to XI64*/
        XI64SetLong(&(pShrecData->shrecMdiEndTime), high, low);
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_ColumnInt(pStmt, currentColumn++,(int32_t *)&high, dbConId, "DBENGINE_API_ColumnInt shrecMdiEndBytesHigh");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_ColumnInt(pStmt, currentColumn++,(int32_t *)&low, dbConId, "DBENGINE_API_ColumnInt shrecMdiEndBytesLow");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        /* Convert back to XI64*/
        XI64SetLong(&(pShrecData->shrecMdiEndBytes), high, low);
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        sysStatus = DBENGINE_API_ColumnText(pStmt,currentColumn++, &pShrecPath);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId, sysStatus, "DBENGINE_API_ColumnText pfilePath");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK) && pShrecPath)
    {
        strcpy((char *)(pShrecData->pfilePath), pShrecPath);
        MFS_DBENGINE_API_Free(pShrecPath);
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_ColumnInt(pStmt,currentColumn++, (int32_t *)&pShrecData->shrecStatus, dbConId, "DBENGINE_API_ColumnInt shrecStatus");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_ColumnInt(pStmt,currentColumn++, (int32_t *)&pShrecData->shrecType, dbConId, "DBENGINE_API_ColumnInt shrecType");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_ColumnInt(pStmt,currentColumn++, (int32_t *)&pShrecData->isGCNeeded, dbConId, "DBENGINE_API_ColumnInt isGcNeeded");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_ColumnInt(pStmt,currentColumn++, (int32_t *)&pShrecData->acqStatus, dbConId, "DBENGINE_API_ColumnInt acqStatus");
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

    XDEBUG_TRACE2_1("exit mfsStatus=%d", mfsStatus);
    return(mfsStatus) ;
}


/*---------------------------------------------------------------------------*/
/**   @brief function to perform all the GetColumn statements on an sql
        statement that has already been executed to get the vfileData

      @param[out] pVFileData - the resulting data from the sql statement
      @param[in] pStmt - prepared sql statement from which to get the resulting
                        data

  @return MFS_STATUS_OK on success
      @return MFS_STATUS_ERROR if error occurs
 */
/*---------------------------------------------------------------------------*/
static MFS_STATUS MFSDBWRAP_GetVfileDataFromSqlResult(MFS_STORAGE_DB_CONTEXT_ID          dbConId,
                                                      MFS_STORAGE_VFILE_DATA *pVFileData,
                                                      DBENGINE_API_Stmt *pStmt)
{
    SYSTEM_STATUS       sysStatus = DBENGINE_API_STATUS_OK;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    XLONG               high;
    XULONG              low;
    int                 currentColumn = 0;

    XDEBUG_DEFINE_FUNC_INFO("MFSDBWRAP_GetVfileDataFromSqlResult");

    XDEBUG_TRACE2_0("start");

    /* Get return values of SQL query */
    MFS_DBENGINE_API_ColumnInt(pStmt,currentColumn++, (int32_t *)&pVFileData->vfileId, dbConId, "DBENGINE_API_ColumnInt vfileId");
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_ColumnInt(pStmt, currentColumn++,(int32_t *)&pVFileData->vfileShrecId, dbConId, "DBENGINE_API_ColumnInt vfileShrecId");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_ColumnInt(pStmt, currentColumn++,(int32_t *)&high, dbConId, "DBENGINE_API_ColumnInt vfileMdiStartTimeHigh");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_ColumnInt(pStmt, currentColumn++,(int32_t *)&low, dbConId, "DBENGINE_API_ColumnInt vfileMdiStartTimeLow");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        /* Convert back to XI64*/
        XI64SetLong(&(pVFileData->vfileMdiStartTime), high, low);
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_ColumnInt(pStmt, currentColumn++,(int32_t *)&high, dbConId, "DBENGINE_API_ColumnInt vfileMdiEndTimeHigh");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_ColumnInt(pStmt, currentColumn++,(int32_t *)&low, dbConId, "DBENGINE_API_ColumnInt vfileMdiEndTimeLow");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        /* Convert back to XI64*/
        XI64SetLong(&(pVFileData->vfileMdiEndTime), high, low);
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_ColumnInt(pStmt, currentColumn++,(int32_t *)&high, dbConId, "DBENGINE_API_ColumnInt vfileMdiStartBytesHigh");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_ColumnInt(pStmt, currentColumn++,(int32_t *)&low, dbConId, "DBENGINE_API_ColumnInt vfileMdiStartBytesLow");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        /* Convert back to XI64*/
        XI64SetLong(&(pVFileData->vfileMdiStartBytes), high, low);
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_ColumnInt(pStmt, currentColumn++,(int32_t *)&high, dbConId, "DBENGINE_API_ColumnInt vfileMdiEndBytesHigh");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_ColumnInt(pStmt, currentColumn++,(int32_t *)&low, dbConId, "DBENGINE_API_ColumnInt vfileMdiEndBytesLow");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        /* Convert back to XI64*/
        XI64SetLong(&(pVFileData->vfileMdiEndBytes), high, low);
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_ColumnInt(pStmt, currentColumn++, (int32_t *)&pVFileData->isTemp, dbConId, "DBENGINE_API_ColumnInt isTemp");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_ColumnInt(pStmt, currentColumn++, (int32_t *)&pVFileData->vfileStatus, dbConId, "DBENGINE_API_ColumnInt vfileStatus");
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

    XDEBUG_TRACE1_1("exit mfsStatus=%d", mfsStatus);
    return(mfsStatus) ;
}

/*---------------------------------------------------------------------------*/
/**   @brief function to perform all the GetColumn statements on an sql
        statement that has already been executed to get the GCHistoryData

      @param[out] pGCHistoryData - the resulting data from the sql statement
      @param[in] pStmt - prepared sql statement from which to get the resulting
                        data

      @return MFS_STATUS_OK on success
      @return MFS_STATUS_ERROR if error occurs
 */
/*---------------------------------------------------------------------------*/
static MFS_STATUS MFSDBWRAP_GetGCHistoryDataFromSqlResult(MFS_STORAGE_DB_CONTEXT_ID          dbConId,
                                                          MFS_STORAGE_GC_HISTORY_DATA  *pGCHistoryData,
                                                          DBENGINE_API_Stmt            *pStmt)
{
    SYSTEM_STATUS       sysStatus = DBENGINE_API_STATUS_OK;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    XLONG               high;
    XULONG              low;
    int                 currentColumn = 0;

    XDEBUG_DEFINE_FUNC_INFO("MFSDBWRAP_GetGCHistoryDataFromSqlResult");

    XDEBUG_TRACE1_0("start");

    /* Get return values of SQL query */

    /* Get the shrecID value */
    MFS_DBENGINE_API_ColumnInt(pStmt,currentColumn++, (int32_t *)&pGCHistoryData->shrecId, dbConId, "DBENGINE_API_ColumnInt shrecId");

    /* Get the holeStartTime value */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_ColumnInt(pStmt, currentColumn++,(int32_t *)&high, dbConId, "DBENGINE_API_ColumnInt holeStartTimeHigh");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_ColumnInt(pStmt, currentColumn++,(int32_t *)&low, dbConId, "DBENGINE_API_ColumnInt holeStartTimeLow");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        /* Convert back to XI64*/
        XI64SetLong(&(pGCHistoryData->holeStartTime), high, low);
    }

    /* Get the holeStartBytes value */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_ColumnInt(pStmt, currentColumn++,(int32_t *)&high, dbConId, "DBENGINE_API_ColumnInt holeStartBytesHigh");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_ColumnInt(pStmt, currentColumn++,(int32_t *)&low, dbConId, "DBENGINE_API_ColumnInt holeStartBytesLow");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        /* Convert back to XI64*/
        XI64SetLong(&(pGCHistoryData->holeStartBytes), high, low);
    }

    /* Get the holeEndTime value */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_ColumnInt(pStmt, currentColumn++,(int32_t *)&high, dbConId, "DBENGINE_API_ColumnInt holeEndTimeHigh");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_ColumnInt(pStmt, currentColumn++,(int32_t *)&low, dbConId, "DBENGINE_API_ColumnInt holeEndTimeLow");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        /* Convert back to XI64*/
        XI64SetLong(&(pGCHistoryData->holeEndTime), high, low);
    }

    /* Get the holeEndBytes value */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_ColumnInt(pStmt, currentColumn++,(int32_t *)&high, dbConId, "DBENGINE_API_ColumnInt holeEndBytesHigh");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_ColumnInt(pStmt, currentColumn++,(int32_t *)&low, dbConId, "DBENGINE_API_ColumnInt holeEndBytesLow");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        /* Convert back to XI64*/
        XI64SetLong(&(pGCHistoryData->holeEndBytes), high, low);
    }


    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

    XDEBUG_TRACE1_1("exit mfsStatus=%d", mfsStatus);
    return(mfsStatus) ;
}

/*---------------------------------------------------------------------------*/
/**   @brief function to bind all the shrec data (except shrecId)

      @param[in] pShrecData - data to bind
      @param[in] pStmt - prepared sql statement to which to bind the data
      @param[in] startColumn - the column at which to start binding the data

  @return MFS_STATUS_OK on success
      @return MFS_STATUS_ERROR if error occurs
 */
/*---------------------------------------------------------------------------*/
static MFS_STATUS MFSDBWRAP_BindShrecData(MFS_STORAGE_DB_CONTEXT_ID          dbConId,
                                          const MFS_STORAGE_SHREC_DATA  *pShrecData,
                                          DBENGINE_API_Stmt             *pStmt,
                                          int                               startColumn)
{
    SYSTEM_STATUS       sysStatus = DBENGINE_API_STATUS_OK;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    XLONG                   high;
    XULONG                low;
    int                     currentColumn;

    XDEBUG_DEFINE_FUNC_INFO("MFSDBWRAP_BindShrecData");

    XDEBUG_TRACE1_0("start");

    currentColumn = startColumn;

    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        XI64GetLong(&(pShrecData->shrecMdiEndTime), &high, &low);

        MFS_DBENGINE_API_BindInt(pStmt,currentColumn++, (int )high, dbConId, "DBENGINE_API_BindInt shrecMdiEndTimeHigh");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_BindInt(pStmt,currentColumn++, (int )low, dbConId, "DBENGINE_API_BindInt shrecMdiEndTimeLow");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        XI64GetLong(&(pShrecData->shrecMdiEndBytes), &high, &low);

        MFS_DBENGINE_API_BindInt(pStmt,currentColumn++, (int )high, dbConId, "DBENGINE_API_BindInt shrecMdiEndBytesHigh");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_BindInt(pStmt,currentColumn++, (int )low, dbConId, "DBENGINE_API_BindInt shrecMdiEndBytesLow");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        sysStatus = DBENGINE_API_BindText(
            pStmt,
            currentColumn++,
            (char *)pShrecData->pfilePath,
            (int)strlen((char *)pShrecData->pfilePath)
            );
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId, sysStatus, "DBENGINE_API_BindText pfilePath");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_BindInt(pStmt,currentColumn++, (int )pShrecData->shrecStatus, dbConId, "DBENGINE_API_BindInt shrecStatus");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_BindInt(pStmt,currentColumn++, (int )pShrecData->shrecType, dbConId, "DBENGINE_API_BindInt shrecType");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_BindInt(pStmt,currentColumn++, (int )pShrecData->isGCNeeded, dbConId, "DBENGINE_API_BindInt isGcNeeded");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_BindInt(pStmt,currentColumn++, (int)pShrecData->acqStatus, dbConId, "DBENGINE_API_BindInt acqStatus");
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

    XDEBUG_TRACE1_1("exit mfsStatus=%d", mfsStatus);
    return(mfsStatus) ;
}


/*---------------------------------------------------------------------------*/
/**   @brief function to bind all the vfile data (except vfileId)

      @param[in] pVfileData - data to bind
      @param[in] pStmt - prepared sql statement to which to bind the data
      @param[in] startColumn - the column at which to start binding the data

      @return MFS_STATUS_OK on success
      @return MFS_STATUS_ERROR if error occurs
 */
/*---------------------------------------------------------------------------*/
static MFS_STATUS MFSDBWRAP_BindVfileData(MFS_STORAGE_DB_CONTEXT_ID          dbConId,
                                          const MFS_STORAGE_VFILE_DATA  *pVfileData,
                                          DBENGINE_API_Stmt             *pStmt,
                                          int                            startColumn)
{
    SYSTEM_STATUS       sysStatus = DBENGINE_API_STATUS_OK;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    XLONG               high;
    XULONG              low;
    int                 currentColumn;

    XDEBUG_DEFINE_FUNC_INFO("MFSDBWRAP_BindVfileData");

    XDEBUG_TRACE1_0("start");
    currentColumn = startColumn;

    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_BindInt(pStmt,currentColumn++, (int )pVfileData->vfileShrecId, dbConId,
            "DBENGINE_API_BindInt vfileShrecId");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        XI64GetLong(&(pVfileData->vfileMdiStartTime), &high, &low);

        MFS_DBENGINE_API_BindInt(pStmt,currentColumn++, (int )high, dbConId, "DBENGINE_API_BindInt vfileMdiStartTimeHigh");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_BindInt(pStmt,currentColumn++, (int )low, dbConId, "DBENGINE_API_BindInt vfileMdiStartTimeLow");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        XI64GetLong(&(pVfileData->vfileMdiEndTime), &high, &low);

        MFS_DBENGINE_API_BindInt(pStmt,currentColumn++, (int )high, dbConId, "DBENGINE_API_BindInt vfileMdiEndTimeHigh");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_BindInt(pStmt,currentColumn++, (int )low, dbConId, "DBENGINE_API_BindInt vfileMdiEndTimeLow");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        XI64GetLong(&(pVfileData->vfileMdiStartBytes), &high, &low);

        MFS_DBENGINE_API_BindInt(pStmt,currentColumn++, (int )high, dbConId, "DBENGINE_API_BindInt vfileMdiStartBytesHigh");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_BindInt(pStmt,currentColumn++, (int )low, dbConId, "DBENGINE_API_BindInt vfileMdiStartBytesLow");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        XI64GetLong(&(pVfileData->vfileMdiEndBytes), &high, &low);

        MFS_DBENGINE_API_BindInt(pStmt,currentColumn++, (int )high, dbConId, "DBENGINE_API_BindInt vfileMdiEndBytesHigh");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_BindInt(pStmt,currentColumn++, (int )low, dbConId, "DBENGINE_API_BindInt vfileMdiEndBytesLow");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_BindInt(pStmt,currentColumn++, (int )pVfileData->isTemp, dbConId,
            "DBENGINE_API_BindInt isTemp");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_BindInt(pStmt,currentColumn++, (int )pVfileData->vfileStatus, dbConId,
            "DBENGINE_API_BindInt vfileStatus");
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

    XDEBUG_TRACE1_1("exit mfsStatus=%d", mfsStatus);
    return(mfsStatus) ;
}

/*---------------------------------------------------------------------------*/
/**   @brief function to bind all the GC history data

      @param[in] pGCHistoryData - data to bind
      @param[in] pStmt - prepared sql statement to which to bind the data
      @param[in] startColumn - the column at which to start binding the data

      @return MFS_STATUS_OK on success
      @return MFS_STATUS_ERROR if error occurs
 */
/*---------------------------------------------------------------------------*/
static MFS_STATUS MFSDBWRAP_BindGCHistoryData(MFS_STORAGE_DB_CONTEXT_ID          dbConId,
                                              const MFS_STORAGE_GC_HISTORY_DATA *pGCHistoryData,
                                              DBENGINE_API_Stmt                 *pStmt,
                                              int                                startColumn)
{
    SYSTEM_STATUS       sysStatus = DBENGINE_API_STATUS_OK;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    XLONG               high;
    XULONG              low;
    int                 currentColumn;

    XDEBUG_DEFINE_FUNC_INFO("MFSDBWRAP_BindGCHistoryData");

    XDEBUG_TRACE1_0("start");
    currentColumn = startColumn;

    /* bind shrecId */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_BindInt(pStmt,currentColumn++, (int )pGCHistoryData->shrecId, dbConId,
            "DBENGINE_API_BindInt shrecId");
    }
    /* bind holeStartTime */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        XI64GetLong(&(pGCHistoryData->holeStartTime), &high, &low);

        MFS_DBENGINE_API_BindInt(pStmt,currentColumn++, (int )high, dbConId, "DBENGINE_API_BindInt holeStartTimeHigh");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_BindInt(pStmt,currentColumn++, (int )low, dbConId, "DBENGINE_API_BindInt holeStartTimeLow");
    }

    /* bind holeStartBytes */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        XI64GetLong(&(pGCHistoryData->holeStartBytes), &high, &low);

        MFS_DBENGINE_API_BindInt(pStmt,currentColumn++, (int )high, dbConId, "DBENGINE_API_BindInt holeStartBytesHigh");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_BindInt(pStmt,currentColumn++, (int )low, dbConId, "DBENGINE_API_BindInt holeStartBytesLow");
    }

    /* bind holeEndTime */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        XI64GetLong(&(pGCHistoryData->holeEndTime), &high, &low);

        MFS_DBENGINE_API_BindInt(pStmt,currentColumn++, (int )high, dbConId, "DBENGINE_API_BindInt holeEndTimeHigh");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_BindInt(pStmt,currentColumn++, (int )low, dbConId, "DBENGINE_API_BindInt holeEndTimeLow");
    }

    /* bind holeEndBytes */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        XI64GetLong(&(pGCHistoryData->holeEndBytes), &high, &low);

        MFS_DBENGINE_API_BindInt(pStmt,currentColumn++, (int )high, dbConId, "DBENGINE_API_BindInt holeEndBytesHigh");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_BindInt(pStmt,currentColumn++, (int )low, dbConId, "DBENGINE_API_BindInt holeEndBytesLow");
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

    XDEBUG_TRACE1_1("exit mfsStatus=%d", mfsStatus);
    return(mfsStatus) ;
}

/*---------------------------------------------------------------------------*/
/**   @brief function to bind all the segment data

      @param[in] pShrecSegmentData - data to bind
      @param[in] pStmt - prepared sql statement to which to bind the data
      @param[in] startColumn - the column at which to start binding the data

      @return MFS_STATUS_OK on success
      @return MFS_STATUS_ERROR if error occurs
 */
/*---------------------------------------------------------------------------*/
static MFS_STATUS MFSDBWRAP_BindShrecSegmentData(MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                                 const MFS_STORAGE_SHREC_SEGMENT_DATA   *pShrecSegmentData,
                                                 DBENGINE_API_Stmt                      *pStmt,
                                                 int                                        startColumn)
{
    SYSTEM_STATUS       sysStatus = DBENGINE_API_STATUS_OK;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    XLONG               high;
    XULONG              low;
    int                 currentColumn;

    XDEBUG_DEFINE_FUNC_INFO("MFSDBWRAP_BindShrecSegmentData");

    XDEBUG_TRACE1_0("start");
    currentColumn = startColumn;

    /* bind segStartTime */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        XI64GetLong(&(pShrecSegmentData->segStartTime), &high, &low);

        MFS_DBENGINE_API_BindInt(pStmt,currentColumn++, (int )high, dbConId, "DBENGINE_API_BindInt segStartTimeHigh");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_BindInt(pStmt,currentColumn++, (int )low, dbConId, "DBENGINE_API_BindInt segStartTimeLow");
    }

    /* bind segStartBytes */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        XI64GetLong(&(pShrecSegmentData->segStartBytes), &high, &low);

        MFS_DBENGINE_API_BindInt(pStmt,currentColumn++, (int )high, dbConId, "DBENGINE_API_BindInt segStartBytesHigh");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_BindInt(pStmt,currentColumn++, (int )low, dbConId, "DBENGINE_API_BindInt segStartBytesLow");
    }

    /* bind segEndTime */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        XI64GetLong(&(pShrecSegmentData->segEndTime), &high, &low);

        MFS_DBENGINE_API_BindInt(pStmt,currentColumn++, (int )high, dbConId, "DBENGINE_API_BindInt segEndTimeHigh");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_BindInt(pStmt,currentColumn++, (int )low, dbConId, "DBENGINE_API_BindInt segEndTimeLow");
    }

    /* bind segEndBytes */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        XI64GetLong(&(pShrecSegmentData->segEndBytes), &high, &low);

        MFS_DBENGINE_API_BindInt(pStmt,currentColumn++, (int )high, dbConId, "DBENGINE_API_BindInt segEndBytesHigh");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_BindInt(pStmt,currentColumn++, (int )low, dbConId, "DBENGINE_API_BindInt segEndBytesLow");
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

    XDEBUG_TRACE1_1("exit mfsStatus=%d", mfsStatus);
    return(mfsStatus) ;
}

/*---------------------------------------------------------------------------*/
/**   @brief function to perform all the GetColumn statements on an sql
        statement that has already been executed to get the ShrecSegmentData

      @param[out] pShrecSegmentData - the resulting data from the sql statement
      @param[in] pStmt - prepared sql statement from which to get the resulting
                        data

      @return MFS_STATUS_OK on success
      @return MFS_STATUS_ERROR if error occurs
 */
/*---------------------------------------------------------------------------*/
static MFS_STATUS MFSDBWRAP_GetSegmentDataFromSqlResult(MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                                        MFS_STORAGE_SHREC_SEGMENT_DATA  *pShrecSegmentData,
                                                        DBENGINE_API_Stmt   *pStmt)
{

    SYSTEM_STATUS       sysStatus = DBENGINE_API_STATUS_OK;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    XLONG               high;
    XULONG              low;
    int                 currentColumn;

    XDEBUG_DEFINE_FUNC_INFO("MFSDBWRAP_GetSegmentDataFromSqlResult");

    XDEBUG_TRACE2_0("start");
    currentColumn = 0;


    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_ColumnInt(pStmt,currentColumn++, (int32_t *)&pShrecSegmentData->segmentId, dbConId, "DBENGINE_API_ColumnInt segmentId");
    }

    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_ColumnInt(pStmt,currentColumn++, (int32_t *)&pShrecSegmentData->segShrecId, dbConId, "DBENGINE_API_ColumnInt shrecId");
    }

    /* segStartTime */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_ColumnInt(pStmt, currentColumn++,(int32_t *)&high, dbConId, "DBENGINE_API_ColumnInt segStartTimeHigh");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_ColumnInt(pStmt, currentColumn++,(int32_t *)&low, dbConId, "DBENGINE_API_ColumnInt segStartTimeLow");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        /* Convert back to XI64*/
        XI64SetLong(&(pShrecSegmentData->segStartTime), high, low);
    }

    /* segStartBytes */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_ColumnInt(pStmt, currentColumn++,(int32_t *)&high, dbConId, "DBENGINE_API_ColumnInt segStartBytesHigh");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_ColumnInt(pStmt, currentColumn++,(int32_t *)&low, dbConId, "DBENGINE_API_ColumnInt segStartBytesLow");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        /* Convert back to XI64*/
        XI64SetLong(&(pShrecSegmentData->segStartBytes), high, low);
    }

    /* segEndTime */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_ColumnInt(pStmt, currentColumn++,(int32_t *)&high, dbConId, "DBENGINE_API_ColumnInt segEndTimeHigh");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_ColumnInt(pStmt, currentColumn++,(int32_t *)&low, dbConId, "DBENGINE_API_ColumnInt segEndTimeLow");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        /* Convert back to XI64*/
        XI64SetLong(&(pShrecSegmentData->segEndTime), high, low);
    }

    /* segEndBytes */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_ColumnInt(pStmt, currentColumn++,(int32_t *)&high, dbConId, "DBENGINE_API_ColumnInt segEndBytesHigh");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_ColumnInt(pStmt, currentColumn++,(int32_t *)&low, dbConId, "DBENGINE_API_ColumnInt segEndBytesLow");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        /* Convert back to XI64*/
        XI64SetLong(&(pShrecSegmentData->segEndBytes), high, low);
    }


    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

    XDEBUG_TRACE1_1("exit mfsStatus=%d", mfsStatus);
    return(mfsStatus) ;

}

#ifdef MFS_USE_SQLITE_PROFILER
/*---------------------------------------------------------------------------*/
/**   @brief callback function that is called by SQLITE after each call to
            Step which gives the duration of the sqlite execution of the
            function.

      @param[in] stam - unused
      @param[in] sqlString - the sql string for which the Step statement
                    was called and for which this function is getting the
                    duration of
      @param[in] milliSeconds - number of milliseconds the sqlite execution
                    of this sql statement took

      @return MFS_STATUS_OK on success
      @return MFS_STATUS_ERROR if error occurs
 */
/*---------------------------------------------------------------------------*/
static void sqlProfileCallback(
                               void*            stam,
                               const char*      sqlString,
                               unsigned long    milliSeconds
                               )
{
    XDEBUG_DEFINE_FUNC_INFO("sqlProfileCallback");

    /* just print out the info */
    XDEBUG_TRACE1_2("%lu milli for %s ",milliSeconds,sqlString);
}
#endif /*MFS_USE_SQLITE_PROFILER*/


/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_GetGCVfileList(MFS_STORAGE_DB_CONTEXT_ID     dbConId,
                                              MFS_STORAGE_ENTITY_ID         shrecId,
                                              int                           *numVfiles,
                                              MFS_GC_SEGMENT_INFO           *pVFileInfo)
{
    SYSTEM_STATUS           sysStatus = DBENGINE_API_STATUS_OK;
    MFS_STATUS              mfsStatus = MFS_STATUS_OK;
    SYSTEM_STATUS           resetSysStatus;
    DBENGINE_API_Stmt   *pStmt = NULL;
    XLONG                       high, low;
    int                         currentColumn;
    XI64                        startTime, endTime, startBytes, endBytes;
    int                         numVfilesFound = 0;
#ifdef MFS_XDEBUG
    MFS_HEX64                 buf1, buf2, buf3, buf4;
#endif

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_GetGCVfileList");

    CHECK_IF_NULL(numVfiles,"numVfiles",mfsStatus);
    if (mfsStatus == MFS_STATUS_OK)
    {
        CHECK_IF_NULL(pVFileInfo,"pVFileInfo",mfsStatus);
    }

    XDEBUG_TRACE1_2("start: shrecId=%#x, *numVfiles=%d",shrecId,*numVfiles);

    if (mfsStatus == MFS_STATUS_OK)
    {
        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_GET_GC_VFILES_LIST);
        CHECK_IF_NULL(pStmt, "pStmt MFS_GET_GC_VFILES_LIST", mfsStatus);
    }

    /* Bind the parameters */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_BindInt(pStmt,1,shrecId, dbConId, "DBENGINE_API_BindInt vfileId");
    }

    /* Execute SQL query*/
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        /* Get one row at a time */
        /* Execute the SQL statement */
        sysStatus = DBENGINE_API_Step(pStmt);
        while ((sysStatus == DBENGINE_API_STATUS_ROW) &&    (numVfilesFound<(*numVfiles)))
        {
            currentColumn = 0;
            if ((sysStatus == DBENGINE_API_STATUS_ROW) && (mfsStatus == MFS_STATUS_OK))
            {
                MFS_DBENGINE_API_ColumnInt(pStmt, currentColumn++,(int32_t *)&high, dbConId, "DBENGINE_API_ColumnInt vfileMdiStartTimeHigh");
            }
            if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
            {
                MFS_DBENGINE_API_ColumnInt(pStmt, currentColumn++,(int32_t *)&low, dbConId, "DBENGINE_API_ColumnInt vfileMdiStartTimeLow");
            }
            if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
            {
                /* Convert back to XI64*/
                XI64SetLong(&(startTime), high, (XULONG)low);
            }
            if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
            {
                MFS_DBENGINE_API_ColumnInt(pStmt, currentColumn++,(int32_t *)&high, dbConId, "DBENGINE_API_ColumnInt vfileMdiEndTimeHigh");
            }
            if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
            {
                MFS_DBENGINE_API_ColumnInt(pStmt, currentColumn++,(int32_t *)&low, dbConId, "DBENGINE_API_ColumnInt vfileMdiEndTimeLow");
            }
            if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
            {
                /* Convert back to XI64*/
                XI64SetLong(&(endTime), high, (XULONG)low);
            }
            if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
            {
                MFS_DBENGINE_API_ColumnInt(pStmt, currentColumn++,(int32_t *)&high, dbConId, "DBENGINE_API_ColumnInt vfileMdiStartBytesHigh");
            }
            if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
            {
                MFS_DBENGINE_API_ColumnInt(pStmt, currentColumn++,(int32_t *)&low, dbConId, "DBENGINE_API_ColumnInt vfileMdiStartBytesLow");
            }
            if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
            {
                /* Convert back to XI64*/
                XI64SetLong(&(startBytes), high, (XULONG)low);
            }
            if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
            {
                MFS_DBENGINE_API_ColumnInt(pStmt, currentColumn++,(int32_t *)&high, dbConId, "DBENGINE_API_ColumnInt vfileMdiEndBytesHigh");
            }
            if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
            {
                MFS_DBENGINE_API_ColumnInt(pStmt, currentColumn++,(int32_t *)&low, dbConId, "DBENGINE_API_ColumnInt vfileMdiEndBytesLow");
            }
            if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
            {
                /* Convert back to XI64*/
                XI64SetLong(&(endBytes), high, (XULONG)low);
            }
            if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
            {
                /* print out results */
                XDEBUG_TRACE1_4(
                    "Found new vfile. StartTime = %s, EndTime = %s, StartBytes = %s, EndBytes = %s",
                    MFS_UTIL_XI64ToChar(&startTime, buf1),
                    MFS_UTIL_XI64ToChar(&endTime, buf2),
                    MFS_UTIL_XI64ToChar(&startBytes, buf3),
                    MFS_UTIL_XI64ToChar(&endBytes, buf4));
            }
            if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
            {
                /* put results in array */
                pVFileInfo[numVfilesFound].startTime = startTime;
                pVFileInfo[numVfilesFound].endTime = endTime;
                pVFileInfo[numVfilesFound].startBytes = startBytes;
                pVFileInfo[numVfilesFound].endBytes = endBytes;
                numVfilesFound++;
            }
            /* Execute the SQL statement */
            sysStatus = DBENGINE_API_Step(pStmt);
        } /* while*/

          /* if we got here and
          (numOverlappingVfilesFound>=(*numOverlappingVfiles)))
          and the last step statement also retunred ROW,
          that means there are more overlapping vfiles but we didn't return them
        b/c there was no place allocated for them in the array */
        if ((numVfilesFound>=(*numVfiles)) && (sysStatus == DBENGINE_API_STATUS_ROW))
        {
            XDEBUG_ERR2_0("More vfiles were found but no place in array");
        }
    }

    *numVfiles = numVfilesFound;

    /* Reset the statement so the END_TRANSACTION later will work */
    if (pStmt != NULL)
    {
        resetSysStatus = MFSDBWRAP_ResetFinalize(dbConId,MFS_GET_GC_VFILES_LIST);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId,resetSysStatus, "MFSDBWRAP_ResetFinalize MFS_GET_GC_VFILES_LIST");
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

    XDEBUG_TRACE1_2("exit: mfsStatus=%d shrecId=%#x", mfsStatus, shrecId);
    return(mfsStatus) ;
}

/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_GetShrecsToCheck (MFS_STORAGE_DB_CONTEXT_ID      dbConId,
                                                 int                            numShrecToCheck,
                                                 MFS_STORAGE_SHREC_DATA        *pArrayShrecData)
{
    SYSTEM_STATUS           sysStatus = DBENGINE_API_STATUS_OK;
    MFS_STATUS              mfsStatus = MFS_STATUS_OK;
    SYSTEM_STATUS           resetSysStatus;
    DBENGINE_API_Stmt       *pStmt = NULL;
    int                     i = 0;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_GetShrecsToCheck");

    XDEBUG_TRACE1_0("start");

    pStmt       = NULL;

    if (mfsStatus == MFS_STATUS_OK)
    {
        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_GET_ALL_SHRECS_DATA) ;
        CHECK_IF_NULL(pStmt, "pStmt MFS_GET_ALL_SHRECS_DATA", mfsStatus);
    }

    XDEBUG_TRACE3_0(" finish to prepare the statement");

    /* get each shrec one by one, for each shrec get vfiles */
    if (mfsStatus == MFS_STATUS_OK)
    {
        /* Execute the SQL statement */
        sysStatus = DBENGINE_API_Step(pStmt);
        if (sysStatus == DBENGINE_API_STATUS_DONE)
        {
            XDEBUG_TRACE1_0("There is no shrec in the DB");
        }
        else if (sysStatus == DBENGINE_API_STATUS_ROW)
        {
            i=0;
            while (  (sysStatus == DBENGINE_API_STATUS_ROW)
                  && (mfsStatus == MFS_STATUS_OK)
                  && (i<numShrecToCheck))
            {
                mfsStatus = MFSDBWRAP_GetShrecDataFromSqlResult(dbConId, &pArrayShrecData[i], pStmt);
                if(mfsStatus != MFS_STATUS_OK)
                {
                    XDEBUG_ERR2_1("MFSDBWRAP_GetShrecDataFromSqlResult failed for shrec #%d!",
                        i);
                }

                /* get next row of shrec table */
                sysStatus = DBENGINE_API_Step(pStmt);
                XDEBUG_TRACE3_1(" row #%d finished", i);
                i++;
            }/*while*/

            if(   (sysStatus == DBENGINE_API_STATUS_ROW)
                && (i == numShrecToCheck))
            {
                XDEBUG_WARN1_2(" More shrecs than numShrecToCheck=%d (loop iteration = %d) !",
                        numShrecToCheck,
                        i);
            }
        }
        else
        {
            XDEBUG_ERR2_0("Execution of MFS_GET_ALL_SHRECS_DATA failed !");
            mfsStatus = MFS_STATUS_ERROR;
        }
    }

    XDEBUG_TRACE3_0(" finish to execute the statement");

    /* Reset the statement so the END_TRANSACTION later will work */
    if (pStmt != NULL)
    {
        resetSysStatus = MFSDBWRAP_ResetFinalize(dbConId,MFS_GET_ALL_SHRECS_DATA);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId,resetSysStatus, "MFSDBWRAP_ResetFinalize MFS_GET_ALL_SHRECS_DATA");
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

    XDEBUG_TRACE1_1("exit: mfsStatus=%d", mfsStatus);
    return(mfsStatus) ;
}

/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_GetShrecVfiles (MFS_STORAGE_DB_CONTEXT_ID  dbConId,
                                               MFS_STORAGE_ENTITY_ID      shrecId,
                                               int                        numShrecVfiles,
                                               MFS_STORAGE_VFILE_DATA     *pArrayVfileData,
                                               int                        *pActualNumShrecVfiles)
{
    SYSTEM_STATUS           sysStatus= DBENGINE_API_STATUS_OK;
    MFS_STATUS              mfsStatus= MFS_STATUS_OK;
    SYSTEM_STATUS           resetSysStatus;
    DBENGINE_API_Stmt       *pStmt = NULL;
    int                     i=0;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_GetShrecVfiles");

    XDEBUG_TRACE1_0("start:");

    *pActualNumShrecVfiles = 0;
    pStmt       = NULL;

    if (mfsStatus == MFS_STATUS_OK)
    {
        /* get all vfiles on this shrec */
        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_GET_VFILE_DATA_OF_SHREC) ;
        CHECK_IF_NULL(pStmt,
                      "pStmt MFS_GET_VFILE_DATA_OF_SHREC",
                      mfsStatus);
    }

    XDEBUG_TRACE3_0(" finished to prepare the statement");

    if (mfsStatus == MFS_STATUS_OK)
    {
        /* Bind the parameters */
        MFS_DBENGINE_API_BindInt(pStmt, 1, shrecId, dbConId, "DBENGINE_API_BindInt shrecId");
    }

    XDEBUG_TRACE3_0(" finished to bind the parameters");


    /* Execute SQL query*/
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        /* get one row at a time */
        /* Execute the SQL statement */
        sysStatus = DBENGINE_API_Step(pStmt);
        if (sysStatus == DBENGINE_API_STATUS_DONE)
        {
            XDEBUG_TRACE1_1("There is no vfile for the shrec shrecId=%#x",
                shrecId);
        }
        else if (sysStatus == DBENGINE_API_STATUS_ROW)
        {
            i=0;
            while (  (sysStatus == DBENGINE_API_STATUS_ROW)
                  && (mfsStatus == MFS_STATUS_OK)
                  && (i<numShrecVfiles))
            {
                mfsStatus = MFSDBWRAP_GetVfileDataFromSqlResult(dbConId, &pArrayVfileData[i], pStmt);

                if (mfsStatus != MFS_STATUS_OK)
                {
                    XDEBUG_ERR2_2("MFSDBWRAP_GetVfileDataFromSqlResult failed, shrecId=%#x, loop iteration=%d",
                        shrecId,
                        i);
                }
                else
                {
                    /* get next vfile of this shrec*/
                    sysStatus = DBENGINE_API_Step(pStmt);
                    XDEBUG_TRACE3_1(" finished row #%d", i);
                    i++;
                }
            }/* while */

            if(   (sysStatus == DBENGINE_API_STATUS_ROW)
                && (i == numShrecVfiles))
            {
                XDEBUG_TRACE1_2(" More shrec vfiles than numShrecVfiles=%d (loop iteration = %d) !",
                        numShrecVfiles,
                        i);

                /* more items than expected - need more memory for results */
                mfsStatus = MFS_STATUS_INSUFFICIENT_STORAGE;
            }

            *pActualNumShrecVfiles = i; /* store number of items retrieved */

        }
        else
        {
            XDEBUG_ERR2_1("Execution of MFS_GET_VFILE_DATA_OF_SHREC failed for shrecId=%#x!",
                shrecId);

            mfsStatus = MFS_STATUS_ERROR;
        }
    }

    XDEBUG_TRACE3_0(" finished to execute the statement");

     /* Reset the statement so the END_TRANSACTION later will work */
    if (pStmt != NULL)
    {
        resetSysStatus = MFSDBWRAP_ResetFinalize(dbConId,MFS_GET_VFILE_DATA_OF_SHREC);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId,resetSysStatus, "MFSDBWRAP_ResetFinalize MFS_GET_VFILE_DATA_OF_SHREC");
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

    XDEBUG_TRACE1_1("exit: mfsStatus=%d", mfsStatus);

    return(mfsStatus);
}


/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_GetNumShrecVfilesToTruncate(MFS_STORAGE_DB_CONTEXT_ID        dbConId,
                                                           MFS_STORAGE_ENTITY_ID            shrecId,
                                                           XI64                             shrecEndBytes,
                                                           int                             *pNumShrecVfiles)
{
    SYSTEM_STATUS           sysStatus= DBENGINE_API_STATUS_OK;
    MFS_STATUS              mfsStatus= MFS_STATUS_OK;
    SYSTEM_STATUS           resetSysStatus;
    DBENGINE_API_Stmt       *pStmt = NULL;
    int                     numShrecVfiles;
    XLONG                   shrecEndBytesHigh;
    XULONG                  shrecEndBytesLow;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_GetNumShrecVfilesToTruncate");


    pStmt       = NULL;
    numShrecVfiles = 0;

    XDEBUG_TRACE1_0("start");

    CHECK_IF_NULL(pNumShrecVfiles,"pNumShrecVfiles",mfsStatus);

    if (mfsStatus == MFS_STATUS_OK)
    {
        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_GET_NUM_VFILES_OF_SHREC_WHERE_VEND_GREATER_THAN_OFFSET) ;
        CHECK_IF_NULL(pStmt,
                      "pStmt MFS_GET_NUM_VFILES_OF_SHREC_WHERE_VEND_GREATER_THAN_OFFSET",
                      mfsStatus);
    }

    XDEBUG_TRACE3_0(" finished to prepare the statement");

     /* Bind parameters to SQL query*/
    if (mfsStatus == MFS_STATUS_OK)
    {
        MFS_DBENGINE_API_BindInt(pStmt,1, (int )shrecId, dbConId, "DBENGINE_API_BindInt shrecId");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        XI64GetLong(&shrecEndBytes, &shrecEndBytesHigh, &shrecEndBytesLow);
        MFS_DBENGINE_API_BindInt(pStmt,2, (int )shrecEndBytesHigh, dbConId, "DBENGINE_API_BindInt shrecEndBytesHigh");
    }

    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_BindInt(pStmt,3, (int )shrecEndBytesLow, dbConId, "DBENGINE_API_BindInt shrecEndBytesLow");
    }

    XDEBUG_TRACE3_0(" finished to bind the parameters");

    /* Execute SQL query*/
    if (mfsStatus == MFS_STATUS_OK)
    {
        sysStatus = DBENGINE_API_Step(pStmt);
        CHECK_FOR_NOT_ROW_SYSTEM_STATUS(dbConId, sysStatus, "MFS_GET_NUM_VFILES_OF_SHREC_WHERE_VEND_GREATER_THAN_OFFSET");
    }

    XDEBUG_TRACE3_0(" finished to execute the statement");

    if ((sysStatus == DBENGINE_API_STATUS_ROW) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_ColumnInt(pStmt, 0,(int32_t *)&numShrecVfiles, dbConId, "DBENGINE_API_ColumnInt MFS_GET_NUM_VFILES_OF_SHREC_WHERE_VEND_GREATER_THAN_OFFSET");
    }

    *pNumShrecVfiles = numShrecVfiles;

    XDEBUG_TRACE3_0(" got the num of vfiles");

    /* Reset the statement so the END_TRANSACTION later will work */
    if (pStmt != NULL)
    {
        resetSysStatus = MFSDBWRAP_ResetFinalize(dbConId,MFS_GET_NUM_VFILES_OF_SHREC_WHERE_VEND_GREATER_THAN_OFFSET);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId,resetSysStatus, "MFSDBWRAP_ResetFinalize MFS_GET_NUM_VFILES_OF_SHREC_WHERE_VEND_GREATER_THAN_OFFSET");
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

    XDEBUG_TRACE1_1("exit: mfsStatus=%d", mfsStatus);
    return(mfsStatus);
}

/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_GetShrecVfilesToTruncate(MFS_STORAGE_DB_CONTEXT_ID       dbConId,
                                                        MFS_STORAGE_ENTITY_ID           shrecId,
                                                        XI64                            shrecEndBytes,
                                                        int                             numShrecVfiles,
                                                        MFS_STORAGE_VFILE_DATA         *pArrayVfileData)
{
    SYSTEM_STATUS           sysStatus= DBENGINE_API_STATUS_OK;
    MFS_STATUS              mfsStatus= MFS_STATUS_OK;
    SYSTEM_STATUS           resetSysStatus;
    DBENGINE_API_Stmt       *pStmt = NULL;
    int                     i=0;
    XLONG                   shrecEndBytesHigh;
    XULONG                  shrecEndBytesLow;
#ifdef MFS_XDEBUG
    MFS_HEX64               buff;
#endif

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_GetShrecVfilesToTruncate");

    XDEBUG_TRACE1_0("start:");

    if (mfsStatus == MFS_STATUS_OK)
    {
        /* get all vfiles on this shrec */
        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_GET_VFILES_OF_SHREC_WHERE_VEND_GREATER_THAN_OFFSET) ;
        CHECK_IF_NULL(pStmt,
                      "pStmt MFS_GET_VFILES_OF_SHREC_WHERE_VEND_GREATER_THAN_OFFSET",
                      mfsStatus);
    }

     /* Bind parameters to SQL query*/
    if (mfsStatus == MFS_STATUS_OK)
    {
        MFS_DBENGINE_API_BindInt(pStmt,1, (int )shrecId, dbConId, "DBENGINE_API_BindInt shrecId");
    }
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        XI64GetLong(&shrecEndBytes, &shrecEndBytesHigh, &shrecEndBytesLow);
        MFS_DBENGINE_API_BindInt(pStmt,2, (int )shrecEndBytesHigh, dbConId, "DBENGINE_API_BindInt shrecEndBytesHigh");
    }

    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_BindInt(pStmt,3, (int )shrecEndBytesLow, dbConId, "DBENGINE_API_BindInt shrecEndBytesLow");
    }


    /* Execute SQL query*/
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        /* get one row at a time */
        /* Execute the SQL statement */
        sysStatus = DBENGINE_API_Step(pStmt);
        if (sysStatus == DBENGINE_API_STATUS_DONE)
        {
            XDEBUG_TRACE1_2("There is no vfile to truncate for the shrec shrecId=%#x, offset=%s",
                shrecId,
                MFS_UTIL_XI64ToChar(&shrecEndBytes, buff));
        }
        else if (sysStatus == DBENGINE_API_STATUS_ROW)
        {
            i=0;
            while (  (sysStatus == DBENGINE_API_STATUS_ROW)
                  && (mfsStatus == MFS_STATUS_OK)
                  && (i<numShrecVfiles))
            {
                mfsStatus = MFSDBWRAP_GetVfileDataFromSqlResult(dbConId, &pArrayVfileData[i], pStmt);

                if (mfsStatus != MFS_STATUS_OK)
                {
                    XDEBUG_ERR2_2("MFSDBWRAP_GetVfileDataFromSqlResult failed, shrecId=%#x, loop iteration=%d",
                        shrecId,
                        i);
                }
                else
                {
                    /* get next vfile of this shrec*/
                    sysStatus = DBENGINE_API_Step(pStmt);
                    i++;
                }
            }/* while */

            if(   (sysStatus == DBENGINE_API_STATUS_ROW)
                && (i == numShrecVfiles))
            {
                XDEBUG_WARN1_2(" More shrec vfiles to truncate than numShrecVfiles=%d (loop iteration = %d) !",
                        numShrecVfiles,
                        i);
            }
        }
        else
        {
            XDEBUG_ERR2_1("Execution of MFS_GET_VFILES_OF_SHREC_WHERE_VEND_GREATER_THAN_OFFSET failed for shrecId=%#x!",
                shrecId);

            mfsStatus = MFS_STATUS_ERROR;
        }
    }

     /* Reset the statement so the END_TRANSACTION later will work */
    if (pStmt != NULL)
    {
        resetSysStatus = MFSDBWRAP_ResetFinalize(dbConId,MFS_GET_VFILES_OF_SHREC_WHERE_VEND_GREATER_THAN_OFFSET);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId,resetSysStatus, "MFSDBWRAP_ResetFinalize MFS_GET_VFILES_OF_SHREC_WHERE_VEND_GREATER_THAN_OFFSET");
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

    XDEBUG_TRACE1_1("exit: mfsStatus=%d", mfsStatus);

    return(mfsStatus);
}

/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_SetStatusVfilesWithoutShrec (MFS_STORAGE_DB_CONTEXT_ID       dbConId,
                                                            MFS_STORAGE_ENTITY_STATUS       vfileStatus)
{

    SYSTEM_STATUS           sysStatus= DBENGINE_API_STATUS_OK;
    MFS_STATUS              mfsStatus= MFS_STATUS_OK;
    SYSTEM_STATUS           resetSysStatus;
    DBENGINE_API_Stmt       *pStmt = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_SetStatusVfilesWithoutShrec");


    pStmt       = NULL;

    XDEBUG_TRACE1_0("start");

    if (mfsStatus == MFS_STATUS_OK)
    {
        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_SET_STATUS_VFILES_WITHOUT_SHREC) ;
        CHECK_IF_NULL(pStmt,
                      "pStmt MFS_SET_STATUS_VFILES_WITHOUT_SHREC",
                      mfsStatus);
    }

     /* Bind parameters to SQL query*/
    if (mfsStatus == MFS_STATUS_OK)
    {
        MFS_DBENGINE_API_BindInt(pStmt,1, (int )vfileStatus, dbConId, "DBENGINE_API_BindInt vfileStatus");
    }

    /* Execute SQL query*/
    if (mfsStatus == MFS_STATUS_OK)
    {
        sysStatus = DBENGINE_API_Step(pStmt);
        CHECK_FOR_NOT_ROW_SYSTEM_STATUS(dbConId, sysStatus, "MFS_SET_STATUS_VFILES_WITHOUT_SHREC");
    }

     /* Reset the statement so the END_TRANSACTION later will work */
    if (pStmt != NULL)
    {
        resetSysStatus = MFSDBWRAP_ResetFinalize(dbConId,MFS_SET_STATUS_VFILES_WITHOUT_SHREC);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId,resetSysStatus, "MFSDBWRAP_ResetFinalize MFS_SET_STATUS_VFILES_WITHOUT_SHREC");
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

    XDEBUG_TRACE1_1("exit: mfsStatus=%d", mfsStatus);
    return(mfsStatus);

}

/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_SetStatusShrecVfiles (MFS_STORAGE_DB_CONTEXT_ID      dbConId,
                                                     MFS_STORAGE_ENTITY_ID          shrecId,
                                                     MFS_STORAGE_ENTITY_STATUS      vfileStatus)
{

    SYSTEM_STATUS           sysStatus= DBENGINE_API_STATUS_OK;
    MFS_STATUS              mfsStatus= MFS_STATUS_OK;
    SYSTEM_STATUS           resetSysStatus;
    DBENGINE_API_Stmt       *pStmt = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_SetStatusShrecVfiles");

    XDEBUG_TRACE1_0("start");

    if (mfsStatus == MFS_STATUS_OK)
    {
        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_SET_STATUS_VFILES_OF_SHREC) ;
        CHECK_IF_NULL(pStmt,
                      "pStmt MFS_SET_STATUS_VFILES_OF_SHREC",
                      mfsStatus);
    }

     /* Bind parameters to SQL query*/
    if (mfsStatus == MFS_STATUS_OK)
    {
        MFS_DBENGINE_API_BindInt(pStmt,1, (int )vfileStatus, dbConId, "DBENGINE_API_BindInt vfileStatus");
    }

    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        MFS_DBENGINE_API_BindInt(pStmt,2, (int )shrecId, dbConId, "DBENGINE_API_BindInt shrecId");
    }

    /* Execute SQL query*/
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        sysStatus = DBENGINE_API_Step(pStmt);
        CHECK_FOR_NOT_ROW_SYSTEM_STATUS(dbConId, sysStatus, "MFS_SET_STATUS_VFILES_OF_SHREC");
    }

     /* Reset the statement so the END_TRANSACTION later will work */
    if (pStmt != NULL)
    {
        resetSysStatus = MFSDBWRAP_ResetFinalize(dbConId,MFS_SET_STATUS_VFILES_OF_SHREC);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId,resetSysStatus, "MFSDBWRAP_ResetFinalize MFS_SET_STATUS_VFILES_OF_SHREC");
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

    XDEBUG_TRACE1_1("exit: mfsStatus=%d", mfsStatus);
    return(mfsStatus);

}


/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_GetAllVfilesWithRef (MFS_STORAGE_DB_CONTEXT_ID       dbConId,
                                                    int                             numVfiles,
                                                    MFS_STORAGE_REFERENCE_VFILE    *pArrayRefVfile)
{

    SYSTEM_STATUS           sysStatus= DBENGINE_API_STATUS_OK;
    MFS_STATUS              mfsStatus= MFS_STATUS_OK;
    SYSTEM_STATUS           resetSysStatus;
    DBENGINE_API_Stmt       *pStmt = NULL;
    int                     i=0;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_GetAllVfiles");

    XDEBUG_TRACE1_1("start, numVfiles=%d",
        numVfiles);

    pStmt       = NULL;

    if (mfsStatus == MFS_STATUS_OK)
    {
        /* get all vfiles on this shrec */
        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_GET_ALL_VFILES_DATA) ;
        CHECK_IF_NULL(pStmt,
                      "pStmt MFS_GET_ALL_VFILES_DATA",
                      mfsStatus);
    }


    /* Execute SQL query*/
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        /* get one row at a time */
        /* Execute the SQL statement */
        sysStatus = DBENGINE_API_Step(pStmt);
        if (sysStatus == DBENGINE_API_STATUS_DONE)
        {
            XDEBUG_WARN1_0("There is no vfile at all");
        }
        else if (sysStatus == DBENGINE_API_STATUS_ROW)
        {
            i=0;
            while (  (sysStatus == DBENGINE_API_STATUS_ROW)
                  && (mfsStatus == MFS_STATUS_OK)
                  && (i<numVfiles))
            {
                 /* Get return values of SQL query */
                MFS_DBENGINE_API_ColumnInt(pStmt,0, (int32_t *)&pArrayRefVfile[i].vfileId, dbConId, "DBENGINE_API_ColumnInt vfileId");
                if (SYSTEM_STATUS_IS_OK(sysStatus))
                {
                    MFS_DBENGINE_API_ColumnInt(pStmt,1, (int32_t *)&pArrayRefVfile[i].vfileShrecId, dbConId, "DBENGINE_API_ColumnInt vfileShrecId");
                }
                CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

                if (mfsStatus == MFS_STATUS_OK)
                {
                    /* get next vfile of this shrec*/
                    sysStatus = DBENGINE_API_Step(pStmt);
                    i++;
                }
            }/* while */

            if(   (sysStatus == DBENGINE_API_STATUS_ROW)
                && (i == numVfiles))
            {
                XDEBUG_WARN1_2(" More vfiles than numVfiles=%d (loop iteration = %d) !",
                        numVfiles,
                        i);
            }
        }
        else
        {
            XDEBUG_ERR2_0("Execution of MFS_GET_ALL_VFILES_DATA failed !");

            mfsStatus = MFS_STATUS_ERROR;
        }
    }

     /* Reset the statement so the END_TRANSACTION later will work */
    if (pStmt != NULL)
    {
        resetSysStatus = MFSDBWRAP_ResetFinalize(dbConId,MFS_GET_ALL_VFILES_DATA);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId,resetSysStatus, "MFSDBWRAP_ResetFinalize MFS_GET_ALL_VFILES_DATA");
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

    XDEBUG_TRACE1_1("exit: mfsStatus=%d", mfsStatus);

    return(mfsStatus);

}

/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_DeleteAllVfilesByStatus (MFS_STORAGE_DB_CONTEXT_ID       dbConId,
                                                        MFS_STORAGE_ENTITY_STATUS       vfileStatus)
{
    SYSTEM_STATUS           sysStatus= DBENGINE_API_STATUS_OK;
    MFS_STATUS              mfsStatus= MFS_STATUS_OK;
    SYSTEM_STATUS           resetSysStatus;
    DBENGINE_API_Stmt       *pStmt = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_DeleteAllVfilesByStatus");


    pStmt       = NULL;

    XDEBUG_TRACE1_0("start");

    if (mfsStatus == MFS_STATUS_OK)
    {
        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_DELETE_VFILES_WITH_SPECIFIED_STATUS) ;
        CHECK_IF_NULL(pStmt,
                      "pStmt MFS_DELETE_VFILES_WITH_SPECIFIED_STATUS",
                      mfsStatus);
    }

     /* Bind parameters to SQL query*/
    if (mfsStatus == MFS_STATUS_OK)
    {
        MFS_DBENGINE_API_BindInt(pStmt,1, (int )vfileStatus, dbConId, "DBENGINE_API_BindInt vfileStatus");
    }

    /* Execute SQL query*/
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        sysStatus = DBENGINE_API_Step(pStmt);
        CHECK_FOR_NOT_ROW_SYSTEM_STATUS(dbConId, sysStatus, "MFS_DELETE_VFILES_WITH_SPECIFIED_STATUS");
    }

     /* Reset the statement so the END_TRANSACTION later will work */
    if (pStmt != NULL)
    {
        resetSysStatus = MFSDBWRAP_ResetFinalize(dbConId,MFS_DELETE_VFILES_WITH_SPECIFIED_STATUS);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId,resetSysStatus, "MFSDBWRAP_ResetFinalize MFS_DELETE_VFILES_WITH_SPECIFIED_STATUS");
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

    XDEBUG_TRACE1_1("exit: mfsStatus=%d", mfsStatus);
    return(mfsStatus);

}


/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_DeleteAllShrecsByStatus (MFS_STORAGE_DB_CONTEXT_ID       dbConId,
                                                        MFS_STORAGE_ENTITY_STATUS       shrecStatus)
{
    SYSTEM_STATUS           sysStatus= DBENGINE_API_STATUS_OK;
    MFS_STATUS              mfsStatus= MFS_STATUS_OK;
    SYSTEM_STATUS           resetSysStatus;
    DBENGINE_API_Stmt       *pStmt = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_DeleteAllShrecsByStatus");

    pStmt       = NULL;

    XDEBUG_TRACE1_0("start");

    if (mfsStatus == MFS_STATUS_OK)
    {
        /* Get the previously prepared SQL statement */
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_DELETE_SHRECS_WITH_SPECIFIED_STATUS) ;
        CHECK_IF_NULL(pStmt,
                      "pStmt MFS_DELETE_SHRECS_WITH_SPECIFIED_STATUS",
                      mfsStatus);
    }

     /* Bind parameters to SQL query*/
    if (mfsStatus == MFS_STATUS_OK)
    {
        MFS_DBENGINE_API_BindInt(pStmt,1, (int )shrecStatus, dbConId, "DBENGINE_API_BindInt shrecStatus");
    }

    /* Execute SQL query*/
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        sysStatus = DBENGINE_API_Step(pStmt);
        CHECK_FOR_NOT_ROW_SYSTEM_STATUS(dbConId, sysStatus, "MFS_DELETE_SHRECS_WITH_SPECIFIED_STATUS");
    }

     /* Reset the statement so the END_TRANSACTION later will work */
    if (pStmt != NULL)
    {
        resetSysStatus = MFSDBWRAP_ResetFinalize(dbConId,MFS_DELETE_SHRECS_WITH_SPECIFIED_STATUS);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId,resetSysStatus, "MFSDBWRAP_ResetFinalize MFS_DELETE_SHRECS_WITH_SPECIFIED_STATUS");
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

    XDEBUG_TRACE1_1("exit: mfsStatus=%d", mfsStatus);
    return(mfsStatus);

}

/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_IsEntityExist (MFS_STORAGE_DB_CONTEXT_ID     dbConId,
                                              MFS_STORAGE_ENTITY_ID         entityId,
                                              MSM_MFS_INTERNAL_ENTITY_TYPE  entityType,
                                              XBOOL                        *pBExist)
{
    SYSTEM_STATUS           sysStatus= DBENGINE_API_STATUS_OK;
    MFS_STATUS              mfsStatus= MFS_STATUS_OK;
    SYSTEM_STATUS           resetSysStatus;
    DBENGINE_API_Stmt       *pStmt = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_IsEntityExist");


    pStmt       = NULL;

    XDEBUG_TRACE1_0("start");


    if (mfsStatus == MFS_STATUS_OK)
    {
        if(entityType == MSM_MFS_INTERNAL_ENTITY_TYPE_SHREC)
        {
            /* Get the previously prepared SQL statement */
            pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_GET_SHREC_DATA) ;
            CHECK_IF_NULL(pStmt,"pStmt MFS_GET_SHREC_DATA",mfsStatus);
        }
        else if (entityType == MSM_MFS_INTERNAL_ENTITY_TYPE_VFILE)
        {
            /* Get the previously prepared SQL statement */
            pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_GET_VFILE_DATA) ;
            CHECK_IF_NULL(pStmt,"pStmt MFS_GET_VFILE_DATA",mfsStatus);
        }
        else
        {
            XDEBUG_ERR2_1("invalid entityType: type=%d", entityType);
            mfsStatus = MFS_STATUS_ERROR;
        }
    }

    /* Bind parameters to SQL query*/
    if (mfsStatus == MFS_STATUS_OK)
    {
        MFS_DBENGINE_API_BindInt(pStmt,1,entityId, dbConId, "DBENGINE_API_BindInt entityId");
    }

    /* Execute the SQL statement */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        sysStatus = DBENGINE_API_Step(pStmt);
        if(entityType == MSM_MFS_INTERNAL_ENTITY_TYPE_SHREC)
        {
            CHECK_FOR_NOT_ROW_SYSTEM_STATUS(dbConId, sysStatus, "MFS_GET_SHREC_DATA");
        }
        else
        {
            CHECK_FOR_NOT_ROW_SYSTEM_STATUS(dbConId, sysStatus, "MFS_GET_VFILE_DATA");
        }
    }

    /* Get result of SQL query */
    if ((sysStatus == DBENGINE_API_STATUS_ROW) && (mfsStatus == MFS_STATUS_OK))
    {
        *pBExist = XTRUE;
    }
    else
    {
        if (sysStatus == DBENGINE_API_STATUS_DONE)
        {
            /* this means it didn't find the shrec*/
            *pBExist = XFALSE;
        }
        else
        {
            mfsStatus = MFS_STATUS_ERROR;
        }
    }


      /* Reset the statement so the END_TRANSACTION later will work */
    if (pStmt != NULL)
    {
        if(entityType == MSM_MFS_INTERNAL_ENTITY_TYPE_SHREC)
        {
            resetSysStatus = MFSDBWRAP_ResetFinalize(dbConId,MFS_GET_SHREC_DATA);
            CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId,resetSysStatus, "MFSDBWRAP_ResetFinalize MFS_GET_SHREC_DATA");
        }
        else
        {
            resetSysStatus = MFSDBWRAP_ResetFinalize(dbConId,MFS_GET_VFILE_DATA);
            CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId,resetSysStatus, "MFSDBWRAP_ResetFinalize MFS_GET_VFILE_DATA");
        }

    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

    XDEBUG_TRACE1_1("exit: mfsStatus=%d", mfsStatus);
    return(mfsStatus);

}

void MFS_DBENGINE_API_Errmsg(DBENGINE_API_DbContext* dbContext,  char **errmsg)
{
    SYSTEM_STATUS status = MSM_MFS_STATUS_OK;
    XDEBUG_DEFINE_FUNC_INFO("MFS_DBENGINE_API_Errmsg");

    status = DBENGINE_API_Errmsg(dbContext, errmsg);
    XDEBUG_IF_ERROR_1(status, "DBENGINE_API_Errmsg failed with status %#x", status);
}

void MFS_DBENGINE_API_Free(char *errmsg)
{
    SYSTEM_STATUS status = MSM_MFS_STATUS_OK;
    XDEBUG_DEFINE_FUNC_INFO("MFS_DBENGINE_API_Free");

    if (errmsg)
    {
        status = DBENGINE_API_Free(errmsg);
    }

    XDEBUG_IF_ERROR_1(status, "DBENGINE_API_Free failed with status %#x", status);
}

void MFSDBWRAP_CheckForNotOkSystemStatus(MFS_STORAGE_DB_CONTEXT_ID              dbConId,
                                         SYSTEM_STATUS status,
                                         const char *msg)
{
    char                *pErrMsg = NULL;
    MFS_STATUS          mfsStat;
    MFS_DB_CONTEXT      *pContextMacro = NULL;
    XDEBUG_DEFINE_FUNC_INFO("CheckForNotOkSystemStatus");

    if (!SYSTEM_STATUS_IS_OK(status))
    {
        mfsStat = MFSDBWRAP_GetDbContext(dbConId, &pContextMacro);
        if (mfsStat == MFS_STATUS_OK)
        {
            MFS_DBENGINE_API_Errmsg(pContextMacro->mfs_db, &pErrMsg);
            XDEBUG_ERR2_3("%s returned %#x: %s", msg, status,pErrMsg ? pErrMsg : "none");
            MFS_DBENGINE_API_Free(pErrMsg);
        }
    }
}

void MFSDBWRAP_CheckForNotOkSystemStatusByMfsDb(DBENGINE_API_DbContext  *mfs_db,
                                                SYSTEM_STATUS status, const char  *msg)
{
    char                *pErrMsg = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MFSDBWRAP_CheckForNotOkSystemStatusByMfsDb");

    if (!SYSTEM_STATUS_IS_OK(status))
    {
        MFS_DBENGINE_API_Errmsg(mfs_db, &pErrMsg);
        XDEBUG_ERR2_3("%s returned %#x: %s", msg, status,pErrMsg ? pErrMsg : "none");
        MFS_DBENGINE_API_Free(pErrMsg);
    }
}

void MFSDBWRAP_CheckForNotDoneSystemStatus(MFS_STORAGE_DB_CONTEXT_ID             dbConId,
                                           SYSTEM_STATUS status, const char *msg)
{
    char                *pErrMsg = NULL;
    MFS_STATUS          mfsStat;
    MFS_DB_CONTEXT      *pContextMacro = NULL;
    XDEBUG_DEFINE_FUNC_INFO("CheckForNotDoneSystemStatus");

    if (status!=DBENGINE_API_STATUS_DONE)
    {
        mfsStat = MFSDBWRAP_GetDbContext(dbConId, &pContextMacro);
        if (mfsStat == MFS_STATUS_OK)
        {
            MFS_DBENGINE_API_Errmsg(pContextMacro->mfs_db, &pErrMsg);
            XDEBUG_ERR2_3("DBENGINE_API_Step %s returned %#x: %s", msg, status,pErrMsg ? pErrMsg : "none");
            MFS_DBENGINE_API_Free(pErrMsg);
        }
    }
}

void MFSDBWRAP_CheckForNotRowSystemStatus(MFS_STORAGE_DB_CONTEXT_ID             dbConId,
                                          SYSTEM_STATUS status, const char *msg)
{
    char                *pErrMsg = NULL;
    MFS_STATUS          mfsStat;
    MFS_DB_CONTEXT      *pContextMacro = NULL;
    XDEBUG_DEFINE_FUNC_INFO("CheckForNotRowSystemStatus");

    if (status!=DBENGINE_API_STATUS_ROW)
    {
        if (status == DBENGINE_API_STATUS_DONE)
        {
            XDEBUG_TRACE1_1("DBENGINE_API_Step %s  - no more rows", msg);
        }
        else
        {
            mfsStat = MFSDBWRAP_GetDbContext(dbConId, &pContextMacro);
            if (mfsStat == MFS_STATUS_OK)
            {
                MFS_DBENGINE_API_Errmsg(pContextMacro->mfs_db, &pErrMsg);
                XDEBUG_ERR2_3("DBENGINE_API_Step %s returned %#x: %s", msg, status,pErrMsg ? pErrMsg : "none");
                MFS_DBENGINE_API_Free(pErrMsg);
            }
        }
    }
}

MFS_STATUS MFS_STORAGE_WRAPPER_ClearAllTables (MFS_STORAGE_DB_CONTEXT_ID        dbConId)
{
    SYSTEM_STATUS   sysStatus = DBENGINE_API_STATUS_OK;
    MFS_STATUS      mfsStatus = MFS_STATUS_OK;
    char            *pErrMsg = NULL;
    MFS_DB_CONTEXT  *pContext = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_ClearAllTables");

    XDEBUG_TRACE1_0("start");

    mfsStatus = MFSDBWRAP_GetDbContext(dbConId, &pContext);

    /* Execute the SQL statement to remove all shrecs */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        sysStatus = DBENGINE_API_Exec(pContext->mfs_db, "DELETE FROM MFS_SHREC",0,0,&pErrMsg);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId, sysStatus, "DBENGINE_API_Exec DeleteShrecs");
        MFS_DBENGINE_API_Free(pErrMsg);
    }

    /* Execute the SQL statement to remove all vfiles */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        sysStatus = DBENGINE_API_Exec(pContext->mfs_db, "DELETE FROM MFS_VFILE",0,0,&pErrMsg);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId, sysStatus, "DBENGINE_API_Exec DeleteVfiles");
        MFS_DBENGINE_API_Free(pErrMsg);
    }

    /* Execute the SQL statement to remove all shrec segments */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (mfsStatus == MFS_STATUS_OK))
    {
        sysStatus = DBENGINE_API_Exec(pContext->mfs_db, "DELETE FROM MFS_SHRECS_SEG",0,0,&pErrMsg);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId, sysStatus, "DBENGINE_API_Exec DeleteSegments");
        MFS_DBENGINE_API_Free(pErrMsg);
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus,mfsStatus);

    return mfsStatus;
}


/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_SetShrecSource(MFS_STORAGE_DB_CONTEXT_ID dbConId,
                                              MFS_STORAGE_ENTITY_ID shrecId,
                                              SYSTEMLOCATOR_Handle source_locator)
{
    SYSTEM_STATUS       sysStatus = DBENGINE_API_STATUS_OK;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    SYSTEM_STATUS       resetSysStatus;
    DBENGINE_API_Stmt   *pStmt = NULL;
    uint8_t buffer[256];
    uint32_t size = 0U;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_SetShrecSource");

    XDEBUG_TRACE1_0("start");

    buffer[0] = 0U;

    if (SYSTEMLOCATOR_NULL_HANDLE != source_locator)
    {
        sysStatus = SYSTEMLOCATOR_GetSize(source_locator, &size);
        if (!SYSTEM_STATUS_IS_OK(sysStatus))
        {
            mfsStatus = MFS_STATUS_ERROR;
            XDEBUG_ERR1_1("SYSTEMLOCATOR_GetSize source_locator=%d", source_locator);
        }

        if (size > sizeof(buffer))
        {
            mfsStatus = MFS_STATUS_ERROR;
            XDEBUG_ERR1_2("size=%d too big for buffer=%d", size, source_locator);
        }

        if (SYSTEM_STATUS_IS_OK(sysStatus) && (MFS_STATUS_OK == mfsStatus) && (size > 0U))
        {
            sysStatus = SYSTEMLOCATOR_GetURI(source_locator, size, buffer);
            if (!SYSTEM_STATUS_IS_OK(sysStatus))
            {
                mfsStatus = MFS_STATUS_ERROR;
                XDEBUG_ERR1_1("SYSTEMLOCATOR_GetURI source_locator=%d", source_locator);
            }
        }
    }


    /* Get the previously prepared SQL statement */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (MFS_STATUS_OK == mfsStatus))
    {
        pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_SET_SHREC_SOURCE_LOC);
        CHECK_IF_NULL(pStmt, "pStmt MFS_SET_SHREC_SOURCE_LOC", mfsStatus);
    }

    /* Bind the parameters */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (MFS_STATUS_OK == mfsStatus))
    {
        MFS_DBENGINE_API_BindText(pStmt, 1, buffer, -1, dbConId, "MFS_DBENGINE_API_BindText source");
    }

    /* Bind the parameters */
    if (SYSTEM_STATUS_IS_OK(sysStatus) && (MFS_STATUS_OK == mfsStatus))
    {
        MFS_DBENGINE_API_BindInt(pStmt, 2, shrecId, dbConId, "DBENGINE_API_BindInt shrecId");
    }

    /* Execute the SQL statement */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (MFS_STATUS_OK == mfsStatus))
    {
        sysStatus = DBENGINE_API_Step(pStmt);

        CHECK_FOR_NOT_DONE_SYSTEM_STATUS(dbConId, sysStatus, "MFS_SET_SHREC_SOURCE_LOC");
    }

    if (NULL != pStmt)
    {
        resetSysStatus = MFSDBWRAP_ResetFinalize(dbConId, MFS_SET_SHREC_SOURCE_LOC);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId, resetSysStatus, "MFSDBWRAP_ResetFinalize MFS_SET_SHREC_SOURCE_LOC");
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus, mfsStatus);

    XDEBUG_TRACE1_1("exit: mfsStatus=%d", mfsStatus);
    return mfsStatus;
}


/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_GetShrecSource(MFS_STORAGE_DB_CONTEXT_ID dbConId,
                                              MFS_STORAGE_ENTITY_ID shrecId,
                                              SYSTEMLOCATOR_Handle *p_source_locator)
{
    SYSTEM_STATUS       sysStatus = DBENGINE_API_STATUS_OK;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    SYSTEM_STATUS       resetSysStatus;
    DBENGINE_API_Stmt   *pStmt = NULL;
    uint8_t             *pBuffer = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_GetShrecSource");

    XDEBUG_TRACE1_0("start");

    /* Get the previously prepared SQL statement */
    pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_GET_SHREC_SOURCE_LOC);
    CHECK_IF_NULL(pStmt, "pStmt MFS_GET_SHREC_SOURCE_LOC", mfsStatus);


    /* Bind the parameters */
    if (SYSTEM_STATUS_IS_OK(sysStatus) && (MFS_STATUS_OK == mfsStatus))
    {
        MFS_DBENGINE_API_BindInt(pStmt, 1, shrecId, dbConId, "DBENGINE_API_BindInt shrecId");
    }

    /* Execute the SQL statement */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (MFS_STATUS_OK == mfsStatus))
    {
        sysStatus = DBENGINE_API_Step(pStmt);

        CHECK_FOR_NOT_ROW_SYSTEM_STATUS(dbConId, sysStatus, "MFS_GET_SHREC_SOURCE_LOC");

        if (DBENGINE_API_STATUS_DONE == sysStatus)
        {
            /* this means it didn't find the shrec */
            mfsStatus = MFS_STATUS_ENTITY_NOT_FOUND;
        }
    }

    if ((DBENGINE_API_STATUS_ROW == sysStatus) && (MFS_STATUS_OK == mfsStatus))
    {
        MFS_DBENGINE_API_ColumnText(pStmt, 0, &pBuffer, dbConId, "MFS_DBENGINE_API_ColumnText source");
    }

    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (MFS_STATUS_OK == mfsStatus))
    {
        if (NULL != pBuffer) /* if some data then create a locator */
        {
            sysStatus = SYSTEMLOCATOR_Create(pBuffer, p_source_locator);
        }
        else /* else no data return an null handle */
        {
            *p_source_locator = SYSTEMLOCATOR_NULL_HANDLE;
        }
    }

    if (NULL != pBuffer)
    {
        (void)DBENGINE_API_Free((char*)pBuffer);
    }

    if (NULL != pStmt)
    {
        resetSysStatus = MFSDBWRAP_ResetFinalize(dbConId, MFS_GET_SHREC_SOURCE_LOC);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId, resetSysStatus, "MFSDBWRAP_ResetFinalize MFS_GET_SHREC_SOURCE_LOC");
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus, mfsStatus);

    XDEBUG_TRACE1_1("exit: mfsStatus=%d", mfsStatus);
    return mfsStatus;
}

/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_IsShrecSourceUpdReq(MFS_STORAGE_DB_CONTEXT_ID dbConId,
                                                   bool *isUpdateReq)
{
    SYSTEM_STATUS       sysStatus = DBENGINE_API_STATUS_OK;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    SYSTEM_STATUS       resetSysStatus;
    DBENGINE_API_Stmt   *pStmt = NULL;
    int32_t val = 0;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_IsShrecSourceUpdReq");

    XDEBUG_TRACE1_0("start");

    *isUpdateReq = false;

    /* Get the previously prepared SQL statement */
    pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_IS_SHREC_SOURCE_LOC_UPDATE_REQUIRED);
    CHECK_IF_NULL(pStmt, "pStmt MFS_IS_SHREC_SOURCE_LOC_UPDATE_REQUIRED", mfsStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus) && (MFS_STATUS_OK == mfsStatus))
    {
        MFS_DBENGINE_API_BindInt(pStmt, 1, MFS_SHREC_TYPE_REGULAR, dbConId, "DBENGINE_API_BindInt shrecType regular");
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus) && (MFS_STATUS_OK == mfsStatus))
    {
        MFS_DBENGINE_API_BindInt(pStmt, 2, MFS_SHREC_TYPE_LEGACY, dbConId, "DBENGINE_API_BindInt shrecType legacy");
    }

    /* Execute the SQL statement */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (MFS_STATUS_OK == mfsStatus))
    {
        sysStatus = DBENGINE_API_Step(pStmt);

        CHECK_FOR_NOT_ROW_SYSTEM_STATUS(dbConId, sysStatus, "MFS_IS_SHREC_SOURCE_LOC_UPDATE_REQUIRED");

        if (DBENGINE_API_STATUS_DONE == sysStatus) /* expect at a row result */
        {
            mfsStatus = MFS_STATUS_ERROR;
            XDEBUG_ERR2_0("No result row");
        }
    }

    if ((DBENGINE_API_STATUS_ROW == sysStatus) && (MFS_STATUS_OK == mfsStatus))
    {
        MFS_DBENGINE_API_ColumnInt(pStmt, 0, (int32_t*)&val, dbConId, "DBENGINE_API_ColumnInt MFS_IS_SHREC_SOURCE_LOC_UPDATE_REQUIRED");

        *isUpdateReq = ((0 == val) ? false : true);  /* val not zero must have at least one sourceLoc = NULL */
    }

    if (NULL != pStmt)
    {
        resetSysStatus = MFSDBWRAP_ResetFinalize(dbConId, MFS_IS_SHREC_SOURCE_LOC_UPDATE_REQUIRED);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId, resetSysStatus, "MFSDBWRAP_ResetFinalize MFS_IS_SHREC_SOURCE_LOC_UPDATE_REQUIRED");
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus, mfsStatus);

    XDEBUG_TRACE1_1("exit: mfsStatus=%d", mfsStatus);
    return mfsStatus;
}


/*===========================================================================*/
MFS_STATUS MFS_STORAGE_WRAPPER_IsShrecSourceAMatch(MFS_STORAGE_DB_CONTEXT_ID dbConId,
                                                  MFS_STORAGE_ENTITY_ID shrecId,
                                                  const char* source_locator_uri,
                                                  bool *isMatch)
{
    SYSTEM_STATUS       sysStatus = DBENGINE_API_STATUS_OK;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    SYSTEM_STATUS       resetSysStatus;
    DBENGINE_API_Stmt   *pStmt = NULL;
    int32_t val = 0;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_IsShrecSourceAMatch");

    XDEBUG_TRACE1_0("start");

    *isMatch = false;

    /* Get the previously prepared SQL statement */
    pStmt = MFSDBWRAP_GetPrepared(dbConId, MFS_IS_SHREC_A_SOURCE_LOC_MATCH);
    CHECK_IF_NULL(pStmt, "pStmt MFS_IS_SHREC_A_SOURCE_LOC_MATCH", mfsStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus) && (MFS_STATUS_OK == mfsStatus))
    {
        MFS_DBENGINE_API_BindInt(pStmt, 1, shrecId, dbConId, "DBENGINE_API_BindInt shrecId");
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus) && (MFS_STATUS_OK == mfsStatus))
    {
        MFS_DBENGINE_API_BindText(pStmt, 2, source_locator_uri, -1, dbConId, "MFS_DBENGINE_API_BindText source");
    }

    /* Execute the SQL statement */
    if ((SYSTEM_STATUS_IS_OK(sysStatus)) && (MFS_STATUS_OK == mfsStatus))
    {
        sysStatus = DBENGINE_API_Step(pStmt);

        CHECK_FOR_NOT_ROW_SYSTEM_STATUS(dbConId, sysStatus, "MFS_IS_SHREC_A_SOURCE_LOC_MATCH");

        if (DBENGINE_API_STATUS_DONE == sysStatus) /* expect a row result */
        {
            mfsStatus = MFS_STATUS_ERROR;
        }
    }

    if ((DBENGINE_API_STATUS_ROW == sysStatus) && (MFS_STATUS_OK == mfsStatus))
    {
        MFS_DBENGINE_API_ColumnInt(pStmt, 0, (int32_t*)&val, dbConId, "DBENGINE_API_ColumnInt MFS_IS_SHREC_A_SOURCE_LOC_MATCH");

        *isMatch = ((0 == val) ? false : true);  /* val not zero must have at least one match */
    }

    if (NULL != pStmt)
    {
        resetSysStatus = MFSDBWRAP_ResetFinalize(dbConId, MFS_IS_SHREC_A_SOURCE_LOC_MATCH);
        CHECK_FOR_NOT_OK_SYSTEM_STATUS(dbConId, resetSysStatus, "MFSDBWRAP_ResetFinalize MFS_IS_SHREC_A_SOURCE_LOC_MATCH");
    }

    CONVERT_SYSTEM_STATUS_TO_MFS_STATUS(sysStatus, mfsStatus);

    XDEBUG_TRACE1_1("exit: mfsStatus=%d", mfsStatus);
    return mfsStatus;
}

#ifndef FUSION_PVR_PLAYBACK_SUPPORT
static DBENGINE_API_BACKUP_POLICY MFS_STORAGE_getDBEngineBackupPolicy(void)
{
    DBENGINE_API_BACKUP_POLICY dbEngineBackupPolicy;
    MFS_BACKUP_POLICY_TYPE     mfsBackupPolicyType= MFS_STORAGE_BackupPolicy();

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_getDBEngineBackupPolicy");

    switch (mfsBackupPolicyType)
    {
    case MFS_BACKUP_POLICY_DISK_SPIN_DOWN:
        dbEngineBackupPolicy = DBENGINE_API_BACKUP_POLICY_DISK_SPIN_DOWN;
        break;

    case MFS_BACKUP_POLICY_IMMEDIAT:
        dbEngineBackupPolicy = DBENGINE_API_BACKUP_POLICY_IMMEDIAT;
        break;

    default:
        dbEngineBackupPolicy = DBENGINE_API_BACKUP_POLICY_UNDEF;
        break;
    }

    XDEBUG_TRACE1_2("mfsBackupPolicyType=%d    dbEngineBackupPolicy=%d", mfsBackupPolicyType, dbEngineBackupPolicy);

    return dbEngineBackupPolicy;
}
#endif /* FUSION_PVR_PLAYBACK_SUPPORT */



