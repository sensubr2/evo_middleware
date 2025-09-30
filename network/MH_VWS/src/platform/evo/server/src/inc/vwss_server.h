/*
 * Copyright (c) NDS Limited 2012
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 *
 */

#ifndef VWSS_SERVER_H_INCLUDED
#define VWSS_SERVER_H_INCLUDED

#include <stdbool.h>
#include "vws_task.h"

/** @cond PRIVATE_API */

/** @defgroup VWSS_SV_HELPERS VWSS server helper modules
 * @ingroup VWSS_INTERNAL
 *
 * The modules in this section are helpers that may be used by other
 * modules in the VWSS server. Usually the modules will have some state
 * which restricts their usability to the VWSS server - otherwise we'd
 * make them available to the VWSS client as well.
 */

/** @addtogroup VWSS_INTERNAL
 * @{
 */

 /** VWS server modules bitmap vaules */
#define VWS_SERVER_MODULE_NONE    (0x00)       /* VWS proxy-only mode */
#define VWS_SERVER_MODULE_MD      (0x01)       /* VWS server metadata support */
#define VWS_SERVER_MODULE_PREFS   (0x02)       /* VWS server platform support */
#define VWS_SERVER_MODULE_MEDIA   (0x04)       /* VWS server media support */
#define VWS_SERVER_MODULE_MONITOR (0x08)       /* VWS server monitor support */
#define VWS_SERVER_MODULE_BCCM    (0x10)       /* VWS server BCCM support */
#define VWS_SERVER_MODULE_ALL     (0x1F)       /* VWS server full support */

//#define VWS_SKELETON_MODULES (VWS_SERVER_MODULE_MD | VWS_SERVER_MODULE_PL | VWS_SERVER_MODULE_MEDIA | VWS_SERVER_MODULE_MONITOR)

#define VWS_SERVER_MODULE_PLATFORM (VWS_SERVER_MODULE_MD | VWS_SERVER_MODULE_PREFS | VWS_SERVER_MODULE_MEDIA | VWS_SERVER_MODULE_MONITOR)


/********************/
/* Useful functions */

/** Export running state within VWSS.
 *
 * Other modules may need to know runlevel information. We encapsulate
 * the runlevel so other modules don't need to see SYSINIT.
 *
 * @retval true The component is active.
 *
 * @retval false The component is not ready.
 */
bool VWS_IsRunning(void);

/** Export PVR capability within VWSS.
 *
 * Other modules may need to know runlevel information. We encapsulate
 * the runlevel so other modules don't need to see SYSINIT.
 *
 * @retval true The component can do PVR activity.
 *
 * @retval false The component is not allowed to do PVR functionality.
 */
bool VWS_IsPVRAvailable(void);

/** ITC handler to action run level requests
 *
 * @param[in] payload ITC payload.
 */
void VWSS_DoRunLevelRequest(const void *payload);

/** ITC handler to action restful requests
 *
 * @param[in] payload ITC payload.
 */
void VWSS_ProcessRestfulRequest(const void *payload);

/** This function handles SIM messages. The msg type
 *  and additional data are defined in the payload 
 *
 */
void VWSS_HandleSimMessage(const void *payload);

/**
 */
int VWSS_DispatchTask(VWS_TASK_HANDLER handler, void *taskData, uint32_t dataSize);


/** Returns activated VWS modules (read from config)
 * @param[out] pServerBmp - bitmap of all activated vws modules
*/
void VWS_GetServerActivatedModules(uint16_t *pServerBmp);


/** @} */

/** @endcond */

#endif /* VWSS_SERVER_H_INCLUDED */
