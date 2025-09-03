/********
*********************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  Description:
  ~~~~~~~~~~~~


  =======================================
\*****************************************************************************/
#ifndef _NDS_CDL_DEVICEMANAGER_H_
#define _NDS_CDL_DEVICEMANAGER_H_

#include "CDL_external_api.h"

/* General defines for CDL */
/****************************/
/* Max length in chars for CDI device entry name - URL */
#define CDL_MAX_DEVICE_ENTRY 200

/* Max time for Tuner lock timeout as define in poll() command */  /* TBD - That can be define in runtime by the users */
#define LOCK_TIMEOUT 100

/* Max supported Media Connenction */
#define MAX_MEDIA_CONNECTION 20


/* max supported Demux TPID filters */
#define CDL_MAX_TPID_FILTERS      32

/* max supported Demux Elementry filters */
#define CDL_MAX_ELEMENTRY_FILTERS 32



/* CDI Device status */
enum
{
    CDL_DEVICE_STATUS_CLOSE = 0,
	CDL_DEVICE_STATUS_OPEN
}CDL_DeviceStausT;


/* All supported CDI Devices */
enum CDL_DeviceType_tag
{
	CDL_DEVICE_TYPE_LNB,
	CDL_DEVICE_TYPE_TUNER,
	CDL_DEVICE_TYPE_DEMUX,
	CDL_DEVICE_TYPE_DEMUX_CONTROL,
	CDL_DEVICE_TYPE_DEMUX_TS_CHANNEL,
	CDL_DEVICE_TYPE_DEMUX_TPID_FILTER,
	CDL_DEVICE_TYPE_DEMUX_DESCRAMBLER,
	CDL_DEVICE_TYPE_DEMUX_ELEMENTRY_FILTER,
	CDL_DEVICE_TYPE_DEMUX_SECTION_FILTER,
	CDL_DEVICE_TYPE_DEMUX_CLOCK_FILTER,
	CDL_DEVICE_TYPE_DEMUX_REMUX,
	CDL_DEVICE_TYPE_DEMUX_RASP,
	CDL_DEVICE_TYPE_DEMUX_OUTPUT,
	CDL_DEVICE_TYPE_DEMUX_ECM_CORRUPTOR,
	CDL_DEVICE_TYPE_DEMUX_ICAMEMM,
	CDL_DEVICE_TYPE_DEMUX_CWP_FILTER,
	CDL_DEVICE_TYPE_DEMUX_A3_ECM_FILTER,
	CDL_DEVICE_TYPE_DEMUX_DMA,
	CDL_DEVICE_TYPE_SECONDARY_SCRAMBLER,
	CDL_DEVICE_TYPE_SECONDARY_SCRAMBLER_CONTROL,
	CDL_DEVICE_TYPE_SECONDARY_SCRAMBLER_CHANNEL,
	CDL_DEVICE_TYPE_VIDEO_DECODER,
	CDL_DEVICE_TYPE_AUDIO_DECODER,
	CDL_DEVICE_TYPE_CLOCK_SYNC,
	CDL_DEVICE_TYPE_SURFACE,
	CDL_DEVICE_TYPE_BLENDER,
	CDL_DEVICE_TYPE_AUDIO_MIXER,
	CDL_DEVICE_TYPE_AUDIO_POST_PROCESSOR,
	CDL_DEVICE_TYPE_AV_OUTPUT,
	CDL_DEVICE_TYPE_DENC,
	CDL_DEVICE_TYPE_AUDIO_OUTPUT,
	CDL_DEVICE_TYPE_AV_MIXER,
	CDL_DEVICE_TYPE_SCART,
	CDL_DEVICE_TYPE_STEREO_AUDIO_INCH,
	CDL_DEVICE_TYPE_MULTI_CHANNEL_AUDIO_INCH,
	CDL_DEVICE_TYPE_CVBS,
	CDL_DEVICE_TYPE_YUV,
	CDL_DEVICE_TYPE_RGB,
	CDL_DEVICE_TYPE_USHIDEN,
	CDL_DEVICE_TYPE_HDDAC,
	CDL_DEVICE_TYPE_REMOD,
	CDL_DEVICE_TYPE_DIGITAL_OUTPUT,
	CDL_DEVICE_TYPE_SPDIF,
	CDL_DEVICE_TYPE_HDMI,
	CDL_DEVICE_TYPE_IEEE1394,
	CDL_DEVICE_TYPE_AV_CHIP,
	CDL_DEVICE_TYPE_SC_READER,
	CDL_DEVICE_TYPE_DEMUX_CHUNK_INPUT,
	CDL_DEVICE_TYPE_DEMUX_EMM_FILTER,
	CDL_DEVICE_TYPE_DEMUX_ECM_FILTER,
	CDL_DEVICE_TYPE_VIEWPORT,
	CDL_DEVICE_TYPE_LAST
} CDL_DeviceTypeT;

/** 
 * @brief Get the device handle in the specific connection only if the device is in the connection
 *			If there is two deviceses you need to specify which one of them you want in the index parameter
 *			0-is for the first one 1-is for the second etc.
 * 
 * @param[in] con_handle - the connection handle
 * @param[in] CDL_DeviceType - the type of the device as defined in this H file
 * @param[in] indexed - the indexed of the device handle
 * @param[out] dev_handle - the device handle
 * 
 * @return 0 on success, -1 on failure
 */
int CDL_GetDeviceHandle(int con_handle,int CDL_DeviceType, int indexed, int* dev_handle);

/** 
 * @brief Give the device string name
 * 
 * @param[in] connection_handle - the connection handle
 * @param[in] CDL_DeviceType - the type of the device as defined in this H file
 * @param[out] dev_string - the device string name
 * 
 * @return 0 on success, -1 on failure
 */
int CDL_GetDevice_string(int connection_handle, int CDL_DeviceType, char* dev_string);

/** 
 * @brief return the connection type
 * 
 * @param[in] connection_handle - the connection handle
 * 
 * @return the connection type (-1 if failed)
 */
E_CDL_CON_TYPE CDL_get_connection_type (int con_handle);

/** 
 * @brief Get the device ID if in the device name there is 2 id it return the second
 *        e.g in the device name "/dev/nds/demux0/tschannel1" it will retrun 1
 * 
 * @param[in] connection_handle - the connection handle
 * @param[in] CDL_DeviceType - the type of the device as defined in this H file
 * @param[out] cdiDeviceID - the device ID
 * 
 * @return 0 on success, -1 on failure
 */
int CDL_GetDeviceID(int mediaConnection,int CDL_DeviceType,int *cdiDeviceID);




/* XTVLITE Stubs */
enum XTVLITE_Codes
{
	XL_TRANSPORT_SAT_AMC,
	XL_TRANSPORT_SAT_DSS,
	XL_TRANSPORT_TER_ATSC,
	XL_TRANSPORT_SAT_DVB_S,
	XL_TRANSPORT_SAT_DVB_S2,
	XL_POLARITY_VERTICAL,
	XL_POLARITY_HORIZONTAL,
	XL_POLARITY_LHCP,
	XL_POLARITY_RHCP,
	XL_POLARITY_NONE,
	XL_LNB_BAND_NONE,
	XL_LNB_BAND_LOW,
	XL_LNB_BAND_HIGH,
	XL_FEC_RATE_AUTO,
	XL_FEC_RATE_1_4,
	XL_FEC_RATE_1_3,
	XL_FEC_RATE_2_5,
	XL_FEC_RATE_5_11,
	XL_FEC_RATE_1_2,
	XL_FEC_RATE_3_5,
	XL_FEC_RATE_2_3,
	XL_FEC_RATE_3_4,
	XL_FEC_RATE_4_5,
	XL_FEC_RATE_5_6,
	XL_FEC_RATE_6_7,
	XL_FEC_RATE_7_8,
	XL_FEC_RATE_8_9,
	XL_FEC_RATE_9_10,
	XL_FEC_RATE_NONE,
	XL_MODULATION_RATE_4_QAM,
	XL_MODULATION_RATE_16_QAM,
	XL_MODULATION_RATE_32_QAM,
	XL_MODULATION_RATE_64_QAM,
	XL_MODULATION_RATE_128_QAM,
	XL_MODULATION_RATE_256_QAM,
	XL_MODULATION_RATE_QPSK,
	XL_MODULATION_RATE_8PSK,
	XL_MODULATION_RATE_OQPSK,
	XL_MODULATION_RATE_16APSK,
	XL_MODULATION_RATE_32APSK,
	XL_MODULATION_RATE_NTSC_M,
	XL_MODULATION_RATE_8VSB,
	XL_MODULATION_RATE_16VSB,
	XL_MODULATION_RATE_2VSB,
	XL_MODULATION_RATE_4VSB,
	XL_MODULATION_RATE_E8VSB,
	XL_TUNER_OP_IDENTIFIER_MODE_OPID_1,
	XL_TUNER_OP_IDENTIFIER_MODE_OPID_2,
	XL_TUNER_OP_IDENTIFIER_MODE_OPID_3,
	XL_TUNER_OP_IDENTIFIER_MODE_OPID_4,
	XL_TUNER_OP_IDENTIFIER_MODE_OPID_5,
	XL_TUNER_OP_IDENTIFIER_MODE_OPID_6,
	XL_TUNER_OP_IDENTIFIER_MODE_OPID_7,
	XL_TUNER_OP_IDENTIFIER_MODE_OPID_8,
	XL_TUNER_OP_IDENTIFIER_MODE_OPID_9,
	XL_TUNER_OP_IDENTIFIER_MODE_OPID_10,
	XL_TUNER_OP_IDENTIFIER_MODE_OPID_11,
	XL_TUNER_OP_IDENTIFIER_MODE_OPID_12,
	XL_TUNER_OP_IDENTIFIER_MODE_OPID_13,
	XL_TUNER_OP_IDENTIFIER_MODE_OPID_14,
	XL_TUNER_OP_IDENTIFIER_MODE_OPID_15,
	XL_TUNER_OP_IDENTIFIER_MODE_OPID_16,
	XL_TUNER_OP_IDENTIFIER_MODE_OPID_17,
	XL_TUNER_OP_IDENTIFIER_MODE_OPID_18,
	XL_TUNER_OP_IDENTIFIER_MODE_OPID_19,
	XL_TUNER_OP_IDENTIFIER_MODE_OPID_20,
	XL_TUNER_OP_IDENTIFIER_MODE_OPID_21,
	XL_TUNER_OP_IDENTIFIER_MODE_OPID_22,
	XL_TUNER_OP_IDENTIFIER_MODE_OPID_23,
	XL_TUNER_OP_IDENTIFIER_MODE_OPID_24,
	XL_TUNER_OP_IDENTIFIER_MODE_OPID_25,
	XL_TUNER_OP_IDENTIFIER_MODE_OPID_26,
	XL_TUNER_OP_IDENTIFIER_MODE_OPID_27,
	XL_PID_TYPE_VIDEO,
	XL_PID_TYPE_AUDIO,
	XL_PID_TYPE_PCR,
	XL_VIDEO_ENCODING_SD,
	XL_VIDEO_ENCODING_SD_720x576,
	XL_VIDEO_ENCODING_HD_1280x720_P_5994,
	XL_VIDEO_ENCODING_HD_1280x720_P_60,
	XL_VIDEO_ENCODING_HD_1280x720_P_50,
	XL_AUDIO_ENCODING_MPEG,
	XL_AUDIO_ENCODING_MPEG_LAYER3,
	XL_AUDIO_ENCODING_PCM,
	XL_AUDIO_ENCODING_AC3,
	XL_AUDIO_ENCODING_DTS,
	XL_AUDIO_ENCODING_MPEG2_AAC,
	XL_AUDIO_ENCODING_MPEG4_AAC,
	XL_ELEMENTRY_MPEG1,
	XL_ELEMENTRY_MPEG2,
	XL_ELEMENTRY_MPEG4_AVC
};

#endif /* _NDS_CDL_DEVICEMANAGER_H_*/

