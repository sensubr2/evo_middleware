/*****************************************************************************
*  Copyright (c) 2001  : SYNAMEDIA
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  DAI
*  Task/Module Name    :  ATM: API
*  File Name           :  carman_scd_listener.c
*  Author              :  Abiyuth
*  Originated          :  11/11/20
*
*  Description         :  API function to get the activate, deactivate, open ADT and CMP module
*
******************************************************************************/

/******************************************************************************
 *  INCLUDES                                                                  *
 ******************************************************************************/
/* project include files */
#include "atmlib_os_wl.h"
#include "atm_internal.h"
#include "atm_debug.h"
#include "carman_common.h"
#include "carman_mgr.h"
#include "carman_scd_listener.h"
#include "atmlib_mpl_carousel.h"
#include "campman.h"
#include "campman_common.h"
#include "campman_manager.h"

#include "dai-amm-api.h"
#include "dai-config.h"

/******************************************************************************
 *  TYPEDEFS AND MACROS                                                       *
 ******************************************************************************/
#define CARMAN_CLIENT_MODULE_TYPE_INVALID   E_DAI_AMM_CLIENT_MODULE_TYPE_INVALID
#define CARMAN_CLIENT_MODULE_TYPE_ADT       E_DAI_AMM_CLIENT_MODULE_TYPE_ADT
#define CARMAN_CLIENT_MODULE_TYPE_TPT       E_DAI_AMM_CLIENT_MODULE_TYPE_TPT
#define CARMAN_CLIENT_MODULE_TYPE_CMP       E_DAI_AMM_CLIENT_MODULE_TYPE_CMP
#define CARMAN_MODULE_VERSION_INVALID       DAI_AMM_MODULE_VERSION_INVALID
#define CARMAN_CLIENT_ILLEGAL_ID            DAI_AMM_CLIENT_ILLEGAL_ID

#define CARMAN_CLIENT_NAME_ADT                          "ADT_MODULE"
#define CARMAN_CLIENT_NAME_CMP                          "CMP_MODULE"
#define CARMAN_CLIENT_NAME_TPT                          "TPT_MODULE"
#define CARMAN_CLIENT_NAME_ADT_TPT                      "ADT_TPT_MODULE"
#define MAX_MODULE_NAME                                 15U
#define DEFAULT_ML_CAMPAIGN_MODULE_NAME                 "CMP"
#define DEFAULT_ML_ADT_MODULE_NAME                      "ADT"
#define DEFAULT_ML_PROMO_MODULE_NAME                    "PRM"
#define DEFAULT_ML_CAMPAIGN_MULTIPLE_MODULE_NAME        "CMP_EXT_N"
#define DEFAULT_MAX_SESSIONS                            3U/* The same as max number of xconnction in the system */
#define CARMAN_MAX_MODULE_MEMORY_SIZE                   256*1024U
#define DEFAULT_MAX_PROMO_IDS                           1024 /* Number max of promos handled by ATM */
#define DEFAULT_MULTIPLE_CAMPAIGN_MODULE_PROCESSING_ENABLED false /* Multiple Module Campaign processing is disabled by default */

#define GET_MODULE_TYPE_STR(module_type) (module_type == CARMAN_MODULE_TYPE_CAMPAIGN)?"CMP":"ADT&TPT"
#define E_CARMAN_ML_MSG_TYPE_SCD_MODULE_ARRIVED             0x01U
#define E_CARMAN_ML_MSG_TYPE_SCD_MODULE_CHECK_AVAILABILITY  0x02U

#define CARMAN_MEM_API_MemoryPoolHandle MEMMAN_API_MemoryPoolHandle
#define CARMAN_MEM_API_FreeStaticP MEMMAN_API_FreeStaticP
#define CARMAN_MEM_API_AllocStaticP MEMMAN_API_AllocStaticP

#define CARMAN_CONFIG_OpenFile SYSTEMCONFIG_OpenFile
#define CARMAN_CONFIG_GetIntegerValue SYSTEMCONFIG_GetIntegerValue
#define CARMAN_CONFIG_GetBooleanValue SYSTEMCONFIG_GetBooleanValue
#define CARMAN_CONFIG_CloseFile SYSTEMCONFIG_CloseFile

typedef enum _E_CARMAN_MODULE_DATA_PROCESSING_STATE
{
    E_CARMAN_MODULE_DATA_PROCESSING_IDLE        = 0x00,
    E_CARMAN_MODULE_DATA_PROCESSING_STARTED     = 0x01,
    E_CARMAN_MODULE_DATA_PROCESSING_INPROGRESS  = 0x02,
    E_CARMAN_MODULE_DATA_PROCESSING_COMPLETED   = 0x03,
}E_CARMAN_MODULE_DATA_PROCESSING_STATE;

typedef enum _E_CARMAN_INTRENAL_MODULE_TYPE
{
    CARMAN_INTRENAL_MODULE_TYPE_INVALID     = 0xFF,
    CARMAN_INTRENAL_MODULE_TYPE_ADT         = 0x00,
    CARMAN_INTRENAL_MODULE_TYPE_TPT         = 0x01,
    CARMAN_INTRENAL_MODULE_TYPE_CMP         = 0x02,
    CARMAN_INTRENAL_MODULE_TYPE_MAX         = 0x03,
}E_CARMAN_INTRENAL_MODULE_TYPE;

typedef struct CARMAN_SCD_MODULE_LISTENER_
{
    DAI_AMM_MODULE_INFO scd_module_data; /*module data received from AMM*/
    DAI_AMM_ClientId    client_id; /*Registered client ID*/
    bool        is_active; /*Client is active or not*/
    bool        is_module_requested; /*Reopen the modules*/
    bool        is_version_updated;
}CARMAN_SCD_MODULE_LISTENER;

typedef int errno_t;

/******************************************************************************
 *  GLOBAL VARIABLES                                                          *
 ******************************************************************************/
uint32_t Campaign_module_ver_num[CARMAN_INTRENAL_MODULE_TYPE_MAX];

/******************************************************************************
 *  STATIC VARIABLES                                                           *
 ******************************************************************************/
static uint32_t MaxNumSessions = 0U;
static uint32_t MaxPromoIds = DEFAULT_MAX_PROMO_IDS;
static E_CARMAN_MODULE_DATA_PROCESSING_STATE moduleDataProcessingState = E_CARMAN_MODULE_DATA_PROCESSING_IDLE;
uint8_t NumberOfCampaignModules = 0U;
static CARMAN_SCD_MODULE_LISTENER CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_MAX];
/******************************************************************************
 *  LOCAL FUNCTION PROTOTYPES                                                 *
 ******************************************************************************/
static void RunLevelRequestInitialise(void);
static void RunLevelRequestShutdown(void);
static DAI_SYSTEM_STATUS ProcessModule(CARMAN_MODULE_TYPE module_type, uint32_t length, uint8_t *data);
static void CheckModulesForNewVersionUpdates(_in_ DAI_AMM_MODULE_INFO *module_info);
static bool IsModuleVersionDuplicate(_in_ DAI_AMM_MODULE_INFO module_info);
static E_CARMAN_INTRENAL_MODULE_TYPE getCarmanInternalModuleType(E_DAI_AMM_CLIENT_MODULE_TYPE module_type);
static void CheckModuleAvailabilityAndProcess(void);
static DAI_SYSTEM_STATUS RequestAndProcessModule(CARMAN_MODULE_TYPE module_type);
static DAI_SYSTEM_STATUS HandleCMPModuleData(_in_ DAI_AMM_MODULE_INFO *module_info);
static DAI_SYSTEM_STATUS HandleADTModuleData(_in_ DAI_AMM_MODULE_INFO *module_info);
static DAI_SYSTEM_STATUS HandleTPTModuleData(_in_ DAI_AMM_MODULE_INFO * module_info);
static void CARMAN_SCD_ModuleListener(_in_ const DAI_AMM_MODULE_INFO module_info, _in_ DAI_AMM_API_TAG client_id_usertag);
static char* GetModuleNameStr(_in_ E_DAI_AMM_CLIENT_MODULE_TYPE module_type);

ATM_DEFINE_LOGGING_ID

/* ========================================================================== *
 *                           *** GLOBAL FUNCTIONS ***                          */

/* ========================================================================== */
void CARMAN_ML_HandleMessage(const ATMLIB_MSG *msg)
{
    ATM_DEBUG_DEFINE_FUNC(CARMAN_ML_HandleMessage)

    DAI_AMM_MODULE_INFO *scd_module_data = NULL;
    DAI_AMM_API_TAG client_id_usertag = CARMAN_INTRENAL_MODULE_TYPE_INVALID;
    ATMLIB_MSG msg_info = {0};
    CARMAN_MEM_API_MemoryPoolHandle* CARMAN_MemPool = NULL;
    DAI_SYSTEM_STATUS status = ATM_STATUS_OK;
    DAI_SYSTEM_STATUS carman_status = CARMAN_STATUS_OK;

    ATM_XERR_CHECK_RAISE((msg != NULL), carman_status, CARMAN_STATUS_ERROR);
    ATM_XERR_CHECK_RAISE((msg->msg_class ==  E_CARMAN_MSG_CLASS_SCD_LISTENER), carman_status, CARMAN_STATUS_ERROR);

    switch(msg->type)
    {
        case E_CARMAN_ML_MSG_TYPE_SCD_MODULE_ARRIVED:
            ATM_LOG_MIL_1("SCD MODULE ARRIVED [state:%d]",moduleDataProcessingState);
            client_id_usertag = msg->info.l[0];
            scd_module_data = (DAI_AMM_MODULE_INFO*)msg->info.vfp[1];
            if(scd_module_data != NULL)
            {
                CheckModulesForNewVersionUpdates(scd_module_data);
                if(moduleDataProcessingState == E_CARMAN_MODULE_DATA_PROCESSING_IDLE)
                {
                    moduleDataProcessingState = E_CARMAN_MODULE_DATA_PROCESSING_STARTED;

                    switch(scd_module_data->module_type)
                    {
                        case CARMAN_CLIENT_MODULE_TYPE_ADT:
                            if(client_id_usertag == CARMAN_INTRENAL_MODULE_TYPE_ADT){
                                /*Process ADT module data*/
                                carman_status = HandleADTModuleData(scd_module_data);
                            }else{
                                ATM_LOG_ERROR_1("[module=ADT] invalid user tag",client_id_usertag);
                            }
                            break;
                        case CARMAN_CLIENT_MODULE_TYPE_TPT:
                            if(client_id_usertag == CARMAN_INTRENAL_MODULE_TYPE_TPT){
                                /*Process TPT module data*/
                                carman_status = HandleTPTModuleData(scd_module_data);
                            }else{
                                ATM_LOG_ERROR_1("[module=TPT] invalid user tag",client_id_usertag);
                            }
                            break;
                        case CARMAN_CLIENT_MODULE_TYPE_CMP:
                            if(client_id_usertag == CARMAN_INTRENAL_MODULE_TYPE_CMP){
                                /*Process CMP module data*/
                                carman_status = HandleCMPModuleData(scd_module_data);
                            }else{
                                ATM_LOG_ERROR_1("[module=CMP] invalid user tag",client_id_usertag);
                            }
                            break;
                        default:
                            ATM_LOG_ERROR_1("[module=%s]",GetModuleNameStr(scd_module_data->module_type));
                            break;
                    }
                }
                if(scd_module_data !=NULL)
                {
                    status = ATMLIB_OS_WL_GetMemPool(E_ATMLIB_COMP_ID_CARMAN, &CARMAN_MemPool);
                    ATM_XERR_CHECK_RAISE((ATM_STATUS_OK == status), carman_status, CARMAN_STATUS_ERROR);
                    if(scd_module_data->module_data != NULL)
                    {
                        status = CARMAN_MEM_API_FreeStaticP(CARMAN_MemPool, scd_module_data->module_data);
                        ATM_XERR_CHECK_RAISE(DAI_SYSTEM_STATUS_IS_OK(status), carman_status, CARMAN_STATUS_ERROR);
                        scd_module_data->module_size = 0;
                        scd_module_data->module_data = NULL;
                        ATM_LOG_LOW_REPORT_0("module data freed");
                    }
                    else
                    {
                        ATM_LOG_ERROR_0("Module data is NULL");
                    }
                    status = CARMAN_MEM_API_FreeStaticP(CARMAN_MemPool, scd_module_data);
                    ATM_XERR_CHECK_RAISE(DAI_SYSTEM_STATUS_IS_OK(status), carman_status, CARMAN_STATUS_ERROR);
                    scd_module_data = NULL;
                    ATM_LOG_LOW_REPORT_0("module info freed");
                }
                else
                {
                    ATM_LOG_ERROR_0("Module info is NULL");
                }
            }
            else
            {
                ATM_LOG_ERROR_0("scd module data is NULL");
                carman_status = CARMAN_STATUS_ERROR;
            }
            break;
        case E_CARMAN_ML_MSG_TYPE_SCD_MODULE_CHECK_AVAILABILITY:
            ATM_LOG_MIL_1("SCD MODULE CHECK AVAILABILITY [state:%d]",moduleDataProcessingState);
            CheckModuleAvailabilityAndProcess();
            break;
        default:
            ATM_LOG_ERROR_1("***UNKNOWN MSG TYPE [Type:%d]***",msg->type);
            break;
    }

    ATM_EXIT_POINT
    if(carman_status != CARMAN_STATUS_OK)
    {
        moduleDataProcessingState = E_CARMAN_MODULE_DATA_PROCESSING_IDLE;

        msg_info.msg_class = E_CARMAN_MSG_CLASS_SCD_LISTENER;
        msg_info.type = E_CARMAN_ML_MSG_TYPE_SCD_MODULE_CHECK_AVAILABILITY;
        (void)ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_CARMAN, &msg_info);
    }

    return;
}
DAI_SYSTEM_STATUS CARMAN_ML_RunLevelRequest(ATM_RUN_LEVEL_REQUEST_STATE run_level_request)
{
    ATM_DEBUG_DEFINE_FUNC(CARMAN_ML_RunLevelRequest)
    DAI_SYSTEM_STATUS runlevel_status = CARMAN_STATUS_OK;

    ATM_LOG_MIL_1("carman run_level_request:%d", run_level_request);
    switch(run_level_request)
    {
        case E_ATM_RUN_LEVEL_REQUEST_STATE_INIT:
            RunLevelRequestInitialise();
            break;

        case E_ATM_RUN_LEVEL_REQUEST_STATE_PREPARE:
            /*No operation*/
    		break;

        case E_ATM_RUN_LEVEL_REQUEST_STATE_PVR:
            /*No operation*/
            break;

        case E_ATM_RUN_LEVEL_REQUEST_STATE_SHUTDOWN:
            RunLevelRequestShutdown();
            break;
        default:
            ATM_LOG_WARNING_1("INVALID request[run_level_request:%d]", run_level_request);
            break;
    }

    return runlevel_status;
}
DAI_SYSTEM_STATUS CARMAN_ML_CloseModule(CARMAN_MODULE_TYPE	module_type)
{
    ATM_DEBUG_DEFINE_FUNC(CARMAN_ML_CloseModule)
    DAI_SYSTEM_STATUS status = CARMAN_STATUS_OK;
    ATMLIB_MSG msg = {0};
    CARMAN_MEM_API_MemoryPoolHandle* CARMAN_MemPool = NULL;
    DAI_AMM_MODULE_INFO *scd_module_data = NULL;

    ATM_LOG_MIL_1("[module=%s][CLOSED]", GET_MODULE_TYPE_STR(module_type));

    ATM_XERR_CHECK_RAISE(module_type > CARMAN_MODULE_TYPE_INVALID, status, CARMAN_STATUS_ERROR);
    ATM_XERR_CHECK_RAISE(module_type < CARMAN_MODULE_TYPE_LAST, status, CARMAN_STATUS_ERROR);

    status = ATMLIB_OS_WL_GetMemPool(E_ATMLIB_COMP_ID_CARMAN, &CARMAN_MemPool);
    ATM_XERR_CHECK_RAISE((ATM_STATUS_OK == status), status, CARMAN_STATUS_ERROR);

    moduleDataProcessingState = E_CARMAN_MODULE_DATA_PROCESSING_COMPLETED;

    /* release module memory */
    switch(module_type)
    {
        case CARMAN_MODULE_TYPE_CAMPAIGN:
            /*Take a copy of cmp module data*/
            scd_module_data = &CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_CMP].scd_module_data;
            ATM_XERR_CHECK_RAISE((scd_module_data != NULL), status, CARMAN_STATUS_ERROR);

            /*Free cmp module data*/
            if((scd_module_data->module_type == CARMAN_CLIENT_MODULE_TYPE_CMP) &&\
                (CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_CMP].is_active == true))
            {
                if(scd_module_data->module_data != NULL)
                {
                    status = CARMAN_MEM_API_FreeStaticP(CARMAN_MemPool, scd_module_data->module_data);
                    ATM_XERR_CHECK_RAISE(DAI_SYSTEM_STATUS_IS_OK(status), status, CARMAN_STATUS_ERROR);
                    scd_module_data->module_size = 0;
                    scd_module_data->module_data = NULL;
                    ATM_LOG_LOW_REPORT_0("CMP processed and freed");
                }
                else
                {
                    ATM_LOG_ERROR_0("CMP close failed");
                }
            }
            else
            {
                ATM_LOG_WARNING_0("CMP not active");
            }
            break;
        case CARMAN_MODULE_TYPE_ADT:
                /*Take a copy of ADT module data*/
                scd_module_data = &CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_ADT].scd_module_data;

                /*Free ADT module data*/
                if((scd_module_data->module_type == CARMAN_CLIENT_MODULE_TYPE_ADT) &&\
                    (CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_ADT].is_active == true))
                {
                    if(scd_module_data->module_data != NULL)
                    {
                        status = CARMAN_MEM_API_FreeStaticP(CARMAN_MemPool, scd_module_data->module_data);
                        ATM_XERR_CHECK_RAISE(DAI_SYSTEM_STATUS_IS_OK(status), status, CARMAN_STATUS_ERROR);
                        scd_module_data->module_size = 0;
                        scd_module_data->module_data = NULL;
                        ATM_LOG_LOW_REPORT_0("ADT processed and freed");
                    }
                    else
                    {
                        ATM_LOG_LOW_REPORT_0("ADT not available");
                    }
                }
                else
                {
                    ATM_LOG_WARNING_0("ADT not active");
                }

                /*Take a copy of TPT module data*/
                scd_module_data = NULL;
                scd_module_data = &CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_TPT].scd_module_data;
                ATM_XERR_CHECK_RAISE((scd_module_data != NULL), status, CARMAN_STATUS_ERROR);

                /*Free TPT module data*/
                if((scd_module_data->module_type == CARMAN_CLIENT_MODULE_TYPE_TPT) &&\
                    (CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_TPT].is_active == true))
                {
                    if(scd_module_data->module_data != NULL)
                    {
                        status = CARMAN_MEM_API_FreeStaticP(CARMAN_MemPool, scd_module_data->module_data);
                        ATM_XERR_CHECK_RAISE(DAI_SYSTEM_STATUS_IS_OK(status), status, CARMAN_STATUS_ERROR);
                        scd_module_data->module_size = 0;
                        scd_module_data->module_data = NULL;
                        ATM_LOG_LOW_REPORT_0("TPT processed and freed");
                    }
                    else
                    {
                        ATM_LOG_LOW_REPORT_0("TPT not available");
                    }
                }
                else
                {
                    ATM_LOG_WARNING_0("TPT not  active");
                }
        break;
        default:
            ATM_LOG_WARNING_1("INVALID module type [module_type:%d]", module_type);
            break;
    }
    status = CARMAN_STATUS_OK;
    ATM_EXIT_POINT

    moduleDataProcessingState = E_CARMAN_MODULE_DATA_PROCESSING_IDLE;

    msg.msg_class = E_CARMAN_MSG_CLASS_SCD_LISTENER;
    msg.type = E_CARMAN_ML_MSG_TYPE_SCD_MODULE_CHECK_AVAILABILITY;
    (void)ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_CARMAN, &msg);

    return(status);
}

DAI_SYSTEM_STATUS CARMAN_ML_ReOpenModule(CARMAN_MODULE_TYPE module_type)
{
    ATM_DEBUG_DEFINE_FUNC(CARMAN_ML_ReOpenModule)
    DAI_SYSTEM_STATUS status = CARMAN_STATUS_OK;
    E_CARMAN_INTRENAL_MODULE_TYPE internal_module_type = CARMAN_INTRENAL_MODULE_TYPE_INVALID;

    ATM_LOG_MIL_1("[module=%s][RE-OPEN]", GET_MODULE_TYPE_STR(module_type));

    switch(module_type)
    {
        case CARMAN_MODULE_TYPE_CAMPAIGN:
            internal_module_type = CARMAN_INTRENAL_MODULE_TYPE_CMP;
            break;
        case CARMAN_MODULE_TYPE_ADT:
            internal_module_type = CARMAN_INTRENAL_MODULE_TYPE_ADT;
            break;
        case CARMAN_MODULE_TYPE_TPT:
            internal_module_type = CARMAN_INTRENAL_MODULE_TYPE_TPT;
            break;
        default:
            ATM_LOG_WARNING_1("INVALID module type [module_type:%d]", module_type);
            break;
    }
    CarmanScdModulesListener[internal_module_type].is_module_requested = true;
    status = RequestAndProcessModule(module_type);
    ATM_XDEBUG_CHECK_P(status, CARMAN_STATUS_OK);
    CarmanScdModulesListener[internal_module_type].is_module_requested = false;
    return status;
}

DAI_SYSTEM_STATUS CARMAN_ML_ActivateListener(CARMAN_MODULE_TYPE	module_type)
{
    ATM_DEBUG_DEFINE_FUNC(CARMAN_ML_ActivateListener)
    DAI_SYSTEM_STATUS status = CARMAN_STATUS_OK;

    switch(module_type)
    {
        case CARMAN_MODULE_TYPE_CAMPAIGN:
            ATM_LOG_MIL_1("[module=%s][REQ]", GET_MODULE_TYPE_STR(module_type));
            /*Register module listener for CMP module*/
            status = DAI_AMM_API_RegisterModuleListener(CARMAN_CLIENT_NAME_CMP,
                                                CARMAN_CLIENT_MODULE_TYPE_CMP,
                                                CARMAN_SCD_ModuleListener,
                                                CARMAN_INTRENAL_MODULE_TYPE_CMP,
                                                &CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_CMP].client_id);
            ATM_XERR_CHECK_RAISE(DAI_AMM_STATUS_OK == status, status, CARMAN_STATUS_ERROR);
            CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_CMP].is_active = true;
            ATM_LOG_MIL_1("CMP registered with AMM [client_ID:%d]",CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_CMP].client_id);
            break;
        case CARMAN_MODULE_TYPE_ADT:
            ATM_LOG_MIL_1("[module=%s][REQ]", GET_MODULE_TYPE_STR(module_type));
            /*Register module listener for ADT module*/
            status = DAI_AMM_API_RegisterModuleListener(CARMAN_CLIENT_NAME_ADT,
                                                CARMAN_CLIENT_MODULE_TYPE_ADT,
                                                CARMAN_SCD_ModuleListener,
                                                CARMAN_INTRENAL_MODULE_TYPE_ADT,
                                                &CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_ADT].client_id);
            ATM_XERR_CHECK_RAISE(DAI_AMM_STATUS_OK == status, status, CARMAN_STATUS_ERROR);
            CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_ADT].is_active = true;
            ATM_LOG_MIL_1("ADT registered with AMM [client_ID:%d]",CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_ADT].client_id);

            /*Register module listener for TPT module*/
            status = DAI_AMM_API_RegisterModuleListener(CARMAN_CLIENT_NAME_TPT,
                                                CARMAN_CLIENT_MODULE_TYPE_TPT,
                                                CARMAN_SCD_ModuleListener,
                                                CARMAN_INTRENAL_MODULE_TYPE_TPT,
                                                &CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_TPT].client_id);
            ATM_XERR_CHECK_RAISE(DAI_AMM_STATUS_OK == status, status, CARMAN_STATUS_ERROR);
            CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_TPT].is_active = true;
            ATM_LOG_MIL_1("TPT registered with AMM [client_ID:%d]",CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_TPT].client_id);
            break;
        default:
            ATM_LOG_WARNING_1("[module=INVALID] Type:%d", module_type);
            break;
    }
    ATM_EXIT_POINT
    return status;
}

DAI_SYSTEM_STATUS CARMAN_ML_DeactivateListener(CARMAN_MODULE_TYPE	module_type)
{
	ATM_DEBUG_DEFINE_FUNC(CARMAN_ML_DeactivateListener)
	DAI_SYSTEM_STATUS		status = CARMAN_STATUS_OK;

	ATM_LOG_LOW_REPORT_0("Start");
	ATM_XERR_CHECK_RAISE(module_type < CARMAN_MODULE_TYPE_LAST, status, CARMAN_STATUS_ERROR);

    /* release module memory */
    switch(module_type)
    {
        case CARMAN_MODULE_TYPE_CAMPAIGN:
            /*Deregister the CMP module listener*/
            if(CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_CMP].is_active == true)
            {
                CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_CMP].is_active = false;
                status = DAI_AMM_API_UnRegisterModuleListener(CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_CMP].client_id);
                ATM_XERR_CHECK_RAISE(DAI_AMM_STATUS_OK == status, status, CARMAN_STATUS_ERROR);
                CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_CMP].client_id = DAI_AMM_CLIENT_ILLEGAL_ID;
            }
            break;
        case CARMAN_MODULE_TYPE_ADT:
                /*Deregister the ADT module listener*/
                if(CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_ADT].is_active == true)
                {
                    CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_ADT].is_active = false;
                    status = DAI_AMM_API_UnRegisterModuleListener(CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_ADT].client_id);
                    ATM_XERR_CHECK_RAISE(DAI_AMM_STATUS_OK == status, status, CARMAN_STATUS_ERROR);
                    CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_ADT].client_id = DAI_AMM_CLIENT_ILLEGAL_ID;
                }

                /*Deregister the TPT module listener*/
                if(CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_TPT].is_active == true)
                {
                    CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_TPT].is_active = false;
                    status = DAI_AMM_API_UnRegisterModuleListener(CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_TPT].client_id);
                    ATM_XERR_CHECK_RAISE(DAI_AMM_STATUS_OK == status, status, CARMAN_STATUS_ERROR);
                    CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_TPT].client_id = DAI_AMM_CLIENT_ILLEGAL_ID;
                }
            break;
        default:
            ATM_LOG_WARNING_1("[module=INVALID] Type:%d",module_type);
            break;
    }
    status = CARMAN_STATUS_OK;
	ATM_EXIT_POINT
    return (status);
}

void StartAllCampaignModulesAfterAborting(void)
{
    /*As of now MultipleCampaignModuleProcessingEnabled is not suported. So this handling not implemented*/
    return;
}
/* ========================================================================== *
 *                           *** LOCAL FUNCTIONS ***                          */

/*---------------------------------------------------------------------------*/
static void RunLevelRequestInitialise(void)
{
	ATM_DEBUG_DEFINE_FUNC(RunLevelRequestInitialise)
	DAI_SYSTEM_STATUS		 status;
	DAI_SYSTEM_STATUS		 tmpStatus;
	DAI_CONFIG_HANDLE  file_handle = DAI_CONFIG_HANDLE_INVALID;
	uint32_t			 maxModuleSize;
	uint8_t             loopcount = 0;

	ATM_LOG_LOW_REPORT_0("Start");

	/* read from config file */
	status = CARMAN_CONFIG_OpenFile(ATMLIB_CONFIG_FILE_NAME, &file_handle);
	ATM_XERR_CHECK_RAISE(DAI_SYSTEM_STATUS_IS_OK(status), status, ATM_STATUS_ERROR);

	status = CARMAN_CONFIG_GetIntegerValue(file_handle,
										 CARMAN_CONFIG_SECTION_NAME,
										 CARMAN_CONFIG_NUM_SESSIONS_KEYWORD,
										 &MaxNumSessions);
	if (!DAI_SYSTEM_STATUS_IS_OK(status))
	{
		ATM_LOG_ERROR_0("failed to read MAX_NUM_SESSIONS from config, use default");
		MaxNumSessions = DEFAULT_MAX_SESSIONS;
	}

	/* allocate max module memory size */
	status = CARMAN_CONFIG_GetIntegerValue(file_handle,
										 "CARMAN_MEMORY_SECTION",
										 CARMAN_CONFIG_MAX_MODULE_SIZE_KEYWORD,
										 &maxModuleSize);
	if (!DAI_SYSTEM_STATUS_IS_OK(status))
	{
		ATM_LOG_ERROR_0("failed to read MAX_MODULE_SIZE from config, using default");
		maxModuleSize = CARMAN_MAX_MODULE_MEMORY_SIZE;
	}

	/* PROMOS */
	status = CARMAN_CONFIG_GetIntegerValue(file_handle,
										  CAMPMAN_CONFIG_FILE_SECTION_NAME,
										  "MAX_PROMO_IDS",
										  &MaxPromoIds);
	if (!DAI_SYSTEM_STATUS_IS_OK(status))
	{
		ATM_LOG_ERROR_0("failed to read MAX_PROMO_IDS from config, using default ");
		MaxPromoIds = DEFAULT_MAX_PROMO_IDS;
	}

	ATM_LOG_LOW_REPORT_1("Max promo IDs:%d",MaxPromoIds);

	/*Initialise the default values to the global module info struct*/
	for(loopcount=0;loopcount<CARMAN_INTRENAL_MODULE_TYPE_MAX;loopcount++)
	{
	    CarmanScdModulesListener[loopcount].is_active = false;
	    CarmanScdModulesListener[loopcount].client_id = CARMAN_CLIENT_ILLEGAL_ID;
	    CarmanScdModulesListener[loopcount].is_module_requested = false;
	    memset_s(&CarmanScdModulesListener[loopcount].scd_module_data, sizeof(DAI_AMM_MODULE_INFO), 0, sizeof(DAI_AMM_MODULE_INFO));
        CarmanScdModulesListener[loopcount].scd_module_data.module_version = CARMAN_MODULE_VERSION_INVALID;
	}
	ATM_EXIT_POINT
	if (file_handle != DAI_CONFIG_HANDLE_INVALID)
	{
	    tmpStatus = CARMAN_CONFIG_CloseFile(file_handle);
	    ATM_XERR_GO(DAI_SYSTEM_STATUS_IS_OK(tmpStatus));
	}
}

/*---------------------------------------------------------------------------*/
/** @brief Term this Module. This function will release all resource allocated by
			this Module (handles to the MHC carousel)
    @return None
*/
static void RunLevelRequestShutdown(void)
/*---------------------------------------------------------------------------*/
{
    ATM_DEBUG_DEFINE_FUNC(RunLevelRequestShutdown)

    ATM_LOG_LOW_REPORT_0("Start");

    return;
}

/************************************************************************
 * @brief Get module name string
 * @param[in] module_type  Type of scd module
 *
 * @retval None
 *
 ************************************************************************/
static char* GetModuleNameStr(_in_ E_DAI_AMM_CLIENT_MODULE_TYPE module_type)
{
    char *module_name = NULL;

    switch(module_type)
    {
        case CARMAN_CLIENT_MODULE_TYPE_ADT:
            module_name = "ADT";
            break;

        case CARMAN_CLIENT_MODULE_TYPE_TPT:
            module_name = "TPT";
            break;

        case CARMAN_CLIENT_MODULE_TYPE_CMP:
            module_name = "CMP";
            break;

        default:
            module_name = "INVALID";
            break;
    }

    return module_name;
}

/************************************************************************
 * @brief Pass ADT & CMP payload to carman_mgr
 *
 * @param[in] module_type  ADT /CMP
 * @param[in] length  Length of the payload
 * @param[in] data  payload data
 *
 * @retval None
 *
 ************************************************************************/
static DAI_SYSTEM_STATUS ProcessModule(CARMAN_MODULE_TYPE module_type, uint32_t length, uint8_t *data)
{
    ATM_DEBUG_DEFINE_FUNC(ProcessModule)
    DAI_SYSTEM_STATUS status = CARMAN_STATUS_OK;

    ATM_LOG_MIL_3("[module=%s] len=%d, data=%u", GET_MODULE_TYPE_STR(module_type), length, data);

    ATM_XERR_GO_STR((NULL != data),"Module data is NULL", CARMAN_STATUS_ERROR);

    status = CARMAN_NewModule(module_type, length, data);
    ATM_XERR_CHECK_RAISE((CARMAN_STATUS_OK == status), status, CARMAN_STATUS_ERROR);

    moduleDataProcessingState = E_CARMAN_MODULE_DATA_PROCESSING_INPROGRESS;

    ATM_EXIT_POINT
    return status;
}

/************************************************************************
 * @brief check any new version of module availability and process
 * @param[in] none
 *
 * @retval none
 *
 ************************************************************************/
static void CheckModuleAvailabilityAndProcess(void)
{
    ATM_DEBUG_DEFINE_FUNC(CheckModuleAvailabilityAndProcess)
    CARMAN_MODULE_TYPE module_type = CARMAN_INTRENAL_MODULE_TYPE_INVALID;
    uint8_t loopcount = 0;
    DAI_SYSTEM_STATUS status = CARMAN_STATUS_OK;

    for(loopcount=0;loopcount<CARMAN_INTRENAL_MODULE_TYPE_MAX;loopcount++)
	{
        if((moduleDataProcessingState == E_CARMAN_MODULE_DATA_PROCESSING_IDLE) && \
            (CarmanScdModulesListener[loopcount].is_version_updated == true))
        {
            CarmanScdModulesListener[loopcount].is_version_updated = false;
            switch(loopcount)
            {
                case CARMAN_INTRENAL_MODULE_TYPE_CMP:
                    module_type = CARMAN_MODULE_TYPE_CAMPAIGN;
                    break;
                case CARMAN_INTRENAL_MODULE_TYPE_ADT:
                    module_type = CARMAN_MODULE_TYPE_ADT;
                    break;
                case CARMAN_INTRENAL_MODULE_TYPE_TPT:
                    module_type = CARMAN_MODULE_TYPE_TPT;
                    break;
                default:
                    ATM_LOG_WARNING_1("[module=INVALID] Type:%d", loopcount);
                    break;
            }
            ATM_LOG_MIL_1("[module=%s][REQ] and [PROCESS]",GET_MODULE_TYPE_STR(module_type));
            status = RequestAndProcessModule(module_type);
            ATM_XDEBUG_CHECK_P(status, CARMAN_STATUS_OK);
            break;
        }
    }
}
/************************************************************************
 * @brief Check new version update of the modules
 * @param[in] module_info  CMP module info
 *
 * @retval none
 *
 ************************************************************************/
static void CheckModulesForNewVersionUpdates(_in_ DAI_AMM_MODULE_INFO *module_info)
{
    ATM_DEBUG_DEFINE_FUNC(CheckModulesForNewVersionUpdates)

    E_CARMAN_INTRENAL_MODULE_TYPE internal_module_type = getCarmanInternalModuleType(module_info->module_type);

    ATM_LOG_LOW_REPORT_4("[module=%s] State:%d, old:%d, New:%d",GetModuleNameStr(module_info->module_type),
                                                                moduleDataProcessingState,
                                                                CarmanScdModulesListener[internal_module_type].scd_module_data.module_version,
                                                                module_info->module_version);
    if((moduleDataProcessingState != E_CARMAN_MODULE_DATA_PROCESSING_IDLE) && \

        (CarmanScdModulesListener[internal_module_type].scd_module_data.module_version != module_info->module_version))
    {
        ATM_LOG_MIL_3("[module=%s][RECV] new-ver:%d, state:%d, Waiting to process...",
            GetModuleNameStr(module_info->module_type),module_info->module_version,moduleDataProcessingState);
        CarmanScdModulesListener[internal_module_type].is_version_updated = true;
    }
}

/************************************************************************
 * @brief  get internal module type by using AMM module type
 * @param[in] module_type AMM module type
 *
 * @retval E_CARMAN_INTRENAL_MODULE_TYPE
 *
 ************************************************************************/
static E_CARMAN_INTRENAL_MODULE_TYPE getCarmanInternalModuleType(E_DAI_AMM_CLIENT_MODULE_TYPE module_type)
{
    ATM_DEBUG_DEFINE_FUNC(getCarmanInternalModuleType)

    E_CARMAN_INTRENAL_MODULE_TYPE internal_module_type = CARMAN_INTRENAL_MODULE_TYPE_INVALID;

    switch(module_type)
    {
        case CARMAN_CLIENT_MODULE_TYPE_ADT:
            internal_module_type = CARMAN_INTRENAL_MODULE_TYPE_ADT;
            break;
        case CARMAN_CLIENT_MODULE_TYPE_TPT:
            internal_module_type = CARMAN_INTRENAL_MODULE_TYPE_TPT;
            break;
        case CARMAN_CLIENT_MODULE_TYPE_CMP:
            internal_module_type = CARMAN_INTRENAL_MODULE_TYPE_CMP;
            break;
        default:
            ATM_LOG_WARNING_1("[module=%s]",GetModuleNameStr(module_type));
            break;
    }
    return internal_module_type;
}

/************************************************************************
 * @brief  check module version same or not
 * @param[in] module_info  CMP module info
 *
 * @retval true/false
 *
 ************************************************************************/
static bool IsModuleVersionDuplicate(_in_ DAI_AMM_MODULE_INFO module_info)
{
    ATM_DEBUG_DEFINE_FUNC(IsModuleVersionDuplicate)

    bool isSameVersion = false;
    E_CARMAN_INTRENAL_MODULE_TYPE internal_module_type = getCarmanInternalModuleType(module_info.module_type);

    if(CarmanScdModulesListener[internal_module_type].scd_module_data.module_version == module_info.module_version)
    {
        isSameVersion = true;
    }
    ATM_LOG_LOW_REPORT_4("[module=%s] duplicate=%s, old=%d, new=%d",GetModuleNameStr(module_info.module_type),
                                                (isSameVersion)?"True":"False",
                                                CarmanScdModulesListener[internal_module_type].scd_module_data.module_version,
                                                module_info.module_version);
    return isSameVersion;
}

/************************************************************************
 * @brief Handle the CMP module data recived from AMM. Take a copy of module info and start to
 *     process the CMP module data
 * @param[in] module_info  CMP module info
 * @param[in] client_id_usertag  Client ID of modules
 *
 * @retval None
 *
 ************************************************************************/
static DAI_SYSTEM_STATUS HandleCMPModuleData(_in_ DAI_AMM_MODULE_INFO *module_info)
{
    ATM_DEBUG_DEFINE_FUNC(HandleCMPModuleData)
    CARMAN_MEM_API_MemoryPoolHandle* CARMAN_MemPool = NULL;
    DAI_AMM_MODULE_INFO *cmp_module_data = NULL;
    DAI_SYSTEM_STATUS status = CARMAN_STATUS_OK;
    errno_t rc;

    /*Take a copy of CMP module data*/
    cmp_module_data = &CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_CMP].scd_module_data;
    ATM_XERR_CHECK_RAISE((cmp_module_data != NULL), status, CARMAN_STATUS_ERROR);

    ATM_LOG_LOW_REPORT_2("[module=CMP] old:%d, new:%d",cmp_module_data->module_version,module_info->module_version);

    if((cmp_module_data->module_version != module_info->module_version) ||\
        (CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_CMP].is_module_requested == true))
    {
        /*Before going to parse the cmp module reinitialize the number of campaign modules*/
        NumberOfCampaignModules = 0;

        if(module_info->module_size > 0)
        {
            status = ATMLIB_OS_WL_GetMemPool(E_ATMLIB_COMP_ID_CARMAN, &CARMAN_MemPool);
            ATM_XERR_CHECK_RAISE((ATM_STATUS_OK == status), status, CARMAN_STATUS_ERROR);

            /*Copy the cmp module to local*/
            cmp_module_data->module_type = module_info->module_type;
            cmp_module_data->module_size = module_info->module_size;

            ATM_XERR_CHECK_RAISE((module_info->module_data != NULL), status, CARMAN_STATUS_ERROR);

            cmp_module_data->module_data = (uint8_t *)CARMAN_MEM_API_AllocStaticP(CARMAN_MemPool,cmp_module_data->module_size);
            ATM_XERR_GO_STR((NULL != cmp_module_data->module_data),"MEMORY ALLOCATION FALIED", CARMAN_STATUS_ERROR);

            rc = memcpy_s(cmp_module_data->module_data,cmp_module_data->module_size,module_info->module_data,cmp_module_data->module_size);
            ATM_XERR_CHECK_RAISE((rc == EOK), status, CARMAN_STATUS_ERROR);

            if(CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_CMP].is_module_requested == true)
            {
                status = DAI_AMM_API_ReleaseModuleInfo(CARMAN_CLIENT_MODULE_TYPE_CMP);
                ATM_XERR_CHECK_RAISE((status ==  DAI_AMM_STATUS_OK), status, CARMAN_STATUS_ERROR);
                CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_CMP].is_module_requested = false;
            }

            /*Increase the moudle count*/
            Campaign_module_ver_num[NumberOfCampaignModules] = module_info->module_version;
            NumberOfCampaignModules++;

            /*Start to process the cmp module*/
            status = ProcessModule(CARMAN_MODULE_TYPE_CAMPAIGN,cmp_module_data->module_size,cmp_module_data->module_data);
            ATM_XERR_CHECK_RAISE((status ==  CARMAN_STATUS_OK), status, CARMAN_STATUS_ERROR);
            cmp_module_data->module_version = module_info->module_version;
        }
        else
        {
            ATM_LOG_WARNING_1("[module=CMP] size is less than Zero ver:%d ",module_info->module_version);
            status = CARMAN_STATUS_INVALID_PARAMS;
        }
    }
    else
    {
        ATM_LOG_MIL_2("[module=CMP][SKIP] duplicate version, new:%d, old:%d",module_info->module_version,cmp_module_data->module_version);
        status = CARMAN_STATUS_INVALID_PARAMS;
    }
    ATM_EXIT_POINT
    if(CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_CMP].is_module_requested == true)
    {
        status = DAI_AMM_API_ReleaseModuleInfo(CARMAN_CLIENT_MODULE_TYPE_CMP);
        ATM_XDEBUG_CHECK_P(status, DAI_AMM_STATUS_OK);
        CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_CMP].is_module_requested = false;
    }
    return status;
}

/************************************************************************
 * @brief Handle the ADT  module data recived from AMM. Take a copy of module info and start to
 *     process the ADT module data
 * @param[in] module_info  ADT module info
 * @param[in] client_id_usertag  Client ID of modules
 *
 * @retval None
 *
 ************************************************************************/
static DAI_SYSTEM_STATUS HandleADTModuleData(_in_ DAI_AMM_MODULE_INFO *module_info)
{
    ATM_DEBUG_DEFINE_FUNC(HandleADTModuleData)
    CARMAN_MEM_API_MemoryPoolHandle* CARMAN_MemPool = NULL;
    DAI_SYSTEM_STATUS status = CARMAN_STATUS_OK;
    DAI_AMM_MODULE_INFO *adt_module_data = NULL;
    DAI_AMM_MODULE_INFO *tpt_module_info = NULL;
    uint32_t adt_tpt_module_size = 0;
    errno_t rc;

    adt_module_data = &CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_ADT].scd_module_data;
    ATM_XERR_CHECK_RAISE((adt_module_data != NULL), status, CARMAN_STATUS_ERROR);

    ATM_LOG_LOW_REPORT_2("[module=ADT] version old:%d, new:%d",adt_module_data->module_version,module_info->module_version);

    if((adt_module_data->module_version != module_info->module_version) ||\
        (CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_ADT].is_module_requested == true))
    {
        if(module_info->module_size > 0)
        {
            /*Copying ADT module data*/
            adt_module_data->module_type = module_info->module_type;
            adt_module_data->module_size = module_info->module_size;

            status = DAI_AMM_API_RequestModuleInfo(CARMAN_CLIENT_MODULE_TYPE_TPT,&tpt_module_info);
            if((DAI_AMM_STATUS_OK == status) && (tpt_module_info != NULL) && (tpt_module_info->module_size > 0))
            {
                CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_TPT].is_module_requested =true;

                status = ATMLIB_OS_WL_GetMemPool(E_ATMLIB_COMP_ID_CARMAN, &CARMAN_MemPool);
                ATM_XERR_CHECK_RAISE((ATM_STATUS_OK == status), status, CARMAN_STATUS_ERROR);

                /*Calculte the ADT & TPT module size*/
                adt_tpt_module_size = adt_module_data->module_size + tpt_module_info->module_size;

                ATM_LOG_MIL_3("[module=ADT] ADT len:%d, TPT len:%d, ADT&TPT len:%d]",adt_module_data->module_size,tpt_module_info->module_size,adt_tpt_module_size);
                ATM_LOG_MIL_2("[module=ADT] ADT ver:%d, TPT ver:%d",module_info->module_version,tpt_module_info->module_version);

                ATM_XERR_CHECK_RAISE((module_info->module_data != NULL), status, CARMAN_STATUS_ERROR);

                /*Allocate memory with ADT & TPT Module size*/
                adt_module_data->module_data = (uint8_t *)CARMAN_MEM_API_AllocStaticP(CARMAN_MemPool,adt_tpt_module_size);
                ATM_XERR_GO_STR((NULL != adt_module_data->module_data),"MEMORY ALLOCATION FALIED", CARMAN_STATUS_ERROR);

                /*Copy ADT module data*/
                rc = memcpy_s(adt_module_data->module_data,adt_module_data->module_size, module_info->module_data,adt_module_data->module_size);
                ATM_XERR_CHECK_RAISE((rc == EOK), status, CARMAN_STATUS_ERROR);

                ATM_XERR_CHECK_RAISE((tpt_module_info->module_data != NULL), status, CARMAN_STATUS_ERROR);

                /*Copy TPT module data*/
                rc = memcpy_s((adt_module_data->module_data+adt_module_data->module_size),tpt_module_info->module_size,tpt_module_info->module_data,tpt_module_info->module_size);
                ATM_XERR_CHECK_RAISE((rc == EOK), status, CARMAN_STATUS_ERROR);

                if(CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_ADT].is_module_requested == true)
                {
                    status = DAI_AMM_API_ReleaseModuleInfo(CARMAN_CLIENT_MODULE_TYPE_ADT);
                    ATM_XERR_CHECK_RAISE((status == DAI_AMM_STATUS_OK), status, CARMAN_STATUS_ERROR);
                    CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_ADT].is_module_requested = false;
                }

                if(CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_TPT].is_module_requested == true)
                {
                    status = DAI_AMM_API_ReleaseModuleInfo(CARMAN_CLIENT_MODULE_TYPE_TPT);
                    ATM_XERR_CHECK_RAISE((status == DAI_AMM_STATUS_OK), status, CARMAN_STATUS_ERROR);
                    CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_TPT].is_module_requested = false;
                }

                /*Start to process the ADT & TPT module*/
                status = ProcessModule(CARMAN_MODULE_TYPE_ADT,adt_tpt_module_size,adt_module_data->module_data);
                ATM_XERR_CHECK_RAISE((status == CARMAN_STATUS_OK), status, CARMAN_STATUS_ERROR);
                adt_module_data->module_version = module_info->module_version;
                CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_TPT].scd_module_data.module_version = tpt_module_info->module_version;
            }
            else
            {
                ATM_LOG_WARNING_0("[module=TPT] NULL or size is less than Zero");
                status = CARMAN_STATUS_INVALID_PARAMS;
            }
        }
        else
        {
            ATM_LOG_WARNING_1("[module=ADT] size is less than Zero ver:%d ",module_info->module_version);
            status = CARMAN_STATUS_INVALID_PARAMS;
        }
    }
    else
    {
        ATM_LOG_MIL_2("[module=ADT][SKIP] duplicate ver.old:%d, new:%d",adt_module_data->module_version,module_info->module_version);
        status = CARMAN_STATUS_INVALID_PARAMS;
    }

    ATM_EXIT_POINT
    if(CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_ADT].is_module_requested == true)
    {
        status = DAI_AMM_API_ReleaseModuleInfo(CARMAN_CLIENT_MODULE_TYPE_ADT);
        ATM_XDEBUG_CHECK_P(status, DAI_AMM_STATUS_OK);
        CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_ADT].is_module_requested = false;
    }

    if(CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_TPT].is_module_requested == true)
    {
        status = DAI_AMM_API_ReleaseModuleInfo(CARMAN_CLIENT_MODULE_TYPE_TPT);
        ATM_XDEBUG_CHECK_P(status, DAI_AMM_STATUS_OK);
        CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_TPT].is_module_requested = false;
    }

    return status;
}

/************************************************************************
 * @brief Handle the TPT module data recived from AMM. Take a copy of module info and start to
 *     process the TPT module data
 * @param[in] module_info  TPT module info
 * @param[in] client_id_usertag  Client ID of modules
 *
 * @retval None
 *
 ************************************************************************/
static DAI_SYSTEM_STATUS HandleTPTModuleData(_in_ DAI_AMM_MODULE_INFO* module_info)
{
    ATM_DEBUG_DEFINE_FUNC(HandleTPTModuleData)
    CARMAN_MEM_API_MemoryPoolHandle* CARMAN_MemPool = NULL;
    DAI_SYSTEM_STATUS status = CARMAN_STATUS_OK;
    DAI_AMM_MODULE_INFO *tpt_module_data = NULL;
    DAI_AMM_MODULE_INFO *adt_module_info = NULL;
    uint32_t adt_tpt_module_size = 0;
    errno_t rc;

    tpt_module_data = &CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_TPT].scd_module_data;
    ATM_XERR_CHECK_RAISE((tpt_module_data != NULL), status, CARMAN_STATUS_ERROR);

    ATM_LOG_LOW_REPORT_2("[module=TPT] version old:%d, new:%d",tpt_module_data->module_version,module_info->module_version);

    if((tpt_module_data->module_version != module_info->module_version) ||\
        (CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_TPT].is_module_requested == true))
    {
        if(module_info->module_size > 0)
        {
            /*Copying TPT module data*/
            tpt_module_data->module_type = module_info->module_type;
            tpt_module_data->module_size = module_info->module_size;

            status = DAI_AMM_API_RequestModuleInfo(CARMAN_CLIENT_MODULE_TYPE_ADT,&adt_module_info);
            if((DAI_AMM_STATUS_OK == status) && (adt_module_info != NULL) && (adt_module_info->module_size > 0))
            {
                CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_ADT].is_module_requested = true;

                status = ATMLIB_OS_WL_GetMemPool(E_ATMLIB_COMP_ID_CARMAN, &CARMAN_MemPool);
                ATM_XERR_CHECK_RAISE((ATM_STATUS_OK == status), status, CARMAN_STATUS_ERROR);

                /*Calculte the ADT & TPT module size*/
                adt_tpt_module_size = tpt_module_data->module_size + adt_module_info->module_size;

                ATM_LOG_MIL_3("[module=TPT] ADT len:%d, TPT len:%d, ADT&TPT len:%d",adt_module_info->module_size,tpt_module_data->module_size,adt_tpt_module_size);
                ATM_LOG_MIL_2("[module=TPT] ADT ver:%d, TPT ver:%d",adt_module_info->module_version,module_info->module_version);

                ATM_XERR_CHECK_RAISE((adt_module_info->module_data != NULL), status, CARMAN_STATUS_ERROR);

                /*Allocate memory with ADT & TPT Module size*/
                tpt_module_data->module_data = (uint8_t *)CARMAN_MEM_API_AllocStaticP(CARMAN_MemPool,adt_tpt_module_size);
                ATM_XERR_GO_STR((NULL != tpt_module_data->module_data),"MEMORY ALLOCATION FALIED", CARMAN_STATUS_ERROR);

                /*Copy ADT module data*/
                rc = memcpy_s(tpt_module_data->module_data,adt_module_info->module_size, adt_module_info->module_data,adt_module_info->module_size);
                ATM_XERR_CHECK_RAISE((rc == EOK), status, CARMAN_STATUS_ERROR);

                ATM_XERR_CHECK_RAISE((module_info->module_data != NULL), status, CARMAN_STATUS_ERROR);

                /*Copy TPT module data*/
                rc = memcpy_s(((tpt_module_data->module_data)+(adt_module_info->module_size)),tpt_module_data->module_size,module_info->module_data,module_info->module_size);
                ATM_XERR_CHECK_RAISE((rc == EOK), status, CARMAN_STATUS_ERROR);

                if(CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_ADT].is_module_requested == true)
                {
                    status = DAI_AMM_API_ReleaseModuleInfo(CARMAN_CLIENT_MODULE_TYPE_ADT);
                    ATM_XERR_CHECK_RAISE((status == DAI_AMM_STATUS_OK), status, CARMAN_STATUS_ERROR);
                    CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_ADT].is_module_requested = false;
                }

                if(CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_TPT].is_module_requested == true)
                {
                    status = DAI_AMM_API_ReleaseModuleInfo(CARMAN_CLIENT_MODULE_TYPE_TPT);
                    ATM_XERR_CHECK_RAISE((status == DAI_AMM_STATUS_OK), status, CARMAN_STATUS_ERROR);
                    CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_TPT].is_module_requested = false;
                }

                /*Start to process the ADT & TPT module*/
                status = ProcessModule(CARMAN_MODULE_TYPE_ADT,adt_tpt_module_size,tpt_module_data->module_data);
                ATM_XERR_CHECK_RAISE((status == CARMAN_STATUS_OK), status, CARMAN_STATUS_ERROR);
                tpt_module_data->module_version = module_info->module_version;
                CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_ADT].scd_module_data.module_version = adt_module_info->module_version;
            }
            else
            {
                ATM_LOG_WARNING_0("[module=ADT]  NULL or size is less than Zero");
                status = CARMAN_STATUS_INVALID_PARAMS;
            }
        }
        else
        {
            ATM_LOG_WARNING_1("[module=TPT] size is less than Zero ver:%d ",module_info->module_version);
            status = CARMAN_STATUS_INVALID_PARAMS;
        }
    }
    else
    {
        ATM_LOG_MIL_2("[module=TPT][SKIP] duplicate version old:%d, new:%d",tpt_module_data->module_version,module_info->module_version);
        status = CARMAN_STATUS_INVALID_PARAMS;
    }
    ATM_EXIT_POINT
    if(CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_ADT].is_module_requested == true)
    {
        status = DAI_AMM_API_ReleaseModuleInfo(CARMAN_CLIENT_MODULE_TYPE_ADT);
        ATM_XDEBUG_CHECK_P(status, DAI_AMM_STATUS_OK);
        CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_ADT].is_module_requested = false;
    }

    if(CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_TPT].is_module_requested == true)
    {
        status = DAI_AMM_API_ReleaseModuleInfo(CARMAN_CLIENT_MODULE_TYPE_TPT);
        ATM_XDEBUG_CHECK_P(status, DAI_AMM_STATUS_OK);
        CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_TPT].is_module_requested = false;
    }
    return status;
}
/************************************************************************
 * @brief request the module info from AMM process it again, whenever required
 * @param[in] module_type - ADT/TPT/CMP
 *
 * @retval DAI_SYSTEM_STATUS - CARMAN_STATUS_OK /CARMAN_STATUS_ERROR
 *
 ************************************************************************/
static DAI_SYSTEM_STATUS RequestAndProcessModule(CARMAN_MODULE_TYPE module_type)
{
    ATM_DEBUG_DEFINE_FUNC(CARMAN_ML_ReOpenModule)
    DAI_AMM_MODULE_INFO *request_module_info = NULL;
    ATMLIB_MSG msg_info = {0};
    DAI_SYSTEM_STATUS status = CARMAN_STATUS_OK;
    DAI_SYSTEM_STATUS amm_status = DAI_AMM_STATUS_OK;
    bool check_module_availability_flag = false;

    moduleDataProcessingState = E_CARMAN_MODULE_DATA_PROCESSING_STARTED;

    switch(module_type)
    {
        case CARMAN_MODULE_TYPE_CAMPAIGN:
            if(CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_CMP].is_active == true)
            {
                amm_status = DAI_AMM_API_RequestModuleInfo(CARMAN_CLIENT_MODULE_TYPE_CMP,&request_module_info);
                if(DAI_AMM_STATUS_OK == amm_status)
                {
                    ATM_XERR_CHECK_RAISE((request_module_info != NULL), status, CARMAN_STATUS_ERROR);
                    status = HandleCMPModuleData(request_module_info);
                }
                else
                {
                    ATM_LOG_WARNING_1("Request CMP module info failed [status:%d]",status);
                    check_module_availability_flag = true;
                }
            }
            break;
        case CARMAN_MODULE_TYPE_ADT:
            if(CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_ADT].is_active == true)
            {
                amm_status = DAI_AMM_API_RequestModuleInfo(CARMAN_CLIENT_MODULE_TYPE_ADT,&request_module_info);
                if(DAI_AMM_STATUS_OK == amm_status)
                {
                    ATM_XERR_CHECK_RAISE((request_module_info != NULL), status, CARMAN_STATUS_ERROR);
                    status = HandleADTModuleData(request_module_info);
                }
                else
                {
                    ATM_LOG_WARNING_1("Request ADT module info failed [status:%d]",status);
                    check_module_availability_flag = true;
                }
            }
            break;
        case CARMAN_MODULE_TYPE_TPT:
            if(CarmanScdModulesListener[CARMAN_INTRENAL_MODULE_TYPE_TPT].is_active == true)
            {
                amm_status = DAI_AMM_API_RequestModuleInfo(CARMAN_CLIENT_MODULE_TYPE_TPT,&request_module_info);
                if(DAI_AMM_STATUS_OK == amm_status)
                {
                    ATM_XERR_CHECK_RAISE((request_module_info != NULL), status, CARMAN_STATUS_ERROR);
                    status = HandleTPTModuleData(request_module_info);
                }
                else
                {
                    ATM_LOG_WARNING_1("Request TPTT module info failed [status:%d]",status);
                    check_module_availability_flag = true;
                }
            }
            break;
        default:
            ATM_LOG_WARNING_1("[module=INVALID] type:%d",module_type);
            break;
    }

    ATM_EXIT_POINT

    if((status != CARMAN_STATUS_OK) || (check_module_availability_flag == true))
    {
        moduleDataProcessingState = E_CARMAN_MODULE_DATA_PROCESSING_IDLE;

        msg_info.msg_class = E_CARMAN_MSG_CLASS_SCD_LISTENER;
        msg_info.type = E_CARMAN_ML_MSG_TYPE_SCD_MODULE_CHECK_AVAILABILITY;
        (void)ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_CARMAN, &msg_info);
    }

    return status;
}

/************************************************************************
 * @brief Listener for ADT,TPT & CMP module monitering. AMM will trigger this callback, whenever
 *     receive the new version of modules.
 * @param[in] module_info  ADT /TPT/CMP module info
 * @param[in] client_id_usertag  Client ID of modules
 *
 * @retval None
 *
 ************************************************************************/
static void CARMAN_SCD_ModuleListener(_in_ const DAI_AMM_MODULE_INFO module_info, _in_ DAI_AMM_API_TAG client_id_usertag)
{
    ATM_DEBUG_DEFINE_FUNC(CARMAN_SCD_ModuleListener)

    ATMLIB_MSG msg;
    DAI_SYSTEM_STATUS status = CARMAN_STATUS_OK;
    DAI_AMM_MODULE_INFO *scd_module_data = NULL;
    CARMAN_MEM_API_MemoryPoolHandle* CARMAN_MemPool = NULL;
    errno_t rc;

    ATM_LOG_MIL_5("[module=%s][OPEN] ver:%d, len=%d, data=%u, user_tag:%d", GetModuleNameStr(module_info.module_type),
                                                                     module_info.module_version,
                                                                     module_info.module_size,
                                                                     module_info.module_data,
                                                                     client_id_usertag);
    if(IsModuleVersionDuplicate(module_info) == false)
    {
        status = ATMLIB_OS_WL_GetMemPool(E_ATMLIB_COMP_ID_CARMAN, &CARMAN_MemPool);
        ATM_XERR_CHECK_RAISE((ATM_STATUS_OK == status), status, CARMAN_STATUS_ERROR);

        scd_module_data = (DAI_AMM_MODULE_INFO *)CARMAN_MEM_API_AllocStaticP(CARMAN_MemPool,sizeof(DAI_AMM_MODULE_INFO));
        ATM_XERR_GO_STR((NULL != scd_module_data),"MEMORY ALLOCATION FALIED", CARMAN_STATUS_ERROR);

        rc = memcpy_s(scd_module_data,sizeof(DAI_AMM_MODULE_INFO),&module_info,sizeof(DAI_AMM_MODULE_INFO));
        ATM_XERR_GO(rc == EOK);

        ATM_XJMP_GO(module_info.module_data != NULL);

        scd_module_data->module_data = (uint8_t*)CARMAN_MEM_API_AllocStaticP(CARMAN_MemPool, scd_module_data->module_size);
        ATM_XERR_GO_STR((NULL != scd_module_data->module_data),"MEMORY ALLOCATION FALIED", CARMAN_STATUS_ERROR);

        rc = memcpy_s(scd_module_data->module_data,scd_module_data->module_size,module_info.module_data,scd_module_data->module_size);
        ATM_XERR_GO(rc == EOK);

        msg.msg_class = E_CARMAN_MSG_CLASS_SCD_LISTENER;
        msg.type = E_CARMAN_ML_MSG_TYPE_SCD_MODULE_ARRIVED;
        msg.info.l[0] = client_id_usertag;
        msg.info.vfp[1] = (void *)scd_module_data;
        (void)ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_CARMAN, &msg);
    }
    else
    {
        ATM_LOG_MIL_2("[module=%s][SKIP] duplicate version ver:%d",GetModuleNameStr(module_info.module_type),module_info.module_version);
    }
    ATM_EXIT_POINT
    return;
}
