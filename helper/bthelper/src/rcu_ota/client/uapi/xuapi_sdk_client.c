/*****************************************************************************

        Copyright (c) Synamedia Limited 

        P R O P R I E T A R Y & C O N F I D E N T I A L

        The copyright of this code and related documentation together with
        any other associated intellectual property rights are vested in
        Synamedia Limited and may not be used except in accordance with the terms
        of the licence that you have entered into with Synamedia Limited.
        Use of this material without an express license from Synamedia Limited
        shall be an infringement of copyright and any other intellectual
        property rights that may be incorporated with this material.

*******************************************************************************
*                                                                             *
*  Project Name        :  Bthelper                                            *
*  Task/Module Name    :  Uapi RCU Client Interface                           *
*  File Name           :  xuapi_sdk_client.c                                  *
*  Author              :  Suman Pal                                           *
*                                                                             *
*  Description         :  This file interacts with BT Server UAPI Module      *
*                                                                             *
*                                                                             *
******************************************************************************/

#include <stdio.h>
#include <fcntl.h>
#include <unistd.h> /* pipe() */
#include <poll.h>
#include <stdint.h>
#include <string.h> /* memset() */
#include <sys/socket.h>
#include <sys/un.h>
#include <stdlib.h>
#include <time.h>
#include <dirent.h>
#include <syscall.h>
#include <sys/time.h>


#include "xbt.h"
#include "ucos.h"
#include "ucos_ii.h"
#include "type.h"


#include "uapi.h"
#include "uapi_defs.h"
#include "uapi_params.h"
#include "uapi_types.h"

#include "type.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "system_common.h"
#include "systemitc_api.h"
#include "systemutil_thread.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "diag_log.h"
#include "ucos.h"

#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"

#include "xbt.h"
#include "xbtstack.h"
#include "xbtdebug.h"
#include "xbtipc.h"

#include "bt_rcu_server_if.h"
#include "xuapi_sdk_srv.h"



#define BT_UAPI_DEFULT_ADAPTER_NAME "hci0"
#define BT_UAPI_DATA_CTRL_FIFO_NAME "/fifo/rcudatactrl"
#define BT_UAPI_DATA_CTRL_FIFO_NAME_LEN 20
OS_EVENT *BT_UAPI_CLIENT_EV_QUEUE = NULL;
static void *f_bt_uapi_client_queue[BT_UAPI_QUEUE_SIZE];
static BT_UAPI_CLIENT_DATA f_bt_uapi_clnt_data;
static int f_bt_uapi_data_ctrl_fifo_rfd = -1; /* xuapidatactrl fifo read fd */
static int f_bt_uapi_data_ctrl_fifo_wfd = -1;  /* xuapidatactrl fifo write fd */


static void xuapi_rcu_ota_client_task(void *arg);
static void xuapi_rcu_ota_client_data_processing_task(void *arg);
static int32_t _xuapi_rcu_ota_client_service_init(char *addr, char *name);
static int32_t _xuapi_rcu_ota_client_service_terminate(void);
static int32_t _xuapi_rcu_ota_client_register_device(char *addr, XBT_GATT_UUID *acq_uuid);
static int32_t _xuapi_rcu_ota_client_get_current_sw_version(char* addr, uint32_t* pu32_sw_version, uint32_t* pu32_sw_id);
static int32_t _xuapi_rcu_ota_client_get_image_sw_version(char* addr, char* pc_file_name ,uint32_t* pu32_sw_version, uint32_t* pu32_sw_id);
static int32_t _xuapi_rcu_ota_client_stop(char *addr);
static int32_t _xuapi_rcu_ota_client_close_session(char *addr);
static int32_t _xuapi_rcu_ota_client_get_device_sw_version_as_str( char* pc_bt_addr, char* pc_ver_string );

static void _xuapi_rcu_ota_client_async_event(uint32_t evt_id,uint8_t *pl,uint32_t pl_sz);
static void xuapi_rcu_ota_client_async_event_data_pkt(uint8_t *pl,uint32_t pl_sz);
static void xuapi_rcu_ota_client_async_event_ver_info(uint8_t *pl,uint32_t pl_sz);
static void xuapi_rcu_ota_client_async_event_download_progress(uint8_t *pl,uint32_t pl_sz);
static void xuapi_rcu_ota_client_async_event_resource_cleanup(uint8_t *pl,uint32_t pl_sz);
static int xuapi_rcu_ota_client_device_data_to_server(uint8_t*pl,uint32_t pl_sz);
static void xuapi_rcu_ota_client_write_uapi_pkt(BT_RCU_UPGRD_TASK_EVENT_DATA_PKT_PLD *pkt);
static void xuapi_rcu_ota_client_cleanup_resource(char *addr);

static XBT_RCU_OTA_OP f_bt_rcu_upgrd_op =
{
    .init = _xuapi_rcu_ota_client_service_init,
    .terminate = _xuapi_rcu_ota_client_service_terminate,
    .register_device = _xuapi_rcu_ota_client_register_device,
    .get_sw_version = _xuapi_rcu_ota_client_get_current_sw_version,
    .get_image_sw_version = _xuapi_rcu_ota_client_get_image_sw_version,
    .stop = _xuapi_rcu_ota_client_stop,
    .close_session = _xuapi_rcu_ota_client_close_session,
    .get_device_sw_version_as_str = _xuapi_rcu_ota_client_get_device_sw_version_as_str
};
static BT_CLIENT_RCU_UPGRADE_EVENT_OP f_bt_rcu_upgrd_client =
{
    .rcv_async_event = _xuapi_rcu_ota_client_async_event
};

/*******************************************************************************
 *  Function Name : xbt_rcu_ota_stack_init
 *  Description   : Register the interface with UAPI Client
 *  Parameters    : [IN] none
 *                  [OUT] XBT_RCU_OTA_OP **XBT_RCU_OTA_OP
 *  Returns       : int32_t ret
 ******************************************************************************/
int32_t xbt_rcu_ota_stack_init( XBT_RCU_OTA_OP **ppst_rcu_ota_op)
{
    int ret_val = -1;
    pthread_t thread_id;
    char f_uapi_ctrl_fifo[BT_UAPI_DATA_CTRL_FIFO_NAME_LEN] = {0}; /*fifo to moinitor data processing task*/
    do
    {
        XBT_D_INFO(("_xuapi_rcu_ota_client_service_init::Entry"));
        if(0 != BTIPCClient_Init())
        {
            break;
        }
        if(!ppst_rcu_ota_op)
        {
            XBT_D_ERROR(("OP func pointer NULL"));
            break;
        }
        if (BT_UAPI_CLIENT_EV_QUEUE == NULL)
        {
            BT_UAPI_CLIENT_EV_QUEUE  = OSQCreate(f_bt_uapi_client_queue, (UBYTE)BT_UAPI_QUEUE_SIZE);
            if (BT_UAPI_CLIENT_EV_QUEUE == NULL)
            {
                XBT_D_ERROR(("_xuapi_rcu_ota_client_service_init::Creating BT Client UAPI Event Queue Failed"));
                break;
            }
        }
        /*Create UAPI data control fifo to monitor data processing task*/
        strcpy_s(f_uapi_ctrl_fifo,BT_UAPI_DATA_CTRL_FIFO_NAME_LEN,BT_UAPI_DATA_CTRL_FIFO_NAME);
        ret_val = mkfifo(f_uapi_ctrl_fifo, S_IRWXU);
        if(0 != ret_val)
        {
            XBT_D_ERROR(("_xuapi_rcu_ota_client_service_init::Creating %s Failed",f_uapi_ctrl_fifo));
            break;
        }
        f_bt_uapi_data_ctrl_fifo_rfd    = open(f_uapi_ctrl_fifo, O_NONBLOCK|O_RDONLY);
        f_bt_uapi_data_ctrl_fifo_wfd   = open(f_uapi_ctrl_fifo, O_WRONLY);
        if((f_bt_uapi_data_ctrl_fifo_rfd == -1) || (f_bt_uapi_data_ctrl_fifo_wfd == -1))
        {
            XBT_D_ERROR(("_xuapi_rcu_ota_client_service_init::Open failed for %s",f_uapi_ctrl_fifo));
            break;
        }
        unlink((char*)f_uapi_ctrl_fifo);
        /*Create UAPI Task */
        if (OSTaskCreate(
                        xuapi_rcu_ota_client_task,
                        &thread_id,
                        (UBYTE)BT_UAPI_TASK_PRIORITY,
                        NULL,
                        NULL,
                        (USHORT)BT_UAPI_TASK_STACK_SIZE) != OS_NO_ERR)
        {
            XBT_D_ERROR(("_xuapi_rcu_ota_client_service_init::Creating BTM_UAPI_Task Failed"));
            break;
        }
        *ppst_rcu_ota_op = &f_bt_rcu_upgrd_op;
        ret_val = 0;
    }while(0);
    return ret_val;
}

/*******************************************************************************
 *  Function Name : xbt_rcu_ota_client_register_event_interface
 *  Description   : Register the interface with RCU Process
 *  Parameters    : [IN] none
 *                  [OUT] RCU_UPGRADE_OP **op
 *  Returns       : void
 ******************************************************************************/
void xbt_rcu_ota_client_register_event_interface(BT_CLIENT_RCU_UPGRADE_EVENT_OP **op)
{
    if(!op)
    {
        return;
    }
    *op = &f_bt_rcu_upgrd_client;
    return;
}

/*******************************************************************************
 *  Function Name : xbt_rcu_ota_client_register_event_interface
 *  Description   : Register the interface with RCU Process
 *  Parameters    : [IN] none
 *                  [OUT] RCU_UPGRADE_OP **op
 *  Returns       : void
 ******************************************************************************/
static int32_t _xuapi_rcu_ota_client_service_terminate(void)
{
    return 0;
}

/*******************************************************************************
 *  Function Name : _xuapi_rcu_ota_client_service_init
 *  Description   : Intialize the Client Session with RCU Process
 *  Parameters    : [IN] RCU address
 *                : [IN] RCU OTA File Name
 *                  [OUT] None
 *  Returns       : void
 ******************************************************************************/
static int32_t _xuapi_rcu_ota_client_service_init(char *addr, char *name)
{
    int32_t status = -1;
    uint32_t msg_len = 0;
    uint32_t msg_out_len = 0;
    IPCUtil_Message msg = {0};
    const uint8_t *args  = NULL;
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    int32_t ret_val = -1;
    BT_UAPI_RCU_PROC_UPGRD_EVT_IN_UPGRD_START strt_pld = {0};
    do
    {
        XBT_D_INFO(( "_xuapi_rcu_ota_client_service_init::Entry"));
        if(addr == NULL || name == NULL)
        {
            break;
        }
        msg_len += (uint32_t)sizeof(strt_pld);
        msg_out_len += (uint32_t)IPCUtil_SizeofInt32();
        IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);
        strcpy_s(strt_pld.addr,XBT_DEVICE_ADDRESS_LENGTH,addr);
        strcpy_s(strt_pld.ota_file_name,XBT_RCU_SOFTWARE_FILE_NAME_LENGTH,name);
        strt_pld.isBkgMode = 0; /*Make the upgrade process always in Foreground*/
        stat = IPCUtil_SerializeData(&msg,(uint8_t *)&strt_pld,(uint16_t)sizeof(strt_pld));
        if(SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = BT_CLIENT_TO_SERVER_IPC_RCU_INIT_SERVICE;
            ret_val= BTIPCClient_SendMsgToServer(IPC_MSG_TYPE_SYNC,&msg);
            if(ret_val != -1)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeserializeInt32(args, &ret_val);
                if(ret_val == OK)
                {
                    status = 0;
                }
            }
            else
            {
                XBT_D_ERROR(("_xuapi_rcu_ota_client_start::Failed to send msg {0x%x} ",*(msg.msg_id)));
            }
        }
        IPCUtil_FreeMessage(&msg);
    }while(0);
    XBT_D_INFO(("_xuapi_rcu_ota_client_start::returns %u", status));
    return status;
}

/*******************************************************************************
 *  Function Name : _xuapi_rcu_ota_client_register_device
 *  Description   : Registration request for UAPI device
 *  Parameters    : [IN] addr
 *                  [IN] acq_uuid
 *                  [OUT] None
 *  Returns       : int32_t
 ******************************************************************************/
static int32_t _xuapi_rcu_ota_client_register_device(char *addr, XBT_GATT_UUID *acq_uuid)
{
    int32_t status = 0;
    pthread_t thread_id;
    uint32_t msg_len = 0;
    uint32_t msg_out_len = 0;
    IPCUtil_Message msg = {0};
    const uint8_t *args  = NULL;
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    int32_t strcmp_rslt = 0;
    int32_t ret_val = -1;
    int read_fd = -1;
    do
    {
        XBT_D_INFO(("_xuapi_rcu_ota_client_register_device::Entry"));
        if(addr == NULL)
        {
            break;
        }
        XBT_D_INFO(("_xuapi_rcu_ota_client_register_device::{%s} dev registration req for uuid{%s}",addr,acq_uuid->gatt_uuid));
        strcmp_s(acq_uuid->gatt_uuid,XBT_DEVICE_SERVICE_UUIDS_LENGTH,BTUAPI_SW_UPDATE_READ_UUID,&strcmp_rslt);
        if(0 == strcmp_rslt)
        {
            strcpy_s(f_bt_uapi_clnt_data.gatt_uuid[BTUAPI_SW_UPDATE_READ_UUID_OFFSET].uuid,XBT_DEVICE_SERVICE_UUIDS_LENGTH,acq_uuid->gatt_uuid);
            f_bt_uapi_clnt_data.gatt_uuid[BTUAPI_SW_UPDATE_READ_UUID_OFFSET].read_fd = acq_uuid->fd;
            f_bt_uapi_clnt_data.gatt_uuid[BTUAPI_SW_UPDATE_READ_UUID_OFFSET].write_fd = -1;
        }
        strcmp_s(acq_uuid->gatt_uuid,XBT_DEVICE_SERVICE_UUIDS_LENGTH,BTUAPI_SW_UPDATE_WRITE_UUID,&strcmp_rslt);
        if(0 == strcmp_rslt)
        {
            strcpy_s(f_bt_uapi_clnt_data.gatt_uuid[BTUAPI_SW_UPDATE_WRITE_UUID_OFFSET].uuid,XBT_DEVICE_SERVICE_UUIDS_LENGTH,acq_uuid->gatt_uuid);
            f_bt_uapi_clnt_data.gatt_uuid[BTUAPI_SW_UPDATE_WRITE_UUID_OFFSET].read_fd = -1;
            f_bt_uapi_clnt_data.gatt_uuid[BTUAPI_SW_UPDATE_WRITE_UUID_OFFSET].write_fd = acq_uuid->fd;
        }
        if((f_bt_uapi_clnt_data.gatt_uuid[BTUAPI_SW_UPDATE_READ_UUID_OFFSET].read_fd != -1) &&
            (f_bt_uapi_clnt_data.gatt_uuid[BTUAPI_SW_UPDATE_READ_UUID_OFFSET].read_fd > 0) &&
            (f_bt_uapi_clnt_data.gatt_uuid[BTUAPI_SW_UPDATE_WRITE_UUID_OFFSET].write_fd != -1) &&
            (f_bt_uapi_clnt_data.gatt_uuid[BTUAPI_SW_UPDATE_WRITE_UUID_OFFSET].write_fd > 0) &&
            (f_bt_uapi_clnt_data.addr[0] == '\0'))
        {
            read_fd = f_bt_uapi_clnt_data.gatt_uuid[BTUAPI_SW_UPDATE_READ_UUID_OFFSET].read_fd;
            if(f_bt_uapi_clnt_data.taskActive == FALSE)
            {
                if (OSTaskCreate(
                            xuapi_rcu_ota_client_data_processing_task,
                            &thread_id,
                            (UBYTE)BT_UAPI_REMOTE_DTATA_PROCESSING_TASK_PRIORITY,
                            (void *)read_fd,
                            NULL,
                            (USHORT)BT_UAPI_REMOTE_DTATA_PROCESSING_TASK_STACK_SIZE) != OS_NO_ERR)
                {
                    XBT_D_ERROR(("_xuapi_rcu_ota_client_register_device::Creating xuapi_rcu_ota_client_data_processing_task Failed"));
                    status = -1;
                    break;
                }
            }
            strcpy_s(f_bt_uapi_clnt_data.addr,XBT_DEVICE_ADDRESS_LENGTH,addr);
            msg_len += XBT_DEVICE_ADDRESS_LENGTH;
            msg_out_len += (uint32_t)IPCUtil_SizeofInt32();
            IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);
            stat = IPCUtil_SerializeString(&msg, (uint8_t *)addr);
            if(SERIALIZE_OK == stat)
            {
                *(msg.msg_id) = BT_CLIENT_TO_SERVER_IPC_RCU_REGISTER_DEVICE;
                ret_val= BTIPCClient_SendMsgToServer(IPC_MSG_TYPE_SYNC,&msg);
                if(ret_val != -1)
                {
                    args = IPCUtil_GetOutBuffer(&msg);
                    args = IPCUtil_DeserializeInt32(args, &ret_val);
                    if(ret_val != OK)
                    {
                        status = -1;
                    }
                }
                else
                {
                    XBT_D_ERROR(("_xuapi_rcu_ota_client_register_device::Failed to send msg {0x%x}",*(msg.msg_id)));
                }
            }
            IPCUtil_FreeMessage(&msg);
        }
    }while(0);
    XBT_D_INFO(("_xuapi_rcu_ota_client_register_device::returns %u", status));
    return status;
}

/*******************************************************************************
 *  Function Name : _xuapi_rcu_ota_client_get_image_sw_version
 *  Description   : Request to Get the version Info for UAPI device
 *  Parameters    : [IN] addr
 *                  [OUT] sw_v
 *  Returns       : int32_t
 ******************************************************************************/

static int32_t _xuapi_rcu_ota_client_get_current_sw_version(char* addr, uint32_t* pu32_sw_version, uint32_t* pu32_sw_id)
{
    int32_t status = -1;
    uint32_t msg_len = 0;
    uint32_t msg_out_len = 0;
    IPCUtil_Message msg = {0};
    const uint8_t *args  = NULL;
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    int32_t ret_val = -1;
    BT_UAPI_VINFO rcuVer = {0};
    uint32_t ver_maj = 0;
    uint32_t ver_min = 0;

    do
    {
        if(addr == NULL || pu32_sw_version == NULL || pu32_sw_id == NULL)
        {
            break;
        }
        msg_len += XBT_DEVICE_ADDRESS_LENGTH;
        msg_out_len += (uint32_t)IPCUtil_SizeofInt32();
        msg_out_len += (uint32_t)(sizeof(BT_UAPI_VINFO));
        IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);
        stat = IPCUtil_SerializeString(&msg, (uint8_t *)addr);
        if(SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = BT_CLIENT_TO_SERVER_IPC_RCU_GET_CURRENT_VERSION;
            ret_val= BTIPCClient_SendMsgToServer(IPC_MSG_TYPE_SYNC,&msg);
            if(ret_val != -1)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeserializeInt32(args, &ret_val);
                args = IPCUtil_DeSerializeData(args,(uint8_t*)&rcuVer,sizeof(rcuVer));
                XBT_D_INFO(("_xuapi_rcu_ota_client_get_current_sw_version::msg{0x%x} Sent:: Returned status = %d",*(msg.msg_id),ret_val));
                if(ret_val == OK)
                {
                    XBT_D_INFO(("_xuapi_rcu_ota_client_get_current_sw_version::prdid={0x%x}:majV={0x%x}:minV={0x%x}",rcuVer.prod_id,rcuVer.majV,rcuVer.minV));
                    *pu32_sw_id = rcuVer.prod_id;
                    ver_maj = rcuVer.majV;
                    ver_min = rcuVer.minV;
                    *pu32_sw_version = (0x0000FFFF & ((ver_maj << 8) | ver_min));
                    status = 0;
                    break;
                }
            }
            else
            {
                XBT_D_ERROR(("_xuapi_rcu_ota_client_get_current_sw_version::Failed to send msg {0x%x}",*(msg.msg_id)));
            }
        }
        IPCUtil_FreeMessage(&msg);
    }while(0);
    return status;
}
/*******************************************************************************
 *  Function Name : _xuapi_rcu_ota_client_get_image_sw_version
 *  Description   : Request to Get the version Info for UAPI device
 *  Parameters    : [IN] addr
 *                  [OUT] None
 *  Returns       : STATUS
 ******************************************************************************/

static int32_t _xuapi_rcu_ota_client_get_image_sw_version(char* addr, char* pc_file_name ,uint32_t* pu32_sw_version, uint32_t* pu32_sw_id)
{
    int32_t status = -1;
    uint32_t msg_len = 0;
    uint32_t msg_out_len = 0;
    IPCUtil_Message msg = {0};
    const uint8_t *args  = NULL;
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    int32_t ret_val = -1;
    BT_UAPI_VINFO otaVer = {0};
    uint32_t ver_maj = 0;
    uint32_t ver_min = 0;

    do
    {
        if(addr == NULL || pc_file_name == NULL || pu32_sw_version == NULL || pu32_sw_id == NULL)
        {
            break;
        }
        msg_len += XBT_DEVICE_ADDRESS_LENGTH;
        msg_len += XBT_RCU_SOFTWARE_FILE_NAME_LENGTH;
        msg_out_len += (uint32_t)IPCUtil_SizeofInt32();
        msg_out_len += (uint32_t)(sizeof(BT_UAPI_VINFO));
        IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);
        stat = IPCUtil_SerializeString(&msg, (uint8_t *)addr);
        stat |= IPCUtil_SerializeString(&msg, (uint8_t *)pc_file_name);
        if(SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = BT_CLIENT_TO_SERVER_IPC_RCU_GET_OTA_IMAGE_VERSION;
            ret_val= BTIPCClient_SendMsgToServer(IPC_MSG_TYPE_SYNC,&msg);
            if(ret_val != -1)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeserializeInt32(args, &ret_val);
                args = IPCUtil_DeSerializeData(args,(uint8_t*)&otaVer,sizeof(otaVer));
                XBT_D_INFO(("_xuapi_rcu_ota_client_get_image_sw_version::msg {0x%x} Sent:: Returned status = %d",*(msg.msg_id),ret_val));
                if(ret_val == OK)
                {
                    XBT_D_INFO(("_xuapi_rcu_ota_client_get_image_sw_version::prdid={0x%x}:majV={0x%x}:minV={0x%x}",otaVer.prod_id,otaVer.majV,otaVer.minV));
                    *pu32_sw_id = otaVer.prod_id;
                    ver_maj = otaVer.majV;
                    ver_min = otaVer.minV;
                    *pu32_sw_version = (0x0000FFFF & ((ver_maj << 8) | ver_min));
                    status = 0;
                    break;
                }
            }
            else
            {
                XBT_D_ERROR(("_xuapi_rcu_ota_client_get_image_sw_version::Failed to send msg {0x%x}",*(msg.msg_id)));
            }
        }
        IPCUtil_FreeMessage(&msg);
    }while(0);
    return status;
}

/*******************************************************************************
 *  Function Name : _xuapi_rcu_ota_client_stop
 *  Description   : Handle the Stop request for on going OTA session
 *  Parameters    : [IN] addr
 *                  [OUT] None
 *  Returns       : STATUS
 ******************************************************************************/
static int32_t _xuapi_rcu_ota_client_stop(char *addr)
{
    /*Need to implement cancle update*/
    int32_t status = -1;
    uint32_t msg_len = 0;
    uint32_t msg_out_len = 0;
    IPCUtil_Message msg = {0};
    const uint8_t *args  = NULL;
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    BT_RCU_UPGRD_TASK_EVENT_CLEANUP_PLD task_pld = {0};
    int32_t ret_val = -1;

    do
    {
        XBT_D_INFO(("_xuapi_rcu_ota_client_stop::Entry"));
        if(addr == NULL)
        {
            break;
        }
        msg_len += XBT_DEVICE_ADDRESS_LENGTH;
        msg_out_len += (uint32_t)IPCUtil_SizeofInt32();
        IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);
        stat = IPCUtil_SerializeString(&msg, (uint8_t *)addr);
        if(SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = BT_CLIENT_TO_SERVER_IPC_RCU_OTA_STOP;
            ret_val= BTIPCClient_SendMsgToServer(IPC_MSG_TYPE_SYNC,&msg);
            if(ret_val != -1)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeserializeInt32(args, &ret_val);
                if(ret_val == OK)
                {
                    status = 0;
                }
            }
            else
            {
                XBT_D_ERROR(("_xuapi_rcu_ota_client_stop::Failed to send msg {0x%x} ",*(msg.msg_id)));
            }
        }
        IPCUtil_FreeMessage(&msg);
        strcpy_s(task_pld.addr,XBT_DEVICE_ADDRESS_LENGTH,addr);
        if (OSQEasyPost(
                    &task_pld,
                    (UBYTE)sizeof(task_pld),
                    BT_UAPI_CLIENT_EV_QUEUE,
                    (UBYTE)0xFF,
                    (UBYTE)0xFF,
                    (ULONG)BT_RCU_UPGRD_TASK_EVENT_RESOURCE_CLEANUP) != OS_NO_ERR)
        {
            XBT_D_ERROR(("_xuapi_rcu_ota_client_stop::Failed to post BT_RCU_UPGRD_TASK_EVENT_RESOURCE_CLEANUP"));
            break;
        }
    }while(0);
    XBT_D_INFO(("_xuapi_rcu_ota_client_stop::returns %u", status));
    return status;
}

/*******************************************************************************
 *  Function Name : _xuapi_rcu_ota_client_close_session
 *  Description   : API to Close the Upgradation Process
 *  Parameters    : [IN] addr
 *                  [OUT] None
 *  Returns       : STATUS
 ******************************************************************************/
static int32_t _xuapi_rcu_ota_client_close_session(char *addr)
{
    int32_t status = -1;
    uint32_t msg_len = 0;
    uint32_t msg_out_len = 0;
    IPCUtil_Message msg = {0};
    const uint8_t *args  = NULL;
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    BT_RCU_UPGRD_TASK_EVENT_CLEANUP_PLD task_pld = {0};
    int32_t ret_val = -1;

    do
    {
        XBT_D_INFO(("_xuapi_rcu_ota_client_close_session::Entry"));
        if(addr == NULL)
        {
            break;
        }
        msg_len += XBT_DEVICE_ADDRESS_LENGTH;
        msg_out_len += (uint32_t)IPCUtil_SizeofInt32();
        IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);
        stat = IPCUtil_SerializeString(&msg, (uint8_t *)addr);
        if(SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = BT_CLIENT_TO_SERVER_IPC_RCU_CLOSE_SESSION;
            ret_val= BTIPCClient_SendMsgToServer(IPC_MSG_TYPE_SYNC,&msg);
            if(ret_val != -1)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeserializeInt32(args, &ret_val);
                if(ret_val == OK)
                {
                    status = 0;
                }
            }
            else
            {
                XBT_D_ERROR(("_xuapi_rcu_ota_client_close_session::Failed to send msg {0x%x} ",*(msg.msg_id)));
            }
        }
        IPCUtil_FreeMessage(&msg);
        strcpy_s(task_pld.addr,XBT_DEVICE_ADDRESS_LENGTH,addr);
        if (OSQEasyPost(
                    &task_pld,
                    (UBYTE)sizeof(task_pld),
                    BT_UAPI_CLIENT_EV_QUEUE,
                    (UBYTE)0xFF,
                    (UBYTE)0xFF,
                    (ULONG)BT_RCU_UPGRD_TASK_EVENT_RESOURCE_CLEANUP) != OS_NO_ERR)
        {
            XBT_D_ERROR(("xuapi_rcu_ota_client_async_event_resource_cleanup::Failed to post BT_RCU_UPGRD_TASK_EVENT_RESOURCE_CLEANUP"));
            break;
        }
    }while(0);
    XBT_D_INFO(("_xuapi_rcu_ota_client_close_session::returns %u", status));
    return status;
}

/*******************************************************************************
 *  Function Name : _xuapi_rcu_ota_client_get_device_sw_version_as_str
 *  Description   : Get the version Info for UAPI device in string format
 *  Parameters    : [IN] pc_bt_addr
 *                  [OUT] pc_ver_string
 *  Returns       : int32_t
 ******************************************************************************/
int32_t _xuapi_rcu_ota_client_get_device_sw_version_as_str( char* pc_bt_addr, char* pc_ver_string )
{
    int32_t status = -1;
    uint32_t msg_len = 0;
    uint32_t msg_out_len = 0;
    IPCUtil_Message msg = {0};
    const uint8_t *args  = NULL;
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    int32_t ret_val = -1;
    BT_UAPI_VINFO rcuVer = {0};
    char rcuVerStr[BT_UAPI_MAX_VERSION_STRING];

    do
    {
        if(pc_bt_addr == NULL || pc_ver_string == NULL)
        {
            break;
        }
        msg_len += XBT_DEVICE_ADDRESS_LENGTH;
        msg_out_len += (uint32_t)IPCUtil_SizeofInt32();
        msg_out_len += (uint32_t)(sizeof(BT_UAPI_VINFO));
        IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);
        stat = IPCUtil_SerializeString(&msg, (uint8_t *)pc_bt_addr);
        if(SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = BT_CLIENT_TO_SERVER_IPC_RCU_GET_CURRENT_VERSION;
            ret_val= BTIPCClient_SendMsgToServer(IPC_MSG_TYPE_SYNC,&msg);
            if(ret_val != -1)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeserializeInt32(args, &ret_val);
                args = IPCUtil_DeSerializeData(args,(uint8_t*)&rcuVer,sizeof(rcuVer));
                XBT_D_INFO(("_xuapi_rcu_ota_client_get_device_sw_version_as_str::msg{0x%x} Sent:: Returned status = %d",*(msg.msg_id),ret_val));
                if(ret_val == OK)
                {
                    XBT_D_INFO(("_xuapi_rcu_ota_client_get_device_sw_version_as_str::prdid={0x%x}:majV={0x%x}:minV={0x%x}",rcuVer.prod_id,rcuVer.majV,rcuVer.minV));
                    sprintf(rcuVerStr,BT_UAPI_VER_STR_FORMAT,rcuVer.prod_id,rcuVer.majV,rcuVer.minV);
                    strcpy_s(pc_ver_string,BT_UAPI_MAX_VERSION_STRING,rcuVerStr);
                    status = 0;
                    break;
                }
            }
            else
            {
                XBT_D_ERROR(("_xuapi_rcu_ota_client_get_device_sw_version_as_str::Failed to send msg {0x%x}",*(msg.msg_id)));
            }
        }
        IPCUtil_FreeMessage(&msg);
    }while(0);
    return status;
}

/*******************************************************************************
 *  Function Name : _xuapi_rcu_ota_client_async_event
 *  Description   : Handle all the ASync event from BtRCU Process
 *  Parameters    : [IN] evt_id
 *                  [IN] pl
 *                  [IN] pl_sz
                    [OUT] none
 *  Returns       : void
 ******************************************************************************/
static void _xuapi_rcu_ota_client_async_event(uint32_t evt_id,uint8_t *pl,uint32_t pl_sz)
{
    switch(evt_id)
    {
        case BT_SERVER_TO_CLIENT_RCU_OTA_WRITE_DATA_PKT:
            xuapi_rcu_ota_client_async_event_data_pkt(pl,pl_sz);
            break;
        case BT_SERVER_TO_CLIENT_RCU_OTA_VRSION_INFO_AVAILABLE:
            xuapi_rcu_ota_client_async_event_ver_info(pl,pl_sz);
            break;
        case BT_SERVER_TO_CLIENT_RCU_OTA_UPGRADE_STATUS:
            xuapi_rcu_ota_client_async_event_download_progress(pl,pl_sz);
            break;
        case BT_SERVER_TO_CLIENT_RCU_OTA_CLEANUP_RESOURCE:
            xuapi_rcu_ota_client_async_event_resource_cleanup(pl,pl_sz);
            break;
        default:
            break;
    }
    return;
}

/*******************************************************************************
 *  Function Name : _xuapi_rcu_ota_client_async_event
 *  Description   : Handle UAPI data pkt ASync event from RCU Process
 *  Parameters    : [IN] pl
 *                  [IN] pl_sz
                    [OUT] none
 *  Returns       : void
 ******************************************************************************/
static void xuapi_rcu_ota_client_async_event_data_pkt(uint8_t *pl,uint32_t pl_sz)
{
    uint16_t len;
    BT_UAPI_RCU_PROC_UPGRD_EVT_DEVICE_DATA_PLD ipc_pld;
    BT_RCU_UPGRD_TASK_EVENT_DATA_PKT_PLD task_pld;
    int32_t strcmp_rslt = 0;

    len = (uint16_t)sizeof(ipc_pld);
    pl = (uint8_t *)IPCUtil_DeSerializeData(pl,(uint8_t *)&ipc_pld,len);
    do
    {
        strcmp_s(ipc_pld.addr,XBT_DEVICE_ADDRESS_LENGTH,f_bt_uapi_clnt_data.addr,&strcmp_rslt);
        if(strcmp_rslt)
        {
            break;
        }
        memcpy_s(task_pld.read_buff,BT_UAPI_MAX_BUFF_LEN,ipc_pld.read_buff,ipc_pld.buff_length);
        task_pld.buff_length = ipc_pld.buff_length;
        if (OSQEasyPost(
                    &task_pld,
                    (UBYTE)sizeof(task_pld),
                    BT_UAPI_CLIENT_EV_QUEUE,
                    (UBYTE)0xFF,
                    (UBYTE)0xFF,
                    (ULONG)BT_RCU_UPGRD_TASK_EVENT_WRITE_DATA_PKT) != OS_NO_ERR)
        {
            XBT_D_ERROR(("xuapi_rcu_ota_client_async_event_data_pkt::Failed to post BT_RCU_UPGRD_TASK_EVENT_WRITE_DATA_PKT"));
            break;
        }
    }while(0);
    return;
}

/*******************************************************************************
 *  Function Name : BTReceivedUAPIAsyncEvent
 *  Description   : Handle UAPI Version Info  ASync event from RCU Process
 *  Parameters    : [IN] pl
 *                  [IN] pl_sz
                    [OUT] none
 *  Returns       : void
 ******************************************************************************/
static void xuapi_rcu_ota_client_async_event_ver_info(uint8_t *pl,uint32_t pl_sz)
{
    uint16_t len;
    BT_UAPI_RCU_PROC_UPGRD_EVT_IN_VERSION_INFO ipc_pld;
    BT_RCU_UPGRD_TASK_EVENT_VERSION_PLD task_pld;
    int32_t str_cmp_result = 0;

    len = (uint16_t)sizeof(ipc_pld);
    pl = (uint8_t *)IPCUtil_DeSerializeData(pl,(uint8_t *)&ipc_pld,len);

    do
    {
        strcmp_s(ipc_pld.addr,XBT_DEVICE_ADDRESS_LENGTH,f_bt_uapi_clnt_data.addr,&str_cmp_result);
        if(str_cmp_result)
        {
            break;
        }
        strcpy_s(task_pld.addr,XBT_DEVICE_ADDRESS_LENGTH,ipc_pld.addr);
        memcpy_s(&task_pld.rcu,sizeof(BT_UAPI_VINFO),&ipc_pld.rcuV,sizeof(BT_UAPI_VINFO));
        if (OSQEasyPost(
                    &task_pld,
                    (UBYTE)sizeof(task_pld),
                    BT_UAPI_CLIENT_EV_QUEUE,
                    (UBYTE)0xFF,
                    (UBYTE)0xFF,
                    (ULONG)BT_RCU_UPGRD_TASK_EVENT_VERSION_INFO_AVAILABLE) != OS_NO_ERR)
        {
            XBT_D_ERROR(("xuapi_rcu_ota_client_async_event_ver_info::Failed to post BT_RCU_UPGRD_TASK_EVENT_VERSION_INFO_AVAILABLE"));
            break;
        }
    }while(0);
    return;
}

/*******************************************************************************
 *  Function Name : xuapi_rcu_ota_client_async_event_download_progress
 *  Description   : Handle UAPI S/W Upgrade Progress ASync event from RCU Process
 *  Parameters    : [IN] pl
 *                  [IN] pl_sz
                    [OUT] none
 *  Returns       : void
 ******************************************************************************/
static void xuapi_rcu_ota_client_async_event_download_progress(uint8_t *pl,uint32_t pl_sz)
{
    uint16_t len;
    BT_UAPI_RCU_PROC_UPGRD_EVT_PROGRESS ipc_pld;
    BT_RCU_UPGRD_TASK_EVENT_PROGRESS_PLD task_pld;
    int32_t str_cmp_result = 0;

    len = (uint16_t)sizeof(ipc_pld);
    pl = (uint8_t *)IPCUtil_DeSerializeData(pl,(uint8_t *)&ipc_pld,len);
    do
    {
        strcmp_s(ipc_pld.addr,XBT_DEVICE_ADDRESS_LENGTH,f_bt_uapi_clnt_data.addr,&str_cmp_result);
        if(str_cmp_result)
        {
            break;
        }
        strcpy_s(task_pld.addr,XBT_DEVICE_ADDRESS_LENGTH,ipc_pld.addr);
        memcpy_s(&task_pld.new_fw_ver,sizeof(BT_UAPI_VINFO),&ipc_pld.new_fw_ver,sizeof(BT_UAPI_VINFO));
        task_pld.prog_percent = ipc_pld.prog_percent;
        task_pld.status = ipc_pld.status;
        if (OSQEasyPost(
                    &task_pld,
                    (UBYTE)sizeof(task_pld),
                    BT_UAPI_CLIENT_EV_QUEUE,
                    (UBYTE)0xFF,
                    (UBYTE)0xFF,
                    (ULONG)BT_RCU_UPGRD_TASK_EVENT_PROGRESS_STATUS) != OS_NO_ERR)
        {
            XBT_D_ERROR(("xuapi_rcu_ota_client_async_event_download_progress::Failed to post BT_RCU_UPGRD_TASK_EVENT_PROGRESS_STATUS"));
            break;
        }
    }while(0);
    return;
}

/*******************************************************************************
 *  Function Name : xuapi_rcu_ota_client_async_event_resource_cleanup
 *  Description   : Handle Close Session ASync event from RCU Process
 *  Parameters    : [IN] pl
 *                  [IN] pl_sz
                    [OUT] none
 *  Returns       : void
 ******************************************************************************/
static void xuapi_rcu_ota_client_async_event_resource_cleanup(uint8_t *pl,uint32_t pl_sz)
{
    char dev_addr[XBT_DEVICE_ADDRESS_LENGTH] = {0};
    BT_RCU_UPGRD_TASK_EVENT_CLEANUP_PLD task_pld = {0};
    int32_t str_cmp_result = 0;

    pl = (uint8_t *)IPCUtil_DeSerializeString(pl,(uint8_t *)dev_addr);
    do
    {
        strcmp_s(dev_addr,XBT_DEVICE_ADDRESS_LENGTH,f_bt_uapi_clnt_data.addr,&str_cmp_result);
        if(str_cmp_result)
        {
            break;
        }
        strcpy_s(task_pld.addr,XBT_DEVICE_ADDRESS_LENGTH,dev_addr);
        if (OSQEasyPost(
                    &task_pld,
                    (UBYTE)sizeof(task_pld),
                    BT_UAPI_CLIENT_EV_QUEUE,
                    (UBYTE)0xFF,
                    (UBYTE)0xFF,
                    (ULONG)BT_RCU_UPGRD_TASK_EVENT_RESOURCE_CLEANUP) != OS_NO_ERR)
        {
            XBT_D_ERROR(("xuapi_rcu_ota_client_async_event_resource_cleanup::Failed to post BT_RCU_UPGRD_TASK_EVENT_RESOURCE_CLEANUP"));
            break;
        }
    }while(0);
    return;
}

/*******************************************************************************
 *  Function Name : xuapi_rcu_ota_client_write_uapi_pkt
 *  Description   : Write UAPI PKT to UAPI device
 *  Parameters    : [IN] pkt
 *                  [OUT] none
 *  Returns       : void
 ******************************************************************************/
static void xuapi_rcu_ota_client_write_uapi_pkt(BT_RCU_UPGRD_TASK_EVENT_DATA_PKT_PLD *pkt)
{
    ssize_t wrt_val = 0;
    if(f_bt_uapi_clnt_data.gatt_uuid[BTUAPI_SW_UPDATE_WRITE_UUID_OFFSET].write_fd != -1)
    {
        wrt_val = write(f_bt_uapi_clnt_data.gatt_uuid[BTUAPI_SW_UPDATE_WRITE_UUID_OFFSET].write_fd,pkt->read_buff,(size_t)pkt->buff_length);
        if(wrt_val == -1)
        {
            XBT_D_ERROR(("xuapi_rcu_ota_client_write_uapi_pkt::Write failed to UAPI_OUT WrtRtrnVal = %d",wrt_val));
            xuapi_rcu_ota_client_cleanup_resource(f_bt_uapi_clnt_data.addr);
        }
    }
    return;
}


/*******************************************************************************
 *  Function Name : xuapi_rcu_ota_client_cleanup_resource
 *  Description   : Close all the Resource
 *  Parameters    : [IN] addr
 *                  [OUT] none
 *  Returns       : void
 ******************************************************************************/
static void xuapi_rcu_ota_client_cleanup_resource(char *addr)
{
    int32_t str_cmp_result = 0;
    char cmd = 'T';
    do
    {
        XBT_D_INFO(("xuapi_rcu_ota_client_cleanup_resource::Entry"));
        strcmp_s(f_bt_uapi_clnt_data.addr,XBT_DEVICE_ADDRESS_LENGTH,addr,&str_cmp_result);
        if(str_cmp_result)
        {
            break;
        }
        XBT_D_INFO(("xuapi_rcu_ota_client_cleanup_resource::f_bt_uapi_clnt_data.addr={%s}:read_fd={%d}:write_fd={%d}",
            f_bt_uapi_clnt_data.addr,
            f_bt_uapi_clnt_data.gatt_uuid[BTUAPI_SW_UPDATE_READ_UUID_OFFSET].read_fd,
            f_bt_uapi_clnt_data.gatt_uuid[BTUAPI_SW_UPDATE_WRITE_UUID_OFFSET].write_fd));

        if(f_bt_uapi_clnt_data.taskActive == TRUE)
        {
            write(f_bt_uapi_data_ctrl_fifo_wfd,&cmd,sizeof(char));
            XBT_D_INFO(("Writing %c on fd=%d",cmd,f_bt_uapi_data_ctrl_fifo_wfd));
        }
        if(0 != xbt_stop_notify_fd(BT_UAPI_DEFULT_ADAPTER_NAME,addr,BTUAPI_SW_UPDATE_READ_UUID))
        {
            XBT_D_ERROR(("xuapi_rcu_ota_client_cleanup_resource::xbt_stop_notify_fd failed"));
        }
        if(f_bt_uapi_clnt_data.gatt_uuid[BTUAPI_SW_UPDATE_READ_UUID_OFFSET].read_fd != -1)
        {
            close(f_bt_uapi_clnt_data.gatt_uuid[BTUAPI_SW_UPDATE_READ_UUID_OFFSET].read_fd);
            f_bt_uapi_clnt_data.gatt_uuid[BTUAPI_SW_UPDATE_READ_UUID_OFFSET].read_fd = -1;
        }
        if(f_bt_uapi_clnt_data.gatt_uuid[BTUAPI_SW_UPDATE_WRITE_UUID_OFFSET].write_fd != -1)
        {
            close(f_bt_uapi_clnt_data.gatt_uuid[BTUAPI_SW_UPDATE_WRITE_UUID_OFFSET].write_fd);
            f_bt_uapi_clnt_data.gatt_uuid[BTUAPI_SW_UPDATE_WRITE_UUID_OFFSET].write_fd = -1;
        }
        f_bt_uapi_clnt_data.addr[0] = '\0';
        XBT_D_INFO(("xuapi_rcu_ota_client_cleanup_resource Exiting...taskActive=%d",f_bt_uapi_clnt_data.taskActive));
    }while(0);
    return;
}

/*******************************************************************************
 *  Function Name : xuapi_rcu_ota_client_device_data_to_server
 *  Description   : Send UAPI device data to server
 *  Parameters    : [IN] pl
 *                  [IN] pl_sz
 *                  [OUT] none
 *  Returns       : void
 ******************************************************************************/
static int xuapi_rcu_ota_client_device_data_to_server(uint8_t*pl,uint32_t pl_sz)
{
    uint32_t msg_len = 0;
    uint32_t msg_out_len = 0;
    IPCUtil_Message msg = {0};
    const uint8_t *args  = NULL;
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    int32_t ret_val = -1;
    int retval = OK;
    BT_UAPI_RCU_PROC_UPGRD_EVT_DEVICE_DATA_PLD pld = {0};

    do
    {
        if(pl == NULL || pl_sz == 0 || (f_bt_uapi_clnt_data.addr[0] == '\0'))
        {
            break;
        }
        msg_len += (uint32_t)sizeof(pld);
        msg_out_len += (uint32_t)IPCUtil_SizeofInt32();
        IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);

        memcpy_s(pld.read_buff,BT_UAPI_MAX_BUFF_LEN,pl,pl_sz);
        pld.buff_length = pl_sz;
        strcpy_s(pld.addr,XBT_DEVICE_ADDRESS_LENGTH,f_bt_uapi_clnt_data.addr);
        stat = IPCUtil_SerializeData(&msg,(uint8_t *)&pld,(uint16_t)msg_len);
        if(SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = BT_CLIENT_TO_SERVER_IPC_RCU_DEVICE_DATA_AVAILABLE;
            ret_val= BTIPCClient_SendMsgToServer(IPC_MSG_TYPE_SYNC,&msg);
            if(ret_val != -1)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeserializeInt32(args, &ret_val);
            }
            else
            {
                XBT_D_ERROR(("xuapi_rcu_ota_client_device_data_to_server::Failed to send msg RCU_PROC_UPGRD_EVT_IN_DEVICE_DATA_AVAILABLE "));
                retval = NOT_OK;
            }
        }
        IPCUtil_FreeMessage(&msg);
    }while(0);
    return retval;
}

/*******************************************************************************
 *  Function Name : xuapi_rcu_ota_client_data_processing_task
 *  Description   : Task to monitor incoming data from Remote device
 *  Parameters    : [IN] arg
 *                  [OUT] none
 *  Returns       : void
 ******************************************************************************/
static void xuapi_rcu_ota_client_data_processing_task(void * arg)
{
    struct pollfd pollList[2];
    uint8_t buf[BT_UAPI_MAX_BUFF_LEN];
    char cmd_rcv = '\0';
    INT32 fd = (INT32)((intptr_t)(arg));
    INT32 events;
    ssize_t bytes_read;
    static INT32 ntime_out = 0;

    memset_s(&pollList,sizeof(struct pollfd) * 2,0, sizeof(struct pollfd) * 2);
    pollList[0].fd = fd;
    pollList[0].events = (POLLIN | POLLRDHUP);
    pollList[1].fd = f_bt_uapi_data_ctrl_fifo_rfd;
    pollList[1].events = POLLIN;
    f_bt_uapi_clnt_data.taskActive = TRUE;
    while(f_bt_uapi_clnt_data.taskActive)
    {
        events = poll(pollList,2,BTUAPI_DEVICE_DATA_PROCESSING_TIMEOUT_VAL);
        if(events < 0)
        {
            break;
        }
        if(events == 0)
        {
            ntime_out ++;
            if(f_bt_uapi_clnt_data.taskActive == FALSE)
            {
                XBT_D_ERROR(("xuapi_rcu_ota_client_data_processing_task:: Exit the Task;"));
                break;
            }
            if(ntime_out >= BTUAPI_DEVICE_DATA_PROCESSING_TIMEOUT_MAX)
            {
                XBT_D_INFO(("xuapi_rcu_ota_client_data_processing_task::Reached Maximum Timeout counter{%d}",BTUAPI_DEVICE_DATA_PROCESSING_TIMEOUT_MAX));
                ntime_out = 0;
                f_bt_uapi_clnt_data.taskActive = FALSE;
                if(f_bt_uapi_clnt_data.gatt_uuid[BTUAPI_SW_UPDATE_READ_UUID_OFFSET].read_fd != -1)
                {
                    close(fd);
                    f_bt_uapi_clnt_data.gatt_uuid[BTUAPI_SW_UPDATE_READ_UUID_OFFSET].read_fd = -1;
                }
                if(f_bt_uapi_clnt_data.gatt_uuid[BTUAPI_SW_UPDATE_WRITE_UUID_OFFSET].write_fd != -1)
                {
                    close(f_bt_uapi_clnt_data.gatt_uuid[BTUAPI_SW_UPDATE_WRITE_UUID_OFFSET].write_fd);
                    f_bt_uapi_clnt_data.gatt_uuid[BTUAPI_SW_UPDATE_WRITE_UUID_OFFSET].write_fd = -1;
                }
                (void)_xuapi_rcu_ota_client_close_session(f_bt_uapi_clnt_data.addr);
                break;
            }
        }
        else
        {
            if((pollList[0].revents & POLLIN) == POLLIN)
            {
                bytes_read = read (fd, buf, sizeof(buf));
                /*Process the incoming device data*/
                if((bytes_read > 0) && (OK != xuapi_rcu_ota_client_device_data_to_server(buf,(uint32_t)bytes_read)))
                {
                    XBT_D_ERROR(("xuapi_rcu_ota_client_data_processing_task::Failed to post BT_UAPI_EVENT_DEVICE_DATA"));
                }
                if(!ntime_out)
                {
                    ntime_out = 0;
                }
            }
            if((pollList[0].revents & (POLLRDHUP | POLLHUP | POLLERR | POLLNVAL))) 
            {
                /* Recevied error event */
                XBT_D_INFO(("xuapi_rcu_ota_client_data_processing_task::Received Error, Closing Task"));
                ntime_out = 0;
                f_bt_uapi_clnt_data.taskActive = FALSE;
                if(f_bt_uapi_clnt_data.gatt_uuid[BTUAPI_SW_UPDATE_READ_UUID_OFFSET].read_fd != -1)
                {
                    close(fd);
                    f_bt_uapi_clnt_data.gatt_uuid[BTUAPI_SW_UPDATE_READ_UUID_OFFSET].read_fd = -1;
                }
                if(f_bt_uapi_clnt_data.gatt_uuid[BTUAPI_SW_UPDATE_WRITE_UUID_OFFSET].write_fd != -1)
                {
                    close(f_bt_uapi_clnt_data.gatt_uuid[BTUAPI_SW_UPDATE_WRITE_UUID_OFFSET].write_fd);
                    f_bt_uapi_clnt_data.gatt_uuid[BTUAPI_SW_UPDATE_WRITE_UUID_OFFSET].write_fd = -1;
                }
                (void)_xuapi_rcu_ota_client_close_session(f_bt_uapi_clnt_data.addr);
                break;
            }
            if((pollList[1].revents & POLLIN))
            {
                bytes_read = read (f_bt_uapi_data_ctrl_fifo_rfd, &cmd_rcv, sizeof(char));
                XBT_D_INFO(("xuapi_rcu_ota_client_data_processing_task::Received Closing Session event %c",cmd_rcv));
                if(cmd_rcv == 'T')
                {
                    /* Recevied closing event */
                    f_bt_uapi_clnt_data.taskActive = FALSE;
                }
                else
                {
                    continue;
                }
            }
        }
    }
    return;
}

/*******************************************************************************
 *  Function Name : xuapi_rcu_ota_client_task
 *  Description   : Task to monitor UAPI client Session
 *  Parameters    : [IN] arg
 *                  [OUT] none
 *  Returns       : void
 ******************************************************************************/
static void xuapi_rcu_ota_client_task(void *arg)
{
    OSMsg *msg = NULL;
    UBYTE err;
    ULONG event = 0;
    void *payload;

    BT_RCU_UPGRD_TASK_EVENT_DATA_PKT_PLD *pkt_pld;
    BT_RCU_UPGRD_TASK_EVENT_VERSION_PLD *ver_pld;
    BT_RCU_UPGRD_TASK_EVENT_PROGRESS_PLD *prog_pld;
    BT_RCU_UPGRD_TASK_EVENT_CLEANUP_PLD *clean_pld;
    XBT_EVENT_RCU_OTA_PROGRESS_PAYLOAD   rcu_ota_download_percent_payload = { 0 };
    XBT_EVENT   event_xbt;
    do
    {
        msg = OSQPend(BT_UAPI_CLIENT_EV_QUEUE, OS_NO_TIMEOUT, &err);
        if(msg != NULL)
        {
            event = msg->msg_ev;
            payload = msg->msg_pl;
        }
        switch(event)
        {
            case BT_RCU_UPGRD_TASK_EVENT_WRITE_DATA_PKT:
                /*Send the data pkt to RCU device*/
                pkt_pld = (BT_RCU_UPGRD_TASK_EVENT_DATA_PKT_PLD*)payload;
                xuapi_rcu_ota_client_write_uapi_pkt(pkt_pld);
                break;
            case BT_RCU_UPGRD_TASK_EVENT_VERSION_INFO_AVAILABLE:
                ver_pld = (BT_RCU_UPGRD_TASK_EVENT_VERSION_PLD*)payload;
                /*This event should be posted to Application*/
                strcpy_s(rcu_ota_download_percent_payload.au8_dev_addr,XBT_DEVICE_ADDRESS_LENGTH,ver_pld->addr);
                rcu_ota_download_percent_payload.u32_download_percent = 0;
                rcu_ota_download_percent_payload.i32_status = XBT_RCU_OTA_STATUS_VERSION_AVAILABLE;

                XBT_D_INFO(("xuapi_rcu_ota_client_task::BT_RCU_UPGRD_TASK_EVENT_VERSION_INFO_AVAILABLE::{val = %d}", rcu_ota_download_percent_payload.i32_status));
                XBT_D_INFO(("{RCU Firmware Version : {prdID=%d},{majV=%d},minV=%d}}",
                                ver_pld->rcu.prod_id,ver_pld->rcu.majV,ver_pld->rcu.minV));

                event_xbt.event_id    = XBT_EVENT_RCU_OTA_DOWNLOAD_STATUS;
                event_xbt.payload     = &rcu_ota_download_percent_payload;
                event_xbt.payload_len = sizeof (rcu_ota_download_percent_payload);
                if (xbth_send_event(&event_xbt) != 0)
                {
                    XBT_D_ERROR(("sending XBT_EVENT_RCU_OTA_UPGRADE_STATUS event failed\n"));
                }
                break;
            case BT_RCU_UPGRD_TASK_EVENT_PROGRESS_STATUS:
                prog_pld = (BT_RCU_UPGRD_TASK_EVENT_PROGRESS_PLD*)payload;
                /*This event should be posted to Application*/
                if((prog_pld->status == OTA_UPGRADE_IN_PROGRESS) || 
                    (prog_pld->status == OTA_UPGRADE_COMPLETE))
                {
                    if(prog_pld->status == OTA_UPGRADE_COMPLETE)
                    {
                        XBT_D_INFO(("RCU New Firmware Version {%d.%d.%d}",
                            prog_pld->new_fw_ver.prod_id, prog_pld->new_fw_ver.majV, prog_pld->new_fw_ver.minV));
                    }
                }
                strcpy_s(rcu_ota_download_percent_payload.au8_dev_addr,XBT_DEVICE_ADDRESS_LENGTH,prog_pld->addr);
                rcu_ota_download_percent_payload.u32_download_percent = prog_pld->prog_percent;
                switch(prog_pld->status)
                {
                    case OTA_UPGRADE_STARTED:
                        rcu_ota_download_percent_payload.i32_status = XBT_RCU_OTA_STATUS_STARTED;
                        break;
                    case OTA_UPGRADE_IN_PROGRESS:
                        rcu_ota_download_percent_payload.i32_status = XBT_RCU_OTA_STATUS_IN_PROGRESS;
                        break;
                    case OTA_UPGRADE_COMPLETE:
                        rcu_ota_download_percent_payload.i32_status = XBT_RCU_OTA_STATUS_COMPLETED;
                        break;
                    case OTA_UPGRADE_FAILED_LOW_BATTERY:
                        rcu_ota_download_percent_payload.i32_status = XBT_RCU_OTA_STATUS_BATTERY_LOW;
                        break;
                    case OTA_UPGRADE_TIMEDOUT:
                        rcu_ota_download_percent_payload.i32_status = XBT_RCU_OTA_STATUS_NOT_CONNECTED;
                        break;
                    case OTA_UPGRADE_BKGD_MODE_IN_PROGRESS:
                        rcu_ota_download_percent_payload.i32_status = XBT_RCU_OTA_STATUS_ABORTED;
                        break;
                    case OTA_UPGRADE_FAILED:
                    case OTA_UPGRADE_CANCELLED:
                    case OTA_UPGRADE_ACTIVATE_REQ_FAILED:
                        rcu_ota_download_percent_payload.i32_status = XBT_RCU_OTA_STATUS_FAILED;
                        break;
                    default:
                        rcu_ota_download_percent_payload.i32_status = XBT_RCU_OTA_STATUS_FAILED;
                        break;
                }
                event_xbt.event_id    = XBT_EVENT_RCU_OTA_DOWNLOAD_STATUS;
                event_xbt.payload     = &rcu_ota_download_percent_payload;
                event_xbt.payload_len = sizeof (rcu_ota_download_percent_payload);
                if (xbth_send_event(&event_xbt) != 0)
                {
                    XBT_D_ERROR(("sending XBT_EVENT_RCU_OTA_UPGRADE_STATUS event failed\n"));
                }
                break;
            case BT_RCU_UPGRD_TASK_EVENT_RESOURCE_CLEANUP:
                /*Clean-up the acquired resources*/
                clean_pld = (BT_RCU_UPGRD_TASK_EVENT_CLEANUP_PLD*)payload;
                xuapi_rcu_ota_client_cleanup_resource(clean_pld->addr);
                break;
            default:
                break;
        }
        if (msg)
        {
            OSFreeMsgBuffer(msg);
        }
    }while(1);
    return;
}

