/*****************************************************************************\
  Copyright (C) 2011  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:

    
\*****************************************************************************/

#ifndef _UDP_NET_LAYER_HPP_
#define _UDP_NET_LAYER_HPP_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

#ifdef __cplusplus
extern "C" 
{
#endif
    /* includes of c header files */ 
#ifdef __cplusplus
}
#endif
/* includes of cpp header files */
#include "net_layer.hpp"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Class
\*****************************************************************************/
#ifdef __cplusplus
namespace MSCPP 
{
       
    class UDP_NET_LAYER : public NET_LAYER 
    {
    public:

 	/*************        DEFINTIONS         *************/

	/************      VIRTUAL METHODS       *************/

	/* returns the quantum size of UDP protocol */
	virtual int  GetQuantumSize();


	/**
	 * @brief preparing the connection
	 * 
	 * @temporal synchronous, long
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
	 * @brief request to cancel the current active operation
	 * 
	 * @temporal synchronous, immediate/long 
	 */
	virtual void Cancel (void);

	/** 
	 * @brief request to close the connection
	 * 
	 * @temporal synchronous, long 
	 * @sa 
	 */
	virtual void Close (void);



	
	/*************         METHODS           *************/

	/** 
	 * @brief udp net layer constructor
	 * 
	 * @param address   - the remote address.
	 * @param bind_port - a local port, to which the udp socket is bound.
	 * @param bind_address - a local ip on the client-STB, to which the udp socket is bound. 
	 *                       In case of empty string - the scoket is bound to INADDR_ANY.
	 * @param average_bitrate_bps - the average bitrate of the stream in bytes-per-second.
	 * @param p_clbk_func - the clbk function to be used for each async call of this object
	 * @param p_user_data - GIGO to be return to the client(user) in the clbk
	 * @param p_parent    trace association (connection context) object of creator
	 
	 * @temporal immediate
	 * @sa 
	 */
	UDP_NET_LAYER(_in_ const IP_ADDRESS_INFO        *address,
		      _in_ const IP_ADDRESS_INFO        *bind_address,
		      _in_ const IP_ADDRESS_INFO        *server_address,
		      _in_ uint32_t                     bind_port,       
		      _in_ const XULONG                 average_bitrate_bps,
		      _in_ NET_NFY_FUNC                 p_clbk_func,
		      _in_ void                         *p_user_data,
		      _in_ TRACE_ASSOCIATION            *p_parent = NULL);
	
	/** 
	 * @brief udp net layer constructor
	 * 
	 * @param socket_fd 
	 * @param p_clbk_func - the clbk function to be used for each async call of this object
	 * @param p_user_data - GIGO to be return to the client(user) in the clbk
	 * @param p_parent    trace association (connection context) object of creator
	 * 
	 * @return 
	 * 
	 * @temporal synchronous, immediate 
	 * @sa 
	 */
	UDP_NET_LAYER(_in_ int    		 socket_fd,
		       _in_ NET_NFY_FUNC     	 p_clbk_func,
		       _in_ void            	*p_user_data,
		       _in_ TRACE_ASSOCIATION   *p_parent = NULL);
	
	/** 
	 * @brief class destructor
	 * 
	 */
	virtual ~UDP_NET_LAYER();	

	/************          MEMBERS           *************/


    protected:

	/*************        DEFINTIONS         *************/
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


	virtual MS_STATUS DoRecv(_in_ NET_CONTAINER<NETWORK_CHUNK>  	*p_net_chunks,
				 _out_ unsigned int 				*p_actual_bytes,
				 _out_ XBOOL             			*p_is_eof); 
	
	virtual MS_STATUS DoClose();
	
	virtual MS_STATUS DoCancel();

	/*************         METHODS           *************/

	/************          MEMBERS           *************/

    private:
	/*************        DEFINTIONS         *************/

	/************      VIRTUAL METHODS       *************/

	/*************         METHODS           *************/

	/** 
	 * @brief Parse from the url the ip & port. 
	 * 
	 * @param url - a local url on the client-STB, to which the udp socket is bound.
	 *              the template of the URL must be:
	 *              udp://<Client_ip>:<Client_port>
	 * @param ip 
	 * @param port 
	 * 
	 * @return 
	 * 
	 * @temporal synchronous, immediate 
	 */
	/*MS_STATUS ParseUrl(_in_ const char *url, 
			   _out_ char *ip, 
			   _out_ char *port);*/

	/** 
	 * @brief init m_socket_fd as a socket and bind it to a port.
	 * 
	 * @temporal synchronous, long 
	 */
	MS_STATUS CreateUdpSocket();

	/** 
	 * @brief Checks if the IP address is a multicast address
	 * 
	 * @return True if the IP address is a multicast address
	 */
	XBOOL IsMulticast(char* p_ip_addr);

	/** 
	 * @brief Joins the address supplied to this UDP net layer
	 * @pre The address was identified as a multicast address
	 * 
	 * 
	 * @return MS_STATUS_OK if joined group successfully
	 * 
	 * @temporal synchronous, long 
	 */
	MS_STATUS JoinMulticastGroup(char* p_group_addr);	  
		
	/** 
	 * @brief Leaves the address supplied to this UDP net layer
	 * @pre The socket was previously joined to the group
	 * 
	 * 
	 * @return MS_STATUS_OK if left group successfully
	 * 
	 * @temporal synchronous, long 
	 */
	MS_STATUS LeaveMulticastGroup(char* p_group_addr);	  
			
	/** 
	 * @brief Handle a request to update the multicast addresses
	 * @pre 
	 * 
	 * @param p_multicast_req 
	 * 
	 * @return MS_STATUS_OK if joining/leaving the multicast addresses completed succesfully.
	 * 
	 * @temporal synchronous, long 
	 * @sa 
	 */
	MS_STATUS HandleMulticastRequest(MS_MULTICAST_REQUEST* p_multicast_req);

	/** 
	 * @brief Join or Drop membership from multicast group without source handeling.
	 * 
	 * @param optname IP_ADD_MEMBERSHIP or IP_DROP_MEMBERSHIP
	 * 
	 * @return MS_STATUS_OK if action is successfully
	 * 
	 * @temporal synchronous, immediate 
	 */
	MS_STATUS AnySourceMulticastGroupAction(char *p_group_addr,int optname);

#ifdef SYSTEM_TYPE_FUSION
	/** 
	 * @brief Join or Drop membership from multicast group with source Specific handeling SSM.
	 * 
	 * @param optname IP_ADD_SOURCE_MEMBERSHIP or IP_DROP_SOURCE_MEMBERSHIP
	 * 
	 * @return MS_STATUS_OK if action is successfully
	 * 
	 * @temporal synchronous, immediate
	 */
	MS_STATUS SourceSpecificMulticastGroupAction(char *p_group_addr,int optname);
#endif
	
	/** 
	 * @brief recv into the buffer the request number of bytes ,	 or as much as received in the given time to recv.
	 * 
	 * @param p_net_chunks    the buffer to recv into.
	 * @param total_recv_time the total time to recv
	 * @param p_actual_bytes  out param. the total received bytes.
	 * @param p_is_eof        out param.
	 * 
	 * @return 
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 * @sa 
	 */
#ifdef MS_ENABLE_RECVMMSG_FOR_FAST_UDP
	MS_STATUS RecvMMsgByTime(_in_ NET_CONTAINER<NETWORK_CHUNK>  *p_net_chunks,
				 _in_ int                           total_recv_time,
				 _out_ unsigned int                 *p_actual_bytes,
				 _out_ XBOOL                        *p_is_eof);
#else
	MS_STATUS RecvByTime(_in_ NET_CONTAINER<NETWORK_CHUNK>  *p_net_chunks,
			     _in_ int                           total_recv_time,
			     _out_ unsigned int                 *p_actual_bytes,
			     _out_ XBOOL                        *p_is_eof);
#endif	
	/** 
	 * @brief recv into the buffer the request number of bytes.
	 * 
	 * @param p_net_chunks   the buffer to recv into.
	 * @param p_actual_bytes out param. the total received bytes.
	 * @param p_is_eof       out param.
	 * 
	 * @return MS_STATUS_OK incase of success, timeout or cancel will issue other status.
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 */
	MS_STATUS RecvByLength(_in_ NET_CONTAINER<NETWORK_CHUNK>  *p_net_chunks,
			       _out_ unsigned int                 *p_actual_bytes,
			       _out_ XBOOL                        *p_is_eof);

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
	MS_STATUS RecvBuffer(_in_ char*  buffer, 
			     _in_ int  num_bytes_to_recv,
			     _out_ int*recved_bytes);
			
	/**
         * @brief this finction will call bind with the given port and m_ip/INADDR_ANY
	          the function will not call bind if port == 0 OR if m_is_binded == XFALSE
         *
         * @param port the local port to bind to.
	 * @param bind_ip the ip to bind to. 
                  	  can be:
                          1) local interface
                          2) multicast group address
                          3) empty string"" => IN_ADDRANY
         *
         * @return MS_STATUS_OK incase of success.
         *
         * @temporal synchronous, long
         */
	MS_STATUS BindIfNeeded(_in_ unsigned short port,char *bind_ip);
	/** 
	 * @brief will poll on the control_pipe_fd and data_socket_fd and wait for MS_PORT_POLLIN event.
	 * 
	 * @param control_pipe_fd the control pipe fd
	 * @param data_socket_fd  the data fd
	 * @param timeout the timeout argument for the poll
	 * 
	 * @return 
	 * MS_STATUS_OK                 - when Data on socket.
	 * MS_STATUS_OPERATION_CANCELED - when CONTROL_TYPE_CANCEL msg on control fd.
	 * MS_STATUS_NETWORK_TIMED_OUT  - when timeout expired.
	 * MS_STATUS_ERROR              - any error or other case.
	 * 
	 * @temporal synchronous, long 
	 */
	MS_STATUS WaitForData(int control_pipe_fd, int data_socket_fd, int timeout);

	/** 
	 * @brief get the next chunk in the given NET_CONTAINER that is bigger then UDP_QUNATUM_SIZE_IN_BYTES 
	 *        or NULL if no such chunk.
	 * 
	 * @param p_net_chunks the given NET_CONTAINER
	 * @param bytes_to_request OUT parameter - the m_buff_length of the returned chunk.
	 * 
	 * @return NETWORK_CHUNK * or NULL
	 * 
	 * @temporal synchronous, immediate
	 */
	NET_LAYER::NETWORK_CHUNK *GetNextChunk(NET_CONTAINER<NETWORK_CHUNK>   *p_net_chunks, _out_ int *bytes_to_request);

	/** 
	 * @brief compare the given sin_addr with m_ipv6_server_address.ip
	 * 
	 * @param sin_addr 
	 * 
	 * @return XTRUE if the IP`s are equal.
	 *         XTRUE if m_ipv6_server_address.ip is empty ""
	 *         XFALSE other 
	 * 
	 * @temporal synchronous, immediate 
	 */
	XBOOL IsDataFromCorrectSource(struct in_addr sin_addr);
	
	/************          MEMBERS           *************/
	XULONG           m_bitrate; 

	XBOOL 		 m_should_create_socket;

	uint32_t         m_network_jitter;

	XBOOL            m_got_something;
    
	XBOOL            m_is_binded;

	/* This variables is used under multicast mode */
   	IP_ADDRESS_INFO    	 m_ipv6_local_interface_address;
	IP_ADDRESS_INFO          m_ipv6_server_address;
	
	/* the IP address (equvalent to NET_LAYER::m_ip) */
	IP_ADDRESS_INFO          m_ipv6_ip;

	/* control pipe to pass control msg while polling */
	int              m_control_pipe_read_fd;
	int              m_control_pipe_write_fd;

	/* will hold the port num in int format */
	uint32_t         m_port_int;

    };
    
};

#endif   /* _cplusplus_ */
#endif /* _UDP_NET_LAYER_HPP_ */
