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
    * File Name                : xmtksdkmap.c
    * Author                   : Suman Pal
    * Description              : Interfaces between MTK SDK and BT Process.
    ***********************************************************************/

#include <stdint.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <linux/input.h>
#include <sys/ioctl.h>
#include <semaphore.h> 

#include "xbt.h"
#include "xbtstack.h"
#include "xbtdebug.h"
#include "xmtkmanager.h"
#include "xbthandler.h"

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

#include "apiipc.h"
#include "process.h"
#include "xbtipc.h"
#include "btipc_server.h"
#include "xmtksdk_srv.h"
#include "mtk_audio.h"
#include "mtk_bt_service_gap_wrapper.h"
#include "mtk_bt_service_a2dp_wrapper.h"
#include "mtk_bt_service_hidh_wrapper.h"
#include "mtk_bt_service_gattc_wrapper.h"
#include "rw_init_mtk_bt_service.h"
#ifdef MTK_MULTI_CLIENT_GATT_SUPPORT
#include "mtk_bt_service_multi_gattc_wrapper.h"
#endif



/*-------------------------------------------------------------------------------------------------*/
/*  Local Defines                                                                                  */
/*-------------------------------------------------------------------------------------------------*/
#ifdef XBT_DEBUG
#define XMTK_SRV_DBG(params) printf("<%s %d>",__FILE__, __LINE__); printf params; printf("\n ");fflush(stdout);
#else
#define XMTK_SRV_DBG(params)
#endif

#define XMTK_BATTERY_DESCR_UUID_WRITE_TYPE 2
#define XMTK_BATTERY_DESCR_UUID_WRITE_AUTH_REQ 0
#define XMTK_BATTERY_DESCR_UUID_WRITE_VAL_LEN 2
typedef struct _xmtk_srv_deviceInfo
{
    int gattClientIf;
    int btryHandle;
    int btryDescrHandle;
    int btryPrcnt;
    BT_GATTC_EVENT_T gattState;
    BT_GATTC_CONNECT_RST_T gattConnectionInfo;
}xmtk_srv_deviceInfo;

static xmtk_srv_deviceInfo g_mtkdeviceList;
static bool _bInited =  FALSE;
static unsigned int g_GapstateOn = FALSE;

void mtk_driver_init(bool bEnable);

/* general callbacks
*/
static void xmtk_bt_gap_event_cb(tBTMW_GAP_STATE *bt_event, void* pv_tag)
{
    tBTMW_GAP_STATE bt_event_pld = {0};
    IPCUtil_Message msg = {0};
    uint32_t msg_len = 0;
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    SYSTEM_STATUS ret=IPC_SERVER_STATUS_ERROR;

    XMTK_SRV_DBG(("Gap callback event: {%d} \n",bt_event->state));
    if(bt_event == NULL)
    {
        return;
    }
    if((bt_event->state == GAP_STATE_ACL_CONNECTED)||
        (bt_event->state == GAP_STATE_ACL_DISCONNECTED)||
        (bt_event->state == GAP_STATE_BONDING)||
        (bt_event->state == GAP_STATE_ON)||
        (bt_event->state == GAP_STATE_OFF))
    {
        if( bt_event->state == GAP_STATE_ON)
        {
            XMTK_SRV_DBG(("Gap callback event: {GAP_STATE_ON}\n"));
            g_GapstateOn = TRUE;
        }
        if(bt_event->state == GAP_STATE_OFF)
        {
            XMTK_SRV_DBG(("Gap callback event: {GAP_STATE_OFF}\n"));
            g_GapstateOn = FALSE;
        }
        return;
    }
    
    msg_len += (uint32_t)sizeof(bt_event_pld);
    IPCUtil_AllocateMessage(&msg, msg_len, 0);

    bt_event_pld.state = bt_event->state;
    bt_event_pld.reason = bt_event->reason;
    strcpy_s(bt_event_pld.bd_addr,MAX_BDADDR_LEN,bt_event->bd_addr);

    stat = IPCUtil_SerializeData(&msg,(uint8_t *)&bt_event_pld,(uint16_t)sizeof(bt_event_pld));
    if (SERIALIZE_OK == stat)
    {
        switch(bt_event->state)
        {
            case GAP_STATE_BONDED:
                *(msg.msg_id) = BT_SERVER_TO_CLIENT_DEVICE_PAIRED;
                break;
            case GAP_STATE_NO_BOND:
                *(msg.msg_id) = BT_SERVER_TO_CLIENT_DEVICE_UNPAIRED;
                break;
            case GAP_STATE_DISCOVERY_STARTED:
                *(msg.msg_id) = BT_SERVER_TO_CLIENT_DISCOVERY_STARTED;
                break;
            case GAP_STATE_DISCOVERY_STOPED:
                *(msg.msg_id) = BT_SERVER_TO_CLIENT_DISCOVERY_STOPPED;
                break;
            case GAP_STATE_UNPAIR_SUCCESS:
                *(msg.msg_id) = BT_SERVER_TO_CLIENT_DEVICE_DISAPPEARED;
                break;
            default:
                break;
        }
        ret = APISendBTServerMsgToClient(&msg,IPC_MSG_TYPE_ASYNC);
        XMTK_SRV_DBG(("xmtk_bt_gap_event_cb  msgid= %d sent to APISendBTServerMsgToClient\n",*(msg.msg_id)));
        if(ret != IPC_SERVER_STATUS_ERROR)
        {
            XMTK_SRV_DBG(("xmtk_bt_gap_event_cb: APISendBTServerMsgToClient: Success\n"));
        }
        else
        {
            XMTK_SRV_DBG(("xmtk_bt_gap_event_cb: APISendBTServerMsgToClient: Failed\n"));
        }
        if( bt_event->state == GAP_STATE_BONDED)
        {
            /*NOW initiaate AUTO CONNECT for HID Profile and Gatt Profile...*/
            if(a_mtkapi_hidh_connect((char *)bt_event->bd_addr)!=BT_SUCCESS)
            {
                XMTK_SRV_DBG(("hidh connect fail \n"));
            }
            XMTK_SRV_DBG(("gattc_open is called with GattInterface=%d",g_mtkdeviceList.gattClientIf));
#ifdef MTK_MULTI_CLIENT_GATT_SUPPORT
            if(a_mtkapi_bt_multi_gattc_open(g_mtkdeviceList.gattClientIf,(char *)bt_event->bd_addr,1,0) != BT_SUCCESS)
#else
            if(a_mtkapi_bt_gattc_open(g_mtkdeviceList.gattClientIf,(char *)bt_event->bd_addr,1,0) != BT_SUCCESS)
#endif
            {
                XMTK_SRV_DBG(("bt_gattc_open fail \n"));
            }
        }
    }   
    IPCUtil_FreeMessage(&msg);
}

static void xmtk_bt_gap_get_pairing_key_cb(pairing_key_value_t *bt_pairing_key, UINT8 *fg_accept, void* pv_tag)
{
    if(bt_pairing_key==NULL)
    {
        XMTK_SRV_DBG(("ERR!! bt_pairing_key is null pointer \n"));
        return;
    }
    if(bt_pairing_key->key_type == PIN_CODE)
    {
        XMTK_SRV_DBG(("PIN CODE\n"));
        XMTK_SRV_DBG(("pin code:%s\n", bt_pairing_key->pin_code));
    }
    else if(bt_pairing_key->key_type == PASSKEY)
    {
        XMTK_SRV_DBG(("PASS KEY\n"));
        XMTK_SRV_DBG(("pass key:%d\n", bt_pairing_key->key_value));
    }
}

static void xmtk_bt_gap_dev_info_cb(tBTMW_GAP_DEVICE_INFO* pt_result, void* pv_tag)
{
    tBTMW_GAP_DEVICE_INFO bt_event_pld = {0};
    tBTMW_GAP_STATE bt_event_gap_state_pld = {0};
    IPCUtil_Message msg = {0};
    uint32_t msg_len = 0;
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    SYSTEM_STATUS ret=IPC_SERVER_STATUS_ERROR;

    if(pt_result == NULL)
    {
        return;
    }
    XMTK_SRV_DBG(("xmtk_bt_gap_dev_info_cb callback event: %d\n",pt_result->device_kind));
    XMTK_SRV_DBG(("xmtk_bt_gap_dev_info_cb:scan mac addr=%s :\n",pt_result->device.bdAddr));
    XMTK_SRV_DBG(("xmtk_bt_gap_dev_info_cb:dev.name: %s :\n",pt_result->device.name));
    XMTK_SRV_DBG(("xmtk_bt_gap_dev_info_cb:dev.type = 0x%x \n",pt_result->device.devicetype));
    XMTK_SRV_DBG(("xmtk_bt_gap_dev_info_cb:dev.cod = 0x%x \n",pt_result->device.cod));
    
    if(pt_result->device_kind ==  BT_DEVICE_LOCAL)
    {
        return;
    }
    if(pt_result->device_kind == BT_DEVICE_SCAN)
    {
        msg_len += (uint32_t)sizeof(bt_event_pld);
        IPCUtil_AllocateMessage(&msg, msg_len, 0);

        strcpy_s(bt_event_pld.device.bdAddr,MAX_BDADDR_LEN,pt_result->device.bdAddr);
        strcpy_s(bt_event_pld.device.name,MAX_NAME_LEN,pt_result->device.name);
        bt_event_pld.device.cod = pt_result->device.cod;
        bt_event_pld.device.rssi = pt_result->device.rssi;
        bt_event_pld.device.devicetype = pt_result->device.devicetype;
        bt_event_pld.device.service = pt_result->device.service;
        bt_event_pld.device.scan_mode = pt_result->device.scan_mode;

        bt_event_pld.device_kind = pt_result->device_kind;
        bt_event_pld.prop_mask = pt_result->prop_mask;
        stat = IPCUtil_SerializeData(&msg,(uint8_t *)&bt_event_pld,(uint16_t)sizeof(bt_event_pld));
        *(msg.msg_id) = BT_SERVER_TO_CLIENT_DEVICE_APPEARED;
    }
    if(pt_result->device_kind == BT_DEVICE_BONDED)
    {
        if(!g_GapstateOn)
        {
            /*Need to handle this usecase for reboot scenario*/
            /*first send device appeared and then paired*/
            XMTK_SRV_DBG(("xmtk_bt_gap_dev_info_cb callback when g_GapstateOn is Flase: %d\n",pt_result->device_kind));
            msg_len += (uint32_t)sizeof(bt_event_pld);
            IPCUtil_AllocateMessage(&msg, msg_len, 0);

            strcpy_s(bt_event_pld.device.bdAddr,MAX_BDADDR_LEN,pt_result->device.bdAddr);
            strcpy_s(bt_event_pld.device.name,MAX_BDADDR_LEN,pt_result->device.name);
            bt_event_pld.device.cod = pt_result->device.cod;
            bt_event_pld.device.rssi = pt_result->device.rssi;
            bt_event_pld.device.devicetype = pt_result->device.devicetype;
            bt_event_pld.device.service = pt_result->device.service;
            bt_event_pld.device.scan_mode = pt_result->device.scan_mode;

            bt_event_pld.device_kind = pt_result->device_kind;
            bt_event_pld.prop_mask = pt_result->prop_mask;
            stat = IPCUtil_SerializeData(&msg,(uint8_t *)&bt_event_pld,(uint16_t)sizeof(bt_event_pld));
            *(msg.msg_id) = BT_SERVER_TO_CLIENT_DEVICE_APPEARED;
            if (SERIALIZE_OK == stat)
            {
                ret = APISendBTServerMsgToClient(&msg,IPC_MSG_TYPE_ASYNC);
                if(ret != IPC_SERVER_STATUS_ERROR)
                {
                    XMTK_SRV_DBG(("xmtk_bt_gap_event_cb  msgid= %d\n",*(msg.msg_id)));
                }
                else
                {
                    XMTK_SRV_DBG(("xmtk_bt_gap_dev_info_cb: APISendBTServerMsgToClient: Failed\n"));
                }
            }
            IPCUtil_FreeMessage(&msg);
            /*Now send Paired event*/
            msg_len = (uint32_t)sizeof(bt_event_gap_state_pld);
            IPCUtil_AllocateMessage(&msg, msg_len, 0);
            bt_event_gap_state_pld.state = GAP_STATE_BONDED;
            bt_event_gap_state_pld.reason = 1;
            strcpy_s(bt_event_gap_state_pld.bd_addr,MAX_BDADDR_LEN,pt_result->device.bdAddr);
            stat = IPCUtil_SerializeData(&msg,(uint8_t *)&bt_event_gap_state_pld,(uint16_t)sizeof(bt_event_gap_state_pld));
            *(msg.msg_id) = BT_SERVER_TO_CLIENT_DEVICE_PAIRED;
        }
        else
        {
            return;
        }
    }
    if (SERIALIZE_OK == stat)
    {
        ret = APISendBTServerMsgToClient(&msg,IPC_MSG_TYPE_ASYNC);
        if(ret != IPC_SERVER_STATUS_ERROR)
        {
            XMTK_SRV_DBG(("xmtk_bt_gap_event_cb  msgid= %d\n",*(msg.msg_id)));
        }
        else
        {
            XMTK_SRV_DBG(("xmtk_bt_gap_dev_info_cb: APISendBTServerMsgToClient: Failed\n"));
        }
    }
    IPCUtil_FreeMessage(&msg);
    return;
}
#ifdef MTK_MULTI_CLIENT_GATT_SUPPORT
static void xmtk_bt_multi_gattc_event_cb(BT_GATTC_EVENT_T bt_gatt_event, BT_GATTC_CONNECT_STATE_OR_RSSI_T *bt_gattc_conect_state_or_rssi, void* pv_tag)
{
    errno_t err_status = EINVAL;
    BT_HIDH_CBK_STRUCT bt_event_pld = {0};
    char str_register_app[]=XMTK_MULTI_GATTC_APP_UUID;
    IPCUtil_Message msg = {0};
    uint32_t msg_len = 0;
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    SYSTEM_STATUS ret=IPC_SERVER_STATUS_ERROR;
    XMTK_SRV_DBG(("xmtk_bt_multi_gattc_event_cb::bt_gattc_event =%d, addr=%s\n",bt_gatt_event, bt_gattc_conect_state_or_rssi->btaddr));
    switch(bt_gatt_event)
    {
        case BT_GATTC_CONNECT:
        {
            err_status = memset_s((void*)&g_mtkdeviceList.gattConnectionInfo,(rsize_t)sizeof(BT_GATTC_CONNECT_RST_T),0,(rsize_t)sizeof(BT_GATTC_CONNECT_RST_T));
            if(EOK == err_status)
            {
                a_mtkapi_bt_multi_gattc_get_connect_result_info(&g_mtkdeviceList.gattConnectionInfo);
                XMTK_SRV_DBG(("xmtk_bt_multi_gattc_event_cb::Device connected, id[%d] client_if = %d ,addr[%s]\n",g_mtkdeviceList.gattConnectionInfo.conn_id, g_mtkdeviceList.gattConnectionInfo.client_if,g_mtkdeviceList.gattConnectionInfo.btaddr));
                if(g_mtkdeviceList.gattConnectionInfo.conn_id != 0)
                {
                    g_mtkdeviceList.gattState = BT_GATTC_CONNECT;
                    a_mtkapi_bt_multi_gattc_get_gatt_db(g_mtkdeviceList.gattConnectionInfo.conn_id);
                    XMTK_SRV_DBG(("xmtk_bt_gattc_event_cb::Start to get gatt service database!!\n"));
                    msg_len += MAX_BDADDR_LEN;
                    msg_len += XMTK_MULTI_GATTC_APP_UUID_MAX_LEN;
                    msg_len += IPCUtil_SizeofUint32();
                    IPCUtil_AllocateMessage(&msg, msg_len, 0);
                    stat = IPCUtil_SerializeString(&msg, (uint8_t *)bt_gattc_conect_state_or_rssi->btaddr);
                    stat |= IPCUtil_SerializeString(&msg, (uint8_t *)str_register_app);
                    stat |= IPCUtil_SerializeUint32(&msg, g_mtkdeviceList.gattState);
                    if (SERIALIZE_OK == stat)
                    {
                        *(msg.msg_id) = BT_SERVER_TO_CLIENT_DEVICE_GATT_STATUS;
                        ret = APISendBTServerMsgToClient(&msg,IPC_MSG_TYPE_ASYNC);
                        if(ret != IPC_SERVER_STATUS_ERROR)
                        {
                            XMTK_SRV_DBG(("xmtk_bt_gattc_event_cb  msgid= %d sent\n",*(msg.msg_id)));
                        }
                        else
                        {
                            XMTK_SRV_DBG(("xmtk_bt_gattc_event_cb: APISendBTServerMsgToClient: Failed\n"));
                        }
                    }
                    IPCUtil_FreeMessage(&msg);
                }
                else
                {
                    XMTK_SRV_DBG(("xmtk_bt_multi_gattc_event_cb::Failed to establish connection, please restart\n"));
                }
            }
            break;
        }
        case BT_GATTC_DISCONNECT:
        {
            XMTK_SRV_DBG(("xmtk_bt_multi_gattc_event_cb::Device disconnected \n"));
            g_mtkdeviceList.gattState = BT_GATTC_DISCONNECT;
            break;
        }
        default:
            XMTK_SRV_DBG(("xmtk_bt_multi_gattc_event_cb::Unknowed event: %d \n", bt_gatt_event));
            break;
    }
    return;
}

static void xmtk_bt_multi_gattc_reg_client_cb(BT_GATTC_REG_CLIENT_T *pt_reg_client_result, void* pv_tag)
{
    do
    {
        if (NULL == pt_reg_client_result)
        {
            XMTK_SRV_DBG(("xmtk_bt_gattc_reg_client_cb::pt_reg_client_result is NULL\n"));
            break;
        }
        g_mtkdeviceList.gattClientIf = pt_reg_client_result->client_if;
        g_mtkdeviceList.gattState = BT_GATTC_REGISTER_CLIENT;
        XMTK_SRV_DBG(("xmtk_bt_gattc_reg_client_cb::register success, Client if = %d \n",g_mtkdeviceList.gattClientIf));
    }while(0);
    return;
}

static void xmtk_bt_multi_gattc_scan_cb(BT_GATTC_SCAN_RST_T *pt_scan_result, void* pv_tag)
{
    do
    {
        if (NULL == pt_scan_result)
        {
            XMTK_SRV_DBG(("xmtk_bt_multi_gattc_scan_cb::pt_scan_result is NULL\n"));
            break;
        }
        XMTK_SRV_DBG(("xmtk_bt_multi_gattc_scan_cb::pt_scan_result->btaddr =%s\n",pt_scan_result->btaddr));
    }while(0);
    return;
}

static void xmtk_bt_multi_gattc_get_gatt_db_cb(BT_GATTC_GET_GATT_DB_T *pt_get_gatt_db_result, void* pv_tag)
{
    BT_GATTC_DB_ELEMENT_T *curr_db_ptr;
    int i = 0;
    bool bIsBatteryService = false;
    int32_t strcmp_rslt = 0;
    int32_t mtk_api_ret = 0;
    do
    {
        if(pt_get_gatt_db_result == NULL)
        {
            XMTK_SRV_DBG(("xmtk_bt_gattc_get_gatt_db_cb::pt_get_gatt_db_result is NULL\n"));
            break;;
        }
        XMTK_SRV_DBG(("xmtk_bt_gattc_get_gatt_db_cb:: count =%ld\n",(long)pt_get_gatt_db_result->count));
        if(pt_get_gatt_db_result->count == 0)
        {
            XMTK_SRV_DBG(("xmtk_bt_gattc_get_gatt_db_cb:: DB conut = 0, wait 300ms to get DB again \n"));
            usleep(300*1000); //Wait 300ms
            a_mtkapi_bt_multi_gattc_get_gatt_db(g_mtkdeviceList.gattConnectionInfo.conn_id);
            break;
        }
        curr_db_ptr = pt_get_gatt_db_result->gatt_db_element;
        for (i = 0; i < pt_get_gatt_db_result->count; i++)
        {
            XMTK_SRV_DBG(("xmtk_bt_gattc_get_gatt_db_cb:: curr_db_ptr->type=%d\n",curr_db_ptr->type));
            XMTK_SRV_DBG(("xmtk_bt_gattc_get_gatt_db_cb:: curr_db_ptr->uuid=%s\n",curr_db_ptr->uuid));
            if (curr_db_ptr->type == BT_GATTC_DB_PRIMARY_SERVICE)
            {
                strcmp_s(curr_db_ptr->uuid,BT_GATT_MAX_UUID_LEN,XMTK_SDK_BATTERY_SERVICE_UUID,&strcmp_rslt);
                if(strcmp_rslt == 0)
                {
                    bIsBatteryService = true;
                    XMTK_SRV_DBG(("xmtk_bt_gattc_get_gatt_db_cb:: batteryService found\n"));
                }
                else
                {
                    bIsBatteryService = false;
                }
            }
            if(bIsBatteryService)
            {
                XMTK_SRV_DBG(("xmtk_bt_gattc_get_gatt_db_cb:: curr_db_ptr->uuid=%s\n",curr_db_ptr->uuid));
                if (curr_db_ptr->type == BT_GATTC_DB_CHARACTERISTIC)
                {
                    strcmp_s(curr_db_ptr->uuid,BT_GATT_MAX_UUID_LEN, XMTK_SDK_BATTERY_LEVEL_UUID,&strcmp_rslt);
                    if(strcmp_rslt == 0)
                    {
                        g_mtkdeviceList.btryHandle = curr_db_ptr->attribute_handle;
                        XMTK_SRV_DBG(("xmtk_bt_gattc_get_gatt_db_cb::Found battery level uuid!!! btryHandle =%d!!!\n",g_mtkdeviceList.btryHandle));
                        mtk_api_ret = a_mtkapi_bt_multi_gattc_read_char(g_mtkdeviceList.gattConnectionInfo.conn_id, g_mtkdeviceList.btryHandle, 0);
                        XMTK_SRV_DBG(("a_mtkapi_bt_multi_gattc_read_char returned =%d , char_handle=%d",mtk_api_ret,g_mtkdeviceList.btryHandle));
                        mtk_api_ret = a_mtkapi_bt_multi_gattc_read_descr(g_mtkdeviceList.gattConnectionInfo.conn_id,(g_mtkdeviceList.btryHandle+1), 0);
                        XMTK_SRV_DBG(("a_mtkapi_bt_multi_gattc_read_descr returned =%d , char_handle=%d",mtk_api_ret,(g_mtkdeviceList.btryHandle+1)));
                    }
                }
                if(curr_db_ptr->type == BT_GATTC_DB_DESCRIPTOR)
                {
                    strcmp_s(curr_db_ptr->uuid,BT_GATT_MAX_UUID_LEN, XMTK_SDK_BATTERY_DESCP_UUID,&strcmp_rslt);
                    if(strcmp_rslt == 0)
                    {
                        g_mtkdeviceList.btryDescrHandle = curr_db_ptr->attribute_handle;
                        XMTK_SRV_DBG(("xmtk_bt_gattc_get_gatt_db_cb::Found battery Descriptor level uuid!!! btryDescrHandle =%d!!!",g_mtkdeviceList.btryDescrHandle));
                    }
                }
            }
            curr_db_ptr++;
        }
    }while(0);
    return;
}
static void xmtk_bt_multi_gattc_get_reg_noti_cb(BT_GATTC_GET_REG_NOTI_RST_T *pt_get_reg_noti_result, void* pv_tag)
{
    XMTK_SRV_DBG(("xmtk_bt_gattc_get_reg_noti_cb:: registered = %d, attribute_handle = %d\n", pt_get_reg_noti_result->registered, pt_get_reg_noti_result->handle));
    return;
}

static void xmtk_bt_multi_gattc_notify_cb(BT_GATTC_GET_NOTIFY_T *pt_notify, void* pv_tag)
{
    IPCUtil_Message msg = {0};
    uint32_t msg_len = 0;
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    SYSTEM_STATUS ret=IPC_SERVER_STATUS_ERROR;

    XMTK_SRV_DBG(("xmtk_bt_multi_gattc_notify_cb::-->"));
    if(pt_notify == NULL)
    {
        XMTK_SRV_DBG(("xmtk_bt_multi_gattc_notify_cb, pt_notify is NULL"));
        return;
    }
    if(pt_notify->notify_data.handle == (g_mtkdeviceList.btryHandle))
    {
        XMTK_SRV_DBG(("xmtk_bt_multi_gattc_notify_cb::Notify Battery Level(%%) =  %hhu%%\n", pt_notify->notify_data.value[0]));
        g_mtkdeviceList.btryPrcnt = pt_notify->notify_data.value[0];

        msg_len += MAX_BDADDR_LEN;
        msg_len += IPCUtil_SizeofUint8();

        IPCUtil_AllocateMessage(&msg, msg_len, 0);

        stat = IPCUtil_SerializeString(&msg, (uint8_t *)g_mtkdeviceList.gattConnectionInfo.btaddr);
        stat |= IPCUtil_SerializeUint8(&msg,g_mtkdeviceList.btryPrcnt);
        if (SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = BT_SERVER_TO_CLIENT_DEVICE_SET_BATTERY_PERCENTAGE;
            ret = APISendBTServerMsgToClient(&msg,IPC_MSG_TYPE_ASYNC);
            if(ret != IPC_SERVER_STATUS_ERROR)
            {
                XMTK_SRV_DBG(("xmtk_bt_multi_gattc_notify_cb  msgid= %d sent\n",*(msg.msg_id)));
            }
            else
            {
                XMTK_SRV_DBG(("xmtk_bt_multi_gattc_notify_cb: APISendBTServerMsgToClient: Failed\n"));
            }
        }
        IPCUtil_FreeMessage(&msg);
    }
    return;
}

static void xmtk_bt_multi_gattc_read_char_cb(BT_GATTC_READ_CHAR_RST_T *pt_read_char, void* pv_tag)
{
    IPCUtil_Message msg = {0};
    uint32_t msg_len = 0;
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    SYSTEM_STATUS ret=IPC_SERVER_STATUS_ERROR;
    XMTK_SRV_DBG(("xmtk_bt_multi_gattc_read_char_cb:: handle = %ld", (long)pt_read_char->read_data.handle));
    if(pt_read_char->read_data.handle == g_mtkdeviceList.btryHandle)
    {
        XMTK_SRV_DBG(("Battery Level(%%) =  %hhu%%\n", pt_read_char->read_data.value.value[0]));
        g_mtkdeviceList.btryPrcnt = pt_read_char->read_data.value.value[0];

        msg_len += MAX_BDADDR_LEN;
        msg_len += IPCUtil_SizeofUint8();

        IPCUtil_AllocateMessage(&msg, msg_len, 0);

        stat = IPCUtil_SerializeString(&msg, (uint8_t *)g_mtkdeviceList.gattConnectionInfo.btaddr);
        stat |= IPCUtil_SerializeUint8(&msg,g_mtkdeviceList.btryPrcnt);
        if (SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = BT_SERVER_TO_CLIENT_DEVICE_SET_BATTERY_PERCENTAGE;
            ret = APISendBTServerMsgToClient(&msg,IPC_MSG_TYPE_ASYNC);
            if(ret != IPC_SERVER_STATUS_ERROR)
            {
                XMTK_SRV_DBG(("xmtk_bt_multi_gattc_read_char_cb  msgid= %d sent\n",*(msg.msg_id)));
            }
            else
            {
                XMTK_SRV_DBG(("xmtk_bt_multi_gattc_read_char_cb: APISendBTServerMsgToClient: Failed\n"));
            }
        }
        IPCUtil_FreeMessage(&msg);
    }
    return;
}

static void xmtk_bt_multi_gattc_write_char_cb(BT_GATTC_WRITE_CHAR_RST_T *pt_write_char, void* pv_tag)
{
    XMTK_SRV_DBG(("xmtk_bt_gattc_write_char_cb:: -->\n"));
    return;
}

static void xmtk_bt_multi_gattc_read_desc_cb(BT_GATTC_READ_DESCR_RST_T *pt_read_desc, void* pv_tag)
{
    XMTK_SRV_DBG(("xmtk_bt_multi_gattc_read_desc_cb:: handle(%ld)  -->",(long)pt_read_desc->read_data.handle));
    if((int)pt_read_desc->read_data.handle == g_mtkdeviceList.btryDescrHandle)
    {
        XMTK_SRV_DBG(("xmtk_bt_multi_gattc_read_desc_cb::handle(%ld,) value = %d",(long)pt_read_desc->read_data.handle, pt_read_desc->read_data.value.value[0]));
        int write_type = XMTK_BATTERY_DESCR_UUID_WRITE_TYPE;
        int auth_req = XMTK_BATTERY_DESCR_UUID_WRITE_AUTH_REQ;
        char value[XMTK_BATTERY_DESCR_UUID_WRITE_VAL_LEN] = {0x01,0x00};
        int ret = 0;
        ret = a_mtkapi_bt_multi_gattc_write_descr(g_mtkdeviceList.gattConnectionInfo.conn_id, g_mtkdeviceList.btryDescrHandle, write_type, XMTK_BATTERY_DESCR_UUID_WRITE_VAL_LEN, auth_req, value);
        XMTK_SRV_DBG(("xmtk_bt_multi_gattc_read_desc_cb::_BatteryDescriHandle= %d,a_mtkapi_bt_multi_gattc_write_descr RET= %d \n",g_mtkdeviceList.btryDescrHandle,ret));
    }
    return;
}

static void xmtk_bt_multi_gattc_write_desc_cb(BT_GATTC_WRITE_DESCR_RST_T *pt_write_desc, void* pv_tag)
{
    XMTK_SRV_DBG(("xmtk_bt_multi_gattc_write_desc_cb:: handle = %ld\n",(long)pt_write_desc->handle));
    if((int)pt_write_desc->handle == (g_mtkdeviceList.btryDescrHandle))
    {
        int ret = 0;
        ret = a_mtkapi_bt_multi_gattc_reg_noti(g_mtkdeviceList.gattConnectionInfo.conn_id, g_mtkdeviceList.gattConnectionInfo.btaddr, g_mtkdeviceList.btryHandle);
        XMTK_SRV_DBG(("xmtk_bt_multi_gattc_write_desc_cb:: a_mtkapi_bt_multi_gattc_reg_noti RET= %d \n",ret));
    }
    return;
}

static void xmtk_bt_multi_gattc_scan_filter_param_cb(BT_GATTC_SCAN_FILTER_PARAM_T *pt_scan_filter_param, void* pv_tag)
{
    XMTK_SRV_DBG(("xmtk_bt_gattc_scan_filter_param_cb:: action = %ld\n",(long)pt_scan_filter_param->action));
    return;
}

static void xmtk_bt_multi_gattc_scan_filter_status_cb(BT_GATTC_SCAN_FILTER_STATUS_T *pt_scan_filter_status, void* pv_tag)
{
    XMTK_SRV_DBG(("xmtk_bt_gattc_scan_filter_status_cb:: enable = %ld\n",(long)pt_scan_filter_status->enable));
    return;
}

static void xmtk_bt_multi_gattc_scan_filter_cfg_cb(BT_GATTC_SCAN_FILTER_CFG_T *pt_scan_filter_cfg, void* pv_tag)
{
    XMTK_SRV_DBG(("xmtk_bt_gattc_scan_filter_cfg_cb:: action = %ld\n",(long)pt_scan_filter_cfg->action));
    return;
}

static void xmtk_bt_multi_gattc_adv_enable_cb(BT_GATTC_ADV_ENABLED_T *pt_adv_enabled, void* pv_tag)
{
    XMTK_SRV_DBG(("xmtk_bt_gattc_adv_enable_cb:: status = %ld\n",(long)pt_adv_enabled->status));
    return;
}

static void xmtk_bt_multi_gattc_config_mtu_cb(BT_GATTC_MTU_RST_T *pt_config_mtu_result, void* pv_tag)
{
    XMTK_SRV_DBG(("xmtk_bt_gattc_config_mtu_cb:: status = %ld, mtu =%ld\n",(long)pt_config_mtu_result->status, (long)pt_config_mtu_result->mtu));
    return;
}

static void xmtk_bt_multi_gattc_phy_updated_cb(BT_GATTC_PHY_UPDATED_T *pt_phy_updated, void* pv_tag)
{
    if (pt_phy_updated)
    {
        XMTK_SRV_DBG(("xmtk_bt_gattc_phy_updated_cb:: btaddr = %s, tx_phy = %d, rx_phy = %d, status = %d\n",pt_phy_updated->btaddr, pt_phy_updated->tx_phy, pt_phy_updated->rx_phy, pt_phy_updated->status));
    }
    return;
}
static void xmtk_bt_multi_gattc_peri_adv_enable_callback(BT_GATTC_ADV_ENABLED_T *pt_adv_enabled, void* pv_tag)
{
    if(pt_adv_enabled)
    {
        XMTK_SRV_DBG(("xmtk_bt_multi_gattc_peri_adv_enable_callback status = %d enable=%d", pt_adv_enabled->status, pt_adv_enabled->enable));
    }
    return;
}
static void xmtk_bt_multi_gattc_get_adv_rpa_callback(BT_GATTC_ADV_RPA_T *p_adv_rpa, void* pv_tag)
{
    if (p_adv_rpa)
    {
        XMTK_SRV_DBG(("xmtk_bt_multi_gattc_get_adv_rpa_callback, btaddr = %s, client_if = %d, status = %d",
                p_adv_rpa->btaddr, p_adv_rpa->client_if, p_adv_rpa->status));
    }
    return;
}

#else
static void xmtk_bt_gattc_event_cb(BT_GATTC_EVENT_T bt_gatt_event, BT_GATTC_CONNECT_STATE_OR_RSSI_T *bt_gattc_conect_state_or_rssi, void* pv_tag)
{
    errno_t err_status = EINVAL;
    XMTK_SRV_DBG(("xmtk_bt_gattc_event_cb::bt_gattc_event =%d, addr=%s\n",bt_gatt_event, bt_gattc_conect_state_or_rssi->btaddr));
    switch(bt_gatt_event)
    {
        case BT_GATTC_CONNECT:
        {
            err_status = memset_s((void*)&g_mtkdeviceList.gattConnectionInfo,(rsize_t)sizeof(BT_GATTC_CONNECT_RST_T),0,(rsize_t)sizeof(BT_GATTC_CONNECT_RST_T));
            if(EOK == err_status)
            {
                a_mtkapi_bt_gattc_get_connect_result_info(&g_mtkdeviceList.gattConnectionInfo);
                XMTK_SRV_DBG(("xmtk_bt_gattc_event_cb::Device connected, id[%d] client_if = %d ,addr[%s]\n",g_mtkdeviceList.gattConnectionInfo.conn_id, g_mtkdeviceList.gattConnectionInfo.client_if,g_mtkdeviceList.gattConnectionInfo.btaddr));
                if(g_mtkdeviceList.gattConnectionInfo.conn_id != 0)
                {
                    g_mtkdeviceList.gattState = BT_GATTC_CONNECT;
                    a_mtkapi_bt_gattc_get_gatt_db(g_mtkdeviceList.gattConnectionInfo.conn_id);
                    XMTK_SRV_DBG(("xmtk_bt_gattc_event_cb::Start to get gatt service database!!\n"));
                }
                else
                {
                    XMTK_SRV_DBG(("xmtk_bt_gattc_event_cb::Failed to establish connection, please restart\n"));
                }
            }
            break;
        }
        case BT_GATTC_DISCONNECT:
        {
            XMTK_SRV_DBG(("xmtk_bt_gattc_event_cb::Device disconnected \n"));
            g_mtkdeviceList.gattState = BT_GATTC_DISCONNECT;
            break;
        }
        default:
            XMTK_SRV_DBG(("xmtk_bt_gattc_event_cb::Unknowed event: %d \n", bt_gatt_event));
            break;
    }
    return;
}

static void xmtk_bt_gattc_reg_client_cb(BT_GATTC_REG_CLIENT_T *pt_reg_client_result, void* pv_tag)
{
    do
    {
        if (NULL == pt_reg_client_result)
        {
            XMTK_SRV_DBG(("xmtk_bt_gattc_reg_client_cb::pt_reg_client_result is NULL\n"));
            break;
        }
        g_mtkdeviceList.gattClientIf = pt_reg_client_result->client_if;
        g_mtkdeviceList.gattState = BT_GATTC_REGISTER_CLIENT;
        XMTK_SRV_DBG(("xmtk_bt_gattc_reg_client_cb::register success, Client if = %d \n",g_mtkdeviceList.gattClientIf));
    }while(0);
    return;
}

static void xmtk_bt_gattc_scan_cb(BT_GATTC_SCAN_RST_T *pt_scan_result, void* pv_tag)
{
    do
    {
        if (NULL == pt_scan_result)
        {
            XMTK_SRV_DBG(("xmtk_bt_gattc_scan_cb::pt_scan_result is NULL\n"));
            break;
        }
        XMTK_SRV_DBG(("xmtk_bt_gattc_scan_cb::pt_scan_result->btaddr =%s\n",pt_scan_result->btaddr));
    }while(0);
    return;
}

static void xmtk_bt_gattc_get_gatt_db_cb(BT_GATTC_GET_GATT_DB_T *pt_get_gatt_db_result, void* pv_tag)
{
    BT_GATTC_DB_ELEMENT_T *curr_db_ptr;
    int i = 0;
    bool bIsBatteryService = false;
    int32_t strcmp_rslt = 0;
    int32_t mtk_api_ret = 0;
    do
    {
        if(pt_get_gatt_db_result == NULL)
        {
            XMTK_SRV_DBG(("xmtk_bt_gattc_get_gatt_db_cb::pt_get_gatt_db_result is NULL\n"));
            break;;
        }
        XMTK_SRV_DBG(("xmtk_bt_gattc_get_gatt_db_cb:: count =%ld\n",(long)pt_get_gatt_db_result->count));
        if(pt_get_gatt_db_result->count == 0)
        {
            XMTK_SRV_DBG(("xmtk_bt_gattc_get_gatt_db_cb:: DB conut = 0, wait 300ms to get DB again \n"));
            usleep(300*1000); //Wait 300ms
            a_mtkapi_bt_gattc_get_gatt_db(g_mtkdeviceList.gattConnectionInfo.conn_id);
            break;
        }
        curr_db_ptr = pt_get_gatt_db_result->gatt_db_element;
        for (i = 0; i < pt_get_gatt_db_result->count; i++)
        {
            XMTK_SRV_DBG(("xmtk_bt_gattc_get_gatt_db_cb:: curr_db_ptr->type=%d\n",curr_db_ptr->type));
            XMTK_SRV_DBG(("xmtk_bt_gattc_get_gatt_db_cb:: curr_db_ptr->uuid=%s\n",curr_db_ptr->uuid));
            if (curr_db_ptr->type == BT_GATTC_DB_PRIMARY_SERVICE)
            {
                strcmp_s(curr_db_ptr->uuid,BT_GATT_MAX_UUID_LEN,XMTK_SDK_BATTERY_SERVICE_UUID,&strcmp_rslt);
                if(strcmp_rslt == 0)
                {
                    bIsBatteryService = true;
                    XMTK_SRV_DBG(("xmtk_bt_gattc_get_gatt_db_cb:: batteryService found\n"));
                }
                else
                {
                    bIsBatteryService = false;
                }
            }
            if(bIsBatteryService)
            {
                XMTK_SRV_DBG(("xmtk_bt_gattc_get_gatt_db_cb:: curr_db_ptr->uuid=%s\n",curr_db_ptr->uuid));
                if (curr_db_ptr->type == BT_GATTC_DB_CHARACTERISTIC)
                {
                    strcmp_s(curr_db_ptr->uuid,BT_GATT_MAX_UUID_LEN, XMTK_SDK_BATTERY_LEVEL_UUID,&strcmp_rslt);
                    if(strcmp_rslt == 0)
                    {
                        g_mtkdeviceList.btryHandle = curr_db_ptr->attribute_handle;
                        XMTK_SRV_DBG(("xmtk_bt_gattc_get_gatt_db_cb::Found battery level uuid!!! btryHandle =%d!!!\n",g_mtkdeviceList.btryHandle));
                        mtk_api_ret = a_mtkapi_bt_gattc_read_char(g_mtkdeviceList.gattConnectionInfo.conn_id, g_mtkdeviceList.btryHandle, 0);
                        XMTK_SRV_DBG(("a_mtkapi_bt_gattc_read_char returned =%d , char_handle=%d",mtk_api_ret,g_mtkdeviceList.btryHandle));
                        mtk_api_ret = a_mtkapi_bt_gattc_read_descr(g_mtkdeviceList.gattConnectionInfo.conn_id,(g_mtkdeviceList.btryHandle+1), 0);
                        XMTK_SRV_DBG(("a_mtkapi_bt_gattc_read_descr returned =%d , char_handle=%d",mtk_api_ret,(g_mtkdeviceList.btryHandle+1)));
                    }
                }
                if(curr_db_ptr->type == BT_GATTC_DB_DESCRIPTOR)
                {
                    strcmp_s(curr_db_ptr->uuid,BT_GATT_MAX_UUID_LEN, XMTK_SDK_BATTERY_DESCP_UUID,&strcmp_rslt);
                    if(strcmp_rslt == 0)
                    {
                        g_mtkdeviceList.btryDescrHandle = curr_db_ptr->attribute_handle;
                        XMTK_SRV_DBG(("xmtk_bt_gattc_get_gatt_db_cb::Found battery Descriptor level uuid!!! btryDescrHandle =%d!!!",g_mtkdeviceList.btryDescrHandle));
                    }
                }
            }
            curr_db_ptr++;
        }
    }while(0);
    return;
}

static void xmtk_bt_gattc_get_reg_noti_cb(BT_GATTC_GET_REG_NOTI_RST_T *pt_get_reg_noti_result, void* pv_tag)
{
    XMTK_SRV_DBG(("xmtk_bt_gattc_get_reg_noti_cb:: registered = %d, attribute_handle = %d\n", pt_get_reg_noti_result->registered, pt_get_reg_noti_result->handle));
    return;
}

static void xmtk_bt_gattc_notify_cb(BT_GATTC_GET_NOTIFY_T *pt_notify, void* pv_tag)
{
    IPCUtil_Message msg = {0};
    uint32_t msg_len = 0;
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    SYSTEM_STATUS ret=IPC_SERVER_STATUS_ERROR;

    XMTK_SRV_DBG(("xmtk_bt_gattc_notify_cb::-->"));
    if(pt_notify == NULL)
    {
        XMTK_SRV_DBG(("xmtk_bt_gattc_notify_cb, pt_notify is NULL"));
        return;
    }
    if(pt_notify->notify_data.handle == (g_mtkdeviceList.btryHandle))
    {
        XMTK_SRV_DBG(("xmtk_bt_gattc_notify_cb::Notify Battery Level(%%) =  %hhu%%\n", pt_notify->notify_data.value[0]));
        g_mtkdeviceList.btryPrcnt = pt_notify->notify_data.value[0];

        msg_len += MAX_BDADDR_LEN;
        msg_len += IPCUtil_SizeofUint8();

        IPCUtil_AllocateMessage(&msg, msg_len, 0);

        stat = IPCUtil_SerializeString(&msg, (uint8_t *)g_mtkdeviceList.gattConnectionInfo.btaddr);
        stat |= IPCUtil_SerializeUint8(&msg,g_mtkdeviceList.btryPrcnt);
        if (SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = BT_SERVER_TO_CLIENT_DEVICE_SET_BATTERY_PERCENTAGE;
            ret = APISendBTServerMsgToClient(&msg,IPC_MSG_TYPE_ASYNC);
            if(ret != IPC_SERVER_STATUS_ERROR)
            {
                XMTK_SRV_DBG(("xmtk_bt_gattc_notify_cb  msgid= %d sent\n",*(msg.msg_id)));
            }
            else
            {
                XMTK_SRV_DBG(("xmtk_bt_gattc_notify_cb: APISendBTServerMsgToClient: Failed\n"));
            }
        }
        IPCUtil_FreeMessage(&msg);
    }
    return;
}

static void xmtk_bt_gattc_read_char_cb(BT_GATTC_READ_CHAR_RST_T *pt_read_char, void* pv_tag)
{
    IPCUtil_Message msg = {0};
    uint32_t msg_len = 0;
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    SYSTEM_STATUS ret=IPC_SERVER_STATUS_ERROR;
    XMTK_SRV_DBG(("xmtk_bt_gattc_read_char_cb:: handle = %ld", (long)pt_read_char->read_data.handle));
    if(pt_read_char->read_data.handle == g_mtkdeviceList.btryHandle)
    {
        XMTK_SRV_DBG(("Battery Level(%%) =  %hhu%%\n", pt_read_char->read_data.value.value[0]));
        g_mtkdeviceList.btryPrcnt = pt_read_char->read_data.value.value[0];

        msg_len += MAX_BDADDR_LEN;
        msg_len += IPCUtil_SizeofUint8();

        IPCUtil_AllocateMessage(&msg, msg_len, 0);

        stat = IPCUtil_SerializeString(&msg, (uint8_t *)g_mtkdeviceList.gattConnectionInfo.btaddr);
        stat |= IPCUtil_SerializeUint8(&msg,g_mtkdeviceList.btryPrcnt);
        if (SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = BT_SERVER_TO_CLIENT_DEVICE_SET_BATTERY_PERCENTAGE;
            ret = APISendBTServerMsgToClient(&msg,IPC_MSG_TYPE_ASYNC);
            if(ret != IPC_SERVER_STATUS_ERROR)
            {
                XMTK_SRV_DBG(("xmtk_bt_gattc_read_char_cb  msgid= %d sent\n",*(msg.msg_id)));
            }
            else
            {
                XMTK_SRV_DBG(("xmtk_bt_gattc_read_char_cb: APISendBTServerMsgToClient: Failed\n"));
            }
        }
        IPCUtil_FreeMessage(&msg);
    }
    return;
}

static void xmtk_bt_gattc_write_char_cb(BT_GATTC_WRITE_CHAR_RST_T *pt_write_char, void* pv_tag)
{
    XMTK_SRV_DBG(("xmtk_bt_gattc_write_char_cb:: -->\n"));
    return;
}

static void xmtk_bt_gattc_read_desc_cb(BT_GATTC_READ_DESCR_RST_T *pt_read_desc, void* pv_tag)
{
    XMTK_SRV_DBG(("xmtk_bt_gattc_read_desc_cb:: handle(%ld)  -->",(long)pt_read_desc->read_data.handle));
    if((int)pt_read_desc->read_data.handle == g_mtkdeviceList.btryDescrHandle)
    {
        XMTK_SRV_DBG(("xmtk_bt_gattc_read_desc_cb::handle(%ld,) value = %d",(long)pt_read_desc->read_data.handle, pt_read_desc->read_data.value.value[0]));
        int write_type = XMTK_BATTERY_DESCR_UUID_WRITE_TYPE;
        int auth_req = XMTK_BATTERY_DESCR_UUID_WRITE_AUTH_REQ;
        char value[XMTK_BATTERY_DESCR_UUID_WRITE_VAL_LEN] = {0x01,0x00};
        int ret = 0;
        ret = a_mtkapi_bt_gattc_write_descr(g_mtkdeviceList.gattConnectionInfo.conn_id, g_mtkdeviceList.btryDescrHandle, write_type, XMTK_BATTERY_DESCR_UUID_WRITE_VAL_LEN, auth_req, value);
        XMTK_SRV_DBG(("a_mtkapi_bt_gattc_write_descr::_BatteryDescriHandle= %d,a_mtkapi_bt_multi_gattc_write_descr RET= %d \n",g_mtkdeviceList.btryDescrHandle,ret));
    }

    return;
}

static void xmtk_bt_gattc_write_desc_cb(BT_GATTC_WRITE_DESCR_RST_T *pt_write_desc, void* pv_tag)
{
    XMTK_SRV_DBG(("xmtk_bt_gattc_write_desc_cb:: handle = %ld\n",(long)pt_write_desc->handle));
    if((int)pt_write_desc->handle == (g_mtkdeviceList.btryDescrHandle))
    {
        int ret = 0;
        ret = a_mtkapi_bt_gattc_reg_noti(g_mtkdeviceList.gattConnectionInfo.conn_id, g_mtkdeviceList.gattConnectionInfo.btaddr, g_mtkdeviceList.btryHandle);
        XMTK_SRV_DBG(("xmtk_bt_gattc_write_desc_cb:: a_mtkapi_bt_gattc_reg_noti RET= %d \n",ret));
    }
    return;
}

static void xmtk_bt_gattc_scan_filter_param_cb(BT_GATTC_SCAN_FILTER_PARAM_T *pt_scan_filter_param, void* pv_tag)
{
    XMTK_SRV_DBG(("xmtk_bt_gattc_scan_filter_param_cb:: action = %ld\n",(long)pt_scan_filter_param->action));
    return;
}

static void xmtk_bt_gattc_scan_filter_status_cb(BT_GATTC_SCAN_FILTER_STATUS_T *pt_scan_filter_status, void* pv_tag)
{
    XMTK_SRV_DBG(("xmtk_bt_gattc_scan_filter_status_cb:: enable = %ld\n",(long)pt_scan_filter_status->enable));
    return;
}

static void xmtk_bt_gattc_scan_filter_cfg_cb(BT_GATTC_SCAN_FILTER_CFG_T *pt_scan_filter_cfg, void* pv_tag)
{
    XMTK_SRV_DBG(("xmtk_bt_gattc_scan_filter_cfg_cb:: action = %ld\n",(long)pt_scan_filter_cfg->action));
    return;
}

static void xmtk_bt_gattc_adv_enable_cb(BT_GATTC_ADV_ENABLED_T *pt_adv_enabled, void* pv_tag)
{
    XMTK_SRV_DBG(("xmtk_bt_gattc_adv_enable_cb:: status = %ld\n",(long)pt_adv_enabled->status));
    return;
}

static void xmtk_bt_gattc_config_mtu_cb(BT_GATTC_MTU_RST_T *pt_config_mtu_result, void* pv_tag)
{
    XMTK_SRV_DBG(("xmtk_bt_gattc_config_mtu_cb:: status = %ld, mtu =%ld\n",(long)pt_config_mtu_result->status, (long)pt_config_mtu_result->mtu));
    return;
}

static void xmtk_bt_gattc_phy_updated_cb(BT_GATTC_PHY_UPDATED_T *pt_phy_updated, void* pv_tag)
{
    if (pt_phy_updated)
    {
        XMTK_SRV_DBG(("xmtk_bt_gattc_phy_updated_cb:: btaddr = %s, tx_phy = %d, rx_phy = %d, status = %d\n",pt_phy_updated->btaddr, pt_phy_updated->tx_phy, pt_phy_updated->rx_phy, pt_phy_updated->status));
    }
    return;
}
#endif


static MTKRPCAPI_BT_APP_CB_FUNC _stbluetooth_GapCallbacks=
{
    xmtk_bt_gap_event_cb,
    xmtk_bt_gap_get_pairing_key_cb,
    xmtk_bt_gap_dev_info_cb,
};
#ifdef MTK_MULTI_CLIENT_GATT_SUPPORT
static MTKRPCAPI_BT_APP_MULTI_GATTC_CB_FUNC_T _stbluetooth_Multi_GattcCallbacks=
{
    xmtk_bt_multi_gattc_event_cb,
    xmtk_bt_multi_gattc_reg_client_cb,
    xmtk_bt_multi_gattc_scan_cb,
    xmtk_bt_multi_gattc_get_gatt_db_cb,
    xmtk_bt_multi_gattc_get_reg_noti_cb,
    xmtk_bt_multi_gattc_notify_cb,
    xmtk_bt_multi_gattc_read_char_cb,
    xmtk_bt_multi_gattc_write_char_cb,
    xmtk_bt_multi_gattc_read_desc_cb,
    xmtk_bt_multi_gattc_write_desc_cb,
    xmtk_bt_multi_gattc_scan_filter_param_cb,
    xmtk_bt_multi_gattc_scan_filter_status_cb,
    xmtk_bt_multi_gattc_scan_filter_cfg_cb,
    xmtk_bt_multi_gattc_adv_enable_cb,
    xmtk_bt_multi_gattc_config_mtu_cb,
    xmtk_bt_multi_gattc_phy_updated_cb,
    xmtk_bt_multi_gattc_peri_adv_enable_callback,
    xmtk_bt_multi_gattc_get_adv_rpa_callback
};
#else
static MTKRPCAPI_BT_APP_GATTC_CB_FUNC_T _stbluetooth_GattcCallbacks=
{
    xmtk_bt_gattc_event_cb,
    xmtk_bt_gattc_reg_client_cb,
    xmtk_bt_gattc_scan_cb,
    xmtk_bt_gattc_get_gatt_db_cb,
    xmtk_bt_gattc_get_reg_noti_cb,
    xmtk_bt_gattc_notify_cb,
    xmtk_bt_gattc_read_char_cb,
    xmtk_bt_gattc_write_char_cb,
    xmtk_bt_gattc_read_desc_cb,
    xmtk_bt_gattc_write_desc_cb,
    xmtk_bt_gattc_scan_filter_param_cb,
    xmtk_bt_gattc_scan_filter_status_cb,
    xmtk_bt_gattc_scan_filter_cfg_cb,
    xmtk_bt_gattc_adv_enable_cb,
    xmtk_bt_gattc_config_mtu_cb,
    xmtk_bt_gattc_phy_updated_cb,
};
#endif
static void xmtk_bt_HidCallback(BT_HIDH_CBK_STRUCT *param, void *pv_tag)
{

    BT_HIDH_CBK_STRUCT bt_event_pld = {0};
    IPCUtil_Message msg = {0};
    uint32_t msg_len = 0;
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    SYSTEM_STATUS ret=IPC_SERVER_STATUS_ERROR;
    bool bIsDirect = TRUE;
    int u32Transport = 0; /*0:auto;1:BREDR;2:LE*/
    if (param == NULL)
    {
        XMTK_SRV_DBG(("param is NULL\n"));
        return;
    }
    XMTK_SRV_DBG(("xmtk_bt_HidCallback callback event event=%d for dev_addr=%s\n",param->event,param->addr));

    msg_len += (uint32_t)sizeof(bt_event_pld);
    IPCUtil_AllocateMessage(&msg, msg_len, 0);

    bt_event_pld.event = param->event;
    strcpy_s(bt_event_pld.addr,MAX_BDADDR_LEN,param->addr);
    stat = IPCUtil_SerializeData(&msg,(uint8_t *)&bt_event_pld,(uint16_t)sizeof(bt_event_pld));

    if (SERIALIZE_OK == stat)
    {
        switch(param->event)
        {
            case BT_HIDH_CONNECTED://BT_CONNECTED
                 *(msg.msg_id) = BT_SERVER_TO_CLIENT_DEVICE_CONNECTED;
                 XMTK_SRV_DBG(("xmtk_bt_HidCallback::BT_HIDH_CONNECTED \n"));
                 break;
            case BT_HIDH_CONNECT_FAIL:
            case BT_HIDH_DISCONNECTED:
                XMTK_SRV_DBG(("xmtk_bt_HidCallback::BT_HIDH_DISCONNECTED \n"));
                *(msg.msg_id) = BT_SERVER_TO_CLIENT_DEVICE_DISCONNECTED;
                break;
            default:
                break;
        }
        ret = APISendBTServerMsgToClient(&msg,IPC_MSG_TYPE_ASYNC);
        if(ret != IPC_SERVER_STATUS_ERROR)
        {
            XMTK_SRV_DBG(("xmtk_bt_HidCallback  msgid= %d sent\n",*(msg.msg_id)));
        }
        else
        {
            XMTK_SRV_DBG(("xmtk_bt_HidCallback: APISendBTServerMsgToClient: Failed\n"));
        }
    }
    IPCUtil_FreeMessage(&msg);
    if((param->event == BT_HIDH_CONNECTED) && (g_mtkdeviceList.gattState != BT_GATTC_CONNECT))
    {
        XMTK_SRV_DBG(("xmtk_bt_HidCallback::gattc_open is called with GattInterface=%d",g_mtkdeviceList.gattClientIf));
#ifdef MTK_MULTI_CLIENT_GATT_SUPPORT
        if(a_mtkapi_bt_multi_gattc_open(g_mtkdeviceList.gattClientIf,(char *)param->addr,bIsDirect,u32Transport) != BT_SUCCESS)
#else
        if(a_mtkapi_bt_gattc_open(g_mtkdeviceList.gattClientIf,(char *)param->addr,bIsDirect,u32Transport) != BT_SUCCESS)
#endif
        {
            XMTK_SRV_DBG(("bt_gattc_open fail \n"));
        }
    }
    if((param->event == BT_HIDH_DISCONNECTED) && (g_mtkdeviceList.gattState == BT_GATTC_CONNECT))
    {
#ifdef MTK_MULTI_CLIENT_GATT_SUPPORT
        if(a_mtkapi_bt_multi_gattc_close(g_mtkdeviceList.gattClientIf,(char *)param->addr, g_mtkdeviceList.gattConnectionInfo.conn_id) != BT_SUCCESS)
#else
        if(a_mtkapi_bt_gattc_close(g_mtkdeviceList.gattClientIf,(char *)param->addr, g_mtkdeviceList.gattConnectionInfo.conn_id) != BT_SUCCESS)
#endif
        {
            XMTK_SRV_DBG(("GATT client disconnect fail"));
        }
        memset_s(&g_mtkdeviceList.gattConnectionInfo,sizeof(BT_GATTC_CONNECT_RST_T), 0, sizeof(BT_GATTC_CONNECT_RST_T));
        g_mtkdeviceList.btryHandle = -1;
        g_mtkdeviceList.btryPrcnt = 0;
    }
    return;
}

/*******************************************************************************
 *  Function Name : mtk_driver_init
 *  Description   : Bluetooth driver Initialization 
 *
 *  Parameters    : bEnable : True:False
 *  Changes       :
 *  Returns       : none
 ******************************************************************************/

void mtk_driver_init(bool bEnable)
{
    char au8cmd[100];
    if(bEnable)
    {
        snprintf((char *)au8cmd,sizeof(au8cmd)-1,"insmod /lib/modules/firmware_class.ko");
        system((const char *)au8cmd);
        snprintf((char *)au8cmd,sizeof(au8cmd)-1,"insmod /lib/modules/bluetooth.ko");
        system((const char *)au8cmd);
#if (MI_BLUETOOTH_DEVICE_MT7663S == 1)
        snprintf((char *)au8cmd,sizeof(au8cmd)-1,"insmod /lib/modules/btmtksdio.ko");
#else
        snprintf((char *)au8cmd,sizeof(au8cmd)-1,"insmod /lib/modules/btmtk_usb.ko");
#endif
        system((const char *)au8cmd);
        snprintf((char *)au8cmd,sizeof(au8cmd)-1,"insmod /lib/modules/uhid.ko");
        system((const char *)au8cmd);
    }
    else
    {
        snprintf((char *)au8cmd,sizeof(au8cmd)-1,"rmmod -w /lib/modules/bluetooth.ko");
        system((const char *)au8cmd);
#if (MI_BLUETOOTH_DEVICE_MT7663S == 1)
        snprintf((char *)au8cmd,sizeof(au8cmd)-1,"rmmod -w /lib/modules/btmtksdio.ko");
#else
        snprintf((char *)au8cmd,sizeof(au8cmd)-1,"rmmod -w /lib/modules/btmtk_usb.ko");
#endif
        system((const char *)au8cmd);
    }
}

/*******************************************************************************
 *  Function Name : xmtk_bluetooth_init
 *  Description   : Bluetooth driver Initialization 
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : status of driver init
 ******************************************************************************/

int32_t xmtk_bluetooth_init(void)
{

    int32_t ret;
    char str_register_app[]=XMTK_MULTI_GATTC_APP_UUID;
    if(_bInited == TRUE)
    {
        XMTK_SRV_DBG(("Bluetooth is already init!!\n"));
        return -1;
    }
    XMTK_SRV_DBG(("xmtk_bluetooth_init called.....\n"));
    mtk_driver_init(TRUE);
    /*init bt service rpc daemon*/
    a_mtk_bt_service_init();
    /*wait bt rpc init*/
    sleep(3);
    /*Gap Init*/
    ret = a_mtkapi_gap_bt_base_init(&_stbluetooth_GapCallbacks, NULL);

    /* Register A2DP and HID Callback [Not Required as of now]
    a_mtkapi_a2dp_register_callback(xmtk_bt_A2dpCallback, NULL);
    */
    ret = a_mtkapi_hidh_register_callback(xmtk_bt_HidCallback, NULL);
    
    /*Bt power on*/
    ret = a_mtkapi_bt_gap_on_off(TRUE);

    /*Set Debug Level
    *Level --  0 - error;1 - warning;2 - notice;3 --  normal;4 - info; 5 - minor(input)
    */
    ret = a_mtkapi_bt_gap_set_dbg_level(BT_DEBUG_UPL, 2);

    /*Set Bt local name */
    ret = a_mtkapi_bt_gap_set_name("mi_bluetooth_yes");
    /*Set Connecttable Status*/
    ret = a_mtkapi_bt_gap_set_connectable_and_discoverable(TRUE, TRUE);

    //Gatt client init
    g_mtkdeviceList.btryHandle = -1;
    g_mtkdeviceList.gattClientIf = 0;
#ifdef MTK_MULTI_CLIENT_GATT_SUPPORT
    ret = a_mtkapi_bt_multi_gattc_base_init(str_register_app,&_stbluetooth_Multi_GattcCallbacks, NULL);
    a_mtkapi_bt_multi_gattc_register_app(str_register_app);
#else
    ret = a_mtkapi_bt_gattc_base_init(&_stbluetooth_GattcCallbacks, NULL);
    a_mtkapi_bt_gattc_register_app(str_register_app);
#endif
    g_mtkdeviceList.btryPrcnt = 0;
    memset_s(&g_mtkdeviceList.gattConnectionInfo,sizeof(BT_GATTC_CONNECT_RST_T), 0, sizeof(BT_GATTC_CONNECT_RST_T));
    XMTK_SRV_DBG(("xmtk_bluetooth_init done with return value =%d\n",ret));
    _bInited = TRUE;
#ifdef MTK_MULTI_CLIENT_GATT_SUPPORT
    sleep(3);
    XMTK_SRV_DBG(("Calling xmtk_bluetooth_register_secondary_gatt_client \n"));
    xmtk_bluetooth_register_secondary_gatt_client();
    XMTK_SRV_DBG(("xmtk_bluetooth_register_secondary_gatt_client done with return value =%d\n",ret));
#endif
    return ret;
}

/*******************************************************************************
 *  Function Name : xmtk_bluetooth_startscan
 *  Description   : Request to bluetooth driver to start scan 
 *
 *  Parameters    : filter : filter value for sacn
 *  Changes       :
 *  Returns       : status from the driver
 ******************************************************************************/

int32_t xmtk_bluetooth_startscan(uint32_t filter)
{
    if(_bInited == FALSE)
    {
        XMTK_SRV_DBG(("Please init bluetooth first\n"));
        return FALSE;
    }
    XMTK_SRV_DBG(("Enter MI_DEMO_BLUETOOTH_StartScan\n"));
    if(a_mtkapi_bt_gap_start_inquiry_scan(filter)!= BT_SUCCESS)
    {
        XMTK_SRV_DBG(("start scan fail \n"));
        return -1;
    }
    return 0;
}

/*******************************************************************************
 *  Function Name : xmtk_bluetooth_stopscan
 *  Description   : Request to bluetooth driver to stop scan 
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : status from the driver
 ******************************************************************************/

int32_t xmtk_bluetooth_stopscan(void)
{
    if(_bInited == FALSE)
    {
        XMTK_SRV_DBG(("Please init bluetooth first\n"));
        return -1;
    }
    XMTK_SRV_DBG(("Enter MI_DEMO_BLUETOOTH_StopScan\n"));
    if(a_mtkapi_bt_gap_stop_inquiry_scan()!=BT_SUCCESS)
    {
        XMTK_SRV_DBG(("Stop scan fail \n"));
        return -1;
    }
    return 0;
}

/*******************************************************************************
 *  Function Name : xmtk_bluetooth_pair
 *  Description   : Request to bluetooth driver to pair the device 
 *
 *  Parameters    : pu8MacAddr : device Addr
 *                  pu32DeviceType : device type
 *  Changes       :
 *  Returns       : status from the driver
 ******************************************************************************/

int32_t xmtk_bluetooth_pair(char *pu8MacAddr, int32_t pu32DeviceType)
{
    if(_bInited == FALSE)
    {
        XMTK_SRV_DBG(("Bluetooth do not init, please init first!!\n"));
        return -1;
    }
    if( pu8MacAddr[0]==0&&pu8MacAddr[1]==0 )
    {
        XMTK_SRV_DBG(("usage: \n"));
        XMTK_SRV_DBG(("BT_Pair mac_addr \n"));
        XMTK_SRV_DBG(("mac_addr= xx:xx:xx:xx:xx:xx \n"));
        return -1;
    }
    /*xx-xx-xx-xx-xx-xx*/
    XMTK_SRV_DBG(("target remote addr = %s \n",pu8MacAddr));
    if(a_mtkapi_bt_gap_pair((char *)pu8MacAddr, pu32DeviceType)!=BT_SUCCESS)
    {
        XMTK_SRV_DBG(("Pair failed!!\n"));
        return -1;
    }
    return 0;
}

/*******************************************************************************
 *  Function Name : xmtk_bluetooth_unpair
 *  Description   : Request to bluetooth driver to un-pair the device 
 *
 *  Parameters    : pu8MacAddr : device Addr
 *                 
 *  Changes       :
 *  Returns       : status from the driver
 ******************************************************************************/

int32_t xmtk_bluetooth_unpair(char *pu8MacAddr)
{
    if(_bInited == FALSE)
    {
        XMTK_SRV_DBG(("Bluetooth do not init, please init first!!\n"));
        return -1;
    }
    if(pu8MacAddr[0]==0&&pu8MacAddr[1]==0 )
    {
        XMTK_SRV_DBG(("usage: \n"));
        XMTK_SRV_DBG(("BT_unair mac_addr \n"));
        XMTK_SRV_DBG(("mac_addr= xx:xx:xx:xx:xx:xx \n"));
        return -1;
    }

    XMTK_SRV_DBG(("target remote addr = %s \n",pu8MacAddr));
    if(a_mtkapi_bt_gap_unpair((char *)pu8MacAddr)!=BT_SUCCESS)
    {
        XMTK_SRV_DBG(("Unpair failed!!\n"));
        return -1;
    }
    return 0;
}

/*******************************************************************************
 *  Function Name : xmtk_bluetooth_connect
 *  Description   : Request to bluetooth driver to connect the device 
 *
 *  Parameters    : pu8MacAddr : device Addr
 *                  pu32Profile : profile to connect
 *  Changes       :
 *  Returns       : status from the driver
 ******************************************************************************/
int32_t xmtk_bluetooth_connect(int32_t *pu32Profile, char *pu8MacAddr)
{
    bool bIsDirect = TRUE;
    int u32Transport = 0; /*0:auto;1:BREDR;2:LE*/
    if(_bInited == FALSE)
    {
        XMTK_SRV_DBG(("Bluetooth do not init, please init first!!\n"));
        return FALSE;
    }
    if( pu8MacAddr[0]==0&&pu8MacAddr[1]==0)
    {
        XMTK_SRV_DBG(("usage: \n"));
        XMTK_SRV_DBG(("MI_BT_Connectprofile mac_addr \n"));
        XMTK_SRV_DBG(("profile: 0 is auto, 1 is A2dp, 2 is HID\n"));
        XMTK_SRV_DBG(("mac_addr:  xx:xx:xx:xx:xx:xx \n"));
        return FALSE;
    }

    XMTK_SRV_DBG(("target remote addr = %s \n",pu8MacAddr));
    /*Auto profiling for different profile*/
    if(*pu32Profile & XMTK_DEV_CNCT_PROF_A2DP)
    {
         if(a_mtkapi_a2dp_connect((char *)pu8MacAddr, BT_A2DP_ROLE_SRC)!=BT_SUCCESS)
        {
            XMTK_SRV_DBG(("a2dp connect fail \n"));
            return FALSE;
        }
    }
    if(*pu32Profile & XMTK_DEV_CNCT_PROF_HID)
    {
        if(a_mtkapi_hidh_connect((char *)pu8MacAddr)!=BT_SUCCESS)
        {
            XMTK_SRV_DBG(("HID connect fail \n"));
            return FALSE;
        }
    }
    if(*pu32Profile & XMTK_DEV_CNCT_PROF_GATT)
    {
#ifdef MTK_MULTI_CLIENT_GATT_SUPPORT
        if(a_mtkapi_bt_multi_gattc_open(g_mtkdeviceList.gattClientIf,(char *)pu8MacAddr,bIsDirect,u32Transport) != BT_SUCCESS)
#else
        if(a_mtkapi_bt_gattc_open(g_mtkdeviceList.gattClientIf,(char *)pu8MacAddr,bIsDirect,u32Transport) != BT_SUCCESS)
#endif
        {
            XMTK_SRV_DBG(("Gatt connect failed!!\n"));
            return FALSE;
        }
    }
    else
    {
        XMTK_SRV_DBG(("Please enter correct profile\n"));
        return FALSE;
    }

    return TRUE;
}

/*******************************************************************************
 *  Function Name : xmtk_bluetooth_disconnect
 *  Description   : Request to bluetooth driver to dis-connect the device 
 *
 *  Parameters    : pu8MacAddr : device Addr
 *                  pu32Profile : profile to connect
 *  Changes       :
 *  Returns       : status from the driver
 ******************************************************************************/

int32_t xmtk_bluetooth_disconnect(int32_t *pu32Profile, char *pu8MacAddr)
{
    if(_bInited == FALSE)
    {
        XMTK_SRV_DBG(("Bluetooth do not init, please init first!!\n"));
        return FALSE;
    }

    if( pu8MacAddr[0]==0&&pu8MacAddr[1]==0 )
    {
        XMTK_SRV_DBG(("usage: \n"));
        XMTK_SRV_DBG(("MI_Bluetooth_disconnect profile mac_addr \n"));
        XMTK_SRV_DBG(("profile: 0 is auto, 1 is A2dp, 2 is HID\n"));
        XMTK_SRV_DBG(("mac_addr:  xx-xx-xx-xx-xx-xx \n"));
        return FALSE;
    }
    XMTK_SRV_DBG(("target remote addr = %s \n",pu8MacAddr));
      /*Auto profiling*/
    if(*pu32Profile & XMTK_DEV_CNCT_PROF_A2DP)
    {
        if(a_mtkapi_a2dp_disconnect((char *)pu8MacAddr)!=BT_SUCCESS)
        {
            XMTK_SRV_DBG(("a2dp disconnect fail \n"));
            return FALSE;
        }
    }
    if(*pu32Profile & XMTK_DEV_CNCT_PROF_HID)
    {
        if(a_mtkapi_hidh_disconnect((char *)pu8MacAddr)!=BT_SUCCESS)
        {
            XMTK_SRV_DBG(("HID disconnect fail \n"));
            return FALSE;
        }
    }
    if(*pu32Profile & XMTK_DEV_CNCT_PROF_GATT)
    {
#ifdef MTK_MULTI_CLIENT_GATT_SUPPORT
        if(a_mtkapi_bt_multi_gattc_close(g_mtkdeviceList.gattClientIf,(char *)pu8MacAddr, g_mtkdeviceList.gattConnectionInfo.conn_id) != BT_SUCCESS)
#else
        if(a_mtkapi_bt_gattc_close(g_mtkdeviceList.gattClientIf,(char *)pu8MacAddr, g_mtkdeviceList.gattConnectionInfo.conn_id) != BT_SUCCESS)
#endif
        {
            XMTK_SRV_DBG(("GATT client disconnect fail"));
            return FALSE;
        }
        memset_s(&g_mtkdeviceList.gattConnectionInfo,sizeof(BT_GATTC_CONNECT_RST_T), 0, sizeof(BT_GATTC_CONNECT_RST_T));
        g_mtkdeviceList.btryHandle = -1;
        g_mtkdeviceList.btryPrcnt = 0;
    }
    else
    {
        XMTK_SRV_DBG(("Please enter correct profile\n"));
        return FALSE;
    }
    return TRUE;
}

int32_t xmtk_bluetooth_GetBatteryLevel(char *pu8MacAddr,uint8_t *val)
{
    int auth_req = 0;
    int ret = -1;
    int32_t strcmp_rslt = 0;
    *val = 0;
    do
    {
        if(g_mtkdeviceList.btryHandle == -1)
        {
            XMTK_SRV_DBG(("xmtk_bluetooth_GetBatteryLevel::Invalid BatterHandle!!!!\n"));
            break;
        }
        strcmp_s(pu8MacAddr,MAX_BDADDR_LEN,g_mtkdeviceList.gattConnectionInfo.btaddr,&strcmp_rslt);
        if(strcmp_rslt == 0)
        {
            *val = (uint8_t)g_mtkdeviceList.btryPrcnt;
            ret = 0;
        }
        XMTK_SRV_DBG(("xmtk_bluetooth_GetBatteryLevel::  RET = %d for dev{%s},btry_percentage=%d \n", ret,pu8MacAddr,*val));
    }while(0);
    return ret;
}
