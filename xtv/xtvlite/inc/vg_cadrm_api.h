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
* @mainpage VG API
* @author Julia Rabinovich
* @date 07/01/2013
* @version 0.10
*
* @file vg_cadrm_api.h
* @brief VideoGuard CA/DRM API
* This file contains the definitions of VG CA/DRM interfaces
*
*/

#include <stdint.h>

/*****************************************************************************\
Definitions
\*****************************************************************************/
/**
* @addtogroup VG_DECLARATION Common Declarations
* @{
**/
typedef uint32_t VG_STATUS;   /*!<  @brief VG API interface return status */
typedef uint32_t VG_ULONG;   /*!<  @brief VG API interface return status */
typedef uint8_t  VG_UBYTE;   /*!<  @brief VG API interface return status */
/** @}
* End of VG_DECLARATION group belonging
*/

/**
* @addtogroup VG_STATUS Definition of Function Return Values
* @{
*/
#define VG_STATUS_OK				      0x1000U /*!<  @brief request completed successfully */
#define VG_STATUS_INVALID_REQUEST	0x1010U /*!<  @brief request failed due to one or more invalid arguments */
#define VG_STATUS_OUT_OF_RESOURCES	0x1011U /*!<  @brief request failed due to insufficient buffer size provided by the caller */
#define VG_STATUS_FAIL				   0x1100U /*!<  @brief request failed */
#define VG_STATUS_NOT_SUPPORTED     0x1100U/*!<  @brief request not supported */

/** @}
* End of VG_STATUS group belonging
*/

/*****************************************************************************
******************************************************************************
***					  VG  INITIALIZATION							   ***
******************************************************************************
******************************************************************************/
#define VG_UNDEF_STAGE			  0xFFU /*!<  @brief Invalid value for init/shut stages*/
/**
* @addtogroup VG_INIT_STAGE Definition of initialization stages
* @{
*/
#define VG_INIT_STAGE			  0x01U /*!<  @brief VG (CADRM) may interact with OS, Drivers and system components*/
#define VG_ACTIVE_STAGE			  0x03U /*!<  @brief VG (CADRM) may interact with all MW components */
#define VG_RUN_STAGE			     0x04U /*!<  @brief MW Components may interact with VG(CADRM)*/
/** @}
* End of VG_INIT_STAGE group belonging
*/
/**
* @addtogroup VG_TERM_STAGE Definition of termination stages
* @{
*/
#define VG_STANDBY_STAGE		0x10U /*!<  @brief VG (CADRM) shall enter standby mode.*/
#define VG_SHUTDOWN_STAGE		0x11U /*!<  @brief All resources used by VG (CADRM) shall be released  */
/** @}
* End of VG_TERM_STAGE group belonging
*/

/* @addtogroup VG_STAGE_STATUS Definition of stage achievement status
* @{
*/
#define VG_STAGE_COMPLETED		0x00U /*!<  @brief initialization/shutdown stage has been successfully achieved */
#define VG_STAGE_FAILED	   		0x01U /*!<  @brief initialization/shutdown stage failed to be achieved*/
/** @}
* End of VG_STAGE_STATUS group belonging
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
@param[in] MW Callback function to be triggered on initialization stage completion or on failure.

@retval #VG_STATUS_OK if the request accepted, or
@retval #VG_STATUS_FAIL if the request failed.
*/
VG_STATUS VG_Init( VG_ULONG  					 stage,
				   VG_STAGE_COMPLETION_CALLBACK  *callback);

/*===========================================================================*/
/**  @brief Requests VG to complete termination stage
@param[in] stage - termination stage to be achieved by VG (CADRM). See possible values in \ref VG_TERM_STAGE
@param[in] MW Callback function to be triggered on termination stage completion or on failure.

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


/*****************************************************************************
******************************************************************************
***					 SESSION INTERFACE								   ***
******************************************************************************
******************************************************************************/
/**
* @addtogroup VG_SESSION_DESC  Session Descriptors
* @{
*/
#define VG_SESSION_MPEG_CA_DESC_TAG						0x10U /*!<  @brief TBD */
#define VG_SESSION_GROUP_DESC_TAG						0x11U /*!<  @brief TBD */
#define VG_SESSION_LICENSE_IDENTIFIER_DESC_TAG		    0x12U /*!<  @brief TBD */
#define VG_SESSION_LICENSE_DESC_TAG						0x13U /*!<  @brief TBD */
#define VG_SESSION_OPERATION_DESC_TAG					0x14U /*!<  @brief TBD */
#define VG_SESSION_RESOURCE_DESC_TAG					0x15U /*!<  @brief TBD */
#define VG_SESSION_MEDIA_CONNECTION_DESC_TAG			0x16U /*!<  @brief TBD */
#define VG_SESSION_CLIENT_DEVICE_DESC_TAG				0x17U /*!<  @brief TBD */
#define VG_SESSION_SSID_DESC_TAG						0x18U /*!<  @brief TBD */
#define VG_SESSION_ASSET_DESC_TAG						0x19U /*!<  @brief TBD */
#define VG_SESSION_PLAYBACK_DESC_TAG					0x1AU /*!<  @brief TBD */
#define VG_SESSION_RECORDING_DESC_TAG					0x1BU /*!<  @brief TBD */
#define VG_SESSION_COOKIE_DESC_TAG						0x1CU /*!<  @brief TBD */
#define VG_SESSION_DRM_RESPONSE_BLOB_DESC_TAG		    0x1DU /*!<  @brief TBD */
#define VG_SESSION_OPERATION_STATUS_DESC_TAG			0x20U /*!<  @brief TBD */
#define VG_SESSION_PMT_REQUEST_DESC_TAG				    0x21U /*!<  @brief TBD */
#define VG_SESSION_STREAM_DESC_TAG						0x22U /*!<  @brief TBD */
#define VG_SESSION_STREAM_LIST_DESC_TAG				    0x23U /*!<  @brief TBD */
#define VG_SESSION_RECORDED_PID_DESC_TAG				0x24U /*!<  @brief TBD */
#define VG_SESSION_REQUEST_ID_DESC_TAG					0x25U /*!<  @brief TBD */
#define VG_SESSION_CA_RESPONSE_BLOB_DESC_TAG			0x26U /*!<  @brief TBD */
#define VG_SESSION_UCCS_DESC_TAG                        0x27U /*!<  @brief TBD */
#define VG_SESSION_CA_CONDITION_DESC_TAG                0x28U /*!<  @brief TBD */ 
#define VG_SESSION_HFECM_DESC_TAG                       0x29U /*!<  @brief TBD */
#define VG_SESSION_CA_OPERATION_STATUS_DESC_TAG    0x2AU /* CA operation status reported by CA subcomponent */    
#define VG_SESSION_SERVICE_INFO_DESC_TAG           0x2BU /* service info descriptor */
#define VG_SESSION_PROGRAM_INFO_DESC_TAG           0x2CU /* program info descriptor */
#define VG_SESSION_DRM_OPERATION_STATUS_DESC_TAG   0x2DU /*!<  DRM operation status reported by DRM subcomponent */
#define VG_SESSION_CONTENT_TYPE_DESC_TAG           0x2EU /*!<  DRM operation status reported by DRM subcomponent */
#define VG_SESSION_OECM_FILE_PROCESSING_STATUS_DESC_TAG 0x2FU /*!<  @brief Descriptor carrying result of OECM file retrieval\processing. See \ref  VG_SESSION_CONTENT_TYPES*/
/*** @}
* End of VG_SESSION_DESC group belonging
*/

/**
* @addtogroup VG_UCCS_ATTR  UCCS Attributes
* @{
*/
#define VG_SESSION_UCCS_ATTR_APS       0x01U
#define VG_SESSION_UCCS_ATTR_CGMSA     0x02U
#define VG_SESSION_UCCS_ATTR_HDCP      0x03U
#define VG_SESSION_UCCS_ATTR_RC        0x04U /*Recording Control*/
#define VG_SESSION_UCCS_ATTR_RCED      0x07U /*Recorded Content Expiration Date*/
#define VG_SESSION_UCCS_ATTR_ICT       0x0CU /*Image Constraint Token*/
#define VG_SESSION_UCCS_ATTR_EMI       0x0DU /*Encryption Mode Indicator*/
/** @}
* End of VG_UCCS_ATTR group belonging
*/

/**
* @addtogroup VG_SESSION_NTF  Session Notification Types
* @{
*/
#define VG_SESSION_NOTIFICATION_CLOSE_ACK					   0x04U /*!<  @brief TBD */
#define VG_SESSION_NOTIFICATION_COMMON					      0x05U /*!<  @brief TBD */
/** @}
* End of VG_SESSION_NTF group belonging
*/

/**
* @addtogroup VG_SESSION_CONTENT_SOURCE  Session Content Source Types
* @{
*/
#define VG_SESSION_CONTENT_SOURCE_LINEAR					0x01U /*!<  @brief Linear Broadcast */
#define VG_SESSION_CONTENT_SOURCE_BDL						0x02U /*!<  @brief Broadcast Download */
#define VG_SESSION_CONTENT_SOURCE_PDL						0x03U /*!<  @brief Progressive Download */
#define VG_SESSION_CONTENT_SOURCE_VOD						0x04U /*!<  @brief Video on Demand */
/** @}
* End of VG_SESSION_CONTENT_SOURCE group belonging
*/
/**
* @addtogroup VG_SESSION_CONTENT_TARGET  Session Content Target Types
* @{
*/
#define VG_SESSION_CONTENT_TARGET_NETWORK						0x01U /*!<  @brief TBD */
#define VG_SESSION_CONTENT_TARGET_VIEWING						0x02U /*!<  @brief TBD */
#define VG_SESSION_CONTENT_TARGET_LOCAL_STORAGE				0x03U /*!<  @brief TBD */
/** @}
* End of VG_SESSION_CONTENT_TARGET group belonging
*/

/**
* @addtogroup VG_SESSION_OPERATION  Session Operation Types
* @{
*/
#define VG_SESSION_OPERATION_LIVE                       0x01U /*!<  @brief TBD */
#define VG_SESSION_OPERATION_RECORD                     0x02U /*!<  @brief TBD */
#define VG_SESSION_OPERATION_PLAYBACK                   0x03U /*!<  @brief TBD */   
#define VG_SESSION_OPERATION_DATA_CAPTURE               0x04U /*!<  @brief TBD */
#define VG_SESSION_OPERATION_EXPORT                     0x05U /*!<  @brief TBD */
#define VG_SESSION_OPERATION_IMPORT                     0x06U /*!<  @brief TBD */   
/** @}
* End of VG_SESSION_OPERATION group belonging
*/

/**
* @addtogroup VG_SESSION_DEVICE  Session Devices Types
* @{
*/
#define VG_SESSION_DEVICE_DEMUX							0x01U /*!<  @brief TBD */
#define VG_SESSION_DEVICE_TSCHANNEL						0x02U /*!<  @brief TBD */
#define VG_SESSION_DEVICE_REMUX							0x03U /*!<  @brief TBD */   
#define VG_SESSION_DEVICE_ICAM							0x04U /*!<  @brief TBD */
/** @}
* End of VG_SESSION_DEVICE group belonging
*/ 
/**
* @addtogroup VG_SESSION_PROTECTION  Session Source/Target Protection Types
* @{
*/
#define VG_SESSION_NO_PROTECTION							   0x01U /*!<  @brief TBD */
#define VG_SESSION_CA_PROTECTION							   0x02U /*!<  @brief TBD */
#define VG_SESSION_DRM_PROTECTION							0x03U /*!<  @brief TBD */   
#define VG_SESSION_DTCP_PROTECTION							0x04U /*!<  @brief TBD */
#define VG_SESSION_LINK_PROTECTION							0x05U /*!<  @brief TBD */
#define VG_SESSION_PLAYREADY_PROTECTION                                                 0x06U /*!<  @brief TBD */

/** @}
* End of VG_SESSION_PROTECTION group belonging
*/ 
/**
* @addtogroup VG_SESSION_SSID  Secure Session Identifier Type
* @{
*/
#define VG_SESSION_SSID_UNDEFINED							  0x00U /*!<  @brief Session identifier is not provided. This value is considered as invalid for session identifier type field */
#define VG_SESSION_SSID_ID      							     0x01U /*!<  @brief Session is identified by its ID */
#define VG_SESSION_SSID_TYPE        						  0x02U /*!<  @brief Session is identified by its type. See possible secure session types  */   
#define VG_SESSION_SSID_PEER_URL    						  0x03U /*!<  @brief Session is identified by peer URL */
/** @}
* End of VG_SESSION_SSID group belonging
*/

/**
* @addtogroup VG_SECURE_SESSION_TYPES  Secure Session Type
* @{
*/
#define VG_SESSION_TYPE_DEFAULT							  0x00U /*!<  @brief Default (main) session established between the STB and DRM Server*/
/** @}
* End of VG_SECURE_SESSION_TYPES group belonging
*/

/**
* @addtogroup VG_SESSION_CLIENT  Session Target Client Types
* @{
*/
#define VG_SESSION_CLIENT_UNDEFINED					0x00U /*!<  @brief TBD */
#define VG_SESSION_CLIENT_ID							0x01U /*!<  @brief TBD */
#define VG_SESSION_CLIENT_HANDLE						0x02U /*!<  @brief TBD */   
#define VG_SESSION_CLIENT_URL							0x03U /*!<  @brief TBD */
/** @}
* End of VG_SESSION_CLIENT group belonging
*/ 

/**
* @addtogroup VG_SESSION_STREAM  Session PMT Stream Action Types
* @{
*/
#define VG_SESSION_STREAM_ACTION_ADD						   0x01U /*!<  @brief TBD */
#define VG_SESSION_STREAM_ACTION_REMOVE						0x02U /*!<  @brief TBD */
#define VG_SESSION_STREAM_ACTION_UPDATE						0x03U /*!<  @brief TBD */   
/** @}
* End of VG_SESSION_STREAM group belonging
*/ 

/**
* @addtogroup VG_SESSION_TRANSPORT  Session Source Content Transport Types
* @{
*/
#define VG_SESSION_SOURCE_TRANSPORT_DVB						0x01U /*!<  @brief TBD */
#define VG_SESSION_SOURCE_TRANSPORT_DSS						0x02U /*!<  @brief TBD */
#define VG_SESSION_SOURCE_TRANSPORT_A3						   0x03U /*!<  @brief TBD */   
/** @}
* End of VG_SESSION_TRANSPORT group belonging
*/ 

/**
* @addtogroup VG_SESSION_CA_OPERATION_STATUS  Session CA Operation Status 
* @{
*/
#define VG_SESSION_CA_OPERATION_STATUS_FAILURE						0x01U /*!<  @brief CA part of the operation failed*/
#define VG_SESSION_CA_OPERATION_STATUS_UPDATED						0x02U /*!<  @brief CA part of the operation has updated status*/
#define VG_SESSION_CA_OPERATION_STATUS_UNDEFINED					0x80U /*!<  @brief operation does not involve CA */
/** @}
* End of VG_SESSION_CA_OPERATION_STATUS group belonging
*/	

/**
* @addtogroup VG_SESSION_OPERATION_STATUS  Session Cumulative Operation Status 
* @{
*/
#define VG_SESSION_OPERATION_STATUS_OK						0U /*!<  @brief  the operation completed successfully */
#define VG_SESSION_OPERATION_STATUS_FAILURE				1U /*!<  @brief TBD */
/** @}
* End of VG_SESSION_OPERATION_STATUS group belonging
*/	
/**
* @addtogroup VG_SESSION_DRM_OPERATION_STATUS  Session DRM Operation Status 
* @{
*/
#define VG_SESSION_DRM_OPERATION_STATUS_FAILURE						0x01U /*!<  @brief DRM part of the operation failed*/
#define VG_SESSION_DRM_OPERATION_STATUS_UPDATED						0x02U /*!<  @brief DRM part of the operation has updated status */
#define VG_SESSION_DRM_OPERATION_STATUS_UNDEFINED					0x80U /*!<  @brief operation does not involve DRM */
/** @}
* End of VG_SESSION_DRM_OPERATION_STATUS group belonging
*/	

/**
* @addtogroup VG_SESSION_PLAYBACK_DESC_FLAGS  Flag Values for VG_SESSION_PLAYBACK_DESC_TAG 
* @{
*/
#define VG_SESSION_PLAYBACK_OF_MANUAL_RECORDING_FLAG				0x01U /*!<  @brief TBD */
#define VG_SESSION_REVIEW_BUFFER_PLAYBACK_FLAG						0x02U /*!<  @brief TBD */
/** @}
* End of VG_SESSION_PLAYBACK_DESC_FLAGS group belonging
*/	
/**
* @addtogroup VG_SESSION_RECORDING_DESC_FLAGS  Flag Values for VG_SESSION_RECORDING_DESC_TAG 
* @{
*/
#define VG_SESSION_APPEND_RECORDING_FLAG				0x01U /*!<  @brief TBD */
#define VG_SESSION_REVIEW_BUFFER_RECORDING_FLAG			0x02U /*!<  @brief TBD */
/** @}
* End of VG_SESSION_RECORDING_DESC_FLAGS group belonging
*/	

/**
* @addtogroup VG_SESSION_CONTENT_TYPES  Content Type Values
* Used in VG_SESSION_CONTENT_TYPE_DESC_TAG 
* @{
*/
#define VG_SESSION_CONTENT_VOD_FLAG				       0x01U /*!<  @brief Content is VOD */
#define VG_SESSION_CONTENT_OTT_FLAG			          0x02U /*!<  @brief Content is OTT */
/** @}
* End of VG_SESSION_CONTENT_TYPES group belonging
*/	

/**
* @addtogroup VG_SESSION_SPECIAL_VALUES  Special Variable Values
* @{
*/
#define VG_SESSION_INVALID_CA_CONDITION_ID      0xFFFFFFFFU
/** @}
* End of VG_SESSION_SPECIAL_VALUES group belonging
*/
/**
* @addtogroup VG_SESSION_CA_FLAGS_VALUES  CA Condition Flag Bit Values
* @{
*/
#define VG_SESSION_CA_SOURCE_PSEUDO_CLEAR_FLAG            0x01U /*!<  @brief Content source was signaled as scrambled, but no matching CA information found */
#define VG_SESSION_CA_SOURCE_CLEAR_FLAG                   0x02U /*!<  @brief Content source was signaled as clear */
/* End of VG_SESSION_CA_FLAGS_VALUES group belonging
*/

/**
* @addtogroup VG_SESSION_API  Session Interface
* @{
*/

/*===========================================================================*/
/**  @brief MW Callback function used for asynchronous notifications in  VG Session Interface.
@param[in] client_id - ID of the client associated with the session
@param[in] session_handle -Handle of the session the notification is sent to
@param[in] notification_type - Type of the notification. Can be set to one of the #VG_SESSION_NTF values.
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
@param[in] desc_list_length - Length in bytes of the buffer with descriptors
@param[in] desc_list - Buffer containing list of descriptors.  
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
@param[in] pmt_desc_list_length - Length of the buffer with common descriptors
@param[in] pmt_request_desc_list - Buffer containing list of common(not stream specific) descriptors
@param[in] pmt_stream_desc_length - Length of the buffer with descriptors
@param[in] pmt_request_desc_list - Buffer containing list of stream specific descriptors

@retval #VG_STATUS_OK if the request accepted, or
@retval #VG_STATUS_FAIL if the request failed.
*/
VG_STATUS VG_SESSION_PMTRequest (
								 VG_ULONG 		session_handle,
								 VG_ULONG 		pmt_desc_list_length,
								 VG_UBYTE 		*pmt_request_desc_list, 
								 VG_ULONG 		pmt_stream_desc_list_length,
								 VG_UBYTE 		*pmt_stream_desc_list);




/*===========================================================================*/
/**  @brief The VG_SESSION_CATRequest function is used set/update CAT associated with the session.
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
/**  @brief The VG_SESSION_Close function is used by to terminate the Session. 
@param[in] session_handle - handle of the opened session

@retval #VG_STATUS_OK if the request accepted, or
@retval #VG_STATUS_FAIL if the request failed.
*/
VG_STATUS VG_SESSION_Close (VG_ULONG 	session_handle);

/** @}
* End of VG_SESSION_API group belonging
*/	

#endif/* VG_CADRM_API_H_*/
