/*****************************************************************************
*  Copyright (c) 2022  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name       : IRIS-IMPL-EVO
*  Task/Module Name   : IRIS-IMPL utils
*  File Name          : iris-impl-util-mem.h
*  Author             :
*  Originated         :
*
*  Description        : External Interfaces provided by IRIS-SDK Wrapper
*
******************************************************************************/

#ifndef _IRIS_IMPL_MEMUTIL_H_
#define _IRIS_IMPL_MEMUTIL_H_

/**
* @addtogroup  IRIS_IMPL
*  @{
*/

/*****************************************************************************\
Include files
\*****************************************************************************/
#include "iris-impl-types.h"

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************\
Definitions
\*****************************************************************************/

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */
typedef void* IRIS_IMPL_MEM_POOLHANDLE;

/*****************************************************************************\
Functions prototypes
\*****************************************************************************/
IRIS_IMPL_STATUS IRIS_IMPL_UTIL_MEM_AllocateStaticP(IRIS_IMPL_MEM_POOLHANDLE poolHandle,uint32_t Size,void **ptr);
IRIS_IMPL_STATUS IRIS_IMPL_UTIL_MEM_FreeStaticP(IRIS_IMPL_MEM_POOLHANDLE poolHandle,void *ptr);
IRIS_IMPL_STATUS IRIS_IMPL_UTIL_MEM_Lockpool(void);
IRIS_IMPL_STATUS IRIS_IMPL_UTIL_MEM_Unlockpool(void);
IRIS_IMPL_STATUS IRIS_IMPL_UTIL_MEM_CreatePool (IRIS_IMPL_MEM_POOLHANDLE* poolHandle,uint32_t poolSize);
IRIS_IMPL_STATUS IRIS_IMPL_UTIL_MEM_DestroyPool(IRIS_IMPL_MEM_POOLHANDLE poolHandle);

#ifdef IRIS_IMPL_UTIL_MEM_ALLOC_INFO
void iris_impl_util_mem_PrintAllocList(iris_impl_mem_alloc_list *m_node);
#endif

#ifdef __cplusplus
}
#endif

#endif /* _IRIS_WRAPPER_MEMUTIL_H_ */

