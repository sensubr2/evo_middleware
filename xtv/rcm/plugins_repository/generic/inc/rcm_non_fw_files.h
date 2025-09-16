/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: define file numers of files that are not part of the framework
  for the use of XDEBUG. This file does not contain a legal structure by itself.
  It is designed to be used at one place only - at the end of RCM_FILE_ID enum
  (see rcm_common.h).
\*****************************************************************************/

#ifndef _RCM_NON_FW_FILES_H_
#define _RCM_NON_FW_FILES_H_



/* This file is included within the scope of an enum. THERE SHOULD BE NOTHING
HERE EXCEPT THE ENUMERATIONS OF THE FILE IDs. Last one should not include a
comma */

	/* Projects */
	E_RCM_FILE_ID_PROJ_OBC_VIEWS,

	/* DualTV */
	E_RCM_FILE_ID_DISCOVERY,
	E_RCM_FILE_ID_ASSIGNMENT_POLICY,
	E_RCM_FILE_ID_CONFIGURATOR,
	E_RCM_FILE_ID_CONFLICT_POLICY,
	E_RCM_FILE_ID_DISCOVERY_CFG,
	E_RCM_FILE_ID_OBC_SPECIFIC_VIEWS,
	E_RCM_FILE_ID_RCM_PROJ_FUNCS,

	/* Shared plugins */

	/* Conflict related */
	/* Src */
	E_RCM_FILE_ID_DISK_BOOK_CONF,
	E_RCM_FILE_ID_DISK_BOOK_FACTORY,
	E_RCM_FILE_ID_DISK_IMM_CONF,
	E_RCM_FILE_ID_DISK_IMM_FACTORY,
	E_RCM_FILE_ID_REMINDER_BOOK_CONF,
	E_RCM_FILE_ID_REMINDER_BOOK_FACTORY,
	E_RCM_FILE_ID_TUNER_BOOK_CONF,
	E_RCM_FILE_ID_TUNER_BOOK_FACTORY,
	E_RCM_FILE_ID_TUNER_DISK_IMM_CONF,
	E_RCM_FILE_ID_TUNER_DISK_IMM_FACTORY,
	E_RCM_FILE_ID_TUNER_IMM_CONF,
	E_RCM_FILE_ID_TUNER_IMM_FACTORY,
    E_RCM_FILE_ID_RESOLVE_INSTRUCTIONS,
	E_RCM_FILE_ID_FAST_FORWARD,
    E_RCM_FILE_ID_DISK_SAVE_CONF,
    E_RCM_FILE_ID_DISK_SAVE_FACTORY,

	/* Job Related */
	/* Src */
	E_RCM_FILE_ID_LIVE_FACTORY,
	E_RCM_FILE_ID_LIVE_JOB,
	E_RCM_FILE_ID_LIVE_JOB_RESOURCES,
	E_RCM_FILE_ID_RB_FACTORY,
	E_RCM_FILE_ID_RB_JOB,
	E_RCM_FILE_ID_RB_JOB_RESOURCES,
	E_RCM_FILE_ID_RECORDING_FACTORY,
	E_RCM_FILE_ID_RECORDING_JOB,
	E_RCM_FILE_ID_RECORDING_JOB_RESOURCES,
	E_RCM_FILE_ID_JOB_RESOURES_PRIVATE,
	E_RCM_FILE_ID_CDL_JOB,
	E_RCM_FILE_ID_CDL_FACTORY,
	E_RCM_FILE_ID_DA_JOB,
	E_RCM_FILE_ID_DA_FACTORY,

	/* RM Related */
	E_RCM_FILE_ID_DISK_RESOURCE_FACTORY,
	E_RCM_FILE_ID_DISK_RESOURCE_INSTANCE,
	E_RCM_FILE_ID_TUNER_RESOURCE_FACTORY,
	E_RCM_FILE_ID_TUNER_RESOURCE_INSTANCE,
	E_RCM_FILE_ID_IP_RESOURCE_FACTORY,
	E_RCM_FILE_ID_IP_RESOURCE_INSTANCE,

#endif /* _RCM_NON_FW_FILES_H_ */
