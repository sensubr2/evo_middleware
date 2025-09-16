/*
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: position_tracker filter header file.
  This filter is in charge of:
  tracking the position of the before the injection:
  * reporting current playback packet to MDI
  * raising PMT up
  * Implementing FilterGetPosition before the injection 
  ===========================================================================
  VSS file:    $Workfile:  $    $Revision: 1.1 $
  VSS last change:    $Author: aefraim $    $Date: 2007/08/20 10:10:47 $    $Modtime: $

\*****************************************************************************/

#ifndef POSITION_TRACKER_H
#define POSITION_TRACKER_H

/*****************************************************************************	\
  	\Include files
\*****************************************************************************/

/* system include files */
#include "ms_types.h"
/* project include files */
#include "srcpush.hpp"
#include "destpush.hpp"


/*****************************************************************************	\
  \Definitions
\*****************************************************************************/


/* 
   prototype of the callback function which is called when the position tracker
   completes an aysnch operation .   
   Note: for now, only 'reset' is calling the callback , but this is a generic
   mechanism for future use. 
*/
typedef void (*POSITION_TRACKER_OPERATION_DONE_CALLBACK)(
    _in_ void           *p_user_data,
    _in_ MS_STATUS       ms_status);


#ifdef __cplusplus

namespace MSCPP
{

/* position_tracker filter object */
class POSITION_TRACKER_FILTER : public MS_FILTER, public MS_SRC_PUSH, public MS_DEST_PUSH
{
public:
    /*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_FILTER >>>>>>>>>>>>>>>>>*/
    virtual void AttachFilter(_in_ ITEM                 *p_item,
			      _in_ ATTACH_FILTER_TYPE    type,
				     _in_ void          *p_other);
    virtual void DetachFilter(_in_ ITEM                 *p_item,
			      _in_ ATTACH_FILTER_TYPE    type);
    virtual MS_FILTER 	*GetSource(_in_ ITEM       *p_item);
    virtual MS_FILTER 	*GetDest(_in_ ITEM         *p_item);
    virtual void         Command(_in_ CMD          *p_cmd) ;
	virtual void 	 GetPosition(_in_ GET_POSITION_METHOD      		method,
								_in_ FILTER_GET_POSITION_CALLBACK  	callback,
								_in_ void                             *p_user_data);
    /*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_SRC_PUSH >>>>>>>>>>>>>>>>>*/
    virtual void AttachDest(_in_ ITEM         			*p_item,
			    _in_ MS_DEST_PUSH 	*p_dest);
    
    virtual void 	DetachDest(_in_ ITEM        *p_item);
    
    virtual MS_FILTER 	*SrcPushCast2Filter();
    MS_SRC_PUSH *SrcPushCast2SrcPush();
    
    virtual void Command(_in_ MS_DEST_PUSH 		*p_caller,
			 _in_ const SRC_CMD     *p_command);
    
    virtual void QueryProp(_in_ MS_DEST_PUSH       		*p_caller,
			   _in_out_  SRC_PUSH_QUERY     *p_query);
    
    virtual void SetThreshold(_in_ MS_DEST_PUSH 	*p_caller,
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
	_in_ MS_SRC_PUSH *p_src);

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
    static MS_STATUS 	Init(void);
    static void 	Term(void);
    static MS_STATUS 	DeclareMemory(int num_instances);
    POSITION_TRACKER_FILTER(_in_ ITEM            	*p_item);
    ~POSITION_TRACKER_FILTER();
    void 		Reset(_in_ POSITION_TRACKER_OPERATION_DONE_CALLBACK callback);

protected:
    MS_SRC_PUSH     	*m_p_attached_src;
    MS_DEST_PUSH    	*m_p_attached_dest;
    ITEM        	*m_p_item;

    XI64 	m_last_packet_reported_time;
    XI64 	m_last_packet_reported;
    XBOOL 	m_has_packet_reported_advanced;    

    XBOOL 	m_is_first_new_packet_offset;
    XBOOL 	m_is_smooth_rewind;

private:

    void ApplyNewPacketOffset(_in_ const XI64   *p_packet_offset,				 
			      _in_ const XI64 	*p_packet_time);

    void NotifyMdiOfCurrentPacketPosition(_in_ const XI64 	*p_packet_number,
					  _in_ const XI64       *p_packet_time);
    
    /* mdi callbacks and notification functions */
    static void MdiSetPacketNumberComplete(
	_in_   void  			*user_data,
	_in_   const MDI_SERVER_INFO 	*p_info);
    
#if !defined(FUSION_MDI)
/* mdi callbacks and notification functions */
    static void MdiReportSpeedComplete(_in_   void 			*user_data,
				       _in_   const MDI_SERVER_INFO 	*p_info);
    static void MetaPmtNotify   (_in_ META_CONTEXT    			 contextHandle,
				 _in_ const void	   		*pPmtData,
				 _in_ int	  	   		 dataLength,
				 _in_ META_PACKET_NUM 			 startPacketNumber);
    static void MetaPlayErrorNotify (_in_ META_CONTEXT    		 contextHandle,
				     _in_ META_ERROR_TYPE 		 errorType,
				     _in_ MS_META_STATUS  		 errorStatus,
				     _in_ META_PACKET_NUM 		 packetNumber,
				     _in_ META_TIME       		 meta_time);
    static void HandleSetPacketSizeJob(uint32_t        			 job_id, 
				       JOB_OPERATION   			 operation,
				       void           			*p_job_owner);    
    
#endif    /* if !FUSION_MDI  */
    
};
};
#endif 				// __cplusplus

#endif 


