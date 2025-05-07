/*******************************************************************************
* Copyright (C), 2003-2012, Shenzhen State Micro Technology Co., Ltd.(SMiT)
*                        All rights reserved
* File name:    hal_flash_en25q128.h
* Author:       chenqi
* Version:      1.0
* Date:         2013-05-17
* Description:  SM1670 hal driver of flash Eon en25q128, Flash APIs head file.
* History:
*               chenqi 2013-05-17  v1.0 created
*******************************************************************************/
#ifndef __HAL_FLASH_EON_EN25Q128_H__
#define __HAL_FLASH_EON_EN25Q128_H__
#ifdef __cplusplus
extern "C"
{
#endif

#include <cyg/kernel/kapi.h>
#include "hal_flash.h"

#define FLASH_EON_EN25Q128_ID               (0x3018)
#define FLASH_EON_EN25QH128A_ID             (0x7018)

int     hal_flash_eon_en25q128_init(struct cyg_flash_dev* dev);

size_t  hal_flash_eon_en25q128_query(struct cyg_flash_dev* dev, 
                                         void* data, size_t size)
__attribute__ ((section (".2ram.hal_flash_eon_en25q128_query")));


int     hal_flash_eon_en25q128_erase_block(struct cyg_flash_dev* dev, 
                                           cyg_flashaddr_t       block_base)
__attribute__ ((section (".2ram.hal_flash_eon_en25q128_erase_block")));

int     hal_flash_eon_en25q128_program(struct cyg_flash_dev* dev, 
                                    cyg_flashaddr_t base, const void* data,  
                                    size_t size)
__attribute__ ((section (".2ram.hal_flash_eon_en25q128_program")));


#ifdef __cplusplus
}
#endif
#endif /*__HAL_FLASH_EON_EN25Q128_H__*/


