/*****************************************************************************\
  Copyright (C) 2011  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:

command handler hold the net_layer (and therefor the socket) for command channel.
it also provide switching from command type into header containers.


assumption:
1. one command at a time (there are no 2 commands in the same request/response)
2. all cb function should exist and the command handler can call them (they can be implamnted as NULL objects)
3. 


open question:
2. does command handler allways work with http net layer, 
or it should query some variable to deiced what to do?
3. do we want first header to be command type?? in string?
4. what should be the value for command that don't need values?

\*****************************************************************************/

#ifndef _COMMAND_HANDLER_HPP_
#define _COMMAND_HANDLER_HPP_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

#ifdef __cplusplus
extern "C" 
{
#endif
 /* includes of c header files */ 
#include "ms_xdebug.h" /* for Commandtypetostring*/
#include "ms_types.h"
#include "timer.hpp"   /* for the TIMER object */
#ifdef ENABLE_STREAM_TO_NETWORK /* ENABLE_EVOLUTION_TRANSCODING */
#include "httpserver_api.h"
#endif /* ENABLE_STREAM_TO_NETWORK */ /* ENABLEEVOLUTION_TRANSCODING */

#ifdef __cplusplus
}
#endif
/* includes of cpp header files */
#include "net_container.hpp"
#include "net_layer.hpp"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#ifdef __cplusplus
namespace MSCPP
{
#endif

struct NET_COMMAND_SET_SPEED_PARAMS
{
    XLONG   	speed;       /* speed where positive values are forward and negative are
				for reverse direction of play (i.e. 1000 is normal play, 
				-2000 is reverse at double speed)*/
    XBOOL 	should_flush;
    XBOOL    	is_key_frame;   /* is the speed to be treated as key frame mode */
    int      	key_frame_display_interval;  /* in key frame mode, the amount of time each key frame 
						should be displayed */
    int      	sync_num;  	/* sync number of the command, to enable data and command synchronization in the client side */
};

struct NET_COMMAND_GET_POSITION_PARAMS
{
    GET_POSITION_METHOD method;
};

struct NET_COMMAND_POSITION_RETRIVED_PARAMS
{
    XI64 	position_value;
    MS_STATUS 	result;
};

struct NET_COMMAND_FLUSH_PARAMS
{
    int sync_num;  /* sync number of the command, to enable data and command synchronization in the client side */
};

struct NET_COMMAND_ESTABLISH_CONNECTION_PARAMS
{
    XULONG cm_connection_id;
    int http_callback_identifier;
};

struct NET_COMMAND_COMPLEATED_PARAMS
{
    CONCRETE_COMMAND_COMPLETED_TYPE 	concrete_command_complete_type;
    MS_STATUS 				result;
    uint32_t 				jitter_set_on_client; /*used only when receiving command complete on set streaming type */
    XLONG 				client_buffer_size;   /*used only when receiving command complete on set streaming type */
};

typedef struct _NET_COMMAND_SET_STREAMING_MODE_PARAMS
{
    STREAMING_MODE streaming_mode;

}NET_COMMAND_SET_STREAMING_MODE_PARAMS; 

struct COMMAND_PARAMS
{
    COMMAND_TYPE type;
    union 
    {
	NET_COMMAND_SET_SPEED_PARAMS 		set_speed_params;
	NET_COMMAND_GET_POSITION_PARAMS 	get_position_params;
	NET_COMMAND_POSITION_RETRIVED_PARAMS 	pos_retrived_params;
	NET_COMMAND_FLUSH_PARAMS                flush_params;
	NET_COMMAND_ESTABLISH_CONNECTION_PARAMS establish_connection_params;
	NET_COMMAND_COMPLEATED_PARAMS 		command_compleated_params;
	NET_COMMAND_SET_STREAMING_MODE_PARAMS   set_streaming_mode_params;
    }u;
};

/* command_handler cb */
typedef void (*COMMAND_RECEIVED_CB)(_in_ void        	*p_user_data,
				    _in_ COMMAND_PARAMS  command_params);

typedef void (*COMMAND_OPENED_CB)(_in_ void        	*p_user_data,
				  _in_ MS_STATUS  	 ms_status);

typedef void (*COMMAND_ERROR_CB)(_in_ void        	*p_user_data,
				 _in_ MS_STATUS  	 ms_status);
#ifdef __cplusplus

/*****************************************************************************\
  \Class
\*****************************************************************************/
    class COMMAND_HANDLER : public TRACE_ASSOCIATION, private virtual NonCopyable
    {
    public:

 	/*************        DEFINTIONS         *************/
	/************      VIRTUAL METHODS       *************/
	/*************         METHODS           *************/

	/** 
	 * @brief class constructor
	 * 
	 */
#ifdef ENABLE_STREAM_TO_NETWORK
	COMMAND_HANDLER(_in_ int    		 	 socket_fd,
			_in_ HTTPSERVER_API_Connection_t http_server_handle,
			_in_ NETWORK_LAYER_TYPE 	 network_layer_type,
			_in_ COMMAND_OPENED_CB 		 open_cb,
			_in_ COMMAND_OPENED_CB 		 close_cb,
			_in_ COMMAND_ERROR_CB 		 error_cb,
			_in_ COMMAND_RECEIVED_CB	 cb,
			_in_ XBOOL                       block_on_recv,
			_in_ void             		*p_user_data,
			_in_ TRACE_ASSOCIATION          *p_parent);

	/** 
	 * @brief As part of recovery from network problem, the client might reconnect after a disconnection.
	 *        In this case, the command-handler object on the GW can be re-used, by only replacing the network-layer inside it.
	 * @pre 
	 * 
	 * @param socket_fd 
	 * @param http_server_handle 
	 * @param network_layer_type
	 * 
	 * @return 
	 * 
	 * @temporal synchronous, immediate 
	 * @sa 
	 */
	MS_STATUS ResetConnection(_in_ int    		 	 socket_fd,
				  _in_ HTTPSERVER_API_Connection_t http_server_handle,
				  _in_ NETWORK_LAYER_TYPE 	 network_layer_type);

#endif

	COMMAND_HANDLER(_in_ const char      		*url,
			_in_ NETWORK_LAYER_TYPE 	 network_layer_type,
			_in_ COMMAND_OPENED_CB 		 open_cb,
			_in_ COMMAND_OPENED_CB 		 close_cb,
			_in_ COMMAND_ERROR_CB 		 error_cb,
			_in_ COMMAND_RECEIVED_CB 	 cb,
			_in_ XBOOL                       block_on_recv,
			_in_ void             		*p_user_data,
			_in_ TRACE_ASSOCIATION          *p_parent);
	
	/** 
	 * @brief class destructor
	 * 
	 */
	virtual ~COMMAND_HANDLER();

	static MS_STATUS Init(void);

	/** 
	 * @brief Uses Memory Manager to declare any additional memory required by the object
	 * e.g. for dynamic allocation of polymorphic objects.
	 * 
	 * @param num_instances 
	 * 
	 * @return 
	 * 
	 * @temporal synchronous, immediate
	 */
	static MS_STATUS DeclareMemory(_in_ int num_instances);

	/** 
	 * @brief open the command handler for work. 
	 * when done, a callback for opened will be called.
	 * 
	 * @return 
	 * 
	 * @temporal asynchronous, immediate
	 */
	MS_STATUS Open();

	/** 
	 * @brief close the command handler for work. 
	 *  
	 * @return 
	 * 
	 * @temporal asynchronous, immediate
	 */
	MS_STATUS Close();

	/** 
	 * @brief send the given command over the network and block on recv
	 * when done, a callback for recved command will be called.
	 * @param command 
	 * 
	 * @return 
	 * 
	 * @temporal asynchronous, long 
	 */
	MS_STATUS Send(_in_ COMMAND_PARAMS command);

	/** 
	 * @brief cancel the ongoing read (will cause the read cb to return faster)
	 * 
	 * @temporal synchronous, immediate 
	 */
	void Cancel();

	/** 
	 * @brief Returns if this command-handler holds an active net_layer or not
	 *        (if close() was called - the net_layer is destructed)
	 * 
	 * @temporal synchronous, immediate 
	 */
	XBOOL IsActive();
	/************          MEMBERS           *************/

		/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
		
			/** 
			 * @brief returns a string representation of a COMMAND_TYPE
			 * 
			 * @param type a COMMAND_TYPE 
			 * 
			 * @return a string matching the type
		 	 * 
			 * @temporal synchronous, immediate 
			 */
	static const char *CommandTypeToString(_in_ COMMAND_TYPE type);

		/* returns strting representation of ConcreteCommandCompletedType
		*
		*@param type CONCRETE_COMMAND_COMPLETED_TYPE
		*
		*@return a string matching the type
		*/
	static const char *ConcreteCommandCompletedTypeToString(CONCRETE_COMMAND_COMPLETED_TYPE type); 

#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

    protected:

	/*************        DEFINTIONS         *************/

	/************      VIRTUAL METHODS       *************/

	/*************         METHODS           *************/

	/** 
	 * @brief update the given Network callback ms_status according to the cancel reason.
	 * 
	 * @param p_cb_status 
	 * 
	 * @temporal immediate 
	 */
	void UpdateNetworkCbStatusAccordingToCancelReason(MS_STATUS *p_cb_status);

	/** 
	 * @brief reset CANCEL_INFO members
	 */
	void ResetCancelInfo();
	/** 
	 * @brief build headers containers (m_headers) from the given command_params
	 * 
	 * @param command_params 
	 * 
	 * @return 
	 * 
	 * @temporal synchronous, immediate
	 */
	MS_STATUS BuildHeaders(_in_ const COMMAND_PARAMS *p_command_params);
	
	/** 
	 * @brief parse the header container (m_headers) and call the appropriate cb function
	 * 
	 * @return 
	 * 
	 * @temporal synchronous, immediate 
	 */
	MS_STATUS ParseHeadersAndIssueCB();

	/** 
	 * @brief callback function fron net_layer object that operation is done.
	 * Handle the operation and dispatch it.
	 * 
	 * @param p_info 
	 * 
	 * @temporal synchronous, immediate 
	 */
	static void NetworkCallback(_in_ NET_LAYER::NET_NFY_INFO *p_info);

	/** 
	 * @brief this callback function is called when the keep-alive timer triggered time-event
	 * 
	 * @param event 
	 * @param p_timer_owner 
	 * 
	 * @temporal synchronous, long 
	 */
	static void KeepAliveTimerCallback (_in_ TIMER_EVENT event,
					    _in_ void *p_timer_owner);

	/** 
	 * @brief this callback function is called when the server-monitoring timer triggered time-event
	 * 
	 * @param event 
	 * @param p_timer_owner 
	 * 
	 * @temporal synchronous, long 
	 */
	static void MonitorServerTimerCallback (_in_ TIMER_EVENT event,
						_in_ void *p_timer_owner);

	/************          MEMBERS           *************/
	/* Buffer large enough to contain largest possible NETWORK_READER we will use */
	void		    				*m_p_net_layer_inplace;
	NET_LAYER 					*m_p_net_layer;
	NET_CONTAINER<NET_LAYER::NETWORK_HEADER> 	 m_headers;
	COMMAND_OPENED_CB 				 m_opened_cb;
	COMMAND_OPENED_CB 				 m_closed_cb;
	COMMAND_ERROR_CB 				 m_error_cb;
	COMMAND_RECEIVED_CB 	 	 		 m_callback;
	XBOOL                                            m_block_on_recv;
	void        					*m_p_user_data;	/* GIGO user data to return to the client after the read operation is done */
	XBOOL                                            m_send_keep_alive;
	XBOOL                                            m_monitor_server;
	XBOOL                                            m_waiting_for_recovery;
	TIMER                                            m_keep_alive_timer;
	TIMER                                            m_monitor_server_timer;
	XBOOL                                            m_waiting_keep_alive_response;
	COMMAND_PARAMS                                   m_pending_command_to_send;
	XBOOL                                            m_ongoing_network_operation;

	enum CANCEL_REASON
	{
	    E_CANCEL_REASON_INVALID,
	    E_CANCEL_REASON_TIMER_TICKED, 
	    E_CANCEL_REASON_API,
	    E_CANCEL_REASON_LAST
	};
	
	typedef struct CANCEL_INFO
	{
	    bool            	m_is_set;
	    CANCEL_REASON   	m_reason;

	    void reset();
	}CANCEL_INFO;

	CANCEL_INFO             m_cancel_info;

    private:
	/*************        DEFINTIONS         *************/

	/************      VIRTUAL METHODS       *************/

	/*************         METHODS           *************/
	static MS_STATUS LoadConfiguration(void);

	/************          MEMBERS           *************/
	static XULONG HttpConfigTimeout;
	static XULONG CommandConfigTimeout;
	static XULONG KeepAliveConfigTimeout;
	static XBOOL  EnableHighSocketConfigPriority;	
	    
    };
};
#endif /* __cpluuplusXo  */    
#endif /* _COMMAND_HANDLER_HPP_ */
