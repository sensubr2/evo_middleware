/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y		C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: XDEBUG - debug mesasages library API

  ===========================================================================

\*****************************************************************************/

#ifndef _PANORAMA_MWF_XDEBUG_H_
#define _PANORAMA_MWF_XDEBUG_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */

#include "diag_log.h"
#include "diag_common.h"

#include "systemlocator.h"
#include "systemstring.h"
#include "nds/xstd.h"


#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

char* PANORAMA_MWF_ConvertStatusToStr(SYSTEM_STATUS stat);

#define	PANORAMA_MWF_DIAG_EXIT(status )	if ((status)==PANMW_STAT_OK){\
	PANOS_LOG_RETURN("Finished successfully.\n");}\
	if ((status)==PANMW_STAT_ERR){\
	PANOS_LOG_ERROR("Finished with error: %s (0x%x)", PANORAMA_MWF_ConvertStatusToStr((status)), (status));}\
	if ((status)==PANMW_STAT_INVALID_ARGUMENTS){\
	PANOS_LOG_ERROR("Finished with error: %s (0x%x)", PANORAMA_MWF_ConvertStatusToStr((status)), (status));}\
	if ((status)==PANMW_STAT_NOT_SUPPORTED){\
	PANOS_LOG_WARN("Finished with error: %s (0x%x)", PANORAMA_MWF_ConvertStatusToStr((status)), (status));}\
	if ((status)==PANMW_STAT_FAILED_TO_RETRIVE_DATA){\
	PANOS_LOG_ERROR("Finished with error %s (0x%x)", PANORAMA_MWF_ConvertStatusToStr((status)), (status));}(void)0

#define PANORAMA_MWF_DECL_SYSCTX_MSG_FUNC
#define PANORAMA_MWF_DECL_SYSCTX_ERROR_FUNC
#define PANORAMA_MWF_SYSCTX_MSG_FUNC		NULL
#define PANORAMA_MWF_SYSCTX_ERROR_FUNC	  NULL



/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

void PANORAMA_MWF_XDEBUG_Init(void);

void PANORAMA_MWF_XDEBUG_Shut(void);




#ifdef __cplusplus
}
#endif

#endif /*_PANORAMA_MWF_XDEBUG_H_*/
