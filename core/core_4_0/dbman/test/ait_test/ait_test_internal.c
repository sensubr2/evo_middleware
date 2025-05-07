/*****************************************************************************
*  Copyright (c) 2010       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :AIT CUNIT
*  Task/Module Name    :AIT CUNIT Common Function Implementation
*  File Name           :mhsi_test_internal.c
*  Author              :Tuttu Sunny
*  Originated          :29/04/2011
*
*  Description         :This file contains common functions related to suites
*                       and testcases.
*
******************************************************************************/
/* ANSI Includes */
#include <stdio.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdievent.h"
#include "device.h"
#include "hdifront.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apixdbg.h"
#include "api_ait.h"

/* Intermodule includes */
#include "database.h"
#include "svmevent.h"
#include "xt_t048.h"
#include "database.h"
#include "xconn.h"
#include "coredbg.h"

/* AIT Mock Includes */
#include "ait_test_internal.h"

/* C-Unit Includes */
#include "CUnit.h"
#include "Basic.h"
#include "Automated.h"
#include "TestRun.h"

/* GLOBAL FUNCTION IMPLEMENTATIONS */
/*****************************************************************************
 * Function Name :  AIT_CUNIT_AddTestSuite
 *
 * Description   :  This function will run suites and its respective testcase.
 *
 * Return        :  BOOLEAN, TRUE - if suite & test case registry success
 *                        FALSE - if suite & test case registry fails
 *
 * Param[in]     :  n_suites - currently not used
 * Param[in]     :  suite_from - suite start
 * Param[in]     :  suite_to - suite end
 *
 *****************************************************************************/
BOOLEAN AIT_CUNIT_AddTestSuite(ULONG n_suites, ULONG suite_from, ULONG suite_to)
{
    BOOLEAN            return_status = TRUE;
    ULONG        suite_loop = 1;
    CU_ErrorCode    error = CUE_SUCCESS;

    n_suites = n_suites; /* pc lint 715 */

    for(suite_loop = suite_from; suite_loop <= suite_to; suite_loop++)
    {
        switch(suite_loop)
        {
            case 1:
            {
                error = AIT_CUNIT_SuiteBasic(suite_loop);
            }
            break;
            case 2:
            {
                error = AIT_CUNIT_SuiteVersionChange(suite_loop);
            }
            break;
            case 3:
            {
                error = AIT_CUNIT_SuiteMultipleAITSections(suite_loop);
            }
            break;
            case 4:
            {
                error = AIT_CUNIT_SuiteMissingDescriptors(suite_loop);
            }
            break;
            case 5:
            {
                error = AIT_CUNIT_SuiteCheckAPIs(suite_loop);
            }
            break;
            case 6:
            {
                error = AIT_CUNIT_SuiteTimedoutScenarios(suite_loop);
            }
            break;
            default:
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            "AIT_CUNIT_AddTestSuite",
                            "--ERR-- ========= default case ========"));
            }
            break;
        }
        if(error != CUE_SUCCESS)
        {
            return_status = FALSE;
        }
        else
        {
            return_status = TRUE;
        }
    }
    return (return_status);
}

/*****************************************************************************
 * Function Name :  AIT_TEST_EnableApplicationType
 *
 * Description   :  This function Enales an Application Type.
 *
 * Return        :  AIT_CUNIT_STATUS_OK - success
 *                  AIT_CUNIT_STATUS_NOT_OK - failure
 *
 * Param         :  none
 *
*******************************************************************************/
STATUS AIT_TEST_EnableApplicationType(void)
{
    STATUS     ait_api_status = NOT_OK;
    XCONNECTION xconnection;

    xconnection = XCGetLiveXconnectionValue();
    /* Enable/Set an Application Type from the Application Layer */
    if((ait_api_status = APIAITEnableApplicationType(DVB_BROADCAST_APPLICATION, xconnection)) != OK)
    {
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_EnableApplicationType",
                    "APIAITEnableApplicationType failed with Err [0x%x]",
                    ait_api_status));
    }
    return (ait_api_status);
}

/*****************************************************************************
 * Function Name :  AIT_TestAll_Interfaces
 *
 * Description   :  This function test all the AIT API's .
 *                  Only Happy Scenarios
 *
 * Return        :  none
 *
 * Param         :  none
 *
 *****************************************************************************/
STATUS AIT_TestAll_Interfaces(void)
{
    STATUS     ait_api_status = NOT_OK;
    XCONNECTION xconnection;
    USHORT  applncount = 0, app_index = 0, count = 0;
    AIT_APPLICATION_IDENTIFIER application_id = {0};
    UBYTE control_code = 0;
    AIT_APPLICATION_DESCRIPTOR app_desc_values = {0};
    AIT_APP_SUPPORTED_PROFILE profile_list = {0};
    UBYTE usage_type = 0;
    USHORT no_of_app_types = 0;
    PMT_AIT_INFO ait_info_list[3];
    AIT_APP_BASIC_INFO basic_info;
    USHORT lang_count = 0;
    AIT_APP_NAME application_name[3];
    AIT_APP_ICON_DESC icon_desc;
    USHORT ext_app_count = 0;
    AIT_AUTH_EXT_APPLICATION ext_app_list[6];
    AIT_APP_TRANSPORT_PARAM transport_params = {0};
    AIT_APP_TRANSPORT_SELECTORBYTE app_transport_selectorbyte;
    AIT_SIMPLE_APP_LOCATION app_location;
    UBYTE boundary_ext_count = 0;
    AIT_SIMPLE_APP_BOUNDARY_EXT boundary_ext[2];
    AIT_GRAPHICS_CONSTRAINTS_DESC graphics_desc;
    AIT_APP_STORAGE_DESC storage_desc;
    AIT_APP_RECORDING_FLAG recording_flags;
    AIT_APP_REC_DESC rec_desc;
    AIT_APP_REC_LABEL   rec_label;
    UBYTE  component_tag[10];
    UBYTE  private_byte[10];
    UBYTE reserved[10];
    UBYTE sel_byte_len = 0;

    xconnection = XCGetLiveXconnectionValue();
    if((ait_api_status = APIAITGetNumberofApplicationTypes(&no_of_app_types,
                                                             xconnection)) != OK)
    {
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TestAll_Interfaces",
                    "APIAITGetNumberofApplicationTypes Failed"));
    }
    else
    {
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TestAll_Interfaces",
                    "APIAITGetNumberofApplicationTypes No of Applications Types = %d",
                    no_of_app_types));
    }

    TEST_ASSERT_EQUAL(ait_api_status, OK);
    if((ait_api_status = APIAITGetApplicationTypeList(&no_of_app_types,
                                                        ait_info_list,
                                                        xconnection)) != OK)
    {
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TestAll_Interfaces",
                    "APIAITGetApplicationTypeList Failed"));
    }
    else
    {
        for(count = 0; count < no_of_app_types; count++)
        {
            AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "AIT_TestAll_Interfaces",
                        "APIAITGetApplicationTypeList  APP TYPE = 0x%x, APP VERSION = %d , APP PID = 0x%x",
                        ait_info_list[count].app_type,
                        ait_info_list[count].app_version,
                        ait_info_list[count].pid));
        }
    }

    TEST_ASSERT_EQUAL(ait_api_status, OK);
    if((ait_api_status = APIAITGetNumberofApplications(DVB_BROADCAST_APPLICATION,
                                     &applncount,
                                     xconnection)) != OK)
    {
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TestAll_Interfaces",
                    "APIAITGetNumberofApplications Failed"));
    }
    else
    {
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TestAll_Interfaces",
                    "APIAITGetNumberofApplications No of Applications = %d",
                    applncount));
    }

    TEST_ASSERT_EQUAL(ait_api_status, OK);
    if(ait_api_status == OK )
    {
        for(app_index = 0; app_index < applncount ; app_index++)
        {
            if((ait_api_status != OK ) ||
                (ait_api_status = APIAITGetApplicationIdentifier(DVB_BROADCAST_APPLICATION,
                                                                    app_index,
                                                                    &application_id,
                                                                    xconnection)) != OK)
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "AIT_TestAll_Interfaces",
                                "APIAITGetApplicationIdentifier Failed with Err[0x%x]",
                                ait_api_status));
            }
            TEST_ASSERT_EQUAL(ait_api_status, OK);
            if((ait_api_status != OK ) ||
                (ait_api_status = APIAITGetControlCode(DVB_BROADCAST_APPLICATION,
                                                        &application_id,
                                                        &control_code,
                                                        xconnection)) != OK)
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "AIT_TestAll_Interfaces",
                                "APIAITGetControlCode Failed with Err[0x%x]",
                                ait_api_status));
            }
            TEST_ASSERT_EQUAL(ait_api_status, OK);
            memset((void *)&basic_info, 0, sizeof(AIT_APP_BASIC_INFO));
            if((ait_api_status != OK ) ||
                (ait_api_status = APIAITGetApplicationBasicInfo(DVB_BROADCAST_APPLICATION,
                                                                &application_id,
                                                                &basic_info,
                                                                xconnection)) != OK)
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "AIT_TestAll_Interfaces",
                                "APIAITGetApplicationBasicInfo Failed with Err[0x%x]",
                                ait_api_status));
            }
            TEST_ASSERT_EQUAL(ait_api_status, OK);
            memset((void *)&app_desc_values, 0, sizeof(AIT_APPLICATION_DESCRIPTOR));
            if((ait_api_status = APIAITGetApplicationDesc(DVB_BROADCAST_APPLICATION,
                                                            &application_id,
                                                            &app_desc_values,
                                                            xconnection)) != OK)
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "AIT_TestAll_Interfaces",
                                "APIAITGetApplicationDesc Failed with Err[0x%x]",
                                ait_api_status));
            }
            else
            {
                if((ait_api_status = APIAITGetApplicationProfiles(DVB_BROADCAST_APPLICATION,
                                                                    &application_id,
                                                                    &app_desc_values.application_profile_count,
                                                                    &profile_list,
                                                                    xconnection)) != OK)
                {
                    AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                                    INS_FILE_LINE,
                                    "AIT_TestAll_Interfaces",
                                    "APIAITGetApplicationProfiles Failed with Err[0x%x]",
                                    ait_api_status));
                }
                else
                {
                    AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                                    INS_FILE_LINE,
                                    "AIT_TestAll_Interfaces",
                                    "APIAITGetApplicationProfiles application_profile[%d], version_major[%d], version_minor [%d], version_micro[%d]",
                                    profile_list.application_profile,
                                    profile_list.version_major,
                                    profile_list.version_minor,
                                    profile_list.version_micro));
                }
                TEST_ASSERT_EQUAL(ait_api_status, OK);
            }
            TEST_ASSERT_EQUAL(ait_api_status, OK);
            if((ait_api_status != OK ) ||
                (ait_api_status = APIAITGetApplicationUsageType(DVB_BROADCAST_APPLICATION,
                                                                &application_id,
                                                                &usage_type,
                                                                xconnection)) != OK)
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "AIT_TestAll_Interfaces",
                                "APIAITGetApplicationUsageType Failed with Err[0x%x]",
                                ait_api_status));
                if(ait_api_status == AIT_DESC_NOT_PRESENT)
                {
                    /* Since this is not a Mandatory Desc , set the ret status to OK */
                    ait_api_status = OK;
                }
            }
            else
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "AIT_TestAll_Interfaces",
                                "APIAITGetApplicationUsageType Usage Type = 0x%x",
                                usage_type));
            }
            TEST_ASSERT_EQUAL(ait_api_status, OK);
            if((ait_api_status != OK ) ||
                (ait_api_status = APIAITGetNumberofAppNameLanguages(DVB_BROADCAST_APPLICATION,
                                                                    &application_id,
                                                                    &lang_count,
                                                                    xconnection)) != OK)
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "AIT_TestAll_Interfaces",
                                "APIAITGetNumberofAppNameLanguages Failed with Err[0x%x]",
                                ait_api_status));
            }
            else
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "AIT_TestAll_Interfaces",
                                "APIAITGetNumberofAppNameLanguages no of langs = %d",
                                lang_count));
            }
            TEST_ASSERT_EQUAL(ait_api_status, OK);
            memset((void *)application_name, 0, (3 * sizeof(AIT_APP_NAME)));
            if((ait_api_status != OK ) ||
                (ait_api_status = APIAITGetApplicationName(DVB_BROADCAST_APPLICATION,
                                                            &application_id,
                                                            &lang_count,
                                                            application_name,
                                                            xconnection)) != OK)
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "AIT_TestAll_Interfaces",
                                "APIAITGetApplicationName Failed with Err[0x%x]",
                                ait_api_status));
            }
            else
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "AIT_TestAll_Interfaces",
                                "APIAITGetApplicationName no of langs = %d",
                                lang_count));
            }
            TEST_ASSERT_EQUAL(ait_api_status, OK);
            memset((void *)&icon_desc, 0, sizeof(AIT_APP_ICON_DESC));
            if((ait_api_status != OK ) ||
                (ait_api_status = APIAITGetApplicationIconDesc(DVB_BROADCAST_APPLICATION,
                                                                &application_id,
                                                                &icon_desc,
                                                                xconnection)) != OK)
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "AIT_TestAll_Interfaces",
                                "APIAITGetApplicationIconDesc Failed with Err[0x%x]",
                                ait_api_status));
                if(ait_api_status == AIT_DESC_NOT_PRESENT)
                {
                    /* Since this is not a Mandatory Desc , set the ret status to OK */
                    ait_api_status = OK;
                }
            }
            TEST_ASSERT_EQUAL(ait_api_status, OK);
            if((ait_api_status != OK ) ||
                (ait_api_status = APIAITGetNumberofAuthorizedExtApp(DVB_BROADCAST_APPLICATION,
                                                                    &ext_app_count,
                                                                    xconnection)) != OK)
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "AIT_TestAll_Interfaces",
                                "APIAITGetNumberofAuthorizedExtApp Failed with Err[0x%x]",
                                ait_api_status));
                if(ait_api_status == AIT_DESC_NOT_PRESENT)
                {
                    /* Since this is not a Mandatory Desc , set the ret status to OK */
                    ait_api_status = OK;
                }
            }
            else
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "AIT_TestAll_Interfaces",
                                "APIAITGetNumberofAuthorizedExtApp ext_app_count = %d",
                                ext_app_count));
            }
            TEST_ASSERT_EQUAL(ait_api_status, OK);
            if((ait_api_status != OK ) ||
                (ait_api_status = APIAITGetAuthorizedExtAppList(DVB_BROADCAST_APPLICATION,
                                                                &ext_app_count,
                                                                ext_app_list,
                                                                xconnection)) != OK)
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "AIT_TestAll_Interfaces",
                                "APIAITGetAuthorizedExtAppList Failed with Err[0x%x]",
                                ait_api_status));
                if(ait_api_status == AIT_DESC_NOT_PRESENT)
                {
                    /* Since this is not a Mandatory Desc , set the ret status to OK */
                    ait_api_status = OK;
                }
            }
            else
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "AIT_TestAll_Interfaces",
                                "APIAITGetAuthorizedExtAppList ext_app_count = %d",
                                ext_app_count));
            }
            TEST_ASSERT_EQUAL(ait_api_status, OK);
            if((ait_api_status != OK ) ||
                (ait_api_status = APIAITGetTransportProtocolParams(DVB_BROADCAST_APPLICATION,
                                                                    &application_id,
                                                                    &transport_params,
                                                                    xconnection)) != OK)
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "AIT_TestAll_Interfaces",
                                "APIAITGetTransportProtocolParams Failed with Err[0x%x]",
                                ait_api_status));
            }
            else
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "AIT_TestAll_Interfaces",
                                "APIAITGetTransportProtocolParams"));
            }
            TEST_ASSERT_EQUAL(ait_api_status, OK);
            sel_byte_len = transport_params.url_ext_count[0];
            if((ait_api_status != OK ) ||
                (ait_api_status = APIAITGetTransportProtocolSelectorbyte(DVB_BROADCAST_APPLICATION,
                                                                        &application_id,
                                                                        &sel_byte_len,
                                                                        0,
                                                                        &app_transport_selectorbyte,
                                                                        xconnection)) != OK)
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "AIT_TestAll_Interfaces",
                                "APIAITGetTransportProtocolSelectorbyte Failed with Err[0x%x]",
                                ait_api_status));
            }
            else
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "AIT_TestAll_Interfaces",
                                "APIAITGetTransportProtocolSelectorbyte"));
            }
            TEST_ASSERT_EQUAL(ait_api_status, OK);
            if((ait_api_status != OK ) ||
                (ait_api_status = APIAITGetSimpleApplicationLocation(DVB_BROADCAST_APPLICATION,
                                                                    &application_id,
                                                                    &app_location,
                                                                    xconnection)) != OK)
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "AIT_TestAll_Interfaces",
                                "APIAITGetSimpleApplicationLocation Failed with Err[0x%x]",
                                ait_api_status));
                if(ait_api_status == AIT_DESC_NOT_PRESENT)
                {
                    /* Since this is not a Mandatory Desc , set the ret status to OK */
                    ait_api_status = OK;
                }
            }
            else
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "AIT_TestAll_Interfaces",
                                "APIAITGetSimpleApplicationLocation"));
            }
            TEST_ASSERT_EQUAL(ait_api_status, OK);
            if((ait_api_status != OK ) ||
                (ait_api_status = APIAITGetNumofSimpleAppBoundaryExt(DVB_BROADCAST_APPLICATION,
                                                                    &application_id,
                                                                    &boundary_ext_count,
                                                                    xconnection)) != OK)
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "AIT_TestAll_Interfaces",
                                "APIAITGetNumofSimpleAppBoundaryExt Failed with Err[0x%x]",
                                ait_api_status));
                if(ait_api_status == AIT_DESC_NOT_PRESENT)
                {
                    /* Since this is not a Mandatory Desc , set the ret status to OK */
                    ait_api_status = OK;
                }
            }
            else
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "AIT_TestAll_Interfaces",
                                "APIAITGetNumofSimpleAppBoundaryExt boundary_ext_count = %d",
                                boundary_ext_count));
            }
            TEST_ASSERT_EQUAL(ait_api_status, OK);
            if((ait_api_status != OK ) ||
                (ait_api_status = APIAITGetSimpleAppBoundaryExt(DVB_BROADCAST_APPLICATION,
                                                                &application_id,
                                                                &boundary_ext_count,
                                                                boundary_ext,
                                                                xconnection)) != OK)
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "AIT_TestAll_Interfaces",
                                "APIAITGetSimpleAppBoundaryExt Failed with Err[0x%x]",
                                ait_api_status));
                if(ait_api_status == AIT_DESC_NOT_PRESENT)
                {
                    /* Since this is not a Mandatory Desc , set the ret status to OK */
                    ait_api_status = OK;
                }
            }
            else
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "AIT_TestAll_Interfaces",
                                "APIAITGetSimpleAppBoundaryExt boundary_ext_count = %d",
                                boundary_ext_count));
            }
            TEST_ASSERT_EQUAL(ait_api_status, OK);
            if((ait_api_status != OK ) ||
                (ait_api_status = APIAITGetGraphicsConstraintsDesc(DVB_BROADCAST_APPLICATION,
                                                                    &application_id,
                                                                    &graphics_desc,
                                                                    xconnection)) != OK)
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "AIT_TestAll_Interfaces",
                                "APIAITGetGraphicsConstraintsDesc Failed with Err[0x%x]",
                                ait_api_status));
                if(ait_api_status == AIT_DESC_NOT_PRESENT)
                {
                    /* Since this is not a Mandatory Desc , set the ret status to OK */
                    ait_api_status = OK;
                }
            }
            else
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "AIT_TestAll_Interfaces",
                                "APIAITGetGraphicsConstraintsDesc graphics_flags[%d] gra_config_len[%d] gra_config = 0x%x 0x%x 0x%x 0x%x",
                                graphics_desc.graphics_flags,
                                graphics_desc.graphics_config_length,
                                graphics_desc.graphics_config[0],
                                graphics_desc.graphics_config[1],
                                graphics_desc.graphics_config[2],
                                graphics_desc.graphics_config[3]));
            }
            TEST_ASSERT_EQUAL(ait_api_status, OK);
            if((ait_api_status != OK ) ||
                (ait_api_status = APIAITGetApplicationStorageDesc(DVB_BROADCAST_APPLICATION,
                                                                    &application_id,
                                                                    &storage_desc,
                                                                    xconnection)) != OK)
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "AIT_TestAll_Interfaces",
                                "APIAITGetApplicationStorageDesc Failed with Err[0x%x]",
                                ait_api_status));
                if(ait_api_status == AIT_DESC_NOT_PRESENT)
                {
                    /* Since this is not a Mandatory Desc , set the ret status to OK */
                    ait_api_status = OK;
                }
            }
            else
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "AIT_TestAll_Interfaces",
                                "APIAITGetApplicationStorageDesc storage_flags[%d] storage_priority[%d] storage_property [%d]  storage_version [%d]",
                                storage_desc.storage_flags,
                                storage_desc.storage_priority,
                                storage_desc.storage_property,
                                storage_desc.storage_version));
            }
            TEST_ASSERT_EQUAL(ait_api_status, OK);
            if((ait_api_status != OK ) ||
                (ait_api_status = APIAITGetApplicationRecordingFlags(DVB_BROADCAST_APPLICATION,
                                                                    &application_id,
                                                                    &recording_flags,
                                                                    xconnection)) != OK)
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "AIT_TestAll_Interfaces",
                                "APIAITGetApplicationRecordingFlags Failed with Err[0x%x]",
                                ait_api_status));
                if(ait_api_status == AIT_DESC_NOT_PRESENT)
                {
                    /* Since this is not a Mandatory Desc , set the ret status to OK */
                    ait_api_status = OK;
                }
            }
            else
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "AIT_TestAll_Interfaces",
                                "APIAITGetApplicationRecordingFlags rec_flags[%d] component_tag_list_length[%d]  label_count [%d] private_length [%d] reserved_length [%d]",
                                recording_flags.app_rec_flags,
                                recording_flags.component_tag_list_length,
                                recording_flags.label_count,
                                recording_flags.private_length,
                                recording_flags.reserved_length));
            }
            TEST_ASSERT_EQUAL(ait_api_status, OK);
            rec_desc.rec_label = &rec_label;
            rec_desc.component_tag = component_tag;
            rec_desc.private_byte = private_byte;
            rec_desc.reserved = reserved;
            if((ait_api_status != OK ) ||
                (ait_api_status = APIAITGetApplicationRecordingDesc(DVB_BROADCAST_APPLICATION,
                                                                    &application_id,
                                                                    &recording_flags,
                                                                    &rec_desc,
                                                                    xconnection)) != OK)
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "AIT_TestAll_Interfaces",
                                "APIAITGetApplicationRecordingDesc Failed with Err[0x%x]",
                                ait_api_status));
                if(ait_api_status == AIT_DESC_NOT_PRESENT)
                {
                    /* Since this is not a Mandatory Desc , set the ret status to OK */
                    ait_api_status = OK;
                }
            }
            else
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "AIT_TestAll_Interfaces",
                                "APIAITGetApplicationRecordingDesc"));
            }
            TEST_ASSERT_EQUAL(ait_api_status, OK);
        }
    }
    return(ait_api_status);
}

/*****************************************************************************
 * Function Name :  AIT_TestAll_Interfaces_err
 *
 * Description   :  This function tests the error sections.
 *
 * Return        :  none
 *
 * Param         :  none
 *
 *****************************************************************************/
STATUS AIT_TestAll_Interfaces_err(void)
{
    STATUS     ait_api_status = NOT_OK;
    XCONNECTION xconnection;
    USHORT applncount = 0;
    USHORT app_index = 0;
    AIT_APPLICATION_IDENTIFIER application_id = {0};
    UBYTE control_code = 0;
    AIT_APPLICATION_DESCRIPTOR app_desc_values = {0};
    AIT_APP_SUPPORTED_PROFILE profile_list = {0};
    UBYTE usage_type = 0;
    USHORT no_of_app_types = 0;
    PMT_AIT_INFO ait_info_list[3];

    xconnection = XCGetLiveXconnectionValue();

    ait_api_status = APIAITGetNumberofApplicationTypes(&no_of_app_types,
                                                             xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);

    ait_api_status = APIAITGetApplicationTypeList(&no_of_app_types,
                                                        ait_info_list,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);
    ait_api_status = APIAITGetNumberofApplications(DVB_BROADCAST_APPLICATION,
                                                     &applncount,
                                                     xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);
    for(app_index = 0; app_index  < applncount ; app_index++)
    {
        ait_api_status = APIAITGetApplicationIdentifier(DVB_BROADCAST_APPLICATION,
                                             app_index,
                                             &application_id,
                                             xconnection);
        TEST_ASSERT_EQUAL(ait_api_status, OK);
        ait_api_status = APIAITGetControlCode(DVB_BROADCAST_APPLICATION,
                                     &application_id,
                                     &control_code,
                                     xconnection);
        if(app_index == 1)
        {
            TEST_ASSERT_EQUAL(ait_api_status, AIT_VALIDATION_FAILED);
        }
        else
        {
            TEST_ASSERT_EQUAL(ait_api_status, OK);
        }
        memset((void *)&app_desc_values, 0, sizeof(AIT_APPLICATION_DESCRIPTOR));
        ait_api_status = APIAITGetApplicationDesc(DVB_BROADCAST_APPLICATION,
                                         &application_id,
                                         &app_desc_values,
                                         xconnection);
        if(app_index == 1)
        {
            TEST_ASSERT_EQUAL(ait_api_status, AIT_VALIDATION_FAILED);
        }
        else
        {
            TEST_ASSERT_EQUAL(ait_api_status, OK);
        }
        ait_api_status = APIAITGetApplicationProfiles(DVB_BROADCAST_APPLICATION,
                                                 &application_id,
                                                 &app_desc_values.application_profile_count,
                                                 &profile_list,
                                                 xconnection);
        if(app_index == 1)
        {
         TEST_ASSERT_EQUAL(ait_api_status, AIT_VALIDATION_FAILED);
        }
        else
        {
         TEST_ASSERT_EQUAL(ait_api_status, OK);
        }
        ait_api_status = APIAITGetApplicationUsageType(DVB_BROADCAST_APPLICATION,
                                             &application_id,
                                             &usage_type,
                                             xconnection);
        if(app_index == 1)
        {
            TEST_ASSERT_EQUAL(ait_api_status, AIT_VALIDATION_FAILED);
        }
        else
        {
            TEST_ASSERT_EQUAL(ait_api_status, AIT_DESC_NOT_PRESENT);
        }

    }
    return(OK);
}
/*****************************************************************************
 * Function Name :  AIT_Test_Interfaces_Set1
 *
 * Description   :  This function tests the Set1 AIT API's .
 *                  All the Basic information API's will be tested.
 *
 * Return        :  none
 *
 * Param         :  none
 *
 *****************************************************************************/
STATUS AIT_Test_Interfaces_Set1(void)
{
    STATUS     ait_api_status = NOT_OK;
    XCONNECTION xconnection;
    USHORT  applncount = 0;
    AIT_APPLICATION_IDENTIFIER application_id = {0};
    AIT_APPLICATION_IDENTIFIER application_id_dummy = {0};
    UBYTE control_code = 0;
    USHORT no_of_app_types = 0;
    PMT_AIT_INFO ait_info_list[3];
    AIT_APP_BASIC_INFO basic_info = {0};

    xconnection = XCGetLiveXconnectionValue();

    /*
     * Tests for API APIAITGetNumberofApplicationTypes
     */

    /* INPUT PARAMETER TEST */
    ait_api_status = APIAITGetNumberofApplicationTypes(NULL,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    ait_api_status = APIAITGetNumberofApplicationTypes(&no_of_app_types,
                                                             xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);
    TEST_ASSERT_EQUAL(no_of_app_types, 3);

    /*
     * Tests for API APIAITGetNumberofApplicationTypes
     */

    /* INPUT PARAMETER TEST */
    ait_api_status = APIAITGetApplicationTypeList(NULL,
                                                    ait_info_list,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    ait_api_status = APIAITGetApplicationTypeList(&no_of_app_types,
                                                        NULL,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    /* Given incorrect value for no_of_app_types */
    no_of_app_types = 2;
    memset((void *)ait_info_list, 0, (3 * sizeof(PMT_AIT_INFO)));
    ait_api_status = APIAITGetApplicationTypeList(&no_of_app_types,
                                                        ait_info_list,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);
    TEST_ASSERT_EQUAL(no_of_app_types, 2);

    /* Happy Scenario */
    no_of_app_types = 3;
    memset((void *)ait_info_list, 0, (3 * sizeof(PMT_AIT_INFO)));
    ait_api_status = APIAITGetApplicationTypeList(&no_of_app_types,
                                                        ait_info_list,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);
    TEST_ASSERT_EQUAL(no_of_app_types, 3);
    /*
     * Tests for API APIAITGetNumberofApplications
     */

    ait_api_status = APIAITGetNumberofApplications(DVB_BROADCAST_APPLICATION,
                                                     NULL,
                                                     xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    /* Application Type present in PMT but, AIT sub_table acquisition failed */
    applncount = 0;
    ait_api_status = APIAITGetNumberofApplications(DVB_J_APPLICATION,
                                                     &applncount,
                                                     xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, DB_SUB_TABLE_UNAVAILABLE);
    TEST_ASSERT_EQUAL(applncount, 0);

    /* APP Type which is not even enabled */
    ait_api_status = APIAITGetNumberofApplications(DVB_HTML_APPLICATION,
                                                     &applncount,
                                                     xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, DB_SECTION_UNAVAILABLE);
    TEST_ASSERT_EQUAL(applncount, 0);

    /* Happy Scenario */
    applncount = 0;
    ait_api_status = APIAITGetNumberofApplications(DVB_BROADCAST_APPLICATION,
                                                     &applncount,
                                                     xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);
    TEST_ASSERT_NOT_EQUAL(applncount, 0);

    /*
     * Tests for API APIAITGetApplicationIdentifier
     */

    /* INPUT PARAMETER TEST */
    ait_api_status = APIAITGetApplicationIdentifier(DVB_BROADCAST_APPLICATION,
                                             0,
                                             NULL,
                                             xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    /* AIT SUB_TABLE not enabled */
    application_id.application_id = 0;
    application_id.organization_id = 0;
    ait_api_status = APIAITGetApplicationIdentifier(DVB_J_APPLICATION,
                                                     0,
                                                     &application_id,
                                                     xconnection);

    TEST_ASSERT_EQUAL(ait_api_status, DB_SUB_TABLE_UNAVAILABLE);
    TEST_ASSERT_EQUAL(application_id.application_id, 0);
    TEST_ASSERT_EQUAL(application_id.organization_id, 0);

    /* AIT SUB_TABLE not collected */
    ait_api_status = APIAITGetApplicationIdentifier(DVB_HTML_APPLICATION,
                                             1,
                                             &application_id,
                                             xconnection);

    TEST_ASSERT_EQUAL(ait_api_status, DB_SECTION_UNAVAILABLE);
    TEST_ASSERT_EQUAL(application_id.application_id, 0);
    TEST_ASSERT_EQUAL(application_id.organization_id, 0);

    /* app_index more than actual applncount */
    ait_api_status = APIAITGetApplicationIdentifier(DVB_BROADCAST_APPLICATION,
                                             3,
                                             &application_id,
                                             xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, AIT_APP_ID_NOT_FOUND);
    TEST_ASSERT_EQUAL(application_id.application_id, 0);
    TEST_ASSERT_EQUAL(application_id.organization_id, 0);

    /* Happy Scenario */
    ait_api_status = APIAITGetApplicationIdentifier(DVB_BROADCAST_APPLICATION,
                                             0,
                                             &application_id,
                                             xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);
    TEST_ASSERT_NOT_EQUAL(application_id.application_id, 0);
    TEST_ASSERT_NOT_EQUAL(application_id.organization_id, 0);

    /*
     * Tests for API APIAITGetControlCode
     */

    /* AIT SUB_TABLE not collected */
    ait_api_status = APIAITGetControlCode(DVB_J_APPLICATION,
                                     &application_id,
                                     &control_code,
                                     xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, DB_SUB_TABLE_UNAVAILABLE);

    ait_api_status = APIAITGetControlCode(DVB_HTML_APPLICATION,
                                     &application_id,
                                     &control_code,
                                     xconnection);

    TEST_ASSERT_EQUAL(ait_api_status, DB_SECTION_UNAVAILABLE);

    ait_api_status = APIAITGetControlCode(DVB_BROADCAST_APPLICATION,
                                     NULL,
                                     &control_code,
                                     xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    ait_api_status = APIAITGetControlCode(DVB_BROADCAST_APPLICATION,
                                     &application_id,
                                     NULL,
                                     xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);


    application_id_dummy.application_id = 0x01AA;
    application_id_dummy.organization_id = 0x00000013;
    ait_api_status = APIAITGetControlCode(DVB_BROADCAST_APPLICATION,
                                     &application_id_dummy,
                                     &control_code,
                                     xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, AIT_APP_ID_NOT_FOUND);

    application_id_dummy.application_id = 0x0100;
    application_id_dummy.organization_id = 0x00000012;
    ait_api_status = APIAITGetControlCode(DVB_BROADCAST_APPLICATION,
                                     &application_id_dummy,
                                     &control_code,
                                     xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, AIT_APP_ID_NOT_FOUND);

    ait_api_status = APIAITGetControlCode(DVB_BROADCAST_APPLICATION,
                                     &application_id,
                                     &control_code,
                                     xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);


    /*
     * Tests for API APIAITGetControlCode
     */

    /* INVALID INPUT PARAMETERS */
    ait_api_status = APIAITGetApplicationBasicInfo(DVB_BROADCAST_APPLICATION,
                                                    NULL,
                                                    &basic_info,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    ait_api_status = APIAITGetApplicationBasicInfo(DVB_BROADCAST_APPLICATION,
                                                    &application_id,
                                                    NULL,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    application_id_dummy.application_id = 0;
    application_id_dummy.organization_id = 0;
    ait_api_status = APIAITGetApplicationBasicInfo(DVB_BROADCAST_APPLICATION,
                                                    &application_id_dummy,
                                                    NULL,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    /* AIT SUB_TABLE not Enabled at all */
    ait_api_status = APIAITGetApplicationBasicInfo(DVB_J_APPLICATION,
                                                    &application_id,
                                                    &basic_info,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, DB_SUB_TABLE_UNAVAILABLE);

    /* AIT SUB_TABLE not collected */
    ait_api_status = APIAITGetApplicationBasicInfo(DVB_HTML_APPLICATION,
                                                    &application_id,
                                                    &basic_info,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, DB_SECTION_UNAVAILABLE);

    ait_api_status = APIAITGetApplicationBasicInfo(DVB_BROADCAST_APPLICATION,
                                                    &application_id,
                                                    &basic_info,
                                                    xconnection);

    TEST_ASSERT_EQUAL(ait_api_status, OK);
    return(ait_api_status);
}

/*****************************************************************************
 * Function Name :  AIT_Test_Interfaces_Set2
 *
 * Description   :  This function test the Set2 AIT API's.
 *                  Covers testing os HBBTV Mandatory Descriptors.
 *
 * Return        :  none
 *
 * Param         :  none
 *
 *****************************************************************************/
STATUS AIT_Test_Interfaces_Set2(void)
{
    STATUS     ait_api_status = NOT_OK;
    XCONNECTION xconnection;
    AIT_APPLICATION_IDENTIFIER application_id = {0};
    AIT_APPLICATION_IDENTIFIER application_id_dummy = {0};
    AIT_APPLICATION_IDENTIFIER application_id_invalid = {0};
    AIT_APPLICATION_DESCRIPTOR app_desc_values;
    UBYTE application_profile_count = 0;
    AIT_APP_SUPPORTED_PROFILE profile_list = {0};
    USHORT lang_count = 0;
    AIT_APP_NAME application_name[3] = {0};
    AIT_APP_TRANSPORT_PARAM transport_params = {0};
    UBYTE selector_byte_length = 0;
    AIT_APP_TRANSPORT_SELECTORBYTE app_transport_selectorbyte;

    xconnection = XCGetLiveXconnectionValue();

    ait_api_status = APIAITGetApplicationIdentifier(DVB_BROADCAST_APPLICATION,
                                             0,
                                             &application_id,
                                             xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);
    TEST_ASSERT_NOT_EQUAL(application_id.application_id, 0);
    TEST_ASSERT_NOT_EQUAL(application_id.organization_id, 0);

    ait_api_status = APIAITGetApplicationIdentifier(DVB_BROADCAST_APPLICATION,
                                             1,
                                             &application_id_dummy,
                                             xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);
    TEST_ASSERT_NOT_EQUAL(application_id_dummy.application_id, 0);
    TEST_ASSERT_NOT_EQUAL(application_id_dummy.organization_id, 0);

    /*
     * Tests for API APIAITGetApplicationDesc
     */

    /* TEST INPUT PARAMS */
    ait_api_status = APIAITGetApplicationDesc(DVB_BROADCAST_APPLICATION,
                                                NULL,
                                                &app_desc_values,
                                                xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    ait_api_status = APIAITGetApplicationDesc(DVB_BROADCAST_APPLICATION,
                                                &application_id,
                                                NULL,
                                                xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    /* AIT SUB_TABLE not Enabled at all */
    ait_api_status = APIAITGetApplicationDesc(DVB_J_APPLICATION,
                                                &application_id,
                                                &app_desc_values,
                                                xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, DB_SUB_TABLE_UNAVAILABLE);

    /* AIT SUB_TABLE not collected */
    ait_api_status = APIAITGetApplicationDesc(DVB_HTML_APPLICATION,
                                                &application_id,
                                                &app_desc_values,
                                                xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, DB_SECTION_UNAVAILABLE);

    /* Application id not present in the sub_table section */
    application_id_invalid.application_id = 0x01AA;
    application_id_invalid.organization_id = 0x00000013;
    ait_api_status = APIAITGetApplicationDesc(DVB_BROADCAST_APPLICATION,
                                                &application_id_invalid,
                                                &app_desc_values,
                                                xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, AIT_APP_ID_NOT_FOUND);

    application_id_invalid.application_id = 0x0100;
    application_id_invalid.organization_id = 0x00000012;
    ait_api_status = APIAITGetApplicationDesc(DVB_BROADCAST_APPLICATION,
                                                &application_id_invalid,
                                                &app_desc_values,
                                                xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, AIT_APP_ID_NOT_FOUND);

    /* Happy Scenario */
    ait_api_status = APIAITGetApplicationDesc(DVB_BROADCAST_APPLICATION,
                                                &application_id,
                                                &app_desc_values,
                                                xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);

    /*
     * Tests for API APIAITGetApplicationProfiles
     */

    /* INPUT PARAMETER TEST */
    ait_api_status = APIAITGetApplicationProfiles(DVB_BROADCAST_APPLICATION,
                                                    NULL,
                                                    &application_profile_count,
                                                    &profile_list,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    ait_api_status = APIAITGetApplicationProfiles(DVB_BROADCAST_APPLICATION,
                                                    &application_id,
                                                    NULL,
                                                    &profile_list,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    ait_api_status = APIAITGetApplicationProfiles(DVB_BROADCAST_APPLICATION,
                                                    &application_id,
                                                    &application_profile_count,
                                                    NULL,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    /* AIT SUB_TABLE not Enabled at all */
    ait_api_status = APIAITGetApplicationProfiles(DVB_J_APPLICATION,
                                                    &application_id,
                                                    &application_profile_count,
                                                    &profile_list,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, DB_SUB_TABLE_UNAVAILABLE);

    /* AIT SUB_TABLE not collected */
    ait_api_status = APIAITGetApplicationProfiles(DVB_HTML_APPLICATION,
                                                    &application_id,
                                                    &application_profile_count,
                                                    &profile_list,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, DB_SECTION_UNAVAILABLE);

    /* Application id not present in the sub_table section */
    application_id_invalid.application_id = 0x01AA;
    application_id_invalid.organization_id = 0x00000013;
    ait_api_status = APIAITGetApplicationProfiles(DVB_BROADCAST_APPLICATION,
                                                    &application_id_invalid,
                                                    &application_profile_count,
                                                    &profile_list,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, AIT_APP_ID_NOT_FOUND);

    application_id_invalid.application_id = 0x0100;
    application_id_invalid.organization_id = 0x00000012;
    ait_api_status = APIAITGetApplicationProfiles(DVB_BROADCAST_APPLICATION,
                                                    &application_id_invalid,
                                                    &application_profile_count,
                                                    &profile_list,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, AIT_APP_ID_NOT_FOUND);

    /* Happy Scenario */
    application_profile_count = app_desc_values.application_profile_count;
    ait_api_status = APIAITGetApplicationProfiles(DVB_BROADCAST_APPLICATION,
                                                    &application_id,
                                                    &application_profile_count,
                                                    &profile_list,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);

    /*
     * Tests for API APIAITGetNumberofAppNameLanguages
     */

    /* INPUT PARAMETER TEST */
    ait_api_status = APIAITGetNumberofAppNameLanguages(DVB_BROADCAST_APPLICATION,
                                                        NULL,
                                                        &lang_count,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    ait_api_status = APIAITGetNumberofAppNameLanguages(DVB_BROADCAST_APPLICATION,
                                                        &application_id,
                                                        NULL,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    /* AIT SUB_TABLE not Enabled at all */
    ait_api_status = APIAITGetNumberofAppNameLanguages(DVB_J_APPLICATION,
                                                        &application_id,
                                                        &lang_count,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, DB_SUB_TABLE_UNAVAILABLE);

    /* AIT SUB_TABLE not collected */
    ait_api_status = APIAITGetNumberofAppNameLanguages(DVB_HTML_APPLICATION,
                                                        &application_id,
                                                        &lang_count,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, DB_SECTION_UNAVAILABLE);

    /* Application id not present in the sub_table section */
    application_id_invalid.application_id = 0x01AA;
    application_id_invalid.organization_id = 0x00000013;
    ait_api_status = APIAITGetNumberofAppNameLanguages(DVB_BROADCAST_APPLICATION,
                                                        &application_id_invalid,
                                                        &lang_count,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, AIT_APP_ID_NOT_FOUND);

    application_id_invalid.application_id = 0x0100;
    application_id_invalid.organization_id = 0x00000012;
    ait_api_status = APIAITGetNumberofAppNameLanguages(DVB_BROADCAST_APPLICATION,
                                                        &application_id_invalid,
                                                        &lang_count,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, AIT_APP_ID_NOT_FOUND);

    /* Happy Scenario */
    ait_api_status = APIAITGetNumberofAppNameLanguages(DVB_BROADCAST_APPLICATION,
                                                        &application_id,
                                                        &lang_count,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);

    /*
     * Tests for API APIAITGetApplicationName
     */

    /* Test Input Params */
    ait_api_status = APIAITGetApplicationName(DVB_BROADCAST_APPLICATION,
                                                NULL,
                                                &lang_count,
                                                application_name,
                                                xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    ait_api_status = APIAITGetApplicationName(DVB_BROADCAST_APPLICATION,
                                                &application_id,
                                                NULL,
                                                application_name,
                                                xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    ait_api_status = APIAITGetApplicationName(DVB_BROADCAST_APPLICATION,
                                                &application_id,
                                                &lang_count,
                                                NULL,
                                                xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    /* AIT SUB_TABLE not Enabled at all */
    ait_api_status = APIAITGetApplicationName(DVB_J_APPLICATION,
                                                &application_id,
                                                &lang_count,
                                                application_name,
                                                xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, DB_SUB_TABLE_UNAVAILABLE);

    /* AIT SUB_TABLE not collected */
    ait_api_status = APIAITGetApplicationName(DVB_HTML_APPLICATION,
                                                &application_id,
                                                &lang_count,
                                                application_name,
                                                xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, DB_SECTION_UNAVAILABLE);

    /* Application id not present in the sub_table section */
    application_id_invalid.application_id = 0x01AA;
    application_id_invalid.organization_id = 0x00000013;
    ait_api_status = APIAITGetApplicationName(DVB_BROADCAST_APPLICATION,
                                                &application_id_invalid,
                                                &lang_count,
                                                application_name,
                                                xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, AIT_APP_ID_NOT_FOUND);

    application_id_invalid.application_id = 0x0100;
    application_id_invalid.organization_id = 0x00000012;
    ait_api_status = APIAITGetApplicationName(DVB_BROADCAST_APPLICATION,
                                                &application_id_invalid,
                                                &lang_count,
                                                application_name,
                                                xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, AIT_APP_ID_NOT_FOUND);

    /* get only one language */
    lang_count = 1;
    ait_api_status = APIAITGetApplicationName(DVB_BROADCAST_APPLICATION,
                                                &application_id,
                                                &lang_count,
                                                application_name,
                                                xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);

    /* Try to get  3 languages, actually 2 lang's are present */
    lang_count = 3;
    ait_api_status = APIAITGetApplicationName(DVB_BROADCAST_APPLICATION,
                                                &application_id,
                                                &lang_count,
                                                application_name,
                                                xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);
    TEST_ASSERT_EQUAL(lang_count, 2);

    /* Happy Scenario */
    lang_count = 2;
    ait_api_status = APIAITGetApplicationName(DVB_BROADCAST_APPLICATION,
                                                &application_id,
                                                &lang_count,
                                                application_name,
                                                xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);

    /*
     * Tests for API APIAITGetApplicationDesc
     */

    /* Test Input Params */
    ait_api_status = APIAITGetTransportProtocolParams(DVB_BROADCAST_APPLICATION,
                                                        NULL,
                                                        &transport_params,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    ait_api_status = APIAITGetTransportProtocolParams(DVB_BROADCAST_APPLICATION,
                                                        &application_id,
                                                        NULL,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    /* AIT SUB_TABLE not Enabled at all */
    ait_api_status = APIAITGetTransportProtocolParams(DVB_J_APPLICATION,
                                                        &application_id,
                                                        &transport_params,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, DB_SUB_TABLE_UNAVAILABLE);

    /* AIT SUB_TABLE not collected */
    ait_api_status = APIAITGetTransportProtocolParams(DVB_HTML_APPLICATION,
                                                        &application_id,
                                                        &transport_params,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, DB_SECTION_UNAVAILABLE);

    /* Application id not present in the sub_table section */
    application_id_invalid.application_id = 0x01AA;
    application_id_invalid.organization_id = 0x00000013;
    ait_api_status = APIAITGetTransportProtocolParams(DVB_BROADCAST_APPLICATION,
                                                        &application_id_invalid,
                                                        &transport_params,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, AIT_APP_ID_NOT_FOUND);

    application_id_invalid.application_id = 0x0100;
    application_id_invalid.organization_id = 0x00000012;
    ait_api_status = APIAITGetTransportProtocolParams(DVB_BROADCAST_APPLICATION,
                                                        &application_id_invalid,
                                                        &transport_params,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, AIT_APP_ID_NOT_FOUND);

    /* Happy Scenario */
    ait_api_status = APIAITGetTransportProtocolParams(DVB_BROADCAST_APPLICATION,
                                                        &application_id,
                                                        &transport_params,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);

    /*
     * Tests for API APIAITGetTransportProtocolSelectorbyte
     */

    /* Test Input Params */
    ait_api_status = APIAITGetTransportProtocolSelectorbyte(DVB_BROADCAST_APPLICATION,
                                                            NULL,
                                                            &selector_byte_length,
                                                            0,
                                                            &app_transport_selectorbyte,
                                                            xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    ait_api_status = APIAITGetTransportProtocolSelectorbyte(DVB_BROADCAST_APPLICATION,
                                                            &application_id,
                                                            NULL,
                                                            0,
                                                            &app_transport_selectorbyte,
                                                            xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    ait_api_status = APIAITGetTransportProtocolSelectorbyte(DVB_BROADCAST_APPLICATION,
                                                            &application_id,
                                                            &selector_byte_length,
                                                            5,
                                                            &app_transport_selectorbyte,
                                                            xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    ait_api_status = APIAITGetTransportProtocolSelectorbyte(DVB_BROADCAST_APPLICATION,
                                                            &application_id,
                                                            &selector_byte_length,
                                                            0,
                                                            NULL,
                                                            xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    /* AIT SUB_TABLE not Enabled at all */
    ait_api_status = APIAITGetTransportProtocolSelectorbyte(DVB_J_APPLICATION,
                                                            &application_id,
                                                            &selector_byte_length,
                                                            0,
                                                            &app_transport_selectorbyte,
                                                            xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, DB_SUB_TABLE_UNAVAILABLE);

    /* AIT SUB_TABLE not collected */
    ait_api_status = APIAITGetTransportProtocolSelectorbyte(DVB_HTML_APPLICATION,
                                                            &application_id,
                                                            &selector_byte_length,
                                                            0,
                                                            &app_transport_selectorbyte,
                                                            xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, DB_SECTION_UNAVAILABLE);

    /* Application id not present in the sub_table section */
    application_id_invalid.application_id = 0x01AA;
    application_id_invalid.organization_id = 0x00000013;
    ait_api_status = APIAITGetTransportProtocolSelectorbyte(DVB_BROADCAST_APPLICATION,
                                                            &application_id_invalid,
                                                            &selector_byte_length,
                                                            0,
                                                            &app_transport_selectorbyte,
                                                            xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, AIT_APP_ID_NOT_FOUND);

    application_id_invalid.application_id = 0x0100;
    application_id_invalid.organization_id = 0x00000012;
    ait_api_status = APIAITGetTransportProtocolSelectorbyte(DVB_BROADCAST_APPLICATION,
                                                            &application_id_invalid,
                                                            &selector_byte_length,
                                                            0,
                                                            &app_transport_selectorbyte,
                                                            xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, AIT_APP_ID_NOT_FOUND);

    /* Happy Scenario */
    ait_api_status = APIAITGetTransportProtocolSelectorbyte(DVB_BROADCAST_APPLICATION,
                                                            &application_id,
                                                            &selector_byte_length,
                                                            0,
                                                            &app_transport_selectorbyte,
                                                            xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);
    return(ait_api_status);
}

/*****************************************************************************
 * Function Name :  AIT_Test_Interfaces_Set3
 *
 * Description   :  This function tests the Set3 AIT API's.
 *                  Verifies all the non HBBTV descriptors.
 *
 * Return        :  none
 *
 * Param         :  none
 *
 *****************************************************************************/
STATUS AIT_Test_Interfaces_Set3(void)
{
    STATUS     ait_api_status = NOT_OK;
    XCONNECTION xconnection;
    AIT_APPLICATION_IDENTIFIER application_id = {0};
    AIT_APPLICATION_IDENTIFIER application_id_dummy = {0};
    AIT_APPLICATION_IDENTIFIER application_id_invalid = {0};
    UBYTE  usage_type = 0;
    AIT_APP_ICON_DESC icon_desc;
    USHORT ext_app_count = 0 ;
    USHORT ext_app_count_dummy = 0 ;
    AIT_AUTH_EXT_APPLICATION ext_app_list[6];
    AIT_AUTH_EXT_APPLICATION ext_app_list_dummy[2];
    AIT_SIMPLE_APP_LOCATION app_location;
    UBYTE boundary_ext_count = 0;
    UBYTE boundary_ext_count_dummy = 0;
    AIT_SIMPLE_APP_BOUNDARY_EXT boundary_ext[3];
    AIT_SIMPLE_APP_BOUNDARY_EXT boundary_ext_dummy[1];
    AIT_GRAPHICS_CONSTRAINTS_DESC graphics_desc;
    AIT_APP_STORAGE_DESC storage_desc;
    AIT_APP_RECORDING_FLAG recording_flags;
    AIT_APP_REC_DESC rec_desc;
    AIT_APP_REC_LABEL   rec_label;
    UBYTE  test_component_tag[255];
    UBYTE  test_private_byte[255];
    UBYTE  test_reserved[255];

    xconnection = XCGetLiveXconnectionValue();

    ait_api_status = APIAITGetApplicationIdentifier(DVB_BROADCAST_APPLICATION,
                                             0,
                                             &application_id,
                                             xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);
    TEST_ASSERT_NOT_EQUAL(application_id.application_id, 0);
    TEST_ASSERT_NOT_EQUAL(application_id.organization_id, 0);

    ait_api_status = APIAITGetApplicationIdentifier(DVB_BROADCAST_APPLICATION,
                                             1,
                                             &application_id_dummy,
                                             xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);
    TEST_ASSERT_NOT_EQUAL(application_id_dummy.application_id, 0);
    TEST_ASSERT_NOT_EQUAL(application_id_dummy.organization_id, 0);

    /*
     * Tests for API APIAITGetApplicationUsageType
     */

    /* Test Input Params */
    ait_api_status = APIAITGetApplicationUsageType(DVB_BROADCAST_APPLICATION,
                                                    NULL,
                                                    &usage_type,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    ait_api_status = APIAITGetApplicationUsageType(DVB_BROADCAST_APPLICATION,
                                                    &application_id,
                                                    NULL,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    /* AIT SUB_TABLE not Enabled at all */
    ait_api_status = APIAITGetApplicationUsageType(DVB_J_APPLICATION,
                                                    &application_id,
                                                    &usage_type,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, DB_SUB_TABLE_UNAVAILABLE);

    /* AIT SUB_TABLE not collected */
    ait_api_status = APIAITGetApplicationUsageType(DVB_HTML_APPLICATION,
                                                    &application_id,
                                                    &usage_type,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, DB_SECTION_UNAVAILABLE);

    /* Application id not present in the sub_table section */
    application_id_invalid.application_id = 0x01AA;
    application_id_invalid.organization_id = 0x00000013;
    ait_api_status = APIAITGetApplicationUsageType(DVB_BROADCAST_APPLICATION,
                                                    &application_id_invalid,
                                                    &usage_type,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, AIT_APP_ID_NOT_FOUND);

    application_id_invalid.application_id = 0x0100;
    application_id_invalid.organization_id = 0x00000012;
    ait_api_status = APIAITGetApplicationUsageType(DVB_BROADCAST_APPLICATION,
                                                    &application_id_invalid,
                                                    &usage_type,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, AIT_APP_ID_NOT_FOUND);

    /* Descriptor Not Present */
    ait_api_status = APIAITGetApplicationUsageType(DVB_BROADCAST_APPLICATION,
                                                    &application_id_dummy,
                                                    &usage_type,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, AIT_DESC_NOT_PRESENT);

    /* Happy Scenario */
    ait_api_status = APIAITGetApplicationUsageType(DVB_BROADCAST_APPLICATION,
                                                    &application_id,
                                                    &usage_type,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);

    /*
     * Tests for API APIAITGetApplicationIconDesc
     */

    /* Test Input Params */
    ait_api_status = APIAITGetApplicationIconDesc(DVB_BROADCAST_APPLICATION,
                                                    NULL,
                                                    &icon_desc,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    ait_api_status = APIAITGetApplicationIconDesc(DVB_BROADCAST_APPLICATION,
                                                    &application_id,
                                                    NULL,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    /* AIT SUB_TABLE not Enabled at all */
    ait_api_status = APIAITGetApplicationIconDesc(DVB_J_APPLICATION,
                                                    &application_id,
                                                    &icon_desc,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, DB_SUB_TABLE_UNAVAILABLE);

    /* AIT SUB_TABLE not collected */
    ait_api_status = APIAITGetApplicationIconDesc(DVB_HTML_APPLICATION,
                                                    &application_id,
                                                    &icon_desc,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, DB_SECTION_UNAVAILABLE);

    /* Application id not present in the sub_table section */
    application_id_invalid.application_id = 0x01AA;
    application_id_invalid.organization_id = 0x00000013;
    ait_api_status = APIAITGetApplicationIconDesc(DVB_BROADCAST_APPLICATION,
                                                    &application_id_invalid,
                                                    &icon_desc,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, AIT_APP_ID_NOT_FOUND);

    application_id_invalid.application_id = 0x0100;
    application_id_invalid.organization_id = 0x00000012;
    ait_api_status = APIAITGetApplicationIconDesc(DVB_BROADCAST_APPLICATION,
                                                    &application_id_invalid,
                                                    &icon_desc,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, AIT_APP_ID_NOT_FOUND);

    /* Descriptor Not Present  */
    ait_api_status = APIAITGetApplicationIconDesc(DVB_BROADCAST_APPLICATION,
                                                    &application_id_dummy,
                                                    &icon_desc,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, AIT_DESC_NOT_PRESENT);

    /* Happy Scenario */
    ait_api_status = APIAITGetApplicationIconDesc(DVB_BROADCAST_APPLICATION,
                                                    &application_id,
                                                    &icon_desc,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);

    /*
     * Tests for API APIAITGetApplicationDesc
     */
    /* Test Input Params */
    ait_api_status = APIAITGetNumberofAuthorizedExtApp(DVB_BROADCAST_APPLICATION,
                                                        NULL,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    /* AIT SUB_TABLE not Enabled at all */
    ait_api_status = APIAITGetNumberofAuthorizedExtApp(DVB_J_APPLICATION,
                                                        &ext_app_count,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, DB_SUB_TABLE_UNAVAILABLE);

    /* AIT SUB_TABLE not collected */
    ait_api_status = APIAITGetNumberofAuthorizedExtApp(DVB_HTML_APPLICATION,
                                                        &ext_app_count,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, DB_SECTION_UNAVAILABLE);

    /* Descriptor Not Present  */
    ait_api_status = APIAITGetNumberofAuthorizedExtApp(DVB_BROADCAST_APPLICATION,
                                                        &ext_app_count,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);

    /* Happy Scenario */
    ait_api_status = APIAITGetNumberofAuthorizedExtApp(DVB_BROADCAST_APPLICATION,
                                                        &ext_app_count,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);

    /*
     * Tests for API APIAITGetAuthorizedExtAppList
     */

    /* Test Input Params */
    ait_api_status = APIAITGetAuthorizedExtAppList(DVB_BROADCAST_APPLICATION,
                                                    NULL,
                                                    ext_app_list,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    ait_api_status = APIAITGetAuthorizedExtAppList(DVB_BROADCAST_APPLICATION,
                                                    &ext_app_count,
                                                    NULL,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    /* AIT SUB_TABLE not Enabled at all */
    ait_api_status = APIAITGetAuthorizedExtAppList(DVB_J_APPLICATION,
                                                    &ext_app_count,
                                                    ext_app_list,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, DB_SUB_TABLE_UNAVAILABLE);

    /* AIT SUB_TABLE not collected */
    ait_api_status = APIAITGetAuthorizedExtAppList(DVB_HTML_APPLICATION,
                                                    &ext_app_count,
                                                    ext_app_list,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, DB_SECTION_UNAVAILABLE);

    /* Descriptor Not Present  --- need to be implemented */
    ait_api_status = APIAITGetAuthorizedExtAppList(DVB_BROADCAST_APPLICATION,
                                                    &ext_app_count,
                                                    ext_app_list,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);

    /* Get only two Ext Applications */
    ext_app_count_dummy = 2;
    ait_api_status = APIAITGetAuthorizedExtAppList(DVB_BROADCAST_APPLICATION,
                                                    &ext_app_count_dummy,
                                                    ext_app_list_dummy,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);

    /* Give ext_app_count as 6, actual count is 5 */
    ext_app_count = 6;
    ait_api_status = APIAITGetAuthorizedExtAppList(DVB_BROADCAST_APPLICATION,
                                                    &ext_app_count,
                                                    ext_app_list,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);

    /* Happy Scenario */
    ait_api_status = APIAITGetAuthorizedExtAppList(DVB_BROADCAST_APPLICATION,
                                                    &ext_app_count,
                                                    ext_app_list,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);

    /*
     * Tests for API APIAITGetSimpleApplicationLocation
     */
    /* Test Input Params */
    ait_api_status = APIAITGetSimpleApplicationLocation(DVB_BROADCAST_APPLICATION,
                                                        NULL,
                                                        &app_location,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    ait_api_status = APIAITGetSimpleApplicationLocation(DVB_BROADCAST_APPLICATION,
                                                        &application_id,
                                                        NULL,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    /* AIT SUB_TABLE not Enabled at all */
    ait_api_status = APIAITGetSimpleApplicationLocation(DVB_J_APPLICATION,
                                                        &application_id,
                                                        &app_location,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, DB_SUB_TABLE_UNAVAILABLE);

    /* AIT SUB_TABLE not collected */
    ait_api_status = APIAITGetSimpleApplicationLocation(DVB_HTML_APPLICATION,
                                                        &application_id,
                                                        &app_location,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, DB_SECTION_UNAVAILABLE);

    /* Application id not present in the sub_table section */
    application_id_invalid.application_id = 0x01AA;
    application_id_invalid.organization_id = 0x00000013;
    ait_api_status = APIAITGetSimpleApplicationLocation(DVB_BROADCAST_APPLICATION,
                                                        &application_id_invalid,
                                                        &app_location,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, AIT_APP_ID_NOT_FOUND);

    application_id_invalid.application_id = 0x0100;
    application_id_invalid.organization_id = 0x00000012;
    ait_api_status = APIAITGetSimpleApplicationLocation(DVB_BROADCAST_APPLICATION,
                                                        &application_id_invalid,
                                                        &app_location,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, AIT_APP_ID_NOT_FOUND);

    /* Descriptor Not Present  */
    ait_api_status = APIAITGetSimpleApplicationLocation(DVB_BROADCAST_APPLICATION,
                                                        &application_id_dummy,
                                                        &app_location,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, AIT_DESC_NOT_PRESENT);

    /* Happy Scenario */
    ait_api_status = APIAITGetSimpleApplicationLocation(DVB_BROADCAST_APPLICATION,
                                                        &application_id,
                                                        &app_location,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);

    /*
     * Tests for API APIAITGetNumofSimpleAppBoundaryExt
     */

    /* Test Input Params */
    ait_api_status = APIAITGetNumofSimpleAppBoundaryExt(DVB_BROADCAST_APPLICATION,
                                                        NULL,
                                                        &boundary_ext_count,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    ait_api_status = APIAITGetNumofSimpleAppBoundaryExt(DVB_BROADCAST_APPLICATION,
                                                        &application_id,
                                                        NULL,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    /* AIT SUB_TABLE not Enabled at all */
    ait_api_status = APIAITGetNumofSimpleAppBoundaryExt(DVB_J_APPLICATION,
                                                        &application_id,
                                                        &boundary_ext_count,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, DB_SUB_TABLE_UNAVAILABLE);

    /* AIT SUB_TABLE not collected */
    ait_api_status = APIAITGetNumofSimpleAppBoundaryExt(DVB_HTML_APPLICATION,
                                                        &application_id,
                                                        &boundary_ext_count,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, DB_SECTION_UNAVAILABLE);

    /* Application id not present in the sub_table section */
    application_id_invalid.application_id = 0x01AA;
    application_id_invalid.organization_id = 0x00000013;
    ait_api_status = APIAITGetNumofSimpleAppBoundaryExt(DVB_BROADCAST_APPLICATION,
                                                        &application_id_invalid,
                                                        &boundary_ext_count,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, AIT_APP_ID_NOT_FOUND);

    application_id_invalid.application_id = 0x0100;
    application_id_invalid.organization_id = 0x00000012;
    ait_api_status = APIAITGetNumofSimpleAppBoundaryExt(DVB_BROADCAST_APPLICATION,
                                                        &application_id_invalid,
                                                        &boundary_ext_count,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, AIT_APP_ID_NOT_FOUND);

    /* Descriptor Not Present  */
    ait_api_status = APIAITGetNumofSimpleAppBoundaryExt(DVB_BROADCAST_APPLICATION,
                                                        &application_id_dummy,
                                                        &boundary_ext_count,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, AIT_DESC_NOT_PRESENT);

    /* Happy Scenario */
    ait_api_status = APIAITGetNumofSimpleAppBoundaryExt(DVB_BROADCAST_APPLICATION,
                                                        &application_id,
                                                        &boundary_ext_count,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);

    /*
     * Tests for API APIAITGetSimpleAppBoundaryExt
     */

    /* Test Input Params */
    ait_api_status = APIAITGetSimpleAppBoundaryExt(DVB_BROADCAST_APPLICATION,
                                                    NULL,
                                                    &boundary_ext_count,
                                                    boundary_ext,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    ait_api_status = APIAITGetSimpleAppBoundaryExt(DVB_BROADCAST_APPLICATION,
                                                    &application_id,
                                                    NULL,
                                                    boundary_ext,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    ait_api_status = APIAITGetSimpleAppBoundaryExt(DVB_BROADCAST_APPLICATION,
                                                    &application_id,
                                                    &boundary_ext_count,
                                                    NULL,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    /* AIT SUB_TABLE not Enabled at all */
    ait_api_status = APIAITGetSimpleAppBoundaryExt(DVB_J_APPLICATION,
                                                    &application_id,
                                                    &boundary_ext_count,
                                                    boundary_ext,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, DB_SUB_TABLE_UNAVAILABLE);

    /* AIT SUB_TABLE not collected */
    ait_api_status = APIAITGetSimpleAppBoundaryExt(DVB_HTML_APPLICATION,
                                                    &application_id,
                                                    &boundary_ext_count,
                                                    boundary_ext,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, DB_SECTION_UNAVAILABLE);

    /* Application id not present in the sub_table section */
    application_id_invalid.application_id = 0x01AA;
    application_id_invalid.organization_id = 0x00000013;
    ait_api_status = APIAITGetSimpleAppBoundaryExt(DVB_BROADCAST_APPLICATION,
                                                    &application_id_invalid,
                                                    &boundary_ext_count,
                                                    boundary_ext,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, AIT_APP_ID_NOT_FOUND);

    application_id_invalid.application_id = 0x0100;
    application_id_invalid.organization_id = 0x00000012;
    ait_api_status = APIAITGetSimpleAppBoundaryExt(DVB_BROADCAST_APPLICATION,
                                                    &application_id_invalid,
                                                    &boundary_ext_count,
                                                    boundary_ext,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, AIT_APP_ID_NOT_FOUND);

    /* Descriptor Not Present  */
    ait_api_status = APIAITGetSimpleAppBoundaryExt(DVB_BROADCAST_APPLICATION,
                                                    &application_id_dummy,
                                                    &boundary_ext_count,
                                                    boundary_ext,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, AIT_DESC_NOT_PRESENT);

    /* Giving boundary ext count as 1, actual value is 2 */
    boundary_ext_count_dummy = 1;
    ait_api_status = APIAITGetSimpleAppBoundaryExt(DVB_BROADCAST_APPLICATION,
                                                    &application_id,
                                                    &boundary_ext_count_dummy,
                                                    boundary_ext_dummy,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);

    /* Giving boundary ext count as 3, actual value is 2 */
    boundary_ext_count_dummy = 3;
    ait_api_status = APIAITGetSimpleAppBoundaryExt(DVB_BROADCAST_APPLICATION,
                                                    &application_id,
                                                    &boundary_ext_count_dummy,
                                                    boundary_ext,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);

    /* Happy Scenario */
    ait_api_status = APIAITGetSimpleAppBoundaryExt(DVB_BROADCAST_APPLICATION,
                                                    &application_id,
                                                    &boundary_ext_count,
                                                    boundary_ext,
                                                    xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);

    /*
     * Tests for API APIAITGetGraphicsConstraintsDesc
     */
    /* Test Input Params */
    ait_api_status = APIAITGetGraphicsConstraintsDesc(DVB_BROADCAST_APPLICATION,
                                                        NULL,
                                                        &graphics_desc,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    ait_api_status = APIAITGetGraphicsConstraintsDesc(DVB_BROADCAST_APPLICATION,
                                                        &application_id,
                                                        NULL,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    /* AIT SUB_TABLE not Enabled at all */
    ait_api_status = APIAITGetGraphicsConstraintsDesc(DVB_J_APPLICATION,
                                                        &application_id,
                                                        &graphics_desc,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, DB_SUB_TABLE_UNAVAILABLE);

    /* AIT SUB_TABLE not collected */
    ait_api_status = APIAITGetGraphicsConstraintsDesc(DVB_HTML_APPLICATION,
                                                        &application_id,
                                                        &graphics_desc,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, DB_SECTION_UNAVAILABLE);

    /* Application id not present in the sub_table section */
    application_id_invalid.application_id = 0x01AA;
    application_id_invalid.organization_id = 0x00000013;
    ait_api_status = APIAITGetGraphicsConstraintsDesc(DVB_BROADCAST_APPLICATION,
                                                        &application_id_invalid,
                                                        &graphics_desc,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, AIT_APP_ID_NOT_FOUND);

    application_id_invalid.application_id = 0x0100;
    application_id_invalid.organization_id = 0x00000012;
    ait_api_status = APIAITGetGraphicsConstraintsDesc(DVB_BROADCAST_APPLICATION,
                                                        &application_id_invalid,
                                                        &graphics_desc,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, AIT_APP_ID_NOT_FOUND);

    /* Descriptor Not Present  */
    ait_api_status = APIAITGetGraphicsConstraintsDesc(DVB_BROADCAST_APPLICATION,
                                                        &application_id_dummy,
                                                        &graphics_desc,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, AIT_DESC_NOT_PRESENT);

    /* Happy Scenario */
    ait_api_status = APIAITGetGraphicsConstraintsDesc(DVB_BROADCAST_APPLICATION,
                                                        &application_id,
                                                        &graphics_desc,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);

    /*
     * Tests for API APIAITGetApplicationDesc
     */
    /* Test Input Params */
    ait_api_status = APIAITGetApplicationStorageDesc(DVB_BROADCAST_APPLICATION,
                                                        NULL,
                                                        &storage_desc,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    ait_api_status = APIAITGetApplicationStorageDesc(DVB_BROADCAST_APPLICATION,
                                                        &application_id,
                                                        NULL,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    /* AIT SUB_TABLE not Enabled at all */
    ait_api_status = APIAITGetApplicationStorageDesc(DVB_J_APPLICATION,
                                                        &application_id,
                                                        &storage_desc,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, DB_SUB_TABLE_UNAVAILABLE);

    /* AIT SUB_TABLE not collected */
    ait_api_status = APIAITGetApplicationStorageDesc(DVB_HTML_APPLICATION,
                                                        &application_id,
                                                        &storage_desc,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, DB_SECTION_UNAVAILABLE);

    /* Application id not present in the sub_table section */
    application_id_invalid.application_id = 0x01AA;
    application_id_invalid.organization_id = 0x00000013;
    ait_api_status = APIAITGetApplicationStorageDesc(DVB_BROADCAST_APPLICATION,
                                                        &application_id_invalid,
                                                        &storage_desc,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, AIT_APP_ID_NOT_FOUND);

    application_id_invalid.application_id = 0x0100;
    application_id_invalid.organization_id = 0x00000012;
    ait_api_status = APIAITGetApplicationStorageDesc(DVB_BROADCAST_APPLICATION,
                                                        &application_id_invalid,
                                                        &storage_desc,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, AIT_APP_ID_NOT_FOUND);

    /* Descriptor Not Present  */
    ait_api_status = APIAITGetApplicationStorageDesc(DVB_BROADCAST_APPLICATION,
                                                        &application_id_dummy,
                                                        &storage_desc,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, AIT_DESC_NOT_PRESENT);

    /* Happy Scenario */
    ait_api_status = APIAITGetApplicationStorageDesc(DVB_BROADCAST_APPLICATION,
                                                        &application_id,
                                                        &storage_desc,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);

    /*
     * Tests for API APIAITGetApplicationRecordingFlags
     */

    /* Test Input Params */
    ait_api_status = APIAITGetApplicationRecordingFlags(DVB_BROADCAST_APPLICATION,
                                                            NULL,
                                                            &recording_flags,
                                                            xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    ait_api_status = APIAITGetApplicationRecordingFlags(DVB_BROADCAST_APPLICATION,
                                                            &application_id,
                                                            NULL,
                                                            xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    /* AIT SUB_TABLE not Enabled at all */
    ait_api_status = APIAITGetApplicationRecordingFlags(DVB_J_APPLICATION,
                                                            &application_id,
                                                            &recording_flags,
                                                            xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, DB_SUB_TABLE_UNAVAILABLE);

    /* AIT SUB_TABLE not collected */
    ait_api_status = APIAITGetApplicationRecordingFlags(DVB_HTML_APPLICATION,
                                                            &application_id,
                                                            &recording_flags,
                                                            xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, DB_SECTION_UNAVAILABLE);

    /* Application id not present in the sub_table section */
    application_id_invalid.application_id = 0x01AA;
    application_id_invalid.organization_id = 0x00000013;
    ait_api_status = APIAITGetApplicationRecordingFlags(DVB_BROADCAST_APPLICATION,
                                                            &application_id_invalid,
                                                            &recording_flags,
                                                            xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, AIT_APP_ID_NOT_FOUND);

    application_id_invalid.application_id = 0x0100;
    application_id_invalid.organization_id = 0x00000012;
    ait_api_status = APIAITGetApplicationRecordingFlags(DVB_BROADCAST_APPLICATION,
                                                            &application_id_invalid,
                                                            &recording_flags,
                                                            xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, AIT_APP_ID_NOT_FOUND);

    /* Descriptor Not Present  */
    ait_api_status = APIAITGetApplicationRecordingFlags(DVB_BROADCAST_APPLICATION,
                                                            &application_id_dummy,
                                                            &recording_flags,
                                                            xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, AIT_DESC_NOT_PRESENT);

    /* Happy Scenario */
    ait_api_status = APIAITGetApplicationRecordingFlags(DVB_BROADCAST_APPLICATION,
                                                            &application_id,
                                                            &recording_flags,
                                                            xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);

    /* Happy Scenario */
    rec_desc.rec_label = &rec_label;
    rec_desc.component_tag = test_component_tag;
    rec_desc.private_byte = test_private_byte;
    rec_desc.reserved = test_reserved;
    ait_api_status = APIAITGetApplicationRecordingDesc(DVB_BROADCAST_APPLICATION,
                                                        &application_id,
                                                        &recording_flags,
                                                        &rec_desc,
                                                        xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);
    return(ait_api_status);
}

