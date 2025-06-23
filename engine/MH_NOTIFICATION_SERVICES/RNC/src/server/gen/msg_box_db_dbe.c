/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
#include <stdio.h>
#include <unistd.h>
#include <stdbool.h>

#include "msg_box_db.h"
#include "msg_src.h"
#include "msg_box_clients.h"
#include "rnc_mt.h"
#define BG_TRACE false
#include "rnc_err.h"
#include "rnc_utils.h"
#include "dbengine_api.h"
#include "systemtime.h"

#define DB_MAX_SIZE (1000u)

/*To be checked : Below status is taken from FUSION, need to move to dbengine.*/
#ifndef DBENGINE_API_STATUS_DUPLICATE_COLUMN_NAME
#define DBENGINE_API_STATUS_DUPLICATE_COLUMN_NAME       DBENGINE_API_MAKE_STATUS(SEVERITY_SEVERE,28)  /*!< #DBENGINE_API_ExecSQL() has finished with errors of duplicated column NAME when calling to ALTER TABLE ADD COLUMN */
#endif

typedef enum RNC_MBOX_STMT_ID_Tag{
    RNC_MBOX_STMT_UNDEF = 0,
    /* Messages */
    RNC_MBOX_STMT_INSERT,                           /* 1 */
    RNC_MBOX_STMT_DELETE_OLDER_BEFORE_INSERT,       /* 2 */
    RNC_MBOX_STMT_CHECK_BEFORE_INSERT,              /* 3 */
    RNC_MBOX_STMT_FIND_MSG_BY_ID,                   /* 4 */
    RNC_MBOX_STMT_DELETE_DELIVERED,                 /* 5 */
    RNC_MBOX_STMT_UPDATE_DELIVERED,                 /* 6 */
    RNC_MBOX_STMT_LAST_INSERT_ID,                   /* 7 */
    RNC_MBOX_STMT_FIND_UNDELIVERED,                 /* 8 */
    RNC_MBOX_STMT_DELETE_EXPIRED,                   /* 9 */
    RNC_MBOX_STMT_GET_NEXT_EXPIRATION,              /* 10 */
    RNC_MBOX_STMT_SELECT_EXPIRED,                   /* 11 */
    RNC_MBOX_STMT_GET_COUNT_BY_FUNC_ID,             /* 12 */
    RNC_MBOX_STMT_GET_DB_UNDELIVERED_SIZE,          /* 13 */
    RNC_MBOX_STMT_GET_DB_UNDELIVERED,               /* 14 */
    RNC_MBOX_STMT_DELETE_DB_UNDELIVERED,            /* 15 */
    RNC_MBOX_STMT_GET_DB_ATTAINED_SIZE,             /* 16 */
    RNC_MBOX_STMT_DELETE_DB_ATTAINED,               /* 17 */
    RNC_MBOX_STMT_RETRIVE_OLDEST_MESSAGE,           /* 18 */
    RNC_MBOX_STMT_SET_READ_STATUS,                  /* 19 */
    RNC_MBOX_STMT_RETRIEVE_MESSAGES_BY,             /* 20 */
    /* Version and History Data */
    RNC_MBOX_STMT_VER_DATA_INSERT_VERSION,          /* 21 */
    /* Forwarder */
    RNC_MBOX_STMT_FRWRD_DELETE_OLDER,               /* 22 */
    RNC_MBOX_STMT_FRWRD_INSERT,                     /* 23 */
    RNC_MBOX_STMT_FRWRD_GET_NEXT_EXPIRATION,        /* 24 */
    RNC_MBOX_STMT_FRWRD_DELETE_EXPIRED,             /* 25 */
    RNC_MBOX_STMT_FRWRD_GET_ALL_CPEID,              /* 26 */

    RNC_MBOX_STMT_LAST
} RNC_MBOX_STMT_ID;

/* In all SQL statements below the variables are enumerated (though trivially),
   to make the binding explicit. That is in order to avoid the confusion with 
   binding indexing that starts with '1'.
*/

#define NORMAL_TIMEDATE_DB(X_DATETIME) (((X_DATETIME)==SYSTEMTIME_TIMEDATE_INVALID)?0u:(X_DATETIME))
#define MAX_VERSION_COMMENT_LEN (128u)

typedef struct RNC_DB_VERSION_tag
{
    int         handle;
    int         MajorVersion;
    int         MinorVersion;
    int         TimeStamp;
    char        Comment[MAX_VERSION_COMMENT_LEN + 1];
} RNC_DB_VERSION;

static RNC_DB_VERSION g_DbMinimumRequiredVer;

typedef struct MBOX_STATEMENTS_tag{
    RNC_MBOX_STMT_ID id;
    const char* sql;
} MBOX_STATEMENTS;

static MBOX_STATEMENTS g_mboxStmt[] =
{
    {RNC_MBOX_STMT_INSERT,
     "INSERT INTO Messages "
     "(initiation, initiation_millisecond, expiration, function_id, msg_id, delivered, read_status, body) "
     "VALUES(?1,?2,?3,?4,?5,0,0,?6); "
    },
    {RNC_MBOX_STMT_DELETE_OLDER_BEFORE_INSERT,
     "DELETE FROM Messages WHERE function_id=?1 AND msg_id=?2 AND ( initiation<?3 OR ( initiation=?3 AND initiation_millisecond < ?4));"
    },
    {RNC_MBOX_STMT_CHECK_BEFORE_INSERT,
     "SELECT message_handle FROM Messages WHERE function_id=?1 AND msg_id=?2;"
    },
    {RNC_MBOX_STMT_FIND_MSG_BY_ID,
     "SELECT msg_id, function_id, body, read_status, initiation FROM Messages "
     "WHERE message_handle=?1 AND delivered=0;"
    },
    {RNC_MBOX_STMT_DELETE_DELIVERED,
     "DELETE FROM Messages WHERE message_handle=?1 AND (msg_id=-1 OR initiation=0);"
    },
    {RNC_MBOX_STMT_UPDATE_DELIVERED,
     "UPDATE Messages SET delivered=1, body=NULL WHERE message_handle=?2;"
    },
    {RNC_MBOX_STMT_LAST_INSERT_ID,
     "SELECT MAX(message_handle) FROM Messages;"
    },
    {RNC_MBOX_STMT_FIND_UNDELIVERED,
     "SELECT message_handle FROM Messages WHERE function_id=?1 AND delivered=0;"
    },
    {RNC_MBOX_STMT_DELETE_EXPIRED,
     "DELETE FROM Messages WHERE expiration!=0 AND expiration<=?1;"
    },
    {RNC_MBOX_STMT_GET_NEXT_EXPIRATION,
     "SELECT MIN(expiration) FROM Messages WHERE expiration!=0 AND expiration>?1;"
    },
    {RNC_MBOX_STMT_SELECT_EXPIRED,
     "SELECT DISTINCT function_id FROM Messages WHERE expiration!=0 AND expiration<=?1;"
    },
    {RNC_MBOX_STMT_GET_COUNT_BY_FUNC_ID,
     "SELECT COUNT(*) FROM Messages WHERE function_id=?1 AND delivered=0;"
    },
    {RNC_MBOX_STMT_GET_DB_UNDELIVERED_SIZE,
     "SELECT COUNT(*) FROM Messages WHERE delivered=0;"
    },
    {RNC_MBOX_STMT_GET_DB_UNDELIVERED,
     "SELECT message_handle, msg_id, function_id, body, initiation, expiration, read_status FROM Messages "
     "WHERE delivered=0 ORDER BY message_handle;"
    },
    {RNC_MBOX_STMT_DELETE_DB_UNDELIVERED,
     "DELETE FROM Messages WHERE message_handle IN "
     "(SELECT message_handle FROM Messages WHERE delivered=0 ORDER BY message_handle LIMIT ?1)"
    },
    {RNC_MBOX_STMT_GET_DB_ATTAINED_SIZE,
     "SELECT COUNT(*) FROM Messages WHERE delivered=1;"
    },
    {RNC_MBOX_STMT_DELETE_DB_ATTAINED,
     "DELETE FROM Messages WHERE message_handle IN "
     "(SELECT message_handle FROM Messages WHERE delivered=1 ORDER BY initiation, initiation_millisecond LIMIT ?1)"
    },
    {RNC_MBOX_STMT_RETRIVE_OLDEST_MESSAGE,
     "SELECT MIN(message_handle) FROM Messages WHERE function_id=?1 AND delivered=0;"
    },
    {RNC_MBOX_STMT_SET_READ_STATUS,
     "UPDATE Messages SET read_status=?2 WHERE message_handle=?1;"
    },
    {RNC_MBOX_STMT_RETRIEVE_MESSAGES_BY,
     "SELECT message_handle FROM Messages WHERE function_id=?1 AND delivered=0 "
     "ORDER BY initiation DESC, initiation_millisecond DESC LIMIT ?2 OFFSET ?3;"
    },
    /* Version and History Data */
    {RNC_MBOX_STMT_VER_DATA_INSERT_VERSION,
     "INSERT INTO VersionAndHistoryData "
     "(MajorVersion, MinorVersion, TimeStamp, Comment) "
     "VALUES(?1,?2,?3,?4); "
    },
    /* Forwarder */
    {RNC_MBOX_STMT_FRWRD_DELETE_OLDER,
     "DELETE FROM Forwarder WHERE stbID=?1; "
    },
    {RNC_MBOX_STMT_FRWRD_INSERT,
     "INSERT INTO Forwarder (stbID, expiration) VALUES(?1,?2); "
    },
    {RNC_MBOX_STMT_FRWRD_GET_NEXT_EXPIRATION,
     "SELECT MIN(expiration) FROM Forwarder WHERE expiration!=0 AND expiration>?1; "
    },
    {RNC_MBOX_STMT_FRWRD_DELETE_EXPIRED,
     "DELETE FROM Forwarder WHERE expiration!=0 AND expiration<=?1; "
    },
    {RNC_MBOX_STMT_FRWRD_GET_ALL_CPEID,
     "SELECT stbID FROM Forwarder; "
    }
};

#define NUM_STMT sizeof(g_mboxStmt)/sizeof(g_mboxStmt[0])
#define    DB_FILE_NAME_MAX_SIZE    (64u)

static struct RNC_MBOX_DB_tag
{
    DBENGINE_API_DbContext  *ctx;
    DBENGINE_API_Stmt       *stmtH[ NUM_STMT ];
    bool                    StmtsPrepared;
    RNC_MT_DELAYED_CALL_H   houseKeepDelayH;
    int                     dbe_api_init;
    char                     dbFileName[ DB_FILE_NAME_MAX_SIZE + 1 ];
    MBOX_STATEMENTS            *pMboxStmt;
} This;

#define NUM_DUMPED_MSGS 2
/** Static Functions **/
static int integrityCheckCB(void *userdata, int nValues, char **values, char **columns);
static DBENGINE_API_Stmt* getStmtH(RNC_MBOX_STMT_ID stmtId);
static void RNC_MSGBOX_FreeMsg(RNC_MSGBOX_MSG *msg);
static void MSGBOX_DBE_TimeAvailable(void);
static void dbHousekeeping(void *data, size_t dataLen);
static void dbHousekeepingStart(void *data, size_t dataLen);
static void dbNotifyIfEmpty(uint32_t func_id);
static void dbControlSize(void);
static RNC_MSG_STAT MSGBOX_DBE_CreateSampleVersionTable(void);
static RNC_MSG_STAT MSGBOX_DBE_CreateSampleMessagesTable(void);
static RNC_MSG_STAT MSGBOX_DBE_CreateSampleForwarderTable(void);
static int MSGBOX_DBE_Cb_GetDbVersion(void *userdata, int nValues, char **values, char **columns);
static RNC_MSG_STAT MSGBOX_DBE_PrepareStmt(void);
static RNC_MSG_STAT MSGBOX_DBE_CheckDbVersion(RNC_DB_VERSION *dbMinimumRequiredVer);
static RNC_MSG_STAT MSGBOX_DBE_UpgradeDb(RNC_DB_VERSION *dbFromVer,RNC_DB_VERSION *dbToVer);
static void MSGBOX_DBE_GetDbVersion(RNC_DB_VERSION *dbv);
static RNC_MSG_STAT MSGBOX_DBE_AddDbVersion(RNC_DB_VERSION *dbv);
static void MSGBOX_DBE_PrintDbVersion(void);
/* */
static RNC_MSG_STAT MSGBOX_DBE_Init(void);
static RNC_MSG_STAT MSGBOX_DBE_Term(void);
static RNC_MSG_STAT MSGBOX_DBE_AddMessage(RNC_MSGBOX_MSG *msg);
static RNC_MSG_STAT MSGBOX_DBE_GetBodySize (RNC_MSG_H msg_h, uint32_t *body_size);
static RNC_MSG_STAT MSGBOX_DBE_CopyBodyToBuf (RNC_MSG_H msg_h, int *size , uint8_t *buffer);
static RNC_MSG_STAT MSGBOX_DBE_GetMessageId (RNC_MSG_H msg_h, uint32_t *msg_id);
static RNC_MSG_STAT MSGBOX_DBE_FreeHandle (RNC_MSG_H msg_h);
static void MSGBOX_DBE_NotifyClientRegistered (uint32_t function_id);
static RNC_MSG_STAT MSGBOX_DBE_RetrieveOldestMessage(uint32_t function_id, RNC_MSG_H *msg_h);
static void RNC_MSGBOX_Dump(int half_of_num_dumped_messages);
static void RNC_MSGBOX_ForwarderDump(void);
static RNC_MSG_STAT MSGBOX_DBE_GetNumMessagesBy (TMS_MSG_TARGET_ID function_id, uint32_t *num_msgs);
static RNC_MSG_STAT MSGBOX_DBE_GetMessageReadStatus (RNC_MSG_H msg_h, bool *read_status);
static RNC_MSG_STAT MSGBOX_DBE_SetMessageReadStatus (RNC_MSG_H msg_h, bool read_status);
static RNC_MSG_STAT MSGBOX_DBE_RetrieveMessagesBy (TMS_MSG_TARGET_ID function_id, RNC_MSG_H *msg_list, uint32_t *num_msgs, uint32_t from);
static RNC_MSG_STAT MSGBOX_DBE_GetMessageInitiation (RNC_MSG_H msg_h, SYSTEMTIME_TIMEDATE *date);
static RNC_MSG_STAT MSGBOX_DBE_AddForwarding (uint32_t stbID, SYSTEMTIME_TIMEDATE expiration);
static RNC_MSG_STAT MSGBOX_DBE_RemoveForwarding (uint32_t stbID);
static RNC_MSG_STAT MSGBOX_DBE_DeleteForwarding (uint32_t stbID);
static RNC_MSG_STAT MSGBOX_DBE_GetAllIPclients (uint32_t *pCPEID_list, uint8_t *numCPEIDs);

static int integrityCheckCB(void *userdata, int nValues, char **values, char **columns)
{
    return  (nValues > 1) ? -1 : 0;
}

static DBENGINE_API_Stmt* getStmtH(RNC_MBOX_STMT_ID stmtId)
{
    int i = 0;
    DBENGINE_API_Stmt* rv = NULL;

    for(i = 0 ; i < NUM_STMT ; i++)
    {
        if(This.pMboxStmt[i].id == stmtId)
        {
            rv = This.stmtH[i];
            break;
        }
    }
    return rv;
}

static void RNC_MSGBOX_FreeMsg(RNC_MSGBOX_MSG *msg)
{
    if( NULL != msg )
    {
        RNC_UTILS_CheckFreeSetNull( (void**)&msg->msg_body_p );
        RNC_UTILS_CheckFreeSetNull( (void**)&msg );
    }   
}

static void MSGBOX_DBE_TimeAvailable(void)
{
    SYSTEM_STATUS    stat = RNC_MSG_STATUS_OK;
    RNC_DB_VERSION    *pDbMinimumRequiredVer = &g_DbMinimumRequiredVer;
    DIAG_DECLARE_FUNCTION("MSGBOX_DBE_TimeAvailable");
    
    if( RNC_MT_DELAYED_CALL_NULL == This.houseKeepDelayH )
    {
        /* Real Time Available */
        (void)RNC_MT_DelayedCallByRef( dbHousekeepingStart, NULL, MSEC, &This.houseKeepDelayH );

        memset( pDbMinimumRequiredVer, 0, sizeof(RNC_DB_VERSION) );
        pDbMinimumRequiredVer->MajorVersion = 2;
        pDbMinimumRequiredVer->MinorVersion = 1;
        stat = MSGBOX_DBE_CheckDbVersion( pDbMinimumRequiredVer ); E(stat);
        MSGBOX_DBE_PrintDbVersion();
        if( !This.StmtsPrepared )
        {
            stat = MSGBOX_DBE_PrepareStmt(); E(stat);
        }
    }

E_EXIT:
    return;
}

#define BAD_DELAY (0xffffffffu)
static void dbHousekeeping(void *data, size_t dataLen)
{
    SYSTEM_STATUS           stat = RNC_MSG_STATUS_OK;
    SYSTEMTIME_TIMEDATE     systemtime = 0U;
    SYSTEMTIME_TIMEDATE     expiration = 0U;
    DBENGINE_API_Stmt       *selectExpiredStmt  = getStmtH(RNC_MBOX_STMT_SELECT_EXPIRED);
    DBENGINE_API_Stmt       *deleteExpiredStmt  = getStmtH(RNC_MBOX_STMT_DELETE_EXPIRED);
    DBENGINE_API_Stmt       *nextExpirationStmt = getStmtH(RNC_MBOX_STMT_GET_NEXT_EXPIRATION);
    DBENGINE_API_Stmt       *countByFuncIdStmt  = getStmtH(RNC_MBOX_STMT_GET_COUNT_BY_FUNC_ID);
    DBENGINE_API_Stmt       *deleteExpiredFrwrdStmt  = getStmtH(RNC_MBOX_STMT_FRWRD_DELETE_EXPIRED);
    DBENGINE_API_Stmt       *nextExpirationFrwrdStmt = getStmtH(RNC_MBOX_STMT_FRWRD_GET_NEXT_EXPIRATION);
    uint32_t                i = 0u;
    uint32_t                k = 0u;
    uint32_t                n = 0u;
    uint32_t                delay = BAD_DELAY;
    uint32_t                delayFrwrd = BAD_DELAY;
    uint32_t                funcIDs[RNC_MSGBOX_MAX_CLIENTS];
    DBENGINE_API_ColType    colType;
    RNC_MSG_EVENT_TYPE        et;
    DIAG_DECLARE_FUNCTION("dbHousekeeping");
    
    E_CND(selectExpiredStmt && deleteExpiredStmt && nextExpirationStmt && countByFuncIdStmt && deleteExpiredFrwrdStmt && nextExpirationFrwrdStmt);

    DIAG_LOG_INFO(g_rnc_diag_handle, ("%s -> Start.", ((uint32_t)NULL==(uint32_t)data)?"Timer":(((void*)0xA5A5A5A5==data)?"timeAvailable":"Call")));
    RNC_MT_DelayedCallCancel( &This.houseKeepDelayH, false );
    stat = SYSTEMTIME_GetTime( &systemtime ); E_AB(stat); /* If systemtime not ready */

    DIAG_LOG_INFO(g_rnc_diag_handle, ("systemtime:%d", systemtime));
    /* set next expired */
    /* get next expired time */
    stat = DBENGINE_API_Reset( nextExpirationStmt ); E_AB(stat);
    stat = DBENGINE_API_BindInt( nextExpirationStmt, 1, systemtime ); E_AB(stat);
    stat = DBENGINE_API_Step( nextExpirationStmt ); E_AB(stat);
    stat = DBENGINE_API_ColumnType( nextExpirationStmt, 0, &colType ); E_AB(stat);
    if( DBENGINE_API_ColTypeNull != colType )
    {
        /* Column indexing starts with 0 */
        stat = DBENGINE_API_ColumnInt( nextExpirationStmt, 0, (int32_t*)&expiration ); E_AB(stat);
        if( expiration >= systemtime )
        {
            delay = ( expiration - systemtime ) * MSEC;
            delay = ( RNC_MT_MAX_DELAY_MS < delay ) ? RNC_MT_MAX_DELAY_MS : delay;
        }
        else
        {
            delay = RNC_MT_MAX_DELAY_MS;
        }
    }
    else
    {
        DIAG_LOG_INFO(g_rnc_diag_handle, ("Messages: No have next expiration time."));
    }

    stat = DBENGINE_API_Reset( nextExpirationFrwrdStmt ); E_AB(stat);
    stat = DBENGINE_API_BindInt( nextExpirationFrwrdStmt, 1, systemtime ); E_AB(stat);
    stat = DBENGINE_API_Step( nextExpirationFrwrdStmt ); E_AB(stat);
    stat = DBENGINE_API_ColumnType( nextExpirationFrwrdStmt, 0, &colType ); E_AB(stat);
    if( DBENGINE_API_ColTypeNull != colType )
    {
        /* Column indexing starts with 0 */
        stat = DBENGINE_API_ColumnInt( nextExpirationFrwrdStmt, 0, (int32_t*)&expiration ); E_AB(stat);
        if( expiration >= systemtime )
        {
            delayFrwrd = ( expiration - systemtime ) * MSEC;
            delayFrwrd = ( RNC_MT_MAX_DELAY_MS < delayFrwrd ) ? RNC_MT_MAX_DELAY_MS : delayFrwrd;
        }
        else
        {
            delayFrwrd = RNC_MT_MAX_DELAY_MS;
        }
    }
    else
    {
        DIAG_LOG_INFO(g_rnc_diag_handle, ("Forwarder: No have next expiration time."));
    }

    delay = ( delay < delayFrwrd ) ? delay : delayFrwrd;
    if( BAD_DELAY != delay )
    {
        DIAG_LOG_INFO(g_rnc_diag_handle, ("Next DB housekeeping after %u mSec", delay));
        (void)RNC_MT_DelayedCallByRef( dbHousekeeping, NULL, delay, &This.houseKeepDelayH );
    }

    /* Select all expired messages */
    stat = DBENGINE_API_Reset( selectExpiredStmt ); E_AB(stat);
    stat = DBENGINE_API_BindInt( selectExpiredStmt, 1, systemtime ); E_AB(stat);
    for( i = 0u; i < RNC_MSGBOX_MAX_CLIENTS; i++ )
    {
        stat = DBENGINE_API_Step( selectExpiredStmt ); E_AB(stat);
        if( DBENGINE_API_STATUS_ROW != stat )
        {
            break;
        }
        /* Column indexing starts with 0 */
        stat = DBENGINE_API_ColumnInt( selectExpiredStmt, 0, (int32_t*)&funcIDs[i] ); E_AB(stat);
        DIAG_LOG_INFO(g_rnc_diag_handle, ("functionID:0x%04X Message expired!", funcIDs[i]));
    }
    if( i != 0u )
    {
        /* delete expired msg */
        stat = DBENGINE_API_Reset( deleteExpiredStmt ); E_AB(stat);
        stat = DBENGINE_API_BindInt( deleteExpiredStmt, 1, systemtime ); E_AB(stat);
        stat = DBENGINE_API_Step( deleteExpiredStmt ); E_AB(stat);

        /* funcIDs !!! notificatoin? */
        for( k = 0u; k < i; k++ )
        {
            stat = DBENGINE_API_Reset( countByFuncIdStmt ); E_AB(stat);
            stat = DBENGINE_API_BindInt( countByFuncIdStmt, 1, funcIDs[ k ] ); E_AB(stat);
            stat = DBENGINE_API_Step( countByFuncIdStmt ); E_AB(stat);
            n = 0u;
            stat = DBENGINE_API_ColumnInt( countByFuncIdStmt, 0, (int32_t*)&n ); E_AB(stat);
            et = ( 0 == n ) ? E_RNC_MSG_EVENT_TYPE_EMPTY_STORAGE : E_RNC_MSG_EVENT_TYPE_MESSAGE_EXPIRED;
            DIAG_LOG_INFO(g_rnc_diag_handle, ("Notify E_RNC_MSG_EVENT_TYPE_%s for funcID:0x%04X",
                                                                    (( 0 == n )?"EMPTY_STORAGE":"MESSAGE_EXPIRED"),
                                                                    (TMS_MSG_TARGET_ID)funcIDs[ k ]));
            stat = RNC_MSGBOX_CLIENTS_DeliverEventByFunctionID( (TMS_MSG_TARGET_ID)funcIDs[ k ],
                                                                et,
                                                                NULL, RNC_MSG_H_ILLEGAL );
        }
    }
    else
    {
        DIAG_LOG_INFO(g_rnc_diag_handle, ("No have expired messages."));
    }

    /* delete expired forwarders */
    stat = DBENGINE_API_Reset( deleteExpiredFrwrdStmt ); E_AB(stat);
    stat = DBENGINE_API_BindInt( deleteExpiredFrwrdStmt, 1, systemtime ); E_AB(stat);
    stat = DBENGINE_API_Step( deleteExpiredFrwrdStmt ); E_AB(stat);

E_EXIT:
    (void)DBENGINE_API_Reset( selectExpiredStmt );
    (void)DBENGINE_API_Reset( deleteExpiredStmt );
    (void)DBENGINE_API_Reset( nextExpirationStmt );
    (void)DBENGINE_API_Reset( countByFuncIdStmt );
    (void)DBENGINE_API_Reset( deleteExpiredFrwrdStmt );
    (void)DBENGINE_API_Reset( nextExpirationFrwrdStmt );
}

static void dbHousekeepingStart(void *data, size_t dataLen)
{
    DIAG_DECLARE_FUNCTION("dbHousekeepingStart");
    E_CND(IN_RNC_MAIN_THREAD);

    dbHousekeeping( (void*)0xA5A5A5A5, 0 );
E_EXIT:
    return;
}

static void dbNotifyIfEmpty(uint32_t func_id)
{
    SYSTEM_STATUS           stat = RNC_MSG_STATUS_OK;
    DBENGINE_API_Stmt       *countByFuncIdStmt  = getStmtH(RNC_MBOX_STMT_GET_COUNT_BY_FUNC_ID);
    uint32_t                n = 0u;
    DIAG_DECLARE_FUNCTION("dbNotifyIfEmpty");

    E_CND(countByFuncIdStmt);
    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start. funcID:0x%08X", func_id));

    /* func_id!!! notificatoin? */
    stat = DBENGINE_API_Reset( countByFuncIdStmt ); E_AB(stat);
    stat = DBENGINE_API_BindInt( countByFuncIdStmt, 1, func_id ); E_AB(stat);
    stat = DBENGINE_API_Step( countByFuncIdStmt ); E_AB(stat);
    n = 0u;
    stat = DBENGINE_API_ColumnInt( countByFuncIdStmt, 0, (int32_t*)&n ); E_AB(stat);
    if( 0 == n )
    {
        DIAG_LOG_INFO(g_rnc_diag_handle, ("Notify EMPTY_STORAGE for funcID:0x%04X", (TMS_MSG_TARGET_ID)func_id));
        stat = RNC_MSGBOX_CLIENTS_DeliverEventByFunctionID( (TMS_MSG_TARGET_ID)func_id,
                                                            E_RNC_MSG_EVENT_TYPE_EMPTY_STORAGE,
                                                            NULL, RNC_MSG_H_ILLEGAL );
    }

E_EXIT:
    (void)DBENGINE_API_Reset( countByFuncIdStmt );
}

static void dbControlSize(void)
{
    SYSTEM_STATUS           stat = RNC_MSG_STATUS_OK;
    DBENGINE_API_Stmt       *getDbUndeliveredMessagesSizeStmt  = getStmtH(RNC_MBOX_STMT_GET_DB_UNDELIVERED_SIZE);
    DBENGINE_API_Stmt       *deleteOldestFromDbUndeliveredMessagesStmt  = getStmtH(RNC_MBOX_STMT_DELETE_DB_UNDELIVERED);
    DBENGINE_API_Stmt       *getDbAttainedHeadersSizeStmt  = getStmtH(RNC_MBOX_STMT_GET_DB_ATTAINED_SIZE);
    DBENGINE_API_Stmt       *deleteOldestFromDbAttainedHeadersStmt  = getStmtH(RNC_MBOX_STMT_DELETE_DB_ATTAINED);
    int32_t                 curr_num;
    int32_t                 num_4_del;
    int32_t                 max_num;
    DIAG_DECLARE_FUNCTION("dbControlSize");

    E_CND(getDbUndeliveredMessagesSizeStmt && deleteOldestFromDbUndeliveredMessagesStmt && getDbAttainedHeadersSizeStmt && deleteOldestFromDbAttainedHeadersStmt);
    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start"));
    E_AB_CND(0<RNC_UTILS_GetDbUndeliveredMessagesMaxSize(DB_MAX_SIZE));
    E_AB_CND(0<RNC_UTILS_GetDbAttainedHeadersMaxSize(DB_MAX_SIZE));

    /* get DB Undelivered Messages current size */
    stat = DBENGINE_API_Reset( getDbUndeliveredMessagesSizeStmt ); E_AB(stat);
    stat = DBENGINE_API_Step( getDbUndeliveredMessagesSizeStmt ); E(stat);
    /* Column indexing starts with 0 */
    stat = DBENGINE_API_ColumnInt( getDbUndeliveredMessagesSizeStmt, 0, &curr_num ); E_AB(stat);
    max_num = RNC_UTILS_GetDbUndeliveredMessagesMaxSize(DB_MAX_SIZE);
    num_4_del = curr_num - max_num;
    /* delete oldest messages from DB Undelivered Messages, if need */
    if( num_4_del > 0 )
    {
        DIAG_LOG_INFO(g_rnc_diag_handle, ("Need delete %d oldest message[s] from %d DB Undelivered Messages", num_4_del, curr_num));
        stat = DBENGINE_API_Reset( deleteOldestFromDbUndeliveredMessagesStmt ); E_AB(stat);
        stat = DBENGINE_API_BindInt( deleteOldestFromDbUndeliveredMessagesStmt, 1, num_4_del ); E_AB(stat);
        stat = DBENGINE_API_Step( deleteOldestFromDbUndeliveredMessagesStmt ); E_AB(stat);
    }
    else
    {
        DIAG_LOG_INFO(g_rnc_diag_handle, ("DB Undelivered Messages -- %d records", curr_num));
    }

    /* get DB Attained Headers current size */
    stat = DBENGINE_API_Reset( getDbAttainedHeadersSizeStmt ); E_AB(stat);
    stat = DBENGINE_API_Step( getDbAttainedHeadersSizeStmt ); E(stat);
    /* Column indexing starts with 0 */
    stat = DBENGINE_API_ColumnInt( getDbAttainedHeadersSizeStmt, 0, &curr_num ); E_AB(stat);
    max_num = RNC_UTILS_GetDbAttainedHeadersMaxSize(DB_MAX_SIZE);
    num_4_del = curr_num - max_num;
    /* delete oldest messages from DB Attained Headers, if need */
    if( num_4_del > 0 )
    {
        DIAG_LOG_INFO(g_rnc_diag_handle, ("Need delete %d oldest message[s] from %d DB Attained Headers", num_4_del, curr_num));
        stat = DBENGINE_API_Reset( deleteOldestFromDbAttainedHeadersStmt ); E_AB(stat);
        stat = DBENGINE_API_BindInt( deleteOldestFromDbAttainedHeadersStmt, 1, num_4_del ); E_AB(stat);
        stat = DBENGINE_API_Step( deleteOldestFromDbAttainedHeadersStmt ); E_AB(stat);
    }
    else
    {
        DIAG_LOG_INFO(g_rnc_diag_handle, ("DB Attained Headers -- %d records", curr_num));
    }

E_EXIT:
    (void)DBENGINE_API_Reset( getDbUndeliveredMessagesSizeStmt );
    (void)DBENGINE_API_Reset( deleteOldestFromDbUndeliveredMessagesStmt );
    (void)DBENGINE_API_Reset( getDbAttainedHeadersSizeStmt );
    (void)DBENGINE_API_Reset( deleteOldestFromDbAttainedHeadersStmt );
}

static RNC_MSG_STAT MSGBOX_DBE_CreateSampleVersionTable(void)
{
    SYSTEM_STATUS         stat = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("MSGBOX_DBE_CreateSampleVersionTable");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start"));
    /* table "VersionAndHistoryData" */
    stat = DBENGINE_API_Exec( This.ctx,
                             "CREATE TABLE IF NOT EXISTS VersionAndHistoryData ("
                             "handle INTEGER PRIMARY KEY AUTOINCREMENT," /* handle EQ rowid. 32 bits is enough for 10 years... */
                             "MajorVersion INTEGER,"
                             "MinorVersion INTEGER,"
                             "TimeStamp INTEGER,"
                             "Comment TEXT NOT NULL);",
                             NULL, NULL, NULL ); E(stat);

E_EXIT:
    return stat;
}

static RNC_MSG_STAT MSGBOX_DBE_CreateSampleMessagesTable(void)
{
    SYSTEM_STATUS         stat = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("MSGBOX_DBE_CreateSampleMessagesTable");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start"));

    /* table "Messages" */
    stat = DBENGINE_API_Exec( This.ctx,
                             "CREATE TABLE IF NOT EXISTS Messages ("
                             "message_handle INTEGER PRIMARY KEY AUTOINCREMENT," /* message_handle EQ rowid.
                                                                                  32 bits is enough for 10 years
                                                                                  of continuous functioning
                                                                                  (6 messages per second) */
                             "initiation INTEGER,"
                             "expiration INTEGER,"
                             "function_id INTEGER,"
                             "msg_id INTEGER,"
                             "delivered INTEGER,"
                             "body BLOB,"
                             "read_status INTEGER,"
                             "initiation_millisecond INTEGER);",
                             NULL, NULL, NULL ); E(stat);

E_EXIT:
    return stat;
}

static RNC_MSG_STAT MSGBOX_DBE_CreateSampleForwarderTable(void)
{
    SYSTEM_STATUS         stat = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("MSGBOX_DBE_CreateSampleForwarderTable");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start"));

    /* table "Messages" */
    stat = DBENGINE_API_Exec( This.ctx,
                             "CREATE TABLE IF NOT EXISTS Forwarder (stbID INTEGER PRIMARY KEY,"
                                                                   "expiration INTEGER);",
                             NULL, NULL, NULL ); E(stat);

E_EXIT:
    return stat;
}

static RNC_MSG_STAT MSGBOX_DBE_PrepareStmt(void)
{
    SYSTEM_STATUS     stat = RNC_MSG_STATUS_OK;
    int                i;
    DIAG_DECLARE_FUNCTION("MSGBOX_DBE_PrepareStmt");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start"));

    for( i = 0 ; i < NUM_STMT ; i++ )
    {
        if( NULL == This.stmtH[i] )
        {
            stat = DBENGINE_API_Prepare( This.ctx, This.pMboxStmt[i].sql, -1, &This.stmtH[i], NULL );
            if(!SYSTEM_STATUS_IS_OK(stat))
            {
                DIAG_LOG_ERROR(g_rnc_diag_handle, ("failed preparing stmt %d). ID:%d", i, This.pMboxStmt[i].id));
                E_GO;
            }
        }
    }
    This.StmtsPrepared = true;

E_EXIT:
    return stat;
}

static RNC_MSG_STAT MSGBOX_DBE_CheckDbVersion(RNC_DB_VERSION *dbMinimumRequiredVer)
{
    SYSTEM_STATUS         stat = RNC_MSG_STATUS_OK;
    RNC_DB_VERSION        CurrentDbVer;
    DIAG_DECLARE_FUNCTION("MSGBOX_DBE_CheckDbVersion");

    E_AB_SET(NULL != dbMinimumRequiredVer, stat, RNC_MSG_STATUS_FAILURE);
    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start"));

    /* check version. set 0.0 if not exist */
    memset( &CurrentDbVer, 0, sizeof(RNC_DB_VERSION) );
    MSGBOX_DBE_GetDbVersion( &CurrentDbVer );
    if( ( CurrentDbVer.MajorVersion != dbMinimumRequiredVer->MajorVersion ) ||
        ( CurrentDbVer.MinorVersion != dbMinimumRequiredVer->MinorVersion ) )
    {
        stat = MSGBOX_DBE_UpgradeDb( &CurrentDbVer, dbMinimumRequiredVer ); E(stat);
    }
    else
    {
        stat = MSGBOX_DBE_PrepareStmt(); E(stat);
    }
    /* without print !!! */

E_EXIT:
    return stat;
}

static RNC_MSG_STAT MSGBOX_DBE_UpgradeDb(RNC_DB_VERSION *dbFromVer,RNC_DB_VERSION *dbToVer)
{
    SYSTEM_STATUS        stat = RNC_MSG_STATUS_OK;
    SYSTEM_STATUS        sysemtime_stat = RNC_MSG_STATUS_OK;
    SYSTEMTIME_TIMEDATE    systemtime = SYSTEMTIME_TIMEDATE_INVALID;
    bool                bAddVersion = false;
    static char            buffer[ SYSTEMTIME_MIN_STRING_BUFFER_SIZE ];
    int32_t                size = SYSTEMTIME_MIN_STRING_BUFFER_SIZE;
    size_t                len = 0;
    DIAG_DECLARE_FUNCTION("MSGBOX_DBE_UpgradeDb");

    switch( dbFromVer->MajorVersion )
    {
    case 0:
           /* upgrade "Messages" */
           stat = DBENGINE_API_Exec( This.ctx,
#ifdef DROP_TABLE
                                       "DROP TABLE Messages;",
#else
                                       "ALTER TABLE Messages ADD COLUMN read_status INTEGER DEFAULT 0;",
#endif
                                       NULL, NULL, NULL );
           DIAG_LOG_INFO(g_rnc_diag_handle, ("Exec \""
#ifdef DROP_TABLE
                                               "DROP TABLE Messages;"
#else
                                               "ALTER TABLE Messages ADD COLUMN read_status INTEGER DEFAULT 0;"
#endif
                                               "\" return 0x%08X", stat));
           if( DBENGINE_API_STATUS_DUPLICATE_COLUMN_NAME == stat )
           {
               stat = DBENGINE_API_STATUS_OK;
               /* initial version */
               len += snprintf( &(dbToVer->Comment[ len ]), MAX_VERSION_COMMENT_LEN, "%s",
                               "New DB, initial version. " );
               E_CND(MAX_VERSION_COMMENT_LEN>=len);
           }
           else
           {
               E(stat);
               /* upgrade "Messages". Add "ReadStatus" column */
               len += snprintf( &(dbToVer->Comment[ len ]), MAX_VERSION_COMMENT_LEN, "%s",
                               "+ \'VersionAndHistoryData\' table. Upgrade \'Messages\': + \'ReadStatus\' column. " );
               E_CND(MAX_VERSION_COMMENT_LEN>=len);
           }

#ifdef DROP_TABLE
           /* create new table "Messages" */
           stat = MSGBOX_DBE_CreateSampleMessagesTable();  E(stat);
#endif

           bAddVersion = true;
    /* NOTE: the break is not missing as if we in version 0 we needed to do all other upgrade also */    
    case 1:
        /* Add "Forwarder" table. */
           stat = MSGBOX_DBE_CreateSampleForwarderTable();  E(stat);
        len += snprintf( &(dbToVer->Comment[ len ]), MAX_VERSION_COMMENT_LEN, "%s",
                        "+ \'Forwarder\' table. " );
        E_CND(MAX_VERSION_COMMENT_LEN>=len);
           bAddVersion = true;
    /* NOTE: the break is not missing as if we in version 0 we needed to do all other upgrade also */    
    case 2:
        if( ( dbFromVer->MajorVersion <= 1 ) ||
            ( dbFromVer->MajorVersion == 2 && dbFromVer->MinorVersion == 0 ) ) 
        {
            stat = DBENGINE_API_Exec( This.ctx,
                    "ALTER TABLE Messages ADD COLUMN initiation_millisecond INTEGER DEFAULT 0;",
                    NULL, NULL, NULL );
            DIAG_LOG_INFO(g_rnc_diag_handle, ("Exec \""
                        "ALTER TABLE Messages ADD COLUMN initiation_millisecond INTEGER DEFAULT 0;"
                        "\" return 0x%08X", stat));
        }
        bAddVersion = true;
        break;
    default:
           DIAG_LOG_INFO(g_rnc_diag_handle, ("Undefined DB upgrade!"));
        break;
    }

    if( bAddVersion )
    {
           stat = MSGBOX_DBE_PrepareStmt(); E(stat);
        systemtime = SYSTEMTIME_TIMEDATE_INVALID;
        stat = SYSTEMTIME_GetTime( &systemtime ); E(stat);
        dbToVer->TimeStamp = systemtime;
        stat = MSGBOX_DBE_AddDbVersion( dbToVer ); E(stat);

        sysemtime_stat = SYSTEMTIME_DebugString( (SYSTEMTIME_TIMEDATE)dbFromVer->TimeStamp, buffer, &size );
        DIAG_LOG_INFO(g_rnc_diag_handle, ("stat:0x%08X",stat));
        stat = RNC_MSG_STATUS_OK;

        DIAG_LOG_INFO(g_rnc_diag_handle, ("=== RNC DB file Upgraded FROM Version ===="));
        DIAG_LOG_INFO(g_rnc_diag_handle, ("file \"%s\"", This.dbFileName));
        if( IS_OK(sysemtime_stat) )
        {
            DIAG_LOG_INFO(g_rnc_diag_handle, ("v%d.%d created %s", dbFromVer->MajorVersion, dbFromVer->MinorVersion, buffer));
            DIAG_LOG_INFO(g_rnc_diag_handle, ("comment \"%s\"", dbFromVer->Comment));
        }
        else
        {
            DIAG_LOG_INFO(g_rnc_diag_handle, ("\"%s\"", dbFromVer->Comment));
        }
        DIAG_LOG_INFO(g_rnc_diag_handle, ("=========================================="));
    }

E_EXIT:
    DIAG_LOG_MIL(g_rnc_diag_handle, ("Upgrade Db from V%d.%d to V%d.%d return 0x%08X",
                                    dbFromVer->MajorVersion, dbFromVer->MinorVersion,
                                    dbToVer->MajorVersion, dbToVer->MinorVersion,
                                    stat));
    return stat;
}

static int MSGBOX_DBE_Cb_GetDbVersion(void *userdata, int nValues, char **values, char **columns)
{
    RNC_DB_VERSION    *ret = (RNC_DB_VERSION*)userdata;
    DIAG_DECLARE_FUNCTION("MSGBOX_DBE_Cb_GetDbVersion");

    E_AB_CND( NULL != ret );
    E_CND( 5 == nValues );
    E_CND( values[ 0 ] && values[ 1 ] && values[ 2 ] && values[ 3 ] && values[ 4 ] );
    DIAG_LOG_INFO(g_rnc_diag_handle, ("get..."));

    ret->handle = strtol( values[ 0 ], NULL, 10 );
       ret->MajorVersion = strtol( values[ 1 ], NULL, 10 );
       ret->MinorVersion = strtol( values[ 2 ], NULL, 10 );
       ret->TimeStamp = strtol( values[ 3 ], NULL, 10 );
    strncpy( (char*)ret->Comment, values[ 4 ], MAX_VERSION_COMMENT_LEN );

E_EXIT:
    return 0;
}

static void MSGBOX_DBE_GetDbVersion(RNC_DB_VERSION *dbv)
{
    SYSTEM_STATUS    stat = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("MSGBOX_DBE_GetDbVersion");

    E_AB_SET(NULL != dbv, stat, RNC_MSG_STATUS_FAILURE);

    /* initial version */
    dbv->MajorVersion = 0;
    dbv->MinorVersion = 0;
    dbv->TimeStamp = SYSTEMTIME_TIMEDATE_INVALID;
    strncpy( (char*)dbv->Comment, "version is not present...", MAX_VERSION_COMMENT_LEN );

    stat = DBENGINE_API_Exec( This.ctx,
                            "SELECT handle, MajorVersion, MinorVersion, TimeStamp, Comment FROM VersionAndHistoryData "
                            "WHERE handle=(SELECT MAX(handle) FROM VersionAndHistoryData); ",
                            MSGBOX_DBE_Cb_GetDbVersion,
                            dbv,
                            NULL ); E(stat);

E_EXIT:
    return;
}

static RNC_MSG_STAT MSGBOX_DBE_AddDbVersion(RNC_DB_VERSION *dbv)
{
    SYSTEM_STATUS stat = RNC_MSG_STATUS_OK;
    DBENGINE_API_Stmt* insertDbVersionStmt = getStmtH(RNC_MBOX_STMT_VER_DATA_INSERT_VERSION);
    DIAG_DECLARE_FUNCTION("MSGBOX_DBE_AddDbVersion");

    E_SET(insertDbVersionStmt, stat, RNC_MSG_STATUS_FAILURE);
    /* add without any check */
    E_AB_SET(NULL != dbv, stat, RNC_MSG_STATUS_FAILURE);

    stat = DBENGINE_API_Reset(insertDbVersionStmt); E_AB(stat);
    stat = DBENGINE_API_BindInt(insertDbVersionStmt, 1, dbv->MajorVersion ); E_AB(stat);
    stat = DBENGINE_API_BindInt(insertDbVersionStmt, 2, dbv->MinorVersion ); E_AB(stat);
    stat = DBENGINE_API_BindInt(insertDbVersionStmt, 3, NORMAL_TIMEDATE_DB( dbv->TimeStamp )); E_AB(stat);
    stat = DBENGINE_API_BindText(insertDbVersionStmt, 4, (const char*)dbv->Comment, strlen(dbv->Comment)); E_AB(stat);
    stat = DBENGINE_API_Step(insertDbVersionStmt); E(stat);

E_EXIT:
    (void)DBENGINE_API_Reset(insertDbVersionStmt);
    return stat;
}

static void MSGBOX_DBE_PrintDbVersion(void)
{
    static char        buffer[ SYSTEMTIME_MIN_STRING_BUFFER_SIZE ];
    int32_t            size = SYSTEMTIME_MIN_STRING_BUFFER_SIZE;
    RNC_DB_VERSION    DbVer;
    DIAG_DECLARE_FUNCTION("MSGBOX_DBE_PrintDbVersion");

    memset( &DbVer, 0, sizeof(RNC_DB_VERSION) );
    MSGBOX_DBE_GetDbVersion( &DbVer );
    (void)SYSTEMTIME_DebugString( (SYSTEMTIME_TIMEDATE)DbVer.TimeStamp, buffer, &size );

    DIAG_LOG_INFO(g_rnc_diag_handle, ("=== RNC DB file Current Version =========="));
    DIAG_LOG_INFO(g_rnc_diag_handle, ("file \"%s\"", This.dbFileName));
    DIAG_LOG_INFO(g_rnc_diag_handle, ("v%d.%d created %s", DbVer.MajorVersion, DbVer.MinorVersion, buffer));
    DIAG_LOG_INFO(g_rnc_diag_handle, ("comment \"%s\"", DbVer.Comment));
    DIAG_LOG_INFO(g_rnc_diag_handle, ("=========================================="));
}

/** Public Functions **/
static RNC_MSG_STAT MSGBOX_DBE_Init(void)
{
    SYSTEM_STATUS     stat = RNC_MSG_STATUS_OK;
    const char        *dbPath = RNC_UTILS_GetDBPath();
    int                k;
    DIAG_DECLARE_FUNCTION("MSGBOX_DBE_Init");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start"));
    /* init This */
    This.StmtsPrepared = false;
    This.ctx = NULL;
    memset( This.dbFileName, 0, sizeof(This.dbFileName) );
    This.dbe_api_init = 0;
    This.houseKeepDelayH = RNC_MT_DELAYED_CALL_NULL;
    memset( &This.stmtH, 0, sizeof(This.stmtH) );
    This.pMboxStmt = &(g_mboxStmt[ 0 ]);
    /* */
    E_SET(NULL != dbPath, stat, RNC_MSG_STATUS_FAILURE);

    stat = DBENGINE_API_Init(); E_AB(stat);
    This.dbe_api_init = 1;
    k = ( strlen(dbPath) > 0 ) ? ( strlen(dbPath) - 1 ) : 0;
    snprintf(This.dbFileName, sizeof(This.dbFileName), "%s%srnc_mbox.db",dbPath,(dbPath[k]!='/')?"/":"");
    stat = DBENGINE_API_Open(This.dbFileName, &This.ctx); E_AB(stat);
    stat = DBENGINE_API_Exec(This.ctx, "PRAGMA INTEGRITY_CHECK=0",
                             integrityCheckCB, NULL, NULL);
    if(!SYSTEM_STATUS_IS_OK(stat))
    {
        DIAG_LOG_WARN(g_rnc_diag_handle, ("corrupted db file - recreating"));
        (void)DBENGINE_API_Close(This.ctx);
        This.ctx = NULL;
        unlink(This.dbFileName);
        stat = DBENGINE_API_Open(This.dbFileName, &This.ctx); E_AB(stat);
    }

    stat = MSGBOX_DBE_CreateSampleVersionTable(); E(stat);
    stat = MSGBOX_DBE_CreateSampleMessagesTable(); E(stat);
    DIAG_LOG_INFO(g_rnc_diag_handle, ("OK"));
    stat = RNC_MSG_STATUS_OK;

E_EXIT:
    if(RNC_MSG_STATUS_OK != stat)
    {
        (void)MSGBOX_DBE_Term();
    }
    
    return stat;
}

static RNC_MSG_STAT MSGBOX_DBE_Term(void)
{
    int i;

    if( RNC_MT_DELAYED_CALL_NULL != This.houseKeepDelayH )
    {
        RNC_MT_DelayedCallCancel( &This.houseKeepDelayH, true );
    }

    for( i = 0 ; i < NUM_STMT ; i++ )
    {
        if( NULL != This.stmtH[i] )
        {
            (void)DBENGINE_API_Finalize(This.stmtH[i]);
            This.stmtH[i] = NULL;
        }
    }
    This.StmtsPrepared = false;
    
    if( NULL != This.ctx )
    {
        (void)DBENGINE_API_Close(This.ctx);
        This.ctx = NULL;
    }

    if( 0 != This.dbe_api_init )
    {
        (void)DBENGINE_API_Terminate();
        This.dbe_api_init = 0;
    }

    return RNC_MSG_STATUS_OK;
}

static RNC_MSG_STAT MSGBOX_DBE_AddMessage(RNC_MSGBOX_MSG *msg)
{
    SYSTEM_STATUS        stat = RNC_MSG_STATUS_OK;
    SYSTEMTIME_TIMEDATE systemtime = SYSTEMTIME_TIMEDATE_INVALID;
    int                 skip = 0;
    int32_t             msgH;
    DBENGINE_API_Stmt*    delBeforeStmt = getStmtH(RNC_MBOX_STMT_DELETE_OLDER_BEFORE_INSERT);
    DBENGINE_API_Stmt*    findStmt = getStmtH(RNC_MBOX_STMT_CHECK_BEFORE_INSERT);
    DBENGINE_API_Stmt*    insertStmt = getStmtH(RNC_MBOX_STMT_INSERT);
    DBENGINE_API_Stmt*    idStmt = getStmtH(RNC_MBOX_STMT_LAST_INSERT_ID);
    DIAG_DECLARE_FUNCTION("MSGBOX_DBE_AddMessage");

    E_SET(IN_RNC_MAIN_THREAD, stat, RNC_MSG_STATUS_FAILURE);
    E_SET(delBeforeStmt && findStmt && insertStmt && idStmt, stat, RNC_MSG_STATUS_FAILURE);

    if( 0u < NORMAL_TIMEDATE_DB( msg->expiration ) )
    {
        /* Real expiration time */
        stat = SYSTEMTIME_GetTime( &systemtime ); E_AB(stat); /* If systemtime not ready */
        if( msg->expiration <= systemtime )
        {
            DIAG_LOG_INFO(g_rnc_diag_handle, ("func_id=%d and msg_id=%d EXPIRED! (current_time:0x%08X >= expiration:0x%08X)", msg->function_id, msg->message_id, systemtime, msg->expiration));
            skip = 1;
        }
    }

    if( !skip && ( ILLEGAL_MESSAGE_ID != msg->message_id ) )
    {
        stat = DBENGINE_API_Reset(delBeforeStmt); E_AB(stat);
        stat = DBENGINE_API_BindInt(delBeforeStmt, 1, msg->function_id); E_AB(stat);
        stat = DBENGINE_API_BindInt(delBeforeStmt, 2, msg->message_id); E_AB(stat);
        stat = DBENGINE_API_BindInt(delBeforeStmt, 3, NORMAL_TIMEDATE_DB( msg->initiation )); E_AB(stat);
        stat = DBENGINE_API_BindInt(delBeforeStmt, 4, msg->initiation_millisecond ); E_AB(stat);
        stat = DBENGINE_API_Step(delBeforeStmt); E_AB(stat);

        stat = DBENGINE_API_Reset(findStmt); E_AB(stat);
        stat = DBENGINE_API_BindInt(findStmt, 1, msg->function_id); E_AB(stat);
        stat = DBENGINE_API_BindInt(findStmt, 2, msg->message_id); E_AB(stat);
        stat = DBENGINE_API_Step(findStmt); E_AB(stat);
        if( DBENGINE_API_STATUS_ROW == stat )
        {
            stat = DBENGINE_API_Step(findStmt); E_AB(stat);
            E_AB_CND(DBENGINE_API_STATUS_DONE==stat);
            DIAG_LOG_INFO(g_rnc_diag_handle, ("func_id=%d and msg_id=%d already in DB MsgBox", msg->function_id, msg->message_id));
            skip = 1;
        }
    }

    if( !skip )
    {
        DIAG_LOG_INFO(g_rnc_diag_handle, ("func_id:%d msg_id:%d blob@%p size:%d initiation_Sec:0x%08X initiation_mSec:0x%04X expiration:0x%08X",
                          msg->function_id, msg->message_id,
                          msg->msg_body_p, msg->body_size,
                          msg->initiation, msg->initiation_millisecond,
                          msg->expiration));

        stat = DBENGINE_API_Reset(insertStmt); E_AB(stat);
        stat = DBENGINE_API_BindInt(insertStmt, 1, NORMAL_TIMEDATE_DB( msg->initiation )); E_AB(stat);
        stat = DBENGINE_API_BindInt(insertStmt, 2, msg->initiation_millisecond ); E_AB(stat);
        stat = DBENGINE_API_BindInt(insertStmt, 3, NORMAL_TIMEDATE_DB( msg->expiration )); E_AB(stat);
        /* For fixing Warning Type - [[-Wpointer-sign]] */
        #ifdef  ENABLE_LP64_SUPPORT
        stat = DBENGINE_API_BindInt(insertStmt, 4, (uintptr_t *)msg->function_id); 
        #else
        stat = DBENGINE_API_BindInt(insertStmt, 4, msg->function_id); 
        #endif /* ENABLE_LP64_SUPPORT */
         E_AB(stat);
        stat = DBENGINE_API_BindInt(insertStmt, 5, msg->message_id); E_AB(stat);
        /* For fixing Warning Type - [[-Wpointer-sign]] */
        #ifdef  ENABLE_LP64_SUPPORT
        stat = DBENGINE_API_BindBlob(insertStmt, 6, (char *)msg->msg_body_p, msg->body_size); E_AB(stat); 
        #else
        stat = DBENGINE_API_BindBlob(insertStmt, 6, msg->msg_body_p, msg->body_size); E_AB(stat); 
        #endif /* ENABLE_LP64_SUPPORT */
        stat = DBENGINE_API_Step(insertStmt); E_AB(stat);

        stat = DBENGINE_API_Reset(idStmt); E_AB(stat);
        stat = DBENGINE_API_Step(idStmt); E_AB(stat);
        /* Column indexing starts with 0 */
        stat = DBENGINE_API_ColumnInt(idStmt, 0, &msgH); E_AB(stat);
        DIAG_LOG_INFO(g_rnc_diag_handle, ("msgH=0x%08X", msgH));

        (void)RNC_MSGBOX_CLIENTS_DeliverEventByFunctionID(msg->function_id,
                                                          E_RNC_MSG_EVENT_TYPE_NEW_MSG, NULL,
                                                          msgH);
    }

    stat = RNC_MSG_STATUS_OK;

E_EXIT:
    /* calculate next expiration time */
    dbHousekeeping( (void*)0xFFFFFFFF, 0 );
    /*--------------------------------*/
    (void)DBENGINE_API_Reset(findStmt);
    (void)DBENGINE_API_Reset(insertStmt);
    (void)DBENGINE_API_Reset(idStmt);
    (void)DBENGINE_API_Reset(delBeforeStmt);
    RNC_MSGBOX_FreeMsg(msg);
    dbControlSize();
    RNC_MSGBOX_Dump( NUM_DUMPED_MSGS );
    return stat;
}

static RNC_MSG_STAT MSGBOX_DBE_GetBodySize (RNC_MSG_H msg_h, uint32_t *body_size)
{
    SYSTEM_STATUS stat = RNC_MSG_STATUS_OK;
    *body_size = 0U;
    DIAG_DECLARE_FUNCTION("MSGBOX_DBE_GetBodySize");

    E_SET(IN_RNC_MAIN_THREAD, stat, RNC_MSG_STATUS_FAILURE);

    stat = MSGBOX_DBE_CopyBodyToBuf(msg_h, (int*)body_size, NULL);
    if(RNC_MSG_STATUS_BUFFER_TOO_SMALL == stat)
    {
        stat = RNC_MSG_STATUS_OK;
    }

E_EXIT:
    return stat;
}

static RNC_MSG_STAT MSGBOX_DBE_CopyBodyToBuf (RNC_MSG_H msg_h, int *size , uint8_t *buffer)
{
    SYSTEM_STATUS stat = RNC_MSG_STATUS_OK;
    DBENGINE_API_Stmt* stmt = getStmtH(RNC_MBOX_STMT_FIND_MSG_BY_ID);    
    int tmpLen = *size;
    DBENGINE_API_Blob blob = NULL;
    DIAG_DECLARE_FUNCTION("MSGBOX_DBE_CopyBodyToBuf");

    E_SET(IN_RNC_MAIN_THREAD, stat, RNC_MSG_STATUS_FAILURE);
    E_SET(stmt, stat, RNC_MSG_STATUS_FAILURE);

    stat = DBENGINE_API_Reset(stmt); E_AB(stat);
    stat = DBENGINE_API_BindInt(stmt, 1, (int32_t)msg_h); E_AB(stat);
    stat = DBENGINE_API_Step(stmt);
    E_SET(DBENGINE_API_STATUS_ROW == stat, stat, RNC_MSG_STATUS_INVALID_HANDLE);
    /* Column indexing starts with 0 */
    stat = DBENGINE_API_ColumnBytes(stmt, 2, size); E_AB(stat);
    if(*size>tmpLen)
    {
        stat = RNC_MSG_STATUS_BUFFER_TOO_SMALL;
        E_GO;
    }
    stat = DBENGINE_API_ColumnBlob(stmt, 2, &blob); E_AB(stat);
    memcpy(buffer, blob, *size);
    stat = RNC_MSG_STATUS_OK;

E_EXIT:
    (void)DBENGINE_API_Reset(stmt);
    return stat;
}

static RNC_MSG_STAT MSGBOX_DBE_GetMessageId (RNC_MSG_H msg_h, uint32_t *msg_id)
{
    SYSTEM_STATUS stat = RNC_MSG_STATUS_OK;
    DBENGINE_API_Stmt* stmt = getStmtH(RNC_MBOX_STMT_FIND_MSG_BY_ID);    
    DIAG_DECLARE_FUNCTION("MSGBOX_DBE_GetMessageId");

    E_SET(IN_RNC_MAIN_THREAD, stat, RNC_MSG_STATUS_FAILURE);
    E_SET(stmt, stat, RNC_MSG_STATUS_FAILURE);

    stat = DBENGINE_API_Reset(stmt); E_AB(stat);
    stat = DBENGINE_API_BindInt(stmt, 1, (int32_t)msg_h); E_AB(stat);
    stat = DBENGINE_API_Step(stmt);
    E_SET(DBENGINE_API_STATUS_ROW == stat, stat, RNC_MSG_STATUS_INVALID_HANDLE);
    /* Column indexing starts with 0 */
    stat = DBENGINE_API_ColumnInt(stmt, 0, (int*)msg_id); E_AB(stat);
    stat = RNC_MSG_STATUS_OK;
    DIAG_LOG_INFO(g_rnc_diag_handle, ("msg_h=0x%08X, msg_id=0x%08X)", msg_h, msg_id));

E_EXIT:
    (void)DBENGINE_API_Reset(stmt);
    return stat;
}

static RNC_MSG_STAT MSGBOX_DBE_FreeHandle (RNC_MSG_H msg_h)
{
    SYSTEM_STATUS       stat = RNC_MSG_STATUS_OK;
    DBENGINE_API_Stmt   *findMsgStmt = getStmtH(RNC_MBOX_STMT_FIND_MSG_BY_ID);
    DBENGINE_API_Stmt   *delStmt = getStmtH(RNC_MBOX_STMT_DELETE_DELIVERED);
    DBENGINE_API_Stmt   *updateStmt = getStmtH(RNC_MBOX_STMT_UPDATE_DELIVERED);
    int32_t             func_id = 0;
    SYSTEMTIME_TIMEDATE systemtime = 0U;
    DIAG_DECLARE_FUNCTION("MSGBOX_DBE_FreeHandle");

    E_SET(IN_RNC_MAIN_THREAD, stat, RNC_MSG_STATUS_FAILURE);
    E_SET(delStmt && findMsgStmt && updateStmt, stat, RNC_MSG_STATUS_FAILURE);

    stat = SYSTEMTIME_GetTime(&systemtime);
    if( SYSTEMTIME_STATUS_OK != stat )
    {
        systemtime = 0U;
    }

    DIAG_LOG_INFO(g_rnc_diag_handle, ("msg_h=0x%08X(%d)", msg_h, msg_h));

    stat = DBENGINE_API_Reset(findMsgStmt); E_AB(stat);
    stat = DBENGINE_API_BindInt(findMsgStmt, 1, (int32_t)msg_h); E_AB(stat);
    stat = DBENGINE_API_Step(findMsgStmt); E_AB(stat);
    E_SET(stat==DBENGINE_API_STATUS_ROW,stat,RNC_MSG_STATUS_INVALID_HANDLE);
    /* Column indexing starts with 0 */
    stat = DBENGINE_API_ColumnInt(findMsgStmt, 1, &func_id); E_AB(stat);
    DIAG_LOG_INFO(g_rnc_diag_handle, ("funcID=0x%04X", func_id));

    stat = DBENGINE_API_Reset(delStmt); E_AB(stat);
    stat = DBENGINE_API_BindInt(delStmt, 1, (int32_t)msg_h); E_AB(stat);
    stat = DBENGINE_API_Step(delStmt); E_AB(stat);
    E_CND(DBENGINE_API_STATUS_DONE == stat);

    stat = DBENGINE_API_Reset(updateStmt); E_AB(stat);
    stat = DBENGINE_API_BindInt(updateStmt, 1, (int32_t)systemtime); E_AB(stat);
    stat = DBENGINE_API_BindInt(updateStmt, 2, (int32_t)msg_h); E_AB(stat);
    stat = DBENGINE_API_Step(updateStmt); E_AB(stat);
    E_CND(DBENGINE_API_STATUS_DONE == stat);

    stat = RNC_MSG_STATUS_OK;

E_EXIT:
    (void)DBENGINE_API_Reset(findMsgStmt);
    (void)DBENGINE_API_Reset(delStmt);
    (void)DBENGINE_API_Reset(updateStmt);
    /* dbControlSize(); */
    if( 0 != func_id )
    {
        dbNotifyIfEmpty( (uint32_t)func_id );
    }
    RNC_MSGBOX_Dump( NUM_DUMPED_MSGS );
    return stat;
}

static void MSGBOX_DBE_NotifyClientRegistered (uint32_t function_id)
{
    SYSTEM_STATUS        stat = RNC_MSG_STATUS_OK;
    DBENGINE_API_Stmt    *stmt = getStmtH(RNC_MBOX_STMT_FIND_UNDELIVERED);
    int32_t             msgH;
    int32_t             n = 0;
    DIAG_DECLARE_FUNCTION("MSGBOX_DBE_NotifyClientRegistered");

    E_SET(IN_RNC_MAIN_THREAD, stat, RNC_MSG_STATUS_FAILURE);
    E_SET_WARN_MSG(stmt, stat, RNC_MSG_STATUS_FAILURE,"DB wait to set the system time.");

    stat = DBENGINE_API_Reset(stmt); E_AB(stat);
    stat = DBENGINE_API_BindInt(stmt, 1, (int32_t)function_id); E_AB(stat);
    DIAG_LOG_INFO(g_rnc_diag_handle, ("binding funcID=0x%x to stmt=%p", function_id, stmt));
    while(1)
    {
        stat = DBENGINE_API_Step(stmt); E_AB(stat);
        if( DBENGINE_API_STATUS_DONE == stat )
        {
            break;
        }
        /* Column indexing starts with 0 */
        stat = DBENGINE_API_ColumnInt(stmt, 0, &msgH); E_AB(stat);
        DIAG_LOG_INFO(g_rnc_diag_handle, ("found undelivered message h:%d", msgH));
        (void)RNC_MSGBOX_CLIENTS_DeliverEventByFunctionID( (TMS_MSG_TARGET_ID)function_id,
                                                          E_RNC_MSG_EVENT_TYPE_NEW_MSG, NULL,
                                                          msgH );
        n++;
    }

    if( 0 == n )
    {
        DIAG_LOG_INFO(g_rnc_diag_handle, ("Notify EMPTY_STORAGE for funcID:0x%04X", (TMS_MSG_TARGET_ID)function_id));
        (void)RNC_MSGBOX_CLIENTS_DeliverEventByFunctionID( (TMS_MSG_TARGET_ID)function_id,
                                                           E_RNC_MSG_EVENT_TYPE_EMPTY_STORAGE, NULL,
                                                           RNC_MSG_H_ILLEGAL );
    }

E_EXIT:
    (void)DBENGINE_API_Reset(stmt);
}

static RNC_MSG_STAT MSGBOX_DBE_RetrieveOldestMessage(uint32_t function_id, RNC_MSG_H *msg_h)
{
    SYSTEM_STATUS           stat = RNC_MSG_STATUS_OK;
    DBENGINE_API_Stmt       *stmt = getStmtH(RNC_MBOX_STMT_RETRIVE_OLDEST_MESSAGE);
    DBENGINE_API_ColType    colType;
    DIAG_DECLARE_FUNCTION("MSGBOX_DBE_RetrieveOldestMessage");

    E_SET(IN_RNC_MAIN_THREAD, stat, RNC_MSG_STATUS_FAILURE);
    E_SET(stmt, stat, RNC_MSG_STATUS_FAILURE);

    stat = DBENGINE_API_Reset(stmt); E_AB(stat);
    stat = DBENGINE_API_BindInt(stmt, 1, (int32_t)function_id); E_AB(stat);
    stat = DBENGINE_API_Step(stmt); E_AB(stat);
    stat = DBENGINE_API_ColumnType( stmt, 0, &colType ); E_AB(stat);
    if( DBENGINE_API_ColTypeNull != colType )
    {
        /* Column indexing starts with 0 */
        stat = DBENGINE_API_ColumnInt(stmt, 0, (int*)msg_h); E_AB(stat);
    }
    else
    {
        DIAG_LOG_INFO(g_rnc_diag_handle, ("No have messages."));
        *msg_h = RNC_MSG_H_ILLEGAL;
    }
    stat = RNC_MSG_STATUS_OK;

E_EXIT:
    (void)DBENGINE_API_Reset(stmt);
    return stat;
}

/*===========================================================================*/
static RNC_MSG_STAT MSGBOX_DBE_GetNumMessagesBy(TMS_MSG_TARGET_ID function_id, uint32_t *num_msgs)
{
    RNC_MSG_STAT        stat = RNC_MSG_STATUS_OK;
    DBENGINE_API_Stmt   *countByFuncIdStmt  = getStmtH(RNC_MBOX_STMT_GET_COUNT_BY_FUNC_ID);
    uint32_t            n = 0u;
    DIAG_DECLARE_FUNCTION("MSGBOX_DBE_GetNumMessagesBy");

    E_SET(IN_RNC_MAIN_THREAD, stat, RNC_MSG_STATUS_FAILURE);
    E_SET(countByFuncIdStmt, stat, RNC_MSG_STATUS_FAILURE);

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start. funcID:0x%08X", function_id));

    stat = DBENGINE_API_Reset( countByFuncIdStmt ); E_AB(stat);
    stat = DBENGINE_API_BindInt( countByFuncIdStmt, 1, function_id ); E_AB(stat);
    stat = DBENGINE_API_Step( countByFuncIdStmt ); E(stat);
    n = 0u;
    stat = DBENGINE_API_ColumnInt( countByFuncIdStmt, 0, (int32_t*)&n ); E(stat);
    DIAG_LOG_INFO(g_rnc_diag_handle, ("num_msg:%d (by funcID:0x%04X)", n, (TMS_MSG_TARGET_ID)function_id));
    *num_msgs = n;

E_EXIT:
    (void)DBENGINE_API_Reset( countByFuncIdStmt );
    return stat;
}

/*===========================================================================*/
static RNC_MSG_STAT MSGBOX_DBE_GetMessageReadStatus(RNC_MSG_H msg_h, bool *read_status)
{
    SYSTEM_STATUS stat = RNC_MSG_STATUS_OK;
    DBENGINE_API_Stmt* stmt = getStmtH(RNC_MBOX_STMT_FIND_MSG_BY_ID);
    DIAG_DECLARE_FUNCTION("MSGBOX_DBE_GetMessageReadStatus");

    E_SET(IN_RNC_MAIN_THREAD, stat, RNC_MSG_STATUS_FAILURE);
    E_SET(stmt, stat, RNC_MSG_STATUS_FAILURE);

    stat = DBENGINE_API_Reset(stmt); E_AB(stat);
    stat = DBENGINE_API_BindInt(stmt, 1, (int32_t)msg_h); E_AB(stat);
    stat = DBENGINE_API_Step(stmt);
    E_SET(DBENGINE_API_STATUS_ROW == stat, stat, RNC_MSG_STATUS_INVALID_HANDLE);
    /* Column indexing starts with 0 */
    stat = DBENGINE_API_ColumnInt(stmt, 3, (int*)read_status); E_AB(stat);
    stat = RNC_MSG_STATUS_OK;
    DIAG_LOG_INFO(g_rnc_diag_handle, ("msg_h=0x%08X, read_status=%d[0x%08X]", msg_h, *read_status, read_status));

E_EXIT:
    (void)DBENGINE_API_Reset(stmt);
    return stat;
}

/*===========================================================================*/
static RNC_MSG_STAT MSGBOX_DBE_SetMessageReadStatus(RNC_MSG_H msg_h, bool read_status)
{
    RNC_MSG_STAT         stat = RNC_MSG_STATUS_OK;
    DBENGINE_API_Stmt   *setReadStatusStmt = getStmtH(RNC_MBOX_STMT_SET_READ_STATUS);
    uint32_t            line_changes = 0u;
    DIAG_DECLARE_FUNCTION("MSGBOX_DBE_SetMessageReadStatus");

    E_SET(IN_RNC_MAIN_THREAD, stat, RNC_MSG_STATUS_FAILURE);
    E_SET(setReadStatusStmt, stat, RNC_MSG_STATUS_FAILURE);

    stat = DBENGINE_API_Reset(setReadStatusStmt); E_AB(stat);
    stat = DBENGINE_API_BindInt(setReadStatusStmt, 1, (int32_t)msg_h); E_AB(stat);
    stat = DBENGINE_API_BindInt(setReadStatusStmt, 2, (int32_t)read_status); E_AB(stat);
    stat = DBENGINE_API_Step(setReadStatusStmt); E_AB(stat);
    E_CND(DBENGINE_API_STATUS_DONE == stat);
    stat = DBENGINE_API_GetLineChanges( This.ctx, &line_changes ); E_AB(stat);
    E_SET(1==line_changes, stat, RNC_MSG_STATUS_FAILURE);
    stat = RNC_MSG_STATUS_OK;

E_EXIT:
    (void)DBENGINE_API_Reset(setReadStatusStmt);
    RNC_MSGBOX_Dump( NUM_DUMPED_MSGS );
    return stat;
}

/*===========================================================================*/
static RNC_MSG_STAT MSGBOX_DBE_RetrieveMessagesBy(TMS_MSG_TARGET_ID function_id, RNC_MSG_H *msg_list, uint32_t *num_msgs, uint32_t from)
{
    SYSTEM_STATUS        stat = RNC_MSG_STATUS_OK;
    DBENGINE_API_Stmt    *stmt = getStmtH(RNC_MBOX_STMT_RETRIEVE_MESSAGES_BY);
    int32_t             msgH;
    int                    i;
    DIAG_DECLARE_FUNCTION("MSGBOX_DBE_RetrieveMessagesBy");

    E_SET(IN_RNC_MAIN_THREAD, stat, RNC_MSG_STATUS_FAILURE);
    E_SET(stmt, stat, RNC_MSG_STATUS_FAILURE);

    stat = DBENGINE_API_Reset(stmt); E_AB(stat);
    /*      "SELECT message_handle FROM Messages LIMIT=?2 OFFSET=?3 WHERE function_id=?1 AND delivered=0 ;"
     */
    stat = DBENGINE_API_BindInt(stmt, 1, (int32_t)function_id); E_AB(stat);
    stat = DBENGINE_API_BindInt(stmt, 2, (int32_t)*num_msgs); E_AB(stat);
    stat = DBENGINE_API_BindInt(stmt, 3, (int32_t)from); E_AB(stat);

    for( i = 0; i < *num_msgs; i++ )
    {
        stat = DBENGINE_API_Step(stmt); E_AB(stat);
        if( DBENGINE_API_STATUS_ROW != stat )
        {
            break;
        }

        /* Column indexing starts with 0 */
        stat = DBENGINE_API_ColumnInt(stmt, 0, &msgH); E_AB(stat);
        msg_list[ i ] = msgH;
    }

    DIAG_LOG_INFO(g_rnc_diag_handle, ("return num_msgs:%d (%d,%d,%d)",i,function_id,*num_msgs,from));
    *num_msgs = i;

E_EXIT:
    (void)DBENGINE_API_Reset(stmt);
    return stat;
}

static RNC_MSG_STAT MSGBOX_DBE_GetMessageInitiation (RNC_MSG_H msg_h, SYSTEMTIME_TIMEDATE *date)
{
    SYSTEM_STATUS stat = RNC_MSG_STATUS_OK;
    DBENGINE_API_Stmt* stmt = getStmtH(RNC_MBOX_STMT_FIND_MSG_BY_ID);
    DIAG_DECLARE_FUNCTION("MSGBOX_DBE_GetMessageInitiation");

    E_SET(IN_RNC_MAIN_THREAD, stat, RNC_MSG_STATUS_FAILURE);
    E_SET(stmt, stat, RNC_MSG_STATUS_FAILURE);

    stat = DBENGINE_API_Reset(stmt); E_AB(stat);
    stat = DBENGINE_API_BindInt(stmt, 1, (int32_t)msg_h); E_AB(stat);
    stat = DBENGINE_API_Step(stmt);
    E_SET(DBENGINE_API_STATUS_ROW == stat, stat, RNC_MSG_STATUS_INVALID_HANDLE);
    /* Column indexing starts with 0 */
    stat = DBENGINE_API_ColumnInt(stmt, 4, (int*)date); E_AB(stat);
    stat = RNC_MSG_STATUS_OK;
    DIAG_LOG_INFO(g_rnc_diag_handle, ("msg_h=0x%08X, date=%d[0x%08X]", msg_h, *date, date));

E_EXIT:
    (void)DBENGINE_API_Reset(stmt);
    return stat;
}

static RNC_MSG_STAT MSGBOX_DBE_AddForwarding(uint32_t stbID, SYSTEMTIME_TIMEDATE expiration)
{
    SYSTEM_STATUS         stat = RNC_MSG_STATUS_OK;
    DBENGINE_API_Stmt*    insertStmt = getStmtH(RNC_MBOX_STMT_FRWRD_INSERT);
    DIAG_DECLARE_FUNCTION("MSGBOX_DBE_AddForwarding");

    E_SET(IN_RNC_MAIN_THREAD, stat, RNC_MSG_STATUS_FAILURE);
    E_SET(insertStmt, stat, RNC_MSG_STATUS_FAILURE);

    stat = MSGBOX_DBE_DeleteForwarding( stbID ); E(stat);

    DIAG_LOG_INFO(g_rnc_diag_handle, ("ADD stbID:0x%08X expiration:%d", stbID, expiration));

    stat = DBENGINE_API_Reset(insertStmt); E_AB(stat);
    stat = DBENGINE_API_BindInt(insertStmt, 1, stbID); E_AB(stat);
    stat = DBENGINE_API_BindInt(insertStmt, 2, NORMAL_TIMEDATE_DB( expiration )); E_AB(stat);
    stat = DBENGINE_API_Step(insertStmt); E_AB(stat);

    stat = RNC_MSG_STATUS_OK;

E_EXIT:
    /* calculate next expiration time */
    dbHousekeeping( (void*)0xFFFFFFFF, 0 );
    /*--------------------------------*/
    (void)DBENGINE_API_Reset(insertStmt);
    dbControlSize();
    RNC_MSGBOX_ForwarderDump();
    return stat;
}

static RNC_MSG_STAT MSGBOX_DBE_DeleteForwarding (uint32_t stbID)
{
    SYSTEM_STATUS         stat = RNC_MSG_STATUS_OK;
    DBENGINE_API_Stmt*    delStmt = getStmtH(RNC_MBOX_STMT_FRWRD_DELETE_OLDER);
    DIAG_DECLARE_FUNCTION("MSGBOX_DBE_DeleteForwarding");

    E_SET(IN_RNC_MAIN_THREAD, stat, RNC_MSG_STATUS_FAILURE);
    E_SET(delStmt, stat, RNC_MSG_STATUS_FAILURE);

    stat = DBENGINE_API_Reset(delStmt); E_AB(stat);
    stat = DBENGINE_API_BindInt(delStmt, 1, stbID); E_AB(stat);
    stat = DBENGINE_API_Step(delStmt); E_AB(stat);

E_EXIT:
    (void)DBENGINE_API_Reset(delStmt);
    return stat;
}

static RNC_MSG_STAT MSGBOX_DBE_RemoveForwarding (uint32_t stbID)
{
    SYSTEM_STATUS         stat = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("MSGBOX_DBE_RemoveForwarding");

    E_SET(IN_RNC_MAIN_THREAD, stat, RNC_MSG_STATUS_FAILURE);

    DIAG_LOG_INFO(g_rnc_diag_handle, ("REMOVE stbID=%d", stbID));
    stat = MSGBOX_DBE_DeleteForwarding( stbID ); E(stat);

E_EXIT:
    RNC_MSGBOX_ForwarderDump();
    return stat;
}

static RNC_MSG_STAT MSGBOX_DBE_GetAllIPclients (uint32_t *pCPEID_list, uint8_t *numCPEIDs)
{
    SYSTEM_STATUS        stat = RNC_MSG_STATUS_OK;
    DBENGINE_API_Stmt    *stmt = getStmtH(RNC_MBOX_STMT_FRWRD_GET_ALL_CPEID);
    int32_t             iCPEID;
    int                    i;
    DIAG_DECLARE_FUNCTION("MSGBOX_DBE_GetAllIPclients");

    E_SET(IN_RNC_MAIN_THREAD, stat, RNC_MSG_STATUS_FAILURE);
    E_SET(stmt, stat, RNC_MSG_STATUS_FAILURE);

    stat = DBENGINE_API_Reset(stmt); E_AB(stat);

    for( i = 0; i < (int)(*numCPEIDs); i++ )
    {
        stat = DBENGINE_API_Step(stmt); E_AB(stat);
        if( DBENGINE_API_STATUS_ROW != stat )
        {
            stat = RNC_MSG_STATUS_OK;
            break;
        }

        /* Column indexing starts with 0 */
        stat = DBENGINE_API_ColumnInt(stmt, 0, &iCPEID); E_AB(stat);
        pCPEID_list[ i ] = (uint32_t)iCPEID;
    }

    DIAG_LOG_INFO(g_rnc_diag_handle, ("return numCPEIDs:%d(max:%u)",i,*numCPEIDs));
    *numCPEIDs = (uint32_t)i;

E_EXIT:
    (void)DBENGINE_API_Reset(stmt);
    return stat;
}

const RNC_MSGBOX_DB_Imp* _RNC_MSGBOX_DB_GetDBEImp(void)
{
    static RNC_MSGBOX_DB_Imp dbeImp;
    dbeImp.addMessage = MSGBOX_DBE_AddMessage;
    dbeImp.getBodySize = MSGBOX_DBE_GetBodySize;
    dbeImp.copyBodyToBuf = MSGBOX_DBE_CopyBodyToBuf;
    dbeImp.getMessageId = MSGBOX_DBE_GetMessageId;
    dbeImp.freeHandle = MSGBOX_DBE_FreeHandle;
    dbeImp.notifyClientRegistered = MSGBOX_DBE_NotifyClientRegistered;
    dbeImp.retriveOldestMessage = MSGBOX_DBE_RetrieveOldestMessage;
    dbeImp.timeAvailable = MSGBOX_DBE_TimeAvailable;
    dbeImp.getNumMessagesBy = MSGBOX_DBE_GetNumMessagesBy;
    dbeImp.getMessageReadStatus = MSGBOX_DBE_GetMessageReadStatus;
    dbeImp.setMessageReadStatus = MSGBOX_DBE_SetMessageReadStatus;
    dbeImp.retrieveMessagesBy = MSGBOX_DBE_RetrieveMessagesBy;
    dbeImp.getMessageInitiation = MSGBOX_DBE_GetMessageInitiation;
    dbeImp.addIPclient4Forwarding = MSGBOX_DBE_AddForwarding;
    dbeImp.removeIPclientFromForwarding = MSGBOX_DBE_RemoveForwarding;
    dbeImp.getAllIPclient4Forwarding = MSGBOX_DBE_GetAllIPclients;

    dbeImp._init = MSGBOX_DBE_Init;
    dbeImp._term = MSGBOX_DBE_Term;
    return &dbeImp;
}

/*===========================================================================*/
static void RNC_MSGBOX_Dump(int half_of_num_dumped_messages)
{
#if 1 /* IS_DIAG_OUTPUT */
    SYSTEM_STATUS       stat = RNC_MSG_STATUS_OK;
    int                 i;
    DBENGINE_API_Stmt   *getDbAttainedHeadersSizeStmt  = getStmtH(RNC_MBOX_STMT_GET_DB_ATTAINED_SIZE);
    DBENGINE_API_Stmt   *getDbUndeliveredMessagesSizeStmt  = getStmtH(RNC_MBOX_STMT_GET_DB_UNDELIVERED_SIZE);
    DBENGINE_API_Stmt   *getDbUndeliveredMessagesStmt  = getStmtH(RNC_MBOX_STMT_GET_DB_UNDELIVERED);
    int32_t             atta_num;
    int32_t             curr_num;
    int32_t             message_handle;
    int32_t             function_id;
    int32_t             msg_id;
    int32_t                read_status;
    SYSTEMTIME_TIMEDATE initiation = 0U;
    SYSTEMTIME_TIMEDATE expiration = 0U;
    int                 body_size;
    bool                is_first = true;
    DIAG_DECLARE_FUNCTION("RNC_MSGBOX_Dump");

    E_AB_CND(getDbAttainedHeadersSizeStmt && getDbUndeliveredMessagesSizeStmt && getDbUndeliveredMessagesStmt);
    /*Messages dump*/
    DIAG_LOG_INFO(g_rnc_diag_handle, ("================================= DB Messages Table ======================================="));
    /* get DB Attained Headers current size */
    stat = DBENGINE_API_Reset( getDbAttainedHeadersSizeStmt ); E_AB(stat);
    stat = DBENGINE_API_Step( getDbAttainedHeadersSizeStmt ); E_AB(stat);
    /* Column indexing starts with 0 */
    stat = DBENGINE_API_ColumnInt( getDbAttainedHeadersSizeStmt, 0, &atta_num ); E_AB(stat);

    /* get DB Undelivered Messages current size */
    stat = DBENGINE_API_Reset( getDbUndeliveredMessagesSizeStmt ); E_AB(stat);
    stat = DBENGINE_API_Step( getDbUndeliveredMessagesSizeStmt ); E_AB(stat);
    /* Column indexing starts with 0 */
    stat = DBENGINE_API_ColumnInt( getDbUndeliveredMessagesSizeStmt, 0, &curr_num ); E_AB(stat);

    DIAG_LOG_INFO(g_rnc_diag_handle, ("total Attained Headers:%d | total Undelivered Messages:%d", atta_num, curr_num));
    DIAG_LOG_INFO(g_rnc_diag_handle, ("========================================================================================================="));
    if( ( curr_num > 0 ) && ( half_of_num_dumped_messages > 0 ) )
    {
        stat = DBENGINE_API_Reset( getDbUndeliveredMessagesStmt ); E_AB(stat);
        stat = DBENGINE_API_Step( getDbUndeliveredMessagesStmt ); E_AB(stat);
        DIAG_LOG_INFO(g_rnc_diag_handle, (" N  | DB ID    | Function ID  | Message ID           | initiation | expiration | body_size | read_status"));
        DIAG_LOG_INFO(g_rnc_diag_handle, ("----+----------+--------------+----------------------+------------+------------+-----------+-------------"));
        for( i = 0; i < curr_num; i++ )
        {
            if( ( i < half_of_num_dumped_messages ) || ( i > ( curr_num - ( half_of_num_dumped_messages + 1 ) ) ) )
            {
                stat = DBENGINE_API_ColumnInt( getDbUndeliveredMessagesStmt, 0, &message_handle ); E_AB(stat);
                stat = DBENGINE_API_ColumnInt( getDbUndeliveredMessagesStmt, 1, &msg_id ); E_AB(stat);
                stat = DBENGINE_API_ColumnInt( getDbUndeliveredMessagesStmt, 2, &function_id ); E_AB(stat);
                stat = DBENGINE_API_ColumnBytes( getDbUndeliveredMessagesStmt, 3, &body_size ); E_AB(stat);
                stat = DBENGINE_API_ColumnInt( getDbUndeliveredMessagesStmt, 4, (int32_t*)&initiation ); E_AB(stat);
                stat = DBENGINE_API_ColumnInt( getDbUndeliveredMessagesStmt, 5, (int32_t*)&expiration ); E_AB(stat);
                stat = DBENGINE_API_ColumnInt( getDbUndeliveredMessagesStmt, 6, &read_status ); E_AB(stat);

                DIAG_LOG_INFO(g_rnc_diag_handle, ("%4u 0x%08X %6u[0x%04X] %10u[0x%08X]  0x%08X   0x%08X      %04u          %d",
                                                    i, message_handle, function_id, function_id, msg_id, msg_id, initiation, expiration, body_size, read_status));
            }
            else
            {
                if( is_first )
                {
                    is_first = false;
                    DIAG_LOG_INFO(g_rnc_diag_handle, (" ... ..........     ..........       ................  ..........   ..........      ...          ."));
                }
            }
            stat = DBENGINE_API_Step( getDbUndeliveredMessagesStmt ); E_AB(stat);
        }
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("========================================================================================================="));
    RNC_MSGBOX_ForwarderDump();
E_AB_EXIT_LABEL /* special macro for "no warn" */
    (void)DBENGINE_API_Reset( getDbAttainedHeadersSizeStmt );
    (void)DBENGINE_API_Reset( getDbUndeliveredMessagesSizeStmt );
    (void)DBENGINE_API_Reset( getDbUndeliveredMessagesStmt );
#endif
}

static void RNC_MSGBOX_ForwarderDump(void)
{
#if 1 /* IS_DIAG_OUTPUT */
    SYSTEM_STATUS   stat = RNC_MSG_STATUS_OK;
    uint32_t        CPEID_list[ MAX_IP_CLIENTS ];
    uint8_t            numCPEIDs;
    int                i;
    DIAG_DECLARE_FUNCTION("RNC_MSGBOX_ForwarderDump");

    if( !RNC_UTILS_GetForwarderEnable() )
    {
        return;
    }

    numCPEIDs = sizeof(CPEID_list)/sizeof(uint32_t);
    stat = MSGBOX_DBE_GetAllIPclients( CPEID_list, &numCPEIDs ); E_AB(stat);
    DIAG_LOG_INFO(g_rnc_diag_handle, ("================================================="));
    if( numCPEIDs == 0u )
    {
        DIAG_LOG_INFO(g_rnc_diag_handle, ("No IP Clients for forwarding..."));
    }
    else
    {
        DIAG_LOG_INFO(g_rnc_diag_handle, ("IP Clients for forwarding [%d]:", numCPEIDs));
        for( i = 0; i < numCPEIDs; i++ )
        {
            DIAG_LOG_INFO(g_rnc_diag_handle, ("%d). 0x%08X[%u]", i, CPEID_list[ i ], CPEID_list[ i ]));
        }
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("================================================="));

E_AB_EXIT_LABEL /* special macro for "no warn" */
    return;
#endif
}

