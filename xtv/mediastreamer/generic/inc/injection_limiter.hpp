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

/** @addtogroup injection_limiter injection_limiter
 * @{
 */
/**
 * 
 * @file   injection_limiter.hpp
 * @author Amiel Fisher
 * @date   Wed Aug 10 21:46:35 2011
 * 
 * @brief  
 * 
 * 
 * <b>Module's FSM:</b> 
 * 
 *  \htmlonly <a href="../../low_level_design/injection_limiter.mdl"> Link to FSM diagram </a> \endhtmlonly
 */
/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/

/* system include files */							    

/* project include files */						    

#ifndef INJECTION_LIMITER_H
#define INJECTION_LIMITER_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */
#include "srcpush.hpp"
#include "destpush.hpp"
#include "timer.hpp" /* needed for sleeping the needed time in case one of the rate buffer level crossed the max_rate_buffert_hreasold */
#ifdef __cplusplus
extern "C" {
#endif

#include "cdi_server.h" /* needed for qurying the rate buffers */
#include "ms_types.h"
#ifdef __cplusplus
}
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* injection_limiter filter FSM state */
typedef enum _LIMITER_STATE
{
    E_LIMITER_STATE_INVALID,
    E_LIMITER_STATE_PASS_THROUGH,	
    E_LIMITER_STATE_IDLE,	
    E_LIMITER_STATE_WAIT_RATE_BUFFER_SIZE,
    E_LIMITER_STATE_WAIT_DATA_WAS_READ,
    E_LIMITER_STATE_CANCELING_READ,
    E_LIMITER_STATE_LAST
} LIMITER_STATE;

#ifdef __cplusplus
namespace MSCPP {

/* injection_limiter filter object */
class INJECTION_LIMITER_FILTER : public MS_FILTER, public MS_SRC_PUSH, public MS_DEST_PUSH
{
public:
    /*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_FILTER >>>>>>>>>>>>>>>>>*/
    virtual void AttachFilter(_in_ ITEM                 	*p_item,
			      _in_ ATTACH_FILTER_TYPE   	 type,
			      _in_ void                 	*p_other);
    virtual void DetachFilter(_in_ ITEM                 	*p_item,
			      _in_ ATTACH_FILTER_TYPE   	 type);

    virtual MS_FILTER  *GetSource(_in_ ITEM       *p_item);
    virtual MS_FILTER  *GetDest(_in_ ITEM         *p_item);
    
    virtual void  Command(_in_ CMD          *p_cmd) ;

    /*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_SRC_PUSH >>>>>>>>>>>>>>>>>*/
    virtual void AttachDest(_in_ ITEM         	*p_item,
			    _in_ MS_DEST_PUSH 	*p_dest);
    
    virtual void 	DetachDest(_in_ ITEM        *p_item);
    
    virtual MS_FILTER 	*SrcPushCast2Filter();
    MS_SRC_PUSH 	*SrcPushCast2SrcPush();
    
    virtual void Command(_in_ MS_DEST_PUSH 	*p_caller,
			 _in_ const SRC_CMD     *p_command);
    
    virtual void QueryProp(_in_ MS_DEST_PUSH       	*p_caller,
			   _in_out_  SRC_PUSH_QUERY     *p_query);
    
    virtual void SetThreshold(_in_ MS_DEST_PUSH *p_caller,
			      _in_ XULONG        num_bytes);
    
    virtual void DataWasRead(
	_in_ MS_DEST_PUSH                	*p_caller,
	_in_ MS_STATUS                  	 ms_status,
	_in_ const SRC_PUSH_DATA_WAS_READ_INFO 	*p_info);
    
    virtual void EmptyBuffersDone(
	_in_ MS_DEST_PUSH   	*p_caller,
	_in_ MS_STATUS       	 ms_status);
    /*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_DEST_PUSH >>>>>>>>>>>>>>>>>*/
    virtual void AttachSource(
	_in_ ITEM         	*p_item,
	_in_ MSCPP::MS_SRC_PUSH *p_src);

    virtual void DetachSource(
	_in_ ITEM       *p_item);

    virtual MS_FILTER 	*DestPushCast2Filter();

    virtual void Command(
	_in_ MS_SRC_PUSH  	*p_caller,
	_in_ const DEST_CMD     *p_command);

    virtual void QueryProp(
	_in_ MS_SRC_PUSH       	*p_caller,
	_in_ DEST_QUERY        	*p_query);

    virtual void ReadNeeded(
	_in_ MS_SRC_PUSH                	*p_caller,
	_in_ const DEST_PUSH_READ_NEEDED_INFO 	*p_info);

    virtual void EmptyBuffers(
	_in_ MS_SRC_PUSH   	*p_caller);

    virtual void 	CancelReadNeeded(_in_ MS_SRC_PUSH      *p_caller);
    /*<<<<<<<<<<<<<<<<<<<<<<<< class methods >>>>>>>>>>>>>>>>>*/
    static MS_STATUS Init(void);
    static void Term(void);
    static MS_STATUS DeclareMemory(int num_instances);
    INJECTION_LIMITER_FILTER(_in_ ITEM            	*p_item);
    ~INJECTION_LIMITER_FILTER();
    
protected:
    MS_SRC_PUSH     		*m_p_attached_src;
    MS_DEST_PUSH    		*m_p_attached_dest;
    ITEM        		*m_p_item;

    /* FSM state of the injection_limiter filter */
    LIMITER_STATE     	 	 m_limiter_state;
       
    DEST_CONTENT_HEADER  m_header_to_push; 
    XULONG               m_bytes_wait_data_was_read;
    XULONG               m_bytes_consumed;

    int                   m_video_decoder_fd;    
    int                   m_audio_decoder_fd;    

    XBOOL                 m_were_chunk_limits_calculated;
    /* derived from the video rate buffer */    
    XULONG                m_max_chunk_limit_in_bytes;
    /* derived from the audio rate buffer */
    XULONG                m_max_chunk_limit_in_milli;
    /* timer toi sleep between rate buffer queries in case the buffers level is to high and we can't inject data */
    TIMER                 m_rate_bufer_query_timer;	

private:
    enum LIMITER_EVENT_TYPE
    {
	E_LIMITER_EVENT_TYPE_INVALID,
	E_LIMITER_EVENT_TYPE_DATA_WAS_READ,
	E_LIMITER_EVENT_TYPE_READ_NEEDED,
	E_LIMITER_EVENT_TYPE_CANCEL_READ_NEEDED,
	E_LIMITER_EVENT_TYPE_RATE_BUFFER_QUERY_DONE,
	E_LIMITER_EVENT_TYPE_LAST
    };

    struct LIMITER_EVENT_DATA_WAS_READ
    {
        MS_STATUS                    ms_status;
        SRC_PUSH_DATA_WAS_READ_INFO  info;
    };
    
    struct LIMITER_EVENT_RATE_BUFFER_INFO
    {
        MS_STATUS       ms_status;	
	XLONG  		video_num_bytes;	/* number of bytes in the video rate buffer */
	XLONG  		video_capacity;	        /* capacity of the video rate buffer */
	XLONG  		audio_num_bytes;	/* number of bytes in the audio rate buffer */
	XLONG  		audio_capacity;    	/* capacity of the audio rate buffer */
    };

    struct LIMITER_EVENT
    {
        LIMITER_EVENT_TYPE type;
        union
        {
	    LIMITER_EVENT_DATA_WAS_READ 	  *p_data_was_read;
	    const DEST_PUSH_READ_NEEDED_INFO      *p_read_needed;
	    LIMITER_EVENT_RATE_BUFFER_INFO         rate_buffer_info; 
        } u;
    };

    /* injection_limiter fsm */
    void LimiterFsm(_in_ LIMITER_EVENT 	*p_event);

    void LimiterFsmSetState(_in_ LIMITER_STATE  new_state);

    /* limiter fsm's events handlers */
    void HandleReadNeededEvent(_in_ const DEST_PUSH_READ_NEEDED_INFO *p_read_needed_info);

    void HandleDataWasReadEvent(_in_ LIMITER_EVENT_DATA_WAS_READ   *p_data_was_read);

    void HandleCancelReadNeededEvent();

    void HandleRateBufferSizeEvent(_in_ const LIMITER_EVENT_RATE_BUFFER_INFO *p_event);

    void SendReadNeeded(_in_ const DEST_PUSH_READ_NEEDED_INFO *p_info);    
    
    /* helpers functions */    
    XULONG GetNumBytesFromChunkTimeLimit();

    void CalcMaxChunkLimits(const XLONG *p_video_rate_buffer_capacity,
			    const XLONG *p_audio_rate_buffer_capacity);
    
    static  void QueryRateBufferTimerCallback(_in_ TIMER_EVENT  event,
					      _in_ void         *p_timer_owner);
    	
    static MS_STATUS LoadConfiguration(void);
    
    static void QueryRateBuffersCallback(CDISERVER_NFY_DATA *p_data);

    /* Printing functions (not compiled in non_debug version) */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
    static const char *LimiterStateToString(_in_ LIMITER_STATE limiter_state);
    static const char *LimiterEventToString(_in_ LIMITER_EVENT_TYPE limiter_event);
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

};

}; // namespace

#endif // __cplusplus

#endif /* INJECTION_LIMITER_H */
