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
*  Task/Module Name    : TS client data base
*  File Name           : svc_db.h
*  Author              : Baskar.A
*  Creation Date       : 10/03/12
*
*  Description         : To locate a TS from the TS reference
*
******************************************************************************/

#define TS_DB_CLNT_STATUS_OK                OK
#define TS_DB_CLNT_STATUS_NOT_OK            NOT_OK
#define TS_DB_CLNT_STATUS_UNKN_ERR          0x0002
#define TS_DB_CLNT_STATUS_PARAM_ERR         0x0003
#define TS_DB_CLNT_STATUS_NOT_AVAIL         0x0004
#define TS_DB_CLNT_STATUS_ALRDY_AVAIL       0x0005
#define TS_DB_CLNT_STATUS_SLOT_NOT_AVAIL    0x0006

#define TS_DB_CLNT_INVALID_TS_INDEX         0xFFFF

typedef struct _ts_clnt_data
{
    void *data;
} TS_CLNT_DATA;

typedef struct _ts_clnt_db
{
    TS_DB           *ts_db;
    TS_CLNT_DATA    *ts_clnt_data_list;
    USHORT          ts_clnt_data_list_cnt;

    void            (*Init)(struct _ts_clnt_db *self);
    STATUS          (*AddItem)(struct _ts_clnt_db *self, const TS_REF *ts_ref, void *ts_clnt_data);
    STATUS          (*RemoveItem)(struct _ts_clnt_db *self, const TS_REF *ts_ref, void **ts_clnt_data);
    STATUS          (*LocateItem)(struct _ts_clnt_db *self, const TS_REF *ts_ref, void **ts_clnt_data);
} TS_CLNT_DB;

void TsClntDbInit(TS_CLNT_DB *self);
STATUS TsClntDbAddItem(TS_CLNT_DB *self, const TS_REF *ts_ref, void *ts_clnt_data);
STATUS TsClntDbRemoveItem(TS_CLNT_DB *self, const TS_REF *ts_ref, void **ts_clnt_data);
STATUS TsClntDbLocateItem(TS_CLNT_DB *self, const TS_REF *ts_ref, void **ts_clnt_data);


