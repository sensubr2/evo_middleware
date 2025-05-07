/*******************************************************************************
* Copyright (C), 2003-2012, Shenzhen State Micro Technology Co., Ltd.(SMiT)
*                        All rights reserved
* File name:    hal_flash_s25fl032p.h
* Author:       Li XiaoBin
* Version:      1.0
* Date:         2012-01-12
* Description:  SM1670 hal driver of flash S25FL032P, Flash APIs head file.
* History:
*               Li XiaoBin 2011-01-12  v1.0 created
*******************************************************************************/
#ifndef __HAL_FLASH_SPANSION_S25FL032P_H__
#define __HAL_FLASH_SPANSION_S25FL032P_H__
#ifdef __cplusplus
extern "C"
{
#endif

#include <cyg/kernel/kapi.h>
#include "hal_flash.h"
#include "hal_flash_gd25q32.h"

#define FLASH_SPANSION_S25FL032P_ID                     (0x0015)
#define FLASH_SPANSION_S25FL064P_ID                     (0x0016)
#define FLASH_SPANSION_S25FL128S_ID                     (0x0017)

int     hal_flash_spansion_s25fl032p_init(struct cyg_flash_dev* dev);

size_t  hal_flash_spansion_s25fl032p_query(struct cyg_flash_dev* dev,
                                    void* data, size_t size);


int     hal_flash_spansion_s25fl032p_erase_block(struct cyg_flash_dev* dev,
                                                  cyg_flashaddr_t      block_base)
__attribute__ ((section (".2ram.hal_flash_spansion_s25fl032p_erase_block")));

int     hal_flash_spansion_s25fl032p_program(struct cyg_flash_dev* dev,
                                    cyg_flashaddr_t base, const void* data,
                                    size_t size)
__attribute__ ((section (".2ram.hal_flash_spansion_s25fl032p_program")));



#ifdef __cplusplus
}
#endif
#endif /*__HAL_FLASH_GIGADEVICE_QD25Q32_H__*/

