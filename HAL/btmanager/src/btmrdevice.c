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
*  Project Name        :  Btmanager                                           *
*  Task/Module Name    :  Bluetooth device module                             *
*  File Name           :  btmrdevice.c                                        *
*  Author              :                                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This module contains information of btmanager       *
                          device operations                                   *
*                                                                             *
*                                                                             *
******************************************************************************/

#include <stdio.h>
#include <stdint.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <pthread.h>
#include <poll.h>
#include <string.h> /* memset() */
#include <stdlib.h>
#include <dirent.h>
#include <errno.h>
#include <sys/stat.h>
#include <ftw.h>

#include "type.h"

#include "ucos.h"
#include "ucos_ii.h"

#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"

#include "apitype.h"
#include "apidev.h"
#include "apigui.h"
#include "apievent.h"
#include "xbt.h"

#include "btmdebug.h"
#include "btmanager.h"
#include "btminit.h"
#include "btmevent.h"
#include "btmrdevice.h"
#include "btmheadset.h"
#include "hdiusrio.h"
#include "btmadapters.h"
#include "client.h"

#define BTM_RD_REQ_HANDLE_MARKER    0x20000
#define BTM_RD_REQ_HANDLE_START     4000
#define BTM_RD_REQ_HANDLE_END       8000

#define BTMRD_APP_PAIR_REQUEST_HANDLE    0x30001

#define BTMRD_HOG_UUID      "00001812-0000-1000-8000-00805f9b34fb"
#define BTMRD_MAX_APPEARANCE_TYPE             (52)
#define BTMRD_RCU_APPEARANCE_TYPE             (384)
#define BTMRD_SYSFS_DEV_NAME_LENGTH           (64)
#define BTMRD_DEV_ADDRESS_LENGTH              (32)
#define BTMRD_RCU_OTA_DIR_NAME_LENGTH         (128)
#define BTMRD_RCU_OTA_FILE_EXTN_LENGTH        (5)

#ifdef ENABLE_BTM_BLUETOOTH_MTKSDK
#define MAX_HID_DEVICE                                          5
#else
#define MAX_HID_DEVICE                                          3
#endif

static BTMRD_APPEARANCE_STR_MAP f_mapAppearance[BTMRD_MAX_APPEARANCE_TYPE] =
              {
                  {    0,   "Unknown"},
                  {   64,   "Phone"},
                  {  128,   "Computer"},
                  {  192,   "Watch"},
                  {  193,   "Sports Watch"},
                  {  256,   "Clock"},
                  {  320,   "Display"},
                  {  384,   "Remote Control"},
                  {  448,   "Eye-glasses"},
                  {  512,   "Tag"},
                  {  576,   "Keyring"},
                  {  640,   "Media Player"},
                  {  704,   "Barcode Scanner"},
                  {  768,   "Thermometer"},
                  {  769,   "Thermometer: Ear"},
                  {  832,   "Heart Rate Sensor"},
                  {  833,   "Heart Rate Belt"},
                  {  896,   "Blood Pressure"},
                  {  897,   "Blood Pressure: Arm"},
                  {  898,   "Blood Pressure: Wrist"},
                  {  960,   "Human Interface Device"},
                  {  961,   "Keyboard"},
                  {  962,   "Mouse"},
                  {  963,   "Joystick"},
                  {  964,   "Gamepad"},
                  {  965,   "Digitizer Tablet"},
                  {  966,   "Card Reader"},
                  {  967,   "Digital Pen"},
                  {  968,   "Barcode Scanner"},
                  { 1024,   "Glucose Meter"},
                  { 1088,   "Running Walking Sensor"},
                  { 1089,   "Running Walking Sensor: In-Shoe"},
                  { 1090,   "Running Walking Sensor: On-Shoe"},
                  { 1091,   "Running Walking Sensor: On-Hip"},
                  { 1152,   "Cycling"},
                  { 1153,   "Cycling: Cycling Computer"},
                  { 1154,   "Cycling: Speed Sensor"},
                  { 1155,   "Cycling: Cadence Sensor"},
                  { 1156,   "Cycling: Power Sensor"},
                  { 1157,   "Cycling: Speed and Cadence Sensor"},
                  { 1216,   "Undefined"},

                  { 3136,   "Pulse Oximeter"},
                  { 3137,  "Pulse Oximeter: Fingertip"},
                  { 3138,  "Pulse Oximeter: Wrist Worn"},
                  { 3200,   "Weight Scale"},
                  { 3264,   "Undefined"},

                  { 5184,   "Outdoor Sports Activity"},
                  { 5185,   "Location Display Device"},
                  { 5186,   "Location and Navigation Display Device"},
                  { 5187,   "Location Pod"},
                  { 5188,   "Location and Navigation Pod"},
                  { 5248,   "Undefined"}
              };

typedef struct tag_btm_rd_request
{
    XBT_EV_USER_REQUEST_PAYLOAD  info;
    BTM_REQUEST_HANDLE   h_req;
    char address[XBT_DEVICE_ADDRESS_LENGTH];
    struct tag_btm_rd_request *next;

}BTM_RD_REQUEST;

#ifdef BTM_RD_LEGACY_PAIRING_MECHANISM

static BTM_REQUEST_HANDLE    f_btmrd_app_pair_req = BTMRD_APP_PAIR_REQUEST_HANDLE;

#endif

static USHORT f_btm_rd_req_counter = BTM_RD_REQ_HANDLE_START;

static BTM_RD_REQUEST    *f_req_list = NULL;
static NotificationEventhandler notification_eventhandler = NULL;

//static void BTMRDRemoveRequest(uint32_t request_id);
//static void BTMRDRemoveAllRequest(void);
static STATUS BTMRDAddRequest(BTM_RD_REQUEST *req);
//static BTM_RD_REQUEST *BTMRDFindRequestByID(uint32_t req_id);
static BTM_RD_REQUEST *BTMRDFindRequestByHandle(BTM_REQUEST_HANDLE h_req);
static STATUS BTMRD_FindPathFromSysFsEntry(const char* address ,char *path);
static STATUS BTMRD_FindPathFromSysFsEntryByName(const char* address ,const char* dev_name,char *path);
static STATUS BTMRD_ReadSysFsEntry(char* sysFsDevicepath, char * output, int *length);
static int BTMRD_RemoveDir(const char* path);
int BTMRD_NftwFunc(const char *filename, const struct stat *statptr, int fileflags, struct FTW *pfwt);
extern STATUS CLIENT_IsValidBluetoothRcuName( _in_ const char *rcu_name);
extern STATUS CLIENT_GetRcuOtaBinDir( _out_ const char *rcu_ota_bin_dir);
extern BOOLEAN CLIENT_RcuSWUpdateOnRollForward(void);
/******************************************************************************
 * Function:      BTMRD_RegisterEventhandler()
 * Inputs:        clbk
 * Ouputs:        None
 * Returns:       void
 * Description:   Register event handler.
 ******************************************************************************/
void BTMRD_RegisterEventhandler(NotificationEventhandler clbk)
{
    notification_eventhandler = clbk;
}

/******************************************************************************
 * Function:      BTMRDCheckHeadsetByClass()
 * Inputs:        class
 * Ouputs:        None
 * Returns:       OK/NOT_OK
 * Description:    if headset means returns OK otherwise NOT_OK
 ******************************************************************************/
STATUS BTMRDCheckHeadsetByClass(uint32_t class)
{
    int service_class = 0;
    int device_class = 0;
    STATUS  status = NOT_OK;

    do
    {
        service_class = class & BTMRD_MAJOR_SERVICE_CLASS_BIT_MASK;

        /* Mandatory to set the 'Rendering Service Class' bit for A2DP Sink Device */
        if(!(service_class & BTMRD_MAJOR_SERVICE_CLASS_RENDER))
        {
             /* not an A2DP device */
             break;
        }

        device_class = class & BTMRD_MAJOR_DEVICE_CLASS_BIT_MASK;

        // By the A2DP spec, sinks must indicate the RENDER service.(AUDIO Service is not mandatory)
        // However we found some that do not (Chordette). So lets also
        // match on some other class bits.
        switch (device_class) {
            case BTMRD_AV_DEVICE_CLASS_HIFI_AUDIO:
            case BTMRD_AV_DEVICE_CLASS_HEADPHONES:
            case BTMRD_AV_DEVICE_CLASS_LOUDSPEAKER:
            case BTMRD_AV_DEVICE_CLASS_WEARABLE_HEADSET:
            case BTMRD_AV_DEVICE_CLASS_PORTABLE_AUDIO:
            case BTMRD_AV_DEVICE_CLASS_HANDSFREE:
                status = OK;
                break;
            default:
                break;
        }
    }while(0);
    return status;
}

/******************************************************************************
 * Function:      BTMRDGetNewReqHandle()
 * Inputs:        data
 * Ouputs:        None
 * Returns:       BTM_REQUEST_HANDLE
 * Description:   BTMRDGetNewReqHandle.
 ******************************************************************************/
static BTM_REQUEST_HANDLE BTMRDGetNewReqHandle(void)
{
    BTM_REQUEST_HANDLE  h_new;

    if (BTM_RD_REQ_HANDLE_END < f_btm_rd_req_counter)
    {
        f_btm_rd_req_counter = BTM_RD_REQ_HANDLE_START;
    }

    h_new = BTM_RD_REQ_HANDLE_MARKER;

    h_new |= f_btm_rd_req_counter;
    f_btm_rd_req_counter++;

    return h_new;
}

/******************************************************************************
 * Function:      BTMRDRemoveAllRequest()
 * Inputs:        data
 * Ouputs:        None
 * Returns:       None
 * Description:   BTMRDRemoveAllRequest.
 ******************************************************************************/
#ifdef NEVER
static void BTMRDRemoveAllRequest(void)
{
    BTM_RD_REQUEST  *curr;
    BTM_RD_REQUEST  *temp;

    curr = f_req_list;

    while (curr != NULL)
    {
        temp = curr;
        curr = curr->next;
        APIPseudoFree(temp);
    }

    f_req_list = NULL;
}
#endif
/******************************************************************************
 * Function:      BTMRDRemoveRequest()
 * Inputs:        request_id
 * Ouputs:        None
 * Returns:       None
 * Description:   BTMRDRemoveRequest.
 ******************************************************************************/
#ifdef NEVER
static void BTMRDRemoveRequest(uint32_t request_id)
{
    BTM_RD_REQUEST  *curr;
    BTM_RD_REQUEST  *prev;

    curr = f_req_list;
    prev = NULL;

    while (curr != NULL)
    {
        if (request_id == curr->info.request_id)
        {
            if (prev == NULL)
            {
                f_req_list = f_req_list->next;
            }
            else
            {
                prev->next = curr->next;
            }

            APIPseudoFree(curr);
            break;
        }

        prev = curr;
        curr = curr->next;
    }
}
#endif
/******************************************************************************
 * Function:      BTMRDAddRequest()
 * Inputs:        req
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTMRDAddRequest.
 ******************************************************************************/
static STATUS BTMRDAddRequest(BTM_RD_REQUEST *req)
{
    STATUS status = NOT_OK;

    if (req != NULL)
    {
        req->next = f_req_list;
        f_req_list = req;
        status = OK;
    }

    return status;
}

/******************************************************************************
 * Function:      BTMRDFindRequestByID()
 * Inputs:        req_id
 * Ouputs:        None
 * Returns:       BTM_RD_REQUEST *
 * Description:   BTMRDFindRequestByID.
 ******************************************************************************/
#ifdef NEVER
static BTM_RD_REQUEST *BTMRDFindRequestByID(uint32_t req_id)
{
    BTM_RD_REQUEST *curr;
    BTM_RD_REQUEST *ret_val = NULL;

    curr = f_req_list;

    while (curr != NULL)
    {
        if (curr->info.request_id == req_id)
        {
            ret_val = curr;
            break;
        }
        curr = curr->next;
    }

    return ret_val;
}
#endif
/******************************************************************************
 * Function:      BTMRDFindRequestByHandle()
 * Inputs:        h_req
 * Ouputs:        None
 * Returns:       BTM_RD_REQUEST *
 * Description:   BTMRDFindRequestByHandle.
 ******************************************************************************/
static BTM_RD_REQUEST *BTMRDFindRequestByHandle(BTM_REQUEST_HANDLE h_req)
{
    BTM_RD_REQUEST *curr;
    BTM_RD_REQUEST *ret_val = NULL;

    curr = f_req_list;

    while (curr != NULL)
    {
        if (curr->h_req == h_req)
        {
            ret_val = curr;
            break;
        }
        curr = curr->next;
    }

    return curr;
}

/******************************************************************************
 * Function:      BTMRDGetPairingRequest()
 * Inputs:        req
 * Ouputs:        None
 * Returns:       BTM_PAIRING_REQUEST
 * Description:   BTMRDGetPairingRequest.
 ******************************************************************************/
static BTM_PAIRING_REQUEST BTMRDGetPairingRequest(XBT_REQUEST req)
{
    BTM_PAIRING_REQUEST pairing_req;

    switch (req)
    {
        case XBT_REQUEST_PASSKEY:
            pairing_req = BTM_PAIRING_REQUEST_PASSKEY;
            break;

        case XBT_REQUEST_PASSKEY_CONFIRMATION:
            pairing_req = BTM_PAIRING_REQUEST_PASSKEY_CONFIRMATION;
            break;

        case XBT_REQUEST_PINCODE:
            pairing_req = BTM_PAIRING_REQUEST_PINCODE;
            break;

        case XBT_REQUEST_DISPLAY_PASSKEY:
            pairing_req = BTM_PAIRING_REQUEST_DISPLAY_PASSKEY;
            break;

        case XBT_REQUEST_DISPLAY_PINCODE:
            pairing_req = BTM_PAIRING_REQUEST_DISPLAY_PINCODE;
            break;

        case XBT_REQUEST_CANCELATION:
            pairing_req = BTM_PAIRING_REQUEST_CANCELATION;
            break;

        default:
            pairing_req = BTM_PAIRING_REQUEST_INVALID;
            break;
    }

    return pairing_req;
}

/******************************************************************************
 * Function:      BTMRDSendPairingRequestToApp()
 * Inputs:        new_req
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTMRDSendPairingRequestToApp.
 ******************************************************************************/
static STATUS BTMRDSendPairingRequestToApp(BTM_RD_REQUEST *new_req)
{
    STATUS  status = NOT_OK;
    BTM_PL_PAIRING_CONFIRMATION_REQUEST ev_pl;

    status = BTMGetAdapterID(new_req->info.if_name, &ev_pl.adapter_id);

    if (status == OK)
    {
        ev_pl.h_request = new_req->h_req;

        strcpy(ev_pl.remote_address, new_req->address);

        ev_pl.request = BTMRDGetPairingRequest(new_req->info.request);

        switch (ev_pl.request)
        {
            case BTM_PAIRING_REQUEST_PASSKEY_CONFIRMATION:
                ev_pl.info.passkey.pass_key = new_req->info.payload.confirm_passkey.passkey;
                break;

            default:
                break;
        }

        CORE_PostApplicationEvent(
                EV_BT_PAIRING_CONFIRMATION_REQUEST,
                &ev_pl,
                sizeof (BTM_PL_PAIRING_CONFIRMATION_REQUEST));

    }

    return status;
}

void BTMRDFilterHeadsetIcon(char *inStr, uint32_t devClass, char*outStr)
{
    char* icon = BTM_UNKNOWN_ICON;

    do
    {
        if(inStr == NULL || outStr == NULL)
        {
            break;
        }

        /* if the device icon is audio-card and then check the device class also */
        if(!(strcmp(inStr,BTM_HEADSET_ICON)))
        {
            icon = (BTMRDCheckHeadsetByClass(devClass) == OK ) ? BTM_HEADSET_ICON : BTM_UNKNOWN_ICON;
        }
        strcpy(outStr,(const char*)icon);
    }while(0);
}

/******************************************************************************
 * Function:      BTMRD_GetDeviceMountPath()
 * Inputs:        address, user_data
 * Ouputs:        path
 * Returns:       status
 * Description:   BTMRD_GetDeviceMountPath.
 ******************************************************************************/
STATUS BTMRD_GetDeviceMountPath(const char* address, char * path)
{
    return( BTMRD_FindPathFromSysFsEntry(address,path));
}
/******************************************************************************
 * Function:      BTMRD_GetDeviceMountPathByName()
 * Inputs:        address, dev_name user_data
 * Ouputs:        path
 * Returns:       status
 * Description:   BTMRD_GetDeviceMountPathByName.
 ******************************************************************************/

STATUS BTMRD_GetDeviceMountPathByName(const char* address,const char* dev_name, char * path)
{
    return(BTMRD_FindPathFromSysFsEntryByName(address,dev_name,path));
}

/******************************************************************************
 * Function:      BTMRD_FindPathFromSysFsEntryByName()
 * Inputs:        address, dev_name,user_data
 * Ouputs:        path
 * Returns:       status
 * Description:   BTMRD_FindPathFromSysFsEntryByName.
 ******************************************************************************/
static STATUS BTMRD_FindPathFromSysFsEntryByName(const char* address, const char* dev_name,char *path)
{
    STATUS status = NOT_OK;
    char sysFsDevicepath[BTMRD_SYSFS_DEV_NAME_LENGTH] = {0}; /*maximum is 28 (the length of sysfs path is fixed */
    char dev_Address[32] = {0};
    char dev_Name[BTMRD_SYSFS_DEV_NAME_LENGTH] = {0};
    int dev_count = 0;
    int dev_addr_length = 32;
    int dev_name_length = BTMRD_SYSFS_DEV_NAME_LENGTH;

    for(dev_count = 0; dev_count < MAX_HID_DEVICE; dev_count++)
    {
        /*
         * Frame the path to the deviceName information in the sysfs filesystem input/event
         * this will contain the bluetooth device name.
         */
         sprintf(sysFsDevicepath,"/sys/class/input/event%d/device/name",dev_count);
         if(OK == BTMRD_ReadSysFsEntry(sysFsDevicepath,dev_Name,&dev_name_length))
         {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMRD_FindPathFromSysFsEntryByName: dev_name %s Name %s ", dev_Name, dev_name));
            if((dev_Name == NULL) || (NULL == strstr(dev_Name,dev_name)))
            {
                memset(dev_Name,0,BTMRD_SYSFS_DEV_NAME_LENGTH);
                continue;
            }
         }
         
        /*
         * Frame the path to the UNIQ information in the sysfs filesystem input/event
         * this will contain the bluetooth device address.
         */
        sprintf(sysFsDevicepath,"/sys/class/input/event%d/device/uniq",dev_count);
        if(OK == BTMRD_ReadSysFsEntry(sysFsDevicepath,dev_Address,&dev_addr_length))
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMRD_FindPathFromSysFsEntryByName: dev_Address %s address %s ", dev_Address, address));
            if (strstr(dev_Address,address))
            {
                /* Found the hid device entry in sysfs */
                sprintf(path,"/dev/input/event%d",dev_count);
                status = OK;
                BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMRD_FindPathFromSysFsEntryByName: Found device path  = %s ", path));
                break;
            }
        }
    }

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMRD_FindPathFromSysFsEntryByName: status %d", status));
    return status;
}

/******************************************************************************
 * Function:      BTMRD_FindPathFromSysFsEntry()
 * Inputs:        address, user_data
 * Ouputs:        path
 * Returns:       status
 * Description:   BTMRD_FindPathFromSysFsEntry.
 ******************************************************************************/
static STATUS BTMRD_FindPathFromSysFsEntry(const char* address ,char *path)
{
    STATUS status = NOT_OK;
    char sysFsDevicepath[64] = {0}; /*maximum is 28 (the length of sysfs path is fixed */
    char dev_Address[BTMRD_DEV_ADDRESS_LENGTH] = {0};
    char bt_dev_address[BTMRD_DEV_ADDRESS_LENGTH] = {0};
    int dev_count = 0;
    int dev_addr_length = 32;
    int index = 0;

    for(dev_count = 0; dev_count < MAX_HID_DEVICE; dev_count++)
    {
        /*
         * Frame the path to the UNIQ information in the sysfs filesystem input/event
         * this will contain the bluetooth device address.
         */
        sprintf(sysFsDevicepath,"/sys/class/input/event%d/device/uniq",dev_count);
        if(OK == BTMRD_ReadSysFsEntry(sysFsDevicepath,dev_Address,&dev_addr_length))
        {
            /*
             * In some platform's BT device address received from sysfs path & device info
             * are not in same case. So converting both to upper case for easy address
             * comparison check.
             */
            for(index = 0; index < strlen(address); index++)
            {
                bt_dev_address[index] = toupper(address[index]);
            }
            for(index = 0; index < strlen(dev_Address); index++)
            {
                dev_Address[index] = toupper(dev_Address[index]);
            }
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMRD_FindPathFromSysFsEntry: dev_Address %s address %s ", dev_Address, address));
            if (strstr(dev_Address,bt_dev_address))
            {
                /* Found the hid device entry in sysfs */
                sprintf(path,"/dev/input/event%d",dev_count);
                status = OK;
                BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMRD_FindPathFromSysFsEntry: Found device path  = %s ", path));
                break;
            }
        }
    }

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMRD_FindPathFromSysFsEntry: status %d", status));

    return status;
}

/******************************************************************************
 * Function:      BTMRD_ReadSysFsEntry()
 * Inputs:        sysFsDevicepath, length
 * Ouputs:        output,length
 * Returns:       status
 * Description:   BTMRD_ReadSysFsEntry.
 ******************************************************************************/
static STATUS BTMRD_ReadSysFsEntry(char* sysFsDevicepath, char * output, int *length)
{
    STATUS status = NOT_OK;
    FILE *tempfd;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMRD_ReadSysFsEntry: Trying to open sysfs path = %s ", sysFsDevicepath));

    do
    {
        /* Open the device */
        tempfd = fopen(sysFsDevicepath,"r");
        if (!tempfd)
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMRD_ReadSysFsEntry: Opening %s failed",sysFsDevicepath));
            break;
        }

        /* Read a single line at a time and from that string get the string */
        if (fgets(output,32,tempfd))
        {
            status = OK;
        }
        else
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_FATAL, "BTMRD_ReadSysFsEntry: fgets failed path = %s ", sysFsDevicepath));
        }
        fclose(tempfd);
    }while(0);
    return status;
}

/******************************************************************************
 * Function:      BTMRDConvertAppearanceValue()
 * Inputs:        intVal,numService,service,
 * Ouputs:        strVal
 * Returns:       None
 * Description:   Mapping of BThelper appearance value to that of BTmanager .
 ******************************************************************************/

void BTMRDConvertAppearanceValue(uint16_t intVal,uint8_t numService,XBT_SERVICE_UUID *service,char*devName, char*strVal)
{
    int itr;

    if(intVal == BTMRD_RCU_APPEARANCE_TYPE)
    {
        if(BTMRDVerifyRcuByName(devName)==OK )
        {
            strcpy(strVal,"Remote Control");
        }
        else
        {
            strcpy(strVal,"Unknown");
        }
    }
    else
    {
        for(itr = 0; itr < BTMRD_MAX_APPEARANCE_TYPE; itr++)
        {
            if(f_mapAppearance[itr].intAprVal == intVal && strVal !=NULL)
            {
                strcpy(strVal,f_mapAppearance[itr].strAprVal);
                break;
            }
        }
    }
    if(intVal == 0 && (BTMRDVerifyRcuByName(devName)==OK))
    {
        strcpy(strVal,"Remote Control");
        /* One RCU doesn't have HOG uuid eventhough it is in paired state. */
#if 0
        for(indx= 0; indx < numService; indx++)
        {
            if(!(strcmp(service[indx],BTMRD_HOG_UUID)))
            {
                strcpy(strVal,"Remote Control");
                break;
            }
        }
#endif
    }
}

/******************************************************************************
 * Function:      BTMRD_ProcessPairingRequest()
 * Inputs:        req
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTMRD_ProcessPairingRequest.
 ******************************************************************************/
STATUS BTMRD_ProcessPairingRequest(XBT_EV_USER_REQUEST_PAYLOAD *req)
{
    STATUS status = NOT_OK;
    BTM_RD_REQUEST  *new_req;

    new_req = (BTM_RD_REQUEST *) APIPseudoMalloc(sizeof(BTM_RD_REQUEST));
    if (new_req != NULL)
    {
        new_req->h_req = BTMRDGetNewReqHandle();

        memcpy((void *)&(new_req->info), req, sizeof(XBT_EV_USER_REQUEST_PAYLOAD));

        xbt_get_remote_device_addr(
                    req->if_name, req->request_id, new_req->address);

        if (BTMRDAddRequest(new_req) == OK)
        {
            status = BTMRDSendPairingRequestToApp(new_req);
        }
    }

    return status;
}

/******************************************************************************
 * Function:      BTMRD_ProcessPairingStatus()
 * Inputs:        XBT_EV_PAIRING_STATUS_PAYLOAD
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTMRD_ProcessPairingStatus.
 ******************************************************************************/
STATUS BTMRD_ProcessPairingStatus(XBT_EV_PAIRING_STATUS_PAYLOAD *ps)
{
    STATUS  status = NOT_OK;

    BTM_PL_PAIRING_STATUS ev_pl;
    //BTM_RD_REQUEST *req;

    ev_pl.adapter_id = 0;
    ev_pl.h_request = ps->request_id;
    ev_pl.status = (BTM_PAIRING_STATUS)ps->status;
    strcpy(ev_pl.address, ps->device_info->address);
    if(BTMRDVerifyRcuByName(ps->device_info->name) == OK )
    {
        ev_pl.dev_type = BTMD_DEV_TYPE_RCU;
    }
    else if(!(strcmp(ps->device_info->icon,BTM_HEADSET_ICON)) && \
                BTMRDCheckHeadsetByClass(ps->device_info->dev_class) == OK)
    {
        ev_pl.dev_type = BTMD_DEV_TYPE_HEADSET;
    }
    else
    {
        ev_pl.dev_type = BTMD_DEV_TYPE_UNKNOWN;
    }

#ifdef BTM_RD_LEGACY_PAIRING_MECHANISM
    status = BTMGetAdapterID(ps->if_name, &ev_pl.adapter_id);

    if (status == OK)
    {
        if (XBT_REQUEST_ID_INVALID == ps->pairing_req_id)
        {
            ps->request_id = f_btmrd_app_pair_req;
        }

        req = BTMRDFindRequestByID(ps->request_id);

        if (req != NULL)
        {
            ev_pl.h_request = req->h_req;
            ev_pl.status = (BTM_PAIRING_STATUS)ps->status;

            if ((ps->status == XBT_PAIRING_STATUS_SUCCEED)
                || (ps->status == XBT_PAIRING_STATUS_FAILED))
            {
                BTMRDRemoveRequest(ps->request_id);
            }

            CORE_PostApplicationEvent(
                EV_BT_PAIRING_STATUS,
                &ev_pl,
                sizeof (BTM_PL_PAIRING_STATUS));

        }
    }
#else
    if( notification_eventhandler )
    {
        notification_eventhandler((ULONG)EV_BT_PAIRING_STATUS, (void*)&ev_pl);
    }
    else
    {
        CORE_PostApplicationEvent(
            EV_BT_PAIRING_STATUS,
            &ev_pl,
            sizeof (BTM_PL_PAIRING_STATUS));
    }
#endif
    return status;
}

/******************************************************************************
 * Function:      BTMRD_ProcessConnectStatus()
 * Inputs:        XBT_EV_CONNECTION_STATUS_PAYLOAD
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTMRD_ProcessConnectStatus.
 ******************************************************************************/

STATUS BTMRD_ProcessConnectStatus(XBT_EV_CONNECTION_STATUS_PAYLOAD *status, XBT_REMOTE_DEVICE_INFO *device_info)
{
    STATUS connect_sta = NOT_OK;
    BTM_PL_CONNECT_STATUS ev_con;
    ev_con.ev_connect = (BTM_DEVICE_CONNECTION_STATUS)status->connect_sta;
    ev_con.h_request = status->request_id;

    if(device_info)
    {
        memcpy(&ev_con.device.address, device_info->address, BTM_DEVICE_ADDRESS_LENGTH);
        memcpy(&ev_con.device.name, device_info->name, BTM_DEVICE_NAME_LENGTH);
        memcpy(&ev_con.device.friendly_name, device_info->friendly_name, BTM_DEVICE_NAME_LENGTH);
        BTMRDFilterHeadsetIcon(device_info->icon,device_info->dev_class,(char*)&ev_con.device.icon);
        BTMRDConvertAppearanceValue(device_info->appearance,device_info->num_services,device_info->services,device_info->name,(char*)&ev_con.device.appearance);
        ev_con.device.connected = device_info->connected;
        ev_con.device.paired = device_info->paired;
        ev_con.device.servicesresolved = device_info->servicesresolved;
    }

    if( notification_eventhandler )
    {
        notification_eventhandler((ULONG)EV_BT_CONNECT_STATUS, (void*)&ev_con);
    }
    else
    {
        CORE_PostApplicationEvent(
            EV_BT_CONNECT_STATUS,
            &ev_con,
            sizeof (BTM_PL_CONNECT_STATUS));
    }
    return connect_sta;
}

/******************************************************************************
 * Function:      BTMRD_ProcessServiceResolved()
 * Inputs:        device_info, service_resolved
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   ProcessServiceResolvedStatus.
 ******************************************************************************/
STATUS BTMRD_ProcessServiceResolved(XBT_REMOTE_DEVICE_INFO *device_info, UBYTE service_resolved)
{
    STATUS status = NOT_OK;
    BTM_PL_SERVICE_RESOLVE_STATUS service_status_pld = {0};
    int32_t str_cmp_result = 0;
    UBYTE icon[BTM_DEVICE_ICON_NAME_LENGTH];
    UBYTE appearance[BTM_DEVICE_APPEARANCE_NAME_LENGTH];
    if(device_info)
    {
        strcpy_s(service_status_pld.addr,BTM_DEVICE_ADDRESS_LENGTH,device_info->address);
        service_status_pld.is_connected = device_info->connected;
        service_status_pld.is_paired = device_info->paired;
        service_status_pld.service_resolved = service_resolved;
        BTMRDFilterHeadsetIcon(device_info->icon,device_info->dev_class,(char*)&icon);
        BTMRDConvertAppearanceValue(device_info->appearance,device_info->num_services,device_info->services,device_info->name,(char*)&appearance);
        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMRD_ProcessServiceResolved: device address  [%s] service resolved status [%d]",device_info->address, service_resolved));
        if(ERR_IS_OK(strcmp_s((char*)BTM_RCU_APPEARANCE_TYPE,BTM_DEVICE_APPEARANCE_NAME_LENGTH,
                     (char*)appearance,&str_cmp_result)) && (!str_cmp_result))
        {
            service_status_pld.device_type = BTMD_DEV_TYPE_RCU;
        }
        else if(ERR_IS_OK (strcmp_s((char*)icon,BTM_DEVICE_ICON_NAME_LENGTH,BTM_HEADSET_ICON,
                            &str_cmp_result))&& (!str_cmp_result))
        {
            service_status_pld.device_type = BTMD_DEV_TYPE_HEADSET;
        }
        else
        {
            service_status_pld.device_type = BTMD_DEV_TYPE_UNKNOWN;
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE,"BTMRD_ProcessServiceResolved: BLE device is =[ %d ] ",service_status_pld.device_type));
        }
        if( notification_eventhandler )
        {
            notification_eventhandler((ULONG)EV_BT_SERVICE_RESOLVE_STATUS, (void*)&service_status_pld);
        }
        else
        {
            CORE_PostApplicationEvent(
                EV_BT_SERVICE_RESOLVE_STATUS,
                &service_status_pld,
                sizeof (BTM_PL_SERVICE_RESOLVE_STATUS));
        }
        status = OK;
    }
    return status;
}

/******************************************************************************
 * Function:      BTMRD_ProcessScanningStatus()
 * Inputs:        XBT_EV_DEVICE_DISCOVERY_STATUS_PAYLOAD
 * Ouputs:        None
 * Returns:       None
 * Description:   BTMRD_ProcessScanningStatus.
 ******************************************************************************/
STATUS BTMRD_ProcessScanningStatus(XBT_EV_DEVICE_DISCOVERY_STATUS_PAYLOAD *ps)
{
    STATUS  status = NOT_OK;

    BTM_PL_SCANNING_STATUS ev_pl;

    ev_pl.state= (BTM_SCANNING_STATE)ps->status;
    ev_pl.num_scanned_devices = ps->num_scanned_devices;

    if( notification_eventhandler )
    {
        notification_eventhandler((ULONG)EV_BT_SCANNING_STATUS, (void*)&ev_pl);
    }
    else
    {
        CORE_PostApplicationEvent(
                EV_BT_SCANNING_STATUS,
                &ev_pl,
                sizeof (BTM_PL_SCANNING_STATUS));
    }
    return status;
}

/******************************************************************************
 * Function:      BTMRD_ProcessMediaTransportStatus()
 * Inputs:        address, BTM_DEVICE_MEDIA_TRANSPORT_STATUS
 * Ouputs:        None
 * Returns:       None
 * Description:   BTMRD_ProcessMediaTransportStatus.
 ******************************************************************************/
STATUS BTMRD_ProcessMediaTransportStatus(const char* address, BTM_DEVICE_MEDIA_TRANSPORT_STATUS media_transport_status)
{
    STATUS  status = NOT_OK;

    BTM_PL_MEDIA_TRANSPORT_STATUS ev_pl;

    ev_pl.status = media_transport_status;
    strcpy((char*)ev_pl.address, address);

    if( notification_eventhandler )
    {
        notification_eventhandler((ULONG)EV_BT_MEDIA_TRANSPORT_STATUS, (void*)&ev_pl);
    }
    else
    {
        CORE_PostApplicationEvent(
                EV_BT_MEDIA_TRANSPORT_STATUS,
                &ev_pl,
                sizeof (BTM_PL_MEDIA_TRANSPORT_STATUS));
    }
    return status;
}

/******************************************************************************
 * Function:      BTMRD_ProcessDiscoveryUpdateStatus()
 * Inputs:        XBT_EV_DEVICE_DISCOVERED_PAYLOAD
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTMRD_ProcessDiscoveryUpdateStatus.
 ******************************************************************************/
STATUS BTMRD_ProcessDeviceAppeared(XBT_EV_DEVICE_DISCOVERED_PAYLOAD *ps)
{
    STATUS  status = NOT_OK;
    char ifname[10];
    BTM_PL_DISCOVERY_UPDATE_STATUS ev_pl;

    strcpy(ev_pl.address,(const char*)ps->device->address);
    strcpy(ev_pl.name,(const char*)ps->device->name);
    strcpy(ev_pl.friendly_name,(const char*)ps->device->friendly_name);
    BTMRDFilterHeadsetIcon(ps->device->icon,ps->device->dev_class,ev_pl.icon);
    BTMRDConvertAppearanceValue(ps->device->appearance,ps->device->num_services,ps->device->services,ps->device->name,ev_pl.appearance);

    ev_pl.dev_class = ps->device->dev_class;
    ev_pl.rssi = ps->device->rssi;
    ev_pl.paired = ps->device->paired;
    ev_pl.connected = ps->device->connected;
    ev_pl.legacy_pairing = ps->device->legacy_pairing;
    ev_pl.broadcaster = ps->device->broadcaster;
    ev_pl.servicesresolved = ps->device->servicesresolved;
    ev_pl.num_services = ps->device->num_services;
    memcpy(ev_pl.services,ps->device->services,sizeof(ev_pl.services));

    if((!(strcmp(ev_pl.icon,BTM_HEADSET_ICON))) && (ev_pl.connected) && (ev_pl.paired))
    {
        uint32_t req_id;
        // Auto connect is only based on user's choice.
        strcpy((char*)ifname, (const char*)ps->if_name);
        xbt_disconnect_remote_device((const XBT_ADAPTER_IFACE)ifname, (char*)ev_pl.address,&req_id);
    }
    if(notification_eventhandler)
    {
        notification_eventhandler((ULONG)EV_BT_REMOTE_DEVICE_FOUND, (void*)&ev_pl);
    }
    else
    {
        CORE_PostApplicationEvent(
                    EV_BT_REMOTE_DEVICE_FOUND,
                    &ev_pl,
                    sizeof (BTM_PL_DISCOVERY_UPDATE_STATUS));
    }
    return status;
}

/******************************************************************************
 * Function:      BTMRD_ProcessDeviceDisappearStatus()
 * Inputs:        XBT_EV_DEVICE_DISAPPERED_PAYLOAD
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTMRD_ProcessDeviceDisappearStatus.
 ******************************************************************************/
STATUS BTMRD_ProcessDeviceDisappeared(XBT_EV_DEVICE_DISAPPERED_PAYLOAD *ps)
{
    STATUS  status = NOT_OK;
    BTM_REMOTE_DEVICE remote_dev;

    memset(&remote_dev, 0, sizeof(BTM_REMOTE_DEVICE));
    memcpy(&remote_dev.address, ps->device_addr, BTM_DEVICE_ADDRESS_LENGTH);
    if( notification_eventhandler )
    {
        notification_eventhandler((ULONG)EV_BT_REMOTE_DEVICE_DISAPPEARED, (void*)&remote_dev);
    }
    else
    {
        CORE_PostApplicationEvent(
                    EV_BT_REMOTE_DEVICE_DISAPPEARED,
                    &remote_dev,
                    sizeof (BTM_REMOTE_DEVICE));
    }
    return status;
}

STATUS BTMRD_ProcessRcuOtaDownloadStatus(XBT_EVENT_RCU_OTA_PROGRESS_PAYLOAD *pst_ota_download_status)
{
    STATUS                         status = NOT_OK;
    BTM_PL_RCU_OTA_DOWNLOAD_STATUS st_download_progress;

    if(!pst_ota_download_status)
    {
        return NOT_OK;
    }
    st_download_progress.download_percent = pst_ota_download_status->u32_download_percent;
    st_download_progress.status           = (BTM_RCU_OTA_STATUS)pst_ota_download_status->i32_status;
    
    strcpy_s((char*)&st_download_progress.remote_address[0], BTM_DEVICE_ADDRESS_LENGTH, (const char*)&pst_ota_download_status->au8_dev_addr[0]);

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMRD_ProcessOtaDownloadProgress: download_percentage [%d]", pst_ota_download_status->u32_download_percent));

    if( notification_eventhandler )
    {
        notification_eventhandler((ULONG)EV_BT_RCU_OTA_DOWNLOAD_STATUS, (void*)&st_download_progress);
    }
    else
    {
        CORE_PostApplicationEvent(
                    EV_BT_RCU_OTA_DOWNLOAD_STATUS,
                    &st_download_progress,
                    sizeof (BTM_PL_RCU_OTA_DOWNLOAD_STATUS));
    }
    return status;
}

/******************************************************************************
 * Function:      BTMRD_ProcessRemoveAll()
 * Inputs:        void
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTMRD_ProcessRemoveAll.
 ******************************************************************************/
STATUS BTMRD_ProcessRemoveAll( )
{
    STATUS  status = OK;
    BTM_PL_REMOVE_ALL_DATA ev_pl = {0};

    if( notification_eventhandler )
    {
        notification_eventhandler((ULONG)EV_BT_REMOVED_ALL, (void*)&ev_pl);
    }
    else
    {
        CORE_PostApplicationEvent(
                    EV_BT_REMOVED_ALL,
                    &ev_pl,
                    sizeof(BTM_PL_REMOVE_ALL_DATA));
    }
    return status;
}

/******************************************************************************
 * Function:      BTMRD_ProcessDeviceBatteryStatus()
 * Inputs:        dev_info
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTMRD_ProcessDeviceBatteryStatus.
 ******************************************************************************/

STATUS BTMRD_ProcessDeviceBatteryStatus(XBT_REMOTE_DEVICE_INFO *device_info, uint8_t btry_prcnt)
{
    STATUS status = OK;
    XBT_REMOTE_DEVICE_INFO   xbt_device_info = {0};
    BTMD_DEV_TYPE device_type = BTMD_DEV_TYPE_UNKNOWN;
    BTM_SCAN_RESULT btm_dev_info = {0};
    int strcmp_rslt = 0;
    do
    {
        if(BTMRDVerifyRcuByName(device_info->name) == OK)
        {
            device_type = BTMD_DEV_TYPE_RCU;
        }
        else
        {
            strcmp_s((const char*)device_info->icon,XBT_DEVICE_ICON_NAME_LENGTH,BTM_HEADSET_ICON,&strcmp_rslt);
            if((strcmp_rslt == 0) && (BTMRDCheckHeadsetByClass(device_info->dev_class) == OK))
            {
                device_type = BTMD_DEV_TYPE_HEADSET;
            }
            else
            {
                device_type = BTMD_DEV_TYPE_UNKNOWN;
            }
        }

        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMRD_ProcessDeviceBatteryStatus: device address  [%s] device type [%d] battery_percentage [%d]",device_info->address, device_type, btry_prcnt));

        if(device_type == BTMD_DEV_TYPE_RCU)
        {
            strcpy_s((char*)btm_dev_info.address,BTM_DEVICE_ADDRESS_LENGTH,(const char*)device_info->address);
            strcpy_s((char*)btm_dev_info.name,BTM_DEVICE_NAME_LENGTH,(const char*)device_info->name);
            strcpy_s((char*)btm_dev_info.friendly_name,BTM_DEVICE_NAME_LENGTH,(const char*)device_info->friendly_name);
            strcpy_s((char*)btm_dev_info.icon,BTM_DEVICE_ICON_NAME_LENGTH,(const char*)BTM_UNKNOWN_ICON);
            BTMRDConvertAppearanceValue(device_info->appearance,device_info->num_services,device_info->services,device_info->name,(char*)btm_dev_info.appearance);
            btm_dev_info.dev_class = device_info->dev_class;
            btm_dev_info.paired = device_info->paired;
            btm_dev_info.connected = device_info->connected;
            btm_dev_info.servicesresolved = device_info->servicesresolved;
            btm_dev_info.num_services = device_info->num_services;
            memcpy_s(btm_dev_info.services,sizeof(device_info->services),device_info->services,sizeof(device_info->services));
            btm_dev_info.battery_percentage = btry_prcnt;

            if( notification_eventhandler )
            {
                notification_eventhandler((ULONG)EV_BT_BATTERY_STATUS, (void*)&btm_dev_info);
            }
            else
            {
                CORE_PostApplicationEvent(
                    EV_BT_BATTERY_STATUS,
                    &btm_dev_info,
                    sizeof (btm_dev_info));
            }
        }
    }while(0);
}

/******************************************************************************
 * Function:      BTMRD_ProcessDeviceGattStatus()
 * Inputs:        XBT_REMOTE_DEVICE_INFO
 *                XBT_GATT_UUID
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   Process the Gatt Status and send the notification to AppEng.
 ******************************************************************************/
STATUS BTMRD_ProcessDeviceGattStatus(XBT_REMOTE_DEVICE_INFO *device_info, XBT_GATT_UUID *gatt_uuid)
{
    STATUS status = OK;
    BTM_PL_DEVICE_GATT_STATUS gatt_status_info;
    int32_t str_cmp_result = 0;
    UBYTE icon[BTM_DEVICE_ICON_NAME_LENGTH];
    UBYTE appearance[BTM_DEVICE_APPEARANCE_NAME_LENGTH];
    do
    {
        if((!device_info) || (!gatt_uuid))
        {
            status = NOT_OK;
            break;
        }
        BTMRDFilterHeadsetIcon(device_info->icon,device_info->dev_class,(char*)&icon);
        BTMRDConvertAppearanceValue(device_info->appearance,device_info->num_services,device_info->services,device_info->name,(char*)&appearance);
        BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "BTMRD_ProcessDeviceGattStatus: device address  [%s] uuid [%s] gatt state [%d]",device_info->address, gatt_uuid->gatt_uuid, gatt_uuid->uuid_property.state));
        if(ERR_IS_OK(strcmp_s((char*)BTM_RCU_APPEARANCE_TYPE,BTM_DEVICE_APPEARANCE_NAME_LENGTH,
                     (char*)appearance,&str_cmp_result)) && (!str_cmp_result))
        {
            gatt_status_info.device_type = BTMD_DEV_TYPE_RCU;
        }
        else if(ERR_IS_OK (strcmp_s((char*)icon,BTM_DEVICE_ICON_NAME_LENGTH,BTM_HEADSET_ICON,
                            &str_cmp_result))&& (!str_cmp_result))
        {
            gatt_status_info.device_type = BTMD_DEV_TYPE_HEADSET;
        }
        else
        {
            gatt_status_info.device_type = BTMD_DEV_TYPE_UNKNOWN;
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE,"BTMRD_ProcessDeviceGattStatus: BLE device is =[ %d ] ",gatt_status_info.device_type));
        }
        memcpy_s(&gatt_status_info.dev_addr,BTM_DEVICE_ADDRESS_LENGTH, device_info->address, XBT_DEVICE_ADDRESS_LENGTH);
        memcpy_s(gatt_status_info.uuid,BTM_DEVICE_SERVICE_UUIDS_LENGTH,gatt_uuid->gatt_uuid,XBT_DEVICE_SERVICE_UUIDS_LENGTH);
        gatt_status_info.uuid_fd = gatt_uuid->fd;
        gatt_status_info.uuid_prop.uuid_state = gatt_uuid->uuid_property.state;
        gatt_status_info.uuid_type = gatt_uuid->uuid_type;
        if(gatt_uuid->uuid_type == XBT_GATT_UUID_TYPE_SERVICE)
        {
            gatt_status_info.uuid_prop.primary = gatt_uuid->uuid_property.primary;
        }
        else
        {
            gatt_status_info.uuid_prop.flag = gatt_uuid->uuid_property.flag;
            gatt_status_info.uuid_prop.value.len = gatt_uuid->uuid_property.value.len;
            if(gatt_uuid->uuid_property.value.len)
            {
                strcpy_s(gatt_status_info.uuid_prop.value.data,gatt_uuid->uuid_property.value.len,gatt_uuid->uuid_property.value.data);
            }
            gatt_status_info.uuid_prop_type = gatt_uuid->prop_type;
        }
        gatt_status_info.resource_type = gatt_uuid->resource_for;

        if( notification_eventhandler )
        {
            notification_eventhandler((ULONG)EV_BT_GATT_STATUS, (void*)&gatt_status_info);
        }
        else
        {
            CORE_PostApplicationEvent(
                EV_BT_GATT_STATUS,
                &gatt_status_info,
                sizeof (gatt_status_info));
        }
    }while(0);
    return status;
}

/******************************************************************************
 * Function:      BTMRD_SendPasskey()
 * Inputs:        passkey
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   Send pass key.
 ******************************************************************************/
STATUS BTMRD_SendPasskey(BTM_PL_SEND_PASS_KEY *passkey)
{
    STATUS status = NOT_OK;
    BTM_RD_REQUEST *req;
    uint32_t    request_id;

    req = BTMRDFindRequestByHandle(passkey->h_id);

    if (req != NULL)
    {
        request_id = req->info.request_id;
        if (xbt_send_passkey(request_id, (uint32_t)passkey->passkey) == 0)
        {
            status = OK;
        }
    }

    return status;
}

/******************************************************************************
 * Function:      BTMRD_SendPincode()
 * Inputs:        pincode
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTMRD_SendPincode.
 ******************************************************************************/
STATUS BTMRD_SendPincode(BTM_PL_SEND_PINCODE *pincode)
{
    STATUS status = NOT_OK;
    BTM_RD_REQUEST *req;
    uint32_t    request_id;

#ifdef BTM_RD_LEGACY_PAIRING_MECHANISM
    BTMRD_PL_PAIR	pair;
#endif /*BTM_RD_LEGACY_PAIRING_MECHANISM*/

    req = BTMRDFindRequestByHandle(pincode->h_id);

    if (req != NULL)
    {
#ifdef BTM_RD_LEGACY_PAIRING_MECHANISM
        if (pincode->h_id != f_btmrd_app_pair_req)
        {
            request_id = req->info.request_id;

            if (xbt_send_pincode(request_id, pincode->pincode) == 0)
            {
                status = OK;
            }

        }
        else
        {

            if (xbt_set_pincode(
                    req->info.if_name,
                    req->address,
                    pincode->pincode) == 0)
            {
                strcpy(pair.iface,req->info.if_name);
                strcpy(pair.addr, req->address);

            if (OSQEasyPost(
                        &pair,
                        sizeof(BTMRD_PL_PAIR),
                        BTMRD_EV_QUEUE,
                        DUMMY_TASK,
                        DUMMY_TASK,
                        BTMRD_EV_PAIR) != OS_NO_ERR)
            {
                BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "Posting Pair Failed"));
            }
            else
            {
                status = OK;
            }
        }
    }
#else /*BTM_RD_LEGACY_PAIRING_MECHANISM*/
        request_id = req->info.request_id;

        if (xbt_send_pincode(request_id, pincode->pincode) == 0)
        {
            status = OK;
        }
#endif /*! BTM_RD_LEGACY_PAIRING_MECHANISM*/
    }

    return status;
}

/******************************************************************************
 * Function:      BTMRD_SendResponse()
 * Inputs:        BTM_PL_SEND_RESPONSE
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTMRD_SendResponse.
 ******************************************************************************/
STATUS BTMRD_SendResponse(BTM_PL_SEND_RESPONSE *resp)
{
    STATUS status = NOT_OK;
    BTM_RD_REQUEST *req;
    uint32_t    request_id;

    req = BTMRDFindRequestByHandle(resp->h_id);

    if (req != NULL)
    {
        request_id = req->info.request_id;
        if (xbt_send_response(request_id, resp->response) == 0)
        {
            status = OK;
        }
    }

    return status;
}

/******************************************************************************
 * Function:      BTMRD_PairRemoteDevice()
 * Inputs:        BTM_PL_PAIR_REMOTE_DEVICE
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   BTMRD_PairRemoteDevice.
 ******************************************************************************/

#ifdef BTM_RD_LEGACY_PAIRING_MECHANISM
STATUS BTMRD_PairRemoteDevice(BTM_PL_PAIR_REMOTE_DEVICE *pair)
{
    STATUS status;
    BTM_RD_REQUEST  *new_req;

    new_req = (BTM_RD_REQUEST *) APIPseudoMalloc(sizeof(BTM_RD_REQUEST));

    if (new_req != NULL)
    {
        new_req->h_req = f_btmrd_app_pair_req;

        if (BTMGetAdapterIFace(pair->adapter_id, new_req->info.if_name) == OK)
        {
            new_req->info.request_id = f_btmrd_app_pair_req;
            new_req->info.request = XBT_REQUEST_PINCODE;
            strcpy(new_req->address, pair->addr);
            new_req->info.payload.req_pincode.pairing_req_id = 0;

            if (BTMRDAddRequest(new_req) == OK)
            {
                status = BTMRDSendPairingRequestToApp(new_req);
            }
        }
    }

    return status;
}
#else /*BTM_RD_LEGACY_PAIRING_MECHANISM*/

STATUS BTMRD_PairRemoteDevice(BTM_PL_PAIR_REMOTE_DEVICE *pair)
{
    STATUS status = NOT_OK;
    BTMRD_PL_PAIR pair_req;

    if (BTMGetAdapterIFace(pair->adapter_id, pair_req.iface) == OK)
    {
        strcpy(pair_req.addr, pair->addr);

        if (OSQEasyPost(
                    &pair_req,
                    sizeof(BTMRD_PL_PAIR),
                    BTMRD_EV_QUEUE,
                    DUMMY_TASK,
                    DUMMY_TASK,
                    BTMRD_EV_PAIR) != OS_NO_ERR)
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "Posting Pair Failed"));
        }
        else
        {
        	status = OK;
        }

    }

    return status;
}
#endif /*!BTM_RD_LEGACY_PAIRING_MECHANISM*/

/******************************************************************************
 * Function:      BTMPairingTask()
 * Inputs:        data
 * Ouputs:        None
 * Returns:       None
 * Description:   BTMPairingTask.
 ******************************************************************************/
void BTMPairingTask(void)
{
    BTM_PL_RESPONSE ret_pl;
    OSMsg *msg;
    UBYTE err;
    ULONG event;
    void *payload;
    STATUS ret_status = OK;
    BTMRD_PL_PAIR   *pair;
    uint32_t req_id;

    /* Enter an endless loop */
    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "created task"));
    while (1)
    {
        msg = OSQPend(BTMRD_EV_QUEUE, OS_NO_TIMEOUT, &err);

        if(msg != NULL)
        {
            event = msg->msg_ev;
            payload = msg->msg_pl;

            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "ecieved event %x", event));
            if (event == BTMRD_EV_PAIR)
            {
                BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "ecieved event BTMRD_EV_PAIR"));
                pair = (BTMRD_PL_PAIR *)payload;

                if (xbt_pair_remote_device(
                            pair->iface,
                            pair->addr,
                            &req_id) != 0)
                {
                    ret_status = NOT_OK;
                }
            }
            /* If using a pending mailbox then get the function status and */
            /* return it to the APPLICATION */
            if (msg->mailbox)
            {
                ret_pl.status = ret_status;
                OSSyncResponse(&ret_pl, sizeof(ret_pl), msg->mailbox,
                                DUMMY_TASK, DUMMY_TASK, BTM_EV_RESPONSE, msg->mb_count);
            }
            /* Free the messagebuffer if there is a message */
            if (msg)
            {
                OSFreeMsgBuffer(msg);
            }
        }
    }
}

/******************************************************************************
 * Function:      BTMTerminatePairingTask()
 * Inputs:        data
 * Ouputs:        None
 * Returns:       None
 * Description:   BTMTerminatePairingTask.
 ******************************************************************************/
void BTMTerminatePairingTask(void)
{
}

/******************************************************************************
 * Function:      BTMRDVerifyRcuByName()
 * Inputs:        rcu_name
 * Ouputs:        None
 * Returns:       OK/NOT_OK
 * Description:    if remote means returns OK otherwise NOT_OK
 ******************************************************************************/
STATUS BTMRDVerifyRcuByName(const char* rcu_name)
{
    STATUS  status = NOT_OK;
    if(CLIENT_IsValidBluetoothRcuName(rcu_name)==0)
    {
        status =OK;
    }
    return status;
}

static uint8_t _BTMRD_GetOtaBinaryFile(char *pc_ota_binary_file_name) {
   char rcu_ota_bin_dir[BTMRD_RCU_OTA_DIR_NAME_LENGTH] = {0};

    if (CLIENT_GetRcuOtaBinDir(&rcu_ota_bin_dir[0]) == 0)
    {
        DIR *          d   = NULL;
        struct dirent *dir = NULL;
        char *ret_str = NULL;

        if ((d = opendir(rcu_ota_bin_dir)) != NULL)
        {
            while ((dir = readdir(d)) != NULL)
            {
                // Condition to check regular file.
                if ((dir->d_type == DT_REG)&&
                (((EOK== strstr_s(dir->d_name,BTMRD_RCU_OTA_DIR_NAME_LENGTH, ".bin",BTMRD_RCU_OTA_FILE_EXTN_LENGTH,&ret_str)) && (ret_str != NULL))||
                    ((EOK == strstr_s(dir->d_name,BTMRD_RCU_OTA_DIR_NAME_LENGTH, ".enc",BTMRD_RCU_OTA_FILE_EXTN_LENGTH,&ret_str)) && (ret_str != NULL))))
                {
                    pc_ota_binary_file_name[0] = '\0';
                    strcat_s(pc_ota_binary_file_name, BTMRD_RCU_OTA_DIR_NAME_LENGTH, rcu_ota_bin_dir);
                    strcat_s(pc_ota_binary_file_name, BTMRD_RCU_OTA_DIR_NAME_LENGTH, "/");
                    strcat_s(pc_ota_binary_file_name, BTMRD_RCU_OTA_DIR_NAME_LENGTH, dir->d_name);
                    closedir(d);
                    return 1;
                }
            }
            closedir(d);
        }
    }
    return 0;
}

STATUS BTMRD_ProcessRcuOta(BTM_PL_START_RCU_OTA* pst_start_rcu_ota_data)
{
    STATUS  status = NOT_OK;
    XBT_REMOTE_DEVICE_INFO st_remote_device_info = { 0 };
    char   iface[XBT_DEVICE_INTERFACE_NAME_LENGTH];
    uint32_t ota_img_prod_id = 0;
    uint32_t ota_img_ver_id = 0;
    uint32_t rcu_prod_id = 0;
    uint32_t rcu_ver_id = 0;

    if(!pst_start_rcu_ota_data)
    {
        return NOT_OK;
    }

    do
    {
        uint8_t* pu8_device_addr             = &pst_start_rcu_ota_data->au8_device_addr[0];
        char*    pc_ota_binary_filename[BTMRD_RCU_OTA_DIR_NAME_LENGTH] = {0};

        if (BTMGetAdapterIFace(0, iface) != OK)
        {
            break;
        }
        if ( xbt_get_remote_device_info(iface, (char*)pst_start_rcu_ota_data->au8_device_addr, &st_remote_device_info) != 0 )
        {
            break;
        }
        if(CLIENT_IsValidBluetoothRcuName(st_remote_device_info.name) != 0)
        {
            break;
        }
        if(!_BTMRD_GetOtaBinaryFile(&pc_ota_binary_filename[0]))
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "Failed getting OTA binary file name"));
            break;
        }
        if(TRUE == CLIENT_RcuSWUpdateOnRollForward())
        {
            if(xbt_rcu_ota_get_current_sw_version(pu8_device_addr,&rcu_ver_id,&rcu_prod_id) == -1)
            {
                BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "xbt_rcu_ota_get_current_sw_version() Failed"));
                break;
            }
            if(xbt_rcu_ota_get_image_sw_version(pu8_device_addr,pc_ota_binary_filename,&ota_img_ver_id,&ota_img_prod_id) == -1)
            {
                BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "xbt_rcu_ota_get_image_sw_version() Failed"));
                break;
            }
            if((rcu_prod_id != ota_img_prod_id) ||
                (ota_img_ver_id <= rcu_ver_id))
            {
                BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "RCU Upgrade not Allowed!!!"));
                break;
            }
        }
        if(xbt_rcu_ota_service_init(pu8_device_addr, pc_ota_binary_filename) == -1)
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "Failed xbt_rcu_ota_service_init"));
            break;
        }
        status = OK;
    } while(0);
    if(status != OK)
    {
        if (xbt_rcu_ota_close_session(st_remote_device_info.address) != 0)
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "Failed xbt_rcu_ota_close_session"));
        }
    }
    return status;
}

/******************************************************************************
 * Function:      BTMRD_ClearBluetoothStorage()
 * Inputs:        storage_path
 * Ouputs:        None
 * Returns:       STATUS : 
 * Description:   This API shall clear all the data from STB ble storage path.
 *                API fails If its not able to delete the storage info
 *                API return Success if its able to delete the storage info.
 ******************************************************************************/
STATUS BTMRD_ClearBluetoothStorage(const char *storage_path)
{
    STATUS status = NOT_OK;
    do
    {
        if(NULL == storage_path)
        {
            break;
        }
        if(0 == BTMRD_RemoveDir(storage_path))
        {
            status = OK;
        }
    }while(0);
    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_LOW_REPORT, "returns %u", status));
    return status;
}

/******************************************************************************
 * Function:      BTMRD_RemoveDir()
 * Inputs:        path
 * Ouputs:        None
 * Returns:       int 
 * Description:   This is an internal api shall clear all the data from 
 *                STB ble storage path.
 *                API fails If its not able to delete the storage info
 *                API return Success if its able to delete the storage info.
 ******************************************************************************/
static int BTMRD_RemoveDir(const char* path)
{
    int max_fd_limit = 64;
    return nftw(path, BTMRD_NftwFunc, max_fd_limit, FTW_DEPTH | FTW_PHYS);
}

/******************************************************************************
 * Function:      BTMRD_NftwFunc()
 * Inputs:        filename,statptr,fileflags,pfwt
 * Ouputs:        None
 * Returns:       int 
 * Description:   This is an system callback fucntion for nftw which recursively 
 *                iterate ble storage path and remove the contains
 *                API fails If its not able to delete the storage info
 *                API return Success if its able to delete the storage info.
 ******************************************************************************/
int BTMRD_NftwFunc(const char *filename, const struct stat *statptr, int fileflags, struct FTW *pfwt)
{
    int rv = 0;
    rv = remove(filename);
    if(rv)
    {
        perror(filename);
    }
    return rv;
}

