/*******************************************************************************
* Copyright (C), 2003-2020, State Micro Technology Co., Ltd.(SMiT)
*                           All rights reserved
* File name:    hal_nsk2.h
* Author:       Oliver Zhang
* Version:      1.0
* Date:         2012-08-02
* Description:  SM1670 NSK2 module HAL output APIs declare header file
* History:
*               Oliver Zhang  2012-08-02  v1.0 created
*******************************************************************************/

#ifndef __HAL_NSK2_H
#define __HAL_NSK2_H

//includes
#include "hal_common.h" //callback func type
#include "hal_errors.h"

#ifdef  __cplusplus
extern "C" {
#endif


enum
{
    HAL_NSK2_ERROR_ARGUMENT = HAL_NSK2_ERROR_BASE,
    HAL_NSK2_ERROR_STATUS_FAILED,
    HAL_NSK2_ERROR_TIMEOUT,
};

int hal_nsk2_init(void);
int hal_nsk2_read_byte(unsigned long i_reg_offset,unsigned long i_size, unsigned char *o_pdata);
int hal_nsk2_write_byte(unsigned long i_reg_offset,unsigned long i_size, const unsigned char *i_pdata);
int hal_nsk2_read_ulong(unsigned long i_reg_offset,unsigned long i_size, unsigned long *o_pdata);
int hal_nsk2_write_ulong(unsigned long i_reg_offset,unsigned long i_size, const unsigned long *i_pdata);
int hal_nsk2_acknowledgeKTE(void);
int hal_nsk2_basic_init_complete(unsigned long i_stage);
int hal_nsk2_register_callback(hal_callback_func_t i_func);

//nsk2wrapper
int hal_nskwrapper_invalidate_keys(unsigned long cmc_no);
int hal_nskwrapper_write_transport_key(unsigned long cmc_no, unsigned char scb_in, unsigned char scb_out,
                                  unsigned char *i_civ, unsigned long i_len, hal_switch_t i_force_atis);
int hal_nskwrapper_write_m2mkey(int i_sub_algorithm);
int hal_nskwrapper_write_esa( unsigned long cmc_no, int i_esa_select, int i_esa_sub_select);
/*
int hal_nskwrapper_inject_transport_packet(const unsigned char *input_paket,
                                        unsigned char *output_lower_packet,
                                        unsigned char *output_upper_packet,
                                        unsigned long *output_packets_validity
                                        );
*/

#ifdef  __cplusplus
}
#endif

#endif // __HAL_NSK2_H
