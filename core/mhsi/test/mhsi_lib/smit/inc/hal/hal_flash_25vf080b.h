/*******************************************************************************
* Copyright (C), 2003-2012, Shenzhen State Micro Technology Co., Ltd.(SMiT)
*                        All rights reserved
* File name:    hal_flash_25vf080b.h
* Author:       Li XiaoBin
* Version:      1.0
* Date:         2012-01-12
* Description:  SM1670 hal driver of flash SST 25VF080B, Flash APIs head file.
* History:
*               Li XiaoBin 2011-01-12  v1.0 created
*******************************************************************************/
#ifndef __HAL_FLASH_SST_25VF080B_H__
#define __HAL_FLASH_SST_25VF080B_H__
#ifdef __cplusplus
extern "C"
{
#endif

#include "hal_flash.h"

#define FLASH_SST_25VF080B_ID               (0x258E)

#define FLASH_SST_FREQUENCY                 (25000000) /**< 25MHz*/
#define FLASH_SST_FREQUENCY_HIGH_SPEED      (50000000) /**< 50MHz*/


int     hal_flash_sst25vf080b_init(struct cyg_flash_dev* dev);

size_t  hal_flash_sst25vf080b_query(struct cyg_flash_dev* dev, 
                                    void*                 data, 
                                     size_t               size)
__attribute__ ((section (".2ram.hal_flash_sst25vf080b_query"))); 

int     hal_flash_sst25vf080b_erase_block(struct cyg_flash_dev* dev, 
                                           cyg_flashaddr_t       block_base)
__attribute__ ((section (".2ram.hal_flash_sst25vf080b_erase_block")));

int     hal_flash_sst25vf080b_program(struct cyg_flash_dev*    dev, 
                                      cyg_flashaddr_t          base, 
                                      const void*              data,  
                                      size_t                   size)
__attribute__ ((section (".2ram.hal_flash_sst25vf080b_program")));


#ifdef __cplusplus
}
#endif
#endif /*__HAL_FLASH_SST_25VF080B_H__*/

