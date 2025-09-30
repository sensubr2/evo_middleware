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
* Task/Module Name         : BT HELPER
* File Name                : xomni_sdk_srv.c
* Author                   : Prabhu Sammandam
* Description              : RCU OTA server interface functions implementation for OMNI sdk
***********************************************************************/

#include <stdio.h>
#include <stdint.h>
#include "type.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "system_common.h"
#include "systemitc_api.h"
#include "systemutil_thread.h"
#include "ipcutil_msg.h"
#include "ipc_server.h"
#include "xbtipc.h"
#include "omni_sdk/omni_common.h"
#include "xbt.h"
#include "../bt_rcu_server_if.h"
#include "btipc_server.h"

#define XOMNI_MTK_PROFILE_A2DP 1
#define XOMNI_MTK_PROFILE_HID 2
#define XOMNI_MTK_PROFILE_GATT 3



#ifdef XBT_DEBUG
#define XOMNI_SDK_SERVER_DBG(params) printf("<%s:%d:%s>",__FILE__,__LINE__,__FUNCTION__); printf params; printf("\n ");fflush(stdout);
#else
#define XOMNI_SDK_SERVER_DBG(params)
#endif

#ifdef MTK_MULTI_CLIENT_GATT_SUPPORT
extern int32_t xmtk_bluetooth_register_secondary_gatt_client(void);
#endif
extern SYSTEM_STATUS APISendBTServerMsgToClient(IPCUtil_Message *msg, IPC_MSG_TYPE msg_type);
static void _xomni_server_rcu_ota_receive_client_request(uint32_t msg_id,uint8_t *pl,uint32_t pl_sz,IPCUtil_Message *ret_msg);
void _xomni_server_rcu_ota_progress(unsigned short *sw_id, unsigned short *current_block_no, unsigned short *total_block_no, int status);
void _xomni_server_rcu_ota_init(uint8_t *pl,uint32_t pl_sz,IPCUtil_Message *ret_msg);
int32_t _xomni_server_rcu_ota_get_device_version(uint8_t *pl,uint32_t pl_sz,IPCUtil_Message *ret_msg);
void _xomni_server_rcu_ota_stop(uint8_t *pl,uint32_t pl_sz,IPCUtil_Message *ret_msg);

void xomni_rcu_ota_gatt_register(char *addr);
void xomni_rcu_ota_start(BT_OMNI_EVENT_START_OTA_PLD *ota_strt_pld);
void xomni_rcu_ota_stop();

bt_server_rcu_ota_ops_t gsst_rcu_ota_ops =
{
    .ota_rcv_client_req         = _xomni_server_rcu_ota_receive_client_request
};

uint8_t gsau8_mac_addr[XBT_DEVICE_ADDRESS_LENGTH] = {0};
unsigned short gu16_rcuversion = 0;
unsigned short gu16_rcuswid = 0;

int32_t bt_server_rcu_ota_init(bt_server_rcu_ota_ops_t **ppst_rcu_ota_ops)
{
    if(!ppst_rcu_ota_ops)
    {
        return -1;
    }
    *ppst_rcu_ota_ops = &gsst_rcu_ota_ops;
    return 0;
}

static void _xomni_server_rcu_ota_receive_client_request(uint32_t msg_id,uint8_t *pl,uint32_t pl_sz,IPCUtil_Message *ret_msg)
{
    switch(msg_id)
    {
        case BT_CLIENT_TO_SERVER_IPC_RCU_REGISTER_DEVICE:
            _xomni_server_rcu_ota_register_device(pl,pl_sz,ret_msg);
            break;
        case BT_CLIENT_TO_SERVER_IPC_RCU_INIT_SERVICE:
            _xomni_server_rcu_ota_init(pl,pl_sz,ret_msg);
            break;
        case BT_CLIENT_TO_SERVER_IPC_RCU_GET_CURRENT_VERSION:
            _xomni_server_rcu_ota_get_device_version(pl,pl_sz,ret_msg);
            break;
        case BT_CLIENT_TO_SERVER_IPC_RCU_OTA_STOP:
            _xomni_server_rcu_ota_stop(pl,pl_sz,ret_msg);
            break;
        default:
            break;
    }
}

void _xomni_server_rcu_ota_init(uint8_t *pl,uint32_t pl_sz,IPCUtil_Message *ret_msg)
{
    int ret_result = 0;
    SYSTEM_STATUS sys_status = SERIALIZE_FAILURE;
    char          device_addr[BT_DEVICE_ADDRESS_LENGTH];
    char          ota_file_name[XBT_RCU_SOFTWARE_FILE_NAME_LENGTH];
    BT_OMNI_EVENT_START_OTA_PLD  pld = {0};

    XOMNI_SDK_SERVER_DBG(("ENTER"));

    pl = (uint8_t *)IPCUtil_DeSerializeString(pl, (uint8_t*)&device_addr[0]);
    pl = (uint8_t *)IPCUtil_DeSerializeString(pl, (uint8_t*)&ota_file_name[0]);

    IPCUtil_AllocateMessage(ret_msg, IPCUtil_SizeofUint32() * 2, 0);

    XOMNI_SDK_SERVER_DBG(("_xomni_server_rcu_ota_init::addr[%s]",device_addr));
    XOMNI_SDK_SERVER_DBG(("_xomni_server_rcu_ota_init::ota_file_name[%s]",ota_file_name));
    strcpy_s(pld.addr,BT_DEVICE_ADDRESS_LENGTH,device_addr);
    strcpy_s(pld.ota_file,XBT_RCU_SOFTWARE_FILE_NAME_LENGTH,ota_file_name);
    ret_result = BTServer_Post_Msg_To_Task(BT_CLIENT_TO_SERVER_IPC_RCU_INIT_SERVICE,&pld);

    XOMNI_SDK_SERVER_DBG(("Returned = %d",ret_result));
    sys_status =  IPCUtil_SerializeInt32(ret_msg, 0);
    sys_status |=  IPCUtil_SerializeInt32(ret_msg, ret_result);

    if(sys_status == SERIALIZE_OK)
    {
        XOMNI_SDK_SERVER_DBG(("IPCUtil_SerializeUint32 SERIALIZE_OK\n"));
    }
    strcpy_s(&gsau8_mac_addr[0], XBT_DEVICE_ADDRESS_LENGTH, device_addr);
    return;
}

int32_t _xomni_server_rcu_ota_get_device_version(uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *ret_msg )
{
    int            ret_result = -1;
    unsigned short u16_version = 0;
    unsigned short u16_swid = 0;
    SYSTEM_STATUS sys_status     = SERIALIZE_FAILURE;
    uint32_t      u32_sw_version = 0;
    uint32_t      u32_sw_id      = 0;
    char          device_addr[BT_DEVICE_ADDRESS_LENGTH];

    XOMNI_SDK_SERVER_DBG(("ENTER"));

    IPCUtil_AllocateMessage(ret_msg, IPCUtil_SizeofUint32() * 4, 0);

    pl = (uint8_t *)IPCUtil_DeSerializeString(pl, (uint8_t*)&device_addr[0]);

    ret_result = 0;
    u32_sw_version = gu16_rcuversion;
    u32_sw_id = gu16_rcuswid;
    XOMNI_SDK_SERVER_DBG(("OMNI_OTA_GetRCUVersion Success RCU SWVer={0x%x} SWId={0x%x}",u32_sw_version,u32_sw_id));
    sys_status =  IPCUtil_SerializeInt32(ret_msg, 0);
    sys_status |=  IPCUtil_SerializeInt32(ret_msg, ret_result);
    sys_status |=  IPCUtil_SerializeUint32(ret_msg, u32_sw_version );
    sys_status |=  IPCUtil_SerializeUint32(ret_msg, u32_sw_id);

    if(sys_status == SERIALIZE_OK)
    {
        XOMNI_SDK_SERVER_DBG(("IPCUtil_SerializeUint32 SERIALIZE_OK"));
    }
    return;
}

void _xomni_server_rcu_ota_stop(uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *ret_msg)
{
    int ret_result = -1;
    SYSTEM_STATUS sys_status = SERIALIZE_FAILURE;
    uint8_t       device_addr[BT_DEVICE_ADDRESS_LENGTH];

    XOMNI_SDK_SERVER_DBG(("ENTER"));

    IPCUtil_AllocateMessage(ret_msg, IPCUtil_SizeofUint32() * 2, 0);
    pl = (uint8_t *)IPCUtil_DeSerializeString(pl, &device_addr[0]);

    ret_result = BTServer_Post_Msg_To_Task(BT_CLIENT_TO_SERVER_IPC_RCU_OTA_STOP,NULL);
    sys_status =  IPCUtil_SerializeInt32(ret_msg, 0);
    sys_status |=  IPCUtil_SerializeInt32(ret_msg, ret_result);
    if(sys_status == SERIALIZE_OK)
    {
        XOMNI_SDK_SERVER_DBG(("IPCUtil_SerializeUint32 SERIALIZE_OK\n"));
    }
    return;
}

void _xomni_server_rcu_ota_register_device(uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *ret_msg)
{
    int ret_result = 0;
    SYSTEM_STATUS sys_status = SERIALIZE_FAILURE;
    uint8_t       device_addr[BT_DEVICE_ADDRESS_LENGTH];
    BT_OMNI_EVENT_REGISTER_GATT_PLD pld={0};

    XOMNI_SDK_SERVER_DBG(("ENTER"));

    IPCUtil_AllocateMessage(ret_msg, IPCUtil_SizeofUint32() * 2, 0);
    pl = (uint8_t *)IPCUtil_DeSerializeString(pl, &device_addr[0]);

    XOMNI_SDK_SERVER_DBG(("_xomni_server_rcu_ota_register_device::addr[%s]",device_addr));
    strcpy_s(pld.addr,BT_DEVICE_ADDRESS_LENGTH,device_addr);
    ret_result = BTServer_Post_Msg_To_Task(BT_CLIENT_TO_SERVER_IPC_RCU_REGISTER_DEVICE,&pld);

    XOMNI_SDK_SERVER_DBG(("Returned = %d",ret_result));

    sys_status =  IPCUtil_SerializeInt32(ret_msg, 0);
    sys_status |=  IPCUtil_SerializeInt32(ret_msg, ret_result);
    if(sys_status == SERIALIZE_OK)
    {
        XOMNI_SDK_SERVER_DBG(("IPCUtil_SerializeUint32 SERIALIZE_OK"));
    }
    return;
}

void xomni_rcu_ota_gatt_register(char *addr)
{
    int ret_result = -1;
    int gatt_profile = XOMNI_MTK_PROFILE_GATT;
    IPCUtil_Message    async_msg        = { 0 };
    SYSTEM_STATUS      async_stat       = SERIALIZE_FAILURE;
    SYSTEM_STATUS      async_ret        = IPC_SERVER_STATUS_ERROR;
    unsigned short u16_version = 0;
    unsigned short u16_swid = 0;
    uint32_t      u32_sw_version = 0;
    uint32_t      u32_sw_id      = 0;

    XOMNI_SDK_SERVER_DBG(("ENTER"));

    do
    {
        if(addr == NULL)
        {
            break;
        }
        XOMNI_SDK_SERVER_DBG(("xomni_rcu_ota_gatt_register::addr[%s]",addr));
        if(RESULT_CODE_SUCCESS != OMNI_OTA_GATT_Connect(&gatt_profile,addr))
        {
            XOMNI_SDK_SERVER_DBG(("OMNI_OTA_GATT_Connect Failed"));
            break;
        }
        XOMNI_SDK_SERVER_DBG(("OMNI_OTA_GATT_Connect Success"));
        if(RESULT_CODE_SUCCESS != OMNI_OTA_ImageBlk_Notification())
        {
            XOMNI_SDK_SERVER_DBG(("OMNI_OTA_ImageBlk_Notification Failed"));
            break;
        }
        XOMNI_SDK_SERVER_DBG(("OMNI_OTA_ImageBlk_Notification Success"));
        if(RESULT_CODE_SUCCESS != OMNI_OTAHandle_SetNotification())
        {
            XOMNI_SDK_SERVER_DBG(("OMNI_OTAHandle_SetNotification Failed"));
            break;
        }
        XOMNI_SDK_SERVER_DBG(("OMNI_OTAHandle_SetNotification Success"));
        if(RESULT_CODE_SUCCESS == OMNI_OTA_GetRCUVersion(&u16_version, &u16_swid))
        {
            ret_result = 0;
            gu16_rcuversion = u16_version;
            gu16_rcuswid = u16_swid;
            XOMNI_SDK_SERVER_DBG(("OMNI_OTA_GetRCUVersion Success RCU SWVer={0x%x} SWId={0x%x}",gu16_rcuversion,gu16_rcuswid));
            IPCUtil_AllocateMessage(&async_msg, XBT_DEVICE_ADDRESS_LENGTH , 0);
            async_stat = IPCUtil_SerializeString(&async_msg, addr);

            if(async_stat == SERIALIZE_OK)
            {
                *(async_msg.msg_id) = BT_SERVER_TO_CLIENT_RCU_OTA_VRSION_INFO_AVAILABLE;
                async_ret = APISendBTServerMsgToClient(&async_msg, IPC_MSG_TYPE_ASYNC);
                if(async_ret != IPC_SERVER_STATUS_ERROR)
                {
                    XOMNI_SDK_SERVER_DBG(("msgid= %d sent\n", *(async_msg.msg_id)));
                }
                else
                {
                    XOMNI_SDK_SERVER_DBG(("APISendBTServerMsgToClient: Failed\n"));
                }
            }
            IPCUtil_FreeMessage(&async_msg);
        }
    }while(0);

    XOMNI_SDK_SERVER_DBG(("Returned = %d",ret_result));

    return;
}
void xomni_rcu_ota_start(BT_OMNI_EVENT_START_OTA_PLD *ota_strt_pld)
{
    IPCUtil_Message    msg        = { 0 };
    SYSTEM_STATUS      stat       = SERIALIZE_FAILURE;
    SYSTEM_STATUS      ret        = IPC_SERVER_STATUS_ERROR;
    uint32_t           percent    = 0;
    XBT_RCU_OTA_STATUS ota_status = XBT_RCU_OTA_STATUS_NONE;
    char device_addr[BT_DEVICE_ADDRESS_LENGTH];
    char ota_file_name[XBT_RCU_SOFTWARE_FILE_NAME_LENGTH];
    int omni_api_ret = -1;
    unsigned short u16_otaversion = 0;
    unsigned short u16_otaswid = 0;
    if(ota_strt_pld == NULL)
    {
        return;
    }

    strcpy_s(device_addr,BT_DEVICE_ADDRESS_LENGTH,ota_strt_pld->addr);
    strcpy_s(ota_file_name,XBT_RCU_SOFTWARE_FILE_NAME_LENGTH,ota_strt_pld->ota_file);

    XOMNI_SDK_SERVER_DBG(("xomni_rcu_ota_start::addr{%s}:ota{%s}",device_addr,ota_file_name));
    do
    {
        omni_api_ret = OMNI_OTA_INIT(device_addr, ota_file_name);
        XOMNI_SDK_SERVER_DBG(("OMNI_OTA_INIT returned %d",omni_api_ret));
        if(RESULT_CODE_SUCCESS != omni_api_ret)
        {
            break;
        }
        omni_api_ret = OMNI_OTA_LoadImage(ota_file_name);
        XOMNI_SDK_SERVER_DBG(("OMNI_OTA_LoadImage returned %d",omni_api_ret));
        if(RESULT_CODE_SUCCESS != omni_api_ret)
        {
            break;
        }
        omni_api_ret = OMNI_OTA_GetImageVersionAndID(ota_file_name,&u16_otaversion,&u16_otaswid);
        XOMNI_SDK_SERVER_DBG(("OMNI_OTA_GetImageVersionAndID returned %d",omni_api_ret));
        if(RESULT_CODE_SUCCESS != omni_api_ret)
        {
            break;
        }
        XOMNI_SDK_SERVER_DBG(("OTA Ver={0x%x} OTA SW Id={0x%x} RCU Ver={0x%x} RCU SW ID={0x%x}",
            u16_otaversion,u16_otaswid,gu16_rcuversion,gu16_rcuswid));
        if(u16_otaswid == gu16_rcuswid)
        {
            /*Roll Back and Forward both supported for the upgrade */
            if(u16_otaversion != gu16_rcuversion)
            {
                XOMNI_SDK_SERVER_DBG(("Starting OTA Upgrade!!!!!!!"));
                omni_api_ret = OMNI_OTA_Start(_xomni_server_rcu_ota_progress);
                XOMNI_SDK_SERVER_DBG(("OMNI_OTA_Start returned %d",omni_api_ret));
                if(RESULT_CODE_SUCCESS != omni_api_ret)
                {
                    break;
                }
            }
        }
        else
        {
            omni_api_ret = RESULT_CODE_INVALID_IMAGE;
        }
    }while(0);
    if(RESULT_CODE_SUCCESS != omni_api_ret)
    {
        /*Send the Failed notification to EPG, so that Failed Toaster can be displayed*/
        IPCUtil_AllocateMessage(&msg, IPCUtil_SizeofUint32() * 2 + XBT_DEVICE_ADDRESS_LENGTH, 0);

        ota_status = XBT_RCU_OTA_STATUS_FAILED;
        percent = 0;
        stat = IPCUtil_SerializeUint32(&msg, percent);
        stat = IPCUtil_SerializeInt32(&msg, (int32_t)ota_status);
        stat = IPCUtil_SerializeString(&msg, device_addr);
        if(stat == SERIALIZE_OK)
        {
            *(msg.msg_id) = BT_SERVER_TO_CLIENT_RCU_OTA_UPGRADE_STATUS;
            ret = APISendBTServerMsgToClient(&msg, IPC_MSG_TYPE_ASYNC);
            if(ret != IPC_SERVER_STATUS_ERROR)
            {
                XOMNI_SDK_SERVER_DBG(("msgid= %d sent\n", *(msg.msg_id)));
            }
            else
            {
                XOMNI_SDK_SERVER_DBG(("APISendBTServerMsgToClient: Failed\n"));
            }
        }
        IPCUtil_FreeMessage(&msg);
    }
    return;
}
void xomni_rcu_ota_stop()
{
    if(RESULT_CODE_SUCCESS == OMNI_OTA_Stop())
    {
        XOMNI_SDK_SERVER_DBG(("OMNI_OTA_Stop returned SUCCESS!!!"));
    }
    return;
}

static XBT_RCU_OTA_STATUS _xomni_server_rcu_convert_to_xbt_status(RESULT_CODE result_code)
{
    switch(result_code)
    {
    case RESULT_CODE_OMNISCI_OTA_STOP:
        return XBT_RCU_OTA_STATUS_STOPPED;
    case RESULT_CODE_OTA_COMPLETED_SUCCESSFULLY:
        XOMNI_SDK_SERVER_DBG(("_xomni_server_rcu_ota_progress::XBT_RCU_OTA_STATUS_COMPLETED\n"));
        return XBT_RCU_OTA_STATUS_COMPLETED;
    case RESULT_CODE_RCU_ABORTED_OTA:
        return XBT_RCU_OTA_STATUS_ABORTED;
    case RESULT_CODE_CRC_ERROR:
    case RESULT_CODE_MEMORY_NOT_SUFFICIENT:
    case RESULT_CODE_INVALID_IMAGE:
    case RESULT_CODE_NO_IMAGE_LOADED:
    case RESULT_CODE_IMAGE_SIZE_LIMIT_EXCEEDED:
        return XBT_RCU_OTA_STATUS_FAILED;
    case RESULT_CODE_RCU_NOT_CONNECTED:
        return XBT_RCU_OTA_STATUS_NOT_CONNECTED;
    case RESULT_CODE_RCU_BATTERY_LOW:
        return XBT_RCU_OTA_STATUS_BATTERY_LOW;
    default:
        break;
    }
    return XBT_RCU_OTA_STATUS_NONE;
}

void _xomni_server_rcu_ota_progress(unsigned short *sw_id, unsigned short *current_block_no, unsigned short *total_block_no, int status)
{
    IPCUtil_Message    msg        = { 0 };
    SYSTEM_STATUS      stat       = SERIALIZE_FAILURE;
    SYSTEM_STATUS      ret        = IPC_SERVER_STATUS_ERROR;
    uint32_t           percent    = 0;
    XBT_RCU_OTA_STATUS ota_status = XBT_RCU_OTA_STATUS_NONE;

    IPCUtil_AllocateMessage(&msg, IPCUtil_SizeofUint32() * 2 + XBT_DEVICE_ADDRESS_LENGTH, 0);

    ota_status = _xomni_server_rcu_convert_to_xbt_status((RESULT_CODE) status);

    if(ota_status == XBT_RCU_OTA_STATUS_NONE)
    {
        if ((*total_block_no > 0) && (*current_block_no > 0))
        {
            percent = (uint32_t) (((float)*current_block_no / (float)*total_block_no) * 100.00);
            if(*current_block_no == 1)
            {
                // since OMNI sdk not supported the STARTED return status, we need to somewhat identify that the OTA started.
                // Got the confirmation from OMNI that when the current_block_no is 1 then it implies the OTA started just now.
                ota_status = XBT_RCU_OTA_STATUS_STARTED;
                XOMNI_SDK_SERVER_DBG(("_xomni_server_rcu_ota_progress::XBT_RCU_OTA_STATUS_STARTED::percent=%d\n",percent));
            }
            else
            {
                ota_status = XBT_RCU_OTA_STATUS_IN_PROGRESS;
                XOMNI_SDK_SERVER_DBG(("_xomni_server_rcu_ota_progress::XBT_RCU_OTA_STATUS_IN_PROGRESS::percent-%d\n",percent));
            }
        }
    }

    XOMNI_SDK_SERVER_DBG(("sw_id = %d, curr_block_no = %d, total_block_no = %d, status = %d, percent = %d\n", *sw_id, *current_block_no, *total_block_no, status, percent));

    stat = IPCUtil_SerializeUint32(&msg, percent);
    stat = IPCUtil_SerializeInt32(&msg, (int32_t)ota_status);
    stat = IPCUtil_SerializeString(&msg, &gsau8_mac_addr[0]);

    if(stat == SERIALIZE_OK)
    {
        *(msg.msg_id) = BT_SERVER_TO_CLIENT_RCU_OTA_UPGRADE_STATUS;
        ret = APISendBTServerMsgToClient(&msg, IPC_MSG_TYPE_ASYNC);
        if(ret != IPC_SERVER_STATUS_ERROR)
        {
            XOMNI_SDK_SERVER_DBG(("msgid= %d sent\n", *(msg.msg_id)));
        }
        else
        {
            XOMNI_SDK_SERVER_DBG(("APISendBTServerMsgToClient: Failed\n"));
        }
    }
    IPCUtil_FreeMessage(&msg);
}

#ifdef MTK_MULTI_CLIENT_GATT_SUPPORT
int32_t xmtk_bluetooth_register_secondary_gatt_client(void)
{
    int32_t ret = -1;
    XOMNI_SDK_SERVER_DBG(("xmtk_bluetooth_register_secondary_gatt_client Invoked"));
    if(RESULT_CODE_SUCCESS == OMNI_OTA_Register_Client())
    {
        XOMNI_SDK_SERVER_DBG(("OMNI_OTA_Register_Client SUCCESS"));
        ret = 0;
    }
    XOMNI_SDK_SERVER_DBG(("OMNI_OTA_Register_Client returned =%d\n",ret));
    return ret;
}
#endif

