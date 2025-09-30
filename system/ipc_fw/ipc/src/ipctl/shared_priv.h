/*
Copyright (c) NDS Limited 2011

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

File :          shared_priv.h
Description :

*/

#ifndef SHARED_PRIV_H
#define SHARED_PRIV_H

#include <stdbool.h>
#include <pthread.h>

#include "diag.h"
#include "diag_log.h"
#include "memman_api.h"
#include "systemutil_handle.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemutil_tbx_mempool.h"


#ifdef  IPC_TEST_USE_MOCK_SYSTEMUTIL
SYSTEM_STATUS IPC_SYSTEMUTIL_HDL_Create(SYSTEMUTIL_HDL_ClientID_t client_id, void * object, SYSTEMUTIL_HDL_Handle_t * handle);
SYSTEM_STATUS IPC_SYSTEMUTIL_HDL_CreateClient(SYSTEMUTIL_HDL_ClientID_t * client_id,SYSTEMUTIL_CTX_Context ctx);
SYSTEM_STATUS IPC_SYSTEMUTIL_THR_MutexLock(SYSTEMUTIL_THR_Mutex_t * mutex);
#undef SYSTEMUTIL_HDL_Create
#undef SYSTEMUTIL_HDL_CreateClient
#undef SYSTEMUTIL_THR_MutexLock
#define SYSTEMUTIL_HDL_Create           IPC_SYSTEMUTIL_HDL_Create
#define SYSTEMUTIL_HDL_CreateClient     IPC_SYSTEMUTIL_HDL_CreateClient
#define SYSTEMUTIL_THR_MutexLock        IPC_SYSTEMUTIL_THR_MutexLock
#endif


#define FRAGMENTED 1U
#define LAST_FRAGMENT 2U
#define TO_SELF 4U

#define IPC_TL_SERVER_ID_SELF 0xFFU

#ifndef IPCTL_TEST
#define IPCTL_PRIVATE static
#else
#define IPCTL_PRIVATE
#endif

#define IPC_TL_CFG_FILE         "ipc.cfg"
#define IPC_TL_POOL_PREFIX      "IPC_TL_POOL"
#define IPC_TL_CONFIG_SECTION   "IPC_TL"
#define IPC_TL_CONFIG_PROP      "IPC_TL_SERVER_BUF_SIZE"

typedef struct {
  SYSTEMUTIL_THR_Mutex_t mtx;
  SYSTEMUTIL_THR_Cond_t signal;
  bool send_in_progress;
  uint8_t next_client_id;
  uint16_t start_offset;
  uint16_t end_offset;
  uint16_t queue_used;
  uint16_t queue_size;
} queue_struct_t;

#define QUEUE_SIZE (4*1024)

typedef struct {
  uint8_t cl_id;
  uint8_t flags;
  uint16_t fragment_size;
  uint32_t eventId;
  uint16_t total_size;
} message_struct_t;
#define SMALLEST_FRAGMENT 250U

typedef struct {
  queue_struct_t *queue;
  uint8_t *queue_buffer;
  SYSTEMUTIL_CTX_Context context;
} local_queue_t;

typedef struct {
  uint8_t clientId;
  local_queue_t out;
  local_queue_t in;
  char * name;
} local_queue_pair_t;

/* IPC_TL Diagnostics */
extern DIAG_LOG_uiSegmentId_t g_ipctlDiagSegmentId;

#define IPC_TL_LOG_DECLARE(msg)  DIAG_DECLARE_FUNCTION(msg)
#define IPC_TL_LOG_FN_ENTRY(msg) DIAG_DECLARE_FUNCTION(msg); do {DIAG_LOG_FN_ENTRY(g_ipctlDiagSegmentId);}while(0)
#define IPC_TL_LOG_PARAMS(msg)   do { DIAG_LOG_PARAMS(g_ipctlDiagSegmentId, msg) ;}while(0)
#define IPC_TL_LOG_RETURN(msg)   do { DIAG_LOG_RETURN(g_ipctlDiagSegmentId, msg) ;}while(0)
#define IPC_TL_LOG_FN_EXIT(msg)  do { DIAG_LOG_FN_EXIT(g_ipctlDiagSegmentId,msg) ;}while(0)
#define IPC_TL_LOG_EVENT(msg)    do { DIAG_LOG_EVENT(g_ipctlDiagSegmentId,  msg) ;}while(0)
#define IPC_TL_LOG_INFO(msg)     do { DIAG_LOG_INFO(g_ipctlDiagSegmentId,   msg) ;}while(0)
#define IPC_TL_LOG_WARN(msg)     do { DIAG_LOG_WARN(g_ipctlDiagSegmentId,   msg) ;}while(0)
#define IPC_TL_LOG_ERROR(msg)    do { DIAG_LOG_ERROR(g_ipctlDiagSegmentId,  msg) ;}while(0)
#define IPC_TL_LOG_FATAL(msg)    do { DIAG_LOG_FATAL(g_ipctlDiagSegmentId,  msg) ;}while(0)
#define IPC_TL_LOG_MIL(msg)    do { DIAG_LOG_MIL(g_ipctlDiagSegmentId,  msg) ;}while(0)

/** @brief Simple wrapper for memory allocation.
 */
#define IPC_TL_CTX_MALLOC_WRAPPER(CTX, SIZE)    ((NULL == (CTX))?(void*)NULL:(void*)(CTX)->allocFn(SIZE))
#define IPC_TL_CTX_FREE_WRAPPER(CTX, PTR)       (void) ((NULL == (CTX))?0U:(CTX)->freeFn(PTR))

SYSTEM_STATUS IPC_TL_QUEUE_ReadMsg(uint8_t **msg,
                                   local_queue_t *queue_data,
                                   uint16_t *msg_size,
                                   uint8_t required_id,
                                   uint8_t *source_cl_id,
                                   uint32_t *eventId,
                                   bool *from_self,
                                   uint32_t timeout);

SYSTEM_STATUS IPC_TL_QUEUE_SendMsg(uint8_t *msg,
                                   uint16_t size,
                                   local_queue_t *queue,
                                   uint8_t clientId,
                                   uint32_t eventId,
                                   bool to_self);

queue_struct_t* IPC_TL_QUEUE_Create(const char *name, uint16_t size);
queue_struct_t *IPC_TL_QUEUE_Open(const char *name);
void IPC_TL_QUEUE_Destroy(const char * name, queue_struct_t * queue);
void IPC_TL_QUEUE_Close(queue_struct_t * queue);
SYSTEM_STATUS IPC_TL_QUEUE_Flush( local_queue_t *queue_data,
                                  uint8_t required_id );
int IPC_TL_PrintMsg(char * msg);
int IPC_TL_PrintError(char * msg);



#endif
