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

#ifndef __HAL_ERRORS_H
#define __HAL_ERRORS_H

#ifdef __cplusplus
extern "C"{
#endif

#define HAL_COMMON_ERROR_BASE   0x00001000
#define HAL_SC0_ERROR_BASE      0x00100000
#define HAL_CMI_ERROR_BASE      0x00200000
#define HAL_CRYPTO_ERROR_BASE   0x00300000
#define HAL_DMA_ERROR_BASE      0x00400000
#define HAL_FLASH_ERROR_BASE    0x00500000
#define HAL_ISSUE_ERROR_BASE    0x00600000
#define HAL_OTP_ERROR_BASE      0x00700000
#define HAL_TSP_ERROR_BASE      0x00800000
#define HAL_KL_ERROR_BASE       0x00900000
#define HAL_NSK2_ERROR_BASE     0x00A00000
#define HAL_VSE_ERROR_BASE      0x00B00000  //20121129 added by ChenQi
#define HAL_SDHOST_ERROR_BASE   0x00C00000  //20130307 added by Louis xiao
#define HAL_TSB_ERROR_BASE      0x00D00000

#ifdef __cplusplus
}
#endif

#endif // __HAL_ERRORS_H
