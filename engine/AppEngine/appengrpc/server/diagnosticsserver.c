/******************************************************************************
*           Copyright (c) 2013       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Diagnostics Module                                  *
*  File Name           :  diagnosticsserver.c                                 *
*  Author              :                                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************/
#include<stdio.h>
#include <time.h>
#include <string.h>

/* System common headers */
#include "type.h"
#include "hditype.h"
#include "device.h"
#include <nds/xstd.h>
#include "xtv1_037.h"

/* Middleware specific headers */
#include "systemutil_common.h"
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apisienq.h"
#include "apicagen.h"
#include "apidlddg.h"
#include "apicaprv.h"
#include "apirtc.h"
#include "apigui.h"
#include "api_cmm.h"
#include "apimodem.h"
#include "apicontext.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "apiipc.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "transportstream.h"
#include "istorage.h"
#include "parental.h"
#include "videoguard.h"
#include "corestubs.h"
#include "dvbsim.h"
#include "streamstate.h"
#include "diagnostics.h"
//#include "applog.h"

/*IPC Specific Header*/
#include "appengrpc.h"
#include "appengrpcserver.h"
#include "diagnosticsserver.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)
    #define EPGE_ERROR_DBG(params)
    #define EPGE_ENTRY_DBG(params)
    #define EPGE_EXIT_DBG(params)
#else
    #define EPGE_DBG(params)
    #define EPGE_ERROR_DBG(params)
    #define EPGE_ENTRY_DBG(params)
    #define EPGE_EXIT_DBG(params)
#endif

SYSTEM_STATUS ENGAPIDiagnosticsGetTuningStatus_Stub(uint32_t msg_id,
                                                          uint8_t *pl,
                                                          uint32_t pl_sz,
                                                          IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    STATUS apiStatus   = ERROR;
    uint32_t msgLen    = 0u;

    FRONTEND_TYPE front_end_type;
    DEVICE_NO tuner_id;
    TUNING_STATUS tuning_status;
    const uint8_t *arg  = pl;

    arg = IPCUtil_DeSerializeData(arg, (uint8_t *)&front_end_type, sizeof(FRONTEND_TYPE));
    arg = IPCUtil_DeSerializeData(arg, (uint8_t *)&tuner_id, sizeof(DEVICE_NO));


    apiStatus = ENGAPIDiagnosticsGetTuningStatus(front_end_type, tuner_id, &tuning_status);
    msgLen += IPCUtil_SizeofUint32();
    msgLen += sizeof(TUNING_STATUS);

    IPCUtil_AllocateMessage(msg, msgLen, 0);

    status = IPCUtil_SerializeUint32(msg, apiStatus);
    if (OK == apiStatus)
    {
        IPCUtil_SerializeData(msg, (uint8_t *)&tuning_status, sizeof(TUNING_STATUS));
    }

    return status;
}

SYSTEM_STATUS ENGAPIDiagnosticsGetFrontEndSignalInfo_Stub(uint32_t msg_id,
                                                          uint8_t *pl,
                                                          uint32_t pl_sz,
                                                          IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    STATUS apiStatus   = ERROR;
    uint32_t msgLen    = 0u;
    TUNER_STATUS tuner_stat = TUNER_NOT_USED;
    UBYTE signal_strength = 0;
    UBYTE signal_margin = 0;
    USHORT cnr = 0;

    apiStatus = ENGAPIDiagnosticsGetFrontEndSignalInfo(&tuner_stat,
                                        &signal_strength, &signal_margin, &cnr);
    msgLen += IPCUtil_SizeofUint32();
    msgLen += sizeof(TUNER_STATUS);
    msgLen += sizeof(UBYTE)*2;
    msgLen += sizeof(USHORT);

    IPCUtil_AllocateMessage(msg, msgLen, 0);

    status = IPCUtil_SerializeUint32(msg, apiStatus);
    if (OK == apiStatus)
    {
        IPCUtil_SerializeData(msg, (uint8_t *)&tuner_stat, sizeof(TUNER_STATUS));
        IPCUtil_SerializeData(msg, (uint8_t *)&signal_strength, sizeof(UBYTE));
        IPCUtil_SerializeData(msg, (uint8_t *)&signal_margin, sizeof(UBYTE));
        IPCUtil_SerializeData(msg, (uint8_t *)&cnr, sizeof(USHORT));
    }

    return status;
}

SYSTEM_STATUS ENGAPIDiagnosticsGetSTBProperty_Stub(uint32_t msg_id,
                                             uint8_t *pl,
                                             uint32_t pl_sz,
                                             IPCUtil_Message *msg)
{
    int stb_property;
    char buffer[MAX_STB_PROP_DATA_LENGTH] = {0};
    ULONG length;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    ULONG msg_len = 0u;
    STATUS api_status = ERROR;

    pl = (uint8_t *)IPCUtil_DeserializeInt32(pl, (int32_t *)&stb_property);
    EPGE_DBG(("ENGAPIDiagnosticsGetSTBProperty_Stub: stb_property=%d", stb_property));

    api_status = ENGAPIDiagnosticsGetSTBProperty(stb_property, (UBYTE *)buffer, &length);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += MAX_STB_PROP_DATA_LENGTH;
    msg_len += sizeof(ULONG);

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeData(msg, (uint8_t *)buffer, MAX_STB_PROP_DATA_LENGTH);
    status |= IPCUtil_SerializeUint32(msg, length);

    EPGE_DBG(("ENGAPIDiagnosticsGetSTBProperty_Stub Exit"));
    return status;
}

void ENGAPICreateAutoHwTestFileAndReboot_Stub(void)
{
    ENGAPICreateAutoHwTestFileAndReboot();

    EPGE_DBG(("ENGAPICreateAutoHwTestFileAndReboot_Stub Exit"));
}

SYSTEM_STATUS ENGAPIDiagnosticsGetSoftwareDiagnostics_Stub(uint32_t msg_id,
                                                uint8_t *pl,
                                                uint32_t pl_sz,
                                                IPCUtil_Message *msg)
{
    DIAGNOSTICS_COMPONENT_TYPE component_id;
    DIAGNOSTICS_SOFTWARE software_diagnostics = {{0},{0},{0},{0},{0},0};
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    ULONG msg_len = 0u;
    STATUS api_status = ERROR;

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&component_id);
    EPGE_DBG(("ENGAPIDiagnosticsGetSoftwareDiagnostics_Stub: component_id=%d", component_id));

    api_status = ENGAPIDiagnosticsGetSoftwareDiagnostics(&software_diagnostics, component_id);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(DIAGNOSTICS_SOFTWARE);

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeData(msg, (uint8_t *)&software_diagnostics, sizeof(DIAGNOSTICS_SOFTWARE));

    EPGE_DBG(("ENGAPIDiagnosticsGetSoftwareDiagnostics_Stub Exit"));
    return status;
}

SYSTEM_STATUS ENGAPIDiagnosticsGetDriverDiagnostics_Stub(uint32_t msg_id,
                                             uint8_t *pl,
                                             uint32_t pl_sz,
                                             IPCUtil_Message *msg)
{
    DIAGNOSTICS_DRIVER driver_diagnostics;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    ULONG msg_len = 0u;
    STATUS api_status = ERROR;

    api_status = ENGAPIDiagnosticsGetDriverDiagnostics(&driver_diagnostics);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(DIAGNOSTICS_DRIVER);

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeData(msg, (uint8_t *)&driver_diagnostics, sizeof(DIAGNOSTICS_DRIVER));

    EPGE_DBG(("ENGAPIDiagnosticsGetDriverDiagnostics_Stub Exit"));
    return status;
}

SYSTEM_STATUS ENGAPIDiagnosticsGetCADiagnostics_Stub(uint32_t msg_id,
                                                     uint8_t *pl,
                                                     uint32_t pl_sz,
                                                     IPCUtil_Message *msg)
{
    SYSTEM_STATUS status        = SERIALIZE_FAILURE;
    STATUS api_status           = ERROR;
    DIAGNOSTICS_CA diagnostics  = {0};
    UBYTE* shm_data             = NULL;
    UBYTE shm_key [APPENGRPC_SHARED_MEM_KEY_SIZE] = {0};
    ULONG unique_key = 0;

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetCADiagnostics_Stub"));

    pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)&unique_key, sizeof(ULONG));
    APPENGRPC_SHARED_MEM_KEY_CREATE(shm_key, EPGE_RPC_FUNC_ID_GET_CA_DIAGNOSTICS, unique_key);
    shm_data = APPENGRPC_MapSharedMemory(shm_key, (ULONG)sizeof(DIAGNOSTICS_CA));

    if (shm_data != NULL)
    {
        api_status = ENGAPIDiagnosticsGetCADiagnostics(&diagnostics);

        if(api_status == OK)
        {
            memcpy((uint8_t *)shm_data, (uint8_t *)&diagnostics, sizeof(DIAGNOSTICS_CA));

            /* Flush shared memory, so that reader don't find any coherance */
            APPENGRPC_FlushSharedMemory(shm_data, sizeof(DIAGNOSTICS_CA));
        }
        else
        {
            EPGE_DBG(("ENGAPIDiagnosticsGetCADiagnostics_Stub, api_status:%d.", api_status));
        }

        /* Unmap, don't delete shared memory link */
        APPENGRPC_UnmapSharedMemory(shm_key);
    }
    else
    {
        api_status = ERROR;
        EPGE_DBG(("ENGAPIDiagnosticsGetCADiagnostics_Stub: Shared Memory Mapping Failed. size [%lu]", sizeof(DIAGNOSTICS_CA)));
    }

    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetCADiagnostics_Stub"));

    return status;
}

SYSTEM_STATUS ENGAPIDiagnosticsGetCaStbId_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg)
{
    uint32_t msg_len     = 0u;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    STATUS api_status    = ERROR;
    UBYTE ca_stb_id[CA_STB_MAX_DATA_LENGTH] = {0};
    ULONG num_of_bytes = 0;

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetCaStbId_Stub"));

    api_status = ENGAPIDiagnosticsGetCaStbId(ca_stb_id, &num_of_bytes);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += CA_STB_MAX_DATA_LENGTH;
    msg_len += IPCUtil_SizeofUint32();

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeData(msg, (uint8_t *)&ca_stb_id,
                                     CA_STB_MAX_DATA_LENGTH);
    status |= IPCUtil_SerializeUint32(msg, num_of_bytes);

    EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetCaStbId_Stub"));
    return status;
}

SYSTEM_STATUS ENGAPIDiagnosticsGetHardwareDiagnostics_Stub(uint32_t msg_id,
                                                           uint8_t *pl,
                                                           uint32_t pl_sz,
                                                           IPCUtil_Message *msg)
{
    uint32_t msg_len     = 0u;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    STATUS api_status    = ERROR;
    DIAGNOSTICS_HARDWARE hardware_diagnostics = {0};

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetHardwareDiagnostics_Stub"));

    api_status = ENGAPIDiagnosticsGetHardwareDiagnostics(&hardware_diagnostics);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(DIAGNOSTICS_HARDWARE);

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeData(msg, (uint8_t*)&hardware_diagnostics,
                                    sizeof(DIAGNOSTICS_HARDWARE));

    EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetHardwareDiagnostics_Stub"));
    return status;
}

SYSTEM_STATUS ENGAPIDiagnosticsGetOriginalReleaseNumber_Stub(uint32_t msg_id,
                                                             uint8_t *pl,
                                                             uint32_t pl_sz,
                                                             IPCUtil_Message *msg)
{
    uint32_t msg_len     = 0u;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    STATUS api_status    = ERROR;
    ULONG version_id     = 0;

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetOriginalReleaseNumber_Stub"));

    api_status = ENGAPIDiagnosticsGetOriginalReleaseNumber(&version_id);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint32();

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeUint32(msg, version_id);

    EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetOriginalReleaseNumber_Stub"));
    return status;
}

SYSTEM_STATUS ENGAPIDiagnosticsGetCaChipId_Stub(uint32_t msg_id,
                                             uint8_t *pl,
                                             uint32_t pl_sz,
                                             IPCUtil_Message *msg)
{
    UBYTE ca_chip_id[CA_STB_MAX_DATA_LENGTH] = {0};
    ULONG number_of_valid_bytes;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    ULONG msg_len = 0u;
    STATUS api_status = ERROR;

    api_status = ENGAPIDiagnosticsGetCaChipId((uint8_t *)&ca_chip_id, &number_of_valid_bytes);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += CA_STB_MAX_DATA_LENGTH;
    msg_len += sizeof(ULONG);

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeData(msg, (uint8_t *)&ca_chip_id, CA_STB_MAX_DATA_LENGTH);
    status |= IPCUtil_SerializeUint32(msg, number_of_valid_bytes);

    EPGE_DBG(("ENGAPIDiagnosticsGetCaChipId_Stub Exit"));
    return status;
}

SYSTEM_STATUS ENGAPIDiagnosticsGetTableVersion_Stub(uint32_t msg_id,
                                                          uint8_t *pl,
                                                          uint32_t pl_sz,
                                                          IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    STATUS api_status   = ERROR;
    uint32_t msg_len    = 0u;
    USHORT tbl_type = 0;
    UBYTE version_number = 0;
    LOCATOR evt_loc = {0};
    const uint8_t *arg  = pl;

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetTableVersion_Stub"));

    arg = IPCUtil_DeserializeUint16(arg, &tbl_type);

    EPGE_DBG(("ENGAPIDiagnosticsGetTableVersion_Stub tbl_type[%d]",
                                           tbl_type));

    api_status =  ENGAPIDiagnosticsGetTableVersion((SUB_TABLE_TYPE)tbl_type,
												  &evt_loc, &version_number);

    if (api_status == OK)
    {
        EPGE_DBG(("ENGAPIDiagnosticsGetTableVersion_Stub version_number[%d]",
                                           version_number));

        msg_len += IPCUtil_SizeofUint32();
        msg_len += IPCUtil_SizeofUint8();
        IPCUtil_AllocateMessage(msg, msg_len, 0);
        status = IPCUtil_SerializeUint32(msg, api_status);
        status |= IPCUtil_SerializeUint8(msg, version_number);
    }
    else
    {
        EPGE_ERROR_DBG((" ENGAPIDiagnosticsGetTableVersion_Stub Failed and api_status[%d]", api_status));
        status = APPENGRPC_FillReturnStatus(msg, api_status);
    }

    EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetTableVersion_Stub status = %d",status));
    return status;
}

SYSTEM_STATUS ENGAPIDiagnosticsGetSoftwareDownloadDiagnostics_Stub(uint32_t msg_id,
                                                          uint8_t *pl,
                                                          uint32_t pl_sz,
                                                          IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    STATUS api_status   = ERROR;
    uint32_t msg_len    = 0u;
    UBYTE downloadSoftwareID = 0;
    DIAGNOSTICS_SOFTWARE_DOWNLOAD download_diagnostics = {0};
    const uint8_t *arg  = pl;

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetSoftwareDownloadDiagnostics_Stub"));

    arg = IPCUtil_DeserializeUint8(arg, &downloadSoftwareID);

    EPGE_DBG(("ENGAPIDiagnosticsGetSoftwareDownloadDiagnostics_Stub downloadSoftwareID[%d]",downloadSoftwareID));

    api_status =  ENGAPIDiagnosticsGetSoftwareDownloadDiagnostics(&download_diagnostics, downloadSoftwareID);

    if (api_status == OK)
    {
        msg_len += IPCUtil_SizeofUint32();
        msg_len += sizeof(DIAGNOSTICS_SOFTWARE_DOWNLOAD);
        IPCUtil_AllocateMessage(msg, msg_len, 0);

        status = IPCUtil_SerializeUint32(msg, api_status);
        status |= IPCUtil_SerializeData(msg, (uint8_t *)&download_diagnostics, sizeof(DIAGNOSTICS_SOFTWARE_DOWNLOAD));
    }
    else
    {
        EPGE_ERROR_DBG((" ENGAPIDiagnosticsGetSoftwareDownloadDiagnostics_Stub Failed and api_status[%d]", api_status));
        status = APPENGRPC_FillReturnStatus(msg, api_status);
    }

    EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetSoftwareDownloadDiagnostics_Stub status = %d",status));

    return status;
}

#ifdef FEATURE_HDSUPPORT
SYSTEM_STATUS ENGAPIDiagnosticsGetEDIDDiagnostics_Stub(uint32_t msg_id,
                                             uint8_t *pl,
                                             uint32_t pl_sz,
                                             IPCUtil_Message *msg)
{
    DIAGNOSTIC_PARAMETER diagnostic_parameter = {0};
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    ULONG msg_len = 0u;
    STATUS api_status = ERROR;

    diagnostic_parameter.eedid_diags.model = (BYTE*)APIMalloc(EEDID_SERIAL_NUMBER_SIZE);
    diagnostic_parameter.eedid_diags.name = (BYTE*)APIMalloc(EEDID_NAME_SIZE);
    diagnostic_parameter.eedid_diags.manufacturer = (BYTE*)APIMalloc(EEDID_MANUFACTURER_SIZE);
    diagnostic_parameter.eedid_diags.vid_modes_supported = (VIDEO_MODES_SUPPORTED*)APIMalloc(sizeof(VIDEO_MODES_SUPPORTED));

    if((diagnostic_parameter.eedid_diags.model != NULL)
        &&(diagnostic_parameter.eedid_diags.name != NULL)
        &&(diagnostic_parameter.eedid_diags.manufacturer != NULL)
        &&(diagnostic_parameter.eedid_diags.vid_modes_supported != NULL))
    {

        api_status = ENGAPIDiagnosticsGetEDIDDiagnostics(&diagnostic_parameter);

        msg_len += IPCUtil_SizeofUint32();
        msg_len += EEDID_SERIAL_NUMBER_SIZE;
        msg_len += EEDID_NAME_SIZE;
        msg_len += EEDID_MANUFACTURER_SIZE;
        msg_len += sizeof(HDCP_STATUS);
        msg_len += sizeof(HDCP_VERSION);
        msg_len += sizeof(VIDEO_MODES_SUPPORTED);
        msg_len += sizeof(VIDEO_COLOR_DEPTH);
        msg_len += sizeof(VIDEO_PIXEL_FORMAT);
        msg_len += sizeof(STATUS);
        msg_len += sizeof(int);
        msg_len += sizeof(UBYTE);
        msg_len += sizeof(UBYTE);

        IPCUtil_AllocateMessage(msg, msg_len, 0);

        status = IPCUtil_SerializeUint32(msg, api_status);
        if(OK == api_status)
        {
            status |= IPCUtil_SerializeData(msg, (uint8_t *)diagnostic_parameter.eedid_diags.model, EEDID_SERIAL_NUMBER_SIZE);
            status |= IPCUtil_SerializeData(msg, (uint8_t *)diagnostic_parameter.eedid_diags.name, EEDID_NAME_SIZE);
            status |= IPCUtil_SerializeData(msg, (uint8_t *)diagnostic_parameter.eedid_diags.manufacturer, EEDID_MANUFACTURER_SIZE);
            status |= IPCUtil_SerializeInt32(msg, diagnostic_parameter.eedid_diags.hdcp_status);
            status |= IPCUtil_SerializeInt32(msg, diagnostic_parameter.eedid_diags.hdcp_version);
            status |= IPCUtil_SerializeData(msg, (uint8_t *)diagnostic_parameter.eedid_diags.vid_modes_supported, sizeof(VIDEO_MODES_SUPPORTED));
            status |= IPCUtil_SerializeInt32(msg, diagnostic_parameter.eedid_diags.color_depth);
            status |= IPCUtil_SerializeInt32(msg, diagnostic_parameter.eedid_diags.pixel_format);
            status |= IPCUtil_SerializeUint16(msg, diagnostic_parameter.eedid_diags.hdmi_coonection_status);
            status |= IPCUtil_SerializeInt32(msg, diagnostic_parameter.eedid_diags.hdmiVersion);
            status |= IPCUtil_SerializeUint8(msg, diagnostic_parameter.eedid_diags.max_horiz_image_size);
            status |= IPCUtil_SerializeUint8(msg, diagnostic_parameter.eedid_diags.max_vert_image_size);
        }

        APIFree(diagnostic_parameter.eedid_diags.model);
        APIFree(diagnostic_parameter.eedid_diags.name);
        APIFree(diagnostic_parameter.eedid_diags.manufacturer);
        APIFree(diagnostic_parameter.eedid_diags.vid_modes_supported);
    }
    else
    {
        msg_len += IPCUtil_SizeofUint32();
        IPCUtil_AllocateMessage(msg, msg_len, 0);
        status = IPCUtil_SerializeUint32(msg, api_status);
        if(diagnostic_parameter.eedid_diags.model != NULL)
        {
            APIFree(diagnostic_parameter.eedid_diags.model);
        }
        if(diagnostic_parameter.eedid_diags.name != NULL)
        {
            APIFree(diagnostic_parameter.eedid_diags.name);
        }
        if(diagnostic_parameter.eedid_diags.manufacturer != NULL)
        {
            APIFree(diagnostic_parameter.eedid_diags.manufacturer);
        }
        if(diagnostic_parameter.eedid_diags.vid_modes_supported != NULL)
        {
            APIFree(diagnostic_parameter.eedid_diags.vid_modes_supported);
        }
    }

    EPGE_DBG(("ENGAPIDiagnosticsGetEDIDDiagnostics_Stub Exit"));
    return status;
}
#endif /* FEATURE_HDSUPPORT */


#ifdef FEATURE_NETFLIX_APP
SYSTEM_STATUS ENGAPIDiagnosticsGetNetflixDiagnostics_Stub(uint32_t msg_id,
                                                           uint8_t *pl,
                                                           uint32_t pl_sz,
                                                           IPCUtil_Message *msg)
{
    uint32_t msg_len     = 0u;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    STATUS api_status    = ERROR;
    DIAGNOSTICS_NETFLIX netflix_diagnostics;

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetNetflixDiagnostics_Stub"));

    memset((void *)&netflix_diagnostics, 0, sizeof(netflix_diagnostics));

    api_status = ENGAPIDiagnosticsGetNetflixDiagnostics(&netflix_diagnostics);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(DIAGNOSTICS_NETFLIX);

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeData(msg, (uint8_t*)&netflix_diagnostics,
                                    sizeof(DIAGNOSTICS_NETFLIX));

    EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetNetflixDiagnostics_Stub"));
    return status;
}
#endif /* FEATURE_NETFLIX_APP */

#ifdef FEATURE_DRM_SUPPORT
SYSTEM_STATUS ENGAPIDiagnosticsGetDRMActivationStatus_Stub(uint32_t msg_id,
                                                          uint8_t *pl,
                                                          uint32_t pl_sz,
                                                          IPCUtil_Message *msg)
{
    int             activation_status = 0;
    SYSTEM_STATUS   status= SERIALIZE_FAILURE;
    STATUS          api_status   = ERROR;
    uint32_t        msg_len = 0u;

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetDRMActivationStatus_Stub"));

    api_status = ENGAPIDiagnosticsGetDRMActivationStatus(&activation_status);

    msg_len += (uint32_t)IPCUtil_SizeofUint32();
    msg_len += (uint32_t)sizeof(int);

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeInt(msg, activation_status);

    EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetDRMActivationStatus_Stub status = %d",status));

    return status;
}

SYSTEM_STATUS ENGAPIDiagnosticsGetDRMReceptionData_Stub(uint32_t msg_id,
                                                          uint8_t *pl,
                                                          uint32_t pl_sz,
                                                          IPCUtil_Message *msg)
{
    uint32_t        type = 0 /* VGC_DSAM_ACTIVATION_TYPE_INVALID */;
    uint32_t        timedate = 0;
    SYSTEM_STATUS   status= SERIALIZE_FAILURE;
    STATUS          api_status   = ERROR;
    uint32_t        msg_len = 0u;

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetDRMReceptionData_Stub"));

    api_status = ENGAPIDiagnosticsGetDRMReceptionData(&type, &timedate);

    msg_len += (uint32_t)IPCUtil_SizeofUint32();
    msg_len += (uint32_t)IPCUtil_SizeofUint32();
    msg_len += (uint32_t)IPCUtil_SizeofUint32();

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeUint32(msg, type);
    status |= IPCUtil_SerializeUint32(msg, timedate);

    EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetDRMReceptionData_Stub status = %d",status));

    return status;
}

SYSTEM_STATUS ENGAPIDiagnosticsGetDRMDeviceID_Stub(uint32_t msg_id,
                                                          uint8_t *pl,
                                                          uint32_t pl_sz,
                                                          IPCUtil_Message *msg)
{
    UBYTE           device_id[VGDRM_DEVICE_ID_LENGTH] = {0};
    SYSTEM_STATUS   status= SERIALIZE_FAILURE;
    STATUS          api_status   = ERROR;
    uint32_t        msg_len = 0u;

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetDRMDeviceID_Stub"));

    api_status = ENGAPIDiagnosticsGetDRMDeviceID(device_id);

    msg_len += (uint32_t)IPCUtil_SizeofUint32();
    msg_len += VGDRM_DEVICE_ID_LENGTH;

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeData(msg, device_id, sizeof(device_id));

    EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetDRMDeviceID_Stub status = %d",status));

    return status;
}

SYSTEM_STATUS ENGAPIDiagnosticsGetDRMDomainId_Stub(uint32_t msg_id,
                                                          uint8_t *pl,
                                                          uint32_t pl_sz,
                                                          IPCUtil_Message *msg)
{
    UBYTE           domain_id[VGDRM_DOMAIN_ID_LENGTH] = {0};
    USHORT          domain_len = VGDRM_DOMAIN_ID_LENGTH;
    SYSTEM_STATUS   status= SERIALIZE_FAILURE;
    STATUS          api_status   = ERROR;
    uint32_t        msg_len = 0u;

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetDRMDeviceID_Stub"));

    api_status = ENGAPIDiagnosticsGetDRMDomainId(domain_id, &domain_len);

    msg_len += (uint32_t)IPCUtil_SizeofUint32();
    msg_len += VGDRM_DOMAIN_ID_LENGTH;

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeData(msg, domain_id, sizeof(domain_id));

    EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetDomainId_Stub status = %d",status));

    return status;
}

#endif /* FEATURE_DRM_SUPPORT */

#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
SYSTEM_STATUS ENGAPIDiagnosticsSetPreIntOTTAppCount_Stub(uint32_t msg_id,
                                                         uint8_t *pl,
                                                         uint32_t pl_sz,
                                                         IPCUtil_Message *msg)
{
    SYSTEM_STATUS           status = SERIALIZE_OK;
    STATUS                  api_status = ERROR;
    UBYTE                   ottapps_count = 0;

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsSetPreIntOTTAppCount_Stub"));

    pl = (uint8_t *)IPCUtil_DeserializeUint8(pl, &ottapps_count);

    api_status = ENGAPIDiagnosticsSetPreIntOTTAppCount(ottapps_count);

    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_EXIT_DBG(("ENGAPIDiagnosticsSetPreIntOTTAppCount_Stub status = %d", api_status));

    return status;
}

SYSTEM_STATUS ENGAPIDiagnosticsSetPreIntOTTAppInfo_Stub(uint32_t msg_id,
                                                        uint8_t *pl,
                                                        uint32_t pl_sz,
                                                        IPCUtil_Message *msg)
{
    SYSTEM_STATUS           status = SERIALIZE_OK;
    STATUS                  api_status = ERROR;
    UBYTE                   ottapp_index = 0;
    PREINTOTTAPPS_DIAG_INFO ottapp_diag_info = {{0}};

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsSetPreIntOTTAppInfo_Stub"));

    pl = (uint8_t *)IPCUtil_DeserializeUint8(pl, &ottapp_index);
    pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)&ottapp_diag_info, sizeof(PREINTOTTAPPS_DIAG_INFO));

    api_status = ENGAPIDiagnosticsSetPreIntOTTAppInfo(ottapp_index, &ottapp_diag_info);

    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_EXIT_DBG(("ENGAPIDiagnosticsSetPreIntOTTAppInfo_Stub status = %d", api_status));

    return status;
}

SYSTEM_STATUS ENGAPIDiagnosticsCheckOTTBundleCompatibility_Stub (uint32_t msg_id,
                                                          uint8_t *pl,
                                                          uint32_t pl_sz,
                                                          IPCUtil_Message *msg)
{
    SYSTEM_STATUS   status  = SERIALIZE_FAILURE;
    STATUS  api_status      = ERROR;
    uint32_t    msg_len     = 0u;
    BOOLEAN ottapplaunch_status   = 0;

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsCheckOTTBundleCompatibility_Stub"));

    api_status = ENGAPIDiagnosticsCheckOTTBundleCompatibility(&ottapplaunch_status);

    if(OK == api_status)
    {
        msg_len += IPCUtil_SizeofUint32();
        msg_len += IPCUtil_SizeofUint8();

        IPCUtil_AllocateMessage(msg,msg_len,0);

        status = IPCUtil_SerializeUint32(msg,api_status);
        status |= IPCUtil_SerializeUint8(msg,ottapplaunch_status);
    }
    else
    {
        EPGE_ERROR_DBG((" ENGAPIDiagnosticsCheckOTTBundleCompatibility_Stub Failed and api_status[%d]",api_status));
        status = APPENGRPC_FillReturnStatus(msg,api_status);
    }

    EPGE_EXIT_DBG(("ENGAPIDiagnosticsCheckOTTBundleCompatibility_Stub status = %d",status));
    return status;

}
#endif /* FEATURE_PRE_INTEGRATED_OTT_APPS */

