/*
Copyright (c) NDS Limited 2012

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
 * pan_status.h - Instances of SYSTEM_STATUS, for pamorama's internal usage (note: PANMW have it's own statuses)
 */

#ifndef PAN_STATUS_H
#define PAN_STATUS_H

#include "system_common.h"

#define PAN_STATUS_OK	 		(SYSTEM_MAKE_COMPONENT_STATUS(PANORAMA_AGENT_COMP_ID, 0, SEVERITY_NONE,   0)) /*!< @brief Success status */
#define PAN_STATUS_FAILURE	 	(SYSTEM_MAKE_COMPONENT_STATUS(PANORAMA_AGENT_COMP_ID, 0, SEVERITY_SEVERE, 1)) /*!< @brief General failure status */
#define PAN_STATUS_UNSUPPORTED 		(SYSTEM_MAKE_COMPONENT_STATUS(PANORAMA_AGENT_COMP_ID, 0, SEVERITY_SEVERE, 2)) /*!< @brief function not supported status */
#define PAN_STATUS_INVALID_ARGUMENTS 	(SYSTEM_MAKE_COMPONENT_STATUS(PANORAMA_AGENT_COMP_ID, 0, SEVERITY_SEVERE, 3)) /*!< @brief Invalid argument failure */

#endif /* PAN_STATUS_H */

