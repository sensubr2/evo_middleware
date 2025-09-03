/***************************************************************************
 *     Copyright (c) 2003-2011, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: gpio.c $
 * $brcm_Revision: sureshkn_97358_NDS_HDI4_M3.1/1 $
 * $brcm_Date: 8/16/11 7:08p $
 *
 * Module Description: This file contains Broadcom NDS ICAM client
 *                     HDI driver.
 *                                                    
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/board/97358/bsp/gpio.c $
 * 
 * sureshkn_97358_NDS_HDI4_M3.1/1   8/16/11 7:08p sureshkn
 * CSP447275: Port Nexus based HDI4 for 7358
 * 
 * M3_NDS_HDI4/1   7/1/09 8:24a agadre
 * CSP240381: Add gpio and pinmux programming to the bsp directory.
 * 
 *
 ***************************************************************************/
#include "bstd.h"
#include "bdbg.h"
#include "bchp_gio.h"

BDBG_MODULE(bspgpio); 

void bspSetSmartcardGpio(BREG_Handle   regHandle)
{
    uint32_t    ulVal = 0;

    /* Set IO Direction for the GPIO used to control 5v/~3V in TDA8024 */
    /* GIO_IODIR_HI[GPIO_60] */    
    ulVal = BREG_Read32 (regHandle,  BCHP_GIO_IODIR_HI);    
    ulVal &=  ~( 1 << (60 -32));    
    BREG_Write32 (regHandle, BCHP_GIO_IODIR_HI, ulVal );
}
 
