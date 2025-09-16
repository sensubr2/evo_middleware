/*****************************************************************************\
  Copyright (C) 2011  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:

    
\*****************************************************************************/

#ifndef _HTTP_NET_LAYER_HPP_
#define _HTTP_NET_LAYER_HPP_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

#ifdef __cplusplus
extern "C" 
{
#endif
    /* includes of c header files */ 
#if defined(ENABLE_STREAM_TO_NETWORK) || defined(MS_STREAM_EXPORT_FUSION)
#include "httpserver_api.h"
#endif /* MS_STREAM_EXPORT_FUSION */

#include "ms_types.h"

#ifdef __cplusplus
}
#endif
/* includes of cpp header files */
#include "net_layer.hpp"
#include "net_container.hpp"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define MAX_HTTP_REQUEST_LENGTH (DRM_CLIENT_LICENSE_INFO_LEN*2 +1 +300)  /* the drm license header is the bigest header we have today.
									    DRM_CLIENT_LICENSE_INFO_LEN*2 +1 --> because of the conversion of the header to hex ascii string each byte is converted to 2 bytes
									    + 256 for teh other headers in the response/request */

/* Use this value when you know that you're not dealing with DRM license blob. */
/* TODO: Not sure what the length of next largest header would be. So to be
	safe, we are setting it to the value previously used before license size 
	increase from 2048 to 4096 bytes. This will be correctly updated with WP3288 */
#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA     
#define MAX_HTTP_REQUEST_LENGTH_WITHOUT_DRM_LICENSE (2048U*2 + 1 + 300) 
#else
#define MAX_HTTP_REQUEST_LENGTH_WITHOUT_DRM_LICENSE (32U*2 + 1 + 300) 
#endif

typedef void (*HTTP_OperationComplete) (
    _in_   void *		   p_user_data,
    _in_   MS_STATUS               operation_status);

/*****************************************************************************\
  \Class
\*****************************************************************************/
#ifdef __cplusplus
       
namespace MSCPP
{

    class HTTP_NET_LAYER : public NET_LAYER
    {
    public:

 	/*************        DEFINTIONS         *************/

	/************      VIRTUAL METHODS       *************/

	/* HTTP protocol has no limit on quantum size, so return "1" */
	virtual int  GetQuantumSize();

	/** 
	 * @brief 

	 * @param p_set_opt_list pointer to a list of Setopt entries (each member includes type and value to set) 
	 * @param list_num_entries num of entries in the list a bove
	 * @temporal synchronous, called on the caller thread	 * 
	 */
	virtual void SetOpt(_in_ NET_SET_OPT_ENTRY  	*p_set_opt_list,
			    _in_ int 		 	 list_num_entries);
	/** 
	 * @brief request to cancel the current active operation
	 * 
	 * @temporal synchronous, immediate/long 
	 */
	virtual void Cancel (void);

	/*************         METHODS           *************/

	/** 
	 * @brief http net layer constructor
	 * 
	 * @param url - the url of the file to request in the GET request.
	 *              the template of the URL up to WP 1301 must be:
	 *              http://<GateWay_host>:<GateWat_port>/catalog_id-CMConnectionId
	 * @param p_clbk_func - the clbk function to be used for each async call of this object
	 * @param p_user_data - GIGO to be return to the client(user) in the clbk
	 * @param p_parent    trace association (connection context) object of creator
	 
	 * @temporal immediate
	 */
	HTTP_NET_LAYER(_in_ const char      *url,
		       _in_ NET_NFY_FUNC     p_clbk_func,
		       _in_ void            *p_user_data,
		       _in_ TRACE_ASSOCIATION *p_parent);   
	
	/** 
	 * @brief http net layer constructor
	 * 
	 * @param socket_fd 
	 * @param p_clbk_func - the clbk function to be used for each async call of this object
	 * @param p_user_data - GIGO to be return to the client(user) in the clbk
	 * @param p_parent    trace association (connection context) object of creator
	 * 
	 * @return 
	 * 
	 * @temporal synchronous, immediate 
	 */
	HTTP_NET_LAYER(_in_ int    		 socket_fd,
		       _in_ NET_NFY_FUNC     	 p_clbk_func,
		       _in_ void            	*p_user_data,
		       _in_ TRACE_ASSOCIATION   *p_parent);

	
#if defined(ENABLE_STREAM_TO_NETWORK) || defined(MS_STREAM_EXPORT_FUSION) || defined (ENABLE_HTTP_SERVER_SIMULATOR)
	/** 
	 * @brief http net layer constructor, including httpserver_handle
	 * 
	 * @param socket_fd 
	 * @param http_server_handle
	 * @param p_clbk_func - the clbk function to be used for each async call of this object
	 * @param p_user_data - GIGO to be return to the client(user) in the clbk
	 * @param p_parent    trace association (connection context) object of creator
	 * 
	 * @return 
	 * 
	 * @temporal synchronous, immediate 
	 */
	HTTP_NET_LAYER(_in_ int    		        socket_fd,
	               _in_ HTTPSERVER_API_Connection_t http_server_handle,
		       _in_ NET_NFY_FUNC     	        p_clbk_func,
		       _in_ void            	       *p_user_data,
		       _in_ TRACE_ASSOCIATION          *p_parent);
#endif
	/** 
	 * @brief class destructor
	 * 
	 */
	virtual ~HTTP_NET_LAYER();	
#if defined (MS_STREAM_EXPORT_FUSION) ||defined (ENABLE_STREAM_TO_NETWORK)

	/*The below will enable generating message to go to the network error thread. 
	 used for SendErrorAndClose static function */
	struct HTTP_ERROR_REQ_MESSAGE     
	{
	    HTTPSERVER_API_Connection_t http_server_conn_handle; 
	    int 			socket; 
	    MS_STATUS    	        ms_error_status;
	}; 
	
	/* The below will enable generating message to go to network thread.
	   used for SendInfoAndClose static function */
	struct HTTP_INFO_REQ_MESSAGE     
	{
	    MS_STATUS                   ms_status;
	    HTTP_OperationComplete      callback_func;
	    void                        *p_user_data;
	    HTTPSERVER_API_Connection_t http_server_conn_handle; 
	    int 			socket; 
	    NET_CONTAINER<NETWORK_HEADER>* p_headers;
	}; 

	enum HEADER_TYPE
	{
	    E_HEADER_TYPE_INVALID                        = 0x00000000,
	    E_HEADER_TYPE_RESPONSE                       = 0x00000001,
	    E_HEADER_TYPE_CONNECTION_CLOSE               = 0x00000002,
	    E_HEADER_TYPE_CHUNKED_ENCODING               = 0x00000004,
	    E_HEADER_TYPE_AVAILABLE_SEEK_RANGE           = 0x00000008,
	    E_HEADER_TYPE_TIME_SEEK_RANGE                = 0x00000010,
	    E_HEADER_TYPE_LAST                           = 0x00000020,
	};	

	/* 
	   lite structure that contain the headers that are currently needed
	   in SendZeroChunkAndClose functions. 
	*/
	struct HEADERS_INFO
	{
	    uint32_t                                 headers_bit_mask;
	    MS_STATUS                                ms_status;
	    NET_LAYER::NETWORK_HEADER::AVAILABLE_RANGE_INFO available_range_info;
	    NET_LAYER::NETWORK_HEADER::TIME_SEEK_RANGE_INFO time_seek_range_info;
	};
	
	
	/*The below will enable generating message to go to network thread. 
	  used for SendZeroChunkAndClose static function */
	struct HTTP_ZERO_CHUNK_REQ_MESSAGE
        {
            HTTPSERVER_API_Connection_t  http_server_conn_handle;
            int                          socket;
	    XLONG                        wait_disconnection_timeout;
	    HEADERS_INFO                 response_headers_info;
            NETWORK_HEADER::TUNE_TO_INFO tune_to_info;
	};
		
	/** 
	 * @brief  send error response to client and clos the net connection.
	 * 
	 * @param http_server_conn_handle 
	 * @param socket 
	 * @param ms_error_status 
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 * @sa 
	 */
	static void SendErrorAndClose(
 	    HTTPSERVER_API_Connection_t http_server_conn_handle, 
	    int 			socket,
	    MS_STATUS 			ms_error_status);

	/** 
	 * @brief send information and close the socket without any callback or further notifications. 
	 * @param socket soket on which the info should be sent on . 
	 * @param header the information to send 
	 * 
	 * @temporal asynchronous, immediate . no return callback.  
	 */
	static void SendInfoAndClose(
	    HTTP_OperationComplete	callback_func,
	    void                        *user_data,
 	    HTTPSERVER_API_Connection_t http_server_conn_handle, 
	    int 			socket_fd,
	    NET_CONTAINER<NETWORK_HEADER> *p_headers);

	/** 
	 * @brief  send zero chunk (with optional headers) and wait for client 
	 *         disconnection before closing (up to timeout).
	 *         This function will:
	 *         1.Send response header list (if was set) 
	 *         2.Send zero chunk.
	 *         3. Send the TuneTo info (if was set):
	 *           a. If there is response headers to send, add it to the response.
	 *           b. Else, add it to the chunk's extension.
	 *         2.Wait for client disconnection up to timeout.
	 *         3.After client disconnect/reaching timeout, close the socket/ http_server_conn_handle.
	 * 
	 *         When calling to network operation via HTTP_NET_LAYER static functions,
	 *         we do context switch to network thread and passing relevant parameters in limited msg.
	 *         Here, the given NET_CONTAINER object, is very big.
	 *         In order to enable passing the given header list to the network thread,
	 *         we will use lite structure, HEADERS_INFO, that will contain only part of the varied headers,
	 *         (the headers the are currently needed), so:
	 *         1. before context switch, we convert header list object to lite structure,
	 *            via ConvertHeadersNetContainerToStructInfo.
	 *         2. after the context switch, we will extract the headers from the lite structure,
	 *            via GetHeaderFromHeadersStructInfo.
	 *
	 *        REMARK: only headers that are defined in HEADERS_INFO will be sent.
	 *                if additional headers needes to be sent to client,
	 *                both HEADERS_INFO and the convert functions need to be updated.
	 *
	 * @param http_server_conn_handle 
	 * @param socket 
	 * @param wait_disconnection_timeout 
	 * @param p_response_headers 
	 * @param p_tune_to_info 
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 * @sa 
	 */
	static void SendZeroChunkAndClose(
	    HTTPSERVER_API_Connection_t   http_server_conn_handle,
	    int                           socket,
	    XLONG                         wait_disconnection_timeout,
	    NET_CONTAINER<NETWORK_HEADER> *p_response_headers,
	    NET_LAYER::NETWORK_HEADER::TUNE_TO_INFO  *p_tune_to_info);

	/** 
	 * @brief static function to be called on the error_threads.
	 *        It sends error to client and close the HTTPSERVER socket.
	 *        no return value.
	 * @param nfy_data 
	 * @return 
	 * @temporal synchronous, immediate 
	 */
	static void HandleAsyncSendErrorAndClose(THREAD_POOL_NFY_DATA nfy_data); 

	/** 
	 * @brief static function that implement SendInfoAndClose on the network thread.
	 *        It sends info to client (e.g. response to HEAD request) and close the HTTPSERVER socket.
	 *        on completion switch to event mgr thread and return the operation status via NetEventMgrCallback.
	 * @param nfy_data 
	 * @return 
	 * @temporal synchronous, immediate 
	 */
	static void HandleAsyncSendInfoAndClose(THREAD_POOL_NFY_DATA nfy_data);
	/**
         * @brief static function to be called on the event mgr thread.
         *        return SendInfoAndClose result status to the caller's callback function.
         * @param nfy_data
         * @return ms_status 
         * @temporal synchronous, immediate
         */
	static void NetEventMgrCallback(EVENTMGR_NFY_DATA nfy_data); 


	/** 
	 * @brief static function that implement SendZeroChunkAndClose on the network thread.
	 * @param nfy_data 
	 * @return 
	 * @temporal synchronous, immediate 
	 */
	static void HandleAsyncSendZeroChunkAndClose(THREAD_POOL_NFY_DATA nfy_data);

	/* Helper functions used in SendZeroChunkAndClose */
	static void ConvertHeadersNetContainerToStructInfo(
            _in_  NET_CONTAINER<NETWORK_HEADER> *p_headers_list,
            _out_ HEADERS_INFO                  *p_headers_info);
 	static MS_STATUS GetHeaderFromHeadersStructInfo(
	    _in_  HEADERS_INFO                  *p_headers_info,
	    _in_  unsigned int                  header_type,
	    _out_ NETWORK_HEADER                *p_header);
	static MS_STATUS AddResponseHeadersInfoToString(
	    _in_  HEADERS_INFO                  *p_headers_info,
	    _in_  unsigned int                  string_max_length,
	    _out_ char                          *p_string);
	static MS_STATUS AddResponseHeaderToString(
	    _in_  NETWORK_HEADER                *p_response_header,
	    _in_  unsigned int                  string_max_length,
	    _out_ char                          *p_string);
        static MS_STATUS AddChunkExtensionToString(
	    _in_  NETWORK_HEADER                *p_chunk_extension,
	    _in_  unsigned int                  string_max_length,
	    _out_ char                          *p_string);

	/** 
	 * @brief for a given HTTPSERVER handle, parse its headers and return them. 
	 * @param handle the httpserver handle  
	 * @param p_header_list list of the headers 
	 * 
	 * @temporal synchronous.  
	 */
	static MS_STATUS GetHttpServerHeaders(
	    _in_   HTTPSERVER_API_Connection_t               handle,
	    _out_  NET_CONTAINER<NET_LAYER::NETWORK_HEADER> *p_header_list);
#endif
	
	/**
	 * @brief returns a buffer of memeory to store the URL
	 * @return a pointer to the URL buffer
	 */
	char* GetRequestUrlBuffer(void); 
/**
    
	 * @brief convert the given line (in format "header:data") to network header struct
	 * 
	 * @param line 
	 * @param p_header 
	 * @param is_needed 
	 * @param does_line_include_header_type - if the line doesnt include the header type ( no "header:"), 
	 *        refer to the header type in p_header (given by the caller). 
	 * @return 
	 * 
	 * @temporal synchronous, immediate
	 */
	static MS_STATUS ConvertLineToNetworkHeader(_in_ const char 		*line, 
					     _in_ bool 	does_line_include_header_type, 
					     _out_ NETWORK_HEADER 	*p_header, 
					     _out_ bool 		*is_needed);
    	
	/**
	 * @brief convert the given MS_STATUS to a c string which represents the status in HTTP status
	 *  For example, MS_STATUS_OK will be converted to "HTTP/1.1 200 OK"
	 * @param status
	 * @param p_line
	 * @return
	 *
	 * @temporal synchronous, immediate
	 * @note this is static function as we simply give a utility to convert line to http status. 
	 *       no need to access this function within a specific object. 
	 */
	static MS_STATUS ConvertMsStatusToHTTPResponseString(
	    _in_ MS_STATUS status,
	    _out_ const char **          p_line);

	/************          MEMBERS           *************/

    protected:
	/*************        DEFINTIONS         *************/

	struct MappedHeader
	{
	    NETWORK_HEADER_TYPE  header_type;
	    const char 		*header_name;
	};

	/* control type for the control pipe*/
	enum NET_CONTROL_TYPE
	{
	    E_NET_CONTROL_TYPE_INVALID = 0,
	    E_NET_CONTROL_TYPE_CANCEL,
	    E_NET_CONTROL_TYPE_LAST
	};

	/* request to be send to the control pipe */
	struct NET_CONTROL_REQUEST
	{
	    NET_CONTROL_TYPE type;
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

	/** 
	 * @brief init m_socket_fd as a socket and connect to the server.
	 * 
	 * @temporal synchronous, long 
	 */
	MS_STATUS CreateTcpSocket();

	/**
	 * @brief polls on {m_socket_fd, m_control_pipe_read_fd} to see if connect() succeeded.
	 * The function will be called from CreateTcpSocket().
	 * @return  MS_STATUS_OK upon successful connect().
	 *          MS_STATUS_NETWORK_TIMED_OUT if the poll on {m_socket_fd, m_control_pipe_read_fd}
	 *          timed out.
	 *          MS_STATUS_OPERATION_CANCELED if the operation (Open()) was canceled using the m_control_pipe_read_fd.
	 *          MS_STATUS_NETWORK_ERROR if failed to read from the m_control_pipe_read_fd.
	 *          MS_STATUS_ERROR if the poll() failed (0 > poll(...)).
	 * @temporal synchronous, long
	 */
	MS_STATUS WaitForConnect();

	
	/** 
	 * @brief Parse from the url the ip, port & page. 
	 * 
	 * @param url the url of the file to request in the GET request.
	 *            the template of the URL up to WP 1301 must be:
	 *            http://<GateWay_host>:<GateWat_port>/catalog_id
	 * @param ip 
	 * @param port 
	 * @param page 
	 * 
	 * @return 
	 * 
	 * @temporal synchronous, immediate 
	 */
	MS_STATUS ParseUrl(_in_ const char *url, 
			   _out_ char *ip, 
			   _out_ char *port, 
			   _out_ char *page) const;
	
	/** 
	 * @brief recv from the socket until LINE_DELIMIT into the line buffer
	 * 
	 * @param line_buffer 
	 * @param is_end_of_headers true iff the line begin with LINE_DELIMIT 
	 * 
	 * @return 
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 */
	MS_STATUS RecvHttpLine(_out_ char 	*line_buffer, 
			       _out_ XBOOL 	*is_end_of_headers);
	
	/** 
	 * @brief clean  socket from data if needed
	 * 
	 * @param content_length how much data to read from the socket (in bytes) 
	 * 
	 * @return 
	 * 
	 * @temporal synchronous, immediate
	 * @sa 
	 */
	
	MS_STATUS CleanSocket(_in_ XULONG  content_length);

 
	/** 
	 * @brief check if the returned bit-mask of events, returned by poll operation, includes the expected event, or error-events
	 * @pre 
	 * 
	 * @param revents 
	 * @param expected_event 
	 * 
	 * @return XFALSE - if any error event bit is on.
	 *         XTRUE - if the expected event bit is on
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 * @sa 
	 */
	XBOOL IsReceivedExpectedPollEvent(_in_ short revents, 
					  _in_ short expected_event);

	/** 
	 * @brief parse the given response /request line and verify status is ok
	 * 
	 * @param line buffer that contains the status line 
	 * 
	 * @return the status 
	 * 
	 * @temporal synchronous, immediate
	 */
	MS_STATUS ParseStatusLine(_in_ const char *line) const;
	
	/**
	 * @brief parse the given response(!) with more details in compare to ParseStatusLine
	 *
	 * @param line buffer that contains the status line
	 * @param p_response_status the status of the response
	 *
	 * @return MS_STATUS_OK, if the line is a valid HTTP response status line. MS_STATUS_ERROR otherwise
	 *
	 * @temporal synchronous, immediate
	 */
	MS_STATUS ParseResponseStatusLineEx(
	        _in_ const char * line,
	        _out_ MS_STATUS *p_response_status,
		_out_ NETWORK_HEADER *p_header) ;
	

	/** 
	 * @brief class member function to convert a single network header struct into a sting.
	 *        copy class member to the header value (if needed),
 	 *        and call static function ConvertNetworkHeaderToLineHandler.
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

	/** 
	 * @brief static helper function to checks if there is any error 
	 *        or buffer overflow in previous buffer write operation
	 * @param bytes_written return value from buffer write operation
	 * @param buffer_length maximum length of buffer including '\0' termination
	 * 
	 * @return MS_STATUS_OK if no error/overflow else MS_STATUS_ERROR
	 * 
	 * @temporal synchronous, immediate
	 */
    static MS_STATUS CheckBytesWritten(_in_ const int bytes_written,
                                                 _in_ const unsigned int buffer_length);

	/** 
	 * @brief static function to convert a single network header struct into a sting.
 	 *        should be called from class members only via ConvertNetworkHeaderToLine
	 * @param p_header 
	 * @param line 
	 * @param line_length 
	 * 
	 * @return 
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 */
	static MS_STATUS ConvertNetworkHeaderToLineHandler(_in_ const NETWORK_HEADER 	*p_header,
					     _out_ char* 	 	 line,
					     _in_ unsigned int 	         line_length);

	static MS_STATUS ParseTimeSeekRangeHeader(
	    _in_   char          *header_data,
	    _out_ NETWORK_HEADER *p_header);
	static MS_STATUS ConvertNptStringToTimeInMilli(
	    _in_  char          *p_string,
	    _out_ XULONG             *p_time_in_milli);


	static XBOOL IsSpecificHeaderPresent(NET_CONTAINER<NETWORK_HEADER>* p_headers,
											  NETWORK_HEADER_TYPE network_header_type);

	
	/** 
	 * @brief Send entire given buffer, if return ms_status_ok then entire buffer was sent
	 * 
	 * @param buffer a buffer to send from
	 * @param num_bytes_to_send number of bytes to send from this buffer.
	 * @param num_send_bytes this is out param and will hold the actuall num bytes sent. 
	 * @return   send status. 
	 * 
	 * @temporal synchronous, long 
	 */
	MS_STATUS SendBuffer(_in_  const char* 	buffer, 
			     _in_  int 	        num_bytes_to_send,
			     _out_ int*         num_send_bytes);
	
	/** 
	 * @brief recv into the buffer the request number of bytes, 
	 * but it is not guarnted that all buffer will be recv
	 * 
	 * @param buffer a buffer to read into
	 * @param num_bytes_to_recv number of byes to read 
	 * @param recved_bytes actual recved bytes
	 * 
	 * @return MS_STATUS_OK incase of success, timeout or cancel will issue other status.
	 * 
	 * @temporal synchronous, long 
	 */
	MS_STATUS RecvBuffer(_in_ char* 	 buffer, 
			     _in_ int 		 num_bytes_to_recv,
			     _out_ int		*recved_bytes);

	/** 
	 * @brief creates and sends a string of chunk length and chunk extentensions in chunked encoding format
	 * 
	 * @param length length of the next chunk
	 * @param p_net_headers headers to send
	 * 
	 * @return MS_STATUS_K if every thing is fine, error otherwise
	 * 
	 * @temporal synchronous 
	 * @sa 
	 */
	MS_STATUS BuildAndSendChunkedHTTPLengthAndExtentions(_in_ unsigned int 			 length,
							     _in_ NET_CONTAINER<NETWORK_HEADER> *p_net_headers);

        /** 
         * @brief In chunked encoding , teh requironmnet is to send empty chunk and 
         *        identify when the client disconnects by polling on recv. 
         *        in case Recv was called in chunked encoding, we'll use the below method
         * @return status of the operation. 
         * 
         */
        MS_STATUS TerminateSendOperationForChunkEncoding(); 
	
	/************          MEMBERS           *************/
	const  char 	*m_url; 
	char 	 	 m_page[150];
	char             m_request_url_buffer[(size_t)(MS_MAX_HTTP_URL_LEN + 1)]; 

	/* TODO: Even though, we do not support LICENSE header, if server sends a large
	   header, we maybe impacted by this change. Test regarding this */
	char 		 m_recv_line_buffer[MAX_HTTP_REQUEST_LENGTH_WITHOUT_DRM_LICENSE + 1];

	XBOOL 		 m_should_create_socket;
	/* control pipe to pass control msg while polling */
	int 		 m_control_pipe_read_fd;
	int 		 m_control_pipe_write_fd;
	int              m_max_connect_timout;
	/* used so the proper headers will be sent - chunk extension instead of regular HTTP headers and chunk length as well */
	bool             m_is_chunked_encoding_mode;

	char            m_headers_buffer[MAX_HTTP_REQUEST_LENGTH_WITHOUT_DRM_LICENSE + 1];

#if defined(ENABLE_STREAM_TO_NETWORK) || defined(MS_STREAM_EXPORT_FUSION) || defined (ENABLE_HTTP_SERVER_SIMULATOR)
	/* handle to the connection entry in the HTTPSERVER.
	 * This member is optional and will be set and use only if the object
	 * was built using the appropriate constructor */
	HTTPSERVER_API_Connection_t   m_httpserver_handle;
#endif
	
	static MappedHeader MappingHeaders[];
    };
    
};
#endif /* _cplusplus_ */

#ifdef __cplusplus
extern "C"
{
#endif /* __cplusplus */

#if defined (MS_STREAM_EXPORT_FUSION) ||defined (ENABLE_STREAM_TO_NETWORK)
/*
void HTTPSendInfoAndClose(
    HTTPSERVER_API_Connection_t http_server_conn_handle, 
    int 			socket,
    NET_CONTAINER<MSCPP::NET_LAYER::NETWORK_HEADER> *p_headers);

void HTTPSendErrorAndClose(
    HTTPSERVER_API_Connection_t http_server_conn_handle, 
    int 			socket,
    MS_STATUS 			ms_error_status);
*/
#endif

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* _HTTP_NET_LAYER_HPP_ */
