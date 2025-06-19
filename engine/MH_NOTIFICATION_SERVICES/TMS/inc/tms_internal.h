/*
Copyright (c) NDS Limited 2013

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#ifndef TMS_INTERNAL_H_
#define TMS_INTERNAL_H_

#ifdef __cplusplus
extern "C"
{
#endif

#define TMS_STATUS_USER_MAX_ACCOUNT_REACHED  (SYSTEM_MAKE_COMPONENT_STATUS(TMS_COMP_ID, TMS_IF_ID, SEVERITY_NONE,   100))

typedef struct _tms_login_entry
{
    unsigned char login_id [TMS_LOGIN_NAME_MAX_SIZE];
    unsigned char password [TMS_PASSWORD_MAX_SIZE];
    unsigned short client_status;
    TMS_CLIENT_DEVICE_TYPE Device_type;
}
TMS_LOGIN_ENTRY;


/*****************************************************************************
 Structure and Unions
 ****************************************************************************/
typedef struct
{
    SYSTEMITC_API_QUEUE         msgq_hndl;
    SYSTEMUTIL_THR_Thread_t     thread;
    MEMMAN_API_MemoryPoolHandle *tms_memoryPool;
    SYSTEMUTIL_CTX_Context      tms_context;
}TMS_CONTEXT;

typedef enum _TMS_EVENT
{
    TMS_EVENT_UNDEF,
    TMS_EVENT_INIT,
    TMS_EVENT_NW_UPDATE
}TMS_EVENT;

typedef enum _TMS_ACCOUNT_STATUS
{
    TMS_ACCOUNT_STATUS_UNDEF,
    TMS_ACCOUNT_STATUS_NOT_ASSIGNED,
    TMS_ACCOUNT_STATUS_NOT_ACTIVE,
    TMS_ACCOUNT_STATUS_ACTIVE,
}TMS_ACCOUNT_STATUS;


typedef enum _TMS_STATE
{
    TMS_STATE_UNDEF,
    TMS_STATE_INIT,
    TMS_STATE_RUNNING,
    TMS_STATE_STOPPED
}TMS_STATE;

typedef struct
{
    uint32_t           prv_data; /*RESERVED*/
}TMS_MESSAGE;



#ifdef __cplusplus
};
#endif

#endif /* TMS_INTERNAL_H_ */


