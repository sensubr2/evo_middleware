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
* File Name                : btipc_server.h
* Author                   : Suman
* Description              : BT Process API handler Prototype.
***********************************************************************/
#ifndef _XBT_IPC_SERVER_H_

#ifdef __cplusplus
#define EXTERNC extern "C"
#else
#define EXTERNC
#endif

#define _XBT_IPC_SERVER_H_
#define BT_DEVICE_ADDRESS_LENGTH                   (20)        /*!<  Maximum length of a Bluetooth Device Address.\n  \b Example F8:2F:A8:EC:AE:5B  */
#define BT_DEVICE_NAME_LENGTH                      (64)        /*!<  Maximum length of a Bluetooth Device Name.\n  \b Example Airtel  */
#define XBT_RCU_SOFTWARE_FILE_NAME_LENGTH          (64)        /*!<  Maximum legth of rcu software version */

typedef struct _CLIENT_TO_SERVER_IPC_START_SCAN_PLD
{
    uint32_t discovery_filter;
}CLIENT_TO_SERVER_IPC_START_SCAN_PLD;

typedef struct _CLIENT_TO_SERVER_IPC_PAIR_DEVICE_PLD
{
    uint32_t device_type ;
    uint8_t device_addr[BT_DEVICE_ADDRESS_LENGTH];
}CLIENT_TO_SERVER_IPC_PAIR_DEVICE_PLD;

typedef struct _CLIENT_TO_SERVER_IPC_REMOVE_REMOTE_DEVICE_PLD
{
    uint8_t device_addr[BT_DEVICE_ADDRESS_LENGTH];
}CLIENT_TO_SERVER_IPC_REMOVE_REMOTE_DEVICE_PLD;
typedef struct _CLIENT_TO_SERVER_IPC_CONNECTION_REMOTE_DEVICE_PLD
{
    uint32_t dev_profile;
    uint8_t device_addr[BT_DEVICE_ADDRESS_LENGTH];
}CLIENT_TO_SERVER_IPC_CONNECTION_REMOTE_DEVICE_PLD;

typedef struct tag_bt_omni_event_register_gatt_pld
{
    char addr[BT_DEVICE_ADDRESS_LENGTH];
}BT_OMNI_EVENT_REGISTER_GATT_PLD;

typedef struct tag_bt_omni_event_start_ota_pld
{
    char addr[BT_DEVICE_ADDRESS_LENGTH];
    char ota_file[XBT_RCU_SOFTWARE_FILE_NAME_LENGTH];
}BT_OMNI_EVENT_START_OTA_PLD;


#ifdef BT_PROC_DEBUG
#define BT_DEBUG_BUFF_LEN 200
char dbg_buff[BT_DEBUG_BUFF_LEN];
void BT_Proc_Log(FILE *file, const char* format, ...);
#define BT_PROC_DBG_S(param) sprintf param; BT_Proc_Log(stdout,"%s",dbg_buff);fflush(stdout);dbg_buff[0]='\0';
#else
#define BT_PROC_DBG_S(param) 
#endif

SYSTEM_STATUS APISendBTServerMsgToClient(IPCUtil_Message *msg, IPC_MSG_TYPE msg_type);
#ifndef XBT_ENABLE_UEI_RCU_OTA_FEATURE
int32_t BTServer_createtask(void);
int32_t BTServer_Post_Msg_To_Task(uint32_t msg_id,void *payload);
void BTServer_IPC_Init_Bluetooth( uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *ret_msg );
void BTServer_IPC_Start_Scan( uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *ret_msg );
void BTServer_IPC_Stop_Scan( uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *ret_msg );
void BTServer_IPC_Pair_Device( uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *ret_msg );
void BTServer_IPC_Remove_Remote_Device( uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *ret_msg );
void BTServer_IPC_Connect_Remote_Device( uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *ret_msg );
void BTServer_IPC_Disconnect_Remote_Device( uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *ret_msg );
void BTServer_IPC_Get_Battery_Percentage( uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *ret_msg );
#endif /*XBT_ENABLE_UEI_RCU_OTA_FEATURE*/
#endif /*_XBT_IPC_SERVER_H_*/

