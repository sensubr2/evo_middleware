#include <stdio.h>
#ifndef WIN32
#include "ipc_client.h"
#include "ipc_server.h"
#include "system_common.h"
#include "systemutil_ctx.h"
#include "memman_api.h"
#include "ipcutil_msg.h"
/* For fixing Warning Type - [-Wmissing-prototypes] */
#ifdef ENABLE_LP64_SUPPORT
#include "ipcutil.h"
#endif

extern MEMMAN_API_MemoryPoolHandle *g_IPC_WRAPPER_mempool;
#else
#include "nds_stdint.h"
typedef uint32_t SYSTEM_STATUS;
typedef uint32_t IPC_ConnectionHandle;
typedef uint32_t IPC_MessageId;
typedef void* SYSTEMUTIL_CTX_Context;
#define MEMMAN_API_FreeStaticP(X,Y) printf("")
#endif

uint32_t Interface_Listener (uint32_t msgId,  uint8_t *message,  uint32_t messageLen, IPCUtil_Message *msg);

uint32_t Client_Listener(uint32_t msgId,  uint8_t *message,  uint32_t messageLen, IPCUtil_Message *msg);

SYSTEM_STATUS Interface_Listener_callback (uint32_t msgId,  uint8_t *message,  uint32_t messageLen, IPCUtil_Message *msg);

SYSTEM_STATUS Client_Listener_Callback(uint32_t msgId,  uint8_t *message,  uint32_t messageLen, IPCUtil_Message *msg);


SYSTEM_STATUS Interface_Listener_callback (uint32_t msgId,  uint8_t *message,  uint32_t messageLen, IPCUtil_Message *msg)
{
    int stat = 0;
	
    stat = Interface_Listener(msgId, message, messageLen, msg);
  
    return stat;
}


SYSTEM_STATUS Client_Listener_Callback(uint32_t msgId,  uint8_t *message,  uint32_t messageLen, IPCUtil_Message *msg)
{
	/*This function do NOTHING.*/
    return 0;
}
