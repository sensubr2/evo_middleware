/*****************************************************************************
*  Copyright (c) 2005  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : Evolution MOR
*  Task/Module Name : CoreDiag Core client for remote diagnostics.
*  File Name        : core_diag.c
*  Author           : Asha Thampi
*  Originated       : 20/02/2012
*
*  Description      : This source file is used for remote diagnostics of the
                      parameters supported by Core.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   0.1  $$Author:     $$Date:   Month Date Year Time  $
*
******************************************************************************/

#ifndef CORE_DIAG_H
#define CORE_DIAG_H



typedef struct tuner_params
{
    TUNER_STATUS tuner_status;
    ULONG frequency;
    PRODUCER_DEV_TYPE type;
    DEVICE_NO number;
} TUNER_PARAMS;

#define ARRAY_SIZE (sizeof(unsigned int)/sizeof(unsigned char))
#define BYTESIZE 8
#define MAX_STR_LEN 255
#define MAX_DIMENSIONS 4

/* TUNER parameters*/
#define TUNER_STATUS_LOCKED      "Locked"
#define TUNER_STATUS_UNLOCKED    "Not Locked"
#define TUNER_STATUS_UNUSED      "Not In Use"


#define VERTICAL_POLARISATION    "V"
#define HORIZONTAL_POLARISATION  "H"

#define LOW_BAND                 "L"
#define HIGH_BAND                "H"

/* HDMI related & AUDIO parameters*/
#define HDMI_NOT_AVAILABLE       "Not Available"   
#define HDMI_OFF                 "Off"
#define HDMI_IS_CONNECTED        "Connected"
#define HDMI_NO_CONNECTION       "HDMI is not connected"
#define PORT_HDMI                "HDMI"
#define PORT_SPDIF               "SPDIF"

#define HDCP_IS_SUPPORTED        "Authorized"  
#define HDCP_AUTHENTICATING      "Authorization In Progress"
#define HDCP_UNRECOGNISED_STATUS "Error"
#define HDCP_NOT_SUPPORTED       "Not Supported"  
#define AUTO_RESOLUTION          "Auto"

#define AUDIO_PCM                "PCM"
#define AUDIO_AC3                "AC3"
#define AUDIO_MPEG1              "MPEG1"
#define AUDIO_MP3                "MP3"
#define AUDIO_MPEG2              "MPEG2"
#define AUDIO_AAC                "AAC"
#define AUDIO_DTS                "DTS"
#define AUDIO_ATRAC              "ATRCS"

#define MUTE_ON                  "On"
#define MUTE_OFF                 "Off"

/* CASM call status  */
#define LAST_REPORT_SUCCESS      "Success"
#define LAST_REPORT_FAIL         "Failed"


/* Ethernet speed */
#define SPEED_10        1
#define SPEED_10_AUTO   9     /* SPEED_10_AUTO = SPEED_0_AUTO | SPEED_10 = 9  */
#define SPEED_100       2
#define SPEED_100_AUTO  10    /* SPEED_100_AUTO = SPEED_0_AUTO | SPEED_100 = 10 */
#define SPEED_1000      4
#define SPEED_1000_AUTO 12    /* SPEED_1000_AUTO = SPEED_0_AUTO | SPEED_1000 = 12 */
#define SPEED_0         0
#define SPEED_0_AUTO    8

/* Ethernet Duplex type */
#define DUPLEX_HALF      1
#define DUPLEX_HALF_AUTO 5
#define DUPLEX_FULL      2
#define DUPLEX_FULL_AUTO 6


/* LAN Connection Settings */
#define CONNECTION_UP           "Up" 
#define CONNECTION_DOWN         "Down"
#define CONNECTION_SPEED_0      "0"
#define CONNECTION_SPEED_10     "10"
#define CONNECTION_SPEED_100    "100"
#define CONNECTION_SPEED_1000   "1000"

#define CONNECTION_DUPLEX_HALF  "Half Duplex"
#define CONNECTION_DUPLEX_FULL  "Full Duplex"
#define CONNECTION_DUPLEX_AUTO  "Auto Duplex"


#define CONNECTION_10_HALF   "10 Half Duplex"
#define CONNECTION_10_FULL   "10 Full Duplex"
#define CONNECTION_100_HALF  "100 Half Duplex"
#define CONNECTION_100_FULL  "100 Full Duplex"
#define CONNECTION_1000_HALF "1000 Half Duplex" 
#define CONNECTION_1000_FULL "1000 Full Duplex"
#define CONNECTION_UNKNOWN   ""

/*RF signal strength constants*/
#define DBMV_TO_DBUV_CONVERSION_FACTOR   109
#define MAX_SIGNAL_STRENGTH_VALUE        255


void NotifyParameterChange(COREDIAG_API_PARAM param,void* new_value);

COREDIAG_API_STATUS COREDIAG_CoreClient_Init(void);

COREDIAG_API_STATUS COREDIAG_CoreClient_Term(void);

COREDIAG_API_STATUS COREDIAG_GetNumberofReadParameters(int32_t *num);

COREDIAG_API_STATUS COREDIAG_GetReadParameterList(int32_t *nrOfItems,COREDIAG_API_PARAM *pParameterList);

COREDIAG_API_STATUS COREDIAG_GetNumberofInstances(COREDIAG_API_PARAM param,int32_t dimension,int32_t *pInstances);

COREDIAG_API_STATUS COREDIAG_GetParameter (COREDIAG_API_REQ_H reqH, 
                                                    COREDIAG_API_PARAM param, 
                                                    const COREDIAG_PARAM_IVECTOR_t iVec,
                                                    COREDIAG_API_ABSTRACT_DATA_STORAGE *pValue) ;
#endif
