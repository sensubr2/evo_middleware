/*******************************************************************************
* Copyright (C), 2003-2012, Shenzhen State Micro Technology Co., Ltd.(SMiT)
*                        All rights reserved
* File name:    hal_flash.h
* Author:       Li XiaoBin
* Version:      1.0
* Date:         2012-01-12
* Description:  SM1670 HAL driver of flash, list all of the support Flash APIs.
* History:
*               Li XiaoBin 2011-01-12  v1.0 created
*******************************************************************************/
#ifndef __HAL_FLASH_H__
#define __HAL_FLASH_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include <cyg/kernel/kapi.h>
#include <cyg/hal/hal_tables.h>
#include <cyg/io/flash_dev.h>
#include <cyg/io/flash.h>

#include "hal_types.h"

#define HAL_FLASH_TIMEOUT_TERMINAL                  (0x600000)
#define HAL_FLASH_TIMEOUT_TO_SUSPEND                (0x30000)

/*Flash Manufacturer ID*/
#define FLASH_SPANSION_ID                           (0x0001)
#define FLASH_NUMONYX_ID                            (0x0020)
#define FLASH_SST_ID                                (0x00BF)
#define FLASH_MXIC_ID                               (0x00C2)
#define FLASH_GIGADEVICE_ID                         (0x00C8)
#define FLASH_WINBOND_ID                            (0x00EF)
#define FLASH_EON_ID                                (0x001C) 

/*The max frequencey of which "SPI Flash" used interface SPI*/
#define FLASH_MAX_SPI_CLK                           (50000000)
/*The general frequency of which "SPI Flash" used interface SPI */
#define FLASH_GEN_SPI_CLK                           (35000000)

#ifdef __cplusplus
}
#endif

#endif /*__HAL_FLASH_H__*/

