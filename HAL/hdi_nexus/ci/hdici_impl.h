/****************************************************************************
 *  Copyright (c) 2005-2009, Broadcom Corporation
 *  All Rights Reserved
 *  Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 *  $brcm_Workfile: hdici_impl.h $
 *  $brcm_Revision: 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/M3_NDS_HDI4/1 $
 *  $brcm_Date: 7/1/09 8:46a $
 *
 *  Module Description:
 *
 *  Revision History:
 *
 *  $brcm_Log: /HDI/Hdi_4/ci/hdici_impl.h $
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/M3_NDS_HDI4/1   7/1/09 8:46a agadre
 * CSP240381: Update public declarations.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/1   6/22/09 3:47p cnovak
 * CSP238379: Correct the name of our driver init function.
 * 
 * cnovak_97454_NDS_HDI4/1   9/26/07 2:18p cnovak
 * CSP115844:
 * 
 ***************************************************************************/

#ifndef _HDICI_IMPLEMENTATION_
#define _HDICI_IMPLEMENTATION_

/****************************************************************************
****************************************************************************/
HDI_STATUS 
BCMCI_Init(void);


typedef void (*BCMCI_Callback)(void *context, int param);     
void BCMCI_RegisterCardCallback(BCMCI_Callback callback, void *context);

#endif




