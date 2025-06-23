/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  RNC Evolution MW adaptor
*  Task/Module Name    :
*  File Name           :  mw_adpt.c
*  Author              :
*  Originated          :
*
*  Description         :
*
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:     $$Date:   Nov 27 2013 16:26:10  $
*
******************************************************************************/
/*****************************************************************************
 Includes
 ****************************************************************************/

#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "hditype.h"
#include "apitype.h"
#include "apisvm.h"

#if defined(ENABLE_NOTIFICATION_SERVER_SUPPORT) && defined(ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT)
#include "hdivideo.h"
#include "include/dldcore.h"
#endif

#include "apigui.h"
#include "apidev.h"
#include "apidld.h"
#include "apisienq.h"
#include "apiinit.h"
#include "apicagen.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"

#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "appbase.h"
#include "dvbsim.h"
#include "appevent.h"
#include "dvbsim.h"
#include "blocked.h"
#include "xtvcontrol.h"
#include "pluggabledevice.h"
#include "transportstream.h"
#include "networksearch.h"
#include "parental.h"
#include "system.h"

#include "msg_src.h"
#include "rnc_mt.h"
#include "rnc_err.h"
#include "rnc_utils.h"

#include "mw_adpt.h"
#include "mw_adpt_task.h"
#include "appeng_tms.h"
#include "dp_tms.h"
#include "cmaf_tms.h"
#include "urcm_tms.h"
#if defined(FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT) && defined(ENABLE_NOTIFICATION_SERVER_SUPPORT)
#include "mgw_tms.h"
#endif
#include "settings_tms.h"

/*****************************************************************************
 Defines
 ****************************************************************************/

/*****************************************************************************
 Structure and Union
 ****************************************************************************/
/** @brief TMC source adapter main struct. */
typedef struct RNC_EVO_MW_ADPT_TAG
{
    MSGSRC_CONTEXT  *context;
    /* For fixing Warning Type -[-Wint-to-pointer-cast] */
     #ifdef  ENABLE_LP64_SUPPORT
	    void*        user_data;
     #else
        uint32_t        user_data;
	 #endif /* ENABLE_LP64_SUPPORT */
}RNC_EVO_MW_ADPT;

/*****************************************************************************
 Global static variable
 ****************************************************************************/
static RNC_EVO_MW_ADPT *this = NULL;

/*****************************************************************************
 Local function prototype
 ****************************************************************************/
 /* For fixing Warning Type -[-Wint-to-pointer-cast] */
#ifdef  ENABLE_LP64_SUPPORT
static void rnc_mw_tms_listener(void *data, size_t length, uintptr_t user_tag);
#else
static void rnc_mw_tms_listener(void *data, size_t length, uint32_t user_tag);
#endif /* ENABLE_LP64_SUPPORT */
static void rnc_mw_adpt_listenerCb(void *data, size_t length);
static void mw_plugin_Update(void *data, size_t len);
static void mw_plugin_Term(MSGSRC_CONTEXT *context);

/*****************************************************************************
 Function definction
 ****************************************************************************/
RNC_MSG_STAT RNC_MW_ADPTR_Init(MSGSRC_CONTEXT *context, uint32_t prv_data)
{
    RNC_MSG_STAT    status = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_MW_ADPTR_Init");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start"));
    E_AB_SET(NULL!=context,status,RNC_MSG_STATUS_FAILURE);
    E_AB_SET(NULL==context->this[E_ADPTR_TYPE_MW],status,RNC_MSG_STATUS_FAILURE);

    this = NULL;
    this = (RNC_EVO_MW_ADPT*)RNC_UTILS_Alloc( sizeof(RNC_EVO_MW_ADPT) );
    E_AB_SET(NULL!=this,status,RNC_MSG_STATUS_FAILURE);
    context->this[E_ADPTR_TYPE_MW] = (void*)this;
    memset( this, 0, sizeof(RNC_EVO_MW_ADPT) );
    this->user_data = prv_data;

    this->context = context;
    E_AB_SET(NULL==context->pluginUpdateCb[E_ADPTR_TYPE_MW],status,RNC_MSG_STATUS_FAILURE);

    context->pluginUpdateCb[E_ADPTR_TYPE_MW] = mw_plugin_Update;

    /* Create rnc m/w adaptor task */
    status = RNC_MW_ADPTR_Create_Task(); E_AB(status);

/* Presentation status (Signal lock and unlock), Service list update and CA status events */
/* For fixing Warning Type - [-Wpointer-to-int-cast] */
#ifdef  ENABLE_LP64_SUPPORT
    status = SETTINGS_TMS_Init(rnc_mw_tms_listener,
                            (uintptr_t)this); E_AB(status);

    status = APPENGINE_TMS_Init(rnc_mw_tms_listener,
                            (uintptr_t)this); E_AB(status);

    status = DP_TMS_Init(rnc_mw_tms_listener,
                                (uintptr_t)this); E_AB(status);

    status = PPM_TMS_Init(rnc_mw_tms_listener,
                            (uintptr_t)this); E_AB(status);

    #ifdef ENABLE_UNIFIED_CONFLICT_HANDLING
       status = URCM_TMS_Init(rnc_mw_tms_listener,
                            (uintptr_t)this); E_AB(status);
    #endif
#else
    status = SETTINGS_TMS_Init(rnc_mw_tms_listener,
                            (uint32_t)this); E_AB(status);

    status = APPENGINE_TMS_Init(rnc_mw_tms_listener,
                            (uint32_t)this); E_AB(status);

    status = DP_TMS_Init(rnc_mw_tms_listener,
                                (uint32_t)this); E_AB(status);

    status = PPM_TMS_Init(rnc_mw_tms_listener,
                            (uint32_t)this); E_AB(status);

  #ifdef ENABLE_UNIFIED_CONFLICT_HANDLING
    status = URCM_TMS_Init(rnc_mw_tms_listener,
                            (uint32_t)this); E_AB(status);
 #endif
#endif /* ENABLE_LP64_SUPPORT */
#ifdef FEATURE_CMAF
    status = CMAF_TMS_Init(rnc_mw_tms_listener,
                            (uint32_t)this); E_AB(status);
#endif

#if defined(FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT) && defined(ENABLE_NOTIFICATION_SERVER_SUPPORT)
    status = MGW_TMS_Init(); E_AB(status);
#endif

    /* PVR events from PPM module */

E_AB_EXIT_LABEL /* special macro for "no warn" */
    if( !IS_OK(status) )
    {
        RNC_UTILS_CheckFreeSetNull( (void**)&this );
        context->this[E_ADPTR_TYPE_MW] = NULL;
    }
    LOG_F_ENDED(status);

    return status;
}

static void mw_plugin_Update(void *data, size_t len)
{
    RNC_MSG_STAT    status = RNC_MSG_STATUS_OK;
    RNC_ADPTR_NFY   nfy = *((RNC_ADPTR_NFY*)data);
    RNC_CFG_SIGNAL  signal;

    DIAG_DECLARE_FUNCTION("mw_plugin_Update");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start"));
    E_AB_CND(sizeof(RNC_ADPTR_NFY)==len);

    if( NULL != this )
    {
        switch( nfy.type )
        {
        case E_RNC_ADPTR_NFY_TYPE_TERMINATE:
            mw_plugin_Term( (MSGSRC_CONTEXT*)nfy.val );
            break;
        default:
            break;
        }
    }

E_AB_EXIT_LABEL /* special macro for "no warn" */
    return;
}

static void mw_plugin_Term(MSGSRC_CONTEXT *context)
{
    DIAG_DECLARE_FUNCTION("mw_plugin_Term");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start"));
    E_AB_CND(NULL!=context);
    E_AB_CND(this==context->this[E_ADPTR_TYPE_MW]);

    if (!SYSTEM_STATUS_IS_OK(APPENGINE_TMS_Term()))
    {
        DIAG_LOG_ERROR(g_rnc_diag_handle, ("Failed in APPENGINE_TMS_Term"));
    }

    if (!SYSTEM_STATUS_IS_OK(DP_TMS_Term()))
    {
        DIAG_LOG_ERROR(g_rnc_diag_handle, ("Failed in DP_TMS_Term"));
    }

    if (!SYSTEM_STATUS_IS_OK(PPM_TMS_Term()))
    {
        DIAG_LOG_ERROR(g_rnc_diag_handle, ("Failed in PPM_TMS_Term"));
    }

#ifdef FEATURE_CMAF
    if (!SYSTEM_STATUS_IS_OK(CMAF_TMS_Term()))
    {
        DIAG_LOG_ERROR(g_rnc_diag_handle, ("Failed in CMAF_TMS_Term"));
    }
#endif

#if defined(FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT) && defined(ENABLE_NOTIFICATION_SERVER_SUPPORT)
    if (!SYSTEM_STATUS_IS_OK(MGW_TMS_Term()))
    {
        DIAG_LOG_ERROR(g_rnc_diag_handle, ("Failed in MGW_TMS_Term"));
    }
#endif

    RNC_UTILS_CheckFreeSetNull( &context->this[E_ADPTR_TYPE_MW] );
    context->this[E_ADPTR_TYPE_MW] = NULL;
    context->pluginUpdateCb[E_ADPTR_TYPE_MW] = NULL;

E_AB_EXIT_LABEL /* special macro for "no warn" */
    this = NULL;

    return;
}
/* For fixing Warning Type -[-Wint-to-pointer-cast] */
#ifdef  ENABLE_LP64_SUPPORT
static void rnc_mw_tms_listener(void *data, size_t length, uintptr_t user_tag)
#else
static void rnc_mw_tms_listener(void *data, size_t length, uint32_t user_tag)
#endif /* ENABLE_LP64_SUPPORT */
{
    DIAG_DECLARE_FUNCTION("rnc_mw_adpt_listener");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start"));

    E_AB_CND((RNC_EVO_MW_ADPT*)user_tag==this);
    E_AB_CND(NULL!=this->context->deliverMsgCb);

    RNC_MT_CallByVal(rnc_mw_adpt_listenerCb, data, length);

E_AB_EXIT_LABEL /* special macro for "no warn" */
    return;
}

static void rnc_mw_adpt_listenerCb(void *pData, size_t data_len)
{
    DIAG_DECLARE_FUNCTION("rnc_mw_adpt_listenerCb");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("data_len:%d pData:0x%08X", data_len, pData));
    E_AB_CND(0<data_len);
    E_AB_CND(NULL!=pData);

    this->context->deliverMsgCb( pData, data_len, this->user_data, 0xffffffff );

E_EXIT:

    return;
}

