/*
    Copyright (c) NDS Limited 2005

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/* ms_sys_init.c
 * Author: Gal Moshitch
 * Date :  27-Feb-2007
 *
 * This source file implements the methods outlined in ms_sys_init.h.
 *
 */


/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include <string.h> /* memset, memcpy, strlen */

#include "ms_fusion.hpp"
#include "ms_sys_init.h"
#include "msm_common.h"
#include "ms_xdebug.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_SYS_INIT_FILE_ID, "MS_SYS_INIT");

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS MS_RunLevelRequest(SYSINIT_RunLevelRequest new_level, 
				 SYSINIT_ComponentHandle handle)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_RunLevelRequest");

    MSM_STATUS status = MSM_STATUS_OK;
    switch (new_level)
    {
	case SYSINIT_RunLevelRequestInitialise:
	    /* nothing to do */
	    break;
	    
        case SYSINIT_RunLevelRequestPrepare:
#ifdef STBS_USER_BREAKPOINT
            /* 
	       KTAL: for STBS debugging.
	       TODO: when finish debugging at STBS,
	       dump this ugly workaround to the garbage bag of history.
	    */
	    __asm int 3;
#endif /* STBS_USER_BREAKPOINT */

	    /*
	      do all initializations in this stage.
	      this is done by calling MS_DEVICEMAN_Init which in turn
	      will initialize the core of MediaStreamer 
	    */
	    if (MS_FUSION_InitInternal() != MS_STATUS_OK)
	    {
		status = MSM_STATUS_NOT_OK;
	    }
            break;

        case SYSINIT_RunLevelRequestActive:
	    if(MS_FUSION_InitExternalActiveLevel() != MS_STATUS_OK)
	    {
		XDEBUG_WARN1_0("SYSINIT_RunLevelRequestActive ,first init failed "); 
		status = MSM_STATUS_NOT_OK;
	    }
	    if(MS_FUSION_InitExternalPVRLevel() != MS_STATUS_OK)
	    {
		XDEBUG_WARN1_0("SYSINIT_RunLevelRequestActive , second init failed "); 
		status = MSM_STATUS_NOT_OK;
	    }
            break;

	case SYSINIT_RunLevelRequestPVR:
	    /* nothing to do */
            break;

        case SYSINIT_RunLevelRequestStandby:
	    /* nothing to do */
            break;

        case SYSINIT_RunLevelRequestShutdown:
	    /*
	      Call MS_DEVICEMAN_Term which in turn will terminate
	      the core of the MediaStreamer
	    */
	    if (MS_FUSION_Term() != MS_STATUS_OK)
	    {
		status = MSM_STATUS_NOT_OK;
	    }
            break;

        case SYSINIT_RunLevelRequestUndef:
        case SYSINIT_RunLevelRequestLastValue:
            /* status already == SYSINIT_STATUS_NOT_OK; */
            break;

    }

    return status;
}
