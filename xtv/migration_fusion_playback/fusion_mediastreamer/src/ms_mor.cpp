/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:  MediaStreamer API implementation.
  Notifications to the client go via a dedicated thread, so as not to
  risk blocking the event_mgr thread. NOTE: The notification for private data
  requires two succesive messages to be written, they are not aggregated with
  the aid of a semaphore since they are both called on the event_mgr thread,
  and it is assumed that there is only ONE EVENT MGR in the system.

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

/* #undef  XDEBUG_CONFIG_COMPILE_LEVEL  */
/* #define XDEBUG_CONFIG_COMPILE_LEVEL 7 */

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <errno.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <ctype.h>  /* for isspace() */

#ifdef STBS_PROBLEMS
#include <errno.h>
#include <sys/stat.h>
#endif

/* project include files */
#include "item.hpp"
extern "C"
{
#include "meta_def.h"
#include "meta_rpl.h"
#include "ms_types.h"
#include "ms_system_defs.h"
#include "ms_port.h"
#include "xporting.h"
}
#include "ms_utils.hpp" 
#include "item_mgr.hpp"
#include "filter_chain_factory.hpp"
#include "event_mgr.hpp"
extern "C"
{
#include "ms_xdebug.h"
#include "frontend_server.h"
}

#include "watchdog.hpp"  
#include "initerm.hpp" 
#include "ms_common.hpp"
extern "C"
{
#include "ms_error.h" 
#include "ms_pdl.h"   /* for PDL_XCONN */
#include "config_mgr.h"
#include "ms_splicing.h" 

}
#include "ms_mor.hpp"
#ifdef ENABLE_DYNAMIC
#include "splicer.hpp"
#include "splicer_mgr.hpp"
#endif

#ifdef ENABLE_STREAM_TO_NETWORK
#include <stdlib.h>
#include "http_net_layer.hpp" /*for sending immediate http error response */
#include "net_requests_mgr.hpp" /* for caching horizontal http requests before a media-connection is created for them */
#include "system_common.h"
#include "systemconfig.h"   /* Fusion system config file. */
#endif 

using namespace MSCPP;

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
MSNFY_UserContentComponents  	MS_MOR::NfyUcComponents 	= NULL;
MSNFY_State             	MS_MOR::NfyState;
MSNFY_State                  	MS_MOR::OrigNfyState 		= NULL;
MSNFY_ConfigComponent   	MS_MOR::NfyConfigComponent;
MSNFY_ConfigComponent        	MS_MOR::OrigNfyConfigComponent 	= NULL;
MSNFY_ControlComponent  	MS_MOR::NfyControlComponent;
MSNFY_ControlComponent       	MS_MOR::OrigNfyControlComponent = NULL;
MSNFY_Speed             	MS_MOR::NfySpeed;
MSNFY_Speed                  	MS_MOR::OrigNfySpeed 		= NULL;
MSNFY_Position          	MS_MOR::NfyPosition;
MSNFY_Position               	MS_MOR::OrigNfyPosition 	= NULL;
MSNFY_BitRate           	MS_MOR::NfyBitRate;
MSNFY_FramesAdvanced    	MS_MOR::NfyFramesAdvanced;
MSNFY_XConInfo          	MS_MOR::NfyXConInfo;
MSNFY_PrivateData       	MS_MOR::NfyPrivateData;
MSNFY_PrivateDataEx     	MS_MOR::NfyPrivateDataEx;
MSNFY_EOF               	MS_MOR::NfyEof;
MSNFY_ItemEvent         	MS_MOR::NfyItemEvent;
MSNFY_FileTransferInfo  	MS_MOR::NfyFileTransferInfo;
MSNFY_Duration          		MS_MOR::NfyDuration;
MSNFY_PmtProcessingComplete 	MS_MOR::NfyPmtProcessingComplete;
MSNFY_Multicast                  MS_MOR::NfyMulticastUpdated;
MSNFY_SpliceEventsMessages      MS_MOR::NfySpliceEvents; 
MS_EncryptDataBlob 		MS_MOR::EncryptDataBlobCB 	= NULL;
MSNFY_PmtToAddIsReady 		MS_MOR::PmtToAddIsReadyCB 	= NULL;

#ifdef MULTI_CLIENT_PATCH
MSNFY_State             MS_MOR::PDL_NfyState;
MSNFY_ConfigComponent   MS_MOR::PDL_NfyConfigComponent;
MSNFY_ControlComponent  MS_MOR::PDL_NfyControlComponent;
MSNFY_Speed             MS_MOR::PDL_NfySpeed;
MSNFY_Position          MS_MOR::PDL_NfyPosition;
MSNFY_BitRate           MS_MOR::PDL_NfyBitRate;
MSNFY_FramesAdvanced    MS_MOR::PDL_NfyFramesAdvanced;
MSNFY_XConInfo          MS_MOR::PDL_NfyXConInfo;
MSNFY_PrivateData       MS_MOR::PDL_NfyPrivateData;
MSNFY_EOF               MS_MOR::PDL_NfyEof;
MSNFY_ItemEvent         MS_MOR::PDL_NfyItemEvent;
MSNFY_FileTransferInfo  MS_MOR::PDL_NfyFileTransferInfo;
#endif /* MULTI_CLIENT_PATCH */
void* MS_MOR::PrivateDataSem = NULL;
void* MS_MOR::MonitorsDatabaseSem = NULL;
XUCHAR MS_MOR::PmtData[MAX_PMT_SIZE];
XBOOL  MS_MOR::IsLocked = XFALSE;
MS_STATUS MS_MOR::MSGlobalStat = MS_STATUS_OK;
MS_MONITOR_CLIENT MS_MOR::MonitorClients[MAX_MONITOR_CLIENTS];
#ifdef HIJACK_ABR
XBOOL MS_MOR::IsInAbrLive = XFALSE;
#endif

#ifdef ENABLE_DYNAMIC
#define MAIN_ASSET_XCONNECTION (1000)
#endif

#define MS_FIRST_PREPARE_LEVEL (1)
#define MS_SECOND_PREPARE_LEVEL (2)



#ifdef MS_TEST_HOOKS_ENABLED
#define HIJACK_CONNECTION_FOR_TESTING
#endif

#ifdef HIJACK_CONNECTION_FOR_TESTING

#define MS_MEDIASHARE_SET_SPEED_HOOK_FOR_PMT_PROCESSING_DONE 7777


int                                     MS_MOR::ms_test_should_hijack_playback = 0;
int                                     MS_MOR::ms_test_enable_av = 0;
int                                     MS_MOR::ms_test_con_type_to_hijack = 0;
XLONG                                   MS_MOR::VideoPidForTestApp = 0;
XLONG                                   MS_MOR::AudioPidForTestApp = 0;
int                                     MS_MOR::ms_test_should_hijack_recording = 0;
int                                     MS_MOR::ms_test_should_override_pids = 0;
int                                     MS_MOR::ms_test_video_pid_override = 0;
int                                     MS_MOR::ms_test_audio_pid_override = 0;
int     MS_MOR::ms_test_should_hijack_this_set_speed = 0;
#endif

#ifdef ENABLE_STREAM_TO_NETWORK

#define MAX_HTTP_PATH_PREFIX  100
#define MS_SYSTEMCOMMON_CONFIG_FILE                      "systemcommon.cfg"
#define MS_SYSTEMCOMMON_CONFIG_FILE_TRANSCODING_SECTION  "TRANSCODING"
#define MS_SYSTEMCOMMON_CONFIG_FILE_TRANSCODING_STR      "TRANSCODE_URI_PATH"
#define MS_SYSTEMCOMMON_CONFIG_FILE_TRANSCODING_PORT_NUM "TRANSCODE_PORT_NUMBER"


MS_NETWORK_CLIENT_LISTENER g_ms_mor_network_listener = (MS_NETWORK_CLIENT_LISTENER)XNULL;
#endif /* ENABLE_STREAM_TO_NETWORK */


/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_432_API_FILE_ID, "MS 432");

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
MS_STATUS MS_MOR::Init()
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_Init");

    MS_STATUS ms_status = MS_STATUS_OK;

    MS_PRINT(("-MS_API- Init called, version: %s, profile = %s\n",
	      MS_COMMON::GetVersionString(), MS_COMMON::GetProfileString()));

    XDEBUG_WARN1_2("-MS_API- Init called, version: %s, profile = %s",
		   MS_COMMON::GetVersionString(), MS_COMMON::GetProfileString());

    /* initialize local data variables */
    memset (MonitorClients, 0, sizeof(MonitorClients));

    /* common initializations (regardless of API version) */
    ms_status = MS_COMMON::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* Create semaphore for synchronizing handling of private data */
    MS_PORT_CreateSemaphore(&PrivateDataSem, 1); /* created unlocked */

    /* Create semaphore for synchronizing access to monitors array */
    MS_PORT_CreateSemaphore(&MonitorsDatabaseSem, 1); /* created unlocked */

    /* now that all threads have started, we can start the
       watchdog */
    WATCHDOG::Run();

    /*initialise HTTP server related stuff here - duplicate code with ms_fusion.cpp and needs to refactored out  */
    /* This needs to be merged with the "HN of EVO" stream when it's ready. */
#ifdef ENABLE_STREAM_TO_NETWORK
    ms_status = InitialiseHTTPServer();
    MS_XERR_AB(ms_status == MS_STATUS_OK);
#endif 
    /* terminate configuration manager */
    XDEBUG_TRACE1_0("Close config manager. "
		    "CFG shouldn't be used after that point!");    
    CONFIG_MGR_Term();
    
XDEBUG_EXIT_POINT:
    XDEBUG_TRACE1_1("-MS_API- Init Done. return status = %s",
		    MS_COMMON::StatusToString(ms_status));
    return ms_status;
}

/*===========================================================================*/
MS_STATUS MS_MOR::Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_Term");

    MS_STATUS ms_status = MS_STATUS_OK;

    /* before stopping threads, stop the watchdog */
    WATCHDOG::Stop();

    /* Terminate MS */
    MS_COMMON::Term();

    /* unregister callback functions */
    NfyUcComponents 	     = NULL; 
    NfyState 		     = NULL;
    NfyConfigComponent 	     = NULL;
    NfyControlComponent      = NULL;
    NfySpeed 		     = NULL;
    NfyPosition 	     = NULL;
    NfyFramesAdvanced 	     = NULL;
    NfyXConInfo 	     = NULL;
    NfyPrivateData 	     = NULL;
    NfyPrivateDataEx 	     = NULL;
    NfyEof 		     = NULL;
    NfyItemEvent 	     = NULL;
    NfyFileTransferInfo      = NULL;
    NfyDuration = NULL;
    NfyPmtProcessingComplete = NULL;
    NfyMulticastUpdated = NULL;
    EncryptDataBlobCB 	     = NULL;
    PmtToAddIsReadyCB        = NULL; 
	
#ifdef MULTI_CLIENT_PATCH
    PDL_NfyState 	     = NULL;
    PDL_NfyConfigComponent   = NULL;
    PDL_NfyControlComponent  = NULL;
    PDL_NfySpeed 	     = NULL;
    PDL_NfyPosition 	     = NULL;
    PDL_NfyFramesAdvanced    = NULL;
    PDL_NfyXConInfo 	     = NULL;
    PDL_NfyPrivateData 	     = NULL;
    PDL_NfyEof 		     = NULL;
    PDL_NfyItemEvent 	     = NULL;
    PDL_NfyFileTransferInfo  = NULL;
#endif 				/* MULTI_CLIENT_PATCH */

    XDEBUG_TRACE3_0("Destroy semaphore PrivateDataSem");
    MS_PORT_DestroySemaphore(PrivateDataSem);
    PrivateDataSem = NULL;

    XDEBUG_TRACE3_0("Destroy semaphore MonitorsDatabaseSem");
    MS_PORT_DestroySemaphore(MonitorsDatabaseSem);
    MonitorsDatabaseSem = NULL;

    XDEBUG_TRACE1_1("-MS_API- Term Done. return status = %s",
		    MS_COMMON::StatusToString(ms_status));
    return ms_status;
}

/*===========================================================================*/
MS_STATUS MS_MOR::StoreRecordingPrivateData (XCONNECTION	   xcon,
					     XULONG             size,
					     const void         *data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_StoreRecordingPrivateData ");

    MS_REQUEST req;
    MS_STATUS  ms_status = MS_STATUS_OK;

    XDEBUG_TRACE1_3("-MS_API- IN xcon = %d, size = %lu, data = %p", xcon, size, data);

    if (size > MAX_PMT_SIZE)
    {
	MS_ASSERT_ZERO("private_data size is too big");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    if (data == NULL)
    {
	MS_ASSERT_ZERO("private_data points to NULL");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    /* make sure only one caller enters this function at a time */
    MS_PORT_AcquireSemaphore(PrivateDataSem);

    /* raise flag */
    IsLocked = XTRUE;

    /* initialize global status */
    MSGlobalStat = MS_STATUS_OK;

    /* keep the pmt data in static storage (protected by the semaphore) */
    memcpy(PmtData, data, size);

    req.tag = E_MS_REQ_SAVE_PRIVATE_DATA;
    req.params.save_pdata.xcon = xcon;
    req.params.save_pdata.size = size;
    req.params.save_pdata.p_data = PmtData; /* point to static storage */

    /*     memcpy(req.params.save_pdata.p_data, data, size); */
    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));

    XDEBUG_TRACE3_0("user blocking on semaphore");
    /* block caller until private data has been saved, this semaphore will
       be released in the function SendFinishedSavingPrivateData() */
    MS_PORT_AcquireSemaphore(PrivateDataSem);
    XDEBUG_TRACE3_0("user unblocked");

    /* record global status */
    ms_status = MSGlobalStat;

    /* Allow another save private data request */
    MS_PORT_ReleaseSemaphore(PrivateDataSem);


XDEBUG_EXIT_POINT:
    XDEBUG_TRACE1_2("-MS_API- OUT xcon = %d, return status = %s",
		    xcon, MS_COMMON::StatusToString(ms_status));

    return ms_status;
}

/* item functions */

/*===========================================================================*/
void MS_MOR::OpenItem(XCONNECTION     	 xcon,
		      MS_XCON_TYPE    	 xcon_type,
		      const char       	*item_ext_info)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_OpenItem");

    MS_REQUEST         req;
    char              *src_buf;
    ITEM_PARAMS       *p_params;
    MS_STATUS          ms_status = MS_STATUS_OK;
#ifdef ENABLE_UDP_CLIENT
    MS_MULTICAST_REQUEST* p_multicast_req;
#endif
    
    if (xcon_type == MS_XCON_TYPE_IP_CLIENT_VOD)
    {
	/* MS_XCON_TYPE_IP_CLIENT_VOD is obsolete - change to the update xcon type */
	xcon_type = MS_XCON_TYPE_UDP_CLIENT;
    }
    
#ifdef HIJACK_CONNECTION_FOR_TESTING
    HijackConnectionIfNeeded(&xcon_type, (char**)&item_ext_info);
#endif
    

/* #define HIJACK_REC_CHAIN_TO_PB_TO_NETWORK */
/* #define HIJACK_PB_CHAIN_TO_PB_FROM_NETWORK */
/* #define HIJACK_PB_CHAIN_TO_STREAM_FROM_NETWORK */
#ifdef HIJACK_PB_CHAIN_TO_STREAM_FROM_NETWORK
    char URL_STRING[100] = "http://10.63.34.81:80/pdl_server/NAS_S1/STREAM.STR";
#endif /* HIJACK_PB_CHAIN_TO_STREAM_FROM_NETWORK */
/* #define HIJACK_REC_CHAIN_TO_LIVE_TO_NETWORK */

#ifdef HIJACK_UDP_CHAIN_TO_STREAM_FROM_NETWORK
    /* for udp connection: local ip and port */
/*
    char LOCAL_IP[100] = "10.45.5.91";
    uint32_t local_port = 4040;
    XULONG UDP_STREAM_BITRATE = 4800000;
*/
#endif /* HIJACK_UDP_CHAIN_TO_STREAM_FROM_NETWORK */


#ifdef HIJACK_ABR

    char 	open_item_ext_info[1024];        
    XCHAR       url[] =  MS_ABR_URL; /*"http://10.201.251.124/3/"; india*/   /*"http://10.43.35.64/test";*/

    if ((xcon_type == MS_XCON_TYPE_LOCAL_PLAYBACK) || (xcon_type == MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER))
    {
	xcon_type = MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE;
	sprintf(open_item_ext_info,
		"download_src_url=\"%s\"",
		url);	   
	
	XDEBUG_TRACE1_1("ABR hijack - open_item_ext_info = %s\n",url);

	/* assert that should make sure the extended info is of reasonable size */
	XDEBUG_ASSERT(strlen(open_item_ext_info) < MAX_EXTENDED_INFO_LENGTH);
	
	XDEBUG_TRACE1_3("-MS_API- xcon = %d, xcon_type = %d, open_item_ext_info = `%s'\n",
			xcon, xcon_type, item_ext_info);	       
	IsInAbrLive = XTRUE;
    }

#else
    /* assert that should make sure the extended info is of reasonable size */
    XDEBUG_ASSERT(strlen(item_ext_info) < MAX_EXTENDED_INFO_LENGTH);
    XDEBUG_TRACE1_3("-MS_API- xcon = %d, xcon_type = %d, item_ext_info = `%s'\n",
                    xcon, xcon_type, item_ext_info);

#endif
    memset((void*)&req, 0, sizeof(req));
#ifdef HIJACK_UDP_CHAIN_TO_STREAM_FROM_NETWORK
    /* @hack to check the new connection type */
    if (xcon_type == MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER)
      {
	xcon_type = MS_XCON_TYPE_IP_CLIENT_VOD;
	XDEBUG_TRACE1_3("-MS_API- xcon = %d, xcon_type = %d, item_ext_info = `%s'\n",
			xcon, xcon_type, item_ext_info);
      }
#endif /* HIJACK_UDP_CHAIN_TO_STREAM_FROM_NETWORK */


#ifdef HIJACK_PB_CHAIN_TO_STREAM_FROM_NETWORK
    /* @hack to check the new connection type */
    if (xcon_type == MS_XCON_TYPE_LOCAL_PLAYBACK)
    {
/* 	xcon_type = MS_XCON_TYPE_STREAM_FROM_NETWORK; */
	xcon_type = MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER;
	XDEBUG_TRACE1_3("-MS_API- xcon = %d, xcon_type = %d, item_ext_info = `%s'\n",
			xcon, xcon_type, item_ext_info);
    }
#endif /* HIJACK_PB_CHAIN_TO_STREAM_FROM_NETWORK */

#ifdef HIJACK_REC_CHAIN_TO_PB_TO_NETWORK
    /* @hack to check the new connection type */
    if (xcon_type == MS_XCON_TYPE_LOCAL_RECORD)
    {
	xcon_type = MS_XCON_TYPE_PLAYBACK_TO_NETWORK;
	XDEBUG_TRACE1_3("-MS_API- ITAY xcon = %d, xcon_type = %d, item_ext_info = `%s'\n",
			xcon, xcon_type, item_ext_info);
    }
#endif /* HIJACK_REC_CHAIN_TO_PB_TO_NETWORK */

#ifdef HIJACK_REC_CHAIN_TO_LIVE_TO_NETWORK
     /* @hack to check the new connection type */
    if (xcon_type == MS_XCON_TYPE_LOCAL_RECORD)
    {
	xcon_type = MS_XCON_TYPE_LIVE_TO_NET;
    }
#endif /* HIJACK_REC_CHAIN_TO_LIVE_TO_NETWORK */

    /* checks if the given xcon type is supported by this mediastreamer */
    ms_status = CheckSupportOfXconType(xcon_type);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    req.tag = E_MS_REQ_OPEN_ITEM;
    req.params.open_item.xcon = xcon;
    req.params.open_item.xcon_type = xcon_type;

    p_params = &req.params.open_item.item_param;

    /* allocate memory for item param data structure */
    ms_status = MS_COMMON::AllocItemParamBuf(
    xcon,
    &p_params->dest.file_dest.p_file_name,
    &src_buf,
    &p_params->ft_info.data.http_url.url,
    XFALSE, /* no support for DLNA stuff */
    (char**)XNULL);
    
    XERR_GO(ms_status == MS_STATUS_OK);

#ifdef ENABLE_UDP_CLIENT
    /* MS_COMMON_AllocItemBuf also allocated multicast-request buffer. initializing it to invalid request */
    ms_status = MS_COMMON::GetMulticastReqAllocatedBuf(xcon, &p_multicast_req);
    p_multicast_req->action = MS_MULTICAST_ACTION_INVALID;
#endif

    /*
      TODO: Remove this hack when design allows this 

      Currently we are given video encoding too late 
      in MS_ItemConfigComponent but we already need this
      info in MS_PrepareItem to choose how to buffer data. 
	  
      This is not such a big problem, since set position or
      set speed after config component will fix the problem.

      Current workaround is to assume MPEG2.
	  
      If starting in TM and setting speed before config 
      conponent - this may lead to a wrong TM strategy.
    */
    p_params->params_bit_mask |= 
        (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ENCODING;
    p_params->video_enc_type = 
        E_ITEM_VIDEO_ENCODING_TYPE_MPEG2;
#if defined (ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK) || defined (ENABLE_FT)
/*this parametser is a struct that has a value and set/not set value so we set it to (not set) for now */
    p_params->params_bit_mask |= 
        (uint32_t)E_ITEM_PARAM_TYPE_SERVER_TIMEOUT;
    p_params->server_timeout.timeout_set = XFALSE;
#endif    
#ifdef HIJACK_ABR
    if(xcon_type == MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE)
    {
	ParseParams(open_item_ext_info, p_params, src_buf);
    }
    else
    {
	ParseParams(item_ext_info, p_params, src_buf);
    }
#else
    ParseParams(item_ext_info, p_params, src_buf);
#endif



    if ((xcon_type == MS_XCON_TYPE_UDP_CLIENT) ||
	(xcon_type == MS_XCON_TYPE_UDP_TO_DEMUX))
    {
	/* the cm connection should arrive to us via a new network_src_locator */
	p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;

	p_params->net_descriptors.cm_connection = 0xc0ffee;
	p_params->net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_CM_CONNECTION;
	
	p_params->net_descriptors.network_layer_type = E_NETWORK_LAYER_TYPE_UDP;
	p_params->net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_NETWORK_LAYER_TYPE;
    }


#ifdef HIJACK_PLAYBACK_CHAIN_TO_SUBSTITUTION
    /*
      @hack This code is a hack to replace local playback connection 
      type with substitution. 
      This was done as there is not other way to open a substitution 
      connection - There is no XH_SubstitutionOpen. 
    */
    if (xcon_type == MS_XCON_TYPE_LOCAL_PLAYBACK)
    {
	p_params->is_substitution = XTRUE;
	XDEBUG_TRACE1_1("-MS_API- Hack for dynamic testing - "
			"changing local playback to substitution, xcon=%d.",
			xcon);
    }
#endif /* HIJACK_PLAYBACK_CHAIN_TO_SUBSTITUTION */

#ifdef HIJACK_PB_CHAIN_TO_STREAM_FROM_NETWORK
    /* @hack to check the new connection type */
    if (xcon_type == MS_XCON_TYPE_STREAM_FROM_NETWORK)
    {
	/* the cm connection should arrive to us via a new network_src_locator */
	p_params->cm_connection.cm_connection = 0xc0ffee;
	p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_CM_CONNECTION;
	
	p_params->connection_type = E_ITEM_CONNECTION_TYPE_HTTP;
	p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_CONNECTION_TYPE;
	
	XDEBUG_TRACE1_0("adding item param of url source (and offset)");
	p_params->source.path_source.p_path = src_buf;
	strncpy(p_params->source.path_source.p_path, URL_STRING, sizeof(URL_STRING));
	p_params->source.path_source.p_path[sizeof(URL_STRING)] = '\0';  /* null terminate */
	p_params->source.path_source.offset64 = URL_OFFSET;
	p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_PATH_SOURCE;
    }
#endif /* HIJACK_PB_CHAIN_TO_STREAM_FROM_NETWORK */

    /* @hack to check the new connection type */
    if (xcon_type == MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER)
    {
/* 	/\* the cm connection should arrive to us via a new network_src_locator *\/ */
/* 	p_params->cm_connection.cm_connection = 0xc0ffee; */
/* 	p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_CM_CONNECTION; */
	
#if defined(ENABLE_STREAM_FROM_NETWORK) || defined(ENABLE_STREAM_TO_NETWORK) || defined(ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK)
	p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;
	p_params->net_descriptors.network_layer_type = E_NETWORK_LAYER_TYPE_FLM;
	p_params->net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_NETWORK_LAYER_TYPE;
#endif	
	/*in this xcon type we always use this item param - sometimes it is 0 */
        p_params->params_bit_mask |= E_ITEM_PARAM_TYPE_POSITION;
    }

#if(defined(HIJACK_REC_CHAIN_TO_PB_TO_NETWORK) || defined(HIJACK_REC_CHAIN_TO_LIVE_TO_NETWORK))

    /* @hack to insert fake parameters */
    if ((xcon_type == MS_XCON_TYPE_PLAYBACK_TO_NETWORK) || (xcon_type == MS_XCON_TYPE_LIVE_TO_NET))
    {
		p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;
		p_params->net_descriptors.cm_connection = 0xc0ffee;
		p_params->net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_CM_CONNECTION;
	
    	p_params->source.file_source.p_file_name = p_params->dest.file_dest.p_file_name;
    	p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_FILE_SOURCE;
    	p_params->params_bit_mask &= ~(uint32_t)E_ITEM_PARAM_TYPE_FILE_DEST;

    	p_params->pos.type = MS_POSITION_TYPE_BY_TIME;
    	p_params->pos.from_where = MS_REF_POINT_START;
    	XI64SetLong(&p_params->pos.time_pos, 0, 0);
    	p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_POSITION;

		p_params->net_descriptors.network_layer_type = E_NETWORK_LAYER_TYPE_HTTP;
		p_params->net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_NETWORK_LAYER_TYPE;
   }
#endif

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
        MS_ASSERT_ZERO("open item failed");
#ifdef MULTI_CLIENT_PATCH
        if (PDL_NfyState && xcon == PDL_XCONN)
        {
            PDL_NfyState(xcon, ms_status, MS_ITEM_ERROR);
        } else
#endif /* MULTI_CLIENT_PATCH */
        if (NfyState)
        {
             NfyState(xcon, ms_status, MS_ITEM_ERROR);
        }
    }
}

/*===========================================================================*/
void MS_MOR::PrepareItem(XCONNECTION     xcon, const char *item_ext_info)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_PrepareItem");
    char              *src_buf;
    MS_REQUEST         req;
    ITEM_PARAMS       *p_params;
    MS_STATUS          ms_status = MS_STATUS_OK;
    int prepare_level = 0;

#ifdef HIJACK_ABR
    char prepare_item_ext_info[] = "level=\"1\" packet_size=\"188\" from_where=\"begin\" speed=\"1000\" start_pos=\"0\"";
    if(IsInAbrLive == XTRUE)
    {
	/* assert that should make sure the extended info is of reasonable size */
	XDEBUG_ASSERT(strlen(prepare_item_ext_info) < MAX_EXTENDED_INFO_LENGTH);
	XDEBUG_TRACE1_0("in ms_PrepareItem hijack\n");
    }
    else
    {
	/* assert that should make sure the extended info is of reasonable size */
	XDEBUG_ASSERT(strlen(item_ext_info) < MAX_EXTENDED_INFO_LENGTH);
    }    
    
    ParsePrepareLevel(prepare_item_ext_info,
		      &prepare_level);
    
#else
    /* assert that should make sure the extended info is of reasonable size */
    XDEBUG_ASSERT(strlen(item_ext_info) < MAX_EXTENDED_INFO_LENGTH);
    
    ParsePrepareLevel(item_ext_info,
		      &prepare_level);
    
#endif

    /* for now only levels 1 and 2 are supported */
    if((prepare_level != MS_FIRST_PREPARE_LEVEL) && (prepare_level != MS_SECOND_PREPARE_LEVEL))
    {
	ms_status = MS_STATUS_ERROR;
	XERR_GO(ms_status == MS_STATUS_OK);	
    }
    
    XDEBUG_TRACE1_3("-MS_API- xcon = %d, level=%d,item+ext_info = '%s'\n", xcon,prepare_level,  item_ext_info);
    
    memset((void*)&req, 0, sizeof(req));
    
    req.tag = E_MS_REQ_PREPARE_ITEM;
    req.params.prepare_item.xcon = xcon;
    req.params.prepare_item.level = prepare_level;
    p_params = &req.params.prepare_item.item_param;
    
    /* alocating param bufer and parse params should be exeute only for prepare level 1*/
    if(prepare_level == MS_FIRST_PREPARE_LEVEL)
    {
    /* allocate memory for item param data structure */
	ms_status = MS_COMMON::AllocItemParamBuf(
	    xcon,
	    &p_params->dest.file_dest.p_file_name,
	    &src_buf,    
	    &p_params->ft_info.data.http_url.url,
	    XFALSE, /* no support for DLNA stuff */
	    (char**)XNULL);
	
	XERR_GO(ms_status == MS_STATUS_OK);
        
#ifdef HIJACK_ABR
	if(IsInAbrLive == XTRUE)
	{
	    ParseParams(prepare_item_ext_info, p_params, src_buf);
	}
	else
	{
	    ParseParams(item_ext_info, p_params, src_buf);
	}    
#else
	ParseParams(item_ext_info, p_params, src_buf);
#endif       
	
	/* validate that the initial position that was given is only 0 from begin */
	if ((p_params->params_bit_mask & E_ITEM_PARAM_TYPE_POSITION) &&
	    ((p_params->pos.from_where != MS_REF_POINT_START) || 
	     (!XI64Equal0(&p_params->pos.time_pos))))
	{
	    XDEBUG_ERR1_3("Position [%d, %lu] from %d is not supported! "
			  "support only position 0 from begin!",
			  MSUTILS::XI64Hi(&p_params->pos.time_pos),
			  MSUTILS::XI64Low(&p_params->pos.time_pos),
			  p_params->pos.from_where);
	    MS_ASSERT("given position in prepare not supported! support only 0 and begin!");
	}
    }
    else /* prepare level 2, we'll parse only the DRM params */
    {
#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
	ParseDrmParams(item_ext_info, p_params);
#endif
    }
    
    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
        MS_ASSERT_ZERO("prepare item failed");
#ifdef MULTI_CLIENT_PATCH
        if (PDL_NfyState && xcon == PDL_XCONN)
        {
            PDL_NfyState(xcon, ms_status, MS_ITEM_ERROR);
        } else
#endif /* MULTI_CLIENT_PATCH */
        if (NfyState)
        {
            NfyState(xcon, ms_status, MS_ITEM_ERROR);
        }
    }
}

/*===========================================================================*/
MS_STATUS MS_MOR::ItemConfigComponent (
    XCONNECTION        	              xcon,
    MS_COMPONENT_CONFIG_OPERATION     operation,
    MS_COMPONENT_TYPE  	              component,
    MS_COMPONENT_ENCODING_TYPE        enc_type)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_ItemConfigComponent");
    MS_REQUEST         req;

    XDEBUG_TRACE1_4("-MS_API- xcon = %d, operation=%d, component=%d, enc_type=%d", 
		    xcon, 
		    operation,
		    component, 
		    enc_type);

    req.tag = E_MS_REQ_ITEM_CONFIG_COMPONENT;
    req.params.item_config_component.xcon = xcon;
    req.params.item_config_component.operation = operation;
    req.params.item_config_component.component = component;
    req.params.item_config_component.enc_type = enc_type;

    /* this API is deprecated. It is only in use in order to 
       keep support older Clients / Drivers versions. 
       In this case, the pid is not available from the client, 
       so we set an invalid pid (older drivers doesnt require it) */
    req.params.item_config_component.pid = MS_INVALID_PID;

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));

    return MS_STATUS_OK;
}

/*===========================================================================*/
MS_STATUS MS_MOR::ItemConfigComponentEx (
    XCONNECTION        	              xcon,
    MS_COMPONENT_CONFIG_OPERATION     operation,
    MS_COMPONENT_TYPE  	              component,
    MS_COMPONENT_PARAMS_BAG          *p_component_params_bag)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_ItemConfigComponentEx");
    MS_REQUEST         req;

#ifdef HIJACK_CONNECTION_FOR_TESTING
    
    /* 
       with the current SHIM it is not possible to get playback running
       unless you work with video/audio. Therefore they only 
       way to check streaming without AV is not hijack config and 
       control component and return immediately 
    */
    if (ms_test_should_hijack_playback && !ms_test_enable_av)
    {
	SendNfyConfigComponent(xcon, operation, component, MS_STATUS_OK);
	return MS_STATUS_OK;
    }

#endif

    XDEBUG_TRACE1_6("-MS_API- xcon=%d, operation=%d, component=%d, "
		    "params_bag: bitmask=0x%x, enc_type=%d, pid=0x%x.",
		    xcon, 
		    operation,
		    component, 
		    (p_component_params_bag ? 
		     p_component_params_bag->available_params_bitmask : 0xFFFF),
		    (p_component_params_bag ? 
		     p_component_params_bag->enc_type : MS_COMPONENT_ENC_TYPE_INVALID),
		    (p_component_params_bag ? 
		     p_component_params_bag->pid : MS_INVALID_PID));

    req.tag = E_MS_REQ_ITEM_CONFIG_COMPONENT;
    req.params.item_config_component.xcon = xcon;
    req.params.item_config_component.operation = operation;
    req.params.item_config_component.component = component;
    /* Initiate the optional params with default values. 
       If the params bag include other valid values, it will be overidden later */
    req.params.item_config_component.enc_type = MS_COMPONENT_ENC_TYPE_INVALID;
    req.params.item_config_component.pid = MS_INVALID_PID;

    /* Allow NULL p_component_params_bag.
       In this case, the default values will remain to the optional params */
    if (p_component_params_bag != NULL)
    {
	/* validate the params bitmask. In release mode, we can continue to 
	   run with default values.. (until a real error occurs somewhere) */
	MS_ASSERT((p_component_params_bag->available_params_bitmask >=
		   MS_COMPONENT_PARAM_TYPE_NONE) &&
		  (p_component_params_bag->available_params_bitmask <
		   MS_COMPONENT_PARAM_TYPE_LAST));

	if ((p_component_params_bag->available_params_bitmask & 
	     MS_COMPONENT_PARAM_TYPE_ENC_TYPE) != 0)
	{
	    req.params.item_config_component.enc_type = p_component_params_bag->enc_type;
	}
	
	if ((p_component_params_bag->available_params_bitmask & 
	     MS_COMPONENT_PARAM_TYPE_PID) != 0)
	{
	    req.params.item_config_component.pid = p_component_params_bag->pid;
	}
    }

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));

    return MS_STATUS_OK;
}

/*===========================================================================*/
MS_STATUS MS_MOR::ItemControlComponent (XCONNECTION         xcon,
					   XBOOL               is_enabled,
					   MS_COMPONENT_TYPE   component)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_ItemControlComponent");
    MS_REQUEST         req;

#ifdef HIJACK_CONNECTION_FOR_TESTING
    
    /* 
       with the current SHIM it is not possible to get playback running
       unless you work with video/audio. Therefore they only 
       way to check streaming without AV is not hijack config and 
       control component and return immediately 
    */
    if (ms_test_should_hijack_playback && !ms_test_enable_av)
    {
	SendNfyControlComponent(xcon, is_enabled, component, MS_STATUS_OK);
	return MS_STATUS_OK;
    }

#endif

    XDEBUG_TRACE1_3("-MS_API- xcon = %d, is_enabled=%d, component=%d", 
		    xcon, 
		    is_enabled,
		    component);

    req.tag = E_MS_REQ_ITEM_CONTROL_COMPONENT;
    req.params.item_control_component.xcon = xcon;
    req.params.item_control_component.is_enabled = is_enabled;
    req.params.item_control_component.component = component;

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));

    return MS_STATUS_OK;
}


/*===========================================================================*/
void MS_MOR::RunItem (XCONNECTION xcon)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_RunItem ");
    MS_REQUEST req;
	    
    XDEBUG_TRACE1_1("-MS_API- xcon = %d", xcon);		
    req.tag = E_MS_REQ_RUN_ITEM;
    req.params.run_item.xcon = xcon;
    
    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));
}

/*===========================================================================*/
void MS_MOR::StopItem (XCONNECTION xcon)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_StopItem");
    MS_REQUEST req;
    XDEBUG_TRACE1_1("-MS_API- xcon = %d", xcon);

    req.tag = E_MS_REQ_STOP_ITEM;
    req.params.stop_item.xcon = xcon;

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));
}
/*===========================================================================*/
void MS_MOR::FreeItem(XCONNECTION xcon, const char *item_ext_info)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FreeItem");
    MS_REQUEST         req;
    MS_STATUS          ms_status = MS_STATUS_OK;
    int free_level = 0;

    /* assert that should make sure the extended info is of reasonable size */
    XDEBUG_ASSERT(strlen(item_ext_info) < MAX_EXTENDED_INFO_LENGTH);
    
    ParsePrepareLevel(item_ext_info,
		      &free_level);
    
    XDEBUG_TRACE1_3("-MS_API- xcon = %d, level=%d, item_ext_info='%s'\n",
		    xcon,free_level,
		    item_ext_info);
    
    /* for now only level 1 is supported */
    if(free_level != MS_FIRST_PREPARE_LEVEL)
    {
	XDEBUG_ERR1_1("invalid prepare level=%d",free_level);
	ms_status = MS_STATUS_ERROR;
	XERR_GO(ms_status == MS_STATUS_OK);	
    }
    /* create a request and send to event manager thread  */
    memset((void*)&req, 0, sizeof(req));
    req.tag = E_MS_REQ_FREE_ITEM;
    req.params.free_item.xcon = xcon;
    req.params.free_item.level = free_level;
    
    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
        MS_ASSERT_ZERO("free item failed");
        if (NfyState)
        {
            NfyState(xcon, ms_status, MS_ITEM_ERROR);
        }
    }
    
}

/*===========================================================================*/
void MS_MOR::CloseItem(XCONNECTION  xcon)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_CloseItem");
    MS_REQUEST req;

    XDEBUG_TRACE1_1("-MS_API- xcon = %d", xcon);

#ifdef HIJACK_ABR    
    if(IsInAbrLive == XTRUE)
    {
	/* marking that we're not in ABR_live anymore, so from now on we'll not behave like in ABR hijack */
	IsInAbrLive = XFALSE;
    }
#endif
    
    req.tag = E_MS_REQ_CLOSE_ITEM;
    req.params.close_item.xcon = xcon;

    /* Ohad - WE need to ensure that the memoty have been allocated is not in use
       while event manager closing the connection */
    MS_COMMON::FreeItemParamBuf(xcon);

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));
}

/*===========================================================================*/
void MS_MOR::AdvanceFrames(XCONNECTION    xcon,
			      XBOOL          isForward,
			      XULONG         numberOfFrames)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_AdvanceFrames");
    MS_REQUEST req;

    XDEBUG_TRACE1_3("-MS_API- xcon = %d, isForward = %s, numberOfFrames = %lu",
		    xcon, XBOOL_TO_STRING(isForward), numberOfFrames);

    req.tag = E_MS_REQ_ADVANCE_FRAMES;
    req.params.advance_frames.xcon = xcon;
    req.params.advance_frames.isForward = isForward;
    req.params.advance_frames.numberOfFrames = numberOfFrames;

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));
}

/*===========================================================================*/
MS_STATUS MS_MOR::CreateItemMonitor(XCONNECTION           xcon,
				       MSNFY_MonitorEvent    callback,
				       MS_MONITOR_REQUEST   *pMonitorRequest,
				       XULONG               *pMonitorId)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_CreateItemMonitor");

    int         i;
    MS_STATUS   ms_status = MS_STATUS_OK;

    /* validate in params */
    MS_ASSERT(callback != NULL && pMonitorRequest != NULL && pMonitorId != NULL);

    /* this debug assumes certain structure, beware.. */
    XDEBUG_TRACE1_7("xcon = %d, pMonitorRequest->type=%s, min=%d min_defined=%d, max=%d max_defined=%d, data=%u",
		    xcon,
		    (pMonitorRequest->type==MS_MONITOR_TYPE_NFY_PROGRESS_IN_POSITION
		     ? "PROGRESS_IN_POSITION" : "PROGRESS_IN_BYTES"),
		    pMonitorRequest->min_time_between_notifications,
		    pMonitorRequest->is_min_time_defined,
		    pMonitorRequest->max_time_between_notifications,
		    pMonitorRequest->is_max_time_defined,
		    pMonitorRequest->data.notify_msec_position_change);

    /* validate that the monitor request is valid input */
    MS_ASSERT(IsMonitorRequestValid(pMonitorRequest) == XTRUE);   

    /* find a free client */
    MS_PORT_AcquireSemaphore(MonitorsDatabaseSem);

    for (i=0; i<MAX_MONITOR_CLIENTS; ++i)
    {
	if (MonitorClients[i].monitorId == 0)
	{
	    MonitorClients[i].xcon = xcon;
	    MonitorClients[i].callback = callback;
	    memcpy (&MonitorClients[i].monitorRequest,
		    pMonitorRequest, 
		    sizeof(MS_MONITOR_REQUEST));
	    GenerateUniqueMonitorID(i, pMonitorId);
	    MonitorClients[i].monitorId = *pMonitorId;
	    XDEBUG_TRACE1_2("-MS_API- keeping new monitor at %d, monitorId=%d",
			    i, MonitorClients[i].monitorId);
	    break;
	}
    }
    
    MS_PORT_ReleaseSemaphore(MonitorsDatabaseSem);

    /* make sure we found a free place for new client */
    if (i >= MAX_MONITOR_CLIENTS)
    {
	*pMonitorId = 0;
	MS_ASSERT_ZERO("TOO MANY MONITOR CLIENTS!");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

XDEBUG_EXIT_POINT:

    XDEBUG_TRACE1_1("-MS_API- returning status %s", MS_COMMON::StatusToString(ms_status));
    return (ms_status);
}

/*===========================================================================*/
void MS_MOR::StartItemMonitor (XULONG             monitorId)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_StartItemMonitor");
    MS_REQUEST req;

    XDEBUG_TRACE1_1("-MS_API- monitorId=%d", monitorId);

    req.tag = E_MS_REQ_START_MONITOR; 
    req.params.monitor.monitorId = monitorId;
    
    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));
}

/*===========================================================================*/
void MS_MOR::StopItemMonitor (XULONG             monitorId)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_StopItemMonitor");    
    MS_REQUEST req;

    XDEBUG_TRACE1_1("-MS_API- monitorId=%d", monitorId);

    req.tag = E_MS_REQ_STOP_MONITOR; 
    req.params.monitor.monitorId = monitorId;
    
    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));
}

/*===========================================================================*/
MS_STATUS MS_MOR::DestroyItemMonitor (XULONG             monitorId)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_DestroyItemMonitor");

    MS_STATUS    ms_status = MS_STATUS_OK;

    /* find this monitor ID */
    MS_PORT_AcquireSemaphore(MonitorsDatabaseSem);

    /* validate monitor ID */
    if (monitorId == 0)
    {
	MS_ASSERT_ZERO("invalid monitor id to destroy");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    /* we do NOT verify now that the monitor was stopped (as it involves item) */

    /* make sure we can find the monitor */
    if (EXTRACT_MONITOR_INDEX_FROM_MONITOR_ID(monitorId) >= 
	MAX_MONITOR_CLIENTS)
    {
	MS_ASSERT_ZERO("cannot find monitor");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    XDEBUG_TRACE1_2("-MS_API- destroying monitor with id %d at index %d",
		    monitorId, 
		    EXTRACT_MONITOR_INDEX_FROM_MONITOR_ID(monitorId));

    memset (&MonitorClients[EXTRACT_MONITOR_INDEX_FROM_MONITOR_ID(monitorId)],
	    0,
	    sizeof (MS_MONITOR_CLIENT));

XDEBUG_EXIT_POINT:

    MS_PORT_ReleaseSemaphore(MonitorsDatabaseSem);

    XDEBUG_TRACE1_1("-MS_API- returning status %s", MS_COMMON::StatusToString(ms_status));
    return (ms_status);   
}

/*===========================================================================*/
void MS_MOR::GetXConInfo(XCONNECTION   xcon)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_GetXConInfo");
    MS_REQUEST req;

    XDEBUG_TRACE1_1("-MS_GET_API- xcon = %d", xcon);

    req.tag = E_MS_REQ_GET_INFO;
    req.params.get_info.xcon = xcon;

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));
}

/*===========================================================================*/
void MS_MOR::SetSpeed(XCONNECTION    xcon,
                         XLONG          speed)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_SetSpeed");
    MS_REQUEST req;
    XBOOL is_rewind = XFALSE;

#ifdef HIJACK_CONNECTION_FOR_TESTING
    if(HijackSetSpeedIfNeeded(xcon,speed) == XTRUE)
    {
	return;
    }
#endif

    if(speed < 0)
    {
	is_rewind = XTRUE;
    }
    XDEBUG_TRACE1_3("-MS_API- xcon = %d, speed = %s%d", 
		    xcon, 
		    is_rewind ? "REW" : "FF",
		    speed);

    req.tag = E_MS_REQ_SET_SPEED;
    req.params.set_speed.xcon = xcon;
    req.params.set_speed.speed = speed;

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));
}


/*===========================================================================*/
void MS_MOR::GetSpeed(XCONNECTION   xcon)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_GetSpeed");
    MS_REQUEST req;

    XDEBUG_TRACE1_1("-MS_GET_API- xcon = %d", xcon);

    req.tag = E_MS_REQ_GET_SPEED;
    req.params.get_speed.xcon = xcon;

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));
}


/*===========================================================================*/
void MS_MOR::SetPosition(XCONNECTION     xcon,
                            MS_POSITION     position)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_SetPosition");
    MS_REQUEST  req;

    XDEBUG_TRACE1_3("-MS_API- xcon = %d, position.fromWhere = %d,"
		    "position.offset = %d", xcon, position.fromWhere,
		    position.offset);

    req.tag = E_MS_REQ_SET_POSITION;
    req.params.set_pos.xcon = xcon;
    req.params.set_pos.pos = position;

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));
}


/*===========================================================================*/
void MS_MOR::GetPosition(XCONNECTION  xcon)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_GetPosition");
    MS_REQUEST req;

    XDEBUG_TRACE1_1("-MS_GET_API- xcon = %d", xcon);

    req.tag = E_MS_REQ_GET_POSITION;
    req.params.get_pos.xcon = xcon;

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));
}

MS_STATUS MS_MOR::GetDuration(XCONNECTION  xcon)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_GetDuration");
    MS_REQUEST req;

    XDEBUG_TRACE1_1("-MS_GET_API- xcon = %d", xcon);

    MS_ASSERT(NfyDuration != NULL);

    req.tag = E_MS_REQ_GET_DURATION;
    req.params.get_dur.xcon = xcon;

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));

    return MS_STATUS_OK;
}

/*===========================================================================*/
void MS_MOR::GetFileTransferInfo(XCONNECTION                 xcon,
				    MS_FILE_TRANSFER_INFO_TYPE  request_type)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_GetFileTransferInfo");
    MS_REQUEST req;

    XDEBUG_TRACE1_2("-MS_GET_API- xcon = %d, type=%s", 
		    xcon,
		    FileTransferInfoRequestTypeToString(request_type));

    /* the item info API is currently available only for PDL
       connections, to get conn info */
    MS_ASSERT(xcon == PDL_XCONN);

    MS_ASSERT((request_type > MS_FILE_TRANSFER_INFO_TYPE_INVALID) &&
	      (request_type < MS_FILE_TRANSFER_INFO_TYPE_LAST));

    req.tag = E_MS_REQ_GET_FILE_TRANSFER_INFO;

    req.params.ft_info.xcon = xcon;
    req.params.ft_info.ft_info_type = request_type;

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));
}

/*===========================================================================*/
void MS_MOR::SetBitrate(XCONNECTION  xcon,
			   XULONG      	sample_interval_window,
			   XULONG  	bps_bitrate,
			   XULONG       granularity_quantum)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_Set_Bitrate");
    MS_REQUEST         req;   

    XDEBUG_TRACE1_4("-MS_API- xcon = %d, window = %d, bps_bitrate = %d, "
		    "granularity_quantum = %d.",
                    xcon, sample_interval_window, bps_bitrate, granularity_quantum);
    
    memset((void*)&req, 0, sizeof(req));

    req.tag = E_MS_REQ_SET_BITRATE;
    req.params.set_bitrate.xcon = xcon;
    req.params.set_bitrate.sample_interval_window = sample_interval_window;
    req.params.set_bitrate.bps_bitrate = bps_bitrate;
    req.params.set_bitrate.granularity_quantum = granularity_quantum;

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));
}

/*===========================================================================*/
void MS_MOR::GetBitrate(XCONNECTION     xcon)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_GetBitRate");
    MS_REQUEST req;

    XDEBUG_TRACE1_1("-MS_GET_API- xcon = %d", xcon);

    req.tag = E_MS_REQ_GET_BITRATE;
    req.params.get_pos.xcon = xcon;

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));
}

/*---------------------------------------------------------------------------*/
void MS_MOR::PmtProcessingComplete(XCONNECTION xcon)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_PmtProcessingComplete");
    MS_REQUEST req;
    XDEBUG_TRACE1_1("-MS_API- xcon = %d", xcon);

    req.tag = E_MS_REQ_PMT_PROCESSINS_DONE;
    req.params.pmt_processing_done.xcon = xcon;
    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));
}

/*---------------------------------------------------------------------------*/
void MS_MOR::UpdateMulticastAddresses (XCONNECTION           xcon,
				       MS_MULTICAST_ACTION   action,
				       MS_MULTICAST_ADDR*    group_addr_array,
				       unsigned int          addr_array_size,
				       unsigned short        port)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("UpdateMulticastAddresses");
    MS_STATUS  ms_status = MS_STATUS_OK;

#ifdef ENABLE_UDP_CLIENT
    MS_REQUEST         req;   
    MS_MULTICAST_REQUEST* p_multicast_req;

    XDEBUG_TRACE1_4("-MS_API- xcon = %d, action = %d, addr_array_size = %d, port=%d", xcon, action, addr_array_size,port);

    /* MS_COMMON_AllocItemBuf also allocated multicast-request buffer (on MS_OpenItem) */
    ms_status = MS_COMMON::GetMulticastReqAllocatedBuf(xcon, &p_multicast_req);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* if a valid multicast request is already cached, reject this request */
    if (p_multicast_req->action != MS_MULTICAST_ACTION_INVALID)
    {
	MS_ASSERT_ZERO("A previous multicast request is currently executed!");
	XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
    }
    
    
    memset(p_multicast_req,0,sizeof(MS_MULTICAST_REQUEST));
    /* copy params into static multicast-request */
    p_multicast_req->action = action;
    memcpy(p_multicast_req->addr_array, group_addr_array, sizeof(MS_MULTICAST_ADDR) * addr_array_size);
    p_multicast_req->addr_array_size = addr_array_size;
    p_multicast_req->port = port;

    /* send a request to event-mgr, including a pointer to the static request's data */
    req.tag = E_MS_REQ_UPDATE_MULTICAST;
    req.params.update_multicast.xcon = xcon;
    req.params.update_multicast.p_data = p_multicast_req;

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, XNULL, &req, sizeof(req));

#else
    MS_ASSERT_ZERO("updating multicast is not supported in this build-profile");
    XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
#endif

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
        MS_ASSERT_ZERO("updating multicast addresses failed");
        if (NfyMulticastUpdated)
        {
            NfyMulticastUpdated(xcon, ms_status, action, group_addr_array, addr_array_size, port);
        }
    }
}

/* notification registration functions */

/* notification registration functions */


/*---------------------------------------------------------------------------*/
MS_STATUS MS_MOR::AddPmtToRecordedFile(XCONNECTION  			 xcon,
				       MS_ADD_PMT_TO_STREAM_INFO  	*p_pmt_info,
				       unsigned int 			 frequency_in_milli)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("AddPmtToRecordedFile");
    
    MS_REQUEST req;
    MS_STATUS  ms_status = MS_STATUS_OK;

    XDEBUG_TRACE1_3("-MS_API- IN xcon=%d, p_pmt_info=%p, frequency_in_milli=%lu", 
		    xcon, p_pmt_info,
		    frequency_in_milli);

    if (p_pmt_info == NULL)
    {
	MS_ASSERT_ZERO("p_pmt_info points to NULL");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    if (p_pmt_info->actual_pmt_size > MAX_PMT_SIZE)
    {
	MS_ASSERT_ZERO("given PMT size is too big");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }


    /* make sure only one caller enters this function at a time 
       ( 1. we can have more then one recording in parallel
         2. the same buffer is being used for the StoreRecordingPrivateData function) */
    MS_PORT_AcquireSemaphore(PrivateDataSem);

    /* initialize global status */
    MSGlobalStat = MS_STATUS_OK;

    /* keep the pmt data in static storage (protected by the semaphore) */
    memcpy(PmtData, p_pmt_info->pmt, p_pmt_info->actual_pmt_size);
    
    req.tag 		     	 = E_MS_REQ_ADD_PMT_TO_STREAM;
    req.params.add_pmt.xcon  	 = xcon;
    req.params.add_pmt.size  	 = p_pmt_info->actual_pmt_size;
    req.params.add_pmt.p_pmt 	 = PmtData;	/* point to static storage */
    req.params.add_pmt.pid   	 = p_pmt_info->pid;
    req.params.add_pmt.frequency = frequency_in_milli;
    
    XDEBUG_TRACE1_5("-MS_API- recording pmt params: xcon=%lu, pmt_size=%lu, p_pmt=%x, pmt_pid=%x, frequency=%d",
		    req.params.add_pmt.xcon,
		    req.params.add_pmt.size,
		    req.params.add_pmt.p_pmt,
		    req.params.add_pmt.pid,
		    req.params.add_pmt.frequency);
    
    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));
    
    XDEBUG_TRACE1_0("user blocking on semaphore");
    /* block caller until private data has been saved, this semaphore will
       be released in the function FinishedAddingStreamPMT() */
    MS_PORT_AcquireSemaphore(PrivateDataSem);
    XDEBUG_TRACE1_0("user unblocked");

    /* record global status */
    ms_status = MSGlobalStat;

    /* Allow another add pmt to stream request */
    MS_PORT_ReleaseSemaphore(PrivateDataSem);    
    
XDEBUG_EXIT_POINT:
    XDEBUG_TRACE1_2("-MS_API- OUT xcon = %d, return status = %s",
		    xcon, MS_COMMON::StatusToString(ms_status));

    return ms_status;
}

/*===========================================================================*/
MS_STATUS MS_MOR::RegisterUserContentComponentsNfy(MSNFY_UserContentComponents   func)
{
    NfyUcComponents = func;

    return MS_STATUS_OK;
}

/*===========================================================================*/
MS_STATUS MS_MOR::RegisterEncryptDataBlob(MS_EncryptDataBlob   func)
{
    EncryptDataBlobCB = func;
    
    return MS_STATUS_OK;
}

/*===========================================================================*/
MS_STATUS MS_MOR::RegisterNfyPmtToAddIsReady(MSNFY_PmtToAddIsReady   func)
{
    PmtToAddIsReadyCB = func;
    
    return MS_STATUS_OK;
}
/*===========================================================================*/
MS_STATUS MS_MOR::RegisterNfyState(MSNFY_State   func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_RegisterNfyState");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (NfyState == NULL)
    {
	NfyState = func;
	return MS_STATUS_OK;
    }
#ifdef MS_STREAM_EXPORT_SIM
    else
    {
	XDEBUG_TRACE1_0("-SP_SRV_SIM- hack - register in secund time ");
	NfyState = func;
	return MS_STATUS_OK;
    }
#endif /* MS_STREAM_EXPORT_SIM */
    XDEBUG_ERR1_0("NfyState already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/
MS_STATUS MS_MOR::RegisterNfyConfigComponent(MSNFY_ConfigComponent func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_RegisterNfyConfigComponent");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (NfyConfigComponent == NULL)
    {
	NfyConfigComponent = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("NfyConfigComponent already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/
MS_STATUS MS_MOR::RegisterNfyControlComponent(MSNFY_ControlComponent func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_RegisterNfyControlComponent");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (NfyControlComponent == NULL)
    {
	NfyControlComponent = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("NfyControlComponent already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/
MS_STATUS MS_MOR::RegisterNfySpeed(MSNFY_Speed    func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_RegisterNfySpeed");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (NfySpeed == NULL)
    {
	NfySpeed = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("NfySpeed already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/
MS_STATUS MS_MOR::RegisterNfyPosition(MSNFY_Position   func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_RegisterNfyPosition");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (NfyPosition == NULL)
    {
	NfyPosition = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("NfyPosition already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/
MS_STATUS MS_MOR::RegisterNfyDuration(MSNFY_Duration   func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("RegisterNfyDuration");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (NfyDuration == NULL)
    {
	NfyDuration = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("NfyDuration already been registered");
    return MS_STATUS_ERROR;
}

void MS_MOR::OverrideNfySpeed(MSNFY_Speed    func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_TEST_OverrideNfySpeed");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    XDEBUG_ASSERT(OrigNfySpeed == NULL);
    OrigNfySpeed = NfySpeed;
    NfySpeed = func;
}

void MS_MOR::RestoreNfySpeed(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_TEST_RestoreNfySpeed");
    XDEBUG_TRACE1_0("-MS_API- ");
    NfySpeed = OrigNfySpeed;
    OrigNfySpeed = NULL; 
}


void MS_MOR::OverrideNfyPosition(MSNFY_Position   func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_TEST_OverrideNfyPosition");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    XDEBUG_ASSERT(OrigNfyPosition == NULL);

    XDEBUG_ASSERT(OrigNfyPosition == NULL);
    OrigNfyPosition = NfyPosition;
    NfyPosition = func;
}

void MS_MOR::RestoreNfyPosition(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_TEST_RestoreNfyPosition");
    XDEBUG_TRACE1_0("-MS_API- ");
    NfyPosition = OrigNfyPosition;
    OrigNfyPosition = NULL; 
}

void MS_MOR::OverrideNfyState(MSNFY_State   func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_TEST_OverrideNfyState");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    XDEBUG_ASSERT(OrigNfyState == NULL);

    OrigNfyState = NfyState;
    NfyState = func;
}

void MS_MOR::RestoreNfyState(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_TEST_RestoreNfyPosition");
    XDEBUG_TRACE1_0("-MS_API- ");
    NfyState = OrigNfyState;
    OrigNfyState = NULL; 
}

void MS_MOR::OverrideNfyControlComponent(MSNFY_ControlComponent   func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_TEST_OverrideNfyControlComponent");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    XDEBUG_ASSERT(OrigNfyControlComponent == NULL);

    OrigNfyControlComponent = NfyControlComponent;
    NfyControlComponent = func;
}

void MS_MOR::RestoreNfyControlComponent(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_TEST_RestoreNfyControlComponent");
    XDEBUG_TRACE1_0("-MS_API- ");
    NfyControlComponent = OrigNfyControlComponent;
    OrigNfyControlComponent = NULL; 
}

void MS_MOR::OverrideNfyConfigComponent(MSNFY_ConfigComponent   func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_TEST_OverrideNfyConfigComponent");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    XDEBUG_ASSERT(OrigNfyConfigComponent == NULL);

    OrigNfyConfigComponent = NfyConfigComponent;
    NfyConfigComponent = func;
}

void MS_MOR::RestoreNfyConfigComponent(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_TEST_RestoreNfyConfigComponent");
    XDEBUG_TRACE1_0("-MS_API- ");
    NfyConfigComponent = OrigNfyConfigComponent;
    OrigNfyConfigComponent = NULL; 
}

/*===========================================================================*/
MS_STATUS MS_MOR::RegisterNfyBitRate(MSNFY_BitRate    func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_RegisterNfyBitrate");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (NfyBitRate == NULL)
    {
	NfyBitRate = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("NfyBitrate already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/
MS_STATUS MS_MOR::RegisterNfyFramesAdvanced(MSNFY_FramesAdvanced  func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_RegisterNfyFramesAdvanced");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (NfyFramesAdvanced == NULL)
    {
	NfyFramesAdvanced = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("NfyFramesAdvanced already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/
MS_STATUS MS_MOR::RegisterNfyXConInfo(MSNFY_XConInfo  func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_RegisterNfyXConInfo");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (NfyXConInfo == NULL)
    {
	NfyXConInfo = func;
	return MS_STATUS_OK;
    }
    XDEBUG_ERR1_0("NfyXConInfo already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/
MS_STATUS MS_MOR::RegisterNfyPrivateData(MSNFY_PrivateData   func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_RegisterNfyPrivateData");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (NfyPrivateData == NULL)
    {
	NfyPrivateData = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("NfyPrivateData already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/
MS_STATUS MS_MOR::RegisterNfyPrivateDataex(MSNFY_PrivateDataEx   func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_RegisterNfyPrivateDataex");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (NfyPrivateDataEx == NULL)
    {
	NfyPrivateDataEx = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("NfyPrivateDataEx already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/
MS_STATUS MS_MOR::RegisterNfyEOF(MSNFY_EOF   func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_RegisterNfyEOF");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (NfyEof == NULL)
    {
	NfyEof = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("NfyEOF already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/
MS_STATUS MS_MOR::RegisterNfyItemEvent(MSNFY_ItemEvent   func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_RegisterNfyItemEvent");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (NfyItemEvent == NULL)
    {
	NfyItemEvent = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("NfyItemEvent already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/
MS_STATUS MS_MOR::RegisterNfyPmtProcessingComplete(MSNFY_PmtProcessingComplete   func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_RegisterNfyPmtProcessingComplete");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (NfyPmtProcessingComplete == NULL)
    {
	NfyPmtProcessingComplete = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("NfyPmtProcessingComplete already been registered");
    return MS_STATUS_ERROR;
}

MS_STATUS MS_MOR::RegisterNfyMultcast(MSNFY_Multicast    func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_RegisterNfyMultcast");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (NfyMulticastUpdated == XNULL)
    {
	NfyMulticastUpdated = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("NfyMulticastUpdated already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/


#ifdef MULTI_CLIENT_PATCH
/*===========================================================================*/
MS_STATUS MS_MOR::PDL_RegisterNfyState(MSNFY_State   func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_PDL_RegisterNfyState");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (PDL_NfyState == NULL)
    {
	PDL_NfyState = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("PDL_NfyState already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/
MS_STATUS MS_MOR::PDL_RegisterNfyConfigComponent(MSNFY_ConfigComponent func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_PDL_RegisterNfyConfigComponent");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (PDL_NfyConfigComponent == NULL)
    {
	PDL_NfyConfigComponent = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("PDL_NfyConfigComponent already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/
MS_STATUS MS_MOR::PDL_RegisterNfyControlComponent(MSNFY_ControlComponent func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_PDL_RegisterNfyControlComponent");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (PDL_NfyControlComponent == NULL)
    {
	PDL_NfyControlComponent = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("PDL_NfyControlComponent already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/
MS_STATUS MS_MOR::PDL_RegisterNfySpeed(MSNFY_Speed    func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_PDL_RegisterNfySpeed");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (PDL_NfySpeed == NULL)
    {
	PDL_NfySpeed = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("PDL_NfySpeed already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/
MS_STATUS MS_MOR::PDL_RegisterNfyPosition(MSNFY_Position   func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_PDL_RegisterNfyPosition");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (PDL_NfyPosition == NULL)
    {
	PDL_NfyPosition = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("PDL_NfyPosition already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/
MS_STATUS MS_MOR::PDL_RegisterNfyBitRate(MSNFY_BitRate  func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_PDL_RegisterNfyBitRate");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (PDL_NfyBitRate == NULL)
    {
	PDL_NfyBitRate = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("PDL_NfyBitRate already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/
MS_STATUS MS_MOR::PDL_RegisterNfyFramesAdvanced(MSNFY_FramesAdvanced  func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_PDL_RegisterNfyFramesAdvanced");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (PDL_NfyFramesAdvanced == NULL)
    {
	PDL_NfyFramesAdvanced = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("PDL_NfyFramesAdvanced already been registered");
    return MS_STATUS_ERROR;
}
/*===========================================================================*/
MS_STATUS MS_MOR::PDL_RegisterNfyXConInfo(MSNFY_XConInfo  func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_PDL_RegisterNfyXConInfo");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (PDL_NfyXConInfo == NULL)
    {
	PDL_NfyXConInfo = func;
	return MS_STATUS_OK;
    }
    XDEBUG_ERR1_0("PDL_NfyXConInfo already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/
MS_STATUS MS_MOR::PDL_RegisterNfyPrivateData(MSNFY_PrivateData   func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_PDL_RegisterNfyPrivateData");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (PDL_NfyPrivateData == NULL)
    {
	PDL_NfyPrivateData = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("PDL_NfyPrivateData already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/
MS_STATUS MS_MOR::PDL_RegisterNfyEOF(MSNFY_EOF   func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_PDL_RegisterNfyEOF");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (PDL_NfyEof == NULL)
    {
	PDL_NfyEof = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("PDL_NfyEOF already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/
MS_STATUS MS_MOR::PDL_RegisterNfyItemEvent(MSNFY_ItemEvent   func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_PDL_RegisterNfyItemEvent");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (PDL_NfyItemEvent == NULL)
    {
	PDL_NfyItemEvent = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("PDL_NfyItemEvent already been registered");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/
MS_STATUS MS_MOR::PDL_RegisterNfyFileTransferInfo(
    MSNFY_FileTransferInfo   func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_PDL_RegisterNfyFileTransferInfo");
    XDEBUG_TRACE1_1("-MS_API- func = %p", func);

    if (PDL_NfyFileTransferInfo == NULL)
    {
	PDL_NfyFileTransferInfo = func;
	return MS_STATUS_OK;
    }

    XDEBUG_ERR1_0("PDL_NfyFileTransferInfo already been registered");
    return MS_STATUS_ERROR;
}
#endif /* MULTI_CLIENT_PATCH */

/*===========================================================================*/
MS_STATUS MS_MOR::SwitchPointDef(XCONNECTION main_asset, 
				 unsigned int from_playlist_entry_id,
				 unsigned int to_playlist_entry_id, 
				 XCONNECTION from_xcon,
				 XCONNECTION to_xcon,
				 MS_TRANSITION_POINT_DEFINITION from_transition_point, 
				 MS_TRANSITION_POINT_DEFINITION to_transition_point, 
				 MS_TRANSITION_POINT_DEFINITION main_transition_point)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_SPLICER_SwitchPointDef");
    MS_REQUEST req;

    XDEBUG_TRACE1_5("-MS_SPLICE- main_asset = %d, from entry id=%lu, to entry id=%lu, from xcon =%d, to xcon=%d", 
		    main_asset,
		    from_playlist_entry_id,
		    to_playlist_entry_id,
		    from_xcon,
		    to_xcon); 

    XDEBUG_TRACE1_3("-MS_SPLICE- from_transition_point.pts=%s,from_transition_point.pos_time=%s,from_transition_point.packet_number=%s\n",
		    XI64ToChar(&from_transition_point.pts),
		    XI64ToChar(&from_transition_point.pos_time),
		    XI64ToChar(&from_transition_point.packet_number));

    XDEBUG_TRACE1_3("-MS_SPLICE- to_transition_point.pts=%s,to_transition_point.pos_time=%s,to_transition_point.packet_number=%s\n",
		    XI64ToChar(&to_transition_point.pts),
		    XI64ToChar(&to_transition_point.pos_time),
		    XI64ToChar(&to_transition_point.packet_number));

    XDEBUG_TRACE1_3("-MS_SPLICE- main_transition_point.pts=%s,main_transition_point.pos_time=%s,main_transition_point.packet_number=%s\n",
		    XI64ToChar(&main_transition_point.pts),
		    XI64ToChar(&main_transition_point.pos_time),
		    XI64ToChar(&main_transition_point.packet_number));


    req.tag = E_MS_REQ_SWITCH_POINT_DEF;
    req.params.switch_point_def.main_asset = main_asset ; 
    req.params.switch_point_def.from_playlist_entry_id = from_playlist_entry_id ; 
    req.params.switch_point_def.to_playlist_entry_id = to_playlist_entry_id ; 
    req.params.switch_point_def.from_xcon = from_xcon ; 
    req.params.switch_point_def.to_xcon = to_xcon ; 
    req.params.switch_point_def.from_transition_point = from_transition_point ; 
    req.params.switch_point_def.to_transition_point = to_transition_point ; 
    req.params.switch_point_def.main_transition_point = main_transition_point ; 

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));
    return MS_STATUS_OK; 
} 

/*===========================================================================*/
MS_STATUS MS_MOR::SubstitutionReset(XCONNECTION main_asset)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_SPLICING_SubstitutionReset");
    MS_REQUEST req;

    XDEBUG_TRACE1_1("-MS_SPLICE- main_asset = %d", 
		    main_asset); 

    req.tag = E_MS_REQ_SUBSTITUION_RESET;
    req.params.substitution_reset.main_asset = main_asset ; 

    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));
    return MS_STATUS_OK; 
} 

MS_STATUS MS_MOR::RegisterSpliceEventsNfy(MSNFY_SpliceEventsMessages   func)
{
    NfySpliceEvents = func;

    return MS_STATUS_OK;
}
/*******************  private functions *********************************/

/******************** functions called by internal modules ******************/

#ifdef MS_ENABLE_PLAY_FROM_NON_TS
void MS_MOR::SendNfyMsUcComponents( _in_ XCONNECTION                 xcon,
				    _in_ MS_STATUS                   status,
				    _in_ MS_USER_CONTENT_COMPONENTS  *p_components)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendNfyMsUcComponents");
    NFY_MSG   msg;

    /* send message to frontend thread */
    msg.tag = E_MS_NFY_UC_COMPONENTS;
    msg.xcon = xcon;
    msg.status = status;
    msg.nfy.nfy_uc_components.components = *p_components;

    FRONTEND_CallNfyFunc(MsAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}
#endif /* MS_ENABLE_PLAY_FROM_NON_TS */

/*---------------------------------------------------------------------------*/
void MS_MOR::SendNfyState(_in_ XCONNECTION   xcon,
			       _in_ MS_STATUS     status,
			       _in_ MS_ITEM_STATE new_state)
/*!<
  \Description: An Item has changed it's state.
  \Parameters:
  \- xcon : Xcon associated with the item
  \- status : The status of the notification, MS_STATUS_OK if state change
  succeeded without problems, one of MS_STATUS_ERROR if not. An
  exception is MS_ITEM_STATE_ERROR which will always have an
  erronous status.
  \- new_state : The new state of the Item
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendNfyState");
    NFY_MSG   msg;

    XDEBUG_TRACE3_3("xcon = %lu, status = %d, new_state = %s",
		    xcon, status, ItemStateToString(new_state));

    /* send message to frontend thread */
    msg.tag = E_MS_NFY_STATE;
    msg.xcon = xcon;
    msg.status = status;
    msg.nfy.nfy_state.new_state = new_state;

    FRONTEND_CallNfyFunc(MsAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}

/*---------------------------------------------------------------------------*/
void MS_MOR::SendNfyConfigComponent(_in_ XCONNECTION                   xcon,
				    _in_ MS_COMPONENT_CONFIG_OPERATION operation,
				    _in_ MS_COMPONENT_TYPE             component,
				    _in_ MS_STATUS                     status)
/*!<
  \Description: Notifies MS client that config component was complete
  \Parameters:
  \- xcon : The xconnection that defines this item
  \- operation : The operation specified in the async call
  \- component : the component specified in the async call
  \- result : The result of the asynchronous call
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendNfyConfigComponent");
    NFY_MSG   msg;

    XDEBUG_TRACE3_4("xcon = %lu, operation = %d, component = %d, status = %s",
		    xcon, operation, component, MS_COMMON::StatusToString(status));

    msg.tag = E_MS_NFY_CONFIG_COMPONENT;
    msg.xcon = xcon;
    msg.nfy.nfy_config_component.operation = operation;
    msg.nfy.nfy_config_component.component = component;
    msg.status = status;

    FRONTEND_CallNfyFunc(MsAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}

/*---------------------------------------------------------------------------*/
void MS_MOR::SendNfyControlComponent(_in_ XCONNECTION           xcon,
				    _in_ XBOOL                  is_enabled,
				    _in_ MS_COMPONENT_TYPE      component,
				    _in_ MS_STATUS              status)
/*!<
  \Description: Notifies MS client that control component was complete
  \Parameters:
  \- xcon : The xconnection that defines this item
  \- operation : The operation specified in the async call
  \- component : the component specified in the async call
  \- result : The result of the asynchronous call
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendNfyControlComponent");
    NFY_MSG   msg;

    XDEBUG_TRACE3_4("xcon = %lu, is_enabled = %s, component = %d, status = %s",
		    xcon, XBOOL_TO_STRING(is_enabled), component, 
		    MS_COMMON::StatusToString(status));

    msg.tag = E_MS_NFY_CONTROL_COMPONENT;
    msg.xcon = xcon;
    msg.nfy.nfy_control_component.is_enabled = is_enabled;
    msg.nfy.nfy_control_component.component = component;
    msg.status = status;

    FRONTEND_CallNfyFunc(MsAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}

/*---------------------------------------------------------------------------*/
void MS_MOR::SendNfySpeed(_in_ XCONNECTION            xcon,
			       _in_ XBOOL           is_set,
			       _in_ MS_STATUS       status,
			       _in_ XLONG	    speed)
/*!<
  \Description: Notifies MS client that speed has been set or get
  \Parameters:
    \- xcon : Xcon associated with the item
    \- is_set : XTRUE if the speed has been set, XFALSE if got speed
    \- status : MS_STATUS_OK, MS_STATUS_ERROR
    \- speed :  The current speed.
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendNfySpeed");
    NFY_MSG   msg;

    XDEBUG_TRACE3_4("xcon = %lu, is_set = %s, status = %d, speed = %ld",
		    xcon, XBOOL_TO_STRING(is_set), status, speed);

    msg.tag = E_MS_NFY_SPEED;
    msg.xcon = xcon;
    msg.nfy.nfy_speed.is_set = is_set;
    msg.status = status;
    msg.nfy.nfy_speed.speed = speed;

    FRONTEND_CallNfyFunc(MsAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}

/*---------------------------------------------------------------------------*/
void MS_MOR::SendNfyPosition(_in_ XCONNECTION            xcon,
			     _in_ XBOOL           is_set,
			     _in_ MS_STATUS       status,
			     _in_ XULONG	       new_position)
/*!<
  \Description: Notifies MS client that position has been set or get
  \Parameters:
    \- xcon : Xcon associated with the item
    \- is_set : XTRUE if the speed has been set, XFALSE if got speed
    \- status : MS_STATUS_OK, MS_STATUS_ERROR
    \- new_position :  The current position.
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendNfyPosition");
    NFY_MSG   msg;

    XDEBUG_TRACE3_4("xcon = %lu, is_set = %s, status = %d, new_position = %lu",
		    xcon, XBOOL_TO_STRING(is_set), status, new_position);

    msg.tag = E_MS_NFY_POS;
    msg.xcon = xcon;
    msg.nfy.nfy_pos.is_set = is_set;
    msg.status = status;
    msg.nfy.nfy_pos.new_pos = new_position;

    FRONTEND_CallNfyFunc(MsAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}

/*---------------------------------------------------------------------------*/
void MS_MOR::SendNfyDuration(_in_ XCONNECTION            xcon,
			     _in_ MS_STATUS       status,
			     _in_ XULONG	       duration)
/*!<
  \Description: Notifies MS client the duration 
  \Parameters:
    \- xcon : Xcon associated with the item
    \- is_set : XTRUE if the speed has been set, XFALSE if got speed
    \- status : MS_STATUS_OK, MS_STATUS_ERROR
    \- duration :  The duration
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendNfyDuration");
    NFY_MSG   msg;

    XDEBUG_TRACE3_3("xcon = %lu, , status = %d, duration = %lu",
		    xcon, status, duration);

    msg.tag = E_MS_NFY_DUR;
    msg.xcon = xcon;
    msg.status = status;
    msg.nfy.nfy_dur.duration = duration;

    FRONTEND_CallNfyFunc(MsAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}


void MS_MOR::SendNfyBitRate(_in_ XCONNECTION     xcon,
			    _in_ XBOOL           is_set,
			    _in_ MS_STATUS       status,
			    _in_ XULONG	         bps_bitrate)

/*!<
  \Description: Notifies MS client that bitrate has been set or get
  \Parameters:
    \- xcon : Xcon associated with the item
    \- status : MS_STATUS_OK, MS_STATUS_ERROR
    \- new_kpbs_bitrate :  The current bitrate.
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendNfyBitRate");
    NFY_MSG   msg;

    XDEBUG_TRACE1_3("xcon = %lu, status = %d, bitrate = %lu",
		    xcon, status, bps_bitrate);

    msg.tag = E_MS_NFY_BITRATE;
    msg.xcon = xcon;
    msg.status = status;
    msg.nfy.nfy_bitrate.bps_bitrate = bps_bitrate;
    msg.nfy.nfy_bitrate.is_set=is_set;
    FRONTEND_CallNfyFunc(MsAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}

/*---------------------------------------------------------------------------*/
void MS_MOR::SendNfyFramesAdvanced(_in_ XCONNECTION  xcon,
				   _in_ MS_STATUS    status)
/*!<
  \Description: Frames have been advanced
  \Parameters:
  \- xcon : Xcon associated with the item
  \- size : number of bytes of data available
  \- p_data : pointer to the data itself
  \- p_start_packet_num: Packet number from which pmt data is valid.
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendNfyFramesadvanced");
    NFY_MSG   msg;

    XDEBUG_TRACE3_2("xcon = %lu, status = %d",
		    xcon, status);

    msg.tag = E_MS_NFY_FRAMES_ADVANCED;
    msg.xcon = xcon;
    msg.status = status;

    FRONTEND_CallNfyFunc(MsAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}

/*---------------------------------------------------------------------------*/
void MS_MOR::SendNfyXConInfo(_in_ XCONNECTION  xcon,
				  _in_ MS_STATUS    status,
				  _in_ unsigned char      packet_size)
/*!<
  \Description: Response to MS_GetXConInfo request
  \Parameters:
  \- xcon : Xcon associated with the item
  \- status : MS_STATUS_OK, MS_STATUS_ERROR
  \- packet_size : 130 or 188
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendNfyXConInfo");
    NFY_MSG   msg;

    XDEBUG_TRACE1_3("-MS_GET_API- xcon = %lu, status = %d, packet_size = %d",
		    xcon, status, packet_size);

    msg.tag = E_MS_NFY_INFO;
    msg.xcon = xcon;
    msg.nfy.nfy_info.packet_size = packet_size;
    msg.status = status;

    FRONTEND_CallNfyFunc(MsAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}

/*---------------------------------------------------------------------------*/
void MS_MOR::SendFinishedSavingPrivateData(_in_ XCONNECTION   xcon,
						_in_ MS_STATUS     status)
/*!<
  \Description: Called by the item, when private data has been saved.
  This function tells us that the frontend semaphore can be released.
  \Parameters:
  \- p_this : pointer to this item
  \- ms_status :  status of the saving.
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendFinishedSavingPrivateData");
    XDEBUG_TRACE1_1("-MS_API- xconnection = %d", xcon);

    /* this flag needs to be checked, because if pmt was saved before item was
       running it will be temporarily stored in the diskdest filter and the
       semaphore will be immediately released (long before the metadata really
       finished saving the pmt).
    */
    if (IsLocked)
    {
	/* update global status */
	MSGlobalStat = status;

	XDEBUG_TRACE3_0("un-blocking user from semaphore");
	/* release the semaphore, to unblock the user saving private data */
	MS_PORT_ReleaseSemaphore(PrivateDataSem);
	/* lower flag */
	IsLocked = XFALSE;
    }
}

/*---------------------------------------------------------------------------*/
void MS_MOR::FinishedAddingPMTToRecording(_in_ XCONNECTION   xcon,
					  _in_ MS_STATUS     status)
/*!<
  \Description: Called by the item, when the addding PMT to stream has been completed
  This function tells us that the frontend semaphore can be released.
  \Parameters:
  \- ms_status : status of the action.
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FinishedAddingPMTToRecording");
    XDEBUG_TRACE1_1("-MS_API- xconnection = %d", xcon);
    
    /* update global status */
    MSGlobalStat = status;
    
    XDEBUG_TRACE1_0("un-blocking user from semaphore");
    /* release the semaphore, to unblock the user saving private data */
    MS_PORT_ReleaseSemaphore(PrivateDataSem);
    
    SendNfyRecordingPmtBlobReady(xcon,
				 status);
    return;    
}

/*---------------------------------------------------------------------------*/
void MS_MOR::SendNfyPrivateData( _in_ XCONNECTION     	 	 xcon,
				 _in_ MS_XCON_TYPE               xcon_type, 
				 _in_ ITEM_EVENT        	*p_item_event,
				 _in_ MS_PRIVATE_DATA_TYPE 	 private_data_type)
/*!<
  \Description: Private data has been encountered during playback
  \Parameters:
  \- xcon : Xcon associated with the item
  \- size : number of bytes of data available
  \- p_data : pointer to the data itself
  \- p_start_packet_num: Packet number from which pmt data is valid.
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendNfyPrivateData");
    NFY_MSG   msg;
    /* @todo this is a static buffer */
    static char p_buf[MAX(MAX_PMT_SIZE, MAX_ECM_SIZE) +sizeof(NFY_MSG)];
    int buf_size = 0;

    switch(private_data_type)
    {
	case MS_PRIVATE_DATA_TYPE_PMT:

	    XDEBUG_TRACE1_4("xcon = %lu, size = %u, ref_high = %ld, ref_lo = %lu",
			    xcon, 
			    p_item_event->u.pmt.size,
			    MSUTILS::XI64Hi(p_item_event->u.pmt.p_start_packet_num),
			    MSUTILS::XI64Low(p_item_event->u.pmt.p_start_packet_num));

	    msg.tag 			     = E_MS_NFY_PMT;
	    msg.xcon 			     = xcon;
	    msg.xcon_type                    = xcon_type;
	    msg.nfy.nfy_pmt.size 	     = p_item_event->u.pmt.size;
	    msg.nfy.nfy_pmt.start_packet_num = *p_item_event->u.pmt.p_start_packet_num;
	           
	    /* first copy the message */
	    memcpy(p_buf, &msg, sizeof(NFY_MSG));
	    buf_size = sizeof(NFY_MSG);
	    
	    /* then copy the ECM into the buffer */
	    memcpy((p_buf+sizeof(NFY_MSG)), 
		   p_item_event->u.pmt.data, 
		   p_item_event->u.pmt.size);
	    buf_size += p_item_event->u.pmt.size;
	    
	    break;

	case MS_PRIVATE_DATA_TYPE_ECM:
	    XDEBUG_TRACE1_5("xcon = %lu, ecm_size = %u, start_packet_high = %ld, start_packet_lo = %lu, num_ecm=%d",
			    xcon, 
			    p_item_event->u.ecms.size,
			    MSUTILS::XI64Hi(p_item_event->u.ecms.p_start_packet_num),
			    MSUTILS::XI64Low(p_item_event->u.ecms.p_start_packet_num),
			    p_item_event->u.ecms.num_ecms);

	    msg.tag 			     = E_MS_NFY_ECM;
	    msg.xcon 			     = xcon;
	    msg.xcon_type                    = xcon_type;
	    msg.nfy.nfy_ecm.size 	     = p_item_event->u.ecms.size;
	    msg.nfy.nfy_ecm.start_packet_num =*p_item_event->u.ecms.p_start_packet_num;
	    msg.nfy.nfy_ecm.num_ecms         = p_item_event->u.ecms.num_ecms;
	    	    
	    /* first copy the message */
	    memcpy(p_buf, &msg, sizeof(NFY_MSG));
	    buf_size = sizeof(NFY_MSG);
	    
	    /* then copy the PMT into the buffer */
	    memcpy((p_buf+sizeof(NFY_MSG)), 
		   p_item_event->u.ecms.p_data, 
		   p_item_event->u.ecms.size);
	    buf_size += p_item_event->u.ecms.size;
	    
	    break;

	case MS_PRIVATE_DATA_TYPE_INVALID:
 	case MS_PRIVATE_DATA_TYPE_LAST:
	    MS_ASSERT("non valid data type type");
	    
    }

    /* write the entire buffer into the pipe */
    FRONTEND_CallNfyFunc(MsAPIFrontEndCallback, NULL, &p_buf, buf_size);

    /* NOTE: a sempahore is not used here because this function is called from
       the event_mgr thread which is assumed to be single */
}

/*---------------------------------------------------------------------------*/
void MS_MOR::SendNfyEOF(_in_ XCONNECTION     xcon,
			     _in_ XBOOL           is_eof)
/*!<
  \Description: Notifies MS client that edge of file was reached.
  \Parameters:
    \- xcon : Xcon associated with the item
    \- is_bof : XTRUE if end of file was reached; XFALSE if beginning of file
        was reached.
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendNfyEOF");
    NFY_MSG   msg;

    XDEBUG_TRACE3_2("xcon = %lu, is_eof = %s", xcon, XBOOL_TO_STRING(is_eof));

    msg.tag = E_MS_NFY_EOF;
    msg.xcon = xcon;
    msg.nfy.nfy_eof.is_eof = is_eof;

    FRONTEND_CallNfyFunc(MsAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}

/*---------------------------------------------------------------------------*/
void MS_MOR::SendNfyItemEvent(_in_ XCONNECTION          xcon,
			      _in_ const MS_ITEM_EVENT *p_event)
/*!<
  \Description: Notifies MS client that an item event has occured.
  THE PROCESS NEEDS TO BE RESTARTED.
  \Parameters:
  \- status : The error that occured.
  \- p_event : the event that occured.

  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendNfyItemEvent");
    NFY_MSG   msg;

    XDEBUG_TRACE3_1("xcon = %lu", xcon);

    msg.tag = E_MS_NFY_ITEM_EVENT;
    msg.xcon = xcon;
    memcpy(&msg.nfy.nfy_item_event.event, p_event, sizeof(MS_ITEM_EVENT));

    FRONTEND_CallNfyFunc(MsAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}
/*---------------------------------------------------------------------------*/
void MS_MOR::SendNfyItemMonitor(_in_ XCONNECTION          xcon,
				_in_ MSNFY_MonitorEvent   callback,
				_in_ XULONG               monitor_id,
				_in_ MS_STATUS            ms_status,
				_in_ const MS_ITEM_EVENT *p_event)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendNfyItemMonitor");
    NFY_MSG   msg;

    XDEBUG_TRACE3_1("xcon = %lu", xcon);

    msg.tag = E_MS_NFY_ITEM_MONITOR;
    msg.xcon = xcon;
    msg.status = ms_status;
    msg.nfy.nfy_item_monitor.callback = callback;
    msg.nfy.nfy_item_monitor.monitor_id = monitor_id;
    memcpy(&msg.nfy.nfy_item_monitor.event, p_event, sizeof(MS_ITEM_EVENT));

    FRONTEND_CallNfyFunc(MsAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}

/*---------------------------------------------------------------------------*/
void MS_MOR::SendNfyFileTransferInfo(_in_ XCONNECTION                  xcon,
				     _in_ MS_STATUS                    status,
				     _in_ const MS_FILE_TRANSFER_INFO *p_ft_info)
/*!<
  \Description: Notifies MS client of file transfer info.
  \Parameters:
  \- xcon : The xcon of relevant item.
  \- status : The returned status 
  \- p_ft_info : the info that was requested.

  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendNfyFileTransferInfo");
    NFY_MSG   msg;

    XDEBUG_TRACE3_1("xcon = %lu", xcon);

    msg.tag = E_MS_NFY_FILE_TRANSFER_INFO;

    msg.xcon = xcon;

#ifndef ENABLE_FT

    msg.status = MS_STATUS_NOT_IMPLEMENTED;

#else /* ENABLE_FT */
    msg.status = status;

    msg.nfy.nfy_ft_info.info.type = p_ft_info->type;
    
    if (status != MS_STATUS_OK)
    {
        XDEBUG_ERR1_2("Failed to get info for xcon %lu, status %d.",
                      xcon,   
                      status);
        MS_XERR_AB(status == MS_STATUS_OK);
    }

    switch(p_ft_info->type)
    {
	case MS_FILE_TRANSFER_INFO_TYPE_REDIRECTED_URL:
	    /* if we got here, the status is ok, so the data should
	       include the correct url info 
	       anyway make sure that the url string is null terminated before 
	       printing it to the debug */

	    /* Copy the url form the pre-allocated buffer */
	    msg.nfy.nfy_ft_info.info.data.http_url.url = p_ft_info->data.http_url.url;

	    /* Validate the the url has null termination tag */
	    msg.nfy.nfy_ft_info.info.data.http_url.url[MS_MAX_HTTP_URL_LEN-1] = '\0';
		XDEBUG_TRACE1_5("xcon=%d, status=%s, info_type=%s, "
			    "url_given:[%s], msg:[%s].",
			    msg.xcon,
			    MS_COMMON::StatusToString(msg.status),
			    FileTransferInfoRequestTypeToString(
				msg.nfy.nfy_ft_info.info.type),
			    p_ft_info->data.http_url.url,
			    msg.nfy.nfy_ft_info.info.data.http_url.url);
	    break;

	case MS_FILE_TRANSFER_INFO_TYPE_INVALID:
	case MS_FILE_TRANSFER_INFO_TYPE_LAST:
            msg.status = MS_STATUS_ERROR;
	    MS_ASSERT_ZERO("info type not supported");
	    break;
    }    

XDEBUG_EXIT_POINT:

#endif /* ENABLE_FT */

    FRONTEND_CallNfyFunc(MsAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}


/*---------------------------------------------------------------------------*/
void MS_MOR::SendNfyPmtProcessingComplete(_in_ XCONNECTION   xcon,
					  _in_ MS_STATUS     status)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendNfyPmtProcessingComplete");
    NFY_MSG   msg;

    XDEBUG_TRACE3_1("xcon = %lu", xcon);

    msg.tag    = E_MS_NFY_PMT_PROCESSING;
    msg.xcon   = xcon;
    msg.status = status;
    FRONTEND_CallNfyFunc(MsAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}

void MS_MOR::SendNfyRecordingPmtBlobReady(_in_ XCONNECTION   xcon,
					  _in_ MS_STATUS     status)
/*!<
  \Description: nfy the client that a recording omt blob is ready
  \Parameters:
  \- xcon : Xcon associated with the item
  \- status :   
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendNfyRecordingPmtBlobReady");
    NFY_MSG   msg;

    XDEBUG_TRACE1_2("xcon = %lu, status = %d",
		    xcon, 
		    status);
    
    /* send message to frontend thread */
    msg.tag = E_MS_NFY_RECORDING_PMT_BLOB_READY;
    msg.xcon = xcon;
    msg.status = status;
    
    FRONTEND_CallNfyFunc(MsAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}

/*---------------------------------------------------------------------------*/
void MS_MOR::SendNfyMulticast(_in_ XCONNECTION           xcon,
			      _in_ MS_STATUS             status,
			      _in_ MS_MULTICAST_REQUEST* p_request)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendNfyMulticast");
    NFY_MSG   msg;

    XDEBUG_TRACE3_1("xcon = %lu", xcon);

    msg.tag    = E_MS_NFY_MULTICAST_UPDATED;
    msg.xcon   = xcon;
    msg.status = status;
    msg.nfy.nfy_multicast.p_request = p_request;
    FRONTEND_CallNfyFunc(MsAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}

/*---------------------------------------------------------------------------*/
void MS_MOR::APIEventMgrCallback(EVENTMGR_NFY_DATA nfy_data)
/*!<
  \Description: This function runs on the event_mgr callback, and passes user
  requests down to the items.
  \Parameters:
  \- nfy_data  :  data specific for each request
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("APIEventMgrCallback");
    MS_REQUEST  *p_req = NULL;

    /* sanity checks */
    MS_ASSERT(nfy_data.type == E_EVENTMGR_NFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.data.nfy_requested_data.arg_size ==
	      sizeof(MS_REQUEST));

    p_req = (MS_REQUEST*)nfy_data.data.nfy_requested_data.p_arg;

    switch (p_req->tag)
    {
        case E_MS_REQ_OPEN_ITEM:
	    HandleOpenItem(&(p_req->params.open_item));
	    break;

	case E_MS_REQ_PREPARE_ITEM:
	    HandlePrepareItem(&(p_req->params.prepare_item));
	    break;

	case E_MS_REQ_GET_INFO:
	    HandleGetInfo(&p_req->params.get_info);
	    break;

	case E_MS_REQ_CLOSE_ITEM:
	    HandleCloseItem(&p_req->params.close_item);
	    break;

	case E_MS_REQ_ITEM_CONFIG_COMPONENT:
	    HandleItemConfigComponent(&p_req->params.item_config_component);
	    break;

	case E_MS_REQ_ITEM_CONTROL_COMPONENT:
	    HandleItemControlComponent(&p_req->params.item_control_component);
	    break;

	case E_MS_REQ_RUN_ITEM:
	    HandleRunItem(&p_req->params.run_item);
	    break;

	case E_MS_REQ_STOP_ITEM:
	    HandleStopItem(&p_req->params.stop_item);
	    break;

	case E_MS_REQ_FREE_ITEM:
	    HandleFreeItem(&p_req->params.free_item);
	    break;
	    
	case E_MS_REQ_SET_SPEED:
	    HandleSetSpeed(&p_req->params.set_speed);
	    break;

	case E_MS_REQ_GET_SPEED:
	    HandleGetSpeed(&p_req->params.get_speed);
	    break;

	case E_MS_REQ_SET_POSITION:
	    HandleSetPosition(&p_req->params.set_pos);
	    break;

	case E_MS_REQ_GET_POSITION:
	    HandleGetPosition(&p_req->params.get_pos);
	    break;

	case E_MS_REQ_GET_DURATION:
	    HandleGetDuration(&p_req->params.get_dur);
	    break;

	case E_MS_REQ_SET_BITRATE:
	    HandleSetBitRate(&p_req->params.set_bitrate);
	    break;

	case E_MS_REQ_GET_BITRATE:
	    HandleGetBitRate(&p_req->params.get_bitrate);
	    break;

	case E_MS_REQ_SAVE_PRIVATE_DATA:
	    HandleSavePrivateData(&p_req->params.save_pdata);
	    break;
	case E_MS_REQ_ADD_PMT_TO_STREAM:
 	    HandleAddPmtToRecordedFile(&p_req->params.add_pmt);
	    break;

	case E_MS_REQ_ADVANCE_FRAMES:
	    HandleAdvanceFrames(&p_req->params.advance_frames);
	    break;

	case E_MS_REQ_START_MONITOR:
	    HandleStartMonitor(&p_req->params.monitor);
	    break;

	case E_MS_REQ_STOP_MONITOR:
	    HandleStopMonitor(&p_req->params.monitor);
	    break;

	case E_MS_REQ_GET_FILE_TRANSFER_INFO:
	    HandleGetFileTransferInfo(&p_req->params.ft_info);
	    break;
	case E_MS_REQ_HTTP_GET_REQUEST:
/* Should be under ifdef ENABLE_STREAM_TO_NETWORK. This needs to be merged from the "HN of EVO" stream when it's ready.
       But we need to allow transcoding to compile with the ENABLE_STREAM_TO_NETWORK define till then */
#if 0 
	    HandleHttpRequestCallback(&p_req->params.http_get_request.cm_connection_id,
				      &p_req->params.http_get_request.socket_fd);
#endif
	    break;

	case E_MS_REQ_PMT_PROCESSINS_DONE:
	    HandlePmtProcessingComplete(&p_req->params.pmt_processing_done);
	    break;

	case E_MS_REQ_UPDATE_MULTICAST:
	    HandleUpdateMulticast(&p_req->params.update_multicast);
	    break;

	case E_MS_REQ_SWITCH_POINT_DEF:
#ifdef ENABLE_DYNAMIC
	    HandleSwitchPointDef(&(p_req->params.switch_point_def)); 
#endif
	    break ; 
	case E_MS_REQ_SUBSTITUION_RESET:
#ifdef ENABLE_DYNAMIC
	    HandleSubstitutionReset(p_req->params.substitution_reset.main_asset); 
#endif
	    break; 
	case E_MS_REQ_TRANSCODING_HTTP_GET:
#ifdef ENABLE_STREAM_TO_NETWORK
	    HandleTranscodingHttpRequestCallback(&p_req->params.http_get_request.socket_fd,
						 &p_req->params.http_get_request.http_server_conn);
	    break;
#endif /* ENABLE_STREAM_TO_NETWORK */
	case E_MS_REQ_TRANSCODING_PAT_PMT:
#ifdef ENABLE_EVOLUTION_TRANSCODING
/* TODO Enable this once the API is finalised. */
/* 		HandleSetContentPATandPMT(&p_req->params.transcoding_pat_pmt.xconnection, */
/* 								  &p_req->params.transcoding_pat_pmt.ms_pat_pmt); */
		break;
#endif
	case E_MS_REQ_TAG_INVALID:
	case E_MS_REQ_TAG_LAST:
	    MS_ASSERT_ZERO("unrecognized request");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void MS_MOR::HandleOpenItem(_in_ MS_REQ_OPEN_ITEM *p_open_item)
/*!<
  \Description: open the item
  \Parameters:
  \- p_open_item: pointer to open_item request
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleOpenItem");
    MS_STATUS ms_status = MS_STATUS_OK;
    ITEM_PARAMS *p_item_params = NULL;

    ITEM *p_item = NULL;

    p_item_params = &p_open_item->item_param;
#ifdef ENABLE_DYNAMIC
    SPLICER     *p_splicer = NULL; 
    if ((MS_XCON_TYPE_LOCAL_LIVE == p_open_item->xcon_type) ||
	(MS_XCON_TYPE_LOCAL_PLAYBACK == p_open_item->xcon_type))
    {
	if (p_item_params->is_substitution == XTRUE) 
	{
	    /* Open a splicer */ 
	    p_splicer = SPLICER_MGR::GetSplicerByXcon(MAIN_ASSET_XCONNECTION);  
	    if (p_splicer == XNULL) 
	    {
		MS_ASSERT_ZERO("splicer with that xcon does not exists"); 
		XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM); 
	    }

	    ms_status = p_splicer->AddItem(p_open_item->xcon, p_item_params, SplicerEventCallback); 
	    MS_XERR_AB(MS_STATUS_OK == ms_status);
	}
	else 
	{
	    ms_status = SPLICER_MGR::NewSplicer(&p_splicer);
	    MS_XERR_AB(MS_STATUS_OK == ms_status);

	    if (MS_XCON_TYPE_LOCAL_LIVE == p_open_item->xcon_type)
	    {
		ITEM_PARAMS item_params_live ;
		ITEM_ACTION_LIST     action_list ; /* the action list is needed in case that we want to start the live */
		
		new (p_splicer) SPLICER(p_open_item->xcon, p_open_item->xcon_type, p_item_params, SplicerLiveEventCallback, HandleSpliceEventsNotification); 
		
		action_list.xcon_type = MS_XCON_TYPE_LOCAL_LIVE ;
		action_list.actions_bit_map = E_ITEM_LOCAL_LIVE_ACT_RUN_LOCAL_LIVE ; 

		item_params_live.params_bit_mask = 0 ; 
		
		p_splicer->ItemDoActionList(
		    p_open_item->xcon,
		    &action_list,
		    &item_params_live,
		    StartRunLiveCallback);
	    }
	    else
	    {
		new(p_splicer) SPLICER(p_open_item->xcon, p_open_item->xcon_type, p_item_params, SplicerEventCallback, HandleSpliceEventsNotification); 
		
	    }
	}
    }
    else 
    {
#endif /* ENABLE_DYNAMIC*/
	p_item = ITEM_MGR::GetItemByXcon(p_open_item->xcon);
	if (p_item == NULL) /* item doesn't exist */
	{
	    /* allocate new item */
	    ms_status = ITEM_MGR::NewItem(&p_item);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);
	    
	    /* constuct the newly allocated Item */
	    new(p_item) ITEM( 
		p_open_item->xcon,
		p_open_item->xcon_type,
		MS_CONNECTION_ENCRYPTION_TYPE_CA,  /*this is the default encryption type, used in playback.*/
		p_item_params,
		ItemEventCallback);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);
	}
	else
	{
	    MS_ASSERT_ZERO("item with that xcon already exists");
	    XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
	}
#ifdef ENABLE_DYNAMIC
    }
#endif
XDEBUG_EXIT_POINT:
    if (ms_status == MS_STATUS_OK)
    {
	SendNfyState(p_open_item->xcon,
		     ms_status,
		     MS_ITEM_OPENED);
    }
    else 
    {
 	SendNfyState(p_open_item->xcon,
		     ms_status,
		     MS_ITEM_ERROR);
    }
}

/*---------------------------------------------------------------------------*/
void MS_MOR::HandlePrepareItem(_in_ MS_REQ_PREPARE_ITEM *p_prepare_item)
/*!<
  \Description: prepare the item
  \Parameters:
  \- p_prepare_item: pointer to prepare_item request
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePrepareItem");
    MS_STATUS ms_status = MS_STATUS_OK;
    ITEM_ACTION_LIST action_list;
    ITEM_PARAMS *p_item_params;
    
    ITEM *p_item = ITEM_MGR::GetItemByXcon(p_prepare_item->xcon);

    p_item_params = &p_prepare_item->item_param;

    if (p_item != NULL)
    {
	action_list.xcon_type = p_item->GetXconType();

	if(p_prepare_item->level == 1)
	{
	    switch (p_item->GetXconType())
	    {
		case MS_XCON_TYPE_LOCAL_PLAYBACK:
		    action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_PB_ACT_PREPARE_TO_PLAY | 
				E_ITEM_LOCAL_PB_ACT_PREPARE_MDI;
		    break;
		case MS_XCON_TYPE_STREAM_FROM_NETWORK:
		case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
		    action_list.actions_bit_map = (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_PREPARE_TO_PLAY;
		    break;
		case MS_XCON_TYPE_UDP_CLIENT:
		    action_list.actions_bit_map = 
			(uint32_t)E_ITEM_UDP_CLIENT_ACT_CONFIGURE_CLOCK_SYNC |
			(uint32_t)E_ITEM_UDP_CLIENT_ACT_PREPARE_TO_STREAM_IPTV; 
		    break;
		case MS_XCON_TYPE_UDP_TO_DEMUX:
		    action_list.actions_bit_map = 
			(uint32_t)E_ITEM_UDP_CLIENT_ACT_PREPARE_TO_STREAM_IPTV;
		    break;
		case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
		    action_list.actions_bit_map =
			(uint32_t)E_ITEM_DTT_ACT_PREAPRE;
		    break;
		case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
		    action_list.actions_bit_map =
			(uint32_t)E_ITEM_PB_TO_NET_ACT_START_BUFFERING;
		    break;
		case MS_XCON_TYPE_LIVE_TO_NET:
		    action_list.actions_bit_map = (uint32_t)E_ITEM_LIVE_TO_NET_ACT_PREPARE_TO_PLAY;
		    break;
		case MS_XCON_TYPE_CLIENT_VOD:
		    action_list.actions_bit_map =
		    (uint32_t)E_ITEM_CLIENT_VOD_ACT_PREPARE_DEVS;
		    break;
		case MS_XCON_TYPE_LOCAL_BDL_RECORD:
		    action_list.actions_bit_map =
			(uint32_t)E_ITEM_LOCAL_BDL_REC_ACT_PREPARE_TO_RECORD;
		    break;
		case MS_XCON_TYPE_LOCAL_RECORD:
		    action_list.actions_bit_map =
			(uint32_t)E_ITEM_LOCAL_REC_ACT_PREPARE_TO_RECORD;
		    break;
		case MS_XCON_TYPE_DISK_COPY:
		    action_list.actions_bit_map =
			(uint32_t)E_ITEM_DISK_COPY_ACT_PREPARE_TO_COPY;
		    break;
		case MS_XCON_TYPE_FILE_TRANSFER:
		    action_list.actions_bit_map =
			(uint32_t)E_ITEM_FILE_TRANSFER_ACT_PREPARE_TO_COPY;
		    break;
		case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
		case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
		    action_list.actions_bit_map = 
			(uint32_t)E_ITEM_ABR_LIVE_ACT_PREPARE_TO_PLAY;	
		    break;
		case MS_XCON_TYPE_SERVER_EXPORT:
		    action_list.actions_bit_map =
			(uint32_t)E_ITEM_STREAM_EXPORT_ACT_PREPARE_TO_EXPORT;
		break;
		case MS_XCON_TYPE_PLAY_USER_CONTENT:
		    action_list.actions_bit_map = 
			(uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_OPEN_CONTEXT | 
			(uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_BUFFERING | 
			(uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_REPORT_STREAMS;
		    break;
		case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
			action_list.actions_bit_map = 
				/*@todo ilya come here and arrange*/
				/*(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_DRM |*/
				(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_MDI |
/* 				(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_VIDEO_ES_FILTER | */
/* 				(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_AUDIO_ES_FILTER | */
 				(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_TRANSCODING | 
/* 				(uint32_t) E_ITEM_TRANSCODE_PB_TO_NET_ACT_MMAP_CHUNK_INPUT | */
/* 				(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_BUFFERING_GET_REQUEST | */
/* 				(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_VIDEO_DECODER | */
/* 				(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_AUDIO_DECODER |			 */
/*				(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_UPDATE_PAT_PMT | */
				(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_TO_PLAY;
			break;
		case MS_XCON_TYPE_INVALID:
		case MS_XCON_TYPE_LAST:
		    MS_ASSERT_ZERO("Invalid xcon type");
		    break;
		case MS_XCON_TYPE_LOCAL_LIVE:
		case MS_XCON_TYPE_SERVER_LIVE:
		case MS_XCON_TYPE_SERVER_PLAYBACK:
		case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
		case MS_XCON_TYPE_CLIENT_IMPORT:
		case MS_XCON_TYPE_IP_CLIENT_VOD:
		case MS_XCON_TYPE_IPTV_LIVE:
		case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
		case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
		case MS_XCON_TYPE_IPTV_RECORD:
		    MS_ASSERT_ZERO("Not implemented");
		    XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
		    break;
		    
	    }
#ifdef ENABLE_DYNAMIC
	    if (p_item->GetXconType() == MS_XCON_TYPE_LOCAL_PLAYBACK) 
	    {
		SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(p_prepare_item->xcon);
		if (p_splicer == NULL) 
		{
		    MS_ASSERT_ZERO("splicer with that xcon does not exists"); 
		    XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM); 
		}
		p_splicer->ItemDoActionList(p_prepare_item->xcon,&action_list,p_item_params,SplicerPreparedCallback ); 
	    }
	    else 
	    {
#endif
		p_item->DoActionList(&action_list, p_item_params, ItemPrepared);
#ifdef ENABLE_DYNAMIC
	    }
#endif

	}
	else if(p_prepare_item->level == 2)
	{
	    switch (p_item->GetXconType())
	    {
		case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
		case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
		  action_list.actions_bit_map = (uint32_t)E_ITEM_ABR_LIVE_ACT_MMAP_CHUNK_INPUT |
			(uint32_t)E_ITEM_ABR_LIVE_ACT_SET_ABR_MODE |
			(uint32_t)E_ITEM_ABR_LIVE_ACT_START_BUFFERING;		    

#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
		    /* if there was a drm license identifier on the ext_info then we need to also prepare DRM*/
		    if(p_item_params->params_bit_mask & E_ITEM_PARAM_TYPE_DRM_IDENTIFIER)
		    {
			XDEBUG_TRACE1_0("there was a drm license_identifier so we are adding the prepare drm action to the action list");

			action_list.actions_bit_map |= (uint32_t)E_ITEM_ABR_LIVE_ACT_PREPARE_DRM;
		    }
#endif /*MS_ENABLE_DRM_WITH_CRYPTO_DMA*/
		    break;
		case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
			/*ilya @todo DRM perhaps goes here: think of ifdefs*/
			action_list.actions_bit_map =
				(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_MMAP_CHUNK_INPUT;

#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA /*ilya?*/
#ifdef ENABLE_TRANSCODING
		    if(p_item_params->params_bit_mask & E_ITEM_PARAM_TYPE_DRM_IDENTIFIER)
		    {
				XDEBUG_TRACE1_0("there was a drm license_identifier so we are adding the prepare drm action to the action list");
				action_list.actions_bit_map |= 
					(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_DRM;
			}
#endif /*ENABLE_TRANSCODING*/
#endif /*MS_ENABLE_DRM_WITH_CRYPTO_DMA*/
			break;
		case MS_XCON_TYPE_LOCAL_PLAYBACK:	       
		case MS_XCON_TYPE_CLIENT_VOD:
		case MS_XCON_TYPE_LOCAL_RECORD:
		case MS_XCON_TYPE_DISK_COPY:
		case MS_XCON_TYPE_FILE_TRANSFER:
		case MS_XCON_TYPE_SERVER_EXPORT:
		case MS_XCON_TYPE_LOCAL_BDL_RECORD:
		case MS_XCON_TYPE_STREAM_FROM_NETWORK:
		case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
		case MS_XCON_TYPE_LIVE_TO_NET:
		case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
		case MS_XCON_TYPE_LOCAL_LIVE:
		case MS_XCON_TYPE_SERVER_LIVE:
		case MS_XCON_TYPE_SERVER_PLAYBACK:
		case MS_XCON_TYPE_PLAY_USER_CONTENT:
		case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
		case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
		case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
		case MS_XCON_TYPE_IP_CLIENT_VOD:
		case MS_XCON_TYPE_CLIENT_IMPORT:
		case MS_XCON_TYPE_UDP_CLIENT:
		case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
		case MS_XCON_TYPE_UDP_TO_DEMUX:
		case MS_XCON_TYPE_IPTV_LIVE:
		case MS_XCON_TYPE_IPTV_RECORD:
		    MS_ASSERT_ZERO("prepare level 2 is not supported for this xcon type");
		    XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
		    break;
		case MS_XCON_TYPE_INVALID:
		case MS_XCON_TYPE_LAST:
		    MS_ASSERT_ZERO("Invalid xcon type");
		    break;
	    }
	    p_item->DoActionList(&action_list, p_item_params, ItemPreparedLevel2);
	}
	
    }
    else
    {
	MS_ASSERT_ZERO("can't find item with that xcon");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("prepare item failed");
	/* TODO: Is it ok that we enter error state?
	   shouldn't we just return prepare error */
	SendNfyState(p_prepare_item->xcon,
			  ms_status,
			  MS_ITEM_ERROR);
    }
}

/*---------------------------------------------------------------------------*/
void MS_MOR::HandleGetInfo(_in_ MS_REQ_GET_INFO *p_get_info)
/*!<
  \Description: get_info the item
  \Parameters:
  \- p_get_info: pointer to get_info request
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleGetInfo");
    MS_STATUS ms_status = MS_STATUS_OK;
    ITEM_ACTION_LIST action_list;

    ITEM *p_item = ITEM_MGR::GetItemByXcon(p_get_info->xcon);
    if (p_item != NULL)
    {
	/* get the packet size and the encoding from MDI and return
	   it to the caller */
	action_list.xcon_type = MS_XCON_TYPE_LOCAL_PLAYBACK;
	action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_PB_ACT_GET_INFO;
	p_item->DoActionList(&action_list, NULL, ItemInfoReady);
    }
    else
    {
	MS_ASSERT_ZERO("can't find item with that xcon");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }
XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("get info failed");
	SendNfyXConInfo(p_get_info->xcon, ms_status, (unsigned char)0);
    }
}

/*---------------------------------------------------------------------------*/
void MS_MOR::HandleCloseItem(_in_ MS_REQ_CLOSE_ITEM *p_close_item)
/*!<
  \Description: close the item
  \Parameters:
  \- p_close_item: pointer to close_item request
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleCloseItem");

    MS_STATUS        ms_status = MS_STATUS_OK;
    ITEM_ACTION_LIST action_list;
    bool 		should_undo_action_list = true;

#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
    ITEM_VARIABLE item_var;
#endif

#ifdef ENABLE_STREAM_TO_NETWORK
    NET_REQUESTS_MGR* p_net_request_mgr;
    ITEM_PARAMS      * p_item_params;
#endif
    
    ITEM *p_item = ITEM_MGR::GetItemByXcon(p_close_item->xcon);

    /* search for monitors on this xcon and close if found */
    RemoveAllMonitors(p_close_item->xcon, p_item);

    /* if there is a network-request entry (transcoding) - remove it */
    /* No status check because this will fail for other connection types */
    /* This code is here, instead of the switch on the xcon type below  because this functionality is required  for home networking xcon types also - not only transcoding. */
   
#ifdef ENABLE_STREAM_TO_NETWORK
if (p_item != NULL)
  {
    p_item_params = p_item->GetParams();
    if (p_item_params != NULL)
      {
	p_net_request_mgr = NET_REQUESTS_MGR::GetInstance();
	p_net_request_mgr->RemoveRequestByIpUri(p_item_params->net_descriptors.destination_ip, p_item_params->net_descriptors.source_url);
      }
    else 
      {
	MS_ASSERT_ZERO("item params can't be NULL");
      }
  }
#endif


    if (p_item != NULL)
    {
	action_list.xcon_type = p_item->GetXconType();
	switch (p_item->GetXconType())
	{
	    case MS_XCON_TYPE_LOCAL_PLAYBACK:
		action_list.actions_bit_map =
		    		    (uint32_t)E_ITEM_LOCAL_PB_ACT_PREPARE_TO_PLAY | E_ITEM_LOCAL_PB_ACT_PREPARE_MDI ;
		break;
	    case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	    case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_PREPARE_TO_PLAY;
		break;
	    case MS_XCON_TYPE_UDP_CLIENT:
		action_list.actions_bit_map = 
		    (uint32_t)E_ITEM_UDP_CLIENT_ACT_PREPARE_TO_STREAM_IPTV |
		    (uint32_t)E_ITEM_UDP_CLIENT_ACT_CONFIGURE_CLOCK_SYNC;
		break;
	    case MS_XCON_TYPE_UDP_TO_DEMUX:
		action_list.actions_bit_map = 
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_PREPARE_TO_STREAM_IPTV; 
		break;
	    case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
		action_list.actions_bit_map = 
		    (uint32_t)E_ITEM_DTT_ACT_PREAPRE;
		break;
	    case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_PB_TO_NET_ACT_START_BUFFERING;
		break;
	    case MS_XCON_TYPE_LIVE_TO_NET:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_LIVE_TO_NET_ACT_PREPARE_TO_PLAY;
		break;
	    case MS_XCON_TYPE_CLIENT_VOD:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_CLIENT_VOD_ACT_PREPARE_DEVS;
		break;
	    case MS_XCON_TYPE_LOCAL_BDL_RECORD:
		should_undo_action_list = false;
		break;
	    case MS_XCON_TYPE_LOCAL_RECORD:
		action_list.actions_bit_map =
		    E_ITEM_LOCAL_REC_ACT_PREPARE_TO_RECORD;
		break;
	    case MS_XCON_TYPE_DISK_COPY:
		action_list.actions_bit_map =
		    E_ITEM_DISK_COPY_ACT_PREPARE_TO_COPY;
		break;
	    case MS_XCON_TYPE_FILE_TRANSFER:
		action_list.actions_bit_map =
		    E_ITEM_FILE_TRANSFER_ACT_PREPARE_TO_COPY |
		    E_ITEM_FILE_TRANSFER_ACT_START_COPY;
		break;
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_ABR_LIVE_ACT_START_BUFFERING;
		action_list.actions_bit_map |= (uint32_t)E_ITEM_ABR_LIVE_ACT_SET_ABR_MODE;
		action_list.actions_bit_map |= (uint32_t)E_ITEM_ABR_LIVE_ACT_MMAP_CHUNK_INPUT;
		action_list.actions_bit_map |= (uint32_t)E_ITEM_ABR_LIVE_ACT_PREPARE_TO_PLAY;

#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
		/* if DRM licens identifier saved in item params, we have to undo the prepare DRM action */
		p_item->GetVariable(E_ITEM_VAR_TYPE_DRM_IDENTIFIER, &item_var);
		if(item_var.u.drm_identifier.license_identifier_len != 0)
		{
		    action_list.actions_bit_map |= (uint32_t)E_ITEM_ABR_LIVE_ACT_PREPARE_DRM;
		}
#endif		
		break;		

	    case MS_XCON_TYPE_SERVER_EXPORT:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_STREAM_EXPORT_ACT_PREPARE_TO_EXPORT;
		break;
	    case MS_XCON_TYPE_PLAY_USER_CONTENT:
		action_list.actions_bit_map = 
		    (uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_BUFFERING | 
                    (uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_REPORT_STREAMS | 
		    (uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_OPEN_CONTEXT;
		break;
		case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
		  /*ilya come here, where we undo the prepare actions?*/
			action_list.actions_bit_map =
				(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_MDI |
 				(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_TRANSCODING | 
				(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_MMAP_CHUNK_INPUT |
				(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_TO_PLAY;
			
#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA /*ilya?*/
#ifdef ENABLE_TRANSCODING
		    if(p_item_params->params_bit_mask & E_ITEM_PARAM_TYPE_DRM_IDENTIFIER)
		    {
				XDEBUG_TRACE1_0("there was a drm license_identifier so we are adding the prepare drm action to the actio list");
				action_list.actions_bit_map |= 
					(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_DRM;
			}
#endif /*ENABLE_TRANSCODING*/
#endif /*MS_ENABLE_DRM_WITH_CRYPTO_DMA*/

			break;
	    case MS_XCON_TYPE_INVALID:
	    case MS_XCON_TYPE_LAST:
		MS_ASSERT_ZERO("Invalid xcon type");
		break;

	    case MS_XCON_TYPE_LOCAL_LIVE:
                 break; 
	    case MS_XCON_TYPE_SERVER_LIVE:
	    case MS_XCON_TYPE_SERVER_PLAYBACK:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	    case MS_XCON_TYPE_CLIENT_IMPORT:	    
	    case MS_XCON_TYPE_IP_CLIENT_VOD:
	    case MS_XCON_TYPE_IPTV_LIVE:
	    case MS_XCON_TYPE_IPTV_RECORD:
			MS_ASSERT_ZERO("Not implemented");
			XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
		break;
	}
	
	if(should_undo_action_list)
	{
#ifdef ENABLE_DYNAMIC

	SPLICER *p_splicer;
	if (p_item->GetXconType() == MS_XCON_TYPE_LOCAL_PLAYBACK) 
	{
	    p_splicer = SPLICER_MGR::GetSplicerByXcon(p_close_item->xcon);
	    if (p_splicer == NULL) 
	    {
		MS_ASSERT_ZERO("splicer with that xcon does not exists"); 
		XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM); 
	    }
	    p_splicer->ItemUndoActionList(p_close_item->xcon,&action_list,SplicerClosedCallback); 
	}
	else if(p_item->GetXconType() == MS_XCON_TYPE_LOCAL_LIVE)
	{
	    p_splicer = SPLICER_MGR::GetSplicerByXcon(p_close_item->xcon);
	    if (p_splicer == NULL) 
	    {
		MS_ASSERT_ZERO("splicer with that xcon does not exists"); 
		XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM); 
	    }

	    SplicerClosedCallback(p_splicer, p_close_item->xcon, &action_list, MS_STATUS_OK);

	}
	else 
	{
#endif
	    p_item->UndoActionList(&action_list, ItemClosed);
#ifdef ENABLE_DYNAMIC
	}
#endif
    }
	else /*should_undo_action_list == flase  we anly need do destroy the item*/
	{
	    p_item->ITEM::~ITEM();
	    ms_status = ITEM_MGR::DeleteItem(p_item);
	    MS_ASSERT(ms_status == MS_STATUS_OK);
	    SendNfyState(p_close_item->xcon, ms_status, MS_ITEM_CLOSED);
	}
    }
    else
    {
	XDEBUG_ERR1_0("close item failed,"
		      "can't find item with that xcon");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }
XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	XDEBUG_ERR1_0("close item failed");
	SendNfyState(p_close_item->xcon,
			  ms_status,
			  MS_ITEM_ERROR);
    }
}


/*---------------------------------------------------------------------------*/
void MS_MOR::HandleItemConfigComponent(
    _in_ MS_REQ_ITEM_CONFIG_COMPONENT *p_item_config_component)
/*!<
  \Description: 
  \Parameters:
  \- p_item_config_component: pointer to item config component request
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleItemConfigComponent");
    
    ITEM *p_item = ITEM_MGR::GetItemByXcon(p_item_config_component->xcon);
    XBOOL need_to_do_action = XFALSE;
    MS_STATUS ms_status = MS_STATUS_OK;

    if (p_item != NULL)
    {
	switch (p_item->GetXconType())
	{
	    /* @todo - what the point of having 3 function that call the same graph?? 
	     must merge these function as they are copy paste one of the other! */
	case MS_XCON_TYPE_LOCAL_PLAYBACK:
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:	
	case MS_XCON_TYPE_UDP_CLIENT:
	case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
		need_to_do_action = XTRUE;
		ms_status = HandleItemConfigComponentForPlayback(
		    p_item,
		    p_item_config_component->operation,
		    p_item_config_component->component,
		    p_item_config_component->pid,
		    p_item_config_component->enc_type);
		XERR_GO(ms_status == MS_STATUS_OK);
		break;
	case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
#ifdef MS_DTT_TEST
		need_to_do_action = XTRUE;
		ms_status = HandleItemConfigComponentForPlayback(
		    p_item,
		    p_item_config_component->operation,
		    p_item_config_component->component,
		    p_item_config_component->pid,
		    p_item_config_component->enc_type);
		XERR_GO(ms_status == MS_STATUS_OK);
#else
		MS_ASSERT_ZERO("There are no video/audio components in this xcon type");
		XERR_RAISE(ms_status, MS_STATUS_ERROR);
#endif
		break;
	    case MS_XCON_TYPE_UDP_TO_DEMUX:
#ifdef HIJACK_CONNECTION_FOR_TESTING
		if (ms_test_should_hijack_playback)
		{
		    need_to_do_action = XTRUE;
		    ms_status = HandleItemConfigComponentForPlayback(
			p_item,
			p_item_config_component->operation,
			p_item_config_component->component,
			p_item_config_component->pid,
			p_item_config_component->enc_type);
		    XERR_GO(ms_status == MS_STATUS_OK);
		        
		}
#else
		MS_ASSERT_ZERO("There are no video/audio components in this xcon type");
                XERR_RAISE(ms_status, MS_STATUS_ERROR);
#endif
                break;
	    case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	    case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
		case MS_XCON_TYPE_IP_CLIENT_VOD:
		need_to_do_action = XTRUE;
		ms_status = HandleItemConfigComponentForPlaybackFromNet(
		    p_item,
		    p_item_config_component->operation,
		    p_item_config_component->component,
		    p_item_config_component->pid,
		    p_item_config_component->enc_type);
		XERR_GO(ms_status == MS_STATUS_OK);
		break;

	    case MS_XCON_TYPE_CLIENT_VOD:
		need_to_do_action = XTRUE;
		ms_status = HandleItemConfigComponentForVOD(
		    p_item,
		    p_item_config_component->operation,
		    p_item_config_component->component,
		    p_item_config_component->pid,
		    p_item_config_component->enc_type);
		XERR_GO(ms_status == MS_STATUS_OK);
		break;

	    case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	    case MS_XCON_TYPE_LOCAL_RECORD:		
	    case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
	    case MS_XCON_TYPE_LIVE_TO_NET:
		/* no need to do action - just return ok */
		break;		
	    case MS_XCON_TYPE_DISK_COPY:
	    case MS_XCON_TYPE_FILE_TRANSFER:
		MS_ASSERT_ZERO("There are no video/audio components in this xcon type");
		XERR_RAISE(ms_status, MS_STATUS_ERROR);
		break;

	    case MS_XCON_TYPE_PLAY_USER_CONTENT:
		need_to_do_action = XTRUE;
		ms_status = HandleItemConfigComponentForUserContent(
		    p_item,
		    p_item_config_component->operation,
		    p_item_config_component->component,
		    p_item_config_component->pid,
		    p_item_config_component->enc_type);
		XERR_GO(ms_status == MS_STATUS_OK);
		break;

	    case MS_XCON_TYPE_INVALID:
	    case MS_XCON_TYPE_LAST:
		MS_ASSERT_ZERO("Invalid xcon type");
		XERR_RAISE(ms_status, MS_STATUS_ERROR);
		break;

	    case MS_XCON_TYPE_SERVER_EXPORT:
	    case MS_XCON_TYPE_LOCAL_LIVE:
	    case MS_XCON_TYPE_SERVER_LIVE:	    
	    case MS_XCON_TYPE_SERVER_PLAYBACK:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:		
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	    case MS_XCON_TYPE_CLIENT_IMPORT:	    
	    case MS_XCON_TYPE_IPTV_LIVE:    
	    case MS_XCON_TYPE_IPTV_RECORD:
			MS_ASSERT_ZERO("Not implemented");
			XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
		break;
	} /* end of switch on xcon type */
    }
    else
    {
	MS_ASSERT_ZERO("can't find item with that xcon");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }
XDEBUG_EXIT_POINT:
    /*
      we can return to client immediately if we do not wait for 
      a callback. This happens if there's nothing to do, or 
      in case we got an error
    */
    if (!need_to_do_action || (ms_status != MS_STATUS_OK))
    {
	SendNfyConfigComponent(p_item->GetXconnection(), 
			       p_item_config_component->operation,
			       p_item_config_component->component,
			       ms_status);
    }
}


/*---------------------------------------------------------------------------*/
MS_STATUS MS_MOR::HandleItemConfigComponentForPlayback(
    ITEM                          *p_item,
    MS_COMPONENT_CONFIG_OPERATION  operation,
    MS_COMPONENT_TYPE              component,
    uint32_t                       pid,
    MS_COMPONENT_ENCODING_TYPE     enc_type)
/*!<
  \Description: 
  \Parameters:
  \- p_this : Pointer to the item 
  \- operation : operation the client asked to do
  \- component : the component to be added/removed
  \- pid : audio/video pid 
  \- enc_type : Encoding type of the component
  Returns: MS_STATUS_OK if we successfully sent the request to the item and
  expect a callback. MS_STATUS_ERROR if we got an error and do not expect a 
  callback.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleItemConfigComponentForPlayback");

    ITEM_ACTION_LIST action_list;
    ITEM_PARAMS      item_params;
    MS_STATUS        ms_status = MS_STATUS_OK;
    XCONNECTION      xcon = p_item->GetXconType();
#ifdef ENABLE_DYNAMIC
   SPLICER  *p_splicer = SPLICER_MGR::GetSplicerByXcon(xcon);
#endif
    /* this function should only be called in local playback and adaptive bitrate live connections */
   MS_ASSERT((xcon == MS_XCON_TYPE_LOCAL_PLAYBACK) || 
			 (xcon == MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE) ||
			 (xcon == MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD) ||
#ifdef HIJACK_CONNECTION_FOR_TESTING
			 (xcon == MS_XCON_TYPE_UDP_TO_DEMUX) ||
#endif      
#ifdef ENABLE_TRANSCODING
			 (MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET == xcon) ||
#endif /*ENABLE_TRANSCODING*/
			 (xcon == MS_XCON_TYPE_UDP_CLIENT) ||
			 (xcon == MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX));
   
   memset(&item_params, 0, sizeof(item_params));
   
   action_list.xcon_type = p_item->GetXconType();
   
   switch (operation)
   {
   case MS_COMPONENT_OPERATION_ADD:    
	   switch (component)
	   {
	   case MS_COMPONENT_VIDEO:
		   /* parse the video encoding and store
			  it in the parameter bag  */
		   ParseVideoEncoding(enc_type, &item_params);
		   
		   /* set "has video" param to true. No need to update params 
			  as they are passed along with the action list. */
		   item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED;
		   item_params.is_video_added = XTRUE;
		   item_params.params_bit_mask |=
			   (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_PID;
		    
		   item_params.video_pid = pid;
		   
		   /* set the action */
		   if (xcon == MS_XCON_TYPE_LOCAL_PLAYBACK)
		   {
			   action_list.actions_bit_map = 
				   E_ITEM_LOCAL_PB_ACT_FLUSH_BUFFERS | 
				   E_ITEM_LOCAL_PB_ACT_PREPARE_VIDEO_DECODER |
				   E_ITEM_LOCAL_PB_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID;       
			   
		   }
		   else if((xcon == MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE)||(xcon == MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD))
		   {
			   action_list.actions_bit_map = 
				   E_ITEM_ABR_LIVE_ACT_FLUSH_BUFFERS | 
				   E_ITEM_ABR_LIVE_ACT_PREPARE_VIDEO_DECODER |
				   E_ITEM_ABR_LIVE_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID;       
			   
		   }
		   else if (xcon == MS_XCON_TYPE_UDP_CLIENT)
		   {
			   action_list.actions_bit_map = 
				   E_ITEM_UDP_CLIENT_ACT_PREPARE_VIDEO_DECODER |
				   E_ITEM_UDP_CLIENT_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID;   
		   }
#ifdef HIJACK_CONNECTION_FOR_TESTING
		    else if (xcon == MS_XCON_TYPE_UDP_TO_DEMUX)
			{
				action_list.actions_bit_map =
					E_ITEM_UDP_CLIENT_ACT_PREPARE_VIDEO_DECODER |
					E_ITEM_UDP_CLIENT_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID;
			}
#endif
		    else if(xcon == MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX) 
		    {
			action_list.actions_bit_map = 
			    E_ITEM_DTT_ACT_FLUSH_BUFFERS | 
			    E_ITEM_DTT_ACT_PREPARE_VIDEO_DECODER |
			    E_ITEM_DTT_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID;       
		    }
			else if (MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET == xcon)
			{
				action_list.actions_bit_map = 
					(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_FLUSH_BUFFERS |
				  (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_VIDEO_DECODER; 

			}
		    else
		    {
			XDEBUG_ASSERT_ZERO("Not expected");
		    }

		    break;

		case MS_COMPONENT_AUDIO:
		    /* set "has audio" param to true. No need to update params 
		       as they are passed along with the action list. */
		    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED;
		    item_params.is_audio_added = XTRUE;
		    item_params.params_bit_mask |=
			(uint32_t)E_ITEM_PARAM_TYPE_AUDIO_PID;
		    
		    item_params.audio_pid = pid;

		    /* set the action */
		    if (xcon == MS_XCON_TYPE_LOCAL_PLAYBACK)
		    {
		    action_list.actions_bit_map = 
				E_ITEM_LOCAL_PB_ACT_FLUSH_BUFFERS |
				E_ITEM_LOCAL_PB_ACT_PREPARE_AUDIO_DECODER |
				E_ITEM_LOCAL_PB_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID;

		    }
		    else if((xcon == MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE)||(xcon == MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD))
		    {
			action_list.actions_bit_map = 
			   	E_ITEM_ABR_LIVE_ACT_FLUSH_BUFFERS |
			    E_ITEM_ABR_LIVE_ACT_PREPARE_AUDIO_DECODER |
			    E_ITEM_ABR_LIVE_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID;

		    }
		    else if (xcon == MS_XCON_TYPE_UDP_CLIENT)
		    {
			action_list.actions_bit_map = 
			        E_ITEM_UDP_CLIENT_ACT_PREPARE_AUDIO_DECODER |
			    E_ITEM_UDP_CLIENT_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID;   
		    }
		    else if(xcon == MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX) 
		    {
			action_list.actions_bit_map = 
			    E_ITEM_DTT_ACT_FLUSH_BUFFERS | 
			    E_ITEM_DTT_ACT_PREPARE_AUDIO_DECODER |
			    E_ITEM_DTT_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID;       
		    }
#ifdef HIJACK_CONNECTION_FOR_TESTING
			else if (xcon == MS_XCON_TYPE_UDP_TO_DEMUX)
			{
				action_list.actions_bit_map =
					E_ITEM_UDP_CLIENT_ACT_PREPARE_AUDIO_DECODER |
			    E_ITEM_UDP_CLIENT_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID;
			}
#endif
			else if (MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET == xcon)
			{
				action_list.actions_bit_map = 
					(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_FLUSH_BUFFERS |
				  (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_AUDIO_DECODER;
			}
		    else
		    {
			XDEBUG_ASSERT_ZERO("Not expected");
		    }

		    break;

		case MS_COMPONENT_SUBTITLES:
		    MS_ASSERT_ZERO("subtitles not yet supported");
		    break;

		case MS_COMPONENT_TYPE_INVALID:
		case MS_COMPONENT_TYPE_LAST:
		    MS_ASSERT_ZERO("Invalid component");
		    XERR_RAISE(ms_status, MS_STATUS_ERROR);
		    break;
	    } /* end of switch on component */

	    /* do the action */
#ifdef ENABLE_DYNAMIC
  p_splicer->ItemDoActionList( 
	xcon,
	&action_list,
	&item_params,
	SplicerComponentConfigured);
#else
	    p_item->DoActionList(&action_list,
				 &item_params,
				 ComponentConfigured);
#endif
	    break;

	case MS_COMPONENT_OPERATION_REMOVE:
	    switch (component)
	    {
		case MS_COMPONENT_VIDEO:
		    /* set "has video" param to false. Update Params. */
		    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED;
		    item_params.is_video_added = XFALSE;

		    /* set the action */


		    if (xcon == MS_XCON_TYPE_LOCAL_PLAYBACK)
		    {
		    action_list.actions_bit_map = 
				E_ITEM_LOCAL_PB_ACT_FLUSH_BUFFERS |
				E_ITEM_LOCAL_PB_ACT_PREPARE_VIDEO_DECODER |
				E_ITEM_LOCAL_PB_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID;    

    		    }
		    else if((xcon == MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE)||(xcon == MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD))
		    {
			action_list.actions_bit_map = 
			   	E_ITEM_ABR_LIVE_ACT_FLUSH_BUFFERS |
				E_ITEM_ABR_LIVE_ACT_PREPARE_VIDEO_DECODER |
				E_ITEM_ABR_LIVE_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID;    
   	
   		    }
		    else if (xcon == MS_XCON_TYPE_UDP_CLIENT)
		    {
			action_list.actions_bit_map = 
			        E_ITEM_UDP_CLIENT_ACT_PREPARE_VIDEO_DECODER |
			    E_ITEM_UDP_CLIENT_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID;   
		    }
#ifdef HIJACK_CONNECTION_FOR_TESTING
                    else if (xcon == MS_XCON_TYPE_UDP_TO_DEMUX)
                    {
			action_list.actions_bit_map = 
			    E_ITEM_UDP_CLIENT_ACT_PREPARE_VIDEO_DECODER |
			    E_ITEM_UDP_CLIENT_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID;   
                    }
#endif
		    else if(xcon == MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX) 
		    {
			action_list.actions_bit_map = 
			    E_ITEM_DTT_ACT_FLUSH_BUFFERS | 
			    E_ITEM_DTT_ACT_PREPARE_VIDEO_DECODER |
			    E_ITEM_DTT_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID;       
		    }
			else if (MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET == xcon)
			{
				action_list.actions_bit_map = 
					(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_FLUSH_BUFFERS |
				  (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_VIDEO_DECODER;
			}
		    else
		    {
			XDEBUG_ASSERT_ZERO("Not expected");
		    }

		    break;

		case MS_COMPONENT_AUDIO:
		    /* set "has audio" param to false. Update Params. */
		    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED;
		    item_params.is_audio_added = XFALSE;

		    /* set the action */

		    if (xcon == MS_XCON_TYPE_LOCAL_PLAYBACK)
		    {
		    action_list.actions_bit_map = 
				E_ITEM_LOCAL_PB_ACT_FLUSH_BUFFERS |
				E_ITEM_LOCAL_PB_ACT_PREPARE_AUDIO_DECODER |
				E_ITEM_LOCAL_PB_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID;

		    }
		    else if((xcon == MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE)||(xcon == MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD))
		    {
			action_list.actions_bit_map = 
			    E_ITEM_ABR_LIVE_ACT_FLUSH_BUFFERS |
			    E_ITEM_ABR_LIVE_ACT_PREPARE_AUDIO_DECODER |
			    E_ITEM_ABR_LIVE_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID;
   		
   		    }
		    else if (xcon == MS_XCON_TYPE_UDP_CLIENT)
		    {
			action_list.actions_bit_map = 
			        E_ITEM_UDP_CLIENT_ACT_PREPARE_AUDIO_DECODER |
			    E_ITEM_UDP_CLIENT_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID;   
		    }
		    else if(xcon == MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX) 
		    {
			action_list.actions_bit_map = 
			    E_ITEM_DTT_ACT_FLUSH_BUFFERS | 
			    E_ITEM_DTT_ACT_PREPARE_AUDIO_DECODER |
			    E_ITEM_DTT_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID;       
		    }
#ifdef HIJACK_CONNECTION_FOR_TESTING
                    else if (xcon == MS_XCON_TYPE_UDP_TO_DEMUX)
                    {
			action_list.actions_bit_map =
                            E_ITEM_UDP_CLIENT_ACT_PREPARE_AUDIO_DECODER |
			    E_ITEM_UDP_CLIENT_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID;
                    }
#endif
			else if (MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET == xcon)
			{
				action_list.actions_bit_map = 
					(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_FLUSH_BUFFERS |
				  (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_AUDIO_ES_FILTER;
			}

	    else
		    {
			XDEBUG_ASSERT_ZERO("Not expected");
		    }

		    break;

      		case MS_COMPONENT_SUBTITLES:
		    MS_ASSERT_ZERO("subtitles not yet supported");
		    break;

		case MS_COMPONENT_TYPE_INVALID:
		case MS_COMPONENT_TYPE_LAST:
		    MS_ASSERT_ZERO("Invalid component");
		    XERR_RAISE(ms_status, MS_STATUS_ERROR);
		    break;
	    } /* end of switch on component */

	    /* undo the action */
#ifdef ENABLE_DYNAMIC
	    p_splicer->ItemUndoActionList(xcon, &action_list, SplicerComponentUnconfigured);

	    /* update the video/audio added params */
	    p_splicer->ItemUpdateParams(xcon, &item_params);

#else
	    p_item->UndoActionList(&action_list, ComponentUnconfigured);

	    /* update the video/audio added params */
	    p_item->UpdateParams(&item_params);
#endif
	    break;
	    
	case MS_COMPONENT_OPERATION_REMOVE_ALL:
	    
	 
	    if (xcon == MS_XCON_TYPE_LOCAL_PLAYBACK)
	    {
		action_list.actions_bit_map = 
			E_ITEM_LOCAL_PB_ACT_FLUSH_BUFFERS |
			E_ITEM_LOCAL_PB_ACT_PREPARE_VIDEO_DECODER | 
			E_ITEM_LOCAL_PB_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID |
			E_ITEM_LOCAL_PB_ACT_PREPARE_AUDIO_DECODER |
			E_ITEM_LOCAL_PB_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID;
	    }
	    else if((xcon == MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE)||(xcon == MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD))
	    {
			action_list.actions_bit_map = 	   
		     E_ITEM_ABR_LIVE_ACT_FLUSH_BUFFERS |
		     E_ITEM_ABR_LIVE_ACT_PREPARE_AUDIO_DECODER |
		     E_ITEM_ABR_LIVE_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID|       
		     E_ITEM_ABR_LIVE_ACT_PREPARE_VIDEO_DECODER |
		     E_ITEM_ABR_LIVE_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID;    		 
	    }
	    else if (xcon == MS_XCON_TYPE_UDP_CLIENT)
	    {
		 action_list.actions_bit_map = 
		          E_ITEM_UDP_CLIENT_ACT_PREPARE_VIDEO_DECODER |
		          E_ITEM_UDP_CLIENT_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID |
		          E_ITEM_UDP_CLIENT_ACT_PREPARE_AUDIO_DECODER |
		     E_ITEM_UDP_CLIENT_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID;   
	    }
	    else if(xcon == MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX) 
	    {
		action_list.actions_bit_map = 
		    E_ITEM_DTT_ACT_FLUSH_BUFFERS | 
		    E_ITEM_DTT_ACT_PREPARE_AUDIO_DECODER |
		    E_ITEM_DTT_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID |
		    E_ITEM_DTT_ACT_PREPARE_VIDEO_DECODER |
		    E_ITEM_DTT_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID;
	    }
#ifdef HIJACK_CONNECTION_FOR_TESTING
	    else if (xcon == MS_XCON_TYPE_UDP_TO_DEMUX)
	    {
		action_list.actions_bit_map =
		    E_ITEM_UDP_CLIENT_ACT_PREPARE_VIDEO_DECODER |
		    E_ITEM_UDP_CLIENT_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID |
		    E_ITEM_UDP_CLIENT_ACT_PREPARE_AUDIO_DECODER |
		    E_ITEM_UDP_CLIENT_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID;
	    }
#endif
	    else if (MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET == xcon)
	    {
		action_list.actions_bit_map = 
			E_ITEM_TRANSCODE_PB_TO_NET_ACT_FLUSH_BUFFERS |
			E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_VIDEO_DECODER | 
		  E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_AUDIO_DECODER ;
	    }

	    else
	    {
		XDEBUG_ASSERT_ZERO("Not expected");
	    }

	    /* undo the actions */
#ifdef ENABLE_DYNAMIC
	    p_splicer->ItemUndoActionList(xcon, &action_list, SplicerComponentUnconfigured);
#else
	    p_item->UndoActionList(&action_list, ComponentUnconfigured);
#endif
	    /* set "has audio/video" param to false. Update Params. */
	    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED;
	    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED;
	    item_params.is_audio_added = XFALSE;
	    item_params.is_video_added = XFALSE;

	    /* update the video/audio added params */
#ifdef ENABLE_DYNAMIC
	    p_splicer->ItemUpdateParams(xcon, &item_params);
#else
	    p_item->UpdateParams(&item_params);
#endif
	    break;
	    
	case MS_COMPONENT_OPERATION_INVALID:    
	case MS_COMPONENT_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid operation");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    } /* end of switch on operation */

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MS_MOR::HandleItemConfigComponentForPlaybackFromNet(
    ITEM                          *p_item,
    MS_COMPONENT_CONFIG_OPERATION  operation,
    MS_COMPONENT_TYPE              component,
    uint32_t                       pid,
    MS_COMPONENT_ENCODING_TYPE     enc_type)
/*!<
  \Description: 
  \Parameters:
  \- p_this : Pointer to the item 
  \- operation : operation the client asked to do
  \- component : the component to be added/removed
  \- pid : audio/video pid 
  \- enc_type : Encoding type of the component
  Returns: MS_STATUS_OK if we successfully sent the request to the item and
  expect a callback. MS_STATUS_ERROR if we got an error and do not expect a 
  callback.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleItemConfigComponentForPlaybackFromNet");

    ITEM_ACTION_LIST action_list;
    ITEM_PARAMS      item_params;
    MS_STATUS        ms_status = MS_STATUS_OK;

    /* this function should only be called in stream from network connections */
    MS_ASSERT((p_item->GetXconType() == MS_XCON_TYPE_STREAM_FROM_NETWORK) ||
	      (p_item->GetXconType() == MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER) ||
	      (p_item->GetXconType() == MS_XCON_TYPE_IP_CLIENT_VOD));

    memset(&item_params, 0, sizeof(item_params));
    
    action_list.xcon_type = p_item->GetXconType();
    switch (operation)
    {
	case MS_COMPONENT_OPERATION_ADD:    
	    switch (component)
	    {
		case MS_COMPONENT_VIDEO:
		    /* parse the video encoding and store
		       it in the parameter bag  */
		    ParseVideoEncoding(enc_type, &item_params);

		    /* set "has video" param to true. No need to update params 
		       as they are passed along with the action list. */
		    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED;
		    item_params.is_video_added = XTRUE;
		    item_params.params_bit_mask |=
			(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_PID;
		    
		    item_params.video_pid = pid;
		    /* set the action */
		    action_list.actions_bit_map = 
			E_ITEM_STREAM_FROM_NET_ACT_PREPARE_VIDEO_DECODER | 
			E_ITEM_STREAM_FROM_NET_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID |
			E_ITEM_STREAM_FROM_NET_ACT_FLUSH_BUFFERS;    
		    break;

		case MS_COMPONENT_AUDIO:
		    /* set "has audio" param to true. No need to update params 
		       as they are passed along with the action list. */
		    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED;
		    item_params.is_audio_added = XTRUE;
		    item_params.params_bit_mask |=
			(uint32_t)E_ITEM_PARAM_TYPE_AUDIO_PID;
		    
		    item_params.audio_pid = pid;

		    /* set the action */

		    action_list.actions_bit_map = 
			E_ITEM_STREAM_FROM_NET_ACT_PREPARE_AUDIO_DECODER |
			E_ITEM_STREAM_FROM_NET_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID |
			E_ITEM_STREAM_FROM_NET_ACT_FLUSH_BUFFERS;
		    break;

		case MS_COMPONENT_SUBTITLES:
		    XDEBUG_ASSERT_ZERO("Subtitles not yet supported");
		    break;

		case MS_COMPONENT_TYPE_INVALID:
		case MS_COMPONENT_TYPE_LAST:
		    MS_ASSERT_ZERO("Invalid component");
		    XERR_RAISE(ms_status, MS_STATUS_ERROR);
		    break;
	    } /* end of switch on component */

	    /* do the action */
	    p_item->DoActionList( 
			      &action_list,
			      &item_params,
			      ComponentConfigured);
	    break;

	case MS_COMPONENT_OPERATION_REMOVE:
	    switch (component)
	    {
		case MS_COMPONENT_VIDEO:
		    /* set "has video" param to false. Update Params. */
		    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED;
		    item_params.is_video_added = XFALSE;

		    /* set the action */
		    action_list.actions_bit_map = 
			E_ITEM_STREAM_FROM_NET_ACT_PREPARE_VIDEO_DECODER |
			E_ITEM_STREAM_FROM_NET_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID |
			E_ITEM_STREAM_FROM_NET_ACT_FLUSH_BUFFERS;    
		    break;

		case MS_COMPONENT_AUDIO:
		    /* set "has audio" param to false. Update Params. */
		    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED;
		    item_params.is_audio_added = XFALSE;

		    /* set the action */
		    action_list.actions_bit_map = 
			E_ITEM_STREAM_FROM_NET_ACT_PREPARE_AUDIO_DECODER |
			E_ITEM_STREAM_FROM_NET_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID |
			E_ITEM_STREAM_FROM_NET_ACT_FLUSH_BUFFERS;
		    break;

		case MS_COMPONENT_SUBTITLES:
		    XDEBUG_ASSERT_ZERO("Subtitles not yet supported");
		    break;

		case MS_COMPONENT_TYPE_INVALID:
		case MS_COMPONENT_TYPE_LAST:
		    MS_ASSERT_ZERO("Invalid component");
		    XERR_RAISE(ms_status, MS_STATUS_ERROR);
		    break;
	    } /* end of switch on component */

	    /* undo the action */
	    p_item->UndoActionList(&action_list, ComponentUnconfigured);

	    /* update the video/audio added params */
	    p_item->UpdateParams(&item_params);
	    break;
	    
	case MS_COMPONENT_OPERATION_REMOVE_ALL:
	    
	    action_list.actions_bit_map = 
		E_ITEM_STREAM_FROM_NET_ACT_PREPARE_VIDEO_DECODER | 
		E_ITEM_STREAM_FROM_NET_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID |
		E_ITEM_STREAM_FROM_NET_ACT_PREPARE_AUDIO_DECODER |
		E_ITEM_STREAM_FROM_NET_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID |
		E_ITEM_STREAM_FROM_NET_ACT_FLUSH_BUFFERS;

	    /* undo the actions */
	    p_item->UndoActionList(&action_list, ComponentUnconfigured);

	    /* set "has audio/video" param to false. Update Params. */
	    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED;
	    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED;
	    item_params.is_audio_added = XFALSE;
	    item_params.is_video_added = XFALSE;

	    /* update the video/audio added params */
	    p_item->UpdateParams(&item_params);
	    break;
	    
	case MS_COMPONENT_OPERATION_INVALID:    
	case MS_COMPONENT_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid operation");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    } /* end of switch on operation */

XDEBUG_EXIT_POINT:
    return ms_status;
}


/*---------------------------------------------------------------------------*/
MS_STATUS MS_MOR::HandleItemConfigComponentForVOD(
    ITEM                          *p_item,
    MS_COMPONENT_CONFIG_OPERATION  operation,
    MS_COMPONENT_TYPE              component,
    uint32_t                       pid,
    MS_COMPONENT_ENCODING_TYPE     enc_type)
/*!<
  \Description: 
  \Parameters:
  \- p_this : Pointer to the item 
  \- operation : operation the client asked to do
  \- component : the component to be added/removed
  \- pid : audio/video pid
  \- enc_type : Encoding type of the component
  Returns: MS_STATUS_OK if we successfully sent the request to the item and
  expect a callback. MS_STATUS_ERROR if we got an error and do not expect a 
  callback.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleItemConfigComponentForVod");

    ITEM_ACTION_LIST action_list;
    ITEM_PARAMS      item_params;
    MS_STATUS        ms_status = MS_STATUS_OK;

    /* this function should only be called in local vod connection */
    MS_ASSERT(p_item->GetXconType() == MS_XCON_TYPE_CLIENT_VOD);

    memset(&item_params, 0, sizeof(item_params));

    action_list.xcon_type = MS_XCON_TYPE_CLIENT_VOD;
    switch (operation)
    {
	case MS_COMPONENT_OPERATION_ADD:    
	    switch (component)
	    {
		case MS_COMPONENT_VIDEO:
		    /* parse the video encoding and store
		       it in the parameter bag */
		    ParseVideoEncoding(enc_type, &item_params);

		    /* set "has video" param to true. No need to update params 
		       as they are passed along with the action list. */
		    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED;
		    item_params.is_video_added = XTRUE;
		    item_params.params_bit_mask |=
			(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_PID;
		    item_params.video_pid = pid;

		    /* set the action */
		    action_list.actions_bit_map = 
			E_ITEM_CLIENT_VOD_ACT_PREPARE_VIDEO_DECODER |
			E_ITEM_CLIENT_VOD_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID |
			E_ITEM_CLIENT_VOD_ACT_FLUSH_BUFFERS;    
		    break;

		case MS_COMPONENT_AUDIO:

		    item_params.params_bit_mask |=
			(uint32_t)E_ITEM_PARAM_TYPE_AUDIO_PID;
		    item_params.audio_pid = pid;		

		    /* set "has audio" param to true. No need to update params 
		       as they are passed along with the action list. */
		    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED;
		    item_params.is_audio_added = XTRUE;

		    /* set the action */
		    action_list.actions_bit_map = 
			E_ITEM_CLIENT_VOD_ACT_PREPARE_AUDIO_DECODER |
			E_ITEM_CLIENT_VOD_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID |
			E_ITEM_CLIENT_VOD_ACT_FLUSH_BUFFERS;
		    break;

		case MS_COMPONENT_SUBTITLES:
		    MS_ASSERT_ZERO("subtitles not yet supported");
		    break;

		case MS_COMPONENT_TYPE_INVALID:
		case MS_COMPONENT_TYPE_LAST:
		    MS_ASSERT_ZERO("Invalid component");
		    XERR_RAISE(ms_status, MS_STATUS_ERROR);
		    break;

	    } /* end of switch on component */

	    /* do the action */
	    p_item->DoActionList( 
			      &action_list,
			      &item_params,
			      ComponentConfigured);
	    break;

	case MS_COMPONENT_OPERATION_REMOVE:
	    switch (component)
	    {
		case MS_COMPONENT_VIDEO:
		    /* set "has video" param to false. Update Params. */
		    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED;
		    item_params.is_video_added = XFALSE;

		    /* set the action */
		    action_list.actions_bit_map = 
			E_ITEM_CLIENT_VOD_ACT_PREPARE_VIDEO_DECODER |
			E_ITEM_CLIENT_VOD_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID |
			E_ITEM_CLIENT_VOD_ACT_FLUSH_BUFFERS;    
		    break;

		case MS_COMPONENT_AUDIO:
		    /* set the action */
		    /* set "has audio" param to false. Update Params. */
		    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED;
		    item_params.is_audio_added = XFALSE;

		    /* set the action */
		    action_list.actions_bit_map = 
			E_ITEM_CLIENT_VOD_ACT_PREPARE_AUDIO_DECODER |
			E_ITEM_CLIENT_VOD_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID |
			E_ITEM_CLIENT_VOD_ACT_FLUSH_BUFFERS;
		    break;

		case MS_COMPONENT_SUBTITLES:
		    MS_ASSERT_ZERO("subtitles not yet supported");
		    break;

		case MS_COMPONENT_TYPE_INVALID:
		case MS_COMPONENT_TYPE_LAST:
		    MS_ASSERT_ZERO("Invalid component");
		    XERR_RAISE(ms_status, MS_STATUS_ERROR);
		    break;
	    } /* end of switch on component */
	    
	    /* undo the action */
	    p_item->UndoActionList(&action_list, ComponentUnconfigured);

	    /* update the video/audio added params */
	    p_item->UpdateParams(&item_params);
	    break;
	    
	case MS_COMPONENT_OPERATION_REMOVE_ALL:

	    action_list.actions_bit_map = 
		E_ITEM_CLIENT_VOD_ACT_PREPARE_VIDEO_DECODER | 
		E_ITEM_CLIENT_VOD_ACT_PREPARE_VIDEO_ES_FILTER_AND_TPID |
		E_ITEM_CLIENT_VOD_ACT_PREPARE_AUDIO_DECODER |
		E_ITEM_CLIENT_VOD_ACT_PREPARE_AUDIO_ES_FILTER_AND_TPID |
		E_ITEM_CLIENT_VOD_ACT_FLUSH_BUFFERS;

	    /* undo the actions */
	    p_item->UndoActionList(&action_list, ComponentUnconfigured);

	    /* set "has audio.video" param to false. Update Params. */
	    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED;
	    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED;
	    item_params.is_audio_added = XFALSE;
	    item_params.is_video_added = XFALSE;
	    p_item->UpdateParams(&item_params);
	    break;
	    
	case MS_COMPONENT_OPERATION_INVALID:    
	case MS_COMPONENT_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid operation");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    } /* end of switch on operation */

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MS_MOR::HandleItemConfigComponentForUserContent(
    ITEM                          *p_item,
    MS_COMPONENT_CONFIG_OPERATION  operation,
    MS_COMPONENT_TYPE              component,
    uint32_t                       pid,
    MS_COMPONENT_ENCODING_TYPE     enc_type)
/*!<
  \Description: 
  \Parameters:
  \- p_this : Pointer to the item 
  \- operation : operation the client asked to do
  \- component : the component to be added/removed
  \- pid : audio/video pid 
  \- enc_type : Encoding type of the component
  Returns: MS_STATUS_OK if we successfully sent the request to the item and
  expect a callback. MS_STATUS_ERROR if we got an error and do not expect a 
  callback.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleItemConfigComponentForUserContent");

    ITEM_ACTION_LIST action_list;
    ITEM_PARAMS      item_params;
    MS_STATUS        ms_status = MS_STATUS_OK;

    /* this function should only be called in local playback connection */
    MS_ASSERT(p_item->GetXconType() == MS_XCON_TYPE_PLAY_USER_CONTENT);

    memset(&item_params, 0, sizeof(item_params));
    
     action_list.xcon_type = MS_XCON_TYPE_PLAY_USER_CONTENT;
    switch (operation)
    {
	case MS_COMPONENT_OPERATION_ADD:    
	    switch (component)
	    {
		case MS_COMPONENT_VIDEO:
		    /* parse the video encoding and store
		       it in the parameter bag  */
		    ParseVideoEncoding(enc_type, &item_params);

		    /* set "has video" param to true. No need to update params 
		       as they are passed along with the action list. */
		    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED;
		    item_params.is_video_added = XTRUE;
		    item_params.params_bit_mask |=
			(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_PID;
		    
		    item_params.video_pid = pid;
		    /* set the action */
		    action_list.actions_bit_map = 
			E_ITEM_PLAY_USER_CONTENT_ACT_UPDATE_SELECTION |
			E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_VIDEO;
		    break;

		case MS_COMPONENT_AUDIO:
		    /* set "has audio" param to true. No need to update params 
		       as they are passed along with the action list. */
		    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED;
		    item_params.is_audio_added = XTRUE;
		    item_params.params_bit_mask |=
			(uint32_t)E_ITEM_PARAM_TYPE_AUDIO_PID;
		    
		    item_params.audio_pid = pid;

		    /* set the action */

		    action_list.actions_bit_map = 
			E_ITEM_PLAY_USER_CONTENT_ACT_UPDATE_SELECTION |
			E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_AUDIO;
		    break;

		case MS_COMPONENT_SUBTITLES:
		    MS_ASSERT_ZERO("subtitles not yet supported");
		    break;

		case MS_COMPONENT_TYPE_INVALID:
		case MS_COMPONENT_TYPE_LAST:
		    MS_ASSERT_ZERO("Invalid component");
		    XERR_RAISE(ms_status, MS_STATUS_ERROR);
		    break;
	    } /* end of switch on component */

	    /* do the action */
	    p_item->DoActionList( 
			      &action_list,
			      &item_params,
			      ComponentConfigured);
	    break;

	case MS_COMPONENT_OPERATION_REMOVE:
	    switch (component)
	    {
		case MS_COMPONENT_VIDEO:
		    /* set "has video" param to false. Update Params. */
		    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED;
		    item_params.is_video_added = XFALSE;

		    /* set the action */
		    action_list.actions_bit_map = 
			E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_VIDEO;
		    break;

		case MS_COMPONENT_AUDIO:
		    /* set "has audio" param to false. Update Params. */
		    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED;
		    item_params.is_audio_added = XFALSE;

		    /* set the action */
		    action_list.actions_bit_map = 
			E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_AUDIO;
		    break;

		case MS_COMPONENT_SUBTITLES:
		    MS_ASSERT_ZERO("subtitles not yet supported");
		    break;

		case MS_COMPONENT_TYPE_INVALID:
		case MS_COMPONENT_TYPE_LAST:
		    MS_ASSERT_ZERO("Invalid component");
		    XERR_RAISE(ms_status, MS_STATUS_ERROR);
		    break;
	    } /* end of switch on component */

	    /* undo the action */
	    p_item->UndoActionList(&action_list, ComponentUnconfigured);

	    /* update the video/audio added params */
	    p_item->UpdateParams(&item_params);
	    break;
	    
	case MS_COMPONENT_OPERATION_REMOVE_ALL:
	    
	    action_list.actions_bit_map = 
		E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_VIDEO | 
		E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_AUDIO;

	    /* undo the actions */
	    p_item->UndoActionList(&action_list, ComponentUnconfigured);

	    /* set "has audio/video" param to false. Update Params. */
	    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED;
	    item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED;
	    item_params.is_audio_added = XFALSE;
	    item_params.is_video_added = XFALSE;

	    /* update the video/audio added params */
	    p_item->UpdateParams(&item_params);
	    break;
	    
	case MS_COMPONENT_OPERATION_INVALID:    
	case MS_COMPONENT_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid operation");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    } /* end of switch on operation */

XDEBUG_EXIT_POINT:
    return ms_status;
}



/*---------------------------------------------------------------------------*/
void MS_MOR::HandleItemControlComponent(
    _in_ MS_REQ_ITEM_CONTROL_COMPONENT *p_item_control_component)
/*!<
  \Description: 
  \Parameters:
  \- p_item_control_component: pointer to item control component request
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleItemControlComponent");
    MS_STATUS ms_status = MS_STATUS_OK;

    ITEM *p_item = ITEM_MGR::GetItemByXcon(p_item_control_component->xcon);
    ITEM_ACTION_LIST action_list;
#ifdef ENABLE_DYNAMIC
    SPLICER *p_splicer;
#endif
    if (p_item != NULL)
    {
	switch (p_item->GetXconType())
	{
	    case MS_XCON_TYPE_LOCAL_PLAYBACK:
		action_list.xcon_type = MS_XCON_TYPE_LOCAL_PLAYBACK;
		switch (p_item_control_component->component)
		{
		    case MS_COMPONENT_VIDEO:
			action_list.actions_bit_map = 
			    E_ITEM_LOCAL_PB_ACT_START_DECODING_VIDEO;    
			break;
		    case MS_COMPONENT_AUDIO:
			action_list.actions_bit_map = 
			    E_ITEM_LOCAL_PB_ACT_START_DECODING_AUDIO;
			break;

		    case MS_COMPONENT_SUBTITLES:
			MS_ASSERT_ZERO("subtitles not yet supported");
			break;
			
		    case MS_COMPONENT_TYPE_INVALID:
		    case MS_COMPONENT_TYPE_LAST:
			MS_ASSERT_ZERO("Invalid component");
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
			break;
		} /* end of switch on component */
		break;
		
	    case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	    case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
		case MS_XCON_TYPE_IP_CLIENT_VOD:
		action_list.xcon_type = p_item->GetXconType();
		switch (p_item_control_component->component)
		{
		    case MS_COMPONENT_VIDEO:
			action_list.actions_bit_map = 
			    E_ITEM_STREAM_FROM_NET_ACT_START_DECODING_VIDEO;    
			break;
		    case MS_COMPONENT_AUDIO:
			action_list.actions_bit_map = 
			    E_ITEM_STREAM_FROM_NET_ACT_START_DECODING_AUDIO;
			break;

		case MS_COMPONENT_SUBTITLES:
		    XDEBUG_ASSERT_ZERO("Subtitles not yet supported");
		    break;

		    case MS_COMPONENT_TYPE_INVALID:
		    case MS_COMPONENT_TYPE_LAST:
			MS_ASSERT_ZERO("Invalid component");
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
			break;
		} /* end of switch on component */
		break;

	    case MS_XCON_TYPE_CLIENT_VOD:
		action_list.xcon_type = MS_XCON_TYPE_CLIENT_VOD;
		switch (p_item_control_component->component)
		{
		    case MS_COMPONENT_VIDEO:
			action_list.actions_bit_map = 
			    E_ITEM_CLIENT_VOD_ACT_START_DECODING_VIDEO;    
			break;
		    case MS_COMPONENT_AUDIO:
			action_list.actions_bit_map = 
			    E_ITEM_CLIENT_VOD_ACT_START_DECODING_AUDIO;
			break;
		    case MS_COMPONENT_SUBTITLES:
			MS_ASSERT_ZERO("subtitles not yet supported");
			break;

		    case MS_COMPONENT_TYPE_INVALID:
		    case MS_COMPONENT_TYPE_LAST:
			MS_ASSERT_ZERO("Invalid component");
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
			break;
		} /* end of switch on component */
		break;

	    case MS_XCON_TYPE_PLAY_USER_CONTENT:
		action_list.xcon_type = MS_XCON_TYPE_PLAY_USER_CONTENT;
		switch (p_item_control_component->component)
		{
		    case MS_COMPONENT_VIDEO:
			action_list.actions_bit_map = 
			    E_ITEM_PLAY_USER_CONTENT_ACT_START_DECODING_VIDEO;    
			break;
		    case MS_COMPONENT_AUDIO:
			action_list.actions_bit_map = 
			    E_ITEM_PLAY_USER_CONTENT_ACT_START_DECODING_AUDIO;
			break;
		    case MS_COMPONENT_SUBTITLES:
			MS_ASSERT_ZERO("subtitles not yet supported");
			break;
		    case MS_COMPONENT_TYPE_INVALID:
		    case MS_COMPONENT_TYPE_LAST:
			MS_ASSERT_ZERO("Invalid component");
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
			break;
		} /* end of switch on component */
		break;

	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
		action_list.xcon_type = p_item->GetXconType();
		switch (p_item_control_component->component)
		{
		    case MS_COMPONENT_VIDEO:
			action_list.actions_bit_map = 
			    E_ITEM_ABR_LIVE_ACT_START_DECODING_VIDEO;    
			break;
		    case MS_COMPONENT_AUDIO:
			action_list.actions_bit_map = 
			    E_ITEM_ABR_LIVE_ACT_START_DECODING_AUDIO;
                        action_list.actions_bit_map |= (uint32_t)E_ITEM_ABR_LIVE_ACT_START_PLAY;
#ifdef HIJACK_ABR /* in the MS twsting system we still don't have SHIM version that calls prepare level 2 so we have to run those graphs here */
                        action_list.actions_bit_map |= (uint32_t)E_ITEM_ABR_LIVE_ACT_MMAP_CHUNK_INPUT;
			action_list.actions_bit_map |= (uint32_t)E_ITEM_ABR_LIVE_ACT_SET_ABR_MODE;
                        action_list.actions_bit_map |= (uint32_t)E_ITEM_ABR_LIVE_ACT_START_BUFFERING;
#endif
                        break;		
		    case MS_COMPONENT_SUBTITLES:
			MS_ASSERT_ZERO("Sub-titles is not a relevant component for ABR live");
		    case MS_COMPONENT_TYPE_INVALID:
		    case MS_COMPONENT_TYPE_LAST:
			MS_ASSERT_ZERO("Invalid component");
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
			break;
		} /* end of switch on component */

		break;

	    case MS_XCON_TYPE_UDP_CLIENT:
		action_list.xcon_type = MS_XCON_TYPE_UDP_CLIENT;
		switch (p_item_control_component->component)
		{
		    case MS_COMPONENT_VIDEO:
			action_list.actions_bit_map = 
			    E_ITEM_UDP_CLIENT_ACT_START_DECODING_VIDEO;
			break;
		    case MS_COMPONENT_AUDIO:
			action_list.actions_bit_map = 
			    E_ITEM_UDP_CLIENT_ACT_START_DECODING_AUDIO;
			break;
		    case MS_COMPONENT_SUBTITLES:
			MS_ASSERT_ZERO("Sub-titles is not a relevant.");
		    case MS_COMPONENT_TYPE_INVALID:
		    case MS_COMPONENT_TYPE_LAST:
			MS_ASSERT_ZERO("Invalid component");
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
			break;
		} /* end of switch on component */
		break;
	    case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
#ifdef MS_DTT_TEST
		action_list.xcon_type = MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX;
		switch (p_item_control_component->component)
		{
		    case MS_COMPONENT_VIDEO:
			action_list.actions_bit_map = 
			    E_ITEM_DTT_ACT_START_DECODING_VIDEO;
			break;
		    case MS_COMPONENT_AUDIO:
			action_list.actions_bit_map = 
			    E_ITEM_DTT_ACT_START_DECODING_AUDIO;
			break;
		    case MS_COMPONENT_SUBTITLES:
			MS_ASSERT_ZERO("Sub-titles is not a relevant.");
		    case MS_COMPONENT_TYPE_INVALID:
		    case MS_COMPONENT_TYPE_LAST:
			MS_ASSERT_ZERO("Invalid component");
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
			break;
		} /* end of switch on component */
#else
		MS_ASSERT_ZERO("There are no video/audio components in this xcon type");
		break;
#endif
		break;

	case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
		action_list.xcon_type = MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET;
		switch (p_item_control_component->component)
		{
		    case MS_COMPONENT_VIDEO:
			action_list.actions_bit_map = 
			    E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_DECODING_VIDEO |
			    E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_VIDEO_ES_FILTER; 
			break;
		    case MS_COMPONENT_AUDIO:
			action_list.actions_bit_map = 
			    E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_DECODING_AUDIO|
			    E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_AUDIO_ES_FILTER ;
			break;

		    case MS_COMPONENT_SUBTITLES:
			MS_ASSERT_ZERO("subtitles not yet supported");
			break;
			
		    case MS_COMPONENT_TYPE_INVALID:
		    case MS_COMPONENT_TYPE_LAST:
			MS_ASSERT_ZERO("Invalid component");
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
			break;
		} /* end of switch on component */
		break;

	    case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	    case MS_XCON_TYPE_LOCAL_RECORD:
	    case MS_XCON_TYPE_DISK_COPY:
	    case MS_XCON_TYPE_FILE_TRANSFER:
	    case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
		case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
			MS_ASSERT_ZERO("There are no video/audio components in this xcon type");
		break;
	    
	    case MS_XCON_TYPE_INVALID:
	    case MS_XCON_TYPE_LAST:
		MS_ASSERT_ZERO("Invalid xcon type");
		break;
	    case MS_XCON_TYPE_LOCAL_LIVE:
	    case MS_XCON_TYPE_SERVER_EXPORT:
	    case MS_XCON_TYPE_SERVER_LIVE:
	    case MS_XCON_TYPE_LIVE_TO_NET:
	    case MS_XCON_TYPE_SERVER_PLAYBACK:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	    case MS_XCON_TYPE_CLIENT_IMPORT:
	    case MS_XCON_TYPE_IPTV_LIVE:
	    case MS_XCON_TYPE_IPTV_RECORD:
	    case MS_XCON_TYPE_UDP_TO_DEMUX:
#ifdef HIJACK_CONNECTION_FOR_TESTING
		if (ms_test_should_hijack_playback)
		{
		    action_list.xcon_type = MS_XCON_TYPE_UDP_TO_DEMUX;
		    switch (p_item_control_component->component)
		    {
			case MS_COMPONENT_VIDEO:
                        action_list.actions_bit_map =
                            E_ITEM_UDP_CLIENT_ACT_START_DECODING_VIDEO;
                        break;
			case MS_COMPONENT_AUDIO:
                        action_list.actions_bit_map =
                            E_ITEM_UDP_CLIENT_ACT_START_DECODING_AUDIO;
                        break;
			case MS_COMPONENT_SUBTITLES:
			    MS_ASSERT_ZERO("Sub-titles is not a relevant.");
			case MS_COMPONENT_TYPE_INVALID:
			case MS_COMPONENT_TYPE_LAST:
			    MS_ASSERT_ZERO("Invalid component");
			    XERR_RAISE(ms_status, MS_STATUS_ERROR);
			    break;
		    } /* end of switch on component */
		}
#else
		MS_ASSERT_ZERO("There are no video/audio components in this xcon type");
		XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
#endif
		break;
	} /* end of switch on xcon type */
 
	if (p_item_control_component->is_enabled)
	{
#ifdef ENABLE_DYNAMIC
	    if (p_item->GetXconType() == MS_XCON_TYPE_LOCAL_PLAYBACK) 
	    {
		p_splicer = SPLICER_MGR::GetSplicerByXcon(p_item_control_component->xcon);
		if (p_splicer == NULL) 
		{
		    MS_ASSERT_ZERO("splicer with that xcon does not exists"); 
		    XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM); 
		}
		p_splicer->ItemDoActionList(p_item_control_component->xcon,&action_list,NULL,SplicerComponentEnabled); 
	    }
	    else 
	    {
#endif
		p_item->DoActionList(&action_list, NULL, ComponentEnabled);
#ifdef ENABLE_DYNAMIC
            }
#endif
	}
	else
	{
#ifdef ENABLE_DYNAMIC
	    if (p_item->GetXconType() == MS_XCON_TYPE_LOCAL_PLAYBACK) 
	    {
		p_splicer = SPLICER_MGR::GetSplicerByXcon(p_item_control_component->xcon);
		if (p_splicer == NULL) 
		{
		    MS_ASSERT_ZERO("splicer with that xcon does not exists"); 
		    XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM); 
		}
		p_splicer->ItemUndoActionList(p_item_control_component->xcon,&action_list,SplicerComponentDisabled); 
	    }
	    else 
	    {
#endif
		p_item->UndoActionList(&action_list, ComponentDisabled);
#ifdef ENABLE_DYNAMIC
            }
#endif
	}	
    } 
    else
    {
	MS_ASSERT_ZERO("can't find item with that xcon");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }
XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("item control component failed");
	SendNfyState(p_item_control_component->xcon,
		     ms_status,
		     MS_ITEM_ERROR);
    }
}

/*---------------------------------------------------------------------------*/
void MS_MOR::HandleRunItem(_in_ MS_REQ_RUN_ITEM *p_run_item)
/*!<
  \Description: run the item
  \Parameters:
  \- p_run_item: pointer to run_item request
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleRunItem");
    MS_STATUS ms_status = MS_STATUS_OK;

    ITEM *p_item = ITEM_MGR::GetItemByXcon(p_run_item->xcon);

    ITEM_ACTION_LIST action_list;
    XBOOL has_action_list_to_do = XTRUE; /* default is to run an action list */

    if (p_item != NULL)
    {
	action_list.xcon_type = p_item->GetXconType();
	switch (p_item->GetXconType())
	{
	    case MS_XCON_TYPE_LOCAL_PLAYBACK:
		action_list.actions_bit_map = 
		    (uint32_t)E_ITEM_LOCAL_PB_ACT_MMAP_CHUNK_INPUT |
		    (uint32_t)E_ITEM_LOCAL_PB_ACT_START_BUFFERING |
		    (uint32_t)E_ITEM_LOCAL_PB_ACT_START_PLAY;    
		break;
	    case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
#ifdef ENABLE_STREAM_TO_NETWORK
		action_list.actions_bit_map =
			(uint32_t)E_ITEM_PB_TO_NET_ACT_START_PLAY;
		break;
#endif
	    case MS_XCON_TYPE_LIVE_TO_NET:	
#ifdef ENABLE_STREAM_TO_NETWORK
		action_list.actions_bit_map = 		   
			(uint32_t)E_ITEM_LIVE_TO_NET_ACT_START_PLAY;    
#endif		
		break;
	    case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	    case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
		case MS_XCON_TYPE_IP_CLIENT_VOD:
		action_list.actions_bit_map = 
		    (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_MMAP_CHUNK_INPUT |
		    (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_START_BUFFERING |
		    (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_START_PLAY;    
		break;	    
	    case MS_XCON_TYPE_UDP_CLIENT:
	    case MS_XCON_TYPE_UDP_TO_DEMUX:
	    action_list.actions_bit_map = 
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_MMAP_CHUNK_INPUT |
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_START_BUFFERING_IPTV |
		(uint32_t)E_ITEM_UDP_CLIENT_ACT_START_STREAMING;    
	    break;
	    case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
		action_list.actions_bit_map = 
		    (uint32_t)E_ITEM_DTT_ACT_RUN | E_ITEM_DTT_ACT_MMAP_CHUNK_INPUT;
		break;
	    case MS_XCON_TYPE_LOCAL_BDL_RECORD:
                action_list.actions_bit_map =
                    (uint32_t)E_ITEM_LOCAL_BDL_REC_ACT_START_RECORDING;
                break;
	    case MS_XCON_TYPE_LOCAL_RECORD:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_LOCAL_REC_ACT_START_RECORDING |
		    (uint32_t)E_ITEM_LOCAL_REC_ACT_FLUSH_LAST_BUFFER;
		break;
	    case MS_XCON_TYPE_DISK_COPY:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_DISK_COPY_ACT_START_COPY;
		break;
	    case MS_XCON_TYPE_FILE_TRANSFER:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_FILE_TRANSFER_ACT_START_COPY;
		break;
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:			
		has_action_list_to_do = XFALSE;
		break;		
	    case MS_XCON_TYPE_SERVER_EXPORT:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_STREAM_EXPORT_ACT_START_EXPORTING;
		break;
	    case MS_XCON_TYPE_PLAY_USER_CONTENT:
		action_list.actions_bit_map = 
		    (uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_START_PLAY;
		break;
	case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
		action_list.actions_bit_map = 
			/*(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_MMAP_CHUNK_INPUT | has to be done prior to prepare DRM, unlike local PB, moved to prepare stage 2 - ilya */
		    (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_BUFFERING_GET_REQUEST |
			(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_TRANSCODING |
			/*(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_PLAY | ilya does it belong here or in the HttpRequestCallbackDone below?*/
		        (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_PLAY ;
		/* 			(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_HTTP_REQ_RECEIVED | */ /* With upport for SEEK, Does this need to be added back ? */
/* 			(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_CHECK_EOF; */
		break;


	    case MS_XCON_TYPE_INVALID:
	    case MS_XCON_TYPE_LAST:
		MS_ASSERT_ZERO("Invalid xcon type");
		break;

	    case MS_XCON_TYPE_LOCAL_LIVE:
	    case MS_XCON_TYPE_SERVER_LIVE:
	    case MS_XCON_TYPE_SERVER_PLAYBACK:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	    case MS_XCON_TYPE_CLIENT_IMPORT:
	    case MS_XCON_TYPE_CLIENT_VOD:	    
	    case MS_XCON_TYPE_IPTV_LIVE:    
	    case MS_XCON_TYPE_IPTV_RECORD:
			MS_ASSERT_ZERO("Not implemented");
			XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
		break;
	}
	if(has_action_list_to_do == XTRUE)
	{
#ifdef ENABLE_DYNAMIC
	    if (p_item->GetXconType() == MS_XCON_TYPE_LOCAL_PLAYBACK) 
	    {
		SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(p_run_item->xcon);
		if (p_splicer == NULL) 
		{
		    MS_ASSERT_ZERO("splicer with that xcon does not exists"); 
		    XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM); 
		}
		p_splicer->ItemDoActionList(p_run_item->xcon,&action_list,NULL,SplicerRunning); 
	    }
	    else 
	    {
#endif
	    p_item->DoActionList(&action_list, NULL, ItemRunning);
#ifdef ENABLE_DYNAMIC
            }
#endif
	}
	else /* have no action to do, just return with ok status to client */
        {
            SendNfyState(p_run_item->xcon,
                         MS_STATUS_OK,
                         MS_ITEM_RUNNING);
        }	
    }
    else
    {
	MS_ASSERT_ZERO("can't find item with that xcon");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }
XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("run item failed");
	SendNfyState(p_run_item->xcon,
		     ms_status,
		     MS_ITEM_ERROR);
    }
}

/*---------------------------------------------------------------------------*/
void MS_MOR::HandleStopItem(_in_ MS_REQ_STOP_ITEM *p_stop_item)
/*!<
  \Description: stop the item
  \Parameters:
  \- p_stop_item: pointer to stop_item request
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleStopItem");
    MS_STATUS ms_status = MS_STATUS_OK;
    XBOOL has_action_list_to_do = XTRUE; /* default is to run an action list */

    ITEM *p_item = ITEM_MGR::GetItemByXcon(p_stop_item->xcon);
    ITEM_ACTION_LIST action_list;

    if (p_item != NULL)
    {
	action_list.xcon_type = p_item->GetXconType();
	switch (p_item->GetXconType())
	{
	    case MS_XCON_TYPE_LOCAL_PLAYBACK:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_LOCAL_PB_ACT_MMAP_CHUNK_INPUT |
		    (uint32_t)E_ITEM_LOCAL_PB_ACT_START_PLAY |
		    (uint32_t)E_ITEM_LOCAL_PB_ACT_START_BUFFERING;
		break;
	    case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	    case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
		action_list.actions_bit_map =
		    E_ITEM_STREAM_FROM_NET_ACT_START_PLAY |
		    (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_START_BUFFERING |
		    (uint32_t)E_ITEM_STREAM_FROM_NET_ACT_MMAP_CHUNK_INPUT;
		break;
	    case MS_XCON_TYPE_UDP_CLIENT:
	    case MS_XCON_TYPE_UDP_TO_DEMUX:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_UDP_CLIENT_ACT_START_STREAMING |
		    (uint32_t)E_ITEM_UDP_CLIENT_ACT_START_BUFFERING_IPTV |
		    (uint32_t)E_ITEM_UDP_CLIENT_ACT_MMAP_CHUNK_INPUT;
		break;
	    case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
		action_list.actions_bit_map = 
		    (uint32_t)E_ITEM_DTT_ACT_RUN | E_ITEM_DTT_ACT_MMAP_CHUNK_INPUT;
		break;
	    case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_PB_TO_NET_ACT_START_PLAY;
		break;
	    case MS_XCON_TYPE_LIVE_TO_NET:
		action_list.actions_bit_map = 
		    (uint32_t)E_ITEM_LIVE_TO_NET_ACT_START_PLAY;
		break;
	    case MS_XCON_TYPE_CLIENT_VOD:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_CLIENT_VOD_ACT_START_BUFFERING |
		    (uint32_t)E_ITEM_CLIENT_VOD_ACT_START_STREAMING;
		break;
	    case MS_XCON_TYPE_LOCAL_BDL_RECORD:
		action_list.actions_bit_map =
		    E_ITEM_LOCAL_BDL_REC_ACT_START_RECORDING;
		break;
	    case MS_XCON_TYPE_LOCAL_RECORD:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_LOCAL_REC_ACT_START_RECORDING |
		    (uint32_t)E_ITEM_LOCAL_REC_ACT_FLUSH_LAST_BUFFER;
		break;
	    case MS_XCON_TYPE_DISK_COPY:
		action_list.actions_bit_map =
		    E_ITEM_DISK_COPY_ACT_START_COPY;
		break;
	    case MS_XCON_TYPE_FILE_TRANSFER:
		action_list.actions_bit_map =
		    E_ITEM_FILE_TRANSFER_ACT_START_COPY;
		break;
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:			
		has_action_list_to_do = XFALSE;
		break;
	    case MS_XCON_TYPE_SERVER_EXPORT:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_STREAM_EXPORT_ACT_START_EXPORTING;
		break;
	    case MS_XCON_TYPE_PLAY_USER_CONTENT:
		action_list.actions_bit_map = 
		    (uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_START_PLAY;
		break;
	case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
		action_list.actions_bit_map = 
/* 		    (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_MMAP_CHUNK_INPUT | */
		    (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_BUFFERING_GET_REQUEST |
			(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_TRANSCODING |
			(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_PLAY ;/* | */
/* 			(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_HTTP_REQ_RECEIVED | */
/* 			(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_CHECK_EOF; */ /* Is this needed when we add the SEEK support? */
		break;

	    case MS_XCON_TYPE_INVALID:
	    case MS_XCON_TYPE_LAST:
		MS_ASSERT_ZERO("Invalid xcon type");
		break;
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	    case MS_XCON_TYPE_LOCAL_LIVE:
	    case MS_XCON_TYPE_SERVER_LIVE:
	    case MS_XCON_TYPE_SERVER_PLAYBACK:
	    case MS_XCON_TYPE_CLIENT_IMPORT:
	    case MS_XCON_TYPE_IP_CLIENT_VOD:	    
	    case MS_XCON_TYPE_IPTV_LIVE:    
	    case MS_XCON_TYPE_IPTV_RECORD:
			MS_ASSERT_ZERO("Not implemented");
			XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
		break;
	}
	if(has_action_list_to_do == XTRUE)
	{
#ifdef ENABLE_DYNAMIC
        if (p_item->GetXconType() == MS_XCON_TYPE_LOCAL_PLAYBACK) 
	{
	    SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(p_stop_item->xcon);
	    if (p_splicer == NULL) 
	    {
		MS_ASSERT_ZERO("splicer with that xcon does not exists"); 
		XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM); 
	    }
	    p_splicer->ItemUndoActionList(p_stop_item->xcon,&action_list,SplicerStopped); 
	}
	else 
	{
#endif
	p_item->UndoActionList(&action_list, ItemStopped);
#ifdef ENABLE_DYNAMIC
        }
#endif
    }
	else /* has_action_list_to_do = XFALSE, just report ok status ot client*/
	{
	     SendNfyState(p_stop_item->xcon,
			  MS_STATUS_OK,
                          MS_ITEM_STOPPED);	     
	}
    }
    else
    {
	MS_ASSERT_ZERO("can't find item with that xcon");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }
XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("stop item failed");
	SendNfyState(p_stop_item->xcon,
		     ms_status,
		     MS_ITEM_ERROR);
    }
}

void MS_MOR::HandleFreeItem(_in_ MS_REQ_FREE_ITEM *p_free_item)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleFreeItem");
    
    MS_STATUS 		 ms_status = MS_STATUS_OK;
    ITEM_ACTION_LIST 	 action_list;
    ITEM 		*p_item    = ITEM_MGR::GetItemByXcon(p_free_item->xcon);
    
    /* if the free level was not one we would return an error on the caller's thread  */
    MS_ASSERT(p_free_item->level == 1);
    
    memset(&action_list,0,sizeof(action_list));

    if (p_item != NULL)
    {
	if(p_item->GetXconType() == MS_XCON_TYPE_LOCAL_BDL_RECORD)
	{
	    action_list.actions_bit_map =
		E_ITEM_LOCAL_BDL_REC_ACT_PREPARE_TO_RECORD;
	    action_list.xcon_type = p_item->GetXconType();
	    p_item->UndoActionList(&action_list, ItemFreed);
	}
	else
	{
	    MS_ASSERT_ZERO("FreeItem in Evolution is not implemented in any xcon but BDL!");
	    XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
	}
    }
    else 
    {
	MS_ASSERT_ZERO("can't find item with that xcon");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("stop item failed");
	SendNfyState(p_free_item->xcon,
		     ms_status,
		     MS_ITEM_ERROR);
    }
}

/*---------------------------------------------------------------------------*/
void MS_MOR::HandleSetSpeed(_in_ MS_REQ_SET_SPEED *p_set_speed)
/*!<
  \Description: set_speed the item
  \Parameters:
  \- p_set_speed: pointer to set_speed request
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleSetSpeed");
    MS_STATUS ms_status = MS_STATUS_OK;

    ITEM *p_item = ITEM_MGR::GetItemByXcon(p_set_speed->xcon);
    ITEM_ACTION_LIST action_list;
    ITEM_PARAMS params;

    /* create the params bag for the item */
    memset(&params, 0, sizeof(params));
    params.params_bit_mask = (uint32_t)E_ITEM_PARAM_TYPE_SPEED;
    params.speed = (int32_t)p_set_speed->speed;

    if (p_item != NULL)
    {
	action_list.xcon_type = p_item->GetXconType();
	switch (p_item->GetXconType())
	{
	    case MS_XCON_TYPE_LOCAL_PLAYBACK:
		action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_PB_ACT_SET_SPEED;
		break;
	    case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
		action_list.actions_bit_map = (uint32_t)E_ITEM_PB_TO_NET_ACT_SET_SPEED;
		break;
	    case MS_XCON_TYPE_CLIENT_VOD:
		action_list.actions_bit_map = (uint32_t)E_ITEM_CLIENT_VOD_ACT_SET_SPEED;
		break;
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:			
		action_list.actions_bit_map = (uint32_t)E_ITEM_ABR_LIVE_ACT_SET_SPEED;
		break;		
	    case MS_XCON_TYPE_PLAY_USER_CONTENT:
		action_list.actions_bit_map = 
		    (uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_SET_SPEED;
		break;

	    case MS_XCON_TYPE_INVALID:
	    case MS_XCON_TYPE_LAST:
		MS_ASSERT_ZERO("Invalid xcon type");
		break;
	    case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	    case MS_XCON_TYPE_UDP_CLIENT:
	    case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	    case MS_XCON_TYPE_UDP_TO_DEMUX:
#if defined HIJACK_CONNECTION_FOR_TESTING

		/* temp solution as there is no set speed for this chain, but we hijack normal playabck.*/
		XDEBUG_TRACE1_0("implement empty set speed");
		SendNfySpeed(p_set_speed->xcon, XTRUE, MS_STATUS_OK, p_set_speed->speed);
		return;
#else
		XDEBUG_ASSERT_ZERO("Not expected");
		XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
#endif /* HIJACK_CONNECTION_FOR_TESTING */
		break;
	    case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
#if defined HIJACK_CONNECTION_FOR_TESTING
		/*if we are in MS test env we need a way to call pmt processing complete.
		 this hook allows us to do it by doing set speed to a specific unsupported speed*/
		if(params.speed == MS_MEDIASHARE_SET_SPEED_HOOK_FOR_PMT_PROCESSING_DONE)
		{
		    /*build pmt processing params*/
		    XDEBUG_TRACE1_0("Hijacking set speed for PMT processind done!");
		    MS_REQ_PMT_PROCESSING_DONE pmt_processing_done;
		    pmt_processing_done.xcon = p_set_speed->xcon;
		    HandlePmtProcessingComplete(&pmt_processing_done);
		    return;
		}
#endif
		action_list.actions_bit_map = (uint32_t)E_ITEM_PLAY_FROM_HORIZONTAL_ACT_SET_SPEED;
		break;
	    case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	    case MS_XCON_TYPE_IP_CLIENT_VOD:
	    case MS_XCON_TYPE_LOCAL_RECORD:
	    case MS_XCON_TYPE_LOCAL_LIVE:
	    case MS_XCON_TYPE_SERVER_LIVE:
	    case MS_XCON_TYPE_SERVER_PLAYBACK:
	    case MS_XCON_TYPE_SERVER_EXPORT:
	    case MS_XCON_TYPE_LIVE_TO_NET:
	    case MS_XCON_TYPE_DISK_COPY:
	    case MS_XCON_TYPE_FILE_TRANSFER:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	    case MS_XCON_TYPE_CLIENT_IMPORT:
	    case MS_XCON_TYPE_IPTV_LIVE:
	    case MS_XCON_TYPE_IPTV_RECORD:
		case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
			MS_ASSERT_ZERO("Not implemented");
			XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
		break;
	}
	p_item->DoActionList(&action_list, &params, ItemSpeedSet);
    }
    else
    {
	MS_ASSERT_ZERO("can't find item with that xcon");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }
XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("set speed failed");
	SendNfySpeed(p_set_speed->xcon,
			  XTRUE, ms_status, 0);
    }
}

/*---------------------------------------------------------------------------*/
void MS_MOR::HandleGetSpeed(_in_ MS_REQ_GET_SPEED *p_get_speed)
/*!<
  \Description: get_speed the item
  \Parameters:
  \- p_get_speed: pointer to get_speed request
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleGetSpeed");
    MS_STATUS ms_status = MS_STATUS_OK;

    ITEM *p_item = ITEM_MGR::GetItemByXcon(p_get_speed->xcon);
    ITEM_ACTION_LIST action_list;
    if (p_item != NULL)
    {
	action_list.xcon_type = p_item->GetXconType();
	switch (p_item->GetXconType())
	{
	    case MS_XCON_TYPE_LOCAL_PLAYBACK:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_LOCAL_PB_ACT_GET_SPEED_POSITION;
		break;
	    case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_PB_TO_NET_ACT_GET_SPEED_POSITION;
		break;
	    case MS_XCON_TYPE_CLIENT_VOD:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_CLIENT_VOD_ACT_GET_SPEED_POSITION;
		break;
	    case MS_XCON_TYPE_PLAY_USER_CONTENT:
		action_list.actions_bit_map = 
		    (uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_GET_SPEED;
		break;
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:			
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_ABR_LIVE_ACT_GET_SPEED;
		break;
	    case MS_XCON_TYPE_INVALID:
	    case MS_XCON_TYPE_LAST:
		MS_ASSERT_ZERO("Invalid xcon type");
		break;
	    case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	    case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	    case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	    case MS_XCON_TYPE_LOCAL_RECORD:
	    case MS_XCON_TYPE_LOCAL_LIVE:
	    case MS_XCON_TYPE_SERVER_EXPORT:
	    case MS_XCON_TYPE_SERVER_LIVE:
	    case MS_XCON_TYPE_SERVER_PLAYBACK:
	    case MS_XCON_TYPE_LIVE_TO_NET:
	    case MS_XCON_TYPE_DISK_COPY:
	    case MS_XCON_TYPE_FILE_TRANSFER:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	    case MS_XCON_TYPE_IP_CLIENT_VOD:	    
	    case MS_XCON_TYPE_CLIENT_IMPORT:
	    case MS_XCON_TYPE_UDP_CLIENT:
	    case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	    case MS_XCON_TYPE_UDP_TO_DEMUX:
	    case MS_XCON_TYPE_IPTV_LIVE:
	    case MS_XCON_TYPE_IPTV_RECORD:
		case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
			MS_ASSERT_ZERO("Not implemented");
			XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
		break;
	}
	p_item->DoActionList(&action_list, NULL, ItemSpeedNfy);

    }
    else
    {
	MS_ASSERT_ZERO("can't find item with that xcon");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }
XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("get speed failed");
	SendNfySpeed(p_get_speed->xcon,
			  XFALSE, ms_status, 0);
    }
}

/*---------------------------------------------------------------------------*/
void MS_MOR::HandleSetPosition(_in_ MS_REQ_SET_POS *p_set_pos)
/*!<
  \Description: sets Item position
  \Parameters:
  \- p_set_pos: pointer to set_pos request
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleSetPosition");
    MS_STATUS ms_status = MS_STATUS_OK;

    ITEM *p_item = ITEM_MGR::GetItemByXcon(p_set_pos->xcon);
    ITEM_ACTION_LIST action_list;
    ITEM_PARAMS params;
    XULONG abs_offset = 0;
    /* create the params bag for the item */
    memset(&params, 0, sizeof(params));
    params.params_bit_mask = (uint32_t)E_ITEM_PARAM_TYPE_POSITION;
    params.pos.from_where = p_set_pos->pos.fromWhere;
    params.pos.type = MS_POSITION_TYPE_BY_TIME;
    
    if(p_set_pos->pos.offset < 0)
    {
	/* set negative XI64.
	   The safest way is to set the positive number and multiply it by 
	   ms_minus_one */
	abs_offset = p_set_pos->pos.offset * (-1);  
	XI64SetLong(&params.pos.time_pos, 0, abs_offset);
	XI64Mul(&params.pos.time_pos, 
		&params.pos.time_pos, 
		&ms_minus_one64);
    }
    else
    {
	XI64SetLong(&params.pos.time_pos, 0, p_set_pos->pos.offset);
    }

    if (p_item != NULL)
    {
	action_list.xcon_type = p_item->GetXconType();
	switch (p_item->GetXconType())
	{
	    case MS_XCON_TYPE_LOCAL_PLAYBACK:
		action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_PB_ACT_SET_POSITION;
		break;
	    case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
		action_list.actions_bit_map = (uint32_t)E_ITEM_PB_TO_NET_ACT_SET_POSITION;
		break;
	    case MS_XCON_TYPE_CLIENT_VOD:
		action_list.actions_bit_map = (uint32_t)E_ITEM_CLIENT_VOD_ACT_SET_POSITION;
		break;
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
		action_list.actions_bit_map = (uint32_t)E_ITEM_ABR_LIVE_ACT_SET_POSITION;
		break;
	    case MS_XCON_TYPE_PLAY_USER_CONTENT:
		action_list.actions_bit_map = 
		    (uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_SET_POSITION;
		break;

	    case MS_XCON_TYPE_INVALID:
	    case MS_XCON_TYPE_LAST:
		MS_ASSERT_ZERO("Invalid xcon type");
		break;
	    case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	    case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	    case MS_XCON_TYPE_UDP_CLIENT:
	    case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	    case MS_XCON_TYPE_UDP_TO_DEMUX:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
		case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
#if defined HIJACK_CONNECTION_FOR_TESTING

		/* temp solution as there is no set speed for this chain, but we hijack normal playabck.*/
		XDEBUG_TRACE1_0("implement empty set position");
		SendNfyPosition(p_set_pos->xcon, XTRUE, MS_STATUS_OK, p_set_pos->pos.offset);
		return;
		break;
#else
		MS_ASSERT_ZERO("Not implemented");
		XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
		break;
#endif /* HIJACK_CONNECTION_FOR_TESTING */
	    case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	    case MS_XCON_TYPE_IP_CLIENT_VOD:
	    case MS_XCON_TYPE_LOCAL_RECORD:
	    case MS_XCON_TYPE_LOCAL_LIVE:
	    case MS_XCON_TYPE_SERVER_LIVE:
	    case MS_XCON_TYPE_SERVER_PLAYBACK:
	    case MS_XCON_TYPE_SERVER_EXPORT:
	    case MS_XCON_TYPE_LIVE_TO_NET:
	    case MS_XCON_TYPE_DISK_COPY:
	    case MS_XCON_TYPE_FILE_TRANSFER:
	    case MS_XCON_TYPE_CLIENT_IMPORT:
	    case MS_XCON_TYPE_IPTV_LIVE:
	    case MS_XCON_TYPE_IPTV_RECORD:
			MS_ASSERT_ZERO("Not implemented");
		XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
		break;
	}
#ifdef ENABLE_DYNAMIC
        if (p_item->GetXconType() == MS_XCON_TYPE_LOCAL_PLAYBACK) 
	{
	    SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(p_set_pos->xcon);
	    if (p_splicer == NULL) 
	    {
		MS_ASSERT_ZERO("splicer with that xcon does not exists"); 
		XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM); 
	    }
	    p_splicer->ItemDoActionList(p_set_pos->xcon,&action_list,&params,SplicerPositionSetCallback); 
	}
	else 
	{
#endif
	p_item->DoActionList(&action_list, &params, ItemPositionSet);
#ifdef ENABLE_DYNAMIC
        }
#endif
    }
    else
    {
	MS_ASSERT_ZERO("can't find item with that xcon");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }
XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("set position failed");
	SendNfyPosition(p_set_pos->xcon,
			XTRUE, ms_status, 0);
    }
}

/*---------------------------------------------------------------------------*/
void MS_MOR::HandleGetPosition(_in_ MS_REQ_GET_POS *p_get_pos)
/*!<
  \Description: get item position
  \Parameters:
  \- p_get_pos: pointer to get_pos request
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleGetPosition");
    MS_STATUS ms_status = MS_STATUS_OK;

    ITEM *p_item = ITEM_MGR::GetItemByXcon(p_get_pos->xcon);
    ITEM_ACTION_LIST action_list;

    if (p_item != NULL)
    {
	action_list.xcon_type = p_item->GetXconType();
	switch (p_item->GetXconType())
	{
	    case MS_XCON_TYPE_LOCAL_PLAYBACK:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_LOCAL_PB_ACT_GET_SPEED_POSITION;
		break;
	    case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_PB_TO_NET_ACT_GET_SPEED_POSITION;
		break;
	    case MS_XCON_TYPE_CLIENT_VOD:
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_CLIENT_VOD_ACT_GET_SPEED_POSITION;
		break;
	    case MS_XCON_TYPE_PLAY_USER_CONTENT:
		action_list.actions_bit_map = 
		    (uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_GET_POSITION;
		break;
	    case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
		action_list.xcon_type = MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER;
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_PLAY_FROM_HORIZONTAL_ACT_GET_SPEED_POSITION;	       
		break;
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:		
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:			
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_ABR_LIVE_ACT_GET_POSITION;
		break;
	    case MS_XCON_TYPE_INVALID:
	    case MS_XCON_TYPE_LAST:
		MS_ASSERT_ZERO("Invalid xcon type");
		break;
	    case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	    case MS_XCON_TYPE_UDP_CLIENT:
	    case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	    case MS_XCON_TYPE_UDP_TO_DEMUX:
#if defined HIJACK_CONNECTION_FOR_TESTING

		/* temp solution as there is no set speed for this chain, but we hijack normal playabck.*/
		XDEBUG_TRACE1_0("implement empty get position");
		SendNfyPosition(p_get_pos->xcon, XFALSE, MS_STATUS_OK, 0);
		return;
		break;
#else
		MS_ASSERT_ZERO("Not implemented");
		XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
		break;
#endif /* HIJACK_CONNECTION_FOR_TESTING */
	    case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	    case MS_XCON_TYPE_IP_CLIENT_VOD:
	    case MS_XCON_TYPE_LOCAL_RECORD:
	    case MS_XCON_TYPE_LOCAL_LIVE:
	    case MS_XCON_TYPE_SERVER_LIVE:
	    case MS_XCON_TYPE_SERVER_PLAYBACK:
	    case MS_XCON_TYPE_SERVER_EXPORT:
	    case MS_XCON_TYPE_LIVE_TO_NET:
	    case MS_XCON_TYPE_DISK_COPY:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	    case MS_XCON_TYPE_FILE_TRANSFER:
	    case MS_XCON_TYPE_CLIENT_IMPORT:
	    case MS_XCON_TYPE_IPTV_LIVE:
	    case MS_XCON_TYPE_IPTV_RECORD:
		case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
			MS_ASSERT_ZERO("Not implemented");
			XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
		break;
	}
#ifdef ENABLE_DYNAMIC
	if (p_item->GetXconType() == MS_XCON_TYPE_LOCAL_PLAYBACK) 
	{
	    SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(p_get_pos->xcon);
	    if (p_splicer == NULL) 
	    {
		MS_ASSERT_ZERO("splicer with that xcon does not exists"); 
		XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM); 
	    }
	    p_splicer->ItemDoActionList(p_get_pos->xcon,&action_list,NULL,SplicerPositionNfy); 
	}
	else 
	{
#endif
	p_item->DoActionList(&action_list, NULL, ItemPositionNfy);
#ifdef ENABLE_DYNAMIC
        }
#endif
    }
    else
    {
	MS_ASSERT_ZERO("can't find item with that xcon");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }
XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("get position failed");
	SendNfyPosition(p_get_pos->xcon,
			XTRUE, ms_status, 0);
    }
}

/*---------------------------------------------------------------------------*/
void MS_MOR::HandleGetDuration(_in_ MS_REQ_GET_DUR *p_get_dur)
/*!<
  \Description: get item duration
  \Parameters:
  \- p_get_dur: pointer to get_dur request
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleGetDuration");
    MS_STATUS ms_status = MS_STATUS_OK;

    ITEM *p_item = ITEM_MGR::GetItemByXcon(p_get_dur->xcon);
    ITEM_ACTION_LIST action_list;

    MS_ASSERT (p_item != NULL);

    action_list.xcon_type = p_item->GetXconType();
    switch (p_item->GetXconType())
    {
	case MS_XCON_TYPE_PLAY_USER_CONTENT:
	    action_list.actions_bit_map = 
		(uint32_t)E_ITEM_PLAY_USER_CONTENT_ACT_GET_DURATION;
	    break;
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
	    action_list.actions_bit_map = 
		(uint32_t)E_ITEM_ABR_LIVE_ACT_GET_DURATION;
	    break;	    
	default:
	    XDEBUG_ERR1_1("get duration is not supported for xcon type: %d",p_item->GetXconType());
	    MS_ASSERT_ZERO("Not implemented");
	    XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
	    break;
    }
    p_item->DoActionList(&action_list, NULL, ItemDurationNfy);

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("get duration failed");
	SendNfyDuration(p_get_dur->xcon,
			ms_status, 0);
    }
}

/*---------------------------------------------------------------------------*/
void MS_MOR::HandleSetBitRate(_in_ MS_REQ_SET_BITRATE *p_set_bitrate)
/*!<
  \Description: set_bitrate of the streaming (set the item params for that)
  \Parameters:
  \- p_set_bitrate: pointer to set bitrate struct
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleSetBitRate");
    MS_STATUS ms_status = MS_STATUS_OK;

    ITEM *p_item = ITEM_MGR::GetItemByXcon(p_set_bitrate->xcon);
    ITEM_ACTION_LIST action_list;
    ITEM_PARAMS params;

    /* create the params bag for the item */
    memset(&params, 0, sizeof(params));
    params.params_bit_mask = (uint32_t)E_ITEM_PARAM_TYPE_BITRATE;
    params.bit_rate.sample_interval_window = p_set_bitrate->sample_interval_window;
    params.bit_rate.bps_bitrate = p_set_bitrate->bps_bitrate;
    params.bit_rate.granularity_quantum = p_set_bitrate->granularity_quantum;
    
    /* verify that the given bit rate aparams are  not "0", 
       as with "0" we can't perform the bit rate correction */ 
    if ((p_set_bitrate->sample_interval_window == 0) || 
	(p_set_bitrate->bps_bitrate == 0) ||
	(p_set_bitrate->granularity_quantum == 0))
    {
	MS_ASSERT_ZERO("one of the given bitrate params is 0 !!");
	XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
    }    
	
    if (p_item != NULL)
    {
	switch (p_item->GetXconType())
	{
	    case MS_XCON_TYPE_FILE_TRANSFER:
		action_list.xcon_type = MS_XCON_TYPE_FILE_TRANSFER;
		action_list.actions_bit_map = (uint32_t)E_ITEM_FILE_TRANSFER_ACT_SET_BITRATE;
		break;
	    case MS_XCON_TYPE_INVALID:
	    case MS_XCON_TYPE_LAST:
		MS_ASSERT_ZERO("Invalid xcon type");
		break;
	    case MS_XCON_TYPE_CLIENT_VOD:
	    case MS_XCON_TYPE_LOCAL_PLAYBACK:
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	    case MS_XCON_TYPE_LOCAL_RECORD:
	    case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	    case MS_XCON_TYPE_SERVER_EXPORT:
	    case MS_XCON_TYPE_LOCAL_LIVE:
	    case MS_XCON_TYPE_SERVER_LIVE:
	    case MS_XCON_TYPE_SERVER_PLAYBACK:
	    case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	    case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
	    case MS_XCON_TYPE_LIVE_TO_NET:
	    case MS_XCON_TYPE_DISK_COPY:
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	    case MS_XCON_TYPE_CLIENT_IMPORT:	    
	    case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	    case MS_XCON_TYPE_PLAY_USER_CONTENT:
	    case MS_XCON_TYPE_IP_CLIENT_VOD:
	    case MS_XCON_TYPE_UDP_CLIENT:
	    case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	    case MS_XCON_TYPE_UDP_TO_DEMUX:
	    case MS_XCON_TYPE_IPTV_LIVE:
	    case MS_XCON_TYPE_IPTV_RECORD:
		case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
			MS_ASSERT_ZERO("Not implemented");
			XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
		break;
	}
	p_item->DoActionList(&action_list, &params, ItemBitRateSet);
    }
    else
    {
	MS_ASSERT_ZERO("can't find item with that xcon");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }
XDEBUG_EXIT_POINT:    
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("set speed failed");
	
	SendNfyBitRate(p_set_bitrate->xcon,
		       XTRUE,
		       ms_status,
		       p_set_bitrate->bps_bitrate);
    }
}

/*---------------------------------------------------------------------------*/
void MS_MOR::HandleGetBitRate(_in_ MS_REQ_GET_BITRATE *p_get_bitrate)
/*!<
  \Description: get the actual bitrate of the streaming (set the item params for that)
  \Parameters:
  \- p_set_bitrate: pointer to get bitrate struct
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleGetBitRate");

    MS_STATUS        ms_status = MS_STATUS_OK;
    ITEM            *p_item = ITEM_MGR::GetItemByXcon(p_get_bitrate->xcon);
    ITEM_ACTION_LIST action_list;
    
    if (p_item != NULL)
    {
	switch (p_item->GetXconType())
	{
	    case MS_XCON_TYPE_FILE_TRANSFER:
		action_list.xcon_type = MS_XCON_TYPE_FILE_TRANSFER;
		action_list.actions_bit_map = 
		    (uint32_t)E_ITEM_FILE_TRANSFER_ACT_GET_BITRATE;
		break;
	    case MS_XCON_TYPE_INVALID:
	    case MS_XCON_TYPE_LAST:
		MS_ASSERT_ZERO("Invalid xcon type");
		break;
	    case MS_XCON_TYPE_LOCAL_PLAYBACK:
	    case MS_XCON_TYPE_CLIENT_VOD:
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	    case MS_XCON_TYPE_LOCAL_RECORD:
	    case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	    case MS_XCON_TYPE_SERVER_EXPORT:
	    case MS_XCON_TYPE_LOCAL_LIVE:
	    case MS_XCON_TYPE_SERVER_LIVE:
	    case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	    case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
	    case MS_XCON_TYPE_LIVE_TO_NET:
	    case MS_XCON_TYPE_SERVER_PLAYBACK:
	    case MS_XCON_TYPE_DISK_COPY:
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	    case MS_XCON_TYPE_CLIENT_IMPORT:	    
	    case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	    case MS_XCON_TYPE_PLAY_USER_CONTENT:
	    case MS_XCON_TYPE_IP_CLIENT_VOD:
	    case MS_XCON_TYPE_UDP_CLIENT:
	    case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	    case MS_XCON_TYPE_UDP_TO_DEMUX:
	    case MS_XCON_TYPE_IPTV_LIVE:
	    case MS_XCON_TYPE_IPTV_RECORD:
		case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
			MS_ASSERT_ZERO("Not implemented");
			XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
		break;
	}
	p_item->DoActionList(&action_list, NULL, ItemBitRateNfy);
    }
    else
    {
	MS_ASSERT_ZERO("can't find item with that xcon");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }
XDEBUG_EXIT_POINT:    
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("GetBitRate Failed");
	SendNfyBitRate(p_get_bitrate->xcon,
		       XFALSE,
		       ms_status,
		       0);
    }
}

/*---------------------------------------------------------------------------*/
void MS_MOR::HandleSavePrivateData(_in_ MS_REQ_SAVE_PDATA *p_save_pdata)
/*!<
  \Description: save private data
  \Parameters:
  \- p_save_pdata: pointer to save_pdata request
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleSavePrivateData");

    ITEM_PARAMS params;
    ITEM_ACTION_LIST action_list;
    MS_STATUS ms_status = MS_STATUS_OK;

    ITEM *p_item = ITEM_MGR::GetItemByXcon(p_save_pdata->xcon);
    if (p_item != NULL)
    {
	/* create the pmt param bag */
	memset(&params, 0, sizeof(params));
	params.params_bit_mask = (uint32_t)E_ITEM_PARAM_TYPE_PMT;
	params.pmt.size = p_save_pdata->size;
	params.pmt.data = p_save_pdata->p_data;

	/* create the action */
	action_list.xcon_type = MS_XCON_TYPE_LOCAL_RECORD;
	action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_REC_ACT_SAVE_PMT;

        if (p_item->GetXconType() == MS_XCON_TYPE_LOCAL_BDL_RECORD)
        {
            /* Replace this with an XERR_RAISE, once we can afford the assert */
            SendFinishedSavingPrivateData(
                    p_save_pdata->xcon,
                    MS_STATUS_OK);
            return; 
        }

	/* Do the action */
	p_item->DoActionList(&action_list, &params, PrivateDataSaved);
    }
    else
    {
	MS_ASSERT_ZERO("can't find item with that xcon");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }
XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("save private data failed");
	/* record error status */
	SendFinishedSavingPrivateData(
	    p_save_pdata->xcon,
	    ms_status);
    }
}

/*---------------------------------------------------------------------------*/
void MS_MOR::HandleAddPmtToRecordedFile(_in_ MS_REQ_ADD_PMT *p_add_pmt)
/*!<
  \Description: Add PMT to stream
  \Parameters:
  \- p_add_pmt: pointer to the PMT info
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleAddPmtToRecordedFile");
    
    ITEM_PARAMS params;
    ITEM_ACTION_LIST action_list;
    MS_STATUS ms_status = MS_STATUS_OK;

    ITEM *p_item = ITEM_MGR::GetItemByXcon(p_add_pmt->xcon);
    if (p_item != NULL)
    {
	/* create the pmt param bag */
	memset(&params, 0, sizeof(params));
	params.add_pmt.size    	 	 = p_add_pmt->size;
	params.add_pmt.p_pmt   	 	 = p_add_pmt->p_pmt;
	params.add_pmt.pid     	 	 = p_add_pmt->pid;
	params.add_pmt.frequency 	 = p_add_pmt->frequency;
	/* The CB function to perform the PMT blob encryption by */
	params.add_pmt.pmt_encryption_func = EncryptDataBlobCB;

	params.params_bit_mask = (uint32_t)E_ITEM_PARAM_TYPE_RECORDING_PMT_INFO;

	/* create the action */
	action_list.xcon_type = p_item->GetXconType();

	if(action_list.xcon_type == MS_XCON_TYPE_LOCAL_RECORD)
	{
	    action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_REC_ACT_ADD_PMT_TO_STREAM;
	}
	else
	{
	    XDEBUG_ERR1_0("currently add pmt to stream implemented for local recording only");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}
	
	/* Do the action */
	p_item->DoActionList(&action_list, &params, PmtAddedToRecordedFile);
    }
    else
    {
	MS_ASSERT_ZERO("can't find item with that xcon");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("add PMT to stream has failed");
	/* record error status */
	FinishedAddingPMTToRecording(p_add_pmt->xcon,
				     MS_STATUS_ERROR);
    }
    return;
}


/*---------------------------------------------------------------------------*/
void MS_MOR::HandleAdvanceFrames(_in_ MS_REQ_ADVANCE_FRAMES *p_advance_frames)
/*!<
  \Description: Advances frames in a specific playback item.
  \Parameters:
  \- p_advance_frames: pointer to advance_frames request
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleAdvanceFrames");
    MS_STATUS ms_status = MS_STATUS_OK;

    ITEM *p_item = ITEM_MGR::GetItemByXcon(p_advance_frames->xcon);
    if (p_item != NULL)
    {
	/* this function not supported */
	XDEBUG_ERR1_0("AdvanceFrames not supported\n");
	XERR_RAISE(ms_status, MS_STATUS_NOT_IMPLEMENTED);
    }
    else
    {
	MS_ASSERT_ZERO("can't find item with that xcon");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }
XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	SendNfyFramesAdvanced(p_advance_frames->xcon,
			      ms_status);
    }
}

/*---------------------------------------------------------------------------*/
void MS_MOR::HandleStartMonitor(_in_ MS_REQ_MONITOR *p_monitor)
/*!<
  \Description: add monitor.
  \Parameters:
  \- p_add_monitor: pointer to add_monitor request
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleStartMonitor");

    MS_STATUS            ms_status = MS_STATUS_OK;
    ITEM                 *p_item;
    MS_ITEM_EVENT        ms_item_event;
    ITEM_MONITOR_REQUEST monitor_req;
    MS_MONITOR_CLIENT    client_copy;

    /* find this monitor ID */
    MS_PORT_AcquireSemaphore(MonitorsDatabaseSem);

    /* make sure we can find the monitor */
    if (EXTRACT_MONITOR_INDEX_FROM_MONITOR_ID(p_monitor->monitorId) >= 
	MAX_MONITOR_CLIENTS)
    {
	MS_ASSERT_ZERO("cannot find monitor");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    XDEBUG_TRACE1_2("-MS_API- starting monitor with id %d at index %d",
		    p_monitor->monitorId, 
		    EXTRACT_MONITOR_INDEX_FROM_MONITOR_ID(p_monitor->monitorId));

    memcpy (&client_copy,
	    &MonitorClients[EXTRACT_MONITOR_INDEX_FROM_MONITOR_ID(p_monitor->monitorId)],
	    sizeof (MS_MONITOR_CLIENT));

    /* release semaphore now, before we pass request to item and we have no 
       idea what could happen... */
    MS_PORT_ReleaseSemaphore(MonitorsDatabaseSem);

    /* validate item */
    p_item = ITEM_MGR::GetItemByXcon(client_copy.xcon);
    if (p_item == NULL)
    {
	MS_ASSERT_ZERO("can't find item with that xcon");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }

    /* prepare request data */
    switch (client_copy.monitorRequest.type)
    {
        /* to check if can improve - the block appears twice... */
	case MS_MONITOR_TYPE_NFY_PROGRESS_IN_POSITION:
	    monitor_req.type = E_ITEM_MONITOR_TYPE_NFY_PROGRESS_IN_POSITION; 
	    monitor_req.min_time_between_notifications = 
		client_copy.monitorRequest.min_time_between_notifications;
	    monitor_req.is_min_time_defined = 
		client_copy.monitorRequest.is_min_time_defined;
	    monitor_req.max_time_between_notifications = 
		client_copy.monitorRequest.max_time_between_notifications;
	    monitor_req.is_max_time_defined = 
		client_copy.monitorRequest.is_max_time_defined;
	    monitor_req.u.notify_msec_position_change = 
		client_copy.monitorRequest.data.notify_msec_position_change; 
	    break;

	case MS_MONITOR_TYPE_NFY_PROGRESS_IN_BYTES:
	    monitor_req.type = E_ITEM_MONITOR_TYPE_NFY_PROGRESS_IN_BYTES; 
	    monitor_req.min_time_between_notifications = 
		client_copy.monitorRequest.min_time_between_notifications;
	    monitor_req.is_min_time_defined = 
		client_copy.monitorRequest.is_min_time_defined;
	    monitor_req.max_time_between_notifications = 
		client_copy.monitorRequest.max_time_between_notifications;
	    monitor_req.is_max_time_defined = 
		client_copy.monitorRequest.is_max_time_defined;
	    monitor_req.u.notify_bytes_progressed =
		client_copy.monitorRequest.data.notify_bytes_progressed; 
	    break;
	    
	case MS_MONITOR_TYPE_INVALID:
	case MS_MONITOR_TYPE_LAST:
	    XDEBUG_ERR1_0("illegal notification request\n");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }

    ms_status = p_item->StartMonitor (p_monitor->monitorId,&monitor_req);

    if (ms_status != MS_STATUS_OK)
    {
	XDEBUG_ERR1_0("No filter can generate the required notification");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

XDEBUG_EXIT_POINT:   
 
    /* send a notification with error status. 
       client does not have to stop this monitor */    
    /* if the monitor ID was not found, we cannot send back any error..*/
   if ((ms_status != MS_STATUS_OK) && 
	(client_copy.monitorId != 0) && 
	client_copy.callback )
   {
       ms_item_event.type = MS_ITEM_EVENT_MONITOR_STOPPED;

       SendNfyItemMonitor(client_copy.xcon,
			  client_copy.callback,
			  client_copy.monitorId,
			  ms_status,
			  &ms_item_event);
   }
}

/*---------------------------------------------------------------------------*/
void MS_MOR::HandleStopMonitor(_in_ MS_REQ_MONITOR *p_monitor)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleStopMonitor");

    MS_STATUS            ms_status = MS_STATUS_OK;
    ITEM                 *p_item;
    MS_ITEM_EVENT        ms_item_event;
    ITEM_MONITOR_TYPE    item_monitor_type = E_ITEM_MONITOR_TYPE_INVALID;
    MS_MONITOR_CLIENT    client_copy;

    /* find this monitor ID */
    MS_PORT_AcquireSemaphore(MonitorsDatabaseSem);

    /* make sure we can find the monitor */
    if (EXTRACT_MONITOR_INDEX_FROM_MONITOR_ID(p_monitor->monitorId) >= 
	MAX_MONITOR_CLIENTS)
    {
	MS_ASSERT_ZERO("cannot find monitor");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    memcpy (&client_copy,
	    &MonitorClients[EXTRACT_MONITOR_INDEX_FROM_MONITOR_ID(p_monitor->monitorId)],
	    sizeof (MS_MONITOR_CLIENT));

    XDEBUG_TRACE1_3("-MS_API- stopping monitor with id %d at index %d, xcon=%d.",
		    p_monitor->monitorId, 
		    EXTRACT_MONITOR_INDEX_FROM_MONITOR_ID(p_monitor->monitorId),
		    client_copy.xcon);

    /* release semaphore now, before we pass request to item and we have no 
       idea what could happen... */
    MS_PORT_ReleaseSemaphore(MonitorsDatabaseSem);

    /* validate item */
    p_item = ITEM_MGR::GetItemByXcon(client_copy.xcon);
    if (p_item == NULL)
    {
	MS_ASSERT_ZERO("can't find item with that xcon");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }

    /* pass request to item */
    switch (client_copy.monitorRequest.type)
    {
	case MS_MONITOR_TYPE_NFY_PROGRESS_IN_POSITION:
	    item_monitor_type = E_ITEM_MONITOR_TYPE_NFY_PROGRESS_IN_POSITION;
	    break;
	case MS_MONITOR_TYPE_NFY_PROGRESS_IN_BYTES:
	    item_monitor_type = E_ITEM_MONITOR_TYPE_NFY_PROGRESS_IN_BYTES;
	    break;
	case MS_MONITOR_TYPE_INVALID:
	case MS_MONITOR_TYPE_LAST:
	    XDEBUG_ERR1_0("illegal notification request\n");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }

    ms_status = p_item->StopMonitor ( 
	p_monitor->monitorId,
	item_monitor_type);

    if (ms_status != MS_STATUS_OK)
    {
	XDEBUG_ERR1_0("Monitor stopping failed");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

XDEBUG_EXIT_POINT:   

    /* send a notification with stop status */    
    ms_item_event.type = MS_ITEM_EVENT_MONITOR_STOPPED;
    
    /* if the monitor ID was not found, we cannot send back any error..*/
    if ((client_copy.monitorId != 0) && client_copy.callback)
    {
	SendNfyItemMonitor(client_copy.xcon,
			   client_copy.callback,
			   client_copy.monitorId,
			   ms_status,
			   &ms_item_event);
    }
}

/*---------------------------------------------------------------------------*/
void MS_MOR::HandleGetFileTransferInfo(
    _in_ MS_REQ_GET_FILE_TRANSFER_INFO *p_get_ft_info)
/*!<
  \Description: get file transfer info. Currently implemented only for PDL xcon.
  \Parameters:
  \- p_get_ft_info: pointer to get_ft_info request
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleGetFileTransferInfo");
    MS_STATUS ms_status = MS_STATUS_OK;

    ITEM *p_item = ITEM_MGR::GetItemByXcon(p_get_ft_info->xcon);
    ITEM_ACTION_LIST action_list;

    ITEM_PARAMS params;

    /* create the params bag for the item */
    memset(&params, 0, sizeof(params));
    params.params_bit_mask = (uint32_t)E_ITEM_PARAM_TYPE_FILE_TRANSFER_INFO; 
    params.ft_info.type = p_get_ft_info->ft_info_type;
    
    if (p_item != NULL)
    {
	switch (p_item->GetXconType())
	{
	    case MS_XCON_TYPE_FILE_TRANSFER:
		action_list.xcon_type = MS_XCON_TYPE_FILE_TRANSFER;
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_FILE_TRANSFER_ACT_GET_FILE_TRANSFER_INFO;
		break;

	    case MS_XCON_TYPE_INVALID:
	    case MS_XCON_TYPE_LAST:
		MS_ASSERT_ZERO("Invalid xcon type");
		XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
		break;

	    case MS_XCON_TYPE_LOCAL_PLAYBACK:
	    case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	    case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	    case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
	    case MS_XCON_TYPE_LIVE_TO_NET:
	    case MS_XCON_TYPE_CLIENT_VOD:
	    case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	    case MS_XCON_TYPE_LOCAL_RECORD:
	    case MS_XCON_TYPE_LOCAL_LIVE:
	    case MS_XCON_TYPE_SERVER_EXPORT:
	    case MS_XCON_TYPE_SERVER_LIVE:
	    case MS_XCON_TYPE_SERVER_PLAYBACK:
	    case MS_XCON_TYPE_DISK_COPY:
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	    case MS_XCON_TYPE_CLIENT_IMPORT:	    
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:		
	    case MS_XCON_TYPE_PLAY_USER_CONTENT:
	    case MS_XCON_TYPE_IP_CLIENT_VOD:
	    case MS_XCON_TYPE_UDP_CLIENT:
	    case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	    case MS_XCON_TYPE_UDP_TO_DEMUX:
	    case MS_XCON_TYPE_IPTV_LIVE:
	    case MS_XCON_TYPE_IPTV_RECORD:
		case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
			MS_ASSERT_ZERO("Not implemented");
			XERR_RAISE(ms_status, MS_STATUS_NOT_IMPLEMENTED);
		break;
	}
	p_item->DoActionList(&action_list, &params, FileTransferInfoNfy);

    }
    else
    {
	MS_ASSERT_ZERO("can't find item with that xcon");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("get file transfer info failed");
	SendNfyFileTransferInfo(p_get_ft_info->xcon,
				ms_status, 
				&(params.ft_info));
    }
}


/*---------------------------------------------------------------------------*/
void MS_MOR::HandlePmtProcessingComplete (
    _in_ MS_REQ_PMT_PROCESSING_DONE *p_pmt_processing_done)
/*!<
  \Description: get file transfer info. Currently implemented only for PDL xcon.
  \Parameters:
  \- p_get_ft_info: pointer to get_ft_info request
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePmtProcessingComplete");
    MS_STATUS ms_status = MS_STATUS_OK;

    ITEM *p_item = ITEM_MGR::GetItemByXcon(p_pmt_processing_done->xcon);
    ITEM_ACTION_LIST action_list;

    XDEBUG_TRACE1_1("xcon = %d", p_pmt_processing_done->xcon);

    if (p_item != NULL)
    {
	switch (p_item->GetXconType())
	{
	    case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
		action_list.xcon_type = MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER;
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_PLAY_FROM_HORIZONTAL_ACT_PMT_PROCESSING_COMPLETE;
		break;

	    case MS_XCON_TYPE_INVALID:
	    case MS_XCON_TYPE_LAST:
		MS_ASSERT_ZERO("Invalid xcon type");
		XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
		break;
		
	    case MS_XCON_TYPE_PLAY_USER_CONTENT:		
	    case MS_XCON_TYPE_FILE_TRANSFER:
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	    case MS_XCON_TYPE_LOCAL_PLAYBACK:
	    case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	    case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
	    case MS_XCON_TYPE_LIVE_TO_NET:
	    case MS_XCON_TYPE_CLIENT_VOD:
	    case MS_XCON_TYPE_LOCAL_RECORD:
	    case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	    case MS_XCON_TYPE_LOCAL_LIVE:
	    case MS_XCON_TYPE_SERVER_LIVE:
	    case MS_XCON_TYPE_SERVER_PLAYBACK:
	    case MS_XCON_TYPE_DISK_COPY:
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	    case MS_XCON_TYPE_CLIENT_IMPORT:	    
	    case MS_XCON_TYPE_SERVER_EXPORT:
	    case MS_XCON_TYPE_IP_CLIENT_VOD:
	    case MS_XCON_TYPE_UDP_CLIENT:
	    case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	    case MS_XCON_TYPE_UDP_TO_DEMUX:
	    case MS_XCON_TYPE_IPTV_LIVE:
	    case MS_XCON_TYPE_IPTV_RECORD:
		case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
			MS_ASSERT_ZERO("Not implemented");
			XERR_RAISE(ms_status, MS_STATUS_NOT_IMPLEMENTED);
		break;
	}
	p_item->DoActionList(&action_list, NULL, PmtProcessingCompleteNfy);

    }
    else
    {
	MS_ASSERT_ZERO("can't find item with that xcon");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("pmt processing done failed");
	SendNfyPmtProcessingComplete(p_pmt_processing_done->xcon,
				     ms_status);
    }
}
#ifdef ENABLE_DYNAMIC
/*---------------------------------------------------------------------------*/
void MS_MOR::HandleSwitchPointDef (
    _in_ MS_REQ_SWITCH_POINT_DEF *p_switch_point_def_params)
/*!<
  \Description: defines a switch point. 
  \Parameters:
  \- p_switch_point_def_params: pointer to switch point def
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleSwitchPointDef");
    MS_STATUS ms_status = MS_STATUS_OK;
    SPLICER_SWITCH_POINT_DEFINITION switch_point ; 

    SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(p_switch_point_def_params->main_asset); 

    XDEBUG_TRACE1_1("main_asset xcon= %d", p_switch_point_def_params->main_asset);

    if (p_splicer != NULL)
    {
	switch_point.from_playlist_entry_id = p_switch_point_def_params->from_playlist_entry_id ; 
	switch_point.to_playlist_entry_id = p_switch_point_def_params->to_playlist_entry_id ; 
	switch_point.from_xcon = p_switch_point_def_params->from_xcon ; 
	switch_point.to_xcon = p_switch_point_def_params->to_xcon ; 

	MsTransitionPointToSplicerTransitionPoint(&(p_switch_point_def_params->from_transition_point), &(switch_point.from_transition_point)); 
	MsTransitionPointToSplicerTransitionPoint(&(p_switch_point_def_params->to_transition_point), &(switch_point.to_transition_point)); 
	MsTransitionPointToSplicerTransitionPoint(&(p_switch_point_def_params->main_transition_point), &(switch_point.main_transition_point)); 

	ms_status = p_splicer->SwitchPointDef(&switch_point); 
	XERR_GO(MS_STATUS_OK == ms_status); 
    }
    else
    {
	MS_ASSERT_ZERO("can't find item with that xcon");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("Switch point def failed");
    }
}

/*---------------------------------------------------------------------------*/
void MS_MOR::HandleSubstitutionReset (
    _in_ XCONNECTION xcon)
/*!<
  \Description: defines a switch point. 
  \Parameters:
  \- xcon: the connection of the main asset 
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleSubstitutionReset");
    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE1_1("main asset xcon=%d", xcon);

    SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(xcon); 

    if (p_splicer != NULL)
    {
	p_splicer->SubstitutionReset(); 
    }
    else
    {
	MS_ASSERT_ZERO("can't find item with that xcon");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("reset substitution failed");
    }
}

/*---------------------------------------------------------------------------*/
void MS_MOR::MsTransitionPointToSplicerTransitionPoint(_in_ MS_TRANSITION_POINT_DEFINITION *p_ms_point, 
						       _out_ SPLICER_TRANSITION_POINT_DEFINITION *p_splicer_point)
/*!<
  \Description: copies a ms transition point into splicer transition point.
  \Parameters:
  \- p_ms_point : [in] pointer to ms transition point struct 
  \- p_splicer_point : [out] pointer to splicer point struct 
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XI64Set(&(p_splicer_point->pts), &(p_ms_point->pts)); 
    XI64Set(&(p_splicer_point->packet_number), &(p_ms_point->packet_number)); 
    XI64Set(&(p_splicer_point->pos_time), &(p_ms_point->pos_time)); 
    p_splicer_point->data_type_bitmask = (SPLICER_TRANSITION_POINT_DATA_TYPE)0 ; 
    if (XTRUE == p_ms_point->is_pts_valid)
    {
	p_splicer_point->data_type_bitmask = 
	    (SPLICER_TRANSITION_POINT_DATA_TYPE)((int)p_splicer_point->data_type_bitmask | SPLICER_TRANSITION_POINT_DATA_TYPE_PTS) ; 
    }
    
    if (XTRUE == p_ms_point->is_pos_time_valid)
    {
	p_splicer_point->data_type_bitmask = 
	    (SPLICER_TRANSITION_POINT_DATA_TYPE)((int)p_splicer_point->data_type_bitmask |SPLICER_TRANSITION_POINT_DATA_TYPE_PACKET_NUMBER); 
    }

    if (XTRUE == p_ms_point->is_packet_number_valid)
    {
	p_splicer_point->data_type_bitmask = 
	    (SPLICER_TRANSITION_POINT_DATA_TYPE)((int)p_splicer_point->data_type_bitmask | SPLICER_TRANSITION_POINT_DATA_TYPE_TIME); 
    }
}
#endif

/*---------------------------------------------------------------------------*/
void MS_MOR::HandleUpdateMulticast (
    _in_ MS_REQ_MULTICAST_UPDATE *p_update_multicast)
/*!<
  \Description: Update multicast addresses
  \Parameters:
  \- p_update_multicast: pointer to multicast request's data
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleUpdateMulticast");
    MS_STATUS ms_status = MS_STATUS_OK;

    ITEM *p_item = ITEM_MGR::GetItemByXcon(p_update_multicast->xcon);
    ITEM_ACTION_LIST action_list;
    ITEM_PARAMS params;

    /* create the params bag for the item */
    memset(&params, 0, sizeof(params));
    params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;
    params.net_descriptors.p_multicast_request = p_update_multicast->p_data;
    params.net_descriptors.net_params_bit_mask |= E_ITEM_NET_PARAM_TYPE_MULTICAST_REQUEST;
    
    if (p_item != XNULL)
    {
	switch (p_item->GetXconType())
	{
	    case MS_XCON_TYPE_UDP_TO_DEMUX:
		action_list.xcon_type = MS_XCON_TYPE_UDP_TO_DEMUX;
		action_list.actions_bit_map = (uint32_t)E_ITEM_UDP_CLIENT_ACT_UPDATE_MULTICAST;
		break;
	    case MS_XCON_TYPE_INVALID:
	    case MS_XCON_TYPE_LAST:
		MS_ASSERT_ZERO("Invalid xcon type");
		break;
	    case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	    case MS_XCON_TYPE_UDP_CLIENT:
	    case MS_XCON_TYPE_FILE_TRANSFER:
	    case MS_XCON_TYPE_CLIENT_VOD:
	    case MS_XCON_TYPE_LOCAL_PLAYBACK:
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	    case MS_XCON_TYPE_LOCAL_RECORD:
	    case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	    case MS_XCON_TYPE_SERVER_EXPORT:
	    case MS_XCON_TYPE_LOCAL_LIVE:
	    case MS_XCON_TYPE_SERVER_LIVE:
	    case MS_XCON_TYPE_SERVER_PLAYBACK:
	    case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	    case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
	    case MS_XCON_TYPE_LIVE_TO_NET:
	    case MS_XCON_TYPE_DISK_COPY:
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	    case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	    case MS_XCON_TYPE_PLAY_USER_CONTENT:
	    case MS_XCON_TYPE_IP_CLIENT_VOD:
	    case MS_XCON_TYPE_CLIENT_IMPORT:
	    case MS_XCON_TYPE_IPTV_LIVE:
	    case MS_XCON_TYPE_IPTV_RECORD:
		case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
			MS_ASSERT_ZERO("Not implemented");
			XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
		break;
	}
	p_item->DoActionList(&action_list, &params, ItemMulticastUpdated);
    }
    else
    {
	MS_ASSERT_ZERO("can't find item with that xcon");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }
XDEBUG_EXIT_POINT:    
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("updating multicast failed");

	SendNfyMulticast(p_update_multicast->xcon,
			 ms_status,
			 p_update_multicast->p_data);
    }
}

/*---------------------------------------------------------------------------*/
MS_STATUS MS_MOR::CheckSupportOfXconType(MS_XCON_TYPE xcon_type)
/*!<
  \Description: Check that requested xcon type is supported by this version
  (or this specific build) of MediaStreamer.
  \Parameters:
  \- xcon_typs  : xconnection type
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CheckSupportOfXconType");
    MS_STATUS ms_status = MS_STATUS_OK;

#ifndef ENABLE_PVR
    if (xcon_type == MS_XCON_TYPE_LOCAL_RECORD ||
	xcon_type == MS_XCON_TYPE_LOCAL_PLAYBACK ||
        xcon_type == MS_XCON_TYPE_LOCAL_BDL_RECORD ||
	xcon_type == MS_XCON_TYPE_PLAY_USER_CONTENT)
    {
	MS_ASSERT_ZERO("this mediastreamer was built without pvr "
		       "capabilities");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
#endif

#ifndef ENABLE_STREAM_FROM_NETWORK
    if (xcon_type == MS_XCON_TYPE_STREAM_FROM_NETWORK)
    {
	MS_ASSERT_ZERO("this mediastreamer was built without stream "
		       "from network capabilities");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
#endif

#ifndef ENABLE_UDP_CLIENT
    if ((xcon_type == MS_XCON_TYPE_UDP_CLIENT) ||
	(xcon_type == MS_XCON_TYPE_UDP_TO_DEMUX))
    {
	MS_ASSERT_ZERO("this mediastreamer was built without udp "
		       "client capabilities");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
#endif

#ifndef ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK
    if (xcon_type == MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER)

    {
	MS_ASSERT_ZERO("this mediastreamer was built without playback "
		       "from horizontal network capabilities");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
#endif /* ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK */

#ifndef ENABLE_STREAM_TO_NETWORK
    if (xcon_type == MS_XCON_TYPE_PLAYBACK_TO_NETWORK)
    {
	MS_ASSERT_ZERO("this mediastreamer was built without playback "
		       "to network capabilities");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
#endif

#ifndef ENABLE_NETWORK_CLIENT
    if (xcon_type == MS_XCON_TYPE_CLIENT_VOD)
    {
	MS_ASSERT_ZERO("this mediastreamer was built without client "
		       "network capabilities");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
#endif

#ifndef ENABLE_NETWORK_SERVER
    if (xcon_type == MS_XCON_TYPE_SERVER_PLAYBACK)
    {
	MS_ASSERT_ZERO("this mediastreamer was built without server "
		       "network capabilities");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
#endif

#ifndef ENABLE_DISK
    if (xcon_type == MS_XCON_TYPE_DISK_COPY)
    {
	MS_ASSERT_ZERO("this mediastreamer was built without disk "
		       "capabilities");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
#endif

#ifndef ENABLE_FT
    if (xcon_type == MS_XCON_TYPE_FILE_TRANSFER)
    {
	MS_ASSERT_ZERO("this mediastreamer was built without file transfer"
		       "capabilities");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
#endif
    
#ifndef ENABLE_ABR
    if ((xcon_type == MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE) || (xcon_type == MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD))
    {
	MS_ASSERT_ZERO("this mediastreamer was built without ABR live or VOD"
		       "capabilities");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
	
#endif
    
#ifndef MS_STREAM_EXPORT_MOR
    if (xcon_type == MS_XCON_TYPE_SERVER_EXPORT)
    {
	MS_ASSERT_ZERO("this mediastreamer was built without server "
		       "export capabilities");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
#endif

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	XDEBUG_ERR1_1("xcon type %d, is not supported", xcon_type);
    }
    return ms_status;
}

/*---------------------------------------------------------------------------*/
void MS_MOR::MsAPIFrontEndCallback(FRONTEND_NFY_DATA nfy_data)
/*!<
  \Description: This function runs on the frontend server callback, and passes MS
  requests up to the client.
  \Parameters:
  \- nfy_data  :  data specific for each request
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MsAPIFrontEndCallback");
    NFY_MSG    		*p_req 	    = NULL;
    char          	*p_pmt;
    char          	*p_ecm;
    MS_PRIVATE_DATA      ms_private_data;
    MS_MULTICAST_REQUEST multicast_req;
    char ecm_packet_title[25] 		  = "------ECM-frontend-----";    

	    
    p_req = (NFY_MSG*)nfy_data.data.nfy_requested_data.p_arg;
    
    /* sanity checks */
    MS_ASSERT(nfy_data.type == E_FRONTEND_NFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.data.nfy_requested_data.arg_size == sizeof(NFY_MSG) || 
	      ((p_req->tag == E_MS_NFY_PMT) && ((nfy_data.data.nfy_requested_data.arg_size) < (int)(sizeof(NFY_MSG)+ MAX_PMT_SIZE ))) ||
	      ((p_req->tag == E_MS_NFY_ECM) && (nfy_data.data.nfy_requested_data.arg_size) < (int)(sizeof(NFY_MSG)+ MAX_ECM_SIZE )));

    MS_ASSERT((p_req->tag >= E_MS_NFY_TAG_INVALID) &&
	      (p_req->tag <= E_MS_NFY_TAG_LAST));
    
    XDEBUG_TRACE1_1("got %s ", ClientNfyTypeToString(p_req->tag));

    switch (p_req->tag)
        {
	    case E_MS_NFY_STATE:
		/* print trace message */
		XDEBUG_TRACE1_3(
		    "-MS_API- State Notify: xcon = %d, new state = %s,"
		    "status = %s",
		p_req->xcon,
		ItemStateToString(p_req->nfy.nfy_state.new_state),
		MS_COMMON::StatusToString(p_req->status));
#ifdef MULTI_CLIENT_PATCH
	    if (PDL_NfyState && p_req->xcon == PDL_XCONN)
	    {
		PDL_NfyState(p_req->xcon,
			     p_req->status,
			     p_req->nfy.nfy_state.new_state);
	    } else
#endif /* MULTI_CLIENT_PATCH */
	    if (NfyState)
	    {
		NfyState(p_req->xcon,
			 p_req->status,
			 p_req->nfy.nfy_state.new_state);
		}
		else
		{
		    XDEBUG_TRACE1_0("-MS_API- client isn't registered for "
				    "state notification");
		}

		break;
	    case E_MS_NFY_CONFIG_COMPONENT:
		/* print trace message */
		XDEBUG_TRACE1_4("-MS_API- Config component notify: xcon=%d, operation=%d,"
				"component=%d status=%s",
			    p_req->xcon,
			    p_req->nfy.nfy_config_component.operation,
			    p_req->nfy.nfy_config_component.component,
			    MS_COMMON::StatusToString(p_req->status));
#ifdef MULTI_CLIENT_PATCH
	    if (PDL_NfyConfigComponent && p_req->xcon == PDL_XCONN)
	    {
		PDL_NfyConfigComponent(p_req->xcon,
				       p_req->nfy.nfy_config_component.operation,
				       p_req->nfy.nfy_config_component.component,
				       p_req->status);
		} else
#endif /* MULTI_CLIENT_PATCH */
		if (NfyConfigComponent)
		{
		NfyConfigComponent(p_req->xcon,
				   p_req->nfy.nfy_config_component.operation,
				   p_req->nfy.nfy_config_component.component,
				   p_req->status);
		}
		else
		{
		    XDEBUG_TRACE1_0("-MS_API- client isn't registered for"
				    " config component notification");
		}
		break;

	    case E_MS_NFY_CONTROL_COMPONENT:
		/* print trace message */
		XDEBUG_TRACE1_4("-MS_API- Control component notify: xcon=%d, is_enabled=%d,"
				"component=%d status=%s",
			    p_req->xcon,
			    p_req->nfy.nfy_control_component.is_enabled,
			    p_req->nfy.nfy_control_component.component,
			    MS_COMMON::StatusToString(p_req->status));
#ifdef MULTI_CLIENT_PATCH
	    if (PDL_NfyControlComponent && p_req->xcon == PDL_XCONN)
	    {
		PDL_NfyControlComponent(p_req->xcon,
					p_req->nfy.nfy_control_component.is_enabled,
					p_req->nfy.nfy_control_component.component,
					p_req->status);
		} else
#endif /* MULTI_CLIENT_PATCH */
		if (NfyControlComponent)
		{
		    NfyControlComponent(p_req->xcon,
				       p_req->nfy.nfy_control_component.is_enabled,
				       p_req->nfy.nfy_control_component.component,
				       p_req->status);
		}
		else
		{
		    XDEBUG_TRACE1_0("-MS_API- client isn't registered for"
				    " control component notification");
		}
		break;

	    case E_MS_NFY_SPEED:
		/* print trace message */
		XDEBUG_TRACE1_5(
		    "%s Speed Notify: xcon = %d, is_set = %s,"
				" status = %s, speed = %ld",
		(p_req->nfy.nfy_speed.is_set?"-MS_API-":"-MS_GET_API-"),
		p_req->xcon,
		XBOOL_TO_STRING(p_req->nfy.nfy_speed.is_set),
		MS_COMMON::StatusToString(p_req->status),
		p_req->nfy.nfy_speed.speed);
#ifdef MULTI_CLIENT_PATCH
	    if (PDL_NfySpeed && p_req->xcon == PDL_XCONN)
	    {
		PDL_NfySpeed(p_req->xcon,
			     p_req->nfy.nfy_speed.is_set,
			     p_req->status,
			     p_req->nfy.nfy_speed.speed);
		} else
#endif /* MULTI_CLIENT_PATCH */
		if (NfySpeed)
		{
		NfySpeed(p_req->xcon,
			 p_req->nfy.nfy_speed.is_set,
			 p_req->status,
			 p_req->nfy.nfy_speed.speed);
		}
		else
		{
		    XDEBUG_TRACE1_0("-MS_API- client isn't registered for"
				    " speed notification");
		}
		break;

	    case E_MS_NFY_POS:
		/* print trace message */
		XDEBUG_TRACE1_4(
		    "%s Position Notify: xcon = %d,"
		    " is_set = %s," 
				" new_position = %lu", 
		(p_req->nfy.nfy_pos.is_set?"-MS_API-":"-MS_GET_API-"),
		p_req->xcon, 
		XBOOL_TO_STRING(p_req->nfy.nfy_pos.is_set), 
		p_req->nfy.nfy_pos.new_pos);
#ifdef MULTI_CLIENT_PATCH
	    if (PDL_NfyPosition && p_req->xcon == PDL_XCONN)
	    {
		PDL_NfyPosition(p_req->xcon,
				p_req->nfy.nfy_pos.is_set,
				p_req->status,
				p_req->nfy.nfy_pos.new_pos);
		} else
#endif /* MULTI_CLIENT_PATCH */
		if (NfyPosition)
		{
		NfyPosition(p_req->xcon,
			    p_req->nfy.nfy_pos.is_set,
			    p_req->status,
			    p_req->nfy.nfy_pos.new_pos);
		}
		else
		{
		    XDEBUG_TRACE1_0("-MS_API- client isn't registered for "
				    "position notification");
		}
		break;

	    case E_MS_NFY_DUR:
		/* print trace message */
		XDEBUG_TRACE1_2(
		    "-MS_GET_API- Duration Notify: xcon = %d,"
		    " duration = %lu", 
		p_req->xcon, 
		p_req->nfy.nfy_dur.duration);
		
		NfyDuration(p_req->xcon,
			    p_req->nfy.nfy_dur.duration,
			    p_req->status);
		break;


case E_MS_NFY_BITRATE:

                /* print trace message */
		XDEBUG_TRACE1_4("%s BitRate Notify: xcon = %d,"
				" status = %s , bitrate = %lu",
				p_req->nfy.nfy_bitrate.is_set?"-MS_API-":"-MS_GET_API-",
				p_req->xcon,
				MS_COMMON::StatusToString(p_req->status),
				p_req->nfy.nfy_bitrate.bps_bitrate);
#ifdef MULTI_CLIENT_PATCH
		if (PDL_NfyBitRate && p_req->xcon == PDL_XCONN)
		{
		    PDL_NfyBitRate(p_req->xcon,
				   p_req->nfy.nfy_bitrate.is_set,
				   p_req->status,
				   p_req->nfy.nfy_bitrate.bps_bitrate);
		} else
#endif /* MULTI_CLIENT_PATCH */                
		if (NfyBitRate)
		{
		    NfyBitRate(p_req->xcon,
			       p_req->nfy.nfy_bitrate.is_set,
			       p_req->status,
			       p_req->nfy.nfy_bitrate.bps_bitrate);
		}
		else
		{
		    XDEBUG_TRACE1_0("-MS_API- client isn't registered for "
				    "bitrate notification");
		}
		break;
	    case E_MS_NFY_FRAMES_ADVANCED:
		/* print trace message */
		XDEBUG_TRACE1_2("-MS_API- Frames Advanced Notify: xcon = %d,"
				" status = %s",
			    p_req->xcon,
			    MS_COMMON::StatusToString(p_req->status));
#ifdef MULTI_CLIENT_PATCH
	    if (PDL_NfyFramesAdvanced && p_req->xcon == PDL_XCONN)
		{
		PDL_NfyFramesAdvanced(p_req->xcon, p_req->status);
		} else
#endif /* MULTI_CLIENT_PATCH */
		if (NfyFramesAdvanced)
		{
		NfyFramesAdvanced(p_req->xcon, p_req->status);
		}
		else
		{
		    XDEBUG_TRACE1_0("-MS_API- client isn't registered for "
				    "frames_advanced notification");
		}
		break;

	    case E_MS_NFY_INFO:
		/* print trace message */
		XDEBUG_TRACE1_3("-MS_GET_API- GetXConInfo: xcon = %d,"
				" status = %s, packet_size = %d",
			    p_req->xcon,
			    MS_COMMON::StatusToString(p_req->status),
			    p_req->nfy.nfy_info.packet_size);
#ifdef MULTI_CLIENT_PATCH
	    if (PDL_NfyXConInfo && p_req->xcon == PDL_XCONN)
	    {
		PDL_NfyXConInfo(p_req->xcon,
				p_req->status,
				p_req->nfy.nfy_info.packet_size);
		} else
#endif /* MULTI_CLIENT_PATCH */
		if (NfyXConInfo)
		{
		NfyXConInfo(p_req->xcon,
			    p_req->status,
			    p_req->nfy.nfy_info.packet_size);
		}
		else
		{
		    XDEBUG_TRACE1_0("-MS_API- client isn't registered for "
				    "XConInfo notification");
		}
		break;

	    case E_MS_NFY_PMT:
		/* print trace message */
		XDEBUG_TRACE1_4("-MS_API- Pmt Notify: xcon = %d, size = %d,"
				" packet_num = (%ld, %lu)",
			    p_req->xcon, p_req->nfy.nfy_pmt.size,
			    MSUTILS::XI64Hi(&p_req->nfy.nfy_pmt.start_packet_num),
			    MSUTILS::XI64Low(&p_req->nfy.nfy_pmt.start_packet_num));

	    p_pmt = ((char*)nfy_data.data.nfy_requested_data.p_arg)+sizeof(NFY_MSG);

#ifdef MULTI_CLIENT_PATCH
	    if (PDL_NfyPrivateData && p_req->xcon == PDL_XCONN)
	    {
		PDL_NfyPrivateData(p_req->xcon,
				   MSUTILS::XI64Hi(&p_req->nfy.nfy_pmt.start_packet_num),
				   MSUTILS::XI64Low(&p_req->nfy.nfy_pmt.start_packet_num),
				   p_req->nfy.nfy_pmt.size,
				   p_pmt);
		} else
#endif /* MULTI_CLIENT_PATCH */
		 /* for now this callback used only in ABR connection type, 
		       in the future thi if shoiuld be expended if want to use it in additional connections types */
		    if((NfyPrivateDataEx != NULL) && ((p_req->xcon_type == MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE)||(p_req->xcon_type == MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD)))
		    {
			
			/* calling to extended private data function (allow sending more things in addition to PMT
			   like PAT, ECMs)*/
			ms_private_data.data_type = MS_PRIVATE_DATA_TYPE_PMT;
			ms_private_data.payload.pmt_info.packet_number = p_req->nfy.nfy_pmt.start_packet_num;
			ms_private_data.payload.pmt_info.actual_pmt_size = p_req->nfy.nfy_pmt.size;
			memcpy(ms_private_data.payload.pmt_info.pmt, p_pmt, p_req->nfy.nfy_pmt.size);			
		        
			NfyPrivateDataEx(p_req->xcon,
					 &ms_private_data);
			
		    } 		
		    else if(NfyPrivateData)
		    {
			
#ifndef HIJACK_ABR
			/* verifying that in ABR connection type the NfyPrivateDataEx function was regisdtered */
			MS_ASSERT(p_req->xcon_type != MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE);
			MS_ASSERT(p_req->xcon_type != MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD);

#endif
			NfyPrivateData(p_req->xcon,
				       MSUTILS::XI64Hi(&p_req->nfy.nfy_pmt.start_packet_num),
				       MSUTILS::XI64Low(&p_req->nfy.nfy_pmt.start_packet_num),
				       p_req->nfy.nfy_pmt.size,
				       p_pmt); 
		    }
		else
		{
		    XDEBUG_TRACE1_0("-MS_API- client isn't registered for private"
				    " data notification");
		}
		break;

	    case E_MS_NFY_ECM:
		
		p_ecm = ((char*)nfy_data.data.nfy_requested_data.p_arg)+sizeof(NFY_MSG);
				
		if(NfyPrivateDataEx)
		{
		    /* calling to extended private data function (allow sending more things in addition to PMT
		       like PAT, ECMs)*/
		    ms_private_data.data_type = MS_PRIVATE_DATA_TYPE_ECM;
		    ms_private_data.payload.ecm_info.packet_number = p_req->nfy.nfy_ecm.start_packet_num;		   
		    ms_private_data.payload.ecm_info.actual_ecm_size = p_req->nfy.nfy_ecm.size;
		    ms_private_data.payload.ecm_info.num_packets = p_req->nfy.nfy_ecm.num_ecms; 
		    memcpy(ms_private_data.payload.ecm_info.ecm_block, p_ecm, p_req->nfy.nfy_ecm.size);
		    
		    MSUTILS::PrintPacket(ecm_packet_title,  ms_private_data.payload.ecm_info.ecm_block, 
					 ms_private_data.payload.ecm_info.actual_ecm_size); 

		    NfyPrivateDataEx(p_req->xcon,
				     &ms_private_data);
		}
		
		break;

	    case E_MS_NFY_EOF:
		/* print trace message */
		XDEBUG_TRACE1_2("-MS_API- Eof Notify: xcon = %d, is_eof = %s",
			    p_req->xcon,
			    XBOOL_TO_STRING(p_req->nfy.nfy_eof.is_eof));
#ifdef MULTI_CLIENT_PATCH
	    if (PDL_NfyEof && p_req->xcon == PDL_XCONN)
		{
		PDL_NfyEof(p_req->xcon, p_req->nfy.nfy_eof.is_eof);
		} else
#endif /* MULTI_CLIENT_PATCH */
		if (NfyEof)
		{
		    NfyEof(p_req->xcon, p_req->nfy.nfy_eof.is_eof);
		}
		else
		{
		    XDEBUG_TRACE1_0("-MS_API- client isn't registered for "
				    "EOF notification");
		}
		break;

	    case E_MS_NFY_ITEM_EVENT:
                /* print trace message */
		XDEBUG_TRACE1_2("-MS_API- Item event notify: xcon = %d, "
				"event.type = %d",
			    p_req->xcon,
			    p_req->nfy.nfy_item_event.event.type);
#ifdef MULTI_CLIENT_PATCH
	    if (PDL_NfyItemEvent && p_req->xcon == PDL_XCONN)
		{
		PDL_NfyItemEvent(p_req->xcon, &p_req->nfy.nfy_item_event.event);
		} else
#endif /* MULTI_CLIENT_PATCH */
		if (NfyItemEvent)
		{
		NfyItemEvent(p_req->xcon, &p_req->nfy.nfy_item_event.event);
		}
		else
		{
		    XDEBUG_TRACE1_0("-MS_API- client isn't registered for "
				    "ItemEvent notification");
		}
		break;

	    case E_MS_NFY_ITEM_MONITOR:
                /* print trace message */
		XDEBUG_TRACE1_4("-MS_API- Item monitor notify: xcon = %d, "
				"event.type = %d, monitor_id=%d, status=%s",
			    p_req->xcon,
			    p_req->nfy.nfy_item_monitor.event.type,
			    p_req->nfy.nfy_item_monitor.monitor_id,
			    MS_COMMON::StatusToString(p_req->status));

	    if (p_req->nfy.nfy_item_monitor.callback)
	    {
		MS_ASSERT(p_req->nfy.nfy_item_monitor.monitor_id != 0);
		p_req->nfy.nfy_item_monitor.callback(
		    p_req->xcon,
		    p_req->nfy.nfy_item_monitor.monitor_id,
		    p_req->status,
		    &p_req->nfy.nfy_item_monitor.event);
		}
		else
		{
		    XDEBUG_WARN1_0("client's monitor callback is invalid");
		}
		break;

	    case E_MS_NFY_FILE_TRANSFER_INFO:
		/* print trace message */
		XDEBUG_TRACE1_2("-MS_API- FileTransferInfo Notify: xcon = %d, "
				"status=%s.",
			    p_req->xcon,
			    MS_COMMON::StatusToString(p_req->status));

#ifdef MULTI_CLIENT_PATCH

		/* this request is currently implemented only for PDL! */
	    if (PDL_NfyFileTransferInfo && p_req->xcon == PDL_XCONN)
		{
		if (p_req->status == MS_STATUS_OK)
		    {
			XDEBUG_TRACE1_3("-MS_API- call PDL_NfyFileTransferInfo: "
					"status=%s, info_type=%s, url=[%s].",
				    MS_COMMON::StatusToString(p_req->status),
				    FileTransferInfoRequestTypeToString(
					p_req->nfy.nfy_ft_info.info.type),
				    p_req->nfy.nfy_ft_info.info.data.http_url.url);
                    }

		PDL_NfyFileTransferInfo(p_req->xcon, 
					p_req->status, 
					&p_req->nfy.nfy_ft_info.info); 
		} 
		else
#endif /* MULTI_CLIENT_PATCH */
		{
		    XDEBUG_TRACE1_0("-MS_API- client isn't registered for "
				    "File Transfer Info notification");
		}
		break;

	    case E_MS_NFY_PMT_PROCESSING:
		/* print trace message */
		XDEBUG_TRACE1_2("-MS_API- PmtProcessing Notify: xcon = %d, "
				"status=%s.",
				p_req->xcon,
                                MS_COMMON::StatusToString(p_req->status));
		if (NfyPmtProcessingComplete)
		{
		    NfyPmtProcessingComplete(p_req->xcon, p_req->status);
		}
		else
		{
		    XDEBUG_TRACE1_0("-MS_API- client isn't registered for "
				    "PMT Processing complete notification");
		}
		break;
		
	    case E_MS_NFY_MULTICAST_UPDATED:
                /* print trace message */
		XDEBUG_TRACE1_4("-MS_API- Multicast-update Notify: xcon = %d,"
				" status = %s , action = %d , port = %d",
				p_req->xcon,
				MS_COMMON::StatusToString(p_req->status),
				p_req->nfy.nfy_multicast.p_request->action,
				p_req->nfy.nfy_multicast.p_request->port);
		/* reset action to invalid, to enable subsequent requests to use the same request buffer */
		memset(&multicast_req,0,sizeof(MS_MULTICAST_REQUEST));
		/* copy params into static multicast-request */
		multicast_req.action = p_req->nfy.nfy_multicast.p_request->action;
		memcpy(multicast_req.addr_array, p_req->nfy.nfy_multicast.p_request->addr_array, sizeof(MS_MULTICAST_ADDR) * p_req->nfy.nfy_multicast.p_request->addr_array_size);
		multicast_req.addr_array_size = p_req->nfy.nfy_multicast.p_request->addr_array_size;
		multicast_req.port = p_req->nfy.nfy_multicast.p_request->port;

		p_req->nfy.nfy_multicast.p_request->action = MS_MULTICAST_ACTION_INVALID;

#ifdef HIJACK_CONNECTION_FOR_TESTING
		if(ms_test_should_hijack_this_set_speed == XTRUE)
		{    
		    int speed_to_hijack = 0;
		    MS_TEST_HOOKS_UPDATE_VALUE(E_MS_TEST_HOOKS_VAR_NAME_SPEED_TO_HILACK,
					       &speed_to_hijack);
		    /* call back func. will run on the caller thread. */
		    SendNfySpeed(p_req->xcon, XTRUE, MS_STATUS_OK, speed_to_hijack);
		    ms_test_should_hijack_this_set_speed = 0;
		    break;
		}      
#endif
		if (NfyMulticastUpdated)
		{
		    NfyMulticastUpdated(p_req->xcon,
					p_req->status,
					multicast_req.action,
					multicast_req.addr_array,
					multicast_req.addr_array_size,
					multicast_req.port);    
		}
		else
		{
		    XDEBUG_TRACE1_0("-MS_API- client isn't registered for "
				    "multicast notification");
		}
		break;

	    case E_MS_NFY_UC_COMPONENTS:
		NfyUcComponents(p_req->xcon, p_req->status, &p_req->nfy.nfy_uc_components.components);
		/* TBD: error conditions etc. */
		break;
	    case E_MS_NFY_SWITCH_POINT_DEF:
#ifdef ENABLE_DYNAMIC
		if (NfySpliceEvents != NULL) 
		{
		    XDEBUG_TRACE1_4("-MS_API- -MS_SPLICE- Splice Event Notify: "
				    "event_type=%d,"
				    "main_asset_media_connection=%d,"
				    "speed=%d,"
				    "event_status=%u",
				    p_req->nfy.nfy_splicer_event.event_type, 
				    p_req->xcon,
				    p_req->nfy.nfy_splicer_event.speed,
				    p_req->nfy.nfy_splicer_event.status); 
		    XDEBUG_TRACE1_3("-MS_API- -MS_SPLICE- Splice Event Notify: "
				    "cur_displayed_playlist_entry_id=%u,"
				    "cur_media_connection=%d,"
				    "position_in_cur_entry=%lu",
				    p_req->nfy.nfy_splicer_event.cur_displayed_playlist_entry_id,
				    p_req->nfy.nfy_splicer_event.cur_media_connection, 
				    p_req->nfy.nfy_splicer_event.position_in_cur_entry); 
		    XDEBUG_TRACE1_3("-MS_API- -MS_SPLICE- Splice Event Notify: "
				    "previous_displayed_play_list_entry_id=%u,"
				    "prev_media_connection=%d,"
				    "position_in_prev_entry=%lu",
				    p_req->nfy.nfy_splicer_event.previous_displayed_play_list_entry_id,
				    p_req->nfy.nfy_splicer_event.previous_media_connection,
				    p_req->nfy.nfy_splicer_event.position_in_prev_entry); 

		    NfySpliceEvents(p_req->xcon, 
				    p_req->nfy.nfy_splicer_event.status,
				    p_req->nfy.nfy_splicer_event.speed,
				    (MS_SPLICE_EVENT_TYPE) p_req->nfy.nfy_splicer_event.event_type,
				    p_req->nfy.nfy_splicer_event.cur_displayed_playlist_entry_id,
				    p_req->nfy.nfy_splicer_event.cur_media_connection, 
				    p_req->nfy.nfy_splicer_event.position_in_cur_entry,
				    p_req->nfy.nfy_splicer_event.previous_displayed_play_list_entry_id,
				    p_req->nfy.nfy_splicer_event.previous_media_connection,
				    p_req->nfy.nfy_splicer_event.position_in_prev_entry); 
		}
		else 
		{
		    XDEBUG_ASSERT_ZERO("No event listener was registered for splice events notifications!"); 
		}
#endif
		break ; 
		
	    case E_MS_NFY_RECORDING_PMT_BLOB_READY:
		/* notifying the client that the pmt blob is ready */    
		if(PmtToAddIsReadyCB != NULL)
		{
		    PmtToAddIsReadyCB(p_req->xcon,
				      p_req->status);
		    
		}			
		else
		{
		    MS_ASSERT_ZERO("PmtToAddIsReadyCB is NULL");
		}
		break;
		case E_MS_NFY_NETWORK_CLIENT_LISTENER:
#ifdef ENABLE_STREAM_TO_NETWORK
			XDEBUG_TRACE1_2( "-MS_API- Network client listener: httpserver connection  = 0x%x, cookie = %p",
							 p_req->nfy.nfy_network_client_listener.http_server_connection, p_req->nfy.nfy_network_client_listener.cookie);
			if (g_ms_mor_network_listener != NULL)
			{
				g_ms_mor_network_listener(p_req->nfy.nfy_network_client_listener.http_server_connection, p_req->nfy.nfy_network_client_listener.cookie);
			}
			else
#else
			{
		     MS_ASSERT_ZERO("g_ms_mor_network_listener is NULL or ENABLE_STREAM_TO_NETWORK not defined");
			}
#endif /*ENABLE_STREAM_TO_NETWORK*/
	      break;
	  

		
	    case E_MS_NFY_TAG_INVALID:
	    case E_MS_NFY_TAG_LAST:
		MS_ASSERT_ZERO("unrecognized message tag");
		break;
	}

    return;
}


#ifdef ENABLE_DYNAMIC
/* ------------------- */
/* callbacks from item */
/* ------------------- */

/**
 * @brief Callback for handling Splicer Item events
 * @param p_this splicer which the event that raise the event belongs to
 * @param p_item item on which the event has occurred
 * @param xcon   the item xcon 
 * @param p_event the event which occurred
 */
void MS_MOR::SplicerEventCallback(
    _in_ SPLICER *p_this, 
    _in_ ITEM *p_item, 
    _in_ XCONNECTION xcon, 
    _in_ ITEM_EVENT *p_event)
{
    if (xcon != MAIN_ASSET_XCONNECTION)
    {
	ItemEventCallback(p_item, p_event); 
    }
}
#endif
/**
 * @brief
 *
 * @param p_item
 * @param p_event
 */
void MS_MOR::ItemEventCallback(
    _in_ ITEM            *p_item,
    _in_ ITEM_EVENT      *p_event)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ItemEventCallback");

    MS_ITEM_EVENT       ms_item_event;
    MSNFY_MonitorEvent  monitor_callback;
    XBOOL 		send_item_event = XFALSE;
	XULONG 		i;

    switch (p_event->type)
    {
	case E_ITEM_EVENT_TYPE_ERROR:
	    SendNfyState(
		p_item->GetXconnection(),
		p_event->u.error.status,
		MS_ITEM_UNSOLICITED_ERROR);
	    break;

	case E_ITEM_EVENT_TYPE_EDGE_REACHED:
	    SendNfyEOF(
		p_item->GetXconnection(),
		p_event->u.edge_reached.is_end_of_file);
	    break;
	    
	case E_ITEM_EVENT_TYPE_POSITION_PROGRESSED:
	    XDEBUG_TRACE3_0("generating E_ITEM_EVENT_TYPE_POSITION_PROGRESSED");

	    ms_item_event.type = MS_ITEM_EVENT_POSITION_PROGRESS;
	    ms_item_event.data.position_progress.position.fromWhere = MS_REF_POINT_START;
	    ms_item_event.data.position_progress.position.offset = 
		(XLONG)MSUTILS::XI64Low(&p_event->u.position_progressed.position_milli64);
	    MS_ASSERT(MSUTILS::XI64Hi(&p_event->u.position_progressed.position_milli64) == 0);
	    ms_item_event.data.position_progress.time_stamp = 
		p_event->u.position_progressed.time_stamp;

	    /* find this monitor's callback using its monitor ID */
	    MS_PORT_AcquireSemaphore(MonitorsDatabaseSem);
	    MS_ASSERT(EXTRACT_MONITOR_INDEX_FROM_MONITOR_ID(
			  p_event->u.position_progressed.monitor_id) 
		      < MAX_MONITOR_CLIENTS);
	    XDEBUG_TRACE3_2("callback of monitor with id %d at index %d",
			    p_event->u.position_progressed.monitor_id, 
			    EXTRACT_MONITOR_INDEX_FROM_MONITOR_ID(
				p_event->u.position_progressed.monitor_id));
	    monitor_callback = 
		MonitorClients[EXTRACT_MONITOR_INDEX_FROM_MONITOR_ID(
				   p_event->u.position_progressed.monitor_id)].callback;
	    MS_PORT_ReleaseSemaphore(MonitorsDatabaseSem);
	    
	    /* send notification */
	    SendNfyItemMonitor(
		p_item->GetXconnection(),
		monitor_callback,
		p_event->u.position_progressed.monitor_id,
		p_event->u.position_progressed.ms_status,
		&ms_item_event);
	    break;

	case E_ITEM_EVENT_TYPE_BYTES_PROGRESSED:
	    XDEBUG_TRACE3_0("generating E_ITEM_EVENT_TYPE_BYTES_PROGRESSED");

	    ms_item_event.type = MS_ITEM_EVENT_BYTES_PROGRESS;
	    ms_item_event.data.byte_progress.time_stamp = 
		p_event->u.bytes_progressed.time_stamp;
	    XI64Set(&ms_item_event.data.byte_progress.bytes_from_start, 
		    &p_event->u.bytes_progressed.bytes_from_start);

	    XDEBUG_TRACE1_3(
		"progress from start = (%ld, %lu). time stamp=%lu",
		MSUTILS::XI64Hi(&ms_item_event.data.byte_progress.bytes_from_start),
		MSUTILS::XI64Low(&ms_item_event.data.byte_progress.bytes_from_start),
		ms_item_event.data.byte_progress.time_stamp);

	    /* find this monitor's callback using its monitor ID */
	    MS_PORT_AcquireSemaphore(MonitorsDatabaseSem);
	    MS_ASSERT(EXTRACT_MONITOR_INDEX_FROM_MONITOR_ID(
			  p_event->u.bytes_progressed.monitor_id) 
		      < MAX_MONITOR_CLIENTS);
	    XDEBUG_TRACE3_2("callback of monitor with id %d at index %d",
			    p_event->u.bytes_progressed.monitor_id, 
			    EXTRACT_MONITOR_INDEX_FROM_MONITOR_ID(
				p_event->u.bytes_progressed.monitor_id));
	    monitor_callback = 
		MonitorClients[EXTRACT_MONITOR_INDEX_FROM_MONITOR_ID(
				   p_event->u.bytes_progressed.monitor_id)].callback;
	    MS_PORT_ReleaseSemaphore(MonitorsDatabaseSem);
	
	    /* send notification */
	    SendNfyItemMonitor(
		p_item->GetXconnection(),
		monitor_callback,
		p_event->u.bytes_progressed.monitor_id,
		p_event->u.bytes_progressed.ms_status,
		&ms_item_event);
	    break;

	case E_ITEM_EVENT_TYPE_PMT:
	    SendNfyPrivateData(
		p_item->GetXconnection(),
		p_item->GetXconType(),
		p_event,
		MS_PRIVATE_DATA_TYPE_PMT);
	    break;
	case E_ITEM_EVENT_TYPE_ECM:
	    SendNfyPrivateData(
		p_item->GetXconnection(),
		p_item->GetXconType(),
		p_event,
		MS_PRIVATE_DATA_TYPE_ECM);	    
	    break;
	case E_ITEM_EVENT_TYPE_NON_TS_STREAM_COMPONENTS:
	    MS_ASSERT_ZERO("not implemented yet");
	    break;
	case E_ITEM_EVENT_TYPE_SIGNAL_LOCKED:	       	
	    memset(&ms_item_event,0,sizeof(ms_item_event));
	    
	    ms_item_event.type = MS_ITEM_EVENT_SIGNAL_LOCKED;
	    /* raise flag to send Item Event */
	    send_item_event = XTRUE;
	    break;
	case E_ITEM_EVENT_TYPE_SIGNAL_UNLOCKED:    
	    memset(&ms_item_event,0,sizeof(ms_item_event));
	    
	    ms_item_event.type = MS_ITEM_EVENT_SIGNAL_UNLOCKED;
		ms_item_event.data.signal_unlocked_info.reason = p_event->u.signal_unlocked.ms_status;
	    /* raise flag to send Item Event */
	    send_item_event = XTRUE;
	    break;
	case E_ITEM_EVENT_TYPE_ABR_POINTER_FILE_ACQUISITION_FAILURE:
	case E_ITEM_EVENT_TYPE_ABR_POINTER_DOWNLOAD_NO_CONNECTION:
	    memset(&ms_item_event,0,sizeof(ms_item_event));
	    
	    ms_item_event.type = MS_ITEM_EVENT_ABR_POINTER_FILE_ACQUISITION_FAILURE;
	    ms_item_event.data.pointer_file_failure_info.reason = p_event->u.pointer_file_failure.ms_status;
	    /* raise flag to send Item Event */
	    send_item_event = XTRUE;
	    break;
	case E_ITEM_EVENT_TYPE_ABR_POINTER_FILE_CORRUPT:
	    XDEBUG_WARN1_0("got E_ITEM_EVENT_TYPE_ABR_POINTER_FILE_CORRUPT in Evolution! currently Ignore!");
	    break;
	case E_ITEM_EVENT_TYPE_ABR_POSITION_EXPIRED:
	    memset(&ms_item_event,0,sizeof(ms_item_event));
	    
	    ms_item_event.type = MS_ITEM_EVENT_ABR_POSITION_EXPIRED;
	    /* raise flag to send Item Event */
	    send_item_event = XTRUE;
	    break;

	case E_ITEM_EVENT_TYPE_ABR_DIAGNOSTIC:
	    memset(&ms_item_event,0,sizeof(ms_item_event));
	    ms_item_event.type = MS_ITEM_EVENT_ABR_DIAGNOSTIC;
	    
	    ms_item_event.data.abr_diagnostic_info.buffer_level_in_bytes    = p_event->u.abr_diagnostic.buffer_level_in_bytes;
	    ms_item_event.data.abr_diagnostic_info.buffer_duration_in_milli = p_event->u.abr_diagnostic.buffer_duration_in_milli;
	    ms_item_event.data.abr_diagnostic_info.observed_bitrate 	    = p_event->u.abr_diagnostic.observed_bitrate;
	    ms_item_event.data.abr_diagnostic_info.downloaded_chunk_no 	    = p_event->u.abr_diagnostic.downloaded_chunk_no;
	    ms_item_event.data.abr_diagnostic_info.decoded_chunk_no 	    = p_event->u.abr_diagnostic.decoded_chunk_no;
	    ms_item_event.data.abr_diagnostic_info.downloaded_chunk_size    = p_event->u.abr_diagnostic.downloaded_chunk_size;
	    ms_item_event.data.abr_diagnostic_info.decoded_chunk_size 	    = p_event->u.abr_diagnostic.decoded_chunk_size;
	    ms_item_event.data.abr_diagnostic_info.downloaded_chunk_bitrate = p_event->u.abr_diagnostic.downloaded_chunk_bitrate;
	    ms_item_event.data.abr_diagnostic_info.decoded_chunk_bitrate    = p_event->u.abr_diagnostic.decoded_chunk_bitrate;
	    memcpy(ms_item_event.data.abr_diagnostic_info.sub_chunnel_list_kbps,
		   p_event->u.abr_diagnostic.p_sub_channel_list,
		   sizeof(XULONG)*(p_event->u.abr_diagnostic.num_sub_channels));
	    ms_item_event.data.abr_diagnostic_info.actual_sub_channels_num    = p_event->u.abr_diagnostic.num_sub_channels;
	    

	    XDEBUG_TRACE1_0("== ABR Diagnostic info (frontend) ==");
	    XDEBUG_TRACE1_1("buffer_level_in_bytes=%lu", ms_item_event.data.abr_diagnostic_info.buffer_level_in_bytes);
	    XDEBUG_TRACE1_1("buffer_duration_in_milli=%lu", ms_item_event.data.abr_diagnostic_info.buffer_duration_in_milli);
	    XDEBUG_TRACE1_1("observed_bitrate=%lu", ms_item_event.data.abr_diagnostic_info.observed_bitrate);
	    XDEBUG_TRACE1_1("downloaded_chunk_no=%lu", ms_item_event.data.abr_diagnostic_info.downloaded_chunk_no);
	    XDEBUG_TRACE1_1("decoded_chunk_no=%lu", ms_item_event.data.abr_diagnostic_info.decoded_chunk_no);
	    XDEBUG_TRACE1_1("decoded_chunk_size=%lu", ms_item_event.data.abr_diagnostic_info.decoded_chunk_size);
	    XDEBUG_TRACE1_1("downloaded_chunk_bitrate=%lu", ms_item_event.data.abr_diagnostic_info.downloaded_chunk_bitrate);
	    XDEBUG_TRACE1_1("decoded_chunk_bitrate=%lu", ms_item_event.data.abr_diagnostic_info.decoded_chunk_bitrate);
	    XDEBUG_TRACE1_1("decoded_chunk_size=%lu", ms_item_event.data.abr_diagnostic_info.decoded_chunk_size);
	    XDEBUG_TRACE1_0("Sub channel list:");
	    for(i=0;i<ms_item_event.data.abr_diagnostic_info.actual_sub_channels_num;i++)
	    {
		XDEBUG_TRACE1_1("%lu",ms_item_event.data.abr_diagnostic_info.sub_chunnel_list_kbps[i]);
	    }

		    /* raise flag to send Item Event */
	    send_item_event = XTRUE;
	    break;

	case E_ITEM_EVENT_TYPE_ABR_EARLY_POSITION_NOTICE:
	    XDEBUG_WARN1_0("the E_ITEM_EVENT_TYPE_ABR_EARLY_POSITION_NOTICE event is not supported in Evolution!");
	    break;

	case E_ITEM_EVENT_TYPE_IP_STREAMING_SERVICE_FAILURE:
	    memset(&ms_item_event,0,sizeof(ms_item_event));
	    
	    ms_item_event.type = MS_ITEM_EVENT_IP_STREAMING_SERVICE_FAILURE;
	    ms_item_event.data.ip_service_na_info.reason = p_event->u.ip_streaminhg_failure.ms_status;
	    /* raise flag to send Item Event */
	    send_item_event = XTRUE;
	    break;
	case E_ITEM_EVENT_TYPE_NET_SRC_EVENT:
	    if (p_event->u.net_src_event.is_running)
	    {
		ms_item_event.type = MS_ITEM_EVENT_NET_SRC_RUNNING;
	    }
	    else
	    {
		ms_item_event.type = MS_ITEM_EVENT_NET_SRC_TIMED_OUT;
	    }
	    ms_item_event.data.net_src = p_event->u.net_src_event.net_src;
	    /* raise flag to send Item Event */
	    send_item_event = XTRUE;
	    break;

	case E_ITEM_EVENT_TYPE_PTS_TO_NPT_EVENT:
	    ms_item_event.type = MS_ITEM_EVENT_PTS_TO_NPT;
	    ms_item_event.data.pts_to_npt = p_event->u.pts_to_npt;
	    /* raise flag to send Item Event */
	    send_item_event = XTRUE;
	    break;

	case E_ITEM_EVENT_TYPE_UNDERFLOW:
	    ms_item_event.type = MS_ITEM_EVENT_UNDERFLOW;
	    /* raise flag to send Item Event */
	    send_item_event = XTRUE;
	    break;

	case E_ITEM_EVENT_TYPE_UNDERFLOW_RECOVERED:
	    ms_item_event.type = MS_ITEM_EVENT_UNDERFLOW_RECOVERED;
	    /* raise flag to send Item Event */
	    send_item_event = XTRUE;
	    break;

	case E_ITEM_EVENT_TYPE_INITIAL_BUFFERING_COMPLETE:
	    XDEBUG_TRACE1_0("Raising E_ITEM_EVENT_TYPE_INITIAL_BUFFERING_COMPLETE to caller");
	    ms_item_event.type = MS_ITEM_EVENT_INITIAL_BUFFERING_COMPLETE;
	    /* raise flag to send Item Event */
	    send_item_event = XTRUE;
	    break;
	case E_ITEM_EVENT_TYPE_NETWORK_STARVATION:
	    ms_item_event.type = MS_ITEM_EVENT_UNDERFLOW;
	    /* raise flag to send Item Event */
	    send_item_event = XTRUE;
	    break;
	case E_ITEM_EVENT_TYPE_NETWORK_STARVATION_RECOVERD:
	    ms_item_event.type = MS_ITEM_EVENT_UNDERFLOW_RECOVERED;
	    /* raise flag to send Item Event */
	    send_item_event = XTRUE;
	    break;
	case E_ITEM_EVENT_TYPE_SRC_REACHED_EDGE_OF_FILE:
	case E_ITEM_EVENT_TYPE_DECODER_STARVATION:
	    MS_ASSERT_ZERO("this event should not be raised from item");
	    break;	    
	case E_ITEM_EVENT_TYPE_PTS_SEEN:
	    /* KTAL - are we sure that injection completed shall be raised to client????
	       instead - we should raise "pts seen" to client, which means "switch", no? */
	case E_ITEM_EVENT_TYPE_INJECTION_COMPLETED:
	    ms_item_event.type = MS_ITEM_EVENT_INJECTION_COMPLETED;
	    /* raise flag to send Item Event */
	    send_item_event = XTRUE;
	    break;
	case E_ITEM_EVENT_TYPE_STEAMING_INACTIVITY:
	case E_ITEM_EVENT_TYPE_TOB_DATA_ARRIVED:
	case E_ITEM_EVENT_TYPE_OUT_PTS_TIMEOUT:
	case E_ITEM_EVENT_TYPE_IN_PTS_TIMEOUT:
	case E_ITEM_EVENT_TYPE_ABR_SEGMENTED_DOWNLOAD_FAILURE:
	case E_ITEM_EVENT_TYPE_RUN_TIMER_EXPIRED:
	case E_ITEM_EVENT_TYPE_TRANSITION_FINISHED:
	case E_ITEM_EVENT_TYPE_SET_EOF_STATUS:
	case E_ITEM_EVENT_TYPE_INVALID:
	case E_ITEM_EVENT_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid event type");
	    break;
    }

    /* send item event if needed */
    if (send_item_event)
    {
	SendNfyItemEvent(
	    p_item->GetXconnection(),
	    &ms_item_event);	
    }
}

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_MOR::ItemPrepared(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    if (result == MS_STATUS_OK)
    {
	SendNfyState(p_item->GetXconnection(),
		     result,
		     MS_ITEM_PREPARED);

#ifdef MS_ENABLE_PLAY_FROM_NON_TS
	if(p_item->GetXconType() ==  MS_XCON_TYPE_PLAY_USER_CONTENT)
	{
	    SendNfyMsUcComponents(p_item->GetXconnection(),
				  result,
				  p_out_params->uc_params.p_user_content_components);
	}
#endif
	
    }
    else
    {
	SendNfyState(p_item->GetXconnection(),
		     result,
		     MS_ITEM_ERROR);
    }   
}


/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_MOR::ItemPreparedLevel2(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    if (result == MS_STATUS_OK)
    {
	SendNfyState(p_item->GetXconnection(),
		     result,
		     MS_ITEM_PREPARED_LEVEL_2);
    }
    else
    {
	SendNfyState(p_item->GetXconnection(),
		     result,
		     MS_ITEM_ERROR);
    }
}
#ifdef ENABLE_DYNAMIC
/**
 * @brief callback called when SPLICER_ItemDoActionList 
 *
 * @param p_splicer
 * @param xcon
 * @param p_action_list
 * @param p_out_params
 * @param result 
 */
void MS_MOR::SplicerPreparedCallback(
    _in_ SPLICER			*p_splicer,
    _in_ XCONNECTION        xcon,
    _in_ ITEM_ACTION_LIST	*p_action_list,
    _in_ ITEM_PARAMS		*p_out_params,
    _in_ MS_STATUS			result)
{
    ItemPrepared(ITEM_MGR::GetItemByXcon(xcon),p_action_list,p_out_params,result); 
}

void MS_MOR::SplicerComponentConfigured(
    _in_ SPLICER			*p_splicer,
    _in_ XCONNECTION        xcon,
    _in_ ITEM_ACTION_LIST	*p_action_list,
    _in_ ITEM_PARAMS		*p_out_params,
    _in_ MS_STATUS			result)
{
    ComponentConfigured(ITEM_MGR::GetItemByXcon(xcon),p_action_list,p_out_params,result); 
}
#endif
/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_MOR::ComponentConfigured(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ComponentConfigured");

    MS_COMPONENT_TYPE component = MS_COMPONENT_TYPE_INVALID;

    switch (p_item->GetXconType())
    {
	case MS_XCON_TYPE_LOCAL_PLAYBACK:
	    if (p_action_list->actions_bit_map & E_ITEM_LOCAL_PB_ACT_PREPARE_VIDEO_DECODER)
	    {
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		component = MS_COMPONENT_AUDIO;
	    }
	    break;
	case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	case MS_XCON_TYPE_IP_CLIENT_VOD:
	case MS_XCON_TYPE_UDP_CLIENT:
	case MS_XCON_TYPE_UDP_TO_DEMUX:
	    if (p_action_list->actions_bit_map & E_ITEM_STREAM_FROM_NET_ACT_PREPARE_VIDEO_DECODER)
	    {
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		component = MS_COMPONENT_AUDIO;
	    }
	    break;
	case MS_XCON_TYPE_CLIENT_VOD:
	    if (p_action_list->actions_bit_map & E_ITEM_CLIENT_VOD_ACT_PREPARE_VIDEO_DECODER)
	    {
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		component = MS_COMPONENT_AUDIO;
	    }
	    break;
 case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
 case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
	    if (p_action_list->actions_bit_map & E_ITEM_ABR_LIVE_ACT_PREPARE_VIDEO_DECODER)
	    {
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		component = MS_COMPONENT_AUDIO;
	    }
	    break;
	case MS_XCON_TYPE_PLAY_USER_CONTENT:
	    if (p_action_list->actions_bit_map & E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_VIDEO)
            {
                component = MS_COMPONENT_VIDEO;
            }
            else
            {
		MS_ASSERT(p_action_list->actions_bit_map & E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_AUDIO);
                component = MS_COMPONENT_AUDIO;
            }
	    break;
	case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	    if (p_action_list->actions_bit_map & E_ITEM_DTT_ACT_PREPARE_VIDEO_DECODER)
            {
                component = MS_COMPONENT_VIDEO;
            }
            else
            {
		MS_ASSERT(p_action_list->actions_bit_map & E_ITEM_DTT_ACT_PREPARE_AUDIO_DECODER);
                component = MS_COMPONENT_AUDIO;
            }
	    break;
		/*ilya are you sure this has to be done and not ignored?*/
	case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
	    if (p_action_list->actions_bit_map & E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_VIDEO_DECODER)
	    {
			component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
			component = MS_COMPONENT_AUDIO;
	    }
	    break;

	case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
    case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	case MS_XCON_TYPE_LOCAL_RECORD:
	case MS_XCON_TYPE_LOCAL_LIVE:
	case MS_XCON_TYPE_SERVER_EXPORT:
	case MS_XCON_TYPE_SERVER_LIVE:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	case MS_XCON_TYPE_SERVER_PLAYBACK:
	case MS_XCON_TYPE_LIVE_TO_NET:
	case MS_XCON_TYPE_DISK_COPY:
	case MS_XCON_TYPE_FILE_TRANSFER:
	case MS_XCON_TYPE_CLIENT_IMPORT:
	case MS_XCON_TYPE_IPTV_LIVE:
	case MS_XCON_TYPE_IPTV_RECORD:
	    MS_ASSERT_ZERO("This callback not be called in this xcon type");
	    break;
	case MS_XCON_TYPE_INVALID:
	case MS_XCON_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid xcon type");
	    break;
    }
    /* Send async result */
    SendNfyConfigComponent(p_item->GetXconnection(), 
			   MS_COMPONENT_OPERATION_ADD,
			   component,
			   result);
}

#ifdef ENABLE_DYNAMIC
void MS_MOR::SplicerComponentUnconfigured( _in_ SPLICER			*p_splicer,
					   _in_ XCONNECTION        xcon,
					   _in_ ITEM_ACTION_LIST	*p_action_list,
					   _in_ MS_STATUS			result)

{
    ComponentUnconfigured(ITEM_MGR::GetItemByXcon(xcon), p_action_list, result);
}
#endif
/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 */
void MS_MOR::ComponentUnconfigured(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ComponentUnconfigured");

    MS_COMPONENT_CONFIG_OPERATION   operation = MS_COMPONENT_OPERATION_INVALID;
    MS_COMPONENT_TYPE               component = MS_COMPONENT_TYPE_INVALID;

    switch (p_item->GetXconType())
    {
	case MS_XCON_TYPE_LOCAL_PLAYBACK:
	    if (((p_action_list->actions_bit_map & E_ITEM_LOCAL_PB_ACT_PREPARE_VIDEO_DECODER) != 0) &&
		((p_action_list->actions_bit_map & E_ITEM_LOCAL_PB_ACT_PREPARE_AUDIO_DECODER) != 0))
	    {
		operation = MS_COMPONENT_OPERATION_REMOVE_ALL;
		component = MS_COMPONENT_TYPE_INVALID;
	    }
	    else if ((p_action_list->actions_bit_map & 
		      E_ITEM_LOCAL_PB_ACT_PREPARE_VIDEO_DECODER) != 0)
	    {
		operation = MS_COMPONENT_OPERATION_REMOVE;
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		operation = MS_COMPONENT_OPERATION_REMOVE;
		component = MS_COMPONENT_AUDIO;
	    }
	    break;
	case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	case MS_XCON_TYPE_UDP_CLIENT:
	case MS_XCON_TYPE_UDP_TO_DEMUX:
	    if (((p_action_list->actions_bit_map & E_ITEM_STREAM_FROM_NET_ACT_PREPARE_VIDEO_DECODER) != 0) &&
		((p_action_list->actions_bit_map & E_ITEM_STREAM_FROM_NET_ACT_PREPARE_AUDIO_DECODER) != 0))
	    {
		operation = MS_COMPONENT_OPERATION_REMOVE_ALL;
		component = MS_COMPONENT_TYPE_INVALID;
	    }
	    else if ((p_action_list->actions_bit_map & 
		      E_ITEM_STREAM_FROM_NET_ACT_PREPARE_VIDEO_DECODER) != 0)
	    {
		operation = MS_COMPONENT_OPERATION_REMOVE;
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		operation = MS_COMPONENT_OPERATION_REMOVE;
		component = MS_COMPONENT_AUDIO;
	    }
	    break;
	case MS_XCON_TYPE_CLIENT_VOD:
	    if (p_action_list->actions_bit_map & 
		(E_ITEM_CLIENT_VOD_ACT_PREPARE_VIDEO_DECODER | 
		 E_ITEM_CLIENT_VOD_ACT_PREPARE_AUDIO_DECODER))
	    {
		operation = MS_COMPONENT_OPERATION_REMOVE_ALL;
		component = MS_COMPONENT_TYPE_INVALID;
	    }
	    else if (p_action_list->actions_bit_map & 
		     E_ITEM_CLIENT_VOD_ACT_PREPARE_VIDEO_DECODER)
	    {
		operation = MS_COMPONENT_OPERATION_REMOVE;
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		operation = MS_COMPONENT_OPERATION_REMOVE;
		component = MS_COMPONENT_AUDIO;
	    }	    
	    break;
 case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
 case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD: 	
	    if (((p_action_list->actions_bit_map & E_ITEM_ABR_LIVE_ACT_PREPARE_VIDEO_DECODER) != 0) &&
		((p_action_list->actions_bit_map & E_ITEM_ABR_LIVE_ACT_PREPARE_AUDIO_DECODER) != 0))
	    {
		operation = MS_COMPONENT_OPERATION_REMOVE_ALL;
		component = MS_COMPONENT_TYPE_INVALID;
	    }
	    else if ((p_action_list->actions_bit_map & 
		      E_ITEM_ABR_LIVE_ACT_PREPARE_VIDEO_DECODER) != 0)
	    {
		operation = MS_COMPONENT_OPERATION_REMOVE;
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		operation = MS_COMPONENT_OPERATION_REMOVE;
		component = MS_COMPONENT_AUDIO;
	    }
	    break;
	case MS_XCON_TYPE_PLAY_USER_CONTENT:
	    if (((p_action_list->actions_bit_map & E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_VIDEO) != 0) &&
		((p_action_list->actions_bit_map & E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_AUDIO) != 0))
	    {
		operation = MS_COMPONENT_OPERATION_REMOVE_ALL;
		component = MS_COMPONENT_TYPE_INVALID;
	    }
	    else if ((p_action_list->actions_bit_map & 
		      E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_VIDEO) != 0)
	    {
		operation = MS_COMPONENT_OPERATION_REMOVE;
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		MS_ASSERT((p_action_list->actions_bit_map &
                      E_ITEM_PLAY_USER_CONTENT_ACT_PREPARE_AUDIO) != 0);
		operation = MS_COMPONENT_OPERATION_REMOVE;
		component = MS_COMPONENT_AUDIO;
	    }
	    break;
	case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	    if (((p_action_list->actions_bit_map & E_ITEM_DTT_ACT_PREPARE_VIDEO_DECODER) != 0) &&
		((p_action_list->actions_bit_map & E_ITEM_DTT_ACT_PREPARE_AUDIO_DECODER) != 0))
	    {
		operation = MS_COMPONENT_OPERATION_REMOVE_ALL;
		component = MS_COMPONENT_TYPE_INVALID;
	    }
	    else if ((p_action_list->actions_bit_map & 
		      E_ITEM_DTT_ACT_PREPARE_VIDEO_DECODER) != 0)
	    {
		operation = MS_COMPONENT_OPERATION_REMOVE;
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		operation = MS_COMPONENT_OPERATION_REMOVE;
		component = MS_COMPONENT_AUDIO;
	    }
	    break;
		/*ilya are you sure this has to be done here and not ignored like all the -to-net cases?*/
	case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
	    if (((p_action_list->actions_bit_map & E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_VIDEO_DECODER) != 0) &&
		((p_action_list->actions_bit_map & E_ITEM_TRANSCODE_PB_TO_NET_ACT_PREPARE_AUDIO_DECODER) != 0))
	    {
			operation = MS_COMPONENT_OPERATION_REMOVE_ALL;
			component = MS_COMPONENT_TYPE_INVALID;
	    }
	    else if ((p_action_list->actions_bit_map & 
				  E_ITEM_LOCAL_PB_ACT_PREPARE_VIDEO_DECODER) != 0)
	    {
			operation = MS_COMPONENT_OPERATION_REMOVE;
			component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
			operation = MS_COMPONENT_OPERATION_REMOVE;
			component = MS_COMPONENT_AUDIO;
	    }
	    break;

	case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
        case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	case MS_XCON_TYPE_LOCAL_RECORD:
	case MS_XCON_TYPE_LOCAL_LIVE:
	case MS_XCON_TYPE_SERVER_EXPORT:
	case MS_XCON_TYPE_SERVER_LIVE:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	case MS_XCON_TYPE_SERVER_PLAYBACK:
	case MS_XCON_TYPE_LIVE_TO_NET:
	case MS_XCON_TYPE_DISK_COPY:
	case MS_XCON_TYPE_FILE_TRANSFER:
	case MS_XCON_TYPE_IP_CLIENT_VOD:
	case MS_XCON_TYPE_CLIENT_IMPORT:
	case MS_XCON_TYPE_IPTV_LIVE:
	case MS_XCON_TYPE_IPTV_RECORD:
	    MS_ASSERT_ZERO("This callback not be called in this xcon type");
	    break;
	case MS_XCON_TYPE_INVALID:
	case MS_XCON_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid xcon type");
	    break;
    }
    /* Send async result */
    SendNfyConfigComponent(p_item->GetXconnection(), 
			   operation,
			   component,
			   result);
}

#ifdef ENABLE_DYNAMIC
/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_MOR::SplicerComponentEnabled(
    _in_ SPLICER			*p_splicer,
    _in_ XCONNECTION        xcon,
    _in_ ITEM_ACTION_LIST	*p_action_list,
    _in_ ITEM_PARAMS		*p_out_params,
    _in_ MS_STATUS			result)
{
    ComponentEnabled(ITEM_MGR::GetItemByXcon(xcon), p_action_list,p_out_params, result); 
}
#endif
void MS_MOR::ComponentEnabled(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ComponentEnabled");
    MS_COMPONENT_TYPE component = MS_COMPONENT_TYPE_INVALID;
    /* @todo - can we merge the below switch ???*/
    switch (p_item->GetXconType())
    {
	case MS_XCON_TYPE_LOCAL_PLAYBACK:
	    if (p_action_list->actions_bit_map & 
		E_ITEM_LOCAL_PB_ACT_START_DECODING_VIDEO)
	    {
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		component = MS_COMPONENT_AUDIO;
	    }
	    break;
	case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	case MS_XCON_TYPE_IP_CLIENT_VOD:
	case MS_XCON_TYPE_UDP_CLIENT:
	case MS_XCON_TYPE_UDP_TO_DEMUX:
	    if (p_action_list->actions_bit_map & 
		E_ITEM_STREAM_FROM_NET_ACT_START_DECODING_VIDEO)
	    {
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		component = MS_COMPONENT_AUDIO;
	    }
	    break;
	case MS_XCON_TYPE_CLIENT_VOD:
	    if (p_action_list->actions_bit_map & 
		E_ITEM_CLIENT_VOD_ACT_START_DECODING_VIDEO)
	    {
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		component = MS_COMPONENT_AUDIO;
	    }
	    break;
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:			
	    if (p_action_list->actions_bit_map & 
		E_ITEM_ABR_LIVE_ACT_START_DECODING_VIDEO)
	    {
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		component = MS_COMPONENT_AUDIO;
	    }
	    break;

	case MS_XCON_TYPE_PLAY_USER_CONTENT:
	    if (p_action_list->actions_bit_map & 
		E_ITEM_PLAY_USER_CONTENT_ACT_START_DECODING_VIDEO)
	    {
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		MS_ASSERT(p_action_list->actions_bit_map & E_ITEM_PLAY_USER_CONTENT_ACT_START_DECODING_AUDIO);
		component = MS_COMPONENT_AUDIO;
	    }
	    break;
	case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	    if (p_action_list->actions_bit_map & 
		E_ITEM_DTT_ACT_START_DECODING_VIDEO)
	    {
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		component = MS_COMPONENT_AUDIO;
	    }
	    break;
	case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
	    if (p_action_list->actions_bit_map & 
			E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_DECODING_VIDEO)
	    {
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		component = MS_COMPONENT_AUDIO;
	    }
	    break;

	case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
	case MS_XCON_TYPE_LOCAL_RECORD:
	case MS_XCON_TYPE_SERVER_EXPORT:
	case MS_XCON_TYPE_LOCAL_LIVE:
	case MS_XCON_TYPE_SERVER_LIVE:
	case MS_XCON_TYPE_SERVER_PLAYBACK:
	case MS_XCON_TYPE_LIVE_TO_NET:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
    case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	case MS_XCON_TYPE_DISK_COPY:
	case MS_XCON_TYPE_FILE_TRANSFER:
	case MS_XCON_TYPE_CLIENT_IMPORT:
	case MS_XCON_TYPE_IPTV_LIVE:
	case MS_XCON_TYPE_IPTV_RECORD:
	    MS_ASSERT_ZERO("This callback not be called in this xcon type");
	    break;
	case MS_XCON_TYPE_INVALID:
	case MS_XCON_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid xcon type");
	    break;
    }
 
    /* send the result */
    SendNfyControlComponent(
	p_item->GetXconnection(),
	XTRUE,
	component,
	result);
}

#ifdef ENABLE_DYNAMIC
/**
 * @brief a callback for item undo action component disabled
 *
 * @param p_splicer
 * @param xcon
 * @param p_action_list
 * @param result
 */
void MS_MOR::SplicerComponentDisabled(
    _in_ SPLICER			*p_splicer,
    _in_ XCONNECTION        xcon,
    _in_ ITEM_ACTION_LIST	*p_action_list,
    _in_ MS_STATUS			result)
{
    ComponentDisabled(ITEM_MGR::GetItemByXcon(xcon), p_action_list, result);
}
#endif
/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 */
void MS_MOR::ComponentDisabled(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ComponentDisabled");
    MS_COMPONENT_TYPE component = MS_COMPONENT_TYPE_INVALID;
    /* @todo - can be merge the below switch??*/
    switch (p_item->GetXconType())
    {
	case MS_XCON_TYPE_LOCAL_PLAYBACK:
	    if (p_action_list->actions_bit_map & 
		E_ITEM_LOCAL_PB_ACT_START_DECODING_VIDEO)
	    {
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		component = MS_COMPONENT_AUDIO;
	    }
	    break;
	case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	case MS_XCON_TYPE_IP_CLIENT_VOD:
	case MS_XCON_TYPE_UDP_CLIENT:
	case MS_XCON_TYPE_UDP_TO_DEMUX:
	    if (p_action_list->actions_bit_map & 
		E_ITEM_STREAM_FROM_NET_ACT_START_DECODING_VIDEO)
	    {
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		component = MS_COMPONENT_AUDIO;
	    }
	    break;
	case MS_XCON_TYPE_CLIENT_VOD:
	    if (p_action_list->actions_bit_map & 
		E_ITEM_CLIENT_VOD_ACT_START_DECODING_VIDEO)
	    {
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		component = MS_COMPONENT_AUDIO;
	    }
	    break;
 case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
 case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD: 	
	    if (p_action_list->actions_bit_map & 
		E_ITEM_ABR_LIVE_ACT_START_DECODING_VIDEO)
	    {
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		component = MS_COMPONENT_AUDIO;
	    }
	    break;
	case MS_XCON_TYPE_PLAY_USER_CONTENT:
	    if (p_action_list->actions_bit_map & 
		E_ITEM_PLAY_USER_CONTENT_ACT_START_DECODING_VIDEO)
	    {
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		MS_ASSERT(p_action_list->actions_bit_map & E_ITEM_PLAY_USER_CONTENT_ACT_START_DECODING_AUDIO);
		component = MS_COMPONENT_AUDIO;
	    }
	    break;
	case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	    if (p_action_list->actions_bit_map & 
		E_ITEM_DTT_ACT_START_DECODING_VIDEO)
	    {
		component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
		component = MS_COMPONENT_AUDIO;
	    }
	    break;
	case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
	    if (p_action_list->actions_bit_map & 
		E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_DECODING_VIDEO)
	    {
			component = MS_COMPONENT_VIDEO;
	    }
	    else
	    {
			component = MS_COMPONENT_AUDIO;
	    }
	    break;

	case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
	case MS_XCON_TYPE_LOCAL_RECORD:
	case MS_XCON_TYPE_LOCAL_LIVE:
	case MS_XCON_TYPE_SERVER_LIVE:
	case MS_XCON_TYPE_SERVER_EXPORT:
	case MS_XCON_TYPE_SERVER_PLAYBACK:
    case MS_XCON_TYPE_LIVE_TO_NET:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	case MS_XCON_TYPE_DISK_COPY:
	case MS_XCON_TYPE_FILE_TRANSFER:
	case MS_XCON_TYPE_CLIENT_IMPORT:
	case MS_XCON_TYPE_IPTV_LIVE:
	case MS_XCON_TYPE_IPTV_RECORD:
	    MS_ASSERT_ZERO("This callback not be called in this xcon type");
	    break;
	case MS_XCON_TYPE_INVALID:
	case MS_XCON_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid xcon type");
	    break;
    }
 
    /* send the result */
    SendNfyControlComponent(
	p_item->GetXconnection(),
	XFALSE,
	component,
	result);
}


/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_MOR::ItemRunning(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{     
	if (result == MS_STATUS_OK)
	{
	    SendNfyState(p_item->GetXconnection(),
			 result,
			 MS_ITEM_RUNNING);
	}
	else
	{
	    SendNfyState(p_item->GetXconnection(),
			 result,
			 MS_ITEM_ERROR);
	}	    
}
#ifdef ENABLE_DYNAMIC
void MS_MOR::StopRunLiveCallback(
    _in_ SPLICER    *p_splicer,
    _in_ XCONNECTION        xcon,
    _in_ ITEM_ACTION_LIST   *p_action_list,
    _in_ MS_STATUS    result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("StopRunLiveCallback");
    XDEBUG_TRACE1_1("stopped running live result=%d",result);

    if (p_splicer->Destruct(xcon) != MS_STATUS_OK)
    {
        MS_ASSERT_ZERO("failed to destruct splicer");
    }
    p_splicer->SPLICER::~SPLICER();
    if (SPLICER_MGR::DeleteSplicer(p_splicer) != MS_STATUS_OK)
    {
        MS_ASSERT_ZERO("failed to delete splicer");
    }
}

void MS_MOR::SplicerLiveEventCallback(
    _in_ SPLICER *p_this, 
    _in_ ITEM *p_item, 
    _in_ XCONNECTION xcon, 
    _in_ ITEM_EVENT *p_event)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SplicerLiveEventCallback") ;
    XDEBUG_TRACE1_1("Callback called from live item, xcon=%d",xcon); 
}    

void MS_MOR::StartRunLiveCallback(
    _in_ SPLICER*p_splicer,
    _in_ XCONNECTION        xcon,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS *p_out_params,
    _in_ MS_STATUS result)
{     
    XDEBUG_DEFINE_FUNC_INFO_STATIC("StartRunLiveCallback"); 
    XDEBUG_TRACE1_1("start local live finished, result =%d",result); 
}
void MS_MOR::SplicerRunning(
    _in_ SPLICER			*p_splicer,
    _in_ XCONNECTION        xcon,
    _in_ ITEM_ACTION_LIST	*p_action_list,
    _in_ ITEM_PARAMS		*p_out_params,
    _in_ MS_STATUS			result)
{
    ItemRunning(ITEM_MGR::GetItemByXcon(xcon), p_action_list,p_out_params, result); 
}

void MS_MOR::SplicerStopped(
    _in_ SPLICER			*p_splicer,
    _in_ XCONNECTION        xcon,
    _in_ ITEM_ACTION_LIST	*p_action_list,
    _in_ MS_STATUS			result)
{
    ItemStopped(ITEM_MGR::GetItemByXcon(xcon), p_action_list, result); 
}
#endif
/** 
 * @brief 
 * 
 * @param p_item 
 * @param p_action_list 
 */
void MS_MOR::ItemStopped(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result)
{
    if (result == MS_STATUS_OK)
    {
	SendNfyState(p_item->GetXconnection(),
		     result,
		     MS_ITEM_STOPPED);
    }
    else
    {
	SendNfyState(p_item->GetXconnection(),
		     result,
		     MS_ITEM_ERROR);
    }
}

void MS_MOR::ItemFreed(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result)
{
    if (result == MS_STATUS_OK)
    {
	SendNfyState(p_item->GetXconnection(),
		     result,
		     MS_ITEM_FREED);
    }
    else
    {
	SendNfyState(p_item->GetXconnection(),
		     result,
		     MS_ITEM_ERROR);
    }
}


/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_MOR::ItemSpeedSet(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ItemSpeedSet");

    MS_ASSERT(
	(result != MS_STATUS_OK) ||
	(p_out_params->params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_SPEED));

	SendNfySpeed(p_item->GetXconnection(),
		     XTRUE,
		     result,
		     p_out_params->speed);
}
#ifdef ENABLE_DYNAMIC
/**
 * @brief a callback for splicer do action list no set position
 *
 * @param p_splicer
 * @param xcon
 * @param p_action_list
 * @param result
 */
void MS_MOR::SplicerPositionSetCallback(
    _in_ SPLICER			*p_splicer,
    _in_ XCONNECTION        xcon,
    _in_ ITEM_ACTION_LIST	*p_action_list,
    _in_ ITEM_PARAMS		*p_out_params,
    _in_ MS_STATUS			result)
{
    ItemPositionSet(ITEM_MGR::GetItemByXcon(xcon),p_action_list, p_out_params, result) ;
}

void MS_MOR::HandleSpliceEventsNotification(SPLICER_EVENT_NOTIFICATION_PARAMETERS * p_notification_params)
{
    NFY_MSG msg;
    
    msg.tag = E_MS_NFY_SWITCH_POINT_DEF ;
    msg.xcon =  p_notification_params->main_asset_media_connection;
    msg.nfy.nfy_splicer_event.event_type = p_notification_params->event_type ; 

    msg.nfy.nfy_splicer_event.cur_displayed_playlist_entry_id = p_notification_params->cur_displayed_playlist_entry_id; 
    msg.nfy.nfy_splicer_event.cur_media_connection = p_notification_params->cur_media_connection; 
    XI64Set(&msg.nfy.nfy_splicer_event.position_in_cur_entry, &p_notification_params->position_in_cur_entry);

    msg.nfy.nfy_splicer_event.previous_displayed_play_list_entry_id = p_notification_params->previous_displayed_play_list_entry_id; 
    msg.nfy.nfy_splicer_event.previous_media_connection = p_notification_params->previous_media_connection; 
    XI64Set(&msg.nfy.nfy_splicer_event.position_in_prev_entry, &p_notification_params->position_in_prev_entry);

    msg.nfy.nfy_splicer_event.status = p_notification_params->event_status;
    msg.nfy.nfy_splicer_event.speed = p_notification_params->speed;
    FRONTEND_CallNfyFunc(MsAPIFrontEndCallback, NULL, &msg, sizeof(msg));
}

#endif
/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_MOR::ItemPositionSet(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ItemPositionSet");

    MS_ASSERT(
	(result != MS_STATUS_OK) ||
	(p_out_params->params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_POSITION) ||
	(p_out_params->pos.type != MS_POSITION_TYPE_BY_TIME));

    SendNfyPosition(p_item->GetXconnection(),
		    XTRUE,
		    result,
		    MSUTILS::XI64Low(&p_out_params->pos.time_pos));
}


/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_MOR::ItemBitRateSet(_in_ ITEM              *p_item,
			    _in_ ITEM_ACTION_LIST  *p_action_list,
			    _in_ ITEM_PARAMS       *p_out_params,
			    _in_ MS_STATUS          result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ItemBitRateSet");    
    MS_ASSERT(
	(result != MS_STATUS_OK) ||
	(p_out_params->params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_BITRATE));
 
    SendNfyBitRate(p_item->GetXconnection(),
		   XTRUE,
		   result,
		   p_out_params->bit_rate.bps_bitrate);
}

/**
 * @brief calvk from item when the GetBitrate Action is done
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_MOR::ItemBitRateNfy(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ItemBitRateNfy");
    
    MS_ASSERT(
	(result != MS_STATUS_OK) ||
	(p_out_params->params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_BITRATE));
    
    SendNfyBitRate(p_item->GetXconnection(),
		   XFALSE,
		   result,
		   p_out_params->bit_rate.bps_bitrate);
}

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_MOR::ItemSpeedNfy(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ItemSpeedNfy");

    MS_ASSERT(
	(result != MS_STATUS_OK) ||
	(p_out_params->params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_SPEED));

    SendNfySpeed(p_item->GetXconnection(),
		 XFALSE,
		 result,
		 p_out_params->speed);
}
#ifdef ENABLE_DYNAMIC
/**
 * @brief callback called when SPLICER_ItemDoActionList returns from position notify
 *
 * @param p_splicer
 * @param xcon
 * @param p_action_list
 * @param p_out_params
 * @param result 
 */
void MS_MOR::SplicerPositionNfy(
    _in_ SPLICER			*p_splicer,
    _in_ XCONNECTION        xcon,
    _in_ ITEM_ACTION_LIST	*p_action_list,
    _in_ ITEM_PARAMS		*p_out_params,
    _in_ MS_STATUS			result)
{
    ItemPositionNfy(ITEM_MGR::GetItemByXcon(xcon),p_action_list,p_out_params,result); 
}
#endif

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_MOR::ItemPositionNfy(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ItemPositionNfy");

    MS_ASSERT(
	(result != MS_STATUS_OK) ||
	(p_out_params->params_bit_mask &(uint32_t)E_ITEM_PARAM_TYPE_POSITION) ||
	(p_out_params->pos.type == MS_POSITION_TYPE_BY_TIME));

    SendNfyPosition(p_item->GetXconnection(),
		    XFALSE,
		    result,
		    MSUTILS::XI64Low(&p_out_params->pos.time_pos));
}

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_MOR::ItemDurationNfy(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ItemDurationNfy");

    MS_ASSERT(p_out_params->uc_params.uc_params_bitmask & (uint32_t)E_UC_PARAM_TYPE_DURATION);

    SendNfyDuration(p_item->GetXconnection(),
		    result,
		    p_out_params->uc_params.duration);
}

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_MOR::ItemInfoReady(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ItemInfoReady");

    MS_ASSERT(
	(result != MS_STATUS_OK) ||
	(p_out_params->params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_PACKET_SIZE));
    
    SendNfyXConInfo(p_item->GetXconnection(),
		    result,
		    (unsigned char)p_out_params->packet_size);
}


/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_MOR::PrivateDataSaved(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    SendFinishedSavingPrivateData(
	p_item->GetXconnection(),
	result);
}

/** 
 * @brief  CB from Item to nfy that the add PMT to stream action is done
 * @pre 
 * 
 * @param p_item 
 * @param p_action_list 
 * @param p_out_params 
 * @param result 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void MS_MOR::PmtAddedToRecordedFile(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    FinishedAddingPMTToRecording(
	p_item->GetXconnection(),
	result);
}

#ifdef ENABLE_DYNAMIC
void MS_MOR::SplicerClosedCallback(
    _in_ SPLICER	    *p_splicer,
    _in_ XCONNECTION        xcon,
    _in_ ITEM_ACTION_LIST   *p_action_list,
    _in_ MS_STATUS	    result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SplicerClosedCallback");
    XBOOL is_main_asset;
    is_main_asset = p_splicer->IsMainAsset(xcon);
    if (XTRUE == is_main_asset)
    {
	if (MS_XCON_TYPE_LOCAL_LIVE == p_splicer->m_main_xcon_type)
	{
	    ITEM_ACTION_LIST action_list ; 
	        
	    action_list.xcon_type = MS_XCON_TYPE_LOCAL_LIVE ;
	    action_list.actions_bit_map = E_ITEM_LOCAL_LIVE_ACT_RUN_LOCAL_LIVE ; 

	    p_splicer->ItemUndoActionList(
		xcon,
		&action_list,
		StopRunLiveCallback); 

	}
	else 
	{
	    if (p_splicer->Destruct(xcon) != MS_STATUS_OK)
	    {
	        MS_ASSERT_ZERO("failed to destruct splicer");
    	    }
            p_splicer->SPLICER::~SPLICER();
	    if (SPLICER_MGR::DeleteSplicer(p_splicer) != MS_STATUS_OK)
	    {
	        MS_ASSERT_ZERO("failed to delete splicer");
	    }
        }
    }
    else
    {
	/*not Main asset just remove item form splicer*/
	p_splicer->RemoveItem(xcon);
    }
    if (MAIN_ASSET_XCONNECTION != xcon)
    {
	SendNfyState(xcon, result, MS_ITEM_CLOSED);
    }
}
#endif
/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 */
void MS_MOR::ItemClosed(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ItemClosed");
    XCONNECTION closed_xcon = p_item->GetXconnection();

    p_item->ITEM::~ITEM();

    if(ITEM_MGR::DeleteItem(p_item) != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("failed to delete item");
    }

    SendNfyState(closed_xcon, result, MS_ITEM_CLOSED);
}

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_MOR::FileTransferInfoNfy(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FileTransferInfoNfy");

    MS_ASSERT(
	(result != MS_STATUS_OK) ||
	(p_out_params->params_bit_mask & 
	 (uint32_t)E_ITEM_PARAM_TYPE_FILE_TRANSFER_INFO));
    
    SendNfyFileTransferInfo(p_item->GetXconnection(),
			    result,
			    &(p_out_params->ft_info));
}

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_MOR::PmtProcessingCompleteNfy(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PmtProcessingCompleteNfy");

    MS_ASSERT(result == MS_STATUS_OK);
    
    XDEBUG_TRACE1_2("xcon = %u, status = %s", p_item->GetXconnection(),
		    MS_COMMON::StatusToString(result));
#if defined HIJACK_CONNECTION_FOR_TESTING
		/*if we are in MS test env we need a way to call pmt processing complete.
		 this hook allows us to do it by doing set speed to a specific unsupported speed*/
    SendNfySpeed(p_item->GetXconnection(),
		 XTRUE,
		 MS_STATUS_OK,
		 MS_MEDIASHARE_SET_SPEED_HOOK_FOR_PMT_PROCESSING_DONE);
#else
    SendNfyPmtProcessingComplete(p_item->GetXconnection(),
				 result);
#endif
}

/**
 * @brief
 *
 * @param p_item
 * @param p_action_list
 * @param p_out_params
 * @param result
 */
void MS_MOR::ItemMulticastUpdated(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ItemMulticastUpdated");

    MS_ASSERT(
	(result != MS_STATUS_OK) ||
	(p_out_params->net_descriptors.net_params_bit_mask & (uint32_t)E_ITEM_NET_PARAM_TYPE_MULTICAST_REQUEST));
        
    XDEBUG_TRACE1_2("xcon = %u, status = %s", p_item->GetXconnection(),
		    MS_COMMON::StatusToString(result));

    SendNfyMulticast(p_item->GetXconnection(),
		     result,
		     p_out_params->net_descriptors.p_multicast_request);
}

/**
 * @brief
 *
 * @param p_params_string
 * @param p_params
 */
void MS_MOR::ParseParams(
    _in_ const char    *p_params_string,
    _in_ ITEM_PARAMS   *p_params,
    _in_ char          *src_buf)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ParseParams");
    
    /* TODO: Consider returning error if parsing fails */
    
    const  char 	*p_val;
    char  		*p_temp;
    unsigned int    	 val_len;
    long int 		 long_val;
    
    /* parse packet size */
    GetNextVal(p_params_string, "packet_size", &p_val, &val_len);
    if (p_val != NULL)
    {
	p_params->packet_size = (XSHORT)strtol(p_val, &p_temp, 10);
	MS_ASSERT(p_temp == (p_val + val_len)); /* assert that it's number */
	MS_ASSERT(val_len > 0); /* assert non-empty */
	
/* In I3 packet_size=1 was given for data files, so should not assert */
#define PDL_HACK_TO_SUPPORT_I3
#ifndef PDL_HACK_TO_SUPPORT_I3
	if ((p_params->params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_FILE_TYPE) &&
	    (p_params->src_file_type.is_data_file == XTRUE))
	{
	    MS_ASSERT_ZERO("packet size argument should not be given for "
			   "data files");
	}
#endif
	p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_PACKET_SIZE;
    }

    /* parse source file name */
    GetNextVal(p_params_string, "src_file", &p_val, &val_len);
    if (p_val != NULL)
    {
	MS_ASSERT((val_len < MS_MAX_FILE_NAME) && (val_len > 0));
	/* points to the pre allocated src buffer before coping data into it */
	p_params->source.file_source.p_file_name = src_buf;
	strncpy(p_params->source.file_source.p_file_name, p_val, val_len);
	p_params->source.file_source.p_file_name[val_len] = '\0';  /* null terminate */
	p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_FILE_SOURCE;
    }

    /* parse horizontal http client source file name */
    GetNextVal(p_params_string, "src_url", &p_val, &val_len);
    if (p_val != NULL)
    {
	MS_ASSERT((p_params->params_bit_mask &
		   E_ITEM_PARAM_TYPE_FILE_SOURCE) == 0);
	MS_ASSERT((val_len < MS_MAX_HTTP_URL_LEN_FUSION) && (val_len > 0));
	/* points to the pre allocated src buffer before coping data into it */
	p_params->source.path_source.p_path = src_buf;
	strncpy(p_params->source.path_source.p_path, p_val, val_len);
	p_params->source.path_source.p_path[val_len] = '\0';  /* null terminate */
	p_params->params_bit_mask |= E_ITEM_PARAM_TYPE_PATH_SOURCE;
	
	/* parse horizontal http client source offset */
	GetNextVal(p_params_string, "last_viewed_time_position", &p_val, &val_len);
	if (p_val != NULL)
	{
	    XULONG temp_pos;
            temp_pos = strtoul(p_val, &p_temp, 10);
            XI64SetLong(&(p_params->pos.time_pos),0,temp_pos);
            p_params->pos.type = MS_POSITION_TYPE_BY_TIME;
            MS_ASSERT(p_temp == p_val + val_len); /* assert that it's number */
            MS_ASSERT(val_len > 0);

            XDEBUG_TRACE1_2("last_viewed_time_position  is [%u,%u]",
                            MSUTILS::XI64Hi(&(p_params->pos.time_pos)),
                            MSUTILS::XI64Low(&(p_params->pos.time_pos)));

	}
	else
	{
	    XDEBUG_WARN2_0("path src url supplied, but last viewed time position not defined."
			   " - assuming 0");
	    p_params->source.path_source.offset64 = ms_zero64;
	}	
    }
#ifdef ENABLE_ABR
    /* parse adaptive bitrate live source path name */
    GetNextVal(p_params_string, "download_src_url", &p_val, &val_len);
    if (p_val != NULL)
    {
	MS_ASSERT((p_params->params_bit_mask &
		 E_ITEM_PARAM_TYPE_FILE_SOURCE) == 0);
	MS_ASSERT((val_len < MS_MAX_HTTP_URL_LEN) && (val_len > 0));
	/* points to the pre allocated src buffer before coping data into it */
	p_params->source.path_source.p_path = src_buf;
	strncpy(p_params->source.path_source.p_path, p_val, val_len);
	p_params->source.path_source.p_path[val_len] = '\0';  /* null terminate */
	p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_PATH_SOURCE;	
    }
#endif

#ifdef ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK    
     GetNextVal(p_params_string, "server_timeout", &p_val, &val_len);
    if(p_val != NULL)
    {
	p_params->server_timeout.timeout = strtol(p_val,&p_temp,10);
	p_params->server_timeout.timeout_set = XTRUE;/* note that this parameter was given */
	MS_ASSERT(p_temp == (p_val + val_len)); /* assert that it's number */
	MS_ASSERT(val_len > 0);
	p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_SERVER_TIMEOUT;
	XDEBUG_TRACE1_1("got server timeout = %d",p_params->server_timeout.timeout);
    }

#endif
#ifdef ENABLE_FT
    /* parse progressive download source file name */
    GetNextVal(p_params_string, "download_src_url", &p_val, &val_len);
    if (p_val != NULL)
    {
	MS_ASSERT((p_params->params_bit_mask &
		   E_ITEM_PARAM_TYPE_FILE_SOURCE) == 0);
	MS_ASSERT((val_len < MS_MAX_HTTP_URL_LEN) && (val_len > 0));
	/* points to the pre allocated src buffer before coping data into it */
	p_params->source.download_source.p_file_name = src_buf;
	strncpy(p_params->source.download_source.p_file_name, p_val, val_len);
	p_params->source.download_source.p_file_name[val_len] = '\0';  /* null terminate */
	p_params->params_bit_mask |= E_ITEM_PARAM_TYPE_DOWNLOAD_FILE_URL;
	
	/* parse download_source_offset */
	GetNextVal(p_params_string, "download_source_offset", &p_val, &val_len);
	if (p_val != NULL)
	{
	    ConvertHexStringToXI64(p_val, val_len, &p_temp, 
				   &p_params->source.download_source.offset64);
	    MS_ASSERT(p_temp == p_val + val_len); /* assert that it's number */
	    MS_ASSERT(val_len > 0); /* assert non-empty */
	    p_params->params_bit_mask |= E_ITEM_PARAM_TYPE_DOWNLOAD_OFFSET; 
	    XDEBUG_TRACE1_2("-MS_API- download_source_offset is [%X,%08X]",
			    MSUTILS::XI64Hi(&p_params->source.download_source.offset64),
			    MSUTILS::XI64Low(&p_params->source.download_source.offset64));
	}
	else
	{
	    XDEBUG_WARN2_0("download src url supplied, but offset not defined."
			   " - assuming 0");
	    XI64SetLong(&p_params->source.download_source.offset64, 0, 0);	   
	}	

	/* parse download_source_length */
	GetNextVal(p_params_string, "download_source_length", &p_val, &val_len);
	if (p_val != NULL)
	{
	    ConvertHexStringToXI64(p_val, val_len, &p_temp, 
				   &p_params->source.download_source.length64);
	    MS_ASSERT(p_temp == p_val + val_len); /* assert that it's number */
	    MS_ASSERT(val_len > 0); /* assert non-empty */
	    p_params->params_bit_mask |= E_ITEM_PARAM_TYPE_DOWNLOAD_LENGTH; 
	    XDEBUG_TRACE1_2("-MS_API- download_source_length is [%X,%08X]",
			    MSUTILS::XI64Hi(&p_params->source.download_source.length64),
			    MSUTILS::XI64Low(&p_params->source.download_source.length64));
	}
	else
	{
	    XDEBUG_WARN2_0("download src url supplied, but length not defined");
	    XI64SetLong(&p_params->source.download_source.length64, 0, 0);	   
	}	
    }
#endif /* if (defined(ENABLE_FT) || defined(ENABLE_ABR)) */

    /* parse dest file name */
    GetNextVal(p_params_string, "dest_file", &p_val, &val_len);
    if (p_val != NULL)
    {
	MS_ASSERT((val_len < MS_MAX_FILE_NAME) && (val_len > 0));
	strncpy(p_params->dest.file_dest.p_file_name, p_val, val_len);
	p_params->dest.file_dest.p_file_name[val_len] = '\0';  /* null terminate */
	p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_FILE_DEST;

	/* parse open_new_file flag - it is in dest union */
	/* this variable is introduce to handle BDL recording file open mode should not be append and truncate */
	GetNextVal(p_params_string, "open_new_file", &p_val, &val_len);
	if (p_val != NULL)
	{
	    if (strncmp(p_val, "true", val_len) == 0)
	    {
			p_params->dest.file_dest.open_new_file = XTRUE;
	    }
	    else if (strncmp(p_val, "false", val_len) == 0)
	    {
			p_params->dest.file_dest.open_new_file = XFALSE;
	    }
	    else
	    {
			MS_ASSERT_ZERO("Wrong value for open_new_file\n");
			p_params->dest.file_dest.open_new_file = XFALSE;
	    }
	    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NEW_FILE;
	}
	else
	{
	    XDEBUG_WARN2_0("dest file supplied but not defined if new file is required for "
			   "recording or not - assuming not required");
	    p_params->dest.file_dest.open_new_file = XFALSE;	    
	}

	/* parse append flag - it is in dest union */
	GetNextVal(p_params_string, "append_to_file", &p_val, &val_len);
	if (p_val != NULL)
	{
	    if (strncmp(p_val, "true", val_len) == 0)
	    {
		    /* append_to_file = true and open_new_file = false ==> for append recording*/
			p_params->dest.file_dest.append_to_file = XTRUE;
	    }
	    else if (strncmp(p_val, "false", val_len) == 0)
	    {
	     	/* append_to_file = false and open_new_file = true ==> for new recording*/
			p_params->dest.file_dest.append_to_file = XFALSE;
	    }
	    else
	    {
			MS_ASSERT_ZERO("Wrong value for append_to_file\n");
			p_params->dest.file_dest.append_to_file = XFALSE;
	    }
	    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_APPEND_FILE;
	}
	else
	{
	    XDEBUG_WARN2_0("dest file supplied but not defined if appended "
			   "recording or not - assuming not appended");
	    p_params->dest.file_dest.append_to_file = XFALSE;	
	}				
    }

    /* parse file type flag (stream or data), relevant for both source and dest */
    GetNextVal(p_params_string, "data_file", &p_val, &val_len);
    if (p_val != NULL)
    {
	if (strncmp(p_val, "true", val_len) == 0)
	{
	    p_params->src_file_type.is_data_file = XTRUE;
	    /* mark also packet_size, since there is no packet size in
	       data_files */
	    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_PACKET_SIZE;
	}
	else if (strncmp(p_val, "false", val_len) == 0)
	{
	    p_params->src_file_type.is_data_file = XFALSE;
	}
	else
	{
	    MS_ASSERT_ZERO("Wrong value for is_data_file\n");
	    p_params->src_file_type.is_data_file = XFALSE;
	}
	p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_FILE_TYPE;
    }
    else
    {
	if ((p_params->params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_FILE_DEST) ||
	    (p_params->params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_FILE_SOURCE))
	{
	    XDEBUG_WARN2_0("file supplied but not defined if "
			   "data or stream. assuming stream file");
	}
	p_params->src_file_type.is_data_file = XFALSE;
    }	





    /* parse file type flag (stream or data), relevant for both source and dest */
    GetNextVal(p_params_string, "audio_only", &p_val, &val_len);
    if (p_val != NULL)
    {
	if (strncmp(p_val, "true", val_len) == 0)
	{
	    XDEBUG_TRACE1_0("audio_only=true!");
	    p_params->src_file_type.is_audio_only_stream = XTRUE;
    }	
	else if (strncmp(p_val, "false", val_len) == 0)
	{
	    XDEBUG_TRACE1_0("audio_only=false!");
	    p_params->src_file_type.is_audio_only_stream = XFALSE;
	}
	else
	{
	    MS_ASSERT_ZERO("Wrong value for is_data_file\n");
	    p_params->src_file_type.is_audio_only_stream = XFALSE;
	}

	p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_FILE_TYPE;
    }	
    else
    {
	p_params->src_file_type.is_audio_only_stream = XFALSE;
    }	



    /* When parsing network params , we have to make sure that PDL and straming is not 
      done on the same connection as we have one union holding both (source.net_sources). */
    if((!(p_params->params_bit_mask & E_ITEM_PARAM_TYPE_FILE_SOURCE)) &&
       (!(p_params->params_bit_mask & E_ITEM_PARAM_TYPE_DOWNLOAD_FILE_URL)) &&
	!(p_params->params_bit_mask & E_ITEM_PARAM_TYPE_PATH_SOURCE) )
    {
        ParseNetParams(p_params , p_params_string, src_buf);
    }
    
    /* TBD: the following three params are going to become oboslete.
       Instead, SetSpeed/Position should be used. */
    
    /* parse speed */
    GetNextVal(p_params_string, "speed", &p_val, &val_len);
    if (p_val != NULL)
    {
	XDEBUG_WARN1_0("speed parameter should no longer be used");
	p_params->speed = (XSHORT)strtol(p_val, &p_temp, 10);
	MS_ASSERT(p_temp == (p_val + val_len)); /* assert that it's number */
	MS_ASSERT(val_len > 0);
	p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_SPEED;
    }

    /* parse position - note: position given from user is always 
       displayed position by time */
    GetNextVal(p_params_string, "start_pos", &p_val, &val_len);
    if (p_val != NULL)
    {
	XDEBUG_WARN1_0("start_pos parameter should no longer be used");
	long_val = strtol(p_val, &p_temp, 10);
	MS_ASSERT(p_temp == (p_val + val_len)); /* assert that it's number */
	MS_ASSERT(val_len > 0);
	if (long_val < 0)  /* make sure it's unsigned */
	{
	    MS_ASSERT_ZERO("\"start_pos\" must be unsigned!!!");
	}
	else
	{
	    XI64SetLong(&p_params->pos.time_pos, 0, (uint32_t)long_val);
	    p_params->pos.type = MS_POSITION_TYPE_BY_TIME;
	    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_POSITION;
	}
    }

    /* parse ref point */
    GetNextVal(p_params_string, "from_where", &p_val, &val_len); /* optional */
    if (p_val == NULL) /* doesn't exist */
    {
	p_val = "begin"; /* default to begin of file */
    }
    else
    {
	XDEBUG_WARN1_0("from_where parameter should no longer be used");
	/* note: this is the only place in the code where "from_where" ref point is 
	   given separately than the position itself. need to check that the position
	   is already set. */
	MS_ASSERT((p_params->params_bit_mask & 
		   (uint32_t)E_ITEM_PARAM_TYPE_POSITION) != 0);
    }
    if (strncmp(p_val, "begin", val_len) == 0)
    {
	p_params->pos.from_where = MS_REF_POINT_START;
    }
    else if (strncmp(p_val, "end", val_len) == 0)
    {
	p_params->pos.from_where = MS_REF_POINT_END;
    }
    else
    {
	MS_ASSERT_ZERO("\"from_where\" must be either "
		       "\"begin\" or \"end\"");
    }

    /* Parse USER_CONTENT content source */
#ifdef MS_ENABLE_PLAY_FROM_NON_TS
    GetNextVal(p_params_string, "user_content_source", &p_val, &val_len);
    if (p_val != NULL) /* parameter found */
    {

	MS_ASSERT((p_params->params_bit_mask &
		   E_ITEM_PARAM_TYPE_FILE_SOURCE) == 0);
	MS_ASSERT((p_params->params_bit_mask &
		   E_ITEM_PARAM_TYPE_DOWNLOAD_FILE_URL) == 0);
	MS_ASSERT((p_params->params_bit_mask &
		   E_ITEM_PARAM_TYPE_NET_SOURCES) == 0);
	MS_ASSERT((val_len < MS_MAX_HTTP_URL_LEN) && (val_len > 0));

	/* points to the pre allocated src buffer before coping data into it */
	p_params->source.user_content_src.p_uri = src_buf;
	strncpy(p_params->source.user_content_src.p_uri, p_val, val_len);
	p_params->source.user_content_src.p_uri[val_len] = '\0';  /* null terminate */
	p_params->params_bit_mask |= E_ITEM_PARAM_TYPE_USER_CONTENT_SOURCE;
    }
#endif /* MS_ENABLE_PLAY_FROM_NON_TS */

    /* Parse udp info for VOD streaming */
    GetNextVal(p_params_string, "udp_bind_port", &p_val, &val_len);
    if (p_val != NULL)
    {
		MS_ASSERT((val_len < PORT_LEN) && (val_len > 0));
		p_params->net_descriptors.udp_info.port = atoi(p_val);
	p_params->net_descriptors.net_params_bit_mask |= E_ITEM_NET_PARAM_TYPE_UDP_CONNECTION_INFO_PORT;
	p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;
    }
		
		GetNextVal(p_params_string, "udp_bind_address", &p_val, &val_len);
		if (p_val != NULL)
		{
				MS_ASSERT((val_len < IP4_ADDR_LEN) && (val_len > 0));

				strncpy(p_params->net_descriptors.udp_info.address.ip, p_val, val_len);
				p_params->net_descriptors.udp_info.address.ip[val_len] = '\0';  /* null terminate */
	p_params->net_descriptors.net_params_bit_mask |= E_ITEM_NET_PARAM_TYPE_UDP_CONNECTION_INFO_IP;
	p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;
    }

    GetNextVal(p_params_string, "multicast_local_address", &p_val, &val_len);
    if (p_val != NULL)
    {
        MS_ASSERT((val_len < IP4_ADDR_LEN) && (val_len > 0));

        strncpy(p_params->net_descriptors.udp_info.bind_address.ip, p_val, val_len);
        p_params->net_descriptors.udp_info.bind_address.ip[val_len] = '\0';  /* null terminate */
        p_params->net_descriptors.net_params_bit_mask |= E_ITEM_NET_PARAM_TYPE_UDP_CONNECTION_INFO_MULTICAST_LOCAL_IP;
        p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;
		}

		GetNextVal(p_params_string, "average_bitrate_in_bps", &p_val, &val_len);
		if (p_val != NULL)
		{
			p_params->net_descriptors.udp_info.bps_bitrate = (XULONG)strtoul(p_val, &p_temp, 10);
	p_params->net_descriptors.net_params_bit_mask |= E_ITEM_NET_PARAM_TYPE_UDP_CONNECTION_INFO_BITRATE;
	p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;
    }

    /* Parse jitter info for UDP multicast streaming */
    GetNextVal(p_params_string, "clock_sync_jitter", &p_val, &val_len);
    if (p_val != NULL)
    {
        MS_ASSERT(val_len > 0);
		p_params->net_descriptors.udp_info.clock_sync_jitter = strtol(p_val, &p_temp, 10);
		p_params->net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_UDP_CONNECTION_INFO_JITTER;
		p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;
    }
#ifdef ENABLE_TRANSCODING
	/*ilya come here 
	  "content_url=\"%s\" client_address=\"%s\""
	  maps to  p_params->net_descriptors.source_url, net_descriptors.destination_ip
	  and then use p_net_request_mgr->GetRequestByIpUri to get the rest
	 */
	GetNextVal(p_params_string, "content_url", &p_val, &val_len);
	/*note we could use index as cookie instead at HandleTranscodingHttpRequestCallback*/
    if (p_val != NULL)
    {
		MS_STATUS ms_status = MS_STATUS_OK;
		MS_ASSERT((val_len <  64 /*ilay (ilya) where is it defined?*/) && (val_len > 0)); /* TODO - taking "64" from item.hpp - is it enough considering the transcoding URL format and the net req manager thinks it can be MS_MAX_HTTP_URL_LEN bytes */
		strncpy(p_params->net_descriptors.source_url, p_val, val_len);
		GetNextVal(p_params_string, "client_address", &p_val, &val_len);
		if (p_val != NULL)
		{
		  MS_ASSERT((val_len < (INET6_ADDRSTRLEN+1)) && (val_len > 0));
			strncpy(p_params->net_descriptors.destination_ip, p_val, val_len);
		}
		else
		{
			MS_ASSERT_ZERO("No client_address for .client_ip_addr param!");
		}
		NET_REQUESTS_MGR* p_net_request_mgr = NET_REQUESTS_MGR::GetInstance();
		MSCPP::NET_REQUESTS_MGR::NET_REQUEST* p_net_request;
		int net_request_index;
		ms_status = p_net_request_mgr->GetRequestByIpUri(
            &p_net_request,
			&net_request_index,
            p_params->net_descriptors.destination_ip,
            p_params->net_descriptors.source_url);
		if (ms_status != MS_STATUS_OK)
		{
			
			XDEBUG_ERR1_2("No request with %s, %s in request manager!!",
						   p_params->net_descriptors.destination_ip,
						   p_params->net_descriptors.source_url);
			/* TODO Need to return error if there's no matching IP addr and URL  */
		}
		else
		{
		  
	    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_FILE_SOURCE;
	    
	    /* Set defaults */
	    p_params->packet_size = 188;
	    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_PACKET_SIZE;

		/*ilya decently copied the rest from ms_fusion*/
	    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;
	    
	    p_params->net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_DESTINATION_IP;
	    p_params->net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_SOURCE_URL;

	    p_params->net_descriptors.network_layer_type = E_NETWORK_LAYER_TYPE_HTTP;
	    p_params->net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_NETWORK_LAYER_TYPE;

	    /* copy parameters from the cached request */
	    p_params->net_descriptors.protocol_ver = E_NETWORK_PROTOCOL_VERSION_BASIC; /* as this is a horizontal client */
		/*ilya these two should be prsed from */
	    p_params->net_descriptors.data_socket_info.socket_fd = p_net_request->socket_fd;
	    p_params->net_descriptors.data_socket_info.http_server_handle = p_net_request->http_conn_handle;
	    	    
	    p_params->net_descriptors.net_params_bit_mask |= 
			(uint32_t)E_ITEM_NET_PARAM_TYPE_NET_PROTOCOL_VERSION 
			| (uint32_t)E_ITEM_NET_PARAM_TYPE_DATA_SOCKET_INFO;
		
	    /* Set initial position and speed */
	    p_params->pos.type = MS_POSITION_TYPE_BY_TIME;
	    p_params->pos.from_where = MS_REF_POINT_START;
	    XI64SetLong(&p_params->pos.time_pos, 0, 0);
	    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_POSITION;
		
	    p_params->speed = 1000;
	    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_SPEED;

	    XDEBUG_TRACE3_3("xcon %d, got client-ip = %s, source-url = %s", 
			    h_media_connection,
			    p_params->net_descriptors.destination_ip,
			    p_params->net_descriptors.source_url);

		}

	}

#endif /*ENABLE_TRANSCODING*/

}


#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
void MS_MOR::ParseDrmParams( _in_ const char    *p_params_string,
			     _in_ ITEM_PARAMS   *p_params)
{    
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ParseDrmParams");
    
    const  char 	*p_val;
    unsigned int    	 val_len;
    char license_id_packet_title[64];
        
    GetNextVal(p_params_string, "drm_license_identifier", &p_val, &val_len);
    if (p_val != NULL)
    {
        MS_ASSERT(val_len > 0);
		
	p_params->drm_identifier_info.license_identifier_len = MSUTILS_AsciiToHex(p_val, val_len, (char *)p_params->drm_identifier_info.license_identifier, DRM_CLIENT_LICENSE_IDENTIFIER_LEN);
	
	/* each 2 chars in the string license ID presentation must be converted into 1 byte in the destination array*/
	MS_ASSERT(p_params->drm_identifier_info.license_identifier_len == val_len/2);
	
	sprintf(license_id_packet_title, "license ID byte array");

	MSUTILS_PrintPacket(license_id_packet_title,
			    (char*)p_params->drm_identifier_info.license_identifier,
			    p_params->drm_identifier_info.license_identifier_len);		    

	p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_DRM_IDENTIFIER;
    }
    else
    {
	XDEBUG_WARN1_0("didn't find the expected DRM params (drm_license_identifier)");
    }
    
    return;
}

#endif
/*---------------------------------------------------------------------------*/
/** 
 * @brief the client has the option to call Ms_PrepareItem in twice.
          In the first one the ext_info will include "level=1" and in the second one "level=2".
	  In some connection types this option is being used in order to separate the prepare to 2 deifferent stages.
	  The can call only one prepare without "level=1"
	  If the client will call PrepareItem with level=3 or larger than this, MS will return an err.
 * @pre 
 * 
 * @param p_params_string the ext_info string passed by the client
 * @param p_level out int parameter include the prepare level (1 or 2)
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void MS_MOR::ParsePrepareLevel(    _in_ const char    	*p_params_string,
				   _in_ int          	*p_level)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ParsePrepareLevel");

    const  char 	*val;
    unsigned int    	 val_len;
    
    GetNextVal(p_params_string, "level", &val, &val_len);
    if (val != NULL)
    {
	if (val_len != 1)
	{
	    XDEBUG_ERR1_1("wrong 'level' parameter - %d", atoi(val));
	    MS_ASSERT_ZERO("wroneg 'level' parameter");
	}
	
	*p_level = atoi(val);
	
	XDEBUG_TRACE1_1("prepare 'level' parameter is %d", atoi(val));
    }
    else
    {
	/* if client didn't give a level param (it's ok in most of the connection types), give it default number '1' */
	*p_level = 1;
    }

    return;
}


/*---------------------------------------------------------------------------*/
void MS_MOR::ParseVideoEncoding(
    _in_ MS_COMPONENT_ENCODING_TYPE    enc_type,
    _in_ ITEM_PARAMS *p_item_params)
/*!<
  \Description: Parses the video encoding type (MPEG2/MPEG4)
  \Parameters:
  \- enc_type : the video encoding type supplied by the client.
  \- p_item_params - Pointer to the item params bag that will include the
  parsed video encoding value
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ParseVideoEncoding");
    
    p_item_params->params_bit_mask |= 
	(uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ENCODING;    

    switch (enc_type)
    {
	case MS_COMPONENT_ENC_VIDEO_MPEG1:
	    p_item_params->video_enc_type = 
		E_ITEM_VIDEO_ENCODING_TYPE_MPEG1;
	    break;

	case MS_COMPONENT_ENC_VIDEO_MPEG2:
	    p_item_params->video_enc_type = 
		E_ITEM_VIDEO_ENCODING_TYPE_MPEG2;
	    break;

	case MS_COMPONENT_ENC_VIDEO_MPEG4:
	    p_item_params->video_enc_type = 
		E_ITEM_VIDEO_ENCODING_TYPE_MPEG4;
	    break;

	case MS_COMPONENT_ENC_VIDEO_MPEG4_P2:
	    p_item_params->video_enc_type = 
		E_ITEM_VIDEO_ENCODING_TYPE_MPEG4_P2;
	    break;

	case MS_COMPONENT_ENC_VIDEO_VC1:
	    p_item_params->video_enc_type = 
		E_ITEM_VIDEO_ENCODING_TYPE_VC1;
	    break;

	default:
	    if(enc_type > MS_COMPONENT_ENC_VIDEO_LAST && enc_type < MS_COMPONENT_ENC_TYPE_LAST)
	    {
		MS_ASSERT_ZERO("Expected video encoding and recieved audio encoding");
	    }
	    else
	    {
		XDEBUG_WARN1_1("Received illegal encoding value %d", enc_type);
		MS_ASSERT_ZERO("VALUE NOT HANDLED");
	    }
	    break;
    }
}


/*---------------------------------------------------------------------------*/
MS_STATUS MS_MOR::GetNextVal(_in_  const char 	 *extra_params,
			     _in_  const char 	 *var,
			     _out_ const char 	**p_val,
			     _out_ unsigned int  *p_val_len)
/*!<
  \Description: Retrieves the first pair of (variable, value) from the given
  string. NOTE: values must be quoted by '"', and whitespace is ignored.
  \Parameters:
  \- item_ext_info : The extended params string
  \- var : A NULL terminated string holding the variable name. All the prints
  and strlen(var) are OK, since we know it's NULL terminated.
  \- p_val :  will point to the next value in the string
  \- p_val_len : will hold the value's length
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetNextVal");
    MS_STATUS ms_status = MS_STATUS_OK;
    char      *temp;
    XBOOL      var_found = XFALSE;
    /* in order to avoid substring confusion (like finding src_url when there is only download_src_url in the params),
     we're searching always the param name with space before it's first char */
 

    temp = (char*)strstr(extra_params, var); /* search for var in string */

    if (temp != NULL) 
    {       
	/* if this is not the first var, than a white spacse must appear before the first var char
	   (we're adding this check to avoid substring confusion 
	   (like finding src_url when there is only download_src_url in the params))*/
	if((temp != extra_params) && (isspace(*(temp-1))))
	{
	    var_found = XTRUE;
	}
	else if(temp == extra_params)
	{
	    /* if this is the first param we're not expecting white space before it*/
	    var_found = XTRUE;
	}
    }
    
    if(var_found == XTRUE)
    {
	*p_val = temp+strlen(var);
	*p_val = SkipWhitespace(*p_val); /* get to assignment operator */
	if (**p_val != ASSIGN_CHAR)
	{
	    XDEBUG_ERR1_2("missing assignment char `%c' after variable %s",
			  ASSIGN_CHAR, var);
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}
	
	*p_val = SkipWhitespace(*p_val+1);  /* get to quote character */
	if (**p_val != VAL_QUOTE)
	{
	    XDEBUG_ERR1_2("missing opening quote `%c' before value of %s",
			  VAL_QUOTE, var);
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}
	(*p_val)++;   /* advance to first char of value (after quote)*/
	temp = (char *)strchr(*p_val, VAL_QUOTE);
	if (temp == NULL)
	{
	    XDEBUG_ERR1_2("missing closing quote `%c' after value of %s",
			  VAL_QUOTE, var);
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}
	*p_val_len = temp - *p_val;   /* length of variable */
    }
    else
    {
	    *p_val = NULL;
	    *p_val_len = 0;
	    XDEBUG_TRACE3_1("variable `%s' isn't present in params string",
			    var);
    }

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("error while parsing extended params string");
    }
    return ms_status;
}


/*---------------------------------------------------------------------------*/
const char* MS_MOR::SkipWhitespace(_in_ const char *string_begin)
/*!<
  \Description: Skips whitespace (as defined in isspace()) in the given string,
  and returns a pointer to the first non-whitespace character.
  \Parameters:
  \- string_begin : begin point in string
  \Returns: first non-whitespace character if found, or null terminator.
  \*---------------------------------------------------------------------------*/
{
    while ((*string_begin != '\0') && isspace(*string_begin))
    {
	string_begin++;
    }

    return string_begin;
}

/*---------------------------------------------------------------------------*/
void MS_MOR::ParseNetParams( _in_ ITEM_PARAMS 		*p_params,
				  _in_ const char       *p_params_string,
				  _in_ char        	*src_buf)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ParseNetParams");
    int num_netsrcs = 0 ; 
    MS_NET_SRC 	*p_netsrcs ; 

    /* points to the pre allocated source buffer */
    p_netsrcs = (MS_NET_SRC*)src_buf;

    p_params->source.net_sources.num_netsrcs = 0 ; 
    /* add all AV net srcs to the netsrc filter */
    ParseNetSrcs(p_params_string,
		 MS_NET_SRC_TYPE_AV,
		 p_netsrcs,
		 &num_netsrcs);
    
    /* add all DATA net srcs to the netsrc filter */
    ParseNetSrcs(p_params_string,
		 MS_NET_SRC_TYPE_DATA,
		 p_netsrcs,
		 &num_netsrcs);
    
    /* if we have net sources indicate that we have net sources */
    if (num_netsrcs)
    {
	XDEBUG_ASSERT(((p_params->params_bit_mask  & E_ITEM_PARAM_TYPE_FILE_SOURCE) == 0 )  && 
		      (p_params->params_bit_mask  & E_ITEM_PARAM_TYPE_DOWNLOAD_FILE_URL)== 0 ); 
	
	p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NET_SOURCES;
	p_params->source.net_sources.num_netsrcs = num_netsrcs ; 
	p_params->source.net_sources.p_netsrcs = p_netsrcs; 
    }
}


MS_STATUS MS_MOR::ParseNetSrcs(_in_ const char		*item_ext_info,
			       _in_ MS_NET_SRC_TYPE 	 type,
			       _out_ MS_NET_SRC 	*p_netsrcs,
			       _in_out_ int        	*p_num_netsrcs)
/*!<
  \Description: Finds netsrcs in extended_info and parses them.
  \Parameters:
  \- item_ext_info: The extended info string
  \- type: one of MS_NET_SRC_TYPE_AV or MS_NET_SRC_TYPE_DATA
  \- p_netsrcs: array to hold the parsed AV net srcs
  \- p_num_netsrcs: number of elements in the array.
  NOTE: num_netsrcs is also an input parameter, meaning that the array might
  be partly filled when this function is called.
  \Returns: MS_STATUS_OK if string was parsed succesfully, MS_STATUS_ERROR
  otherwise
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ParseNetSrcs");
    MS_STATUS 		 ms_status = MS_STATUS_OK;
    const char 		*val;
    unsigned int 	 val_len;
    char 		*var_name = NULL;

    switch (type)
    {
	case MS_NET_SRC_TYPE_AV:
	    var_name = "av_net_src";
	    break;
	case MS_NET_SRC_TYPE_DATA:
	    var_name = "data_net_src";
	    break;
	case MS_NET_SRC_TYPE_INVALID:
	case MS_NET_SRC_TYPE_LAST:
	    XDEBUG_ERR1_1("type %d unrecognized", type);
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }

    do
    {
	ms_status = GetNextVal(item_ext_info, var_name, &val, &val_len);
	MS_XERR_AB(ms_status == MS_STATUS_OK);

	if (val != NULL)
	{
	    ms_status = ParseIpAndPort(
		val, val_len,
		p_netsrcs[*p_num_netsrcs].ip_address,
		&(p_netsrcs[*p_num_netsrcs].port_num));
	    MS_XERR_AB(ms_status == MS_STATUS_OK);

	    /* set type of netsrc to AV */
	    p_netsrcs[*p_num_netsrcs].type = type;

	    /* advance number of netsrcs, which is also index in array */
	    ++(*p_num_netsrcs);

	    /* advance pointer to end of current value, for next iteration */
	    item_ext_info = val + val_len;
	}
    }
    while (val != NULL);

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MS_MOR::ParseIpAndPort(_in_ const char        *p_begin,
				 _in_ unsigned int       len,
				 _out_ char      	*ip_address,
				 _out_ unsigned short 	*p_port_num)
/*!<
  \Description: parses an ip_address:port string in the format
  "xxx.xxx.xxx.xxx:yyy". Copies the ip address string into the ip_address
  variable, converts port to an unsigned short and copies it into
  p_port_num_variable.
  \Parameters:
  \- p_begin: pointer to begining of "ip_address:port" string
  \- len : length of the "ip_address:port" string
  \- ip_address: will hold a copy of the ip_address.
  \- p_port_num_variable: will hold the port number
  \Returns: MS_STATUS_OK if string was parsed succesfully, MS_STATUS_ERROR
  otherwise
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ParseIpAndPort");
    MS_STATUS ms_status = MS_STATUS_OK;
    unsigned int addr_len;
    char *p_temp;

    /* find colon which separates ip_address from port number */
    p_temp = (char*)strchr(p_begin, ':');
    /* make sure it exists */
    if ((p_temp == NULL) || ((unsigned)(p_temp-p_begin) > len))
    {
	MS_ASSERT_ZERO("missing colon ':' in IP address");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    /* keep length of ip address */
    addr_len = p_temp-p_begin;
    /* copy ip address into extended params struct */
    strncpy (ip_address, p_begin, addr_len);
    ip_address[addr_len] = '\0'; /* null terminate */
    /* set p_begin to point to begining of port number */
    p_begin = p_temp+1;
    /* update length of string */
    len = (len - addr_len)  - 1; /* 1 for the colon, 1 for the newline */
    *p_port_num = (XUSHORT)strtol(p_begin, &p_temp, 10);
    if (p_temp != (p_begin + len))
    {
	MS_ASSERT_ZERO("port is not a number"); /* assert it's number */
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}


/*---------------------------------------------------------------------------*/
void MS_MOR::ConvertHexStringToXI64(_in_ const char    *p_begin, 
				    _in_ unsigned int   len, 
				    _out_ char        **p_end, 
				    _out_ XI64         *p_val64)
/*!<
  \Description: TBD
  \Parameters: 
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ConvertHexStringToXI64");

    
    XLONG    first = 0;
    XULONG   second = 0;
    char     first_bytes[9]; /* long plus null termination */
    char    *p_temp_end;

    /* hexa value, of two longs, may be up to 16 characters */
    MS_ASSERT(len <= 16);

    if (len <= 8)
    {
	second = strtoul (p_begin, p_end, 16);	
	MS_ASSERT((second < 0xFFFFFFFF) ||
		  (second == 0xFFFFFFFF && errno != ERANGE));
    }

    else
    {
	second = strtoul (p_begin + len - 8, p_end, 16);
	memcpy (first_bytes, p_begin, len - 8);
	first_bytes[len - 8] = 0;
	first = strtol (first_bytes, &p_temp_end, 16);
    }

    /* save in output param */
    XI64SetLong(p_val64, first, second);
    
    XDEBUG_TRACE1_4("-MS_API- we've got two longs: [%X,%08X], set them in XI64 [%X,%08X]",
		    first, second, 
		    MSUTILS::XI64Hi(p_val64), MSUTILS::XI64Low(p_val64));
}


/*---------------------------------------------------------------------------*/
void MS_MOR::GenerateUniqueMonitorID(_in_  XUCHAR  monitor_index,
				     _out_ XULONG *p_handle)
/*!<
  \Description: Generates a unique handle
                MUST BE CALLED WHILE MonitorsDatabaseSem is acquired
  \Parameters: 
  \- p_handle : will store the generated handle
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GenerateUniqueMonitorID");

    /* counter which is used for generating unique handles for monitors */
    static XULONG counter = 0;

    if (++counter == 0x00FFFFFF) /* handle wrap */
        counter = 1;    

    *p_handle = ADD_MONITOR_INDEX_TO_MONITOR_ID(monitor_index,counter);

    XDEBUG_TRACE1_3("-MS_API- counter=%d, index=%d, monitor_id=%d", 
		    counter, monitor_index, *p_handle);
}

/*---------------------------------------------------------------------------*/
void MS_MOR::RemoveAllMonitors(_in_ XCONNECTION     xcon,
			       _in_ ITEM           *p_item)
/*!<
  \Description: Removed all monitors related to the specified xcon
  \Parameters: 
  \- xcon : the xcon whose monitors should be deleted
  \- p_item : pointer to the relevant item (might be NULL on error cases. In such 
              cases monitors will only be destroyed from the local list)
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("RemoveAllMonitors");

    MS_STATUS      ms_stop_status = MS_STATUS_OK;
    MS_ITEM_EVENT  ms_item_event;
    int            i;

    MS_PORT_AcquireSemaphore(MonitorsDatabaseSem);

    for (i=0; i<MAX_MONITOR_CLIENTS; i++)
    {
	if ((MonitorClients[i].xcon == xcon) && (MonitorClients[i].monitorId != 0))
	{
	    XDEBUG_TRACE1_3("-MS_API- stopping and destroying monitor id=%d, xcon=%d, p_item valid=",
			    MonitorClients[i].monitorId,
			    MonitorClients[i].xcon,
			    XBOOL_TO_STRING(XBOOLIFY(p_item != NULL)));

	    if (p_item != NULL) 
	    {
		ms_stop_status = p_item->StopMonitor(
		    MonitorClients[i].monitorId,
		    ((MonitorClients[i].monitorRequest.type == 
		      MS_MONITOR_TYPE_NFY_PROGRESS_IN_POSITION) ?
		     E_ITEM_MONITOR_TYPE_NFY_PROGRESS_IN_POSITION :
		     E_ITEM_MONITOR_TYPE_NFY_PROGRESS_IN_BYTES));
		
		/* send a notification with stop status */    
		ms_item_event.type = MS_ITEM_EVENT_MONITOR_STOPPED;

		SendNfyItemMonitor(MonitorClients[i].xcon,
				   MonitorClients[i].callback,
				   MonitorClients[i].monitorId,
				   ms_stop_status,
				   &ms_item_event);		
	    }
	    else
	    {
		XDEBUG_WARN1_1("monitor with id %d has no valid item, destroyed", 
			       MonitorClients[i].monitorId);
	    }
	    /* instead of: MS_DestroyItemMonitor(MonitorClients[i].monitorId); */
	    memset (&MonitorClients[i], 0, sizeof (MS_MONITOR_CLIENT));
	}
    }

    MS_PORT_ReleaseSemaphore(MonitorsDatabaseSem);
}
/* Should be under ifdef ENABLE_STREAM_TO_NETWORK. This needs to be merged from the "HN of EVO" stream when it's ready.
       But we need to allow transcoding to compile with the ENABLE_STREAM_TO_NETWORK define till then */
#if 0 
#ifdef ENABLE_STREAM_TO_NETWORK
void MS_MOR::HttpRequestCallback(struct mg_connection *mg_con,
				    const struct mg_request_info *mg_info,
				    void *user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_HttpRequestCallback");
    XULONG cm_connection_id = 0xc0ffee;
    MS_REQUEST         req;
    int socket_fd;
    
    /* this is an API of the HTTP_server_simulator and a Fusion component called HTTPServer */
    mg_get_socket(mg_con, &socket_fd);

    XDEBUG_TRACE1_1("Get request arrived  with socket fd=%d",socket_fd);
    memset((void*)&req, 0, sizeof(req));

    /* Any initial parsing of given HTTP headers should happen here */
    req.tag = E_MS_REQ_HTTP_GET_REQUEST;
    req.params.http_get_request.cm_connection_id = cm_connection_id;
    req.params.http_get_request.socket_fd = socket_fd;
    
    EVENTMGR::CallNfyFunc(APIEventMgrCallback, NULL, &req, sizeof(req));
}

/*---------------------------------------------------------------------------*/
void MS_MOR::HandleHttpRequestCallback(_in_ int *p_cm_connection_id,
				       _in_ int *p_socket_fd)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleHttpRequestCallback");

    ITEM_ACTION_LIST action_list;
    ITEM_PARAMS item_params;
    MS_STATUS ms_status = MS_STATUS_OK;

    
    item_params.cm_connection.cm_connection = *p_cm_connection_id;
    item_params.socket_fd 		    = *p_socket_fd;
    item_params.params_bit_mask 	    = E_ITEM_PARAM_TYPE_CM_CONNECTION |
    E_ITEM_PARAM_TYPE_SOCKET_FD;

    /* search for item that was created with this cm_connection */
    ITEM *p_item = ITEM_MGR::GetItemByCMcon(*p_cm_connection_id);

    if (p_item == NULL)
    {
	MS_ASSERT_ZERO("can't find item with given cm_connection");
	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM);
    }

    MS_ASSERT(p_item->GetXconType() 	  == MS_XCON_TYPE_PLAYBACK_TO_NETWORK
	      || p_item->GetXconType()    == MS_XCON_TYPE_LIVE_TO_NET);

    /* Propagate the request down to the chain. */
    action_list.xcon_type = p_item->GetXconType();
    switch(p_item->GetXconType())
    {
	case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:

	action_list.actions_bit_map =
	    (uint32_t)E_ITEM_PB_TO_NET_ACT_HTTP_REQ_RECEIVED;
	p_item->DoActionList(&action_list, &item_params, HttpRequestCallbackDone);
	break;
	case MS_XCON_TYPE_LIVE_TO_NET:
	    action_list.actions_bit_map =
		(uint32_t)E_ITEM_LIVE_TO_NET_ACT_HTTP_REQ_RECEIVED;
	    p_item->DoActionList(&action_list, &item_params, HttpRequestCallbackDone);
	    break;
	case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
		action_list.actions_bit_map =
			(uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_HTTP_REQ_RECEIVED;
	    p_item->DoActionList(&action_list, &item_params, HttpRequestCallbackDone);
	    break;
	case  MS_XCON_TYPE_LOCAL_PLAYBACK:
	case MS_XCON_TYPE_LOCAL_LIVE:
	case MS_XCON_TYPE_SERVER_LIVE:
	case MS_XCON_TYPE_SERVER_PLAYBACK:
	case MS_XCON_TYPE_DISK_COPY:
	case MS_XCON_TYPE_FILE_TRANSFER:
	case MS_XCON_TYPE_CLIENT_IMPORT:	
	case MS_XCON_TYPE_LOCAL_RECORD:
	case MS_XCON_TYPE_CLIENT_VOD:
	case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	case MS_XCON_TYPE_IPTV_LIVE:
	case MS_XCON_TYPE_IPTV_RECORD:
    case MS_XCON_TYPE_LOCAL_BDL_RECORD:
    case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
    case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
    case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
    case MS_XCON_TYPE_SERVER_EXPORT:
    case MS_XCON_TYPE_PLAY_USER_CONTENT:
    case MS_XCON_TYPE_IP_CLIENT_VOD:
    case MS_XCON_TYPE_UDP_CLIENT:
    case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
    case MS_XCON_TYPE_UDP_TO_DEMUX:
	    MS_ASSERT_ZERO("shouldn'e get HTTP GET request in this connection type");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
	case MS_XCON_TYPE_INVALID:
	case MS_XCON_TYPE_LAST:
	    MS_ASSERT_ZERO("INVALID connection type");
	    break;
    }
    
XDEBUG_EXIT_POINT:
    return;
}

void MS_MOR::HttpRequestCallbackDone(_in_ ITEM             *p_item,
				     _in_ ITEM_ACTION_LIST *p_action_list,
				     _in_ ITEM_PARAMS      *p_out_params,
				     _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HttpRequestCallbackDone");
    
    ITEM_VARIABLE item_var;
    ITEM_ACTION_LIST action_list;
        
    p_item->GetVariable(E_ITEM_VAR_TYPE_HTTP_CONNECTION,
			&item_var);
    
    /* if this flag is set, it says the RunItem was called already and we can run the 'Run' Graph,
       if it's not raised we're raising it and MS_DEVICEMAN_Run will run the graph */
    if(item_var.u.http_connection.is_http_connection_established == XTRUE)
    {
	switch (p_item->GetXconType())
	{
	    case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
		action_list.xcon_type = MS_XCON_TYPE_PLAYBACK_TO_NETWORK;
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_PB_TO_NET_ACT_START_PLAY;
		p_item->DoActionList(&action_list, NULL, ItemRunning);
		break;
	    case MS_XCON_TYPE_LIVE_TO_NET:
		action_list.xcon_type = MS_XCON_TYPE_LIVE_TO_NET;
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_LIVE_TO_NET_ACT_START_PLAY;
		p_item->DoActionList(&action_list, NULL, ItemRunning);
		break;
	case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
		action_list.xcon_type = MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET;
		action_list.actions_bit_map =
		    (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_START_PLAY;
		p_item->DoActionList(&action_list, NULL, ItemRunning);
		break;

	    case  MS_XCON_TYPE_LOCAL_PLAYBACK:
	    case MS_XCON_TYPE_LOCAL_LIVE:
	    case MS_XCON_TYPE_SERVER_LIVE:
	    case MS_XCON_TYPE_SERVER_PLAYBACK:
	    case MS_XCON_TYPE_DISK_COPY:
	    case MS_XCON_TYPE_FILE_TRANSFER:
	    case MS_XCON_TYPE_LOCAL_RECORD:
	    case MS_XCON_TYPE_CLIENT_VOD:
	    case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	    case MS_XCON_TYPE_IPTV_LIVE:
	    case MS_XCON_TYPE_IPTV_RECORD:
	case MS_XCON_TYPE_LOCAL_BDL_RECORD:
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	case MS_XCON_TYPE_SERVER_EXPORT:
	case MS_XCON_TYPE_PLAY_USER_CONTENT:
	case MS_XCON_TYPE_IP_CLIENT_VOD:
	case MS_XCON_TYPE_UDP_CLIENT:
	case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	case MS_XCON_TYPE_UDP_TO_DEMUX:
	case MS_XCON_TYPE_CLIENT_IMPORT:
		MS_ASSERT_ZERO("shouldn'e get HTTP GET request in this connection type");
		break;
	    case MS_XCON_TYPE_INVALID:
	    case MS_XCON_TYPE_LAST:
		MS_ASSERT_ZERO("INVALID connection type");
		break;
	}
    }
    else
    {
	/* this flag signals to MS_DEVICEMAN_Run to run the 'Run' graph */
	item_var.type = E_ITEM_VAR_TYPE_HTTP_CONNECTION;
	item_var.u.http_connection.is_http_connection_established = XTRUE;
	p_item->SetVariable(&item_var);
    }
}
#endif /* ENABLE_STREAM_TO_NETWORK */
#endif /* 0 */

#ifdef ENABLE_STREAM_TO_NETWORK
MS_STATUS MS_MOR::RegisterNetworkClientListener(MS_NETWORK_CLIENT_LISTENER listener)
{

    XDEBUG_DEFINE_FUNC_INFO("MS_MOR_RegisterNetworkClientListener");
    MS_STATUS status = MS_STATUS_ERROR;
    /* if there already is a listener then return an error without registering the new listener */
    XERR_GO(g_ms_mor_network_listener == (MS_NETWORK_CLIENT_LISTENER)XNULL);

    g_ms_mor_network_listener = listener;
    status = MS_STATUS_OK;

XDEBUG_EXIT_POINT:
    return status;

}

MS_STATUS MS_MOR::NotifyNetworkClientRequestStatus(void * cookie, MS_STATUS status)
{
  XDEBUG_DEFINE_FUNC_INFO("MS_MOR_NotifyNetworkClientRequestStatus");
  	MS_ASSERT_ZERO("To be implemented");
	return MS_STATUS_ERROR;
}

MS_STATUS MS_MOR::NotifyNetworkClientConnectionStatus(XCONNECTION xcon, MS_STATUS  status)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_MOR::NotifyNetworkClientConnectionStatus");
	MS_ASSERT_ZERO("To be implemented");
	return MS_STATUS_ERROR;
}

MS_STATUS MS_MOR::GetTranscodingConfigValues(uint16_t *port, char *buffer, size_t max_length)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_MOR_GetTranscodingConfigValues");
    MS_STATUS ms_status = MS_STATUS_OK;
    SYSTEM_STATUS sys_status;
    SYSTEMCONFIG_HANDLE  systemcommon_conf_file = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t value;
    /* The transcoding path format is [/][*][PATH][/][*][\0] ([] due to warnings in compilation) while PATH
       is the string from the config file. Since we get only the PATH from the config, we should accomplish
       the transcoding path according to the format */
    size_t length = max_length - 4;
    buffer[0] = '/';

    /* Open the SYSTEMCOMMON config file*/
    sys_status = SYSTEMCONFIG_OpenFile(MS_SYSTEMCOMMON_CONFIG_FILE, &systemcommon_conf_file);
    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
        XDEBUG_WARN1_1("Failed to open config file %s!", MS_SYSTEMCOMMON_CONFIG_FILE);
        XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    /* Get the streaming path*/
    sys_status = SYSTEMCONFIG_GetStringValue(systemcommon_conf_file,
											 MS_SYSTEMCOMMON_CONFIG_FILE_TRANSCODING_SECTION,
                                            MS_SYSTEMCOMMON_CONFIG_FILE_TRANSCODING_STR,
                                            (uint32_t *)&length,
                                            buffer+1);
    if ((!SYSTEM_STATUS_IS_OK(sys_status)) || (length > (max_length-4)))
    {
        XDEBUG_WARN1_1("Failed to get string var %s from config file!", MS_SYSTEMCOMMON_CONFIG_FILE_TRANSCODING_STR);
        XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    buffer[length+1] = '/';
    buffer[length+2] = '*';
    buffer[length+3] = '\0';

    /* now get the port */
    sys_status =  SYSTEMCONFIG_GetIntegerValue(systemcommon_conf_file,
                                            MS_SYSTEMCOMMON_CONFIG_FILE_TRANSCODING_SECTION,
                                            MS_SYSTEMCOMMON_CONFIG_FILE_TRANSCODING_PORT_NUM,
                                            &value);

    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
        XDEBUG_WARN1_1("Failed to get the integer var %s from config file!", MS_SYSTEMCOMMON_CONFIG_FILE_TRANSCODING_PORT_NUM);
        XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    
    MS_ASSERT(!(0xFFFF0000 & value)); /* Make sure that the following cast is valid */
    *port = (uint16_t)value;

    XDEBUG_TRACE1_4("%s=[%s] port=%d (len=%d(+4))",
                    MS_SYSTEMCOMMON_CONFIG_FILE_TRANSCODING_STR,
                    buffer,
		    *port,
                    length);

XDEBUG_EXIT_POINT:
    if (systemcommon_conf_file != SYSTEMCONFIG_HANDLE_INVALID)
    {
        /* Close the SYSTEMCOMMON config file*/
        sys_status = SYSTEMCONFIG_CloseFile(systemcommon_conf_file);

        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            XDEBUG_ERR1_1("Failed to close config file %s!", MS_SYSTEMCOMMON_CONFIG_FILE);
        }
    }
    return ms_status;
}


MS_STATUS MS_MOR::InitialiseHTTPServer(void)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_MOR_InitialiseHTTPServer");
    SYSTEM_STATUS status;
    char transcoding_uri_str[MAX_HTTP_PATH_PREFIX] ={'\0'};
    uint16_t  transcoding_port_number;
    HTTPSERVER_API_PBag_t pbag = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
    MS_STATUS ms_status = MS_STATUS_OK;

/* init http deamon */
	status = HTTPSERVER_API_Init();
	if(status != HTTPSERVER_API_STATUS_OK ) 
	{
	    MS_ASSERT_ZERO("Failed to initialize http server. ");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}

	ms_status = GetTranscodingConfigValues(&transcoding_port_number, transcoding_uri_str, MAX_HTTP_PATH_PREFIX); 
	if (ms_status != MS_STATUS_OK)
	{
	    MS_ASSERT_ZERO("Failed to get transcoding values");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}
	
	XDEBUG_TRACE1_2("Transcoding prefix = '%s', Transcoding port = %d", transcoding_uri_str, transcoding_port_number);

	pbag = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
	status = HTTPSERVER_API_PBAG_Create(&pbag);
	if(status != HTTPSERVER_API_STATUS_OK ) 
	{
	    MS_ASSERT_ZERO("Failed to create param bag");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}

	status = HTTPSERVER_API_PBAG_SetParam_Uri( pbag,transcoding_uri_str); 
	if(status != HTTPSERVER_API_STATUS_OK ) 
	{
	    MS_ASSERT_ZERO("Failed to set param URI");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}	

	status =     HTTPSERVER_API_PBAG_SetParam_UriCb_Data(pbag, NULL);
	if(status != HTTPSERVER_API_STATUS_OK ) 
	{
	    MS_ASSERT_ZERO("Failed to set param URI data ");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}	
	status = HTTPSERVER_API_PBAG_SetParam_UriCb(pbag,
						    TranscodingHttpRequestCallback);
	if(status != HTTPSERVER_API_STATUS_OK ) 
	{
		XDEBUG_WARN1_1("Setting Transcoding callback failed, reason %d" , status) ; 
		XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}	
	status = HTTPSERVER_API_PBAG_SetParam_IpAddr(pbag, (char *)"0.0.0.0");
	if(status != HTTPSERVER_API_STATUS_OK ) 
	{
		XDEBUG_WARN1_1("Couldn't set listening ip address (interface): reason %d" , status) ; 
		XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}	
	status = HTTPSERVER_API_PBAG_SetParam_Port(pbag, transcoding_port_number);
	if(status != HTTPSERVER_API_STATUS_OK ) 
	{
		XDEBUG_WARN1_1("Couldn't set Transcoding port: reason %d" , status) ; 
		XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}	
	status = HTTPSERVER_API_Register_Uri_CB(pbag);
	if(status != HTTPSERVER_API_STATUS_OK ) 
	{
		XDEBUG_WARN1_1("Registrations against HTTP server for transcoding request - failed , reason %d" , status) ; 
		XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}	
    
XDEBUG_EXIT_POINT:
    XDEBUG_TRACE1_1("-MS_API- Init Done. return status = %s",
		    MS_COMMON::StatusToString(ms_status));
    return ms_status;

}

/* Transcoding callbacks */
void MS_MOR::TranscodingHttpRequestCallback(HTTPSERVER_API_Connection_t connection,
					       HTTPSERVER_API_CB_STATUS_t cb_status,
					       HTTPSERVER_API_UserData_t user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_MOR_TranscodingHttpRequestCallback");
    SYSTEM_STATUS  status;
    MS_REQUEST         req;
    int socket_fd;

    if(HTTPSERVER_API_CB_STATUS_REQUEST_RECEIVED != cb_status ) 
    {
	XDEBUG_ERR1_0(" http request arrived with error. this is fatal behavior , connection needs to be restarted. "); 
	return; 
    }
    status = HTTPSERVER_API_Get_Socket(connection, &socket_fd); 
    MS_ASSERT(SYSTEM_STATUS_IS_OK(status));
    MS_MIL_DBG_2("-MS_API- http request arrived with socket fd=%d, connection-handle=0x%x",socket_fd, connection);

    memset((void*)&req, 0, sizeof(req));
    /*@note, the other parameters will be read from HTTPSERVER after context-switching, since we don't want to pass long strings
     (uri, ip-addr, range) in the message... */
    req.tag = E_MS_REQ_TRANSCODING_HTTP_GET;
    req.params.http_get_request.socket_fd = socket_fd;
    req.params.http_get_request.http_server_conn = connection;
   EVENTMGR::CallNfyFunc(APIEventMgrCallback, XNULL, &req, sizeof(req));    
}

void MS_MOR::HandleTranscodingHttpRequestCallback(   _in_ int 			*p_socket_fd,
							_in_ HTTPSERVER_API_Connection_t *p_http_server_conn)
    
{
    XDEBUG_DEFINE_FUNC_INFO("MS_MOR_HandleTranscodingHttpRequestCallback");

    SYSTEM_STATUS  status;
    MS_STATUS ms_status = MS_STATUS_OK;
    char client_ip_addr[INET6_ADDRSTRLEN+1];
    char *client_uri;
    size_t client_uri_length;
    MSCPP::NET_REQUESTS_MGR::NET_REQUEST* p_net_request;
    int net_request_index;
    /* check if entry with the specified cm_id exists (should have been added when opening MS connection) */
    NET_REQUESTS_MGR* p_net_request_mgr = NET_REQUESTS_MGR::GetInstance();
    /*char  	*p_range_string=NULL; */	/* received pointer to header data */

    /* Add a new entry to the net_manager */
    /* Note: according to HTTPSERVER the returned string is NULL terminated */

    status = HTTPSERVER_API_GetPath(
	*p_http_server_conn,
	&client_uri,
	&client_uri_length);
    XERR_GO(SYSTEM_STATUS_IS_OK(status));

    HTTPSERVER_API_GetDestIpAddr(
            *p_http_server_conn,
            client_ip_addr,
            INET_ADDRSTRLEN + 1);
    XERR_GO(SYSTEM_STATUS_IS_OK(status));
//ilya getting this down temporarily
/*     status = HTTPSERVER_API_GetHeaderValue( */
/* 	*p_http_server_conn, */
/* 	(char*)"Range", */
/* 	&p_range_string, */
/* 	&range_string_length); */
/*     XERR_GO(SYSTEM_STATUS_IS_OK(status)); */
 
    /* XDEBUG_TRACE1_3("Handling client request from IP-addr=%s, requested-uri=%s, start-position=%s", client_ip_addr, client_uri, p_range_string); */
    XDEBUG_TRACE1_2("Handling client request from IP-addr=%s, requested-uri=%s", client_ip_addr, client_uri);

    /* try to add a new entry */
    ms_status = p_net_request_mgr->GetRequestByIpUri(
            &p_net_request,
	    &net_request_index,
            client_ip_addr,
            client_uri);

    if (ms_status != MS_STATUS_OK)
    {
	/* Failed to find an existing entry, meaning that a new entry should be created */  
	ms_status = p_net_request_mgr->AddRequestEntry(
	    &p_net_request,
            &net_request_index);

	/* If adding an entry failed - send error response to client and close socket */
	if(ms_status != MS_STATUS_OK)
	{
	    XDEBUG_WARN1_1("Failed to add a client's request to cache (status=%s). Sending error response to client and closing socket", 
			   MS_COMMON::StatusToString(ms_status));

	    /* notify client... */
	    HTTP_NET_LAYER::SendErrorAndClose(*p_http_server_conn, *p_socket_fd, MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR);  
	}
	else
	{
	    /* set the parameters within the request */
	    p_net_request->http_conn_handle = *p_http_server_conn;
	    p_net_request->socket_fd = *p_socket_fd;
	    strcpy(p_net_request->destination_ip, client_ip_addr);
	    strcpy(p_net_request->source_url, client_uri);
	    //ilya strcpy(p_net_request->range_str, p_range_string);

	    /* Notify CORE on the new request */
	    XDEBUG_TRACE1_2("Informing CORE on the new request, index_in_cache=%d, pointer=0x%x", net_request_index, p_net_request);
	    g_ms_mor_network_listener(*p_http_server_conn, p_net_request);
	}
    }
    else
    {
	/* Request with same uri+ip_addr is already in cache (as long as the request is in cache it means that no media-connection is yet opened for this request). 
	   override it internally without informing CORE. */
	XDEBUG_TRACE1_0("A request from same client and same URI is still pending. Overriding request's params");
	
	/* overriding request's params */
	p_net_request->http_conn_handle = *p_http_server_conn;
	p_net_request->socket_fd = *p_socket_fd;
	//ilya strcpy(p_net_request->range_str, p_range_string);
    }

XDEBUG_EXIT_POINT:
    return;
}

/*---------------------------------------------------------------------------*/
void MS_MOR::SendNfyNetworkListener(HTTPSERVER_API_Connection_t connection, void * cookie)
/*!<
    \Description: Notifies MS client that speed has been set or get
      \Parameters:
          \- xcon : Xcon associated with the item
	      \- is_set : XTRUE if the speed has been set, XFALSE if got speed
	          \- status : MS_STATUS_OK, MS_STATUS_ERROR
		      \- speed :  The current speed.
		        \Returns:
			\*---------------------------------------------------------------------------*/
{
  XDEBUG_DEFINE_FUNC_INFO("SendNfyNetworkListener");
  NFY_MSG   msg;


  msg.tag = E_MS_NFY_NETWORK_CLIENT_LISTENER;
  msg.nfy.nfy_network_client_listener.http_server_connection = connection;
  msg.nfy.nfy_network_client_listener.cookie = cookie;

  FRONTEND_CallNfyFunc(MsAPIFrontEndCallback, NULL, &msg, sizeof(msg));
  return;
}


#ifdef ENABLE_EVOLUTION_TRANSCODING
/* void MS_MOR::SetContentPATandPMT(XCONNECTION xcon,  */
/* 								 MS_PAT_PMT ms_pat_pmt) */
/* { */
/* 	MS_STATUS ms_status = MS_STATUS_OK; */
/*     MS_REQUEST         req; */
/* 	/\*it goes like this, ms_pat_pmt.pmt, ms_pat_pmt.pmt_size, ms_pat_pmt.pat, ms_pat_pmt.pat_size*\/ */
/* 	/\* we have to copy it somewhere before we switch context below *\/ */
/*     memset((void*)&req, 0, sizeof(req)); */
/*     req.tag = E_MS_REQ_TRANSCODING_PAT_PMT; */
/*     req.params.transcoding_pat_pmt.xconnection = xcon; */
/*     req.params.transcoding_pat_pmt.ms_pat_pmt = ms_pat_pmt; */
/* 	EVENTMGR::CallNfyFunc(APIEventMgrCallback, XNULL, &req, sizeof(req));     */

/* } */

/* void MS_MOR::HandleSetContentPATandPMT(XCONNECTION xcon,  */
/* 								 MS_PAT_PMT ms_pat_pmt) */
/* { */
/* 	MS_STATUS ms_status = MS_STATUS_OK; */
/*     ITEM_ACTION_LIST action_list;	 */
/*     ITEM *p_item = ITEM_MGR::GetItemByXcon(p_get_info->xcon); */
/*     ITEM_PARAMS *p_item_params = p_item->params; */
/*     if (p_item != NULL) */
/*     { */
/* 		/\* get the packet size and the encoding from MDI and return */
/* 		   it to the caller *\/ */
/* 		action_list.xcon_type = MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET; */
/* 		action_list.actions_bit_map = (uint32_t)E_ITEM_TRANSCODE_PB_TO_NET_ACT_UPDATE_PAT_PMT; */
/* 		p_item->DoActionList(&action_list, NULL, ItemInfoReady); */
/*     } */
/*     else */
/*     { */
/* 	MS_ASSERT_ZERO("can't find item with that xcon"); */
/* 	XERR_RAISE(ms_status, MS_STATUS_INVALID_ITEM); */
/*     } */
/* XDEBUG_EXIT_POINT: */
/*     if (ms_status != MS_STATUS_OK) */
/*     { */
/* 	MS_ASSERT_ZERO("get info failed"); */
/* 	SendNfyXConInfo(p_get_info->xcon, ms_status, (unsigned char)0); */
/*     } */
/* } */


#endif /* ENABLE_EVOLUTION_TRANSCODING */

#endif /* ENABLE_STREAM_TO_NETWORK */

/* this function is only compiled in debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*---------------------------------------------------------------------------*/
const char* MS_MOR::ItemStateToString(_in_ MS_ITEM_STATE state)
/*!<
  \Description: Returns a string representing the given even type
  \Parameters:
  \- type - the type to convert to string
  \Returns: a string representing the given even type
  \*---------------------------------------------------------------------------*/
{
    switch (state)
    {
	case MS_ITEM_STATE_INVALID:
	    return "MS_ITEM_STATE_INVALID";
	case MS_ITEM_OPENED:
	    return "MS_ITEM_OPENED";	
	case MS_ITEM_PREPARED:
	    return "MS_ITEM_PREPARED";
case MS_ITEM_PREPARED_LEVEL_2:
	    return "MS_ITEM_PREPARED_LEVEL_2";
	case MS_ITEM_RUNNING:
	    return "MS_ITEM_RUNNING";
	case MS_ITEM_STOPPED:
	    return "MS_ITEM_STOPPED";
	case MS_ITEM_CLOSED:
	    return "MS_ITEM_CLOSED";
	case MS_ITEM_FREED:
	    return "MS_ITEM_FREED";
	case MS_ITEM_ERROR:
	    return "MS_ITEM_ERROR";
	case MS_ITEM_UNSOLICITED_ERROR:
	    return "MS_ITEM_UNSOLICITED_ERROR";
	case MS_ITEM_STATE_LAST:
	    return "MS_ITEM_STATE_LAST";
    }
    return "UNKNOWN ITEM STATE";
}

/*---------------------------------------------------------------------------*/
const char* MS_MOR::FileTransferInfoRequestTypeToString(
    _in_ MS_FILE_TRANSFER_INFO_TYPE ft_info_type)
/*!<
  \Description: Returns a string representing the given type
  \Parameters:
  \- type - the type to convert to string
  \Returns: a string representing the given even type
  \*---------------------------------------------------------------------------*/
{
    switch (ft_info_type)
    {
	case MS_FILE_TRANSFER_INFO_TYPE_INVALID:
	    return "MS_FILE_TRANSFER_INFO_TYPE_INVALID";
	case MS_FILE_TRANSFER_INFO_TYPE_REDIRECTED_URL:
	    return "MS_FILE_TRANSFER_INFO_TYPE_REDIRECTED_URL";
	case MS_FILE_TRANSFER_INFO_TYPE_LAST:
	    return "MS_FILE_TRANSFER_INFO_TYPE_LAST";
    }
    return "UNKNOWN FILE TRANSFER INFO TYPE";
}

/**
 * @brief check if a given monitor request parameters are valid
 * @pre
 *
 * @param pMonitorRequest the pointer to monitor request params
 *
 * @return   XTRUE - valid params
 *           XFALSE - wrong params
 * @temporal synchronous, immediate
 * @sa
 */
XBOOL MS_MOR::IsMonitorRequestValid(_in_ MS_MONITOR_REQUEST   *pMonitorRequest)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("IsMonitorRequestValid");
    XBOOL is_valid = XTRUE;

    /* validate that: */

    /*   the request is not null */
    if (pMonitorRequest == NULL)
    {
	is_valid = XFALSE;
    }

    /* the notification according to progress is not 0 bytes */
    if ((is_valid) && (pMonitorRequest->data.notify_bytes_progressed == 0))
    {
	is_valid = XFALSE;
    }

    /* if maxt time defined:
       max_time_between_notifications is not too short (otherwise we'll load the system with too many notifications)
       max_time is not too long (to verify that it is not garbage, timer.c will if timer is too long) */
    if ((is_valid) &&
	pMonitorRequest->is_max_time_defined == XTRUE &&
	(pMonitorRequest->max_time_between_notifications < (MILLISECS_PER_SEC / MAX_NOTIFICATIONS_IN_SECOND) ||
	 (pMonitorRequest->max_time_between_notifications > MS_MAX_NOTIFICATION_TIME_MILLI)))
    {
	is_valid = XFALSE;
    }
    
    /* if min and max defined, max cannot be shorter than min */
    if ((is_valid) &&
	pMonitorRequest->is_max_time_defined == XTRUE &&
	pMonitorRequest->is_min_time_defined == XTRUE &&
	pMonitorRequest->is_max_time_defined < pMonitorRequest->is_min_time_defined)
    {
	is_valid = XFALSE;
    }
  
    return (is_valid);
}

/*---------------------------------------------------------------------------*/
const char* MS_MOR::ClientNfyTypeToString(_in_ MS_NOTIFY_TAG nfy_type)
/*!<
  \Description: Returns a string representing the given even type
  \Parameters:
  \- type - the type to convert to string
  \Returns: a string representing the given even type
  \*---------------------------------------------------------------------------*/
{
    switch(nfy_type)
    {
	case E_MS_NFY_TAG_INVALID:
	    return "E_MS_NFY_TAG_INVALID";
	case E_MS_NFY_STATE:
	    return "E_MS_NFY_STATE";
	case E_MS_NFY_CONFIG_COMPONENT:
	    return "E_MS_NFY_CONFIG_COMPONENT";
	case E_MS_NFY_CONTROL_COMPONENT:
	    return "E_MS_NFY_CONTROL_COMPONENT";
	case E_MS_NFY_SPEED:
	    return "E_MS_NFY_SPEED";
	case E_MS_NFY_POS:
	    return "E_MS_NFY_POS";
	case E_MS_NFY_DUR:
	    return "E_MS_NFY_DUR";
	case E_MS_NFY_BITRATE:
	    return "E_MS_NFY_BITRATE";
	case E_MS_NFY_FRAMES_ADVANCED:
	    return "E_MS_NFY_FRAMES_ADVANCED";
	case E_MS_NFY_INFO:
	    return "E_MS_NFY_INFO";
	case E_MS_NFY_PMT:
	    return "E_MS_NFY_PMT";
	case E_MS_NFY_ECM:
	    return "E_MS_NFY_ECM";
	case E_MS_NFY_EOF:
	    return "E_MS_NFY_EOF";
	case E_MS_NFY_ITEM_EVENT:
	    return "E_MS_NFY_ITEM_EVENT";
	case E_MS_NFY_ITEM_MONITOR:
	    return "E_MS_NFY_ITEM_MONITOR";
	case E_MS_NFY_FILE_TRANSFER_INFO:
	    return "E_MS_NFY_FILE_TRANSFER_INFO";
	case E_MS_NFY_PMT_PROCESSING:
	    return "E_MS_NFY_PMT_PROCESSING";
	case E_MS_NFY_UC_COMPONENTS:
	    return "E_MS_NFY_UC_COMPONENTS";
	case E_MS_NFY_SWITCH_POINT_DEF:
	    return "E_MS_NFY_SWITCH_POINT_DEF";
	case E_MS_NFY_MULTICAST_UPDATED:
	    return "E_MS_NFY_MULTICAST_UPDATED";
	case E_MS_NFY_RECORDING_PMT_BLOB_READY:
	    return "E_MS_NFY_RECORDING_PMT_BLOB_READY";
        case E_MS_NFY_NETWORK_CLIENT_LISTENER:
	    return "E_MS_NFY_NETWORK_CLIENT_LISTENER";      
	case E_MS_NFY_TAG_LAST:
	    return "E_MS_NFY_TAG_LAST";
    }
    return "Unknown nfy type";
}
#endif  /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

#ifdef HIJACK_CONNECTION_FOR_TESTING
void MS_MOR::HijackConnectionIfNeeded(MS_XCON_TYPE *p_xcon_type, 
				      char **p_extra_params)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HijackConnectionIfNeeded");

    static char overriden_extra_params[MAX_EXTENDED_INFO_LENGTH];
    static char address[1024];
    static char port[1024];
    int val_len = 0;
    
    XDEBUG_TRACE1_0("IN");

    MS_TEST_HOOKS_UPDATE_VALUE(E_MS_TEST_HOOKS_VAR_NAME_HIJACK_PLAYBACK_CONNECTION, 
			       &ms_test_should_hijack_playback);
    
    if (ms_test_should_hijack_playback)
    {
	if (*p_xcon_type == MS_XCON_TYPE_LOCAL_PLAYBACK)
	{
	    XDEBUG_TRACE1_0("Hijacking PB");
	    char *p_url;
	        
	    MS_TEST_HOOKS_UPDATE_VALUE(E_MS_TEST_HOOKS_VAR_NAME_XCON_TYPE_TO_HIJACK, 
				       &ms_test_con_type_to_hijack);
	        
	    if ((ms_test_con_type_to_hijack == MS_XCON_TYPE_UDP_CLIENT) ||
		(ms_test_con_type_to_hijack == MS_XCON_TYPE_UDP_TO_DEMUX))
	    {
		*p_xcon_type = (MS_XCON_TYPE)ms_test_con_type_to_hijack;
		
		MS_TEST_HOOKS_UPDATE_VALUE(E_MS_TEST_HOOKS_VAR_NAME_URL,
					   (int*)&p_url); 
		/* "udp://233.10.47.11:8090"; "http://10.45.5.161:80/msl-server"; */

		MS_TEST_HOOKS_UPDATE_VALUE(E_MS_TEST_HOOKS_VAR_NAME_ENABLE_AV,
					   &ms_test_enable_av);
		MS_COMMON::ParseUDPAddressAndPort(p_url, address, port,strlen(p_url));
	        
	    	val_len = strlen(address);

		if ((val_len < IP4_ADDR_LEN) && (val_len > 0))
		{
		sprintf(overriden_extra_params, 
			"udp_bind_address=\"%s\" udp_bind_port=\"%s\" average_bitrate_in_bps=\"%d\"", 
			address,
			port,
			1024*1024);
	    }
	    	else
	    	{
			sprintf(overriden_extra_params, 
			"udp_bind_port=\"%s\" average_bitrate_in_bps=\"%d\"", 
			port,
			1024*1024);
	    	}
	        
	    }
	    else if (ms_test_con_type_to_hijack == MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER)
	    {
		XDEBUG_TRACE1_0("Hijacking PB to mediashare");
		*p_xcon_type = MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER;
		
		MS_TEST_HOOKS_UPDATE_VALUE(E_MS_TEST_HOOKS_VAR_NAME_URL,
					   (int*)&p_url); 
		
		MS_TEST_HOOKS_UPDATE_VALUE(E_MS_TEST_HOOKS_VAR_NAME_ENABLE_AV,
					   &ms_test_enable_av);
		
		sprintf(overriden_extra_params, 
			"src_url=\"%s\"  last_viewed_time_position=\"0\" server_timeout=\"500\"", 
			p_url);
		
	    }
	    else if(ms_test_con_type_to_hijack == MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX)
	    {
		XDEBUG_TRACE1_0("Hijacking PB to DTT");
		*p_xcon_type = MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX;
		MS_TEST_HOOKS_UPDATE_VALUE(E_MS_TEST_HOOKS_VAR_NAME_ENABLE_AV,
					   &ms_test_enable_av);
	    }
	    
	    *p_extra_params=overriden_extra_params;
	}
    }
}

 XBOOL MS_MOR::HijackSetSpeedIfNeeded(_in_ XCONNECTION     xcon,
				     _in_ XLONG          speed)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HijackSetSpeedIfNeeded");
   
    MS_MULTICAST_ACTION   multicast_action = MS_MULTICAST_ACTION_INVALID;
    MS_MULTICAST_ADDR     multicast_addr_array;
    unsigned int          multicast_addr_array_size = 0;
    unsigned short        multicast_port = 0;
    XBOOL                 did_hijack = XFALSE;
    int                   speed_to_hijack = 0;


    /* get the flag value from MS_TEST - detarmine if we need to chack for setSpeed hijack */
    MS_TEST_HOOKS_UPDATE_VALUE(E_MS_TEST_HOOKS_VAR_NAME_HIJACK_SET_SPEED,
                               &ms_test_should_hijack_this_set_speed);
    

    if (ms_test_should_hijack_this_set_speed)
    {
        MS_TEST_HOOKS_UPDATE_VALUE(E_MS_TEST_HOOKS_VAR_NAME_SPEED_TO_HILACK,
				   &speed_to_hijack);

	if(speed_to_hijack == speed)
	{

	    did_hijack = XTRUE;
    
	    /* get value from MS_TEST*/
	    MS_TEST_HOOKS_UPDATE_VALUE(E_MS_TEST_HOOKS_VAR_NAME_MULTICAST_ACTION,
				       (int*)&multicast_action);
    
	    memset(multicast_addr_array.ip_address,0,IP4_ADDR_LEN+1);
	    /* get value from MS_TEST*/
	    MS_TEST_HOOKS_UPDATE_VALUE(E_MS_TEST_HOOKS_VAR_NAME_MULTICAST_ADDRESS_ARRAY,
				       (int*)(multicast_addr_array.ip_address));
    
	    /* get value from MS_TEST*/
	    MS_TEST_HOOKS_UPDATE_VALUE(E_MS_TEST_HOOKS_VAR_NAME_MULTICAST_ADDRESS_ARRAY_SIZE,
				       (int*)&multicast_addr_array_size);

	    /* get value from MS_TEST*/
            MS_TEST_HOOKS_UPDATE_VALUE(E_MS_TEST_HOOKS_VAR_NAME_MULTICAST_PORT,
                                       (int*)&multicast_port);
    
	    /* ADD Multicast Address 1 */
	    MS_UpdateMulticastAddresses (xcon,
					 multicast_action,
					 &multicast_addr_array,
					 multicast_addr_array_size,
					 multicast_port);
	}
    }

    return did_hijack;
}

#endif 
