/****************************************************************************
*   Copyright (c) 2005-2009, Broadcom Corporation
*   All Rights Reserved
*   Confidential Property of Broadcom Corporation
*
*   THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
*   AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
*   EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Revision: 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/4 $
 * $brcm_Date: 4/29/09 3:57p $
 *
 * Module Description: 
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/still/hdistill_impl.h $
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/4   4/29/09 3:57p cnovak
 * CSP226228: Move towards a standard naming convention for our functions.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/3   9/9/08 10:20a cnovak
 * CSP179517: Add HDISTILL_DisableDecoder.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/2   9/9/08 9:53a cnovak
 * CSP179517: Add HDISTILL_EnableDecoder.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/1   9/2/08 1:18p cnovak
 * CSP179517: Porting still to Nexus.
 * 
 * cnovak_97454_NDS_HDI4/2   9/17/07 6:21p cnovak
 * CSP114793: Working on initial check-in
 * 
 ***************************************************************************/

#ifndef _HDI_STILL_IMPLEMENTATION_
#define _HDI_STILL_IMPLEMENTATION_

#include "type.h"
#include "hditype.h"

/****************************************************************************
	Initialize the StillPlane driver
****************************************************************************/
HDI_STATUS 
BCMSTILL_Init(void);

/****************************************************************************
    Enable the decoder and associate it with an xconnection. The decoder 
    value should already be qualified
****************************************************************************/
HDI_STATUS 
BCMSTILL_EnableDecoder(XCONNECTION xconn, DEVICE_NO decoder);

/****************************************************************************
    Disable the decoder. Decoder number should already be qualified.
****************************************************************************/
HDI_STATUS 
BCMSTILL_DisableDecoder(DEVICE_NO decoder);

#endif /* !defined( _HDI_STILL_IMPLEMENTATION_ ) */


