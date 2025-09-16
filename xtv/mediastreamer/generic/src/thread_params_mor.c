
/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Implements the function that resolve the
                           priorities and stack sizes of the threads
                           in media streamer when running in mor project.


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
#include "xporting.h"
#include "config_mgr.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_THREAD_PARAMS_FILE_ID,
			"thread_params_mor.c");

/* the threads priorities is being set not only by the
   project, but also by the feature set.
   For PVR feature we need the highest priorities, but
   if no PVR, and only other features the priorities can be
   lower.
   @todo What about play-from-network, live-to-network, play-to-network ?
   @todo Set the correct priorities for non-PVR */
#ifdef ENABLE_PVR
#define MS_THREAD_CLIENT_NFY_PRIORITY X_NDS_OS_PRIORITY_26
#else
#define MS_THREAD_CLIENT_NFY_PRIORITY X_NDS_OS_PRIORITY_24 /* for ucos, priority 26 is taken by another thread */
#endif /* ENABLE_PVR */

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static int NumFSThreads = 0; /*
			       This counter is needed to create unique
			       proirities for all threads. This is required
			       since in metro, X_NDS is above uCos which
			       requires unique priorities
			     */

static int NumNetworkThreads = 0; /*counter of the network threads*/

static int NumDecoderWriterThreads = 0; /* counter of the decoder writer threads*/

/*****************************************************************************\
  \Implementation
\*****************************************************************************/

/*===========================================================================*/
void THREAD_PARAMS_GetThreadPriority(MS_PORT_THREAD_TYPE  thread_type,
#ifdef ENABLE_LP64_SUPPORT
                                                 uintptr_t        *p_priority)
#else
		       int 	        *p_priority)
#endif /*ENABLE_LP64_SUPPORT*/
{
    XDEBUG_DEFINE_FUNC_INFO("THREAD_PARAMS_GetThreadPriority");

    switch (thread_type)
    {
	case E_MS_PORT_THREAD_TYPE_EVENT_MGR:
            /* KTAL @todo is this thread priority too high for
               PDL only builds ? */
	    *p_priority = X_NDS_OS_PRIORITY_01;
	    break;

	case E_MS_PORT_THREAD_TYPE_FS_WT:
            /* KTAL @todo is this thread priority too high for
               PDL only builds ? */
	    *p_priority = X_NDS_OS_PRIORITY_03+NumFSThreads;
	    ++NumFSThreads;
	    break;

	case E_MS_PORT_THREAD_TYPE_NETWORK:
            /* network thread pool in thread_pool.c */
	    *p_priority = X_NDS_OS_PRIORITY_36 + NumNetworkThreads;
	    NumNetworkThreads++;
	    break;
	case E_MS_PORT_THREAD_TYPE_GENERAL:
	    *p_priority = X_NDS_OS_PRIORITY_43; /* TBD */
	    break;
	case E_MS_PORT_THREAD_TYPE_AVCU_WT:
	    *p_priority = X_NDS_OS_PRIORITY_40; /* TBD */
	    break;

	case E_MS_PORT_THREAD_TYPE_DECODER_WRITER:
	    *p_priority = X_NDS_OS_PRIORITY_41 + NumDecoderWriterThreads; /* TBD */
	    NumDecoderWriterThreads++;
	    break;

	case E_MS_PORT_THREAD_TYPE_ABR_WT:/*same priority to all abr threads*/
	case E_MS_PORT_THREAD_TYPE_ABR_HTTP_WT:
	case E_MS_PORT_THREAD_TYPE_TS_PACKETIZATION_WT:
	    *p_priority = X_NDS_OS_PRIORITY_35;
	    break;
	case E_MS_PORT_THREAD_TYPE_DEV_RES_WT:
	    *p_priority = X_NDS_OS_PRIORITY_25;
	    break;

	case E_MS_PORT_THREAD_TYPE_CDI_WT:
	    *p_priority = X_NDS_OS_PRIORITY_02;
	    break;

	case E_MS_PORT_THREAD_TYPE_MDI_WT:
	    *p_priority = X_NDS_OS_PRIORITY_05;
	    break;

	case E_MS_PORT_THREAD_TYPE_CLIENT_NFY:
            /* KTAL @todo is this thread priority too high for
               PDL only builds ? */
	    *p_priority = MS_THREAD_CLIENT_NFY_PRIORITY;
	    break;

	case E_MS_PORT_THREAD_TYPE_DRM_WT:
	    *p_priority = X_NDS_OS_PRIORITY_06;
	    break;
#ifdef SYSTEM_TYPE_MOR_CDI
	case E_MS_PORT_THREAD_TYPE_MSCUNIT_LLT:
	    *p_priority = X_NDS_OS_PRIORITY_44;
	    break;
#endif /*SYSTEM_TYPE_MOR_CDI*/
#ifdef ENABLE_HTTP_SERVER_SIMULATOR
	case E_MS_PORT_THREAD_TYPE_HTTP_SERVER_SIMULATOR_WT:

#endif
	case E_MS_PORT_THREAD_TYPE_RANGE_MGR_WT:
	case E_MS_PORT_THREAD_TYPE_RANGE_WT:
	case E_MS_PORT_THREAD_TYPE_DLI_WT:
	    MS_ASSERT_ZERO("Invalid thread type in this project");
	    break;

	case E_MS_PORT_THREAD_TYPE_INVALID:
	case E_MS_PORT_THREAD_TYPE_LAST:

*p_priority = X_NDS_OS_PRIORITY_45;
		MS_ASSERT_ZERO("Invalid thread type");
	    break;

    }
    return;
}

