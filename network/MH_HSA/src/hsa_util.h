/*****************************************************************************
*  Copyright (c) 2015  : Cisco
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems Inc. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Task/Module Name    : http server agent
*  File Name           : hsa_util.h
*  Description         : Generic Platform interfaces
*
******************************************************************************/

#ifndef _INCLUDE_HSA_UTIL_DEFINED_
#define _INCLUDE_HSA_UTIL_DEFINED_

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

#define HSA_HTTPSERVER_UTIL       (0x1)
#define HSA_OS_UTIL               (0x2)
#define HSA_MEM_UTIL              (0x4)
#define HSA_CONFIG_UTIL           (0x8)
#define HSA_DIAG_UTIL             (0x10)

#define HSA_ALL_UTILS ( HSA_HTTPSERVER_UTIL | HSA_OS_UTIL | HSA_MEM_UTIL | HSA_CONFIG_UTIL | HSA_DIAG_UTIL)


typedef enum _HSA_UTIL_STATUS_
{
    HSA_UTIL_INIT_STATUS_UNDEF,
    HSA_UTIL_INIT_STATUS_UNINITIALIZED,
    HSA_UTIL_INIT_STATUS_INITIALIZED
}HSA_UTIL_INIT_STATUS;

#ifdef __cplusplus
}
#endif
#endif /* _INCLUDE_HSA_UTIL_DEFINED_ */

