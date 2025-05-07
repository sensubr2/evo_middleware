/*******************************************************************************
* Copyright (C), 2003-2012, Shenzhen State Micro Technology Co., Ltd.(SMiT)
*                        All rights reserved
* File name:    hal_flash_39vfxxx.h
* Author:       Li XiaoBin
* Version:      1.0
* Date:         2012-01-12
* Description:  SM1670 HAL driver of SST 39VFxxx flash, the API head file.
* History:
*               Li XiaoBin 2011-01-12  v1.0 created
*******************************************************************************/
#ifndef __SST39VF_320X_H__
#define __SST39VF_320X_H__
#ifdef __cplusplus
extern "C"
{
#endif

#include "hal_flash.h"

#define FLASH_SST39VF3201_ID                0x235B
#define FLASH_SST39VF3201B_ID               0x235D
#define FLASH_SST39VF3202B_ID               0x235C
#define FLASH_SST39XX160_ID                 0x2782
#define FLASH_SST39VF1601_ID                0x234B

int    hal_flash_sst39vfxxx_init(struct cyg_flash_dev* dev);


size_t hal_flash_sst39vfxxx_flash_query(struct cyg_flash_dev* dev, 
                                         void*                data, 
                                         size_t               len)                                         
__attribute__ ((section (".2ram.sst39vfxxx_flash_query")));

int    hal_flash_sst39vfxxx_erase_block(struct cyg_flash_dev* dev, 
                                      cyg_flashaddr_t         block_base)
__attribute__ ((section (".2ram.sst39vfxxx_erase_block")));

int    hal_flash_sst39vfxxx_program(struct cyg_flash_dev* dev, 
                                  cyg_flashaddr_t       base, 
                                  const void*           data,  
                                  size_t                size)
__attribute__ ((section (".2ram.sst39vfxxx_program")));



#ifdef __cplusplus
}
#endif
#endif

