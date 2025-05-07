/*****************************************************************************
*  Copyright (c) 2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************/
/******************************************************************************
*
*  Project Name        :  core
*  Task/Module Name    :  ASR
*  File Name           :  process_rf4ce_generic_rw.c
*  Author              :  Anto Pradiph
*  Originated          :  20/02/2017 18:30:55
*
*  Description         :  Core interface to process the audio info and data packets and generate corresponding events in compliant to UAPI
*                      :
*
******************************************************************************/
/******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.74  $$Author:   apradiph  $$Date:   March 02 2017 15:16:56  $
*
******************************************************************************/
/* Supressing PCLint from header file */
/*lint -e19 -e10 -e612 -e49 -e601 -e652 -e129 -e132 -e101 -e132 -e652*/


/* Gerneral includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdidemux.h"

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apidev.h"

#ifdef CDI
#include "hdishim_common.h"
#include "hdishim_rf4ce.h"
#include "hdishim_genericrw.h"
#include "rf4cegenericrw.h"
#include "shim_vendor_data.h"
#endif

#include "apixdbg.h"

/* Intramodule includes */
#include "process_rf4ce_generic_rw.h"
#include "coretask.h"
#include "corehdi.h"
#include "coredbg.h"
#include "cmi_cmm.h"
#ifdef ENABLE_DBUS_RF4CE_ADAPTOR
#include "rf4ce_mw_if.hpp"
#endif /* ENABLE_DBUS_RF4CE_ADAPTOR */

static STATUS ControlRF4CEFrequencyAgility(BOOLEAN value);
static PROCESS_RF4CE_GENERIC_RW_DATA_CLBK f_rf4ceRWCb = NULL;
static HDISHIM_RF4CE_GENERICRW_DATA audio_start_packet = {0};
static UBYTE f_rf4ce_rd_seq_num = 0;
static UBYTE f_rf4ce_wr_seq_num = 0;

static STATUS ParseAudioData(HDISHIM_RF4CE_GENERICRW_DATA *rw_data, UAPI_HEADER *uapi_header, HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA *parsed_data);
static STATUS ParseNonAudioData(HDISHIM_RF4CE_GENERICRW_DATA *rw_data);

#ifdef ENABLE_VOICE_RECOGNITION_PACKET_LOSS_DBG
static ULONG f_rf4ce_start_received_ms = 0U;
static ULONG f_rf4ce_stop_received_ms = 0U;
static ULONG f_rf4ce_confirm_received_ms = 0U;
static ULONG f_rf4ce_first_packet_received_ms = 0U;
static ULONG f_rf4ce_last_packet_received_ms = 0U;
static ULONG f_rf4ce_num_packet_received = 0U;
static ULONG f_rf4ce_total_packet_received = 0U;
static ULONG f_rf4ce_num_packet_lost = 0U;

#define PACKET_TRACE_START_AUDIO_PACKET_RECEIVED_TIME \
                    f_rf4ce_start_received_ms = 0U; \
                    f_rf4ce_stop_received_ms = 0U; \
                    f_rf4ce_confirm_received_ms = 0U; \
                    f_rf4ce_first_packet_received_ms = 0U; \
                    f_rf4ce_last_packet_received_ms = 0U; \
                    f_rf4ce_num_packet_received = 0U; \
                    f_rf4ce_start_received_ms = OSTimeGetInMilliSecs();

#define PACKET_TRACE_CONFIRM_PACKET_RECEIVED_TIME \
                    f_rf4ce_confirm_received_ms = OSTimeGetInMilliSecs();

#define PACKET_TRACE_AUDIO_PACKET_RECEIVED_TIME \
                    if (0U == f_rf4ce_first_packet_received_ms) \
                        f_rf4ce_first_packet_received_ms= OSTimeGetInMilliSecs(); \
                        f_rf4ce_last_packet_received_ms = OSTimeGetInMilliSecs(); \
                        f_rf4ce_num_packet_received ++; \
                        f_rf4ce_total_packet_received ++;

#define PACKET_TRACE_STOP_AUDIO_PACKET_RECEIVED_TIME \
                    f_rf4ce_stop_received_ms = OSTimeGetInMilliSecs(); \
    VOICE_DBG_L1((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, __FUNCTION__, "RF4CE packets[in ms]: start[%lu] stop[%lu] confirm[%lu] " \
        "first[%lu] last[%lu] num[%lu] total[%lu] packet_loss[%d]", \
        f_rf4ce_start_received_ms, f_rf4ce_stop_received_ms, \
        f_rf4ce_confirm_received_ms, \
        (f_rf4ce_first_packet_received_ms - f_rf4ce_start_received_ms), \
        f_rf4ce_last_packet_received_ms, f_rf4ce_num_packet_received, \
        f_rf4ce_total_packet_received, f_rf4ce_num_packet_lost));

#define PACKET_TRACE_AUDIO_PACKET_LOSS(seqNum) \
                    f_rf4ce_num_packet_lost += ((seqNum > f_rf4ce_rd_seq_num) ? \
                        (seqNum - (f_rf4ce_rd_seq_num + 1)) : \
                        ((255 - f_rf4ce_rd_seq_num) + seqNum));
#else
#define PACKET_TRACE_START_AUDIO_PACKET_RECEIVED_TIME
#define PACKET_TRACE_CONFIRM_PACKET_RECEIVED_TIME
#define PACKET_TRACE_AUDIO_PACKET_RECEIVED_TIME
#define PACKET_TRACE_STOP_AUDIO_PACKET_RECEIVED_TIME
#define PACKET_TRACE_AUDIO_PACKET_LOSS(seqNum)
#endif /* ENABLE_VOICE_RECOGNITION_PACKET_LOSS_DBG */

/*******************************************************************************
 *  Function Name : RegisterProcessRF4CERWDataCb
 *
 *  Description   : Registers the callback which will handle the events and data provided
 *                  by this module after processing the low level buffer
 *  Parameters    : [IN] callback function to be registered
 *
 *  Returns       : OK - Success
 *                  NOT_OK - On Failure
 ******************************************************************************/
STATUS RegisterProcessRF4CERWDataCb(PROCESS_RF4CE_GENERIC_RW_DATA_CLBK fn)
{
    STATUS ret_status = NOT_OK;

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "RegisterProcessRF4CERWDataCb","ENTRY!!!"));

    if (fn != NULL)
    {
        f_rf4ceRWCb = fn;
        ret_status = OK;
    }

    VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "RegisterProcessRF4CERWDataCb","Registered callback is [%p] , status [%d]",fn,ret_status));
    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "RegisterProcessRF4CERWDataCb","EXIT!!!"));
    return ret_status;
}

/*******************************************************************************
 *  Function Name : ControlRF4CEFrequencyAgility
 *
 *  Description   : This API is to create and send the Confirm AUDIO Packet to RF4CE Device
 *
 *  Parameters    : value - Enable or disable RF4CE Freq Agility
 *
 *  Returns       : OK - Success
 *                  NOT_OK - On Failure
 ******************************************************************************/
static STATUS ControlRF4CEFrequencyAgility(BOOLEAN value)
{
    STATUS ret_status = NOT_OK;
    ULONG length = FREQUENCY_AGILITY_PAYLOAD_LENGTH;
    HDI_STATUS hdi_status = NOT_OK;
    HDISHIM_RF4CE_GENERICRW_DATA  rw_data = {0};
    UBYTE address[MAX_RF4CE_DEVICE_ADDRESS_LENGTH] = {0};
    HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA vendor_data = {0};

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ControlRF4CEFrequencyAgility","ENTRY!!!"));

    VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ControlRF4CEFrequencyAgility","value[%d]",value));

    vendor_data.vendor_data_type = GENERICRW_MSG_ID_WRITE_FREQUENCY_AGILITY_BYTE;
    vendor_data.vendor_data.agility_data.tag = GENERICRW_MSG_ID_WRITE_FREQUENCY_AGILITY_BYTE;
    vendor_data.vendor_data.agility_data.length = 4;
    vendor_data.vendor_data.agility_data.action = value;

    /*As per the spec, the address should not be assigned, since agility is for the control device*/
    memset(address, 0, MAX_RF4CE_DEVICE_ADDRESS_LENGTH);

    hdi_status = HDISHIM_CreateGenericRWData(address, length, &vendor_data, &rw_data);

    if (hdi_status != OK)
    {
        VOICE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ControlRF4CEFrequencyAgility","HDISHIM_CreateGenericRWData failed status[0x%X]", hdi_status));
    }
    else
    {
        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ControlRF4CEFrequencyAgility","Event: [%x] event_paylod [%p] event_payload_size [%d] \n",RF4CE_GENERIC_RW_DATA_WRITE,&rw_data,sizeof(HDISHIM_RF4CE_GENERICRW_DATA)));
        if (f_rf4ceRWCb != NULL )
        {
           f_rf4ceRWCb(RF4CE_GENERIC_RW_DATA_WRITE, &rw_data, sizeof(HDISHIM_RF4CE_GENERICRW_DATA));
           ret_status = OK;
        }
    }

    VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ControlRF4CEFrequencyAgility","status [%d]",ret_status));
    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ControlRF4CEFrequencyAgility","EXIT!!!"));

    return ret_status;
}

/*******************************************************************************
 *  Function Name : ConfirmStartAudio
 *
 *  Description   : This API is to create and send the Confirm AUDIO Packet to RF4CE Device
 *
 *  Parameters    : NONE
 *
 *  Returns       : NONE
 ******************************************************************************/
static void ConfirmStartAudio(void)
{
    ULONG length = 0;
    HDI_STATUS hdi_status = NOT_OK;
    UBYTE *address;
    UBYTE *tx_payload = NULL;
    HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA bkup_rx_data;
    HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA tx_data;
    HDISHIM_RF4CE_GENERICRW_DATA  rw_data = {0};

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ConfirmStartAudio","ENTRY!!!"));

    rw_data.feature = HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_EXTENDED_TRANSFER;

    hdi_status = HDISHIM_ParseGenericRWData(&audio_start_packet, &address, (uint32_t *)&length, &bkup_rx_data);
    if (hdi_status != OK)
    {
        VOICE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ConfirmStartAudio"," HDISHIM_ParseGenericRWData failed hdi_status[0x%x]", hdi_status));
    }
    else
    {
        length = audio_start_packet.data.rf4ce_data_ex.length + 4; // +4 becoz of rfRetriesPeriod added in Tx
        tx_data.vendor_data_type = HDISHIM_VENDOR_SPECIFIC_DATA_TX;
        tx_data.vendor_data.tx_data.tag = HDISHIM_VENDOR_SPECIFIC_DATA_TX;
        tx_data.vendor_data.tx_data.length = bkup_rx_data.vendor_data.rx_data.length + 4;
        tx_data.vendor_data.tx_data.profileID = bkup_rx_data.vendor_data.rx_data.profileID;
        tx_data.vendor_data.tx_data.vendorID = bkup_rx_data.vendor_data.rx_data.vendorID;
        tx_data.vendor_data.tx_data.isTxOptionsBroadcast = FALSE;
        tx_data.vendor_data.tx_data.isTxOptions64BitDestAddr = FALSE;
        tx_data.vendor_data.tx_data.isTxOptionsAckedTransmission = TRUE;
        tx_data.vendor_data.tx_data.isTxOptionsSecured = TRUE;
        tx_data.vendor_data.tx_data.isTxOptionsSingleChannel = FALSE;
        tx_data.vendor_data.tx_data.isTxOptionsAddChannelDesignator = FALSE;
        tx_data.vendor_data.tx_data.isTxOptionsVendorSpecific = TRUE;
        tx_data.vendor_data.tx_data.rfRetriesPeriod = 0x64; /*100 ms*/
        tx_payload = (UBYTE *)bkup_rx_data.vendor_data.rx_data.payload;

        tx_data.vendor_data.tx_data.payload = tx_payload;

        tx_payload[UAPI_PAYLOAD_OPTION_OFFSET] = 0; /* Reset UAPI option to zero (from 0x04)*/
        tx_payload[UAPI_PAYLOAD_SEQNUM_OFFSET] = f_rf4ce_wr_seq_num++; /* update sequence number for writing data*/
        tx_payload[UAPI_PAYLOAD_OPCODE_OFFSET] = OPCODE_CONFIRM_START_AUDIO; /* Update opcode for audio confirmation*/

        hdi_status = HDISHIM_CreateGenericRWData(address, length, &tx_data, &rw_data);
        if (hdi_status != OK)
        {
            VOICE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ConfirmStartAudio"," HDISHIM_CreateGenericRWData failed hdi_status[0x%x]", hdi_status));
        }
        else
        {
            VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"ConfirmStartAudio","Event : [%x] event_paylod [%p] event_payload_size [%d] \n",RF4CE_GENERIC_RW_DATA_WRITE,&rw_data,sizeof(HDISHIM_RF4CE_GENERICRW_DATA)));

            PACKET_TRACE_CONFIRM_PACKET_RECEIVED_TIME;

            if (f_rf4ceRWCb != NULL)
            {
                f_rf4ceRWCb(RF4CE_GENERIC_RW_DATA_WRITE,&rw_data,sizeof(HDISHIM_RF4CE_GENERICRW_DATA));
            }
        }
    }
    VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ConfirmStartAudio","Done"));
    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ConfirmStartAudio","EXIT!!!"));
}


/*******************************************************************************
 *  Function Name : Create_AudioFormatPayLoad
 *
 *  Description   : This API extracts the Audio Format from data recieved from device
 *                  Creates a payload with the audio format details and sends to client for validation
 *
 *  Parameters    : [IN]  data - payload containing the Vendor specific data
 *                  [OUT] payload   - audio format payload to be confirmed by client
 *
 *  Returns       :
 ******************************************************************************/
static void CreateAudioFormatPayLoad(HDISHIM_RF4CE_GENERICRW_DATA *data , PL_RF4CEGENERICRW_DATA_CONFIRM *payload)
{
    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "CreateAudioFormatPayLoad","ENTRY!!!"));
    VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "CreateAudioFormatPayLoad","uapi_data[%X] payload[%X]",data,payload));

    if ((data == NULL) || (payload == NULL))
    {
        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "CreateAudioFormatPayLoad","ILLEGAL_PARAMETER"));
    }
    else
    {
        payload->audio_format           = RF4CE_GENERICRW_AUDIO_FORMAT_ADPCM;
        payload->audio_sampling_rate    = RF4CE_GENERICRW_AUDIO_SAMPLING_RATE_16K;
        payload->bytes_per_audio_sample = RF4CE_GENERICRW_BYTES_PER_AUDIO_SAMPLE_16;
        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "CreateAudioFormatPayLoad","audio_format[%d] audio_sampling_rate[%d] bytes_per_audio_sample[%d]",payload->audio_format,payload->audio_sampling_rate,payload->bytes_per_audio_sample));
    }
    VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "CreateAudioFormatPayLoad","Done"));
    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "CreateAudioFormatPayLoad","EXIT!!!"));
}


/*******************************************************************************
 *  Function Name : ConfirmRF4CEGenericRWData
 *
 *  Description   : This API is to Send Audio_start Event, create and send the agility disable payload
 *                  & Confirm packet to RF4CE Device
 *
 *  Parameters    : NONE
 *
 *  Returns       : NONE
 ******************************************************************************/
void  ConfirmRF4CEGenericRWData(void)
{
    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ConfirmRF4CEGenericRWData","ENTRY!!!"));

    ControlRF4CEFrequencyAgility(FREQUENCY_AGILITY_DISABLE);

    ConfirmStartAudio();

    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ConfirmRF4CEGenericRWData","EXIT!!!"));
}

static STATUS ParseAudioData(HDISHIM_RF4CE_GENERICRW_DATA *rw_data, UAPI_HEADER *uapi_header, HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA *parsed_data)
{
    STATUS ret_status = NOT_OK;
    STATUS stat = NOT_OK;
    ULONG event = 0;                        // should i define invalid event and store it here ??
    ULONG event_payload_size = 0;
    void *event_paylod = NULL;
    UBYTE payload[SHIM_RF4CE_GENERIC_RW_PAYLOAD_LENGTH_MAX_EX] = {0};
    PL_RF4CEGENERICRW_DATA_CONFIRM aud_fmt_payload = {0};


    if (OPCODE_START_AUDIO == uapi_header->opCode)
    {
        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ParseAudioData","\n Recieved START AUDIO , Packet type - %d \n",OPCODE_START_AUDIO));
        CreateAudioFormatPayLoad(rw_data,&aud_fmt_payload);   // To Do : Later uapi_data.data to be populated , processed and aud_fmt_payload to be created
        event                =  RF4CE_GENERIC_RW_DATA_CONFIRM;
        event_paylod         =  (void*)&aud_fmt_payload;
        event_payload_size   =  sizeof(PL_RF4CEGENERICRW_DATA_CONFIRM);

        /* Cache AUDIO START PACKET */
        memcpy(&audio_start_packet,rw_data,sizeof(HDISHIM_RF4CE_GENERICRW_DATA));

        PACKET_TRACE_START_AUDIO_PACKET_RECEIVED_TIME;
        stat = OK;
    }
    else if (OPCODE_AUDIO_DATA == uapi_header->opCode)
    {
        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ParseAudioData","\n Recieved AUDIO DATA,  Packet type - %d \n",OPCODE_AUDIO_DATA));
        memcpy(payload, rw_data->data.rf4ce_data_ex.payload, sizeof(payload));
        if ((f_rf4ce_rd_seq_num != 0) &&
            (uapi_header->seqNum != (UBYTE)(f_rf4ce_rd_seq_num + 1)))
        {
            VOICE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ParseAudioData","\nPacket Loss[%x %x]...!!!",f_rf4ce_rd_seq_num, uapi_header->seqNum));
            PACKET_TRACE_AUDIO_PACKET_LOSS(uapi_header->seqNum);
        }

        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ParseAudioData","\nuapi_data.uapiHdr.seqNum %d f_rf4ce_rd_seq_num %d ......!!!",uapi_header->seqNum,f_rf4ce_rd_seq_num));

        event =  RF4CE_GENERIC_RW_DATA_AUDIO;
        event_paylod = &((UBYTE *)parsed_data->vendor_data.rx_data.payload)[UAPI_PAYLOAD_AUDIO_START_OFFSET];
        event_payload_size    =  parsed_data->vendor_data.rx_data.length - (4 + UAPI_PAYLOAD_AUDIO_START_OFFSET);

        PACKET_TRACE_AUDIO_PACKET_RECEIVED_TIME;
        stat = OK;
    }
    else if (OPCODE_STOP_AUDIO == uapi_header->opCode)
    {
        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ParseAudioData","\n Recieved AUDIO STOP , Packet type - %d \n",OPCODE_STOP_AUDIO));
        event            =  RF4CE_GENERIC_RW_VOICE_STOP;
        event_paylod          =  NULL;
        event_payload_size    =  0;

        PACKET_TRACE_STOP_AUDIO_PACKET_RECEIVED_TIME;
        stat = ControlRF4CEFrequencyAgility(FREQUENCY_AGILITY_ENABLE);
    }

    VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ParseAudioData","Event : %x event_paylod %p event_payload_size %d \n",event,event_paylod,event_payload_size));

    if ((f_rf4ceRWCb != NULL) && (stat == OK))
    {
        f_rf4ceRWCb(event,event_paylod,event_payload_size);
        ret_status = OK;
    }
    return ret_status;
}

static STATUS ParseNonAudioData(HDISHIM_RF4CE_GENERICRW_DATA *rw_data)
{
    STATUS ret_status = NOT_OK;
#ifdef ENABLE_DBUS_RF4CE_ADAPTOR
    Rf4ceAdapterNotifyDataReceived(rw_data->data.rf4ce_data_ex.address, rw_data);
    ret_status = OK;
#endif /* ENABLE_DBUS_RF4CE_ADAPTOR */

    return ret_status;
}

/*******************************************************************************
 *  Function Name : UAPIProcessRF4CEGenericRWData
 *
 *  Description   : This API is to Process GenericRW data (sent from core)compliant to UAPI format, raise the corresponding events and
 *                  provide the result data back to core
 *
 *  Parameters    : [IN] rw_data - pointer to generic RW Data
 *
 *  Returns       : OK - Success
 *                  NOT_OK - On Failure
 ******************************************************************************/
static STATUS UAPIProcessRF4CEGenericRWData(HDISHIM_RF4CE_GENERICRW_DATA *rw_data)
{
    STATUS ret_status = NOT_OK;
    STATUS stat = NOT_OK;
    ULONG event = 0;                        // should i define invalid event and store it here ??
    ULONG length = 0;
    ULONG event_payload_size = 0;
    void *event_paylod = NULL;
    UBYTE *address = NULL;
    UBYTE *rx_payload = NULL;
    HDI_STATUS hdi_status = NOT_OK;
    UBYTE payload[SHIM_RF4CE_GENERIC_RW_PAYLOAD_LENGTH_MAX_EX] = {0};
    UAPI_HEADER uapi_header =  {0};
    PL_RF4CEGENERICRW_DATA_CONFIRM aud_fmt_payload = {0};
    HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA parsed_data = {0};

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UAPIProcessRF4CEGenericRWData","ENTRY!!!"));

    hdi_status = HDISHIM_ParseGenericRWData(rw_data, &address, (uint32_t *)&length, &parsed_data);
    if (hdi_status != OK)
    {
        VOICE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UAPIProcessRF4CEGenericRWData","HDISHIM_ParseGenericRWData Failed hdi_status[0x%X]", hdi_status));
    }
    else
    {
        switch(parsed_data.vendor_data_type)
        {
            case HDISHIM_VENDOR_SPECIFIC_DATA_RX:
            {
                rx_payload = (UBYTE *)parsed_data.vendor_data.rx_data.payload;

                /* Extract UAPI header and payload from input HDISHIM_RF4CE_GENERICRW_DATA */
                uapi_header.seqNum = rx_payload[UAPI_PAYLOAD_SEQNUM_OFFSET];
                uapi_header.appID  = rx_payload[UAPI_PAYLOAD_FEATURE_TYPE_OFFSET];
                uapi_header.opCode = rx_payload[UAPI_PAYLOAD_OPCODE_OFFSET];

                switch(uapi_header.appID)
                {
                    case FEATURE_TYPE_AUDIO:
                    {
                        ParseAudioData(rw_data, &uapi_header, &parsed_data);
                    }
                    break;

                    case FEATURE_TYPE_UAPI_FEATURES:
                    case FEATURE_TYPE_OTA:
                    case FEATURE_TYPE_REMOTE_API:
                    case FEATURE_TYPE_BATTERY_STATUS:
                    default:
                    {
                        ParseNonAudioData(rw_data);
                    }
                    break;
                }
            }
            break;

            /*TODO: Need to handle the notify the app-process on the write confirm*/
            case HDISHIM_VENDOR_SPECIFIC_DATA_TX:
            case HDISHIM_VENDOR_SPECIFIC_TX_CONFIRM:
            case HDISHIM_FREQUENCY_AGILITY:
            default:
            break;
        }
        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "UAPIProcessRF4CEGenericRWData","seqNum[0x%X] appID[0x%X] opCode[0x%X]",uapi_header.seqNum
                                                                                                                         ,uapi_header.appID
                                                                                                                         ,uapi_header.opCode));
    }
    f_rf4ce_rd_seq_num = uapi_header.seqNum;

    VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "UAPIProcessRF4CEGenericRWData","Status [%d]",ret_status));
    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UAPIProcessRF4CEGenericRWData","EXIT!!!"));

    return ret_status;
}

/*******************************************************************************
 *  Function Name : ProcessRF4CEGenericRWData
 *
 *  Description   : This API is to Process GenericRW data sent from core
 *
 *  Parameters    : [IN] rw_data - pointer to generic RW Data
 *
 *  Returns       : OK - Success
 *                  NOT_OK - On Failure
 *                  ILLEGAL_FEATURE - Feature check failure.
 ******************************************************************************/

STATUS ProcessRF4CEGenericRWData(HDISHIM_RF4CE_GENERICRW_DATA *rw_data)
{
    STATUS ret_status = NOT_OK;

    VOICE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ProcessRF4CEGenericRWData","ENTRY!!!"));

    if (rw_data != NULL)
    {
        VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ProcessRF4CEGenericRWData","rw_data->feature[%d]", rw_data->feature));
        if (HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_EXTENDED_TRANSFER == rw_data->feature)
        {
            ret_status = UAPIProcessRF4CEGenericRWData(rw_data);
        }
        else
        {
            VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ProcessRF4CEGenericRWData","Recieved data transfer type not handled"));
            ret_status = ILLEGAL_FEATURE;
        }
    }

    VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ProcessRF4CEGenericRWData","Status [%d]", ret_status));
    VOICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ProcessRF4CEGenericRWData","EXIT!!!"));

    return ret_status;
}

