/*****************************************************************************
*  Copyright(c) 2018  : Cisco Video Technologies Pvt :Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Technologies Pvt Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  RFRemoteApp
*  Task/Module Name    :  Quickset
*  File Name           :  quickset.c
*  Author              :  Uvaraja Pandian
*
*  Description         :  Interface between the quickset library function and rf remote app.
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/
    /* Standard Includes */
#include "stdio.h"
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <string.h>
#include <errno.h>

/* General includes */
#include "safe_lib.h"

/*External Include*/
#include "uei_types.h"
#include "qsp_control.h"
#include "qsp_core.h"

/* Intramodule includes */
#include "rf4ceapp_common.h"
#include "qs_type.h"
#include "qs.h"
#include "qs_int.h"
#include "qs_debug.h"
#include "quickset.h"

static QUICKSET_OSM_KEY_STRING osm_key_names[] = {{kKey_POWER,"Power"},
                                                  {kKey_STANDBY,"Standby"},
                                                  {kKey_MUTE,"Mute"},
                                                  {kKey_VOLUME_UP,"Volume Up"},
                                                  {kKey_VOLUME_DOWN,"Volume Down"},
                                                  {kKey_MENU_SELECT,"OK"},
                                                  {kKey_HOME,"Home"},
                                                  {kKey_DISPLAY,"Display"}};

/*Private Methods declaration*/
static QSP_session_mode_t ConvertRfAppToQuicksetMode(_in_ QS_DB_MODE mode);
static QS_INTERNAL_STATUS PrepareOtherBrands(_in_ QS_SESSION *qs_session,
                                                _in_ QS_BRAND_LIST_TYPE brand_list_type,
                                                _in_ QS_STRING filter_str,
                                                _out_ QS_BRAND_INFO **brand_info,
                                                _out_ QS_UINT32 *total_brand_count);
static QS_INTERNAL_STATUS PreparePopularBrands(_in_ QS_SESSION *qs_session,
                                                _in_ QS_BRAND_LIST_TYPE brand_list_type,
                                                _in_ QS_STRING filter_str,
                                                _out_ QS_BRAND_INFO **brand_info,
                                                _out_ QS_UINT32 *total_brand_count);
static QS_DEVICE_TYPE ConvertDeviceTypeNameToDeviceTypeId(_in_ UEI_name_t device_type_str);
static QS_STRING ConvertDeviceTypeEnumToString(_in_ QS_DEVICE_TYPE device_type);
static void DumpEdidInfo(_in_ QS_SESSION *qs_session);
#ifdef ENABLE_DEBUG_DUMP_EDID_FILE
static void DumpEdidInfoToFile(_in_ QS_SESSION *qs_session);
#endif /* ENABLE_DEBUG_DUMP_EDID_FILE */
#ifdef ENABLE_DEBUG_DUMP_EDID_BUFFER
static void DumpEdidInfoToBuffer(_in_ QS_SESSION *qs_session);
#endif /* ENABLE_DEBUG_DUMP_EDID_BUFFER */
static QS_KEY_VALIDATION_RESULT ConvertKeyValidationResultToRfApp(_in_ QS_osm_test_result_response_t test_result);
#ifdef ENABLE_UEI_INTERNAL_LOG
static int QS_log_function(QS_u32 severity, const char* msg);
#endif /* ENABLE_UEI_INTERNAL_LOG */

/*Private Methods*/
static QSP_session_mode_t ConvertRfAppToQuicksetMode(_in_ QS_DB_MODE mode)
{
    QSP_session_mode_t session_mode = QSP_session_mode_invalid;

    switch(mode)
    {
        case QS_DB_MODE_LOCAL:
            session_mode = QSP_session_mode_local;
        break;

        case QS_DB_MODE_ONLINE:
        default:
            session_mode = QSP_session_mode_invalid;
        break;
    }

    return session_mode;
}

static QS_DEVICE_TYPE ConvertDeviceTypeNameToDeviceTypeId(_in_ UEI_name_t device_type_str)
{
    QS_DEVICE_TYPE type = QS_DEVICE_TYPE_INVALID;

    if (!strcmp(device_type_str, "TV"))
    {
        type = QS_DEVICE_TYPE_TV;
    }
    else if (!strcmp(device_type_str, "Audio"))
    {
        type = QS_DEVICE_TYPE_AMP;
    }

    return type;
}

static QS_STRING ConvertDeviceTypeEnumToString(_in_ QS_DEVICE_TYPE device_type)
{
    QS_STRING str = "";

    switch (device_type)
    {
        case QS_DEVICE_TYPE_TV:
        {
            str = "TV";
        }
        break;

        case QS_DEVICE_TYPE_AMP:
        {
            str = "Audio";
        }
        break;

        default:
        {
            str = "";
        }
        break;
    }
    return str;
}

static QS_KEY_VALIDATION_RESULT ConvertKeyValidationResultToRfApp(_in_ QS_osm_test_result_response_t test_result)
{
    QS_KEY_VALIDATION_RESULT qs_test_result;

    switch( test_result )
    {
        case kResult_GET_NEXT:
            qs_test_result = QS_KEY_VALIDATION_GET_NEXT_KEY;
        break;

        case kResult_SUCCESS:
            qs_test_result = QS_KEY_VALIDATION_SUCCESS;
        break;

        case kResult_FAILED:
            qs_test_result = QS_KEY_VALIDATION_FAILURE;
        break;

        case kResult_ERROR:
        default:
            qs_test_result = QS_KEY_VALIDATION_ERROR;
        break;
    }

    return qs_test_result;
}

QS_STRING ConvertOSMKeyTypeEnumToString(_in_ QS_UINT32 test_key)
{
    QS_osm_key_t osm_test_key = test_key;
    QS_STRING str = "TESTKEY";
    QS_UINT32 loop=0;

    for(loop=0; loop < (sizeof(osm_key_names) / sizeof(osm_key_names[0])); ++loop)
    {
        if(test_key == osm_key_names[loop].osm_key_value )
        {
            str = osm_key_names[loop].key_name;
        }
    }

    return str;
}

#ifdef ENABLE_DEBUG_DUMP_EDID_FILE
static void DumpEdidInfoToFile(_in_ QS_SESSION *qs_session)
{
    QS_INT32 fd = -1;
    QS_INT32 write_size = 0;

    if((fd = open("/NDS/bin/edid_info.bin", O_CREAT | O_RDWR)) == -1)
    {
        QS_DBG_ERROR("File open Failed", errno);
    }
    else
    {
        write_size = write(fd, qs_session->session_param.edid, qs_session->session_param.edid_length);
        close(fd);
    }
}
#endif /* ENABLE_DEBUG_DUMP_EDID_FILE */

#ifdef ENABLE_DEBUG_DUMP_EDID_BUFFER
static void DumpEdidInfoToBuffer(_in_ QS_SESSION *qs_session)
{
    QS_INT32 loop = 0;

    printf("EDID DUMP START Len[%d]\n", qs_session->session_param.edid_length);
    for(loop = 0; loop < qs_session->session_param.edid_length; loop++)
    {
        printf(" 0x%2X ", qs_session->session_param.edid[loop]);
    }
    printf("\nEDID DUMP END\n");
}
#endif /* ENABLE_DEBUG_DUMP_EDID_BUFFER */

static void DumpEdidInfo(_in_ QS_SESSION *qs_session)
{
#if defined (ENABLE_DEBUG_DUMP_EDID_FILE)
    DumpEdidInfoToFile(qs_session);
#elif defined (ENABLE_DEBUG_DUMP_EDID_BUFFER)
    DumpEdidInfoToBuffer(qs_session);
#endif /* ENABLE_DEBUG_DUMP_EDID_BUFFER */
}

static QS_INTERNAL_STATUS PreparePopularBrands(_in_ QS_SESSION *qs_session,
                                                _in_ QS_BRAND_LIST_TYPE brand_list_type,
                                                _in_ QS_STRING filter_str,
                                                _out_ QS_BRAND_INFO **brand_info,
                                                _out_ QS_UINT32 *total_brand_count)
{
    UEI_result_t uei_status = ueic_unknown_error;
    QS_UINT32 loop = 0;
    QS_name_t temp_brand_name = NULL;
    QS_UINT32 temp_count = 0;
    QS_BRAND_INFO *data = NULL;
    errno_t error_status = EOK;
    UEI_locale_lookup_t pref_lookup_method = 0;
    UEI_locale_lookup_t used_lookup_method = 0;
    QS_UINT32 num_device_types = 0;
    QS_STRING device_str = NULL;
    QS_name_t device_name = NULL;

    do
    {
        pref_lookup_method = UEI_REGION_LOOKUP;

        uei_status = QSP_locale_retrieve_type_count(qs_session->uei_handle, &num_device_types);

        if ((ueic_success != uei_status)
            || (num_device_types == 0))
        {
            QS_DBG_ERROR("Retrieve Type failed", uei_status);
            break;
        }

        /*Fetching the device type, such as TV, AMP, STB*/
        for (loop = 0; loop < num_device_types; loop++)
        {
            /* Retrieve the name of the device at the specified index. */
            uei_status = QSP_locale_retrieve_type_name(qs_session->uei_handle, loop, &device_name);
            if (ueic_success != uei_status)
            {
                QS_DBG_ERROR("Retrieve type name failed", uei_status);
                if (data != NULL)
                {
                    RF4CEAPP_Free(data);
                    data = NULL;
                }
            }

            device_str = ConvertDeviceTypeEnumToString(qs_session->cur_dev_type);

            if (!strcmp(device_str, device_name))
            {
                QS_DBG_INFO("Device detected [%d]", loop);
                break;
            }

            QS_DBG_INFO("Device CurType[%d] DeviceStr[%s] Name[%s]", qs_session->cur_dev_type, device_str, device_name);
        }

        if (loop >= num_device_types)
        {
            QS_DBG_ERROR("Device detection failed", loop);
            break;
        }
        uei_status = QSP_locale_retrieve_brand_count(qs_session->uei_handle,
                                                        loop,
                                                        pref_lookup_method,
                                                        &temp_count,
                                                        &used_lookup_method);
        if ((ueic_success != uei_status)
            || (temp_count == 0))
        {
            QS_DBG_ERROR("Brands retrieve failed", uei_status);
            break;
        }

        data = (QS_BRAND_INFO *) RF4CEAPP_Allocate(temp_count * sizeof(QS_BRAND_INFO));
        if(data == NULL)
        {
            QS_DBG_ERROR("Alloc failed", temp_count * sizeof(QS_BRAND_INFO));
            break;
        }

        for (loop = 0; loop < temp_count; loop++)
        {
            uei_status = QSP_locale_retrieve_brand_name(qs_session->uei_handle, loop, &temp_brand_name);
            if ((ueic_success != uei_status)
                || (temp_brand_name == NULL))
            {
                RF4CEAPP_Free(data);
                data = NULL;
                QS_DBG_ERROR("Get brand name failed", uei_status);
                break;
            }

            data[loop].index = loop;

            error_status = strncpy_s(data[loop].brand_name, QS_MAX_DEVICE_NAME_LENGTH, temp_brand_name, strlen(temp_brand_name));
            if(error_status != EOK)
            {
                QS_DBG_ERROR("strncpy Failed", error_status);
                /*TODO: Need to analyze what to do if it fails*/
            }
        }

        uei_status = ueic_success;
    } while (0);

    *brand_info = data;
    *total_brand_count = temp_count;

    QS_DBG_INFO("count[%d]", *total_brand_count);
    QS_DBG_ERROR("status", uei_status);

    return uei_status;
}

static QS_INTERNAL_STATUS PrepareOtherBrands(_in_ QS_SESSION *qs_session,
                                                _in_ QS_BRAND_LIST_TYPE brand_list_type,
                                                _in_ QS_STRING filter_str,
                                                _out_ QS_BRAND_INFO **brand_info,
                                                _out_ QS_UINT32 *total_brand_count)
{
    UEI_result_t uei_status = ueic_unknown_error;
    QS_UINT32 loop = 0;
    QS_name_t temp_brand_name = NULL;
    QS_UINT32 temp_count = 0;
    QS_BRAND_INFO *data = NULL;
    errno_t error_status = EOK;

    do
    {
        uei_status = QSP_retrieve_brands_total(qs_session->uei_handle,
                                                 ConvertDeviceTypeEnumToString(qs_session->cur_dev_type),
                                                 filter_str,
                                                 QS_replace,
                                                 &temp_count);
        if ((ueic_success != uei_status)
            || (temp_count == 0))
        {
            QS_DBG_ERROR("Brands retrieve failed", uei_status);
            break;
        }

        data = (QS_BRAND_INFO *) RF4CEAPP_Allocate(temp_count * sizeof(QS_BRAND_INFO));
        if(data == NULL)
        {
            QS_DBG_ERROR("Alloc failed", temp_count * sizeof(QS_name_t));
            break;
        }

        for (loop = 0; loop < temp_count; loop++)
        {
            uei_status = QSP_get_brand_name(qs_session->uei_handle, loop, &temp_brand_name);
            if ((ueic_success != uei_status)
                || (temp_brand_name == NULL))
            {
                RF4CEAPP_Free(data);
                data = NULL;
                QS_DBG_ERROR("Get brand name failed", uei_status);
                break;
            }

            data[loop].index = loop;

            error_status = strncpy_s(data[loop].brand_name, QS_MAX_DEVICE_NAME_LENGTH, temp_brand_name, strlen(temp_brand_name));
            if(error_status != EOK)
            {
                QS_DBG_ERROR("strncpy Failed", error_status);
                /*TODO: Need to analyze what to do if it fails*/
            }
        }
    } while (0);

    *brand_info = data;
    *total_brand_count = temp_count;

    return uei_status;
}

#ifdef ENABLE_UEI_INTERNAL_LOG
static int QS_log_function(QS_u32 severity, const char* msg)
{
    printf("UEI_LOG[%d]",severity);
    printf(msg);
}
#endif /* ENABLE_UEI_INTERNAL_LOG */

/*Public Methods*/
QS_INTERNAL_STATUS QUICKSET_Start(_in_ QS_STRING config_path)
{
    UEI_result_t uei_status = ueic_unknown_error;

    do
    {
#ifdef ENABLE_UEI_INTERNAL_LOG
        UEI_log_level_t  log_level = Ulog_level_verbose;

        uei_status = QSP_set_log_level(log_level);
        if (ueic_success != uei_status)
        {
            QS_DBG_ERROR("QSP_set_log_level Failed", uei_status);
        }

        uei_status = QSP_set_host_log_function(&QS_log_function);
        if (ueic_success != uei_status)
        {
            QS_DBG_ERROR("QSP_set_log_level Failed", uei_status);
        }
#endif /* ENABLE_UEI_INTERNAL_LOG */

        uei_status = QSP_start(config_path);
        if (ueic_success != uei_status)
        {
            QS_DBG_ERROR("Start Failed", uei_status);
            break;
        }
    }while(0);

    QS_DBG_INFO("config_path[%s] uei_status[0x%X]", config_path, uei_status);

    return uei_status;
}

QS_INTERNAL_STATUS QUICKSET_Stop(void)
{
    UEI_result_t uei_status = ueic_unknown_error;

    do
    {
        uei_status = QSP_stop();
        if(ueic_success != uei_status)
        {
            QS_DBG_ERROR("Stop Failed", uei_status);
            break;
        }
    }while(0);

    QS_DBG_INFO("uei_status[0x%X]", uei_status);

    return uei_status;
}

QS_INTERNAL_STATUS QUICKSET_SetRegion(_in_ QS_DB_MODE mode, _in_ QS_STRING region)
{
    UEI_result_t uei_status = ueic_unknown_error;
    QSP_session_mode_t session_mode = ConvertRfAppToQuicksetMode(mode);
    UEI_session_t qsp_session = 0;
    QS_UINT32 count = 0;
    QS_UINT32 loop = 0;
    QS_name_t temp_region_name = NULL;

    do
    {
        /*Parameter error should be validated in the caller*/
        uei_status = QSP_get_lookup_session(NULL,
                                     session_mode,
                                     &qsp_session);

        if (ueic_success != uei_status)
        {
            QS_DBG_ERROR("Session Failed", uei_status);
            break;
        }

        uei_status = QSP_region_get_all_regions_count(qsp_session, &count);
        if ((ueic_success != uei_status)
                || (count == 0))
        {
            QS_DBG_ERROR("Get region count Failed", uei_status);
            break;
        }

        for (loop = 0; loop < count; loop++)
        {
            uei_status = QSP_region_get_region_name_from_index(qsp_session,
                                                                loop, &temp_region_name);
            if ((ueic_success != uei_status)
                || (temp_region_name == NULL))
            {
                QS_DBG_ERROR("Get region Index Failed", uei_status);
                break;
            }

            QS_DBG_INFO("temp_region_name[%s] loop[%d] count[%d]", temp_region_name, loop, count);

            if (!strcmp(temp_region_name, region))
            {
                uei_status = QSP_set_host_locale_info(qsp_session, loop, NULL,
                                       -1, -1, NULL);
                if (ueic_success != uei_status)
                {
                    QS_DBG_ERROR("Failed UEI Session", uei_status);
                    break;
                }
            }
        }
    }while(0);

    if(qsp_session)
    {
        uei_status = QSP_release_lookup_session(qsp_session);
        if(ueic_success != uei_status)
        {
            QS_DBG_ERROR("Release session Failed", uei_status);
        }
    }

    QS_DBG_INFO("region[%s] uei_status[0x%X]", region, uei_status);

    return uei_status;
}

QS_INTERNAL_STATUS QUICKSET_GetSession(_in_ QS_DB_MODE mode, _out_ QS_SESSION_HANDLE *uei_session)
{
    QSP_session_mode_t session_mode = ConvertRfAppToQuicksetMode(mode);
    UEI_result_t uei_status = ueic_unknown_error;

    do
    {
        uei_status = QSP_get_lookup_session(
                                 NULL, session_mode, uei_session);
        if(ueic_success != uei_status)
        {
            QS_DBG_ERROR("Failed UEI Session", uei_status);
            break;
        }
    }while(0);

    QS_DBG_INFO("mode[%d] session_mode[%d] uei_session[%d] uei_status[%d]", mode, session_mode, *uei_session, uei_status);

    return uei_status;
}

QS_INTERNAL_STATUS QUICKSET_ReleaseSession(_in_ QS_SESSION_HANDLE uei_session)
{
    UEI_result_t uei_status = ueic_unknown_error;

    do
    {
        uei_status = QSP_release_lookup_session(uei_session);
        if(ueic_success != uei_status)
        {
            QS_DBG_ERROR("Release Session Failed", uei_status);
            break;
        }
    }while(0);

    QS_DBG_INFO("Released Session uei_session[%d] uei_status[%d]", uei_session, uei_status);

    return uei_status;
}

QS_INTERNAL_STATUS QUICKSET_GetDBVersion(_in_ QS_DB_MODE mode, _in_ QS_UINT32 version_len, _out_ QS_STRING db_version)
{
    UEI_result_t uei_status = ueic_unknown_error;
    QS_name_t dac_version = NULL;
    UEI_session_t qsp_session = 0;
    errno_t error_status = EOK;
    QSP_session_mode_t session_mode = ConvertRfAppToQuicksetMode(mode);

    do
    {
        /*Parameter error should be validated in the caller*/
        uei_status = QSP_get_lookup_session(NULL,
                                     session_mode,
                                     &qsp_session);

        if(ueic_success != uei_status)
        {
            QS_DBG_ERROR("Session Failed", uei_status);
            break;
        }

        /*Getting the Data Base version string*/
        uei_status = QSP_get_local_db_version_string(qsp_session, &dac_version);
        if(ueic_success != uei_status)
        {
            QS_DBG_ERROR("QSP_get_local_db_version_string Failed", uei_status);
            break;
        }

        error_status = strncpy_s(db_version, version_len, dac_version, strlen(dac_version));
        if(error_status != EOK)
        {
            QS_DBG_ERROR("strncpy Failed", error_status);
            /*TODO: Need to analyze what to do if it fails*/
        }

        QS_DBG_INFO("DAC FILE VERSION: %s", db_version);

    } while(0);

    if(qsp_session != 0)
    {
        uei_status = QSP_release_lookup_session(qsp_session);
        QS_DBG_INFO("Release Session status[0x%X]", uei_status);
    }

    QS_DBG_INFO("Mode[%d] version[%s] uei_status[0x%X]", mode, db_version, uei_status);

    return uei_status;
}

QS_INTERNAL_STATUS QUICKSET_GetVersion(_in_ QS_DB_MODE mode, _in_ QS_UINT32 version_len, _out_ QS_STRING qs_version)
{
    UEI_result_t uei_status = ueic_unknown_error;
    QS_name_t qsp_version = NULL;
    UEI_session_t qsp_session = 0;
    errno_t error_status = EOK;
    QSP_session_mode_t session_mode = ConvertRfAppToQuicksetMode(mode);

    do
    {
        uei_status = QSP_get_lookup_session(NULL,
                                             session_mode,
                                             &qsp_session);

        if(ueic_success != uei_status)
        {
            QS_DBG_ERROR("Session Failed", uei_status);
            break;
        }

        /*Getting the Data Base version string*/
        uei_status = QSP_get_version_string(qsp_session, &qsp_version);
        if(ueic_success != uei_status)
        {
            QS_DBG_ERROR("QSP_get_version_string Failed", uei_status);
            break;
        }

        error_status = strncpy_s(qs_version, version_len, qsp_version, strlen(qsp_version));
        if(error_status != EOK)
        {
            QS_DBG_ERROR("strncpy Failed", error_status);
            /*TODO: Need to analyze what to do if it fails*/
        }

        QS_DBG_INFO("QS VERSION: %s", qs_version);
    } while(0);

    if(qsp_session != 0)
    {
        uei_status = QSP_release_lookup_session(qsp_session);
        QS_DBG_INFO("Release Sessionstatus[0x%X]", uei_status);
    }

    QS_DBG_INFO("Mode[%d] version[%s] uei_status[0x%X]", mode, qs_version, uei_status);

    return uei_status;
}

QS_INTERNAL_STATUS QUICKSET_DoAutoDiscovery(_in_ QS_SESSION *qs_session, _out_ QS_AUTO_DISCOVERY *discovery_data, _out_ QS_UINT32 *data_length)
{
    UEI_result_t uei_status = ueic_unknown_error;
    UEI_signature_type_t sig_type = UEI_sig_type_edid;
    UEI_u8 *edid = NULL;
    UEI_size_t edid_length = 0;
    UEI_device_idx_t matched_dev_index = -1;
    UEI_name_t device_type_str = NULL;
    UEI_name_t brand_name = NULL;
    UEI_name_t codeset = NULL;
    UEI_u8 rule_level = UEI_rule_type_brand;
    QS_DEVICE_TYPE device_type = QS_DEVICE_TYPE_INVALID;
    errno_t error_status = EOK;
    void *sys_conf = NULL;

    do
    {
        edid = qs_session->session_param.edid;
        edid_length = qs_session->session_param.edid_length;

        qs_session->discovery_info.type = QS_CONTROLLER_TYPE_AUTO;

        QS_DBG_INFO("edid[0x%X] edid_length[%d]", edid, edid_length);

        /* Dump the EDID info to buffer or file*/
        DumpEdidInfo(qs_session);

        uei_status = QSP_check_device_signature (sig_type, edid, edid_length,
                                                            -1 , 0, 0,
                                                            &matched_dev_index);
        if (uei_status == ueic_already_exists_err)
        {
            QS_DBG_INFO("Check device Signature Index[%d]", matched_dev_index);
            QS_DBG_ERROR("Check device Signature status", uei_status);

            sys_conf = QSP_get_sys_config();
            if(sys_conf == NULL)
            {
                QS_DBG_ERROR("QSP_get_sys_config failed", (UEI_result_t)sys_conf);
                break;
            }

            device_type_str = QSP_get_device_type(sys_conf, matched_dev_index);
            if (NULL == device_type_str)
            {
                QS_DBG_ERROR("Get device type failed index",matched_dev_index);
                break;
            }
            device_type = ConvertDeviceTypeNameToDeviceTypeId(device_type_str);

            *data_length = 1;
            discovery_data->device_type = device_type;
            if(ueic_success != QSP_free_sys_config(sys_conf))
            {
                QS_DBG_ERROR( "QSP_free_sys_config",sys_conf);
            }
            break;
        }

        uei_status = QSP_discover_retrieve_info_edid(qs_session->uei_handle, edid, edid_length);
        if (uei_status != ueic_success)
        {
            QS_DBG_ERROR("retrieve_info_edid status", uei_status);
            break;
        }

        uei_status = QSP_discover_device_info_get(qs_session->uei_handle, &device_type_str,
                                                        &brand_name, &codeset, &rule_level);
        if (uei_status != ueic_success)
        {
            QS_DBG_ERROR("retrieve_info_edid status", uei_status);
            break;
        }

        if ((device_type_str == NULL)
                && (brand_name == NULL)
                && (codeset == NULL))
        {
            QS_DBG_ERROR("Invalid data status", uei_status);
            uei_status = ueic_general_error;
            break;
        }

        device_type = ConvertDeviceTypeNameToDeviceTypeId(device_type_str);

        *data_length = 1;
        discovery_data->device_type = device_type;
        error_status = strncpy_s(discovery_data->brand_name, QS_MAX_DEVICE_NAME_LENGTH, brand_name, strlen(brand_name));
        if(error_status != EOK)
        {
            //TODO if string copy failure need to do final status?
            QS_DBG_ERROR("strncpy Failed", error_status);
        }

        error_status = strncpy_s(discovery_data->codeset, QS_MAX_CODESET_NAME_LENGTH, codeset, strlen(codeset));
        if(error_status != EOK)
        {
            //TODO if string copy failure need to do final status?
            QS_DBG_ERROR("strncpy Failed", error_status);
        }

        QS_DBG_INFO("Type[%d] brand_name[%s] codeset[%s]", device_type, brand_name, codeset);
        uei_status = ueic_success;
    } while (0);

    QS_DBG_ERROR("status", uei_status);

    return uei_status;
}

QS_INTERNAL_STATUS QUICKSET_AddDevice(_in_ QS_SESSION *qs_session,
                                        _in_ QS_DEVICE_INFO *device_info)
{
    UEI_result_t uei_status = ueic_unknown_error;
    do
    {
        uei_status = QSP_discover_device_add(qs_session->uei_handle, -1, NULL);
        if( ueic_success != uei_status)
        {
            QS_DBG_ERROR("Device Not added status", uei_status);
            break;
        }

        QS_DBG_INFO("device_info[%s]", device_info->device_name);
    } while (0);

    return uei_status;
}

QS_INTERNAL_STATUS QUICKSET_GetAvailableDeviceType(_in_ QS_SESSION *qs_session,
                                                    _out_ QS_DEVICE_TYPE **device_type_name,
                                                    _out_ QS_UINT32 *count)
{
    UEI_result_t uei_status = ueic_unknown_error;
    QS_UINT32 loop = 0;
    QS_name_t device_name = NULL;
    UEI_u32 device_types_count = 0;
    QS_UINT32 valid_device_type_count = 0;
    QS_DEVICE_TYPE temp_device_type[QS_MAX_DEVICE_TYPE_SUPPORTED];
    QS_DEVICE_TYPE *temp_name = NULL;

    do
    {
        /* Retrieve the number of device types. */
        uei_status = QSP_retrieve_device_types_total(qs_session->uei_handle, &device_types_count);
        if (ueic_success != uei_status)
        {
            QS_DBG_ERROR("Device retrieve failed", uei_status);
            break;
        }

        if(device_types_count > QS_MAX_DEVICE_TYPE_SUPPORTED)
        {
            QS_DBG_ERROR("Array Out of boundry, Increase the config value", device_types_count);
            break;
        }

        for (loop = 0; loop < device_types_count; loop++)
        {
            /* Retrieve the name of the device at the specified index. */
            uei_status = QSP_get_device_type_name(qs_session->uei_handle, loop, &device_name);
            if (ueic_success != uei_status)
            {
                QS_DBG_ERROR("Get device type failed", uei_status);
                break;
            }

            temp_device_type[loop] = ConvertDeviceTypeNameToDeviceTypeId(device_name);
            if (temp_device_type[loop] != QS_DEVICE_TYPE_INVALID)
            {
                valid_device_type_count++;
            }
        }

        QS_DBG_INFO("Detected DeviceType[%d] Max[%d]", valid_device_type_count, device_types_count);

        if(valid_device_type_count == 0)
        {
            QS_DBG_ERROR("Valid device count is zero", valid_device_type_count);
            break;
        }

        temp_name = (QS_DEVICE_TYPE *) RF4CEAPP_Allocate(valid_device_type_count * sizeof(QS_DEVICE_TYPE));
        if(temp_name == NULL)
        {
            QS_DBG_ERROR("Alloc failed", valid_device_type_count * sizeof(QS_DEVICE_TYPE));
            break;
        }

        valid_device_type_count = 0;
        for (loop = 0; loop < device_types_count; loop++)
        {
            if(temp_device_type[loop] != QS_DEVICE_TYPE_INVALID)
            {
                temp_name[valid_device_type_count] = temp_device_type[loop];
                valid_device_type_count++;
            }
        }
        *device_type_name = temp_name;
        *count = valid_device_type_count;
        uei_status = ueic_success;
    } while (0);

    QS_DBG_INFO("count[%d]", *count);
    QS_DBG_ERROR("status", uei_status);

    return uei_status;
}

QS_INTERNAL_STATUS QUICKSET_GetAvailableBrandListType(_in_ QS_SESSION *qs_session,
                                                        _out_ QS_BRAND_LIST_TYPE **list_type,
                                                        _out_ QS_UINT32 *count)
{
    UEI_result_t uei_status = ueic_unknown_error;
    QS_BRAND_LIST_TYPE *temp_brand_list = NULL;

    do
    {
        temp_brand_list = (QS_BRAND_LIST_TYPE *) RF4CEAPP_Allocate(QS_MAX_BRAND_LIST_TYPE_SUPPORTED * sizeof(QS_BRAND_LIST_TYPE));
        if(temp_brand_list == NULL)
        {
            QS_DBG_ERROR("Alloc failed", QS_MAX_BRAND_LIST_TYPE_SUPPORTED * sizeof(QS_BRAND_LIST_TYPE));
            break;
        }

        temp_brand_list[0] = QS_BRAND_LIST_TYPE_POPULAR;
        temp_brand_list[1] = QS_BRAND_LIST_TYPE_OTHER;

        *list_type = temp_brand_list;
        *count = QS_MAX_BRAND_LIST_TYPE_SUPPORTED;

        uei_status = ueic_success;
    } while (0);

    QS_DBG_INFO("count[%d]", *count);
    QS_DBG_ERROR("status", uei_status);

    return uei_status;
}

QS_INTERNAL_STATUS QUICKSET_PrepareBrandInfo(_in_ QS_SESSION *qs_session,
                                        _in_ QS_BRAND_LIST_TYPE brand_list_type,
                                        _in_ QS_STRING filter_str,
                                        _out_ QS_BRAND_INFO **brand_info,
                                        _out_ QS_UINT32 *total_brand_count)
{
    UEI_result_t uei_status = ueic_unknown_error;
    QS_UINT32 temp_count = 0;
    QS_BRAND_INFO *data = NULL;

    if (brand_list_type == QS_BRAND_LIST_TYPE_OTHER)
    {
        uei_status = PrepareOtherBrands(qs_session,
                                            brand_list_type,
                                            filter_str,
                                            &data,
                                            &temp_count);
    }
    else
    {
        uei_status = PreparePopularBrands(qs_session,
                                            brand_list_type,
                                            filter_str,
                                            &data,
                                            &temp_count);
    }

    *brand_info = data;
    *total_brand_count = temp_count;

    QS_DBG_INFO("count[%d]", *total_brand_count);
    QS_DBG_ERROR("status", uei_status);

    return uei_status;
}

QS_INTERNAL_STATUS QUICKSET_GetTestKey(_in_ QS_SESSION *qs_session, _in_ QS_UINT8 firstkey)
{
    UEI_result_t uei_status = ueic_unknown_error;
    QS_osm_key_t osm_test_key = kKey_INVALID;
    QS_STRING device_name = NULL;
    QS_UINT32 num_testkeys = 0;

    do
    {
        if ( firstkey )
        {
            /* Before convert device type to string, Validating here*/
            if ((QS_DEVICE_TYPE_TV != qs_session->cur_dev_type) && (QS_DEVICE_TYPE_AMP != qs_session->cur_dev_type))
            {
                QS_DBG_ERROR("Device type is wrong", qs_session->cur_dev_type);
                break;
            }
            device_name = ConvertDeviceTypeEnumToString(qs_session->cur_dev_type);

            /* Need to reset the cur_codeset before go for validation */
            memzero_s(qs_session->key_validation_info.osm_cur_codesetname, QS_MAX_CODESET_NAME_LENGTH);

            uei_status = QSP_osm_retrieve_test_keys_total( qs_session->uei_handle, device_name, qs_session->discovery_info.data.osm_model.selected_info.brand_name, &num_testkeys );
            if(ueic_success != uei_status)
            {
                QS_DBG_ERROR("QSP_osm_retrieve_test_keys_total fail", uei_status);
                break;
            }

            QS_DBG_INFO("device_name[%s] brand_name[%s] num_testkeys[%d]", device_name, qs_session->discovery_info.data.osm_model.selected_info.brand_name, num_testkeys);

            uei_status = QSP_osm_get_first_test_key( qs_session->uei_handle, &osm_test_key );
        }
        else
        {
            uei_status = QSP_osm_get_next_test_key( qs_session->uei_handle, &osm_test_key );
        }

        if (kKey_INVALID == osm_test_key)
        {
            QS_DBG_ERROR("get test key fail", uei_status);
            break;
        }

        qs_session->key_validation_info.osm_test_key = osm_test_key;

        QS_DBG_INFO("firstkey[%d] QSP_osm_get_first_test_key status[%d] osm_test_key[%d]", firstkey, uei_status, osm_test_key);
    } while (0);

    QS_DBG_ERROR("status", uei_status);

    return uei_status;
}

QS_INTERNAL_STATUS QUICKSET_ReportKeyValidationResult(_in_ QS_SESSION *qs_session, _in_ QS_BOOL result)
{
    UEI_result_t uei_status = ueic_unknown_error;
    QS_osm_test_result_response_t test_result = kResult_ERROR;
    UEI_u32 num_tests_completed = 0;
    UEI_u32 num_tests = 0;

    do
    {
        QS_DBG_INFO("Key Validation result[%d]", result);

        /* Report the test result */
        uei_status = QSP_osm_report_test_result( qs_session->uei_handle, (result == QS_TRUE) ? WORKED : DID_NOT_WORK, &test_result );
        if(ueic_success != uei_status)
        {
            QS_DBG_ERROR("QSP_osm_report_test_result fail", uei_status);
            break;
        }

        /* Update the user with the completion percentage.  It is important to do this AFTER QS_osm_report_test_result() or the numbers will be inaccurate. */
        uei_status = QSP_osm_retrieve_codesets_total( qs_session->uei_handle, (QS_u32 *)&num_tests );
        if(ueic_success != uei_status)
        {
            QS_DBG_ERROR("QSP_osm_retrieve_codesets_total fail", uei_status);
            break;
        }

        uei_status = QSP_osm_get_codesets_tested( qs_session->uei_handle, &num_tests_completed );
        if(ueic_success != uei_status)
        {
            QS_DBG_ERROR("QSP_osm_retrieve_codesets_total fail", uei_status);
            break;
        }

        QS_DBG_INFO("test_result[%d] num_tests[%d] num_tests_completed[%d]", test_result, num_tests, num_tests_completed);
        qs_session->key_validation_info.codesets_total = num_tests;
        qs_session->key_validation_info.codesets_completed = num_tests_completed;
        qs_session->key_validation_info.validation_result = ConvertKeyValidationResultToRfApp(test_result);
    } while (0);

    QS_DBG_ERROR("status", uei_status);

    return uei_status;
}

QS_INTERNAL_STATUS QUICKSET_OSMSendCodeset(_in_ QS_SESSION *qs_session)
{
    UEI_result_t uei_status = ueic_unknown_error;
    QS_name_t codeset_name = NULL;
    QS_INT8 cur_codesetname[QS_MAX_CODESET_NAME_LENGTH] = {0};
    errno_t error_status = EOK;
    QS_STRING pre_codesetname = NULL;

    do
    {
        uei_status = QUICKSET_OSMGetCurrentCodesetName(qs_session, cur_codesetname);
        if(ueic_success != uei_status)
        {
            QS_DBG_ERROR("QUICKSET_OSMGetCurrentCodesetName fail", uei_status);
            break;
        }

        pre_codesetname = &qs_session->key_validation_info.osm_cur_codesetname[0];

        if(!strcmp(cur_codesetname, pre_codesetname))
        {
            qs_session->key_validation_info.keyvalidation_only = QS_TRUE;
            QS_DBG_INFO("Codeset available, go for Direct key validation cur[%s] pre[%s]",cur_codesetname, pre_codesetname);
            break;
        }

        error_status = strncpy_s(pre_codesetname, QS_MAX_CODESET_NAME_LENGTH, cur_codesetname, strlen(cur_codesetname));
        if(error_status != EOK)
        {
            QS_DBG_ERROR("strncpy Failed", error_status);
            /*TODO: Need to analyze what to do if it fails*/
        }

        QS_DBG_INFO("OSM search sent codesetname[%s]", pre_codesetname);

        /* Download the codeset to the IR Blaster. */
        uei_status = QSP_send_codeset_by_name( qs_session->uei_handle, pre_codesetname, tv_mode );
        if((uei_status != ueic_success) &&
           (uei_status != ueic_hw_downloaded_already_exists) &&
           (uei_status != ueic_extra_blaster_lock_bit_on))
        {
            QS_DBG_ERROR("QSP_send_codeset_by_name fail", uei_status);
            break;
        }
    } while (0);

    QS_DBG_ERROR("status", uei_status);
    return uei_status;
}

QS_INTERNAL_STATUS QUICKSET_OSMGetCurrentCodesetName(_in_ QS_SESSION *qs_session,QS_INT8 *osm_cur_codesetname)
{
    UEI_result_t uei_status = ueic_unknown_error;
    QS_name_t codeset_name = NULL;
    errno_t error_status = EOK;

    do
    {
        /* Get the name of the current codeset for key validation. Do not display this information to the user */
        uei_status = QSP_osm_get_current_codeset_name( qs_session->uei_handle, &codeset_name );
        if(ueic_success != uei_status)
        {
            QS_DBG_ERROR("QSP_osm_get_current_codeset_name fail", uei_status);
            break;
        }

        QS_DBG_INFO("osm codeset_name[%s]", codeset_name);

        error_status = strncpy_s(osm_cur_codesetname, QS_MAX_CODESET_NAME_LENGTH, codeset_name, strlen(codeset_name));
        if(error_status != EOK)
        {
            QS_DBG_ERROR("strncpy Failed", error_status);
            /*TODO: Need to analyze what to do if it fails*/
        }
    } while (0);

    QS_DBG_ERROR("status", uei_status);
    return uei_status;
}


QS_INTERNAL_STATUS QUICKSET_OSMLookupforSelectedBrand(_in_ QS_SESSION *qs_session)
{
    UEI_result_t uei_status = ueic_unknown_error;

    do
    {
        /* Get test key first time, so first key argument as TRUE here*/
        uei_status = QUICKSET_GetTestKey(qs_session, TRUE);
        if(uei_status != ueic_success)
        {
            QS_DBG_ERROR("QUICKSET_GetTestKey fail", uei_status);
            break;
        }

        uei_status = QUICKSET_OSMSendCodeset(qs_session);
        if(uei_status != ueic_success)
        {
            QS_DBG_ERROR("QUICKSET_OSMSendCodeset fail", uei_status);
            break;
        }
    } while (0);

    QS_DBG_ERROR("status", uei_status);
    return uei_status;
}

QS_INTERNAL_STATUS QUICKSET_RemoveDevice(_in_ QS_SESSION *session)
{
    UEI_result_t uei_status = ueic_unknown_error;
    void *sys_conf = NULL;
    UEI_device_idx_t dev_ouput_list[MAX_NO_OF_DEVICES];
    int num_of_devs = 0;
    UEI_name_t device_codeset = NULL;
    UEI_dev_add_method_t add_method = UEI_dev_add_method_ignore;
    QS_UINT32 loop = 0;

    do
    {
        sys_conf = QSP_get_sys_config();
        if(sys_conf == NULL)
        {
            uei_status = ueic_unknown_error;
            QS_DBG_ERROR("QSP_get_sys_config failed", (UEI_result_t)sys_conf);
            break;
        }

        uei_status = QSP_get_available_devices(sys_conf, MAX_NO_OF_DEVICES, dev_ouput_list, &num_of_devs);
        if(ueic_success != uei_status)
        {
            QS_DBG_ERROR("QSP_get_available_devices failed", uei_status);
            break;
        }

        QS_DBG_INFO("num_of_devs[%d]", num_of_devs);
        for (loop = 0; loop < num_of_devs; loop++)
        {
            uei_status = QSP_get_device_added_method( sys_conf, dev_ouput_list[loop], &add_method);
            if ( ueic_success != uei_status )
            {
                QS_DBG_ERROR("QSP_get_device_added_method failed", uei_status);
                break;
            }
            if( add_method == UEI_dev_add_by_auto )
            {
                device_codeset = QSP_get_device_codeset(sys_conf, dev_ouput_list[loop]);
                QS_DBG_INFO("dev[%d] Auto codeset[%s]", dev_ouput_list[loop],session->discovery_info.data.auto_discovery.codeset);
                if((device_codeset != NULL) && (!strcmp(device_codeset,session->discovery_info.data.auto_discovery.codeset)))
                {
                    uei_status = QSP_remove_device(dev_ouput_list[loop]);
                    if(ueic_success != uei_status)
                    {
                        QS_DBG_ERROR("QSP_remove_device failed", uei_status);
                    }
                    else
                    {
                        QS_DBG_INFO("Removed Codeset Auto codeset[%s] dev index[%d]", session->discovery_info.data.auto_discovery.codeset, dev_ouput_list[loop]);
                    }
                    break;
                }
            }
        }

        uei_status = QSP_free_sys_config(sys_conf);
        if(ueic_success != uei_status)
        {
            QS_DBG_ERROR( "QSP_free_sys_config", uei_status);
        }
    } while (0);

    QS_DBG_ERROR("status", uei_status);
    return uei_status;
}


QS_INTERNAL_STATUS QUICKSET_Reset(void)
{
    UEI_result_t uei_status = ueic_unknown_error;

    do
    {
        uei_status = QSP_reset();
        if(ueic_success != uei_status)
        {
            QS_DBG_ERROR("Reset Failed", uei_status);
            break;
        }
    }while(0);

    QS_DBG_INFO("QS Reset uei_status[0x%X]", uei_status);

    return uei_status;
}

