/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:  Implement common function to all high level APIs
  (Init, term, GetVersion, etc)

\*****************************************************************************/

/* #define XDEBUG_CONFIG_COMPILE_LEVEL 7 */

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h>
#include <stdlib.h>
#include <ctype.h>  /* for isspace() */
#ifdef STBS_PROBLEMS
#include <errno.h>
#include <sys/stat.h>
#endif



/*@note -
  2 notes regarding the include:

  1. the C includes must come first since there are linkage problems if thew cpp comes first
  2. ms_utils.hpp should be under extern "C" so the error defines (such as MS_ASSERT_ZERO)
     that call MS_UTILS_XXXXX() will be able to call the C style functions
*/


/* project include files */

#include "ms_common.hpp"
#if defined (MS_STREAM_EXPORT_FUSION) || defined (MS_STREAM_IMPORT_FUSION)
#include "ms_export_imp.hpp"
#include "net_manager.hpp"
#endif
#ifdef ENABLE_STREAM_TO_NETWORK
#include "net_requests_mgr.hpp" /* for caching horizontal http requests before a media-connection is created for them */
#include "http_net_layer.hpp"
#endif
extern "C"
{
#include "meta_def.h"
#include "meta_rpl.h"
#include "ms_system_defs.h"
#include "ms_types.h"
#include "ms_xdebug.h"
#include "xporting.h"
#include "ms_port.h"
#include "config_mgr.h"
#include "ms_version.h"
#include "frontend_server.h"
#include "thread_pool.h"
#include "thread_params.h"

#ifdef USING_DEVICES
#include "cdi_server.h"
#include "device_resolver.h"
#include "ms_cdi_proxy.h" /* Moved here as we use ONLY PDL on HDI */
#endif /* USING_DEVICES */

#ifdef ENABLE_PVR
#if defined(FUSION_MDI)
#include "range_mgr_server.h"
#include "range.h"
#endif /* FUSIOHN_MDI */
#include "mdi_server.h"
#endif /* ENABLE_PVR */

#if defined ENABLE_DISK  || defined ENABLE_FT
#include "fs_server.h"
#endif /* ENABLE_DISK || ENABLE_FT */

#ifdef ENABLE_FT
#include "ip_defs.h" /* for IP_DEFS_MAX_HTTP_URL_LEN */
#endif /* ENABLE_FT */

#ifdef MS_ENABLE_PLAY_FROM_NON_TS
#include "uc_server.h"
#endif



#include "mdm_device.h"

}
#include "watchdog.hpp"
#ifndef DISABLE_MONITOR /* monitor isn't always needed, it is currently only used in mor */
#include "monitor.hpp"
#endif /* DISABLE_MONITOR */
#include "item.hpp"
#include "initerm.hpp"
#include "hfifo.hpp"
#include "item_mgr.hpp"
#include "filter_chain_factory.hpp"
#include "memory_mgr.hpp"
#include "event_mgr.hpp"
#ifdef ENABLE_DYNAMIC
#include "splicer_mgr.hpp"
#endif
#include "session_mgr.hpp"
#ifdef ENABLE_SMOOTH_STREAMING
#ifdef SYSTEM_TYPE_FUSION
#include "dli_server.hpp"
#endif
#endif
#ifdef MS_ENABLE_HLS_CLEARKEY_DRM
#include "drm_hardening_client.hpp"
#endif
using namespace MSCPP;

/************************************************************************************************/
/*****************************************************************************\
  /Variables
\*****************************************************************************/

void*           	MS_COMMON::InitFuncSyncSem;
MS_STATUS       	MS_COMMON::MSGlobalStat;
ITEM_PARAM_BUF  	MS_COMMON::ItemParamBufArray[MAX_ITEM_NUMBER];
void*           	MS_COMMON::ItemParamSem;
DLNA_CONTENT_FORMAT_BUF MS_COMMON::dlna_content_format_buffer;
char                MS_COMMON::s_version_string[MAX_GIT_VERSION_STRING_LENGTH];

#ifdef ENABLE_STREAM_TO_NETWORK
struct mg_context*     MS_COMMON::g_p_mg_context;
#endif

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_COMMON_FILE_ID, "MS COMMON");
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


/*===========================================================================*/
MS_STATUS MS_COMMON::Init()
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_COMMON::Init");
    int i = 0;

    MS_STATUS ms_status = MS_STATUS_OK;

    /* Init config manager
       Note: the MS_PORT_Init depends on the call to CONFIG_MGR_Init.
       MS_PORT_Init allocates the memory for the threads that MS creates.
       The memory size required is specifed in the config file.

       Therefore, do not change the order of the calls.
     */

    ms_status = CONFIG_MGR_Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /*load max connections*/
    ms_status =  THREAD_PARAMS_Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* init the porting layer */
    ms_status = MS_PORT_Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* Init the watchdog. This must be done before any thread is created */
    ms_status = WATCHDOG::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* init the INITERM module */
    ms_status = INITERM::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);

#ifdef USING_DEVICES
    /* Init proxy  (in Fusion, it holds some internal info..) */
    ms_status = MS_CDI_PROXY_Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);
#endif /* USING_DEVICES */

    /* init MSUTILS - must be after config mgr init, since the
       MSUTILS init uses the config manager.
       Must be before any thread is up, i.e. before
       EVENTMGR_Init, since the threads array for stack check is
       being initialized here. */
    MSUTILS::Init();

    MS_XDEBUG_Init();
    /* Init event manager */
    ms_status = EVENTMGR::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);


    /* initialize global status before executing the rest of the init
       on the event mgr thread */
    MSGlobalStat = MS_STATUS_OK;

    /* Create semapohre for synching threads and blocking user */
    MS_PORT_CreateSemaphore(&InitFuncSyncSem, 0);

    /* Create semaphore for synchronizing access to item param pool */
    MS_PORT_CreateSemaphore(&ItemParamSem, 1); /* created unlocked */


    /* The rest of the init is done on the event manager thread */
    EVENTMGR::CallNfyFunc(EventMgrMsInitCallback, XNULL, XNULL, 0);

    XDEBUG_TRACE3_0("user blocking on semaphore");
    /* block caller until initialization status updated, this semaphore will
       be released in the function EventMgrMsInitCallback() */
    MS_PORT_AcquireSemaphore(InitFuncSyncSem);
    XDEBUG_TRACE3_0("user unblocked");

    memset((void*)ItemParamBufArray, 0, sizeof(ItemParamBufArray));
    for(i=0;i<MAX_ITEM_NUMBER;i++)
    {
        ItemParamBufArray[i].xcon = XCONNECTION_INVALID;
    }

    dlna_content_format_buffer.xcon = XCONNECTION_INVALID;


    /* record global status */
    ms_status = MSGlobalStat;

XDEBUG_EXIT_POINT:
    XDEBUG_TRACE1_1("Init Done. return status = %s",
		    MS_COMMON::StatusToString(ms_status));
    return ms_status;
}

/*===========================================================================*/
MS_STATUS MS_COMMON::Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_COMMON::Term");

    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE1_0("MS Term called");

#ifdef ENABLE_NETWORK_CLIENT
    NET_RX_SRV_Term(); /* terminate net recv server */
#endif /* ENABLE_NETWORK_CLIENT */

#ifdef ENABLE_DYNAMIC
    ms_status = SPLICER_MGR::Term(); /* terminate splicer manager */
    if(ms_status != MS_STATUS_OK)
    {
	XDEBUG_ERR1_0("MS_Term called while SPLICER active");
    }
    MS_XERR_AB(ms_status == MS_STATUS_OK);
#endif /* ENABLE_DYNAMIC */

    ms_status = SESSION_MGR::Term(); /* terminate session manager */
    if(ms_status != MS_STATUS_OK)
    {
	XDEBUG_ERR1_0("MS_Term called whilst active sessions exist");
    }
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    ms_status = ITEM_MGR::Term(); /* terminate item manager */
    if(ms_status != MS_STATUS_OK)
    {
	XDEBUG_ERR1_0("MS_Term called whilst active Items exist");
    }
    MS_XERR_AB(ms_status == MS_STATUS_OK);


#if defined ENABLE_DISK || defined ENABLE_FT
    XDEBUG_TRACE1_0("Term FS_SERVER_Term");
    FS_SERVER_Term();
#endif /* ENABLE_DISK || ENABLE_FT */

#ifdef ENABLE_PVR
#if defined(FUSION_MDI)
    XDEBUG_TRACE1_0("Term RANGE_Term");
    RANGE_Term();
    RANGE_MGR_SERVER_Term();
#endif /* FUSION_MDI*/
   XDEBUG_TRACE1_0("Term MDI_SERVER_Term");
    MDI_SERVER_Term();
#endif /* ENABLE_PVR */

    XDEBUG_TRACE1_0("Term FRONTEND_SERVER_Term");
    FRONTEND_SERVER_Term();

    XDEBUG_TRACE1_0("Term CHAINFCTRY_Term");
    CHAINFCTRY::Term();

#ifdef MS_ENABLE_PLAY_FROM_NON_TS
    XDEBUG_TRACE1_0("Term UCSRV_Term");
    UCSRV_Term();
#endif /* MS_ENABLE_PLAY_FROM_NON_TS */

#if defined (MS_ENABLE_DRM_WITH_CRYPTO_DMA) || defined (DRM_MS_PLAYREADY)
    DRM_VGC_CLIENT::Term();
#endif /* MS_ENABLE_DRM_WITH_CRYPTO_DMA || DRM_MS_PLAYREADY */

#ifdef MS_ENABLE_HLS_CLEARKEY_DRM
    DRM_HARDENING_CLIENT::Term();
#endif

#ifdef USING_DEVICES
	XDEBUG_TRACE1_0("Term CDISERVER_Term");
    CDISERVER_Term();

	XDEBUG_TRACE1_0("Term DEVRESOLVER_Term");
    DEVRESOLVER_Term();

	XDEBUG_TRACE1_0("Term MS_CDI_PROXY_Term");
    MS_CDI_PROXY_Term();
#endif /* USING_DEVICES */

#ifdef ENABLE_THREAD_POOL
    /* calling the init of the thread pool */
    XDEBUG_TRACE1_0("Term THREAD_POOL_Term");
    THREAD_POOL_Term();
#endif  /* ENABLE_THREAD_POOL */

#ifdef ENABLE_NETWORK_SERVER
    XDEBUG_TRACE1_0("NET_SEND_SERVER_Term");
    NET_SEND_SERVER_Term();
    MS_XERR_AB(ms_status == MS_STATUS_OK);
#endif /* ENABLE_NETWORK_SERVER */

 XDEBUG_TRACE1_0("Term EVENTMGR_Term");
    /* terminate event manager */
 EVENTMGR::Term();

    /* @note KTAL: don't terminate CONFIG_MGR.
       config manager is being terminated right after init */

    /*
       use the INITERM module to verify complete MS termination;
       currently the INITERM semaphore is used ALSO to verify that
       all MS threads terminates before MS can call EVENTMGR_Term()
       and MEMORY_MGR_Term(), because some of the MS threads need their
       services (free pointers and unregister) before we can terminate
       them also.
       TODO: move this termination prioritized-order to a termination
       graph in the new job engine.
    */
 	XDEBUG_TRACE1_0("Term INITERM_Term");
	INITERM::Term();

    /* Join all joinable threads, in order to free the memory that
       they were using */
 	XDEBUG_TRACE1_0("Term MS_PORT_JoinThreads");
    MS_PORT_JoinThreads();

    /* Term the watchdog. This must be after all threads are terminated */
 	XDEBUG_TRACE1_0("Term WATCHDOG_Term");
	WATCHDOG::Term();

    /* terminate MEMORY_MGR */
 	XDEBUG_TRACE1_0("Term MEMORY_MGR_Term");
	MEMORY_MGR::Term();

    /* terminate the porting layer */
 	XDEBUG_TRACE1_0("Term MS_PORT_Term");
    MS_PORT_Term();

    XDEBUG_TRACE1_0("Destroy semaphore ItemParamSem");
    MS_PORT_DestroySemaphore(ItemParamSem);
    ItemParamSem = XNULL;


    XDEBUG_TRACE1_0("MS Termination Done");

XDEBUG_EXIT_POINT:
    XDEBUG_TRACE1_1("Term Done. return status = %s",
		    MS_COMMON::StatusToString(ms_status));
    return ms_status;
}


/*===========================================================================*/
MS_STATUS MS_COMMON::AllocItemParamBuf(
    _in_     XCONNECTION    xcon,
    _out_    char         **pp_src_fname,
    _out_    char      	  **pp_dest_fname,
    _out_    char         **pp_url,
    _in_     XBOOL          do_alloc_dlna_content_format,
    _out_    char         **pp_dlna_content_format)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_COMMON::AllocItemParamBuf");

    MS_STATUS	ms_status = MS_STATUS_OK;
    int         i;
    int	        empty_slot=-1;


    /* make sure only one caller enters alloc/free at a time */
    MS_PORT_AcquireSemaphore(ItemParamSem);

    /*
      Search for
      1. Given connection in the array
      2. First empty entry in the array
    */
    for(i=0; i<MAX_ITEM_NUMBER; i++)
    {
        if(ItemParamBufArray[i].xcon == xcon)
        {
            /*
              If the buffer have been requested twice, raised an assert in debug
              but in release mode, return the same buffer.
            */
            empty_slot = i;

            XDEBUG_WARN1_2("xcon=%lu, offset=%d", xcon, empty_slot);
            /*
            Dont assert in this case, since in MOR we are allocating the buffer, in prepareItem
            before we are parsing the extended info.
            MS_ASSERT_ZERO("Same connection requests its item param buf twice");
            */
            break;
        }
        else if((empty_slot == -1)&&
                (ItemParamBufArray[i].xcon == XCONNECTION_INVALID))
        {
            /*
              Set empty_slot if it still uninitialized
            */
            empty_slot = i;
            XDEBUG_TRACE1_1("First empty have been found, offset=%d", empty_slot);
        }
        else
        {
            /*
              This scope have been added in order to eliminate MISRA warning
            */
            continue;
        }
    }

    if(empty_slot == -1)
    {
		/*
          In case all buffers is in used, we have reached system limitaion
        */
        MS_ASSERT_ZERO("No available entries in ItemParamBufArray,"
                       " seems we have reached system limitaion");
        ms_status = MS_STATUS_NO_MEMORY;
    }
    else
    {
        ItemParamBufArray[empty_slot].xcon = xcon;
        *pp_src_fname = (char*)ItemParamBufArray[empty_slot].src_fname;
        *pp_dest_fname = (char*)ItemParamBufArray[empty_slot].dest_fname;
#ifdef ENABLE_FT
        *pp_url = ItemParamBufArray[empty_slot].url;
#endif
        XDEBUG_TRACE1_2("offset=%d have been allocated for con=%lu", empty_slot, xcon);

	if (do_alloc_dlna_content_format == XTRUE)
	{
	    MS_ASSERT(dlna_content_format_buffer.xcon == XCONNECTION_INVALID);
	    *pp_dlna_content_format = dlna_content_format_buffer.buf;
	    dlna_content_format_buffer.xcon = xcon;
	}
	}

    /* Allow another alloc/free request */
    MS_PORT_ReleaseSemaphore(ItemParamSem);

    return ms_status;
}


/*===========================================================================*/
MS_STATUS MS_COMMON::FreeItemParamBuf(_in_ XCONNECTION	 xcon)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_COMMON::FreeItemParamBuf");

    MS_STATUS   ms_status = MS_STATUS_OK;
    XBOOL       item_found = XFALSE;
    int         i;


    /* make sure only one caller enters alloc/free at a time */
    MS_PORT_AcquireSemaphore(ItemParamSem);

    /*
      Search for the given connection in order to free its item param buf
    */
    for(i=0; i<MAX_ITEM_NUMBER; i++)
    {
        if(ItemParamBufArray[i].xcon == xcon)
        {
            /*
              Appropriate item param buf have been found, free it
            */
            item_found = XTRUE;
            XDEBUG_TRACE1_2("con=%lu have been found at offset=%d. resset and free it", xcon, i);
            memset((void*)&ItemParamBufArray[i], 0, sizeof(ITEM_PARAM_BUF));
            ItemParamBufArray[i].xcon = XCONNECTION_INVALID;
            break;
        }
    }

    if(item_found == XFALSE)
    {
        /*
          xcon haven't found in the array
        */
        XDEBUG_ERR1_1("xcon=%lu havn't found in array", xcon);
    }

    if (dlna_content_format_buffer.xcon == xcon)
    {
	dlna_content_format_buffer.xcon = XCONNECTION_INVALID;
    }

    /* Allow another alloc/free request */
    MS_PORT_ReleaseSemaphore(ItemParamSem);

    return ms_status;
}

#ifdef ENABLE_PVR
/*===========================================================================*/
MS_STATUS MS_COMMON::ConvertMdiStatus(_in_ MS_META_STATUS ms_meta_status)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_COMMON::ConvertMdiStatus");

    MS_ASSERT(ms_meta_status < MS_META_STATUS_LAST);

    switch(ms_meta_status)
    {
	case MS_META_SUCCESS:
	    return MS_STATUS_OK;

	case MS_META_FAILURE:
	case MS_META_FAIL_INDEX_ENTRY_NOT_FOUND:
	    return MS_STATUS_MDI_ERROR;

	case MS_META_WARN_BEFORE_BEGIN:
	case MS_META_WARN_AFTER_END:
	    /* should not happen, as these warnings should be
	       handled internally by MS */
	    MS_ASSERT_ZERO("metadata warning codes should "
			   "not be converted to MS error");
	    return MS_STATUS_OK;

	case MS_META_FAIL_DISK_READ:
	    return MS_STATUS_FILE_READ_ERROR;
	case MS_META_FAIL_DISK_WRITE:
	    return MS_STATUS_FILE_WRITE_ERROR;
	case MS_META_FAIL_DISK_OUT_OF_SPACE:
	    return MS_STATUS_NO_SPACE_ON_DISK;
	case MS_META_RASP_OVERFLOW:
	    return MS_STATUS_RASP_OVERFLOW;
        case MS_META_FAIL_IP_ACCESS_DENIED:
	    return MS_STATUS_NETWORK_IP_ERR_ACCESS_FORBIDDEN;
        case MS_META_FAIL_IP_MAX_SESSION_REACHED:
	    return MS_STATUS_NETWORK_IP_ERR_MAX_SESSION_REACHED;
        case MS_META_FAIL_IP_SERVER_ERROR:
	    return MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR;
        case MS_META_FAIL_IP_NETWORK_DOWN:
	    return MS_STATUS_NETWORK_IP_ERR_IP_NETWORK_DOWN;
        case MS_META_FAIL_IP_REQUEST_TIMEOUT:
	    return MS_STATUS_NETWORK_TIMED_OUT;
        case MS_META_FAIL_IP_CONNECTION_ERROR:
	    return MS_STATUS_NETWORK_IP_ERR_CONNECTION_ERROR;


	case MS_META_STATUS_LAST:
	    return MS_STATUS_MDI_ERROR;
    }

    return MS_STATUS_MDI_ERROR;
}
#endif /* ENABLE_PVR */

/*===========================================================================*/
MS_STATUS MS_COMMON::GetDestAllocatedBuf(
	_in_     XCONNECTION    xcon,
    _out_    char         **pp_dest_fname)
{
	XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_COMMON::GetDestAllocatedBuf");

	MS_STATUS   ms_status = MS_STATUS_OK;
    XBOOL       item_found = XFALSE;
    int         i;

	/* ASK - do we need it? */
    MS_PORT_AcquireSemaphore(ItemParamSem);

    /* Search for given connection in the array */
    for(i=0; i<MAX_ITEM_NUMBER; i++)
    {
        if(ItemParamBufArray[i].xcon == xcon)
        {
			item_found = XTRUE;
            break;
        }

    }

	/* xcon found */
    if(item_found == XTRUE)
    {
		*pp_dest_fname = (char*)ItemParamBufArray[i].dest_fname;
    }
    else
    {
		MS_ASSERT_ZERO("The given xcon was not found in ItemParamBufArray");
        ms_status = MS_STATUS_ERROR;
	}

    /* Allow another alloc/free/get request */
    MS_PORT_ReleaseSemaphore(ItemParamSem);

    return ms_status;

}

#ifdef ENABLE_UDP_CLIENT
/*===========================================================================*/
MS_STATUS MS_COMMON::GetMulticastReqAllocatedBuf(
    _in_     XCONNECTION            xcon,
    _out_    MS_MULTICAST_REQUEST  **pp_multicast_req)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_COMMON_GetMulticastReqAllocatedBuf");

    MS_STATUS   ms_status = MS_STATUS_OK;
    XBOOL       item_found = XFALSE;
    int         i;

	/* ASK - do we need it? */
    MS_PORT_AcquireSemaphore(ItemParamSem);

    /* Search for given connection in the array */
    for(i=0; i<MAX_ITEM_NUMBER; i++)
    {
        if(ItemParamBufArray[i].xcon == xcon)
        {
	    item_found = XTRUE;
            break;
        }

    }

	/* xcon found */
    if(item_found == XTRUE)
    {
	*pp_multicast_req = &(ItemParamBufArray[i].multicast_request);
    }
    else
    {
	MS_ASSERT_ZERO("The given xcon was not found in ItemParamBufArray");
        ms_status = MS_STATUS_ERROR;
    }

    /* Allow another alloc/free/get request */
    MS_PORT_ReleaseSemaphore(ItemParamSem);

    return ms_status;

}
#endif

/*===========================================================================*/
void MS_COMMON::ParseMulticasetandSourceUDPAddressesAndPorts(char *p_url,
							     char* p_multicast_address,
							     char* p_multicast_port,
							     char* p_source_address,
							     char* p_source_port)
{
    /* parse and adress of the form multicast://239.250.250.250:9000&source=10.201.135.243:9000   */
    static const char* 	source_prefix	      = "&source=";
    char*       	p_first_address       = p_url;
    int 		first_address_length  = 0;
    int 		second_address_length = 0;
    char* 		p_second_address      = strstr(p_url,source_prefix);

    if(p_second_address != NULL)
    {
	first_address_length = p_second_address - p_first_address;
	/* need to add the prefix length as it is not a part of the ip  */
	second_address_length = strlen(p_url) - first_address_length;
	/* parse source */
	ParseUDPAddressAndPort(p_second_address,
			       p_source_address,
			       p_source_port,
			       second_address_length);
    }
    else /*only one address  */
    {
	first_address_length = strlen(p_first_address);

    }
    /* parse mcast address  */
    ParseUDPAddressAndPort(p_first_address,
			   p_multicast_address,
			   p_multicast_port,
			   first_address_length);

}

/*===========================================================================*/
XBOOL MS_COMMON::ParseUDPAddressAndPort(const char *p_url,
					char* p_address,
					char* p_port,
					int   url_length)
{
    XBOOL address_part = XTRUE;
    int address_index = 0;
    int port_index = 0;
    static const char *multicast_prefix_str = "multicast://";
    static const char *udp_prefix_str = "udp://";
    static const char *source_prefix_str = "&source=";
    const char *p_used_prefix_str = NULL;
    int i;

    if (strncmp(p_url, multicast_prefix_str, strlen(multicast_prefix_str)) == 0)
    {
	p_used_prefix_str = multicast_prefix_str;
    }
    else if (strncmp(p_url, udp_prefix_str, strlen(udp_prefix_str)) == 0)
    {
	p_used_prefix_str = udp_prefix_str;
    }
    else if(strncmp(p_url, source_prefix_str, strlen(source_prefix_str)) == 0)
    {
	p_used_prefix_str = source_prefix_str;
    }
    else
    {
	return XFALSE;
    }

    for (i=strlen(p_used_prefix_str) ; i<url_length ; ++i)
    {
	if (p_url[i] == ':')
	{
	    address_part = XFALSE;
	}
	else if (address_part)
	{
	    p_address[address_index++] = p_url[i];
	}
	else
	{
	    p_port[port_index++] = p_url[i];
	}
    }
    p_address[address_index] = '\0';
    p_port[port_index] = '\0';
    return XTRUE;
}

/*===========================================================================*/
char *MS_COMMON::GetVersionString(void)
{
    snprintf(s_version_string, MAX_GIT_VERSION_STRING_LENGTH, "git commit: %s", MS_GIT_COMMIT_HASH_STR);
    s_version_string[MAX_GIT_VERSION_STRING_LENGTH-1] = '\0';
    return s_version_string;
}

/*===========================================================================*/
int MS_COMMON::GetMaxSourceLength(void)
{
    return MS_MAX_SOURCE_SIZE;
}


/*===========================================================================*/
const char *MS_COMMON::GetProfileString(void)
{
    const char *profile = ""
#ifdef ENABLE_NETWORK_CLIENT
	" network-client "
#endif
#ifdef ENABLE_NETWORK_SERVER
	" network-server "
#endif
#ifdef ENABLE_STREAM_TO_NETWORK
	" streaming-server "
#endif
#ifdef ENABLE_UDP_CLIENT
	" udp-client "
#endif
#ifdef ENABLE_IPTV_LIVE
        " iptv-live "
#endif
#ifdef ENABLE_STREAM_FROM_NETWORK
	" streaming-client "
#endif
#ifdef ENABLE_PVR
	" pvr "
#endif
	;
	return profile;
}

/*===========================================================================*/
const char *MS_COMMON::StatusToString(_in_ MS_STATUS ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_COMMON::StatusToString");

    switch (ms_status)
    {
	case MS_STATUS_OK:
	    return "MS_STATUS_OK";
	case MS_STATUS_NOT_ALLOWED:
	    return "MS_STATUS_NOT_ALLOWED";
	case MS_STATUS_OS_ERROR:
	    return "MS_STATUS_OS_ERROR";
	case MS_STATUS_UNSUPPORTED_SPEED:
	    return "MS_STATUS_UNSUPPORTED_SPEED";
	case MS_STATUS_POSITION_OUT_OF_BOUNDS:
	    return "MS_STATUS_POSITION_OUT_OF_BOUNDS";
	case MS_STATUS_SET_SPEED_POSITION_ERROR:
	    return "MS_STATUS_SET_SPEED_POSITION_ERROR";
	case MS_STATUS_TRICK_MODE_ERROR:
	    return "MS_STATUS_TRICK_MODE_ERROR";
	case MS_STATUS_DECODERS_ERROR:
	    return "MS_STATUS_DECODERS_ERROR";
	case MS_STATUS_ES_FILTER_ERROR:
	    return "MS_STATUS_ES_FILTER_ERROR";
	case MS_STATUS_DEMUX_INPUT_ERROR:
	    return "MS_STATUS_DEMUX_INPUT_ERROR";
	case MS_STATUS_OUTPUT_BUFFER_ERROR:
	    return "MS_STATUS_OUTPUT_BUFFER_ERROR";
	case MS_STATUS_MUX_ERROR:
	    return "MS_STATUS_MUX_ERROR";
	case MS_STATUS_DEMUX_OUTPUT_OVERFLOW:
	    return "MS_STATUS_DEMUX_OUTPUT_OVERFLOW";
	case MS_STATUS_DEMUX_OUTPUT_ERROR:
		return "MS_STATUS_DEMUX_OUTPUT_ERROR";
	case MS_STATUS_FILE_ERROR:
	    return "MS_STATUS_FILE_ERROR";
	case MS_STATUS_FILE_READ_ERROR:
	    return "MS_STATUS_FILE_READ_ERROR";
	case MS_STATUS_FILE_WRITE_ERROR:
	    return "MS_STATUS_FILE_WRITE_ERROR";
	case MS_STATUS_NO_SPACE_ON_DISK:
	    return "MS_STATUS_NO_SPACE_ON_DISK";
	case MS_STATUS_BUFFER_ERROR:
	    return "MS_STATUS_BUFFER_ERROR";
	case MS_STATUS_NETWORK_ERROR:
	    return "MS_STATUS_NETWORK_ERROR";
	case MS_STATUS_NETWORK_TIMED_OUT:
	    return "MS_STATUS_NETWORK_TIMED_OUT";
	case MS_STATUS_NETWORK_RESET:
	    return "MS_STATUS_NETWORK_RESET";
	case MS_STATUS_NETWORK_IP_IMPORT_BAD_FILE:
	    return "MS_STATUS_NETWORK_IP_IMPORT_BAD_FILE";
	case MS_STATUS_NETWORK_IP_USER_ABORT:
	    return "MS_STATUS_NETWORK_IP_USER_ABORT";
	case MS_STATUS_NETWORK_IP_ERR_ACCESS_FORBIDDEN:
	    return "MS_STATUS_NETWORK_IP_ERR_ACCESS_FORBIDDEN";
	case MS_STATUS_NETWORK_IP_ERR_BAD_REQUEST:
	    return "MS_STATUS_NETWORK_IP_ERR_BAD_REQUEST";
	case MS_STATUS_NETWORK_IP_ERR_NAME_LOOKUP_FAILED:
	    return "MS_STATUS_NETWORK_IP_ERR_NAME_LOOKUP_FAILED";
	case MS_STATUS_NETWORK_IP_ERR_NO_DATA:
	    return "MS_STATUS_NETWORK_IP_ERR_NO_DATA";
	case MS_STATUS_NETWORK_IP_ERR_PROTO_ERROR:
	    return "MS_STATUS_NETWORK_IP_ERR_PROTO_ERROR";
	case MS_STATUS_NETWORK_IP_ERR_CONNECTION_ERROR:
	    return "MS_STATUS_NETWORK_IP_ERR_CONNECTION_ERROR";
	case MS_STATUS_NETWORK_IP_ERR_TCP_ERROR:
	    return "MS_STATUS_NETWORK_IP_ERR_TCP_ERROR";
	case MS_STATUS_NETWORK_IP_ERR_CONTENT_GONE:
	    return "MS_STATUS_NETWORK_IP_ERR_CONTENT_GONE";
	case MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND:
	    return "MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND";
	case MS_STATUS_NETWORK_IP_ERR_INVALID_URL:
	    return "MS_STATUS_NETWORK_IP_ERR_INVALID_URL";
	case MS_STATUS_NETWORK_IP_ERR_OBJECT_REDIRECTED:
	    return "MS_STATUS_NETWORK_IP_ERR_OBJECT_REDIRECTED";
	case MS_STATUS_NETWORK_IP_ERR_INTERNAL:
	    return "MS_STATUS_NETWORK_IP_ERR_INTERNAL";
	case MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR:
	    return "MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR";
	case MS_STATUS_NETWORK_IP_ERR_UNSPECIFIED:
	    return "MS_STATUS_NETWORK_IP_ERR_UNSPECIFIED";
	case MS_STATUS_NETWORK_IP_ERR_IP_NETWORK_DOWN:
	    return "MS_STATUS_NETWORK_IP_ERR_IP_NETWORK_DOWN";
	case MS_STATUS_NETWORK_IP_ERR_CONNECTION_REFUSED:
	    return "MS_STATUS_NETWORK_IP_ERR_CONNECTION_REFUSED";
	case MS_STATUS_NETWORK_IP_ERR_REQUEST_OUT_OF_RANGE:
	    return "MS_STATUS_NETWORK_IP_ERR_REQUEST_OUT_OF_RANGE";
	case MS_STATUS_NETWORK_IP_ERR_PAYMENT_REQUIRED:
	    return "MS_STATUS_NETWORK_IP_ERR_PAYMENT_REQUIRED";
	case MS_STATUS_NETWORK_IP_ERR_CONTENT_EXPORT_RESTRICTED:
	    return "MS_STATUS_NETWORK_IP_ERR_CONTENT_EXPORT_RESTRICTED";
	case MS_STATUS_NETWORK_IP_ERR_RESOURCE_CONFLICT:
	    return "MS_STATUS_NETWORK_IP_ERR_RESOURCE_CONFLICT";
	case MS_STATUS_NETWORK_IP_ERR_PROXIMITY_CHECK_FAILED:
	    return "MS_STATUS_NETWORK_IP_ERR_PROXIMITY_CHECK_FAILED";
	case MS_STATUS_NETWORK_IP_ERR_AUTHENTICATION_FAILED:
	    return "MS_STATUS_NETWORK_IP_ERR_AUTHENTICATION_FAILED";
	case MS_STATUS_NETWORK_IP_ERR_SERVER_ENTITLEMENT_FAILED:
	    return "MS_STATUS_NETWORK_IP_ERR_SERVER_ENTITLEMENT_FAILED";
	case MS_STATUS_NETWORK_IP_ERR_CONTENT_EXPORT_DISABLED:
	    return "MS_STATUS_NETWORK_IP_ERR_CONTENT_EXPORT_DISABLED";
	case MS_STATUS_NETWORK_IP_ERR_METHOD_NOT_ALLOWED:
	    return "MS_STATUS_NETWORK_IP_ERR_METHOD_NOT_ALLOWED";
	case MS_STATUS_NETWORK_IP_ERR_NOT_ACCEPTABLE:
	    return "MS_STATUS_NETWORK_IP_ERR_NOT_ACCEPTABLE";
	case MS_STATUS_NETWORK_IP_ERR_PROXY_AUTHENTICATION_REQUIRED:
	    return "MS_STATUS_NETWORK_IP_ERR_PROXY_AUTHENTICATION_REQUIRED";
	case MS_STATUS_NETWORK_IP_ERR_REQUEST_TIMEOUT:
	    return "MS_STATUS_NETWORK_IP_ERR_REQUEST_TIMEOUT";
	case MS_STATUS_NETWORK_IP_ERR_CONFLICT:
	    return "MS_STATUS_NETWORK_IP_ERR_CONFLICT";
	case MS_STATUS_NETWORK_IP_ERR_GONE:
	    return "MS_STATUS_NETWORK_IP_ERR_GONE";
	case MS_STATUS_NETWORK_IP_ERR_LENGTH_REQUIRED:
	    return "MS_STATUS_NETWORK_IP_ERR_LENGTH_REQUIRED";
	case MS_STATUS_NETWORK_IP_ERR_PRECONDITION_FAILED:
	    return "MS_STATUS_NETWORK_IP_ERR_PRECONDITION_FAILED";
	case MS_STATUS_NETWORK_IP_ERR_REQUEST_ENTITY_TOO_LARGE:
	    return "MS_STATUS_NETWORK_IP_ERR_REQUEST_ENTITY_TOO_LARGE";
	case MS_STATUS_NETWORK_IP_ERR_REQUEST_URI_TOO_LONG:
	    return "MS_STATUS_NETWORK_IP_ERR_REQUEST_URI_TOO_LONG";
	case MS_STATUS_NETWORK_IP_ERR_UNSUPPORTED_MEDIA_TYPE:
	    return "MS_STATUS_NETWORK_IP_ERR_UNSUPPORTED_MEDIA_TYPE";
	case MS_STATUS_NETWORK_IP_ERR_REQUESTED_RANGE_NOT_SATISFIABLE:
	    return "MS_STATUS_NETWORK_IP_ERR_REQUESTED_RANGE_NOT_SATISFIABLE";
	case MS_STATUS_NETWORK_IP_ERR_EXPECTATION_FAILED:
	    return "MS_STATUS_NETWORK_IP_ERR_EXPECTATION_FAILED";
	case MS_STATUS_NETWORK_IP_ERR_NOT_IMPLEMENTED:
	    return "MS_STATUS_NETWORK_IP_ERR_NOT_IMPLEMENTED";
	case MS_STATUS_NETWORK_IP_ERR_BAD_GATEWAY:
	    return "MS_STATUS_NETWORK_IP_ERR_BAD_GATEWAY";
	case MS_STATUS_NETWORK_IP_ERR_SERVICE_UNAVAILABLE:
	    return "MS_STATUS_NETWORK_IP_ERR_SERVICE_UNAVAILABLE";
	case MS_STATUS_NETWORK_IP_ERR_GATEWAY_TIMEOUT:
	    return "MS_STATUS_NETWORK_IP_ERR_GATEWAY_TIMEOUT";
	case MS_STATUS_NETWORK_IP_ERR_VERSION_NOT_SUPPORTED:
	    return "MS_STATUS_NETWORK_IP_ERR_VERSION_NOT_SUPPORTED";
	case MS_STATUS_NETWORK_IP_ERR_CA_BAD_CARD:
	    return "MS_STATUS_NETWORK_IP_ERR_CA_BAD_CARD";
	case MS_STATUS_NETWORK_IP_ERR_CA_CONTENT_ERROR:
	    return "MS_STATUS_NETWORK_IP_ERR_CA_CONTENT_ERROR";
	case MS_STATUS_NETWORK_IP_ERR_CA_CONTENT_NOT_FOUND:
	    return "MS_STATUS_NETWORK_IP_ERR_CA_CONTENT_NOT_FOUND";
	case MS_STATUS_NETWORK_IP_ERR_CA_INTERNAL:
	    return "MS_STATUS_NETWORK_IP_ERR_CA_INTERNAL";
	case MS_STATUS_NETWORK_IP_ERR_UNAUTHORIZED:
	    return "MS_STATUS_NETWORK_IP_ERR_UNAUTHORIZED";
	case MS_STATUS_NETWORK_PARTIAL:
	    return "MS_STATUS_NETWORK_PARTIAL";
	case  MS_STATUS_ABR_POINTER_FILE_SERVICE_NOT_AVAILBLE:
	    return "MS_STATUS_ABR_POINTER_FILE_SERVICE_NOT_AVAILBLE";
	case MS_STATUS_RESOLVE_DEVICE_ERROR:
	    return "MS_STATUS_RESOLVE_DEVICE_ERROR";
	case MS_STATUS_MDI_ERROR:
	    return "MS_STATUS_MDI_ERROR";
	case MS_STATUS_CA_RANGE_ERROR:
	    return "MS_STATUS_CA_RANGE_ERROR";
	case MS_STATUS_ERROR:
	    return "MS_STATUS_ERROR";
	case MS_STATUS_INVALID_ITEM:
	    return "MS_STATUS_INVALID_ITEM";
	case MS_STATUS_NO_MEMORY:
	    return "MS_STATUS_NO_MEMORY";
	case MS_STATUS_NO_PECM:
	    return "MS_STATUS_NO_PECM";
	case MS_STATUS_NOT_IMPLEMENTED:
	    return "MS_STATUS_NOT_IMPLEMENTED";
	case MS_STATUS_FATAL_ERROR:
	    return "MS_STATUS_FATAL_ERROR";
	case MS_STATUS_PACKET_2_TIME_CONVERSION_ERROR:
	    return "MS_STATUS_PACKET_2_TIME_CONVERSION_ERROR";
	case MS_STATUS_REMUX_RESET:
	    return "MS_STATUS_REMUX_RESET";
	case MS_STATUS_GPDMA_ERROR:
	    return "MS_STATUS_GPDMA_ERROR";
	case MS_STATUS_CMD_ERROR:
	    return "MS_STATUS_CMD_ERROR";
	case MS_STATUS_ABR_META_DATA_IS_NOT_AVAILABLE:
	    return "MS_STATUS_ABR_META_DATA_IS_NOT_AVAILABLE";
	case MS_STATUS_ABR_PMT_IS_NOT_AVAILABLE:
	    return "MS_STATUS_ABR_PMT_IS_NOT_AVAILABLE";
	case MS_STATUS_ABR_AVAILABLE_BITRATE_NOT_SUPPORTED:
	    return "MS_STATUS_ABR_AVAILABLE_BITRATE_NOT_SUPPORTED";
	case MS_STATUS_OUT_PTS_TIMEOUT:
	    return "MS_STATUS_OUT_PTS_TIMEOUT";
	case MS_STATUS_IN_PTS_TIMEOUT:
	    return "MS_STATUS_IN_PTS_TIMEOUT";
	case MS_STATUS_AVCU_IO_ERROR:
	    return "MS_STATUS_AVCU_IO_ERROR";
	case MS_STATUS_CLIENT_NFY_NOT_REQUIRED:
	    return "MS_STATUS_CLIENT_NFY_NOT_REQUIRED";
	case MS_STATUS_OPERATION_CANCELED:
	    return "MS_STATUS_OPERATION_CANCELED";
	case MS_STATUS_NETWORK_SOCKET_ERROR:
	    return "MS_STATUS_NETWORK_SOCKET_ERROR";
	case MS_STATUS_NETWORK_STREAMING_TIMEOUT:
	    return "MS_STATUS_NETWORK_STREAMING_TIMEOUT";
	case MS_STATUS_NETWORK_STREAMING_ERROR:
	    return "MS_STATUS_NETWORK_STREAMING_ERROR";
	case MS_STATUS_NETWORK_IP_ERR_MAX_SESSION_REACHED:
	    return "MS_STATUS_NETWORK_IP_ERR_MAX_SESSION_REACHED";
	case MS_STATUS_DEVICE_IN_USE:
	    return "MS_STATUS_DEVICE_IN_USE";
	case MS_STATUS_NOT_RUNNING:
	    return "MS_STATUS_NOT_RUNNING";
	case MS_STATUS_RASP_OVERFLOW:
	    return "MS_STATUS_RASP_OVERFLOW";
	case MS_STATUS_NETWORK_CONNECTION_LOST:
	    return "MS_STATUS_NETWORK_CONNECTION_LOST";
	case MS_STATUS_NETWORK_IPTV_SOCKET_ERROR:
	    return "MS_STATUS_NETWORK_IPTV_SOCKET_ERROR";
	case MS_STATUS_NETWORK_IPTV_STREAMING_ERROR:
	    return "MS_STATUS_NETWORK_IPTV_STREAMING_ERROR";
	case MS_STATUS_NO_VALID_AUDIO:
	    return "MS_STATUS_NO_VALID_AUDIO";
	case MS_STATUS_STREAM_BUFFER_THRESHOLD_CROSSED:
		return "MS_STATUS_STREAM_BUFFER_THRESHOLD_CROSSED";
	case MS_STATUS_DEMUX_REMUX_ERROR:
		return "MS_STATUS_DEMUX_REMUX_ERROR";
	case MS_STATUS_DRM_AUTH_ERROR:
	    return "MS_STATUS_DRM_AUTH_ERROR";
	case MS_STATUS_DRM_HW_ERROR:
	    return "MS_STATUS_DRM_HW_ERROR";
	case MS_STATUS_SMART_CARD_REMOVED:
		return "MS_STATUS_SMART_CARD_REMOVED";
	case MS_STATUS_FEATURE_DISABLED:
		return "MS_STATUS_FEATURE_DISABLED";
	case MS_STATUS_HDD_FORMAT_STARTED:
		return "MS_STATUS_HDD_FORMAT_STARTED";
	case MS_STATUS_THERMAL_SHUTDOWN_STARTED:
		return "MS_STATUS_THERMAL_SHUTDOWN_STARTED";
	case MS_STATUS_SW_UPDATE_STARTED:
		return "MS_STATUS_SW_UPDATE_STARTED";
    case MS_STATUS_MAX_REQUEST_LIMIT_EXCEEDED_ERROR:
        return "MS_STATUS_MAX_REQUEST_LIMIT_EXCEEDED_ERROR";
    case MS_STATUS_SERVICE_UNAUTHORISED:
        return "MS_STATUS_SERVICE_UNAUTHORISED";
    case MS_STATUS_AVCU_INDEX_RETRIEVAL_ERROR:
        return "MS_STATUS_AVCU_INDEX_RETRIEVAL_ERROR";
    case MS_STATUS_AVCU_UNSUPPORTED_MEDIA_KEYSYSTEM:
        return "MS_STATUS_AVCU_UNSUPPORTED_MEDIA_KEYSYSTEM";
    case MS_STATUS_AVCU_API_FAILURE_FOR_CREATE_DECRYPTER_INSTANCE:
        return "MS_STATUS_AVCU_API_FAILURE_FOR_CREATE_DECRYPTER_INSTANCE";
    case MS_STATUS_USB_CAM_DEMUX_OUTPUT_OVERFLOW:
        return "MS_STATUS_USB_CAM_DEMUX_OUTPUT_OVERFLOW";
    case MS_STATUS_DVBCI_CONTROLLER_INPUT_CHUNK_ERROR:
        return "MS_STATUS_DVBCI_CONTROLLER_INPUT_CHUNK_ERROR";
    case MS_STATUS_DVBCI_CONTROLLER_OUTPUT_CHUNK_ERROR:
        return "MS_STATUS_DVBCI_CONTROLLER_OUTPUT_CHUNK_ERROR";
    case MS_STATUS_DVBCI_CONTROLLER_ERROR:
        return "MS_STATUS_DVBCI_CONTROLLER_ERROR";
    case MS_STATUS_LAST:
        return "MS_STATUS_LAST";
    }

    MS_ASSERT_ZERO("Invalid MS_STATUS to print");
    return "Illegal MS_STATUS";
}

/*===========================================================================*/
const char *MS_COMMON::XconTypeToString(_in_ MS_XCON_TYPE xcon_type)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_COMMON::XconTypeToString");

    switch (xcon_type)
    {
	    case MS_XCON_TYPE_LOCAL_PLAYBACK:
			return "MS_XCON_TYPE_LOCAL_PLAYBACK";
	    case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
			return "MS_XCON_TYPE_PLAYBACK_TO_NETWORK";
	    case MS_XCON_TYPE_CLIENT_VOD:
			return "MS_XCON_TYPE_CLIENT_VOD";
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
			return "MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE";
	    case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
			return "MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD";
	    case MS_XCON_TYPE_PLAY_USER_CONTENT:
			return "MS_XCON_TYPE_PLAY_USER_CONTENT";
		case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
			return "MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD";
	    case MS_XCON_TYPE_STREAM_FROM_NETWORK:
			return "MS_XCON_TYPE_STREAM_FROM_NETWORK";
	    case MS_XCON_TYPE_UDP_CLIENT:
			return "MS_XCON_TYPE_UDP_CLIENT";
	    case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
			return "MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX";
	    case MS_XCON_TYPE_UDP_TO_DEMUX:
			return "MS_XCON_TYPE_UDP_TO_DEMUX";
	    case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
			return "MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER";
	    case MS_XCON_TYPE_LOCAL_BDL_RECORD:
			return "MS_XCON_TYPE_LOCAL_BDL_RECORD";
	    case MS_XCON_TYPE_IP_CLIENT_VOD:
			return "MS_XCON_TYPE_IP_CLIENT_VOD";
	    case MS_XCON_TYPE_LOCAL_RECORD:
			return "MS_XCON_TYPE_LOCAL_RECORD";
	    case MS_XCON_TYPE_LOCAL_LIVE:
			return "MS_XCON_TYPE_LOCAL_LIVE";
	    case MS_XCON_TYPE_SERVER_LIVE:
			return "MS_XCON_TYPE_SERVER_LIVE";
	    case MS_XCON_TYPE_SERVER_PLAYBACK:
			return "MS_XCON_TYPE_SERVER_PLAYBACK";
	    case MS_XCON_TYPE_SERVER_EXPORT:
			return "MS_XCON_TYPE_SERVER_EXPORT";
	    case MS_XCON_TYPE_LIVE_TO_NET:
			return "MS_XCON_TYPE_LIVE_TO_NET";
        case MS_XCON_TYPE_LIVE_TO_HORIZONTAL_CLIENT:
            return "MS_XCON_TYPE_LIVE_TO_HORIZONTAL_CLIENT";
        case MS_XCON_TYPE_PLAYBACK_TO_CD:
            return "MS_XCON_TYPE_PLAYBACK_TO_CD";
	    case MS_XCON_TYPE_DISK_COPY:
			return "MS_XCON_TYPE_DISK_COPY";
	    case MS_XCON_TYPE_FILE_TRANSFER:
			return "MS_XCON_TYPE_FILE_TRANSFER";
	    case MS_XCON_TYPE_TRANSFER_TO_NET:
			return "MS_XCON_TYPE_TRANSFER_TO_NET";
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
			return "MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD";
	    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
			return "MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE";
	    case MS_XCON_TYPE_CLIENT_IMPORT:
			return "MS_XCON_TYPE_CLIENT_IMPORT";
	    case MS_XCON_TYPE_IPTV_LIVE:
			return "MS_XCON_TYPE_IPTV_LIVE";
	    case MS_XCON_TYPE_IPTV_RECORD:
			return "MS_XCON_TYPE_IPTV_RECORD";
		case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
			return "MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET";
	    case MS_XCON_TYPE_TRANSCODE_TO_DISK:
			return "MS_XCON_TYPE_TRANSCODE_TO_DISK";
	    case MS_XCON_TYPE_USB_CAM_LIVE:
			return "MS_XCON_TYPE_USB_CAM_LIVE";
	    case MS_XCON_TYPE_INVALID:
			return "MS_XCON_TYPE_INVALID";
	    case MS_XCON_TYPE_LAST:
			return "MS_XCON_TYPE_LAST";
    }

    MS_ASSERT_ZERO("Invalid MS_XCON_TYPE to print");
    return "Illegal MS_XCON_TYPE";
}


/*===========================================================================*/
const char *MS_COMMON::ThreadTypeToString(_in_ MS_PORT_THREAD_TYPE thread_type)
{
    switch(thread_type)
    {
	case E_MS_PORT_THREAD_TYPE_INVALID:
	    return "E_MS_PORT_THREAD_TYPE_INVALID";
	case E_MS_PORT_THREAD_TYPE_EVENT_MGR:
	    return "E_MS_PORT_THREAD_TYPE_EVENT_MGR";
	case E_MS_PORT_THREAD_TYPE_FS_WT:
	    return "E_MS_PORT_THREAD_TYPE_FS_WT";
	case E_MS_PORT_THREAD_TYPE_DEV_RES_WT:
	    return "E_MS_PORT_THREAD_TYPE_DEV_RES_WT";
	case E_MS_PORT_THREAD_TYPE_CDI_WT:
	    return "E_MS_PORT_THREAD_TYPE_CDI_WT";
	case E_MS_PORT_THREAD_TYPE_MDI_WT:
	    return "E_MS_PORT_THREAD_TYPE_MDI_WT";
	case E_MS_PORT_THREAD_TYPE_RANGE_MGR_WT:
	    return "E_MS_PORT_THREAD_TYPE_RANGE_MGR_WT";
	case E_MS_PORT_THREAD_TYPE_RANGE_WT:
	    return "E_MS_PORT_THREAD_TYPE_RANGE_WT";
	case E_MS_PORT_THREAD_TYPE_CLIENT_NFY:
	    return "E_MS_PORT_THREAD_TYPE_CLIENT_NFY";
	case E_MS_PORT_THREAD_TYPE_NETWORK:
	    return "E_MS_PORT_THREAD_TYPE_NETWORK";
	case E_MS_PORT_THREAD_TYPE_GENERAL:
	    return "E_MS_PORT_THREAD_TYPE_GENERAL";
	case E_MS_PORT_THREAD_TYPE_AVCU_WT:
	    return "E_MS_PORT_THREAD_TYPE_AVCU_WT";
	case E_MS_PORT_THREAD_TYPE_DECODER_WRITER:
	    return "E_MS_PORT_THREAD_TYPE_DECODER_WRITER";
	case E_MS_PORT_THREAD_TYPE_ABR_WT:
	    return "E_MS_PORT_THREAD_TYPE_ABR_WT";
	case E_MS_PORT_THREAD_TYPE_ABR_HTTP_WT:
	    return "E_MS_PORT_THREAD_TYPE_ABR_HTTP_WT";
	case E_MS_PORT_THREAD_TYPE_TS_PACKETIZATION_WT:
	    return "E_MS_PORT_THREAD_TYPE_TS_PACKETIZATION_WT";
	case E_MS_PORT_THREAD_TYPE_DLI_WT:
	    return "E_MS_PORT_THREAD_TYPE_DLI_WT";
	case E_MS_PORT_THREAD_TYPE_DRM_WT:
	    return "E_MS_PORT_THREAD_TYPE_DRM_WT";
#ifdef SYSTEM_TYPE_MOR_CDI
	case E_MS_PORT_THREAD_TYPE_MSCUNIT_LLT:
	    return "E_MS_PORT_THREAD_TYPE_MSCUNIT_LLT";
#endif /*SYSTEM_TYPE_MOR_CDI*/
#ifdef ENABLE_HTTP_SERVER_SIMULATOR
	case E_MS_PORT_THREAD_TYPE_HTTP_SERVER_SIMULATOR_WT:
		return "E_MS_PORT_THREAD_TYPE_HTTP_SERVER_SIMULATOR_WT";
#endif /*ENABLE_HTTP_SERVER_SIMULATOR*/
	case E_MS_PORT_THREAD_TYPE_LAST:
	    return "E_MS_PORT_THREAD_TYPE_LAST";
    }
    return "Unknown thread type";
}



/*******************  private functions *********************************/

/*---------------------------------------------------------------------------*/
void MS_COMMON::EventMgrMsInitCallback(EVENTMGR_NFY_DATA nfy_data)
/*!<
  \Description: MS_Init's second part who's done on the event manager thread
  \Parameters:
  \- nfy_data  :  XNULL, not used
  \Returns: MS_STATUS_OK if succesfull, else otherwise
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_COMMON::EventMgrMsInitCallback");
    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE3_0("IN");

    /* Init MEMORY_MGR */
    MEMORY_MGR::Init();

    /* Init's First Phase */
    /*--------------------*/
    /* From here can do inits and do Memory Declarations */

#ifdef USING_DEVICES
    ms_status = DEVRESOLVER_Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    ms_status = CDISERVER_Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);
#endif /* USING_DEVICES */


#ifdef MS_ENABLE_PLAY_FROM_NON_TS
    /* Initialize the UC Server */
    ms_status = UCSRV_Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);
#endif /* MS_ENABLE_PLAY_FROM_NON_TS */

#if defined (MS_ENABLE_DRM_WITH_CRYPTO_DMA) || defined (DRM_MS_PLAYREADY)
    ms_status = DRM_VGC_CLIENT::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);
#endif /*  MS_ENABLE_DRM_WITH_CRYPTO_DMA || DRM_MS_PLAYREADY*/

#ifdef MS_ENABLE_HLS_CLEARKEY_DRM
    ms_status = DRM_HARDENING_CLIENT::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);
#endif

#ifdef ENABLE_DYNAMIC
    ms_status = SPLICER_MGR::InitMemory(); /* declare needed memory for splicer manager*/
    MS_XERR_AB(ms_status == MS_STATUS_OK);
#endif /* ENABLE_DYNAMIC */

    ms_status = SESSION_MGR::InitMemory(); /* declare needed memory for session manager*/
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    ms_status = ITEM_MGR::InitMemory(); /* declare needed memory for item manager*/
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    ms_status = HFIFO::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    ms_status = CHAINFCTRY::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* Init frontend server  */
    ms_status = FRONTEND_SERVER_Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);

#ifndef DISABLE_MONITOR /* monitor isn't always needed, it is currently only used in mor */
    ms_status = MONITOR::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);
#endif /* DISABLE_MONITOR */

#ifdef ENABLE_PVR
#if defined(FUSION_MDI)
    ms_status = RANGE_MGR_SERVER_Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    ms_status = RANGE_Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);

#endif /* FUSION_MDI*/
    ms_status = MDI_SERVER_Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);
#endif /* ENABLE_PVR */

#ifdef ENABLE_SMOOTH_STREAMING
#ifdef SYSTEM_TYPE_FUSION
    ms_status = DLI_SERVER::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);
#endif
#endif

#if defined ENABLE_DISK || defined ENABLE_FT
    ms_status = FS_SERVER_Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);
#endif /* ENABLE_DISK || ENABLE_FT */

#ifdef ENABLE_THREAD_POOL
    /* calling the init of the thread pool (the ifdef are inside the thread_pool array) */
    THREAD_POOL_Init();
#endif /*  ENABLE_THREAD_POOL */

#ifdef ENABLE_NETWORK_CLIENT
    ms_status = NET_RX_SRV_InitMemory(); /* declare memory for net recv server */
    MS_XERR_AB(ms_status == MS_STATUS_OK);
#endif /* ENABLE_NETWORK_CLIENT */

#ifdef ENABLE_NETWORK_SERVER
    ms_status = NET_SEND_SERVER_Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);
#endif /* ENABLE_NETWORK_SERVER */

#ifdef MS_STREAM_EXPORT_FUSION
    ms_status = MS_EXPORT::DeclareMemory();
    MS_XERR_AB(ms_status == MS_STATUS_OK);
#endif /* MS_STREAM_EXPORT_FUSION */

#ifdef MS_STREAM_IMPORT_FUSION
    ms_status = MS_EXPORT::DeclareMemory_Import();
    MS_XERR_AB(ms_status == MS_STATUS_OK);
#endif /* MS_STREAM_IMPORT_FUSION */

#if defined (MS_STREAM_EXPORT_FUSION) || defined (MS_STREAM_IMPORT_FUSION)
    ms_status = NET_MANAGER::DeclareMemory();
    MS_XERR_AB(ms_status == MS_STATUS_OK);
#endif /* MS_STREAM_EXPORT_FUSION || MS_STREAM_IMPORT_FUSION */

#ifdef ENABLE_STREAM_TO_NETWORK
    ms_status = NET_REQUESTS_MGR::DeclareMemory();
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    ms_status = HTTP_NET_LAYER::DeclareNeededMemory();
    MS_XERR_AB(ms_status == MS_STATUS_OK);
#endif

    /* after this, no more memory declarations allowed */
    MEMORY_MGR::DeclarationsDone();

    /* Init's Second phase */
    /*---------------------*/
    /* from here can use MEMORY_MGR_malloc/free */

#ifdef ENABLE_DYNAMIC
    ms_status = SPLICER_MGR::Init(); /* init item manager */
    MS_XERR_AB(ms_status == MS_STATUS_OK);
#endif /* ENABLE_DYNAMIC */

    ms_status = SESSION_MGR::Init(); /* init session manager */
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    ms_status = ITEM_MGR::Init(); /* init item manager */
    MS_XERR_AB(ms_status == MS_STATUS_OK);

#ifdef ENABLE_NETWORK_CLIENT
    ms_status = NET_RX_SRV_Init(); /* init net recv server */
    MS_XERR_AB(ms_status == MS_STATUS_OK);
#endif /* ENABLE_NETWORK_CLIENT */

    /* in various places in the code, assuming this
       (when calculating alignment of buffer's beginning)
    */
    MS_ASSERT(sizeof(XULONG) == sizeof(XUCHAR*));

XDEBUG_EXIT_POINT:
    XDEBUG_TRACE3_0("completed");
    /* updating the global status to the correct status */
    MSGlobalStat = ms_status;

    /* release the semaphore, to unblock MS_Init, with the correct status */
    MS_PORT_ReleaseSemaphore(InitFuncSyncSem);
}

/*===========================================================================*/
void MS_COMMON::NfyFatalError(_in_ MS_STATUS   status,
				    _in_ const char *explanation)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("NfyFatalError");

    XDEBUG_ERR1_2("status=%s, explanation=%s",
		  MS_COMMON::StatusToString(status),
		  explanation);

    MS_ASSERT_ZERO("Fatal error in MediaStreamer");
}


extern "C"
{
PUBFUNC void MS_ERROR_NfyFatalError(_in_ MS_STATUS   status,
				    _in_ const char *explanation)
{
    return MS_COMMON::NfyFatalError(status,explanation);
}

PUBFUNC const char *MS_COMMON_ThreadTypeToString(_in_ MS_PORT_THREAD_TYPE thread_type)
{
    return MS_COMMON::ThreadTypeToString(thread_type);
}


PUBFUNC const char *MS_COMMON_StatusToString(MS_STATUS ms_status)
{
    return MS_COMMON::StatusToString(ms_status);
}

PUBFUNC const char *MS_COMMON_XconTypeToString(MS_XCON_TYPE xcon_type)
{
    return MS_COMMON::XconTypeToString(xcon_type);
}

}

