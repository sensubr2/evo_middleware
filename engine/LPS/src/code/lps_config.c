/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file lps_config.c
 *  \brief
 *
 *  This module is responsible for caching AppEngine configurations in LPS
 *
 *  \see lps_config.h
 *
 *  $$Author: $
 */

/*******************************************************************************
 *                            File Header includes                             *
 ******************************************************************************/
#include "type.h"

#include "device.h"

/* XTV specific headers */
#include "xtv1_037.h"
#include "xt_t048.h"


/* Middle ware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apidbm.h"
#include "apicdb.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apicontext.h"
#include "coredbg.h"
#include "apiinit.h"
#include "apixdbg.h"
#include "apiofs.h"
#include "apigui.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"
#include "service_common.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "lpsapi_common.h"
#include "lpsapi_init.h"
#include "lpsapi_book.h"
#include "lps_init.h"
#include "lps_config.h"
#include "lps_debug.h"


/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/

/*******************************************************************************
*                            Strutures Definiions                              *
********************************************************************************/
/*!
 *  @brief - LPS_CONFIG_PARAMS datastructure used for configuration
 */
typedef struct _LPS_CONFIG_CACHE
{
    LOCATOR current_decoder_locators[EPGE_MAX_NUMBER_OF_CONTEXTS];
    LPS_STREAM_TYPE stream_type[EPGE_MAX_NUMBER_OF_CONTEXTS];
    CONTEXT_ID context_id_list[EPGE_MAX_NUMBER_OF_CONTEXTS];
    LPS_CONFIG_VIDEOGUARD_DATA vg_data;
    USHORT context_id_list_size;
    XCONNECTION rb_xconnec;
    CONTEXT_ID primary_context_id;
    BOOLEAN is_tdt_aquired;
    BOOLEAN is_tot_aquired;
#ifdef FEATURE_USB_XTVLITE
    ULONG restricted_pvr_features;/* *refer LPS_PLUGGABLE_DEVICE_PVR_FEATURE */
#endif
}LPS_CONFIG_CACHE;

static LPS_CONFIG_CACHE f_lps_config_params = {{{0}}};

/*******************************************************************************
 *                            Static Variables                                 *
 ******************************************************************************/

/*******************************************************************************
*                        Local Function Prototypes                             *
*******************************************************************************/
static void SetCurrentDecoderLocator(LPS_CONFIG_CURRENT_CONTEXT_INFO *streamstate_info);
static void SetContextIDList(LPS_CONFIG_CONTEXT_ID_LIST *contex_id_list);

/*******************************************************************************
 *                        Public Function Definition                           *
 ******************************************************************************/

STATUS LPS_API_SetConfigParams(LPS_CONFIG_PARAMS lps_config_param, void *value)
{
    STATUS status = OK;

    LPS_MUTEX_LOCK;

    switch (lps_config_param)
    {
        case LPS_CONFIG_PARAM_CURRENT_DECODER_INFO:
            SetCurrentDecoderLocator((LPS_CONFIG_CURRENT_CONTEXT_INFO *)value);
            break;

        case LPS_CONFIG_PARAM_VIDEOGUARD_DATA:
            f_lps_config_params.vg_data = *((LPS_CONFIG_VIDEOGUARD_DATA *) value);
            break;

        case LPS_CONFIG_PARAM_RB_XCONNECTION:
            f_lps_config_params.rb_xconnec = *((XCONNECTION *) value);
            break;

        case LPS_CONFIG_PARAM_PRIMARY_CONTEXT_ID:
            f_lps_config_params.primary_context_id = *((CONTEXT_ID *) value);
            break;

        case LPS_CONFIG_PARAM_CONTEXT_ID_LIST:
            SetContextIDList((LPS_CONFIG_CONTEXT_ID_LIST *) value);
            break;

        case LPS_CONFIG_PARAM_IS_TDT_ACQUIRED:
            f_lps_config_params.is_tdt_aquired = *((BOOLEAN *) value);
            break;

        case LPS_CONFIG_PARAM_IS_TOT_ACQUIRED:
            f_lps_config_params.is_tot_aquired = *((BOOLEAN *) value);
            break;

#ifdef FEATURE_USB_XTVLITE
        case LPS_CONFIG_PARAM_RESTRICTED_PVR_FEATURE:
            f_lps_config_params.restricted_pvr_features = *((ULONG *) value);
            break;
#endif

        default:
            status = ERROR;
            break;
    }

    LPS_MUTEX_UNLOCK;

    return status;
}

/*******************************************************************************
 *                        Internal Function Definition                         *
 *******************************************************************************/
#ifndef ENABLE_INFINITE_UX_SUPPORT
/* This implemanaion done based on appengine's videoguard funcion 'VIDEOGUARD_GetCardErrorStatus' */
LPS_CARD_ERR_STATE LPSCONFIG_GetCardErrorStatus(void)
{
    CONTEXT context_info = {0};
    LPS_CARD_ERR_STATE card_err = LPS_CARD_ERR_STATE_NONE;
    GCA_STATUS gca_status = GCA_UNSPECIFIED;
    ULONG scrambled_streams = 0x00;

    context_info.xconn = XCONNECTION_INVALID;
    /* if the context type is none, 'APIGetContext' returns only x_conn & primary status
     * for the given context id */
    APIGetContext(f_lps_config_params.primary_context_id, CONTEXT_TYPE_NONE, &context_info);
    if (XCONNECTION_INVALID != context_info.xconn)
    {
        gca_status = APICaIsCurrentServiceScrambledEx(&scrambled_streams, (TAG)context_info.xconn);

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSCONFIG_GetCardErrorStatus: ",
            "APICaIsCurrentServiceScrambledEx() status [%d] scrambled_streams [%d]",
            gca_status, scrambled_streams));
    }

    if ((gca_status == GCA_OK) && (scrambled_streams != 0))
    {
        card_err = f_lps_config_params.vg_data.card_err;
    }

    return card_err;
}
#else
/* For IUX projects, need to fail record bookings if card not PVR authorised, regardless of current tuned service scrambled or not.  */
LPS_CARD_ERR_STATE LPSCONFIG_GetCardErrorStatus(void)
{
    /* return the card error set to global param. No check for scrambled service*/
    return f_lps_config_params.vg_data.card_err;
}

#endif

ULONG LPSCONFIG_GetCardStatus(void)
{
    return f_lps_config_params.vg_data.card_status;
}

BOOLEAN LPSCONFIG_IsXTVSupported(void)
{
    BOOLEAN is_xtv_supported = FALSE;

    if (CLIENT_IsXtvSupportReqInCardlessOp() == TRUE)
    {
        is_xtv_supported = TRUE;
    }
    else
    {
        if (CA_CARD_READY == LPSCONFIG_GetCardStatus())
        {
            is_xtv_supported = f_lps_config_params.vg_data.is_xtv_support;
        }
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSCONFIG_IsXTVSupported: ",
             "is_xtv_supported[%d]", is_xtv_supported));

    return is_xtv_supported;
}

STATUS LPSCONFIG_GetCurrentDecoderLocator(CONTEXT_ID context_id, LOCATOR *decoder_locator)
{
    STATUS status = ERROR;
    USHORT loop_index = 0;

    if (NULL != decoder_locator)
    {
        for (loop_index = 0; loop_index < f_lps_config_params.context_id_list_size; loop_index++)
        {
            if (context_id == f_lps_config_params.context_id_list[loop_index])
            {
                *decoder_locator = f_lps_config_params.current_decoder_locators[loop_index];
                status = OK;
                break;
            }
        }
    }

    return status;
}

STATUS LPSCONFIG_GetCurrentDecoderServiceLocator(_in_ CONTEXT_ID context_id,
    _out_ LOCATOR *current_service_locator)
{
    LOCATOR             decoder_locator     = {0};
    STATUS              status              = ERROR;

    if (NULL != current_service_locator)
    {
        status = LPSCONFIG_GetCurrentDecoderLocator(context_id, &decoder_locator);
		if(OK==status)
			{
				current_service_locator->loc.srv_ref = decoder_locator.loc.srv_ref;
		        current_service_locator->loc_type = LOCATOR_TYPE_DVB_SERVICE;
		        current_service_locator->extra_info.cache_info  = decoder_locator.extra_info.cache_info;
			}
		
    }
    return status;
}

LPS_STREAM_TYPE LPSCONFIG_GetCurrentDecoderStreamType(CONTEXT_ID context_id)
{
    LPS_STREAM_TYPE stream_type = LPS_STREAM_TYPE_NONE;
    USHORT loop_index = 0;

    for (loop_index = 0; loop_index < f_lps_config_params.context_id_list_size; loop_index++)
    {
        if (context_id == f_lps_config_params.context_id_list[loop_index])
        {
            stream_type = f_lps_config_params.stream_type[loop_index];
            break;
        }
    }

    return stream_type;
}

XCONNECTION LPSCONFIG_GetRBXconnection(void)
{
    return f_lps_config_params.rb_xconnec;
}

CONTEXT_ID LPSCONFIG_GetPrimaryContextId(void)
{
    return f_lps_config_params.primary_context_id;
}

STATUS LPSCONFIG_GetContextIdList(CONTEXT_ID **list_ptr, USHORT *list_size)
{
    STATUS status = ERROR;

    if ((NULL != list_ptr) && (NULL != list_size))
    {
        *list_ptr = f_lps_config_params.context_id_list;
        *list_size = f_lps_config_params.context_id_list_size;
    }

    return status;
}

BOOLEAN LPSCONFIG_GetTOTAvailabilityStatus(void)
{
    return f_lps_config_params.is_tot_aquired;
}

BOOLEAN LPSCONFIG_GetTDTAvailabilityStatus(void)
{
    return f_lps_config_params.is_tdt_aquired;
}

BOOLEAN LPSCONFIG_IsTimeAvailable(_in_ USHORT time_type)
{
    BOOLEAN temp = FALSE;
    BOOLEAN is_time_available = FALSE;

    if (time_type == (GMT_TIME | LOCAL_TIME))
    {
        temp = LPSCONFIG_GetTDTAvailabilityStatus();
        is_time_available = LPSCONFIG_GetTOTAvailabilityStatus();
        is_time_available = is_time_available & temp;
    }
    else if ((time_type & GMT_TIME) == GMT_TIME)
    {
        is_time_available = LPSCONFIG_GetTDTAvailabilityStatus();
    }
    else if ((time_type & LOCAL_TIME) == LOCAL_TIME)
    {
        is_time_available = LPSCONFIG_GetTOTAvailabilityStatus();
    }

    return is_time_available;
}

#ifdef FEATURE_USB_XTVLITE
BOOLEAN LPSCONFIG_IsPVRFeatureAllowed(LPS_PLUGGABLE_DEVICE_PVR_FEATURE feature)
{
    /* Once Storage device connected/disconneted, LPS has to know the restricted PVR features
     * on that device based on client configuration for doing the booking on that device.
     *
     * For example, plauggable UB HDD configured to disallow remote booking on that device
     * so on that particular storage device EMM remote bookings will not be allwed but
     * XPUSH will be allowed
     */
    return (feature == (f_lps_config_params.restricted_pvr_features & feature))? FALSE : TRUE;
}
#endif

/******************************************************************************
 *                        local Function Definition                           *
 ******************************************************************************/
static void SetCurrentDecoderLocator(LPS_CONFIG_CURRENT_CONTEXT_INFO *streamstate_info)
{
    USHORT max_loop = 0;
    USHORT loop_index = 0;

    max_loop = (f_lps_config_params.context_id_list_size >= EPGE_MAX_NUMBER_OF_CONTEXTS) ? EPGE_MAX_NUMBER_OF_CONTEXTS : f_lps_config_params.context_id_list_size;

    for (loop_index = 0; loop_index < max_loop; loop_index++)
    {
        if (streamstate_info->context_id == f_lps_config_params.context_id_list[loop_index])
        {
            f_lps_config_params.current_decoder_locators[loop_index] =
                streamstate_info->decoder_locator;
            f_lps_config_params.stream_type[loop_index] =
                streamstate_info->stream_type;
			
		    break;
        }
    }
}

static void SetContextIDList(LPS_CONFIG_CONTEXT_ID_LIST *contex_id_list)
{
    USHORT max_loop = 0;
    USHORT loop_index = 0;

    max_loop = (contex_id_list->num_of_contexts >= EPGE_MAX_NUMBER_OF_CONTEXTS) ? EPGE_MAX_NUMBER_OF_CONTEXTS : contex_id_list->num_of_contexts;

    for (loop_index = 0; loop_index < max_loop; loop_index++)
    {
        f_lps_config_params.context_id_list[loop_index] = contex_id_list->list_ptr[loop_index];
    }

    f_lps_config_params.context_id_list_size = loop_index;
}

