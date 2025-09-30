/*****************************************************************************
    Copyright (c) Synamedia Limited 

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Synamedia Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with Synamedia Limited.
  Use of this material without an express license from Synamedia Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*******************************************************************************/
#ifndef BT_UAPI_SERVER_H
#define BT_UAPI_SERVER_H

#include "uapi_types.h"
#include "uapi_params.h"
#include "uapi_config.h"

#define BTUAPI_SW_UPDATE_READ_UUID_OFFSET  0
#define BTUAPI_SW_UPDATE_WRITE_UUID_OFFSET 1
#define BTUAPI_MAX_GATT_UUID_SUPPORT       2

#define BTUAPI_SW_UPDATE_READ_UUID "2141e101-213a-11e6-b67b-9e71128cae77"
#define BTUAPI_SW_UPDATE_WRITE_UUID "2141e102-213a-11e6-b67b-9e71128cae77"

/*
*MAX_PRODUCT_NAME in uapi header file is defined as 10 ;
* But it excludes the null terminator
*/
#define BT_UAPI_MAX_PRODUCT_NAME 11

/*
*Maximum device buffer length is derived from MTU value + additional value for header.
*/
#define BT_UAPI_MAX_BUFF_LEN    (BT_UAPI_MTU_VAL+20)

#define BT_UAPI_REMOTE_DTATA_PROCESSING_TASK_PRIORITY          230
#define BT_UAPI_REMOTE_DTATA_PROCESSING_TASK_STACK_SIZE        (16*1024)

#define BT_UAPI_QUEUE_SIZE 20
#define BT_UAPI_TASK_PRIORITY          230
#define BT_UAPI_TASK_STACK_SIZE        (16*1024)

#define BTUAPI_DEVICE_DATA_PROCESSING_TIMEOUT_VAL 500
/* The time out is kept as 3 mins (30 msec * 360)*/
#define BTUAPI_DEVICE_DATA_PROCESSING_TIMEOUT_MAX 360

#define BT_UAPI_DEVICE_MAX 1
#define BT_UAPI_DEVICE_ID_INVALID 0xFF

/*NIF Value :: {RF4CE= 0}, {BLE = 1}, {ZRC2.0 = 5} */
#define BT_UAPI_NIF 1
/* BYPASS value :: {RF4CE = 0}, {BLE = 1} */
#define BT_UAPI_BYPASS_VAL 1
#define BT_UAPI_MAX_VERSION_STRING 14
#define BT_UAPI_VER_STR_FORMAT "%d.%d.%d"
#define BT_UAPI_MAX_ABS_FILE_PATH_STRING_LEN 50
#define BT_UAPI_MAX_GATT_UUID_SUPPORT 2

typedef struct tag_btm_uapi_version_info
{
    UINT16 prod_id;
    UINT8 majV;
    UINT8 minV;
}BT_UAPI_VINFO;

typedef struct tag_bt_gatt_uuid
{
    char uuid[XBT_DEVICE_SERVICE_UUIDS_LENGTH];
    int read_fd;
    int write_fd;
}BT_GATT_UUID;

/*UAPI Task Event defined*/
typedef enum tag_bt_uapi_event
{
    BT_UAPI_EVENT_REGISTER_DEV = 0x0,
    BT_UAPI_EVENT_UNREGISTER_DEV = 0x1,
    BT_UAPI_EVENT_START_OTA = 0x2,
    BT_UAPI_EVENT_CANCEL_OTA = 0x3,
    BT_UAPI_EVENT_SET_BG_MODE = 0x4,
    BT_UAPI_EVENT_START_OTA_BG = 0x5,
    BT_UAPI_EVENT_ACTIVATION_REQ = 0x6,
    BT_UAPI_EVENT_DEVICE_DATA = 0x7
}BT_UAPI_EVENT;

/*
*Payload for BT UAPI server task event 
*/

/*Payload for BT_UAPI_EVENT_REGISTER_UUID */
typedef struct tag_bt_uapi_event_register_dev_pld
{
    char addr[XBT_DEVICE_ADDRESS_LENGTH];
}BT_UAPI_EVENT_REGISTER_DEV_PLD;
/*Payload for BT_UAPI_EVENT_START_OTA */
typedef struct tag_bt_uapi_event_start_ota_pld
{
    char addr[XBT_DEVICE_ADDRESS_LENGTH];
    char ota_file_name[XBT_RCU_SOFTWARE_FILE_NAME_LENGTH];
    UINT8 forecedUpdate;
}BT_UAPI_EVENT_START_OTA_PLD;
/*Payload for BT_UAPI_EVENT_SET_BG_MODE */
typedef struct tag_bt_uapi_event_set_bg_mode_pld
{
    char addr[XBT_DEVICE_ADDRESS_LENGTH];
    char ota_file_name[XBT_RCU_SOFTWARE_FILE_NAME_LENGTH];
    UINT8 useNVM;
    UINT8 enableBG;
}BT_UAPI_EVENT_SET_BG_MODE_PLD;

/*Payload for BT_UAPI_EVENT_ACTIVATION_REQ */
typedef struct tag_bt_uapi_event_activation_req_pld
{
    char addr[XBT_DEVICE_ADDRESS_LENGTH];
    UAPI_ota_activate_action_t act_req;
    BT_UAPI_VINFO new_fw_ver;
}BT_UAPI_EVENT_ACTIVATION_REQ_PLD;

/*Payload for BT_UAPI_EVENT_DEVICE_DATA */
typedef struct tag_bt_uapi_event_device_data_pld
{
    UINT32 buff_length;
    char read_buff[BT_UAPI_MAX_BUFF_LEN];
}BT_UAPI_EVENT_DEVICE_DATA_PLD;

/*
*Payload defined for RCU_PROC_UPGRD_EVT_IN events
*The data structure shall be used in IPC communication
*/

/*Payload for RCU_PROC_UPGRD_EVT_IN_DEVICE_DATA_AVAILABLE 
*              &&
*              RCU_PROC_UPGRD_EVT_OUT_WRITE_DATA_PKT
*/
typedef struct tag_bt_uapi_rcu_proc_upgrd_evt_device_data_pld
{
    char addr[XBT_DEVICE_ADDRESS_LENGTH];
    char read_buff[BT_UAPI_MAX_BUFF_LEN];
    UINT32 buff_length;
}BT_UAPI_RCU_PROC_UPGRD_EVT_DEVICE_DATA_PLD;

/*Output Payload for RCU_PROC_UPGRD_EVT_OUT_VER_INFO_AVAILABLE */
typedef struct tag_bt_uapi_rcu_proc_upgrd_evt_in_version_info
{
    char addr[XBT_DEVICE_ADDRESS_LENGTH];
    BT_UAPI_VINFO rcuV;
}BT_UAPI_RCU_PROC_UPGRD_EVT_IN_VERSION_INFO;

/*Payload for RCU_PROC_UPGRD_EVT_IN_DEVICE_UPGRADE_START*/
typedef struct tag_bt_uapi_rcu_proc_upgrd_evt_in_upgrd_start
{
    char addr[XBT_DEVICE_ADDRESS_LENGTH];
    char ota_file_name[XBT_RCU_SOFTWARE_FILE_NAME_LENGTH];
    UINT8 isBkgMode;
}BT_UAPI_RCU_PROC_UPGRD_EVT_IN_UPGRD_START;

/*Payload for RCU_PROC_UPGRD_EVT_OUT_UPGRADE_STATUS*/
typedef struct tag_bt_uapi_rcu_proc_upgrd_evt_progress
{
    char addr[XBT_DEVICE_ADDRESS_LENGTH];
    UAPI_OTADownloadStatus_t status;
    UINT8 prog_percent;
    BT_UAPI_VINFO new_fw_ver;
}BT_UAPI_RCU_PROC_UPGRD_EVT_PROGRESS;

/*
*Payload defined for BT_RCU_UPGRD_TASK 
* This Task monitor client side events
*/
/* Event for MW RCU UPGRD Task*/
typedef enum  tag_btm_rcu_upgrd_task_event
{
    BT_RCU_UPGRD_TASK_EVENT_WRITE_DATA_PKT = 0,
    BT_RCU_UPGRD_TASK_EVENT_VERSION_INFO_AVAILABLE = 1,
    BT_RCU_UPGRD_TASK_EVENT_PROGRESS_STATUS =2,
    BT_RCU_UPGRD_TASK_EVENT_RESOURCE_CLEANUP = 3
}BT_RCU_UPGRD_TASK_EVENT;

/*Payload defined for BT_RCU_UPGRD_TASK_EVENT_WRITE_DATA_PKT*/
typedef struct tag_bt_rcu_upgrd_task_event_data_pkt_pld
{
    UINT32 buff_length;
    char read_buff[BT_UAPI_MAX_BUFF_LEN];
}BT_RCU_UPGRD_TASK_EVENT_DATA_PKT_PLD;

/*Payload defined for BT_RCU_UPGRD_TASK_EVENT_VERSION_INFO_AVAILABLE*/
typedef struct tag_bt_rcu_upgrd_task_event_version_pld
{
    char addr[XBT_DEVICE_ADDRESS_LENGTH];
    BT_UAPI_VINFO rcu;
}BT_RCU_UPGRD_TASK_EVENT_VERSION_PLD;

/*Payload defined for BT_RCU_UPGRD_TASK_EVENT_PROGRESS_STATUS*/
typedef struct tag_bt_rcu_upgrd_task_event_progress_pld
{
    char addr[XBT_DEVICE_ADDRESS_LENGTH];
    UAPI_OTADownloadStatus_t status;
    UINT8 prog_percent;
    BT_UAPI_VINFO new_fw_ver;
}BT_RCU_UPGRD_TASK_EVENT_PROGRESS_PLD;

/*Payload defined for BT_RCU_UPGRD_TASK_EVENT_RESOURCE_CLEANUP*/
typedef struct tag_bt_rcu_upgrd_task_event_cleanup_pld
{
    char addr[XBT_DEVICE_ADDRESS_LENGTH];
}BT_RCU_UPGRD_TASK_EVENT_CLEANUP_PLD;

/*Local data structure maintained in Server Side*/
typedef struct tag_bt_uapi_device_data
{
    char addr[XBT_DEVICE_ADDRESS_LENGTH];
    char ota_file_name[XBT_RCU_SOFTWARE_FILE_NAME_LENGTH];
    UINT8 rid;
    UINT8 uapiNIF;
    BOOL bypass;
    UINT16 mtu;
    UINT8 bgMode;
    BT_UAPI_VINFO ver_rcu;
}BT_UAPI_DAVICE_DATA;

/*Local data structure maintained in Client Side*/
typedef struct tag_bt_uapi_client_data
{
    char addr[XBT_DEVICE_ADDRESS_LENGTH];
    UINT8 taskActive;
    BT_GATT_UUID gatt_uuid[BT_UAPI_MAX_GATT_UUID_SUPPORT];
}BT_UAPI_CLIENT_DATA;


#endif
