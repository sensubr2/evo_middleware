
/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Implements the function that resolve the
                           priorities and stack sizes of the threads
                           in media streamer when running in fusion project.


  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $


\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "ms_xdebug.h"
#include "thread_params.h"
#include "config_mgr.h"
#include "ms_common.hpp"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_THREAD_PARAMS_FILE_ID,
			"thread_params_fusion.c");

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Implementation
\*****************************************************************************/

/*===========================================================================*/
void THREAD_PARAMS_GetThreadPriority(MS_PORT_THREAD_TYPE  thread_type,
		       int 	        *p_priority)
{
    XDEBUG_DEFINE_FUNC_INFO("THREAD_PARAMS_GetThreadPriority");

    MS_STATUS status = MS_STATUS_OK;

    switch (thread_type)
    {
	case E_MS_PORT_THREAD_TYPE_EVENT_MGR:
	    status = CONFIG_MGR_GetValueUnsignedInt32("EVENT_MGR_THREAD_PRIORITY" ,(XULONG*)p_priority); 
	    MS_ASSERT(MS_STATUS_OK == status); 	   
	    break;

	case E_MS_PORT_THREAD_TYPE_CDI_WT:
	    status = CONFIG_MGR_GetValueUnsignedInt32("CDI_WT_THREAD_PRIORITY" ,(XULONG*)p_priority); 
	    MS_ASSERT(MS_STATUS_OK == status); 	   
	    break;

	case E_MS_PORT_THREAD_TYPE_MDI_WT:
	    status = CONFIG_MGR_GetValueUnsignedInt32("MDI_WT_THREAD_PRIORITY" ,(XULONG*)p_priority); 
	    MS_ASSERT(MS_STATUS_OK == status); 	   
	    break;
	case E_MS_PORT_THREAD_TYPE_RANGE_MGR_WT:
	    status = CONFIG_MGR_GetValueUnsignedInt32("RANGE_MGR_THREAD_PRIORITY" ,(XULONG*)p_priority); 
	    MS_ASSERT(MS_STATUS_OK == status); 	   
	    break;
	case E_MS_PORT_THREAD_TYPE_RANGE_WT:
	    status = CONFIG_MGR_GetValueUnsignedInt32("RANGE_THREAD_PRIORITY" ,(XULONG*)p_priority); 
	    MS_ASSERT(MS_STATUS_OK == status); 	   
	    break;

	case E_MS_PORT_THREAD_TYPE_DEV_RES_WT:
	    status = CONFIG_MGR_GetValueUnsignedInt32("DEV_RES_WT_THREAD_PRIORITY" ,(XULONG*)p_priority); 
	    MS_ASSERT(MS_STATUS_OK == status); 	   
	    break;

	case E_MS_PORT_THREAD_TYPE_FS_WT:
	    status = CONFIG_MGR_GetValueUnsignedInt32("FS_WT_THREAD_PRIORITY" ,(XULONG*)p_priority); 
	    MS_ASSERT(MS_STATUS_OK == status); 	   
	    break;

	case E_MS_PORT_THREAD_TYPE_CLIENT_NFY:
	    status = CONFIG_MGR_GetValueUnsignedInt32("CLIENT_NFY_THREAD_PRIORITY" ,(XULONG*)p_priority); 
	    MS_ASSERT(MS_STATUS_OK == status); 	   
	    break;

	case E_MS_PORT_THREAD_TYPE_NETWORK:
	    status = CONFIG_MGR_GetValueUnsignedInt32("NETWORK_THREAD_PRIORITY" ,(XULONG*)p_priority); 
	    MS_ASSERT(MS_STATUS_OK == status); 	   
	    break;

	case E_MS_PORT_THREAD_TYPE_AVCU_WT:
	    status = CONFIG_MGR_GetValueUnsignedInt32("AVCU_WT_THREAD_PRIORITY" ,(XULONG*)p_priority); 
	    MS_ASSERT(MS_STATUS_OK == status); 	   
	    break;
	case E_MS_PORT_THREAD_TYPE_DECODER_WRITER:
	    status = CONFIG_MGR_GetValueUnsignedInt32("DECODER_WRITER_THREAD_PRIORITY" ,(XULONG*)p_priority); 
	    MS_ASSERT(MS_STATUS_OK == status); 	   
	    break;
	    
	case E_MS_PORT_THREAD_TYPE_ABR_WT:
	    status = CONFIG_MGR_GetValueUnsignedInt32("ABR_WT_THREAD_PRIORITY" ,(XULONG*)p_priority); 
	    MS_ASSERT(MS_STATUS_OK == status); 	   
	    break;

	case E_MS_PORT_THREAD_TYPE_DLI_WT:
	    status = CONFIG_MGR_GetValueUnsignedInt32("DLI_WT_THREAD_PRIORITY" ,(XULONG*)p_priority); 
	    MS_ASSERT(MS_STATUS_OK == status); 	   
	    break;

	case E_MS_PORT_THREAD_TYPE_DRM_WT:
	    status = CONFIG_MGR_GetValueUnsignedInt32("DRM_WT_THREAD_PRIORITY" ,(XULONG*)p_priority); 
	    MS_ASSERT(MS_STATUS_OK == status); 	   
	    break;

	case E_MS_PORT_THREAD_TYPE_GENERAL:
	    status = CONFIG_MGR_GetValueUnsignedInt32("GENERAL_WT_PRIORITY" ,(XULONG*)p_priority); 
	    MS_ASSERT(MS_STATUS_OK == status); 	   
	    break;
	case E_MS_PORT_THREAD_TYPE_INVALID:
	case E_MS_PORT_THREAD_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid thread type");
	    break;

    }
   
}





