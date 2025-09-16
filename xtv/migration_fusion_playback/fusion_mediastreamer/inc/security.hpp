/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Security filter header file.
  This filter is in charge of:
  Making sure that content will pass through the demux/descrambler only if
  the correct CW is loaded into the descrambler.

  ===========================================================================
  VSS file:    $Workfile:  $    $Revision: 1.1 $
  VSS last change:    $Author: ybarros $    $Date: 2007/08/20 10:10:47 $    $Modtime: $

\*****************************************************************************/

#ifndef SECURITY_H
#define SECURITY_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */
#include "srcpush.hpp"
#include "destpush.hpp"
#include "hfifo.hpp"

#ifdef __cplusplus
extern "C" {
#endif

#include "graphs.h"
#include "mdi_server.h"
#include "ms_types.h"
#if defined(FUSION_MDI)
#include "range_mgr_server.h"
#endif

#ifdef __cplusplus
}
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*
   prototype of the callback function which is called when the security
   completes an aysnch operation .
   Note: for now, only 'reset' is calling the callback , but this is a generic
         mechanism for future use.
*/
typedef void (*SECURITY_OPERATION_DONE_CALLBACK)(
    _in_ void                  *p_user_data,
    _in_ MS_STATUS              ms_status);

/* security filter FSM state */
enum SECURITY_STATE
{
    E_SECURITY_STATE_INVALID = 0,
    /* normal state: passthrough, as long as ReadNeeded is in range */
    E_SECURITY_STATE_READING_IN_RANGE,
    /* stalling ReadNeeded because we are waiting for a range */
    E_SECURITY_STATE_WAIT_RANGE,
    /* stalling ReadNeeded because we are waiting for DataWasRead */
    E_SECURITY_STATE_WAIT_DATA_READ,
    /* stalling ReadNeeded: waiting both for a range and for DataWasRead */
    E_SECURITY_STATE_WAIT_RANGE_AND_DATA_READ,
    E_SECURITY_STATE_LAST
};

/* struct to hold a descrambling range (at most two key periods) */
struct SECURITY_RANGE
{
    MS_PACKET_NUMBER  low;
    MS_PACKET_NUMBER  high;
};



/* security filter object */
#ifdef __cplusplus

namespace MSCPP
{

class SECURITY_FILTER : public MS_FILTER, public MS_SRC_PUSH, public MS_DEST_PUSH
{
public:
    /*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_FILTER >>>>>>>>>>>>>>>>>*/
    virtual void AttachFilter(_in_ ITEM                 *p_item,
				     _in_ ATTACH_FILTER_TYPE   type,
				     _in_ void                 *p_other);
    virtual void DetachFilter(_in_ ITEM                 *p_item,
				     _in_ ATTACH_FILTER_TYPE   type);
    virtual MS_FILTER *GetSource(_in_ ITEM       *p_item);
    virtual MS_FILTER *GetDest(_in_ ITEM         *p_item);
    virtual void Command(_in_ CMD          *p_cmd) ;
    virtual void GetPosition(_in_ GET_POSITION_METHOD      		method,
			     _in_ FILTER_GET_POSITION_CALLBACK  	callback,
			     _in_ void                              *p_user_data);
    /*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_SRC_PUSH >>>>>>>>>>>>>>>>>*/
    virtual void AttachDest(_in_ ITEM         *p_item,
					    _in_ MS_DEST_PUSH *p_dest);

    virtual void DetachDest(_in_ ITEM        *p_item);

    virtual MS_FILTER *SrcPushCast2Filter();
    MS_SRC_PUSH *SrcPushCast2SrcPush();

    virtual void Command(_in_ MS_DEST_PUSH *p_caller,
				 _in_ const SRC_CMD      *p_command);

    virtual void QueryProp(_in_ MS_DEST_PUSH       *p_caller,
				   _in_out_  SRC_PUSH_QUERY     *p_query);

    virtual void SetThreshold(_in_ MS_DEST_PUSH *p_caller,
				      _in_ XULONG       num_bytes);

    virtual void DataWasRead(
	_in_ MS_DEST_PUSH                		*p_caller,
	_in_ MS_STATUS                  		 ms_status,
	_in_ const SRC_PUSH_DATA_WAS_READ_INFO 	*p_info);

    virtual void EmptyBuffersDone(
	_in_ MS_DEST_PUSH   *p_caller,
	_in_ MS_STATUS       ms_status);
    /*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_DEST_PUSH >>>>>>>>>>>>>>>>>*/
    virtual void AttachSource(
	_in_ ITEM         *p_item,
	_in_ MS_SRC_PUSH  *p_src);

    virtual void DetachSource(
	_in_ ITEM         *p_item);

    virtual MS_FILTER *DestPushCast2Filter();

    virtual void Command(
	_in_ MS_SRC_PUSH  *p_caller,
	_in_ const DEST_CMD     *p_command);

    virtual void QueryProp(
	_in_ MS_SRC_PUSH       *p_caller,
	_in_ DEST_QUERY        *p_query);

    virtual void ReadNeeded(
	_in_ MS_SRC_PUSH                *p_caller,
	_in_ const DEST_PUSH_READ_NEEDED_INFO *p_info);

    virtual void EmptyBuffers(
	_in_ MS_SRC_PUSH   *p_caller);

    virtual void CancelReadNeeded(_in_ MS_SRC_PUSH      *p_caller);
    /*<<<<<<<<<<<<<<<<<<<<<<<< class methods >>>>>>>>>>>>>>>>>*/
    static MS_STATUS Init(void);
    static void Term(void);
    static MS_STATUS DeclareMemory(int num_instances);
    SECURITY_FILTER(_in_ ITEM            	*p_item);
    ~SECURITY_FILTER();
    virtual void Reset(_in_ FILTER_ASYNC_CALLBACK callback);

protected:
    MS_SRC_PUSH     		*m_p_attached_src;
    MS_DEST_PUSH    		*m_p_attached_dest;
    ITEM        		*m_p_item;
#if defined(FUSION_MDI)
    /* holds the corresponding object manager. will be sent on each message*/
    RANGE_MGR_SERVER             m_range_mgr_server ;
    /*
      the callback of the current operation executed by security
      If no operation is being executed, this callback will be null
    */
    SECURITY_OPERATION_DONE_CALLBACK m_current_operation_callback;

#endif

    /* FSM state of the security filter */
    SECURITY_STATE     	 	 m_security_state;
    /* currently applied range in descrambler */
    SECURITY_RANGE               m_active_range;

    /* whether currently playing forward */
    XBOOL                        m_is_forward;
    /* whether the speed is smooth rewind*/
    XBOOL                        m_is_smooth_rewind;
    /* when set, this flag indicate that next new packet offset command
     should cause a notification to mdi of the new new position */
    XBOOL                        m_prepare_new_packet_offset;
    /* range needed in new packet offset */
    /* @hack - YB: hack for macroblocks seen in smooth rewind
       when beginning playback at EOF, so RequestRange after the one of new
       packet offset will not remove the active range
    */
    SECURITY_RANGE               m_new_packet_offset_range;

    /* released headers for whom a DataWasRead wasn't received yet */
    HFIFO                        m_pushed_headers;

    /* data that was pushed and for which DataWasRead was received
       from dest filter but is still unreported to the source filter */
    XULONG                       m_unreported_read_bytes;

    /* read needed that is being stalled, because not in active range */
    DEST_PUSH_READ_NEEDED_INFO   m_stalled_read;
    /* flag for knowing whether there is a stalled read
       (if false, stalled_read data is invalid) */
    XBOOL                        m_has_stalled_read;

    /* keep record of last time reported to metadata */
    XBOOL                        m_has_packet_reported_advanced;
    XI64 	                 m_last_packet_reported_time;
    XI64                         m_last_packet_reported;

    XI64                         m_last_read_needed_packet ;
    XI64 	                 m_last_read_needed_start_time ;
    XI64                         m_last_read_needed_end_time ;

private:
    typedef enum _SECURITY_EVENT_TAG
    {
        E_SECURITY_EVENT_TAG_INVALID = 0,
        E_SECURITY_EVENT_TAG_DATA_WAS_READ,
        E_SECURITY_EVENT_TAG_READ_NEEDED,
        E_SECURITY_EVENT_TAG_CANCEL_READ_NEEDED,
        E_SECURITY_EVENT_TAG_NEW_PACKET_OFFSET,
        E_SECURITY_EVENT_TAG_RANGE_NOTIFY,
        E_SECURITY_EVENT_TAG_LAST
    } SECURITY_EVENT_TAG;

    typedef struct _SECURITY_EVENT_DATA_WAS_READ
    {
        MS_STATUS                    ms_status;
        SRC_PUSH_DATA_WAS_READ_INFO  info;
    } SECURITY_EVENT_DATA_WAS_READ;

    typedef struct _SECURITY_EVENT
    {
        SECURITY_EVENT_TAG tag;
        union
        {
    	SECURITY_EVENT_DATA_WAS_READ 	      *p_data_was_read;
    	const DEST_PUSH_READ_NEEDED_INFO      *p_read_needed;
    	const DEST_CMD_NEW_PACKET_OFFSET_DATA *p_new_packet_offset;
        } u;
    } SECURITY_EVENT;

    /* security fsm */
    void SecurityFsm(_in_ SECURITY_EVENT 	*p_event);

    void SecurityFsmChangeState(_in_ SECURITY_STATE  new_state);

    /* security fsm's events handlers */
    void HandleReadNeededEvent(_in_ const DEST_PUSH_READ_NEEDED_INFO *p_read_needed_info);

    void HandleDataWasReadEvent(_in_ SECURITY_EVENT_DATA_WAS_READ   *p_data_was_read);

    void HandleCancelReadNeededEvent();

    void HandleNewPacketOffsetEvent(_in_ const DEST_CMD_NEW_PACKET_OFFSET_DATA *p_new_packet_offset_info);

    void HandleRangeNotifyEvent();

    void RequestRange(_in_ const DEST_PUSH_READ_NEEDED_INFO *p_read_needed);

    void PushMaximumAllowed(_in_ const DEST_PUSH_READ_NEEDED_INFO *p_read_needed);

    void SendReadNeeded(_in_ const DEST_PUSH_READ_NEEDED_INFO *p_info);

    void SendDataWasRead(_in_ SECURITY_EVENT_DATA_WAS_READ *p_data_was_read);

    void CreateAndSendDataWasRead(_in_ MS_STATUS        ms_status);

    void RemoveFromPushedHeaders(_in_ XULONG                 num_bytes,
                                         _in_ XBOOL             processing_done) ;

    void ApplyNewPacketOffset(_in_ const XI64       *p_packet_offset,
    				  _in_ XULONG       	 num_packets,
    				  _in_ const XI64 	*p_packet_time);

    void NotifyMdiOfCurrentPacketPosition(
        _in_ const XI64 		*p_packet_number,
        _in_ const XI64             *p_packet_time);

    void GetRangeFromHeader(_in_  const DEST_CONTENT_HEADER *p_header,
    				_out_ SECURITY_RANGE            *p_range);

    XBOOL CalcNewRangeToRequest(
        _in_  const DEST_PUSH_READ_NEEDED_INFO 	*p_read_needed,
        _out_ SECURITY_RANGE   			*p_range,
        _out_ XI64              			*first_packet_time,
        _out_ XI64              			*end_packet_time);

    /* Helper Functions */
    static void SplitBufferInfoInHeader(_in_ const DEST_CONTENT_HEADER  *p_header,
    				     _in_ XULONG                     split_point,
    				     _out_ DEST_CONTENT_HEADER       *p_begin,
    				     _out_ DEST_CONTENT_HEADER       *p_end);

    XBOOL CheckIfFirstPartInRange(_in_  SECURITY_RANGE   *p_read_needed_range,
    				      _out_ SECURITY_RANGE   *p_first_part);

    XBOOL GetConvergenceWithActiveRange(_in_  const SECURITY_RANGE   *p_read_needed_range,
    					    _out_ SECURITY_RANGE   *p_overlapping_range);

    XBOOL IsInActiveRange(_in_ const SECURITY_RANGE   *p_range);

    static XBOOL IsInfinite(_in_ const SECURITY_RANGE    *p_range);

    /* mdi callbacks and notification functions */

    static void MdiSetPacketNumberComplete(
        _in_   void  *user_data,
        _in_   const MDI_SERVER_INFO *p_info);

    void RangeUpdate(MS_PACKET_NUMBER    start_packet ,
    		    MS_PACKET_NUMBER    end_packet ) ;

    /* jobs - mutual for mor and fusion */
    static void HandlePrepareSecurityQueuesJob(uint32_t        job_id,
    					    JOB_OPERATION   operation,
    					    void            *p_user_data);
    static void HandleOpenMsmRangeFusionJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_job_owner);


#if defined(FUSION_MDI)
    static void RangeSrvRangeNotify(_in_  void             *p_item,
    				 _in_  MS_PACKET_NUMBER  startPacket ,
    				 _in_  MS_PACKET_NUMBER  endPacket) ;

    static void RangeSrvResetNofity (_in_  void     *p_item);

    static uint16_t RetrieveMainComponentPid( ITEM      *p_item);

    /* jobs */
    static void OpenPlaybackSessionComplete(void *          user_data,
    					 MS_STATUS   	 ms_status);
    static void ClosePlaybackSessionComplete(void *          user_data,
    					  MS_STATUS   	 ms_status);

#else  /* !defined FUSION_MDI */

    /* mdi callbacks and notification functions */
    static void MdiReportSpeedComplete(_in_   void *user_data,
    				    _in_   const MDI_SERVER_INFO *p_info);
    static void MdiRequestRangeComplete(_in_   void *		  user_data,
    				     _in_   const MDI_SERVER_INFO *p_info);
    static void MetaRangeNotify (_in_ META_CONTEXT     contextHandle,
    			      _in_ META_PACKET_NUM  startPacketNumber,
    			      _in_ META_PACKET_NUM  endPacketNumber,
    			      _in_ META_PACKET_NUM  currentPacketNumber,
    			      _in_ META_TIME	    currentTime);
    static void MetaPmtNotify   (_in_ META_CONTEXT    contextHandle,
    			      _in_ const void	   *pPmtData,
    			      _in_ int	  	   dataLength,
    			      _in_ META_PACKET_NUM startPacketNumber);
    static void MetaPlayErrorNotify (_in_ META_CONTEXT    contextHandle,
    				  _in_ META_ERROR_TYPE errorType,
    				  _in_ MS_META_STATUS  errorStatus,
    				  _in_ META_PACKET_NUM packetNumber,
    				  _in_ META_TIME       meta_time);
    /* jobs */
    static void HandleSetPacketSizeJob(uint32_t        job_id,
    				    JOB_OPERATION   operation,
    				    void           *p_job_owner);
    static void GetStreamInfoCallback (_in_   void *user_data,
    				    _in_   const MDI_SERVER_INFO   *p_info);
#endif    /* if !FUSION_MDI  */

    /* Printing functions (not compiled in non_debug version) */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
    static const char *SecurityStateToString(_in_ SECURITY_STATE security_state);
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_TRACE1)
    static const char *SecurityEventToString(_in_ SECURITY_EVENT_TAG security_event_tag);
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_TRACE1) */

};
};
#endif
#endif /* SECURITY_H */
