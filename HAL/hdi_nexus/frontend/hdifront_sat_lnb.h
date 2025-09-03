/***************************************************************************
 *  Copyright (c) 2004-2011, Broadcom Corporation
 *  All Rights Reserved
 *  Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: hdifront_sat_lnb.h $
 * $brcm_Revision: 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/ksk_97358_NDS_HDI4_M3.1/2 $
 * $brcm_Date: 10/20/11 4:10p $
 *
 * Module Description: 
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/frontend/hdifront_sat_lnb.h $
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/ksk_97358_NDS_HDI4_M3.1/2   10/20/11 4:10p ksk
 * CSP461852: Added LNBP fault recovery.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/ksk_97358_NDS_HDI4_M3.1/1   10/20/11 3:08a ksk
 * CSP461852: Added LNB fault check.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/cnovak_NDS_HDI4_M3/1   4/29/09 3:56p cnovak
 * CSP226228: Move towards a standard naming convention for our functions.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/ksk_NDS_HDI4_M3_client/1   2/15/09 10:08p ksk
 * CSP209638: To fit hdifront_sat_lnb.h to nexus
 * 
 *
 ***************************************************************************/

#ifndef _HDI_FRONT_END_SATELLITE_LNB_
#define _HDI_FRONT_END_SATELLITE_LNB_

#include "type.h"      /* DEVICE_NO */
#include "hdifront.h"  /* POLARISATION */

/****************************************************************************
****************************************************************************/
HDI_STATUS
BCMFRONT_InitLNB(DEVICE_NO device_no);

/****************************************************************************
****************************************************************************/
HDI_STATUS
BCMFRONT_EnableLNB(DEVICE_NO device_no, POLARISATION signal_polarisation);

/****************************************************************************
****************************************************************************/
HDI_STATUS
BCMFRONT_DisableLNB(DEVICE_NO device_no);

/****************************************************************************
****************************************************************************/
BOOLEAN 
BCMFRONT_GetLnbFault(DEVICE_NO device_no);

/****************************************************************************
****************************************************************************/
void 
BCMFRONT_RecoverLnbFault(DEVICE_NO device_no);


#endif /* !defined( _HDI_FRONT_END_SATELLITE_LNB_ ) */
