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
*
* Project Name             : EvoConnect
* Task/Module Name         : BT Process
* File Name                : btipc_server.c
* Author                   : Suman
* Description              : BT Process API handler.
***********************************************************************/

#include <stdint.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <pthread.h>
#include <semaphore.h> 
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <linux/input.h>
#include <sys/ioctl.h>

#include "xbt.h"
#include "xbtstack.h"
#include "xbtdebug.h"
#include "xmtkmanager.h"
#include "xbthandler.h"
#include "xbtipc.h"
#include "btipc_server.h"
#include "ucos.h"
#include "ucos_ii.h"

#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"

#include "mtk_audio.h"
#include "mtk_bt_service_gap_wrapper.h"
#include "mtk_bt_service_a2dp_wrapper.h"
#include "mtk_bt_service_hidh_wrapper.h"
#include "mtk_bt_service_gattc_wrapper.h"
#include "rw_init_mtk_bt_service.h"

#include "bt_rcu_server_if.h"

#define BT_SERVER_STACK_SIZE 4096
#define BT_SERVER_TASK_PRIORITY 230
#define BT_SERVER_QUEUE_SIZE           8

static void *f_bt_queue[BT_SERVER_QUEUE_SIZE];
OS_EVENT *BT_SERVER_EV_QUEUE = NULL;

static bt_server_rcu_ota_ops_t* gspst_rcu_ota_ops = 0;
extern void xomni_rcu_ota_gatt_register(char *addr);
extern void xomni_rcu_ota_start(BT_OMNI_EVENT_START_OTA_PLD *ota_strt_pld);
extern void xomni_rcu_ota_stop();
void BTServer_Task(void*);
/*******************************************************************************
 *  Function Name : BTServer_Task
 *  Description   : Task for BT process to handle MW API request and iteract
 *                  with driver
 *
 *  Parameters    :none
 *  Changes       :
 *  Returns       : none
 ******************************************************************************/
void BTServer_Task(void* param)
{
    OSMsg *msg = NULL;
    UBYTE err;
    ULONG event = 0;
    void *payload = NULL;
    CLIENT_TO_SERVER_IPC_START_SCAN_PLD *scan_pld = NULL;
    CLIENT_TO_SERVER_IPC_PAIR_DEVICE_PLD *pair_pld= NULL;
    CLIENT_TO_SERVER_IPC_REMOVE_REMOTE_DEVICE_PLD *dev_remove_pld = NULL;
    CLIENT_TO_SERVER_IPC_CONNECTION_REMOTE_DEVICE_PLD *cnct_pld = NULL;
    uint8_t dev_addr[BT_DEVICE_ADDRESS_LENGTH] = {0};
    uint32_t dev_val;
    do{
        msg = OSQPend(BT_SERVER_EV_QUEUE, OS_NO_TIMEOUT, &err);
        if(msg != NULL)
        {
            event = msg->msg_ev;
            payload = msg->msg_pl;
        }
        BT_PROC_DBG_S((dbg_buff,"Msg received in BT_SERVER_EV_QUEUE msgid=%x\n",event));
        switch(event)
        {
            case BT_CLIENT_TO_SERVER_IPC_INIT_BLUETOOTH:
                xmtk_bluetooth_init();
                break;
            case BT_CLIENT_TO_SERVER_IPC_START_SCAN:
                scan_pld = (CLIENT_TO_SERVER_IPC_START_SCAN_PLD*)payload;
                if(scan_pld != NULL)
                {
                    dev_val = scan_pld->discovery_filter;
                    BT_PROC_DBG_S((dbg_buff,"Invoking xmtk_bluetooth_startscan() with filter val=%x\n",dev_val));
                    xmtk_bluetooth_startscan(dev_val);
                }
                break;
            case BT_CLIENT_TO_SERVER_IPC_STOP_SCAN:
                xmtk_bluetooth_stopscan();
                break;
            case BT_CLIENT_TO_SERVER_IPC_PAIR_DEVICE:
                pair_pld = (CLIENT_TO_SERVER_IPC_PAIR_DEVICE_PLD*)payload;
                if(pair_pld != NULL)
                {
                    dev_val = pair_pld->device_type;
                    strcpy_s((char*)dev_addr,BT_DEVICE_ADDRESS_LENGTH,(const char*)pair_pld->device_addr);
                    BT_PROC_DBG_S((dbg_buff,"Invoking a_mtkapi_bt_gap_pair addr[%s],dev_type=[%d]\n",dev_addr,dev_val));
                    xmtk_bluetooth_pair((char *)dev_addr, (int32_t)dev_val);
                }
                break;
            case BT_CLIENT_TO_SERVER_IPC_REMOVE_REMOTE_DEVICE:
                dev_remove_pld = (CLIENT_TO_SERVER_IPC_REMOVE_REMOTE_DEVICE_PLD*)payload;
                if(dev_remove_pld != NULL)
                {
                    strcpy_s((char*)dev_addr,BT_DEVICE_ADDRESS_LENGTH,(const char*)dev_remove_pld->device_addr);
                    BT_PROC_DBG_S((dbg_buff,"Invoking xmtk_bluetooth_unpair addr[%s]\n",dev_addr));
                    xmtk_bluetooth_unpair((char*)dev_addr);
                }
                break;
            case BT_CLIENT_TO_SERVER_IPC_CONNECT_REMOTE_DEVICE:
                cnct_pld = (CLIENT_TO_SERVER_IPC_CONNECTION_REMOTE_DEVICE_PLD*)payload;
                if(cnct_pld != NULL)
                {
                    dev_val = cnct_pld->dev_profile;
                    strcpy_s((char*)dev_addr,BT_DEVICE_ADDRESS_LENGTH,(const char*)cnct_pld->device_addr);
                    BT_PROC_DBG_S((dbg_buff,"Invoking xmtk_bluetooth_connect addr[%s],dev_profile=[%d]\n",dev_addr,dev_val));
                    xmtk_bluetooth_connect((int32_t*)&dev_val,(char*)dev_addr);
                }
                break;
            case BT_CLIENT_TO_SERVER_IPC_DISCONNECT_REMOTE_DEVICE:
                cnct_pld = (CLIENT_TO_SERVER_IPC_CONNECTION_REMOTE_DEVICE_PLD*)payload;
                if(cnct_pld != NULL)
                {
                    dev_val = cnct_pld->dev_profile;
                    strcpy_s((char*)dev_addr,BT_DEVICE_ADDRESS_LENGTH,(const char*)cnct_pld->device_addr);
                    BT_PROC_DBG_S((dbg_buff,"Invoking xmtk_bluetooth_disconnect addr[%s],dev_profile=[%d]\n",dev_addr,dev_val));
                    xmtk_bluetooth_disconnect((int32_t*)&(dev_val),(char*)dev_addr);
                }
                break;
            case BT_CLIENT_TO_SERVER_IPC_RCU_REGISTER_DEVICE:
                {
                    BT_OMNI_EVENT_REGISTER_GATT_PLD *pld = (BT_OMNI_EVENT_REGISTER_GATT_PLD*)payload;
                    char address[BT_DEVICE_ADDRESS_LENGTH] = {0};
                    if(pld != NULL)
                    {
                        strcpy_s(address,XBT_DEVICE_ADDRESS_LENGTH,pld->addr);
                        BT_PROC_DBG_S((dbg_buff,"Invoking xomni_rcu_ota_gatt_register addr[%s]\n",address));
                        xomni_rcu_ota_gatt_register(address);
                    }
                }
                break;
            case BT_CLIENT_TO_SERVER_IPC_RCU_INIT_SERVICE:
                {
                    BT_OMNI_EVENT_START_OTA_PLD  *pld = (BT_OMNI_EVENT_START_OTA_PLD*)payload;
                    if(pld != NULL)
                    {
                        xomni_rcu_ota_start(pld);
                    }
                }
                break;
            case BT_CLIENT_TO_SERVER_IPC_RCU_OTA_STOP:
                {
                    xomni_rcu_ota_stop();
                }
                break;
            default:
                BT_PROC_DBG_S((dbg_buff,"msgid=%x Not Handled!!!\n",event));
                break;
        }
        if (msg)
        {
            OSFreeMsgBuffer(msg);
        }
    }while(1);
    return ;
}

/*******************************************************************************
 *  Function Name : BTServer_createtask
 *  Description   : Create a task for BT process to handle MW API request
 *
 *  Parameters    :none
 *  Changes       :
 *  Returns       : Will return the status of task creation and msgq creation
 ******************************************************************************/
int32_t BTServer_createtask()
{
    int result = -1;
    pthread_t thread_id;

    do{
        /* Create BT Server API Queue */
        if (BT_SERVER_EV_QUEUE == NULL)
        {
            BT_SERVER_EV_QUEUE  = OSQCreate(f_bt_queue, (UBYTE)BT_SERVER_QUEUE_SIZE);
            if (BT_SERVER_EV_QUEUE == NULL)
            {
                BT_PROC_DBG_S((dbg_buff, "Creating BT Server API Queue Failed"));
                break;
            }
        }
        if (OSTaskCreate(
                    BTServer_Task,
                    &thread_id,
                    (UBYTE)BT_SERVER_TASK_PRIORITY,
                    NULL,
                    NULL,
                    (USHORT)BT_SERVER_STACK_SIZE) != OS_NO_ERR)
        {
            BT_PROC_DBG_S((dbg_buff, "Creating BT_server_handler Task Failed\n"));
            break;
        }
        else
        {
            BT_PROC_DBG_S((dbg_buff, "Creating BT_server_handler Task Sucess\n"));
            result = 0;
        }
    }while(0);
    return result;
}
int32_t BTServer_Post_Msg_To_Task(uint32_t msg_id,void *payload)
{
    int32_t retVal = 0;
    switch(msg_id)
    {
        case BT_CLIENT_TO_SERVER_IPC_RCU_REGISTER_DEVICE:
        {
            BT_OMNI_EVENT_REGISTER_GATT_PLD *pld = (BT_OMNI_EVENT_REGISTER_GATT_PLD*)payload;
            BT_PROC_DBG_S((dbg_buff, "BTServer_Post_Msg_To_Task::Received BT_CLIENT_TO_SERVER_IPC_RCU_REGISTER_DEVICE\n"));
            if (OSQEasyPost(
                        pld,
                        (UBYTE)sizeof(BT_OMNI_EVENT_REGISTER_GATT_PLD),
                        BT_SERVER_EV_QUEUE,
                        (UBYTE)0xFF,
                        (UBYTE)0xFF,
                        (ULONG)BT_CLIENT_TO_SERVER_IPC_RCU_REGISTER_DEVICE) != OS_NO_ERR)
            {
                BT_PROC_DBG_S((dbg_buff, "Posting BT_CLIENT_TO_SERVER_IPC_RCU_REGISTER_DEVICE, Event Failed\n"));
                retVal = -1;
            }
        }
        break;
        case BT_CLIENT_TO_SERVER_IPC_RCU_INIT_SERVICE:
        {
            BT_OMNI_EVENT_START_OTA_PLD  *pld = (BT_OMNI_EVENT_START_OTA_PLD*)payload;
            if (OSQEasyPost(
                        pld,
                        (UBYTE)sizeof(BT_OMNI_EVENT_START_OTA_PLD),
                        BT_SERVER_EV_QUEUE,
                        (UBYTE)0xFF,
                        (UBYTE)0xFF,
                        (ULONG)BT_CLIENT_TO_SERVER_IPC_RCU_INIT_SERVICE) != OS_NO_ERR)
            {
                BT_PROC_DBG_S((dbg_buff, "Posting BT_CLIENT_TO_SERVER_IPC_RCU_REGISTER_DEVICE, Event Failed\n"));
                retVal = -1;
            }
        }
        break;
        case BT_CLIENT_TO_SERVER_IPC_RCU_OTA_STOP:
        {
            if (OSQEasyPost(
                    NULL,
                    (UBYTE)0,
                    BT_SERVER_EV_QUEUE,
                    (UBYTE)0xFF,
                    (UBYTE)0xFF,
                    (ULONG)BT_CLIENT_TO_SERVER_IPC_RCU_OTA_STOP) != OS_NO_ERR)
            {
                BT_PROC_DBG_S((dbg_buff, "Posting BT_CLIENT_TO_SERVER_IPC_RCU_OTA_STOP Event Failed\n"));
                retVal = -1;
            }
        }
        break;
        default:
        {
            BT_PROC_DBG_S((dbg_buff, "BTServer_Post_Msg_To_Task::Invalid Event to post on BTServer Task\n"));
            retVal = -1;
        }
        break;
    }
}

/*******************************************************************************
 *  Function Name : BTServer_IPC_Init_Bluetooth
 *  Description   : Handle Bluetooth driver Initialization request from MW
 *
 *  Parameters    : [in] msg_id     - Message ID
 *                  [in] pl         - Message buffer
 *                  [in] pl_sz      - Message buffer size
 *                  [out] msg       - Sync message reply buffer
 *  Changes       :
 *  Returns       : none
 ******************************************************************************/

void BTServer_IPC_Init_Bluetooth( uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *ret_msg)
{
    uint32_t msg_len     = 0u;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    int32_t api_status = OK;

    msg_len = IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofInt32();

    BT_PROC_DBG_S((dbg_buff,"BTServer_IPC_Init_Bluetooth got invoked msgid= %d\n",msg_id));
    IPCUtil_AllocateMessage(ret_msg, msg_len, 0);

    if (OSQEasyPost(
                    NULL,
                    (UBYTE)0,
                    BT_SERVER_EV_QUEUE,
                    (UBYTE)0xFF,
                    (UBYTE)0xFF,
                    (ULONG)BT_CLIENT_TO_SERVER_IPC_INIT_BLUETOOTH) != OS_NO_ERR)
    {
        BT_PROC_DBG_S((dbg_buff, "Posting BT_CLIENT_TO_SERVER_IPC_INIT_BLUETOOTH Event Failed\n"));
        api_status = NOT_OK;
    }
    BT_PROC_DBG_S((dbg_buff,"BTServer_IPC_Init_Bluetooth returned= %d\n",api_status));
    status = IPCUtil_SerializeUint32(ret_msg, 0);
    status |= IPCUtil_SerializeInt32(ret_msg,api_status);
    if(SERIALIZE_OK == status)
    {
        BT_PROC_DBG_S((dbg_buff,"IPCUtil_SerializeUint32 SERIALIZE_OK\n"));
    }
    return;
}

/*******************************************************************************
 *  Function Name : BTServer_IPC_Start_Scan
 *  Description   : Handle Bluetooth Scan request from MW
 *
 *  Parameters    : [in] msg_id     - Message ID
 *                  [in] pl         - Message buffer
 *                  [in] pl_sz      - Message buffer size
 *                  [out] msg       - Sync message reply buffer
 *  Changes       :
 *  Returns       : none
 ******************************************************************************/

void BTServer_IPC_Start_Scan( uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *ret_msg)
{
    uint32_t msg_len     = 0u;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    int32_t api_status = OK;
    CLIENT_TO_SERVER_IPC_START_SCAN_PLD pld = {0};

    msg_len = IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofInt32();

    IPCUtil_AllocateMessage(ret_msg, msg_len, 0);

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl,(uint32_t *) &pld.discovery_filter);
    BT_PROC_DBG_S((dbg_buff,"BTServer_IPC_Start_Scan got invoked msgid= %d discovery_filter=%d\n",msg_id,pld.discovery_filter));

    if (OSQEasyPost(
                    &pld,
                    (UBYTE)sizeof(CLIENT_TO_SERVER_IPC_START_SCAN_PLD),
                    BT_SERVER_EV_QUEUE,
                    (UBYTE)0xFF,
                    (UBYTE)0xFF,
                    (ULONG)BT_CLIENT_TO_SERVER_IPC_START_SCAN) != OS_NO_ERR)
    {
        BT_PROC_DBG_S((dbg_buff, "Posting BT_CLIENT_TO_SERVER_IPC_START_SCAN Event Failed\n"));
        api_status = NOT_OK;
    }
    status = IPCUtil_SerializeUint32(ret_msg, 0);
    status |= IPCUtil_SerializeInt32(ret_msg,api_status);
    if(SERIALIZE_OK == status)
    {
        BT_PROC_DBG_S((dbg_buff,"IPCUtil_SerializeUint32 SERIALIZE_OK\n"));
    }
    return;
}

/*******************************************************************************
 *  Function Name : BTServer_IPC_Stop_Scan
 *  Description   : Handle Bluetooth Stop Scan  request from MW
 *
 *  Parameters    : [in] msg_id     - Message ID
 *                  [in] pl         - Message buffer
 *                  [in] pl_sz      - Message buffer size
 *                  [out] msg       - Sync message reply buffer
 *  Changes       :
 *  Returns       : none
 ******************************************************************************/

void BTServer_IPC_Stop_Scan( uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *ret_msg)
{
    uint32_t msg_len     = 0u;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    int32_t api_status = OK;

    msg_len = IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofInt32();

    IPCUtil_AllocateMessage(ret_msg, msg_len, 0);

    BT_PROC_DBG_S((dbg_buff,"BTServer_IPC_Stop_Scan got invoked msgid= %d \n",msg_id));

    if (OSQEasyPost(
                    NULL,
                    (UBYTE)0,
                    BT_SERVER_EV_QUEUE,
                    (UBYTE)0xFF,
                    (UBYTE)0xFF,
                    (ULONG)BT_CLIENT_TO_SERVER_IPC_STOP_SCAN) != OS_NO_ERR)
    {
        BT_PROC_DBG_S((dbg_buff, "Posting BT_CLIENT_TO_SERVER_IPC_STOP_SCAN Event Failed\n"));
        api_status = NOT_OK;
    }

    status = IPCUtil_SerializeUint32(ret_msg, 0);
    status |= IPCUtil_SerializeInt32(ret_msg,api_status);
    if(SERIALIZE_OK == status)
    {
        BT_PROC_DBG_S((dbg_buff,"IPCUtil_SerializeUint32 SERIALIZE_OK\n"));
    }
    return;
}

/*******************************************************************************
 *  Function Name : BTServer_IPC_Pair_Device
 *  Description   : Handle Bluetooth Pairing  request from MW
 *
 *  Parameters    : [in] msg_id     - Message ID
 *                  [in] pl         - Message buffer
 *                  [in] pl_sz      - Message buffer size
 *                  [out] msg       - Sync message reply buffer
 *  Changes       :
 *  Returns       : none
 ******************************************************************************/

void BTServer_IPC_Pair_Device( uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *ret_msg)
{
    uint32_t msg_len     = 0u;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    int32_t api_status = OK;
    CLIENT_TO_SERVER_IPC_PAIR_DEVICE_PLD pair_pld = {0};

    msg_len = IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofInt32();

    IPCUtil_AllocateMessage(ret_msg, msg_len, 0);

    pl = (uint8_t *)IPCUtil_DeSerializeString(pl,pair_pld.device_addr);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl,&(pair_pld.device_type));

    BT_PROC_DBG_S((dbg_buff,"BTServer_IPC_Pair_Device got invoked msgid= %d,device_addr=%s,device_type=%d \n",msg_id,pair_pld.device_addr,pair_pld.device_type));
    if (OSQEasyPost(
                    &pair_pld,
                    (UBYTE)sizeof(CLIENT_TO_SERVER_IPC_PAIR_DEVICE_PLD),
                    BT_SERVER_EV_QUEUE,
                    (UBYTE)0xFF,
                    (UBYTE)0xFF,
                    (ULONG)BT_CLIENT_TO_SERVER_IPC_PAIR_DEVICE) != OS_NO_ERR)
    {
        BT_PROC_DBG_S((dbg_buff, "Posting BT_CLIENT_TO_SERVER_IPC_PAIR_DEVICE Event Failed\n"));
        api_status = NOT_OK;
    }

    status = IPCUtil_SerializeUint32(ret_msg, 0);
    status |= IPCUtil_SerializeInt32(ret_msg,api_status);
    if(SERIALIZE_OK == status)
    {
        BT_PROC_DBG_S((dbg_buff,"IPCUtil_SerializeUint32 SERIALIZE_OK\n"));
    }
    return;
}

/*******************************************************************************
 *  Function Name : BTServer_IPC_Remove_Remote_Device
 *  Description   : Handle Bluetooth Remove Device  request from MW
 *
 *  Parameters    : [in] msg_id     - Message ID
 *                  [in] pl         - Message buffer
 *                  [in] pl_sz      - Message buffer size
 *                  [out] msg       - Sync message reply buffer
 *  Changes       :
 *  Returns       : none
 ******************************************************************************/

void BTServer_IPC_Remove_Remote_Device( uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *ret_msg)
{
    uint32_t msg_len     = 0u;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    int32_t api_status = OK;
    CLIENT_TO_SERVER_IPC_REMOVE_REMOTE_DEVICE_PLD dev_remove_pld = {0};

    msg_len = IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofInt32();

    IPCUtil_AllocateMessage(ret_msg, msg_len, 0);

    pl = (uint8_t *)IPCUtil_DeSerializeString(pl,dev_remove_pld.device_addr);

    if (OSQEasyPost(
                    &dev_remove_pld,
                    (UBYTE)sizeof(CLIENT_TO_SERVER_IPC_REMOVE_REMOTE_DEVICE_PLD),
                    BT_SERVER_EV_QUEUE,
                    (UBYTE)0xFF,
                    (UBYTE)0xFF,
                    (ULONG)BT_CLIENT_TO_SERVER_IPC_REMOVE_REMOTE_DEVICE) != OS_NO_ERR)
    {
        BT_PROC_DBG_S((dbg_buff, "Posting BT_CLIENT_TO_SERVER_IPC_REMOVE_REMOTE_DEVICE Event Failed\n"));
        api_status = NOT_OK;
    }

    status = IPCUtil_SerializeUint32(ret_msg, 0);
    status |= IPCUtil_SerializeInt32(ret_msg,api_status);
    if(SERIALIZE_OK == status)
    {
        BT_PROC_DBG_S((dbg_buff,"IPCUtil_SerializeUint32 SERIALIZE_OK\n"));
    }
    return;
}

/*******************************************************************************
 *  Function Name : BTServer_IPC_Connect_Remote_Device
 *  Description   : Handle Bluetooth Device Connect  request from MW
 *
 *  Parameters    : [in] msg_id     - Message ID
 *                  [in] pl         - Message buffer
 *                  [in] pl_sz      - Message buffer size
 *                  [out] msg       - Sync message reply buffer
 *  Changes       :
 *  Returns       : none
 ******************************************************************************/

void BTServer_IPC_Connect_Remote_Device( uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *ret_msg)
{
    uint32_t msg_len     = 0u;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    int32_t api_status = OK;
    CLIENT_TO_SERVER_IPC_CONNECTION_REMOTE_DEVICE_PLD connect_pld = {0};

    msg_len = IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofInt32();

    IPCUtil_AllocateMessage(ret_msg, msg_len, 0);

    pl = (uint8_t *)IPCUtil_DeSerializeString(pl,connect_pld.device_addr);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl,&connect_pld.dev_profile);

    if (OSQEasyPost(
                    &connect_pld,
                    (UBYTE)sizeof(CLIENT_TO_SERVER_IPC_CONNECTION_REMOTE_DEVICE_PLD),
                    BT_SERVER_EV_QUEUE,
                    (UBYTE)0xFF,
                    (UBYTE)0xFF,
                    (ULONG)BT_CLIENT_TO_SERVER_IPC_CONNECT_REMOTE_DEVICE) != OS_NO_ERR)
    {
        BT_PROC_DBG_S((dbg_buff, "Posting BT_CLIENT_TO_SERVER_IPC_CONNECT_REMOTE_DEVICE Event Failed\n"));
        api_status = NOT_OK;
    }

    status = IPCUtil_SerializeUint32(ret_msg, 0);
    status |= IPCUtil_SerializeInt32(ret_msg,api_status);
    if(SERIALIZE_OK == status)
    {
        BT_PROC_DBG_S((dbg_buff,"IPCUtil_SerializeUint32 SERIALIZE_OK\n"));
    }
    return;
}

/*******************************************************************************
 *  Function Name : BTServer_IPC_Disconnect_Remote_Device
 *  Description   : Handle Bluetooth Device Disconnect  request from MW
 *
 *  Parameters    : [in] msg_id     - Message ID
 *                  [in] pl         - Message buffer
 *                  [in] pl_sz      - Message buffer size
 *                  [out] msg       - Sync message reply buffer
 *  Changes       :
 *  Returns       : none
 ******************************************************************************/

void BTServer_IPC_Disconnect_Remote_Device( uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *ret_msg)
{
    uint32_t msg_len     = 0u;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    int32_t api_status = OK;
    CLIENT_TO_SERVER_IPC_CONNECTION_REMOTE_DEVICE_PLD dis_connect_pld = {0};

    msg_len = IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofInt32();

    IPCUtil_AllocateMessage(ret_msg, msg_len, 0);

    pl = (uint8_t *)IPCUtil_DeSerializeString(pl,dis_connect_pld.device_addr);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl,&(dis_connect_pld.dev_profile));

    if (OSQEasyPost(
                    &dis_connect_pld,
                    (UBYTE)sizeof(CLIENT_TO_SERVER_IPC_CONNECTION_REMOTE_DEVICE_PLD),
                    BT_SERVER_EV_QUEUE,
                    (UBYTE)0xFF,
                    (UBYTE)0xFF,
                    (ULONG)BT_CLIENT_TO_SERVER_IPC_DISCONNECT_REMOTE_DEVICE) != OS_NO_ERR)
    {
        BT_PROC_DBG_S((dbg_buff, "Posting BT_CLIENT_TO_SERVER_IPC_DISCONNECT_REMOTE_DEVICE Event Failed\n"));
        api_status = NOT_OK;
    }

    status = IPCUtil_SerializeUint32(ret_msg, 0);
    status |= IPCUtil_SerializeInt32(ret_msg,api_status);
    if(SERIALIZE_OK == status)
    {
        BT_PROC_DBG_S((dbg_buff,"IPCUtil_SerializeUint32 SERIALIZE_OK\n"));
    }
    return;
}

/*******************************************************************************
 *  Function Name : BTServer_IPC_Get_Battery_Percentage
 *  Description   : Handle Bluetooth Device battery percentage  request from MW
 *
 *  Parameters    : [in] msg_id     - Message ID
 *                  [in] pl         - Message buffer
 *                  [in] pl_sz      - Message buffer size
 *                  [out] msg       - Sync message reply buffer
 *  Changes       :
 *  Returns       : none
 ******************************************************************************/

void BTServer_IPC_Get_Battery_Percentage( uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *ret_msg)
{
    uint32_t msg_len = 0;
    SYSTEM_STATUS sys_status = SERIALIZE_FAILURE;
    int32_t api_status = OK;
    char addr[BT_DEVICE_ADDRESS_LENGTH] = {0};
    uint8_t btry_percnt = 0;

    msg_len = IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofInt32();
    msg_len += IPCUtil_SizeofUint8();
    IPCUtil_AllocateMessage(ret_msg, msg_len, 0);

    pl = (uint8_t *)IPCUtil_DeSerializeString(pl,addr);
    api_status = xmtk_bluetooth_GetBatteryLevel(addr,&btry_percnt);
    sys_status = IPCUtil_SerializeUint32(ret_msg, 0);
    sys_status |= IPCUtil_SerializeInt32(ret_msg,api_status);
    sys_status |= IPCUtil_SerializeUint8(ret_msg,btry_percnt);
    if(SERIALIZE_OK == sys_status)
    {
        BT_PROC_DBG_S((dbg_buff,"IPCUtil_SerializeUint32 SERIALIZE_OK\n"));
    }
    return;
}

