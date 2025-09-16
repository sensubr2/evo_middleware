/*****************************************************************************\
  Copyright (C) 2014  : Cisco Systems Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in Cisco Systems Ltd. without whose
  prior written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: HTTP Header Buffer Manager module implementation.
 
  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */
extern "C"{
#include "ms_types.h"
#include "ms_xdebug.h" /* for debug messages */
#include "ms_utils.hpp"
#include "ms_port.h"
#include "ms_port_mem.h"
#include "config_mgr.h"
}
#include "memory_mgr.hpp" /* For declaring and allocating memory at bootup */
#include "drm_license_buffer_mgr.hpp"

using namespace MSCPP;

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_DRM_LICENSE_BUFFER_MGR_FILE_ID, "DRM_LICENSE_BUFFER_MGR");
/*****************************************************************************\
\Functions bodies
\*****************************************************************************/

/*===========================================================================*/
MS_STATUS DRM_LICENSE_BUFFER_MGR::DeclareNeededMemory(void) 
{ 
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DRM_LICENSE_BUFFER_MGR::DeclareNeededMemory");
    MS_STATUS ms_status = MS_STATUS_OK;
    XLONG MaxTranscodePlaybacksToNetwork = 0;

    /* Read NumberOfTranscoding connections */
#ifdef ENABLE_STREAM_TO_NETWORK
    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxTranscodePlaybacksToNetwork",
                                               &MaxTranscodePlaybacksToNetwork);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
#endif

    if(MaxTranscodePlaybacksToNetwork > 0)
    {
        XDEBUG_TRACE1_2("Declare %u license buffers of size %u", MaxTranscodePlaybacksToNetwork,
                                                        DRM_CLIENT_LICENSE_INFO_LEN);
        ms_status = MEMORY_MGR::DeclareNeededMemory(DRM_CLIENT_LICENSE_INFO_LEN,
                                                    MaxTranscodePlaybacksToNetwork);
        MS_XERR_AB(ms_status == MS_STATUS_OK);
    }

XDEBUG_EXIT_POINT:
    return ms_status;
} /* end of DRM_LICENSE_BUFFER_MGR::DeclareNeededMemory */

/*===========================================================================*/
MS_STATUS DRM_LICENSE_BUFFER_MGR::AllocBuffer(_out_ char** p_addr,
                                                _out_ unsigned int* allocated_buffer_size)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DRM_LICENSE_BUFFER_MGR::allocBuffer");
    MS_STATUS ms_status = MS_STATUS_OK;

    *p_addr = (char*) MEMORY_MGR::malloc(DRM_CLIENT_LICENSE_INFO_LEN);

    /* this will happen if enough memory was not declared at bootup or if there is a memory leak */
    if(*p_addr == NULL)
    {
        ms_status = MS_STATUS_NO_MEMORY;
        XDEBUG_ERR1_0("AllocBuffer failed. Either enough memory not declared or there is a leak");
        XERR_GO(XFALSE);
    }
    else
    {
        XDEBUG_TRACE1_1("AllocBuffer returned pointer:%p", *p_addr);
        *allocated_buffer_size = DRM_CLIENT_LICENSE_INFO_LEN;
    }

XDEBUG_EXIT_POINT:
    return ms_status;
} /* end of DRM_LICENSE_BUFFER_MGR::AllocBuffer */


/*===========================================================================*/
void DRM_LICENSE_BUFFER_MGR::FreeBuffer(_in_ char* p_addr)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DRM_LICENSE_BUFFER_MGR::freeBuffer");

    XDEBUG_TRACE1_1("FreeBuffer pointer:%p", p_addr);
    MEMORY_MGR::free(p_addr);

    return;
} /* end of DRM_LICENSE_BUFFER_MGR::FreeBuffer */

