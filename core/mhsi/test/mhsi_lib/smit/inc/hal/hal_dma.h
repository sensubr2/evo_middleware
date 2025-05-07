/*******************************************************************************
* Copyright (C), 2003-2011, State Micro Technology Co., Ltd.(SMiT)
*                           All rights reserved
* File name:    hal_dma.h
* Author:       Jollen Wang
* Version:      1.0
* Date:         2011-09-09
* Description:  SM1670 DMA module HAL header file
* History:
*               Jollen Wang  2011-09-09  v1.0 created
*******************************************************************************/

#ifndef _HAL_DMA_H
#define _HAL_DMA_H

#include <cyg/kernel/kapi.h>
#include "hal_errors.h"
#include "hal_common.h"

#ifdef __cplusplus
extetrn "C" {
#endif

//+++_s20130402,Jollen
#define HAL_GDMA_MAX_HWREQ_CNT  24
#define HAL_GDMA_MAX_SWREQ_CNT  32

typedef enum {
    HAL_GDMA0 = 0ul,
    HAL_GDMA1,
    HAL_GDMA2,
    HAL_GDMA3,
    HAL_GDMA4,
    HAL_GDMA5,
}hal_gdma_chn_t;

//GDMAn once size configure option
typedef enum {
    HAL_GDMA_ONCE_SIZE_TOTAL_COUNT = 0ul,
    HAL_GDMA_ONCE_SIZE_1B,
    HAL_GDMA_ONCE_SIZE_2B,
    HAL_GDMA_ONCE_SIZE_4B,
    HAL_GDMA_ONCE_SIZE_8B,
    HAL_GDMA_ONCE_SIZE_16B,
    HAL_GDMA_ONCE_SIZE_32B,
    HAL_GDMA_ONCE_SIZE_64B,
    HAL_GDMA_ONCE_SIZE_128B,
    HAL_GDMA_ONCE_SIZE_256B,
    HAL_GDMA_ONCE_SIZE_512B,
    HAL_GDMA_ONCE_SIZE_1024B,
    HAL_GDMA_ONCE_SIZE_188B,
    HAL_GDMA_ONCE_SIZE_192B,
    HAL_GDMA_ONCE_SIZE_194B,
    HAL_GDMA_ONCE_SIZE_198B,
}hal_gdma_once_size_t;

//GDMAn读/写时burst模式
typedef enum {
    HAL_GDMA_RW_BURST_SINGLE = 0ul,
    HAL_GDMA_RW_BURST_AUTO,
}hal_gdma_rwburst_t;

//GDMAn读/写时支持的总线位宽
typedef enum {
    HAL_GDMA_RW_SIZE_BYTE = 0ul,              //字节传输
    HAL_GDMA_RW_SIZE_SHORT,                   //双字传输
    HAL_GDMA_RW_SIZE_WORD,                    //四字传输
}hal_gdma_rwsize_t;

//GDMAn读/写目的(源)地址递增方式
typedef enum {
    HAL_GDMA_RW_ADDR_INC_BY_REAL_SIZE = 0ul, //地址递增按实际传输字节数
    HAL_GDMA_RW_ADDR_INC_FIXED,              //地址固定
    HAL_GDMA_RW_ADDR_INC_2,                  //地址增2
    HAL_GDMA_RW_ADDR_INC_4,                  //地址增4
}hal_gdma_rwaddr_inc_t;

//GDMAn链式传输模式下的任务定义
typedef enum {
    HAL_GDMA_TASK_CTRL_BY_REG = 0ul,        //1次dma请求传输数据量由控制寄存器决定
    HAL_GDMA_TASK_CTRL_BY_CHAIN,            //1次dma请求传输所有描述符链表定义的任务
}hal_gdma_task_ctrl_t;

//GDMAn特权模式控制
typedef enum {
    HAL_GDMA_PRIV_MOD_NORMAL = 0ul,         //GDMA为正常模式
    HAL_GDMA_PRIV_MOD_PRIVILAGE,            //GDMA为特权模式，在特权模式下，非特权模式写GDMA寄存器将被忽略
}hal_gdma_priv_mod_t;

//GDMAn请求触发模式:电平/边沿
typedef enum {
    HAL_GDMA_TRIGGER_MOD_LEVEL = 0ul,       //GDMA请求触发方式:电平触发
    HAL_GDMA_TRIGGER_MOD_EDGE,              //GDMA请求触发方式:边沿触发
}hal_gdma_trigger_mod_t;

//GDMAn请求控制选项:硬件请求/软件请求
typedef enum {
    HAL_GDMA_REQ_MOD_SW = 0ul,
    HAL_GDMA_REQ_MOD_HW,
}hal_gdma_req_mod_t;

//硬件请求编号定义
typedef enum {
    HAL_GDMA_HW_REQ_NFC = 0ul,              //0
    HAL_GDMA_HW_REQ_TSP2_OBUF,              //1
    HAL_GDMA_HW_REQ_SSP_T,                  //2
    HAL_GDMA_HW_REQ_SSP_R,                  //3
    HAL_GDMA_HW_REQ_SDIO_HOST,              //4
    HAL_GDMA_HW_REQ_TSB1,                   //5
    HAL_GDMA_HW_REQ_TSP_OBUF,               //6
    HAL_GDMA_HW_REQ_TSP_ELOG,               //7
    HAL_GDMA_HW_REQ_ADES_A_W,               //8
    HAL_GDMA_HW_REQ_ADES_A_R,               //9
    HAL_GDMA_HW_REQ_ADES_B_W,               //10
    HAL_GDMA_HW_REQ_ADES_B_R,               //11
    HAL_GDMA_HW_REQ_ADES_C_W,               //12
    HAL_GDMA_HW_REQ_ADES_C_R,               //13
    HAL_GDMA_HW_REQ_RNG,                    //14
    HAL_GDMA_HW_REQ_TSB2,                   //15
    HAL_GDMA_HW_REQ_EXTERN,                 //16
    HAL_GDMA_HW_REQ_EBI_SLV_INTERNAL,       //17
    HAL_GDMA_HW_REQ_TSP2_ELOG,              //18
    HAL_GDMA_HW_REQ_TSP_CBUF,               //19
    HAL_GDMA_HW_REQ_TSP_EMM,                //20
    HAL_GDMA_HW_REQ_TSP2_CBUF,              //21
    HAL_GDMA_HW_REQ_RESERVED,               //22
    HAL_GDMA_HW_REQ_TSP2_EMM,               //23
}hal_gdma_hw_req_t;

//软件请求编号定义
typedef enum {
    HAL_GDMA_SW_REQ_0 = 0ul,                //0
    HAL_GDMA_SW_REQ_1,                      //1
    HAL_GDMA_SW_REQ_2,                      //2
    HAL_GDMA_SW_REQ_3,                      //3
    HAL_GDMA_SW_REQ_4,                      //4
    HAL_GDMA_SW_REQ_5,                      //5
    HAL_GDMA_SW_REQ_6,                      //6
    HAL_GDMA_SW_REQ_7,                      //7
    HAL_GDMA_SW_REQ_8,                      //8
    HAL_GDMA_SW_REQ_9,                      //9
    HAL_GDMA_SW_REQ_10,                     //10
    HAL_GDMA_SW_REQ_11,                     //11
    HAL_GDMA_SW_REQ_12,                     //12
    HAL_GDMA_SW_REQ_13,                     //13
    HAL_GDMA_SW_REQ_14,                     //14
    HAL_GDMA_SW_REQ_15,                     //15
    HAL_GDMA_SW_REQ_16,                     //16
    HAL_GDMA_SW_REQ_17,                     //17
    HAL_GDMA_SW_REQ_18,                     //18
    HAL_GDMA_SW_REQ_19,                     //19
    HAL_GDMA_SW_REQ_20,                     //20
    HAL_GDMA_SW_REQ_21,                     //21
    HAL_GDMA_SW_REQ_22,                     //22
    HAL_GDMA_SW_REQ_23,                     //23
    HAL_GDMA_SW_REQ_24,                     //24
    HAL_GDMA_SW_REQ_25,                     //25
    HAL_GDMA_SW_REQ_26,                     //26
    HAL_GDMA_SW_REQ_27,                     //27
    HAL_GDMA_SW_REQ_28,                     //28
    HAL_GDMA_SW_REQ_29,                     //29
    HAL_GDMA_SW_REQ_30,                     //30
    HAL_GDMA_SW_REQ_31,                     //31
}hal_gdma_sw_req_t;

//GDMA请求源定义
typedef union {
    unsigned long     m_src_index;
    hal_gdma_hw_req_t m_hw_req;             //GDMAn 硬件请求编号0~23
    hal_gdma_sw_req_t m_sw_req;             //GDMAn 软件请求编号0~31
}hal_gdma_req_t;

//GDMAn用于通过回调函数传给上层的信息
typedef enum {
    HAL_GDMA_MSG_ALL_DONE = 0ul,
    HAL_GDMA_MSG_TOTAL_DONE,
    HAL_GDMA_MSG_ONCE_DONE,
    HAL_GDMA_MSG_ERR,
    HAL_GDMA_MSG_INVALID,
}hal_gdma_msg_t;

//+++_s20130429,Jollen
//用于创建DMA链表时指示链表的类型
typedef enum {
    HAL_GDMA_CHAIN_TYPE_LINEAR = 0ul,       //线性链表
    HAL_GDMA_CHAIN_TYPE_CYCLE,              //环形链表
}hal_gdma_chain_type_t;
//+++_e20130429

//GDMAn当前配置结构，包括noce size、读/写时brust模式、读/写时支持的总线位宽、读/写时地址递增模式
//及所有描述符传输完成、一次总量传输完成、一次请求传输完成、DMA错误中断使能配置等
typedef struct {
    hal_gdma_once_size_t   m_once_size;      //GDMAn once size配置
    hal_gdma_rwburst_t     m_write_burst;    //GDMAn 写burst模式
    hal_gdma_rwsize_t      m_write_size;     //GDMAn 写时总线位宽
    hal_gdma_rwaddr_inc_t  m_write_addr_inc; //GDMAn 写时目的地址递增设置
    hal_gdma_rwburst_t     m_read_burst;     //GDMAn 读时burst模式
    hal_gdma_rwsize_t      m_read_size;      //GDMAn 读时总线位宽
    hal_gdma_rwaddr_inc_t  m_read_addr_inc;  //GDMAn 读时源地址递增设置
    hal_switch_t           m_all_done_int;   //GDMAn 所有描述任务完成中断使能
    hal_switch_t           m_total_done_int; //GDMAn 一次总量传输完成中断使能
    hal_switch_t           m_once_done_int;  //GDMAn 一次请求传输完成中断使能
    hal_switch_t           m_err_int;        //GDMAn 错误中断使能
    hal_gdma_task_ctrl_t   m_task_define;    //GDMAn 链式模式下任务定义
    hal_gdma_req_t         m_req_src;        //GDMAn 请求源
    hal_gdma_priv_mod_t    m_priv_mod;       //GDMAn 特权模式设置
    hal_gdma_trigger_mod_t m_req_mod;        //GDMAn 请求模式:电平/边沿
}hal_gdma_profile_t;

//GDMAn配置，包括ctrl寄存器中的total size设置、源地址、目的地址设置、描述符地址配置
//注意:链表模式下最后一条链表和非链表模式，m_desc_addr的bit0要设置为1,链表模式下非最后1条链表，m_desc_addr的bit0要设置为0
typedef struct {
    unsigned long m_ctrl;
    unsigned long m_src_addr;
    unsigned long m_dest_addr;
    unsigned long m_desc_addr;
}hal_gdma_chn_cfg_t;
//+++_e20130402

typedef enum
{
    HAL_DMA_ERROR_ARGUMENT = HAL_DMA_ERROR_BASE,
    HAL_DMA_ERROR_OVERFLOW,
    HAL_DMA_ERROR_UNDERFLOW,
    HAL_DMA_ERROR_NO_RESOURCES,
    HAL_DMA_ERROR_OPERATION_NOT_ALLOWED,
    HAL_DMA_TIMEOUT,
}hal_dma_err_t;

typedef enum
{
    HAL_CHAIN_SSUK_2_CACHE,             //
    HAL_CHAIN_SSUK_2_ADES_KEY_B,        //for hmac
    HAL_CHAIN_SEED_OF_CWUK,
    HAL_CHAIN_SEED_OF_CPUK_OR_SSUK,
    HAL_CHAIN_CLR_KL1_EK0,
    HAL_CHAIN_CLR_KL2_EK0,
    HAL_CHAIN_ADES_DO_C_2_ADES_KEY_A,        //KL3 LPK, AES algorithm
    HAL_CHAIN_ADES_DO_C_2_ADES_KEY_AL = 15,  //KL3 LPK_L, TDES algorithm
    HAL_CHAIN_ADES_DO_C_2_ADES_KEY_AH,       //KL3 LPK_H, TDES algorithm
    HAL_CHAIN_REV1,
}hal_chain_index_t;

//SDMA APIs
int hal_sdma_transfer_key(hal_chain_index_t i_index);
int hal_sdma_transfer_data(unsigned long i_src, unsigned long i_dest, unsigned long i_cnt);

//GDMA APIs
int hal_gdma_register_intr_vector(hal_gdma_chn_t i_chn);
int hal_gdma_register_callback_func(hal_gdma_chn_t i_chn, hal_callback_func_t i_callback_func);
int hal_gdma_install_int_proc(hal_gdma_chn_t i_chn, hal_proc_func_t i_proc);
int hal_gdma_uninstall_int_porc(hal_gdma_chn_t i_chn);

int hal_gdma_init(hal_gdma_chn_t i_chn, hal_gdma_profile_t *i_profile);
int hal_gdma_cfg(hal_gdma_chn_t i_chn, hal_gdma_chn_cfg_t *i_cfg);
#ifdef TSP_WATERMARK_OPEN/* WATERMARKING[2013/06/07]增加水印功能 */
int hal_gdma_get_status(hal_gdma_chn_t i_chn, void *o_status);
int hal_gdma_clear_channel(hal_gdma_chn_t i_chn);
#endif
int hal_gdma_set_request_mod(hal_gdma_req_t *i_req_src, hal_gdma_req_mod_t i_mod);
int hal_gdma_enable(hal_gdma_chn_t i_chn);
int hal_gdma_disable(hal_gdma_chn_t i_chn);
int hal_gdma_pause(hal_gdma_chn_t i_chn);
int hal_gdma_resume(hal_gdma_chn_t i_chn);

int hal_gdma_launch_sw_request(hal_gdma_sw_req_t i_sw_req);
int hal_gdma_clr_sw_request(hal_gdma_sw_req_t i_sw_req);

int hal_gdma_switch_dma_err_int(hal_gdma_chn_t i_chn, hal_switch_t i_switch);
int hal_gdma_switch_once_done_int(hal_gdma_chn_t i_chn, hal_switch_t i_switch);
int hal_gdma_switch_total_done_int(hal_gdma_chn_t i_chn, hal_switch_t i_switch);
int hal_gdma_switch_all_done_int(hal_gdma_chn_t i_chn, hal_switch_t i_switch);

int hal_gdma_get_current_transport_cnt(hal_gdma_chn_t i_chn);
unsigned long hal_gdma_get_ctrl_reg_val(hal_gdma_chn_t i_chn);
unsigned long hal_gdma_get_desc_val(hal_gdma_chn_t i_chn);
void *hal_gdma_alloc_chain(hal_gdma_chain_type_t i_type, unsigned long i_node_cnt);
void hal_gdma_trace_reg(hal_gdma_chn_t i_chn);
unsigned long hal_gdma_clr_status(hal_gdma_chn_t i_chn);

#ifdef __cplusplus
}
#endif

#endif //_HAL_DMA_H

