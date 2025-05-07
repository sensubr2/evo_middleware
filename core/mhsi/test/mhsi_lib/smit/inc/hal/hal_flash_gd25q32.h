/*******************************************************************************
* Copyright (C), 2003-2012, Shenzhen State Micro Technology Co., Ltd.(SMiT)
*                        All rights reserved
* File name:    hal_flash_gd25q32.h
* Author:       Li XiaoBin
* Version:      1.0
* Date:         2012-01-12
* Description:  SM1670 hal driver of flash GD25Q32, Flash APIs head file.
* History:
*               Li XiaoBin 2011-01-12  v1.0 created
*******************************************************************************/
#ifndef __HAL_FLASH_GIGADEVICE_QD25Q32_H__
#define __HAL_FLASH_GIGADEVICE_QD25Q32_H__
#ifdef __cplusplus
extern "C"
{
#endif

#include <cyg/kernel/kapi.h>
#include "hal_flash.h"

#define FLASH_GIGADEVICE_GD25Q32_ID                     (0x0015)
#define FLASH_GIGADEVICE_GD25Q32_SIZE                   (4*1024*1024)

#define FLASH_GIGADEVICE_FREQUENCY                      100000000 /**< 100MHz*/



/**
 * @brief   The GigaDevice QD25Q32 SPI Flash initialize
 * @param   dev [IN][OUT] The property of Flash device. 
 * @retval  HAL_FLASH_ERR_OK, Initialized is successed.
 * @retval  Others, Initialized is failed.
 * @remarks When the initialized is successed, the QD25Q32 should working with
 *          SSPM of SM1670. Otherwise, there are some error.
 */
int      hal_flash_gigadevice_gd25q32_init(struct cyg_flash_dev* dev);

/**
 * @brief   Query the Flash Manufacturer ID and Device ID
 * @param   dev  [IN]    The property of Flash device.
 * @param   data [OUT]   The buffer which used storing Manufacturer ID and Device ID
 * @param   size [IN}    The number of bytes of data, typically the size is 4 bytes.
 * @return  HAL_FLASH_ERR_OK, Query is successed.
 * @retval  Others, Query is failed.
 * @remarks "__attribute__" is used for XIP (execute in place, excute in flash)
 *          Which put this function in a specific section "2ram", When ecos is booting,
 *          the ecos relocate the section "2ram" from flash to RAM.
 */
size_t  hal_flash_gigadevice_gd25q32_query(struct cyg_flash_dev* dev,
                                           void*                 data, 
                                           size_t                size)
__attribute__ ((section (".2ram.hal_flash_gigadevice_gd25q32_query")));

/**
 * @brief   Erase the Flash block.
 * @param   dev  [IN]    The property of Flash device.
 * @param   block_base   The start address of flash block which wanna erased.
 * @return  HAL_FLASH_ERR_OK, Query is successed.
 * @retval  Others, Query is failed.
 * @remarks "__attribute__" is used for XIP (execute in place, excute in flash)
 *          Which put this function in a specific section "2ram", When ecos is booting,
 *          the ecos relocate the section "2ram" from flash to RAM.
 */
int      hal_flash_gigadevice_gd25q32_erase_block(struct cyg_flash_dev* dev,
                                                  cyg_flashaddr_t       block_base)
__attribute__ ((section (".2ram.hal_flash_gigadevice_gd25q32_erase_block")));

/**
 * @brief   Program data to flash
 * @param   dev  [IN]    The property of Flash device.
 * @param   base         The start address of flash memory will program.
 * @param   data         The data which used to program to flash.
 * @param   size         The number of bytes of data, word align or page align
 *                       is not necessarily for this function, which aligned in
 *                       the internal.
 * @return  HAL_FLASH_ERR_OK, Query is successed.
 * @retval  Others, Query is failed.
 * @remarks "__attribute__" is used for XIP (execute in place, excute in flash)
 *          Which put this function in a specific section "2ram", When ecos is booting,
 *          the ecos relocate the section "2ram" from flash to RAM.
 */
int      hal_flash_gigadevice_gd25q32_program(struct cyg_flash_dev* dev,
                                              cyg_flashaddr_t       base, 
                                              const void*           data,
                                              size_t                size)
__attribute__ ((section (".2ram.hal_flash_gigadevice_gd25q32_program")));


#ifdef __cplusplus
}
#endif
#endif /*__HAL_FLASH_GIGADEVICE_QD25Q32_H__*/

