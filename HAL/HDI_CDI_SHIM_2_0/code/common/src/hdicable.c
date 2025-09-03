#include "swconfig.h"
#include "type.h"
#include "hditype.h"
#include "hdicable.h"

HDI_STATUS HDICableModemInitialise(    BOOLEAN *cable_modem, 
                                            BOOLEAN *type_dvbrc, 
                                            BOOLEAN *type_docsis, 
                                            UBYTE *mac_address)
{
    
#ifndef CABLE_MODEM_SUPPORTED
    return FEATURE_NOT_SUPPORTED;
#elif !defined CABLE_MODEM_ACTIVE
    return NOT_OK;
#else /*real driver */

/* do parameter checking here */
    if((cable_modem == NULL) || (type_dvbrc == NULL) 
    || (type_docsis == NULL) || (mac_address == NULL))
        return PARAMETER_ERROR;

/* insert CDI stuff here */

    return OK;
#endif /*real driver*/
}

HDI_STATUS HDICableModemOpen(CM_ACCESS_MODE access_mode, 
                                    CM_BANDWIDTH cable_bandwidth, 
                                    TAG *connection_tag)
{
    
#ifndef CABLE_MODEM_SUPPORTED
    return FEATURE_NOT_SUPPORTED;
#elif !defined CABLE_MODEM_ACTIVE
    return NOT_OK;
#else /*real driver */

/* do parameter checking here */
    switch(access_mode){
    case CM_FIXED_ACCESS:
    case CM_VARIABLE_ACCESS:
    case CM_CONTENTION_ACCESS:
        break;
    default:
        return PARAMETER_ERROR;
    }

    if(connection_tag == NULL)
        return PARAMETER_ERROR;

/* insert CDI stuff here */

    return OK;
#endif /*real driver*/
}

HDI_STATUS HDICableModemClose(TAG connection_tag)
{
    
#ifndef CABLE_MODEM_SUPPORTED
    return FEATURE_NOT_SUPPORTED;
#elif !defined CABLE_MODEM_ACTIVE
    return NOT_OK;
#else /*real driver */

/* do parameter checking here */
    if(connection_tag == NULL)
        return PARAMETER_ERROR;

/* insert CDI stuff here */

    return OK;
#endif /*real driver*/
}

HDI_STATUS HDICableModemSend(UBYTE *buffer, USHORT length, 
                                    TAG connection_tag)
{
    
#ifndef CABLE_MODEM_SUPPORTED
    return FEATURE_NOT_SUPPORTED;
#elif !defined CABLE_MODEM_ACTIVE
    return NOT_OK;
#else /*real driver */

/* do parameter checking here */
    if((buffer == NULL) || (connection_tag == NULL) || !length)
        return PARAMETER_ERROR;

/* insert CDI stuff here */

    return OK;
#endif /*real driver*/
}

HDI_STATUS HDICableModemSendDone(UBYTE *buffer, 
                                        USHORT length, 
                                        TAG connection_tag, 
                                        CM_NETWORK_STATUS *error)
{
    
#ifndef CABLE_MODEM_SUPPORTED
    return FEATURE_NOT_SUPPORTED;
#elif !defined CABLE_MODEM_ACTIVE
    return NOT_OK;
#else /*real driver */

/* do parameter checking here */
    if((buffer == NULL) || (connection_tag == NULL) || !length || (error == NULL))
        return PARAMETER_ERROR;

/* insert CDI stuff here */

    return OK;
#endif /*real driver*/
}

HDI_STATUS HDICableModemStatistics(CM_DEVICE_STATS *device_stats)
{
    
#ifndef CABLE_MODEM_SUPPORTED
    return FEATURE_NOT_SUPPORTED;
#elif !defined CABLE_MODEM_ACTIVE
    return NOT_OK;
#else /*real driver */

/* do parameter checking here */
    if(device_stats == NULL)
        return PARAMETER_ERROR;

/* insert CDI stuff here */

    return OK;
#endif /*real driver*/
}
HDI_STATUS HDICableModemSetMulticastList(UBYTE *pIpAddr, USHORT elems)
{
    
#ifndef CABLE_MODEM_SUPPORTED
    return FEATURE_NOT_SUPPORTED;
#elif !defined CABLE_MODEM_ACTIVE
    return NOT_OK;
#else /*real driver */

/* do parameter checking here */
    if(pIpAddr == NULL)
        return PARAMETER_ERROR;

/* insert CDI stuff here */

    return OK;
#endif /*real driver*/
}
HDI_STATUS HDICableModemIoctl(CM_IOCTL_DATA *ioctl_data)
{
    
#ifndef CABLE_MODEM_SUPPORTED
    return FEATURE_NOT_SUPPORTED;
#elif !defined CABLE_MODEM_ACTIVE
    return NOT_OK;
#else /*real driver */

/* do parameter checking here */
    if(ioctl_data == NULL)
        return PARAMETER_ERROR;

/* insert CDI stuff here */

    return OK;
#endif /*real driver*/
}
HDI_STATUS HDICableModemDown(void)
{
    
#ifndef CABLE_MODEM_SUPPORTED
    return FEATURE_NOT_SUPPORTED;
#elif !defined CABLE_MODEM_ACTIVE
    return NOT_OK;
#else /*real driver */

/* do parameter checking here */

/* insert CDI stuff here */

    return OK;
#endif /*real driver*/
}
HDI_STATUS HDICableModemSetForwardChannel(    CM_CABLE_STANDARD cable_standard, 
                                                    ULONG fdc_frequency, 
                                                    CM_FDC_RATE symbol_rate, 
                                                    BOOLEAN spectrum_invert)
{
    
#ifndef CABLE_MODEM_SUPPORTED
    return FEATURE_NOT_SUPPORTED;
#elif !defined CABLE_MODEM_ACTIVE
    return NOT_OK;
#else /*real driver */

/* do parameter checking here */
    switch(cable_standard){
    case CM_NONE:
    case CM_DVBRC:
    case CM_DOCSIS:
    case CM_EITHER:
        break;
    default:
        return PARAMETER_ERROR;
    }

    switch(symbol_rate){
    case CM_SYM_UNKNOWN:
    case CM_SYM_1500:
    case CM_SYM_3000:
    case CM_SYM_6000:
        break;
    default:
        return PARAMETER_ERROR;
    }

    if ((spectrum_invert != TRUE) && (spectrum_invert != FALSE))
        return PARAMETER_ERROR;

/* insert CDI stuff here */

    return OK;
#endif /*real driver*/
}

HDI_STATUS HDICableModemSetAlternateChannels(ULONG *fdc_frequencies, int frequency_count)
{
    
#ifndef CABLE_MODEM_SUPPORTED
    return FEATURE_NOT_SUPPORTED;
#elif !defined CABLE_MODEM_ACTIVE
    return NOT_OK;
#else /*real driver */

/* do parameter checking here */
    if((fdc_frequencies == NULL) || !frequency_count)
        return PARAMETER_ERROR;

/* insert CDI stuff here */

    return OK;
#endif /*real driver*/
}
HDI_STATUS HDICableModemSetSearchRange(    ULONG minlowerfrequency, 
                                                ULONG maxlowerfrequency, 
                                                BOOLEAN lowervalid, 
                                                ULONG minupperfrequency, 
                                                ULONG maxupperfrequency, 
                                                BOOLEAN uppervalid, 
                                                ULONG stepsize)
{
    
#ifndef CABLE_MODEM_SUPPORTED
    return FEATURE_NOT_SUPPORTED;
#elif !defined CABLE_MODEM_ACTIVE
    return NOT_OK;
#else /*real driver */

/* do parameter checking here */
    if ((lowervalid != TRUE) && (lowervalid != FALSE))
        return PARAMETER_ERROR;
    if ((uppervalid != TRUE) && (uppervalid != FALSE))
        return PARAMETER_ERROR;

/* insert CDI stuff here */

    return OK;
#endif /*real driver*/
}

/************************************* 
HDI DOCSIS CABLE function declarations
**************************************/

HDI_STATUS HDIDocsisCMInitialise(CM_TYPE *cable_modem, UBYTE *mac_address)
{
    
#ifndef CABLE_MODEM_SUPPORTED
    return FEATURE_NOT_SUPPORTED;
#elif !defined CABLE_MODEM_ACTIVE
    return NOT_OK;
#else /*real driver */

/* do parameter checking here */
    if((cable_modem == NULL) || (mac_address == NULL) )
        return PARAMETER_ERROR;

/* insert CDI stuff here */

    return OK;
#endif /*real driver*/
}
HDI_STATUS HDIDocsisCMOpen(BOOLEAN euroDOCSIS)
{
    
#ifndef CABLE_MODEM_SUPPORTED
    return FEATURE_NOT_SUPPORTED;
#elif !defined CABLE_MODEM_ACTIVE
    return NOT_OK;
#else /*real driver */

/* do parameter checking here */
    if ((euroDOCSIS != TRUE) && (euroDOCSIS != FALSE))
        return PARAMETER_ERROR;

/* insert CDI stuff here */

    return OK;
#endif /*real driver*/
}
HDI_STATUS HDIDocsisCMSend(UBYTE *buffer, USHORT length, SFID serviceFlowID)
{
    
#ifndef CABLE_MODEM_SUPPORTED
    return FEATURE_NOT_SUPPORTED;
#elif !defined CABLE_MODEM_ACTIVE
    return NOT_OK;
#else /*real driver */

/* do parameter checking here */
    if((buffer == NULL) || !length)
        return PARAMETER_ERROR;

/* insert CDI stuff here */

    return OK;
#endif /*real driver*/
}

HDI_STATUS HDIDocsisCMSendDone(    UBYTE *buffer,
                                        USHORT length,
                                        SFID serviceFlowID,
                                        CM_NETWORK_STATUS *error)
{
    
#ifndef CABLE_MODEM_SUPPORTED
    return FEATURE_NOT_SUPPORTED;
#elif !defined CABLE_MODEM_ACTIVE
    return NOT_OK;
#else /*real driver */

/* do parameter checking here */
    if((buffer == NULL) || !length || (error == NULL))
        return PARAMETER_ERROR;

/* insert CDI stuff here */

    return OK;
#endif /*real driver*/
}

HDI_STATUS HDIDocsisCMClose(SFID serviceFlowID)
{
    
#ifndef CABLE_MODEM_SUPPORTED
    return FEATURE_NOT_SUPPORTED;
#elif !defined CABLE_MODEM_ACTIVE
    return NOT_OK;
#else /*real driver */

/* do parameter checking here */

/* insert CDI stuff here */

    return OK;
#endif /*real driver*/
}
HDI_STATUS HDIDocsisCMSetMulticastList(UBYTE *pMACAddr, USHORT elems)
{
    
#ifndef CABLE_MODEM_SUPPORTED
    return FEATURE_NOT_SUPPORTED;
#elif !defined CABLE_MODEM_ACTIVE
    return NOT_OK;
#else /*real driver */

/* do parameter checking here */
    if(pMACAddr == NULL)
        return PARAMETER_ERROR;

/* insert CDI stuff here */

    return OK;
#endif /*real driver*/
}
HDI_STATUS HDIDocsisCMIoctl(CM_IOCTL_DATA *ioctl_data)
{
    
#ifndef CABLE_MODEM_SUPPORTED
    return FEATURE_NOT_SUPPORTED;
#elif !defined CABLE_MODEM_ACTIVE
    return NOT_OK;
#else /*real driver */

/* do parameter checking here */
    if(ioctl_data == NULL)
        return PARAMETER_ERROR;

/* insert CDI stuff here */

    return OK;
#endif /*real driver*/
}
HDI_STATUS HDIDocsisCMTLVFile(UBYTE *tlvParams, USHORT length)
{
    
#ifndef CABLE_MODEM_SUPPORTED
    return FEATURE_NOT_SUPPORTED;
#elif !defined CABLE_MODEM_ACTIVE
    return NOT_OK;
#else /*real driver */

/* do parameter checking here */
    if((tlvParams == NULL) || !length)
        return PARAMETER_ERROR;

/* insert CDI stuff here */

    return OK;
#endif /*real driver*/
}
HDI_STATUS HDIDocsisCMDown(void)
{
    
#ifndef CABLE_MODEM_SUPPORTED
    return FEATURE_NOT_SUPPORTED;
#elif !defined CABLE_MODEM_ACTIVE
    return NOT_OK;
#else /*real driver */

/* do parameter checking here */

/* insert CDI stuff here */

    return OK;
#endif /*real driver*/
}
HDI_STATUS HDIDocsisCMSnmpGet(SNMP_MIB MibType, USHORT MibSize, void *pMib)
{
    
#ifndef CABLE_MODEM_SUPPORTED
    return FEATURE_NOT_SUPPORTED;
#elif !defined CABLE_MODEM_ACTIVE
    return NOT_OK;
#else /*real driver */

/* do parameter checking here */
    if((MibType < docsIfDownstreamChannelEntry) || (MibType > vacmViewTreeFamilyEntry))
        return PARAMETER_ERROR;
    if(!MibSize || (pMib == NULL))
        return PARAMETER_ERROR;

/* insert CDI stuff here */

    return OK;
#endif /*real driver*/
}

HDI_STATUS HDIDocsisCMSnmpSet(    SNMP_MIB MibType,
                                        USHORT MibSize,
                                        void *pMib,
                                        SNMP_MODE rcmode)
{
    
#ifndef CABLE_MODEM_SUPPORTED
    return FEATURE_NOT_SUPPORTED;
#elif !defined CABLE_MODEM_ACTIVE
    return NOT_OK;
#else /*real driver */

/* do parameter checking here */
    if((MibType < docsIfDownstreamChannelEntry) || (MibType > vacmViewTreeFamilyEntry))
        return PARAMETER_ERROR;
    if(!MibSize || (pMib == NULL))
        return PARAMETER_ERROR;
    if((rcmode != SNMP_ADD_MODIFY) && (rcmode != SNMP_DELETE))
        return PARAMETER_ERROR;

/* insert CDI stuff here */

    return OK;
#endif /*real driver*/
}

HDI_STATUS HDIDocsisCMCableMacAddress    (UBYTE *mac_address)
{
    
#ifndef CABLE_MODEM_SUPPORTED
    return FEATURE_NOT_SUPPORTED;
#elif !defined CABLE_MODEM_ACTIVE
    return NOT_OK;
#else /*real driver */

/* do parameter checking here */
    if(mac_address == NULL)
        return PARAMETER_ERROR;

/* insert CDI stuff here */

    return OK;
#endif /*real driver*/
}
HDI_STATUS HDIDocsisCMEthernetMacAddress    (UBYTE *mac_address)
{
    
#ifndef CABLE_MODEM_SUPPORTED
    return FEATURE_NOT_SUPPORTED;
#elif !defined CABLE_MODEM_ACTIVE
    return NOT_OK;
#else /*real driver */

/* do parameter checking here */
    if(mac_address == NULL)
        return PARAMETER_ERROR;

/* insert CDI stuff here */

    return OK;
#endif /*real driver*/
}
HDI_STATUS HDIDocsisCMUSBMacAddress        (UBYTE *mac_address)
{
    
#ifndef CABLE_MODEM_SUPPORTED
    return FEATURE_NOT_SUPPORTED;
#elif !defined CABLE_MODEM_ACTIVE
    return NOT_OK;
#else /*real driver */

/* do parameter checking here */
    if(mac_address == NULL)
        return PARAMETER_ERROR;

/* insert CDI stuff here */

    return OK;
#endif /*real driver*/
}
