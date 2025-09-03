/****************************************************************************
 *     Copyright (c) 2008-2009, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: hdienet_stubs.c $
 * $brcm_Revision: cnovak_NDS_HDI4_M3/1 $
 * $brcm_Date: 4/28/09 10:57a $
 *
 * Module Description:
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/stubs/hdienet_stubs.c $
 * 
 * cnovak_NDS_HDI4_M3/1   4/28/09 10:57a cnovak
 * CSP226608: Add API stubs
 * 
 * cnovak_NDS_HDI4_M3/1   4/27/09 5:51p cnovak
 * CSP226608: Add enet driver stubs.
 * 
 ***************************************************************************/

#include "type.h"
#include "hditype.h"
#include "hdiether.h"
#include "hdievent.h"

#include "bstd.h"
#include "bkni.h"
#include "bdbg.h"


BDBG_MODULE(hdienet);

/****************************************************************************
    Defines and Constants
****************************************************************************/

/****************************************************************************
    Structures 
****************************************************************************/

/****************************************************************************
    Static Function Prototypes
****************************************************************************/

/****************************************************************************
    Component Context
****************************************************************************/

/****************************************************************************
    Initialize the hardware. Can be called more than once
****************************************************************************/
HDI_STATUS 
HDIEthernetInitialise(UBYTE *mac_address)
{
    return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIEthernetOpen(void)
{
    return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIEthernetClose(void)
{
    return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
    Caller supplies a single enet frame with space for the CRC (not provided)
****************************************************************************/
HDI_STATUS 
HDIEthernetSend(UBYTE *buffer, USHORT length)
{
    return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIEthernetSendDone(UBYTE *buffer, USHORT length, EN_NETWORK_STATUS *error)
{
    return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIEthernetSetMulticastList(UBYTE *pMACAddr, USHORT elems)
{
    return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIEthernetIoctl(EN_IOCTL_DATA *ioctl_data)
{
    return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIEthernetStats(EN_STAT_DATA *statistics)
{
    return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIEthernetDown(void)
{
    return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}



