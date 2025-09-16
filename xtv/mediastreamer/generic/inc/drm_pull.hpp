/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: DRM pull filter header file
  \Description:

  ===========================================================================
  file:    $Workfile: drm_pull_filter.hpp $    $Revision: 1 $
  last change:    $Author: eturjema $    $Date: 02/14/12 11:00a $    $Modtime: 02/14/12 11:00a $

\*****************************************************************************/
#ifndef DRM_PULL_FILTER_HPP
#define DRM_PULL_FILTER_HPP


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

#ifdef __cplusplus
extern "C"
{
#endif /* __cplusplus */
#include "ms_types.h"
#ifdef __cplusplus
}
#endif /* __cplusplus */

/* project include files */
#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
#include "drm_vgc_client.hpp"
#endif

#ifdef MS_ENABLE_DRM_WITH_GPDMA
#include "drm_gpdma_client.hpp"
#endif

#include "drm_client.hpp"
#include "filter.hpp"
#include "srcpull.hpp"
#include "destpull.hpp"
#include "item.hpp"


/* DRM pull filter object */
#ifdef __cplusplus

namespace MSCPP
{

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
typedef void (*DRM_PULL_SET_BUFFERS_DONE_CB)(_in_  ITEM      *p_item,
					     _in_  MS_STATUS  ms_status);

/*****************************************************************************/

class DRM_PULL_FILTER : public MS_FILTER, public MS_SRC_PULL, public MS_DEST_PULL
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
    /*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_SRC_PULL >>>>>>>>>>>>>>>>>*/
    virtual void AttachDest(_in_ ITEM         *p_item,
                                            _in_ MS_DEST_PULL *p_dest);

    virtual void DetachDest(_in_ ITEM        *p_item);

    virtual void Command(_in_ MS_DEST_PULL   *p_caller,
                                         _in_ const SRC_CMD        *p_command);

    virtual void QueryProp(
        _in_     MS_DEST_PULL       *p_caller,
        _in_out_ SRC_PULL_QUERY     *p_query);

    virtual void Read(_in_ MS_DEST_PULL             *p_caller,
		      _in_ const SRC_PULL_READ_INFO *p_info);

    virtual void CancelRead(
        _in_ MS_DEST_PULL *p_caller);

    virtual MS_FILTER *SrcPullCast2Filter();
    /*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_DEST_PULL >>>>>>>>>>>>>>>>>*/
    virtual void AttachSource(
        _in_ ITEM           *p_item,
        _in_ MS_SRC_PULL    *p_src);

    virtual void DetachSource(
        _in_ ITEM           *p_item);

    virtual void Command(
        _in_ MS_SRC_PULL    *p_caller,
        _in_ const DEST_CMD *p_command);

    virtual void ReadDone (
        _in_ MS_SRC_PULL                    *p_caller,
        _in_ MS_STATUS                       ms_status,
        _in_ const DEST_PULL_READ_DONE_INFO *p_info);

    virtual void QueryProp(   _in_ MS_SRC_PULL              *p_caller,
                                       _in_out_   DEST_QUERY        *p_query);

    virtual MS_FILTER *DestPullCast2Filter(); 
    /*<<<<<<<<<<<<<<<<<<<<<<<< class methods >>>>>>>>>>>>>>>>>*/
    static MS_STATUS Init(void);
    static void Term(void);
    static MS_STATUS DeclareMemory(int num_instances);

    void SetPassThroughMode();
#ifdef ENABLE_CONTENT_STREAMING_PASSTHROUGH_CD
    void UnsetSublicenseIndex();
#endif
    void HandleJob(uint32_t        job_id,
		   JOB_OPERATION   operation);
    
    void SetDrmSessionMode(DRM_SESSION_MODE drm_session_mode,
			   char *p_buffer_device_name);
    
    void SetDrmBuffers(DRM_BUFFER_INFO 			*p_drm_buffer_info,
		       DRM_PULL_SET_BUFFERS_DONE_CB 	 callback);
    
    DRM_PULL_FILTER(_in_ ITEM          *p_item);
    ~DRM_PULL_FILTER();
    
    
protected:


    enum FSM_STATE
    {
 	E_FSM_STATE_INVALID = 0,
	E_FSM_STATE_IDLE,
	E_FSM_STATE_PASS_THROUGH,
	E_FSM_STATE_WAITING_READ,
	E_FSM_STATE_WAITING_READ_DONE,
	E_FSM_STATE_WAITING_SET_SUBLICENSE_DONE,
	E_FSM_STATE_PASS_THROUGH_WAITING_SET_SUBLICENSE_DONE,
	E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK,
	E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK_AUX,
	E_FSM_STATE_CANCELING_SET_SUBLICENSE,
	E_FSM_STATE_CANCELING_PROCESS_CHUNK,
	E_FSM_STATE_LAST
    };

    enum FSM_EVENT_TYPE
    {
	E_FSM_EVENT_INVALID = 0,
	E_FSM_EVENT_DRM_CLIENT_NOTIFY, /* ??*/
	E_FSM_EVENT_DRM_CHUNK_PROCESSED,
	E_FSM_EVENT_DRM_SET_SUBLICENSE_DONE,
	E_FSM_EVENT_READ,
	E_FSM_EVENT_READ_DONE,	
	E_FSM_EVENT_CANCEL_READ,
	E_FSM_EVENT_LAST
    };

    struct DRM_CHUNK_PROCESSED_DATA
    {
	DRM_CLIENT::MS_DRM_STATUS op_status;
	uint32_t cookie;
	unsigned int dest_length;
    };

    struct READ_DATA
    {
	const SRC_PULL_READ_INFO  *p_read_info;
    };

    struct READ_DONE_DATA
    {
        MS_STATUS                            ms_status;
        const DEST_PULL_READ_DONE_INFO      *p_read_done_info;
    };

    struct DRM_SET_SUBLICENSE_DONE
    {
	DRM_CLIENT::MS_DRM_STATUS op_status;
    };


    struct FSM_EVENT
    {
	FSM_EVENT_TYPE type;
	union {
	    DRM_CHUNK_PROCESSED_DATA 	drm_chunk_processed_data;
	    READ_DATA 			read_data;
	    READ_DONE_DATA 		read_done_data;
	    DRM_SET_SUBLICENSE_DONE     set_sublicense_done_data;
	}data;
    } ;

    /* state machine functions */
    void Fsm(_in_ FSM_EVENT *p_event);
    void SetFsmState(_in_ FSM_STATE state);

    void HandleDRMClientNotifyEvent();
    void HandleSetSublicenseDoneEvent(_in_ DRM_SET_SUBLICENSE_DONE data);
    void HandleDRMChunkProcessedEvent(_in_ DRM_CHUNK_PROCESSED_DATA drm_chunk_processed_data);
    void HandleReadEvent(_in_ const SRC_PULL_READ_INFO  *p_read_info);
    void HandleReadDoneEvent(_in_ READ_DONE_DATA *p_read_done_data);
    void HandleCancelReadEvent();

    void ProcessChunk(_in_ char *p_src,
		      _in_ char *p_dest,
		      _in_ uint32_t num_bytes,
		      _in_ bool should_flush_cmd_buff);
    void CancelProcessChunk();

    void CreateAndSendEmptyReadDone(
	_in_ MS_STATUS        ms_status);

    void HandleConfigureDRMJob(_in_ JOB_OPERATION   operation);
    void DoConfigureDRMJob(void);
    void UndoConfigureDRMJob(void);

    void HandleResolveCMDDeviceJob(_in_ JOB_OPERATION   operation);			
    
    void ResolveCMDDeviceCallbackHandler(
	XCONNECTION            xconn,
	RESOLVE_DEVICE_RESULT *p_results,
	int                    num_results);


    void HandleAllocateCMDBufferJob(_in_ JOB_OPERATION   operation);

    void CreateDRMClient();

    void FreeDRMClient();


    /* static function */
    static void MSDRMClientNotifyCb(_in_ void           		*p_user_data,
				    _in_ DRM_CLIENT::MS_DRM_STATUS 	 ms_drm_status,
				    _in_ DRM_CLIENT::OPERATION_INFO 	 operation_info	,_in_ int streamId = -1    );

    static void ResolveCMDDeviceCallback(
	void                  *p_user_data,
	XCONNECTION            xconn,
	RESOLVE_DEVICE_RESULT *p_results,
 	int                    num_results);
    

    /*****************************************************************************\
      \Internal private functions prototypes
    \*****************************************************************************/

    /* ToString functions */
    /* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
    const char* DrmStateToString(_in_ FSM_STATE state);
    const char* DrmEventToString(_in_ FSM_EVENT_TYPE type);
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */
    
/* Pointers to item, source and destination */
    ITEM                        *m_p_item;
    MS_SRC_PULL                 *m_p_attached_src;
    MS_DEST_PULL                *m_p_attached_dest;

    DRM_SESSION_MODE            m_drm_session_mode; /* indicates whether the filter is encrypting or decrypting data */
    char                         m_device_name[NDS_MAX_DEV_LENGTH];
    DRM_PULL_SET_BUFFERS_DONE_CB m_set_buffers_done_cb;

    FSM_STATE           	 m_state;
    DEST_PULL_READ_DONE_INFO 	 m_cached_read_done;
    SRC_PULL_READ_INFO           m_cached_read;
    
    /* Buffer large enough to contain largest possible DRM_CLIENT we will use */
    void                    *m_p_drm_client_inplace;
    /* the drm client */
    DRM_CLIENT              *m_p_drm_client;

    DRM_CLIENT::DRM_NUM_OPERATION   	 m_drm_mode;   
    bool                         m_inplace_supported;
    bool 			 m_is_inplace;
#ifdef ENABLE_CONTENT_STREAMING_PASSTHROUGH_CD
    bool 				m_unset_sub_license;
#endif
    unsigned int 		 m_required_alignment;
    unsigned int                 m_quantum_size_bytes;
    /* The CMD buffer members represents the CMD buffer parameters 
       Note that use of the CMD buffer is optional and dependce on the 
       DRM capabilities (inplace?) and media-connection type (using the graphs) */
    XULONG   	 m_cmd_buffer_size;
    char     	*m_cmd_buffer_address;
    uint32_t 	 m_cmd_buffer_offset;
    char 	 m_cmd_dev_name[32];  
    bool         m_should_flush_cmd_before_dma;

    uint8_t 		m_sub_license_index_buffer[DRM_CLIENT_SUBLICENSE_INDEX_LEN];

    uint32_t            m_sub_license_index_length;

    /* The m_should_halt_on_error member controls on the error handling behaviour of the filter. 
       During playback content, the filter shall return ReadDone error upon error from  
       the DRM. During live content, the filter will issue another Read request.  */
    bool                m_should_halt_on_error; /* Default: false */
    
    /* The m_chached_read_info is required for error handling in Live mode. 
       In that mode, the filter shall issue a new Read request upon error in 
       DRM ProcessChunk. The cached read parameters shall be used in the new
       request.
    */
    SRC_PULL_READ_INFO m_chached_read_info;

private:


};
};
#endif /* __cplusplus */
#endif /* DRM_PULL_FILTER_HPP */
