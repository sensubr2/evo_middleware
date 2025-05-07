/*******************************************************************************
* Copyright (C), 2003-2011, State Micro Technology Co., Ltd.(SMiT)
*                           All rights reserved
* File name:    hal_spi.h
* Author:       Li XiaoBin
* Version:      2.0
* Date:         2012-01-04
* Description:  The operations of SM1670 SSPM module.
* History:
*               1.0, Li Xiao Bin, 2011-11-25, To created.
*               2.0, Li Xiao Bin, 2012-01-04, To change the code style accord    
                with《研发中心软件编码规范》.
*******************************************************************************/

#ifndef __HAL_SPI_H__
#define __HAL_SPI_H__
#ifdef __cplusplus
extern "C"
{
#endif

#include "hal_types.h"

#define HAL_SPI_DEBUG                                      (0)

#define HAL_SPI_ERR_OK                                     ( 0)    
#define HAL_SPI_ERR_TIMEOUT                                (-1)
#define HAL_SPI_ERR_RX                                     (-2)
#define HAL_SPI_ERR_INPUT                                  (-3)
#define HAL_SPI_ERR_BRG2REG                                (-4)

#define HAL_SPI_MEMORY_ADDRESS_DEFALUT                     (0x02000000)

/**
 * The max value of timeout used to exit from hardware error.
 */
#define SSPM_TIMEOUT_MAX                                   (0x50000)

typedef uint32_t sspm_clock_t;      /**< Clock unit: Hz*/

/**
 * The chip select sign
 */
enum sspm_ssel
{
    SSPM_SSEL0,
    SSPM_SSEL1,
    SSPM_SSEL_INVALID
    
} ;

/**
 *  The hardware model "SSPM of SM1670" work mode.
 */
enum sspm_work_mode
{
    SSPM_WORK_MODE_TI_SSI,
    SSPM_WORK_MODE_SPI,
    SSPM_WORK_MODE_INVALID
    
} ;

/**
 * The cs sign drop down or power up of SSPM
 */
enum sspm_cs_mode
{
    SSPM_DROP_CS_DISABLE,
    SSPM_DROP_CS_ENABLE,   
    SSPM_DROP_CS_INVALID
    
} ;

/**
 * The SSPM work on SPI mode and the "SPI BUS" mode
 */
enum sspm_spi_bus_mode
{
    SSPM_SPI_MODE_REGISTER,     /**< Read SPI RX data or Send data to SPI through  
                                     by registers of SSPM*/
    SSPM_SPI_MODE_BRIDGE,       /**< Read SPI RX data through by CPU Data Bus*/
    SSPM_SPI_MODE_INVALID
    
} ;

/**
 *  The SPI mode
 */
enum sspm_spi_mode
{
    SSPM_SPI_MODE_0,
    SSPM_SPI_MODE_1,
    SSPM_SPI_MODE_2,
    SSPM_SPI_MODE_3,
    SSPM_SPI_MODE_MAX
    
} ;

/**
 * The Read data Command used when the SPI BUS on Bridge mode.
 */
enum sspm_spi_brg_cmd_mode
{
    SSPM_SPI_BRG_CMD_MODE_READ,
    SSPM_SPI_BRG_CMD_MODE_READ_FAST,
    SSPM_SPI_BRG_CMD_MODE_DOR,
    SSPM_SPI_BRG_CMD_MODE_DIOR,
    SSPM_SPI_BRG_CMD_MODE_CDIOR,
    SSPM_SPI_BRG_CMD_MODE_QOR,
    SSPM_SPI_BRG_CMD_MODE_QIOR,
    SSPM_SPI_BRG_CMD_MODE_CQIOR,
    
} ;

/**
 * The Flash command of reading flash data on bridge mode
 */
typedef uint8_t sspm_spi_brg_cmd;


typedef uint8_t sspm_spi_brg_mode_bits;


/**
 *
 */
enum sspm_spi_wait
{    
    SSPM_SPI_WAIT_DISABLE,
    SSPM_SPI_WAIT_ENABLE
} ;

/**
 * The Size of "SPI Flash" which connected with "SSPM of SM1670"
 */
enum sspm_spi_flash_size
{
    SSPM_SPI_FLASH_SIZE_8M,
    SSPM_SPI_FLASH_SIZE_16M
    
} ;

enum sspm_spi_poll
{
    SSPM_SPI_TRANSFER_INTERRUPT,
    SSPM_SPI_TRANSFER_POLL,
    SSPM_SPI_TRANSFER_INVALID
} ;

/**
 * The configuration of SSPM 
 */
struct hal_spi_config
{
    sspm_clock_t                clock;
    
    enum sspm_ssel              ssel;
    enum sspm_work_mode         work_mode;
    enum sspm_spi_bus_mode      spi_bus_mode;  
    enum sspm_spi_mode          spi_mode;
    enum sspm_spi_brg_cmd_mode  spi_brg_cmd_mode;
    sspm_spi_brg_mode_bits      spi_brg_mode_bits;
    sspm_spi_brg_cmd            spi_brg_cmd;
    enum sspm_spi_wait          spi_wait;
    enum sspm_spi_flash_size    spi_flash_size;
    
} ;

/**
 *  This values are used for hal_spi_get_config() and hal_spi_set_config.
 *  These value are the keys
 */
enum hal_spi_config_key
{
    HAL_SPI_CONFIG_KEY,         /**< struct hal_spi_config*/    
    HAL_SPI_CONFIG_KEY_MAX      /**< Invalid key*/
    
} ;


typedef void* hal_spi_handle_t;


/**
 * @brief  Initalize SSPM of SM1670 work on SPI mode
 * @param   NONE
 * @retval  NULL, There is no free SPI device
 * @retval  Others, The SPI device handle
 * @remaks 
 */
hal_spi_handle_t hal_spi_init(struct hal_spi_config* cfg);

/**
 * @brief               Get the base address of SPI
 * @retval              0xFFFFFFFF, System of SM1670 configuration error
 * @retval              others, the base address of SPI 
 * @remarks             The SPI base address of SM1670 could remap by system
                        configureation. So the base address of SPI is not fixed.
 */
uint32_t hal_spi_get_base_addr(void); 

/**
 * @brief  Get the SPI (SSPM work on SPI mode) status
 * @param dev [IN]   The spi device handle.      
 * @param key [IN]   There is only one key "HAL_SPI_CONFIG_KEY" for now.
 * @param buf [OUT]  A pointer of "struct hal_spi_config"
 * @param len [OUT]  The number of bytes of buf
 * @retval HAL_SPI_ERR_OK Get Succesed. Others faild.
 * @remaks 
 */
int32_t  hal_spi_get_config(hal_spi_handle_t         handle, 
                            uint32_t                 key, 
                            void*                    buf, 
                            uint32_t*                len)
__attribute__ ((section (".2ram.hal_spi_get_config")));

/**
 * @brief  Get the SPI (SSPM work on SPI mode) status
 * @param dev [IN]  The spi device handle. 
 * @param key [IN]  There is only one key "HAL_SPI_CONFIG_KEY" for now.
 * @param buf [IN]  A pointer of "struct hal_spi_config"
 * @param len [OUT] The number of bytes of buf
 * @retval HAL_SPI_ERR_OK Get Succesed. Others faild.
 * @remaks 
 */
int32_t  hal_spi_set_config(hal_spi_handle_t         handle, 
                            uint32_t                 key, 
                            const void*              buf, 
                            uint32_t*                len)
__attribute__ ((section (".2ram.hal_spi_set_config")));


/**
 * @brief  Transfer data by SPI
 * @param dev       [IN]   The spi device handle. 
 * @param polled    [IN]   Send data and Receive data with poll mode
 * @param count     [IN]   The size of bytes of data, if buf is not NULL,
 *                      it's also the size of bytes of buf.
 * @param data      [IN]   The data input. It would never be NULL.
 * @param buf       [OUT]   The buffer of receive data, if NULL which meas that 
 *                      only send data to SPI.
 * @param drop_cs   [IN]   The chip select sign between SPI frame
 * @retval HAL_SPI_ERR_OK Get Succesed. Others faild.
 * @remaks The size of send data and received data must be same.
 */
int32_t  hal_spi_transaction_transfer(hal_spi_handle_t  handle,
                                      uint32_t          polled,
                                      uint32_t          count,
                                      const uint8_t*    data,
                                      uint8_t*          buf,
                                      uint32_t          drop_cs)
__attribute__ ((section (".2ram.hal_spi_transaction_transfer")));

/**
 * @brief  Transfer data by SPI
 * @param dev       [IN]   The spi device handle. 
 * @param polled    [IN]   Send data and Receive data with poll mode
 * @param tx_count  [IN]   The size of bytes of data
 * @param rx_count  [in]   The size of bytes of buf
 * @param data      [IN]   The data input. It would never be NULL.
 * @param buf       [OUT   The buffer of receive data, if NULL which meas that 
 *                      only send data to SPI.
 * @param drop_cs   [IN]   The chip select sign between SPI frame
 * @retval HAL_SPI_ERR_OK Get Succesed. Others faild.
 * @remaks 
 */
int32_t  hal_spi_transaction_transfer_ex(hal_spi_handle_t  handle,
                                          uint32_t          polled,
                                          uint32_t          tx_count,
                                          uint32_t          rx_count,
                                          const uint8_t*    data,
                                          uint8_t*          buf,
                                          uint32_t          drop_cs) 
__attribute__ ((section (".2ram.hal_spi_transaction_transfer")));


/**
 * @brief  Release the SPI device
 * @param dev [IN]  The spi device handle.
 * @retval HAL_SPI_ERR_OK Release Succesed. Others faild.
 * @remaks 
 */
int32_t hal_spi_destroy(hal_spi_handle_t handle);



#ifdef __cplusplus
}
#endif
#endif

