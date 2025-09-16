/*****************************************************************************\
  Copyright (C) 2011  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:

    
\*****************************************************************************/

#ifndef _VQE_NET_LAYER_HPP_
#define _VQE_NET_LAYER_HPP_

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
       
    class VQE_NET_LAYER : public NET_LAYER 
    {
    public:

 	/*************        DEFINTIONS         *************/

	/************      VIRTUAL METHODS       *************/

	/* returns the quantum size of UDP protocol */
	virtual int  GetQuantumSize();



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


	/** 
	 * @brief 
	 * @param p_get_opt_list pointer to a list of Getopt entries (each member includes type and value to set) 
	 * @param list_num_entries num of entries in the list a bove
	 * @temporal synchronous, called on the caller thread	 * 
	 * 
	 */
	virtual MS_STATUS GetOpt(_in_  NET_GET_OPT_TYPE   type,
				 _out_ NET_GET_OPT_ENTRY *p_get_opt);


	
	/*************         METHODS           *************/

	/** 
	 * @brief udp net layer constructor
	 * 
	 * @param address   - the group address.
	 * @param server_address - the server address.
	 * @param bind_port - the group port 
         * @param tuner_id - index of VQE tuner to pass to VQE module
	 * @param p_clbk_func - the clbk function to be used for each async call of this object
	 * @param p_user_data - GIGO to be return to the client(user) in the clbk
	 
	 * @temporal immediate
	 * @sa 
	 */
	VQE_NET_LAYER(_in_ const IP_ADDRESS_INFO       *address,
		      _in_ uint32_t                     bind_port,
		      _in_ XULONG                 tuner_id,
		      _in_ NET_NFY_FUNC           p_clbk_func,
		      _in_ void                  *p_user_data,
		      _in_ TRACE_ASSOCIATION     *p_parent = NULL);

		
	/** 
	 * @brief class destructor
	 * 
	 */
	virtual ~VQE_NET_LAYER();	


	/************          MEMBERS           *************/


    protected:

	/*************        DEFINTIONS         *************/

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

	/** 
	 * @brief helper function for the concrete class to switch context to network thread using the thread poll mechanizem.
	 * 
	 * @param p_req 
	 * 
	 * @temporal synchronous, immediate 
	 */
	virtual void SwitchToNetworkThread(_in_ NETWORK_REQUEST *p_req, _in_ NET_LAYER_OP_TYPE op_type);

	/*************         METHODS           *************/

	/************          MEMBERS           *************/

    private:
	/*************        DEFINTIONS         *************/

	/************      VIRTUAL METHODS       *************/

	/*************         METHODS           *************/

	/************          MEMBERS           *************/
	/* the IP address (equvalent to NET_LAYER::m_ip) */
	IP_ADDRESS_INFO          m_ipv6_ip;

        /* index of IPTV tuner */
	XULONG                   m_tuner_id;

	/* will hold the port num in int format */
	uint32_t                 m_port_int;

	NET_RCC_SETTINGS         m_rcc_settings;
    };
    
};


#endif   /* _cplusplus_ */


#endif /* _VQE_NET_LAYER_HPP_ */
