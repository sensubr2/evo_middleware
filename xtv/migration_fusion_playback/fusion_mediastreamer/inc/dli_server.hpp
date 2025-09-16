/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: File System Server H file 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

#ifndef _DLI_SERVER_HPP_
#define _DLI_SERVER_HPP_

#ifdef __cplusplus
extern "C"
{
#endif
#include "ms_xdebug.h"         /* for debug messages */
#include "ms_types.h"
#include "thread_pool.h"
#ifdef __cplusplus
}
#endif


#ifdef __cplusplus
namespace MSCPP
{
#endif

typedef void (*SET_DLI_FILE_SIZE_CALLBACK)(XI64 size_from_dli, MS_STATUS op_status, void* user_data);
typedef void (*DOWNLOAD_DONE_CALLBACK)(MS_STATUS op_status, void* user_data); 

class DLI_SERVER
{
public:
    static MS_STATUS Init(); 
    static void SetFileSize(XCONNECTION xcon, 
			    XI64 file_size_on_disk, 
			    SET_DLI_FILE_SIZE_CALLBACK set_dli_file_size_callback, 
			    void* user_data); 

    static void StoreFragmentPart(XCONNECTION xcon, 
				  const char* url, 
				  XI64 offset, 
				  uint32_t length, 
				  XBOOL last_fragment); 
    static void DownloadDone(XCONNECTION xcon, 
			     DOWNLOAD_DONE_CALLBACK download_done_callback, 
			     void* user_data);

    static void UpdateDurationAndSelectedBitrate(XCONNECTION xcon, 
						 uint32_t    bitrate,
						 XLONG       asset_duration); 

private:

/*************************************************************
 *  Response data structures                               
 *************************************************************/

    typedef enum _DLI_RESPONSE_TYPE
    {
	DLI_RESPONSE_TYPE_INVALID = 0,
	DLI_RESPONSE_TYPE_SET_SIZE,
	DLI_RESPONSE_TYPE_STORE_FRAGMENT_DONE,
	DLI_RESPONSE_TYPE_DOWNLOAD_DONE,
	DLI_RESPONSE_TYPE_LAST
    } DLI_RESPONSE_TYPE ; 
    
    typedef struct _DLI_SET_SIZE_RESPONE
    {
	SET_DLI_FILE_SIZE_CALLBACK cb; 
	XI64                       size_from_dli ; 
    } DLI_SET_SIZE_RESPONE ; 




    typedef struct _DLI_STORE_FRAGMENT_RESPONE
    {
	char*     p_url; 
    } DLI_STORE_FRAGMENT_RESPONE ; 

    typedef struct _DLI_DOWNLOAD_DONE_RESPONE
    {
	DOWNLOAD_DONE_CALLBACK     cb; 
    } DLI_DOWNLOAD_DONE_RESPONE ; 

    
    typedef struct _DLI_RESPONSE
    {
	DLI_RESPONSE_TYPE          type; 
	MS_STATUS                  ms_status ; 
	void*                      user_data; 
 
	union
	{
	    DLI_SET_SIZE_RESPONE        set_size_respone ; 
	    DLI_STORE_FRAGMENT_RESPONE  store_fragment_response; 
	    DLI_DOWNLOAD_DONE_RESPONE   download_done_response ; 
	} u ; 
    } DLI_RESPONSE ; 

/*************************************************************
 *  requests data structures                               
 *************************************************************/

    typedef struct _SET_SIZE_REQUEST_INFO 
    {
	XI64                       file_size_on_disk ; 
	void*                      user_data ; 
	SET_DLI_FILE_SIZE_CALLBACK cb ; 
    } SET_SIZE_REQUEST_INFO ; 

    typedef struct _DOWNLOAD_DONE_REQUEST_INFO 
    {
	void*                      user_data ; 
	DOWNLOAD_DONE_CALLBACK     cb ; 
    } DOWNLOAD_DONE_REQUEST_INFO ; 

    typedef struct _STORE_FRAGMENT_PART_REQUEST_INFO
    {
	char     *url;
	XI64      offset ; 
	uint32_t  length ;
	XBOOL     last_fragment; 
    } STORE_FRAGMENT_PART_REQUEST_INFO; 
    
    typedef struct _UPDATE_DURATION_AND_SELECTED_BITRATE_INFO
    {
	uint32_t bitrate;
	XLONG    asset_duration; 
    } UPDATE_DURATION_AND_SELECTED_BITRATE_INFO; 

    typedef enum _DLI_REQUEST_TYPE
    {
	DLI_REQUEST_TYPE_INVALID = 0,
	DLI_REQUEST_TYPE_SET_SIZE,
	DLI_REQUEST_TYPE_STORE_FRAGMENT_PART,
	DLI_REQUEST_TYPE_DOWNLOAD_DONE,
	DLI_REQUEST_TYPE_UPDATE_DURATION_AND_SELECTED_BITRATE,
	DLI_REQUEST_TYPE_LAST
    } DLI_REQUEST_TYPE;
    
    typedef struct _DLI_REQUEST
    {
	DLI_REQUEST_TYPE 	type;
	XCONNECTION             xcon;
	XBOOL                	is_notification_needed;
	union
	{
	    DOWNLOAD_DONE_REQUEST_INFO                 download_done_request; 
	    SET_SIZE_REQUEST_INFO                      set_size_request;
	    STORE_FRAGMENT_PART_REQUEST_INFO           store_fragment_request ;
	    UPDATE_DURATION_AND_SELECTED_BITRATE_INFO  update_duration_and_selected_bitrate; 
	}u;
    } DLI_REQUEST;
    
    static void        HandleDownloadDoneRequest(DLI_REQUEST  *p_req, 
						 DLI_RESPONSE *p_switch_to_event_mgr_response);
    static void        HandleStoreFragmentPartRequest(DLI_REQUEST  *p_req,
						      DLI_RESPONSE *p_switch_to_event_mgr_response); 
    static void        HandleSetSizeRequest(DLI_REQUEST  *p_req, 
					    DLI_RESPONSE *p_switch_to_event_mgr_response);
    static void        HandleUpdateDurationAndSelectedBitrate(DLI_REQUEST  *p_req,
							      DLI_RESPONSE *p_switch_to_event_mgr_response);
    static void        SendCommandToDliThread(DLI_REQUEST *p_dli_command); 
    static void        EventManagerCallbackDispatcher(EVENTMGR_NFY_DATA nfy_data); 
    static void        DLIHandler(THREAD_POOL_NFY_DATA nfy_data); 
    static MS_STATUS   ConvertMSMDliStatusToMSStatus(SYSTEM_STATUS dli_status); 
    static const char *DliRequestToString(_in_ DLI_REQUEST_TYPE  dli_command_type); 
    static const char *DliResponseToString(_in_ DLI_RESPONSE_TYPE  dli_response_type); 
};

#ifdef __cplusplus
}
#endif

#endif /*DLI_SERVER_HPP */
