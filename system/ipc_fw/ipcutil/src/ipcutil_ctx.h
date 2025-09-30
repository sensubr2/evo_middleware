#ifndef _IPC_CTX_H_
#define _IPC_CTX_H_


#define IPC_CONTEXT_MAX                     (10u)
#define IPC_INVALID_CTX                     (0xFF)


typedef struct IPCUtil_Context_
{
    uint8_t     id;
    sem_t       sem;
    uint32_t    ret_status;
    uint32_t    *out_size;
    uint8_t     *out_buff;
    uint32_t    conn_handle;
} IPCUtil_Context;

void IPCUtil_InitIpcCtx(void);
IPCUtil_Context * IPCUtil_GetFreeSyncIpcCtx(void);
IPCUtil_Context * IPCUtil_GetIpcCtx(uint8_t idx);
void IPCUtil_ReleaseSyncIpcCtx(IPCUtil_Context *ctx);
void IPCUtil_CheckAndReleaseIpcCtx(uint32_t conn_handle);

#endif /* _MHC_IPC_CTX_H_ */

