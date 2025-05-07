/*******************************************************************************
* Copyright (C), 2003-2012, Shenzhen State Micro Technology Co., Ltd.(SMiT)
*                        All rights reserved
* File name:    hal_ebi_reg.h
* Author:       Li XiaoBin
* Version:      1.0
* Date:         2012-01-12
* Description:  SM1670 HAL driver EBI, list EBI APIs.
* History:
*               Li XiaoBin 2011-01-12  v1.0 created
*******************************************************************************/
#ifndef __HAL_EBI_H__
#define __HAL_EBI_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include "hal_types.h"

#define HAL_EBI_ENABLE_SCRAMBLED        0   /**< EBI data and address scramble enable flag*/
#define HAL_EBI_BANK_MAX_NUM            3
#define HAL_EBI_BANK_SIZE               (0x800000)

/*Return value*/
#define HAL_EBI_OK                      0   /**< EBI function executed successed*/
#define HAL_EBI_ERROR                   1   /**< EBI rgister have some errors*/
#define HAL_EBI_INVALID_INPUT           2   /**< EBI function executed failed, input argumnet error*/
   
enum ebi_cmd_type
{
    HAL_EBI_CMD_PROGRAM,
    HAL_EBI_CMD_OTHERS,
    HAL_EBI_CMD_INVALID
} ;

struct ebi_access_sequence
{
    uint32_t    addr;
    uint32_t    data;

} ;

struct ebi_cfg
{
    uint32_t    bank;
    uint32_t    bank_base_addr;
} ;

typedef void* hal_ebi_handle_t;

/**
 * @brief               Initialize the EBI with the configuration
 * @retval              0, EBI of SM1670 initialize failed.
 * @retval              others, EBI initialize OK. 
 * @remarks             When EbI initialize OK, which EBI marked as a used
                        interface, until call "hal_ebi_destroy()" release it.
 */
hal_ebi_handle_t hal_ebi_init(struct ebi_cfg* cfg);


/**
 * @brief               Setup the flash "software command sequence" and Send them to flash.
 * @param bank_num      [IN] The device start address 
 * @param cmds          [IN] The flash software commands sequence list
 * @param num           [IN] The number of flash software commands
 * @param scramble_flag [IN] The flag which decide whether need enable data and address scramble.
 * @remarks             The cmds of "flash software command sequence" copy from 
                        flash datasheet, and the addr have been  
 */
int32_t hal_ebi_cmd_set(uint32_t addr, 
                        const struct ebi_access_sequence* cmds, 
                        int32_t num,
                        enum ebi_cmd_type type)
__attribute__ ((section (".2ram.hal_ebi_cmd_set")));

/**
 * @brief               Destroy EBI interface
 * @retval              0, EBI of SM1670 destroy OK.
 * @retval              others, EBI destroy Failed. 
 * @remarks             When EbI initialize OK, which EBI marked as a used
                        interface, until call "hal_ebi_destroy()" release it.
 */
int32_t hal_ebi_destroy(hal_ebi_handle_t handle);


#ifdef __cplusplus
}
#endif

#endif /*__HAL_EBI_H__*/

