/******************************************************************************
*           Copyright (c) 2012       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :                                                      *
*  Task/Module Name    :  diagnostics Module                   				  *
*  File Name           :  diagnosticsclient.c                                 *
*  Author              :            									      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  										              *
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
#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiinit.h"
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apirtc.h"
#include "apigui.h"
#include "api_cmm.h"
#include "apimodem.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "apiipc.h"
#include "apidlddg.h"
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

#include "appengrpc.h"
#include "appengrpcclient.h"
#include "applistener.h"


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

STATUS ENGAPIDiagnosticsGetCADiagnostics(_out_ DIAGNOSTICS_CA* ca_diagnostics)
{
    IPCUtil_Message msg  = {0};
    uint32_t msg_len     = 0u;
    STATUS status        = ERROR;
    SYSTEM_STATUS stat   = SERIALIZE_FAILURE;
    UBYTE*              shm_data = NULL;
    UBYTE shm_key [APPENGRPC_SHARED_MEM_KEY_SIZE] = {0};
    ULONG unique_key = 0;

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetCADiagnostics"));

    if (NULL != ca_diagnostics)
    {
        APPENGRPC_GetUniqueSharedMemoryKey(&unique_key);
        APPENGRPC_SHARED_MEM_KEY_CREATE(shm_key, EPGE_RPC_FUNC_ID_GET_CA_DIAGNOSTICS, unique_key);
        shm_data = (UBYTE*)APPENGRPC_AllocSharedMemory(shm_key, (ULONG)sizeof(DIAGNOSTICS_CA));
        if (shm_data != NULL)
        {
            msg_len += sizeof(ULONG); /* shm_key */

            IPCUtil_AllocateMessage(&msg, msg_len, 0);

            stat = IPCUtil_SerializeData(&msg, (uint8_t *)&unique_key, sizeof(ULONG));

            if (stat == SERIALIZE_OK)
            {
                *msg.msg_id = EPGE_RPC_FUNC_ID_GET_CA_DIAGNOSTICS;

                status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

                if (OK == status)
                {
                    memcpy((uint8_t *)ca_diagnostics, (uint8_t *)shm_data, sizeof(DIAGNOSTICS_CA));
                }
            }
            else
            {
                EPGE_ERROR_DBG(("IPCUtil_SerializeData() failed with stat= %d", stat));
            }
            IPCUtil_FreeMessage(&msg);
            APPENGRPC_FreeSharedMemory(shm_key);
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIDiagnosticsGetCADiagnostics: Shared Memory Allocation Failed. size [%lu]", sizeof(DIAGNOSTICS_CA)));
        }
    }

    EPGE_EXIT_DBG((" ENGAPIDiagnosticsGetCADiagnostics"));
    return status;
}

STATUS ENGAPIDiagnosticsGetCaStbId(_out_ UBYTE* caStbId, _out_ ULONG* num_valid_bytes)
{
    IPCUtil_Message msg  = {0};
    uint32_t msg_out_len = 0;
    const uint8_t *args  = NULL;
    STATUS status        = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetCaStbId"));

    if ((NULL != caStbId) && (NULL != num_valid_bytes))
    {
        msg_out_len += CA_STB_MAX_DATA_LENGTH;
        msg_out_len += IPCUtil_SizeofUint32();

        IPCUtil_AllocateMessage(&msg, 0, msg_out_len);

        *msg.msg_id = EPGE_RPC_FUNC_ID_GET_CA_STB_ID;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args =  IPCUtil_DeSerializeData(args, (uint8_t*)caStbId,
                                            CA_STB_MAX_DATA_LENGTH);
            args =  IPCUtil_DeserializeUint32(args, (uint32_t*)num_valid_bytes);
        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_EXIT_DBG((" ENGAPIDiagnosticsGetCaStbId"));
    return status;
}

void ENGAPICreateAutoHwTestFileAndReboot(void)
{
    IPCUtil_Message msg  = {0};
    STATUS status        = ERROR;

    EPGE_ENTRY_DBG(("ENGAPICreateAutoHwTestFileAndReboot"));

    IPCUtil_AllocateMessage(&msg, 0, 0);
    *msg.msg_id = EPGE_RPC_FUNC_ID_INITIATE_HW_SELF_TEST;
    status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
    IPCUtil_FreeMessage(&msg);

    EPGE_EXIT_DBG(("ENGAPICreateAutoHwTestFileAndReboot"));
}

STATUS ENGAPIDiagnosticsGetHardwareDiagnostics(_out_ DIAGNOSTICS_HARDWARE* hardware_diagnostics)
{
    IPCUtil_Message msg  = {0};
    uint32_t msg_out_len = 0;
    const uint8_t *args  = NULL;
    STATUS status        = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetHardwareDiagnostics"));

    if (NULL != hardware_diagnostics)
    {
        msg_out_len += sizeof(DIAGNOSTICS_HARDWARE);

        IPCUtil_AllocateMessage(&msg, 0, msg_out_len);

        *msg.msg_id = EPGE_RPC_FUNC_ID_GET_HARDWARE_DIAGNOSTICS;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeSerializeData(args, (uint8_t*)hardware_diagnostics,
                                           sizeof(DIAGNOSTICS_HARDWARE));
        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_EXIT_DBG((" ENGAPIDiagnosticsGetHardwareDiagnostics"));
    return status;
}

STATUS ENGAPIDiagnosticsGetOriginalReleaseNumber(_out_ ULONG* releaseNum)
{
    IPCUtil_Message msg  = {0};
    const uint8_t *args  = NULL;
    uint32_t msg_out_len = 0;
    STATUS status        = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetOriginalReleaseNumber"));

    if (NULL != releaseNum)
    {
        msg_out_len = IPCUtil_SizeofUint32();

        IPCUtil_AllocateMessage(&msg, 0, msg_out_len);

        *msg.msg_id = EPGE_RPC_FUNC_ID_GET_ORIGINAL_RELEASE_NUMBER;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeUint32(args, (uint32_t*)releaseNum);
        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetOriginalReleaseNumber"));
    return status;
}

STATUS ENGAPIDiagnosticsGetTuningStatus (_in_ FRONTEND_TYPE front_end_type,_in_ DEVICE_NO tuner_id,
        _out_ TUNING_STATUS* tuning_status)
{
    uint32_t status     = ERROR;
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    IPCUtil_Message msg = {0};
    const uint8_t *args = NULL;
    uint32_t inLen    = 0u;
    uint32_t outLen    = 0u;

    if (NULL != tuning_status)
    {
        inLen += sizeof(FRONTEND_TYPE);
        inLen += sizeof(DEVICE_NO);
        outLen += sizeof(TUNING_STATUS);

        IPCUtil_AllocateMessage(&msg, inLen, outLen);
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_DIAGNOSTICS_GET_TUNINGSTATUS;

        stat = IPCUtil_SerializeData(&msg, (uint8_t *)&front_end_type, sizeof(FRONTEND_TYPE));
        stat |= IPCUtil_SerializeData(&msg, (uint8_t *)&tuner_id, sizeof(DEVICE_NO));
        if(stat == SERIALIZE_OK)
        {
            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

            if (OK == status)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeSerializeData(args, (uint8_t *)tuning_status, sizeof(TUNING_STATUS));
            }
        }

        IPCUtil_FreeMessage(&msg);
    }

    return status;
}

STATUS ENGAPIDiagnosticsGetFrontEndSignalInfo (_out_ TUNER_STATUS *tuner_stat,
                                               _out_ UBYTE *signal_strength,
                                               _out_ UBYTE *signal_margin,
                                               _out_ USHORT *cnr)

{
    uint32_t status     = ERROR;
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    IPCUtil_Message msg = {0};
    const uint8_t *args = NULL;
    uint32_t inLen      = 0u;
    uint32_t outLen     = 0u;

    if ((NULL != tuner_stat) && (NULL != signal_strength) &&
        (NULL != signal_margin) && (NULL != cnr))
    {
        outLen += sizeof(TUNER_STATUS);
        outLen += sizeof(UBYTE)*2;
        outLen += sizeof(USHORT);

        IPCUtil_AllocateMessage(&msg, inLen, outLen);
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_DIAGNOSTICS_GET_FRONTEND_SIGNAL_INFO;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeSerializeData(args, (uint8_t *)tuner_stat, sizeof(TUNER_STATUS));
            args = IPCUtil_DeSerializeData(args, (uint8_t *)signal_strength, sizeof(UBYTE));
            args = IPCUtil_DeSerializeData(args, (uint8_t *)signal_margin, sizeof(UBYTE));
            args = IPCUtil_DeSerializeData(args, (uint8_t *)cnr, sizeof(USHORT));
        }

        IPCUtil_FreeMessage(&msg);
    }

    return status;
}

STATUS ENGAPIDiagnosticsGetSTBProperty(_in_ int stb_property,_out_ UBYTE *data,_out_ ULONG *length)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t msg_len    = 0u;
    uint32_t out_len    = 0u;
    const uint8_t *args = NULL;
    uint32_t status     = ERROR;

    EPGE_DBG(("ENGAPIDiagnosticsGetSTBProperty"));

    if ((NULL != data) && (NULL != length))
    {
        msg_len += IPCUtil_SizeofInt32();

        out_len += MAX_STB_PROP_DATA_LENGTH;
        out_len += sizeof(ULONG);

        EPGE_DBG(("ENGAPIDiagnosticsGetSTBProperty: msg_len=%d, out_len=%d", msg_len, out_len));

        IPCUtil_AllocateMessage(&msg, msg_len, out_len);

        stat = IPCUtil_SerializeInt32(&msg, stb_property);
        EPGE_DBG(("IPCUtil_SerializeInt32: done"));
        if(stat == SERIALIZE_OK)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_STB_PROPERTY;

            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
            EPGE_DBG(("APPENGRPCCLIENT_SendMsgToServer: done"));

            if (OK == status)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeSerializeData(args, data, MAX_STB_PROP_DATA_LENGTH);
                args = IPCUtil_DeserializeUint32(args, (uint32_t *)length);
                EPGE_DBG(("ENGAPIDiagnosticsGetSTBProperty: length=%d", *length));
            }
        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_DBG(("ENGAPIDiagnosticsGetSTBProperty Exit"));
    return status;
}

STATUS ENGAPIDiagnosticsGetSoftwareDiagnostics(_out_ DIAGNOSTICS_SOFTWARE* software_diagnostics,
                                                               _in_ DIAGNOSTICS_COMPONENT_TYPE component_id )
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t msg_len    = 0u;
    uint32_t out_len    = 0u;
    const uint8_t *args = NULL;
    uint32_t status     = ERROR;

    EPGE_DBG(("ENGAPIDiagnosticsGetSoftwareDiagnostics"));

    if (NULL != software_diagnostics)
    {
        msg_len += IPCUtil_SizeofUint32();
        out_len += sizeof(DIAGNOSTICS_SOFTWARE);

        EPGE_DBG(("ENGAPIDiagnosticsGetSoftwareDiagnostics: msg_len=%d, out_len=%d", msg_len, out_len));

        IPCUtil_AllocateMessage(&msg, msg_len, out_len);

        stat = IPCUtil_SerializeUint32(&msg, component_id);
        if(stat == SERIALIZE_OK)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_SOFTWARE_DIAGNOSTICS;

            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

            if (OK == status)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeSerializeData(args, (uint8_t *)software_diagnostics, sizeof(DIAGNOSTICS_SOFTWARE));
            }
        }
        IPCUtil_FreeMessage(&msg);
    }

    EPGE_DBG(("ENGAPIDiagnosticsGetSoftwareDiagnostics Exit"));
    return status;
}

STATUS ENGAPIDiagnosticsGetDriverDiagnostics(_out_ DIAGNOSTICS_DRIVER* driver_diagnostics)
{
    IPCUtil_Message msg = {0};
    uint32_t out_len    = 0u;
    const uint8_t *args = NULL;
    uint32_t status     = ERROR;

    EPGE_DBG(("ENGAPIDiagnosticsGetDriverDiagnostics"));

    if (NULL != driver_diagnostics)
    {
        out_len += sizeof(DIAGNOSTICS_DRIVER);

        EPGE_DBG(("ENGAPIDiagnosticsGetDriverDiagnostics: out_len=%d", out_len));

        IPCUtil_AllocateMessage(&msg, 0, out_len);
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_DRIVER_DIAGNOSTICS;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeSerializeData(args, (uint8_t *)driver_diagnostics, sizeof(DIAGNOSTICS_DRIVER));
        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_DBG(("ENGAPIDiagnosticsGetDriverDiagnostics Exit"));
    return status;
}

STATUS ENGAPIDiagnosticsGetCaChipId(_out_ UBYTE* ca_chip_id,_out_ ULONG* number_of_valid_bytes)
{
    IPCUtil_Message msg = {0};
    uint32_t out_len    = 0u;
    const uint8_t *args = NULL;
    uint32_t status     = ERROR;

    EPGE_DBG(("ENGAPIDiagnosticsGetCaChipId"));

    if ((NULL != ca_chip_id) || (NULL != number_of_valid_bytes))
    {
        out_len += CA_STB_MAX_DATA_LENGTH;
        out_len += sizeof(ULONG);

        EPGE_DBG(("ENGAPIDiagnosticsGetCaChipId: out_len=%d", out_len));

        IPCUtil_AllocateMessage(&msg, 0, out_len);
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_CA_CHIP_ID;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeSerializeData(args, ca_chip_id, CA_STB_MAX_DATA_LENGTH);
            args = IPCUtil_DeserializeUint32(args, (uint32_t *)number_of_valid_bytes);
            EPGE_DBG(("ENGAPIDiagnosticsGetCaChipId: number_of_valid_bytes=%d", *number_of_valid_bytes));
        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_DBG(("ENGAPIDiagnosticsGetCaChipId Exit"));
    return status;
}

STATUS ENGAPIDiagnosticsGetTableVersion(_in_ SUB_TABLE_TYPE table_type, LOCATOR *evt_loc, _out_ UBYTE* version_number)
{
    STATUS status       = ERROR;
    SYSTEM_STATUS   stat    = SERIALIZE_FAILURE;
    uint32_t msg_len    = 0u;
    uint32_t out_len    = 0u;
    const uint8_t *args     = NULL;
    IPCUtil_Message msg = {0};

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetTableVersion"));

    if (version_number != NULL)
    {
        msg_len += IPCUtil_SizeofUint16();
        out_len += sizeof(UBYTE);

        IPCUtil_AllocateMessage(&msg, msg_len, out_len);

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_DIAGNOSTICS_GET_TABLEVERSION;

        EPGE_DBG(("ENGAPIDiagnosticsGetTableVersion table_type[%d]",
                                           table_type));

        stat = IPCUtil_SerializeUint16(&msg, table_type);

        if (SERIALIZE_OK == stat)
        {
            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

            if (OK == status)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeserializeUint8(args, (uint8_t *)version_number);
                EPGE_DBG(("ENGAPIDiagnosticsGetTableVersion: version_number[%d]", *version_number));
            }
            else
            {
                EPGE_ERROR_DBG(("ENGAPIDiagnosticsGetTableVersion: IPC SendSyncMse Failed status[%d]", status));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIDiagnosticsGetTableVersion:SERIALIZE_Failed value[%d]", stat));
        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_EXIT_DBG((" ENGAPIDiagnosticsGetTableVersion status = %d",status));

    return status;
}

STATUS ENGAPIDiagnosticsGetSoftwareDownloadDiagnostics(_out_ DIAGNOSTICS_SOFTWARE_DOWNLOAD* download_diagnostics, _in_ UBYTE downloadSoftwareID)
{
    uint32_t status     = ERROR;
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    IPCUtil_Message msg = {0};
    const uint8_t *args = NULL;
    uint32_t inLen    = 0u;
    uint32_t outLen    = 0u;

    if (NULL != download_diagnostics)
    {
        inLen += IPCUtil_SizeofUint8();
        outLen += sizeof(DIAGNOSTICS_SOFTWARE_DOWNLOAD);

        IPCUtil_AllocateMessage(&msg, inLen, outLen);
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_SW_DOWNLOAD_DIAG;
        stat = IPCUtil_SerializeUint8(&msg, downloadSoftwareID);

        if(stat == SERIALIZE_OK)
        {
            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

            if (OK == status)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeSerializeData(args, (uint8_t *)download_diagnostics, sizeof(DIAGNOSTICS_SOFTWARE_DOWNLOAD));
            }
        }

        IPCUtil_FreeMessage(&msg);
    }

    return status;

}

#ifdef FEATURE_HDSUPPORT
STATUS
    ENGAPIDiagnosticsGetEDIDDiagnostics(_out_ DIAGNOSTIC_PARAMETER* diagnostic_parameter)
    {
        IPCUtil_Message msg = {0};
        uint32_t out_len    = 0u;
        const uint8_t *args = NULL;
        uint32_t status     = ERROR;

        EPGE_DBG(("ENGAPIDiagnosticsGetEDIDDiagnostics"));

        if (NULL != diagnostic_parameter)
        {
            out_len += EEDID_SERIAL_NUMBER_SIZE;
            out_len += EEDID_NAME_SIZE;
            out_len += EEDID_MANUFACTURER_SIZE;
            out_len += sizeof(HDCP_STATUS);
            out_len += sizeof(HDCP_VERSION);
            out_len += sizeof(VIDEO_MODES_SUPPORTED);
            out_len += sizeof(VIDEO_COLOR_DEPTH);
            out_len += sizeof(VIDEO_PIXEL_FORMAT);
            out_len += sizeof(STATUS);
            out_len += sizeof(int);
            out_len += sizeof(UBYTE);
            out_len += sizeof(UBYTE);

            EPGE_DBG(("ENGAPIDiagnosticsGetEDIDDiagnostics: out_len=%d", out_len));

            IPCUtil_AllocateMessage(&msg, 0, out_len);
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_EDID_DIAGNOSTICS;
            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

            if (OK == status)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeSerializeData(args, (uint8_t *)diagnostic_parameter->eedid_diags.model, EEDID_SERIAL_NUMBER_SIZE);
                args = IPCUtil_DeSerializeData(args, (uint8_t *)diagnostic_parameter->eedid_diags.name, EEDID_NAME_SIZE);
                args = IPCUtil_DeSerializeData(args, (uint8_t *)diagnostic_parameter->eedid_diags.manufacturer, EEDID_MANUFACTURER_SIZE);
                args = IPCUtil_DeserializeInt32(args, (uint8_t *)&(diagnostic_parameter->eedid_diags.hdcp_status));
                args = IPCUtil_DeserializeInt32(args, (uint8_t *)&(diagnostic_parameter->eedid_diags.hdcp_version));
                args = IPCUtil_DeSerializeData(args, (uint8_t *)diagnostic_parameter->eedid_diags.vid_modes_supported, sizeof(VIDEO_MODES_SUPPORTED));
                args = IPCUtil_DeserializeInt32(args, (uint8_t *)&(diagnostic_parameter->eedid_diags.color_depth));
                args = IPCUtil_DeserializeInt32(args, (uint8_t *)&(diagnostic_parameter->eedid_diags.pixel_format));
                args = IPCUtil_DeserializeUint16(args, (uint8_t *)&(diagnostic_parameter->eedid_diags.hdmi_coonection_status));
                args = IPCUtil_DeserializeInt32(args, (uint8_t *)&(diagnostic_parameter->eedid_diags.hdmiVersion));
                args = IPCUtil_DeserializeUint8(args, (uint8_t *)&(diagnostic_parameter->eedid_diags.max_horiz_image_size));
                args = IPCUtil_DeserializeUint8(args, (uint8_t *)&(diagnostic_parameter->eedid_diags.max_vert_image_size));
            }

            IPCUtil_FreeMessage(&msg);
        }

        EPGE_DBG(("ENGAPIDiagnosticsGetEDIDDiagnostics Exit"));
        return status;

    }
#endif


#ifdef FEATURE_NETFLIX_APP
STATUS ENGAPIDiagnosticsGetNetflixDiagnostics(_out_ DIAGNOSTICS_NETFLIX *netflix_diagnostics)
{
    IPCUtil_Message msg;
    uint32_t msg_out_len = 0;
    const uint8_t *args  = NULL;
    STATUS status        = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetNetflixDiagnostics Entry"));

    memset((void *)&msg, 0, sizeof(msg));

    if (NULL != netflix_diagnostics)
    {
        msg_out_len += sizeof(DIAGNOSTICS_NETFLIX);

        IPCUtil_AllocateMessage(&msg, 0, msg_out_len);

        *msg.msg_id = EPGE_RPC_FUNC_ID_NETFLIX_GET_DIAG;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeSerializeData(args, (uint8_t*)netflix_diagnostics,
                                           sizeof(DIAGNOSTICS_NETFLIX));
        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetNetflixDiagnostics Exit"));
    return status;
}
#endif /* FEATURE_NETFLIX_APP */

#ifdef FEATURE_DRM_SUPPORT
STATUS ENGAPIDiagnosticsGetDRMActivationStatus(_out_ int* activation_status)
{
    IPCUtil_Message     msg = {0};
    STATUS              status = ERROR;
    uint32_t            out_len    = 0u;
    const uint8_t       *args = NULL;

    EPGE_DBG(("ENGAPIDiagnosticsGetDRMActivationStatus"));

    if (NULL != activation_status)
    {
        out_len += (uint32_t)sizeof(int);
        IPCUtil_AllocateMessage(&msg, 0, out_len);
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_DRM_ACTIVATION_STATUS;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeInt32(args, activation_status);
        }
        IPCUtil_FreeMessage(&msg);
    }
    EPGE_DBG(("ENGAPIDiagnosticsGetDRMActivationStatus Exit"));
    return status;
}

STATUS ENGAPIDiagnosticsGetDRMReceptionData(_out_ unsigned int* reception_type, _out_ unsigned int* reception_timedate)
{
    IPCUtil_Message     msg = {0};
    STATUS              status = ERROR;
    uint32_t            out_len    = 0u;
    const uint8_t       *args = NULL;

    EPGE_DBG(("ENGAPIDiagnosticsGetDRMReceptionData"));

    if ((NULL != reception_type) && (NULL != reception_timedate))
    {
        out_len += (uint32_t)sizeof(unsigned int);
        out_len += (uint32_t)sizeof(unsigned int);
        IPCUtil_AllocateMessage(&msg, 0, out_len);
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_DRM_RECEPTION_DATA;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeInt32(args, (int *)reception_type);
            args = IPCUtil_DeserializeInt32(args, (int *)reception_timedate);
        }
        IPCUtil_FreeMessage(&msg);
    }
    EPGE_DBG(("ENGAPIDiagnosticsGetDRMReceptionData Exit"));
    return status;
}

STATUS ENGAPIDiagnosticsGetDRMDeviceID(_out_ UBYTE* device_id)
{
    IPCUtil_Message     msg = {0};
    STATUS              status = ERROR;
    uint32_t            out_len    = 0u;
    uint16_t            device_id_str_len = VGDRM_DEVICE_ID_LENGTH;
    const uint8_t       *args = NULL;

    EPGE_DBG(("ENGAPIDiagnosticsGetDRMDeviceID"));

    if (NULL != device_id)
    {
        out_len += device_id_str_len;
        IPCUtil_AllocateMessage(&msg, 0, out_len);
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_DRM_DEVICE_ID;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeSerializeData(args, device_id, device_id_str_len);
        }
        IPCUtil_FreeMessage(&msg);
    }
    EPGE_DBG(("ENGAPIDiagnosticsGetDRMDeviceID Exit"));
    return status;
}

STATUS ENGAPIDiagnosticsGetDRMDomainId(_out_ UBYTE *domain_id, _in_out_ USHORT *domain_id_len)
{
    IPCUtil_Message     msg = {0};
    STATUS              status = ERROR;
    uint32_t            out_len    = 0u;
    uint16_t            domain_id_str_len = VGDRM_DOMAIN_ID_LENGTH;
    const uint8_t       *args = NULL;

    EPGE_DBG(("ENGAPIDiagnosticsGetDRMDomainId"));

    if ((NULL != domain_id) && (NULL != domain_id_len))
    {
        out_len += domain_id_str_len;
        IPCUtil_AllocateMessage(&msg, 0, out_len);
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_DRM_DOMAIN_ID;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeSerializeData(args, domain_id, domain_id_str_len);
            *domain_id_len = domain_id_str_len;
        }
        IPCUtil_FreeMessage(&msg);
    }
    EPGE_DBG(("ENGAPIDiagnosticsGetDRMDomainId Exit"));
    return status;
}

#endif /* FEATURE_DRM_SUPPORT */

#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
STATUS ENGAPIDiagnosticsSetPreIntOTTAppCount(_in_ UBYTE ottapps_count)
{
    SYSTEM_STATUS status  = SERIALIZE_FAILURE;
    IPCUtil_Message msg   = {0};
    uint32_t msg_len      = 0u;
    STATUS ret_status     = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsSetPreIntOTTAppCount"));

    msg_len += IPCUtil_SizeofUint8();
    IPCUtil_AllocateMessage(&msg, msg_len, 0);

    status = IPCUtil_SerializeUint8(&msg, ottapps_count);
    if (SERIALIZE_OK == status)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_PREINTOTTAPP_SET_APP_COUNT;

        ret_status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        if (OK != ret_status)
        {
            EPGE_ERROR_DBG(("APPENGRPCCLIENT_SendMsgToServer() Failed with status = %d", ret_status));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("IPCUtil_SerializeUint8() Failed with status = %d", status));
    }

    IPCUtil_FreeMessage(&msg);
    EPGE_EXIT_DBG(("ENGAPIDiagnosticsSetPreIntOTTAppCount"));
    return ret_status;
}

STATUS ENGAPIDiagnosticsSetPreIntOTTAppInfo(_in_ UBYTE ottapp_index,
                                            _in_ const PREINTOTTAPPS_DIAG_INFO *const p_ottapp_diag_info)
{
    SYSTEM_STATUS status  = SERIALIZE_FAILURE;
    IPCUtil_Message msg   = {0};
    uint32_t msg_len      = 0u;
    STATUS ret_status     = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsSetPreIntOTTAppInfo"));

    if (NULL != p_ottapp_diag_info)
    {
        msg_len += IPCUtil_SizeofUint8();
        msg_len += sizeof(PREINTOTTAPPS_DIAG_INFO);
        IPCUtil_AllocateMessage(&msg, msg_len, 0);

        status = IPCUtil_SerializeUint8(&msg, ottapp_index);
        status |= IPCUtil_SerializeData(&msg, (uint8_t *)p_ottapp_diag_info, sizeof(PREINTOTTAPPS_DIAG_INFO));
        if (SERIALIZE_OK == status)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_PREINTOTTAPP_SET_APP_INFO;
            ret_status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
            if (OK != ret_status)
            {
                EPGE_ERROR_DBG(("APPENGRPCCLIENT_SendMsgToServer() Failed with status = %d", ret_status));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("IPCUtil Serialize Failed with status = %d", status));
        }

        IPCUtil_FreeMessage(&msg);
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIDiagnosticsSetPreIntOTTAppInfo: Invalid Input Paramter"));
    }

    EPGE_EXIT_DBG(("ENGAPIDiagnosticsSetPreIntOTTAppInfo"));
    return ret_status;
}

STATUS ENGAPIDiagnosticsCheckOTTBundleCompatibility(_out_ BOOLEAN *ottapplaunch_status)
{
    uint32_t    status      = ERROR;
    IPCUtil_Message msg     = {0};
    uint32_t    out_len     = 0u;
    const uint8_t   *args   = NULL;

    EPGE_DBG(("ENGAPIDiagnosticsCheckOTTBundleCompatibility"));

    if(NULL != ottapplaunch_status)
    {
        out_len += IPCUtil_SizeofUint8();
        IPCUtil_AllocateMessage(&msg, 0, out_len);
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_CHECK_OTT_APP_COMPATIBILITY;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC,&msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeUint8(args,ottapplaunch_status);
        }
        IPCUtil_FreeMessage(&msg);
    }

    return status;
}
#endif /* FEATURE_PRE_INTEGRATED_OTT_APPS */

