/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: DRM client h file
  \Description:

   normal flow should be :
Init,

new ,
Prepare ,
cb - prepare done
[ConfigureBuffers ,
cb - configure done]
ProcessChunk (x times)
cb - chunk proccessed

free
cb - free done
delete

Term


  ===========================================================================
  file:    $Workfile: drm_client.hpp $    $Revision: 1 $
  last change:    $Author: akatz $    $Date: 02/14/12 11:00a $    $Modtime: 02/14/12 11:00a $

\*****************************************************************************/
#ifndef DRM_CLIENT_HPP
#define DRM_CLIENT_HPP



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
#ifdef __cplusplus

#include "timer.hpp"
#include "trace_association.hpp"




namespace MSCPP
{

class DRM_CLIENT : public TRACE_ASSOCIATION
{
public:

    enum DRM_PART_OF_CHUNK
    {
	DRM_PART_OF_CHUNK_INVALID = 0,
	DRM_PART_OF_CHUNK_FIRST   = 1,
	DRM_PART_OF_CHUNK_MIDDLE  = 2,
	DRM_PART_OF_CHUNK_LAST    = 4
    };

    enum DRM_CHUNK_POLARITY
    {
	DRM_CHUNK_POLARITY_INVALID = 0,
	DRM_CHUNK_POLARITY_ODD,
	DRM_CHUNK_POLARITY_EVEN
    };

    enum DRM_HARDENING_SERVICE
    {
        DRM_HARDENING_SERVICE_INVALID   = 0,
        DRM_HARDENING_SERVICE_PLAYREADY = 1,
        DRM_HARDENING_SERVICE_NETFLIX   = 2, 
        DRM_HARDENING_SERVICE_CLEARKEY  = 3,
        DRM_HARDENING_SERVICE_DTCP      = 4,
        DRM_HARDENING_SERVICE_LAST      = 5,      
    };

    enum DRM_ALGORITHM_TYPE
    {
        DRM_ALGORITHM_TYPE_AES_CTR = 0,
        DRM_ALGORITHM_TYPE_AES_CBC = 1,
        DRM_ALGORITHM_TYPE_AES_CBC_PKCS7 = 2,
    };

    struct DRM_IDENTIFIER
    {
	uint8_t		*license_identifier;
	uint32_t 	 license_identifier_len;
    };

    enum MS_DRM_STATUS
    {
	MS_DRM_STATUS_OK = 0,
	MS_DRM_STATUS_ERROR,
	MS_DRM_STATUS_OK_NEW_INDEX,
	MS_DRM_STATUS_NEW_LICENSE,
	MS_DRM_STATUS_NEW_INDEX_AND_LICENSE,
	MS_DRM_STATUS_AUTH_ERROR,
	MS_DRM_STATUS_AUTH_ERROR_NEW_INDEX,
	MS_DRM_STATUS_HW_ERROR,
	MS_DRM_STATUS_LAST
    };

    /*
      enum for operation type, to be used in the struct
     */
    enum DRM_OPERATION_TYPE
    {
	E_DRM_OPERATION_INVALID = 0,
	E_DRM_OPERATION_CONFIGURE,
	E_DRM_OPERATION_SET_BUFFERS,
	E_DRM_OPERATION_SET_CHUNK_PROPERTIES,
	E_DRM_OPERATION_SET_LICENSEINFO_BYTYPE,
	E_DRM_OPERATION_PROCESS_CHUNK,
	E_DRM_OPERATION_UNCONFIGURE,
	E_DRM_OPERATION_NOTIFICATION,
	E_DRM_OPERATION_GET_DRM_INFO,
	E_DRM_OPERATION_SET_SUBLICENSE,
	E_DRM_OPERATION_CANCEL_PROCESS_CHUNK,
	E_DRM_OPERATION_LAST
    };


    /*
       enum for number of operation that should be performed on a single chunk.
       incase of ZERO_OPERATION, so need to call ProcessChunk.
     */
    enum DRM_NUM_OPERATION
    {
 	E_DRM_NUM_OPERATIONS_INVALID = 0,
	E_DRM_NUM_OPERATIONS_ZERO_OPERATIONS,
	E_DRM_NUM_OPERATIONS_ONE_OPERATIONS,
	E_DRM_NUM_OPERATIONS_TWO_OPERATIONS,
	E_DRM_NUM_OPERATIONS_LAST
    };

    enum
    {
	E_DRM_DEFAULT_TIMEOUT = 1000, /* 650,  80,  3000,*/
    };

    struct CONFIGURE_OPERTAION_INFO
    {
	DRM_NUM_OPERATION 	num_op;
	bool 			inplace_supported;
	unsigned int 		alignment;
	unsigned int 		quantum_size_bytes;
	unsigned int 		chunk_size_min_bytes;
	unsigned int 		chunk_size_max_bytes;
	bool                    is_polarity_needed;
	bool                    is_iv_needed;
	uint8_t                 iv_length;
    };

    struct GOT_INFO
    {	unsigned int sub_license_size;
	unsigned int raw_license_size;
    };

    struct CHUNK_PROCESSED_INFO
    {
	unsigned int 	 chunk_size;
	uint8_t 	*p_iv;
    };

    struct OPERATION_INFO
    {
	DRM_OPERATION_TYPE type;
	union
	{
	    CONFIGURE_OPERTAION_INFO 	configure_op_info;
	    GOT_INFO 	                got_info;
	    CHUNK_PROCESSED_INFO        chunk_processed_info;
	}u;
    };

    /**
     * @brief callback function which the client register (in configure method),
     * and is being used to notify operation done for all oepration type.
     * the cb is being called on event mgr thread.
     *
     * @param MS_DRM_ClientNotify
     *
     * @temporal synchronous/asynchronous, immediate/long
     */
    typedef void (*MS_DRM_ClientNotify) (void 		*p_user_data,
					 MS_DRM_STATUS 	 status,
					 OPERATION_INFO  op_info,
					 int streamId);

    virtual ~DRM_CLIENT();

    /**
     * @brief configure the drm client to be prepared for working.
     *        register the given p_user_notify_func and p_user_data to be used in all async function latter on.
     *        the operation is done once the cb return with op_type E_DRM_OPERATION_CONFIGURE
     * @pre the object is constructed, but wasn't Configured yet.
     *
     * @param p_user_data gigo for the client usage (usually its 'this')
     * @param p_user_notify_func callback function of the client to be called on all async function (e.g. Configure, ProcessChunk)
     * @param drm_id identifer to match this object with the connection
     *
     * @temporal asynchronous, long
     */
    virtual void Configure(
	void 			*p_user_data,
	MS_DRM_ClientNotify 	 p_user_notify_func,
	DRM_IDENTIFIER 		 drm_id,
	const char *             src_dev_name,
	uint32_t            	 src_base_offset,
	const char *        	 dest_dev_name,
	uint32_t            	 dest_base_offset,
	XCONNECTION              xcon,
	DRM_SESSION_MODE         drm_session_mode);

    /**
     * @brief configure the drm client to be prepared for working.
     *        register the given p_user_notify_func and p_user_data to be used in all async function latter on.
     *        the operation is done once the cb return with op_type E_DRM_OPERATION_CONFIGURE
     * @pre the object is constructed, but wasn't Configured yet.
     *
     * @param p_user_data gigo for the client usage (usually its 'this')
     * @param p_user_notify_func callback function of the client to be called on all async function (e.g. Configure, ProcessChunk)
     * @param hardening_service: type of the hardening service required, see DRM_HARDENING_SERVICE
     * @param src_device_instance, dest_device_instace: CDI device instance of the source and destination;
     can be same in case if in-place operation 
     * @temporal asynchronous, long
     */
    virtual void Configure(
        void            *p_user_data,
        MS_DRM_ClientNotify      p_user_notify_func,
        XCONNECTION              xcon,
        DRM_HARDENING_SERVICE hardening_service,
        DeviceInstance src_device_instance,
        DeviceInstance dest_device_instance);

    /**
     * @brief unconfigure the drm client object,
     *        after calling this function calling ProcessChunk isn't allowed
     *        the operation is done once the cb return with op_type E_DRM_OPERATION_UNCONFIGURED
     * @pre Configure was done
     *
     * @temporal asynchronous, long
     */
    virtual void Unconfigure();

    /**
     * @brief set buffer information
     * @pre configure was done successfully.
     *
     * @temporal asynchronous, long
     */
    virtual void SetBuffers(	_in_ char * srcAddress,
				_in_ uint32_t srcSize,
				_in_ DeviceInstance src_device_instance,
				_in_ char * destAddress,
				_in_ uint32_t destSize,
				_in_ DeviceInstance dest_device_instance); /* does need undo? */
/**
     * @brief process the given chunk
     * @pre configure & SetBuffers was done successfully.
     *
     * @param p_src
     * @param p_intermediate
     * @param p_dest
     * @param num_bytes
     * @param p_flush_info  - since ProcessChunk includes DMA operation, if the buffer memory is cached,
     *                        we first need to flush the cached data.
     * @param iv (optional)
     * @param streamId (optional)
     * @temporal asynchronous, long
     */
    virtual void ProcessChunk(_in_ char *p_src,
			      _in_ char *p_intermediate,
			      _in_ char *p_dest,
			      _in_ unsigned int num_bytes,
			      _in_ FLUSH_INFO   *p_flush_info,
			      _in_ uint8_t *iv = 0,
			      _in_ int  streamId = -1);

/**
 * @brief process the given chunk
 * @pre configure & SetBuffers was done successfully.
 *
 * @param p_buffer_source
 * @param p_intermediate
 * @param p_dest
 * @param data_length
 * @param p_flush_info  - since ProcessChunk includes DMA operation, if the buffer memory is cached,
 *                        we first need to flush the cached data.
 * @param p_drm_string_array - array for DRM metadata strings
 * @param p_length_array - array for DRM metadata string lengths of above array
 * @param drm_string_count - size of above array
 * @param p_key_uri - URI from which the clearkey can be fetched
 * @param key_uri_len - length of above string
 * @param iv (optional)
 * @param iv_len (optional) - length of iv
 * @param streamId (optional)
 * @param part_of_chunk_bitmask - bitmask pointing to first/middle/last flag required by DRM API.
 * @temporal asynchronous, long
 */
    virtual void ProcessChunk(
        _in_ unsigned char *p_buffer_source,
        _in_ char *p_intermediate,
        _in_ unsigned char *p_dest,
        _in_ unsigned int data_length,
        _in_ char          **p_drm_string_array,
        _in_ int           *p_length_arry,
        _in_ int           drm_string_count,
        _in_ char*          p_key_uri,
        _in_ int           key_uri_len, 
        _in_ int    streamId,
        _in_ FLUSH_INFO   *p_flush_info,
        _in_ uint32_t part_of_chunk_bitmask,
        _in_ char *iv,
        _in_ int           iv_len)   ;

    /** 
     * @brief Cancel a process chunk
     * @pre Call to ProcessChunk in progress.
     * 
     * @temporal asynchronous, long 
     */
    virtual void CancelProcessChunk();
    
    virtual void SetChunkProperties(_in_ uint32_t part_of_chunk_bitmask,
				    _in_ DRM_CHUNK_POLARITY polarity,
				    _in_ int   streamId);

	virtual void SetLicenseInfoInfoByType(
					_in_ char		   **p_drm_string_array,
				    _in_ int 		   *p_length_arry,
					_in_ int 		   drm_string_count,
					_in_ int    streamId);

    /**
     * @brief used to retrieve any kind of information from VGDRM (i.e. sub_license, lisence, IV...)
              the function will query the info marked in the bitmask (DRM_INFO_TYPE)
     * @pre
     *
     * @param drm_info_bitmask indicated what is the info taht should be retrieved from VGDRM (can be a nny combination of the DRM_INFO_TYPE)
     * @param p_drm_info_buffers pointer to set of buffers to copy the info into
     *
     * @temporal synchronous/asynchronous, immediate/long
     * @sa DRM_INFO_TYPE enum
     */
    virtual void GetDrmInfoByType(_in_ uint32_t drm_info_bitmask,
				  _in_ DRM_INFO_BUFFERS  *p_drm_info_buffers);

    /**
     * @brief set the sublicense
     * in case of decription, set sublicense should be called before the first call to ProcessChunk
     * @pre configure was done successfully
     *
     * @param sub_license_buffer buffer which hold the sublicense to set
     * @param sub_license_size the sublicense size in the buffer
     *
     * @temporal asynchronous, long
     */
    virtual void SetSublicenseIndex(_in_ uint8_t *sub_license_buffer,
				    _in_ unsigned int sub_license_size);




    static MS_STATUS ConvertMsDrmStatusToMsStatus(_in_ MS_DRM_STATUS  ms_drm_status);

    static const char* MSDrmStatusToString(_in_ MS_DRM_STATUS  ms_drm_status);
    static const char* 	 DrmModeToString(_in_ DRM_NUM_OPERATION drm_mode);
    static const char 	*DrmOperationToString(_in_ DRM_OPERATION_TYPE op_type);
    static const char   *DrmSessionModeToString(_in_ DRM_SESSION_MODE drm_session_mode);

protected:

    /*
      enum for request type which is send to thread pool. 
    */
    enum DRM_CLIENT_REQUEST_TYPE
    {
        E_REQ_TYPE_INVALID,
        E_REQ_TYPE_CONFIGURE,
        E_REQ_TYPE_DRM_PREAPRE_DONE,
        E_REQ_TYPE_SET_BUFFERS,
        E_REQ_TYPE_SET_CHUNK_PROPERTIES,
        E_REQ_TYPE_SET_LICENSEINFO_BYTYPE ,
        E_REQ_TYPE_PROCESS_CHUNK,
        E_REQ_TYPE_UNCONFIGURE,
        E_REQ_TYPE_DRM_FREE_DONE,
        E_REQ_TYPE_GET_DRM_INFO,
        E_REQ_TYPE_SET_SUB_LICENSE,
        E_REQ_TYPE_CANCEL_PROCESS_CHUNK,
        E_REQ_TYPE_LAST
    };

    struct BUFFER_PARAMS
    {
        DeviceInstance src_device_instance;
        DeviceInstance dest_device_instance;
    };


    struct CONFIGURE_PARAMS
    {
        /* passing the pointer to the blob around, and not the data itself,
           relay on item to hold the buffer  of data */
        DRM_IDENTIFIER  drm_identifier;
        DRM_SESSION_MODE    drm_session_mode;
        DRM_HARDENING_SERVICE hardening_service;
        BUFFER_PARAMS buffer_params;
    };

    struct PROCESS_CHUNK_PARAMS
    {
        char        *p_src;
        char        *p_intermediate;
        char        *p_dest;
        unsigned int     num_bytes;
        FLUSH_INFO           flush_info;
        uint8_t *iv;
        char **p_drm_string_array;
        int  *p_length_arry;
        int  drm_string_count;
        int iv_len;
        int stream_id;
        int part_of_chunk_bitmask;
        char*          p_key_uri;
        int  key_uri_len;
    };

        /**
     * @brief configure the drm client to be prepared for working.
     *        register the given p_user_notify_func and p_user_data to be used in all async function latter on.
     *        the operation is done once the cb return with op_type E_DRM_OPERATION_CONFIGURE
     * @pre the object is constructed, but wasn't Configured yet.
     *
     * @param p_user_data gigo for the client usage (usually its 'this')
     * @param p_user_notify_func callback function of the client to be called on all async function (e.g. Configure, ProcessChunk)
     * @param drm_id identifer to match this object with the connection
     *
     * @temporal asynchronous, long
     */
    virtual void DoConfigure(
	DRM_IDENTIFIER 	drm_id,
	const char *       src_dev_name,
	uint32_t           src_base_offset,
	const char *       dest_dev_name,
	uint32_t           dest_base_offset,
	DRM_SESSION_MODE   drm_session_mode) = 0;

    /**
     * @brief configure the drm client to be prepared for working.
     *        register the given p_user_notify_func and p_user_data to be used in all async function latter on.
     *        the operation is done once the cb return with op_type E_DRM_OPERATION_CONFIGURE
     * @pre the object is constructed, but wasn't Configured yet.
     *
     * @param p_user_data gigo for the client usage (usually its 'this')
     * @param p_user_notify_func callback function of the client to be called on all async function (e.g. Configure, ProcessChunk)
     * @param hardening_service: type of the hardening service required, see DRM_HARDENING_SERVICE
     * @param src_device_instance, dest_device_instace: CDI device instance of the source and destination;
     can be same in case if in-place operation 
     *
     * @temporal asynchronous, long
     */

    virtual void DoConfigure(
        DRM_HARDENING_SERVICE hardening_service,
        DeviceInstance src_device_instance,
        DeviceInstance dest_device_instance) = 0;

    /**
     * @brief unconfigure the drm client object,
     *        after calling this function calling ProcessChunk isn't allowed
     *        the operation is done once the cb return with op_type E_DRM_OPERATION_UNCONFIGURE
     * @pre Configure was done
     *
     * @temporal asynchronous, long
     */
    virtual void DoUnconfigure() = 0;

    /**
     * @brief set buffer information
     * @pre configure was done successfully.
     *
     * @temporal asynchronous, long
     */
    virtual void DoSetBuffers(_in_ char * srcAddress,
			      _in_ uint32_t srcSize,
			      _in_ DeviceInstance src_device_instance,
			      _in_ char * destAddress,
			      _in_ uint32_t destSize,
			      _in_ DeviceInstance dest_device_instance) = 0; /* does need undo? */


    /**
     * @brief process the given chunk
     * @pre configure & SetBuffers was done successfully.
     *
     * @param p_src
     * @param p_intermediate
     * @param p_dest
     * @param num_bytes
     * @param p_flush_info  - since ProcessChunk includes DMA operation, if the buffer memory is cached,
     *                        we first need to flush the cached data.
     * @param iv (optional)
     * @temporal asynchronous, long
     */
    virtual void DoProcessChunk(_in_ char *p_src,
				_in_ char *p_intermediate,
				_in_ char *p_dest,
				_in_ unsigned int num_bytes,
				_in_ FLUSH_INFO   *p_flush_info,
				_in_ uint8_t *iv = 0) = 0;

/**
 * @brief process the given chunk
 * @pre configure & SetBuffers was done successfully.
 *
 * @param p_buffer_source
 * @param p_intermediate
 * @param p_dest
 * @param data_length
 * @param p_flush_info  - since ProcessChunk includes DMA operation, if the buffer memory is cached,
 *                        we first need to flush the cached data.
 * @param p_drm_string_array - array for DRM metadata strings
 * @param p_length_array - array for DRM metadata string lengths of above array
 * @param drm_string_count - size of above array
 * @param p_key_uri - URI from which the clearkey can be fetched
 * @param key_uri_len - length of above string
 * @param iv (optional)
 * @param iv_len (optional) - length of iv
 * @param streamId (optional)
 * @param part_of_chunk_bitmask - bitmask pointing to first/middle/last flag required by DRM API.
 * @temporal aynchronous, long
 */
    virtual void DoProcessChunk(
        _in_ unsigned char *p_buffer_source,
        _in_ char *p_intermediate,
        _in_ unsigned char *p_dest,
        _in_ unsigned int data_length,
        _in_ char          **p_drm_string_array,
        _in_ int           *p_length_arry,
        _in_ int           drm_string_count,
        _in_ char*          p_key_uri,
        _in_ int           key_uri_len, 
        _in_ int    streamId,
        _in_ FLUSH_INFO   *p_flush_info,
        _in_ uint32_t part_of_chunk_bitmask,
        _in_ char *iv,
        _in_ int           iv_len) = 0;

    /** 
     * @brief Cancel a process chunk
     * @pre Call to ProcessChunk in progress.
     * 
     * @temporal asynchronous, long 
     */
    virtual void DoCancelProcessChunk() = 0;
    
    virtual void DoSetChunkProperties(_in_ uint32_t part_of_chunk_bitmask,
				      _in_ DRM_CHUNK_POLARITY polarity) = 0;


    virtual void DoSetLicenseInfoInfoByType(_in_ char **p_drm_string_array,
				_in_ int  *p_length_arry,
				_in_ int   drm_string_count) = 0;
    /**
     * @brief Handler of the GetDrmInfoByType funtion on the DRM worker thread.
              used to retrieve any kind of information from VGDRM (i.e. sub_license, lisence, IV...)
              the function will query the info marked in the bitmask (DRM_INFO_TYPE)
     * @pre
     *
     * @param drm_info_bitmask indicated what is the info taht should be retrieved from VGDRM (can be a nny combination of the DRM_INFO_TYPE)
     * @param p_drm_info_buffers pointer to set of buffers to copy the info into
     *
     * @temporal synchronous/asynchronous, immediate/long
     * @sa DRM_INFO_TYPE enum, GetDrmInfoByType
     */

    virtual void DoGetDrmInfoByType(_in_ uint32_t 	    drm_info_bitmask,
				    _in_ DRM_INFO_BUFFERS  *p_drm_info_buffers) = 0;

    /**
     * @brief set the sublicense
     * in case of decription, set sublicense should be called before the first call to ProcessChunk
     * @pre configure was done successfully
     *
     * @param sub_license_buffer buffer which hold the sublicense to set
     * @param sub_license_size the sublicense size in the buffer
     *
     * @temporal asynchronous, long
     */
    virtual void DoSetSublicenseIndex(_in_ uint8_t *sub_license_buffer,
				      _in_ unsigned int sub_license_size) = 0;



    /**
     *  @brief Treat an alarm from the operation timer - default impl.
     *    This is the default implementation, children may implement
     *       their own method
     *  @param event - timer event type
     */
    virtual void HandleTimerAlarm(TIMER_EVENT event);

    /**
     *  @brief Notify the caller (i.e. the filter) that operation is done
     *
     *  @param ms_drm_status status of operation
     *  @param op_info additional info
     */
    void NotifyOperationDone(_in_ MS_DRM_STATUS ms_drm_status,
			     _in_ OPERATION_INFO op_info);

    /* This is an ABS, therefore ctor is in protected section */
    DRM_CLIENT(_in_ TRACE_ASSOCIATION *p_parent);

     /*===========================================================================*/
    /* members */
    XCONNECTION          m_xcon;

    bool m_msync_after_process;
    char * m_p_flush_buffer_address;
    int m_streamId;

private:
    /* TIMER::TIMER_CALLBACK prototype*/
    static void TimerAlarmCB(TIMER_EVENT event, void *p_timer_owner);
    void SetTimerForOperation(DRM_OPERATION_TYPE op_type);

    /* callback to notify the caller of the async. methods*/
    MS_DRM_ClientNotify   m_user_notify_func;

    /* data to pass to the caller filter. We're not allowed to touch these data */
    void                 *m_p_user_data;

    /* current operation type is saved, and printed out in case of timer alarm */
    DRM_OPERATION_TYPE    m_timer_operation_type;
    TIMER                 m_timer;
    XULONG                m_timer_start_time;

};
};
#endif /* __cplusplus */
#endif /* DRM_CLIENT_HPP */
