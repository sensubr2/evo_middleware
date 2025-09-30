/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#ifndef IPC_COMMON_H
#define IPC_COMMON_H

#include <stdint.h>
#include "system_common.h"

/** @cond PRIVATE_API */

/** @defgroup IPC_CFG IPC config file definitions.
  * @{
  */

#define IPC_CONFIG_FILENAME                         (char*)"ipc.cfg"

#define IPC_SERVER_ID                               (1)
#define IPC_CLIENT_ID                               (2)
#define IPC_WRAPPER_ID                              (3)
#define IPC_TL_ID                                   (4)

/** @} */

/** @endcond PRIVATE_API */

/** @cond PUBLIC_API */

/** @defgroup IPC_COMMON Common IPC types and definitions
  * @{
  */

#define IPC_MAX_MESSAGE_LENGTH                      (65535) /*!< @brief Max message length */

#define IPC_HANDLE_INVALID                          (0U)    /*!< @brief Invalid handle value, used for both server and client */

/** @brief Handle uniquely identifying the connection between a client library and a component interface.*/
typedef uint32_t IPC_ConnectionHandle;

/** @brief A numerical value representing the version of a component instance.*/

typedef uint32_t IPC_ComponentVersion;

/** @brief A numerical value representing the version of a client library instance.*/
typedef uint32_t IPC_ClientVersion;

/** @brief A numerical value used to uniquely identify a message within the context of a specific interface.*/
typedef uint32_t IPC_MessageId;

/** @brief Returns the IPC version string.
  * @param[out] pStaticVersionString null terminated version string.
  * @retval #IPC_STATUS_OK
  *
  * Retrieves the standard component version string, whose length cannot
  * exceed COMPONENT_MAX_VERSION_STRING_LENGTH.
  */
SYSTEM_STATUS IPC_GetVersionString(char *pStaticVersionString);

/** @} */

/** @endcond PUBLIC_API */

#endif
