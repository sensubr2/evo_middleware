/*****************************************************************************\
  Copyright (C) 2006  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Common function to all high level APIs (Init, term, GetVersion, etc)

\*****************************************************************************/

#ifndef MS_COMMON_HPP
#define MS_COMMON_HPP


/*****************************************************************************\
  \Include files
\*****************************************************************************/
#ifdef __cplusplus
extern "C"
{
#endif
/* project include files */

#include "ms_version.h"
#include "ms_types.h"
#include "ms_port.h" /* for THREAD_TYPE */
#include "ms_system_defs.h"

#ifdef ENABLE_PVR
#include "mdi_server.h" /* for MS_META_STATUS */
#endif

#if defined(ENABLE_STREAM_TO_NETWORK) || defined(MS_STREAM_EXPORT_FUSION)
#ifdef ENABLE_HTTP_SERVER_SIMULATOR
#include "httpserver_api.h"
#else
#include "httpserver.h"
#endif
#endif
#ifdef __cplusplus
}
#endif
#include "event_mgr.hpp"   



/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* max number of itmes: Less for evolution to save memory. More for everyone else ( mainly fusion ) to enable GW. */
#ifdef ENABLE_MEDIA_GATEWAY_SERVER
#define MAX_ITEM_NUMBER 39
#else
#define MAX_ITEM_NUMBER	10 //8 Increased from 8 to 10 since there are 8 recordings + 1 playback
#endif

/* video / audio PIDs (uint16_t) */
#define ITEM_INVALID_PID (0xFFFFU)

/* The source of the connection can be file_source net_source or url
    so we need to allocate the max size of them. since we can't use
    a define for computing it, we have compute it manually, and this
    might take care in the future.
    MS_MAX_FILE_NAME = 100
    MS_MAX_HTTP_URL_LEN = 1024
    net_source = 5*(char[33]+ushort(2)+alignment(1)+net_src_type(4)) = 5*40 = 200
 */
#if defined(URL_SOURCE_SUPPORTED) && defined(MS_MAX_HTTP_URL_LEN) && (MS_MAX_HTTP_URL_LEN > MS_MAX_FILE_NAME)
#define MS_MAX_SOURCE_SIZE	MS_MAX_HTTP_URL_LEN
#else
#define MS_MAX_SOURCE_SIZE	MS_MAX_FILE_NAME
#endif

typedef struct
{
    XCONNECTION    xcon;
    char           src_fname[MS_MAX_SOURCE_SIZE];
    char           dest_fname[MS_MAX_FILE_NAME];
#ifdef ENABLE_FT
    char           url[MS_MAX_HTTP_URL_LEN];
#endif
#ifdef ENABLE_UDP_CLIENT
    MS_MULTICAST_REQUEST multicast_request;
#endif
}ITEM_PARAM_BUF;

typedef struct
{
    char           buf[MAX_DLNA_CONTENT_FORMAT_SIZE];
    XCONNECTION     xcon;
} DLNA_CONTENT_FORMAT_BUF;

#ifdef __cplusplus
namespace MSCPP
{

class MS_COMMON
{
    
public:

/***************************************************************************** \
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
    static MS_STATUS Init(void);
/*!<
  \Description: Inits all the modules in MediaStreamer, common to all APIs.
  \Parameters:
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
\*===========================================================================*/

/*===========================================================================*/
    static MS_STATUS Term(void);
/*!<
  \Description: Terminates all the modules in MediaStreamer, common to all APIs.
  \Parameters:
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
\*===========================================================================*/

/*===========================================================================*/
    static MS_STATUS AllocItemParamBuf(
    _in_     XCONNECTION    xcon,
    _out_    char         **pp_src_fname,
    _out_    char      	  **pp_dest_fname,
    _out_    char         **pp_url,
    _in_     XBOOL          do_alloc_dlna_content_format,
    _out_    char         **pp_dlna_content_format);
/*!<
  \Description: Allocate buffers for item param.
  \Parameters:
  \- xcon           : connection handle
  \- pp_src_fname   : source file name pointer for mem allocation
  \- pp_dest_fname  : destination file name pointer for mem allocation
  \- pp_url         : url pointer for mem allocation
  \- do_alloc_dlna_content_format : indicates whether to allocate the pp_dlna_content_format
  \- pp_dlna_content_format  : dlna content format (user content only) for mem allocation 
  \-
  \-NOTE : This routine aquire semaphore, so it COULDN'T BE CALLED from event manager context.
  \Returns: MS_STATUS_OK, MS_STATUS_NO_MEMORY
\*===========================================================================*/

/*===========================================================================*/
    static MS_STATUS FreeItemParamBuf(_in_ XCONNECTION	 xcon);
/*!<
  \Description: Free buffers for item param.
  \Parameters:
  \- xcon            : connection handle
  \-
  \-NOTE : This routine aquire semaphore, so it COULDN'T BE CALLED from event manager context.
  \Returns: MS_STATUS_OK
\*===========================================================================*/



#ifdef ENABLE_PVR /* no MDI - no PVR */
/*===========================================================================*/
    static MS_STATUS ConvertMdiStatus(_in_ MS_META_STATUS ms_meta_status);
/*!<
  \Description: Converts a MS_META_STATUS to a MS_STATUS.
  For now, common in all projects, later on can be implemented differently
  for different projects.
  NOTE: we don't expect to convert MDI warnings (BEFORE_START/AFTER_END)
  as these are not errors, but are supposed to be handled internally by MS
  \Parameters:
  \- ms_meta_status : the MS_META_STATUS to convert
\*===========================================================================*/
#endif
/*!<
  \Description: Return version string from version.c
  \Parameters:
  \Returns:
  \Note: This function is implemented in version.c
\*===========================================================================*/

    static int GetMaxSourceLength(void);

/*===========================================================================*/
    static const char *GetProfileString(void);
/*!<
  \Description: Return profile string from version.c
  \Parameters:
  \Returns:
  \Note: This function is implemented in version.c
\*===========================================================================*/

/*===========================================================================*/
    static const char *StatusToString(MS_STATUS ms_status);
/*!<
  \Description: Returns a string representation of the given status
  \Parameters:
  \- ms_status : the status to represent
  \Returns: string representation of the given status
\*===========================================================================*/

/*===========================================================================*/
    static const char *ThreadTypeToString(_in_ MS_PORT_THREAD_TYPE thread_type);
/*!<
  \Description: Returns a string representation of the given thread type.
  \Parameters:
  \- thread_type : the thread_type to represent
  \Returns: string representation of the given thread_type
\*===========================================================================*/

/*===========================================================================*/
    static const char *XconTypeToString(_in_ MS_XCON_TYPE xcon_type);
/*!<
  \Description: Returns a string representation of the given xconnection type.
  \Parameters:
  \- thread_type : the thread_type to represent
  \Returns: string representation of the given thread_type
\*===========================================================================*/

    static void NfyFatalError(_in_ MS_STATUS   status,
			      _in_ const char *explanation);

#ifdef ENABLE_STREAM_TO_NETWORK
/* afisher @todo to replace with final API fo the HTTPserver calbk once it released */
    static void HttpRequestCallback(struct mg_connection *mg_con,
					const struct mg_request_info *mg_info,
					void *user_data);
	
/*===========================================================================*/
    static struct mg_context *GetMgContext(void);
#endif

#ifdef ENABLE_STREAM_TO_NETWORK
/* HTTP server handler is not static as it should be used in other files also */
/* this is part of the temp httpservr API */
    static struct mg_context *g_p_mg_context;
#endif

    static MS_STATUS GetDestAllocatedBuf(
	_in_     XCONNECTION    xcon,
	_out_    char         **pp_dest_fname);

#ifdef ENABLE_UDP_CLIENT
    static MS_STATUS GetMulticastReqAllocatedBuf(
	_in_     XCONNECTION            xcon,
	_out_    MS_MULTICAST_REQUEST  **pp_multicast_req);
#endif

    static char *GetVersionString(void);
    
    static XBOOL ParseUDPAddressAndPort(const char *p_url, 
				     char* p_address,
				     char* p_port,
				     int   url_length);

    static  void ParseMulticasetandSourceUDPAddressesAndPorts(_in_ char *p_url, 
							      _out_ char* p_multicast_address,
							      _out_ char* p_multicast_port,
							      _out_ char* p_source_address,
							      _out_ char* p_source_port);
    /*!<
  \Description: parses the url which should either start with any of:
    1) udp://<unicast address>:<port>
    2) multicast://<multicast address>:<port>
  \Parameters:
  \- p_url      : the url string to parse
  \- p_address  : output param that will hold the address part
  \- p_port     : output param that will hold the port part
  \Returns: True if parse successfully
\*===========================================================================*/

    private:


/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* semaphore used to block execution of Init until init part which is on
   event_mgr thread returns */
    static void *InitFuncSyncSem;
    
/* return status for blocked user function */
    static MS_STATUS MSGlobalStat;
    
/* static array for item params */
    static ITEM_PARAM_BUF ItemParamBufArray[MAX_ITEM_NUMBER];
    
/* currently a single instance */
    static DLNA_CONTENT_FORMAT_BUF dlna_content_format_buffer;

/* semaphore used to synchronize access to item param pool */
    static void *ItemParamSem;

/* version string  */
    static char s_version_string[MAX_GIT_VERSION_STRING_LENGTH];
    
    
/***************************************************************************** \
  \Functions prototypes
\*****************************************************************************/
    static  void EventMgrMsInitCallback(EVENTMGR_NFY_DATA nfy_data);
    
};
};

#endif

#ifdef __cplusplus
extern "C"
{
#endif /* __cplusplus */
    PUBFUNC void MS_ERROR_NfyFatalError(_in_ MS_STATUS   status,
					_in_ const char *explanation);
    
    PUBFUNC const char *MS_COMMON_ThreadTypeToString(_in_ MS_PORT_THREAD_TYPE thread_type);
    
    PUBFUNC const char *MS_COMMON_StatusToString(MS_STATUS ms_status);

	PUBFUNC const char *MS_COMMON_XconTypeToString(MS_XCON_TYPE xcon_type);
    
#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MS_COMMON_HPP */
      
