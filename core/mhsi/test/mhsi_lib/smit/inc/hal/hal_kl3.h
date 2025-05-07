/*******************************************************************************
* Copyright (C), 2003-2012, State Micro Technology Co., Ltd.(SMiT)
*                           All rights reserved
* File name:    hal_kl3.h
* Author:       Jollen Wang
* Version:      1.0
* Date:         2012-02-14
* Description:  SM1670 KL3 module HAL output APIs header file
* History:
*               Jollen Wang  2012-02-14  v1.0 created
*******************************************************************************/

#ifndef __HAL_KL3_H
#define __HAL_KL3_H

#include "hal_kl.h"
#include "hal_crypto.h"
#include "hal_dma.h"

#ifdef  __cplusplus
extern "C" {
#endif

int hal_kl3_init(hal_ades_alg_t i_alg);
int hal_kl3_select_sk0(hal_chain_index_t i_index);
int hal_kl3_set_ekey(hal_kl_level_t i_level, unsigned char *i_ekey, unsigned long i_len);
int hal_kl3_set_iv(unsigned char *i_iv);
int hal_kl3_start(void);
int hal_kl3_get_plain_text(unsigned char *o_buf);

int hal_kl3_decrypt_lpk(hal_ades_alg_t i_alg, unsigned char *i_enlpk);
int hal_kl3_decrypt_lpd(hal_ades_alg_t i_alg, unsigned char *i_iv, 
                        unsigned char *i_edata, unsigned long i_len, 
                        unsigned char *o_data);

#ifdef  __cplusplus
}
#endif

#endif // __HAL_KL3_H
