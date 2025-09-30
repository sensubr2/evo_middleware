/**
 ******************************************************************
 *
 * @file ncm_server_ngi_wifi.h
 *
 * Copyright (c) NDS Limited 2010
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 ******************************************************************
 */


#include <string.h>

#include <ncm_server_ngi_cablelink.h>
#include <ncm_server_ngi_common.h>


/***************************************************************************
 *          Private functions declarations
 ***************************************************************************/
#if 0
static SYSTEM_STATUS ncm_server_ngi_cablelink_get_capabilities(
                        NCM_SESSION_Handle_t sessionHandle,
                        ncm_server_interface_status *interface,
                        NCM_CableLink_Capabilities_t  * capabilities);
#endif

static SYSTEM_STATUS ncm_server_ngi_cablelink_get_state(
                        NCM_SESSION_Handle_t sessionHandle,
                        ncm_server_interface_status *interface,
                        NCM_CableLink_State_t * state);

static SYSTEM_STATUS ncm_server_ngi_cablelink_get_scan_status(
                        NCM_SESSION_Handle_t sessionHandle,
                        ncm_server_interface_status *interface,
                        NCM_CableLink_ScanStatus_t * scanStatus);

static SYSTEM_STATUS ncm_server_ngi_cablelink_get_info(
                        NCM_SESSION_Handle_t sessionHandle,
                        ncm_server_interface_status * interface,
                        NCM_CableLink_Info_t * info);

static SYSTEM_STATUS ncm_server_ngi_cablelink_set_scan_list(
                        NCM_SESSION_Handle_t sessionHandle,
                        ncm_server_interface_status *interface,
                        const NCM_CableLink_Frequency_t * frequencies,
                        uint32_t nbFreq);


/***************************************************************************
 *          Global variables
 ***************************************************************************/

static const struct ncm_cablelink_vt_t g_ncm_ngi_cablelink_vt = {
#if 0
    ncm_server_ngi_cablelink_get_capabilities,
#endif
    ncm_server_ngi_cablelink_get_state,
    ncm_server_ngi_cablelink_get_info,
    ncm_server_ngi_cablelink_get_scan_status,
    ncm_server_ngi_cablelink_set_scan_list
};



/***************************************************************************
 *          Private functions
 ***************************************************************************/


#if 0
static SYSTEM_STATUS ncm_server_ngi_cablelink_get_capabilities(
                        NCM_SESSION_Handle_t sessionHandle,
                        ncm_server_interface_status *interface,
                        NCM_CableLink_Capabilities_t  * capabilities)
{
    SYSTEM_STATUS status = NCM_STATUS_OK;
    NGIDevice   *dev;
    NGICableLinkCapabilities ngi_capabilities;

    NCM_LOG_FN_ENTRY("ncm_ngi_cablelink_get_capabilities");

    dev = NCM_NGI_GET_DEV(interface);
    if (NULL == dev)
    {
        NCM_LOG_ERROR(("No NGI device context."));
        status = NCM_STATUS_FAILURE;
        goto Error;
    }

    ngi_status = g_ngi_ctx.cablelink->get_capabilities(dev, &ngi_capabilities);
    if (NGI_STATUS_OK != ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - CableLink get_info error (%d).", ngi_status));
        status = NCM_STATUS_FAILURE;
        goto Error;
    }

    /* Convert from NGI to NCM */
    capabilities->features = 0U;
    capabilities->features |= NCM_CABLELINK_FEATURE_GETINFO;
    if (ngi_capabilities.features & NGI_CABLELINK_FEATURE_SCANLIST)
        capabilities->features |= NCM_CABLELINK_FEATURE_SCANLIST;

Error:
    NCM_LOG_FN_EXIT(status);
    return status;
}
#endif


static SYSTEM_STATUS ncm_server_ngi_cablelink_get_state(
                        NCM_SESSION_Handle_t sessionHandle,
                        ncm_server_interface_status *interface,
                        NCM_CableLink_State_t * state)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS  l_ngi_status = NGI_STATUS_OK;
    NGIDevice   *l_dev;
    NGICableLinkInfo l_ngi_info;

    NCM_LOG_FN_ENTRY("ncm_ngi_cablelink_get_state");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(state != NULL);


    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);

    NCM_NGI_COMMON_CHECK_VT_FUNC_GOTO_ERROR(g_ngi_ctx.cablelink.get_info);

    l_ngi_status = g_ngi_ctx.cablelink.get_info(l_dev, &l_ngi_info);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - CableLink get_info error on NGI device \"%s\" error: %s.",
                ncm_ngi_common_device_print_name(l_dev),
                ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

    *state = (NCM_CableLink_State_t)l_ngi_info.state;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_ngi_cablelink_get_scan_status(
                        NCM_SESSION_Handle_t sessionHandle,
                        ncm_server_interface_status *interface,
                        NCM_CableLink_ScanStatus_t * scanStatus)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS  l_ngi_status = NGI_STATUS_OK;
    NGIDevice   *l_dev;
    NGICableLinkInfo l_ngi_info;

    NCM_LOG_FN_ENTRY("ncm_ngi_cablelink_get_scan_status");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(scanStatus != NULL);


    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);

    NCM_NGI_COMMON_CHECK_VT_FUNC_GOTO_ERROR(g_ngi_ctx.cablelink.get_info);

    l_ngi_status = g_ngi_ctx.cablelink.get_info(l_dev, &l_ngi_info);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - CableLink get_info on NGI device \"%s\" error: %s.",
                ncm_ngi_common_device_print_name(l_dev),
                ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
    }

    *scanStatus = (NCM_CableLink_ScanStatus_t)l_ngi_info.scanStatus;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/* Retrieve the Cable Link information. */
static SYSTEM_STATUS ncm_server_ngi_cablelink_get_info(
                        NCM_SESSION_Handle_t sessionHandle,
                        ncm_server_interface_status * interface,
                        NCM_CableLink_Info_t * info)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS l_ngi_status = NGI_STATUS_OK;
    NGICableLinkInfo l_ngi_info;
    NGIDevice   *l_dev;

    NCM_LOG_FN_ENTRY("ncm_ngi_cablelink_get_info");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(info != NULL);


    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);

    NCM_NGI_COMMON_CHECK_VT_FUNC_GOTO_ERROR(g_ngi_ctx.cablelink.get_info);

    l_ngi_status = g_ngi_ctx.cablelink.get_info(l_dev, &l_ngi_info);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - CableLink get_info on NGI device \"%s\" error: %s.",
                ncm_ngi_common_device_print_name(l_dev),
                ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

    info->annex                 = (NCM_CableLink_Annex_t) l_ngi_info.annex;
    info->downstreamSNR         = (NCM_CableLink_SNR_t) l_ngi_info.downstreamSNR;
    info->downstreamFrequency   = (NCM_CableLink_Frequency_t) l_ngi_info.downstreamFrequency;
    info->downstreamModulation  = (NCM_CableLink_Modulation_t) l_ngi_info.downstreamModulation;
    info->downstreamChannelID   = (uint32_t) l_ngi_info.downstreamChannelID;
    info->downstreamPowerLevel  = (NCM_CableLink_PowerLevel_t) l_ngi_info.downstreamPowerLevel;
    info->upstreamFrequency     = (NCM_CableLink_Frequency_t) l_ngi_info.upstreamFrequency;
    info->upstreamModulation    = (NCM_CableLink_Modulation_t) l_ngi_info.upstreamModulation;
    info->upstreamChannelID     = (uint32_t) l_ngi_info.upstreamChannelID;
    info->upstreamPowerLevel    = (NCM_CableLink_PowerLevel_t) l_ngi_info.upstreamPowerLevel;

    l_status = NCM_STATUS_OK;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/* Set a predefined list of frequencies to scan. */
static SYSTEM_STATUS ncm_server_ngi_cablelink_set_scan_list(
                        NCM_SESSION_Handle_t sessionHandle,
                        ncm_server_interface_status *interface,
                        const NCM_CableLink_Frequency_t * frequencies,
                        uint32_t nbFreq)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS l_ngi_status = NGI_STATUS_OK;
    NGIDevice   *l_dev;

    NCM_LOG_FN_ENTRY("ncm_ngi_cablelink_set_scan_list");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(frequencies != NULL);


    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);

    NCM_NGI_COMMON_CHECK_VT_FUNC_GOTO_ERROR(g_ngi_ctx.cablelink.set_scanlist);


    /*
     * If the frequencies are always in the scan list and always scanned by the cable moden,
     * they won't be scanned again.
     * But we want to force the rescanning.
     * In order to force the update of the scanning, according to the NGI spec,
     * NCM should first clean the scan frequency list.
     */
    l_ngi_status = g_ngi_ctx.cablelink.set_scanlist(l_dev, (NGICableLinkFrequency *)NULL, 0U);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - CableLink set_scanlist on NGI device \"%s\" error: %s.",
                ncm_ngi_common_device_print_name(l_dev),
                ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

    /* Then, set the scan list to rescan. */
    l_ngi_status = g_ngi_ctx.cablelink.set_scanlist(l_dev, (NGICableLinkFrequency *)frequencies, (uint8_t) nbFreq);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - CableLink set_scanlist on NGI device \"%s\" error: %s.",
                ncm_ngi_common_device_print_name(l_dev),
                ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}



/***************************************************************************
 *          Public functions
 ***************************************************************************/

SYSTEM_STATUS ncm_server_ngi_cablelink_get_capabilities(
                        const NGIDevice * dev,
                        NGICableLinkCapabilities * capabilities)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS l_ngi_status;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_cablelink_get_capabilities");

    l_ngi_status = g_ngi_ctx.cablelink.get_capabilities(dev, capabilities);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - cablelink.get_capabilities on NGI device \"%s\" error: %s.",
                ncm_ngi_common_device_print_name(dev),
                ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


void ncm_server_ngi_interface_init_cablelink_vt(
                    ncm_server_interface_status * interface)
{
    interface->cablelink = &g_ncm_ngi_cablelink_vt;
}
