/*******************************************************************************
* Copyright (C), 2003-2012, Shenzhen State Micro Technology Co., Ltd.(SMiT)
*                        All rights reserved
* File name:    hal_flash_mx25l6406e.h
* Author:       Li XiaoBin
* Version:      1.0
* Date:         2012-01-12
* Description:  SM1670 hal driver of flash MXIC mx25l6406e, Flash APIs head file.
* History:
*               Li XiaoBin 2011-01-12  v1.0 created
*******************************************************************************/
#ifndef __HAL_FLASH_MXIC_MX25L6406E_H__
#define __HAL_FLASH_MXIC_MX25L6406E_H__
#ifdef __cplusplus
extern "C"
{
#endif

#include <cyg/kernel/kapi.h>
#include "hal_flash.h"

#define FLASH_MXIC_MX25L6406F_ID                    (0x2017)
#define FLASH_MXIC_MX25L12835F_ID                   (0x2018)
#define FLASH_MXIC_MX25L12855F_ID                   (0x2618)

int     hal_flash_mxic_mx25l6406e_init(struct cyg_flash_dev* dev);

size_t  hal_flash_mxic_mx25l6406e_query(struct cyg_flash_dev* dev, 
                                         void* data, size_t size)
__attribute__ ((section (".2ram.hal_flash_mxic_mx25l6406e_query"))); 


int     hal_flash_mxic_mx25l6406e_erase_block(struct cyg_flash_dev* dev, 
                                               cyg_flashaddr_t       block_base)
__attribute__ ((section (".2ram.hal_flash_mxic_mx25l6406e_erase_block")));

int     hal_flash_mxic_mx25l6406e_program(struct cyg_flash_dev* dev, 
                                    cyg_flashaddr_t base, const void* data,  
                                    size_t size)
__attribute__ ((section (".2ram.hal_flash_mxic_mx25l6406e_program")));


#ifdef __cplusplus
}
#endif
#endif /*__HAL_FLASH_MXIC_MX25L6406E_H__*/

