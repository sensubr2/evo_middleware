/*****************************************************************************
*  Copyright (c) 2002  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Core
*  Task/Module Name    :    Service Monitor
*  File Name           :    svmdiags.h
*  Author              :    Neil H. Thomas
*  Creation Date       :	22/10/2002
*
*  Description         :    Interface to the diagnostic functionality for US Cable
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.1  $$Author:   SAMWAYJ  $$Date:   Aug 18 2003 16:25:40  $
*
******************************************************************************/


#ifndef SVMDIAGS_H_INCLUDED
#define SVMDIAGS_H_INCLUDED

#ifdef TEMPERATURE_CONTROL

/* Maximum VFD Alpha numerical Length for Front Panel display 
.* This value can be overridden by defining MAX_VFD_ALPHA_NUMERIC_LENGTH 
.* in project specific defines.mk */
#ifndef MAX_VFD_ALPHA_NUMERIC_LENGTH
#define MAX_VFD_ALPHA_NUMERIC_LENGTH        (50)
#endif 

/* Maximum no. VFD device Supported 
.* This value can be overridden by defining MAX_FP_TEXT_DISPLAY_DEVICE_SUPPORT 
.* in project specific defines.mk */
#ifndef MAX_FP_TEXT_DISPLAY_DEVICE_SUPPORT
#define MAX_FP_TEXT_DISPLAY_DEVICE_SUPPORT  (1)
#endif

/* Temperature warning string for FP 
.* This value can be overridden by defining FP_TEMP_WARN 
.* in project specific defines.mk */
#ifndef FP_TEMP_WARN
#define FP_TEMP_WARN        "TEMP HIGH"
#endif

/* For intimating Temperature waring on FP by glowing mail LED 
.* This value can be overridden by defining FP_TEMP_WARN_LED 
.* in project specific defines.mk */
#ifndef FP_TEMP_WARN_LED
#define FP_TEMP_WARN_LED    MAIL_LED
#endif


#define INVALID_TEMPERATURE   0


#endif /* TEMPERATURE_CONTROL */


/* return status from diagnostic handler */
typedef enum
{
	HANDLED_OK,
	HANDLED_ERROR,
	NOT_HANDLED
} DIAG_HANDLER_STATUS;

typedef enum
{
    /* 0 */NIT_UPDATED_DATE_TIME,
    /* 1 */BAT_UPDATED_DATE_TIME,
    /* 2 */TDT_UPDATED_DATE_TIME
} PRIV_DIAGNOSTIC_TYPE;

typedef struct priv_diagnostic_parameter
{
    NDS_TIME nit_updated_date_time;
    NDS_TIME bat_updated_date_time;
    NDS_TIME tdt_updated_date_time;
} PRIV_DIAGNOSTIC_PARAMETER;

typedef struct cable_fat_info
{
    BOOLEAN carrier_lock_status; 
    ULONG carrier_frequency;      /* In units of 1 kHz */
    ULONG carrier_symbolrate;     /* In units of 1000 Symbols per second */
    ULONG prefecber;              /* Pre Forward Error Correction bit error rate */
    UBYTE snr;                    /* SIgnal to Noise Ratio in tenths of dBmV */
    UBYTE signal_level;           /* In tenths of dBmV */
    UBYTE modulation_type;
} CABLE_FAT_INFO;

typedef struct vod_diagnostic_parameters
{
    ULONG          catalogue_id;
    USHORT         last_srm_session_status;
    BYTE           last_srm_session_id[SESSION_ID_LENGTH];
    USHORT         last_control_session_status;
    BYTE           last_control_session_id[SESSION_ID_LENGTH];
    NDS_TIME       start_of_last_session_data_and_time;
    NDS_TIME       end_of_last_session_data_and_time;
    ULONG          session_failures_count;
    struct
    {
        USHORT       last_modulation_type;
        ULONG        last_frequency;        /* TS frequency in units of 1 kHz*/
        ULONG        last_symbol_rate;      /* In units of 1000 symbols per second */
    }vod_tuning_params;
    USHORT         last_ts_id;
    USHORT         last_service_id;
    ULONG          service_group_id;
    IPADDRESS	   vod_server_ip;	/*ULive01128936 */
} VOD_DIAGNOSTIC_PARAMETERS;

/*ULive01727264*/
typedef struct tm tm;

#ifdef TEMPERATURE_CONTROL

typedef struct vfd_front_panel_dev_info
{
    ULONG   supported_charset;  /*!< bit fields of the supported charset */
    UBYTE   num_of_rows;        /*!< Number of rows in the device */
    UBYTE   num_units_in_row;   /*!< Number of text units which can be displayed in a row */
    UBYTE   alignment;
    UBYTE   str_len;
    USHORT  next_string[MAX_VFD_ALPHA_NUMERIC_LENGTH];
    UBYTE   cur_state;
    UBYTE   next_state;
} VFD_DEV_INFO;

typedef enum display_alignment
{
    ALIGN_LEFT = 0x01,
    ALIGN_CENTRE,
    ALIGN_RIGHT
} DISPLAY_ALIGNMENT_FP;

typedef enum front_panel_state
{
    FP_STATE_BLANK = 0,
    FP_STATE_CURRENT_TIME,
    FP_STATE_ALPHANUMERIC,
    FP_STATE_INVALID
} FRONT_PANEL_STATE_FP;


#endif /* TEMPERATURE_CONTROL */

/* prototype for diagnostic handler */
typedef DIAG_HANDLER_STATUS (*DIAG_HANDLER_FN)(DIAGNOSTIC_TYPE diagnostic_type, DIAGNOSTIC_PARAMETER* diagnostic_parameter);

/* Modules call this function to register a function to handle diagnostic requests. */
extern void SVM_RegisterDiagnosticHandler(DIAG_HANDLER_FN diag_handler_fn);

extern STATUS	COREGetDiagnosticParameter(DIAGNOSTIC_TYPE diagnostic_type, 
                                            DIAGNOSTIC_PARAMETER* diagnostic_parameter);


STATUS GetCableForwardApplicationTransportInfo( ULONG fat_tuner_index, CABLE_FAT_INFO *fat_info);

STATUS GetTableVersionAndLastUpdatedDateTimeInfo (const TABLE_TYPE table_type,
                                                    TABLE_PARAMS *table_params,
                                                    UBYTE *version_number,
                                                    tm* last_updated_date_time,
                                                    XCONNECTION xconn);

STATUS SetDiagnosticParameter(DIAGNOSTIC_TYPE diagnostic_type,
                                      DIAGNOSTIC_PARAMETER* diagnostic_parameter);

STATUS SetPrivateDiagnosticParameter(PRIV_DIAGNOSTIC_TYPE diagnostic_type, void *parameter);

USHORT GetLastReportBackStatus(void);

STATUS CoreGetHDMIDiags(HDMI_DIAGS *diags);

#ifdef TEMPERATURE_CONTROL
/* Temperature Control */
BOOLEAN CheckStartUpTemperature(void);
#ifdef ADVANCE_KEY_EVENT
BOOLEAN PerformActionOnStandbyKey(void);
#else
BOOLEAN IsMiddlewareHeldByTemperature(void);
USHORT CheckExitTempHeldState(void *payload, USHORT payload_size, ULONG msg_ev);
#endif

#endif /* TEMPERATURE_CONTROL */

#ifdef CDI
STATUS GetMulticastAddrParam(DIAGNOSTIC_PARAMETER *diagnostic_parameter);
#endif /* CDI */

#ifdef ENABLE_DRMSAC_SUPPORT
STATUS ActionHandleSacStatus(void *payload);
#endif /* ENABLE_DRMSAC_SUPPORT */

BOOLEAN isCMDCReqAllowed(void);

#endif

