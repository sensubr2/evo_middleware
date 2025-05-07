#ifndef _MWIPC_H_
#define _MWIPC_H_

#define MAX_IPC_CLIENT      10

typedef struct  _CONNECTED_CLIENT_INFO_
{
    IPC_CONNECTED_CLIENT            client;
    struct _CONNECTED_CLIENT_INFO_  *next;
} CONNECTED_CLIENT_NODE;

typedef struct  _MW_INTERFACE_NODE_
{
    MW_INTERFACE_INFO          intf_info;
    struct _MW_INTERFACE_NODE_ *next;
} MW_INTERFACE_NODE;

typedef struct _MW_SERVER_INFO_HANDLE_
{
    IPCUTIL_SERVER_HANDLE   handle;
    uint8_t                 client_count;
    CONNECTED_CLIENT_NODE   *client_list;

    uint8_t                 intf_count;
    MW_INTERFACE_NODE      *intf_list;

} MW_SERVER_INFO_HANDLE;

void MWIPCServerInit(void);
void MWStartUpClientCreate(void);

#endif /* _MWIPC_H_ */
