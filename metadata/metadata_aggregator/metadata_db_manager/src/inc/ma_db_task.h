/*
   Copyright (c) NDS Limited Now part of Cisco: 2013

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */
#ifndef _MA_DB_TASK_H
#define _MA_DB_TASK_H

#include "systemitc_api.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "semaphore.h"
#include "data_util_api.h"

/** shutdown event
 *
 * No other event should use this ID.
 */
#define MA_DB_EV_SHUTDOWN 0xE0000001u

#define MA_DB_EV_HANDLE_WRITE                 0x00000001u
#define MA_DB_EV_HANDLE_BROWSE                0x00000002u
#define MA_DB_EV_HANDLE_BROWSE_METADATA       0x00000003u
#define MA_DB_EV_HANDLE_GET_OBJ_LIST          0x00000004u
#define MA_DB_EV_HANDLE_DELETE                0x00000005u
#define MA_DB_EV_HANDLE_UPDATE                0x00000006u

typedef struct _thread_params
{
    const char *name;
    SYSTEMITC_API_QUEUE      queue_handle;
    SYSTEMUTIL_CTX_Context   ctx;
    SYSTEMUTIL_THR_Thread_t  thread;
}MA_DB_THR_PARAMS;

typedef void (*MA_DB_EVENT_HANDLER)(uint32_t event, void *payload);

typedef struct _MA_DB_MESSAGE_
{
    uint32_t                event;
    void                    *payload;
    MA_DB_EVENT_HANDLER     handler;
    uint32_t                msg_size;
    sem_t                   *sync_sem;
} MA_DB_MESSAGE;

typedef struct _ma_db_write_req_payload
{
    DATA_UTIL_RESPONSE* self;
    MA_DB_ULONG count;
}MA_DB_WRITE_REQ_PAYLOAD;

typedef struct _ma_db_browse_req_payload
{
    MA_DB_BROWSE_REQUEST_PARAMS* request_params;
    MA_DB_RESPONSE* response_params;
    MA_DB_STATUS ret_status;
}MA_DB_BROWSE_REQ_PAYLOAD;

typedef struct _ma_db_browse_metadata_req_payload
{
    char *object_id;
    MA_DB_RESPONSE_HANDLE *resp_handle;
    MA_DB_STATUS ret_status;
}MA_DB_BROWSE_METADATA_REQ_PAYLOAD;


typedef struct _ma_db_get_obj_list_payload
{
    MA_DB_OBJ_LIST_REQUEST_INFO *req_info;
    MA_DB_STATUS ret_status;
}MA_DB_GET_OBJECT_LIST_PAYLOAD;

typedef struct _ma_db_delete_req_payload
{
    MA_DB_DELETE_INFO delete_info;
}MA_DB_DELETE_REQ_PAYLOAD;

typedef struct _ma_db_update_req_payload
{
    MA_DB_UPDATE_INFO update_info;
}MA_DB_UPDATE_REQ_PAYLOAD;

MA_DB_STATUS Ma_Db_Task_Init(void);
MA_DB_STATUS Ma_Db_Task_Term(void);
MA_DB_STATUS Ma_Db_Execute_Sync(MA_DB_MESSAGE *msg);
MA_DB_STATUS Ma_Db_Execute_Async(MA_DB_MESSAGE *msg);


#endif

