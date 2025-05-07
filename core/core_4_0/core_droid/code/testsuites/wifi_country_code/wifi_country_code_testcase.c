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
*  Task/Module Name    : WIFI Country Code
*  File Name           : wifi_country_code_testcase.c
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
#include "wifi_country_code_testcase.h"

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
static STATUS Test_WIFI_CC_InitialiseWifiDongle(UBYTE device_number,
                                   WIFI_SET_PARAM *set_interface_config,
                                   WIFI_SET_PARAM *set_power_mode,
                                   WIFI_GET_PARAM *wifi_get_capabilities);
static UBYTE Test_WIFI_CC_GetWifiDeviceNumber(UBYTE *dev_number);

static STATUS Test_WIFI_setCC(UBYTE device_number,
                                   WIFI_SET_PARAM *set_interface_config,
                                   WIFI_GET_PARAM *wifi_get_capabilities);

extern STATUS ENGAPIWifiGetCountryCode(_out_ COUNTRY_CODE * country_code);
char *gWifiDomain = NULL;
int gWifiChk = 0;

/******************************************************************************/
/*   Function Name   : Test_WIFI_CC_InitialiseWifiDongle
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

static STATUS Test_WIFI_CC_InitialiseWifiDongle(UBYTE device_number,
                                   WIFI_SET_PARAM *set_interface_config,
                                   WIFI_SET_PARAM *set_power_mode,
                                   WIFI_GET_PARAM *wifi_get_capabilities)
{
    STATUS ret_status = OK;
    UBYTE power_state = WIFI_POWER_MODE_ON;
    WIFI_DEVICE_CAPS wifi_capabilities;
    WIFI_INTERFACE_CONFIG interface_config;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                     "Test_WIFI_CC_InitialiseWifiDongle",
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
                             "Test_WIFI_CC_InitialiseWifiDongle",
                             "APIWifiGetParam DEVICE CAPS !!!!!FAILED, status = %d",ret_status));
            break;
        }
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
             "Test_WIFI_CC_InitialiseWifiDongle",
             "estimated_connect_time[%ld]\nestimated_scan_time[%ld]\nfeatures[%ld]",
             wifi_get_capabilities->wifi_capabilities->estimated_connect_time,
             wifi_get_capabilities->wifi_capabilities->estimated_scan_time,
             wifi_get_capabilities->wifi_capabilities->features));
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
             "Test_WIFI_CC_InitialiseWifiDongle",
             "operating_modes[%d]\nwps_config_methods[%d]",
             wifi_get_capabilities->wifi_capabilities->operating_modes,
             wifi_get_capabilities->wifi_capabilities->wps_config_methods));
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
             "Test_WIFI_CC_InitialiseWifiDongle",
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
                             "Test_WIFI_CC_InitialiseWifiDongle",
                             "APIWifiSetParam INTRFACE CONFIG !!!!!FAILED, ret_status = %d",ret_status));
            break;
        }

        set_power_mode->power_state = &power_state;
        ret_status = APIWifiSetParam(device_number, WIFI_SET_PARAM_POWER_MODE, set_power_mode);

        if(OK != ret_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_WIFI_CC_InitialiseWifiDongle",
                            "APIWifiSetParam POWER_MODE !!!!!FAILED, ret_status = %d",ret_status));
            break;
        }
        f_test_wifi_power_state = TRUE;
    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "Test_WIFI_CC_InitialiseWifiDongle",
              "EXIT ret_status : %d",ret_status));
    return (ret_status);
}


/*lint -e40*//*lint -e10*/
/******************************************************************************/
/*   Function Name   : Test_WIFI_CC_GetWifiDeviceNumber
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
static UBYTE Test_WIFI_CC_GetWifiDeviceNumber(UBYTE *dev_number)
{
    STATUS status = NOT_OK;
    UBYTE wifi_name[MAX_LENGTH_USB_DEVICE_NAME] = "ce00";
    PNP_DEVICE_INFO_EX pnp_dev_info[MAX_NUMBER_OF_PNPDEVICES];
    USHORT num_of_device = MAX_NUMBER_OF_PNPDEVICES;
    USHORT device_index = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                     "Test_WIFI_CC_GetWifiDeviceNumber", "entry"));

    do
    {
        status = APIGetPnPDeviceInfoList(&pnp_dev_info[0], &num_of_device,
                         BUS_TYPE_USB, PNP_DEVICE_WIFI);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "Test_WIFI_CC_GetWifiDeviceNumber", 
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
                                 "Test_WIFI_CC_GetWifiDeviceNumber",
                                 "device number : %d",(*dev_number)));
                break;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                                  "Test_WIFI_CC_GetWifiDeviceNumber",
                                  "device not found"));
                status = NOT_OK;
            }
        }
    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                       "Test_WIFI_CC_GetWifiDeviceNumber",
                       "exit status : %d",status));

    return (status);
}

/******************************************************************************/
/*   Function Name   : Test_WIFI_setCC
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

static STATUS Test_WIFI_setCC(UBYTE device_number,
                                   WIFI_SET_PARAM *set_interface_config,
                                   WIFI_GET_PARAM *wifi_get_capabilities)
{
    STATUS ret_status = OK;
    UBYTE power_state = WIFI_POWER_MODE_ON;
    WIFI_DEVICE_CAPS wifi_capabilities;
//    WIFI_INTERFACE_CONFIG interface_config;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                     "Test_WIFI_setCC",
                     "ENTRY"));

    do
    {
        memset(&wifi_capabilities,0,sizeof(WIFI_DEVICE_CAPS));

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                         "Test_WIFI_setCC",
                         "set_interface_config->interface_config.regulatory_domain = %s",set_interface_config->interface_config->regulatory_domain));

        wifi_get_capabilities->wifi_capabilities = &wifi_capabilities;
        ret_status = APIWifiGetParam(device_number, WIFI_GET_PARAM_DEVICE_CAPABILITIES,
                                     wifi_get_capabilities);
        if(ret_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                             "Test_WIFI_setCC",
                             "APIWifiGetParam DEVICE CAPS !!!!!FAILED, status = %d",ret_status));
            break;
        }
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
             "Test_WIFI_setCC",
             "estimated_connect_time[%ld]\nestimated_scan_time[%ld]\nfeatures[%ld]",
             wifi_get_capabilities->wifi_capabilities->estimated_connect_time,
             wifi_get_capabilities->wifi_capabilities->estimated_scan_time,
             wifi_get_capabilities->wifi_capabilities->features));
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
             "Test_WIFI_setCC",
             "operating_modes[%d]\nwps_config_methods[%d]",
             wifi_get_capabilities->wifi_capabilities->operating_modes,
             wifi_get_capabilities->wifi_capabilities->wps_config_methods));
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
             "Test_WIFI_setCC",
             "uuid[%x:%x:%x:%x:%x:%x:%x:%x:%x:%x:%x:%x:%x:%x:%x:%x]",
             wifi_get_capabilities->wifi_capabilities->uuid[0],wifi_get_capabilities->wifi_capabilities->uuid[1],
             wifi_get_capabilities->wifi_capabilities->uuid[2],wifi_get_capabilities->wifi_capabilities->uuid[3],
             wifi_get_capabilities->wifi_capabilities->uuid[4],wifi_get_capabilities->wifi_capabilities->uuid[5],
             wifi_get_capabilities->wifi_capabilities->uuid[6],wifi_get_capabilities->wifi_capabilities->uuid[7],
             wifi_get_capabilities->wifi_capabilities->uuid[8],wifi_get_capabilities->wifi_capabilities->uuid[9],
             wifi_get_capabilities->wifi_capabilities->uuid[10],wifi_get_capabilities->wifi_capabilities->uuid[11],
             wifi_get_capabilities->wifi_capabilities->uuid[12],wifi_get_capabilities->wifi_capabilities->uuid[13],
             wifi_get_capabilities->wifi_capabilities->uuid[14],wifi_get_capabilities->wifi_capabilities->uuid[15]));

        set_interface_config->interface_config->operating_mode = WIFI_OPERATING_MODE_MANAGED;
        
        ret_status = APIWifiSetParam(device_number, WIFI_SET_PARAM_INTERFACE_CONFIGURATION, 
                                                       set_interface_config);

        if(OK != ret_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                             "Test_WIFI_setCC",
                             "APIWifiSetParam INTRFACE CONFIG !!!!!FAILED, ret_status = %d",ret_status));
            break;
        }


    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "Test_WIFI_CC_InitialiseWifiDongle",
              "EXIT ret_status : %d",ret_status));
    return (ret_status);
}

/******************************************************************************/
/*   Function Name   : WIFI_CC_001_GetWifiDeviceNum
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
STATUS WIFI_CC_001_GetWifiDeviceNum(void)
{
    STATUS wifi_status = OK;

    UBYTE device_number = 0xFF;/*Initialised to invalid device number */

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                     "WIFI_CC_001_GetWifiDeviceNum",
                     "entry GOUTAM HEGDE"));

    wifi_status = Test_WIFI_CC_GetWifiDeviceNumber(&device_number);
    if(OK != wifi_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                       "WIFI_CC_001_GetWifiDeviceNum",
                       "Test_WIFI_CC_GetWifiDeviceNumber Failed wifi_status : %d",wifi_status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                  "WIFI_CC_001_GetWifiDeviceNum", 
                  "Test_WIFI_CC_GetWifiDeviceNumber [wifi_status : %d]\ndevice_number : %d",
                  wifi_status,device_number));
    }

    return (wifi_status);
}


/******************************************************************************/
/*   Function Name   : WIFI_CC_002_InitWifiDongle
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
STATUS WIFI_CC_002_InitWifiDongle(void)
{
    STATUS status = NOT_OK;
    STATUS wifi_status = OK;
    UBYTE device_number = 0xFF;
    WIFI_GET_PARAM wifi_get_capabilities;
    WIFI_SET_PARAM set_interface_config;
    WIFI_SET_PARAM set_power_mode;

    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                     "WIFI_CC_002_InitWifiDongle", "entry"));

    do
    {
        memset(&wifi_get_capabilities,0,sizeof(WIFI_GET_PARAM));
        memset(&set_interface_config,0,sizeof(WIFI_SET_PARAM));
        memset(&set_power_mode,0,sizeof(WIFI_SET_PARAM));

        wifi_status = Test_WIFI_CC_GetWifiDeviceNumber(&device_number);

        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "WIFI_CC_002_InitWifiDongle",
                "Test_WIFI_CC_GetWifiDeviceNumber Failed wifi_status : %d",wifi_status));
            break;
        }
        if(FALSE == f_test_wifi_power_state)
        {
            wifi_status = Test_WIFI_CC_InitialiseWifiDongle(device_number,
                                                         &set_interface_config,
                                                         &set_power_mode,
                                                         &wifi_get_capabilities);
            if(OK != wifi_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "WIFI_CC_002_InitWifiDongle", 
                    "Test_WIFI_CC_InitialiseWifiDongle Failed wifi_status : %d",wifi_status));
                break;
            }
        }
        status = OK;
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                           "WIFI_CC_002_InitWifiDongle",
                           "SUCCESS status : %d",status));
    }while(0);
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
              "WIFI_CC_002_InitWifiDongle", 
              "status : %d",status));
    return (status);
}



/******************************************************************************/
/*   Function Name   : WIFI_CC_002_SetCountryCode
 *   brief           : This function is used to set and test the country code 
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
 *  Precondition : Dongle should be present
 ******************************************************************************/
STATUS WIFI_CC_002_SetCountryCode(void)
{
    STATUS status = NOT_OK;
    STATUS wifi_status = OK;
    UBYTE device_number = 0xFF;
    WIFI_GET_PARAM wifi_get_capabilities;
    WIFI_INTERFACE_CONFIG interface_config = {0};
    WIFI_SET_PARAM set_interface_config = {0};
    COUNTRY_CODE *countrycode = (COUNTRY_CODE *)malloc(10*sizeof(char));
    char *wifi_domain = (char *)malloc(WIFI_DOMAIN_LENGTH*sizeof(char));

    set_interface_config.interface_config = (WIFI_INTERFACE_CONFIG *)malloc(sizeof(WIFI_INTERFACE_CONFIG));
     
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                      "WIFI_CC_002_SetCountryCode", "entry"));
    do
    {
        memset(&wifi_get_capabilities,0,sizeof(WIFI_GET_PARAM));
        memset(wifi_domain,0,WIFI_DOMAIN_LENGTH*sizeof(char));

        wifi_status = Test_WIFI_CC_GetWifiDeviceNumber(&device_number);

        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "WIFI_CC_002_SetCountryCode",
                            "Test_WIFI_CC_GetWifiDeviceNumber Failed wifi_status : %d",wifi_status));
            break;
        }
        countrycode->country[0] = 'U';
        countrycode->country[1] = 'A';
        countrycode->country[2] = 'E';

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "WIFI_CC_002_SetCountryCode","countrycode->country[0] = %c\n", countrycode->country[0]));
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "WIFI_CC_002_SetCountryCode","countrycode->country[1] = %c\n", countrycode->country[1]));
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "WIFI_CC_002_SetCountryCode","countrycode->country[2] = %c\n", countrycode->country[2]));
        
        status = CLIENT_GetWifiRegulatoryDomain(countrycode, &interface_config.regulatory_domain);

        memcpy(wifi_domain, interface_config.regulatory_domain, WIFI_DOMAIN_LENGTH*sizeof(UBYTE));
        memcpy(set_interface_config.interface_config->regulatory_domain, interface_config.regulatory_domain, WIFI_DOMAIN_LENGTH*sizeof(UBYTE));
        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "WIFI_CC_002_SetCountryCode", 
                        "interface_config.regulatory_domain[0] = %c, interface_config.regulatory_domain[1] = %c, interface_config.regulatory_domain[2] = %c \n",
                        interface_config.regulatory_domain[0], interface_config.regulatory_domain[1], interface_config.regulatory_domain[2]));
        
        gWifiChk = 1;
         
        wifi_status = Test_WIFI_setCC(device_number, &set_interface_config, &wifi_get_capabilities);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "WIFI_CC_002_SetCountryCode", 
                            "Test_WIFI_CC_InitialiseWifiDongle Failed wifi_status : %d",wifi_status));
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "WIFI_CC_002_SetCountryCode",
                        "SUCCESS status : %d",status));
    }while(0);

    if((gWifiDomain[0] == *wifi_domain) && (gWifiDomain[1] == *++wifi_domain))
    {
        status = OK;
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                        "WIFI_CC_002_SetCountryCode", 
                        "Comparison Success"));
    }
    else
    {
        status = NOT_OK;
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                        "WIFI_CC_002_SetCountryCode", "ERROR"));
    }

    free(gWifiDomain);
    free(countrycode);
    free(set_interface_config.interface_config);


    
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                    "WIFI_CC_002_InitWifiDongle", 
                    "status : %d",status));
        
 return (status);
}

/******************************************************************************/
/*   Function Name   : WIFI_CC_003_SetCountryCode
 *   brief           : This function is used to set and test the country code 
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
 *  Precondition : Dongle should be present
 ******************************************************************************/
STATUS WIFI_CC_003_SetCountryCode(void)
{
    STATUS status = NOT_OK;
    STATUS wifi_status = OK;
    UBYTE device_number = 0xFF;
    WIFI_GET_PARAM wifi_get_capabilities;
    WIFI_INTERFACE_CONFIG interface_config = {0};
    WIFI_SET_PARAM set_interface_config = {0};
    COUNTRY_CODE *countrycode = (COUNTRY_CODE *)malloc(10*sizeof(char));
    char *wifi_domain = (char *)malloc(WIFI_DOMAIN_LENGTH*sizeof(char));
    
    set_interface_config.interface_config = (WIFI_INTERFACE_CONFIG *)malloc(sizeof(WIFI_INTERFACE_CONFIG));
         
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                      "WIFI_CC_003_SetCountryCode", "entry"));
    do
    {
        memset(&wifi_get_capabilities,0,sizeof(WIFI_GET_PARAM));
        memset(wifi_domain,0,WIFI_DOMAIN_LENGTH*sizeof(char));
    
        wifi_status = Test_WIFI_CC_GetWifiDeviceNumber(&device_number);
    
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                             "WIFI_CC_003_SetCountryCode",
                             "Test_WIFI_CC_GetWifiDeviceNumber Failed wifi_status : %d",wifi_status));
            break;
        }
        countrycode->country[0] = 'J';
        countrycode->country[1] = 'O';
        countrycode->country[2] = 'R';
    
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "WIFI_CC_003_SetCountryCode","countrycode->country[0] = %c\n", countrycode->country[0]));
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "WIFI_CC_003_SetCountryCode","countrycode->country[1] = %c\n", countrycode->country[1]));
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "WIFI_CC_003_SetCountryCode","countrycode->country[2] = %c\n", countrycode->country[2]));
            
        status = CLIENT_GetWifiRegulatoryDomain(countrycode, &interface_config.regulatory_domain);
    
        memcpy(wifi_domain, interface_config.regulatory_domain, WIFI_DOMAIN_LENGTH*sizeof(UBYTE));
        memcpy(set_interface_config.interface_config->regulatory_domain, interface_config.regulatory_domain, WIFI_DOMAIN_LENGTH*sizeof(UBYTE));
            
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "WIFI_CC_003_SetCountryCode", 
                        "interface_config.regulatory_domain[0] = %c, interface_config.regulatory_domain[1] = %c, interface_config.regulatory_domain[2] = %c \n",
                        interface_config.regulatory_domain[0], interface_config.regulatory_domain[1], interface_config.regulatory_domain[2]));
        
        gWifiChk = 1;
             
        wifi_status = Test_WIFI_setCC(device_number, &set_interface_config, &wifi_get_capabilities);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "WIFI_CC_003_SetCountryCode", 
                            "Test_WIFI_CC_InitialiseWifiDongle Failed wifi_status : %d",wifi_status));
        }
    
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "WIFI_CC_003_SetCountryCode",
                        "SUCCESS status : %d",status));
    }while(0);
    
    
    if((gWifiDomain[0] == *wifi_domain) && (gWifiDomain[1] == *++wifi_domain))
    {
        status = OK;
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                        "WIFI_CC_003_SetCountryCode", 
                        "Comparison Success"));
    }
    else
    {
        status = NOT_OK;
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                        "WIFI_CC_003_SetCountryCode", "ERROR"));
    }
    
    free(gWifiDomain);
    free(countrycode);
    free(set_interface_config.interface_config);
        
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                    "WIFI_CC_003_SetCountryCode", 
                    "status : %d",status));
            
    return (status);
}

/******************************************************************************/
/*   Function Name   : WIFI_CC_004_SetCountryCode
 *   brief           : This function is used to set and test the country code 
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
 *  Precondition : Dongle should be present
 ******************************************************************************/
STATUS WIFI_CC_004_SetCountryCode(void)
{
    STATUS status = NOT_OK;
    STATUS wifi_status = OK;
    UBYTE device_number = 0xFF;
    WIFI_GET_PARAM wifi_get_capabilities;
    WIFI_INTERFACE_CONFIG interface_config = {0};
    WIFI_SET_PARAM set_interface_config = {0};
    COUNTRY_CODE *countrycode = (COUNTRY_CODE *)malloc(10*sizeof(char));
    char *wifi_domain = (char *)malloc(WIFI_DOMAIN_LENGTH*sizeof(char));
        
    set_interface_config.interface_config = (WIFI_INTERFACE_CONFIG *)malloc(sizeof(WIFI_INTERFACE_CONFIG));
             
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                     "WIFI_CC_004_SetCountryCode", "entry"));
    do
    {
        memset(&wifi_get_capabilities,0,sizeof(WIFI_GET_PARAM));
        memset(wifi_domain,0,WIFI_DOMAIN_LENGTH*sizeof(char));
        
        wifi_status = Test_WIFI_CC_GetWifiDeviceNumber(&device_number);
        
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                             "WIFI_CC_004_SetCountryCode",
                             "Test_WIFI_CC_GetWifiDeviceNumber Failed wifi_status : %d",wifi_status));
            break;
        }

        countrycode->country[0] = 'E';
        countrycode->country[1] = 'G';
        countrycode->country[2] = 'Y';
        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "WIFI_CC_004_SetCountryCode","countrycode->country[0] = %c\n", countrycode->country[0]));
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "WIFI_CC_004_SetCountryCode","countrycode->country[1] = %c\n", countrycode->country[1]));
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "WIFI_CC_004_SetCountryCode","countrycode->country[2] = %c\n", countrycode->country[2]));
                
        status = CLIENT_GetWifiRegulatoryDomain(countrycode, &interface_config.regulatory_domain);
        
        memcpy(wifi_domain, interface_config.regulatory_domain, WIFI_DOMAIN_LENGTH*sizeof(UBYTE));
        memcpy(set_interface_config.interface_config->regulatory_domain, interface_config.regulatory_domain, WIFI_DOMAIN_LENGTH*sizeof(UBYTE));
                
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "WIFI_CC_004_SetCountryCode", 
                        "interface_config.regulatory_domain[0] = %c, interface_config.regulatory_domain[1] = %c, interface_config.regulatory_domain[2] = %c \n",
                        interface_config.regulatory_domain[0], interface_config.regulatory_domain[1], interface_config.regulatory_domain[2]));
            
        gWifiChk = 1;
                 
        wifi_status = Test_WIFI_setCC(device_number, &set_interface_config, &wifi_get_capabilities);
        if(OK != wifi_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "WIFI_CC_004_SetCountryCode", 
                            "Test_WIFI_CC_InitialiseWifiDongle Failed wifi_status : %d",wifi_status));
        }
        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "WIFI_CC_004_SetCountryCode",
                        "SUCCESS status : %d",status));
    }while(0);
        
        
    if((gWifiDomain[0] == *wifi_domain) && (gWifiDomain[1] == *++wifi_domain))
    {
        status = OK;
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                        "WIFI_CC_004_SetCountryCode", 
                        "Comparison Success"));
    }
    else
    {
        status = NOT_OK;
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                        "WIFI_CC_004_SetCountryCode", "ERROR"));
    }
        
    free(gWifiDomain);
    free(countrycode);
    free(set_interface_config.interface_config);
            
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                    "WIFI_CC_004_SetCountryCode", 
                    "status : %d",status));
                
    return (status);
}

/******************************************************************************/
/*   Function Name   : WIFI_CC_005_GetCountryCode
 *   brief           : This function is used to get the country code  being set from EPGE.
 *                       This is based on the dvb country code from Smart Card.
 *                       This test case test the EPGE, so it is independent of all the above test cases.
 *
 *
 *   param[in]       : none
 *
 *   param[out]      : none
 *
 *   return          : STATUS
 *                     OK on success
 *                     NOT_OK  if wifi device not configured / SC country code is not mapped in client.h / setting country code to wifi driver failed.
 *
 *  Precondition : 'FEATURE_CONFIGURE_WIFI_DOMAIN' shall be enabled in the project.
 *                       In case of projects using Wifi Dongle, Dongle shall be attached.
 ******************************************************************************/
STATUS WIFI_CC_005_GetCountryCode(void)
{
    STATUS status = NOT_OK;
    COUNTRY_CODE country_code = {{0}};

    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                     "WIFI_CC_005_GetCountryCode", "entry"));

    do
    {
        status = ENGAPIWifiGetCountryCode(&country_code);
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                        "WIFI_CC_005_GetCountryCode", 
                        "status : %d",status));
    }while(0);

    return (status);
}

