/***************************************************************************** \
  Copyright (C) 2003  : NDS Ltd.

   P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

    The item runs solely on the Event Manger thread.

\*****************************************************************************/

/* #undef  XDEBUG_CONFIG_COMPILE_LEVEL */
/* #define XDEBUG_CONFIG_COMPILE_LEVEL 6 */

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include <ctype.h>  /* for isspace() */
#include <string.h>
#include <stdlib.h>

#include "ms_common.hpp" /* for MS_StatusToString and MS_Version */
#include "filter.hpp"
#include "filter_chain_factory.hpp"
#include "memory_mgr.hpp"
#include "cmd_manager.hpp"

#ifdef ENABLE_UDP_CLIENT
#include "pull_netsrc.hpp"
#endif

#include "position_tracker.hpp"

#if !defined(ENABLE_SECONDARY_SCRAMBLING) || defined(MS_FUSION_LEGACY_SUPPORTED)
#include "security.hpp"
#endif

#ifdef ENABLE_PVR
#include "diskdest.hpp"
#endif

#ifdef ENABLE_BLOBS_INJECTION
#include "blob_injector.hpp"
#endif

#ifdef ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK
#include "pull_horizontal_netsrc.hpp"
#endif /*  ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK*/

#ifdef ENABLE_ABR
#include "abrsrc.hpp"
#endif

#ifdef ENABLE_FT
#include "ftsrc.hpp"
#include "pull_pacer.hpp"
#endif /* ENABLE_FT */

#if defined(ENABLE_STREAM_FROM_NETWORK) || defined(ENABLE_STREAM_TO_NETWORK)
#include "command_handler.hpp"  /*the server needs it for live and to declare item's memory*/
#endif
#ifdef ENABLE_STREAM_TO_NETWORK
#include "position_tracker.hpp"
#include "hub.hpp"
#include "pmt_injector.hpp"
#include "netdest.hpp"
#endif

#ifdef ENABLE_STREAM_FROM_NETWORK
#include "pull_netsrc.hpp"
#endif

#include "transition_controller.hpp"
#include "graph_engine.hpp"

#ifdef MS_ENABLE_PLAY_FROM_NON_TS
#include "uc_parser.hpp"
#include "user_content_transition_controller.hpp"
#endif

#include "item_mgr.hpp"
#include "item.hpp"
#include "pull_netsrc.hpp"

#if defined(MS_ENABLE_DRM)
#include "drm_pull.hpp"
#include "drm_push.hpp"
#include "drm_license_mgr.hpp"
#endif


#ifdef ENABLE_DYNAMIC
#include "esp.hpp"
#endif

#ifdef ENABLE_SMOOTH_STREAMING
#include "dli_server.hpp"
#endif
/* project include files */
extern "C"{
#include "ms_xdebug.h"
#include "ms_types.h"
#include "ms_utils.hpp"
#include "graphs.h"
#include "graphs_definitions.h" /* for MAX_JOBS */
#include "ms_port.h"
#include "config_mgr.h"

#include "ms_port.h"

#ifdef ENABLE_PVR
#include "mdi_server.h"
#endif /*ENABLE_PVR*/

#ifdef ENABLE_TRANSCODING
#include "transcoder.hpp"
#include "transcoder_eof_sync.hpp"
#include "remuxer.hpp"
#else
#include "remux.hpp"
#endif /*ENABLE_TRANSCODING*/

#if defined(ENABLE_STREAM_TO_NETWORK) && defined(MS_FUSION_LEGACY_SUPPORTED)
#include "descrambler.hpp"
#endif /* defined(ENABLE_STREAM_TO_NETWORK) && defined(MS_FUSION_LEGACY_SUPPORTED) */

}


using namespace MSCPP;

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define INITIAL_FRAME_POLL 40
/*
  this will cause the item to return OK for jobs that have no filter
  registered to handle them.
  Currently in LOCAL_PLAYBACK we need this, since one of the security
  filter jobs is not handled by the security filter.
*/



/* returns the number of elements in the ItemOperations array */


/*
  signature of an actio handler. Action handlers can be assigned to actions
   in the ItemOperations table below. When such an action is done, the
   the action handler function will be called. (even if a graph_id is
   also assigned to that action.
*/

#ifdef FUSION_MDI
extern "C"
{
SYSTEM_STATUS  MFS_LOW_SRVS_GetPFile_StreamFile_ByName(XCHAR*       file_name,
						       XCHAR*	    file_path);
}

#endif

#if defined(ENABLE_STREAM_FROM_NETWORK) || defined(ENABLE_STREAM_TO_NETWORK)
XLONG ITEM::NetworkInternalProtocolVersion;
XLONG ITEM::MaxLiveToNetwork = 0  ;
XLONG ITEM::MaxPlaybacksToNetwork = 0  ;
XLONG ITEM::MaxStreamsFromNetwork = 0;
XLONG ITEM::RunLiveOrPlaybackToNetTimer = 0;
#endif

#ifdef ENABLE_STREAM_TO_NETWORK
XLONG ITEM::HorizontalClientDisconnectionTimeout = 0  ;
XLONG ITEM::HorizontalClientReconnectionTimeout = 0;
#endif

#ifdef ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK
XLONG ITEM::HorizontalDemuxInputBufferSize188 = 0;
#endif

#ifdef ENABLE_DYNAMIC
XULONG ITEM::PtsPollingIntervalInMilliToRaiseFramePresentedEvent;
XULONG ITEM::PtsToleranceOfFramePresentedEvent;
#endif
XBOOL ITEM::UseVideoDecoderMpeg2IframeIndexing;
XULONG ITEM::UDPTimeout;
XULONG ITEM::UDPIPTVTimeout;

JOB_HANDLER                  ITEM::m_jobHandlers[MAX_JOBS];
MONITOR_HANDLER              ITEM::m_monitorHandlers[MAX_MONITOR_HANDLERS];
FILTER_INSTANCE_JOB_HANDLER  ITEM::m_filterInstanceJobHandlers[MAX_JOBS];
XBOOL                        ITEM::m_itemIsInitialized;



/*****************************************************************************\
  \Constants
\*****************************************************************************/
#ifdef ENABLE_STREAM_TO_NETWORK
char ITEM::ItemDataStorage[2][DATA_STORAGE_SIZE];
#endif
/*
  ItemOperations defines the rules of how to handle each action
  in each xconnection type
*/
ITEM_XCON_TYPES_OPS          ITEM::ItemOperations[25] =
{
    {   /* local playback */
	MS_XCON_TYPE_LOCAL_PLAYBACK,              /* xcon type */
	(uint32_t)E_ITEM_LOCAL_PB_STATE_CREATED,  /* initial state */
	{
	    {
		(uint32_t)E_ITEM_LOCAL_PB_ACT_SET_NO_ENCRYPTION,   /* action name */
		SetNoEncryptionActionHandlerCallback,         	           /* no action handler */
		MS_GRAPH_ID_INVALID,                               /* graph id to run */
		(uint32_t)0,                                       /* outcome state */
		(uint32_t)E_ITEM_LOCAL_PB_STATE_CREATED,           /* required states */
		(uint32_t)0                                        /* required params */
	    },
	    {
		(uint32_t)E_ITEM_LOCAL_PB_ACT_PREPARE_MDI,         /* action name */
		NULL,                                  	           /* no action handler */
		MS_GRAPH_ID_PREPARE_MDI_SESSION_FOR_PLAYBACK,      /* graph id to run */
		(uint32_t)E_ITEM_LOCAL_PB_STATE_MDI_OPENED,        /* outcome state */
		(uint32_t)E_ITEM_LOCAL_PB_STATE_CREATED,           /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_FILE_SOURCE |
		(uint32_t)E_ITEM_PARAM_TYPE_POSITION               /* required params */
	    },
	    {
		(uint32_t)E_ITEM_LOCAL_PB_ACT_PREPARE_TO_PLAY,     /* action name */
		NULL,                                  	           /* no action handler */
		MS_GRAPH_ID_PREPARE_LOCAL_PLAYBACK,    	           /* graph id to run */
		(uint32_t)E_ITEM_LOCAL_PB_STATE_READY_TO_PLAY,     /* outcome state */
		(uint32_t)E_ITEM_LOCAL_PB_STATE_MDI_OPENED,              /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_FILE_SOURCE |
		(uint32_t)E_ITEM_PARAM_TYPE_POSITION               /* required params */
	    },
	    {
		(uint32_t)E_ITEM_LOCAL_PB_ACT_PREPARE_VIDEO_DECODER,  	   /* action name */
		NULL,                                          	           /* no action handler */
		MS_GRAPH_ID_PREPARE_VIDEO_DECODER,				           /* graph id to run */
		(uint32_t)E_ITEM_LOCAL_PB_STATE_VIDEO_DECODER_PREPARED,    /* outcome state */
		(uint32_t)E_ITEM_LOCAL_PB_STATE_READY_TO_PLAY,     /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED            /* required params */
	    },
	    {
		(uint32_t)E_ITEM_LOCAL_PB_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID,   /* action name */
		NULL,                                          	                 /* no action handler */
		MS_GRAPH_ID_PREPARE_VIDEO_ES_FILTER_AND_TPID,                     /* graph id to run */
		(uint32_t)E_ITEM_LOCAL_PB_STATE_VIDEO_PREPARED,                   /* outcome state */
		(uint32_t)E_ITEM_LOCAL_PB_STATE_VIDEO_DECODER_PREPARED,           /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED                           /* required params */
	    },
	    {
		(uint32_t)E_ITEM_LOCAL_PB_ACT_PREPARE_AUDIO_DECODER,  	   /* action name */
		NULL,                                          	   /* no action handler */
		MS_GRAPH_ID_PREPARE_AUDIO_DECODER,   /* graph id to run */
		(uint32_t)E_ITEM_LOCAL_PB_STATE_AUDIO_DECODER_PREPARED,    /* outcome state */
		(uint32_t)E_ITEM_LOCAL_PB_STATE_READY_TO_PLAY,     /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED            /* required params */
	    },
	    {
		(uint32_t)E_ITEM_LOCAL_PB_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID,  /* action name */
		NULL,                                          	                 /* no action handler */
		MS_GRAPH_ID_PREPARE_AUDIO_ES_FILTER_AND_TPID,   /* graph id to run */
		(uint32_t)E_ITEM_LOCAL_PB_STATE_AUDIO_PREPARED,    /* outcome state */
		(uint32_t)E_ITEM_LOCAL_PB_STATE_AUDIO_DECODER_PREPARED,     /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED            /* required params */
	    },
	    {
		(uint32_t)E_ITEM_LOCAL_PB_ACT_FLUSH_BUFFERS,  /* action name */
		FlushBuffersActionHandlerCallback,            /* no action handler */
		MS_GRAPH_ID_INVALID,      		      /* graph id to run */
		0,						/*outcome state */
	        0,                                            /* required states */
		0                                             /* required params */
		},
	    {
		(uint32_t)E_ITEM_LOCAL_PB_ACT_FLUSH_ALL_BUFFERS,  /* action name */
		FlushAllBuffersActionHandlerCallback,                                          	            /* local action handler */
		MS_GRAPH_ID_INVALID,								/* graph id to run */
		0,						/*outcome state */
		(uint32_t)E_ITEM_LOCAL_PB_STATE_CREATED,           /* required states */
		0                 /* required params */
	    },
	    {
		(uint32_t)E_ITEM_LOCAL_PB_ACT_START_DECODING_VIDEO,/* action name */
		NULL,                                          	   /* no action handler */
		MS_GRAPH_ID_START_VIDEO_DECODER,               	   /* graph id to run */
		(uint32_t)E_ITEM_LOCAL_PB_STATE_DECODING_VIDEO,    /* outcome state */
		(uint32_t)E_ITEM_LOCAL_PB_STATE_VIDEO_DECODER_PREPARED,    /* required states */
		0                                                  /* required params */
	    },
	    {
		(uint32_t)E_ITEM_LOCAL_PB_ACT_START_DECODING_AUDIO,/* action name */
		NULL,                                          	   /* no action handler */
		MS_GRAPH_ID_START_AUDIO_DECODER,               	   /* graph id to run */
		(uint32_t)E_ITEM_LOCAL_PB_STATE_DECODING_AUDIO,    /* outcome state */
		(uint32_t)E_ITEM_LOCAL_PB_STATE_AUDIO_DECODER_PREPARED,    /* required states */
		0                                                  /* required params */
	    },
	    {
		(uint32_t)E_ITEM_LOCAL_PB_ACT_PREPARE_DRM,         /* action name */
		NULL,                                              /* no action handler */
		MS_GRAPH_ID_PREPARE_DRM_TO_PLAYBACK,               /* graph id to run */
		(uint32_t)E_ITEM_LOCAL_PB_STATE_DRM_PREPARED,      /* outcome state */
		(uint32_t)E_ITEM_LOCAL_PB_STATE_READY_TO_PLAY,     /* required states */
#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
		(uint32_t)E_ITEM_PARAM_TYPE_DRM_IDENTIFIER         /* required params */
#else
		0
#endif
	    },
	    {
		(uint32_t)E_ITEM_LOCAL_PB_ACT_MMAP_CHUNK_INPUT,    /* action name */
		NULL,                                              /* no action handler */
		MS_GRAPH_ID_MMAP_CHUNK_INPUT,                      /* graph id to run */
		(uint32_t)E_ITEM_LOCAL_PB_STATE_CHUNK_INPUT_MMAPED,/* outcome state */
		(uint32_t)E_ITEM_LOCAL_PB_STATE_READY_TO_PLAY,     /* required states */
		0                                                  /* required params */
	    },
    	    {
		(uint32_t)E_ITEM_LOCAL_PB_ACT_SET_DRM_BUFFERS,    /* action name */
		NULL,                                             /* no action handler */
		MS_GRAPH_ID_SET_DRM_BUFFERS,                      /* graph id to run */
		0,                                                /* outcome state */
		E_ITEM_LOCAL_PB_STATE_CHUNK_INPUT_MMAPED
#ifdef MS_ENABLE_DRM
		| (uint32_t)E_ITEM_LOCAL_PB_STATE_DRM_PREPARED
#endif /* MS_ENABLE_DRM */
		,                                                  /* required states */
		0                                                  /* required params */
	    },
	    {
		(uint32_t)E_ITEM_LOCAL_PB_ACT_START_BUFFERING,     /* action name */
		NULL,                                    	   /* no action handler */
		MS_GRAPH_ID_BUFFER_LOCAL_PLAYBACK,  	 	   /* graph id to run */
		(uint32_t)E_ITEM_LOCAL_PB_STATE_BUFFERING,    	   /* outcome state */
		(uint32_t)E_ITEM_LOCAL_PB_STATE_CHUNK_INPUT_MMAPED,/* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_SPEED                  /* required params */
	    },
	    {
		(uint32_t)E_ITEM_LOCAL_PB_ACT_START_PLAY,          /* action name */
		NULL,                                    	   /* no action handler */
		MS_GRAPH_ID_RUN_LOCAL_PLAYBACK,  	 	   /* graph id to run */
		(uint32_t)E_ITEM_LOCAL_PB_STATE_PLAYING,    	   /* outcome state */
		(uint32_t)E_ITEM_LOCAL_PB_STATE_BUFFERING,	   /* required states */
		0                                        	   /* required params */
	    },
	    {
		(uint32_t)E_ITEM_LOCAL_PB_ACT_SET_SPEED,           /* action name */
		SetSpeedActionHandlerCallback,               	   /* no action handler */
		MS_GRAPH_ID_INVALID,                 	           /* No graph for set speed */
		0,                                   	           /* outcome state */
		(uint32_t)E_ITEM_LOCAL_PB_STATE_CREATED,           /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_SPEED                  /* required params */
	    },
	    {
		(uint32_t)E_ITEM_LOCAL_PB_ACT_SET_POSITION,        /* action name */
		SetPositionActionHandlerCallback,            	   /* no action handler */
		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for set position */
		0,                                   	 	   /* outcome state */
		(uint32_t)E_ITEM_LOCAL_PB_STATE_CREATED,       	   /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_POSITION	           /* required params */
	    },
	    {
		(uint32_t)E_ITEM_LOCAL_PB_ACT_GET_SPEED_POSITION,  /* action name */
		GetSpeedPositionActionHandlerCallback,       	 	   /* no action handler */
		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for get speed/position */
		0,                                   	 	   /* outcome state */
		(uint32_t)E_ITEM_LOCAL_PB_STATE_CREATED,           /* required states */
		0                                    	           /* required params */
	    },
	    {
		(uint32_t)E_ITEM_LOCAL_PB_ACT_GET_SPEED_POSITION_NOT_PLAYING,  /* action name */
		GetSpeedPositionActionHandlerCallback,       	   /* no action handler */
		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for get speed/position */
		0,                                   	 	   /* outcome state */
		(uint32_t)E_ITEM_LOCAL_PB_STATE_CREATED,           /* required states */
		0                                    	           /* required params */
	    },
	    {
		(uint32_t)E_ITEM_LOCAL_PB_ACT_GET_INFO,            /* action name */
		GetInfoActionHandlerCallback,                	           /* no action handler */
		MS_GRAPH_ID_INVALID,                 	           /* No graph for get info */
		0,                                   	           /* outcome state */
		(uint32_t)E_ITEM_LOCAL_PB_STATE_CREATED,           /* required states */
		0                                                  /* required params */
	    }
#ifdef ENABLE_DYNAMIC
	    ,
	    {
		(uint32_t)E_ITEM_LOCAL_PB_ACT_SET_OUT_POINT,       /* action name */
		NULL,           				   /* no action handler */
		MS_GRAPH_ID_SET_SPLICE_OUT_POINT,        	   /* Graph id */
		0,                                   	           /* outcome state */
		(uint32_t)E_ITEM_LOCAL_PB_STATE_CREATED,           /* required states */
		E_ITEM_PARAM_TYPE_OUT_POINT                        /* required params */
	    },
	    {
		(uint32_t)E_ITEM_LOCAL_PB_ACT_SET_IN_POINT,        /* action name */
		NULL,                				   /* no action handler */
		MS_GRAPH_ID_SET_SPLICE_IN_POINT,                   /* Graph id */
		0,                                   	           /* outcome state */
		(uint32_t)E_ITEM_LOCAL_PB_STATE_CREATED,           /* required states */
		E_ITEM_PARAM_TYPE_IN_POINT                         /* required params */
	    }
#endif /* ENABLE_DYNAMIC */
	    ,
	    {
		(uint32_t)E_ITEM_LOCAL_PB_ACT_HANDLE_SYSTEM_OBJECT,/* action name */
		HandleSystemObjectHandlerCallback,		           /* no action handler */
		MS_GRAPH_ID_INVALID,                               /* No Graph */
		0,                                   	           /* outcome state */
		(uint32_t)E_ITEM_LOCAL_PB_STATE_CREATED,           /* required states */
		0                                                  /* required params */
	    }
	}
    },
#ifdef ENABLE_BDL
    {   /* local BDL record */
	MS_XCON_TYPE_LOCAL_BDL_RECORD,                 /* xcon type */
	(uint32_t)E_ITEM_LOCAL_REC_STATE_CREATED,  /* initial state */
	{
	    {
		(uint32_t)E_ITEM_LOCAL_BDL_REC_ACT_PREPARE_TO_RECORD, /* action name */
		NULL,                                                 /* no action handler */
		MS_GRAPH_ID_PREPARE_LOCAL_BDL_RECORD,                 /* graph id to run */
		(uint32_t)E_ITEM_LOCAL_BDL_REC_STATE_READY_TO_RECORD, /* outcome state */
		(uint32_t)E_ITEM_LOCAL_BDL_REC_STATE_CREATED,         /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_PACKET_SIZE,              /* required params */
	    },
	    {
		(uint32_t)E_ITEM_LOCAL_BDL_REC_ACT_START_RECORDING,    /* action name */
                NULL,                                                  /* no action handler */
		MS_GRAPH_ID_START_LOCAL_BDL_RECORD,                    /* graph id to run */
		(uint32_t)E_ITEM_LOCAL_BDL_REC_STATE_RECORDING,        /* outcome state */
		(uint32_t)E_ITEM_LOCAL_BDL_REC_STATE_READY_TO_RECORD,  /* required states */
		0u,                                                    /* required params */
	    }
	}
    },
#endif /* ENABLE_BDL */
    {   /* local record */
	MS_XCON_TYPE_LOCAL_RECORD,                 /* xcon type */
	(uint32_t)E_ITEM_LOCAL_REC_STATE_CREATED,  /* initial state */
	{
	    {
		(uint32_t)E_ITEM_LOCAL_REC_ACT_SET_NO_ENCRYPTION,  /* action name */
		SetNoEncryptionActionHandlerCallback,         	           /* no action handler */
		MS_GRAPH_ID_INVALID,                               /* graph id to run */
		(uint32_t)0,                                       /* outcome state */
		(uint32_t)E_ITEM_LOCAL_REC_STATE_CREATED,          /* required states */
		(uint32_t)0                                        /* required params */
	    },
	    {
		(uint32_t)E_ITEM_LOCAL_REC_ACT_PREPARE_TO_RECORD, /* action name */
		NULL,                                  		  /* no action handler */
		MS_GRAPH_ID_PREPARE_LOCAL_RECORD,      		  /* graph id to run */
		(uint32_t)E_ITEM_LOCAL_REC_STATE_READY_TO_RECORD, /* outcome state */
		(uint32_t)E_ITEM_LOCAL_REC_STATE_CREATED,         /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_FILE_DEST |
		(uint32_t)E_ITEM_PARAM_TYPE_PACKET_SIZE           /* required params */
	    },
	    {
		(uint32_t)E_ITEM_LOCAL_REC_ACT_PREPARE_DRM,        /* action name */
		NULL,                                    	   /* No action handler */
		MS_GRAPH_ID_PREPARE_DRM_TO_RECORD,    	           /* graph id to run */
		(uint32_t)E_ITEM_LOCAL_REC_STATE_DRM_PREPARED,     /* outcome state */
		(uint32_t)E_ITEM_LOCAL_REC_STATE_READY_TO_RECORD,  /* required states */
#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
		(uint32_t)E_ITEM_PARAM_TYPE_DRM_IDENTIFIER         /* required params */
#else
		0
#endif /* MS_ENABLE_DRM_WITH_CRYPTO_DMA */
	    },
	    {
		(uint32_t)E_ITEM_LOCAL_REC_ACT_SET_DRM_BUFFERS,    /* action name */
		NULL,                                    	   /* no action handler */
		MS_GRAPH_ID_SET_DRM_BUFFERS,             	   /* graph id to run */
		0,                                                 /* outcome state */
		(uint32_t)E_ITEM_LOCAL_REC_STATE_READY_TO_RECORD
#if defined(MS_ENABLE_DRM)
		| (uint32_t)E_ITEM_LOCAL_REC_STATE_DRM_PREPARED
#endif /* MS_ENABLE_DRM */
		,                                                  /* required states */
		0u,                                                /* required params */
	    },
	    {
		(uint32_t)E_ITEM_LOCAL_REC_ACT_START_RECORDING,    /* action name */
		NULL,                                    	   /* no action handler */
		MS_GRAPH_ID_START_LOCAL_RECORD,    	 	   /* graph id to run */
		(uint32_t)E_ITEM_LOCAL_REC_STATE_RECORDING,        /* outcome state */
		(uint32_t)E_ITEM_LOCAL_REC_STATE_READY_TO_RECORD
#if defined (SYSTEM_TYPE_FUSION) /* no DRM during recording in Evolution yet */
#if defined(MS_ENABLE_DRM)
		| (uint32_t)E_ITEM_LOCAL_REC_STATE_DRM_PREPARED
#endif /* MS_ENABLE_DRM */
#endif /* SYSTEM_TYPE_FUSION */
		,                                                  /* required states */
		0u,                                                /* required params */
	    },
	    {
		(uint32_t)E_ITEM_LOCAL_REC_ACT_SAVE_PMT,           /* action name */
		SavePmtActionHandlerCallback,                	           /* action handler */
		0,                                                 /* No graph for save pmt */
		0u,                                  	           /* outcome state */
		(uint32_t)E_ITEM_LOCAL_REC_STATE_CREATED,          /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_PMT                    /* required params */
	    },
	    {
		(uint32_t)E_ITEM_LOCAL_REC_ACT_ADD_PMT_TO_STREAM,  /* action name */
		AddPmtToStreamActionHandlerCallback,               /* action handler */
		0,                                                 /* No graph for save pmt */
		0u,                                  	           /* outcome state */
		(uint32_t)E_ITEM_LOCAL_REC_STATE_CREATED,          /* required states */
		0u                                                /* required params */
	    },
	    {
		(uint32_t)E_ITEM_LOCAL_REC_ACT_FLUSH_LAST_BUFFER,    /* action name */
		NULL,                                    	   /* no action handler */
		MS_GRAPH_ID_FLUSH_LAST_BUFFER,    	 	   /* graph id to run */
		0u,                                                /* outcome state */
		(uint32_t)E_ITEM_LOCAL_REC_STATE_READY_TO_RECORD,  /* required states */
		0u,                                                /* required params */
	    },
	    {
		(uint32_t)E_ITEM_LOCAL_REC_ACT_CLEAN_DEMUX_OUTPUT_BUFFER,  /* action name */
		NULL,                                                      /* no action handler */
		MS_GRAPH_ID_CLEAN_DEMUX_OUTPUT_BUFFER,	                   /* graph id to run */
		0u,                                                        /* outcome state */
		(uint32_t)E_ITEM_LOCAL_REC_STATE_READY_TO_RECORD,	   /* required states */
		0u,                                                        /* required params */
	    }
	}
    },
#ifdef ENABLE_STREAM_FROM_NETWORK
    {
	/* playback from network*/
	MS_XCON_TYPE_STREAM_FROM_NETWORK,       /* xcon type */
	(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_CREATED,  /* initial state */
	{
	    {
		(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_SET_NO_ENCRYPTION,   /* action name */
		SetNoEncryptionActionHandlerCallback, 	           /* action handler */
		MS_GRAPH_ID_INVALID,                               /* no graph to run */
		(uint32_t)0,                                       /* outcome state */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_CREATED,    /* required states */
		(uint32_t)0                                        /* required params */
	    },
	    {
		(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_PREPARE_TO_PLAY,     /* action name */
		NULL,                                  	                  /* no action handler */
		MS_GRAPH_ID_PREPARE_STREAM_FROM_NET,    	          /* graph id to run */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_READY_TO_PLAY,     /* outcome state */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_CREATED,           /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_PATH_SOURCE                   /* required params */
	    },
	    {
		(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_PREPARE_DRM,         /* action name */
		NULL,                                  	                  /* no action handler */
		MS_GRAPH_ID_PREPARE_DRM_FROM_NET,         	          /* graph id to run */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_DRM_PREPARED,      /* outcome state */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_READY_TO_PLAY,     /* required states */
#if defined(MS_ENABLE_DRM_WITH_CRYPTO_DMA)
		(uint32_t)E_ITEM_PARAM_TYPE_DRM_IDENTIFIER                /* required params */
#else
		0
#endif /* MS_ENABLE_DRM_WITH_CRYPTO_DMA */
	    },
	    {
		(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_PREPARE_VIDEO_DECODER,  	   /* action name */
		NULL,                                          	                   /* no action handler */
		MS_GRAPH_ID_PREPARE_VIDEO_DECODER,				   /* graph id to run */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_VIDEO_DECODER_PREPARED,     /* outcome state */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_READY_TO_PLAY,              /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED                            /* required params */
	    },
	    {
		(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID,   /* action name */
		NULL,                                          	                         /* no action handler */
		MS_GRAPH_ID_PREPARE_VIDEO_ES_FILTER_AND_TPID,                            /* graph id to run */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_VIDEO_PREPARED,                   /* outcome state */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_VIDEO_DECODER_PREPARED,           /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED                                  /* required params */
	    },
	    {
		(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_PREPARE_AUDIO_DECODER,  	   /* action name */
		NULL,                                          	                   /* no action handler */
		MS_GRAPH_ID_PREPARE_AUDIO_DECODER,                                 /* graph id to run */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_AUDIO_DECODER_PREPARED,     /* outcome state */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_READY_TO_PLAY,              /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED                            /* required params */
	    },
	    {
		(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_FLUSH_BUFFERS,                /* action name */
		FlushBuffersActionHandlerCallback,            /* no action handler */
		MS_GRAPH_ID_INVALID,      		      /* graph id to run */
		0,					      /*outcome state */
	        0,                                            /* required states */
		0                                             /* required params */
	    },
	    {
		(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID,  /* action name */
		NULL,                                          	                        /* no action handler */
		MS_GRAPH_ID_PREPARE_AUDIO_ES_FILTER_AND_TPID,                           /* graph id to run */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_AUDIO_PREPARED,                  /* outcome state */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_AUDIO_DECODER_PREPARED,          /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED                                 /* required params */
	    },
	    {
		(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_START_DECODING_VIDEO,  /* action name */
		NULL,                                          	            /* no action handler */
		MS_GRAPH_ID_START_VIDEO_DECODER,               	            /* graph id to run */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_DECODING_VIDEO,      /* outcome state */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_VIDEO_PREPARED,      /* required states */
		0                                                           /* required params */
	    },
	    {
		(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_START_DECODING_AUDIO,/* action name */
		NULL,                                          	          /* no action handler */
		MS_GRAPH_ID_START_AUDIO_DECODER,               	          /* graph id to run */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_DECODING_AUDIO,    /* outcome state */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_AUDIO_PREPARED,    /* required states */
		0                                                         /* required params */
	    },
	    {
		(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_MMAP_CHUNK_INPUT,     /* action name */
		NULL,                                                      /* no action handler */
		MS_GRAPH_ID_MMAP_CHUNK_INPUT,                              /* graph id to run */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_CHUNK_INPUT_MMAPED, /* outcome state */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_READY_TO_PLAY      /* required states */
#if defined(MS_ENABLE_DRM)
		| (uint32_t)E_ITEM_STREAM_FROM_NET_STATE_DRM_PREPARED
#endif /* MS_ENABLE_DRM */
		,                                                          /* required states */
		0                                                          /* required params */
	    },
	    {
		(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_SET_DRM_BUFFERS,      /* action name */
		NULL,                                    	           /* no action handler */
		MS_GRAPH_ID_SET_DRM_BUFFERS,  	 	                   /* graph id to run */
		0,                                              	   /* outcome state */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_CHUNK_INPUT_MMAPED
#if defined(MS_ENABLE_DRM)
		| (uint32_t)E_ITEM_STREAM_FROM_NET_STATE_DRM_PREPARED
#endif /* MS_ENABLE_DRM */
		,                                                          /* required states */
		0                                                          /* required params */
	    },
	    {
		(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_SET_SOCKET_PRIORITY,    /* action name */
		SetSocketPriotiryActionHandlerCallback,                      /* action handler */
		MS_GRAPH_ID_INVALID,                                         /* no graph id to run */
		0,                                                           /* outcome state */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_CREATED,                /* required states */
		E_ITEM_PARAM_TYPE_NET_DESCRIPTORS                           /* required params */
	    },
	    {
		(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_START_BUFFERING,      /* action name */
		NULL,                                    	           /* no action handler */
		MS_GRAPH_ID_BUFFER_STREAM_FROM_NET,  	 	           /* graph id to run */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_BUFFERING,    	   /* outcome state */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_CHUNK_INPUT_MMAPED, /* required states */
		0                                                          /* required params */
	    },
	    {
		(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_START_PLAY,           /* action name */
		NULL,                                    	           /* no action handler */
		MS_GRAPH_ID_RUN_STREAM_FROM_NET,  	 	           /* graph id to run */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_PLAYING,    	   /* outcome state */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_BUFFERING,	   /* required states */
		0                                        	           /* required params */
	    },
	    {
		(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_SET_SPEED,           /* action name */
		StreamFromNetSetSpeedActionCallback,               	  /* no action handler */
		MS_GRAPH_ID_INVALID,                 	           /* No graph for set speed */
		0,                                   	           /* outcome state */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_CREATED,           /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_SPEED |
		(uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS     /* required params */
	    },
	    {
		(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_FLUSH,        /* action name */
		StreamFromNetFlushActionCallback,            	 	   /* no action handler */
		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for set position */
		0,                                   	 	   /* outcome state */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_CREATED,       	   /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS 	           /* required params */
	    },
	    {
		(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_GET_POSITION,  /* action name */
		StreamFromNetGetPositionActionCallback,  	   /* no action handler */
		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for get speed/position */
		0,                                   	 	   /* outcome state */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_CREATED,           /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS  	           /* required params */
	    },
	    {
		(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_SET_STREAMING_MODE,
		StreamFromNetSetStreamingModeActionCallback,
		MS_GRAPH_ID_INVALID,
		0,
		E_ITEM_STREAM_FROM_NET_STATE_CREATED,
		(uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS
	    },
	    {
		(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_UPDATE_SELECTION,  /* action name */
		StreamFromNetUpdateSelectionActionHandlerCallback,  	   /* action handler */
		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for update selection */
		0,                                   	 	   /* outcome state */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_CREATED,           /* required states */
		0                                    	           /* required params */
	    },
	    {
		(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_HANDLE_SYSTEM_OBJECT,/* action name */
		HandleSystemObjectHandlerCallback,		   /* no action handler */
		MS_GRAPH_ID_INVALID,                               /* No Graph */
		0,                                   	           /* outcome state */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_CREATED,    /* required states */
		0                                                  /* required params */
	    }
	}
    },
#endif /* ENABLE_STREAM_FROM_NETWORK */

#ifdef ENABLE_UDP_CLIENT
    {
	/* VOD stream from network */
	MS_XCON_TYPE_UDP_CLIENT,                      /* xcon type */
	(uint32_t)E_ITEM_UDP_CLIENT_STATE_CREATED,  /* initial state */
	{
	    {
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_PREPARE_TO_STREAM,        /* action name */
		NULL,                                    	           /* no action handler */
		MS_GRAPH_ID_PREPARE_STREAM_FROM_NET_BASIC,    	           /* graph id to run */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_READY_TO_STREAM,        /* outcome state */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_CREATED,              /* required states */
		0                                                          /* required params */
	    },
	    {
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_PREPARE_TO_STREAM_IPTV,        /* action name */
		NULL,                                               /* no action handler */
		MS_GRAPH_ID_PREPARE_IPTV_STREAM_FROM_NET,               /* graph id to run */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_READY_TO_STREAM,        /* outcome state */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_CREATED,              /* required states */
		0                                                          /* required params */
	    },
	    {
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_CONFIGURE_CLOCK_SYNC,  	   /* action name */
		NULL,                                          	           /* no action handler */
		MS_GRAPH_ID_PREPARE_CLOCK_SYNC,                            /* graph id to run */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_CLOCK_SYNC_CONFIGURED,   /* outcome state */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_CREATED,                /* required states */
		0                                                      /* required params */
	    },
	    {
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_PREPARE_VIDEO_DECODER,  	   /* action name */
		NULL,                                          	   /* no action handler */
		MS_GRAPH_ID_PREPARE_VIDEO_DECODER,   /* graph id to run */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_VIDEO_DECODER_PREPARED,    /* outcome state */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_READY_TO_STREAM,     /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED            /* required params */
	    },
	    {
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID,   /* action name */
		NULL,                                          	                         /* no action handler */
		MS_GRAPH_ID_PREPARE_VIDEO_ES_FILTER_AND_TPID,                            /* graph id to run */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_VIDEO_PREPARED,                   /* outcome state */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_VIDEO_DECODER_PREPARED,           /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED                                  /* required params */
	    },

	    {
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_PREPARE_AUDIO_DECODER,  	   /* action name */
		NULL,                                          	   /* no action handler */
		MS_GRAPH_ID_PREPARE_AUDIO_DECODER,   /* graph id to run */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_AUDIO_DECODER_PREPARED,    /* outcome state */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_READY_TO_STREAM,     /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED            /* required params */
	    },
	    {
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID,  /* action name */
		NULL,                                          	                        /* no action handler */
		MS_GRAPH_ID_PREPARE_AUDIO_ES_FILTER_AND_TPID,                           /* graph id to run */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_AUDIO_PREPARED,                  /* outcome state */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_AUDIO_DECODER_PREPARED,          /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED            /* required params */
	    },


	    {
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_START_DECODING_VIDEO,/* action name */
		NULL,                                          	   /* no action handler */
		MS_GRAPH_ID_START_VIDEO_DECODER,               	   /* graph id to run */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_DECODING_VIDEO,    /* outcome state */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_VIDEO_PREPARED,    /* required states */
		0                                                  /* required params */
	    },
	    {
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_START_DECODING_AUDIO,/* action name */
		NULL,                                          	   /* no action handler */
		MS_GRAPH_ID_START_AUDIO_DECODER,               	   /* graph id to run */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_DECODING_AUDIO,    /* outcome state */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_AUDIO_PREPARED,    /* required states */
		0                                                  /* required params */
	    },
	    {
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_MMAP_CHUNK_INPUT, /* action name */
		NULL,                                              /* no action handler */
		MS_GRAPH_ID_MMAP_CHUNK_INPUT,    /* graph id to run */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_CHUNK_INPUT_MMAPED,/* outcome state */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_READY_TO_STREAM,     /* required states */
		0                                                  /* required params */
	    },

	    {
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_START_BUFFERING,     /* action name */
		NULL,                                    	   /* no action handler */
		MS_GRAPH_ID_BUFFER_STREAM_FROM_NET_BASIC, 	 	   /* graph id to run */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_BUFFERING,    	   /* outcome state */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_CHUNK_INPUT_MMAPED,  /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS               /* required params */
	    },
	    {
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_START_BUFFERING_IPTV,     /* action name */
		NULL,                                       /* no action handler */
		MS_GRAPH_ID_BUFFER_IPTV_STREAM_FROM_NET,     /* graph id to run */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_BUFFERING,       /* outcome state */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_CHUNK_INPUT_MMAPED,  /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS               /* required params */
	    },
	    {
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_START_STREAMING,          /* action name */
		NULL,                                    	   /* no action handler */
		MS_GRAPH_ID_RUN_STREAM_FROM_NET,  	 	           /* graph id to run */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_STREAMING,    	   /* outcome state */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_BUFFERING,	   /* required states */
		0                                        	   /* required params */
	    },
	    {
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_UPDATE_MULTICAST,  /* action name */
		UdpClientUpdateMulticastActionHandlerCallback,     /* action handler */
		MS_GRAPH_ID_INVALID,                     /* No graph */
		0,                                       /* outcome state */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_CREATED,         /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS     /* required params */
	    }
	}
    },
    {
        /* multicast stream from network */
	MS_XCON_TYPE_UDP_TO_DEMUX,                      /* xcon type */
	(uint32_t)E_ITEM_UDP_CLIENT_STATE_CREATED,  /* initial state */
	{
	    {
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_PREPARE_TO_STREAM,        /* action name */
		NULL,                                               /* no action handler */
		MS_GRAPH_ID_PREPARE_STREAM_FROM_NET_BASIC,               /* graph id to run */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_READY_TO_STREAM,        /* outcome state */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_CREATED,              /* required states */
		0                                                          /* required params */
	    },
	    {
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_PREPARE_TO_STREAM_IPTV,        /* action name */
		NULL,                                               /* no action handler */
		MS_GRAPH_ID_PREPARE_IPTV_STREAM_FROM_NET,               /* graph id to run */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_READY_TO_STREAM,        /* outcome state */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_CREATED,              /* required states */
		0                                                          /* required params */
	    },
	    {
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_PREPARE_VIDEO_DECODER,     /* action name */
		NULL,                                             /* no action handler */
		MS_GRAPH_ID_PREPARE_VIDEO_DECODER,   /* graph id to run */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_VIDEO_DECODER_PREPARED,    /* outcome state */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_READY_TO_STREAM,     /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED            /* required params */
	    },
	    {
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID,   /* action name */
		NULL,                                                                   /* no action handler */
		MS_GRAPH_ID_PREPARE_VIDEO_ES_FILTER_AND_TPID,                            /* graph id to run */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_VIDEO_PREPARED,                   /* outcome state */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_VIDEO_DECODER_PREPARED,           /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED                                  /* required params */
	    },

	    {
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_PREPARE_AUDIO_DECODER,     /* action name */
		NULL,                                             /* no action handler */
		MS_GRAPH_ID_PREPARE_AUDIO_DECODER,   /* graph id to run */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_AUDIO_DECODER_PREPARED,    /* outcome state */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_READY_TO_STREAM,     /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED            /* required params */
	    },
	    {
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID,  /* action name */
		NULL,                                                                  /* no action handler */
		MS_GRAPH_ID_PREPARE_AUDIO_ES_FILTER_AND_TPID,                           /* graph id to run */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_AUDIO_PREPARED,                  /* outcome state */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_AUDIO_DECODER_PREPARED,          /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED            /* required params */
	    },


	    {
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_START_DECODING_VIDEO,/* action name */
		NULL,                                             /* no action handler */
		MS_GRAPH_ID_START_VIDEO_DECODER,                  /* graph id to run */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_DECODING_VIDEO,    /* outcome state */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_VIDEO_PREPARED,    /* required states */
		0                                                  /* required params */
	    },
	    {
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_START_DECODING_AUDIO,/* action name */
		NULL,                                             /* no action handler */
		MS_GRAPH_ID_START_AUDIO_DECODER,                  /* graph id to run */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_DECODING_AUDIO,    /* outcome state */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_AUDIO_PREPARED,    /* required states */
		0                                                  /* required params */
	    },
	    {
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_MMAP_CHUNK_INPUT, /* action name */
		NULL,                                              /* no action handler */
		MS_GRAPH_ID_MMAP_CHUNK_INPUT,    /* graph id to run */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_CHUNK_INPUT_MMAPED,/* outcome state */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_READY_TO_STREAM,     /* required states */
		0                                                  /* required params */
	    },

	    {
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_START_BUFFERING,     /* action name */
		NULL,                                       /* no action handler */
		MS_GRAPH_ID_BUFFER_STREAM_FROM_NET_BASIC,     /* graph id to run */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_BUFFERING,       /* outcome state */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_CHUNK_INPUT_MMAPED,  /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS               /* required params */
	    },
	    {
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_START_BUFFERING_IPTV,     /* action name */
		NULL,                                       /* no action handler */
		MS_GRAPH_ID_BUFFER_IPTV_STREAM_FROM_NET,     /* graph id to run */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_BUFFERING,       /* outcome state */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_CHUNK_INPUT_MMAPED,  /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS               /* required params */
	    },
	    {
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_START_STREAMING,          /* action name */
		NULL,                                       /* no action handler */
		MS_GRAPH_ID_RUN_STREAM_FROM_NET,              /* graph id to run */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_STREAMING,       /* outcome state */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_BUFFERING,   /* required states */
		0                                           /* required params */
	    },
	    {
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_UPDATE_MULTICAST,  /* action name */
		UdpClientUpdateMulticastActionHandlerCallback,     /* action handler */
		MS_GRAPH_ID_INVALID,                     /* No graph */
		0,                                       /* outcome state */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_CREATED,         /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS     /* required params */
	    }
	}
    },
#endif /* ENABLE_UDP_CLIENT */

#ifdef ENABLE_IPTV_LIVE
    {
	/* IPTV stream from network */
	MS_XCON_TYPE_IPTV_LIVE,                      /* xcon type */
	(uint32_t)E_ITEM_UDP_CLIENT_STATE_CREATED,  /* initial state */
	{
	    {
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_PREPARE_TO_STREAM,        /* action name */
		NULL,                                    	           /* no action handler */
		MS_GRAPH_ID_PREPARE_STREAM_FROM_NET_BASIC,    	           /* graph id to run */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_READY_TO_STREAM,        /* outcome state */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_CREATED,              /* required states */
		0                                                          /* required params */
	    },
	    {
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_CONFIGURE_CLOCK_SYNC,  	   /* action name */
		NULL,                                          	           /* no action handler */
		MS_GRAPH_ID_PREPARE_CLOCK_SYNC,                            /* graph id to run */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_CLOCK_SYNC_CONFIGURED,   /* outcome state */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_READY_TO_STREAM,     /* required states */
		0                                                      /* required params */
	    },
	    {
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_PREPARE_VIDEO_DECODER,  	   /* action name */
		NULL,                                          	   /* no action handler */
		MS_GRAPH_ID_PREPARE_VIDEO_DECODER,   /* graph id to run */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_VIDEO_DECODER_PREPARED,    /* outcome state */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_READY_TO_STREAM,     /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED            /* required params */
	    },
	    {
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID,   /* action name */
		NULL,                                          	                         /* no action handler */
		MS_GRAPH_ID_PREPARE_VIDEO_ES_FILTER_AND_TPID,                            /* graph id to run */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_VIDEO_PREPARED,                   /* outcome state */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_VIDEO_DECODER_PREPARED,           /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED                                  /* required params */
	    },

	    {
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_PREPARE_AUDIO_DECODER,  	   /* action name */
		NULL,                                          	   /* no action handler */
		MS_GRAPH_ID_PREPARE_AUDIO_DECODER,   /* graph id to run */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_AUDIO_DECODER_PREPARED,    /* outcome state */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_READY_TO_STREAM,     /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED            /* required params */
	    },
	    {
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID,  /* action name */
		NULL,                                          	                        /* no action handler */
		MS_GRAPH_ID_PREPARE_AUDIO_ES_FILTER_AND_TPID,                           /* graph id to run */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_AUDIO_PREPARED,                  /* outcome state */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_AUDIO_DECODER_PREPARED,          /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED            /* required params */
	    },
	    {
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_START_DECODING_VIDEO,/* action name */
		NULL,                                          	   /* no action handler */
		MS_GRAPH_ID_START_VIDEO_DECODER,               	   /* graph id to run */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_DECODING_VIDEO,    /* outcome state */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_VIDEO_PREPARED,    /* required states */
		0                                                  /* required params */
	    },
	    {
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_START_DECODING_AUDIO,/* action name */
		NULL,                                          	   /* no action handler */
		MS_GRAPH_ID_START_AUDIO_DECODER,               	   /* graph id to run */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_DECODING_AUDIO,    /* outcome state */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_AUDIO_PREPARED,    /* required states */
		0                                                  /* required params */
	    },
	    {
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_MMAP_CHUNK_INPUT, /* action name */
		NULL,                                              /* no action handler */
		MS_GRAPH_ID_MMAP_CHUNK_INPUT,    /* graph id to run */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_CHUNK_INPUT_MMAPED,/* outcome state */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_READY_TO_STREAM,     /* required states */
		0                                                  /* required params */
	    },

	    {
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_START_BUFFERING,     /* action name */
		NULL,                                    	   /* no action handler */
		MS_GRAPH_ID_BUFFER_STREAM_IPTV_LIVE, 	 	   /* graph id to run */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_BUFFERING,    	   /* outcome state */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_CHUNK_INPUT_MMAPED,  /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS               /* required params */
	    },

	    {
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_FINISH_PREPARE,        /* action name */
		FinishPrepareActionHandlerCallback,                                    	   /* no action handler */
		MS_GRAPH_ID_INVALID,   	 	                   /* graph is set by handler */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_PREPARE_DONE,    /* outcome state */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_BUFFERING,	   /* required states */
		0                                        	   /* required params */
	    },
	    {
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_START_RUNNING,   /* action name */
		StartRunningActionHandlerCallback,               /* action handler */
		MS_GRAPH_ID_INVALID,  	 	                   /* graph is performed by the handler */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_STREAMING,       /* outcome state */
		(uint32_t)E_ITEM_UDP_CLIENT_STATE_PREPARE_DONE,	   /* required states */
		0                                        	   /* required params */
	    }
	}
    },
    {   /* local record */
	MS_XCON_TYPE_IPTV_RECORD,                 /* xcon type */
	(uint32_t)E_ITEM_IPTV_REC_STATE_CREATED,  /* initial state */
	{
	    {
		(uint32_t)E_ITEM_IPTV_REC_ACT_SET_NO_ENCRYPTION,    /* action name */
		SetNoEncryptionActionHandlerCallback,         	     /* no action handler */
		MS_GRAPH_ID_INVALID,                               /* graph id to run */
		(uint32_t)0,                                       /* outcome state */
		(uint32_t)E_ITEM_IPTV_REC_STATE_CREATED,           /* required states */
		(uint32_t)0                                        /* required params */
	    },
	    {
		(uint32_t)E_ITEM_IPTV_REC_ACT_PREPARE_TO_STREAM,        /* action name */
		NULL,                                               /* no action handler */
		MS_GRAPH_ID_PREPARE_STREAM_FROM_NET_BASIC,               /* graph id to run */
		(uint32_t)E_ITEM_IPTV_REC_STATE_READY_TO_STREAM,        /* outcome state */
		(uint32_t)E_ITEM_IPTV_REC_STATE_CREATED,              /* required states */
		0                                                          /* required params */
	    },
	    {
		(uint32_t)E_ITEM_IPTV_REC_ACT_MMAP_CHUNK_INPUT, /* action name */
		NULL,                                              /* no action handler */
		MS_GRAPH_ID_MMAP_CHUNK_INPUT,    /* graph id to run */
		(uint32_t)E_ITEM_IPTV_REC_STATE_CHUNK_INPUT_MMAPED,/* outcome state */
		(uint32_t)E_ITEM_IPTV_REC_STATE_READY_TO_STREAM,     /* required states */
		0                                                  /* required params */
	    },
	    {
		(uint32_t)E_ITEM_IPTV_REC_ACT_START_BUFFERING,     /* action name */
		NULL,                                       /* no action handler */
		MS_GRAPH_ID_BUFFER_STREAM_IPTV_LIVE,     /* graph id to run */
		(uint32_t)E_ITEM_IPTV_REC_STATE_BUFFERING,       /* outcome state */
		(uint32_t)E_ITEM_IPTV_REC_STATE_CHUNK_INPUT_MMAPED,  /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS               /* required params */
	    },
	    {
		(uint32_t)E_ITEM_IPTV_REC_ACT_START_STREAMING,          /* action name */
		NULL,                                       /* no action handler */
		MS_GRAPH_ID_RUN_STREAM_FROM_NET,              /* graph id to run */
		(uint32_t)E_ITEM_IPTV_REC_STATE_STREAMING,       /* outcome state */
		(uint32_t)E_ITEM_IPTV_REC_STATE_BUFFERING,   /* required states */
		0                                           /* required params */
	    },
	    {
		(uint32_t)E_ITEM_IPTV_REC_ACT_PREPARE_TO_RECORD, /* action name */
		NULL,                                    /* no action handler */
		MS_GRAPH_ID_PREPARE_LOCAL_RECORD,        /* graph id to run */
		(uint32_t)E_ITEM_IPTV_REC_STATE_READY_TO_RECORD, /* outcome state */
		(uint32_t)E_ITEM_IPTV_REC_STATE_CREATED,         /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_FILE_DEST |
		(uint32_t)E_ITEM_PARAM_TYPE_PACKET_SIZE           /* required params */
	    },
	    {
		(uint32_t)E_ITEM_IPTV_REC_ACT_ACT_PREPARE_DRM,      /* action name */
		NULL,                                    	   /* No action handler */
		MS_GRAPH_ID_PREPARE_DRM_TO_RECORD,    	           /* graph id to run */
		(uint32_t)E_ITEM_IPTV_REC_STATE_DRM_PREPARED,     /* outcome state */
		(uint32_t)E_ITEM_IPTV_REC_STATE_READY_TO_RECORD,  /* required states */
#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
		(uint32_t)E_ITEM_PARAM_TYPE_DRM_IDENTIFIER         /* required params */
#else
		0
#endif /* MS_ENABLE_DRM_WITH_CRYPTO_DMA */
	    },

	    {
		(uint32_t)E_ITEM_IPTV_REC_ACT_SET_DRM_BUFFERS,    /* action name */
		NULL,                                    	   /* no action handler */
		MS_GRAPH_ID_SET_DRM_BUFFERS,             	   /* graph id to run */
		0,                                                 /* outcome state */
		(uint32_t)E_ITEM_IPTV_REC_STATE_READY_TO_RECORD
#if defined(MS_ENABLE_DRM)
		| (uint32_t)E_ITEM_IPTV_REC_STATE_DRM_PREPARED
#endif /* MS_ENABLE_DRM */
		,                                                  /* required states */
		0u,                                                /* required params */
	    },
	    {
		(uint32_t)E_ITEM_IPTV_REC_ACT_START_RECORDING,    /* action name */
		NULL,                                       /* no action handler */
		MS_GRAPH_ID_START_LOCAL_RECORD,        /* graph id to run */
		(uint32_t)E_ITEM_IPTV_REC_STATE_RECORDING,        /* outcome state */
		(uint32_t)E_ITEM_IPTV_REC_STATE_READY_TO_RECORD
#if defined(MS_ENABLE_DRM)
		| (uint32_t)E_ITEM_IPTV_REC_STATE_DRM_PREPARED
#endif /* MS_ENABLE_DRM */
		,                                                  /* required states */
		0u,                                                /* required params */
	    }
	}
    },
#endif /* ENABLE_IPTV_LIVE */

#ifdef MS_STREAM_IMPORT_FUSION
    {   /* client import (shared planner client) */
	MS_XCON_TYPE_CLIENT_IMPORT,              /* xcon type */
	(uint32_t)E_ITEM_CLIENT_IMPORT_STATE_CREATED,  /* initial state */
	{
	    {
		(uint32_t)E_ITEM_CLIENT_IMPORT_ACT_PREPARE_MDI,         /* action name */
		NULL,                                  	           /* no action handler */
		MS_GRAPH_ID_PREPARE_MDI_SESSION_FOR_PLAYBACK,      /* graph id to run */
		(uint32_t)E_ITEM_CLIENT_IMPORT_STATE_MDI_OPENED,        /* outcome state */
		(uint32_t)E_ITEM_CLIENT_IMPORT_STATE_CREATED,           /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_PATH_SOURCE |
		(uint32_t)E_ITEM_PARAM_TYPE_POSITION               /* required params */
	    },
	    {
		(uint32_t)E_ITEM_CLIENT_IMPORT_ACT_PREPARE_TO_PLAY,     /* action name */
		NULL,                                  	           /* no action handler */
		MS_GRAPH_ID_PREPARE_CLIENT_IMPORT,    	           /* graph id to run */
		(uint32_t)E_ITEM_CLIENT_IMPORT_STATE_READY_TO_PLAY,     /* outcome state */
		(uint32_t)E_ITEM_CLIENT_IMPORT_STATE_MDI_OPENED,              /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_PATH_SOURCE |
		(uint32_t)E_ITEM_PARAM_TYPE_POSITION               /* required params */
	    },
	    {
		(uint32_t)E_ITEM_CLIENT_IMPORT_ACT_PREPARE_VIDEO_DECODER,  	   /* action name */
		NULL,                                          	           /* no action handler */
		MS_GRAPH_ID_PREPARE_VIDEO_DECODER,				           /* graph id to run */
		(uint32_t)E_ITEM_CLIENT_IMPORT_STATE_VIDEO_DECODER_PREPARED,    /* outcome state */
		(uint32_t)E_ITEM_CLIENT_IMPORT_STATE_READY_TO_PLAY,     /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED            /* required params */
	    },
	    {
		(uint32_t)E_ITEM_CLIENT_IMPORT_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID,   /* action name */
		NULL,                                          	                 /* no action handler */
		MS_GRAPH_ID_PREPARE_VIDEO_ES_FILTER_AND_TPID,                     /* graph id to run */
		(uint32_t)E_ITEM_CLIENT_IMPORT_STATE_VIDEO_PREPARED,                   /* outcome state */
		(uint32_t)E_ITEM_CLIENT_IMPORT_STATE_VIDEO_DECODER_PREPARED,           /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED                           /* required params */
		},
	    {
		(uint32_t)E_ITEM_CLIENT_IMPORT_ACT_PREPARE_AUDIO_DECODER,  	   /* action name */
		NULL,                                          	   /* no action handler */
		MS_GRAPH_ID_PREPARE_AUDIO_DECODER,   /* graph id to run */
		(uint32_t)E_ITEM_CLIENT_IMPORT_STATE_AUDIO_DECODER_PREPARED,    /* outcome state */
		(uint32_t)E_ITEM_CLIENT_IMPORT_STATE_READY_TO_PLAY,     /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED            /* required params */
		},
	    {
		(uint32_t)E_ITEM_CLIENT_IMPORT_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID,  /* action name */
		NULL,                                          	                 /* no action handler */
		MS_GRAPH_ID_PREPARE_AUDIO_ES_FILTER_AND_TPID,   /* graph id to run */
		(uint32_t)E_ITEM_CLIENT_IMPORT_STATE_AUDIO_PREPARED,    /* outcome state */
		(uint32_t)E_ITEM_CLIENT_IMPORT_STATE_AUDIO_DECODER_PREPARED,     /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED            /* required params */
		},
	    {
		(uint32_t)E_ITEM_CLIENT_IMPORT_ACT_FLUSH_BUFFERS,  /* action name */
		FlushBuffersActionHandlerCallback,            /* no action handler */
		MS_GRAPH_ID_INVALID,      		      /* graph id to run */
		0,					      /*outcome state */
	        0,                                            /* required states */
		0                                             /* required params */
	    },
	    {
		(uint32_t)E_ITEM_CLIENT_IMPORT_ACT_START_DECODING_VIDEO,/* action name */
		NULL,                                          	   /* no action handler */
		MS_GRAPH_ID_START_VIDEO_DECODER,               	   /* graph id to run */
		(uint32_t)E_ITEM_CLIENT_IMPORT_STATE_DECODING_VIDEO,    /* outcome state */
		(uint32_t)E_ITEM_CLIENT_IMPORT_STATE_VIDEO_DECODER_PREPARED,    /* required states */
		0                                                  /* required params */
	    },
	    {
		(uint32_t)E_ITEM_CLIENT_IMPORT_ACT_START_DECODING_AUDIO,/* action name */
		NULL,                                          	   /* no action handler */
		MS_GRAPH_ID_START_AUDIO_DECODER,               	   /* graph id to run */
		(uint32_t)E_ITEM_CLIENT_IMPORT_STATE_DECODING_AUDIO,    /* outcome state */
		(uint32_t)E_ITEM_CLIENT_IMPORT_STATE_AUDIO_DECODER_PREPARED,    /* required states */
		0                                                  /* required params */
	    },
	    {

		(uint32_t)E_ITEM_CLIENT_IMPORT_ACT_MMAP_CHUNK_INPUT, /* action name */
		NULL,                                              /* no action handler */
		MS_GRAPH_ID_MMAP_CHUNK_INPUT,    /* graph id to run */
		(uint32_t)E_ITEM_CLIENT_IMPORT_STATE_CHUNK_INPUT_MMAPED,/* outcome state */
		(uint32_t)E_ITEM_CLIENT_IMPORT_STATE_READY_TO_PLAY,     /* required states */
		0                                                  /* required params */
	    },

	    {
		(uint32_t)E_ITEM_CLIENT_IMPORT_ACT_START_BUFFERING,     /* action name */
		NULL,                                    	   /* no action handler */
		MS_GRAPH_ID_BUFFER_CLIENT_IMPORT,  	 	   /* graph id to run */
		(uint32_t)E_ITEM_CLIENT_IMPORT_STATE_BUFFERING,    	   /* outcome state */
		(uint32_t)E_ITEM_CLIENT_IMPORT_STATE_CHUNK_INPUT_MMAPED,/* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_SPEED                  /* required params */
	    },
	    {
		(uint32_t)E_ITEM_CLIENT_IMPORT_ACT_START_PLAY,          /* action name */
		NULL,                                    	   /* no action handler */
		MS_GRAPH_ID_RUN_STREAM_IMPORT,  	 	   /* graph id to run */
		(uint32_t)E_ITEM_CLIENT_IMPORT_STATE_PLAYING,    	   /* outcome state */
		(uint32_t)E_ITEM_CLIENT_IMPORT_STATE_BUFFERING,	   /* required states */
		0                                        	   /* required params */
	    },
	    {
		(uint32_t)E_ITEM_CLIENT_IMPORT_ACT_SET_SPEED,           /* action name */
		SetSpeedActionHandlerCallback,                     /* action handler */
		MS_GRAPH_ID_INVALID,                 	           /* No graph for set speed */
		0,                                   	           /* outcome state */
		(uint32_t)E_ITEM_CLIENT_IMPORT_STATE_CREATED,           /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_SPEED                  /* required params */
	    },
	    {
		(uint32_t)E_ITEM_CLIENT_IMPORT_ACT_SET_POSITION,        /* action name */
		SetPositionActionHandlerCallback,            	 	   /* action handler */
		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for set position */
		0,                                   	 	   /* outcome state */
		(uint32_t)E_ITEM_CLIENT_IMPORT_STATE_CREATED,       	   /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_POSITION	           /* required params */
	    },
	    {
		(uint32_t)E_ITEM_CLIENT_IMPORT_ACT_GET_SPEED_POSITION,  /* action name */
		GetSpeedPositionActionHandlerCallback,  	   /* no action handler */
		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for get speed/position */
		0,                                   	 	   /* outcome state */
		(uint32_t)E_ITEM_CLIENT_IMPORT_STATE_CREATED,           /* required states */
		0                                    	           /* required params */
	    },
	    {
		(uint32_t)E_ITEM_CLIENT_IMPORT_ACT_GET_INFO,            /* action name */
		GetInfoActionHandlerCallback,                	   /* no action handler */
		MS_GRAPH_ID_INVALID,                 	           /* No graph for get info */
		0,                                   	           /* outcome state */
		(uint32_t)E_ITEM_CLIENT_IMPORT_STATE_CREATED,           /* required states */
		0                                                  /* required params */
	    }
	}
    },
#endif /* MS_STREAM_IMPORT_FUSION */

#ifdef ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK
    {
	/* playback from horizontal network server*/
	MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER,       /* xcon type */
	(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_CREATED,  /* initial state */
	{
	    {
		(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_PREPARE_TO_PLAY,     /* action name */
		NULL,                                  	                  /* no action handler */
		MS_GRAPH_ID_PREPARE_STREAM_FROM_NET,    	          /* graph id to run */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_READY_TO_PLAY,     /* outcome state */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_CREATED,           /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_PATH_SOURCE                   /* required params */
	    },
	    {
		(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_PREPARE_VIDEO_DECODER,  	   /* action name */
		NULL,                                          	                   /* no action handler */
		MS_GRAPH_ID_PREPARE_VIDEO_DECODER,				   /* graph id to run */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_VIDEO_DECODER_PREPARED,     /* outcome state */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_READY_TO_PLAY,              /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED                            /* required params */
	    },
	    {
		(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID,   /* action name */
		NULL,                                          	                         /* no action handler */
		MS_GRAPH_ID_PREPARE_VIDEO_ES_FILTER_AND_TPID,                            /* graph id to run */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_VIDEO_PREPARED,                   /* outcome state */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_VIDEO_DECODER_PREPARED,           /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED                                  /* required params */
		},
	    {
		(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_PREPARE_AUDIO_DECODER,  	   /* action name */
		NULL,                                          	                   /* no action handler */
		MS_GRAPH_ID_PREPARE_AUDIO_DECODER,                                 /* graph id to run */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_AUDIO_DECODER_PREPARED,     /* outcome state */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_READY_TO_PLAY,              /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED                            /* required params */
		},
	    {
		(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID,  /* action name */
		NULL,                                          	                        /* no action handler */
		MS_GRAPH_ID_PREPARE_AUDIO_ES_FILTER_AND_TPID,                           /* graph id to run */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_AUDIO_PREPARED,                  /* outcome state */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_AUDIO_DECODER_PREPARED,          /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED                                 /* required params */
	    },
	    {
		(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_FLUSH_BUFFERS,               /* action name */
		FlushBuffersActionHandlerCallback,                                /* no action handler */
		MS_GRAPH_ID_INVALID,      		                          /* graph id to run */
		0,					                          /*outcome state */
	        0,                                                                /* required states */
		0                                                                 /* required params */
	    },


	    {
		(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_START_DECODING_VIDEO, /* action name */
		NULL,                                          	           /* no action handler */
		MS_GRAPH_ID_START_VIDEO_DECODER,               	           /* graph id to run */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_DECODING_VIDEO,     /* outcome state */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_VIDEO_PREPARED,     /* required states */
		0                                                          /* required params */
	    },
	    {
		(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_START_DECODING_AUDIO, /* action name */
		NULL,                                          	           /* no action handler */
		MS_GRAPH_ID_START_AUDIO_DECODER,               	           /* graph id to run */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_DECODING_AUDIO,     /* outcome state */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_AUDIO_PREPARED,     /* required states */
		0                                                          /* required params */
	    },
	    {
		(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_MMAP_CHUNK_INPUT,     /* action name */
		NULL,                                                      /* no action handler */
		MS_GRAPH_ID_MMAP_CHUNK_INPUT,                              /* graph id to run */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_CHUNK_INPUT_MMAPED, /* outcome state */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_READY_TO_PLAY,      /* required states */
		0                                                          /* required params */
	    },
	    {
		(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_START_BUFFERING,     /* action name */
		NULL,                                    	   /* no action handler */
		MS_GRAPH_ID_BUFFER_STREAM_FROM_NET,  	 	   /* graph id to run */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_BUFFERING,    	   /* outcome state */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_CHUNK_INPUT_MMAPED,  /* required states */
		0                                                      /* required params */
	    },
	    {
		(uint32_t)E_ITEM_STREAM_FROM_NET_ACT_START_PLAY,          /* action name */
		NULL,                                    	   /* no action handler */
		MS_GRAPH_ID_RUN_STREAM_FROM_NET,  	 	           /* graph id to run */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_PLAYING,    	   /* outcome state */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_BUFFERING,	   /* required states */
		0                                        	   /* required params */
	    },
	    {
		(uint32_t)E_ITEM_PLAY_FROM_HORIZONTAL_ACT_SET_SPEED,
		PlayFromHorizontalSetSpeedActionHandlerCallback,                                                /* action handler */
		MS_GRAPH_ID_INVALID,
		0,                                   	             /* outcome state */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_CREATED,      /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_SPEED                    /* required params */
	    },
	    {
		(uint32_t)E_ITEM_PLAY_FROM_HORIZONTAL_ACT_PMT_PROCESSING_COMPLETE,
		NULL,
		MS_GRAPH_ID_STOP_REPEATING_CONTENT,
		0,                                   	             /* outcome state */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_PLAYING,      /* required states */
		0                                                    /* required params */
	    },
	    {
		(uint32_t)E_ITEM_PLAY_FROM_HORIZONTAL_ACT_GET_SPEED_POSITION,   /* action name */
		PlayFromHorizontalGetSpeedPositionActionHandlerCallback,      /*  action handler */
		MS_GRAPH_ID_INVALID,                 	 	      /* No graph for get speed/position */
		0,                                   	 	      /* outcome state */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_CREATED,       /* required states */
		0                                    	              /* required params */
	    },
	    {
		(uint32_t)E_ITEM_PLAY_FROM_HORIZONTAL_ACT_REOPEN_CONECTION,   /* action name */
		NULL,                                                 /* no  action handler */
		MS_GRAPH_ID_STREAM_FROM_HORIZONTAL_TRANSITION,	      /* use the horizontal transiztion graph */
		0,                                   	 	      /* outcome state */
		(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_CREATED,       /* required states */
		0                                    	              /* required params */
	    }
	}
    },
#endif/* ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK */

#ifdef ENABLE_STREAM_TO_NETWORK
    {
	/* live to network*/
	MS_XCON_TYPE_LIVE_TO_NET,	                           /* xcon type */
	(uint32_t)E_ITEM_LIVE_TO_NET_STATE_CREATED,            	   /* initial state */
	{
	    {
		(uint32_t)E_ITEM_LIVE_TO_NET_ACT_SET_NO_ENCRYPTION,/* action name */
		SetNoEncryptionActionHandlerCallback,         	   /* action handler */
		MS_GRAPH_ID_INVALID,                               /* no graph to run */
		(uint32_t)0,                                       /* outcome state */
		(uint32_t)E_ITEM_LIVE_TO_NET_STATE_CREATED,        /* required states */
		(uint32_t)0                                        /* required params */
	    },
	    {
		(uint32_t)E_ITEM_LIVE_TO_NET_ACT_PREPARE_TO_PLAY,  /* action name */
		NULL,                                              /* no action handler */
		MS_GRAPH_ID_PREPARE_LIVE_TO_NET,	           /* graph id to run */
		(uint32_t)E_ITEM_LIVE_TO_NET_STATE_READY_TO_PLAY,  /* outcome state */
		(uint32_t)E_ITEM_LIVE_TO_NET_STATE_CREATED,	   /* required states */
		0                                                  /* required params */
	    },
	    {
		(uint32_t)E_ITEM_LIVE_TO_NET_ACT_PREPARE_DRM,       /* action name */
		NULL,                                               /* no action handler */
		MS_GRAPH_ID_PREPARE_DRM_LIVE_TO_NET,	            /* graph id to run */
		(uint32_t)E_ITEM_LIVE_TO_NET_STATE_DRM_PREPARED,    /* outcome state */
		(uint32_t)E_ITEM_LIVE_TO_NET_STATE_READY_TO_PLAY,   /* required states */
#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
		(uint32_t)E_ITEM_PARAM_TYPE_DRM_IDENTIFIER          /* required params */
#else
		0
#endif
	    },

	    {
		(uint32_t) E_ITEM_LIVE_TO_NET_ACT_SET_SOCKET_PRIORITY,  /* action name */
		SetSocketPriotiryActionHandlerCallback,                 /* action handler */
		MS_GRAPH_ID_INVALID,                                    /* no graph id to run */
		0,                                                      /* outcome state */
		(uint32_t)E_ITEM_LIVE_TO_NET_STATE_CREATED,             /* required states */
		E_ITEM_PARAM_TYPE_NET_DESCRIPTORS                       /* required params */
	    },
	    {
		(uint32_t)E_ITEM_LIVE_TO_NET_ACT_START_PLAY,  	   /* action name */
		RunLiveToNetActionHandlerCallback,                 /* action handler */
		MS_GRAPH_ID_INVALID,                               /* no graph id to run */
		(uint32_t)E_ITEM_LIVE_TO_NET_STATE_PLAYING,        /* outcome state */
		(uint32_t)E_ITEM_LIVE_TO_NET_STATE_READY_TO_PLAY
#if defined(MS_ENABLE_DRM)
		| (uint32_t)E_ITEM_LIVE_TO_NET_STATE_DRM_PREPARED
#endif /* MS_ENABLE_DRM */
		,                                                          /* required states */
		E_ITEM_PARAM_TYPE_NET_DESCRIPTORS                   /* required params */
	    },
	    {
    		(uint32_t)E_ITEM_LIVE_TO_NET_ACT_HTTP_REQ_RECEIVED,/* action name */
    		HttpReqReceivedActionHandlerCallback,       	 	   /* action handler */
    		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for this action */
    		0,                                   	 	   /* outcome state */
    		(uint32_t)E_ITEM_LIVE_TO_NET_STATE_CREATED,        /* required states */
		E_ITEM_PARAM_TYPE_NET_DESCRIPTORS                  /* required params */
    	    },
	    {
		(uint32_t)E_ITEM_LIVE_TO_NET_ACT_CLEAN_DEMUX_OUTPUT_BUFFER,  /* action name */
		NULL,                                                      /* no action handler */
		MS_GRAPH_ID_CLEAN_DEMUX_OUTPUT_BUFFER,	                   /* graph id to run */
		0u,                                                        /* outcome state */
		(uint32_t)E_ITEM_LIVE_TO_NET_STATE_CREATED,	           /* required states */
		0u,                                                        /* required params */
    	    }
	}
    },
#endif /*ENABLE_STREAM_TO_NETWORK*/
    {
	/* IP VOD */
	MS_XCON_TYPE_CLIENT_VOD,                   /* xcon type */
	(uint32_t)E_ITEM_CLIENT_VOD_STATE_CREATED, /* initial state */
	{ /* action operations */
	    {
		(uint32_t)E_ITEM_CLIENT_VOD_ACT_PREPARE_DEVS,  	  /* action name */
		NULL,                                          	  /* no action handler */
		MS_GRAPH_ID_PREPARE_IP_DEVICES,               	  /* graph id to run */
		(uint32_t)E_ITEM_CLIENT_VOD_STATE_DEVS_PREPARED,  /* outcome state */
		(uint32_t)E_ITEM_CLIENT_VOD_STATE_CREATED,        /* required states */
		0u,                                         	  /* required params */
	    },
	    {
		(uint32_t)E_ITEM_CLIENT_VOD_ACT_START_BUFFERING,  /* action name */
		NULL,                                       	  /* no action handler */
		MS_GRAPH_ID_START_CLIENT_BUFFERING,         	  /* graph id to run */
		(uint32_t)E_ITEM_CLIENT_VOD_STATE_BUFFERING,      /* outcome state */
		(uint32_t)E_ITEM_CLIENT_VOD_STATE_DEVS_PREPARED,  /* required states */
#ifdef USING_RTSP_SERVER
		0u,  /* when using rtsp there is no need for netsrcs */
#else
		(uint32_t)E_ITEM_PARAM_TYPE_NET_SOURCES,          /* required params */
#endif /* USING_RTSP_SERVER */
	    },
	    {
		(uint32_t)E_ITEM_CLIENT_VOD_ACT_START_STREAMING,  /* action name */
		NULL,                                       	  /* no action handler */
		MS_GRAPH_ID_START_CLIENT_STREAMING,         	  /* graph id to run */
		(uint32_t)E_ITEM_CLIENT_VOD_STATE_STREAMING,      /* outcome state */
		(uint32_t)E_ITEM_CLIENT_VOD_STATE_BUFFERING,      /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_SPEED |               /* required params */
		(uint32_t)E_ITEM_PARAM_TYPE_POSITION
	    },
	    {
		(uint32_t)E_ITEM_CLIENT_VOD_ACT_PREPARE_VIDEO_DECODER,  	   /* action name */
		NULL,                                      	  /* no action handler */
		MS_GRAPH_ID_PREPARE_VIDEO_DECODER,				           /* graph id to run */
		(uint32_t)E_ITEM_LOCAL_PB_STATE_VIDEO_DECODER_PREPARED,    /* outcome state */
		(uint32_t)E_ITEM_LOCAL_PB_STATE_READY_TO_PLAY,             /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED           /* required params */
	    },
	    {
		(uint32_t)E_ITEM_CLIENT_VOD_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID,   /* action name */
		NULL,                                      	  /* no action handler */
		MS_GRAPH_ID_PREPARE_VIDEO_ES_FILTER_AND_TPID,                     /* graph id to run */
		(uint32_t)E_ITEM_LOCAL_PB_STATE_VIDEO_PREPARED,                   /* outcome state */
		(uint32_t)E_ITEM_LOCAL_PB_STATE_VIDEO_DECODER_PREPARED,           /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED                           /* required params */
		},
	    {
		(uint32_t)E_ITEM_CLIENT_VOD_ACT_PREPARE_AUDIO_DECODER,  	   /* action name */
		NULL,                                          	   /* no action handler */
		MS_GRAPH_ID_PREPARE_AUDIO_DECODER,   /* graph id to run */
		(uint32_t)E_ITEM_LOCAL_PB_STATE_AUDIO_DECODER_PREPARED,    /* outcome state */
		(uint32_t)E_ITEM_LOCAL_PB_STATE_READY_TO_PLAY,     /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED            /* required params */
		},
	    {
		(uint32_t)E_ITEM_CLIENT_VOD_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID,  /* action name */
		NULL,                                          	                 /* no action handler */
		MS_GRAPH_ID_PREPARE_AUDIO_ES_FILTER_AND_TPID,   /* graph id to run */
		(uint32_t)E_ITEM_LOCAL_PB_STATE_AUDIO_PREPARED,    /* outcome state */
		(uint32_t)E_ITEM_LOCAL_PB_STATE_AUDIO_DECODER_PREPARED,     /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED            /* required params */
	    },
	    {
		(uint32_t)E_ITEM_CLIENT_VOD_ACT_FLUSH_BUFFERS,  /* action name */
		FlushBuffersActionHandlerCallback,            /* no action handler */
		MS_GRAPH_ID_INVALID,      		      /* graph id to run */
		0,					      /*outcome state */
		(uint32_t)E_ITEM_LOCAL_PB_STATE_AUDIO_DECODER_PREPARED |
		(uint32_t)E_ITEM_LOCAL_PB_STATE_VIDEO_DECODER_PREPARED,     /* required states */
		0            /* required params */
	    },

	    {
		(uint32_t)E_ITEM_CLIENT_VOD_ACT_START_DECODING_VIDEO, /* action name */
		NULL,                                       	      /* no action handler */
		MS_GRAPH_ID_START_VIDEO_DECODER,            	      /* graph id to run */
		(uint32_t)E_ITEM_CLIENT_VOD_STATE_DECODING_VIDEO,     /* outcome state */
		(uint32_t)E_ITEM_CLIENT_VOD_STATE_VIDEO_PREPARED,     /* required states */
		0,                                                    /* required params */
	    },
	    {
		(uint32_t)E_ITEM_CLIENT_VOD_ACT_START_DECODING_AUDIO, /* action name */
		NULL,                                       	      /* no action handler */
		MS_GRAPH_ID_START_AUDIO_DECODER,            	      /* graph id to run */
		(uint32_t)E_ITEM_CLIENT_VOD_STATE_DECODING_AUDIO,     /* outcome state */
		(uint32_t)E_ITEM_CLIENT_VOD_STATE_AUDIO_PREPARED,     /* required states */
		0,                                                    /* required params */
	    },
	    {
		(uint32_t)E_ITEM_CLIENT_VOD_ACT_SET_POSITION,         /* action name */
		VodSetPositionActionHandlerCallback,                          /* action handler */
		MS_GRAPH_ID_INVALID,            	              /* no graph */
		0,                                                    /* outcome state */
		(uint32_t)E_ITEM_CLIENT_VOD_STATE_DEVS_PREPARED,      /* required states -
									 set speed may be called before or
									 after run item */
		(uint32_t)E_ITEM_PARAM_TYPE_POSITION,                 /* required params */
	    },
	    {
		(uint32_t)E_ITEM_CLIENT_VOD_ACT_SET_SPEED,            /* action name */
		VodSetSpeedActionHandlerCallback,                             /* action handler */
		MS_GRAPH_ID_INVALID,            	              /* no graph */
		0,                                                    /* outcome state */
		(uint32_t)E_ITEM_CLIENT_VOD_STATE_DEVS_PREPARED,      /* required states -
									 set speed may be called before or
									 after run item */
		(uint32_t)E_ITEM_PARAM_TYPE_SPEED,                    /* required params */
	    },
	    {
		(uint32_t)E_ITEM_CLIENT_VOD_ACT_GET_SPEED_POSITION,   /* action name */
			VodGetSpeedPositionActionHandlerCallback,      	 	      /*  action handler */
		MS_GRAPH_ID_INVALID,                 	 	      /* No graph for get speed/position */
		0,                                   	 	      /* outcome state */
		(uint32_t)E_ITEM_CLIENT_VOD_STATE_CREATED,            /* required states */
		0                                    	              /* required params */
	    }
	}
    },
    {
	/* stream export  */
	MS_XCON_TYPE_SERVER_EXPORT,              /* xcon type */
	(uint32_t)E_ITEM_STREAM_EXPORT_STATE_CREATED,  /* initial state */
	{
	    {
		(uint32_t)E_ITEM_STREAM_EXPORT_ACT_PREPARE_TO_EXPORT,     /* action name */
		NULL,                                  	           /* no action handler */
		MS_GRAPH_ID_PREPARE_STREAM_EXPORT,    	           /* graph id to run */
		(uint32_t)E_ITEM_STREAM_EXPORT_STATE_READY_TO_EXPORT,     /* outcome state */
		(uint32_t)E_ITEM_STREAM_EXPORT_STATE_CREATED,           /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_FILE_SOURCE              /* required params */
	    },
	    {
		(uint32_t)E_ITEM_STREAM_EXPORT_ACT_START_EXPORTING,  	   /* action name */
		NULL,                                          	   /* no action handler */
		MS_GRAPH_ID_RUN_STREAM_EXPORT,   /* graph id to run */
		(uint32_t)E_ITEM_STREAM_EXPORT_STATE_EXPORTING,    /* outcome state */
		(uint32_t)E_ITEM_STREAM_EXPORT_STATE_READY_TO_EXPORT,     /* required states */
		0u                                                 /* required params */
	    }
	}
    },
    {
	/* DISK COPY */
	MS_XCON_TYPE_DISK_COPY,                   /* xcon type */
	(uint32_t)E_ITEM_DISK_COPY_STATE_CREATED, /* initial state */
	{ /* action operations */
	    {
		(uint32_t)E_ITEM_DISK_COPY_ACT_PREPARE_TO_COPY,      /* action name */
		NULL,                                      	     /* no action handler */
		MS_GRAPH_ID_PREPARE_DISK_COPY,             	     /* graph id to run */
		(uint32_t)E_ITEM_DISK_COPY_STATE_READY_TO_COPY,      /* outcome state */
		(uint32_t)E_ITEM_DISK_COPY_STATE_CREATED,            /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_FILE_SOURCE |
		(uint32_t)E_ITEM_PARAM_TYPE_FILE_DEST |
		(uint32_t)E_ITEM_PARAM_TYPE_PACKET_SIZE,             /* required params */
	    },
	    {
		(uint32_t)E_ITEM_DISK_COPY_ACT_START_COPY,           /* action name */
		NULL,                                      	     /* no action handler */
		MS_GRAPH_ID_START_DISK_COPY,                         /* graph id to run */
		(uint32_t)E_ITEM_DISK_COPY_STATE_COPYING,            /* outcome state */
		(uint32_t)E_ITEM_DISK_COPY_STATE_READY_TO_COPY,      /* required states */
		0u,                                                  /* required params */
	    }
	}
    },
    {
	/* FILE TRANSFER */
	MS_XCON_TYPE_FILE_TRANSFER,                   /* xcon type */
	(uint32_t)E_ITEM_FILE_TRANSFER_STATE_CREATED, /* initial state */
	{ /* action operations */
	    {
		(uint32_t)E_ITEM_FILE_TRANSFER_ACT_PREPARE_TO_COPY,  /* action name */
		NULL,                                                /* no action handler */
		MS_GRAPH_ID_PREPARE_FILE_TRANSFER,                   /* graph id to run */
		(uint32_t)E_ITEM_FILE_TRANSFER_STATE_READY_TO_COPY,  /* outcome state */
		(uint32_t)E_ITEM_FILE_TRANSFER_STATE_CREATED,        /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_DOWNLOAD_FILE_URL |
		(uint32_t)E_ITEM_PARAM_TYPE_FILE_DEST                /* required params */
	    },
	    {
		(uint32_t)E_ITEM_FILE_TRANSFER_ACT_START_COPY,       /* action name */
		NULL,                                                /* no action handler */
		MS_GRAPH_ID_START_FILE_TRANSFER,                     /* graph id to run */
		(uint32_t)E_ITEM_FILE_TRANSFER_STATE_COPYING,        /* outcome state */
		(uint32_t)E_ITEM_FILE_TRANSFER_STATE_READY_TO_COPY,  /* required states */
		0                                                    /* required params */
	    },
	    {
		(uint32_t)E_ITEM_FILE_TRANSFER_ACT_GET_FILE_TRANSFER_INFO,  /* action name */
		GetFileTransferInfoActionHandlerCallback,      	 	            /* no action handler */
		MS_GRAPH_ID_INVALID,                 	                    /* No graph for get speed/position */
		0,                                   	 	            /* outcome state */
		(uint32_t)E_ITEM_FILE_TRANSFER_STATE_CREATED,               /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_FILE_TRANSFER_INFO     	    /* required params */
	    },
	    {
		(uint32_t)E_ITEM_FILE_TRANSFER_ACT_SET_BITRATE,             /* action name */
		SetBitRateActionHandlerCallback,      	                            /* get bitrate action handler */
		MS_GRAPH_ID_INVALID,                 	                    /* No graph for set bitrate */
		0,                                   	 	            /* outcome state */
		(uint32_t)E_ITEM_FILE_TRANSFER_STATE_CREATED,               /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_BITRATE                 	    /* required params */
	    },
	    {
		(uint32_t)E_ITEM_FILE_TRANSFER_ACT_GET_BITRATE,             /* action name */
		GetBitRateActionHandlerCallback,      	                            /* get bitrate action handler */
		MS_GRAPH_ID_INVALID,                 	                    /* No graph for set bitrate */
		0,                                   	 	            /* outcome state */
		(uint32_t)E_ITEM_FILE_TRANSFER_STATE_CREATED,               /* required states */
		0                                                   	    /* required params */
	    }
	}
    },
#ifdef ENABLE_DYNAMIC
    {   /* local live fusion */
	MS_XCON_TYPE_LOCAL_LIVE,       /* xcon type */
	(uint32_t)E_ITEM_LOCAL_LIVE_STATE_CREATED,  /* initial state */
	{
	    {
		(uint32_t)E_ITEM_LOCAL_LIVE_ACT_SET_OUT_POINT,	 /* action name */
		NULL,                                  	         /* no action handler */
		MS_GRAPH_ID_SET_SPLICE_OUT_POINT,		 /* graph id to run */
		0,                                               /* outcome state */
		(uint32_t)E_ITEM_LOCAL_LIVE_STATE_CREATED,       /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_AUDIO_PID |
		(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_PID |
		(uint32_t)E_ITEM_PARAM_TYPE_OUT_POINT            /* required params */
	    },
	    {
		(uint32_t)E_ITEM_LOCAL_LIVE_ACT_SET_IN_POINT,	 /* action name */
		NULL,                                  	         /* no action handler */
		MS_GRAPH_ID_SET_SPLICE_IN_POINT,		 /* graph id to run */
		0,                                               /* outcome state */
		(uint32_t)E_ITEM_LOCAL_LIVE_STATE_CREATED,       /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_IN_POINT             /* required params */
	    },
	    {
		(uint32_t)E_ITEM_LOCAL_LIVE_ACT_RUN_LOCAL_LIVE,   /* action name */
		NULL,                                  	          /* no action handler */
		MS_GRAPH_ID_RUN_LOCAL_LIVE,			  /* graph id to run */
		(uint32_t)E_ITEM_LOCAL_LIVE_STATE_PLAYING,        /* outcome state */
		(uint32_t)E_ITEM_LOCAL_LIVE_STATE_CREATED,        /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_AUDIO_PID |
		(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_PID |
		(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ENCODING	  /* required params */
	    },
	    {
		(uint32_t)E_ITEM_LOCAL_LIVE_ACT_FORCE_FLUSH_RESET,   /* action name */
		DoFlushReset,                                  	          /* no action handler */
		MS_GRAPH_ID_INVALID,		  /* graph id to run */
		0,                                                /* outcome state */
		(uint32_t)E_ITEM_LOCAL_LIVE_STATE_CREATED,        /* required states */
		0                                                 /* required params */
	    }
	}
    },
#endif /* ENABLE_DYNAMIC */


#ifdef MS_ENABLE_PLAY_FROM_NON_TS
    {   /* playback from USER_CONTENT */
	MS_XCON_TYPE_PLAY_USER_CONTENT,              /* xcon type */
	(uint32_t)E_ITEM_USER_CONTENT_PB_STATE_CREATED,  /* initial state */
	{
	    {
		(uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_OPEN_CONTEXT,        /* action name */
		NULL,                                 	           /* no action handler */
		MS_GRAPH_ID_OPEN_USER_CONTENT_CONTEXT,                      /* graph id to run */
		(uint32_t)E_ITEM_USER_CONTENT_PB_STATE_CONTEXT_OPEN,        /* outcome state */
		(uint32_t)E_ITEM_USER_CONTENT_PB_STATE_DECODER_QUERIED,     /* required states */
		E_ITEM_PARAM_TYPE_USER_CONTENT_SOURCE               /* required params */
	    },
	    {
		(uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_REPORT_STREAMS,      /* action name */
		NULL,                                                       /* action handler */
		MS_GRAPH_ID_QUERY_VIDEO_DECODER_CAPABILITIES,               /* graph id to run */
		(uint32_t)E_ITEM_USER_CONTENT_PB_STATE_DECODER_QUERIED,   /* outcome state */
		(uint32_t)E_ITEM_USER_CONTENT_PB_STATE_CREATED,     /* required states */
		0                                                         /* required params */
	    },
	    {
		(uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_VIDEO,       /* action name */
		NULL,                                    	   /* no action handler */
		MS_GRAPH_ID_NON_TS_VIDEO_PREPARE,                     /* graph id to run */
		(uint32_t)E_ITEM_USER_CONTENT_PB_STATE_VIDEO_PREPARED,      /* outcome state */
		(uint32_t)E_ITEM_USER_CONTENT_PB_STATE_CONTEXT_OPEN,   	   /* required states */
		0                                                          /* required params */
	    },
	    {
		(uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_AUDIO,       /* action name */
		NULL,                                    	   /* no action handler */
		MS_GRAPH_ID_NON_TS_AUDIO_PREPARE,                     /* graph id to run */
		(uint32_t)E_ITEM_USER_CONTENT_PB_STATE_AUDIO_PREPARED,      /* outcome state */
		(uint32_t)E_ITEM_USER_CONTENT_PB_STATE_CONTEXT_OPEN,   	   /* required states */
		0                                                           /* required params */
	    },
	    {
		(uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_SUBTITLES,  /* action name */
		NULL,                                    	           /* no action handler */
		MS_GRAPH_ID_NON_TS_SUBTITLES_PREPARE,                /* graph id to run */
		(uint32_t)E_ITEM_USER_CONTENT_PB_STATE_SUBTITLES_PREPARED, /* outcome state */
		(uint32_t)E_ITEM_USER_CONTENT_PB_STATE_CONTEXT_OPEN,   	   /* required states */
		0                                                          /* required params */
	    },
	    {
		(uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_BUFFERING,     /* action name */
		NULL,                                    	   /* no action handler */
		MS_GRAPH_ID_USER_CONTENT_PREPARE_BUFFERING,                   /* graph id to run */
		(uint32_t)E_ITEM_USER_CONTENT_PB_STATE_BUFFERING_PREPARED,           /* outcome state */
		(uint32_t)E_ITEM_USER_CONTENT_PB_STATE_CONTEXT_OPEN,   	   /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_SPEED |
		(uint32_t)E_ITEM_PARAM_TYPE_POSITION               /* required params */
	    },
            {
                (uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_START_DECODING_VIDEO,/* action name */
                NULL,                                              /* no action handler */
                MS_GRAPH_ID_USER_CONTENT_START_VIDEO_DECODER,               /* graph id to run */
                (uint32_t)E_ITEM_USER_CONTENT_PB_STATE_DECODING_VIDEO,      /* outcome state */
                (uint32_t)E_ITEM_USER_CONTENT_PB_STATE_VIDEO_PREPARED,      /* required states */
                0                                                  /* required params */
            },
            {
                (uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_START_DECODING_AUDIO,/* action name */
                NULL,                                              /* no action handler */
                MS_GRAPH_ID_USER_CONTENT_START_AUDIO_DECODER,               /* graph id to run */
                (uint32_t)E_ITEM_USER_CONTENT_PB_STATE_DECODING_AUDIO,      /* outcome state */
                (uint32_t)E_ITEM_USER_CONTENT_PB_STATE_AUDIO_PREPARED,      /* required states */
                0                                                  /* required params */
            },
	    {
                (uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_START_DECODING_SUBTITLES,/* action name */
                NULL,                                              /* no action handler */
                MS_GRAPH_ID_USER_CONTENT_START_SUBTITLES_DECODER,               /* graph id to run */
                (uint32_t)E_ITEM_USER_CONTENT_PB_STATE_DECODING_SUBTITLES,      /* outcome state */
                (uint32_t)E_ITEM_USER_CONTENT_PB_STATE_SUBTITLES_PREPARED,      /* required states */
                0                                                  /* required params */
            },
	    {
		(uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_START_PLAY,          /* action name */
		NULL,                                    	   /* no action handler */
		MS_GRAPH_ID_RUN_USER_CONTENT_PLAYBACK,  	 	           /* graph id to run */
		(uint32_t)E_ITEM_USER_CONTENT_PB_STATE_PLAYING,             /* outcome state */
		(uint32_t)E_ITEM_USER_CONTENT_PB_STATE_BUFFERING_PREPARED,	   /* required states */
		0                                        	   /* required params */
	    },
	    {
		(uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_SET_SPEED,           /* action name */
		UserContentSetSpeedActionHandlerCallback,             	           /* action handler */
		MS_GRAPH_ID_INVALID,                 	           /* No graph for set speed */
		0,                                   	           /* outcome state */
		(uint32_t)E_ITEM_USER_CONTENT_PB_STATE_CREATED,             /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_SPEED                  /* required params */
	    },
	    {
		(uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_SET_POSITION,        /* action name */
		SetUserContentPositionActionHandlerCallback,            	   /* action handler */
		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for set position */
		0,                                  	 	   /* outcome state */
		(uint32_t)E_ITEM_USER_CONTENT_PB_STATE_CREATED,      	   /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_POSITION	           /* required params */
	    },
	    {
		(uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_GET_POSITION,        /* action name */
		GetUserContentPositionActionHandlerCallback,            	   /* action handler */
		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for set position */
		0,                                  	 	   /* outcome state */
		(uint32_t)E_ITEM_USER_CONTENT_PB_STATE_CREATED,      	   /* required states */
		0	           /* required params */
	    },
	    {
                (uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_GET_DURATION,        /* action name */
                GetUserContentDurationActionHandler,                       /* action handler */
                MS_GRAPH_ID_INVALID,                               /* No graph for set position */
                0,                                                 /* outcome state */
                (uint32_t)E_ITEM_USER_CONTENT_PB_STATE_CONTEXT_OPEN,       /* required states */
                0                  /* required params */
            },
	    {
		(uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_UPDATE_SELECTION,  /* action name */
		UserContentUpdateSelectionCallback,                         	  /* action handler */
		MS_GRAPH_ID_INVALID,                 	 	          /* No graph for set position */
		0,                                  	 	          /* outcome state */
		(uint32_t)E_ITEM_USER_CONTENT_PB_STATE_CREATED,           /* required states */
		0	                                                  /* required params.  */
	    }
	}
    },
#endif /* MS_ENABLE_PLAY_FROM_NON_TS */
#ifdef ENABLE_STREAM_TO_NETWORK
    {   /* playback to network*/
	MS_XCON_TYPE_PLAYBACK_TO_NETWORK,          /* xcon type */
    	(uint32_t)E_ITEM_PB_TO_NET_STATE_CREATED,  /* initial state */
    	{
	    {
		(uint32_t)E_ITEM_PB_TO_NET_ACT_SET_NO_ENCRYPTION,   /* action name */
		SetNoEncryptionActionHandlerCallback,         	           /* no action handler */
		MS_GRAPH_ID_INVALID,                               /* graph id to run */
		(uint32_t)0,                                       /* outcome state */
		(uint32_t)E_ITEM_PB_TO_NET_STATE_CREATED,           /* required states */
		(uint32_t)0                                        /* required params */
	    },
	    {
		(uint32_t)E_ITEM_PB_TO_NET_ACT_UPDATE_CONTENT_INFO,              /* action name */
		PlayToNetHorizontalClientUpdateContentInfoCallback,       	 	   /* action handler */
		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for this action */
		0,   /* outcome state */
		(uint32_t)E_ITEM_PB_TO_NET_STATE_CREATED,          /* required states */
		E_ITEM_PARAM_TYPE_NET_DESCRIPTORS                  /* required params */
	    },
	    {
		(uint32_t)E_ITEM_PB_TO_NET_ACT_PREPARE_MDI,         /* action name */
		NULL,                                  	           /* no action handler */
		MS_GRAPH_ID_PREPARE_MDI_SESSION_FOR_PLAYBACK,      /* graph id to run */
		(uint32_t)E_ITEM_PB_TO_NET_STATE_MDI_OPENED,        /* outcome state */
		(uint32_t)E_ITEM_PB_TO_NET_STATE_CREATED,          /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_FILE_SOURCE |
		(uint32_t)E_ITEM_PARAM_TYPE_POSITION               /* required params */
	    },
	    {
		(uint32_t)E_ITEM_PB_TO_NET_ACT_PREPARE_PLAY_TO_NET,         /* action name */
		NULL,                                  	           /* no action handler */
		MS_GRAPH_ID_PREPARE_PLAY_TO_NET,      /* graph id to run */
		0,        /* outcome state */
		(uint32_t)E_ITEM_PB_TO_NET_STATE_CREATED,          /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS               /* required params */
	    },
	    {
		(uint32_t)E_ITEM_PB_TO_NET_ACT_UPDATE_PAT_PMT,         /* action name */
		PlayToNetHorizontalClientUpdatePatPmtCallback,       	 	   /* action handler */
		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for this action */
		0,        /* outcome state */
		(uint32_t)E_ITEM_PB_TO_NET_STATE_CREATED,          /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS               /* required params */
	    },
	    {
		(uint32_t)E_ITEM_PB_TO_NET_ACT_PREPARE_DRM,         /* action name */
		NULL,                                  	            /* no action handler */
		MS_GRAPH_ID_PREPARE_DRM_PLAY_TO_NET,                /* graph id to run */
		(uint32_t)E_ITEM_PB_TO_NET_STATE_DRM_PREPARED,        /* outcome state */
		(uint32_t)E_ITEM_PB_TO_NET_STATE_MDI_OPENED,           /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_DRM_IDENTIFIER                /* required params */
	    },
	    {
    		(uint32_t)E_ITEM_PB_TO_NET_ACT_PREPARE_BUFFERING,    /* action name */
    		NULL,                                  	           /* no action handler */
    		MS_GRAPH_ID_PREPARE_BUFFER_PLAY_TO_NET,                /* graph id to run */
    		0,        /* outcome state */
#if !defined(MS_ENABLE_DRM_WITH_CRYPTO_DMA)
    		(uint32_t)E_ITEM_PB_TO_NET_STATE_MDI_OPENED,       /* required states */
#else
		(uint32_t)E_ITEM_PB_TO_NET_STATE_DRM_PREPARED,     /* required states */
#endif /* MS_ENABLE_DRM_WITH_CRYPTO_DMA */
    		(uint32_t)E_ITEM_PARAM_TYPE_FILE_SOURCE |
     		(uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS |
    		(uint32_t)E_ITEM_PARAM_TYPE_POSITION |
    		(uint32_t)E_ITEM_PARAM_TYPE_SPEED                  /* required params */
    	    },
	    {
                (uint32_t)E_ITEM_PB_TO_NET_ACT_SET_DRM_BUFFERS,    /* action name */
                NULL,                                              /* no action handler */
                MS_GRAPH_ID_SET_DRM_BUFFERS,                       /* graph id to run */
                0,                                                 /* outcome state */
                 (uint32_t)E_ITEM_PB_TO_NET_STATE_DRM_PREPARED,      /* required states */
                0                  /* required params */
            },
	    {
    		(uint32_t)E_ITEM_PB_TO_NET_ACT_START_BUFFERING,    /* action name */
    		NULL,                                  	           /* no action handler */
    		MS_GRAPH_ID_BUFFER_PLAY_TO_NET,                /* graph id to run */
    		(uint32_t)E_ITEM_PB_TO_NET_STATE_BUFFERING,        /* outcome state */
#if !defined(MS_ENABLE_DRM_WITH_CRYPTO_DMA)
    		(uint32_t)E_ITEM_PB_TO_NET_STATE_MDI_OPENED,       /* required states */
#else
		(uint32_t)E_ITEM_PB_TO_NET_STATE_DRM_PREPARED,     /* required states */
#endif /* MS_ENABLE_DRM_WITH_CRYPTO_DMA */
    		(uint32_t)E_ITEM_PARAM_TYPE_FILE_SOURCE |
     		(uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS |
    		(uint32_t)E_ITEM_PARAM_TYPE_POSITION |
    		(uint32_t)E_ITEM_PARAM_TYPE_SPEED                  /* required params */
    	    },
    	    {
		(uint32_t)E_ITEM_PB_TO_NET_ACT_SET_SOCKET_PRIORITY,     /* action name */
		SetSocketPriotiryActionHandlerCallback,                 /* action handler */
		MS_GRAPH_ID_INVALID,                                    /* no graph id to run */
		0,                                                     /* outcome state */
		(uint32_t)E_ITEM_PB_TO_NET_STATE_CREATED,             /* required states */
		E_ITEM_PARAM_TYPE_NET_DESCRIPTORS                       /* required params */
	    },
    	    {
    		(uint32_t)E_ITEM_PB_TO_NET_ACT_START_PLAY,         /* action name */
    		RunPBToNetActionHandlerCallback,                   /* action handler */
		MS_GRAPH_ID_INVALID,                               /* no graph to run */
    		(uint32_t)E_ITEM_PB_TO_NET_STATE_PLAYING,    	   /* outcome state */
    		(uint32_t)E_ITEM_PB_TO_NET_STATE_BUFFERING,	   /* required states */
    		E_ITEM_PARAM_TYPE_NET_DESCRIPTORS                   /* required params */
    	    },
    	    {
    		(uint32_t)E_ITEM_PB_TO_NET_ACT_SET_SPEED,          /* action name */
		SetSpeedActionHandlerCallback,               	           /* action handler */
    		MS_GRAPH_ID_INVALID,                 	           /* No graph for set speed */
   		0,                                   	           /* outcome state */
    		(uint32_t)E_ITEM_PB_TO_NET_STATE_CREATED,          /* required states */
    		(uint32_t)E_ITEM_PARAM_TYPE_SPEED                  /* required params */
    	    },
    	    {
    		(uint32_t)E_ITEM_PB_TO_NET_ACT_SET_POSITION,       /* action name */
		SetPositionActionHandlerCallback,            	 	   /* action handler */
    		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for set position */
    		0,                                   	 	   /* outcome state */
    		(uint32_t)E_ITEM_PB_TO_NET_STATE_CREATED,          /* required states */
    		(uint32_t)E_ITEM_PARAM_TYPE_POSITION               /* required params */
    	    },
    	    {
    		(uint32_t)E_ITEM_PB_TO_NET_ACT_GET_SPEED_POSITION ,/* action name */
    		GetSpeedPositionActionHandlerCallback,                     /* action handler */
    		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for get speed/position */
    		0,                                   	 	   /* outcome state */
    		(uint32_t)E_ITEM_PB_TO_NET_STATE_CREATED,          /* required states */
    		0                                    	           /* required params */
    	    },
    	    {
    		(uint32_t)E_ITEM_PB_TO_NET_ACT_HTTP_REQ_RECEIVED,  /* action name */
    		HttpReqReceivedActionHandlerCallback,       	 	   /* action handler */
    		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for this action */
    		0,                                   	 	   /* outcome state */
    		(uint32_t)E_ITEM_PB_TO_NET_STATE_CREATED,          /* required states */
    		E_ITEM_PARAM_TYPE_NET_DESCRIPTORS                  /* required params */

    	    },
    	    {
    		(uint32_t)E_ITEM_PB_TO_NET_CHECK_EOF,              /* action name */
    		PlayToNetValidateEOFCallback,       	 	   /* action handler */
    		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for this action */
    		0,                                   	 	   /* outcome state */
    		(uint32_t)E_ITEM_PB_TO_NET_STATE_CREATED,          /* required states */
    		E_ITEM_PARAM_TYPE_NET_DESCRIPTORS                  /* required params */

    	    },
            {
                (uint32_t)E_ITEM_PB_TO_NET_ACT_PROCESS_HTTP_HEAD_REQUEST,  /* action name */
                ProcessHeadRequestActionHandlerCallback,       /* no action handler */
                MS_GRAPH_ID_INVALID,                          /* graph id to run */
                0,                                              /*outcome state */
                (uint32_t)E_ITEM_PB_TO_NET_STATE_MDI_OPENED,  /* required states */
                (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS   /* required params */
            }
    	}
    },
#if defined(MS_FUSION_LEGACY_SUPPORTED)
    {   /* playback ca_to network*/
	MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK,          /* xcon type */
    	(uint32_t)E_ITEM_PB_CA_TO_NET_STATE_CREATED,  /* initial state */
    	{
	    {
		(uint32_t)E_ITEM_PB_CA_TO_NET_ACT_SET_NO_ENCRYPTION,   /* action name */
		SetNoEncryptionActionHandlerCallback,         	   /* no action handler */
		MS_GRAPH_ID_INVALID,                               /* graph id to run */
		(uint32_t)0,                                       /* outcome state */
		(uint32_t)E_ITEM_PB_CA_TO_NET_STATE_CREATED,       /* required states */
		(uint32_t)0                                        /* required params */
	    },
	    {
		(uint32_t)E_ITEM_PB_CA_TO_NET_ACT_PREPARE_MDI,     /* action name */
		NULL,                                  	           /* no action handler */
		MS_GRAPH_ID_PREPARE_MDI_SESSION_FOR_PLAYBACK,      /* graph id to run */
		(uint32_t)E_ITEM_PB_CA_TO_NET_STATE_MDI_OPENED,    /* outcome state */
		(uint32_t)E_ITEM_PB_CA_TO_NET_STATE_CREATED,       /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_FILE_SOURCE |
		(uint32_t)E_ITEM_PARAM_TYPE_POSITION               /* required params */
	    },
	    {
		(uint32_t)E_ITEM_PB_CA_TO_NET_ACT_PREPARE_DMXIN,   /* action name */
		NULL,                                  	           /* no action handler */
		MS_GRAPH_ID_PREPARE_CA_PLAY_TO_NET_DMXIN,          /* graph id to run */
		(uint32_t)E_ITEM_PB_CA_TO_NET_STATE_CONFIGURED_DMXIN,/* outcome state */
		(uint32_t)E_ITEM_PB_CA_TO_NET_STATE_CREATED,       /* required states */
		(uint32_t)0                                        /* required params */
	    },
	    {
		(uint32_t)E_ITEM_PB_CA_TO_NET_ACT_PREPARE_DMXOUT,  /* action name */
		NULL,                                  	           /* no action handler */
		MS_GRAPH_ID_PREPARE_CA_PLAY_TO_NET_DMXOUT,         /* graph id to run */
		(uint32_t)E_ITEM_PB_CA_TO_NET_STATE_CONFIGURED_DMXOUT,/* outcome state */
		(uint32_t)E_ITEM_PB_CA_TO_NET_STATE_CONFIGURED_DMXIN,/* required states */
		(uint32_t)0                                        /* required params */
	    },
	    {
		(uint32_t)E_ITEM_PB_CA_TO_NET_ACT_MMAP_CHUNK_INPUT,  /* action name */
		NULL,                                  	           /* no action handler */
		MS_GRAPH_ID_MMAP_CHUNK_INPUT,                      /* graph id to run */
		(uint32_t)0U,                                      /* outcome state */
		(uint32_t)E_ITEM_PB_CA_TO_NET_STATE_CONFIGURED_DMXIN,/* required states */
		(uint32_t)0                                        /* required params */
	    },
	    {
		(uint32_t)E_ITEM_PB_CA_TO_NET_ACT_PREPARE_BUFFERING, /* action name */
		NULL,                                  	             /* no action handler */
		MS_GRAPH_ID_PREPARE_BUFFER_CA_PLAY_TO_NET,           /* graph id to run */
		(uint32_t)E_ITEM_PB_CA_TO_NET_STATE_READY_TO_BUFFER, /* outcome state */
		(uint32_t)E_ITEM_PB_CA_TO_NET_STATE_CONFIGURED_DMXOUT,/* required states */
		(uint32_t)0                                        /* required params */
	    },
	    {
		(uint32_t)E_ITEM_PB_CA_TO_NET_ACT_START_BUFFERING,  /* action name */
		NULL,                                  	           /* no action handler */
		MS_GRAPH_ID_BUFFER_PLAY_TO_NET,                    /* graph id to run */
		(uint32_t)E_ITEM_PB_CA_TO_NET_STATE_BUFFERING,          /* outcome state */
		(uint32_t)E_ITEM_PB_CA_TO_NET_STATE_READY_TO_BUFFER,/* required states */
		(uint32_t)0                                        /* required params */
	    },
	    {
		(uint32_t)E_ITEM_PB_CA_TO_NET_ACT_PREPARE_DRM,         /* action name */
		NULL,                                  	            /* no action handler */
		MS_GRAPH_ID_PREPARE_CA_PLAY_TO_NET_DRM,                /* graph id to run */
		(uint32_t)E_ITEM_PB_CA_TO_NET_STATE_DRM_PREPARED,        /* outcome state */
		(uint32_t)E_ITEM_PB_CA_TO_NET_STATE_MDI_OPENED,           /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_DRM_IDENTIFIER                /* required params */
	    },
	    {
                (uint32_t)E_ITEM_PB_CA_TO_NET_ACT_SET_DRM_BUFFERS, /* action name */
                NULL,                                              /* no action handler */
                MS_GRAPH_ID_SET_DRM_BUFFERS,                       /* graph id to run */
                (uint32_t)E_ITEM_PB_CA_TO_NET_STATE_READY_TO_PLAY, /* outcome state */
                (uint32_t)E_ITEM_PB_CA_TO_NET_STATE_DRM_PREPARED,  /* required states */
                (uint32_t)0                                        /* required params */
            },
    	    {
    		(uint32_t)E_ITEM_PB_CA_TO_NET_ACT_START_PLAY,      /* action name */
    		RunPBToNetActionHandlerCallback,                   /* action handler */
		MS_GRAPH_ID_INVALID,                               /* no graph to run */
    		(uint32_t)E_ITEM_PB_CA_TO_NET_STATE_PLAYING,       /* outcome state */
    		(uint32_t)E_ITEM_PB_CA_TO_NET_STATE_READY_TO_PLAY, /* required states */
    		E_ITEM_PARAM_TYPE_NET_DESCRIPTORS                  /* required params */
    	    },
	    {
		(uint32_t)E_ITEM_PB_CA_TO_NET_ACT_SET_SOCKET_PRIORITY,     /* action name */
		SetSocketPriotiryActionHandlerCallback,                 /* action handler */
		MS_GRAPH_ID_INVALID,                                    /* no graph id to run */
		0,                                                     /* outcome state */
		(uint32_t)E_ITEM_PB_CA_TO_NET_STATE_CREATED,             /* required states */
		E_ITEM_PARAM_TYPE_NET_DESCRIPTORS                       /* required params */
	    },
    	    {
    		(uint32_t)E_ITEM_PB_CA_TO_NET_ACT_SET_SPEED,          /* action name */
		SetSpeedActionHandlerCallback,               	           /* action handler */
    		MS_GRAPH_ID_INVALID,                 	           /* No graph for set speed */
   		0,                                   	           /* outcome state */
    		(uint32_t)E_ITEM_PB_CA_TO_NET_STATE_CREATED,          /* required states */
    		(uint32_t)E_ITEM_PARAM_TYPE_SPEED                  /* required params */
    	    },
    	    {
    		(uint32_t)E_ITEM_PB_CA_TO_NET_ACT_SET_POSITION,       /* action name */
		SetPositionActionHandlerCallback,            	 	   /* action handler */
    		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for set position */
    		0,                                   	 	   /* outcome state */
    		(uint32_t)E_ITEM_PB_CA_TO_NET_STATE_CREATED,          /* required states */
    		(uint32_t)E_ITEM_PARAM_TYPE_POSITION               /* required params */
    	    },
    	    {
    		(uint32_t)E_ITEM_PB_CA_TO_NET_ACT_GET_SPEED_POSITION ,/* action name */
    		GetSpeedPositionActionHandlerCallback,                     /* action handler */
    		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for get speed/position */
    		0,                                   	 	   /* outcome state */
    		(uint32_t)E_ITEM_PB_CA_TO_NET_STATE_CREATED,          /* required states */
		(uint32_t)0                                        /* required params */
    	    },
    	    {
    		(uint32_t)E_ITEM_PB_CA_TO_NET_ACT_HTTP_REQ_RECEIVED,  /* action name */
    		HttpReqReceivedActionHandlerCallback,       	 	   /* action handler */
    		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for this action */
    		0,                                   	 	   /* outcome state */
    		(uint32_t)E_ITEM_PB_CA_TO_NET_STATE_CREATED,          /* required states */
    		E_ITEM_PARAM_TYPE_NET_DESCRIPTORS                  /* required params */

    	    },
    	    {
    		(uint32_t)E_ITEM_PB_CA_TO_NET_CHECK_EOF,              /* action name */
    		PlayToNetValidateEOFCallback,       	 	   /* action handler */
    		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for this action */
    		0,                                   	 	   /* outcome state */
    		(uint32_t)E_ITEM_PB_CA_TO_NET_STATE_CREATED,          /* required states */
    		E_ITEM_PARAM_TYPE_NET_DESCRIPTORS                  /* required params */

    	    },
    	}
    },
#endif
#ifdef ENABLE_TRANSCODING
    {   /* transcode playback to network*/
	MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET,          /* xcon type */
    	(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_STATE_CREATED,  /* initial state */
    	{
	    {
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_MDI,         /* action name */
		NULL,                                  	           /* no action handler */
		MS_GRAPH_ID_PREPARE_MDI_SESSION_FOR_PLAYBACK,      /* graph id to run */
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_STATE_MDI_OPENED,        /* outcome state */
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_STATE_CREATED,          /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_FILE_SOURCE |
		(uint32_t)E_ITEM_PARAM_TYPE_POSITION               /* required params */
	    },
	    {
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_DRM,         /* action name */
		NULL,                                                       /* no action handler */
		MS_GRAPH_ID_PREPARE_DRM_TRANSCODE_PLAY_TO_NET,              /* graph id to run */
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_STATE_DRM_PREPARED,        /* outcome state */
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_STATE_MDI_OPENED,           /* required states */
		0                                                          /* required params */
	    },
	    {
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_TO_PLAY,         /* action name */
		NULL,                                  	           /* no action handler */
		MS_GRAPH_ID_PREPARE_TRANSCODE_PLAY_TO_NET,      /* graph id to run */
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_STATE_READY_TO_BUFFER,  /* outcome state */
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_STATE_MDI_OPENED,          /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_FILE_SOURCE |
		(uint32_t)E_ITEM_PARAM_TYPE_POSITION               /* required params */
	    },
	    {
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_UPDATE_PAT_PMT,              /* action name */
		PlayToNetHorizontalClientUpdatePatPmtCallback,       	 	   /* action handler */
		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for this action */
		0,   /* outcome state */
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_STATE_CREATED,          /* required states */
		E_ITEM_PARAM_TYPE_NET_DESCRIPTORS                  /* required params */
	    },
	    {
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_TRANSCODING,        /* action name */
		NULL,                                  	           /* no action handler */
		MS_GRAPH_ID_PREPARE_TRANSCODING_DEVICES,            /* graph id to run */
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_STATE_READY_TO_TRANSCODE,  /* outcome state */
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_STATE_READY_TO_BUFFER,     /* required states */
		0                                                               /* required params */
	    },
	    {
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_MMAP_CHUNK_INPUT, /* action name */
		NULL,                                              /* no action handler */
		MS_GRAPH_ID_MMAP_CHUNK_INPUT,    /* graph id to run */
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_STATE_CHUNK_INPUT_MMAPED,/* outcome state */
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_STATE_READY_TO_TRANSCODE
		,                                                  /* required states */
		0                                                  /* required params */
	    },
	    {
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_SET_DRM_BUFFERS,    /* action name */
		NULL,                                  	           /* no action handler */
		MS_GRAPH_ID_SET_DRM_BUFFERS,                       /* graph id to run */
		0,                                                 /* outcome state */
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_STATE_CHUNK_INPUT_MMAPED
#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
		| (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_STATE_DRM_PREPARED
#endif /* MS_ENABLE_DRM_WITH_CRYPTO_DMA */
		,                                                  /* required states */
		0                  /* required params */
	    },

	    {
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_FLUSH_BUFFERS,  /* action name */
		FlushBuffersActionHandlerCallback,            /* no action handler */
		MS_GRAPH_ID_INVALID,      		      /* graph id to run */
		0,						/*outcome state */
		0,                                            /* required states */
		0                                             /* required params */
	    },
	    {
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_BUFFERING,    /* action name */
		NULL,                                  	           /* no action handler */
		MS_GRAPH_ID_PREPARE_BUFFER_TRANSCODE_PLAY_TO_NET,                /* graph id to run */
		0,                                                   /* outcome state */
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_STATE_READY_TO_TRANSCODE, /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_FILE_SOURCE |
		(uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS |
		(uint32_t)E_ITEM_PARAM_TYPE_POSITION |
		(uint32_t)E_ITEM_PARAM_TYPE_SPEED                  /* required params */
	    },
	    {
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_BUFFERING_GET_REQUEST,  /* action name */
		NULL,            /* no action handler */
		MS_GRAPH_ID_BUFFER_PLAY_TO_NET,   	      /* graph id to run */
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_STATE_BUFFERING,						/*outcome state */
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_STATE_READY_TO_TRANSCODE,  /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS   /* required params */
	    },
	    {
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PERFORM_DRM_SEEK_TRANSITION,  /* action name */
		DrmTranscodSeekActionHandlerCallback,                                  /* no action handler */
		MS_GRAPH_ID_INVALID,              	                               /* graph id to run */
		0,		                                                       /*outcome state */
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_STATE_READY_TO_TRANSCODE,         /* required states */
		0                                                                      /* required params */
	    },

	    {
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PROCESS_HTTP_HEAD_REQUEST,  /* action name */
		ProcessHeadRequestActionHandlerCallback,       /* no action handler */
		MS_GRAPH_ID_INVALID,      		      /* graph id to run */
		0,						/*outcome state */
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_STATE_MDI_OPENED,  /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS   /* required params */
	    },
	    {
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_VIDEO_DECODER,  	   /* action name */
		NULL,                                          	           /* no action handler */
		MS_GRAPH_ID_PREPARE_VIDEO_DECODER,				           /* graph id to run */
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_STATE_VIDEO_DECODER_PREPARED,    /* outcome state */
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_STATE_READY_TO_TRANSCODE,     /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED            /* required params */
	    },
	    {
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_VIDEO_ES_FILTER,   /* action name */
		NULL,                                          	                 /* no action handler */
		MS_GRAPH_ID_START_VIDEO_ES_FILTER,                     /* graph id to run */
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_STATE_VIDEO_PREPARED,                   /* outcome state */
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_STATE_VIDEO_DECODER_PREPARED,           /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED                           /* required params */
	    },
	    {
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_AUDIO_DECODER,  	   /* action name */
		NULL,                                          	   /* no action handler */
		MS_GRAPH_ID_PREPARE_AUDIO_DECODER,   /* graph id to run */
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_STATE_AUDIO_DECODER_PREPARED,    /* outcome state */
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_STATE_READY_TO_TRANSCODE,     /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED            /* required params */
		},
	    {
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_AUDIO_ES_FILTER,  /* action name */
		NULL,                                          	                 /* no action handler */
		MS_GRAPH_ID_START_AUDIO_ES_FILTER,   /* graph id to run */
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_STATE_AUDIO_PREPARED,    /* outcome state */
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_STATE_AUDIO_DECODER_PREPARED,     /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED            /* required params */
	    },
	    {
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_DECODING_VIDEO,/* action name */
		NULL,                                          	   /* no action handler */
		MS_GRAPH_ID_START_VIDEO_DECODER,               	   /* graph id to run */
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_STATE_DECODING_VIDEO,    /* outcome state */
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_STATE_VIDEO_DECODER_PREPARED,    /* required states */
		0                                                  /* required params */
	    },
	    {
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_DECODING_AUDIO,/* action name */
		NULL,                                          	   /* no action handler */
		MS_GRAPH_ID_START_AUDIO_DECODER,               	   /* graph id to run */
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_STATE_DECODING_AUDIO,    /* outcome state */
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_STATE_AUDIO_DECODER_PREPARED,    /* required states */
		0                                                  /* required params */
	    },
	    {
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_TRANSCODING,         /* action name */
		NULL,                                              /* no action handler */
		MS_GRAPH_ID_START_TRANSCODING_DEVICES,              /* graph to run */
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_STATE_TRANSCODING,    	   /* outcome state */
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_STATE_BUFFERING,	   /* required states */
		E_ITEM_PARAM_TYPE_NET_DESCRIPTORS                   /* required params */
	    },
	    {
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_PLAY,         /* action name */
		NULL,                                              /* no action handler */
		MS_GRAPH_ID_RUN_TRANSCODE_PLAY_TO_NET,              /* graph to run */
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_STATE_PLAYING,    	   /* outcome state */
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_STATE_BUFFERING,	   /* required states */
		E_ITEM_PARAM_TYPE_NET_DESCRIPTORS                   /* required params */
	    },
	    {
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_HTTP_REQ_RECEIVED,  /* action name */
		HorizontalGetReqReceivedActionHandlerCallback,       	 	   /* action handler */
		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for this action */
		0,                                   	 	   /* outcome state */
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_STATE_CREATED,          /* required states */
		E_ITEM_PARAM_TYPE_NET_DESCRIPTORS                  /* required params */

	    },
	    {
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_UPDATE_APP_INFO ,  /* action name */
		HorizontalUpdateAppInfoActionHandlerCallback,       	 	   /* action handler */
		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for this action */
		0,                                   	 	   /* outcome state */
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_STATE_CREATED,          /* ilya todo ?? required states */
		E_ITEM_PARAM_TYPE_NET_DESCRIPTORS                  /* required params */

	    },
	    {
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_CHECK_EOF,              /* action name */
		PlayToNetValidateEOFCallback,       	 	   /* action handler */
		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for this action */
		0,                                   	 	   /* outcome state */
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_STATE_CREATED,          /* required states */
		E_ITEM_PARAM_TYPE_NET_DESCRIPTORS                  /* required params */
	    },
            {
                (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_SET_NO_ENCRYPTION,   /* action name */
                SetNoEncryptionActionHandlerCallback,                      /* no action handler */
                MS_GRAPH_ID_INVALID,                               /* graph id to run */
                (uint32_t)0,                                       /* outcome state */
                (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_STATE_CREATED,           /* required states */
                (uint32_t)0                                        /* required params */
	    },
	    {
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_HANDLE_DRM_ERROR, /* action name */
		TranscodingPBToNetHandleDRMErrorCallback, 	   /* action handler */
		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for this action */
		0,                                   	 	   /* outcome state */
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_STATE_CREATED,          /* required states */
		E_ITEM_PARAM_TYPE_NET_DESCRIPTORS                  /* required params */
            },
	    {
		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_HANDLE_PMT_CHANGE, /* action name */
                TranscodingPmtChangeActionHandlerCallback,               /* no action handler */
                MS_GRAPH_ID_INVALID,                                  /* graph to run */
		0,                                                  /* outcome state */
                (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_STATE_PLAYING, /* required states */
		(uint32_t)0                                          /* required params */
            },
    	    {
    		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_GET_SPEED_POSITION ,/* action name */
    		GetSpeedPositionActionHandlerCallback,                     /* action handler */
    		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for get speed/position */
    		0,                                   	 	   /* outcome state */
    		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_STATE_CREATED,/* required states */
    		0                                    	           /* required params */
    	    },
    	    {
    		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_GET_NEXT_SUBLICENSE,/* action name */
    		GetNextSublicenseHandlerCallback,                  /* action handler */
    		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for get speed/position */
    		0,                                   	 	   /* outcome state */
    		(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_STATE_MDI_OPENED,/* required states */
    		E_ITEM_PARAM_TYPE_POSITION                         /* required params */
    	    },
	    {
            (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_SET_GROWING_STATUS,    /* action name */
            SetTranscodingGrowingStatusActionHandlerCallback,               /* action handler */
            MS_GRAPH_ID_INVALID,                                            /* No graph for this action */
            0,                                                              /* outcome state */
            (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_STATE_CREATED,             /* required states */
            E_ITEM_PARAM_TYPE_NET_DESCRIPTORS                               /* required params */
            }
	}
    },
#endif /*ENABLE_TRANSCODING*/
#endif /*ENABLE_STREAM_TO_NETWORK*/
#ifdef ENABLE_ABR
    {   /* adaptive bitrate live */
	MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE,              /* xcon type */
	(uint32_t)E_ITEM_ABR_LIVE_STATE_CREATED,  /* initial state */
	{
	    {
		(uint32_t)E_ITEM_ABR_LIVE_ACT_PREPARE_TO_PLAY,     /* action name */
		NULL,                                  	           /* no action handler */
		MS_GRAPH_ID_PREPARE_ADAPTIVE_BITRATE_LIVE,    	   /* graph id to run */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_READY_TO_PLAY,     /* outcome state */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_CREATED,           /* required states */
		0                                                   /* required params */
	    },
	    {
		(uint32_t)E_ITEM_ABR_LIVE_ACT_PREPARE_VIDEO_DECODER,  	   /* action name */
		NULL,                                          	           /* no action handler */
		MS_GRAPH_ID_PREPARE_VIDEO_DECODER,			   /* graph id to run */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_VIDEO_DECODER_PREPARED,    /* outcome state */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_READY_TO_PLAY,             /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED                    /* required params */
	    },
	    {
		(uint32_t)E_ITEM_ABR_LIVE_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID,   /* action name */
		NULL,                                          	                  /* no action handler */
		MS_GRAPH_ID_PREPARE_VIDEO_ES_FILTER_AND_TPID,                     /* graph id to run */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_VIDEO_PREPARED,                   /* outcome state */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_VIDEO_DECODER_PREPARED,           /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED                           /* required params */
	    },
	    {
		(uint32_t)E_ITEM_ABR_LIVE_ACT_PREPARE_AUDIO_DECODER,  	   /* action name */
		NULL,                                          	           /* no action handler */
		MS_GRAPH_ID_PREPARE_AUDIO_DECODER,                         /* graph id to run */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_AUDIO_DECODER_PREPARED,    /* outcome state */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_READY_TO_PLAY,             /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED                    /* required params */
	    },
	    {
		(uint32_t)E_ITEM_ABR_LIVE_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID,  /* action name */
		NULL,                                          	                 /* no action handler */
		MS_GRAPH_ID_PREPARE_AUDIO_ES_FILTER_AND_TPID,                    /* graph id to run */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_AUDIO_PREPARED,                  /* outcome state */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_AUDIO_DECODER_PREPARED,          /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED                          /* required params */
	    },
	    {
		(uint32_t)E_ITEM_ABR_LIVE_ACT_FLUSH_BUFFERS,  /* action name */
		FlushBuffersActionHandlerCallback,            /* no action handler */
		MS_GRAPH_ID_INVALID,      		      /* graph id to run */
		0,					      /*outcome state */
	        0,                                            /* required states */
		0                                             /* required params */
	    },

	    {
		(uint32_t)E_ITEM_ABR_LIVE_ACT_START_DECODING_VIDEO,/* action name */
		NULL,                                          	   /* no action handler */
		MS_GRAPH_ID_START_VIDEO_DECODER,               	   /* graph id to run */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_DECODING_VIDEO,    /* outcome state */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_VIDEO_PREPARED,    /* required states */
		0                                                  /* required params */
	    },
	    {
		(uint32_t)E_ITEM_ABR_LIVE_ACT_START_DECODING_AUDIO,/* action name */
		NULL,                                          	   /* no action handler */
		MS_GRAPH_ID_START_AUDIO_DECODER,               	   /* graph id to run */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_DECODING_AUDIO,    /* outcome state */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_AUDIO_PREPARED,    /* required states */
		0                                                  /* required params */
	    },
	    {
                (uint32_t)E_ITEM_ABR_LIVE_ACT_MMAP_CHUNK_INPUT,    /* action name */
                NULL,                                              /* no action handler */
                MS_GRAPH_ID_MMAP_CHUNK_INPUT,                      /* graph id to run */
                (uint32_t)E_ITEM_ABR_LIVE_STATE_CHUNK_INPUT_PREPARED,/* outcome state */
                (uint32_t)E_ITEM_ABR_LIVE_STATE_READY_TO_PLAY,     /* required states */
                0                                                  /* required params */
            },
	    {
		(uint32_t)E_ITEM_ABR_LIVE_ACT_SET_ABR_MODE,        /* action name */
		SetAbrModeActionHandlerCallback,                   /* no action handler */
		MS_GRAPH_ID_INVALID,                               /* graph id to run */
		(uint32_t)0,                                       /* outcome state */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_READY_TO_PLAY,	   /* required states */
		(uint32_t)0                                        /* required params */
	    },
	    {
		(uint32_t)E_ITEM_ABR_LIVE_ACT_START_BUFFERING,     /* action name */
		NULL,                                    	   /* no action handler */
		MS_GRAPH_ID_BUFFER_ADAPTIVE_BITRATE_LIVE,  	   /* graph id to run */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_BUFFERING,    	   /* outcome state */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_READY_TO_PLAY,	   /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_PATH_SOURCE            /* required params */
	    },
	    {
		(uint32_t)E_ITEM_ABR_LIVE_ACT_START_PLAY,          /* action name */
		NULL,                                    	   /* no action handler */
		MS_GRAPH_ID_RUN_ADAPTIVE_BITRATE_LIVE,  	   /* graph id to run */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_PLAYING,    	   /* outcome state */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_BUFFERING,	   /* required states */
		0                                        	   /* required params */
	    },
	    {
		(uint32_t)E_ITEM_ABR_LIVE_ACT_SET_SPEED,           /* action name */
		SetSpeedAbrActionHandlerCallback,              	           /* no action handler */
		MS_GRAPH_ID_INVALID,                 	           /* No graph for set speed */
		0,                                   	           /* outcome state */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_CREATED,           /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_SPEED                  /* required params */
	    },
	    {
		(uint32_t)E_ITEM_ABR_LIVE_ACT_SET_POSITION,        /* action name */
		SetPositionAbrLiveActionHandlerCallback,            	   /* no action handler */
		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for set position */
		0,                                   	 	   /* outcome state */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_CREATED,       	   /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_POSITION	           /* required params */
	    },
	    {
		(uint32_t)E_ITEM_ABR_LIVE_ACT_GET_SPEED,           /* action name */
		GetSpeedAbrActionHandlerCallback,
		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for get speed */
		0,                                   	 	   /* outcome state */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_CREATED,           /* required states */
		0                                    	           /* required params */
	    },
	    {
		(uint32_t)E_ITEM_ABR_LIVE_ACT_GET_POSITION,       /* action name */
		GetPositionAbrActionHandlerCallback,
		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for get position */
		0,                                   	 	   /* outcome state */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_CREATED,           /* required states */
		0                                    	           /* required params */
	    },
	    {
		(uint32_t)E_ITEM_ABR_LIVE_ACT_GET_DURATION,       /* action name */
		GetDurationAbrActionHandlerCallback,
		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for get position */
		0,                                   	 	   /* outcome state */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_BUFFERING,         /* required states */
		0                                    	           /* required params */
	    },
	    {
		(uint32_t)E_ITEM_ABR_LIVE_ACT_CW_READY_INDICATION, /* action name */
		CwReadyIndicationAbrActionHandlerCallback,       	   /* no action handler */
		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for get speed/position */
		0,                                   	 	   /* outcome state */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_CREATED,           /* required states */
		0                                    	           /* required params */
	    },
	    {
		(uint32_t)E_ITEM_ABR_LIVE_ACT_PREPARE_DRM,          /* action name */
		PrepareDrmAbrActionHandlerCallback,       	   /* no action handler */
		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for get speed/position */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_DRM_WORKING,	   /* outcome state */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_CREATED,           /* required states */
		0                                    	           /* required params */
	    }
	}
    },

    {   /* adaptive bitrate live */
	MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD,              /* xcon type */
	(uint32_t)E_ITEM_ABR_LIVE_STATE_CREATED,  /* initial state */
	{
	    {
		(uint32_t)E_ITEM_ABR_LIVE_ACT_PREPARE_TO_PLAY,     /* action name */
		NULL,                                  	           /* no action handler */
		MS_GRAPH_ID_PREPARE_ADAPTIVE_BITRATE_LIVE,    	   /* graph id to run */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_READY_TO_PLAY,     /* outcome state */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_CREATED,           /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_PATH_SOURCE            /* required params */
	    },
	    {
		(uint32_t)E_ITEM_ABR_LIVE_ACT_PREPARE_VIDEO_DECODER,  	   /* action name */
		NULL,                                          	           /* no action handler */
		MS_GRAPH_ID_PREPARE_VIDEO_DECODER,			   /* graph id to run */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_VIDEO_DECODER_PREPARED,    /* outcome state */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_READY_TO_PLAY,             /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED                    /* required params */
	    },
	    {
		(uint32_t)E_ITEM_ABR_LIVE_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID,   /* action name */
		NULL,                                          	                  /* no action handler */
		MS_GRAPH_ID_PREPARE_VIDEO_ES_FILTER_AND_TPID,                     /* graph id to run */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_VIDEO_PREPARED,                   /* outcome state */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_VIDEO_DECODER_PREPARED,           /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED                           /* required params */
	    },
	    {
		(uint32_t)E_ITEM_ABR_LIVE_ACT_PREPARE_AUDIO_DECODER,  	   /* action name */
		NULL,                                          	           /* no action handler */
		MS_GRAPH_ID_PREPARE_AUDIO_DECODER,                         /* graph id to run */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_AUDIO_DECODER_PREPARED,    /* outcome state */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_READY_TO_PLAY,             /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED                    /* required params */
	    },
	    {
		(uint32_t)E_ITEM_ABR_LIVE_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID,  /* action name */
		NULL,                                          	                 /* no action handler */
		MS_GRAPH_ID_PREPARE_AUDIO_ES_FILTER_AND_TPID,                    /* graph id to run */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_AUDIO_PREPARED,                  /* outcome state */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_AUDIO_DECODER_PREPARED,          /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED                          /* required params */
	    },
	    {
		(uint32_t)E_ITEM_ABR_LIVE_ACT_FLUSH_BUFFERS,  /* action name */
		FlushBuffersActionHandlerCallback,            /* no action handler */
		MS_GRAPH_ID_INVALID,      		      /* graph id to run */
		0,					      /*outcome state */
	        0,                                            /* required states */
		0                                             /* required params */
	    },
	    {
		(uint32_t)E_ITEM_ABR_LIVE_ACT_START_DECODING_VIDEO,/* action name */
		NULL,                                          	   /* no action handler */
		MS_GRAPH_ID_START_VIDEO_DECODER,               	   /* graph id to run */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_DECODING_VIDEO,    /* outcome state */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_VIDEO_PREPARED,    /* required states */
		0                                                  /* required params */
	    },
	    {
		(uint32_t)E_ITEM_ABR_LIVE_ACT_START_DECODING_AUDIO,/* action name */
		NULL,                                          	   /* no action handler */
		MS_GRAPH_ID_START_AUDIO_DECODER,               	   /* graph id to run */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_DECODING_AUDIO,    /* outcome state */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_AUDIO_PREPARED,    /* required states */
		0                                                  /* required params */
	    },
	    {
                (uint32_t)E_ITEM_ABR_LIVE_ACT_MMAP_CHUNK_INPUT,    /* action name */
                NULL,                                              /* no action handler */
                MS_GRAPH_ID_MMAP_CHUNK_INPUT,                      /* graph id to run */
                (uint32_t)E_ITEM_ABR_LIVE_STATE_CHUNK_INPUT_PREPARED,/* outcome state */
                (uint32_t)E_ITEM_ABR_LIVE_STATE_READY_TO_PLAY,     /* required states */
                0                                                  /* required params */
            },
	    {
		(uint32_t)E_ITEM_ABR_LIVE_ACT_SET_ABR_MODE,        /* action name */
		SetAbrModeActionHandlerCallback,                               /* no action handler */
		MS_GRAPH_ID_INVALID,                                           /* graph id to run */
		(uint32_t)0,                                                   /* outcome state */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_READY_TO_PLAY,	               /* required states */
		(uint32_t)0                                                    /* required params */
	    },
	    {
		(uint32_t)E_ITEM_ABR_LIVE_ACT_START_BUFFERING,     /* action name */
		NULL,                                    	   /* no action handler */
		MS_GRAPH_ID_BUFFER_ADAPTIVE_BITRATE_LIVE,  	   /* graph id to run */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_BUFFERING,    	   /* outcome state */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_READY_TO_PLAY,	   /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_PATH_SOURCE            /* required params */
	    },
	    {
		(uint32_t)E_ITEM_ABR_LIVE_ACT_START_PLAY,          /* action name */
		NULL,                                    	   /* no action handler */
		MS_GRAPH_ID_RUN_ADAPTIVE_BITRATE_LIVE,  	   /* graph id to run */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_PLAYING,    	   /* outcome state */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_BUFFERING,	   /* required states */
		0                                        	   /* required params */
	    },
	    {
		(uint32_t)E_ITEM_ABR_LIVE_ACT_SET_SPEED,           /* action name */
		SetSpeedAbrActionHandlerCallback,              	           /* no action handler */
		MS_GRAPH_ID_INVALID,                 	           /* No graph for set speed */
		0,                                   	           /* outcome state */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_CREATED,           /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_SPEED                  /* required params */
	    },
	    {
		(uint32_t)E_ITEM_ABR_LIVE_ACT_SET_POSITION,        /* action name */
		SetPositionAbrLiveActionHandlerCallback,            	   /* no action handler */
		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for set position */
		0,                                   	 	   /* outcome state */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_CREATED,       	   /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_POSITION	           /* required params */
	    },
	    {
		(uint32_t)E_ITEM_ABR_LIVE_ACT_GET_SPEED,           /* action name */
		GetSpeedAbrActionHandlerCallback,
		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for get speed */
		0,                                   	 	   /* outcome state */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_CREATED,           /* required states */
		0                                    	           /* required params */
	    },
	    {
		(uint32_t)E_ITEM_ABR_LIVE_ACT_GET_POSITION,       /* action name */
		GetPositionAbrActionHandlerCallback,
		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for get position */
		0,                                   	 	   /* outcome state */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_CREATED,           /* required states */
		0                                    	           /* required params */
	    },
	    {
		(uint32_t)E_ITEM_ABR_LIVE_ACT_GET_DURATION,       /* action name */
		GetDurationAbrActionHandlerCallback,
		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for get position */
		0,                                   	 	   /* outcome state */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_BUFFERING,         /* required states */
		0                                    	           /* required params */
	    },
	    {
		(uint32_t)E_ITEM_ABR_LIVE_ACT_CW_READY_INDICATION, /* action name */
		CwReadyIndicationAbrActionHandlerCallback,       	   /* no action handler */
		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for get speed/position */
		0,                                   	 	   /* outcome state */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_CREATED,           /* required states */
		0                                    	           /* required params */
	    },
	    {
		(uint32_t)E_ITEM_ABR_LIVE_ACT_PREPARE_DRM,          /* action name */
		PrepareDrmAbrActionHandlerCallback,       	   /* no action handler */
		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for get speed/position */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_DRM_WORKING,	   /* outcome state */
		(uint32_t)E_ITEM_ABR_LIVE_STATE_CREATED,           /* required states */
		0                                    	           /* required params */
	    }
	}
    },
    {   /* adaptive bitrate live */
	MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD,              /* xcon type */
	(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_STATE_CREATED,  /* initial state */
	{
	    {
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_PREPARE_VIDEO_DECODER,       /* action name */
		NULL,                                                                  /* no action handler */
		MS_GRAPH_ID_NON_TS_VIDEO_PREPARE,                                      /* graph id to run */
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_STATE_VIDEO_DECODER_PREPARED,    /* outcome state */
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_STATE_CREATED,                   /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED                                /* required params */
	    },
	    {
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_PREPARE_AUDIO_DECODER,       /* action name */
		NULL,                                          	                       /* no action handler */
		MS_GRAPH_ID_NON_TS_AUDIO_PREPARE,                                      /* graph id to run */
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_STATE_AUDIO_DECODER_PREPARED,    /* outcome state */
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_STATE_CREATED,                   /* required states */
		    (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED                                /* required params */
	    },
	    {
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_PREPARE_SUBTITLES,     /* action name */
		NULL,                                    	                    /* no action handler */
		MS_GRAPH_ID_NON_TS_SUBTITLES_PREPARE,                            /* graph id to run */
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_STATE_SUBTITLES_PREPARED, /* outcome state */
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_STATE_CREATED,            /* required states */
		0                                                               /* required params */
	    },
	    {
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_SET_ABR_MODE,        /* action name */
		SetAbrModeActionHandlerCallback,                               /* no action handler */
		MS_GRAPH_ID_INVALID,                                           /* graph id to run */
		(uint32_t)0,                                                   /* outcome state */
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_STATE_CREATED,	       /* required states */
		(uint32_t)0                                                    /* required params */
	    },
	    {
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_PREPARE_DRM,     /* action name */
		PrepareDrmAbrActionHandlerCallback,       	   /* no action handler */
		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for get speed/position */
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_STATE_DRM_WORKING,	   /* outcome state */
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_STATE_CREATED,           /* required states */
		0                                    	           /* required params */
	    },
	    {
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_START_BUFFERING,     /* action name */
		NULL,                                                          /* no action handler */
		MS_GRAPH_ID_BUFFER_ADAPTIVE_BITRATE_LIVE,  	               /* graph id to run */
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_STATE_BUFFERING,         /* outcome state */
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_STATE_CREATED,	       /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_PATH_SOURCE                        /* required params */
	    },
	    {
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_START_PLAY, /* action name */
		NULL,                                    	      /* no action handler */
		MS_GRAPH_ID_RUN_ADAPTIVE_BITRATE_LIVE,  	      /* graph id to run */
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_STATE_PLAYING,  /* outcome state */
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_STATE_BUFFERING,/* required states */
		0                                        	      /* required params */
	    },
	    {
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_SET_SPEED, /* action name */
		SetSpeedAbrActionHandlerCallback,              	     /* no action handler */
		MS_GRAPH_ID_INVALID,                 	             /* No graph for set speed */
		0,                                   	             /* outcome state */
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_STATE_CREATED, /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_SPEED                    /* required params */
	    },
	    {
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_SET_POSITION,        /* action name */
		SetPositionAbrLiveActionHandlerCallback,            	   /* no action handler */
		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for set position */
		0,                                   	 	   /* outcome state */
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_STATE_CREATED,       	   /* required states */
		    (uint32_t)E_ITEM_PARAM_TYPE_POSITION	           /* required params */
	    },
	    {
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_GET_SPEED,           /* action name */
		GetSpeedAbrActionHandlerCallback,
		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for get speed */
		0,                                   	 	   /* outcome state */
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_STATE_CREATED,           /* required states */
		0                                    	           /* required params */
	    },
	    {
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_GET_POSITION,       /* action name */
		GetPositionAbrActionHandlerCallback,
		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for get position */
		    0,                                   	 	   /* outcome state */
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_STATE_CREATED,           /* required states */
		0                                    	           /* required params */
	    },
	    {
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_UPDATE_SELECTION,   /* action name */
		SmoothStreamingUpdateSelectionCallback,                       /* action handler */
		MS_GRAPH_ID_INVALID,                 	 	              /* No graph for set position */
		0,                                  	 	              /* outcome state */
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_STATE_CREATED,          /* required states */
		0	                                                      /* required params.  */
	    },
	    {
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_GET_DURATION, /* action name */
		GetDurationAbrActionHandlerCallback,                    /* action handler */
		MS_GRAPH_ID_INVALID,                                    /* No graph for get duration */
		0,                                                      /* outcome state */
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_STATE_CREATED,    /* required states */
		0                                                       /* required params */
	    }
	}
    },
    {   /* adaptive bitrate live */
	MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE,              /* xcon type */
	(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_STATE_CREATED,  /* initial state */
	{
	    {
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_PREPARE_VIDEO_DECODER,       /* action name */
		NULL,                                                                  /* no action handler */
		MS_GRAPH_ID_NON_TS_VIDEO_PREPARE,                                      /* graph id to run */
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_STATE_VIDEO_DECODER_PREPARED,    /* outcome state */
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_STATE_CREATED,                   /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED                                /* required params */
	    },
	    {
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_PREPARE_AUDIO_DECODER,       /* action name */
		NULL,                                          	                       /* no action handler */
		MS_GRAPH_ID_NON_TS_AUDIO_PREPARE,                                      /* graph id to run */
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_STATE_AUDIO_DECODER_PREPARED,    /* outcome state */
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_STATE_CREATED,                   /* required states */
		    (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED                                /* required params */
	    },
	    {
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_PREPARE_SUBTITLES,     /* action name */
		NULL,                                    	                    /* no action handler */
		MS_GRAPH_ID_NON_TS_SUBTITLES_PREPARE,                            /* graph id to run */
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_STATE_SUBTITLES_PREPARED, /* outcome state */
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_STATE_CREATED,            /* required states */
		0                                                               /* required params */
	    },
	    {
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_SET_ABR_MODE,        /* action name */
		SetAbrModeActionHandlerCallback,                               /* no action handler */
		MS_GRAPH_ID_INVALID,                                           /* graph id to run */
		(uint32_t)0,                                                   /* outcome state */
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_STATE_CREATED,	       /* required states */
		(uint32_t)0                                                    /* required params */
	    },
	    {
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_PREPARE_DRM,     /* action name */
		PrepareDrmAbrActionHandlerCallback,       	   /* no action handler */
		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for get speed/position */
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_STATE_DRM_WORKING,	   /* outcome state */
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_STATE_CREATED,           /* required states */
		0                                    	           /* required params */
	    },
	    {
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_START_BUFFERING,     /* action name */
		NULL,                                                          /* no action handler */
		MS_GRAPH_ID_BUFFER_ADAPTIVE_BITRATE_LIVE,  	               /* graph id to run */
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_STATE_BUFFERING,         /* outcome state */
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_STATE_CREATED,	       /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_PATH_SOURCE                        /* required params */
	    },
	    {
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_START_PLAY, /* action name */
		NULL,                                    	      /* no action handler */
		MS_GRAPH_ID_RUN_ADAPTIVE_BITRATE_LIVE,  	      /* graph id to run */
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_STATE_PLAYING,  /* outcome state */
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_STATE_BUFFERING,/* required states */
		0                                        	      /* required params */
	    },
	    {
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_SET_SPEED, /* action name */
		SetSpeedAbrActionHandlerCallback,              	     /* no action handler */
		MS_GRAPH_ID_INVALID,                 	             /* No graph for set speed */
		0,                                   	             /* outcome state */
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_STATE_CREATED, /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_SPEED                    /* required params */
	    },
	    {
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_SET_POSITION,        /* action name */
		SetPositionAbrLiveActionHandlerCallback,            	   /* no action handler */
		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for set position */
		0,                                   	 	   /* outcome state */
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_STATE_CREATED,       	   /* required states */
		    (uint32_t)E_ITEM_PARAM_TYPE_POSITION	           /* required params */
	    },
	    {
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_GET_SPEED,           /* action name */
		GetSpeedAbrActionHandlerCallback,
		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for get speed */
		0,                                   	 	   /* outcome state */
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_STATE_CREATED,           /* required states */
		0                                    	           /* required params */
	    },
	    {
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_GET_POSITION,       /* action name */
		GetPositionAbrActionHandlerCallback,
		MS_GRAPH_ID_INVALID,                 	 	   /* No graph for get position */
		    0,                                   	 	   /* outcome state */
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_STATE_CREATED,           /* required states */
		0                                    	           /* required params */
	    },
	    {
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_UPDATE_SELECTION,   /* action name */
		SmoothStreamingUpdateSelectionCallback,                       /* action handler */
		MS_GRAPH_ID_INVALID,                 	 	              /* No graph for set position */
		0,                                  	 	              /* outcome state */
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_STATE_CREATED,          /* required states */
		0	                                                      /* required params.  */
		},
		{
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_GET_DURATION, /* action name */
		GetDurationAbrActionHandlerCallback,                    /* action handler */
		MS_GRAPH_ID_INVALID,                                    /* No graph for get duration */
		0,                                                      /* outcome state */
		(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_STATE_CREATED,    /* required states */
		0                                                       /* required params */
		}
	}
    },
    {   /* Smooth Streaming download */
	MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD,              /* xcon type */
	(uint32_t)E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_STATE_CREATED,  /* initial state */
	{
	    {
		(uint32_t)E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_ACT_TRUNCATE,            /* action name */
		NULL,                                                                         /* no action handler */
		MS_GRAPH_ID_TRUNCATE_SEGMENTED_DOWNLOAD,                                      /* graph id to run */
		(uint32_t)0,                                                                  /* outcome state */
		(uint32_t)E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_STATE_CREATED,           /* required states */
		(uint32_t)0                                                                   /* required params */
	    },
	    {
		(uint32_t)E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_ACT_SET_POSITION,        /* action name */
		SetPositionAbrLiveActionHandlerCallback,                                      /* no action handler */
		MS_GRAPH_ID_INVALID,                                                          /* graph id to run */
		(uint32_t)0,                                                                  /* outcome state */
		(uint32_t)E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_STATE_CREATED,           /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_POSITION                                          /* required params */
	    },
	    {
		(uint32_t)E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_ACT_SET_ABR_MODE,        /* action name */
		SetAbrModeActionHandlerCallback,                                              /* no action handler */
		MS_GRAPH_ID_INVALID,                                                          /* graph id to run */
		(uint32_t)0,                                                                  /* outcome state */
		(uint32_t)E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_STATE_CREATED,           /* required states */
		(uint32_t)0                                                                   /* required params */
	    },
	    {
		(uint32_t)E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_ACT_PREPARE,     /* action name */
		NULL,                                                                 /* no action handler */
		MS_GRAPH_ID_PREPARE_SEGMENTED_DOWNLOAD,                               /* graph id to run */
		(uint32_t)E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_STATE_PREPARED,  /* outcome state */
		(uint32_t)E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_STATE_CREATED,   /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_PATH_SOURCE                               /* required params */
	    },
	    {
		(uint32_t)E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_ACT_UPDATE_SELECTION,   /* action name */
		SmoothStreamingUpdateSelectionCallback,                                      /* action handler */
		MS_GRAPH_ID_INVALID,                 	 	                             /* No graph for set position */
		0,                                  	 	                             /* outcome state */
		(uint32_t)E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_STATE_PREPARED,         /* required states */
		0	                                                                     /* required params.  */
	    },
	    {
		(uint32_t)E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_ACT_START_DOWNLOAD, /* action name */
		NULL,                                    	                         /* no action handler */
		MS_GRAPH_ID_RUN_ADAPTIVE_BITRATE_LIVE,  	                         /* graph id to run */
		(uint32_t)E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_STATE_PLAYING,      /* outcome state */
		(uint32_t)E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_STATE_PREPARED,     /* required states */
		0                                        	                         /* required params */
	    }
	}

    },
#endif /* ENABLE_ABR */

#ifdef ENABLE_DTT
    {   /* adaptive bitrate live */
	MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX,              /* xcon type */
	(uint32_t)E_ITEM_DTT_STATE_CREATED,  /* initial state */
	{
	    {
		(uint32_t)E_ITEM_DTT_ACT_PREAPRE,	/* action name */
		NULL,                                   /* no action handler */
		MS_GRAPH_ID_PREPARE_LIVE_FROM_DTT,	/* graph id to run */
		(uint32_t)E_ITEM_DTT_STATE_PREPARED,	/* outcome state */
		(uint32_t)E_ITEM_DTT_STATE_CREATED,	/* required states */
		0            	                        /* required params */
	    },
	    {
		(uint32_t)E_ITEM_DTT_ACT_MMAP_CHUNK_INPUT,	/* action name */
		NULL,                                           /* no action handler */
		MS_GRAPH_ID_MMAP_CHUNK_INPUT_FOR_DTT,     	/* graph id to run */
		(uint32_t)E_ITEM_DTT_STATE_CHUNK_INPUT_MMAPED,	/* outcome state */
		(uint32_t)E_ITEM_DTT_STATE_PREPARED,	        /* required states */
		0                                               /* required params */
	    },
	    {
		(uint32_t)E_ITEM_DTT_ACT_RUN,                      /* action name */
		NULL,                                       	   /* no action handler */
		MS_GRAPH_ID_RUN_DTT,                 /* graph id to run */
		(uint32_t)E_ITEM_DTT_STATE_RUNNING,                /* outcome state */
		(uint32_t)E_ITEM_DTT_STATE_CHUNK_INPUT_MMAPED,     /* required states */
		0                                                  /* required params */
	    },
	    /*
	      @note
	      the following action are used only when DTT is compiled in MS test env
	      in this case DTT filter inherits from Display chunk and it manages the decoders
	      in real DTT scenario SHIM manages the decoders and ES filters
	    */
	    {
		(uint32_t)E_ITEM_DTT_ACT_PREPARE_VIDEO_DECODER,  	   /* action name */
		NULL,                                          	           /* no action handler */
		MS_GRAPH_ID_PREPARE_VIDEO_DECODER,				           /* graph id to run */
		(uint32_t)E_ITEM_DTT_STATE_VIDEO_DECODER_PREPARED,    /* outcome state */
		(uint32_t)E_ITEM_DTT_STATE_PREPARED,     /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED            /* required params */
	    },
	    {
		(uint32_t)E_ITEM_DTT_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID,   /* action name */
		NULL,                                          	                 /* no action handler */
		MS_GRAPH_ID_PREPARE_VIDEO_ES_FILTER_AND_TPID,                     /* graph id to run */
		(uint32_t)E_ITEM_DTT_STATE_VIDEO_PREPARED,                   /* outcome state */
		(uint32_t)E_ITEM_DTT_STATE_VIDEO_DECODER_PREPARED,           /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED                           /* required params */
		},
	    {
		(uint32_t)E_ITEM_DTT_ACT_PREPARE_AUDIO_DECODER,  	   /* action name */
		NULL,                                          	   /* no action handler */
		MS_GRAPH_ID_PREPARE_AUDIO_DECODER,   /* graph id to run */
		(uint32_t)E_ITEM_DTT_STATE_AUDIO_DECODER_PREPARED,    /* outcome state */
		(uint32_t)E_ITEM_DTT_STATE_PREPARED,     /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED            /* required params */
		},
	    {
		(uint32_t)E_ITEM_DTT_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID,  /* action name */
		NULL,                                          	                 /* no action handler */
		MS_GRAPH_ID_PREPARE_AUDIO_ES_FILTER_AND_TPID,   /* graph id to run */
		(uint32_t)E_ITEM_DTT_STATE_AUDIO_PREPARED,    /* outcome state */
		(uint32_t)E_ITEM_DTT_STATE_AUDIO_DECODER_PREPARED,     /* required states */
		(uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED            /* required params */
		},
	    {
		(uint32_t)E_ITEM_DTT_ACT_FLUSH_BUFFERS,  /* action name */
		FlushBuffersActionHandlerCallback,            /* no action handler */
		MS_GRAPH_ID_INVALID,      		      /* graph id to run */
		0,					      /*outcome state */
	        0,                                            /* required states */
		0                                             /* required params */
	    },

	    {
		(uint32_t)E_ITEM_DTT_ACT_START_DECODING_VIDEO,/* action name */
		NULL,                                          	   /* no action handler */
		MS_GRAPH_ID_START_VIDEO_DECODER,               	   /* graph id to run */
		(uint32_t)E_ITEM_DTT_STATE_DECODING_VIDEO,    /* outcome state */
		(uint32_t)E_ITEM_DTT_STATE_VIDEO_DECODER_PREPARED,    /* required states */
		0                                                  /* required params */
	    },
	    {
		(uint32_t)E_ITEM_DTT_ACT_START_DECODING_AUDIO,/* action name */
		NULL,                                          	   /* no action handler */
		MS_GRAPH_ID_START_AUDIO_DECODER,               	   /* graph id to run */
		(uint32_t)E_ITEM_DTT_STATE_DECODING_AUDIO,    /* outcome state */
		(uint32_t)E_ITEM_DTT_STATE_AUDIO_DECODER_PREPARED,    /* required states */
		0                                                  /* required params */
	    }
	}
    }
#endif /* ENABLE_DTT  */

};


XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_ITEM_FILE_ID, "ITEM");

#ifdef ENABLE_TRANSCODING
const char ITEM::DRM_ERROR_NULL_PACKETS[188*4] = {0};
#endif

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*********************   API FOR ABOVE   ************************************/
/*===========================================================================*/
MS_STATUS ITEM::Init(void)
{
    MS_STATUS ms_status = MS_STATUS_OK;
#ifdef ENABLE_PVR
    MDI_SERVER_MetaRegRecordStartNotify (MetaRecordStartNfy);
#endif
    /*
      NOTE: no need to register for record stop notify - we do not wait for
      it anyhow. For more inforation see comments below about sending job
      undone for MS_JOB_ID_OPEN_METADATA_FOR_RECORD
     */

#ifdef LEGACY_MDI
    /* In fusion, record error notifications are not going through MS */
    MDI_SERVER_MetaRegRecordErrorNotify(MetaRecordErrorNfy);
#endif /* LEGACY_MDI */


#ifdef ENABLE_PVR
    ms_status = TRANSITION_CONTROLLER::Init();
#endif /* ENABLE_PVR */

#ifdef ENABLE_STREAM_TO_NETWORK
    ms_status = GW_TO_HORIZON_TRANSITION_CONTROLLER::Init();
#endif /*ENABLE_STREAM_TO_NETWORK*/

#if defined(ENABLE_STREAM_FROM_NETWORK) || defined(ENABLE_STREAM_TO_NETWORK)
    ms_status = COMMAND_HANDLER::Init();
#endif /* ENABLE_STREAM_FROM_NETWORK  || ENABLE_STREAM_TO_NETWORK */

    m_itemIsInitialized = XTRUE;
    return ms_status;
}
/*===========================================================================*/
void ITEM::Term(void)
{

#ifdef ENABLE_PVR
    TRANSITION_CONTROLLER::Term();
#endif /* ENABLE_PVR */

    memset(m_jobHandlers, 0, sizeof(m_jobHandlers));

    memset(m_filterInstanceJobHandlers, 0, sizeof(m_filterInstanceJobHandlers));

    memset(m_monitorHandlers, 0, sizeof(m_monitorHandlers));

    m_itemIsInitialized = XFALSE;

    return;
}

/*===========================================================================*/
MS_STATUS ITEM::DeclareMemory(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DeclareMemory");
    MS_STATUS ms_status = MS_STATUS_OK;

#ifdef MS_ENABLE_PLAY_FROM_NON_TS
    XLONG num_of_user_content_playbacks;
#endif

    XDEBUG_TRACE1_0("-IN");

    XLONG num_instances=0;
    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxItems",
					     &num_instances);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(num_instances >= 0);

#ifdef ENABLE_PVR
    if (num_instances > 0)
    {
	ms_status = TRANSITION_CONTROLLER::DeclareMemory(num_instances);
	MS_XERR_AB(ms_status == MS_STATUS_OK);
    }
    else
    {
        XDEBUG_WARN1_0("ENABLE_PVR is defined but MaxItems in the configuration file is set to 0");
    }
#endif

#ifdef MS_ENABLE_PLAY_FROM_NON_TS

    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxUserContentPlaybacks",
					       &num_of_user_content_playbacks);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    if (num_of_user_content_playbacks > 0)
    {
	ms_status = USER_CONTENT_TRANSITION_CONTROLLER::DeclareMemory(num_of_user_content_playbacks);
	MS_XERR_AB(ms_status == MS_STATUS_OK);
    }
    else
    {
	XDEBUG_WARN1_0("MS_ENABLE_PLAY_FROM_NON_TS is defined but MaxUserContentPlaybacks in the configuration file is set to 0");
    }

#endif
    LoadConfiguration();

#if defined(ENABLE_STREAM_FROM_NETWORK) || defined(ENABLE_STREAM_TO_NETWORK)
    if (MaxStreamsFromNetwork+ MaxPlaybacksToNetwork + MaxLiveToNetwork > 0)
    {
	XDEBUG_TRACE1_1("About to delcare memory of size : %d",
			MaxStreamsFromNetwork+ MaxPlaybacksToNetwork + MaxLiveToNetwork);
	ms_status = COMMAND_HANDLER::DeclareMemory ( MaxStreamsFromNetwork+ MaxPlaybacksToNetwork + MaxLiveToNetwork);
	MS_XERR_AB(ms_status == MS_STATUS_OK);
    }
    else
    {
        XDEBUG_WARN1_0("ENABLE_STREAM_FROM_NETWORK or ENABLE_STREAM_TO_NETWORK is declared but (MaxStreamsFromNetwork + MaxPlaybacksToNetwork + MaxLiveToNetwork) is set to 0 ");
    }

#endif /* ENABLE_STREAM_FROM_NETWORK  || ENABLE_STREAM_TO_NETWORK */


XDEBUG_EXIT_POINT:

    return ms_status;
}


/*===========================================================================*/
ITEM::ITEM(
        _in_ XCONNECTION                    xconnection,
        _in_ MS_XCON_TYPE                   xcon_type,
	_in_ MS_CONNECTION_ENCRYPTION_TYPE  encryption_type,
        _in_ ITEM_PARAMS                   *p_params,
        _in_ ITEM_EVENT_CB                  item_event_callback,
	_in_ TRACE_ASSOCIATION             *p_trace_association,
	_in_ ITEM	                   *p_linked_item)
{

    XDEBUG_DEFINE_FUNC_INFO("ITEM");
    MS_STATUS 		ms_status = MS_STATUS_OK;
#ifdef ENABLE_PVR
    REMUX_FILTER* 	p_remux;
    BUFFERPUMP_FILTER *p_bufferpump;
#endif
#if defined(ENABLE_STREAM_TO_NETWORK) && defined(MS_FUSION_LEGACY_SUPPORTED)
    DESCRAMBLER_FILTER* p_descrambler;
#endif /* defined(ENABLE_STREAM_TO_NETWORK) && defined(MS_FUSION_LEGACY_SUPPORTED) */
#ifdef ENABLE_TRANSCODING
    TRANSCODER_FILTER*  p_transcoder;
#endif
#ifdef ENABLE_STREAM_FROM_NETWORK
    ITEM_VARIABLE item_var;
#endif
#ifdef ENABLE_TRANSCODING
    MS_FILTER *p_position_filter_query = NULL ;
#endif


    /* must be done first thing, in order to facilitate XDEBUG */
    snprintf(m_self_association_context, MAX_SELF_ASSOCIATION_STRING, "hMC=0x%lx", xconnection);
    m_self_association_context[MAX_SELF_ASSOCIATION_STRING-1]=0;

    if (p_trace_association != NULL) {
	SetParentTraceAssociation(p_trace_association);
    }

    XDEBUG_TRACE1_2("-MS_VERSION- version: %s, profile: %s.",
		    MS_COMMON::GetVersionString(),
		    MS_COMMON::GetProfileString());

    MS_ASSERT(m_itemIsInitialized == XTRUE);

    /* sanity check */

    XDEBUG_TRACE1_2("-MS_API_ITEM- xcon=%lu, xcon_type=%d, ",
		    xconnection,
		    xcon_type);

    /* initialize object */
    m_xcon = xconnection;
    m_xcon_type = xcon_type;
    m_connection_encryption_type = encryption_type;
    m_params = *p_params;
    m_item_event_callback = item_event_callback;
    m_req_handler_fsm_state = E_ITEM_REQ_HANDLER_FSM_ST_IDLE;
    m_action_list_fsm_state = E_ITEM_ACTION_LIST_FSM_ST_IDLE;
    m_action_fsm_state = E_ITEM_ACTION_FSM_ST_IDLE;
    m_is_in_set_speed_sequence = XFALSE ;
    m_is_boundary_set = XFALSE ;
    m_is_truncate_segmented_download_in_power_cut_state = XFALSE ;
    memset(&m_get_edge_time_caller_info, 0, sizeof(GET_EDGE_TIME_CALLER_INFO));
    m_p_transition_controller = NULL;
    m_p_pos_filt = NULL;
    m_p_security = NULL;
    m_p_position_tracker = NULL;
    m_p_indexing_sync_filter = NULL;
    m_p_display_filter = NULL;
    m_p_vod_security = NULL;
    m_p_disk_dest = NULL;
    m_p_blob_injector = NULL;
    m_p_netdest_filter = NULL;
#ifdef ENABLE_DYNAMIC
    m_p_injection_limiter = NULL;
    m_p_esp_filter = NULL;
#endif
    m_is_horizontal_client = false;
    m_is_persistent_connection_enabled = false;
    m_http_response_error_status = MS_STATUS_NETWORK_IP_ERR_GONE;
    m_cmd_buffer_size 					= 0;

    memset(&m_rcc_settings, 0, sizeof(m_rcc_settings));

#if defined(ENABLE_STREAM_FROM_NETWORK) || defined(ENABLE_STREAM_TO_NETWORK)
    m_p_command_handler = NULL;
    m_is_while_canceling_command = XFALSE;
#endif /* defined(ENABLE_STREAM_FROM_NETWORK) || defined(ENABLE_STREAM_TO_NETWORK) */
    /* no cached error on init stage */
    m_cached_net_error = MS_STATUS_OK;
    m_in_drm_authorization_error = false;

    /* create the filter chain */
    ms_status = CHAINFCTRY::CreateChain(this,
                                       p_linked_item);

    XERR_GO(ms_status == MS_STATUS_OK);



    {
	m_p_transition_controller =
	    (TRANSITION_CONTROLLER*) MEMORY_MGR::malloc(sizeof(TRANSITION_CONTROLLER));

	/* @todo - add other filters as well
	   Note: display filter is not passed to transition controller since
	   all the filters below exist but the display chunk is replaced by
	   a net dest filter. To keep transition controller the same for
	   both connections, an interface giving the require APIs supported
	   by display chunk should be used. */

	if (m_xcon_type != MS_XCON_TYPE_PLAYBACK_TO_NETWORK)
	{
	    /* in playback ca to network we have security filter */
	    HandleCreateTransitionControllerAdvancedCase();
	}
	else
	{
	    /* in playback to network always use position tracker */
	    new(m_p_transition_controller) TRANSITION_CONTROLLER(this,
								 m_p_buffer_pump,
								 m_p_pos_filt,
								 m_p_position_tracker,
								 m_p_sink_filter);
	}

    }

    /* set initial item position */
    XI64Set(&(m_position_time64), &ms_zero64);
#ifdef ENABLE_TRANSCODING
	m_is_handling_pmt_change = false;
#endif /*ENABLE_TRANSCODING*/

    m_position_ref_point = MS_REF_POINT_START;
    /* set initial anchor time to invalid value. It will be updated
       as soon as we start displaying data (UNDERFLOW_RECOVERED) */
    m_track_position_time_enabled = XFALSE;
    m_track_position_time_paused = XFALSE;
    /*for mediashare we get the initial time position in open so we need to update item here  */
    if(m_xcon_type == MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER)
    {
        /* update initial position */
        m_position_time64 = m_params.pos.time_pos;
        XDEBUG_TRACE1_2("initial position in msec is[%ld,%lu] was set in item",
			MSUTILS::XI64Hi(&m_params.pos.time_pos),
			MSUTILS::XI64Low(&m_params.pos.time_pos));
    }

    /* init clock sync jitter */
    m_clocksync_jitter_set_on_client = 0;
    /* set the initial state */
    m_xcon_state_bit_map = GetInitialXconState();
    m_should_raise_initial_buffering_complete = false;

    /* This member will be set to true if a DRM authorization was already sent
       to the client in order to avoid sending the same notofocation again.
       Note: the member is relevant only to transcoding .*/
    m_drm_error_license_sent        = false;

#ifdef ENABLE_PVR
    /* as defualt, item should regsiter to error cb from remux,
       in case we have sharing - session will register itself against item */
    /* AKATZ, do we prefer to hold p_remux in item directly instead of using ITEM_GetFilter ? */
    p_remux = (REMUX_FILTER*)GetFilter(
	E_MS_FILTER_TYPE_REMUX);
    if(p_remux)
    {
	p_remux->RegisterErrorNfyCb(this,
				    ErrorNfyCallback);
    }



    {

    p_bufferpump = (BUFFERPUMP_FILTER*)GetFilter(
        E_MS_FILTER_TYPE_BUFFERPUMP);
    if(p_bufferpump)
    {
        p_bufferpump->RegisterErrorNfyCb(this,
                                         ErrorNfyCallback);

	p_bufferpump->RegisterEventNfyCb(this,
                                         EventNfyCallback);

	p_bufferpump->RegisterQueryReplyNfyCb(this,
					      QuaryReplyCallback);
    }
    }
#endif





XDEBUG_EXIT_POINT:
    return;

}

void ITEM::HandleCreateTransitionControllerAdvancedCase()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleCreateTransitionControllerAdvancedCase");
    MS_FILTER *p_position_filter_query = NULL ;

    if ( ( NULL != m_p_position_tracker ) && ( NULL != m_p_security ))
    {
        MS_ASSERT_ZERO("position tracker and security should be mutually exclusive" );
    }

    p_position_filter_query = (MS_FILTER*)m_p_security;

    if (m_p_position_tracker != NULL)
    {
        p_position_filter_query = (MS_FILTER*)m_p_position_tracker;
    }

    new(m_p_transition_controller) TRANSITION_CONTROLLER(this,
							 m_p_buffer_pump,
							 m_p_pos_filt,
							 p_position_filter_query,
							 m_p_sink_filter);

    if (p_position_filter_query == NULL)
    {
	XDEBUG_WARN1_0("position filter query is NULL");
    }
}

/*===========================================================================*/
ITEM::~ITEM()
{
    XDEBUG_DEFINE_FUNC_INFO("Destruct");


    /* make sure we are not doing anything */
    MS_ASSERT(m_action_list_fsm_state ==
		  E_ITEM_ACTION_LIST_FSM_ST_IDLE);

    /* make sure we are back in the initial state */
    MS_ASSERT(m_xcon_state_bit_map == GetInitialXconState());

    /* destroy chain */
    CHAINFCTRY::DestroyChain(this, m_p_source_filter);
#ifdef ENABLE_PVR
#ifdef MS_ENABLE_PLAY_FROM_NON_TS
    if(m_xcon_type == MS_XCON_TYPE_PLAY_USER_CONTENT)
    {
        m_user_content_transition_controller->~USER_CONTENT_TRANSITION_CONTROLLER();
    }
#endif
#endif /* ENABLE_PVR */

    if (m_xcon_type == MS_XCON_TYPE_STREAM_FROM_NETWORK)
    {
#ifdef ENABLE_STREAM_FROM_NETWORK

/*      COMMAND_HANDLER_Destruct(m_p_command_handler);  */
#endif
    }
    else
    {
#ifdef ENABLE_PVR
#ifdef ENABLE_STREAM_TO_NETWORK
	if ((m_xcon_type == MS_XCON_TYPE_PLAYBACK_TO_NETWORK) ||
            (m_xcon_type == MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK))
	{
	    if (m_p_transition_controller != NULL)
	    {
		m_p_transition_controller->DestructCommandHandler();
	    }
	}
	else
	{
	    if (m_p_command_handler != NULL)
	    {
		m_p_command_handler->~COMMAND_HANDLER();
		MEMORY_MGR::free(m_p_command_handler);
		m_p_command_handler = NULL;
	    }
	}
	if ((m_xcon_type == MS_XCON_TYPE_PLAYBACK_TO_NETWORK) ||
            (m_xcon_type == MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK) ||
            (m_xcon_type == MS_XCON_TYPE_LIVE_TO_NET))
	{
	    if(m_timer_for_run.IsSet() == XTRUE)
	    {
		m_timer_for_run.Cancel();
	    }

	    m_timer_for_run.~TIMER();
	}

#endif
	if(m_p_transition_controller != NULL)
	{
        m_p_transition_controller->~TRANSITION_CONTROLLER();
	}

#endif
    }
#ifdef ENABLE_DYNAMIC
    XDEBUG_ASSERT(!m_timer_pts_polling_for_frame_presented.IsSet());
    m_timer_pts_polling_for_frame_presented.~TIMER();
#endif

    /* if APP_INFO is set, distroy its objects */
    if (m_params.net_descriptors.net_params_bit_mask & E_ITEM_NET_PARAM_TYPE_NET_APP_INFO)
    {
	DestroyAppInfoObjects(&(m_params.net_descriptors.net_app_info));
    }

    /* set object to uninitialized */
//    memset(this, 0, sizeof(ITEM));
}

/*===========================================================================*/
void ITEM::UpdateParams(_in_ ITEM_PARAMS *p_params)
{
    XDEBUG_DEFINE_FUNC_INFO("UpdateParams");

    ITEM_REQ_HANDLER_FSM_EVENT event;

    XDEBUG_TRACE1_0("-MS_API_ITEM-");

    MS_ASSERT(p_params != NULL);

    /* fire a new update params request */
    event.type = E_ITEM_REQ_HANDLER_FSM_EV_TYPE_NEW_REQ;
    event.user_request.type = E_USER_REQ_TYPE_UPDATE_PARAMS;
    event.user_request.u.update_params.params = *p_params;

    RequestHandlerFsm(&event);
}

/*===========================================================================*/
void ITEM::RemoveParams(_in_ ITEM_PARAMS             *p_params)
{
	XDEBUG_DEFINE_FUNC_INFO("RemoveParams");

	ITEM_REQ_HANDLER_FSM_EVENT event;

	XDEBUG_TRACE1_0("-MS_API_ITEM-");

	MS_ASSERT(p_params != NULL);

	/* fire a new update params request */
	event.type = E_ITEM_REQ_HANDLER_FSM_EV_TYPE_NEW_REQ;
	event.user_request.type = E_USER_REQ_TYPE_REMOVE_PARAMS;
	event.user_request.u.update_params.params = *p_params;

	RequestHandlerFsm(&event);
}

/*===========================================================================*/
void ITEM::GetParams(_in_ ITEM_GET_PARAMS_CB  item_get_params_callback)
{
    XDEBUG_DEFINE_FUNC_INFO("GetParams");

    ITEM_REQ_HANDLER_FSM_EVENT event;

    XDEBUG_TRACE1_0("");

    MS_ASSERT(item_get_params_callback != NULL);

    /* fire a new update params request */
    event.type = E_ITEM_REQ_HANDLER_FSM_EV_TYPE_NEW_REQ;
    event.user_request.type = E_USER_REQ_TYPE_GET_PARAMS;
    event.user_request.u.get_params.callback = item_get_params_callback;

    RequestHandlerFsm(&event);
}

/*===========================================================================*/
MS_STATUS ITEM::StartMonitor (
    _in_ XULONG                          monitor_id,
    _in_ const ITEM_MONITOR_REQUEST     *p_monitor_request)
{
    XDEBUG_DEFINE_FUNC_INFO("StartMonitor");

    MS_STATUS                  ms_status = MS_STATUS_OK;
    HandleMonitorRequestFunc   handler = NULL;
    void                      *p_filter = NULL;

    MS_ASSERT((monitor_id !=0) && (p_monitor_request != XNULL));

    FindMonitorHandler(p_monitor_request->type,
		       &handler,
		       &p_filter);

    if (handler && p_filter)
    {
	/* call monitor handler function */
	ms_status = handler(
	    monitor_id,
	    E_MONITOR_OPERATION_START,
	    p_monitor_request,
	    p_filter);
    }
    else
    {
	MS_ASSERT_ZERO("Monitor handler not found!!");
	XERR_RAISE (ms_status, MS_STATUS_ERROR);
    }

XDEBUG_EXIT_POINT:

    XDEBUG_TRACE1_1("-MS_API_ITEM- returning %s",
		    MS_COMMON::StatusToString(ms_status));
    return (ms_status);
}

/*===========================================================================*/
MS_STATUS ITEM::StopMonitor (
    _in_ XULONG                          monitor_id,
    _in_ ITEM_MONITOR_TYPE               monitor_type)
{
    XDEBUG_DEFINE_FUNC_INFO("StopMonitor");

    MS_STATUS                  ms_status = MS_STATUS_OK;
    HandleMonitorRequestFunc   handler = NULL;
    void                      *p_filter = NULL;

    MS_ASSERT(monitor_id !=0);

    FindMonitorHandler(monitor_type,
		       &handler,
		       &p_filter);

    if (handler && p_filter)
    {
	/* call monitor handler function */
	ms_status = handler(
	    monitor_id,
	    E_MONITOR_OPERATION_STOP,
	    NULL,
	    p_filter);
    }
    else
    {
	MS_ASSERT_ZERO("Monitor handler not found!!");
	XERR_RAISE (ms_status, MS_STATUS_ERROR);
    }

XDEBUG_EXIT_POINT:

    XDEBUG_TRACE1_1("-MS_API_ITEM- returning %s",
		    MS_COMMON::StatusToString(ms_status));
    return (ms_status);
}

/*===========================================================================*/
void ITEM::DoActionList(
    _in_ const ITEM_ACTION_LIST	  *p_action_list,
    _in_ ITEM_PARAMS              *p_params,
    _in_ ITEM_ACTION_LIST_DONE_CB  callback)
{
    XDEBUG_DEFINE_FUNC_INFO("DoActionList");

    ITEM_REQ_HANDLER_FSM_EVENT event;

    XDEBUG_TRACE1_2(
	"%s action_list=%s",
	(IsGetAction(p_action_list)?
	 "-MS_GET_API_ITEM-":"-MS_API_ITEM-"),
	ItemActionListToString(p_action_list));

    /* fire a new do action list request */
    event.type = E_ITEM_REQ_HANDLER_FSM_EV_TYPE_NEW_REQ;
    event.user_request.type = E_USER_REQ_TYPE_DO_ACTION_LIST;
    event.user_request.u.do_action_list.action_list = *p_action_list;
    if (!p_params)
    {
	    memset(&event.user_request.u.do_action_list.params,
		   0,
		   sizeof (ITEM_PARAMS));
    }
    else
    {
	event.user_request.u.do_action_list.params = *p_params;
	}
    event.user_request.u.do_action_list.callback = callback;

    RequestHandlerFsm(&event);
}

/*===========================================================================*/
void ITEM::UndoActionList(
    _in_ const ITEM_ACTION_LIST	     *p_action_list,
    _in_ ITEM_ACTION_LIST_UNDONE_CB   callback)
{
    XDEBUG_DEFINE_FUNC_INFO("UndoActionList");

    ITEM_REQ_HANDLER_FSM_EVENT event;

    XDEBUG_TRACE1_2("%s action_list=%s",
		    (IsGetAction(p_action_list)?
		     "-MS_GET_API_ITEM-":"-MS_API_ITEM-"),
		    ItemActionListToString(p_action_list));
    /* fire a new do action list request */
    event.type = E_ITEM_REQ_HANDLER_FSM_EV_TYPE_NEW_REQ;
    event.user_request.type = E_USER_REQ_TYPE_UNDO_ACTION_LIST;
    event.user_request.u.undo_action_list.action_list = *p_action_list;
    event.user_request.u.undo_action_list.callback = callback;

    RequestHandlerFsm(&event);
}

/*===========================================================================*/
MS_CONNECTION_ENCRYPTION_TYPE ITEM::GetConnectionEncryptionType()
{
    XDEBUG_DEFINE_FUNC_INFO("GetConnectionEncryptionType");
    XDEBUG_ASSERT(m_connection_encryption_type != MS_CONNECTION_ENCRYPTION_TYPE_INVALID);

    return m_connection_encryption_type;
}

/**
 * @brief retrieve config file parameters.
 * @return status of the operation.
 *
 * @temporal synchronous, immediate
 */

MS_STATUS ITEM::LoadConfiguration()
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("LoadConfiguration");

    MS_STATUS ms_status = MS_STATUS_OK;
    /* @hack to pass compilation in project non of the define is used*/
    MS_XERR_AB(XTRUE);

#if defined(ENABLE_STREAM_FROM_NETWORK) || defined(ENABLE_STREAM_TO_NETWORK)

    ms_status = CONFIG_MGR_GetValueSignedInt32("NetworkInternalProtocolVersion",
					       &NetworkInternalProtocolVersion);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    XDEBUG_TRACE1_1("NetworkInternalProtocolVersion = %d", NetworkInternalProtocolVersion);

#endif /* defined(ENABLE_STREAM_FROM_NETWORK) || defined(ENABLE_STREAM_TO_NETWORK) */

#ifdef ENABLE_STREAM_TO_NETWORK
    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxLiveToNetwork",
					       &MaxLiveToNetwork);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(MaxLiveToNetwork > 0);

    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxPlaybacksToNetwork",
					       &MaxPlaybacksToNetwork);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(MaxPlaybacksToNetwork > 0);

    /* horizontal client timeout params */
    ms_status = CONFIG_MGR_GetValueSignedInt32("WaitForDisconnectionTimeout",
					       &HorizontalClientDisconnectionTimeout);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    ms_status = CONFIG_MGR_GetValueSignedInt32("HorizontalClientReconnectionTimeout",
					       &HorizontalClientReconnectionTimeout);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    ms_status = CONFIG_MGR_GetValueSignedInt32("RunLiveOrPlaybackToNetTimer",
					       &RunLiveOrPlaybackToNetTimer);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(RunLiveOrPlaybackToNetTimer > 0);
#endif /* ENABLE_STREAM_TO_NETWORK */

#ifdef ENABLE_STREAM_FROM_NETWORK

    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxStreamsFromNetwork",
					    &MaxStreamsFromNetwork);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(MaxStreamsFromNetwork > 0);
#endif /* ENABLE_STREAM_FROM_NETWORK */

#ifdef ENABLE_DYNAMIC
    ms_status = CONFIG_MGR_GetValueUnsignedInt32("PtsPollIntervalInMilliToRaiseFramePresentedEvent",
						 &PtsPollingIntervalInMilliToRaiseFramePresentedEvent);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    ms_status = CONFIG_MGR_GetValueUnsignedInt32("PtsToleranceOfFramePresentedEvent",
						 &PtsToleranceOfFramePresentedEvent);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
#endif

#ifdef ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK
/* Load HorizontalDemuxInputBufferSize188 */
    ms_status = CONFIG_MGR_GetValueSignedInt32("HorizontalDemuxInputBufferSize188",
					    &HorizontalDemuxInputBufferSize188);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    XDEBUG_TRACE1_1("HorizontalDemuxInputBufferSize188=%d",
		    HorizontalDemuxInputBufferSize188);
#endif

    ms_status = CONFIG_MGR_GetValueBool("UseVideoDecoderMpeg2IframeIndexing",
					&UseVideoDecoderMpeg2IframeIndexing);

    MS_XERR_AB(ms_status == MS_STATUS_OK);

    XDEBUG_TRACE1_1("UseVideoDecoderMpeg2IframeIndexing=%s",
		    XBOOL_TO_STRING(UseVideoDecoderMpeg2IframeIndexing));

    /* Load  UDPTimeout */
    ms_status = CONFIG_MGR_GetValueUnsignedInt32("UDPTimeout",
                                                 &UDPTimeout);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    XDEBUG_TRACE1_1("UDPTimeout=%d",
                    UDPTimeout);

    ms_status = CONFIG_MGR_GetValueUnsignedInt32("UDPIPTVTimeout",
                                                 &UDPIPTVTimeout);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    XDEBUG_TRACE1_1("UDPIPTVTimeout=%d",
                    UDPIPTVTimeout);


XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
void ITEM::UnsetBoundaries()
{
#ifdef ENABLE_PVR
    XDEBUG_DEFINE_FUNC_INFO("UnsetBoundaries");
    if ( NULL == m_p_pos_filt )
    {
	MS_ASSERT_ZERO("this function can't be called when pos filter is null");
    }
    else
    {
	if (XTRUE == m_is_boundary_set)
	{
	m_is_boundary_set = XFALSE ;
	m_p_pos_filt->UnsetBoundries();
	XDEBUG_TRACE1_1("unsetting boundaries for xcon=%d",m_xcon);
    }
    }
#endif
}

/*===========================================================================*/
void ITEM::SetUpperVirtualBoundary(XI64 time_pos,
				   XI64 packet_pos)
{
#ifdef ENABLE_PVR
    XDEBUG_DEFINE_FUNC_INFO("SetUpperVirtualBoundary");
    if ( NULL == m_p_pos_filt )
    {
	MS_ASSERT_ZERO("this function can't be called when pos filter is null");
    }
    else
    {
	m_is_boundary_set = XTRUE ;
	m_virtual_edge_of_file_time = time_pos;
	m_virtual_edge_of_file_packet_num = packet_pos ;
	m_p_pos_filt->SetUpperVirtualBoundary(time_pos, packet_pos);
	XDEBUG_TRACE1_5("setting upper boundary for xcon=%d, time=(%ld,%lu),packet=time=(%ld,%lu)",
                        m_xcon,
                        MSUTILS::XI64Hi(&time_pos),
                        MSUTILS::XI64Low(&time_pos),
                        MSUTILS::XI64Hi(&packet_pos),
                        MSUTILS::XI64Low(&packet_pos));
    }
#endif
}

/*===========================================================================*/
void ITEM::SetLowerVirtualBoundary(XI64 time_pos,
                 		   XI64 packet_pos)
{
#ifdef ENABLE_PVR
    XDEBUG_DEFINE_FUNC_INFO("SetLowerVirtualBoundary");
    if ( NULL == m_p_pos_filt )
    {
	MS_ASSERT_ZERO("this function can't be called when pos filter is null");
    }
    else
    {
	m_is_boundary_set = XTRUE ;
	m_virtual_edge_of_file_time = time_pos;
	m_virtual_edge_of_file_packet_num = packet_pos ;
	m_p_pos_filt->SetLowerVirtualBoundary(time_pos, packet_pos);
	XDEBUG_TRACE1_5("setting lower boundary for xcon=%d, time=(%ld,%lu),packet=time=(%ld,%lu)",
                        m_xcon,
                        MSUTILS::XI64Hi(&time_pos),
                        MSUTILS::XI64Low(&time_pos),
                        MSUTILS::XI64Hi(&packet_pos),
                        MSUTILS::XI64Low(&packet_pos));
    }
#endif
}

/*===========================================================================*/
void ITEM::GetEdgeTime(GET_EDGE_TIME_CB callback, void *p_user_data)
{
#ifdef ENABLE_PVR
    XDEBUG_DEFINE_FUNC_INFO("GetEdgeTime");
    if (m_get_edge_time_caller_info.callback != NULL)
    {
	XDEBUG_ASSERT_ZERO("item is currently busy with another get edge request");
	callback(MS_STATUS_ERROR, ms_zero64, ms_zero64,  p_user_data);
    }
    else
    {
    /* start request - save caller info */
	m_get_edge_time_caller_info.callback = callback ;
	m_get_edge_time_caller_info.p_user_data = p_user_data;
	XDEBUG_TRACE1_0("Calling MDI to get edge times");
	/* ignore range convert (set with zero) */
        MDI_SERVER_MetaGetEdgesAndRangeTimeAndPacket(GetRequestedEdgesTimeCB, this, m_meta_context,
						     META_ORIGIN_RECORD_BEGIN, ms_zero64, ms_zero64);
    }
#endif
}

/*===========================================================================*/
void ITEM::GetPacketTime(const XI64* p_relative_time, GET_PACKET_TIME_CB get_time_and_packet_cb)
{
#ifdef ENABLE_PVR
    XDEBUG_DEFINE_FUNC_INFO("GetPacketTime");
    if (m_get_packet_time_callback != NULL)
    {
	XDEBUG_ASSERT_ZERO("item is currently busy with another get packet time request");
    }
    else
    {
	m_get_packet_time_callback = get_time_and_packet_cb;
	MDI_SERVER_MetaMstConvertTime(GetPacketTimeCB, this, m_meta_context, META_ORIGIN_RECORD_BEGIN, *p_relative_time);
    }
#endif
}


/*===========================================================================*/
void ITEM::GetRequestedEdgesTimeCB(
    _in_ void *                 user_data,
    _in_ const MDI_SERVER_INFO  *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetRequestedEdgesTimeCB");
    MS_STATUS ms_status;
    ITEM*     p_item = (ITEM*)user_data;
    if (MS_META_SUCCESS == p_info->ms_meta_status)
    {
	XDEBUG_TRACE1_0("MDI returned successfully");
	ms_status = MS_STATUS_OK;
    }
    else
    {
	XDEBUG_ASSERT_ZERO("calling MDI failed");
	ms_status = MS_STATUS_ERROR;
    }
    p_item->m_get_edge_time_caller_info.callback(ms_status,
				p_info->u.edges_range_data.bof.time,
				p_info->u.edges_range_data.eof.time,
				p_item->m_get_edge_time_caller_info.p_user_data);

    /* finish request - clear caller info */
    memset(&p_item->m_get_edge_time_caller_info, 0, sizeof(GET_EDGE_TIME_CALLER_INFO));
}

/*===========================================================================*/
void ITEM::GetPacketTimeCB(
    _in_ void *                 user_data,
    _in_ const MDI_SERVER_INFO  *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetPacketTimeCB");
    if ((MS_META_SUCCESS == p_info->ms_meta_status) ||
	(MS_META_WARN_BEFORE_BEGIN == p_info->ms_meta_status) ||
	(MS_META_WARN_AFTER_END == p_info->ms_meta_status))
    {
	((ITEM*)user_data)->m_get_packet_time_callback(((ITEM*)user_data)->m_xcon,p_info->u.convert_data.new_time, p_info->u.convert_data.new_packet_num);
	((ITEM*)user_data)->m_get_packet_time_callback = NULL ;
    }
    else
    {
	XDEBUG_ASSERT_ZERO("calling metadata failed");
    }
}

void* ITEM::GetUserData()
{
    return m_p_user_data;
}

void ITEM::SetUserData(_in_ void* p_user_data)
{
    m_p_user_data = p_user_data;
}

void ITEM::SetSharedResourceCallbacks(_in_ void *p_user_data,
				      _in_ ERROR_NFY_CB error_callback,
				      _in_ EVENT_NFY_CB event_callback,
				      _in_ QUERY_REPLY_CB query_reply_cb)
{
 /*    XDEBUG_DEFINE_FUNC_INFO("SetSharedResourceErrorCallback"); */
    /*
      @note curently this mechanism is used only for remux filter [when sharing record
      and live to net] in the future this function should be changed to support other sharing types
    */
#ifdef ENABLE_PVR
    REMUX_FILTER* p_remux;
    BUFFERPUMP_FILTER* p_bufferpump;

    /* AKATZ, do we prefer to hold p_remux in item directly instead of using ITEM_GetFilter ? */
    p_remux = (REMUX_FILTER*)GetFilter(
	E_MS_FILTER_TYPE_REMUX);
    if(p_remux)
    {
	p_remux->RegisterErrorNfyCb(p_user_data,
				    error_callback);
    }

    if (m_xcon_type == MS_XCON_TYPE_PLAY_USER_CONTENT)
    {
#ifdef MS_ENABLE_PLAY_FROM_NON_TS
	m_p_vid_buffer_pump->RegisterErrorNfyCb(p_user_data,
						error_callback);
	m_p_aud_buffer_pump->RegisterErrorNfyCb(p_user_data,
						error_callback);
	m_p_sub_buffer_pump->RegisterErrorNfyCb(p_user_data,
						error_callback);

	m_p_vid_buffer_pump->RegisterEventNfyCb(p_user_data,
						event_callback);
	m_p_aud_buffer_pump->RegisterEventNfyCb(p_user_data,
						event_callback);
	m_p_sub_buffer_pump->RegisterEventNfyCb(p_user_data,
						event_callback);

	m_p_vid_buffer_pump->RegisterQueryReplyNfyCb(p_user_data,
						     query_reply_cb);
 	m_p_aud_buffer_pump->RegisterQueryReplyNfyCb(p_user_data,
 						     query_reply_cb);
	m_p_sub_buffer_pump->RegisterQueryReplyNfyCb(p_user_data,
						     query_reply_cb);
#endif
    }
    else
    {
    p_bufferpump = (BUFFERPUMP_FILTER*)GetFilter(
        E_MS_FILTER_TYPE_BUFFERPUMP);
    if(p_bufferpump)
    {
        p_bufferpump->RegisterErrorNfyCb(p_user_data,
                                         error_callback);
	p_bufferpump->RegisterEventNfyCb(p_user_data,
                                         event_callback);
	p_bufferpump->RegisterQueryReplyNfyCb(p_user_data,
					      query_reply_cb);
    }
    }
#endif

}


/*---------------------------------------------------------------------------*/
void ITEM::RequestHandlerFsm(
    _in_ ITEM_REQ_HANDLER_FSM_EVENT *p_event)
/*!<
  \Description: Handles user request, queueing request if ther item is
  currently busy with a previous request
  of actions.
  \Parameters:
  \- p_this : Pointer to this item
  \- p_event : Pointer to the event for the FSM
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("RequestHandlerFsm");

    /* sanity check */
    MS_ASSERT(
	(m_req_handler_fsm_state > E_ITEM_REQ_HANDLER_FSM_ST_INVALID) &&
	(m_req_handler_fsm_state < E_ITEM_REQ_HANDLER_FSM_ST_LAST));
    MS_ASSERT((p_event->type > E_ITEM_REQ_HANDLER_FSM_EV_TYPE_INVALID) &&
	      (p_event->type < E_ITEM_REQ_HANDLER_FSM_EV_TYPE_LAST));

    XDEBUG_TRACE2_2("Received event %s at state %s",
                    RequestHandlerFsmEventToString(p_event->type),
		    RequestHandlerFsmStateToString(m_req_handler_fsm_state));

    /* call the event handler */
    switch (p_event->type)
    {
	case E_ITEM_REQ_HANDLER_FSM_EV_TYPE_NEW_REQ:
	    RequestHandlerFsm_HandleNewRequestEvent(
		&p_event->user_request);
	    break;
	case E_ITEM_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE:
	    RequestHandlerFsm_HandleRequestCompletedEvent();
	    break;
	case E_ITEM_REQ_HANDLER_FSM_EV_TYPE_INVALID:
 	case E_ITEM_REQ_HANDLER_FSM_EV_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid event type");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void ITEM::RequestHandlerFsm_SetState(
    _in_ ITEM_REQ_HANDLER_FSM_STATE  new_state)
/*!<
  \Description: Sets the state in the request handler fsm.
  \Parameters:
  \- p_this : Pointer to this item
  \- new_state : the new state.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("RequestHandlerFsm_SetState");

    XDEBUG_TRACE2_2("Changing state from %s to %s",
                    RequestHandlerFsmStateToString(m_req_handler_fsm_state),
                    RequestHandlerFsmStateToString(new_state));

    m_req_handler_fsm_state = new_state;
}


/*---------------------------------------------------------------------------*/
void ITEM::RequestHandlerFsm_HandleNewRequestEvent(
    _in_ USER_REQUEST  *p_user_request)
/*!<
  \Description: Handles a new user request (do/undo list or update params).
  If the item is idle - the item will handle the request. Otherwise
  it will queue the request and will execute it once the current request is
  complete
  \Parameters:
  \- p_this : Pointer to this item
  \- p_user_request : Pointer to the user request
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("RequestHandlerFsm_HandleNewRequestEvent");

    int next_slot_in_q;

    switch (m_req_handler_fsm_state)
    {
	case E_ITEM_REQ_HANDLER_FSM_ST_IDLE:

	    /* change state */
	    RequestHandlerFsm_SetState(E_ITEM_REQ_HANDLER_FSM_ST_HANDLING_REQ);
	    /* execute request */
	    ExecuteRequest(p_user_request);
	    break;

	case E_ITEM_REQ_HANDLER_FSM_ST_HANDLING_REQ:
	case E_ITEM_REQ_HANDLER_FSM_ST_HANDLING_REQ_NEXT_QUEUED:
	    if (m_num_in_q == QUEUE_CAPACITY(this))
	    {
		MS_ASSERT_ZERO("ITEM queue is full - dropping request");
	    }
	    else
	    {
		/* add request to queue */
		next_slot_in_q =
		    (m_first_in_q + m_num_in_q) % QUEUE_CAPACITY(this);
		m_requests_q[next_slot_in_q] = *p_user_request;
		++m_num_in_q;
	    }

	    /* Move to next queued state in case we haven't already */
	    RequestHandlerFsm_SetState(E_ITEM_REQ_HANDLER_FSM_ST_HANDLING_REQ_NEXT_QUEUED);
	    break;

	case E_ITEM_REQ_HANDLER_FSM_ST_INVALID:
	case E_ITEM_REQ_HANDLER_FSM_ST_LAST:
	    MS_ASSERT_ZERO("Invalid state");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void ITEM::RequestHandlerFsm_HandleRequestCompletedEvent()
/*!<
  \Description: If there are no queued events - this will move the fsm to idle
  state. Otherwise will handle the next request in the queue.
  \Parameters:
  \- p_this : Pointer to this item
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("RequestHandlerFsm_HandleRequestCompletedEvent");

    USER_REQUEST *p_next_request;

    switch (m_req_handler_fsm_state)
    {
	case E_ITEM_REQ_HANDLER_FSM_ST_IDLE:
	    /* unexpected  */
	    MS_ASSERT_ZERO("This event is not exepcted at idle state");

	    /*
	       raise fatal error to notify about the problem.
	       We may have a missing request
	    */
	    FatalError(MS_STATUS_ERROR);
	    break;

	case E_ITEM_REQ_HANDLER_FSM_ST_HANDLING_REQ:
	    /* move to idle */
	    MS_ASSERT(m_num_in_q == 0);
	    RequestHandlerFsm_SetState(E_ITEM_REQ_HANDLER_FSM_ST_IDLE);
	    break;

	case E_ITEM_REQ_HANDLER_FSM_ST_HANDLING_REQ_NEXT_QUEUED:
	    /* pop the next request from queue */
	    MS_ASSERT(m_num_in_q > 0);

	    /* pop the next request */
	    p_next_request = &m_requests_q[m_first_in_q];
	    --m_num_in_q;
	    ++m_first_in_q;
	    if (m_first_in_q == QUEUE_CAPACITY(this))
	    {
		m_first_in_q = 0;
	    }

	    /* if this was the last request in queue - change state */
	    if (m_num_in_q == 0)
	    {
		RequestHandlerFsm_SetState(E_ITEM_REQ_HANDLER_FSM_ST_HANDLING_REQ);
	    }

	    /* execute the request */
	    ExecuteRequest(p_next_request);
	    break;

	case E_ITEM_REQ_HANDLER_FSM_ST_INVALID:
	case E_ITEM_REQ_HANDLER_FSM_ST_LAST:
	    MS_ASSERT_ZERO("Invalid state");
	    break;
    }
}


/*---------------------------------------------------------------------------*/
void ITEM::ActionListFsm(
    _in_ ITEM_ACTION_LIST_FSM_EVENT *p_event)
/*!<
  \Description: Handles doing/undoing a list of actions.
  of actions.
  \Parameters:
  \- p_this : Pointer to this item
  \- p_event : Pointer to the event for the action list FSM
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ActionListFsm");

    /* sanity check */
    MS_ASSERT(
	(m_action_list_fsm_state > E_ITEM_ACTION_LIST_FSM_ST_INVALID) &&
	(m_action_list_fsm_state < E_ITEM_ACTION_LIST_FSM_ST_LAST));
    MS_ASSERT((p_event->type > E_ITEM_ACTION_LIST_FSM_EV_TYPE_INVALID) &&
	      (p_event->type < E_ITEM_ACTION_LIST_FSM_EV_TYPE_LAST));

    XDEBUG_TRACE2_2("Received event %s at state %s",
                    ActionListFsmEventToString(p_event->type),
		    ActionListFsmStateToString(m_action_list_fsm_state));

    /* call the event handler */
    switch (p_event->type)
    {
	case E_ITEM_ACTION_LIST_FSM_EV_TYPE_UPDATE_PARAMS:
	    ActionListFsm_HandleUpdateParamsEvent(p_event->u.update_params_event.p_params);
	    break;
	case E_ITEM_ACTION_LIST_FSM_EV_TYPE_REMOVE_PARAMS:
		ActionListFsm_HandleRemoveParamsEvent(
			p_event->u.update_params_event.p_params);
		break;
	case E_ITEM_ACTION_LIST_FSM_EV_TYPE_GET_PARAMS:
	    ActionListFsm_HandleGetParamsEvent(p_event->u.get_params_event.callback);
	    break;
	case E_ITEM_ACTION_LIST_FSM_EV_TYPE_DO:
	    ActionListFsm_HandleDoEvent(
		p_event->u.do_event.p_action_list,
		p_event->u.do_event.p_params,
		p_event->u.do_event.callback);
	    break;

	case E_ITEM_ACTION_LIST_FSM_EV_TYPE_UNDO:
	    ActionListFsm_HandleUndoEvent(
		p_event->u.undo_event.p_action_list,
		p_event->u.undo_event.callback);
	    break;

	case E_ITEM_ACTION_LIST_FSM_EV_TYPE_ACTION_DONE:
	    ActionListFsm_HandleActionDoneEvent(
		p_event->u.action_done_event.action_id,
		p_event->u.action_done_event.p_out_params,
		p_event->u.action_done_event.result);
	    break;

	case E_ITEM_ACTION_LIST_FSM_EV_TYPE_ACTION_UNDONE:
	    ActionListFsm_HandleActionUndoneEvent(
		p_event->u.action_undone_event.action_id,
		p_event->u.action_undone_event.result);
	    break;

	case E_ITEM_ACTION_LIST_FSM_EV_TYPE_INVALID:
 	case E_ITEM_ACTION_LIST_FSM_EV_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid event type");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void ITEM::ActionListFsm_SetState(_in_ ITEM_ACTION_LIST_FSM_STATE  new_state)
/*!<
  \Description: Sets the state in the action list fsm.
  \Parameters:
  \- p_this : Pointer to this item
  \- new_state : the new state.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ActionListFsm_SetState");

    XDEBUG_TRACE2_2("Changing state from %s to %s",
                    ActionListFsmStateToString(m_action_list_fsm_state),
                    ActionListFsmStateToString(new_state));

    m_action_list_fsm_state = new_state;
}


/*---------------------------------------------------------------------------*/
void ITEM::ActionListFsm_HandleUpdateParamsEvent(_in_  ITEM_PARAMS   *p_params)
/*!<
  \Description: Handles the request to update the item params. Only allowed
  in idle state.
  \Parameters:
  \- p_this : Pointer to this item
  \- p_params : The parameter that need to be updated.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ActionListFsm_HandleUpdateParamsEvent");

    ITEM_REQ_HANDLER_FSM_EVENT event;

    switch (m_action_list_fsm_state)
    {
	case E_ITEM_ACTION_LIST_FSM_ST_IDLE:
	    /* merge the params */
	    MergeParams(&m_params, p_params);

	    /* send req complete event */
	    event.type = E_ITEM_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE;
	    RequestHandlerFsm(&event);
	    break;
	case E_ITEM_ACTION_LIST_FSM_ST_DOING:
	case E_ITEM_ACTION_LIST_FSM_ST_ERROR:
	case E_ITEM_ACTION_LIST_FSM_ST_UNDOING:
	    MS_ASSERT_ZERO("Cannot update item params when doing or "
			   "undoing actions");
	    break;
	case E_ITEM_ACTION_LIST_FSM_ST_INVALID:
	case E_ITEM_ACTION_LIST_FSM_ST_LAST:
	    MS_ASSERT_ZERO("Invalid state");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void ITEM::ActionListFsm_HandleRemoveParamsEvent(
	_in_  ITEM_PARAMS   *p_params)
	/*!<
	\Description: Handles the request to remove the item params. Only allowed
	in idle state.
	\Parameters:
	\- p_this : Pointer to this item
	\- p_params : The parameter that need to be updated.
	\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC_INFO("ActionListFsm_HandleRemoveParamsEvent");

	ITEM_REQ_HANDLER_FSM_EVENT event;

	switch (m_action_list_fsm_state)
	{
	case E_ITEM_ACTION_LIST_FSM_ST_IDLE:
		/* merge the params */
		UnMergeParams(&m_params, p_params);

		/* send req complete event */
		event.type = E_ITEM_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE;
		RequestHandlerFsm(&event);
		break;
	case E_ITEM_ACTION_LIST_FSM_ST_DOING:
	case E_ITEM_ACTION_LIST_FSM_ST_ERROR:
	case E_ITEM_ACTION_LIST_FSM_ST_UNDOING:
		MS_ASSERT_ZERO("Cannot update item params when doing or "
			"undoing actions");
		break;
	case E_ITEM_ACTION_LIST_FSM_ST_INVALID:
	case E_ITEM_ACTION_LIST_FSM_ST_LAST:
		MS_ASSERT_ZERO("Invalid state");
		break;
	}
}

/*---------------------------------------------------------------------------*/
void ITEM::ActionListFsm_HandleGetParamsEvent(_in_  ITEM_GET_PARAMS_CB  callback)
/*!<
  \Description: Handles the request to params that was preciously set in item.
  \Parameters:
  \- p_this : Pointer to this item
  \- callback : callback to return the params to caller.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ActionListFsm_HandleGetParamsEvent");

    ITEM_REQ_HANDLER_FSM_EVENT event;
    ITEM_PARAMS                retrieved_params;
    MS_STATUS                  ms_status = MS_STATUS_OK;

    /* start with empty retrieved params */
    memset(&retrieved_params, 0, sizeof(ITEM_PARAMS));

    switch (m_action_list_fsm_state)
    {
	case E_ITEM_ACTION_LIST_FSM_ST_IDLE:
	    memcpy(&retrieved_params,
		   &m_params,
		   sizeof(ITEM_PARAMS));
	    break;
	case E_ITEM_ACTION_LIST_FSM_ST_DOING:
	case E_ITEM_ACTION_LIST_FSM_ST_ERROR:
	case E_ITEM_ACTION_LIST_FSM_ST_UNDOING:
	    MS_ASSERT_ZERO("Cannot update item params when doing or "
			   "undoing actions");
	    break;
	case E_ITEM_ACTION_LIST_FSM_ST_INVALID:
	case E_ITEM_ACTION_LIST_FSM_ST_LAST:
	    MS_ASSERT_ZERO("Invalid state");
	    break;
    }

    /* notify user operation complete*/
    if (callback)
    {
	callback(this,
		 &retrieved_params,
		 ms_status);
    }

    /* send req complete event */
    event.type = E_ITEM_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE;
    /* As the below might perform addtional actions if pending in Q we should
       call it only after the callbac. as the user might be confused. see CQ 415863.*/

    RequestHandlerFsm(&event);

}

/*---------------------------------------------------------------------------*/
void ITEM::ActionListFsm_HandleDoEvent(
    _in_ ITEM_ACTION_LIST           *p_action_list,
    _in_ ITEM_PARAMS     	    *p_params,
    _in_ ITEM_ACTION_LIST_DONE_CB     callback)
/*!<
  \Description: Handles the request to do a list of actions.
  Only allowed in idle state. If one of the action returns an error, the
  action list fsm will undo the action already done and will then raise the
  error.
  \Parameters:
  \- p_this : Pointer to this item
  \- p_action_list : the list of actions to do
  \- p_params : The parameter supplied by the client for doing this action list.
  \- callback : callback function to be called when the item finished doing the
  set
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ActionListFsm_HandleDoEvent");

    switch (m_action_list_fsm_state)
    {
	case E_ITEM_ACTION_LIST_FSM_ST_IDLE:
	    /* store the request */
	    m_current_action_id_list = p_action_list->actions_bit_map;
	    m_done_callback = callback;
	    m_completed_action_id_list = 0;

	    if (m_current_action_id_list)
	    {
	    /* merge the params */
	    MergeParams(&m_params, p_params);

/* 	    /\* start with empty out params *\/ */
/* 	    memset(&m_out_params, 0, sizeof(ITEM_PARAMS)); */

	    /* start out_parmams with our in_params, to handle graphs that can't
	       change the params during operation */
	    m_out_params = m_params;

	    /* change state */
	    ActionListFsm_SetState(E_ITEM_ACTION_LIST_FSM_ST_DOING);

	    /* Start doing the set */
	    DoNextActionInList();
	    }
	    else
	    {
		/* no action in action-list. This is possible when nothing should actually be done per this API-request,
		   but still the request should be queued inside Item's queue in order to preserve the correct ordering of subsequent requests */
		CompleteDoingActionList();
	    }
	    break;

	case E_ITEM_ACTION_LIST_FSM_ST_DOING:
	case E_ITEM_ACTION_LIST_FSM_ST_ERROR:
	case E_ITEM_ACTION_LIST_FSM_ST_UNDOING:
	    MS_ASSERT_ZERO("ITEM does not handle more than one client "
			   "request at a time");
	    /* raise error */
	    callback(this,
		     p_action_list,
		     NULL,
		     MS_STATUS_NOT_ALLOWED);
	    break;
	case E_ITEM_ACTION_LIST_FSM_ST_INVALID:
	case E_ITEM_ACTION_LIST_FSM_ST_LAST:
	    MS_ASSERT_ZERO("Invalid state");
	    break;
    }
}


/*---------------------------------------------------------------------------*/
void ITEM::ActionListFsm_HandleUndoEvent(
    _in_ ITEM_ACTION_LIST            *p_action_list,
    _in_ ITEM_ACTION_LIST_UNDONE_CB   callback)
/*!<
  \Description: Handles the request to undo the given list of actions. Only
  allowed in idle state.
  \Parameters:
  \- p_this : Pointer to this item
  \- p_action_list : The list of actions to undo
  \- callback : Callback function to call when all actions in the list are
                undone.
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ActionListFsm_HandleUndoEvent");

    switch (m_action_list_fsm_state)
    {
	case E_ITEM_ACTION_LIST_FSM_ST_IDLE:
	    /* store the request */
	    m_current_action_id_list = p_action_list->actions_bit_map;
	    m_undone_callback = callback;
	    m_completed_action_id_list = 0;

	    if (m_current_action_id_list)
	    {
	    /* change state */
	    ActionListFsm_SetState(E_ITEM_ACTION_LIST_FSM_ST_UNDOING);

	    /* Start doing the set */
	    UndoNextActionInList();
	    }
	    else
	    {
		/* no action in action-list. This is possible when nothing should actually be done per this API-request,
		   but still the request should be queued inside Item's queue in order to preserve the correct ordering of subsequent requests */
		ActionListFsm_SetState(E_ITEM_ACTION_LIST_FSM_ST_UNDOING);
		CompleteUndoingActionList();
	    }
	    break;
	case E_ITEM_ACTION_LIST_FSM_ST_DOING:
	case E_ITEM_ACTION_LIST_FSM_ST_ERROR:
	case E_ITEM_ACTION_LIST_FSM_ST_UNDOING:
	    MS_ASSERT_ZERO("ITEM does not handle more than one client "
			   "request at a time");

	    /* TODO: add result to undo and send this callback with error */
	    callback(this,
		     p_action_list,
		     MS_STATUS_NOT_ALLOWED);
	    break;
	case E_ITEM_ACTION_LIST_FSM_ST_INVALID:
	case E_ITEM_ACTION_LIST_FSM_ST_LAST:
	    MS_ASSERT_ZERO("Invalid state");
	    break;
    }
}


/*---------------------------------------------------------------------------*/
void ITEM::ActionListFsm_HandleActionDoneEvent(
    _in_ uint32_t     action_id,
    _in_ ITEM_PARAMS *p_out_params,
    _in_ MS_STATUS    result)
/*!<
  \Description: Handles an action done event. If all actions in the list are
  done - will raise callback to the client. Otherwise will continue to
  do the rest of the actions that the client requested. If an error occured,
  will start undoing the action that were already done.
  This event is only expected in DOING state.
  \Parameters:
  \- p_this : Pointer to this item
  \- action_id : Id of the action that is done
  \- p_out_params : Out parameters of the action that has been done.
  \- result : the result of the do operation.
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ActionListFsm_HandleActionDoneEvent");

    switch (m_action_list_fsm_state)
    {
	case E_ITEM_ACTION_LIST_FSM_ST_DOING:
	    /* if action completed successfully */
	    if (result == MS_STATUS_OK)
	    {
		/* mark the action id as completed */
		m_completed_action_id_list |= action_id;

		/* merge out params */

		MergeParams(&m_out_params, p_out_params);

		/* check if we still have work to do */
		if (m_current_action_id_list !=
		    m_completed_action_id_list)
		{
		    /* continue to do next action */
		    DoNextActionInList();
		}
		else /* we are finished doing */
		{
		    CompleteDoingActionList();
		}
	    }
	    else
	    {
		/* enter error state */
		ActionListFsm_SetState(E_ITEM_ACTION_LIST_FSM_ST_ERROR);

		/* Save error */
		m_error_status = result;

		/* we need to undo the actions that we already did */
		m_completed_action_id_list =
		    m_current_action_id_list &
		    ~m_completed_action_id_list;

		/* check if we still have work to do */
		if (m_current_action_id_list !=
		    m_completed_action_id_list)
		{
		    /* continue to undo the next action */
		    UndoNextActionInList();
		}
		else /* we are finished undoing*/
		{
		    CompleteUndoingActionList();
		}
	    }
	    break;
	case E_ITEM_ACTION_LIST_FSM_ST_ERROR:
	    MS_ASSERT_ZERO("ActionDone is not expected to arrive at error "
			   "state, only ActionUndone event should arrive");
	    break;
	case E_ITEM_ACTION_LIST_FSM_ST_UNDOING:
	    MS_ASSERT_ZERO("ActionDone is not expected to arrive when "
			   "undoing an action set");
	    break;
	case E_ITEM_ACTION_LIST_FSM_ST_IDLE:
	    MS_ASSERT_ZERO("ActionDone event is not expected at idle state");
	    break;
	case E_ITEM_ACTION_LIST_FSM_ST_INVALID:
	case E_ITEM_ACTION_LIST_FSM_ST_LAST:
	    MS_ASSERT_ZERO("Invalid state");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void ITEM::ActionListFsm_HandleActionUndoneEvent(
    _in_ uint32_t   action_id,
    _in_ MS_STATUS  result)
/*!<
  \Description: Handles an action undone event. If not all actions were undone,
  will continue to undo the next action.

  If all actions were undone and
  the fsm is undoing action due to client request, will call the callback
  to the client saying that the undo request is complete.
  otherwise, the fsm should be undoing actions as a result of an error while
  doing actions. In this case the fsm will return a callback saying that the
  do request has failed.

  Only expected in UNDOING or ERROR state.

  \Parameters:
  \- p_this : Pointer to this item
  \- action_id : ID of the action that was undone.
  \- result : result of the request to undo the action list.
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ActionListFsm_HandleActionUndoneEvent");

    switch (m_action_list_fsm_state)
    {
	case E_ITEM_ACTION_LIST_FSM_ST_UNDOING:
	case E_ITEM_ACTION_LIST_FSM_ST_ERROR:
	    /* mark the action id as completed */
	    m_completed_action_id_list |= action_id;

	    /* if we have an error - store it */
	    if (result != MS_STATUS_OK)
	    {
		m_error_status =
		    MORE_SEVERE_ERROR(m_error_status, result);
	    }

	    /* check if we still have work to do */
	    if (m_current_action_id_list !=
		m_completed_action_id_list)
	    {
		/* continue to undo the next action */
		UndoNextActionInList();
	    }
	    else /* we are done */
	    {
		CompleteUndoingActionList();
	    }
	    break;
	case E_ITEM_ACTION_LIST_FSM_ST_DOING:
	    MS_ASSERT_ZERO("ActionUndone event is not expected at doing set state");
	    break;
	case E_ITEM_ACTION_LIST_FSM_ST_IDLE:
	    MS_ASSERT_ZERO("ActionUndone event is not expected at idle state");
	    break;
	case E_ITEM_ACTION_LIST_FSM_ST_INVALID:
	case E_ITEM_ACTION_LIST_FSM_ST_LAST:
	    MS_ASSERT_ZERO("Invalid state");
	    break;
    }
}





/*---------------------------------------------------------------------------*/
void ITEM::ActionFsm(
    _in_ ITEM_ACTION_FSM_EVENT *p_event)
/*!<
  \Description: FSM of that handles a single action being done or undone.
  \Parameters:
  \- p_this : Pointer to this item
  \- p_event : Pointer to the event to the FSM
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ActionFsm");

    /* sanity check */
    MS_ASSERT(
	(m_action_fsm_state > E_ITEM_ACTION_FSM_ST_INVALID) &&
	(m_action_fsm_state < E_ITEM_ACTION_FSM_ST_LAST));
    MS_ASSERT((p_event->type > E_ITEM_ACTION_FSM_EV_TYPE_INVALID) &&
	      (p_event->type < E_ITEM_ACTION_FSM_EV_TYPE_LAST));

    XDEBUG_TRACE2_3("this= %#x received event %s at state %s", this,
                    ActionFsmEventToString(p_event->type),
		    ActionFsmStateToString(m_action_fsm_state));

    /* call the event handler */
    switch (p_event->type)
    {
	case E_ITEM_ACTION_FSM_EV_TYPE_DO:
	    ActionFsm_HandleDoEvent(p_event->u.do_event.action_id);
	    break;
	case E_ITEM_ACTION_FSM_EV_TYPE_UNDO:
	    ActionFsm_HandleUndoEvent(p_event->u.undo_event.action_id);
	    break;
	case E_ITEM_ACTION_FSM_EV_TYPE_DONE:
	    ActionFsm_HandleDoneEvent(p_event->u.done_event.p_out_params,
				     p_event->u.done_event.result);
	    break;
	case E_ITEM_ACTION_FSM_EV_TYPE_UNDONE:
	    ActionFsm_HandleUndoneEvent(p_event->u.undone_event.result);
	    break;
	case E_ITEM_ACTION_FSM_EV_TYPE_INVALID:
 	case E_ITEM_ACTION_FSM_EV_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid event type");
	    break;
    }
}



/*---------------------------------------------------------------------------*/
void ITEM::ActionFsm_SetState(_in_ ITEM_ACTION_FSM_STATE  new_state)

/*!<
  \Description: Sets the state in the Action fsm.
  \Parameters:
  \- p_this : Pointer to this item
  \- new_state : the new state.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ActionFsm_SetState");

    XDEBUG_TRACE2_2("Changing state from %s to %s",
                    ActionFsmStateToString(m_action_fsm_state),
                    ActionFsmStateToString(new_state));

    m_action_fsm_state = new_state;
}


/*---------------------------------------------------------------------------*/
void ITEM::ActionFsm_HandleDoEvent(
    _in_ uint32_t  action_id)
/*!<
  \Description: Handles a request to do the action with the given ID. Only
  allowed in idle state
  \Parameters:
  \- p_this : Pointer to this item.
  \- action_id : ID of the action to do.
  \Temporal Properties: Asynchronous, Immediate
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ActionFsm_HandleDoEvent");

    ITEM_ACTION_LIST_FSM_EVENT event;

    XDEBUG_TRACE2_1("action=%s",
		    ItemActionIDToString(m_xcon_type, action_id));

    switch (m_action_fsm_state)
    {
	case E_ITEM_ACTION_FSM_ST_IDLE:

	    /* make if can do the action */
	    if (!CanDoAction(action_id))
	    {
		/* return action done error */
		MS_ASSERT_ZERO("Cannot do action");
		event.type = E_ITEM_ACTION_LIST_FSM_EV_TYPE_ACTION_DONE;
		event.u.action_done_event.action_id = action_id;
		event.u.action_done_event.p_out_params = NULL;
		event.u.action_done_event.result = MS_STATUS_NOT_ALLOWED;
		ActionListFsm(&event);
	    }
	    else /* can do action */
	    {
		/* store request */
		m_current_action_id = action_id;

		/* change state */
		ActionFsm_SetState(E_ITEM_ACTION_FSM_ST_DOING);

		/* do the action */
		DoAction(action_id);
	    }
	    break;

	case E_ITEM_ACTION_FSM_ST_DOING:
	case E_ITEM_ACTION_FSM_ST_ERROR:
	case E_ITEM_ACTION_FSM_ST_UNDOING:
	    MS_ASSERT_ZERO("Do action not expected at this state ");

	    /* Not allowed in these states - return action done error */
	    event.type = E_ITEM_ACTION_LIST_FSM_EV_TYPE_ACTION_DONE;
	    event.u.action_done_event.action_id = action_id;
	    event.u.action_done_event.p_out_params = NULL;
	    event.u.action_done_event.result = MS_STATUS_NOT_ALLOWED;
	    ActionListFsm(&event);
	    break;

	case E_ITEM_ACTION_FSM_ST_INVALID:
	case E_ITEM_ACTION_FSM_ST_LAST:
	    MS_ASSERT_ZERO("Invalid state");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void ITEM::ActionFsm_HandleUndoEvent(
    _in_ uint32_t  action_id)
/*!<
  \Description: Handles a request to undo the action with the given ID. Only
  allowed in idle state.

  \Parameters:
  \- p_this : Pointer to this item
  \- action_id : ID of the action to undo.
  \Temporal Properties: Asynchronous, Immediate
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ActionFsm_HandleUndoEvent");

    ITEM_ACTION_LIST_FSM_EVENT event;

    XDEBUG_TRACE2_1("action=%s",
		    ItemActionIDToString(m_xcon_type, action_id));

    switch (m_action_fsm_state)
    {
	case E_ITEM_ACTION_FSM_ST_IDLE:

	    /* if does need to undo the action */
	    if (!NeedToUndoAction(action_id))
	    {
		/* Nothing to undo - return action undone */
		event.type = E_ITEM_ACTION_LIST_FSM_EV_TYPE_ACTION_UNDONE;
		event.u.action_undone_event.action_id = action_id;
 		event.u.action_undone_event.result = MS_STATUS_OK;
		ActionListFsm(&event);
	    }
	    else if (!CanUndoAction(action_id)) /* if cannot
							   undo the action */
	    {
		/* return error */
		MS_ASSERT_ZERO("Cannot undo action");
		event.type = E_ITEM_ACTION_LIST_FSM_EV_TYPE_ACTION_UNDONE;
		event.u.action_undone_event.action_id = action_id;
		event.u.action_undone_event.result = MS_STATUS_NOT_ALLOWED;
		ActionListFsm(&event);
	    }
	    else /* otherwise continue to undo the action */
	    {
		/* Store the action and the callback */
		m_current_action_id = action_id;

		/* change state */
		ActionFsm_SetState(E_ITEM_ACTION_FSM_ST_UNDOING);

		/* Undo the action */
		UndoAction(action_id);
	    }

	    break;
	case E_ITEM_ACTION_FSM_ST_DOING:
	case E_ITEM_ACTION_FSM_ST_ERROR:
	case E_ITEM_ACTION_FSM_ST_UNDOING:
	    MS_ASSERT_ZERO("Do action not expected at this state ");

	    /* return  error */
	    event.type = E_ITEM_ACTION_LIST_FSM_EV_TYPE_ACTION_UNDONE;
	    event.u.action_undone_event.action_id = action_id;
 	    event.u.action_undone_event.result = MS_STATUS_NOT_ALLOWED;
	    ActionListFsm(&event);
	    break;

	case E_ITEM_ACTION_FSM_ST_INVALID:
	case E_ITEM_ACTION_FSM_ST_LAST:
	    MS_ASSERT_ZERO("Invalid state");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void ITEM::ActionFsm_HandleDoneEvent(
    _in_ ITEM_PARAMS *p_out_params,
    _in_ MS_STATUS    result)
/*!<
  \Description: Handles action done event. If the action was done successfully,
  will raise the event to the Main fsm. Otherwise, will enter error state
  and will undo the action to clean up the mess.
  \Parameters:
  \- p_this : Pointer to this item.
  \- p_out_params : Out parameters of the action that has been done.
  \- result : result of the do operation.
  \Temporal Properties: Asynchronous, Immediate
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ActionFsm_HandleDoneEvent");

    ITEM_ACTION_LIST_FSM_EVENT event;
    uint32_t graph_index;
    uint32_t graph_id;

    switch (m_action_fsm_state)
    {
	case E_ITEM_ACTION_FSM_ST_DOING:
	    /* if successfully did the action */
	    if (result == MS_STATUS_OK)
	    {
		/* Update state */
		m_xcon_state_bit_map |=
		    ActionIDToOutcomeID(m_xcon_type,
					m_current_action_id);
		/* go back to idle */
		ActionFsm_SetState(E_ITEM_ACTION_FSM_ST_IDLE);
		/* raise the event ot he action list fsm */
		event.type = E_ITEM_ACTION_LIST_FSM_EV_TYPE_ACTION_DONE;
		event.u.action_done_event.action_id = m_current_action_id;
		event.u.action_done_event.p_out_params = p_out_params;
		event.u.action_done_event.result = result;
		ActionListFsm(&event);
	    }
	    else /* error doing the action */
	    {
		/* Note there's either graph or job handler - not both */
		/* if there's a graph undo it otherwise raise the error */
		graph_id = ActionIDToGraphID(m_xcon_type, m_current_action_id);
		if (graph_id != MS_GRAPH_ID_INVALID)
		{
		    /* store the result and enter error state */
		    m_error_status = result;
		    ActionFsm_SetState(E_ITEM_ACTION_FSM_ST_ERROR);

		    /* Undo the mess */
		    graph_index = ActionIDToGraphIndex(m_xcon_type,
						       m_current_action_id);
		    m_current_graph_index = graph_index;
		    UndoGraph(graph_index);
		}
		else /* no need to call job handler - just return error */
		{
		    /* go back to idle */
		    ActionFsm_SetState(E_ITEM_ACTION_FSM_ST_IDLE);

		    /* raise the error event to the action list fsm */
		    event.type = E_ITEM_ACTION_LIST_FSM_EV_TYPE_ACTION_DONE;
		    event.u.action_done_event.action_id = m_current_action_id;
		    event.u.action_done_event.p_out_params = NULL;
		    event.u.action_done_event.result = result;
		    ActionListFsm(&event);
		}
	    }
	    break;

	case E_ITEM_ACTION_FSM_ST_IDLE:
	case E_ITEM_ACTION_FSM_ST_ERROR:
	case E_ITEM_ACTION_FSM_ST_UNDOING:
	    MS_ASSERT_ZERO("Done event not expected at this state");
	    break;

	case E_ITEM_ACTION_FSM_ST_INVALID:
	case E_ITEM_ACTION_FSM_ST_LAST:
	    MS_ASSERT_ZERO("Invalid state");
	    break;
    }
}


/*---------------------------------------------------------------------------*/
void ITEM::ActionFsm_HandleUndoneEvent(
    _in_ MS_STATUS    result)
/*!<
  \Description: Handles an action undone event. If the FSM was undoing the
  action, will raise the action undone event to the action list fsm. If the fsm
  was in error state, will raise action done error event to the fsm.
  \Parameters:
  \- p_this : Pointer to this item
  \- result : result of the request to undo the action
  \Temporal Properties: Asynchronous, Immediate
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ActionFsm_HandleUndoneEvent");

    ITEM_ACTION_LIST_FSM_EVENT event;

    switch (m_action_fsm_state)
    {
	case E_ITEM_ACTION_FSM_ST_UNDOING: /* was undoing due to client request */
	    /* Update state */
	    m_xcon_state_bit_map &=
		~ActionIDToOutcomeID(m_xcon_type,
				     m_current_action_id);

	    /* go back to idle */
	    ActionFsm_SetState(E_ITEM_ACTION_FSM_ST_IDLE);

	    /* raise the event ot he main fsm */
	    event.type = E_ITEM_ACTION_LIST_FSM_EV_TYPE_ACTION_UNDONE;
	    event.u.action_undone_event.action_id = m_current_action_id;
	    event.u.action_undone_event.result = result;
	    ActionListFsm(&event);
	    break;

	case E_ITEM_ACTION_FSM_ST_ERROR:  /* was undoing due to error */
	    /* go back to idle */
	    ActionFsm_SetState(E_ITEM_ACTION_FSM_ST_IDLE);

	    /* raise the error event to the action list fsm */
	    event.type = E_ITEM_ACTION_LIST_FSM_EV_TYPE_ACTION_DONE;
	    event.u.action_done_event.action_id = m_current_action_id;
	    event.u.action_done_event.p_out_params = NULL;
	    event.u.action_done_event.result = m_error_status;
	    ActionListFsm(&event);
	    break;

	case E_ITEM_ACTION_FSM_ST_IDLE:
	case E_ITEM_ACTION_FSM_ST_DOING:
	    MS_ASSERT_ZERO("Undone event not expected at this state");
	    break;

	case E_ITEM_ACTION_FSM_ST_INVALID:
	case E_ITEM_ACTION_FSM_ST_LAST:
	    MS_ASSERT_ZERO("Invalid state");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void ITEM::CompleteDoingActionList()
/*!<
  \Description: Raises action list done callback to the client and notifies
  the request fsm that the current request is complete.
  \Parameters:
  \- p_this : Pointer to this item.
  \Temporal Properties: Asynchronous, Immediate
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("CompleteDoingActionList");

    ITEM_ACTION_LIST 		action_list;
    ITEM_REQ_HANDLER_FSM_EVENT 	event;
    ITEM_ACTION_LIST_DONE_CB  	done_callback;
    ITEM_PARAMS  		out_params;

    /* Keep a local copy of out params, so they won't get overwrittern.
       The calls to the FSM below might might cause a new action to start. This
       would cause the out params to be overwritten.
    */
    out_params = m_out_params;

    /* go back to idle */
    ActionListFsm_SetState(E_ITEM_ACTION_LIST_FSM_ST_IDLE);

    /* call the callback */
    action_list.xcon_type = m_xcon_type;
    action_list.actions_bit_map = m_current_action_id_list;
    XDEBUG_TRACE1_2("%s Action list done successfully "
		    "action_list=%s",
		    (IsGetAction(&action_list)?
		     "-MS_GET_API_ITEM-":"-MS_API_ITEM-"),
		    ItemActionListToString(&action_list));

    done_callback = m_done_callback;

    /* send req complete event */
    event.type = E_ITEM_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE;
    RequestHandlerFsm(&event);

    /*
       notify user - this may destruct the object so we must not
       use any class members from this point
    */
    done_callback(this,
		  &action_list,
		  &out_params,
		  MS_STATUS_OK);
}


/*---------------------------------------------------------------------------*/
void ITEM::CompleteUndoingActionList()
/*!<
  \Description: Raises action list done callback to the client.
  The notification can be either action undone or action done error.
  Also notifies the request fsm that the current request is complete.
  \Parameters:
  \- p_this : Pointer to this item.
  \Temporal Properties: Asynchronous, Immediate
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("CompleteUndoingActionList");

    MS_STATUS                   result = MS_STATUS_OK;
    ITEM_ACTION_LIST            action_list;
    ITEM_REQ_HANDLER_FSM_EVENT  event;
    ITEM_ACTION_LIST_DONE_CB    done_callback;
    ITEM_ACTION_LIST_UNDONE_CB  undone_callback;
    ITEM_PARAMS  		out_params;

    /* bulid the original action list */
    action_list.xcon_type = m_xcon_type;
    action_list.actions_bit_map = m_current_action_id_list;

    /* if we were undoing due to client request */
    if (m_action_list_fsm_state == E_ITEM_ACTION_LIST_FSM_ST_UNDOING)
    {
	/* go back to idle */
	ActionListFsm_SetState(E_ITEM_ACTION_LIST_FSM_ST_IDLE);

	/* call the callback */
	XDEBUG_TRACE1_3("%s Action list undone action_list=%s"
			" result=%d",
			(IsGetAction(&action_list)?
			 "-MS_GET_API_ITEM-":"-MS_API_ITEM-"),
			ItemActionListToString(&action_list),
			result);

	result = m_error_status;
	m_error_status = MS_STATUS_OK;
	undone_callback = m_undone_callback;

	/* send req complete event */
	event.type = E_ITEM_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE;
	RequestHandlerFsm(&event);

	/*
	   notify user - this may destruct the object so we must not
	   use any class members from this point
	*/
	undone_callback(this, &action_list, result);
    }
    else /* otherwise we were undoing due to error */
    {
	/* Keep a local copy of out params, so they won't get overwrittern.
	   The calls to the FSM below might might cause a new action to start. This
	   would cause the out params to be overwritten.
	*/
	out_params = m_out_params;

	/* go back to idle */
	ActionListFsm_SetState(E_ITEM_ACTION_LIST_FSM_ST_IDLE);

	/* return to no error */
	result = m_error_status;
	m_error_status = MS_STATUS_OK;

	/* call the callback */
	XDEBUG_TRACE1_3("%s Action list failed action_list=%s"
			" result=%d",
			(IsGetAction(&action_list)?
			 "-MS_GET_API_ITEM-":"-MS_API_ITEM-"),
			ItemActionListToString(&action_list),
			result);

	done_callback = m_done_callback;

	/* send req complete event */
	event.type = E_ITEM_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE;
	RequestHandlerFsm(&event);

	/*
	   notify user - this may destruct the object so we must not
	   use any class members from this point
	*/
	done_callback(this,
		      &action_list,
		      &out_params,
		      result);
    }
}


/*---------------------------------------------------------------------------*/
void ITEM::DoNextActionInList()
/*!<
  \Description: Finds the ID of the next action to do, and starts doing it.
  \Parameters:
  \- p_this : Pointer to this item.
  \Temporal Properties: Asynchronous, Immediate
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DoNextActionInList");

    ITEM_ACTION_FSM_EVENT event;
    uint32_t i;
    uint32_t bit = 0x00000001;

    /* go from LSB to MSB */
    for (i=0 ; i<NUM_BITS(uint32_t) ; ++i)
    {
	if ((m_current_action_id_list & bit) &&
	    !(m_completed_action_id_list & bit))
	{
	    break;
	}
	bit <<= 1;
    }
    MS_XERR_AB(i<NUM_BITS(uint32_t));

    /* create the event asking to do the next action */
    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DO;
    event.u.do_event.action_id = (m_current_action_id_list & bit);

    /* fire the event */
    ActionFsm(&event);

XDEBUG_EXIT_POINT:
    return;
}

/*---------------------------------------------------------------------------*/
void ITEM::UndoNextActionInList()
/*!<
  \Description: Finds the next action to undo and starts undoing it.
  \Parameters:
  \- p_this : Pointer to this item.
  \Temporal Properties: Asynchronous, Immediate
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("UndoNextActionInList");

    ITEM_ACTION_FSM_EVENT event;
    uint32_t i;
    uint32_t bit = 0x80000000; /* start from most significant bit */

    /* go from MSB to LSB */
    for (i=0 ; i<NUM_BITS(uint32_t) ; ++i)
    {
	if ((m_current_action_id_list & bit) &&
	    !(m_completed_action_id_list & bit))
	{
	    break;
	}
	bit >>= 1;
    }
    MS_XERR_AB(i<NUM_BITS(uint32_t));

    /* create the event asking to do the next action */
    event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDO;
    event.u.do_event.action_id = (m_current_action_id_list & bit);

    /* fire the event */
    ActionFsm(&event);

XDEBUG_EXIT_POINT:
    return;
}

/*---------------------------------------------------------------------------*/
void ITEM::GraphInfoCallbackHandler(
    uint32_t      graph_id,
    GRAPH_INFO   info)
/*!<
  \Description: Callback function from the graph engine when a graph is done,
  undone, or encountered an error.
  \Parameters:
  \- p_this : Pointer to this item
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GraphInfoCallbackHandler");

    ITEM_ACTION_FSM_EVENT event;

    switch (info)
    {
	case E_GRAPH_INFO_DONE: /* done - raise event to action fsm */
	    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	    event.u.done_event.p_out_params = NULL;
	    event.u.done_event.result = MS_STATUS_OK;
	    ActionFsm(&event);
	    break;

	case E_GRAPH_INFO_ERROR: /* error - raise event to action fsm */
	    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	    event.u.done_event.p_out_params = NULL;
	    event.u.done_event.result = m_graphs[m_current_graph_index].last_error;
	     ActionFsm(&event);
	    break;

	case E_GRAPH_INFO_UNDONE: /* undone - raise event to action fsm */
	    event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
	    event.u.undone_event.result = MS_STATUS_OK;
	    ActionFsm(&event);
	    break;

	case E_GRAPH_INFO_INVALID:
	case E_GRAPH_INFO_LAST:
	    MS_ASSERT_ZERO("Invalid graph info");
	    break;
    }
}


/*===========================================================================*/
void ITEM::RegisterFilterJobHandler(
    _in_ uint32_t   	 job_id,
    _in_ MS_FILTER_TYPE  filter_type,
    _in_ HandleJobFunc   func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("RegisterFilterJobHandler");

    int i;

    /* find an empty entry */
    for (i=0 ; i<MAX_JOBS ; ++i)
    {
	if (!m_jobHandlers[i].is_valid)
	{
	    /* store registration */
	    m_jobHandlers[i].is_valid = XTRUE;
	    m_jobHandlers[i].job_id = job_id;
	    m_jobHandlers[i].filter_type = filter_type;
	    m_jobHandlers[i].handle_job_func = func;
	    break;
	}
    }
    XDEBUG_TRACE1_3("registering filter # %s, job # %d, in slot # %d",
		   MS_FILTER::TypeToString(filter_type), job_id, i);
    /* make sure we found an empty entry */
    MS_ASSERT(i < MAX_JOBS);
}

void ITEM::RegisterJobHandlerByFilterInstance(
    _in_ uint32_t   	 job_id,
    _in_ MS_FILTER       *p_filter,
    _in_ ITEM            *p_item,
    _in_ HandleJobFunc   func)
{

    XDEBUG_DEFINE_FUNC_INFO_STATIC("RegisterJobHandlerByFilterInstance");

    int i;

    /* find an empty entry */
    for (i=0 ; i<MAX_JOBS ; ++i)
    {
	if (!m_filterInstanceJobHandlers[i].is_valid)
	{
	    /* store registration */
	    m_filterInstanceJobHandlers[i].is_valid = XTRUE;
	    m_filterInstanceJobHandlers[i].job_id = job_id;
	    m_filterInstanceJobHandlers[i].p_filter = p_filter;
	    m_filterInstanceJobHandlers[i].p_item = p_item;
	    m_filterInstanceJobHandlers[i].handle_job_func = func;
	    break;
	}
    }

    /* make sure we found an empty entry */
    MS_ASSERT(i < MAX_JOBS);
}

void ITEM::UnRegisterJobHandlerByFilterInstance(
    _in_ uint32_t   	 job_id,
    _in_ const MS_FILTER *p_filter)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("UnRegisterJobHandlerByFilterInstance");

    int i;

    /* find an empty entry */
    for (i=0 ; i<MAX_JOBS ; ++i)
    {
	if (m_filterInstanceJobHandlers[i].is_valid &&
	    m_filterInstanceJobHandlers[i].job_id == job_id &&
	    m_filterInstanceJobHandlers[i].p_filter == p_filter)
	{
	    /* store registration */
	    m_filterInstanceJobHandlers[i].is_valid = XFALSE;
	    break;
	}
    }

    /* make sure we found an empty entry */
    MS_ASSERT(i < MAX_JOBS);
}

/*===========================================================================*/
void ITEM::JobDone(
    uint32_t job_id,
    MS_STATUS result)
{
    XDEBUG_DEFINE_FUNC_INFO("JobDone");

    XDEBUG_TRACE2_1("job done , action id %d ", job_id);
    GRAPH_ENGINE::JobDone(&m_graphs[m_current_graph_index],
			  job_id,
			  result);
}

/*===========================================================================*/
void ITEM::JobUndone(uint32_t    job_id)
{
    /* Pass information onwards to the graph engine */
    GRAPH_ENGINE::JobUndone(&m_graphs[m_current_graph_index], job_id);
}

/*===========================================================================*/
void ITEM::RegisterFilterMonitorHandler(
    _in_ ITEM_MONITOR_TYPE	    monitor_type,
    _in_ MS_FILTER_TYPE             filter_type,
    _in_ HandleMonitorRequestFunc   func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("RegisterFilterMonitorHandler");

    int i;

    /* find an empty entry */
    for (i=0 ; i<MAX_MONITOR_HANDLERS ; ++i)
    {
	if (!m_monitorHandlers[i].is_valid)
	{
	    /* store registration */
	    m_monitorHandlers[i].is_valid = XTRUE;
	    m_monitorHandlers[i].monitor_type = monitor_type;
	    m_monitorHandlers[i].filter_type = filter_type;
	    m_monitorHandlers[i].handle_monitor_func = func;
	    break;
	}
    }

    /* make sure we found an empty entry */
    MS_ASSERT(i < MAX_MONITOR_HANDLERS);
}

/*===========================================================================*/
ITEM_PARAMS* ITEM::GetParams()
{
    return &m_params;
}

/*===========================================================================*/
XCONNECTION ITEM::GetXconnection()
{

    return m_xcon;
}

/*===========================================================================*/
MS_XCON_TYPE ITEM::GetXconType()
{

    return m_xcon_type;
}


/*===========================================================================*/
XULONG ITEM::GetCMconnection()
{
    return m_params.net_descriptors.cm_connection;
}

XBOOL ITEM::IsPrepared()
{
    XDEBUG_DEFINE_FUNC_INFO("ITEM_IsPrepared");
    XBOOL retval = XFALSE;
    switch(m_xcon_type)
    {
	case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
            if((m_xcon_state_bit_map & E_ITEM_PB_TO_NET_STATE_BUFFERING) != 0)
	    {
		retval = XTRUE;
	    }
	    else
	    {
		retval = XFALSE;
	    }
	    break;
	case MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK:
            if((m_xcon_state_bit_map & E_ITEM_PB_CA_TO_NET_STATE_BUFFERING) != 0)
	    {
		retval = XTRUE;
	    }
	    else
	    {
		retval = XFALSE;
	    }
	    break;
	case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
            if((m_xcon_state_bit_map & E_ITEM_TRANSCODE_PB_TO_NET_STATE_BUFFERING) != 0)
	    {
		retval = XTRUE;
	    }
	    else
	    {
		retval = XFALSE;
	    }
	    break;
	case MS_XCON_TYPE_LIVE_TO_NET:
            if((m_xcon_state_bit_map & E_ITEM_LIVE_TO_NET_STATE_READY_TO_PLAY) != 0)
	    {
		retval = XTRUE;
	    }
	    else
	    {
		retval = XFALSE;
	    }
	    break;
	case MS_XCON_TYPE_IPTV_LIVE:
	    if((m_xcon_state_bit_map & E_ITEM_UDP_CLIENT_STATE_STREAMING) != 0)
            {
                retval = XTRUE;
            }
            else
            {
                retval = XFALSE;
            }
            break;
	case MS_XCON_TYPE_IPTV_RECORD:
	    if((m_xcon_state_bit_map & E_ITEM_IPTV_REC_STATE_STREAMING) != 0)
            {
                retval = XTRUE;
            }
            else
            {
                retval = XFALSE;
            }
            break;
	case MS_XCON_TYPE_INVALID:
	case MS_XCON_TYPE_LOCAL_PLAYBACK:
	case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	case MS_XCON_TYPE_LOCAL_RECORD:
	case MS_XCON_TYPE_LOCAL_LIVE:
	case MS_XCON_TYPE_SERVER_LIVE:
	case MS_XCON_TYPE_SERVER_PLAYBACK:
	case MS_XCON_TYPE_CLIENT_VOD:
	case MS_XCON_TYPE_DISK_COPY:
	case MS_XCON_TYPE_FILE_TRANSFER:
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	case MS_XCON_TYPE_SERVER_EXPORT:
	case MS_XCON_TYPE_PLAY_USER_CONTENT:
	case MS_XCON_TYPE_IP_CLIENT_VOD:
	case MS_XCON_TYPE_CLIENT_IMPORT:
	case MS_XCON_TYPE_UDP_CLIENT:
	case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	case MS_XCON_TYPE_UDP_TO_DEMUX:
	case MS_XCON_TYPE_LAST:
	    retval = XFALSE;
	    MS_ASSERT_ZERO("this function should not be called on this xcon type")
	    break;
    }
    return retval;
}

XBOOL ITEM::IsDrmPrepared()
{
    XDEBUG_DEFINE_FUNC_INFO("ITEM_IsDrmPrepared");
    XBOOL retval = XFALSE;
    switch(m_xcon_type)
    {
	case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
            if((m_xcon_state_bit_map & E_ITEM_TRANSCODE_PB_TO_NET_STATE_DRM_PREPARED) != 0)
	    {
		retval = XTRUE;
	    }
	    else
	    {
		retval = XFALSE;
	    }
	    break;
	case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
	case MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK:
	case MS_XCON_TYPE_LIVE_TO_NET:
	case MS_XCON_TYPE_IPTV_LIVE:
	case MS_XCON_TYPE_IPTV_RECORD:
	case MS_XCON_TYPE_INVALID:
	case MS_XCON_TYPE_LOCAL_PLAYBACK:
	case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	case MS_XCON_TYPE_LOCAL_RECORD:
	case MS_XCON_TYPE_LOCAL_LIVE:
	case MS_XCON_TYPE_SERVER_LIVE:
	case MS_XCON_TYPE_SERVER_PLAYBACK:
	case MS_XCON_TYPE_CLIENT_VOD:
	case MS_XCON_TYPE_DISK_COPY:
	case MS_XCON_TYPE_FILE_TRANSFER:
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	case MS_XCON_TYPE_SERVER_EXPORT:
	case MS_XCON_TYPE_PLAY_USER_CONTENT:
	case MS_XCON_TYPE_IP_CLIENT_VOD:
	case MS_XCON_TYPE_CLIENT_IMPORT:
	case MS_XCON_TYPE_UDP_CLIENT:
	case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	case MS_XCON_TYPE_UDP_TO_DEMUX:
	case MS_XCON_TYPE_LAST:
	    retval = XFALSE;
	    MS_ASSERT_ZERO("this function should not be called on this xcon type")
	    break;
    }
    return retval;
}

XBOOL ITEM::IsMdiPrepared()
{
    XDEBUG_DEFINE_FUNC_INFO("ITEM_IsMdiPrepared");
    XBOOL retval = XFALSE;
    switch(m_xcon_type)
    {
	case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
            if((m_xcon_state_bit_map & E_ITEM_TRANSCODE_PB_TO_NET_STATE_MDI_OPENED) != 0)
	    {
		retval = XTRUE;
	    }
	    else
	    {
		retval = XFALSE;
	    }
	    break;
	case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
	case MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK:
	case MS_XCON_TYPE_LIVE_TO_NET:
	case MS_XCON_TYPE_IPTV_LIVE:
	case MS_XCON_TYPE_IPTV_RECORD:
	case MS_XCON_TYPE_INVALID:
	case MS_XCON_TYPE_LOCAL_PLAYBACK:
	case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	case MS_XCON_TYPE_LOCAL_RECORD:
	case MS_XCON_TYPE_LOCAL_LIVE:
	case MS_XCON_TYPE_SERVER_LIVE:
	case MS_XCON_TYPE_SERVER_PLAYBACK:
	case MS_XCON_TYPE_CLIENT_VOD:
	case MS_XCON_TYPE_DISK_COPY:
	case MS_XCON_TYPE_FILE_TRANSFER:
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	case MS_XCON_TYPE_SERVER_EXPORT:
	case MS_XCON_TYPE_PLAY_USER_CONTENT:
	case MS_XCON_TYPE_IP_CLIENT_VOD:
	case MS_XCON_TYPE_CLIENT_IMPORT:
	case MS_XCON_TYPE_UDP_CLIENT:
	case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	case MS_XCON_TYPE_UDP_TO_DEMUX:
	case MS_XCON_TYPE_LAST:
	    retval = XFALSE;
	    MS_ASSERT_ZERO("this function should not be called on this xcon type")
	    break;
    }
    return retval;
}

#ifdef ENABLE_STREAM_TO_NETWORK

void ITEM::ServerPBConstructCommandCallbackHandle(MS_STATUS result)
{
    XDEBUG_DEFINE_FUNC_INFO("ServerPBConstructCommandCallbackHandle");

    XDEBUG_TRACE1_0("In");
    GRAPH_ENGINE::JobDone(&m_graphs[m_current_graph_index],
			MS_JOB_ID_OPEN_COMMAND_NETWORK_CONNECTION,
			result);
}

void ITEM::ServerPBCloseCommandCallbackHandle(MS_STATUS result)
{
    XDEBUG_DEFINE_FUNC_INFO("ServerPBCloseCommandCallbackHandle");

    XDEBUG_TRACE1_0("In");
    if (m_is_reseting_prev_connection)
    {
	m_is_reseting_prev_connection = XFALSE;
	ResetConnectionFlags(XTRUE);
	GRAPH_ENGINE::JobUndone(&m_graphs[m_current_graph_index],
			  MS_JOB_ID_RESET_PREVIOUS_VERTICAL_CONNECTION);
    }
    else
    {
	GRAPH_ENGINE::JobUndone(&m_graphs[m_current_graph_index],
			  MS_JOB_ID_OPEN_COMMAND_NETWORK_CONNECTION);
    }
}
#endif

/*********************   API FOR FILTERS  ************************************/

/*===========================================================================*/
MS_FILTER* ITEM::GetFirstFilter()
{


    return m_p_source_filter;
}

/*===========================================================================*/
MS_FILTER* ITEM::GetFilter(_in_ MS_FILTER_TYPE   filter_type)
{
    MS_FILTER *p_filter = m_p_source_filter;


    while (p_filter != XNULL)
    {
	if (p_filter->GetType() == filter_type)
	{
	    break;
	}
	p_filter = p_filter->GetDest(this);
    }

    return p_filter;
}

/*===========================================================================*/
MS_FILTER* ITEM::GetLastFilter()
{
    MS_FILTER *p_filter = m_p_source_filter;
    MS_FILTER *p_next_filter = NULL;

    while ( (p_next_filter = p_filter->GetDest(this)) != XNULL)
    {
	p_filter = p_next_filter;
    }

    return p_filter;
}

/*===========================================================================*/
XBOOL ITEM::HasPacketSize()
{
    return XTRUE ;
}


/*===========================================================================*/
void ITEM::SetPacketSize(_in_ unsigned int packet_size)
{
    XDEBUG_DEFINE_FUNC_INFO("SetPacketSize");

    /* make sure that the packet size was not already set */
    MS_ASSERT((m_params.params_bit_mask &
	       (uint32_t) E_ITEM_PARAM_TYPE_PACKET_SIZE) == 0);
    /* make sure packet size is valid */
    MS_ASSERT(packet_size != 0);

    m_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_PACKET_SIZE;
    m_params.packet_size = packet_size;
}


/*===========================================================================*/
unsigned int ITEM::GetPacketSize()
{
    XDEBUG_DEFINE_FUNC_INFO("GetPacketSize");
    unsigned int packet_size = 188;

    /* Make sure that the packet size was set */
    if (m_params.params_bit_mask &
	      (uint32_t)E_ITEM_PARAM_TYPE_PACKET_SIZE)
    {
         packet_size = m_params.packet_size ;
    }

    XDEBUG_ASSERT(packet_size != 0);

    return packet_size;
}

/*===========================================================================*/
GRAPH* ITEM::GetCurrentGraph()
{
    return &(m_graphs[m_current_graph_index]);
}

/*===========================================================================*/
void ITEM::HandleNetworkError(_in_ MS_STATUS   error)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleNetworkError");

    ITEM_VARIABLE 	item_var;

    switch(m_xcon_type)
    {
	case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	case MS_XCON_TYPE_CLIENT_IMPORT:

	    GetVariable(E_ITEM_VAR_TYPE_SPEED,
			&item_var);

	    /* in speed 0, raise the error immediatelly without caching,
	       since no event from the currently stopped decoder is expected */
	    if((item_var.u.speed.speed == 0) ||
	       ((m_xcon_type == MS_XCON_TYPE_STREAM_FROM_NETWORK) &&
		!(m_params.net_descriptors.net_params_bit_mask & (uint32_t)E_ITEM_NET_PARAM_TYPE_NETWORK_SPEED_INFO)))
	    {
	    if( item_var.u.speed.speed == 0 )
	    {
		    XDEBUG_WARN1_0("In speed 0, raising error immediatelly, without caching");
		}
		else
		{
		    XDEBUG_WARN1_0("net_params_bit_mask do not include E_ITEM_NET_PARAM_TYPE_NETWORK_SPEED_INFO, "
				   "(set speed command was not recived yet) raising error immediatelly, without caching");
		}
		RaiseFatalError(error);
	    }
	    else
	    {
		if (m_cached_net_error == MS_STATUS_OK)
		{
		    /* first error - should be cached */
		    XDEBUG_TRACE1_1("Error %s is cached", MS_COMMON::StatusToString(error));
		    m_cached_net_error = error;
		}
		else
		{
		    XDEBUG_TRACE1_2("Error %s is ignored. Earlier error %s is already cached",
				    MS_COMMON::StatusToString(error), MS_COMMON::StatusToString(m_cached_net_error));
		}
	    }
	    break;
	case MS_XCON_TYPE_UDP_CLIENT:
	    /*a network error occured on SI xcon  */
	    /*
	      if this not a timeout then in this xcon we are requested by WP1800.1 to raise a specifc exception
	      this exception will be translated from this new satus that was added for this purpose
	    */
	    if((error != MS_STATUS_NETWORK_STREAMING_TIMEOUT) && (error != MS_STATUS_NETWORK_TIMED_OUT))
	    {
		error = MS_STATUS_NETWORK_SOCKET_ERROR;
	    }
	    RaiseFatalError(error);
	    break;
	case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
#ifdef ENABLE_STREAM_TO_NETWORK
	    HandleHorizontalClientNetworkError(error);
#endif
	    break;
	case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
	case MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK:
	    if (m_is_horizontal_client)
	    {
#ifdef ENABLE_STREAM_TO_NETWORK
		HandleHorizontalClientNetworkError(error);
#endif
	    }
	    else
	    {
		RaiseFatalError(error);
	    }
	    break;

	case MS_XCON_TYPE_IPTV_LIVE:
	case MS_XCON_TYPE_IPTV_RECORD:
	    if(error == MS_STATUS_NETWORK_STREAMING_TIMEOUT)
            {
                error = MS_STATUS_NETWORK_IPTV_STREAMING_ERROR;
            }
            RaiseFatalError(error);
	    break;
	case MS_XCON_TYPE_LIVE_TO_NET:
	case MS_XCON_TYPE_LOCAL_PLAYBACK:
	case MS_XCON_TYPE_FILE_TRANSFER:
	case MS_XCON_TYPE_PLAY_USER_CONTENT:
	case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
            RaiseFatalError(error);
	    break;

	default:
	    XDEBUG_ERR1_2("Error %s not expected for connection type %d", MS_COMMON::StatusToString(error), m_xcon_type);
	    MS_ASSERT_ZERO("Network error not expected for this connection type");
	    break;
    }
}

void ITEM::RaiseFatalError(_in_ MS_STATUS   error)
{
    XDEBUG_DEFINE_FUNC_INFO("RaiseFatalError");

    ITEM_EVENT item_event;

    XDEBUG_WARN1_1("Error is %s. Item MUST be closed by the client!",
                  MS_COMMON::StatusToString(error));

#if defined (MS_TEST_HOOKS_ENABLED)
    if(error == MS_STATUS_NETWORK_IP_ERR_CONNECTION_REFUSED ||
       (error== MS_STATUS_NETWORK_TIMED_OUT))
    {
        XDEBUG_WARN1_1("Cant' continue the flow of notifing MCM as the current code doesn't support it ... ",
                       MS_COMMON::StatusToString(error));
        return;
    }
#endif


    /* raise the event to the client */
    /* @note  (Yanor)
       This is a run time error, and has a different meaning than raising
       an error as a result of changing state (e.g. - while doing prepare/run).
       It is closely tied with the error raising requirement from MS,
       both in Mor and in Fusion. (fusion - see WPDS 85 - PVR exception).
       In Mor run-time error are raised to client as MS_ITEM_UNSOLICITED_ERROR to client,
       while errors as a result of changing state are MS_ITEM_ERROR

       Therefore, it SHOULD NOT be called from jobs, as it may mess Shim's code !
    */
    item_event.type = E_ITEM_EVENT_TYPE_ERROR;
    item_event.u.error.status = error;
    m_item_event_callback(this, &item_event);
}

#ifdef ENABLE_STREAM_TO_NETWORK

/*===========================================================================*/
/* common ITEM_EVENT handling for horizontal client */
void ITEM::HandleHorizontalClientRaiseEvent(
    _in_ ITEM_EVENT *p_event,
    _out_ bool *should_propagate_event)
{
    XDEBUG_DEFINE_FUNC_INFO("ITEM_HandleHorizontalClientRaiseEvent");

    /* In horizontal client, EOCI should not be raised by MS. Instead - when MS internally detects that all
       the required data was streamed to the client, it should:
       - in Transcoding project, wait till client's disconnection and then should raise MSSI with CONNECTION_LOST.
       - in DLNA project, wait for additional request on the same socket (persistent connection)
    */
    if(p_event->type == E_ITEM_EVENT_TYPE_EDGE_REACHED)
    {
	XDEBUG_TRACE1_1("Not propagating EDGE_REACHED event for EOCI notifiaction, xcon=%d",m_xcon);
	*should_propagate_event = false;

#ifdef ENABLE_TRANSCODING
	if (m_is_handling_pmt_change == true)
	{
	    XDEBUG_WARN1_1("after PMT change was detected and the pumping was halted, dest finish consuming the "
			   "remaining data in the OUTPUT_BUFFER. now we can raise CONNECTION_LOST for xcon =%d", m_xcon);
	    HorizontalClientRaiseFatalError(MS_STATUS_NETWORK_CONNECTION_LOST);
	    m_is_handling_pmt_change = false; /* reset flag */
	}
#endif
    }

    /* In horizontal client, if streaming is stuck for too, we raise MSSI for closing the media connection.
       this cover the cases where:
       - client is inactive and didn't close the socket
       - there is no data to stream for the client due to signal loss.
    */
    if(p_event->type == E_ITEM_EVENT_TYPE_STEAMING_INACTIVITY)
    {
	XDEBUG_WARN1_1("got STEAMING_INACTIVITY event for horizontal client. raise CONNECTION_LOST for xcon =%d",m_xcon);
	HorizontalClientRaiseFatalError(MS_STATUS_NETWORK_CONNECTION_LOST);
	*should_propagate_event = false;
    }
}

/*===========================================================================*/
void ITEM::HandleHorizontalClientNetworkError(_in_ MS_STATUS   error)
{
    XDEBUG_DEFINE_FUNC_INFO("ITEM_HandleHorizontalClientNetworkError");
    XLONG  reconnection_timeout;

    reconnection_timeout = HorizontalClientReconnectionTimeout;
    if (error == MS_STATUS_NETWORK_TIMED_OUT)
    {
	reconnection_timeout -= HorizontalClientDisconnectionTimeout;
    }

    XDEBUG_TRACE1_2("received status %s. wait %d ms for horizontal client reconnection.",
		    MS_COMMON::StatusToString(error), reconnection_timeout);

    if (reconnection_timeout > 0)
    {
	/* set timer for client reconnection. on timer tick, raise fatal error */
	if (m_horizontal_client_reconnection_monitor.timer.IsSet())
	{
	    XDEBUG_WARN1_0("timer was already set");
	}
	else
	{
	    m_horizontal_client_reconnection_monitor.timer.Set(reconnection_timeout);
	}
    }
    else
    {
	XDEBUG_WARN1_0("no time to wait. raise CONNECTION_LOST.");
	HorizontalClientRaiseFatalError(MS_STATUS_NETWORK_CONNECTION_LOST);
    }

}

/*===========================================================================*/
void ITEM::HandleHorizontalClientGeneralError(_in_ MS_STATUS   error)
{
    XDEBUG_DEFINE_FUNC_INFO("ITEM_HandleHorizontalClientGeneralError");

    XDEBUG_TRACE1_0("Got general (not network) fatal-error on horizontal-client's connection");

    /* raise the error up, through the HorizontalClientRaiseFatalError mechanism */
    HorizontalClientRaiseFatalError(error);
}

/*---------------------------------------------------------------------------*/
void ITEM::HorizontalClientReconnectionTimerTickCallback(TIMER_EVENT event, void *p_timer_owner)
/*!<
  \Description: Occurs when timer ticked - raise fatal error.

  monitor for horizontal client reconnection.

  The timeout period will be take from config file (HorizontalClientReconnectionTimeout)
  On timer tick HorizontalClientReconnectionTimerTickCallback() will be called.

  The timer will be set in case of network error. this can occur:
   1. while streaming. the error will be raised from the chain by calling FatalError().
   2. while processing new request. the error will be raised on the callback function of ProcessHorizontalClientRequest().
  setting the timer will be via HandleHorizontalClientNetworkError().

  The timer will be canceled when:
   1. new request is recieved from horizontal client.
   2. upper layer calls stop.
  in both cases stop graph will run and STOP_HORIZONTAL_RECONNECTION_MONITOR job
  will cancel the timer if needed.

  There is possibility for race condition when new request arrives at the same time timer is ticked.
  note that this is not handled.
  how can it happen?
  option 1:
   1. the timer ticked and the callback function is added to item Q and not executed yet (MSSI wasnt raised yet).
   2. new request arrived to ms_fusion/mor and action list is added to item Q.
  in this case MS will raise MSSI and then will do the request transition (stop and run).
  the problem: will item be able to do the transition after raising fatal error??
  option 2:
   1. new request arrived to ms_fusion/mor and action list is added to item Q and not executed yet( the timer wasnt canceled yet).
   2. the timer ticked and the callback function is added to item Q.
  in this case MS will do the request transition (stop and run) and then raise MSSI.
  the problem: the client might be informed with response ok before raising the MSSI..

  \Parameters:
  \- event : The tick event that occured.
  \- p_timer_owner - pointer to this filter which was given to timer when
  it was constructed.
  \*---------------------------------------------------------------------------*/
{
    ITEM   *p_item = (ITEM*)p_timer_owner;
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ITEM_HorizontalClientReconnectionTimerTickCallback");

    if (event == E_TIMER_EVENT_TICKED)
    {
	XDEBUG_WARN1_1("xcon=%d : horizontal client didn't reconnect. raise CONNECTION_LOST.",
	p_item->m_xcon);
	p_item->HorizontalClientRaiseFatalError(MS_STATUS_NETWORK_CONNECTION_LOST);
    }
    return;
}


/*===========================================================================*/
void ITEM::HorizontalClientRaiseFatalError(_in_ MS_STATUS   error)
{
    XDEBUG_DEFINE_FUNC_INFO("ITEM_HorizontalClientRaiseFatalError");

    if (!m_was_error_raised_for_horizontal)
    {
	XDEBUG_WARN1_1("raise fatal error %s.", MS_COMMON::StatusToString(error));
	m_was_error_raised_for_horizontal = XTRUE;
    	RaiseFatalError(error);
    }
    else
    {
	XDEBUG_TRACE1_1("fatal error was already raised. ignoring error %s", MS_COMMON::StatusToString(error));
    }
}
#endif

/*===========================================================================*/
void ITEM::FatalError(_in_ MS_STATUS   error)
{
    XDEBUG_DEFINE_FUNC_INFO("ITEM_FatalError");
    bool error_handled = false;
    XDEBUG_TRACE1_2("hMC=0x%x. error=%s",
		    m_xcon, MS_COMMON::StatusToString(error));


    switch(error)
    {
	case MS_STATUS_DRM_AUTH_ERROR:
	    /* DRM authorization error. The error is expected only in playback
	       and stream_from_net */
#ifdef ENABLE_PVR
	    if (m_xcon_type == MS_XCON_TYPE_LOCAL_PLAYBACK)
	    {
		XDEBUG_WARN1_1("hMC=0x%x. Got MS_STATUS_DRM_AUTH_ERROR error on MS_XCON_TYPE_LOCAL_PLAYBACK, doing nothing",
			       m_xcon);
		m_in_drm_authorization_error = true;
		error_handled = true;
		m_p_transition_controller->HandleBufferingJob(XFALSE,
							      HaltBufferingAfterDRMAuthErrorCallback,
							      (void*)this);
	    }
#endif
#if defined ENABLE_STREAM_FROM_NETWORK
	    if(m_xcon_type == MS_XCON_TYPE_STREAM_FROM_NETWORK)
	    {
		XDEBUG_WARN1_1("hMC=0x%x. Got MS_STATUS_DRM_AUTH_ERROR error on MS_XCON_TYPE_STREAM_FROM_NETWORK, doing nothing",
                               m_xcon);
                m_in_drm_authorization_error = true;
		error_handled = true;
                m_client_transition_controller.HandleBufferingJob(XFALSE,
								  HaltBufferingAfterDRMAuthErrorCallback);
	    }
#endif
#ifdef ENABLE_TRANSCODING
	    if (GetXconType() == MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET)
	    {
		ITEM_PARAMS      item_params;
		ITEM_ACTION_LIST action_list;

		memset(&item_params, 0, sizeof(ITEM_PARAMS));
		/*init action list  */
		action_list.xcon_type = MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET;
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_HANDLE_DRM_ERROR;
		/*do action  */
		XDEBUG_TRACE1_1("hMC=0x%x. calling ITEM_DoActionList"
				" E_ITEM_TRANSCODE_PB_TO_NET_ACT_HANDLE_DRM_ERROR"
				" [calling from item]",
				GetXconnection());
		DoActionList(&action_list,&item_params,TranscodingDRMErrorHandled);
	    }
#endif /* ENABLE_TRANSCODING */
#ifdef ENABLE_STREAM_TO_NETWORK
	    if ((GetXconType() == MS_XCON_TYPE_PLAYBACK_TO_NETWORK) ||
                (GetXconType() == MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK))
	    {
		m_http_response_error_status = MS_STATUS_NETWORK_IP_ERR_ACCESS_FORBIDDEN;
		/* do not mark as error_handled. */
	    }
#endif
	    if (error_handled == false)
	    {
		MS_ASSERT_ZERO("Cannot handle MS_STATUS_DRM_AUTH_ERROR in this connection type");
		RaiseFatalError(error);
	    }
	    break;
        case MS_STATUS_NETWORK_ERROR:
        case MS_STATUS_NETWORK_TIMED_OUT:
        case MS_STATUS_NETWORK_RESET:
        case MS_STATUS_NETWORK_PARTIAL:
        case MS_STATUS_NETWORK_IP_IMPORT_BAD_FILE:
        case MS_STATUS_NETWORK_IP_USER_ABORT:
        case MS_STATUS_NETWORK_IP_ERR_ACCESS_FORBIDDEN:
        case MS_STATUS_NETWORK_IP_ERR_BAD_REQUEST:
        case MS_STATUS_NETWORK_IP_ERR_NAME_LOOKUP_FAILED:
        case MS_STATUS_NETWORK_IP_ERR_NO_DATA:
        case MS_STATUS_NETWORK_IP_ERR_PROTO_ERROR:
        case MS_STATUS_NETWORK_IP_ERR_CONNECTION_ERROR:
        case MS_STATUS_NETWORK_IP_ERR_TCP_ERROR:
        case MS_STATUS_NETWORK_IP_ERR_CONTENT_GONE:
        case MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND:
        case MS_STATUS_NETWORK_IP_ERR_INVALID_URL:
        case MS_STATUS_NETWORK_IP_ERR_OBJECT_REDIRECTED:
        case MS_STATUS_NETWORK_IP_ERR_INTERNAL:
        case MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR:
        case MS_STATUS_NETWORK_IP_ERR_UNSPECIFIED:
        case MS_STATUS_NETWORK_IP_ERR_IP_NETWORK_DOWN:
        case MS_STATUS_NETWORK_IP_ERR_CONNECTION_REFUSED:
        case MS_STATUS_NETWORK_IP_ERR_REQUEST_OUT_OF_RANGE:
        case MS_STATUS_NETWORK_IP_ERR_CA_BAD_CARD:
        case MS_STATUS_NETWORK_IP_ERR_CA_CONTENT_ERROR:
        case MS_STATUS_NETWORK_IP_ERR_CA_CONTENT_NOT_FOUND:
        case MS_STATUS_NETWORK_IP_ERR_CA_INTERNAL:
	case MS_STATUS_NETWORK_IP_ERR_UNAUTHORIZED:
	case MS_STATUS_NETWORK_IP_ERR_PAYMENT_REQUIRED:
	case MS_STATUS_NETWORK_IP_ERR_CONTENT_EXPORT_RESTRICTED:
	case MS_STATUS_NETWORK_IP_ERR_RESOURCE_CONFLICT:
	case MS_STATUS_NETWORK_IP_ERR_PROXIMITY_CHECK_FAILED:
	case MS_STATUS_NETWORK_IP_ERR_AUTHENTICATION_FAILED:
	case MS_STATUS_NETWORK_IP_ERR_CONTENT_EXPORT_DISABLED:
	case MS_STATUS_NETWORK_IP_ERR_METHOD_NOT_ALLOWED:
	case MS_STATUS_NETWORK_IP_ERR_NOT_ACCEPTABLE:
	case MS_STATUS_NETWORK_IP_ERR_PROXY_AUTHENTICATION_REQUIRED:
	case MS_STATUS_NETWORK_IP_ERR_REQUEST_TIMEOUT:
	case MS_STATUS_NETWORK_IP_ERR_CONFLICT:
	case MS_STATUS_NETWORK_IP_ERR_GONE:
	case MS_STATUS_NETWORK_IP_ERR_LENGTH_REQUIRED:
	case MS_STATUS_NETWORK_IP_ERR_PRECONDITION_FAILED:
	case MS_STATUS_NETWORK_IP_ERR_REQUEST_ENTITY_TOO_LARGE:
	case MS_STATUS_NETWORK_IP_ERR_REQUEST_URI_TOO_LONG:
	case MS_STATUS_NETWORK_IP_ERR_UNSUPPORTED_MEDIA_TYPE:
	case MS_STATUS_NETWORK_IP_ERR_REQUESTED_RANGE_NOT_SATISFIABLE:
	case MS_STATUS_NETWORK_IP_ERR_EXPECTATION_FAILED:
	case MS_STATUS_NETWORK_IP_ERR_NOT_IMPLEMENTED:
	case MS_STATUS_NETWORK_IP_ERR_BAD_GATEWAY:
	case MS_STATUS_NETWORK_IP_ERR_SERVICE_UNAVAILABLE:
	case MS_STATUS_NETWORK_IP_ERR_GATEWAY_TIMEOUT:
	case MS_STATUS_NETWORK_IP_ERR_VERSION_NOT_SUPPORTED:
	case MS_STATUS_NETWORK_SOCKET_ERROR:
	case MS_STATUS_NETWORK_STREAMING_TIMEOUT:
	case MS_STATUS_NETWORK_STREAMING_ERROR:
	case MS_STATUS_NETWORK_IP_ERR_SERVER_ENTITLEMENT_FAILED:
	case MS_STATUS_NETWORK_CONNECTION_LOST:
	case MS_STATUS_NETWORK_IPTV_SOCKET_ERROR:
	case MS_STATUS_NETWORK_IPTV_STREAMING_ERROR:
	case MS_STATUS_NETWORK_IP_ERR_MAX_SESSION_REACHED:
            /* Netwrok errors should be handled differently */
            XDEBUG_TRACE1_0("Got network error");
            HandleNetworkError(error);
            break;

        case MS_STATUS_AVCU_IO_ERROR:
        case MS_STATUS_OUT_PTS_TIMEOUT:
        case MS_STATUS_IN_PTS_TIMEOUT:
        case MS_STATUS_FILE_ERROR:
        case MS_STATUS_BUFFER_ERROR:
        case MS_STATUS_NOT_ALLOWED:
        case MS_STATUS_OS_ERROR:
        case MS_STATUS_UNSUPPORTED_SPEED:
        case MS_STATUS_POSITION_OUT_OF_BOUNDS:
        case MS_STATUS_SET_SPEED_POSITION_ERROR:
        case MS_STATUS_TRICK_MODE_ERROR:
        case MS_STATUS_PACKET_2_TIME_CONVERSION_ERROR:
        case MS_STATUS_RESOLVE_DEVICE_ERROR:
        case MS_STATUS_MDI_ERROR:
        case MS_STATUS_CA_RANGE_ERROR:
        case MS_STATUS_ERROR:
        case MS_STATUS_INVALID_ITEM:
        case MS_STATUS_NO_MEMORY:
        case MS_STATUS_NOT_IMPLEMENTED:
        case MS_STATUS_NO_PECM:
        case MS_STATUS_FATAL_ERROR:
        case MS_STATUS_GPDMA_ERROR:
        case MS_STATUS_CMD_ERROR:
        case MS_STATUS_OPERATION_CANCELED:
        case MS_STATUS_ABR_POINTER_FILE_SERVICE_NOT_AVAILBLE:
        case MS_STATUS_ABR_META_DATA_IS_NOT_AVAILABLE:
        case MS_STATUS_ABR_AVAILABLE_BITRATE_NOT_SUPPORTED:
        case MS_STATUS_ABR_PMT_IS_NOT_AVAILABLE:
        case MS_STATUS_CLIENT_NFY_NOT_REQUIRED:
        case MS_STATUS_DECODERS_ERROR:
        case MS_STATUS_ES_FILTER_ERROR:
        case MS_STATUS_DEMUX_INPUT_ERROR:
        case MS_STATUS_DEMUX_OUTPUT_ERROR:
        case MS_STATUS_DEMUX_REMUX_ERROR:
        case MS_STATUS_DEMUX_OUTPUT_OVERFLOW:
        case MS_STATUS_FILE_READ_ERROR:
        case MS_STATUS_FILE_WRITE_ERROR:
        case MS_STATUS_NO_SPACE_ON_DISK:
        case MS_STATUS_REMUX_RESET:
        case MS_STATUS_OK:
        case MS_STATUS_DEVICE_IN_USE:
	case MS_STATUS_RASP_OVERFLOW:
        case MS_STATUS_NOT_RUNNING:
	case MS_STATUS_NO_VALID_AUDIO:
	case MS_STATUS_STREAM_BUFFER_THRESHOLD_CROSSED:
	case MS_STATUS_OUTPUT_BUFFER_ERROR:
	case MS_STATUS_MUX_ERROR:
	case MS_STATUS_DRM_HW_ERROR:
        case MS_STATUS_LAST:
	    if (m_is_horizontal_client == true)
	    {
#ifdef ENABLE_STREAM_TO_NETWORK
		HandleHorizontalClientGeneralError(error);
#endif
	    }
	    else
	    {
		/* General error - raise! */
		RaiseFatalError(error);
	    }
	    break;
    }
}


void ITEM::ErrorNfyCallback(
    _in_ void           *p_user_data,
    _in_ MS_STATUS  	 error_status)
{
    ITEM*       p_item = (ITEM*)p_user_data;
    p_item->FatalError(error_status);
}

void ITEM::EventNfyCallback(
    _in_ void           *p_user_data,
    _in_ ITEM_EVENT     *p_event)
{
    ITEM*       p_item = (ITEM*)p_user_data;
    p_item->RaiseEvent(p_event);
}

MS_STATUS ITEM::QuaryReplyCallback(
    _in_ void           *p_user_data,
    _in_ QUERY_FROM_FILTER    *p_query,
    _out_ REPLY_TO_FILTER      *p_reply)
{
    ITEM*       p_item = (ITEM*)p_user_data;
    return p_item->QueryReply(p_query,p_reply);
}



/*===========================================================================*/
void ITEM::SetDisplayedXcon(XCONNECTION xcon)
{
    if (m_p_display_filter != NULL)
    {
	m_p_display_filter->SetDisplayedXcon(xcon);
    }
#ifdef ENABLE_DYNAMIC
    if (m_p_esp_filter != NULL)
    {
        m_p_esp_filter->NotifyDisplayedXconChanged(xcon);
    }
#endif
}

/*===========================================================================*/
void ITEM::GetVariableMDSupportedFeaturesAccordingToDecoderCaps(
    _out_       ITEM_VARIABLE      *p_var)
{
    XDEBUG_DEFINE_FUNC_INFO("GetVariableMDSupportedFeaturesAccordingToDecoderCaps");
    XBOOL            is_enhanced_capabilites;
    ITEM_VARIABLE    video_encoding_type ;

	/*Get value returned for MDI*/
	GetVariable(E_ITEM_VAR_TYPE_MD_SUPPORTED_FEATURES, p_var);

	/* Intel driver does not support set stream mode feature but MPEG2 iframe indexing is supported.
	*Check UseVideoDecoderMpeg2IframeIndexing value to decide mpeg2 iframe trick mode
	* injection type non-indexed (glock) or Indexed.
	*/
	if(XFALSE == UseVideoDecoderMpeg2IframeIndexing)
	{
		if (NULL !=  m_p_display_filter)
	    {
			is_enhanced_capabilites = m_p_display_filter->IsEnhancedCapabilities();
			GetVariable(E_ITEM_VAR_TYPE_VIDEO_ENCODING_TYPE,&video_encoding_type);
			if ((XFALSE == is_enhanced_capabilites) &&
			    (E_ITEM_VIDEO_ENCODING_TYPE_MPEG2 == video_encoding_type.u.video_encoding.type))
			{
			    XDEBUG_TRACE1_0("Removing MDI feature IFRAME_INDEXING, treating the item as non-indexed");
			    p_var->u.metadata_features.features_bitmask &= ~((XULONG) MS_META_FEATURE_IFRAME_INDEXING);
			}
	    }
	}
}

/*===========================================================================*/
void ITEM::GetFileTransferInfoDone(
    _in_ MS_FILE_TRANSFER_INFO_TYPE ft_info_type,
    _in_ MS_STATUS   	            ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO("GetFileTransferInfoDone");

    ITEM_ACTION_FSM_EVENT event;

#ifndef ENABLE_FT

    XDEBUG_TRACE3_0("unsupported");

    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
    event.u.done_event.result = MS_STATUS_NOT_IMPLEMENTED;
    event.u.done_event.p_out_params = NULL; /* no need to merge params */
    ActionFsm(&event);

#else /* ENABLE_FT */

    /*
       @note no need to copy or merge the out params, since the
       info was inserted from the filter directly to the item's
       out_params. See GetFileTransferInfoActionHandler().
    */

    /* validate that the info type we got is similar to the info that
       was requested. */
    MS_ASSERT(m_out_params.ft_info.type == ft_info_type);

    if (ms_status == MS_STATUS_OK)
    {
	m_out_params.params_bit_mask =
	    (uint32_t)E_ITEM_PARAM_TYPE_FILE_TRANSFER_INFO;
    }

    /* fire the actino done event */
    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
    event.u.done_event.result = ms_status;
    event.u.done_event.p_out_params = NULL; /* no need to merge params */
    ActionFsm(&event);

#endif /* ENABLE_FT */

    return;
}




/*===========================================================================*/
void ITEM::FinishedSavingPrivateData(_in_ MS_STATUS status)
{
    XDEBUG_DEFINE_FUNC_INFO("FinishedSavingPrivateData");

    ITEM_ACTION_FSM_EVENT event;

    XDEBUG_TRACE2_1("status=%d", status);

    /* fire the actino done event */
    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
    event.u.done_event.result = status;
    event.u.done_event.p_out_params = NULL;
    ActionFsm(&event);
}

/*===========================================================================*/
void ITEM::RaiseEvent(_in_ ITEM_EVENT *p_event)
{
    XDEBUG_DEFINE_FUNC_INFO("RaiseEvent");
    bool should_propagate_event = true;

    XDEBUG_TRACE1_2("-MS_API_ITEM- p_event->type=%s xcon=%d",
					ItemEventToString(p_event->type),
					m_xcon);

    /*
      we handle the following event in item - no need to raise them to the API level
	*/
    if(p_event->type == E_ITEM_EVENT_TYPE_SRC_REACHED_EDGE_OF_FILE 	||
       p_event->type == E_ITEM_EVENT_TYPE_DECODER_STARVATION  		||
	   p_event->type == E_ITEM_EVENT_TYPE_NETWORK_STARVATION_RECOVERD ||
	   p_event->type == E_ITEM_EVENT_TYPE_NETWORK_STARVATION ||
       p_event->type == E_ITEM_EVENT_TYPE_STEAMING_INACTIVITY 		||
       p_event->type == E_ITEM_EVENT_TYPE_TRANSITION_FINISHED           ||
       p_event->type == E_ITEM_EVENT_TYPE_SET_EOF_STATUS)
    {
        should_propagate_event = false;
    }

    if (p_event->type == E_ITEM_EVENT_TYPE_SET_EOF_STATUS)
    {
	SetEofStatus(p_event->u.eof_status.is_edge_of_file,
		     p_event->u.eof_status.is_begin_of_file);
    }

    /*
      special handling for pumping underflow event in mediashare
    */
#ifdef ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK
    if(m_xcon_type == MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER)
    {
		/* if this is a recover_from_underflow event,
		   need to update anchor time */
		if (p_event->type == E_ITEM_EVENT_TYPE_UNDERFLOW)
		{
			/* @note this condition must be checked before setting the track_position_time_paused
			   flag to XTRUE. Or else we'll never enter the 'if' */
			if (m_track_position_time_enabled)
			{
				PauseTrackingPosition();
			}
		}
		else if (p_event->type == E_ITEM_EVENT_TYPE_UNDERFLOW_RECOVERED)
		{
			if (m_track_position_time_enabled)
			{
				ResumeTrackingPosition();
			}
		}
		else if (p_event->type == E_ITEM_EVENT_TYPE_TRANSITION_FINISHED)
		{
		    XDEBUG_TRACE1_0("Got Transition finished event from Buffer Pump. resume tracking position");
		    ResumeTrackingPosition();
		}
    }
#endif

    /*
       special handling of underflow event in HN/ Shared planner clients
    */
#if defined (ENABLE_STREAM_FROM_NETWORK) || defined (MS_STREAM_IMPORT_FUSION)
    if(m_xcon_type == MS_XCON_TYPE_CLIENT_IMPORT ||
       m_xcon_type == MS_XCON_TYPE_STREAM_FROM_NETWORK)
    {
		if (p_event->type == E_ITEM_EVENT_TYPE_DECODER_STARVATION)
		{
			/* if error was cached (relevant on client-side) - now is the time to raise it up
			   (the client finished displaying all the frames in its buffers) */
			if (m_cached_net_error != MS_STATUS_OK)
			{
				RaiseFatalError(m_cached_net_error);
				/* reset the cached error */
				m_cached_net_error = MS_STATUS_OK;
			}

		}

    }
#endif /* ENABLE_STREAM_FROM_NETWORK ||MS_STREAM_IMPORT_FUSION */

#ifdef ENABLE_STREAM_TO_NETWORK
    if ((m_xcon_type == MS_XCON_TYPE_PLAYBACK_TO_NETWORK) ||
        (m_xcon_type == MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK))
    {
	if(m_is_horizontal_client == true)
	{
	    HandleHorizontalClientRaiseEvent(p_event, &should_propagate_event);
	}
	else /* vertical */
	{
	    if(p_event->type == E_ITEM_EVENT_TYPE_SRC_REACHED_EDGE_OF_FILE)
	    {
		m_src_reached_edge_of_file = XTRUE;
	    }
	}
    }
#endif /* ENABLE_STREAM_TO_NETWORK */

#ifdef ENABLE_UDP_CLIENT
    /*
      Special event handling in MOR IPTV
	*/
    if(m_xcon_type == MS_XCON_TYPE_UDP_TO_DEMUX ||
       m_xcon_type == MS_XCON_TYPE_UDP_CLIENT)
    {
		/*
		   in case  we get one of the events below we need to check that this event has not been raised yet
		   since they are raised from other filters. the m_should_raise_initial_buffering_complete makes sure
		   it will not happen
		*/

		if((p_event->type == E_ITEM_EVENT_TYPE_NETWORK_STARVATION_RECOVERD ||
			p_event->type == E_ITEM_EVENT_TYPE_INITIAL_BUFFERING_COMPLETE))
		{
			if(m_should_raise_initial_buffering_complete == true)
			{
				XDEBUG_TRACE1_1("xcon=%d m_should_raise_initial_buffering_complete=true - raising the event and setting the flag to false",m_xcon);
				m_should_raise_initial_buffering_complete = false;
				should_propagate_event = true;
				p_event->type = E_ITEM_EVENT_TYPE_INITIAL_BUFFERING_COMPLETE;
			}
			else /* in case we have already raised such event we dont want to raise it again  */
			{
				XDEBUG_TRACE1_1("xcon=%d m_should_raise_initial_buffering_complete=false - no need to raise the event",m_xcon);
				should_propagate_event = false;
			}
		}
		else if(p_event->type == E_ITEM_EVENT_TYPE_NETWORK_STARVATION)
		{
			XDEBUG_TRACE1_1("xcon=%d raising the event and setting the m_should_raise_initial_buffering_complete flag to true",m_xcon);
			should_propagate_event = true;
			m_should_raise_initial_buffering_complete = true;
		}
		else
		{
			/* the check is relevant only to the above cases, since they are raised from other filters.*/
		}
    }
#endif

    if(m_xcon_type == MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET)
    {
#ifdef ENABLE_STREAM_TO_NETWORK
	if (p_event->type == E_ITEM_EVENT_TYPE_TOB_DATA_ARRIVED)
	{
	    /*convert shrec offset to vfile offset before extracting this information outside */
	    XULONG vfile_offset = ConvertShrecTimeToVfile(p_event->u.encoded_RAI_PTS_pair.tx_offset);
	    XI64SetLong(&p_event->u.encoded_RAI_PTS_pair.tx_offset, 0, vfile_offset);
	    XDEBUG_TRACE1_2("Got TOB_DATA_ARRIVED event. convert shrec offset to vfile offset. current position on vfile (%d, %d)",
			    MSUTILS::XI64Hi(&m_vfile_start_time_offset_in_shrec),
			    MSUTILS::XI64Low(&m_vfile_start_time_offset_in_shrec));
	}
	else /* handle common events for horizontal client */
	{
	    HandleHorizontalClientRaiseEvent(p_event, &should_propagate_event);
	}
#endif
    }

    if (should_propagate_event)
    {
	/* propogate the event to the client */
	m_item_event_callback(this, p_event);
    }
}

/*===========================================================================*/
void ITEM::SetEofStatus(_in_ XBOOL is_edge_of_file,
			_in_ XBOOL is_begin_of_file)
{
    XDEBUG_DEFINE_FUNC_INFO("SetEofStatus");

    MS_STATUS           ms_status = MS_STATUS_OK;

#ifdef ENABLE_PVR
    int 		 meta_origin;
    META_STATUS 	 meta_status;
    const char 		*p_path_name;
    ITEM_VARIABLE 	 item_var;
    XI64    		 size_on_disk;
    XI64        	 size_on_disk_in_packets ;
    XI64    		 packet_size_64;
    XI64 		 new_packet_num ;
#endif /* ENABLE_PVR */

    m_is_edge_of_file = is_edge_of_file;

    if (is_edge_of_file)
    {
#ifdef ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK
	/* pause position tracking if was enabled */
	if (m_track_position_time_enabled)
	{
	    PauseTrackingPosition();
	}
#endif
	/* keep which edge this is (begin or end) */
	m_is_begin_of_file = is_begin_of_file;

#ifdef ENABLE_PVR
#ifdef MS_PLAY_GET_POSITION_WORKAROUND
	/*
	   1. Update edge of file time and packet number
	   WORKAROUND for Drivers bug -
	   cannot get the accurate position at EOF

	   2. Update Only if playback xcon - since the buffer_pump filter
	   raises EOF to item also for PDL xcons, and at PDL download we
	   don't have Metadata context
	*/
#ifdef MS_STREAM_IMPORT_FUSION
	if ((m_xcon_type == MS_XCON_TYPE_LOCAL_PLAYBACK) ||
	    (m_xcon_type == MS_XCON_TYPE_PLAYBACK_TO_NETWORK) ||
	    (m_xcon_type == MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK) ||
	    (m_xcon_type == MS_XCON_TYPE_CLIENT_IMPORT))
#else
	if ((m_xcon_type == MS_XCON_TYPE_LOCAL_PLAYBACK) ||
	    (m_xcon_type == MS_XCON_TYPE_PLAYBACK_TO_NETWORK) ||
    	    (m_xcon_type == MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK))
#endif
	{
	    /* query metadata for packet number of time for edge of file */
	    if (is_begin_of_file == XTRUE)
	    {
		meta_origin = (int)META_ORIGIN_RECORD_BEGIN;
	    }
	    else
	    {
		meta_origin = (int)META_ORIGIN_END;
	    }

	    /* @todo convert MDI status to MS_META status.
	       or move this implementation to the MDI server? */
	    meta_status = MetaMstConvertTime(
		m_meta_context,
		meta_origin,
		ms_zero64,
		&m_edge_of_file_time,
		&m_edge_of_file_packet_num);

	    /* might receive META_WARN_BEFORE_BEGIN, in case the
	       beginning was chopped */
	    MS_ASSERT((meta_status == META_SUCCESS) ||
		      (meta_status == META_WARN_BEFORE_BEGIN) ||
		      (meta_status == META_WARN_AFTER_END));

#ifdef MS_STREAM_IMPORT_FUSION
        /* if xconn is a shared player client then we have nothing to do with XTVFS */
        if(m_xcon_type != MS_XCON_TYPE_CLIENT_IMPORT)
        {
#endif

	    /* check EOF at XTVFS, as it might be smaller than MDI EOF.
	       There may be a really big gap in PDL, where MDI files are fully
	       loaded and only afterwards stream file is downloaded. */

	    if (is_begin_of_file == XFALSE)
	    {
		/* get src file name */
		GetVariable(E_ITEM_VAR_TYPE_SOURCE_FILE_NAME,
				 &item_var);
		MS_ASSERT(item_var.u.source_file.p_name != NULL);
		p_path_name = item_var.u.source_file.p_name;

		if(FS_SERVER_GetSizeImmediate((char *)p_path_name,
					      &size_on_disk) ==  E_FSSERVER_STATUS_SUCCESS)
		{
		    XI64SetLong(&packet_size_64 ,0 , GetPacketSize()) ;

		    XI64Div(&size_on_disk_in_packets , &size_on_disk , &packet_size_64);

		    XDEBUG_TRACE1_4("XTVFS size = (%ld, %lu) , MDI size = (%ld, %lu)",
				    MSUTILS::XI64Hi(&(size_on_disk_in_packets)),
				    MSUTILS::XI64Low(&(size_on_disk_in_packets)),
				    MSUTILS::XI64Hi(&m_edge_of_file_packet_num),
				    MSUTILS::XI64Low(&m_edge_of_file_packet_num));

		    if(XI64GR(&m_edge_of_file_packet_num , &size_on_disk_in_packets ))
		    {
			XDEBUG_TRACE1_0("Size on disk smaller then mdi reported");

			m_edge_of_file_packet_num = size_on_disk_in_packets ;
			/* need to set the edge of file time ... */
			meta_status = MetaConvertPacket(
			    m_meta_context,
			    size_on_disk_in_packets,
			    &m_edge_of_file_time,
			    &new_packet_num);

			/* This should always work, unless MDI info starts after xtvfs end,
			   which is not something we can handle here and shouldn't happen */
			MS_ASSERT(meta_status == META_SUCCESS);
		    }
		    else
		    {
			XDEBUG_TRACE2_0("Size on disk is NOT smaller then mdi reported");
		    }
		}
		else
		{
		    XDEBUG_ERR1_1("XTVFS_stat of file %s failed", p_path_name);
		    XERR_RAISE(ms_status, MS_STATUS_FILE_ERROR);
		}
	    }




#ifdef MS_STREAM_IMPORT_FUSION
        }
#endif
	    XDEBUG_TRACE1_7("xcon = %d, is_edge_of_file = %s, is_begin_of_file = %s "
			    "packet_num = (%ld, %lu), time = (%ld, %lu)",
			    m_xcon,
			    XBOOL_TO_STRING(is_edge_of_file),
			    XBOOL_TO_STRING(is_begin_of_file),
			    MSUTILS::XI64Hi(&m_edge_of_file_packet_num),
			    MSUTILS::XI64Low(&m_edge_of_file_packet_num),
			    MSUTILS::XI64Hi(&m_edge_of_file_time),
			    MSUTILS::XI64Low(&m_edge_of_file_time));
	}
#endif /* MS_PLAY_GET_POSITION_WORKAROUND */
#endif /* ENABLE_PVR */

#ifdef ENABLE_STREAM_FROM_NETWORK
	((PULL_NETSRC_FILTER*)m_p_source_filter)->ShouldIgnoreTimeout(true);
#endif /* ENABLE_STREAM_FROM_NETWORK */
    }
    else
    {
	XDEBUG_TRACE1_1("xcon = %d, lowered edge of file flag",
			m_xcon);

#ifdef ENABLE_STREAM_TO_NETWORK
	m_src_reached_edge_of_file = XFALSE;
#endif
#ifdef ENABLE_STREAM_FROM_NETWORK
	((PULL_NETSRC_FILTER*)m_p_source_filter)->ShouldIgnoreTimeout(false);
#endif /* ENABLE_STREAM_FROM_NETWORK */
#ifdef ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK

	/* resume position tracking if was enabled */
	if (m_track_position_time_enabled)
	{
	    ResumeTrackingPosition();
	}
#endif

    }

#ifdef ENABLE_PVR
XDEBUG_EXIT_POINT:
#endif /* ENABLE_PVR */

    if(ms_status != MS_STATUS_OK)
    {
	XDEBUG_ERR2_0("failed to set EOF status");
    }
    return;
}

/*===========================================================================*/
XBOOL ITEM::IsAtEdgeOfFile()
{
    XDEBUG_DEFINE_FUNC_INFO("IsAtEdgeOfFile");

    XDEBUG_TRACE1_2("xcon = %d, is_edge_of_file = %s",
		    m_xcon, XBOOL_TO_STRING(m_is_edge_of_file));

    return m_is_edge_of_file;
}

/*===========================================================================*/
XBOOL ITEM::IsBeginningOfFile()
{
    return m_is_begin_of_file;
}

void ITEM::GetEdgeOfFileInfo(_out_ META_TIME 		*p_time,
				    _out_ META_PACKET_NUM 	*p_packet_num)
{
    XDEBUG_DEFINE_FUNC_INFO("GetEdgeOfFileInfo");

    /* this function should only be called if Item is at edge of file */
    MS_ASSERT(m_is_edge_of_file == XTRUE);

    if (XTRUE == m_is_boundary_set)
    {
	*p_time = m_virtual_edge_of_file_time ;
	*p_packet_num = m_virtual_edge_of_file_packet_num ;
    }
    else
    {
	*p_time = m_edge_of_file_time;
	*p_packet_num = m_edge_of_file_packet_num;
    }

    XDEBUG_TRACE1_5("xcon = %d, "
		    "packet_num = (%ld, %lu), time = (%ld, %lu)",
		    m_xcon,
		    MSUTILS::XI64Hi(&m_edge_of_file_packet_num),
		    MSUTILS::XI64Low(&m_edge_of_file_packet_num),
		    MSUTILS::XI64Hi(&m_edge_of_file_time),
		    MSUTILS::XI64Low(&m_edge_of_file_time));

    return;
}

void ITEM::NotifyDuration(uint32_t          duration)
{

    ITEM_ACTION_FSM_EVENT event;
    ITEM_PARAMS out_params;

    /* build the out params */
    memset(&out_params, 0, sizeof(ITEM_PARAMS));

    out_params.uc_params.uc_params_bitmask =  (uint32_t)E_UC_PARAM_TYPE_DURATION;
    out_params.params_bit_mask =  (uint32_t)E_ITEM_PARAMS_TYPE_UC_PARAM_GROUP;

    out_params.uc_params.duration = duration;

    /* fire the actino done event */
    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
    event.u.done_event.result = MS_STATUS_OK;
    event.u.done_event.p_out_params = &out_params;
    ActionFsm(&event);


}

/************************ Private functions **********************************/
#ifdef ENABLE_STREAM_TO_NETWORK
void ITEM::PlayToNetValidateEOF(
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
{
    XDEBUG_DEFINE_FUNC_INFO("PlayToNetValidateEOF");

    ITEM_ACTION_FSM_EVENT 	event;
    MS_STATUS 			ms_status = MS_STATUS_OK;
    MS_ASSERT((action_id == (uint32_t)E_ITEM_PB_TO_NET_CHECK_EOF) ||
              (action_id == (uint32_t)E_ITEM_PB_CA_TO_NET_CHECK_EOF))

    MS_ASSERT(is_do);

    if (!is_do)
    {
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
	event.u.undone_event.result = MS_STATUS_ERROR;
	ActionFsm(&event);
    }
    else
    {
	if((m_src_reached_edge_of_file == true) )
	{
	    ITEM_EVENT 		item_event;
	    XBOOL 		is_end_of_file = XFALSE ;
	    ITEM_VARIABLE 	item_var;

	    /*first , complete the speed notification...*/
	    SetSpeedDoneCallback(this,
				 m_params.speed,
				 ms_status);

	    /* now, treat the EOF...*/
	    /*@tbd, think of a more elagant way to understand whether this was EOF or BOF. */
	    GetVariable(
			     E_ITEM_VAR_TYPE_SPEED,
			     &item_var);

	    item_event.type = E_ITEM_EVENT_TYPE_EDGE_REACHED;
	    if( item_var.u.speed.speed > 0 )
	    {
		is_end_of_file = XTRUE;
	    }
	    else
	    {
		is_end_of_file = XFALSE ;
	    }
	    SetEofStatus(
			      XTRUE,
			      XBOOLIFY(!is_end_of_file));

	    item_event.u.edge_reached.is_end_of_file =
		is_end_of_file;

	    RaiseEvent(&item_event);
	}
	else
	{
	    XDEBUG_TRACE1_0("speed set to 0x5000 but buffering is still going on...");
	    ms_status = MS_STATUS_ERROR;
	    SetSpeedDoneCallback(
		this,
		m_params.speed,
				 ms_status);
	}
    }
}
#endif


#ifdef ENABLE_TRANSCODING
/*---------------------------------------------------------------------------*/
void ITEM::TranscodingPBToNetHandleDRMErrorCallback(ITEM *p_this,
						    _in_ uint32_t action_id,
						    _in_ XBOOL is_do)
{
    return p_this->TranscodingPBToNetHandleDRMError(action_id,is_do);
}

/*---------------------------------------------------------------------------*/
void ITEM::TranscodingPmtChangeActionHandlerCallback(ITEM *p_this,_in_ uint32_t action_id,_in_ XBOOL is_do)
{
    return p_this->TranscodingPmtChangeActionHandler(action_id,is_do);
}

/*---------------------------------------------------------------------------*/
void ITEM::SetTranscodingGrowingStatusActionHandlerCallback(ITEM *p_this,_in_ uint32_t action_id,_in_ XBOOL is_do)
{
    return p_this->SetTranscodingGrowingStatusActionHandler(action_id,is_do);
}

/*---------------------------------------------------------------------------*/
void ITEM::TranscodingPBToNetHandleDRMError(
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
{
    XDEBUG_DEFINE_FUNC_INFO("TranscodingPBToNetHandleDRMError");
    ITEM_ACTION_FSM_EVENT 	event;
    bool                        should_finish_action = false;
    MS_STATUS 			ms_status = MS_STATUS_OK;
    DRM_PUSH_FILTER             *p_drm_push_filter;

    MS_ASSERT(action_id == (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_HANDLE_DRM_ERROR);
    MS_ASSERT(is_do); /* Only DO operation is expected for this activity */
    if (!is_do)
    {
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
	event.u.undone_event.result = MS_STATUS_ERROR;
	ActionFsm(&event);
    }
    else
    {
	if (m_drm_error_license_sent)
	{
	    XDEBUG_WARN1_1("hMC=0x%x. DRM error was already sent to client",
			   GetXconnection());
	    should_finish_action = true;
	}
	else /* we need to send error to the client */
	{
	    p_drm_push_filter =
		(DRM_PUSH_FILTER*)GetFilter(E_MS_FILTER_TYPE_DRM_PUSH_FILTER);

	    if (p_drm_push_filter != NULL)
	    {
		if (m_xcon_state_bit_map & E_ITEM_TRANSCODE_PB_TO_NET_STATE_PLAYING)
		{
		    /* Got DRM error during streaming */
		    XDEBUG_TRACE1_0("Got DRM error during streaming. halt transcoder output pumping "
				    "before getting DRM info");
		    m_gw_to_horizon_transition_controller.HaltTranscoderOutputPumping(
			DRMErrorPumpingStoppedCallback,
			(void*)this);
		}
		else if (m_xcon_state_bit_map & E_ITEM_TRANSCODE_PB_TO_NET_STATE_DRM_PREPARED)
		{
		    /* Got DRM error during preparation */
		    XDEBUG_TRACE1_0("Got DRM error during preparation. going to get DRM info");
		    p_drm_push_filter->GetDRMInfo(this,
						  GetDRMInfoCallback);
		}
		else
		{
		    MS_ASSERT_ZERO("E_ITEM_TRANSCODE_PB_TO_NET_ACT_HANDLE_DRM_ERROR was called while DRM is not prepared. Unexpected");
		    should_finish_action = true;
		    ms_status = MS_STATUS_ERROR;

		}
	    }
	    else /* Error case */
	    {
		MS_ASSERT_ZERO("Failed to get pointer to the DRM push filter");
		should_finish_action = true;
		ms_status = MS_STATUS_ERROR;
	    }
	}
    }
    if (should_finish_action)
    {
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	event.u.done_event.result = ms_status;
	event.u.done_event.p_out_params = NULL;
	ActionFsm(&event);
    }
}

/*---------------------------------------------------------------------------*/
void ITEM::DRMErrorPumpingStoppedCallbackHandler(MS_STATUS result)
{
    XDEBUG_DEFINE_FUNC_INFO("DRMErrorPumpingStoppedCallbackHandler");
    DRM_PUSH_FILTER             *p_drm_push_filter;
    p_drm_push_filter =
	(DRM_PUSH_FILTER*)GetFilter(E_MS_FILTER_TYPE_DRM_PUSH_FILTER);
    MS_ASSERT(p_drm_push_filter != NULL);
    if (p_drm_push_filter != NULL)
    {
	XDEBUG_TRACE1_0("halt transcoder output pumping was completed. going to get DRM info");
	p_drm_push_filter->GetDRMInfo(this,
				      GetDRMInfoCallback);
    }
}


/*---------------------------------------------------------------------------*/
void ITEM::DRMErrorSendCompletedCallback(MS_STATUS result,
					 void * user_data)
{
    /* Callback from the netdest filter, signifies that the DRM
       error info (license, sublicense) was sent to the client.
       Note: the function is static. */
    ITEM *p_this = (ITEM*)user_data;
    p_this->DRMErrorSendCompleted(result);
}

/*---------------------------------------------------------------------------*/
void ITEM::DRMErrorSendCompleted(MS_STATUS result)
{
    /* Callback from the netdest filter, signifies that the DRM
       error info (license, sublicense) was sent to the client.
       Note: the method is called by the static
       function DRMErrorSendCompletedCallback. */
    XDEBUG_DEFINE_FUNC_INFO("DRMErrorSendCompleted");
    ITEM_ACTION_FSM_EVENT 	event;
    XDEBUG_TRACE2_1("hMC=0x%x. in", GetXconnection());
    m_drm_error_license_sent = true;
    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
    event.u.done_event.result = MS_STATUS_OK;
    event.u.done_event.p_out_params = NULL;
    ActionFsm(&event);
}

/*---------------------------------------------------------------------------*/
void ITEM::GetDRMInfoCallback(void * user_data,
			      char *license, uint32_t license_length,
			      char *sublicense, uint32_t sublicense_length,
			      MS_STATUS status)
{
    /* Callback from the DRM push filter, signifies that the
       DRM info (license, sublicense) was retrived.
       Note: the function is static. */
    ITEM *p_this = (ITEM*)user_data;
    p_this->GotDRMINFO(license, license_length,
		       sublicense, sublicense_length,
		       status);
}

/*---------------------------------------------------------------------------*/
void ITEM::GotDRMINFO(char *license, uint32_t license_length,
		      char *sublicense, uint32_t sublicense_length,
		      MS_STATUS status)
{
    /* Callback from the DRM push filter, signifies that the
       DRM info (license, sublicense) was retrived.
       Note: the method is called by the static function GetDRMInfoCallback. */
    XDEBUG_DEFINE_FUNC_INFO("GotDRMINFO");
    ITEM_ACTION_FSM_EVENT 	event;
    NET_LAYER::NETWORK_HEADER   header_t;
    NET_LAYER::NETWORK_CHUNK    chunk_t;

    NETDEST_FILTER 	*p_netdest_filter;

    m_drm_error_response_headers.Clear();
    m_drm_error_response_chunks.Clear();
    if (status == MS_STATUS_OK)
    {
	XDEBUG_TRACE1_1("hMC=0x%x. Got DRM INFO, trying to send it to the client",
			GetXconnection());
	header_t.m_type = NET_LAYER::E_NETWORK_HEADER_RESPONSE;
	header_t.u.m_response_status = MS_STATUS_OK;
	m_drm_error_response_headers.Insert(&header_t);

	header_t.m_type = NET_LAYER::E_NETWORK_HEADER_DRM_LICENSE;
	header_t.u.m_drm_license.length = license_length;
	header_t.u.m_drm_license.p_buf = license;

	m_drm_error_response_headers.Insert(&header_t);

	header_t.m_type = NET_LAYER::E_NETWORK_HEADER_DRM_SUB_LICENSE;
	header_t.u.m_drm_sub_license.length = sublicense_length;
	header_t.u.m_drm_sub_license.p_buf = sublicense;

	m_drm_error_response_headers.Insert(&header_t);

	header_t.m_type = NET_LAYER::E_NETWORK_HEADER_CHUNKED_ENCODING;
	m_drm_error_response_headers.Insert(&header_t);

	chunk_t.m_p_buff = (char*)DRM_ERROR_NULL_PACKETS;
	chunk_t.m_buff_length = sizeof(DRM_ERROR_NULL_PACKETS);
	m_drm_error_response_chunks.Insert(&chunk_t);
    }
    else
    {
	XDEBUG_WARN1_1("hMC=0x%x. Failed to get DRM INFO, trying to send HTTP 500 to the client",
		       GetXconnection());
	header_t.m_type = NET_LAYER::E_NETWORK_HEADER_RESPONSE;
	header_t.u.m_response_status = MS_STATUS_ERROR;
	m_drm_error_response_headers.Insert(&header_t);
    }


    if (m_xcon_state_bit_map & E_ITEM_TRANSCODE_PB_TO_NET_STATE_PLAYING)
    {
	p_netdest_filter = (NETDEST_FILTER*)GetFilter(E_MS_FILTER_TYPE_NET_DEST);
	p_netdest_filter->SendOutOfBandResponse(&m_drm_error_response_headers,
						&m_drm_error_response_chunks,
						DRMErrorSendCompletedCallback);
    }
    else
    {
	HTTP_NET_LAYER::SendInfoAndClose(HttpSendInfoAndCloseCallback,
					 this,
					 m_params.net_descriptors.data_socket_info.http_server_handle,
					 m_params.net_descriptors.data_socket_info.socket_fd,
					 &m_drm_error_response_headers);

	m_drm_error_license_sent = true;
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	event.u.done_event.result = MS_STATUS_OK;
	event.u.done_event.p_out_params = NULL;
	ActionFsm(&event);
    }
}


/**
 * @brief
 *  in case of PMT change, according to WP2671, MS should:
 *  1. stop injection data to DEMUX
 *  2. send the remaining transcoded data to client
 *  3. send chunk 0 and next position the client should seek to
 *  4. raise MSSI for closing the media connection.
 *
 *  Item is responsible:
 *  1. halt further pumping.
 *  2. notify transcoder_eof_sync no more data is pushed to DEMUX
 *  3. handle event EDGE_REACHED from transcoder_eof_sync,
 *   which indicate dest finish consuming the remaining data in the
 *   OUTPUT_BUFFER, and raise the suitable MSSI.
 *
 * @param action_id
 * @param is_do
 *
 * @temporal asynchronous
 * @sa
 */
void ITEM::TranscodingPmtChangeActionHandler(
    _in_ uint32_t action_id,
    _in_ XBOOL is_do)
{
    XDEBUG_DEFINE_FUNC_INFO("TranscodingPmtChangeActionHandler");
    ITEM_ACTION_FSM_EVENT event;
    TRANSCODER_EOF_SYNC_FILTER  *p_transcoder_eof_sync = NULL;
    XDEBUG_TRACE1_0("In");

    MS_ASSERT(action_id == (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_HANDLE_PMT_CHANGE);
    MS_ASSERT(is_do); /* Only DO operation is expected for this activity */
    if (!is_do)
    {
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
	event.u.undone_event.result = MS_STATUS_ERROR;
	ActionFsm(&event);
    }
    else
    {
	/* set flag to identify the case of PMT change when handling EDGE_REACHED event.
	   this flag will be reset in one of two (what cames first):
	   1. on EDGE_REACHED event from transcoder_eof_sync. at this point item completes the
	      handling of PMT change.
	   2. on halt pumping job, which imply the streaming was stopped. from this point
	      the PMT change is no longer relevant. (for example, receiving new request
	      from client before EDGE_REACHED event was raised)
	*/
	m_is_handling_pmt_change = true;

	XDEBUG_TRACE1_0("halt further pumping to DEMUX");
	m_p_buffer_pump->StallPushingDataToDest();

	p_transcoder_eof_sync = (TRANSCODER_EOF_SYNC_FILTER*)GetFilter(
	    E_MS_FILTER_TYPE_TRANSCODER_EOF_SYNC);
	if(p_transcoder_eof_sync != NULL)
	{
	    XDEBUG_TRACE1_0("notify transcoder_eof_sync that data injection was stopped");
	    p_transcoder_eof_sync->DataInjectionStopped();
	}
	else
	{
	    MS_ASSERT_ZERO("no TRANSCODER_EOF_SYNC_FILTER!!!");
	}

	event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	event.u.done_event.result = MS_STATUS_OK;
	event.u.done_event.p_out_params = NULL; /* no need to merge params */
	ActionFsm(&event);
    }
}

/*---------------------------------------------------------------------------*/
void ITEM::SetTranscodingGrowingStatusActionHandler(
    _in_ uint32_t action_id,
    _in_ XBOOL is_do)
{
    XDEBUG_DEFINE_FUNC_INFO("SetTranscodingGrowingStatusActionHandler");

    MS_STATUS                   result = MS_STATUS_OK;
    ITEM_ACTION_FSM_EVENT       event;
    TRANSCODER_EOF_SYNC_FILTER *p_transcoder_eof_sync = NULL;
    XDEBUG_TRACE1_0("In");

    MS_ASSERT(action_id == (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_SET_GROWING_STATUS);
    MS_ASSERT(is_do); /* Only DO operation is expected for this activity */

    if (!is_do)
    {
        event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
        event.u.undone_event.result = MS_STATUS_ERROR;
        ActionFsm(&event);
    }
    else
    {
        if ((m_params.params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS) &&
            (m_params.net_descriptors.net_params_bit_mask & (uint32_t)E_ITEM_NET_PARAM_TYPE_TRANSCODE_GROWING_STATUS))
        {
            if ((m_params.net_descriptors.is_growing_source.current_growing_state == false) &&
                (m_params.net_descriptors.is_growing_source.previous_growing_state == true))
            {
                XDEBUG_TRACE1_0("source has stopped growing");
                p_transcoder_eof_sync = (TRANSCODER_EOF_SYNC_FILTER*)GetFilter(E_MS_FILTER_TYPE_TRANSCODER_EOF_SYNC);
                if (p_transcoder_eof_sync != NULL)
                {
                    XDEBUG_TRACE1_0("notify transcoder_eof_sync that source stopped growing");
                    p_transcoder_eof_sync->GrowingSourceStoppedGrowing();
                }
                else
                {
                    MS_ASSERT_ZERO("no transcoder_eof_sync");
                    result = MS_STATUS_ERROR;
                }
            }
        }
        else
        {
            MS_ASSERT_ZERO("net descriptors or growing status not set");
            result = MS_STATUS_ERROR;
        }

        event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
        event.u.done_event.result = result;
        event.u.done_event.p_out_params = NULL; /* no need to merge params */
        ActionFsm(&event);
    }
}


/*---------------------------------------------------------------------------*/
void ITEM::TranscodingDRMErrorHandled(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("TranscodingDRMErrorHandled");
    XDEBUG_TRACE1_2("hMC=0x%x. Done self handling DRM error, status = %s",
		    p_item->GetXconnection(),
		    MS_COMMON::StatusToString(result));
}

/*---------------------------------------------------------------------------*/
void ITEM::GetNextSublicenseHandler(
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
/*!<
  \Description: Handles a get next sublicense action
  \Parameters:
  \- action_id : ID of the action
  \- is_do : Weather to do or undo this action - must be true.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GetNextSublicenseHandler");

    DRM_LICENSE_MGR_FILTER *p_drm_license_mgr =
                (DRM_LICENSE_MGR_FILTER*)GetFilter(E_MS_FILTER_TYPE_DRM_LICENSE_MGR_FILTER);

    MS_ASSERT(action_id == (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_GET_NEXT_SUBLICENSE)
    MS_ASSERT(NULL != p_drm_license_mgr)

    if (NULL != p_drm_license_mgr)
    {
        /* Get the next sublicense from the last set position */
        p_drm_license_mgr->GetNextSubLicense(m_params.pos.packet_pos,
                                             GetNextSublicenseCallback,
                                             this);
    }
}

void ITEM::GetNextSublicenseCallback(
    _in_ void *                 user_data,
    _in_ MS_STATUS              ms_status,
    _in_ XBOOL                  next_sublicense_found,
    _in_ XI64                   position_by_packet,
    _in_ uint32_t               data_length,
    _in_ uint8_t                 *pData)
{
/*!<
  \Description: Callback from the DRM License Manager
  \Parameters:
  \- user_data : Data passed in the call GetNextSubLicense
  \- ms_status : Status of the request
  \- next_sublicense_found : Whether the next sublicense was found
  \- position_by_packet : Packet position of the next sublicense
  \- data_length : Length of the sublicense data
  \- pData : Pointer to array containing the sublicense
  \*---------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetNextSublicenseCallback");

    ITEM *p_item = (ITEM*)user_data;
    ITEM_ACTION_FSM_EVENT event;
    ITEM_PARAMS out_params;
    uint32_t min_data_length = data_length;
    XI64 packet_size64;

    MS_ASSERT(ms_status == MS_STATUS_OK);

    out_params.params_bit_mask = (uint32_t)E_ITEM_PARAM_TYPE_EXT_PARAMS;
    out_params.ext_params_bit_mask = (uint32_t)E_ITEM_EXT_PARAM_TYPE_NEXT_SUBLICENCE;

    if ((ms_status == MS_STATUS_OK) &&
        (next_sublicense_found == XTRUE))
    {
        /* calculate position in bytes from packet number */
        XI64SetLong(&packet_size64, 0, p_item->GetPacketSize());
        XI64Mul(&out_params.drm_sublicense_info.next_sublicense_position,
                &position_by_packet,
                &packet_size64);

        /* length of the sublicense blob */
        MS_ASSERT(min_data_length <= DRM_CLIENT_SUBLICENSE_INDEX_LEN);
        if (min_data_length > DRM_CLIENT_SUBLICENSE_INDEX_LEN)
        {
            min_data_length = DRM_CLIENT_SUBLICENSE_INDEX_LEN;
        }
        out_params.drm_sublicense_info.sublicense_len = min_data_length;

        /* copy the sublicense blob to the param */
        memcpy(&out_params.drm_sublicense_info.sublicense_buffer,
               pData,
               min_data_length);
    }
    else
    {
        XI64SetLong(&out_params.drm_sublicense_info.next_sublicense_position,
                    0, 0U);
        out_params.drm_sublicense_info.sublicense_len = 0U;
    }

    XDEBUG_TRACE1_3("next sublicense found = %d "
                    "position=%s "
                    "data_length=%d",
                    next_sublicense_found,
                    XI64ToChar(&out_params.drm_sublicense_info.next_sublicense_position),
                    out_params.drm_sublicense_info.sublicense_len);

    event.u.done_event.result = ms_status;
    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
    event.u.done_event.p_out_params = &out_params;
    p_item->ActionFsm(&event);
}

#endif /* ENABLE_TRANSCODING */


/*---------------------------------------------------------------------------*/
void ITEM::SetNoEncryptionActionHandler(
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
/*!<
  \Description: Handles a set no encryption action
  \Parameters:
  \- p_this : Pointer to this item.
  \- action_id : ID of the action
  \- is_do : Weather to do or undo this action - must be true.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SetNoEncryptionActionHandler");
    XDEBUG_TRACE1_0("In");
    ITEM_ACTION_FSM_EVENT event;

/* The DRM filters are not in use in ABR projects */
#if defined(MS_ENABLE_DRM) && defined(SYSTEM_TYPE_FUSION)

    DRM_PUSH_FILTER *p_drm_push_filter;
    DRM_PULL_FILTER *p_drm_pull_filter;

    MS_ASSERT((action_id == (uint32_t)E_ITEM_LOCAL_PB_ACT_SET_NO_ENCRYPTION) ||
	      (action_id == (uint32_t)E_ITEM_LOCAL_REC_ACT_SET_NO_ENCRYPTION) ||
	      (action_id == (uint32_t)E_ITEM_LIVE_TO_NET_ACT_SET_NO_ENCRYPTION) ||
	      (action_id == (uint32_t)E_ITEM_IPTV_REC_ACT_SET_NO_ENCRYPTION) ||
	      (action_id == (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_SET_NO_ENCRYPTION) ||
	      (action_id == (uint32_t)E_ITEM_PB_TO_NET_ACT_SET_NO_ENCRYPTION) ||
	      (action_id == (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_SET_NO_ENCRYPTION));

    MS_ASSERT(XTRUE == is_do);

    /* playback */
    if (MS_XCON_TYPE_LOCAL_PLAYBACK == m_xcon_type)
    {
	if (m_xcon_state_bit_map &(uint32_t)E_ITEM_LOCAL_PB_STATE_BUFFERING)
	{
	    XDEBUG_ASSERT_ZERO("DRMSI arrived after start buffering!");
	}
	else
	{
	    p_drm_pull_filter = (DRM_PULL_FILTER*)GetFilter(E_MS_FILTER_TYPE_DRM_PULL_FILTER);
	    if (p_drm_pull_filter != XNULL)
	    {
		p_drm_pull_filter->SetPassThroughMode();
	    }
	}
    }

    /* STREAM FROM NET */
    if (MS_XCON_TYPE_STREAM_FROM_NETWORK == m_xcon_type)
    {
	if (m_xcon_state_bit_map &(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_BUFFERING)
	{
	    XDEBUG_ASSERT_ZERO("DRMSI arrived after start buffering!");
	}
	else
	{
	    p_drm_pull_filter = (DRM_PULL_FILTER*)GetFilter(E_MS_FILTER_TYPE_DRM_PULL_FILTER);
            if (p_drm_pull_filter != XNULL)
            {
                p_drm_pull_filter->SetPassThroughMode();
            }
        }

    }

    /* Record */
    if (MS_XCON_TYPE_LOCAL_RECORD == m_xcon_type)
    {
        if (m_xcon_state_bit_map &(uint32_t)E_ITEM_LOCAL_REC_STATE_RECORDING)
        {
            XDEBUG_ASSERT_ZERO("DRMSI arrived after start recording!");
        }
        else
        {
            p_drm_push_filter = (DRM_PUSH_FILTER*)GetFilter(E_MS_FILTER_TYPE_DRM_PUSH_FILTER);
            if (p_drm_push_filter != XNULL)
            {
                p_drm_push_filter->SetPassThroughMode();
            }
        }
    }

    /* IPTV Record */
    if (MS_XCON_TYPE_IPTV_RECORD == m_xcon_type)
    {
        if (m_xcon_state_bit_map &(uint32_t)E_ITEM_IPTV_REC_STATE_RECORDING)
        {
            XDEBUG_ASSERT_ZERO("DRMSI arrived after start IPTV recording!");
        }
        else
        {
            p_drm_push_filter = (DRM_PUSH_FILTER*)GetFilter(E_MS_FILTER_TYPE_DRM_PUSH_FILTER);
            if (p_drm_push_filter != XNULL)
            {
                p_drm_push_filter->SetPassThroughMode();
            }
        }
    }


    /* LIVE_TO_NET*/
    if (MS_XCON_TYPE_LIVE_TO_NET == m_xcon_type)
    {
	if (m_xcon_state_bit_map &(uint32_t)E_ITEM_LIVE_TO_NET_STATE_PLAYING)
        {
            XDEBUG_TRACE1_0("DRMSI arrived after start Playing - ignoring");
        }
        else
        {
            p_drm_push_filter = (DRM_PUSH_FILTER*)GetFilter(E_MS_FILTER_TYPE_DRM_PUSH_FILTER);
            if (p_drm_push_filter != XNULL)
            {
                p_drm_push_filter->SetPassThroughMode();
            }
        }
    }

    /* PB_TO_NET*/
    if (MS_XCON_TYPE_PLAYBACK_TO_NETWORK == m_xcon_type)
    {
	if (m_xcon_state_bit_map &(uint32_t)E_ITEM_PB_TO_NET_STATE_PLAYING)
        {
            XDEBUG_TRACE1_0("DRMSI arrived after start Playing - ignoring");
        }
        else
        {
            p_drm_pull_filter = (DRM_PULL_FILTER*)GetFilter(E_MS_FILTER_TYPE_DRM_PULL_FILTER);
            if (p_drm_pull_filter != XNULL)
            {
                p_drm_pull_filter->SetPassThroughMode();
            }
        }
    }

    if (MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK == m_xcon_type)
    {
	if (m_xcon_state_bit_map &(uint32_t)E_ITEM_PB_CA_TO_NET_STATE_PLAYING)
        {
            XDEBUG_TRACE1_0("DRMSI arrived after start Playing - ignoring");
        }
        else
        {
            p_drm_push_filter = (DRM_PUSH_FILTER*)GetFilter(E_MS_FILTER_TYPE_DRM_PUSH_FILTER);
            if (p_drm_push_filter != XNULL)
            {
                p_drm_push_filter->SetPassThroughMode();
            }
        }
    }

    /* TRANSCODE_PB_TO_NET */
    if (MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET == m_xcon_type)
    {
	if (m_xcon_state_bit_map &(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_STATE_PLAYING)
        {
            XDEBUG_TRACE1_0("DRMSI arrived after start Playing - ignoring");
        }
        else
        {
            p_drm_pull_filter = (DRM_PULL_FILTER*)GetFilter(E_MS_FILTER_TYPE_DRM_PULL_FILTER);
            if (p_drm_pull_filter != XNULL)
            {
                p_drm_pull_filter->SetPassThroughMode();
            }
	    p_drm_push_filter = (DRM_PUSH_FILTER*)GetFilter(E_MS_FILTER_TYPE_DRM_PUSH_FILTER);
            if (p_drm_push_filter != XNULL)
            {
                p_drm_push_filter->SetPassThroughMode();
            }
        }
    }

#endif /* defined(MS_ENABLE_DRM) && defined(SYSTEM_TYPE_FUSION) */

    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
    event.u.done_event.result = MS_STATUS_OK;
    event.u.done_event.p_out_params = NULL;
    ActionFsm(&event);
}

#if defined ENABLE_STREAM_FROM_NETWORK || defined ENABLE_STREAM_TO_NETWORK
/*---------------------------------------------------------------------------*/
void ITEM::SetSocketPriotiryActionHandler(
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
{

    XDEBUG_DEFINE_FUNC_INFO("SetSocketPriotiryActionHandler");

    XBOOL 		 	 is_report_action_failed = XFALSE;
    ITEM_ACTION_FSM_EVENT 	 event;
    NET_LAYER::SOCKET_PRIORITY   socket_priority;
    ITEM_VARIABLE item_var;

    GetVariable(E_ITEM_VAR_TYPE_DEST_ID_INFO, &item_var);
    socket_priority = item_var.u.dest_id_info_data.socket_priority;
    /* verify that the socket priority is set properly */
    MS_ASSERT(socket_priority != NET_LAYER::SOCKET_PRIORITY_INVALID)



    if ((m_xcon_type == MS_XCON_TYPE_PLAYBACK_TO_NETWORK) ||
        (m_xcon_type == MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK) ||
        (m_xcon_type == MS_XCON_TYPE_LIVE_TO_NET))
    {
#ifdef ENABLE_STREAM_TO_NETWORK
	NETDEST_FILTER 	 *p_netdest_filter = (NETDEST_FILTER*)XNULL;

	p_netdest_filter = (NETDEST_FILTER*)GetFilter(E_MS_FILTER_TYPE_NET_DEST);

	if (p_netdest_filter != XNULL)
	{
	    XDEBUG_TRACE1_0("-MS_NETWORK_SERVER- setting netdst socket priority");

	    p_netdest_filter->SetSocketPriority(SetSocketPriortiyDoneCallback,
						socket_priority,
						this);
	}
	else /* failed to find filter */
	{
	    is_report_action_failed = XTRUE;
	    MS_ASSERT_ZERO("Failed to get NETDEST filter from item");
	    /*set the flag for run that we failed but raise OK  */
	    XDEBUG_TRACE1_0("-MS_NETWORK_SERVER- error occured while trying to set the socket priority");
	}
#else
    MS_ASSERT_ZERO("ENABLE_STREAM_TO_NETWORK is not defined");
#endif

    }
    else if (m_xcon_type == MS_XCON_TYPE_STREAM_FROM_NETWORK)
    {
#ifdef ENABLE_STREAM_FROM_NETWORK
	PULL_NETSRC_FILTER  *p_pull_netsrc_filter = (PULL_NETSRC_FILTER*)XNULL;

	p_pull_netsrc_filter = (PULL_NETSRC_FILTER*)GetFilter(E_MS_FILTER_TYPE_PULL_NET_SRC);

	if (p_pull_netsrc_filter != XNULL)
	{
	    XDEBUG_TRACE1_0("-MS_NETWORK_CLIENT- setting netsrc socket priority");
	    p_pull_netsrc_filter->SetSocketPriority(SetSocketPriortiyDoneCallback,
						    socket_priority,
						    this);
	}
	else /* failed to find filter */
	{
	    is_report_action_failed = XTRUE;
	    MS_ASSERT_ZERO("Failed to get PULL_NETSRC filter from item");
	    /*set the flag for run that we failed but raise OK  */
	    XDEBUG_TRACE1_0("-MS_NETWORK_CLIENT- error occured while trying to set the socket priority");

	}
#else
	MS_ASSERT_ZERO("ENABLE_STREAM_FROM_NETWORK is not defined");
#endif

    }
    else
    {
	MS_ASSERT_ZERO("unexpected xcon type");
    }

    if(is_report_action_failed == XTRUE)
    {
	/*send event to action FSM  */
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	event.u.done_event.p_out_params = NULL;
	event.u.done_event.result = MS_STATUS_ERROR;
	ActionFsm(&event);
    }

    return;
}

#endif


#ifdef ENABLE_IPTV_LIVE

void ITEM::SendEmptyEcmBlob()
{
    XDEBUG_DEFINE_FUNC_INFO("SendEmptyEcmBlob");
    XDEBUG_TRACE1_0("Raising empty Ecm blob");

    ITEM_EVENT event;
    event.type = E_ITEM_EVENT_TYPE_ECM;

    event.u.ecms.size 	      	 	 = 0; // total_blob_length;
    event.u.ecms.p_data 	      	 = NULL; // ecms_blob;
    event.u.ecms.p_start_packet_num 	 = &ms_one64; // p_ecm_start_packet;
    event.u.ecms.num_ecms 	      	 = 0; // ecm_count;
    event.u.ecms.ecms_flags.first_data_blob = XTRUE;  //m_is_first_ecm_in_session;
    event.u.ecms.ecms_flags.is_content_lost = XFALSE; //m_is_chunk_loss_reported;
    event.u.ecms.ecms_flags.is_content_jump = XFALSE; //XBOOLIFY(m_pump_fsm_state == E_PUMP_FSM_STATE_WAIT_SET_POSITION);

    RaiseEvent(&event);
}

/*---------------------------------------------------------------------------*/
void ITEM::FinishPrepareActionHandler(_in_ uint32_t action_id, _in_ XBOOL is_do)
/*!<
  \Description: Handles a E_ITEM_UDP_CLIENT_ACT_FINISH_PREPARE action
  \Parameters:
  \- action_id : ID of the action - must be E_ITEM_UDP_CLIENT_ACT_FINISH_PREPARE
  \- is_do : Weather to do or undo this action.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("FinishPrepareActionHandler");

    MS_ASSERT(action_id == (uint32_t)E_ITEM_UDP_CLIENT_ACT_FINISH_PREPARE);
    int graph_id = MS_GRAPH_ID_INVALID;

    if (!m_rcc_settings.is_rcc_enabled)
    {
	MS_ASSERT(E_ITEM_UDP_CLIENT_STATE_BUFFERING & m_xcon_state_bit_map);

        /* TODO: check if we need to wait until blob is sent */
        SendEmptyEcmBlob();

	XDEBUG_TRACE1_0("-MS_RCC- RCC is disabled, performing MS_GRAPH_ID_RUN_STREAM_FROM_NET graph");
	graph_id = MS_GRAPH_ID_RUN_STREAM_FROM_NET;
    }
    else
    {
	XDEBUG_TRACE1_0("-MS_RCC- RCC is enabled, performing MS_GRAPH_ID_WAIT_FIRST_READ graph, no injection yet");

	graph_id = MS_GRAPH_ID_WAIT_FIRST_READ;
    }
    MS_ASSERT(MS_GRAPH_ID_INVALID != graph_id);

    int graph_index = ActionIDToGraphIndex(m_xcon_type, action_id);

    m_current_graph_index = graph_index;

    if (is_do)
    {
	GRAPH_ENGINE::InitGraph(
	    &m_graphs[graph_index],
	    MS_GetGraphDescription(graph_id),
	    this,
	    GraphInfoCallback,
	    GraphEngineJobCallback);

	DoGraph(graph_index);
    }
    else
    {
	UndoGraph(graph_index);
    }
}



/*---------------------------------------------------------------------------*/
void ITEM::StartRunningActionHandler(_in_ uint32_t action_id, _in_ XBOOL is_do)
/*!<
  \Description: Handles a first read action
  \Parameters:
  \- action_id : ID of the action - must be E_ITEM_UDP_CLIENT_ACT_START_RUNNING
  \- is_do : Weather to do or undo this action - must be true.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("StartRunningActionHandler");

    MS_ASSERT(action_id == (uint32_t)E_ITEM_UDP_CLIENT_ACT_START_RUNNING);

    if (m_rcc_settings.is_rcc_enabled)
    {
	int graph_id = MS_GRAPH_ID_RUN_STREAM_FROM_NET;
	int graph_index = ActionIDToGraphIndex(m_xcon_type, action_id);

	m_current_graph_index = graph_index;

	if (XTRUE == is_do)
	{
	    GRAPH_ENGINE::InitGraph(
		&m_graphs[graph_index],
		MS_GetGraphDescription(graph_id),
		this,
		GraphInfoCallback,
		GraphEngineJobCallback);

	    DoGraph(graph_index);
	}
	else
	{
	    UndoGraph(graph_index);
	}
    }
    else
    {
	ITEM_ACTION_FSM_EVENT event;
	if (XTRUE == is_do)
	{
	    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	    event.u.done_event.p_out_params = NULL;
	    event.u.done_event.result = MS_STATUS_OK;
	}
	else
	{
	    event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
	    event.u.undone_event.result = MS_STATUS_OK;
	}
	ActionFsm(&event);
    }
}

#endif


/*---------------------------------------------------------------------------*/
void ITEM::SetSpeedActionHandler(
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
/*!<
  \Description: Handles a set speed action
  \Parameters:
  \- p_this : Pointer to this item.
  \- action_id : ID of the action - must be E_ITEM_LOCAL_PB_ACT_SET_SPEED
  \- is_do : Weather to do or undo this action - must be true.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SetSpeedActionHandler");

    ITEM_ACTION_FSM_EVENT event;
#ifdef ENABLE_PVR
    ITEM_PARAMS out_params;
#endif

    MS_ASSERT((action_id == (uint32_t)E_ITEM_LOCAL_PB_ACT_SET_SPEED ) ||
	      (action_id == (uint32_t)E_ITEM_PB_TO_NET_ACT_SET_SPEED) ||
              (action_id == (uint32_t)E_ITEM_CLIENT_IMPORT_ACT_SET_SPEED));

    MS_ASSERT(is_do);

    if (!is_do)
    {
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
	event.u.undone_event.result = MS_STATUS_ERROR;
	ActionFsm(&event);
    }
    else
    {
#ifdef ENABLE_PVR
	if (m_xcon_type == MS_XCON_TYPE_PLAYBACK_TO_NETWORK)
	{
	    XDEBUG_TRACE1_2("hMC=%lu. SetSpeed in PB to net. "
			    "Setting m_src_reached_edge_of_file (current is %s) to XFALSE.",
			    m_xcon,
			    XBOOL_TO_STRING(m_src_reached_edge_of_file));
	    m_src_reached_edge_of_file = XFALSE;
	}

	/*
	  Today we really start reading data when playback item
	  reaches BUFFERING state. Until then we do not buffer any data
	  and therefore its enough to remember the speed in which
	  we should begin. Note that in the past buffering was
	  done at state ready_to_play but this was problematic
	  since only later we knew the video encoding and therefore
	  we did not know how to buffer i-frames for trick mode
	  playback
	*/

	if (m_p_transition_controller == NULL)
	{
	    MS_ASSERT_ZERO("set speed is not supported (m_p_transition_controller == NULL)!!!!");
	    /* fire the actino done event */
	    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	    event.u.done_event.result = MS_STATUS_ERROR;
	    event.u.done_event.p_out_params = NULL;
	    ActionFsm(&event);
	}
	else if(((m_xcon_type == MS_XCON_TYPE_LOCAL_PLAYBACK) &&
	    (m_xcon_state_bit_map &(uint32_t)E_ITEM_LOCAL_PB_STATE_BUFFERING)) || /* buffering in local playback or*/
	   ((m_xcon_type == MS_XCON_TYPE_PLAYBACK_TO_NETWORK) &&
	     (m_xcon_state_bit_map & (uint32_t)E_ITEM_PB_TO_NET_STATE_PLAYING) &&
	     (m_command_connection_is_yet_to_be_received == XFALSE)) || /* playing in playback to net */
	   ((m_xcon_type == MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK) &&
	     (m_xcon_state_bit_map & (uint32_t)E_ITEM_PB_CA_TO_NET_STATE_PLAYING) &&
	     (m_command_connection_is_yet_to_be_received == XFALSE)) || /* playing in playback ca to net */
	   ((m_xcon_type == MS_XCON_TYPE_CLIENT_IMPORT) &&
	    (m_xcon_state_bit_map &(uint32_t)E_ITEM_CLIENT_IMPORT_STATE_BUFFERING))) /* buffering in client import */
	{
	    MS_ASSERT((m_params.params_bit_mask &
		       (uint32_t)E_ITEM_PARAM_TYPE_SPEED));

	    /* ask transition controller to set the speed */
	    m_p_transition_controller->SetSpeed(m_params.speed,
						SetSpeedDoneCallback);
#ifdef ENABLE_DYNAMIC
	    if (WAIT_FRAME_PRESENTED_STATE_STALLED == m_waiting_for_frame_presented_state)
	    {
		if (IsTrickplay(m_params.speed) == XFALSE) /* MSCQ1094378_KW_MISRA.LOGIC.SIDEEFF */
		{
		    XDEBUG_TRACE1_0("-MS_SPLICE- polling state change to polling from stalled");
		    m_waiting_for_frame_presented_state = WAIT_FRAME_PRESENTED_STATE_POLLING ;
		    m_timer_pts_polling_for_frame_presented.Set(INITIAL_FRAME_POLL);
		}
	    }
#endif
	}
	else /* otherwise just remember the requested speed */
	{
	/*
	  params were stored - speed will change during prepare -
	  return action done
	*/

#ifdef ENABLE_DYNAMIC
	    if (XTRUE == m_is_edge_of_file)
	    {
		/*
		  if the new speed is not zero, remove the EOF flag.
		  this is to be compliant with the transition controller current implementation,
		  as in dynamic we do not pass through that code.
		*/
		if (m_params.speed != 0)
		{
		    m_is_edge_of_file = XFALSE ;
		}
	    }
#endif
	    memset(&out_params, 0, sizeof(ITEM_PARAMS));
	    out_params.params_bit_mask = (uint32_t)E_ITEM_PARAM_TYPE_SPEED;
	    out_params.speed = m_params.speed;

	    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	    event.u.done_event.result = MS_STATUS_OK;
	    event.u.done_event.p_out_params = &out_params;
	    ActionFsm(&event);
	}
#else /* ENABLE_PVR */
	MS_ASSERT_ZERO("Not supported in non-pvr build");

	/* fire the actino done event */
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	event.u.done_event.result = MS_STATUS_ERROR;
	event.u.done_event.p_out_params = NULL;
	ActionFsm(&event);

#endif
    }
}

/*---------------------------------------------------------------------------*/
void ITEM::FlushResetHandler(
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
/*!<

  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("FlushResetHandler");

    ITEM_ACTION_FSM_EVENT event;

    MS_ASSERT((action_id == (uint32_t)E_ITEM_LOCAL_LIVE_ACT_FORCE_FLUSH_RESET));

    MS_ASSERT(!is_do);

    if (is_do)
    {
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	event.u.undone_event.result = MS_STATUS_ERROR;
	event.u.done_event.p_out_params = NULL; /* no need to merge params */
	ActionFsm(&event);
    }
    else
    {
#ifdef ENABLE_DYNAMIC
	if (m_p_esp_filter != NULL)
	{
	    m_p_esp_filter->ForceReset(EspForcedResetDoneCallback,this);
	}
#else
	MS_ASSERT_ZERO("Not supported in non-Dynamic build");

	/* fire the actino done event */
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
	event.u.done_event.result = MS_STATUS_ERROR;
	event.u.done_event.p_out_params = NULL;
	ActionFsm(&event);

#endif
    }
}



#ifdef ENABLE_ABR
/*---------------------------------------------------------------------------*/
void ITEM::SetSpeedAbrActionHandler(
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
/*!<
  \Description: Handles a set speed action
  \Parameters:
  \- p_this : Pointer to this item.
  \- action_id : ID of the action - must be E_ITEM_LOCAL_PB_ACT_SET_SPEED
  \- is_do : Weather to do or undo this action - must be true.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SetSpeedAbrActionHandler");

    ITEM_ACTION_FSM_EVENT event;
    /* ITEM_PARAMS out_params; */

    MS_ASSERT((action_id == (uint32_t)E_ITEM_ABR_LIVE_ACT_SET_SPEED) || (action_id == (uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_SET_SPEED));
    MS_ASSERT(is_do);

    if (!is_do)
    {
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
	event.u.undone_event.result = MS_STATUS_ERROR;
	ActionFsm(&event);
    }
    else
    {
	MS_ASSERT((m_params.params_bit_mask &
		   (uint32_t)E_ITEM_PARAM_TYPE_SPEED));

	m_p_abrsrc->SetSpeed(m_params.speed,
			   SetSpeedDoneCallback);

    }
}

/*---------------------------------------------------------------------------*/
void ITEM::SetAbrModeActionHandler(
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
/*!<
  \Description: Handles a set speed action
  \Parameters:
  \- p_this : Pointer to this item.
  \- action_id : ID of the action - must be E_ITEM_LOCAL_PB_ACT_SET_SPEED
  \- is_do : Weather to do or undo this action - must be true.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SetAbrModeActionHandler");

    MS_ABR_STREAMING_MODE   	abr_streaming_mode = MS_ABR_STREAMING_MODE_INVALID;
    ITEM_ACTION_FSM_EVENT 	event;
    ITEM_PARAMS 		out_params;

    MS_ASSERT((action_id == (uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_SET_ABR_MODE) ||
	      (action_id == (uint32_t)E_ITEM_ABR_LIVE_ACT_SET_ABR_MODE) ||
	      (action_id == (uint32_t)E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_ACT_SET_ABR_MODE));




    if (!is_do)
    {
	/* in undo invalidating the streaming mode */
	m_p_abrsrc->SetABRStreamingMode(MS_ABR_STREAMING_MODE_INVALID);

	event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
	event.u.undone_event.result = MS_STATUS_OK;
	ActionFsm(&event);
    }
    else
    {
	if((m_xcon_type == MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE) || (m_xcon_type == MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD))
	{
	    abr_streaming_mode = MS_ABR_STREAMING_MODE_NDS_ABR;
	}
	else if((m_xcon_type == MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD) || (m_xcon_type == MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE))
	{
	    abr_streaming_mode = MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_PLAYBACK;
	}
	else if (m_xcon_type == MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD)
	{
	    abr_streaming_mode = MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD ;
	}
	else
	{
	    /* comment to suppress MISRA.IF.NO_ELSE; assert is out in release */
	    MS_ASSERT_ZERO("non an ABR connection type");
	}

	m_p_abrsrc->SetABRStreamingMode(abr_streaming_mode);

	/* empty the out params */
	memset(&out_params, 0, sizeof(ITEM_PARAMS));

	event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	event.u.done_event.result = MS_STATUS_OK;
	event.u.done_event.p_out_params = &out_params;
	ActionFsm(&event);
    }

    return;
}

#endif


void ITEM::BufferPumpEmptyBuffersDoneCallback(void *p_user_data, MS_STATUS result)
{
    ITEM_ACTION_FSM_EVENT  event;
    ITEM *p_this = (ITEM*)p_user_data;
    /* build the out params, and inform the action is done */
    event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
    event.u.done_event.result = result;
    event.u.done_event.p_out_params = NULL;

    p_this->ActionFsm(&event);
}


#if defined ENABLE_PVR || defined ENABLE_STREAM_FROM_NETWORK||defined ENABLE_ABR || defined MS_ENABLE_PLAY_FROM_NON_TS
/**
 * @brief Callback from the transition controller when the set speed request
 * is completed
 * @pre
 *
 * @param p_this Pointer to this item
 * @param ms_status Result of the set speed.
 *
 */
void ITEM::SetSpeedDoneCallbackHandler(_in_  uint32_t   speed,
				  _in_  MS_STATUS  ms_status)
{
    ITEM_ACTION_FSM_EVENT event;
    ITEM_PARAMS out_params;

    /* build the out params */
    memset(&out_params, 0, sizeof(ITEM_PARAMS));
    out_params.params_bit_mask = (uint32_t)E_ITEM_PARAM_TYPE_SPEED;
    out_params.speed = m_params.speed;

    /* fire the actino done event */
    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
    event.u.done_event.result = ms_status;
    event.u.done_event.p_out_params = &out_params;
    ActionFsm(&event);
}
#endif /* ENABLE_PVR || ENABLE_STREAM_FROM_NETWORK */

#ifdef ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK
/*---------------------------------------------------------------------------*/
void ITEM::PlayFromHorizontalSetSpeedActionHandler(
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
/*!<
  \Description: Handles a set speed action
  \Parameters:
  \- p_this : Pointer to this item.
  \- action_id : ID of the action - must be E_ITEM_LOCAL_PB_ACT_SET_SPEED
  \- is_do : Weather to do or undo this action - must be true.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("PlayFromHorizontalSetSpeedActionHandler");

    ITEM_ACTION_FSM_EVENT 	event;
    ITEM_PARAMS 		out_params;
    XLONG 			old_speed = m_p_pull_horizontal_netsrc->GetSpeed();
    XBOOL 			job_done = XTRUE;
    XDEBUG_TRACE1_0("");

    MS_ASSERT(action_id == (uint32_t)E_ITEM_PLAY_FROM_HORIZONTAL_ACT_SET_SPEED);

    MS_ASSERT(is_do);

    if (!is_do)
    {
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
	event.u.undone_event.result = MS_STATUS_ERROR;
	ActionFsm(&event);
    }
    else
    {
	if(m_xcon_state_bit_map &(uint32_t)E_ITEM_STREAM_FROM_NET_STATE_BUFFERING)
	{
		if ((m_is_edge_of_file) &&
		(m_params.speed != 0))
	    {
		m_is_edge_of_file = XFALSE;
		ResumeTrackingPosition();
	    }
	    /* first we check if speed has changed at all */
	    if (old_speed == m_params.speed)
	    {
		XDEBUG_TRACE1_0("speed hasn't changed, nothing to do");
	    }
	    else /* speed has indeed changed */
	    {
		SetAnchor(old_speed);
		/* if entering pause, need to stop updating position */
		if (m_params.speed == 0)
		{
		    XDEBUG_TRACE1_0("entering pause - not doing transition graph");
		    /* set old speed as item param - speed_before_pause */
		    m_last_speed_before_pause = old_speed;
		    /* filter will send decoder command and return old_speed */
		    m_p_pull_horizontal_netsrc->SetSpeed();

		}
		else /* not entering pause. */
		{
		    /* we already know that we are not entering pause, check if we are in pause and resuming the old speed
		     if this is the case we just need to set the decoder's speed to 1000 */
		    if (old_speed == 0 && (m_last_speed_before_pause == m_params.speed))
		    {
			XDEBUG_TRACE1_0("resuming same speed before pause - not doing transition graph");
			m_p_pull_horizontal_netsrc->SetSpeed();
		    }
		    else
		    {
			/* if we are here then we are not entering pause and we are not resuming from pause to the last non zero speed.
			 that means we have to run transition graph.
                         if the current speed is 0 then the last job of the graph graph will also set the decoder's speed to 1000*/
			int graph_id = MS_GRAPH_ID_STREAM_FROM_HORIZONTAL_TRANSITION;
			int graph_index = ActionIDToGraphIndex(m_xcon_type, action_id);

			MS_ASSERT((m_params.params_bit_mask &
				   (uint32_t)E_ITEM_PARAM_TYPE_SPEED));

			XDEBUG_TRACE1_0("Not Pausing or Resuming last speed, perform transition graph");
			/* don't raise job_done, it will be done at end of graph execution */
			job_done = XFALSE;
			/*stop tracking position*/
			m_track_position_time_paused = XTRUE;
			XDEBUG_TRACE1_2("stoping to track position at position (%d,%u)",
					MSUTILS::XI64Hi(&m_position_time64),
					MSUTILS::XI64Low(&m_position_time64));

			/* set speed is handled by the horizontal client transitions graph */
			GRAPH_ENGINE::InitGraph(
			    &m_graphs[graph_index],
			    MS_GetGraphDescription(graph_id),
			    this,
			    GraphInfoCallback,
			    GraphEngineJobCallback);
			m_current_graph_index = graph_index;

			DoGraph(graph_index);
		    }
		}
	    }
	}

	/* if not runnig graph, job is done, just remember the requested speed */
	if (job_done)
	{
	    /*
	       params were stored - speed will change during prepare -
	       return action done
	    */
	    memset(&out_params, 0, sizeof(ITEM_PARAMS));
	    out_params.params_bit_mask = (uint32_t)E_ITEM_PARAM_TYPE_SPEED;
	    out_params.speed = m_params.speed;

	    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	    event.u.done_event.result = MS_STATUS_OK;
	    event.u.done_event.p_out_params = &out_params;
	    ActionFsm(&event);
	}
    }
}
/*---------------------------------------------------------------------------*/
void ITEM::SetAnchor(int32_t speed)
{
    XDEBUG_DEFINE_FUNC_INFO("SetAnchor");
    /* update current position and remember new anchor point */
    if (IsTrackingPosition())
    {
	/* update current position by time */
	CalculateCurrentPositionByTimeSinceAnchor(speed,
						  &m_position_time64);
	/* and remember current time as anchor */
	m_last_position_anchor_time = MS_PORT_GetTimeInMilli();

	XDEBUG_TRACE1_3("update positions: current (%d, %u), anchor %ld",
			MSUTILS::XI64Hi(&m_position_time64),
			MSUTILS::XI64Low(&m_position_time64),
			m_last_position_anchor_time);
    }
}

/*---------------------------------------------------------------------------*/
void ITEM::NotifyNetResetCallback(_in_ ITEM *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ITEM_NotifyNetResetCallback");

    ITEM_ACTION_LIST action_list;
    ITEM_PARAMS item_params;

    XDEBUG_TRACE1_0("");

    /*calculate byte offset*/
    p_this->SetAnchor(p_this->m_params.speed);
    /*now position_time64 is up to date  */
    XDEBUG_TRACE1_2("using the folowing position for reopening the connection (%ld, %lu)",
		    MSUTILS::XI64Hi(&(p_this->m_position_time64)),
		    MSUTILS::XI64Low(&(p_this->m_position_time64)));

    /*stop tracking position until we get new content  */
    p_this->m_track_position_time_paused = XTRUE;
    /*init item params  */
    memset(&item_params, 0, sizeof(ITEM_PARAMS));
    /*init action list  */
    action_list.xcon_type = MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER;
    action_list.actions_bit_map = (uint32_t)E_ITEM_PLAY_FROM_HORIZONTAL_ACT_REOPEN_CONECTION;
    /*do action  */
    XDEBUG_TRACE1_0("calling ITEM_DoActionList E_ITEM_PLAY_FROM_HORIZONTAL_ACT_REOPEN_CONECTION [calling from item]");
    p_this->DoActionList(&action_list,&item_params,ReopenActionCallBack);

}

/*---------------------------------------------------------------------------*/
void ITEM::ReopenActionCallBack(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ReopenActionCallBack");
    XDEBUG_TRACE1_0("Transition Graph Finished");
}



/*---------------------------------------------------------------------------*/
void ITEM::HandleSetDecoderSpeedIfNeeded(
    JOB_OPERATION   operation)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSetDecoderSpeedIfNeeded");
    XDEBUG_ASSERT(m_xcon_type ==
		  MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    /* set decoders speed only if the current speed is 0 */
	    if (m_p_pull_horizontal_netsrc->GetSpeed() ==  0)
	    {
		m_p_pull_horizontal_netsrc->SetSpeed();
		XDEBUG_TRACE1_0("last job on transition graph - set decoder speed needed (changing speed from pause)");
	    }
	    else
	    {
		m_p_pull_horizontal_netsrc->SetSpeed();
		XDEBUG_TRACE1_0("last job on transition graph - set decoder speed not needed needed (last speed is not pause)");
	    }
	    /*notify that the job is done */
	    GRAPH_ENGINE::JobDone(&m_graphs[m_current_graph_index],
				MS_JOB_ID_SET_DECODER_SPEED_IF_NEEDED,
				MS_STATUS_OK);

	    break;
	case E_JOB_OPERATION_UNDO:
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}
/*---------------------------------------------------------------------------*/
void ITEM::HandleHorizontalEmptyBuffers(
    JOB_OPERATION   operation)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleHorizontalEmptyBuffers");
    XDEBUG_ASSERT(m_xcon_type ==
		  MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER);
    switch(operation)
    {
	case E_JOB_OPERATION_DO:
	    m_p_buffer_pump->EmptyBuffers(XTRUE,HorizontalEmptyBuffersCallback,this);
	    break;
	case E_JOB_OPERATION_UNDO:
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }

}

/*---------------------------------------------------------------------------*/
void ITEM::HorizontalEmptyBuffersCallbackHandler(MS_STATUS result)
{

    GRAPH_ENGINE::JobDone(&m_graphs[m_current_graph_index],
			MS_JOB_ID_HORIZONTAL_EMPTY_BUFFERS,
			result);
}

/*---------------------------------------------------------------------------*/
void ITEM::HandlePrepareHorizontalPlayback(JOB_OPERATION operation)
{
    XDEBUG_DEFINE_FUNC_INFO("HandlePrepareHorizontalPlayback");
    XDEBUG_ASSERT(m_xcon_type ==
		  MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER);
    switch(operation)
    {
	case E_JOB_OPERATION_DO:
		/*set a pointer to a function in pull_horizontal_netsrc that will be used whne
		  the filter wants to set updated byte aproximation in item (now used when reopening
		  due to network problem)*/
	    m_p_pull_horizontal_netsrc->SetItemNotifyNetResetCallback(NotifyNetResetCallback);
	    /*ignore NSTP decoder events in case this this stream contains video component */
	    ((DISPLAY_FILTER*)m_p_sink_filter)->ShouldSetAudioEventsOn(XFALSE);
	    /* set buffer size in DC to horizontal buffer size  */
	    ((DISPLAY_FILTER*)m_p_sink_filter)->SetChunkInputBufferSize(HorizontalDemuxInputBufferSize188);

		GRAPH_ENGINE::JobDone(&m_graphs[m_current_graph_index],
				MS_JOB_ID_PREPARE_HORIZONTAL_PLAYBACK,
				MS_STATUS_OK);
		break;
	case E_JOB_OPERATION_UNDO:
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }

}




/*---------------------------------------------------------------------------*/
void ITEM::PlayFromHorizontalGetSpeedPositionActionHandler(
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
/*!<
  \Description: Handles a get speed and position  in a PLAY FROM HORIZONTAL connection
  \Parameters:
  \- p_this : Pointer to this item.
  \- action_id : ID of the action - must be E_ITEM_LOCAL_PB_ACT_GET_SPEED_POSITION
  \- is_do : Weather to do or undo this action - must be true.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("PlayFromHorizontalGetSpeedPositionActionHandler");

    ITEM_ACTION_FSM_EVENT 	event;
    ITEM_PARAMS 		out_params;

    MS_ASSERT(action_id ==(uint32_t)E_ITEM_PLAY_FROM_HORIZONTAL_ACT_GET_SPEED_POSITION);
    MS_ASSERT(is_do);

    if (!is_do)
    {
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
	event.u.undone_event.result = MS_STATUS_ERROR;
	ActionFsm(&event);
    }
    else
    {
	/* build the out params */
	memset(&out_params, 0, sizeof(ITEM_PARAMS));
	out_params.params_bit_mask =
	    (uint32_t)E_ITEM_PARAM_TYPE_POSITION |
	    (uint32_t)E_ITEM_PARAM_TYPE_SPEED;
	out_params.speed = m_params.speed;

	if (IsTrackingPosition())
	{
	    CalculateCurrentPositionByTimeSinceAnchor(m_params.speed, &out_params.pos.time_pos);
	}
	else /* not tracking position, use last position */
	{
	    /* set out params */
	    out_params.pos.time_pos = m_position_time64;
	}

	out_params.pos.from_where = m_position_ref_point;
	out_params.pos.type = MS_POSITION_TYPE_BY_TIME;

	/* fire the action done event */
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	event.u.done_event.result = MS_STATUS_OK;
	event.u.done_event.p_out_params = &out_params;
	    ActionFsm(&event);
    }
}



void ITEM::PauseTrackingPosition()
{
    XDEBUG_DEFINE_FUNC_INFO("PauseTrackingPosition");
    /* update current position by time */
    CalculateCurrentPositionByTimeSinceAnchor(m_params.speed,
					      &m_position_time64);
    XDEBUG_TRACE1_2("set current position to (%ld, %lu)",
		    MSUTILS::XI64Hi(&m_position_time64),
		    MSUTILS::XI64Low(&m_position_time64));

    /* set to XFALSE to signal that position should not change */
    m_track_position_time_paused = XTRUE;
}

void ITEM::ResumeTrackingPosition()
{
    XDEBUG_DEFINE_FUNC_INFO("ResumeTrackingPosition");
    /* check if tracking position is realy paused*/
    if(m_track_position_time_paused == XTRUE)
    {
    /* update anchor time */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
	uint32_t last_anchor= m_last_position_anchor_time;
#endif
	m_last_position_anchor_time = MS_PORT_GetTimeInMilli();
	XDEBUG_TRACE1_3("set new anchor to %ld old anchor was %ld tim diff is %u ",
			m_last_position_anchor_time, last_anchor,
			MSUTILS::CalcualateTimeDiff(last_anchor,m_last_position_anchor_time) );

    /* set to XTRUE to signal that position can now change */
    m_track_position_time_paused = XFALSE;
}
}

#endif /* ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK */

#ifdef ENABLE_DYNAMIC
XBOOL ITEM::IsTrickplay(
    _in_  int32_t                  speed)
{
    XDEBUG_DEFINE_FUNC_INFO("IsTrickplay");
    PLAYBACK_STRATEGY strategy;
    m_p_transition_controller->ResolveTrickplayStrategy(speed, &strategy);
    MS_ASSERT((E_PB_MODE_INVALID!=strategy.positioner_config.mode));
    return XBOOLIFY((strategy.positioner_config.mode==E_PB_MODE_I_FRAMES_FORWARD)
		    || (strategy.positioner_config.mode==E_PB_MODE_I_FRAMES_REVERSE));
}
#endif /*ENABLE_DYNAMIC*/


#ifdef ENABLE_STREAM_TO_NETWORK
/*---------------------------------------------------------------------------*/
/**
 * @brief action handler when need to send response to the client on HTTP Get request.
 *
 * @param p_this pointer to item.
 * @param action_id
 * @param is_do
 *
 * @temporal asynchronous, long
 */
void ITEM::HttpReqReceivedActionHandler(
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
{
    XDEBUG_DEFINE_FUNC_INFO("HttpReqReceivedActionHandler");
    MS_STATUS             ms_status = MS_STATUS_OK;
    ITEM_PARAMS  out_params;

    ITEM_ACTION_FSM_EVENT event;
    NETDEST_FILTER *p_netdest_filter;
    int  socket_fd;
    HTTPSERVER_API_Connection_t  http_server_handle;

    int graph_action_id;
    int graph_id;
    int graph_index;

    XDEBUG_TRACE1_0("in");

    MS_ASSERT(action_id == (uint32_t)E_ITEM_PB_TO_NET_ACT_HTTP_REQ_RECEIVED ||
              action_id == (uint32_t)E_ITEM_PB_CA_TO_NET_ACT_HTTP_REQ_RECEIVED ||
	      action_id == (uint32_t)E_ITEM_LIVE_TO_NET_ACT_HTTP_REQ_RECEIVED);

    MS_ASSERT(is_do);

    if (!is_do)
    {
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
	event.u.undone_event.result = MS_STATUS_ERROR;
	ActionFsm(&event);
    }
    else
    {
	if((m_params.net_descriptors.net_params_bit_mask & (uint32_t)E_ITEM_NET_PARAM_TYPE_SHOULD_REJECT_CLIENT_REQUEST)
	   && (m_params.net_descriptors.should_reject_client_request == true))
	{
	    XDEBUG_WARN1_0("Rejecting client request (media connection is close to an end)");
	    RejectClientHttpRequests();

	    /* notify FSM with status OK */
            event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
            event.u.done_event.p_out_params = NULL;
            event.u.done_event.result =MS_STATUS_OK;
            ActionFsm(&event);

	    return;
	}

	/* make sure that we received the Data channel [maybe we got it now...] */
	if((m_params.net_descriptors.net_params_bit_mask & (uint32_t)E_ITEM_NET_PARAM_TYPE_DATA_SOCKET_INFO)==0)
	{
	    XDEBUG_TRACE1_0("Got command-socket while data-socket is not available. Rejecting.");
	    socket_fd = m_params.net_descriptors.command_socket_info.socket_fd;
	    http_server_handle = m_params.net_descriptors.command_socket_info.http_server_handle;
	    HTTP_NET_LAYER::SendErrorAndClose(http_server_handle, socket_fd, MS_STATUS_NETWORK_IP_ERR_CONFLICT);
	    m_params.net_descriptors.net_params_bit_mask &= ~((uint32_t) E_ITEM_NET_PARAM_TYPE_COMMAND_SOCKET_INFO);

	    /* notify FSM with status OK, since ITEM_FatalError was already called,
	       and we do not want to trigger another error notification to the user */
	    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	    event.u.done_event.p_out_params = NULL;
	    event.u.done_event.result =MS_STATUS_OK;
	    ActionFsm(&event);

	    /* Finally raise error on the server */
	    FatalError(MS_STATUS_NETWORK_IP_ERR_CONFLICT);
	    return;
	}

	/*in case we have just received the the command channel */
	if(m_params.net_descriptors.net_params_bit_mask &
		  (uint32_t)E_ITEM_NET_PARAM_TYPE_COMMAND_SOCKET_INFO)
	{
	    XDEBUG_TRACE1_0("-MS_NETWORK_SERVER- Command channel http get request was received.");
	    /* check for conflict: if the command-socket is not expected, reject it */
	    if ((m_http_connection_first_stage_passed) && (!m_command_connection_is_yet_to_be_received))
	    {
		/* send error-response to the client */
		/* get socket descriptor */
		if ((m_params.params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS) &&
		    (m_params.net_descriptors.net_params_bit_mask & (uint32_t)E_ITEM_NET_PARAM_TYPE_DATA_SOCKET_INFO))
		{
		    socket_fd = m_params.net_descriptors.data_socket_info.socket_fd;
		    http_server_handle = m_params.net_descriptors.data_socket_info.http_server_handle;
		    XDEBUG_TRACE1_0("Confict with an already existing connections! sending error response to client and closing");
		    HTTP_NET_LAYER::SendErrorAndClose(http_server_handle, socket_fd, MS_STATUS_NETWORK_IP_ERR_CONFLICT);
		    m_params.net_descriptors.net_params_bit_mask &= ~((uint32_t)E_ITEM_NET_PARAM_TYPE_DATA_SOCKET_INFO);
		}
		/* notify FSM with status OK, since ITEM_FatalError was already called,
		   and we do not want to trigger another error notification to the user */
		event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
		event.u.done_event.p_out_params = NULL;
		event.u.done_event.result =MS_STATUS_OK;
		ActionFsm(&event);

		/* Finally raise error on the server */
		FatalError(MS_STATUS_NETWORK_IP_ERR_CONFLICT);
		return;
	    }

	    m_command_connection_is_yet_to_be_received = XFALSE;

	    /* If the http connection was fully established (data/data+command) and a RUN command was already given then run the appropriate graph */
            if (m_http_connection_first_stage_passed == XTRUE)
            {
		/*if there was an error in previous stage then we need to send error to action FSM   */
		if(m_error_on_first_stage_occured == XTRUE)
		{
		    XDEBUG_TRACE1_0("-MS_NETWORK_SERVER- an error was cached in early stage, sending error to action FSM");
		    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
		    event.u.done_event.p_out_params = NULL;
		    event.u.done_event.result = MS_STATUS_ERROR;
		    ActionFsm(&event);
		}
		else /*can execute the run graph  */
		{
		    if (m_timer_for_run.IsSet())
		    {
			XDEBUG_TRACE1_1("this=%p. Got required connections from the client. The run-API timer is cancelled",this);
			m_timer_for_run.Cancel();
		    }
		    XDEBUG_TRACE1_0("-MS_NETWORK_SERVER- MS_DEVICEMAN_Run was already called on this xcon - executing run graph");

	            graph_id = (m_xcon_type == MS_XCON_TYPE_PLAYBACK_TO_NETWORK) ? MS_GRAPH_ID_RUN_PLAYBACK_TO_NET :
	                       (m_xcon_type == MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK) ? MS_GRAPH_ID_RUN_CA_PLAYBACK_TO_NET :
	                       MS_GRAPH_ID_START_LIVE_TO_NET;

		    /*we would like to use graph index that corresoponds to the run action [and not the http cb action]
		      otherwise if we would use the http cb action id than when we will undo the graph we would use the run action id
		      and this will be a problem */
	            graph_action_id = (m_xcon_type == MS_XCON_TYPE_PLAYBACK_TO_NETWORK) ? (uint32_t)E_ITEM_PB_TO_NET_ACT_START_PLAY :
	                              (m_xcon_type == MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK) ? (uint32_t)E_ITEM_PB_CA_TO_NET_ACT_START_PLAY :
                                      (uint32_t)E_ITEM_LIVE_TO_NET_ACT_START_PLAY;

		    /*convert the run action id to graph index  */
		    graph_index = ActionIDToGraphIndex(m_xcon_type, graph_action_id);

		    XDEBUG_TRACE1_3("-MS_NETWORK_SERVER- Doing graph. xcon_type = %d, graph_action_id = %d, graph_index = %d",
				    m_xcon_type, graph_action_id, graph_index);

		    GRAPH_ENGINE::InitGraph(
                        &m_graphs[graph_index],
                        MS_GetGraphDescription(graph_id),
                        this,
                        ServerRunAndRequestGraphCallback,
                        GraphEngineJobCallback);
		    m_current_graph_index = graph_index;

		    DoGraph(graph_index);
		}
            }
	    else /*we received the command channel but run was not called yet  */
	    {
		XDEBUG_TRACE1_0("-MS_NETWORK_SERVER- Since MS_DEVICEMAN_Run was not called we cannot execute run graph. returning NOT_RUNNING");
		/*since we received the command channel callback - we need to set the flag to true for run */
		m_http_connection_first_stage_passed = XTRUE;
	    /* if this is the command channel, then we need to return to the caller and notify done,
	       as we don't need to send any response to the client. the response will be
	       part of the next issued command. */
		memset(&out_params, 0, sizeof(ITEM_PARAMS));
		out_params.net_descriptors.net_params_bit_mask = E_ITEM_NET_PARAM_TYPE_ACTION_DETAILED_RESULT;
		out_params.params_bit_mask = E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;
		out_params.net_descriptors.action_detailed_result = MS_STATUS_NOT_RUNNING;
		ms_status = MS_STATUS_OK;

		event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
		event.u.done_event.p_out_params = &out_params;
		event.u.done_event.result = ms_status;
		ActionFsm(&event);
	    }
	}
	else
	{
	    /* check for conflict with an already running connection
	              (this can happen if the client disconnected and reconnected,
		             while the server didn't detect the disconnection yet).
			            In this case - send error response and raise exception, so that MCM will restart the media-connection,
				    and the client will retry to connect after a timeout */
	    if(m_command_connection_is_yet_to_be_received == XFALSE)
	    {
		/* send error-response to the client */
		/* get socket descriptor */
		if ((m_params.params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS) &&
		    (m_params.net_descriptors.net_params_bit_mask & (uint32_t)E_ITEM_NET_PARAM_TYPE_DATA_SOCKET_INFO))
		{
		    socket_fd = m_params.net_descriptors.data_socket_info.socket_fd;
		    http_server_handle = m_params.net_descriptors.data_socket_info.http_server_handle;
		    XDEBUG_TRACE1_0("Confict with an already running connection! sending error response to client and closing");
		    HTTP_NET_LAYER::SendErrorAndClose(http_server_handle, socket_fd, MS_STATUS_NETWORK_IP_ERR_CONFLICT);
		    m_params.net_descriptors.net_params_bit_mask &= ~((uint32_t)E_ITEM_NET_PARAM_TYPE_DATA_SOCKET_INFO);
		}

		/* notify FSM with status OK, since ITEM_FatalError was already called,
		   and we do not want to trigger another error notification to the user */
		event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
		event.u.done_event.p_out_params = NULL;
		event.u.done_event.result =MS_STATUS_OK;
		ActionFsm(&event);

		/* Finally raise error on the server */
		FatalError(MS_STATUS_NETWORK_IP_ERR_CONFLICT);
		return;
	    }

	    /* Even though this is data channel, we need to understand few things:
	        do we support this version. ? we need to update our  param so it will be sent with the correct value. */
	    MS_ASSERT(m_params.net_descriptors.net_params_bit_mask &
		      (uint32_t)E_ITEM_NET_PARAM_TYPE_NET_PROTOCOL_VERSION);

	    /* If the GW's version is E_NETWORK_PROTOCOL_VERSION_DRM or higher, it can not support clients with lower version, becuase the DRM feature
	       required some changes in the NET_TAG_HEADER */
	    if ((NetworkInternalProtocolVersion >= E_NETWORK_PROTOCOL_VERSION_DRM) &&
		(m_params.net_descriptors.protocol_ver < E_NETWORK_PROTOCOL_VERSION_DRM))
	    {
		MS_ASSERT_ZERO("Client protocol-version is not supported by this GW (too old)!!! FATAL ERROR!!!");
		FatalError(MS_STATUS_NETWORK_ERROR);
		return;
	    }

	    if((m_params.net_descriptors.protocol_ver >= E_NETWORK_PROTOCOL_VERSION_TRICKMODE ) &&
	       (NetworkInternalProtocolVersion >= E_NETWORK_PROTOCOL_VERSION_TRICKMODE))
	    {
			m_command_connection_is_yet_to_be_received = XTRUE;
	    }
	    else
	    {
			/* we will not receive the command channel callback - we can set the flag to true for run */
			m_http_connection_first_stage_passed = XTRUE;
			m_command_connection_is_yet_to_be_received = XFALSE;
		}

	    m_params.net_descriptors.protocol_ver =
		(NETWORK_PROTOCOL_VERSION)MIN(m_params.net_descriptors.protocol_ver,NetworkInternalProtocolVersion);

		XDEBUG_TRACE1_2("-MS_NETWORK_SERVER- choose the min between the protocol version client=[%d] and server=[%d] and set as the version",
			    m_params.net_descriptors.protocol_ver,NetworkInternalProtocolVersion);

	    /* get a pointer to netdest filter, in order to update it with the params */
	    p_netdest_filter = (NETDEST_FILTER*)GetFilter(E_MS_FILTER_TYPE_NET_DEST);

	    if (p_netdest_filter != XNULL)
	    {
			XDEBUG_TRACE1_0("-MS_NETWORK_SERVER- calling net dest to open connection");
			ms_status = p_netdest_filter->OpenConnection(HttpReqRecievedDoneCallback);
	    }
	    else /* failed to find filter */
	    {
			MS_ASSERT_ZERO("Failed to get NETDEST filter from item");
			/*set the flag for run that we failed but raise OK  */
			XDEBUG_TRACE1_0("-MS_NETWORK_SERVER- error occured in http request action handler - cashing error for run");
			m_error_on_first_stage_occured = XTRUE;
			/*send event to action FSM  */
			ms_status = MS_STATUS_OK;
			event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
			event.u.done_event.p_out_params = NULL;
			event.u.done_event.result =ms_status;
			ActionFsm(&event);
	    }

	}
    }
}

/**
 * @brief rejecting client's DATA_SOCKET and COMMAND_SOCKET (if were set).
 * @temporal immediate
 */
void ITEM::RejectClientHttpRequests()
{
    XDEBUG_DEFINE_FUNC_INFO("RejectClientHttpRequests");

    MS_STATUS response_error = MS_STATUS_NETWORK_IP_ERR_CONNECTION_REFUSED;
    int  socket_fd;
    HTTPSERVER_API_Connection_t  http_server_handle;

    if(m_params.net_descriptors.net_params_bit_mask &
       (uint32_t)E_ITEM_NET_PARAM_TYPE_DATA_SOCKET_INFO)
    {
	XDEBUG_WARN1_0("Reject data socket");
	socket_fd = m_params.net_descriptors.data_socket_info.socket_fd;
	http_server_handle = m_params.net_descriptors.data_socket_info.http_server_handle;
	HTTP_NET_LAYER::SendErrorAndClose(http_server_handle, socket_fd, response_error);
	m_params.net_descriptors.net_params_bit_mask &= ~((uint32_t)E_ITEM_NET_PARAM_TYPE_DATA_SOCKET_INFO);
    }

    if (m_params.net_descriptors.net_params_bit_mask &
	(uint32_t)E_ITEM_NET_PARAM_TYPE_COMMAND_SOCKET_INFO)
    {
	XDEBUG_WARN1_0("Reject command socket");
	socket_fd = m_params.net_descriptors.command_socket_info.socket_fd;
	http_server_handle = m_params.net_descriptors.command_socket_info.http_server_handle;
	HTTP_NET_LAYER::SendErrorAndClose(http_server_handle, socket_fd, response_error);
	m_params.net_descriptors.net_params_bit_mask &= ~((uint32_t)E_ITEM_NET_PARAM_TYPE_COMMAND_SOCKET_INFO);
    }
}

/*---------------------------------------------------------------------------*/
/**
 * @brief action handler when a horizontal client's Get request is received during ongoing streaming to this client.
 *
 * @param p_this pointer to item.
 * @param action_id
 * @param is_do
 *
 * @temporal asynchronous, long
 */
void ITEM::HorizontalGetReqReceivedActionHandler(
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
{
    XDEBUG_DEFINE_FUNC_INFO("HorizontalGetReqReceivedActionHandler");

    ITEM_ACTION_FSM_EVENT event;
    ITEM_ACTION_LIST 	 action_list;

    XDEBUG_TRACE1_0("in");

    MS_ASSERT(action_id == (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_HTTP_REQ_RECEIVED);

    MS_ASSERT(is_do);

    MS_ASSERT((m_params.params_bit_mask &
		(uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS) &&
	       (m_params.net_descriptors.net_params_bit_mask &
		(uint32_t)E_ITEM_NET_PARAM_TYPE_DATA_SOCKET_INFO));

    if (!is_do)
    {
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
	event.u.undone_event.result = MS_STATUS_ERROR;
	ActionFsm(&event);
    }
    else
    {
	if (m_was_error_raised_for_horizontal == XFALSE)
	{
	    /* An Internal SetPosition transition is now required, based on the client's requested position.
	       For this purpose we will:
	       1. Stop the ongoing streaming, by undoing all the "START" graphs.
	       2. Do action list that includes:
	         2.1 Setting of the new position and new connection
	         2.2 doing all "START" graphs. */

	    /* Note 1: UndoActionList and then DoActionList should be called one after the other sequentially, without waiting for completeness of each other,
	       in order to add these 2 action-lists to item's queue together, and to prevent insertion of other action-list (by external API) between them. Since no async calls
	       are executed here (but only insertion of the lists to queue) - there is no possibilty that other api will be inserted in the middle */

	    /* Note 2: the reconnection-timer is canceled as part of undoing RUN_TRANSCODE_PLAY_TO_NET graph */

	    XDEBUG_TRACE1_0("New get request. Stopping the ongoing streaming, setting the required position and then restarting the streaming");
	    action_list.xcon_type = GetXconType();
	    BuildStopActionList(&action_list);
	    if (action_list.actions_bit_map != 0)
	    {
		UndoActionList(&action_list, ConnectionStopped);
	    }

	    BuildSetPosAndStartActionList(&action_list);
	    if (action_list.actions_bit_map != 0)
	    {
		DoActionList(&action_list, NULL, ConnectionRunningAfterSetPos);
	    }

	    /* release the queue by notifying that E_ITEM_TRANSCODE_PB_TO_NET_ACT_HTTP_REQ_RECEIVED done. */
	    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	    event.u.done_event.p_out_params = NULL;
	    event.u.done_event.result = MS_STATUS_OK;
	    ActionFsm(&event);
	}
	else
	{
	    /* the horizontal client's previous connection is no longer active (and time for reconnection already passed). the new GET request should not be served. */
	    XDEBUG_WARN1_0("The new GET from client can not be served because the media-connection is already in some closing state");
	    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	    event.u.done_event.p_out_params = NULL;
	    event.u.done_event.result =MS_STATUS_ERROR;
	    ActionFsm(&event);
	}
    }
}

void ITEM::BuildStopActionList(
    _in_ ITEM_ACTION_LIST   *p_action_list)
{
    XDEBUG_DEFINE_FUNC_INFO("BuildStopActionList");

    p_action_list->actions_bit_map = 0;

    /* currently supported for transcoding only */
    MS_ASSERT(p_action_list->xcon_type == MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET);

    /* build the action-list based on the xcon-type */
    if (p_action_list->xcon_type == MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET)
    {
	p_action_list->actions_bit_map =
	    (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_BUFFERING_GET_REQUEST | /* for stop buffering */
	    (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_TRANSCODING |
	    (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_DECODING_VIDEO |
	    (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_DECODING_AUDIO |
	    (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_AUDIO_ES_FILTER |
	    (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_VIDEO_ES_FILTER |
	    (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_PLAY;
    }
}

void ITEM::BuildSetPosAndStartActionList(
    _in_ ITEM_ACTION_LIST   *p_action_list)
{
    XDEBUG_DEFINE_FUNC_INFO("BuildSetPosAndStartActionList");

    p_action_list->actions_bit_map = 0;

    /* currently supported for transcoding only */
    MS_ASSERT(p_action_list->xcon_type == MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET);

    /* build the action-list based on the xcon-type */
    if (p_action_list->xcon_type == MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET)
    {
	p_action_list->actions_bit_map =
	    (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_BUFFERING_GET_REQUEST |
	    (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_TRANSCODING |
	    (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_DECODING_VIDEO |
	    (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_DECODING_AUDIO |
	    (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_AUDIO_ES_FILTER |
	    (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_VIDEO_ES_FILTER |
	    (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_PLAY;
    }
}


/**
 * @brief action handler for runPB to ne action
 * @pre
 *
 * @param p_this the item
 * @param action_id the action's id
 * @param is_do flag to indicate the actions type
 *
 * @temporal asynchronous, long
 * @sa
 */
void ITEM::RunPBToNetActionHandler(
        _in_ uint32_t action_id,
        _in_ XBOOL is_do)
{
    XDEBUG_DEFINE_FUNC_INFO("RunPBToNetActionHandler");
    XDEBUG_TRACE1_0("In");
    ITEM_ACTION_FSM_EVENT event;
    ITEM_PARAMS out_params;
    MS_STATUS ms_status;
    int graph_action_id;
    int graph_id;
    int graph_index;
    NETDEST_FILTER *p_netdest_filter;

    if (is_do == XFALSE)
    {
	if (m_timer_for_run.IsSet())
	{
	    XDEBUG_TRACE1_1("this=%p. Recieved stop. The run-API timer is cancelled",this);
	    m_timer_for_run.Cancel();
	}

	/* Note that a stop-request might be received BEFORE the "run" graph was executed, while waiting for client-connection. */
	if(m_command_connection_is_yet_to_be_received == XFALSE)
	{
	    /* Already received all required client connections and graph was already done */
	    /* undo the graph for this action */
	    graph_index = ActionIDToGraphIndex(m_xcon_type, action_id);
	    graph_action_id = m_current_action_id;

	    XDEBUG_TRACE1_4("-MS_NETWORK_SERVER- Undoing graph. xcon_type = %d, action_id = %d, graph_action_id = %d, graph_index = %d",
                m_xcon_type, action_id, graph_action_id, graph_index);
	    m_current_graph_index = graph_index;
	    GRAPH_ENGINE::UndoGraph(&m_graphs[graph_index]);
	}
	else
	{
	    /* If data-socket was already connected - then close it. and no need to undo graph since it was not executed yet */
	    if (m_params.net_descriptors.net_params_bit_mask &
		(uint32_t)E_ITEM_NET_PARAM_TYPE_DATA_SOCKET_INFO)
	    {
		XDEBUG_TRACE1_0("Received Stop while waiting for command-channel connection. Only closing the data-channel socket");

		/* get a pointer to netdest filter, in order to update it with the params */
		p_netdest_filter = (NETDEST_FILTER*)GetFilter(E_MS_FILTER_TYPE_NET_DEST);

		if (p_netdest_filter != XNULL)
		{
		    ms_status = p_netdest_filter->CloseConnection(CloseConnectionDoneCallback);
		}
		else /* failed to find filter */
		{
		    MS_ASSERT_ZERO("Failed to get NETDEST filter from item");
		    event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
		    event.u.done_event.p_out_params = NULL;
		    event.u.done_event.result = MS_STATUS_OK;
		    ActionFsm(&event);
		}
	    }
	    else
	    {
		XDEBUG_TRACE1_0("Received Stop while waiting for client connection. No undo is needed");
		m_command_connection_is_yet_to_be_received = XFALSE;
		event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
		event.u.done_event.p_out_params = NULL;
		event.u.done_event.result = MS_STATUS_OK;
		ActionFsm(&event);
	    }
	}
    }
    else
    {
	/*if there was an error in previous stage then we need to send error to action FSM   */
	if(m_error_on_first_stage_occured == XTRUE)
	{
	    XDEBUG_TRACE1_0("-MS_NETWORK_SERVER- an error was cached in early stage, sending error to action FSM");
	    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
            event.u.done_event.p_out_params = NULL;
            event.u.done_event.result = MS_STATUS_ERROR;
            ActionFsm(&event);
	}
	/*check if we can excecute the graph or wait for callbacks  */
        else if(m_http_connection_first_stage_passed == XTRUE &&
		m_command_connection_is_yet_to_be_received == XFALSE)
        {
	    if (m_timer_for_run.IsSet())
	    {
		XDEBUG_TRACE1_1("this=%p. Got required connections from the client. The run-API timer is cancelled",this);
		m_timer_for_run.Cancel();
	    }

            XDEBUG_TRACE1_0("-MS_NETWORK_SERVER- running graph");

            graph_action_id = m_current_action_id;
            graph_id = (m_xcon_type == MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK) ?
                        MS_GRAPH_ID_RUN_CA_PLAYBACK_TO_NET :
                        MS_GRAPH_ID_RUN_PLAYBACK_TO_NET;
            graph_index = ActionIDToGraphIndex(m_xcon_type, graph_action_id);

            XDEBUG_TRACE1_4("-MS_NETWORK_SERVER- Doing graph. xcon_type = %d, action_id = %d, graph_action_id = %d, graph_index = %d",
                    m_xcon_type, action_id, graph_action_id, graph_index);

	    GRAPH_ENGINE::InitGraph(
                    &m_graphs[graph_index],
                    MS_GetGraphDescription(graph_id),
                    this,
                    ServerRunAndRequestGraphCallback,
                    GraphEngineJobCallback);
            m_current_graph_index = graph_index;

	    DoGraph(graph_index);
        }
        else /*there was no error in early stage, but we cannot execute because we did not get http callbacks yet  */
        {
	    /* beginnig of run activity, start the timer */
	    XDEBUG_TRACE1_1("this=%p. Setting timer for getting http requests from the client",this);
	    m_timer_for_run.Set(RunLiveOrPlaybackToNetTimer);
            XDEBUG_TRACE1_0("-MS_NETWORK_SERVER- haven't got the sockets yet, returning MS_STATUS_NOT_RUNNING");
	    m_http_connection_first_stage_passed = XTRUE;
	    /*send event to action FSM  */
            memset(&out_params, 0, sizeof(ITEM_PARAMS));
            out_params.net_descriptors.net_params_bit_mask = E_ITEM_NET_PARAM_TYPE_ACTION_DETAILED_RESULT;
            out_params.params_bit_mask = E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;
            out_params.net_descriptors.action_detailed_result = MS_STATUS_NOT_RUNNING;
            ms_status = MS_STATUS_OK;
            event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
            event.u.done_event.p_out_params = &out_params;
            event.u.done_event.result = ms_status;
            ActionFsm(&event);
        }
    }
}
#ifdef ENABLE_TRANSCODING
/**
 * @brief action handler for updating event id
 * @pre
 *
 * @param action_id the action's id
 * @param is_do flag to indicate the actions type
 *
 * @temporal asynchronous, long
 * @sa
 */
void ITEM::UpdateAppInfo(
        _in_ uint32_t action_id,
        _in_ XBOOL is_do)
{
    XDEBUG_DEFINE_FUNC_INFO("UpdateAppInfo");
    XDEBUG_TRACE1_0("In");
    //ITEM_PARAMS item_params;
    ITEM_ACTION_FSM_EVENT event;
    NETDEST_FILTER *p_netdest_filter;
    MS_STATUS ms_status = MS_STATUS_OK;

    /* sanity check */
    MS_ASSERT(action_id == (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_UPDATE_APP_INFO);

    if (is_do == XTRUE)
    {
	if ((m_params.net_descriptors.net_params_bit_mask &
	     (uint32_t)E_ITEM_NET_PARAM_TYPE_NET_APP_INFO) &&
	    /* validate that at least 1 parameter is set in the app-info */
	    ((m_params.net_descriptors.net_app_info.is_cds_id_set == true) ||
	    (m_params.net_descriptors.net_app_info.is_public_uri_set == true) ||
	     (m_params.net_descriptors.net_app_info.is_rating_set == true)))
	{

	    /* get a pointer to netdest filter, in order to update it with the params */
	    p_netdest_filter = (NETDEST_FILTER*)GetFilter(E_MS_FILTER_TYPE_NET_DEST);
	    if (p_netdest_filter != XNULL)
	    {
		XDEBUG_TRACE1_0("Sending APP_INFO data to netdest filter");
		ms_status = p_netdest_filter->UpdateAppInfo(&(m_params.net_descriptors.net_app_info));
		MS_ASSERT(ms_status == MS_STATUS_OK);
	    }
	    else /* failed to find filter */
	    {
		MS_ASSERT_ZERO("Failed to get NETDEST filter from item");
	    }
	}
	else
	{
	    MS_ASSERT_ZERO("No AppInfo was set");
	}

	event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
    }
    else /* is_do == false */
    {
	/* do nothing */
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
    }

    event.u.done_event.p_out_params = NULL;
    event.u.done_event.result = MS_STATUS_OK; /* do we want to fail the action list if UpdateAppInfo fails ? */
    ActionFsm(&event);
    return;
}


/**
 * @brief inform DRM push filter that we're in seek transition now, so it knows to send the DRM info (e.g IV, License)
          in the HTTP response
 * @pre
 *
 * @param action_id
 * @param is_do
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ITEM::DrmTranscodSeekActionHandler(
        _in_ uint32_t action_id,
        _in_ XBOOL is_do)
{
    XDEBUG_DEFINE_FUNC_INFO("DrmTranscodSeekActionHandler");

    ITEM_ACTION_FSM_EVENT 	 event;
    DRM_PUSH_FILTER 		*p_drm_push_filter;

    if(is_do == XFALSE)
    {
	/* do nothing */
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
	event.u.done_event.p_out_params = NULL;
	event.u.done_event.result = MS_STATUS_OK;
	ActionFsm(&event);
    }
    else /* is_do == xtrue*/
    {
	p_drm_push_filter = (DRM_PUSH_FILTER*)GetFilter(E_MS_FILTER_TYPE_DRM_PUSH_FILTER);

	if (p_drm_push_filter != XNULL)
	{
	    p_drm_push_filter->PrepareForSeek(this,
					      TranscodDrmPreparedForSeekCallback);
	}
	else
	{

	    MS_ASSERT_ZERO("miss drm_push filter instance");

	    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	    event.u.done_event.p_out_params = NULL;
	    event.u.done_event.result = MS_STATUS_ERROR;
	    ActionFsm(&event);
	}
    }
    return;
}


void ITEM::TranscodDrmPreparedForSeekCallback(void *p_user_data,
					      MS_STATUS ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("TranscodDrmPreparedForSeekCallback");

    ITEM_ACTION_FSM_EVENT 	 event;
    ITEM*       p_this = (ITEM*)p_user_data;

    MS_ASSERT(ms_status == MS_STATUS_OK);

    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
    event.u.done_event.p_out_params = NULL;
    event.u.done_event.result = ms_status;
    p_this->ActionFsm(&event);

    return;
}


#endif /*ENABLE_TRANSCODING*/

/**
 * @brief action handler for updating PAT and PMT that need to be stream to horizontal client
 * @pre
 *
 * @param p_this the item
 * @param action_id the action's id
 * @param is_do flag to indicate the actions type
 *
 * @temporal asynchronous, long
 * @sa
 */
void ITEM::PlayToNetHorizontalClientUpdatePatPmt(
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
{
    XDEBUG_DEFINE_FUNC_INFO("PlayToNetHorizontalClientUpdatePatPmt");

    ITEM_ACTION_FSM_EVENT 	event;
    MS_STATUS 			ms_status = MS_STATUS_ERROR;
    XULONG pat_section_size;
    XULONG pmt_section_size;
    char   *pat_data;
    char   *pmt_data;

    MS_ASSERT((action_id == (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_UPDATE_PAT_PMT)
	      ||(action_id == (uint32_t)E_ITEM_PB_TO_NET_ACT_UPDATE_PAT_PMT));

    MS_XERR_AB(is_do);
    MS_XERR_AB(m_params.net_descriptors.net_params_bit_mask &
	       (uint32_t)E_ITEM_NET_PARAM_TYPE_PAT_PMT_OBJ);
    MS_XERR_AB(NULL != m_p_pmt_injector);

    pat_data = ItemDataStorage[0];
    pat_section_size = DATA_STORAGE_SIZE;
    pmt_data = ItemDataStorage[1];
    pmt_section_size = DATA_STORAGE_SIZE;
    ms_status = m_params.net_descriptors.pat_pmt_obj.extract_data_cb(m_params.net_descriptors.pat_pmt_obj.handle,
									pat_data, &pat_section_size,
									pmt_data, &pmt_section_size);
    MS_XERR_AB(MS_STATUS_OK == ms_status);

    XDEBUG_TRACE1_2("pmt_section_size= %d , pat_section_size = %d",pmt_section_size, pat_section_size);

   m_p_pmt_injector->UpdatePatPmtData( pat_data, pat_section_size,
						    pmt_data, pmt_section_size);

    /* clear E_ITEM_NET_PARAM_TYPE_PAT_PMT_OBJ param */
    m_params.net_descriptors.pat_pmt_obj.delete_handle_cb(m_params.net_descriptors.pat_pmt_obj.handle);
    memset(&m_params.net_descriptors.pat_pmt_obj, 0, sizeof(OBJECT_INFO));
    m_params.net_descriptors.net_params_bit_mask &= ~((uint32_t)E_ITEM_NET_PARAM_TYPE_PAT_PMT_OBJ);

XDEBUG_EXIT_POINT:

    if (MS_STATUS_OK != ms_status)
    {
	MS_ASSERT_ZERO("Failed to update PMT");
    }
    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
    event.u.done_event.p_out_params = NULL;
    event.u.done_event.result = ms_status;
    ActionFsm(&event);
    return;
}
/**
 * @brief action handler for updating Content info that need to be send to horizontal client
          as part of the response headers.
 * @pre
 *
 * @param p_this the item
 * @param action_id the action's id
 * @param is_do flag to indicate the actions type
 *
 * @temporal asynchronous, long
 * @sa
 */
void ITEM::PlayToNetHorizontalClientUpdateContentInfo(
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
{
    XDEBUG_DEFINE_FUNC_INFO("PlayToNetHorizontalClientUpdateContentInfo");

    ITEM_ACTION_FSM_EVENT 	event;
    MS_STATUS 			ms_status = MS_STATUS_ERROR;
    XULONG format_size;
    XULONG additional_info_size;
    char   *format_data;
    char   *additional_info_data;
    NET_LAYER::NETWORK_HEADER  *p_header;
    bool string_was_copied;

    MS_ASSERT(action_id == (uint32_t)E_ITEM_PB_TO_NET_ACT_UPDATE_CONTENT_INFO);

    MS_XERR_AB(is_do);
    MS_XERR_AB(m_params.net_descriptors.net_params_bit_mask &
	       (uint32_t)E_ITEM_NET_PARAM_TYPE_CONTENT_INFO_OBJ);

    format_data = ItemDataStorage[0];
    format_size = DATA_STORAGE_SIZE;
    additional_info_data = ItemDataStorage[1];
    additional_info_size = DATA_STORAGE_SIZE;
    ms_status = m_params.net_descriptors.content_info_obj.extract_data_cb(m_params.net_descriptors.content_info_obj.handle,
									format_data, &format_size,
									additional_info_data, &additional_info_size);
    MS_XERR_AB(MS_STATUS_OK == ms_status);

    XDEBUG_TRACE1_2("format_data = %s , additional_info_data = %s", format_data, additional_info_data);

    /* save info in m_dlna_content_info structure */
    m_dlna_content_info.is_set = true;
    p_header = &m_dlna_content_info.content_type;
    string_was_copied =
	MSUTILS::SafeStringCopy(p_header->u.m_content_type,
				   format_data,
				   MAX_CONTENT_INFO_LEN + 1);

    if (string_was_copied == false)
    {
	XDEBUG_ERR1_0("format_data string is longer than allowed");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    p_header->m_type = NET_LAYER::E_NETWORK_HEADER_CONTENT_TYPE;


    p_header = &m_dlna_content_info.content_features;
    string_was_copied =
	MSUTILS::SafeStringCopy(p_header->u.m_content_features,
				additional_info_data,
				MAX_CONTENT_INFO_LEN + 1);
    if (string_was_copied == false)
    {
	/* This error is not expected, do assert */
	MS_ASSERT_ZERO("additional_info_data string is longer than allowed");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    p_header->m_type = NET_LAYER::E_NETWORK_HEADER_CONTENT_FEATURES;

    /* extract from additional_info_data the supported speed and save it.
       it will be used later, when validate speed request */
    ExtractSupportedSpeed(additional_info_data);

    /* clear E_ITEM_NET_PARAM_TYPE_CONTENT_INFO_OBJ param */
    m_params.net_descriptors.content_info_obj.delete_handle_cb(m_params.net_descriptors.content_info_obj.handle);
    memset(&m_params.net_descriptors.content_info_obj, 0, sizeof(OBJECT_INFO));
    m_params.net_descriptors.net_params_bit_mask &= ~((uint32_t)E_ITEM_NET_PARAM_TYPE_CONTENT_INFO_OBJ);

XDEBUG_EXIT_POINT:

    if (MS_STATUS_OK != ms_status)
    {
	MS_ASSERT_ZERO("Failed to update Content Info");
    }
    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;

    event.u.done_event.p_out_params = NULL;
    event.u.done_event.result = ms_status;
    ActionFsm(&event);
    return;
}

void ITEM::ExtractSupportedSpeed(_in_ char*   additional_info_data)
{
    XDEBUG_DEFINE_FUNC_INFO("ExtractSupportedSpeed");

    char   *speed_info;
    int    speed_val;
    int    res;
    int    sum_bytes_read, num_bytes_read;

    /* init */
    m_dlna_content_info.num_supported_speed = 0;
    sum_bytes_read = 0;
    speed_info = strstr(additional_info_data, "DLNA.ORG_PS=");
    if (speed_info != NULL)
    {
	/* get first speed */
	res = sscanf(speed_info,"DLNA.ORG_PS=%10d%n", &speed_val, &num_bytes_read);
	while (res == 1)
	{
	    if (m_dlna_content_info.num_supported_speed >= MAX_NUM_SUPPORTED_SPEED)
	    {
		XDEBUG_ERR1_1("no available entry in supported_speed_list. need to enlarge it (current size is %d)",
			      MAX_NUM_SUPPORTED_SPEED);
		break;
	    }
	    /* save it */
	    XDEBUG_TRACE1_1("add speed %d to the supported list", speed_val);
	    m_dlna_content_info.supported_speed_list[m_dlna_content_info.num_supported_speed] = speed_val;
	    m_dlna_content_info.num_supported_speed++;
	    /* get additiobal speed */
	    sum_bytes_read += num_bytes_read;
	    res = sscanf(speed_info + sum_bytes_read,",%10d%n", &speed_val, &num_bytes_read);
	}
	XDEBUG_TRACE1_1("num_supported_speed is %d", m_dlna_content_info.num_supported_speed);
    }
    else
    {
	XDEBUG_TRACE1_0(" trick mode is not supported (no DLNA.ORG_PS param).");
    }
}


/**
 * @brief action processing Get/Head request from horizontal client. see details in .hpp
 * @pre
 *
 * @param p_this the item
 * @param action_id the action's id
 * @param is_do flag to indicate the actions type
 *
 * @temporal asynchronous, long
 * @sa
 */
void ITEM::ProcessHorizontalClientRequest(
    _in_ REQUEST_INFO        *p_request_info,
    _in_ PROCESS_REQUEST_CB  process_request_callback,
    _in_ void                *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("ProcessHorizontalClientRequest");
    MS_STATUS 			ms_status = MS_STATUS_OK;
    RANGE_INFO_QUERY                      range_query;

    if (m_process_horizontal_client_request_info.callback != NULL)
    {
        XDEBUG_ASSERT_ZERO("item is currently busy with another request");
	process_request_callback(MS_STATUS_ERROR, p_user_data);
	return;
    }

    /* as this is a-sync operation we copy from p_request_info the
       relevant params and set it in m_process_horizontal_client_request_info */
    m_process_horizontal_client_request_info.callback = process_request_callback;
    m_process_horizontal_client_request_info.p_user_data = p_user_data;
    m_process_horizontal_client_request_info.method_type = p_request_info->method_type;
    m_process_horizontal_client_request_info.should_support_speed_change = p_request_info->should_support_speed_change;
    /* init */
    m_http_response_error_status = MS_STATUS_NETWORK_IP_ERR_GONE;

    if (m_process_horizontal_client_request_info.method_type == E_NETWORK_REQ_METHOD_TYPE_GET)
    {
	/* clear item's GET request params from last get request */
	m_params.net_descriptors.p_get_request_response_headers = NULL;
	m_params.net_descriptors.net_params_bit_mask &= ~((uint32_t)E_ITEM_NET_PARAM_TYPE_GET_REQUEST_RESPONSE_HEADERS);
	memset(&m_params.net_descriptors.get_request_range_info, 0, sizeof(RANGE_INFO));
	m_params.net_descriptors.net_params_bit_mask &= ~((uint32_t)E_ITEM_NET_PARAM_TYPE_GET_REQUEST_RANGE_INFO);
    }
    else if (m_process_horizontal_client_request_info.method_type == E_NETWORK_REQ_METHOD_TYPE_HEAD)
    {
	/* HEAD request is expected only on new socket (not on persistent connection) */
	if (p_request_info->receive_type != E_REQUEST_RECEIVE_TYPE_HTTPSERVER)
	{
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}
	/* save params for sending the response later */
        m_process_horizontal_client_request_info.head_request_handle = p_request_info->u.handle;
        m_process_horizontal_client_request_info.head_request_socket = p_request_info->head_request_socket;
    }
    else /* not expected */
    {
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    /* parse request if needed */
    if (p_request_info->receive_type == E_REQUEST_RECEIVE_TYPE_HTTPSERVER)
    {
	ms_status = HTTP_NET_LAYER::GetHttpServerHeaders(p_request_info->u.handle,
							       &m_process_horizontal_client_request_info.request_header_list);
	if (ms_status != MS_STATUS_OK)
	{
	    XERR_RAISE(ms_status, MS_STATUS_NETWORK_IP_ERR_BAD_REQUEST);
	}
    }
    else if (p_request_info->receive_type == E_REQUEST_RECEIVE_TYPE_PERSISTENT_CONNCTION)
    {
	/* sanity check */
	MS_ASSERT(m_is_persistent_connection_enabled == true);
	/* copy the given header list */
	m_process_horizontal_client_request_info.request_header_list = *p_request_info->u.p_request_header_list;
    }
    else
    {
	/* not expected */
        XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    ExtractTimeRangeFromHeaderList(&m_process_horizontal_client_request_info.request_header_list,
				   &range_query);
    XDEBUG_TRACE1_0("Querying MDI for file edges and range time and packet");
    MDI_SERVER_MetaGetEdgesAndRangeTimeAndPacket(ProcessHorizontalClientRequestQueryMdiCallback, this, m_meta_context,
						 range_query.time_origin,
						 range_query.start_time,
						 range_query.end_time);
XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	XDEBUG_ERR1_0("Process request failed");
	ProcessHorizontalClientRequestExit(ms_status);
    }
}

/*
   this is the EXIT_POINT of ProcessHorizontalClientRequest.
   the function issues ProcessHorizontalClientRequest's callback function.
*/
void ITEM::ProcessHorizontalClientRequestExit(MS_STATUS ms_status)
{
    PROCESS_REQUEST_CB  process_request_callback;
    void                *p_user_data = m_process_horizontal_client_request_info.p_user_data;

    process_request_callback = m_process_horizontal_client_request_info.callback;
    /* clear info - now ProcessHorizontalClientRequest can serve new request */
    m_process_horizontal_client_request_info.callback = NULL;
    process_request_callback(ms_status, p_user_data);
}

void ITEM::ExtractTimeRangeFromHeaderList(
    _in_   NET_CONTAINER<NET_LAYER::NETWORK_HEADER> *p_request_header_list,
    _out_  RANGE_INFO_QUERY                    *p_range)
{
    XDEBUG_DEFINE_FUNC_INFO("ExtractTimeRangeFromHeaderList");
    XULONG  i;
    MSCPP::NET_LAYER::NETWORK_HEADER  *p_header;
    bool found_range_header = false;

    /* init */
    memset(p_range, 0, sizeof(RANGE_INFO_QUERY));

    /* p_range->end_time is relevant only in close range.
       in any other case we will set it with start_time and ignore it.
       note: we can't set it with zero as its not necessarily valid position (e.g. trimming).
    */
    p_request_header_list->Begin();
    for (i=0; (i < p_request_header_list->Size()) && (!found_range_header); i++)
    {
        p_header = p_request_header_list->GetNext();
	if (p_header->m_type == NET_LAYER::E_NETWORK_HEADER_TIME_SEEK_RANGE)
	{
	    XDEBUG_TRACE1_0("convert requested range");
	    found_range_header = true;
	    p_range->time_origin = META_ORIGIN_RECORD_BEGIN;

	    ConvertVfileTimeToShrec(p_header->u.m_time_seek_range.range.start_time_milli,
				    &p_range->start_time);

	    if (p_header->u.m_time_seek_range.is_close == true)
	    {
		ConvertVfileTimeToShrec(p_header->u.m_time_seek_range.range.end_time_milli,
					&p_range->end_time);
	    }
	    else
	    {
		p_range->end_time = p_range->start_time;
	    }
	}
    }
    /* seek wasn't requested.
       in playback - start range will be set to BOF
       in live - start range will be set to EOF-2 (or BOF if not available)
    */
    if (!found_range_header)
    {
	if (m_params.net_descriptors.is_rb_recording) /* is live */
	{
	    XDEBUG_TRACE1_1("convert EOF less %d milli", LIVE_TO_HORIZONTAL_START_POS_FROM_EOF);
	    /* start range should be set to EOF less x milli.
	       if its not valid position, will update start range to BOF
	       (see ProcessHorizontalClientRequestQueryMdiCallbackHandler) */
	    p_range->time_origin = META_ORIGIN_END;
	    XI64SetLong(&p_range->start_time, 0, LIVE_TO_HORIZONTAL_START_POS_FROM_EOF);
	    p_range->end_time = p_range->start_time;

	}
	else /* playback - start range is BOF */
	{
	    p_range->time_origin = META_ORIGIN_RECORD_BEGIN;
	    p_range->start_time = ms_zero64;
	    p_range->end_time = p_range->start_time;
	}
    }

    XDEBUG_TRACE1_5("range to convert: time origin is %d, start time (%d, %d), end time (%d, %d)",
		    p_range->time_origin,
		    MSUTILS::XI64Hi(&p_range->start_time), MSUTILS::XI64Low(&p_range->start_time),
		    MSUTILS::XI64Hi(&p_range->end_time), MSUTILS::XI64Low(&p_range->end_time));
    return;
}


/* see comment on function HandleQueryVFileStartOffset */
XULONG ITEM::ConvertShrecTimeToVfile(_in_ XI64  shrec_milli)
{
    XDEBUG_DEFINE_FUNC_INFO("ConvertShrecTimeToVfile");
    XI64   x_vfile_milli;
    XULONG vfile_milli = 0;
    XLONG  high;

    MS_ASSERT(WAS_XI64_SET(m_vfile_start_time_offset_in_shrec) == true);

    XI64Sub(&x_vfile_milli, &shrec_milli, &m_vfile_start_time_offset_in_shrec);
    XI64GetLong(&x_vfile_milli, &high, &vfile_milli);
    MS_ASSERT(high == 0);
    XDEBUG_TRACE1_3("convert shrec_milli (%d, %d) to vfile_milli %d",
		    MSUTILS::XI64Hi(&shrec_milli), MSUTILS::XI64Low(&shrec_milli),
		    vfile_milli);

    return vfile_milli;
}

/* see comment on function HandleQueryVFileStartOffset */
MS_STATUS ITEM::ConvertVfileTimeToShrec(_in_ XULONG  vfile_milli,
					_out_ XI64   *p_shrec_milli)
{
    XDEBUG_DEFINE_FUNC_INFO("ConvertVfileTimeToShrec");
    MS_STATUS   ms_status = MS_STATUS_OK;
    XI64        x_vfile_milli;

    if (WAS_XI64_SET(m_vfile_start_time_offset_in_shrec) == true)
    {
	XI64SetLong(&x_vfile_milli, 0, vfile_milli);
        XI64Add(p_shrec_milli, &x_vfile_milli, &m_vfile_start_time_offset_in_shrec);
	XDEBUG_TRACE1_3("convert vfile_milli %lu to shrec_milli (%d, %d) ",
			vfile_milli, MSUTILS::XI64Hi(p_shrec_milli),
			MSUTILS::XI64Low(p_shrec_milli));
    }
    else
    {
	ms_status = MS_STATUS_ERROR;
        XDEBUG_ASSERT_ZERO("m_vfile_start_time_offset_in_shrec was not set yet (not expected). returning shrec_milli 0");
	XI64Set(p_shrec_milli, &ms_zero64);
    }
    return ms_status;
}



void ITEM::ProcessHorizontalClientRequestQueryMdiCallback(
    _in_ void *                 user_data,
    _in_ const MDI_SERVER_INFO  *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ProcessHorizontalClientRequestQueryMdiCallback");
    ITEM*     p_item = (ITEM*)user_data;

    /*
       edges conversion should always succeed.
       note that it doesn't mean range conversion succeed (this will be checked later
       in mdi_info->range_status)
    */
    if (MS_META_SUCCESS == p_info->ms_meta_status)
    {
	XDEBUG_TRACE1_0("MDI returned successfully");
    }
    else
    {
	XDEBUG_ASSERT_ZERO("calling MDI failed");
    }

    p_item->ProcessHorizontalClientRequestQueryMdiCallbackHandler(&(p_info->u.edges_range_data));
}
#undef STAT
#define  STAT

void ITEM::ProcessHorizontalClientRequestQueryMdiCallbackHandler(
    _in_ const MDI_SERVER_EDGES_RANGE_DATA *mdi_info)
{
    XDEBUG_DEFINE_FUNC_INFO("ProcessHorizontalClientRequestQueryMdiCallbackHandler");
    MS_STATUS   ms_status = MS_STATUS_ERROR;
    XBOOL       should_wait_for_async_call = XFALSE;
    bool        is_rb_recording;
    bool        was_speed_requested = false;
    bool        was_position_requested = false;
    const MDI_SERVER_POS_INFO *p_default_pos = NULL;
    bool        is_close_range_backward = false;
    XULONG      i;
    RANGE_INFO  range_info;
    NET_CONTAINER<NET_LAYER::NETWORK_HEADER> *p_response_headers;
    NET_LAYER::NETWORK_HEADER *p_request_header;
    NET_LAYER::NETWORK_HEADER header;

    XDEBUG_TRACE1_8("Convert edges info: bof_time = (%d, %d), eof_time = (%d, %d), bof_packet = (%d, %d), eof_packet = (%d, %d)",
		    MSUTILS::XI64Hi(&(mdi_info->bof.time)), MSUTILS::XI64Low(&(mdi_info->bof.time)),
		    MSUTILS::XI64Hi(&(mdi_info->eof.time)), MSUTILS::XI64Low(&(mdi_info->eof.time)),
                    MSUTILS::XI64Hi(&(mdi_info->bof.packet_num)), MSUTILS::XI64Low(&(mdi_info->bof.packet_num)),
                    MSUTILS::XI64Hi(&(mdi_info->eof.packet_num)), MSUTILS::XI64Low(&(mdi_info->eof.packet_num)));

    /* check whether range conversion succeeded */
    if (mdi_info->range_status == MS_META_SUCCESS)
    {
	XDEBUG_TRACE1_8("Convert range info: bor_time = (%d, %d), eor_time = (%d, %d), bor_packet = (%d, %d), eor_packet = (%d, %d)",
			MSUTILS::XI64Hi(&(mdi_info->bor.time)), MSUTILS::XI64Low(&(mdi_info->bor.time)),
			MSUTILS::XI64Hi(&(mdi_info->eor.time)), MSUTILS::XI64Low(&(mdi_info->eor.time)),
			MSUTILS::XI64Hi(&(mdi_info->bor.packet_num)), MSUTILS::XI64Low(&(mdi_info->bor.packet_num)),
			MSUTILS::XI64Hi(&(mdi_info->eor.packet_num)), MSUTILS::XI64Low(&(mdi_info->eor.packet_num)));

    }
    else
    {
	/*
	   this is just debug print. the convert result will be handled later in the funtion.
	   note that in case we're playing from rb and TimeSeekRange header is not requested,
	   we're querying for EOF-2 that can be invalid position.
	*/
	XDEBUG_WARN1_1("Convert range failed due to %s", MsMetaStatusToString(mdi_info->range_status));
    }

    /* get target info */
    MS_XERR_AB(m_params.net_descriptors.net_params_bit_mask &
	       (uint32_t)E_ITEM_NET_PARAM_TYPE_RECORD_TARGET_INFO);
    is_rb_recording = m_params.net_descriptors.is_rb_recording;

    /* init the response header list */
    if (m_process_horizontal_client_request_info.method_type == E_NETWORK_REQ_METHOD_TYPE_GET)
    {
   	p_response_headers = &m_get_request_response_headers;
    }
    else if (m_process_horizontal_client_request_info.method_type == E_NETWORK_REQ_METHOD_TYPE_HEAD)
    {
	p_response_headers = &m_head_request_response_headers;
    }
    else
    {
	XDEBUG_ASSERT_ZERO("unexpected request method type");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    p_response_headers->Clear();

    /* add OK response header */
    header.m_type = NET_LAYER::E_NETWORK_HEADER_RESPONSE;
    header.u.m_response_status = MS_STATUS_OK;
    ms_status = p_response_headers->Insert(&header);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* add bounded range response header in case of non-persistent connection  */
    if ((m_process_horizontal_client_request_info.method_type == E_NETWORK_REQ_METHOD_TYPE_HEAD) ||
	(m_is_persistent_connection_enabled == false))
    {
	XDEBUG_TRACE1_0("add Connection: Close to the response headers");
	header.m_type = NET_LAYER::E_NETWORK_HEADER_CONNECTION_CLOSE;
	ms_status = p_response_headers->Insert(&header);
	MS_XERR_AB(ms_status == MS_STATUS_OK);
    }

    /* handle client request's headers and add response headers according */
    m_process_horizontal_client_request_info.request_header_list.Begin();
    for (i=0; i < m_process_horizontal_client_request_info.request_header_list.Size(); i++)
    {
	p_request_header = m_process_horizontal_client_request_info.request_header_list.GetNext();
	switch (p_request_header->m_type)
	{
	    case NET_LAYER::E_NETWORK_HEADER_GET_AVAILABLE_SEEK_RANGE:
		XDEBUG_TRACE1_0("adding available range to the response headers");
		header.m_type = NET_LAYER::E_NETWORK_HEADER_AVAILABLE_SEEK_RANGE;
		header.u.m_available_range.mode = !is_rb_recording; /* use for respose. for live - 0 , for playback - 1 */
		header.u.m_available_range.range.start_time_milli = ConvertShrecTimeToVfile(mdi_info->bof.time);
		header.u.m_available_range.range.end_time_milli = ConvertShrecTimeToVfile(mdi_info->eof.time);
		ms_status = p_response_headers->Insert(&header);
		MS_XERR_AB(ms_status == MS_STATUS_OK);
		break;

	    case NET_LAYER::E_NETWORK_HEADER_GET_CONTENT_FEATURES:
		if (m_dlna_content_info.is_set == true)
		{
		    XDEBUG_TRACE1_0("adding content features to the response headers");
		    ms_status = p_response_headers->Insert(&m_dlna_content_info.content_features);
		    MS_XERR_AB(ms_status == MS_STATUS_OK);
		}
		else
		{
		    XDEBUG_WARN1_0("no content features (DLNA flags) to send. Ignoring");
		}
		break;

	    case NET_LAYER::E_NETWORK_HEADER_PLAY_SPEED:
		if ((m_process_horizontal_client_request_info.method_type == E_NETWORK_REQ_METHOD_TYPE_GET) &&
		    (m_process_horizontal_client_request_info.should_support_speed_change == true))
                {
		    XDEBUG_TRACE1_1("validate speed %d according to content info.", p_request_header->u.m_speed);
		    if (ProcessHorizontalClientRequestIsSpeedValid(p_request_header->u.m_speed) == false)
		    {
			XERR_RAISE(ms_status, MS_STATUS_NETWORK_IP_ERR_NOT_ACCEPTABLE);
		    }
		    /* set requested speed */
		    m_params.speed = p_request_header->u.m_speed * MS_SPEED_UNIT;
		    m_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_SPEED;
		    /* is there other thing to update?*/
		    was_speed_requested = true;

		    XDEBUG_TRACE1_0("adding play speed to the response headers");
		    ms_status = p_response_headers->Insert(p_request_header);
		    MS_XERR_AB(ms_status == MS_STATUS_OK);

		    /* note that when PLAY_SPEED header is requested, normal speed is not allowed */
		    MS_ASSERT(m_params.speed != 1000);
		    XDEBUG_TRACE1_0("adding frame rate to the response headers. netdest will set the header value.");
		    header.m_type = NET_LAYER::E_NETWORK_HEADER_FRAME_RATE_IN_TRICK_MODE;
		    ms_status = p_response_headers->Insert(&header);
		}
		else
		{
		    XDEBUG_WARN1_2("PlaySpeed header is not supported (method_type=%d, should_support_speed_change=%d). Ignoring",
				   m_process_horizontal_client_request_info.method_type,
				   m_process_horizontal_client_request_info.should_support_speed_change);
                }

		break;

	    case NET_LAYER::E_NETWORK_HEADER_TIME_SEEK_RANGE:
		/* TimeSeekRange header (open/close) is supported only on GET request.
		   in particular, close range is supported only if persistent connection is enabled. */
		if ((m_process_horizontal_client_request_info.method_type == E_NETWORK_REQ_METHOD_TYPE_GET) &&
		    ((p_request_header->u.m_time_seek_range.is_close == false)||
		     (m_is_persistent_connection_enabled == true)))  /*if we got here, its close range request.
								      validate persistent connection is enabled */
                {
		    XDEBUG_TRACE1_0("validate seek range");
		    /* range is valid */
		    if (mdi_info->range_status == MS_META_SUCCESS)
		    {
			/* update range info */
			range_info.start_time = mdi_info->bor.time;
                        range_info.start_packet = mdi_info->bor.packet_num;

		    if (p_request_header->u.m_time_seek_range.is_close)
		    {
			    range_info.end_time = mdi_info->eor.time;
			    range_info.end_packet = mdi_info->eor.packet_num;

			    /* figure out range direction */
			    if (!XI64GE(&range_info.end_time, &range_info.start_time))
			    {
				is_close_range_backward = true;
			    }
			}
			else /* in open range, set end to infinity */
			{
			    range_info.end_time = ms_minus_one64;
			    range_info.end_packet = ms_minus_one64;
			}
		    }
		    else
		    {
			XERR_RAISE(ms_status, MS_STATUS_NETWORK_IP_ERR_REQUESTED_RANGE_NOT_SATISFIABLE);
		    }

		    /* update item with range info */
		    m_params.net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_GET_REQUEST_RANGE_INFO;
		    m_params.net_descriptors.get_request_range_info = range_info;

		    /* update item with start position */
		    m_params.pos.time_pos = mdi_info->bor.time;
		    XDEBUG_TRACE1_2("set position to (%d, %d)",
				    MSUTILS::XI64Hi(&m_params.pos.time_pos),
				    MSUTILS::XI64Low(&m_params.pos.time_pos));
		    m_params.pos.type = MS_POSITION_TYPE_BY_TIME;
		    m_params.pos.from_where = MS_REF_POINT_START;
		    m_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_POSITION;
		    /* update Item's internal position, based on the calculated POSITION params above */
		    m_position_time64 = m_params.pos.time_pos;
		    m_position_ref_point = m_params.pos.from_where;
		    was_position_requested = true;

		    XDEBUG_TRACE1_0("adding seek range to the response headers");
		    ms_status = p_response_headers->Insert(p_request_header);
		    MS_XERR_AB(ms_status == MS_STATUS_OK);
		}
		else
		{
		    XDEBUG_WARN1_3("TimeSeekRange is not supported (method_type=%d, is close range=%d, is_persistent_connection_enabled=%d). Ignoring",
                                   m_process_horizontal_client_request_info.method_type,
                                   p_request_header->u.m_time_seek_range.is_close,
				   m_is_persistent_connection_enabled);
		}
		break;

	    default:
		XDEBUG_WARN1_1("Ignoring %s", p_request_header->ToString());
		break;
	}
    }

#ifdef ENABLE_TRANSCODING
    if (m_params.net_descriptors.net_params_bit_mask & (uint32_t)E_ITEM_NET_PARAM_TYPE_TRANSCODE_GROWING_STATUS)
    {
        /* add the growing status header */
        header.m_type = NET_LAYER::E_NETWORK_HEADER_TRANSCODE_GROWING;
        header.u.m_is_growing_source = (m_params.net_descriptors.is_growing_source.current_growing_state == true) ? 1 : 0;
        ms_status = p_response_headers->Insert(&header);
        MS_XERR_AB(ms_status == MS_STATUS_OK);
    }
#endif

    /* head request - send response to client and close socket */
    if (m_process_horizontal_client_request_info.method_type == E_NETWORK_REQ_METHOD_TYPE_HEAD)
    {
	XDEBUG_TRACE1_0("Going to send HEAD response");
	p_response_headers->Print();
	should_wait_for_async_call = XTRUE;
	HTTP_NET_LAYER::SendInfoAndClose(HttpSendHeadResponseAndCloseCallback,
					 this,
					 m_process_horizontal_client_request_info.head_request_handle,
					 m_process_horizontal_client_request_info.head_request_socket,
					 p_response_headers);
    }
    else    /* handle get request:
	       1. if no speed/position was requested, update item position and speed with default values.
	       2. add some headers to the response (e.g. content type and chunked encoding)
	       3. save response headers in item net param. it will be used by netdest before sending first data chunk.
	    */
    {

	/* in case both speed and range was requested - the range must be close */
	if ((was_speed_requested == true) && (was_position_requested == true))
	{
	    if (XI64Equal(&range_info.end_time, &ms_minus_one64))
	    {
		XERR_RAISE(ms_status, MS_STATUS_NETWORK_IP_ERR_NOT_ACCEPTABLE);
	    }
	}

	/* if speed wasnt requested, set default speed */
	if ((m_process_horizontal_client_request_info.should_support_speed_change == true) &&
	    (was_speed_requested == false))
        {
	    XDEBUG_TRACE1_0("set normal speed");
	    m_params.speed = 1000;
	    m_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_SPEED;
	}

	/* in case close range was requested - validate the range is at the currect direction */
	if ((was_position_requested == true) && (!XI64Equal(&range_info.end_time, &ms_minus_one64)))
	{
	    if (((is_close_range_backward == true) && (m_params.speed > 0)) ||
		((is_close_range_backward == false) && (m_params.speed < 0)))
		{
		    XERR_RAISE(ms_status, MS_STATUS_NETWORK_IP_ERR_BAD_REQUEST);
		}
	}

	/* if seek wasn't requested, set start position according to record type */
       	if (was_position_requested == false)
	{
	    /* play forward */
	    if (m_params.speed > 0)
	    {
		if (is_rb_recording) /* set position to EOF-2 or less */
		{
		    /* position EOF-2 is valid */
		    if (mdi_info->range_status == MS_META_SUCCESS)
		    {
			XDEBUG_TRACE1_0("playing live - moved position 2 seconds back from end.");
			p_default_pos = &(mdi_info->bor);
		    }
		    else /* set position to BOF */
		    {
			XDEBUG_TRACE1_0("playing live - the available content is less than 2 seconds. setting position to START");
			p_default_pos = &(mdi_info->bof);		    }
		}
		else /* playback - set position to BOF */
		{
		    XDEBUG_TRACE1_0("playing PVR - setting position to START");
		    p_default_pos = &(mdi_info->bof);
		}

		/* update position and range info */
		m_params.pos.from_where = MS_REF_POINT_START;
		m_params.pos.time_pos = p_default_pos->time;
		range_info.start_time = p_default_pos->time;
		range_info.start_packet = p_default_pos->packet_num;
	    }
	    else /* play backward (m_params.speed < 0) */
	    {
		/* set position to EOF */
		XDEBUG_TRACE1_0("playing rewind - setting position to END");
		m_params.pos.from_where = MS_REF_POINT_START;
		m_params.pos.time_pos = mdi_info->eof.time;

		range_info.start_time = mdi_info->eof.time;
		range_info.start_packet = mdi_info->eof.packet_num;
	    }
	    /* set end range to infinity */
	    range_info.end_time = ms_minus_one64;
	    range_info.end_packet = ms_minus_one64;

	    XDEBUG_TRACE1_2("set position to = (%d, %d)",
                                    MSUTILS::XI64Hi(&(m_params.pos.time_pos)),
                                    MSUTILS::XI64Low(&(m_params.pos.time_pos)));

	    m_params.pos.type = MS_POSITION_TYPE_BY_TIME;
	    m_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_POSITION;
	    /* update Item's internal position, based on the calculated POSITION params above */
	    m_position_time64 = m_params.pos.time_pos;
	    m_position_ref_point = m_params.pos.from_where;

	    /* update item with range info */
	    m_params.net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_GET_REQUEST_RANGE_INFO;
	    m_params.net_descriptors.get_request_range_info = range_info;
	}

	/* add chunk encoding */
	header.m_type = NET_LAYER::E_NETWORK_HEADER_CHUNKED_ENCODING;
	ms_status = p_response_headers->Insert(&header);
	MS_XERR_AB(ms_status == MS_STATUS_OK);

	/* add content type (if available) */
	if (m_dlna_content_info.is_set == true)
	{
	    XDEBUG_TRACE1_0("adding content format to the response headers");
	    ms_status = p_response_headers->Insert(&m_dlna_content_info.content_type);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);
	}

	/* save response headers in item net param. it will be used by netdest before sending first data chunk */
	m_params.net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_GET_REQUEST_RESPONSE_HEADERS;
	m_params.net_descriptors.p_get_request_response_headers = p_response_headers;
    }

    ms_status =  MS_STATUS_OK;

XDEBUG_EXIT_POINT:
    if (!should_wait_for_async_call)
    {
	ProcessHorizontalClientRequestExit(ms_status);
    }
}

bool ITEM::ProcessHorizontalClientRequestIsSpeedValid(int speed)
{
    XDEBUG_DEFINE_FUNC_INFO("ProcessHorizontalClientRequestIsSpeedValid");
    int i;
    bool is_speed_valid = false;

    MS_XERR_AB(m_dlna_content_info.is_set == true);
    for (i = 0; i < m_dlna_content_info.num_supported_speed; i++)
    {
	if (speed == m_dlna_content_info.supported_speed_list[i])
	{
	    is_speed_valid = true;
	    break;
	}
    }
XDEBUG_EXIT_POINT:
    return is_speed_valid;
}


/**
 * @brief Callback from http_net_layer when the requested network operation is done
 *
 * @param p_this Pointer to this item
 * @param ms_status Result of the opreation
 *
 */
void ITEM::HttpSendHeadResponseAndCloseCallback(_in_ void * p_user_data, _in_ MS_STATUS operation_status)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HttpSendHeadResponseAndCloseCallback");
    ITEM*       p_this = (ITEM*)p_user_data;

    XDEBUG_TRACE1_2("xcon = %d. http operation done. status = %s", p_this->GetXconnection(), MS_COMMON::StatusToString(operation_status));

    /* this is part of processing HEAD request. continue to next step.
       note that if operation_status is not ok, the socket was not closed */
    p_this->ProcessHorizontalClientRequestExit(operation_status);
}

/**
 * @brief Callback from http_net_layer when the requested network operation is done
 *
 * @param p_this Pointer to this item
 * @param ms_status Result of the opreation
 *
 */
void ITEM::HttpSendInfoAndCloseCallback(_in_ void * p_user_data, _in_ MS_STATUS operation_status)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HttpSendInfoAndCloseCallback");

    XDEBUG_TRACE1_2("xcon = %d. http operation done. status = %s", ((ITEM*)p_user_data)->GetXconnection(), MS_COMMON::StatusToString(operation_status));

    /* Nothing to do */
}


/*-------------------------------------------------------------------------------------*/
void ITEM::HttpReqRecievedDoneCallback(
     MS_STATUS   status,
     void * p_user_data)
/*!<
 \description: call back function that is being called when the writer in netdest was opened
 \parameters:
 \- status : the status we get feom netdest
 \- p_this : the item
\*--------------------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HttpReqRecievedDoneCallback");
    ITEM_ACTION_FSM_EVENT event;
    ITEM*       p_item = (ITEM*)p_user_data;

    int graph_action_id;
    int graph_id;
    int graph_index;

    ITEM_PARAMS out_params;
    XDEBUG_TRACE1_0("In");

    memset(&out_params, 0, sizeof(ITEM_PARAMS));
    /*if an error occured in this stage then we cache it for the run  */
    if(status != MS_STATUS_OK)
    {
	p_item->m_error_on_first_stage_occured = XTRUE;
    }

    /*
       If the http connection was fully established (data/data+command) and a RUN command was already given then run the appropriate graph
    */
    if (p_item->m_command_connection_is_yet_to_be_received == XFALSE
	&& p_item->m_http_connection_first_stage_passed == XTRUE)
    {
	/*if an error already occured then we should not do the graph and return to Action FSM with error state  */
	if(p_item->m_error_on_first_stage_occured == XTRUE)
	{
	    XDEBUG_TRACE1_0("-MS_NETWORK_SERVER- an error was cached in early stage, sending error to action FSM");
	    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
            event.u.done_event.p_out_params = NULL;
            event.u.done_event.result = MS_STATUS_ERROR;
            p_item->ActionFsm(&event);
	}
	else
	{
	    /*we would like to use graph index that corresoponds to the run action [and not the http cb action]
	      otherwise if we would use the http cb action id than when we will undo the graph we would use the run action id
	      and this will be a problem */
	    if (p_item->m_timer_for_run.IsSet())
	    {
		XDEBUG_TRACE1_0("Got required connections from the client. The run-API timer is cancelled");
		p_item->m_timer_for_run.Cancel();
	    }
	    graph_id = (p_item->m_xcon_type == MS_XCON_TYPE_PLAYBACK_TO_NETWORK) ? MS_GRAPH_ID_RUN_PLAYBACK_TO_NET :
	               (p_item->m_xcon_type == MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK) ? MS_GRAPH_ID_RUN_CA_PLAYBACK_TO_NET :
	               MS_GRAPH_ID_START_LIVE_TO_NET;

	    graph_action_id = (p_item->m_xcon_type == MS_XCON_TYPE_PLAYBACK_TO_NETWORK) ? (uint32_t)E_ITEM_PB_TO_NET_ACT_START_PLAY :
	                      (p_item->m_xcon_type == MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK) ? (uint32_t)E_ITEM_PB_CA_TO_NET_ACT_START_PLAY :
                              (uint32_t)E_ITEM_LIVE_TO_NET_ACT_START_PLAY;

	    graph_index = p_item->ActionIDToGraphIndex(p_item->m_xcon_type, graph_action_id);

	    XDEBUG_TRACE1_3("-MS_NETWORK_SERVER- Doing graph. xcon_type = %d, graph_action_id = %d, graph_index = %d",
			    p_item->m_xcon_type, graph_action_id, graph_index);

	    GRAPH_ENGINE::InitGraph(
		&p_item->m_graphs[graph_index],
		MS_GetGraphDescription(graph_id),
		p_item,
		ServerRunAndRequestGraphCallback,
		GraphEngineJobCallback);
	    p_item->m_current_graph_index = graph_index;
	    p_item->DoGraph(graph_index);
	}
    }
    else /*cannot execute run graph */
    {
	XDEBUG_TRACE1_0("-MS_NETWORK_SERVER- cannot execute run graph as command channel not yet recieved");
	out_params.params_bit_mask = E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;
        out_params.net_descriptors.net_params_bit_mask = E_ITEM_NET_PARAM_TYPE_ACTION_DETAILED_RESULT;
        out_params.net_descriptors.action_detailed_result = MS_STATUS_NOT_RUNNING;
        event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
        event.u.done_event.p_out_params = &out_params;
	/*in any case we return ok. if there was an error we cached it for the run request  */
        event.u.done_event.result = MS_STATUS_OK;
        p_item->ActionFsm(&event);
    }
}


/**
 * @brief action handler for teh run PB to net action
 * @pre
 *
 * @param p_this
 * @param action_id
 * @param is_do
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ITEM::RunLiveToNetActionHandler(
        _in_ uint32_t action_id,
        _in_ XBOOL is_do)
{
    XDEBUG_DEFINE_FUNC_INFO("RunLiveToNetActionHandler");
    XDEBUG_TRACE1_0("In");
    ITEM_ACTION_FSM_EVENT event;
    ITEM_PARAMS out_params;
    MS_STATUS ms_status;
    int graph_action_id;
    int graph_id;
    int graph_index;
    NETDEST_FILTER *p_netdest_filter;

    memset(&out_params, 0, sizeof(ITEM_PARAMS));

    if (is_do == XFALSE)
    {
	if (m_timer_for_run.IsSet())
	{
	    XDEBUG_TRACE1_1("this=%p. Recieved stop. The run-API timer is cancelled",this);
	    m_timer_for_run.Cancel();
	}
	/* Note that a stop-request might be received BEFORE the "run" graph was executed, while waiting for client-connection. */
	if(m_command_connection_is_yet_to_be_received == XFALSE)
	{
	    /* Already received all required client connections and graph was already done */
	    /* undo the graph for this action */

        graph_id = MS_GRAPH_ID_START_LIVE_TO_NET;
        graph_index = ActionIDToGraphIndex(m_xcon_type, action_id);

        XDEBUG_TRACE1_2(
                "Undoing action:%s by undoing graph %s",
                ItemActionIDToString(m_xcon_type, action_id),
                MS_GraphIDToString(ActionIDToGraphID(m_xcon_type, action_id)));

        /* undo the graph for this action */
        m_current_graph_index = graph_index;
	UndoGraph(graph_index);
	}
	else
	{
	    /* If data-socket was already connected - then close it. and no need to undo graph since it was not executed yet */
	    if (m_params.net_descriptors.net_params_bit_mask &
		(uint32_t)E_ITEM_NET_PARAM_TYPE_DATA_SOCKET_INFO)
	    {
		XDEBUG_TRACE1_0("Received Stop while waiting for command-channel connection. Only closing the data-channel socket");

		/* get a pointer to netdest filter, in order to update it with the params */
		p_netdest_filter = (NETDEST_FILTER*)GetFilter(E_MS_FILTER_TYPE_NET_DEST);

		if (p_netdest_filter != NULL)
		{
		    ms_status = p_netdest_filter->CloseConnection(CloseConnectionDoneCallback);
		}
		else /* failed to find filter */
		{
		    MS_ASSERT_ZERO("Failed to get NETDEST filter from item");
		    event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
		    event.u.done_event.p_out_params = NULL;
		    event.u.done_event.result = MS_STATUS_OK;
		    ActionFsm(&event);
		}
	    }
	    else
	    {
		XDEBUG_TRACE1_0("Received Stop while waiting for client connection. No undo is needed");
		m_command_connection_is_yet_to_be_received = XFALSE;
		event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
		event.u.done_event.p_out_params = NULL;
		event.u.done_event.result = MS_STATUS_OK;
		ActionFsm(&event);
	    }
	}
    }
    else /*need to do the graph   */
    {
	/*if there was an error in previous stage then we need to send error to action FSM   */
	if(m_error_on_first_stage_occured == XTRUE)
	{
	    XDEBUG_TRACE1_0("-MS_NETWORK_SERVER- an error was cached in early stage, sending error to action FSM");
	    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
            event.u.done_event.p_out_params = NULL;
            event.u.done_event.result = MS_STATUS_ERROR;
            ActionFsm(&event);
	}
	/*check if we can excecute the graph or wait for callbacks  */
        else if(m_http_connection_first_stage_passed == XTRUE &&
	   m_command_connection_is_yet_to_be_received == XFALSE )
        {
	    if (m_timer_for_run.IsSet())
	    {
		XDEBUG_TRACE1_1("this=%p. Got required connections from the client. The run-API timer is cancelled",this);
		m_timer_for_run.Cancel();
	    }
            XDEBUG_TRACE1_0("-MS_NETWORK_SERVER- running graph");

            graph_action_id = m_current_action_id;
            graph_id = MS_GRAPH_ID_START_LIVE_TO_NET;
            graph_index = ActionIDToGraphIndex(m_xcon_type, graph_action_id);

	    GRAPH_ENGINE::InitGraph(
                    &m_graphs[graph_index],
                    MS_GetGraphDescription(graph_id),
                    this,
                    ServerRunAndRequestGraphCallback,
                    GraphEngineJobCallback);
            m_current_graph_index = graph_index;

	    DoGraph(graph_index);
        }
        else /*there was no error in early stage, but we cannot execute because we did not get http callbacks yet  */
        {
	    /* beginning of run activity, start the timer */
	    XDEBUG_TRACE1_1("this=%p. Setting timer for getting http requests from the client",this);
	    m_timer_for_run.Set(RunLiveOrPlaybackToNetTimer);
            XDEBUG_TRACE1_0("-MS_NETWORK_SERVER- haven't got the sockets yet, returning MS_STATUS_NOT_RUNNING");
            m_http_connection_first_stage_passed = XTRUE;
	    /*send event to actionFSM*/
	    out_params.net_descriptors.net_params_bit_mask = E_ITEM_NET_PARAM_TYPE_ACTION_DETAILED_RESULT;
	    out_params.params_bit_mask = E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;
            out_params.net_descriptors.action_detailed_result = MS_STATUS_NOT_RUNNING;
            ms_status = MS_STATUS_OK;
            event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
            event.u.done_event.p_out_params = &out_params;
            event.u.done_event.result = ms_status;
            ActionFsm(&event);
        }
    }
}


void ITEM::ServerRunAndRequestGraphCallback(
        uint32_t graph_id,
        GRAPH_INFO info,
        void *p_graph_owner)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ServerRunAndRequestGraphCallback");

    ITEM* p_this = (ITEM*)p_graph_owner;
    ITEM_ACTION_FSM_EVENT event;
    ITEM_PARAMS out_params;
    XDEBUG_TRACE1_0("in");
    memset(&out_params, 0, sizeof(ITEM_PARAMS));

    switch (info)
    {
    case E_GRAPH_INFO_DONE: /* done - raise event to action fsm */
        out_params.net_descriptors.net_params_bit_mask = E_ITEM_NET_PARAM_TYPE_ACTION_DETAILED_RESULT;
        out_params.params_bit_mask = E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;
        out_params.net_descriptors.action_detailed_result = MS_STATUS_OK;
        event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
        event.u.done_event.p_out_params = &out_params;
        event.u.done_event.result = MS_STATUS_OK;
        p_this->ActionFsm(&event);
        break;

    case E_GRAPH_INFO_ERROR: /* error - raise event to action fsm */
        event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
        event.u.done_event.p_out_params = NULL;
        event.u.done_event.result = p_this->GetCurrentGraph()->last_error;
        p_this->ActionFsm(&event);
        break;

    case E_GRAPH_INFO_UNDONE: /* undone - raise event to action fsm */
        event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
        event.u.undone_event.result = MS_STATUS_OK;
        p_this->ActionFsm(&event);
        break;

    case E_GRAPH_INFO_INVALID:
    case E_GRAPH_INFO_LAST:
        MS_ASSERT_ZERO("Invalid graph info");
        break;
    }
}

#endif /* ENABLE_STREAM_TO_NETWORK */

/*-------------------------------------------------------------------------------------*/
#if defined ENABLE_STREAM_FROM_NETWORK || defined ENABLE_STREAM_TO_NETWORK
#undef STAT
#define  STAT Static
void ITEM::SetSocketPriortiyDoneCallback(MS_STATUS 	result,
					 void * 		p_user_data)
{
    ITEM_ACTION_FSM_EVENT event;
    ITEM*       p_item = (ITEM*)p_user_data;
    ITEM_PARAMS           out_params;

    memset(&out_params, 0, sizeof(out_params));

    /*send event to action FSM  */
    event.type 			= E_ITEM_ACTION_FSM_EV_TYPE_DONE;
    event.u.done_event.p_out_params = &out_params;
    event.u.done_event.result 	= result;
    p_item->ActionFsm(&event);
    return;
}
#undef STAT
#define  STAT
#endif /* defined ENABLE_STREAM_FROM_NETWORK || defined ENABLE_STREAM_TO_NETWORK */

#if defined ENABLE_STREAM_FROM_NETWORK
void ITEM::StreamFromNetSetSpeedActionCallbackHandler(
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
/*!<
  \Description: Handles a set speed action on stream from net chain
  \Parameters:
  \- p_this : Pointer to this item.
  \- action_id : ID of the action - must be E_ITEM_STREAM_FROM_NET_ACT_SET_SPEED
  \- is_do : Weather to do or undo this action - must be true.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("StreamFromNetSetSpeedActionCallbackHandler");
    ITEM_ACTION_FSM_EVENT event;

    MS_ASSERT(action_id == (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_SET_SPEED);

    MS_ASSERT(is_do);

    if (!is_do)
    {
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
	event.u.undone_event.result = MS_STATUS_ERROR;
	ActionFsm(&event);
    }
    else
    {
	MS_ASSERT((m_params.params_bit_mask &
		   (uint32_t)E_ITEM_PARAM_TYPE_SPEED));
	MS_ASSERT((m_params.params_bit_mask &
		   (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS));

	MS_ASSERT((m_params.net_descriptors.net_params_bit_mask &
		   (uint32_t)E_ITEM_NET_PARAM_TYPE_SYNC_NUM));
	MS_ASSERT((m_params.net_descriptors.net_params_bit_mask &
		   (uint32_t)E_ITEM_NET_PARAM_TYPE_NETWORK_SPEED_INFO));

	XDEBUG_TRACE1_3("before calling client_transcont : speed = %d, params.net_speed_info.should_flush = %d, params.net_speed_info.is_key_frame = %d",
			m_params.speed,
			m_params.net_descriptors.net_speed_info.should_flush,
			m_params.net_descriptors.net_speed_info.is_key_frame);

	/* ask transition controller to set the speed */
	m_client_transition_controller.SetSpeed(
	    m_params.speed,
	    m_params.net_descriptors.net_speed_info.should_flush,
	    m_params.net_descriptors.net_speed_info.is_key_frame,
	    m_params.net_descriptors.net_speed_info.key_frame_display_interval,
	    m_params.net_descriptors.sync_number,
	    SetSpeedDoneCallback);

    }

}

void ITEM::StreamFromNetUpdateSelectionActionHandler(
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
/*!<
  \Description: Handles update-selection action
  \Parameters:
  \- p_this : Pointer to this item.
  \- action_id : ID of the action - must be E_ITEM_STREAM_FROM_NET_ACT_UPDATE_SELECTION
  \- is_do : Weather to do or undo this action - must be true.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("StreamFromNetUpdateSelectionActionHandler");
    ITEM_ACTION_FSM_EVENT event;

    MS_ASSERT(action_id == (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_UPDATE_SELECTION);

    MS_ASSERT(is_do);

    if (!is_do)
    {
        event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
        event.u.undone_event.result = MS_STATUS_ERROR;
        ActionFsm(&event);
    }
    else
    {
        /* inform transition controller on selection update*/
        m_client_transition_controller.UpdateSelection(UpdateSelectionDoneCallback);

    }
}

void ITEM::StreamFromNetFlushActionCallbackHandler(
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
/*!<
  \Description: Handles a flush action
  \Parameters:
  \- p_this : Pointer to this item.
  \- action_id : ID of the action - must be E_ITEM_STREAM_FROM_NET_ACT_FLUSH
  \- is_do : Weather to do or undo this action - must be true.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("StreamFromNetFlushActionCallbackHandler");
    ITEM_ACTION_FSM_EVENT event;

    MS_ASSERT(action_id == (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_FLUSH);

    MS_ASSERT(is_do);

    if (!is_do)
    {
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
	event.u.undone_event.result = MS_STATUS_ERROR;
	ActionFsm(&event);
    }
    else
    {
	MS_ASSERT((m_params.net_descriptors.net_params_bit_mask &
		   (uint32_t)E_ITEM_NET_PARAM_TYPE_SYNC_NUM));

	/* ask transition controller to flush*/
	m_client_transition_controller.Flush(
	    m_params.net_descriptors.sync_number,
			       FlushDoneCallback);
    }
}


void ITEM::StreamFromNetSetStreamingModeActionHandler(
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
/*!<
  \Description: handles the set streamig type action
  \Parameters:
  \- p_this : Pointer to this item.
  \- action_id : ID of the action - must be E_ITEM_STREAM_FROM_NET_ACT_SET_STREAMING_MODE
  \- is_do : Weather to do or undo this action - must be true.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("StreamFromNetSetStreamingModeActionHandler");
    ITEM_ACTION_FSM_EVENT event;
    ITEM_VARIABLE item_var;
    MS_ASSERT(action_id == (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_SET_STREAMING_MODE);

    MS_ASSERT(is_do);

    if (!is_do)
    {
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
	event.u.undone_event.result = MS_STATUS_ERROR;
	ActionFsm(&event);
    }
    else
    {
	GetVariable(E_ITEM_VAR_TYPE_STREAMING_MODE,&item_var);
	/* ask transition controller to set the streaming type */
	m_client_transition_controller.SetStreamingMode(
					  item_var.u.streaming_mode.type,
					  StreamFromNetSetStreamingModeDoneCallback);

    }
}


void ITEM::StreamFromNetGetPositionActionCallbackHandler(
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
/*!<
  \Description: Handles a get position action
  \Parameters:
  \- p_this : Pointer to this item.
  \- action_id : ID of the action - must be E_ITEM_STREAM_FROM_NET_ACT_GET_POSITION
  \- is_do : Weather to do or undo this action - must be true.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("StreamFromNetGetPositionActionCallbackHandler");
    ITEM_ACTION_FSM_EVENT event;

    MS_ASSERT(action_id == (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_GET_POSITION);

    MS_ASSERT(is_do);

    if (!is_do)
    {
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
	event.u.undone_event.result = MS_STATUS_ERROR;
	ActionFsm(&event);
    }
    else
    {
	MS_ASSERT((m_params.net_descriptors.net_params_bit_mask &
		   (uint32_t)E_ITEM_NET_PARAM_TYPE_GET_POSITION_INFO));

	/* ask transition controller to get the position */
	m_client_transition_controller.GetPosition(m_params.net_descriptors.get_position_info.method, StreamFromNetGetPositionDoneCallback);

    }
}
void ITEM::UpdateSelectionDoneHanlder(_in_ MS_STATUS          ms_status)
{
    ITEM_ACTION_FSM_EVENT event;

    /* fire the actino done event */
    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
    event.u.done_event.result = ms_status;
    event.u.done_event.p_out_params = NULL;
    ActionFsm(&event);
}


/**
 * @brief Callback from the client transition contorller when flush is done
 *
 * @param p_this Pointer to this item
 * @param ms_status The result of the flush operation
 *
 */
void ITEM::FlushDoneCallbackHandler(_in_ MS_STATUS 	 ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO("FlushDoneCallbackHandler");
    ITEM_ACTION_FSM_EVENT event;

    /*If flush was called due to seek , or speed change, we need to lower the EOF flag so that
      EOF will be raised again when speed was changed or position was modified. */
    /*the below is just for testing.... , need to remove after approved to be working. */
    if (m_is_edge_of_file == XTRUE)
    {
        XDEBUG_WARN1_0("EOF set, unsetting the EOF flag");
    }
    m_is_edge_of_file = XFALSE ;

    /* fire the actino done event */
    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
    event.u.done_event.result = ms_status;
    event.u.done_event.p_out_params = NULL;
    ActionFsm(&event);
}

void ITEM::StreamFromNetGetPositionDoneCallbackHandler(
						  _in_ XI64        	 position,
						  _in_ MS_STATUS   	 ms_status)
{
    ITEM_ACTION_FSM_EVENT event;
    ITEM_PARAMS out_params;

    /* build the out params */
    memset(&out_params, 0, sizeof(ITEM_PARAMS));

    out_params.params_bit_mask = (uint32_t)E_ITEM_PARAM_TYPE_POSITION;
    /* position might be PTS or packet number */
    out_params.pos.time_pos = position;
    /* AKATZ @tbd do we need to add pts enum??? */
    out_params.pos.type = MS_POSITION_TYPE_BY_TIME;

    /* fire the actino done event */
    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
    event.u.done_event.result = ms_status;
    event.u.done_event.p_out_params = &out_params;
    ActionFsm(&event);
}

void ITEM::StreamFromNetSetStreamingModeDoneCallbackHandler(_in_ MS_STATUS   	 ms_status)
{
    ITEM_ACTION_FSM_EVENT event;

    /* fire the actino done event */
    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
    event.u.done_event.result = ms_status;
    event.u.done_event.p_out_params = NULL;
    ActionFsm(&event);
}


#endif /* ENABLE_STREAM_FROM_NETWORK */

#ifdef ENABLE_UDP_CLIENT

void ITEM::UdpClientUpdateMulticastActionHandlerCallback(ITEM *p_this, uint32_t   action_id, XBOOL      is_do)
{
    p_this->UdpClientUpdateMulticastActionHandler(action_id, is_do);
}

void ITEM::UdpClientUpdateMulticastActionHandler(
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
{
    XDEBUG_DEFINE_FUNC_INFO("UdpClientUpdateMulticastActionHandler");
    ITEM_ACTION_FSM_EVENT event;
    MS_ASSERT(action_id == (uint32_t)E_ITEM_UDP_CLIENT_ACT_UPDATE_MULTICAST);

    MS_ASSERT(is_do);

    if (!is_do)
    {
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
	event.u.undone_event.result = MS_STATUS_ERROR;
	ActionFsm(&event);
    }
    else
    {
	/* ask udp_transition_controller to update multicast addresses (buffering should be halted and then resumed) */
	m_udp_transition_controller.UpdateMulticastAddrs(UdpClientUpdateMulticastDoneCallback);
    }
}

void ITEM::UdpClientUpdateMulticastDoneCallbackHandler(_in_ MS_STATUS    ms_status)
{
    ITEM_ACTION_FSM_EVENT event;

    /* fire the actino done event */
    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
    event.u.done_event.result = ms_status;
    event.u.done_event.p_out_params = NULL;
    ActionFsm(&event);
}
#endif /* ENABLE_UDP_CLIENT */



/*---------------------------------------------------------------------------*/
void ITEM::VodSetSpeedActionHandler(
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
/*!<
  \Description: Handles a VOD set speed action
  \Parameters:
  \- p_this : Pointer to this item.
  \- action_id : ID of the action - must be E_ITEM_CLIENT_VOD_ACT_SET_SPEED
  \- is_do : Weather to do or undo this action - must be true.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("VodSetSpeedActionHandler");

    ITEM_ACTION_FSM_EVENT event;
#ifdef ENABLE_NETWORK_CLIENT
    ITEM_PARAMS out_params;
#endif

    MS_ASSERT(action_id == (uint32_t)E_ITEM_CLIENT_VOD_ACT_SET_SPEED);
    MS_ASSERT(is_do);

    if (!is_do)
    {
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
	event.u.undone_event.result = MS_STATUS_ERROR;
	ActionFsm(&event);
    }
    else
    {
#ifdef ENABLE_NETWORK_CLIENT
	/*
	  if we are ready to play or later in the xcon life cycle -
	  make a speed transition, including verifier interaction
	*/
        if (m_xcon_state_bit_map &
	    (uint32_t)E_ITEM_CLIENT_VOD_STATE_DEVS_PREPARED)
	{
	    MS_ASSERT(m_params.params_bit_mask &
		      E_ITEM_PARAM_TYPE_SPEED);

	    /* ask transition controller to set the speed */
	    m_p_vod_security->SetSpeed(m_params.speed);
	}
	else /* otherwise just remember the requested speed */
	{
	    /*
	       params were stored - speed will change during prepare -
	       return action done
	    */
	    memset(&out_params, 0, sizeof(ITEM_PARAMS));
	    out_params.params_bit_mask = (uint32_t)E_ITEM_PARAM_TYPE_SPEED;
	    out_params.speed = m_params.speed;

	    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	    event.u.done_event.result = MS_STATUS_OK;
	    event.u.done_event.p_out_params = &out_params;
	    ActionFsm(&event);
	}
#else
	MS_ASSERT_ZERO("Not supported in non-client build");

	/* fire the actino done event */
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	event.u.done_event.result = MS_STATUS_ERROR;
	event.u.done_event.p_out_params = NULL;
	ActionFsm(&event);

#endif
    }
}

#ifdef MS_ENABLE_PLAY_FROM_NON_TS

/*---------------------------------------------------------------------------*/
void ITEM::SetUserContentPositionActionHandler(
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
/*!<
  \Description: Handles a set position action
  \Parameters:
  \- p_this : Pointer to this item.
  \- action_id : ID of the action - must be E_ITEM_LOCAL_PB_ACT_SET_POSITION
  \- is_do : Weather to do or undo this action - must be true.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SetUserContentPositionActionHandler");
    ITEM_ACTION_FSM_EVENT event;
#ifdef ENABLE_PVR
    ITEM_PARAMS           out_params;
#endif /* ENABLE_PVR */
    MS_STATUS             ms_status = MS_STATUS_OK;

    MS_ASSERT((action_id ==(uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_SET_POSITION));

    MS_ASSERT(is_do);

    if (!is_do)
    {
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
	event.u.undone_event.result = MS_STATUS_ERROR;
	ActionFsm(&event);
    }
    else
    {
#ifdef ENABLE_PVR
	/* First, check that the position given is valid:
	   1. position param is given in item params
	   2. If the ref point is from begin or end (i.e. not from current),
	   the position must be POSITIVE number */
	if (!(m_params.params_bit_mask &
	      ((uint32_t)E_ITEM_PARAM_TYPE_POSITION)))
	{
	    XDEBUG_ERR1_1("Not enough params for set position! params bitmask=0x%x.",
			  m_params.params_bit_mask);
	    MS_ASSERT_ZERO("Not enough params for set position");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}

	if ((m_params.pos.type <= MS_POSITION_TYPE_INVALID) ||
	    (m_params.pos.type >= MS_POSITION_TYPE_LAST))
	{
	    MS_ASSERT_ZERO("Invalid position type: should be by time or by packet.");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}

	/* the only combination allowed are:
	   1. by time, any ref point beside CURRENT_INJECTION (regular set position)
	   2. ref point CURRENT_INJECTION, only by packet (for video pid pmt change) */
	if (((m_params.pos.from_where != MS_REF_POINT_CURRENT_INJECTION) &&
	     (m_params.pos.type == MS_POSITION_TYPE_BY_PACKET)) ||
	    ((m_params.pos.from_where == MS_REF_POINT_CURRENT_INJECTION) &&
	     (m_params.pos.type != MS_POSITION_TYPE_BY_PACKET))) /* 2 */
	{
	    XDEBUG_ERR1_2("Failed to set position: type=%d, ref point=%d.",
			  m_params.pos.type,
			  m_params.pos.from_where);
	    MS_ASSERT_ZERO("position is either by time or to ref point CURRENT_INJECTION. "
			   "Other combionations not supported!");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}

	if ((m_params.pos.from_where != MS_REF_POINT_CURRENT) &&
	    (!(XI64GE(&m_params.pos.time_pos, &ms_zero64))))
	{
	    /* negative position is allowed only if ref point is current */
	    XDEBUG_ERR1_3("Invalid negative position! ref point=%d, pos=[%ld, %lu]",
			  m_params.pos.from_where,
			  MSUTILS::XI64Hi(&m_params.pos.time_pos),
			  MSUTILS::XI64Low(&m_params.pos.time_pos));
	    MS_ASSERT_ZERO("Not enough params for set position");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}

	/*
	  Today we really start reading data when playback item
	  reaches BUFFERING state. Until then we do not buffer any data
	  and therefore its enough to remember the position in which
	  we should begin. Note that in the past buffering was
	  done at state ready_to_play but this was problematic
	  since only later we knew the video encoding and therefore
	  we did not know how to buffer i-frames for trick mode
	  playback
	*/
	if (m_xcon_state_bit_map & (uint32_t)E_ITEM_USER_CONTENT_PB_STATE_PLAYING)
	{
	    /*
	       if we are after buffering, do not translate the
	       given position to absolute position. The reason is the scenario:
	       - set position to 0 from start / end.
	       - start running, the position changes, but the position params in
	       item don't change!!!
	       - set position from current, will refer to the last position that was
	       set by the user and not to the last position that was played!!
	    */

	    if (m_params.pos.type != MS_POSITION_TYPE_BY_PACKET)
	    {
		m_position_time64 = m_params.pos.time_pos;
		m_position_ref_point = m_params.pos.from_where;
	    }
	    /* ask transition controller to set the speed */
	    if(m_xcon_type == MS_XCON_TYPE_PLAY_USER_CONTENT)
	    {
		XDEBUG_ASSERT(m_params.pos.type == MS_POSITION_TYPE_BY_TIME);
		m_user_content_transition_controller->SetPosition(m_params.pos.time_pos,
								  m_params.pos.from_where,
				      SetPositionDoneCallback);
	    }
	}
	else /* otherwise just remember the requested speed */
	{
	    /* cannot set position that is reffering to injection position before the
	       playback is at buffering stage.
	       This part is not implemented yet */
	    MS_ASSERT(m_params.pos.from_where != MS_REF_POINT_CURRENT_INJECTION);

	    /*
	       params were stored - position will change during prepare -
	       return action done
	    */

	    /* set item position data */
	    SetItemAbsolutePosition();
	    /* we do not expect a current position ref, SetItemAbsolutePosition
	       function shoule take care of this. In fusion it was
	       disabled altogether, in mor, even if SetPosition is according
	       to cur. pos, it is supposed to get converted to absolute */
	    MS_ASSERT(m_position_ref_point != MS_REF_POINT_CURRENT);

	    /* build the out params, and inform SetPosition action is done */
	    memset(&out_params, 0, sizeof(ITEM_PARAMS));
	    out_params.params_bit_mask =
		(uint32_t)E_ITEM_PARAM_TYPE_POSITION;

	    out_params.pos.time_pos = m_position_time64;
	    out_params.pos.from_where = m_position_ref_point;
	    out_params.pos.type = MS_POSITION_TYPE_BY_TIME;

	    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	    event.u.done_event.result = MS_STATUS_OK;
	    event.u.done_event.p_out_params = &out_params;
	    ActionFsm(&event);
	} /* is after buffering */
#else /* ENABLE_PVR */
	MS_ASSERT_ZERO("Not supported in non-pvr build");

	/* fire the actino done event */
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	event.u.done_event.result = MS_STATUS_ERROR;
	event.u.done_event.p_out_params = NULL;
	ActionFsm(&event);

#endif /* ENABLE_PVR */
    } /* is_do */

#ifdef ENABLE_PVR
XDEBUG_EXIT_POINT:
#endif /* ENABLE_PVR */
    if (ms_status != MS_STATUS_OK)
    {
	/* If we got here, it means that we jump from
	   fatal error case during the function.
	   In this case, return error to the action FSM. */
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	event.u.done_event.result = MS_STATUS_ERROR;
	event.u.done_event.p_out_params = NULL;
	ActionFsm(&event);
    }
    return;
}
#endif
/*---------------------------------------------------------------------------*/
void ITEM::SetPositionActionHandler(
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
/*!<
  \Description: Handles a set position action
  \Parameters:
  \- p_this : Pointer to this item.
  \- action_id : ID of the action - must be E_ITEM_LOCAL_PB_ACT_SET_POSITION
  \- is_do : Weather to do or undo this action - must be true.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SetPositionActionHandler");
    ITEM_ACTION_FSM_EVENT event;
#ifdef ENABLE_PVR
    ITEM_PARAMS           out_params;
#endif /* ENABLE_PVR */
    MS_STATUS             ms_status = MS_STATUS_OK;

    MS_ASSERT((( (m_xcon_type == MS_XCON_TYPE_LOCAL_PLAYBACK )) && (action_id == (uint32_t)E_ITEM_LOCAL_PB_ACT_SET_POSITION)) ||
	      ((m_xcon_type == MS_XCON_TYPE_PLAYBACK_TO_NETWORK) &&(action_id == (uint32_t)E_ITEM_PB_TO_NET_ACT_SET_POSITION)) ||
	      ((m_xcon_type == MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK) &&(action_id == (uint32_t)E_ITEM_PB_CA_TO_NET_ACT_SET_POSITION)) ||
	      ((m_xcon_type == MS_XCON_TYPE_CLIENT_IMPORT) &&(action_id == (uint32_t)E_ITEM_CLIENT_IMPORT_ACT_SET_POSITION)));


    MS_ASSERT(is_do);

    if (!is_do)
    {
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
	event.u.undone_event.result = MS_STATUS_ERROR;
	ActionFsm(&event);
    }
    else
    {
#ifdef ENABLE_PVR
	/* First, check that the position given is valid:
	   1. position param is given in item params
	   2. If the ref point is from begin or end (i.e. not from current),
	   the position must be POSITIVE number */
	if (!(m_params.params_bit_mask &
	      ((uint32_t)E_ITEM_PARAM_TYPE_POSITION)))
	{
	    XDEBUG_ERR1_1("Not enough params for set position! params bitmask=0x%x.",
			  m_params.params_bit_mask);
	    MS_ASSERT_ZERO("Not enough params for set position");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}

	if ((m_params.pos.type <= MS_POSITION_TYPE_INVALID) ||
	    (m_params.pos.type >= MS_POSITION_TYPE_LAST))
	{
	    MS_ASSERT_ZERO("Invalid position type: should be by time or by packet.");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}

	/* the only combination allowed are:
	   1. by time, any ref point beside CURRENT_INJECTION (regular set position)
	   2. ref point CURRENT_INJECTION, only by packet (for video pid pmt change) */
	if (((m_params.pos.from_where != MS_REF_POINT_CURRENT_INJECTION) &&
	     (m_params.pos.type == MS_POSITION_TYPE_BY_PACKET)) ||
	    ((m_params.pos.from_where == MS_REF_POINT_CURRENT_INJECTION) &&
	     (m_params.pos.type != MS_POSITION_TYPE_BY_PACKET))) /* 2 */
	{
	    XDEBUG_ERR1_2("Failed to set position: type=%d, ref point=%d.",
			  m_params.pos.type,
			  m_params.pos.from_where);
	    MS_ASSERT_ZERO("position is either by time or to ref point CURRENT_INJECTION. "
			   "Other combionations not supported!");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}

	if ((m_params.pos.from_where != MS_REF_POINT_CURRENT) &&
	    (!(XI64GE(&m_params.pos.time_pos, &ms_zero64))))
	{
	    /* negative position is allowed only if ref point is current */
	    XDEBUG_ERR1_3("Invalid negative position! ref point=%d, pos=[%ld, %lu]",
			  m_params.pos.from_where,
			  MSUTILS::XI64Hi(&m_params.pos.time_pos),
			  MSUTILS::XI64Low(&m_params.pos.time_pos));
	    MS_ASSERT_ZERO("Not enough params for set position");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}

	/*
	  Today we really start reading data when playback item
	  reaches BUFFERING state. Until then we do not buffer any data
	  and therefore its enough to remember the position in which
	  we should begin. Note that in the past buffering was
	  done at state ready_to_play but this was problematic
	  since only later we knew the video encoding and therefore
	  we did not know how to buffer i-frames for trick mode
	  playback
	*/
	if (m_p_transition_controller == NULL)
        {
            MS_ASSERT_ZERO("set position is not supported (m_p_transition_controller == NULL)!!!!");
	    /* fire the actino done event */
	    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	    event.u.done_event.result = MS_STATUS_ERROR;
	    event.u.done_event.p_out_params = NULL;
	    ActionFsm(&event);
	}
	else if (((
		      (m_xcon_type == MS_XCON_TYPE_LOCAL_PLAYBACK )) &&
		  (m_xcon_state_bit_map & (uint32_t)E_ITEM_LOCAL_PB_STATE_BUFFERING)) || /* buffering in local playback or */
		 ((m_xcon_type == MS_XCON_TYPE_PLAYBACK_TO_NETWORK) &&
		  (m_xcon_state_bit_map & (uint32_t)E_ITEM_PB_TO_NET_STATE_PLAYING) &&
		  (m_command_connection_is_yet_to_be_received == XFALSE)) || /* playing in playback to net */
		 ((m_xcon_type == MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK) &&
		  (m_xcon_state_bit_map & (uint32_t)E_ITEM_PB_CA_TO_NET_STATE_PLAYING) &&
		  (m_command_connection_is_yet_to_be_received == XFALSE)) || /* playing in playback ca to net */
		 ((m_xcon_type == MS_XCON_TYPE_CLIENT_IMPORT) &&
		  (m_xcon_state_bit_map & (uint32_t)E_ITEM_CLIENT_IMPORT_STATE_BUFFERING))) /* buffering in playback to net */
	{
	    /*
	      if we are after buffering, do not translate the
	      given position to absolute position. The reason is the scenario:
	      - set position to 0 from start / end.
	      - start running, the position changes, but the position params in
	      item don't change!!!
	      - set position from current, will refer to the last position that was
	       set by the user and not to the last position that was played!!
	    */

	    if (m_params.pos.type != MS_POSITION_TYPE_BY_PACKET)
	    {
		m_position_time64 = m_params.pos.time_pos;
		m_position_ref_point = m_params.pos.from_where;
	    }

	    /* ask transition controller to set the speed */
	    m_p_transition_controller->SetPosition(m_params.pos.type,
						   m_params.pos.packet_pos,
						   m_params.pos.time_pos,
						   m_params.pos.from_where,
						   SetPositionDoneCallback);
	}
	else /* otherwise just remember the requested speed */
	{
	    /* cannot set position that is reffering to injection position before the
	       playback is at buffering stage.
	       This part is not implemented yet */
	    MS_ASSERT(m_params.pos.from_where != MS_REF_POINT_CURRENT_INJECTION);

	    /*
	       params were stored - position will change during prepare -
	       return action done
	    */

	    if ((m_is_edge_of_file) &&
		(XFALSE == m_is_in_set_speed_sequence))
            {
                XDEBUG_WARN1_0("removing EOF flag");
	        m_is_edge_of_file = XFALSE ;
            }

	    /* set item position data */
	    SetItemAbsolutePosition();
	    /* we do not expect a current position ref, SetItemAbsolutePosition
	       function shoule take care of this. In fusion it was
	       disabled altogether, in mor, even if SetPosition is according
	       to cur. pos, it is supposed to get converted to absolute */
	    MS_ASSERT(m_position_ref_point != MS_REF_POINT_CURRENT);

	    if ((XFALSE == m_is_in_set_speed_sequence) &&
		(((m_xcon_type == MS_XCON_TYPE_LOCAL_PLAYBACK) &&
		 (m_xcon_state_bit_map & (uint32_t)E_ITEM_LOCAL_PB_STATE_READY_TO_PLAY)) || /* ready to play in local playback or */
		((m_xcon_type == MS_XCON_TYPE_PLAYBACK_TO_NETWORK) &&
		 (m_xcon_state_bit_map & (uint32_t)E_ITEM_PB_TO_NET_STATE_MDI_OPENED)) || /* mdi opened in playback to net*/
		((m_xcon_type == MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK) &&
		 (m_xcon_state_bit_map & (uint32_t)E_ITEM_PB_CA_TO_NET_STATE_MDI_OPENED)) || /* mdi opened in playback ca to net*/
		((m_xcon_type == MS_XCON_TYPE_CLIENT_IMPORT) &&
		 (m_xcon_state_bit_map & (uint32_t)E_ITEM_CLIENT_IMPORT_STATE_READY_TO_PLAY)))) /* ready to play in shared-planner client */
	    {
		/* only if we're after prepare, we have MDI context to
		   report the position to MDI */
		/* inform mdi of playback time (async).
		   We have to do it even when not yet buffering, because
		   in CA hole at beg of playback, we are not yet buffering
		   but core expects a notification from verifier for CW status */
		SetPlaybackTime(UpdatePlaybackTimeCallback);
 	        }
	    else /* not prepared yet */
	    {
		/* After open - no MDI context yet, so cannot report position
		   to MDI */
		/* build the out params, and inform SetPosition action is done */
		memset(&out_params, 0, sizeof(ITEM_PARAMS));
		out_params.params_bit_mask =
		    (uint32_t)E_ITEM_PARAM_TYPE_POSITION;

		out_params.pos.time_pos = m_position_time64;
		out_params.pos.from_where = m_position_ref_point;
		out_params.pos.type = MS_POSITION_TYPE_BY_TIME;

		event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
		event.u.done_event.result = MS_STATUS_OK;
		event.u.done_event.p_out_params = &out_params;
		ActionFsm(&event);
	    } /* is after prepare */
	} /* is after buffering */
#else /* ENABLE_PVR */
	MS_ASSERT_ZERO("Not supported in non-pvr build");

	/* fire the actino done event */
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	event.u.done_event.result = MS_STATUS_ERROR;
	event.u.done_event.p_out_params = NULL;
	ActionFsm(&event);

#endif /* ENABLE_PVR */
    } /* is_do */

#ifdef ENABLE_PVR
XDEBUG_EXIT_POINT:
#endif /* ENABLE_PVR */
    if (ms_status != MS_STATUS_OK)
    {
	/* If we got here, it means that we jump from
	   fatal error case during the function.
	   In this case, return error to the action FSM. */
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	event.u.done_event.result = MS_STATUS_ERROR;
	event.u.done_event.p_out_params = NULL;
	ActionFsm(&event);
    }
    return;
}

#ifdef ENABLE_ABR
/*---------------------------------------------------------------------------*/
void ITEM::SetPositionAbrLiveActionHandler(
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
/*!<
  \Description: Handles a set position action for the OTT adaptive bitrate live connection type
  \Parameters:
  \- p_this : Pointer to this item.
  \- action_id : ID of the action - must be E_ITEM_LOCAL_PB_ACT_SET_POSITION
  \- is_do : Weather to do or undo this action - must be true.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SetPositionAbrLiveActionHandler");
    ITEM_ACTION_FSM_EVENT event;
    MS_STATUS             ms_status = MS_STATUS_OK;

    MS_ASSERT((action_id == (uint32_t)E_ITEM_ABR_LIVE_ACT_SET_POSITION) ||
	      (action_id == (uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_SET_POSITION) ||
	      (action_id == (uint32_t)E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_ACT_SET_POSITION));
    MS_ASSERT(is_do);

    if (!is_do)
    {
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
	event.u.undone_event.result = MS_STATUS_ERROR;
	ActionFsm(&event);
    }
    else
    {
	if (!(m_params.params_bit_mask &
	      ((uint32_t)E_ITEM_PARAM_TYPE_POSITION)))
	{
	    XDEBUG_ERR1_1("Not enough params for set position! params bitmask=0x%x.",
			  m_params.params_bit_mask);
	    MS_ASSERT_ZERO("Not enough params for set position");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}

	if ((m_params.pos.type <= MS_POSITION_TYPE_INVALID) ||
	    (m_params.pos.type >= MS_POSITION_TYPE_LAST))
	{
	    MS_ASSERT_ZERO("Invalid position type: should be by time or by packet.");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}

	XDEBUG_TRACE1_3("calling ABRSetPosition with m)params.pos.time_pos=[%ld, %lu], m_params.pos.from_where=%d",
			MSUTILS::XI64Hi(&m_params.pos.time_pos),
			MSUTILS::XI64Low(&m_params.pos.time_pos),
			m_params.pos.from_where);

	m_p_abrsrc->SetPosition(
	    m_params.pos.time_pos,
	    m_params.pos.from_where,
	    SetPositionDoneCallback);
    }

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	/* If we got here, it means that we jump from
	   fatal error case during the function.
	   In this case, return error to the action FSM. */
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	event.u.done_event.result = MS_STATUS_ERROR;
	event.u.done_event.p_out_params = NULL;
	ActionFsm(&event);
    }

    return;
}

/*---------------------------------------------------------------------------*/
void ITEM::CwReadyIndicationAbrActionHandler(
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
/*!<
  \Description: Handles a CW ready indication  action for the OTT adaptive bitrate live connection type
  \Parameters:
  \- p_this : Pointer to this item.
  \- action_id : ID of the action - must be E_ITEM_LOCAL_PB_ACT_SET_POSITION
  \- is_do : Weather to do or undo this action - must be true.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SCwReadyIndicationAbrActionHandler");
    ITEM_ACTION_FSM_EVENT event;
    ITEM_PARAMS           out_params;
    MS_STATUS             ms_status = MS_STATUS_OK;


    MS_ASSERT(action_id == (uint32_t)E_ITEM_ABR_LIVE_ACT_CW_READY_INDICATION);
    MS_ASSERT(is_do);

    memset(&out_params, 0, sizeof(out_params));

    if (!is_do)
    {
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
	event.u.undone_event.result = MS_STATUS_ERROR;
	ActionFsm(&event);
    }
    else
    {
	/* afisher: @todo add to this function a CW status (ok or no ok) */
	m_p_abrsrc->CwReadyIndication();

	event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	event.u.done_event.result = ms_status;
	event.u.done_event.p_out_params = &out_params;
	ActionFsm(&event);
    }
}

/*---------------------------------------------------------------------------*/
void ITEM::SmoothStreamingUpdateSelectionActionHandler(
    uint32_t action_id,
    XBOOL is_do)
{
    XDEBUG_DEFINE_FUNC_INFO("SmoothStreamingUpdateSelectionActionHandler");

    ITEM_ACTION_FSM_EVENT 	event;
    ITEM_PARAMS           	out_params;
    uint8_t               	abr_components_bitmask = 0;
    XULONG 			video_stream_id = 0;
    XULONG 			audio_stream_id = 0;
    XULONG 			subtitles_stream_id = 0;
    uint32_t                    bitrate = 0;

    MS_ASSERT( (action_id == (uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_UPDATE_SELECTION) ||
	       (action_id == (uint32_t)E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_ACT_UPDATE_SELECTION));
    MS_ASSERT(is_do);

    memset(&out_params, 0, sizeof(out_params));

    if (!is_do)
    {
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
	event.u.undone_event.result = MS_STATUS_ERROR;
	ActionFsm(&event);
    }
    else
    {
	XDEBUG_WARN1_1("Params are %d", m_params.params_bit_mask);

	if ( (m_params.params_bit_mask & E_ITEM_PARAM_TYPE_VIDEO_ADDED) &&
	     (m_params.is_video_added == XTRUE) &&
	     (m_params.params_bit_mask & E_ITEM_PARAM_TYPE_VIDEO_PID))
	{
	    abr_components_bitmask |= NON_TS_ABR_COMPONENT_TYPE_VIDEO;
	    video_stream_id = m_params.video_pid;
	}

	if ( (m_params.params_bit_mask & E_ITEM_PARAM_TYPE_AUDIO_ADDED) &&
	     (m_params.is_audio_added == XTRUE) &&
	     (m_params.params_bit_mask & E_ITEM_PARAM_TYPE_AUDIO_PID))
	{
	    abr_components_bitmask |= NON_TS_ABR_COMPONENT_TYPE_AUDIO;
	    audio_stream_id = m_params.audio_pid;
	}


	if (m_params.params_bit_mask & E_ITEM_PARAMS_TYPE_UC_PARAM_GROUP)
	{
	    XDEBUG_WARN1_1("Params are inside uc_param_group, inner bitmask is:", m_params.uc_params.uc_params_bitmask);

	    if ( (m_params.uc_params.uc_params_bitmask & E_UC_PARAM_TYPE_SUBS_ADDED) &&
		 (m_params.uc_params.is_subs_added == XTRUE) &&
		 (m_params.uc_params.uc_params_bitmask & E_UC_PARAM_TYPE_SUBS_PID))
	    {
		abr_components_bitmask |= NON_TS_ABR_COMPONENT_TYPE_SUBTITLES;
		subtitles_stream_id = m_params.uc_params.subs_pid;
	    }
	    if (m_params.uc_params.uc_params_bitmask & E_UC_PARAM_TYPE_BITRATE)
	    {
		XDEBUG_WARN1_1("bitrate flag on, m_params.uc_params.bitrate=%d", m_params.uc_params.bitrate);

		bitrate = m_params.uc_params.bitrate;
		m_p_abrsrc->UpdateBitrate(bitrate);
	    }
	}

	m_p_abrsrc->UpdateNonTsComponentSelection(abr_components_bitmask,
						  video_stream_id,
						  audio_stream_id,
						  subtitles_stream_id,
						  SmootStreamingComponnetSelectionDoneCallback);
    }
    return;
}

void ITEM::SmootStreamingComponnetSelectionDoneCallback(ITEM            *p_item,
                                                        MS_STATUS        ms_status)
{

    ITEM_ACTION_FSM_EVENT       event;
    ITEM_PARAMS                 out_params;

    memset(&out_params, 0, sizeof(out_params));

    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
    event.u.done_event.result = ms_status;
    event.u.done_event.p_out_params = &out_params;
    p_item->ActionFsm(&event);
}



/*---------------------------------------------------------------------------*/
void ITEM::PrepareDrmAbrActionHandler(
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
/*!<
  \Description: Handles a prepare DRM action for the OTT adaptive bitrate live connection type
  \Parameters:
  \- p_this : Pointer to this item.
  \- action_id : ID of the action - must be E_ITEM_LOCAL_PB_ACT_PREPARE_DRM
  \- is_do : Weather to do or undo this action
  \*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC_INFO("PrepareDrmAbrActionHandler");

    MS_ASSERT((action_id == (uint32_t)E_ITEM_ABR_LIVE_ACT_PREPARE_DRM) || (action_id == (uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_PREPARE_DRM));

    DRM_CLIENT::DRM_IDENTIFIER license_identifier;
    ITEM_VARIABLE item_var;

#if defined(MS_ENABLE_DRM_WITH_CRYPTO_DMA) ||defined(DRM_MS_PLAYREADY)
    GetVariable(E_ITEM_VAR_TYPE_DRM_IDENTIFIER, &item_var);
#endif

    license_identifier.license_identifier      = item_var.u.drm_identifier.license_identifier;
    license_identifier.license_identifier_len  = item_var.u.drm_identifier.license_identifier_len;

    m_p_abrsrc->PrepareDrm(is_do, license_identifier);

}

void ITEM::DrmPreparedForAbr(MS_STATUS ms_status, XBOOL is_do)
{
    ITEM_ACTION_FSM_EVENT event;
    ITEM_PARAMS           out_params;

    memset(&out_params, 0, sizeof(out_params));

    if (!is_do)
    {
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
	event.u.undone_event.result = ms_status;
	ActionFsm(&event);
    }
    else
    {

	event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	event.u.done_event.result = ms_status;
	event.u.done_event.p_out_params = &out_params;
	ActionFsm(&event);
    }
}

#endif /* ENABLE_ABR*/

#if defined ENABLE_PVR||defined ENABLE_ABR
/**
 * @brief Callback from the transition contorller when set position is done
 *
 * @param p_this Pointer to this item
 * @param position_milli The new position
 * @param ms_status The result of the set position operation
 *
 */
void ITEM::SetPositionDoneCallback(_in_ XI64    	 position_milli,
				     _in_ MS_STATUS 	 ms_status)
{
    ITEM_ACTION_FSM_EVENT event;
    ITEM_PARAMS out_params;

    /* build the out params */
    memset(&out_params, 0, sizeof(ITEM_PARAMS));
    out_params.params_bit_mask = (uint32_t)E_ITEM_PARAM_TYPE_POSITION;
    out_params.pos.time_pos = position_milli;
    out_params.pos.type = MS_POSITION_TYPE_BY_TIME;

    /* fire the actino done event */
    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
    event.u.done_event.result = ms_status;
    event.u.done_event.p_out_params = &out_params;
    ActionFsm(&event);
}
#endif /* ENABLE_PVR */


/*---------------------------------------------------------------------------*/
void ITEM::VodSetPositionActionHandler(
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
/*!<
  \Description: Handles a set position action for client vod item.
  \Parameters:
  \- p_this : Pointer to this item.
  \- action_id : ID of the action - must be E_ITEM_CLIENT_VOD_ACT_SET_POSITION
  \- is_do : Weather to do or undo this action - must be true.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("VodSetPositionActionHandler");

    ITEM_ACTION_FSM_EVENT event;
#ifdef ENABLE_NETWORK_CLIENT
    ITEM_PARAMS out_params;
#endif

    MS_ASSERT(action_id == (uint32_t)E_ITEM_CLIENT_VOD_ACT_SET_POSITION);
    MS_ASSERT(is_do);

    if (!is_do)
    {
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
	event.u.undone_event.result = MS_STATUS_ERROR;
	ActionFsm(&event);
    }
    else
    {
#ifdef ENABLE_NETWORK_CLIENT
	/*
	  if we are ready to play or later in the xcon life cycle -
	  make a position transition
	*/
	if (m_xcon_state_bit_map &
	    (uint32_t)E_ITEM_CLIENT_VOD_STATE_DEVS_PREPARED)
	{
	    MS_ASSERT(
		m_params.params_bit_mask &
		E_ITEM_PARAM_TYPE_POSITION);

	    /*
	       if we are after buffering, do not translate the
	       given position to absolute position. The reason is the scenario:
	       - set position to 0 from start / end.
	       - start running, the position changes, but the position params in
	       item don't change!!!
	       - set position from current, will refer to the last position that was
	       set by the user and not to the last position that was played!!
	    */
	    m_position_time64 = m_params.pos.time_pos;
	    m_position_ref_point = m_params.pos.from_where;

	    /* ask transition controller to set the speed */
	    m_p_vod_security->SetPosition(m_position_tim64,
					  m_position_ref_point);
	}
	else /* otherwise just remember the requested speed */
	{
	    /*
	       params were stored - position will change during prepare -
	       return action done
	    */

	    /* set item position data */
	    SetItemAbsolutePosition();

	    /* build the out params */
	    memset(&out_params, 0, sizeof(ITEM_PARAMS));
	    out_params.params_bit_mask =
		(uint32_t)E_ITEM_PARAM_TYPE_POSITION;
	    out_params.pos.time_pos = m_position_time64;
	    out_params.pos.from_where = m_position_ref_point;
	    out_params.pos.type = MS_POSITION_TYPE_BY_TIME;
	    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	    event.u.done_event.result = MS_STATUS_OK;
	    event.u.done_event.p_out_params = &out_params;
	    ActionFsm(&event);
	}
#else /* non client build */
	MS_ASSERT_ZERO("Not supported in non-client build");

	/* fire the actino done event */
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	event.u.done_event.result = MS_STATUS_ERROR;
	event.u.done_event.p_out_params = NULL;
	ActionFsm(&event);
#endif
    }
}

#ifdef MS_ENABLE_PLAY_FROM_NON_TS

void ITEM::UserContentSetSpeedActionHandler(
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
{
    XDEBUG_DEFINE_FUNC_INFO("UserContentSetSpeedActionHandler");

    ITEM_ACTION_FSM_EVENT event;
    ITEM_PARAMS out_params;
    XBOOL has_video = XFALSE;

    MS_ASSERT(action_id == (uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_SET_SPEED);
    MS_ASSERT(is_do);
    MS_ASSERT((m_params.params_bit_mask & E_ITEM_PARAM_TYPE_SPEED) != 0);

    if ( (m_params.params_bit_mask & E_ITEM_PARAM_TYPE_VIDEO_ADDED) &&
	 (m_params.is_video_added))
    {
	has_video = XTRUE;
    }

    if ((m_xcon_state_bit_map & (uint32_t)E_ITEM_USER_CONTENT_PB_STATE_PLAYING))
    {
        /* we don't allow TM if there is no video*/
	if ((has_video) || (m_params.speed == 0) || (m_params.speed == 1000))
	{
	    m_user_content_transition_controller->SetSpeed(m_params.speed,
							   SetSpeedDoneCallback);
	}
	else
	{
	    XDEBUG_ERR1_0("there was a call to set speed different from 0 or 1000"
                           "in a connection without video. speed not set and error returned");

	    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	    event.u.done_event.result = MS_STATUS_ERROR;
	    event.u.done_event.p_out_params = NULL;
	    ActionFsm(&event);
	}
    }
    else
    {
	/*
	   params were stored - speed will change during prepare -
	   return action done
	*/
	memset(&out_params, 0, sizeof(ITEM_PARAMS));
	out_params.params_bit_mask = (uint32_t)E_ITEM_PARAM_TYPE_SPEED;
	out_params.speed = m_params.speed;

	event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	event.u.done_event.result = MS_STATUS_OK;
	event.u.done_event.p_out_params = &out_params;
	ActionFsm(&event);
    }
}



void ITEM::HandleUserContentGetStreamComponents(
    JOB_OPERATION operation)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleUserContentGetStreamComponents");

    MS_STATUS                 ms_status;
    MS_ASSERT(E_JOB_OPERATION_DO==operation);

    ms_status = ((UC_PARSER_FILTER*)m_p_source_filter)->GetComponents(
	&m_params.uc_params.p_user_content_components);

    MS_ASSERT(ms_status == MS_STATUS_OK);

    m_params.params_bit_mask |= (uint32_t)E_ITEM_PARAMS_TYPE_UC_PARAM_GROUP;
    m_params.uc_params.uc_params_bitmask |= E_UC_PARAM_TYPE_COMPONENTS;
    /* evolution coverage */
    m_out_params.params_bit_mask |= (uint32_t)E_ITEM_PARAMS_TYPE_UC_PARAM_GROUP;
    m_out_params.uc_params.uc_params_bitmask |= E_UC_PARAM_TYPE_COMPONENTS;
    m_out_params.uc_params.p_user_content_components = m_params.uc_params.p_user_content_components;

    ms_status = ((UC_PARSER_FILTER*)m_p_source_filter)->GetStreamTMCaps(
	&m_params.uc_params.stream_tm_capabilites);

    MS_ASSERT(ms_status == MS_STATUS_OK);

    m_params.uc_params.uc_params_bitmask |= E_UC_PARAM_TYPE_STREAM_TM_CAPS;
    m_out_params.uc_params.uc_params_bitmask |= E_UC_PARAM_TYPE_STREAM_TM_CAPS;
    m_out_params.uc_params.stream_tm_capabilites = m_params.uc_params.stream_tm_capabilites;
    JobDone(MS_JOB_ID_USER_CONTENT_GET_STREAM_COMPONENTS,MS_STATUS_OK);
}

void ITEM::HandleUserContentPrepareVideoBuffer(JOB_OPERATION   operation)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleUserContentPrepareVideoBuffer");

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    m_p_vid_buffer_pump->PrepareVideoBuffer();
	    JobDone(MS_JOB_ID_USER_CONTENT_PREPARE_VIDEO_BUFFER,
			 MS_STATUS_OK);
	    break;

	case E_JOB_OPERATION_UNDO:
	    m_p_vid_buffer_pump->FreeVideoBuffer();
	    JobUndone(MS_JOB_ID_USER_CONTENT_PREPARE_VIDEO_BUFFER);
	    break;

	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}


void ITEM::HandleUserContentPrepareAudioBuffer(JOB_OPERATION   operation)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleUserContentPrepareAudioBuffer");

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    m_p_aud_buffer_pump->PrepareAudioBuffer();
	    JobDone(MS_JOB_ID_USER_CONTENT_PREPARE_AUDIO_BUFFER,
			 MS_STATUS_OK);
	    break;

	case E_JOB_OPERATION_UNDO:
	    m_p_aud_buffer_pump->FreeAudioBuffer();
	    JobUndone(MS_JOB_ID_USER_CONTENT_PREPARE_AUDIO_BUFFER);
	    break;

	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}


void ITEM::HandleUserContentPrepareSubtitlesBuffer(
    JOB_OPERATION   operation)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleUserContentPrepareSubtitlesBuffer");

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    m_p_sub_buffer_pump->PrepareSubtitlesBuffer();
	    JobDone(
			 MS_JOB_ID_USER_CONTENT_PREPARE_SUBTITLES_BUFFER,
			 MS_STATUS_OK);
	    break;

	case E_JOB_OPERATION_UNDO:
	    m_p_sub_buffer_pump->FreeSubtitlesBuffer();
	    JobUndone(MS_JOB_ID_USER_CONTENT_PREPARE_SUBTITLES_BUFFER);
	    break;

	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

#endif /* MS_ENABLE_PLAY_FROM_NON_TS */

#ifdef ENABLE_PVR
/*---------------------------------------------------------------------------*/
MS_STATUS ITEM::SetItemAbsolutePosition()
/*!<
  \Description: Calculate and get the absolute position from EOF or BOF
  \Parameters:
  \- p_this : Pointer to this item.
  \- p_position: out. return the absolute position in milli.
  \- p_from_where: out. returns the ref point - must be BOF or EOF.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SetItemAbsolutePosition");
    MS_STATUS ms_status = MS_STATUS_ERROR;

    if(m_params.params_bit_mask & ((uint32_t)E_ITEM_PARAM_TYPE_POSITION))
    {
	MS_XERR_AB(m_params.pos.type == MS_POSITION_TYPE_BY_TIME);

	switch(m_params.pos.from_where)
	{
	    case MS_REF_POINT_START:
	    case MS_REF_POINT_END:
		/* if requested position by the user is already set from absolute point
		   (begin or end), just save the same as given */
		m_position_time64 = m_params.pos.time_pos;
		m_position_ref_point = m_params.pos.from_where;
		break;

	    case MS_REF_POINT_CURRENT:
		/* first position must be related to an absolute ref point (start or end).
		   we cannot support set position refers to current point without an absolute
		   position first */
		if ((m_position_ref_point != MS_REF_POINT_START) &&
		    (m_position_ref_point != MS_REF_POINT_END))
		{
		    MS_ASSERT_ZERO("illegal initial ref point");
		    XERR_RAISE(ms_status, MS_STATUS_ERROR);
		}

		/*
		   KTAL:
		   could be that when adding the new position to the
		   existing one, we already reached BOF / EOF.
		   When we start buffering, the transition controller should
		   immediatelly raise EOF/BOF.
		*/
		XDEBUG_TRACE1_4("current position=[%ld, %lu], added position=[%ld, %lu].",
				MSUTILS::XI64Hi(&m_position_time64),
				MSUTILS::XI64Low(&m_position_time64),
				MSUTILS::XI64Hi(&m_params.pos.time_pos),
				MSUTILS::XI64Low(&m_params.pos.time_pos));
		XI64Add(&m_position_time64,
			&m_position_time64,
			&m_params.pos.time_pos);
		break;

	    case MS_REF_POINT_CURRENT_INJECTION:
		/* CURRENT_INJECTION cannot be converted to absolute position,
		   since we did not take the injection position yet. */
		MS_ASSERT_ZERO("Souldn't get here - not implemented!");
		XERR_RAISE(ms_status, MS_STATUS_ERROR);
		break;

	    case MS_REF_POINT_LAST:
	    case MS_REF_POINT_INVALID:
		MS_ASSERT_ZERO("Illegal ref point param");
		XERR_RAISE(ms_status, MS_STATUS_ERROR);
		break;
	} /* switch */

	ms_status = MS_STATUS_OK;
    }
    else /* position wasn't set by the user yet. put default values */
    {
	XDEBUG_WARN1_4("Position wasn't set yet. Item params is_position_set=%s, "
		       "ref_point=%d, position=[%ld, %lu].",
		       XBOOL_TO_STRING(
			   (XBOOLIFY(m_params.params_bit_mask &
				     ((uint32_t)E_ITEM_PARAM_TYPE_POSITION)))),
		       m_params.pos.from_where,
		       MSUTILS::XI64Hi(&m_params.pos.time_pos),
		       MSUTILS::XI64Low(&m_params.pos.time_pos));

	MS_ASSERT_ZERO("Position flags are not set in params bitmask!");
    }

    XDEBUG_TRACE1_3("Item new position: ref point=%d, position=[%ld, %lu].",
		    m_position_ref_point,
		    MSUTILS::XI64Hi(&m_position_time64),
		    MSUTILS::XI64Low(&m_position_time64));

XDEBUG_EXIT_POINT:
    return ms_status;
}
#endif /* ENABLE_PVR */

/*---------------------------------------------------------------------------*/
void ITEM::GetSpeedPositionActionHandler(
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
/*!<
  \Description: Handles a get speed and position action
  \Parameters:
  \- p_this : Pointer to this item.
  \- action_id : ID of the action - must be E_ITEM_LOCAL_PB_ACT_GET_SPEED_POSITION
  \- is_do : Weather to do or undo this action - must be true.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GetSpeedPositionActionHandler");

    ITEM_ACTION_FSM_EVENT event;
#ifdef ENABLE_PVR
    ITEM_PARAMS out_params;
#endif

    MS_ASSERT((action_id ==(uint32_t) E_ITEM_LOCAL_PB_ACT_GET_SPEED_POSITION) ||
	      (action_id == (uint32_t)E_ITEM_PB_TO_NET_ACT_GET_SPEED_POSITION) ||
	      (action_id == (uint32_t)E_ITEM_PB_CA_TO_NET_ACT_GET_SPEED_POSITION) ||
	      (action_id == (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_GET_SPEED_POSITION) ||
	      (action_id ==(uint32_t) E_ITEM_LOCAL_PB_ACT_GET_SPEED_POSITION_NOT_PLAYING) ||
	      (action_id ==(uint32_t) E_ITEM_CLIENT_IMPORT_ACT_GET_SPEED_POSITION));

    MS_ASSERT(is_do);

    if (!is_do)
    {
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
	event.u.undone_event.result = MS_STATUS_ERROR;
	ActionFsm(&event);
    }
    else
    {
#ifdef ENABLE_PVR
	/*
	  if we are ready to play or later in the xcon life cycle -
	  Ask the transition controller for the current speed and position.
	*/
	if ((((m_xcon_type == MS_XCON_TYPE_LOCAL_PLAYBACK)) &&
	     (m_xcon_state_bit_map & (uint32_t)E_ITEM_LOCAL_PB_STATE_PLAYING)) || /* playing in local playback or */
	    ((m_xcon_type == MS_XCON_TYPE_PLAYBACK_TO_NETWORK) &&
	     (m_xcon_state_bit_map & (uint32_t)E_ITEM_PB_TO_NET_STATE_PLAYING) &&
	     (m_command_connection_is_yet_to_be_received == XFALSE)) || /* playing in playback to net */
            ((m_xcon_type == MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK) &&
	     (m_xcon_state_bit_map & (uint32_t)E_ITEM_PB_CA_TO_NET_STATE_PLAYING) &&
	     (m_command_connection_is_yet_to_be_received == XFALSE)) || /* playing in ca playback to net */
            ((m_xcon_type == MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET) &&
	     (m_xcon_state_bit_map & (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_STATE_PLAYING)) || /* playing in transcoding */
	    ((m_xcon_type == MS_XCON_TYPE_CLIENT_IMPORT) &&
	     (m_xcon_state_bit_map &(uint32_t)E_ITEM_CLIENT_IMPORT_STATE_PLAYING))) /* playing in client import */
	{
	    /* ask transitiong controller to get the position */
	    if (m_is_horizontal_client)
	    {
#ifdef ENABLE_STREAM_TO_NETWORK
		m_gw_to_horizon_transition_controller.GetPosition(GetPositionDoneCallback);
#endif /* ENABLE_STREAM_TO_NETWORK */
	    }
	    else
	    {
		m_p_transition_controller->GetPosition(GetPositionDoneCallback);
	    }
	}
	else /* otherwise return initial speed and position */
	{
	    if ( ((uint32_t) E_ITEM_LOCAL_PB_ACT_GET_SPEED_POSITION_NOT_PLAYING) == action_id)
	    {
		m_p_transition_controller->GetPosition(GetPositionDoneCallback);
	    }
	    else
	    {
	    /* build the out params */
	    XDEBUG_TRACE1_0("Quering the position is impossible in the current state. returning last saved pos");
	    memset(&out_params, 0, sizeof(ITEM_PARAMS));
	    out_params.params_bit_mask =
		(uint32_t)E_ITEM_PARAM_TYPE_POSITION |
		(uint32_t)E_ITEM_PARAM_TYPE_SPEED;
	    out_params.speed = m_params.speed;
	    out_params.pos.time_pos = m_position_time64;
	    out_params.pos.from_where = m_position_ref_point;
	    out_params.pos.type = MS_POSITION_TYPE_BY_TIME;

	    /* fire the action done event */
	    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	    event.u.done_event.result = MS_STATUS_OK;
	    event.u.done_event.p_out_params = &out_params;
	    ActionFsm(&event);
	}
	}

#else
	MS_ASSERT_ZERO("Not supported in non-pvr build");

	/* fire the actino done event */
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	event.u.done_event.result = MS_STATUS_ERROR;
	event.u.done_event.p_out_params = NULL;
	ActionFsm(&event);
#endif
    }
}

#ifdef ENABLE_ABR
/*---------------------------------------------------------------------------*/
void ITEM::GetPositionAbrActionHandler(
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
{
    XDEBUG_DEFINE_FUNC_INFO("GetPositionAbrActionHandler");

    ITEM_ACTION_FSM_EVENT event;

    MS_ASSERT((action_id == (uint32_t)E_ITEM_ABR_LIVE_ACT_GET_POSITION)  || (action_id ==(uint32_t)E_ITEM_SMOOTH_STREAMING_VOD_ACT_GET_POSITION));
    MS_ASSERT(is_do);

    if (!is_do)
    {
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
	event.u.undone_event.result = MS_STATUS_ERROR;
	ActionFsm(&event);
    }
    else
    {
	m_p_abrsrc->GetPosition(GetPositionDoneCallback);
    }
}

/*---------------------------------------------------------------------------*/
void ITEM::GetDurationAbrActionHandler(
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
{
    XDEBUG_DEFINE_FUNC_INFO("GetDurationAbrActionHandler");

    ITEM_ACTION_FSM_EVENT event;
    XULONG abr_asset_duration = 0;

    MS_ASSERT((action_id ==(uint32_t) E_ITEM_ABR_LIVE_ACT_GET_DURATION) || (action_id ==(uint32_t) E_ITEM_SMOOTH_STREAMING_VOD_ACT_GET_DURATION));
    MS_ASSERT(is_do);

    if (!is_do)
    {
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
	event.u.undone_event.result = MS_STATUS_ERROR;
	ActionFsm(&event);
    }
    else
    {
	m_p_abrsrc->GetAssetDuration(&abr_asset_duration);
	XDEBUG_TRACE1_1("abr asset duration got from abrsrc is %lu", abr_asset_duration);

	NotifyDuration(abr_asset_duration);
    }
    return;
}

/*---------------------------------------------------------------------------*/
void ITEM::GetSpeedAbrActionHandler(
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
{
    XDEBUG_DEFINE_FUNC_INFO("GetSpeedAbrActionHandler");

    ITEM_ACTION_FSM_EVENT event;
    ITEM_PARAMS out_params;


    MS_ASSERT(action_id ==(uint32_t) E_ITEM_ABR_LIVE_ACT_GET_SPEED);
    MS_ASSERT(is_do);

    if (!is_do)
    {
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
	event.u.undone_event.result = MS_STATUS_ERROR;
	ActionFsm(&event);
    }
    else
    {

	/* build the out params */
	memset(&out_params, 0, sizeof(ITEM_PARAMS));
	out_params.params_bit_mask =
	    (uint32_t)E_ITEM_PARAM_TYPE_POSITION |
	    (uint32_t)E_ITEM_PARAM_TYPE_SPEED;
	out_params.speed = m_params.speed;
	out_params.pos.time_pos = m_position_time64;
	out_params.pos.from_where = m_position_ref_point;
	out_params.pos.type = MS_POSITION_TYPE_BY_TIME;

	/* fire the action done event */
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	event.u.done_event.result = MS_STATUS_OK;
	event.u.done_event.p_out_params = &out_params;
	ActionFsm(&event);
    }
}
#endif

#ifdef MS_ENABLE_PLAY_FROM_NON_TS
/*---------------------------------------------------------------------------*/
void ITEM::GetUserContentPositionActionHandler(
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
/*!<
  \Description: Handles a get speed and position action
  \Parameters:
  \- p_this : Pointer to this item.
  \- action_id : ID of the action - must be E_ITEM_LOCAL_PB_ACT_GET_SPEED_POSITION
  \- is_do : Weather to do or undo this action - must be true.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GetUserContentPositionActionHandler");

    ITEM_ACTION_FSM_EVENT event;
#ifdef ENABLE_PVR
    ITEM_PARAMS out_params;
#endif

    MS_ASSERT(action_id ==(uint32_t) E_ITEM_PLAY_USER_CONTENT_ACT_GET_POSITION);
    MS_ASSERT(is_do);

    if (!is_do)
    {
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
	event.u.undone_event.result = MS_STATUS_ERROR;
	ActionFsm(&event);
    }
    else
    {
#ifdef ENABLE_PVR
	/*
	  if we are ready to play or later in the xcon life cycle -
	  Ask the transition controller for the current speed and position.
	*/
	if (m_xcon_state_bit_map &
	    (uint32_t)E_ITEM_USER_CONTENT_PB_STATE_PLAYING)
	{
	    /* ask transitiong controller to get the position */
	    m_user_content_transition_controller->GetPosition(GetPositionDoneCallback);

	}
	else /* otherwise return initial speed and position */
	{
	    /* build the out params */
	    memset(&out_params, 0, sizeof(ITEM_PARAMS));
	    out_params.params_bit_mask =
		(uint32_t)E_ITEM_PARAM_TYPE_POSITION |
		(uint32_t)E_ITEM_PARAM_TYPE_SPEED;
	    out_params.speed = m_params.speed;
	    out_params.pos.time_pos = m_position_time64;
	    out_params.pos.from_where = m_position_ref_point;
	    out_params.pos.type = MS_POSITION_TYPE_BY_TIME;

	    /* fire the action done event */
	    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	    event.u.done_event.result = MS_STATUS_OK;
	    event.u.done_event.p_out_params = &out_params;
	    ActionFsm(&event);
	}

#else
	MS_ASSERT_ZERO("Not supported in non-pvr build");

	/* fire the actino done event */
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	event.u.done_event.result = MS_STATUS_ERROR;
	event.u.done_event.p_out_params = NULL;
	ActionFsm(&event);
#endif
    }
}

void ITEM::GetUserContentDurationActionHandler(
    _in_ ITEM      *p_this,
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
/*!<
  \Description: Handles a get speed and position action
  \Parameters:
  \- p_this : Pointer to this item.
  \- action_id : ID of the action - must be E_ITEM_LOCAL_PB_ACT_GET_SPEED_POSITION
  \- is_do : Weather to do or undo this action - must be true.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetUserContentDurationActionHandler");

    MS_ASSERT(action_id ==(uint32_t) E_ITEM_PLAY_USER_CONTENT_ACT_GET_DURATION);
    MS_ASSERT(is_do);

	XDEBUG_TRACE1_1("MS is about to notify UC duration %d",
			p_this->m_params.uc_params.duration);

	/* duration is set and updated per user stream selection */
	p_this->NotifyDuration(p_this->m_params.uc_params.duration);
}


void ITEM::UserContentUpdateSelection(
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
{
    ITEM_ACTION_FSM_EVENT event;
    AVCU_API_STREAM_ID  video_stream_id = AVCU_API_STREAM_ID_ILLEGAL;
    AVCU_API_STREAM_ID  audio_stream_id = AVCU_API_STREAM_ID_ILLEGAL;
    AVCU_API_STREAM_ID  subs_stream_id  = AVCU_API_STREAM_ID_ILLEGAL;
    int32_t             audio_offset = 0;
    int32_t             subs_offset = 0;


    if ( (m_params.params_bit_mask & E_ITEM_PARAM_TYPE_VIDEO_ADDED) &&
	 (m_params.is_video_added) &&
	 (m_params.params_bit_mask & E_ITEM_PARAM_TYPE_VIDEO_PID))
    {
	video_stream_id = m_params.video_pid;
    }

    if ( (m_params.params_bit_mask & E_ITEM_PARAM_TYPE_AUDIO_ADDED) &&
	 (m_params.is_audio_added) &&
	 (m_params.params_bit_mask & E_ITEM_PARAM_TYPE_AUDIO_PID))
    {
	audio_stream_id = m_params.audio_pid;
    }

    if (m_params.params_bit_mask & E_ITEM_PARAMS_TYPE_UC_PARAM_GROUP)
    {
	if ( (m_params.uc_params.uc_params_bitmask & E_UC_PARAM_TYPE_SUBS_ADDED) &&
	     (m_params.uc_params.is_subs_added) &&
	     (m_params.uc_params.uc_params_bitmask & E_UC_PARAM_TYPE_SUBS_PID))
    {
	    subs_stream_id = m_params.uc_params.subs_pid;
    }

	if (m_params.uc_params.uc_params_bitmask & E_UC_PARAM_TYPE_SUBS_OFFSET)
    {
	    subs_offset = m_params.uc_params.subs_offset;
    }

	if (m_params.uc_params.uc_params_bitmask & E_UC_PARAM_TYPE_AUDIO_OFFSET)
    {
	    audio_offset = m_params.uc_params.audio_offset;
	}
    }

    ((UC_PARSER_FILTER*)m_p_source_filter)->SetStreamSelection(video_stream_id,
							       audio_stream_id,
							       subs_stream_id,
							       audio_offset,
							       subs_offset);


    /* fire the action done event */
    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
    event.u.done_event.result = MS_STATUS_OK;
    event.u.done_event.p_out_params = 0;
    ActionFsm(&event);

}

#endif /* MS_ENABLE_PLAY_FROM_NON_TS */

/*---------------------------------------------------------------------------*/

#if defined ENABLE_PVR || defined ENABLE_STREAM_FROM_NETWORK||defined ENABLE_ABR
/**
 * @brief Callback from the transition controller when get position is done
 *
 * @param p_this Pointer to this item
 * @param position_milli The current position
 * @param ms_status determines if the get position was successful or not/
 *
 */
void ITEM::GetPositionDoneCallback(_in_ XI64        	 position_milli,
				     _in_ MS_STATUS   	 ms_status)
{
    ITEM_ACTION_FSM_EVENT event;
    ITEM_PARAMS out_params;

    /* build the out params */
    memset(&out_params, 0, sizeof(ITEM_PARAMS));

    out_params.params_bit_mask =
	(uint32_t)E_ITEM_PARAM_TYPE_POSITION | (uint32_t)E_ITEM_PARAM_TYPE_SPEED;
    out_params.speed = m_params.speed;
    out_params.pos.time_pos = position_milli;
    out_params.pos.type = MS_POSITION_TYPE_BY_TIME;

    /* fire the actino done event */
    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
    event.u.done_event.result = ms_status;
    event.u.done_event.p_out_params = &out_params;
    ActionFsm(&event);
}
#endif /* ENABLE_PVR */

/*---------------------------------------------------------------------------*/
void ITEM::VodGetSpeedPositionActionHandler(
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
/*!<
  \Description: Handles a get speed and position action in a CLIENT VOD connection
  \Parameters:
  \- p_this : Pointer to this item.
  \- action_id : ID of the action - must be E_ITEM_LOCAL_PB_ACT_GET_SPEED_POSITION
  \- is_do : Weather to do or undo this action - must be true.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("VodGetSpeedPositionActionHandler");

    ITEM_ACTION_FSM_EVENT event;
    ITEM_PARAMS out_params;


    MS_ASSERT(action_id ==(uint32_t)E_ITEM_CLIENT_VOD_ACT_GET_SPEED_POSITION);
    MS_ASSERT(is_do);

    if (!is_do)
    {
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
	event.u.undone_event.result = MS_STATUS_ERROR;
	ActionFsm(&event);
    }
    else
    {
	/*
	  if we are ready to play or later in the xcon life cycle -
	  Ask the transition controller for the current speed and position.
	*/
	if (m_xcon_state_bit_map &
	    (uint32_t)E_ITEM_CLIENT_VOD_STATE_DEVS_PREPARED)
	{
	    /* VOD: Moved to grtaphs in new IPVoD branch */
	}
	else /* otherwise return initial speed and position */
	{
	    /* build the out params */
	    memset(&out_params, 0, sizeof(ITEM_PARAMS));
	    out_params.params_bit_mask =
		(uint32_t)E_ITEM_PARAM_TYPE_POSITION |
		(uint32_t)E_ITEM_PARAM_TYPE_SPEED;
	    out_params.speed = m_params.speed;
	    out_params.pos.time_pos = m_position_time64;
	    out_params.pos.from_where = m_position_ref_point;
	    out_params.pos.type = MS_POSITION_TYPE_BY_TIME;

	    /* fire the action done event */
	    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	    event.u.done_event.result = MS_STATUS_OK;
	    event.u.done_event.p_out_params = &out_params;
	    ActionFsm(&event);
	}
    }
}

/*---------------------------------------------------------------------------*/
void ITEM::GetInfoActionHandler(
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
/*!<
  \Description: Handles a get item info action which can be called in playback
  \Parameters:
  \- p_this : Pointer to this item.
  \- action_id : ID of the action - must be E_ITEM_LOCAL_PB_ACT_GET_INFO
  \- is_do : Weather to do or undo this action - must be true.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GetInfoActionHandler");

    ITEM_ACTION_FSM_EVENT event;

    MS_ASSERT(action_id ==(uint32_t) E_ITEM_LOCAL_PB_ACT_GET_INFO);
    MS_ASSERT(is_do);

    if (!is_do)
    {
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
	event.u.undone_event.result = MS_STATUS_ERROR;
	ActionFsm(&event);
    }
    else
    {
#ifndef ENABLE_PVR
	MS_ASSERT_ZERO("Playback not possible in non-pvr build");
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	event.u.done_event.result = MS_STATUS_NOT_IMPLEMENTED;
	event.u.done_event.p_out_params = NULL; /* no need to merge params */
	ActionFsm(&event);
#else
	MS_ASSERT(m_params.params_bit_mask &
		  (uint32_t)E_ITEM_PARAM_TYPE_FILE_SOURCE);
	MDI_SERVER_GetStreamInfo(
	    GetStreamInfoCallback,
	    this,
	    (META_FILE_DIR)m_params.source.file_source.p_file_name);
#endif /* ENABLE_PVR */
    }
}


/*---------------------------------------------------------------------------*/
void ITEM::SavePmtActionHandler(
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
/*!<
  \Description: Handles a save pmt action which may occur during record.
  \Parameters:
  \- p_this : Pointer to this item.
  \- action_id : ID of the action - must be E_ITEM_LOCAL_REC_ACT_SAVE_PMT
  \- is_do : Weather to do or undo this action - must be true.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SavePmtActionHandler");

    ITEM_ACTION_FSM_EVENT event;

    MS_ASSERT(action_id == (uint32_t)E_ITEM_LOCAL_REC_ACT_SAVE_PMT);
    MS_ASSERT(is_do);

    if (!is_do)
    {
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
	event.u.undone_event.result = MS_STATUS_ERROR;
	ActionFsm(&event);
    }
    else
    {
#ifndef ENABLE_PVR
	MS_ASSERT_ZERO("PVR not enabled");
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	event.u.done_event.result = MS_STATUS_NOT_IMPLEMENTED;
	event.u.done_event.p_out_params = NULL; /* no need to merge params */
	ActionFsm(&event);
#else
	MS_ASSERT(m_params.params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_PMT);
	XDEBUG_TRACE2_2("size = %ld, data = %p\n",
			m_params.pmt.size,
			m_params.pmt.data);
	m_p_disk_dest->SavePrivateData(m_params.pmt.size,
				       m_params.pmt.data);
#endif /* ENABLE_PVR */

    }
}

/*---------------------------------------------------------------------------*/
void ITEM::AddPmtToStreamActionHandler(
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
/*!<
  \Description: Handles an adding pmt to stream action.
  \Parameters:
  \- action_id : ID of the action - must be E_ITEM_LOCAL_REC_ACT_ADD_PMT_TO_STREAM
  \- is_do : Weather to do or undo this action - must be true.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("AddPmtToStreamActionHandler");

    ITEM_ACTION_FSM_EVENT event;
    MS_STATUS ms_status;

    ms_status = MS_STATUS_OK;

    MS_ASSERT(action_id == (uint32_t)E_ITEM_LOCAL_REC_ACT_ADD_PMT_TO_STREAM);
    MS_ASSERT(is_do);

    if (!is_do)
    {
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
	event.u.undone_event.result = MS_STATUS_ERROR;
	ActionFsm(&event);
    }
    else
    {
#ifndef ENABLE_BLOBS_INJECTION
	MS_ASSERT_ZERO("featurte not enabled");
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	event.u.done_event.result = MS_STATUS_ERROR;
	event.u.done_event.p_out_params = NULL; /* no need to merge params */
	ActionFsm(&event);
#else
	XDEBUG_TRACE1_5("pmt_size=%ld, p_pmt=%p, pid=%lu, frequency=%lu, encryptioin_cb=%p",
			m_params.add_pmt.size,
			m_params.add_pmt.p_pmt,
			m_params.add_pmt.pid,
			m_params.add_pmt.frequency,
			m_params.add_pmt.pmt_encryption_func);

	ms_status = m_p_blob_injector->AddPmtToRecordedStream((char*)m_params.add_pmt.p_pmt,
							      m_params.add_pmt.size,
							      m_params.add_pmt.pid,
							      m_params.add_pmt.frequency,
							      m_params.add_pmt.pmt_encryption_func,
							      (void*)this,
							      PmtBlobReadyCallback);
	if(ms_status != MS_STATUS_OK)
	{
	    /* we're not failing the action here because a 'done CB' is anyway expected */
	    MS_ASSERT_ZERO("Failed to prepare a recording PMT blob");
	}

#endif /* ENABLE_PVR */

    }
}

/*---------------------------------------------------------------------------*/
void ITEM::HandleSystemObjectHandler(
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
/*!<
  \Description: Handles an adding pmt to stream action.
  \Parameters:
  \- action_id : ID of the action - must be E_ITEM_LOCAL_PB_ACT_HANDLE_SYSTEM_OBJECT
                 of E_ITEM_STREAM_FROM_NET_ACT_HANDLE_SYSTEM_OBJECT
  \- is_do : Weather to do or undo this action - must be true.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSystemObjectHandler");

    ITEM_ACTION_FSM_EVENT event;
    MS_STATUS ms_status;

    ms_status = MS_STATUS_OK;

    MS_ASSERT((action_id == (uint32_t)E_ITEM_LOCAL_PB_ACT_HANDLE_SYSTEM_OBJECT) ||
	      (action_id == (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_HANDLE_SYSTEM_OBJECT));
    MS_ASSERT(is_do);

    if (!is_do)
    {
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
	event.u.undone_event.result = MS_STATUS_ERROR;
	ActionFsm(&event);
    }
    else
    {
	if (m_in_drm_authorization_error == true)
	{
	    m_in_drm_authorization_error = false;

#ifdef ENABLE_PVR
	    if(action_id == (uint32_t)E_ITEM_LOCAL_PB_ACT_HANDLE_SYSTEM_OBJECT) /* GW */
	    {
		m_p_transition_controller->HandleBufferingJob(XTRUE,
							      ResumeBufferingAfterDRMAuthErrorCallback,
							      (void*)this);
	    }
#if defined ENABLE_STREAM_FROM_NETWORK
	    else if (action_id == (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_HANDLE_SYSTEM_OBJECT) /* Client */
	    {
		m_client_transition_controller.HandleBufferingJob(XTRUE,
                                                                  ResumeBufferingAfterDRMAuthErrorCallback);
	    }
#endif
	    else
	    {
		MS_ASSERT_ZERO("Wrong action_id. should not reach here.");
	    }
#else
	    MS_ASSERT_ZERO("Wrong action_id. should not reach here.");
#endif
	}
	else
	{
	    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	    event.u.done_event.result = MS_STATUS_OK;
	    event.u.done_event.p_out_params = NULL;
	    ActionFsm(&event);
	}
    }
}

/*---------------------------------------------------------------------------*/
void ITEM::PmtBlobReadyCallback(void*      user_data,
				MS_STATUS  ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("AddPMTDoneCallback");

    ITEM_ACTION_FSM_EVENT event;
    ITEM *p_this = (ITEM*)user_data;
    ITEM_PARAMS out_params;

    XDEBUG_TRACE1_0("in");

    /* once the PMT blob preparation (including encription is done,
       we can report action list done for E_ITEM_LOCAL_REC_ACT_ADD_PMT_TO_STREAM */
    memset(&out_params, 0, sizeof(ITEM_PARAMS));
    out_params.params_bit_mask = (uint32_t)E_ITEM_PARAM_TYPE_RECORDING_PMT_INFO;

    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
    event.u.done_event.result = ms_status;
    event.u.done_event.p_out_params = &out_params;
    p_this->ActionFsm(&event);

    return;
}


/*---------------------------------------------------------------------------*/
void ITEM::GetFileTransferInfoActionHandler(
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
/*!<
  \Description: Handles get item info request.
  \Parameters:
  \- p_this : Pointer to this item.
  \- action_id : ID of the action - must be
  \  E_ITEM_FILE_TRANSFER_ACT_GET_FILE_TRANSFER_INFO
  \- is_do : Weather to do or undo this action - must be true.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GetFileTransferInfoActionHandler");

    ITEM_ACTION_FSM_EVENT event;

#ifdef ENABLE_FT
    MS_STATUS             ms_status = MS_STATUS_OK;
    void                 *p_ftsrc_filter;
#endif /* ENABLE_FT */

    MS_ASSERT(action_id == (uint32_t)E_ITEM_FILE_TRANSFER_ACT_GET_FILE_TRANSFER_INFO);
    MS_ASSERT(is_do);

    if (!is_do)
    {
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
	event.u.undone_event.result = MS_STATUS_ERROR;
	ActionFsm(&event);
    }
    else
    {
#ifndef ENABLE_FT
	MS_ASSERT_ZERO("FT not enabled");
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	event.u.done_event.result = MS_STATUS_NOT_IMPLEMENTED;
	event.u.done_event.p_out_params = NULL; /* no need to merge params */
	ActionFsm(&event);

#else /* ENABLE_FT */

	/* validate that the required in params exist */
	MS_ASSERT(m_params.params_bit_mask &
		  (uint32_t)E_ITEM_PARAM_TYPE_FILE_TRANSFER_INFO);

	/* get a pointer to ftsrc filter, in order to query the required
	   info from it */
	p_ftsrc_filter = (void*)GetFilter(E_MS_FILTER_TYPE_FT_SRC);

	if (p_ftsrc_filter != NULL)
	{
	    /* Copy the requested info type from params to out params and
	       send an out_params pointer to the filter, as a buffer to
	       fill in the required info.
	       This is done in order to prevent copy of the info buffer
	       from the filter into out_params when the async call returns. */
	    m_out_params.ft_info.type = m_params.ft_info.type;

	    /* Since we have allocated the url once, we need to copy the allocated buf */
	    m_out_params.ft_info.data.http_url.url = m_params.ft_info.data.http_url.url;

	    ms_status = ((FTSRC_FILTER*)p_ftsrc_filter)->FTSRC_GetFileTransferInfo(&(m_out_params.ft_info));
	}
	else /* failed to find filter */
	{
	    MS_ASSERT_ZERO("Failed to get FTSRC filter from item");
	    ms_status = MS_STATUS_ERROR;
	}

	if (ms_status != MS_STATUS_OK)
	{
	    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	    event.u.done_event.result = ms_status;
	    event.u.done_event.p_out_params = NULL; /* no need to merge params */
	    ActionFsm(&event);
	}
#endif /* ENABLE_FT */

    }
}



/*---------------------------------------------------------------------------*/
void ITEM::SetBitRateActionHandler(
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
/*!<
  \Description: Handles a set bitrate action
  \Parameters:
  \- p_this : Pointer to this item.
  \- action_id : ID of the action - must be E_ITEM_FILE_TRANSFER_ACT_SET_BITRATE
  \- is_do : This action - must be true.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SetBitRateActionHandler");

    ITEM_ACTION_FSM_EVENT 	event;
#ifdef ENABLE_FT
    ITEM_PARAMS           	out_params;
    MS_STATUS                   ms_status;
    XULONG                	actual_bps_bitrate;

    XDEBUG_TRACE1_4("p_pull_pacer=%p interval=%lu bps_bitrate=%lu granularity=%lu",
		     m_p_pull_pacer,
		     m_params.bit_rate.sample_interval_window,
		     m_params.bit_rate.bps_bitrate,
		     m_params.bit_rate.granularity_quantum);
#endif
    MS_ASSERT(action_id == (uint32_t)E_ITEM_FILE_TRANSFER_ACT_SET_BITRATE);
    MS_ASSERT(is_do);

    if (!is_do)
    {
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
	event.u.undone_event.result = MS_STATUS_ERROR;
	ActionFsm(&event);
    }
    else
    {
	MS_ASSERT(m_params.params_bit_mask &
		  (uint32_t)E_ITEM_PARAM_TYPE_BITRATE);

#ifndef ENABLE_FT

        /* currently supported only in PDL */
	XDEBUG_TRACE3_0("unsupported");
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	event.u.done_event.result = MS_STATUS_NOT_IMPLEMENTED;
	ActionFsm(&event);

#else /* ENABLE_FT */

	/* ask PULL_PACER filter to set the bitrate */
	ms_status = m_p_pull_pacer->SetBitRate(m_params.bit_rate.sample_interval_window,
					       m_params.bit_rate.bps_bitrate,
					       m_params.bit_rate.granularity_quantum,
					  &actual_bps_bitrate);

	MS_ASSERT(ms_status == MS_STATUS_OK);

	/* build the out params */
	memset(&out_params, 0, sizeof(ITEM_PARAMS));
	out_params.params_bit_mask = (uint32_t)E_ITEM_PARAM_TYPE_BITRATE;
	out_params.bit_rate.sample_interval_window = m_params.bit_rate.sample_interval_window;
	out_params.bit_rate.bps_bitrate = actual_bps_bitrate;
	out_params.bit_rate.granularity_quantum = m_params.bit_rate.granularity_quantum;

	/* fire the actino done event */
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	event.u.done_event.result = ms_status;
	event.u.done_event.p_out_params = &out_params;
	ActionFsm(&event);
#endif
    }
}

void ITEM::GetBitRateActionHandler(
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
/*!<
  \Description: Handles a set speed action
  \Parameters:
  \- p_this : Pointer to this item.
  \- action_id : ID of the action - must be E_ITEM_LOCAL_PB_ACT_GET_SPEED
  \- is_do : Weather to do or undo this action - must be true.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GetBitRateActionHandler");

    ITEM_ACTION_FSM_EVENT 	event;
#ifdef ENABLE_FT
    ITEM_PARAMS           	out_params;
    MS_STATUS                   ms_status;
    XULONG                      actual_bps_bitrate;
#endif

    MS_ASSERT(action_id == (uint32_t)E_ITEM_FILE_TRANSFER_ACT_GET_BITRATE);
    MS_ASSERT(is_do);

    if (!is_do)
    {
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
	event.u.undone_event.result = MS_STATUS_ERROR;
	ActionFsm(&event);
    }
    else
    {

#ifndef ENABLE_FT

        /* currently supported only in PDL */
	XDEBUG_TRACE3_0("unsupported");
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	event.u.done_event.result = MS_STATUS_NOT_IMPLEMENTED;
	ActionFsm(&event);

#else /* ENABLE_FT */

	/* ask PULL_PACER filter to get the actual bitrate */
	ms_status = m_p_pull_pacer->GetBitRate(&actual_bps_bitrate);

	MS_ASSERT(ms_status == MS_STATUS_OK);

	/* build the out params */
	memset(&out_params, 0, sizeof(ITEM_PARAMS));
	out_params.params_bit_mask = (uint32_t)E_ITEM_PARAM_TYPE_BITRATE;
	out_params.bit_rate.bps_bitrate = actual_bps_bitrate ;


	/* fire the actino done event */
	event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	event.u.done_event.result = ms_status;
	event.u.done_event.p_out_params = &out_params;
	ActionFsm(&event);

#endif
    }

}

/*---------------------------------------------------------------------------*/
void ITEM::FlushAllBuffersActionHandler(
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
/*!<
  \Description: Handles buffers discard on the whole chain
  \Parameters:
  \- p_this : Pointer to this item.
  \- action_id : ID of the action - must be E_ITEM_LOCAL_PB_ACT_FLUSH_ALL_BUFFERS
  \- is_do : Weather to do or undo this action (same actions done in fact)
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("FlushAllBuffersActionHandler");
	XDEBUG_TRACE1_0("IN");

    MS_ASSERT((m_xcon_type == MS_XCON_TYPE_LOCAL_PLAYBACK));
    MS_ASSERT(!(m_xcon_state_bit_map &(uint32_t)(E_ITEM_LOCAL_PB_STATE_BUFFERING | E_ITEM_LOCAL_PB_STATE_PLAYING)));
    /* ask buffer pump to emty buffers, the rest will do alone */
    m_p_buffer_pump->EmptyBuffers(XTRUE, /* should_flush_chunk_input */
				  BufferPumpEmptyBuffersDoneCallback, /* should fire action done */
				  (void *)this);
}




/*---------------------------------------------------------------------------*/
void ITEM::FlushBuffersActionHandler(
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
{

    XDEBUG_DEFINE_FUNC_INFO("FlushBuffersActionHandler");

    XDEBUG_TRACE3_0("in");
    SetItemRunningJobs(this);

    /* a different CB function is given based on if it's do or undo */
    if (!is_do)
    {
	m_p_display_filter->FlushRateBuffers(this,
					     FlushBuffersUnDoneCallback);
    }
    else
    {
	m_p_display_filter->FlushRateBuffers(this,
					     FlushBuffersDoneCallback);
    }

    return;
}

/*---------------------------------------------------------------------------*/
/**
 * @brief callback function called once the rate buffer action handler is done
 * @pre
 *
 * @param ms_status
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ITEM::FlushBuffersDoneCallbackHandler(MS_STATUS 	 ms_status,
					   XBOOL         is_done /* false if undone*/)
{
    XDEBUG_DEFINE_FUNC_INFO("FlushBuffersDoneCallbackHandler");
    ITEM_VARIABLE item_var;

    ITEM_ACTION_FSM_EVENT event;

    XDEBUG_TRACE3_0("in");

    /* fire the actino done/undon event */
    if(is_done == XTRUE)
    {
	event.type 		    = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
	event.u.done_event.result   = ms_status;
    }
    else
    {
	event.type 		    = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
	GetVariable(E_ITEM_VAR_TYPE_AUDIO_PID, &item_var);

	if (MS_INVALID_PID == item_var.u.audio_pid.pid)
	{
	    /* it may be that if there is no audio pid, and audio decoder was closed by lower layers.
	       Trying to flush when audio decoder was stopped, returns a failure, therefore in that case,
	       where there is no audio pid, we ignore the failed flush. */
	    event.u.done_event.result 	    = MS_STATUS_OK;
	    XDEBUG_WARN1_0("Flush has failed where we have no valid audio pid - status is changed to OK, as the audio decoder might be already stopped");
	}
	else
	{
	    event.u.done_event.result 	    = ms_status;
	}
    }

    event.u.done_event.p_out_params = NULL;
    ActionFsm(&event);
}

/*---------------------------------------------------------------------------*/
void ITEM::GraphEngineJobCallbackHandler(
    uint32_t        job_id,
    JOB_OPERATION   operation)
/*!<
  \Description: Handles a request from the job engine to do or undo a job.
  The job will be either done by the item or by a registered job handler of
  one of the item's filters.
  \Parameters:
  \- job_id : id of the job to do or undo.
  \- operation : do or undo
  \- p_user_data : pointer to the item
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GraphEngineJobCallback");

    XBOOL handler_found = XFALSE;
    MS_STATUS ms_status;


    handler_found = HandleItemJob(job_id, operation);  /* TBD: consider placing this last */

    if (handler_found == XFALSE)
    {
	handler_found = HandleJobByFilterInstance(job_id, operation);
    }

    if (handler_found == XFALSE)
		{
	handler_found = HandleJobByFilterType(job_id, operation);
	}


    if (handler_found == XFALSE) /* handler not found through all methods. */
	{
#if !defined(IGNORE_MISSING_JOBS)
	    MS_ASSERT_ZERO("Job handler not found. Ignoring jobs for which "
			   "filter did not register is not yet supported");

 	ms_status = MS_STATUS_ERROR;

#else
	    XDEBUG_TRACE1_1("No filter registered for handling job:%s, "
			   "ignoring job",
			   MS_JobIDToString(job_id));

	ms_status = MS_STATUS_OK;

#endif

	    switch (operation)
	    {
		case E_JOB_OPERATION_DO:
		    GRAPH_ENGINE::JobDone(&(m_graphs[m_current_graph_index]),
					job_id,
				    ms_status);
		    break;
		case E_JOB_OPERATION_UNDO:
		    GRAPH_ENGINE::JobUndone(&(m_graphs[m_current_graph_index]),
					job_id);
		    break;
		case E_JOB_OPERATION_INVALID:
		case E_JOB_OPERATION_LAST:
		    MS_ASSERT_ZERO("Invalid operation");
		    break;

	    }
    }
}


/**
 * @brief If ths give job is handled by item, it is performed and XTRUE is returned.
 * otherwise XFALSE is returned.
 *
 * @param p_this Pointer to this item.
 * @param job_id id of the job to perform.
 * @param operation Whether to do or undo the job
 *
 * @return XTRUE if the given job_id is an item job (and therefore was handled). XFALSE otherwise.
 *
 * @temporal asynchronous, long
 */
XBOOL ITEM::HandleItemJob(
    uint32_t job_id,
    JOB_OPERATION operation)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleItemJob");
    XBOOL handled = XTRUE;
    ITEM_VARIABLE item_var;
    uint32_t video_pid = MS_INVALID_PID;
    uint32_t audio_pid = MS_INVALID_PID;

    XDEBUG_TRACE2_0("In");

    switch (job_id)
    {
	case MS_JOB_ID_START_BUFFERING:
	    HandleStartBufferingJob(operation);
	    break;
	case MS_JOB_ID_START_PUMPING:
	    HandleStartPumpingJob(operation);
	    break;
#ifdef ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK
	case MS_JOB_ID_TEMPORARILY_STOP_BUFFERING:
	    HandleTemporarilyStopBuffering(operation);
	    break;
	case MS_JOB_ID_TEMPORARILY_STOP_PUMPING:
	    HandleTemporarilyStopPumping(operation);
	    break;
	case MS_JOB_ID_SET_DECODER_SPEED_IF_NEEDED:
	    HandleSetDecoderSpeedIfNeeded(operation);
	    break;
	case MS_JOB_ID_HORIZONTAL_EMPTY_BUFFERS:
	    HandleHorizontalEmptyBuffers(operation);
	    break;
	case MS_JOB_ID_PREPARE_HORIZONTAL_PLAYBACK:
	    HandlePrepareHorizontalPlayback(operation);
	    break;
#endif /* ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK */
	case MS_JOB_ID_USER_CONTENT_START_BUFFERING_AND_PUMPING:
#ifdef MS_ENABLE_PLAY_FROM_NON_TS
	    HandleUserContentStartPumpingAndBufferingJob(operation);
#endif
	    break;
	case MS_JOB_ID_USER_CONTENT_PREPARE_VIDEO_BUFFER:
#ifdef MS_ENABLE_PLAY_FROM_NON_TS
	    HandleUserContentPrepareVideoBuffer(operation);
#endif /* MS_ENABLE_PLAY_FROM_NON_TS */
	    break;
	case MS_JOB_ID_USER_CONTENT_PREPARE_AUDIO_BUFFER:
#ifdef MS_ENABLE_PLAY_FROM_NON_TS
	    HandleUserContentPrepareAudioBuffer(operation);
#endif /* MS_ENABLE_PLAY_FROM_NON_TS */
	    break;
	case MS_JOB_ID_USER_CONTENT_PREPARE_SUBTITLES_BUFFER:
#ifdef MS_ENABLE_PLAY_FROM_NON_TS
	    HandleUserContentPrepareSubtitlesBuffer(operation);
#endif /* MS_ENABLE_PLAY_FROM_NON_TS */
	    break;
	case MS_JOB_ID_USER_CONTENT_GET_STREAM_COMPONENTS:
#ifdef MS_ENABLE_PLAY_FROM_NON_TS
	    HandleUserContentGetStreamComponents(operation);
#endif /* MS_ENABLE_PLAY_FROM_NON_TS */
	    break;
#ifdef ENABLE_PVR
	case MS_JOB_ID_CONFIGURE_INITIAL_POSITIONING:

	    HandleConfigureInitialPositioningJob(operation);
	    break;
	case MS_JOB_ID_PROCESS_HTTP_GET_REQUEST:

	    HandleProcessHttpGetRequestJob(operation);
	    break;
        case MS_JOB_ID_CONFIGURE_TPID_MONITOR:
            HandleConfigureTpidMonitorJob(operation);
            break;
	case MS_JOB_ID_OPEN_METADATA:
	    HandleOpenMDIPlaybackSessionJob(operation);
	    break;
	case MS_JOB_ID_OPEN_METADATA_FOR_RECORD:
	    HandleOpenMetadata4RecordJob(operation);
	    break;
	case MS_JOB_ID_SET_MDI_INITIAL_PLAYBACK_TIME:
	    HandleSetMDIInitialPlaybackTimeJob(operation);
	    break;

#endif /* ENABLE_PVR */
	case MS_JOB_ID_SET_VIDEO_ENCODING_TYPE:
	    m_p_display_filter->SetVideoEncodingType(m_params.video_enc_type);
	    JobDone(job_id, MS_STATUS_OK);
	    break;
	case MS_JOB_ID_SET_CONFIGURE_COMPONENTS:
            GetVariable(E_ITEM_VAR_TYPE_VIDEO_PID, &item_var);
            video_pid = item_var.u.video_pid.pid;
            GetVariable(E_ITEM_VAR_TYPE_AUDIO_PID, &item_var);
            audio_pid = item_var.u.audio_pid.pid;

	    m_p_display_filter->ConfigureComponents(m_xcon,
					video_pid,
					audio_pid);
#ifdef ENABLE_DYNAMIC
    /* Make sure that the esp filter will not be called if not under dynamic */
    if ((MS_XCON_TYPE_LOCAL_PLAYBACK == m_xcon_type) ||
        (MS_XCON_TYPE_LOCAL_LIVE == m_xcon_type))
    {
	if (m_p_esp_filter != NULL)
	{
	    m_p_esp_filter->ConfigureComponents(m_params.video_pid,
						m_params.video_enc_type,
						m_params.audio_pid);
	}
    }
#endif /* ENABLE_DYNAMIC */
	    JobDone(job_id, MS_STATUS_OK);
	    break;
#ifdef ENABLE_PVR
	case MS_JOB_ID_SWITCH_CHAIN:
	    HandleSwitchChainJob(operation);
	    break;
	case MS_JOB_ID_SET_SPLICE_IN_POINT:
	    HandleSetSpliceInPointJob(operation);
	    break;
	case MS_JOB_ID_SET_SPLICE_OUT_POINT:
	    HandleSetSpliceOutPointJob(operation);
	    break;
	case MS_JOB_ID_SET_INITIAL_IN_POINT:
	    HandleSetInitialInPointJob(operation);
	    break;
	case MS_JOB_ID_SET_INITIAL_OUT_POINT:
	    HandleSetInitialOutPointJob(operation);
	    break;
	case MS_JOB_ID_UNREGISTER_ESP_EVENTS:
	    HandleUnregisterEspEventsJob(operation);
	    break;
	case MS_JOB_ID_EMPTY_BUFFERPUMP_INTERNAL_BUFFER:
	    HandleEmptyBufferPumpInternalBufferJob(operation);
	    break;
	case MS_JOB_ID_GET_SEGMENTED_DOWNLOAD_FILE_SIZE:
	    HandleGetSegmentedDownloadFileSizeJob(operation);
	    break ;
	case MS_JOB_ID_SET_DLI_FILE_SIZE:
	    HandleSetDliFileSizeJob(operation);
	    break ;
	case MS_JOB_ID_TRUNCATE_SEGMENTED_DOWNLOAD_FILE:
	    HandleTruncateSegmentedDownloadFileJob(operation);
	    break ;
#endif /* ENABLE_PVR */
	case MS_JOB_ID_START_TRACKING_POSITION_BY_TIME:
	    HandleStartTrackingPositionByTimeJob(operation);
	    break;
#if defined(ENABLE_STREAM_FROM_NETWORK) || defined(ENABLE_STREAM_TO_NETWORK)
        case MS_JOB_ID_OPEN_COMMAND_NETWORK_CONNECTION:
            HandleOpenCommandNetworkConnectionJob(operation);
            break;
#endif /* ENABLE_STREAM_FROM_NETWORK */

#ifdef ENABLE_STREAM_TO_NETWORK
	case MS_JOB_ID_SET_INITIAL_SPEED_OVER_NETWORK:
	    HandleSetSpeedCommandOverTheNetworkConnectionJob(operation);
	    break;

	case MS_JOB_ID_GET_LAST_INJECTED_POSITION:
	    HandleGetLastInjectedPositionJob(operation);
	    break;

	case MS_JOB_ID_CLOSE_VERTICAL_NET_CONNECTION:
	    HandleCloseNetworkConnectionJob(operation);
	    break;

	case MS_JOB_ID_SET_STREAMING_MODE_OVER_NETWORK:
	    HandleSetStreamingModeOverNetworkJob(operation);
	    break;

	case MS_JOB_ID_RESET_PREVIOUS_VERTICAL_CONNECTION:
	    HandleResetPreviousNetworkConnectionJob(operation);
	    break;

        case MS_JOB_ID_OPEN_HORIZONTAL_NET_CONNECTION:
            HandleOpenHorizontalNetConnectionJob(operation);
            break;

	case MS_JOB_ID_SET_HORIZONTAL_RECONNECTION_MONITOR:
	    HandleSetHorizontalReconnectionMonitorJob(operation);
	    break;

	case MS_JOB_ID_QUERY_VFILE_START_OFFSET:
	    HandleQueryVFileStartOffset(operation);
	    break;

#endif /* ENABLE_STREAM_TO_NETWORK */

#if defined (ENABLE_STREAM_FROM_NETWORK) || defined (ENABLE_UDP_CLIENT) || defined (ENABLE_IPTV_LIVE)
	case MS_JOB_ID_CONFIGURE_CLOCK_SYNC_JITTER:
	    HandleConfigureClockSyncJitterJob(operation);
	    break;
#endif /* ENABLE_STREAM_FROM_NETWORK || ENABLE_UDP_CLIENT || defined (ENABLE_IPTV_LIVE) */
#if defined (MS_STREAM_IMPORT_FUSION)
	case MS_JOB_ID_GET_LAST_DISPLAYED_POSITION:
	    HandleGetLastDisplayedPositionJob(operation);
	    break;
#endif
	case MS_JOB_ID_QUERY_LOCAL_INTERFACE:
#ifdef SYSTEM_TYPE_FUSION
#if defined (ENABLE_UDP_CLIENT) || defined (ENABLE_IPTV_LIVE)
	    ((PULL_NETSRC_FILTER*)GetFirstFilter())->HandleQueryLocalInterface();
#endif /* ENABLE_UDP_CLIENT || ENABLE_IPTV_LIVE */
#endif /* SYSTEM_TYPE_FUSION */
	    break;

	case MS_JOB_ID_SET_UDP_TIMEOUT:
	    HandleSetUDPTimeout(operation);
            break;


#ifdef ENABLE_UDP_CLIENT
	case MS_JOB_ID_DO_NOT_CONSIDER_TIMEOUT_AS_ERROR:
	    if(m_xcon_type == MS_XCON_TYPE_UDP_TO_DEMUX ||
	       m_xcon_type == MS_XCON_TYPE_UDP_CLIENT)
	    {
		HandleDoNotConsiderTimeoutAsErrorJob(operation);
	    }
	    else
	    {
		handled = XFALSE;
	    }
	    break;
#endif

	case MS_JOB_ID_SET_DRM_BUFFERS:
#if defined(MS_ENABLE_DRM)
	    HandleSetDrmBuffersJob(operation);
#else /* MS_ENABLE_DRM */
	    if (operation == E_JOB_OPERATION_DO)
	    {
		JobDone(job_id,
			MS_STATUS_OK);
	    }
	    else if(operation == E_JOB_OPERATION_UNDO)
	    {
		JobUndone(job_id);
	    }
	    else
	    {
		/* just to suppress MISRA.IF.NO_ELSE warning */
	    }

#endif /* MS_ENABLE_DRM */
	    break;
	case MS_JOB_ID_SET_DRM_SESSION_MODE:
#if defined(MS_ENABLE_DRM)
	    HandleSetDrmSessionModeJob(operation);
#else /* MS_ENABLE_DRM */
	    if (operation == E_JOB_OPERATION_DO)
	    {
		JobDone(job_id,
			MS_STATUS_OK);
	    }
	    else if(operation == E_JOB_OPERATION_UNDO)
	    {
		JobUndone(job_id);
	    }
	    else
	    {
		/* just to suppress MISRA.IF.NO_ELSE warning */
	    }

#endif /* MS_ENABLE_DRM */
	    break;
	case MS_JOB_ID_CONFIGURE_DRM:
	case MS_JOB_ID_RESOLVE_CMD_DEVICES:
	case MS_JOB_ID_ALLOCATE_CMD_BUFFER:
	    if((m_xcon_type == MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD)
	       || (m_xcon_type == MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE))
	    {
#ifdef DRM_MS_PLAYREADY
		/* in case of smooth streaming play ready (microsoft adaptive bitrate streaming with DRM),
		   gwe neeed the job to be handled by the abrsrc filter rather than by ITEM*/
		handled = XFALSE;
#else
		XDEBUG_TRACE1_0("PLAYREADY is not defined, but ALLOCATE_CMD_BUFFER"
				"job was called fro smooth streaming playback");

		if (operation == E_JOB_OPERATION_DO)
		{
		    JobDone(job_id,
			    MS_STATUS_OK);
		}
		else if(operation == E_JOB_OPERATION_UNDO)
		{
		    JobUndone(job_id);
		}
#endif
	    }
	    else /* other mediaconnection than smooth streaming playback */
	    {
#if defined(MS_ENABLE_DRM )
	    HandleDrmJobs(job_id,
			  operation);
#else /* MS_ENABLE_DRM */
	    if (operation == E_JOB_OPERATION_DO)
	    {
		JobDone(job_id,
			MS_STATUS_OK);
	    }
	    else if(operation == E_JOB_OPERATION_UNDO)
	    {
		JobUndone(job_id);
	    }
		else
		{
		    /* just to suppress MISRA.IF.NO_ELSE warning */
		}
#endif /* MS_ENABLE_DRM */
	    } /* if(m_xcon_type == MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD) */
	    break;
	default:
	    handled = XFALSE;
	    break;
    }

    return handled;
}

XBOOL ITEM::HandleJobByFilterInstance(
    uint32_t job_id,
    JOB_OPERATION operation)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleJobByFilterInstance");

    int i;
    XBOOL handler_found = XFALSE;

    /* otherwise send it to the appropriate filter */
    for (i=0; i<MAX_JOBS ; ++i)
    {
	if (m_filterInstanceJobHandlers[i].is_valid &&
	    m_filterInstanceJobHandlers[i].job_id == job_id &&
	    m_filterInstanceJobHandlers[i].p_item == this)
	{
	    MS_ASSERT(handler_found == XFALSE);
	    handler_found = XTRUE;
	    m_filterInstanceJobHandlers[i].handle_job_func(job_id,
							 operation,
							 m_filterInstanceJobHandlers[i].p_filter);

	    /* don't break, so that we can fall into the assert of multiple implementations*/
	}
    } /* for (i=0; i<MAX_JOBS ; ++i) */

    return handler_found;

}

XBOOL ITEM::HandleJobByFilterType(
    uint32_t job_id,
    JOB_OPERATION operation)
{

    XDEBUG_DEFINE_FUNC_INFO("HandleJobByFilterType");

    int i;
    int job_handler_index = -1;
    void *p_temp = XNULL;
    void *p_filter = XNULL;
    XBOOL handler_found = XFALSE;

    /* otherwise send it to the appropriate filter */
    for (i=0; i<MAX_JOBS ; ++i)
    {
	    if (m_jobHandlers[i].is_valid &&
		(m_jobHandlers[i].job_id == job_id))
	{
		p_temp = (void*)GetFilter(m_jobHandlers[i].filter_type);
	    if (p_temp != XNULL)  /* found filter which handles this job */
	    {
		if (job_handler_index == -1) /* is first filter found */
		{
		    /* remember the job handler index and the filter */
		    job_handler_index = i;
		    p_filter = p_temp;
		    handler_found = XTRUE;
		}
		else
		{
		    /* this is not the first filter in this chain handling
		       this job */
		    XDEBUG_ERR1_4(
			"both %s and %s handle the job %s "
			"in xcon type %d",
			    MS_FILTER::TypeToString(m_jobHandlers[i].filter_type),
			    MS_FILTER::TypeToString(m_jobHandlers[job_handler_index].
					    filter_type),
			    MS_JobIDToString(m_jobHandlers[i].job_id),
			    m_xcon_type);
		    handler_found = XFALSE;
		    break;
		}
	    }
	}
    } /* for (i=0; i<MAX_JOBS ; ++i) */


    if(handler_found == XTRUE)
    {
	/* sanity check */
	MS_ASSERT((job_handler_index < MAX_JOBS) && (p_filter != XNULL));
	/* call job handler function */
	    m_jobHandlers[job_handler_index].handle_job_func(job_id, operation,
						       p_filter);
    }

    return handler_found;

}

/*---------------------------------------------------------------------------*/
void ITEM::FindMonitorHandler(
    _in_  ITEM_MONITOR_TYPE          monitor_type,
    _out_ HandleMonitorRequestFunc  *p_func,
    _out_ void                     **pp_filter)

/*!<
  \Description: find the filter that handles the given monitor type in the chain
  \Parameters:
  \- p_this : Pointer to this item.
  \- monitor_type : monitor type for whose handler we are looking.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("FindMonitorHandler");

    int                       i;
    int                       monitor_handler_index = -1;
    void                     *p_temp = XNULL;


    *p_func = NULL;

    /* send request to the appropriate filter */
    for (i=0; i<MAX_MONITOR_HANDLERS; ++i)
    {
	if ((m_monitorHandlers[i].is_valid) &&
	    (m_monitorHandlers[i].monitor_type == monitor_type))
	{
	    p_temp = (void*)GetFilter(m_monitorHandlers[i].filter_type);
	    if (p_temp != XNULL)  /* found filter which handles this job */
	    {
		if (monitor_handler_index == -1) /* is first filter found */
		{
		    /* remember the monitor handler index and the filter */
		    monitor_handler_index = i;
		    *pp_filter = p_temp;
		}
		else
		{
		    /* this is not the first filter in this chain handling
		       this monitor */
		    XDEBUG_ERR1_4(
			"both %s and %s handle the monitor %d "
			"in xcon type %d",
			MS_FILTER::TypeToString(
			    m_monitorHandlers[i].filter_type),
			MS_FILTER::TypeToString(
			    m_monitorHandlers[monitor_handler_index].filter_type),
			m_monitorHandlers[i].monitor_type,
			m_xcon_type);
		    /* reset p_filter and j to invalid values and exit loop */
		    monitor_handler_index = -1;
		    *pp_filter = XNULL;
		    break;
		}
	    }
	}
    }

    if (monitor_handler_index == -1)
    {
	MS_ASSERT_ZERO("Monitor handler not found!!");
    }
    else
    {
	/* sanity check */
	MS_ASSERT((monitor_handler_index < MAX_MONITOR_HANDLERS) &&
		  (*pp_filter != XNULL));
	/* call monitor handler function */
	*p_func = m_monitorHandlers[monitor_handler_index].handle_monitor_func;
    }
}

/*---------------------------------------------------------------------------*/
void ITEM::ExecuteRequest(_in_ USER_REQUEST  *p_user_request)
/*!<
  \Description: execute the request by sending event to the action list fsm
  \Parameters:
  \- p_this : Pointer to this item.
  \- p_user_request : Pointer to the user request to execute.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ExecuteRequest");

    ITEM_ACTION_LIST_FSM_EVENT event;

    /* execute the request by sending event to the actionlist fsm */
    switch (p_user_request->type)
    {
	case E_USER_REQ_TYPE_UPDATE_PARAMS:
	    event.type = E_ITEM_ACTION_LIST_FSM_EV_TYPE_UPDATE_PARAMS;
	    event.u.update_params_event.p_params = &p_user_request->u.update_params.params;
	    ActionListFsm(&event);
	    break;
	case E_USER_REQ_TYPE_REMOVE_PARAMS:
		event.type = E_ITEM_ACTION_LIST_FSM_EV_TYPE_REMOVE_PARAMS;
		event.u.update_params_event.p_params = &p_user_request->u.update_params.params;
		ActionListFsm(&event);
		break;
	case E_USER_REQ_TYPE_GET_PARAMS:
	    event.type = E_ITEM_ACTION_LIST_FSM_EV_TYPE_GET_PARAMS;
	    event.u.get_params_event.callback = p_user_request->u.get_params.callback;
	    ActionListFsm(&event);
	    break;
	case E_USER_REQ_TYPE_DO_ACTION_LIST:
	    event.type = E_ITEM_ACTION_LIST_FSM_EV_TYPE_DO;
	    event.u.do_event.p_action_list = &p_user_request->u.do_action_list.action_list;
	    event.u.do_event.p_params = &p_user_request->u.do_action_list.params;
	    event.u.do_event.callback = p_user_request->u.do_action_list.callback;
	    ActionListFsm(&event);
	    break;

	case E_USER_REQ_TYPE_UNDO_ACTION_LIST:
	    event.type = E_ITEM_ACTION_LIST_FSM_EV_TYPE_UNDO;
	    event.u.undo_event.p_action_list = &p_user_request->u.undo_action_list.action_list;
	    event.u.undo_event.callback = p_user_request->u.undo_action_list.callback;
	    ActionListFsm(&event);
	    break;

	case E_USER_REQ_TYPE_INVALID:
	case E_USER_REQ_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid user request");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void ITEM::MergeParams(
    _in_ ITEM_PARAMS *p_target,
    _in_ ITEM_PARAMS *p_source)
/*!<
  \Description: Merges the params in source to target
  \Parameters:
  \- p_target : The params to merge in.
  \- p_params : The params to merge from.
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("MergeParams");

    unsigned int i;


    if (p_source)
    {
	/*
	  bitwise iteration over all possible bits
	  We are using this switch so that the compiler will
	  give a warning if we do not implement a merge of one of the params
	*/
	for (i=1 ; i<(unsigned int)E_ITEM_PARAM_TYPE_LAST ; i=i*2)
	{
	    switch ((ITEM_PARAM_TYPE)i)
	    {
		case E_ITEM_PARAM_TYPE_FILE_SOURCE:
		    if (p_source->params_bit_mask & i)
		    {
			/* make sure the source was not yet set */
			MS_ASSERT(
			    ((p_target->params_bit_mask &
			      (uint32_t)E_ITEM_PARAM_TYPE_NET_SOURCES) == 0) &&
			    ((p_target->params_bit_mask &
			      (uint32_t)E_ITEM_PARAM_TYPE_DOWNLOAD_FILE_URL) == 0) &&
			    ((p_target->params_bit_mask &
			      (uint32_t)E_ITEM_PARAM_TYPE_PATH_SOURCE) == 0) &&
			    ((p_target->params_bit_mask &
			      (uint32_t)E_ITEM_PARAM_TYPE_FILE_SOURCE) == 0));

			p_target->source.file_source = p_source->source.file_source;
			p_target->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_FILE_SOURCE;
		    }
		    break;

		case E_ITEM_PARAM_TYPE_SERVER_TIMEOUT:
		    if (p_source->params_bit_mask & i)
		    {
		    p_target->server_timeout = p_source->server_timeout;
		    p_target->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_SERVER_TIMEOUT;
		    }
		    break;

		case E_ITEM_PARAM_TYPE_PATH_SOURCE:
		    if (p_source->params_bit_mask & i)
		    {
			/* make sure the source was not yet set */
			MS_ASSERT(
			    ((p_target->params_bit_mask &
			      (uint32_t)E_ITEM_PARAM_TYPE_NET_SOURCES) == 0) &&
			    ((p_target->params_bit_mask &
			      (uint32_t)E_ITEM_PARAM_TYPE_DOWNLOAD_FILE_URL) == 0) &&
			    ((p_target->params_bit_mask &
			      (uint32_t)E_ITEM_PARAM_TYPE_PATH_SOURCE) == 0) &&
			    ((p_target->params_bit_mask &
			      (uint32_t)E_ITEM_PARAM_TYPE_FILE_SOURCE) == 0));

			p_target->source.path_source = p_source->source.path_source;
			p_target->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_PATH_SOURCE;
		    }
		    break;

		case E_ITEM_PARAM_TYPE_NET_SOURCES:
		    if (p_source->params_bit_mask & i)
		    {
			/* make sure the source was not yet set */
			MS_ASSERT(
			    ((p_target->params_bit_mask &
			      (uint32_t)E_ITEM_PARAM_TYPE_NET_SOURCES) == 0) &&
			    ((p_target->params_bit_mask &
			      (uint32_t)E_ITEM_PARAM_TYPE_DOWNLOAD_FILE_URL) == 0) &&
			    ((p_target->params_bit_mask &
			      (uint32_t)E_ITEM_PARAM_TYPE_PATH_SOURCE) == 0) &&
			    ((p_target->params_bit_mask &
			      (uint32_t)E_ITEM_PARAM_TYPE_FILE_SOURCE) == 0));

			p_target->source.net_sources = p_source->source.net_sources;
			p_target->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NET_SOURCES;
		    }
		    break;

		case E_ITEM_PARAM_TYPE_VIDEO_ADDED:
		    if (p_source->params_bit_mask & i)
		    {
			p_target->is_video_added = p_source->is_video_added;
			if (p_target->is_video_added == XTRUE)
			{
			    p_target->params_bit_mask |= i;
			}
			else
			{
			    /* Billy TODO: turn it off. This means that when "VIDEO_ADDED"
			       is a required param, it is required with value = XTRUE. */
			    p_target->params_bit_mask &= ~((uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED);
			}
		    }
		    break;

		case E_ITEM_PARAM_TYPE_AUDIO_ADDED:
		    if (p_source->params_bit_mask & i)
		    {
			p_target->is_audio_added = p_source->is_audio_added;
			if (p_target->is_audio_added == XTRUE)
			{
			    p_target->params_bit_mask |= i;
			}
			else
			{
			    /* Billy TODO: turn it off. This means that when "AUDIO_ADDED"
			       is a required param, it is required with value = XTRUE. */
			    p_target->params_bit_mask &= ~((uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED);
			}
		    }
		    break;
		case E_ITEM_PARAM_TYPE_VIDEO_ENCODING:
		    if (p_source->params_bit_mask & i)
		    {
			/* make sure the value was not already set */
			/*
			   TODO: Due to a problem in design, encoding is
			   set twice (first to a default value and then to
			   the correct one
			   We therefore cannot assert it was not already set
 			*/
			/* MS_ASSERT(((p_target->params_bit_mask & i) == 0)); */
			p_target->video_enc_type = p_source->video_enc_type;
			p_target->params_bit_mask |= i;
		    }
		    break;

		case E_ITEM_PARAM_TYPE_VIDEO_PID:
		    if (p_source->params_bit_mask & i)
		    {
			/* make sure the pid was not yet set, or that values are the same ,
			   the last condition is for a case in which we had audio added , only then video,
			   and again audio. in live it is legal to re-set the pid with a different pid */
			MS_ASSERT(((p_target->params_bit_mask & i) == 0) ||
				  (p_target->video_pid == p_source->video_pid) ||
				  (p_target->video_pid != ITEM_INVALID_PID) ||
				  m_xcon_type == MS_XCON_TYPE_LOCAL_LIVE);
			if(p_source->video_pid != ITEM_INVALID_PID)
			{
			    p_target->video_pid = p_source->video_pid;
			    p_target->params_bit_mask |= i;
			}
			else
			{
			    XDEBUG_TRACE1_0("Recieved invalid video pid");
			    p_target->params_bit_mask &= ~((uint32_t)E_ITEM_PARAM_TYPE_VIDEO_PID);
			}
		    }
		    break;

		case E_ITEM_PARAM_TYPE_AUDIO_PID:
		    if (p_source->params_bit_mask & i)
		    {
			/* Do not assert if re-set with different value.
			   audio pid can be set few times during playback,
			   for audio language change. */
			if(p_source->audio_pid != ITEM_INVALID_PID)
			{
			    p_target->audio_pid = p_source->audio_pid;
			    p_target->params_bit_mask |= i;
			}
			else
			{
			    XDEBUG_TRACE1_0("Recieved invalid audio pid");
			    p_target->params_bit_mask &= ~((uint32_t)E_ITEM_PARAM_TYPE_AUDIO_PID);
			}
		    }
		    break;
		case E_ITEM_PARAM_TYPE_FILE_DEST:
		    if (p_source->params_bit_mask & i)
		    {
			/* make sure the dest was not set yet */
			MS_ASSERT((p_target->params_bit_mask & i) == 0);

			p_target->dest.file_dest = p_source->dest.file_dest;
			p_target->params_bit_mask |= i;
		    }
		    break;

		case E_ITEM_PARAM_TYPE_PACKET_SIZE:
		    if (p_source->params_bit_mask & i)
		    {
			/* make sure the param was not already set or new
			   value and old value are the same */
			MS_ASSERT(
			    ((p_target->params_bit_mask & i) == 0)
			    ||(p_target->packet_size == p_source->packet_size));

			p_target->packet_size = p_source->packet_size;
			p_target->params_bit_mask |= i;
		    }
		    break;

		case E_ITEM_PARAM_TYPE_POSITION:
		    if (p_source->params_bit_mask & i)
		    {
			p_target->pos = p_source->pos;
			p_target->params_bit_mask |= i;
		    }
		    break;

		case E_ITEM_PARAM_TYPE_SPEED:
		    if (p_source->params_bit_mask & i)
		    {
			p_target->speed = p_source->speed;
			p_target->params_bit_mask |= i;
		    }
		    break;

		case E_ITEM_PARAM_TYPE_NET_DESCRIPTORS:
		    if (p_source->params_bit_mask & i)
		    {
			/* need to merge the sturct itself */
			MergeNetDescriptors(&p_target->net_descriptors, &p_source->net_descriptors);
			p_target->params_bit_mask |= i;
		    }
		    break;

		case E_ITEM_PARAM_TYPE_BITRATE:
		    if (p_source->params_bit_mask & i)
		    {
			p_target->bit_rate.sample_interval_window = p_source->bit_rate.sample_interval_window;
			p_target->bit_rate.granularity_quantum = p_source->bit_rate.granularity_quantum;
			p_target->bit_rate.bps_bitrate = p_source->bit_rate.bps_bitrate;
			p_target->params_bit_mask |= i;
		    }
		    break;

		case E_ITEM_PARAM_TYPE_ADVANCE_FRAMES:
		    if (p_source->params_bit_mask & i)
		    {
			MS_ASSERT_ZERO("Implement this");
		    }
		    break;

		case E_ITEM_PARAM_TYPE_APPEND_FILE:
		    if (p_source->params_bit_mask & i)
		    {
			/*
			  make sure that the append param is not
			  being modified if item is in or after "prepared"
			  state becuase record(destination) file is already opened.
			*/
			if (m_xcon_state_bit_map &
			     (uint32_t)E_ITEM_LOCAL_REC_STATE_READY_TO_RECORD)
			{
			    /*
			       if update to append was requested after "prepare"
			       state - check if it is the same as the current
			       params in item:
			       if yes - no need to update
			       if no - assert.
			    */
			    MS_ASSERT(
				((p_target->params_bit_mask & i) == 0)
				|| (p_target->dest.file_dest.append_to_file ==
				    p_source->dest.file_dest.append_to_file));
			}
			else
			{
			    /* if item is not in "prepared" state yet,
			       the append param can be overridden */
			    p_target->dest.file_dest.append_to_file =
				p_source->dest.file_dest.append_to_file;
			    p_target->params_bit_mask |= i;
			}
		    }
		    break;

		case E_ITEM_PARAM_TYPE_PMT:
		    if (p_source->params_bit_mask & i)
		    {
			p_target->pmt = p_source->pmt;
			p_target->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_PMT;
		    }
		    break;

		case E_ITEM_PARAM_TYPE_FILE_TYPE:
		    if (p_source->params_bit_mask & i)
		    {
			/* make sure the file type flag was not already set or
			   new value and old value are the same */
			MS_ASSERT(
			    ((p_target->params_bit_mask & i) == 0) ||
			    (p_target->src_file_type.is_data_file == p_source->src_file_type.is_data_file) ||
			    (p_target->src_file_type.is_audio_only_stream == p_source->src_file_type.is_audio_only_stream));

			p_target->src_file_type.is_data_file 	     = p_source->src_file_type.is_data_file;
			p_target->src_file_type.is_audio_only_stream = p_source->src_file_type.is_audio_only_stream;
			p_target->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_FILE_TYPE;
		    }
		    break;

		case E_ITEM_PARAM_TYPE_DOWNLOAD_FILE_URL:
		    if (p_source->params_bit_mask & i)
		    {
			/* make sure the source was not yet set */
			MS_ASSERT(
			    ((p_target->params_bit_mask &
			      (uint32_t)E_ITEM_PARAM_TYPE_NET_SOURCES) == 0) &&
			    ((p_target->params_bit_mask &
			      (uint32_t)E_ITEM_PARAM_TYPE_DOWNLOAD_FILE_URL) == 0) &&
			    ((p_target->params_bit_mask &
			      (uint32_t)E_ITEM_PARAM_TYPE_FILE_SOURCE) == 0));

			p_target->source.download_source.p_file_name = p_source->source.download_source.p_file_name;
			p_target->params_bit_mask |= i;
		    }
		    break;

		case E_ITEM_PARAM_TYPE_DOWNLOAD_OFFSET:
		    if (p_source->params_bit_mask & i)
		    {
			p_target->source.download_source.offset64 =
			    p_source->source.download_source.offset64;
			p_target->params_bit_mask |= i;
		    }
		    break;

		case E_ITEM_PARAM_TYPE_DOWNLOAD_LENGTH:
		    if (p_source->params_bit_mask & i)
		    {
			p_target->source.download_source.length64 =
			    p_source->source.download_source.length64;
			p_target->params_bit_mask |= i;
		    }
		    break;

		case E_ITEM_PARAM_TYPE_FILE_TRANSFER_INFO:
		    if (p_source->params_bit_mask & i)
		    {
			p_target->ft_info.type =
			    p_source->ft_info.type;

			/*
			   @note Do not copy the pointer to the
			   info itself.
			   The info is being filled directly into
			   item's out params, by the item action/filter.
			*/

			p_target->params_bit_mask |= i;
		    }
		    break;
		case E_ITEM_PARAM_TYPE_USER_CONTENT_SOURCE:
		    if (p_source->params_bit_mask & i)
		    {
			/* make sure the source was not yet set */
			MS_ASSERT(
			    ((p_target->params_bit_mask &
			      (uint32_t)E_ITEM_PARAM_TYPE_NET_SOURCES) == 0) &&
			    ((p_target->params_bit_mask &
			      (uint32_t)E_ITEM_PARAM_TYPE_DOWNLOAD_FILE_URL) == 0) &&
			    ((p_target->params_bit_mask &
			      (uint32_t)E_ITEM_PARAM_TYPE_FILE_SOURCE) == 0) &&
			    ((p_target->params_bit_mask &
			      (uint32_t)E_ITEM_PARAM_TYPE_USER_CONTENT_SOURCE) == 0));

			p_target->source.user_content_src = p_source->source.user_content_src;
			p_target->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_USER_CONTENT_SOURCE;
		    }
		    break;
		case E_ITEM_PARAMS_TYPE_UC_PARAM_GROUP:
		    if (p_source->params_bit_mask & i)
		    {
			MergeUserContentParams(p_target, p_source);
			p_target->params_bit_mask |= (uint32_t)E_ITEM_PARAMS_TYPE_UC_PARAM_GROUP;
		    }
		    break;
#ifdef ENABLE_DYNAMIC
		case E_ITEM_PARAM_TYPE_OUT_POINT:
			if (p_source->params_bit_mask & i)
			{
				p_target->out_point = p_source->out_point;
				p_target->params_bit_mask |= i;
			}
			break;
		case E_ITEM_PARAM_TYPE_IN_POINT:

			if (p_source->params_bit_mask & i)
			{
			    p_target->is_in_point_for_start_live_in_subst = p_source->is_in_point_for_start_live_in_subst ;
			    p_target->in_point = p_source->in_point;
			    p_target->params_bit_mask |= i;
			}
		    break;
#endif /* ENABLE_DYNAMIC */
		case E_ITEM_PARAM_TYPE_NEW_FILE:
		    if (p_source->params_bit_mask & i)
		    {
			/*
			  make sure that the new file param is not
			  being modified if item is in or after "prepared"
			  state becuase record(destination) file is already opened.
			*/
			if (m_xcon_state_bit_map &
			     (uint32_t)E_ITEM_LOCAL_REC_STATE_READY_TO_RECORD)
			{
			    /*
			       if update to is new file was requested after "prepare"
			       state - check if it is the same as the current
			       params in item:
			       if yes - no need to update
			       if no - assert.
			    */
			    MS_ASSERT(
				((p_target->params_bit_mask & i) == 0)
				|| (p_target->dest.file_dest.open_new_file ==
				    p_source->dest.file_dest.open_new_file));
			}
			else
			{
			    /* if item is not in "prepared" state yet,
			       the open new file param can be overridden */
			    p_target->dest.file_dest.open_new_file =
				p_source->dest.file_dest.open_new_file;
			    p_target->params_bit_mask |= i;
			}
		    }
		break;

		case E_ITEM_PARAM_TYPE_RECORDING_PMT_INFO:
		    if (p_source->params_bit_mask & i)
		    {
			p_target->add_pmt.size = p_source->add_pmt.size;
			p_target->add_pmt.p_pmt = p_source->add_pmt.p_pmt;
			p_target->add_pmt.pid = p_source->add_pmt.pid;
			p_target->add_pmt.frequency = p_source->add_pmt.frequency;
			p_target->add_pmt.pmt_encryption_func = p_source->add_pmt.pmt_encryption_func;
			p_target->params_bit_mask |= i;
		    }
		    break;


		case E_ITEM_PARAM_TYPE_DRM_IDENTIFIER:
    		    if (p_source->params_bit_mask & i)
		    {
#if defined (MS_ENABLE_DRM_WITH_CRYPTO_DMA) || defined (DRM_MS_PLAYREADY)
			p_target->drm_identifier_info.license_identifier_len = p_source->drm_identifier_info.license_identifier_len;

			if(p_target->drm_identifier_info.license_identifier_len != 0)
			{
			    XDEBUG_TRACE1_0("copying drm license_identifie _info");
			    memcpy(p_target->drm_identifier_info.license_identifier,
				   p_source->drm_identifier_info.license_identifier,
				   p_target->drm_identifier_info.license_identifier_len);
			}

			p_target->drm_identifier_info.asset_identifier_len = p_source->drm_identifier_info.asset_identifier_len;
			if(p_target->drm_identifier_info.asset_identifier_len != 0)
			{
			    XDEBUG_TRACE1_0("copying drm asset_identifier info");
			    memcpy(p_target->drm_identifier_info.asset_identifier,
				   p_source->drm_identifier_info.asset_identifier,
				   p_target->drm_identifier_info.asset_identifier_len);
			}

			p_target->drm_identifier_info.hfecm_len = p_source->drm_identifier_info.hfecm_len;
			if(p_target->drm_identifier_info.hfecm_len != 0)
			{
			    XDEBUG_TRACE1_0("copying drm hfecm info");
			    memcpy(p_target->drm_identifier_info.hfecm,
				   p_source->drm_identifier_info.hfecm,
				   p_target->drm_identifier_info.hfecm_len);
			}
			p_target->params_bit_mask |= i;
#else
			MS_ASSERT_ZERO("should not reach here");
#endif /*  MS_ENABLE_DRM_WITH_CRYPTO_DMA|| DRM_MS_PLAYREADY */
		    }
		    break;

		case E_ITEM_PARAM_TYPE_EXT_PARAMS:
		    if (p_source->params_bit_mask & i)
		    {
			/* need to merge the sturct itself */
			MergeExtParams(p_target, p_source);
			p_target->params_bit_mask |= i;
		    }
		    break;

		case E_ITEM_PARAM_TYPE_LAST:
		case E_ITEM_PARAM_TYPE_INVALID:
		    break;
	    }
	}
    }
}

/*---------------------------------------------------------------------------*/
void ITEM::MergeExtParams(
    _in_ ITEM_PARAMS *p_target,
    _in_ ITEM_PARAMS *p_source)
/*!<
  \Description: Merges the params in source to target
  \Parameters:
  \- p_target : The params to merge in.
  \- p_params : The params to merge from.
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("MergeExtParams");

    unsigned int i;


    if (p_source)
    {
        /*
	  bitwise iteration over all possible bits
	  We are using this switch so that the compiler will
	  give a warning if we do not implement a merge of one of the params
	*/
	for (i=1 ; i<(unsigned int)E_ITEM_EXT_PARAM_TYPE_LAST ; i=i*2)
	{
	    switch ((ITEM_EXT_PARAM_TYPE)i)
	    {
#ifdef MS_STREAM_IMPORT_FUSION
		case E_ITEM_EXT_PARAM_TYPE_CLIENT_IMPORT_PLAY_INFO:
		    if (p_source->params_bit_mask & i)
		    {
			/* make sure the source was not yet set */
			MS_ASSERT(
			    ((p_target->ext_params_bit_mask &
			      (uint32_t)E_ITEM_EXT_PARAM_TYPE_CLIENT_IMPORT_PLAY_INFO) == 0));

			strcpy(p_target->sp_play_info.vfile_name, p_source->sp_play_info.vfile_name);
			p_target->sp_play_info.stream_offset = p_source->sp_play_info.stream_offset;
			p_target->ext_params_bit_mask |= i;
		    }
		    break;
#endif
#ifdef ENABLE_TRANSCODING
                case E_ITEM_EXT_PARAM_TYPE_NEXT_SUBLICENCE:
		    if (p_source->ext_params_bit_mask & i)
		    {
		        XI64Set(&p_target->drm_sublicense_info.next_sublicense_position,
                                &p_source->drm_sublicense_info.next_sublicense_position);

                        p_target->drm_sublicense_info.sublicense_len =
                                p_source->drm_sublicense_info.sublicense_len;

                        memcpy(&p_target->drm_sublicense_info.sublicense_buffer,
                               &p_source->drm_sublicense_info.sublicense_buffer,
                               p_source->drm_sublicense_info.sublicense_len);

		        p_target->ext_params_bit_mask |= i;
		    }
                    break;
#endif
		case E_ITEM_EXT_PARAM_TYPE_LAST:
		case E_ITEM_EXT_PARAM_TYPE_INVALID:
		    break;

            }
        }
    }
}

/*---------------------------------------------------------------------------*/
void ITEM::UnMergeParams(
    _in_ ITEM_PARAMS *p_target,
    _in_ const ITEM_PARAMS *p_source)
/*!<
\Description: remove the params in source from target
\Parameters:
\- p_target : The params to remove from.
\- p_params : The params to remove.
\Returns: void
\*---------------------------------------------------------------------------*/
{
    p_target->params_bit_mask &= ~p_source->params_bit_mask;

    /* If extended parameters set, unmerge also */
    if (p_source->params_bit_mask & E_ITEM_PARAM_TYPE_EXT_PARAMS)
    {
        p_target->ext_params_bit_mask &= ~p_source->ext_params_bit_mask;
    }
}


/*---------------------------------------------------------------------------*/
void ITEM::MergeNetDescriptors(
    _in_ NET_DESCRIPTORS 	*p_target,
    _in_ NET_DESCRIPTORS 	*p_source)
/*!<
  \Description: Merges the net discriptors in source to target
  \Parameters:
  \- p_target : The params to merge in.
  \- p_params : The params to merge from.
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("MergeNetDescriptors");

    unsigned int i;

    if (p_source)
    {
	/*
	  bitwise iteration over all possible bits
	  We are using this switch so that the compiler will
	  give a warning if we do not implement a merge of one of the params
	*/
	for (i=1 ; i<(unsigned int)E_ITEM_NET_PARAM_TYPE_LAST ; i=i*2)
	{
	    switch ((ITEM_NET_PARAM_TYPE)i)
	    {
		case E_ITEM_NET_PARAM_TYPE_CM_CONNECTION:
		    if (p_source->net_params_bit_mask & i)
		    {
			XDEBUG_TRACE1_0("In");
			p_target->cm_connection =
			    p_source->cm_connection;
			p_target->net_params_bit_mask |= i;
		    }
		    break;
		case E_ITEM_NET_PARAM_TYPE_DATA_SOCKET_INFO:
		    if (p_source->net_params_bit_mask & i)
		    {
			p_target->data_socket_info.socket_fd =
			    p_source->data_socket_info.socket_fd;
#ifdef ENABLE_STREAM_TO_NETWORK
			p_target->data_socket_info.http_server_handle =
			    p_source->data_socket_info.http_server_handle;
#endif
			p_target->net_params_bit_mask |= i;
		    }
		    break;
		case E_ITEM_NET_PARAM_TYPE_COMMAND_SOCKET_INFO:
		    if (p_source->net_params_bit_mask & i)
		    {
			p_target->command_socket_info.socket_fd =
			    p_source->command_socket_info.socket_fd;
#ifdef ENABLE_STREAM_TO_NETWORK
			p_target->command_socket_info.http_server_handle =
			    p_source->command_socket_info.http_server_handle;
#endif
			p_target->net_params_bit_mask |= i;
		    }
		    break;
		case E_ITEM_NET_PARAM_TYPE_NET_PROTOCOL_VERSION:
		    if (p_source->net_params_bit_mask & i)
		    {
			p_target->protocol_ver =
			    p_source->protocol_ver;
			p_target->net_params_bit_mask |= i;
		    }
		    break;
		case E_ITEM_NET_PARAM_TYPE_NETWORK_LAYER_TYPE:
		    if (p_source->net_params_bit_mask & i)
		    {
			p_target->network_layer_type =
			    p_source->network_layer_type;
			p_target->net_params_bit_mask |= i;
		    }
		    break;
		case E_ITEM_NET_PARAM_TYPE_SYNC_NUM:
		    if (p_source->net_params_bit_mask & i)
		    {
			p_target->sync_number =
			    p_source->sync_number;
			p_target->net_params_bit_mask |= i;
		    }
		    break;
		case E_ITEM_NET_PARAM_TYPE_GET_POSITION_INFO:
		    if (p_source->net_params_bit_mask & i)
		    {
			p_target->get_position_info.method =
			    p_source->get_position_info.method;
			p_target->net_params_bit_mask |= i;
		    }
		    break;
		case E_ITEM_NET_PARAM_TYPE_UDP_CONNECTION_INFO_PORT:
		    if (p_source->net_params_bit_mask & i)
		    {
			p_target->udp_info.port = p_source->udp_info.port;
		    }
		    else if (!(p_target->net_params_bit_mask & i))
		    {
			p_target->udp_info.port  = 0;
		    }
		    else
		    {
			/*no change */
		    }
		    p_target->net_params_bit_mask |= i;
		    break;
		case E_ITEM_NET_PARAM_TYPE_UDP_CONNECTION_INFO_IP:
                    if (p_source->net_params_bit_mask & i)
                    {
                        memcpy(&(p_target->udp_info.address),
			       &(p_source->udp_info.address),
			       sizeof(IP_ADDRESS_INFO));
                    }
		    else if (!(p_target->net_params_bit_mask & i))
		    {
			strcpy(p_target->udp_info.address.ip, "");
		    }
		    else
		    {
			/*no change */
		    }
		    p_target->net_params_bit_mask |= i;
                    break;

		case E_ITEM_NET_PARAM_TYPE_UDP_CONNECTION_INFO_SERVER_ADDRESS:
                    if (p_source->net_params_bit_mask & i)
                    {
                        memcpy(&(p_target->udp_info.server_address),
                               &(p_source->udp_info.server_address),
                               sizeof(IP_ADDRESS_INFO));
                    }
                    else if (!(p_target->net_params_bit_mask & i))
                    {
                        strcpy(p_target->udp_info.server_address.ip, "");
                    }
		    else
		    {
			/*no change */
		    }
                    p_target->net_params_bit_mask |= i;
                    break;

		case E_ITEM_NET_PARAM_TYPE_UDP_CONNECTION_INFO_MULTICAST_LOCAL_IP:
                    if (p_source->net_params_bit_mask & i)
                    {
                        memcpy(&(p_target->udp_info.bind_address),
			       &(p_source->udp_info.bind_address),
			       sizeof(IP_ADDRESS_INFO));
                    }
                    else if (!(p_target->net_params_bit_mask & i))
                    {
                        strcpy(p_target->udp_info.bind_address.ip, "");
                    }
		    else
		    {
			/*no change */
		    }
                    p_target->net_params_bit_mask |= i;
                    break;
		case E_ITEM_NET_PARAM_TYPE_UDP_CONNECTION_INFO_BITRATE:
                    if (p_source->net_params_bit_mask & i)
                    {
			p_target->udp_info.bps_bitrate = p_source->udp_info.bps_bitrate;
                    }
                    else if (!(p_target->net_params_bit_mask & i))
                    {
			p_target->udp_info.bps_bitrate = 0;
                    }
		    else
		    {
			/*no change */
		    }
		    p_target->net_params_bit_mask |= i;
                    break;
		case E_ITEM_NET_PARAM_TYPE_UDP_CONNECTION_INFO_JITTER:
                    if (p_source->net_params_bit_mask & i)
		    {
			if(m_max_stream_jitter_set == XFALSE)
			{
			    m_max_stream_jitter_set = XTRUE;
			    m_max_stream_jitter = p_source->udp_info.clock_sync_jitter;
			}
			p_target->net_params_bit_mask |= i;
		    }
		    break;
		case E_ITEM_NET_PARAM_TYPE_DESTINATION_IP:
    		    if (p_source->net_params_bit_mask & i)
		    {
			strcpy(p_target->destination_ip, p_source->destination_ip);
			p_target->net_params_bit_mask |= i;
		    }
		    break;
		case E_ITEM_NET_PARAM_TYPE_SOURCE_URL:
    		    if (p_source->net_params_bit_mask & i)
		    {
			strcpy(p_target->source_url, p_source->source_url);
			p_target->net_params_bit_mask |= i;
		    }
		    break;
		case E_ITEM_NET_PARAM_TYPE_ACTION_DETAILED_RESULT:
                 if (p_source->net_params_bit_mask & i)
                 {
                     p_target->action_detailed_result
			 = p_source->action_detailed_result;
                     p_target->net_params_bit_mask |= i;
                 }
		 break;
		case E_ITEM_NET_PARAM_TYPE_HTTP_CALLBACK_IDENTIFIER:
		 if (p_source->net_params_bit_mask & i)
                 {
                     p_target->http_callback_identifier
			 = p_source->http_callback_identifier;
                     p_target->net_params_bit_mask |= i;
                 }
                 break;
		case E_ITEM_NET_PARAM_TYPE_STREAMING_MODE:
		    if (p_source->net_params_bit_mask & i)
		    {
			p_target->streaming_mode
			    = p_source->streaming_mode;
			p_target->net_params_bit_mask |= i;
		    }
		    break;
		case E_ITEM_NET_PARAM_TYPE_MULTICAST_REQUEST:
		    if (p_source->net_params_bit_mask & i)
		    {
			p_target->p_multicast_request
			    = p_source->p_multicast_request;
			p_target->net_params_bit_mask |= i;
		    }
		    break;
		 case E_ITEM_NET_PARAM_TYPE_IPTV_INPUT_DEV_NAME:
		    if (p_source->net_params_bit_mask & i)
                    {
			memcpy(p_target->iptv_input_dev_name,
			       p_source->iptv_input_dev_name,
			       MS_MAX_IPTV_INPUT_DEV_NAME);
                        p_target->net_params_bit_mask |= i;
                    }
		    break;
		case E_ITEM_NET_PARAM_TYPE_NETWORK_SPEED_INFO:
    		    if (p_source->net_params_bit_mask & i)
		    {
			p_target->net_speed_info.should_flush = p_source->net_speed_info.should_flush;
			p_target->net_speed_info.is_key_frame = p_source->net_speed_info.is_key_frame;
			p_target->net_speed_info.key_frame_display_interval = p_source->net_speed_info.key_frame_display_interval;
			p_target->net_params_bit_mask |= i;
		    }
		    break;
		case E_ITEM_NET_PARAM_TYPE_DEST_ID_INFO:
		    if (p_source->net_params_bit_mask & i)
                    {
			/* UDN can only be set once on open */
			if(p_target->dest_id_info_data.dest_UDN == NULL)
			{
			    memcpy(p_target->dest_id_info_data.dest_UDN,
				   p_source->dest_id_info_data.dest_UDN,
				   MS_MAX_UDN_LENGTH);
			}

			/* if we have new display_target (from DTI object) - can be changed while runing */
			if(p_source->dest_id_info_data.dest_display_target != 0)
			{
			    p_target->dest_id_info_data.dest_display_target =
				p_source->dest_id_info_data.dest_display_target;
			}

			p_target->socket_priority = p_source->socket_priority;

                        p_target->net_params_bit_mask |= i;
                    }
		    break;

		case E_ITEM_NET_PARAM_TYPE_PAT_PMT_OBJ:
    		    if (p_source->net_params_bit_mask & i)
		    {
			p_target->pat_pmt_obj = p_source->pat_pmt_obj;
			p_target->net_params_bit_mask |= i;
		    }
		    break;
		case E_ITEM_NET_PARAM_TYPE_RECORD_TARGET_INFO:
    		    if (p_source->net_params_bit_mask & i)
		    {
			p_target->is_rb_recording = p_source->is_rb_recording;
			p_target->net_params_bit_mask |= i;
		    }
		    break;
		case E_ITEM_NET_PARAM_TYPE_GET_REQUEST_RESPONSE_HEADERS:
    		    if (p_source->net_params_bit_mask & i)
		    {
			p_target->p_get_request_response_headers = p_source->p_get_request_response_headers;
			p_target->net_params_bit_mask |= i;
		    }
		    break;
		case E_ITEM_NET_PARAM_TYPE_CONTENT_INFO_OBJ:
    		    if (p_source->net_params_bit_mask & i)
		    {
			p_target->content_info_obj = p_source->content_info_obj;
			p_target->net_params_bit_mask |= i;
		    }
		    break;
		case E_ITEM_NET_PARAM_TYPE_NET_APP_INFO:
		    if (p_source->net_params_bit_mask & i)
		    {
			/* if APP_INFO was already set, distroy its objects */
			if (p_target->net_params_bit_mask & E_ITEM_NET_PARAM_TYPE_NET_APP_INFO)
			{
			    DestroyAppInfoObjects(&(p_target->net_app_info));
			}

			/* set the new app info - bitwise copy of struct */
			p_target->net_app_info = p_source->net_app_info;
			p_target->net_params_bit_mask |= i;
		    }
		    break;

		case E_ITEM_NET_PARAM_TYPE_GET_REQUEST_RANGE_INFO:
    		    if (p_source->net_params_bit_mask & i)
		    {
			p_target->get_request_range_info = p_source->get_request_range_info;
			p_target->net_params_bit_mask |= i;
		    }
		    break;
		case E_ITEM_NET_PARAM_TYPE_SHOULD_REJECT_CLIENT_REQUEST:
		    if (p_source->net_params_bit_mask & i)
                    {
                        p_target->should_reject_client_request = p_source->should_reject_client_request;
                        p_target->net_params_bit_mask |= i;
                    }
		    break;
        case E_ITEM_NET_PARAM_TYPE_HSS_PROXY_INFO:
#ifdef ENABLE_SMOOTH_STREAMING
            if (p_source->net_params_bit_mask & i)
            {
                /* if HSS_PROXY_INFO was already set, destroy its objects */
                if (p_target->net_params_bit_mask & E_ITEM_NET_PARAM_TYPE_HSS_PROXY_INFO)
                {
                    DestroyHSSProxyInfoObjects(&(p_target->hss_proxy_info));
                }
                /* set the new hss proxy info - bitwise copy of struct */
                p_target->hss_proxy_info = p_source->hss_proxy_info;
                p_target->net_params_bit_mask |= i;
            }
#endif
            break;
        case E_ITEM_NET_PARAM_TYPE_TRANSCODE_GROWING_STATUS:
#ifdef ENABLE_TRANSCODING
            if (p_source->net_params_bit_mask & i)
            {
                if (p_target->net_params_bit_mask & i)
                {
                    /* Save the old growing status */
                    p_target->is_growing_source.previous_growing_state = p_target->is_growing_source.current_growing_state;
                    p_target->is_growing_source.current_growing_state = p_source->is_growing_source.current_growing_state;
                }
                else
                {
                    p_target->is_growing_source.previous_growing_state = p_source->is_growing_source.current_growing_state;
                    p_target->is_growing_source.current_growing_state = p_source->is_growing_source.current_growing_state;
                    p_target->net_params_bit_mask |= i;
                }
            }
#endif
            break;
		case E_ITEM_NET_PARAM_TYPE_INVALID:
		case E_ITEM_NET_PARAM_TYPE_LAST:
		    break;
	    }
	}
    }
}

/**
 * @brief destroy AppInfo's objects
 * @param p_app_info
 *
 * @temporal immediate
 */
void ITEM::DestroyAppInfoObjects(
    MS_APP_INFO *p_app_info)
{
    XDEBUG_DEFINE_FUNC_INFO("DestroyAppInfoObjects");
    SYSTEM_STATUS sys_stat;
    XDEBUG_TRACE1_0("Destroying AppInfo");

    if (p_app_info->is_cds_id_set == true)
    {
	/* destroy the SYSTEMSTRING object (cloned in ms_pbag.cpp) */
	sys_stat = SYSTEMSTRING_Destroy(p_app_info->cds_id);
	MS_ASSERT(SYSTEM_STATUS_IS_OK(sys_stat));
    }

    if (p_app_info->is_public_uri_set == true)
    {
	/* destroy the SYSTEMSTRING object (cloned in ms_pbag.cpp) */
	sys_stat = SYSTEMSTRING_Destroy(p_app_info->public_uri);
	MS_ASSERT(SYSTEM_STATUS_IS_OK(sys_stat));
    }
}

#ifdef ENABLE_SMOOTH_STREAMING
/**
 * @brief destroy HSSProxyInfo's objects
 * @param p_hss_proxy_info
 *
 * @temporal immediate
 */
void ITEM::DestroyHSSProxyInfoObjects(
    MS_HSS_PROXY_INFO *p_hss_proxy_info)
{
    XDEBUG_DEFINE_FUNC_INFO("DestroyHSSProxyInfoObjects");
    SYSTEM_STATUS sys_stat;
    XDEBUG_TRACE1_0("Destroying HSSProxyInfo");

    if (p_hss_proxy_info->is_proxy_uri_set)
    {
        /* destroy the SYSTEMSTRING object (cloned in ms_pbag.cpp) */
        sys_stat = SYSTEMSTRING_Destroy(p_hss_proxy_info->proxy_uri);
        MS_ASSERT(SYSTEM_STATUS_IS_OK(sys_stat));
    }
}
#endif

void ITEM::MergeUserContentParams(
    _in_ ITEM_PARAMS *p_target,
    _in_ ITEM_PARAMS *p_source)
{
    XDEBUG_DEFINE_FUNC_INFO("MergeUserContentParams");

    unsigned int i;

    for (i=1 ; i<(unsigned int)E_UC_PARAM_TYPE_LAST ; i=i*2)
    {
	switch ((UC_PARAM_TYPE)i)
	{
	    case E_UC_PARAM_TYPE_COMPONENTS:
		if (p_source->uc_params.uc_params_bitmask & i)
		{
		    p_target->uc_params.p_user_content_components = p_source->uc_params.p_user_content_components;
		    p_target->uc_params.uc_params_bitmask |= i;
		}
		break;
	    case E_UC_PARAM_TYPE_SUBS_ADDED:
		if (p_source->uc_params.uc_params_bitmask & i)
		{
		    p_target->uc_params.is_subs_added = p_source->uc_params.is_subs_added;
		    if (p_target->uc_params.is_subs_added == XTRUE)
		    {
			p_target->uc_params.uc_params_bitmask |= i;
		    }
		    else
		    {
			p_target->uc_params.uc_params_bitmask &= ~i;
		    }
		}
		break;
	    case E_UC_PARAM_TYPE_SUBS_PID:
		if (p_source->uc_params.uc_params_bitmask & i)
		{
		    /* Do not assert if re-set with different value.
		       subs pid can be set few times during playback,
		       for subs language change. */
		    if(p_source->uc_params.subs_pid != ITEM_INVALID_PID)
		    {
			p_target->uc_params.subs_pid = p_source->uc_params.subs_pid;
			p_target->uc_params.uc_params_bitmask |= i;
		    }
		    else
		    {
			p_target->uc_params.uc_params_bitmask &= ~i;
		    }
		}
		break;
	    case E_UC_PARAM_TYPE_SUBS_OFFSET:
		if (p_source->uc_params.uc_params_bitmask & i)
		{
		    p_target->uc_params.subs_offset = p_source->uc_params.subs_offset;
		    p_target->uc_params.uc_params_bitmask |= i;
		}
		break;
	    case E_UC_PARAM_TYPE_AUDIO_OFFSET:
		if (p_source->uc_params.uc_params_bitmask & i)
		{
		    p_target->uc_params.audio_offset = p_source->uc_params.audio_offset;
		    p_target->uc_params.uc_params_bitmask |= i;
		}
		break;
	    case E_UC_PARAM_TYPE_DLNA_CONTENT_FORMAT:
		if (p_source->uc_params.uc_params_bitmask & i)
		{
		    p_target->uc_params.p_dlna_content_format = p_source->uc_params.p_dlna_content_format;
		    p_target->uc_params.uc_params_bitmask |= i;
		}
		break;
	    case E_UC_PARAM_TYPE_DURATION:
		if(p_source->uc_params.uc_params_bitmask & i)
		{
		    p_target->uc_params.duration = p_source->uc_params.duration;
		    p_target->uc_params.uc_params_bitmask |= i;
		}
		break;
	    case E_UC_PARAM_TYPE_BITRATE:
		if (p_source->uc_params.uc_params_bitmask & i)
		{
		XDEBUG_WARN1_2("Merging the bitrate target = %d, source = %d",p_target->uc_params.bitrate, p_source->uc_params.bitrate);
		    p_target->uc_params.bitrate = p_source->uc_params.bitrate;
		    p_target->uc_params.uc_params_bitmask |= i;
		}
		break ;
	    case E_UC_PARAM_TYPE_RESOLUTION:
		if (p_source->uc_params.uc_params_bitmask & i)
		{
		    p_target->uc_params.resolution = p_source->uc_params.resolution;
		    p_target->uc_params.uc_params_bitmask |= i;
		}
		break;
	    case E_UC_PARAM_TYPE_STREAM_TM_CAPS:
		if (p_source->uc_params.uc_params_bitmask & i)
		{
		    p_target->uc_params.stream_tm_capabilites =
			p_source->uc_params.stream_tm_capabilites;
		    p_target->uc_params.uc_params_bitmask |= i;
		}
		break;
	    default:
		MS_ASSERT_ZERO("Unknown UC_PARAM_TYPE");
		break;
	}
    } /* for */

}

/*---------------------------------------------------------------------------*/
XBOOL ITEM::CanDoAction(_in_ uint32_t     action_id)
/*!<
  \Description: Returns XTRUE if the action can be done. XFALSE otherwise.
  The action cannot be done if the state of the connection is not correct,
  if some parameters are missing or if the action has already been done.
  \Parameters:
  \- p_this : Pointer to this item
  \- action_id : ID of the action.
  \Returns: XTRUE if the action can be done. XFALSE otherwise.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("CanDoAction");

    unsigned int i;
    unsigned int j;
    XBOOL has_already_been_done ;
    XBOOL has_required_params;
    XBOOL has_required_xcon_state;

    XDEBUG_TRACE1_1("action=%s", ItemActionIDToString(m_xcon_type, action_id));

    for (i=0 ; i<NUM_OPERATIONS ; ++i)
    {
	/* find the rules for the current xcon type */
	if (ItemOperations[i].xcon_type == m_xcon_type)
	{
	    for (j=0 ; j<MAX_ACTIONS_PER_XCON_TYPE ; ++j)
	    {
		/* find the rule for the given action id */
		if (ItemOperations[i].ops[j].action_id == action_id)
		{
		    /* check if action was already done */
		    has_already_been_done = XBOOLIFY(
			ItemOperations[i].ops[j].outcome_id &
			m_xcon_state_bit_map);

		    /* check if we have the required params */
		    has_required_params = XBOOLIFY(
			(ItemOperations[i].ops[j].required_params_bit_map &
			 m_params.params_bit_mask) ==
			ItemOperations[i].ops[j].required_params_bit_map);

		    /* check if we have the required state */
		    has_required_xcon_state = XBOOLIFY(
			(ItemOperations[i].ops[j].required_states_bit_map &
			 m_xcon_state_bit_map) ==
			ItemOperations[i].ops[j].required_states_bit_map);

		    XDEBUG_TRACE2_3("!has_already_been_done=%s, "
				    "has_required_params=%s, "
				    "has_required_xcon_state=%s",
				    XBOOL_TO_STRING(!has_already_been_done),
				    XBOOL_TO_STRING(has_required_params),
				    XBOOL_TO_STRING(has_required_xcon_state));

		    MS_ASSERT(!has_already_been_done);
		    MS_ASSERT(has_required_params);
		    MS_ASSERT(has_required_xcon_state);

		    return
			 XBOOLIFY((!has_already_been_done) &&
			 has_required_params &&
			 has_required_xcon_state);
		}
	    }
	}
    }

    MS_ASSERT_ZERO("Did not find action in ItemOperations");
    return XFALSE;
}



/*---------------------------------------------------------------------------*/
XBOOL ITEM::CanUndoAction(_in_ uint32_t     action_id)
/*!<
  \Description: Returns XTRUE if the action can be undone. XFALSE otherwise.
  An action cannot be undone, if after undoing it, the item would enter an
  impossible state, were action that require a certain state are already done.
  \Parameters:
  \- p_this : Pointer to this item
  \- action_id : ID of the action to undo.
  \Returns: XTRUE if the action can be undone. XFALSE otherwise.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("CanUndoAction");

    unsigned int i;
    unsigned int j;
    uint32_t outcome_id = ActionIDToOutcomeID(m_xcon_type, action_id);

    for (i=0 ; i<NUM_OPERATIONS ; ++i)
    {
	/* find the rules for the current xconnection type */
	if (ItemOperations[i].xcon_type == m_xcon_type)
	{
	    for (j=0 ; j<MAX_ACTIONS_PER_XCON_TYPE ; ++j)
	    {
		if ((ItemOperations[i].ops[j].action_id != action_id) &&
		    (ItemOperations[i].ops[j].outcome_id & m_xcon_state_bit_map) &&
		    (ItemOperations[i].ops[j].required_states_bit_map & outcome_id))
		{
		    /* We found an action that was done at required the given
		       action to be done - If we undo the given action we
		       will reach an unstable state - we therefore cannot
		       undo the given action */
		    XDEBUG_WARN1_2(
			"-MS_API_ITEM- First undo action: %s before undoing"
			" action %s",
			ItemActionIDToString(m_xcon_type,
					     ItemOperations[i].ops[j].action_id),
			ItemActionIDToString(m_xcon_type,
					     action_id));
		    return XFALSE;
		}
	    }
	}
    }

    /* we did not find a reason not to undo the action - we therefore
       can undo it */
    return XTRUE;
}

/*---------------------------------------------------------------------------*/
XBOOL ITEM::NeedToUndoAction(_in_ uint32_t     action_id)
/*!<
  \Description: Returns true if the given action needs to be undone.
  \Parameters:
  \- p_this : Pointer to this item
  \- action_id : Id of the action to query.
  \Returns: true if the given action needs to be undone.
  \*---------------------------------------------------------------------------*/
{

    uint32_t outcome_id;
    XBOOL ret_val = XFALSE;
    outcome_id = ActionIDToOutcomeID(m_xcon_type, action_id);
    if ( 0 != outcome_id)
    {
	    ret_val = XBOOLIFY(m_xcon_state_bit_map & outcome_id);
    }
    else
    {
	    ret_val = XTRUE ;
    }
    return ret_val ;
}

/*---------------------------------------------------------------------------*/
void ITEM::DoAction(_in_ uint32_t     action_id)
/*!<
  \Description: Does the given action ID. An action can be done by:
  1. Calling the assigned action handler
  2. Running the assigned graph ID
  3. Both options.
  \Parameters:
  \- p_this : Pointer to this item
  \- action_id : Id of the action to do..
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DoAction");

    ACTION_HANDLER action_handler = ActionIDToActionHandler(m_xcon_type, action_id);
    uint32_t graph_id = ActionIDToGraphID(m_xcon_type, action_id);
    uint32_t graph_index;


    /*
       there should only be either action handler or graph.
       If both are used, the action fsm will need an update to handler error cases.
       For example it must handle:
       If the job handler is first called and there's an error during job handler -
       then the graph should not be undone
       If the job handler is first called and there's an error during the graph -
       then the graph should be undone and the job handler should be undone

       For now only one either graph or job handler is good enough
    */
    MS_ASSERT(
	((action_handler != NULL) && (graph_id == MS_GRAPH_ID_INVALID)) ||
	((action_handler == NULL) && (graph_id != MS_GRAPH_ID_INVALID)));

    /* If an action handler was defined - call it */
    if (action_handler != NULL)
    {
	/* ask action handler to do the action */
	action_handler(this, action_id, XTRUE);
    }

    /* If a graph is defined - run it */
    if (graph_id != MS_GRAPH_ID_INVALID)
    {
	/* Init and run the proper graph for this action */
	graph_index = ActionIDToGraphIndex(m_xcon_type, action_id);
	XDEBUG_TRACE2_2("Doing action:%s by running graph %s",
			ItemActionIDToString(m_xcon_type, action_id),
			MS_GraphIDToString(graph_id));
	GRAPH_ENGINE::InitGraph(
	    &m_graphs[graph_index],
	    MS_GetGraphDescription(graph_id),
	    this,
	    GraphInfoCallback,
	    GraphEngineJobCallback);
	m_current_graph_index = graph_index;
	DoGraph(graph_index);
    }

    MS_ASSERT((action_handler != NULL) ||
	      (graph_id != MS_GRAPH_ID_INVALID));
}

/*---------------------------------------------------------------------------*/
void ITEM::UndoAction(_in_ uint32_t     action_id)
/*!<
  \Description: Undoes the given action ID. An action can be undone by:
  1. Calling the assigned action handler
  2. Running the assigned graph ID
  3. Both options.
  \Parameters:
  \- p_this : Pointer to this item.
  \- action_id : Id of the action to undo.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("UndoAction");

    ACTION_HANDLER action_handler;
    uint32_t graph_index;
    uint32_t graph_id;

    /* If an action handler was defined - call it */
    action_handler = ActionIDToActionHandler(m_xcon_type, action_id);
    if (action_handler != NULL)
    {
	/* ask action handler to do the action */
	action_handler(this, action_id, XFALSE);
    }

    graph_id = ActionIDToGraphID(m_xcon_type, action_id);
    if (graph_id != MS_GRAPH_ID_INVALID)
    {

	XDEBUG_TRACE2_2(
	    "Undoing action:%s by undoing graph %s",
	    ItemActionIDToString(m_xcon_type, action_id),
	    MS_GraphIDToString(ActionIDToGraphID(m_xcon_type, action_id)));

	/* undo the graph for this action */
	graph_index = ActionIDToGraphIndex(m_xcon_type, action_id);
	m_current_graph_index = graph_index;
	UndoGraph(graph_index);
    }
}

/*---------------------------------------------------------------------------*/
void ITEM::DoGraph(
    _in_ uint32_t     graph_index)
{
    SetItemRunningJobs(this);
    GRAPH_ENGINE::DoGraph(&m_graphs[graph_index]);
}


/*---------------------------------------------------------------------------*/
void ITEM::UndoGraph(
    _in_ uint32_t     graph_index)
{
    SetItemRunningJobs(this);
    GRAPH_ENGINE::UndoGraph(&m_graphs[graph_index]);
}


/*---------------------------------------------------------------------------*/
void ITEM::SetItemRunningJobs(_in_ ITEM *p_item_running_jobs)
/*!<
  \Description: set item running jobs for the needed filters .
  \Parameters:
  \- p_this: Pointer to the item.
  \Returns:
  \*---------------------------------------------------------------------------*/
{
#ifdef ENABLE_PVR
    BUFFERPUMP_FILTER *p_bufferpump = NULL;
    REMUX_FILTER *p_remux;
#endif
#ifdef ENABLE_STREAM_TO_NETWORK
# ifdef MS_FUSION_LEGACY_SUPPORTED
    DESCRAMBLER_FILTER *p_descrambler;
# endif
#endif
#ifdef ENABLE_STREAM_TO_NETWORK
    HUB_FILTER *p_hub;
#ifdef ENABLE_TRANSCODING
	TRANSCODER_FILTER *p_transcoder;
#endif /* ENABLE_TRANSCODING */

#endif /*  ENABLE_STREAM_TO_NETWORK */

    /* @todo - Since display filter is shared, it must be told which item is
       performing jobs. In the item per chain will be replaced by a filter API
       to perform jobs (with callback). This change is not done today because
       it will require changes on all filters */
    if (m_p_display_filter)
    {
	m_p_display_filter->SetItemRunningJobs(p_item_running_jobs);
    }

#ifdef ENABLE_PVR
    if (m_xcon_type == MS_XCON_TYPE_PLAY_USER_CONTENT)
    {
#ifdef MS_ENABLE_PLAY_FROM_NON_TS
	m_p_vid_buffer_pump->SetItemRunningJobs(p_item_running_jobs);
	m_p_aud_buffer_pump->SetItemRunningJobs(p_item_running_jobs);
	m_p_sub_buffer_pump->SetItemRunningJobs(p_item_running_jobs);
#endif
    }
    else
    {
    /* buffer pump is now a shared filter */
    p_bufferpump = (BUFFERPUMP_FILTER*)GetFilter(E_MS_FILTER_TYPE_BUFFERPUMP);
    if(p_bufferpump)
    {
        p_bufferpump->SetItemRunningJobs(p_item_running_jobs);
    }
    }
    /* AKATZ, do we prefer to hold p_remux in item directly instead of using ITEM_GetFilter ? */
    p_remux = (REMUX_FILTER*)GetFilter(E_MS_FILTER_TYPE_REMUX);
    if(p_remux)
    {
	p_remux->SetItemRunningJobs(p_item_running_jobs);
    }
#endif //ENABLE_PVR

#ifdef ENABLE_STREAM_TO_NETWORK
# ifdef MS_FUSION_LEGACY_SUPPORTED
    p_descrambler = (DESCRAMBLER_FILTER*)GetFilter(E_MS_FILTER_TYPE_DESCRAMBLER);
    if(p_descrambler)
    {
	p_descrambler->SetItemRunningJobs(p_item_running_jobs);
    }
# endif
    p_hub = (HUB_FILTER*)GetFilter(
	E_MS_FILTER_TYPE_HUB);
    if(p_hub)
    {
	p_hub->SetItemRunningJobs(p_item_running_jobs);
    }
#ifdef ENABLE_TRANSCODING
	p_transcoder = (TRANSCODER_FILTER*)GetFilter(E_MS_FILTER_TYPE_TRANSCODER);
    if(p_transcoder)
	{
		p_transcoder->SetItemRunningJobs(p_item_running_jobs);
	}
#endif /* ENABLE_TRANSCODING */

#endif /*  ENABLE_STREAM_TO_NETWORK */

}

/*---------------------------------------------------------------------------*/
uint32_t ITEM::GetInitialXconState()
/*!<
  \Description: Returns the initial xconnection state for the given item.
  \Parameters:
  \- p_this: Pointer to the item.
  \Returns: the initial xconnection state for the given item.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GetInitialXconState");

    unsigned int i;

    for (i=0 ; i<NUM_OPERATIONS ; ++i)
    {
	/* find the rules for the current xcon type */
	if (ItemOperations[i].xcon_type == m_xcon_type)
	{
	    /* return the initial state */
	    return ItemOperations[i].initial_state;
	}
    }

    MS_ASSERT_ZERO("Could not find xconnection");
    return 0; /* zero is always the invalid state */
}

/*---------------------------------------------------------------------------*/
ACTION_HANDLER ITEM::ActionIDToActionHandler(
    _in_ MS_XCON_TYPE xcon_type,
    _in_ uint32_t     action_id)
/*!<
  \Description: Returns the action handler that is being used to do and undo
  the given action id in the given xcon type.
  \Parameters:
  \- xcon_type : the xcon type.
  \- action_id : Id of the action in the given xcon type.
  \Returns: the action handler that is being used to do and undo the
  given action id in the given xcon type.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ActionIDToActionHandler");

    unsigned int i;
    unsigned int j;

    for (i=0 ; i<NUM_OPERATIONS ; ++i)
    {
	/* find the rules for the current xcon type */
	if (ItemOperations[i].xcon_type == xcon_type)
	{
	    for (j=0 ; j<MAX_ACTIONS_PER_XCON_TYPE ; ++j)
	    {
		/* find the rule for the given action id */
		if (ItemOperations[i].ops[j].action_id == action_id)
		{
		    /* return the action handler - may be NULL
		       if there's no action handler */
		    return ItemOperations[i].ops[j].action_handler;
		}
	    }
	}
    }

    MS_ASSERT_ZERO("Could not find action");
    return NULL;
}


/*---------------------------------------------------------------------------*/
uint32_t ITEM::ActionIDToGraphIndex(
    _in_ MS_XCON_TYPE xcon_type,
    _in_ uint32_t     action_id)
/*!<
  \Description: Returns the index of the graph that is being used to do and
  undo the given action id in the given xcon type.
  \Parameters:
  \- xcon_type : the xcon type.
  \- action_id : Id of the action in the given xcon type.
  \Returns: the index of the graph that is being used to do and undo the
  given action id in the given xcon type.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ActionIDToGraphIndex");

    unsigned int i;
    unsigned int j;

    for (i=0 ; i<NUM_OPERATIONS ; ++i)
    {
	/* find the rules for the current xcon type */
	if (ItemOperations[i].xcon_type == xcon_type)
	{
	    for (j=0 ; j<MAX_ACTIONS_PER_XCON_TYPE ; ++j)
	    {
		/* find the rule for the given action id */
		if (ItemOperations[i].ops[j].action_id == action_id)
		{
		    /* the graph that should be used is the j'th graph */
		    return j;
		}
	    }
	}
    }

    MS_ASSERT_ZERO("Could not find action");
    return 0;
}



/*---------------------------------------------------------------------------*/
uint32_t ITEM::ActionIDToGraphID(
    _in_ MS_XCON_TYPE xcon_type,
    _in_ uint32_t     action_id)
/*!<
  \Description: Returns the graph ID that is used to do and undo the given
  action ID.
  \Parameters:
  \- p_this : Pointer to this item
  \- action_ID : The ID of the action.
  \Returns: the graph ID that is used to do and undo the given action ID.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ActionIDToGraphID");
    unsigned int i;
    unsigned int j;

    for (i=0 ; i<NUM_OPERATIONS ; ++i)
    {
	/* find the rules for the current xcon type */
	if (ItemOperations[i].xcon_type == xcon_type)
	{
	    for (j=0 ; j<MAX_ACTIONS_PER_XCON_TYPE ; ++j)
	    {
		/* find the rule for the given action id */
		if (ItemOperations[i].ops[j].action_id == action_id)
		{
		    XDEBUG_TRACE2_2(
			"Action:%s can be achieved by running graph:%s",
			ItemActionIDToString(xcon_type, action_id),
			MS_GraphIDToString(ItemOperations[i].ops[j].graph_id));

		    /* return the graph ID */
		    return ItemOperations[i].ops[j].graph_id;
		}
	    }
	}
    }

    MS_ASSERT_ZERO("Could not find graph ID for action");
    return MS_GRAPH_ID_INVALID;
}



/*---------------------------------------------------------------------------*/
uint32_t ITEM::ActionIDToOutcomeID(
    _in_ MS_XCON_TYPE xcon_type,
    _in_ uint32_t     action_id)
/*!<
  \Description: Return the outcome ID of the given action ID
  \Parameters:
  \- p_this : Pointer to this item
  \- action_id : ID of the action
  \Returns: the outcome ID of the given action ID
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ActionIDToOutcomeID");
    unsigned int i;
    unsigned int j;

    for (i=0 ; i<NUM_OPERATIONS ; ++i)
    {
	/* find the rules for the current xcon type */
	if (ItemOperations[i].xcon_type == xcon_type)
	{
	    for (j=0 ; j<MAX_ACTIONS_PER_XCON_TYPE ; ++j)
	    {
		/* find the rule for the given action id */
		if (ItemOperations[i].ops[j].action_id == action_id)
		{
		    XDEBUG_TRACE2_2(
			"Action:%s has outcome:%s",
			ItemActionIDToString(xcon_type, action_id),
			ItemXconStateToString(
			    xcon_type,
			    ItemOperations[i].ops[j].outcome_id));
		    /* return the outcome id */
		    return ItemOperations[i].ops[j].outcome_id;
		}
	    }
	}
    }

    MS_ASSERT_ZERO("Could not find graph ID for action");
    return 0; /* 0 is invalid state */
}




/* --------------------- BEGIN PVR ALSO FUNCTIONS ---------------------------- */

#ifdef ENABLE_PVR

/*---------------------------------------------------------------------------*/
void ITEM::HandleProcessHttpGetRequestJob(JOB_OPERATION   operation)
/*!<
  \Description: Handles the MS_JOB_ID_PROCESS_HTTP_GET_REQUEST job
  \Parameters:
  \- p_this : Pointer to the item.
  \- operation : determines whether the caller request to do or undo the job
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleProcessHttpGetRequestJob");
#ifdef ENABLE_STREAM_TO_NETWORK
    REQUEST_INFO request_info;
#endif

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    if (m_is_horizontal_client == true)
	    {
#ifdef ENABLE_STREAM_TO_NETWORK
		if (m_was_process_get_request_job_called == false)
		{
		    m_was_process_get_request_job_called = true;

		    if ((m_params.params_bit_mask &
			 (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS) &&
			(m_params.net_descriptors.net_params_bit_mask &
			 (uint32_t)E_ITEM_NET_PARAM_TYPE_DATA_SOCKET_INFO))
		    {
			XDEBUG_TRACE1_0("Start processing the GET request");
			request_info.receive_type = E_REQUEST_RECEIVE_TYPE_HTTPSERVER;
			request_info.u.handle = m_params.net_descriptors.data_socket_info.http_server_handle;
			request_info.method_type = E_NETWORK_REQ_METHOD_TYPE_GET;
			if (m_xcon_type != MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET)
			{
			    request_info.should_support_speed_change = true;
			}
			else /* trick mode isn't suported in transcoding */
			{
			    request_info.should_support_speed_change = false;
			}
			ProcessHorizontalClientRequest(&request_info, ProcessHttpGetRequestJobDone, this);
		    }
		    else
		    {
			XDEBUG_TRACE1_0("assuming Head arrives before any GET request. Skip processing of GET request.");
			JobDone(MS_JOB_ID_PROCESS_HTTP_GET_REQUEST, MS_STATUS_OK);
		    }
		}
		else /* m_was_process_get_request_job_called true --> do nothing */
		{
		    /*
		       This case is possible because, as part of WP2671, PROCESS_HTTP_GET_REQUEST is called on both:
		       1. PREPARE_MDI action - for the first request.
		       2. START_BUFFERING_GET_REQUEST action - for additional requests.
		       When first request is processed on PREPARE_MDI, we don't want to reprocess it when
		       START_BUFFERING_GET_REQUEST is called, so we just ignore it. see CQ1586747.
		    */
		    XDEBUG_WARN1_0("PROCESS_HTTP_GET_REQUEST do operation was already called. Ignoreing");
		    JobDone(MS_JOB_ID_PROCESS_HTTP_GET_REQUEST, MS_STATUS_OK);
		}
#endif
	    }
	    else /* m_is_horizontal_client = false --> do nothing */
	    {
		XDEBUG_TRACE1_0("not case of horizontal client. do nothing");
		JobDone(MS_JOB_ID_PROCESS_HTTP_GET_REQUEST, MS_STATUS_OK);
	    }
	    break;

	case E_JOB_OPERATION_UNDO:
	    if (m_is_horizontal_client == true)
            {
#ifdef ENABLE_STREAM_TO_NETWORK
		/*
		   When handling GET request from horizontal client, response can be sent on the following stages:
		   1. On Prepare, when the request's processing results with error. in this case error response will be sent.
		   2. On Run, when first ReadNeeded arrives to netdest. in this case response ok will be sent (and then the data).

		   If the request was processed successfully, but for some reason the media connection was closed before reaching
		   stage 2, we still need to make sure that response will be sent to the client:
		   1. if the network connection was already opened (OPEN_HORIZONTAL_NET_CONNECTION job), netdest is responsible
		      to send the response before closing the connection.
		   2. else, the response will be sent here!

		   Possible reasons for closing the media connection:
		   1. MS raise fatal error before reaching Run (e.g. disk eror).
		   2. client request for audio/video only service which is not supported. In this case the upper layer will
		      close the connection before reaching Run.
		*/
		XDEBUG_TRACE1_0("undo - reset flag and send response to the client if wasn't sent yet");
		if ((m_params.params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS) &&
		    (m_params.net_descriptors.net_params_bit_mask & (uint32_t)E_ITEM_NET_PARAM_TYPE_DATA_SOCKET_INFO))
		{
		    XDEBUG_WARN1_0("response was not yet sent to the client. sending ERR_GONE response");
		    HTTP_NET_LAYER::SendErrorAndClose(m_params.net_descriptors.data_socket_info.http_server_handle,
						      m_params.net_descriptors.data_socket_info.socket_fd,
						      MS_STATUS_NETWORK_IP_ERR_GONE);
		    /* clear data socket info param */
		    m_params.net_descriptors.net_params_bit_mask &= ~((uint32_t)E_ITEM_NET_PARAM_TYPE_DATA_SOCKET_INFO);
		    memset(&m_params.net_descriptors.data_socket_info, 0, sizeof(HTTP_SOCKET_INFO));
		}
		m_was_process_get_request_job_called = false;
#endif
	    }
	    JobUndone(MS_JOB_ID_PROCESS_HTTP_GET_REQUEST);
	    break;

	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void ITEM::HandleConfigureInitialPositioningJob(JOB_OPERATION   operation)
/*!<
  \Description: Handles the MS_JOB_ID_CONFIGURE_INITIAL_POSITIONING job
  \Parameters:
  \- p_this : Pointer to the item.
  \- operation : determines whether the caller request to do or undo the job
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleConfigureInitialPositioningJob");

    XBOOL is_tpid_monitoring_supported;
    uint32_t max_reverse_injection_size;
    SMOOTH_REVERSE_OVERLAP overlap_mode;

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    if(m_p_display_filter != NULL)
	    {
		m_p_display_filter->GetCaps(&is_tpid_monitoring_supported,
			    &max_reverse_injection_size,
			    &overlap_mode);
	    }
	    else
	    {
		XDEBUG_TRACE1_0("as we dont' have display filter in this chain , set reverse injection and overlap to invalid");
		is_tpid_monitoring_supported = XFALSE;
		max_reverse_injection_size  = 0 ;
		overlap_mode = SMOOTH_REVERSE_OVERLAP_INVALID;
	    }

	    if (m_is_horizontal_client)
	    {
#ifdef ENABLE_STREAM_TO_NETWORK
		XDEBUG_TRACE1_0("DecideGetPositionMethod via gw_to_horizon_transition_controller");
		m_gw_to_horizon_transition_controller.DecideGetPositionMethod(
		    (XBOOL)((m_meta_features_bitmask & (XULONG)MS_META_FEATURE_PTS_INDEXING)),
		    is_tpid_monitoring_supported,
		    max_reverse_injection_size,
		    overlap_mode);
#endif /* ENABLE_STREAM_TO_NETWORK */
	    }
	    else
	    {
		m_p_transition_controller->DecideGetPositionMethod(
		    (XBOOL)((m_meta_features_bitmask & (XULONG)MS_META_FEATURE_PTS_INDEXING)),
		    is_tpid_monitoring_supported,
		    max_reverse_injection_size,
		    overlap_mode);
	    }

#ifdef MS_ENABLE_PLAY_FROM_NON_TS

	    XDEBUG_TRACE1_2("speed=%d, position=%d", m_params.speed, MSUTILS::XI64Low(&m_params.pos.time_pos));
	    if(m_xcon_type == MS_XCON_TYPE_PLAY_USER_CONTENT)
	    {
		m_user_content_transition_controller->PrepareInitialStrategy(
		    m_params.speed,
		    m_position_time64,
		    m_position_ref_point,
		    PrepareInitialStrategyDone);
	    }
	    else
	    {
#endif
/* @hack KATZ, the entire define and ifdef part should be remove, once the server listen to PSI object*/
#ifdef MS_TEST_HOOKS_ENABLED

		if((m_xcon_type == MS_XCON_TYPE_PLAYBACK_TO_NETWORK) ||
                   (m_xcon_type == MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK) ||
		   (m_xcon_type == MS_XCON_TYPE_LIVE_TO_NET))
		{
		    /* AKATZ @hack, as we don't get the SCI from the interactive in case of PbToNet*/
		    m_params.params_bit_mask |=
			(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED |
			(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ENCODING |
			(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_PID;

		    m_params.is_video_added = XTRUE;
		    m_params.video_enc_type = E_ITEM_VIDEO_ENCODING_TYPE_MPEG2;
		    m_params.video_pid = (uint16_t)513;

		    m_params.params_bit_mask |=
			(uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED |
			(uint32_t)E_ITEM_PARAM_TYPE_AUDIO_PID;
		    m_params.is_audio_added = XTRUE;
		    m_params.audio_pid = (uint16_t)641;

		}
#endif /* MS_TEST_HOOKS_ENABLED */

		if (m_is_horizontal_client)
		{
#ifdef ENABLE_STREAM_TO_NETWORK
		    XDEBUG_TRACE1_0("PrepareInitialStrategy via gw_to_horizon_transition_controller");
		    m_gw_to_horizon_transition_controller.PrepareInitialStrategy(
			m_params.speed,
			m_position_time64,
			m_position_ref_point,
			PrepareInitialStrategyDone);
#endif /* ENABLE_STREAM_TO_NETWORK */
		}
		else
		{
			/* Prepare the transition controller with the initial strategy */
			m_p_transition_controller->PrepareInitialStrategy(
			m_params.speed,
				m_position_time64,
				m_position_ref_point,
				PrepareInitialStrategyDone);
		}
#ifdef MS_ENABLE_PLAY_FROM_NON_TS
	    }
#endif
	    break;

	case E_JOB_OPERATION_UNDO:
	    MS_ASSERT_ZERO("This job does not require undo");
	    break;

	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

/**
 * @brief Callback from the transition controller when prepare initial strategy is done
 *
 * @param p_this Pointer to this item
 * @param ms_status Result of the opreation
 *
 */
void ITEM::PrepareInitialStrategyDone(_in_ ITEM        *p_this,
					_in_ MS_STATUS   ms_status)
{
    GRAPH_ENGINE::JobDone(&p_this->m_graphs[p_this->m_current_graph_index],
			MS_JOB_ID_CONFIGURE_INITIAL_POSITIONING,
			ms_status);
}

/**
 * @brief Callback when processing the get request is done
 *
 * @param p_this Pointer to this item
 * @param ms_status Result of the opreation
 *
 */
#ifdef ENABLE_STREAM_TO_NETWORK
void ITEM::ProcessHttpGetRequestJobDone(
    _in_ MS_STATUS ms_status,
    _in_ void * p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ProcessHttpGetRequestJobDone");
    ITEM*       p_this = (ITEM*)p_user_data;

    XDEBUG_TRACE1_2("xcon = %d. process request done. status = %s", p_this->GetXconnection(),
		    MS_COMMON::StatusToString(ms_status));
    if (MS_STATUS_OK != ms_status)
    {
	XDEBUG_ERR1_2("xcon = %d. process request result with error %s", p_this->GetXconnection(),
                      MS_COMMON::StatusToString(ms_status));
        MS_ASSERT_ZERO("Failed to process the request. send error response to client and close socket."
		       "reconnection timer will be set on run operation");
	HTTP_NET_LAYER::SendErrorAndClose(p_this->m_params.net_descriptors.data_socket_info.http_server_handle,
					  p_this->m_params.net_descriptors.data_socket_info.socket_fd,
					  ms_status);
	/* clear data socket info param */
	p_this->m_params.net_descriptors.net_params_bit_mask &= ~((uint32_t)E_ITEM_NET_PARAM_TYPE_DATA_SOCKET_INFO);
	memset(&p_this->m_params.net_descriptors.data_socket_info, 0, sizeof(HTTP_SOCKET_INFO));
    }

    /* return status ok as we don't want to fail start buffer graph.
       on run graph we will set timer to client reconnection
       (see HandleSetHorizontalReconnectionMonitorJob) */
    GRAPH_ENGINE::JobDone(&p_this->m_graphs[p_this->m_current_graph_index],
			MS_JOB_ID_PROCESS_HTTP_GET_REQUEST,
			MS_STATUS_OK);
}
#endif
/*---------------------------------------------------------------------------*/
void ITEM::HandleConfigureTpidMonitorJob(JOB_OPERATION   operation)
/*!<
  \Description: Handles the MS_JOB_ID_CONFIGURE_TPID_MONITOR job
  \Parameters:
  \- p_this : Pointer to the item.
  \- operation : determines whether the caller request to do or undo the job
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleConfigureTpidMonitorJob");

    switch (operation)
    {
	case E_JOB_OPERATION_DO:

	    /* Prepare the transition controller with the initial strategy */
	    m_p_transition_controller->ConfigureTpidMonitor(ConfigureTpidMonitorComplete);
	    break;

	case E_JOB_OPERATION_UNDO:
	    MS_ASSERT_ZERO("This job does not require undo");
	    break;

	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
/**
 * @brief Callback from the transition controller when prepare initial strategy is done
 *
 * @param p_this Pointer to this item
 * @param ms_status Result of the opreation
 *
 */
void ITEM::ConfigureTpidMonitorComplete(_in_ void        *p_user_data,
					  _in_ MS_STATUS   ms_status)
{
    ITEM *p_this = (ITEM*)p_user_data;

    GRAPH_ENGINE::JobDone(&p_this->m_graphs[p_this->m_current_graph_index],
			MS_JOB_ID_CONFIGURE_TPID_MONITOR,
			ms_status);
}


/*---------------------------------------------------------------------------*/
void ITEM::HandleOpenMetadata4RecordJob(
    JOB_OPERATION   operation)
/*!<
  \Description: Handles the MS_JOB_ID_OPEN_METADATA_FOR_RECORD job.
  \Parameters:
  \- operation: the type of the operation (do/undo).
  \- p_user_data : Pointer to the item
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleOpenMetadata4RecordJob");

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    DoOpenMetadata4RecordJob();
	    break;
	case E_JOB_OPERATION_UNDO:
	    UndoOpenMetadata4RecordJob();
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid operatino");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void ITEM::DoOpenMetadata4RecordJob()
/*!<
  \Description: Open Metadata for record job implementation
  This function should be a run job.
  \Parameters:
  \Temporal Properties: Asynchronous, Long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DoOpenMetadata4RecordJob");

    DEST_QUERY              query;
    XI64                    file_size64;
    XI64                    packet_size64;
    XI64                    append_offset64;
    ITEM_VARIABLE           item_variable;
/*     MS_DEST_PUSH *p_dest_push; */

    /* get the file name */
    GetVariable(E_ITEM_VAR_TYPE_DEST_FILE_NAME,
		&item_variable);

    /* After BDL, this might not be defined */
    MS_ASSERT(item_variable.u.dest_file.p_name != NULL);

    /* extract directory from file name */
    /* Note: in fusion dir is ignored */
    MSUTILS::GetDirName(item_variable.u.dest_file.p_name, m_recording_dir);

    /* determine whether this file is append or new */
    memset (&item_variable, 0, sizeof(item_variable));
    GetVariable(E_ITEM_VAR_TYPE_IS_APPEND_FILE,
		&item_variable);

    /* if appended recording => calculate the offset for MDI */
    if (item_variable.u.is_append_file.result)
    {
#ifdef SYSTEM_TYPE_MHA
	/* getting the file size in MHA is problematic in append mode as the
	   MW is changing the file name, so for this case there is an agreement with MDI
	   that the offset value will be 7fffffff_ffffffff */
        XI64SetLong(&append_offset64,
		    0x7fffffff,
		    0xffffffff);

#else
        query.tag = E_DEST_QUERY_TAG_FILE_SIZE;

	m_p_disk_dest->QueryProp(/* p_dest_push, */
	    NULL,
	    &query);

        /* The following calculations stands for:
	   append_offset = file_size(bytes) / packet_size
         */

        XI64Set(&file_size64,
                &(query.data.file_size_data.num_bytes));

        XI64SetLong(&packet_size64,
                0,
                MPEG_PACKET_SIZE);

        XI64Div(&append_offset64,
                &file_size64,
                &packet_size64);
#endif
    }
    else  /* NOT an appended recording => no offset */
    {
        XI64Set(&append_offset64,
                &ms_zero64);
    }

    /* for clarity:
       In legacy MDI, this call will open the mdi record session.
       The notification of session opened will arrive via MetaRecordStartNfy.
       In fusion MDI, this call will just ask MDI a context. So the MDI_SERVER
       will call internally MetaRecordStartNfy.
     */
    MDI_SERVER_OpenRecordSession(OpenMDIRecordSessionCB,
				 this,
				 (META_FILE_DIR)m_recording_dir,
				 GetXconnection(),
				 append_offset64,
				 ms_zero64);
}

/*---------------------------------------------------------------------------*/
void ITEM::OpenMDIRecordSessionCB(_in_ void                     *user_data,
				  _in_ const MDI_SERVER_INFO    *p_info)
/*!<
  \Description: MDI server start record callback function
  \Parameters:
  \- user_data: Pointer to user data
  \- p_info: Pointer to MDI server info struct
  \Temporal Properties: Synchronous, Immediate
  \Returns: MS_STATUS_OK if ok, other if error
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("OpenMDIRecordSessionCB");

    MS_STATUS        	 ms_status = MS_STATUS_OK;
    ITEM 		*p_item    = (ITEM*)user_data;
    ITEM_VARIABLE    	 item_var;

    if(p_info->ms_meta_status == MS_META_SUCCESS)
    {
        /* publish metadata context to the item */
        item_var.type = E_ITEM_VAR_TYPE_MD_CONTEXT;
        item_var.u.metadata_context.context = p_info->meta_context;
        p_item->SetVariable(&item_var);
    }
    else  /* MDI_SERVER_OpenRecordSession failed */
    {
        XDEBUG_ERR1_1("Failed to open metadata for record. ms_meta_status=%s",
                MsMetaStatusToString(p_info->ms_meta_status));
        MS_ASSERT_ZERO("Error from MDI server: "
                "Failed to open metadata for record");
        XERR_RAISE(ms_status,
		   MS_COMMON::ConvertMdiStatus(p_info->ms_meta_status));
    }

    XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
        p_item->JobDone(MS_JOB_ID_OPEN_METADATA_FOR_RECORD, ms_status);
    }
    /* else wait for rasp notify and only then notify that the job is done */
}

/*---------------------------------------------------------------------------*/
void ITEM::UndoOpenMetadata4RecordJob()
/*!<
  \Description: Close Metadata (after record) job implementation
  \Parameters:
  \Temporal Properties: Asynchronous, Long
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    ITEM_VARIABLE item_var;

    GetVariable(E_ITEM_VAR_TYPE_MD_CONTEXT, &item_var);
    /* for clarity:
       In legacy MDI, this call will stop the record session. However, we are
       just waiting for the synchronous return before declaring jobundo.
       In fusion MDI, MDI SERVER will call the OpenMDIRecordSessionCB
       internally.
     */
    MDI_SERVER_CloseRecordSession(StopMDIRecordSessionCB,
				  this,
				  item_var.u.metadata_context.context);
}


/*---------------------------------------------------------------------------*/
void ITEM::StopMDIRecordSessionCB(_in_ void                     *user_data,
				  _in_ const MDI_SERVER_INFO    *p_info)
/*!<
  \Description: MDI server stop record callback function
  \Parameters:
  \- user_data: Pointer to user data
  \- p_info: Pointer to MDI server info struct
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("StopMDIRecordSessionCB");

    ITEM *p_item = (ITEM*)user_data;

    XDEBUG_TRACE1_1("xcon = %lu", p_item->GetXconnection());

    if(p_info->ms_meta_status != MS_META_SUCCESS)
    {
        XDEBUG_ERR2_0("Error from MDI server: "
                "Failed to close metadata after record");
        MS_ASSERT_ZERO("Error from MDI server: "
                "Failed to close metadata after record");
    }


    /*
       We can now send job undone for MS_JOB_ID_OPEN_METADATA_FOR_RECORD

       Note:

       We do not wait for stop record notification and therefore the
       remux did not register for this event at the mdi server.

       If we would have waited for this stop record nfy to close the recording
       we would get a deadlock in the case of scrambled recording.
       The problem is that only after MediaStreamer closes recording, the
       MW removes the verifier components which will close the verifier connection
       with MDI which will raise the stop record notification.

       Also note:
       MDI garuantees that after MetaStopRecord returns, the RASP is
       stopped and closed and we should not get and error openning the
       next record session.
     */
    p_item->JobUndone(MS_JOB_ID_OPEN_METADATA_FOR_RECORD);
}

/*---------------------------------------------------------------------------*/
void ITEM::MetaRecordStartNfy (_in_ META_CONTEXT    context_handle)
/*!<
  \Description: Metadata has started the record and rasp has started.
  \ NOTE: In fusion, will just indicate that mdi context has been received
  \ as MS is not the one to open the record session
  \Parameters:
  \- contextHandle: metadata recording context
  \Temporal Properties: Synchronous, Immediate
  \Returns: MS_STATUS_OK if ok, other if error
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MetaRecordStartNfy");

    ITEM            *p_item = ITEM_MGR::GetItemByMDContext(context_handle);

    XDEBUG_TRACE1_1("context = %lu", context_handle);

    if (p_item != XNULL)     /* such an item does exist */
    {
        p_item->JobDone(MS_JOB_ID_OPEN_METADATA_FOR_RECORD,
			MS_STATUS_OK);
    }
    else
    {
        MS_ASSERT_ZERO("can't find item with that context");
    }
}

#ifdef LEGACY_MDI
/*---------------------------------------------------------------------------*/
void ITEM::MetaRecordErrorNfy (_in_ META_CONTEXT    context_handle,
			       _in_ META_ERROR_TYPE error_type,
			       _in_ MS_META_STATUS  ms_meta_status,
			       _in_ META_PACKET_NUM packet_number,
			       _in_ META_TIME	      meta_time)
/*!<
  \Description: Callback function called by MDI to notify that error occured
  \Parameters:
  \- see meta_rpl.h
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MetaRecordErrorNfy");

    ITEM *p_item = ITEM_MGR::GetItemByMDContext(context_handle);

    XDEBUG_ERR1_5("context = %lu, error_type = %d, ms_meta_status = %d,"
		  " start_packet = (%#x, %d)", context_handle,
		  error_type, ms_meta_status,
		  MSUTILS::XI64Hi(&packet_number),
		  MSUTILS::XI64Low(&packet_number));

    if (p_item != XNULL)     /* such an item does exist */
    {
        p_item->FatalError(MS_COMMON::ConvertMdiStatus(ms_meta_status));
    }
    else
    {
        MS_ASSERT_ZERO("received mdi error for non-existing item");
    }
}
#endif /* LEGACY_MDI */



/*---------------------------------------------------------------------------*/
void ITEM::HandleOpenMDIPlaybackSessionJob(JOB_OPERATION   operation)
/*!<
  \Description: Handles the MS_JOB_ID_OPEN_METADATA job
  \Parameters:
  \- p_this : Pointer to the item.
  \- operation : determines whether the caller request to do or undo the job
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleOpenMDIPlaybackSessionJob");

    const char *p_file_name;
    char p_name[20];
    ITEM_VARIABLE item_var;

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    if (m_xcon_type != MS_XCON_TYPE_CLIENT_IMPORT)
	    {
	    /* get src file name */
		GetVariable(E_ITEM_VAR_TYPE_SOURCE_FILE_NAME,
			     &item_var);
	    p_file_name = item_var.u.source_file.p_name;
	    }
	    else
	    {
		/* file name is not needed for MDI in fusion! */
		strcpy(p_name, "blabla");
		p_file_name = p_name;
	    }

	    XDEBUG_TRACE2_0("about to call MDI_SERVER_OpenPlaybackSession");

	    MDI_SERVER_OpenPlaybackSession(
		MdiOpenPlaybackSessionComplete,
		this, /* user data */
		(META_FILE_DIR)p_file_name,
		GetXconnection());
	    break;
	case E_JOB_OPERATION_UNDO:
	    /* Get MD context */
	    GetVariable(E_ITEM_VAR_TYPE_MD_CONTEXT,
			     &item_var);

	    /* stop metadata playback */
	    MDI_SERVER_ClosePlaybackSession(
		MdiClosePlaybackSessionComplete,
		this, /* user data */
		item_var.u.metadata_context.context);
	    break;

	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }


}

/*---------------------------------------------------------------------------*/
void ITEM::MdiOpenPlaybackSessionComplete(
    _in_ void *                 user_data,
    _in_ const MDI_SERVER_INFO  *p_info)
/*!<
  \Description:
  \Parameters:
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MdiOpenPlaybackSessionComplete");
    MS_STATUS ms_status = MS_STATUS_OK;
    ITEM *p_this = (ITEM*)user_data;
    ITEM_VARIABLE item_var;
    ITEM_VARIABLE item_var_features;

    XDEBUG_TRACE3_0("IN");

    if (p_info->ms_meta_status == MS_META_SUCCESS)
    {
	XDEBUG_TRACE1_3("context = %d, features_bitmask = %d, features_version = %d",
			p_info->meta_context,
			p_info->u.open.features_bitmask,
			p_info->u.open.features_version);

	/* publish metadata context to the item */
	item_var.type = E_ITEM_VAR_TYPE_MD_CONTEXT;
	item_var.u.metadata_context.context = p_info->meta_context;
	p_this->SetVariable(&item_var);

	/* publish metadata features_bitmask to the item */
	item_var_features.type = E_ITEM_VAR_TYPE_MD_SUPPORTED_FEATURES;
	item_var_features.u.metadata_features.features_bitmask = p_info->u.open.features_bitmask;
	item_var_features.u.metadata_features.features_version = p_info->u.open.features_version;
	p_this->SetVariable(&item_var_features);
    }
    else
    {
	XDEBUG_ERR1_1("MetaStartPlayback failed. ms_meta_status=%s",
		      MsMetaStatusToString(p_info->ms_meta_status));
	XERR_RAISE(ms_status,
		   MS_COMMON::ConvertMdiStatus(p_info->ms_meta_status));
    }

XDEBUG_EXIT_POINT:

    p_this->JobDone(MS_JOB_ID_OPEN_METADATA,
		 ms_status);
}

/*---------------------------------------------------------------------------*/
void ITEM::MdiClosePlaybackSessionComplete(_in_ void *                 user_data,
    _in_ const MDI_SERVER_INFO  *p_info)
/*!<
  \Description:
  \Parameters:
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MdiClosePlaybackSessionComplete");

    ITEM *p_this = (ITEM*)user_data;

    XDEBUG_TRACE3_0("IN");

    if (p_info->ms_meta_status != MS_META_SUCCESS)
    {
	XDEBUG_ERR1_1("ms_meta_status = %s",MsMetaStatusToString(p_info->ms_meta_status));
	MS_ASSERT_ZERO("MetaStopPlayback failed");
    }

    p_this->JobUndone(MS_JOB_ID_OPEN_METADATA);
    return;
}

/*---------------------------------------------------------------------------*/
void ITEM::HandleSetMDIInitialPlaybackTimeJob(JOB_OPERATION   operation)
/*!<
  \Description: Handles the MS_JOB_ID_SET_MDI_INITIAL_PLAYBACK_TIME job
  \Parameters:
  \- p_this : Pointer to the item.
  \- operation : determines whether the caller request to do or undo the job
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSetMDIInitialPlaybackTimeJob");
    MS_STATUS ms_status = MS_STATUS_OK;

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    /*
	      set the initial playback time on MDI. This should cause
	      MDI to raise the initial PMT which will continue the MS client
	      to continue configuring playback
	    */
	    SetPlaybackTime(MdiSetInitialTimeComplete);
	    break;
	case E_JOB_OPERATION_UNDO:
	    MS_ASSERT_ZERO("This job is only a do job");
	    break;

	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }

    if (ms_status != MS_STATUS_OK)
    {
	JobDone(MS_JOB_ID_SET_MDI_INITIAL_PLAYBACK_TIME,
		     ms_status);
    }
}

/*---------------------------------------------------------------------------*/
void ITEM::MdiSetInitialTimeComplete(_in_ void *                 user_data,
    _in_ const MDI_SERVER_INFO  *p_info)
/*!<
  \Description:
  \Parameters:
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MdiSetInitialTimeComplete");
    MS_STATUS ms_status = MS_STATUS_OK;

    ITEM *p_this = (ITEM*)user_data;

    if (p_info->ms_meta_status == MS_META_SUCCESS)
    {
	XDEBUG_TRACE1_0("Informed MDI of initial position");
    }
    else
    {
	XDEBUG_ERR1_1("Failed to inform MDI of initial position. "
		      "ms_meta_status=%s",
		      MsMetaStatusToString(p_info->ms_meta_status));
	XERR_RAISE(ms_status,
		   MS_COMMON::ConvertMdiStatus(p_info->ms_meta_status));
    }

XDEBUG_EXIT_POINT:
    p_this->JobDone(MS_JOB_ID_SET_MDI_INITIAL_PLAYBACK_TIME,
		 ms_status);
}


/*---------------------------------------------------------------------------*/
void ITEM::SetPlaybackTime(_in_ MDI_SERVER_OperationComplete  mdi_callback_func)
/*!<
  \Description: set MDI playback time.
  \Parameters:
  \- p_this : Pointer to the item.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SetPlaybackTime");

    ITEM_VARIABLE item_var;
    int meta_origin = (int)META_ORIGIN_RECORD_BEGIN;

    /* calculate position origin from client params bag */
    switch (m_position_ref_point)
    {
	case MS_REF_POINT_START:
	    meta_origin = (int)META_ORIGIN_RECORD_BEGIN;
	    break;
	case MS_REF_POINT_END:
	    meta_origin = (int)META_ORIGIN_END;
	    break;
	case MS_REF_POINT_CURRENT:
            /* @todo check if need to return assert here */
	    meta_origin = (int)META_ORIGIN_FORWARD;
	    break;

	case MS_REF_POINT_CURRENT_INJECTION:
	    /* CURRENT_INJECTION cannot be converted to absolute position,
	       since we did not take the injection position yet. */
	    MS_ASSERT_ZERO("Souldn't get here!");
	    break;

	case MS_REF_POINT_INVALID:
	case MS_REF_POINT_LAST:
	    XDEBUG_ERR1_3("illegal ref point in item %d, pos=[%d, %lu].",
			  m_position_ref_point,
			  MSUTILS::XI64Hi(&m_position_time64),
			  MSUTILS::XI64Low(&m_position_time64));
	    MS_ASSERT_ZERO("illegal ref point in item");
	    break;
    }

    /* get the MDI context from the item variables */
    GetVariable(E_ITEM_VAR_TYPE_MD_CONTEXT, &item_var);

    /*
      set the playback time on MDI.
      Note: in CA Hole, this should cause verifier to report to
      core if CW is ok or not.
    */
    /* @note if ref_point is illegal, the meta_origin is BEGIN
       but the position_time64 might also be corrupted...
       are we harming MDI ? */
    MDI_SERVER_MetaSetPlaybackTime(
	mdi_callback_func,
	this, /* user data */
	item_var.u.metadata_context.context,
	meta_origin,
	m_position_time64);

    return;
}

/*---------------------------------------------------------------------------*/
void ITEM::UpdatePlaybackTimeCallback(_in_ const MDI_SERVER_INFO  *p_info)
/*!<
  \Description: Callback of the call to MDI_SERVER_MetaSetPlaybackTime.
  We have to upate MDI playback time, even when not even buffering, for verifier
  to be able to raise a CW status to core, and thus start playback.
  \Parameters:
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("UpdatePlaybackTimeCallback");
    ITEM_ACTION_FSM_EVENT  event;
    MS_STATUS              ms_status = MS_STATUS_OK;
    ITEM_PARAMS            out_params;


    if (p_info->ms_meta_status == MS_META_SUCCESS)
    {
	XDEBUG_TRACE1_0("Playback time was set in MDI");
    }
    else
    {
	XDEBUG_ERR1_1("Failed to inform MDI of playback time "
		      "ms_meta_status=%s",
		      MsMetaStatusToString(p_info->ms_meta_status));
	XERR_RAISE(ms_status,
		   MS_COMMON::ConvertMdiStatus(p_info->ms_meta_status));
    }

XDEBUG_EXIT_POINT:
    /* build the out params, and inform SetPosition action is done */
    memset(&out_params, 0, sizeof(ITEM_PARAMS));
    out_params.params_bit_mask =
	(uint32_t)E_ITEM_PARAM_TYPE_POSITION;

    out_params.pos.time_pos = m_position_time64;
    out_params.pos.from_where = m_position_ref_point;
    out_params.pos.type = MS_POSITION_TYPE_BY_TIME;

    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
    event.u.done_event.result = ms_status;
    event.u.done_event.p_out_params = &out_params;
    ActionFsm(&event);
}

/*---------------------------------------------------------------------------*/
void ITEM::GetStreamInfoCallback (_in_   const MDI_SERVER_INFO   *p_info)
/*!<
  \Description: Callback to the MDI_SERVER_GetStreamInfo request.
  \Parameters:
  \- user_data: the item that issued the request.
  \- p_info: information from MDI server that contains the results.
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetStreamInfoCallback");


    ITEM_ACTION_FSM_EVENT event;
    ITEM_PARAMS out_params;

    /* TODO: Need to make sure that at this point the item is valid.
       This can be done by changing state when waiting for this callback */

    /* build the out params */
    memset(&out_params, 0, sizeof(ITEM_PARAMS));
    out_params.params_bit_mask =(uint32_t) E_ITEM_PARAM_TYPE_PACKET_SIZE;
    out_params.packet_size = p_info->u.get_stream_info_data.packet_size;

    /* fire the actino done event */
    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
    if (p_info->ms_meta_status == MS_META_SUCCESS)
    {
	event.u.done_event.result = MS_STATUS_OK;
    }
    else
    {
	MS_ASSERT_ZERO("Could not fetch packet size and encoding"
		       " type from MDI");
	event.u.done_event.result =
	    MS_COMMON::ConvertMdiStatus(p_info->ms_meta_status);
    }
    event.u.done_event.p_out_params = &out_params;
    ActionFsm(&event);
}

/*---------------------------------------------------------------------------*/
void ITEM::HandleSwitchChainJob(
    JOB_OPERATION   operation)
/*!<
  \Description: Handles the MS_JOB_ID_SWITCH_CHAIN job
  \Parameters:
  \- p_this : Pointer to the item.
  \- operation : determines whether the caller request to do or undo the job
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSwitchChainJob");

#ifdef ENABLE_DYNAMIC
    MS_SRC_PUSH *p_src_filter = NULL;

    MS_XERR_AB(operation == E_JOB_OPERATION_DO);

    /* KTAL @bug there is a bug in this function call.
       We hard-coded assume that the source filter of ESP filter
       is security, however, in other item types it can be other filters,
       as position_tracker or diagnostics.
       To be solved at:
       1. item-per-chain
       2. function ITEM GetSource that will return the exact source
          of esp in the chain. */
    if (m_xcon_type != MS_XCON_TYPE_LOCAL_LIVE)
    {
	/* at local live the source filter is null, shouldn't attach
	   source */
#if defined(ENABLE_SECONDARY_SCRAMBLING) && !defined(MS_FUSION_LEGACY_SUPPORTED)
	p_src_filter = m_p_position_tracker->SrcPushCast2SrcPush();
#else
	p_src_filter = m_p_security->SrcPushCast2SrcPush();
#endif /* ENABLE_SECONDARY_SCRAMBLING */
    }

    if (m_p_esp_filter != NULL)
    {
	m_p_esp_filter->SwitchChain(m_xcon,
				    this,
				    p_src_filter);
    }
#endif /* ENABLE_DYNAMIC */

    MS_XERR_AB(operation == E_JOB_OPERATION_DO);

    JobDone(MS_JOB_ID_SWITCH_CHAIN,
		 MS_STATUS_OK);
    return;

XDEBUG_EXIT_POINT:
    JobDone(MS_JOB_ID_SWITCH_CHAIN,
		 MS_STATUS_ERROR);
    return;
}

/*---------------------------------------------------------------------------*/
void ITEM::HandleSetSpliceInPointJob(
    JOB_OPERATION   operation)
/*!<
  \Description: Handles the MS_JOB_ID_SET_SPLICE_IN_POINT job
  \Parameters:
  \- p_this : Pointer to the item.
  \- operation : determines whether the caller request to do or undo the job
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSetSpliceInPointJob");

    MS_XERR_AB(operation == E_JOB_OPERATION_DO);

#ifdef ENABLE_DYNAMIC
    /* verify that there is in-point saved in item */
    MS_XERR_AB((m_params.params_bit_mask & E_ITEM_PARAM_TYPE_IN_POINT) != 0);

    /* setting splice point to the chain is depended on
       1. PIDs are configured (so we can know if there is audio and video)
       2. ESP source is selected (i.e. device configured), which depends on the PIDs.

       These 2 actions happen at run activity, so only if local playback is running,
       we can actually set the splice point to
       the chain. If not running, just save the splice data in item, and the run
       action should first set the splice point to the chain and then start the pumping */
    if (((m_xcon_type == MS_XCON_TYPE_LOCAL_PLAYBACK) &&
	 (m_xcon_state_bit_map &(uint32_t)E_ITEM_LOCAL_PB_STATE_PLAYING)) ||
	((m_xcon_type == MS_XCON_TYPE_LOCAL_LIVE) &&
	 (m_xcon_state_bit_map &(uint32_t)E_ITEM_LOCAL_LIVE_STATE_PLAYING)))
    {
	m_p_esp_filter->SetInPoint(&(m_params.in_point));
    }

#endif /* ENABLE_DYNAMIC */

    JobDone(
		 MS_JOB_ID_SET_SPLICE_IN_POINT,
		 MS_STATUS_OK);

    return;

XDEBUG_EXIT_POINT:
    JobDone(
		 MS_JOB_ID_SET_SPLICE_IN_POINT,
		 MS_STATUS_ERROR);
    return;
}

/*---------------------------------------------------------------------------*/
void ITEM::HandleSetSpliceOutPointJob(
    JOB_OPERATION   operation)
/*!<
  \Description: Handles the MS_JOB_ID_SET_SPLICE_OUT_POINT job
  \Parameters:
  \- p_this : Pointer to the item.
  \- operation : determines whether the caller request to do or undo the job
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSetSpliceOutPointJob");

    MS_XERR_AB(operation == E_JOB_OPERATION_DO);

#ifdef ENABLE_DYNAMIC
    /* verify that there is in-point saved in item */
    MS_XERR_AB((m_params.params_bit_mask & E_ITEM_PARAM_TYPE_OUT_POINT) != 0);

    /* setting splice point to the chain is depended on
       1. PIDs are configured (so we can know if there is audio and video)
       2. ESP source is selected (i.e. device configured), which depends on the PIDs.

       These 2 actions happen at run activity, so only if local playback is running,
       we can actually set the splice point to
       the chain. If not running, just save the splice data in item, and the run
       action should first set the splice point to the chain and then start the pumping */
    if (((m_xcon_type == MS_XCON_TYPE_LOCAL_PLAYBACK) &&
	 (m_xcon_state_bit_map &(uint32_t)E_ITEM_LOCAL_PB_STATE_PLAYING)) ||
	((m_xcon_type == MS_XCON_TYPE_LOCAL_LIVE) &&
	 (m_xcon_state_bit_map &(uint32_t)E_ITEM_LOCAL_LIVE_STATE_PLAYING)))
    {
	m_p_esp_filter->SetOutPoint(&(m_params.out_point));
    }
#endif /* ENABLE_DYNAMIC */

    JobDone(
		 MS_JOB_ID_SET_SPLICE_OUT_POINT,
		 MS_STATUS_OK);

    return;

XDEBUG_EXIT_POINT:
    JobDone(
		 MS_JOB_ID_SET_SPLICE_OUT_POINT,
		 MS_STATUS_ERROR);
    return;
}

/*---------------------------------------------------------------------------*/
void ITEM::HandleSetInitialInPointJob(
	JOB_OPERATION   operation)
/*!<
  \Description: Handles the MS_JOB_ID_SET_INITIAL_SPLICE_POINTS job
  \Parameters:
  \- p_this : Pointer to the item.
  \- operation : determines whether the caller request to do or undo the job
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSetInitialInPointJob");

    MS_STATUS  ms_status = MS_STATUS_ERROR;

    MS_XERR_AB(operation == E_JOB_OPERATION_DO);

    /* verify that the connection type is supported for this job */
    MS_XERR_AB((m_xcon_type == MS_XCON_TYPE_LOCAL_PLAYBACK) ||
	       (m_xcon_type == MS_XCON_TYPE_LOCAL_LIVE));

#ifdef ENABLE_DYNAMIC

    if ((m_params.params_bit_mask & E_ITEM_PARAM_TYPE_IN_POINT) != 0)
    {
	if (ShouldGetPtsBeforeInitInPoint())
	{
	    MS_ASSERT(m_waiting_for_frame_presented_state == WAIT_FRAME_PRESENTED_STATE_IDLE);

	    m_number_of_pts_polls = 0 ;

	    if ( (MS_XCON_TYPE_LOCAL_LIVE != m_xcon_type)  && (0 == m_params.speed) )
	    {
		XDEBUG_TRACE1_0("-MS_SPLICE- polling state change to stalled");
		m_waiting_for_frame_presented_state = WAIT_FRAME_PRESENTED_STATE_STALLED ;
	    }
	    else
	    {
		XDEBUG_TRACE1_0("-MS_SPLICE- polling state change to polling");
		m_waiting_for_frame_presented_state = WAIT_FRAME_PRESENTED_STATE_POLLING ;
		m_timer_pts_polling_for_frame_presented.Set(INITIAL_FRAME_POLL); /*empirical value between 0 and 100 when 100 is causing troubles in Live subst*/
	    }
	}
	else
	{
	    if (XTRUE == m_params.is_in_point_for_start_live_in_subst)
	    {
		m_p_display_filter->SetDisplayedXcon(m_xcon);
	    }
	}
	m_p_esp_filter->SetInPoint(&(m_params.in_point));
    }
    else
    {
	m_p_display_filter->SetDisplayedXcon(m_xcon);
    }

#endif /* ENABLE_DYNAMIC */

    ms_status = MS_STATUS_OK ;
XDEBUG_EXIT_POINT:

    JobDone(MS_JOB_ID_SET_INITIAL_IN_POINT,
	    ms_status);

    return;
}
#ifdef ENABLE_DYNAMIC

/*---------------------------------------------------------------------------*/
/* MSCQ1094378_KW_MISRA.LOGIC.SIDEEFF */
XBOOL ITEM::ShouldGetPtsBeforeInitInPoint()
{
    ITEM_VARIABLE item_var;
    XBOOL         ret = XFALSE;

    if ((m_params.params_bit_mask & E_ITEM_PARAM_TYPE_IN_POINT) != 0)
    {
	GetVariable(
	    E_ITEM_VAR_TYPE_SPEED,
	    &item_var);
	if ((XFALSE == IsTrickplay(item_var.u.speed.speed)) &&
	    (XFALSE == m_params.is_in_point_for_start_live_in_subst))
	{
	    ret = XTRUE;
	}
    }
    return ret;
}

/*---------------------------------------------------------------------------*/
void ITEM::HandlePollPtsForFramePresentedTimerEvent(TIMER_EVENT event, void *p_timer_owner)
{
    ITEM *p_timer_owner_item = (ITEM*) p_timer_owner;
    if (E_TIMER_EVENT_TICKED == event)
    {
	if (p_timer_owner_item->m_waiting_for_frame_presented_state == WAIT_FRAME_PRESENTED_STATE_POLLING)
	{
	    p_timer_owner_item->m_p_display_filter->GetPtsFromVideoDecoder(HandleGetPtsFromVideoDecoderForPollingFramePresentedCB,
									   p_timer_owner_item);
	}
    }
}
/*---------------------------------------------------------------------------*/
void ITEM::HandleGetPtsFromVideoDecoderForPollingFramePresentedCB(
    _in_ void                     *p_user_data,
    _in_ XBOOL                    has_advanced,
    _in_ FILTER_GET_POSITION_DATA pos_data,
    _in_ MS_STATUS                ms_status)
{
    ITEM *p_this = (ITEM*) p_user_data;
    p_this->HandleGetPtsFromVideoDecoderForPollingFramePresentedCBHandler(has_advanced,pos_data,ms_status);
}


/*---------------------------------------------------------------------------*/
void ITEM::GetPollingPosition(_out_ XI64  *p_distance_from_out_point_in_milli_by_polling,
			      _out_ XBOOL *p_is_valid,
			      _out_ XBOOL *p_is_in_polling)
{
    XDEBUG_DEFINE_FUNC_INFO("GetPollingPosition");

    XI64 pts_to_milli ;

    XI64SetLong(&pts_to_milli, 0, 90);

    *p_is_valid = XFALSE;
    *p_is_in_polling = XFALSE ;
#ifdef ENABLE_DYNAMIC
    if ((WAIT_FRAME_PRESENTED_STATE_POLLING == m_waiting_for_frame_presented_state) ||
	(WAIT_FRAME_PRESENTED_STATE_STALLED == m_waiting_for_frame_presented_state))
    /* if polling is currently on */
    {
	*p_is_in_polling = XTRUE ;

	if (m_number_of_pts_polls > 0)
	{
	    XI64Sub(p_distance_from_out_point_in_milli_by_polling, &m_params.in_point.current_stream_data.pts, &m_last_pts_sampled);
	    XI64Div(p_distance_from_out_point_in_milli_by_polling, p_distance_from_out_point_in_milli_by_polling, &pts_to_milli);

	    XDEBUG_WARN1_6("p_distance_from_out_point_in_milli_by_polling=(%ld,%lu),m_params.in_point.current_stream_data.pts=(%ld,%lu),m_last_pts_sampled=(%ld,%lu)",
			   MSUTILS::XI64Hi(p_distance_from_out_point_in_milli_by_polling),
			   MSUTILS::XI64Low(p_distance_from_out_point_in_milli_by_polling),
			   MSUTILS::XI64Hi(&m_params.in_point.current_stream_data.pts),
			   MSUTILS::XI64Low(&m_params.in_point.current_stream_data.pts),
			   MSUTILS::XI64Hi(&m_last_pts_sampled),
			   MSUTILS::XI64Low(&m_last_pts_sampled));
	    /* calculate the time diff from PTS of */
	    *p_is_valid = XTRUE;
	}
    }
#endif
}
/*---------------------------------------------------------------------------*/
void ITEM::HandleGetPtsFromVideoDecoderForPollingFramePresentedCBHandler(
    _in_ XBOOL                    has_advanced,
    _in_ FILTER_GET_POSITION_DATA pos_data,
    _in_ MS_STATUS                ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleGetPtsFromVideoDecoderForPollingFramePresentedCBHandler");
    ITEM_EVENT            item_event;
    XI64                  diff_from_in_pts;
    XI64                  additional_pts_for_hack;  /* this is used because polled pts might be smaller by 1 than in point */
    XLONG                 pts_high;
    XULONG                pts_low;

    MS_XERR_AB(MS_STATUS_OK == ms_status);
    MS_XERR_AB(WAIT_FRAME_PRESENTED_STATE_POLLING == m_waiting_for_frame_presented_state);

    XI64GetLong(&pos_data.u.pts, &pts_high,&pts_low);
    if ( (pts_high & 0x80000000) == 0)
    {
	if (0 == m_number_of_pts_polls)
	{
	    XI64Set(&m_last_pts_sampled, &pos_data.u.pts);

	    /**
	       this part is for the case that the first poll was beyond the splice point.
	       this is a hack, it works only for smooth forward, this is sufficient for SKY as there is
	       no smooth reverse.
	       this function requires refactoring.
	     */
	    XI64SetLong(&additional_pts_for_hack,0,10);
	    XI64Add(&additional_pts_for_hack, &m_last_pts_sampled, &additional_pts_for_hack);
	    XI64Sub(&diff_from_in_pts, &additional_pts_for_hack, &m_params.in_point.next_stream_data.pts);

	    if ( (MSUTILS::XI64Hi(&diff_from_in_pts) == 0)
		 && (MSUTILS::XI64Low(&diff_from_in_pts) <= (PtsToleranceOfFramePresentedEvent * 5) ))
	    {
		item_event.type = E_ITEM_EVENT_TYPE_PTS_SEEN;

		XDEBUG_WARN1_6(
		    "-MS_SPLICE- raising event on first poll %s, at PTS=(%ld, %lu) after polling %d times"
		    " waiting for (%ld,%lu)",
		    ItemEventToString(item_event.type),
		    MSUTILS::XI64Hi(&pos_data.u.pts),
		    MSUTILS::XI64Low(&pos_data.u.pts),
		    m_number_of_pts_polls,
		    MSUTILS::XI64Hi(&m_params.in_point.next_stream_data.pts),
		    MSUTILS::XI64Low(&m_params.in_point.next_stream_data.pts));

		m_number_of_pts_polls = 0 ;
		m_waiting_for_frame_presented_state = WAIT_FRAME_PRESENTED_STATE_IDLE;
		RaiseEvent(&item_event);
		return ;
	    }
	}
	if ( (MS_XCON_TYPE_LOCAL_LIVE != m_xcon_type)  && (0 == m_params.speed))
	{
	    XDEBUG_TRACE1_0("-MS_SPLICE- polling state changed to STALLED");
	    m_waiting_for_frame_presented_state = WAIT_FRAME_PRESENTED_STATE_STALLED;
	}
	else
	{
	    /* if PTS is in range, continue polling */
	    /* last <= sampled_pts <= out_point
	              or
		      out_point <= sampled_pts <= last */

	    if ( ((XI64GE(&pos_data.u.pts, &m_last_pts_sampled) ) && (XI64GE(&m_params.in_point.current_stream_data.pts, &pos_data.u.pts)))
		 || (XI64GE(&m_last_pts_sampled, &pos_data.u.pts) && (XI64GE(&pos_data.u.pts, &m_params.in_point.current_stream_data.pts))) )
	    {
		++m_number_of_pts_polls;
		m_timer_pts_polling_for_frame_presented.Set(PtsPollingIntervalInMilliToRaiseFramePresentedEvent);
	    }
	    else
	    {
		/* make sure we are close to the in PTS  */
		if (XI64GE(&pos_data.u.pts, &m_params.in_point.next_stream_data.pts))
		{
		    XI64Sub(&diff_from_in_pts, &pos_data.u.pts, &m_params.in_point.next_stream_data.pts);
		}
		else
		{
		    XI64Sub(&diff_from_in_pts, &m_params.in_point.next_stream_data.pts, &pos_data.u.pts);
		}

		/* if the PTS read from the decoder is within 6 frames from the switch point,
		      raise a PTS seen event. Otherwise, raise item error.
		*/
		item_event.type = E_ITEM_EVENT_TYPE_ERROR;
		item_event.u.error.status = MS_STATUS_ERROR;

		if (MSUTILS::XI64Hi(&diff_from_in_pts) == 0)
		{
		    if (MSUTILS::XI64Low(&diff_from_in_pts) <= PtsToleranceOfFramePresentedEvent)
		    {
			item_event.type = E_ITEM_EVENT_TYPE_PTS_SEEN;
		    }
		}

		XDEBUG_WARN1_6(
		    "-MS_SPLICE- raising event %s, at PTS=(%ld, %lu) after polling %d times"
		    " waiting for (%ld,%lu)",
		    ItemEventToString(item_event.type),
		    MSUTILS::XI64Hi(&pos_data.u.pts),
		    MSUTILS::XI64Low(&pos_data.u.pts),
		    m_number_of_pts_polls,
		    MSUTILS::XI64Hi(&m_params.in_point.next_stream_data.pts),
		    MSUTILS::XI64Low(&m_params.in_point.next_stream_data.pts));

		m_number_of_pts_polls = 0 ;
		m_waiting_for_frame_presented_state = WAIT_FRAME_PRESENTED_STATE_IDLE;
		RaiseEvent(&item_event);
	    }
	}
    }
    else
    {
	if ((MS_XCON_TYPE_LOCAL_LIVE != m_xcon_type)  && (0 == m_params.speed))
	{
	    XDEBUG_TRACE1_0("-MS_SPLICE- polling state changed to STALLED");
	    m_waiting_for_frame_presented_state = WAIT_FRAME_PRESENTED_STATE_STALLED;
	}
	else
	{
	    XDEBUG_WARN1_0("-MS_SPLICE- pts from drivers was invalid, polling again");
	    m_timer_pts_polling_for_frame_presented.Set(INITIAL_FRAME_POLL);
	}
    }
XDEBUG_EXIT_POINT:
    return ;
}
#endif
/*---------------------------------------------------------------------------*/
void ITEM::HandleSetInitialOutPointJob(
	JOB_OPERATION   operation)
/*!<
  \Description: Handles the MS_JOB_ID_SET_INITIAL_SPLICE_POINTS job
  \Parameters:
  \- p_this : Pointer to the item.
  \- operation : determines whether the caller request to do or undo the job
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSetInitialOutPointJob");

    MS_XERR_AB(operation == E_JOB_OPERATION_DO);

    /* verify that the connection type is supported for this job */
    MS_XERR_AB((m_xcon_type == MS_XCON_TYPE_LOCAL_PLAYBACK) ||
	       (m_xcon_type == MS_XCON_TYPE_LOCAL_LIVE) ||
	       (m_xcon_type == MS_XCON_TYPE_CLIENT_IMPORT));

#ifdef ENABLE_DYNAMIC

    if ((m_params.params_bit_mask & E_ITEM_PARAM_TYPE_OUT_POINT) != 0)
    {
	m_p_esp_filter->SetOutPoint(&(m_params.out_point));
    }

#endif /* ENABLE_DYNAMIC */

    JobDone(
		 MS_JOB_ID_SET_INITIAL_OUT_POINT,
		 MS_STATUS_OK);

    return;

XDEBUG_EXIT_POINT:
    JobDone(
		 MS_JOB_ID_SET_INITIAL_OUT_POINT,
		 MS_STATUS_ERROR);
    return;
}

/*---------------------------------------------------------------------------*/
void ITEM::HandleUnregisterEspEventsJob(
    JOB_OPERATION   operation)
/*!<
  \Description: Handles the MS_JOB_ID_UNREGISTER_ESP_EVENTS job
  \Parameters:
  \- p_this : Pointer to the item.
  \- operation : determines whether the caller request to do or undo the job
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleUnregisterEspEventsJob");

    MS_XERR_AB(operation == E_JOB_OPERATION_UNDO);

#ifdef ENABLE_DYNAMIC
    if (m_p_esp_filter != NULL)
    {
	m_p_esp_filter->ResetSplicePoints(EspResetDoneCallback,this);
    }
    else
    {
	JobUndone(MS_JOB_ID_UNREGISTER_ESP_EVENTS);
    }

    m_waiting_for_frame_presented_state = WAIT_FRAME_PRESENTED_STATE_IDLE;
#else /* ENABLE_DYNAMIC */
    JobUndone(MS_JOB_ID_UNREGISTER_ESP_EVENTS);
#endif /* ENABLE_DYNAMIC */

    return;

XDEBUG_EXIT_POINT:
    JobUndone(MS_JOB_ID_UNREGISTER_ESP_EVENTS);
    return;
}

/*---------------------------------------------------------------------------*/
void ITEM::HandleEmptyBufferPumpInternalBufferJob(JOB_OPERATION   operation)
/*!<
  \Description: Handles the MS_JOB_ID_EMPTY_BUFFERPUMP_INTERNAL_BUFFER job
  \Parameters:
  \- operation : determines whether the caller request to do or undo the job
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleEmptyBufferPumpInternalBufferJob");

    MS_XERR_AB(operation == E_JOB_OPERATION_UNDO);

    if (m_xcon_type == MS_XCON_TYPE_LOCAL_PLAYBACK ||
	m_is_horizontal_client == true)
    {
	m_p_buffer_pump->EmptyInternalBuffers();
    } /* else - do nothing */

XDEBUG_EXIT_POINT:
    JobUndone(MS_JOB_ID_EMPTY_BUFFERPUMP_INTERNAL_BUFFER);
}

void ITEM::SetParameterSetSpeed()
{
    XDEBUG_DEFINE_FUNC_INFO("SetParameterSetSpeed");
    XDEBUG_TRACE1_0("IN");

    m_is_in_set_speed_sequence = XTRUE ;
}


void ITEM::UnSetParameterSetSpeed()
{
    XDEBUG_DEFINE_FUNC_INFO("UnSetParameterSetSpeed");

    XDEBUG_TRACE1_0("IN");
    m_is_in_set_speed_sequence = XFALSE ;
}

#ifdef ENABLE_DYNAMIC
/*---------------------------------------------------------------------------*/
void ITEM::EspResetDoneCallback(
    _in_ void      *p_user_data,
    _in_ MS_STATUS  ms_status)
/*!<
  \Description: Reset ESP events job callback
  \Parameters:
  \- p_this : Pointer to the item.
  \- operation : determines whether the caller request to do or undo the job
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("EspResetDoneCallback");

    MS_ASSERT(ms_status == MS_STATUS_OK);

    ((ITEM *)p_user_data)->JobUndone(MS_JOB_ID_UNREGISTER_ESP_EVENTS);
}
/*---------------------------------------------------------------------------*/
void ITEM::EspForcedResetDoneCallback(
    _in_ void      *p_user_data,
    _in_ MS_STATUS  ms_status)
/*!<
  \Description: Forced Reset ESP events job callback
  \Parameters:
  \- p_this : Pointer to the item.
  \- operation : determines whether the caller request to do or undo the job
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("EspForcedResetDoneCallback");
    ITEM_ACTION_FSM_EVENT event;
    ITEM*       p_this = (ITEM*)p_user_data;
    XDEBUG_TRACE3_0("in");
    /* fire the actino done/undon event */
    event.type 		    = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;

    event.u.done_event.result 	    = ms_status;
    event.u.done_event.p_out_params = NULL;
    p_this->ActionFsm(&event);

}

void ITEM::DoFlushReset(ITEM *p_this, uint32_t action_id, XBOOL is_do)
{
    return p_this->FlushResetHandler(action_id, is_do);
}

#endif /* ENABLE_DYNAMIC */

#endif /* ENABLE_PVR */

#ifdef ENABLE_STREAM_FROM_NETWORK
void ITEM::DoOpenCommandNetworkConnectionClient()
/*!<
  \Description: Handles the MS_JOB_ID_OPEN_COMMAND_NETWORK_CONNECTION job do operation for client side
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DoOpenCommandNetworkConnectionClient");
    ITEM_VARIABLE        item_var_network_layer_type;
    XDEBUG_TRACE1_0("In");

    if (m_params.net_descriptors.protocol_ver  < E_NETWORK_PROTOCOL_VERSION_TRICKMODE )
    {
	XDEBUG_TRACE1_1("protocol_version = %d, and it doesn't support command, call initial set speed 1000",
			m_params.net_descriptors.protocol_ver);
	/* ask client transition controller to set the speed to 1000,
	   as we don't have command channel to get it from. */
	m_client_transition_controller.SetSpeed(
	    1000,
	    XFALSE, /* should flush*/
	    XFALSE, /*is_key_frame*/
	    0,/* key_frame_display_interval*/
	    INITIAL_COMMAND_SYNC_NUMBER,
	    InitialStreamFromNetSetSpeedDoneCallback);

	return;
    }

    /* get network layer type , for now using the same network layer type as the data channel */
    GetVariable(
	E_ITEM_VAR_TYPE_NETWORK_LAYER_TYPE,
	&item_var_network_layer_type);

    XDEBUG_TRACE1_1("-MS_API_ITEM- going to call COMMAND_HANDLER_ConstructClient with url %s",
		    m_params.source.path_source.p_path );

    m_p_command_handler = (COMMAND_HANDLER*) MEMORY_MGR::malloc(sizeof(COMMAND_HANDLER));

    new(m_p_command_handler) COMMAND_HANDLER(
	m_params.source.path_source.p_path,
	item_var_network_layer_type.u.network_layer_type.network_layer_type,
	OpenDoneCommandCallbackClient,
	CloseDoneCommandCallbackClient,
	CommandErrorCallbackClient,
	CommandRecivedCallback,
	XTRUE,
	this,
	this);

    m_p_command_handler->Open();
    m_command_handler_receiving = XTRUE;

}

void ITEM::UndoOpenCommandNetworkConnectionClient()
/*!<
  \Description: Handles the MS_JOB_ID_OPEN_COMMAND_NETWORK_CONNECTION job undo operation for client side
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("UndoOpenCommandNetworkConnectionClient");

    XDEBUG_TRACE1_0("In");
    /* first, reset cached error if exist, since this job is part of the Free activity */
    if (m_cached_net_error != MS_STATUS_OK)
    {
	XDEBUG_TRACE1_0("Reseting cached error");
	m_cached_net_error = MS_STATUS_OK;
    }

    if (m_params.net_descriptors.protocol_ver  < E_NETWORK_PROTOCOL_VERSION_TRICKMODE )
    {
	XDEBUG_TRACE1_1("protocol_version = %d, and it doesn't support command, RETURN JOB UNDONE",
			m_params.net_descriptors.protocol_ver);
	GRAPH_ENGINE::JobUndone(&m_graphs[m_current_graph_index],
				MS_JOB_ID_OPEN_COMMAND_NETWORK_CONNECTION);
    }
    else
    {
	if (m_p_command_handler != NULL)
	{
	if(m_command_handler_receiving == XTRUE)
	{
	    /* Needs to close/destruct command handler. but for now, simply return job undone...*/
	    /* we should close every thing here.
	       AKATZ can it be that we are in middle of operation and need to cancel first and then just to do close??*/

	    /* AKATZ @hack, turning the flag on here assumes that we are in the middle of reciving, which will fail and we will get an error cb*/
	    XDEBUG_TRACE1_0("calling COMMAND_HANDLER_Cancel");


	    m_is_while_canceling_command = XTRUE;
	    m_p_command_handler->Cancel();
/*  	    COMMAND_HANDLER_Close(m_p_command_handler); */
	    /*@tbd, destruct of command handle moved to item_destruct until close will reveal async API. . */
	}
	else
	{
	    XDEBUG_TRACE1_0("calling COMMAND_HANDLER_Close");
	    m_p_command_handler->Close();
	}
    }
	else
	{
	    XDEBUG_TRACE1_0("Command_handler was already destructed. report done.");
	    GRAPH_ENGINE::JobUndone(&m_graphs[m_current_graph_index],
				    MS_JOB_ID_OPEN_COMMAND_NETWORK_CONNECTION);
	}
    }
}
#endif /*  ENABLE_STREAM_FROM_NETWORK */

#ifdef ENABLE_STREAM_TO_NETWORK
void ITEM::DoOpenCommandNetworkConnectionServer()
/*!<
  \Description: Handles the MS_JOB_ID_OPEN_COMMAND_NETWORK_CONNECTION job do operation for server side
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DoOpenCommandNetworkConnectionServer");
    ITEM_VARIABLE        item_var_network_layer_type;
    MS_STATUS  ms_status = MS_STATUS_OK;
    XDEBUG_TRACE1_0("In");

    if (m_params.net_descriptors.protocol_ver  < E_NETWORK_PROTOCOL_VERSION_TRICKMODE )
    {
	XDEBUG_TRACE1_1("protocol_version = %d, and it doesn't support command, call initial set speed 1000",
			m_params.net_descriptors.protocol_ver);
	GRAPH_ENGINE::JobDone(&m_graphs[m_current_graph_index],
			      MS_JOB_ID_OPEN_COMMAND_NETWORK_CONNECTION,
			      ms_status);

	return;
    }

    /* In case of a playback, the transition controller is responsible to send commands over the net. */
    if ((m_xcon_type == MS_XCON_TYPE_PLAYBACK_TO_NETWORK) ||
        (m_xcon_type == MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK))
    {
	XDEBUG_TRACE1_1("going to call transition controller to construct ocmmand handler.with socket %d",
			m_params.net_descriptors.command_socket_info.socket_fd );

	ms_status  = m_p_transition_controller->ConstructCommandHandler(
	    &m_p_command_handler,
	    m_params.net_descriptors.command_socket_info.socket_fd,
	    m_params.net_descriptors.command_socket_info.http_server_handle);

	if (ms_status == MS_STATUS_NETWORK_RESET)
	{
	    /* In case a command_handler object was already exist, just reset the connection inside it */
	    ms_status = m_p_transition_controller->ResetCommandHandlerConnection(
		m_params.net_descriptors.command_socket_info.socket_fd,
		m_params.net_descriptors.command_socket_info.http_server_handle);
	    MS_ASSERT(ms_status == MS_STATUS_OK);
	}

	if (ms_status == MS_STATUS_OK)
	{
	    ms_status = m_p_transition_controller->OpenCommandHandler(ServerPBConstructCommandCallback);
	    MS_ASSERT(ms_status == MS_STATUS_OK);
	}
	else
	{
	    GRAPH_ENGINE::JobDone(&m_graphs[m_current_graph_index],
				  MS_JOB_ID_OPEN_COMMAND_NETWORK_CONNECTION,
				  ms_status);

	}
    }
    else /* live to net */
    {
	/* get network layer type , for now using the same network layer type as the data channel */
	GetVariable(
	    E_ITEM_VAR_TYPE_NETWORK_LAYER_TYPE,
	    &item_var_network_layer_type);

	if (m_p_command_handler == NULL)
	{
	    m_p_command_handler = (COMMAND_HANDLER*) MEMORY_MGR::malloc(sizeof(COMMAND_HANDLER));

	    /* In case of a live, the item is responsible to send commands over the net. (pcr mode , etc...)  */
	    new(m_p_command_handler) COMMAND_HANDLER(
		m_params.net_descriptors.command_socket_info.socket_fd,
		m_params.net_descriptors.command_socket_info.http_server_handle,
		item_var_network_layer_type.u.network_layer_type.network_layer_type,
		ServerLiveOpenDoneCommandCallback,
		ServerLiveCloseDoneCommandCallback,
		ServerLiveCommandErrorCallback,
		ServerLiveCommandRecivedCallback,
		XFALSE,
		this,
		this);
	}
	else
	{
	    XDEBUG_TRACE1_0("Command_handler is already exist. resetting the network-layer inside it");
	    ms_status = m_p_command_handler->ResetConnection(
		m_params.net_descriptors.command_socket_info.socket_fd,
		m_params.net_descriptors.command_socket_info.http_server_handle,
		item_var_network_layer_type.u.network_layer_type.network_layer_type);
	    MS_ASSERT(ms_status == MS_STATUS_OK);
	}

	m_p_command_handler->Open();
    }
}


void ITEM::UndoOpenCommandNetworkConnectionServer()
/*!<
  \Description: Handles the MS_JOB_ID_OPEN_COMMAND_NETWORK_CONNECTION job undo operation for server side
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("UndoOpenCommandNetworkConnectionServer");
    MS_STATUS  ms_status = MS_STATUS_OK;
    XDEBUG_TRACE1_0("In");
    if (m_params.net_descriptors.protocol_ver  < E_NETWORK_PROTOCOL_VERSION_TRICKMODE )
    {
	XDEBUG_TRACE1_1("protocol_version = %d, and it doesn't support command",
			m_params.net_descriptors.protocol_ver);
	GRAPH_ENGINE::JobUndone(&m_graphs[m_current_graph_index],
				MS_JOB_ID_OPEN_COMMAND_NETWORK_CONNECTION);

	return;
    }
	    if ((m_p_command_handler != NULL) && (m_p_command_handler->IsActive()))
	    {
    /* In case of a playback, the transition controller is responsible to send commands over the net. */
    if ((m_xcon_type == MS_XCON_TYPE_PLAYBACK_TO_NETWORK) ||
        (m_xcon_type == MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK))
    {
	XDEBUG_TRACE1_0("going to call transition controller to close command handler");

	ms_status  = m_p_transition_controller->CloseCommandHandler(ServerPBCloseCommandCallback);
    }
    else /* live to net */
    {
		    XDEBUG_TRACE1_0("calling COMMAND_HANDLER_Cancel");
		    m_is_while_canceling_command = XTRUE;
		    m_p_command_handler->Cancel();
		    /* m_p_command_handler->Close(); */
		}
	    }
	    else
	    {
		XDEBUG_TRACE1_0("command_handler was already closed. report done.");
		GRAPH_ENGINE::JobUndone(&m_graphs[m_current_graph_index],
					MS_JOB_ID_OPEN_COMMAND_NETWORK_CONNECTION);
    }
}
#endif /*  ENABLE_STREAM_TO_NETWORK */


#if defined(ENABLE_STREAM_FROM_NETWORK) || defined(ENABLE_STREAM_TO_NETWORK)
void ITEM::HandleOpenCommandNetworkConnectionJob(
    JOB_OPERATION   operation)
/*!<
  \Description: Handles the MS_JOB_ID_OPEN_COMMAND_NETWORK_CONNECTION job
  \Parameters:
  \- p_this : Pointer to the item.
  \- operation : determines whether the caller request to do or undo the job
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleOpenCommandNetworkConnectionJob");

    XDEBUG_TRACE1_0("In");

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    if (m_xcon_type == MS_XCON_TYPE_STREAM_FROM_NETWORK)
	    {
#ifdef ENABLE_STREAM_FROM_NETWORK
		DoOpenCommandNetworkConnectionClient();
#endif
	    }
	    else if ((m_xcon_type == MS_XCON_TYPE_LIVE_TO_NET) ||
                     (m_xcon_type == MS_XCON_TYPE_PLAYBACK_TO_NETWORK) ||
                     (m_xcon_type == MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK))
	    {
#ifdef ENABLE_STREAM_TO_NETWORK
		DoOpenCommandNetworkConnectionServer();
#endif
	    }
	    else
	    {
		/* do nothing */
	    }
	    break;

	case E_JOB_OPERATION_UNDO:
	    if (m_xcon_type == MS_XCON_TYPE_STREAM_FROM_NETWORK)
	    {
#ifdef ENABLE_STREAM_FROM_NETWORK
		UndoOpenCommandNetworkConnectionClient();
#endif
	    }
	    else if ((m_xcon_type == MS_XCON_TYPE_LIVE_TO_NET) ||
                     (m_xcon_type == MS_XCON_TYPE_PLAYBACK_TO_NETWORK) ||
                     (m_xcon_type == MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK))
	    {
#ifdef ENABLE_STREAM_TO_NETWORK
		UndoOpenCommandNetworkConnectionServer();
#endif
	    }
	    else
	    {
		/* do nothing */
	    }
	    break;

	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}
#endif

#ifdef ENABLE_STREAM_TO_NETWORK

void  ITEM::HandleSetStreamingModeOverNetworkJob(JOB_OPERATION operation)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSetStreamingModeOverNetworkJob");
    COMMAND_PARAMS params;

    switch(operation)
    {
	case E_JOB_OPERATION_DO:
	    switch(m_xcon_type)
	    {
		case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
		case MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK:
		    /*  send command via transcont  */
		    if (m_params.net_descriptors.protocol_ver < E_NETWORK_PROTOCOL_VERSION_TRICKMODE)
		    {
			XDEBUG_TRACE1_1("protocol_version = %d, and it doesn't support command. not sending streaming type to client",
					m_params.net_descriptors.protocol_ver);
			GRAPH_ENGINE::JobDone(&m_graphs[m_current_graph_index],
					    MS_JOB_ID_SET_STREAMING_MODE_OVER_NETWORK,
					    MS_STATUS_OK);
			return;
		    }
		    m_p_transition_controller->SendStreamingMode(E_STREAMING_MODE_PLAYBACK,StreamingModeSetCallback);
		    break;
		case MS_XCON_TYPE_LIVE_TO_NET:
		    if (m_params.net_descriptors.protocol_ver < E_NETWORK_PROTOCOL_VERSION_TRICKMODE)
		    {
			XDEBUG_TRACE1_1("protocol_version = %d, and it doesn't support command"
					", or command hanlder is NULL. not sending streaming type to client",
					m_params.net_descriptors.protocol_ver);
			GRAPH_ENGINE::JobDone(&m_graphs[m_current_graph_index],
					    MS_JOB_ID_SET_STREAMING_MODE_OVER_NETWORK,
					    MS_STATUS_OK);
		    }
		    else if ((m_p_command_handler == NULL)  || (!m_p_command_handler->IsActive()))
		    {
			MS_ASSERT_ZERO("command_handler does not exist!!!");
			GRAPH_ENGINE::JobDone(&m_graphs[m_current_graph_index],
					    MS_JOB_ID_SET_STREAMING_MODE_OVER_NETWORK,
					    MS_STATUS_ERROR);
		    }
		    else
		    {
			/* protocol requires command_handler, and command_handler exists - sending command */
			params.type = E_COMMAND_TYPE_SET_STREAMING_MODE;
			params.u.set_streaming_mode_params.streaming_mode = E_STREAMING_MODE_LIVE;
			/*send command via command handler */
			m_current_live_to_net_command = E_COMMAND_TYPE_SET_STREAMING_MODE;
			m_p_command_handler->Send(params);
		    }
		    break;

		case MS_XCON_TYPE_UDP_TO_DEMUX:
		case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
		case MS_XCON_TYPE_INVALID:
		case MS_XCON_TYPE_LOCAL_PLAYBACK:
		case MS_XCON_TYPE_LOCAL_BDL_RECORD:
		case MS_XCON_TYPE_LOCAL_RECORD:
		case MS_XCON_TYPE_LOCAL_LIVE:
		case MS_XCON_TYPE_SERVER_LIVE:
		case MS_XCON_TYPE_SERVER_PLAYBACK:
		case MS_XCON_TYPE_CLIENT_IMPORT:
		case MS_XCON_TYPE_UDP_CLIENT:
		case MS_XCON_TYPE_IPTV_LIVE:
		case MS_XCON_TYPE_IPTV_RECORD:
		case MS_XCON_TYPE_CLIENT_VOD:
		case MS_XCON_TYPE_DISK_COPY:
		case MS_XCON_TYPE_FILE_TRANSFER:
		case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
		case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
		case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
		case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
		case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
		case MS_XCON_TYPE_STREAM_FROM_NETWORK:
		case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
		case MS_XCON_TYPE_SERVER_EXPORT:
		case MS_XCON_TYPE_PLAY_USER_CONTENT:
		case MS_XCON_TYPE_IP_CLIENT_VOD:
		case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
		case MS_XCON_TYPE_LAST:
		    MS_ASSERT_ZERO("this job should not be called from this xcon type");
		    break;
	    }
	    break;
	case E_JOB_OPERATION_UNDO:
	    MS_ASSERT_ZERO("This job does not require undo");
	    break;

	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}


#endif





#if defined(ENABLE_STREAM_FROM_NETWORK) || defined (ENABLE_UDP_CLIENT) || defined (ENABLE_IPTV_LIVE)

void ITEM::HandleConfigureClockSyncJitterJob(
    JOB_OPERATION   operation)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleConfigureClockSyncJitterJob");

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    /* For LIVE-style stream from network (currently - IP_CLIENT_VOD conn-type only) -
	       we should configure clock-sync's PCR-mode to support high-jitter.
	       Since command-handler is not exist for IP_CLIENT_VOD - we cannot configure clock-sync based on server's command -
	       as expected to be in HN, in the future... */
	    if((m_xcon_type == MS_XCON_TYPE_UDP_CLIENT)   ||
	       (m_xcon_type == MS_XCON_TYPE_UDP_TO_DEMUX) ||
	       (m_xcon_type == MS_XCON_TYPE_IPTV_LIVE))
	    {
		/* set the max-jitter-tolerance supported */
		XDEBUG_TRACE1_0("Calling Display_Chunk filter to configure clock-sync");
		((DISPLAY_FILTER*)m_p_sink_filter)->ConfigureClockSyncJitterWithoutESFilterReset(
		    m_xcon,
		    E_STREAMING_MODE_LIVE, /*this is not needed - not used in this xcon type - ip_client_vod  */
		    this,
		    ConfigureClockSyncJitterComplete);
	    }
	    else
	    {
		XDEBUG_TRACE1_0("This job is not required for this xconn type. ignoring.");
		GRAPH_ENGINE::JobDone(&m_graphs[m_current_graph_index],
				    MS_JOB_ID_CONFIGURE_CLOCK_SYNC_JITTER,
				    MS_STATUS_OK);
	    }
	    break;

	case E_JOB_OPERATION_UNDO:
	    MS_ASSERT_ZERO("This job does not require undo");
	    break;

	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

void ITEM::ConfigureClockSyncJitterCompleteHandler(
					      _in_ MS_STATUS   ms_status,
    _in_ uint32_t        jitter_set_in_clocksync)
{
    GRAPH_ENGINE::JobDone(&m_graphs[m_current_graph_index],
			MS_JOB_ID_CONFIGURE_CLOCK_SYNC_JITTER,
			ms_status);
}
#endif /* ENABLE_STREAM_FROM_NETWORK || ENABLE_UDP_CLIENT || ENABLE_IPTV_LIVE */

#if defined(ENABLE_STREAM_FROM_NETWORK)
void ITEM::InitialStreamFromNetSetSpeedDoneCallbackHandler(
						      _in_  uint32_t   speed,
						      _in_  MS_STATUS  ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO("InitialStreamFromNetSetSpeedDoneCallback");

    XDEBUG_TRACE1_0("In");
    GRAPH_ENGINE::JobDone(&m_graphs[m_current_graph_index],
			MS_JOB_ID_OPEN_COMMAND_NETWORK_CONNECTION,
			MS_STATUS_OK);
}


void ITEM::CommandRecivedCallbackHandler(_in_ COMMAND_PARAMS  command_params)
{
    XDEBUG_DEFINE_FUNC_INFO("CommandRecivedCallback");
    ITEM_PARAMS 	 params;
    ITEM_ACTION_LIST 	 action_list;

    memset(&params, 0, sizeof(params));
    action_list.xcon_type = MS_XCON_TYPE_STREAM_FROM_NETWORK;

    switch (command_params.type)
    {
	case E_COMMAND_TYPE_SET_STREAMING_MODE:
		MS_MIL_DBG_0("-MS_API- CLIENT_SET STREAMING MODE" );
	    action_list.actions_bit_map = (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_SET_STREAMING_MODE;
	    /*add new param  */
	    params.net_descriptors.streaming_mode = command_params.u.set_streaming_mode_params.streaming_mode;
	    params.params_bit_mask  = E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;
	    params.net_descriptors.net_params_bit_mask = E_ITEM_NET_PARAM_TYPE_STREAMING_MODE;
	    /*do action list */
	    DoActionList(&action_list, &params,StreamFromNetStreamingModeSet);
	    break;
	case E_COMMAND_TYPE_SET_SPEED:
	    MS_MIL_DBG_1("-MS_API- CLIENT_NETWORK SET SPEED to %d" , command_params.u.set_speed_params.speed);

	    action_list.actions_bit_map = (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_SET_SPEED;

	    params.params_bit_mask = (uint32_t)E_ITEM_PARAM_TYPE_SPEED |
		(uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;

	    params.net_descriptors.net_params_bit_mask = (uint32_t)E_ITEM_NET_PARAM_TYPE_SYNC_NUM |
		(uint32_t)E_ITEM_NET_PARAM_TYPE_NETWORK_SPEED_INFO;

	    params.speed = command_params.u.set_speed_params.speed;
	    params.net_descriptors.sync_number = command_params.u.set_speed_params.sync_num;
	    params.net_descriptors.net_speed_info.should_flush = command_params.u.set_speed_params.should_flush;
	    params.net_descriptors.net_speed_info.is_key_frame = command_params.u.set_speed_params.is_key_frame;
	    params.net_descriptors.net_speed_info.key_frame_display_interval = command_params.u.set_speed_params.key_frame_display_interval;

	    DoActionList(&action_list, &params, StreamFromNetSpeedSet);
	    break;
	case E_COMMAND_TYPE_FLUSH:
	    MS_MIL_DBG_0("-MS_API- CLIENT_NETWORK FLUSH");
	    action_list.actions_bit_map = (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_FLUSH;

	    params.params_bit_mask = (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;
	    params.net_descriptors.net_params_bit_mask = (uint32_t)E_ITEM_NET_PARAM_TYPE_SYNC_NUM;
	    params.net_descriptors.sync_number = command_params.u.flush_params.sync_num;

	    DoActionList(&action_list, &params, StreamFromNetFlushed);
	    break;
	case E_COMMAND_TYPE_GET_POSITION:
	    XDEBUG_TRACE1_0("-MS_GET_API- CLIENT_NETWORK GET POSITION");
	    action_list.actions_bit_map = (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_GET_POSITION;

	    params.params_bit_mask = (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;
	    params.net_descriptors.net_params_bit_mask = (uint32_t)E_ITEM_NET_PARAM_TYPE_GET_POSITION_INFO;
	    params.net_descriptors.get_position_info.method = command_params.u.get_position_params.method;

	    DoActionList(&action_list, &params, StreamFromNetPositionRetrived);
	    break;
	case E_COMMAND_TYPE_POSITION_RETRIVED:
	    XDEBUG_TRACE1_0("-MS_API- CLIENT_NETWORK POSITION RETRIEVED , how come ? ");
	    MS_ASSERT_ZERO("the client should NOT reach here");
	    break;
	case E_COMMAND_TYPE_ESTABLISH_CONNECTION:
		XDEBUG_TRACE1_0("-MS_API- CLIENT ESTABLISH_CONNECTION , how come ? ");
	    MS_ASSERT_ZERO("the client should NOT reach here");
		break;
	case E_COMMAND_TYPE_COMMAND_COMPLETED:
		XDEBUG_TRACE1_0("-MS_API- CLIENT COMMAND_COMPLETED , how come ? ");
	    MS_ASSERT_ZERO("the client should NOT reach here");
	    break;

	case E_COMMAND_TYPE_INVALID:
	case E_COMMAND_TYPE_LAST:
	    MS_ASSERT_ZERO("invalid type of command recived");
	    break;

    }

}

void ITEM::CommandErrorCallbackClientHandler(_in_ MS_STATUS 	 status)
{
    XDEBUG_DEFINE_FUNC_INFO("CommandErrorCallbackClient");
    XDEBUG_TRACE1_1("-MS_API_ITEM- CommandErrorCallbackClientHandler status = %s",MS_COMMON::StatusToString(status));

    if(m_is_while_canceling_command == XTRUE)
    {
	if (m_p_command_handler != NULL)
	{
	XDEBUG_TRACE1_0("got error cb while canceling - call close.");
	m_is_while_canceling_command = XFALSE;
	m_p_command_handler->Close();
	}
	else
	{
	    XDEBUG_TRACE1_0("got error cb while canceling and command_handler was already destructed. report done.");
	    m_is_while_canceling_command = XFALSE;
	    GRAPH_ENGINE::JobUndone(&m_graphs[m_current_graph_index],
			    MS_JOB_ID_OPEN_COMMAND_NETWORK_CONNECTION);

	}
    }
    else
    {
	m_command_handler_receiving = XFALSE;
	XDEBUG_WARN1_1("got error cb from command handler, status = %d", status);
	FatalError(status);
    }

}


void ITEM::OpenDoneCommandCallbackClientHandler(_in_ MS_STATUS 	 status)
{
    XDEBUG_DEFINE_FUNC_INFO("OpenDoneCommandCallback");
    COMMAND_PARAMS command_param;
    ITEM_VARIABLE 	 item_var;

	XDEBUG_TRACE1_1("-MS_API_ITEM- OpenDoneCommandCallbackClientHandler status = %s",MS_COMMON::StatusToString(status));

    /*build command param */
    if (m_p_command_handler != NULL) /* to prevent a race-condition with a Free request... */
    {
    command_param.type = E_COMMAND_TYPE_ESTABLISH_CONNECTION;
    GetVariable(E_ITEM_VAR_TYPE_CM_CONNECTION, &item_var);
    command_param.u.establish_connection_params.cm_connection_id = item_var.u.cm_connection.cm_connection;
    GetVariable(E_ITEM_VAR_TYPE_HTTP_CALLBACK_IDENTIFIER, &item_var);
    command_param.u.establish_connection_params.http_callback_identifier = item_var.u.http_callback_identifier.value;
    m_p_command_handler->Send(command_param);
    }

    GRAPH_ENGINE::JobDone(&m_graphs[m_current_graph_index],
			MS_JOB_ID_OPEN_COMMAND_NETWORK_CONNECTION,
			status);
}

void ITEM::CloseDoneCommandCallbackClientHandler(_in_ MS_STATUS 	 status)
{
    XDEBUG_DEFINE_FUNC_INFO("CloseDoneCommandCallback");
    XDEBUG_TRACE1_1("-MS_API_ITEM- CloseDoneCommandCallbackClientHandler status = %s",MS_COMMON::StatusToString(status));

    m_p_command_handler->~COMMAND_HANDLER();
    MEMORY_MGR::free(m_p_command_handler);
    m_p_command_handler = NULL;
    GRAPH_ENGINE::JobUndone(&m_graphs[m_current_graph_index],
			  MS_JOB_ID_OPEN_COMMAND_NETWORK_CONNECTION);
}

void ITEM::StreamFromNetStreamingModeSetHandler(
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO("StreamFromNetStreamingModeSetHandler");
    COMMAND_PARAMS command_param;
    ITEM_VARIABLE item_var;

    XULONG 	main_buffer_size 	 = 0;
    XULONG 	cmd_buffer_size  	 = 0;
    XULONG 	final_client_buffer_size = 0;

    XDEBUG_TRACE1_0("In");

    /* @tbd item can call send response when it get the request or when it finished performing it
       for now, replay when item finish performing teh request */
    if (m_p_command_handler != NULL)
    {
    MS_MIL_DBG_0("-MS_API_ITEM- Sent Set Streaming Mode completed");
    command_param.type = E_COMMAND_TYPE_COMMAND_COMPLETED;
    command_param.u.command_compleated_params.result = result;
    command_param.u.command_compleated_params.concrete_command_complete_type = E_CONCRETE_COMMAND_COMPLETED_SET_STREAMING_MODE;
    /*get the jitter that  */
    GetVariable(E_ITEM_VAR_TYPE_CLOCKSYNC_JITTER_SET_ON_CLIENT,&item_var);
    command_param.u.command_compleated_params.jitter_set_on_client = item_var.u.clocksync_jitter_set_on_client.value;

     /* the follwing code section will calculate what is the maximum size of buffer
        which the source filter of the client chain can handle.
        this information will be sent to the gateway, and the gateway must not send a chunk larger
        than the size calculated here.
        */
    GetVariable(E_ITEM_VAR_TYPE_BUFFER, &item_var);
    main_buffer_size = item_var.u.buffer.size;

    GetVariable(E_ITEM_VAR_TYPE_CMD_BUFFER, &item_var);
    cmd_buffer_size = item_var.u.cmd_buffer.size;
    final_client_buffer_size = main_buffer_size ;

    if(cmd_buffer_size != 0)
    {
        final_client_buffer_size = MIN(cmd_buffer_size, main_buffer_size);
    }


    if (final_client_buffer_size == 0)
    {
		MS_ASSERT_ZERO("Buffer size is zero");
		XDEBUG_ERR1_0("Buffer size is zero");
    }

    MS_MIL_DBG_3("-MS_API_ITEM- cmd_buffer_size=%lu, main_buffer_size=%lu, final_client_buffer_size=%lu",
		 cmd_buffer_size,
		 main_buffer_size,
		 final_client_buffer_size);

    command_param.u.command_compleated_params.client_buffer_size = final_client_buffer_size;

    m_p_command_handler->Send(command_param);
    }
    else
    {
	XDEBUG_ERR1_0("command_handler was already destructed. not sending complete response.");
    }
}

void ITEM::StreamFromNetSpeedSetHandler(
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO("StreamFromNetSpeedSetHandler");
    COMMAND_PARAMS command_param;
    XDEBUG_TRACE1_0("In");

    MS_ASSERT(p_out_params->params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_SPEED);

    /* @tbd item can call send response when it get the request or when it finished performing it
       for now, replay when item finish performing teh request */
    if (m_p_command_handler != NULL)
    {
    MS_MIL_DBG_0("-MS_API_ITEM- Sent Set speed completed");
    command_param.type = E_COMMAND_TYPE_COMMAND_COMPLETED;
    command_param.u.command_compleated_params.result = result;
    command_param.u.command_compleated_params.concrete_command_complete_type = E_CONCRETE_COMMAND_COMPLETED_SPEED;
    m_p_command_handler->Send(command_param);
	}
    else
    {
	XDEBUG_ERR1_0("command_handler was already destructed. not sending complete response.");
    }
}


void ITEM::StreamFromNetFlushedHandler(
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO("StreamFromNetFlushed");
    COMMAND_PARAMS command_param;
    XDEBUG_TRACE1_0("In");

    /* @tbd item can call send response when it get the request or when it finished performing it
       for now, replay when item finish performing teh request */
    if (m_p_command_handler != NULL)
    {
    MS_MIL_DBG_0("-MS_API_ITEM- Sent flush command completed");
    command_param.type = E_COMMAND_TYPE_COMMAND_COMPLETED;
    command_param.u.command_compleated_params.result = result;
    command_param.u.command_compleated_params.concrete_command_complete_type = E_CONCRETE_COMMAND_COMPLETED_FLUSH;
    m_p_command_handler->Send(command_param);
	}
    else
    {
	XDEBUG_ERR1_0("command_handler was already destructed. not sending complete response.");
    }
}

void ITEM::StreamFromNetPositionRetrivedHandler(
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO("StreamFromNetPositionRetrivedHandler");
    COMMAND_PARAMS command_param;

    MS_ASSERT(p_out_params->params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS);
    XDEBUG_TRACE1_2("-MS_GET_API_ITEM- send position retrieved is pts=(%ld, %lu)",
		    MSUTILS::XI64Hi(&p_out_params->pos.time_pos),
		    MSUTILS::XI64Low(&p_out_params->pos.time_pos));

    if (m_p_command_handler != NULL)
    {
	    command_param.type = E_COMMAND_TYPE_POSITION_RETRIVED;
	    command_param.u.pos_retrived_params.result = result;
	    command_param.u.pos_retrived_params.position_value = p_out_params->pos.time_pos;
	    m_p_command_handler->Send(command_param);
	}
    else
    {
		XDEBUG_ERR1_0("command_handler was already destructed. not sending response.");
    }
}

void ITEM::StreamFromNetSpeedSet(
    _in_ ITEM             *p_this,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    p_this->StreamFromNetSpeedSetHandler(p_action_list,p_out_params,result);
}

void ITEM::StreamFromNetStreamingModeSet(
    _in_ ITEM *p_this,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    p_this->StreamFromNetStreamingModeSetHandler(p_action_list,p_out_params,result);
}
void ITEM::StreamFromNetFlushed(
    _in_ ITEM             *p_this,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    p_this->StreamFromNetFlushedHandler(p_action_list,p_out_params,result);
}
void ITEM::StreamFromNetPositionRetrived(
    _in_ ITEM             *p_this,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    p_this->StreamFromNetPositionRetrivedHandler(p_action_list,p_out_params,result);
}

#endif /* ENABLE_STREAM_FROM_NETWORK */

#ifdef ENABLE_STREAM_TO_NETWORK
void ITEM::HandleSetSpeedCommandOverTheNetworkConnectionJob(
    JOB_OPERATION   operation)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSetSpeedCommandOverTheNetworkConnectionJob");

    XDEBUG_TRACE1_0("In");
    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    if (m_params.net_descriptors.protocol_ver < E_NETWORK_PROTOCOL_VERSION_TRICKMODE)
	    {
		XDEBUG_TRACE1_1("protocol_version = %d, and it doesn't support command",
				m_params.net_descriptors.protocol_ver);
		GRAPH_ENGINE::JobDone(&m_graphs[m_current_graph_index],
				    MS_JOB_ID_SET_INITIAL_SPEED_OVER_NETWORK,
				    MS_STATUS_OK);
	    }
	    else if ((m_p_command_handler == NULL)  || (!m_p_command_handler->IsActive()))
	    {
		MS_ASSERT_ZERO("command_handler does not exist!!!");
		GRAPH_ENGINE::JobDone(&m_graphs[m_current_graph_index],
				    MS_JOB_ID_SET_INITIAL_SPEED_OVER_NETWORK,
				    MS_STATUS_ERROR);
	    }
	    else
	    {
		if ((m_xcon_type == MS_XCON_TYPE_PLAYBACK_TO_NETWORK) ||
		    (m_xcon_type == MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK))
		{
		    /* define the callback struct */
		    m_p_transition_controller->InitialSetSpeedOverTheNet(
			SetSpeedOverTheNetDoneCallback);
		}
		else
		{
		    /*we'll send speed command via the command handler and reply with job done on the command callback */
		    COMMAND_PARAMS net_command;
		    NETDEST_FILTER *p_netdest_filter = (NETDEST_FILTER*)GetFilter(E_MS_FILTER_TYPE_NET_DEST);

		    XDEBUG_TRACE1_0("COMMAND: going to call set initial speed at start of live xcon");
		    net_command.type = E_COMMAND_TYPE_SET_SPEED;
		    net_command.u.set_speed_params.speed = 1000 ;
		    net_command.u.set_speed_params.should_flush = XFALSE;
		    net_command.u.set_speed_params.is_key_frame = XFALSE;
		    net_command.u.set_speed_params.key_frame_display_interval = 0;
		    /*This value should be taked from the 'shared' array */
		    net_command.u.set_speed_params.sync_num = INITIAL_COMMAND_SYNC_NUMBER;
		    /* even though the netdest uses the same default , notify it. */

		    p_netdest_filter->SetChunkSyncNumber(INITIAL_COMMAND_SYNC_NUMBER);

		    m_current_live_to_net_command = E_COMMAND_TYPE_SET_SPEED;
		    m_p_command_handler->Send(net_command);
		}
	    }
	    break;
	case E_JOB_OPERATION_UNDO:

	    break;

	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }

}
void ITEM::SetSpeedOverTheNetDoneCallbackHandler(
    _in_  uint32_t   speed,
    _in_  MS_STATUS  ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO("SetSpeedOverTheNetDoneCallbackHandler");
    XDEBUG_TRACE1_0("in");
    m_current_live_to_net_command = E_COMMAND_TYPE_INVALID;
    GRAPH_ENGINE::JobDone(&m_graphs[m_current_graph_index],
			MS_JOB_ID_SET_INITIAL_SPEED_OVER_NETWORK,
			ms_status);
}

void ITEM::StreamingModeSetCallbackHandler(MS_STATUS result)
{
    XDEBUG_DEFINE_FUNC_INFO("StreamingModeSetCallback");
    XDEBUG_TRACE1_0("IN");
    m_current_live_to_net_command = E_COMMAND_TYPE_INVALID;
    GRAPH_ENGINE::JobDone(&m_graphs[m_current_graph_index],
			  MS_JOB_ID_SET_STREAMING_MODE_OVER_NETWORK,
			  result);

}

void ITEM::HandleGetLastInjectedPositionJob(JOB_OPERATION   operation)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleGetLastInjectedPositionJob");

    XDEBUG_TRACE1_0("In");
    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    MS_ASSERT_ZERO("Unexpected DO operation");
	    break;

	case E_JOB_OPERATION_UNDO:
            /* relevant only for vertical client, where connection retry (stop-free-prepare-run) is supported */
	    if (((m_xcon_type == MS_XCON_TYPE_PLAYBACK_TO_NETWORK) ||
                 (m_xcon_type == MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK)) &&
		(m_is_horizontal_client == false))
	    {
		/* This job is part of 'stop' operation (undo of graph RUN_PLAYBACK_TO_NET).
		   We wish to save the last position injectet by the server on playback-to-net,
		   in order to enable restarting the playback (on following 'run' request) - from the same position.
		   This is required when handling exceptions (WP1327): the expected scenario upon exception on server
		   is 'stop'->'free'->'prepare'->'run' on the same media-connection, while the last playback-position (which
		   cannot be queried from the client - due to network-exception) should be maintained.
		   Since the Command-handler inside TRANSCONT is already destructed at this stage (see graph's jobs order) -
		   TRANSCONT will not query the position from the client, but instead it will query netdest for the last packet it sent. */
		m_p_transition_controller->GetPosition(GetLastInjectedPositionDoneCallback);
	    }
	    else
	    {
		GRAPH_ENGINE::JobUndone(&m_graphs[m_current_graph_index],
					MS_JOB_ID_GET_LAST_INJECTED_POSITION);
	    }
	    break;

	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

void ITEM::GetLastInjectedPositionDoneCallbackHandler(_in_ XI64         position_milli,
						      _in_ MS_STATUS    ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO("GetLastInjectedPositionDoneCallbackHandler");
    XDEBUG_TRACE1_0("in");

    /* set item position data */
    m_position_time64 = position_milli;
    m_position_ref_point = MS_REF_POINT_START;

    XDEBUG_TRACE1_3("Item saved position: ref point=%d, position=[%ld, %lu].",
		    m_position_ref_point,
		    MSUTILS::XI64Hi(&m_position_time64),
		    MSUTILS::XI64Low(&m_position_time64));

    GRAPH_ENGINE::JobUndone(&m_graphs[m_current_graph_index],
			  MS_JOB_ID_GET_LAST_INJECTED_POSITION);
}

void ITEM::HandleCloseNetworkConnectionJob(
    JOB_OPERATION   operation)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleCloseNetworkConnectionJob");

    NETDEST_FILTER *p_netdest_filter;
    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE1_0("In");
    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    MS_ASSERT_ZERO("Unexpected DO operation");
	    break;

	case E_JOB_OPERATION_UNDO:
	    /* NOTE: This job is relevant ONLY for vertical client */
            if(((m_xcon_type == MS_XCON_TYPE_PLAYBACK_TO_NETWORK) ||
                (m_xcon_type == MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK) ||
	        (m_xcon_type == MS_XCON_TYPE_LIVE_TO_NET)) &&
	       (m_is_horizontal_client == false))
	    {
		/* get a pointer to netdest filter, in order to update it with the params */
		p_netdest_filter = (NETDEST_FILTER*)GetFilter(E_MS_FILTER_TYPE_NET_DEST);

		if (p_netdest_filter != XNULL)
		{
		    ms_status = p_netdest_filter->CloseConnection(CloseConnectionJobDoneCallback);
		}
		else /* failed to find filter */
		{
		    MS_ASSERT_ZERO("Failed to get NETDEST filter from item");
		    GRAPH_ENGINE::JobUndone(&m_graphs[m_current_graph_index],
					    MS_JOB_ID_CLOSE_VERTICAL_NET_CONNECTION);
		}
	    }
	    else
	    {
		GRAPH_ENGINE::JobUndone(&m_graphs[m_current_graph_index],
					MS_JOB_ID_CLOSE_VERTICAL_NET_CONNECTION);
	    }
	    break;

	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

void ITEM::HandleResetPreviousNetworkConnectionJob(
    JOB_OPERATION   operation)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleResetPreviousNetworkConnectionJob");

    NETDEST_FILTER *p_netdest_filter;
    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE1_0("In");
    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    MS_ASSERT_ZERO("Unexpected DO operation");
	    break;

	case E_JOB_OPERATION_UNDO:
	    /* NOTE: This job is relevant ONLY for vertical client (because the connection might be opened before RUN is called, unlike in horizontal client) */
            if(((m_xcon_type == MS_XCON_TYPE_PLAYBACK_TO_NETWORK) ||
                (m_xcon_type == MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK) ||
	        (m_xcon_type == MS_XCON_TYPE_LIVE_TO_NET)) &&
	       (m_is_horizontal_client == false))
	    {
		/* If data-socket was already connected - then close it */
		if (m_params.net_descriptors.net_params_bit_mask &
		    (uint32_t)E_ITEM_NET_PARAM_TYPE_DATA_SOCKET_INFO)
		{
		    XDEBUG_TRACE1_0("A data-channel socket should be closed");

		    /* get a pointer to netdest filter, in order to update it with the params */
		    p_netdest_filter = (NETDEST_FILTER*)GetFilter(E_MS_FILTER_TYPE_NET_DEST);

		    if (p_netdest_filter != XNULL)
		    {
			/* the command-channel socket will be closed in the ClosePrevConnectionDoneCallback, if needed */
			ms_status = p_netdest_filter->CloseConnection(ClosePrevConnectionJobDoneCallback);
		    }
		    else /* failed to find filter */
		    {
			ResetConnectionFlags(XTRUE);
			GRAPH_ENGINE::JobUndone(&m_graphs[m_current_graph_index],
						MS_JOB_ID_RESET_PREVIOUS_VERTICAL_CONNECTION);
		    }
		}
		else
		{
		    /* no connections exist. Anyway, reset flags */
		    XDEBUG_TRACE1_0("No Connection exist. Just reset flags.");
		    ResetConnectionFlags(XTRUE);
		    GRAPH_ENGINE::JobUndone(&m_graphs[m_current_graph_index],
					    MS_JOB_ID_RESET_PREVIOUS_VERTICAL_CONNECTION);
		}
	    }
	    else
	    {
		GRAPH_ENGINE::JobUndone(&m_graphs[m_current_graph_index],
					MS_JOB_ID_RESET_PREVIOUS_VERTICAL_CONNECTION);
	    }
	    break;

	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

/**
 * @brief Handles the MS_JOB_ID_OPEN_HORIZONTAL_NET_CONNECTION job.
 * @param operation
 * @temporal asynchronous
 */
void ITEM::HandleOpenHorizontalNetConnectionJob(
    JOB_OPERATION   operation)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleOpenHorizontalNetConnectionJob");
    MSCPP::NETDEST_FILTER *p_netdest = (NETDEST_FILTER*)GetFilter(E_MS_FILTER_TYPE_NET_DEST);
    XDEBUG_TRACE1_0("In");

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
            if (m_is_horizontal_client == true)
            {
		if (p_netdest != NULL)
		{
		    XDEBUG_TRACE1_0("Opening connection to horizontal client");
		    p_netdest->OpenConnection(HorizontalConnectionOpenedCallback);
		}
		else
		{
		    MS_ASSERT_ZERO("Failed to get NETDEST filter from item");
		    JobDone(MS_JOB_ID_OPEN_HORIZONTAL_NET_CONNECTION,
			    MS_STATUS_ERROR);
		}
	    }
	    else /* do nothing */
	    {
		JobDone(MS_JOB_ID_OPEN_HORIZONTAL_NET_CONNECTION,
			MS_STATUS_OK);
	    }
	    break;

	case E_JOB_OPERATION_UNDO:
	    if (m_is_horizontal_client == true)
            {
		if (p_netdest != NULL)
		{
		    XDEBUG_TRACE1_0("Closing connection to horizontal client");
		    p_netdest->CloseConnection(HorizontalConnectionClosedCallback);
		}
		else
		{
		    MS_ASSERT_ZERO("Failed to get NETDEST filter from item");
		    JobUndone(MS_JOB_ID_OPEN_HORIZONTAL_NET_CONNECTION);
		}
	    }
	    else /* do nothing */
            {
		JobUndone(MS_JOB_ID_OPEN_HORIZONTAL_NET_CONNECTION);
            }
	    break;

	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid operatino");
	    break;
    }
}

void ITEM::HorizontalConnectionOpenedCallback(
    _in_ MS_STATUS              ms_status,
    _in_ void                   *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HorizontalConnectionOpenedCallback");
    ITEM*       p_this = (ITEM*)p_user_data;

    if (ms_status == MS_STATUS_OK)
    {
	/* from this point netdest is responsible for the data socket info */
	XDEBUG_TRACE1_0("open connection succeeded. clear item DATA_SOCKET_INFO");
	/* clear data socket info param */
	p_this->m_params.net_descriptors.net_params_bit_mask &= ~((uint32_t)E_ITEM_NET_PARAM_TYPE_DATA_SOCKET_INFO);
	memset(&(p_this->m_params.net_descriptors.data_socket_info), 0, sizeof(HTTP_SOCKET_INFO));
    }

    p_this->JobDone(MS_JOB_ID_OPEN_HORIZONTAL_NET_CONNECTION, ms_status);
}

void ITEM::HorizontalConnectionClosedCallback(
    _in_ MS_STATUS              ms_status,
    _in_ void                   *p_user_data)
{
    ((ITEM*)p_user_data)->JobUndone(MS_JOB_ID_OPEN_HORIZONTAL_NET_CONNECTION);
}

void ITEM::HandleSetHorizontalReconnectionMonitorJob(
    JOB_OPERATION   operation)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSetHorizontalReconnectionMonitorJob");
    MSCPP::NETDEST_FILTER *p_netdest = (NETDEST_FILTER*)GetFilter(E_MS_FILTER_TYPE_NET_DEST);

    XDEBUG_TRACE1_0("In");
    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    if(m_is_horizontal_client == true)
	    {
		MS_ASSERT(p_netdest != NULL);
		if ((p_netdest != NULL) && (p_netdest->IsConnectionOpened() == false))
		{
		    XDEBUG_WARN1_0("no GET request to serve (probably due to bad GET request or Head request that"
				    " arrives before GET request). set reconnection timer");
		    HandleHorizontalClientNetworkError(MS_STATUS_NETWORK_SOCKET_ERROR);
		}
	    }
	    GRAPH_ENGINE::JobDone(&m_graphs[m_current_graph_index],
				  MS_JOB_ID_SET_HORIZONTAL_RECONNECTION_MONITOR,
				  MS_STATUS_OK);
	    break;

	case E_JOB_OPERATION_UNDO:
	    if(m_horizontal_client_reconnection_monitor.timer.IsSet())
	    {
		XDEBUG_TRACE1_0("cancel horizontal client reconnection timer");
		m_horizontal_client_reconnection_monitor.timer.Cancel();
	    }
	    GRAPH_ENGINE::JobUndone(&m_graphs[m_current_graph_index],
				    MS_JOB_ID_SET_HORIZONTAL_RECONNECTION_MONITOR);
	    break;

	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

/**
 * @brief for convert shrec offset to vfile offset we are using m_vfile_start_time_offset_in_shrec.

    when working with horizontal client (e.g Transcoding / DLNA), the information we need to supply the client
    (e.g. available seek range) on PVR content should be aligned to vfile, as available range response need
    to start from offset 0. For convenience, this behavior will apply on RB content (where bof is changeable)
    as well - meaning that on first available range request we will return range that start from 0.
    once there is trim, the new available range will be relative to the first one.

    MS resolves available range request by quering MDI with shrec offset, and geting back shrec offset.
    we'll save m_vfile_start_time_offset_in_shrec in order to conver shrec to vfile.
 *
 */
void ITEM::HandleQueryVFileStartOffset(JOB_OPERATION   operation)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleQueryVFileStartOffset");
    XI64                 time_offset;
    XI64SetLong(&time_offset,0,0);

    XDEBUG_TRACE1_0("In");
    switch (operation)
    {
        case E_JOB_OPERATION_DO:
            if(m_is_horizontal_client == true)
            {
		MDI_SERVER_MetaMstConvertTime(
		    QueryVFileStartOffsetCallback,
		    this, /* user data */
		    m_meta_context,
		    (int)META_ORIGIN_RECORD_BEGIN,
		    time_offset);
            }
	    else
	    {
		GRAPH_ENGINE::JobDone(&m_graphs[m_current_graph_index],
				      MS_JOB_ID_QUERY_VFILE_START_OFFSET,
				      MS_STATUS_OK);
	    }
            break;

        case E_JOB_OPERATION_UNDO:
            MS_ASSERT_ZERO("Unexpected UNDO operation");
            break;

        case E_JOB_OPERATION_INVALID:
        case E_JOB_OPERATION_LAST:
            MS_ASSERT_ZERO("Invalid type of operation");
            break;
    }

}
void ITEM::QueryVFileStartOffsetCallback(
    _in_ void *                 user_data,
    _in_ const MDI_SERVER_INFO  *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("QueryVFileStartOffsetCallback");
    XDEBUG_TRACE1_0("In");
    ((ITEM*)user_data)->HandleQueryVFileStartOffsetCallback(p_info);
}

void ITEM::HandleQueryVFileStartOffsetCallback(_in_ const MDI_SERVER_INFO  *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleQueryVFileStartOffsetCallback");
    MS_STATUS ms_status = MS_STATUS_ERROR;
    XDEBUG_TRACE1_0("In");

    if ((MS_META_SUCCESS == p_info->ms_meta_status) ||
	(MS_META_WARN_BEFORE_BEGIN == p_info->ms_meta_status))
    {
	MS_ASSERT(XI64Equal(&m_vfile_start_time_offset_in_shrec, &ms_minus_one64));/* wasn't set yet */

        /* save anchor - vfile start offset (see .hpp file)*/
	XDEBUG_TRACE1_2("set m_vfile_start_time_offset_in_shrec with bof_time = (%d, %d)",
			MSUTILS::XI64Hi(&(p_info->u.convert_data.new_time)), MSUTILS::XI64Low(&(p_info->u.convert_data.new_time)));
	m_vfile_start_time_offset_in_shrec = p_info->u.convert_data.new_time;
	ms_status = MS_STATUS_OK;
    }
    else
    {
        XDEBUG_ASSERT_ZERO("calling metadata failed");
    }

    GRAPH_ENGINE::JobDone(&m_graphs[m_current_graph_index],
			  MS_JOB_ID_QUERY_VFILE_START_OFFSET,
			  ms_status);
}

/* Callback for run API timer */
void ITEM::RunLiveOrPlaybackToNetTimerCallback (_in_ TIMER_EVENT event,
						_in_ void *p_timer_owner)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("RunLiveOrPlaybackToNetTimerCallback");
    ITEM *p_timer_owner_item = (ITEM*) p_timer_owner;
    ITEM_EVENT item_event;

    XDEBUG_TRACE1_0("In");

    if (event == E_TIMER_EVENT_TICKED)
    {
	XDEBUG_TRACE1_0("Run time has expired. reporting error");
	item_event.type = E_ITEM_EVENT_TYPE_RUN_TIMER_EXPIRED;
	item_event.u.error.status = MS_STATUS_NETWORK_STREAMING_ERROR;
	p_timer_owner_item->m_item_event_callback(p_timer_owner_item, &item_event);
    }
}

void ITEM::ResetConnectionFlags(XBOOL  is_ready_for_connections)
{
    XDEBUG_DEFINE_FUNC_INFO("ResetConnectionFlags");

    /* currently relevant for vertical client only, where connection retry (stop-free-prepare-run) is supported */
    MS_ASSERT(m_is_horizontal_client == false);

    if (m_is_horizontal_client == false)
    {
	/* reset all http connections flags to default */
	m_http_connection_first_stage_passed = XFALSE;
        m_error_on_first_stage_occured = XFALSE;

        /* it is possible that old connections are discarded (reset), but new client-sockets are currently disabled,
           for example - after Stop and before Free the gateway should reject any new connection.
           As long as the flag m_command_connection_is_yet_to_be_received is false, any new connection will be rejected with a CONFLICT status. */
        if (is_ready_for_connections)
        {
            m_command_connection_is_yet_to_be_received = XTRUE;
        }
	/* also reset the data_socket and the command_socket in item_params */
	m_params.net_descriptors.net_params_bit_mask &= ~((uint32_t)E_ITEM_NET_PARAM_TYPE_DATA_SOCKET_INFO);
	m_params.net_descriptors.net_params_bit_mask &= ~((uint32_t)E_ITEM_NET_PARAM_TYPE_COMMAND_SOCKET_INFO);
    }
}

void ITEM::CloseConnectionDoneCallback(
    MS_STATUS result,
    void * user_data )
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CloseConnectionDoneCallback");
    XDEBUG_TRACE1_0("in");

    ITEM_ACTION_FSM_EVENT event;
    ITEM*       p_this = (ITEM*)user_data;

    /* If we are here - we're in the middle of Stop request. Reset previous connection's flags, but don't enable new connections yet (till after Free)
       (CQ596936) */
    p_this->ResetConnectionFlags(XFALSE);

    /* fire the actino undone event */
    event.type = E_ITEM_ACTION_FSM_EV_TYPE_UNDONE;
    event.u.done_event.result = result;
    event.u.done_event.p_out_params = NULL;
    p_this->ActionFsm(&event);
}

void ITEM::CloseConnectionJobDoneCallback(
    MS_STATUS result,
    void * user_data )
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CloseConnectionJobDoneCallback");
    XDEBUG_TRACE1_0("in");

    ITEM*       p_this = (ITEM*)user_data;

    /* If we are here - we're in the middle of Stop request. Reset previous connection's flags, but don't enable new connections yet (till after Free)
       (CQ596936) */
    p_this->ResetConnectionFlags(XFALSE);

    GRAPH_ENGINE::JobUndone(&p_this->m_graphs[p_this->m_current_graph_index],
			  MS_JOB_ID_CLOSE_VERTICAL_NET_CONNECTION);
}

void ITEM::ClosePrevConnectionJobDoneCallback(
    MS_STATUS result,
    void * user_data )
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ClosePrevConnectionJobDoneCallback");
    XDEBUG_TRACE1_0("in");

    ITEM*       p_this = (ITEM*)user_data;

    /* if command-channel socket exist - close it */
    if ((p_this->m_params.params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS) &&
	(p_this->m_params.net_descriptors.net_params_bit_mask & (uint32_t)E_ITEM_NET_PARAM_TYPE_COMMAND_SOCKET_INFO))
    {
	if ((p_this->m_p_command_handler != NULL) && (p_this->m_p_command_handler->IsActive()))
	{
	    /* In case of a playback, the transition controller is responsible to send commands over the net. */
	    if ((p_this->m_xcon_type == MS_XCON_TYPE_PLAYBACK_TO_NETWORK) ||
                (p_this->m_xcon_type == MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK))
	    {
		XDEBUG_TRACE1_0("going to call transition controller to close command handler");

		p_this->m_is_reseting_prev_connection = XTRUE;
		if (p_this->m_p_transition_controller != NULL)
		{
		    p_this->m_p_transition_controller->CloseCommandHandler(ServerPBCloseCommandCallback);
		}
	    }
	    else
	    {
		XDEBUG_TRACE1_0("calling COMMAND_HANDLER_Close");
		p_this->m_is_reseting_prev_connection = XTRUE;
		/* no need to call cancel, because this connection was never start running (otherwise, it was closed in Stop activity...) */
		p_this->m_p_command_handler->Close();
	    }
	}
	else
	{
	    /* command_handler was not yet created, but command-socket exists. close it. */
	    XDEBUG_TRACE1_1("sending conflict-error on command-socket %d, and closing",
			    p_this->m_params.net_descriptors.command_socket_info.socket_fd);
	    HTTP_NET_LAYER::SendErrorAndClose(p_this->m_params.net_descriptors.command_socket_info.http_server_handle,
					      p_this->m_params.net_descriptors.command_socket_info.socket_fd,
					      MS_STATUS_NETWORK_IP_ERR_CONFLICT);
	    p_this->ResetConnectionFlags(XTRUE);
	    GRAPH_ENGINE::JobUndone(&p_this->m_graphs[p_this->m_current_graph_index],
				    MS_JOB_ID_RESET_PREVIOUS_VERTICAL_CONNECTION);
	}
    }
    else
    {
	p_this->ResetConnectionFlags(XTRUE);
	GRAPH_ENGINE::JobUndone(&p_this->m_graphs[p_this->m_current_graph_index],
				MS_JOB_ID_RESET_PREVIOUS_VERTICAL_CONNECTION);
    }
}

void ITEM::ServerLiveOpenDoneCommandCallbackHandler(_in_ MS_STATUS 	 status)

{
    XDEBUG_DEFINE_FUNC_INFO("ServerLiveOpenDoneCommandCallback");
    XDEBUG_TRACE1_0("-IN-");

    GRAPH_ENGINE::JobDone(&m_graphs[m_current_graph_index],
			MS_JOB_ID_OPEN_COMMAND_NETWORK_CONNECTION,
			status);

}

void ITEM::ServerLiveCloseDoneCommandCallbackHandler(_in_ MS_STATUS 	 status)

{
    XDEBUG_DEFINE_FUNC_INFO("ServerLiveCloseDoneCommandCallback");
    XDEBUG_TRACE1_0("-IN-");

    /* the command_handler object is not destroyed, since it might be re-used in case the connection will be re-opened
       (with a new socket), i.e as part of WP1327-retry-mechanism */
/*     m_p_command_handler->~COMMAND_HANDLER(); */
/*     MEMORY_MGR::free(m_p_command_handler); */
    if (m_is_reseting_prev_connection)
    {
	m_is_reseting_prev_connection = XFALSE;
	ResetConnectionFlags(XTRUE);
	GRAPH_ENGINE::JobUndone(&m_graphs[m_current_graph_index],
				MS_JOB_ID_RESET_PREVIOUS_VERTICAL_CONNECTION);
    }
    else
    {
	GRAPH_ENGINE::JobUndone(&m_graphs[m_current_graph_index],
				MS_JOB_ID_OPEN_COMMAND_NETWORK_CONNECTION);
    }
}


void ITEM::ServerLiveCommandErrorCallbackHandler(_in_ MS_STATUS 	 status)
{
    XDEBUG_DEFINE_FUNC_INFO("ServerLiveCommandErrorCallbackHandler");

    XDEBUG_WARN1_1("got error cb from command handler, status = %d", status);

    /* sanity check */
    MS_ASSERT(m_p_command_handler != NULL);

    if(m_is_while_canceling_command == XTRUE)
    {
	if ((m_p_command_handler != NULL) && (m_p_command_handler->IsActive()))
	{
	    XDEBUG_TRACE1_0("got error cb while canceling - call close.");
	    m_is_while_canceling_command = XFALSE;
	    m_p_command_handler->Close();
	}
	else
	{
	    if (m_is_reseting_prev_connection)
	    {
		m_is_reseting_prev_connection = XFALSE;
		ResetConnectionFlags(XTRUE);
		GRAPH_ENGINE::JobUndone(&m_graphs[m_current_graph_index],
					MS_JOB_ID_RESET_PREVIOUS_VERTICAL_CONNECTION);
	    }
	    else
	    {
		GRAPH_ENGINE::JobUndone(&m_graphs[m_current_graph_index],
					MS_JOB_ID_OPEN_COMMAND_NETWORK_CONNECTION);
	    }
	}
    }
    else
    {
    /* complete the current action according to the current command */
    if (m_current_live_to_net_command == E_COMMAND_TYPE_SET_STREAMING_MODE)
    {
	StreamingModeSetCallbackHandler(status);
    }
    else if (m_current_live_to_net_command == E_COMMAND_TYPE_SET_SPEED)
    {
	SetSpeedOverTheNetDoneCallbackHandler(1000,
					      status);
    }
    else
    {
	XDEBUG_TRACE1_0("got error cb, while no operation is being done. probably from keep-alive mechanism.");
	FatalError(status);
    }
}
}


void ITEM::ServerLiveCommandRecivedCallback(_in_ void  		*p_user_data,
					      _in_ COMMAND_PARAMS  command_params)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ServerLiveCommandRecivedCallback");
    ITEM_VARIABLE item_var;
    ITEM* p_this = (ITEM*)p_user_data;
	NETDEST_FILTER *p_netdest_filter = (NETDEST_FILTER*)p_this->GetFilter(E_MS_FILTER_TYPE_NET_DEST);
    /* sanity check*/
    MS_ASSERT(p_user_data != NULL);

    XDEBUG_TRACE1_1("In, command type = %s",p_this->m_p_command_handler->CommandTypeToString(command_params.type));

    switch (command_params.type)
    {
	case E_COMMAND_TYPE_SET_SPEED:
	case E_COMMAND_TYPE_SET_STREAMING_MODE:
	case E_COMMAND_TYPE_FLUSH:
	case E_COMMAND_TYPE_POSITION_RETRIVED:
	case E_COMMAND_TYPE_GET_POSITION:
	    MS_ASSERT_ZERO("COMMAND: the server in Live should NOT reach here");
	    break;
	case E_COMMAND_TYPE_ESTABLISH_CONNECTION:
	    XDEBUG_TRACE1_0("COMMAND: LIVE command channel established callback , do nothing...");

	    break;
	case E_COMMAND_TYPE_COMMAND_COMPLETED:
	    /*@tbd: need to make sure this is speed commnad , need to add flags in the complete structure. */
	    switch(command_params.u.command_compleated_params.concrete_command_complete_type)
	    {
		case E_CONCRETE_COMMAND_COMPLETED_SPEED:
	    		SetSpeedOverTheNetDoneCallback(p_this,
					   1000,
					   command_params.u.command_compleated_params.result);
		break;
		case E_CONCRETE_COMMAND_COMPLETED_SET_STREAMING_MODE:
			/*set the jitter that we set on the client for future use  */
		    item_var.type = E_ITEM_VAR_TYPE_CLOCKSYNC_JITTER_SET_ON_CLIENT;
		    item_var.u.clocksync_jitter_set_on_client.value = command_params.u.command_compleated_params.jitter_set_on_client;
		    p_this->SetVariable(&item_var);

			XDEBUG_TRACE1_1("COMMAND: client_buffer size=%ld",command_params.u.command_compleated_params.client_buffer_size);
			if (command_params.u.command_compleated_params.client_buffer_size <= 0)
			{
				MS_ASSERT_ZERO("invalid client buffer size received");
			}
			else
			{
				p_netdest_filter->SetMaxChunkSize(command_params.u.command_compleated_params.client_buffer_size);
			}

		    /*call the cb function  */
		    StreamingModeSetCallback(p_this,command_params.u.command_compleated_params.result);
		    break;
		case E_CONCRETE_COMMAND_COMPLETED_FLUSH:
		case E_CONCRETE_COMMAND_COMPLETED_LAST:
		case E_CONCRETE_COMMAND_COMPLETED_INVALID:
    		    MS_ASSERT_ZERO("this command should not have been completed in this state");
		    break;
	    }
	    break;
	case E_COMMAND_TYPE_INVALID:
	case E_COMMAND_TYPE_LAST:
	    MS_ASSERT_ZERO("invalid type of command recived");
	    break;

    }

}

void ITEM::ConnectionStopped(_in_ ITEM *p_this,_in_ ITEM_ACTION_LIST *p_action_list,_in_ MS_STATUS result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ConnectionStopped");
    XDEBUG_TRACE1_2("Internal action-list for stopping was completed. xcon_type = %d. result = %s",p_this->GetXconType(), MS_COMMON::StatusToString(result));
}
void ITEM::ConnectionRunningAfterSetPos(_in_ ITEM *p_this,_in_ ITEM_ACTION_LIST *p_action_list,_in_ ITEM_PARAMS *p_out_params,_in_ MS_STATUS result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ConnectionRunningAfterSetPos");
    XDEBUG_TRACE1_2("Internal action-list for set position and start streaming was completed. xcon_type = %d. result = %s",p_this->GetXconType(), MS_COMMON::StatusToString(result));
}

#endif


#ifdef MS_STREAM_IMPORT_FUSION

void ITEM::HandleGetLastDisplayedPositionJob(
    JOB_OPERATION   operation)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleGetLastDisplayedPositionJob");

    XDEBUG_TRACE1_0("In");
    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    MS_ASSERT_ZERO("Unexpected DO operation");
	    break;

	case E_JOB_OPERATION_UNDO:
            if(GetXconType() == MS_XCON_TYPE_CLIENT_IMPORT)
	    {
		m_p_transition_controller->GetPosition(GetLastDisplayedPositionDoneCallback);
	    }
	    else
	    {
		GRAPH_ENGINE::JobUndone(&m_graphs[m_current_graph_index],
				      MS_JOB_ID_GET_LAST_DISPLAYED_POSITION);
	    }
	    break;

	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

void ITEM::GetLastDisplayedPositionDoneCallback(_in_ ITEM        *p_this,
						 _in_ XI64         position_milli,
						 _in_ MS_STATUS    ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetLastDisplayedPositionDoneCallback");
    XDEBUG_TRACE1_0("in");

    /* set item position data */
    p_this->m_position_time64 = position_milli;
    p_this->m_position_ref_point = MS_REF_POINT_START;

    XDEBUG_TRACE1_3("Item saved position: ref point=%d, position=[%ld, %lu].",
		    p_this->m_position_ref_point,
		    MSUTILS::XI64Hi(&p_this->m_position_time64),
		    MSUTILS::XI64Low(&p_this->m_position_time64));

    GRAPH_ENGINE::JobUndone(&p_this->m_graphs[p_this->m_current_graph_index],
			  MS_JOB_ID_GET_LAST_DISPLAYED_POSITION);
}

#endif /* MS_STREAM_IMPORT_FUSION*/


/*---------------------------------------------------------------------------*/
void ITEM::HandleSetUDPTimeout(JOB_OPERATION   operation)
/*!<
  \Description: Handles the MS_JOB_ID_SET_UDP_TIMEOUT job
  \Parameters:
  \- operation : determines whether the caller request to do or undo the job
  \*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC_INFO("HandleSetUDPTimeout");
    XULONG timeoutToSet = UDPTimeout;

    XDEBUG_TRACE1_0("In");
    switch (operation)
    {
        case E_JOB_OPERATION_DO:
            if(m_p_source_filter != NULL)
            {
		if(m_xcon_type ==  MS_XCON_TYPE_IPTV_LIVE||
		   m_xcon_type == MS_XCON_TYPE_IPTV_RECORD)
		{
		    timeoutToSet = UDPIPTVTimeout;
		}
#if defined (ENABLE_UDP_CLIENT) || defined (ENABLE_IPTV_LIVE)
		((PULL_NETSRC_FILTER*)GetFirstFilter())->SetUDPTimeout(timeoutToSet);
#endif /* ENABLE_UDP_CLIENT || ENABLE_IPTV_LIVE */
                JobDone(MS_JOB_ID_SET_UDP_TIMEOUT,MS_STATUS_OK);
            }
            else
            {
                JobDone(MS_JOB_ID_SET_UDP_TIMEOUT,MS_STATUS_ERROR);
            }
            break;
        case E_JOB_OPERATION_UNDO:
        case E_JOB_OPERATION_INVALID:
        case E_JOB_OPERATION_LAST:
            MS_ASSERT_ZERO("Invalid type of operation");
            break;
    }
}

#ifdef ENABLE_UDP_CLIENT
/*---------------------------------------------------------------------------*/
void ITEM::HandleDoNotConsiderTimeoutAsErrorJob(JOB_OPERATION   operation)
/*!<
  \Description: Handles the MS_JOB_ID_DO_NOT_CONSIDER_TIMEOUT_AS_ERROR job
  \Parameters:
  \- operation : determines whether the caller request to do or undo the job
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleDoNotConsiderTimeoutAsErrorJob");

    XDEBUG_TRACE1_0("In");
    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    if(m_p_source_filter != NULL)
	    {
		((PULL_NETSRC_FILTER*)m_p_source_filter)->DoNotConsiderTimeoutAsError();
		JobDone(MS_JOB_ID_DO_NOT_CONSIDER_TIMEOUT_AS_ERROR,MS_STATUS_OK);
	    }
	    else
	    {
		JobDone(MS_JOB_ID_DO_NOT_CONSIDER_TIMEOUT_AS_ERROR,MS_STATUS_ERROR);
	    }
	    break;
	case E_JOB_OPERATION_UNDO:
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}
#endif



#if defined(MS_ENABLE_DRM)
void ITEM::HandleDrmJobs(uint32_t job_id,
			 JOB_OPERATION operation)
{

    XDEBUG_DEFINE_FUNC_INFO("HandleDrmJobs");

    MS_STATUS 		 ms_status = MS_STATUS_OK;
    DRM_PULL_FILTER    	*p_drm_pull_filter;
    DRM_PUSH_FILTER 	*p_drm_push_filter;


    m_drm_job_ref_count = 0;

    /* must check if in DRM media connectiomn as there arte some jobs that are performed in
       graphs that are executed in non DRM connections also (e.g. mmap_chunk_input)
       and here the job will be executed even if no job was registered for them */
    if(IsDrmMediaConnection() == XFALSE)
    {
        XDEBUG_TRACE1_0("not a DRM media connection ignoring this job");

        if (operation == E_JOB_OPERATION_DO)
        {
            JobDone(job_id,
                    ms_status);
        }
        else if(operation == E_JOB_OPERATION_UNDO)
        {
            JobUndone(job_id);
        }
        else
        {
            MS_ASSERT_ZERO("unexpected job operation type");
        }
    }
    else
    {
        switch (m_xcon_type)
        {
            case MS_XCON_TYPE_LOCAL_PLAYBACK:
            case MS_XCON_TYPE_STREAM_FROM_NETWORK:

#ifdef SYSTEM_TYPE_FUSION /* SYSTEM_TYPE_FUSION */
                p_drm_pull_filter = (DRM_PULL_FILTER*)GetFilter(E_MS_FILTER_TYPE_DRM_PULL_FILTER);

                if (p_drm_pull_filter != XNULL)
                {
                    /* set to 1 as we're calling to only one DRM filter to perform the job */
                    m_drm_job_ref_count = 1;

                    p_drm_pull_filter->HandleJob(job_id,
                            operation);
                }
                else
                {
                    XDEBUG_ERR1_0("miss drm_pull filter instance");

                    XERR_RAISE (ms_status, MS_STATUS_ERROR);
                }

#else /* SYSTEM_TYPE_FUSION */
                /* currently in Evolution there is no DRM in those connections,
                   the actions that run these job wil not happen.
                   we have to ifdef out this code in Evolution as currently the drm_pull is not being compiled in Evolution */
                MS_ASSERT_ZERO("currently supported only in Fusion")
#endif /* SYSTEM_TYPE_FUSION */
                    break;
            case MS_XCON_TYPE_LIVE_TO_NET:
            case MS_XCON_TYPE_LOCAL_RECORD:
            case MS_XCON_TYPE_IPTV_RECORD:
#ifdef SYSTEM_TYPE_FUSION /* SYSTEM_TYPE_FUSION */
                p_drm_push_filter = (DRM_PUSH_FILTER*)GetFilter(E_MS_FILTER_TYPE_DRM_PUSH_FILTER);

                if (p_drm_push_filter != XNULL)
                {
                    /* set to 1 as we're calling to only one DRM filter to perform the job */
                    m_drm_job_ref_count = 1;

                    p_drm_push_filter->HandleJob(job_id,
                            operation);
                }
                else
                {
                    XDEBUG_ERR1_0("miss drm_push filter instance");

                    XERR_RAISE (ms_status, MS_STATUS_ERROR);
                }
#else /* SYSTEM_TYPE_FUSION */
                /* currently in Evolution there is no DRM in those connections,
                   the actions that run these job wil not happen.
                   we have to ifdef out this code in Evolution as currently the drm_pull is not being compiled in Evolution */
                MS_ASSERT_ZERO("currently supported only in Fusion")
#endif /* SYSTEM_TYPE_FUSION */
                    break;
            case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
                m_drm_job_ref_count = 0;

                /* in case of transcoding connection, we have 2 DRM filters in teh chain. both of them should perform the DRM jobs */

#ifdef SYSTEM_TYPE_FUSION
                if (MS_CONNECTION_ENCRYPTION_TYPE_DRM == m_connection_encryption_type)
                {
                    /* set to 2 as we're calling to 2 DRM filters to perform the job */
                    m_drm_job_ref_count = 2;

                    p_drm_pull_filter = (DRM_PULL_FILTER*)GetFilter(E_MS_FILTER_TYPE_DRM_PULL_FILTER);

                    if (p_drm_pull_filter != XNULL)
                    {
                        p_drm_pull_filter->HandleJob(job_id, operation);
                    }
                    else
                    {
                        XDEBUG_ERR1_0("miss drm_pull filters instance");

                        XERR_RAISE (ms_status, MS_STATUS_ERROR);
                    }
                }
                else
                {
                    /* set to 1 as we're calling only to 1 DRM filter to perform the job */
                    m_drm_job_ref_count = 1;
                }
#else /* in Evolution we don't have drm pull in the transcoding chain */
                /* set to 1 as we're calling only to 1 DRM filter to perform the job */
                m_drm_job_ref_count = 1;
#endif /*  SYSTEM_TYPE_FUSION */


                p_drm_push_filter = (DRM_PUSH_FILTER*)GetFilter(E_MS_FILTER_TYPE_DRM_PUSH_FILTER);

                if (p_drm_push_filter != XNULL)
                {

                    p_drm_push_filter->HandleJob(job_id,
                            operation);
                }
                else
                {
                    XDEBUG_ERR1_0("miss drm_push filters instance");

                    XERR_RAISE (ms_status, MS_STATUS_ERROR);
                }
                break;

            case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
                m_drm_job_ref_count = 0;

                /* in case of Play to net connection with DTCP, we have 2 DRM filters in teh chain. both of them should perform the DRM jobs */

#ifdef SYSTEM_TYPE_FUSION
                /* set to 2 as we're calling to 2 DRM filters to perform the job */
                m_drm_job_ref_count = 2;

                p_drm_pull_filter = (DRM_PULL_FILTER*)GetFilter(E_MS_FILTER_TYPE_DRM_PULL_FILTER);

                if (p_drm_pull_filter != XNULL)
                {
                    p_drm_pull_filter->HandleJob(job_id, operation);
                }
                else
                {
                    XDEBUG_ERR1_0("miss drm_pull filters instance");

                    XERR_RAISE (ms_status, MS_STATUS_ERROR);
                }
#else
                m_drm_job_ref_count = 1;
#endif /*  SYSTEM_TYPE_FUSION */


                p_drm_push_filter = (DRM_PUSH_FILTER*)GetFilter(E_MS_FILTER_TYPE_DRM_PUSH_FILTER);

                if (p_drm_push_filter != XNULL)
                {

                    p_drm_push_filter->HandleJob(job_id,
                            operation);
                }
                else
                {
                    XDEBUG_ERR1_0("miss drm_push filters instance");

                    XERR_RAISE (ms_status, MS_STATUS_ERROR);
                }
                break;

	    case MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK:
		m_drm_job_ref_count = 1;

		p_drm_push_filter = (DRM_PUSH_FILTER*)GetFilter(E_MS_FILTER_TYPE_DRM_PUSH_FILTER);

		if (p_drm_push_filter != XNULL)
		{
		    p_drm_push_filter->HandleJob(job_id, operation);
		}
		else
		{
		    XDEBUG_ERR1_0("miss drm_push filters instance");
		    XERR_RAISE (ms_status, MS_STATUS_ERROR);
		}
		break;

                /* NON DRM connections */
            case MS_XCON_TYPE_SERVER_PLAYBACK:
            case MS_XCON_TYPE_CLIENT_IMPORT:
            case MS_XCON_TYPE_FILE_TRANSFER:
            case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
            case MS_XCON_TYPE_IPTV_LIVE:
            case MS_XCON_TYPE_UDP_CLIENT:
            case MS_XCON_TYPE_UDP_TO_DEMUX:
            case MS_XCON_TYPE_LOCAL_BDL_RECORD:
            case MS_XCON_TYPE_LOCAL_LIVE:
            case MS_XCON_TYPE_SERVER_LIVE:
            case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
            case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
            case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
            case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
            case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
            case MS_XCON_TYPE_SERVER_EXPORT:
            case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
            case MS_XCON_TYPE_CLIENT_VOD:
            case MS_XCON_TYPE_DISK_COPY:
            case MS_XCON_TYPE_IP_CLIENT_VOD:
            case MS_XCON_TYPE_PLAY_USER_CONTENT:
            case MS_XCON_TYPE_INVALID:
            case MS_XCON_TYPE_LAST:
                XDEBUG_ERR1_0("job in unexpected connection type");
                XERR_RAISE (ms_status, MS_STATUS_ERROR);
                break;
        }
    }

XDEBUG_EXIT_POINT:

    /* if this function was failed we should report the status of teh job here, otehr wise it will be reported by the relevant DRM filter */
    if(ms_status != MS_STATUS_OK)
    {
        if (operation == E_JOB_OPERATION_DO)
        {
            JobDone(job_id,
                    ms_status);
        }
        else if(operation == E_JOB_OPERATION_UNDO)
        {
            JobUndone(job_id);
        }
        else
        {
            MS_ASSERT_ZERO("unexpected job operation type");
        }
    }

    return;
}

XBOOL ITEM::IsDrmMediaConnection()
{

    XBOOL is_drm_connection_type = XFALSE;

    switch (m_xcon_type)
    {
	case MS_XCON_TYPE_LOCAL_PLAYBACK:
	case MS_XCON_TYPE_LOCAL_RECORD:
	case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	case MS_XCON_TYPE_LIVE_TO_NET:
	case MS_XCON_TYPE_IPTV_RECORD:
#if defined(SYSTEM_TYPE_FUSION)
	    is_drm_connection_type = XTRUE;
#endif
	    break;
	case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
	case MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK:
	case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
	    is_drm_connection_type = XTRUE;
	    break;
	    /* NON DRM connections */
	case MS_XCON_TYPE_SERVER_PLAYBACK:
	case MS_XCON_TYPE_CLIENT_IMPORT:
	case MS_XCON_TYPE_FILE_TRANSFER:
	case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	case MS_XCON_TYPE_IPTV_LIVE:
	case MS_XCON_TYPE_UDP_CLIENT:
	case MS_XCON_TYPE_UDP_TO_DEMUX:
	case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	case MS_XCON_TYPE_LOCAL_LIVE:
	case MS_XCON_TYPE_SERVER_LIVE:
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	case MS_XCON_TYPE_SERVER_EXPORT:
	case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	case MS_XCON_TYPE_CLIENT_VOD:
	case MS_XCON_TYPE_DISK_COPY:
	case MS_XCON_TYPE_IP_CLIENT_VOD:
	case MS_XCON_TYPE_PLAY_USER_CONTENT:
	case MS_XCON_TYPE_INVALID:
	case MS_XCON_TYPE_LAST:
	    is_drm_connection_type = XFALSE;
	    break;
    }

    return is_drm_connection_type;
}

XBOOL ITEM::IsDrmPushMediaConnection()
{

    XBOOL is_drm_push_connection_type = XFALSE;

    switch (m_xcon_type)
    {
        case MS_XCON_TYPE_LOCAL_RECORD:
        case MS_XCON_TYPE_LIVE_TO_NET:
        case MS_XCON_TYPE_IPTV_RECORD:
#if defined(SYSTEM_TYPE_FUSION)
            is_drm_push_connection_type = XTRUE;
#endif
            break;
        case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
        case MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK:
        case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
            is_drm_push_connection_type = XTRUE;
            break;
            /* NON DRM PUSH connections */
        case MS_XCON_TYPE_STREAM_FROM_NETWORK:
        case MS_XCON_TYPE_LOCAL_PLAYBACK:
        case MS_XCON_TYPE_SERVER_PLAYBACK:
        case MS_XCON_TYPE_CLIENT_IMPORT:
        case MS_XCON_TYPE_FILE_TRANSFER:
        case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
        case MS_XCON_TYPE_IPTV_LIVE:
        case MS_XCON_TYPE_UDP_CLIENT:
        case MS_XCON_TYPE_UDP_TO_DEMUX:
        case MS_XCON_TYPE_LOCAL_BDL_RECORD:
        case MS_XCON_TYPE_LOCAL_LIVE:
        case MS_XCON_TYPE_SERVER_LIVE:
        case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
        case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
        case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
        case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
        case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
        case MS_XCON_TYPE_SERVER_EXPORT:
        case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
        case MS_XCON_TYPE_CLIENT_VOD:
        case MS_XCON_TYPE_DISK_COPY:
        case MS_XCON_TYPE_IP_CLIENT_VOD:
        case MS_XCON_TYPE_PLAY_USER_CONTENT:
        case MS_XCON_TYPE_INVALID:
        case MS_XCON_TYPE_LAST:
            is_drm_push_connection_type = XFALSE;
            break;
    }

    return is_drm_push_connection_type;
}

void ITEM::DrmJobDone(uint32_t job_id,
		      MS_STATUS ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO("DrmJobDone");

    m_drm_job_ref_count --;

    /* if it's smaller than 0, it says that job was reported as done more times than it was called to be done by us */
    MS_ASSERT(m_drm_job_ref_count >= 0);

    if(m_drm_job_ref_count == 0)
    {
	JobDone(job_id,
		ms_status);
    }
    return;
}

void ITEM::DrmJobUnDone(uint32_t job_id)
{

    XDEBUG_DEFINE_FUNC_INFO("DrmJobUnDone");

    m_drm_job_ref_count --;

    /* if it's smaller than 0, it says that job was reported as undone more times than it was called to be done by us */
    MS_ASSERT(m_drm_job_ref_count >= 0);

    if(m_drm_job_ref_count == 0)
    {
	JobUndone(job_id);
    }
    return;
}

void ITEM::HandleSetDrmSessionModeJob(JOB_OPERATION   operation)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSetDrmSessionModeJob");

    MS_STATUS 		 ms_status = MS_STATUS_OK;
    DRM_PULL_FILTER    	*p_drm_pull_filter;
    DRM_PUSH_FILTER 	*p_drm_push_filter;
    DRM_BUFFER_INFO      drm_buffer_info;
    ITEM_VARIABLE        item_var;
    char                 *p_device_name;

#ifdef ENABLE_TRANSCODING
    TRANSCODER_FILTER    *p_transcoder;
#endif
#ifdef SYSTEM_TYPE_FUSION
    BUFFERPUMP_FILTER    *p_buffer_pump;
#endif

    if (operation == E_JOB_OPERATION_DO)
    {
        switch (m_xcon_type)
        {
            case MS_XCON_TYPE_LOCAL_PLAYBACK:
            case MS_XCON_TYPE_STREAM_FROM_NETWORK:


#ifdef SYSTEM_TYPE_FUSION
                p_drm_pull_filter = (DRM_PULL_FILTER*)GetFilter(E_MS_FILTER_TYPE_DRM_PULL_FILTER);

                GetVariable(E_ITEM_VAR_TYPE_CHUNK_INPUT_DEV_NAME,
                        &item_var);

                /* setting the DRM session mode to internal. means the CGDRM should decide internally whether the operation it shouold do is encryption or decryption */
                if (p_drm_pull_filter != XNULL )
                {
                    p_drm_pull_filter->SetDrmSessionMode(E_DRM_SESSION_MODE_INTERNAL,
                            item_var.u.chunk_input_dev_name.chunk_input_dev_name);
                }
                else
                {
                    XDEBUG_ERR1_0("miss drm filters instances");

                    XERR_RAISE (ms_status, MS_STATUS_ERROR);
                }

#else /* SYSTEM_TYPE_FUSION */
                /* currently in Evolution there is no DRM in those connections,
                   the actions that run these job wil not happen.
                   we have to ifdef out this code in Evolution as currently the drm_pull is not being compiled in Evolution */
                MS_ASSERT_ZERO("currently SET_DRM_SESSION_MODE job in this connectioon type is supported only in Fusion")
#endif /* SYSTEM_TYPE_FUSION */

                    break;

            case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:

#ifdef SYSTEM_TYPE_FUSION
                p_drm_pull_filter = (DRM_PULL_FILTER*)GetFilter(E_MS_FILTER_TYPE_DRM_PULL_FILTER);
                p_drm_push_filter = (DRM_PUSH_FILTER*)GetFilter(E_MS_FILTER_TYPE_DRM_PUSH_FILTER);
                p_buffer_pump  	  = (BUFFERPUMP_FILTER*)GetFilter(E_MS_FILTER_TYPE_BUFFERPUMP);
                /* setting the DRM session mode to internal. means the VGDRM should decide internally whether the operation it shouold do is encryption or decryption */
                if (p_drm_pull_filter == XNULL ||
                        p_drm_push_filter == XNULL ||
                        p_buffer_pump     == XNULL)
                {
                    XDEBUG_ERR1_0("miss filters instances");
                    XERR_RAISE (ms_status, MS_STATUS_ERROR);
                }

                p_buffer_pump->GetDeviceParams(
                        &p_device_name,
                        &drm_buffer_info.address,
                        (uint32_t*)&drm_buffer_info.size,
                        &drm_buffer_info.device_instance);

                p_drm_pull_filter->SetDrmSessionMode(E_DRM_SESSION_MODE_DECRYPTION,
                        p_device_name); /* CMD Buffer */

                p_drm_push_filter->SetDrmSessionMode(E_DRM_SESSION_MODE_ENCRYPTION,
                        p_device_name); /* CMD Buffer */

                if(m_is_horizontal_client)
                {
                    p_drm_push_filter->SetDRMErrorHandlingMode(
                            DRM_PUSH_FILTER::DRM_ERROR_HANDLING_MODE_DLNA_AUTHORIZATION_ERROR);
                }
#else /* SYSTEM_TYPE_FUSION */
                /* currently in Evolution there is no DRM in this connection,
                   the actions that run these job wil not happen.
                   we have to ifdef out this code in Evolution as currently the drm_pull is not being compiled in Evolution */
                MS_ASSERT_ZERO("currently SET_DRM_SESSION_MODE job in this connectioon type is supported only in Fusion")
#endif /* SYSTEM_TYPE_FUSION */
                    break;
	    case MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK:
		p_drm_push_filter = (DRM_PUSH_FILTER*)GetFilter(E_MS_FILTER_TYPE_DRM_PUSH_FILTER);
		p_buffer_pump  	  = (BUFFERPUMP_FILTER*)GetFilter(E_MS_FILTER_TYPE_BUFFERPUMP);
		/* setting the DRM session mode to internal. means the VGDRM should decide internally whether the operation it shouold do is encryption or decryption */
		if (p_drm_push_filter == XNULL ||
		    p_buffer_pump     == XNULL)
		{
		    XDEBUG_ERR1_0("miss filters instances");
		    XERR_RAISE (ms_status, MS_STATUS_ERROR);
		}

		p_buffer_pump->GetDeviceParams(
		    &p_device_name,
		    &drm_buffer_info.address,
		    (uint32_t*)&drm_buffer_info.size,
		    &drm_buffer_info.device_instance);

	        if(p_drm_push_filter != XNULL)
                {
		    p_drm_push_filter->SetDrmSessionMode(E_DRM_SESSION_MODE_ENCRYPTION,
						         p_device_name); /* CMD Buffer */
                }
		break;

            case MS_XCON_TYPE_LIVE_TO_NET:
            case MS_XCON_TYPE_LOCAL_RECORD:
            case MS_XCON_TYPE_IPTV_RECORD:
                p_drm_push_filter = (DRM_PUSH_FILTER*)GetFilter(E_MS_FILTER_TYPE_DRM_PUSH_FILTER);

                GetVariable(E_ITEM_VAR_TYPE_DEMUX_OUTPUT_BUFFER,
                        &item_var);

                if (p_drm_push_filter != XNULL )
                {
                    p_drm_push_filter->SetDrmSessionMode(E_DRM_SESSION_MODE_INTERNAL,
                            item_var.u.demux_output_buffer.demux_output_name);
                }
                else
                {
                    XDEBUG_ERR1_0("miss drm filters instances");

                    XERR_RAISE (ms_status, MS_STATUS_ERROR);
                }

                break;

            case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:

#ifdef SYSTEM_TYPE_FUSION /* in Evolution we don't have drm pull in the transcoding chain */

    if (MS_CONNECTION_ENCRYPTION_TYPE_DRM == m_connection_encryption_type)
    {
	p_drm_pull_filter = (DRM_PULL_FILTER*)GetFilter(E_MS_FILTER_TYPE_DRM_PULL_FILTER);

	GetVariable(E_ITEM_VAR_TYPE_CHUNK_INPUT_DEV_NAME, &item_var);

	if (p_drm_pull_filter != XNULL )
	{
	    /* setting the drm_pull session mode */
	    p_drm_pull_filter->SetDrmSessionMode(E_DRM_SESSION_MODE_DECRYPTION,
						 item_var.u.chunk_input_dev_name.chunk_input_dev_name);

	}
	else
	{
	    XDEBUG_ERR1_0("miss drm pull filter instances");

	    XERR_RAISE (ms_status, MS_STATUS_ERROR);
	}
    }
#endif /* SYSTEM_TYPE_FUSION */

    /* cleaninig the drm_buffer_info for the next usage */
    memset(&drm_buffer_info, 0, sizeof(drm_buffer_info));
    memset(&item_var, 0, sizeof(item_var));
    p_device_name = NULL;

#ifdef ENABLE_TRANSCODING

    p_drm_push_filter = (DRM_PUSH_FILTER*)GetFilter(E_MS_FILTER_TYPE_DRM_PUSH_FILTER);
    p_transcoder = (TRANSCODER_FILTER*)GetFilter(E_MS_FILTER_TYPE_TRANSCODER);

    if (p_transcoder != NULL)
    {

	p_transcoder->GetDeviceParams(
                            &p_device_name,
                            &drm_buffer_info.address,
                            (uint32_t*)&drm_buffer_info.size,
                            &drm_buffer_info.device_instance);

    }
    else
    {
	XDEBUG_ERR1_0("miss transcoder filter instances");
	XERR_RAISE (ms_status, MS_STATUS_ERROR);
    }

    strcpy(drm_buffer_info.dev_name, p_device_name);

    XDEBUG_TRACE1_4("Transcoder buffer info: dev_name=%s, address=0x%x, size=%lu, device_instance=0x%x",
		    drm_buffer_info.dev_name,
		    drm_buffer_info.address,
		    drm_buffer_info.size,
		    drm_buffer_info.device_instance);

    if (p_drm_push_filter != XNULL )
    {
	/* setting the drm_push session mode */
	p_drm_push_filter->SetDrmSessionMode(E_DRM_SESSION_MODE_ENCRYPTION,
					     drm_buffer_info.dev_name);
                    p_drm_push_filter->SetDRMErrorHandlingMode(
			DRM_PUSH_FILTER::DRM_ERROR_HANDLING_MODE_FAIL_STREAMING_AUTHORIZATION_ERROR);
    }
    else
    {
	XDEBUG_ERR1_0("miss drm pull filter instances");

	XERR_RAISE (ms_status, MS_STATUS_ERROR);
    }
#else
    XDEBUG_ERR1_0("ENABLE_TRANSCODING is not true, but mcon type is MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET");
    XERR_RAISE (ms_status, MS_STATUS_ERROR);
#endif

                break;

            case MS_XCON_TYPE_SERVER_PLAYBACK:
            case MS_XCON_TYPE_CLIENT_IMPORT:
            case MS_XCON_TYPE_FILE_TRANSFER:
            case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
            case MS_XCON_TYPE_IPTV_LIVE:
            case MS_XCON_TYPE_UDP_CLIENT:
            case MS_XCON_TYPE_UDP_TO_DEMUX:
            case MS_XCON_TYPE_LOCAL_BDL_RECORD:
            case MS_XCON_TYPE_LOCAL_LIVE:
            case MS_XCON_TYPE_SERVER_LIVE:
            case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
            case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
            case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
            case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
            case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
            case MS_XCON_TYPE_SERVER_EXPORT:
            case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
            case MS_XCON_TYPE_CLIENT_VOD:
            case MS_XCON_TYPE_DISK_COPY:
            case MS_XCON_TYPE_IP_CLIENT_VOD:
            case MS_XCON_TYPE_PLAY_USER_CONTENT:
            case MS_XCON_TYPE_INVALID:
            case MS_XCON_TYPE_LAST:
                XDEBUG_ASSERT_ZERO("MS_JOB_ID_SET_DRM_SESSION_MODE in unexpected xcon type ");
                break;
        }
    }

XDEBUG_EXIT_POINT:

    if (operation == E_JOB_OPERATION_DO)
    {
        JobDone(MS_JOB_ID_SET_DRM_SESSION_MODE,
                ms_status);
    }
    else if(operation == E_JOB_OPERATION_UNDO)
    {
        MS_ASSERT_ZERO("unexpected UNDO job operation for MS_JOB_ID_SET_DRM_SESSION_MODE");
        JobUndone(MS_JOB_ID_SET_DRM_SESSION_MODE);
    }
    else
    {
        MS_ASSERT_ZERO("unexpected job operation type");
    }

    return;

}

void ITEM::HandleSetDrmBuffersJob(JOB_OPERATION   operation)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSetDrmBuffersJob");

    MS_STATUS 		 ms_status = MS_STATUS_OK;
    DRM_PULL_FILTER    	*p_drm_pull_filter;
    DRM_PUSH_FILTER 	*p_drm_push_filter;
    BUFFERPUMP_FILTER   *p_buffer_pump;
    DRM_BUFFER_INFO      drm_buffer_info;
    ITEM_VARIABLE        item_var;

    char                 *p_device_name;
#ifdef ENABLE_TRANSCODING
    TRANSCODER_FILTER    *p_transcoder;
#endif
#ifdef MS_FUSION_LEGACY_SUPPORTED
    DESCRAMBLER_FILTER  *p_descrambler;
#endif
    m_drm_job_ref_count = 0;

    /* must check if in DRM media connectiomn as there arte somejobs thatr are performed in
       graphs that are executed in non DRM connections also (e.g. mmap_chunk_input)
       and here the job will be executed even if no job was registered for them */
    if(IsDrmMediaConnection() == XFALSE)
    {
	XDEBUG_TRACE1_0("not a DRM media connection ignoring this job");

	if (operation == E_JOB_OPERATION_DO)
	{
	    JobDone(MS_JOB_ID_SET_DRM_BUFFERS,
		    ms_status);
	}
	else if (operation == E_JOB_OPERATION_UNDO)
	{
	    JobUndone(MS_JOB_ID_SET_DRM_BUFFERS);
	}
	else
	{
	    MS_ASSERT_ZERO("unexpected job operation type");
	}
    }
    else
    {
	if (operation == E_JOB_OPERATION_DO)
	{
	    switch (m_xcon_type)
	    {
		case MS_XCON_TYPE_LOCAL_PLAYBACK:
		case MS_XCON_TYPE_STREAM_FROM_NETWORK:

#ifdef SYSTEM_TYPE_FUSION
		    p_drm_pull_filter = (DRM_PULL_FILTER*)GetFilter(E_MS_FILTER_TYPE_DRM_PULL_FILTER);

		    GetVariable(E_ITEM_VAR_TYPE_CHUNK_INPUT_DEV_NAME,
				&item_var);

		    strncpy(drm_buffer_info.dev_name,
			    item_var.u.chunk_input_dev_name.chunk_input_dev_name,
			    strlen(item_var.u.chunk_input_dev_name.chunk_input_dev_name));

		    GetVariable(E_ITEM_VAR_TYPE_BUFFER,
				&item_var);

		    drm_buffer_info.address = item_var.u.buffer.address;
		    drm_buffer_info.size = item_var.u.buffer.size;
		    drm_buffer_info.device_instance = item_var.u.buffer.device_instance;

		    if(p_drm_pull_filter != XNULL)
		    {
			m_drm_job_ref_count++;
			p_drm_pull_filter->SetDrmBuffers(&drm_buffer_info,
							 SetDrmBuffersDoneCallback);
		    }
		    else
		    {
			XDEBUG_ERR1_0("miss drm pull filter instances");

			XERR_RAISE (ms_status, MS_STATUS_ERROR);
		    }
#else /* SYSTEM_TYPE_FUSION */
		    /* currently in Evolution there is no DRM in those connections,
		       the actions that run these job wil not happen.
		       we have to ifdef out this code in Evolution as currently the drm_pull is not being compiled in Evolution */
		    MS_ASSERT_ZERO("currently SET_DRM_BUFFERS job in this connectioon type is supported only in Fusion")
#endif /* SYSTEM_TYPE_FUSION */
		    break;

		case MS_XCON_TYPE_LIVE_TO_NET:
		case MS_XCON_TYPE_LOCAL_RECORD:
		case MS_XCON_TYPE_IPTV_RECORD:
		    p_drm_push_filter = (DRM_PUSH_FILTER*)GetFilter(E_MS_FILTER_TYPE_DRM_PUSH_FILTER);

		    GetVariable(E_ITEM_VAR_TYPE_DEMUX_OUTPUT_BUFFER,
				&item_var);

		    drm_buffer_info.address 	    = item_var.u.demux_output_buffer.demux_output_buffer_address;
		    drm_buffer_info.size 	    = item_var.u.demux_output_buffer.demux_output_buffer_size;
		    drm_buffer_info.device_instance = item_var.u.demux_output_buffer.demux_output_device_instance;

		    strncpy(drm_buffer_info.dev_name,
			    item_var.u.demux_output_buffer.demux_output_name,
			    strlen(item_var.u.demux_output_buffer.demux_output_name));

		    if(p_drm_push_filter != XNULL)
		    {
			m_drm_job_ref_count++;
			p_drm_push_filter->SetDrmBuffers(&drm_buffer_info,
							 SetDrmBuffersDoneCallback);
		    }
		    else
		    {
			XDEBUG_ERR1_0("miss drm push filter instances");

			XERR_RAISE (ms_status, MS_STATUS_ERROR);
		    }

		    break;

		case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
#ifdef ENABLE_TRANSCODING

		    p_drm_push_filter = (DRM_PUSH_FILTER*)GetFilter(E_MS_FILTER_TYPE_DRM_PUSH_FILTER);
		    p_transcoder      = (TRANSCODER_FILTER*)GetFilter(E_MS_FILTER_TYPE_TRANSCODER);

		    if (p_transcoder != NULL)
		    {
			p_transcoder->GetDeviceParams(
			    &p_device_name,
			    &drm_buffer_info.address,
			    (uint32_t*)&drm_buffer_info.size,
			    &drm_buffer_info.device_instance);
		    }
		    else
		    {
			XDEBUG_ERR1_0("miss transcoder filter instances");
			XERR_RAISE (ms_status, MS_STATUS_ERROR);
		    }

		    strcpy(drm_buffer_info.dev_name, p_device_name);

		    XDEBUG_TRACE1_4("Transcoder buffer info: dev_name=%s, address=0x%x, size=%lu, device_instance=0x%x",
				    drm_buffer_info.dev_name,
				    drm_buffer_info.address,
				    drm_buffer_info.size,
				    drm_buffer_info.device_instance);

		    if(p_drm_push_filter != XNULL)
		    {
			m_drm_job_ref_count++;
			/* setting the drm_push session mode */
			p_drm_push_filter->SetDrmBuffers(&drm_buffer_info,
							 SetDrmBuffersDoneCallback);
		    }
		    else
		    {
			XDEBUG_ERR1_0("miss drm push filter instances");

			XERR_RAISE (ms_status, MS_STATUS_ERROR);
		    }


#ifdef SYSTEM_TYPE_FUSION /* in Evolution DRM pull is not part of the transcoding chain */
                    if (MS_CONNECTION_ENCRYPTION_TYPE_DRM == m_connection_encryption_type)
                    {
		        p_drm_pull_filter = (DRM_PULL_FILTER*)GetFilter(E_MS_FILTER_TYPE_DRM_PULL_FILTER);

		        memset(&item_var, 0, sizeof(item_var));

		        GetVariable(E_ITEM_VAR_TYPE_CHUNK_INPUT_DEV_NAME,
				    &item_var);

		        strncpy(drm_buffer_info.dev_name,
			        item_var.u.chunk_input_dev_name.chunk_input_dev_name,
			        strlen(item_var.u.chunk_input_dev_name.chunk_input_dev_name));

		        GetVariable(E_ITEM_VAR_TYPE_BUFFER,
					      &item_var);

		        drm_buffer_info.address 	    = item_var.u.buffer.address;
		        drm_buffer_info.size 	    = item_var.u.buffer.size;
		        drm_buffer_info.device_instance = item_var.u.buffer.device_instance;


		        if(p_drm_pull_filter != XNULL)
		        {
			    m_drm_job_ref_count++;
			    /* setting the drm_pull session mode */
			    p_drm_pull_filter->SetDrmBuffers(&drm_buffer_info,
							 SetDrmBuffersDoneCallback);

		        }
		        else
		        {
			    XDEBUG_ERR1_0("miss drm push filter instances");

			    XERR_RAISE (ms_status, MS_STATUS_ERROR);
		        }
                    }
#endif /* SYSTEM_TYPE_FUSION */

#else /* ENABLE_TRANSCODING */

		    XDEBUG_ERR1_0("ENABLE_TRANSCODING is not true, but mcon type is MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET");
		    XERR_RAISE (ms_status, MS_STATUS_ERROR);
#endif /* ENABLE_TRANSCODING */
		    break;

		case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
		    p_buffer_pump  = (BUFFERPUMP_FILTER*)GetFilter(E_MS_FILTER_TYPE_BUFFERPUMP);

		    if (p_buffer_pump != NULL)
		    {
			p_buffer_pump->GetDeviceParams(
			    &p_device_name,
			    &drm_buffer_info.address,
			    (uint32_t*)&drm_buffer_info.size,
			    &drm_buffer_info.device_instance);
		    }
		    else
		    {
			XDEBUG_ERR1_0("miss buffer_pump filter instances");
			XERR_RAISE (ms_status, MS_STATUS_ERROR);
		    }

		    strcpy(drm_buffer_info.dev_name, p_device_name);

		    XDEBUG_TRACE1_4("buffer info: dev_name=%s, address=0x%x, size=%lu, device_instance=0x%x",
				    drm_buffer_info.dev_name,
				    drm_buffer_info.address,
				    drm_buffer_info.size,
				    drm_buffer_info.device_instance);

		    p_drm_pull_filter = (DRM_PULL_FILTER*)GetFilter(E_MS_FILTER_TYPE_DRM_PULL_FILTER);
		    if(p_drm_pull_filter != XNULL)
		    {
			m_drm_job_ref_count++;
			p_drm_pull_filter->SetDrmBuffers(&drm_buffer_info,
							 SetDrmBuffersDoneCallback);
		    }
		    else
		    {
			XDEBUG_ERR1_0("miss drm pull filter instances");

			XERR_RAISE (ms_status, MS_STATUS_ERROR);
		    }

		    p_drm_push_filter = (DRM_PUSH_FILTER*)GetFilter(E_MS_FILTER_TYPE_DRM_PUSH_FILTER);
		    if(p_drm_push_filter != XNULL)
		    {
			m_drm_job_ref_count++;
			/* setting the drm_push session mode */
			p_drm_push_filter->SetDrmBuffers(&drm_buffer_info,
							 SetDrmBuffersDoneCallback);
		    }
		    else
		    {
			XDEBUG_ERR1_0("miss drm push filter instances");

			XERR_RAISE (ms_status, MS_STATUS_ERROR);
		    }
		    break;

		case MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK:
#ifdef MS_FUSION_LEGACY_SUPPORTED
		    p_descrambler  = (DESCRAMBLER_FILTER*)GetFilter(E_MS_FILTER_TYPE_DESCRAMBLER);

		    if (p_descrambler != NULL)
		    {
			p_descrambler->GetDeviceParams(
			    &p_device_name,
			    &drm_buffer_info.address,
			    (uint32_t*)&drm_buffer_info.size,
			    &drm_buffer_info.device_instance);
		    }
		    else
		    {
			XDEBUG_ERR1_0("miss descrambler filter instances");
			XERR_RAISE (ms_status, MS_STATUS_ERROR);
		    }

		    strcpy(drm_buffer_info.dev_name, p_device_name);

		    XDEBUG_TRACE1_4("buffer info: dev_name=%s, address=0x%x, size=%lu, device_instance=0x%x",
				    drm_buffer_info.dev_name,
				    drm_buffer_info.address,
				    drm_buffer_info.size,
				    drm_buffer_info.device_instance);

		    p_drm_push_filter = (DRM_PUSH_FILTER*)GetFilter(E_MS_FILTER_TYPE_DRM_PUSH_FILTER);
		    if(p_drm_push_filter != XNULL)
		    {
			m_drm_job_ref_count++;
			/* setting the drm_push session mode */
			p_drm_push_filter->SetDrmBuffers(&drm_buffer_info,
							 SetDrmBuffersDoneCallback);
		    }
		    else
		    {
			XDEBUG_ERR1_0("miss drm push filter instances");

			XERR_RAISE (ms_status, MS_STATUS_ERROR);
		    }
#endif
		    break;
		case MS_XCON_TYPE_SERVER_PLAYBACK:
		case MS_XCON_TYPE_CLIENT_IMPORT:
		case MS_XCON_TYPE_FILE_TRANSFER:
		case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
		case MS_XCON_TYPE_IPTV_LIVE:
		case MS_XCON_TYPE_UDP_CLIENT:
		case MS_XCON_TYPE_UDP_TO_DEMUX:
		case MS_XCON_TYPE_LOCAL_BDL_RECORD:
		case MS_XCON_TYPE_LOCAL_LIVE:
		case MS_XCON_TYPE_SERVER_LIVE:
		case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
		case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
		case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
		case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
		case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
		case MS_XCON_TYPE_SERVER_EXPORT:
		case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
		case MS_XCON_TYPE_CLIENT_VOD:
		case MS_XCON_TYPE_DISK_COPY:
		case MS_XCON_TYPE_IP_CLIENT_VOD:
		case MS_XCON_TYPE_PLAY_USER_CONTENT:
		case MS_XCON_TYPE_INVALID:
		case MS_XCON_TYPE_LAST:
		    XDEBUG_ASSERT_ZERO("MS_JOB_ID_SET_DRM_SESSION_MODE in unexpected xcon type ");
		    break;
	    }
	}
    }
XDEBUG_EXIT_POINT:

    if(ms_status != MS_STATUS_OK)
    {
	if (operation == E_JOB_OPERATION_DO)
	{
	    JobDone(MS_JOB_ID_SET_DRM_BUFFERS,
		    ms_status);
	}
	else if(operation == E_JOB_OPERATION_UNDO)
	{
	    MS_ASSERT_ZERO("unexpected UNDO job operation for MS_JOB_ID_SET_DRM_SESSION_MODE");
	    JobUndone(MS_JOB_ID_SET_DRM_BUFFERS);
	}
	else
	{
	    MS_ASSERT_ZERO("unexpected job operation type");
	}
    }

    return;

}


/*---------------------------------------------------------------------------*/
void ITEM::SetDrmBuffersDoneCallback(_in_  ITEM      *p_this,
				     _in_ MS_STATUS ms_status)
{
    /* using the DrmJobDone to take care about the m_drm_job_ref_count*/
    p_this->DrmJobDone(MS_JOB_ID_SET_DRM_BUFFERS,
		       ms_status);

    return;
}
#endif /* MS_ENABLE_DRM */

/*---------------------------------------------------------------------------*/
void ITEM::HandleStartBufferingJob(JOB_OPERATION   operation)
/*!<
  \Description: Handles the MS_JOB_ID_START_BUFFERING job
  \Parameters:
  \- p_this : Pointer to the item.
  \- operation : determines whether the caller request to do or undo the job
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleStartBufferingJob");
    switch (operation)
    {
	case E_JOB_OPERATION_DO:

	    switch (m_xcon_type)
	    {
		case MS_XCON_TYPE_LOCAL_PLAYBACK:
		case MS_XCON_TYPE_SERVER_PLAYBACK:
		case MS_XCON_TYPE_CLIENT_IMPORT:
#ifdef ENABLE_PVR
			m_p_transition_controller->HandleBufferingJob(
			    XTRUE,
			    BufferingStartedCallback,
			    (void*)this);
#endif
		    break;
		case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
		case MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK:
#ifdef ENABLE_PVR
		    /* DLNA client - use horizontal transition controller  */
		    if (m_is_horizontal_client)
		    {
#ifdef ENABLE_STREAM_TO_NETWORK
			m_gw_to_horizon_transition_controller.HandleBufferingJob(
			    XTRUE,
			    BufferingStartedCallback,
			    (void*)this);
#endif /* ENABLE_STREAM_TO_NETWORK */
		    }
		    else
		    {
			m_p_transition_controller->HandleBufferingJob(
			    XTRUE,
			    BufferingStartedCallback,
			    (void*)this);
		    }
#endif
		    break;
		case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
#ifdef ENABLE_TRANSCODING
		    m_gw_to_horizon_transition_controller.HandleBufferingJob(
			XTRUE,
			BufferingStartedCallback,
			(void*)this);
#endif
		    break;
		case MS_XCON_TYPE_FILE_TRANSFER:
		case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER: /* @hack - need to call client transcont */
		case MS_XCON_TYPE_IPTV_LIVE:
		case MS_XCON_TYPE_IPTV_RECORD:
		    m_p_buffer_pump->ControlBuffering(
						XTRUE,
						BufferingStartedCallback,
			(void*)this);
		    break;

		case MS_XCON_TYPE_UDP_CLIENT:
		case MS_XCON_TYPE_UDP_TO_DEMUX:
#ifdef ENABLE_UDP_CLIENT
		    m_udp_transition_controller.HandleBufferingJob(XTRUE,
								     BufferingStartedCallback);
#endif
		    break;

		case MS_XCON_TYPE_STREAM_FROM_NETWORK:
#ifdef ENABLE_STREAM_FROM_NETWORK
		m_client_transition_controller.HandleBufferingJob(
						    XTRUE,
						    BufferingStartedCallback);
#endif
		    break;

		case MS_XCON_TYPE_LOCAL_BDL_RECORD:
		case MS_XCON_TYPE_LOCAL_RECORD:
		case MS_XCON_TYPE_LOCAL_LIVE:
		case MS_XCON_TYPE_SERVER_LIVE:
		case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
		case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
		case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
		case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
		case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
		case MS_XCON_TYPE_LIVE_TO_NET:
		case MS_XCON_TYPE_SERVER_EXPORT:
		case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
		    XDEBUG_ASSERT_ZERO("No buffer pump in this xcon type");
		    break;

		case MS_XCON_TYPE_CLIENT_VOD:
		case MS_XCON_TYPE_DISK_COPY:
		case MS_XCON_TYPE_IP_CLIENT_VOD:
		case MS_XCON_TYPE_PLAY_USER_CONTENT: /* different job */
		    XDEBUG_ASSERT_ZERO("Not implemented");
		    break;

		case MS_XCON_TYPE_INVALID:
		case MS_XCON_TYPE_LAST:
		    XDEBUG_ASSERT_ZERO("Not expected");
	    }
	    break;

	case E_JOB_OPERATION_UNDO:
	    switch (m_xcon_type)
	    {
		case MS_XCON_TYPE_LOCAL_PLAYBACK:
		case MS_XCON_TYPE_SERVER_PLAYBACK:
		case MS_XCON_TYPE_CLIENT_IMPORT:
#ifdef ENABLE_PVR
			m_p_transition_controller->HandleBufferingJob(
			    XFALSE,
			    BufferingStoppedCallback,
			    (void*)this);
#endif
			break;
		case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
		case MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK:
#ifdef ENABLE_PVR
		    /* DLNA client - use horizontal transition controller  */
		    if (m_is_horizontal_client)
		    {
#ifdef ENABLE_STREAM_TO_NETWORK
			m_gw_to_horizon_transition_controller.HandleBufferingJob(
			    XFALSE,
			    BufferingStoppedCallback,
			    (void*)this);
#endif /* ENABLE_STREAM_TO_NETWORK */
		    }
		    else
		    {
			m_p_transition_controller->HandleBufferingJob(
			    XFALSE,
			    BufferingStoppedCallback,
			    (void*)this);
		    }
#endif
		    break;
		case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
#ifdef ENABLE_TRANSCODING
		    m_gw_to_horizon_transition_controller.HandleBufferingJob(
			XFALSE,
			BufferingStoppedCallback,
			(void*)this);
#endif
		    break;
		case MS_XCON_TYPE_FILE_TRANSFER:
		case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER: /* @hack - need to call client transcont */
		case MS_XCON_TYPE_IPTV_LIVE:
		case MS_XCON_TYPE_IPTV_RECORD:
		    m_p_buffer_pump->ControlBuffering(
			XFALSE,
			BufferingStoppedCallback,
			(void*)this);
		    break;

		case MS_XCON_TYPE_UDP_CLIENT:
		case MS_XCON_TYPE_UDP_TO_DEMUX:
#ifdef ENABLE_UDP_CLIENT
		    m_udp_transition_controller.HandleBufferingJob(XFALSE,
								     BufferingStoppedCallback);
#endif
		    break;

		case MS_XCON_TYPE_STREAM_FROM_NETWORK:
#ifdef ENABLE_STREAM_FROM_NETWORK
		m_client_transition_controller.HandleBufferingJob(
					    XFALSE,
					    BufferingStoppedCallback);
#endif
		    break;

		case MS_XCON_TYPE_LOCAL_BDL_RECORD:
		case MS_XCON_TYPE_LOCAL_RECORD:
		case MS_XCON_TYPE_LOCAL_LIVE:
		case MS_XCON_TYPE_SERVER_LIVE:
		case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
		case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
		case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
		case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
		case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
		case MS_XCON_TYPE_LIVE_TO_NET:
		case MS_XCON_TYPE_SERVER_EXPORT:
		case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
		    XDEBUG_ASSERT_ZERO("No buffer pump in this xcon type");
		    break;

		case MS_XCON_TYPE_CLIENT_VOD:
		case MS_XCON_TYPE_DISK_COPY:
		case MS_XCON_TYPE_IP_CLIENT_VOD:
		case MS_XCON_TYPE_PLAY_USER_CONTENT: /* different job */
		    XDEBUG_ASSERT_ZERO("Not implemented");
		    break;

		case MS_XCON_TYPE_INVALID:
		case MS_XCON_TYPE_LAST:
		    XDEBUG_ASSERT_ZERO("Not expected");
	    }
	    break;

	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

#ifdef MS_ENABLE_PLAY_FROM_NON_TS

void ITEM::HandleUserContentStartPumpingAndBufferingJob(
    JOB_OPERATION   operation)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleUserContentStartPumpingAndBufferingJob");

    switch (operation)
    {
	case E_JOB_OPERATION_DO:

	    m_user_content_transition_controller->Start(UserContentPumpingAndBufferingStartedCallback);
	    break;

	case E_JOB_OPERATION_UNDO:
	    m_user_content_transition_controller->Stop(UserContentPumpingAndBufferingStoppedCallback);

	    break;

	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

#endif /* MS_ENABLE_PLAY_FROM_NON_TS */

void ITEM::SetIsTruncateSegmenedDownloadInPowerCutState(XBOOL is_power_cut_state)
{
    m_is_truncate_segmented_download_in_power_cut_state = is_power_cut_state;
}

#if defined  ENABLE_PVR  || defined ENABLE_STREAM_FROM_NETWORK

void ITEM::HandleGetSegmentedDownloadFileSizeJob(JOB_OPERATION   operation)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleGetSegmentedDownloadFileSizeJob");

    XDEBUG_ASSERT(m_xcon_type ==
		  MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    MS_ASSERT(m_params.params_bit_mask &
		      (uint32_t)E_ITEM_PARAM_TYPE_FILE_DEST);
	    if (XFALSE == m_is_truncate_segmented_download_in_power_cut_state)
	    {
		FS_SERVER_GetSize(GetSegmentedDownloadFileSizeCallback,
				  m_params.dest.file_dest.p_file_name,
				  this);
	    }
	    else
	    {
		FS_SERVER_GetSafeOffset(GetSegmentedDownloadFileSizeCallback,
					m_params.dest.file_dest.p_file_name,
					this);
	    }
	    break;

	case E_JOB_OPERATION_UNDO:
	    MS_ASSERT_ZERO("this operation is only valid in do");
	    break;

	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

void ITEM::GetSegmentedDownloadFileSizeCallback(_in_ FSSERVER_CLIENT_RESPONSE  *p_response)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetSegmentedDownloadFileSizeCallback");
    ITEM*      p_item;

    p_item = (ITEM*) p_response->p_user_data;
    if(p_response->response.response_get_size.size_stat ==
       E_FSSERVER_STATUS_SUCCESS)
    {
	XI64Set(&p_item->m_segmented_download_truncate_params.file_size_on_disk,&p_response->response.response_get_size.size);
	XDEBUG_TRACE1_2("get file size succeeded, size = (%ld, %lu)",
			XI64Hi(&p_item->m_segmented_download_truncate_params.file_size_on_disk),
			XI64Low(&p_item->m_segmented_download_truncate_params.file_size_on_disk));
    }
    else
    {
	XI64SetLong(&p_item->m_segmented_download_truncate_params.file_size_on_disk,0,0);
	XDEBUG_TRACE1_2("get file size failed, size = (%ld, %lu)",
			XI64Hi(&p_item->m_segmented_download_truncate_params.file_size_on_disk),
			XI64Low(&p_item->m_segmented_download_truncate_params.file_size_on_disk));
    }
    p_item->JobDone(MS_JOB_ID_GET_SEGMENTED_DOWNLOAD_FILE_SIZE,
		    MS_STATUS_OK);
}

void ITEM::HandleSetDliFileSizeJob(JOB_OPERATION   operation)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSetDliFileSizeJob");

    XDEBUG_ASSERT(m_xcon_type ==
		  MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
#ifdef ENABLE_SMOOTH_STREAMING
	    DLI_SERVER::SetFileSize(m_xcon, m_segmented_download_truncate_params.file_size_on_disk, SetDliFileSizeCallback, this);
#else
	    MS_ASSERT_ZERO("this operation is only valid in smooth streaming");
#endif
	    break;

	case E_JOB_OPERATION_UNDO:
	    MS_ASSERT_ZERO("this operation is only valid in do");
	    break;

	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

void ITEM::SetDliFileSizeCallback(XI64 size_from_dli, MS_STATUS op_status, void* user_data)
{
    ITEM* p_item = (ITEM*) user_data ;
    if (MS_STATUS_OK == op_status)
    {
	XI64Set(&p_item->m_segmented_download_truncate_params.file_size_by_dli,&size_from_dli);
    }

    p_item->JobDone(MS_JOB_ID_SET_DLI_FILE_SIZE,
		    op_status);
}

void ITEM::HandleTruncateSegmentedDownloadFileJob(JOB_OPERATION   operation)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleTruncateSegmentedDownloadFileJob");

    XDEBUG_ASSERT(m_xcon_type ==
		  MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:

	    XDEBUG_TRACE1_4("size from dli=(%ld,%lu), size on disk=(%ld,%lu)",
			    MSUTILS::XI64Hi(&m_segmented_download_truncate_params.file_size_by_dli),
			    MSUTILS::XI64Low(&m_segmented_download_truncate_params.file_size_by_dli),
			    MSUTILS::XI64Hi(&m_segmented_download_truncate_params.file_size_on_disk),
			    MSUTILS::XI64Low(&m_segmented_download_truncate_params.file_size_on_disk));

	    FS_SERVER_TruncateByDiskAlignment(TruncateSegmenedDownloadFileOnDiskCallback,
					      this,
					      m_params.dest.file_dest.p_file_name,
					      m_segmented_download_truncate_params.file_size_by_dli);
	    break;

	case E_JOB_OPERATION_UNDO:
	    MS_ASSERT_ZERO("this operation is only valid in do");
	    break;

	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

void ITEM::TruncateSegmenedDownloadFileOnDiskCallback(FSSERVER_CLIENT_RESPONSE *p_response)
{
    ITEM*     p_item = (ITEM*)  p_response->p_user_data;

    p_item->JobDone(MS_JOB_ID_TRUNCATE_SEGMENTED_DOWNLOAD_FILE,
		    MS_STATUS_OK);
}
#endif
#ifdef ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK
/*---------------------------------------------------------------------------*/
void ITEM::HandleTemporarilyStopBuffering(JOB_OPERATION   operation)
/*!<
  \Description: Handles the MS_JOB_ID_TEMPORARILY_STOP_BUFFERING
  \Parameters:
  \- p_this : Pointer to the item.
  \- operation : determines whether the caller request to do or undo the job
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleTemporarilyStopBuffering");
    XDEBUG_ASSERT(m_xcon_type ==
		  MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    /* for now send directly to BP */
	    m_p_buffer_pump->ControlBuffering(
					XFALSE,
					BufferingTemporarilyStoppedCallback,
					(void*)this);
	    break;

	case E_JOB_OPERATION_UNDO:
	    m_p_buffer_pump->ControlBuffering(
					XTRUE,
					BufferingTemporarilyStartedCallback,
					(void*)this);
	    break;

	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

/**
 * @brief Callback from the buffer pump when  it finished temporarily
 * stopping buffering. This will cause the job to complete
 * @pre
 *
 * @param p_this Pointer to the item
 * @param result The result
 *
 */
void ITEM::BufferingTemporarilyStoppedCallbackHandler(MS_STATUS result)
{

    GRAPH_ENGINE::JobDone(&m_graphs[m_current_graph_index],
			MS_JOB_ID_TEMPORARILY_STOP_BUFFERING,
			result);
}

/**
 * @brief Callback from the buffer pump when it temporarily
 * stopping buffering. This will cause the job to complete
 * @pre
 *
 * @param p_this Pointer to the item
 * @param result The result
 *
 */
void ITEM::BufferingTemporarilyStartedCallbackHandler(MS_STATUS result)
{

    GRAPH_ENGINE::JobUndone(&m_graphs[m_current_graph_index],
			  MS_JOB_ID_TEMPORARILY_STOP_BUFFERING);
}

/*---------------------------------------------------------------------------*/
void ITEM::HandleTemporarilyStopPumping(JOB_OPERATION   operation)
/*!<
  \Description: Handles the MS_JOB_ID_TEMPORARILY_STOP_PUMPING
  \Parameters:
  \- p_this : Pointer to the item.
  \- operation : determines whether the caller request to do or undo the job
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleTemporarilyStopPumping");

    XDEBUG_ASSERT(m_xcon_type ==
		  MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    m_p_buffer_pump->ControlPumping(
				      XFALSE,
				      PumpingTemporarilyStoppedCallback,
				      (void*)this);
	break;

	case E_JOB_OPERATION_UNDO:
	    m_p_buffer_pump->ControlPumping(
				      XTRUE,
				      PumpingTemporarilyStartedCallback,
				      (void*)this);
	    break;

	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

/**
 * @brief Callback from the transition controller when it finished
 * temporariy stopping pumping. This will cause the job to complete
 * @pre
 *
 * @param p_this Pointer to the item
 * @param result The result
 *
 */
void ITEM::PumpingTemporarilyStoppedCallback(MS_STATUS result)
{

    GRAPH_ENGINE::JobDone(&m_graphs[m_current_graph_index],
			MS_JOB_ID_TEMPORARILY_STOP_PUMPING,
			result);
}

/**
 * @brief Callback from the transition controller when it finished
 * temporarily starting pumping. This will cause the job to complete
 * @pre
 *
 * @param p_this Pointer to the item
 * @param result The result
 *
 */
void ITEM::PumpingTemporarilyStartedCallback(MS_STATUS result)
{

    GRAPH_ENGINE::JobUndone(&m_graphs[m_current_graph_index],
			MS_JOB_ID_TEMPORARILY_STOP_PUMPING);
}



XBOOL ITEM::IsTrackingPosition()
{
    XDEBUG_DEFINE_FUNC_INFO("IsTrackingPosition");
    XDEBUG_TRACE1_2("tracking enabled %s, tracking_paused %s",
		    XBOOL_TO_STRING(m_track_position_time_enabled),
		    XBOOL_TO_STRING(m_track_position_time_paused));
    if ((m_track_position_time_enabled == XTRUE) 	&&
	(m_track_position_time_paused == XFALSE))
    {
	return XTRUE;
    }
    return XFALSE;
}

void ITEM::CalculateCurrentPositionByTimeSinceAnchor(XLONG anchor_speed,
						       XI64 *p_current_pos)
{
    XDEBUG_DEFINE_FUNC_INFO("CalculateCurrentPositionByTimeSinceAnchor");
    /* calculate current position based on last anchor time position
       and current speed */
    XI64 temp64;
    uint32_t current_time = MS_PORT_GetTimeInMilli();
    uint32_t time_diff = (MSUTILS::CalcualateTimeDiff(m_last_position_anchor_time,
						     current_time) *
			  (abs(anchor_speed)/1000));
    XDEBUG_TRACE1_2("prev position (%d, %u)",
		    MSUTILS::XI64Hi(&m_position_time64),
		    MSUTILS::XI64Low(&m_position_time64));
    XDEBUG_TRACE1_4("anchor %u, current %u, speed %d, diff %u",
		    m_last_position_anchor_time,
		    current_time, anchor_speed, time_diff);
    /* use xi64 to add time to current position */

    XI64SetLong(&temp64, 0, time_diff);
    if(anchor_speed >= 0)
    {
    XI64Add(p_current_pos, &m_position_time64, &temp64);
    }
    else /* speed < 0  */
    {
	XI64Sub(p_current_pos, &m_position_time64, &temp64);
	if (XI64Negative(p_current_pos))
	{
	    XI64Set(p_current_pos,&ms_zero64);
	}
    }


    XDEBUG_TRACE1_2("new position (%d, %u)",
		    MSUTILS::XI64Hi(p_current_pos),
		    MSUTILS::XI64Low(p_current_pos));
}
#endif /* ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK */

#ifdef ENABLE_STREAM_TO_NETWORK
void ITEM::ServerPBConstructCommandCallback(void *p_user_data,MS_STATUS result)
{
    ((ITEM*)p_user_data)->ServerPBConstructCommandCallbackHandle(result);
}

void ITEM::ServerPBCloseCommandCallback(void *p_user_data,MS_STATUS result)
{
    ((ITEM*)p_user_data)->ServerPBCloseCommandCallbackHandle(result);
}
#endif
/*---------------------------------------------------------------------------*/
void ITEM::HandleStartTrackingPositionByTimeJob(JOB_OPERATION   operation)
/*!<
  \Description: Handles the MS_JOB_ID_START_TRACKING_POSITION_BY_TIME job
  \Parameters:
  \- p_this : Pointer to the item.
  \- operation : determines whether the caller request to do or undo the job
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleStartTrackingPositionByTimeJob");

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    m_track_position_time_enabled = XTRUE;
	    m_last_position_anchor_time = MS_PORT_GetTimeInMilli();
	    XDEBUG_TRACE1_1("do job, set new anchor to %ld",
			    m_last_position_anchor_time);

	    GRAPH_ENGINE::JobDone(&m_graphs[m_current_graph_index],
				MS_JOB_ID_START_TRACKING_POSITION_BY_TIME,
				MS_STATUS_OK);
	    break;

	case E_JOB_OPERATION_UNDO:
	    m_track_position_time_enabled = XFALSE;
	    GRAPH_ENGINE::JobUndone(&m_graphs[m_current_graph_index],
				  MS_JOB_ID_START_TRACKING_POSITION_BY_TIME);
	    break;

	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

/**
 * @brief Callback from the transition controller when it finished
 * starting buffering. This will cause the job to complete
 * @pre
 *
 * @param p_this Pointer to the item
 * @param result The result
 *
 */
void ITEM::BufferingStartedCallbackHandler(MS_STATUS result)
{

    GRAPH_ENGINE::JobDone(&m_graphs[m_current_graph_index],
			MS_JOB_ID_START_BUFFERING,
			result);
}

/**
 * @brief Callback from the transition controller when it finished
 * stopping buffering. This will cause the job to complete
 * @pre
 *
 * @param p_this Pointer to the item
 * @param result The result
 *
 */
void ITEM::BufferingStoppedCallbackHandler(MS_STATUS result)
{
    GRAPH_ENGINE::JobUndone(&m_graphs[m_current_graph_index],
			MS_JOB_ID_START_BUFFERING);
}

/*---------------------------------------------------------------------------*/
void ITEM::HandleStartPumpingJob(JOB_OPERATION   operation)
/*!<
  \Description: Handles the MS_JOB_ID_START_PUMPING job
  \Parameters:
  \- p_this : Pointer to the item.
  \- operation : determines whether the caller request to do or undo the job
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleStartPumpingJob");
    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    switch (m_xcon_type)
	    {
		case MS_XCON_TYPE_LOCAL_PLAYBACK:
		case MS_XCON_TYPE_SERVER_PLAYBACK:
		case MS_XCON_TYPE_CLIENT_IMPORT:
#ifdef ENABLE_PVR
			m_p_transition_controller->HandlePumpingJob(
			    XTRUE,
			    PumpingStartedCallback,
			    (void*)this);
#endif
		    break;
		case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
		case MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK:
#ifdef ENABLE_PVR
		    /* DLNA client - use horizontal transition controller  */
		    if (m_is_horizontal_client)
		    {
#ifdef ENABLE_STREAM_TO_NETWORK
			m_gw_to_horizon_transition_controller.HandlePumpingJob(
			    XTRUE,
			    PumpingStartedCallback,
			    (void*)this);
#endif /* ENABLE_STREAM_TO_NETWORK */
		    }
		    else
		    {
			m_p_transition_controller->HandlePumpingJob(
			    XTRUE,
			    PumpingStartedCallback,
			    (void*)this);
		    }
#endif
		    break;
		case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
#ifdef ENABLE_TRANSCODING
		    m_gw_to_horizon_transition_controller.HandlePumpingJob(
			XTRUE,
			PumpingStartedCallback,
			(void*)this);
#endif
		    break;
		case MS_XCON_TYPE_FILE_TRANSFER:
		case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER: /* @hack - need to call client transcont */
		case MS_XCON_TYPE_IPTV_LIVE:
		case MS_XCON_TYPE_IPTV_RECORD:
		    m_p_buffer_pump->ControlPumping(
					      XTRUE,
					      PumpingStartedCallback,
			(void*)this);
		    break;

		case MS_XCON_TYPE_UDP_CLIENT:
		case MS_XCON_TYPE_UDP_TO_DEMUX:
#ifdef ENABLE_UDP_CLIENT
		    /*set the flag to true as we want to raise this event after we start pumping   */
		    XDEBUG_TRACE1_1("xcon=%d setting m_should_raise_initial_buffering_complete=true",m_xcon);
		    m_should_raise_initial_buffering_complete = true;
		    m_udp_transition_controller.HandlePumpingJob(XTRUE,
								 PumpingStartedCallback);
#endif
		    break;

		case MS_XCON_TYPE_STREAM_FROM_NETWORK:
#ifdef ENABLE_STREAM_FROM_NETWORK
		m_client_transition_controller.HandlePumpingJob(
					   XTRUE,
					   PumpingStartedCallback);
#endif
		    break;

		case MS_XCON_TYPE_LOCAL_BDL_RECORD:
		case MS_XCON_TYPE_LOCAL_RECORD:
		case MS_XCON_TYPE_LOCAL_LIVE:
		case MS_XCON_TYPE_SERVER_LIVE:
		case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
		case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
		case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
		case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
		case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
		case MS_XCON_TYPE_LIVE_TO_NET:
		case MS_XCON_TYPE_SERVER_EXPORT:
		case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
		    XDEBUG_ASSERT_ZERO("No buffer pump in this xcon type");
		    break;

		case MS_XCON_TYPE_CLIENT_VOD:
		case MS_XCON_TYPE_DISK_COPY:
		case MS_XCON_TYPE_IP_CLIENT_VOD:
		case MS_XCON_TYPE_PLAY_USER_CONTENT: /* different job */
		    XDEBUG_ASSERT_ZERO("Not implemented");
		    break;

		case MS_XCON_TYPE_INVALID:
		case MS_XCON_TYPE_LAST:
		    XDEBUG_ASSERT_ZERO("Not expected");
	    }
	    break;

	case E_JOB_OPERATION_UNDO:
	    switch (m_xcon_type)
	    {
		case MS_XCON_TYPE_LOCAL_PLAYBACK:
		case MS_XCON_TYPE_SERVER_PLAYBACK:
		case MS_XCON_TYPE_CLIENT_IMPORT:
#ifdef ENABLE_PVR
			m_p_transition_controller->HandlePumpingJob(
			    XFALSE,
			    PumpingStoppedCallback,
			    (void*)this);
#endif
		    break;
		case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
		case MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK:
#ifdef ENABLE_PVR
		    /* DLNA client - use horizontal transition controller  */
		    if (m_is_horizontal_client)
		    {
#ifdef ENABLE_STREAM_TO_NETWORK
			m_gw_to_horizon_transition_controller.HandlePumpingJob(
			    XFALSE,
			    PumpingStoppedCallback,
			    (void*)this);
#endif /* ENABLE_STREAM_TO_NETWORK */
		    }
		    else
		    {
			m_p_transition_controller->HandlePumpingJob(
			    XFALSE,
			    PumpingStoppedCallback,
			    (void*)this);
		    }
#endif
		    break;
		case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
#ifdef ENABLE_TRANSCODING
		    m_is_handling_pmt_change = false; /* reset flag on halt pumping */
			m_gw_to_horizon_transition_controller.HandlePumpingJob(
			    XFALSE,
			    PumpingStoppedCallback,
			    (void*)this);
#endif
		    break;
		case MS_XCON_TYPE_FILE_TRANSFER:
		case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER: /* @hack - need to call client transcont */
		case MS_XCON_TYPE_IPTV_LIVE:
		case MS_XCON_TYPE_IPTV_RECORD:
		    m_p_buffer_pump->ControlPumping(
					      XFALSE,
					      PumpingStoppedCallback,
			(void*)this);
		    break;

		case MS_XCON_TYPE_UDP_CLIENT:
		case MS_XCON_TYPE_UDP_TO_DEMUX:
#ifdef ENABLE_UDP_CLIENT
		    m_udp_transition_controller.HandlePumpingJob(XFALSE,
								 PumpingStoppedCallback);
#endif
		    break;

		case MS_XCON_TYPE_STREAM_FROM_NETWORK:
#ifdef ENABLE_STREAM_FROM_NETWORK
		m_client_transition_controller.HandlePumpingJob(
						  XFALSE,
						  PumpingStoppedCallback);
#endif
		    break;

		case MS_XCON_TYPE_LOCAL_BDL_RECORD:
		case MS_XCON_TYPE_LOCAL_RECORD:
		case MS_XCON_TYPE_LOCAL_LIVE:
		case MS_XCON_TYPE_SERVER_LIVE:
		case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
		case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
		case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
		case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
		case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
		case MS_XCON_TYPE_LIVE_TO_NET:
		case MS_XCON_TYPE_SERVER_EXPORT:
		case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
		    XDEBUG_ASSERT_ZERO("No buffer pump in this xcon type");
		    break;

		case MS_XCON_TYPE_CLIENT_VOD:
		case MS_XCON_TYPE_DISK_COPY:
		case MS_XCON_TYPE_IP_CLIENT_VOD:
		case MS_XCON_TYPE_PLAY_USER_CONTENT: /* different job */
		    XDEBUG_ASSERT_ZERO("Not implemented");
		    break;

		case MS_XCON_TYPE_INVALID:
		case MS_XCON_TYPE_LAST:
		    XDEBUG_ASSERT_ZERO("Not expected");
	    }
	    break;

	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}


/**
 * @brief Callback from the transition controller when it finished
 * starting the bufferin.
 * @pre
 *
 * @param result The result
 *
 */
void ITEM::ResumeBufferingAfterDRMAuthErrorCallbackHandler(MS_STATUS result)
{
    XDEBUG_DEFINE_FUNC_INFO("ITEM::ResumeBufferingAfterDRMAuthErrorCallbackHandler");
    ITEM_ACTION_FSM_EVENT event;
    XDEBUG_TRACE1_1("In, result = %s", MS_COMMON::StatusToString(result));
    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
    event.u.done_event.result = result;
    event.u.done_event.p_out_params = NULL;
    ActionFsm(&event);
}

/**
 * @brief Callback from the transition controller when it finished
 * stoppingthe buffering.
 * @pre
 *
 * @param result The result
 *
 */
void ITEM::HaltBufferingAfterDRMAuthErrorCallbackHandler(MS_STATUS result)
{
    XDEBUG_DEFINE_FUNC_INFO("ITEM::HaltBufferingAfterDRMAuthErrorCallbackHandler");
    XDEBUG_TRACE1_0("In");
}


/**
 * @brief Callback from the transition controller when it finished
 * starting pumping. This will cause the job to complete
 * @pre
 *
 * @param p_this Pointer to the item
 * @param result The result
 *
 */
void ITEM::PumpingStartedCallbackHandler(MS_STATUS result)
{

    GRAPH_ENGINE::JobDone(&m_graphs[m_current_graph_index],
			MS_JOB_ID_START_PUMPING,
			result);
}

/**
 * @brief Callback from the transition controller when it finished
 * stopping pumping. This will cause the job to complete
 * @pre
 *
 * @param p_this Pointer to the item
 * @param result The result
 *
 */
void ITEM::PumpingStoppedCallbackHandler(MS_STATUS result)
{

    /* reset the last cached error, becasue stopping the stream means resetting all previous flags/states/statuses
       - in order to be ready to next 'run' - in a clean state */
    if (m_cached_net_error != MS_STATUS_OK)
    {
        m_cached_net_error = MS_STATUS_OK;
    }

    GRAPH_ENGINE::JobUndone(&m_graphs[m_current_graph_index],
			    MS_JOB_ID_START_PUMPING);
}

#ifdef ENABLE_STREAM_TO_NETWORK

void ITEM::SetSpeedOverTheNetDoneCallback(
    _in_  ITEM       *p_item,
    _in_  uint32_t   speed,
    _in_  MS_STATUS  ms_status)
{
    p_item->SetSpeedOverTheNetDoneCallbackHandler(speed,ms_status);
}

void ITEM::GetLastInjectedPositionDoneCallback(_in_ ITEM        *p_item,
					       _in_ XI64         position_milli,
					       _in_ MS_STATUS    ms_status)
{
    p_item->GetLastInjectedPositionDoneCallbackHandler(position_milli, ms_status);
}

void ITEM::StreamingModeSetCallback(void *p_user_data,
				    MS_STATUS result)
{
   ((ITEM*)p_user_data)->StreamingModeSetCallbackHandler(result);
}


void ITEM::ServerLiveOpenDoneCommandCallback(
    _in_ void            *p_user_data,
    _in_ MS_STATUS 	 status)
{
    ((ITEM*)p_user_data)->ServerLiveOpenDoneCommandCallbackHandler(status);
}

void ITEM::ServerLiveCloseDoneCommandCallback(
    _in_ void            *p_user_data,
    _in_ MS_STATUS 	 status)
{
    ((ITEM*)p_user_data)->ServerLiveCloseDoneCommandCallbackHandler(status);
}

void ITEM::ServerLiveCommandErrorCallback(
    _in_ void            *p_user_data,
    _in_ MS_STATUS 	 status)
{
    ((ITEM*)p_user_data)->ServerLiveCommandErrorCallbackHandler(status);
}

#endif

#ifdef MS_ENABLE_PLAY_FROM_NON_TS

void ITEM::UserContentPumpingAndBufferingStartedCallbackHandler(MS_STATUS result)
{
    GRAPH_ENGINE::JobDone(&m_graphs[m_current_graph_index],
			MS_JOB_ID_USER_CONTENT_START_BUFFERING_AND_PUMPING,
			result);
}

void ITEM::UserContentPumpingAndBufferingStoppedCallbackHandler(MS_STATUS result)
{
    GRAPH_ENGINE::JobUndone(&m_graphs[m_current_graph_index],
			MS_JOB_ID_USER_CONTENT_START_BUFFERING_AND_PUMPING);
}

void ITEM::UserContentPumpingAndBufferingStartedCallback(ITEM *p_item,MS_STATUS result)
{
    p_item->UserContentPumpingAndBufferingStartedCallbackHandler(result);
}

void ITEM::UserContentPumpingAndBufferingStoppedCallback(ITEM *p_item,MS_STATUS result)
{
    p_item->UserContentPumpingAndBufferingStoppedCallbackHandler(result);
}
#endif /* MS_ENABLE_PLAY_FROM_NON_TS */

/*===========================================================================*/
void ITEM::GetVariable(
    _in_        ITEM_VARIABLE_TYPE type,
    _out_       ITEM_VARIABLE      *p_var)
{
    XDEBUG_DEFINE_FUNC_INFO("ITEM_GetVariable");

#ifdef ENABLE_PVR
    REMUX_FILTER *p_remux;
#endif
#if defined(ENABLE_STREAM_TO_NETWORK) && defined(MS_FUSION_LEGACY_SUPPORTED)
    DESCRAMBLER_FILTER *p_descrambler;
#endif /* defined(ENABLE_STREAM_TO_NETWORK) && defined(MS_FUSION_LEGACY_SUPPORTED) */

    /* nullify the variable */
    memset(p_var, 0, sizeof(ITEM_VARIABLE));

    /* Get variable by its type */
    switch (type)
    {
	case E_ITEM_VAR_TYPE_BUFFER:
	    /* store the buffer pointer and size */
	    /* @todo - do we have other chains with display chunk? */
	    if ((m_xcon_type == MS_XCON_TYPE_LOCAL_PLAYBACK) ||
		(m_xcon_type == MS_XCON_TYPE_CLIENT_IMPORT) ||
		(m_xcon_type == MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE) ||
		(m_xcon_type == MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD) ||
		(m_xcon_type == MS_XCON_TYPE_STREAM_FROM_NETWORK) ||
		(m_xcon_type == MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET))
	    {
		m_p_display_filter->GetBufferParams(
		    &p_var->u.buffer.address,
		    &p_var->u.buffer.size,
		    &p_var->u.buffer.device_instance);

	    }
	    else
	    {
		/* @todo with item per chain - all chains will set the values by
		   quering the relevant filter as done above */
		p_var->u.buffer.address = m_pumper_buffer;
		p_var->u.buffer.size = m_buffer_size;
		p_var->u.buffer.device_instance = DEVICE_INSTANCE_INVALID;
	    }
	    break;
	case E_ITEM_VAR_TYPE_MD_CONTEXT:
	    p_var->u.metadata_context.context = m_meta_context;
	    break;
	case E_ITEM_VAR_TYPE_MD_SUPPORTED_FEATURES:
	    p_var->u.metadata_features.features_version = m_meta_features_version;
	    p_var->u.metadata_features.features_bitmask = m_meta_features_bitmask;
	    break;
	case E_ITEM_VAR_TYPE_VGC_ABR_HANDLE:
	    p_var->u.vgc_abr_handle.handle = m_vgc_abr_handle;
	    break;
	case E_ITEM_VAR_TYPE_VGC_ABR_VOD_HANDLE:
	    p_var->u.vgc_abr_vod_handle.handle = m_vgc_abr_vod_handle;
	    break;
	case E_ITEM_VAR_TYPE_VGC_ABR_VOD_ASSET_DESCRIPTOR:
	    p_var->u.vod_asset_descriptor.abr_vod_locator_handle = m_params.abr_vod_locator_handle;
	    break;
	case E_ITEM_VAR_TYPE_REVERSE_MAX_INJECTION:
	    /* get the maximum contiguous injection (bytes) in smooth reverse TM */
	    p_var->u.reverse_max_injection.max_injection = m_reverse_max_injection;
	    break;
	case E_ITEM_VAR_TYPE_REVERSE_OVERLAP:
	    /* get the requested overlap in smooth rewind TM */
	    p_var->u.reverse_overlap.overlap = m_reverse_overlap;
		break;
	case E_ITEM_VAR_TYPE_VIDEO_ENCODING_TYPE:
	    if (m_params.params_bit_mask &
		(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ENCODING)
	    {
		p_var->u.video_encoding.type = m_params.video_enc_type;
	    }
	    else
	    {
		/* Client did not set video encoding */
		p_var->u.video_encoding.type =
		    E_ITEM_VIDEO_ENCODING_TYPE_INVALID;
	    }
	    break;
	case E_ITEM_VAR_TYPE_HAS_ABR_SRC_URI:
	    if (m_params.params_bit_mask &
		(uint32_t)E_ITEM_PARAM_TYPE_PATH_SOURCE)
	    {
		p_var->u.has_abr_uri.has_uri = XTRUE;
	    }
	    else
	    {
		p_var->u.has_abr_uri.has_uri = XFALSE;
	    }
	    break;
	case E_ITEM_VAR_TYPE_HAS_VIDEO:
	    if (m_params.params_bit_mask &
		(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED)
	    {
		p_var->u.has_video.result = m_params.is_video_added;
	    }
	    else
	    {
		p_var->u.has_video.result = XFALSE;
	    }
	    break;
	case E_ITEM_VAR_TYPE_HAS_AUDIO:
	    if (m_params.params_bit_mask &
		(uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED)
	    {
		p_var->u.has_audio.result = m_params.is_audio_added;
	    }
	    else
	    {
		p_var->u.has_audio.result = XFALSE;
	    }
	    break;
	case E_ITEM_VAR_TYPE_HAS_SUBTITLES:
	    if (m_params.uc_params.uc_params_bitmask &
		(uint32_t)E_UC_PARAM_TYPE_SUBS_ADDED)
	    {
		p_var->u.has_subtitles.result = m_params.uc_params.is_subs_added;
	    }
	    else
	    {
		p_var->u.has_subtitles.result = XFALSE;
	    }
	    break;
	case E_ITEM_VAR_TYPE_VIDEO_PID:
	    if (m_params.params_bit_mask &
		(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_PID)
	    {
		p_var->u.video_pid.pid = m_params.video_pid;
	    }
	    else
	    {
                p_var->u.video_pid.pid = MS_INVALID_PID;
	    }
	    break;
	case E_ITEM_VAR_TYPE_AUDIO_PID:
	    if (m_params.params_bit_mask &
		(uint32_t)E_ITEM_PARAM_TYPE_AUDIO_PID)
	    {
		p_var->u.audio_pid.pid = m_params.audio_pid;
	    }
	    else
	    {
                p_var->u.audio_pid.pid = MS_INVALID_PID;
	    }
	    break;
	case E_ITEM_VAR_TYPE_SUBS_PID:
	    if (m_params.uc_params.uc_params_bitmask &
		(uint32_t)E_UC_PARAM_TYPE_SUBS_PID)
	    {
		p_var->u.subs_pid.pid = m_params.uc_params.subs_pid;
	    }
	    else
	    {
                p_var->u.subs_pid.pid = MS_INVALID_PID;
	    }
	    break;
	case E_ITEM_VAR_TYPE_SOURCE_FILE_NAME:
#ifndef MS_STREAM_IMPORT_FUSION
	    MS_ASSERT(m_params.params_bit_mask &
		      (uint32_t)E_ITEM_PARAM_TYPE_FILE_SOURCE);

	    /* return source file if it was supplied by client */
	    if (m_params.params_bit_mask &  (uint32_t)E_ITEM_PARAM_TYPE_FILE_SOURCE)
	    {
		p_var->u.source_file.p_name =
		    m_params.source.file_source.p_file_name;
	    }
	    else
	    {
		p_var->u.source_file.p_name = NULL;
	    }
#else
	    /* In SP client - the source param already holds the URL path, so we use
	       another param client_import_file_name to hold the vfile-name for local calculation
	       of file-size */
	    MS_ASSERT(m_params.params_bit_mask &
		      (uint32_t)E_ITEM_PARAM_TYPE_FILE_SOURCE ||
		      m_params.ext_params_bit_mask &
		      (uint32_t)E_ITEM_EXT_PARAM_TYPE_CLIENT_IMPORT_PLAY_INFO);

	    /* return source file if it was supplied by client */
	    if (m_params.params_bit_mask &  (uint32_t)E_ITEM_PARAM_TYPE_FILE_SOURCE)
	    {
		p_var->u.source_file.p_name =
		   m_params.source.file_source.p_file_name;
	    }
	    else
	    {
		if (m_params.ext_params_bit_mask &  (uint32_t)E_ITEM_EXT_PARAM_TYPE_CLIENT_IMPORT_PLAY_INFO)
		{
		    p_var->u.source_file.p_name =
			m_params.sp_play_info.vfile_name;
		    XDEBUG_TRACE1_1("using SP vfile name: %s", p_var->u.source_file.p_name);
		}
		else
		{
		    p_var->u.source_file.p_name = NULL;
		}
	    }
#endif
	    break;
	case E_ITEM_VAR_TYPE_SOURCE_PATH:
	    MS_ASSERT(m_params.params_bit_mask &
		      (uint32_t)E_ITEM_PARAM_TYPE_PATH_SOURCE);

	    /* return source file if it was supplied by client */
	    if (m_params.params_bit_mask &  (uint32_t)E_ITEM_PARAM_TYPE_PATH_SOURCE)
	    {
		p_var->u.source_path.p_path =
		    m_params.source.path_source.p_path;
		p_var->u.source_path.offset64 =
		    m_params.source.path_source.offset64;
	    }
	    else
	    {
		p_var->u.source_path.p_path = NULL;
		p_var->u.source_path.offset64 = ms_zero64;
	    }
	    break;
	case E_ITEM_VAR_TYPE_SERVER_TIMEOUT:
	    MS_ASSERT(m_params.params_bit_mask &
		      (uint32_t)E_ITEM_PARAM_TYPE_SERVER_TIMEOUT);

	    /* return  timeout if supplied by client */
	    if (m_params.params_bit_mask &  (uint32_t)E_ITEM_PARAM_TYPE_SERVER_TIMEOUT)
	    {
		if (m_params.server_timeout.timeout_set)
		{
		    p_var->u.server_timeout.timeout = m_params.server_timeout.timeout;
		}
		else
		{   /*set invalid value  */
		    p_var->u.server_timeout.timeout = -1;
		}
	    }
	    else
	    {   /*set invalid value  */
		p_var->u.server_timeout.timeout = -1;
	    }
	    break;

#ifdef ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK
	case E_ITEM_VAR_TYPE_CURRENT_POSITION:
            p_var->u.position.position_in_msec = m_position_time64;
	    break;
	case E_ITEM_VAR_TYPE_LAST_SPEED_BEFORE_PAUSE:
	    p_var->u.last_speed.speed_before_pause = m_last_speed_before_pause;
	    break;
#endif
	case E_ITEM_VAR_TYPE_DEST_FILE_NAME:
	    MS_ASSERT(m_params.params_bit_mask &
		      (uint32_t)E_ITEM_PARAM_TYPE_FILE_DEST);

	    /* return dest file if it was supplied by client */
	    if (m_params.params_bit_mask &  (uint32_t)E_ITEM_PARAM_TYPE_FILE_DEST)
	    {
		p_var->u.dest_file.p_name =
		    m_params.dest.file_dest.p_file_name;
	    }
	    else
	    {
		p_var->u.dest_file.p_name = NULL;
	    }
	    break;
	case E_ITEM_VAR_TYPE_DECODERS_FDS:
	    /* retrieving the decoders FDs from display chunk */
	    m_p_display_filter->GetDecodersFds(
				   &p_var->u.decoders_fds.video_decoder_fd,
				   &p_var->u.decoders_fds.audio_decoder_fd);

	    break;
	case E_ITEM_VAR_TYPE_NET_SOURCES:
	    /* return net sources if they were supplied by client */
	    if (m_params.params_bit_mask &  (uint32_t)E_ITEM_PARAM_TYPE_NET_SOURCES)
	    {
		p_var->u.net_sources.p_net_srcs =
		    m_params.source.net_sources.p_netsrcs;
		p_var->u.net_sources.num_net_srcs =
		    m_params.source.net_sources.num_netsrcs;
	    }
	    else
	    {
		p_var->u.net_sources.num_net_srcs = 0;
		p_var->u.net_sources.p_net_srcs = NULL;
	    }
	    break;
	case E_ITEM_VAR_TYPE_SHOULD_UNDO_STREAM_TO_NET:
#if defined(ENABLE_STREAM_FROM_NETWORK) || \
    defined(ENABLE_UDP_CLIENT) || \
    defined(ENABLE_IPTV_LIVE) || \
    defined(ENABLE_STREAM_TO_NETWORK) || \
    defined (ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK) || \
    defined(MS_STREAM_IMPORT_FUSION)

	    /* If we didn't receive the data socket yet - it means that nothing was done as part of Run-api yet, so no "undo" is required on Stop/Error.
	       If we only received the data-socket (and the run graph was not yet started) - "undo" is required in order to close the network-connection in net-dest.
	       If we already ran the graph (obviously - the data-socket is already received) - need to undo the graph.
	       so the minimum condition for requiring "undo" is receiving the data-socket */
	    if ((m_params.params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS) &&
		(m_params.net_descriptors.net_params_bit_mask & (uint32_t)E_ITEM_NET_PARAM_TYPE_DATA_SOCKET_INFO))
	    {
		p_var->u.should_undo_stream_to_net.value = XTRUE;
	    }
	    else
	    {
		p_var->u.should_undo_stream_to_net.value = XFALSE;
	    }
#else
	    p_var->u.should_undo_stream_to_net.value = XFALSE;
#endif
            break;

#if defined(ENABLE_STREAM_FROM_NETWORK) || \
    defined(ENABLE_UDP_CLIENT) || \
    defined(ENABLE_IPTV_LIVE) || \
    defined(ENABLE_STREAM_TO_NETWORK) || \
    defined (ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK) || \
    defined(MS_STREAM_IMPORT_FUSION)
	case E_ITEM_VAR_TYPE_STREAMING_MODE:
	    if ((m_params.params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS) &&
		(m_params.net_descriptors.net_params_bit_mask & (uint32_t)E_ITEM_NET_PARAM_TYPE_STREAMING_MODE) )
	    {
		p_var->u.streaming_mode.type = m_params.net_descriptors.streaming_mode;
	    }
	    else
	    {
                p_var->u.cm_connection.cm_connection = E_STREAMING_MODE_INVALID;
	    }
	    break;

	case E_ITEM_VAR_TYPE_CM_CONNECTION:
	    if ((m_params.params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS) &&
		(m_params.net_descriptors.net_params_bit_mask & (uint32_t)E_ITEM_NET_PARAM_TYPE_CM_CONNECTION) )
	    {
		p_var->u.cm_connection.cm_connection = m_params.net_descriptors.cm_connection;
	    }
	    else
	    {
                p_var->u.cm_connection.cm_connection = 0; // todo: put some INVALID_CM_CON here
	    }
	    break;
	case  E_ITEM_VAR_TYPE_NEED_WAIT_TO_COMMAND_CHANNEL:
	    p_var->u.http_connection.command_connection_is_yet_to_be_received =
		m_command_connection_is_yet_to_be_received;
	    break;
	case E_ITEM_VAR_TYPE_DATA_SOCKET_FD:
	    if ((m_params.params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS) &&
		(m_params.net_descriptors.net_params_bit_mask & (uint32_t)E_ITEM_NET_PARAM_TYPE_DATA_SOCKET_INFO))
	    {
		p_var->u.socket_fd.data_socket_fd = m_params.net_descriptors.data_socket_info.socket_fd;
	    }
	    else
	    {
                p_var->u.socket_fd.data_socket_fd = -1;
	    }
	    break;
	case E_ITEM_VAR_TYPE_COMMAND_SOCKET_FD:
	    if ((m_params.params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS) &&
		(m_params.net_descriptors.net_params_bit_mask & (uint32_t)E_ITEM_NET_PARAM_TYPE_COMMAND_SOCKET_INFO))
	    {
		p_var->u.socket_fd.command_socket_fd = m_params.net_descriptors.command_socket_info.socket_fd;
	    }
	    else
	    {
                p_var->u.socket_fd.command_socket_fd = -1;
	    }
	    break;

	case E_ITEM_VAR_TYPE_NETWORK_LAYER_TYPE:
	    if ((m_params.params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS) &&
		(m_params.net_descriptors.net_params_bit_mask & (uint32_t)E_ITEM_NET_PARAM_TYPE_NETWORK_LAYER_TYPE))
	    {
		p_var->u.network_layer_type.network_layer_type =
		    m_params.net_descriptors.network_layer_type;
	    }
	    else
	    {
                p_var->u.network_layer_type.network_layer_type = E_NETWORK_LAYER_TYPE_INVALID;
	    }
	    break;
	case E_ITEM_VAR_TYPE_CLOCKSYNC_JITTER_SET_ON_CLIENT:
            p_var->u.clocksync_jitter_set_on_client.value = m_clocksync_jitter_set_on_client;
            break;

#ifdef ENABLE_STREAM_TO_NETWORK
	case E_ITEM_VAR_TYPE_HTTPSERVER_DATA_HANDLE:
	    if ((m_params.params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS) &&
		(m_params.net_descriptors.net_params_bit_mask & (uint32_t)E_ITEM_NET_PARAM_TYPE_DATA_SOCKET_INFO))
	    {
		p_var->u.httpserver_handle.data_handle = m_params.net_descriptors.data_socket_info.http_server_handle;
	    }
	    else
	    {
                p_var->u.httpserver_handle.data_handle = HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE;
	    }
	    break;
	case E_ITEM_VAR_TYPE_HTTPSERVER_COMMAND_HANDLE:
	    if ((m_params.params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS) &&
		(m_params.net_descriptors.net_params_bit_mask & (uint32_t)E_ITEM_NET_PARAM_TYPE_COMMAND_SOCKET_INFO))
	    {
		p_var->u.httpserver_handle.command_handle = m_params.net_descriptors.command_socket_info.http_server_handle;
	    }
	    else
	    {
                p_var->u.httpserver_handle.command_handle = HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE;
	    }
	    break;
#endif
	case E_ITEM_VAR_TYPE_MS_PROTOCOL_VERSION:
		p_var->u.ms_protocol_version.ms_protocol_version = m_params.net_descriptors.protocol_ver;
	    break;
	case E_ITEM_VAR_TYPE_HTTP_CALLBACK_IDENTIFIER:
	    if ((m_params.params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS) &&
		(m_params.net_descriptors.net_params_bit_mask & (uint32_t)E_ITEM_NET_PARAM_TYPE_HTTP_CALLBACK_IDENTIFIER))
	    {
		p_var->u.http_callback_identifier.value = m_params.net_descriptors.http_callback_identifier;
	    }
	    else
	    {
                p_var->u.http_callback_identifier.value = -1;
	    }
	    break;
	case E_ITEM_VAR_TYPE_DETAILED_RESULT:
	    if ((m_params.params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS) &&
		(m_params.net_descriptors.net_params_bit_mask & (uint32_t)E_ITEM_NET_PARAM_TYPE_ACTION_DETAILED_RESULT))
	    {
		p_var->u.detailed_result.result = m_params.net_descriptors.action_detailed_result;
	    }
	    else
	    {
		p_var->u.detailed_result.result = MS_STATUS_ERROR;
	    }
	    break;
#endif
	case E_ITEM_VAR_TYPE_IS_DATA_FILE:
	    /* not mandatory. if no value supplied - use default */
	    if (m_params.params_bit_mask &
		(uint32_t)E_ITEM_PARAM_TYPE_FILE_TYPE)
	    {
		p_var->u.is_data_file.result = m_params.src_file_type.is_data_file;
	    }
	    else
	    {
		p_var->u.is_data_file.result = XFALSE;
	    }
	    break;
	case E_ITEM_VAR_TYPE_IS_AUDIO_ONLY_FILE:
	    /* not mandatory. if no value supplied - use default */
	    if (m_params.params_bit_mask &
		(uint32_t)E_ITEM_PARAM_TYPE_FILE_TYPE)
	    {
		p_var->u.is_audio_only_file.result = m_params.src_file_type.is_audio_only_stream;
	    }
	    else
	    {
		p_var->u.is_audio_only_file.result = XFALSE;
	    }
	    break;

	case E_ITEM_VAR_TYPE_IS_APPEND_FILE:
	    /* not mandatory. if no value supplied - use default */
	    if (m_params.params_bit_mask &
		(uint32_t)E_ITEM_PARAM_TYPE_APPEND_FILE)
	    {
		p_var->u.is_append_file.result =
		    m_params.dest.file_dest.append_to_file;
	    }
	    else
	    {
		p_var->u.is_append_file.result = XFALSE;
	    }
	    break;
	case E_ITEM_VAR_TYPE_DOWNLOAD_SOURCE_FILE_NAME:
	    MS_ASSERT(m_params.params_bit_mask &
		      (uint32_t)E_ITEM_PARAM_TYPE_DOWNLOAD_FILE_URL);

	    /* return source file if it was supplied by client */
	    if (m_params.params_bit_mask &
		(uint32_t)E_ITEM_PARAM_TYPE_DOWNLOAD_FILE_URL)
	    {
		p_var->u.download_source.p_name =
		    m_params.source.download_source.p_file_name;
	    }
	    else
	    {
		p_var->u.download_source.p_name = NULL;
	    }
	    break;
	case E_ITEM_VAR_TYPE_DOWNLOAD_SOURCE_OFFSET:
	    /* not mandatory. if no value supplied - use default */
	    if (m_params.params_bit_mask &
		(uint32_t)E_ITEM_PARAM_TYPE_DOWNLOAD_OFFSET)
	    {
		XI64Set(&p_var->u.download_offset.offset64,
			&m_params.source.download_source.offset64);
	    }
	    else
	    {
		XI64SetLong(&p_var->u.download_offset.offset64, 0, 0);
	    }
	    break;
	case E_ITEM_VAR_TYPE_DOWNLOAD_SOURCE_LENGTH:
	    /* not mandatory. if no value supplied - set to zero (ignored). */
	    if (m_params.params_bit_mask &
		(uint32_t)E_ITEM_PARAM_TYPE_DOWNLOAD_LENGTH)
	    {
		XI64Set(&p_var->u.download_length.length64,
			&m_params.source.download_source.length64);
	    }
	    else
	    {
		XI64SetLong(&p_var->u.download_length.length64, 0, 0);
	    }
	    break;

	case E_ITEM_VAR_TYPE_NON_TS_COMPONENTS:
	    MS_ASSERT(m_params.uc_params.uc_params_bitmask & E_UC_PARAM_TYPE_COMPONENTS);
	    p_var->u.uc_components.p_uc_components = m_params.uc_params.p_user_content_components;
	    break;
	case E_ITEM_VAR_TYPE_USER_CONTENT_EXTRA_DATA:
	    p_var->u.uc_extra_data=m_uc_extra_data;
	    break;
	case E_ITEM_VAR_TYPE_USER_CONTENT_CONTENT_DURATION:
		p_var->u.uc_content_duration.duration = m_params.uc_params.duration;
		break;
	case E_ITEM_VAR_TYPE_STREAM_BITRATE:
	    p_var->u.stream_bitrate.bitrate = m_stream_bitrate;
	    break;
	case E_ITEM_VAR_TYPE_IS_TPID_MONITORING_SUPPORTED:
	    p_var->u.tpid_monitoring.is_tpid_monitoing_supported =
		m_is_tpid_monitoing_supported;
	    break;
	case E_ITEM_VAR_TYPE_SPEED:

	    /* return speed */
	    if (m_params.params_bit_mask &
		(uint32_t)E_ITEM_PARAM_TYPE_SPEED)
	    {
		p_var->u.speed.speed = m_params.speed;
	    }
	    else /* return a default value */
	    {
		p_var->u.speed.speed = MS_DEFAULT_SPEED;
	    }
	    break;
	case E_ITEM_VAR_TYPE_DEMUX_OUTPUT_BUFFER:
#ifdef ENABLE_PVR
	    p_remux = (REMUX_FILTER*)GetFilter(E_MS_FILTER_TYPE_REMUX);
#if defined(ENABLE_STREAM_TO_NETWORK) && defined(MS_FUSION_LEGACY_SUPPORTED)
            p_descrambler = (DESCRAMBLER_FILTER*)GetFilter(E_MS_FILTER_TYPE_DESCRAMBLER);
#endif /* defined(ENABLE_STREAM_TO_NETWORK) && defined(MS_FUSION_LEGACY_SUPPORTED) */
	    if (p_remux != NULL)
	    {
		p_remux->GetDeviceParams(
		    &p_var->u.demux_output_buffer.demux_output_name,
		    &p_var->u.demux_output_buffer.demux_output_buffer_address,
		    &p_var->u.demux_output_buffer.demux_output_buffer_size,
		    &p_var->u.demux_output_buffer.demux_output_device_instance);
	    }
#if defined(ENABLE_STREAM_TO_NETWORK) && defined(MS_FUSION_LEGACY_SUPPORTED)
	    else if (p_descrambler != NULL)
            {
		p_descrambler->GetDeviceParams(
		    &p_var->u.demux_output_buffer.demux_output_name,
		    &p_var->u.demux_output_buffer.demux_output_buffer_address,
		    &p_var->u.demux_output_buffer.demux_output_buffer_size,
		    &p_var->u.demux_output_buffer.demux_output_device_instance);
            }
#endif /* defined(ENABLE_STREAM_TO_NETWORK) && defined(MS_FUSION_LEGACY_SUPPORTED) */
            else
	    {
		MS_ASSERT_ZERO("Invalid remux pointer, can't get demout_output_buffer without it");
	    }
#endif //#ifdef ENABLE_PVR
	    break;
	case E_ITEM_VAR_TYPE_CHUNK_INPUT_DEV_NAME:
	    if(m_p_display_filter != XNULL )
	    {
		m_p_display_filter->GetChunkInputName(&p_var->u.chunk_input_dev_name.chunk_input_dev_name);
	    }
	    else
	    {
		p_var->u.chunk_input_dev_name.chunk_input_dev_name = NULL;
	    }
	    break;

	case E_ITEM_VAR_TYPE_IPTV_INPUT_DEV_NAME:
	    p_var->u.iptv_input_dev_name.iptv_input_dev_name =
		m_params.net_descriptors.iptv_input_dev_name;
	    break;

	case E_ITEM_VAR_TYPE_UDP_CONNECTION:
	    if(m_params.params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS)
	    {
		if(m_params.net_descriptors.net_params_bit_mask & (uint32_t)E_ITEM_NET_PARAM_TYPE_UDP_CONNECTION_INFO_PORT)
		{
			p_var->u.udp_info.port           = m_params.net_descriptors.udp_info.port;
		}
		else
		{
		    p_var->u.udp_info.port           = 0;
		}
		if(m_params.net_descriptors.net_params_bit_mask & (uint32_t)E_ITEM_NET_PARAM_TYPE_UDP_CONNECTION_INFO_IP)
		{
		    p_var->u.udp_info.address        = &(m_params.net_descriptors.udp_info.address);
		}
		else
		{
		    p_var->u.udp_info.address        = NULL;
		}
		if(m_params.net_descriptors.net_params_bit_mask & (uint32_t)E_ITEM_NET_PARAM_TYPE_UDP_CONNECTION_INFO_MULTICAST_LOCAL_IP)
                {
		    p_var->u.udp_info.bind_address   = &(m_params.net_descriptors.udp_info.bind_address);
                }
                else
                {
                    p_var->u.udp_info.bind_address  = NULL;
                }

		if(m_params.net_descriptors.net_params_bit_mask & (uint32_t)E_ITEM_NET_PARAM_TYPE_UDP_CONNECTION_INFO_SERVER_ADDRESS)
                {
                    p_var->u.udp_info.server_address   = &(m_params.net_descriptors.udp_info.server_address);
                }
                else
                {
                    p_var->u.udp_info.server_address  = NULL;
                }

		if(m_params.net_descriptors.net_params_bit_mask & (uint32_t)E_ITEM_NET_PARAM_TYPE_UDP_CONNECTION_INFO_BITRATE)
		{
		p_var->u.udp_info.bps_bitrate = 0;
	    }

	    }
	    break;
	case E_ITEM_VAR_TYPE_UDP_BIND_ADDRESS:
	    if(m_params.net_descriptors.net_params_bit_mask & (uint32_t)E_ITEM_NET_PARAM_TYPE_UDP_CONNECTION_INFO_MULTICAST_LOCAL_IP)
	    {
		p_var->u.udp_info.bind_address   = &(m_params.net_descriptors.udp_info.bind_address);
	    }
	    else
	    {
		p_var->u.udp_info.bind_address  = NULL;
	    }
	    break;
	case E_ITEM_VAR_TYPE_MAX_STREAM_JITTER:
	    if(m_max_stream_jitter_set)
	    {
	    p_var->u.max_jitter.max_jitter = m_max_stream_jitter;
	    }
	    else
	    {
		p_var->u.max_jitter.max_jitter = 0;
	    }
	    break;
	case E_ITEM_VAR_TYPE_NFF_STREAM_OFFSET:
#ifdef MS_STREAM_IMPORT_FUSION
	    if (m_params.ext_params_bit_mask &
		(uint32_t)E_ITEM_EXT_PARAM_TYPE_CLIENT_IMPORT_PLAY_INFO)
	    {
		p_var->u.nff_stream_offset.stream_offset = m_params.sp_play_info.stream_offset;
	    }
	    else /* return a default value */
#endif
	    {
		p_var->u.nff_stream_offset.stream_offset = ms_zero64;
	    }
	    break;
	case E_ITEM_VAR_TYPE_MULTICAST_REQUEST:
	    if ((m_params.params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS) &&
		(m_params.net_descriptors.net_params_bit_mask & (uint32_t)E_ITEM_NET_PARAM_TYPE_MULTICAST_REQUEST))
	    {
		p_var->u.multicast_request.p_data = m_params.net_descriptors.p_multicast_request;
	    }
	    else
	    {
                p_var->u.multicast_request.p_data = NULL;
	    }
	    break;
	case E_ITEM_VAR_TYPE_IS_NEW_FILE:
	    /* not mandatory. if no value supplied - use default */
	    if (m_params.params_bit_mask &
		(uint32_t)E_ITEM_PARAM_TYPE_NEW_FILE)
	    {
		p_var->u.is_new_file.result =
		    m_params.dest.file_dest.open_new_file;
	    }
	    else
	    {
		p_var->u.is_new_file.result = XFALSE;
	    }
	    break;
	case E_ITEM_VAR_TYPE_DEST_ID_INFO:

	    if((m_params.params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS) &&
	       (m_params.net_descriptors.net_params_bit_mask & (uint32_t)E_ITEM_NET_PARAM_TYPE_DEST_ID_INFO))
            {
		p_var->u.dest_id_info_data.dest_UDN =
		    m_params.net_descriptors.dest_id_info_data.dest_UDN;

		p_var->u.dest_id_info_data.dest_display_target =
		    m_params.net_descriptors.dest_id_info_data.dest_display_target;

		p_var->u.dest_id_info_data.socket_priority =
		    m_params.net_descriptors.socket_priority;

	    }
	    else
	    {
		XDEBUG_WARN1_0("E_ITEM_NET_PARAM_TYPE_DEST_ID_INFO si not set in the param bitmask!");

		p_var->u.dest_id_info_data.dest_UDN = NULL;

		/* WP1805 (3.1.9) stated that display target 0x00 is reserved */
		p_var->u.dest_id_info_data.dest_display_target = 0;

		p_var->u.dest_id_info_data.socket_priority = NET_LAYER::SOCKET_PRIORITY_INVALID;
	    }
            break;
	case E_ITEM_VAR_TYPE_RCC_SETTINGS:
	    p_var->u.rcc_settings = m_rcc_settings;
	    break;

	case E_ITEM_VAR_TYPE_RECORD_TARGET_INFO:
	    if ((m_params.params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS) &&
		(m_params.net_descriptors.net_params_bit_mask & (uint32_t)E_ITEM_NET_PARAM_TYPE_RECORD_TARGET_INFO))
            {
		if (m_params.net_descriptors.is_rb_recording == true)
		{
		    p_var->u.record_target_info.record_target_type = E_ITEM_RECORD_TARGET_TYPE_RB;
		}
		else
		{
		    p_var->u.record_target_info.record_target_type = E_ITEM_RECORD_TARGET_TYPE_PVR;
		}
	    }
	    else
	    {
		p_var->u.record_target_info.record_target_type = E_ITEM_RECORD_TARGET_TYPE_UNKNOWN;
	    }
            break;

#if defined(MS_ENABLE_DRM_WITH_CRYPTO_DMA) || defined (DRM_MS_PLAYREADY)
	case E_ITEM_VAR_TYPE_DRM_IDENTIFIER:
	    if (m_params.params_bit_mask &
		(uint32_t)E_ITEM_PARAM_TYPE_DRM_IDENTIFIER)
        {
            p_var->u.drm_identifier.license_identifier     = m_params.drm_identifier_info.license_identifier;
            p_var->u.drm_identifier.license_identifier_len = m_params.drm_identifier_info.license_identifier_len;

            p_var->u.drm_identifier.asset_identifier       = m_params.drm_identifier_info.asset_identifier;
            p_var->u.drm_identifier.asset_identifier_len   = m_params.drm_identifier_info.asset_identifier_len;

            p_var->u.drm_identifier.hfecm     = m_params.drm_identifier_info.hfecm;
            p_var->u.drm_identifier.hfecm_len = m_params.drm_identifier_info.hfecm_len;

            p_var->u.drm_identifier.security_token = m_params.drm_identifier_info.security_token;
            p_var->u.drm_identifier.security_token_len = m_params.drm_identifier_info.security_token_len;

            p_var->u.drm_identifier.content_protection_type = m_params.drm_identifier_info.content_protection_type;
        }
	    else
	    {
		p_var->u.drm_identifier.license_identifier_len = 0;
		p_var->u.drm_identifier.asset_identifier_len   = 0;
		p_var->u.drm_identifier.hfecm_len 	       = 0;
        }
	    break;
#endif /* #ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA */
	case E_ITEM_VAR_TYPE_DRM_CLIENT_TYPE:
#ifdef MS_ENABLE_DRM_WITH_GPDMA
	    p_var->u.drm_client_type.drm_push_client_type = DRM_CLIENT_TYPE_GPDMA;
	    p_var->u.drm_client_type.drm_pull_client_type = DRM_CLIENT_TYPE_GPDMA;
#else /* MS_ENABLE_DRM_WITH_GPDMA */
	    p_var->u.drm_client_type.drm_push_client_type = DRM_CLIENT_TYPE_VGC;
            p_var->u.drm_client_type.drm_pull_client_type = DRM_CLIENT_TYPE_VGC;

	    if((m_xcon_type == MS_XCON_TYPE_PLAYBACK_TO_NETWORK) &&
	       (E_NETWORK_PROTOCOL_VERSION_BASIC == m_params.net_descriptors.protocol_ver)) /* m_is_horizontal_client */
	    {
		XDEBUG_WARN1_0("return drm_push_client_type = DRM_CLIENT_TYPE_DTCP");
		p_var->u.drm_client_type.drm_push_client_type = DRM_CLIENT_TYPE_DTCP;
	    }

#endif
	    break;
	case E_ITEM_VAR_TYPE_CMD_BUFFER:
	    p_var->u.cmd_buffer.size  = m_cmd_buffer_size;
	    break;
        case E_ITEM_VAR_TYPE_GET_REQUEST_RESPONSE_HEADERS:

	    if (m_params.net_descriptors.net_params_bit_mask & (uint32_t)E_ITEM_NET_PARAM_TYPE_GET_REQUEST_RESPONSE_HEADERS)
	    {
		p_var->u.get_request_response_headers.p_header_list = m_params.net_descriptors.p_get_request_response_headers;
	    }
	    else
	    {
		p_var->u.get_request_response_headers.p_header_list = NULL;
	    }
            break;
	case E_ITEM_VAR_TYPE_IS_HORIZONTAL_CLIENT:
	    p_var->u.is_horizontal_client.value = m_is_horizontal_client;
            break;
        case E_ITEM_VAR_TYPE_IS_PERSISTENT_CONNECTION_ENABLED:
            p_var->u.is_persistent_connection_enabled.value = m_is_persistent_connection_enabled;
            break;
	case E_ITEM_VAR_TYPE_PACKET_SIZE:
	    p_var->u.packet_size.packet_size = GetPacketSize();
	    break;
        case E_ITEM_VAR_TYPE_GET_REQUEST_RANGE_INFO:
	    if (m_params.net_descriptors.net_params_bit_mask & (uint32_t)E_ITEM_NET_PARAM_TYPE_GET_REQUEST_RANGE_INFO)
            {
                p_var->u.get_request_range_info.range_info = m_params.net_descriptors.get_request_range_info;
            }
            else
            {
		/*return invalid range - set it with infinity */
		p_var->u.get_request_range_info.range_info.start_time = ms_minus_one64;
		p_var->u.get_request_range_info.range_info.start_packet = ms_minus_one64;
		p_var->u.get_request_range_info.range_info.end_time = ms_minus_one64;
		p_var->u.get_request_range_info.range_info.end_packet = ms_minus_one64;
            }
            break;
	case E_ITEM_VAR_TYPE_HTTP_RESPONSE_ERROR_STATUS:
	    p_var->u.http_response_error_status = m_http_response_error_status;
	    break;
        case E_ITEM_VAR_TYPE_SEEK_POSITION:
            MS_ASSERT(m_params.params_bit_mask &
                      (uint32_t)E_ITEM_PARAM_TYPE_POSITION);
	    MS_ASSERT((m_params.pos.type == MS_POSITION_TYPE_BY_TIME) &&
		      (m_params.pos.from_where == MS_REF_POINT_START))
	    p_var->u.seek_pos.time_pos = m_params.pos.time_pos;
	    p_var->u.seek_pos.packet_pos = m_params.pos.packet_pos;
            break;
#ifdef ENABLE_TRANSCODING
	case E_ITEM_VAR_TYPE_TRANSCODE_GROWING_STATUS:
	    if ((m_params.params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS) &&
                (m_params.net_descriptors.net_params_bit_mask & (uint32_t)E_ITEM_NET_PARAM_TYPE_TRANSCODE_GROWING_STATUS))
            {
                if (true == m_params.net_descriptors.is_growing_source.current_growing_state)
                {
                    p_var->u.transcode_growing_status.is_growing_source = E_TRANSCODE_GROWING_STATUS_GROWING;
                }
                else
                {
                    p_var->u.transcode_growing_status.is_growing_source = E_TRANSCODE_GROWING_STATUS_NOT_GROWING;
                }
            }
	    else
	    {
                p_var->u.transcode_growing_status.is_growing_source = E_TRANSCODE_GROWING_STATUS_NOT_SET;
	    }
            break;
#endif
	case E_ITEM_VAR_TYPE_INVALID:
	case E_ITEM_VAR_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid variable type");
	    break;
    }
}

/*===========================================================================*/
void ITEM::SetVariable(_in_ const ITEM_VARIABLE *p_var)
{
    XDEBUG_DEFINE_FUNC_INFO("ITEM_SetVariable");

    switch (p_var->type)
    {
	case E_ITEM_VAR_TYPE_BUFFER:
	    /* store the buffer pointer and size */
		XDEBUG_TRACE1_2("setting var type E_ITEM_VAR_TYPE_BUFFER. pumper_buffer = 0x%X, buffer_size = %lu", p_var->u.buffer.address, p_var->u.buffer.size);
	    m_pumper_buffer = p_var->u.buffer.address;
	    m_buffer_size = p_var->u.buffer.size;
	    break;
	case E_ITEM_VAR_TYPE_MD_CONTEXT:
	    /* store metadata context */
	    m_meta_context = p_var->u.metadata_context.context;
	    break;
	case E_ITEM_VAR_TYPE_MD_SUPPORTED_FEATURES:
	    /* store metadata supported featuress */
	    m_meta_features_version = p_var->u.metadata_features.features_version;
	    m_meta_features_bitmask = p_var->u.metadata_features.features_bitmask;
	    break;
	case E_ITEM_VAR_TYPE_VGC_ABR_HANDLE:
	    m_vgc_abr_handle = p_var->u.vgc_abr_handle.handle;
	    break;
	case E_ITEM_VAR_TYPE_VGC_ABR_VOD_HANDLE:
	    m_vgc_abr_vod_handle = p_var->u.vgc_abr_vod_handle.handle;
	    break;
	case E_ITEM_VAR_TYPE_VGC_ABR_VOD_ASSET_DESCRIPTOR:
	    MS_ASSERT_ZERO("ABR asset descriptor  should only "
			   "be supplied by client");
	    break;
	case E_ITEM_VAR_TYPE_REVERSE_MAX_INJECTION:
	    /* store the maximum contiguous injection (bytes) in smooth
	       reverse TM */
	    m_reverse_max_injection =
		p_var->u.reverse_max_injection.max_injection;
	    break;
	case E_ITEM_VAR_TYPE_REVERSE_OVERLAP:
	    /* store the requested overlap in smooth rewind TM */
	    m_reverse_overlap = p_var->u.reverse_overlap.overlap;
	    break;

	case E_ITEM_VAR_TYPE_SERVER_TIMEOUT:
	    MS_ASSERT_ZERO("server timeout should only "
			   "be supplied by client");
	    break;
#ifdef ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK

	case E_ITEM_VAR_TYPE_CURRENT_POSITION:
            MS_ASSERT_ZERO("server timeout should only "
			   "be supplied by client");
	case E_ITEM_VAR_TYPE_LAST_SPEED_BEFORE_PAUSE:
	    MS_ASSERT_ZERO("last speed  should only "
                           "be set by item");
	    break;
#endif
	case E_ITEM_VAR_TYPE_IS_TPID_MONITORING_SUPPORTED:
	    m_is_tpid_monitoing_supported =
		p_var->u.tpid_monitoring.is_tpid_monitoing_supported;
	    break;
	case E_ITEM_VAR_TYPE_HAS_ABR_SRC_URI:
	    MS_ASSERT_ZERO("HAS_ABR_SRC_URI shouldn't be set this value taken from the item param bitmask");
	    break;
	case E_ITEM_VAR_TYPE_HAS_VIDEO:
	    MS_ASSERT_ZERO("Has Video should only "
			   "be supplied by client");
	    break;
	case E_ITEM_VAR_TYPE_HAS_AUDIO:
	    MS_ASSERT_ZERO("Has Audio should only "
			   "be supplied by client");
	    break;
	case E_ITEM_VAR_TYPE_HAS_SUBTITLES:
	    MS_ASSERT_ZERO("Has Subtitles should only "
			   "be supplied by client");
	    break;
	case E_ITEM_VAR_TYPE_STREAM_BITRATE:
	    /* store bitrate  */
	    m_stream_bitrate = p_var->u.stream_bitrate.bitrate;
	    break;
	case E_ITEM_VAR_TYPE_VIDEO_ENCODING_TYPE:
	    m_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ENCODING;
	    m_params.video_enc_type = p_var->u.video_encoding.type;
	    break;
	case E_ITEM_VAR_TYPE_VIDEO_PID:
	    MS_ASSERT_ZERO("video pid should only "
			   "be supplied by client");
	    break;
	case E_ITEM_VAR_TYPE_AUDIO_PID:
	    MS_ASSERT_ZERO("audio pid should only "
			   "be supplied by client");
	    break;
	case E_ITEM_VAR_TYPE_SUBS_PID:
	    MS_ASSERT_ZERO("Set not allowed - "
                           "this value can only set by client");
	    break;
	case E_ITEM_VAR_TYPE_SOURCE_FILE_NAME:
	    MS_ASSERT_ZERO("Set not allowed - "
			   "this value can only set by client");
	    break;
	case E_ITEM_VAR_TYPE_SOURCE_PATH:
	    MS_ASSERT_ZERO("Set not allowed - "
			   "this value can only set by client");
	    break;
	case E_ITEM_VAR_TYPE_DEST_FILE_NAME:
	    MS_ASSERT_ZERO("Set not allowed - "
			   "this value can only set by client");
	    break;
	case E_ITEM_VAR_TYPE_DECODERS_FDS:
	    MS_ASSERT_ZERO("Set not allowed to the decoders FDs");
	    break;
	case E_ITEM_VAR_TYPE_NET_SOURCES:
	    MS_ASSERT_ZERO("Set not allowed - "
			   "this value can only set by client");
	    break;
	case E_ITEM_VAR_TYPE_SHOULD_UNDO_STREAM_TO_NET:
	    MS_ASSERT_ZERO("Set not allowed - "
                           "this value can only set by client");
	    break;
#if defined(ENABLE_STREAM_FROM_NETWORK) || \
    defined(ENABLE_STREAM_TO_NETWORK) || \
    defined (ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK) || \
    defined (ENABLE_UDP_CLIENT) || \
    defined (ENABLE_IPTV_LIVE) || \
    defined(MS_STREAM_IMPORT_FUSION)
	case E_ITEM_VAR_TYPE_CM_CONNECTION:
	    MS_ASSERT_ZERO("Set not allowed - "
			   "this value can only set by client");
	    break;
	case E_ITEM_VAR_TYPE_DATA_SOCKET_FD:
	    MS_ASSERT_ZERO("Set not allowed - "
			   "this value can only set by client");
	    break;
	case E_ITEM_VAR_TYPE_COMMAND_SOCKET_FD:
	    MS_ASSERT_ZERO("Set not allowed - "
			   "this value can only set by client");
	    break;
	case E_ITEM_VAR_TYPE_NEED_WAIT_TO_COMMAND_CHANNEL:
	    MS_ASSERT_ZERO("Set not allowed - "
			   "this value can only set by client");
	    break;
	case E_ITEM_VAR_TYPE_NETWORK_LAYER_TYPE:
	    MS_ASSERT_ZERO("Set not allowed - "
			   "this value can only set by client");
	    break;
	case E_ITEM_VAR_TYPE_STREAMING_MODE:
	    MS_ASSERT_ZERO("Set not allowed - "
			   "this value can only set by client");
	    break;
	case E_ITEM_VAR_TYPE_CLOCKSYNC_JITTER_SET_ON_CLIENT:
	    m_clocksync_jitter_set_on_client = p_var->u.clocksync_jitter_set_on_client.value;
	    break;
	case E_ITEM_VAR_TYPE_MS_PROTOCOL_VERSION:
	    /* store ms_protocol_version  */
	    m_params.net_descriptors.protocol_ver = p_var->u.ms_protocol_version.ms_protocol_version;
	    break;
	case E_ITEM_VAR_TYPE_HTTP_CALLBACK_IDENTIFIER:
        MS_ASSERT_ZERO("Set not allowed - "
               "this value can only set by client");
        break;
	case E_ITEM_VAR_TYPE_DETAILED_RESULT:
	    m_params.params_bit_mask |= E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;
	    m_params.net_descriptors.net_params_bit_mask |= E_ITEM_NET_PARAM_TYPE_ACTION_DETAILED_RESULT;
	    m_params.net_descriptors.action_detailed_result = p_var->u.detailed_result.result;
	    break;
#endif
#ifdef ENABLE_STREAM_TO_NETWORK
	case E_ITEM_VAR_TYPE_HTTPSERVER_DATA_HANDLE:
	    MS_ASSERT_ZERO("Set not allowed - "
			   "this value can only set by client");
	    break;
	case E_ITEM_VAR_TYPE_HTTPSERVER_COMMAND_HANDLE:
	    MS_ASSERT_ZERO("Set not allowed - "
			   "this value can only set by client");
	    break;
#endif
	case E_ITEM_VAR_TYPE_IS_DATA_FILE:
	    MS_ASSERT_ZERO("Not Implemented");
	    break;
	case E_ITEM_VAR_TYPE_IS_AUDIO_ONLY_FILE:
	    MS_ASSERT_ZERO("Not Implemented");
	    break;
	case E_ITEM_VAR_TYPE_IS_APPEND_FILE:
	    MS_ASSERT_ZERO("Set append - "
			   "Not Implemented");
	    break;
	case E_ITEM_VAR_TYPE_DOWNLOAD_SOURCE_FILE_NAME:
	    MS_ASSERT_ZERO("Set not allowed - "
			   "this value can only set by client");
	    break;
	case E_ITEM_VAR_TYPE_DOWNLOAD_SOURCE_OFFSET:
	    MS_ASSERT_ZERO("Set not allowed - "
			   "this value can only set by client");
	    break;
	case E_ITEM_VAR_TYPE_DOWNLOAD_SOURCE_LENGTH:
	    MS_ASSERT_ZERO("Set not allowed - "
			   "this value can only set by client");
	    break;
	case E_ITEM_VAR_TYPE_SPEED:
	    MS_ASSERT_ZERO("Set not allowed - "
			   "this value can only set by client");
	    break;
	case E_ITEM_VAR_TYPE_NON_TS_COMPONENTS:
	    MS_ASSERT_ZERO("Set not allowed for E_ITEM_VAR_TYPE_NON_TS_COMPONENTS - "
			   "this value can only set by client");
	    break;
	case E_ITEM_VAR_TYPE_USER_CONTENT_EXTRA_DATA:
	    XDEBUG_TRACE1_0("setting user content additional info");
            m_uc_extra_data = p_var->u.uc_extra_data;
	    break;

	case E_ITEM_VAR_TYPE_USER_CONTENT_CONTENT_DURATION:
		XDEBUG_TRACE1_1("setting user content duration, %d", p_var->u.uc_content_duration.duration);
		m_params.uc_params.duration = p_var->u.uc_content_duration.duration;
		break;

	case E_ITEM_VAR_TYPE_DEMUX_OUTPUT_BUFFER:
	    MS_ASSERT_ZERO("Set not allowed - "
			   "this value can only set by client");
	    break;
	case E_ITEM_VAR_TYPE_CHUNK_INPUT_DEV_NAME:
	    MS_ASSERT_ZERO("Set not allowed - "
                           "this value can only set by client");
		break;
	case E_ITEM_VAR_TYPE_IPTV_INPUT_DEV_NAME:
	    if(p_var->u.iptv_input_dev_name.iptv_input_dev_name != NULL)
	    {
		memcpy(m_params.net_descriptors.iptv_input_dev_name,
		       p_var->u.iptv_input_dev_name.iptv_input_dev_name,
		       MS_MAX_IPTV_INPUT_DEV_NAME);
	    }
	    else
	    {
		memset(m_params.net_descriptors.iptv_input_dev_name,
		       0,
		       MS_MAX_IPTV_INPUT_DEV_NAME);
	    }
	    break;
	case E_ITEM_VAR_TYPE_UDP_BIND_ADDRESS:
	    if(p_var->u.udp_info.bind_address != NULL)
            {
                memcpy(&(m_params.net_descriptors.udp_info.bind_address),
                       p_var->u.udp_info.bind_address,
                       sizeof(IP_ADDRESS_INFO));
            }
            else
            {
                memset(&(m_params.net_descriptors.udp_info.bind_address),
                       0,
                       sizeof(IP_ADDRESS_INFO));
            }
	    break;

	case E_ITEM_VAR_TYPE_CMD_BUFFER:
	    m_cmd_buffer_size = p_var->u.cmd_buffer.size;
	    break;

	case E_ITEM_VAR_TYPE_PACKET_SIZE:
	    m_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_PACKET_SIZE;
	    m_params.packet_size = p_var->u.packet_size.packet_size;
	    break;
	case E_ITEM_VAR_TYPE_HTTP_RESPONSE_ERROR_STATUS:
	    m_http_response_error_status = p_var->u.http_response_error_status;
	    break;
	case E_ITEM_VAR_TYPE_UDP_CONNECTION:
	    MS_ASSERT_ZERO("Set not allowed - "
			   "this value can only set by client");
	    break;
	case E_ITEM_VAR_TYPE_MAX_STREAM_JITTER:
	    m_max_stream_jitter_set = XTRUE;
	    m_max_stream_jitter =
		p_var->u.max_jitter.max_jitter;
	    break;
	case E_ITEM_VAR_TYPE_NFF_STREAM_OFFSET:
	    MS_ASSERT_ZERO("Set not allowed - "
			   "this value can only set by client");
	    break;
	case E_ITEM_VAR_TYPE_MULTICAST_REQUEST:
	    MS_ASSERT_ZERO("Set not allowed - "
			   "this value can only set by client");
	    break;
	case E_ITEM_VAR_TYPE_IS_NEW_FILE:
	   MS_ASSERT_ZERO("Set not allowed - "
			   "this value can only set by client");
	    break;
	case E_ITEM_VAR_TYPE_DEST_ID_INFO:
	    MS_ASSERT_ZERO("Set not allowed - "
			   "this value can only set by client");
	    break;
	case E_ITEM_VAR_TYPE_RCC_SETTINGS:
	    m_rcc_settings = p_var->u.rcc_settings;
	    break;

	case E_ITEM_VAR_TYPE_RECORD_TARGET_INFO:
	    MS_ASSERT_ZERO("Set not allowed.");
	    break;
#if defined (MS_ENABLE_DRM_WITH_CRYPTO_DMA) || defined (DRM_MS_PLAYREADY)
	case E_ITEM_VAR_TYPE_DRM_IDENTIFIER:
	    MS_ASSERT_ZERO("Set not allowed - "
			   "this value can only set by client");
#endif /* #ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA*/
	    break;
	case E_ITEM_VAR_TYPE_DRM_CLIENT_TYPE:
	    MS_ASSERT_ZERO("Set not allowed - "
                           "this value can only set by client");
	    break;
        case E_ITEM_VAR_TYPE_GET_REQUEST_RESPONSE_HEADERS:
        case E_ITEM_VAR_TYPE_IS_HORIZONTAL_CLIENT:
	case E_ITEM_VAR_TYPE_IS_PERSISTENT_CONNECTION_ENABLED:
	case E_ITEM_VAR_TYPE_GET_REQUEST_RANGE_INFO:
	case E_ITEM_VAR_TYPE_SEEK_POSITION:
#ifdef ENABLE_TRANSCODING
        case E_ITEM_VAR_TYPE_TRANSCODE_GROWING_STATUS:
#endif
            MS_ASSERT_ZERO("Set not allowed.");
	    break;
	case E_ITEM_VAR_TYPE_INVALID:
	case E_ITEM_VAR_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid variable type");
	    break;
    }
}


/**
 * @brief FOR IPTV_LIVE ONLY:
 *        will compare the parameters recived in the IPTVInput DSI object
 *        for this item and the given item.(WP2000)
 *        the parameters in the IPTVInput DSI object are :
 *        server address,destenation (group) address and port.
 * @pre   IPTVInput DSI object.
 *
 * @param p_other the other ITEM*
 *
 * @return XTRUE if all 3 parameters recived in the IPTVInput DSI object are Identical.
 *
 * @temporal synchronous, immediate
 */
XBOOL ITEM::IsIPTVInputIdetical(_in_ ITEM *p_other)
{
    return (XBOOL)(
	/* destenation (group) address */
	(memcmp(&this->m_params.net_descriptors.udp_info.address,
		&p_other->m_params.net_descriptors.udp_info.address,
		sizeof(IP_ADDRESS_INFO)) == 0) &&
	/* server address */
	(memcmp(&this->m_params.net_descriptors.udp_info.server_address,
		&p_other->m_params.net_descriptors.udp_info.server_address,
		sizeof(IP_ADDRESS_INFO)) == 0) &&
	/* port */
	(this->m_params.net_descriptors.udp_info.port ==
	 p_other->m_params.net_descriptors.udp_info.port)
	);
}

MS_STATUS ITEM::QueryReply(_in_ const QUERY_FROM_FILTER    *p_query,
			   _out_ REPLY_TO_FILTER      *p_reply)
{
    XDEBUG_DEFINE_FUNC_INFO("QueryReply");
    MS_STATUS ms_status = MS_STATUS_OK;
    XDEBUG_TRACE2_1("In p_query->type = %s",QueryTypeToString(p_query->type));

    p_reply->type = p_query->type;
    switch(p_query->type)
    {
	case E_ITEM_QUERY_FROM_FILTER_TYPE_ITEM_VAR:
	    GetVariable(p_query->u.item_var.type,
			&(p_reply->u.item_var.var));
	    break;
	case E_ITEM_QUERY_FROM_FILTER_TYPE_IS_AT_EOF:
	    p_reply->u.is_at_EOF.is_at_eof = IsAtEdgeOfFile();
	    break;
	case E_ITEM_QUERY_FROM_FILTER_TYPE_INVALID:
	case E_ITEM_QUERY_FROM_FILTER_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid query type");
	    break;

    }
    return ms_status;
}

const char* ITEM::GetSelfAssociationContext() const
{
     return m_self_association_context;
}

/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)


const char* ITEM::QueryTypeToString(ITEM_QUERY_FROM_FILTER_TYPE type)
{
    switch(type)
    {
	case E_ITEM_QUERY_FROM_FILTER_TYPE_INVALID:
	    return "E_ITEM_QUERY_FROM_FILTER_TYPE_INVALID";
	case E_ITEM_QUERY_FROM_FILTER_TYPE_ITEM_VAR:
	    return "E_ITEM_QUERY_FROM_FILTER_TYPE_ITEM_VAR";
	case E_ITEM_QUERY_FROM_FILTER_TYPE_IS_AT_EOF:
	    return "E_ITEM_QUERY_FROM_FILTER_TYPE_IS_AT_EOF";
	case E_ITEM_QUERY_FROM_FILTER_TYPE_LAST:
	    return "E_ITEM_QUERY_FROM_FILTER_TYPE_LAST";
    }
    return "Event Query not found";
}

/**
 * @brief check if action is a Get action, so that we print the correct
 * Milestone printout.
 *
 * @param p_action_list Pointer to the action list with the actions.
 *
 * @return XTRUE if it is one of the Get actions.
 *
 * @temporal synchronous, immediate
 */
XBOOL ITEM::IsGetAction(_in_ const ITEM_ACTION_LIST	  *p_action_list)
{
    switch (p_action_list->xcon_type)
    {
	case MS_XCON_TYPE_LOCAL_PLAYBACK:
	    return XBOOLIFY(p_action_list->actions_bit_map &
			    ((uint32_t)E_ITEM_LOCAL_PB_ACT_GET_SPEED_POSITION |
			     (uint32_t)E_ITEM_LOCAL_PB_ACT_GET_INFO));

	case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
	    return XBOOLIFY(p_action_list->actions_bit_map &
			    ((uint32_t)E_ITEM_PB_TO_NET_ACT_GET_SPEED_POSITION));

	case MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK:
	    return XBOOLIFY(p_action_list->actions_bit_map &
			    ((uint32_t)E_ITEM_PB_CA_TO_NET_ACT_GET_SPEED_POSITION));

	case MS_XCON_TYPE_CLIENT_VOD:
	    return XBOOLIFY(p_action_list->actions_bit_map &
			    ((uint32_t)E_ITEM_CLIENT_VOD_ACT_GET_SPEED_POSITION));


	case MS_XCON_TYPE_FILE_TRANSFER:
	    return XBOOLIFY(p_action_list->actions_bit_map &
		    ((uint32_t)E_ITEM_FILE_TRANSFER_ACT_GET_FILE_TRANSFER_INFO));

	case MS_XCON_TYPE_PLAY_USER_CONTENT:
#ifdef MS_ENABLE_PLAY_FROM_NON_TS
	    return XBOOLIFY(p_action_list->actions_bit_map &
			    ((uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_GET_SPEED |
			     (uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_GET_POSITION));
#endif
	case MS_XCON_TYPE_CLIENT_IMPORT:
	    return XBOOLIFY(p_action_list->actions_bit_map &
			    ((uint32_t)E_ITEM_CLIENT_IMPORT_ACT_GET_SPEED_POSITION |
			     (uint32_t)E_ITEM_CLIENT_IMPORT_ACT_GET_INFO));

	case MS_XCON_TYPE_LOCAL_RECORD:
	case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	case MS_XCON_TYPE_LOCAL_LIVE:
	case MS_XCON_TYPE_SERVER_LIVE:
	case MS_XCON_TYPE_SERVER_PLAYBACK:
	case MS_XCON_TYPE_SERVER_EXPORT:
	case MS_XCON_TYPE_DISK_COPY:
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	case MS_XCON_TYPE_LIVE_TO_NET:
	case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	case MS_XCON_TYPE_IP_CLIENT_VOD:
	case MS_XCON_TYPE_UDP_CLIENT:
	case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	case MS_XCON_TYPE_UDP_TO_DEMUX:
	case MS_XCON_TYPE_IPTV_LIVE:
	case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
	case MS_XCON_TYPE_IPTV_RECORD:
	case MS_XCON_TYPE_LAST:
	case MS_XCON_TYPE_INVALID:
	    return XFALSE;
    }

    return XFALSE;
}

/*---------------------------------------------------------------------------*/
const char* ITEM::RequestHandlerFsmEventToString(_in_ ITEM_REQ_HANDLER_FSM_EVENT_TYPE event)
/*!<
  \Description: Returns a string representing the event
  \Parameters:
  \- event - the event to convert to string
  \Returns: a string representing the event
  \*---------------------------------------------------------------------------*/
{
    switch (event)
    {
	case E_ITEM_REQ_HANDLER_FSM_EV_TYPE_INVALID:
	    return "E_ITEM_REQ_HANDLER_FSM_EV_TYPE_INVALID";
	case E_ITEM_REQ_HANDLER_FSM_EV_TYPE_NEW_REQ:
	    return "E_ITEM_REQ_HANDLER_FSM_EV_TYPE_NEW_REQ";
	case E_ITEM_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE:
	    return "E_ITEM_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE";
	case E_ITEM_REQ_HANDLER_FSM_EV_TYPE_LAST:
	    return "E_ITEM_REQ_HANDLER_FSM_EV_TYPE_LAST";
    }
    return "Event type not found";
}


/*---------------------------------------------------------------------------*/
const char* ITEM::RequestHandlerFsmStateToString(_in_ ITEM_REQ_HANDLER_FSM_STATE state)
/*!<
  \Description: Returns a string representing the state
  \Parameters:
  \- event - the event to convert to string
  \Returns: a string representing the state
  \*---------------------------------------------------------------------------*/
{
    switch (state)
    {
	case E_ITEM_REQ_HANDLER_FSM_ST_INVALID:
	    return "E_ITEM_REQ_HANDLER_FSM_ST_INVALID";
	case E_ITEM_REQ_HANDLER_FSM_ST_IDLE:
	    return "E_ITEM_REQ_HANDLER_FSM_ST_IDLE";
	case E_ITEM_REQ_HANDLER_FSM_ST_HANDLING_REQ:
	    return "E_ITEM_REQ_HANDLER_FSM_ST_HANDLING_REQ";
	case E_ITEM_REQ_HANDLER_FSM_ST_HANDLING_REQ_NEXT_QUEUED:
	    return "E_ITEM_REQ_HANDLER_FSM_ST_HANDLING_REQ_NEXT_QUEUED";
	case E_ITEM_REQ_HANDLER_FSM_ST_LAST:
	    return "E_ITEM_REQ_HANDLER_FSM_ST_LAST";
    }
    return "State not found";
}


/*---------------------------------------------------------------------------*/
const char* ITEM::ActionListFsmEventToString(_in_ ITEM_ACTION_LIST_FSM_EVENT_TYPE event)
/*!<
  \Description: Returns a string representing the event of the action list fsm
  \Parameters:
  \- event - the event to convert to string
  \Returns: a string representing the event of the action list fsm
  \*---------------------------------------------------------------------------*/
{
    switch (event)
    {
	case E_ITEM_ACTION_LIST_FSM_EV_TYPE_INVALID:
	    return "E_ITEM_ACTION_LIST_FSM_EV_TYPE_INVALID";
	case E_ITEM_ACTION_LIST_FSM_EV_TYPE_UPDATE_PARAMS:
	    return "E_ITEM_ACTION_LIST_FSM_EV_TYPE_UPDATE_PARAMS";
	case E_ITEM_ACTION_LIST_FSM_EV_TYPE_REMOVE_PARAMS:
		return "E_ITEM_ACTION_LIST_FSM_EV_TYPE_REMOVE_PARAMS";
	case E_ITEM_ACTION_LIST_FSM_EV_TYPE_GET_PARAMS:
	    return "E_ITEM_ACTION_LIST_FSM_EV_TYPE_GET_PARAMS";
	case E_ITEM_ACTION_LIST_FSM_EV_TYPE_DO:
	    return "E_ITEM_ACTION_LIST_FSM_EV_TYPE_DO";
	case E_ITEM_ACTION_LIST_FSM_EV_TYPE_UNDO:
	    return "E_ITEM_ACTION_LIST_FSM_EV_TYPE_UNDO";
	case E_ITEM_ACTION_LIST_FSM_EV_TYPE_ACTION_DONE:
	    return "E_ITEM_ACTION_LIST_FSM_EV_TYPE_ACTION_DONE";
	case E_ITEM_ACTION_LIST_FSM_EV_TYPE_ACTION_UNDONE:
	    return "E_ITEM_ACTION_LIST_FSM_EV_TYPE_ACTION_UNDONE";
	case E_ITEM_ACTION_LIST_FSM_EV_TYPE_LAST:
	    return "E_ITEM_ACTION_LIST_FSM_EV_TYPE_LAST";
    }
    return "Event type not found";
}


/*---------------------------------------------------------------------------*/
const char* ITEM::ActionListFsmStateToString(_in_ ITEM_ACTION_LIST_FSM_STATE state)
/*!<
  \Description: Returns a string representing the state of the action list fsm
  \Parameters:
  \- state - the state to convert to string
  \Returns: a string representing the state of the action list fsm
  \*---------------------------------------------------------------------------*/
{
    switch (state)
    {
	case E_ITEM_ACTION_LIST_FSM_ST_INVALID:
	    return "E_ITEM_ACTION_LIST_FSM_ST_INVALID";
	case E_ITEM_ACTION_LIST_FSM_ST_IDLE:
	    return "E_ITEM_ACTION_LIST_FSM_ST_IDLE";
	case E_ITEM_ACTION_LIST_FSM_ST_DOING:
	    return "E_ITEM_ACTION_LIST_FSM_ST_DOING";
	case E_ITEM_ACTION_LIST_FSM_ST_ERROR:
	    return "E_ITEM_ACTION_LIST_FSM_ST_ERROR";
	case E_ITEM_ACTION_LIST_FSM_ST_UNDOING:
	    return "E_ITEM_ACTION_LIST_FSM_ST_UNDOING";
	case E_ITEM_ACTION_LIST_FSM_ST_LAST:
	    return "E_ITEM_ACTION_LIST_FSM_ST_LAST";
    }
    return "State type not found";
}

/*---------------------------------------------------------------------------*/
const char* ITEM::ActionFsmEventToString(_in_ ITEM_ACTION_FSM_EVENT_TYPE event)
/*!<
  \Description: Returns a string representing the event of the action fsm
  \Parameters:
  \- event - the event to convert to string
  \Returns: a string representing the event of the action fsm
  \*---------------------------------------------------------------------------*/
{
    switch (event)
    {
	case E_ITEM_ACTION_FSM_EV_TYPE_INVALID:
	    return "E_ITEM_ACTION_FSM_EV_TYPE_INVALID";
	case E_ITEM_ACTION_FSM_EV_TYPE_DO:
	    return "E_ITEM_ACTION_FSM_EV_TYPE_DO";
	case E_ITEM_ACTION_FSM_EV_TYPE_UNDO:
	    return "E_ITEM_ACTION_FSM_EV_TYPE_UNDO";
	case E_ITEM_ACTION_FSM_EV_TYPE_DONE:
	    return "E_ITEM_ACTION_FSM_EV_TYPE_DONE";
	case E_ITEM_ACTION_FSM_EV_TYPE_UNDONE:
	    return "E_ITEM_ACTION_FSM_EV_TYPE_UNDONE";
	case E_ITEM_ACTION_FSM_EV_TYPE_LAST:
	    return "E_ITEM_ACTION_FSM_EV_TYPE_LAST";
    }
    return "Item action event not found";
}

/*---------------------------------------------------------------------------*/
const char* ITEM::ActionFsmStateToString(_in_ ITEM_ACTION_FSM_STATE state)
/*!<
  \Description: Returns a string representing the state of the action fsm
  \Parameters:
  \- state - the state to convert to string
  \Returns: a string representing the state of the action fsm
  \*---------------------------------------------------------------------------*/
{
    switch (state)
    {
	case E_ITEM_ACTION_FSM_ST_INVALID:
	    return "E_ITEM_ACTION_FSM_ST_INVALID";
	case E_ITEM_ACTION_FSM_ST_IDLE:
	    return "E_ITEM_ACTION_FSM_ST_IDLE";
	case E_ITEM_ACTION_FSM_ST_DOING:
	    return "E_ITEM_ACTION_FSM_ST_DOING";
	case E_ITEM_ACTION_FSM_ST_ERROR:
	    return "E_ITEM_ACTION_FSM_ST_ERROR";
	case E_ITEM_ACTION_FSM_ST_UNDOING:
	    return "E_ITEM_ACTION_FSM_ST_UNDOING";
	case E_ITEM_ACTION_FSM_ST_LAST:
	    return "E_ITEM_ACTION_FSM_ST_LAST";
    }
    return "Item action state not found";
}


/*---------------------------------------------------------------------------*/
const char* ITEM::ItemActionListToString(_in_ const ITEM_ACTION_LIST *p_action_list)
/*!<
  \Description: Returns a string representing the given action list
  \Parameters:
  \- p_action_list - Pointer to the action list to convert to string
  \Returns: a string representing the given action list
  \*---------------------------------------------------------------------------*/
{
    uint32_t i;
    uint32_t bit = 0x00000001;
    unsigned length = 0;
    const char *p_str;
    static char buffer[MAX_ACTION_LIST_STRING];
    unsigned str_len;

    /*
       done by returning pointer to global buffer
       Since this code is not reentrant this is not a problem.
       This code is for debug only.
    */
    memset(buffer, 0, sizeof(buffer));

    for (i=0 ; i<NUM_BITS(uint32_t) ; ++i)
    {
	if (p_action_list->actions_bit_map & bit)
	{
	    p_str = ItemActionIDToString(p_action_list->xcon_type, bit);
	    if (p_str)
	    {
		str_len = strlen(p_str);
		memcpy(buffer+length, p_str, str_len);
		length += strlen(p_str);
		buffer[length] = ',';
		++length;
		buffer[length] = ' ';
		++length;
	    }
	}
	bit <<= 1;
    }
    if(length > 2)
    {
	buffer[length-2] = '\0'; /* remove the last ", " */
    }
    else if (length == 0)
    {
	/* empty list */
	strcpy(buffer, "EMPTY");
    }
    return buffer;
}

/*---------------------------------------------------------------------------*/
const char* ITEM::ItemActionIDToString(
    _in_ MS_XCON_TYPE xcon_type,
    _in_ uint32_t     action_id)
/*!<
  \Description: Returns a string representing the given action id for the given
  xcon type
  \Parameters:
  \- xcon_type - Xcont type for which the given action ID relates
  \- action_id - the ID of the action to convert to string
  \Returns: a string representing the given action id for the given xcon type
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ItemActionIDToString");

    switch (xcon_type)
    {

	case MS_XCON_TYPE_LOCAL_PLAYBACK:
	    switch (((ITEM_LOCAL_PLAYBACK_ACTION)action_id))
	    {
		case E_ITEM_LOCAL_PB_ACT_INVALID:
		    return "E_ITEM_LOCAL_PB_ACT_INVALID";
		case E_ITEM_LOCAL_PB_ACT_PREPARE_MDI:
		    return "E_ITEM_LOCAL_PB_ACT_PREPARE_MDI";
		case E_ITEM_LOCAL_PB_ACT_PREPARE_TO_PLAY:
		    return "E_ITEM_LOCAL_PB_ACT_PREPARE_TO_PLAY";
		case E_ITEM_LOCAL_PB_ACT_START_BUFFERING :
		    return "E_ITEM_LOCAL_PB_ACT_START_BUFFERING";
		case E_ITEM_LOCAL_PB_ACT_MMAP_CHUNK_INPUT:
		    return "E_ITEM_LOCAL_PB_ACT_MMAP_CHUNK_INPUT";
		case E_ITEM_LOCAL_PB_ACT_SET_DRM_BUFFERS:
		    return "E_ITEM_LOCAL_PB_ACT_SET_DRM_BUFFERS";
		case E_ITEM_LOCAL_PB_ACT_PREPARE_VIDEO_DECODER :
		    return "E_ITEM_LOCAL_PB_ACT_PREPARE_VIDEO_DECODER";
		case E_ITEM_LOCAL_PB_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID :
			return "E_ITEM_LOCAL_PB_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID";
		case E_ITEM_LOCAL_PB_ACT_PREPARE_AUDIO_DECODER :
		    return "E_ITEM_LOCAL_PB_ACT_PREPARE_AUDIO_DECODER";
		case E_ITEM_LOCAL_PB_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID :
			return "E_ITEM_LOCAL_PB_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID";
		case E_ITEM_LOCAL_PB_ACT_START_PLAY:
		    return "E_ITEM_LOCAL_PB_ACT_START_PLAY";
		case E_ITEM_LOCAL_PB_ACT_START_DECODING_VIDEO:
		    return "E_ITEM_LOCAL_PB_ACT_START_DECODING_VIDEO";
		case E_ITEM_LOCAL_PB_ACT_START_DECODING_AUDIO:
		    return "E_ITEM_LOCAL_PB_ACT_START_DECODING_AUDIO";
		case E_ITEM_LOCAL_PB_ACT_SET_SPEED:
		    return "E_ITEM_LOCAL_PB_ACT_SET_SPEED";
		case E_ITEM_LOCAL_PB_ACT_SET_POSITION:
		    return "E_ITEM_LOCAL_PB_ACT_SET_POSITION";
		case E_ITEM_LOCAL_PB_ACT_ADVANCE_FRAMES:
		    return "E_ITEM_LOCAL_PB_ACT_ADVANCE_FRAMES";
		case E_ITEM_LOCAL_PB_ACT_GET_SPEED_POSITION:
		    return "E_ITEM_LOCAL_PB_ACT_GET_SPEED_POSITION";
		case E_ITEM_LOCAL_PB_ACT_GET_INFO:
		    return "E_ITEM_LOCAL_PB_ACT_GET_INFO";
		case E_ITEM_LOCAL_PB_ACT_SET_OUT_POINT:
			return "E_ITEM_LOCAL_PB_ACT_SET_OUT_POINT";
		case E_ITEM_LOCAL_PB_ACT_SET_IN_POINT:
			return "E_ITEM_LOCAL_PB_ACT_SET_IN_POINT";
		case E_ITEM_LOCAL_PB_ACT_FLUSH_BUFFERS:
			return "E_ITEM_LOCAL_PB_ACT_FLUSH_BUFFERS";
		case E_ITEM_LOCAL_PB_ACT_FLUSH_ALL_BUFFERS:
		    return "E_ITEM_LOCAL_PB_ACT_FLUSH_ALL_BUFFERS";
		case E_ITEM_LOCAL_PB_ACT_SET_NO_ENCRYPTION:
		    return "E_ITEM_LOCAL_PB_ACT_SET_NO_ENCRYPTION";
		case E_ITEM_LOCAL_PB_ACT_GET_SPEED_POSITION_NOT_PLAYING:
		    return "E_ITEM_LOCAL_PB_ACT_GET_SPEED_POSITION_NOT_PLAYING";
		case E_ITEM_LOCAL_PB_ACT_PREPARE_DRM:
		    return "E_ITEM_LOCAL_PB_ACT_PREPARE_DRM";
		case E_ITEM_LOCAL_PB_ACT_HANDLE_SYSTEM_OBJECT:
		    return "E_ITEM_LOCAL_PB_ACT_HANDLE_SYSTEM_OBJECT";
	    }
	    break;
	case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	    switch (((ITEM_LOCAL_BDL_RECORD_ACTION)action_id))
	    {
		case E_ITEM_LOCAL_BDL_REC_ACT_INVALID:
		    return "E_ITEM_LOCAL_BDL_REC_ACT_INVALID";
		case E_ITEM_LOCAL_BDL_REC_ACT_PREPARE_TO_RECORD:
		    return "E_ITEM_LOCAL_BDL_REC_ACT_PREPARE_TO_RECORD";
		case E_ITEM_LOCAL_BDL_REC_ACT_START_RECORDING:
		    return "E_ITEM_LOCAL_BDL_REC_ACT_START_RECORDING";
	    }
	    break;
	case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
	    switch (((ITEM_PLAYBACK_TO_NETWORK_ACTION)action_id))
	    {
		case E_ITEM_PB_TO_NET_ACT_INVALID:
		    return "E_ITEM_PB_TO_NET_ACT_INVALID";
		case E_ITEM_PB_TO_NET_ACT_UPDATE_CONTENT_INFO:
		    return "E_ITEM_PB_TO_NET_ACT_UPDATE_CONTENT_INFO";
		case E_ITEM_PB_TO_NET_ACT_PREPARE_MDI:
		    return "E_ITEM_PB_TO_NET_ACT_PREPARE_MDI";
                case E_ITEM_PB_TO_NET_ACT_PREPARE_PLAY_TO_NET:
                    return "E_ITEM_PB_TO_NET_ACT_PREPARE_PLAY_TO_NET";
                case E_ITEM_PB_TO_NET_ACT_UPDATE_PAT_PMT:
                    return "E_ITEM_PB_TO_NET_ACT_UPDATE_PAT_PMT";
		case E_ITEM_PB_TO_NET_ACT_PREPARE_DRM:
		    return "E_ITEM_PB_TO_NET_ACT_PREPARE_DRM";
		case E_ITEM_PB_TO_NET_ACT_SET_DRM_BUFFERS:
		    return "E_ITEM_PB_TO_NET_ACT_SET_DRM_BUFFERS";
                case E_ITEM_PB_TO_NET_ACT_PREPARE_BUFFERING :
                    return "E_ITEM_PB_TO_NET_ACT_PREPARE_BUFFERING";
		case E_ITEM_PB_TO_NET_ACT_START_BUFFERING :
		    return "E_ITEM_PB_TO_NET_ACT_START_BUFFERING";
		case E_ITEM_PB_TO_NET_ACT_SET_SOCKET_PRIORITY:
		    return "E_ITEM_PB_TO_NET_ACT_SET_SOCKET_PRIORITY";
		case E_ITEM_PB_TO_NET_ACT_START_PLAY :
		    return "E_ITEM_PB_TO_NET_ACT_START_PLAY";
		case E_ITEM_PB_TO_NET_ACT_SET_SPEED :
		    return "E_ITEM_PB_TO_NET_ACT_SET_SPEED";
		case E_ITEM_PB_TO_NET_ACT_SET_POSITION:
		    return "E_ITEM_PB_TO_NET_ACT_SET_POSITION";
		case E_ITEM_PB_TO_NET_ACT_GET_SPEED_POSITION:
		    return "E_ITEM_PB_TO_NET_ACT_GET_SPEED_POSITION";
		case E_ITEM_PB_TO_NET_ACT_HTTP_REQ_RECEIVED:
		    return "E_ITEM_PB_TO_NET_ACT_HTTP_REQ_RECEIVED";
		case E_ITEM_PB_TO_NET_ACT_SET_NO_ENCRYPTION:
		    return "E_ITEM_PB_TO_NET_ACT_SET_NO_ENCRYPTION";
		case E_ITEM_PB_TO_NET_CHECK_EOF:
		    return "E_ITEM_PB_TO_NET_CHECK_EOF";
		case E_ITEM_PB_TO_NET_ACT_PROCESS_HTTP_HEAD_REQUEST:
		    return "E_ITEM_PB_TO_NET_ACT_PROCESS_HTTP_HEAD_REQUEST";
	    }
	    break;
	case MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK:
	    switch (((ITEM_PLAYBACK_CA_TO_NET_ACTION)action_id))
	    {
                case E_ITEM_PB_CA_TO_NET_ACT_INVALID:
		    return "E_ITEM_PB_CA_TO_NET_ACT_INVALID";
                case E_ITEM_PB_CA_TO_NET_ACT_PREPARE_MDI:
		    return "E_ITEM_PB_CA_TO_NET_ACT_PREPARE_MDI";
                case E_ITEM_PB_CA_TO_NET_ACT_PREPARE_DMXOUT:
		    return "E_ITEM_PB_CA_TO_NET_ACT_PREPARE_DMXOUT";
                case E_ITEM_PB_CA_TO_NET_ACT_PREPARE_DMXIN:
		    return "E_ITEM_PB_CA_TO_NET_ACT_PREPARE_DMXIN";
                case E_ITEM_PB_CA_TO_NET_ACT_MMAP_CHUNK_INPUT:
		    return "E_ITEM_PB_CA_TO_NET_ACT_MMAP_CHUNK_INPUT";
                case E_ITEM_PB_CA_TO_NET_ACT_PREPARE_BUFFERING:
		    return "E_ITEM_PB_CA_TO_NET_ACT_PREPARE_BUFFERING";
                case E_ITEM_PB_CA_TO_NET_ACT_START_BUFFERING:
		    return "E_ITEM_PB_CA_TO_NET_ACT_START_BUFFERING";
                case E_ITEM_PB_CA_TO_NET_ACT_PREPARE_DRM:
		    return "E_ITEM_PB_CA_TO_NET_ACT_PREPARE_DRM";
                case E_ITEM_PB_CA_TO_NET_ACT_SET_DRM_BUFFERS:
		    return "E_ITEM_PB_CA_TO_NET_ACT_SET_DRM_BUFFERS";
                case E_ITEM_PB_CA_TO_NET_ACT_START_PLAY:
		    return "E_ITEM_PB_CA_TO_NET_ACT_START_PLAY";
                case E_ITEM_PB_CA_TO_NET_ACT_SET_NO_ENCRYPTION:
		    return "E_ITEM_PB_CA_TO_NET_ACT_SET_NO_ENCRYPTION";
                case E_ITEM_PB_CA_TO_NET_ACT_SET_SOCKET_PRIORITY:
		    return "E_ITEM_PB_CA_TO_NET_ACT_SET_SOCKET_PRIORITY";
                case E_ITEM_PB_CA_TO_NET_ACT_SET_SPEED:
		    return "E_ITEM_PB_CA_TO_NET_ACT_SET_SPEED";
                case E_ITEM_PB_CA_TO_NET_ACT_SET_POSITION:
		    return "E_ITEM_PB_CA_TO_NET_ACT_SET_POSITION";
                case E_ITEM_PB_CA_TO_NET_ACT_GET_SPEED_POSITION:
		    return "E_ITEM_PB_CA_TO_NET_ACT_GET_SPEED_POSITION";
                case E_ITEM_PB_CA_TO_NET_ACT_HTTP_REQ_RECEIVED:
		    return "E_ITEM_PB_CA_TO_NET_ACT_HTTP_REQ_RECEIVED";
                case E_ITEM_PB_CA_TO_NET_CHECK_EOF:
		    return "E_ITEM_PB_CA_TO_NET_CHECK_EOF";
	    }
	    break;
	case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
	    switch (((ITEM_TRANSCODE_PLAYBACK_TO_NETWORK_ACTION)action_id))
	    {
		case E_ITEM_TRANSCODE_PB_TO_NET_ACT_INVALID:
		    return "E_ITEM_TRANSCODE_PB_TO_NET_ACT_INVALID";
		case E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_MDI:
		    return "E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_MDI";
		case E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_DRM:
		    return "E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_DRM";
		case E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_TO_PLAY:
		    return "E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_TO_PLAY";
		case E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_TRANSCODING:
		    return "E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_TRANSCODING";
                case E_ITEM_TRANSCODE_PB_TO_NET_ACT_PROCESS_HTTP_HEAD_REQUEST:
                    return "E_ITEM_TRANSCODE_PB_TO_NET_ACT_PROCESS_HTTP_HEAD_REQUEST";
		case E_ITEM_TRANSCODE_PB_TO_NET_ACT_MMAP_CHUNK_INPUT:
		    return "E_ITEM_TRANSCODE_PB_TO_NET_ACT_MMAP_CHUNK_INPUT";
		case E_ITEM_TRANSCODE_PB_TO_NET_ACT_SET_DRM_BUFFERS:
		    return "E_ITEM_TRANSCODE_PB_TO_NET_ACT_SET_DRM_BUFFERS";
		case E_ITEM_TRANSCODE_PB_TO_NET_ACT_FLUSH_BUFFERS:
		    return "E_ITEM_TRANSCODE_PB_TO_NET_ACT_FLUSH_BUFFERS";
		case E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_BUFFERING_GET_REQUEST:
		    return "E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_BUFFERING_GET_REQUEST";
		case E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_BUFFERING :
		    return "E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_BUFFERING";
		case E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_TRANSCODING:
		    return "E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_TRANSCODING";
		case E_ITEM_TRANSCODE_PB_TO_NET_ACT_PERFORM_DRM_SEEK_TRANSITION:
		    return "E_ITEM_TRANSCODE_PB_TO_NET_ACT_PERFORM_DRM_SEEK_TRANSITION";
		case E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_PLAY :
		    return "E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_PLAY";
		case E_ITEM_TRANSCODE_PB_TO_NET_ACT_HTTP_REQ_RECEIVED:
		    return "E_ITEM_TRANSCODE_PB_TO_NET_ACT_HTTP_REQ_RECEIVED";
		case E_ITEM_TRANSCODE_PB_TO_NET_CHECK_EOF:
		    return "E_ITEM_TRANSCODE_PB_TO_NET_CHECK_EOF";
		case E_ITEM_TRANSCODE_PB_TO_NET_ACT_SET_NO_ENCRYPTION:
		    return "E_ITEM_TRANSCODE_PB_TO_NET_ACT_SET_NO_ENCRYPTION";
		case E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_VIDEO_DECODER:
			return "E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_VIDEO_DECODER";
		case E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_AUDIO_DECODER:
			return "E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_AUDIO_DECODER";
		case E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_DECODING_AUDIO:
			return "E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_DECODING_AUDIO";
		case E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_DECODING_VIDEO:
			return "E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_DECODING_VIDEO";
		case E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_VIDEO_ES_FILTER:
			return "E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_VIDEO_ES_FILTER";
		case E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_AUDIO_ES_FILTER:
			return "E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_AUDIO_ES_FILTER";
		case E_ITEM_TRANSCODE_PB_TO_NET_ACT_UPDATE_PAT_PMT:
		    return "E_ITEM_TRANSCODE_PB_TO_NET_ACT_UPDATE_PAT_PMT";
		case E_ITEM_TRANSCODE_PB_TO_NET_ACT_HANDLE_DRM_ERROR:
		    return "E_ITEM_TRANSCODE_PB_TO_NET_ACT_HANDLE_DRM_ERROR";
		case E_ITEM_TRANSCODE_PB_TO_NET_ACT_UPDATE_APP_INFO:
			return "E_ITEM_TRANSCODE_PB_TO_NET_ACT_UPDATE_APP_INFO";
		case E_ITEM_TRANSCODE_PB_TO_NET_ACT_HANDLE_PMT_CHANGE:
		    return "E_ITEM_TRANSCODE_PB_TO_NET_ACT_HANDLE_PMT_CHANGE";
                case E_ITEM_TRANSCODE_PB_TO_NET_ACT_SET_GROWING_STATUS:
                    return "E_ITEM_TRANSCODE_PB_TO_NET_ACT_SET_GROWING_STATUS";
		case E_ITEM_TRANSCODE_PB_TO_NET_ACT_GET_SPEED_POSITION:
		    return "E_ITEM_TRANSCODE_PB_TO_NET_ACT_GET_SPEED_POSITION";
		case E_ITEM_TRANSCODE_PB_TO_NET_ACT_GET_NEXT_SUBLICENSE:
		    return "E_ITEM_TRANSCODE_PB_TO_NET_ACT_GET_NEXT_SUBLICENSE";
	    }
	    break;
	case MS_XCON_TYPE_LOCAL_RECORD:
	    switch (((ITEM_LOCAL_RECORD_ACTION)action_id))
	    {
		case E_ITEM_LOCAL_REC_ACT_INVALID:
		    return "E_ITEM_LOCAL_REC_ACT_INVALID";
		case E_ITEM_LOCAL_REC_ACT_PREPARE_TO_RECORD:
		    return "E_ITEM_LOCAL_REC_ACT_PREPARE_TO_RECORD";
		case E_ITEM_LOCAL_REC_ACT_START_RECORDING:
		    return "E_ITEM_LOCAL_REC_ACT_START_RECORDING";
		case E_ITEM_LOCAL_REC_ACT_SET_DRM_BUFFERS:
		    return "E_ITEM_LOCAL_REC_ACT_SET_DRM_BUFFERS";
		case E_ITEM_LOCAL_REC_ACT_SAVE_PMT:
		    return "E_ITEM_LOCAL_REC_ACT_SAVE_PMT";
		case E_ITEM_LOCAL_REC_ACT_SET_NO_ENCRYPTION:
		    return "E_ITEM_LOCAL_REC_ACT_SET_NO_ENCRYPTION";
		case E_ITEM_LOCAL_REC_ACT_PREPARE_DRM:
                    return "E_ITEM_LOCAL_REC_ACT_PREPARE_DRM";
		case E_ITEM_LOCAL_REC_ACT_ADD_PMT_TO_STREAM:
		    return "E_ITEM_LOCAL_REC_ACT_ADD_PMT_TO_STREAM";
		case E_ITEM_LOCAL_REC_ACT_FLUSH_LAST_BUFFER:
		    return "E_ITEM_LOCAL_REC_ACT_FLUSH_LAST_BUFFER";
		case E_ITEM_LOCAL_REC_ACT_CLEAN_DEMUX_OUTPUT_BUFFER:
		    return "E_ITEM_LOCAL_REC_ACT_CLEAN_DEMUX_OUTPUT_BUFFER";
	    }
	    break;
	case MS_XCON_TYPE_CLIENT_VOD:
	    switch (((ITEM_CLIENT_VOD_ACTION)action_id))
	    {
		case E_ITEM_CLIENT_VOD_ACT_INVALID:
		    return "E_ITEM_CLIENT_VOD_ACT_INVALID";
		case E_ITEM_CLIENT_VOD_ACT_PREPARE_DEVS:
		    return "E_ITEM_CLIENT_VOD_ACT_PREPARE_DEVS";
		case E_ITEM_CLIENT_VOD_ACT_START_BUFFERING:
		    return "E_ITEM_CLIENT_VOD_ACT_START_BUFFERING";
		case E_ITEM_CLIENT_VOD_ACT_START_STREAMING:
		    return "E_ITEM_CLIENT_VOD_ACT_START_STREAMING";
		case E_ITEM_CLIENT_VOD_ACT_PREPARE_VIDEO_DECODER :
		    return "E_ITEM_CLIENT_VOD_ACT_PREPARE_VIDEO_DECODER";
		case E_ITEM_CLIENT_VOD_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID :
			return "E_ITEM_CLIENT_VOD_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID";
		case E_ITEM_CLIENT_VOD_ACT_PREPARE_AUDIO_DECODER :
		    return "E_ITEM_CLIENT_VOD_ACT_PREPARE_AUDIO_DECODER";
		case E_ITEM_CLIENT_VOD_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID :
			return "E_ITEM_CLIENT_VOD_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID";
		case E_ITEM_CLIENT_VOD_ACT_FLUSH_BUFFERS:
			return "E_ITEM_CLIENT_VOD_ACT_FLUSH_BUFFERS";
		case E_ITEM_CLIENT_VOD_ACT_START_DECODING_VIDEO:
		    return "E_ITEM_CLIENT_VOD_ACT_START_DECODING_VIDEO";
		case E_ITEM_CLIENT_VOD_ACT_START_DECODING_AUDIO:
		    return "E_ITEM_CLIENT_VOD_ACT_START_DECODING_AUDIO";
		case E_ITEM_CLIENT_VOD_ACT_SET_SPEED:
		    return "E_ITEM_CLIENT_VOD_ACT_SET_SPEED";
		case E_ITEM_CLIENT_VOD_ACT_SET_POSITION:
		    return "E_ITEM_CLIENT_VOD_ACT_SET_POSITION";
		case E_ITEM_CLIENT_VOD_ACT_GET_SPEED_POSITION:
		    return "E_ITEM_CLIENT_VOD_ACT_GET_SPEED_POSITION";
	    }
	    break;
	case MS_XCON_TYPE_DISK_COPY:
	    switch (((ITEM_DISK_COPY_ACTION)action_id))
	    {
		case E_ITEM_DISK_COPY_ACT_INVALID:
		    return "E_ITEM_DISK_COPY_ACT_INVALID";
		case E_ITEM_DISK_COPY_ACT_PREPARE_TO_COPY:
		    return "E_ITEM_DISK_COPY_ACT_PREPARE_TO_COPY";
		case E_ITEM_DISK_COPY_ACT_START_COPY:
		    return "E_ITEM_DISK_COPY_ACT_START_COPY";
	    }
	    break;
	case MS_XCON_TYPE_FILE_TRANSFER:
	    switch (((ITEM_FILE_TRANSFER_ACTION)action_id))
	    {
		case E_ITEM_FILE_TRANSFER_ACT_INVALID:
		    return "E_ITEM_FILE_TRANSFER_ACT_INVALID";
		case E_ITEM_FILE_TRANSFER_ACT_PREPARE_TO_COPY:
		    return "E_ITEM_FILE_TRANSFER_ACT_PREPARE_TO_COPY";
		case E_ITEM_FILE_TRANSFER_ACT_START_COPY:
		    return "E_ITEM_FILE_TRANSFER_ACT_START_COPY";
		case E_ITEM_FILE_TRANSFER_ACT_GET_FILE_TRANSFER_INFO:
		    return "E_ITEM_FILE_TRANSFER_ACT_GET_FILE_TRANSFER_INFO";
		case E_ITEM_FILE_TRANSFER_ACT_SET_BITRATE:
		    return "E_ITEM_FILE_TRANSFER_ACT_SET_BITRATE";
		case E_ITEM_FILE_TRANSFER_ACT_GET_BITRATE:
		    return "E_ITEM_FILE_TRANSFER_ACT_GET_BITRATE";
	    }
	    break;
	case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	    switch (((ITEM_STREAM_FROM_NETWORK_ACTION)action_id))
	    {
		case E_ITEM_STREAM_FROM_NET_ACT_INVALID:
		    return "E_ITEM_STREAM_FROM_NET_ACT_INVALID";
		case E_ITEM_STREAM_FROM_NET_ACT_SET_NO_ENCRYPTION:
		    return "E_ITEM_STREAM_FROM_NET_ACT_SET_NO_ENCRYPTION";
		case E_ITEM_STREAM_FROM_NET_ACT_PREPARE_TO_PLAY:
		    return "E_ITEM_STREAM_FROM_NET_ACT_PREPARE_TO_PLAY";
		case E_ITEM_STREAM_FROM_NET_ACT_PREPARE_DRM:
		    return "E_ITEM_STREAM_FROM_NET_ACT_PREPARE_DRM";
		case E_ITEM_STREAM_FROM_NET_ACT_MMAP_CHUNK_INPUT:
		    return "E_ITEM_STREAM_FROM_NET_ACT_MMAP_CHUNK_INPUT";
		case E_ITEM_STREAM_FROM_NET_ACT_SET_DRM_BUFFERS:
		    return "E_ITEM_STREAM_FROM_NET_ACT_SET_DRM_BUFFERS";
		case E_ITEM_STREAM_FROM_NET_ACT_SET_STREAMING_MODE:
		    return "E_ITEM_STREAM_FROM_NET_ACT_SET_STREAMING_MODE";
		case E_ITEM_STREAM_FROM_NET_ACT_START_BUFFERING :
		    return "E_ITEM_STREAM_FROM_NET_ACT_START_BUFFERING";
		case E_ITEM_STREAM_FROM_NET_ACT_PREPARE_VIDEO_DECODER :
		    return "E_ITEM_STREAM_FROM_NET_ACT_PREPARE_VIDEO_DECODER";
		case E_ITEM_STREAM_FROM_NET_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID :
			return "E_ITEM_STREAM_FROM_NET_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID";
		case E_ITEM_STREAM_FROM_NET_ACT_PREPARE_AUDIO_DECODER :
		    return "E_ITEM_STREAM_FROM_NET_ACT_PREPARE_AUDIO_DECODER";
		case E_ITEM_STREAM_FROM_NET_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID :
			return "E_ITEM_STREAM_FROM_NET_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID";
		case E_ITEM_STREAM_FROM_NET_ACT_FLUSH_BUFFERS:
			return "E_ITEM_STREAM_FROM_NET_ACT_FLUSH_BUFFERS";
		case E_ITEM_STREAM_FROM_NET_ACT_SET_SOCKET_PRIORITY:
		    return "E_ITEM_STREAM_FROM_NET_ACT_SET_SOCKET_PRIORITY";
		case E_ITEM_STREAM_FROM_NET_ACT_START_PLAY:
		    return "E_ITEM_STREAM_FROM_NET_ACT_START_PLAY";
		case E_ITEM_STREAM_FROM_NET_ACT_START_DECODING_VIDEO:
		    return "E_ITEM_STREAM_FROM_NET_ACT_START_DECODING_VIDEO";
		case E_ITEM_STREAM_FROM_NET_ACT_START_DECODING_AUDIO:
		    return "E_ITEM_STREAM_FROM_NET_ACT_START_DECODING_AUDIO";
		case E_ITEM_STREAM_FROM_NET_ACT_FLUSH:
		    return "E_ITEM_STREAM_FROM_NET_ACT_FLUSH";
		case E_ITEM_STREAM_FROM_NET_ACT_SET_SPEED:
		    return "E_ITEM_STREAM_FROM_NET_ACT_SET_SPEED";
		case E_ITEM_STREAM_FROM_NET_ACT_GET_POSITION:
		    return "E_ITEM_STREAM_FROM_NET_ACT_GET_POSITION";
		case E_ITEM_STREAM_FROM_NET_ACT_UPDATE_SELECTION:
		    return "E_ITEM_STREAM_FROM_NET_ACT_UPDATE_SELECTION";
		case E_ITEM_STREAM_FROM_NET_ACT_HANDLE_SYSTEM_OBJECT:
		    return "E_ITEM_STREAM_FROM_NET_ACT_HANDLE_SYSTEM_OBJECT";
		case E_ITEM_PLAY_FROM_HORIZONTAL_ACT_SET_SPEED:
		    return "E_ITEM_PLAY_FROM_HORIZONTAL_ACT_SET_SPEED";
		case E_ITEM_PLAY_FROM_HORIZONTAL_ACT_PMT_PROCESSING_COMPLETE:
		    return "E_ITEM_PLAY_FROM_HORIZONTAL_ACT_PMT_PROCESSING_COMPLETE";
		case E_ITEM_PLAY_FROM_HORIZONTAL_ACT_GET_SPEED_POSITION:
		    return "E_ITEM_PLAY_FROM_HORIZONTAL_ACT_GET_SPEED_POSITION";
		case E_ITEM_PLAY_FROM_HORIZONTAL_ACT_REOPEN_CONECTION:
		    return "E_ITEM_PLAY_FROM_HORIZONTAL_ACT_REOPEN_CONECTION";
	    }
	    break;
	case MS_XCON_TYPE_CLIENT_IMPORT:
	    switch (((ITEM_CLIENT_IMPORT_ACTION)action_id))
	    {
		case E_ITEM_CLIENT_IMPORT_ACT_INVALID:
		    return "E_ITEM_CLIENT_IMPORT_ACT_INVALID";
		case E_ITEM_CLIENT_IMPORT_ACT_PREPARE_MDI:
		    return "E_ITEM_CLIENT_IMPORT_ACT_PREPARE_MDI";
		case E_ITEM_CLIENT_IMPORT_ACT_PREPARE_TO_PLAY:
		    return "E_ITEM_CLIENT_IMPORT_ACT_PREPARE_TO_PLAY";
		case E_ITEM_CLIENT_IMPORT_ACT_START_BUFFERING :
		    return "E_ITEM_CLIENT_IMPORT_ACT_START_BUFFERING";
		case E_ITEM_CLIENT_IMPORT_ACT_MMAP_CHUNK_INPUT:
		    return "E_ITEM_CLIENT_IMPORT_ACT_MMAP_CHUNK_INPUT";
		case E_ITEM_CLIENT_IMPORT_ACT_PREPARE_VIDEO_DECODER :
		    return "E_ITEM_CLIENT_IMPORT_ACT_PREPARE_VIDEO_DECODER";
		case E_ITEM_CLIENT_IMPORT_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID :
			return "E_ITEM_CLIENT_IMPORT_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID";
		case E_ITEM_CLIENT_IMPORT_ACT_PREPARE_AUDIO_DECODER :
		    return "E_ITEM_CLIENT_IMPORT_ACT_PREPARE_AUDIO_DECODER";
		case E_ITEM_CLIENT_IMPORT_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID :
			return "E_ITEM_CLIENT_IMPORT_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID";
		case E_ITEM_CLIENT_IMPORT_ACT_START_PLAY:
		    return "E_ITEM_CLIENT_IMPORT_ACT_START_PLAY";
		case E_ITEM_CLIENT_IMPORT_ACT_START_DECODING_VIDEO:
		    return "E_ITEM_CLIENT_IMPORT_ACT_START_DECODING_VIDEO";
		case E_ITEM_CLIENT_IMPORT_ACT_START_DECODING_AUDIO:
		    return "E_ITEM_CLIENT_IMPORT_ACT_START_DECODING_AUDIO";
		case E_ITEM_CLIENT_IMPORT_ACT_SET_SPEED:
		    return "E_ITEM_CLIENT_IMPORT_ACT_SET_SPEED";
		case E_ITEM_CLIENT_IMPORT_ACT_SET_POSITION:
		    return "E_ITEM_CLIENT_IMPORT_ACT_SET_POSITION";
		case E_ITEM_CLIENT_IMPORT_ACT_ADVANCE_FRAMES:
		    return "E_ITEM_CLIENT_IMPORT_ACT_ADVANCE_FRAMES";
		case E_ITEM_CLIENT_IMPORT_ACT_GET_SPEED_POSITION:
		    return "E_ITEM_CLIENT_IMPORT_ACT_GET_SPEED_POSITION";
		case E_ITEM_CLIENT_IMPORT_ACT_GET_INFO:
		    return "E_ITEM_CLIENT_IMPORT_ACT_GET_INFO";
		case E_ITEM_CLIENT_IMPORT_ACT_SET_OUT_POINT:
			return "E_ITEM_CLIENT_IMPORT_ACT_SET_OUT_POINT";
		case E_ITEM_CLIENT_IMPORT_ACT_SET_IN_POINT:
			return "E_ITEM_CLIENT_IMPORT_ACT_SET_IN_POINT";
		case E_ITEM_CLIENT_IMPORT_ACT_FLUSH_BUFFERS:
			return "E_ITEM_CLIENT_IMPORT_ACT_FLUSH_BUFFERS";
	    }
	    break;

	case MS_XCON_TYPE_UDP_CLIENT:
	case MS_XCON_TYPE_UDP_TO_DEMUX:
	case MS_XCON_TYPE_IP_CLIENT_VOD:
	case MS_XCON_TYPE_IPTV_LIVE:
	    switch (((ITEM_UDP_CLIENT_ACTION)action_id))
	    {
		case E_ITEM_UDP_CLIENT_ACT_INVALID:
		    return "E_ITEM_UDP_CLIENT_ACT_INVALID";
		case E_ITEM_UDP_CLIENT_ACT_PREPARE_TO_STREAM:
		    return "E_ITEM_UDP_CLIENT_ACT_PREPARE_TO_STREAM";
		    case E_ITEM_UDP_CLIENT_ACT_MMAP_CHUNK_INPUT:
			return "E_ITEM_UDP_CLIENT_ACT_MMAP_CHUNK_INPUT";
		case E_ITEM_UDP_CLIENT_ACT_START_BUFFERING :
		    return "E_ITEM_UDP_CLIENT_ACT_START_BUFFERING";
		case E_ITEM_UDP_CLIENT_ACT_CONFIGURE_CLOCK_SYNC:
		    return "E_ITEM_UDP_CLIENT_ACT_CONFIGURE_CLOCK_SYNC";
		case E_ITEM_UDP_CLIENT_ACT_PREPARE_VIDEO_DECODER :
		    return "E_ITEM_UDP_CLIENT_ACT_PREPARE_VIDEO_DECODER";
		case E_ITEM_UDP_CLIENT_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID :
			return "E_ITEM_UDP_CLIENT_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID";
		case E_ITEM_UDP_CLIENT_ACT_PREPARE_AUDIO_DECODER :
		    return "E_ITEM_UDP_CLIENT_ACT_PREPARE_AUDIO_DECODER";
		case E_ITEM_UDP_CLIENT_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID :
			return "E_ITEM_UDP_CLIENT_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID";
		case E_ITEM_UDP_CLIENT_ACT_START_STREAMING:
		    return "E_ITEM_UDP_CLIENT_ACT_START_STREAMING";
		case E_ITEM_UDP_CLIENT_ACT_FINISH_PREPARE:
		    return "E_ITEM_UDP_CLIENT_ACT_FINISH_PREPARE";
		case E_ITEM_UDP_CLIENT_ACT_START_RUNNING:
		    return "E_ITEM_UDP_CLIENT_ACT_START_RUNNING";
		case E_ITEM_UDP_CLIENT_ACT_START_DECODING_VIDEO:
		    return "E_ITEM_UDP_CLIENT_ACT_START_DECODING_VIDEO";
		case E_ITEM_UDP_CLIENT_ACT_START_DECODING_AUDIO:
		    return "E_ITEM_UDP_CLIENT_ACT_START_DECODING_AUDIO";
		case E_ITEM_UDP_CLIENT_ACT_UPDATE_MULTICAST:
		    return "E_ITEM_UDP_CLIENT_ACT_UPDATE_MULTICAST";
		case E_ITEM_UDP_CLIENT_ACT_PREPARE_TO_STREAM_IPTV:
		    return "E_ITEM_UDP_CLIENT_ACT_PREPARE_TO_STREAM_IPTV";
		case E_ITEM_UDP_CLIENT_ACT_START_BUFFERING_IPTV:
		    return "E_ITEM_UDP_CLIENT_ACT_START_BUFFERING_IPTV";
	    }
	    break;
	case MS_XCON_TYPE_IPTV_RECORD:
	    switch (((ITEM_IPTV_RECORD_ACTION)action_id))
            {
		case E_ITEM_IPTV_REC_ACT_INVALID:
		    return "E_ITEM_IPTV_REC_ACT_INVALID";
		case E_ITEM_IPTV_REC_ACT_PREPARE_TO_STREAM:
		    return "E_ITEM_IPTV_REC_ACT_PREPARE_TO_STREAM";
		case E_ITEM_IPTV_REC_ACT_MMAP_CHUNK_INPUT:
		    return "E_ITEM_IPTV_REC_ACT_MMAP_CHUNK_INPUT";
		case E_ITEM_IPTV_REC_ACT_SET_DRM_BUFFERS:
		    return "E_ITEM_IPTV_REC_ACT_SET_DRM_BUFFERS";
		case E_ITEM_IPTV_REC_ACT_START_BUFFERING:
		    return "E_ITEM_IPTV_REC_ACT_START_BUFFERING";
		case E_ITEM_IPTV_REC_ACT_START_STREAMING:
		    return "E_ITEM_IPTV_REC_ACT_START_STREAMING";
		case E_ITEM_IPTV_REC_ACT_PREPARE_TO_RECORD:
		    return "E_ITEM_IPTV_REC_ACT_PREPARE_TO_RECORD";
		case E_ITEM_IPTV_REC_ACT_START_RECORDING:
		    return "E_ITEM_IPTV_REC_ACT_START_RECORDING";
		case E_ITEM_IPTV_REC_ACT_SET_NO_ENCRYPTION:
		    return "E_ITEM_IPTV_REC_ACT_SET_NO_ENCRYPTION";
		case E_ITEM_IPTV_REC_ACT_ACT_PREPARE_DRM:
		    return "E_ITEM_IPTV_REC_ACT_ACT_PREPARE_DRM";
	    }
            break;

	case MS_XCON_TYPE_LIVE_TO_NET:
	    switch (((ITEM_LIVE_TO_NET_ACTION)action_id))
	    {
		case E_ITEM_LIVE_TO_NET_ACT_INVALID:
		    return "E_ITEM_LIVE_TO_NET_ACT_INVALID";
		case E_ITEM_LIVE_TO_NET_ACT_SET_NO_ENCRYPTION:
		    return "E_ITEM_LIVE_TO_NET_ACT_SET_NO_ENCRYPTION";
		case E_ITEM_LIVE_TO_NET_ACT_PREPARE_TO_PLAY:
		    return "E_ITEM_LIVE_TO_NET_ACT_PREPARE_TO_PLAY";
		case E_ITEM_LIVE_TO_NET_ACT_PREPARE_DRM:
		    return "E_ITEM_LIVE_TO_NET_ACT_PREPARE_DRM";
		case E_ITEM_LIVE_TO_NET_ACT_SET_SOCKET_PRIORITY:
		    return "E_ITEM_LIVE_TO_NET_ACT_SET_SOCKET_PRIORITY";
		case E_ITEM_LIVE_TO_NET_ACT_START_PLAY:
		    return "E_ITEM_LIVE_TO_NET_ACT_START_PLAY";
		case E_ITEM_LIVE_TO_NET_ACT_HTTP_REQ_RECEIVED:
		    return "E_ITEM_LIVE_TO_NET_ACT_HTTP_REQ_RECEIVED";
		case E_ITEM_LIVE_TO_NET_ACT_CLEAN_DEMUX_OUTPUT_BUFFER:
		    return "E_ITEM_LIVE_TO_NET_ACT_CLEAN_DEMUX_OUTPUT_BUFFER";

	    }
	    break;
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
	    switch (((ITEM_ADAPTIVE_BITRATE_LIVE_ACTION)action_id))
	    {
		case E_ITEM_ABR_LIVE_ACT_INVALID:
		    return"E_ITEM_ABR_LIVE_ACT_INVALID";
		case E_ITEM_ABR_LIVE_ACT_PREPARE_TO_PLAY:
		    return"E_ITEM_ABR_LIVE_ACT_PREPARE_TO_PLAY";
		case E_ITEM_ABR_LIVE_ACT_MMAP_CHUNK_INPUT:
		    return"E_ITEM_ABR_LIVE_ACT_MMAP_CHUNK_INPUT";
		case E_ITEM_ABR_LIVE_ACT_PREPARE_VIDEO_DECODER:
		    return"E_ITEM_ABR_LIVE_ACT_PREPARE_VIDEO_DECODER";
		case E_ITEM_ABR_LIVE_ACT_PREPARE_AUDIO_DECODER:
		    return"E_ITEM_ABR_LIVE_ACT_PREPARE_AUDIO_DECODER";
		case E_ITEM_ABR_LIVE_ACT_SET_ABR_MODE:
		    return "E_ITEM_ABR_LIVE_ACT_SET_ABR_MODE";
		case E_ITEM_ABR_LIVE_ACT_START_BUFFERING:
		    return"E_ITEM_ABR_LIVE_ACT_START_BUFFERING";
		case E_ITEM_ABR_LIVE_ACT_START_DECODING_VIDEO:
		    return"E_ITEM_ABR_LIVE_ACT_START_DECODING_VIDEO";
		case E_ITEM_ABR_LIVE_ACT_START_DECODING_AUDIO:
		    return"E_ITEM_ABR_LIVE_ACT_START_DECODING_AUDIO";
		case E_ITEM_ABR_LIVE_ACT_START_PLAY:
		    return"E_ITEM_ABR_LIVE_ACT_START_PLAY";
		case E_ITEM_ABR_LIVE_ACT_SET_SPEED:
		    return"E_ITEM_ABR_LIVE_ACT_SET_SPEED";
		case E_ITEM_ABR_LIVE_ACT_SET_POSITION:
		    return"E_ITEM_ABR_LIVE_ACT_SET_POSITION";
		case E_ITEM_ABR_LIVE_ACT_GET_SPEED:
		    return"E_ITEM_ABR_LIVE_ACT_GET_SPEED";
		case E_ITEM_ABR_LIVE_ACT_GET_POSITION:
		    return"E_ITEM_ABR_LIVE_ACT_GET_POSITION";
		case E_ITEM_ABR_LIVE_ACT_GET_DURATION:
		    return "E_ITEM_ABR_LIVE_ACT_GET_DURATION";
		case E_ITEM_ABR_LIVE_ACT_CW_READY_INDICATION:
		    return "E_ITEM_ABR_LIVE_ACT_CW_READY_INDICATION";
		case E_ITEM_ABR_LIVE_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID:
		    return "E_ITEM_ABR_LIVE_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID";
		case E_ITEM_ABR_LIVE_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID:
		    return "E_ITEM_ABR_LIVE_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID";
		case E_ITEM_ABR_LIVE_ACT_FLUSH_BUFFERS:
		    return "E_ITEM_ABR_LIVE_ACT_FLUSH_BUFFERS";
		case E_ITEM_ABR_LIVE_ACT_PREPARE_DRM:
		    return "E_ITEM_ABR_LIVE_ACT_PREPARE_DRM";
	    }
	    break;
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	    switch (((ITEM_SMOOTH_STREAMING_VOD_ACTION)action_id))
	    {
		case E_ITEM_SMOOTH_STREAMING_VOD_ACT_INVALID:
		    return "E_ITEM_SMOOTH_STREAMING_VOD_ACT_INVALID";
		case E_ITEM_SMOOTH_STREAMING_VOD_ACT_PREPARE_VIDEO_DECODER:
		    return "E_ITEM_SMOOTH_STREAMING_VOD_ACT_PREPARE_VIDEO_DECODER";
		case E_ITEM_SMOOTH_STREAMING_VOD_ACT_PREPARE_AUDIO_DECODER:
		    return "E_ITEM_SMOOTH_STREAMING_VOD_ACT_PREPARE_AUDIO_DECODER";
		case E_ITEM_SMOOTH_STREAMING_VOD_ACT_PREPARE_SUBTITLES:
		    return "E_ITEM_SMOOTH_STREAMING_VOD_ACT_PREPARE_SUBTITLES";
		case E_ITEM_SMOOTH_STREAMING_VOD_ACT_SET_ABR_MODE:
		    return "E_ITEM_SMOOTH_STREAMING_VOD_ACT_SET_ABR_MODE";
		case E_ITEM_SMOOTH_STREAMING_VOD_ACT_PREPARE_DRM:
		    return "E_ITEM_SMOOTH_STREAMING_VOD_ACT_PREPARE_DRM";
		case E_ITEM_SMOOTH_STREAMING_VOD_ACT_START_BUFFERING:
		    return "E_ITEM_SMOOTH_STREAMING_VOD_ACT_START_BUFFERING";
		case E_ITEM_SMOOTH_STREAMING_VOD_ACT_START_PLAY:
		    return "E_ITEM_SMOOTH_STREAMING_VOD_ACT_START_PLAY";
		case E_ITEM_SMOOTH_STREAMING_VOD_ACT_SET_SPEED:
		    return "E_ITEM_SMOOTH_STREAMING_VOD_ACT_SET_SPEED";
		case E_ITEM_SMOOTH_STREAMING_VOD_ACT_SET_POSITION:
		    return "E_ITEM_SMOOTH_STREAMING_VOD_ACT_SET_POSITION";
		case E_ITEM_SMOOTH_STREAMING_VOD_ACT_GET_POSITION:
		    return "E_ITEM_SMOOTH_STREAMING_VOD_ACT_GET_POSITION";
		case E_ITEM_SMOOTH_STREAMING_VOD_ACT_GET_DURATION:
		    return "E_ITEM_SMOOTH_STREAMING_VOD_ACT_GET_DURATION";
		case E_ITEM_SMOOTH_STREAMING_VOD_ACT_GET_SPEED:
		    return "E_ITEM_SMOOTH_STREAMING_VOD_ACT_GET_POSITION";
		case E_ITEM_SMOOTH_STREAMING_VOD_ACT_UPDATE_SELECTION:
		    return "E_ITEM_SMOOTH_STREAMING_VOD_ACT_UPDATE_SELECTION";
	    }
	    break;
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	    switch (((ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_ACTION)action_id))
	    {
		case E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_ACT_INVALID:
		    return "E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_ACT_INVALID";
		case E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_ACT_TRUNCATE:
		    return "E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_ACT_TRUNCATE";
		case E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_ACT_SET_POSITION:
		    return "E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_ACT_SET_POSITION";
		case E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_ACT_SET_ABR_MODE:
		    return "E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_ACT_SET_ABR_MODE";
		case E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_ACT_PREPARE:
		    return "E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_ACT_PREPARE";
		case E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_ACT_UPDATE_SELECTION:
		    return "E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_ACT_UPDATE_SELECTION";
		case E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_ACT_START_DOWNLOAD:
		    return "E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_ACT_START_DOWNLOAD";
	    }
	    break ;

        case MS_XCON_TYPE_SERVER_EXPORT:
            switch (((ITEM_STREAM_EXPORT_ACTION)action_id))
            {
                case E_ITEM_STREAM_EXPORT_ACT_INVALID:
                    return "E_ITEM_STREAM_EXPORT_ACT_INVALID";
                case E_ITEM_STREAM_EXPORT_ACT_PREPARE_TO_EXPORT:
                    return "E_ITEM_STREAM_EXPORT_ACT_PREPARE_TO_EXPORT";
                case E_ITEM_STREAM_EXPORT_ACT_START_EXPORTING:
                    return "E_ITEM_STREAM_EXPORT_ACT_START_EXPORTING";
            }
            break;
	case MS_XCON_TYPE_LOCAL_LIVE:
		switch (((ITEM_LOCAL_LIVE_ACTION)action_id))
		{
		    case E_ITEM_LOCAL_LIVE_ACT_INVALID:
			return "E_ITEM_LOCAL_LIVE_ACT_INVALID";
		    case E_ITEM_LOCAL_LIVE_ACT_SET_OUT_POINT:
			return "E_ITEM_LOCAL_LIVE_ACT_SET_OUT_POINT";
		    case E_ITEM_LOCAL_LIVE_ACT_SET_IN_POINT:
			return "E_ITEM_LOCAL_LIVE_ACT_SET_IN_POINT";
		    case E_ITEM_LOCAL_LIVE_ACT_RUN_LOCAL_LIVE:
			return "E_ITEM_LOCAL_LIVE_ACT_RUN_LOCAL_LIVE";
		    case E_ITEM_LOCAL_LIVE_ACT_FORCE_FLUSH_RESET:
			return "E_ITEM_LOCAL_LIVE_ACT_FORCE_FLUSH_RESET";
		}
		break;

	case MS_XCON_TYPE_PLAY_USER_CONTENT:
#ifdef MS_ENABLE_PLAY_FROM_NON_TS
	    switch (((ITEM_PLAY_USER_CONTENT_ACTION)action_id))
            {
		case E_ITEM_PLAY_USER_CONTENT_ACT_INVALID:
		    return "E_ITEM_PLAY_USER_CONTENT_ACT_INVALID";
		case E_ITEM_PLAY_USER_CONTENT_ACT_OPEN_CONTEXT:
		    return "E_ITEM_PLAY_USER_CONTENT_ACT_OPEN_CONTEXT";
		case E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_VIDEO:
		    return "E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_VIDEO";
		case E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_AUDIO:
		    return "E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_AUDIO";
		case E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_BUFFERING:
		    return "E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_BUFFERING";
		case E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_SUBTITLES:
		    return "E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_SUBTITLES";
		case E_ITEM_PLAY_USER_CONTENT_ACT_START_DECODING_VIDEO:
		    return "E_ITEM_PLAY_USER_CONTENT_ACT_START_DECODING_VIDEO";
		case E_ITEM_PLAY_USER_CONTENT_ACT_START_DECODING_AUDIO:
		    return "E_ITEM_PLAY_USER_CONTENT_ACT_START_DECODING_AUDIO";
		case E_ITEM_PLAY_USER_CONTENT_ACT_START_DECODING_SUBTITLES:
		    return "E_ITEM_PLAY_USER_CONTENT_ACT_START_DECODING_SUBTITLES";
		case E_ITEM_PLAY_USER_CONTENT_ACT_START_PLAY:
		    return "E_ITEM_PLAY_USER_CONTENT_ACT_START_PLAY";
		case E_ITEM_PLAY_USER_CONTENT_ACT_FLUSH_BUFFERS:
		    return "E_ITEM_PLAY_USER_CONTENT_ACT_FLUSH_BUFFERS";
		case E_ITEM_PLAY_USER_CONTENT_ACT_SET_SPEED:
		    return "E_ITEM_PLAY_USER_CONTENT_ACT_SET_SPEED";
		case E_ITEM_PLAY_USER_CONTENT_ACT_SET_POSITION:
		    return "E_ITEM_PLAY_USER_CONTENT_ACT_SET_POSITION";
		case E_ITEM_PLAY_USER_CONTENT_ACT_GET_SPEED:
		    return "E_ITEM_PLAY_USER_CONTENT_ACT_GET_SPEED";
		case E_ITEM_PLAY_USER_CONTENT_ACT_GET_POSITION:
		    return "E_ITEM_PLAY_USER_CONTENT_ACT_GET_POSITION";
		case E_ITEM_PLAY_USER_CONTENT_ACT_GET_DURATION:
		    return "E_ITEM_PLAY_USER_CONTENT_ACT_GET_DURATION";
		case E_ITEM_PLAY_USER_CONTENT_ACT_REPORT_STREAMS:
		    return "E_ITEM_PLAY_USER_CONTENT_ACT_REPORT_STREAMS";
		case E_ITEM_PLAY_USER_CONTENT_ACT_UPDATE_SELECTION:
		    return "E_ITEM_PLAY_USER_CONTENT_ACT_UPDATE_SELECTION";
            }
	    break;
#endif
	case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
#ifdef ENABLE_DTT
	    switch((ITEM_DTT_ACTION)action_id)
	    {
		case E_ITEM_DTT_ACT_INVALID:
		    return "E_ITEM_DTT_ACT_INVALID";
		case E_ITEM_DTT_ACT_PREAPRE:
		    return "E_ITEM_DTT_ACT_PREAPRE";
		case E_ITEM_DTT_ACT_MMAP_CHUNK_INPUT:
		    return "E_ITEM_DTT_ACT_MMAP_CHUNK_INPUT";
		case E_ITEM_DTT_ACT_RUN:
		    return "E_ITEM_DTT_ACT_RUN";
		case E_ITEM_DTT_ACT_FLUSH_BUFFERS:
		    return "E_ITEM_DTT_ACT_FLUSH_BUFFERS";
		case E_ITEM_DTT_ACT_PREPARE_AUDIO_DECODER:
		    return "E_ITEM_DTT_ACT_PREPARE_AUDIO_DECODER";
		case E_ITEM_DTT_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID:
		    return "E_ITEM_DTT_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID";
		case E_ITEM_DTT_ACT_PREPARE_VIDEO_DECODER:
		    return "E_ITEM_DTT_ACT_PREPARE_VIDEO_DECODER";
		case E_ITEM_DTT_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID:
		    return "E_ITEM_DTT_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID";
		case E_ITEM_DTT_ACT_START_DECODING_AUDIO:
		    return "E_ITEM_DTT_ACT_START_DECODING_AUDIO";
		case E_ITEM_DTT_ACT_START_DECODING_VIDEO:
		    return "E_ITEM_DTT_ACT_START_DECODING_VIDEO";
	    }
	    break;
#endif
	case MS_XCON_TYPE_SERVER_LIVE:
	case MS_XCON_TYPE_SERVER_PLAYBACK:
	    MS_ASSERT_ZERO("Not implemented");
	    return NULL;

	case MS_XCON_TYPE_INVALID:
	case MS_XCON_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid xcon type");
	    return NULL;
    }

    MS_ASSERT_ZERO("Did not find action id");
    XDEBUG_ERR1_2("xcon_type=%d, action_id=%d", xcon_type, action_id);
    return NULL;
}


/*---------------------------------------------------------------------------*/
const char* ITEM::ItemXconStatesToString(
    _in_ MS_XCON_TYPE xcon_type,
    _in_ uint32_t     states_bit_map)
/*!<
  \Description: Returns a string representing the given state bit map for the
  given xcon type
  \Parameters:
  \- p_action_list - Pointer to the action list to convert to string
  \Returns: a string representing the given state bit map for the given
  xcon type
  \*---------------------------------------------------------------------------*/

{
    uint32_t i;
    uint32_t bit = 0x00000001;
    unsigned length = 0;
    const char *p_str;
    static char buffer[3200];
    unsigned str_len;

    /*
       done by returning pointer to global buffer
       Since this code is not reentrant this is not a problem.
       This code is for debug only.
    */
    memset(buffer, 0, sizeof(buffer));

    for (i=0 ; i<NUM_BITS(uint32_t) ; ++i)
    {
	if (states_bit_map & bit)
	{
	    p_str = ItemXconStateToString(xcon_type, bit);
	    if (p_str)
	    {
		str_len = strlen(p_str);
		memcpy(buffer+length, p_str, str_len);
		length += strlen(p_str);
		buffer[length] = ',';
		++length;
		buffer[length] = ' ';
		++length;
	    }
	}
	bit <<= 1;
    }
    if(length > 2)
    {
	buffer[length-2] = '\0'; /* remove the last ", " */
    }
    return buffer;
}


/*---------------------------------------------------------------------------*/
const char* ITEM::ItemXconStateToString(
    _in_ MS_XCON_TYPE xcon_type,
    _in_ uint32_t     state_id)
/*!<
  \Description: Returns a string representing the given state id for the given
  xcon type
  \Parameters:
  \- xcon_type - Xcont type for which the given action ID relates
  \- state_id - the ID of the state to convert to string
  \Returns: a string representing the given state id for the given xcon type
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ItemXconStateToString");

    switch (xcon_type)
    {
	case MS_XCON_TYPE_LOCAL_PLAYBACK:
	    switch (((ITEM_LOCAL_PLAYBACK_STATE)state_id))
	    {
		case E_ITEM_LOCAL_PB_STATE_INVALID:
		    return "E_ITEM_LOCAL_PB_STATE_INVALID";
		case E_ITEM_LOCAL_PB_STATE_MDI_OPENED:
		    return "E_ITEM_LOCAL_PB_STATE_MDI_OPENED";
		case E_ITEM_LOCAL_PB_STATE_CREATED:
		    return "E_ITEM_LOCAL_PB_STATE_CREATED";
		case E_ITEM_LOCAL_PB_STATE_READY_TO_PLAY:
		    return "E_ITEM_LOCAL_PB_STATE_READY_TO_PLAY";
		case E_ITEM_LOCAL_PB_STATE_VIDEO_DECODER_PREPARED:
			return "E_ITEM_LOCAL_PB_STATE_VIDEO_DECODER_PREPARED";
		case E_ITEM_LOCAL_PB_STATE_VIDEO_PREPARED:
		    return "E_ITEM_LOCAL_PB_STATE_VIDEO_PREPARED";
		case E_ITEM_LOCAL_PB_STATE_AUDIO_DECODER_PREPARED:
			return "E_ITEM_LOCAL_PB_STATE_AUDIO_DECODER_PREPARED";
		case E_ITEM_LOCAL_PB_STATE_AUDIO_PREPARED:
		    return "E_ITEM_LOCAL_PB_STATE_AUDIO_PREPARED";
		case E_ITEM_LOCAL_PB_STATE_BUFFERING:
		    return "E_ITEM_LOCAL_PB_STATE_BUFFERING";
		case E_ITEM_LOCAL_PB_STATE_PLAYING:
		    return "E_ITEM_LOCAL_PB_STATE_PLAYING";
		case E_ITEM_LOCAL_PB_STATE_DECODING_VIDEO:
		    return "E_ITEM_LOCAL_PB_STATE_DECODING_VIDEO";
		case E_ITEM_LOCAL_PB_STATE_DECODING_AUDIO:
		    return "E_ITEM_LOCAL_PB_STATE_DECODING_AUDIO";
		case E_ITEM_LOCAL_PB_STATE_CHUNK_INPUT_MMAPED:
		    return "E_ITEM_LOCAL_PB_STATE_CHUNK_INPUT_MMAPED";
		case E_ITEM_LOCAL_PB_STATE_DRM_PREPARED:
		    return "E_ITEM_LOCAL_PB_STATE_DRM_PREPARED";
		case E_ITEM_LOCAL_PB_STATE_ERROR:
		    return "E_ITEM_LOCAL_PB_STATE_ERROR";
	    }
	    break;
 	case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	    switch (((ITEM_LOCAL_BDL_RECORD_STATE)state_id))
	    {
		case E_ITEM_LOCAL_BDL_REC_STATE_INVALID:
		    return "E_ITEM_LOCAL_BDL_REC_STATE_INVALID";
		case E_ITEM_LOCAL_BDL_REC_STATE_CREATED:
		    return "E_ITEM_LOCAL_BDL_REC_STATE_CREATED";
		case E_ITEM_LOCAL_BDL_REC_STATE_READY_TO_RECORD:
		    return "E_ITEM_LOCAL_BDL_REC_STATE_READY_TO_RECORD";
		case E_ITEM_LOCAL_BDL_REC_STATE_RECORDING:
		    return "E_ITEM_LOCAL_BDL_REC_STATE_RECORDING";
		case E_ITEM_LOCAL_BDL_REC_STATE_ERROR:
		    return "E_ITEM_LOCAL_BDL_REC_STATE_ERROR";
	    }
	    break;
	case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
	    switch (((ITEM_PLAYBACK_TO_NETWORK_STATE)state_id))
	    {
		case E_ITEM_PB_TO_NET_STATE_INVALID:
		    return "E_ITEM_PB_TO_NET_STATE_INVALID";
		case E_ITEM_PB_TO_NET_STATE_MDI_OPENED:
		    return "E_ITEM_PB_TO_NET_STATE_MDI_OPENED";
		case E_ITEM_PB_TO_NET_STATE_DRM_PREPARED:
		    return "E_ITEM_PB_TO_NET_STATE_DRM_PREPARED";
		case E_ITEM_PB_TO_NET_STATE_CREATED:
		    return "E_ITEM_PB_TO_NET_STATE_CREATED";
		case E_ITEM_PB_TO_NET_STATE_BUFFERING:
		    return "E_ITEM_PB_TO_NET_STATE_BUFFERING";
		case E_ITEM_PB_TO_NET_STATE_SOCKET_PRIORITY_SET:
		    return "E_ITEM_PB_TO_NET_STATE_SOCKET_PRIORITY_SET";
		case E_ITEM_PB_TO_NET_STATE_PLAYING:
		    return "E_ITEM_PB_TO_NET_STATE_PLAYING";
		case E_ITEM_PB_TO_NET_STATE_ERROR:
		    return "E_ITEM_PB_TO_NET_STATE_ERROR";
	    }
	    break;
	case MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK:
	    switch (((ITEM_PLAYBACK_CA_TO_NET_STATE)state_id))
	    {
		case E_ITEM_PB_CA_TO_NET_STATE_INVALID:
		    return "E_ITEM_PB_TO_NET_STATE_INVALID";
		case E_ITEM_PB_CA_TO_NET_STATE_CREATED:
		    return "E_ITEM_PB_CA_TO_NET_STATE_CREATED";
		case E_ITEM_PB_CA_TO_NET_STATE_MDI_OPENED:
		    return "E_ITEM_PB_CA_TO_NET_STATE_MDI_OPENED";
		case E_ITEM_PB_CA_TO_NET_STATE_CONFIGURED_DMXIN:
		    return "E_ITEM_PB_CA_TO_NET_STATE_CONFIGURED_DMXIN";
		case E_ITEM_PB_CA_TO_NET_STATE_CONFIGURED_DMXOUT:
		    return "E_ITEM_PB_CA_TO_NET_STATE_CONFIGURED_DMXOUT";
		case E_ITEM_PB_CA_TO_NET_STATE_READY_TO_BUFFER:
		    return "E_ITEM_PB_CA_TO_NET_STATE_READY_TO_BUFFER";
		case E_ITEM_PB_CA_TO_NET_STATE_BUFFERING:
		    return "E_ITEM_PB_CA_TO_NET_STATE_BUFFERING";
		case E_ITEM_PB_CA_TO_NET_STATE_DRM_PREPARED:
		    return "E_ITEM_PB_CA_TO_NET_STATE_DRM_PREPARED";
		case E_ITEM_PB_CA_TO_NET_STATE_READY_TO_PLAY:
		    return "E_ITEM_PB_CA_TO_NET_STATE_READY_TO_PLAY";
		case E_ITEM_PB_CA_TO_NET_STATE_PLAYING:
		    return "E_ITEM_PB_CA_TO_NET_STATE_PLAYING";
		case E_ITEM_PB_CA_TO_NET_STATE_SOCKET_PRIORITY_SET:
		    return "E_ITEM_PB_CA_TO_NET_STATE_SOCKET_PRIORITY_SET";
		case E_ITEM_PB_CA_TO_NET_STATE_ERROR:
		    return "E_ITEM_PB_CA_TO_NET_STATE_ERROR";
	    }
	    break;
	case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
	    switch (((ITEM_TRANSCODE_PB_TO_NET_STATE)state_id))
	    {
		case E_ITEM_TRANSCODE_PB_TO_NET_STATE_INVALID:
		    return "E_ITEM_TRANSCODE_PB_TO_NET_STATE_INVALID";
		case E_ITEM_TRANSCODE_PB_TO_NET_STATE_MDI_OPENED:
		    return "E_ITEM_TRANSCODE_PB_TO_NET_STATE_MDI_OPENED";
		case E_ITEM_TRANSCODE_PB_TO_NET_STATE_DRM_PREPARED:
		    return "E_ITEM_TRANSCODE_PB_TO_NET_STATE_DRM_PREPARED";
		case E_ITEM_TRANSCODE_PB_TO_NET_STATE_CREATED:
		    return "E_ITEM_TRANSCODE_PB_TO_NET_STATE_CREATED";
		case E_ITEM_TRANSCODE_PB_TO_NET_STATE_BUFFERING:
		    return "E_ITEM_TRANSCODE_PB_TO_NET_STATE_BUFFERING";
		case E_ITEM_TRANSCODE_PB_TO_NET_STATE_READY_TO_BUFFER:
		    return "E_ITEM_TRANSCODE_PB_TO_NET_STATE_READY_TO_BUFFER";
		case E_ITEM_TRANSCODE_PB_TO_NET_STATE_READY_TO_TRANSCODE:
		    return "E_ITEM_TRANSCODE_PB_TO_NET_STATE_READY_TO_TRANSCODE";
		case E_ITEM_TRANSCODE_PB_TO_NET_STATE_TRANSCODING:
			return "E_ITEM_TRANSCODE_PB_TO_NET_STATE_TRANSCODING";
		case E_ITEM_TRANSCODE_PB_TO_NET_STATE_CHUNK_INPUT_MMAPED:
		    return "E_ITEM_TRANSCODE_PB_TO_NET_STATE_CHUNK_INPUT_MMAPED";
		case E_ITEM_TRANSCODE_PB_TO_NET_STATE_PLAYING:
		    return "E_ITEM_TRANSCODE_PB_TO_NET_STATE_PLAYING";
		case E_ITEM_TRANSCODE_PB_TO_NET_STATE_VIDEO_DECODER_PREPARED:
			return "E_ITEM_TRANSCODE_PB_TO_NET_STATE_VIDEO_DECODER_PREPARED";
		case E_ITEM_TRANSCODE_PB_TO_NET_STATE_VIDEO_PREPARED:
			return "E_ITEM_TRANSCODE_PB_TO_NET_STATE_VIDEO_PREPARED";
		case E_ITEM_TRANSCODE_PB_TO_NET_STATE_DECODING_VIDEO:
			return "E_ITEM_TRANSCODE_PB_TO_NET_STATE_DECODING_VIDEO";
		case E_ITEM_TRANSCODE_PB_TO_NET_STATE_AUDIO_DECODER_PREPARED:
			return "E_ITEM_TRANSCODE_PB_TO_NET_STATE_AUDIO_DECODER_PREPARED";
		case E_ITEM_TRANSCODE_PB_TO_NET_STATE_AUDIO_PREPARED:
			return "E_ITEM_TRANSCODE_PB_TO_NET_STATE_AUDIO_PREPARED";
		case E_ITEM_TRANSCODE_PB_TO_NET_STATE_DECODING_AUDIO:
			return "E_ITEM_TRANSCODE_PB_TO_NET_STATE_DECODING_AUDIO";

		case E_ITEM_TRANSCODE_PB_TO_NET_STATE_ERROR:
		    return "E_ITEM_TRANSCODE_PB_TO_NET_STATE_ERROR";
	    }
	    break;
	case MS_XCON_TYPE_CLIENT_IMPORT:
	    switch (((ITEM_CLIENT_IMPORT_STATE)state_id))
	    {
		case E_ITEM_CLIENT_IMPORT_STATE_INVALID:
		    return "E_ITEM_CLIENT_IMPORT_STATE_INVALID";
		case E_ITEM_CLIENT_IMPORT_STATE_MDI_OPENED:
		    return "E_ITEM_CLIENT_IMPORT_STATE_MDI_OPENED";
		case E_ITEM_CLIENT_IMPORT_STATE_CREATED:
		    return "E_ITEM_CLIENT_IMPORT_STATE_CREATED";
		case E_ITEM_CLIENT_IMPORT_STATE_READY_TO_PLAY:
		    return "E_ITEM_CLIENT_IMPORT_STATE_READY_TO_PLAY";
		case E_ITEM_CLIENT_IMPORT_STATE_VIDEO_DECODER_PREPARED:
			return "E_ITEM_CLIENT_IMPORT_STATE_VIDEO_DECODER_PREPARED";
		case E_ITEM_CLIENT_IMPORT_STATE_VIDEO_PREPARED:
		    return "E_ITEM_CLIENT_IMPORT_STATE_VIDEO_PREPARED";
		case E_ITEM_CLIENT_IMPORT_STATE_AUDIO_DECODER_PREPARED:
			return "E_ITEM_CLIENT_IMPORT_STATE_AUDIO_DECODER_PREPARED";
		case E_ITEM_CLIENT_IMPORT_STATE_AUDIO_PREPARED:
		    return "E_ITEM_CLIENT_IMPORT_STATE_AUDIO_PREPARED";
		case E_ITEM_CLIENT_IMPORT_STATE_BUFFERING:
		    return "E_ITEM_CLIENT_IMPORT_STATE_BUFFERING";
		case E_ITEM_CLIENT_IMPORT_STATE_PLAYING:
		    return "E_ITEM_CLIENT_IMPORT_STATE_PLAYING";
		case E_ITEM_CLIENT_IMPORT_STATE_DECODING_VIDEO:
		    return "E_ITEM_CLIENT_IMPORT_STATE_DECODING_VIDEO";
		case E_ITEM_CLIENT_IMPORT_STATE_DECODING_AUDIO:
		    return "E_ITEM_CLIENT_IMPORT_STATE_DECODING_AUDIO";
		case E_ITEM_CLIENT_IMPORT_STATE_CHUNK_INPUT_MMAPED:
		    return "E_ITEM_CLIENT_IMPORT_STATE_CHUNK_INPUT_MMAPED";
		case E_ITEM_CLIENT_IMPORT_STATE_ERROR:
		    return "E_ITEM_CLIENT_IMPORT_STATE_ERROR";
	    }
	    break;
 	case MS_XCON_TYPE_LOCAL_RECORD:
	    switch (((ITEM_LOCAL_RECORD_STATE)state_id))
	    {
		case E_ITEM_LOCAL_REC_STATE_INVALID:
		    return "E_ITEM_LOCAL_REC_STATE_INVALID";
		case E_ITEM_LOCAL_REC_STATE_CREATED:
		    return "E_ITEM_LOCAL_REC_STATE_CREATED";
		case E_ITEM_LOCAL_REC_STATE_DRM_PREPARED:
		    return "E_ITEM_LOCAL_REC_STATE_DRM_PREPARED";
		case E_ITEM_LOCAL_REC_STATE_READY_TO_RECORD:
		    return "E_ITEM_LOCAL_REC_STATE_READY_TO_RECORD";
		case E_ITEM_LOCAL_REC_STATE_RECORDING:
		    return "E_ITEM_LOCAL_REC_STATE_RECORDING";
		case E_ITEM_LOCAL_REC_STATE_ERROR:
		    return "E_ITEM_LOCAL_REC_STATE_ERROR";
	    }
	    break;
	case MS_XCON_TYPE_CLIENT_VOD:
	    switch (((ITEM_CLIENT_VOD_STATE)state_id))
	    {
		case E_ITEM_CLIENT_VOD_STATE_INVALID:
		    return "E_ITEM_CLIENT_VOD_STATE_INVALID";
		case E_ITEM_CLIENT_VOD_STATE_CREATED:
		    return "E_ITEM_CLIENT_VOD_STATE_CREATED";
		case E_ITEM_CLIENT_VOD_STATE_DEVS_PREPARED:
		    return "E_ITEM_CLIENT_VOD_STATE_DEVS_PREPARED";
		case E_ITEM_CLIENT_VOD_STATE_BUFFERING:
		    return "E_ITEM_CLIENT_VOD_STATE_BUFFERING";
		case E_ITEM_CLIENT_VOD_STATE_STREAMING:
		    return "E_ITEM_CLIENT_VOD_STATE_STREAMING";
		case E_ITEM_CLIENT_VOD_STATE_VIDEO_PREPARED:
		    return "E_ITEM_CLIENT_VOD_STATE_VIDEO_PREPARED";
		case E_ITEM_CLIENT_VOD_STATE_AUDIO_PREPARED:
		    return "E_ITEM_CLIENT_VOD_STATE_AUDIO_PREPARED";
		case E_ITEM_CLIENT_VOD_STATE_DECODING_VIDEO:
		    return "E_ITEM_CLIENT_VOD_STATE_DECODING_VIDEO";
		case E_ITEM_CLIENT_VOD_STATE_DECODING_AUDIO:
		    return "E_ITEM_CLIENT_VOD_STATE_DECODING_AUDIO";
		case E_ITEM_CLIENT_VOD_STATE_ERROR:
		    return "E_ITEM_CLIENT_VOD_STATE_ERROR";
	    }
	    break;
	case MS_XCON_TYPE_DISK_COPY:
	    switch (((ITEM_DISK_COPY_STATE)state_id))
	    {
		case E_ITEM_DISK_COPY_STATE_INVALID:
		    return "E_ITEM_DISK_COPY_STATE_INVALID";
		case E_ITEM_DISK_COPY_STATE_CREATED:
		    return "E_ITEM_DISK_COPY_STATE_CREATED";
		case E_ITEM_DISK_COPY_STATE_READY_TO_COPY:
		    return "E_ITEM_DISK_COPY_STATE_READY_TO_COPY";
		case E_ITEM_DISK_COPY_STATE_COPYING:
		    return "E_ITEM_DISK_COPY_STATE_COPYING";
		case E_ITEM_DISK_COPY_STATE_ERROR:
		    return "E_ITEM_DISK_COPY_STATE_ERROR";
	    }
	    break;
	case MS_XCON_TYPE_FILE_TRANSFER:
	    switch (((ITEM_FILE_TRANSFER_STATE)state_id))
	    {
		case E_ITEM_FILE_TRANSFER_STATE_INVALID:
		    return "E_ITEM_FILE_TRANSFER_STATE_INVALID";
		case E_ITEM_FILE_TRANSFER_STATE_CREATED:
		    return "E_ITEM_FILE_TRANSFER_STATE_CREATED";
		case E_ITEM_FILE_TRANSFER_STATE_READY_TO_COPY:
		    return "E_ITEM_FILE_TRANSFER_STATE_READY_TO_COPY";
		case E_ITEM_FILE_TRANSFER_STATE_COPYING:
		    return "E_ITEM_FILE_TRANSFER_STATE_COPYING";
		case E_ITEM_FILE_TRANSFER_STATE_ERROR:
		    return "E_ITEM_FILE_TRANSFER_STATE_ERROR";
	    }
	    break;
	case MS_XCON_TYPE_STREAM_FROM_NETWORK:
 	case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	    switch (((ITEM_STREAM_FROM_NETWORK_STATE)state_id))
	    {
		case E_ITEM_STREAM_FROM_NET_STATE_INVALID:
		    return "E_ITEM_STREAM_FROM_NET_STATE_INVALID";
		case E_ITEM_STREAM_FROM_NET_STATE_CREATED:
		    return "E_ITEM_STREAM_FROM_NET_STATE_CREATED";
		case E_ITEM_STREAM_FROM_NET_STATE_READY_TO_PLAY:
		    return "E_ITEM_STREAM_FROM_NET_STATE_READY_TO_PLAY";
		case E_ITEM_STREAM_FROM_NET_STATE_DRM_PREPARED:
		    return "E_ITEM_STREAM_FROM_NET_STATE_DRM_PREPARED";
		case E_ITEM_STREAM_FROM_NET_STATE_CHUNK_INPUT_MMAPED:
		    return "E_ITEM_STREAM_FROM_NET_STATE_CHUNK_INPUT_MMAPED";
		case E_ITEM_STREAM_FROM_NET_STATE_VIDEO_DECODER_PREPARED:
		    return "E_ITEM_STREAM_FROM_NET_STATE_VIDEO_DECODER_PREPARED";
		case E_ITEM_STREAM_FROM_NET_STATE_VIDEO_PREPARED:
		    return "E_ITEM_STREAM_FROM_NET_STATE_VIDEO_PREPARED";
		case E_ITEM_STREAM_FROM_NET_STATE_AUDIO_DECODER_PREPARED:
		    return "E_ITEM_STREAM_FROM_NET_STATE_AUDIO_DECODER_PREPARED";
		case E_ITEM_STREAM_FROM_NET_STATE_AUDIO_PREPARED:
		    return "E_ITEM_STREAM_FROM_NET_STATE_AUDIO_PREPARED";
		case E_ITEM_STREAM_FROM_NET_STATE_SOCKET_PRIORITY_SET:
		    return "E_ITEM_STREAM_FROM_NET_STATE_SOCKET_PRIORITY_SET";
		case E_ITEM_STREAM_FROM_NET_STATE_BUFFERING:
		    return "E_ITEM_STREAM_FROM_NET_STATE_BUFFERING";
		case E_ITEM_STREAM_FROM_NET_STATE_PLAYING:
		    return "E_ITEM_STREAM_FROM_NET_STATE_PLAYING";
		case E_ITEM_STREAM_FROM_NET_STATE_DECODING_VIDEO:
		    return "E_ITEM_STREAM_FROM_NET_STATE_DECODING_VIDEO";
		case E_ITEM_STREAM_FROM_NET_STATE_DECODING_AUDIO:
		    return "E_ITEM_STREAM_FROM_NET_STATE_DECODING_AUDIO";
		case E_ITEM_STREAM_FROM_NET_STATE_ERROR:
		    return "E_ITEM_STREAM_FROM_NET_STATE_ERROR";
	    }
	    break;

	case MS_XCON_TYPE_UDP_CLIENT:
	case MS_XCON_TYPE_UDP_TO_DEMUX:
	case MS_XCON_TYPE_IP_CLIENT_VOD:
	case MS_XCON_TYPE_IPTV_LIVE:
	    switch (((ITEM_UDP_CLIENT_STATE)state_id))
	    {
		case E_ITEM_UDP_CLIENT_STATE_INVALID:
		    return "E_ITEM_UDP_CLIENT_STATE_INVALID";
		case E_ITEM_UDP_CLIENT_STATE_CREATED:
		    return "E_ITEM_UDP_CLIENT_STATE_CREATED";
		case E_ITEM_UDP_CLIENT_STATE_READY_TO_STREAM:
		    return "E_ITEM_UDP_CLIENT_STATE_READY_TO_PLAY";
		case E_ITEM_UDP_CLIENT_STATE_CHUNK_INPUT_MMAPED:
		    return "E_ITEM_UDP_CLIENT_STATE_CHUNK_INPUT_MMAPED";
		case E_ITEM_UDP_CLIENT_STATE_CLOCK_SYNC_CONFIGURED:
		    return "E_ITEM_UDP_CLIENT_CLOCK_SYNC_CONFIGURED";
		case E_ITEM_UDP_CLIENT_STATE_VIDEO_PREPARED:
		    return "E_ITEM_UDP_CLIENT_STATE_VIDEO_PREPARED";
		case E_ITEM_UDP_CLIENT_STATE_VIDEO_DECODER_PREPARED:
		    return "E_ITEM_UDP_CLIENT_STATE_VIDEO_DECODER_PREPARED";
		case E_ITEM_UDP_CLIENT_STATE_AUDIO_DECODER_PREPARED:
		    return "E_ITEM_UDP_CLIENT_STATE_AUDIO_DECODER_PREPARED";
		case E_ITEM_UDP_CLIENT_STATE_AUDIO_PREPARED:
		    return "E_ITEM_UDP_CLIENT_STATE_AUDIO_PREPARED";
		case E_ITEM_UDP_CLIENT_STATE_BUFFERING:
		    return "E_ITEM_UDP_CLIENT_STATE_BUFFERING";
		case E_ITEM_UDP_CLIENT_STATE_STREAMING:
		    return "E_ITEM_UDP_CLIENT_STATE_STREAMING";
		case E_ITEM_UDP_CLIENT_STATE_DECODING_VIDEO:
		    return "E_ITEM_UDP_CLIENT_STATE_DECODING_VIDEO";
		case E_ITEM_UDP_CLIENT_STATE_DECODING_AUDIO:
		    return "E_ITEM_UDP_CLIENT_STATE_DECODING_AUDIO";
		case E_ITEM_UDP_CLIENT_STATE_PREPARE_DONE:
		    return "E_ITEM_UDP_CLIENT_STATE_PREPARE_DONE";
		case E_ITEM_UDP_CLIENT_STATE_ERROR:
		    return "E_ITEM_UDP_CLIENT_STATE_ERROR";
	    }
	    break;

	case MS_XCON_TYPE_IPTV_RECORD:
            switch (((ITEM_IPTV_RECORD_STATE)state_id))
            {
		case E_ITEM_IPTV_REC_STATE_INVALID:
		    return "E_ITEM_IPTV_REC_STATE_INVALID";
		case E_ITEM_IPTV_REC_STATE_CREATED:
		    return "E_ITEM_IPTV_REC_STATE_CREATED";
		case E_ITEM_IPTV_REC_STATE_READY_TO_STREAM:
		    return "E_ITEM_IPTV_REC_STATE_READY_TO_STREAM";
		case E_ITEM_IPTV_REC_STATE_CHUNK_INPUT_MMAPED:
		    return "E_ITEM_IPTV_REC_STATE_CHUNK_INPUT_MMAPED";
		case E_ITEM_IPTV_REC_STATE_BUFFERING:
		    return "E_ITEM_IPTV_REC_STATE_BUFFERING";
		case E_ITEM_IPTV_REC_STATE_STREAMING:
		    return "E_ITEM_IPTV_REC_STATE_STREAMING";
		case E_ITEM_IPTV_REC_STATE_DRM_PREPARED:
		    return "E_ITEM_IPTV_REC_STATE_DRM_PREPARED";
		case E_ITEM_IPTV_REC_STATE_READY_TO_RECORD:
		    return "E_ITEM_IPTV_REC_STATE_READY_TO_RECORD";
		case E_ITEM_IPTV_REC_STATE_RECORDING:
		    return "E_ITEM_IPTV_REC_STATE_RECORDING";
		case E_ITEM_IPTV_REC_STATE_ERROR:
		    return "E_ITEM_IPTV_REC_STATE_ERROR";
	    }
            break;

	case MS_XCON_TYPE_LIVE_TO_NET:
	    switch (((ITEM_LIVE_TO_NET_STATE)state_id))
	    {
		case E_ITEM_LIVE_TO_NET_STATE_INVALID:
		    return "E_ITEM_LIVE_TO_NET_STATE_INVALID";
		case E_ITEM_LIVE_TO_NET_STATE_CREATED:
		    return "E_ITEM_LIVE_TO_NET_STATE_CREATED";
		case E_ITEM_LIVE_TO_NET_STATE_DRM_PREPARED:
		    return "E_ITEM_LIVE_TO_NET_STATE_DRM_PREPARED";
		case E_ITEM_LIVE_TO_NET_STATE_READY_TO_PLAY:
		    return "E_ITEM_LIVE_TO_NET_STATE_READY_TO_PLAY";
		case E_ITEM_LIVE_TO_NET_STATE_SOCKET_PRIORITY_SET:
		    return "E_ITEM_LIVE_TO_NET_STATE_SOCKET_PRIORITY_SET";
		case E_ITEM_LIVE_TO_NET_STATE_PLAYING:
		    return "E_ITEM_LIVE_TO_NET_STATE_PLAYING";
		case E_ITEM_LIVE_TO_NET_STATE_ERROR:
		    return "E_ITEM_LIVE_TO_NET_STATE_ERROR";
	    }
	    break;
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
	    switch (((ITEM_ADAPTIVE_BITRATE_LIVE_STATE)state_id))
	    {
		case E_ITEM_ABR_LIVE_STATE_INVALID:
		    return"E_ITEM_ABR_LIVE_STATE_INVALID";
		case E_ITEM_ABR_LIVE_STATE_CREATED:
		    return"E_ITEM_ABR_LIVE_STATE_CREATED";
		case E_ITEM_ABR_LIVE_STATE_READY_TO_PLAY:
		    return"E_ITEM_ABR_LIVE_STATE_READY_TO_PLAY";
		case E_ITEM_ABR_LIVE_STATE_VIDEO_PREPARED:
		    return"E_ITEM_ABR_LIVE_STATE_VIDEO_PREPARED";
		case E_ITEM_ABR_LIVE_STATE_AUDIO_PREPARED:
		    return"E_ITEM_ABR_LIVE_STATE_AUDIO_PREPARED";
		case E_ITEM_ABR_LIVE_STATE_VIDEO_DECODER_PREPARED:
		    return"E_ITEM_ABR_LIVE_STATE_VIDEO_DECODER_PREPARED";
		case E_ITEM_ABR_LIVE_STATE_AUDIO_DECODER_PREPARED:
		    return"E_ITEM_ABR_LIVE_STATE_AUDIO_DECODER_PREPARED";
		case E_ITEM_ABR_LIVE_STATE_BUFFERING:
		    return"E_ITEM_ABR_LIVE_STATE_BUFFERING";
		case E_ITEM_ABR_LIVE_STATE_PLAYING:
		    return"E_ITEM_ABR_LIVE_STATE_PLAYING";
		case E_ITEM_ABR_LIVE_STATE_DECODING_VIDEO:
		    return"E_ITEM_ABR_LIVE_STATE_DECODING_VIDEO";
		case E_ITEM_ABR_LIVE_STATE_DECODING_AUDIO:
		    return"E_ITEM_ABR_LIVE_STATE_DECODING_AUDIO";
		case E_ITEM_ABR_LIVE_STATE_CHUNK_INPUT_PREPARED:
		    return"E_ITEM_ABR_LIVE_STATE_CHUNK_INPUT_PREPARED";
		case E_ITEM_ABR_LIVE_STATE_DRM_WORKING:
		    return "E_ITEM_ABR_LIVE_STATE_DRM_WORKING";
		case E_ITEM_ABR_LIVE_STATE_ERROR:
		    return"E_ITEM_ABR_LIVE_STATE_ERROR";
	    }
	    break;

	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	    switch (((ITEM_SMOOTH_STREAMING_VOD_STATE)state_id))
	    {
		case E_ITEM_SMOOTH_STREAMING_VOD_STATE_INVALID:
		    return "E_ITEM_SMOOTH_STREAMING_VOD_STATE_INVALID";
		case E_ITEM_SMOOTH_STREAMING_VOD_STATE_CREATED:
		    return "E_ITEM_SMOOTH_STREAMING_VOD_STATE_CREATED";
		case E_ITEM_SMOOTH_STREAMING_VOD_STATE_VIDEO_DECODER_PREPARED:
		    return "E_ITEM_SMOOTH_STREAMING_VOD_STATE_VIDEO_DECODER_PREPARED";
		case E_ITEM_SMOOTH_STREAMING_VOD_STATE_AUDIO_DECODER_PREPARED:
		    return "E_ITEM_SMOOTH_STREAMING_VOD_STATE_AUDIO_DECODER_PREPARED";
		case E_ITEM_SMOOTH_STREAMING_VOD_STATE_SUBTITLES_PREPARED:
		    return "E_ITEM_SMOOTH_STREAMING_VOD_STATE_SUBTITLES_PREPARED";
		case E_ITEM_SMOOTH_STREAMING_VOD_STATE_BUFFERING:
		    return "E_ITEM_SMOOTH_STREAMING_VOD_STATE_BUFFERING";
		case E_ITEM_SMOOTH_STREAMING_VOD_STATE_PLAYING:
		    return "E_ITEM_SMOOTH_STREAMING_VOD_STATE_PLAYING";
		case E_ITEM_SMOOTH_STREAMING_VOD_STATE_DRM_WORKING:
		    return "E_ITEM_SMOOTH_STREAMING_VOD_STATE_DRM_WORKING";
	    }
	    break;
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	    switch (((ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_STATE)state_id))
	    {
		case E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_STATE_INVALID:
		    return "E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_STATE_INVALID";
		case E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_STATE_CREATED:
		    return "E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_STATE_CREATED";
		case E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_STATE_PREPARED:
		    return "E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_STATE_PREPARED";
		case E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_STATE_PLAYING:
		    return "E_ITEM_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD_STATE_PLAYING";
	    }
	    break;

        case MS_XCON_TYPE_SERVER_EXPORT:
            switch (((ITEM_STREAM_EXPORT_STATE)state_id))
            {
                case E_ITEM_STREAM_EXPORT_STATE_INVALID:
                    return "E_ITEM_STREAM_EXPORT_STATE_INVALID";
                case E_ITEM_STREAM_EXPORT_STATE_CREATED:
                    return "E_ITEM_STREAM_EXPORT_STATE_CREATED";
                case E_ITEM_STREAM_EXPORT_STATE_READY_TO_EXPORT:
                    return "E_ITEM_STREAM_EXPORT_STATE_READY_TO_EXPORT";
                case E_ITEM_STREAM_EXPORT_STATE_EXPORTING:
                    return "E_ITEM_STREAM_EXPORT_STATE_EXPORTING";
                case E_ITEM_STREAM_EXPORT_STATE_ERROR:
                    return "E_ITEM_STREAM_EXPORT_STATE_ERROR";
            }
            break;
		case MS_XCON_TYPE_LOCAL_LIVE:
			switch(((ITEM_LOCAL_LIVE_STATE)state_id))
			{
			case E_ITEM_LOCAL_LIVE_STATE_INVALID:
				return "E_ITEM_LOCAL_LIVE_STATE_INVALID";
			case E_ITEM_LOCAL_LIVE_STATE_CREATED:
				return "E_ITEM_LOCAL_LIVE_STATE_CREATED";
			case E_ITEM_LOCAL_LIVE_STATE_PLAYING:
				return "E_ITEM_LOCAL_LIVE_STATE_PLAYING";
			case E_ITEM_LOCAL_LIVE_STATE_ERROR:
				return "E_ITEM_LOCAL_LIVE_STATE_ERROR";
			}
			break;
	case MS_XCON_TYPE_PLAY_USER_CONTENT:
#ifdef MS_ENABLE_PLAY_FROM_NON_TS
	    switch (((ITEM_USER_CONTENT_PB_STATE)state_id))
	    {
		case E_ITEM_USER_CONTENT_PB_STATE_INVALID:
		    return "E_ITEM_USER_CONTENT_PB_STATE_INVALID";
		case E_ITEM_USER_CONTENT_PB_STATE_CREATED:
		    return "E_ITEM_USER_CONTENT_PB_STATE_CREATED";
		case E_ITEM_USER_CONTENT_PB_STATE_CONTEXT_OPEN:
		    return "E_ITEM_USER_CONTENT_PB_STATE_CONTEXT_OPEN";
		case E_ITEM_USER_CONTENT_PB_STATE_VIDEO_PREPARED:
		    return "E_ITEM_USER_CONTENT_PB_STATE_VIDEO_PREPARED";
		case E_ITEM_USER_CONTENT_PB_STATE_AUDIO_PREPARED:
		    return "E_ITEM_USER_CONTENT_PB_STATE_AUDIO_PREPARED";
		case E_ITEM_USER_CONTENT_PB_STATE_SUBTITLES_PREPARED:
		    return "E_ITEM_USER_CONTENT_PB_STATE_SUBTITLES_PREPARED";
		case E_ITEM_USER_CONTENT_PB_STATE_BUFFERING_PREPARED:
		    return "E_ITEM_USER_CONTENT_PB_STATE_BUFFERING_PREPARED";
		case E_ITEM_USER_CONTENT_PB_STATE_PLAYING:
		    return "E_ITEM_USER_CONTENT_PB_STATE_PLAYING";
		case E_ITEM_USER_CONTENT_PB_STATE_DECODING_VIDEO:
		    return "E_ITEM_USER_CONTENT_PB_STATE_DECODING_VIDEO";
		case E_ITEM_USER_CONTENT_PB_STATE_DECODING_AUDIO:
		    return "E_ITEM_USER_CONTENT_PB_STATE_DECODING_AUDIO";
		case E_ITEM_USER_CONTENT_PB_STATE_DECODING_SUBTITLES:
		    return "E_ITEM_USER_CONTENT_PB_STATE_DECODING_SUBTITLES";
		case E_ITEM_USER_CONTENT_PB_STATE_DECODER_QUERIED:
		    return "E_ITEM_USER_CONTENT_PB_STATE_DECODER_QUERIED";
		case E_ITEM_USER_CONTENT_PB_STATE_ERROR:
		    return "E_ITEM_USER_CONTENT_PB_STATE_ERROR";
	    }
	    break;
#endif
	case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
#ifdef ENABLE_DTT
	    switch((ITEM_DTT_STATE)state_id)
	    {
		case E_ITEM_DTT_STATE_INVALID:
		    return "E_ITEM_DTT_STATE_INVALID";
		case E_ITEM_DTT_STATE_CREATED:
		    return "E_ITEM_DTT_STATE_CREATED";
		case E_ITEM_DTT_STATE_PREPARED:
		    return "E_ITEM_DTT_STATE_PREPARED";
		case E_ITEM_DTT_STATE_CHUNK_INPUT_MMAPED:
		    return "E_ITEM_DTT_STATE_CHUNK_INPUT_MMAPED";
		case E_ITEM_DTT_STATE_RUNNING:
		    return "E_ITEM_DTT_STATE_RUNNING";
		case E_ITEM_DTT_STATE_AUDIO_DECODER_PREPARED:
		    return "E_ITEM_DTT_STATE_AUDIO_DECODER_PREPARED";
		case E_ITEM_DTT_STATE_AUDIO_PREPARED:
		    return "E_ITEM_DTT_STATE_AUDIO_PREPARED";
		case E_ITEM_DTT_STATE_VIDEO_DECODER_PREPARED:
		    return "E_ITEM_DTT_STATE_VIDEO_DECODER_PREPARED";
		case E_ITEM_DTT_STATE_VIDEO_PREPARED:
		    return "E_ITEM_DTT_STATE_VIDEO_PREPARED";
		case E_ITEM_DTT_STATE_DECODING_AUDIO:
		    return "E_ITEM_DTT_STATE_DECODING_AUDIO";
		case E_ITEM_DTT_STATE_DECODING_VIDEO:
		    return "E_ITEM_DTT_STATE_DECODING_VIDEO";
		case E_ITEM_DTT_STATE_ERROR:
		    return "E_ITEM_DTT_STATE_ERROR";

	    }
#endif
	case MS_XCON_TYPE_SERVER_LIVE:
	case MS_XCON_TYPE_SERVER_PLAYBACK:
	    MS_ASSERT_ZERO("Not implemented");
	    return NULL;

	case MS_XCON_TYPE_INVALID:
	case MS_XCON_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid xcon type");
	    return NULL;
    }

    MS_ASSERT_ZERO("Did not find action id");
    return NULL;
}

/*---------------------------------------------------------------------------*/
const char* ITEM::ItemEventToString(_in_ ITEM_EVENT_TYPE type)
/*!<
  \Description: Returns a string representing the given even type
  \Parameters:
  \- type - the type to convert to string
  \Returns: a string representing the given even type
  \*---------------------------------------------------------------------------*/
{
    switch (type)
    {
	case E_ITEM_EVENT_TYPE_INVALID:
	    return "E_ITEM_EVENT_TYPE_INVALID";
	case E_ITEM_EVENT_TYPE_EDGE_REACHED:
	    return "E_ITEM_EVENT_TYPE_EDGE_REACHED";
	case E_ITEM_EVENT_TYPE_NET_SRC_EVENT:
	    return "E_ITEM_EVENT_TYPE_NET_SRC_EVENT";
	case E_ITEM_EVENT_TYPE_PTS_TO_NPT_EVENT:
	    return "E_ITEM_EVENT_TYPE_PTS_TO_NPT_EVENT";
	case E_ITEM_EVENT_TYPE_PMT:
	    return "E_ITEM_EVENT_TYPE_PMT";
	case E_ITEM_EVENT_TYPE_ECM:
	    return "E_ITEM_EVENT_TYPE_ECM";
	case E_ITEM_EVENT_TYPE_ERROR:
	    return "E_ITEM_EVENT_TYPE_ERROR";
	case E_ITEM_EVENT_TYPE_POSITION_PROGRESSED:
	    return "E_ITEM_EVENT_TYPE_POSITION_PROGRESSED";
	case E_ITEM_EVENT_TYPE_BYTES_PROGRESSED:
	    return "E_ITEM_EVENT_TYPE_BYTES_PROGRESSED";
	case E_ITEM_EVENT_TYPE_DECODER_STARVATION:
	    return "E_ITEM_EVENT_TYPE_DECODER_STARVATION";
	case E_ITEM_EVENT_TYPE_UNDERFLOW:
	    return "E_ITEM_EVENT_TYPE_UNDERFLOW";
	case E_ITEM_EVENT_TYPE_UNDERFLOW_RECOVERED:
	    return "E_ITEM_EVENT_TYPE_UNDERFLOW_RECOVERED";
	case E_ITEM_EVENT_TYPE_INITIAL_BUFFERING_COMPLETE:
	    return "E_ITEM_EVENT_TYPE_INITIAL_BUFFERING_COMPLETE";
	case E_ITEM_EVENT_TYPE_INJECTION_COMPLETED:
	    return "E_ITEM_EVENT_TYPE_INJECTION_COMPLETED";
	case E_ITEM_EVENT_TYPE_PTS_SEEN:
	    return "E_ITEM_EVENT_TYPE_PTS_SEEN";
	case E_ITEM_EVENT_TYPE_OUT_PTS_TIMEOUT:
	    return "E_ITEM_EVENT_TYPE_OUT_PTS_TIMEOUT";
	case E_ITEM_EVENT_TYPE_IN_PTS_TIMEOUT:
	    return "E_ITEM_EVENT_TYPE_IN_PTS_TIMEOUT";
	case E_ITEM_EVENT_TYPE_SIGNAL_LOCKED:
	    return "E_ITEM_EVENT_TYPE_SIGNAL_LOCKED";
	case E_ITEM_EVENT_TYPE_SIGNAL_UNLOCKED:
	    return "E_ITEM_EVENT_TYPE_SIGNAL_UNLOCKED";
	case E_ITEM_EVENT_TYPE_ABR_POINTER_FILE_ACQUISITION_FAILURE:
	    return "E_ITEM_EVENT_TYPE_ABR_POINTER_FILE_ACQUISITION_FAILURE";
	case E_ITEM_EVENT_TYPE_ABR_SEGMENTED_DOWNLOAD_FAILURE:
	    return "E_ITEM_EVENT_TYPE_ABR_SEGMENTED_DOWNLOAD_FAILURE";
	case E_ITEM_EVENT_TYPE_ABR_POSITION_EXPIRED:
	    return "E_ITEM_EVENT_TYPE_ABR_POSITION_EXPIRED";
	case E_ITEM_EVENT_TYPE_ABR_DIAGNOSTIC:
	    return "E_ITEM_EVENT_TYPE_ABR_DIAGNOSTIC";
	case E_ITEM_EVENT_TYPE_ABR_EARLY_POSITION_NOTICE:
	    return "E_ITEM_EVENT_TYPE_ABR_EARLY_POSITION_NOTICE";
	case E_ITEM_EVENT_TYPE_ABR_ABRI:
	    return "E_ITEM_EVENT_TYPE_ABR_ABRI";
	case E_ITEM_EVENT_TYPE_IP_STREAMING_SERVICE_FAILURE:
	    return "E_ITEM_EVENT_TYPE_IP_STREAMING_SERVICE_FAILURE";
	case E_ITEM_EVENT_TYPE_NON_TS_STREAM_COMPONENTS:
	    return "E_ITEM_EVENT_TYPE_NON_TS_STREAM_COMPONENTS";
	case E_ITEM_EVENT_TYPE_SRC_REACHED_EDGE_OF_FILE:
	    return "E_ITEM_EVENT_TYPE_SRC_REACHED_EDGE_OF_FILE";
	case E_ITEM_EVENT_TYPE_NETWORK_STARVATION:
	    return "E_ITEM_EVENT_TYPE_NETWORK_STARVATION";
	case E_ITEM_EVENT_TYPE_NETWORK_STARVATION_RECOVERD:
	    return "E_ITEM_EVENT_TYPE_NETWORK_STARVATION_RECOVERD";
	case E_ITEM_EVENT_TYPE_RUN_TIMER_EXPIRED:
	    return "E_ITEM_EVENT_TYPE_RUN_TIMER_EXPIRED";
	case E_ITEM_EVENT_TYPE_ABR_POINTER_FILE_CORRUPT:
	    return "E_ITEM_EVENT_TYPE_ABR_POINTER_FILE_CORRUPT";
	case E_ITEM_EVENT_TYPE_ABR_POINTER_DOWNLOAD_NO_CONNECTION:
	    return "E_ITEM_EVENT_TYPE_ABR_POINTER_DOWNLOAD_NO_CONNECTION";
	case E_ITEM_EVENT_TYPE_STEAMING_INACTIVITY:
	    return "E_ITEM_EVENT_TYPE_STEAMING_INACTIVITY";
	case E_ITEM_EVENT_TYPE_TOB_DATA_ARRIVED:
		return "E_ITEM_EVENT_TYPE_TOB_DATA_ARRIVED";
	case E_ITEM_EVENT_TYPE_TRANSITION_FINISHED:
	    return "E_ITEM_EVENT_TYPE_TRANSITION_FINISHED";
	case E_ITEM_EVENT_TYPE_SET_EOF_STATUS:
	    return "E_ITEM_EVENT_TYPE_SET_EOF_STATUS";
	case E_ITEM_EVENT_TYPE_LAST:
	    return "E_ITEM_EVENT_TYPE_LAST";
    }
    return "Unknown type";
}
#endif

void ITEM::GraphInfoCallback(
    _in_ uint32_t      graph_id,
    _in_ GRAPH_INFO    info,
    _in_ void         *p_graph_owner)
{
    ((ITEM*)p_graph_owner)->GraphInfoCallbackHandler(graph_id,info);
}
void ITEM::GraphEngineJobCallback(
    _in_ uint32_t        job_id,
    _in_ JOB_OPERATION   operation,
    _in_ void           *p_user_data)
{
    ((ITEM*)p_user_data)->GraphEngineJobCallbackHandler(job_id,operation);
}
void ITEM::PumpingStartedCallback(void   *p_user_data, MS_STATUS result)
{
    ((ITEM*)p_user_data)->PumpingStartedCallbackHandler(result);
}
void ITEM::PumpingStoppedCallback(void   *p_user_data, MS_STATUS result)
{
    ((ITEM*)p_user_data)->PumpingStoppedCallbackHandler(result);
}

#if defined (ENABLE_TRANSCODING)
void ITEM::DRMErrorPumpingStoppedCallback(void   *p_user_data,MS_STATUS result)
{
    ((ITEM*)p_user_data)->DRMErrorPumpingStoppedCallbackHandler(result);
}

void ITEM::GetNextSublicenseHandlerCallback(ITEM *p_this, uint32_t   action_id, XBOOL      is_do)
{
    p_this->GetNextSublicenseHandler(action_id, is_do);
}
#endif /* ENABLE_TRANSCODING */

void ITEM::BufferingStartedCallback(void   *p_user_data, MS_STATUS result)
{
    ((ITEM*)p_user_data)->BufferingStartedCallbackHandler(result);
}

void ITEM::BufferingStoppedCallback(void   *p_user_data, MS_STATUS result)
{
    ((ITEM*)p_user_data)->BufferingStoppedCallbackHandler(result);
}

void ITEM::ResumeBufferingAfterDRMAuthErrorCallback(void   *p_user_data, MS_STATUS result)
{
    ((ITEM*)p_user_data)->ResumeBufferingAfterDRMAuthErrorCallbackHandler(result);
}

void ITEM::HaltBufferingAfterDRMAuthErrorCallback(void   *p_user_data, MS_STATUS result)
{
    ((ITEM*)p_user_data)->HaltBufferingAfterDRMAuthErrorCallbackHandler(result);
}
#if defined ENABLE_PVR || defined ENABLE_STREAM_FROM_NETWORK||defined ENABLE_ABR || defined MS_ENABLE_PLAY_FROM_NON_TS

void ITEM::SetSpeedDoneCallback(_in_  ITEM      *p_this,
				 _in_  uint32_t   speed,
				 _in_  MS_STATUS  ms_status)
{
    p_this->SetSpeedDoneCallbackHandler(speed,ms_status);
}

#endif
#if defined ENABLE_PVR||defined ENABLE_ABR
void ITEM::SetPositionDoneCallback(_in_ ITEM          *p_this,
				    _in_ XI64           position_milli,
				    _in_ MS_STATUS      ms_status)
{
    p_this->SetPositionDoneCallback(position_milli,ms_status);
}

void ITEM::GetPositionDoneCallback(_in_ ITEM          *p_this,
				    _in_ XI64           position_milli,
				    _in_ MS_STATUS      ms_status)
{
    p_this->GetPositionDoneCallback(position_milli,ms_status);
}
#endif
#if defined ENABLE_PVR
void ITEM::UpdatePlaybackTimeCallback(
    _in_ void                   *p_user_data,
    _in_ const MDI_SERVER_INFO  *p_info)
{
    ((ITEM*)p_user_data)->UpdatePlaybackTimeCallback(p_info);
}
void ITEM::GetStreamInfoCallback (
    _in_   void                    *p_user_data,
    _in_   const MDI_SERVER_INFO   *p_info)
{
    ((ITEM*)p_user_data)->GetStreamInfoCallback(p_info);
}
#endif /* ENABLE_PVR */

void ITEM::FlushBuffersDoneCallback(void 		*p_user_data,
				    _in_ MS_STATUS       ms_status)
{
    ((ITEM*)p_user_data)->FlushBuffersDoneCallbackHandler(ms_status, XTRUE /*done*/);
}

void ITEM::FlushBuffersUnDoneCallback(void 		*p_user_data,
				      _in_ MS_STATUS       ms_status)
{
    ((ITEM*)p_user_data)->FlushBuffersDoneCallbackHandler(ms_status, XFALSE /*undone*/);
}


#ifdef ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK
void ITEM::BufferingTemporarilyStoppedCallback(void *p_user_data, MS_STATUS result)
{
    ((ITEM*)p_user_data)->BufferingTemporarilyStoppedCallbackHandler(result);
}

void ITEM::BufferingTemporarilyStartedCallback(void *p_user_data, MS_STATUS result)
{
    ((ITEM*)p_user_data)->BufferingTemporarilyStartedCallbackHandler(result);
}

void ITEM::PumpingTemporarilyStoppedCallback(void *p_user_data, MS_STATUS result)
{
    ((ITEM*)p_user_data)->PumpingTemporarilyStoppedCallback(result);
}
void ITEM::PumpingTemporarilyStartedCallback(void *p_user_data, MS_STATUS result)
{
    ((ITEM*)p_user_data)->PumpingTemporarilyStartedCallback(result);
}
void ITEM::HorizontalEmptyBuffersCallback(void *p_user_data, MS_STATUS result)
{
    ((ITEM*)p_user_data)->HorizontalEmptyBuffersCallbackHandler(result);
}

#endif
#ifdef ENABLE_STREAM_FROM_NETWORK
void ITEM::HandleOpenCommandNetworkConnectionJob(
	ITEM           *p_this,
	JOB_OPERATION   operation)
{
    p_this->HandleOpenCommandNetworkConnectionJob(operation);
}

void ITEM::OpenDoneCommandCallbackClient(_in_ void   *p_user_data,
					 _in_ MS_STATUS        status)
{
    ((ITEM*)p_user_data)->OpenDoneCommandCallbackClientHandler(status);
}
void ITEM::CloseDoneCommandCallbackClient(_in_ void *p_user_data,_in_ MS_STATUS 	 status)
{
    ((ITEM*)p_user_data)->CloseDoneCommandCallbackClientHandler(status);
}
void ITEM::CommandErrorCallbackClient(_in_ void *p_user_data,_in_ MS_STATUS 	 status)
{
    ((ITEM*)p_user_data)->CommandErrorCallbackClientHandler(status);
}
void ITEM::CommandRecivedCallback(_in_ void *p_user_data,_in_ COMMAND_PARAMS  command_params)
{
    ((ITEM*)p_user_data)->CommandRecivedCallbackHandler(command_params);
}

#endif


#ifdef ENABLE_IPTV_LIVE

void ITEM::FinishPrepareActionHandlerCallback(ITEM *p_this, uint32_t action_id, XBOOL is_do)
{
    return p_this->FinishPrepareActionHandler(action_id,is_do);
}

void ITEM::StartRunningActionHandlerCallback(ITEM *p_this, uint32_t action_id, XBOOL is_do)
{
    return p_this->StartRunningActionHandler(action_id,is_do);
}

#endif

void ITEM::SetSpeedActionHandlerCallback(ITEM *p_this, uint32_t action_id, XBOOL is_do)
{
    return p_this->SetSpeedActionHandler(action_id,is_do);
}
void ITEM::SetNoEncryptionActionHandlerCallback(ITEM *p_this, uint32_t   action_id, XBOOL      is_do)
{
    p_this->SetNoEncryptionActionHandler(action_id, is_do);
}

#if defined ENABLE_STREAM_FROM_NETWORK || defined ENABLE_STREAM_TO_NETWORK
void ITEM::SetSocketPriotiryActionHandlerCallback(ITEM *p_this, uint32_t   action_id, XBOOL      is_do)
{
    p_this->SetSocketPriotiryActionHandler(action_id, is_do);
}
#endif

void ITEM::SetPositionActionHandlerCallback(ITEM *p_this, uint32_t action_id, XBOOL is_do)
{
    return p_this->SetPositionActionHandler(action_id,is_do);
}
void ITEM::GetSpeedPositionActionHandlerCallback(ITEM *p_this, uint32_t action_id, XBOOL is_do)
{
    return p_this->GetSpeedPositionActionHandler(action_id,is_do);
}
void ITEM::GetInfoActionHandlerCallback(ITEM *p_this, uint32_t action_id, XBOOL is_do)
{
    return p_this->GetInfoActionHandler(action_id,is_do);
}
void ITEM::SavePmtActionHandlerCallback(ITEM *p_this, uint32_t action_id, XBOOL is_do)
{
    return p_this->SavePmtActionHandler(action_id,is_do);
}

void ITEM::AddPmtToStreamActionHandlerCallback(ITEM *p_this, uint32_t action_id, XBOOL is_do)
{
    return p_this->AddPmtToStreamActionHandler(action_id, is_do);
}

void ITEM::HandleSystemObjectHandlerCallback(ITEM *p_this, uint32_t action_id, XBOOL is_do)
{
    return p_this->HandleSystemObjectHandler(action_id, is_do);
}

#ifdef ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK
void ITEM::PlayFromHorizontalSetSpeedActionHandlerCallback(ITEM *p_this, uint32_t action_id, XBOOL is_do)
{
    return p_this->PlayFromHorizontalSetSpeedActionHandler(action_id,is_do);
}
void ITEM::PlayFromHorizontalGetSpeedPositionActionHandlerCallback(ITEM *p_this, uint32_t action_id, XBOOL is_do)
{
    return p_this->PlayFromHorizontalGetSpeedPositionActionHandler(action_id,is_do);
}

#endif

void ITEM::VodSetPositionActionHandlerCallback(ITEM *p_this, uint32_t action_id, XBOOL is_do)
{
    return p_this->VodSetPositionActionHandler(action_id,is_do);
}
void ITEM::VodSetSpeedActionHandlerCallback(ITEM *p_this, uint32_t action_id, XBOOL is_do)
{
    return p_this->VodSetSpeedActionHandler(action_id,is_do);
}
void ITEM::VodGetSpeedPositionActionHandlerCallback(ITEM *p_this, uint32_t action_id, XBOOL is_do)
{
    return p_this->VodGetSpeedPositionActionHandler(action_id,is_do);
}
void ITEM::GetFileTransferInfoActionHandlerCallback(ITEM *p_this, uint32_t action_id, XBOOL is_do)
{
    return p_this->GetFileTransferInfoActionHandler(action_id,is_do);
}
void ITEM::SetBitRateActionHandlerCallback(ITEM *p_this, uint32_t action_id, XBOOL is_do)
{
    return p_this->SetBitRateActionHandler(action_id,is_do);
}
void ITEM::GetBitRateActionHandlerCallback(ITEM *p_this, uint32_t action_id, XBOOL is_do)
{
    return p_this->GetBitRateActionHandler(action_id,is_do);
}

void ITEM::FlushBuffersActionHandlerCallback(ITEM *p_this, uint32_t action_id, XBOOL is_do)
{
    return p_this->FlushBuffersActionHandler(action_id,is_do);
}

#ifdef MS_ENABLE_PLAY_FROM_NON_TS
void ITEM::UserContentSetSpeedActionHandlerCallback(ITEM *p_this, uint32_t action_id, XBOOL is_do)
{
    return p_this->UserContentSetSpeedActionHandler(action_id,is_do);
}
void ITEM::SetUserContentPositionActionHandlerCallback(ITEM *p_this, uint32_t action_id, XBOOL is_do)
{
    return p_this->SetUserContentPositionActionHandler(action_id,is_do);
}
void ITEM::GetUserContentPositionActionHandlerCallback(ITEM *p_this, uint32_t action_id, XBOOL is_do)
{
    return p_this->GetUserContentPositionActionHandler(action_id,is_do);
}
void ITEM::UserContentUpdateSelectionCallback(ITEM *p_this, uint32_t action_id, XBOOL is_do)
{
    return p_this->UserContentUpdateSelection(action_id,is_do);
}
#endif

#ifdef ENABLE_STREAM_TO_NETWORK
void ITEM::HttpReqReceivedActionHandlerCallback(ITEM *p_this, uint32_t action_id, XBOOL is_do)
{
    return p_this->HttpReqReceivedActionHandler(action_id,is_do);
}
void ITEM::PlayToNetValidateEOFCallback(ITEM *p_this,_in_ uint32_t action_id,_in_ XBOOL is_do)
{
    return p_this->PlayToNetValidateEOF(action_id,is_do);
}
#ifdef ENABLE_TRANSCODING
void ITEM::HorizontalUpdateAppInfoActionHandlerCallback(ITEM *p_this,_in_ uint32_t action_id,_in_ XBOOL is_do)
{
    return p_this->UpdateAppInfo(action_id,is_do);
}
void ITEM::DrmTranscodSeekActionHandlerCallback(ITEM *p_this, uint32_t action_id, XBOOL is_do)
{
    return p_this->DrmTranscodSeekActionHandler(action_id,is_do);
}
#endif /*ENABLE_TRANSCODING*/

void ITEM::RunPBToNetActionHandlerCallback(_in_ ITEM *p_this, _in_ uint32_t action_id,  _in_ XBOOL is_do)
{
    return p_this->RunPBToNetActionHandler(action_id,is_do);
}
void ITEM::PlayToNetHorizontalClientUpdatePatPmtCallback(ITEM *p_this,_in_ uint32_t action_id,_in_ XBOOL is_do)
{
    return p_this->PlayToNetHorizontalClientUpdatePatPmt(action_id,is_do);
}
void ITEM::PlayToNetHorizontalClientUpdateContentInfoCallback(ITEM *p_this,_in_ uint32_t action_id,_in_ XBOOL is_do)
{
    return p_this->PlayToNetHorizontalClientUpdateContentInfo(action_id,is_do);
}
void ITEM::HorizontalGetReqReceivedActionHandlerCallback(ITEM *p_this, uint32_t action_id, XBOOL is_do)
{
    return p_this->HorizontalGetReqReceivedActionHandler(action_id,is_do);
}
void ITEM::ProcessHeadRequestActionHandlerCallback(ITEM *p_this,_in_ uint32_t action_id,_in_ XBOOL is_do)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ProcessHeadRequestActionHandlerCallback");
    REQUEST_INFO request_info;

    MS_ASSERT((action_id == (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PROCESS_HTTP_HEAD_REQUEST)||
	      (action_id == (uint32_t)E_ITEM_PB_TO_NET_ACT_PROCESS_HTTP_HEAD_REQUEST));
    MS_ASSERT(is_do);

    if (is_do)
    {
	if ((p_this->m_params.params_bit_mask &
	     (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS) &&
	    (p_this->m_params.net_descriptors.net_params_bit_mask &
	     (uint32_t)E_ITEM_NET_PARAM_TYPE_COMMAND_SOCKET_INFO))
	{
	    XDEBUG_TRACE1_0("Start processing the Head request");
	    request_info.receive_type = E_REQUEST_RECEIVE_TYPE_HTTPSERVER;
	    request_info.u.handle = p_this->m_params.net_descriptors.command_socket_info.http_server_handle;
	    request_info.method_type = E_NETWORK_REQ_METHOD_TYPE_HEAD;
	    request_info.should_support_speed_change = false;
	    request_info.head_request_socket = p_this->m_params.net_descriptors.command_socket_info.socket_fd;
	    return p_this->ProcessHorizontalClientRequest(&request_info,ProcessHeadRequestActionHandlerCallbackDone, p_this);
	}
	else
	{
	    XDEBUG_ERR1_0("item net params was not set with COMMAND_SOCKET_INFO. ignoring.");
	    return ProcessHeadRequestActionHandlerCallbackDone(MS_STATUS_OK, p_this);
	}
    }
    else /* undo - ignore */
    {
	return ProcessHeadRequestActionHandlerCallbackDone(MS_STATUS_OK, p_this);
    }
}
void ITEM::ProcessHeadRequestActionHandlerCallbackDone(
    _in_ MS_STATUS ms_status,
    _in_ void * p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ProcessHeadRequestActionHandlerCallbackDone");
    ITEM_ACTION_FSM_EVENT event;
    ITEM*       p_this = (ITEM*)p_user_data;

    XDEBUG_TRACE1_2("xcon = %d. process request done. status = %s", p_this->GetXconnection(),
                    MS_COMMON::StatusToString(ms_status));
    if (MS_STATUS_OK != ms_status)
    {
        XDEBUG_ERR1_2("xcon = %d. process request result with error %s", p_this->GetXconnection(),
		      MS_COMMON::StatusToString(ms_status));
        MS_ASSERT_ZERO("Failed to process the request. send error response to client and close socket.");
	HTTP_NET_LAYER::SendErrorAndClose(p_this->m_params.net_descriptors.command_socket_info.http_server_handle,
					  p_this->m_params.net_descriptors.command_socket_info.socket_fd,
					  ms_status);
    }

    /* clear command socket info param */
    p_this->m_params.net_descriptors.net_params_bit_mask &= ~((uint32_t)E_ITEM_NET_PARAM_TYPE_COMMAND_SOCKET_INFO);
    memset(&p_this->m_params.net_descriptors.command_socket_info, 0, sizeof(HTTP_SOCKET_INFO));

    event.type = E_ITEM_ACTION_FSM_EV_TYPE_DONE;
    event.u.done_event.p_out_params = NULL;
    event.u.done_event.result = MS_STATUS_OK;
    p_this->ActionFsm(&event);
    return;
}
void ITEM::RunLiveToNetActionHandlerCallback(_in_ ITEM *p_this, _in_ uint32_t action_id,_in_ XBOOL is_do)
{
    return p_this->RunLiveToNetActionHandler(action_id,is_do);
}
#endif

#ifdef ENABLE_ABR
void ITEM::GetPositionAbrActionHandlerCallback(ITEM *p_this,uint32_t action_id,XBOOL is_do)
{
    return p_this->GetPositionAbrActionHandler(action_id,is_do);
}
void ITEM::GetDurationAbrActionHandlerCallback(ITEM *p_this,uint32_t action_id,XBOOL is_do)
{
    return p_this->GetDurationAbrActionHandler(action_id,is_do);
}
void ITEM::GetSpeedAbrActionHandlerCallback(ITEM *p_this,uint32_t action_id,XBOOL is_do)
{
    return p_this->GetSpeedAbrActionHandler(action_id,is_do);
}
void ITEM::SetSpeedAbrActionHandlerCallback(ITEM *p_this, uint32_t action_id, XBOOL is_do)
{
    return p_this->SetSpeedAbrActionHandler(action_id,is_do);
}
void ITEM::SetAbrModeActionHandlerCallback(ITEM *p_this, uint32_t action_id, XBOOL is_do)
{
    return p_this->SetAbrModeActionHandler(action_id,is_do);
}
void ITEM::SetPositionAbrLiveActionHandlerCallback(ITEM *p_this, uint32_t action_id, XBOOL is_do)
{
    return p_this->SetPositionAbrLiveActionHandler(action_id,is_do);
}
void ITEM::CwReadyIndicationAbrActionHandlerCallback(ITEM *p_this, uint32_t action_id, XBOOL is_do)
{
    return p_this->CwReadyIndicationAbrActionHandler(action_id,is_do);
}
void ITEM::SmoothStreamingUpdateSelectionCallback(ITEM *p_this, uint32_t action_id, XBOOL is_do)
{
    return p_this->SmoothStreamingUpdateSelectionActionHandler(action_id,is_do);
}

void ITEM::PrepareDrmAbrActionHandlerCallback(ITEM *p_this, uint32_t action_id, XBOOL is_do)
{
    return p_this->PrepareDrmAbrActionHandler(action_id,is_do);
}
#endif

#if defined ENABLE_STREAM_FROM_NETWORK || defined ENABLE_UDP_CLIENT || defined ENABLE_IPTV_LIVE

void ITEM::ConfigureClockSyncJitterComplete(
    _in_ void 		*p_user_data,
    _in_ MS_STATUS   	 ms_status,
    _in_ uint32_t        jitter_set_in_clocksync)
{
    ((ITEM*)p_user_data)->ConfigureClockSyncJitterCompleteHandler(ms_status,jitter_set_in_clocksync);
}
#endif
#ifdef ENABLE_STREAM_FROM_NETWORK
void ITEM::StreamFromNetSetSpeedActionCallback(
    _in_ ITEM      *p_this,
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
{
    p_this->StreamFromNetSetSpeedActionCallbackHandler(action_id,is_do);
}
void ITEM::StreamFromNetFlushActionCallback(
    _in_ ITEM      *p_this,
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
{
    p_this->StreamFromNetFlushActionCallbackHandler(action_id,is_do);
}

void ITEM::StreamFromNetSetStreamingModeActionCallback(
    _in_ ITEM      *p_this,
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
{
    p_this->StreamFromNetSetStreamingModeActionHandler(action_id,is_do);
}
void ITEM::StreamFromNetUpdateSelectionActionHandlerCallback(
    _in_ ITEM      *p_this,
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
{
    p_this->StreamFromNetUpdateSelectionActionHandler(action_id, is_do);
}


void ITEM::StreamFromNetGetPositionActionCallback(
    _in_ ITEM      *p_this,
    _in_ uint32_t   action_id,
    _in_ XBOOL      is_do)
{
    p_this->StreamFromNetGetPositionActionCallbackHandler(action_id,is_do);
}

void ITEM::FlushDoneCallback(_in_ ITEM        *p_this,
			      _in_ MS_STATUS    ms_status)
{
    p_this->FlushDoneCallbackHandler(ms_status);
}
void ITEM::UpdateSelectionDoneCallback(_in_ ITEM        *p_this,
				       _in_ MS_STATUS    ms_status)
{
    p_this->UpdateSelectionDoneHanlder(ms_status);
}
void ITEM::StreamFromNetGetPositionDoneCallback(_in_ ITEM             *p_this,
						 _in_ XI64              pts,
						 _in_ MS_STATUS         ms_status)
{
    p_this->StreamFromNetGetPositionDoneCallbackHandler(pts,ms_status);
}
void ITEM::InitialStreamFromNetSetSpeedDoneCallback(_in_  ITEM      *p_this,
						     _in_  uint32_t   speed,
						     _in_  MS_STATUS  ms_status)
{
    p_this->InitialStreamFromNetSetSpeedDoneCallbackHandler(speed,ms_status);
}

void ITEM::StreamFromNetSetStreamingModeDoneCallback(_in_ ITEM        	*p_this,
						     _in_ MS_STATUS   	 ms_status)
{
    p_this->StreamFromNetSetStreamingModeDoneCallbackHandler(ms_status);
}
#endif

void ITEM::FlushAllBuffersActionHandlerCallback(ITEM *p_this,
						uint32_t action_id,
						XBOOL is_do)
{
    return p_this->FlushAllBuffersActionHandler(action_id,is_do);
}
#ifdef ENABLE_UDP_CLIENT
void ITEM::UdpClientUpdateMulticastDoneCallback(_in_ ITEM        *p_this,
						_in_ MS_STATUS    ms_status)
{
    p_this->UdpClientUpdateMulticastDoneCallbackHandler(ms_status);
}
#endif /* ENABLE_UDP_CLIENT */

bool ITEM::IsSharedFilter(_in_ MS_XCON_TYPE   xcon_type,
			  _in_ MS_FILTER_TYPE filter_type)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("IsSharedFilter");
    bool is_shared_filter = false;
    switch(xcon_type)
    {
	case MS_XCON_TYPE_LIVE_TO_NET:
	case MS_XCON_TYPE_LOCAL_RECORD:
	    is_shared_filter =
		((filter_type == E_MS_FILTER_TYPE_REMUX) ||
		 (filter_type == E_MS_FILTER_TYPE_HUB));
	    break;
	case MS_XCON_TYPE_IPTV_LIVE:
	case MS_XCON_TYPE_IPTV_RECORD:
	    is_shared_filter =
		((filter_type == E_MS_FILTER_TYPE_PULL_NET_SRC) ||
		 (filter_type == E_MS_FILTER_TYPE_BUFFERPUMP)   ||
		 (filter_type == E_MS_FILTER_TYPE_DISPLAY));
	    break;
	case MS_XCON_TYPE_LOCAL_PLAYBACK:
	case MS_XCON_TYPE_LOCAL_LIVE:
#ifdef ENABLE_DYNAMIC
	    is_shared_filter = (
		(filter_type == E_MS_FILTER_TYPE_ESP) ||
		(filter_type == E_MS_FILTER_TYPE_INJECTION_LIMITER)   ||
		(filter_type == E_MS_FILTER_TYPE_DISPLAY));
	    break;
#endif /* ENABLE_DYNAMIC */

	case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	case MS_XCON_TYPE_SERVER_LIVE:
	case MS_XCON_TYPE_SERVER_PLAYBACK:
	case MS_XCON_TYPE_CLIENT_VOD:
	case MS_XCON_TYPE_DISK_COPY:
	case MS_XCON_TYPE_FILE_TRANSFER:
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
	case MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK:
	case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
	case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	case MS_XCON_TYPE_SERVER_EXPORT:
	case MS_XCON_TYPE_CLIENT_IMPORT:
	case MS_XCON_TYPE_PLAY_USER_CONTENT:
	case MS_XCON_TYPE_IP_CLIENT_VOD:
	case MS_XCON_TYPE_UDP_CLIENT:
	case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	case MS_XCON_TYPE_UDP_TO_DEMUX:
	    break;
	case MS_XCON_TYPE_INVALID:
	case MS_XCON_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid xcon type.");
	    break;
    }
    return is_shared_filter;
}

