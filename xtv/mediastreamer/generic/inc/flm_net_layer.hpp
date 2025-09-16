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

/** @addtogroup flm_net_layer flm_net_layer
 * @{
 */
/**
 * 
 * @file   flm_net_layer.h
 * @author Amiel Fisher
 * @date   Mon May 31 10:51:57 2010
 * 
 * @brief  
 * 
 * 
 * <b>Module's FSM:</b> 
 * 
 *  \htmlonly <a href="../../low_level_design/flm_net_layer.mdl"> Link to FSM diagram </a> \endhtmlonly
 */
#ifndef FLM_NET_LAYER_HPP
#define FLM_NET_LAYER_HPP
/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/

/* system include files */							    

/* project include files */						    
#include "net_layer.hpp"
#include "ms_system_defs.h" /* for MS_MAX_HTTP_URL_LEN*/
#include "FLM.h"


/*****************************************************************************\
\Definitions								    
\*****************************************************************************/

#define FLM_NET_LAYER_INVALID_SPEED 	(0)
#define FLM_NET_LAYER_INVALID_OFFSET 	(ms_minus_one64)
#define FLM_NET_MAX_HEADER_SIZE    	1024
#define FLM_NET_LAYER_INVALID_POSITION  (-1)

#ifdef __cplusplus
namespace MSCPP 
{
       
/* FLM Network Reader object */
    class FLM_NET_LAYER : public NET_LAYER
    {
    
    public:
	/* ctor */
	FLM_NET_LAYER(_in_ int 		 cm_connection_id,
		      _in_ const char   *url,
		      _in_ XI64         *p_offset,
		      _in_ int           read_timeout,
		      _in_ XLONG         speed,
		      _in_ NET_NFY_FUNC  p_clbk_func,
		      _in_ void         *p_user_data,
		      _in_ TRACE_ASSOCIATION *p_parent);
	
	FLM_NET_LAYER(_in_ const char   *url,
                      _in_ XLONG         position_in_msec,
                      _in_ int           read_timeout,
                      _in_ XLONG         speed,
                      _in_ NET_NFY_FUNC  p_clbk_func,
                      _in_ void         *p_user_data,
		      _in_ TRACE_ASSOCIATION *p_parent);

	
	FLM_NET_LAYER(_in_ const char        	*url,
		      _in_ NET_NFY_FUNC   	 p_clbk_func,
		      _in_ void              	*p_user_data,
		      _in_ TRACE_ASSOCIATION    *p_parent);
	
	/* detor */
	virtual ~FLM_NET_LAYER(); 

	/* public class funcitons */
	static MS_STATUS Init(void);
	static void Term(void);

	
    protected:
       
	/************      VIRTUAL METHODS       *************/

	virtual int GetQuantumSize();
	/************      VIRTUAL METHODS       *************/

	/* DoOperation in synchronous mode */

	virtual MS_STATUS DoOpen();
	

// 	virtual MS_STATUS ConcreteHandleReadRequest(_out_ NET_HEADERS_CONTAINER  	*p_headers);    	
	virtual MS_STATUS DoRecv(_out_ NET_CONTAINER<NETWORK_HEADER>  	*p_headers);

// 	virtual MS_STATUS ConcreteCancelRead(); 
	virtual MS_STATUS DoCancel();
	
	
	/*
	 * @brief This function calls to the derived class SetOpt function on the caller thread.
	 * 
	 * @param p_set_opt_list pointer to a list of Setopt entries (each member includes type and value to set) 
	 * @param list_num_entries num of entries in the list a bove
	 * @temporal synchronous, called on the caller thread
	 * @sa 
	 */
	virtual MS_STATUS DoSetOpt(_in_ NET_SET_OPT_ENTRY  	*p_set_opt_list,
				   _in_ int 		 	 list_num_entries);
    
	/** 
	 * @brief write http request into the socket, with additonal given headers in p_headers
	 * 
	 * @param p_headers struct contains the header to write.
	 * @param num_headers num of valid header in the given struct to write.
	 * 
	 * @return 
	 * 
	 * @temporal synchronous, long 
	 */
// 	virtual MS_STATUS ConcreteHandleWriteRequest(_in_ NET_HEADERS_CONTAINER  	*p_headers);    
	virtual MS_STATUS DoSend(_in_ NET_CONTAINER<NETWORK_HEADER> *p_headers);

	/** 
	 * @brief performing the actual http read operation action on a slave thared.
	 * 
	 * @param p_net_chunk_array pointer a list of chaunks data structs (pointer and length) to read from network
	 * @param chunk_array_size the size of the list above
	 * @param p_actual_bytes will contain the actually number of bytes read.
	 * @param p_is_eof will contain XTRUE if server reached EOF.
	 * 
	 * @return 
	 * 
	 * @temporal synchronous, long 
	 */

	virtual MS_STATUS DoRecv(_in_ NET_CONTAINER<NETWORK_CHUNK>  	*p_net_chunks,
				 _out_ unsigned int 				*p_actual_bytes,
				 _out_ XBOOL             			*p_is_eof); 
	


	virtual MS_STATUS DoSend(_in_ NET_CONTAINER<NETWORK_CHUNK> 	*p_net_chunks,
				 _out_ unsigned int			*p_actual_bytes);
	/** 
	 * @brief performing the close action on a slave thared.
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 * @sa 
	 */
	

	/** 
	 * @brief  currenly not implemented in this object
	 * @pre 
	 * 
	 * @param p_headers 
	 * @param p_actual_bytes 
	 * 
	 * @return 
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 * @sa 
	 */
	virtual MS_STATUS DoSendHeadersAndChunks( _in_ NET_CONTAINER<NETWORK_HEADER> 	*p_headers,
						  _in_ NET_CONTAINER<NETWORK_CHUNK> 	*p_net_chunks,
						  _out_ unsigned int 			*p_actual_bytes);
	virtual MS_STATUS DoClose(void);

   	virtual MS_STATUS DoSuspend(void);
    
    private:
    
	/*-------------------*/
	/* Private methods */
	/*-------------------*/
	void 			PrepareFlmObj(void);
	void 			CreateSemaphores(void);
	void 			HandleSetOpt(void);
        MS_STATUS               FlmStatusToMsStatus(_in_ FLM_STATUS flm_status);
 	FLM_SESSION_TYPE 	NetStreamingType2FlmStreamingType(NET_LAYER_STREAMING_TYPE net_layer_streaming_type);
	
	/* flm synchronized functions */
	FLM_STATUS FlmOpenSync(void);
	FLM_STATUS FlmCloseSync(void);
	FLM_STATUS FlmSetOptSync(FLM_OPTION_VALUE_LIST *p_flm_opt_list);
	MS_STATUS FlmReadHeadersSync(void);
	FLM_STATUS FlmGetInfoSync(FLM_INFO_VALUE_LIST  *p_flm_info_val_list);	
	
	/* static class functions (mainly) FLM notifiers */

	static void FlmNotifyOpen(FLM_CallbackObject* cb, FLM_STATUS stat);
	static void FlmNotifyClose(FLM_CallbackObject* cb, FLM_STATUS stat);
	static void FlmNotifySetOpt(FLM_CallbackObject* cb, FLM_STATUS stat);
	static void FlmNotifyGetInfo(FLM_CallbackObject* cb, FLM_STATUS stat);
	static void FlmNotifyReadHeader(FLM_CallbackObject* cb, FLM_size_t size, FLM_STATUS stat);
	static void FlmNotifyReadData(FLM_CallbackObject* cb, FLM_size_t size,  FLM_STATUS stat);
	static void FlmNotifyAbort(FLM_CallbackObject* cb, FLM_STATUS stat);
	static void FlmNotifyError(FLM_CallbackObject* cb, FLM_STATUS stat);
	static void FlmNotifySuspend(FLM_CallbackObject* cb, FLM_size_t size, FLM_STATUS stat);
	/* synchronizing functions */
	void SynchronousBlocker(void);
	void SynchronousUnBlocker(void);
	void SynchronousBlockerForAbort(void);
	void SynchronousUnBlockerForAbort(void);
	void SynchronousBlockerForSetOpt(void);
	void SynchronousUnBlockerForSetOpt(void);

	/* static class members */
	static FLM_CallbackVft   	FLMVft;
	/* semaphore used to synchronize the flm calls. The semaphore is static
	   as we can't create/destruct semaphores in all environments. So the 
	   semaphore is created once and never destructed.*/
	void 	*m_blocker_sem;
	void     *m_abort_blocker_sem;
	void     *m_setopt_blocker_sem;	

	/*-------------------*/
	/* Private members */
	/*-------------------*/
	FLM_CallbackObject	m_flmObj;

	FLM_OPTION_VALUE	m_flmOptValue[MAX_FLM_OPT_SIZE];
	FLM_OPTION_VALUE_LIST	m_flmOptList;

	FLM_INFO_VALUE		m_flmInfoValue[MAX_FLM_INFO_SIZE];
	FLM_INFO_VALUE_LIST	m_flmInfoList;

	char             m_redirected_url[MS_MAX_HTTP_URL_LEN];
	char		 m_flmRangeRequest[MAX_RANGE_LENGTH];
	char             m_flm_speed_request[FLM_NET_MAX_HEADER_SIZE];
	char             m_flm_position_request[FLM_NET_MAX_HEADER_SIZE];
	const  char   	*m_url;
	XI64             m_offset;
	XLONG            m_speed;
	XLONG            m_position_in_msec;
	int              m_cm_connection_id; 
	char             m_flm_http_respnse[FLM_NET_MAX_HEADER_SIZE];
	XULONG           m_http_response_actual_size;
	XBOOL            m_already_read_header;
	FLM_SESSION_TYPE m_flm_session_type; /* the session type of this object instance (PDL/ABR/TS/NON TS). needed by FLM to set streaming priority */ 
	/* store return values, when converestion async to sync calls */
	FLM_STATUS   m_flm_status;
	XSTATUS      m_extended_error_code;
	unsigned int m_flm_bytes_read;
	XBOOL m_in_active_read;
	unsigned int m_bytes_attempted_to_read;	
	XBOOL        m_is_set_opt_sem_taken;

    };
    
}; /* namespace MSCPP */

#endif /* __cplusplus */
/** @} end addtogroup flm_net_layer
 */

#endif /* FLM_NET_LAYER_HPP */
