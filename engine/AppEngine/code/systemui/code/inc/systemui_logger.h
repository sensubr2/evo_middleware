/*
* Copyright (c) Synamedia Limited 2021
*
* P R O P R I E T A R Y & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* Synamedia Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with Synamedia Limited.
* Use of this material without an express license from Synamedia Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*/

/**
  * ============================
  * systemui_logger.h
  * ============================
  */

#ifndef __SYSTEMUI_LOGGER_H__
#define __SYSTEMUI_LOGGER_H__

#if (defined _DEBUG  || defined WIN32)
#define EPGE_DBG(params)        printf("[SYSTEMUI] : [%s][%s][%d]", __FILE__, __FUNCTION__, __LINE__); printf params; printf("\n");
#define EPGE_DBG_PARAM(params)  printf("[SYSTEMUI] : [%s][%s][%d]", __FILE__, __FUNCTION__, __LINE__); printf params; printf("\n");

#define EPGE_ENTRY_DBG(params)  printf("[SYSTEMUI] : [%s][%s][%d]", __FILE__, __FUNCTION__, __LINE__); printf params; printf(" Entry ..!!\n");
#define EPGE_EXIT_DBG(params)   printf("[SYSTEMUI] : [%s][%s][%d]", __FILE__, __FUNCTION__, __LINE__); printf params; printf(" Exit ..!!\n");
#define EPGE_ERROR_DBG(params)  printf("[SYSTEMUI] : ERROR - [%s][%s][%d]", __FILE__, __FUNCTION__, __LINE__); printf params; printf("\n");
#else
#define EPGE_DBG(params)
#define EPGE_DBG_PARAM(params)

#define EPGE_ENTRY_DBG(params)
#define EPGE_EXIT_DBG(params)
#define EPGE_ERROR_DBG(params)
#endif

#endif /* __SYSTEMUI_LOGGER_H__ */

