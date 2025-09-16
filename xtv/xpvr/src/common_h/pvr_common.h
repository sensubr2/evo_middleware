/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: PVR common definitions

  ===========================================================================
  VSS file:    $Workfile: PSC_common.h $    $Revision: 64 $
  VSS last change:    $Author: Snovogro $    $Date: 9/26/04 1:42p $    $Modtime: 9/26/04 1:41p $

\*****************************************************************************/


#ifndef _PVR_COMMON_H_
#define _PVR_COMMON_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */
#include "xdebug_ng.h"
#include "pscser_common.h"
#include "mil_xtv_pvr_milestones.h"
#include "mil_debug_api.h"
#include "type2str.h"
#ifdef ENABLE_LP64_SUPPORT
#include "uplayer.h"
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define XPVR_IP_LIVE_SPEED_ILLEGAL	(0xFFFFFFFF) /*!< @brief Illegal value for ip live speed. */
#define XPVR_IP_LIVE_OFFSET_ILLEGAL	(0xFFFFFFFF) /*!< @brief Illegal value for ip live offset. */
#define XPVR_IP_LIVE_ORIGIN_ILLEGAL	(0xFFFFFFFF) /*!< @brief Illegal value for ip live origin. */
#define XPVR_LIVE_TYPE_DEFAULT      (0xFFFFFFFF) /*!< @brief value in case of Default Live  */
#define XPVR_LIVE_TYPE_REVIEW_BUFFER (0x1)       /*!< @brief value in case of RB Live  */

/*****************************************************************************/

/* XDEBUG group id - for filtering of debug output for this component */
#ifndef _XDEBUG_NG_H_
XDEBUG_DEFINE_GROUP_INFO(XDEBUG_G_PVR, "PVR");
#endif

/* XDEBUG file ids - for filtering of debug output for specific source files */
typedef enum PVR_FILE_ID_ {

	E_XDEBUG_PVR_PVR_FILE_ID = 1,
	E_XDEBUG_PVR_RECORD_FILE_ID,
	E_XDEBUG_PVR_PLAY_FILE_ID,
	E_XDEBUG_PVR_VOD_PLAY_FILE_ID,
	E_XDEBUG_PVR_LIVE_FILE_ID,
	E_XDEBUG_PVR_DTUNE_FILE_ID,
	E_XDEBUG_PVR_RB_FILE_ID,
	E_XDEBUG_PVR_UTIL_FILE_ID,
	E_XDEBUG_PVR_PSC_RCM_FILE_ID,
	E_XDEBUG_PVR_PLUGIN_MGR_FILE_ID,
	E_XDEBUG_PVR_PPC_FILE_ID

} PVR_FILE_ID;


#ifdef XDEBUG_LEVEL_EAPI_ENABLED
#define TYPE2STR_EAPI_XLOCATOR(pXlocator, str) TYPE2STR_Xlocator((pXlocator), (str))
#define TYPE2STR_EAPI_XLOCATOR_EVENT(pXlocator, str) TYPE2STR_XlocatorEvent((pXlocator), (str))
#define TYPE2STR_EAPI_XLOCATOR_FILE(pXlocator, str) TYPE2STR_XlocatorFile((pXlocator), (str))
#else /* XDEBUG_LEVEL_EAPI_ENABLED */
#define TYPE2STR_EAPI_XLOCATOR(pXlocator, str)
#define TYPE2STR_EAPI_XLOCATOR_EVENT(pXlocator, str)
#define TYPE2STR_EAPI_XLOCATOR_FILE(pXlocator, str)
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
PUBFUNC PLAYER_ERROR_REASON Pvr_convertUplayerErrorResult(XRECORD_REASON reason);
#endif

#endif /* _PVR_COMMON_H_ */

