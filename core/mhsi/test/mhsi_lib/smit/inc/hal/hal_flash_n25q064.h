/*******************************************************************************
* Copyright (C), 2003-2012, Shenzhen State Micro Technology Co., Ltd.(SMiT)
*                        All rights reserved
* File name:    hal_flash_n25q064.h
* Author:       Li XiaoBin
* Version:      1.0
* Date:         2012-01-12
* Description:  SM1670 hal driver of flash NUMONYX N25Q064, Flash APIs head file.
* History:
*               Li XiaoBin 2011-01-12  v1.0 created
*******************************************************************************/
#ifndef __HAL_FLASH_NUMONYX_N25Q064_H__
#define __HAL_FLASH_NUMONYX_N25Q064_H__
#ifdef __cplusplus
extern "C"
{
#endif

#include <cyg/kernel/kapi.h>
#include "hal_flash.h"

#define FLASH_NUMONYX_N25Q064_ID                    (0xBA17)


int      hal_flash_numonyx_n25q064_init(struct cyg_flash_dev* dev);

size_t   hal_flash_numonyx_n25q064_query(struct cyg_flash_dev* dev, 
                                    void* data, size_t size)
__attribute__ ((section (".2ram.hal_flash_numonyx_n25q064_query"))); 


int      hal_flash_numonyx_n25q064_erase_block(struct cyg_flash_dev* dev, 
                                    cyg_flashaddr_t block_base)
__attribute__ ((section (".2ram.hal_flash_numonyx_n25q064_block")));

int      hal_flash_numonyx_n25q064_program(struct cyg_flash_dev* dev, 
                                    cyg_flashaddr_t base, const void* data,  
                                    size_t size)
__attribute__ ((section (".2ram.hal_flash_numonyx_n25q064_program")));


#ifdef __cplusplus
}
#endif
#endif /*__HAL_FLASH_NUMONYX_N25Q064_H__*/

