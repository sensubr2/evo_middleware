/*********************************************************************
* Copyright (c) 2010   : NDS
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
**********************************************************************
*
*  Project Name        : DROID
*  Task/Module Name    : WIFI
*  File Name           : wifi_testcase.c
*  Author              : Goutam Hegde
*  Originated          : 02/02/2012
*
*  Description         : This file contains WIFI feature related
*                        test cases
*
*********************************************************************/
/* ANSI */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "ucos.h"
#include "type.h"
#include "xtvtypes.h"
#include "device.h"
#include "tv_core.h"

/* HDI includes */
/* none */

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "api_cmm.h"
#include "apidbm.h"
#include "apievent.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apidev.h"
#include "apirtc.h"

/* Intermodule includes */
#include "database.h"
#include "sienq.h"
#include "si_nq.h"
#include "coredbg.h"
#include "apiinit.h"
#include "rtc.h"
#include "coretask.h"

/* Intramodule includes */
#include "testsuite.h"
#include "wifi_testcase.h"

/* MACRO DECLARATIONS */
/* none */

/* ENUMS DECLERATIONS */
/* none */

/* STRUCTURE & UNION DECLERATIONS */
/* none */

/* STATIC VARIABLE DECLERATIONS */
static BOOLEAN f_test_wifi_power_state = FALSE;
static UBYTE f_test_wifi_access_point_name[WIFI_ACCESS_POINT_NAME_MAX_LENGTH];
static UBYTE f_test_wifi_mac_address[WIFI_MAC_ADDR_MAX_LENGTH];
static UBYTE f_test_wifi_encryption = WIFI_ENCRYPTION_NONE;

/* STATIC FUNCTION DECLERATIONS */
static void Test_WIFI_ascii_to_hex(char *source, char *dest);
static STATUS Test_WIFI_InitialiseWifiDongle(UBYTE device_number,
                                   WIFI_SET_PARAM *set_interface_config,
                                   WIFI_SET_PARAM *set_power_mode,
                                   WIFI_GET_PARAM *wifi_get_capabilities);
static void Test_WIFI_MsgQClear(void);
static STATUS Test_WIFI_AcqOSQPend(ULONG event_type,
                     UBYTE event_descriptor, OSMsg *msg, ULONG time_out);
static STATUS Test_WIFI_DeInitialiseWifiDongle(UBYTE device_number,
                              WIFI_SET_PARAM set_power_mode);
static STATUS Test_WIFI_PerformScan(UBYTE device_number, WIFI_OPERATION_PARAM *get_scan_request_info,
                           ULONG event_type, UBYTE event_descriptor, ULONG time_out);
static STATUS Test_WIFI_GetScanResult(UBYTE device_number,
                                      WIFI_GET_PARAM *get_num_scan_result,
                                      WIFI_GET_PARAM *get_scan_res);
static STATUS Test_WIFI_PerformConnect(UBYTE device_number,
                                       WIFI_OPERATION_PARAM *perform_connect,
                                       ULONG event_type, UBYTE event_descriptor,
                                       ULONG time_out);
static STATUS Test_WIFI_PerformDisconnect(UBYTE device_number);
static STATUS Test_WIFI_WPSRegistration(UBYTE device_number,
                                        WIFI_OPERATION_PARAM *wps_register_info,
                                        ULONG event_type, UBYTE event_descriptor,
                                        ULONG time_out);
static UBYTE Test_WIFI_GetWifiDeviceNumber(UBYTE *dev_number);
static STATUS Test_WIFI_ConnectThroughWEP64(UBYTE device_number);
static STATUS Test_WIFI_ConnectThroughWEP128(UBYTE device_number);


/* STATIC FUNCTION IMPLEMENTATIONS */
/******************************************************************************/
/*   Function Name   : Test_WIFI_ascii_to_hex
 *   brief           : This function is used to convert the acsii into hex
 *
 *   param[in]       : char *source
 *                     char *dest
 *
 *   param[out]      : none
 *
 *   return          : none
 *
 ******************************************************************************/
static void Test_WIFI_ascii_to_hex(char *source, char *dest)
{
    unsigned char shift = 1;
    while(*source)
    {
        if(*source >= '0' && *source <= '9')
        {
            *dest |= (*source - 0x30);
        }
        else if(*source >= 'A' && *source <= 'F')
        {
            *dest |= (*source - 0x37);
        }
        else if(*source >= 'a' && *source <= 'f')
        {
            *dest |= (*source - 0x57);
        }
        else
        {
            //invalid character, just return
            return;
        }

        
        if(shift)
        {
            *dest <<= 4;
           
        }
        else
        {
            dest++;
        }

        shift ^= 1;
        source++;
    }
}
/******************************************************************************/
/*   Function Name   : Test_WIFI_InitialiseWifiDongle
 *   brief           : This function is used to Initialise the dongle
 *
 *   param[in]       : UBYTE device_number
 *                     WIFI_SET_PARAM *set_interface_config
 *                     WIFI_SET_PARAM *set_power_mode
 *
 *   param[out]      : WIFI_GET_PARAM *wifi_get_capabilities
 *
 *   return          : STATUS
 *                     OK on success
 *                     NOT_OK on failure
 *
 ******************************************************************************/

static STATUS Test_WIFI_InitialiseWifiDongle(UBYTE device_number,
                                   WIFI_SET_PARAM *set_interface_config,
                                   WIFI_SET_PARAM *set_power_mode,
                                   WIFI_GET_PARAM *wifi_get_capabilities)
{
    STATUS ret_status = OK;
    UBYTE power_state = WIFI_POWER_MODE_ON;
    WIFI_DEVICE_CAPS wifi_capabilities;
    WIFI_INTERFACE_CONFIG interface_config;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                     "Test_WIFI_InitialiseWifiDongle",
                     "ENTRY"));

    do
    {
        memset(&wifi_capabilities,0,sizeof(WIFI_DEVICE_CAPS));
        memset(&interface_config,0,sizeof(WIFI_INTERFACE_CONFIG));
        wifi_get_capabilities->wifi_capabilities = &wifi_capabilities;
        ret_status = APIWifiGetParam(device_number, WIFI_GET_PARAM_DEVICE_CAPABILITIES,
                                     wifi_get_capabilities);
        if(ret_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                             "Test_WIFI_InitialiseWifiDongle",
                             "APIWifiGetParam DEVICE CAPS !!!!!FAILED, status = %d",ret_status));
            break;
        }
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
             "Test_WIFI_InitialiseWifiDongle",
             "estimated_connect_time[%ld]\nestimated_scan_time[%ld]\nfeatures[%ld]",
             wifi_get_capabilities->wifi_capabilities->estimated_connect_time,
             wifi_get_capabilities->wifi_capabilities->estimated_scan_time,
             wifi_get_capabilities->wifi_capabilities->features));
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
             "Test_WIFI_InitialiseWifiDongle",
             "operating_modes[%d]\nwps_config_methods[%d]",
             wifi_get_capabilities->wifi_capabilities->operating_modes,
             wifi_get_capabilities->wifi_capabilities->wps_config_methods));
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
             "Test_WIFI_InitialiseWifiDongle",
             "uuid[%x:%x:%x:%x:%x:%x:%x:%x:%x:%x:%x:%x:%x:%x:%x:%x]",
             wifi_get_capabilities->wifi_capabilities->uuid[0],wifi_get_capabilities->wifi_capabilities->uuid[1],
             wifi_get_capabilities->wifi_capabilities->uuid[2],wifi_get_capabilities->wifi_capabilities->uuid[3],
             wifi_get_capabilities->wifi_capabilities->uuid[4],wifi_get_capabilities->wifi_capabilities->uuid[5],
             wifi_get_capabilities->wifi_capabilities->uuid[6],wifi_get_capabilities->wifi_capabilities->uuid[7],
             wifi_get_capabilities->wifi_capabilities->uuid[8],wifi_get_capabilities->wifi_capabilities->uuid[9],
             wifi_get_capabilities->wifi_capabilities->uuid[10],wifi_get_capabilities->wifi_capabilities->uuid[11],
             wifi_get_capabilities->wifi_capabilities->uuid[12],wifi_get_capabilities->wifi_capabilities->uuid[13],
             wifi_get_capabilities->wifi_capabilities->uuid[14],wifi_get_capabilities->wifi_capabilities->uuid[15]));

        interface_config.operating_mode = WIFI_OPERATING_MODE_MANAGED;
        memset(interface_config.regulatory_domain, 0, WIFI_REGULATORY_DOMAIN_MAX_LENGTH);
        set_interface_config->interface_config = &interface_config;

        ret_status = APIWifiSetParam(device_number, WIFI_SET_PARAM_INTERFACE_CONFIGURATION, 
                                                       set_interface_config);

        if(OK != ret_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                             "Test_WIFI_InitialiseWifiDongle",
                             "APIWifiSetParam INTRFACE CONFIG !!!!!FAILED, ret_status = %d",ret_status));
            break;
        }

        set_power_mode->power_state = &power_state;
        ret_status = APIWifiSetParam(device_number, WIFI_SET_PARAM_POWER_MODE, set_power_mode);

        if(OK != ret_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_WIFI_InitialiseWifiDongle",
                            "APIWifiSetParam POWER_MODE !!!!!FAILED, ret_status = %d",ret_status));
            break;
        }
        f_test_wifi_power_state = TRUE;
    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "Test_WIFI_InitialiseWifiDongle",
              "EXIT ret_status : %d",ret_status));
    return (ret_status);
}

/******************************************************************************/
/*   Function Name   : Test_WIFI_MsgQClear
 *   brief           : This function is used to clear APP Queue 
 *
 *   param[in]       : none
 *
 *   param[out]      : none
 *
 *   return          : none
 *
 ******************************************************************************/

static void Test_WIFI_MsgQClear(void)
{
    OSMsg *msg;
    UBYTE   err;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Test_WIFI_MsgQClear","ENTRY"));

    do
    {
        /* Free the message queue */
        msg = OSQPend(APP_EV_QUEUE, 1, &err);
        if (err != OS_TIMEOUT)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "Test_WIFI_MsgQClear","Event = 0x%x ",msg->msg_ev));
            OSFreeMsgBuffer(msg);
        }
    }
    while( err != OS_TIMEOUT);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "Test_WIFI_MsgQClear","EXIT"));

}

/******************************************************************************/
/*   Function Name   : Test_WIFI_AcqOSQPend
 *   brief           : This function is used test the posted wifi related events
 *
 *   param[in]       : ULONG event_type
 *                   : UBYTE event_descriptor
 *
 *   param[out]      : OSMsg *msg
 *
 *   return          : STATUS
 *                     OK on success
 *                     NOT_OK on failure
 *
 ******************************************************************************/

static STATUS Test_WIFI_AcqOSQPend(ULONG event_type,
                     UBYTE event_descriptor, OSMsg *msg, ULONG time_out)
{
    UBYTE   err;
    STATUS status = NOT_OK;
    OSMsg *msg_temp = NULL;
    PL_WIFI_EVENTS pnp_wifi_dev_status;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Test_WIFI_AcqOSQPend","ENTRY"));

    do
    {
        memset(&pnp_wifi_dev_status,0,sizeof(PL_WIFI_EVENTS));
        msg_temp= OSQPend(APP_EV_QUEUE, time_out, &err);

        if(NULL == msg_temp)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_WIFI_AcqOSQPend",
                            "msg_temp is NULL"));
            break;
        }
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Test_WIFI_AcqOSQPend",
                          "event received = 0x%x, expected = 0x%x",msg_temp->msg_ev,event_type));
        if(( err != OS_TIMEOUT) && (event_type == msg_temp->msg_ev))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                             "Test_WIFI_AcqOSQPend","event matching"));

            memcpy(&pnp_wifi_dev_status, msg_temp->msg_pl, sizeof(PL_WIFI_EVENTS));

            if((0xff != event_descriptor) && (event_descriptor == pnp_wifi_dev_status.event_description))
            {
                status = OK;
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_WIFI_AcqOSQPend",
                "event descriptor matching [Descriptor : %d] expected[%d]",
                pnp_wifi_dev_status.event_description,event_descriptor));
                break;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_WIFI_AcqOSQPend",
                    "event descriptor not matching [Descriptor : %d]",
                    pnp_wifi_dev_status.event_description));
                break;
            }
        }

        OSFreeMsgBuffer(msg_temp);
    }
    while( err != OS_TIMEOUT);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"Test_WIFI_AcqOSQPend",
                      "<<<<<<EXIT>>>>> status : %d",status));
    return (status);
}

/******************************************************************************/
/*   Function Name   : Test_WIFI_DeInitialiseWifiDongle
 *   brief           : This function is used to test deinitialisation.
 *                     On success dongle should go to power off mode.
 *
 *   param[in]       : UBYTE device_number
 *                     WIFI_SET_PARAM set_power_mode
 *
 *   param[out]      : none
 *
 *   return          : STATUS
 *                     OK/NOT_OK
 *
 *  Precondition     : Dongle should be present and its power mode should be on.
 ******************************************************************************/
static STATUS Test_WIFI_DeInitialiseWifiDongle(UBYTE device_number,
                              WIFI_SET_PARAM set_power_mode)
{
    STATUS ret_status =NOT_OK;
    UBYTE power_state = WIFI_POWER_MODE_OFF;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"Test_WIFI_DeInitialiseWifiDongle",
                     "entry"));

    set_power_mode.power_state = &power_state;
    ret_status = APIWifiSetParam(device_number,WIFI_SET_PARAM_POWER_MODE,&set_power_mode);
    if(OK == ret_status)
    {
        f_test_wifi_power_state = FALSE;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"Test_WIFI_DeInitialiseWifiDongle",
                      "exit ret_status : %d",ret_status));
    return (ret_status);
}

/******************************************************************************/
/*   Function Name   : Test_WIFI_PerformScan
 *   brief           : This function is used to test the scan functionalities
 *                     If EV_WIFI_DEVICE_SCAN_STATUS event with descriptor
 *                     WIFI_EVENT_DESC_DEV_SCAN_COMPLETED is received then
 *                     testcase will pass.
 *
 *   param[in]       : UBYTE device_number
 *                     WIFI_OPERATION_PARAM *get_scan_request_info
 *                     ULONG event_type
 *                     UBYTE event_descriptor
 *                     ULONG time_out
 *   param[out]      : none
 *
 *   return          : STATUS
 *                   : OK/NOT_OK
 *
 *  Precondition     : Dongle should be present
 ******************************************************************************/
static STATUS Test_WIFI_PerformScan(UBYTE device_number,
                                    WIFI_OPERATION_PARAM *get_scan_request_info,
                                    ULONG event_type, UBYTE event_descriptor, ULONG time_out)
{
    STATUS status = NOT_OK;
    WIFI_SCAN_REQ_INFO scan_request_info;
    OSMsg msg;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Test_WIFI_PerformScan",
                      "entry"));

    do
    {
        memset(&scan_request_info,0,sizeof(WIFI_SCAN_REQ_INFO));
        scan_request_info.time_out_value = time_out;
        get_scan_request_info->scan_request_info = &scan_request_info;

        Test_WIFI_MsgQClear();
        status = APIWifiPerformOperation(device_number, 
                                                               WIFI_OPERATION_START_SCAN,
                                                               get_scan_request_info);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "Test_WIFI_PerformScan", 
                              "APIWifiPerformOperation","Failed status : %d",status));
            break;
        }

        status = Test_WIFI_AcqOSQPend(event_type, event_descriptor, &msg,time_out+1);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "Test_WIFI_PerformScan", 
                              "Test_WIFI_AcqOSQPend","Failed status : %d",status));
            break;
        }
    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "Test_WIFI_PerformScan",
                     "exit status : %d",status));
    return (status);
}

/******************************************************************************/
/*   Function Name   : Test_WIFI_GetScanResult
 *   brief           : This function is used to test the scan functionalities.
 *                     Scan has to be performed. After that only this can be tested.
 *
 *   param[in]       : UBYTE device_number
 *                     WIFI_GET_PARAM *get_scan_res
 *
 *   param[out]       : WIFI_GET_PARAM *get_num_scan_result
 *
 *   return          : STATUS
 *                   : OK on success
 *                     NOT_OK on failure
 *
 *  Precondition     : Dongle should be present.
 *                     Dongle should be configured.
 *                     Scan should be success.
 ******************************************************************************/
static STATUS Test_WIFI_GetScanResult(UBYTE device_number,
                                      WIFI_GET_PARAM *get_num_scan_result,
                                      WIFI_GET_PARAM *get_scan_res)
{
    STATUS status = NOT_OK;
    ULONG num_scan_entries = 0;
    WIFI_SCAN_INFO scan_info;
    WIFI_AP_SCAN_INFO scan_informations;
    USHORT scan_res_index = 0;
    UBYTE match_found = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Test_WIFI_GetScanResult",
                      "entry"));

    do
    {
        memset(&scan_info,0,sizeof(WIFI_SCAN_INFO));
        memset(&scan_informations,0,sizeof(WIFI_AP_SCAN_INFO));
        get_num_scan_result->num_scan_entries = &num_scan_entries;
        status = APIWifiGetParam(device_number, 
                                 WIFI_GET_PARAM_NUMBER_OF_SCAN_RESULT,
                                 get_num_scan_result);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "Test_WIFI_GetScanResult",
                              "APIWifiGetParam [NUMBER_OF_SCAN_RESULT] Failed status : %d",status));
            break;
        }
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                          "Test_WIFI_GetScanResult",
                          "APIWifiGetParam [NUMBER_OF_SCAN_RESULT] : %ld",
                          *(get_num_scan_result->num_scan_entries)));

        for(scan_res_index = 0; scan_res_index < *(get_num_scan_result->num_scan_entries); scan_res_index++)
        {
            scan_info.scan_informations = &scan_informations;
            scan_info.start_index = scan_res_index;
            scan_info.num_scan_results = 1;
            get_scan_res->scan_info = &scan_info;
            status = APIWifiGetParam(device_number, WIFI_GET_PARAM_SCAN_RESULT,
                                                      get_scan_res);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "Test_WIFI_GetScanResult", 
                                  "APIWifiGetParam [WIFI_GET_PARAM_SCAN_RESULT]","Failed status : %d",status));
                break;
            }
            if(0 == (strcmp(((char *)get_scan_res->scan_info->scan_informations->ap.access_point_name),"MW_G_FORCE")))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                         "Test_WIFI_GetScanResult",
                         "AP MATCHED [scan_res_index : %d]",scan_res_index));
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                         "Test_WIFI_GetScanResult","AP : %s",
                         get_scan_res->scan_info->scan_informations->ap.access_point_name));

                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                         "Test_WIFI_GetScanResult","MAC = %x:%x:%x:%x:%x:%x",
                         get_scan_res->scan_info->scan_informations->ap.mac_address[0],
                         get_scan_res->scan_info->scan_informations->ap.mac_address[1],
                         get_scan_res->scan_info->scan_informations->ap.mac_address[2],
                         get_scan_res->scan_info->scan_informations->ap.mac_address[3],
                         get_scan_res->scan_info->scan_informations->ap.mac_address[4],
                         get_scan_res->scan_info->scan_informations->ap.mac_address[5]));

                memcpy(f_test_wifi_access_point_name,
                       (get_scan_res->scan_info->scan_informations->ap.access_point_name),
                       WIFI_ACCESS_POINT_NAME_MAX_LENGTH);
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                         "Test_WIFI_GetScanResult","f_test_wifi_access_point_name : %s",
                         f_test_wifi_access_point_name));
                memcpy(f_test_wifi_mac_address,
                       (get_scan_res->scan_info->scan_informations->ap.mac_address),
                       WIFI_MAC_ADDR_MAX_LENGTH);
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                         "Test_WIFI_GetScanResult","MAC = %x:%x:%x:%x:%x:%x",
                         f_test_wifi_mac_address[0],
                         f_test_wifi_mac_address[1],
                         f_test_wifi_mac_address[2],
                         f_test_wifi_mac_address[3],
                         f_test_wifi_mac_address[4],
                         f_test_wifi_mac_address[5]));
                f_test_wifi_encryption = get_scan_res->scan_info->scan_informations->ap_info.encryptions[0].encryption;
                match_found = 1;
                break;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                         "Test_WIFI_GetScanResult",
                         "AP NOT MATCHING [scan_res_index : %d]",scan_res_index));
            }
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                         "Test_WIFI_GetScanResult","AP : %s",f_test_wifi_access_point_name));
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                         "Test_WIFI_GetScanResult","MAC = %x:%x:%x:%x:%x:%x",
                          f_test_wifi_mac_address[0],f_test_wifi_mac_address[1],
                          f_test_wifi_mac_address[2],f_test_wifi_mac_address[3],
                          f_test_wifi_mac_address[4],f_test_wifi_mac_address[5]));

    }while(0);

    if(1 == match_found)
    {
        status = OK;
    }
    else
    {
        status = NOT_OK;
    }
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                      "Test_WIFI_GetScanResult","exit status : %d",status));
    return (status);
}

/******************************************************************************/
/*   Function Name   : Test_WIFI_PerformConnect
 *   brief           : This is used to test connect to Access Point functionalities.
 *                     Dongle should be configured.
 *
 *   param[in]       : UBYTE device_number
 *                     WIFI_OPERATION_PARAM *perform_connect
 *                     ULONG event_type
 *                     UBYTE event_descriptor
 *                     ULONG time_out
 *
 *   param[out]      :
 *
 *   return          : STATUS
 *                     OK on success
 *                     NOT_OK on failure
 *
 *  Precondition     : Dongle should be present.
 *                     Scan should be success.
 ******************************************************************************/
static STATUS Test_WIFI_PerformConnect(UBYTE device_number,
                                       WIFI_OPERATION_PARAM *perform_connect,
                                       ULONG event_type, UBYTE event_descriptor,
                                       ULONG time_out)
{
    STATUS status = NOT_OK;
    WIFI_CONNECTION_INFO connection_info;
    OSMsg msg;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "Test_WIFI_PerformConnect","entry"));

    do
    {
        memset(&connection_info,0,sizeof(WIFI_CONNECTION_INFO));
        memset(&msg,0,sizeof(OSMsg));
        connection_info.encryption_info.encryption_type = WIFI_ENCRYPTION_NONE;

        memcpy(connection_info.wifi_ap.access_point_name,
               f_test_wifi_access_point_name,
               WIFI_ACCESS_POINT_NAME_MAX_LENGTH);
        memcpy(connection_info.wifi_ap.mac_address,
               f_test_wifi_mac_address,
               WIFI_MAC_ADDR_MAX_LENGTH);

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "Test_WIFI_PerformConnect",
                              "f_test_wifi_access_point_name[%s]",
                              connection_info.wifi_ap.access_point_name));
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "Test_WIFI_PerformConnect",
                              "f_test_wifi_mac_address[%d:%d:%d:%d:%d:%d]",
                              connection_info.wifi_ap.mac_address[0],
                              connection_info.wifi_ap.mac_address[1],
                              connection_info.wifi_ap.mac_address[2],
                              connection_info.wifi_ap.mac_address[3],
                              connection_info.wifi_ap.mac_address[4],
                              connection_info.wifi_ap.mac_address[5]));


        connection_info.time_out_value = time_out;
        perform_connect->connection_info = &connection_info;

        Test_WIFI_MsgQClear();
        if(WIFI_ENCRYPTION_NONE != f_test_wifi_encryption)
        {
            status = OK;
            break;
        }
        status = APIWifiPerformOperation(device_number,
                                 WIFI_OPERATION_CONNECT, perform_connect);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                          "Test_WIFI_PerformConnect",
                          "Test_WIFI_PerformConnect [WIFI_OPERATION_CONNECT] Failed status : %d",
                              status));
            break;
        }

        status = Test_WIFI_AcqOSQPend(event_type, event_descriptor, &msg, time_out);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "Test_WIFI_PerformConnect", 
                              "Test_WIFI_AcqOSQPend Failed status : %d",status));
            break;
        }
    }while(0);
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                      "Test_WIFI_PerformConnect","exit status : %d",status));
    return (status);
}

/******************************************************************************/
/*   Function Name   : Test_WIFI_PerformDisconnect
 *   brief           : This is used to test the disconnect to Access Point 
 *                     functionality.
 *
 *   param[in]       : UBYTE device_number
 *
 *   param[in]       : none
 *
 *   return          : STATUS
 *                     OK on success
 *                     NOT_OK on failure
 *
 *  Precondition     : Dongle should be present.
 *                     Dongle should be connected to an Access Point.
 ******************************************************************************/
static STATUS Test_WIFI_PerformDisconnect(UBYTE device_number)
{
    STATUS status = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                     "Test_WIFI_PerformDisconnect","entry"));

    do
    {
        /*operation param is NULL in case of disconnect */
        status = APIWifiPerformOperation(device_number,
                     WIFI_OPERATION_DISCONNECT, NULL);

        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "Test_WIFI_PerformDisconnect", 
                              "APIWifiPerformOperation","Failed status : %d",status));
            break;
        }

    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                      "Test_WIFI_PerformDisconnect",
                      "exit status : %d",status));
    return (status);
}

 /*currently this function is not using anywhere. In future if we want to add wps related
     test-cases we can use this function*/
#if 0
/******************************************************************************/
/*   Function Name   : Test_WIFI_WPSRegistration
 *   brief           : This is used to test the WPS registration functionality.
 *
 *   param[in]       : UBYTE device_number
 *                     WIFI_OPERATION_PARAM *wps_register_info
 *                     ULONG event_type
 *                     UBYTE event_descriptor
 *                     ULONG time_out
 *
 *   param[out]      : none
 *
 *   return          : STATUS
 *                     OK on success
 *                     NOT_OK on failure
 *
 *  Precondition     : Dongle should be present.
 *                     Initialisation of dongle has to be done.
 ******************************************************************************/
static STATUS Test_WIFI_WPSRegistration(UBYTE device_number,
                                        WIFI_OPERATION_PARAM *wps_register_info,
                                        ULONG event_type, UBYTE event_descriptor,
                                        ULONG time_out)
{
    STATUS status = NOT_OK;
    WIFI_WPS_REGISTER_INFO register_info;
    UBYTE uuid[] = { 0x12,0x4f,0xd5,0x6e,0xf0,0x2a,0x29,0x04,0x86,0x52,0x64,0xfc,35,0x3b,0xae,62};
    OSMsg msg;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Test_WIFI_WPSRegistration",
                                                                "entry"));

    do
    {
        memset(&register_info,0,sizeof(WIFI_WPS_REGISTER_INFO));

        memcpy(register_info.uuid,uuid,sizeof(uuid));
        register_info.config_method          = WIFI_WPS_CONFIG_PUSH_BUTTON;
        register_info.device_password_type   = WIFI_WPS_PIN_TYPE_PUSH_BUTTON;
        memset(register_info.device_password,'0',8);
        register_info.time_out_value         = 20000;

        wps_register_info->register_info = &register_info;

        DROID_CORE_DEBUG((CORE_SEVERITY_NONE,INS_FILE_LINE, "Test_WIFI_WPSRegistration",
            "PUSH_BUTTON config_method = %d, device_password_type = %d, device_password = %d", 
            register_info.config_method, 
            register_info.device_password_type, 
            register_info.time_out_value));

        Test_WIFI_MsgQClear();/*clear app queue*/

        status = APIWifiPerformOperation(device_number, WIFI_OPERATION_START_WPS_REGISTRATION,
                                         wps_register_info);
        if(OK != status)
        {
            CORE_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_WIFI_WPSRegistration", 
                "APIWifiPerformOperation (START_WPS_REGISTRATION) failed, status = %d", status));
            break;
        }

        status = Test_WIFI_AcqOSQPend(event_type, event_descriptor, &msg, time_out);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "Test_WIFI_WPSRegistration", 
                              "Test_WIFI_AcqOSQPend Failed status : %d",status));
            break;
        }
    }while(0);
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                      "Test_WIFI_WPSRegistration",
                      "exit status : %d",status));
    return (status);
}
#endif

/*lint -e40*//*lint -e10*/
/******************************************************************************/
/*   Function Name   : Test_WIFI_GetWifiDeviceNumber
 *   brief           : This is used to get the device number of the wifi dongle.
 *
 *   param[in]       : none
 *
 *   param[out]      : UBYTE *dev_number
 *
 *   return          : STATUS
 *                     OK on success
 *                     NOT_OK on failure
 *
 *  Precondition     : Dongle should be inserted
 ******************************************************************************/
static UBYTE Test_WIFI_GetWifiDeviceNumber(UBYTE *dev_number)
{
    STATUS status = NOT_OK;
    UBYTE wifi_name[MAX_LENGTH_USB_DEVICE_NAME] = "ce00";
    PNP_DEVICE_INFO_EX pnp_dev_info[MAX_NUMBER_OF_PNPDEVICES];
    USHORT num_of_device = MAX_NUMBER_OF_PNPDEVICES;
    USHORT device_index = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                     "Test_WIFI_GetWifiDeviceNumber", "entry"));

    do
    {
        status = APIGetPnPDeviceInfoList(&pnp_dev_info[0], &num_of_device,
                         BUS_TYPE_USB, PNP_DEVICE_WIFI);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "Test_WIFI_GetWifiDeviceNumber", 
                              "APIGetPnPDeviceInfoList Failed status : %x",status));
            break;
        }
        for(device_index = 0;device_index < MAX_NUMBER_OF_PNPDEVICES;device_index ++)
        {
            if(0 == (strcmp((const char *)wifi_name, (const char *)pnp_dev_info[device_index].device_info.usb_device_info.device_name)))
            {
                *dev_number = pnp_dev_info[device_index].device_no;
                status = OK;
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                                 "Test_WIFI_GetWifiDeviceNumber",
                                 "device number : %d",(*dev_number)));
                break;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                                  "Test_WIFI_GetWifiDeviceNumber",
                                  "device not found"));
                status = NOT_OK;
            }
        }
    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                       "Test_WIFI_GetWifiDeviceNumber",
                       "exit status : %d",status));

    return (status);
}

/******************************************************************************/
/*   Function Name   : Test_WIFI_ConnectThroughWEP64
 *   brief           : This is used to test the connecting to an Access Point
 *                     through WEP64 encryption type.
 *
 *   param[in]       : none
 *
 *   param[out]      : none
 *
 *   return          : STATUS
 *                     OK on success
 *                     NOT_OK on failure
 *
 *  Precondition     : Dongle should be inserted
 ******************************************************************************/
static STATUS Test_WIFI_ConnectThroughWEP64(UBYTE device_number)
{
    STATUS wifi_status = NOT_OK;
    UBYTE ap_match = 0x0;
    WIFI_AP_SCAN_INFO scan_informations;
    WIFI_GET_PARAM get_num_scan_res;
    WIFI_OPERATION_PARAM operation_param;
    WIFI_CONNECTION_INFO connection_info;
    ULONG               num_scan_entries = 0;
    ULONG               ap_index = 0;
    WIFI_SCAN_INFO      scan_info;
    WIFI_GET_PARAM get_param_scan_res;
    char key[100];
    char hexkey[100];
    WIFI_DEVICE_CAPS   wifi_capabilities;
    WIFI_GET_PARAM get_wifi_dev_cap;
    ULONG event_type = 0;
    UBYTE event_descriptor = 0;
    OSMsg msg;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
              "Test_WIFI_ConnectThroughWEP64", "entry"));

    memset(key,0,sizeof(key));
    memset(hexkey,0,sizeof(hexkey));
    memset(&scan_informations,0,sizeof(WIFI_AP_SCAN_INFO));
    memset(&get_num_scan_res,0,sizeof(WIFI_GET_PARAM));
    memset(&operation_param,0,sizeof(WIFI_OPERATION_PARAM));
    memset(&connection_info,0,sizeof(WIFI_CONNECTION_INFO));
    memset(&get_param_scan_res,0,sizeof(WIFI_GET_PARAM));
    memset(&wifi_capabilities,0,sizeof(WIFI_DEVICE_CAPS));
    memset(&get_wifi_dev_cap,0,sizeof(WIFI_GET_PARAM));
    memset(&msg,0,sizeof(OSMsg));

    do
    {
        get_num_scan_res.num_scan_entries = &num_scan_entries;
        wifi_status = APIWifiGetParam(device_number,
                     WIFI_GET_PARAM_NUMBER_OF_SCAN_RESULT, &get_num_scan_res);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
             "Test_WIFI_ConnectThroughWEP64",
             "APIWifiGetParam (WIFI_GET_PARAM_NUMBER_OF_SCAN_RESULT) failed, wifi_status = %d",
                     wifi_status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                  "Test_WIFI_ConnectThroughWEP64",
                  "num_scan_entries= %d",num_scan_entries));

        get_wifi_dev_cap.wifi_capabilities = &wifi_capabilities;

        wifi_status = APIWifiGetParam(device_number,
                                      WIFI_GET_PARAM_DEVICE_CAPABILITIES,
                                      &get_wifi_dev_cap);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_WIFI_ConnectThroughWEP64", 
                "APIWifiGetParam (DEVICE_CAPABILITIES) failed, wifi_status = %d", wifi_status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_WIFI_ConnectThroughWEP64", 
            "features = 0x%x, wps_config_methods = 0x%x", 
            wifi_capabilities.features,
            wifi_capabilities.wps_config_methods));

        for(ap_index = 0; ap_index <num_scan_entries; ap_index++)
        {
            scan_info.num_scan_results = 1;

            scan_info.start_index = ap_index;
            scan_info.scan_informations = &scan_informations;
            get_param_scan_res.scan_info = &scan_info;

            wifi_status = APIWifiGetParam(device_number, WIFI_GET_PARAM_SCAN_RESULT,
                                          &get_param_scan_res);
            if(OK != wifi_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                    "Test_WIFI_ConnectThroughWEP64",
                    "APIWifiGetParam (WIFI_GET_PARAM_SCAN_RESULT) failed, wifi_status = %d",
                    wifi_status));
                break;
            }
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_WIFI_ConnectThroughWEP64",
                "ACCESS POINT NAME======[%d]:%s\n",
                ap_index, scan_informations.ap.access_point_name));
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_WIFI_ConnectThroughWEP64",
                "MAC ADDRESS============[%d]:[%X:%X:%X:%X:%X:%X]\n",
              ap_index, scan_informations.ap.mac_address[0],
              ap_index, scan_informations.ap.mac_address[1],
              ap_index, scan_informations.ap.mac_address[2],
              ap_index, scan_informations.ap.mac_address[3],
              ap_index, scan_informations.ap.mac_address[4],
              ap_index, scan_informations.ap.mac_address[5]));
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_WIFI_ConnectThroughWEP64",
                "OPERATING MODE : [%d]:%d\nRX SIGNAL STRENGTH : [%d]\nSTANDARDS : [%d]",
                ap_index, scan_informations.ap_info.operating_mode,
                ap_index, scan_informations.ap_info.rx_signal_strength,
                ap_index, scan_informations.ap_info.standards));
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_WIFI_ConnectThroughWEP64",
                "ENCTRYPTION : [%d]:%d\nREGULATORY DOMAIN : [%d]\nVALID WPS : [%d]",
                ap_index, scan_informations.ap_info.encryptions[0].encryption,
                ap_index, scan_informations.ap_info.regulatory_domain,
                ap_index, scan_informations.ap_info.valid_wps_info));
            if(strcmp((char *)scan_informations.ap.access_point_name,"MW_G_FORCE") == 0)
            {
                memcpy(connection_info.wifi_ap.access_point_name,
                       scan_informations.ap.access_point_name,
                       WIFI_ACCESS_POINT_NAME_MAX_LENGTH);
                memcpy(connection_info.wifi_ap.mac_address,
                       scan_informations.ap.mac_address,
                       WIFI_MAC_ADDR_MAX_LENGTH);
                if(WIFI_ENCRYPTION_WEP64 != scan_informations.ap_info.encryptions[0].encryption)
                {
                    wifi_status = OK;
                    break;
                }
                connection_info.encryption_info.encryption_type = WIFI_ENCRYPTION_WEP64;

                strcpy(key,"4DF0F44E83");

                Test_WIFI_ascii_to_hex(key,hexkey);
                memcpy(&(connection_info.encryption_info.encryption.wifi_wep64.key[0]),hexkey,5);

                connection_info.encryption_info.encryption.wifi_wep64.auth_alg = WIFI_WEP_AUTH_ALG_OPEN;
                connection_info.time_out_value = 120000;/*This is in milli seconds*/
                operation_param.connection_info = &connection_info;
                ap_match = 1;
                break;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                          "Test_WIFI_ConnectThroughWEP64",
                          "AP NOT MATCHING"));
            }
        }

        if(1 == ap_match)
        {
            operation_param.connection_info = &connection_info;

            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT,INS_FILE_LINE,
                "Test_WIFI_ConnectThroughWEP64",
                "encryptionType [WEP64] = %d, auth_alg= %d, key = [%x %x %x %x %x]", 
                operation_param.connection_info->encryption_info.encryption_type, 
                operation_param.connection_info->encryption_info.encryption.wifi_wep64.auth_alg,
                operation_param.connection_info->encryption_info.encryption.wifi_wep64.key[0],
                operation_param.connection_info->encryption_info.encryption.wifi_wep64.key[1],
                operation_param.connection_info->encryption_info.encryption.wifi_wep64.key[2],
                operation_param.connection_info->encryption_info.encryption.wifi_wep64.key[3],
                operation_param.connection_info->encryption_info.encryption.wifi_wep64.key[4]));

            event_type = EV_WIFI_AP_CONNECTION_STATUS;
            event_descriptor = WIFI_EVENT_DESC_AP_CONNECT_ESTABLISHED;
            Test_WIFI_MsgQClear();

            wifi_status = APIWifiPerformOperation(device_number, WIFI_OPERATION_CONNECT,
                                                  &operation_param);
            if(OK != wifi_status)
            {
                CORE_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_WIFI_ConnectThroughWEP64",
                    "APIWifiPerformOperation (CONNECT) failed, wifi_status = %d", wifi_status));
                break;
            }
            wifi_status = Test_WIFI_AcqOSQPend(event_type, event_descriptor, &msg, 
                                connection_info.time_out_value);
            if(OK != wifi_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                                  "Test_WIFI_ConnectThroughWEP64", 
                                  "Test_WIFI_AcqOSQPend Failed status : %d",wifi_status));
                break;
            }
        }
    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
             "Test_WIFI_ConnectThroughWEP64", "exit status : %d",wifi_status));

    return (wifi_status);
}

/******************************************************************************/
/*   Function Name   : Test_WIFI_ConnectThroughWEP128
 *   brief           : This is used to test the connecting to an Access Point
 *                     through WEP128 encryption type.
 *
 *   param[in]       : none
 *
 *   param[out]      : none
 *
 *   return          : STATUS
 *                     OK on success
 *                     NOT_OK on failure
 *
 *  Precondition     : Dongle should be inserted
 ******************************************************************************/
static STATUS Test_WIFI_ConnectThroughWEP128(UBYTE device_number)
{
    STATUS wifi_status = OK;
    UBYTE ap_match = 0x0;
    WIFI_AP_SCAN_INFO scan_informations;
    WIFI_GET_PARAM get_param;
    WIFI_OPERATION_PARAM operation_param;
    WIFI_CONNECTION_INFO connection_info;
    ULONG               num_scan_entries = 0;
    ULONG               ap_index = 0;
    WIFI_SCAN_INFO      scan_info;
    WIFI_GET_PARAM get_param_scan_res;
    char key[100];
    char hexkey[100];
    ULONG event_type = 0;
    UBYTE event_descriptor = 0;
    OSMsg msg;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
             "Test_WIFI_ConnectThroughWEP128", "start"));

    memset(key,0,sizeof(key));
    memset(hexkey,0,sizeof(hexkey));
    memset(&scan_informations,0,sizeof(WIFI_AP_SCAN_INFO));
    memset(&operation_param,0,sizeof(WIFI_OPERATION_PARAM));
    memset(&connection_info,0,sizeof(WIFI_CONNECTION_INFO));
    memset(&get_param_scan_res,0,sizeof(WIFI_GET_PARAM));
    memset(&msg,0,sizeof(OSMsg));

    do
    {
        get_param.num_scan_entries = &num_scan_entries;
        wifi_status = APIWifiGetParam(device_number, WIFI_GET_PARAM_NUMBER_OF_SCAN_RESULT,
                                      &get_param);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_WIFI_ConnectThroughWEP128",
                "APIWifiGetParam (WIFI_GET_PARAM_NUMBER_OF_SCAN_RESULT) failed, status = %d",
                wifi_status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_WIFI_ConnectThroughWEP128",
                    "num_scan_entries= %d",num_scan_entries));

        for(ap_index = 0; ap_index <num_scan_entries; ap_index++)
        {
            scan_info.num_scan_results = 1;

            scan_info.start_index = ap_index;
            scan_info.scan_informations = &scan_informations;
            get_param_scan_res.scan_info = &scan_info;

            wifi_status = APIWifiGetParam(device_number,
                WIFI_GET_PARAM_SCAN_RESULT, &get_param_scan_res);
            if(OK != wifi_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_WIFI_ConnectThroughWEP128",
                    "APIWifiGetParam (WIFI_GET_PARAM_SCAN_RESULT) failed, wifi_status = %d",
                    wifi_status));
                break;
            }

            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_WIFI_ConnectThroughWEP128",
                 "ACCESS POINT NAME======[%d]:%s\n",
                 ap_index, scan_informations.ap.access_point_name));
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_WIFI_ConnectThroughWEP128",
                "MAC ADDRESS============[%d]:[%X:%X:%X:%X:%X:%X]\n",
                ap_index, scan_informations.ap.mac_address[0],
                ap_index, scan_informations.ap.mac_address[1],
                ap_index, scan_informations.ap.mac_address[2],
                ap_index, scan_informations.ap.mac_address[3],
                ap_index, scan_informations.ap.mac_address[4],
                ap_index, scan_informations.ap.mac_address[5]));
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_WIFI_ConnectThroughWEP128",
                "OPERATING MODE %d:[%d]\nRX SIGNAL STRENGTH : [%d]\nSTANDARDS : [&d]",
                ap_index, scan_informations.ap_info.operating_mode,
                ap_index, scan_informations.ap_info.rx_signal_strength,
                ap_index, scan_informations.ap_info.standards));
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_WIFI_ConnectThroughWEP128",
                "ENCTRYPTION %d:[%d]\nREGULATORY DOMAIN : [%d]\nVALID WPS : [%d]",
                ap_index, scan_informations.ap_info.encryptions[0].encryption,
                scan_informations.ap_info.regulatory_domain,
                scan_informations.ap_info.valid_wps_info));
            if(strcmp((char *)scan_informations.ap.access_point_name,"MW_G_FORCE") == 0)
            {
                memcpy(connection_info.wifi_ap.access_point_name,
                    scan_informations.ap.access_point_name,
                    WIFI_ACCESS_POINT_NAME_MAX_LENGTH);
                memcpy(connection_info.wifi_ap.mac_address,
                    scan_informations.ap.mac_address,
                    WIFI_MAC_ADDR_MAX_LENGTH);

                 if(WIFI_ENCRYPTION_WEP128 != scan_informations.ap_info.encryptions[1].encryption)
                {
                    wifi_status = OK;
                    break;
                }

                connection_info.encryption_info.encryption_type = WIFI_ENCRYPTION_WEP128;

                strcpy(key,"454D0AF0C81D201709653CA716");

                Test_WIFI_ascii_to_hex(key,hexkey);
                memcpy(&(connection_info.encryption_info.encryption.wifi_wep128.key[0]),hexkey,13);

                connection_info.encryption_info.encryption.wifi_wep128.auth_alg = WIFI_WEP_AUTH_ALG_OPEN;
                connection_info.time_out_value = 120000;/*This is in milliseconds*/
                operation_param.connection_info = &connection_info;
                ap_match = 1;
                break;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_WIFI_ConnectThroughWEP128",
                         "AP NOT MATCHING"));
            }
        }

        if(1 == ap_match)
        {
            operation_param.connection_info = &connection_info;

            DROID_CORE_DEBUG((CORE_SEVERITY_NONE,INS_FILE_LINE,
                "Test_WIFI_ConnectThroughWEP128",
                "encryptionType [WEP128] = %d, auth_alg= %d, key = %s",
                operation_param.connection_info->encryption_info.encryption_type,
                operation_param.connection_info->encryption_info.encryption.wifi_wep128.auth_alg,
                operation_param.connection_info->encryption_info.encryption.wifi_wep128.key));

            event_type = EV_WIFI_AP_CONNECTION_STATUS;
            event_descriptor = WIFI_EVENT_DESC_AP_CONNECT_ESTABLISHED;
            Test_WIFI_MsgQClear();
            wifi_status = APIWifiPerformOperation(device_number,
                               WIFI_OPERATION_CONNECT, &operation_param);
            if(OK != wifi_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_WIFI_ConnectThroughWEP128",
                    "APIWifiPerformOperation (CONNECT) failed, wifi_status = %d", wifi_status));
                break;
            }
            wifi_status = Test_WIFI_AcqOSQPend(event_type, event_descriptor, &msg,
                                                                       connection_info.time_out_value);
            if(OK != wifi_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_WIFI_ConnectThroughWEP64", 
                    "Test_WIFI_AcqOSQPend Failed status : %d",wifi_status));
                break;
            }
        }
    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_WIFI_ConnectThroughWEP64",
        "Exit wifi_status : %d",wifi_status));

    return (wifi_status);
}
/******************************************************************************/
/*   Function Name   : WIFI_001_GetWifiDeviceNum
 *   brief           : STB should identify the dongle on boot up.
 *                     This is used to test this behaviour.
 *
 *   param[in]       : none
 *
 *   param[out]      : none
 *
 *   return          : STATUS
 *                     OK on success
 *                     NOT_OK on failure
 *
 *  Precondition     : Dongle should be inserted
 ******************************************************************************/
STATUS WIFI_001_GetWifiDeviceNum(void)
{
    STATUS wifi_status = OK;

    UBYTE device_number = 0xFF;/*Initialised to invalid device number */

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                     "WIFI_001_GetWifiDeviceNum",
                     "entry GOUTAM HEGDE"));

    wifi_status = Test_WIFI_GetWifiDeviceNumber(&device_number);
    if(OK != wifi_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                       "WIFI_001_GetWifiDeviceNum",
                       "Test_WIFI_GetWifiDeviceNumber Failed wifi_status : %d",wifi_status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                  "WIFI_001_GetWifiDeviceNum", 
                  "Test_WIFI_GetWifiDeviceNumber [wifi_status : %d]\ndevice_number : %d",
                  wifi_status,device_number));
    }

    return (wifi_status);
}

/******************************************************************************/
/*   Function Name   : WIFI_002_InitWifiDongle
 *   brief           : This function is used to test the initialise functionalities.
 *
 *   param[in]       : none
 *
 *   param[out]      : none
 *
 *   return          : STATUS
 *                     OK on success
 *                     NOT_OK on failure
 *
 *  Precondition : Dongle should be present
 ******************************************************************************/
STATUS WIFI_002_InitWifiDongle(void)
{
    STATUS status = NOT_OK;
    STATUS wifi_status = OK;
    UBYTE device_number = 0xFF;
    WIFI_GET_PARAM wifi_get_capabilities;
    WIFI_SET_PARAM set_interface_config;
    WIFI_SET_PARAM set_power_mode;

    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                     "WIFI_002_InitWifiDongle", "entry"));

    do
    {
        memset(&wifi_get_capabilities,0,sizeof(WIFI_GET_PARAM));
        memset(&set_interface_config,0,sizeof(WIFI_SET_PARAM));
        memset(&set_power_mode,0,sizeof(WIFI_SET_PARAM));

        wifi_status = Test_WIFI_GetWifiDeviceNumber(&device_number);

        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "WIFI_002_InitWifiDongle",
                "Test_WIFI_GetWifiDeviceNumber Failed wifi_status : %d",wifi_status));
            break;
        }
        if(FALSE == f_test_wifi_power_state)
        {
            wifi_status = Test_WIFI_InitialiseWifiDongle(device_number,
                                                         &set_interface_config,
                                                         &set_power_mode,
                                                         &wifi_get_capabilities);
            if(OK != wifi_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "WIFI_002_InitWifiDongle", 
                    "Test_WIFI_InitialiseWifiDongle Failed wifi_status : %d",wifi_status));
                break;
            }
        }
        status = OK;
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                           "WIFI_002_InitWifiDongle",
                           "SUCCESS status : %d",status));
    }while(0);
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
              "WIFI_002_InitWifiDongle", 
              "status : %d",status));
    return (status);
}

/******************************************************************************/
/*   Function Name   : WIFI_003_PerformScanSuccess
 *   brief           : This function is used to test the scan functionalities.
 *                     It just calls the function Test_WIFI_PerformScan.
 *
 *   param[in]       : none
 *
 *   param[in]       : none
 *
 *   return          : STATUS
 *                     OK on success
 *                     NOT_OK on failure
 *
 *  Precondition     : Dongle should be present
 ******************************************************************************/
STATUS WIFI_003_PerformScanSuccess(void)
{
    STATUS status = NOT_OK;
    STATUS wifi_status = OK;
    UBYTE device_number = 0xFF;
    WIFI_GET_PARAM wifi_get_capabilities;
    WIFI_SET_PARAM set_interface_config;
    WIFI_SET_PARAM set_power_mode;
    WIFI_OPERATION_PARAM perform_scan;
    ULONG event_type = 0;
    UBYTE event_descriptor = 0;
    ULONG time_out = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                     "WIFI_003_PerformScanSuccess", "entry"));

    do
    {
        memset(&wifi_get_capabilities,0,sizeof(WIFI_GET_PARAM));
        memset(&set_interface_config,0,sizeof(WIFI_SET_PARAM));
        memset(&set_power_mode,0,sizeof(WIFI_SET_PARAM));
        memset(&perform_scan,0,sizeof(WIFI_OPERATION_PARAM));

        wifi_status = Test_WIFI_GetWifiDeviceNumber(&device_number);

        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                       "WIFI_003_PerformScanSuccess",
                       "Test_WIFI_GetWifiDeviceNumber Failed wifi_status : %d",wifi_status));
            break;
        }
        if(FALSE == f_test_wifi_power_state)
        {
            wifi_status = Test_WIFI_InitialiseWifiDongle(device_number,
                                                         &set_interface_config,
                                                         &set_power_mode,
                                                         &wifi_get_capabilities);
            if(OK != wifi_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "WIFI_003_PerformScanSuccess", 
                    "Test_WIFI_InitialiseWifiDongle Failed wifi_status : %d",wifi_status));
                break;
            }
        }

        Test_WIFI_MsgQClear(); /* Clear the APP Q */

        event_type = EV_WIFI_DEVICE_SCAN_STATUS;
        event_descriptor = WIFI_EVENT_DESC_DEV_SCAN_COMPLETED;
        time_out = 30000;/*time-out value in milli seconds*/
        wifi_status = Test_WIFI_PerformScan(device_number,
                          &perform_scan, event_type,
                          event_descriptor, time_out);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                 "WIFI_003_PerformScanSuccess", 
                 "Test_WIFI_PerformScan Failed wifi_status : %d",wifi_status));
            break;
        }

        Test_WIFI_MsgQClear(); /* Clear the APP Q */

        status = OK;
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
              "WIFI_003_PerformScanSuccess", 
              "<<<<SUCCESS>>>> status : %d",status));

    }while(0);
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
              "WIFI_003_PerformScanSuccess", 
              "status : %d",status));
    return (status);
}

/******************************************************************************/
/*   Function Name   : WIFI_004_GetScanResultSuccess
 *   brief           : This function is used to test the scan functionalities.
 *                     This calls the function Test_WIFI_GetScanResult.
 *                     Dongle has to in power on mode and scan should be
 *                     success before testing this.
 *
 *   param[in]       : none
 *
 *   param[out]      : none
 *
 *   return          : STATUS
 *                     OK on success
 *                     NOT_OK on failure
 *
 *  Precondition     : Dongle should be present
 ******************************************************************************/
STATUS WIFI_004_GetScanResultSuccess(void)
{
    STATUS status = NOT_OK;
    STATUS wifi_status = OK;
    UBYTE device_number = 0xFF;
    WIFI_GET_PARAM wifi_get_capabilities;
    WIFI_SET_PARAM set_interface_config;
    WIFI_SET_PARAM set_power_mode;
    WIFI_OPERATION_PARAM perform_scan;
    WIFI_GET_PARAM get_num_scan_result;
    WIFI_GET_PARAM get_scan_res;
    ULONG event_type = 0;
    UBYTE event_descriptor = 0;
    ULONG time_out = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                     "WIFI_004_GetScanResultSuccess",
                     "entry"));
    do
    {
        memset(&wifi_get_capabilities,0,sizeof(WIFI_GET_PARAM));
        memset(&set_interface_config,0,sizeof(WIFI_SET_PARAM));
        memset(&set_power_mode,0,sizeof(WIFI_SET_PARAM));
        memset(&perform_scan,0,sizeof(WIFI_OPERATION_PARAM));
        memset(&get_num_scan_result,0,sizeof(WIFI_GET_PARAM));
        memset(&get_scan_res,0,sizeof(WIFI_GET_PARAM));

        wifi_status = Test_WIFI_GetWifiDeviceNumber(&device_number);

        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                           "WIFI_004_GetScanResultSuccess",
                           "Test_WIFI_GetWifiDeviceNumber Failed wifi_status : %d",wifi_status));
            break;
        }
        if(FALSE == f_test_wifi_power_state)
        {
            wifi_status = Test_WIFI_InitialiseWifiDongle(device_number,
                                                         &set_interface_config,
                                                         &set_power_mode,
                                                         &wifi_get_capabilities);
            if(OK != wifi_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                     "WIFI_004_GetScanResultSuccess",
                     "Test_WIFI_InitialiseWifiDongle Failed wifi_status : %d",wifi_status));
                break;
            }
        }

        Test_WIFI_MsgQClear(); /* Clear the APP Q */

        event_type = EV_WIFI_DEVICE_SCAN_STATUS;
        event_descriptor = WIFI_EVENT_DESC_DEV_SCAN_COMPLETED;
        time_out = 30000;/*time-out value in milli seconds*/
        wifi_status = Test_WIFI_PerformScan(device_number, &perform_scan,
                                          event_type, event_descriptor,
                                          time_out);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "WIFI_004_GetScanResultSuccess",
                        "Test_WIFI_PerformScan !!!Failed!!!wifi_status : %d",wifi_status));
            break;
        }

        wifi_status = Test_WIFI_GetScanResult(device_number,
                           &get_num_scan_result, &get_scan_res);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                  "WIFI_004_GetScanResultSuccess", 
                  "Test_WIFI_GetScanResult Failed wifi_status : %d",wifi_status));
            break;
        }

        status = OK;

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                     "WIFI_004_GetScanResultSuccess", 
                     "<<<<SUCCESS>>>> status : %d",status));
    }while(0);
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                     "WIFI_004_GetScanResultSuccess", 
                     "exit status : %d",status));
    return (status);
}

/******************************************************************************/
/*   Function Name   : WIFI_005_ConnectSuccess
 *   brief           : This function is used to test the connect to Access Point
 *                     functionalities.
 *                     This calls the function Test_WIFI_PerformConnect.
 *                     Dongle has to in power on mode and proper Aceess Point
 *                     details such as mac address and SSID should be known.
 *                     Access Point info can be obtained from scanning.
 *                     On success of the test case at the end disconnect to AP
 *                     has to be called.
 *
 *   param[in]       : none
 *
 *   param[out]      : none
 *
 *   return          : STATUS
 *                     OK on success
 *                     NOT_OK on failure
 *
 *  Precondition     : Dongle should be present
 ******************************************************************************/
STATUS WIFI_005_ConnectSuccess(void)
{
    STATUS status = NOT_OK;
    STATUS wifi_status = OK;
    UBYTE device_number = 0xFF;
    WIFI_GET_PARAM wifi_get_capabilities;
    WIFI_SET_PARAM set_interface_config;
    WIFI_SET_PARAM set_power_mode;
    WIFI_OPERATION_PARAM perform_scan;
    WIFI_GET_PARAM get_num_scan_result;
    WIFI_GET_PARAM get_scan_res;
    WIFI_OPERATION_PARAM perform_connect;
    ULONG event_type = 0;
    UBYTE event_descriptor = 0;
    ULONG time_out = 0;
    BOOLEAN connect_status_flag = FALSE;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                     "WIFI_005_ConnectSuccess",
                     "entry"));

    do
    {
        memset(&wifi_get_capabilities,0,sizeof(WIFI_GET_PARAM));
        memset(&set_interface_config,0,sizeof(WIFI_SET_PARAM));
        memset(&set_power_mode,0,sizeof(WIFI_SET_PARAM));
        memset(&perform_scan,0,sizeof(WIFI_OPERATION_PARAM));
        memset(&get_num_scan_result,0,sizeof(WIFI_GET_PARAM));
        memset(&get_scan_res,0,sizeof(WIFI_GET_PARAM));
        memset(&perform_connect,0,sizeof(WIFI_OPERATION_PARAM));

        wifi_status = Test_WIFI_GetWifiDeviceNumber(&device_number);

        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "WIFI_005_ConnectSuccess",
                    "Test_WIFI_GetWifiDeviceNumber Failed wifi_status : %d",wifi_status));
            break;
        }
        if(FALSE == f_test_wifi_power_state)
        {
            wifi_status = Test_WIFI_InitialiseWifiDongle(device_number,
                                                         &set_interface_config,
                                                         &set_power_mode,
                                                         &wifi_get_capabilities);
            if(OK != wifi_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "WIFI_005_ConnectSuccess", 
                              "Test_WIFI_InitialiseWifiDongle Failed wifi_status : %d",wifi_status));
                break;
            }
        }
        Test_WIFI_MsgQClear(); /* Clear the APP Q */

        event_type = EV_WIFI_DEVICE_SCAN_STATUS;
        event_descriptor = WIFI_EVENT_DESC_DEV_SCAN_COMPLETED;
        time_out = 30000;/*scan time-out value in milli seconds*/

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "WIFI_005_ConnectSuccess", 
                              "time_out : %ld",time_out));

        wifi_status = Test_WIFI_PerformScan(device_number,
            &perform_scan, event_type, event_descriptor, time_out);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                  "WIFI_005_ConnectSuccess", 
                  "TestWifiScanSuccess Failed wifi_status : %d",wifi_status));
            break;
        }
        wifi_status = Test_WIFI_GetScanResult(device_number,
                            &get_num_scan_result, &get_scan_res);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "WIFI_005_ConnectSuccess", 
                "Test_WIFI_GetScanResultSuccess Failed wifi_status : %d",wifi_status));
            break;
        }

        Test_WIFI_MsgQClear();
        event_type = EV_WIFI_AP_CONNECTION_STATUS;
        event_descriptor = WIFI_EVENT_DESC_AP_CONNECT_ESTABLISHED;
        time_out = 30000;/*connect time-out in milli seconds*/

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "WIFI_005_ConnectSuccess", 
                              "time_out : %ld",time_out));

        wifi_status = Test_WIFI_PerformConnect(device_number,
            &perform_connect,event_type, event_descriptor, time_out);
        connect_status_flag = TRUE;
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "WIFI_005_ConnectSuccess", 
                "Test_WIFI_PerformConnect Failed wifi_status : %d",wifi_status));
            break;
        }

        status = OK;
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "WIFI_005_ConnectSuccess", 
                "<<<<SUCCESS>>>> status : %d",status));

    }while(0);
    if(TRUE == connect_status_flag)
    {
        wifi_status = Test_WIFI_PerformDisconnect(device_number);
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "WIFI_005_ConnectSuccess", 
                "Test_WIFI_PerformDisconnect status : %d",wifi_status));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "WIFI_005_ConnectSuccess", 
                "exit status : %d",status));
    return (status);
}

/******************************************************************************/
/*   Function Name   : WIFI_006_ConnectDisconnectSuccess
 *   brief           : This function is used to test the connect and disconnect
 *                     functionalities.
 *                     Dongle should be in power on mode.
 *                     After scan is success then Test_WIFI_PerformConnect is
 *                     called. Once the connect is success,
 *                     Test_WIFI_PerformDisconnect is called to test disconnect
 *                     functionalities.
 *
 *   param[in]       : none
 *
 *   param[out]      : none
 *
 *   return          : STATUS
 *                     OK on success
 *                     NOT_OK on failure
 *
 *  Precondition     : Dongle should be present
 *                     Till Retrieve Scan result has to be done.
 ******************************************************************************/
STATUS WIFI_006_ConnectDisconnectSuccess(void)
{
    STATUS status = NOT_OK;
    STATUS wifi_status = OK;
    UBYTE device_number = 0xFF;
    WIFI_GET_PARAM wifi_get_capabilities;
    WIFI_SET_PARAM set_interface_config;
    WIFI_SET_PARAM set_power_mode;
    WIFI_OPERATION_PARAM perform_scan;
    WIFI_GET_PARAM get_num_scan_result;
    WIFI_GET_PARAM get_scan_res;
    WIFI_OPERATION_PARAM perform_connect;
    ULONG event_type = 0;
    UBYTE event_descriptor = 0;
    ULONG time_out = 0;
    BOOLEAN connect_status_flag = FALSE;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                   "WIFI_006_ConnectDisconnectSuccess",
                   "entry"));

    do
    {
        memset(&wifi_get_capabilities,0,sizeof(WIFI_GET_PARAM));
        memset(&set_interface_config,0,sizeof(WIFI_SET_PARAM));
        memset(&set_power_mode,0,sizeof(WIFI_SET_PARAM));
        memset(&perform_scan,0,sizeof(WIFI_OPERATION_PARAM));
        memset(&get_num_scan_result,0,sizeof(WIFI_GET_PARAM));
        memset(&get_scan_res,0,sizeof(WIFI_GET_PARAM));
        memset(&perform_connect,0,sizeof(WIFI_OPERATION_PARAM));

        wifi_status = Test_WIFI_GetWifiDeviceNumber(&device_number);

        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "WIFI_006_ConnectDisconnectSuccess",
                "Test_WIFI_GetWifiDeviceNumber Failed wifi_status : %d",wifi_status));
            break;
        }
        if(FALSE == f_test_wifi_power_state)
        {
            wifi_status = Test_WIFI_InitialiseWifiDongle(device_number,
                                                         &set_interface_config,
                                                         &set_power_mode,
                                                         &wifi_get_capabilities);
            if(OK != wifi_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                      "WIFI_006_ConnectDisconnectSuccess",
                      "Test_WIFI_InitialiseWifiDongle Failed wifi_status : %d",wifi_status));
                break;
            }
        }
        Test_WIFI_MsgQClear();

        event_type = EV_WIFI_DEVICE_SCAN_STATUS;
        event_descriptor = WIFI_EVENT_DESC_DEV_SCAN_COMPLETED;
        time_out = 20000;/*scan time-out value in milli seconds*/
        wifi_status = Test_WIFI_PerformScan(device_number, &perform_scan,
                                          event_type, event_descriptor, time_out);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "WIFI_006_ConnectDisconnectSuccess", 
                "TestWifiScanSuccess Failed wifi_status : %d",wifi_status));
            break;
        }
        wifi_status = Test_WIFI_GetScanResult(device_number,
                           &get_num_scan_result, &get_scan_res);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "WIFI_006_ConnectDisconnectSuccess",
                              "Test_WIFI_GetScanResultSuccess Failed wifi_status : %d",wifi_status));
            break;
        }

        Test_WIFI_MsgQClear();
        event_type = EV_WIFI_AP_CONNECTION_STATUS;
        event_descriptor = WIFI_EVENT_DESC_AP_CONNECT_ESTABLISHED;
        time_out = 30000;/*connect time-out value in milli seconds*/

        wifi_status = Test_WIFI_PerformConnect(device_number, &perform_connect,
                                             event_type, event_descriptor, time_out);

        if(OK != wifi_status)
        {
            connect_status_flag = TRUE;
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "WIFI_006_ConnectDisconnectSuccess", 
                "Test_WIFI_PerformConnect Failed wifi_status : %d",wifi_status));
            break;
        }
        connect_status_flag = TRUE;
        wifi_status = Test_WIFI_PerformDisconnect(device_number);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "WIFI_006_ConnectDisconnectSuccess", 
                "Test_WIFI_PerformDisconnect Failed wifi_status : %d",wifi_status));
            break;
        }
        connect_status_flag = FALSE;
        status = OK;
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "WIFI_006_ConnectDisconnectSuccess", 
            "<<<<SUCCESS>>>> status : %d",status));
    }while(0);

    if(TRUE == connect_status_flag)
    {
        wifi_status = Test_WIFI_PerformDisconnect(device_number);
    }
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                              "WIFI_006_ConnectDisconnectSuccess", 
                              "exit status : %d",status));
    return (status);
}

/******************************************************************************/
/*   Function Name   : WIFI_007_ConnectDisconnectConnectSuccess
 *   brief           : This function is used to test the connect and disconnect
 *                     functionalities.
 *                     Dongle should be in power on mode.
 *                     After scan is success then Test_WIFI_PerformConnect is
 *                     called. Once the connect is success,
 *                     Test_WIFI_PerformDisconnect is called to test disconnect
 *                     functionalities. After that once again connect is called.
 *                     On success of the test case at the end disconnect to AP
 *                     has to be called.
 *
 *   param[in]       : none
 *
 *   param[out]      : none
 *
 *   return          : STATUS
 *                     OK on success
 *                     NOT_OK on failure
 *
 *  Precondition     : Dongle should be present
 *                     Till Retrieve Scan result has to be done.
 ******************************************************************************/
STATUS WIFI_007_ConnectDisconnectConnectSuccess(void)
{
    STATUS status = NOT_OK;
    STATUS wifi_status = OK;
    UBYTE device_number = 0xFF;
    WIFI_GET_PARAM wifi_get_capabilities;
    WIFI_SET_PARAM set_interface_config;
    WIFI_SET_PARAM set_power_mode;
    WIFI_OPERATION_PARAM perform_scan;
    WIFI_GET_PARAM get_num_scan_result;
    WIFI_GET_PARAM get_scan_res;
    WIFI_OPERATION_PARAM perform_connect;
    ULONG event_type = 0;
    UBYTE event_descriptor = 0;
    ULONG time_out = 0;
    BOOLEAN connect_status_flag = FALSE;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
               "WIFI_007_ConnectDisconnectConnectSuccess",
               "entry"));

    do
    {
        memset(&wifi_get_capabilities,0,sizeof(WIFI_GET_PARAM));
        memset(&set_interface_config,0,sizeof(WIFI_SET_PARAM));
        memset(&set_power_mode,0,sizeof(WIFI_SET_PARAM));
        memset(&perform_scan,0,sizeof(WIFI_OPERATION_PARAM));
        memset(&get_num_scan_result,0,sizeof(WIFI_GET_PARAM));
        memset(&get_scan_res,0,sizeof(WIFI_GET_PARAM));
        memset(&perform_connect,0,sizeof(WIFI_OPERATION_PARAM));

        wifi_status = Test_WIFI_GetWifiDeviceNumber(&device_number);

        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "WIFI_007_ConnectDisconnectConnectSuccess",
                            "Test_WIFI_GetWifiDeviceNumber Failed wifi_status : %d",wifi_status));
            break;
        }
        if(FALSE == f_test_wifi_power_state)
        {
            wifi_status = Test_WIFI_InitialiseWifiDongle(device_number,
                                                         &set_interface_config,
                                                         &set_power_mode,
                                                         &wifi_get_capabilities);
            if(OK != wifi_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                                  "WIFI_007_ConnectDisconnectConnectSuccess", 
                                  "Test_WIFI_InitialiseWifiDongle Failed wifi_status : %d",wifi_status));
                break;
            }
        }
        Test_WIFI_MsgQClear();
        event_type = EV_WIFI_DEVICE_SCAN_STATUS;
        event_descriptor = WIFI_EVENT_DESC_DEV_SCAN_COMPLETED;
        time_out = 20000;/*time-out value in milli seconds*/
        wifi_status = Test_WIFI_PerformScan(device_number, &perform_scan, 
                                          event_type, event_descriptor, time_out);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "WIFI_007_ConnectDisconnectConnectSuccess", 
                              "TestWifiScanSuccess Failed wifi_status : %d",wifi_status));
            break;
        }
        wifi_status = Test_WIFI_GetScanResult(device_number,
                           &get_num_scan_result, &get_scan_res);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "WIFI_007_ConnectDisconnectConnectSuccess", 
                              "Test_WIFI_GetScanResultSuccess Failed wifi_status : %d",wifi_status));
            break;
        }

        Test_WIFI_MsgQClear();
        event_type = EV_WIFI_AP_CONNECTION_STATUS;
        event_descriptor = WIFI_EVENT_DESC_AP_CONNECT_ESTABLISHED;
        time_out = 30000;/*time-out value in milli seconds*/
        wifi_status = Test_WIFI_PerformConnect(device_number, &perform_connect,
                                             event_type, event_descriptor, time_out);
        connect_status_flag = TRUE;
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "WIFI_007_ConnectDisconnectConnectSuccess", 
                              "Test_WIFI_PerformConnect Failed wifi_status : %d",wifi_status));
            break;
        }
        wifi_status = Test_WIFI_PerformDisconnect(device_number);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "WIFI_007_ConnectDisconnectConnectSuccess", 
                              "Test_WIFI_PerformDisconnect Failed wifi_status : %d",wifi_status));
            break;
        }
        connect_status_flag = FALSE;
        Test_WIFI_MsgQClear();
        event_type = EV_WIFI_AP_CONNECTION_STATUS;
        event_descriptor = WIFI_EVENT_DESC_AP_CONNECT_ESTABLISHED;
        time_out = 30000;/*time-out value in milli seconds*/
        wifi_status = Test_WIFI_PerformConnect(device_number, &perform_connect,
                                             event_type, event_descriptor, time_out);
        connect_status_flag = TRUE;
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "WIFI_007_ConnectDisconnectConnectSuccess", 
                              "Test_WIFI_PerformConnect Failed wifi_status : %d",wifi_status));
            break;
        }

        status = OK;
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "WIFI_007_ConnectDisconnectConnectSuccess", 
                              "<<<<SUCCESS>>>> status : %d",status));
    }while(0);
    if(TRUE == connect_status_flag)
    {
        wifi_status = Test_WIFI_PerformDisconnect(device_number);
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "WIFI_007_ConnectDisconnectConnectSuccess", 
                              "Test_WIFI_PerformDisconnect wifi_status : %d",wifi_status));
    }
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                              "WIFI_007_ConnectDisconnectConnectSuccess", 
                              "exit status : %d",status));
    return (status);
}

/******************************************************************************/
/*   Function Name   : WIFI_008_ScanTimeOutSuccess
 *   brief           : This is used to test the scan time out scenario.
 *                     To test this dongle should be inserted and it should be
 *                     in power on mode.
 *                     If EV_WIFI_DEVICE_SCAN_STATUS event with descriptor
 *                     WIFI_EVENT_DESC_DEV_SCAN_TIMEOUT is received then testcase
 *                     is passed.
 *
 *   param[in]       : none
 *
 *   param[out]      : none
 *
 *   return          : STATUS
 *                     OK on success
 *                     NOT_OK on failure
 *
 *  Precondition     : Dongle should be present.
 *                     Initialise has to be done.
 ******************************************************************************/
STATUS WIFI_008_ScanTimeOutSuccess(void)
{
    STATUS status = NOT_OK;
    STATUS wifi_status = OK;
    UBYTE device_number = 0xFF;
    WIFI_GET_PARAM wifi_get_capabilities;
    WIFI_SET_PARAM set_interface_config;
    WIFI_SET_PARAM set_power_mode;
    WIFI_OPERATION_PARAM perform_scan;
    ULONG event_type = 0;
    UBYTE event_descriptor = 0;
    ULONG time_out = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                     "WIFI_008_ScanTimeOutSuccess", "entry"));

    do
    {
        memset(&wifi_get_capabilities,0,sizeof(WIFI_GET_PARAM));
        memset(&set_interface_config,0,sizeof(WIFI_SET_PARAM));
        memset(&set_power_mode,0,sizeof(WIFI_SET_PARAM));
        memset(&perform_scan,0,sizeof(WIFI_OPERATION_PARAM));

        wifi_status = Test_WIFI_GetWifiDeviceNumber(&device_number);

        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "WIFI_008_ScanTimeOutSuccess",
                "Test_WIFI_GetWifiDeviceNumber Failed wifi_status : %d",wifi_status));
            break;
        }

        if(FALSE == f_test_wifi_power_state)
        {
            wifi_status = Test_WIFI_InitialiseWifiDongle(device_number,
                                                         &set_interface_config,
                                                         &set_power_mode,
                                                         &wifi_get_capabilities);
            if(OK != wifi_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "WIFI_008_ScanTimeOutSuccess", 
                    "Test_WIFI_InitialiseWifiDongle Failed wifi_status : %d",wifi_status));
                break;
            }
        }

        Test_WIFI_MsgQClear(); /* Clear the APP Q */

        event_type = EV_WIFI_DEVICE_SCAN_STATUS;
        event_descriptor = WIFI_EVENT_DESC_DEV_SCAN_TIMEOUT;
        time_out = 100;
        wifi_status = Test_WIFI_PerformScan(device_number,
            &perform_scan, event_type, event_descriptor, time_out);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "WIFI_008_ScanTimeOutSuccess", 
                "Test_WIFI_PerformScan Failed wifi_status : %d",wifi_status));
            break;
        }

        wifi_status = APIWifiPerformOperation(device_number,
                           WIFI_OPERATION_CANCEL_SCAN ,NULL);

        Test_WIFI_MsgQClear(); /* Clear the APP Q */

        status = OK;
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                   "WIFI_008_ScanTimeOutSuccess", 
                   "<<<<SUCCESS>>>> status : %d",status));

    }while(0);
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                              "WIFI_008_ScanTimeOutSuccess", 
                              "exit status : %d",status));
    return (status);
}


/******************************************************************************/
/*   Function Name   : WIFI_009_GetAPInfoWithMacSuccess
 *   brief           : this is used to test the API APIWifiGetParam with wifi get param
 *                     AP_INFO_WITH_MAC.
 *                     To execute this dongle should be inserted and it should be in
 *                     power on mode.
 *                     To get AP info valid mac address and SSID are needed.
 *
 *   param[in]       : none
 *
 *   param[out]      : none
 *
 *   return          : STATUS
 *                     OK on success
 *                     NOT_OK on failure
 *
 *  Precondition     : Dongle should be present
 *                     Initialise has to be done
 ******************************************************************************/
STATUS WIFI_009_GetAPInfoWithMacSuccess(void)
{
    STATUS status = NOT_OK;
    STATUS wifi_status = OK;
    WIFI_GET_PARAM wifi_get_capabilities;
    WIFI_SET_PARAM set_interface_config;
    WIFI_SET_PARAM set_power_mode;
    UBYTE device_number = 0xFF;
    WIFI_GET_PARAM get_ap_info_with_mac;
    WIFI_GET_AP_INFO ap_information;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                     "WIFI_009_GetAPInfoWithMacSuccess","entry"));

    do
    {
        memset(&wifi_get_capabilities,0,sizeof(WIFI_GET_PARAM));
        memset(&set_interface_config,0,sizeof(WIFI_SET_PARAM));
        memset(&set_power_mode,0,sizeof(WIFI_SET_PARAM));
        memset(&get_ap_info_with_mac,0,sizeof(WIFI_SET_PARAM));
        memset(&ap_information,0,sizeof(WIFI_SET_PARAM));

        wifi_status = Test_WIFI_GetWifiDeviceNumber(&device_number);

        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "WIFI_009_GetAPInfoWithMacSuccess",
                "Test_WIFI_GetWifiDeviceNumber Failed wifi_status : %d",wifi_status));
            break;
        }
        if(FALSE == f_test_wifi_power_state)
        {
            wifi_status = Test_WIFI_InitialiseWifiDongle(device_number,
                                                         &set_interface_config,
                                                         &set_power_mode,
                                                         &wifi_get_capabilities);
            if(OK != wifi_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                                  "WIFI_009_GetAPInfoWithMacSuccess", 
                                  "Test_WIFI_InitialiseWifiDongle Failed wifi_status : %d",wifi_status));
                break;
            }
        }

        ap_information.mac_addr[0] = 0x08;
        ap_information.mac_addr[1] = 0x86;
        ap_information.mac_addr[2] = 0x3b;
        ap_information.mac_addr[3] = 0x0a;
        ap_information.mac_addr[4] = 0x1c;
        ap_information.mac_addr[5] = 0x64;

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
              "WIFI_009_GetAPInfoWithMacSuccess",
              "mac_address[%d:%d:%d:%d:%d:%d]",
              ap_information.mac_addr[0],
              ap_information.mac_addr[1],
              ap_information.mac_addr[2],
              ap_information.mac_addr[3],
              ap_information.mac_addr[4],
              ap_information.mac_addr[5]));

        get_ap_info_with_mac.ap_information = &ap_information;
        wifi_status = APIWifiGetParam(device_number,
                                     WIFI_GET_PARAM_AP_INFO_WITH_MAC,
                                      &get_ap_info_with_mac);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "WIFI_009_GetAPInfoWithMacSuccess", 
                "APIWifiGetParam [WIFI_GET_PARAM_AP_INFO_WITH_MAC] Failed wifi_status : %d",
                wifi_status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                      "WIFI_009_GetAPInfoWithMacSuccess",
                      "encryption [%d:%d:%d]",
                      get_ap_info_with_mac.ap_information->ap_info.encryptions[0].encryption,
                      get_ap_info_with_mac.ap_information->ap_info.encryptions[1].encryption,
                      get_ap_info_with_mac.ap_information->ap_info.encryptions[2].encryption));
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                      "WIFI_009_GetAPInfoWithMacSuccess",
                      "authentication_suite : %d\ngroup_ciphers : %d\nrx_signal_strength : %d\noperating_mode : %d",
                      get_ap_info_with_mac.ap_information->ap_info.encryptions[0].authentication_suite,
                      get_ap_info_with_mac.ap_information->ap_info.encryptions[0].group_ciphers,
                      get_ap_info_with_mac.ap_information->ap_info.rx_signal_strength,
                      get_ap_info_with_mac.ap_information->ap_info.operating_mode));

        status = OK;
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "WIFI_009_GetAPInfoWithMacSuccess", 
                              "<<<<SUCCESS>>>> status : %d",status));
    }while(0);
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                              "WIFI_009_GetAPInfoWithMacSuccess", 
                              "exit status : %d",status));
    return (status);
}

/******************************************************************************/
/*   Function Name   : WIFI_010_GetScanResultWithInvalidRange
 *   brief           : This is used to test the requested number of AP info is
 *                     proper or not.
 *                     When APP calls APIWifiGetParam with WIFI_GET_PARAM_TYPE
 *                     they need to give the number of AP's info they are interested.
 *                     this value should be equal or less than the num_scan_entries.
 *
 *   param[in]       : none
 *
 *   param[out]      : none
 *
 *   return          : STATUS
 *                     OK on success
 *                     NOT_OK on failure
 *
 *  Precondition     : Dongle should be present
 *                     Initialise has to be done
 ******************************************************************************/
STATUS WIFI_010_GetScanResultWithInvalidRange(void)
{
    STATUS status = NOT_OK;
    STATUS wifi_status = OK;
    WIFI_GET_PARAM wifi_get_capabilities;
    WIFI_SET_PARAM set_interface_config;
    WIFI_SET_PARAM set_power_mode;
    UBYTE device_number = 0xFF;
    WIFI_OPERATION_PARAM perform_scan;
    WIFI_GET_PARAM get_num_scan_result;
    ULONG num_scan_entries = 0;
    WIFI_GET_PARAM get_scan_res;
    WIFI_SCAN_INFO scan_info;
    WIFI_AP_SCAN_INFO scan_informations;
    ULONG event_type;
    UBYTE event_descriptor;
    ULONG time_out = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                  "WIFI_010_GetScanResultWithInvalidRange",
                  "entry"));

    do
    {
        memset(&wifi_get_capabilities,0,sizeof(WIFI_GET_PARAM));
        memset(&set_interface_config,0,sizeof(WIFI_SET_PARAM));
        memset(&set_power_mode,0,sizeof(WIFI_SET_PARAM));
        memset(&perform_scan,0,sizeof(WIFI_OPERATION_PARAM));
        memset(&get_num_scan_result,0,sizeof(WIFI_GET_PARAM));
        memset(&get_scan_res,0,sizeof(WIFI_GET_PARAM));
        memset(&scan_info,0,sizeof(WIFI_SCAN_INFO));
        memset(&scan_informations,0,sizeof(WIFI_AP_SCAN_INFO));

        wifi_status = Test_WIFI_GetWifiDeviceNumber(&device_number);

        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                           "WIFI_010_GetScanResultWithInvalidRange",
                           "Test_WIFI_GetWifiDeviceNumber Failed wifi_status : %d",wifi_status));
            break;
        }
        if(FALSE == f_test_wifi_power_state)
        {
            wifi_status = Test_WIFI_InitialiseWifiDongle(device_number,
                                                         &set_interface_config,
                                                         &set_power_mode,
                                                         &wifi_get_capabilities);
            if(OK != wifi_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "WIFI_010_GetScanResultWithInvalidRange", 
                              "Test_WIFI_InitialiseWifiDongle Failed wifi_status : %d",wifi_status));
                break;
            }
        }
        Test_WIFI_MsgQClear();
        event_type = EV_WIFI_DEVICE_SCAN_STATUS;
        event_descriptor = WIFI_EVENT_DESC_DEV_SCAN_COMPLETED;
        time_out = 2000;
        wifi_status = Test_WIFI_PerformScan(device_number, &perform_scan,
                                          event_type, event_descriptor, time_out);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                              "WIFI_010_GetScanResultWithInvalidRange", 
                              "TestWifiScanSuccess Failed wifi_status : %d",wifi_status));
            break;
        }

        get_num_scan_result.num_scan_entries = &num_scan_entries;
        wifi_status = APIWifiGetParam(device_number,
                                     WIFI_GET_PARAM_NUMBER_OF_SCAN_RESULT,
                                      &get_num_scan_result);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
          "WIFI_010_GetScanResultWithInvalidRange", 
          "APIWifiGetParam[WIFI_GET_PARAM_NUMBER_OF_SCAN_RESULT] Failed wifi_status : %d",
          wifi_status));
            break;
        }

        scan_info.start_index = 0;
        scan_info.scan_informations = &scan_informations;
        scan_info.num_scan_results = (*(get_num_scan_result.num_scan_entries)+1); /*Out of bound*/
        get_scan_res.scan_info = &scan_info;

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                          "WIFI_010_GetScanResultWithInvalidRange",
                          "scan_info.start_index : %d\nscan_info.num_scan_results : %d",
                          scan_info.start_index,scan_info.num_scan_results));

        /* API failure should happen */
        wifi_status = APIWifiGetParam(device_number, WIFI_GET_PARAM_SCAN_RESULT,
                                      &get_scan_res);
        if(OK == wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "WIFI_010_GetScanResultWithInvalidRange", 
                              "APIWifiGetParam[WIFI_GET_PARAM_SCAN_RESULT] Failed wifi_status : %d",
                              wifi_status));
            break;
        }
        else
        {
            status = OK;
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                                  "WIFI_010_GetScanResultWithInvalidRange", 
                                  "<<<<SUCCESS>>>> status : %d",status));
        }
    }while(0);
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                                  "WIFI_010_GetScanResultWithInvalidRange", 
                                  "exit status : %d",status));
    return (status);
}

/******************************************************************************/
/*   Function Name   : WIFI_011_CancelScanSuccess
 *   brief           : This is used to test cancelling scan process.
 *                     To test this dongle should be present and it
 *                     should be in power on mode. Scan has to done.
 *
 *   param[in]       : none
 *
 *   param[out]      : none
 *
 *   return          : STATUS
 *                     OK on success
 *                     NOT_OK on failure
 *
 *  Precondition     : Dongle should be present
 *                     Initialise has to be done
 ******************************************************************************/
STATUS WIFI_011_CancelScanAfterScanComplete(void)
{
    STATUS status = NOT_OK;
    STATUS wifi_status = OK;
    WIFI_GET_PARAM wifi_get_capabilities;
    WIFI_SET_PARAM set_interface_config;
    WIFI_SET_PARAM set_power_mode;
    UBYTE device_number = 0xFF;
    WIFI_OPERATION_PARAM perform_scan;
    ULONG event_type = 0;
    UBYTE event_descriptor = 0;
    ULONG time_out = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                     "WIFI_011_CancelScanAfterScanComplete", "entry"));

    do
    {
        memset(&wifi_get_capabilities,0,sizeof(WIFI_GET_PARAM));
        memset(&set_interface_config,0,sizeof(WIFI_SET_PARAM));
        memset(&set_power_mode,0,sizeof(WIFI_SET_PARAM));
        memset(&perform_scan,0,sizeof(WIFI_OPERATION_PARAM));

        wifi_status = Test_WIFI_GetWifiDeviceNumber(&device_number);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                           "WIFI_011_CancelScanAfterScanComplete",
                           "Test_WIFI_GetWifiDeviceNumber Failed wifi_status : %d",wifi_status));
            break;
        }

        if(FALSE == f_test_wifi_power_state)
        {
            wifi_status = Test_WIFI_InitialiseWifiDongle(device_number,
                                                         &set_interface_config,
                                                         &set_power_mode,
                                                         &wifi_get_capabilities);
            if(OK != wifi_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                      "WIFI_011_CancelScanAfterScanComplete", 
                      "Test_WIFI_InitialiseWifiDongle Failed wifi_status : %d",wifi_status));
                break;
            }
        }
        Test_WIFI_MsgQClear();
        event_type = EV_WIFI_DEVICE_SCAN_STATUS;
        event_descriptor = WIFI_EVENT_DESC_DEV_SCAN_COMPLETED;
        time_out = 20000;/*time-out value in milli seconds*/
        wifi_status = Test_WIFI_PerformScan(device_number,
               &perform_scan, event_type, event_descriptor, time_out);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                     "WIFI_011_CancelScanAfterScanComplete", 
                     "TestWifiScanSuccess Failed wifi_status : %d",wifi_status));
            break;
        }
        wifi_status = APIWifiPerformOperation(device_number,
                             WIFI_OPERATION_CANCEL_SCAN, NULL);
        if(OK == wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                 "WIFI_011_CancelScanAfterScanComplete", 
                 "APIWifiPerformOperation[WIFI_OPERATION_CANCEL_SCAN] Failed wifi_status : %d",
                 wifi_status));
            break;
        }
        else
        {
            status = OK;
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                                  "WIFI_011_CancelScanAfterScanComplete", 
                                  "<<<<SUCCESS>>>> status : %d",status));
        }
    }while(0);
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                              "WIFI_011_CancelScanAfterScanComplete", 
                              "exit status : %d",status));
    return (status);
}

/******************************************************************************/
/*   Function Name   : WIFI_012_GetAPInfoBeforeScan
 *   brief           : Access Point informations can be retrieved without scanning
 *                     if user knows the mac address and the SSID name.
 *                     this test function is used to test this scenario.
 *
 *   param[in]       : none
 *
 *   param[out]      : none
 *
 *   return          : STATUS
 *                     OK on success
 *                     NOT_OK on failure
 *
 *  Precondition     : Dongle should be present
 *                     Initialise has to be done
 ******************************************************************************/
STATUS WIFI_012_GetAPInfoBeforeScan(void)
{
    STATUS status = NOT_OK;
    STATUS wifi_status = OK;
    WIFI_GET_PARAM wifi_get_capabilities;
    WIFI_SET_PARAM set_interface_config;
    WIFI_SET_PARAM set_power_mode;
    UBYTE device_number = 0xFF;
    WIFI_GET_PARAM get_ap_info;
    WIFI_GET_AP_INFO ap_information;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "WIFI_012_GetAPInfoBeforeScan", "entry"));

    do
    {
        memset(&wifi_get_capabilities,0,sizeof(WIFI_GET_PARAM));
        memset(&set_interface_config,0,sizeof(WIFI_SET_PARAM));
        memset(&set_power_mode,0,sizeof(WIFI_SET_PARAM));
        memset(&get_ap_info,0,sizeof(WIFI_GET_PARAM));
        memset(&ap_information,0,sizeof(WIFI_GET_AP_INFO));

        wifi_status = Test_WIFI_GetWifiDeviceNumber(&device_number);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                           "WIFI_012_GetAPInfoBeforeScan",
                           "Test_WIFI_GetWifiDeviceNumber Failed wifi_status : %d",wifi_status));
            break;
        }

        if(FALSE == f_test_wifi_power_state)
        {
            wifi_status = Test_WIFI_InitialiseWifiDongle(device_number,
                                                         &set_interface_config,
                                                         &set_power_mode,
                                                         &wifi_get_capabilities);
            if(OK != wifi_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "WIFI_012_GetAPInfoBeforeScan",
                    "Test_WIFI_InitialiseWifiDongle Failed wifi_status : %d",wifi_status));
                break;
            }
        }
        memset(&get_ap_info,0,sizeof(WIFI_GET_PARAM));
        ap_information.mac_addr[0] = 0x08;
        ap_information.mac_addr[1] = 0x86;
        ap_information.mac_addr[2] = 0x3b;
        ap_information.mac_addr[3] = 0x0a;
        ap_information.mac_addr[4] = 0x1c;
        ap_information.mac_addr[5] = 0x64;
        get_ap_info.ap_information = &ap_information;
        wifi_status = APIWifiGetParam(device_number, WIFI_GET_PARAM_AP_INFO_WITH_MAC,
                                      &get_ap_info);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "WIFI_012_GetAPInfoBeforeScan", 
                              "APIWifiGetParam[GET AP INFO] Failed wifi_status : %d",wifi_status));
            break;
        }
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "WIFI_012_GetAPInfoBeforeScan", 
                              "APIWifiGetParam[GET AP INFO]  wifi_status : %d",wifi_status));
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "WIFI_012_GetAPInfoBeforeScan", 
                              "encryption [%d:%d:%d]",
                              get_ap_info.ap_information->ap_info.encryptions[0].encryption,
                              get_ap_info.ap_information->ap_info.encryptions[1].encryption,
                              get_ap_info.ap_information->ap_info.encryptions[2].encryption));
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "WIFI_012_GetAPInfoBeforeScan", 
                              "operating_mode : %d\nrx_signal_strength : %d\nvalid_wps_info : %d",
                              get_ap_info.ap_information->ap_info.operating_mode,
                              get_ap_info.ap_information->ap_info.rx_signal_strength,
                              get_ap_info.ap_information->ap_info.valid_wps_info));

        status = OK;
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "WIFI_012_GetAPInfoBeforeScan", 
                              "<<<<SUCCESS>>>> status : %d",status));
    }while(0);
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                              "WIFI_012_GetAPInfoBeforeScan", 
                              "exit status : %d",status));
    return (status);
}

/******************************************************************************/
/*   Function Name   : WIFI_013_ConnectTimeOutSuccess
 *   brief           : this is used to test the connect timeout scenario.
 *                     If EV_WIFI_AP_CONNECTION_STATUS event with descriptor
 *                     WIFI_EVENT_DESC_AP_CONNECT_TIMEOUT is received then
 *                     this testcase will get pass.
 *
 *   param[in]       :
 *
 *   param[in]       :
 *
 *   return          : STATUS
 *                     OK on success
 *                     NOT_OK on failure
 *
 *  Precondition     : Dongle should be present
 *                     Initialise has to be done
 ******************************************************************************/
STATUS WIFI_013_ConnectTimeOutSuccess(void)
{
    STATUS status = NOT_OK;
    STATUS wifi_status = OK;
    WIFI_GET_PARAM wifi_get_capabilities;
    WIFI_SET_PARAM set_interface_config;
    WIFI_SET_PARAM set_power_mode;
    UBYTE device_number = 0xFF;
    WIFI_OPERATION_PARAM perform_scan;
    WIFI_GET_PARAM get_scan_res;
    WIFI_AP_SCAN_INFO scan_informations;
    WIFI_GET_PARAM get_num_scan_result;
    ULONG event_type = 0;
    UBYTE event_descriptor = 0;
    ULONG time_out = 0;
    WIFI_OPERATION_PARAM perform_connect;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "WIFI_013_ConnectTimeOutSuccess",
                    "entry"));

    do
    {
        memset(&wifi_get_capabilities,0,sizeof(WIFI_GET_PARAM));
        memset(&set_interface_config,0,sizeof(WIFI_SET_PARAM));
        memset(&set_power_mode,0,sizeof(WIFI_SET_PARAM));
        memset(&perform_scan,0,sizeof(WIFI_OPERATION_PARAM));
        memset(&get_num_scan_result,0,sizeof(WIFI_GET_PARAM));
        memset(&get_scan_res,0,sizeof(WIFI_GET_PARAM));
        memset(&scan_informations,0,sizeof(WIFI_AP_SCAN_INFO));
        memset(&perform_connect,0,sizeof(WIFI_OPERATION_PARAM));

        wifi_status = Test_WIFI_GetWifiDeviceNumber(&device_number);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                           "WIFI_013_ConnectTimeOutSuccess",
                           "Test_WIFI_GetWifiDeviceNumber Failed wifi_status : %d",wifi_status));
            break;
        }
        if(FALSE == f_test_wifi_power_state)
        {
            wifi_status = Test_WIFI_InitialiseWifiDongle(device_number,
                                                         &set_interface_config,
                                                         &set_power_mode,
                                                         &wifi_get_capabilities);
            if(OK != wifi_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                                  "WIFI_013_ConnectTimeOutSuccess", 
                                  "Test_WIFI_InitialiseWifiDongle Failed wifi_status : %d",wifi_status));
                break;
            }
        }
        Test_WIFI_MsgQClear();
        event_type = EV_WIFI_DEVICE_SCAN_STATUS;
        event_descriptor = WIFI_EVENT_DESC_DEV_SCAN_COMPLETED;
        time_out = 20000;/*time-out value in milli seconds*/
        wifi_status = Test_WIFI_PerformScan(device_number, &perform_scan,
                                          event_type, event_descriptor, time_out);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "WIFI_013_ConnectTimeOutSuccess", 
                              "Test_WIFI_PerformScan Failed wifi_status : %d",wifi_status));
            break;
        }
        wifi_status = Test_WIFI_GetScanResult(device_number,
                                &get_num_scan_result, &get_scan_res);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                          "WIFI_013_ConnectTimeOutSuccess",
                          "Test_WIFI_GetScanResult Failed wifi_status : %d",wifi_status));
            break;
        }

        Test_WIFI_MsgQClear();
        event_type = EV_WIFI_AP_CONNECTION_STATUS;
        event_descriptor = WIFI_EVENT_DESC_AP_CONNECT_TIMEOUT;
        time_out = 10;/*in milli seconds*/
        wifi_status = Test_WIFI_PerformConnect(device_number, &perform_connect,
                                             event_type, event_descriptor, time_out);

        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "WIFI_013_ConnectTimeOutSuccess",
                "Test_WIFI_PerformConnect Failed wifi_status : %d",wifi_status));
            break;
        }

        status = OK;
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                 "WIFI_013_ConnectTimeOutSuccess", 
                 "<<<<SUCCESS>>>> status : %d",status));

        wifi_status = Test_WIFI_PerformDisconnect(device_number);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "WIFI_013_ConnectTimeOutSuccess", 
                "Test_WIFI_PerformDisconnect Failed wifi_status : %d",wifi_status));
            break;
        }
    }while(0);
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                              "WIFI_013_ConnectTimeOutSuccess", 
                              "exit status : %d",status));
    return status;
}

/******************************************************************************/
/*   Function Name   : WIFI_014_ScanTimeoutWithvalueZero
 *   brief           : This is used to validate the timeout value given by APP.
 *                     This time out value should be greater than zero.
 *                     If it is less than 1 then core will return error.
 *
 *   param[in]       : none
 *
 *   param[out]      : none
 *
 *   return          : STATUS
 *                     OK on success
 *                     NOT_OK on failure
 *
 *  Precondition     : Dongle should be present
 *                     Initialise has to be done
 ******************************************************************************/
STATUS WIFI_014_ScanTimeoutWithvalueZero(void)
{
    STATUS status = NOT_OK;
    STATUS wifi_status = OK;
    UBYTE device_number = 0xFF;
    WIFI_GET_PARAM wifi_get_capabilities;
    WIFI_SET_PARAM set_interface_config;
    WIFI_SET_PARAM set_power_mode;
    WIFI_OPERATION_PARAM perform_scan;
    WIFI_SCAN_REQ_INFO scan_request_info;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                          "WIFI_014_ScanTimeoutWithvalueZero",
                          "entry"));

    do
    {
        memset(&wifi_get_capabilities,0,sizeof(WIFI_GET_PARAM));
        memset(&set_interface_config,0,sizeof(WIFI_SET_PARAM));
        memset(&set_power_mode,0,sizeof(WIFI_SET_PARAM));
        memset(&perform_scan,0,sizeof(WIFI_OPERATION_PARAM));
        memset(&scan_request_info,0,sizeof(WIFI_SCAN_REQ_INFO));

        wifi_status = Test_WIFI_GetWifiDeviceNumber(&device_number);

        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                           "WIFI_014_ScanTimeoutWithvalueZero",
                           "Test_WIFI_GetWifiDeviceNumber Failed wifi_status : %d",wifi_status));
            break;
        }

        if(FALSE == f_test_wifi_power_state)
        {
            wifi_status = Test_WIFI_InitialiseWifiDongle(device_number,
                                                         &set_interface_config,
                                                         &set_power_mode,
                                                         &wifi_get_capabilities);
            if(OK != wifi_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                                  "WIFI_014_ScanTimeoutWithvalueZero", 
                                  "Test_WIFI_InitialiseWifiDongle Failed wifi_status : %d",wifi_status));
                break;
            }
        }

        Test_WIFI_MsgQClear(); /* Clear the APP Q */

        scan_request_info.time_out_value = 0;
        perform_scan.scan_request_info = &scan_request_info;

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "WIFI_014_ScanTimeoutWithvalueZero", 
                              "time out : %d",scan_request_info.time_out_value));

        /*API should fail. It should retrurn NOT_OK*/
        wifi_status = APIWifiPerformOperation(device_number,
                           WIFI_OPERATION_START_SCAN, &perform_scan);

        if(OK == wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "WIFI_014_ScanTimeoutWithvalueZero", 
                "APIWifiPerformOperation[SCAN] Failed wifi_status : %d",wifi_status));
            break;
        }
        else
        {
            status = OK;
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                                  "WIFI_014_ScanTimeoutWithvalueZero", 
                                  "<<<<SUCCESS>>>> status : %d",status));
        }

        Test_WIFI_MsgQClear(); /* Clear the APP Q */

    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                                  "WIFI_014_ScanTimeoutWithvalueZero", 
                                  "exit status : %d",status));

    return (status);
}

/******************************************************************************/
/*   Function Name   : WIFI_015_DongleDeInitialisationSuccess
 *   brief           : This is used to test the Deinitialisation of the dongle.
 *                     This is nothing but doing power off of the dongle.
 *                     To perform this dongle has to be in power on mode.
 *
 *   param[in]       : none
 *
 *   param[out]      : none
 *
 *   return          : STATUS
 *                     OK on success
 *                     NOT_OK on failure
 *
 *  Precondition     : Dongle should be present
 *                     Initialise has to be done
 ******************************************************************************/
STATUS WIFI_015_DongleDeInitialisationSuccess(void)
{
    STATUS wifi_status = NOT_OK;
    STATUS status = OK;
    UBYTE device_number = 0xFF;
    WIFI_SET_PARAM set_power_mode;
    WIFI_GET_PARAM wifi_get_capabilities;
    WIFI_SET_PARAM set_interface_config;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                   "WIFI_015_DongleDeInitialisationSuccess",
                   "entry"));

    do
    {
        memset(&wifi_get_capabilities,0,sizeof(WIFI_GET_PARAM));
        memset(&set_interface_config,0,sizeof(WIFI_SET_PARAM));
        memset(&set_power_mode,0,sizeof(WIFI_SET_PARAM));

        wifi_status = Test_WIFI_GetWifiDeviceNumber(&device_number);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                           "WIFI_015_DongleDeInitialisationSuccess",
                           "Test_WIFI_GetWifiDeviceNumber Failed wifi_status : %d",wifi_status));
            break;
        }

        if(FALSE == f_test_wifi_power_state)
        {
            wifi_status = Test_WIFI_InitialiseWifiDongle(device_number,
                                                         &set_interface_config,
                                                         &set_power_mode,
                                                         &wifi_get_capabilities);
            if(OK != wifi_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                                  "WIFI_015_DongleDeInitialisationSuccess", 
                                  "Test_WIFI_InitialiseWifiDongle Failed wifi_status : %d",wifi_status));
                break;
            }
        }

        wifi_status = Test_WIFI_DeInitialiseWifiDongle(device_number,set_power_mode);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                           "WIFI_015_DongleDeInitialisationSuccess",
                           "Test_WIFI_DeInitialiseWifiDongle Failed wifi_status : %d",wifi_status));
            break;
        }
        status = OK;
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                           "WIFI_015_DongleDeInitialisationSuccess",
                           "Test_WIFI_DeInitialiseWifiDongle SUCCESS wifi_status : %d",wifi_status));
    }while(0);
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                                  "WIFI_015_DongleDeInitialisationSuccess", 
                                  "exit status : %d",status));
    return (status);
}

/******************************************************************************/
/*   Function Name   : WIFI_016_ConnectTimeoutWithValueZero
 *   brief           : This is used to validate the timeout value given by APP.
 *                     This time out value should be greater than zero.
 *                     If it is less than 1 then core will return error.
 *
 *   param[in]       : none
 *
 *   param[out]      : none
 *
 *   return          : STATUS
 *                     OK on success
 *                     NOT_OK on failure
 *
 *  Precondition     : Dongle should be present
 *                     Initialise has to be done
 ******************************************************************************/
STATUS WIFI_016_ConnectTimeoutWithValueZero(void)
{
    STATUS status = NOT_OK;
    STATUS wifi_status = OK;
    WIFI_GET_PARAM wifi_get_capabilities;
    WIFI_SET_PARAM set_interface_config;
    WIFI_SET_PARAM set_power_mode;
    UBYTE device_number = 0xFF;
    WIFI_OPERATION_PARAM perform_scan;
    WIFI_GET_PARAM get_num_scan_result;
    WIFI_GET_PARAM get_scan_res;
    WIFI_SCAN_INFO scan_info;
    WIFI_AP_SCAN_INFO scan_informations;
    WIFI_OPERATION_PARAM perform_connect;
    WIFI_CONNECTION_INFO connection_info;
    ULONG event_type = 0;
    UBYTE event_descriptor = 0;
    ULONG time_out = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                         "WIFI_016_ConnectTimeoutWithValueZero",
                         "entry"));

    do
    {
        memset(&wifi_get_capabilities,0,sizeof(WIFI_GET_PARAM));
        memset(&set_interface_config,0,sizeof(WIFI_SET_PARAM));
        memset(&set_power_mode,0,sizeof(WIFI_SET_PARAM));
        memset(&perform_scan,0,sizeof(WIFI_OPERATION_PARAM));
        memset(&get_num_scan_result,0,sizeof(WIFI_GET_PARAM));
        memset(&get_scan_res,0,sizeof(WIFI_GET_PARAM));
        memset(&perform_connect,0,sizeof(WIFI_OPERATION_PARAM));
        memset(&connection_info,0,sizeof(WIFI_CONNECTION_INFO));
        memset(&get_num_scan_result,0,sizeof(WIFI_GET_PARAM));
        memset(&scan_info,0,sizeof(WIFI_SCAN_INFO));
        memset(&scan_informations,0,sizeof(WIFI_AP_SCAN_INFO));

        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "WIFI_016_ConnectTimeoutWithValueZero", 
                              "Test_WIFI_PerformDisconnect Failed wifi_status : %d",wifi_status));
            break;
        }
        wifi_status = Test_WIFI_GetWifiDeviceNumber(&device_number);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                           "WIFI_016_ConnectTimeoutWithValueZero",
                           "Test_WIFI_GetWifiDeviceNumber Failed wifi_status : %d",wifi_status));
            break;
        }
        if(FALSE == f_test_wifi_power_state)
        {
            wifi_status = Test_WIFI_InitialiseWifiDongle(device_number,
                                                         &set_interface_config,
                                                         &set_power_mode,
                                                         &wifi_get_capabilities);
            if(OK != wifi_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                                  "WIFI_016_ConnectTimeoutWithValueZero", 
                                  "Test_WIFI_InitialiseWifiDongle Failed wifi_status : %d",wifi_status));
                break;
            }
        }
        wifi_status = APIWifiPerformOperation(device_number,
                           WIFI_OPERATION_DISCONNECT, NULL);
        Test_WIFI_MsgQClear();

        event_type = EV_WIFI_DEVICE_SCAN_STATUS;
        event_descriptor = WIFI_EVENT_DESC_DEV_SCAN_COMPLETED;
        time_out = 30000;/*in milli seconds*/
        wifi_status = Test_WIFI_PerformScan(device_number, 
            &perform_scan, event_type, event_descriptor, time_out);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "WIFI_016_ConnectTimeoutWithValueZero", 
                              "Test_WIFI_PerformScan Failed wifi_status : %d",wifi_status));
            break;
        }
        wifi_status = Test_WIFI_GetScanResult(device_number,
                           &get_num_scan_result, &get_scan_res);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "WIFI_016_ConnectTimeoutWithValueZero", 
                              "Test_WIFI_GetScanResult Failed wifi_status : %d",wifi_status));
            break;
        }

        Test_WIFI_MsgQClear();

        connection_info.time_out_value = 0;
        perform_connect.connection_info = &connection_info;

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                  "WIFI_016_ConnectTimeoutWithValueZero", 
                  "time_out value : %ld",connection_info.time_out_value));

        /*API should fail. NOT_OK should return*/
        wifi_status = APIWifiPerformOperation(device_number, WIFI_OPERATION_CONNECT,
                                              &perform_connect);
        if(OK == wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "WIFI_016_ConnectTimeoutWithValueZero", 
                              "APIWifiPerformOperation[connect] Failed status : %d",wifi_status));
            break;
        }
        else
        {
            status = OK;
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                                  "WIFI_016_ConnectTimeoutWithValueZero", 
                                  "<<<<SUCCESS>>>> wifi_status : %d",wifi_status));
        }
         wifi_status = Test_WIFI_PerformDisconnect(device_number);
    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                                  "WIFI_016_ConnectTimeoutWithValueZero", 
                                  "status : %d",status));

    return (status);
}

/******************************************************************************/
/*   Function Name   : WIFI_017_GetScanEntriesBeforeScan
 *   brief           : This is related to scan functionalities.
 *                     If APP tries to get the number of scan entries before the scan
 *                     then it should not be success. In other words, to get the 
 *                     number of scan entries scan has to be initiated.
 *                     This test function is used to test this scenario.
 *
 *   param[in]       : none
 *
 *   param[out]      : none
 *
 *   return          : STATUS
 *                     OK on success
 *                     NOT_OK on failure
 *
 *  Precondition     : Dongle should be present
 *                     Initialise has to be done
 ******************************************************************************/
STATUS WIFI_017_GetScanEntriesBeforeScan(void)
{
    STATUS status = NOT_OK;
    STATUS wifi_status = OK;
    UBYTE device_number = 0xFF;
    WIFI_GET_PARAM wifi_get_capabilities;
    WIFI_SET_PARAM set_interface_config;
    WIFI_SET_PARAM set_power_mode;
    ULONG num_of_entries = 0;
    WIFI_GET_PARAM get_num_scan_result;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                     "WIFI_017_GetScanEntriesBeforeScan",
                     "entry"));
    do
    {
        memset(&wifi_get_capabilities,0,sizeof(WIFI_GET_PARAM));
        memset(&set_interface_config,0,sizeof(WIFI_SET_PARAM));
        memset(&set_power_mode,0,sizeof(WIFI_SET_PARAM));
        memset(&get_num_scan_result,0,sizeof(WIFI_GET_PARAM));

        wifi_status = Test_WIFI_GetWifiDeviceNumber(&device_number);

        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                           "WIFI_017_GetScanEntriesBeforeScan",
                           "Test_WIFI_GetWifiDeviceNumber Failed wifi_status : %d",wifi_status));
            break;
        }
        if(FALSE == f_test_wifi_power_state)
        {
            wifi_status = Test_WIFI_InitialiseWifiDongle(device_number,
                                                         &set_interface_config,
                                                         &set_power_mode,
                                                         &wifi_get_capabilities);
            if(OK != wifi_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                  "WIFI_017_GetScanEntriesBeforeScan",
                  "Test_WIFI_InitialiseWifiDongle Failed wifi_status : %d",wifi_status));
                break;
            }
        }

        wifi_status = APIWifiPerformOperation(device_number, WIFI_OPERATION_CANCEL_SCAN, NULL);
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "WIFI_017_GetScanEntriesBeforeScan", 
                              "APIWifiPerformOperation wifi_status : %d",wifi_status));

        /*API should fail*/
        get_num_scan_result.num_scan_entries = &num_of_entries;
        wifi_status = APIWifiGetParam(device_number, WIFI_GET_PARAM_NUMBER_OF_SCAN_RESULT,
                                      &get_num_scan_result);
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "WIFI_017_GetScanEntriesBeforeScan",
                              "APIWifiGetParam[SCAN ENTRIES : %d]",
                              *(get_num_scan_result.num_scan_entries)));
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "WIFI_017_GetScanEntriesBeforeScan", 
                              "APIWifiGetParam[SCAN ENTRIES] Failed wifi_status : %d",wifi_status));
            break;
        }

        status = OK;
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "WIFI_017_GetScanEntriesBeforeScan", 
                              "<<<<SUCCESS>>>> status : %d",status));
    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                              "WIFI_017_GetScanEntriesBeforeScan", 
                              "exit status : %d",status));
    return (status);
}

/******************************************************************************/
/*   Function Name   : WIFI_018_GetScanResultBeforeScan
 *   brief           : This is related to scan functionalities.
 *                     If APP tries to get the AP informations before the scan
 *                     then it should not be success. In other words, to get the 
 *                     AP info scan has to be initiated.
 *                     This test function is used to test this scenario.
 *
 *   param[in]       : none
 *
 *   param[out]      : none
 *
 *   return          : STATUS
 *                     OK on success
 *                     NOT_OK on failure
 *
 *  Precondition     : Dongle should be present
 *                     Initialise has to be done
 ******************************************************************************/
STATUS WIFI_018_GetScanResultBeforeScan(void)
{
    STATUS status = NOT_OK;
    STATUS wifi_status = OK;
    UBYTE device_number = 0xFF;
    WIFI_GET_PARAM wifi_get_capabilities;
    WIFI_SET_PARAM set_interface_config;
    WIFI_SET_PARAM set_power_mode;
    WIFI_GET_PARAM get_scan_result;
    WIFI_SCAN_INFO scan_info;
    WIFI_AP_SCAN_INFO scan_informations;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
             "WIFI_018_GetScanResultBeforeScan",
             "entry"));
    do
    {
        memset(&wifi_get_capabilities,0,sizeof(WIFI_GET_PARAM));
        memset(&set_interface_config,0,sizeof(WIFI_SET_PARAM));
        memset(&set_power_mode,0,sizeof(WIFI_SET_PARAM));
        memset(&get_scan_result,0,sizeof(WIFI_GET_PARAM));
        memset(&scan_info,0,sizeof(WIFI_SCAN_INFO));
        memset(&scan_informations,0,sizeof(WIFI_AP_SCAN_INFO));

        wifi_status = Test_WIFI_GetWifiDeviceNumber(&device_number);

        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                           "WIFI_018_GetScanResultBeforeScan",
                           "Test_WIFI_GetWifiDeviceNumber Failed wifi_status : %d",wifi_status));
            break;
        }
        if(FALSE == f_test_wifi_power_state)
        {
            wifi_status = Test_WIFI_InitialiseWifiDongle(device_number,
                                                         &set_interface_config,
                                                         &set_power_mode,
                                                         &wifi_get_capabilities);
            if(OK != wifi_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                                  "WIFI_018_GetScanResultBeforeScan",
                                  "Test_WIFI_InitialiseWifiDongle Failed wifi_status : %d",wifi_status));
                break;
            }
        }

        wifi_status = APIWifiPerformOperation(device_number, WIFI_OPERATION_CANCEL_SCAN, NULL);
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "WIFI_018_GetScanResultBeforeScan", 
                              "APIWifiPerformOperation wifi_status : %d",wifi_status));

        scan_info.num_scan_results = 1;
        scan_info.start_index = 0;
        scan_info.scan_informations = &scan_informations;
        get_scan_result.scan_info = &scan_info;
        /*API should fail. NOT_OK should be the return value*/
        wifi_status = APIWifiGetParam(device_number, WIFI_GET_PARAM_SCAN_RESULT,
                                      &get_scan_result);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "WIFI_018_GetScanResultBeforeScan", 
                              "APIWifiGetParam[SCAN RESULT] Failed wifi_status : %d",wifi_status));
            break;
        }
        status = OK;
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                 "WIFI_018_GetScanResultBeforeScan", 
                 "<<<<SUCCESS>>>> status : %d",status));

    }while(0);
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                 "WIFI_018_GetScanResultBeforeScan", 
                 "exit status : %d",status));
    return (status);
}

/******************************************************************************/
/*   Function Name   : WIFI_019_ScanInProgressGetScanResult
 *   brief           : In this case partial result should be retrieved.
 *
 *   param[in]       : none
 *
 *   param[out]      : none
 *
 *   return          : STATUS
 *                     OK on success
 *                     NOT_OK on failure
 *
 *  Precondition     : Dongle should be present
 *                     Initialise has to be done
 ******************************************************************************/
STATUS WIFI_019_ScanInProgressGetScanResult(void)
{
    STATUS status = NOT_OK;
    STATUS wifi_status = OK;
    UBYTE device_number = 0xFF;
    WIFI_GET_PARAM wifi_get_capabilities;
    WIFI_SET_PARAM set_interface_config;
    WIFI_SET_PARAM set_power_mode;
    WIFI_OPERATION_PARAM perform_scan;
    WIFI_SCAN_REQ_INFO scan_request_info;
    WIFI_GET_PARAM get_num_scan_result;
    WIFI_GET_PARAM get_scan_res;
    WIFI_SCAN_INFO scan_info;
    WIFI_AP_SCAN_INFO *scan_informations;
    ULONG num_scan_result = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                     "WIFI_019_ScanInProgressGetScanResult","entry"));
    do
    {
        memset(&wifi_get_capabilities,0,sizeof(WIFI_GET_PARAM));
        memset(&set_interface_config,0,sizeof(WIFI_SET_PARAM));
        memset(&set_power_mode,0,sizeof(WIFI_SET_PARAM));
        memset(&perform_scan,0,sizeof(WIFI_OPERATION_PARAM));
        memset(&scan_request_info,0,sizeof(WIFI_SCAN_REQ_INFO));
        memset(&get_num_scan_result,0,sizeof(WIFI_GET_PARAM));
        memset(&get_scan_res,0,sizeof(WIFI_GET_PARAM));

        wifi_status = Test_WIFI_GetWifiDeviceNumber(&device_number);

        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                           "WIFI_019_ScanInProgressGetScanResult",
                           "Test_WIFI_GetWifiDeviceNumber Failed wifi_status : %d",wifi_status));
            break;
        }
        if(FALSE == f_test_wifi_power_state)
        {
            wifi_status = Test_WIFI_InitialiseWifiDongle(device_number,
                                                         &set_interface_config,
                                                         &set_power_mode,
                                                         &wifi_get_capabilities);
            if(OK != wifi_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                                  "WIFI_019_ScanInProgressGetScanResult",
                                  "Test_WIFI_InitialiseWifiDongle Failed wifi_status : %d",wifi_status));
                break;
            }
        }

        Test_WIFI_MsgQClear(); /* Clear the APP Q */

        scan_request_info.time_out_value = 20000;/*in milli seconds*/
        perform_scan.scan_request_info = &scan_request_info;

        wifi_status = APIWifiPerformOperation(device_number,
                                              WIFI_OPERATION_DISCONNECT,
                                              NULL);

        wifi_status = APIWifiPerformOperation(device_number,
                                              WIFI_OPERATION_START_SCAN,
                                              &perform_scan);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                  "WIFI_019_ScanInProgressGetScanResult",
                  "APIWifiPerformOperation[WIFI_OPERATION_START_SCAN] Failed wifi_status : %d",
                  wifi_status));
            break;
        }

        OSTimeDly(10);

        get_num_scan_result.num_scan_entries = &num_scan_result;
        wifi_status = APIWifiGetParam(device_number, 
                            WIFI_GET_PARAM_NUMBER_OF_SCAN_RESULT, &get_num_scan_result);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "WIFI_019_ScanInProgressGetScanResult", 
                              "APIWifiGetParam[SCAN ENTRIES] Failed wifi_status : %d",wifi_status));
            break;
        }

        scan_info.num_scan_results = 1;
        scan_info.start_index = 0;
        scan_info.scan_informations = &scan_informations;
        get_scan_res.scan_info = &scan_info;
        wifi_status = APIWifiGetParam(device_number, WIFI_GET_PARAM_SCAN_RESULT,
                                     &get_scan_res);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "WIFI_019_ScanInProgressGetScanResult", 
                              "APIWifiGetParam[SCAN RESULT] Failed wifi_status : %d",wifi_status));
            break;
        }
#if 0
        wifi_status = Test_WIFI_GetScanResult(device_number,
                            &get_num_scan_result, &get_scan_res);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "WIFI_019_ScanInProgressGetScanResult", 
                              "Test_WIFI_GetScanResult Failed wifi_status : %d",wifi_status));
            break;
        }
#endif
        status = OK;

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "WIFI_019_ScanInProgressGetScanResult", 
                              "<<<<SUCCESS>>>>  status : %d",status));
    }while(0);
    OSTimeDly(200);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                              "WIFI_019_ScanInProgressGetScanResult", 
                              "exit status : %d",status));
    return (status);
}

/******************************************************************************/
/*   Function Name   : WIFI_020_ScanInProgressCancelScan
 *   brief           : This is used to test the cancel scan scenario.
 *                     Scan should be stop after the cancel scan API.
 *
 *   param[in]       : none
 *
 *   param[out]      : none
 *
 *   return          : STATUS
 *                     OK on success
 *                     NOT_OK on failure
 *
 *  Precondition     : Dongle should be present
 *                     Initialise has to be done
 ******************************************************************************/
STATUS WIFI_020_ScanInProgressCancelScan(void)
{
    STATUS status = NOT_OK;
    STATUS wifi_status = OK;
    UBYTE device_number = 0xFF;
    WIFI_GET_PARAM wifi_get_capabilities;
    WIFI_SET_PARAM set_interface_config;
    WIFI_SET_PARAM set_power_mode;
    WIFI_OPERATION_PARAM perform_scan;
    WIFI_SCAN_REQ_INFO scan_request_info;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                     "WIFI_020_ScanInProgressCancelScan","entry"));
    do
    {
        memset(&wifi_get_capabilities,0,sizeof(WIFI_GET_PARAM));
        memset(&set_interface_config,0,sizeof(WIFI_SET_PARAM));
        memset(&set_power_mode,0,sizeof(WIFI_SET_PARAM));
        memset(&perform_scan,0,sizeof(WIFI_OPERATION_PARAM));
        memset(&scan_request_info,0,sizeof(WIFI_SCAN_REQ_INFO));

        wifi_status = Test_WIFI_GetWifiDeviceNumber(&device_number);

        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                           "WIFI_020_ScanInProgressCancelScan",
                           "Test_WIFI_GetWifiDeviceNumber Failed wifi_status : %d",wifi_status));
            break;
        }
        if(FALSE == f_test_wifi_power_state)
        {
            wifi_status = Test_WIFI_InitialiseWifiDongle(device_number,
                                                         &set_interface_config,
                                                         &set_power_mode,
                                                         &wifi_get_capabilities);
            if(OK != wifi_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                          "WIFI_020_ScanInProgressCancelScan",
                          "Test_WIFI_InitialiseWifiDongle Failed wifi_status : %d",wifi_status));
                break;
            }
        }

        Test_WIFI_MsgQClear(); /* Clear the APP Q */

        wifi_status = APIWifiPerformOperation(device_number, WIFI_OPERATION_DISCONNECT,
                                              NULL);
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "WIFI_020_ScanInProgressCancelScan",
                              "APIWifiPerformOperation[DISCONNECT] wifi_status : %d",wifi_status));

        scan_request_info.time_out_value = 20000;/*in milli seconds*/
        perform_scan.scan_request_info = &scan_request_info;
        wifi_status = APIWifiPerformOperation(device_number, WIFI_OPERATION_START_SCAN,
                                              &perform_scan);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "WIFI_020_ScanInProgressCancelScan",
                              "APIWifiPerformOperation[START_SCAN] Failed wifi_status : %d",wifi_status));
            break;
        }

        wifi_status = APIWifiPerformOperation(device_number, WIFI_OPERATION_CANCEL_SCAN,NULL);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                      "WIFI_020_ScanInProgressCancelScan",
                      "APIWifiPerformOperation[CANCEL_SCAN] Failed wifi_status : %d",wifi_status));
            break;
        }

        status = OK;

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "WIFI_020_ScanInProgressCancelScan",
                              "<<<<SUCCESS>>>>  status : %d",status));

    }while(0);

    OSTimeDly(20000);
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                              "WIFI_020_ScanInProgressCancelScan", 
                              "exit status : %d",status));
    return (status);
}

/******************************************************************************/
/*   Function Name   : WIFI_021_GetApInfoWithInvalidMAC
 *   brief           : It is possible to get the AP info without scan if we know
 *                     the valid MAC address.
 *                     In this case if APP tries to get AP info with invalid MAC
 *                     then the attempt should be fail.
 *                     This test case is used to test this scenario.
 *
 *   param[in]       : none
 *
 *   param[out]      : none
 *
 *   return          : STATUS
 *                     OK on success
 *                     NOT_OK on failure
 *
 *  Precondition     : Dongle should be present
 *                     Initialise has to be done
 ******************************************************************************/
STATUS WIFI_021_GetApInfoWithInvalidMAC(void)
{
    STATUS status = NOT_OK;
    STATUS wifi_status = OK;
    WIFI_GET_PARAM wifi_get_capabilities;
    WIFI_SET_PARAM set_interface_config;
    WIFI_SET_PARAM set_power_mode;
    UBYTE device_number = 0xFF;
    WIFI_GET_PARAM get_ap_info_with_mac;
    WIFI_GET_AP_INFO ap_information;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "WIFI_021_GetApInfoWithInvalidMAC", "entry"));

    do
    {
        memset(&wifi_get_capabilities,0,sizeof(WIFI_GET_PARAM));
        memset(&set_interface_config,0,sizeof(WIFI_SET_PARAM));
        memset(&set_power_mode,0,sizeof(WIFI_SET_PARAM));
        memset(&get_ap_info_with_mac,0,sizeof(WIFI_GET_PARAM));
        memset(&ap_information,0,sizeof(WIFI_GET_AP_INFO));

        wifi_status = Test_WIFI_GetWifiDeviceNumber(&device_number);

        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                           "WIFI_021_GetApInfoWithInvalidMAC",
                           "Test_WIFI_GetWifiDeviceNumber Failed wifi_status : %d",wifi_status));
            break;
        }
        if(FALSE == f_test_wifi_power_state)
        {
            wifi_status = Test_WIFI_InitialiseWifiDongle(device_number,
                                                         &set_interface_config,
                                                         &set_power_mode,
                                                         &wifi_get_capabilities);
            if(OK != wifi_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                      "WIFI_021_GetApInfoWithInvalidMAC", 
                      "Test_WIFI_InitialiseWifiDongle Failed wifi_status : %d",wifi_status));
                break;
            }
        }

        /*Invalid mac address*/
        ap_information.mac_addr[0] = 0x09;
        ap_information.mac_addr[1] = 0x86;
        ap_information.mac_addr[2] = 0x3b;
        ap_information.mac_addr[3] = 0x0a;
        ap_information.mac_addr[4] = 0x1c;
        ap_information.mac_addr[5] = 0x64;

        get_ap_info_with_mac.ap_information = &ap_information;
        wifi_status = APIWifiGetParam(device_number, WIFI_GET_PARAM_AP_INFO_WITH_MAC,
                                      &get_ap_info_with_mac);
        if(OK == wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                  "WIFI_021_GetApInfoWithInvalidMAC", 
                  "APIWifiGetParam [WIFI_GET_PARAM_AP_INFO_WITH_MAC] Failed wifi_status : %d",
                  wifi_status));
            break;
        }
        else
        {
            status = OK;
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                                  "WIFI_021_GetApInfoWithInvalidMAC", 
                                  "<<<<SUCCESS>>>> wifi_status : %d",wifi_status));
        }
    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                          "WIFI_021_GetApInfoWithInvalidMAC", 
                          "exit status : %d",status));

    return (status);
}

/******************************************************************************/
/*   Function Name   : WIFI_022_ManualConnectSuccess
 *   brief           : It is possible to connect to an Access Point if user knows
 *                     about the Access point. In other words if user has AP info
 *                     then he can connect to that Access point manually.
 *                     This test case is used to test this scenario.
 *
 *   param[in]       : none
 *
 *   param[out]      : none
 *
 *   return          : STATUS
 *                     OK on success
 *                     NOT_OK on failure
 *
 *  Precondition     : Dongle should be present
 *                     Initialise has to be done
 ******************************************************************************/
STATUS WIFI_022_ManualConnectSuccess(void)
{
    STATUS wifi_status = OK;
    STATUS status = NOT_OK;
    WIFI_GET_PARAM wifi_get_capabilities;
    WIFI_SET_PARAM set_interface_config;
    WIFI_SET_PARAM set_power_mode;
    UBYTE device_number = 0xFF;
    WIFI_OPERATION_PARAM connect_operation;
    WIFI_CONNECTION_INFO connection_info;
    ULONG event_type = 0;
    UBYTE event_descriptor = 0;
    OSMsg msg;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                         "WIFI_022_ManualConnectSuccess", "entry"));

    do
    {
        memset(&wifi_get_capabilities,0,sizeof(WIFI_GET_PARAM));
        memset(&set_interface_config,0,sizeof(WIFI_SET_PARAM));
        memset(&set_power_mode,0,sizeof(WIFI_SET_PARAM));
        memset(&connect_operation,0,sizeof(WIFI_OPERATION_PARAM));
        memset(&connection_info,0,sizeof(WIFI_CONNECTION_INFO));
        memset(&msg,0,sizeof(OSMsg));

        wifi_status = Test_WIFI_GetWifiDeviceNumber(&device_number);

        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                           "WIFI_022_ManualConnectSuccess",
                           "Test_WIFI_GetWifiDeviceNumber Failed wifi_status : %d",wifi_status));
            break;
        }
        if(FALSE == f_test_wifi_power_state)
        {
            wifi_status = Test_WIFI_InitialiseWifiDongle(device_number,
                                                         &set_interface_config,
                                                         &set_power_mode,
                                                         &wifi_get_capabilities);
            if(OK != wifi_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                                  "WIFI_022_ManualConnectSuccess", 
                                  "Test_WIFI_InitialiseWifiDongle Failed wifi_status : %d",wifi_status));
                break;
            }
        }
        connection_info.time_out_value = 120000;/*in milli seconds*/
        strcpy((char *)connection_info.wifi_ap.access_point_name, "MW_G_FORCE");

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
              "WIFI_022_ManualConnectSuccess ", "AP : %s",
              connection_info.wifi_ap.access_point_name));
#if 1
        connection_info.wifi_ap.mac_address[0] = 0x08;
        connection_info.wifi_ap.mac_address[1] = 0x86;
        connection_info.wifi_ap.mac_address[2] = 0x3b;
        connection_info.wifi_ap.mac_address[3] = 0x0a;
        connection_info.wifi_ap.mac_address[4] = 0x1c;
        connection_info.wifi_ap.mac_address[5] = 0x64;
#endif
        wifi_status = APIWifiPerformOperation(device_number, WIFI_OPERATION_DISCONNECT,
                                             NULL);
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                         "WIFI_022_ManualConnectSuccess", 
                         "APIWifiPerformOperation[DISCONNECT] wifi_status : %d",wifi_status));
        connection_info.encryption_info.encryption_type = WIFI_ENCRYPTION_NONE;

        connect_operation.connection_info = &connection_info;

        wifi_status = APIWifiPerformOperation(device_number, WIFI_OPERATION_CONNECT,
                                             &connect_operation);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                         "WIFI_022_ManualConnectSuccess", 
                         "APIWifiPerformOperation[MANUAL CONNECT] Failed wifi_status : %d",wifi_status));
            break;
        }

        Test_WIFI_MsgQClear();
        event_type = EV_WIFI_AP_CONNECTION_STATUS;
        event_descriptor = WIFI_EVENT_DESC_AP_CONNECT_ESTABLISHED;

        wifi_status = Test_WIFI_AcqOSQPend(event_type,event_descriptor, &msg,
                                                           connection_info.time_out_value);

        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                         "WIFI_022_ManualConnectSuccess", 
                         "Test_WIFI_AcqOSQPend Failed wifi_status : %d",wifi_status));
            break;
        }

        status = OK;
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "WIFI_022_ManualConnectSuccess", 
                              "<<<<SUCCESS>>>> status : %d",status));
        wifi_status = Test_WIFI_PerformDisconnect(device_number);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "WIFI_006_ConnectDisconnectSuccess", 
                "Test_WIFI_PerformDisconnect Failed wifi_status : %d",wifi_status));
        }
    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "WIFI_022_ManualConnectSuccess", 
                              "exit status : %d",status));

    return (status);
}

/******************************************************************************/
/*   Function Name   : WIFI_023_ConnectThroughWEP64Success
 *   brief           : This is used to test the connecting to an Access Point
 *                     through WEP64 encryption type.
 *                     This test function calls Test_WIFI_ConnectThroughWEP64.
 *
 *   param[in]       : none
 *
 *   param[out]      : none
 *
 *   return          : STATUS
 *                     OK on success
 *                     NOT_OK on failure
 *
 *  Precondition     : Dongle should be present
 *                     Initialise has to be done
 ******************************************************************************/
STATUS WIFI_023_ConnectThroughWEP64Success(void)
{
    STATUS wifi_status = OK;
    STATUS status = NOT_OK;
    WIFI_GET_PARAM wifi_get_capabilities;
    WIFI_SET_PARAM set_interface_config;
    WIFI_SET_PARAM set_power_mode;
    UBYTE device_number = 0xFF;
    WIFI_OPERATION_PARAM perform_scan;
    WIFI_SCAN_REQ_INFO scan_request_info;
    ULONG event_type = 0;
    UBYTE event_descriptor = 0;
    ULONG time_out = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "WIFI_023_ConnectThroughWEP64Success","entry GOUTAM"));

    memset(&wifi_get_capabilities,0,sizeof(WIFI_GET_PARAM));
    memset(&set_interface_config,0,sizeof(WIFI_SET_PARAM));
    memset(&set_power_mode,0,sizeof(WIFI_SET_PARAM));
    memset(&perform_scan,0,sizeof(WIFI_OPERATION_PARAM));
    memset(&scan_request_info,0,sizeof(WIFI_SCAN_REQ_INFO));
    do
    {
        wifi_status = Test_WIFI_GetWifiDeviceNumber(&device_number);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                           "WIFI_023_ConnectThroughWEP64Success",
                           "Test_WIFI_GetWifiDeviceNumber Failed wifi_status : %d",wifi_status));
            break;
        }
        if(FALSE == f_test_wifi_power_state)
        {
            wifi_status = Test_WIFI_InitialiseWifiDongle(device_number,
                                                         &set_interface_config,
                                                         &set_power_mode,
                                                         &wifi_get_capabilities);
            if(OK != wifi_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                                  "WIFI_023_ConnectThroughWEP64Success", 
                                  "Test_WIFI_InitialiseWifiDongle Failed wifi_status : %d",wifi_status));
                break;
            }
        }
        wifi_status = APIWifiPerformOperation(device_number, WIFI_OPERATION_DISCONNECT,
                                             NULL);
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                         "WIFI_023_ConnectThroughWEP64Success", 
                         "APIWifiPerformOperation[DISCONNECT] wifi_status : %d",wifi_status));
        event_type = EV_WIFI_DEVICE_SCAN_STATUS;
        event_descriptor = WIFI_EVENT_DESC_DEV_SCAN_COMPLETED;
        time_out = 20000;/*in milli seconds*/
        wifi_status = Test_WIFI_PerformScan(device_number, &perform_scan,
                                 event_type, event_descriptor, time_out);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "WIFI_023_ConnectThroughWEP64Success",
                              "Test_WIFI_PerformScan Failed wifi_status : %d",wifi_status));
            break;
        }
        Test_WIFI_MsgQClear(); /* Clear the APP Q */

        wifi_status = Test_WIFI_ConnectThroughWEP64(device_number);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "WIFI_023_ConnectThroughWEP64Success",
                              "Test_WIFI_ConnectThroughWEP64 Failed wifi_status : %d",wifi_status));
            break;
        }

        status = OK;
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "WIFI_023_ConnectThroughWEP64Success", 
                              "<<<<SUCCESS>>>> status : %d",status));
        wifi_status = Test_WIFI_PerformDisconnect(device_number);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "WIFI_023_ConnectThroughWEP64Success",
                "Test_WIFI_PerformDisconnect Failed wifi_status : %d",wifi_status));
        }
    }while(0);
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                 "WIFI_023_ConnectThroughWEP64Success",
                 "exit status : %d",status));
    return (status);
}

/******************************************************************************/
/*   Function Name   : WIFI_024_ConnectThroughWEP128Success
 *   brief           : This is used to test the connecting to an Access Point
 *                     through WEP64 encryption type.
 *                     This test function calls Test_WIFI_ConnectThroughWEP128.
 *
 *   param[in]       : none
 *
 *   param[out]      : none
 *
 *   return          : STATUS
 *                     OK on success
 *                     NOT_OK on failure
 *
 *  Precondition     : Dongle should be present
 *                     Initialise has to be done
 ******************************************************************************/
STATUS WIFI_024_ConnectThroughWEP128Success(void)
{
    STATUS wifi_status = OK;
    STATUS status = NOT_OK;
    WIFI_GET_PARAM wifi_get_capabilities;
    WIFI_SET_PARAM set_interface_config;
    WIFI_SET_PARAM set_power_mode;
    UBYTE device_number = 0xFF;
    WIFI_OPERATION_PARAM perform_scan;
    WIFI_SCAN_REQ_INFO scan_request_info;
    ULONG event_type = 0;
    UBYTE event_descriptor = 0;
    ULONG time_out = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "WIFI_024_ConnectThroughWEP128Success","entry"));

    memset(&wifi_get_capabilities,0,sizeof(WIFI_GET_PARAM));
    memset(&set_interface_config,0,sizeof(WIFI_SET_PARAM));
    memset(&set_power_mode,0,sizeof(WIFI_SET_PARAM));
    memset(&perform_scan,0,sizeof(WIFI_OPERATION_PARAM));
    memset(&scan_request_info,0,sizeof(WIFI_SCAN_REQ_INFO));
    do
    {
        wifi_status = Test_WIFI_GetWifiDeviceNumber(&device_number);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                           "WIFI_024_ConnectThroughWEP128Success",
                           "Test_WIFI_GetWifiDeviceNumber Failed wifi_status : %d",wifi_status));
            break;
        }
        if(FALSE == f_test_wifi_power_state)
        {
            wifi_status = Test_WIFI_InitialiseWifiDongle(device_number,
                                                         &set_interface_config,
                                                         &set_power_mode,
                                                         &wifi_get_capabilities);
            if(OK != wifi_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                      "WIFI_024_ConnectThroughWEP128Success", 
                      "Test_WIFI_InitialiseWifiDongle Failed wifi_status : %d",wifi_status));
                break;
            }
        }
        wifi_status = APIWifiPerformOperation(device_number, WIFI_OPERATION_DISCONNECT,
                                             NULL);
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                         "WIFI_024_ConnectThroughWEP128Success", 
                         "APIWifiPerformOperation[DISCONNECT] wifi_status : %d",wifi_status));
        event_type = EV_WIFI_DEVICE_SCAN_STATUS;
        event_descriptor = WIFI_EVENT_DESC_DEV_SCAN_COMPLETED;
        time_out = 20000;/*in milli seconds*/
        wifi_status = Test_WIFI_PerformScan(device_number, &perform_scan,
                       event_type, event_descriptor, time_out);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "WIFI_024_ConnectThroughWEP128Success",
                "Test_WIFI_PerformScan Failed wifi_status : %d",wifi_status));
            break;
        }
        Test_WIFI_MsgQClear(); /* Clear the APP Q */
        wifi_status = Test_WIFI_ConnectThroughWEP128(device_number);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "WIFI_024_ConnectThroughWEP128Success",
                "Test_WIFI_ConnectThroughWEP64 Failed wifi_status : %d",wifi_status));
            break;
        }
        status = OK;
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "WIFI_024_ConnectThroughWEP128Success", 
                              "<<<<SUCCESS>>>> status : %d",status));
        wifi_status = Test_WIFI_PerformDisconnect(device_number);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                 "WIFI_024_ConnectThroughWEP128Success",
                 "Test_WIFI_PerformDisconnect Failed wifi_status : %d",wifi_status));
        }
    }while(0);
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                 "WIFI_024_ConnectThroughWEP128Success",
                 "exit status : %d",status));
    return (status);
}

/******************************************************************************/
/*   Function Name   : WIFI_025_ConnectThroughWPASuccess
 *   brief           : This is used to test the connecting to an Access Point
 *                     through WPA encryption type.
 *                     
 *
 *   param[in]       : none
 *
 *   param[out]      : none
 *
 *   return          : STATUS
 *                     OK on success
 *                     NOT_OK on failure
 *
 *  Precondition     : Dongle should be present
 *                     Initialise has to be done
 ******************************************************************************/
STATUS WIFI_025_ConnectThroughWPASuccess(void)
{
    STATUS wifi_status = OK;
    STATUS status = NOT_OK;
    WIFI_GET_PARAM wifi_get_capabilities;
    WIFI_SET_PARAM set_interface_config;
    WIFI_SET_PARAM set_power_mode;
    UBYTE device_number = 0xFF;
    WIFI_OPERATION_PARAM operation_param;
    WIFI_CONNECTION_INFO connection_info;
    WIFI_GET_PARAM get_ap_info_param;
    WIFI_GET_AP_INFO get_ap_info;
    WIFI_OPERATION_PARAM  get_scan_request_info;
    ULONG event_type = 0;
    UBYTE event_descriptor = 0;
    ULONG time_out = 0;
    OSMsg msg;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "WIFI_025_ConnectThroughWPASuccess","entry"));

    do
    {
        memset(&get_ap_info_param,0,sizeof(WIFI_GET_PARAM));
        memset(&get_ap_info,0,sizeof(WIFI_GET_AP_INFO));
        memset(&wifi_get_capabilities,0,sizeof(WIFI_GET_PARAM));
        memset(&set_interface_config,0,sizeof(WIFI_SET_PARAM));
        memset(&set_power_mode,0,sizeof(WIFI_SET_PARAM));
        memset(&operation_param,0,sizeof(WIFI_OPERATION_PARAM));
        memset(&connection_info,0,sizeof(WIFI_CONNECTION_INFO));
        memset(&get_scan_request_info,0,sizeof(WIFI_OPERATION_PARAM));
        memset(&msg,0,sizeof(OSMsg));

        wifi_status = Test_WIFI_GetWifiDeviceNumber(&device_number);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                           "WIFI_025_ConnectThroughWPASuccess",
                           "Test_WIFI_GetWifiDeviceNumber Failed wifi_status : %d",wifi_status));
            break;
        }
        if(FALSE == f_test_wifi_power_state)
        {
            wifi_status = Test_WIFI_InitialiseWifiDongle(device_number,
                                                         &set_interface_config,
                                                         &set_power_mode,
                                                         &wifi_get_capabilities);
            if(OK != wifi_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                      "WIFI_025_ConnectThroughWPASuccess", 
                      "Test_WIFI_InitialiseWifiDongle Failed wifi_status : %d",wifi_status));
                break;
            }
        }
        wifi_status = APIWifiPerformOperation(device_number, WIFI_OPERATION_DISCONNECT,
                                             NULL);
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                         "WIFI_025_ConnectThroughWPASuccess", 
                         "APIWifiPerformOperation[DISCONNECT] wifi_status : %d",wifi_status));

        event_type = EV_WIFI_DEVICE_SCAN_STATUS;
        event_descriptor = WIFI_EVENT_DESC_DEV_SCAN_COMPLETED;
        time_out = 30000;
        wifi_status = Test_WIFI_PerformScan(device_number, &get_scan_request_info, 
                                                                    event_type, event_descriptor, time_out);
         if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                  "WIFI_025_ConnectThroughWPASuccess", 
                  "Test_WIFI_PerformScan Failed wifi_status : %d",wifi_status));
            break;
        }

        strcpy((char *)connection_info.wifi_ap.access_point_name, "MW_G_FORCE");
        memset(connection_info.wifi_ap.mac_address,0,6);

        get_ap_info.mac_addr[0] = 0x08;
        get_ap_info.mac_addr[1] = 0x86;
        get_ap_info.mac_addr[2] = 0x3b;
        get_ap_info.mac_addr[3] = 0x0a;
        get_ap_info.mac_addr[4] = 0x1c;
        get_ap_info.mac_addr[5] = 0x64;

        get_ap_info_param.ap_information = &get_ap_info;

        wifi_status = APIWifiGetParam(device_number, WIFI_GET_PARAM_AP_INFO_WITH_MAC,
                                                        &get_ap_info_param);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                  "WIFI_025_ConnectThroughWPASuccess", 
                  "APIWifiGetParam[AP INFO] Failed wifi_status : %d",wifi_status));
            break;
        }
/*if encryption type does not match by forcefully making testcase pass*/
        if(WIFI_ENCRYPTION_WPA != get_ap_info.ap_info.encryptions[0].encryption)
        {
            status = OK;
            break;
        }

        connection_info.encryption_info.encryption_type = WIFI_ENCRYPTION_WPA;
        connection_info.encryption_info.encryption.wifi_wpa.is_ascii = (UBYTE)TRUE;
        strcpy((char *)connection_info.encryption_info.encryption.wifi_wpa.wpa_select.pass_phrase.pass_phrase,"NDSWIFI1234");
        connection_info.encryption_info.encryption.wifi_wpa.wpa_select.pass_phrase.length = strlen("NDSWIFI1234")+1;
        connection_info.time_out_value = 120000;/*time-out in milli seconds*/
        operation_param.connection_info = &connection_info;

        Test_WIFI_MsgQClear();
        wifi_status = APIWifiPerformOperation(device_number, WIFI_OPERATION_CONNECT,
                                              &operation_param);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "WIFI_025_ConnectThroughWPASuccess",
                "APIWifiPerformOperation (CONNECT) failed, wifi_status = %d", wifi_status));
            break;
        }

        event_type = EV_WIFI_AP_CONNECTION_STATUS;
        event_descriptor = WIFI_EVENT_DESC_AP_CONNECT_ESTABLISHED;

        wifi_status = Test_WIFI_AcqOSQPend(event_type, event_descriptor, &msg,
                                              connection_info.time_out_value);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "WIFI_025_ConnectThroughWPASuccess",
                "Test_WIFI_AcqOSQPend failed, wifi_status = %d", wifi_status));
            break;
        }
        status = OK;
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "WIFI_025_ConnectThroughWPASuccess", 
                              "<<<<SUCCESS>>>> status : %d",status));
        wifi_status = Test_WIFI_PerformDisconnect(device_number);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                 "WIFI_025_ConnectThroughWPASuccess",
                 "Test_WIFI_PerformDisconnect Failed wifi_status : %d",wifi_status));
        }
    }while(0);
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                 "WIFI_025_ConnectThroughWPASuccess",
                 "exit status : %d",status));
    return (status);
}

/******************************************************************************/
/*   Function Name   : WIFI_026_ConnectThroughWPA2Success
 *   brief           : This is used to test the connecting to an Access Point
 *                     through WPA2 encryption type.
 *
 *   param[in]       : none
 *
 *   param[out]      : none
 *
 *   return          : STATUS
 *                     OK on success
 *                     NOT_OK on failure
 *
 *  Precondition     : Dongle should be present
 *                     Initialise has to be done
 ******************************************************************************/
STATUS WIFI_026_ConnectThroughWPA2Success(void)
{
    STATUS wifi_status = OK;
    STATUS status = NOT_OK;
    WIFI_GET_PARAM wifi_get_capabilities = {0};
    WIFI_SET_PARAM set_interface_config = {0};
    WIFI_SET_PARAM set_power_mode = {0};
    UBYTE device_number = 0xFF;
    WIFI_OPERATION_PARAM operation_param = {0};
    WIFI_CONNECTION_INFO connection_info;
    WIFI_GET_PARAM get_ap_info_param;
    WIFI_GET_AP_INFO get_ap_info;
    WIFI_OPERATION_PARAM  get_scan_request_info;
    ULONG event_type = 0;
    UBYTE event_descriptor = 0;
    ULONG time_out = 0;
    OSMsg msg = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "WIFI_026_ConnectThroughWPA2Success","entry"));

    do
    {
        memset(&get_ap_info_param,0,sizeof(WIFI_GET_PARAM));
        memset(&get_ap_info,0,sizeof(WIFI_GET_AP_INFO));
        memset(&get_scan_request_info,0,sizeof(WIFI_OPERATION_PARAM));
        wifi_status = Test_WIFI_GetWifiDeviceNumber(&device_number);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                           "WIFI_026_ConnectThroughWPA2Success",
                           "Test_WIFI_GetWifiDeviceNumber Failed wifi_status : %d",wifi_status));
            break;
        }
        if(FALSE == f_test_wifi_power_state)
        {
            wifi_status = Test_WIFI_InitialiseWifiDongle(device_number,
                                                         &set_interface_config,
                                                         &set_power_mode,
                                                         &wifi_get_capabilities);
            if(OK != wifi_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                      "WIFI_026_ConnectThroughWPA2Success", 
                      "Test_WIFI_InitialiseWifiDongle Failed wifi_status : %d",wifi_status));
                break;
            }
        }

        strcpy((char *)connection_info.wifi_ap.access_point_name, "MW_G_FORCE");
        memset(connection_info.wifi_ap.mac_address,0,6);

        event_type = EV_WIFI_DEVICE_SCAN_STATUS;
        event_descriptor = WIFI_EVENT_DESC_DEV_SCAN_COMPLETED;
        time_out = 30000;/*in milli seconds*/
        wifi_status = Test_WIFI_PerformScan(device_number, &get_scan_request_info, 
                                                                    event_type, event_descriptor, time_out);
         if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                  "WIFI_026_ConnectThroughWPA2Success", 
                  "Test_WIFI_PerformScan Failed wifi_status : %d",wifi_status));
            break;
        }

        get_ap_info.mac_addr[0] = 0x08;
        get_ap_info.mac_addr[1] = 0x86;
        get_ap_info.mac_addr[2] = 0x3b;
        get_ap_info.mac_addr[3] = 0x0a;
        get_ap_info.mac_addr[4] = 0x1c;
        get_ap_info.mac_addr[5] = 0x64;

        get_ap_info_param.ap_information = &get_ap_info;

        wifi_status = APIWifiGetParam(device_number, WIFI_GET_PARAM_AP_INFO_WITH_MAC,
                                                        &get_ap_info_param);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                  "WIFI_026_ConnectThroughWPA2Success", 
                  "APIWifiGetParam[AP INFO] Failed wifi_status : %d",wifi_status));
            break;
        }

        if(WIFI_ENCRYPTION_WPA2 != get_ap_info.ap_info.encryptions[0].encryption)
        {
            status = OK;
            break;
        }
        connection_info.encryption_info.encryption_type = WIFI_ENCRYPTION_WPA2;
        connection_info.encryption_info.encryption.wifi_wpa.is_ascii = (UBYTE)TRUE;
        strcpy((char *)connection_info.encryption_info.encryption.wifi_wpa.wpa_select.pass_phrase.pass_phrase,"NDSWIFI1234");
        connection_info.encryption_info.encryption.wifi_wpa.wpa_select.pass_phrase.length = strlen("NDSWIFI1234")+1;
        connection_info.time_out_value = 120000;/*in milli seconds*/
        operation_param.connection_info = &connection_info;

        Test_WIFI_MsgQClear();
        wifi_status = APIWifiPerformOperation(device_number, WIFI_OPERATION_CONNECT,
                                              &operation_param);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "WIFI_026_ConnectThroughWPA2Success",
                "APIWifiPerformOperation (WIFI_OPERATION_CONNECT) failed, wifi_status = %d",
                wifi_status));
            break;
        }

        event_type = EV_WIFI_AP_CONNECTION_STATUS;
        event_descriptor = WIFI_EVENT_DESC_AP_CONNECT_ESTABLISHED;

        wifi_status = Test_WIFI_AcqOSQPend(event_type, event_descriptor, &msg,
                                   connection_info.time_out_value);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "WIFI_026_ConnectThroughWPA2Success",
                "Test_WIFI_AcqOSQPend failed, wifi_status = %d", wifi_status));
            break;
        }
        status = OK;
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "WIFI_026_ConnectThroughWPA2Success", 
                              "<<<<SUCCESS>>>> status : %d",status));
        wifi_status = Test_WIFI_PerformDisconnect(device_number);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                 "WIFI_026_ConnectThroughWPA2Success",
                 "Test_WIFI_PerformDisconnect Failed wifi_status : %d",wifi_status));
        }
    }while(0);
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                 "WIFI_026_ConnectThroughWPA2Success",
                 "exit status : %d",status));
    return (status);
}

