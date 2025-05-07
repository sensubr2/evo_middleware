/*******************************************************************************
* Copyright (C), 2003-2020, State Micro Technology Co., Ltd.(SMiT)
*                           All rights reserved
* File name:    sm_nsk2.h
* Author:       Oliver Zhang
* Version:      1.0
* Date:         2012-08-02
* Description:  SM1670 NSK2 module compatible layer output APIs declare header file
* History:
*               Oliver Zhang  2012-08-02  v1.0 created
*******************************************************************************/

#ifndef __SM_NSK2_H
#define __SM_NSK2_H

#include "hal_common.h"

#ifdef  __cplusplus
extern "C" {
#endif

enum
{
    SM_NSK2_STATUS_OK              = 0x00000000U,
    SM_NSK2_STATUS_INVALID_REQUEST = 0x00000001U,
    SM_NSK2_STATUS_FAILED          = 0x000000FFU
};

typedef int (*sm_callback_func_t)(int msg, void *param);  // 回调函数类型

//Init the NSK2 device
unsigned long SM_Nsk2Init(void);
//Read Bytes from NSK2 register
unsigned long SM_Nsk2ReadByte(unsigned long i_reg_offset,unsigned long i_size, unsigned char *o_pdata);
//Write Bytes to NSK2 register
unsigned long SM_Nsk2WriteByte(unsigned long i_reg_offset,unsigned long i_size, const unsigned char *i_pdata);
//Read unsigned long datas from NSK2 register
unsigned long SM_Nsk2ReadULong(unsigned long i_reg_offset,unsigned long i_size, unsigned long *o_pdata);
//Write unsigned long datas from NSK2 register
unsigned long SM_Nsk2WriteULong(unsigned long i_reg_offset,unsigned long i_size, const unsigned long *i_pdata);
//sends an acknowledgement signal to the NSK that the NSK chip has finished using the KTE contents
unsigned long SM_Nsk2AcknowledgeKTE(void);
//to indicate to the NSK chip that the NSK's basic initialization is complete and therefore the value of n2_genout may be sampled.
unsigned long SM_Nsk2BasicInitializationComplete(unsigned long i_stage);
//
unsigned long SM_Nsk2RegisterCallBack(sm_callback_func_t i_func);

//+++_s20121114,Jollen
unsigned long SM_NskWrapperInvalidateKeys(unsigned long i_cmc_no);
unsigned long SM_NskWrapperWriteTransportKey(unsigned long i_cmc_no, unsigned char i_scb_in, unsigned char i_scb_out, 
                                             unsigned char *i_civ, unsigned long i_len, hal_switch_t i_force_atis);
unsigned long SM_NskWrapperWriteM2mKey(int i_sub_algorithm);
unsigned long SM_NskWrapperWriteEsa(unsigned long i_cmc_no, int i_esa_select, int i_esa_sub_select);
//+++_e20121114

#ifdef  __cplusplus
}
#endif

#endif // __SM_NSK2_H
