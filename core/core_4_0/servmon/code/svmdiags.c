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
*  File Name           :    svmdiags.c
*  Author              :    Neil H. Thomas
*  Creation Date       :    22/10/2002
*
*  Description         :    Implements the diagnostic functionality for US Cable
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.8  $$Author:   dharmendrap  $$Date:   Jul 04 2007 14:54:52  $
*
******************************************************************************/

/* General includes */
#include <string.h>
#include <time.h>
#ifdef ENABLE_MHC_SUPPORT
#include "stdint.h"
#include "stdbool.h"
#endif


#include "type.h"
#if CORE >= 40
#include "xtvtypes.h"
#endif

/* HDI includes */
#include "device.h"
#include "hditype.h"
#include "hdifront.h"
#include "hdievent.h"
#include "hdivideo.h"
#include "hdisys.h"
#include "hdiusrio.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "apievent.h"
#include "apixdbg.h"
#include "apisienq.h"
#ifdef ENABLE_DRMSAC_SUPPORT
#include "apicagen.h"
#endif
#ifdef ENABLE_MHC_SUPPORT
#include "apimhc.h"
#endif
#include "apicontext.h"
#include "apirtc.h"

/* Intermodule includes*/
#include "svmdiags.h"
#include "ca_core.h"
#include "ucos.h"
#include "rtc.h"
#include "coretask.h"
#include "coredbg.h"
#include "database.h"
#include "sienq.h"
#include "ed_edid.h"
#include "hdtv.h"

/* Intramodule includes*/
#include "svmcmpnt.h"
#include "intevent.h"
#include "xconn.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "svmxconn.h"
#include "res_mang.h"
#include "hdwrctrl.h"
#include "fro_prod.h"
#include "svmmain.h"
#include "diags.h"
#ifdef ENABLE_DUPMC
#include "dupm_init.h"
#endif /* ENABLE_DUPMC */

/* maximum number of modules and hence handlers */
#define MAX_NUM_MODULES 30

/* Default values for VOD diagnostic parameter */
#define INVALID_VOD_PARAMETER    (0xFFFFFFFF)
#define INVALID_SHORT_VOD_PARAM  (0xFFFF)

static PRIV_DIAGNOSTIC_PARAMETER priv_diag_param = {{0},{0},{0}};

static CBS_STATUS reportback_status;

/* Default values of VOD diagnostic parameters*/
static VOD_DIAGNOSTIC_PARAMETERS vod_diag_parameters = {INVALID_VOD_PARAMETER,INVALID_SHORT_VOD_PARAM,{'\0'},
                                    INVALID_SHORT_VOD_PARAM,{'\0'},{0,0},{0,0},0,
                                    {INVALID_SHORT_VOD_PARAM,INVALID_VOD_PARAMETER,INVALID_VOD_PARAMETER},
                                    INVALID_SHORT_VOD_PARAM,INVALID_SHORT_VOD_PARAM,INVALID_VOD_PARAMETER,{0,{0} }}; /*ULive01128936 */

/*  This stores the list of registered handlers */
static DIAG_HANDLER_FN f_diagnostic_handlers[MAX_NUM_MODULES];

/* This stores the next free entry in the handler list */
static UBYTE f_next_free_entry = 0;

#ifdef ENABLE_DRMSAC_SUPPORT
static SAC_STATUS f_sac_status = SAC_STATUS_UNKNOWN_ERROR;
#endif /* ENABLE_DRMSAC_SUPPORT */


#ifdef TEMPERATURE_CONTROL

#define FIVE_SECONDS                     (5U * TIMER_TICKS_PER_SEC)
#define TWO_MINUTES                      (2U * 60U * TIMER_TICKS_PER_SEC)
#define TEMP_WARNING_TIMER               FIVE_SECONDS

#define MAX_COUNT_CHECK_BEFORE_RESET     ((TWO_MINUTES / TEMP_WARNING_TIMER) + 1U)
/* 2minutes - sw architect spec.
  We count one extra cycle because some manufacturers only give us one "real" temperature sample
  per minute and we need to make sure we catch it */

#define DEFAULT_TEMPERATURE_THRESHOLD    (323UL) /* Degrees Kelvin */
#define TEMPERATURE_THRESHOLD_REDUCTION  (3UL)

typedef struct device_temperature_support
{
    BOOLEAN supported; /* TRUE if temperature monitoring is supported */
    HDI_TEMPERATURE_EXCEEDED manufacturers_threshold;
    HDI_TEMPERATURE_EXCEEDED threshold;
    HDI_TEMPERATURE_EXCEEDED current;
} DEVICE_TEMPERATURE_SUPPORT;

typedef struct device_temperature_info
{
    TEMP_WARNING_STATES api_temp_warn;            /*Temperature state of the device*/
    BOOLEAN             dev_temperature_warning;
    ULONG               temp_warning_counter;
    ULONG               device_no;               /*Device no of the perticular device*/
}device_temperture_info;


/*Can be modified in as per the adding of devices or instances*/
typedef enum device
{
    CPU,
    HDD,
    NO_OF_DEVICES
}DEVICE;

static device_temperture_info dev_temperture_info[NO_OF_DEVICES] =
             {{TEMP_WARNING_OFF, FALSE, 0UL, 0UL},
              {TEMP_WARNING_OFF, FALSE, 0UL, 0UL}};


static BOOLEAN f_middleware_held_by_temp = TRUE;
static BOOLEAN f_startup_standby_key = FALSE;

static DEVICE_TEMPERATURE_SUPPORT dev_temperature_support[NO_OF_DEVICES] =
                                            {{TRUE,
                                             {DEFAULT_TEMPERATURE_THRESHOLD},
                                             {DEFAULT_TEMPERATURE_THRESHOLD},
                                             {0UL}},
                                             {TRUE,
                                             {DEFAULT_TEMPERATURE_THRESHOLD},
                                             {DEFAULT_TEMPERATURE_THRESHOLD},
                                             {0UL}}};

#endif

extern USHORT CLIENT_GetCpuTemperatureAlarmThresholdValue(void);

#ifdef CPU_MINIMUM_TEMPERATURE_CONTROL
void BlinkLEDSForCpuThermalShutdown(void);
#define MAX_LED_BLINK_COUNT                                (8)
extern BOOLEAN cpu_thermal_shutdown_standby_flag;
extern ULONG   CLIENT_GetHDD_CPU_Temperature_CheckWarn_TimeInterval(void);
extern USHORT CLIENT_GetCPU_ThermalShutdown_BlinkInterval(void);
extern USHORT CLIENT_GetCpuTemperatureAlarmLowThresholdValue(void);
extern STATUS  CLIENT_GetCPU_ThermalShutdown_LEDMap(USHORT *pLedMap, USHORT *pNoLED);
#endif
#ifdef HDD_TEMPERATURE_ALARM_CONTROL
extern USHORT CLIENT_GetHDDTemperatureAlarmThresholdValue(void);
#endif

/*****************************
 * Global function prototypes
 *****************************/
#ifdef NORTH_AMERICAN_CABLE
extern void Hdwrctrl_GetCableParams(DVB_CABLE_PARAMS* dvb_cable_params);
extern STATUS ConvertHdiCableQamTypeToApiQam(QAM_TYPE hdi_cable_qam, UBYTE *api_qam);
#endif

#ifdef TEMPERATURE_CONTROL

static void SetAlarmTemperatureThreshold(HDI_DEVICE_TYPE device_type,
                                         HDI_TEMPERATURE_EXCEEDED *threshold);

static STATUS GetDeviceTemperature(HDI_DEVICE_TYPE device, ULONG *temperature);

//#ifdef CORE_FUTURE_USE
STATUS GetCPUandHDDTemperature(ULONG *p_cpu_temp, ULONG *p_hdd_temp);
//#endif /* CORE_FUTURE_USE */

static STATUS DisplayFrontPanel_TempWarn(HDI_DEVICE_TYPE device_type);

static USHORT FP_GetOffset(UBYTE alignment, UBYTE cols, USHORT str_len);

static void SetThermalDeviceNo(HDI_DEVICE_TYPE device,ULONG device_no);

static ULONG GetThermalDeviceNo(HDI_DEVICE_TYPE device);


#endif
#ifdef SNMP_USED
extern STATUS SetCMFrequency(ULONG ds_frequency);
#endif

#if (defined ENABLE_DRMSAC_SUPPORT && defined ENABLE_CAL_SUPPORT)
extern void Cal_HandleSacStatus(void);
#endif /* defined ENABLE_DRMSAC_SUPPORT && defined ENABLE_CAL_SUPPORT */

/****************************************************************************
 *
 *  Function Name : SVM_RegisterDiagnosticHandler
 *  Description   : This function is called by a module to register a
 *                  diagnostics handler function.
 *
 *  Arguments In  : diag_handler_fn - Pointer to handler function.
 *
 *  Modifies      : Nothing.
 *  Returns       : Nothing.
 *
 ******************************************************************************/

void SVM_RegisterDiagnosticHandler(DIAG_HANDLER_FN diag_handler_fn)
{
    UBYTE error;

    OSSemPend(svm_diag_handler_sync_sem, 0, &error);

    /* check table isn't full and hanler function has been passed in */
    if ( f_next_free_entry != MAX_NUM_MODULES && diag_handler_fn != NULL )
    {
        f_diagnostic_handlers[f_next_free_entry] = diag_handler_fn;
        f_next_free_entry++;
    }
    OSSemPost(svm_diag_handler_sync_sem);
}
/****************************************************************************
 *
 *  Function Name : COREGetDiagnosticParameter
 *  Description   : This function gets the diagnostic parameter specified by
 *                  the diagnostic_type argument.
 *
 *  Arguments In  : diagnotic_type  - The type of diagnostic parameter to get
 *
 *  Modifies      : diagnostic_parameter    - The returned parameter
 *  Returns       : OK if successful, ILLEGAL_PARAMETER if undefined
 *                  diagnostic type or ERROR if parameter could not be obtained.
 *
 ******************************************************************************/

STATUS COREGetDiagnosticParameter(DIAGNOSTIC_TYPE diagnostic_type, DIAGNOSTIC_PARAMETER* diagnostic_parameter)
{
    UBYTE               i;
    STATUS              retStatus = ILLEGAL_PARAMETER;
    DIAG_HANDLER_STATUS handlerRetStatus;

    /* assume initially that we're not going to find a handler i.e. incorrect diagnostic type
     * specified, so set retStatus = ILLEGAL_PARAMETER
     */

    /* check diagnostic parameter has been specified */
    if (diagnostic_parameter != NULL)
    {
        /* call the diagnostic handlers in turn until we find one to handle the request
        * or we reach the end of the list */
        for ( i=0; i < f_next_free_entry; i++)
        {
            /* call the handler */
            handlerRetStatus = f_diagnostic_handlers[i](diagnostic_type, diagnostic_parameter);

            if ( handlerRetStatus == HANDLED_OK)
            {
                /* found handler and sucessfully got parameter */
                retStatus = OK;
                break;
            }
            else if ( handlerRetStatus == HANDLED_ERROR)
            {
                /* found handler, but couldn't get parameter */
                retStatus = ERROR;
                break;
            }
        } /* end for each diagnostic handler */
    } /* end if diagnostic parameter is not null */

    return retStatus;
}

/****************************************************************************
 *
 *  Function Name : SVM_DiagnosticsHandler
 *  Description   : This is the diagnostics handler for the Service Monitor.
 *
 *  Arguments In  : diagnotic_type  - The type of diagnostic parameter to get
 *
 *  Modifies      : diagnostic_parameter    - The returned parameter
 *  Returns       : HANDLED_OK if successful, NOT_HANDLED if undefined
 *                  diagnostic type or HANDLED_ERROR if parameter could not be obtained.
 *
 ******************************************************************************/
DIAG_HANDLER_STATUS SVM_DiagnosticsHandler(DIAGNOSTIC_TYPE diagnostic_type, DIAGNOSTIC_PARAMETER* diagnostic_parameter)
{
    DIAG_HANDLER_STATUS diag_ret_status = NOT_HANDLED;  /* initiialy assume not handled by us */
    CA_ATTRIBUTE        ca_attribute;

    /* process requested type*/
    switch (diagnostic_type)
    {
        case LAST_REPORTBACK_TIME:
        {
            if (CA_GetAttribute(CA_LAST_CALLBACK, &ca_attribute) != NULL)
            {
                /* now convert to NDS time */
                diagnostic_parameter->last_reportback_time.mutc =
                    (ULONG)((ca_attribute.ca_last_callback.tm_hour * 3600) +
                    (ca_attribute.ca_last_callback.tm_min * 60) +
                    (ca_attribute.ca_last_callback.tm_sec));

                YMDToMjd(&diagnostic_parameter->last_reportback_time.mjd,
                         (USHORT)ca_attribute.ca_last_callback.tm_year,
                         (UBYTE)ca_attribute.ca_last_callback.tm_mon,
                         (UBYTE)ca_attribute.ca_last_callback.tm_mday);
            }
            else
            {
                /* couldn't get last reportback time */
                diagnostic_parameter->last_reportback_time.mutc = 0;
                diagnostic_parameter->last_reportback_time.mjd = 0;
            }
            diag_ret_status = HANDLED_OK;
        }
        break;

        case LAST_REPORTBACK_STATUS:
        {
            if (CA_GetAttribute(CA_LAST_CALLBACK_STATUS, &ca_attribute) != NULL)
            {
                diagnostic_parameter->last_reportback_status = (CB_DIAG_STATUS)ca_attribute.ca_last_callback_status;
            }
            else
            {
                /* couldn't get last reportback status */
                diagnostic_parameter->last_reportback_status = CBD_NOT_INITIALISED;
            }
            diag_ret_status = HANDLED_OK;
        }
        break;

        case CA_SYSTEM_ID:
        {
            if(CA_GetAttribute(CA_CA_SYSTEM_ID, &ca_attribute) != NULL)
            {
                diagnostic_parameter->ca_system_id = ca_attribute.ca_system_id;
                diag_ret_status = HANDLED_OK;
            }
            else
            {
                /* couldn't get last ca system id */
                diag_ret_status = HANDLED_ERROR;
            }
        }
        break;
        
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
        case ACTIVE_SOURCE_CONNECTION_TYPE_SI:
        {
            diagnostic_parameter->front_end_source = GetRegisteredNULLConsDescPrimaryFrontEnd();
            if(diagnostic_parameter->front_end_source != INVALID_FRONTEND)
            {
                if(diagnostic_parameter->front_end_source == NWF_FRONTEND)
                {
                    diagnostic_parameter->front_end_source = IP_FRONTEND;
                }
                diag_ret_status = HANDLED_OK;
            }
        }
        break;

        case ACTIVE_SOURCE_CONNECTION_TYPE_HYBRID_SERVICE:
        {
            diagnostic_parameter->front_end_source = GetFrontEndForHybridService();
            if(diagnostic_parameter->front_end_source != INVALID_FRONTEND)
            {
                if(diagnostic_parameter->front_end_source == NWF_FRONTEND)
                {
                    diagnostic_parameter->front_end_source = IP_FRONTEND;
                }
                diag_ret_status = HANDLED_OK;
            }
        }
        break;
#endif /* ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY */

        case CA_CARD_ID:
        {
            if(CA_GetAttribute(CA_SMART_CARD_ID, &ca_attribute) != NULL)
            {
                diagnostic_parameter->ca_card_id = ca_attribute.ca_smart_card_id;
                diag_ret_status = HANDLED_OK;
            }
            else
            {
                /* couldn't get card id */
                diag_ret_status = HANDLED_ERROR;
            }
        }
        break;

        case CA_CARD_STATUS:
        {
            if(CA_GetAttribute(CA_SMART_CARD_STATUS, &ca_attribute) != NULL)
            {
                diagnostic_parameter->ca_card_status = ca_attribute.ca_smart_card_status;
                diag_ret_status = HANDLED_OK;
            }
            else
            {
                /* couldn't get last card status */
                diag_ret_status = HANDLED_ERROR;
            }
        }
        break;

        case DVBSI_NO_OF_TS_IN_BAT:
        {
            if(NumberOfTransportReferences(&diagnostic_parameter->dvbsi_no_of_ts_in_bat, BAT) == OK)
            {
                diag_ret_status = HANDLED_OK;
            }
            else
            {
                diag_ret_status = HANDLED_ERROR;
            }
        }
        break;

        case DVBSI_NO_OF_TS_IN_NIT:
        {
            if(NumberOfTransportReferences(&diagnostic_parameter->dvbsi_no_of_ts_in_nit , NIT) == OK)
            {
                diag_ret_status = HANDLED_OK;
            }
            else
            {
                diag_ret_status = HANDLED_ERROR;
            }
        }
        break;

        case VOD_STB_CATALOGUE_ID:
        {
            if(vod_diag_parameters.catalogue_id != INVALID_VOD_PARAMETER)
            {
                diagnostic_parameter->vod_catalogue_id = (USHORT) vod_diag_parameters.catalogue_id;
                diag_ret_status = HANDLED_OK;
            }
            else
            {
                diag_ret_status = HANDLED_ERROR;
            }
        }
        break;

        case VOD_LAST_SRM_SESSION_STATUS:
        {
            if(vod_diag_parameters.last_srm_session_status != INVALID_SHORT_VOD_PARAM)
            {
                diagnostic_parameter->vod_last_srm_session_status = vod_diag_parameters.last_srm_session_status;
                diag_ret_status = HANDLED_OK;
            }
            else
            {
                diag_ret_status = HANDLED_ERROR;
            }
        }
        break;

        case VOD_LAST_SRM_SESSION_ID:
        {
            if(vod_diag_parameters.last_srm_session_id[0] != '\0')
            {
                USHORT length_to_copy;

                length_to_copy = (USHORT)strlen((char *)vod_diag_parameters.last_srm_session_id);
                memcpy(diagnostic_parameter->vod_last_srm_session_id, vod_diag_parameters.last_srm_session_id,
                                                                length_to_copy);
                diagnostic_parameter->vod_last_srm_session_id[length_to_copy] = '\0';
                diag_ret_status = HANDLED_OK;
            }
            else
            {
                diag_ret_status = HANDLED_ERROR;
            }
        }
        break;

        case VOD_LAST_CONTROL_SESSION_STATUS:
        {
            if(vod_diag_parameters.last_control_session_status != INVALID_SHORT_VOD_PARAM)
            {
                diagnostic_parameter->vod_last_control_session_status = vod_diag_parameters.last_control_session_status;
                diag_ret_status = HANDLED_OK;
            }
            else
            {
                diag_ret_status = HANDLED_ERROR;
            }
        }
        break;

        case VOD_LAST_CONTROL_SESSION_ID:
        {
            if(vod_diag_parameters.last_control_session_id[0] != '\0')
            {
                USHORT length_to_copy;

                length_to_copy = (USHORT)strlen((char *)vod_diag_parameters.last_control_session_id);
                memcpy(diagnostic_parameter->vod_last_control_session_id, vod_diag_parameters.last_control_session_id,
                                                                length_to_copy);
                diagnostic_parameter->vod_last_control_session_id[length_to_copy] = '\0';
                diag_ret_status = HANDLED_OK;
            }
            else
            {
                diag_ret_status = HANDLED_ERROR;
            }
        }
        break;

        case VOD_START_OF_LAST_SESSION_DATE_AND_TIME:
        {
            if((vod_diag_parameters.start_of_last_session_data_and_time.mutc != 0)||
                                    (vod_diag_parameters.start_of_last_session_data_and_time.mjd != 0))
            {
                diagnostic_parameter->vod_start_of_last_session_data_and_time = vod_diag_parameters.start_of_last_session_data_and_time;
                diag_ret_status = HANDLED_OK;
            }
            else
            {
                diag_ret_status = HANDLED_ERROR;
            }
        }
        break;

        case VOD_END_OF_LAST_SESSION_DATE_AND_TIME:
        {
            if((vod_diag_parameters.end_of_last_session_data_and_time.mutc != 0)||
                                    (vod_diag_parameters.end_of_last_session_data_and_time.mjd != 0))
            {
                diagnostic_parameter->vod_end_of_last_session_data_and_time = vod_diag_parameters.end_of_last_session_data_and_time;
                diag_ret_status = HANDLED_OK;
            }
            else
            {
                diag_ret_status = HANDLED_ERROR;
            }
        }
        break;

        case VOD_SESSION_FAILURES_COUNT:
        {
            /* CQ 1268557-NDS: VOD session failures count is not shown as 0
               on Diagnostics screen On boot up.*/
            /* vod_diag_parameters.session_failures_count value 0 is also valid */
            diagnostic_parameter->vod_session_failures_count = vod_diag_parameters.session_failures_count;
            diag_ret_status = HANDLED_OK;
        }
        break;

        case VOD_LAST_MODULATION_TYPE:
        {
            if(vod_diag_parameters.vod_tuning_params.last_modulation_type != INVALID_SHORT_VOD_PARAM)
            {
                diagnostic_parameter->vod_last_modulation_type = (UBYTE) vod_diag_parameters.vod_tuning_params.last_modulation_type;
                diag_ret_status = HANDLED_OK;
            }
            else
            {
                diag_ret_status = HANDLED_ERROR;
            }
        }
        break;

        case VOD_LAST_FREQUENCY:
        {
            if(vod_diag_parameters.vod_tuning_params.last_frequency != INVALID_VOD_PARAMETER)
            {
                diagnostic_parameter->vod_last_frequency = vod_diag_parameters.vod_tuning_params.last_frequency;
                diag_ret_status = HANDLED_OK;
            }
            else
            {
                diag_ret_status = HANDLED_ERROR;
            }
        }
        break;

        case VOD_LAST_SYMBOL_RATE:
        {
            if(vod_diag_parameters.vod_tuning_params.last_symbol_rate != INVALID_VOD_PARAMETER)
            {
                diagnostic_parameter->vod_last_symbol_rate = vod_diag_parameters.vod_tuning_params.last_symbol_rate;
                diag_ret_status = HANDLED_OK;
            }
            else
            {
                diag_ret_status = HANDLED_ERROR;
            }
        }
        break;

        case VOD_LAST_TS_ID:
        {
            if(vod_diag_parameters.last_ts_id != INVALID_SHORT_VOD_PARAM)
            {
                diagnostic_parameter->vod_last_ts_id = (USHORT) vod_diag_parameters.last_ts_id;
                diag_ret_status = HANDLED_OK;
            }
            else
            {
                diag_ret_status = HANDLED_ERROR;
            }
        }
        break;

        case VOD_LAST_SERVICE_ID:
        {
            if(vod_diag_parameters.last_service_id != INVALID_SHORT_VOD_PARAM)
            {
                diagnostic_parameter->vod_last_service_id = (USHORT) vod_diag_parameters.last_service_id;
                diag_ret_status = HANDLED_OK;
            }
            else
            {
                diag_ret_status = HANDLED_ERROR;
            }
        }
        break;
        /*ULive01128936 */
        case VOD_SERVER_IP_ADDRESS :
        {
            if(vod_diag_parameters.vod_server_ip.address.IPv4_Address!= 0)
            {
                diagnostic_parameter->ip_address.type= vod_diag_parameters.vod_server_ip.type ;
                diagnostic_parameter->ip_address.address.IPv4_Address  = vod_diag_parameters.vod_server_ip.address.IPv4_Address ;
                diag_ret_status = HANDLED_OK;
            }
            else
            {
                diag_ret_status = HANDLED_ERROR;
            }
        }
        break;

        case VOD_SERVICE_GROUP_ID:
        {
            if(vod_diag_parameters.service_group_id != INVALID_VOD_PARAMETER)
            {
                diagnostic_parameter->vod_service_group_id = vod_diag_parameters.service_group_id;
                diag_ret_status = HANDLED_OK;
            }
            else
            {
                diag_ret_status = HANDLED_ERROR;
            }
        }
        break;
#ifdef HDTV
        case EEDID_DIAGNOSTICS:
        {

            if ((HdtvEEDIDDiagnostics(&diagnostic_parameter->eedid_diags) == OK))
            {
                    diag_ret_status = HANDLED_OK;
            }
            else
            {
                diag_ret_status = HANDLED_ERROR;
            }
        }
        break;

        case HDMI_DIAGNOSTICS:
        {
            if(GetHDMIDiags(&diagnostic_parameter->hdmi_diags) == OK)
            {
                diag_ret_status = HANDLED_OK;
            }
            else
            {
                diag_ret_status = HANDLED_ERROR;
            }
        }
        break;

#ifdef ENABLE_HDMI_CEC_SUPPORT
        case HDMI_CEC_DIAGNOSTICS:
        {
            if(GetHDMICECDiags(&diagnostic_parameter->hdmi_cec_diags) == OK)
            {
                diag_ret_status = HANDLED_OK;
            }
            else
            {
                diag_ret_status = HANDLED_ERROR;
            }
        }
        break;
#endif /* ENABLE_HDMI_CEC_SUPPORT */
#endif /*HDTV*/
#ifdef ENABLE_MEDIA_GATEWAY  
        case GW_NUM_CLIENT_CONNECTED:
        {
            if(SVM_GetNumRemoteClients(diagnostic_parameter->diag_remote_client.num_client_connected) == OK)
            {
                diag_ret_status = HANDLED_OK;
            }
            else
            {
                diag_ret_status = HANDLED_ERROR;
            }
        }
        break;
        case GW_REMOTE_CLIENT_INFO:
        {
            if(SVM_GetRemoteClientsInfo(diagnostic_parameter->diag_remote_client.num_client_connected,diagnostic_parameter->diag_remote_client.remote_client_info) == OK)
            {
                diag_ret_status = HANDLED_OK;
            }
            else
            {
                diag_ret_status = HANDLED_ERROR;
            }
        }
        break;
#endif /*ENABLE_MEDIA_GATEWAY */
        default:
        break;
    }
    return diag_ret_status;
}

/******************************************************************************
 *
 *  Function Name : CORE_SetLastReportBackStatus
 *  Description   : Called by the ReturnPath _Connect, _Send, _Receive and
 *                  _Disconnect functions to register their return states during
 *                    callbacks. This function then implements a state machine to
 *                  convert these states into a meaningful callback diagnostic.
 *
 *  Arguments In  : rp_op_type - the return path operation which made the call.
 *                  rp_op_status - the status from the return path operation.
 *  Modifies      : casm_attributes.last_reportback_stat.
 *  Returns       : Nothing.
 *
 ******************************************************************************/

USHORT CORE_GetReportBackDiagStatus(
                            USHORT              prev_status,
                            RETURNPATH_OP_TYPE  rp_op_type,
                            CBS_STATUS          rp_op_status)
{
    CB_DIAG_STATUS      cbd_status;

    cbd_status = (CB_DIAG_STATUS)prev_status;

    /* When callback fails in any one of the three(CONNECT,SEND & RECEIVE) return
       path operation types then reportback_status was updated with return state of
       final operation type at the end of reportback process. But it has to updated
       with exact reason of failure. This piece of code moved inside to update the
       reportback_status only when diagnostics callback status will be updated. */

    switch (rp_op_type)
    {
        case RETPATH_CONNECT:
            reportback_status = rp_op_status;

            switch (rp_op_status)
            {
                case CBS_INITIALISED:
                    cbd_status = CBD_CALLBACK_INITIALISED;
                    break;
                case CBS_STATUS_OK:
                    cbd_status = CBD_CONNECTED_OK;
                    break;
                case  CBS_MODEM_ACCESS_ERROR:
                    cbd_status = CBD_MODEM_ACCESS_ERROR;
                    break;
                case  CBS_MODEM_RESET_ERROR:
                    cbd_status = CBD_MODEM_RESET_ERROR;
                    break;
                case  CBS_MODEM_NO_CARRIER:
                    cbd_status = CBD_MODEM_NO_CARRIER;
                    break;
                case  CBS_MODEM_NO_DIALTONE:
                    cbd_status = CBD_MODEM_NO_DIALTONE;
                    break;
                case  CBS_MODEM_BUSY:
                    cbd_status = CBD_MODEM_BUSY;
                    break;
                case  CBS_MODEM_NO_ANSWER:
                    cbd_status = CBD_MODEM_NO_ANSWER;
                    break;
                case  CBS_MODEM_DIAL_ERROR:
                    cbd_status = CBD_MODEM_DIAL_ERROR;
                    break;
                case  CBS_INVALID_PROTOCOL:
                    cbd_status = CBD_INVALID_PROTOCOL;
                    break;
                case  CBS_LINK_IN_USE:
                    cbd_status = CBD_LINK_IN_USE;
                    break;
                default:
                    cbd_status = CBD_FAILED_ON_CONNECT;
                    break;
            }
            break;
       case RETPATH_SEND:
            if ((prev_status == (USHORT)CBD_CONNECTED_OK) &&
                (rp_op_status != CBS_STATUS_OK))
            {
                reportback_status = rp_op_status;
                cbd_status = CBD_FAILED_ON_SEND;
            } /* CQ963283 */
            else if((rp_op_status == CBS_STATUS_OK) &&
                    (prev_status == (USHORT)CBD_FAILED_ON_SEND))
            {
                /* Updating the cbd_status & reportback_status for the case
                   of retry mechanism from client */
                cbd_status = CBD_CONNECTED_OK;
                reportback_status = rp_op_status;
            }
            break;
       case RETPATH_RECEIVE:
            if ((prev_status == (USHORT)CBD_CONNECTED_OK) &&
                (rp_op_status != CBS_STATUS_OK))
            {
                reportback_status = rp_op_status;

                switch (rp_op_status)
                {
                    case CBS_CARRIER_DROPED:
                        cbd_status = CBD_CARRIER_DROPPED;
                        break;
                    case CBS_TIMEOUT_EXCEEDED:
                        cbd_status = CBD_TIMEOUT_EXCEEDED;
                        break;
                    default:
                        cbd_status = CBD_FAILED_ON_RECEIVE;
                        break;
                }
            } /* CQ963283 */
            else if((rp_op_status == CBS_STATUS_OK) &&
                    ((prev_status == (USHORT)CBD_CARRIER_DROPPED) ||
                     (prev_status == (USHORT)CBD_TIMEOUT_EXCEEDED) ||
                     (prev_status == (USHORT)CBD_FAILED_ON_RECEIVE)))
            {
                /* Updating the cbd_status & reportback_status for the case
                   of retry mechanism from client */
                cbd_status = CBD_CONNECTED_OK;
                reportback_status = rp_op_status;
            }
            break;
       case RETPATH_DISCONNECT:
            if ((prev_status == (USHORT)CBD_CONNECTED_OK) ||
                ((rp_op_status == CBS_STATUS_OK) &&
                 (prev_status == (USHORT)CBD_FAILED_ON_DISCONNECT)))
            {
                reportback_status = rp_op_status;

                if (rp_op_status != CBS_STATUS_OK)
                {
                    cbd_status = CBD_FAILED_ON_DISCONNECT;
                }
                else
                {
                    cbd_status = CBD_COMPLETED_OK;
                }
            }
            break;
       default:
              break;
    }

    return ((USHORT)cbd_status);
}

#ifdef TEMPERATURE_CONTROL

/****************************************************************************
 *
 *  Function Name : SetAlarmTemperatureThreshold
 *  Description   : Sets the alarm temperature warning threshold
 *
 *  Arguments In  : HDI_DEVICE_TYPE
 *                : pointer to HDI_TEMPERATURE_EXCEEDED
 *
 *  Modifies      : nothing
 *  Returns       : void
 *
 ******************************************************************************/
static void SetAlarmTemperatureThreshold(HDI_DEVICE_TYPE device_type,
                                         HDI_TEMPERATURE_EXCEEDED *threshold)
{
    DIAGNOSTIC_INFO diag_info;

    diag_info.device_type = device_type;
    diag_info.diagnostic_type.temperature_information_p = threshold;
    (void)HDIDiagnosticsControl(HDI_SET_TEMPERATURE, device_type, 0U, &diag_info);
}

/****************************************************************************
 *
 *  Function Name : ActionDiagnosticAlarm
 *  Description   : Process HDI event HDI_EV_DIAGNOSTIC_ALARM
 *
 *  Arguments In  : HDI_PL_DIAGNOSTIC_ALARM
 *
 *  Modifies      : CPU & HDD: dev_temperature_warning, temp_warning_counter,
 *                             api_temp_warn
 *  Returns       : OK
 *
 ******************************************************************************/
STATUS ActionDiagnosticAlarm(void *payload)
{
        HDI_PL_DIAGNOSTIC_ALARM *pl_diag_alarm = (HDI_PL_DIAGNOSTIC_ALARM *)payload;
        PL_TEMPERATURE_WARNING pl_temp_warning;
        ULONG timer_id; /* not used */
        USHORT *p_api_temp_warn = NULL;
        BOOLEAN *p_temperature_warning = NULL;
        ULONG *p_temp_warning_counter = NULL;
        DEVICE_TEMPERATURE_SUPPORT *p_temperature = NULL;
        USHORT cpu_temperature_threshold = 0;
#ifdef CPU_MINIMUM_TEMPERATURE_CONTROL
        ULONG WarningTimerInterval = 0;
#endif

        do
        {
                /* If the temperature threshold is crossing for HDD */
                    if(pl_diag_alarm->device_type == HDI_HDD)
                    {
                            TEMP_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionDiagnosticAlarm", "Diagnostics alarm for HDD device"));
                            p_api_temp_warn = (USHORT *)&(dev_temperture_info[HDD].api_temp_warn);
                            p_temperature = &(dev_temperature_support[HDD]);
                            p_temperature_warning = &(dev_temperture_info[HDD].dev_temperature_warning);
                            p_temp_warning_counter = &(dev_temperture_info[HDD].temp_warning_counter);
                    }
                    /* If the temperature threshold is crossing for CPU */
                    else if(pl_diag_alarm->device_type == HDI_CPU)
                    {
                            TEMP_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionDiagnosticAlarm", "Diagnostics alarm for CPU device"));
                            p_api_temp_warn = (USHORT *)&(dev_temperture_info[CPU].api_temp_warn);
                            p_temperature = &(dev_temperature_support[CPU]);
                            p_temperature_warning = &(dev_temperture_info[CPU].dev_temperature_warning);
                            p_temp_warning_counter = &(dev_temperture_info[CPU].temp_warning_counter);
                    }
                    else
                    {
                            TEMP_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"ActionDiagnosticAlarm", "ERROR! Diagnostics alarm for device type %d", pl_diag_alarm->device_type));
                            break;
                    }
                    if (*p_api_temp_warn == (USHORT)TEMP_WARNING_OFF)
                    {
                        /* First event -> Notify EPG */
                        *p_api_temp_warn = (USHORT)TEMP_WARNING_ON;
                        SetThermalDeviceNo(pl_diag_alarm->device_type,pl_diag_alarm->device_no);
                        pl_temp_warning.temperature_warning = (UBYTE)TEMP_WARNING_ON;
                        /* Providing proper temperature to the Engine otherwise Setting to INVALID_TEMPERATURE as the threshold is crossed */
                        pl_temp_warning.cpu_temperature = (pl_diag_alarm->device_type == HDI_CPU) ?\
                        pl_diag_alarm->alarm_type.temperature_exceeded.temperature : INVALID_TEMPERATURE;
                        pl_temp_warning.hdd_temperature = (pl_diag_alarm->device_type == HDI_HDD) ?\
                        pl_diag_alarm->alarm_type.temperature_exceeded.temperature : INVALID_TEMPERATURE;
                        pl_temp_warning.device_number = pl_diag_alarm->device_no;
                        pl_temp_warning.device_type  = (pl_diag_alarm->device_type == HDI_HDD) ?\
                        (UBYTE)DEVICE_HARD_DISK_DRIVE : (UBYTE)DEVICE_BOARD;

                        (void)OSQEasyPostDlyLoop(&pl_temp_warning,
                                        (UBYTE)sizeof(pl_temp_warning),
                                            APP_EV_QUEUE,
                                            SVM_TASK,
                                            APP_TASK,
                                            EV_TEMPERATURE_WARNING,
                                            SVM_API_WAIT_TICKS,
                                            SVM_API_TRY_TIMES);

                    /* Initialise hdi flag and counter */
                    *p_temperature_warning = FALSE;

                    /* Initialise the counter, Once it reaches the max value
                     * inform the Apllication for SHUTDOWN
                     */
                    *p_temp_warning_counter = 0UL;

                    /* Start periodic timer to check temp status */
#ifndef CPU_MINIMUM_TEMPERATURE_CONTROL
                    (void)TimerSetTimerEx(&timer_id, TEMP_WARNING_TIMER, SVM_EV_QUEUE, SVM_TASK,
                                    SVM_TASK, (pl_diag_alarm->device_type == HDI_HDD) ?
                                        SVM_EV_CHECK_TEMP_WARN_HDD : SVM_EV_CHECK_TEMP_WARN_CPU);
#else
                    WarningTimerInterval = (pl_diag_alarm->device_type == HDI_HDD) ? TEMP_WARNING_TIMER :CLIENT_GetHDD_CPU_Temperature_CheckWarn_TimeInterval();
                    (void)TimerSetTimerEx(&timer_id, WarningTimerInterval, SVM_EV_QUEUE, SVM_TASK,
                                    SVM_TASK, (pl_diag_alarm->device_type == HDI_HDD) ?
                                        SVM_EV_CHECK_TEMP_WARN_HDD : SVM_EV_CHECK_TEMP_WARN_CPU);
#endif
                    TEMP_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionDiagnosticAlarm", "Temperature warning ON - Notify EPG"));

                    /* Reduce the TEMPERATURE_THRESHOLD */
                    p_temperature->current.temperature = pl_diag_alarm->alarm_type.temperature_exceeded.temperature;
                    TEMP_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionDiagnosticAlarm", "threshold.temperature=%d  manufacture threshold=%d",p_temperature->threshold.temperature,p_temperature->manufacturers_threshold.temperature));
                    if (p_temperature->threshold.temperature >= p_temperature->manufacturers_threshold.temperature)
                    {
                        TEMP_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionDiagnosticAlarm", "Temperature alarm %u degrees Kelvin", p_temperature->current.temperature));
                        if((cpu_temperature_threshold = CLIENT_GetCpuTemperatureAlarmThresholdValue()) == 0)
                        {
#ifndef CPU_MINIMUM_TEMPERATURE_CONTROL
                            p_temperature->threshold.temperature = p_temperature->manufacturers_threshold.temperature
                                                - TEMPERATURE_THRESHOLD_REDUCTION;
#else
                            p_temperature->threshold.temperature = (pl_diag_alarm->device_type == HDI_HDD) ? p_temperature->manufacturers_threshold.temperature -TEMPERATURE_THRESHOLD_REDUCTION:p_temperature->manufacturers_threshold.temperature;
#endif
                        }
                        else
                        {
#ifndef CPU_MINIMUM_TEMPERATURE_CONTROL
                            p_temperature->threshold.temperature = cpu_temperature_threshold - TEMPERATURE_THRESHOLD_REDUCTION; 
#else
                            p_temperature->threshold.temperature = (pl_diag_alarm->device_type == HDI_HDD) ? p_temperature->manufacturers_threshold.temperature -TEMPERATURE_THRESHOLD_REDUCTION:cpu_temperature_threshold;
#endif
                        }
                        TEMP_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionDiagnosticAlarm", "Temperature threshold %u degrees in Kelvin", p_temperature->threshold.temperature));
                        SetAlarmTemperatureThreshold((pl_diag_alarm->device_type == HDI_HDD) ? HDI_HDD : HDI_CPU,&p_temperature->threshold);
                    }
                }
                else    /* EPG has been already notified */
                {
                    *p_temperature_warning = TRUE;
                }
        }while(0);
    /* Set threshold as hardware spec minus TEMPERATURE_THRESHOLD_REDUCTION degrees
       to avoid OSDs on/off/on/off... */
    return OK;
}

/****************************************************************************
 *
 *  Function Name : ActionCheckHDDTemperatureWarning
 *  Description   : Process SVM_EV_CHECK_TEMP_WARN_HDD. Checks periodically
 *                  if temperature is still exceeding the maximum or if situation
 *                  has recovered.
 *
 *  Arguments In  : payload (not used)
 *
 *  Modifies      : HDD:dev_temperature_warning, temp_warning_counter, api_temp_warn
 *  Returns       : OK
 *
 ******************************************************************************/
STATUS ActionCheckHDDTemperatureWarning(void *payload)
{
    PL_TEMPERATURE_WARNING pl_temp_warning = {0};
    ULONG timer_id; /* not used */
    ULONG hdd_temp;
    STATUS status;
#ifdef CPU_MINIMUM_TEMPERATURE_CONTROL
    ULONG WarningTimerInterval = 0;
#endif

    status = GetDeviceTemperature(HDI_HDD, &hdd_temp);

    if (status == OK)
    {
        pl_temp_warning.hdd_temperature = hdd_temp;
    }
    else
    {
        /* Handling the worst scenario */
        pl_temp_warning.hdd_temperature = DEFAULT_TEMPERATURE_THRESHOLD;
    }

    pl_temp_warning.device_number = GetThermalDeviceNo(HDI_HDD);
    pl_temp_warning.device_type  = (UBYTE)DEVICE_HARD_DISK_DRIVE;

    if (dev_temperture_info[HDD].dev_temperature_warning == TRUE)    /* still in temp warning */
    {
        dev_temperture_info[HDD].temp_warning_counter++;
        dev_temperture_info[HDD].dev_temperature_warning = FALSE;

        /* if we have reached maximum time above max temperature, reset box */
        if(dev_temperture_info[HDD].temp_warning_counter == (ULONG)MAX_COUNT_CHECK_BEFORE_RESET)
        {

            dev_temperture_info[HDD].api_temp_warn = TEMP_SHUTDOWN;
            pl_temp_warning.temperature_warning = (UBYTE)TEMP_SHUTDOWN;

            /* Notify EPG to reset STB */
            (void)OSQEasyPostDlyLoop(&pl_temp_warning,
                                     (UBYTE)sizeof(pl_temp_warning),
                                     APP_EV_QUEUE,
                                     SVM_TASK,
                                     APP_TASK,
                                     EV_TEMPERATURE_WARNING,
                                     SVM_API_WAIT_TICKS,
                                     SVM_API_TRY_TIMES);

        }
        else    /* set timer again to carry on testing */
        {
            /* Keep periodic timer to check temp status */
            (void)TimerSetTimerEx(&timer_id, TEMP_WARNING_TIMER, SVM_EV_QUEUE, SVM_TASK,
                                SVM_TASK, SVM_EV_CHECK_TEMP_WARN_HDD);
#ifdef CPU_MINIMUM_TEMPERATURE_CONTROL
            TEMP_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCheckCPUTemperatureWarning", "HDD Temperature inbetween low and high threshold - CPU %d  threshold %d degrees Kelvin", pl_temp_warning.cpu_temperature,CLIENT_GetCpuTemperatureAlarmThresholdValue()));
            pl_temp_warning.temperature_warning = (UBYTE)TEMP_WARNING_ON;
            (void)OSQEasyPostDlyLoop(&pl_temp_warning,
                                            (UBYTE)sizeof(pl_temp_warning),
                                            APP_EV_QUEUE,
                                            SVM_TASK,
                                            APP_TASK,
                                            EV_TEMPERATURE_WARNING,
                                            SVM_API_WAIT_TICKS,
                                            SVM_API_TRY_TIMES);
#endif            

            TEMP_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCheckHDDTemperatureWarning", "HDI Temperature warning ON and STB requires Reset. "));
        }
    }
    else    /* Not in temp warning any more - notify EPG */
    {
        dev_temperture_info[HDD].api_temp_warn  = TEMP_WARNING_OFF;
        dev_temperture_info[HDD].temp_warning_counter = 0UL; /*Reinitializing HDD Counter*/
        pl_temp_warning.temperature_warning = (UBYTE)TEMP_WARNING_OFF;

        (void)OSQEasyPostDlyLoop(&pl_temp_warning,
                                 (UBYTE)sizeof(pl_temp_warning),
                                 APP_EV_QUEUE,
                                 SVM_TASK,
                                 APP_TASK,
                                 EV_TEMPERATURE_WARNING,
                                 SVM_API_WAIT_TICKS,
                                 SVM_API_TRY_TIMES);

        /* Recover original threshold as specified by manufacturer */
        if (dev_temperature_support[HDD].supported == TRUE)
        {
            dev_temperature_support[HDD].threshold.temperature = dev_temperature_support[HDD].manufacturers_threshold.temperature;
            SetAlarmTemperatureThreshold(HDI_HDD, &(dev_temperature_support[HDD].threshold));
        }

        TEMP_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCheckHDDTemperatureWarning", "HDI Temperature warning OFF - Notify EPG"));
    }

    return OK;
}

/****************************************************************************
 *
 *  Function Name : ActionCheckCPUTemperatureWarning
 *  Description   : Process SVM_EV_CHECK_TEMP_WARN_HDD. Checks periodically
 *                  if temperature is still exceeding the maximum or if situation
 *                  has recovered.
 *
 *  Arguments In  : payload (not used)
 *
 *  Modifies      : CPU: dev_temperature_warning, temp_warning_counter, api_temp_warn
 *  Returns       : OK
 *
 ******************************************************************************/
STATUS ActionCheckCPUTemperatureWarning(void *payload)
{
    PL_TEMPERATURE_WARNING pl_temp_warning = {0};
    ULONG timer_id; /* not used */
    ULONG cpu_temp;
    STATUS status;
    USHORT cpu_temperature_threshold = 0;
#ifdef CPU_MINIMUM_TEMPERATURE_CONTROL
    ULONG WarningTimerInterval = 0;
#endif

    status = GetDeviceTemperature(HDI_CPU, &cpu_temp);

    if (status == OK)
    {
        pl_temp_warning.cpu_temperature = cpu_temp;
    }
    else
    {
        /* Handling the worst scenario */
        pl_temp_warning.cpu_temperature = DEFAULT_TEMPERATURE_THRESHOLD;
    }

    pl_temp_warning.device_number = GetThermalDeviceNo(HDI_CPU);
    pl_temp_warning.device_type  = (UBYTE)DEVICE_BOARD;

    if (dev_temperture_info[CPU].dev_temperature_warning == TRUE)    /* still in temp warning */
    {
        dev_temperture_info[CPU].temp_warning_counter++;
        dev_temperture_info[CPU].dev_temperature_warning = FALSE;

        /* if we have reached maximum time above max temperature, reset box */
#ifndef CPU_MINIMUM_TEMPERATURE_CONTROL
        if(dev_temperture_info[CPU].temp_warning_counter == (ULONG)MAX_COUNT_CHECK_BEFORE_RESET)
#else
        if((pl_temp_warning.cpu_temperature >= CLIENT_GetCpuTemperatureAlarmThresholdValue()))
#endif
        {
#ifdef CPU_MINIMUM_TEMPERATURE_CONTROL
        TEMP_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCheckCPUTemperatureWarning", "Temperature CPU %d  threshold %d degrees Kelvin", pl_temp_warning.cpu_temperature,CLIENT_GetCpuTemperatureAlarmThresholdValue()));
#endif
            dev_temperture_info[CPU].api_temp_warn = TEMP_SHUTDOWN;
            pl_temp_warning.temperature_warning = (UBYTE)TEMP_SHUTDOWN;

            /* Notify EPG to reset STB */
            (void)OSQEasyPostDlyLoop(&pl_temp_warning,
                                     (UBYTE)sizeof(pl_temp_warning),
                                     APP_EV_QUEUE,
                                     SVM_TASK,
                                     APP_TASK,
                                     EV_TEMPERATURE_WARNING,
                                     SVM_API_WAIT_TICKS,
                                     SVM_API_TRY_TIMES);

        }
        else    /* set timer again to carry on testing */
        {
            /* Keep periodic timer to check temp status */
#ifndef CPU_MINIMUM_TEMPERATURE_CONTROL
            (void)TimerSetTimerEx(&timer_id, TEMP_WARNING_TIMER, SVM_EV_QUEUE, SVM_TASK,
                                SVM_TASK, SVM_EV_CHECK_TEMP_WARN_CPU);
#else
            WarningTimerInterval = CLIENT_GetHDD_CPU_Temperature_CheckWarn_TimeInterval();
            (void)TimerSetTimerEx(&timer_id, WarningTimerInterval, SVM_EV_QUEUE, SVM_TASK,
                                SVM_TASK, SVM_EV_CHECK_TEMP_WARN_CPU);
            TEMP_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCheckCPUTemperatureWarning", "Temperature inbetween low and high threshold - CPU %d  threshold %d degrees Kelvin", pl_temp_warning.cpu_temperature,CLIENT_GetCpuTemperatureAlarmThresholdValue()));
            pl_temp_warning.temperature_warning = (UBYTE)TEMP_WARNING_ON;
            (void)OSQEasyPostDlyLoop(&pl_temp_warning,
                                            (UBYTE)sizeof(pl_temp_warning),
                                            APP_EV_QUEUE,
                                            SVM_TASK,
                                            APP_TASK,
                                            EV_TEMPERATURE_WARNING,
                                            SVM_API_WAIT_TICKS,
                                            SVM_API_TRY_TIMES);
#endif
            TEMP_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCheckCPUTemperatureWarning", "HDI Temperature warning ON and STB requires Reset. "));
        }
    }
    else    /* Not in temp warning any more - notify EPG */
    {
        dev_temperture_info[CPU].api_temp_warn = TEMP_WARNING_OFF;
        dev_temperture_info[CPU].temp_warning_counter = 0UL;/*Reinitializing HDD Counter*/
        pl_temp_warning.temperature_warning = (UBYTE)TEMP_WARNING_OFF;

        (void)OSQEasyPostDlyLoop(&pl_temp_warning,
                                 (UBYTE)sizeof(pl_temp_warning),
                                 APP_EV_QUEUE,
                                 SVM_TASK,
                                 APP_TASK,
                                 EV_TEMPERATURE_WARNING,
                                 SVM_API_WAIT_TICKS,
                                 SVM_API_TRY_TIMES);

        /* Recover original threshold as specified by manufacturer */

        if (dev_temperature_support[CPU].supported == TRUE)
        {
#ifndef CPU_MINIMUM_TEMPERATURE_CONTROL
            if((cpu_temperature_threshold = CLIENT_GetCpuTemperatureAlarmThresholdValue()) == 0)
#else
            if((cpu_temperature_threshold = CLIENT_GetCpuTemperatureAlarmLowThresholdValue()) == 0)
#endif
            {
                dev_temperature_support[CPU].threshold.temperature = dev_temperature_support[CPU].manufacturers_threshold.temperature;
            }
            else
            {
                dev_temperature_support[CPU].threshold.temperature = cpu_temperature_threshold;
            }
#ifdef CPU_MINIMUM_TEMPERATURE_CONTROL
            TEMP_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCheckCPUTemperatureWarning","threshold.temperature %d",dev_temperature_support[CPU].threshold));
#endif
            SetAlarmTemperatureThreshold(HDI_CPU, &(dev_temperature_support[CPU].threshold));
        }

        TEMP_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCheckCPUTemperatureWarning", "HDI Temperature warning OFF - Notify EPG"));
    }

    return OK;
}


/****************************************************************************
 *
 *  Function Name : CheckStartUpTemperature
 *  Description   : Holds the middleware if temperature exceeds the threshold
 *                  till it recovers or user presses power key in front pannel
 *                  or in remote control
 *  Arguments In  : None
 *  Modifies      : f_middleware_held_by_temp
 *  Returns       : standby required: TRUE/FALSE
 *
 ******************************************************************************/
BOOLEAN CheckStartUpTemperature(void)
{
    DIAGNOSTIC_INFO diag_info;
    BOOLEAN hold_middleware = FALSE;
    BOOLEAN change_standby = FALSE;
    HDI_STATUS cpu_status;
    HDI_STATUS hdd_status;
    BOOLEAN fp_temp_warn_on = FALSE;
    ULONG cpu_manf_threshold = 0;
    ULONG hdd_manf_threshold = 0;
    STATUS status = NOT_OK;
    HDI_DEVICE_TYPE  device_type = HDI_HDD;
    USHORT cpu_temperature_threshold = 0;
#ifdef CPU_MINIMUM_TEMPERATURE_CONTROL
    ULONG cpu_manf_low_threshold = 0;
#endif

#ifdef HDD_TEMPERATURE_ALARM_CONTROL
    USHORT hdd_temperature_threshold = 0;
#endif

    diag_info.device_type = HDI_CPU;
    diag_info.diagnostic_type.temperature_information_p = &(dev_temperature_support[CPU].manufacturers_threshold);
    cpu_status = HDIDiagnosticsControl(HDI_GET_TEMPERATURE_THRESHOLD, HDI_CPU, 0U, &diag_info);
    if (cpu_status == HARDWARE_RESTRICTION)
    {
        dev_temperature_support[CPU].supported = FALSE;
    }

    diag_info.device_type = HDI_HDD;
    diag_info.diagnostic_type.temperature_information_p = &(dev_temperature_support[HDD].manufacturers_threshold);
    hdd_status = HDIDiagnosticsControl(HDI_GET_TEMPERATURE_THRESHOLD, HDI_HDD, 0U, &diag_info);
    if (hdd_status == HARDWARE_RESTRICTION)
    {
        dev_temperature_support[HDD].supported = FALSE;
    }

    if((cpu_temperature_threshold = CLIENT_GetCpuTemperatureAlarmThresholdValue()) == 0)
    {
        cpu_manf_threshold = dev_temperature_support[CPU].manufacturers_threshold.temperature;
        hdd_manf_threshold = dev_temperature_support[HDD].manufacturers_threshold.temperature;
    }
    else
    {
        cpu_manf_threshold = cpu_temperature_threshold;
    }
#ifdef HDD_TEMPERATURE_ALARM_CONTROL
    if((hdd_temperature_threshold = CLIENT_GetHDDTemperatureAlarmThresholdValue()) == 0)
    {
        hdd_manf_threshold = dev_temperature_support[HDD].manufacturers_threshold.temperature;
    }
    else
    {
        hdd_manf_threshold = hdd_temperature_threshold;
    }
#endif

#ifdef CPU_MINIMUM_TEMPERATURE_CONTROL
        cpu_manf_low_threshold = CLIENT_GetCpuTemperatureAlarmLowThresholdValue();
        TEMP_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckStartUpTemperature", "Temperature CPU low threshold %d in degrees Kelvin",cpu_manf_low_threshold));					
#endif
    if ((cpu_status == OK) || (hdd_status == OK))
    {
        do
        {
            hold_middleware = FALSE;

            if (cpu_status == OK)
            {
                diag_info.device_type = HDI_CPU;
                diag_info.diagnostic_type.temperature_information_p = &(dev_temperature_support[CPU].current);
                cpu_status = HDIDiagnosticsControl(HDI_GET_TEMPERATURE, HDI_CPU, 0U, &diag_info);
            }

            if (hdd_status == OK)
            {
                diag_info.device_type = HDI_HDD;
                diag_info.diagnostic_type.temperature_information_p = &(dev_temperature_support[HDD].current);
                hdd_status = HDIDiagnosticsControl(HDI_GET_TEMPERATURE, HDI_HDD, 0U, &diag_info);
            }


            if (((cpu_status == OK) &&
                 (dev_temperature_support[CPU].current.temperature >= cpu_manf_threshold)) ||
                ((hdd_status == OK) &&
                 (dev_temperature_support[HDD].current.temperature >= hdd_manf_threshold)))
            {
                  /*ULive01262399*/
#ifndef CPU_MINIMUM_TEMPERATURE_CONTROL
                if(((hdd_status == OK) && (dev_temperature_support[HDD].current.temperature >= hdd_manf_threshold)))
                {
                    device_type = HDI_HDD;
                }
                else
                {
                    device_type = HDI_CPU;
                }
#else
                if(((cpu_status == OK) && (dev_temperature_support[CPU].current.temperature >= cpu_manf_threshold)))
                {
                    device_type = HDI_CPU;
                    /* CPU Thermal shutdown scenario: If temperature is >= higher threshold STB should go to passive standby mode */
                    TEMP_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckStartUpTemperature", "Temperature CPU Exceeded %d degrees Kelvin",dev_temperature_support[CPU].current.temperature ));
                    change_standby = FALSE;
                    OSTimeDly(100U);
                    cpu_thermal_shutdown_standby_flag = TRUE;
                    break;
                }
                else
                {
                    device_type = HDI_HDD;
                }

#endif
                if (f_startup_standby_key == FALSE)
                {

                    if (fp_temp_warn_on == FALSE)
                    {
                        /* Reduce the threshold temperature on shutdown */
                        cpu_manf_threshold -= (TEMPERATURE_THRESHOLD_REDUCTION - 1);
                        hdd_manf_threshold -= (TEMPERATURE_THRESHOLD_REDUCTION - 1);

                        fp_temp_warn_on = TRUE;

                        status = DisplayFrontPanel_TempWarn(device_type);
                        if(status != OK)
                        {
                            status = HDISetLEDRingBehaviour(HDI_LED_THERMAL_SHUT, 100);
                            if(status != OK){
                                status = HDIActivateFrontPanelLED(FP_TEMP_WARN_LED, TRUE);
                                if(status != OK)
                                {
                                    TEMP_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckStartUpTemperature","Front Panel indicators Failed"));
                                }
                            }
                            
                        }
                    }

                    hold_middleware = TRUE;
                    OSTimeDly(100U); /* 1 second */
                }
                else
                {
                    /* Make sure box doesn't start up in stand-by */
                    change_standby = TRUE;
                }
            }
#ifdef CPU_MINIMUM_TEMPERATURE_CONTROL
            /* CPU Thermal shutdown scenario: If temperature is >= lower threshold STB should go to power pause mode with LED blinking*/
            else if ((cpu_status == OK) &&
                    (dev_temperature_support[CPU].current.temperature >= (cpu_manf_low_threshold - 1))) //Reducing 1 degree from lower threshold to avoid frequent on off.
                    {
                          TEMP_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckStartUpTemperature","Current CPU  temperature %d",dev_temperature_support[CPU].current.temperature));
                            hold_middleware = TRUE;
                            OSTimeDly(100U); /* 1 second */
                            BlinkLEDSForCpuThermalShutdown();
                    }
                    else
                    {
                        if (f_startup_standby_key != FALSE)
                        {
                            change_standby = TRUE;
                        }
                        hold_middleware = FALSE;
                        fp_temp_warn_on = FALSE;
                    }
#endif
        } while (hold_middleware == TRUE);
    }

    /* Default the temperature warning threshold to the manufacturers threshold
       temperature and enable temperature warning notifications from drivers */

    if (dev_temperature_support[CPU].supported == TRUE)
    {
#ifndef CPU_MINIMUM_TEMPERATURE_CONTROL
            if((cpu_temperature_threshold = CLIENT_GetCpuTemperatureAlarmThresholdValue()) == 0)
            {
                dev_temperature_support[CPU].threshold.temperature = dev_temperature_support[CPU].manufacturers_threshold.temperature;
            }
#else
            if((cpu_temperature_threshold = CLIENT_GetCpuTemperatureAlarmLowThresholdValue()) == 0)
            {
                dev_temperature_support[CPU].threshold.temperature = dev_temperature_support[CPU].manufacturers_threshold.temperature;
            }
#endif
            else
            {
                dev_temperature_support[CPU].threshold.temperature = cpu_temperature_threshold;
            }
            TEMP_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckStartUpTemperature","CPU  threshold temperature %d",dev_temperature_support[CPU].threshold.temperature));
           SetAlarmTemperatureThreshold(HDI_CPU, &(dev_temperature_support[CPU].threshold));
    }

    if (dev_temperature_support[HDD].supported == TRUE)
    {
#ifdef HDD_TEMPERATURE_ALARM_CONTROL
        dev_temperature_support[HDD].threshold.temperature = hdd_manf_threshold;
#else
        dev_temperature_support[HDD].threshold.temperature = dev_temperature_support[HDD].manufacturers_threshold.temperature;
#endif
        SetAlarmTemperatureThreshold(HDI_HDD, &(dev_temperature_support[HDD].threshold));
    }

    /* keys can be posted to EPG from this point on */
    f_middleware_held_by_temp = FALSE;

    if (fp_temp_warn_on == TRUE) /*temperature came below the threshold*/
    {
            HDIClearFrontPanelText(0);                  /*Removing the temperature warning from VFD*/
            HDISetLEDRingBehaviour(HDI_LED_STOP, 100);  /*Stop the LED Ringing*/
            HDIActivateFrontPanelLED(FP_TEMP_WARN_LED, FALSE);
    }

    return(change_standby);
}

#ifdef CPU_MINIMUM_TEMPERATURE_CONTROL

void BlinkLEDSForCpuThermalShutdown()
{
        UBYTE   res_index = 0;
        USHORT client_led_mp[MAX_LED_BLINK_COUNT];
        USHORT client_led_count = 0;
        STATUS status = ERROR;

        TEMP_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"BlinkLEDSForCpuThermalShutdown","Front Panel indicators called to Blink"));

        status = CLIENT_GetCPU_ThermalShutdown_LEDMap(&client_led_mp[0],&client_led_count);
        TEMP_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"BlinkLEDSForCpuThermalShutdown","client_led_count[%d] ",client_led_count));
        if((status == OK) && (client_led_count > 0))
        {
            for(res_index = 0 ; res_index < client_led_count; res_index++)
            {
                TEMP_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"BlinkLEDSForCpuThermalShutdown","client_led_mp[%d] is %d",res_index, client_led_mp[res_index]));
                HDIActivateFrontPanelLED(client_led_mp[res_index], TRUE);
            }
            TEMP_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"BlinkLEDSForCpuThermalShutdown","Front Panel Blink"));
            OSTimeDly(CLIENT_GetCPU_ThermalShutdown_BlinkInterval());
            for(res_index = 0 ; res_index < client_led_count; res_index++)
            {
                HDIActivateFrontPanelLED(client_led_mp[res_index], FALSE);
            }
        }
        else
        {
            TEMP_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"BlinkLEDSForCpuThermalShutdown","Front Panel Not Configured to Blink"));
        }
}
#endif

/****************************************************************************
 *
 *  Function Name : DisplayFrontPanel_TempWarn
 *  Description   : Holds the middleware if temperature exceeds the threshold
 *                  till it recovers or user presses power key in front pannel
 *                  or in remote control
 *  Arguments In  : None
 *  Modifies      : f_middleware_held_by_temp
 *  Returns       : standby required: TRUE/FALSE
 *
 ******************************************************************************/

static STATUS DisplayFrontPanel_TempWarn(HDI_DEVICE_TYPE device_type)
{
    STATUS status = ERROR;
    USHORT counter = 0;
    DEVICE_NO num_devices = 0;
    DEVICE_CAPABILITY device_capability = {0};
    VFD_DEV_INFO f_vfd_dev_info[MAX_FP_TEXT_DISPLAY_DEVICE_SUPPORT] = {{0,0,0,0,0,{0},0,0}};

    FP_TEXT_INFO fptext_info = {0};
    UBYTE offset;
    USHORT str_len;
    UBYTE *fp_text_temp_warn = NULL;
#ifdef TEMPERATURE_WARN_DISPLAY_IN_GERMAN
    UBYTE hdd_warn_in_german[20] = {0xb,0x48,0x44,0x44,0x20,0xdc,0x62,0x65,0x72,0x68,0x69,0x74,0x7a,0x75,0x6e,0x67,0x0};
    UBYTE cpu_warn_in_german[20] = {0xb,0x43,0x50,0x55,0x20,0xdc,0x62,0x65,0x72,0x68,0x69,0x74,0x7a,0x75,0x6e,0x67,0x0};
#endif

#ifdef TEMPERATURE_WARN_DISPLAY_IN_GERMAN
    if(device_type == HDI_HDD)
    {
        fp_text_temp_warn = hdd_warn_in_german;
    }
    else if(device_type == HDI_CPU)
    {
        fp_text_temp_warn = cpu_warn_in_german;
    }
   else
   {
     fp_text_temp_warn = (UBYTE*)FP_TEMP_WARN;
   }
#else
    fp_text_temp_warn = (UBYTE*)FP_TEMP_WARN;
#endif

    status = APIGetNumOfDevices(DEVICE_TEXTDISPLAY, &num_devices);
    if (status != OK)
    {
        TEMP_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DisplayFrontPanel_TempWarn","Get APIGetNumOfDevices() Failed"));
        return status;
    }

    for (counter=0; ((counter < num_devices) &&
        (counter < MAX_FP_TEXT_DISPLAY_DEVICE_SUPPORT)); ++counter)
    {

        status |= APIGetDeviceCapability(DEVICE_TEXTDISPLAY, counter, &device_capability);

        if (status != OK)
        {
            TEMP_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DisplayFrontPanel_TempWarn","APIGetDeviceCapability failed"));
            break;
        }

        f_vfd_dev_info[counter].num_of_rows         =   device_capability.device_info.text_info.num_of_rows;
        f_vfd_dev_info[counter].num_units_in_row    =   device_capability.device_info.text_info.num_units_in_row;
        f_vfd_dev_info[counter].supported_charset   =   device_capability.device_info.text_info.supported_charset;
        f_vfd_dev_info[counter].alignment           =   (UBYTE)ALIGN_LEFT;

        TEMP_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DisplayFrontPanel_TempWarn","APIGetDeviceCapability Instance[%d] Row[%d] char_set[%x]",
                    counter, f_vfd_dev_info[counter].num_units_in_row, f_vfd_dev_info[counter].supported_charset));
    }

    if (status == OK)
    {
        for (counter=0; ((counter < num_devices) &&
            (counter < MAX_FP_TEXT_DISPLAY_DEVICE_SUPPORT)); ++counter)
        {
            str_len = (USHORT)strlen((const char *)fp_text_temp_warn);

            offset = (UBYTE)FP_GetOffset(f_vfd_dev_info[counter].alignment,
                f_vfd_dev_info[counter].num_units_in_row, str_len);

            fptext_info.char_set = (CHARACTER_SET)f_vfd_dev_info[counter].supported_charset;
         /* number of rows reported by lower layer is  num_of_rows, while accessing the index,
         it is accessed from index zero. So -1 is done here in below*/
            fptext_info.row_index = f_vfd_dev_info[counter].num_of_rows - 1;
            fptext_info.offset = offset;

            fptext_info.text_length =
                ((offset + str_len) < f_vfd_dev_info[counter].num_units_in_row) ?
                 (UBYTE)str_len : (UBYTE)(f_vfd_dev_info[counter].num_units_in_row - offset);

            fptext_info.p_text = fp_text_temp_warn;

            status = HDIDisplayFrontPanelText((DEVICE_NO)counter,(FP_TEXT *)&fptext_info);

            if (status != OK)
            {
                TEMP_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DisplayFrontPanel_TempWarn","HDIDisplayFrontPanelText failed"));
                break;
            }
        }
    }

    return status;
}
/****************************************************************************
 *
 *  Function Name : FP_GetOffset
 *  Description   : Get offset of the starting col of the front panel.
 *  Arguments In  : alignment, cols, str_len
 *  Modifies      : None
 *  Returns       : offset
 *
 ******************************************************************************/
USHORT FP_GetOffset(UBYTE alignment, UBYTE cols, USHORT str_len)
{
    USHORT offset = 0;
    SHORT  diff;

    switch (alignment)
    {
    case ALIGN_LEFT:
        offset = 0;
        break;
    case ALIGN_CENTRE:
        diff = (SHORT)(cols - str_len);
        offset = (diff <= 0) ? (USHORT)0 : (USHORT)diff/2;
        break;
    case ALIGN_RIGHT:
        diff = (SHORT)(cols - str_len);
        offset = (diff <= 0) ? (USHORT)0 : (USHORT)diff;
        break;
    default:
        break;
    }

    return offset;
}

#ifdef ADVANCE_KEY_EVENT
BOOLEAN PerformActionOnStandbyKey(void)
{
    BOOLEAN is_action_performed = FALSE;
    if(f_middleware_held_by_temp == TRUE)
    {
        f_startup_standby_key = TRUE;
        is_action_performed = TRUE;
    }
    return is_action_performed;
}
#else
/****************************************************************************
 *
 *  Function Name : IsMiddlewareHeldByTemperature
 *  Description   : Tells if middleware is being held by temperature.
 *  Arguments In  : None
 *  Modifies      : None
 *  Returns       : TRUE/FALSE
 *
 ******************************************************************************/
BOOLEAN IsMiddlewareHeldByTemperature(void)
{
    return(f_middleware_held_by_temp);
}


/****************************************************************************
 *
 *  Function Name : CheckExitTempHeldState
 *  Description   : This function processes the keys pressed by user while
 *                  temperature is above the threshold. It processes only
 *                  the power key and changes a flag to allow the execution
 *                  to carry on even if temp is above the threshold.
 *  Arguments In  : hdi_event
 *  Modifies      : f_startup_standby_key
 *  Returns       : OS_NO_ERROR
 *
 ******************************************************************************/
USHORT CheckExitTempHeldState(void *payload, USHORT payload_size, ULONG msg_ev)
{
#ifdef LONG_REPEAT_KEY_SUPPORT
    PL_KEY_HCI pl_key_hci = {0};
    static BOOLEAN down_key_recieved = FALSE;
/*
HDI_EV_FP_KEY_GROUP case handling is not required as STANDBY key will not be part of the key group.
And we are expecting STANDBY key to exit from the temp held state
*/
    if(msg_ev == HDI_EV_KEY_HCI)
    {
        memcpy(&pl_key_hci, payload, sizeof(pl_key_hci));
        if( (pl_key_hci.key_event == HDI_EV_FP_KEY_STANDBY) || (pl_key_hci.key_event == HDI_EV_IR_KEY_STANDBY) || (pl_key_hci.key_event == HDI_EV_REMOTE_KEY_STANDBY) )
        {
            if(pl_key_hci.key_state == KEY_DOWN)
            {
                down_key_recieved = TRUE;
            }
            else if((pl_key_hci.key_state == KEY_UP) && down_key_recieved)
            {
                down_key_recieved = FALSE;
                    f_startup_standby_key = TRUE;
            }
            else
            {
                down_key_recieved = FALSE;
            }
        }
    }
    else
#endif
    {
        if( (msg_ev == HDI_EV_FP_KEY_STANDBY) || (msg_ev == HDI_EV_IR_KEY_STANDBY) || (msg_ev == HDI_EV_REMOTE_KEY_STANDBY) )
        {
                f_startup_standby_key = TRUE;
        }
    }
    /* simulate a RTOS call returning always OK */
    return OS_NO_ERR;
}
#endif

/****************************************************************************
 *
 *  Function Name : ActionGetTemperatureWarning
 *  Description   : Returns the temperature warning state
 *
 *  Arguments In  : payload
 *
 *  Modifies      : nothing
 *  Returns       : OK
 *
 ******************************************************************************/
STATUS ActionGetTemperatureWarning(void *payload)
{
    STATUS ret_val = OK;

    SVM_PL_GET_TEMPERATURE_WARNING_STATE *pld = (SVM_PL_GET_TEMPERATURE_WARNING_STATE *)payload;

    if(pld->device_type == DEVICE_HARD_DISK_DRIVE)
    {
        /* CQ780403: SVM_PL_GET_TEMPERATURE_WARNING_STATE payload's member current_warning_state
         * is modified as a pointer */
        *(pld->current_warning_state) = dev_temperture_info[HDD].api_temp_warn;
    }
    else if(pld->device_type == DEVICE_BOARD)
    {
        *(pld->current_warning_state) = dev_temperture_info[CPU].api_temp_warn;
    }
    else
    {
        ret_val = NOT_OK;
    }
    return ret_val;
}

/****************************************************************************
 *
 *  Function Name : GetDeviceTemperature
 *  Description   : gets the device temperature.
 *
 *  Arguments In  : ULONG *temperature
 *
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS GetDeviceTemperature(HDI_DEVICE_TYPE device, ULONG *temperature)
{
    DIAGNOSTIC_INFO diag_info;
    HDI_TEMPERATURE_EXCEEDED temp;
    HDI_STATUS status;

    diag_info.device_type = device;
    diag_info.diagnostic_type.temperature_information_p = &temp;

    status = HDIDiagnosticsControl(HDI_GET_TEMPERATURE, device, 0U, &diag_info);

    if (status == OK)
    {
        *temperature = (diag_info.diagnostic_type.temperature_information_p->temperature);
    }

    return status;
}

//#ifdef CORE_FUTURE_USE
/****************************************************************************
 *
 *  Function Name : GetCPUandHDDTemperature
 *  Description   : gets the CPU and HDD temperature.
 *
 *  Arguments In  : ULONG *temperature
 *
 *  Returns       : status
 *
 ******************************************************************************/
STATUS GetCPUandHDDTemperature(ULONG *p_cpu_temp, ULONG *p_hdd_temp)
{
    STATUS status;

    /* CPU temperature */
    status = GetDeviceTemperature(HDI_CPU, p_cpu_temp);

    /* HDD temperature */
    status |= GetDeviceTemperature(HDI_HDD, p_hdd_temp);

        return status;
}
//#endif /* CORE_FUTURE_USE */

/****************************************************************************
 *
 *  Function Name : SetThermalDeviceNo
 *  Description   : Stores the CPU & HDD device No.
 *
 *  Arguments In  : 1. HDI_DEVICE_TYPE device -> Device Type
 *                          2. ULONG device_no             -> Related Device Number
 *  Returns       : None
 *
 ******************************************************************************/

static void SetThermalDeviceNo(HDI_DEVICE_TYPE device,ULONG device_no)
{
    if(device == HDI_CPU)
    {
        dev_temperture_info[CPU].device_no = device_no;
    }
    else if(device == HDI_HDD)
    {
        dev_temperture_info[HDD].device_no = device_no;
    }
}

/****************************************************************************
 *
 *  Function Name : GetThermalDeviceNo
 *  Description   : Gets the device no corresponding to the device type.
 *
 *  Arguments In  : HDI_DEVICE_TYPE device -> Device Type
 *
 *  Returns       : device_no
 *
 ******************************************************************************/

static ULONG GetThermalDeviceNo(HDI_DEVICE_TYPE device)
{
    if(device == HDI_CPU)
    {
       return dev_temperture_info[CPU].device_no;
    }
    else if (device == HDI_HDD)
    {
        return dev_temperture_info[HDD].device_no;
    }
}

#endif /* TEMPERATURE_CONTROL*/


/****************************************************************************
 *
 *  Function Name : GetTableVersionAndLastUpdatedDateTimeInfo
 *  Description   : To get the table version number and last updated date time
 *
 *  Arguments In  : TABLE_TYPE table_type
 *                  TABLE_PARAMS *table_params
 *                  XCONNECTION xconn
 *  Arguments Out : UBYTE *version_number
 *                  struct tm* last_updated_date_time
 *  Returns       : status
 *
 ******************************************************************************/
STATUS GetTableVersionAndLastUpdatedDateTimeInfo (const TABLE_TYPE table_type,
                                                    TABLE_PARAMS *table_params,
                                                    UBYTE *version_number,
                                                    struct tm* last_updated_date_time,
                                                    XCONNECTION xconn)
{
    STATUS status = OK;

    if(table_type == TDT)
    {
    /* incase of TDT we don't have version number so just give always give 0 */
        version_number = 0;
        if(priv_diag_param.tdt_updated_date_time.mjd != 0
           && priv_diag_param.tdt_updated_date_time.mutc != 0)
        {
            status = ConvertNdsTimeToAnsiTime(&(priv_diag_param.tdt_updated_date_time), last_updated_date_time);
        }
    }
    else
    {
        status = GetTableVersion(table_type, table_params, version_number, xconn);
        if(table_type == NIT)
        {
            if(priv_diag_param.nit_updated_date_time.mjd != 0
               && priv_diag_param.nit_updated_date_time.mutc != 0)
            {
                status = ConvertNdsTimeToAnsiTime(&(priv_diag_param.nit_updated_date_time), last_updated_date_time);
            }
        }
        if(table_type == BAT)
        {
            if(priv_diag_param.bat_updated_date_time.mjd != 0 && priv_diag_param.bat_updated_date_time.mutc != 0)
            {
                status = ConvertNdsTimeToAnsiTime(&(priv_diag_param.bat_updated_date_time), last_updated_date_time);
            }
        }
    }

    return status;
}


/****************************************************************************
 *
 *  Function Name : GetCableForwardApplicationTransportInfo
 *  Description   : To get forward application transfer info
 *
 *  Arguments In  : ULONG *temperature
 *
 *  Returns       : status
 *
 ******************************************************************************/
STATUS GetCableForwardApplicationTransportInfo(ULONG fat_tuner_index, CABLE_FAT_INFO *fat_info)
{
    XCONNECTION xconnection;
    CORE_CONNECTION *pcc;
    XC_FRONTEND_PRODUCER *pprod;
    STATUS status = NOT_OK;
    ULONG error_window;
    FEC_RATES lfec_rate = FEC_NONE;

    if(fat_info != NULL)
    {
        if(fat_tuner_index < XCGetNumberOfCableFrontends())
        {
            XCGetLock();

            if (XCCheckTunerUsed(fat_tuner_index, &xconnection) == OK)
            {
                if(XCGetCoreConnection (xconnection, &pcc) == OK)
                {
                    pprod = (XC_FRONTEND_PRODUCER *)(pcc->pprod);

                    if(pprod->current_service.hardware_state == HS_SIGNAL_LOCKED)
                    {
                        fat_info->carrier_lock_status = TRUE;
                    }
                    else
                    {
                        fat_info->carrier_lock_status = FALSE;
                    }

                    fat_info->modulation_type = pprod->current_service.delivery.network.cable.modulation;
                    fat_info->carrier_frequency = pprod->current_service.delivery.network.cable.frequency;
                    fat_info->carrier_symbolrate = pprod->current_service.delivery.network.cable.symbol_rate;

                    HDIGetRfSignalStrengthXt(CABLE,
                                                        fat_tuner_index,
                                                        &fat_info->signal_level);

                    SHIM_HDIGetSignalBERXt(CABLE,
                                        fat_tuner_index,
                                        &fat_info->prefecber,
                                        &error_window, &lfec_rate);

                    fat_info->snr = CalculateSNRmargin(pcc,
                                                        fat_info->prefecber,
                                                        error_window, lfec_rate);
                    status = OK;
                }
                else
                {
                    CORE_DBG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetCableForwardApplicationTransportInfo", "SXCGetCoreConnection failed xconn %d", xconnection));
                }
            }
            else
            {
                CORE_DBG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetCableForwardApplicationTransportInfo", "XCCheckTunerUsed failed" ));
            }
            XCFreeLock();
        }
    }
    return status;
}

/****************************************************************************
 *
 *  Function Name : SetDiagnosticParameter
 *  Description   : This function sets the diagnostic parameter
 *                  specified by the diagnostic_type argument.
 *
 *  Arguments In  : diagnostic_type -      The type of diagnostic parameter
 *                                         to set.
 *  Arguments In  : diagnostic_parameter - Holds the diagnostic information
 *                                         to be set.
 *
 *  Returns       : OK if successful,
 *                  ILLEGAL_PARAMETER if undefined diagnostic type
 *                  NOT_OK if parameter could not be set.
 *                  ILLEGAL_FEATURE if feature is not supported.
 *
 ******************************************************************************/
STATUS SetDiagnosticParameter(DIAGNOSTIC_TYPE diagnostic_type, DIAGNOSTIC_PARAMETER* diagnostic_parameter)
{
    STATUS status = OK;

    if (diagnostic_parameter == NULL)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        switch(diagnostic_type)
        {
            case VOD_STB_CATALOGUE_ID:
            {
                vod_diag_parameters.catalogue_id = diagnostic_parameter->vod_catalogue_id;
            }
            break;

            case VOD_LAST_SRM_SESSION_STATUS:
            {
                vod_diag_parameters.last_srm_session_status = diagnostic_parameter->vod_last_srm_session_status;
            }
            break;

            case VOD_LAST_SRM_SESSION_ID:
            {
                USHORT length_to_copy;

                length_to_copy = (USHORT)strlen((char *)diagnostic_parameter->vod_last_srm_session_id);
                memcpy(vod_diag_parameters.last_srm_session_id, diagnostic_parameter->vod_last_srm_session_id,
                                                                length_to_copy);
                vod_diag_parameters.last_srm_session_id[length_to_copy] = '\0';

            }
            break;

            case VOD_LAST_CONTROL_SESSION_STATUS:
            {
                vod_diag_parameters.last_control_session_status = diagnostic_parameter->vod_last_control_session_status;
            }
            break;

            case VOD_LAST_CONTROL_SESSION_ID:
            {
                USHORT length_to_copy;

                length_to_copy = (USHORT)strlen((char *)diagnostic_parameter->vod_last_control_session_id);
                memcpy(vod_diag_parameters.last_control_session_id, diagnostic_parameter->vod_last_control_session_id,
                                                                length_to_copy);
                vod_diag_parameters.last_control_session_id[length_to_copy] = '\0';
            }
            break;

            case VOD_START_OF_LAST_SESSION_DATE_AND_TIME:
            {
                vod_diag_parameters.start_of_last_session_data_and_time = diagnostic_parameter->vod_start_of_last_session_data_and_time;
            }
            break;

            case VOD_END_OF_LAST_SESSION_DATE_AND_TIME:
            {
                vod_diag_parameters.end_of_last_session_data_and_time = diagnostic_parameter->vod_end_of_last_session_data_and_time;
            }
            break;

            case VOD_SESSION_FAILURES_COUNT:
            {
                vod_diag_parameters.session_failures_count ++;
            }
            break;

            case VOD_LAST_MODULATION_TYPE:
            {
                vod_diag_parameters.vod_tuning_params.last_modulation_type = diagnostic_parameter->vod_last_modulation_type;
            }
            break;

            case VOD_LAST_FREQUENCY:
            {
                vod_diag_parameters.vod_tuning_params.last_frequency = diagnostic_parameter->vod_last_frequency;
            }
            break;

            case VOD_LAST_SYMBOL_RATE:
            {
                vod_diag_parameters.vod_tuning_params.last_symbol_rate = diagnostic_parameter->vod_last_symbol_rate;
            }
            break;

            case VOD_LAST_TS_ID:
            {
                vod_diag_parameters.last_ts_id = diagnostic_parameter->vod_last_ts_id;
            }
            break;

            case VOD_LAST_SERVICE_ID:
            {
                vod_diag_parameters.last_service_id = diagnostic_parameter->vod_last_service_id;
            }
            break;

            case VOD_SERVICE_GROUP_ID:
            {
                vod_diag_parameters.service_group_id = diagnostic_parameter->vod_service_group_id;
            }
            break;

            /*ULive01128936 */
            case VOD_SERVER_IP_ADDRESS:
            {
                vod_diag_parameters.vod_server_ip.address.IPv4_Address = diagnostic_parameter->ip_address.address.IPv4_Address ;
                vod_diag_parameters.vod_server_ip.type = diagnostic_parameter->ip_address.type ;
            }
            break;

            case DOCSIS_DS_CHANNEL_FREQ:
            {
#ifdef SNMP_USED
                if(SetCMFrequency(diagnostic_parameter->cable_ts_frequency ) == ERROR )
                {
                    status = NOT_OK;
                }
#else
                status = ILLEGAL_FEATURE;
#endif
            }
            break;

            default:
            {
                status = NOT_OK;
            }
            break;
        }
    }

    return status;
}

/****************************************************************************
 *
 *  Function Name : SetPrivateDiagnosticParameter
 *  Description   : This function sets the private diagnostic parameter
 *                  specified by the priv_diagnostic_type argument.
 *
 *  Arguments In  : priv_diagnostic_type -     The type of diagnostic parameter
 *                                             to set.
 *  Arguments In  : *parameter            -    Holds the pointer to diagnostic
 *                                             information to be set.
 *
 *  Returns       : OK if successful,
 *                  ILLEGAL_PARAMETER if undefined diagnostic type
 *                  NOT_OK if parameter could not be set.
 *
 ******************************************************************************/
STATUS SetPrivateDiagnosticParameter(PRIV_DIAGNOSTIC_TYPE priv_diagnostic_type, void *parameter)
{
    USHORT status = OK;
    NDS_TIME *temp_time = NULL;

    if (parameter == NULL)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        temp_time = (NDS_TIME *)parameter;
        switch(priv_diagnostic_type)
        {
            case TDT_UPDATED_DATE_TIME:
            {
                priv_diag_param.tdt_updated_date_time = *temp_time;
            }
            break;

            case NIT_UPDATED_DATE_TIME:
            {
                priv_diag_param.nit_updated_date_time = *temp_time;
            }
            break;

            case BAT_UPDATED_DATE_TIME:
            {
                priv_diag_param.bat_updated_date_time = *temp_time;
            }
            break;

            default:
            {
                status = NOT_OK;
            }
            break;
        }
    }

    return(status);
}

/***************************************************************************
 *  Function Name : GetLastReportBackStatus
 *  Description   : Return status of the last reportback
 *
 *  Arguments In  : None
 *
 *  Returns:      : USHORT  reportback_status
 ***************************************************************************/
USHORT GetLastReportBackStatus(void)
{
    return((USHORT)reportback_status);
}

#ifdef ENABLE_DRMSAC_SUPPORT
/***************************************************************************
 *  Function Name : ActionHandleSacStatus
 *  Description   :Handles the SAC status in SVM Task Context for the Event SVM_EV_SAC_STATUS
 *
 *  Arguments In  : payload
 *
 *  Returns:      : None
 ***************************************************************************/
STATUS ActionHandleSacStatus(void *payload)
{
    SVM_PL_SAC_STATUS *pl_sac_status = (SVM_PL_SAC_STATUS *)payload;
    /*Cache the sac status*/
    f_sac_status = (SAC_STATUS) pl_sac_status->sac_status;

#ifdef ENABLE_CAL_SUPPORT
    Cal_HandleSacStatus();
#else
    /*To supress lint warning*/
    f_sac_status = f_sac_status;
#endif

#ifdef ENABLE_DUPMC
    DUPM_SACStatusNotification(f_sac_status);
#endif /* ENABLE_DUPMC */
    return OK;
}

/***************************************************************************
 *  Function Name : CORE_NotifySACStatus
 *  Description   : CASM will call this function to notify about the SAC status
 *
 *  Arguments In  : sac_error_status
 *   *
 *  Returns:      : None
 ****************************************************************************/
 void CORE_NotifySACStatus(SAC_STATUS sac_error_status)
{
    SVM_PL_SAC_STATUS payload;
    payload.sac_status = sac_error_status;

    /*Need to check whether to use OSQEasyPostDlyLoopEx in case ... */
    (void)OSQEasyPost(&payload,sizeof(payload),SVM_EV_QUEUE,OSGetTaskID(),SVM_TASK,SVM_EV_SAC_STATUS );
}
#endif /* ENABLE_DRMSAC_SUPPORT */

/******************************************************************************
 *
 *  Function Name : isCMDCReqAllowed
 *  Description   :
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
BOOLEAN isCMDCReqAllowed(void)
{
    BOOLEAN isallowed = TRUE;

#if defined (SGW_SAC_PROXY_FOR_CMDC) && defined (ENABLE_DRMSAC_SUPPORT)
    if(SAC_STATUS_OK != f_sac_status)
    {
        isallowed = FALSE;
    }
#endif

    return isallowed;
}

