/*****************************************************************************
*  Copyright (c) 2003  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : MH Core
*  Task/Module Name    : Transport stream data base
*  File Name           : ts_db.h
*  Author              : Baskar.A
*  Creation Date       : 10/03/12
*
*  Description         : To locate DB index for a particular TS Reference
*
******************************************************************************/
#ifndef TS_DB_HEADER
#define TS_DB_HEADER
/* Defines */
#define TS_DB_STATUS_OK                 OK
#define TS_DB_STATUS_NOT_OK             NOT_OK
#define TS_DB_STATUS_UNKN_ERR           0x0002
#define TS_DB_STATUS_PARAM_ERR          0x0003
#define TS_DB_STATUS_NOT_AVAIL          0x0004
#define TS_DB_STATUS_ALRDY_AVAIL        0x0005
#define TS_DB_STATUS_SLOT_NOT_AVAIL     0x0006

#define TS_DB_INVALID_TS_INDEX      0xFFFF

/* Macros */
#define BITS_IN_SHORT               (16)
#define TS_DB_TS_REF_TO_KEY(TSREF)  (((ULONG)(TSREF.nw_id << BITS_IN_SHORT)) |   \
                                            ((ULONG)TSREF.ts_id))

/* Enumerations */
typedef enum
{
    /* 0 */ TS_DB_CR_START,
    /* 1 */ TS_DB_CR_UPDATED,
    /* 2 */ TS_DB_CR_REMOVED,
    /* 3 */ TS_DB_CR_END
} TS_DB_CHANGE_REASON;

/* Structures */
typedef struct
{
    USHORT  nw_id;
    USHORT  ts_id;
} TS_REF;

typedef struct
{
    TS_REF  ts_ref;
    USHORT  db_idx;
} TS_DATA;

typedef void (*TsDbChangedCb)(TS_DB_CHANGE_REASON reason);

typedef struct _ts_db_free_slot
{
    struct _ts_db_free_slot *next;
} TS_DB_FREE_SLOT;

typedef struct _ts_db
{
    TS_DATA         *ts_data;
    TsDbChangedCb   *cb_list;
    TS_DB_FREE_SLOT *list;
    TS_DB_FREE_SLOT *head;
    TS_DB_FREE_SLOT *tail;
    USHORT          list_cnt;
    USHORT          ts_cnt;
    USHORT          ts_cnt_max;
    UBYTE           cb_cnt_regd;
    UBYTE           cb_cnt_max;

    void    (*Init)(struct _ts_db *self);
    STATUS  (*AddItem)(struct _ts_db *self, const TS_REF *ts_ref, USHORT *db_idx);
    STATUS  (*RemoveItem)(struct _ts_db *self, const TS_REF *ts_ref, USHORT *db_idx);
    STATUS  (*LocateItem)(struct _ts_db *self, const TS_REF *ts_ref, USHORT *db_idx);
    STATUS  (*RegCallback)(struct _ts_db *self, TsDbChangedCb cb);
} TS_DB;

/* Interfaces */
void TsDbInit(TS_DB *self);
STATUS TsDbAddItem(TS_DB *self, const TS_REF *ts_ref, USHORT *db_idx);
STATUS TsDbRemoveItem(TS_DB *self, const TS_REF *ts_ref, USHORT *db_idx);
STATUS TsDbLocateItem(TS_DB *self, const TS_REF *ts_ref, USHORT *db_idx);
STATUS TsDbRegisterCallback(TS_DB *self, TsDbChangedCb cb);

#endif

