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

/**
 * 
 * @file   ms_mdi_indexer_proxy.h
 * @author eturjema
 * @date   Sun Dec 25 15:57:14 2011
 * 
 * @brief  Defines the interface for controlling mdi indexer functionality.
 *         The implementation of this interface is project dependant.
 * 
 * 
 */


/* NOTE : Use the function as MS_MDI_INDEXER_PROXY_* */

#ifndef MS_MDI_INDEXER_PROXY_H
#define MS_MDI_INDEXER_PROXY_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdint.h>

/* project include files */
#include "ms.h"

#ifdef FUSION_MDI
#include "msm_indexer.h"
#elif LEGACY_MDI 
#include "meta_def.h"
#include "msm_indexer_stub.h" /* currently msm_indexer is supported only in Fusion so for other MWs we're stubbig its API */
#else /* to resolve mdi_server dependency in zapper */
#include "meta_def.h"
#include "msm_indexer_stub.h" 
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#ifdef FUSION_MDI
#define MS_MDI_INDEXER_PROXY_MAX_NAME_SIZE MSM_INDEXER_MAX_NAME_SIZE
#else
#define MS_MDI_INDEXER_PROXY_MAX_NAME_SIZE 0
#endif   


typedef struct _MS_MDI_INDEXER_PROXY_HANLDE
{
#ifdef FUSION_MDI
    MSM_INDEXER_HANDLE handle;
#elif LEGACY_MDI
    META_CONTEXT context;
#else
    void * handle;
#endif   
}MS_MDI_INDEXER_PROXY_HANLDE;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*===========================================================================*/
/** @brief Creates a DRM index.
 *
 *  @param[in] p_index_name      The index string, as recieved from SYSTEMCOMMON.
 *  @param[in] xconn             The media-connection of the session.      
 *  @param[out] p_indexer_handle The indexer handle
 *
 *  @return MS_STATUS_OK
 */
/*===========================================================================*/
PUBFUNC MS_STATUS MS_MDI_INDEXER_PROXY_CreateDRMLicenseIndex(
    _in_   uint8_t                            *p_index_name,
    _in_   XCONNECTION                        xconn,
    _out_  MS_MDI_INDEXER_PROXY_HANLDE        *p_indexer_handle);

/*===========================================================================*/
/** @brief Opens a DRM index.
 *
 *  @param[in] p_index_name      The index string, as recieved from SYSTEMCOMMON.
 *  @param[in] xconn             The media-connection of the session.      
 *  @param[out] p_indexer_handle The indexer handle
 *
 *  @return MS_STATUS_OK
 */
/*===========================================================================*/
PUBFUNC MS_STATUS MS_MDI_INDEXER_PROXY_OpenDRMLicenseIndex(
    _in_   uint8_t                            *p_index_name,
    _in_   XCONNECTION                        xconn,
    _out_  MS_MDI_INDEXER_PROXY_HANLDE        *p_indexer_handle);


/*===========================================================================*/
/** @brief Store a DRM index at the given packet.
 *
 *  @param[in] indexer_handle The indexer handle.      
 *  @param[in] data_length  
 *  @param[in] p_data         The data to store 
 *  @param[in] packet_number  The packet number to store the index at
 *
 *  @return MS_STATUS_OK
 */
/*===========================================================================*/
PUBFUNC MS_STATUS MS_MDI_INDEXER_PROXY_StoreDRMLicenseIndexByPacket(
    _in_ MS_MDI_INDEXER_PROXY_HANLDE   	 indexer_handle,
    _in_ uint32_t                        data_length,
    _in_ const uint8_t       		*p_data,
    _in_ XI64            	 	 packet_number);

/*===========================================================================*/
/** @brief Get the first assignment at DRM index 
 *
 *  @param[in] indexer_handle The indexer handle.      
 *  @param[in] data_length  length of given buffer
 *  @param[in] p_data         buffer to hold the index
 *  @param[out] actual_data_length  actual used length in the buffer
 *
 *  @return MS_STATUS_OK
 */
/*===========================================================================*/
PUBFUNC MS_STATUS MS_MDI_INDEXER_PROXY_GetFirstDRMLicenseIndex(
    _in_ MS_MDI_INDEXER_PROXY_HANLDE   	 indexer_handle,
    _in_ uint32_t                        data_length,
    _in_ uint8_t       			*p_data,
    _out_ uint32_t              	*p_actual_data_length);

#ifdef FUSION_MDI
/*===========================================================================*/
/** 
 * @brief Get the next DRM licenses from the given packet
 * 
 * @param indexer_handle The indexer handle
 * @param position_by_packet The packet number from beginning of the recording.
 * @param requested_license_count The requested number of assignments
 * @param p_license_array An array, allocated by the caller, of assignments of the specified index handle.
 * @param p_returned_license_count The actual returned number of assignments, or 0 if no assignments were found
 * 
 * @return MS_STATUS_OK
 * 
 * @temporal synchronous, immediate
 */
/*===========================================================================*/
PUBFUNC MS_STATUS MS_MDI_INDEXER_PROXY_GetNextDRMLicenseFromPacket(
    _in_ MS_MDI_INDEXER_PROXY_HANLDE     indexer_handle,
    _in_ XI64                        position_by_packet,
    _in_ uint16_t                        requested_license_count,
    _in_ MSM_INDEXER_ASSIGNMENT         *p_license_array,
    _out_ uint16_t                      *p_returned_license_count);

/*===========================================================================*/
/** 
 * @brief Get the next DRM licenses after the given packet
 * 
 * @param indexer_handle The indexer handle
 * @param position_by_packet The packet number from beginning of the recording.
 * @param requested_license_count The requested number of assignments
 * @param p_license_array An array, allocated by the caller, of assignments of the specified index handle.
 * @param p_returned_license_count The actual returned number of assignments, or 0 if no assignments were found
 * 
 * @return MS_STATUS_OK
 * 
 * @temporal synchronous, immediate
 */
/*===========================================================================*/
PUBFUNC MS_STATUS MS_MDI_INDEXER_PROXY_GetNextDRMLicenseAfterPacket(
    _in_ MS_MDI_INDEXER_PROXY_HANLDE     indexer_handle,
    _in_ XI64                        position_by_packet,
    _in_ uint16_t                        requested_license_count,
    _in_ MSM_INDEXER_ASSIGNMENT         *p_license_array,
    _out_ uint16_t                      *p_returned_license_count);
/*===========================================================================*/
/** 
 * @brief Get the Previous DRM licenses from the given packet
 * 
 * @param indexer_handle The indexer handle
 * @param position_by_packet The packet number from beginning of the recording.
 * @param requested_license_count The requested number of assignments
 * @param p_license_array An array, allocated by the caller, of assignments of the specified index handle.
 * @param p_returned_license_count The actual returned number of assignments, or 0 if no assignments were found
 * 
 * @return MS_STATUS_OK
 * 
 * @temporal synchronous, immediate
 */
/*===========================================================================*/
PUBFUNC MS_STATUS MS_MDI_INDEXER_PROXY_GetPreviousAssignmentsFromPacket(
    _in_ MS_MDI_INDEXER_PROXY_HANLDE     indexer_handle,
    _in_ XI64                        position_by_packet,
    _in_ uint16_t                        requested_license_count,
    _in_ MSM_INDEXER_ASSIGNMENT         *p_license_array,
    _out_ uint16_t                      *p_returned_license_count);
/*===========================================================================*/
/** 
 * @brief Get the Previous DRM licenses before the given packet
 * 
 * @param indexer_handle The indexer handle
 * @param position_by_packet The packet number from beginning of the recording.
 * @param requested_license_count The requested number of assignments
 * @param p_license_array An array, allocated by the caller, of assignments of the specified index handle.
 * @param p_returned_license_count The actual returned number of assignments, or 0 if no assignments were found
 * 
 * @return MS_STATUS_OK
 * 
 * @temporal synchronous, immediate
 */
/*===========================================================================*/
PUBFUNC MS_STATUS MS_MDI_INDEXER_PROXY_GetPreviousAssignmentsBeforePacket(
    _in_ MS_MDI_INDEXER_PROXY_HANLDE     indexer_handle,
    _in_ XI64                            position_by_packet,
    _in_ uint16_t                        requested_license_count,
    _in_ MSM_INDEXER_ASSIGNMENT         *p_license_array,
    _out_ uint16_t                      *p_returned_license_count);

/*===========================================================================*/
/** @brief Destructs a DRM index.
 *
 *  @param[in] indexer_handle The indexer handle.      
 *
 *  @return MS_STATUS_OK
 */
/*===========================================================================*/
PUBFUNC MS_STATUS MS_MDI_INDEXER_PROXY_CloseDRMLicenseIndex(
    _in_   MS_MDI_INDEXER_PROXY_HANLDE        indexer_handle);

/*===========================================================================*/
/** 
 * @brief This function will call MSM_INDEXER_RegisterAssignmentListener
 *        That will Registers a listener for the client to be notified during
 *        playback when a new assignment for the index has become current.
 *
 * @param indexer_handle The handle to the index
 * @param assign_listener The listener to be called when a new assignment
                                 for the index has become current
 * @param cookie The cookie that will be sent with the listener
 * 
 * @return MS_STATUS_OK
 * 
 * @temporal synchronous, immediate 
 */
/*===========================================================================*/
PUBFUNC MS_STATUS MS_MDI_INDEXER_PROXY_RegisterAssignmentListener(
    _in_  MS_MDI_INDEXER_PROXY_HANLDE        indexer_handle,
    _in_  MSM_INDEXER_ASSIGNMENT_LISTENER    assign_listener,
    _in_  MSM_INDEXER_USER_COOKIE            cookie);

/*===========================================================================*/
/** 
 * @brief This function will call MSM_INDEXER_UnRegisterAssignmentListener
 * That will Un-registers an assignment listener for the client
 * @pre 
 * 
 * @param indexer_handle The handle to the index
 * 
 * @return MS_STATUS_OK
 * 
 * @temporal synchronous, immediate 
 */
/*===========================================================================*/
PUBFUNC MS_STATUS MS_MDI_INDEXER_PROXY_UnRegisterAssignmentListener(
    _in_  MS_MDI_INDEXER_PROXY_HANLDE        indexer_handle);

#endif /* FUSION_MDI */
#endif /* MS_MDI_INDEXER_PROXY_H */
