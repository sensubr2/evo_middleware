/*****************************************************************************\
Copyright (C) 2004  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Purpose: This file contains definitions and types that related only to specific
project.
The content of this file must be check (and may be replace) to each project.


\*****************************************************************************/

#ifndef _PROJ_JOBS_RESOURCES_H_
#define _PROJ_JOBS_RESOURCES_H_

#include "rcm_common.h"

/* IDs of resources configuration */
typedef enum _NON_FW_REQUIREMENT_ID{

	/* dummy for range setting */
	E_NON_FW_REQUIREMENT_ID_UNDEF = E_JR_REQUIREMENT_ID_LAST,

	/* defines config with tuner */
	E_NON_FW_REQUIREMENT_ID_TUNER,

	/* defines config with tuner and disk with fix+OC uses */
	E_NON_FW_REQUIREMENT_ID_TUNER_DISK_OC,

	/* defines config with disk in fix only use */
	E_NON_FW_REQUIREMENT_ID_DISK_FIX,

	/* defines a requirement for resered disk only. */
	E_NON_FW_REQUIREMENT_ID_DISK_RESERVATION,

	/* defines a requirement for resered disk only. */
	E_NON_FW_REQUIREMENT_ID_IP_DISK_OC,

	E_NON_FW_REQUIREMENT_ID_LAST
} NON_FW_REQUIREMENT_ID;

/* because there are no multiple configs requirements the requirements just
wrap the configurations. */

/* IDs of resources configuration */
typedef enum _NON_FW_CONFIG_REQ_ID{

	/* dummy for range setting */
	E_NON_FW_CONFIG_REQ_ID_UNDEF = E_JR_CONFIG_REQUIREMENT_ID_LAST,

	/* defines config with tuner */
	E_NON_FW_CONFIG_REQ_ID_TUNER,

	/* defines config with tuner and disk with fix+OC uses */
	E_NON_FW_CONFIG_REQ_ID_TUNER_DISK_OC,

	/* defines config with disk in fix only use */
	E_NON_FW_CONFIG_REQ_ID_DISK_FIX,

	/* defines conflig with reserved disk only. */
	E_NON_FW_CONFIG_REQ_ID_DISK_RESERVATION,

	/* defines conflig with reserved disk only. */
	E_NON_FW_CONFIG_REQ_ID_IP_DISK_RESERVATION,

	E_NON_FW_CONFIG_REQ_ID_LAST
} NON_FW_CONFIG_REQ_ID;

#endif
