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
*  Task/Module Name    :  Uapi Interface APIs                                 *
*  File Name           :  xuapi_sdk_srv.c                                     *
*  Author              :  Suman Pal                                           *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This file implements UAPI library APIs              *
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
#include "xbtipc.h"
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


#include "bt_rcu_server_if.h"
#include "xuapi_sdk_srv.h"


#define UAPI_OTA_UPGRD_NOTIFY_PERCENTAGE_STEP 10
#define UAPIHDR_UAPIOPTION_OFFSET 0
#define UAPIHDR_SEQNUM_OFFSET 1
#define UAPIHDR_APPID_OFFSET 2
#define UAPIHDR_OPPCODE_OFFSET 3
#define UAPI_MAX_DATA_PKT_SIZE 1024
#ifndef UAPI_SET_PKT_INTERVAL
/*Set pkt delay kept as 0 ms, UEI has provided UAPI_ota_setPacketDelay to set accordingly.
   This is adjusted to 0 msec as the OTA packet delay is not required*/
#define UAPI_SET_PKT_INTERVAL     (0)
#endif

static BT_UAPI_DAVICE_DATA f_uapiDev = {0};
UAPIDataPkt gRCUdataPkt = {0};
uint8_t gRCUdata[UAPI_MAX_DATA_PKT_SIZE] = {0};
OS_EVENT *BT_UAPI_EV_QUEUE = NULL;
static void *f_bt_uapi_queue[BT_UAPI_QUEUE_SIZE];

#ifdef XBT_DEBUG
#define BTUAPI_SRV_DBG(params) printf("<%s %d>",__FILE__, __LINE__); printf params; printf("\n ");fflush(stdout);
#else
#define BTUAPI_SRV_DBG(params)
#endif

static void uapi_callback_config_param(void* data);
static void uapi_callback_ota( void* data);
static INT16 uapi_callback_send_interface(UAPIDataPkt * pkt);

static void _xuapi_server_rcu_ota_receive_client_request(uint32_t msg_id,uint8_t *pl,uint32_t pl_sz,IPCUtil_Message *ret_msg);
static void _xuapi_server_rcu_ota_handle_register_device(uint8_t *pl,uint32_t pl_sz,IPCUtil_Message *ret_msg);
static void _xuapi_server_rcu_ota_handle_unregister_device(uint8_t *pl,uint32_t pl_sz,IPCUtil_Message *ret_msg);
static void _xuapi_server_rcu_ota_handle_device_data(uint8_t *pl,uint32_t pl_sz,IPCUtil_Message *ret_msg);
static void _xuapi_server_rcu_ota_handle_get_device_version(uint8_t *pl,uint32_t pl_sz,IPCUtil_Message *ret_msg);
static void _xuapi_server_rcu_ota_handle_get_file_image_version(uint8_t *pl,uint32_t pl_sz,IPCUtil_Message *ret_msg);
static void _xuapi_server_rcu_ota_handle_start_upgrade(uint8_t *pl,uint32_t pl_sz,IPCUtil_Message *ret_msg);
static void _xuapi_server_rcu_ota_handle_stop_upgrade(uint8_t *pl,uint32_t pl_sz,IPCUtil_Message *ret_msg);
static void _xuapi_server_rcu_ota_send_version_info(void);
static void _xuapi_server_rcu_ota_send_upgrade_status(BT_UAPI_RCU_PROC_UPGRD_EVT_PROGRESS status);
static void _xuapi_server_rcu_ota_send_uapi_cleanup_request(void);
static void xuapi_server_rcu_ota_init_uapi(void);
static STATUS xuapi_server_rcu_ota_device_unregister(char *addr);
static STATUS xuapi_server_rcu_ota_device_register(char *addr);
static STATUS xuapi_server_rcu_ota_cancel_upgrade(char *addr);
static STATUS xuapi_server_rcu_ota_start_upgrade(char* addr, char* ota_filename,uint8_t forecedUpdate);
static STATUS xuapi_server_rcu_ota_start_upgrade_in_background(char* addr, char* ota_filename, uint8_t forecedUpdate);
static void xuapi_server_rcu_ota_process_uapi_data(uint8_t *data, uint32_t length);
static void xuapi_server_rcu_ota_task(void *arg);


static bt_server_rcu_ota_ops_t f_bt_rcu_upgrd =
{
    .ota_rcv_client_req = _xuapi_server_rcu_ota_receive_client_request
};

/*******************************************************************************
 *  Function Name : bt_server_rcu_ota_init
 *  Description   : Register the interface with RCU Process
 *  Parameters    : [IN] none
 *                  [OUT] RCU_UPGRADE_OP **op
 *  Returns       : STATUS
 ******************************************************************************/
int32_t bt_server_rcu_ota_init(bt_server_rcu_ota_ops_t **ppst_rcu_ota_ops)
{
    if(!ppst_rcu_ota_ops)
    {
        return -1;
    }
    *ppst_rcu_ota_ops = &f_bt_rcu_upgrd;
    xuapi_server_rcu_ota_init_uapi();
    return 0;
}

/*******************************************************************************
 *  Function Name : uapi_callback_config_param
 *  Description   : UAPI Registration Callback to get device configuration info
 *  Parameters    : [IN] None
 *                  [OUT] data
 *  Returns       : void
 ******************************************************************************/
static void uapi_callback_config_param(void* data)
{
    UAPI_config_rxed_param_list_t *pParamList = (UAPI_config_rxed_param_list_t *)data;
    UAPI_RemoteID_t remoteId = pParamList->remoteId;
    UINT8 appId = pParamList->appId;
    UAPI_core_config_param_data_t param = {0};
    uapi_status_t apiStatus = 0xFF;
    BT_UAPI_EVENT_START_OTA_PLD pld = {0};
    int loop = 0;
    UAPI_ota_config_param_data_t otaParam;

    BTUAPI_SRV_DBG(("uapi_callback_config_param: appId: {0x%x} remoteId: {0x%x} num_param: {%d}", appId, remoteId, pParamList->num));
    if((appId == UAPIFeatureIDGeneralServices) || (appId == UAPIFeatureIDOTA))
    {
        for(loop = 0; loop < pParamList->num; loop ++)
        {
            BTUAPI_SRV_DBG(("uapi_callback_config_param: param: {%d} at: {%d}", pParamList->list[loop], loop));
            if(pParamList->list[loop] == UAPI_CORE_PARAM_ID_PRODUCTINFO)
            {
                apiStatus = UAPI_GetRxedConfigData(remoteId, appId, UAPI_CORE_PARAM_ID_PRODUCTINFO, (void *)&param.prodInfo);
                if(apiStatus == UAPI_SUCCESS)
                {
                    do
                    {
                        UAPI_rcu_product_info_t *pProdInfo = (UAPI_rcu_product_info_t *) param.prodInfo;
                        BTUAPI_SRV_DBG(("RCU Version :: prodID = {0x%x},MajV = {0x%x} MinV = {0x%x}",
                                        pProdInfo->ver.productId,pProdInfo->ver.major,pProdInfo->ver.minor));
                        f_uapiDev.ver_rcu.prod_id = pProdInfo->ver.productId;
                        f_uapiDev.ver_rcu.majV = pProdInfo->ver.major;
                        f_uapiDev.ver_rcu.minV = pProdInfo->ver.minor;
                        _xuapi_server_rcu_ota_send_version_info();
                    }while(0);
                }
                else
                {
                     BTUAPI_SRV_DBG(("UAPI_GetRxedConfigData failed"));
                     _xuapi_server_rcu_ota_send_uapi_cleanup_request();
                }
            }
            if(pParamList->list[loop] == UAPI_OTA_PARAM_ID_BKGD_MODE)
            {
                if(UAPI_GetRxedConfigData(pParamList->remoteId, pParamList->appId, UAPI_OTA_PARAM_ID_BKGD_MODE , &otaParam.bkgdMode) == UAPI_SUCCESS)
                {
                    BTUAPI_SRV_DBG(("uapi_callback_config_param BKGD Mode=%d\n",otaParam.bkgdMode));
                    if(otaParam.bkgdMode == TRUE)
                    {
                        strcpy_s(pld.addr,XBT_DEVICE_ADDRESS_LENGTH,f_uapiDev.addr);
                        strcpy_s(pld.ota_file_name,XBT_RCU_SOFTWARE_FILE_NAME_LENGTH,f_uapiDev.ota_file_name);
                        pld.forecedUpdate = TRUE;
                        if (OSQEasyPost(
                                &pld,
                                (UBYTE)sizeof(BT_UAPI_EVENT_START_OTA_PLD),
                                BT_UAPI_EV_QUEUE,
                                (UBYTE)0xFF,
                                (UBYTE)0xFF,
                                (ULONG)BT_UAPI_EVENT_START_OTA_BG) != OS_NO_ERR)
                        {
                            BTUAPI_SRV_DBG(("Failed to post BT_UAPI_EVENT_START_OTA_BG"));
                            break;
                        }
                        f_uapiDev.bgMode = TRUE;
                    }
                    else
                    {
                        _xuapi_server_rcu_ota_send_uapi_cleanup_request();
                    }
                }
            }
        }
    }
    return;
}

/*******************************************************************************
 *  Function Name : uapi_callback_ota
 *  Description   : UAPI Registration Callback to get s/w upgrade status
 *  Parameters    : [IN] UAPIFeatureData_t
 *                  [OUT] None
 *  Returns       : void
 ******************************************************************************/
static void uapi_callback_ota(void* data)
{
    UAPIFeatureData_t *feature = (UAPIFeatureData_t *)data;
    UAPI_RemoteID_t remoteId = 0;
    UAPI_OTAStatus_t *otaData = NULL;
    char swVerStr[64];
    UINT32 swVersion;
    static UINT32 cnt = 0; //counter used to control the percentage display
    UINT8 percent=0xff;
    BT_UAPI_EVENT_ACTIVATION_REQ_PLD activation_pld = {0};
    BT_UAPI_RCU_PROC_UPGRD_EVT_PROGRESS status_pld = {0};
    if(feature != NULL)
    {
        remoteId = feature->remoteId;
        if(remoteId != BT_UAPI_DEVICE_ID_INVALID)
        {
            otaData = (UAPI_OTAStatus_t  *)feature->featureData;
            if(otaData != NULL)
            {
                strcpy_s(status_pld.addr,XBT_DEVICE_ADDRESS_LENGTH,f_uapiDev.addr);
                BTUAPI_SRV_DBG(("uapi_callback_ota: remoteId: {0x%x} otaData->status: {0x%x}",
                                    remoteId, otaData->status));
                switch(otaData->status)
                {
                    case OTA_UPGRADE_COMPLETE:
                        swVersion = (otaData->swVersion[3]<<24)|(otaData->swVersion[2]<<16)|
                             (otaData->swVersion[1]<<8)|(otaData->swVersion[0]);
                        sprintf(swVerStr,"%02x%02x.%x.%x",
                            ((swVersion >>0 )&0xFF),
                            ((swVersion >>8 )&0xFF),
                            ((swVersion >>16)&0xFF),
                            ((swVersion >>24)&0xFF));
                        percent = 100;
                        if(f_uapiDev.bgMode == FALSE)
                        {
                            status_pld.status = OTA_UPGRADE_COMPLETE;
                            status_pld.prog_percent = 100;
                            status_pld.new_fw_ver.prod_id = ((otaData->swVersion[1]<<8)|(otaData->swVersion[0]));
                            status_pld.new_fw_ver.majV = otaData->swVersion[2];
                            status_pld.new_fw_ver.minV = otaData->swVersion[3];
                            BTUAPI_SRV_DBG(("uapi_callback_ota::COMPLETED::prod_id={%d},majV={%d},minV={%d}",
                                status_pld.new_fw_ver.prod_id,status_pld.new_fw_ver.majV,status_pld.new_fw_ver.minV));
                            _xuapi_server_rcu_ota_send_upgrade_status(status_pld);

                            /**
                             * Store the updated version info after successful OTA update.
                             * RCU version information were fetched from uapi_callback_config_param when
                             * UAPI_CORE_PARAM_ID_PRODUCTINFO received. This callback comes on bootup
                             * as well as on RCU OTA upgrade. After RCU OTA upgrade success, we were not receiving
                             * uapi_callback_config_param callback randomly and STB shows older version
                             * eventhough RCU OTA upgrade is success (remote continued to work).
                             * So caching the new version. Version will be updated from
                             * uapi_callback_config_param also once available.
                             */
                            f_uapiDev.ver_rcu.prod_id = status_pld.new_fw_ver.prod_id;
                            f_uapiDev.ver_rcu.majV = status_pld.new_fw_ver.majV;
                            f_uapiDev.ver_rcu.minV = status_pld.new_fw_ver.minV;

                            _xuapi_server_rcu_ota_send_uapi_cleanup_request();
                        }
                        else
                        {
                            strcpy_s(activation_pld.addr,XBT_DEVICE_ADDRESS_LENGTH,f_uapiDev.addr);
                            activation_pld.act_req = UAPI_OTA_ACTIVATE_ACTION_ACCEPT;
                            activation_pld.new_fw_ver.prod_id = ((otaData->swVersion[1]<<8)|(otaData->swVersion[0]));
                            activation_pld.new_fw_ver.majV = otaData->swVersion[2];
                            activation_pld.new_fw_ver.minV = otaData->swVersion[3];
                            BTUAPI_SRV_DBG(("Sending UAPI_OTA_ACTIVATE_ACTION_ACCEPT"));
                            if (OSQEasyPost(
                                    &activation_pld,
                                    (UBYTE)sizeof(BT_UAPI_EVENT_ACTIVATION_REQ_PLD),
                                    BT_UAPI_EV_QUEUE,
                                    (UBYTE)0xFF,
                                    (UBYTE)0xFF,
                                    (ULONG)BT_UAPI_EVENT_ACTIVATION_REQ) != OS_NO_ERR)
                            {
                                BTUAPI_SRV_DBG(("Failed to post BT_UAPI_EVENT_ACTIVATION_REQ"));
                            }
                        }
                        break;
                    case OTA_UPGRADE_STARTED:
                        cnt = 0;
                        percent = 0;
                        status_pld.status = OTA_UPGRADE_STARTED;
                        status_pld.prog_percent = 0;
                        status_pld.new_fw_ver.prod_id = 0;
                        status_pld.new_fw_ver.majV = 0;
                        status_pld.new_fw_ver.minV = 0;
                        _xuapi_server_rcu_ota_send_upgrade_status(status_pld);
                        break;
                    case OTA_UPGRADE_IN_PROGRESS:
                        if (cnt % UAPI_OTA_UPGRD_NOTIFY_PERCENTAGE_STEP == 0 || percent==100 )
                        {
                            cnt = 0;
                            percent = (UINT8)(otaData->current_byte*100/otaData->total_bytes);
                            if (percent<=100)
                            {
                                BTUAPI_SRV_DBG(("OTA_UPGRADE_IN_PROGRESS {Percent=%d}",percent));
                                status_pld.status = OTA_UPGRADE_IN_PROGRESS;
                                status_pld.prog_percent = percent;
                                status_pld.new_fw_ver.prod_id = 0;
                                status_pld.new_fw_ver.majV = 0;
                                status_pld.new_fw_ver.minV = 0;
                                _xuapi_server_rcu_ota_send_upgrade_status(status_pld);
                            }
                        }
                        cnt++;
                        break;
                    case OTA_UPGRADE_CANCELLED:
                    case OTA_UPGRADE_FAILED:
                    case OTA_UPGRADE_TIMEDOUT:
                    case OTA_UPGRADE_FAILED_LOW_BATTERY:
                    case OTA_UPGRADE_ACTIVATE_REQ_FAILED:
                        percent = 0;
                        status_pld.status = otaData->status;
                        if(status_pld.status == OTA_UPGRADE_FAILED)
                        {
                            /*In this callback if notification is received as
                            Failed, need to consider the same as time out*/
                            status_pld.status = OTA_UPGRADE_TIMEDOUT;
                        }
                        status_pld.prog_percent = percent;
                        status_pld.new_fw_ver.prod_id = 0;
                        status_pld.new_fw_ver.majV = 0;
                        status_pld.new_fw_ver.minV = 0;
                        _xuapi_server_rcu_ota_send_upgrade_status(status_pld);
                        _xuapi_server_rcu_ota_send_uapi_cleanup_request();
                        break;
                    case OTA_UPGRADE_FORCED:
                        break;
                    default:
                        break;
                }
            }
        }
    }
}

/*******************************************************************************
 *  Function Name : uapi_callback_send_interface
 *  Description   : UAPI Registration Callback to get uapi library data and
 *                  send to the client for writing into the device
 *  Parameters    : [IN] None
 *                  [OUT] pkt
 *  Returns       : void
 ******************************************************************************/
static INT16 uapi_callback_send_interface(UAPIDataPkt * pkt)
{
    uint8_t size = 0;
    INT32 hdrLen = sizeof(UAPIHdr_t);

    BT_UAPI_RCU_PROC_UPGRD_EVT_DEVICE_DATA_PLD uapi_pkt_pld = {0};
    IPCUtil_Message msg = {0};
    uint32_t msg_len = 0;
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    SYSTEM_STATUS ret=IPC_SERVER_STATUS_ERROR;

    if((pkt->remoteId != BT_UAPI_DEVICE_ID_INVALID) && (pkt->remoteId == f_uapiDev.rid))
    {
        msg_len += (uint32_t)sizeof(uapi_pkt_pld);
        IPCUtil_AllocateMessage(&msg, msg_len, 0);

        uapi_pkt_pld.read_buff[size] = pkt->dataLength + hdrLen;
        size++;
        memcpy_s(uapi_pkt_pld.read_buff+size,BT_UAPI_MAX_BUFF_LEN,&(pkt->uapiHdr), hdrLen);
        size+=hdrLen;
        memcpy_s(uapi_pkt_pld.read_buff+size, BT_UAPI_MAX_BUFF_LEN,pkt->data, pkt->dataLength);
        size += pkt->dataLength;
        uapi_pkt_pld.buff_length = size;
        strcpy_s(uapi_pkt_pld.addr,XBT_DEVICE_ADDRESS_LENGTH,f_uapiDev.addr);

        stat = IPCUtil_SerializeData(&msg,(uint8_t *)&uapi_pkt_pld,(uint16_t)sizeof(uapi_pkt_pld));
        if (SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = BT_SERVER_TO_CLIENT_RCU_OTA_WRITE_DATA_PKT;
            ret = APISendBTServerMsgToClient(&msg,IPC_MSG_TYPE_ASYNC);
            if(ret == IPC_SERVER_STATUS_ERROR)
            {
                BTUAPI_SRV_DBG(("Failed to send RCU_PROC_UPGRD_EVT_OUT_WRITE_DATA_PKT"));
                _xuapi_server_rcu_ota_send_uapi_cleanup_request();
            }
        }
        IPCUtil_FreeMessage(&msg);
    }
    return UAPI_SUCCESS;
}


/*******************************************************************************
 *  Function Name : _xuapi_server_rcu_ota_receive_client_request
 *  Description   : Handle UAPI client API Request
 *  Parameters    : [IN] msg_id,pl , pl_sz
 *                  [OUT] ret_msg
 *  Returns       : void
 ******************************************************************************/
static void _xuapi_server_rcu_ota_receive_client_request(uint32_t msg_id,uint8_t *pl,uint32_t pl_sz,IPCUtil_Message *ret_msg)
{
    switch(msg_id)
    {
        case BT_CLIENT_TO_SERVER_IPC_RCU_GET_CURRENT_VERSION:
            _xuapi_server_rcu_ota_handle_get_device_version(pl,pl_sz,ret_msg);
            break;
        case BT_CLIENT_TO_SERVER_IPC_RCU_GET_OTA_IMAGE_VERSION:
            _xuapi_server_rcu_ota_handle_get_file_image_version(pl,pl_sz,ret_msg);
            break;
        case BT_CLIENT_TO_SERVER_IPC_RCU_INIT_SERVICE:
            _xuapi_server_rcu_ota_handle_start_upgrade(pl,pl_sz,ret_msg);
            break;
        case BT_CLIENT_TO_SERVER_IPC_RCU_CLOSE_SESSION:
            _xuapi_server_rcu_ota_handle_unregister_device(pl,pl_sz,ret_msg);
            break;
        case BT_CLIENT_TO_SERVER_IPC_RCU_DEVICE_DATA_AVAILABLE:
            _xuapi_server_rcu_ota_handle_device_data(pl,pl_sz,ret_msg);
            break;
        case BT_CLIENT_TO_SERVER_IPC_RCU_REGISTER_DEVICE:
            _xuapi_server_rcu_ota_handle_register_device(pl,pl_sz,ret_msg);
            break;
        case BT_CLIENT_TO_SERVER_IPC_RCU_OTA_STOP:
            _xuapi_server_rcu_ota_handle_stop_upgrade(pl,pl_sz,ret_msg);
            break;
        default:
            break;
    }
}

/*******************************************************************************
 *  Function Name : _xuapi_server_rcu_ota_handle_register_device
 *  Description   : Handling Registration Request for UAPI device
 *  Parameters    : [IN] pl , pl_sz
 *                  [OUT] ret_msg
 *  Returns       : void
 ******************************************************************************/
static void _xuapi_server_rcu_ota_handle_register_device(uint8_t *pl,uint32_t pl_sz,IPCUtil_Message *ret_msg)
{
    uint32_t msg_len = 0;
    SYSTEM_STATUS sys_status = SERIALIZE_FAILURE;
    int32_t api_status = OK;
    char addr[XBT_DEVICE_ADDRESS_LENGTH];
    BT_UAPI_EVENT_REGISTER_DEV_PLD pld = {0};
    do
    {
        msg_len = (uint32_t)IPCUtil_SizeofUint32();
        msg_len += (uint32_t)IPCUtil_SizeofInt32();

        IPCUtil_AllocateMessage(ret_msg, msg_len, 0);

        pl = (uint8_t *)IPCUtil_DeSerializeString(pl,addr);

        strcpy_s(pld.addr,XBT_DEVICE_ADDRESS_LENGTH,addr);
        if (OSQEasyPost(
                            &pld,
                            (UBYTE)sizeof(BT_UAPI_EVENT_REGISTER_DEV_PLD),
                            BT_UAPI_EV_QUEUE,
                            (UBYTE)0xFF,
                            (UBYTE)0xFF,
                            (ULONG)BT_UAPI_EVENT_REGISTER_DEV) != OS_NO_ERR)
        {
            BTUAPI_SRV_DBG(("Failed to post BT_UAPI_EVENT_REGISTER_UUID"));
            api_status = NOT_OK;
            break;
        }
    }while(0);
    sys_status = IPCUtil_SerializeUint32(ret_msg, 0);
    sys_status |= IPCUtil_SerializeInt32(ret_msg,api_status);
    if(SERIALIZE_OK == sys_status)
    {
        BTUAPI_SRV_DBG(("_xuapi_server_rcu_ota_handle_register_device: SERIALIZE_OK"));
    }
    return;
}

/*******************************************************************************
 *  Function Name : _xuapi_server_rcu_ota_handle_unregister_device
 *  Description   : Handling Un-Registration Request for UAPI device
 *  Parameters    : [IN] pl , pl_sz
 *                  [OUT] ret_msg
 *  Returns       : void
 ******************************************************************************/
static void _xuapi_server_rcu_ota_handle_unregister_device(uint8_t *pl,uint32_t pl_sz,IPCUtil_Message *ret_msg)
{
    uint32_t msg_len = 0;
    SYSTEM_STATUS sys_status = SERIALIZE_FAILURE;
    int32_t api_status = OK;
    char addr[XBT_DEVICE_ADDRESS_LENGTH];
    BT_UAPI_EVENT_REGISTER_DEV_PLD pld = {0};
    int32_t str_cmp_result = 0;

    do
    {
        msg_len = (uint32_t)IPCUtil_SizeofUint32();
        msg_len += (uint32_t)IPCUtil_SizeofInt32();

        IPCUtil_AllocateMessage(ret_msg, msg_len, 0);

        pl = (uint8_t *)IPCUtil_DeSerializeString(pl,addr);
        strcmp_s(addr,XBT_DEVICE_ADDRESS_LENGTH,f_uapiDev.addr,&str_cmp_result);
        if(str_cmp_result)
        {
            api_status = NOT_OK;
            BTUAPI_SRV_DBG(("_xuapi_server_rcu_ota_handle_unregister_device::Invalid dev address"));
            break;
        }

        strcpy_s(pld.addr,XBT_DEVICE_ADDRESS_LENGTH,addr);
        if (OSQEasyPost(
                        &pld,
                        (UBYTE)sizeof(BT_UAPI_EVENT_REGISTER_DEV_PLD),
                        BT_UAPI_EV_QUEUE,
                        (UBYTE)0xFF,
                        (UBYTE)0xFF,
                        (ULONG)BT_UAPI_EVENT_UNREGISTER_DEV) != OS_NO_ERR)
        {
            BTUAPI_SRV_DBG(("Failed to post BT_UAPI_EVENT_UNREGISTER_DEV"));
            api_status = NOT_OK;
            break;
        }
    }while(0);
    sys_status = IPCUtil_SerializeUint32(ret_msg, 0);
    sys_status |= IPCUtil_SerializeInt32(ret_msg,api_status);
    if(SERIALIZE_OK == sys_status)
    {
        BTUAPI_SRV_DBG(("_xuapi_server_rcu_ota_handle_unregister_device: SERIALIZE_OK"));
    }
    return;
}

/*******************************************************************************
 *  Function Name : _xuapi_server_rcu_ota_handle_stop_upgrade
 *  Description   : Handling Cancel request for OTA upgrade session
 *  Parameters    : [IN] pl , pl_sz
 *                  [OUT] ret_msg
 *  Returns       : void
 ******************************************************************************/
static void _xuapi_server_rcu_ota_handle_stop_upgrade(uint8_t *pl,uint32_t pl_sz,IPCUtil_Message *ret_msg)
{
    uint32_t msg_len = 0;
    SYSTEM_STATUS sys_status = SERIALIZE_FAILURE;
    int32_t api_status = OK;
    char addr[XBT_DEVICE_ADDRESS_LENGTH];
    BT_UAPI_EVENT_REGISTER_DEV_PLD pld = {0};
    int32_t str_cmp_result = 0;

    do
    {
        msg_len = (uint32_t)IPCUtil_SizeofUint32();
        msg_len += (uint32_t)IPCUtil_SizeofInt32();

        IPCUtil_AllocateMessage(ret_msg, msg_len, 0);

        pl = (uint8_t *)IPCUtil_DeSerializeString(pl,addr);
        strcmp_s(addr,XBT_DEVICE_ADDRESS_LENGTH,f_uapiDev.addr,&str_cmp_result);
        if(str_cmp_result)
        {
            api_status = NOT_OK;
            BTUAPI_SRV_DBG(("_xuapi_server_rcu_ota_handle_stop_upgrade::Invalid dev address"));
            break;
        }

        strcpy_s(pld.addr,XBT_DEVICE_ADDRESS_LENGTH,addr);
        if (OSQEasyPost(
                        &pld,
                        (UBYTE)sizeof(BT_UAPI_EVENT_REGISTER_DEV_PLD),
                        BT_UAPI_EV_QUEUE,
                        (UBYTE)0xFF,
                        (UBYTE)0xFF,
                        (ULONG)BT_UAPI_EVENT_CANCEL_OTA) != OS_NO_ERR)
        {
            BTUAPI_SRV_DBG(("Failed to post BT_UAPI_EVENT_UNREGISTER_DEV"));
            api_status = NOT_OK;
            break;
        }
    }while(0);
    sys_status = IPCUtil_SerializeUint32(ret_msg, 0);
    sys_status |= IPCUtil_SerializeInt32(ret_msg,api_status);
    if(SERIALIZE_OK == sys_status)
    {
        BTUAPI_SRV_DBG(("_xuapi_server_rcu_ota_handle_stop_upgrade: SERIALIZE_OK"));
    }
    return;
}

/*******************************************************************************
 *  Function Name : _xuapi_server_rcu_ota_handle_device_data
 *  Description   : Handling of UAPI Device Data
 *  Parameters    : [IN] pl , pl_sz
 *                  [OUT] ret_msg
 *  Returns       : void
 ******************************************************************************/
static void _xuapi_server_rcu_ota_handle_device_data(uint8_t *pl,uint32_t pl_sz,IPCUtil_Message *ret_msg)
{
    uint32_t msg_len = 0;
    SYSTEM_STATUS sys_status = SERIALIZE_FAILURE;
    int32_t api_status = OK;
    BT_UAPI_RCU_PROC_UPGRD_EVT_DEVICE_DATA_PLD pld_dev_data={0};
    BT_UAPI_EVENT_DEVICE_DATA_PLD pld = {0};
    int32_t str_cmp_result = 0;

    do
    {
        msg_len = (uint32_t)IPCUtil_SizeofUint32();
        msg_len += (uint32_t)IPCUtil_SizeofInt32();

        IPCUtil_AllocateMessage(ret_msg, msg_len, 0);

        pl = (uint8_t *)IPCUtil_DeSerializeData(pl,(uint8_t *)&pld_dev_data,sizeof(pld_dev_data));
        strcmp_s(pld_dev_data.addr,XBT_DEVICE_ADDRESS_LENGTH,f_uapiDev.addr,&str_cmp_result);
        if(str_cmp_result)
        {
           api_status = NOT_OK;
           BTUAPI_SRV_DBG(("Invalid dev address"));
           break;
        }
        pld.buff_length = pld_dev_data.buff_length;
        memcpy_s(pld.read_buff,BT_UAPI_MAX_BUFF_LEN,pld_dev_data.read_buff,pld_dev_data.buff_length);
        if (OSQEasyPost(
            &pld,
            (UBYTE)sizeof(BT_UAPI_EVENT_DEVICE_DATA_PLD),
            BT_UAPI_EV_QUEUE,
            (UBYTE)0xFF,
            (UBYTE)0xFF,
            (ULONG)BT_UAPI_EVENT_DEVICE_DATA) != OS_NO_ERR)
        {
            BTUAPI_SRV_DBG(("Failed to post BT_UAPI_EVENT_DEVICE_DATA"));
            api_status = NOT_OK;
        }
    }while(0);
    sys_status = IPCUtil_SerializeUint32(ret_msg, 0);
    sys_status |= IPCUtil_SerializeInt32(ret_msg,api_status);
    if(SERIALIZE_OK != sys_status)
    {
        BTUAPI_SRV_DBG(("_xuapi_server_rcu_ota_handle_device_data: SERIALIZE_FAILED"));
    }
    return;
}

/*******************************************************************************
 *  Function Name : xuapi_server_rcu_ota_handle_receive_get_device_version
 *  Description   : Provide RCU Version to Client
 *  Parameters    : [IN] pl , pl_sz
 *                  [OUT] ret_msg
 *  Returns       : void
 ******************************************************************************/
static void _xuapi_server_rcu_ota_handle_get_device_version(uint8_t *pl,uint32_t pl_sz,IPCUtil_Message *ret_msg)
{
    uint32_t msg_len = 0;
    SYSTEM_STATUS sys_status = SERIALIZE_FAILURE;
    int32_t api_status = OK;
    char addr[XBT_DEVICE_ADDRESS_LENGTH];
    BT_UAPI_VINFO rcu_ver = {0};
    int32_t str_cmp_result = 0;

    BTUAPI_SRV_DBG(("_xuapi_server_rcu_ota_handle_get_device_version: "));

    do
    {
        msg_len = (uint32_t)IPCUtil_SizeofUint32();
        msg_len += (uint32_t)IPCUtil_SizeofInt32();
        msg_len += (uint32_t)(sizeof(BT_UAPI_VINFO));
        IPCUtil_AllocateMessage(ret_msg, msg_len, 0);

        pl = (uint8_t *)IPCUtil_DeSerializeString(pl,addr);
        strcmp_s(addr,XBT_DEVICE_ADDRESS_LENGTH,f_uapiDev.addr,&str_cmp_result);

        BTUAPI_SRV_DBG(("_xuapi_server_rcu_ota_handle_get_device_version: str_cmp_result:{%d} "
                "f_uapiDev.addr:{%s} addr:{%s} f_uapiDev.ver_rcu.prod_id:{%d}",
                str_cmp_result, f_uapiDev.addr, addr, f_uapiDev.ver_rcu.prod_id));
        if(str_cmp_result || f_uapiDev.addr[0] == '\0' || f_uapiDev.ver_rcu.prod_id == 0)
        {
            api_status = NOT_OK;
            BTUAPI_SRV_DBG(("xuapi_server_rcu_ota_handle_receive_get_device_version::Invalid dev address"));
        }
        else
        {
            rcu_ver.prod_id = f_uapiDev.ver_rcu.prod_id;
            rcu_ver.majV = f_uapiDev.ver_rcu.majV;
            rcu_ver.minV = f_uapiDev.ver_rcu.minV;
            api_status = OK;
        }
        sys_status = IPCUtil_SerializeUint32(ret_msg, 0);
        sys_status |= IPCUtil_SerializeInt32(ret_msg,api_status);
        sys_status |= IPCUtil_SerializeData(ret_msg,(uint8_t *) &rcu_ver,sizeof(rcu_ver));
        if(SERIALIZE_OK != sys_status)
        {
            BTUAPI_SRV_DBG(("xuapi_server_rcu_ota_handle_receive_get_device_version: SERIALIZE_NOT_OK"));
            api_status = NOT_OK;
            break;
        }
    }while(0);
}

/*******************************************************************************
 *  Function Name : _xuapi_server_rcu_ota_handle_get_file_image_version
 *  Description   : Provide OTA Version to Client
 *  Parameters    : [IN] pl , pl_sz
 *                  [OUT] ret_msg
 *  Returns       : void
 ******************************************************************************/
static void _xuapi_server_rcu_ota_handle_get_file_image_version(uint8_t *pl,uint32_t pl_sz,IPCUtil_Message *ret_msg)
{
    uint32_t msg_len = 0;
    SYSTEM_STATUS sys_status = SERIALIZE_FAILURE;
    int32_t api_status = OK;
    char addr[XBT_DEVICE_ADDRESS_LENGTH];
    char ota_abslt_path[XBT_RCU_SOFTWARE_FILE_NAME_LENGTH] = {0};
    UAPI_ota_updateParams_t pInfo_t = {0};
    BT_UAPI_VINFO ota_ver = {0};
    int32_t str_cmp_result = 0;
    do
    {
        msg_len = (uint32_t)IPCUtil_SizeofUint32();
        msg_len += (uint32_t)IPCUtil_SizeofInt32();
        msg_len += (uint32_t)(sizeof(BT_UAPI_VINFO));
        IPCUtil_AllocateMessage(ret_msg, msg_len, 0);

        pl = (uint8_t *)IPCUtil_DeSerializeString(pl,addr);
        pl = (uint8_t *)IPCUtil_DeSerializeString(pl,ota_abslt_path);
        strcmp_s(addr,XBT_DEVICE_ADDRESS_LENGTH,f_uapiDev.addr,&str_cmp_result);
        if(str_cmp_result)
        {
            api_status = NOT_OK;
            BTUAPI_SRV_DBG(("_xuapi_server_rcu_ota_handle_get_file_image_version::Invalid dev address"));
        }
        else
        {
            if(UAPI_SUCCESS != UAPI_ota_GetFileInfo((INT8*)ota_abslt_path, &pInfo_t))
            {
                BTUAPI_SRV_DBG(("OTA File Info not Retrieved"));
                api_status = NOT_OK;
                break;
            }
            BTUAPI_SRV_DBG(("OTA File Version:: prodID = {0x%x},MajV = {0x%x} MinV = {0x%x}",
                                pInfo_t.ver.productId,pInfo_t.ver.major,pInfo_t.ver.minor));
            ota_ver.prod_id = pInfo_t.ver.productId;
            ota_ver.majV = pInfo_t.ver.major;
            ota_ver.minV = pInfo_t.ver.minor;
            api_status = OK;
        }
        sys_status = IPCUtil_SerializeUint32(ret_msg, 0);
        sys_status |= IPCUtil_SerializeInt32(ret_msg,api_status);
        sys_status |= IPCUtil_SerializeData(ret_msg,(uint8_t *) &ota_ver,sizeof(ota_ver));
        if(SERIALIZE_OK != sys_status)
        {
            BTUAPI_SRV_DBG(("_xuapi_server_rcu_ota_handle_get_file_image_version: SERIALIZE_NOT_OK"));
            api_status = NOT_OK;
            break;
        }
    }while(0);
}

/*******************************************************************************
 *  Function Name : _xuapi_server_rcu_ota_handle_start_upgrade
 *  Description   : Handle Request of Starting UAPI Device Upgrade
 *  Parameters    : [IN] pl , pl_sz
 *                  [OUT] ret_msg
 *  Returns       : void
 ******************************************************************************/
static void _xuapi_server_rcu_ota_handle_start_upgrade(uint8_t *pl,uint32_t pl_sz,IPCUtil_Message *ret_msg)
{
    uint32_t msg_len = 0;
    SYSTEM_STATUS sys_status = SERIALIZE_FAILURE;
    int32_t api_status = OK;
    BT_UAPI_RCU_PROC_UPGRD_EVT_IN_UPGRD_START pld_strt={0};
    BT_UAPI_EVENT_SET_BG_MODE_PLD pld_bg_mode = {0};
    BT_UAPI_EVENT_START_OTA_PLD pld_fg_mode = {0};
    int32_t str_cmp_result = 0;
    do
    {
        msg_len = (uint32_t)IPCUtil_SizeofUint32();
        msg_len += (uint32_t)IPCUtil_SizeofInt32();

        IPCUtil_AllocateMessage(ret_msg, msg_len, 0);

        pl = (uint8_t *)IPCUtil_DeSerializeData(pl,(uint8_t*)&pld_strt,sizeof(BT_UAPI_RCU_PROC_UPGRD_EVT_IN_UPGRD_START));
        strcmp_s(pld_strt.addr,XBT_DEVICE_ADDRESS_LENGTH,f_uapiDev.addr,&str_cmp_result);
        if(str_cmp_result)
        {
           api_status = NOT_OK;
           BTUAPI_SRV_DBG(("_xuapi_server_rcu_ota_handle_start_upgrade::Invalid dev address"));
           break;
        }
        if(pld_strt.isBkgMode)
        {
            strcpy_s(pld_bg_mode.addr,XBT_DEVICE_ADDRESS_LENGTH,pld_strt.addr);
            strcpy_s(pld_bg_mode.ota_file_name,XBT_RCU_SOFTWARE_FILE_NAME_LENGTH,pld_strt.ota_file_name);
            pld_bg_mode.useNVM = FALSE;
            pld_bg_mode.enableBG = TRUE;
            BTUAPI_SRV_DBG(("_xuapi_server_rcu_ota_handle_start_upgrade:: BG Mode Upgrade for RCU{%s} initiated",pld_strt.addr));
            if (OSQEasyPost(
                    &pld_bg_mode,
                    (UBYTE)sizeof(BT_UAPI_EVENT_SET_BG_MODE_PLD),
                    BT_UAPI_EV_QUEUE,
                    (UBYTE)0xFF,
                    (UBYTE)0xFF,
                    (ULONG)BT_UAPI_EVENT_SET_BG_MODE) != OS_NO_ERR)
            {
                BTUAPI_SRV_DBG(("Failed to post BT_UAPI_EVENT_SET_BG_MODE"));
                api_status = NOT_OK;
                break;
            }
        }
        else
        {
            strcpy_s(pld_fg_mode.addr,XBT_DEVICE_ADDRESS_LENGTH,pld_strt.addr);
            strcpy_s(pld_fg_mode.ota_file_name,XBT_RCU_SOFTWARE_FILE_NAME_LENGTH,pld_strt.ota_file_name);
            pld_fg_mode.forecedUpdate = TRUE;
            BTUAPI_SRV_DBG(("_xuapi_server_rcu_ota_handle_start_upgrade:: Send the Start OTA event in FG Mode for RCU{%s}",pld_strt.addr));
            if (OSQEasyPost(
                    &pld_fg_mode,
                    (UBYTE)sizeof(BT_UAPI_EVENT_START_OTA_PLD),
                    BT_UAPI_EV_QUEUE,
                    (UBYTE)0xFF,
                    (UBYTE)0xFF,
                    (ULONG)BT_UAPI_EVENT_START_OTA) != OS_NO_ERR)
            {
                BTUAPI_SRV_DBG(("Failed to post BT_UAPI_EVENT_START_OTA"));
                api_status = NOT_OK;
                break;
            }
        }
    }while(0);
    sys_status = IPCUtil_SerializeUint32(ret_msg, 0);
    sys_status |= IPCUtil_SerializeInt32(ret_msg,api_status);
    if(SERIALIZE_OK != sys_status)
    {
        BTUAPI_SRV_DBG(("xuapi_server_rcu_ota_is_upgrade_recommended: SERIALIZE_NOT_OK"));
    }
    return;
}
/*******************************************************************************
 *  Function Name : _xuapi_server_rcu_ota_send_version_info
 *  Description   : Notify version info to client
 *  Parameters    : [IN] None
 *                  [OUT] None
 *  Returns       : void
 ******************************************************************************/
static void _xuapi_server_rcu_ota_send_version_info(void)
{
    BT_UAPI_RCU_PROC_UPGRD_EVT_IN_VERSION_INFO ver_info_pld = {0};
    IPCUtil_Message msg = {0};
    uint32_t msg_len = 0;
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    SYSTEM_STATUS ret=IPC_SERVER_STATUS_ERROR;

    do
    {
        if(f_uapiDev.rid == BT_UAPI_DEVICE_ID_INVALID)
        {
            break;
        }
        memcpy_s(&ver_info_pld.rcuV,sizeof(BT_UAPI_VINFO),&f_uapiDev.ver_rcu,sizeof(BT_UAPI_VINFO));
        strcpy_s(ver_info_pld.addr,XBT_DEVICE_ADDRESS_LENGTH,f_uapiDev.addr);
        msg_len += (uint32_t)sizeof(ver_info_pld);
        IPCUtil_AllocateMessage(&msg, msg_len, 0);

        stat = IPCUtil_SerializeData(&msg,(uint8_t *)&ver_info_pld,(uint16_t)sizeof(ver_info_pld));
        if (SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = BT_SERVER_TO_CLIENT_RCU_OTA_VRSION_INFO_AVAILABLE;
            ret = APISendBTServerMsgToClient(&msg,IPC_MSG_TYPE_ASYNC);
            if(ret == IPC_SERVER_STATUS_ERROR)
            {
                BTUAPI_SRV_DBG(("Failed to send RCU_PROC_UPGRD_EVT_OUT_VER_INFO_AVAILABLE"));
                _xuapi_server_rcu_ota_send_uapi_cleanup_request();
            }
        }
        IPCUtil_FreeMessage(&msg);
    }while(0);
    return;
}

/*******************************************************************************
 *  Function Name : _xuapi_server_rcu_ota_send_upgrade_status
 *  Description   : Notify s/w upgrade status to client
 *  Parameters    : [IN] status
 *                  [OUT] None
 *  Returns       : void
 ******************************************************************************/
static void _xuapi_server_rcu_ota_send_upgrade_status(BT_UAPI_RCU_PROC_UPGRD_EVT_PROGRESS status)
{
    BT_UAPI_RCU_PROC_UPGRD_EVT_PROGRESS status_info_pld = {0};
    IPCUtil_Message msg = {0};
    uint32_t msg_len = 0;
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    SYSTEM_STATUS ret=IPC_SERVER_STATUS_ERROR;

    do
    {
        if(f_uapiDev.rid == BT_UAPI_DEVICE_ID_INVALID)
        {
            break;
        }
        strcpy_s(status.addr,XBT_DEVICE_ADDRESS_LENGTH,f_uapiDev.addr);
        BTUAPI_SRV_DBG(("_xuapi_server_rcu_ota_send_upgrade_status staus={%d}",status.status));
        memcpy_s(&status_info_pld,sizeof(BT_UAPI_RCU_PROC_UPGRD_EVT_PROGRESS),&status,sizeof(BT_UAPI_RCU_PROC_UPGRD_EVT_PROGRESS));
        msg_len += (uint32_t)sizeof(status_info_pld);
        IPCUtil_AllocateMessage(&msg, msg_len, 0);

        stat = IPCUtil_SerializeData(&msg,(uint8_t *)&status_info_pld,(uint16_t)sizeof(status_info_pld));
        if (SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = BT_SERVER_TO_CLIENT_RCU_OTA_UPGRADE_STATUS;
            ret = APISendBTServerMsgToClient(&msg,IPC_MSG_TYPE_ASYNC);
            if(ret == IPC_SERVER_STATUS_ERROR)
            {
                BTUAPI_SRV_DBG(("Failed to send RCU_PROC_UPGRD_EVT_OUT_UPGRADE_STATUS"));
            }
        }
        IPCUtil_FreeMessage(&msg);
    }while(0);
    return;
}
/*******************************************************************************
 *  Function Name : _xuapi_server_rcu_ota_send_uapi_cleanup_request
 *  Description   : Send the Cleanup event to client
 *  Parameters    : [IN] None
 *                  [OUT] None
 *  Returns       : void
 ******************************************************************************/
static void _xuapi_server_rcu_ota_send_uapi_cleanup_request()
{
    IPCUtil_Message msg = {0};
    uint32_t msg_len = 0;
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    SYSTEM_STATUS ret=IPC_SERVER_STATUS_ERROR;
    char addr[XBT_DEVICE_ADDRESS_LENGTH] = {0};
    do
    {
        if(f_uapiDev.rid == BT_UAPI_DEVICE_ID_INVALID)
        {
            break;
        }
        strcpy_s(addr,XBT_DEVICE_ADDRESS_LENGTH,f_uapiDev.addr);
        msg_len += XBT_DEVICE_ADDRESS_LENGTH;
        IPCUtil_AllocateMessage(&msg, msg_len, 0);

        stat = IPCUtil_SerializeString(&msg,(uint8_t *)addr);
        if (SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = BT_SERVER_TO_CLIENT_RCU_OTA_CLEANUP_RESOURCE;
            ret = APISendBTServerMsgToClient(&msg,IPC_MSG_TYPE_ASYNC);
            if(ret == IPC_SERVER_STATUS_ERROR)
            {
                BTUAPI_SRV_DBG(("Failed to send RCU_PROC_UPGRD_EVT_OUT_UPGRADE_CLEANUP"));
            }
        }
        IPCUtil_FreeMessage(&msg);
        xuapi_server_rcu_ota_device_unregister(addr);
    }while(0);
    return;
}
/*******************************************************************************
 *  Function Name : xuapi_server_rcu_ota_init_uapi
 *  Description   : Initialises the UAPI
 *  Parameters    : [IN] None
 *                  [OUT] None
 *  Returns       : void
 ******************************************************************************/
static void xuapi_server_rcu_ota_init_uapi(void)
{
    uapi_status_t uapi_status = UAPI_SUCCESS;
    pthread_t thread_id;
    UINT16 pkt_delay = UAPI_SET_PKT_INTERVAL;

    do
    {
        UAPI_Init();
        uapi_status = UAPI_RegisterCallback(UAPI_CONFIGURATION_NAME, uapi_callback_config_param);
        if(UAPI_SUCCESS != uapi_status)
        {
            BTUAPI_SRV_DBG(("UAPI_RegisterCallback{UAPI_CONFIGURATION_NAME} Error {0x%x}",uapi_status));
            break;
        }
        uapi_status = UAPI_RegisterCallback(UAPI_OTA_NAME, uapi_callback_ota);
        if(UAPI_SUCCESS != uapi_status)
        {
            BTUAPI_SRV_DBG(("UAPI_RegisterCallback{UAPI_OTA_NAME} Error {0x%x}",uapi_status));
            break;
        }
        f_uapiDev.addr[0] = '\0';
        f_uapiDev.rid = BT_UAPI_DEVICE_ID_INVALID;
        f_uapiDev.mtu = BT_UAPI_MTU_VAL;
        f_uapiDev.uapiNIF = BT_UAPI_NIF;
        f_uapiDev.bypass = BT_UAPI_BYPASS_VAL;
        f_uapiDev.bgMode = FALSE;

        gRCUdataPkt.data = gRCUdata;

        /*Configure the delay in milisecond between each packet callback*/
        UAPI_ota_setPacketDelay(pkt_delay);

        /*Create UAPI Msg Queue*/
        if (BT_UAPI_EV_QUEUE == NULL)
        {
            BT_UAPI_EV_QUEUE  = OSQCreate(f_bt_uapi_queue, (UBYTE)BT_UAPI_QUEUE_SIZE);
            if (BT_UAPI_EV_QUEUE == NULL)
            {
                BTUAPI_SRV_DBG(("Creating BT UAPI Event Queue Failed"));
                break;
            }
        }
        /*Create UAPI Task */
        if (OSTaskCreate(
                        xuapi_server_rcu_ota_task,
                        &thread_id,
                        (UBYTE)BT_UAPI_TASK_PRIORITY,
                        NULL,
                        NULL,
                        (USHORT)BT_UAPI_TASK_STACK_SIZE) != OS_NO_ERR)
            {
                BTUAPI_SRV_DBG(("Creating BT UAPI Event Queue Failed"));
                break;
            }
    }while(0);
    return;
}

/*******************************************************************************
 *  Function Name : xuapi_server_rcu_ota_device_unregister
 *  Description   : Cleanup the local data Structure on a Closing seesion event
 *  Parameters    : [IN] None
 *                  [OUT] None
 *  Returns       : void
 ******************************************************************************/
static STATUS xuapi_server_rcu_ota_device_unregister(char *addr)
{
    STATUS status = OK;
    BTUAPI_SRV_DBG(("xuapi_server_rcu_ota_device_unregister:: addr={%s}",addr));
    do
    {
        if(addr == NULL)
        {
            break;
        }
        f_uapiDev.rid = BT_UAPI_DEVICE_ID_INVALID;
        f_uapiDev.mtu = BT_UAPI_MTU_VAL;
        f_uapiDev.uapiNIF = BT_UAPI_NIF;
        f_uapiDev.bypass = BT_UAPI_BYPASS_VAL;
        f_uapiDev.bgMode = FALSE;
    }while(0);
    return status;
}
/*******************************************************************************
 *  Function Name : xuapi_server_rcu_ota_cancel_upgrade
 *  Description   : Request for canceling the Upgrade Session
 *  Parameters    : [IN] addr
 *                  [OUT] None
 *  Returns       : status
 ******************************************************************************/
static STATUS xuapi_server_rcu_ota_cancel_upgrade(char *addr)
{
    STATUS status = OK;
    int32_t str_cmp_result = 0;
    uapi_status_t uapi_status = UAPI_SUCCESS;
    BTUAPI_SRV_DBG(("xuapi_server_rcu_ota_cancel_upgrade:: addr={%s}",addr));
    do
    {
        if(addr == NULL)
        {
            break;
        }
        strcmp_s(f_uapiDev.addr,XBT_DEVICE_ADDRESS_LENGTH,addr,&str_cmp_result);
        if(str_cmp_result || (f_uapiDev.rid == BT_UAPI_DEVICE_ID_INVALID))
        {
            BTUAPI_SRV_DBG(("xuapi_server_rcu_ota_cancel_upgrade::There is no Valid Session for {%s}",addr));
            break;
        }
        uapi_status = UAPI_ota_SendCancelRequest(f_uapiDev.rid);
        BTUAPI_SRV_DBG(("xuapi_server_rcu_ota_cancel_upgrade::UAPI_ota_SendCancelRequest returned {%d}",uapi_status));
        if(UAPI_SUCCESS == uapi_status)
        {
            f_uapiDev.rid = BT_UAPI_DEVICE_ID_INVALID;
            f_uapiDev.mtu = BT_UAPI_MTU_VAL;
            f_uapiDev.uapiNIF = BT_UAPI_NIF;
            f_uapiDev.bypass = BT_UAPI_BYPASS_VAL;
            f_uapiDev.bgMode = FALSE;
            BTUAPI_SRV_DBG(("xuapi_server_rcu_ota_cancel_upgrade::UAPI_ota_SendCancelRequest Success."));
        }
    }while(0);
    return status;
}

/*******************************************************************************
 *  Function Name : xuapi_server_rcu_ota_start_upgrade_in_background
 *  Description   : Start OTA Upgrade in background Mode
 *  Parameters    : [IN] addr
                    [IN] forecedUpdate
 *                  [OUT] None
 *  Returns       : void
 ******************************************************************************/
static STATUS xuapi_server_rcu_ota_start_upgrade_in_background(char* addr, char* ota_filename, uint8_t forecedUpdate)
{
    STATUS status = NOT_OK;
    UAPI_ota_updateParams_t pInfo_t = {0};
    char ota_abslt_path[XBT_RCU_SOFTWARE_FILE_NAME_LENGTH] = {0};
    uint8_t update_type = FALSE;
    int32_t str_cmp_result = 0;
    BT_UAPI_RCU_PROC_UPGRD_EVT_PROGRESS status_pld = {0};
    UINT8 percent=0xff;
    do
    {
        if((addr == NULL) || ota_filename == NULL)
        {
            break;
        }
        strcmp_s(f_uapiDev.addr,XBT_DEVICE_ADDRESS_LENGTH,addr,&str_cmp_result);
        if(str_cmp_result || (f_uapiDev.rid == BT_UAPI_DEVICE_ID_INVALID))
        {
            break;
        }
        memcpy_s(ota_abslt_path,XBT_RCU_SOFTWARE_FILE_NAME_LENGTH,ota_filename,XBT_RCU_SOFTWARE_FILE_NAME_LENGTH);
        if(UAPI_SUCCESS != UAPI_ota_GetFileInfo((INT8*)ota_abslt_path, &pInfo_t))
        {
            BTUAPI_SRV_DBG(("OTA File Info not Retrieved"));
            break;
        }
        BTUAPI_SRV_DBG(("OTA Version:: prodID = {0x%x},MajV = {0x%x} MinV = {0x%x}",
                         pInfo_t.ver.productId,pInfo_t.ver.major,pInfo_t.ver.minor));
        BTUAPI_SRV_DBG(("RCU S/W Version:: prodID = {0x%x},MajV = {0x%x} MinV = {0x%x}",
            f_uapiDev.ver_rcu.prod_id,f_uapiDev.ver_rcu.majV,f_uapiDev.ver_rcu.minV));
        if(f_uapiDev.ver_rcu.prod_id != pInfo_t.ver.productId)
        {
            BTUAPI_SRV_DBG(("Invalid OTA Image!!!!"));
            break;
        }
        if((f_uapiDev.ver_rcu.minV != pInfo_t.ver.minor)||
            (f_uapiDev.ver_rcu.majV != pInfo_t.ver.major))
        {
            update_type = forecedUpdate ? TRUE : FALSE;
            if(UAPI_SUCCESS != UAPI_ota_SendImageInBackground((UAPI_RemoteID_t)f_uapiDev.rid,ota_abslt_path,(UINT8)update_type))
            {
                BTUAPI_SRV_DBG(("UAPI_ota_SendImageInBackground Failed"));
                break;
            }
        }
        else
        {
            BTUAPI_SRV_DBG(("RCU S/W version same as OTA Version !!!!"));
            _xuapi_server_rcu_ota_send_uapi_cleanup_request();
        }
        status = OK;
    }while(0);
    if(status != OK)
    {
        percent = 0;
        status_pld.status = OTA_UPGRADE_FAILED;
        status_pld.prog_percent = percent;
        status_pld.new_fw_ver.prod_id = 0;
        status_pld.new_fw_ver.majV = 0;
        status_pld.new_fw_ver.minV = 0;
        BTUAPI_SRV_DBG(("xuapi_server_rcu_ota_start_upgrade_in_background::OTA_UPGRADE_FAILED"));
        _xuapi_server_rcu_ota_send_upgrade_status(status_pld);
        _xuapi_server_rcu_ota_send_uapi_cleanup_request();
    }
    return status;
}

/*******************************************************************************
 *  Function Name : xuapi_server_rcu_ota_start_upgrade
 *  Description   : Start OTA Upgrade in foreground Mode
 *  Parameters    : [IN] addr
                    [IN] forecedUpdate
 *                  [OUT] None
 *  Returns       : void
 ******************************************************************************/
static STATUS xuapi_server_rcu_ota_start_upgrade(char* addr, char* ota_filename, uint8_t forecedUpdate)
{
    STATUS status = NOT_OK;
    UAPI_ota_updateParams_t pInfo_t = {0};
    char ota_abslt_path[XBT_RCU_SOFTWARE_FILE_NAME_LENGTH] = {0};
    uint8_t update_type = FALSE;
    int32_t str_cmp_result = 0;
    BT_UAPI_RCU_PROC_UPGRD_EVT_PROGRESS status_pld = {0};
    UINT8 percent=0xff;
    uapi_status_t uapi_status = UAPI_SUCCESS;
    do
    {
        if((addr == NULL) || (ota_filename == NULL))
        {
            break;
        }
        strcmp_s(f_uapiDev.addr,XBT_DEVICE_ADDRESS_LENGTH,addr,&str_cmp_result);
        if(str_cmp_result || (f_uapiDev.rid == BT_UAPI_DEVICE_ID_INVALID))
        {
            break;
        }
        memcpy_s(ota_abslt_path,XBT_RCU_SOFTWARE_FILE_NAME_LENGTH,ota_filename,XBT_RCU_SOFTWARE_FILE_NAME_LENGTH);
        if(UAPI_SUCCESS != UAPI_ota_GetFileInfo((INT8*)ota_abslt_path, &pInfo_t))
        {
            BTUAPI_SRV_DBG(("OTA File Info not Retrieved from path=%s",ota_abslt_path));
            break;
        }
        BTUAPI_SRV_DBG(("OTA Version:: prodID = {0x%x},MajV = {0x%x} MinV = {0x%x}",
                        pInfo_t.ver.productId,pInfo_t.ver.major,pInfo_t.ver.minor));
        BTUAPI_SRV_DBG(("RCU S/W Version:: prodID = {0x%x},MajV = {0x%x} MinV = {0x%x}",
            f_uapiDev.ver_rcu.prod_id,f_uapiDev.ver_rcu.majV,f_uapiDev.ver_rcu.minV));
        if(f_uapiDev.ver_rcu.prod_id != pInfo_t.ver.productId)
        {
            BTUAPI_SRV_DBG(("Invalid OTA Image!!!!"));
            break;
        }
        if((f_uapiDev.ver_rcu.minV != pInfo_t.ver.minor)||
            (f_uapiDev.ver_rcu.majV != pInfo_t.ver.major))
        {
            update_type = forecedUpdate ? TRUE : FALSE;
            uapi_status = UAPI_ota_SendUpdateImage((UAPI_RemoteID_t)f_uapiDev.rid,ota_abslt_path,(UINT8)update_type);
            BTUAPI_SRV_DBG(("UAPI_ota_SendUpdateImage returned={%d}",uapi_status));
            if(UAPI_SUCCESS != uapi_status)
            {
                BTUAPI_SRV_DBG(("UAPI_ota_SendUpdateImage Failed!!!!"));
                break;
            }
        }
        else
        {
            BTUAPI_SRV_DBG(("RCU S/W version same as OTA Version !!!!"));
            _xuapi_server_rcu_ota_send_uapi_cleanup_request();
        }
        status = OK;
    }while(0);
    if(status != OK)
    {
        percent = 0;
        status_pld.status = OTA_UPGRADE_FAILED;
        if(uapi_status == UAPI_OTA_IN_PROGRESS)
        {
            status_pld.status = OTA_UPGRADE_TIMEDOUT;
        }
        status_pld.prog_percent = percent;
        status_pld.new_fw_ver.prod_id = 0;
        status_pld.new_fw_ver.majV = 0;
        status_pld.new_fw_ver.minV = 0;
        BTUAPI_SRV_DBG(("xuapi_server_rcu_ota_start_upgrade::OTA_UPGRADE_FAILED"));
        _xuapi_server_rcu_ota_send_upgrade_status(status_pld);
        _xuapi_server_rcu_ota_send_uapi_cleanup_request();
    }
    return status;
}

/*******************************************************************************
 *  Function Name : xuapi_server_rcu_ota_device_register
 *  Description   : Register UAPI device with uapi library
 *  Parameters    : [IN] addr
 *                  [OUT] None
 *  Returns       : void
 ******************************************************************************/
static STATUS xuapi_server_rcu_ota_device_register(char *addr)
{
    STATUS status = OK;
    do
    {
        if(addr == NULL)
        {
            status = NOT_OK;
            break;
        }
        BTUAPI_SRV_DBG(("xuapi_server_rcu_ota_device_register::called for dev{%s}",addr));
        if(f_uapiDev.rid == BT_UAPI_DEVICE_ID_INVALID)
        {
            strcpy_s(f_uapiDev.addr,XBT_DEVICE_ADDRESS_LENGTH,addr);
            f_uapiDev.rid = 0;
            if(UAPI_SUCCESS != UAPI_set_remote_attr((UAPI_RemoteID_t)f_uapiDev.rid, UAPI_NIF_ATTR_ID, (void *)&f_uapiDev.uapiNIF))
            {
                status = NOT_OK;
                break;
            }
            BTUAPI_SRV_DBG(("UAPI_set_remote_attr with mtu size=%d",f_uapiDev.mtu));
            if(UAPI_SUCCESS != UAPI_set_remote_attr((UAPI_RemoteID_t)f_uapiDev.rid, UAPI_NIF_ATTR_MTU, (void *)&f_uapiDev.mtu))
            {
                status = NOT_OK;
                break;
            }
            f_uapiDev.bypass = BT_UAPI_BYPASS_VAL;
            if(UAPI_SUCCESS != UAPI_set_remote_attr((UAPI_RemoteID_t)f_uapiDev.rid, UAPI_NIF_ATTR_BYPASSQUEUE, (void *)&f_uapiDev.bypass))
            {
                status = NOT_OK;
                break;
            }
            if(UAPI_SUCCESS != UAPI_set_remote_attr((UAPI_RemoteID_t)f_uapiDev.rid, UAPI_NIF_ATTR_SENDER, (void *)uapi_callback_send_interface))
            {
                status = NOT_OK;
                break;
            }
            if(UAPI_SUCCESS != UAPI_GetRemoteParam((UAPI_RemoteID_t)f_uapiDev.rid,UapiMTUSize))
            {
                status = NOT_OK;
                break;
            }
            if(UAPI_SUCCESS != UAPI_GetRemoteParam((UAPI_RemoteID_t)f_uapiDev.rid,UapiMaxPayLoad))
            {
                status = NOT_OK;
                break;
            }
            if(UAPI_SUCCESS != UAPI_GetRemoteParam((UAPI_RemoteID_t)f_uapiDev.rid,UapiProductInfo))
            {
                status = NOT_OK;
                break;
            }
        }
    }while(0);
    BTUAPI_SRV_DBG(("xuapi_server_rcu_ota_device_register:: dev{%s} status = %d",addr,status));
    return status;
}

/*******************************************************************************
 *  Function Name : xuapi_server_rcu_ota_process_uapi_data
 *  Description   : Feed the incoming device data to UAPI library
 *  Parameters    : [IN] data
 *                  [IN] length
 *                  [OUT] None
 *  Returns       : void
 ******************************************************************************/
static void xuapi_server_rcu_ota_process_uapi_data(uint8_t *data, uint32_t length)
{
    uint32_t pldLength = 0;

    do
    {
        if(length == 0)
        {
            break;
        }
        pldLength = data[0];
        gRCUdataPkt.remoteId = f_uapiDev.rid;
        if(pldLength < sizeof(UAPIHdr_t))
        {
            break;
        }
        gRCUdataPkt.dataLength = pldLength - sizeof(UAPIHdr_t);
        gRCUdataPkt.uapiHdr.UAPIOptions = data[UAPIHDR_UAPIOPTION_OFFSET+1];
        gRCUdataPkt.uapiHdr.seqNum = data[UAPIHDR_SEQNUM_OFFSET+1];
        gRCUdataPkt.uapiHdr.appID = data[UAPIHDR_APPID_OFFSET+1];
        gRCUdataPkt.uapiHdr.opCode = data[UAPIHDR_OPPCODE_OFFSET+1];
        gRCUdataPkt.data = gRCUdata;
        if(gRCUdataPkt.dataLength > 0)
        {
            memcpy_s(gRCUdata,UAPI_MAX_DATA_PKT_SIZE,(data+sizeof(UAPIHdr_t)+1),gRCUdataPkt.dataLength);
        }
        UAPI_DeMultiplexer(&gRCUdataPkt);
    }while(0);
    return;
}

/*******************************************************************************
 *  Function Name : xuapi_server_rcu_ota_task
 *  Description   : Task to handle UAPI server side event
 *  Parameters    : [IN] arg
 *                  [OUT] None
 *  Returns       : void
 ******************************************************************************/
static void xuapi_server_rcu_ota_task(void *arg)
{
    OSMsg *msg = NULL;
    UBYTE err;
    ULONG event = 0;
    void *payload;
    BT_UAPI_EVENT_DEVICE_DATA_PLD *dev_data;
    BT_UAPI_EVENT_REGISTER_DEV_PLD *reg_data;
    BT_UAPI_EVENT_START_OTA_PLD *strt_pld;
    BT_UAPI_EVENT_SET_BG_MODE_PLD *bg_mode_pld;
    BT_UAPI_EVENT_ACTIVATION_REQ_PLD *act_req_pld;
    BT_UAPI_RCU_PROC_UPGRD_EVT_PROGRESS status_pld = {0};
    char addr[XBT_DEVICE_ADDRESS_LENGTH];
    char buff[BT_UAPI_MAX_BUFF_LEN];
    int32_t str_cmp_result = 0;
    do
    {
        msg = OSQPend(BT_UAPI_EV_QUEUE, OS_NO_TIMEOUT, &err);
        if(msg != NULL)
        {
            event = msg->msg_ev;
            payload = msg->msg_pl;
        }
        switch(event)
        {
            case BT_UAPI_EVENT_REGISTER_DEV:
                reg_data = (BT_UAPI_EVENT_REGISTER_DEV_PLD*)payload;
                if(reg_data->addr == NULL)
                {
                    break;
                }
                strcpy_s(addr,XBT_DEVICE_ADDRESS_LENGTH,reg_data->addr);
                xuapi_server_rcu_ota_device_register(addr);
                break;
            case BT_UAPI_EVENT_UNREGISTER_DEV:
                reg_data = (BT_UAPI_EVENT_REGISTER_DEV_PLD*)payload;
                if(reg_data->addr == NULL)
                {
                    break;
                }
                strcpy_s(addr,XBT_DEVICE_ADDRESS_LENGTH,reg_data->addr);
                xuapi_server_rcu_ota_device_unregister(addr);
                break;
            case BT_UAPI_EVENT_START_OTA:
                strt_pld = (BT_UAPI_EVENT_START_OTA_PLD*)payload;
                if(strt_pld->addr == NULL)
                {
                    break;
                }
                xuapi_server_rcu_ota_start_upgrade(strt_pld->addr,strt_pld->ota_file_name,strt_pld->forecedUpdate);
                break;
            case BT_UAPI_EVENT_CANCEL_OTA:
                /*Need to Implement*/
                reg_data = (BT_UAPI_EVENT_REGISTER_DEV_PLD*)payload;
                if(reg_data->addr == NULL)
                {
                    break;
                }
                strcpy_s(addr,XBT_DEVICE_ADDRESS_LENGTH,reg_data->addr);
                xuapi_server_rcu_ota_cancel_upgrade(addr);
                break;
            case BT_UAPI_EVENT_SET_BG_MODE:
                bg_mode_pld = (BT_UAPI_EVENT_SET_BG_MODE_PLD*)payload;
                if(bg_mode_pld->addr == NULL)
                {
                    break;
                }
                strcmp_s(f_uapiDev.addr,XBT_DEVICE_ADDRESS_LENGTH,bg_mode_pld->addr,&str_cmp_result);
                if(str_cmp_result)
                {
                    break;
                }
                strcpy_s(f_uapiDev.ota_file_name,XBT_RCU_SOFTWARE_FILE_NAME_LENGTH,bg_mode_pld->ota_file_name);
                if(UAPI_SUCCESS != UAPI_ota_SetRemoteBackgroundMode((UAPI_RemoteID_t)f_uapiDev.rid,bg_mode_pld->useNVM,bg_mode_pld->enableBG))
                {
                    status_pld.status = OTA_UPGRADE_FAILED;
                    status_pld.prog_percent = 0;
                    status_pld.new_fw_ver.prod_id = 0;
                    status_pld.new_fw_ver.majV = 0;
                    status_pld.new_fw_ver.minV = 0;
                    BTUAPI_SRV_DBG(("UAPI_ota_SetRemoteBackgroundMode Failed::OTA_UPGRADE_FAILED"));
                    _xuapi_server_rcu_ota_send_upgrade_status(status_pld);
                    _xuapi_server_rcu_ota_send_uapi_cleanup_request();
                }
                break;
            case BT_UAPI_EVENT_START_OTA_BG:
                strt_pld = (BT_UAPI_EVENT_START_OTA_PLD*)payload;
                if(strt_pld->addr == NULL)
                {
                    break;
                }
                xuapi_server_rcu_ota_start_upgrade_in_background(strt_pld->addr,strt_pld->ota_file_name,strt_pld->forecedUpdate);
                break;
            case BT_UAPI_EVENT_ACTIVATION_REQ:
                act_req_pld = (BT_UAPI_EVENT_ACTIVATION_REQ_PLD*)payload;
                if(act_req_pld->addr == NULL)
                {
                    break;
                }
                strcmp_s(f_uapiDev.addr,XBT_DEVICE_ADDRESS_LENGTH,act_req_pld->addr,&str_cmp_result);
                if(str_cmp_result)
                {
                    break;
                }
                if(UAPI_SUCCESS == UAPI_ota_SendActivationRequest(f_uapiDev.rid,UAPI_OTA_ACTIVATE_ACTION_ACCEPT))
                {
                    strcpy_s(status_pld.addr,XBT_DEVICE_ADDRESS_LENGTH,act_req_pld->addr);
                    status_pld.prog_percent = 100;
                    status_pld.status = OTA_UPGRADE_COMPLETE;
                    status_pld.new_fw_ver.prod_id = act_req_pld->new_fw_ver.prod_id;
                    status_pld.new_fw_ver.majV = act_req_pld->new_fw_ver.majV;
                    status_pld.new_fw_ver.minV = act_req_pld->new_fw_ver.minV;
                }
                else
                {
                    status_pld.prog_percent = 0;
                    status_pld.status = OTA_UPGRADE_FAILED;
                    status_pld.new_fw_ver.prod_id = 0;
                    status_pld.new_fw_ver.majV = 0;
                    status_pld.new_fw_ver.minV = 0;
                }
                _xuapi_server_rcu_ota_send_upgrade_status(status_pld);
                _xuapi_server_rcu_ota_send_uapi_cleanup_request();
                break;
            case BT_UAPI_EVENT_DEVICE_DATA:
                dev_data = (BT_UAPI_EVENT_DEVICE_DATA_PLD*)payload;
                memcpy_s(buff,BT_UAPI_MAX_BUFF_LEN,dev_data->read_buff,dev_data->buff_length);
                xuapi_server_rcu_ota_process_uapi_data(buff,dev_data->buff_length);
                break;
            default:
                break;
        }
        if (msg)
        {
            OSFreeMsgBuffer(msg);
        }
    }while(1);
}
