/****************************************************************************
 *     Copyright (c) 1998-2008, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: hdimisc.c $
 * $brcm_Revision: 97454_NDS_HDI4_Integration/agadre_97454_NDS_HDI4/1 $
 * $brcm_Date: 3/28/08 10:01a $
 *
 * Module Description:
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/stubs/hdimisc.c $
 * 
 * 97454_NDS_HDI4_Integration/agadre_97454_NDS_HDI4/1   3/28/08 10:01a agadre
 * CSP155395: Move the XTVFS functions out to the hx_vcr_stub.c file
 * 
 * cnovak_97454_NDS_HDI4/1   9/27/07 2:28p cnovak
 * CSP115844: Initial checkin.
 * 
 ***************************************************************************/

#include "ucos.h"
#include "type.h"
#include "hditype.h"
#include "hdihsdat.h"
#include "hdicntct.h"

#include "bstd.h"
#include "bdbg.h"
#include "bkni.h"

BDBG_MODULE(hdimisc);

/****************************************************************************
    Global Variables
****************************************************************************/

/****************************************************************************
****************************************************************************/
HDI_STATUS
HDIEnableHighSpeedData(BOOLEAN enable)
{
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS
HDISetContact(CONTACTS contact_id, BOOLEAN  closed)
{
    return FEATURE_NOT_SUPPORTED;
}


