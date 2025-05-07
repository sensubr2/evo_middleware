/*******************************************************************************
* Copyright (C), 2003-2011, State Micro Technology Co., Ltd.(SMiT)
*                           All rights reserved
* File name:    hal_kl.h
* Author:       Jollen Wang
* Version:      1.0
* Date:         2011-12-22
* Description:  SM1670 KL1 & KL2 module HAL output types header file
* History:
*               Jollen Wang  2011-12-22  v1.0 created
*******************************************************************************/

#ifndef __HAL_KL_H
#define __HAL_KL_H

#include "hal_errors.h"
#include "hal_dma.h"

#ifdef  __cplusplus
extern "C" {
#endif

//KL1 & KL2 module error code define
typedef enum
{
    HAL_KL_ERROR_NOT_INIT = HAL_KL_ERROR_BASE,  //kl not init
    HAL_KL_ERROR_ARGUMENT,                      //invalid argument
    HAL_KL_ERROR_NULL_POINTER,                  //null pointer
    HAL_KL_ERROR_OVERFLOW,                      //overflow
    HAL_KL_ERROR_NOMEM,                         //no memory
    HAL_KL_ERROR_TIMEOUT,
    HAL_KL_ERROR_KLB_USAGE,
    HAL_KL_ERROR_KLB_FUNC,
    HAL_KL_ERROR_KLB_TARGET,
    HAL_KL_ERROR_PARITY,
    HAL_KL_ERROR_CW_INDEX,
    HAL_KL_ERROR_ALGORITHM,
    HAL_KL_ERROR_LAYER,
    HAL_KL_ERROR_LEVEL,
}hal_kl_err_t;

//KL1 & KL2 module ID define
typedef enum
{
    HAL_KL1 = 0ul,
    HAL_KL2,
}hal_kl_module_t;

//KL engine algorithm define
typedef enum
{
    HAL_KL_ALG_NOCARE = 0xFFul,
    HAL_KL_ALG_AES    = 0x00ul,
    HAL_KL_ALG_TDES,
}hal_kl_alg_t;

//KL module function define
typedef enum
{
    HAL_KL_FUNC_DOB = 0x00ul,
    HAL_KL_FUNC_KL,
    HAL_KL_FUNC_NCK,
}hal_kl_func_t;

//KL layer cnt
typedef enum
{
    HAL_KL_LAYER_NOCARE = 0xFFul,
    HAL_KL_LAYER_ONE = 1ul,
    HAL_KL_LAYER_TWO,
    HAL_KL_LAYER_THREE,
    HAL_KL_LAYER_FOUR,
    HAL_KL_LAYER_FIVE,
}hal_kl_layer_cnt_t;

//KL key level define
typedef enum
{
    HAL_KL_LEVEL_ONE = 0x01ul,      //对应EK1
    HAL_KL_LEVEL_TWO,               //对应EK2
    HAL_KL_LEVEL_THREE,             //对应EK3
    HAL_KL_LEVEL_FOUR,              //对应EK4
    HAL_KL_LEVEL_FIVE,              //对应EK5
}hal_kl_level_t;

//KL input data serial endian mode
typedef enum
{
    HAL_KL_DATA_ORDER_NOCARE = 0xFFul,
    HAL_KL_DATA_ORDER_OBEY = 0x00ul,
    HAL_KL_DATA_ORDER_REVERSE,
}hal_kl_data_order_t;

typedef enum
{
    HAL_KL_CWHL_NOCARE = 0xFFul,
    HAL_KL_CWHL_DISABLE = 0x00ul,
    HAL_KL_CWHL_ENABLE,
}hal_kl_cwhl_t;

//KL module result destination structure & macro define
typedef enum
{
    HAL_KL_TARGET_TSP1,             //KL result to TSP1 module
    HAL_KL_TARGET_TSP2,             //KL result to TSP2 module
    HAL_KL_TARGET_ADES_SKEY,        //KL result to ADES secure channel SKEY
}hal_kl_target_t;

//KL module result usage
typedef enum
{
    //HAL_KL_USAGE_LSS_CW,          //KL result used for LSS CW,in NDS standard
    HAL_KL_USAGE_LSD_CW,            //KL result used for LSD CW
    HAL_KL_USAGE_ESA_CW,            //KL result used for ESA CW
    HAL_KL_USAGE_CCKEY,             //KL result used for CCKEY
}hal_kl_usage_t;

//key polarity, cW:even/odd/clear, CCKEY:even/odd
typedef enum
{
    HAL_KEY_POLARITY_EVEN_CW,
    HAL_KEY_POLARITY_ODD_CW,
    HAL_KEY_POLARITY_CLEAR_CW,
    HAL_KEY_POLARITY_EVEN_CCKEY,
    HAL_KEY_POLARITY_ODD_CCKEY,
}hal_key_polarity_t;

typedef enum
{
    HAL_RTK_SRC_SK0,                    //kl rtk from SK0
    HAL_RTK_SRC_DOB,                    //KL rtk from DOB
}hal_kl_rtk_src_t;

typedef struct
{
    hal_kl_usage_t     m_usage;        //usage: LSS_CW, ESA_CW, LSD_CW
    hal_key_polarity_t m_polarity;     //polarity: odd,even,clear
    unsigned long      m_cw_index;      //cw index: 0~31
}hal_kl_dest_t;

//KL module configure structure define
typedef struct
{
    hal_kl_target_t     m_target;       //target: TSP1, TSP2, ADES SKEY
    hal_kl_func_t       m_func;         //function set: DOB, KL, NCK
    hal_kl_rtk_src_t    m_rtk_src;      //KL rtk source, DOB or SK0
    hal_kl_alg_t        m_alg;          //KL or NCK algroithm
    hal_kl_layer_cnt_t  m_layer;        //KL function layer cnt
    hal_kl_data_order_t m_data_order;   //输入数据顺序
    hal_kl_cwhl_t       m_cwhl;         //KL运算结果高低一致检查，0不检查，1检查
}hal_kl_cfg_t;

typedef struct kl_handle
{
    hal_kl_module_t     m_module;       //KL module id
    void                *m_reg_base;    //register base address
    hal_kl_target_t     m_target;       //target: TSP1, TSP2, ADES SKEY
    hal_kl_layer_cnt_t  m_layer;        //KL function layer cnt
    hal_kl_rtk_src_t    m_rtk_src;
}hal_kl_handle_t;

//KL1 & KL2 shared APIs declare
int hal_kl_init(hal_kl_handle_t *i_handle, hal_kl_cfg_t *i_cfg);
int hal_kl_select_sk0(hal_chain_index_t i_index);
int hal_kl_select_ek0(hal_chain_index_t i_index);
int hal_kl_set_ekey(hal_kl_handle_t *i_handle, hal_kl_level_t i_level, const unsigned char *i_key);
int hal_kl_set_dest(hal_kl_handle_t *i_handle, hal_kl_dest_t *i_dest);
int hal_kl_sk0_dob(hal_kl_handle_t *i_handle);
int hal_kl_start(hal_kl_handle_t *i_handle);
int hal_kl_get_noce(hal_kl_handle_t *i_handle, unsigned char *o_buf);
hal_kl_handle_t * hal_kl_get_handle(hal_kl_module_t i_module);

#ifdef  __cplusplus
}
#endif

#endif // __HAL_KL_H
