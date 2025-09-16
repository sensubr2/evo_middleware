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
  file:    $Workfile: drm_push.hpp $    $Revision: 1 $
  last change:    $Author: akatz $    $Date: 02/14/12 11:00a $    $Modtime: 02/14/12 11:00a $

\*****************************************************************************/
#ifndef DRM_PUSH_FILTER_HPP
#define DRM_PUSH_FILTER_HPP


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
#include "srcpush.hpp"
#include "destpush.hpp"
#include "item.hpp"


/* DRM push filter object */
#ifdef __cplusplus

namespace MSCPP
{

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
typedef void (*DRM_PUSH_SET_BUFFERS_DONE_CB)(_in_  ITEM      *p_this,
					     _in_  MS_STATUS  ms_status);

    typedef void (*PREPARE_SEEK_CALLBACK_CB)(_in_  void      *p_user_data,
						 _in_  MS_STATUS  ms_status);

    typedef void (*GET_DRM_INFO_CALLBACK)(_in_ void *user_data, 
					  _in_ char *license, _in_ uint32_t license_length,
					  _in_ char *sublicense, _in_ uint32_t sublicense_length, 
					  _in_ MS_STATUS status);
    
/*****************************************************************************/
class DRM_PUSH_FILTER : public MS_FILTER, public MS_SRC_PUSH, public MS_DEST_PUSH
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
    
	/*<<<<<<<<<<<<<<<<<<<<<<<< class types >>>>>>>>>>>>>>>>>>>*/
	enum DRM_ERROR_HANDLING_MODE
	{
	    DRM_ERROR_HANDLING_MODE_INVALID = 0,
	    DRM_ERROR_HANDLING_MODE_IGNORE_AUTHORIZATION_ERROR,
	    DRM_ERROR_HANDLING_MODE_FAIL_STREAMING_AUTHORIZATION_ERROR,
	    DRM_ERROR_HANDLING_MODE_FAIL_ALL_AUTHORIZATION_ERROR,
	    DRM_ERROR_HANDLING_MODE_LAST
	};
    /*<<<<<<<<<<<<<<<<<<<<<<<< class methods >>>>>>>>>>>>>>>>>*/
    static MS_STATUS Init(void);
    static void Term(void);
    static MS_STATUS DeclareMemory(int num_instances);

    void SetPassThroughMode();
	    
	void GetDRMInfo(void *user_data, 
			GET_DRM_INFO_CALLBACK callback);
    	
    DRM_PUSH_FILTER(_in_ ITEM                     *p_item);
    ~DRM_PUSH_FILTER();

    void HandleJob(uint32_t        job_id,
		   JOB_OPERATION   operation);
    
    void SetDrmSessionMode(DRM_SESSION_MODE drm_session_mode,
			   char *p_buffer_device_name);
    
    void SetDrmBuffers(DRM_BUFFER_INFO *p_drm_buffer_info,
		       DRM_PUSH_SET_BUFFERS_DONE_CB callback);
    
	void PrepareForSeek(void 			*p_user_data,
			    PREPARE_SEEK_CALLBACK_CB  	 callback);
	
	void SetDRMErrorHandlingMode(DRM_ERROR_HANDLING_MODE mode);

	
protected:


    enum FSM_STATE
    {
 	E_FSM_STATE_INVALID = 0,
	E_FSM_STATE_IDLE,
	E_FSM_STATE_PASS_THROUGH,
	E_FSM_STATE_WAITING_READ_NEEDED,
	E_FSM_STATE_WAITING_DATA_WAS_READ,
	E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK,
	E_FSM_STATE_WAITING_DRM_PROCESS_CHUNK_AUX,
	E_FSM_STATE_GETTING_NEW_INFO,
	E_FSM_STATE_GETTING_NEW_INFO_AUX,
	    E_FSM_STATE_PREPARING_FOR_SEEK,
	    E_FSM_STATE_GETTING_NEW_INFO_OUT_OF_BAND,
	    E_FSM_STATE_GETTING_NEW_INFO_OUT_OF_BAND_PASSTHROUGH,
	E_FSM_STATE_CANCELING_READ_NEEDED,
	    E_FSM_STATE_CANCELING_PROCESS_CHUNK,
	    E_FSM_STATE_CANCELING_GETTING_NEW_INFO,
	E_FSM_STATE_LAST
    };

    enum FSM_EVENT_TYPE
    {
	E_FSM_EVENT_INVALID = 0,
	E_FSM_EVENT_DRM_CLIENT_NOTIFY,
	E_FSM_EVENT_DRM_CHUNK_PROCESSED,
	E_FSM_EVENT_READ_NEEDED,
	E_FSM_EVENT_DATA_WAS_READ,
	E_FSM_EVENT_GOT_INFO,
	    E_FSM_EVENT_GET_INFO_OUT_OF_BAND,
	    E_FSM_EVENT_PREPARE_FOR_SEEK,
	E_FSM_EVENT_CANCEL_READ_NEEDED,
	    E_FSM_EVENT_SET_DRM_ERROR_HANDLING_MODE,
	E_FSM_EVENT_LAST
    };

	struct DRM_ERROR_HANDLING_MODE_DATA
	{
	    DRM_ERROR_HANDLING_MODE mode;
	};
	
    struct DRM_CHUNK_PROCESSED_DATA
    {
	DRM_CLIENT::MS_DRM_STATUS 	 op_status;
	uint32_t 			 cookie;
	unsigned int 			 dest_length;
	uint8_t 			*p_iv;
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
    struct GOT_DRM_INFO_DATA
    {
	MS_STATUS   	ms_status;
	unsigned int 	sub_license_size;
	unsigned int 	raw_license_size;
    };

	struct GET_DRM_INFO_OUT_OF_BAND
	{
	    void *user_data;
	    GET_DRM_INFO_CALLBACK callback;
	};
	
	/* used to save the info of the caller when going ot perform async operation in seek prepration */
	struct PREPARE_SEEK_CALLER_INFO
	{
	    void 			*p_user_data;
	    PREPARE_SEEK_CALLBACK_CB 	 callback;
	};

    struct FSM_EVENT
    {
	FSM_EVENT_TYPE type;
	union {
	    DRM_CHUNK_PROCESSED_DATA 	drm_chunk_processed_data;
	    READ_NEEDED_DATA 		read_needed_data;
	    DATA_WAS_READ_DATA 		data_was_read_data;
	    GOT_DRM_INFO_DATA 		got_drm_info_data;
		GET_DRM_INFO_OUT_OF_BAND        get_drm_info_out_of_band_data;
		DRM_ERROR_HANDLING_MODE_DATA drm_error_handling_mode_data;
	}data;
    } ;

    /* fsm handlers functions */
    void Fsm(_in_ FSM_EVENT *p_event);
    void SetFsmState(_in_ FSM_STATE state);
    void HandleDRMClientNotifyEvent();
    void HandleDRMChunkProcessedEvent(_in_ DRM_CHUNK_PROCESSED_DATA drm_chunk_processed_data);
    void HandleReadNeededEvent(_in_ const DEST_PUSH_READ_NEEDED_INFO *p_info);
    void HandleDataWasReadEvent(_in_ DATA_WAS_READ_DATA *p_dwr_data);
    void HandleGotDrmInfoEvent(_in_ MS_STATUS ms_status);
    void SendReadNeededRequest(_in_  DEST_PUSH_READ_NEEDED_INFO  *p_read_needed_info);
    void HandleCancelReadNeededEvent();
	void HandlePrepareForSeek();
	void HandleGetDRMInfoOutBand(GET_DRM_INFO_OUT_OF_BAND caller_info);
	void HandleSetErrorHandlingMode(DRM_ERROR_HANDLING_MODE_DATA drm_mode_data);
	
	void HandleDRMChunkProcessedNoError(_in_ DRM_CHUNK_PROCESSED_DATA drm_chunk_processed_data);
	void HandleDRMChunkProcessedNewInfo(_in_ DRM_CHUNK_PROCESSED_DATA drm_chunk_processed_data);
    
	void ProcessChunk(_in_ char *p_src, 
			  _in_ char *p_dest, 
			  _in_ uint32_t length, 
			  _in_ bool should_flush_cmd_buff,
			  _in_ uint8_t *iv);
        void CancelProcessChunk();
        void CreateAndSendEmptyDataWasRead(_in_ MS_STATUS ms_status);
    void HandleConfigureDRMJob(_in_ JOB_OPERATION   operation);
    void DoConfigureDRMJob(void);
    void UndoConfigureDRMJob(void);
    void InsertLicenseAndIssueRN(_in_ const DEST_PUSH_READ_NEEDED_INFO *p_info);

    static void HandleGetDrmInfoJob(uint32_t        	 job_id, 
				    JOB_OPERATION   	 operation,
				    void           	*p_job_owner);
    
    static void HandleGetDrmLicenseForTransferJob(uint32_t        	 job_id, 
						JOB_OPERATION   	 operation,
						void           	*p_job_owner);  


    void HandleResolveCMDDeviceJob(_in_ JOB_OPERATION   operation);			
       
    void ResolveCMDDeviceCallbackHandler(
	XCONNECTION            xconn,
	RESOLVE_DEVICE_RESULT *p_results,
	int                    num_results);

    void HandleAllocateCMDBufferJob(_in_ JOB_OPERATION   operation);

    void CreateDRMClient();

    void FreeDRMClient();
        
    static void MSDRMClientNotifyCb(_in_ void           		*p_user_data,
				    _in_ DRM_CLIENT::MS_DRM_STATUS 	 ms_drm_status,
				    _in_ DRM_CLIENT::OPERATION_INFO 	 operation_info,
				    _in_ int streamId =-1);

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
	const char* DrmErrorHandlingModeToString(_in_ DRM_ERROR_HANDLING_MODE mode);
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

    /* @hack: erez- The following member disables calls to MSM_INDEXER if set.
     The member should be removed once the MSM_INDEXER logic will be removed 
     from this module */
    bool                       m_should_ignore_msm_indexer;

    				/* Pointers to item, source and destination */
    ITEM                        *m_p_item;
    MS_SRC_PUSH                 *m_p_attached_src;
    MS_DEST_PUSH                *m_p_attached_dest;

	DRM_SESSION_MODE            m_drm_session_mode; /* indicates whether the filter is 
							   encrypting or decrypting data */
    char                         m_device_name[NDS_MAX_DEV_LENGTH];

    DRM_PUSH_SET_BUFFERS_DONE_CB m_set_buffers_done_cb; 
    FSM_STATE           	 m_state;
    DEST_PUSH_READ_NEEDED_INFO 	 m_cached_read_needed;

    /* The field will be set to true if the DRM operation shouldn't be 'inplace'.
       The operation will not be 'inplace' if:
         1. The DRM device does not support inplace operation.
         2. The media-connection type forces the use of another buffer (i.e. live to net).
       Note: The member m_inplace_supported determines whether device supports inplace or not.
             The value of m_is_inplace is not necessarily equal to m_inplace_supported */
    bool m_is_inplace;

    /* indicates if IV is needed to be supplied to VGDRM each process chunk call.
       IV is needed for DRM CBC encryption only (not in EBC) */
    bool m_is_iv_needed;
    
	
	bool m_is_during_seek;

    /* The CMD buffer members represents the CMD buffer parameters 
       Note that use of the CMD buffer is optional and dependce on the 
       DRM capabilities (inplace?) and media-connection type (using the graphs) */
    XULONG   	 m_cmd_buffer_size;
    char     	*m_cmd_buffer_address;
    uint32_t 	 m_cmd_buffer_offset;
    char 	 m_cmd_dev_name[32]; 
    char     *m_cmd_buffer_initial_address; /* The initial address of the buffer should be kept,
						   as the module might used an aligned address, 
						   kept in m_cmd_buffer_address. 
						   m_cmd_buffer_initial_address will be then used for
						   free(..) */
	bool             m_should_flush_cmd_before_dma;

    /* Buffer large enough to contain largest possible DRM_CLIENT we will use */
    void                    *m_p_drm_client_inplace;
    /* the drm client */
    DRM_CLIENT              *m_p_drm_client;

    DRM_CLIENT::DRM_NUM_OPERATION   m_num_operations;   

    bool 			 m_inplace_supported;
    unsigned int 		 m_required_alignment;
    unsigned int                 m_quantum_size_bytes;

    
    DRM_INFO_BUFFERS    m_drm_info_buffers;
    char                m_sub_license_index_buffer[DRM_CLIENT_SUBLICENSE_INDEX_LEN];
    /* memory to m_p_raw_license_buffer will be allocated only when license buffer is needed, and since it can reach till 100k its taken by mallocing from memory manager */
    char				*m_p_raw_license_buffer;

    char                m_current_iv_buffer[16]; /* used to be sent in HTTP headers to remote client */
    char                m_next_iv_buffer[16];    /* used to be passed to DRM in process chunk calls */

    XBOOL               m_was_first_iv_sent;
    uint32_t            m_current_drm_info_operation_bitmask;

    /* used for some async operations that can be performed either from job or just in stready state,
     so we'll have indication whether JobDone reporting is required */
    bool m_is_performing_job_to_read_iv;
	/* The struct stores the user data and callback address of the caller of GetDRMINFO(...) */
	GET_DRM_INFO_OUT_OF_BAND m_drm_info_caller;

	/* The struct stores the user data and callback address of the caller of PrepareForSeek(...) */
	PREPARE_SEEK_CALLER_INFO m_preapare_seek_caller;

	DRM_ERROR_HANDLING_MODE m_drm_error_handling_mode;
	
private:

};
};
#endif /* __cplusplus */
#endif /* DRM_PUSH_FILTER_HPP */
