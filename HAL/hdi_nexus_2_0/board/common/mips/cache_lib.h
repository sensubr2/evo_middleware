/***************************************************************************
 *     Copyright (c) 2012-2011, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: cache_lib.h $
 * $brcm_Revision: Hydra_Software_Devel/1 $
 * $brcm_Date: 4/28/11 1:38p $
 *
 * Module Description:
 *
 * Revision History:
 *
 * $brcm_Log: /rockford/bsp/bcm97358/no-os/src/sde/cache_lib.h $
 * 
 * Hydra_Software_Devel/1   4/28/11 1:38p jkim
 * SWCFE-507: Initial file
 * 
 * Bsp_Software_Devel/1   10/22/07 4:39p farshidf
 * PR36360: New BSP code
 *

***************************************************************************/

#ifndef __CACHE_LIB_H__
#define __CACHE_LIB_H__

void    cache_init (void);
void    clear_all_d (void);
void    invalidate_d_cache (uint32_t address, uint32_t size);
void    clear_d_cache (uint32_t address, uint32_t size);
void    flush_d_cache (uint32_t address, uint32_t size);



#endif