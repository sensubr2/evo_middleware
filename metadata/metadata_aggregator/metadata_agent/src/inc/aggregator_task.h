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
#ifndef _AGGREGATOR_TASK_H
#define _AGGREGATOR_TASK_H

#include "systemitc_api.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "semaphore.h"
#include "magtype.h"

#ifdef __cplusplus
extern "C"{
#endif
/** shutdown event
 *
 * No other event should use this ID.
 */
#define MAG_EV_SHUTDOWN                     (0xE0000001u)

#define MAG_EV_INIT                         (0x30000000u)
#define MAG_EV_DEVICE_ADDED                 (0x30000001u)
#define MAG_EV_DEVICE_LIST_RETREIVE         (0x30000002u)
#define MAG_EV_START_AGGREGATE              (0x30000003u)
#define MAG_EV_UPNP_BROWSE_RESP             (0x30000004u)
#define MAG_EV_LOCAL_DB_READY               (0x30000005u)
#define MAG_EV_PCDB_SEARCH_RESP             (0x30000006u)
#define MAG_EV_TIMER_EXPIRY                 (0x30000007u)
#define MAG_EV_CACHE_REFRESH                (0x30000008u)
#define MAG_EV_CACHE_REFRESH_TIMER_EXPIRY   (0x30000009u)
#define MAG_EV_SET_SERVER_LIST              (0x3000000Au)
#define MAG_EV_DEVICE_REMOVED               (0x3000000Bu)
#define MAG_EV_AGGREGATE_SPECIFIC_ITEM      (0x3000000Cu)


typedef struct _thread_params
{
    const char *name;
    SYSTEMITC_API_QUEUE      queue_handle;
    SYSTEMUTIL_CTX_Context   ctx;
    SYSTEMUTIL_THR_Thread_t  thread;
}MAG_THR_PARAMS;

typedef void (*MAG_EVENT_HANDLER)(uint32_t event, void *payload);

typedef struct _MAG_MESSAGE_
{
    uint32_t                event;
    void                    *payload;
    MAG_EVENT_HANDLER       handler;
    uint32_t                msg_size;
    sem_t                   *sync_sem;
} MAG_MESSAGE;


MAG_STATUS Mag_Task_Init(void);
MAG_STATUS Mag_Task_Term(void);
MAG_STATUS Mag_Execute_Async(MAG_MESSAGE *msg);
MAG_STATUS Mag_Execute_Sync(MAG_MESSAGE *msg);

#ifdef __cplusplus
};
#endif

#endif

