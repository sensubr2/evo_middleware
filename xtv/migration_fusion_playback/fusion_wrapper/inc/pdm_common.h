/*
Copyright (c) NDS Limited 2005-2008

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

/*
** PROJECT		: Darwin
** COMPONENT	: $component $
** INTERFACE	: $filename.h
** IDENTIFIER	: $Id	$
** CREATION		: $date $
** AUTHOR		: $author $
** REVISION		: $revision $
** MODIFICATION	: $Author:  $    $Date:  $    $Modtime:  $
** DESCRIPTION	: PDM - Common functions
*/

/**
@if STANDALONE_ICD
@mainpage PDM ICD Main Page
@par Darwin Platform Components
- @ref PDM_COMMON
- @ref PDM_FS
- @ref PDM_FP
- @ref PDM_SMARTCARD
- @ref PDM_CONTROL
- @ref PDM_DEVICES
- @ref PDM_DEVICES_NOTIFY
- @ref PDM_DEVICES_QUERY
@endif
*/

#ifndef PDM_COMMON_H
#define PDM_COMMON_H

#include "system_common.h"
#include "sysinit_common.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @defgroup PDM_COMMON PDM_COMMON : Peripheral Device Management Common definitions
 * @{
 */

/*****************************************************************************/
/* Status codes                                                              */
/*****************************************************************************/

#define PDM_COMMON_ID       0 /*!< @brief ID for interface PDM_COMMON */
#define PDM_FP_ID           1 /*!< @brief ID for interface PDM_FP - Front Panel */
#define PDM_FS_ID           2 /*!< @brief ID for interface PDM_FS - File System */
#define PDM_DEVICES_ID      3 /*!< @brief ID for interface PDM Control */
#define PDM_SMARTCARD_ID    6 /*!< @brief ID for interface PDM_SMARTCARD - Smart Card interface. */
#define PDM_RELAY_ID        7 /*!< @brief ID for interface PDM_RELAY     - CDI Relays Device interface. */
#define PDM_BT_ID           8 /*!< @brief ID for interface PDM_BT Bluetooth*/

#define PDM_COMMON_STATUS_OK (SYSTEM_MAKE_COMPONENT_STATUS(PDM_COMP_ID, PDM_COMMON_ID, SEVERITY_NONE,0U))                /*!< @brief Success status for PDM COMMON */
#define PDM_COMMON_STATUS_FAILURE (SYSTEM_MAKE_COMPONENT_STATUS(PDM_COMP_ID, PDM_COMMON_ID, SEVERITY_SEVERE,1U))         /*!< @brief Failure status for PDM COMMON */
#define PDM_COMMON_STATUS_NOT_IMPLEMENTED (SYSTEM_MAKE_COMPONENT_STATUS(PDM_COMP_ID, PDM_COMMON_ID, SEVERITY_FATAL, 2U)) /*!< @brief Not implemented status for PDM */
#define PDM_COMMON_STATUS_TIMEOUT (SYSTEM_MAKE_COMPONENT_STATUS(PDM_COMP_ID, PDM_COMMON_ID, SEVERITY_FATAL, 3U))         /*!< @brief Timeout status for PDM COMMON */

/*****************************************************************************/
/* Component common types                                                  */
/*****************************************************************************/

/** @cond INTERNAL_API */

/*****************************************************************************/
/* Function declarations                                                     */
/*****************************************************************************/

/**  @brief Component Run Level Change call back, provided to SYSINIT.
  *  @param[in] newstate The run level state that the client should change to.
  *  @param[in] handle An identifier unique to the component being addressed.
  *  @retval returns #SYSINIT_STATUS_OK, #SYSINIT_STATUS_NOT_OK or #SYSINIT_STATUS_IPC_PROBLEM
  *  @see SYSINIT::SYSINIT_RequestRunLevelChange
  *  @see SYSINIT::SYSINIT_ComponentRunLevelStruct
  *  @see SYSINIT::SYSINIT_StartComponents
  *
  *  Request the component to enter the specified run level.
  */
SYSTEM_STATUS PDM_RunLevelRequest(SYSINIT_RunLevelRequest newstate, SYSINIT_ComponentHandle handle);


/**  @brief Returns the PDM component version string.
  *  @param[out] pStaticVersionString null terminated version string.
  *  @retval #PDM_VERSION_STATUS_OK
  *
  *  Retrieves the standard component's version string, whose length cannot
  *  exceed #COMPONENT_MAX_VERSION_STRING_LENGTH.
  */
SYSTEM_STATUS PDM_GetVersionString(char* pStaticVersionString);

/** @endcond */

/* @} */

#ifdef __cplusplus
}
#endif

#endif /* PDM_COMMON_H */

