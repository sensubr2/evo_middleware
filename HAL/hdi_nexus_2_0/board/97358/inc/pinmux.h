/***************************************************************************
 *     Copyright (c) 2003-2011, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: pinmux.h $
 * $brcm_Revision: 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/1 $
 * $brcm_Date: 10/21/11 7:56p $
 *
 * Module Description: This file contains Broadcom NDS ICAM client
 *                     HDI driver.
 *                                                    
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/board/97358/inc/pinmux.h $
 * 
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/1   10/21/11 7:56p ksk
 * CSP466592: Supported alternative pinmux setting
 * 
 * sureshkn_97358_NDS_HDI4_M3.1/1   8/16/11 7:11p sureshkn
 * CSP447275: Port Nexus based HDI4 for 7358
 * 
 * M3_NDS_HDI4/1   7/1/09 8:29a agadre
 * CSP240381: Add gpio and pinmux function declarations.
 * 
 *
 ***************************************************************************/
 
 /****************************************************************************
 ****************************************************************************/
BERR_Code
BSPCFG_Pinmux_SetAlternative(uint32_t typeAndPin, uint8_t alternativePinValue);

/****************************************************************************
****************************************************************************/
void bspSetSmartcardPinmux(BREG_Handle   regHandle, uint32_t ucSmartCardSlot);

