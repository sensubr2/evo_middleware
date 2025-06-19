/******************************************************************************
*  Copyright (c) 2020  : SYNAMEDIA                                            *
*                                                                             *
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L                      *
*                                                                             *
*  The copyright of this document is vested in SYNAMEDIA Ltd. without         *
*  whose prior written permission its contents must not be published,adapted  *
*  or reproduced in any form or disclosed or issued to any third party.       *
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  DAI Ad substitution module                          *
*  File Name           :  adssubst.c                                          *
*  Author              :  Ravi V                                              *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This module contains information of Dynamic Ads     *
                          substitution operations                             *
*                                                                             *
*                                                                             *
*******************************************************************************/

/* ANSI includes */
#include <string.h> /* for memcpy */
#include <stdio.h> /*For snprintf */
#include <stdint.h>

/* System common headers */
#include "xtv1_037.h"

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"
#include "apitype.h"
#include "apievent.h"
#include "apixdbg.h"
#include "apigui.h"
#include "apierror.h"
#include "apidev.h"
#include "apiinit.h"
#include "tv_core.h"
#include "appbase.h"
#include "apiofs.h"
#include "apiprov.h"
#include "api_ffs.h"

#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
#include "streamstate.h"
#endif

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "storage.h"

/*For Logger*/
#include "applog.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"

#include "adssubst.h"

#ifdef IRIS_CLIENT_PLUGIN_ARCH
#include "iris-impl-api.h"
#else
#include "dai-sdk-api.h"
#endif

#ifdef FEATURE_EMS_TEST_FRAME_WORK
#include "ems_common.h"
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

/* Logger Macro*/
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)   EPGE_ADSUBST_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

static BOOLEAN f_is_ad_substitution_running = FALSE;
static NotifyAdsSubstStatusCallBack f_notifyAdsSubstitutionHandler = NULL;

/******************************************************************************
 * Function:      ADSUBST_EventHandler()
 * Inputs:        event, payload
 * Ouputs:        None
 * Returns:       Status
 * Description:   Notifies the Ad substitution status
 ******************************************************************************/
STATUS ADSUBST_EventHandler(_in_ ULONG event, _in_ void *payload)
{
    STATUS status = OK;
    PL_DAI_ADS_SUBST_STATUS* pl_ads_subst_status = payload;

    EPGE_ENTRY_DBG(("ADSUBST_EventHandler"));

    switch (event)
    {
        case EV_DAI_ADS_SUBST_TRANSITION_STATUS:
            pl_ads_subst_status = (PL_DAI_ADS_SUBST_STATUS *) payload;
            if(pl_ads_subst_status != NULL)
            {
                EPGE_DBG(("ADSUBST_EventHandler: EV_DAI_ADS_SUBST_TRANSITION_STATUS subst_status [%d]", pl_ads_subst_status->subst_status));
                if(pl_ads_subst_status->subst_status == DAI_ADS_LIVE_TO_SUBST_TRANSITION)
                {
                    f_is_ad_substitution_running = TRUE;
                }
                else if(pl_ads_subst_status->subst_status == DAI_ADS_SUBST_TO_LIVE_TRANSITION)
                {
                    f_is_ad_substitution_running = FALSE;
                }
#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
                if(pl_ads_subst_status->subst_status == DAI_ADS_LIVE_TO_SUBST_TRANSITION || pl_ads_subst_status->subst_status == DAI_ADS_SUBST_TO_LIVE_TRANSITION)
                {
                    STREAMSTATE_NotifyLinearAdStatus(pl_ads_subst_status->xconn, f_is_ad_substitution_running);
                }
#endif
                if(f_notifyAdsSubstitutionHandler != NULL)
                {
                    f_notifyAdsSubstitutionHandler(pl_ads_subst_status->subst_status);
                }
            }
            break;
        default:
            break;
    }
    EPGE_EXIT_DBG(("ADSUBST_EventHandler"));
    return status;
}

/******************************************************************************
Function    :   ENGAPIRegisterAdsSubstStatusHandler

Description :   Gets the function pointer to be registered as Ads substitution status event.

Parameters  :   IN   NotifyAdsSubstStatusCallBack subst_status
                     : callback function for Ads substitution status event.
Returns     :
                Nothing
******************************************************************************/
void ENGAPIRegisterAdsSubstStatusHandler(
    _in_ NotifyAdsSubstStatusCallBack substStatusHandler)
{
    f_notifyAdsSubstitutionHandler = substStatusHandler;
}

/******************************************************************************
Function    :   ENGAPIIsAdsSubstitutionRunning

Description :   Returns substitution is running status.

Parameters  :   Nothing
Returns     :
                TRUE if ad substitution is running FALSE otherwise
******************************************************************************/
BOOLEAN ENGAPIIsAdsSubstitutionRunning(void)
{
    return f_is_ad_substitution_running;
}

/******************************************************************************
Function    :   ENGNotifyNonSkippableAdsPopupVisibility

Description :   Gets Notification from EPG regarding NonSkippableAdsPopup Status.

Parameters  :   IN visibility
Returns     :   Nothing
******************************************************************************/

void ENGNotifyNonSkippableAdsPopupVisibility(BOOLEAN visibility)
{
#ifdef FEATURE_EMS_TEST_FRAME_WORK
    EMS_SRV_MSG ems_msg={0};

    if(EMS_RunLevelState_IsRunning())
    {
        ems_msg.msg_class = E_EMS_SRV_CLASS_EPG_POPUP_MONITOR;
        ems_msg.info.ch_monitor_info.type = EMS_SRV_EPG_POPUP_TYPE_NON_SKIPPABLE_ADS;
        ems_msg.info.ch_monitor_info.action = (visibility ? EMS_SRV_EPG_POPUP_ACTION_LAUNCHED : EMS_SRV_EPG_POPUP_ACTION_DESTROYED);
        EMS_MONITOR_SendMessage(&ems_msg);
    }
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

    EPGE_DBG(("NON_SKIPPABLE_ADS popup Visibity %d",visibility));
}

/******************************************************************************
Function    :   ADSUBST_GetDiagnosticsInfo

Description :   Gets the Diagnostics info related to ads substitution

Parameters  :   diag_info_type - Type of diagnostic info required
                buffer_len - Size of buffer provided for getting the diagnostic data
                diag_buffer - Buffer pointer to store the Diagnostics data

Returns     :   OK - If Successful
                NOT_OK - in case of any errors

******************************************************************************/
STATUS ADSUBST_GetDiagnosticsInfo(_in_ DAI_SDK_DIAGNOSTICS_TYPE diag_info_type,
                                  _in_ USHORT buffer_len,
                                  _out_ UBYTE *diag_buffer)
{
    STATUS status = OK;
#ifdef IRIS_CLIENT_PLUGIN_ARCH
    IRIS_IMPL_STATUS impl_stat = IRIS_IMPL_STATUS_FAILED;
#else
    DAI_SDK_STATUS sdk_status = DAI_SDK_STATUS_OK;
#endif

    EPGE_ENTRY_DBG(("ADSUBST_GetDiagnosticsInfo"));
    if((diag_info_type >= DAI_SDK_DIAGNOSTICS_TYPE_LAST) || (diag_info_type < DAI_SDK_DIAGNOSTICS_TYPE_ATTRIBUTE))
    {
        EPGE_ERROR_DBG(("Invalid parameter diag_info_type [%d]", diag_info_type));
        status = NOT_OK;
    }
    else if (buffer_len == 0 || diag_buffer == NULL)
    {
        EPGE_ERROR_DBG(("Invalid parameter buffer_len [%d] diag_buffer [%p]", buffer_len, diag_buffer));
        status = NOT_OK;
    }
    else
    {
#ifdef IRIS_CLIENT_PLUGIN_ARCH
        impl_stat = IRIS_IMPL_API_GetDiagnosticsInfo(diag_info_type, (uint32_t) buffer_len, (char*) diag_buffer);
        if (!IRIS_SYSTEM_STATUS_IS_OK(impl_stat))
        {
            EPGE_ERROR_DBG(("IRIS_IMPL_API_GetDiagnosticsInfo failed for diag_info_type [%d] impl_stat [0x%08X]",
                        diag_info_type, impl_stat));
            status = NOT_OK;
        }
#else
        sdk_status = DAI_SDK_API_GetDiagnosticsInfo(diag_info_type, (uint32_t )buffer_len, (uint8_t *)diag_buffer);
        if(sdk_status != DAI_SDK_STATUS_OK)
        {
            EPGE_ERROR_DBG(("DAI_SDK_API_GetDiagnosticsInfo failed for diag_info_type [%d] sdk_status [0x%08X]",
                            diag_info_type, sdk_status));
            status = NOT_OK;
        }
#endif
    }

    EPGE_EXIT_DBG(("ADSUBST_GetDiagnosticsInfo"));
    return status;
}
