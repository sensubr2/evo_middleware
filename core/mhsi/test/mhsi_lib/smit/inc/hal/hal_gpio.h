/*******************************************************************************
* Copyright (C), 2003-2013, State Micro Technology Co., Ltd.(SMiT)
*                           All rights reserved
* File name:    hal_gpio.h
* Author:       Jollen Wang
* Version:      1.0
* Date:         2013-11-22
* Description:  SM1670 GPIO HAL driver API header file
* History:
*               Jollen Wang  2013-11-22  v1.0 created
*******************************************************************************/

#ifndef __HAL_GPIO_H
#define __HAL_GPIO_H

#include <cyg/kernel/kapi.h>

#ifdef  __cplusplus
extern "C" {
#endif

#define MAX_GPIO_CNT        32

enum gpio_port {
    GPIO_A,
    GPIO_B,
};

enum gpio_mod {
    GPIO_MOD_OUT = 0,
    GPIO_MOD_IN,
    GPIO_MOD_PULL_UP_OUT,
};

enum gpio_func {
    GPIO_FUNC_IO = 0,
    GPIO_FUNC1,
    GPIO_FUNC2,
};

struct gpio_handle {
    char *name;
    struct gpio_reg *reg_ptr;
    cyg_mutex_t lock;
};

int hal_gpio_open(enum gpio_port port, struct gpio_handle **handle);
void hal_gpio_read(struct gpio_handle *handle, unsigned long mask, unsigned long *val);
void hal_gpio_write(struct gpio_handle *handle, unsigned long mask, unsigned long val);
int hal_gpio_set_mode(struct gpio_handle *handle, unsigned long bit, enum gpio_mod mod);
int hal_gpio_set_func(struct gpio_handle *handle, unsigned long bit, enum gpio_func func);
void hal_gpio_close(struct gpio_handle *handle);

#ifdef  __cplusplus
}
#endif

#endif // __HAL_GPIO_H

