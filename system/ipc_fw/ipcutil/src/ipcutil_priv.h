#ifndef _IPC_UTIL_PRIV_H_
#define _IPC_UTIL_PRIV_H_

#include "ipc_client.h"
#include "ipc_server.h"

#define IPC_REQUEST             0x01
#define IPC_RESPONSE            0x02
#define IPC_NOTIFICATION        0x04

#define BYTE_SHIFT_FOR_CLIENT_VERSION       (sizeof(uint32_t))
#define BYTE_SHIFT_FOR_CONTEXT_ID           (BYTE_SHIFT_FOR_CLIENT_VERSION + sizeof(uint32_t))
#define BYTE_SHIFT_FOR_CALLER_THREAD_ID     (BYTE_SHIFT_FOR_CONTEXT_ID + sizeof(uint8_t))

#define MSG_ID_SIZE                     (sizeof(uint32_t))
#define MSG_CLIENT_VERSION_SIZE         (sizeof(uint32_t))
#define MSG_CONTEXT_SIZE                (sizeof(uint8_t))
#define MSG_CALLING_THREAD_SIZE         (sizeof(uint32_t))
#define EXTRA_MSG_SIZE                  (MSG_ID_SIZE + MSG_CLIENT_VERSION_SIZE+ MSG_CONTEXT_SIZE+MSG_CALLING_THREAD_SIZE)

typedef struct IPCUtil_Int_Message_t
{
    uint32_t    *msg_id;
    uint8_t     *in_buff;
    uint32_t    filled_byte;
    uint8_t     *out_buff;
    uint32_t    out_size;
    uint32_t    max_size;
} IPCUtil_Int_Message;


typedef struct IPCUtil_Conn_Message_t
{
    uint8_t                 *msg_buff;
    uint32_t                msg_length;
    SYSTEMUTIL_CTX_Context  context;
} IPCUtil_Conn_Message;

#endif /* _IPC_UTIL_PRIV_H_ */
