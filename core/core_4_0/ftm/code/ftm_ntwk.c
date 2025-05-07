/******************************************************************************
*  Copyright (c) 2005 - 2006  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*******************************************************************************
*
*  Project Name        :  Sky Mexico
*  Task/Module Name    :  FTM
*  File Name           :  ftm_ntwk.c
*  Author              :  Franklin Suvi Jesudhas
*  Originated          :
*
*  Description         :  Handles transponder change requests
*******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.0  $$Author:   fjesudha  $$Date:   May 20 2014 10:50:00  $
*
******************************************************************************/

#include <string.h>
#include "type.h"
#include "apitype.h"
#include "ucos.h"
#include "apiftm.h"
#include "hditype.h"
#include "hdievent.h"
#include "apisvm.h"
#include "ftmevent.h"
#include "ftm.h"
#include "ftm_int.h"

/******************************************************************************
                              Local Constants
******************************************************************************/
#define FTM_NAK_BUSY_TIME_UNITS     (250)
#define FTM_NAK_BUSY_LOCKED_BIT     (0x40)
#define FTM_NAK_BUSY_CMD_MASK       (0x3F)

/* Increments that frequency is transmitted in ftm network packets */
#define FTM_FREQUENCY_INCREMENTS         (62500UL)

/******************************************************************************
                              Local Variables
******************************************************************************/

static UBYTE f_ftm_FCP_packet[FCP_PACKET_LEN];

/******************************************************************************
                              Global Functions
******************************************************************************/

/******************************************************************************
 *  Function Name : ftm_ntwk_CheckAddrMatchesSentAddr
 *  Description   : Check the tx address matches the rx address
 *
 *  Arguments In  : p_message       The uc recvd message
 *
 *  Returns       : TRUE
 *                  FALSE
 *****************************************************************************/
BOOLEAN ftm_ntwk_CheckAddrMatchesSentAddr(const UBYTE *p_message)
{
    const UBYTE *tx_header = f_ftm_FCP_packet;
    const UBYTE *rx_header = p_message + FUP_UC_HEADER_LEN;

    return rx_header[FCP_PACKET_HEADER_DEST_ADDR_OFFSET] ==
           tx_header[FCP_PACKET_HEADER_SRC_ADDR_OFFSET];
}

/******************************************************************************
 *  Function Name : ftm_ntwk_Registration
 *  Description   : Construct and send tuner registration packet
 *
 *  Arguments In  : ftm_tuner_address   Current address of tuner to register
 *                  local_tuner_id      Local tuner id to register with FTM
                    stb_token           STB token
 *
 *  Returns       : FTM_STATUS_OK
 *                  FTM_STATUS_HDI_ERROR
 *                  FTM_STATUS_BAD_PARAMETER
 *****************************************************************************/
FTM_STATUS ftm_ntwk_Registration(UBYTE ftm_tuner_address,
                                 UBYTE local_tuner_id,
                                 ULONG stb_token)
{
    FTM_STATUS ftm_status = FTM_STATUS_OK;
    UBYTE *header = f_ftm_FCP_packet;
    UBYTE *data = header + FCP_PACKET_HEADER_SIZE;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_ntwk_Registration():",
        " -->"));

    FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,  "ftm_ntwk_Registration(): ",
        "FTMTunerAddress = %08x, Token = %08x, LocalTunerId = %08x",
        ftm_tuner_address,  stb_token, local_tuner_id));

    header[FCP_PACKET_HEADER_CMD_OFFSET] = FCP_CMD_REGISTRATION;
    header[FCP_PACKET_HEADER_SRC_ADDR_OFFSET] = ftm_tuner_address;
    header[FCP_PACKET_HEADER_DEST_ADDR_OFFSET] = FTM_ADDR;
    header[FCP_PACKET_HEADER_SIZE_OFFSET] = FCP_CMD_REGISTRATION_PACKET_DATA_SIZE;
    header[FCP_PACKET_HEADER_HDR_CRC_OFFSET] = FTM_UNCALCULATED_CRC;

    data[0] = (UBYTE)(stb_token >> 24);
    data[1] = (UBYTE)(stb_token >> 16);
    data[2] = (UBYTE)(stb_token >>  8);
    data[3] = (UBYTE)(stb_token);
    data[4] = local_tuner_id;
    data[5] = FTM_UNCALCULATED_CRC;

    ftm_status = ftm_uc_SendNetworkMessage(f_ftm_FCP_packet,
                                     FCP_PACKET_HEADER_SIZE +
                                     FCP_CMD_REGISTRATION_PACKET_DATA_SIZE);

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_ntwk_Registration():",
        " <-- %08x", ftm_status));

    return ftm_status;
}

/******************************************************************************
 *  Function Name : ftm_ntwk_RegistrationResponse
 *  Description   : Process response message from FTM network for result of
 *                : "registration" command.
 *
 *  Arguments In  : p_packet            Pointer to the received FTM
 *                                      Communication Protocol message.
 *                  p_request_token     Pointer to return STB token
 *                  p_channel_frequency Pointer to return FTM Freq
 *                  p_tuner_id          Pointer to return tuner id
 *                  p_tuner_address     Pointer to return tuner address
 *
 *  Returns       : FTM_STATUS_OK
 *                  FTM_STATUS_BAD_PARAMETER
 *****************************************************************************/
FTM_STATUS ftm_ntwk_RegistrationResponse(UBYTE *p_packet,
                                         ULONG *p_request_token,
                                         ULONG *p_channel_frequency,
                                         UBYTE *p_tuner_id,
                                         UBYTE *p_tuner_address)
{
    FTM_STATUS ftm_status = FTM_STATUS_BAD_PARAMETER;
    UBYTE status = 0;
    UBYTE *data = NULL;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "ftm_ntwk_RegistrationResponse():", " -->"));

    if (NULL != p_packet)
    {
        status = p_packet[FCP_PACKET_HEADER_CMD_OFFSET] & FCP_CMD_MASK;

        /* Three possible responses to a registration request */
        if  ( (FCP_CMD_REGISTRATION == status) ||
              (FCP_ST_NO_MORE_ADDR  == status) ||
              (FCP_ST_FAILURE       == status) )
        {
            data = &p_packet[FCP_PACKET_HEADER_SIZE];
            *p_tuner_address = data[0] & FCP_TUNER_ADDR_MASK;

#if defined(FTM_RID_BYTE_SWAP_PROBLEM_FIX)
            /* ARDM - Temporary fix for driver issue CQ105265 */
            *p_request_token = ((ULONG)data[4] << 24) |
                               ((ULONG)data[3] << 16) |
                               ((ULONG)data[2] <<  8) |
                                (ULONG)data[1];
#else /*!FTM_RID_BYTE_SWAP_PROBLEM_FIX*/
            *p_request_token = ((ULONG)data[1] << 24) |
                               ((ULONG)data[2] << 16) |
                               ((ULONG)data[3] <<  8) |
                                (ULONG)data[4];
#endif /*FTM_RID_BYTE_SWAP_PROBLEM_FIX*/
            *p_tuner_id = data[5] & FCP_TUNER_ID_MASK;
            *p_channel_frequency = (data[6] << 8) |
                                    data[7];
            *p_channel_frequency *= FTM_FREQUENCY_INCREMENTS;
            ftm_status = FTM_STATUS_OK;
        }
        else
        {
            FTM_LOG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                "ftm_ntwk_RegistrationResponse():", " Unrecognised command 0x%08x", status));
        }
    }
    else
    {
        FTM_LOG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
            "ftm_ntwk_RegistrationResponse():", " p_packet is NULL"));
    }

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_ntwk_RegistrationResponse():",
        " <-- %08x(%08x, %08x, %08x, %08x)", ftm_status, *p_request_token,
        *p_channel_frequency, *p_tuner_id, *p_tuner_address));

    return ftm_status;
}

/******************************************************************************
 *  Function Name : ftm_ntwk_ExTuning
 *  Description   : Construct and send transponder request packet
 *
 *  Arguments In  : ftm_tuner_address   FTM assigned address of tuner
 *                  ptc                 Pointer to transponder configuration
 *
 *  Returns       : FTM_STATUS_OK
 *                  FTM_STATUS_HDI_ERROR
 *                  FTM_STATUS_BAD_PARAMETER
 *****************************************************************************/
FTM_STATUS ftm_ntwk_ExTuning(UBYTE ftm_tuner_address,
                             FTM_TRANSPONDER_CONFIG *ptc)
{
    FTM_STATUS ftm_status = FTM_STATUS_BAD_PARAMETER;
    UBYTE *header = f_ftm_FCP_packet;
    UBYTE *data = header + FCP_PACKET_HEADER_SIZE;
    ULONG signal_frequency = 0;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_ntwk_ExTuning():",
        " --> (%08x,%08x)", ftm_tuner_address, ptc));

    FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,  "ftm_ntwk_ExTuning(): ",
        "FTMTunerAddress = %08x, PortId = %08x, Polarisation = %08x, Frequency = %08x",
        ftm_tuner_address,  ptc->port_id, ptc->polarisation, ptc->signal_frequency));

    if (NULL != ptc)
    {
        header[FCP_PACKET_HEADER_CMD_OFFSET] = FCP_CMD_EXT_TUNING;
        header[FCP_PACKET_HEADER_SRC_ADDR_OFFSET] = ftm_tuner_address;
        header[FCP_PACKET_HEADER_DEST_ADDR_OFFSET] = FTM_ADDR;
        header[FCP_PACKET_HEADER_SIZE_OFFSET] = FCP_CMD_EXT_TUNING_PACKET_DATA_SIZE;
        header[FCP_PACKET_HEADER_HDR_CRC_OFFSET] = FTM_UNCALCULATED_CRC;

        data[0] = ptc->port_id & FCP_ETR_PORT_MASK;
        /* 13V polarisation bit is unset, 18V if set */
        switch (ptc->polarisation)
        {
            case LHCP:
            case DVB_POLARISATION_H:
                data[0] |= FCP_ETR_POLARISATION_BIT;
                break;

            case RHCP:
            case DVB_POLARISATION_V:
            default:
                break;
        }

        if (TRUE == ptc->tone_control)
        {
            data[0] |= FCP_ETR_TONE_CONTROL_BIT;
        }

        /* Signal frequency in 10Hz units */
        signal_frequency = (ptc->signal_frequency) / FTM_FREQUENCY_INCREMENTS;
        data[1] = (UBYTE)(signal_frequency >> 8);
        data[2] = (UBYTE)signal_frequency;
        data[3] = FTM_UNCALCULATED_CRC;

        ftm_status = ftm_uc_SendNetworkMessage(f_ftm_FCP_packet,
                                     FCP_PACKET_HEADER_SIZE +
                                     FCP_CMD_EXT_TUNING_PACKET_DATA_SIZE);
    }
    else
    {
        FTM_LOG((CORE_SEVERITY_FATAL, INS_FILE_LINE,  "ftm_ntwk_ExTuning():",
            " ptc is NULL"));
    }

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_ntwk_ExTuning():",
        " <-- %08x", ftm_status));

    return ftm_status;
}

/******************************************************************************
 *  Function Name : ftm_ntwk_ExTuningResponse
 *  Description   : Process re-register response message from FTM network.
 *
 *  Arguments In  : p_packet        Pointer to the received FTM Communication
 *                                  Protocol message.
 *                  p_tuner_address Pointer to return tuner address.
 *
 *  Returns       : FTM_STATUS_OK
 *                  FTM_STATUS_BAD_PARAMETER
 *****************************************************************************/
FTM_STATUS ftm_ntwk_ExTuningResponse(UBYTE *p_packet, UBYTE *p_tuner_address)
{
    FTM_STATUS ftm_status = FTM_STATUS_BAD_PARAMETER;
    UBYTE cmd = FCP_CMD_EXT_TUNING;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_ntwk_ExTuningResponse():", " -->"));

    if (NULL != p_packet)
    {
        cmd = p_packet[FCP_PACKET_HEADER_CMD_OFFSET] & FCP_CMD_MASK;
        /* If the cmd has been returned, then request was successful */
        if ((cmd == FCP_CMD_EXT_TUNING) || (cmd == FCP_ST_RE_REGISTER))
        {
            ftm_status = FTM_STATUS_OK;
            *p_tuner_address = p_packet[FCP_PACKET_HEADER_DEST_ADDR_OFFSET] &
                                       FCP_TUNER_ADDR_MASK;
        }
        else
        {
            FTM_LOG((CORE_SEVERITY_WARNING, INS_FILE_LINE,  "ftm_ntwk_ExTuningResponse():",
                " Unrecognised command 0x%08x", cmd));
        }
    }
    else
    {
        FTM_LOG((CORE_SEVERITY_FATAL, INS_FILE_LINE,  "ftm_ntwk_ExTuningResponse():",
            "p_packet is NULL"));
    }

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_ntwk_ExTuningResponse():",
        " <-- %08x(%08x)", ftm_status, *p_tuner_address));

    return ftm_status;
}


/******************************************************************************
 *  Function Name : ftm_ntwk_Version
 *  Description   : Construct and send ftm version request
 *
 *  Arguments In  : ftm_tuner_address   Address of tuner making request
 *
 *  Returns       : FTM_STATUS_OK
 *                  FTM_STATUS_HDI_ERROR
 *                  FTM_STATUS_BAD_PARAMETER
 *****************************************************************************/
FTM_STATUS ftm_ntwk_Version(UBYTE ftm_tuner_address)
{
    FTM_STATUS ftm_status = FTM_STATUS_OK;
    UBYTE *header = f_ftm_FCP_packet;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_ntwk_Version():",
        " -->"));
    FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,  "ftm_ntwk_Version(): ",
        "FTMTunerAddress = %08x", ftm_tuner_address));

    header[FCP_PACKET_HEADER_CMD_OFFSET] = FCP_CMD_VERSION;
    header[FCP_PACKET_HEADER_SRC_ADDR_OFFSET] = ftm_tuner_address;
    header[FCP_PACKET_HEADER_DEST_ADDR_OFFSET] = FTM_ADDR;
    header[FCP_PACKET_HEADER_SIZE_OFFSET] = FCP_CMD_VERSION_DATA_SIZE;
    header[FCP_PACKET_HEADER_HDR_CRC_OFFSET] = FTM_UNCALCULATED_CRC;

    ftm_status = ftm_uc_SendNetworkMessage(f_ftm_FCP_packet,
                                           FCP_PACKET_HEADER_SIZE);

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_ntwk_Version():", " <-- %08x", ftm_status));

    return ftm_status;
}

/******************************************************************************
 *  Function Name : ftm_ntwk_VersionResponse
 *  Description   : Process version response message from FTM network.
 *
 *  Arguments In  : p_packet        Pointer to the received FTM Communication
 *                                  Protocol message.
 *                  p_version_info  Pointer to return version info.
 *
 *  Returns       : FTM_STATUS_OK
 *                  FTM_STATUS_BAD_PARAMETER
 *****************************************************************************/
FTM_STATUS ftm_ntwk_VersionResponse(UBYTE *p_packet,
                                    FTM_VERSION_INFO *p_version_info)
{
    FTM_STATUS ftm_status = FTM_STATUS_BAD_PARAMETER;
    UBYTE *data = NULL;
    UBYTE cmd = FCP_CMD_VERSION;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_ntwk_VersionResponse():",
        " -->"));

    if (NULL != p_packet)
    {
        cmd = p_packet[FCP_PACKET_HEADER_CMD_OFFSET] & FCP_CMD_MASK;
        /* If the cmd has been returned, then request was successful */
        if (cmd == FCP_CMD_VERSION)
        {
            ftm_status = FTM_STATUS_OK;

            data = &p_packet[FCP_PACKET_HEADER_SIZE];

            p_version_info->channels_supported = data[0] &
                                            FTM_VERSION_CHANNELS_SUPPORTED_MASK;

            p_version_info->software_image = data[1];

            p_version_info->firmware_image_1 = ((ULONG)data[2] << 24) |
                                               ((ULONG)data[3] << 16) |
                                               ((ULONG)data[4] <<  8) |
                                                (ULONG)data[5];

            p_version_info->firmware_image_2 = ((ULONG)data[6] << 24) |
                                               ((ULONG)data[7] << 16) |
                                               ((ULONG)data[8] <<  8) |
                                                (ULONG)data[9];

            p_version_info->rtl_image = ((ULONG)data[10] << 24) |
                                        ((ULONG)data[11] << 16) |
                                        ((ULONG)data[12] <<  8) |
                                         (ULONG)data[13];

            p_version_info->caps_version = ((ULONG)data[14] << 24) |
                                           ((ULONG)data[15] << 16) |
                                           ((ULONG)data[16] <<  8) |
                                            (ULONG)data[17];

            p_version_info->crc_firmware_image_1 = (data[18] & FTM_VERSION_CRC_IMAGE1_BIT) != 0;

            p_version_info->crc_firmware_image_2 = (data[18] & FTM_VERSION_CRC_IMAGE2_BIT) != 0;

            p_version_info->crc_rtl_image = (data[18] & FTM_VERSION_CRC_RTL_BIT) != 0;

            p_version_info->manufacturer_id = data[19];

            p_version_info->model_id = ((USHORT)data[20] <<  8) |
                                        (USHORT)data[21];

            p_version_info->ftm_serial_number = ((ULONG)data[22] << 24) |
                                                ((ULONG)data[23] << 16) |
                                                ((ULONG)data[24] <<  8) |
                                                 (ULONG)data[25];

            /* Update the system information */
            ftm_set_sys_version_info(NULL, p_version_info->manufacturer_id,
                                               p_version_info->model_id,
                                               p_version_info->firmware_image_1,
                                               p_version_info->firmware_image_2,
                                               p_version_info->rtl_image,
                                               p_version_info->ftm_serial_number,
                                               p_version_info->caps_version,
                                               p_version_info->channels_supported,
                                               p_version_info->software_image);

            FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,  "ftm_ntwk_VersionResponse(): ",
                "Manuf: %02x, Model: %04x, Serial %08x, No Channels: %02x, Used Image %02x",
                                                p_version_info->manufacturer_id,
                                                p_version_info->model_id,
                                                p_version_info->ftm_serial_number,
                                                p_version_info->channels_supported,
                                                p_version_info->software_image));

            FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,  "ftm_ntwk_VersionResponse(): ",
                "Image1: %08x(%d) Image2: %08x(%d), RTL %08x(%d), Caps: %08x",
                                                p_version_info->firmware_image_1,
                                                p_version_info->crc_firmware_image_1,
                                                p_version_info->firmware_image_2,
                                                p_version_info->crc_firmware_image_2,
                                                p_version_info->rtl_image,
                                                p_version_info->crc_rtl_image,
                                                p_version_info->caps_version));
        }
        else
        {
            FTM_LOG((CORE_SEVERITY_WARNING, INS_FILE_LINE,  "ftm_ntwk_VersionResponse():",
                " Unrecognised command 0x%08x", cmd));
        }
    }
    else
    {
        FTM_LOG((CORE_SEVERITY_FATAL, INS_FILE_LINE,  "ftm_ntwk_VersionResponse():",
            " p_packet is NULL" ));
    }

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_ntwk_VersionResponse():",
        " <-- %08x", ftm_status));

    return ftm_status;
}

/******************************************************************************
 *  Function Name : ftm_ntwk_NakBusyResponse
 *  Description   : Process NAK Busy response message from FTM network.
 *
 *  Arguments In  : p_packet        Pointer to the received FTM Communication
 *                                  Protocol message.
 *                  p_version_info  Pointer to return suggested wait time (ms).
 *
 *  Returns       : FTM_STATUS_OK
 *                  FTM_STATUS_BAD_PARAMETER
 *****************************************************************************/
FTM_STATUS ftm_ntwk_NakBusyResponse(UBYTE *p_packet,
                                    ULONG *p_nak_busy_time,
                                    BOOLEAN *p_locked,
                                    UBYTE *p_command_in_process)
{
    FTM_STATUS ftm_status = FTM_STATUS_BAD_PARAMETER;
    UBYTE *data = NULL;
    UBYTE cmd = FCP_ST_NACK_BUSY;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_ntwk_NakBusyResponse():",
        " -->"));

    if (NULL != p_packet)
    {
        cmd = p_packet[FCP_PACKET_HEADER_CMD_OFFSET] & FCP_CMD_MASK;
        /* If the cmd has been returned, then request was successful */
        if (cmd == FCP_ST_NACK_BUSY)
        {
            ftm_status = FTM_STATUS_OK;

            data = &p_packet[FCP_PACKET_HEADER_SIZE];

            *p_nak_busy_time = (ULONG)data[0] * FTM_NAK_BUSY_TIME_UNITS;
            *p_locked = (data[1] & FTM_NAK_BUSY_LOCKED_BIT) != 0;
            *p_command_in_process = data[1] & FTM_NAK_BUSY_CMD_MASK;
            FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,  "ftm_ntwk_NakBusyResponse(): ",
                "Busy Time %08x, Locked = %01x, Cmd = %08x", *p_nak_busy_time, *p_locked, *p_command_in_process));
        }
    }
    else
    {
        FTM_LOG((CORE_SEVERITY_FATAL, INS_FILE_LINE,  "ftm_ntwk_NakBusyResponse():",
            " p_packet was NULL"));
    }

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_ntwk_NakBusyResponse():",
        " <--"));

    return ftm_status;
}

