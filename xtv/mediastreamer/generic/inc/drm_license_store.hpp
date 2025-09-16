/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: DRM LICENSE_STORE filter header file
  \Description:

  ===========================================================================
  file:    $Workfile: drm_license_store.hpp $    $Revision: 1 $
  last change:    $Author: iharush $    $Date: 07/17/12 11:00a $    $Modtime: 07/17/12 11:00a $

\*****************************************************************************/
#ifndef DRM_LICENSE_STORE_FILTER_HPP
#define DRM_LICENSE_STORE_FILTER_HPP


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

#ifdef __cplusplus
extern "C"
{
#endif /* __cplusplus */

#include "mdi_server.h"
#ifdef __cplusplus
}
#endif /* __cplusplus */

/* project include files */
#include "filter.hpp"
#include "srcpush.hpp"
#include "destpush.hpp"
#include "item.hpp"

/* DRM LICENSE_STORE filter object */
#ifdef __cplusplus

namespace MSCPP
{

class DRM_LICENSE_STORE_FILTER : public MS_FILTER, public MS_SRC_PUSH, public MS_DEST_PUSH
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
    virtual void Command(_in_ CMD          *p_cmd);
    /*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_SRC_PUSH >>>>>>>>>>>>>>>>>*/
    virtual void AttachDest(_in_ ITEM *p_item,
			    _in_ MS_DEST_PUSH * p_dest);
    
    virtual void DetachDest(_in_ ITEM *p_item);
    
    virtual void Command(_in_ MS_DEST_PUSH *p_caller,
			 _in_ const SRC_CMD *p_command);
    
    virtual void QueryProp(_in_ MS_DEST_PUSH *p_caller,
			   _in_out_ SRC_PUSH_QUERY *p_query);
    
    virtual void SetThreshold(_in_ MS_DEST_PUSH *p_caller,
			      _in_ XULONG num_bytes);
    
    virtual void DataWasRead(_in_ MS_DEST_PUSH *p_caller,
			     _in_ MS_STATUS ms_status,
			     _in_ const SRC_PUSH_DATA_WAS_READ_INFO *p_info);
    
    virtual void EmptyBuffersDone(_in_ MS_DEST_PUSH *p_caller,
				  _in_ MS_STATUS ms_status);
    
    virtual MS_FILTER *SrcPushCast2Filter();
    
    /*<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_DEST_PUSH >>>>>>>>>>>>>>>>*/
    virtual void AttachSource(_in_ ITEM *p_item,
			      _in_ MS_SRC_PUSH * p_src);
    
    virtual void DetachSource(_in_ ITEM *p_item);
    
    virtual void Command(_in_ MS_SRC_PUSH *p_caller,
			 _in_ const DEST_CMD *p_command);
    
    virtual void QueryProp(_in_ MS_SRC_PUSH *p_caller,
			   _in_out_ DEST_QUERY *p_query);
    
    virtual void ReadNeeded(_in_ MS_SRC_PUSH *p_caller,
			    _in_ const DEST_PUSH_READ_NEEDED_INFO *p_info);
    
    virtual MS_FILTER *DestPushCast2Filter();
    
    virtual void EmptyBuffers(MS_SRC_PUSH* p_caller);
    
    virtual void CancelReadNeeded(MS_SRC_PUSH* p_caller);
    
    /*<<<<<<<<<<<<<<<<<<<<<<<< class methods >>>>>>>>>>>>>>>>>*/
    static MS_STATUS Init(void);
    static void Term(void);
    static MS_STATUS DeclareMemory(int num_instances);
    
    DRM_LICENSE_STORE_FILTER(_in_ ITEM                     *p_item);
    virtual ~DRM_LICENSE_STORE_FILTER();
    
protected:


    enum FSM_STATE
    {
 	E_FSM_STATE_INVALID = 0,
	E_FSM_STATE_UNCONFIGURED,
	E_FSM_STATE_WAITING_READ_NEEDED,
	E_FSM_STATE_WAITING_DATA_WAS_READ,
	E_FSM_STATE_STORING_NEW_INDEX,
	E_FSM_STATE_CANCELING_READ_NEEDED,
	E_FSM_STATE_LAST
    };

    enum FSM_EVENT_TYPE
    {
	E_FSM_EVENT_INVALID = 0,
	E_FSM_EVENT_READ_NEEDED,
	E_FSM_EVENT_DATA_WAS_READ,
	E_FSM_EVENT_INDEX_STORED,
	E_FSM_EVENT_CANCEL_READ_NEEDED,
	E_FSM_EVENT_LAST
    };

    struct READ_NEEDED_DATA
    {
	const DEST_PUSH_READ_NEEDED_INFO *p_info;
    };

    struct DATA_WAS_READ_DATA
    {
	MS_STATUS   				 ms_status;
	const SRC_PUSH_DATA_WAS_READ_INFO 	*p_info;
    };

    struct INDEX_STORED_DATA
    {
	MS_STATUS   	ms_status;
    };
    
    struct CANCEL_READ_NEEDED_DATA
    {
        MS_STATUS       ms_status;
    };


    struct FSM_EVENT
    {
	FSM_EVENT_TYPE type;
	union {
	    READ_NEEDED_DATA 		read_needed_data;
	    DATA_WAS_READ_DATA 		data_was_read_data;
	    INDEX_STORED_DATA 		index_stored_data;
	    CANCEL_READ_NEEDED_DATA     cancel_read_needed_data; 
	}data;
    } ;

    /* fsm handlers functions */
    void Fsm(_in_ FSM_EVENT *p_event);
    void SetFsmState(_in_ FSM_STATE state);

    void HandleReadNeededEvent(_in_ const DEST_PUSH_READ_NEEDED_INFO *p_info);
    void HandleDataWasReadEvent(_in_ DATA_WAS_READ_DATA *p_dwr_data);
    void HandleIndexStoredEvent(_in_ INDEX_STORED_DATA index_stored_data);
    void HandleCancelReadNeededEvent();
   
    void HandleCreateDrmLicenseIndexJob(
	_in_ uint32_t        job_id,
	_in_ JOB_OPERATION   operation);
    
    void HandleConfigureIVOnlyStorageJob(
	_in_ uint32_t        job_id,
	_in_ JOB_OPERATION   operation);

    /* static functions */
    static void HandleCreateDrmLicenseIndexJob(
	_in_ uint32_t        job_id,
	_in_ JOB_OPERATION   operation,
	_in_ void           *p_user_data);

    static void HandleConfigureIVOnlyStorageJob(
	_in_ uint32_t        job_id,
	_in_ JOB_OPERATION   operation,
	_in_ void           *p_user_data);


    static void MdiCreateDRMIndexCallback(
	_in_ void *                 user_data,
	_in_ const MDI_SERVER_INFO  *p_info);

    static void MdiCloseDRMIndexCallback(
	_in_ void *                 user_data,
	_in_ const MDI_SERVER_INFO  *p_info);

    static void MdiStoreDRMIndexCallback(
	_in_ void *                 user_data,
	_in_ const MDI_SERVER_INFO  *p_info);


    /*****************************************************************************\
      \Internal private functions prototypes
    \*****************************************************************************/

    void CreateAndSendEmptyDataWasRead(_in_ MS_STATUS        ms_status);

    /* ToString functions */
    /* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
    const char* DrmStateToString(_in_ FSM_STATE state);
    const char* DrmEventToString(_in_ FSM_EVENT_TYPE type);
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */


    				/* Pointers to item, source and destination */
    ITEM                        *m_p_item;
    MS_SRC_PUSH                 *m_p_attached_src;
    MS_DEST_PUSH                *m_p_attached_dest;

    FSM_STATE           	 m_state;
    DEST_PUSH_READ_NEEDED_INFO 	 m_cached_read_needed;

    /* indexer info */
    MDI_INDEXER_HANDLE  m_mdi_index_handle;
    static uint8_t 	s_index_name[MDI_SERVER_INDEXER_MAX_NAME_SIZE];
    static size_t  	s_index_name_length;

    XBOOL m_should_store_sublicense ;
    XBOOL m_should_store_iv ;
  
    /* The present transcode to disk and transfer assignment that is being stored with MDI */	
    MDI_SERVER_DATA_ASSIGNMENT m_mdi_assignment;
    MS_PACKET_NUMBER m_assignment_packet_number;


/* todo, switch to static const */
/* WP1821: the MDI index name lies in the systemcommon configuration file */
#define DRM_SYSTEMCOMMON_CONFIG_FILE               "systemcommon.cfg"
#define SYSTEMCOMMON_CONFIG_FILE_DRM_INDEX_SECTION "MSM_LICENSE_ID"
#define SYSTEMCOMMON_CONFIG_FILE_DRM_INDEX_NAME    "msm_license_id"

private:


};
};
#endif /* __cplusplus */
#endif /* DRM_LICENSE_STORE_FILTER_HPP */
