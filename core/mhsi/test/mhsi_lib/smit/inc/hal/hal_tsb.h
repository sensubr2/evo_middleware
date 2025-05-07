/****************************************************************************
* Copyright (C), 2003-2011, State Micro Technology Co., Ltd.(SMiT)
*                           All rights reserved
* File name:    hal_tsb.h
* Author:       ChenQi
* Version:      1.0
* Date:         2013-03-14
* Description:  SM1670 TSB driver for PVR HAL header file
* History:
*               ChenQi  2013-03-14  v1.0, created
*               Jollen  2013-03-23  v2.0, modified
****************************************************************************/

#ifndef _HAL_TSB_H
#define _HAL_TSB_H

#include "hal_errors.h"
#include "hal_common.h"

#ifdef __cplusplus
extetrn "C" {
#endif

typedef enum {
    HAL_TSB1 = 1ul,
    HAL_TSB2,
}hal_tsb_t;

//play/record TS format
typedef enum {
    HAL_TSB_INPUT_FORMAT_188B = 0ul,
    HAL_TSB_INPUT_FORMAT_192B,
}hal_tsb_input_format_t;

//memory attribute
typedef enum {
    HAL_TSB_MEM_ATTR_MEMORY = 0ul,
    HAL_TSB_MEM_ATTR_FIFO,
}hal_tsb_mem_attr_t;

//TSB module callback function message
typedef enum
{
    HAL_MSG_TSB_MSF_SET = 0ul,
}hal_tsb_callback_msg_t;

int hal_tsb_init(hal_tsb_t i_tsb, hal_tsb_input_format_t i_format, hal_tsb_mem_attr_t i_attr);
int hal_tsb_switch_write_able_int(hal_tsb_t i_tsb, hal_switch_t i_switch);
int hal_tsb_switch_miss_sync_int(hal_tsb_t i_tsb, hal_switch_t i_switch);
int hal_tsb_switch_sync_failed_int(hal_tsb_t i_tsb, hal_switch_t i_switch);
int hal_tsb_switch_sync(hal_tsb_t i_tsb, hal_switch_t i_switch);
int hal_tsb_clr_buf(hal_tsb_t i_tsb);
int hal_tsb_register_callback(hal_tsb_t i_tsb, hal_callback_func_t i_func);
unsigned long hal_tsb_get_cfg(hal_tsb_t i_tsb);
void hal_tsb_set_cfg(hal_tsb_t i_tsb, unsigned long i_cfg);
void hal_tsb_clr_status(hal_tsb_t i_tsb);

#ifdef __cplusplus
}
#endif

#endif
