/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  LOW SPEED DATA
*  File Name           :  low_spd.h
*  Author              :  J L Cunningham
*  Originated          :  24/01/96 23:11:45
*
*  Description         :  Header for Low Speed Data
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.8  $$Author:   MCKEER  $$Date:   Jun 27 2003 09:59:44  $
*
******************************************************************************/

#ifndef LOW_SPEED_INCLUDED
#define LOW_SPEED_INCLUDED


#define LSD_EV_NEW_DATA_STREAM_PID      (ULONG)0xC0000001
#define DEMUX_NOT_ALLOCATED 0xFFFFFFFF

/* CQ1473876 */
#ifdef ENABLE_FAST_DEBUG_TRACES

#define S_PARAM_TYPE_INT    1
#define S_PARAM_TYPE_STRING 3
#define S_PARAM_TYPE_DOUBLE 2

static void FillIpBinaryDataBuffer(UBYTE* dataString,int length);
void InitIPDataBuffers(void);

HDI_STATUS ReadFDT_Config(void);
static SHORT parseFDTBufferForDebugToken(BYTE *buf);
static ULONG parseFDTDebugState(BYTE *buf);
UBYTE CheckFDTLogFilter(ULONG filter_token);
void JavaLogDataToRAMEx(char * key_identifier);


typedef enum fdt_components
{
    ALL = 0,
    MHC_JEPG_FRAMEWORK = 1,
    EPG_ENGINE = 2,
    APP_ENGINE  = 3,
    CORE_4_0  = 4,
    XTV   = 5,
    HDI_CDI_SHIM_2_0

} FDT_COMPONENTS;

typedef struct
{
    BYTE fdt_comp_name[20];
    FDT_COMPONENTS component_id;
    BYTE IsEnabled;
}FDTLogFilter;

#endif /* ENABLE_FAST_DEBUG_TRACES */



typedef struct
{
    USHORT data_pid;
} LSD_PL_NEW_DATA_STREAM_PID;

#define LSD_EV_DISABLE_LOW_SPEED        (ULONG)0xC0000002

#define LSD_EV_INIT_MODEM				(ULONG)0xC0000003

/* Using low speed data task for now */
#define EV_AMS_TIMER_MSG                (ULONG)0xC0000004

/* GPRSM shares LSP_TASK, adding GPRSM related event */
#define GPRSM_EV_SCAN_STATION_LIST      (ULONG)0xC0000005
#define GPRSM_EV_SEND_REPORT_DATA       (ULONG)0xC0000006
#define CORE_EV_AUTO_KEY_CONFIG_TIMER   (ULONG)0xC0000007

extern BOOLEAN low_speed_running;

extern USHORT lsd_filter_qualifier;
extern USHORT lsd_pid;
 

/* data filter buffer class */

extern DATA_FILTER_BUFFER lsd_payload_buffer;
HDI_STATUS RequestPesTransferLSD (DEVICE_NO device_no, UBYTE  pes_data_filter_id,
                                            USHORT filter_qualifier,
                                            USHORT length,
                                            PACKET_TRANSFER_PARAMS *buffer_params_p);
HDI_STATUS RequestPesTransferredLSD (DEVICE_NO device_no, UBYTE  pes_data_filter_id,
                                        USHORT filter_qualifier);

void AppSendRs232Info(UBYTE *debug_str);

void InteractiveSendRs232Info(UBYTE *debug_str);

void CasmDebug(const char *msg_str, ...);


#endif

void LsdDecoderInit (DEVICE_NO device_no, UBYTE num_data_filters);
void LsdDecoderEnd (void);
