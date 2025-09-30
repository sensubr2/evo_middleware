/*******************************************************************************
*  Copyright (c) 2017  : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  Cisco Systems Inc. and may not be used except in accordance with the terms
*  of the license that you have entered into with Cisco Systems Inc.
*  Use of this material without an express license from Cisco Systems Inc.
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
********************************************************************************
*
*  Project Name                : ASHMEM-LIB
*  Task/Module Name            : SHM Interface
*  File Name                   : ashmem_log.h
*  Author                      : LokeshB
*  Originated                  : 22/05/2017
*
*  Description                 : This file contains the implementation required
*                                for debug logs.
*
*******************************************************************************/

#ifndef __INC_ASHMEM_LOG_H__
#define __INC_ASHMEM_LOG_H__

#ifdef __cplusplus
extern  "C"
{
#endif

#if __DEBUG
#define _SHM_LOG(...)         printf("%s|%d|%s => ", __FILE__, __LINE__, __FUNCTION__); printf(__VA_ARGS__)
#define SHM_LOGD(...)         _SHM_LOG(__VA_ARGS__)
#define SHM_LOGE(...)         _SHM_LOG(__VA_ARGS__)
#define SHM_LOGW(...)         _SHM_LOG(__VA_ARGS__)
#define SHM_LOGI(...)         _SHM_LOG(__VA_ARGS__)
#define SHM_LOGV(...)         _SHM_LOG(__VA_ARGS__)
#else
#define _SHM_LOG(...)
#define SHM_LOGD(...)         _SHM_LOG(__VA_ARGS__)
#define SHM_LOGE(...)         _SHM_LOG(__VA_ARGS__)
#define SHM_LOGW(...)         _SHM_LOG(__VA_ARGS__)
#define SHM_LOGI(...)         _SHM_LOG(__VA_ARGS__)
#define SHM_LOGV(...)         _SHM_LOG(__VA_ARGS__)
#endif

#ifdef __cplusplus
}
#endif

#endif /* __INC_ASHMEM_LOG_H__ */
