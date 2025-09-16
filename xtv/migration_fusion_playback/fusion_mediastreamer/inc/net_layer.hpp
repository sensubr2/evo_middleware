/*****************************************************************************\
  Copyright (C) 2011  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:

    
\*****************************************************************************/

#ifndef _NET_LAYER_HPP_
#define _NET_LAYER_HPP_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include "ms_utils.hpp"
#include "event_mgr.hpp"

#ifdef __cplusplus
extern "C" 
{
#endif
/* includes of c header files */ 
#include "ms.h" 		/* for MS_STATUS */
#include "thread_pool.h"
#include "ms_types.h"
#ifdef __cplusplus
}
#endif
/* includes of cpp header files */

#ifdef __cplusplus
#include "net_container.hpp"
#include "trace_association.hpp"
#endif
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define MAX_SET_OPT_ENTRIES 10

/* the drm license header is the bigest header we have today.
   DRM_CLIENT_LICENSE_INFO_LEN*2 +1 --> because of the conversion of the header 
   to hex ascii string each byte is converted to 2 bytes + 256 for the 
   header name */
#define MAX_HEADER_LENGTH (DRM_CLIENT_LICENSE_INFO_LEN*2 +1 +256)  

/* Use this value when you know that you're not dealing with DRM license blob. */
/* TODO: Not sure what the length of next largest header would be. So to be
	safe, we are setting it to the value previously used before license size 
	increase from 2048 to 4096 bytes. This will be correctly updated with WP3288 */
#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
#define MAX_HEADER_LENGTH_WITHOUT_DRM_LICENSE (2048U*2 + 1 + 256)
#else
#define MAX_HEADER_LENGTH_WITHOUT_DRM_LICENSE (32U*2 + 1 + 256)
#endif

#define MAX_CONTENT_INFO_LEN 150

#define MAX_RANGE_HEADER_STRING_LENGTH 64

/*****************************************************************************\

  \Class
\*****************************************************************************/
#ifdef __cplusplus
namespace MSCPP
{
    
    class NET_LAYER : public TRACE_ASSOCIATION, private virtual NonCopyable
    {
    public:

	/* type of the clbk to the client */
	enum NET_NFY_INFO_TYPE
	{
	    E_NET_NFY_TYPE_INVALID = 0,
	    E_NET_NFY_TYPE_OPEN_DONE,
	    E_NET_NFY_TYPE_RECV_HEADERS_DONE,
	    E_NET_NFY_TYPE_SEND_HEADERS_DONE,
	    E_NET_NFY_TYPE_SEND_RECV_HEADERS_DONE,
	    E_NET_NFY_TYPE_RECV_DONE,
	    E_NET_NFY_TYPE_SEND_DONE,
	    E_NET_NFY_TYPE_SET_OPT_DONE,
	    E_NET_NFY_TYPE_CANCEL_DONE,
	    E_NET_NFY_TYPE_CLOSE_DONE,
	    E_NET_NFY_TYPE_ERROR,
	    E_NET_NFY_TYPE_LAST,
	};
	
	/* info to be sent to the client in the callback function  (on the even manager thread)*/
	struct NET_NFY_INFO
	{
	    NET_NFY_INFO_TYPE 	 tag;   /* indication for the user about the type of the clbk */
	    void		*p_user_data;
	    MS_STATUS   	 ms_status;   
	    unsigned int  	 actual_size;	/* incase of data operation will be bytes */
	    XBOOL                is_eof; /* incase recv resulted in EOF */
	};
	
	class NETWORK_CHUNK
	{
	public:
	    /*************        DEFINTIONS         *************/
	    
	    /** 
	     * @brief class constructor
	     */
	    NETWORK_CHUNK();
	    
	    /** 
	     * @brief copy constructor which perform shallow copy 
	     * 
	     * @param p_other 
	     * 
	     * @temporal synchronous, immediate 
	     */
	    NETWORK_CHUNK(const NETWORK_CHUNK &p_other);

	    /** 
	     * @brief operator= implementation which perform shallow copy 
	     * 
	     * @param p_other 
	     * 
	     * @temporal synchronous, immediate
	     */
	    void operator=(const NETWORK_CHUNK &p_other);
	    
	    /** 
	     * @brief class destructor
	     * 
	     */
	    virtual ~NETWORK_CHUNK();	
	    
	    /** 
	     * @brief check if the given p_other is equal to this
	     * 
	     * @param p_other param to compare against 
	     * 
	     * @return iff equal return XTRUE
	     * 
	     * @temporal synchronous, immediate
	     */
	    XBOOL IsEqual(_in_ const NETWORK_CHUNK *p_other) const;
	    /** 
	     * @brief return a string representation of the chunk
	     * 
	     * @return a string representation of the chunk
	     * 
	     * @temporal synchronous, immediate
	     */
	    const char*  ToString() const;		

	    /************          MEMBERS           *************/

	    char 	*m_p_buff;
	    int 	 m_buff_length; 


	};
 
	enum NETWORK_HEADER_TYPE
	{
	    E_NETWORK_HEADER_INVALID,
	    E_NETWORK_HEADER_RANGE,
	    E_NETWORK_HEADER_CONTENT_LENGTH,
	    E_NETWORK_HEADER_DRM_IV,
	    E_NETWORK_HEADER_DRM_LICENSE,
	    E_NETWORK_HEADER_DRM_SUB_LICENSE,
	    E_NETWORK_HEADER_DRM_DTCP_HEADER,
	    E_NETWORK_HEADER_CONNECTION_TYPE,
	    E_NETWORK_HEADER_MS_PROTOCOL_VERSION,
	    E_NETWORK_HEADER_CM_CONNECTION,
	    E_NETWORK_HEADER_SYNC_NUM,
	    E_NETWORK_HEADER_SPEED,
	    E_NETWORK_HEADER_IS_IFRAME,
	    E_NETWORK_HEADER_IFRAME_INTERVAL,
	    E_NETWORK_HEADER_FLUSH,
	    E_NETWORK_HEADER_GET_POSITION_METHOD,
	    E_NETWORK_HEADER_POSITION_RETRIVED,
	    E_NETWORK_HEADER_RESPONSE,
	    E_NETWORK_HEADER_REQUEST,
	    E_NETWORK_HEADER_RESULT_STATUS,
	    E_NETWORK_HEADER_COMMAND_TYPE,
	    E_NETWORK_HEADER_CONCRETE_COMMAND_REQ_TYPE,
	    E_NETWORK_HEADER_REDIRECTED_URL,
	    E_NETWORK_HEADER_HTTP_CALLBACK_IDENTIFIER,
	    E_NETWORK_HEADER_STREAMING_MODE,
	    E_NETWORK_HEADER_CLIENT_JITTER,
	    E_NETWORK_HEADER_MS_KEEP_ALIVE,	   
	    E_NETWORK_HEADER_CLIENT_BUFFER,
	    E_NETWORK_HEADER_CHUNKED_ENCODING,
	    E_NETWORK_HEADER_REQUEST_URL,
	    E_NETWORK_HEADER_GET_AVAILABLE_SEEK_RANGE,
	    E_NETWORK_HEADER_AVAILABLE_SEEK_RANGE,
	    E_NETWORK_HEADER_TIME_SEEK_RANGE,
	    E_NETWORK_HEADER_CONNECTION_CLOSE,
	    E_NETWORK_HEADER_CONTENT_TYPE,
	    E_NETWORK_HEADER_GET_CONTENT_FEATURES,
	    E_NETWORK_HEADER_CONTENT_FEATURES,
	    E_NETWORK_HEADER_PLAY_SPEED,
	    E_NETWORK_HEADER_FRAME_RATE_IN_TRICK_MODE,
	    E_NETWORK_HEADER_APP_INFO,
	    E_NETWORK_HEADER_HOST,
	    E_NETWORK_HEADER_ACCEPT,
	    E_NETWORK_HEADER_TRANSCODE_GROWING,
	    E_NETWORK_HEADER_LAST
	};

	enum NETWORK_HEADER_REQUEST_TYPE
	{
	    E_NETWORK_HEADER_REQUEST_TYPE_INVALID = 0,
	    E_NETWORK_HEADER_REQUEST_TYPE_GET,
	    E_NETWORK_HEADER_REQUEST_TYPE_HEAD,
	    E_NETWORK_HEADER_REQUEST_TYPE_POST,
	    E_NETWORK_HEADER_REQUEST_TYPE_PUT,	    
	    E_NETWORK_HEADER_REQUEST_TYPE_DELETE,
	    E_NETWORK_HEADER_REQUEST_TYPE_TRACE,
	    E_NETWORK_HEADER_REQUEST_TYPE_OPTIONS,
	    E_NETWORK_HEADER_REQUEST_TYPE_CONNECT,
	    E_NETWORK_HEADER_REQUEST_TYPE_PATCH,
	    E_NETWORK_HEADER_REQUEST_TYPE_LAST
	};
	
	struct NETWORK_HEADER_REQUEST_INFO
	{
	    NETWORK_HEADER_REQUEST_TYPE type;
	    char                        *m_p_request_url;
	};

	
	/* struct to be used by any header type which include 
	   a buffer to be included in the network header itself (e.g. drm_license, drm_i)*/
	struct HEADER_BUFFER
	{
	    char 	*p_buf;
	    uint32_t 	 length;
	};
	
	class NETWORK_HEADER
	{
	public:
	    /*************        DEFINTIONS         *************/
	    
	    /** 
	     * @brief class constructor
	     */
	    NETWORK_HEADER();
	    
	    /** 
	     * @brief copy constructor which perform shallow copy 
	     * 
	     * @param p_other 
	     * 
	     * @temporal synchronous, immediate 
	     */
	    NETWORK_HEADER(const NETWORK_HEADER &p_other);

	    /** 
	     * @brief operator= implementation which perform shallow copy 
	     * 
	     * @param p_other 
	     * 
	     * @temporal synchronous, immediate
	     */
	    void operator=(const NETWORK_HEADER &p_other);
	    
	    /** 
	     * @brief class destructor
	     * 
	     */
	    virtual ~NETWORK_HEADER();	
	    
	    /** 
	     * @brief check if the given p_other is from the same header type
	     * 
	     * @param p_other param to compare against 
	     * 
	     * @return iff equal return XTRUE
	     * 
	     * @temporal synchronous, immediate
	     */
	    XBOOL IsEqual(_in_ const NETWORK_HEADER *p_other) const;
	    
	    /** 
	     * @brief return a string representation of the header 
	     * 
	     * @return a string representation of the header 
	     * 
	     * @temporal synchronous, immediate
	     */
	    const char*  ToString() const;	  

/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
	    /** 
	     * @brief return a string representation of the header and header value
	     * 
	     *@_outparam char* a string representation of header and value
	     *   
	     * @temporal synchronous, immediate
	     */
	    void  PrintHeader() const;

	    
#endif

	    /************          MEMBERS           *************/

	    struct RANGE  
	    {
		XULONG  start_time_milli;
		XULONG  end_time_milli;
	    };	
	    struct AVAILABLE_RANGE_INFO   /* for E_NETWORK_HEADER_AVAILABLE_SEEK_RANGE */
	    {
		int    mode; /*will denote the value for the mode-flag and 
			       corresponding Limited Random Access Data 
			       Availability Mode. For services (live), this 
			       will be 0 and for recordings (playback) this will 
			       be 1.  */
		RANGE   range;
	    };	
	    struct TIME_SEEK_RANGE_INFO   /* for E_NETWORK_HEADER_TIME_SEEK_RANGE */
	    {
		int    is_close; /* indicate whether the requested range is open 
				    (till eof - so range.end_second should be 
				    ignored) or not */
		RANGE   range;
	    };	

	    struct REQUEST_INFO   /* for E_NETWORK_HEADER_REQUEST */
	    {
		const char*   page;
		const char*   ip;
		const char*   port;
	    };	

	    
	    enum SEND_MODE
	    {
		E_SEND_MODE_INVALID,
		E_SEND_MODE_RESPONSE,
		E_SEND_MODE_CHUNK_EXTENSION,
		E_SEND_MODE_LAST,
	    };
	
	    enum TUNE_TO_TYPE
	    {
		E_TUNE_TO_TYPE_INVALID,
		E_TUNE_TO_TYPE_POS,
		E_TUNE_TO_TYPE_LIVE,
		E_TUNE_TO_TYPE_LAST
	    };
	    
	    /* in case of PMT change, the GW needs to inform the client with the TuneTo information
	       which tells the client to what position it should seek to.
	       in case of pmt change while streaming live content, the TuneTo value will be 'live' string.
	       in other cases, it will be position value.
	    */
	    struct TUNE_TO_INFO
	    {
		TUNE_TO_TYPE     type; 		
		XULONG           pos_in_sec; /* pos value in case of E_TUNE_TO_TYPE_POS */
	    };
		
	    struct APP_INFO       /* for E_NETWORK_HEADER_APP_INFO  */
	    {
		char  cds_id[MAX_CDS_ID_LENGTH+1];
		char  public_uri[MAX_PUBLIC_URI_LENGTH+1];
		char  rating[MAX_APP_INFO_RATING+1];
		TUNE_TO_INFO tune_to_info;
	    };

	    NETWORK_HEADER_TYPE m_type;
	    union
	    {
 		NETWORK_HEADER_REQUEST_INFO      m_request_info; 		
/* must be null terminated (user responsability) */
		char    		 	 m_range[MAX_RANGE_HEADER_STRING_LENGTH + 1];
		XULONG                           m_content_length;
		int				 m_cm_connection;
		XI64				 m_pts;
		XLONG				 m_speed;
		XBOOL				 m_should_flush;
		XBOOL				 m_is_key_frame;
		int				 m_key_frame_display_interval;
		NETWORK_CONNECTION_CHANNEL_TYPE  m_connection_type; 
		HEADER_BUFFER			 m_drm_sub_license; 
		HEADER_BUFFER			 m_drm_license;	  
		HEADER_BUFFER			 m_drm_iv;		  
		HEADER_BUFFER                    m_drm_dtcp_header;
		NETWORK_PROTOCOL_VERSION 	 m_protocol_version;
		int     		 	 m_sync_num;
		char    			*m_p_url;
		MS_STATUS 		 	 m_response_status;
		MS_STATUS 		 	 m_result_status;
		COMMAND_TYPE		 	 m_command_type;
		CONCRETE_COMMAND_COMPLETED_TYPE  m_concrete_command_complete_type;
		GET_POSITION_METHOD 		 m_get_pos_method;
		STREAMING_MODE                   m_streaming_mode;
		int                              m_client_jitter;
		int                              m_http_callback_identifier;
		XBOOL                            m_keep_alive;
		XLONG 				m_client_buffer_size; 		
		AVAILABLE_RANGE_INFO 		m_available_range; 
		TIME_SEEK_RANGE_INFO 		m_time_seek_range; 
		REQUEST_INFO 		        m_request; 	
		APP_INFO                                            m_app_info;
		char                            m_content_type[MAX_CONTENT_INFO_LEN + 1];
		char                            m_content_features[MAX_CONTENT_INFO_LEN + 1];
		int                             m_iframe_rate_in_second;
		int                             m_is_growing_source;
	    }u;

     	    SEND_MODE    send_mode;     /* Some headers can be sent both in response 
     	                                 * and chunk extension. */
	protected:
	    
	    /*************        DEFINTIONS         *************/
	    
	    /************      VIRTUAL METHODS       *************/
	    
	    /*************         METHODS           *************/
	    
	    /************          MEMBERS           *************/
	    
	private:
	    /*************        DEFINTIONS         *************/
	    /* @tbd do we want the macro ? the container uses the ccotr to insert it into the array.*/
/* 	    PREVENT_ASSIGN_OPERATOR_AND_CCTOR(NETWORK_HEADER); */
	    
	    /************      VIRTUAL METHODS       *************/
	    /*************         METHODS           *************/
	    /************          MEMBERS           *************/
    
	};
	
	/* this enum shold be used as a value to the 
	   E_NET_SET_OPT_TYPE_STREAMING_TYPE option */
	typedef enum _NET_LAYER_STREAMING_TYPE
	{
	    NET_STREAMING_TYPE_INVALID,
	    NET_STREAMING_TYPE_PDL,
	    NET_STREAMING_TYPE_ABR_RECORD,
	    NET_STREAMING_TYPE_ABR_PLAY,
	    NET_STREAMING_TYPE_ABR_PLAY_RECORD,
	    NET_STREAMING_TYPE_TS_STREAMING,
	    NET_STREAMING_TYPE_NON_TS_SREAMING,
	    NET_STREAMING_TYPE_LAST
	}NET_LAYER_STREAMING_TYPE;

	enum NET_SET_OPT_TYPE
	{
	    E_NET_SET_OPT_TYPE_INVALID,
	    E_NET_SET_OPT_TYPE_URL,
	    E_NET_SET_OPT_TYPE_RANGE,
	    E_NET_SET_OPT_TYPE_NET_JITTER,
	    E_NET_SET_OPT_TYPE_SEND_RECV_TIMEOUT,
	    E_NET_SET_OPT_TYPE_OBJ_ACQ_TIMEOUT,
	    E_NET_SET_OPT_TYPE_STREAMING_TYPE, /* needed for HTTP priority in FLM */
	    E_NET_SET_OPT_TYPE_CONNECTION_EST_TIMEOUT,
	    E_NET_SET_OPT_TYPE_MULTICAST_ADDRS,
	    E_NET_SET_OPT_TYPE_CHUNKED_ENCODING,
	    E_NET_SET_OPT_TYPE_SOCKET_PRIORITY,
	    E_NET_SET_OPT_TYPE_LAST
	};
	
	struct NET_SET_OPT_ENTRY
	{
	    NET_SET_OPT_TYPE  type;
	    void*             value;
	};
	
	enum SOCKET_PRIORITY
	{	
	    SOCKET_PRIORITY_INVALID,
	    SOCKET_PRIORITY_DEFAULT,
	    SOCKET_PRIORITY_AV,
	    SOCKET_PRIORITY_LAST
	};


	enum NET_GET_OPT_TYPE
	{
	    E_NET_GET_OPT_TYPE_INVALID,
	    E_NET_GET_OPT_TYPE_RCC_SETTINGS,
	    E_NET_GET_OPT_TYPE_LAST
	};

	struct NET_RCC_SETTINGS
	{
	    bool is_rcc_enabled;
	    bool is_fastfill_enabled;
	};

	struct NET_GET_OPT_ENTRY
	{
	    NET_GET_OPT_TYPE type;
	    union
	    {
		NET_RCC_SETTINGS rcc_settings;
	    }u;
	};


	/* singnature of the clbk function of this object */
	typedef void (*NET_NFY_FUNC)(NET_NFY_INFO *p_info);
	
 	/*************        DEFINTIONS         *************/
	/************      VIRTUAL METHODS       *************/
	virtual int GetQuantumSize() = 0;

	/**
	 * @brief preparing the connection
	 * 
	 * 
	 * @temporal asynchronous, long
	 */
	virtual void Open();

	/** 
	 * @brief send the given headers
	 * 
	 * @param p_headers array of headers to send 
	 * (it safe to use the pointer as it a member of the calller)
	 * 
	 * @temporal asynchronous, long 
	 */
	virtual void Send(_in_ NET_CONTAINER<NETWORK_HEADER> 	*p_headers);

	/** 
	 * @brief recv header from socket and set headers in p_headers
	 * 
	 * @param p_headers a container pointer to set the recv headers
	 * 
	 * @temporal asynchronous, long 
	 */
	virtual void Recv(_out_ NET_CONTAINER<NETWORK_HEADER> 	*p_headers);

	/** 
	 * @brief send the given headers, and then start recv operation
	 * 
	 * @param p_headers array of headers to send 
	 * (it safe to use the pointer as it a member of the calller)
	 * 
	 * @temporal asynchronous, long 
	 */
	virtual void SendAndRecv(_in_out_ NET_CONTAINER<NETWORK_HEADER> 	*p_headers);

	/** 
	 * @brief request to send data to the net.
	 * 
	 * @param p_net_chunks a container pointer that holw the data to send 
	 * 
	 * @temporal asynchronous, long 
	 */
	virtual void Send(_in_ NET_CONTAINER<NETWORK_CHUNK> 	*p_net_chunks);

	/** 
	 * @brief request to recv data form the network.
	 * 
	 * @param p_net_chunks a container pointer to  oinetrs and length of data to recv from the network.
	 * 
	 * @temporal asynchronous, long 
	 */
	virtual void Recv(_in_ NET_CONTAINER<NETWORK_CHUNK> 	*p_net_chunks);
	       
	/** 
	 * @brief request to send headers and chunks
	 * @pre 
	 * 
	 *@param p_headers  array of headers to send 
	 * (it safe to use the pointer as it a member of the calller)
	 * @param p_net_chunks  a container pointer that holw the data to send 
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 * @sa 
	 */
	virtual void SendHeadersAndChunks( _in_ NET_CONTAINER<NETWORK_HEADER> 	*p_headers,
					   _in_ NET_CONTAINER<NETWORK_CHUNK> 	*p_net_chunks);
	/** 
	 * @brief 

	 * @param p_set_opt_list pointer to a list of Setopt entries (each member includes type and value to set) 
	 * @param list_num_entries num of entries in the list a bove
	 * @temporal asynchronous, called on the caller thread	 * 
	 * 
	 */
	virtual void SetOpt(_in_ NET_SET_OPT_ENTRY  	*p_set_opt_list,
			    _in_ int 		 	 list_num_entries);

	/** 
	 * @brief 
	 * @param p_get_opt_list pointer to a list of Getopt entries (each member includes type and value to set) 
	 * @param list_num_entries num of entries in the list a bove
	 * @temporal synchronous, called on the caller thread	 * 
	 * 
	 */
	virtual MS_STATUS GetOpt(_in_  NET_GET_OPT_TYPE   type,
				 _out_ NET_GET_OPT_ENTRY *p_get_opt);

	/** 
	 * @brief request to cancel the current active operation
	 * 
	 * @temporal asynchronous, immediate/long 
	 */
	virtual void Cancel(void);

	/** 
	 * @brief request to close the connection
	 * 
	 * @temporal asynchronous, long 
	 */
	virtual void Close(void);

	/** 
	 * @brief returns the net layer buffer that keeps urls.
	 *        
	 * 
	 * @temporal synchronous, short
	 */
	virtual char * GetRequestUrlBuffer(void); 


	/*************         METHODS           *************/

	/** 
	 * @brief class constructor
	 * 
	 * @param p_clbk_func calback function of the user to be called once any operation is done
	 * @param p_user_data GIGO of the client to be returned in the callback  
	 * @param p_parent    trace association (connection context) object of creator
	 * 
	 * @temporal synchronous, immediate 
	 * @sa 
	 */
	NET_LAYER(_in_ NET_NFY_FUNC   	 p_clbk_func,
		  _in_ void             *p_user_data,
		  _in_ TRACE_ASSOCIATION *p_parent);

	/** 
	 * @brief class constructor
	 * 
	 * @param socket_fd 
	 * @param p_clbk_func calback function of the user to be called once any operation is done
	 * @param p_user_data GIGO of the client to be returned in the callback  
	 * @param p_parent    trace association (connection context) object of creator
	 * 
	 * @temporal synchronous, immediate 
	 */
	NET_LAYER(_in_ int    		 socket_fd,
		  _in_ NET_NFY_FUNC   	 p_clbk_func,
		  _in_ void             *p_user_data,
		  _in_ TRACE_ASSOCIATION *p_parent);

	/** 
	 * @brief class destructor
	 * 
	 */
	virtual ~NET_LAYER();	

	/** 
	 * @brief Sets the timeout for the next send or recv commands 
	 * 
	 * @param timeout 
	 * 
	 * @temporal synchronous, immediate 
	 * @sa 
	 */
	void SetSendRecvTimeout(_in_ int   timeout);

	/** 
	 * @brief Set a new callback function
	 * 
	 * @param p_clbk_func calback function of the user to be called once any operation is done
	 * 
	 * @temporal synchronous, immediate 
	 * @sa 
	 */
	void ResetCallbackFunc(_in_ NET_NFY_FUNC  p_clbk_func, 
			       _in_ void          *p_user_data);		

	/************          MEMBERS           *************/

    protected:

	/*************        DEFINTIONS         *************/
	
	/* type of the operation for the server */
        /* TBD : this enum can move to private section, need to move also function SwitchToNetworkThread to private. */
	enum NET_LAYER_OP_TYPE
	{
	    E_NET_OP_TYPE_INVALID = 0,
	    E_NET_OP_TYPE_OPEN,
	    E_NET_OP_TYPE_RECV_HEADERS,
	    E_NET_OP_TYPE_SEND_HEADERS,
	    E_NET_OP_TYPE_SEND_RECV_HEADERS,
	    E_NET_OP_TYPE_RECV_DATA,
	    E_NET_OP_TYPE_SEND_DATA,
	    E_NET_OP_TYPE_SEND_HEADERS_AND_DATA,
	    E_NET_OP_TYPE_SET_OPT,
	    E_NET_OP_TYPE_CANCEL,
	    E_NET_OP_TYPE_CLOSE,
	    E_NET_OP_TYPE_LAST
	};


	/* forward declaration to avoid the loop between NET_ASYNC_HANDLE_FUNC & NETWORK_REQUEST */
	struct NETWORK_REQUEST;
	
	/* singnature of the async handle function from the concrete to the base class */
	typedef void (NET_LAYER::*NET_ASYNC_HANDLE_FUNC)(NETWORK_REQUEST  *p_req);

	/* Request to send to the thread pool slave thread (CallNfyFunc) to perform the needed operation */
	struct NETWORK_REQUEST
	{
	    NET_ASYNC_HANDLE_FUNC 	 p_func;
	    int				 array_size;

	    NET_CONTAINER<NETWORK_CHUNK>    *p_net_chunks;
	    NET_CONTAINER<NETWORK_HEADER>    *p_net_headers;
	    NET_SET_OPT_ENTRY	 	 set_opt_entries[MAX_SET_OPT_ENTRIES];
	    
	    NETWORK_REQUEST():p_func(0),array_size(0),p_net_chunks(NULL),p_net_headers(NULL){}
	};    


	/************      VIRTUAL METHODS       *************/
	/* pure virtual functions which handles the operation request - 
	   all these should be implemented by the derived class only*/ 
	virtual MS_STATUS DoOpen() ;
	
	virtual MS_STATUS DoSetOpt(_in_ NET_SET_OPT_ENTRY  	*p_set_opt_list,
				   _in_ int 	         list_num_entries) ;
	
	virtual MS_STATUS DoSend(_in_ NET_CONTAINER<NETWORK_HEADER> *p_headers) ;    
	
	virtual MS_STATUS DoRecv(_out_ NET_CONTAINER<NETWORK_HEADER>  	*p_headers) ;    

	virtual MS_STATUS DoSend(_in_ NET_CONTAINER<NETWORK_CHUNK> 	*p_net_chunks,
				 _out_ unsigned int 			*p_actual_bytes) ;

	virtual MS_STATUS DoRecv(_in_ NET_CONTAINER<NETWORK_CHUNK>  	*p_net_chunks,
				 _out_ unsigned int 			*p_actual_bytes,
				 _out_ XBOOL             		*p_is_eof) ; 
	
	virtual MS_STATUS DoSendHeadersAndChunks( _in_ NET_CONTAINER<NETWORK_HEADER> 	*p_headers,
						  _in_ NET_CONTAINER<NETWORK_CHUNK> 	*p_net_chunks,
						  _out_ unsigned int 			*p_actual_bytes);
	
	virtual MS_STATUS DoCancel() ;

	virtual MS_STATUS DoClose() ;
	
	/** 
	 * @brief helper function for the concrete class to switch context to network thread using the thread poll mechanizem.
	 * 
	 * @param p_req 
	 * 
	 * @temporal synchronous, immediate 
	 */
	virtual void SwitchToNetworkThread(_in_ NETWORK_REQUEST *p_req, _in_ NET_LAYER_OP_TYPE op_type);

	/*************         METHODS           *************/

	/* these function are passed as pointer of NET_ASYNC_HANDLE_FUNC inside NETWORK_REQUEST */
	void HandleAsyncOpen(_in_ NETWORK_REQUEST  *p_req);
	void HandleAsyncSetOpt(_in_ NETWORK_REQUEST *p_req);
	void HandleAsyncSendHeaders(_in_ NETWORK_REQUEST  *p_req);
	void HandleAsyncRecvHeaders(_in_ NETWORK_REQUEST *p_req);
	void HandleAsyncSendAndRecvHeaders(_in_ NETWORK_REQUEST *p_req);
	void HandleAsyncRecvData(_in_ NETWORK_REQUEST *p_req);
	void HandleAsyncSendData(_in_ NETWORK_REQUEST  *p_req);
	void HandleAsyncSendHeadersAndData(_in_ NETWORK_REQUEST *p_req);
	
	void HandleAsyncCancel(_in_ NETWORK_REQUEST  *p_req);
	void HandleAsyncClose(_in_ NETWORK_REQUEST  *p_req);
	/* This event comming from the concrete */
	void HandleAsynNotifyError(MS_STATUS ms_status) ; 

	/** 
	 * @brief helper function for the concrete class to switch context to event mgr when it finish the operation
	 * 
	 * @param p_net_response the response to be send to the net layer user 
	 * 
	 * @temporal synchronous, immediate 
	 */
	void SwitchToEventMgrThreadAndNotifyOperationDone(_in_ NET_NFY_INFO *p_net_response);

	/** 
	 * @brief  callback from the thread pool on the context of a slave thread to perform any operation
	 * 
	 * @param nfy_data - msg from the type of the thread pool. includes the specific msg of the network object
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 */
	static void NetThreadPoolCallback(_in_ THREAD_POOL_NFY_DATA nfy_data);
	
	/** 
	 * @brief returns a string representation of the given operation
	 * 
	 * @param op The net Layer operation type
	 * 
	 * @return a string representation of the given operation
	 * 
	 * @temporal synchronous, immediate
	 */
	const char* NetLayerOperationToString(_in_ NET_LAYER_OP_TYPE op);	


	void NotifyOperationDone(_in_ NET_NFY_INFO *p_net_response);


	/************          MEMBERS           *************/

	char    	 m_ip[128];
	char    	 m_port[PORT_LEN];
	int     	 m_socket_fd;	/*  socket FD */
	XBOOL  		 m_is_valid;  /* indicates if we're in active recv now,
					 this flag wll be unset when getting a Cancel request */   
	XBOOL        m_is_redirected;  /* indicates if we have received a redirection header - will stop us from reading the body of the response */

	int    		 m_send_recv_timeout;	/* timout for recv commands */      
	void        	*m_p_user_data;	/* GIGO user data to return to the client after the recv operation is done */
	NET_NFY_FUNC     m_p_nfy_func;	/* callback to the user after the operation is done */  

    private:
	/*************        DEFINTIONS         *************/

	/************      VIRTUAL METHODS       *************/

	/*************         METHODS           *************/

	/** 
	 * @brief Callback from the event manager after the switch to its context
	 * 
	 * @param nfy_data - msg from the type of the event manager. includes the specific msg of the network object
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 */
	static void NetEventMgrCallback(_in_ EVENTMGR_NFY_DATA nfy_data); 

	/************          MEMBERS           *************/
	    
    };
};
#endif   /* _cplusplus_ */
#endif /* _NET_LAYER_HPP_ */
