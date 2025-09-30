/*
Copyright (c) NDS Limited 2006

  P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the license that you have entered into with NDS Limited.
    Use of this material without an express license from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef VG_CADRM_API_H_
#define VG_CADRM_API_H_

/**
* @mainpage VG CADRM API
* @author Julia Rabinovich
* @date 01/10/2014
* @version 1.01
*
* @file vg_cadrm_api.h
* @brief This file contains the definitions of VG CA/DRM interfaces
*
*/

#include <stdint.h>
#include <vg_cadrm_types.h>

#ifdef __cplusplus
extern "C" {
#endif
/*****************************************************************************
******************************************************************************
***					 COMPONENT CONTROL INTERFACE					    			   ***
******************************************************************************
******************************************************************************/

/**
* @addtogroup VG_CTRL_INTERFACE Component Control Interface
* @{
*/
/*===========================================================================*/
/**  @brief MW Callback function to be triggered on initialization/termination stage been successfully achieved or on failure to achieve it.
@param[in] stage - initialization/termination stage requested to be achieved 
@param[in] stage_status - initialization/termination stage achievement status. See possible values in \ref VG_STAGE_STATUS

@retval #VG_STATUS_OK if the callback successfully accepted by MW
@retval #VG_STATUS_FAIL if MW failed to process callback.
*/
typedef VG_STATUS VG_STAGE_COMPLETION_CALLBACK (VG_ULONG  stage, VG_ULONG stage_status);

/*===========================================================================*/
/**  @brief Requests VG to complete initialization stage
@param[in] stage - initialization stage to be achieved by VG (CADRM). See possible values in \ref VG_INIT_STAGE
@param[in] callback - Callback function to be triggered on initialization stage completion or on failure.

@retval #VG_STATUS_OK if the request accepted, or
@retval #VG_STATUS_FAIL if the request failed.
*/
VG_STATUS VG_Init( VG_ULONG  					 stage,
				   VG_STAGE_COMPLETION_CALLBACK  *callback);

/*===========================================================================*/
/**  @brief Requests VG to complete termination stage
@param[in] stage - termination stage to be achieved by VG (CADRM). See possible values in \ref VG_TERM_STAGE
@param[in] callback - MW Callback function to be triggered on termination stage completion or on failure.

@retval #VG_STATUS_OK if the request accepted, or
*/
VG_STATUS VG_Shut ( VG_ULONG  					 stage,
				   VG_STAGE_COMPLETION_CALLBACK  *callback);

/*===========================================================================*/
/**  @brief Retrieves VG component version string and/or version string length
If called with NULL pointer as version_string parameter, the function retrieves version_string length only.
Otherwise, retrieves version_string itself

@param[in, out] version_string_length - size of the buffer allocated by the caller as an input, actual size of data written as an output.
@param[in] version_string - buffer allocated by the caller

@retval #VG_STATUS_OK if the request accepted, or
@retval #VG_STATUS_OUT_OF_RESOURCES if the request failed due to insufficient buffer size provided by the caller

*/
VG_STATUS VG_GetVersionString(VG_ULONG *version_string_length, VG_UBYTE *version_string);
/** @}
* End of VG_CTRL_INTERFACE group belonging
*/
/** @}
* End of VG_CTRL group belonging
*/

/*****************************************************************************
******************************************************************************
***					 SESSION INTERFACE								   ***
******************************************************************************
******************************************************************************/
/**
* @addtogroup VG_SESSION_INTERFACE Content Session Interface
* @{
*/
/*===========================================================================*/
/**  @brief MW Callback function used for asynchronous notifications in  VG Session Interface.
@param[in] client_id - ID of the client associated with the session
@param[in] session_handle -Handle of the session the notification is sent to
@param[in] notification_type - Type of the notification. Can be set to one of the \ref VG_SESSION_NTF values.
@param[in] desc_list_length - Length in bytes of the buffer with descriptors
@param[in] desc_list - Buffer containing list of descriptors.  

@retval #VG_STATUS_OK if the request completed successfully, or
@retval #VG_STATUS_FAIL if the request failed.
*/
typedef VG_STATUS VG_SESSION_NOTIFICATION (
					VG_ULONG    		client_id, 
					VG_ULONG 	    	session_handle,                      
					VG_ULONG    		notification_type, 
					VG_ULONG 	    	desc_list_length,
					VG_UBYTE 	    	*desc_list);                      


/*===========================================================================*/
/**  @brief Function allows the MW to register a client with VG. Once MW opens a session with VG, is specifies the client which will receive the notifications to the session requests.
@param[in] client_callback - Pointer to the client callback function that will be used for session notification processing. 
@param[out] client_id -ID of the client assigned by the  VG

@retval #VG_STATUS_OK if the request completed successfully, or
@retval #VG_STATUS_FAIL if the request failed.
*/
VG_STATUS VG_SESSION_RegisterClient (
								VG_SESSION_NOTIFICATION 	*client_callback,
								VG_ULONG   			        *client_id);

/*===========================================================================*/
/**  @brief Function allows the MW to unregister the client.
@param[in] client_id -ID of the client previously assigned by the VG
@retval #VG_STATUS_OK if the request completed successfully, or
@retval #VG_STATUS_FAIL if the request failed.
*/
VG_STATUS VG_SESSION_UnregisterClient ( VG_ULONG   			    client_id);

/*===========================================================================*/
/**  @brief The VG_SESSION_Open function is used by to open a CA/DRM Session with the VG.
@param[in] client_id - ID of the client initiating the session. Is retrieved through #VG_SESSION_RegisterClient function.
@param[in] desc_list_length - length in bytes of the buffer with descriptors
@param[in] desc_list - buffer containing list of descriptors.  
@param[out] session_handle - is set to handle of the opened session

@retval #VG_STATUS_OK if the request accepted, or
@retval #VG_STATUS_FAIL if the request failed.
*/
VG_STATUS VG_SESSION_Open (VG_ULONG   	client_id, 
							VG_ULONG 	desc_list_length,
							VG_UBYTE 	*desc_list,                              
							VG_ULONG 	*session_handle);

/*===========================================================================*/
/**  @brief The VG_SESSION_PMT_Request function is used to set/update PMT associated with session.
@param[in] session_handle - handle of the opened session
@param[in] pmt_desc_list_length - length of the buffer with common descriptors
@param[in] pmt_desc_list - buffer containing list of common(not stream specific) descriptors
@param[in] pmt_stream_desc_list_length - length of the buffer with descriptors
@param[in] pmt_stream_desc_list - buffer containing list of stream specific descriptors

@retval #VG_STATUS_OK if the request accepted, or
@retval #VG_STATUS_FAIL if the request failed.
*/
VG_STATUS VG_SESSION_PMTRequest (
								 VG_ULONG 		session_handle,
								 VG_ULONG 		pmt_desc_list_length,
								 VG_UBYTE 		*pmt_desc_list, 
								 VG_ULONG 		pmt_stream_desc_list_length,
								 VG_UBYTE 		*pmt_stream_desc_list);




/*===========================================================================*/
/**  @brief The VG_SESSION_CATRequest function is used to set/update CAT associated with the session.
@param[in] session_handle - handle of the opened session
@param[in] desc_list_length - Length in bytes of the buffer with descriptors
@param[in] desc_list - Buffer with descriptors

@retval #VG_STATUS_OK if the request accepted, or
@retval #VG_STATUS_FAIL if the request failed.
*/
VG_STATUS VG_SESSION_CATRequest (VG_ULONG 	session_handle,
								 VG_ULONG 	desc_list_length,
								 VG_UBYTE 	*desc_list);


/*===========================================================================*/
/**  @brief The VG_SESSION_SetProperty function is used to set/update session properties.
@param[in] session_handle - handle of the opened session
@param[in] property_id - ID of configured property
@param[in] desc_list_length - Length in bytes of the buffer with descriptors
@param[in] desc_list - Buffer with descriptors

@retval #VG_STATUS_OK if the request accepted, or
@retval #VG_STATUS_FAIL if the request failed.
*/
VG_STATUS VG_SESSION_SetProperty (VG_ULONG 	session_handle,
                                 VG_ULONG 	property_id,
                                 VG_ULONG 	desc_list_length,
                                 VG_UBYTE 	*desc_list);

/*===========================================================================*/
/**  @brief The VG_SESSION_Close function is used by to terminate the Session. 
@param[in] session_handle - handle of the opened session

@retval #VG_STATUS_OK if the request accepted, or
@retval #VG_STATUS_FAIL if the request failed.
*/
VG_STATUS VG_SESSION_Close (VG_ULONG 	session_handle);

/** @}
* End of VG_SESSION_INTERFACE group belonging
*/	

#ifdef __cplusplus
}
#endif

#endif/* VG_CADRM_API_H_*/
