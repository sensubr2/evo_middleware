    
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

/** @addtogroup fusion_http_net_layer fusion_http_net_layer
 * @{
 */
/**
 * 
 * @file   fusion_http_net_layer.hpp
 * @author Amiel Fisher
 * @date   Tue Oct  4 18:29:33 2011
 * 
 * @brief  
 */

#ifndef _FUSION_HTTP_NET_LAYER_HPP_
#define _FUSION_HTTP_NET_LAYER_HPP_

/*****************************************************************************\
  \Include files
\*****************************************************************************/


extern "C" 
{
#include "http_api.h"    
#include "http_api_async.h"
   
}
/* includes of cpp header files */
#include "net_layer.hpp"
#include "timer.hpp"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define MAX_HTTP_REQUEST_LENGTH 300

/*****************************************************************************\
  \Class
\*****************************************************************************/
#ifdef __cplusplus
namespace MSCPP 
{
       
    class FUSION_HTTP_NET_LAYER : public NET_LAYER
    {
    public:

 	/*************        DEFINTIONS         *************/

	/************      VIRTUAL METHODS       *************/

	/* HTTP protocol has no limit on quantum size, so return "1" */
	virtual int  GetQuantumSize();

	/**
	 * @brief preparing the connection
	 * 
	 * @temporal synchronous, long
	 */
	virtual void Open();

	/** 
	 * @brief 

	 * @param p_set_opt_list pointer to a list of Setopt entries (each member includes type and value to set) 
	 * @param list_num_entries num of entries in the list a bove
	 * @temporal synchronous, called on the caller thread	 * 
	 */
	virtual void SetOpt(_in_ NET_SET_OPT_ENTRY  	*p_set_opt_list,
			    _in_ int 		 	 list_num_entries);
	/** 
	 * @brief request to close the connection
	 * 
	 * @temporal synchronous, long 
	 * @sa 
	 */
	virtual void Close (void);

	/*************         METHODS           *************/
	/** 
	 * @brief  init function to prepare static resource like semaphors 
	 WARNINIG! currently only one instance of this object can run simultaneously due to to having static semaphores in this module
	 * @pre 
	 * 
	 * 
	 * @return 
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 * @sa 
	 */
	static MS_STATUS Init(void);
	
	/** 
	 * @brief terminating
	 * @pre 
	 * 
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 * @sa 
	 */
	static void Term(void);

	/** 
	 * @brief http net layer constructor
	 * 
	 * @param url - the url of the file to request in the GET request.
	 * @param p_clbk_func - the clbk function to be used for each async call of this object
	 * @param p_user_data - GIGO to be return to the client(user) in the clbk
	 * @param p_parent    trace association (connection context) object of creator
	 * @param followLocation - whether to tell HTTP client to follow redirection - on by default
	 
	 * @temporal immediate
	 */
	FUSION_HTTP_NET_LAYER(_in_ const char    *url,
					      _in_ NET_NFY_FUNC   	 	 p_clbk_func,
                          _in_ void              	*p_user_data,
                          _in_ TRACE_ASSOCIATION     *p_parent,
                          _in_ XBOOL                  followLocation=XTRUE);   
       	
	/** 
	 * @brief class destructor
	 * 
	 */
	virtual ~FUSION_HTTP_NET_LAYER();	
	
	/************          MEMBERS           *************/
	
    protected:
	/*************        DEFINTIONS         *************/

	struct MappedHeader
	{
	    NETWORK_HEADER_TYPE  header_type;
	    const char 		*header_name;
	};

	struct INTERNAL_DATA_BUFFER
	{
	    char     buffer[1024];
	    XULONG   actual_size;
	    XULONG   offset;
	    XULONG   num_last_consumed_bytes;
	};

	/************      VIRTUAL METHODS       *************/

	/* DoOperation in synchronous mode */
	virtual MS_STATUS DoOpen();
	
	virtual MS_STATUS DoSetOpt(_in_ NET_SET_OPT_ENTRY  	*p_set_opt_list,
				   _in_ int 	         	 list_num_entries);
	
	virtual MS_STATUS DoSend(_in_ NET_CONTAINER<NETWORK_HEADER> *p_headers);
	virtual MS_STATUS DoRecv(_out_ NET_CONTAINER<NETWORK_HEADER>  	*p_headers);

	virtual MS_STATUS DoRecv(_in_ NET_CONTAINER<NETWORK_CHUNK>  	*p_net_chunks,
			 _out_ unsigned int 				*p_actual_bytes,
			 _out_ XBOOL             			*p_is_eof); 
	virtual MS_STATUS DoSend(_in_ NET_CONTAINER<NETWORK_CHUNK> 	*p_net_chunks,
			 _out_ unsigned int 				*p_actual_bytes);

	/* currently not implemented in this object  */
	virtual MS_STATUS DoSendHeadersAndChunks( _in_ NET_CONTAINER<NETWORK_HEADER> 	*p_headers,
						  _in_ NET_CONTAINER<NETWORK_CHUNK> 	*p_net_chunks,
						  _out_ unsigned int 			*p_actual_bytes);
	virtual MS_STATUS DoCancel();

	virtual MS_STATUS DoClose();

	/*************         METHODS           *************/

	/************          MEMBERS           *************/

    private:
	/*************        DEFINTIONS         *************/
	
	/************      VIRTUAL METHODS       *************/

	/*************         METHODS           *************/

	/*******************************************************/
	/*        synchronization functions                    */
	/*******************************************************/
	void BlockMs(void);

	void BlockHttpLib(void);

	void UnBlockMs(void);

	void UnBlockHttpLib(void);

	
	
	/** 
	 * @brief convert the given line (in format "header:data") to network header struct
	 * 
	 * @param line 
	 * @param p_header 
	 * @param is_needed 
	 * 
	 * @return 
	 * 
	 * @temporal synchronous, immediate
	 */
	MS_STATUS ConvertLineToNetworkHeader(_in_ const char 		*line, 
					     _out_ NETWORK_HEADER 	*p_header, 
					     _out_ XBOOL 		*is_needed) const;
	
	/** 
	 * @brief convert a single network header struct into a sting.
	 * 
	 * @param p_header 
	 * @param line 
	 * @param line_length 
	 * 
	 * @return 
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 */
	MS_STATUS ConvertNetworkHeaderToLine(_in_ const NETWORK_HEADER 	*p_header,
					     _out_ char* 	 	 line,
					     _in_ unsigned int 	         line_length) const;
		
	MS_STATUS ParseUrl(_in_ const char *url, 
			   _out_ char *ip, 
			   _out_ char *port, 
			   _out_ char *page)const;	
	
	XBOOL SetNextChunkIfNeeded(void);
	
	MS_STATUS HttplibStatus2MsStatus(SYSTEM_STATUS http_lib_status);

	/* CB from a timer thtread context  */
	static void ReceiveTimeOutCallback(TIMER_EVENT  event,
				    void         *p_timer_owner);
	
	/* CB from the thread pool on the network thtread context  */
	static void StopDataRetreival(THREAD_POOL_NFY_DATA nfy_data);
	
	/* HTTP lib static CB functions */	
	static size_t HttplibReadDoneCB(char *buffer, size_t size, size_t nitems, void *user_data);
	
	static size_t HttplibHeaderRetrivedCB( void *ptr, size_t size, size_t nmemb, void *user_data);
	
	static void HttplibEventCB(HTTP_API_Handle_t *http_session_handler,
						    HTTP_API_ASYNC_Event_t event,
						    SYSTEM_STATUS status,
				   void *user_data);
	    
        /* 
	   synchronization semaphors used to sync MS and HTTP lib calls 
	*/
	static void 			*m_block_ms_sem;
	static void     		*m_block_httplib_sem;
	static void              	*m_cancel_sem;		
	
	/* varibles protection semaphors */
        static void                     *m_protect_canceling_sem;
	
	static HTTP_API_ASYNC_Handle_t 	*HttplibQueueHandle;
	static bool    		         WasInitialized;
	
	/************          MEMBERS           *************/
	HTTP_API_Handle_t 	*m_httplib_handle;	
	const  char 		*m_url;
	char 	 	 	 m_page[150];   
	int                      m_http_code;
	MS_STATUS                m_download_status;
	XULONG                   m_num_recieved_headers;
	XBOOL                    m_followLocation; /* HTTP_API_OPT_FOLLOWLOCATION was set to 1 for the HTTPLib session */
        /* total bytes that were read during this file acquisition (during a one HTTP get cycle) */
	XULONG                   m_total_read_bytes_in_file;	
	/* pointer to a stack variable counting the num chunk read during this read request only*/
	XULONG                  *m_p_num_bytes_retrieved;
	struct HTTP_API_Slist   *m_p_headerlist;	
	XBOOL                    m_http_sem_is_taken;
	XBOOL                    m_ms_sem_is_taken;
	XBOOL                    m_is_active_http_operation;
	XBOOL                    m_is_canceled;
	XBOOL                    m_canceled_internally_due_to_timeout;

	NET_CONTAINER<NETWORK_HEADER>   *m_p_network_headers;
	NET_CONTAINER<NETWORK_CHUNK>    *m_p_network_chunks;         	       

	/* including the info about the current chunk we asked to read from the net (pointer and length) */
	NETWORK_CHUNK                   m_current_read_chunk;
	
	/* used to cash a data from the internal headers buffer of HTTPlib (needed in beginning of each file download) */
	INTERNAL_DATA_BUFFER             m_internal_data_buffer;
	/* internal timeout for recv operation.
	   the one supplied by HTTPlib is per file and not per read so it's not good enough for MS*/
	TIMER                    m_receive_timer;
	XLONG                    m_recv_timeout;
	/* needed to know when there is EOF */
	XULONG                           m_content_length;
    /* needed to store a redirect url */
	char                    m_redirected_url[MS_MAX_HTTP_URL_LEN];
	
	static MappedHeader MappingHeaders[];
    };
    
};

#endif   /* _cplusplus_ */
#endif /* _FUSION_HTTP_NET_LAYER_HPP_ */
