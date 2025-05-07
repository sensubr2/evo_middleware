/*******************************************************************************
* Copyright (C), 2003-2011, Shenzhen State Micro Technology Co., Ltd.(SMiT)
*                        All rights reserved
* File name:    hal_common.h
* Author:       Jollen Wang
* Version:      1.0
* Date:         2011-04-27
* Description:  SM1670 HAL driver common header
* History:
*               Jollen 2011-04-27  v1.0 created
*******************************************************************************/

#ifndef __HAL_COMMON_H
#define __HAL_COMMON_H

#include <cyg/kernel/kapi.h>
#include "hal_errors.h"

#ifdef __cplusplus
extern "C"{
#endif

/* 水印功能宏 */
#ifndef TSP_WATERMARK_OPEN
#define TSP_WATERMARK_OPEN
#endif
//+++_s20130411,Jollen
typedef enum {
    HAL_COMMON_ERROR_ARGUMENT = HAL_COMMON_ERROR_BASE,
    HAL_COMMON_ERROR_NULL_POINTER,
}hal_common_err_t;

typedef enum
{
    HAL_DISABLE = 0ul,
    HAL_ENABLE,
}hal_switch_t;

#define HAL_CHECK_OK(func)                  do{ \
                                                ret = (func); \
                                                if (ret != OK) \
                                                { \
                                                    HAL_LOG_ERROR("%s,%d,failed,ret=0x%08x.\n", __func__, __LINE__, ret); \
                                                    return ret; \
                                                } \
                                            }while(0)

#define HAL_CHECK_ZERO(func)                do{ \
                                                ret = (func); \
                                                if (ret) \
                                                { \
                                                    HAL_LOG_ERROR("%s,%d,failed!\n", __func__, __LINE__); \
                                                    return ret; \
                                                } \
                                            }while(0)

#define HAL_CHECK_NULL(ptr)                 do{ \
                                                if ((ptr) == (void *)NULL) \
                                                { \
                                                    HAL_LOG_ERROR("%s,%d,null pointer!\n", __func__, __LINE__); \
                                                    return HAL_COMMON_ERROR_NULL_POINTER; \
                                                } \
                                            }while(0)

#define NEXT_POS(cur_pos, buf_size)         ((((cur_pos)+1)>=(buf_size)) ? 0 : ((cur_pos)+1))
#define PRE_POS(cur_pos, buf_size)          ((cur_pos) ? ((cur_pos) - 1) : ((buf_size) - 1))
//+++_e20130411

//TSP模块通用环形Buffer结构
typedef struct
{
    void                    *m_buf;                 //buffer首地址，其类型根据实际需要转换
    unsigned long           m_size;                 //buffer大小
    volatile unsigned long  m_head;                 //环形fifo，head
    volatile unsigned long  m_scan_pos;             //环形fifo，获取数据位置记录
    volatile unsigned long  m_tail;                 //环形fifo
	volatile unsigned long	m_lock;					//buffer的状态，需要时使用
}hal_cycle_fifo_t;

typedef void (*hal_proc_func_t)(void *o_buf, int o_size);  //过程函数类型
typedef int (*hal_callback_func_t)(int msg, void *param);  //回调函数类型
typedef void (*hal_swi_func_t)(void);

//eCos ISR/DSR函数原型
typedef cyg_uint32 (*hal_isr_t)(cyg_vector_t vector, cyg_addrword_t data);
typedef void (*hal_dsr_t)(cyg_vector_t vector, cyg_ucount32 count, cyg_addrword_t data);
typedef void (*hal_moniter_fn_t)(cyg_handle_t alarm_handle, cyg_addrword_t data);

typedef struct {
    cyg_handle_t     m_cnt_hdl;		//监视CNT的handle
    cyg_handle_t     m_alarm_hdl;	//监视告警器handle
    cyg_alarm        m_alarm_obj;
    hal_moniter_fn_t m_monitor_fn;
}hal_monitor_t;

//+++_s 20121129 added by ChenQi
int hal_call_vse_func(unsigned long i_command, unsigned long *i_buffer_size);
//+++_e 20121129

int hal_get_version(unsigned int* o_ver);
int hal_lib_init(void);
unsigned long hal_get_app_ver(void);
void hal_syscall_secure_func(void *i_func);

//+++_s 20130131 added by JimZhang
int hal_cam_rst_cnt_init(void);
int hal_get_cam_rst_cnt(void);
//+++_e 20130131

unsigned long hal_get_cycle_fifo_remain(unsigned long i_head, unsigned long i_tail, unsigned long i_size);
unsigned long hal_get_cycle_fifo_usage(unsigned long i_head, unsigned long i_tail, unsigned long i_size);

void hal_correct_sys_tick(void);

#ifdef __cplusplus
}
#endif

#endif // __HAL_COMMON_H
