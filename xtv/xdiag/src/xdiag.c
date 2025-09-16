/*****************************************************************************
*  Copyright (c) 2003  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             :
*  Task/Module Name         : XDIAG
*  File Name                : xdiag.c
*  Author                   : Sahana Vadwa
*  Creation Date            :
*  Description              : XDIAG main file
*
******************************************************************************/

#include "xdiag_prv.h"
#include "systemlang.h"
#include "systemstring.h"
#include "type.h"
#include "xtvtypes.h"
#include "apitype.h"
#include "multiple_storage_device.h"
#include "xtvfs_ATA_Wrapper_low.h"
#include "x37_xdevman.h"
#include "x37_ctlg.h"

/*---------------------------------------------------------------------------*/
/*--------------- DEFINES ---------------------------------------------------*/

#define MAX_EVENT_NAME_LENGTH   (256)
#define MAX_CHANNEL_NAME_LENGTH   (256)
#define SMART_CONFIGURATION_PKT_SIZE    (12)
#define MAX_NUM_CONFIGURATION_ATTRIBUTES (30)

/* refer "apitype.h" for encoding type  */
#define XDIAG_ENC_ENGLISH_6937_DVB               (0)
#define XDIAG_ENC_LATIN_8859_1                   (0x100001)
#define XDIAG_ENC_LATIN_8859_2                   (0x100002)
#define XDIAG_ENC_LATIN_8859_3                   (0x100003)
#define XDIAG_ENC_LATIN_8859_4                   (0x100004)
#define XDIAG_ENC_RUSSIAN_CYRILIC_8859_5         (0x100005)
#define XDIAG_ENC_RUSSIAN_CYRILIC_8859_5_SHRT    (DVB_CYRILLIC_PRE)
#define XDIAG_ENC_ARABIC_8859_6                  (0x100006)
#define XDIAG_ENC_ARABIC_8859_6_SHRT             (DVB_ARABIC_PRE)
#define XDIAG_ENC_GREEK_8859_7                   (0x100007)
#define XDIAG_ENC_GREEK_8859_7_SHRT              (DVB_GREEK_PRE)
#define XDIAG_ENC_HEBREW_8859_8                  (0x100008)
#define XDIAG_ENC_HEBREW_8859_8_SHRT             (DVB_HEBREW_PRE)
#define XDIAG_ENC_LATIN_8859_9                   (0x100009)
#define XDIAG_ENC_LATIN_8859_9_SHRT              (DVB_LATIN5_PRE)
#define XDIAG_ENC_LATIN_8859_10                  (0x10000a)
#define XDIAG_ENC_LATIN_8859_10_SHRT             (DVB_LATIN6_PRE)
#define XDIAG_ENC_THAI_8859_11                   (0x10000b)
#define XDIAG_ENC_THAI_8859_11_SHRT              (DVB_THAI_PRE)
#define XDIAG_ENC_BALTIC_8859_13                 (0x10000d)
#define XDIAG_ENC_BALTIC_8859_13_SHRT            (DVB_LATIN7_PRE)
#define XDIAG_ENC_CELTIC_8859_14                 (0x10000e)
#define XDIAG_ENC_CELTIC_8859_14_SHRT            (DVB_CELTIC_PRE)
#define XDIAG_ENC_WESTERN_EUR_8859_15            (0x10000f)
#define XDIAG_ENC_WESTERN_EUR_8859_15_SHRT       (DVB_LATIN9_PRE)
#define XDIAG_ENC_BMP_UNICODE_10646_1_SHRT       (DVB_UNICODE_PRE)
#define XDIAG_ENC_CHINESE_GB_2312_1980           (DVB_GB2312_PRE)
#define XDIAG_ENC_UTF8                           (DVB_UTF8_PRE)

/*---------------------------------------------------------------------------*/
XDEBUG_DEFINE_VAR(XDIAG)
XDEBUG_DEFINE_FILE("xdiag.c", XDIAG)
/*---------------------------------------------------------------------------*/
/*--------------- CONSTANTS -------------------------------------------------*/
/*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
/*--------------- VARIABLES -------------------------------------------------*/
/*---------------------------------------------------------------------------*/
const char*             xdiag_version_string = XTVSER_VERSION_STRING("XDIAG", XDIAG_VERSION);
/* Unique handle given by CoreDiag to every client */
static COREDIAG_API_REQ_H xdiag_handle;


//static XDIAG_Instance_t gxdiag_instance = { 0 };

XULONG listID = XDIAG_ILLEGAL_LISTID;
XCATHANDLE recCatHandle = XCATHANDLE_ILLEGAL;
XCATHANDLE pdlCatHandle = XCATHANDLE_ILLEGAL;
XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;
COREDIAG_HANDLER_LIST   actual_pdiag_handler = {XNULL};

static const XUCHAR xdiag_recCatName[] = "XDIAG_REC_CATALOG";
static const XUCHAR xdiag_pdlCatName[] = "XDIAG_PDL_CATALOG";
XULONG recEntries = 0;
XULONG pdlEntries = 0;
//XDEVMAN_USER_HANDLE xdiag_userHandle = XDEVMAN_ILLEGAL_HANDLE;
XDEVMAN_LOGICAL_DEVICE_HANDLE  devHandle[XDIAG_MAX_DEVICES] = {0};
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
XDEVMAN_LOGICAL_DEVICE_HANDLE  MultipleDeviceSupport_DevHandle[XDIAG_MAX_DEVICES] = {0};
#endif /* XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT */
XUSHORT numOfDevices = 0;
XUSHORT* recordedItems = XNULL;

PUBFUNC XSTATUS XDIAG_CreateSystemString(const XUCHAR*           encodedString,
                                              SYSTEMSTRING_Encoding    encoding,
                                              SYSTEMLANG_ISO639    language,
                                              SYSTEMSTRING_Handle*     pString,
                                              XULONG                  maxlen);

PUBFUNC XSTATUS XDIAG_ConvertStringEncoding(XUCHAR*               tempStr,
                                                 XULONG                lang_code,
                                                 SYSTEMSTRING_Encoding  out_encod,
                                                 XULONG                u32MaxLen,
                                                 XULONG*               convStrLen,
                                                 XUCHAR**              outStr);

PRVFUNC XSTATUS XDIAG_GetLangAndEncoding(XULONG lang_code,
                                              SYSTEMSTRING_Encoding*  p_encod,
                                              SYSTEMLANG_ISO639** p_lang);

PUBFUNC XULONG XDIAG_GetByteLen(XCHAR* bytestreamptr, XULONG maxlength,XBOOL bIsWideChar);

PUBFUNC XSTATUS XDIAG_INTL_UnInitDiagHandler(COREDIAG_HANDLER_LIST*   pdiag_handler);

XSTATUS XDIAG_Early_TERM(void);
/*---------------------------------------------------------------------------*/
/*--------------- FUNCTION PROTOTYPES ---------------------------------------*/
/*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
/*--------------- FUNCTION BODIES -------------------------------------------*/
/*---------------------------------------------------------------------------*/

XSTATUS XDIAG_Init(void)
{
    XDEBUG_DEFINE_FUNC(XDIAG_Init)
    COREDIAG_HANDLER_LIST   pdiag_handler = {XNULL};
    COREDIAG_API_STATUS corediag_status = COREDIAG_API_STATUS_NOT_OK;
    XSTATUS  status = X_ERROR;
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
    XUSHORT i = 0;
    XUSHORT num_devices=0;
    XDATA   dev_val={0};
    XULONG  capable_check=0;
#endif /* XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT */

    XDEBUG_EAPIENTER_0(0u,"Initializing XDIAG");

#ifdef XDEBUG_CONFIG_RUNTIME_SUPPORT
    status = XDEBUG_REGISTER(XDIAG, XFALSE, NORMAL_DEBUG, xdiag_version_string, XDEBUG_UNIT_TEST_NONE);
#else
    status = XDEBUG_REGISTER(XDIAG, XTRUE, NORMAL_DEBUG, xdiag_version_string, XDEBUG_UNIT_TEST_NONE);
#endif

    if(status != X_OK)
    {
        XDEBUG_HIGH_REPORT_1(0u, "XDEBUG_REGISTER failed- stat=[%d]", status);
    }

    status = XCATALOG_Open( &recCatHandle, xdiag_recCatName);
    XERR_OK_AB(status);

    status = XCATALOG_FilterSortType(recCatHandle, E_XFILTER_RECORDED, E_XSORT_TIME);
    XERR_OK_AB(status);

    status = XCATALOG_GetNumItems(recCatHandle, &recEntries);
    XERR_OK_AB(status);

    status = XCATALOG_Open( &pdlCatHandle, xdiag_pdlCatName);
    XERR_OK_AB(status);

    status = XCATALOG_FilterSortType(pdlCatHandle, E_XFILTER_DOWNLOADED, E_XSORT_TIME);
    XERR_OK_AB(status);

    status = XCATALOG_GetNumItems(pdlCatHandle, &pdlEntries);
    XERR_OK_AB(status);
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
    status = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL, devHandle, &num_devices);
    XERR_OK_AB(status);

    /* Find the internal & External disk */
    for (i = 0u; i < num_devices; i++) {
        XDEVMAN_LOGICAL_DEVICE_INFO device_info={0};

        status = XDEVMAN_GetDeviceInfo(devHandle[i], &device_info);
        XERR_OK_AB(status);
        if((status == X_OK) && ((device_info.nCapabilitiesFlags & XDEVMAN_LD_CAPABILITY_PVR) != 0)){
            if ((device_info.deviceType == E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL)
                 ||(device_info.deviceType == E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION)
               )
            {
                MultipleDeviceSupport_DevHandle[numOfDevices++]= devHandle[i];
            }
        }
    }
#else  /* XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT */
    status = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL, devHandle, &numOfDevices);
#endif /* XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT */
    //status = XDEVMAN_AddDevicesNativeUser((XCHAR *)"XDIAG", E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL, XDIAG_CbkIntlNotify, 0, &xdiag_userHandle);
    XERR_OK_AB(status);
#ifdef XDIAG_EARLY_INIT//PDLLITE platforms go with this case
    status = XDIAG_INTL_InitDiagHandler(&actual_pdiag_handler);
    corediag_status = COREDIAG_API_STATUS_CLIENT_REGISTER_SUCCESS;
    XERR_OK_AB(status);
#else //PVR platforms go with this else
    status = XDIAG_INTL_InitDiagHandler(&pdiag_handler);
    XERR_OK_AB(status);

    corediag_status = COREDIAG_API_CLIENT_Register(pdiag_handler, &xdiag_handle);
#endif // XDIAG_EARLY_INIT ends here
    if (corediag_status == COREDIAG_API_STATUS_CLIENT_REGISTER_SUCCESS)
    {
        XDEBUG_LOW_REPORT_0(0u,"COREDIAG_API_CLIENT_Register Success");
    }
    else
    {
        XDEBUG_LOW_REPORT_0(0u,"COREDIAG_API_CLIENT_Register Failed");
    }

    XDEBUG_EXIT_POINT;
    XDEBUG_APIEXIT_1(0u,"XDIAG_Init status: 0x%x", status);
    //DEBUG_ERR_STAT(status);

    return status;
}
XSTATUS XDIAG_Early_Init(void);

XSTATUS XDIAG_Term(void)
{
    XDEBUG_DEFINE_FUNC(XDIAG_Term)
    COREDIAG_API_STATUS corediag_status = COREDIAG_API_STATUS_NOT_OK;

    XSTATUS  status = X_ERROR;

    XDEBUG_EAPIENTER_0(0u,"Terminating XDIAG");

    status = XCATALOG_Close(recCatHandle);
    XERR_OK_AB(status);

    status = XCATALOG_Close(pdlCatHandle);
    XERR_OK_AB(status);

    //status = XDEVMAN_RemoveDevicesUser(xdiag_userHandle, E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL);
    //XERR_OK_AB(status);


    //DEBUG_ERR_STAT(status);

    recCatHandle = XCATHANDLE_ILLEGAL;
    pdlCatHandle = XCATHANDLE_ILLEGAL;
    //xdiag_userHandle = XDEVMAN_ILLEGAL_HANDLE;
    status = XDIAG_INTL_UnInitDiagHandler(&actual_pdiag_handler);
    XERR_OK_AB(status);

    XDEBUG_EXIT_POINT;
    XDEBUG_APIEXIT_1(0u,"XDIAG_Terminate status: 0x%x", status);

    return status;
}

PUBFUNC XSTATUS XDIAG_INTL_InitDiagHandler(COREDIAG_HANDLER_LIST*   pdiag_handler)
{
    XDEBUG_DEFINE_FUNC(XDIAG_INTL_InitDiagHandler)

    XSTATUS status = X_ERROR;

    XDEBUG_EAPIENTER_0(0u,"Register diag handler");

    if(XNULL!=pdiag_handler)
    {
        pdiag_handler->GetNumberOfReadParametersCB = XDIAG_INTL_GetNumberofReadParameters;
        pdiag_handler->GetReadParameterListCB = XDIAG_INTL_GetReadParameterList;
        pdiag_handler->GetNumberOfWriteParametersCB = XNULL;
        pdiag_handler->GetWriteParameterListCB = XNULL;
        pdiag_handler->GetNumberOfActionParametersCB = XNULL;
        pdiag_handler->GetActionListCB = XNULL;

        pdiag_handler->GetNumberofInstancesCB = XDIAG_INTL_GetNumberofInstancesCB;

        pdiag_handler->GetParameterCB = XDIAG_INTL_GetParameter;
        pdiag_handler->SetParameterCB = XNULL;

        pdiag_handler->CreateListCB = XDIAG_INTL_CreateList;
        pdiag_handler->GetInstanceRangeCB = XDIAG_INTL_GetInstanceRangeCB;
        pdiag_handler->DestroyListCB = XDIAG_INTL_DestroyList;

        pdiag_handler->RemoteActionCB = XNULL;

        status = X_OK;
    }

    XDEBUG_APIEXIT_1(0u,"XDIAG_INTL_InitDiagHandler status: 0x%x", status);

    return status;
}


PUBFUNC XSTATUS XDIAG_INTL_UnInitDiagHandler(COREDIAG_HANDLER_LIST*   pdiag_handler)
{
    XDEBUG_DEFINE_FUNC(XDIAG_INTL_InitDiagHandler)

    XSTATUS status = X_ERROR;

    XDEBUG_EAPIENTER_0(0u,"UnRegister diag handler");


    if(XNULL!=pdiag_handler)
    {
        pdiag_handler->GetNumberOfReadParametersCB = XNULL;
        pdiag_handler->GetReadParameterListCB = XNULL;
        pdiag_handler->GetNumberOfWriteParametersCB = XNULL;
        pdiag_handler->GetWriteParameterListCB = XNULL;
        pdiag_handler->GetNumberOfActionParametersCB = XNULL;
        pdiag_handler->GetActionListCB = XNULL;

        pdiag_handler->GetNumberofInstancesCB = XNULL;

        pdiag_handler->GetParameterCB = XNULL;
        pdiag_handler->SetParameterCB = XNULL;

        pdiag_handler->CreateListCB = XNULL;
        pdiag_handler->GetInstanceRangeCB = XNULL;
        pdiag_handler->DestroyListCB = XNULL;

        pdiag_handler->RemoteActionCB = XNULL;

        status = X_OK;
    }

    XDEBUG_APIEXIT_1(0u,"XDIAG_INTL_UnInitDiagHandler status: 0x%x", status);

    return status;
}

/*-------------------------------------private functions--------------------------------------*/

/* Get the number of parameters supported by the Component */
PRVFUNC COREDIAG_API_STATUS XDIAG_INTL_GetNumberofReadParameters(int32_t* num_of_items)
{
    XDEBUG_DEFINE_FUNC(XDIAG_INTL_GetNumberofParameters)

    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;

    XDEBUG_EAPIENTER_0(0u,"XDIAG Get no. of parameters");

    if(XNULL!=num_of_items)
    {
        *num_of_items = XDIAG_MAX_READ_PARAMS;
        status = COREDIAG_API_STATUS_OK;
    }

    XDEBUG_APIEXIT_1(0u,"XDIAG_INTL_GetNumberofParameters status: 0x%x", status);

    return status;
}


PRVFUNC COREDIAG_API_STATUS XDIAG_INTL_GetReadParameterList(int32_t* num_of_items,
COREDIAG_API_PARAM*   pparam_list)
{
    XDEBUG_DEFINE_FUNC(XDIAG_INTL_GetReadParameterList)

    XUSHORT  count = 0;
    /* Note: In case of updations to "param_array"   ensure "XDIAG_MAX_READ_PARAMS" is updated accordingly */
    COREDIAG_API_PARAM param_array[XDIAG_MAX_READ_PARAMS] = {
        PARAM_U_HDD_i_AVAILABLE_USER_QUOTA,
        PARAM_U_HDD_i_USER_QUOTA_SIZE,
        PARAM_U_HDD_i_AVAILABLE_NETWORK_QUOTA,
        PARAM_U_HDD_i_NETWORK_QUOTA_SIZE,
        PARAM_U_HDD_i_AVAILABLE_DATA_PARTITION,
        PARAM_U_HDD_i_DATA_PARTITION_SIZE,
        PARAM_U_PVR_SETTINGS_RECORD_SGT,
        PARAM_U_PVR_SETTINGS_RECORD_EGT,
/*      PARAM_PVR_SETTINGS_RECORD_AUTO_SGT,
        PARAM_PVR_SETTINGS_RECORD_AUTO_EGT,*/
        PARAM_S_PVR_SETTINGS_DISK_MANAGEMENT,
        PARAM_U_PVR_NUM_USER_RECORDING,
        PARAM_U_PDL_DOWNLOAD_NUMBER_OF_ENTRIES,
        PARAM_U_RECORDED_EVENT_NUMBER_OF_ENTRIES,
        PARAM_U_HARD_DISK_NUMBER_OF_ENTRIES,
        PARAM_U_PVR_SETTINGS_RB_DEPTH,
        PARAM_D_RECORDED_i_ACTUAL_START_TIME,
        PARAM_S_RECORDED_i_EVENT_NAME,
        PARAM_S_RECORDED_i_CHANNEL_NAME,
        PARAM_S_RECORDED_i_EVENT_TYPE,
        PARAM_S_RECORDED_i_CHANNEL_NUMBER,
        PARAM_U_RECORDED_i_FILE_SIZE,
        PARAM_U_RECORDED_i_DURATION,
        PARAM_D_RECORDED_i_SCHEDULED_START_TIME,
        PARAM_S_RECORDED_i_QUOTA,
        PARAM_S_RECORDED_i_REASON,
        /*PARAM_FAILED_RECORDING_CHANNEL_NAME,
        PARAM_FAILED_RECORDING_EVENT_NAME,
        PARAM_FAILED_RECORDING_SCHED_RECORDING_TIME,
        PARAM_FAILED_RECORDING_REASON,*/
        PARAM_S_PDLD_i_ASSET_ID,
        PARAM_S_PDLD_i_ASSET_NAME,
        PARAM_U_PDLD_i_DOWNLOAD_TIME,
        PARAM_D_PDLD_i_DOWNLOAD_START_TIME,
        PARAM_U_PDLD_i_ASSET_SIZE,
        PARAM_S_PDLD_i_STATUS,
        PARAM_U_PDLD_i_EXPECTED_FILE_SIZE,
        PARAM_I_HDD_i_TEMPERATURE
        };

    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_OK;

    XDEBUG_EAPIENTER_0(0u,"XDIAG Get parameter list");

    if(XNULL!=num_of_items)
    {
        *num_of_items = XDIAG_MAX_READ_PARAMS;
    }
    else
    {
        return COREDIAG_API_STATUS_NOT_OK;
    }


    if(XNULL!=pparam_list) // Sufficient memory allocation for pparam_list done by corediag
    {
        for(count=0; count<XDIAG_MAX_READ_PARAMS; count++)
        {
            pparam_list[count] = param_array[count];
        }
    }
    else
    {
        return COREDIAG_API_STATUS_NOT_OK;
    }


    XDEBUG_APIEXIT_1(0u,"XDIAG_INTL_GetParameterList status: 0x%x", status);

    return status;
}

PRVFUNC COREDIAG_API_STATUS XDIAG_INTL_GetNumberofInstancesCB(COREDIAG_API_PARAM param, int32_t dimension, int32_t *numOfInst)
{
    XDEBUG_DEFINE_FUNC(XDIAG_INTL_GetNumberofInstancesCB)

    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;

    XDEBUG_EAPIENTER_0(0u,"XDIAG Get no. of instances");

    status = XCATALOG_GetNumItems(recCatHandle, &recEntries);
    XERR_OK_AB(status);

    status = XCATALOG_GetNumItems(pdlCatHandle, &pdlEntries);
    XERR_OK_AB(status);

    if(XNULL!=numOfInst)
    {
        switch(param)
        {
            case PARAM_U_HDD_i_AVAILABLE_USER_QUOTA:
            case PARAM_U_HDD_i_USER_QUOTA_SIZE:
            case PARAM_U_HDD_i_AVAILABLE_NETWORK_QUOTA:
            case PARAM_U_HDD_i_NETWORK_QUOTA_SIZE:
            case PARAM_U_HDD_i_AVAILABLE_DATA_PARTITION:
            case PARAM_U_HDD_i_DATA_PARTITION_SIZE:
            case PARAM_I_HDD_i_TEMPERATURE:
                *numOfInst = numOfDevices;          /* Currently number of disks is considered to be 1*/
                status = COREDIAG_API_STATUS_OK;
            break;

            case PARAM_U_PVR_SETTINGS_RECORD_SGT:
            case PARAM_U_PVR_SETTINGS_RECORD_EGT:
            case PARAM_S_PVR_SETTINGS_DISK_MANAGEMENT:
            case PARAM_U_PVR_NUM_USER_RECORDING:
            case PARAM_U_PDL_DOWNLOAD_NUMBER_OF_ENTRIES:
            case PARAM_U_RECORDED_EVENT_NUMBER_OF_ENTRIES:
            case PARAM_U_HARD_DISK_NUMBER_OF_ENTRIES:
            case PARAM_U_PVR_SETTINGS_RB_DEPTH:

                *numOfInst = XDIAG_SINGLE_INSTANCE;
                status = COREDIAG_API_STATUS_OK;
            break;

            case PARAM_D_RECORDED_i_ACTUAL_START_TIME:
            case PARAM_S_RECORDED_i_EVENT_NAME:
            case PARAM_S_RECORDED_i_CHANNEL_NAME:
            case PARAM_S_RECORDED_i_EVENT_TYPE:
            case PARAM_S_RECORDED_i_CHANNEL_NUMBER:
            case PARAM_U_RECORDED_i_FILE_SIZE:
            case PARAM_U_RECORDED_i_DURATION:
            case PARAM_D_RECORDED_i_SCHEDULED_START_TIME:
            case PARAM_S_RECORDED_i_QUOTA:
            case PARAM_S_RECORDED_i_REASON:

                *numOfInst = recEntries;
                status = COREDIAG_API_STATUS_OK;
            break;

            case PARAM_S_PDLD_i_ASSET_ID:
            case PARAM_S_PDLD_i_ASSET_NAME:
            case PARAM_U_PDLD_i_DOWNLOAD_TIME:
            case PARAM_D_PDLD_i_DOWNLOAD_START_TIME:
            case PARAM_U_PDLD_i_ASSET_SIZE:
            case PARAM_S_PDLD_i_STATUS:
            case PARAM_U_PDLD_i_EXPECTED_FILE_SIZE:

                *numOfInst = pdlEntries;
                status = COREDIAG_API_STATUS_OK;
            break;

            default:
                   XDEBUG_WARNING_0(0u,"Not a valid parameter");
                            status = COREDIAG_API_STATUS_NOT_OK;
            break;
        }

    }
    else
    {
            XDEBUG_WARNING_0(0u, "Memory not allocated for out param numOfInst");
            status  = COREDIAG_API_STATUS_NOT_OK;
    }

    XDEBUG_EXIT_POINT;
    XDEBUG_APIEXIT_1(0u,"XDIAG_INTL_GetNumberofInstancesCB status: 0x%x", status);

    return status;
}

/* Based on configuration ID retrieve pointer to 12 byte containing data related to confID */
uint8_t * XDIAG_INTL_Get_SMARTAttributesUsingConfId(uint8_t *conf_id, XUCHAR  *buf)
{
    XDEBUG_DEFINE_FUNC(XDIAG_INTL_Get_SMARTAttributesUsingConfId)

    int     i = 0;
    uint8_t *ret_val = XNULL;

    buf += 2;  /* Starts with Version.. 2 bytes. Skip it! */

    for (i=0; i < MAX_NUM_CONFIGURATION_ATTRIBUTES; i++)
    {

        if (*buf == *conf_id) {
            ret_val = (uint8_t *) buf;
            break;
        }
        else    {
            /* Skip current packet */
            buf +=SMART_CONFIGURATION_PKT_SIZE;
        }
    }

    return ret_val;
}



/* "Read" parameter API */
PRVFUNC COREDIAG_API_STATUS XDIAG_INTL_GetParameter(COREDIAG_API_REQ_H reqH,
                                                            COREDIAG_API_PARAM param,
                                                            const COREDIAG_PARAM_IVECTOR_t iVec,
                                                            COREDIAG_API_ABSTRACT_DATA_STORAGE *pValue)
{
    XDEBUG_DEFINE_FUNC(XDIAG_INTL_GetParameter)

    XDEL_MODE disk_mode = E_XDEL_MODE_LAST;
    XDIAG_Get_Param XDIAG_Get_Param_Array[XDIAG_PARAMS];
    XCHAR diskModeArr[DISK_MODES][DISK_MODE_SIZE] = {DISK_MODE_AUTO, DISK_MODE_WARNING, DISK_MODE_MANUAL};
    XDURATION Time = 0;
    XULONG instance = 0;
    XSTATUS status = X_ERROR;
    XUSHORT listIndex = 0;
    XUSHORT numberOfRecordedEvents = 0;
    XUCHAR buf[512] = {0};
    uint8_t TemperatureId = 0xC2;
    XULONG CurrentInternalTemperature = 0;
    uint8_t *pSmartConfigurationData = XNULL;

    XDEBUG_EAPIENTER_0(0u,"XDIAG_INTL_GetParameter");

    XDIAG_Get_Param_Array[0] = XDIAG_GetGuardTime;


    instance = iVec[0];


    if(instance == XDIAG_SINGLE_INSTANCE && XNULL!=pValue)
    {

        switch(param)
        {

        case PARAM_U_PVR_SETTINGS_RECORD_SGT:
        case PARAM_U_PVR_SETTINGS_RECORD_EGT:
        /*case PARAM_PVR_SETTINGS_RECORD_AUTO_SGT:
                case PARAM_PVR_SETTINGS_RECORD_AUTO_EGT:*/
                status = (*XDIAG_Get_Param_Array[0]) (param, pValue);
        break;

        case PARAM_S_PVR_SETTINGS_DISK_MANAGEMENT:
        status = XSETUP_GetDeletionMode(&disk_mode);
        if(status == X_OK)
        {
            strncpy(((char*)pValue->string), ((const char*)diskModeArr[disk_mode]),((strlen((const char*)(diskModeArr[disk_mode])))+1));
        }
        else
        {
            XDEBUG_LOW_REPORT_0(0u,"Error retrieving parameter");
        }
        break;

        case PARAM_U_PVR_SETTINGS_RB_DEPTH:
        status = XSETUP_GetReviewBufferDuration(&Time);
        if(status == X_OK)
        {
            pValue->uint32 = Time/XDIAG_NUM_OF_MILLISEC_IN_A_SEC; //RB Depth in seconds
        }
        else
        {
            XDEBUG_LOW_REPORT_0(0u,"Error retrieving parameter");
        }
        break;

        case PARAM_U_PVR_NUM_USER_RECORDING:
        status = XCATALOG_GetNumItems(recCatHandle, &recEntries);
        XERR_OK_AB(status);
        pValue->uint32 = recEntries;
        status = X_OK;
        break;

        case PARAM_U_PDL_DOWNLOAD_NUMBER_OF_ENTRIES:
        status = XCATALOG_GetNumItems(pdlCatHandle, &pdlEntries);
        XERR_OK_AB(status);
        pValue->uint32 = pdlEntries;
        status = X_OK;
        break;

        case PARAM_U_RECORDED_EVENT_NUMBER_OF_ENTRIES:
        status = XCATALOG_GetNumItems(recCatHandle, &recEntries);
        XERR_OK_AB(status);

        for(listIndex=0; listIndex<recEntries; listIndex++)
        {
            status = XCATALOG_GetItem(recCatHandle, &progHandle, listIndex);
            if((status == X_OK) && (EVENT_IsRecorded(recCatHandle, progHandle) == XTRUE))
            {
                numberOfRecordedEvents++;
            }
        }
        pValue->uint32 = numberOfRecordedEvents;
        status = X_OK;
        break;

        case PARAM_U_HARD_DISK_NUMBER_OF_ENTRIES:
        status = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL, devHandle, &numOfDevices);
        XERR_OK_AB(status);
        pValue->uint32 = numOfDevices;
        status = X_OK;
        break;

        case PARAM_I_HDD_i_TEMPERATURE:

        memset(buf, 0x00, 512);

        status = ATA_GetSMARTAttributes(buf);
        XDEBUG_LOW_REPORT_2(0u,"ATA_GetSMARTAttributes  returns status: 0x%x (%d)",status,status);

        if(status == X_OK)
        {
            pSmartConfigurationData = XDIAG_INTL_Get_SMARTAttributesUsingConfId(&TemperatureId, buf);
/*
            // Print data: Debugging purposes
            if(pSmartConfigurationData != NULL)
            {
                printf ("pSmartConfigurationData: 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x %x%x 0x%x 0x%x ",
                *pSmartConfigurationData, *(pSmartConfigurationData+1),*(pSmartConfigurationData+2),*(pSmartConfigurationData+3),*(pSmartConfigurationData+4),*(pSmartConfigurationData+5),*(pSmartConfigurationData+6),*(pSmartConfigurationData+7),*(pSmartConfigurationData+8),*(pSmartConfigurationData+9),*(pSmartConfigurationData+10),*(pSmartConfigurationData+11));
            }
*/
            if((pSmartConfigurationData != NULL) && (TemperatureId == *pSmartConfigurationData))
            {
                /*
                     HDD Temparature:
                            1.  1 byte: ID of the configuration: Example: 0xC2 as the HDD Temp
                            2.  2 byte: flags which tell offline or online
                            3.  1 byte: Normalized Temperature
                            4.  1 byte: Worst Temperature
                            5.  6 Byte: Raw Value: Example: 1 byte for 0xC2 as the current HDD temp  <== Current Internal Temperature
                            6.  1 byte: vendor define
                */
                CurrentInternalTemperature= *(pSmartConfigurationData+5);
            }

            XDEBUG_LOW_REPORT_4(0u,"SmartConfigurationData[5]:0x%x (%d) CurrentInternalTemperature: 0x%x (%d)",*(pSmartConfigurationData+5),*(pSmartConfigurationData+5),  CurrentInternalTemperature,CurrentInternalTemperature);
        }

        pValue->uint32 = CurrentInternalTemperature;  /* in degree celcius */

        status = X_OK;
        XDEBUG_APIEXIT_1(0u,"XDIAG_INTL_GetItemInList status: 0x%x", status);
            return status;
        break;

        default:
            status = X_ERROR;
            XDEBUG_WARNING_0(0u,"Not a valid parameter");
        break;

        }

        }

    else if(instance>XDIAG_SINGLE_INSTANCE && XNULL!=pValue)
    {
        status = XDIAG_INTL_GetItemInList(param, instance, pValue);
    }

    else
    {
        XDEBUG_WARNING_0(0u,"Invalid arguments");
    }

    //Notify every change in param value to Corediag

    COREDIAG_API_PARAM_Changed(param, iVec, pValue);

    XDEBUG_EXIT_POINT;

    XDEBUG_APIEXIT_1(0u,"XDIAG_INTL_GetParameter status: 0x%x", status);

    if(status == X_OK)
    {
        status = COREDIAG_API_STATUS_OK;
    }
    else
    {
        status = COREDIAG_API_STATUS_NOT_OK;
    }

    return status;

}


/* Prepare for List access. This API is called only once by corediag. */
PRVFUNC COREDIAG_API_STATUS XDIAG_INTL_CreateList(COREDIAG_API_REQ_H reqH, const COREDIAG_API_PARAM *params, uint32_t numParams)
{
    XDEBUG_DEFINE_FUNC(XDIAG_INTL_CreateList)

    XUSHORT   listIndex;
    XSTATUS   status = X_ERROR;
    XULONG totalEntries = 0;
    XBOOL isListCreated = XFALSE;

    XDEBUG_EAPIENTER_0(0u,"XDIAG Create List");

    status = XCATALOG_GetNumItems(recCatHandle, &recEntries);
    XERR_OK_AB(status);

    status = XCATALOG_GetNumItems(pdlCatHandle, &pdlEntries);
    XERR_OK_AB(status);

    totalEntries = recEntries+pdlEntries;

    if(totalEntries!= 0)
    {
        recordedItems = (XUSHORT*) XDIAG_Malloc(totalEntries*sizeof(XUSHORT));
        numParams = totalEntries;
    }
    if(recordedItems != XNULL)
    {

        for(listIndex=0; listIndex<recEntries; listIndex++)
        {
            status = XCATALOG_GetItem(recCatHandle, &progHandle, listIndex);
            if(status == X_OK)
            {
                recordedItems[listIndex] = progHandle;
                isListCreated = XTRUE;
            }
            else
            {
                XDEBUG_LOW_REPORT_0(0u,"Error retrieving prog handles for recordings");
            }
        }

        for(listIndex=0; listIndex<pdlEntries; listIndex++)
        {
            status = XCATALOG_GetItem(pdlCatHandle, &progHandle, listIndex);
            if(status == X_OK)
            {
                recordedItems[recEntries] = progHandle;
                recEntries+=1;
                isListCreated = XTRUE;
            }
            else
            {
                XDEBUG_LOW_REPORT_0(0u,"Error retrieving prog handles for downloads");
            }
        }


        //Notify list created

        if(isListCreated == XTRUE)
        {
            listID = reqH;
            COREDIAG_API_LIST_Created_Response(listID, COREDIAG_API_STATUS_OK, numParams);
            status = X_OK;
        }
        else
        {
            XDEBUG_LOW_REPORT_0(0u,"List not created");
            status = X_ERROR;
        }

    }

    XDEBUG_EXIT_POINT;
    XDEBUG_APIEXIT_1(0u,"XDIAG_INTL_CreateList status: 0x%x", status);

    if(status == X_OK)
    {
        status = COREDIAG_API_STATUS_OK;
    }
    else
    {
        status = COREDIAG_API_STATUS_NOT_OK;
    }

    return status;
}

PRVFUNC COREDIAG_API_STATUS  XDIAG_INTL_GetInstanceRangeCB(COREDIAG_API_PARAM param, int32_t dimension, uint32_t *pFirstIndex, uint32_t *pNumInstances)
{
    XDEBUG_DEFINE_FUNC(XDIAG_INTL_GetInstanceRangeCB)

    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;

    XDEBUG_EAPIENTER_0(0u,"XDIAG Get no. of instances");

    if(XNULL!=pNumInstances && XNULL!=pFirstIndex)
    {
        switch(param)
        {
            case PARAM_D_RECORDED_i_ACTUAL_START_TIME:
            case PARAM_S_RECORDED_i_EVENT_NAME:
            case PARAM_S_RECORDED_i_CHANNEL_NAME:
            case PARAM_S_RECORDED_i_EVENT_TYPE:
            case PARAM_S_RECORDED_i_CHANNEL_NUMBER:
            case PARAM_U_RECORDED_i_FILE_SIZE:
            case PARAM_U_RECORDED_i_DURATION:
            case PARAM_D_RECORDED_i_SCHEDULED_START_TIME:
            case PARAM_S_RECORDED_i_QUOTA:
            case PARAM_S_RECORDED_i_REASON:
                status = XCATALOG_GetNumItems(recCatHandle, &recEntries);
                XERR_OK_AB(status);
                *pFirstIndex = XDIAG_FIRST_INDEX_VALUE;
                *pNumInstances = recEntries;
                dimension = XDIAG_ZERO_DIMENSION;
                status = COREDIAG_API_STATUS_OK;
            break;

            case PARAM_S_PDLD_i_ASSET_ID:
            case PARAM_S_PDLD_i_ASSET_NAME:
            case PARAM_U_PDLD_i_DOWNLOAD_TIME:
            case PARAM_D_PDLD_i_DOWNLOAD_START_TIME:
            case PARAM_U_PDLD_i_ASSET_SIZE:
            case PARAM_S_PDLD_i_STATUS:
            case PARAM_U_PDLD_i_EXPECTED_FILE_SIZE:
                status = XCATALOG_GetNumItems(recCatHandle, &recEntries);
                XERR_OK_AB(status);
                status = XCATALOG_GetNumItems(pdlCatHandle, &pdlEntries);
                XERR_OK_AB(status);
                *pFirstIndex = recEntries+1;
                *pNumInstances = pdlEntries;
                dimension = XDIAG_ZERO_DIMENSION;
                status = COREDIAG_API_STATUS_OK;
            break;

            case PARAM_U_HDD_i_AVAILABLE_USER_QUOTA:
            case PARAM_U_HDD_i_USER_QUOTA_SIZE:
            case PARAM_U_HDD_i_AVAILABLE_NETWORK_QUOTA:
            case PARAM_U_HDD_i_NETWORK_QUOTA_SIZE:
            case PARAM_U_HDD_i_AVAILABLE_DATA_PARTITION:
            case PARAM_U_HDD_i_DATA_PARTITION_SIZE:

                *pFirstIndex = XDIAG_FIRST_INDEX_VALUE;
                *pNumInstances = numOfDevices;
                dimension = XDIAG_ZERO_DIMENSION;
                status = COREDIAG_API_STATUS_OK;
            break;

            default:
                XDEBUG_WARNING_0(0u,"Not a valid parameter");
                     break;

        }
    }

    XDEBUG_EXIT_POINT;
    XDEBUG_APIEXIT_1(0u,"XDIAG_INTL_GetInstanceRangeCB status: 0x%x", status);

    return status;
}


PRVFUNC COREDIAG_API_STATUS XDIAG_INTL_DestroyList(COREDIAG_API_REQ_H reqH)
{
    XDEBUG_DEFINE_FUNC(XDIAG_INTL_DestroyList)

    COREDIAG_API_STATUS   status = COREDIAG_API_STATUS_NOT_OK;

    XDEBUG_EAPIENTER_0(0u,"XDIAG Destroy List");

    if(reqH!= XDIAG_ILLEGAL_LISTID && reqH == listID)
    {
        if(recordedItems != XNULL)
        {
            XDIAG_Free(recordedItems);
            recordedItems = XNULL;
        }

        status = COREDIAG_API_STATUS_OK;
    }

    XDEBUG_APIEXIT_1(0u,"XDIAG_INTL_DestroyList status: 0x%x", status);

    return status;
}

PRVFUNC XSTATUS XDIAG_INTL_GetItemInList(COREDIAG_API_PARAM param, XUSHORT listIndex, COREDIAG_API_ABSTRACT_DATA_STORAGE* pValue)
{
    XDEBUG_DEFINE_FUNC(XDIAG_INTL_GetItemInList)

    XBOOL isIpvod;
    XSTATUS status = X_ERROR;
    XDIAG_Get_Item XDIAG_Get_Item_Array[XDIAG_ITEMS];
    XSHORT ItemArrIndex = -1;
    XUCHAR buf[512]={0};
    uint8_t TemperatureId = 0xC2;
    XULONG CurrentInternalTemperature=0;
    uint8_t *pSmartConfigurationData = XNULL;

    XDEBUG_EAPIENTER_0(0u,"XDIAG Get Item in List");

    XDIAG_Get_Item_Array[0] = XDIAG_GetEventName;
    XDIAG_Get_Item_Array[1] = XDIAG_GetChannelName;
    XDIAG_Get_Item_Array[2] = XDIAG_GetEventType;
    XDIAG_Get_Item_Array[3] = XDIAG_GetChannelNumber;
    XDIAG_Get_Item_Array[4] = XDIAG_GetFileSize;
    XDIAG_Get_Item_Array[5] = XDIAG_GetDuration;
    XDIAG_Get_Item_Array[6] = XDIAG_GetStartTime;
    XDIAG_Get_Item_Array[7] = XDIAG_GetReason;
    XDIAG_Get_Item_Array[8] = XDIAG_GetQuota;

    switch(param)
    {
        case PARAM_U_HDD_i_AVAILABLE_USER_QUOTA:
        case PARAM_U_HDD_i_USER_QUOTA_SIZE:
        case PARAM_U_HDD_i_AVAILABLE_NETWORK_QUOTA:
        case PARAM_U_HDD_i_NETWORK_QUOTA_SIZE:
            status = XDIAG_GetQuotaSize(param, listIndex, pValue);
            XDEBUG_APIEXIT_1(0u,"XDIAG_INTL_GetItemInList status: 0x%x", status);
            return status;
        break;

        case PARAM_U_HDD_i_AVAILABLE_DATA_PARTITION:
        case PARAM_U_HDD_i_DATA_PARTITION_SIZE:
            status = XDIAG_GetPartitionSize(param, listIndex, pValue);
            XDEBUG_APIEXIT_1(0u,"XDIAG_INTL_GetItemInList status: 0x%x", status);
            return status;
        break;

        case PARAM_I_HDD_i_TEMPERATURE:

        memset(buf, 0x00, 512);

        status = ATA_GetSMARTAttributes(buf);
        XDEBUG_LOW_REPORT_2(0u,"ATA_GetSMARTAttributes  returns status: 0x%x (%d)",status,status);

        if(status == X_OK)
        {
            pSmartConfigurationData = XDIAG_INTL_Get_SMARTAttributesUsingConfId(&TemperatureId, buf);

/*
            // Print data: Debugging purposes
            if(pSmartConfigurationData != NULL)
            {
                printf ("pSmartConfigurationData: 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x %x%x 0x%x 0x%x ",
                *pSmartConfigurationData, *(pSmartConfigurationData+1),*(pSmartConfigurationData+2),*(pSmartConfigurationData+3),*(pSmartConfigurationData+4),*(pSmartConfigurationData+5),*(pSmartConfigurationData+6),*(pSmartConfigurationData+7),*(pSmartConfigurationData+8),*(pSmartConfigurationData+9),*(pSmartConfigurationData+10),*(pSmartConfigurationData+11));
            }
*/
            if((pSmartConfigurationData != NULL) && (TemperatureId == *pSmartConfigurationData))
            {
                /*
                     HDD Temparature:
                            1.  1 byte: ID of the configuration: Example: 0xC2 as the HDD Temp
                            2.  2 byte: flags which tell offline or online
                            3.  1 byte: Normalized Temperature
                            4.  1 byte: Worst Temperature
                            5.  6 Byte: Raw Value: Example: 1 byte for 0xC2 as the current HDD temp  <== Current Internal Temperature
                            6.  1 byte: vendor define
                */
                CurrentInternalTemperature= *(pSmartConfigurationData+5);
            }

            XDEBUG_LOW_REPORT_4(0u,"SmartConfigurationData[5]:0x%x (%d) CurrentInternalTemperature: 0x%x (%d)",*(pSmartConfigurationData+5),*(pSmartConfigurationData+5),  CurrentInternalTemperature,CurrentInternalTemperature);
        }

        pValue->uint32 = CurrentInternalTemperature;  /* in degree celcius */

        status = X_OK;
        XDEBUG_APIEXIT_1(0u,"XDIAG_INTL_GetItemInList status: 0x%x", status);
            return status;
        break;


    }


    switch(param)
    {

        case PARAM_D_RECORDED_i_ACTUAL_START_TIME:
        case PARAM_S_RECORDED_i_EVENT_NAME:
        case PARAM_S_RECORDED_i_CHANNEL_NAME:
        case PARAM_S_RECORDED_i_EVENT_TYPE:
        case PARAM_S_RECORDED_i_CHANNEL_NUMBER:
        case PARAM_U_RECORDED_i_FILE_SIZE:
        case PARAM_U_RECORDED_i_DURATION:
        case PARAM_D_RECORDED_i_SCHEDULED_START_TIME:
        case PARAM_S_RECORDED_i_QUOTA:
        case PARAM_S_RECORDED_i_REASON:

        status = XCATALOG_GetNumItems(recCatHandle, &recEntries);
        XERR_OK_AB(status);

        if(listIndex<=recEntries)
        {
            if(XNULL!=recordedItems)
            {
                progHandle = recordedItems[listIndex-1];
            }
            else
            {
                status = XCATALOG_GetItem(recCatHandle, &progHandle, listIndex-1);
                XERR_OK_AB(status);
            }
            status = XCATALOG_GetPropBool(recCatHandle, progHandle, E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET, &isIpvod);
            XERR_OK_AB(status);
        }

        else
        {
            status = X_ERROR;
            XDEBUG_LOW_REPORT_0(0u, "Incorrect instance value");
        }

        break;

        case PARAM_S_PDLD_i_ASSET_ID:
        case PARAM_S_PDLD_i_ASSET_NAME:
        case PARAM_U_PDLD_i_DOWNLOAD_TIME:
        case PARAM_D_PDLD_i_DOWNLOAD_START_TIME:
        case PARAM_U_PDLD_i_ASSET_SIZE:
        case PARAM_S_PDLD_i_STATUS:
        case PARAM_U_PDLD_i_EXPECTED_FILE_SIZE:

        status = XCATALOG_GetNumItems(pdlCatHandle, &pdlEntries);
        XERR_OK_AB(status);

        if(XNULL!=recordedItems && listIndex>recEntries && listIndex<=(recEntries+pdlEntries))
        {
            progHandle = recordedItems[listIndex-1];
        }
        else if(listIndex<=pdlEntries)
        {
            status = XCATALOG_GetItem(pdlCatHandle, &progHandle, listIndex-1);
            XERR_OK_AB(status);
        }
        else
        {
            status = X_ERROR;
            XDEBUG_LOW_REPORT_0(0u, "Incorrect instance value");
            XERR_OK_GO(status);
        }
        status = XCATALOG_GetPropBool(pdlCatHandle, progHandle, E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET, &isIpvod);
        XERR_OK_AB(status);

        break;


    }
        if(status == X_OK)
        {

            switch(param)
            {
                case PARAM_S_RECORDED_i_EVENT_NAME:
            /*case PARAM_FAILED_RECORDING_EVENT_NAME:*/
                case PARAM_S_PDLD_i_ASSET_NAME:
                ItemArrIndex = 0;
                break;

                case PARAM_S_RECORDED_i_CHANNEL_NAME:
            /*case PARAM_FAILED_RECORDING_CHANNEL_NAME:*/
                ItemArrIndex = 1;
                break;

                case PARAM_S_RECORDED_i_EVENT_TYPE:
                case PARAM_S_PDLD_i_STATUS:
                ItemArrIndex = 2;
                break;

                case PARAM_S_RECORDED_i_CHANNEL_NUMBER:
                case PARAM_S_PDLD_i_ASSET_ID:
                ItemArrIndex = 3;
                break;

                case PARAM_U_RECORDED_i_FILE_SIZE:
                case PARAM_U_PDLD_i_ASSET_SIZE:
                case PARAM_U_PDLD_i_EXPECTED_FILE_SIZE:
                ItemArrIndex = 4;
                break;

                case PARAM_U_RECORDED_i_DURATION:
                case PARAM_U_PDLD_i_DOWNLOAD_TIME:
                ItemArrIndex = 5;
                break;

                   case PARAM_D_RECORDED_i_SCHEDULED_START_TIME:
                case PARAM_D_RECORDED_i_ACTUAL_START_TIME:
        /*case PARAM_FAILED_RECORDING_SCHED_RECORDING_TIME:*/
                case PARAM_D_PDLD_i_DOWNLOAD_START_TIME:
                ItemArrIndex = 6;
                break;

                case PARAM_S_RECORDED_i_REASON:
            /*case PARAM_FAILED_RECORDING_REASON:*/
                ItemArrIndex = 7;
                break;

                case PARAM_S_RECORDED_i_QUOTA:
                ItemArrIndex = 8;
                break;

                default:
                ItemArrIndex = -1;
                status = X_ERROR;
                XDEBUG_WARNING_0(0u,"Not a valid parameter");

            }

            if(ItemArrIndex >= 0 && ItemArrIndex < XDIAG_ITEMS)
            {
                status = (*XDIAG_Get_Item_Array[ItemArrIndex]) (param, progHandle, listIndex, isIpvod, pValue);
            }

        }

    XDEBUG_EXIT_POINT;
    XDEBUG_APIEXIT_1(0u,"XDIAG_INTL_GetItemInList status: 0x%x", status);

    return status;

}



/*PRVFUNC void XDIAG_CbkIntlNotify ( XDEVMAN_LOGICAL_DEVICE_HANDLE deviceHandle,
                                    XDEVMAN_STATE_TYPE stateType,
                                    XUSHORT oldState,
                                    XUSHORT newState,
                                    XULONG nData)
{

    XDEBUG_DEFINE_FUNC(XDIAG_CbkIntlNotify)

    XDEBUG_LOW_REPORT_4(0u, "DeviceManCallback - DevHandle: %x, stateType: %d state: %d was %d", deviceHandle, stateType, newState, oldState);

    switch(stateType)
    {
        case XDEVMAN_STATE_TYPE_ACTIVATION:
        XJMP_GO( oldState != newState);
        switch(newState)
        {
            case XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE:
            devHandle = deviceHandle;
            break;

            case XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED:
            break;

            default:
            break;
        }
        break;

        default:
        break;
    }

    XDEBUG_EXIT_POINT;
    return ;
}*/

PRVFUNC XSTATUS XDIAG_GetEventName(COREDIAG_API_PARAM param, XPROGHANDLE pProgHandle, XUSHORT listIndex, XBOOL isIPAsset, COREDIAG_API_ABSTRACT_DATA_STORAGE* pValue)
{
    XDEBUG_DEFINE_FUNC(XDIAG_GetEventName)

    XUCHAR eventName[MAX_EVENT_NAME_LENGTH];
    XUSHORT bufferLength;
    XSTATUS status = X_ERROR;
    XULONG  lang_code = 0;
    XULONG  lang_code_len = 0;
    static XUCHAR  temp_str[MAX_EVENT_NAME_LENGTH];
    XUCHAR*  stringPtr = temp_str;
    XULONG  ret_length = 0;

    memset(eventName, '\0', MAX_EVENT_NAME_LENGTH);

    if(XNULL!=pValue)
    {
        switch(param)
        {
            case PARAM_S_RECORDED_i_EVENT_NAME:
            if(isIPAsset == XFALSE)
            {
                status = XCATALOG_GetPropString (recCatHandle, pProgHandle, E_XCATALOG_PROP_EVENT_NAME, (XUCHAR*) stringPtr);
            }
            else
            {
                XDEBUG_LOW_REPORT_0(0u,"Incorrect program handle");
                status = X_ERROR;
            }
            break;

            case PARAM_S_PDLD_i_ASSET_NAME:
            if(isIPAsset == XTRUE)
            {
                status = XCATALOG_GetPropString (pdlCatHandle, pProgHandle, E_XCATALOG_PROP_EVENT_NAME, (XUCHAR*) stringPtr);
            }
            else
            {
                XDEBUG_LOW_REPORT_0(0u,"Incorrect program handle");
                status = X_ERROR;
            }
            break;

            default:
            break;

        }
    }

    if(status == X_OK)
    {
        /* Convert to UTF8 */
        if((0x01 <= *stringPtr) && (0x1F >= *stringPtr))
        {
                /*See if it is a language code, cut and save it sm where*/
                if(0x10 == *stringPtr)  {
                    lang_code |= *stringPtr;
                    lang_code <<= 8;
                    stringPtr++;
                    lang_code |= *stringPtr;
                    lang_code <<= 8;
                    stringPtr++;
                    lang_code_len+= 2;
                }
                lang_code |= *stringPtr;
                stringPtr++;
                lang_code_len++;
            }
           strcpy(eventName, stringPtr);

        if(pValue->string != NULL)
        {
            XDIAG_ConvertStringEncoding(eventName,lang_code, SYSTEMSTRING_ENCODING_UTF8, MW_MAX_EVENT_NAME ,&ret_length,&(pValue->string));
        }

            stringPtr = temp_str;
            lang_code_len = 0;
            lang_code = 0;

            memset(stringPtr, '\0', MAX_EVENT_NAME_LENGTH);

    }
    else
    {
        XDEBUG_LOW_REPORT_0(0u,"Error retrieving parameter");
    }

    return status;


}


PRVFUNC XSTATUS XDIAG_GetChannelName(COREDIAG_API_PARAM param, XPROGHANDLE pProgHandle, XUSHORT listIndex, XBOOL isIPAsset, COREDIAG_API_ABSTRACT_DATA_STORAGE* pValue)
{
    XDEBUG_DEFINE_FUNC(XDIAG_GetChannelName)

    XUCHAR channelName[MAX_CHANNEL_NAME_LENGTH];
    XUSHORT bufferLength;
    XSTATUS status = X_ERROR;
    XULONG lang_code = 0;
    XULONG lang_code_len = 0;
    static XUCHAR temp_str[MAX_CHANNEL_NAME_LENGTH];
    XUCHAR* stringPtr = temp_str;
    XULONG ret_length = 0;

    memset(channelName, '\0', MAX_EVENT_NAME_LENGTH);

    if(XNULL!=pValue)
    {
        if(isIPAsset == XFALSE)
        {
            status = XCATALOG_GetPropString (recCatHandle, pProgHandle, E_XCATALOG_PROP_CHANNEL_NAME, (XUCHAR*) stringPtr);
        }
        else
        {
            XDEBUG_LOW_REPORT_0(0u,"Incorrect program handle");
            status = X_ERROR;
        }
        if(status == X_OK)
        {
                /* Convert to UTF8 */
                if((0x01 <= *stringPtr) && (0x1F >= *stringPtr))
                {
                    /*See if it is a language code, cut and save it sm where*/
                    if(0x10 == *stringPtr)  {
                        lang_code |= *stringPtr;
                        lang_code <<= 8;
                        stringPtr++;
                        lang_code |= *stringPtr;
                        lang_code <<= 8;
                        stringPtr++;
                        lang_code_len+= 2;
                    }
                    lang_code |= *stringPtr;
                    stringPtr++;
                    lang_code_len++;
                }
            strcpy(channelName, stringPtr);

        if(pValue->string != NULL)
        {
                    XDIAG_ConvertStringEncoding(channelName,lang_code, SYSTEMSTRING_ENCODING_UTF8, MW_MAX_EVENT_NAME ,&ret_length,&(pValue->string));
        }
                stringPtr = temp_str;
                lang_code_len = 0;
                lang_code = 0;

                memset(stringPtr, '\0', MAX_CHANNEL_NAME_LENGTH);
        }
        else
        {
            XDEBUG_LOW_REPORT_0(0u,"Error retrieving parameter");
        }
    }

    return status;

}


PRVFUNC XSTATUS XDIAG_GetEventType(COREDIAG_API_PARAM param, XPROGHANDLE pProgHandle, XUSHORT listIndex, XBOOL isIPAsset, COREDIAG_API_ABSTRACT_DATA_STORAGE* pValue)
{
    XDEBUG_DEFINE_FUNC(XDIAG_GetEventType)

    XULONG eventType = F_XBOOKING_TYPE_UNDEF;
    char str[MW_MAX_EVENT_NAME];
    XUSHORT bufferLength = 0;
    XSTATUS status = X_ERROR;
    XBOOL isFailed = XFALSE;

    if(XNULL!=pValue)
    {
        switch(param)
        {
            case PARAM_S_RECORDED_i_EVENT_TYPE:
            if(isIPAsset == XFALSE)
            {
                status = XCATALOG_GetPropNumber (recCatHandle, pProgHandle, E_XCATALOG_PROP_BOOKING_TYPE, &eventType);
            }
            else
            {
                XDEBUG_LOW_REPORT_0(0u,"Incorrect program handle");
                status = X_ERROR;
            }
            if(status == X_OK)
            {
                status = XDIAG_GetEventTypeString(eventType, str);
                bufferLength = XSTRING_strlen((const XUCHAR*)str) + 1;
                XSTRING_strncpy((XUCHAR*)pValue->string, (const XUCHAR*)str, bufferLength);
            }
            else
            {
                XDEBUG_LOW_REPORT_0(0u,"Error retrieving parameter");
            }
            break;

            case PARAM_S_PDLD_i_STATUS:
            if(isIPAsset == XTRUE)
            {
                status = XCATALOG_GetPropNumber (pdlCatHandle, pProgHandle, E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, &eventType);
                status = XCATALOG_GetPropBool(pdlCatHandle, pProgHandle, E_XCATALOG_PROP_IS_FAILED, &isFailed);

              /* find out whether asset is downloaded or failed PDL */
               if (isFailed == XTRUE)
               {
                    eventType = E_XDOWNLOAD_BOOKING_STATUS_LAST;    /* We do not have an enum for failed.. Map last to handle it as failed in XDIAG_GetDownloadStatus() */  
               }
            }
            else
            {
                XDEBUG_LOW_REPORT_0(0u,"Incorrect program handle");
                status = X_ERROR;
            }
            if(status == X_OK)
            {
                status = XDIAG_GetDownloadStatus(eventType, str);
                bufferLength = XSTRING_strlen((const XUCHAR*)str) + 1;
                XSTRING_strncpy((XUCHAR*)pValue->string, (const XUCHAR*)str, bufferLength);
            }
            else
            {
                XDEBUG_LOW_REPORT_0(0u,"Error retrieving parameter");
            }
            break;

        }
    }

    return status;

}

PRVFUNC XSTATUS XDIAG_GetChannelNumber(COREDIAG_API_PARAM param, XPROGHANDLE pProgHandle, XUSHORT listIndex, XBOOL isIPAsset, COREDIAG_API_ABSTRACT_DATA_STORAGE* pValue)
{
    XDEBUG_DEFINE_FUNC(XDIAG_GetChannelNumber)

    XULONG channelNumber = 0;
    XDATA assetID;
    char  str[MW_MAX_EVENT_NAME];
    XUSHORT bufferLength = 0;
    XSTATUS status = X_ERROR;

    if(XNULL!=pValue)
    {
        switch(param)
        {
            case PARAM_S_RECORDED_i_CHANNEL_NUMBER:
            if(isIPAsset == XFALSE)
            {
                status = XCATALOG_GetPropNumber (recCatHandle, pProgHandle, E_XCATALOG_PROP_LOGICAL_CHANNEL, &channelNumber);
            }
            else
            {
                XDEBUG_LOW_REPORT_0(0u,"Incorrect program handle");
                status = X_ERROR;
            }

            if(status == X_OK)
            {
                XDIAG_ConvertInttoString((XULONG)channelNumber, str);
                bufferLength = XSTRING_strlen((const XUCHAR*)str) + 1;
                XSTRING_strncpy((XUCHAR*)pValue->string, (const XUCHAR*)str, bufferLength);
            }
            else
            {
                XDEBUG_LOW_REPORT_0(0u,"Error retrieving parameter");
            }
            break;

            case PARAM_S_PDLD_i_ASSET_ID:
            assetID.data = (XUCHAR*) XDIAG_Malloc(XDIAG_MAX_ASSET_ID_LENGTH*sizeof(XUCHAR));
            assetID.length = XDIAG_MAX_ASSET_ID_LENGTH;
            if(isIPAsset == XTRUE)
            {
                status = XCATALOG_GetPropData (pdlCatHandle, pProgHandle, E_XCATALOG_PROP_XTV_S_ASSET_ID, &assetID);
            }
            else
            {
                XDEBUG_LOW_REPORT_0(0u,"Incorrect program handle");
                status = X_ERROR;
            }

            if(status == X_OK)
            {
                bufferLength = assetID.length;
                   XSTRING_strncpy((XUCHAR*)pValue->string, (const XUCHAR*)assetID.data, bufferLength);
                   XDIAG_Free(assetID.data);

            }
            else
            {
                XDEBUG_LOW_REPORT_0(0u,"Error retrieving parameter");
            }
            break;


        }
    }

    return status;

}

PRVFUNC XSTATUS XDIAG_GetFileSize(COREDIAG_API_PARAM param, XPROGHANDLE pProgHandle, XUSHORT listIndex, XBOOL isIPAsset, COREDIAG_API_ABSTRACT_DATA_STORAGE* pValue)
{
    XDEBUG_DEFINE_FUNC(XDIAG_GetFileSize)

    XULONG fileSize= 0;
    XI64 pdlFSize;
    XLONG dummy;
    XSTATUS status = X_ERROR;


    if(XNULL!=pValue)
    {
        switch(param)
        {
            case PARAM_U_RECORDED_i_FILE_SIZE:
            if(isIPAsset == XFALSE)
            {
                status = XCATALOG_GetPropNumber (recCatHandle, pProgHandle, E_XCATALOG_PROP_PROGRAM_SIZE_KB, &fileSize);
            }
            else
            {
                XDEBUG_LOW_REPORT_0(0u,"Incorrect program handle");
                status = X_ERROR;
            }
            break;

            case PARAM_U_PDLD_i_ASSET_SIZE:
            if(isIPAsset == XTRUE)
            {
                status = XCATALOG_GetPropXI64(pdlCatHandle, pProgHandle, E_XCATALOG_PROP_PROGRAM_FINAL_DOWNLOAD_SIZE_BYTES, &pdlFSize);
                if(status==X_OK)
                {
                    XI64GetLong(&pdlFSize, &dummy, &fileSize);
                    fileSize /= XDIAG_NUM_OF_BYTES_IN_A_KB;     /*fileSize in KB*/
                }
            }
            else
            {
                XDEBUG_LOW_REPORT_0(0u,"Incorrect program handle");
                status = X_ERROR;
            }
            break;

            case PARAM_U_PDLD_i_EXPECTED_FILE_SIZE:
            if(isIPAsset == XTRUE)
            {
                status = XCATALOG_GetPropNumber(pdlCatHandle, pProgHandle, E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB, &fileSize);
            }
            else
            {
                XDEBUG_LOW_REPORT_0(0u,"Incorrect program handle");
                status = X_ERROR;
            }
            break;

            default:
            break;

        }
    }

    if(status == X_OK)
    {
        pValue->uint32 = fileSize/XDIAG_NUM_OF_BYTES_IN_A_KB;   /*fileSize in MB*/
    }
    else
    {
        XDEBUG_LOW_REPORT_0(0u,"Error retrieving parameter");
    }

    return status;

}

PRVFUNC XSTATUS XDIAG_GetDuration(COREDIAG_API_PARAM param, XPROGHANDLE pProgHandle, XUSHORT listIndex, XBOOL isIPAsset, COREDIAG_API_ABSTRACT_DATA_STORAGE* pValue)
{
    XDEBUG_DEFINE_FUNC(XDIAG_GetDuration)

    XULONG duration = 0;
    XULONG pdlDwnldTime = 0;
    XSTATUS status = X_ERROR;

    if(XNULL!=pValue)
    {
        switch(param)
        {
            case PARAM_U_RECORDED_i_DURATION:
            if(isIPAsset == XFALSE)
            {
                status = XCATALOG_GetPropNumber (recCatHandle, pProgHandle, E_XCATALOG_PROP_DURATION_REAL, &duration);
                if(status == X_OK)
                {
                    pValue->uint32 = duration/XDIAG_NUM_OF_MILLISEC_IN_A_SEC;       /*Duration is seconds*/
                }
                else
                {
                    XDEBUG_LOW_REPORT_0(0u,"Error retrieving parameter");
                }

            }
            else
            {
                XDEBUG_LOW_REPORT_0(0u,"Incorrect program handle");
                status = X_ERROR;
            }
            break;

            case PARAM_U_PDLD_i_DOWNLOAD_TIME:
            if(isIPAsset == XTRUE)
            {
                status = XCATALOG_GetPropNumber(pdlCatHandle, pProgHandle, E_XCATALOG_PROP_CIMP_DURATION, &pdlDwnldTime);
                if(status == X_OK)
                {
                    pValue->uint32 = pdlDwnldTime/XDIAG_NUM_OF_MILLISEC_IN_A_MIN;           /*PDL Dwnld duration in minutes*/
                }
                else
                {
                    XDEBUG_LOW_REPORT_0(0u,"Error retrieving parameter");
                }
            }
            else
            {
                XDEBUG_LOW_REPORT_0(0u,"Incorrect program handle");
                status = X_ERROR;
            }
            break;

            default:
            break;

        }
    }

    return status;

}

PRVFUNC XSTATUS XDIAG_GetStartTime(COREDIAG_API_PARAM param, XPROGHANDLE pProgHandle, XUSHORT listIndex, XBOOL isIPAsset, COREDIAG_API_ABSTRACT_DATA_STORAGE* pValue)
{
    XDEBUG_DEFINE_FUNC(XDIAG_GetStartTime)

    XULONG startTime = 0;
    XSTATUS status = X_ERROR;


    if(XNULL!=pValue)
    {
            if(isIPAsset == XFALSE && param == PARAM_D_RECORDED_i_SCHEDULED_START_TIME)
        {
            status = XCATALOG_GetPropNumber (recCatHandle, pProgHandle, E_XCATALOG_PROP_START_TIME, &startTime);
        }
            else if(isIPAsset == XFALSE && param == PARAM_D_RECORDED_i_ACTUAL_START_TIME)
        {
            status = XCATALOG_GetPropNumber (recCatHandle, pProgHandle, E_XCATALOG_PROP_RECORD_TIME, &startTime);
        }
        else if(isIPAsset == XTRUE && param == PARAM_D_PDLD_i_DOWNLOAD_START_TIME)
        {
            status = XCATALOG_GetPropNumber (pdlCatHandle, pProgHandle, E_XCATALOG_PROP_START_TIME, &startTime);
        }
        else
        {
            XDEBUG_LOW_REPORT_0(0u,"Incorrect program handle");
            status = X_ERROR;
        }

        if(status == X_OK)
        {
            pValue->uint32 = startTime; /*Time in UTC*/
        }
        else
        {
            XDEBUG_LOW_REPORT_0(0u,"Error retrieving parameter");
        }
    }

    return status;

}

PRVFUNC XSTATUS XDIAG_GetReason(COREDIAG_API_PARAM param, XPROGHANDLE pProgHandle, XUSHORT listIndex, XBOOL isIPAsset, COREDIAG_API_ABSTRACT_DATA_STORAGE* pValue)
{
    XDEBUG_DEFINE_FUNC(XDIAG_GetReason)

    XULONG reason = E_XREC_ERR_LAST;
    char str[MW_MAX_EVENT_NAME];
    XUSHORT bufferLength = 0;
    XSTATUS status = X_ERROR;

    if(XNULL!=pValue)
    {
        if(isIPAsset == XFALSE)
        {
            status = XCATALOG_GetPropNumber (recCatHandle, pProgHandle, E_XCATALOG_PROP_RECORD_REASON, &reason);
        }
        else
        {
            XDEBUG_LOW_REPORT_0(0u,"Incorrect program handle");
            status = X_ERROR;
        }
        if(status == X_OK)
        {
            status = XDIAG_GetReasonString(reason, str);
            bufferLength = XSTRING_strlen((const XUCHAR*)str) + 1;
            XSTRING_strncpy((XUCHAR*)pValue->string, (const XUCHAR*)str, bufferLength);
        }
        else
        {
            XDEBUG_LOW_REPORT_0(0u,"Error retrieving parameter");
        }
    }

    return status;

}

PRVFUNC XSTATUS XDIAG_GetQuota(COREDIAG_API_PARAM param, XPROGHANDLE pProgHandle, XUSHORT listIndex, XBOOL isIPAsset, COREDIAG_API_ABSTRACT_DATA_STORAGE* pValue)
{
    XDEBUG_DEFINE_FUNC(XDIAG_GetQuota)

    XULONG quota;
    char str[MW_MAX_EVENT_NAME];
    XUSHORT bufferLength;
    XSTATUS status = X_ERROR;

    if(XNULL!=pValue)
    {
        if(isIPAsset == XFALSE)
        {
            status = XCATALOG_GetPropNumber (recCatHandle, pProgHandle, E_XCATALOG_PROP_DISK_QUOTA_ID, &quota);
        }
        else if(isIPAsset == XTRUE)
        {
            status = XCATALOG_GetPropNumber (pdlCatHandle, pProgHandle, E_XCATALOG_PROP_DISK_QUOTA_ID, &quota);
        }
        if(status == X_OK)
        {
            status = XDIAG_GetQuotaString(quota, str);
            bufferLength = XSTRING_strlen((const XUCHAR*)str) + 1;
            XSTRING_strncpy((XUCHAR*)pValue->string, (const XUCHAR*)str, bufferLength);
        }
        else
        {
            XDEBUG_LOW_REPORT_0(0u,"Error retrieving parameter");
        }
    }

    return status;

}

PRVFUNC XSTATUS XDIAG_GetQuotaSize(COREDIAG_API_PARAM param, XUSHORT listIndex, COREDIAG_API_ABSTRACT_DATA_STORAGE* pValue)
{
    XDEBUG_DEFINE_FUNC(XDIAG_GetQuotaSize)

    XULONG size = 0;
    XQUOTA_PART_HANDLE partHandleUser;
    XQUOTA_PART_HANDLE partHandleNetwork;
    XSTATUS status = X_ERROR;

    if(XNULL!=pValue)
    {
        switch(param)
        {

            case PARAM_U_HDD_i_AVAILABLE_USER_QUOTA:
            case PARAM_U_HDD_i_USER_QUOTA_SIZE:
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
            status = XQUOTA_GetPartHandle(MultipleDeviceSupport_DevHandle[listIndex-1], XQUOTA_ID_USER, &partHandleUser);
            XDEBUG_LOW_REPORT_3(0u, "XQUOTA_GetPartHandle return status = %d , devHandle = %d , partHandleUser =%d", status, MultipleDeviceSupport_DevHandle[listIndex-1], partHandleUser);
#else  /* XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT */
            status = XQUOTA_GetPartHandle(devHandle[listIndex-1], XQUOTA_ID_USER, &partHandleUser);
            XDEBUG_LOW_REPORT_3(0u, "XQUOTA_GetPartHandle return status = %d , devHandle = %d , partHandleUser =%d", status, devHandle[listIndex-1], partHandleUser);
#endif /* XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT */
            if(status == X_OK && partHandleUser != XQUOTA_PART_ILLEGAL)
            {
                if(param == PARAM_U_HDD_i_AVAILABLE_USER_QUOTA)
                {
                    status = XQUOTA_GetFreeSizeInKB(partHandleUser, &size);
                }
                else if(param == PARAM_U_HDD_i_USER_QUOTA_SIZE)
                {
                    status = XQUOTA_GetMaxSizeInKB(partHandleUser, &size);
                }
            }
            break;

            case PARAM_U_HDD_i_AVAILABLE_NETWORK_QUOTA:
            case PARAM_U_HDD_i_NETWORK_QUOTA_SIZE:
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
            status = XQUOTA_GetPartHandle(MultipleDeviceSupport_DevHandle[listIndex-1], XQUOTA_ID_NETWORK, &partHandleNetwork);
            XDEBUG_LOW_REPORT_3(0u, "XQUOTA_GetPartHandle return status = %d , devHandle = %d , partHandleNetwork = %d", status, MultipleDeviceSupport_DevHandle[listIndex-1], partHandleNetwork);
#else  /* XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT */
            status = XQUOTA_GetPartHandle(devHandle[listIndex-1], XQUOTA_ID_NETWORK, &partHandleNetwork);
            XDEBUG_LOW_REPORT_3(0u, "XQUOTA_GetPartHandle return status = %d , devHandle = %d , partHandleNetwork = %d", status, devHandle[listIndex-1], partHandleNetwork);
#endif /* XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT */
            if(status == X_OK && partHandleNetwork != XQUOTA_PART_ILLEGAL)
            {
                if(param == PARAM_U_HDD_i_AVAILABLE_NETWORK_QUOTA)
                {
                    status = XQUOTA_GetFreeSizeInKB(partHandleNetwork, &size);
                }
                else if(param == PARAM_U_HDD_i_NETWORK_QUOTA_SIZE)
                {
                    status = XQUOTA_GetMaxSizeInKB(partHandleNetwork, &size);
                }
            }
            break;

            default:
            break;


        }
    }
    if(status == X_OK)
    {
        pValue->uint32 = size/XDIAG_NUM_OF_BYTES_IN_A_KB; //Quota Size in MB
    }
    else
    {
        XDEBUG_LOW_REPORT_0(0u,"Error retrieving parameter");
    }

    return status;

}

PRVFUNC XSTATUS XDIAG_GetPartitionSize(COREDIAG_API_PARAM param, XUSHORT listIndex, COREDIAG_API_ABSTRACT_DATA_STORAGE* pValue)
{
    XDEBUG_DEFINE_FUNC(XDIAG_GetPartitionSize)

    char            device_letter[2][3] ={"A:", "B:"};
    XTVFSSpaceInfo  disk_info;
    unsigned long   additional_const_size_MB;
    XSTATUS status = X_ERROR;
    XLONG dummy;
    XULONG size = 0;

    if(XNULL!=pValue && (listIndex>0 && listIndex<=numOfDevices))
    {
        switch(param)
        {
            case PARAM_U_HDD_i_AVAILABLE_DATA_PARTITION:
            case PARAM_U_HDD_i_DATA_PARTITION_SIZE:
            status = XTVFS_DiskDataFreeSpace(device_letter[listIndex-1], &disk_info, &additional_const_size_MB);
            if(status == X_OK && param == PARAM_U_HDD_i_DATA_PARTITION_SIZE)
            {
                XI64GetLong(&disk_info.disktotalspace, &dummy, &size);
                pValue->uint32 = size/(XDIAG_NUM_OF_BYTES_IN_A_KB*XDIAG_NUM_OF_BYTES_IN_A_KB);      /*Total Partition Size expected in MB*/
            }
            else if(status == X_OK && param == PARAM_U_HDD_i_AVAILABLE_DATA_PARTITION)
            {
                XI64GetLong(&disk_info.diskfreespace, &dummy, &size);
                pValue->uint32 = size/(XDIAG_NUM_OF_BYTES_IN_A_KB*XDIAG_NUM_OF_BYTES_IN_A_KB);      /*Available Partition Size expected in MB*/
            }
            break;
        }
    }


    if(status != X_OK)
    {
        XDEBUG_LOW_REPORT_0(0u,"Error retrieving parameter");
    }

    return status;
}

PRVFUNC XSTATUS XDIAG_GetGuardTime(COREDIAG_API_PARAM param, COREDIAG_API_ABSTRACT_DATA_STORAGE* pValue)
{
    XDEBUG_DEFINE_FUNC(XDIAG_GetGuardTime)

    XDURATION Time = 0;
    //XBOOL isAutoGuardTime = XFALSE;
    XSTATUS status = X_ERROR;

    if(XNULL!=pValue)
    {
        switch(param)
        {
            case PARAM_U_PVR_SETTINGS_RECORD_SGT:
            status = XSETUP_GetStartRecordGuardTime (&Time);
            if(status == X_OK)
            {
                *((XDURATION*)pValue) = Time/XDIAG_NUM_OF_MILLISEC_IN_A_SEC;        /*SGT expected in seconds*/
            }
            break;

            case PARAM_U_PVR_SETTINGS_RECORD_EGT:
            status = XSETUP_GetEndRecordGuardTime (&Time);
            if(status == X_OK)
            {
                *((XDURATION*)pValue) = Time/XDIAG_NUM_OF_MILLISEC_IN_A_SEC;        /*EGT expected in seconds*/
            }
            break;

            /*case PARAM_PVR_SETTINGS_RECORD_AUTO_SGT:
            status = XSETUP_GetStartAutoRecordGuardTime (&isAutoGuardTime);
            if(status == X_OK)
            {
                *((XBOOL*)pValue) = isAutoGuardTime;
            }
            break;

            case PARAM_PVR_SETTINGS_RECORD_AUTO_EGT:
            status = XSETUP_GetEndAutoRecordGuardTime (&isAutoGuardTime);
            if(status == X_OK)
            {
                *((XBOOL*)pValue) = isAutoGuardTime;
            }
                break;*/

            default:
            XDEBUG_LOW_REPORT_0(0u,"Error retrieving parameter");
            break;

        }
    }

    return status;
}


PRVFUNC XSTATUS XDIAG_GetLangAndEncoding(XULONG lang_code,
                                              SYSTEMSTRING_Encoding*  p_encod,
                                              SYSTEMLANG_ISO639** p_lang)
{
    XDEBUG_DEFINE_FUNC(XDIAG_GetLangAndEncoding)
    XSTATUS      status = XSTATUS_OK;
    XDEBUG_APIENTER_1(0u,"lang code = 0x%x",lang_code);
    switch(lang_code)   {
        case XDIAG_ENC_ENGLISH_6937_DVB:
            *p_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_ENGLISH;
            *p_encod = SYSTEMSTRING_ENCODING_ISO_6937_DVB;
            break;
        case XDIAG_ENC_LATIN_8859_1:
            *p_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_ENGLISH;
            *p_encod = SYSTEMSTRING_ENCODING_ISO_8859_1;
            break;
        case XDIAG_ENC_LATIN_8859_2:
            *p_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_ENGLISH;
            *p_encod = SYSTEMSTRING_ENCODING_ISO_8859_2;
            break;
        case XDIAG_ENC_LATIN_8859_3:
            *p_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_ENGLISH;
            *p_encod = SYSTEMSTRING_ENCODING_ISO_8859_3;
            break;
        case XDIAG_ENC_LATIN_8859_4:
            *p_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_ENGLISH;
            *p_encod = SYSTEMSTRING_ENCODING_ISO_8859_4;
            break;
        case XDIAG_ENC_RUSSIAN_CYRILIC_8859_5:
        case XDIAG_ENC_RUSSIAN_CYRILIC_8859_5_SHRT:
            *p_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_RUSSIAN;
            *p_encod = SYSTEMSTRING_ENCODING_ISO_8859_5;
            break;
        case XDIAG_ENC_ARABIC_8859_6:
        case XDIAG_ENC_ARABIC_8859_6_SHRT:
            *p_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_NONE; /*arabic*/
            *p_encod = SYSTEMSTRING_ENCODING_ISO_8859_6;
            break;
        case XDIAG_ENC_GREEK_8859_7:
        case XDIAG_ENC_GREEK_8859_7_SHRT:
            *p_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_NONE;/*greek*/
            *p_encod = SYSTEMSTRING_ENCODING_ISO_8859_7;
            break;
        case XDIAG_ENC_HEBREW_8859_8:
        case XDIAG_ENC_HEBREW_8859_8_SHRT:
            *p_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_HEBREW;
            *p_encod = SYSTEMSTRING_ENCODING_ISO_8859_8;
            break;
        case XDIAG_ENC_LATIN_8859_9:
        case XDIAG_ENC_LATIN_8859_9_SHRT:
            *p_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_ENGLISH;
            *p_encod = SYSTEMSTRING_ENCODING_ISO_8859_9;
            break;
        case XDIAG_ENC_LATIN_8859_10:
        case XDIAG_ENC_LATIN_8859_10_SHRT:
            *p_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_ENGLISH;
            *p_encod = SYSTEMSTRING_ENCODING_ISO_8859_10;
            break;
        case XDIAG_ENC_THAI_8859_11:
        case XDIAG_ENC_THAI_8859_11_SHRT:
            *p_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_NONE; /*thai*/
            *p_encod = SYSTEMSTRING_ENCODING_ISO_8859_11;
            break;
        case XDIAG_ENC_BALTIC_8859_13:
        case XDIAG_ENC_BALTIC_8859_13_SHRT:
            *p_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_NONE; /*baltic*/
            *p_encod = SYSTEMSTRING_ENCODING_ISO_8859_13;
            break;
        case XDIAG_ENC_CELTIC_8859_14:
        case XDIAG_ENC_CELTIC_8859_14_SHRT:
            *p_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_NONE; /*celtic*/
            *p_encod = SYSTEMSTRING_ENCODING_ISO_8859_14;
            break;
        case XDIAG_ENC_WESTERN_EUR_8859_15:
        case XDIAG_ENC_WESTERN_EUR_8859_15_SHRT:
            *p_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_NONE; /*Western European*/
            *p_encod = SYSTEMSTRING_ENCODING_ISO_8859_15;
            break;
        case XDIAG_ENC_BMP_UNICODE_10646_1_SHRT:
            *p_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_NONE; /*BMP(Unicode)*/
            *p_encod = SYSTEMSTRING_ENCODING_ISO_10646_1;
            break;
        case XDIAG_ENC_CHINESE_GB_2312_1980:
            *p_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_NONE; /*Chinese*/
            *p_encod = SYSTEMSTRING_ENCODING_GB_2312_1980;
            break;
        case XDIAG_ENC_UTF8:
            *p_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_NONE; /*UTF-8*/
            *p_encod = SYSTEMSTRING_ENCODING_UTF8;
            break;
        default:
            status = XSTATUS_ERROR;
            break;
    }

    if(XSTATUS_OK != status)
    {
        XDEBUG_APIEXIT_0(0u, "Language not found");
    }
    else
    {
        XDEBUG_APIEXIT_2(0u, "success: Language 0x0%x, Encoding %u",
                            **p_lang,
                            *p_encod);
    }
    return status;
}

PUBFUNC XULONG XDIAG_GetByteLen(XCHAR* bytestreamptr, XULONG maxlength,XBOOL bIsWideChar)
{
    XDEBUG_DEFINE_FUNC(XDIAG_GetByteLen)

    XCHAR* char_ptr = NULL;
    XULONG byte_len = 0;

    XERR_CHECK_RAISE((NULL != bytestreamptr),byte_len,0);
    char_ptr = bytestreamptr;
    if(XTRUE == bIsWideChar) { /*need 2 consecutive NULLS to find <EOS>*/
        while(maxlength > byte_len){
            if(*char_ptr == '\0') { /*hit NULL character*/
                if(maxlength > (byte_len +1)) { /*if not last byte*/
                    if(*(char_ptr+1) == '\0') { /*is next byte also NULL*/
                        break; /*2 consecutive NULLs <EOS>*/
                    }
                    else { /*next byte after NULL is not NULL; continue*/
                        char_ptr++;
                        byte_len++;
                    }
                }
                else {
                    break; /* last byte was NULL <EOS>*/
                }
            }
            else {
                char_ptr++;
                byte_len++;
            }
        }
    }
    else {
        while(maxlength > byte_len){
            if(*char_ptr == '\0') { /*hit NULL character*/
                break; /* <EOS>*/
            }
            else { /*not NULL; continue*/
                char_ptr++;
                byte_len++;
            }
        }
    }
    XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u,"ByteLenght  %u",byte_len);
    return byte_len;
}


PUBFUNC XSTATUS XDIAG_CreateSystemString(const XUCHAR*           encodedString,
                                              SYSTEMSTRING_Encoding    encoding,
                                              SYSTEMLANG_ISO639    language,
                                              SYSTEMSTRING_Handle*     pString,
                                              XULONG                  maxlen)
{
    XDEBUG_DEFINE_FUNC(XDIAG_CreateSystemString)

    XSTATUS             status = X_OK;
    XULONG              byteLength = 0;
    SYSTEM_STATUS       stat;
    XBOOL               bIsWideChar = XFALSE;
    XDEBUG_APIENTER_0(0u, "ENTRY");

    if(NULL == encodedString)
    {
        XDEBUG_LOW_REPORT_0(0u, "XDIAG_CreateSystemString called with NULL STRING");
        pString = NULL;
    }
    else
    {
        switch(encoding) {
            case SYSTEMSTRING_ENCODING_ISO_10646_1:
            case SYSTEMSTRING_ENCODING_GB_2312_1980:
                bIsWideChar = XTRUE;
                break;
            default:
                bIsWideChar = XFALSE;
                break;
        }
        byteLength = XDIAG_GetByteLen((XCHAR*)encodedString, maxlen, bIsWideChar);

        XDEBUG_LOW_REPORT_4(0u, "XDIAG_CreateSystemString [%s(length%lu)] encoding %d, language %u",
                        encodedString, byteLength,language, encoding);

        stat = SYSTEMSTRING_CreateLong(encodedString,
                                   (uint16_t)byteLength,        /*downcast No Probs*/
                                   (SYSTEMSTRING_Encoding) encoding,
                                   (SYSTEMLANG_ISO639) language,
                                   XTRUE,
                                   pString);
        XDEBUG_LOW_REPORT_1(0u,"SYSTEMSTRING_Create returned 0x%x",stat);
        XERR_CHECK_RAISE((SYSTEMSTRING_STATUS_OK == stat), status, X_ERROR);
    }

    XDEBUG_APIEXIT_0(0u, "EXIT");
    XDEBUG_EXIT_POINT;
    return status;
}

PUBFUNC XSTATUS XDIAG_CheckWideChar(XULONG lang_code,XBOOL* bIsWideChar)
{
    XDEBUG_DEFINE_FUNC(XDIAG_CheckWideChar)

    XSTATUS status = XSTATUS_OK;

    SYSTEMLANG_ISO639*   p_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_NONE;
    SYSTEMSTRING_Encoding    encoding =  SYSTEMSTRING_ENCODING_UNDEF;

    status= XDIAG_GetLangAndEncoding(lang_code,&encoding,&p_lang);
    switch(encoding) {
        case SYSTEMSTRING_ENCODING_ISO_10646_1:
        case SYSTEMSTRING_ENCODING_GB_2312_1980:
            *bIsWideChar = XTRUE;
            break;
        default:
            *bIsWideChar = XFALSE;
            break;
    }

    return status;
}

PUBFUNC XSTATUS XDIAG_ConvertStringEncoding(XUCHAR*               tempStr,
                                                 XULONG                lang_code,
                                                 SYSTEMSTRING_Encoding  out_encod,
                                                 XULONG                u32MaxLen,
                                                 XULONG*               convStrLen,
                                                 XUCHAR**              outStr)
{
    XDEBUG_DEFINE_FUNC(XDIAG_ConvertStringEncoding)
    SYSTEM_STATUS           stat = XSTATUS_OK;
    XSTATUS                 status = XSTATUS_OK;
    XULONG                  fetch_length = 0;
    XULONG                  u32Length = 0;
    SYSTEMLANG_ISO639*   p_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_NONE;
    SYSTEMLANG_ISO639    p_encod =  SYSTEMSTRING_ENCODING_UNDEF;
    SYSTEMSTRING_Handle      p_sysstr = SYSTEMSTRING_NULL_HANDLE;
    XBOOL                   bIsWideChar = XFALSE;

    XDIAG_CheckWideChar(lang_code,&bIsWideChar);

    if(XFALSE == bIsWideChar)
    {
        XERR_CHECK_RAISE((*tempStr != '\0'),status,XSTATUS_ERROR);
    }
    else
    {
        XERR_CHECK_RAISE(((*tempStr != '\0') || ((*tempStr +1) != '\0')),status,XSTATUS_ERROR);
    }

    status = XDIAG_GetLangAndEncoding(lang_code, &p_encod, &p_lang);
    if(status == XSTATUS_OK)    {
        status = XDIAG_CreateSystemString(
                        tempStr, p_encod,*p_lang, &p_sysstr,u32MaxLen);
    }

    if(status == XSTATUS_OK)  {

        stat = SYSTEMSTRING_GetByteLength(p_sysstr, out_encod, &u32Length);
        XERR_CHECK_RAISE((SYSTEMSTRING_STATUS_OK == stat), status, X_ERROR);

    if(outStr != NULL)
    {
            stat = SYSTEMSTRING_GetBytes(p_sysstr, out_encod,
                                u32Length, &fetch_length, *outStr);
            XERR_CHECK_RAISE((SYSTEMSTRING_STATUS_OK == stat), status, X_ERROR);

            *(*outStr + fetch_length) = '\0';
            XDEBUG_LOW_REPORT_2(0u, "Converted string(Length = %lu) retrieved buffer is %s",
                                *convStrLen, *outStr);
            status = XSTATUS_OK;
    }
    }

    XDEBUG_EXIT_POINT;
    if(XSTATUS_OK != status)    {
        XDEBUG_APIEXIT_0(0u, "Language not found");
    }
    else    {
        XDEBUG_APIEXIT_0(0u, "success");
        *convStrLen = fetch_length;
    }
    if(SYSTEMSTRING_NULL_HANDLE != p_sysstr){
        SYSTEMSTRING_Destroy(p_sysstr);
    }
    return status;
}


#ifdef XDIAG_EARLY_INIT

/***************************************************************************************
Description:	Intermediate  Panorama interfaces to handle usb hotplug:
                When usb is removed the xtv goes to shutdown mode but xdiag - the panorama 
		interface for xtv is  still present cause crash when server retrieves any xtv parameter
		Also even after removing usb the pdl assets are displayed in Panorama portal
		The below changes are added to avoid this.It also handleds the race condition
		which could happen btw unintallation of actuial interface and installation of dummy interface.
***************************************************************************************/

XSTATUS XDIAG_Early_Init(void)
{
    COREDIAG_HANDLER_LIST   pdiag_handler = {XNULL};
    COREDIAG_API_STATUS corediag_status = COREDIAG_API_STATUS_NOT_OK;
    XSTATUS  status = X_ERROR;

    status = XDIAG_Early_INTL_InitDiagHandler(&pdiag_handler);
    corediag_status = COREDIAG_API_CLIENT_Register(pdiag_handler, &xdiag_handle);
    return status;
}

PUBFUNC XSTATUS XDIAG_Early_INTL_InitDiagHandler(COREDIAG_HANDLER_LIST*   pdiag_handler)
{
    XSTATUS status = X_ERROR;

    if(XNULL!=pdiag_handler)
    {
        pdiag_handler->GetNumberOfReadParametersCB = XDIAG_Early_INTL_GetNumberofReadParameters;
        pdiag_handler->GetReadParameterListCB = XDIAG_INTL_GetReadParameterList;
        pdiag_handler->GetNumberOfWriteParametersCB = XNULL;
        pdiag_handler->GetWriteParameterListCB = XNULL;
        pdiag_handler->GetNumberOfActionParametersCB = XNULL;
        pdiag_handler->GetActionListCB = XNULL;

        pdiag_handler->GetNumberofInstancesCB = XDIAG_Early_INTL_GetNumberofInstancesCB;

        pdiag_handler->GetParameterCB = XDIAG_Early_INTL_GetParameter;
        pdiag_handler->SetParameterCB = XNULL;

        pdiag_handler->CreateListCB = XNULL;
        pdiag_handler->GetInstanceRangeCB = XDIAG_Early_INTL_GetInstanceRangeCB;
        pdiag_handler->DestroyListCB = XNULL;

        pdiag_handler->RemoteActionCB = XNULL;

        status = X_OK;
    }
    return status;
}

/*-------------------------------------private functions--------------------------------------*/

/* Get the number of parameters supported by the Component */
PRVFUNC COREDIAG_API_STATUS XDIAG_Early_INTL_GetNumberofReadParameters(int32_t* num_of_items)
{
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;
    if(NULL != actual_pdiag_handler.GetNumberOfReadParametersCB)
    {
        status = actual_pdiag_handler.GetNumberOfReadParametersCB(num_of_items);
    }
    else
    {
        if(XNULL!=num_of_items)
        {
            *num_of_items = 0;
            status = COREDIAG_API_STATUS_OK;
        }
    }
    return status;
}


PRVFUNC COREDIAG_API_STATUS XDIAG_Early_INTL_GetNumberofInstancesCB(COREDIAG_API_PARAM param, int32_t dimension, int32_t *numOfInst)
{

    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;


    if(NULL != actual_pdiag_handler.GetNumberofInstancesCB)
    {
        status = actual_pdiag_handler.GetNumberofInstancesCB(param,dimension,numOfInst);
    }
    else
    {

        if(XNULL!=numOfInst)
        {
            switch(param)
            {
                case PARAM_U_HDD_i_AVAILABLE_USER_QUOTA:
                case PARAM_U_HDD_i_USER_QUOTA_SIZE:
                case PARAM_U_HDD_i_AVAILABLE_NETWORK_QUOTA:
                case PARAM_U_HDD_i_NETWORK_QUOTA_SIZE:
                case PARAM_U_HDD_i_AVAILABLE_DATA_PARTITION:
                case PARAM_U_HDD_i_DATA_PARTITION_SIZE:
                case PARAM_I_HDD_i_TEMPERATURE:
                case PARAM_U_PVR_SETTINGS_RECORD_SGT:
                case PARAM_U_PVR_SETTINGS_RECORD_EGT:
                case PARAM_S_PVR_SETTINGS_DISK_MANAGEMENT:
                case PARAM_U_PVR_NUM_USER_RECORDING:
                case PARAM_U_PDL_DOWNLOAD_NUMBER_OF_ENTRIES:
                case PARAM_U_RECORDED_EVENT_NUMBER_OF_ENTRIES:
                case PARAM_U_HARD_DISK_NUMBER_OF_ENTRIES:
                case PARAM_U_PVR_SETTINGS_RB_DEPTH:
                case PARAM_D_RECORDED_i_ACTUAL_START_TIME:
                case PARAM_S_RECORDED_i_EVENT_NAME:
                case PARAM_S_RECORDED_i_CHANNEL_NAME:
                case PARAM_S_RECORDED_i_EVENT_TYPE:
                case PARAM_S_RECORDED_i_CHANNEL_NUMBER:
                case PARAM_U_RECORDED_i_FILE_SIZE:
                case PARAM_U_RECORDED_i_DURATION:
                case PARAM_D_RECORDED_i_SCHEDULED_START_TIME:
                case PARAM_S_RECORDED_i_QUOTA:
                case PARAM_S_RECORDED_i_REASON:
                case PARAM_S_PDLD_i_ASSET_ID:
                case PARAM_S_PDLD_i_ASSET_NAME:
                case PARAM_U_PDLD_i_DOWNLOAD_TIME:
                case PARAM_D_PDLD_i_DOWNLOAD_START_TIME:
                case PARAM_U_PDLD_i_ASSET_SIZE:
                case PARAM_S_PDLD_i_STATUS:
                case PARAM_U_PDLD_i_EXPECTED_FILE_SIZE:
                        *numOfInst = XDIAG_SINGLE_INSTANCE;
                        status = COREDIAG_API_STATUS_OK;
                    break;
                default:
                       XDEBUG_WARNING_0(0u,"Not a valid parameter");
                                status = COREDIAG_API_STATUS_NOT_OK;
                break;
            }

        }
        else
        {
                status  = COREDIAG_API_STATUS_NOT_OK;
        }
    }
    return status;
}

PRVFUNC COREDIAG_API_STATUS XDIAG_Early_INTL_GetParameter(COREDIAG_API_REQ_H reqH,
                                                            COREDIAG_API_PARAM param,
                                                            const COREDIAG_PARAM_IVECTOR_t iVec,
                                                            COREDIAG_API_ABSTRACT_DATA_STORAGE *pValue)
{
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;
    XULONG instance = 0;
    instance = iVec[0];

    if(NULL != actual_pdiag_handler.GetParameterCB)
    {
        status = actual_pdiag_handler.GetParameterCB(reqH,param,iVec,pValue);
    }
    else
    {
        switch(param)
        {

            case PARAM_U_PVR_SETTINGS_RECORD_SGT:
            case PARAM_U_PVR_SETTINGS_RECORD_EGT:
                *((XDURATION*)pValue)= 0;
            break;

            case PARAM_S_PVR_SETTINGS_DISK_MANAGEMENT:
                strcpy(((char*)pValue->string), "NA");
            break;

            case PARAM_U_PVR_SETTINGS_RB_DEPTH:
            case PARAM_U_PVR_NUM_USER_RECORDING:
            case PARAM_U_PDL_DOWNLOAD_NUMBER_OF_ENTRIES:
            case PARAM_U_RECORDED_EVENT_NUMBER_OF_ENTRIES:
            case PARAM_U_HARD_DISK_NUMBER_OF_ENTRIES:
            case PARAM_I_HDD_i_TEMPERATURE:
                pValue->uint32 = 0;
                break;

            default:
                status = X_ERROR;
                XDEBUG_WARNING_0(0u,"Not a valid parameter");
            break;

        }

    }
}

PRVFUNC COREDIAG_API_STATUS  XDIAG_Early_INTL_GetInstanceRangeCB(COREDIAG_API_PARAM param, int32_t dimension, uint32_t *pFirstIndex, uint32_t *pNumInstances)
{
    XDEBUG_DEFINE_FUNC(XDIAG_INTL_GetInstanceRangeCB)

    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;

    XDEBUG_EAPIENTER_0(0u,"XDIAG Get no. of instances");


    if(NULL != actual_pdiag_handler.GetInstanceRangeCB)
    {
        status = actual_pdiag_handler.GetInstanceRangeCB(param,dimension,pFirstIndex,pNumInstances);
    }
    else
    {
        if(XNULL!=pNumInstances && XNULL!=pFirstIndex)
        {
            switch(param)
            {
                case PARAM_D_RECORDED_i_ACTUAL_START_TIME:
                case PARAM_S_RECORDED_i_EVENT_NAME:
                case PARAM_S_RECORDED_i_CHANNEL_NAME:
                case PARAM_S_RECORDED_i_EVENT_TYPE:
                case PARAM_S_RECORDED_i_CHANNEL_NUMBER:
                case PARAM_U_RECORDED_i_FILE_SIZE:
                case PARAM_U_RECORDED_i_DURATION:
                case PARAM_D_RECORDED_i_SCHEDULED_START_TIME:
                case PARAM_S_RECORDED_i_QUOTA:
                case PARAM_S_RECORDED_i_REASON:
                    *pFirstIndex = 0;
                    *pNumInstances = 0;
                    dimension = XDIAG_ZERO_DIMENSION;
                    status = COREDIAG_API_STATUS_OK;
                break;

                case PARAM_S_PDLD_i_ASSET_ID:
                case PARAM_S_PDLD_i_ASSET_NAME:
                case PARAM_U_PDLD_i_DOWNLOAD_TIME:
                case PARAM_D_PDLD_i_DOWNLOAD_START_TIME:
                case PARAM_U_PDLD_i_ASSET_SIZE:
                case PARAM_S_PDLD_i_STATUS:
                case PARAM_U_PDLD_i_EXPECTED_FILE_SIZE:
                    *pFirstIndex = 0;
                    *pNumInstances = 0;
                    dimension = XDIAG_ZERO_DIMENSION;
                    status = COREDIAG_API_STATUS_OK;
                break;

                case PARAM_U_HDD_i_AVAILABLE_USER_QUOTA:
                case PARAM_U_HDD_i_USER_QUOTA_SIZE:
                case PARAM_U_HDD_i_AVAILABLE_NETWORK_QUOTA:
                case PARAM_U_HDD_i_NETWORK_QUOTA_SIZE:
                case PARAM_U_HDD_i_AVAILABLE_DATA_PARTITION:
                case PARAM_U_HDD_i_DATA_PARTITION_SIZE:

                    *pFirstIndex = 0;
                    *pNumInstances = 0;
                    dimension = XDIAG_ZERO_DIMENSION;
                    status = COREDIAG_API_STATUS_OK;
                break;

                default:
                    XDEBUG_WARNING_0(0u,"Not a valid parameter");
                break;

            }
        }
    }

    XDEBUG_EXIT_POINT;
    XDEBUG_APIEXIT_1(0u,"XDIAG_INTL_GetInstanceRangeCB status: 0x%x", status);

    return status;
}
#endif // XDIAG_EARLY_INIT ends here
