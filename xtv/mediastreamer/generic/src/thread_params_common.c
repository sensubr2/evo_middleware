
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
#include "thread_pool.h"
#include "ms_utils.hpp"



/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define NUMBER_OF_NETWORK_THREADS_PER_LIVE_TO_NET_CONNECTION 2 /* data channel and command channel  */
#define NUMBER_OF_NETWORK_THREADS_PER_PB_TO_NET_CONNECTION 2 /* data channel and command channel  */
#define NUMBER_OF_NETWORK_THREADS_PER_MEDIA_SHARE_CONNECTION 2 /*one for reading and one for cancelling  */
#define NUMBER_OF_NETWORK_THREADS_PER_UDP_CONNECTION 2 /*@todo check! */
#define NUMBER_OF_NETWORK_THREADS_PER_STREAM_FROM_NETWORK_CONNECTION 2 /*command and data channels */
/* todo: When clearkey and alternate audio are enabled together, probably this needs to be increased further */
#if defined (ALTERNATE_AUDIO_SUPPORT) || defined (MS_ENABLE_HLS_CLEARKEY_DRM)
#define NUMBER_OF_NETWORK_THREADS_PER_ABR_CONNECTION 4
#else
#define NUMBER_OF_NETWORK_THREADS_PER_ABR_CONNECTION 2
#endif
#define NUMBER_OF_NETWORK_THREADS_PER_IMPORT_CONNECTION 1
#define NUMBER_OF_NETWORK_THREADS_PER_EXPORT_CONNECTION 1
#define NUMBER_OF_DECODER_WRITER_THREADS_PER_NON_TS_CONNECTION 2
#define NUMBER_OF_DECODER_WRITER_THREADS_PER_NON_SMOOTH_STREAMING_VOD_CONNECTION 1
#define NUMBER_OF_ABR_THREADS_PER_ABR_CONNECTION 2
#define NUMBER_OF_ABR_HTTP_THREADS_PER_ABR_CONNECTION 1
#define NUMBER_OF_TS_PACKETIZATION_THREADS_PER_ABR_CONNECTION 1
#define NUMBER_OF_DLI_THREADS_PER_DLI_CONNECTION 1
#define NUMBER_OF_GENERAL_THREADS_PER_NON_DTT_CONNECTION 1
#define NUMBER_OF_NETWORK_THREADS_PER_LOCAL_IPTV_LIVE 1
#define NUMBER_OF_NETWORK_THREADS_PER_IPTV_RECORD 1
#define NUMBER_OF_NETWORK_THREADS_PER_TRANSCODE_TO_NETWORK_CONNECTION 1
#define NUMBER_OF_NETWORK_THREADS_PER_TRANSFER_TO_NET_CONNECTION 1

#ifdef SYSTEM_TYPE_MOR_CDI
/* for evolution - stack size for LLT thread, for test purposes */
#define MSCUNIT_LLT_THREAD_STACKSIZE 16384
#endif /*SYSTEM_TYPE_MOR_CDI*/
/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_THREAD_PARAMS_FILE_ID,
			"thread_params_common.c");

/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* config file values for num of threads calculation */
    static XULONG MaxServersStreamExport;
    static XULONG MaxClientStreamImport;
    static XULONG MaxPlaybacksFromHorizontalNetwork;
    static XULONG MaxStreamsFromNetwork;
    static XULONG MaxUDPClients;
    static XULONG MaxPlaybacksToNetwork;
    static XULONG MaxDTTConnections;
    static XULONG MaxLiveToNetwork;
    static XULONG MaxAdaptiveBitrateLives;
    static XULONG MaxSegmentedDownloads;
    static XULONG MaxUserContentPlaybacks;
    static XULONG MaxSmoothStreamingVods;
    static XULONG MaxLocalIPTVLive;
    static XULONG MaxIPTVRecord;
    static XULONG MaxTranscodePlaybacksToNetwork;
    static XULONG MaxTransfersToNet;

/*****************************************************************************\
  \Private functions declerations
\*****************************************************************************/


PRVFUNC XULONG  CalculateBaseTotalThreadMemory(void);

PRVFUNC XULONG  CalculateNetworkTotalThreadMemory(void);

PRVFUNC XULONG  CalculateNonTsTotalThreadMemory(void);

PRVFUNC XULONG  CalculateNetworkErrorTotalThreadMemory(void);

PRVFUNC XULONG  CalculateABRTotalThreadMemory(void);

PRVFUNC XULONG  CalculateDLITotalThreadMemory(void);

PRVFUNC XULONG  CalculateGeneralPoolTotalThreadMemory(void);

PRVFUNC XULONG  CalculateDRMPoolTotalThreadMemory(void);

PRVFUNC void OverideThreadValuesAccordingToDefines(void);

PRVFUNC void ReduceToZeroIfNeededWithWarning(XULONG *numOfParallelConnections , const char* const defineName);

/*****************************************************************************\
  \Implementation
\*****************************************************************************/

/*===========================================================================*/

PUBFUNC MS_STATUS THREAD_PARAMS_GetTotalThreadMemory(void)
{
    XULONG retval = 0;

    retval +=  CalculateBaseTotalThreadMemory();

    retval +=  CalculateNetworkTotalThreadMemory();

    retval +=  CalculateNonTsTotalThreadMemory();

    retval +=  CalculateNetworkErrorTotalThreadMemory();

    retval +=  CalculateABRTotalThreadMemory();

    retval +=  CalculateDLITotalThreadMemory();

    retval +=  CalculateGeneralPoolTotalThreadMemory();

    retval +=  CalculateDRMPoolTotalThreadMemory();

    /* HACK: MSCQ1089925_allocation_from_pool_fails_when_size_is_exact */
    retval += 16*1024;

    return retval;

}




/*===========================================================================*/
PUBFUNC MS_STATUS THREAD_PARAMS_LoadMaxConnectionsPerFeature(void)
{
    XDEBUG_DEFINE_FUNC_INFO("LoadMaxConnectionsPerFeature");

    MS_STATUS ms_status = MS_STATUS_OK;

    ms_status = CONFIG_MGR_GetValueUnsignedInt32("MaxServersStreamExport",&MaxServersStreamExport);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    ms_status = CONFIG_MGR_GetValueUnsignedInt32("MaxClientStreamImport",&MaxClientStreamImport);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    ms_status = CONFIG_MGR_GetValueUnsignedInt32("MaxPlaybacksFromHorizontalNetwork",&MaxPlaybacksFromHorizontalNetwork);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    ms_status = CONFIG_MGR_GetValueUnsignedInt32("MaxStreamsFromNetwork",&MaxStreamsFromNetwork);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    ms_status = CONFIG_MGR_GetValueUnsignedInt32("MaxUDPClients",&MaxUDPClients);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    ms_status = CONFIG_MGR_GetValueUnsignedInt32("MaxPlaybacksToNetwork",&MaxPlaybacksToNetwork);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    ms_status = CONFIG_MGR_GetValueUnsignedInt32("MaxDTTConnections",&MaxDTTConnections);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    ms_status = CONFIG_MGR_GetValueUnsignedInt32("MaxLiveToNetwork",&MaxLiveToNetwork);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    ms_status = CONFIG_MGR_GetValueUnsignedInt32("MaxAdaptiveBitrateLives",&MaxAdaptiveBitrateLives);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    ms_status = CONFIG_MGR_GetValueUnsignedInt32("MaxSegmentedDownloads",&MaxSegmentedDownloads);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    ms_status = CONFIG_MGR_GetValueUnsignedInt32("MaxUserContentPlaybacks",&MaxUserContentPlaybacks);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    ms_status = CONFIG_MGR_GetValueUnsignedInt32("MaxSmoothStreamingVods",&MaxSmoothStreamingVods);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    ms_status = CONFIG_MGR_GetValueUnsignedInt32("MaxLocalIPTVLive",&MaxLocalIPTVLive);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    ms_status = CONFIG_MGR_GetValueUnsignedInt32("MaxIPTVRecord",&MaxIPTVRecord);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    ms_status = CONFIG_MGR_GetValueUnsignedInt32("MaxTranscodePlaybacksToNetwork",&MaxTranscodePlaybacksToNetwork);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    ms_status = CONFIG_MGR_GetValueUnsignedInt32("MaxTransfersToNet",&MaxTransfersToNet);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    OverideThreadValuesAccordingToDefines();



XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
void THREAD_PARAMS_GetThreadParams(
    MS_PORT_THREAD_TYPE  thread_type,
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t            *p_priority,
    uintptr_t            *p_stack_size)
#else
    int 	        *p_priority,
    unsigned long       *p_stack_size)
#endif
{
    XDEBUG_DEFINE_FUNC_INFO("GetThreadParams");

    /*init args  */
    *p_stack_size = 0u;
    *p_priority = 0u;

    THREAD_PARAMS_GetThreadStackSize(thread_type,
				     p_stack_size);
    THREAD_PARAMS_GetThreadPriority(thread_type,
				    p_priority);
    XDEBUG_TRACE1_3("%s thread params are: stacksize=%d, priority=%d",
		    MS_COMMON_ThreadTypeToString(thread_type),
		    *p_stack_size,
		    *p_priority);
}

/*===========================================================================*/

PUBFUNC XULONG THREAD_PARAMS_ResolveNumberOfThreadsInPool(THREAD_POOL_TYPE pool_id)
{
    XDEBUG_DEFINE_FUNC_INFO("THREAD_PARAMS_ResolveNumberOfThreadsInPool");

    XULONG retval = 0;

    switch(pool_id)
    {
	case E_THREAD_POOL_TYPE_NETWORK:
	    retval =
		(MaxLiveToNetwork *                  NUMBER_OF_NETWORK_THREADS_PER_LIVE_TO_NET_CONNECTION) +
		(MaxPlaybacksToNetwork *             NUMBER_OF_NETWORK_THREADS_PER_PB_TO_NET_CONNECTION) +
		(MaxUDPClients *                     NUMBER_OF_NETWORK_THREADS_PER_UDP_CONNECTION) +
		(MaxStreamsFromNetwork *             NUMBER_OF_NETWORK_THREADS_PER_STREAM_FROM_NETWORK_CONNECTION) +
		(MaxPlaybacksFromHorizontalNetwork * NUMBER_OF_NETWORK_THREADS_PER_MEDIA_SHARE_CONNECTION) +
		(MaxAdaptiveBitrateLives *           NUMBER_OF_NETWORK_THREADS_PER_ABR_CONNECTION) +
		(MaxSegmentedDownloads *             NUMBER_OF_NETWORK_THREADS_PER_ABR_CONNECTION) +
		(MaxServersStreamExport *            NUMBER_OF_NETWORK_THREADS_PER_EXPORT_CONNECTION)+
		(MaxClientStreamImport *             NUMBER_OF_NETWORK_THREADS_PER_IMPORT_CONNECTION) +
		(MaxLocalIPTVLive *                  NUMBER_OF_NETWORK_THREADS_PER_LOCAL_IPTV_LIVE) +
		(MaxIPTVRecord *                     NUMBER_OF_NETWORK_THREADS_PER_IPTV_RECORD)+
		(MaxTranscodePlaybacksToNetwork *    NUMBER_OF_NETWORK_THREADS_PER_TRANSCODE_TO_NETWORK_CONNECTION) +
	    (MaxTransfersToNet *                 NUMBER_OF_NETWORK_THREADS_PER_TRANSFER_TO_NET_CONNECTION);
		break;
	case E_THREAD_POOL_TYPE_NETWORK_ERRORS:
	    /*only one error thread is needed and only when play to / live to / transcoding / transfer is needed  */
		/* PLEASE NOTE: There are static functions in HTTP NET LAYER, that work with static variables.
		 If you're increasing the number of network error threads, you probably need to change the static variables to be something else,
		 like a memory pool. */
	    retval = ((MaxLiveToNetwork>0)||(MaxPlaybacksToNetwork>0)||(MaxTranscodePlaybacksToNetwork>0)||(MaxTransfersToNet>0));
	    break;
	case E_THREAD_POOL_TYPE_DECODER_WRITER:
	    retval = MaxUserContentPlaybacks *  NUMBER_OF_DECODER_WRITER_THREADS_PER_NON_TS_CONNECTION +
		MaxSmoothStreamingVods * NUMBER_OF_DECODER_WRITER_THREADS_PER_NON_SMOOTH_STREAMING_VOD_CONNECTION;
	    break;
	case E_THREAD_POOL_TYPE_ABR_WT:
	    retval = MaxAdaptiveBitrateLives * NUMBER_OF_ABR_THREADS_PER_ABR_CONNECTION +
		MaxSmoothStreamingVods * NUMBER_OF_ABR_THREADS_PER_ABR_CONNECTION +
		MaxSegmentedDownloads * NUMBER_OF_ABR_THREADS_PER_ABR_CONNECTION;
	    break;
	case E_THREAD_POOL_TYPE_ABR_HTTP_WT:
#ifdef ENABLE_ABR_ASYNC_DOWNLOAD
	    retval = MaxAdaptiveBitrateLives * NUMBER_OF_ABR_HTTP_THREADS_PER_ABR_CONNECTION;
#endif
	    break;
	case E_THREAD_POOL_TYPE_TS_PACKETIZATION_WT:
#ifdef ALTERNATE_AUDIO_SUPPORT
	    retval = MaxAdaptiveBitrateLives * NUMBER_OF_TS_PACKETIZATION_THREADS_PER_ABR_CONNECTION;
#endif
	    break;
	case E_THREAD_POOL_TYPE_DLI_WT:
	    retval = MaxSegmentedDownloads * NUMBER_OF_DLI_THREADS_PER_DLI_CONNECTION;
	    break ;
	case E_THREAD_POOL_TYPE_GENERAL_POOL:
	    retval =  MaxDTTConnections * NUMBER_OF_GENERAL_THREADS_PER_NON_DTT_CONNECTION;
	    break;
	case E_THREAD_POOL_TYPE_DRM_WT:
#if defined(MS_ENABLE_DRM) ||defined(DRM_MS_PLAYREADY)
	    retval = 1; /*currently this pool is always of size 1 */
#endif
	    break;
	case E_THREAD_POOL_TYPE_INVALID:
	case E_THREAD_POOL_TYPE_LAST:
	    MS_ASSERT_ZERO("invalid thread pool type");
	    break;
    }
    XDEBUG_TRACE1_2("Number of threads for pool %s is %d",
		    MSUTILS_ThreadPoolToString(pool_id),
		    retval);
    return retval;
}
/*===========================================================================*/
PUBFUNC MS_STATUS THREAD_PARAMS_Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO("THREAD_PARAMS_Init");

    MS_STATUS ms_status =  THREAD_PARAMS_LoadMaxConnectionsPerFeature();
    MS_ASSERT(ms_status == MS_STATUS_OK);
    return ms_status;
}
/*===========================================================================*/
PRVFUNC XULONG CalculateBaseTotalThreadMemory(void)
{
    XDEBUG_DEFINE_FUNC_INFO("CalculateBaseTotalThreadMemory");

    XULONG 	retval 		  = 0;
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t thread_stack_size = 0;
#else
    XULONG 	thread_stack_size = 0;
#endif

    XDEBUG_TRACE1_0("CalculateBaseTotalThreadMemory");

    THREAD_PARAMS_GetThreadStackSize(E_MS_PORT_THREAD_TYPE_EVENT_MGR,&thread_stack_size);
    retval += thread_stack_size;
    THREAD_PARAMS_GetThreadStackSize(E_MS_PORT_THREAD_TYPE_CDI_WT,&thread_stack_size);
    retval += thread_stack_size;
    THREAD_PARAMS_GetThreadStackSize(E_MS_PORT_THREAD_TYPE_MDI_WT,&thread_stack_size);
    retval += thread_stack_size;
    THREAD_PARAMS_GetThreadStackSize(E_MS_PORT_THREAD_TYPE_RANGE_MGR_WT,&thread_stack_size);
    retval += thread_stack_size;
    THREAD_PARAMS_GetThreadStackSize(E_MS_PORT_THREAD_TYPE_DEV_RES_WT,&thread_stack_size);
    retval += thread_stack_size;
    THREAD_PARAMS_GetThreadStackSize(E_MS_PORT_THREAD_TYPE_FS_WT,&thread_stack_size);
    retval += 2*thread_stack_size;
    THREAD_PARAMS_GetThreadStackSize(E_MS_PORT_THREAD_TYPE_RANGE_WT,&thread_stack_size);
    retval += thread_stack_size;
    THREAD_PARAMS_GetThreadStackSize(E_MS_PORT_THREAD_TYPE_CLIENT_NFY,&thread_stack_size);
    retval += thread_stack_size;

    XDEBUG_TRACE1_1("Total memory needed for base threads is %d",retval);

    return retval;
}
/*===========================================================================*/
PRVFUNC XULONG CalculateNetworkTotalThreadMemory(void)
{
    XDEBUG_DEFINE_FUNC_INFO("CalculateNetworkTotalThreadMemory");
    XULONG retval = 0;
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t thread_stack_size = 0;
#else
    XULONG thread_stack_size = 0;
#endif
    THREAD_PARAMS_GetThreadStackSize(E_MS_PORT_THREAD_TYPE_NETWORK,&thread_stack_size);
    retval = thread_stack_size * THREAD_PARAMS_ResolveNumberOfThreadsInPool(E_THREAD_POOL_TYPE_NETWORK);
    XDEBUG_TRACE1_1("Total memory needed for network threads is %d",retval);
    return retval;
}
/*===========================================================================*/
PRVFUNC XULONG CalculateNonTsTotalThreadMemory(void)
{
    XDEBUG_DEFINE_FUNC_INFO("CalculateNonTsTotalThreadMemory");
    XULONG retval = 0;
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t thread_stack_size = 0;
#else
    XULONG thread_stack_size = 0;
#endif
    THREAD_PARAMS_GetThreadStackSize(E_MS_PORT_THREAD_TYPE_DECODER_WRITER,&thread_stack_size);
    retval = thread_stack_size*THREAD_PARAMS_ResolveNumberOfThreadsInPool(E_THREAD_POOL_TYPE_DECODER_WRITER);
    /* if we support non ts than we also need an AVCU thread */
    if(MaxUserContentPlaybacks >0)
    {
	THREAD_PARAMS_GetThreadStackSize(E_MS_PORT_THREAD_TYPE_AVCU_WT,&thread_stack_size);
	retval += thread_stack_size;
    }
    XDEBUG_TRACE1_1("Total memory needed for non ts threads is %d",retval);
    return retval;
}

/*===========================================================================*/
PRVFUNC XULONG CalculateNetworkErrorTotalThreadMemory(void)
{
    XDEBUG_DEFINE_FUNC_INFO("CalculateNetworkErrorTotalThreadMemory");
    XULONG retval = 0;
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t thread_stack_size = 0;
#else
    XULONG thread_stack_size = 0;
#endif
    THREAD_PARAMS_GetThreadStackSize(E_MS_PORT_THREAD_TYPE_NETWORK,&thread_stack_size);
    retval = thread_stack_size*THREAD_PARAMS_ResolveNumberOfThreadsInPool(E_THREAD_POOL_TYPE_NETWORK_ERRORS);
    XDEBUG_TRACE1_1("Total memory needed for network error threads is %d",retval);
    return retval;
}
/*===========================================================================*/
PRVFUNC XULONG CalculateABRTotalThreadMemory(void)
{
    XDEBUG_DEFINE_FUNC_INFO("CalculateABRTotalThreadMemory");
    XULONG retval = 0;
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t thread_stack_size = 0;
#else
    XULONG thread_stack_size = 0;
#endif
    THREAD_PARAMS_GetThreadStackSize(E_MS_PORT_THREAD_TYPE_ABR_WT,&thread_stack_size);
    retval = thread_stack_size*THREAD_PARAMS_ResolveNumberOfThreadsInPool(E_THREAD_POOL_TYPE_ABR_WT);
#ifdef ENABLE_ABR_ASYNC_DOWNLOAD
    THREAD_PARAMS_GetThreadStackSize(E_MS_PORT_THREAD_TYPE_ABR_HTTP_WT,&thread_stack_size);
    retval += thread_stack_size*THREAD_PARAMS_ResolveNumberOfThreadsInPool(E_MS_PORT_THREAD_TYPE_ABR_HTTP_WT);

    THREAD_PARAMS_GetThreadStackSize(E_MS_PORT_THREAD_TYPE_TS_PACKETIZATION_WT,&thread_stack_size);
    retval += thread_stack_size*THREAD_PARAMS_ResolveNumberOfThreadsInPool(E_MS_PORT_THREAD_TYPE_TS_PACKETIZATION_WT);
#endif
    XDEBUG_TRACE1_1("Total memory needed for ABR threads is %d",retval);
    return retval;
}
/*===========================================================================*/
PRVFUNC XULONG CalculateDLITotalThreadMemory(void)
{
    XDEBUG_DEFINE_FUNC_INFO("CalculateDLITotalThreadMemory");
    XULONG retval = 0;
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t thread_stack_size = 0;
#else
    XULONG thread_stack_size = 0;
#endif
    THREAD_PARAMS_GetThreadStackSize(E_MS_PORT_THREAD_TYPE_DLI_WT,&thread_stack_size);
    retval = thread_stack_size*THREAD_PARAMS_ResolveNumberOfThreadsInPool(E_THREAD_POOL_TYPE_DLI_WT);
    XDEBUG_TRACE1_1("Total memory needed for DLI threads is %d",retval);
    return retval;
}
/*===========================================================================*/
PRVFUNC XULONG CalculateGeneralPoolTotalThreadMemory(void)
{
    XDEBUG_DEFINE_FUNC_INFO("CalculateGeneralPoolTotalThreadMemory");
    XULONG retval = 0;
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t thread_stack_size = 0;
#else
    XULONG thread_stack_size = 0;
#endif
    THREAD_PARAMS_GetThreadStackSize(E_MS_PORT_THREAD_TYPE_GENERAL,&thread_stack_size);
    retval = thread_stack_size*THREAD_PARAMS_ResolveNumberOfThreadsInPool(E_THREAD_POOL_TYPE_GENERAL_POOL);
    XDEBUG_TRACE1_1("Total memory needed for general (DTT) threads is %d",retval);
    return retval;
}

/*===========================================================================*/
PRVFUNC XULONG  CalculateDRMPoolTotalThreadMemory(void)
{
    XDEBUG_DEFINE_FUNC_INFO("CalculateGeneralPoolTotalThreadMemory");
    XULONG retval = 0;
#if defined(MS_ENABLE_DRM) || defined(DRM_MS_PLAYREADY)
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t thread_stack_size = 0;
#else
    XULONG thread_stack_size = 0;
#endif
    THREAD_PARAMS_GetThreadStackSize(E_MS_PORT_THREAD_TYPE_DRM_WT,&thread_stack_size);
    retval = thread_stack_size*THREAD_PARAMS_ResolveNumberOfThreadsInPool(E_THREAD_POOL_TYPE_DRM_WT);
#endif
    XDEBUG_TRACE1_1("Total memory needed for DRM threads is %d",retval);
    return retval;
}
/*===========================================================================*/

PUBFUNC void THREAD_PARAMS_GetThreadStackSize(
    MS_PORT_THREAD_TYPE  thread_type,
    unsigned long       *p_stack_size)
{
    XDEBUG_DEFINE_FUNC_INFO("GetThreadStackSize");

    MS_STATUS status = MS_STATUS_OK;

    switch (thread_type)
    {
	case E_MS_PORT_THREAD_TYPE_EVENT_MGR:

	    status = CONFIG_MGR_GetValueUnsignedInt32("EVENT_MGR_THREAD_STACKSIZE" ,(XULONG*)p_stack_size);
	    MS_ASSERT(MS_STATUS_OK == status);
	    break;
	case E_MS_PORT_THREAD_TYPE_FS_WT:
	    status = CONFIG_MGR_GetValueUnsignedInt32("FS_WT_THREAD_STACKSIZE" ,(XULONG*)p_stack_size);
	    MS_ASSERT(MS_STATUS_OK == status);
	    break;
	case E_MS_PORT_THREAD_TYPE_NETWORK:
	    status = CONFIG_MGR_GetValueUnsignedInt32("NETWORK_THREAD_STACKSIZE" ,(XULONG*)p_stack_size);
	    MS_ASSERT(MS_STATUS_OK == status);
	    break;
	case E_MS_PORT_THREAD_TYPE_GENERAL:
	    status = CONFIG_MGR_GetValueUnsignedInt32("GENERAL_WT_STACKSIZE" ,(XULONG*)p_stack_size);
	    MS_ASSERT(MS_STATUS_OK == status);
	    break;
	case E_MS_PORT_THREAD_TYPE_AVCU_WT:
	    status = CONFIG_MGR_GetValueUnsignedInt32("AVCU_WT_THREAD_STACKSIZE" ,(XULONG*)p_stack_size);
	    MS_ASSERT(MS_STATUS_OK == status);
	    break;
	case E_MS_PORT_THREAD_TYPE_DECODER_WRITER:
	    status = CONFIG_MGR_GetValueUnsignedInt32("DECODER_WRITER_THREAD_STACKSIZE" ,(XULONG*)p_stack_size);
	    MS_ASSERT(MS_STATUS_OK == status);
	    break;
	case E_MS_PORT_THREAD_TYPE_ABR_WT:
	    status = CONFIG_MGR_GetValueUnsignedInt32("ABR_WT_THREAD_STACKSIZE" ,(XULONG*)p_stack_size);
	    MS_ASSERT(MS_STATUS_OK == status);
	    break;
	case E_MS_PORT_THREAD_TYPE_ABR_HTTP_WT:
	    status = CONFIG_MGR_GetValueUnsignedInt32("ABR_HTTP_WT_THREAD_STACKSIZE" ,(XULONG*)p_stack_size);
	    MS_ASSERT(MS_STATUS_OK == status);
	    break;
	case E_MS_PORT_THREAD_TYPE_TS_PACKETIZATION_WT:
	    status = CONFIG_MGR_GetValueUnsignedInt32("TS_PACKETIZATION_WT_THREAD_STACKSIZE" ,(XULONG*)p_stack_size);
	    MS_ASSERT(MS_STATUS_OK == status);
	    break;
	case E_MS_PORT_THREAD_TYPE_DLI_WT:
	    status = CONFIG_MGR_GetValueUnsignedInt32("DLI_WT_THREAD_STACKSIZE" ,(XULONG*)p_stack_size);
	    MS_ASSERT(MS_STATUS_OK == status);
	    break;
	case E_MS_PORT_THREAD_TYPE_DEV_RES_WT:
	    status = CONFIG_MGR_GetValueUnsignedInt32("DEV_RES_WT_THREAD_STACKSIZE" ,(XULONG*)p_stack_size);
	    MS_ASSERT(MS_STATUS_OK == status);
	    break;
	case E_MS_PORT_THREAD_TYPE_CDI_WT:
	    status = CONFIG_MGR_GetValueUnsignedInt32("CDI_WT_THREAD_STACKSIZE" ,(XULONG*)p_stack_size);
	    MS_ASSERT(MS_STATUS_OK == status);
	    break;
	case E_MS_PORT_THREAD_TYPE_MDI_WT:
	    status = CONFIG_MGR_GetValueUnsignedInt32("MDI_WT_THREAD_STACKSIZE" ,(XULONG*)p_stack_size);
	    MS_ASSERT(MS_STATUS_OK == status);
	    break;
	case E_MS_PORT_THREAD_TYPE_CLIENT_NFY:
	    status = CONFIG_MGR_GetValueUnsignedInt32("CLIENT_NFY_THREAD_STACKSIZE" ,(XULONG*)p_stack_size);
	    MS_ASSERT(MS_STATUS_OK == status);
	    break;
	case E_MS_PORT_THREAD_TYPE_RANGE_MGR_WT:
	    status = CONFIG_MGR_GetValueUnsignedInt32("RANGE_MGR_THREAD_STACKSIZE" ,(XULONG*)p_stack_size);
	    break;
	case E_MS_PORT_THREAD_TYPE_RANGE_WT:
	    status = CONFIG_MGR_GetValueUnsignedInt32("RANGE_THREAD_STACKSIZE" ,(XULONG*)p_stack_size);
	    break;
	case E_MS_PORT_THREAD_TYPE_DRM_WT:
	    status = CONFIG_MGR_GetValueUnsignedInt32("DRM_WT_THREAD_STACKSIZE" ,(XULONG*)p_stack_size);
	    break;
#ifdef SYSTEM_TYPE_MOR_CDI
	case E_MS_PORT_THREAD_TYPE_MSCUNIT_LLT:
	    *p_stack_size = MSCUNIT_LLT_THREAD_STACKSIZE;
	    status = MS_STATUS_OK;
	    break;
#endif /*SYSTEM_TYPE_MOR_CDI*/
#ifdef ENABLE_HTTP_SERVER_SIMULATOR
	case E_MS_PORT_THREAD_TYPE_HTTP_SERVER_SIMULATOR_WT:
		*p_stack_size = 16384; /*ilya just a hc one for now, @todo fix properly*/
		break;
#endif
	case E_MS_PORT_THREAD_TYPE_INVALID:
	case E_MS_PORT_THREAD_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid thread type");
	    break;
    }

    return;
}
/*===========================================================================*/
PRVFUNC void OverideThreadValuesAccordingToDefines(void)
{
#ifndef MS_STREAM_IMPORT_FUSION
    ReduceToZeroIfNeededWithWarning(&MaxClientStreamImport,"MS_STREAM_IMPORT_FUSION");
#endif
#ifndef MS_STREAM_EXPORT_FUSION
#ifndef MS_STREAM_EXPORT_MOR
    ReduceToZeroIfNeededWithWarning(&MaxServersStreamExport,"MS_STREAM_EXPORT_FUSION and MS_STREAM_EXPORT_MOR");
#endif
#endif
#ifndef ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK
    ReduceToZeroIfNeededWithWarning(&MaxPlaybacksFromHorizontalNetwork,"ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK");
#endif
#ifndef ENABLE_STREAM_FROM_NETWORK
    ReduceToZeroIfNeededWithWarning(&MaxStreamsFromNetwork,"ENABLE_STREAM_FROM_NETWORK");
#endif
#ifndef ENABLE_UDP_CLIENT
    ReduceToZeroIfNeededWithWarning(&MaxUDPClients,"ENABLE_UDP_CLIENT");
#endif
#ifndef ENABLE_STREAM_TO_NETWORK
    ReduceToZeroIfNeededWithWarning(&MaxPlaybacksToNetwork,"ENABLE_STREAM_TO_NETWORK");
#endif
#ifndef ENABLE_DTT
    ReduceToZeroIfNeededWithWarning(&MaxDTTConnections,"ENABLE_DTT");
#endif
#ifndef ENABLE_STREAM_TO_NETWORK
    ReduceToZeroIfNeededWithWarning(&MaxLiveToNetwork,"ENABLE_STREAM_TO_NETWORK");
#endif
#ifndef ENABLE_ABR
    ReduceToZeroIfNeededWithWarning(&MaxAdaptiveBitrateLives,"ENABLE_ABR");
#endif
#ifndef ENABLE_SMOOTH_STREAMING
    ReduceToZeroIfNeededWithWarning(&MaxSegmentedDownloads,"ENABLE_SMOOTH_STREAMING");
#endif
#ifndef MS_ENABLE_PLAY_FROM_NON_TS
    ReduceToZeroIfNeededWithWarning(&MaxUserContentPlaybacks,"MS_ENABLE_PLAY_FROM_NON_TS");
#endif
#ifndef ENABLE_IPTV_LIVE
    ReduceToZeroIfNeededWithWarning(&MaxLocalIPTVLive,"ENABLE_IPTV_LIVE");
#endif
#ifndef ENABLE_TRANSCODING
    ReduceToZeroIfNeededWithWarning(&MaxTranscodePlaybacksToNetwork,"ENABLE_TRANSCODING");
#endif
#ifndef ENABLE_TRANSFER_TO_NET
    ReduceToZeroIfNeededWithWarning(&MaxTransfersToNet,"ENABLE_TRANSFER_TO_NET");
#endif

}

PRVFUNC void ReduceToZeroIfNeededWithWarning(XULONG *numOfParallelConnections , const char* const defineName)
{
    XDEBUG_DEFINE_FUNC_INFO("ReduceToZeroIfNeededWithWarning");

    if(*numOfParallelConnections >0)
    {
	XDEBUG_WARN1_2("%s is not defined but numOfParallelConnections is set to %d. Overiding to zero.",
                       defineName, *numOfParallelConnections);

	*numOfParallelConnections = 0;
    }
}
