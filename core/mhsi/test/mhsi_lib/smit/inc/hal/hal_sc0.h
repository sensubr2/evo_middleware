/*******************************************************************************
* Copyright (C), 2003-2010, Shenzhen State Micro Technology Co., Ltd.(SMiT)
* All rights reserved
* File name:    hal_sc0.h
* Author:       Ray Leng
* Version:      1.0
* Date:         2011-03-30
* Description:  SM1670 smartcard interface0 HAL driver API header
* History:
*               Ray Leng  2011-03-30  v1.0 created
*******************************************************************************/

#ifndef __HAL_SC0_H
#define __HAL_SC0_H

#include <pkgconf/hal_cortexm_sm1670_cam.h>
#include "hal_common.h"
#include "hal_errors.h"

#ifdef __cplusplus
extern "C"{
#endif

#define CPU_CLOCK CYGARC_HAL_CORTEXM_SM1670_INPUT_CLOCK
#define HAL_SCARD_IO_C7_ON            0x04
#define HAL_SCARD_IO_C4_ON            0x08
#define HAL_SCARD_IO_C8_ON            0x10

#define HAL_SCARD_GPIO_C7_ON          0x80
#define HAL_SCARD_GPIO_C4_ON          0x20
#define HAL_SCARD_GPIO_C8_ON          0x40

#define HAL_SCARD_GPIO_C7_OFF         0x01

enum
{
    HAL_SCARD_VCC_OFF = 0,
    HAL_SCARD_VCC_ON,
};

enum
{
    HAL_SCARD_VCC_3V = 0,
    HAL_SCARD_VCC_5V,
};

enum
{
    HAL_SCARD_RST_LOW = 0,
    HAL_SCARD_RST_HIGH,
};

enum
{
    HAL_SCARD_CLK_OFF = 0,
    HAL_SCARD_CLK_ON,
};

enum
{
    HAL_SCARD_PARITY_NONE = 0,
    HAL_SCARD_PARITY_ODD,
    HAL_SCARD_PARITY_EVEN,
};

enum
{
    HAL_SCARD_CONVENTION_DIRECT = 0,
    HAL_SCARD_CONVENTION_INVERSE,
};

enum
{
    HAL_SCARD_FLOW_CONTROL_OFF = 0,
    HAL_SCARD_FLOW_CONTROL_ON,
};

enum
{
    HAL_SCARD_ERROR_ARGUMENT = HAL_SC0_ERROR_BASE,
    HAL_SCARD_ERROR_OVERFLOW,
    HAL_SCARD_ERROR_UNDERFLOW,
    HAL_SCARD_ERROR_NO_RESOURCES,
    HAL_SCARD_ERROR_OPERATION_NOT_ALLOWED,
};

typedef enum
{
   HAL_SCARD_REMOVED = 0, // Not inserted
   HAL_SCARD_INSERTED,    // Inserted but ATR not received
} scard_state_t;

typedef enum
{
   HAL_MSG_SCARD_INSERT = 0,  // Callback due to smart card insertion
   HAL_MSG_SCARD_EXTRACT,     // Callback due to smart card extraction
   HAL_MSG_SCARD_RX,
   HAL_MSG_SCARD_TX,
   HAL_MSG_SCARD_ERR,         // for nds
} scard_callback_msg_t;

int hal_sc0_init(void);
int hal_sc0_set_vcc(unsigned long i_vcc);
int hal_sc0_set_vcc_level(unsigned long i_level);
int hal_sc0_set_rst(unsigned long i_rst);
int hal_sc0_set_clk(unsigned long i_clk);
int hal_sc0_set_clock_divider(unsigned long i_factor);
int hal_sc0_set_multiplier(unsigned long i_multiplier);
int hal_sc0_set_guardtime(unsigned long i_gt);
int hal_sc0_set_parity(unsigned long i_parity);
int hal_sc0_set_convention(unsigned long i_convention);
int hal_sc0_set_flowcontrol(unsigned long i_fc);
int hal_sc0_get_status(scard_state_t *o_status);
int hal_sc0_send_data(const char *i_pdata, unsigned long i_length);
int hal_sc0_rcv_data(char *i_pdata, unsigned long *io_length);
int hal_sc0_register_callback(hal_callback_func_t i_func);
int hal_sc0_set_io_pin(unsigned char i_pin);
int hal_sc0_get_io_pin(unsigned char *o_pin);
int hal_sc0_set_rx_parity_err_th(unsigned long i_th);
int hal_sc0_set_tx_parity_err_th(unsigned long i_th);

#ifdef __cplusplus
}
#endif

#endif // __HAL_SC0_H