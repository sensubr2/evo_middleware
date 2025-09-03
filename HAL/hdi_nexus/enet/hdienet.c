/****************************************************************************
 *     Copyright (c) 2008-2011, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: hdienet.c $
 * $brcm_Revision: NDS_HDI4_M3_Int/ksk_97358_NDS_HDI4_M3.1/1 $
 * $brcm_Date: 9/8/11 11:19p $
 *
 * Module Description:
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/enet/hdienet.c $
 * 
 * NDS_HDI4_M3_Int/ksk_97358_NDS_HDI4_M3.1/1   9/8/11 11:19p ksk
 * CSP454145: Adding api but it will retunr FEATURE_NOT_SUPPORTED.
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
#if 0
typedef struct {

} BCMENET_Context;

static BCMENET_Context gEnetContext;
static BCMENET_Context * g_pEnet = NULL;
#endif

/****************************************************************************
	Initialize the hardware. Can be called more than once
****************************************************************************/
HDI_STATUS 
HDIEthernetInitialise(UBYTE *mac_address)
{
#if 0
    if (g_pEnet != NULL) {
        return OK;
    }
    
    g_pEnet = &gEnetContext;
    BKNI_Memset(g_pEnet, 0x00, sizeof(*g_pEnet));
#endif    
    
    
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

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIEthernetRemoveMulticastList(UBYTE *pMACAddr, USHORT elems)
{
	return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}


HDI_STATUS HDIGetEthernetCapability(EN_CAPABILITY *capability_p)
{
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIEthernetGetMulticastList(UBYTE *pMACAddr, USHORT max_elems, USHORT *elems_p)
{
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIEthernetSetIPVersion(EN_VERSION version)
{
    return FEATURE_NOT_SUPPORTED;
}




