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

#include <stdio.h>
#include <malloc.h>
#include <string.h>

/* CoreDiag header files */
#include "corediag_params_api.h"
#include "corediag_client.h"

/*General headers */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI headers */
#include "device.h"
#include "hditype.h"
#include "hdievent.h"

/*API headers */
#include "apitype.h"
#include "apisvm.h"
#include "apixdbg.h"
#include "apihdtv.h"
#include "apisienq.h"
#include "apiinit.h"
#include "api_cmm.h"
#include "apicontext.h"
#include "apirtc.h"

#include "ca_core.h"
#include "xt_t048.h"

/* Core common headers */
#include "tv_core.h"
#include "coretask.h"
#include "svmevent.h"
#include "ed_edid.h"
#include "ed_blkmp.h"
#include "ed_diext.h"
#include "ed_tiext.h"
#include "dvb.h"
#include "coredbg.h"
#include "database.h"
#include "dbcnfdoc.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "sienq.h"
#include "hdtv.h"
#include "core_cfg.h"
#include "dbm_if.h"
#include "rtc.h"
#include "xconn.h"
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "svmopctl.h"
#include "svmaudio.h"
#include "res_mang.h"
#include "hdwrctrl.h"
#include "context.h"


#include "core_diag.h"

/* Network Wrapper headers */
#include "nwtype.h"
#include "nwapi.h"
#include "svmdiags.h"
#include "netdiags.h"
#include "pan_enums.h"

/* The following macros give the count of the various
   parameters supported in core */
/* Tuner parameters, subtitle info, smart card info */
#define SUPPORTED_CORE_PARAMETERS 29
/* HDMI related parameters- these are enabled if HDTV is enabled */
#define SUPPORTED_HDMI_PARAMETERS 10
/* IP parameters avaliable on CDI platforms - these are enabled for CDIs */
#define SUPPORTED_IP_PARAMETERS   12
/* VOD related parameters- these are enabled if VOD feature is enabled */
#define SUPPORTED_VOD_PARAMETERS   0

#define MAX_TUNERS  8
#define MAC_ADDRESS 6
#define MAC_SEPARATOR ":"
#define LAN_SEPARATOR "."
#define SPEED  1
#define DUPLEX 2


/*Global handle for the client used for registration & uregistration with corediag*/
uint32_t f_handle = 0;

TUNER_PARAMS f_tuner_st[MAX_TUNERS] = {{0}};



/* Static function declarations */
static void ConvertToAddress(ULONG n,char* address);

static void ConnectionSettingsToString(PHYSICAL_MEDIA_SETTINGS media_settings,ULONG param, char* pValue);

static void GetAudioModes (ULONG num_audio, ULONG* audio_formats, BYTE* pValue);

static void GetAudioPortOutputFormat (DIGITAL_AUDIO_OUTPUT_TYPE port, char *pValue);

static void ConvertToHDCPStatus(HDCP_STATUS hdcp, char* pValue);

static void AddToString(UBYTE *str,UBYTE *newstr);

static STATUS ResolutionToString(DISPLAY_RESOLUTION temp, char* pValue);

static void ConvertToTunerStatus(TUNER_STATUS tuner_status, BYTE* status_string);

static ULONG MapTunerInstanceToID(ULONG instance, PRODUCER_DEV_TYPE* type);

static ULONG MapTunerIDToInstance(PRODUCER_DEV_TYPE type,DEVICE_NO number);

static int32_t CalculateDBmicroVoltSignalStrength(UBYTE raw_signal_strength, RF_STRENGTH_CAPABILITY rf_strength_cap);

 /******************************************************************************
 *
 *  Function Name : COREDIAG_CoreClient_Init
 *  Description   : Initialises the core client and registers with CoreDiag
 *  Parameters    : -
 *  Returns       : COREDIAG_API_STATUS_OK
                    COREDIAG_API_STATUS_REGISTRATION_FAILED
                    COREDIAG_API_STATUS_NOT_OK
 *
 ******************************************************************************/

COREDIAG_API_STATUS COREDIAG_CoreClient_Init(void)
{
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_OK;
    COREDIAG_HANDLER_LIST handler;
    COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "COREDIAG_CoreClient_Init","Entering"));

    /*Initialse the handler structure with the relevant funstion pointers*/
    handler.GetNumberOfReadParametersCB   = COREDIAG_GetNumberofReadParameters;
    handler.GetNumberOfWriteParametersCB  = NULL;
    handler.GetNumberOfActionParametersCB = NULL;
    handler.GetReadParameterListCB        = COREDIAG_GetReadParameterList;
    handler.GetWriteParameterListCB       = NULL;
    handler.GetActionListCB               = NULL;
    handler.GetNumberofInstancesCB        = COREDIAG_GetNumberofInstances;
    handler.GetParameterCB                = COREDIAG_GetParameter;
    handler.SetParameterCB                = NULL;
    handler.CreateListCB                  = NULL;
    handler.DestroyListCB                 = NULL;

    /*Register with CoreDiag*/
    status = COREDIAG_API_CLIENT_Register(handler,&f_handle);

    COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "COREDIAG_CoreClient_Init","Exit status %u",status));
    return (status);
}


 /******************************************************************************
 *
 *  Function Name : COREDIAG_CoreClient_Term
 *  Description   : Terminates the core client and unregisters with CoreDiag
 *  Parameters    : -
 *  Returns       : COREDIAG_API_STATUS_OK
                    COREDIAG_API_STATUS_UNREGISTRATION_FAILED
                    COREDIAG_API_STATUS_NOT_OK
 *
 ******************************************************************************/

COREDIAG_API_STATUS COREDIAG_CoreClient_Term(void)
{
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_OK;
    COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "COREDIAG_CoreClient_Term","Entering"));

    status = COREDIAG_API_CLIENT_Unregister(f_handle);

    COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "COREDIAG_CoreClient_Term","Exit status %lu",status));
    return (status);
}

 /******************************************************************************
 *
 *  Function Name : COREDIAG_GetNumberofReadParameters
 *  Description   : Gives the number of parameters supported by core for read
                    operation
 *  Parameters    : num - the number of parameter supported
 *  Returns       : COREDIAG_API_STATUS_OK
                    COREDIAG_API_STATUS_NOT_OK
 *
 ******************************************************************************/

COREDIAG_API_STATUS COREDIAG_GetNumberofReadParameters(int32_t *num)
{

    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_OK;
    COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "COREDIAG_GetNumberofReadParameters","Entering"));

    if (num == NULL)
    {
        status = COREDIAG_API_STATUS_NOT_OK;
    }
    else
    {

        *num += SUPPORTED_CORE_PARAMETERS;

#ifdef HDTV
        *num += SUPPORTED_HDMI_PARAMETERS;
#endif

#ifdef CDI
        *num += SUPPORTED_IP_PARAMETERS;
#endif

#ifdef FEATURE_IP_VOD
        *num += SUPPORTED_VOD_PARAMETERS;
#endif

    }

    COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "COREDIAG_GetNumberofReadParameters", "Exits with status %u",status));
    return status;
}

 /******************************************************************************
 *
 *  Function Name : COREDIAG_GetReadParameterList
 *  Description   : Gives the list parameters along with the number supported
                    by core for read operation
 *  Parameters    : nrOfItems - the number of parameter supported
                    pParameterList - the list of supported parameters
 *  Returns       : COREDIAG_API_STATUS_OK
                    COREDIAG_API_STATUS_NOT_OK

     Note: Any addition/deletions to paramater list requried modification to  "SUPPORTED_CORE_PARAMETERS"

 *
 ******************************************************************************/

COREDIAG_API_STATUS COREDIAG_GetReadParameterList(int32_t*nrOfItems,COREDIAG_API_PARAM *pParameterList)
{
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_OK;
    int n = 0;

    COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "COREDIAG_GetReadParameterList","Entering"));


    pParameterList[n++] = PAN_PARAM_S_TUNER_i_SIGNAL_FREQUENCY;
    pParameterList[n++] = PAN_PARAM_I_TUNER_i_SIGNAL_STRENGTH;
    pParameterList[n++] = PAN_PARAM_U_TUNER_i_SIGNAL_STRENGTH_CENT;
    pParameterList[n++] = PAN_PARAM_U_TUNER_i_SIGNAL_QUALITY;
    pParameterList[n++] = PAN_PARAM_U_TUNER_i_SIGNAL_QUALITY_CENT;
    pParameterList[n++] = PAN_PARAM_S_TUNER_i_SIGNAL_STATUS;
    pParameterList[n++] = PAN_PARAM_S_TUNER_i_SIGNAL_NETWORK_ID;
    pParameterList[n++] = PAN_PARAM_S_TUNER_i_SIGNAL_SERVICE_ID;
    pParameterList[n++] = PAN_PARAM_S_TUNER_i_SIGNAL_TRANSPORT_ID;
    pParameterList[n++] = PAN_PARAM_S_TUNER_i_SIGNAL_POLARIZATION;
    pParameterList[n++] = PAN_PARAM_S_TUNER_i_SIGNAL_FREQ_BAND;
    pParameterList[n++] = PAN_PARAM_S_TUNER_i_SIGNAL_MODULATION;
    /* pParameterList[n++] = PAN_PARAM_B_USER_SUBTITLES_ACTIVE; */  /* subtitles are retieved from engine from persistant store */
    /*These are for next phase
    pParameterList[n++] = PAN_PARAM_S_CA_LAST_CALLBACK_STATUS;
    pParameterList[n++] = PAN_PARAM_D_CA_LAST_CALLBACK_DATETIME;*/
    pParameterList[n++] = PAN_PARAM_S_STB_COUNTRY;
    pParameterList[n++] = PAN_PARAM_S_CASC_REGION_ID;
    pParameterList[n++] = PAN_PARAM_U_LNB_SETTINGS_DISEQC_PORT;
    pParameterList[n++] = PAN_PARAM_S_LNB_SETTINGS_HIGH_BAND_FREQUENCY;
    pParameterList[n++] = PAN_PARAM_E_LNB_SETTINGS_HIGH_BAND_SELECTION;
    pParameterList[n++] = PAN_PARAM_E_LNB_SETTINGS_INPUT_SOURCE;
    pParameterList[n++] = PAN_PARAM_S_LNB_SETTINGS_LOW_BAND_FREQUENCY;
    pParameterList[n++] = PAN_PARAM_E_LNB_SETTINGS_LOW_BAND_SELECTION;
    pParameterList[n++] = PAN_PARAM_E_LNB_SETTINGS_LOW_SWITCHING_MODE;
    pParameterList[n++] = PAN_PARAM_S_LNB_SETTINGS_TS_DELIVERY_DESCRIPTION;
    pParameterList[n++] = PAN_PARAM_E_LNB_SETTINGS_TYPE;

#ifdef CDI
    pParameterList[n++] = PAN_PARAM_S_LAN_i_CONNECTION_SPEED;
    pParameterList[n++] = PAN_PARAM_S_LAN_i_CONNECTION_DUPLEX;
    pParameterList[n++] = PAN_PARAM_S_LAN_i_CONNECTION_STATUS;
    pParameterList[n++] = PAN_PARAM_S_LAN_i_IP_ADDRESS;
    pParameterList[n++] = PAN_PARAM_S_LAN_i_STB_NETMASK;
    pParameterList[n++] = PAN_PARAM_S_LAN_i_DEFAULT_GATEWAY_IP;
    pParameterList[n++] = PAN_PARAM_S_LAN_i_DNS_IP;
    pParameterList[n++] = PAN_PARAM_S_LAN_i_MACADDRESS;
    pParameterList[n++] = PAN_PARAM_U_LAN_i_TOTAL_BYTES_SENT;
    pParameterList[n++] = PAN_PARAM_U_LAN_i_TOTAL_BYTES_RECEIVED;
    pParameterList[n++] = PAN_PARAM_U_LAN_i_TOTAL_PACKETS_SENT;
    pParameterList[n++] = PAN_PARAM_U_LAN_i_TOTAL_PACKETS_RECEIVED;
    pParameterList[n++] = PAN_PARAM_U_LAN_i_CONNECTION_UPTIME;
#endif

#ifdef HDTV
    pParameterList[n++] = PAN_PARAM_S_HDCP_STATUS;
    pParameterList[n++] = PAN_PARAM_S_HDMI_TV_MODEL;
    pParameterList[n++] = PAN_PARAM_S_HDMI_TV_VENDOR_ID;
    pParameterList[n++] = PAN_PARAM_S_AV_AUDIO_OUTPUT;
    pParameterList[n++] = PAN_PARAM_S_AV_SPDIF_FORMAT;
    pParameterList[n++] = PAN_PARAM_S_AV_HDMI_DIGITAL_AUDIO_FORMAT;

    pParameterList[n++] = PAN_PARAM_S_HDMI_SUPPORTED_AUDIO_MODES;
    pParameterList[n++] = PAN_PARAM_S_HDMI_CURRENT_RESOLUTION;
    pParameterList[n++] = PAN_PARAM_S_HDMI_SUPPORTED_RESOLUTIONS;
    pParameterList[n++] = PAN_PARAM_S_HDMI_STATUS;
#endif

    pParameterList[n++] = PAN_PARAM_U_RF_TUNER_NUMBER_OF_ENTRIES;
    pParameterList[n++] = PAN_PARAM_U_LED_NUMBER_OF_ENTRIES;

    *nrOfItems = n;

     /* Note: Any addition/deletions to paramater list requried modification to  "SUPPORTED_CORE_PARAMETERS"  */

    COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "COREDIAG_GetReadParameterList","Number Of Read Parameters %d Exit status %lu",n,status));
    return status;
}
 /******************************************************************************
 *
 *  Function Name : COREDIAG_GetNumberofInstances
 *  Description   : Gives the number of instances supported for the requested
                    parameter
 *  Parameters    : param - requested parameter
                    dimension - dimension of the parameter (used as zero)
                    pInstances - number of instance for the parameter
 *  Returns       : COREDIAG_API_STATUS_OK
                    COREDIAG_API_STATUS_NOT_OK
                    COREDIAG_API_STATUS_INVALID_PARAMETER
 *
 ******************************************************************************/

COREDIAG_API_STATUS COREDIAG_GetNumberofInstances(COREDIAG_API_PARAM param,int32_t dimension,int32_t *pInstances)
{
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_OK;
    COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"COREDIAG_GetNumberofInstances","Entering "));
    UBYTE total_lnb_present=0;

    switch (param)
    {
        /* Tuner Parameters */
        case PAN_PARAM_S_TUNER_i_SIGNAL_FREQUENCY       :
        case PAN_PARAM_I_TUNER_i_SIGNAL_STRENGTH        :
        case PAN_PARAM_U_TUNER_i_SIGNAL_STRENGTH_CENT   :
        case PAN_PARAM_U_TUNER_i_SIGNAL_QUALITY         :
        case PAN_PARAM_U_TUNER_i_SIGNAL_QUALITY_CENT    :
        case PAN_PARAM_S_TUNER_i_SIGNAL_STATUS          :
        case PAN_PARAM_S_TUNER_i_SIGNAL_NETWORK_ID      :
        case PAN_PARAM_S_TUNER_i_SIGNAL_SERVICE_ID      :
        case PAN_PARAM_S_TUNER_i_SIGNAL_TRANSPORT_ID    :
        case PAN_PARAM_S_TUNER_i_SIGNAL_POLARIZATION    :
        case PAN_PARAM_S_TUNER_i_SIGNAL_FREQ_BAND       :
        case PAN_PARAM_S_TUNER_i_SIGNAL_MODULATION      :
            status = GetNumberOfTuners((LONG*)pInstances);
            if (status == OK)
            {
                /* IP tuners to be excluded from the number of tuners */
                *pInstances = *pInstances - XCGetNumberOfNwfFrontends() - XCGetNumberOfIPFrontends();
                status = COREDIAG_API_STATUS_OK;
            }
            else
            {
                status = COREDIAG_API_STATUS_INVALID_PARAMETER;
            }
        break;

        /* LNB Parameters */
        case PAN_PARAM_U_LNB_SETTINGS_DISEQC_PORT:
        case PAN_PARAM_S_LNB_SETTINGS_HIGH_BAND_FREQUENCY:
        case PAN_PARAM_E_LNB_SETTINGS_HIGH_BAND_SELECTION:
        case PAN_PARAM_E_LNB_SETTINGS_INPUT_SOURCE:
        case PAN_PARAM_S_LNB_SETTINGS_LOW_BAND_FREQUENCY:
        case PAN_PARAM_E_LNB_SETTINGS_LOW_BAND_SELECTION:
        case PAN_PARAM_E_LNB_SETTINGS_LOW_SWITCHING_MODE:
        case PAN_PARAM_S_LNB_SETTINGS_TS_DELIVERY_DESCRIPTION:
        case PAN_PARAM_E_LNB_SETTINGS_TYPE:
            if (OK == GetNumOfValidLNBs(&total_lnb_present))
            {
                *pInstances=total_lnb_present;
                status = COREDIAG_API_STATUS_OK;
            }
            else
            {
                *pInstances=0;
                status = COREDIAG_API_STATUS_INVALID_PARAMETER;
            }
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "COREDIAG_GetNumberofInstances","LNB Parameters: Number of valid LNB: %d, status: 0x%x (%u)",*pInstances,status,status));
        break;

        case PAN_PARAM_U_RF_TUNER_NUMBER_OF_ENTRIES:
        case PAN_PARAM_B_USER_SUBTITLES_ACTIVE            :
        /* These are for next phase
        case PAN_PARAM_S_CA_LAST_CALLBACK_STATUS     :
        case PAN_PARAM_D_CA_LAST_CALLBACK_DATETIME   :*/
        case PAN_PARAM_S_STB_COUNTRY                 :
        case PAN_PARAM_S_CASC_REGION_ID              :
        case PAN_PARAM_U_LED_NUMBER_OF_ENTRIES:
#ifdef HDTV
        case PAN_PARAM_S_HDCP_STATUS                       :
        case PAN_PARAM_S_HDMI_TV_MODEL                     :
        case PAN_PARAM_S_HDMI_TV_VENDOR_ID                 :
        case PAN_PARAM_S_HDMI_STATUS                       :
        case PAN_PARAM_S_AV_AUDIO_OUTPUT                   :
        case PAN_PARAM_S_AV_SPDIF_FORMAT                   :
        case PAN_PARAM_S_AV_HDMI_DIGITAL_AUDIO_FORMAT      :
        case PAN_PARAM_S_HDMI_SUPPORTED_AUDIO_MODES        :
        case PAN_PARAM_S_HDMI_CURRENT_RESOLUTION           :
        case PAN_PARAM_S_HDMI_SUPPORTED_RESOLUTIONS        :
#endif
            *pInstances = 0;
        break;

#ifdef CDI
        case PAN_PARAM_S_LAN_i_CONNECTION_SPEED      :
        case PAN_PARAM_S_LAN_i_CONNECTION_DUPLEX     :
        case PAN_PARAM_S_LAN_i_CONNECTION_STATUS     :
        case PAN_PARAM_S_LAN_i_IP_ADDRESS             :
        case PAN_PARAM_S_LAN_i_STB_NETMASK           :
        case PAN_PARAM_S_LAN_i_DEFAULT_GATEWAY_IP    :
        case PAN_PARAM_S_LAN_i_DNS_IP                :
        case PAN_PARAM_S_LAN_i_MACADDRESS            :
        case PAN_PARAM_U_LAN_i_TOTAL_BYTES_SENT      :
        case PAN_PARAM_U_LAN_i_TOTAL_BYTES_RECEIVED  :
        case PAN_PARAM_U_LAN_i_TOTAL_PACKETS_SENT    :
        case PAN_PARAM_U_LAN_i_TOTAL_PACKETS_RECEIVED:
        case PAN_PARAM_U_LAN_i_CONNECTION_UPTIME:
#endif
            /*All other single dimension parameters are considered to have a single instance*/
            *pInstances = 1;
        break;

        default:
            status = COREDIAG_API_STATUS_INVALID_PARAMETER;
        break;
    }

    COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "COREDIAG_GetNumberofInstances","Number of instances %d Exit status %lu ",*pInstances,status) );
    return status;
}

static STATUS MapSatelliteModulationToCoreDiagValue(_in_ UBYTE modulation, _out_
COREDIAG_API_ABSTRACT_DATA_STORAGE *value)
{
    STATUS status = ERROR;

    COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MapSatelliteModulationToCoreDiagValue",
                                      "Modulation : [%d]",modulation));

    if (value->string != NULL)
    {
        switch (GET_MODULATION_SYSTEM(modulation))
        {
            case DVB_SYSTEM_DVB_S :
                sprintf(value->string, "DVB-S");
                status = OK;
                break;
            case DVB_SYSTEM_DVB_S2 :
                sprintf(value->string, "DVB-S2");
                status = OK;
                break;
            default :
                sprintf(value->string,"Error: Not Available.");
                break;
        }
    }
    return status;
}

 /******************************************************************************
 *
 *  Function Name : COREDIAG_GetParameter
 *  Description   : Retrives the value of the paramter requested.
 *  Parameters    : reqH - used to identify the request by the
                    CoreDiag module
                    param - requested parameter
                    iVec - the array cotaining dimension and instance of the
                    parameter
                    pValue - value of the parameter to be filled
 *  Returns       : COREDIAG_API_STATUS_OK
                    COREDIAG_API_STATUS_NOT_OK
                    COREDIAG_API_STATUS_INVALID_PARAMETER
*
 ******************************************************************************/
COREDIAG_API_STATUS COREDIAG_GetParameter (COREDIAG_API_REQ_H reqH,
                                                    COREDIAG_API_PARAM param,
                                                    const COREDIAG_PARAM_IVECTOR_t iVec,
                                                    COREDIAG_API_ABSTRACT_DATA_STORAGE *pValue)
{
    COREDIAG_API_STATUS corediag_status = COREDIAG_API_STATUS_OK;
    ULONG instance = 0;
    ULONG dimension = 0;
    ULONG count = 0;
    /* Data types for getting the diagnostics from netutils */
    DIAGNOSTIC_TYPE parameter;
    DIAGNOSTIC_PARAMETER value;
    /* The structure initialisation for HDMI EEDID data */
    EEDID_DIAGS eedid;
    AV_PORT port = HDMI;
    HDCP_STATUS hdcp = 0;
    USHORT decoder_output = 0;
    BOOLEAN connection_status;
    DISPLAY_RESOLUTION resolution;
    VIDEO_MODE mode;
    ULONG audio_formats[MAX_AUDIO_MODES] = {'\0'};
    ULONG num_audio = 0;
    /* Variable initialisations for tuner information */
    XCONNECTION xcon = 0;
    SERVICE_REF service = {0};
    ULONG tuner_id = 0;
    PRODUCER_DEV_TYPE tuner_type = 0;
    SVM_PL_SIGNAL_XCONN payload = {0};
    SVM_PL_SYNC_RETURN ret_status;
    ULONG frequency = 0;
    ULONG ret_ev = 0;
    TUNER_STATUS tuner_status;
    UBYTE polarisation;
    LNB_PARAMS_EX lnb={0};
    ULONG local_osc_frequency=0;
    /* For smart card parameters */
    CA_ATTRIBUTE ca_attribute;
    UBYTE region = 0;
    COUNTRY_CODE country_code = {{0}};
    NDS_TIME ndstime = {0,0};
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
#ifdef HDTV
    DEVICE_NO decoder;
#endif /* HDTV */
    STATUS status = OK;
    UBYTE num_active_sat_frontend = 0, total_num_sat_frontends = 0;
    UBYTE num_active_cable_frontend = 0, total_num_cable_frontends = 0;
    UBYTE num_active_terrestrial_frontend = 0,total_num_terrestrial_frontends = 0;
    UBYTE num_active_ip_frontend = 0, total_num_ip_frontends = 0;
    UBYTE num_active_nwf_frontend = 0,total_num_nwf_frontends = 0;
    LONG numberOfLED=0;
    COREDIAG_API_ABSTRACT_DATA_STORAGE pNewVal={0};
#ifdef ENABLE_SATCR_SUPPORT
    POLARISATION temp_polarisation;
    SATCR_LNB_PARAMS lnb_params = {0};
#endif /* ENABLE_SATCR_SUPPORT */
    DELIVERY_DESC delivery_descriptor={0};
    USHORT orbital_position=0;
    UBYTE west_east_flag=0;
    UBYTE selected_lnb=0;
    BOOLEAN activate22KHztone=FALSE;
    RF_STRENGTH_CAPABILITY rf_strength_cap = {0};

    COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "COREDIAG_GetParameter","Entering"));

    eedid.vid_modes_supported = NULL;
    eedid.manufacturer = NULL;
    eedid.name = NULL;
    eedid.model = NULL;

    payload.signal_quality = NULL;

    /* This calculates the dimension and the instance of the parameter from iVec
        iVec is an array of length MAX_DIMENSIONS.
        Dimension is the first location containing a non-zero element.
        Instance is the value of the element */
    if (iVec != NULL)
    {
        for (count = 0; count < MAX_DIMENSIONS; count++)
        {
            if (iVec[count] != 0)
            {
                dimension = count;
                instance = iVec [count];
                break;
            }
        }
    }

    switch (param)
    {
#ifdef CDI
        case PAN_PARAM_S_LAN_i_CONNECTION_STATUS:

            parameter = STB_IP_CONNECTION_STATUS;
            status = APIGetDiagnosticParameter (parameter,&value);
            if (OK == status)
            {
                if (value.ip_status == IP_STATUS_SUCCESS)
                {
                    sprintf (pValue->string, CONNECTION_UP);
                }
                else if (value.ip_status == IP_STATUS_FAILED )
                {
                    sprintf (pValue->string, CONNECTION_DOWN);
                }
            }
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_S_LAN_i_CONNECTION_STATUS %s \n",pValue->string));
            break;
        case PAN_PARAM_S_LAN_i_CONNECTION_SPEED:

            parameter = STB_NI_LINK_SPEED;
            status = APIGetDiagnosticParameter (parameter,&value);
            if (OK == status)
            {
                ConnectionSettingsToString(value.physical_media_settings,SPEED, pValue->string);
            }
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_S_LAN_i_CONNECTION_SPEED %s \n",pValue->string));
            break;

        case PAN_PARAM_S_LAN_i_CONNECTION_DUPLEX:

            parameter = STB_NI_LINK_SPEED;
            status = APIGetDiagnosticParameter (parameter,&value);
            if (OK == status)
            {
                ConnectionSettingsToString(value.physical_media_settings,DUPLEX, pValue->string);
            }
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_S_LAN_i_CONNECTION_DUPLEX %s \n",pValue->string));
            break;
        case PAN_PARAM_S_LAN_i_IP_ADDRESS:

            parameter = STB_NI_IP_ADDRESS;
            status = APIGetDiagnosticParameter (parameter,&value);
            if (OK  == status )
            {
                ConvertToAddress(value.ip_address.address.IPv4_Address,pValue->string);
            }
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_S_LAN_i_IP_ADDRESS %s \n",pValue->string));
            break;

        case PAN_PARAM_S_LAN_i_DEFAULT_GATEWAY_IP:

            parameter = STB_NI_DEFAULT_GATEWAY;
            status = APIGetDiagnosticParameter (parameter,&value);
            if ( OK == status )
            {
                ConvertToAddress(value.ip_address.address.IPv4_Address,pValue->string);
            }
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_S_LAN_i_DEFAULT_GATEWAY_IP %s \n",pValue->string));
            break;

        case PAN_PARAM_S_LAN_i_DNS_IP:

            parameter = STB_NI_DNS_SERVER_TABLE;
            value.ipTable.instance = 0;
            status = APIGetDiagnosticParameter(parameter, &value);
            if ( OK == status )
            {
                ConvertToAddress(value.ipTable.ip_address.address.IPv4_Address,pValue->string);
            }
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_S_LAN_i_DNS_IP %s \n",pValue->string));
            break;

        case PAN_PARAM_S_LAN_i_MACADDRESS:

            parameter = STB_MAC_ADDRESS;
            status = APIGetDiagnosticParameter (parameter,&value);
            if ( OK == status )
            {
                /* Convert the MAC address to hexadecimal string */
                for (count= 0; count < MAC_ADDRESS; count++)
                {
                    sprintf((pValue->string) + strlen(pValue->string), "%x", value.mac_address[count]);
                    if (count < MAC_ADDRESS-1)
                    {
                        sprintf((pValue->string) + strlen(pValue->string), "%s", MAC_SEPARATOR);
                    }
                }
            }
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_S_LAN_i_MACADDRESS %s \n",pValue->string));
            break;

        case PAN_PARAM_S_LAN_i_STB_NETMASK:

            parameter = STB_NI_SUB_NET_MASK;
            status = APIGetDiagnosticParameter (parameter,&value);
            if ( OK == status )
            {
                ConvertToAddress(value.ip_address.address.IPv4_Address,pValue->string);
            }
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_S_LAN_i_STB_NETMASK %s \n",pValue->string));
            break;

        case PAN_PARAM_U_LAN_i_TOTAL_BYTES_RECEIVED:

            parameter = STB_NI_RX_BYTES_COUNT;
            status = APIGetDiagnosticParameter (parameter,&value);
            if ( OK == status )
            {
                (pValue->uint32) = value.packet_counter;
            }
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_U_LAN_i_TOTAL_BYTES_RECEIVED %d \n",pValue->uint32));
            break;

        case PAN_PARAM_U_LAN_i_TOTAL_BYTES_SENT:

            parameter = STB_NI_TX_BYTES_COUNT;
            status = APIGetDiagnosticParameter (parameter,&value);
            if ( OK == status )
            {
                pValue->uint32 = value.packet_counter;
            }
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_U_LAN_i_TOTAL_BYTES_SENT %d \n",pValue->uint32));
            break;

        case PAN_PARAM_U_LAN_i_TOTAL_PACKETS_RECEIVED:

            parameter = STB_NI_UNI_RX_COUNT;
            status = APIGetDiagnosticParameter (parameter,&value);
            if ( OK == status )
            {
                pValue->uint32 = value.packet_counter;
            }
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_U_LAN_i_TOTAL_PACKETS_RECEIVED %d \n",pValue->uint32));
            break;

        case PAN_PARAM_U_LAN_i_TOTAL_PACKETS_SENT:

            parameter = STB_NI_UNI_TX_COUNT;
            status = APIGetDiagnosticParameter (parameter,&value);
            if ( OK == status )
            {
                pValue->uint32 = value.packet_counter;
            }
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_U_LAN_i_TOTAL_PACKETS_SENT %d \n",pValue->uint32));
            break;
#endif

/*For HDMI parameters*/
#ifdef HDTV
        case PAN_PARAM_S_HDMI_STATUS:
        	/*CQ:1277469:PIP Enabling multiple decoder based component control*/
			decoder = GetDefaultContextDecoder();
            status = HDTVGetDecoderOutputs(decoder, &decoder_output);
            if (status == OK)
            {
                /* Check if the hdmi port is enabled */
                if ((decoder_output & HDMI_PORT_BIT) != HDMI_PORT_BITMASK)
                {
                    sprintf(pValue->string, HDMI_NOT_AVAILABLE);
                }
                else
                {
                    /* Find whether there is a connection on the hdmi port */
                    status = HDTVGetPortConnected(port, &connection_status);
                    if ((status == OK) && (connection_status == FALSE))
                    {
                        sprintf(pValue->string, HDMI_OFF);
                    }
                    else if ((status == OK) && (connection_status == TRUE))
                    {
                        sprintf(pValue->string, HDMI_IS_CONNECTED);
                    }
                }
            }
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_S_HDMI_STATUS %s \n",pValue->string));
            break;

        case PAN_PARAM_S_HDMI_SUPPORTED_RESOLUTIONS:

            eedid.vid_modes_supported = (VIDEO_MODES_SUPPORTED*)APIPseudoMalloc(sizeof(VIDEO_MODES_SUPPORTED));

            status = HDTVGetPortConnected(port,&connection_status);
            if ((status == OK ) && (connection_status == TRUE) && (NULL != eedid.vid_modes_supported ))
            {
                SvmVideoModesPopulated(&eedid);
                for (count = 0; count < eedid.vid_modes_supported->num_of_vid_modes; count++)
                {
                    resolution = eedid.vid_modes_supported->vid_mode[count].resolution;
                    status = status | ResolutionToString(resolution,pValue->string);
                }
            }
            else
            {
                sprintf (pValue->string, HDMI_NO_CONNECTION);
                status = OK;
            }
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_S_HDMI_SUPPORTED_RESOLUTIONS %s \n",pValue->string));
            break;

        case PAN_PARAM_S_HDMI_CURRENT_RESOLUTION:
            memset(&mode,0,sizeof(VIDEO_MODE));

            decoder = GetDefaultContextDecoder();
            status = HDTVGetPortConnected(port,&connection_status);
            if ((OK == status ) && (connection_status == TRUE))
            {
                if ( TRUE == IsAutoResolutionMatch(decoder))
                {
                    sprintf(pValue->string, AUTO_RESOLUTION);
                }
                else
                {
                    status = HDTVGetResolution(decoder,port,&mode);
                    if (OK == status)
                    {
                        resolution = mode.resolution;
                        if (status != ResolutionToString(resolution,pValue->string))
                        {
                            status = NOT_OK;
                        }
                    }
                }
            }
            else
            {
                sprintf (pValue->string, HDMI_NO_CONNECTION);
                status = OK;
            }
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_S_HDMI_CURRENT_RESOLUTION %s \n",pValue->string));
            break;

        case PAN_PARAM_S_HDMI_SUPPORTED_AUDIO_MODES:
            status = HDTVGetPortConnected(port,&connection_status);
            if ((OK == status ) && (connection_status == TRUE))
            {
                status = HDTVGetAudioModes(&num_audio, audio_formats);
                if (OK == status)
                {
                    /* Find the audio modes that are supported by the TV */
                    GetAudioModes (num_audio, audio_formats, (BYTE*)pValue->string);
                }
            }
            else
            {
                sprintf (pValue->string, HDMI_NO_CONNECTION);
                status = OK;
            }
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_S_HDMI_SUPPORTED_AUDIO_MODES %s \n",pValue->string));
            break;

        /* The audio port used */
        case PAN_PARAM_S_AV_HDMI_DIGITAL_AUDIO_FORMAT:
            status = HDTVGetPortConnected(port,&connection_status);
            if ((OK == status ) && (connection_status == TRUE))
            {
                /* If the HDMI is connected, find the audio format */
                GetAudioPortOutputFormat (DIGITAL_AUDIO_HDMI_OUTPUT, pValue->string);
            }
            else
            {
                sprintf (pValue->string, HDMI_NO_CONNECTION);
                status = OK;
            }
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_S_AV_HDMI_DIGITAL_AUDIO_FORMAT %s \n",pValue->string));
            break;

        case PAN_PARAM_S_AV_SPDIF_FORMAT:

            GetAudioPortOutputFormat (DIGITAL_AUDIO_IEC958_OUTPUT, pValue->string);
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_S_AV_SPDIF_FORMAT %s \n",pValue->string));
            break;

        case PAN_PARAM_S_AV_AUDIO_OUTPUT:

            /*This API gives the mute status for the digital audio ports*/
            status = GetMuteStatus (&connection_status);
            if (connection_status == 1)
            {
                strcpy (pValue->string,MUTE_ON);
            }
            else
            {
                strcpy (pValue->string,MUTE_OFF);
            }
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_S_AV_AUDIO_OUTPUT %d \n",pValue->string));
            break;

        case PAN_PARAM_S_HDMI_TV_VENDOR_ID:

            eedid.manufacturer = (char*)APIPseudoMalloc(EEDID_MANUFACTURER_SIZE);

            if(NULL != eedid.manufacturer)
            {
                status = HdtvEEDIDDiagnostics(&eedid);
                if (OK == status)
                {
                    strncpy(pValue->string,(char*)eedid.manufacturer,EEDID_MANUFACTURER_SIZE);
                }
                else
                {
                    strncpy(pValue->string,HDMI_NO_CONNECTION,MAX_STR_LEN);
                    status = OK;
                }
            }

            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_S_HDMI_TV_VENDOR_ID %s \n",pValue->string));
            break;

        case PAN_PARAM_S_HDMI_TV_MODEL:

            eedid.name = (char*)APIPseudoMalloc(EEDID_NAME_SIZE);

            if(NULL != eedid.name)
            {
                status = HdtvEEDIDDiagnostics(&eedid);
                if (OK == status)
                {
                    strncpy(pValue->string,(char*)eedid.name,EEDID_NAME_SIZE);
                }
                else
                {
                    strncpy(pValue->string,HDMI_NO_CONNECTION,MAX_STR_LEN);
                status = OK;
                }
            }
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_S_HDMI_TV_MODEL %s \n",pValue->string));
            break;

        case PAN_PARAM_S_HDCP_STATUS:

            status = HDTVGetAVPortHDCPStatus(port,&hdcp);
            if (OK == status)
            {
                ConvertToHDCPStatus(hdcp,pValue->string);
            }
            else
            {
                strcpy(pValue->string,"Not Available.");
                status=OK;
            }
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_S_HDCP_STATUS: [%s], status: 0x%x (%ld) \n",pValue->string, status, status));
            break;
#endif /*End of HDMI parameters*/

        case PAN_PARAM_S_TUNER_i_SIGNAL_POLARIZATION:

            tuner_id = MapTunerInstanceToID(instance,&tuner_type);
            status = GetPolarisationAndLocalOscFrequency(tuner_id, tuner_type, &polarisation, &local_osc_frequency,&lnb);
            if (OK == status)
            {
                if(polarisation == DVB_POLARISATION_H)
                {
                    sprintf(pValue->string,"%s",HORIZONTAL_POLARISATION);
                }
                else if (polarisation == DVB_POLARISATION_V)
                {
                    sprintf(pValue->string,"%s",VERTICAL_POLARISATION);
                }
            }
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_S_TUNER_i_SIGNAL_POLARIZATION %s \n",pValue->string));

            status = OK;
            break;
        case PAN_PARAM_S_TUNER_i_SIGNAL_FREQ_BAND:

            tuner_id = MapTunerInstanceToID(instance,&tuner_type);
            status = GetPolarisationAndLocalOscFrequency(tuner_id, tuner_type, &polarisation, &local_osc_frequency,&lnb);
            if (OK == status)
            {
                if (local_osc_frequency == lnb.lo1)
                {
                    sprintf(pValue->string,"%s",LOW_BAND);
                }
                else
                {
                    sprintf(pValue->string,"%s",HIGH_BAND);
                }
            }
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_S_TUNER_i_SIGNAL_FREQ_BAND %s \n",pValue->string));
            status = OK;
            break;
        case PAN_PARAM_S_TUNER_i_SIGNAL_FREQUENCY :

            tuner_id = MapTunerInstanceToID(instance,&tuner_type);
            status = GetTunerFrequency(tuner_id, tuner_type, &frequency);
            if (OK == status)
            {
                sprintf(pValue->string,"%x",(unsigned int)frequency );
            }
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_S_TUNER_i_SIGNAL_FREQUENCY %s \n",pValue->string));
            status = OK;
            break;

        case PAN_PARAM_I_TUNER_i_SIGNAL_STRENGTH :

            payload.signal_quality = (PL_SIGNAL_QUALITY_XT*)APIPseudoMalloc(sizeof(PL_SIGNAL_QUALITY_XT));

            if(NULL != payload.signal_quality)
            {
                tuner_id = MapTunerInstanceToID(instance,&tuner_type);

                (void)XCGetLock();
                status = XCCheckFrontEndUsed(tuner_type,tuner_id,&xcon);
                (void)XCFreeLock();

                if (OK == status)
                {
                    payload.xconnection = xcon;

                    status = OSQEasyPostSyncTimeout(&payload, sizeof(payload), SVM_EV_QUEUE,
                                   SVM_TASK, SVM_TASK, SVM_EV_FIND_SIGNAL_QUALITY,
                                   &ret_ev, &ret_status, sizeof(SVM_PL_SYNC_RETURN),OS_NO_TIMEOUT);

                    status = APIGetRfSignalStrengthCapability(SATELLITE_FRONTEND, tuner_id, &rf_strength_cap);
                    if(status == OK)
                    {
                        pValue->int32 = CalculateDBmicroVoltSignalStrength(payload.signal_quality->signal_level, rf_strength_cap);
                    }
                }
                else
                {
                        pValue->int32 = 0;
                }
            }
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_I_TUNER_i_SIGNAL_STRENGTH %d \n",pValue->int32));
            status = OK;
            break;

        case PAN_PARAM_U_TUNER_i_SIGNAL_STRENGTH_CENT :

            payload.signal_quality = (PL_SIGNAL_QUALITY_XT*)APIPseudoMalloc(sizeof(PL_SIGNAL_QUALITY_XT));

            if(NULL != payload.signal_quality)
            {
                tuner_id = MapTunerInstanceToID(instance,&tuner_type);

                (void)XCGetLock();
                status = XCCheckFrontEndUsed(tuner_type,tuner_id,&xcon);
                (void)XCFreeLock();

                if (OK == status)
                {
                    payload.xconnection = xcon;

                    status = OSQEasyPostSyncTimeout(&payload, sizeof(payload), SVM_EV_QUEUE,
                                   SVM_TASK, SVM_TASK, SVM_EV_FIND_SIGNAL_QUALITY,
                                   &ret_ev, &ret_status, sizeof(SVM_PL_SYNC_RETURN),OS_NO_TIMEOUT);

                    pValue->uint32 = ((payload.signal_quality->signal_level)*100) / 255;
                }
            }
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_U_TUNER_i_SIGNAL_STRENGTH_CENT %d \n",pValue->uint32));
            status = OK;
            break;

        case PAN_PARAM_U_TUNER_i_SIGNAL_QUALITY :

            payload.signal_quality = (PL_SIGNAL_QUALITY_XT*)APIPseudoMalloc(sizeof(PL_SIGNAL_QUALITY_XT));

            if(NULL != payload.signal_quality)
            {
                /* Signal Quality is calculated from Bit Error Rate and SNR  */
                tuner_id = MapTunerInstanceToID(instance,&tuner_type);

                (void)XCGetLock();
                status = XCCheckFrontEndUsed(tuner_type,tuner_id, &xcon);
                (void)XCFreeLock();

                if (OK == status)
                {
                    payload.xconnection = xcon;
                    status = OSQEasyPostSyncTimeout(&payload, sizeof(payload), SVM_EV_QUEUE,
                                   SVM_TASK, SVM_TASK, SVM_EV_FIND_SIGNAL_QUALITY,
                                   &ret_ev, &ret_status, sizeof(ret_status),OS_NO_TIMEOUT);

                    pValue->uint32 = payload.signal_quality->carrier_noise;
                }
            }
            else
            {
                    pValue->int32 = 0;
            }

            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_U_TUNER_i_SIGNAL_QUALITY %d \n",pValue->uint32));
            status = OK;
            break;


        case PAN_PARAM_U_TUNER_i_SIGNAL_QUALITY_CENT :

            payload.signal_quality = (PL_SIGNAL_QUALITY_XT*)APIPseudoMalloc(sizeof(PL_SIGNAL_QUALITY_XT));

            if(NULL != payload.signal_quality)
            {
                /* Signal Quality is calculated from Bit Error Rate and SNR  */
                tuner_id = MapTunerInstanceToID(instance,&tuner_type);
                (void)XCGetLock();
                status = XCCheckFrontEndUsed(tuner_type,tuner_id, &xcon);

                (void)XCFreeLock();
                if (OK == status)
                {
                    payload.xconnection = xcon;
                    status = OSQEasyPostSyncTimeout(&payload, sizeof(payload), SVM_EV_QUEUE,
                                   SVM_TASK, SVM_TASK, SVM_EV_FIND_SIGNAL_QUALITY,
                                   &ret_ev, &ret_status, sizeof(ret_status),OS_NO_TIMEOUT);

                    pValue->uint32 = ((payload.signal_quality->carrier_noise)*100) / 255;
                }
            }
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_U_TUNER_i_SIGNAL_QUALITY_CENT %d \n",pValue->uint32));
            status = OK;
            break;

        case PAN_PARAM_S_TUNER_i_SIGNAL_STATUS :

            tuner_id = MapTunerInstanceToID(instance,&tuner_type);
            /* Checks if tuner is locked or not */
            status = APIGetTunerStatus( tuner_id , &tuner_status);
            if (status == OK)
            {
                ConvertToTunerStatus(tuner_status, (BYTE*)pValue->string);
            }
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_S_TUNER_i_SIGNAL_STATUS %s \n",pValue->string));
            status = OK;
            break;

        case PAN_PARAM_S_TUNER_i_SIGNAL_SERVICE_ID :

            tuner_id = MapTunerInstanceToID(instance,&tuner_type);
            (void)XCGetLock();
            status = XCCheckFrontEndUsed(tuner_type,tuner_id, &xcon);
            if (status == OK )
            {
                status = XCGetCurrentServiceRef(xcon, &service);
                sprintf(pValue->string,"%d",service.service_id);
            }
            (void)XCFreeLock();
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_S_TUNER_i_SIGNAL_SERVICE_ID %s \n",pValue->string));
            status = OK;
            break;

        case PAN_PARAM_S_TUNER_i_SIGNAL_NETWORK_ID :

            tuner_id = MapTunerInstanceToID(instance,&tuner_type);
            (void)XCGetLock();
            status = XCCheckFrontEndUsed(tuner_type,tuner_id, &xcon);
            if (status == OK )
            {
                status = XCGetCurrentServiceRef(xcon, &service);
                sprintf(pValue->string,"%d",service.original_network_id);
            }
            (void)XCFreeLock();
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_S_TUNER_i_SIGNAL_NETWORK_ID %s \n",pValue->string));
            status = OK;
            break;

        case PAN_PARAM_S_TUNER_i_SIGNAL_TRANSPORT_ID :

            tuner_id = MapTunerInstanceToID(instance,&tuner_type);
            (void)XCGetLock();
            status =  XCCheckFrontEndUsed(tuner_type,tuner_id, &xcon);
            if ( OK == status)
            {
                status = XCGetCurrentServiceRef(xcon, &service);
                sprintf(pValue->string,"%d",service.transport_stream_id);
            }
            (void)XCFreeLock();
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_S_TUNER_i_SIGNAL_TRANSPORT_ID %s \n",pValue->string));
            status = OK;
            break;

#if 0 /*Subtitle Active status is retrieved from engine from persistant store*/
        case PAN_PARAM_B_USER_SUBTITLES_ACTIVE :

            status = IsInteractiveSubtitleEnabled();
            pValue->boolean = status;
            status = OK;
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_B_USER_SUBTITLES_ACTIVE %d \n",pValue->boolean));
            break;
#endif            
#if 0
        case PAN_PARAM_D_CA_LAST_CALLBACK_DATETIME:

            if (CA_GetAttribute(CA_LAST_CALLBACK, &ca_attribute) != NULL)
            {
                /* Conversion to NDS time (utc & mjd)*/
                ndstime.mutc =
                    (ULONG)((ca_attribute.ca_last_callback.tm_hour * 3600) +
                    (ca_attribute.ca_last_callback.tm_min * 60) +
                    (ca_attribute.ca_last_callback.tm_sec));

                YMDToMjd(&ndstime.mjd,
                         (USHORT)ca_attribute.ca_last_callback.tm_year,
                         (UBYTE)ca_attribute.ca_last_callback.tm_mon,
                         (UBYTE)ca_attribute.ca_last_callback.tm_mday);
            }
            else
            {
                /* Couldn't get last reportback time */
                status = NOT_OK;
            }
            pValue->dateTime = ConvertNdsTimeToTimeStamp(&ndstime);
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_D_CA_LAST_CALLBACK_DATETIME %d \n",pValue->dateTime));

            break;

        case PAN_PARAM_S_CA_LAST_CALLBACK_STATUS:

            if (CA_GetAttribute(CA_LAST_CALLBACK_STATUS, &ca_attribute) != NULL)
            {
                if (CBD_COMPLETED_OK == (CB_DIAG_STATUS)ca_attribute.ca_last_callback_status)
                {
                    sprintf(pValue->string, LAST_REPORT_SUCCESS);
                }
                else
                {
                    sprintf(pValue->string, LAST_REPORT_FAIL);
                }
            }
            else
            {
                /* couldn't get last reportback status */
                status = NOT_OK;
            }
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_S_CA_LAST_CALLBACK_STATUS %s \n",pValue->string));
            break;
#endif

        case PAN_PARAM_S_STB_COUNTRY:

            status = GetCountryAndRegionId(&region,country_code.country);
            if (status == OK)
            {
                strncpy(pValue->string, (char*)country_code.country,MAX_STR_LEN);
            }
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_S_STB_COUNTRY %s \n",pValue->string));
            break;

        case PAN_PARAM_S_CASC_REGION_ID:

            status = GetCountryAndRegionId(&region,country_code.country);
            if (status == OK)
            {
                sprintf(pValue->string,"%d",region);
            }
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_S_CASC_REGION_ID %s \n",pValue->string));
            break;

        case PAN_PARAM_U_LNB_SETTINGS_DISEQC_PORT:
            tuner_id = MapTunerInstanceToID(instance,&tuner_type);
            status = GetPolarisationAndLocalOscFrequency(tuner_id, tuner_type, &polarisation, &local_osc_frequency,&lnb);

            if (OK == status)
            {
                 pValue->uint32=lnb.diseqc_port_mapped;
            }
            else
            {
                 pValue->uint32=0;
            }
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_U_LNB_SETTINGS_DISEQC_PORT %lu \n",pValue->uint32));
            status = OK;
            break;

        case PAN_PARAM_S_LNB_SETTINGS_HIGH_BAND_FREQUENCY:
            tuner_id = MapTunerInstanceToID(instance,&tuner_type);
            status = GetPolarisationAndLocalOscFrequency(tuner_id, tuner_type, &polarisation, &local_osc_frequency,&lnb);

            if (OK == status)
            {
                 sprintf(pValue->string,"%lu",lnb.lo2);
            }
            else
            {
                 sprintf(pValue->string,"Error: Not Available.");
            }
             COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_S_LNB_SETTINGS_LOW_BAND_FREQUENCY %s \n",pValue->string));

            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_S_LNB_SETTINGS_HIGH_BAND_FREQUENCY %s \n",pValue->string));
            status = OK;
            break;

        case PAN_PARAM_E_LNB_SETTINGS_HIGH_BAND_SELECTION:   // Enum: TypeA, TypeB, UserA, UserB, UserFrequency
/*
            Note: Band Selection was being shown in CEPG. It was expected to be an Enum ( i.e. TypeA or TypeB or UserA or UserB or UserFrequency ).
            Based on discussion with architect, its agreed to display it as not applicable.

*/
            pValue->panEnum= PAN_ENUM_LNB_SETTINGS_HIGH_BAND_SELECTION_Not_Applicable;	/* TBD */  // Check Type A in Evolution.xml.. Duplicate values

            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_E_LNB_SETTINGS_HIGH_BAND_SELECTION Enum: %d \n",pValue->panEnum));
            status = OK;
            break;

        case PAN_PARAM_E_LNB_SETTINGS_INPUT_SOURCE:
            if ((SWITCH_MODE_SATCR == GetDiSEqCSwitchMode())|| (SWITCH_MODE_EN50607 == GetDiSEqCSwitchMode()))
            {
                 pValue->panEnum= PAN_ENUM_LNB_SETTINGS_INPUT_SOURCE_SatCR;
            }
            else
            {
                 pValue->panEnum= PAN_ENUM_LNB_SETTINGS_INPUT_SOURCE_LNB;
            }

            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_E_LNB_SETTINGS_INPUT_SOURCE Enum: %d \n",pValue->panEnum));
            status = OK;
            break;

        case PAN_PARAM_S_LNB_SETTINGS_LOW_BAND_FREQUENCY:
            tuner_id = MapTunerInstanceToID(instance,&tuner_type);
            status = GetPolarisationAndLocalOscFrequency(tuner_id, tuner_type, &polarisation, &local_osc_frequency,&lnb);

            if (OK == status)
            {
                 sprintf(pValue->string,"%lu",lnb.lo1);
            }
            else
            {
                 sprintf(pValue->string,"Error: Not Available.");
            }
             COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_S_LNB_SETTINGS_LOW_BAND_FREQUENCY: %s \n",pValue->string));

            status = OK;
            break;

        case PAN_PARAM_E_LNB_SETTINGS_LOW_BAND_SELECTION:  // Enum: TypeA, TypeB, UserA, UserB, UserFrequency
/*
            Note: Band Selection was being shown in CEPG. It was expected to be an Enum ( i.e. TypeA or TypeB or UserA or UserB or UserFrequency ).
            Based on discussion with architect, its agreed to display it as not applicable.

*/
            pValue->panEnum= PAN_ENUM_LNB_SETTINGS_LOW_BAND_SELECTION_Not_Applicable;
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_E_LNB_SETTINGS_LOW_BAND_SELECTION Enum: %d \n",pValue->panEnum));
            status = OK;
            break;

        case PAN_PARAM_E_LNB_SETTINGS_LOW_SWITCHING_MODE:   // Enum: Tone / None
            tuner_id = MapTunerInstanceToID(instance,&tuner_type);

            (void)XCGetLock();
            status = XCCheckFrontEndUsed(tuner_type,tuner_id,&xcon);
            (void)XCFreeLock();

            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_E_LNB_SETTINGS_LOW_SWITCHING_MODE  tuner_id: %d, tuner_type:%d \n",tuner_id, tuner_type));

            if((status = XCGetDeliveryDesc(xcon, &delivery_descriptor))== OK)
            {
		    orbital_position = delivery_descriptor.network.satellite.orbital_position;
		    west_east_flag = delivery_descriptor.network.satellite.west_east_flag;

	            status = GetLNBNumber(orbital_position,
	                                    west_east_flag,
	                                    (ConvertBCD(delivery_descriptor.network.satellite.frequency) * 10),
	                                    &selected_lnb);

			if (OK == status)
			{
				activate22KHztone = GetLnb22khzToneSelection(selected_lnb, delivery_descriptor.network.satellite.frequency);
			}
            	}

		if( activate22KHztone == TRUE)
		{
			pValue->panEnum= PAN_ENUM_LNB_SETTINGS_LOW_SWITCHING_MODE_Tone;
		}
		else
		{
			pValue->panEnum= PAN_ENUM_LNB_SETTINGS_LOW_SWITCHING_MODE_None;
		}

            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_E_LNB_SETTINGS_LOW_SWITCHING_MODE : %d , activate22KHztone: %d, status: 0x%x\n",pValue->panEnum, activate22KHztone, status));
            status = OK;
            break;

        case PAN_PARAM_S_TUNER_i_SIGNAL_MODULATION:
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_S_TUNER_i_SIGNAL_MODULATION"));

            tuner_id = MapTunerInstanceToID(instance,&tuner_type);

            (void)XCGetLock();
            status = XCCheckFrontEndUsed(tuner_type,tuner_id,&xcon);
            (void)XCFreeLock();

            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_S_TUNER_i_SIGNAL_MODULATION tuner_id: %d, tuner_type:%d \n",tuner_id, tuner_type));

            if((status = XCGetDeliveryDesc(xcon, &delivery_descriptor))== OK)
            {
		switch (delivery_descriptor.tag)
		{
                    case DT_SAT_DELIVERY_SYSTEM:
				MapSatelliteModulationToCoreDiagValue(delivery_descriptor.network.satellite.modulation, pValue);
                        break;

                    case DT_CABLE_DELIVERY_SYSTEM:
                    case DT_TERRESTRIAL_DELIVERY_SYSTEM:
                    case DT_ANALOGUE_CABLE_DELIVERY_SYSTEM:
                    case DT_T2_TERRESTRIAL_DELIVERY_SYSTEM:
#ifdef ENABLE_ISDBTb_SUPPORT
                    case DT_ISDBTb_TERRESTRIAL_DELIVERY_SYSTEM:
#endif /*ENABLE_ISDBTb_SUPPORT*/
				sprintf(pValue->string,"To be implemented");
                        break;

                    default:
				sprintf(pValue->string,"Unknown");
                        break;
		}
            }
            else
            {
		//sprintf(pValue->string,"Error: Unknown");
            }

            status = OK;
            break;

        case PAN_PARAM_S_LNB_SETTINGS_TS_DELIVERY_DESCRIPTION:
            tuner_id = MapTunerInstanceToID(instance,&tuner_type);

            (void)XCGetLock();
            status = XCCheckFrontEndUsed(tuner_type,tuner_id,&xcon);
            (void)XCFreeLock();

            if((status = XCGetDeliveryDesc(xcon, &delivery_descriptor))== OK)
            {
		switch (delivery_descriptor.tag)
		{
                    case DT_SAT_DELIVERY_SYSTEM:
				sprintf(pValue->string,"Satellite");
                        break;

                    case DT_CABLE_DELIVERY_SYSTEM:
				sprintf(pValue->string,"Cable");
                        break;

                    case DT_TERRESTRIAL_DELIVERY_SYSTEM:
				sprintf(pValue->string,"Terrestrial");
                        break;

                    case DT_ANALOGUE_CABLE_DELIVERY_SYSTEM:
				sprintf(pValue->string,"Analogue Cable");
                        break;

                    case DT_T2_TERRESTRIAL_DELIVERY_SYSTEM:
				sprintf(pValue->string,"T2 Terrestrial");
                        break;

#ifdef ENABLE_ISDBTb_SUPPORT
                    case DT_ISDBTb_TERRESTRIAL_DELIVERY_SYSTEM:
				sprintf(pValue->string,"ISDBTb Terrestrial");
                        break;
#endif /*ENABLE_ISDBTb_SUPPORT*/

                    default:
				sprintf(pValue->string,"Unknown");
                        break;
		}
            }
            else
            {
                    sprintf(pValue->string,"Error: Unknown");
            }

              COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_S_LNB_SETTINGS_TS_DELIVERY_DESCRIPTION %s \n",pValue->string));
            status = OK;
            break;

        case PAN_PARAM_E_LNB_SETTINGS_TYPE:   // Enum: SingleBand / Universal / SatCR
            if ((SWITCH_MODE_SATCR == GetDiSEqCSwitchMode())|| (SWITCH_MODE_EN50607 == GetDiSEqCSwitchMode()))
            {
                 pValue->panEnum= PAN_ENUM_LNB_SETTINGS_TYPE_SatCR;
            }
            else
            {
                 tuner_id = MapTunerInstanceToID(instance,&tuner_type);
                 status = GetPolarisationAndLocalOscFrequency(tuner_id, tuner_type, &polarisation, &local_osc_frequency,&lnb);

                 if (lnb.lo1 == lnb.lo2)
                 {
	                 pValue->panEnum= PAN_ENUM_LNB_SETTINGS_TYPE_SingleBand;
                 }
                 else
                 {
	                 pValue->panEnum= PAN_ENUM_LNB_SETTINGS_TYPE_Universal;
                 }
            }
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter",
                                      "PAN_PARAM_E_LNB_SETTINGS_TYPE %ld, Enum: %d \n",lnb.lnb_type,pValue->panEnum));
            status = OK;
            break;

	case PAN_PARAM_U_RF_TUNER_NUMBER_OF_ENTRIES:
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter", "PAN_PARAM_U_RF_TUNER_NUMBER_OF_ENTRIES"));
            status =  APIGetNumberOfTuners(SATELLITE_FRONTEND, &num_active_sat_frontend, &total_num_sat_frontends);
            status|=  APIGetNumberOfTuners(CABLE_FRONTEND, &num_active_cable_frontend, &total_num_cable_frontends);
            status|=  APIGetNumberOfTuners(TERRESTRIAL_FRONTEND, &num_active_terrestrial_frontend, &total_num_terrestrial_frontends);
/*
		// Note: IP tuners to be excluded from the number of tuners
		status|=  APIGetNumberOfTuners(NWF_FRONTEND, &num_active_nwf_frontend, &total_num_nwf_frontends);
		status|=  APIGetNumberOfTuners(IP_FRONTEND, &num_active_ip_frontend, &total_num_ip_frontends);
*/
            if (status == OK)
            {
                pValue->uint32 = num_active_sat_frontend + num_active_cable_frontend + num_active_ip_frontend + num_active_terrestrial_frontend + num_active_nwf_frontend;
            }
            else
            {
                pValue->uint32 = 0;
                status = NOT_OK;
            }
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter", "num_active_sat_frontend: %d, total_num_sat_frontends: %d",num_active_sat_frontend,total_num_sat_frontends));
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter", "num_active_cable_frontend: %d, total_num_cable_frontends: %d",num_active_cable_frontend,total_num_cable_frontends));
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter", "num_active_ip_frontend: %d, total_num_ip_frontends: %d",num_active_ip_frontend,total_num_ip_frontends));
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter", "num_active_terrestrial_frontend: %d, total_num_terrestrial_frontends: %d",num_active_terrestrial_frontend,total_num_terrestrial_frontends));
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter", "num_active_nwf_frontend: %d, total_num_nwf_frontends: %d",num_active_nwf_frontend,total_num_nwf_frontends));

            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter", "PAN_PARAM_U_RF_TUNER_NUMBER_OF_ENTRIES.. Number of Tuners: %d",pValue->uint32));
            status = OK;
            break;


	case PAN_PARAM_U_LED_NUMBER_OF_ENTRIES:
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter", "PAN_PARAM_U_LED_NUMBER_OF_ENTRIES"));
             numberOfLED = 0;   /* Note: Currently not being used.. To get the correct value, fetch "numIndicators" or "ledCust->noOfEntries" from "shim_fpindicator.c" */
            if (status == OK)
            {
                pValue->uint32 = numberOfLED;
            }
            else
            {
                pValue->uint32 = 0;
                status = NOT_OK;
            }
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter", "PAN_PARAM_U_LED_NUMBER_OF_ENTRIES.. Number of LED Entries: %d",pValue->uint32));
            status = OK;
            break;

	case PAN_PARAM_U_LAN_i_CONNECTION_UPTIME:
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter", "PAN_PARAM_U_LAN_i_CONNECTION_UPTIME"));

            parameter = STB_NI_LAN_UP_TIME;
            status = APIGetDiagnosticParameter (parameter,&value);
            if ( OK == status )
            {
                pValue->uint32 = value.lan_up_time_in_secs;
            }
            else
            {
                pValue->uint32 = 0;
                status = NOT_OK;
            }
	     pNewVal.uint32=pValue->uint32;
            status= COREDIAG_API_PARAM_Changed(PAN_PARAM_U_LAN_i_CONNECTION_UPTIME,iVec, &pNewVal);
            COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDIAG_GetParameter", "PAN_PARAM_U_LAN_i_CONNECTION_UPTIME.. Lan up time: %ld secs",pValue->uint32));
            status = OK;
            break;

        default:
            status = NOT_OK;
            break;

    }

    if (NULL != eedid.vid_modes_supported)
    {
        APIPseudoFree (eedid.vid_modes_supported);
        eedid.vid_modes_supported = NULL;
    }
    if (NULL != payload.signal_quality)
    {
        APIPseudoFree (payload.signal_quality);
        payload.signal_quality = NULL;
    }

    if(NULL != eedid.manufacturer)
    {
        APIPseudoFree(eedid.manufacturer);
        eedid.manufacturer = NULL;
    }

    if(NULL != eedid.name)
    {
        APIPseudoFree(eedid.name);
        eedid.name = NULL;
    }

    if (status != OK)
    {
        corediag_status = COREDIAG_API_STATUS_NOT_OK;
    }

    COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "COREDIAG_GetParameter","Exit status %lu ",corediag_status));
    return (corediag_status);
}

/****************************************************************************
 *
 *  Function Name : NotifyTunerStateChanged
 *  Description   : This function informs CoreDiag of a change in tuner status,
                    if the remote debugging compilation switch is on.
 *
 *  Arguments In  : type - tuner type
                    number - tuner id
                    status - tuner status
 *  Arguments Out : None
 *
 *  Returns       : None
 *
 ******************************************************************************/
void NotifyTunerStateChanged (PRODUCER_DEV_TYPE type,DEVICE_NO number,TUNER_STATUS status )
{
    TUNER_PARAMS new_value;
    new_value.tuner_status = status;
    new_value.type = type;
    new_value.number = number;
    /* The change in the state of tuner is to be notified to CoreDiag */
    NotifyParameterChange(PAN_PARAM_S_TUNER_i_SIGNAL_STATUS,&new_value);
}

/******************************************************************************
 *
 *  Function Name : NotifyParameterChange
 *  Description   : This function notifies CoreDiag whenever there is a change
                    in the value of the parameter.
 *  Parameters    : tuner_status - the enum for the tuner status
                    status_string - the equalient string value of the status
 *  Returns       : None
 *
 ******************************************************************************/

void NotifyParameterChange(COREDIAG_API_PARAM param,void* new_value)
{

    COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NotifyParameterChange","Entering ") );

    TUNER_PARAMS* value = NULL;
    ULONG instance      = 0;
    ULONG current_value = 0;
    BYTE current_str[MAX_STR_LEN] = {'\0'};
    BYTE new_str[MAX_STR_LEN]     = {'\0'};
    COREDIAG_PARAM_IVECTOR_t iVec = {0,0,0,0};
    COREDIAG_API_ABSTRACT_DATA_STORAGE pNewVal;

    BOOLEAN is_notify = FALSE;

    switch (param)
    {
        /* This is for notification of change in tuner status */
        case PAN_PARAM_S_TUNER_i_SIGNAL_STATUS:
        {
            pNewVal.string = (char*)new_str;

            value = (TUNER_PARAMS*)new_value;
            /* Finds the instance corresponding to the tuner id */
            instance = MapTunerIDToInstance(value->type,value->number);

            if (f_tuner_st[instance].tuner_status != value->tuner_status)
            {
                is_notify = TRUE;
                current_value = (ULONG)f_tuner_st[instance].tuner_status;
                f_tuner_st[instance].tuner_status = value->tuner_status;
                ConvertToTunerStatus((TUNER_STATUS)current_value, current_str);
                iVec[0] = instance;
                ConvertToTunerStatus((value->tuner_status), (BYTE*)(pNewVal.string));

            }
        }
            break;
        default:
            break;
     }
     if (is_notify == TRUE)
     {
        COREDIAG_API_PARAM_Changed (param, iVec, &pNewVal);
     }
     COREDIAG_CLIENT_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NotifyParameterChange", "Exiting"));
}


/******************************************************************************
 *
 *  Function Name : ConvertToTunerStatus
 *  Description   : Takes the tuner status as an enum and converts it into a string.
 *  Parameters    : tuner_status - the enum for the tuner status
                    status_string - the equalient string value of the status
 *  Returns       : None
 *
 ******************************************************************************/

static void ConvertToTunerStatus(TUNER_STATUS tuner_status, BYTE* status_string)
{
    if (tuner_status == TUNER_LOCKED)
        strncpy((char*)status_string,TUNER_STATUS_LOCKED,MAX_STR_LEN);
    if (tuner_status == TUNER_NOT_LOCKED)
        strncpy((char*)status_string,TUNER_STATUS_UNLOCKED,MAX_STR_LEN);
    if (tuner_status == TUNER_NOT_USED)
        strncpy((char*)status_string,TUNER_STATUS_UNUSED,MAX_STR_LEN);
}



/******************************************************************************
 *
 *  Function Name : ConvertToAddress
 *  Description   : Takes an integer and converts it into a string.
                    This static function is used to convert parameters like
                    IP address, MAC address, etc
 *  Parameters    : n - the integer address
                    address - the address as a string
 *  Returns       : None
 *
 ******************************************************************************/
static void ConvertToAddress(ULONG n,char *address)
{
    ULONG temp = 0;
    ULONG  i    = 0;
    UBYTE addr[ARRAY_SIZE] = {'\0'};
    for (i = 0;i < ARRAY_SIZE ; i++)
    {
        temp = (n >> (i * BYTESIZE));
        addr[i] = temp & 0xFF;
        sprintf(address+strlen(address),"%d",addr[i]);
        if (i < ARRAY_SIZE - 1)
        {
            sprintf(address+strlen(address),"%s",LAN_SEPARATOR);
        }
    }
}

 /******************************************************************************
 *
 *  Function Name : AddToString
 *  Description   : This static function appends the 2nd input string with the
                    1st input argument and uses a delimitor in between.
 *  Parameters    : str - the string to be appended
                    newstr - the string whose value is to be appended
 *  Returns       : None
 *
 ******************************************************************************/
static void AddToString(UBYTE *str,UBYTE *newstr)
{
    if (strlen((char*)str) == 0)
    {
        sprintf((char*)str,"%s",newstr);
        str[strlen((char*)str) + 1] = '\0';
    }
    else
    {
        sprintf ((char*)str + strlen((char*)str),"|%s",newstr);
    }
}

 /******************************************************************************
 *
 *  Function Name : MapTunerInstanceToID
 *  Description   : This static function is to be called everytime a parameter
                    is a tuner. It converts the instance id to the tuner id
                    depending on the tuner type.
 *  Parameters    : instance - the instance of the tuner
                    type - the type of tuner
 *  Returns       : None
 *
 ******************************************************************************/
static ULONG MapTunerInstanceToID(ULONG instance, PRODUCER_DEV_TYPE* type)
{

    ULONG num = 0; /*number of tuners of each frontend type*/
    ULONG id  = 0;
    ULONG tuner_count = 0; /*The cumulative number of tuners*/

    do
    {
        /*Retrives the number of satellite tuners */
        num = XCGetNumberOfSatFrontends();
        tuner_count = num;
        if (tuner_count >= instance)
        {
            *type = PDT_SATFRONTEND;
            break;
        }
        /*Retrives the number of cable tuners */
        num = XCGetNumberOfCableFrontends();
        tuner_count+= XCGetNumberOfCableFrontends();
        if (tuner_count >= instance)
        {
            *type = PDT_CABLEFRONTEND;
            break;
        }
        /*Retrives the number of DTT tuners */
        num = XCGetNumberOfDTTFrontends();
        tuner_count+= XCGetNumberOfDTTFrontends();
        if (tuner_count >= instance)
        {
            *type = PDT_DTTVFRONTEND;
            break;
        }

    }while (0);

    id = instance - (tuner_count - num) - 1;
    return id;
}

 /******************************************************************************
 *
 *  Function Name : MapTunerIDToInstance
 *  Description   : This static function is to be called everytime a parameter
                    is a tuner. It converts the tuner id to instance id,
                    depending on the tuner type.
 *  Parameters    : type - the type of tuner
                    number - the id of the tuner
 *  Returns       : None
 *
 ******************************************************************************/
static ULONG MapTunerIDToInstance(PRODUCER_DEV_TYPE type,DEVICE_NO number)
{

    ULONG count    = 0; /*number of tuners of each frontend type*/
    ULONG instance = 0;

    do
    {
        if (type == PDT_SATFRONTEND)
        {
            break;
        }
        count = XCGetNumberOfSatFrontends();

        if (type == PDT_CABLEFRONTEND)
        {
            break;
        }
        /*Retrives the number of cable tuners */
        count+= XCGetNumberOfCableFrontends();

        if (type == PDT_DTTVFRONTEND)
        {
            break;
        }
        /*Retrives the number of DTT tuners */
        count+= XCGetNumberOfDTTFrontends();

        if (type == PDT_MEMORYFRONTEND)
        {
            break;
        }

    }while (0);

    instance = count + number + 1 ;
    return instance;
}


/******************************************************************************
 *
 *  Function Name : ResolutionToString
 *  Description   : Takes the resolution in the form of an  integer and
                    converts it into a text string.
 *  Parameters    : temp - the resolution
                    pValue - text form of the resolution
 *  Returns       : None
 *
******************************************************************************/
static STATUS ResolutionToString(DISPLAY_RESOLUTION temp, char* pValue)
{

    DISPLAY_RESOLUTION_DEF res;
    STATUS status = OK;

    status = GetDisplayResolutionDef(temp, &res);
    if (status == OK)
    {
        if (strlen(pValue) == 0)
        {
            sprintf(pValue,"%d%c",res.vertical,res.interlaced ? 'i' : 'p');
        }
        else
        {
            sprintf(pValue,"%s|%d%c",pValue,res.vertical,res.interlaced ? 'i' : 'p');
        }
    }
    else
    {
        status = NOT_OK;
    }
    return status;

}

/******************************************************************************
 *
 *  Function Name : ConnectionSettingsToString
 *  Description   : Converts the lan settings of speed and duplex to the
                    corresponding strings.
 *  Parameters    : media_settings - the structure containing the speed & duplex
                    pValue - text form of the resolution
 *  Returns       : None
 *
******************************************************************************/

static void ConnectionSettingsToString(PHYSICAL_MEDIA_SETTINGS media_settings, ULONG param, char* pValue)
{

    if (param == SPEED)
    {
        if ((media_settings.speed == SPEED_0) || (media_settings.speed == SPEED_0_AUTO))
        {
            strcpy(pValue, CONNECTION_SPEED_0);
        }

        if ((media_settings.speed == SPEED_10) || (media_settings.speed == SPEED_10_AUTO))
        {
            strcpy(pValue, CONNECTION_SPEED_10);
        }

        if ((media_settings.speed == SPEED_100) || (media_settings.speed == SPEED_100_AUTO))
        {
           strcpy(pValue,CONNECTION_SPEED_100);
        }

        if ((media_settings.speed == SPEED_1000) || (media_settings.speed == SPEED_1000_AUTO))
        {
            strcpy(pValue,CONNECTION_SPEED_1000);
        }
    }
    else if (param == DUPLEX)
    {
        if ((media_settings.duplex == DUPLEX_HALF) || (media_settings.duplex == DUPLEX_HALF_AUTO))
        {
            strncpy (pValue, CONNECTION_DUPLEX_HALF,MAX_STR_LEN);
        }
        else if ((media_settings.duplex == DUPLEX_FULL) || (media_settings.duplex == DUPLEX_FULL_AUTO))
        {
            strncpy (pValue, CONNECTION_DUPLEX_FULL,MAX_STR_LEN);
        }
    }
    else
    {
        strncpy (pValue, CONNECTION_UNKNOWN,MAX_STR_LEN);
    }

}

/******************************************************************************
 *
 *  Function Name : GetAudioModes
 *  Description   : Converts the audio modes to a string
 *  Parameters    : num_audio - the number of audio modes
                    audio_formats - the array of supported audio formats
                    pValue - audio formats as a string
 *  Returns       : None
 *
******************************************************************************/
/* CQ1469859: Function needs to be extended to support strings for SACD and AC3_PLUS. */
/* This change can happen only after the panorama HE specifies the definitions for the strings. */
static void GetAudioModes (ULONG num_audio, ULONG* audio_formats, BYTE* pValue)
{
    ULONG count = 0;

    for (count = 0; count < num_audio; count ++)
    {
        switch (audio_formats[count])
        {
            case EDID_AUDIO_LINEAR_PCM:
                AddToString((UBYTE*)pValue, (UBYTE*)AUDIO_PCM );
                break;
            case EDID_AUDIO_AC3:
                AddToString((UBYTE*)pValue, (UBYTE*)AUDIO_AC3);
                break;
            case EDID_AUDIO_MPEG1:
                AddToString((UBYTE*)pValue, (UBYTE*)AUDIO_MPEG1);
                break;
            case EDID_AUDIO_MP3:
                AddToString((UBYTE*)pValue, (UBYTE*)AUDIO_MP3);
                break;
            case EDID_AUDIO_MPEG2:
                AddToString((UBYTE*)pValue, (UBYTE*)AUDIO_MPEG2);
                break;
            case EDID_AUDIO_AAC:
                AddToString((UBYTE*)pValue, (UBYTE*)AUDIO_AAC);
                break;
            case EDID_AUDIO_DTS:
                AddToString((UBYTE*)pValue, (UBYTE*)AUDIO_DTS);
                break;
            case EDID_AUDIO_ATRAC:
                AddToString((UBYTE*)pValue, (UBYTE*)AUDIO_ATRAC);
                break;
            default:
                break;

        }
    }
}

/******************************************************************************
 *
 *  Function Name : ConvertToHDCPStatus
 *  Description   : Converts the hdcp status to a string
 *  Parameters    : hdcp - the status of hdcp
                    pValue - hdcp status as a string
 *  Returns       : None
 *
******************************************************************************/
static void ConvertToHDCPStatus(HDCP_STATUS hdcp, char* pValue)
{
    switch (hdcp)
    {
        case HDCP_RX_NO_HDCP_SUPPORT:
            /* hdcp is not supported */
            strncpy(pValue,HDCP_NOT_SUPPORTED,MAX_STR_LEN);
            break;
        case HDCP_OK:
            /* hdcp is supported */
            strncpy(pValue,HDCP_IS_SUPPORTED,MAX_STR_LEN);
            break;
        case HDCP_AUTHENTICATION_IN_PROGRESS:
            /* hdcp authentication is in progress */
            strncpy(pValue,HDCP_AUTHENTICATING,MAX_STR_LEN);
            break;
        default:
            /* hdcp error */
            strncpy(pValue,HDCP_UNRECOGNISED_STATUS,MAX_STR_LEN);
            break;
    }
}

/******************************************************************************
 *
 *  Function Name : GetAudioPortOutputFormat
 *  Description   : Finds the current audio format on the given port and
                    converts it to a string
 *  Parameters    : port - the input audio port
                    pValue - audio format as a string
 *  Returns       : None
 *
******************************************************************************/
static void GetAudioPortOutputFormat (DIGITAL_AUDIO_OUTPUT_TYPE port, char *pValue)
{
    DIGITAL_AUDIO_PORT_INFO audio_port_info;
    GetAudioPortInfo(port,&audio_port_info);
    if (audio_port_info.current_set_format== DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF)
    {
        strncpy(pValue, AUDIO_PCM,MAX_STR_LEN);
    }
    else if (audio_port_info.current_set_format == DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PREF)
    {
        strncpy(pValue, AUDIO_AC3,MAX_STR_LEN);
    }
}

/******************************************************************************
 *
 *  Function Name : CalculateDBmicroVoltSignalStrength
 *  Description   : Takes the raw signal strength and converts it to dbmV value
 *  Parameters    : raw_signal_strength - raw signal strength value
                    tuner_id - tuner id for which the value has to be calculated
 *  Returns       : Signal strength in dbMicroVolt
 *
******************************************************************************/
static int32_t CalculateDBmicroVoltSignalStrength(UBYTE raw_signal_strength, RF_STRENGTH_CAPABILITY rf_strength_cap)
{
    int32_t signalAdjustValue = 0;
    int32_t strengthMultiplier = 0;
    int32_t dbMicroVoltSignalStrngth = 0;
    int32_t dbMilliVoltSignalStrngth = 0;
    int32_t signalStrengthCDI = 0;
    STATUS status = NOT_OK;

    signalAdjustValue = rf_strength_cap.signal_strength_min;
    strengthMultiplier = rf_strength_cap.signal_strength_max - rf_strength_cap.signal_strength_min;
    signalStrengthCDI = (((raw_signal_strength  * strengthMultiplier)/MAX_SIGNAL_STRENGTH_VALUE)+ signalAdjustValue);
    dbMilliVoltSignalStrngth = ((signalStrengthCDI - MAX_SIGNAL_STRENGTH_VALUE)/2);
    dbMicroVoltSignalStrngth = dbMilliVoltSignalStrngth + DBMV_TO_DBUV_CONVERSION_FACTOR;

    return dbMicroVoltSignalStrngth;
}



