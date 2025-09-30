/*
Copyright (c) NDS Limited 2011

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#ifndef IPC_TL_COMMON_H_
#define IPC_TL_COMMON_H_

#include "system_common.h"
#include "ipc_common.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef uint32_t IPC_TL_Handle;
#define IPC_TL_NULL_HANDLE ((IPC_TL_Handle)0U)

/*!< @brief value to indicate IPC_TL Receive function should wait indefinitely f
 * for a response. */
#define IPC_TL_WAIT_FOREVER (0xFFFFFFFFU)

/*!< @brief Control event sent to server upon client connection to the IPC_TL. */
#define IPC_TL_CONNECTION_EVENT (0xFFFFFFFFU)

/*!< @brief Control event sent to server upon client connection to the IPC_TL. */
#define IPC_TL_DISCONNECTION_EVENT (0xFFFFFFFEU)

/* IPC_TL status values */
#define IPC_TL_STATUS_OK \
    (SYSTEM_MAKE_COMPONENT_STATUS(IPC_COMP_ID, IPC_TL_ID, SEVERITY_NONE,   0U))   /**!< @brief Operation completed successfully */
#define IPC_TL_STATUS_FAIL \
    (SYSTEM_MAKE_COMPONENT_STATUS(IPC_COMP_ID, IPC_TL_ID, SEVERITY_SEVERE, 1U))   /**!< @brief Operation failed */
#define IPC_TL_STATUS_TIMEOUT \
    (SYSTEM_MAKE_COMPONENT_STATUS(IPC_COMP_ID, IPC_TL_ID, SEVERITY_SEVERE, 2U))   /**!< @brief Operation failed due to timeout */

#ifdef __cplusplus
}
#endif

#endif /* IPC_TL_COMMON_H_ */
