/******************************************************************************
 *           Copyright (c) 2017       : Cisco Systems                         *
 *                                                                            *
 *          P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ******************************************************************************
 * The copyright of this document is vested in Cisco Systems Ltd.             *
 * without whose prior written permission its contents must not be            *
 * published,  adapted or reproduced in any form or disclosed or              *
 * issued to any third party.                                                 *
 ******************************************************************************
 *
 *  Project Name               :  AppEngine
 *  Task/Module Name           :  netflix util
 *  File Name                  :  netflixutil.c
 *  Author                     :  smarudha
 *  Originated                 :
 *
 *  Description                : App Engine interface for Netflix App Utility
 *                               Functionalities
 *
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $ Revision:   1.0 $Author:  smarudha  $Date: 30-Jun-2017 $
 *
 *****************************************************************************/

/* Common Includes */
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include "type.h"
#include "hditype.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "xtv1_037.h"
#include "apitype.h"
#include "apigui.h"
#include "device.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "apiofs.h"
#include "apisienq.h"
#include "apitype.h"
#include "apisvm.h"
#include "apicagen.h"
#include "apidlddg.h"
#include "locator.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "transportstream.h"
#include "applog.h"
#include "diagnostics.h"
#include "systemtime.h"
#include "systemconfig.h"
#include "netflixutil.h"
#include "NfxVersion.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"



#if (defined _DEBUG  || defined WIN32)
#define EPGE_DBG(params)  EPGE_NFX_DBG(params)
#else
#ifdef NFX_PARTNER_PRINTF
#define EPGE_ENTRY_DBG(params) do { printf("FUN: %s | LINE: %d | INFO | ", __FUNCTION__, __LINE__);printf params; printf("\n"); } while (0)
#define EPGE_DBG(params)       do { printf("FUN: %s | LINE: %d | INFO | ", __FUNCTION__, __LINE__);printf params; printf("\n"); } while (0)
#define EPGE_EXIT_DBG(params)  do { printf("FUN: %s | LINE: %d | INFO | ", __FUNCTION__, __LINE__);printf params; printf("\n"); } while (0)
#else
#define EPGE_DBG(params)
#endif
#endif

/****************** MACROS Defined ********************/
#define SOFTWARE_VERSION_SEPERATOR_SIZE              1
#define SOFTWARE_VERSION_SEPERATOR                   " "
#define SOFTWARE_VERSION_DELIMITOR                   "@"
#define DATA_TYPE_UNIT_SIZE                          1


/*********************Static/Internal Functions ******************************/
static STATUS GetFormattedSWVersion(UBYTE* version_string, const UBYTE* unformatted_version);
static STATUS GetSoftwareVersion(UBYTE* software_version);

/*********************External Functions exposed******************************/

/******************************************************************************
 *  Function    : ENGAPINFXUTIL_GetNetflixSWVersion
 *
 *  Description : Get the Netflix Software Version info
 *
 *  Parameters  : _out_ p_netflix_sw_version
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
 *****************************************************************************/
STATUS ENGAPINFXUTIL_GetNetflixSWVersion(UBYTE* p_netflix_sw_version)
{
    STATUS status = NOT_OK;
    STATUS ret_status = ERROR;
    int32_t nrdp_ver_length = 0;
    int32_t sw_ver_length = 0;
    int32_t netflix_sw_length = 0;
    errno_t err_status = EINVAL;
    UBYTE software_version[ENG_MAX_NETFLIX_NRDP_SDK_VERSION_LENGTH];

    EPGE_ENTRY_DBG(("ENGAPINFXUTIL_GetNetflixSWVersion: Entry"));

    do
    {
        if(NULL == p_netflix_sw_version)
        {
            EPGE_ERROR_DBG(("ENGAPINFXUTIL_GetNetflixNRDPVersion Invalid Input Parameter"));
            break;
        }

        nrdp_ver_length = strlen((char *)NFX_NRDP_SDK_VERSION);
        if((0 >= nrdp_ver_length) || (ENG_MAX_NETFLIX_NRDP_SDK_VERSION_LENGTH <= nrdp_ver_length))
        {
            EPGE_ERROR_DBG(("ENGAPINFXUTIL_GetNetflixSWVersion Invalid NRDP SDK Version Length[%d]",
                            nrdp_ver_length));
            break;
        }

        err_status = strncpy_s((char *)p_netflix_sw_version,
                               (rsize_t)ENG_MAX_NETFLIX_NRDP_SDK_VERSION_LENGTH,
                               (char *)NFX_NRDP_SDK_VERSION,
                               (rsize_t)nrdp_ver_length);
        if(EOK != err_status)
        {
            EPGE_ERROR_DBG(("ENGAPINFXUTIL_GetNetflixSWVersion Strncpy failed for p_netflix_sw_version"));
            break;
        }

        EPGE_DBG(("ENGAPINFXUTIL_GetNetflixSWVersion Netflix NRDP SDK Version => %s of Length %d",
                   p_netflix_sw_version, nrdp_ver_length));

        err_status = memset_s((void *)software_version,
                          (rsize_t)ENG_MAX_NETFLIX_NRDP_SDK_VERSION_LENGTH,
                          0,
                          (rsize_t)ENG_MAX_NETFLIX_NRDP_SDK_VERSION_LENGTH);
        if(EOK != err_status)
        {
            EPGE_ERROR_DBG(("ENGAPINFXUTIL_GetNetflixSWVersion Memset failed for software_version[%d]",
                            err_status));
            break;
        }

        status = GetSoftwareVersion(software_version);
        if(OK != status)
        {
            EPGE_ERROR_DBG(("ENGAPINFXUTIL_GetNetflixSWVersion failed to get software version[%d]",
                            status));
            break;
        }

        sw_ver_length = strlen((char *)software_version);
        netflix_sw_length = nrdp_ver_length + sw_ver_length + SOFTWARE_VERSION_SEPERATOR_SIZE;
        if((0 >= sw_ver_length) || 
           (ENG_MAX_NETFLIX_NRDP_SDK_VERSION_LENGTH <= netflix_sw_length))
        {
            EPGE_ERROR_DBG(("ENGAPINFXUTIL_GetNetflixSWVersion Invalid NETFLIX SW Length[%d]",
                            sw_ver_length));
            break;
        }

        err_status = strncat_s((char *)p_netflix_sw_version,
                               (rsize_t)ENG_MAX_NETFLIX_NRDP_SDK_VERSION_LENGTH,
                               (const char *)SOFTWARE_VERSION_SEPERATOR,
                               (rsize_t)SOFTWARE_VERSION_SEPERATOR_SIZE);
        if(EOK != err_status)
        {
            EPGE_ERROR_DBG(("Failed to do Strncat for p_netflix_sw_version"));
            break;
        }

        err_status = strncat_s((char *)p_netflix_sw_version,
                               (rsize_t)ENG_MAX_NETFLIX_NRDP_SDK_VERSION_LENGTH,
                               (const char *)software_version,
                               (rsize_t)sw_ver_length);
        if(EOK != err_status)
        {
            EPGE_ERROR_DBG(("Failed to do Strncat for p_netflix_sw_version"));
            break;
        }

        ret_status = OK;
        EPGE_DBG(("ENGAPINFXUTIL_GetNetflixNRDPVersion: Netflix SW Version: %s", p_netflix_sw_version));
    }while(false);

    EPGE_EXIT_DBG(("ENGAPINFXUTIL_GetNetflixNRDPVersion: Exit"));

    return ret_status;
}


/*********************Static/Internal Functions ******************************/


/******************************************************************************
 * Function   : GetSoftwareVersion
 * Scope      : Static
 * Description: This function gives Software Version
 * Input Parameter:
 *    None.
 * Output Parameter:
 *    software_version
 *    Output Parameter Size is 128 Bytes
 * Return Value:
 *    OK    - If softwareVersion is found
 *    ERROR - If failed to get the softwareVersion
 *****************************************************************************/
static STATUS GetSoftwareVersion(UBYTE *software_version)
{
    STATUS                   ret_status = ERROR;
    STATUS                   status     = ERROR;
    errno_t                  err_status = EINVAL;
    DIAGNOSTICS_SOFTWARE software_diagnostics;

    EPGE_ENTRY_DBG(("GetSoftwareVersion: Entry"));

    do
    {
        if(NULL == software_version)
        {
            EPGE_ERROR_DBG(("Invalid Argument"));
            break;
        }

        /* Individually perform Memset for each members of  DIAGNOSTICS_SOFTWARE */
        /* This is because Cisco Safe C library has limitation */
        err_status = memset_s((void*)&(software_diagnostics.componentName),
                              (rsize_t)VERSION_STRING_SIZE,
                              0,
                              (rsize_t)VERSION_STRING_SIZE);
        if(EOK != err_status)
        {
            EPGE_ERROR_DBG(("Failed to do Memset for software_diagnostics.componentName"));
            break;
        }

        err_status = memset_s((void*)&(software_diagnostics.componentVersionByteArray),
                              (rsize_t)VERSION_STRING_SIZE,
                              0,
                              (rsize_t)VERSION_STRING_SIZE);
        if(EOK != err_status)
        {
            EPGE_ERROR_DBG(("Failed to do Memset for software_diagnostics.componentVersionByteArray"));
            break;
        }

        err_status = memset_s((void*)&(software_diagnostics.componentVersionID),
                              (rsize_t)VERSION_STRING_SIZE,
                              0,
                              (rsize_t)VERSION_STRING_SIZE);
        if(EOK != err_status)
        {
            EPGE_ERROR_DBG(("Failed to do Memset for software_diagnostics.componentVersionID"));
            break;
        }

        err_status = memset_s((void*)&(software_diagnostics.componentProcType),
                              (rsize_t)VERSION_STRING_SIZE,
                              0,
                              (rsize_t)VERSION_STRING_SIZE);
        if(EOK != err_status)
        {
            EPGE_ERROR_DBG(("Failed to do Memset for software_diagnostics.componentProcType"));
            break;
        }

        err_status = memset_s((void*)&(software_diagnostics.componentBuildType),
                              (rsize_t)VERSION_STRING_SIZE,
                              0,
                              (rsize_t)VERSION_STRING_SIZE);
        if(EOK != err_status)
        {
            EPGE_ERROR_DBG(("Failed to do Memset for software_diagnostics.componentBuildType"));
            break;
        }

        err_status = memset32_s((uint32_t*)&(software_diagnostics.componentVersionDate),
                                 (rsize_t)DATA_TYPE_UNIT_SIZE,
                                  0,
                                 (rsize_t)DATA_TYPE_UNIT_SIZE);
        if(EOK != err_status)
        {
            EPGE_ERROR_DBG(("Failed to do Memset for software_diagnostics.componentVersionDate"));
            break;
        }

        if(OK != ENGAPIDiagnosticsGetSoftwareDiagnostics(&software_diagnostics, RECVSOFTWARE))
        {
            EPGE_ERROR_DBG(("Failed to get Software Diagnostics"));
            break;
        }

        if(NULL == software_diagnostics.componentVersionByteArray)
        {
            EPGE_ERROR_DBG(("Failed to get Software Version Byte array"));
            break;
        }

        EPGE_DBG(("Got Software Version Successfully: %s", software_diagnostics.componentVersionByteArray));

        status = GetFormattedSWVersion(software_version, (const UBYTE*)software_diagnostics.componentVersionByteArray);
        if(OK != status)
        {
            EPGE_ERROR_DBG(("Failed to Format Software Version"));
            break;
        }

        ret_status = OK;
        EPGE_DBG(("Got Formatted Software Version Successfully: %s", software_version));

    }while(false);

    EPGE_EXIT_DBG(("GetSoftwareVersion: Exit"));

    return ret_status;
}


/******************************************************************************
 * Function   : GetFormattedSWVersion
 * Scope      : Static
 * Description: This function Converts Unformatted Software Version
 *              to desired format
 * Input Parameter:
 *    unformatted_version.
 * Output Parameter:
 *    version_string
 * Return Value:
 *    OK    - If Formatted softwareVersion is Successfully obtained
 *    ERROR - If it fails to get the Formatted softwareVersion
 *****************************************************************************/
static STATUS GetFormattedSWVersion(UBYTE* version_string, const UBYTE* unformatted_version)
{
    UBYTE temp_string[VERSION_STRING_SIZE];
    UBYTE *ptr_token = NULL;
    STATUS status = ERROR;
    errno_t err_status = EINVAL;
    int32_t version_length = 0;
    int32_t date_length = 0;
    int32_t sw_version_length = 0;

    EPGE_ENTRY_DBG(("GetFormattedSWVersion"));

    do
    {
        if((NULL == version_string) || (NULL == unformatted_version))
        {
            EPGE_ERROR_DBG(("GetFormattedSWVersion Invalid Input/Output Parameter"));
            break;
        }

        EPGE_DBG(("GetFormattedSWVersion Unformatted Version %s", unformatted_version));

        err_status = memset_s((void *)temp_string,
                              (rsize_t)VERSION_STRING_SIZE,
                              0,
                              (rsize_t)VERSION_STRING_SIZE);
        if(EOK != err_status)
        {
            EPGE_ERROR_DBG(("Failed to do Memset for temp_string"));
            break;
        }

        err_status = strncpy_s((char *)temp_string,
                               (rsize_t)VERSION_STRING_SIZE,
                               (const char*)unformatted_version,
                               (rsize_t)(VERSION_STRING_SIZE - 1));
        if(EOK != err_status)
        {
            EPGE_ERROR_DBG(("Failed to do Strncpy for temp_string"));
            break;
        }

        /* Skip Component Name */
        ptr_token = (UBYTE *)strtok((char *)temp_string, (const char *)SOFTWARE_VERSION_DELIMITOR);
        if (NULL == ptr_token)
        {
            EPGE_ERROR_DBG(("GetFormattedSWVersion: NULL Ptr Cant proceed further"));
            break;
        }

        /* Skip Object Name */
        ptr_token = (UBYTE *)strtok(NULL, (const char *)SOFTWARE_VERSION_DELIMITOR);
        if (NULL == ptr_token)
        {
            EPGE_ERROR_DBG(("GetFormattedSWVersion: NULL Ptr Cant proceed further"));
            break;
        }

        /* Get Version ID */
        ptr_token = (UBYTE *)strtok(NULL, (const char *)SOFTWARE_VERSION_DELIMITOR);
        if (NULL == ptr_token)
        {
            EPGE_ERROR_DBG(("GetFormattedSWVersion Invalid Version Info"));
            break;
        }

        version_length = strlen((const char *)ptr_token);
        if ((0 > version_length) || (ENG_MAX_NETFLIX_NRDP_SDK_VERSION_LENGTH <= version_length))
        {
            EPGE_ERROR_DBG(("GetFormattedSWVersion Invalid Version Length"));
            break;
        }

        err_status = strncpy_s((char *)version_string,
                               (rsize_t)ENG_MAX_NETFLIX_NRDP_SDK_VERSION_LENGTH,
                               (const char *)ptr_token,
                               (rsize_t)version_length);
        if(EOK != err_status)
        {
            EPGE_ERROR_DBG(("Failed to do Strncpy for version_string"));
            break;
        }
        EPGE_DBG(("GetFormattedSWVersion: Version ID: %s", version_string));

        /* Skip Product Type */
        ptr_token = (UBYTE *)strtok(NULL, (const char *)SOFTWARE_VERSION_DELIMITOR);
        if (NULL == ptr_token)
        {
            EPGE_ERROR_DBG(("GetFormattedSWVersion: NULL Ptr Cant proceed further"));
            break;
        }

        /* Skip Build type (Product/Debug)  */
        ptr_token = (UBYTE *)strtok(NULL, (const char *)SOFTWARE_VERSION_DELIMITOR);
        if (NULL == ptr_token)
        {
            EPGE_ERROR_DBG(("GetFormattedSWVersion: NULL Ptr Cant proceed further"));
            break;
        }

        /* Get date from string */
        ptr_token = (UBYTE *)strtok(NULL, (const char *)SOFTWARE_VERSION_DELIMITOR);
        if (NULL == ptr_token)
        {
            EPGE_ERROR_DBG(("GetFormattedSWVersion Invalid Date Info"));
            break;
        }

        date_length = strlen((const char *)ptr_token);
        sw_version_length = version_length + date_length + SOFTWARE_VERSION_SEPERATOR_SIZE;

        if ((0 > date_length) || (ENG_MAX_NETFLIX_NRDP_SDK_VERSION_LENGTH <= sw_version_length))
        {
            EPGE_ERROR_DBG(("GetFormattedSWVersion Invalid Date Length"));
            break;
        }

        err_status = strncat_s((char *)version_string,
                               (rsize_t)ENG_MAX_NETFLIX_NRDP_SDK_VERSION_LENGTH,
                               (const char *)SOFTWARE_VERSION_SEPERATOR,
                               (rsize_t)SOFTWARE_VERSION_SEPERATOR_SIZE);
        if(EOK != err_status)
        {
            EPGE_ERROR_DBG(("Failed to do Strncat for version_string"));
            break;
        }

        err_status = strncat_s((char *)version_string,
                               (rsize_t)ENG_MAX_NETFLIX_NRDP_SDK_VERSION_LENGTH,
                               (const char *)ptr_token,
                               (rsize_t)date_length);
        if(EOK != err_status)
        {
            EPGE_ERROR_DBG(("Failed to do Strncat for version_string"));
            break;
        }

        status = OK;
        EPGE_DBG(("GetFormattedSWVersion: SW Version: %s", version_string));
    }while(false);

    return status;
}

