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
*  Task/Module Name    : Service data base
*  File Name           : svc_db.h
*  Author              : Baskar.A
*  Creation Date       : 10/03/12
*
*  Description         : To locate a service from the service reference
*
******************************************************************************/

#define SVC_DB_STATUS_OK                OK
#define SVC_DB_STATUS_NOT_OK            NOT_OK
#define SVC_DB_STATUS_UNKN_ERR          0x0002
#define SVC_DB_STATUS_PARAM_ERR         0x0003
#define SVC_DB_STATUS_NOT_AVAIL         0x0004
#define SVC_DB_STATUS_ALRDY_AVAIL       0x0005
#define SVC_DB_STATUS_SLOT_NOT_AVAIL    0x0006

#define SVC_DB_INVALID_TS_INDEX         0xFFFF

typedef struct _svc_data
{
    USHORT                  service_id;
    struct _svc_data        *next;
    void                    *data;
} SVC_DATA;

typedef SVC_DATA*   SVC_DATA_P;

typedef struct _svc_db
{
    TS_DB           *ts_db;
    SVC_DATA_P      *p_list;
    USHORT           p_list_cnt;

    void            (*Init)(struct _svc_db *self);
    STATUS          (*AddItem)(struct _svc_db *self, const SERVICE_REF *service_ref, SVC_DATA *svc_data);
    STATUS          (*CheckAndAddItem)(struct _svc_db *self, const SERVICE_REF *service_ref, SVC_DATA *svc_data, SVC_DATA **svc_data_avail);
    STATUS          (*RemoveItem)(struct _svc_db *self, const SERVICE_REF *service_ref, SVC_DATA **svc_data);
    STATUS          (*LocateItem)(struct _svc_db *self, const SERVICE_REF *service_ref, SVC_DATA **svc_data);
} SVC_DB;

void SvcDbInit(SVC_DB *self);
STATUS SvcDbAddItem(SVC_DB *self, const SERVICE_REF *service_ref, SVC_DATA *svc_data);
STATUS SvcDbCheckAndAddItem(SVC_DB *self, const SERVICE_REF *service_ref, SVC_DATA *svc_data, SVC_DATA **svc_data_avail);
STATUS SvcDbRemoveItem(SVC_DB *self, const SERVICE_REF *service_ref, SVC_DATA **svc_data);
STATUS SvcDbLocateItem(SVC_DB *self, const SERVICE_REF *service_ref, SVC_DATA **svc_data);

