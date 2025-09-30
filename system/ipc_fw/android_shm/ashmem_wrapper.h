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
*  File Name                   : ashmem_wrapper.h
*  Author                      : LokeshB
*  Originated                  : 22/05/2017
*
*  Description                 : This file provide the interfaces that are
*                                required to perform IPC operations using
*                                android's native binders.
*
*******************************************************************************/

#ifndef __INC_ASHMEM_WRAPPER_H__
#define __INC_ASHMEM_WRAPPER_H__

#include <stdint.h>
#include <sys/types.h>

#ifdef __cplusplus
extern  "C"
{
#endif

/*! @file ashmem_wrapper.h
 *  @brief  API header file for ASHMEMLIB supporting shared memory
 *          using android's native binders.
 *
 * This file provides all the exposed data structures and interfaces from
 * ASHMEMLIB to perform shared memory operations.
 */

#ifndef true
#define true    1
#endif

#ifndef false
#define false   0
#endif

#ifndef bool
#define bool    int
#endif

/*******************************************************************************
 *  Function Name : android_shm_open
 ******************************************************************************/
/*!
 * @brief       Create or Open Shared Memory
 *
 * @param[in]   shared_mem_name - Shared Memory Name that needs to be created.
 *                                To know created shared memory "$cat /proc/<pid>/maps"
 *
 * @param[in]   is_server - true/false to notify about the caller
 *
 * @param[in]   size - Size of the memory to be created
 *
 * @retval      fd      On success, this function returns non-negative file descriptor.
 *                      On failure, this function returns -1
 *
 * Can be called by IPC Wrapper Library.
 */
int android_shm_open(const char *shared_mem_name,
                     int size,
                     bool is_server);

/*******************************************************************************
 *  Function Name : android_shm_unlink
 ******************************************************************************/
/*!
 * @brief       Destroy/Unlink Existing Shared Memory
 *
 * @param[in]   shared_mem_name - Existing Shared Memory Name that needs to be unlinked.
 *                                To know created shared memory "$cat /proc/<pid>/maps"
 *
 * @param[in]   is_server - true/false to notify about the caller
 *
 * @retval      On success, this function returns 0
 *              On failure, this function returns -1
 *
 * Can be called by IPC Wrapper Library.
 */
int android_shm_unlink(const char *shared_mem_name,
                       bool is_server);

#ifdef __cplusplus
}
#endif

#endif /* __INC_ASHMEM_WRAPPER_H__ */

