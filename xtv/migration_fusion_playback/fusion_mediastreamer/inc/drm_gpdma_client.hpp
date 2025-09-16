/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: DRM GPDMA client object header file
  \Description:

  ===========================================================================
  file:    $Workfile: drm_gpdma_client.hpp $    $Revision: 1 $
  last change:    $Author: akatz $    $Date: 02/14/12 11:00a $    $Modtime: 02/14/12 11:00a $

\*****************************************************************************/
#ifndef DRM_GPDMA_CLIENT_HPP
#define DRM_GPDMA_CLIENT_HPP


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#ifdef __cplusplus
extern "C"
{
#endif /* __cplusplus */

#include "cdi_server.h"
#ifdef __cplusplus
}
#endif /* __cplusplus */
#ifdef __cplusplus

#include "drm_client.hpp"

/*****************************************************************************\
\Definitions
\*****************************************************************************/
#define DO_NOT_USE_SCRAMBLING_MODE      0
#define USE_SCRAMBLING_MODE             1

/*****************************************************************************\
  \Class Definitions
\*****************************************************************************/
namespace MSCPP
{
    class DRM_GPDMA_CLIENT : public DRM_CLIENT, private virtual NonCopyable
    {
    public:
	
	static MS_STATUS Init();
	static void Term();
	
	virtual void DoConfigure(DRM_IDENTIFIER 	drm_id,
				 const char *   	src_dev_name,
				 uint32_t       	src_base_offset,
				 const char *   	dest_dev_name,
				 uint32_t       	dest_base_offset,
				 DRM_SESSION_MODE   	drm_session_mode);
	
	virtual void DoUnconfigure();
	virtual void DoSetBuffers(_in_ char * srcAddress,
				  _in_ uint32_t srcSize,
				  _in_ DeviceInstance src_device_instance,
				  _in_ char * destAddress,
				  _in_ uint32_t destSize,
				  _in_ DeviceInstance dest_device_instance); /* does need undo? */
	
	virtual void DoProcessChunk(_in_ char *p_src,
				    _in_ char *p_intermediate,
				    _in_ char *p_dest,
				    _in_ unsigned int num_bytes,
				    _in_ FLUSH_INFO   *p_flush_info,
				    _in_ uint8_t *iv = 0,
				    _in_ unsigned int garbage_before = 0,
				    _in_ unsigned int garbage_after  = 0);

	virtual void DoSetChunkProperties(_in_ uint32_t part_of_chunk_bitmask,
					  _in_ DRM_CHUNK_POLARITY polarity,
					  _in_ bool dtcp_flag);
		
	virtual void DoGetDrmInfoByType(_in_ uint32_t drm_info_bitmask, 
					_in_ DRM_INFO_BUFFERS  *p_drm_info_buffers);
	
	virtual void DoSetSublicenseIndex(_in_ uint8_t *sub_license_buffer, 
					  _in_ unsigned int sub_license_size);
	
	DRM_GPDMA_CLIENT(_in_ TRACE_ASSOCIATION *p_parent);
	virtual ~DRM_GPDMA_CLIENT();
	
    private:
	
	/* Will simply hold the blocks to inject. */
        struct GPDMA_CHANNEL_BLOCK_DATA
        {
            GPDMAChannelBlock    block[1];
        };
	
	/** 
	 * @brief The method will configure the GPDMA object. 
	 * @return MS_STATUS The function will return MS_STATUS_OK upon success, MS_STATUS_ERROR otherwise.
	 * 
	 * @temporal asynchronous, long 
	 * @sa 
	 */
	MS_STATUS Prepare();
	
        /**
	   @brief	    The method will set a GPDMA device name to the object. The name will be later used to open the device.
	   @param[in]    dev_name a C string which holds the device name. The string will be copied.
	   @return       MS_STATUS The function will return MS_STATUS_OK upon success, MS_STATUS_ERROR otherwise.
          @temporal     Synchronous
         */
	MS_STATUS SetDeviceName(_in_ const char    *dev_name);

	/** 
	 * @brief will set the members  m_gpdma_source_base_address and m_gpdma_source_buffer_size 
	 *        with the given params
	 *
	 * @param srcAddress the src buffer address
	 * @param srcSize the src buffer size
	 * 
	 * @return MS_STATUS_OK
	 * 
	 * @temporal synchronous, immediate 
	 */
	MS_STATUS SetSrcBuffer(_in_ char * srcAddress,
			       _in_ uint32_t srcSize);

	/** 
	 * @brief will set the members  m_gpdma_dest_base_address and m_gpdma_dest_buffer_size
         *        with the given params
	 * 
	 * @param destAddress the dest buffer address
	 * @param destSize the dest buffer size
	 * 
	 * @return MS_STATUS_OK
	 * 
	 * @temporal synchronous, immediate 
	 */
	MS_STATUS SetDestBuffer(_in_ char * destAddress,
				_in_ uint32_t destSize);
	
	/** 
	 * @brief will call EVENTMGR::RegisterEventNfyFunc to register for GPDMA events
	 * 
	 * 
	 * @temporal synchronous, immediate 
	 */
	void RegisterForEvents(void);

	/** 
	 * @brief will call CDISERVER_StartGPDMAChannelList with the given chunk info to process
	 * 
	 * @param p_src a pointer to the src buffer 
	 * @param p_dest a pointer to the dest buffer
	 * @param num_bytes the num_bytes to process
	 * 
	 * @temporal asynchronous, long 
	 */
	void StartGPDMAChannelList(_in_ char *p_src,
				   _in_ char *p_dest,
				   _in_ unsigned int num_bytes,
				   _in_ FLUSH_INFO   *p_flush_info);

	/** 
	 * @brief the callback function for CDI call to start GPDMA channel list 
	 *        this function will do nothing
	 * @param p_data 
	 * 
	 * @temporal synchronous, immediate 
	 */
        static void StartGPDMAChannelListCallback(_in_ CDISERVER_NFY_DATA *p_data);
	
	/** 
	 * @brief the callback function for CDI call to prepare the GPDMA device
	 * 
	 * @param p_data 
	 * 
	 * @temporal asynchronous, long 
	 */
        static void PrepareGPDMADevicesCallback(_in_ CDISERVER_NFY_DATA *p_data);
	
	/** 
	 * @brief the callback function for CDI call to subscribe for GPDMA events
	 *        will send a CONFIGURED msg to the filter
	 * @param p_data 
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 */
        static void GPDMASubscribeEventsCallback(_in_ CDISERVER_NFY_DATA *p_data);
	
	/** 
	 * @brief the callback function for CDI call to get the GPDMA events, after an event occured
	 *        will send a CHUNK_PROCESSED msg to the filter.
	 * 
	 * @param p_data 
	 * 
	 * @temporal synchronous, immediate 
	 * @sa 
	 */
        static void GetEventCallback(_in_ CDISERVER_NFY_DATA *p_data);

	/** 
	 * @brief the callback function for CDI call to terminate the GPDMA device
	 *        will send an UNCONFIGURED msg to the filter.
	 * 
	 * @param p_data 
	 * 
	 * @temporal synchronous, immediate 
	 * @sa 
	 */
        static void TerminateGPDMADevicesCallback(_in_ CDISERVER_NFY_DATA *p_data);

        /**
          @brief    The function will be called upon init in order to switch to the EVENTMGR thread.
          @return   void
          @temporal
         */
        static void CallGPDMAInit(void);

        /**
          @brief    This function will be called by the EVENTMGR thread upon init.
          @param    nfy_data
          @return   void
          @temporal
         */
        static void CallGPDMAInitCallback(_in_ EVENTMGR_NFY_DATA nfy_data);

        /**
          @brief    The function will be called upon term in order to switch to the EVENTMGR thread.
          @return   void
          @temporal
         */
        static void CallGPDMATerm(void);

        /**
          @brief    This function will be called by the EVENTMGR thread upon termination.
          @param    nfy_data
          @return   void
          @temporal
         */
        static void CallGPDMATermCallback(_in_ EVENTMGR_NFY_DATA nfy_data);
	/** 
	 * @brief This function will be called by the EVENTMGR thread after CDI_SERVER_RegisterGPDMA.
	 *        this function will do nothing.
	 * 
	 * @param p_data 
	 * 
	 * @temporal synchronous, immediate 
	 * @sa 
	 */
        static void RegisterGPDMACallback(_in_ CDISERVER_NFY_DATA *p_data);

	/** 
	 * @brief this function will be called by EVENTMGR thread when a GPDMA event occured
	 * @pre call EVENTMGR::RegisterEventNfyFunc
	 * 
	 * @param data 
	 * 
	 * @temporal asynchronous, long 
	 * @sa 
	 */
        static void GPDMAEventCallback(_in_ EVENTMGR_NFY_DATA data);

	/** 
	 * @brief the handler for the function GPDMAEventCallback
	 * @pre call GPDMAEventCallback
	 * 
	 * @param data 
	 * 
	 * @temporal asynchronous, long 
	 */
        void GPDMAEventHandler(_in_ EVENTMGR_NFY_DATA data);


	/** 
	 * @brief will be called by DoConfigure to resolve the GPDMA device
	 * 
	 * 
	 * 
	 * @temporal asynchronous, long 
	 */
	void ResolveGPDMADevice();

	/** 
	 * @brief the callback function for DEVRESOLVER_ResolveDevice
	 * @pre call DEVRESOLVER_ResolveDevice
	 * 
	 * @param p_user_data 
	 * @param xconn 
	 * @param p_results 
	 * @param num_results 
	 * 
	 * @temporal synchronous, immediate
	 */
	static void ResolveGPDMADeviceCallback(void                  *p_user_data,
					       XCONNECTION            xconn,
					       RESOLVE_DEVICE_RESULT *p_results,
					       int                    num_results);
	
	/** 
	 * @brief the handler for the ResolveGPDMADeviceCallback
	 * 
	 * @param xconn 
	 * @param p_results 
	 * @param num_results 
	 * 
	 * @temporal synchronous, immediate 
	 */
	void ResolveGPDMADeviceCallbackHandler(XCONNECTION            xconn,
					       RESOLVE_DEVICE_RESULT *p_results,
					       int                    num_results);
	

	/* members */
        char                        	 m_gpdma_dev_name[NDS_MAX_DEV_LENGTH];	/* the GPDMA device name, will be used for the device prepare stage */
        int                         	 m_gpdma_fd;	                /*The GPDMA fd - handler*/
        char                        	 m_gpdma_source_dev_name[NDS_MAX_DEV_LENGTH];	/* The name of the src device*/
        uint32_t                    	 m_gpdma_source_buffer_offset;	/*The offset in the src buffer*/
        char                        	*m_gpdma_source_base_address;	/*The address of the start of the src buffer*/
        uint32_t                    	 m_gpdma_source_buffer_size;	/*The size of the src buffer*/
        char                        	 m_gpdma_dest_dev_name[NDS_MAX_DEV_LENGTH];	/* The name of the dest device*/
        uint32_t                    	 m_gpdma_dest_base_offset;	/*The offset in the dest buffer*/
        char                        	*m_gpdma_dest_base_address;	/*The address of the start of the dest buffer*/
        uint32_t                    	 m_gpdma_dest_buffer_size;	/*The size of the dest buffer*/

        uint8_t                     	 m_max_block_lists;	        /*The GPDMA device capabilities */
        uint8_t                     	 m_max_blocks_in_block_list;	/*The GPDMA device capabilities */
        uint8_t                     	 m_required_alignment;	        /*The GPDMA device capabilities */
        size_t                      	 m_max_block_length;	        /*The GPDMA device capabilities */
	size_t                      	 m_min_block_length;	        /*The GPDMA device capabilities */
	size_t                      	 m_block_length_step;	        /*The GPDMA device capabilities */
        XULONG                      	 m_gpdma_event_reg_handle;	/*The event manager handler*/	

        GPDMAChannelListAddBlock    	 m_gpdma_channel_list;	        /*The GPDMA channel list*/ 
        GPDMA_CHANNEL_BLOCK_DATA    	 m_gpdma_data_block;	        /*The GPDMA data block*/


    };
};
#endif /* __cplusplus */
#endif /* DRM_GPDMA_CLIENT_HPP */
