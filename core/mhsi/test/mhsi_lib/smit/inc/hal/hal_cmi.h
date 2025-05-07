/*******************************************************************************
* Copyright (C), 2003-2011, Shenzhen State Micro Technology Co., Ltd.(SMiT)
*                        All rights reserved
* File name:   hal_cmi_api.h
* Author:       Eric Liu
* Version:      1.0
* Date:         2011-03-22
* Description:  SM1670 cmi hal api
* History:
*               Eric Liu  2011-03-22 v1.0  created
*******************************************************************************/

#ifndef __HAL_CMI_H
#define __HAL_CMI_H

#include "hal_errors.h"
#include "hal_common.h"

#ifdef  __cplusplus
extern "C" {
#endif

#define CMI_BUF_LENGTH_MIN  16
#define CMI_BUF_LENGTH_MAX  4096

enum
{
    HAL_CMI_READY_LOW = 0,  //set ready to low
    HAL_CMI_READY_HIGH,     // set ready to high
};


typedef enum cmi_error_e
{
    HAL_CMI_ERROR_ARGUMENT = HAL_CMI_ERROR_BASE,
    HAL_CMI_ERROR_CIS_TYPE,              //CIS类型错误
    HAL_CMI_ERROR_STATE_ARGUMENT,        //状态错误
    HAL_CMI_ERROR_LEN_NOT_ACCEPTED,      //长度错误
    HAL_CMI_ERROR_NOT_SEND_FINISHED,     //TPDU没有发送完成
    HAL_CMI_ERROR_NULL_POINTER,          //空指针
    HAL_CMI_ERROR_BUF_OVERFLOW,          //溢出
    HAL_CMI_ERROR_BUF_UNDERFLOW,         //下溢
    HAL_CMI_ERROR_BUF_ACCESS_CONTENTION, //访问冲突
    HAL_CMI_ERROR_BUF_WRITE,             //buf写错误，WE=1
    HAL_CMI_ERROR_BUF_READ,              //buf读错误，RE=1
    HAL_CMI_ERROR_BUF_SIZE,              //发送或接受数据的size错误
} cmi_error_t;

typedef enum cis_type_e
{
    HAL_CMI_CIS_NONE = 0x0,   //none cis
    HAL_CMI_CIS_GENERAL,      //genral cis
    HAL_CMI_CIS_CIPLUS_V1_2,  //ciplus 1.2
    HAL_CMI_CIS_CIPLUS_V1_3,  //ciplus 1.3
    HAL_CMI_CIS_USER = 0x80,  //user define
} cmi_cis_type_t;

/**
 * 回调事件：
 * 接口复位事件，buffersize作为参数输出。
 * 接收数据事件，cmi_lpdu_t结构指针作为参数输出。
 * 发送数据事件，没有参数。
 */
typedef enum cmi_callback_msg_e
{
    HAL_CMI_RS,               // Callback due to cmi reset
    HAL_CMI_RECEIVED_NOTIFY,  // Callback due to cmi received data
    HAL_CMI_SEND_FINISH,      // Callback due to send data
} cmi_callback_msg_t;

typedef struct cmi_lpdu_s
{
    unsigned int tid;     //TID
    unsigned char more;   //MORE OR LAST
    unsigned int len;     //TPDU/LPDU length
} cmi_lpdu_t;

typedef struct cmi_cis_cfg_s
{
    cmi_cis_type_t cis_type;   //cis type
    unsigned int cis_len;      //cis length
    unsigned char *pcis;       //user-define CIS
} cmi_cis_cfg_t;

 /*******************************************************************************************
 * Description   : Loads Common Interface Structure and initialices internal data structures.
 ********************************************************************************************/
int hal_cmi_init(cmi_cis_cfg_t *i_stdata);

 /******************************************************************************
 * Description   : Reads a link protocol data unit from the host.
 ******************************************************************************/
int hal_cmi_received_data(unsigned char* o_tid, unsigned char* o_more, unsigned char* o_lpdu, unsigned long* o_len);

 /******************************************************************************
 * Description   : Reads a link protocol data unit from the host.
 ******************************************************************************/
int hal_cmi_send_data(unsigned char i_tid, unsigned char i_more, unsigned char* i_tpdu, unsigned long i_len);

 /*******************************************************************************
 * Description   :register callback function
 *******************************************************************************/
int hal_cmi_register_callback(hal_callback_func_t i_func);

/*******************************************************************************
 * Description   :get the  CMI_COR register
 *******************************************************************************/ 
int hal_cmi_get_cor(unsigned long *o_status);

/*******************************************************************************
 * Description   :set the ready 
 *******************************************************************************/
int hal_cmi_set_ready(unsigned long i_level);


#ifdef  __cplusplus
}
#endif


#endif // __HAL_CMI_H
