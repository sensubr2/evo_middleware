/****************************************************************************
 *     Copyright (c) 1998-2009, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: hdicable_stubs.c $
 * $brcm_Revision: cnovak_NDS_HDI4_M3/1 $
 * $brcm_Date: 4/28/09 10:13a $
 *
 * Module Description:
 * Stub file for HDI Cable Modem functionality
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/cm/hdicable_stubs.c $
 * 
 * cnovak_NDS_HDI4_M3/1   4/28/09 10:13a cnovak
 * CSP226608: Add stubs for HDI Cable Modem.
 * 
 ***************************************************************************/

#include "type.h"
#include "hditype.h"
#include "hdicable.h"

#include "ucos.h"

#include "bstd.h"
#include "bdbg.h"

BDBG_MODULE(hdicable);

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDICableModemInitialise(BOOLEAN *cable_modem, BOOLEAN *type_dvbrc, BOOLEAN *type_docsis, UBYTE *mac_address)
{
    return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDICableModemOpen(CM_ACCESS_MODE access_mode, CM_BANDWIDTH cable_bandwidth, TAG *connection_tag)
{
    return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDICableModemClose(TAG connection_tag)
{
    return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDICableModemSend(UBYTE *buffer, USHORT length, TAG connection_tag)
{
    return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDICableModemSendDone(UBYTE *buffer, USHORT length, TAG connection_tag, CM_NETWORK_STATUS *error)
{
    return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDICableModemStatistics(CM_DEVICE_STATS *device_stats)
{
    return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDICableModemSetMulticastList(UBYTE *pIpAddr, USHORT elems)
{
    return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDICableModemIoctl(CM_IOCTL_DATA *ioctl_data)
{
    return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDICableModemDown(void)
{
    return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDICableModemSetForwardChannel(CM_CABLE_STANDARD cable_standard, ULONG fdc_frequency,
        CM_FDC_RATE symbol_rate, BOOLEAN spectrum_invert)
{
    return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDICableModemSetAlternateChannels(ULONG *fdc_frequencies, int frequency_count)
{
    return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDICableModemSetSearchRange(ULONG minlowerfrequency, ULONG maxlowerfrequency, BOOLEAN lowervalid,
        ULONG minupperfrequency, ULONG maxupperfrequency, BOOLEAN uppervalid, ULONG stepsize)
{
    return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIDocsisCMInitialise(CM_TYPE *cable_modem, UBYTE *mac_address)
{
    return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIDocsisCMOpen(BOOLEAN euroDOCSIS)
{
    return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIDocsisCMSend(UBYTE *buffer, USHORT length, SFID serviceFlowID)
{
    return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIDocsisCMSendDone(UBYTE *buffer, USHORT length, SFID serviceFlowID, CM_NETWORK_STATUS *error)
{
    return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIDocsisCMClose(SFID serviceFlowID)
{
    return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIDocsisCMSetMulticastList(UBYTE *pMACAddr, USHORT elems)
{
    return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIDocsisCMIoctl(CM_IOCTL_DATA *ioctl_data)
{
    return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIDocsisCMTLVFile(UBYTE *tlvParams, USHORT length)
{
    return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIDocsisCMDown(void)
{
    return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIDocsisCMSnmpGet(SNMP_MIB MibType, USHORT MibSize, void *pMib)
{
    return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIDocsisCMSnmpSet(SNMP_MIB MibType, USHORT MibSize, void *pMib, SNMP_MODE rcmode)
{
    return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

