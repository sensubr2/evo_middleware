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

#ifndef VGC_SESSION_API_H_
#define VGC_SESSION_API_H_

/**
* @mainpage VGC CONTENT SESSION API - VideoGuard Content Session Client API
*
* @author Julia Rabinovich
* @date 09/02/2015
* @version 0.0.1
*
* @file vgc_session.h
* @brief This file contains the definitions and functions of the VideoGuard Content Session Client
* The detailed scenarios may be found in  CADRM-ICD-XXX
*/
/*****************************************************************************\
Include files
\*****************************************************************************/
#include "vgc_platform.h"
#include "vgc_common.h"
#include "vgc_in.h"
#include "vg_cadrm_types.h"

#ifdef __cplusplus
extern "C" {
#endif
/**
* @addtogroup VGC_SESSION_API VGC SESSION Interface
* @{
**/
/*===========================================================================*/
/**  @brief MW Callback function used for asynchronous notifications in  VGC SESSION Interface.
@param[in] client_id - ID of the client associated with the session
@param[in] session_handle -Handle of the session the notification is sent to
@param[in] notification_type - Type of the notification. Can be set to one of the \ref VG_SESSION_NTF values.
@param[in] desc_list_length - Length in bytes of the buffer with descriptors
@param[in] desc_list - Buffer containing list of descriptors.  

@retval #VGC_SESSION_STATUS_OK if the request completed successfully, or
@retval #VGC_SESSION_STATUS_FAIL if the request failed.
*/
typedef VG_STATUS VGC_SESSION_NOTIFICATION (
   VG_ULONG    		client_id, 
   VG_ULONG 	      session_handle,                      
   VG_ULONG    		notification_type, 
   VG_ULONG 	    	desc_list_length,
   VG_UBYTE 	    	*desc_list);                      

/**
* @addtogroup VGC_SESSION_RETURN_VALUES Function Return Values
* @{
*/
#define VGC_SESSION_STATUS_OK                          (SYSTEM_MAKE_COMPONENT_STATUS(VGC_COMP_ID,VGC_IF_SESSION,SEVERITY_NONE,    VG_STATUS_OK))               /*!< @brief Success status*/
#define VGC_SESSION_STATUS_NOT_IMPLEMENTED			    (SYSTEM_MAKE_COMPONENT_STATUS(VGC_COMP_ID,VGC_IF_SESSION,SEVERITY_SEVERE,  VG_STATUS_NOT_SUPPORTED))    /*!< @brief Function not yet implemented */
#define VGC_SESSION_STATUS_OUT_OF_RESOURCES			    (SYSTEM_MAKE_COMPONENT_STATUS(VGC_COMP_ID,VGC_IF_SESSION,SEVERITY_SEVERE,  VG_STATUS_OUT_OF_RESOURCES)) /*!< @brief No more resources are available */
#define VGC_SESSION_STATUS_INVALID_REQUEST             (SYSTEM_MAKE_COMPONENT_STATUS(VGC_COMP_ID,VGC_IF_SESSION,SEVERITY_SEVERE,  VG_STATUS_INVALID_REQUEST))  /*!< @brief One or more request parameters is invalid */
#define VGC_SESSION_STATUS_FAIL			                (SYSTEM_MAKE_COMPONENT_STATUS(VGC_COMP_ID,VGC_IF_SESSION,SEVERITY_SEVERE,  VG_STATUS_FAIL))             /*!< @brief Failure status */
/** @}
* End of  VGC_SESSION_RETURN_VALUES group belonging
*/

/** @addtogroup VGC_SESSION_InterfaceControl Interface Control
This class provides methods for initialization and termination of the 
VGC_SESSION interface
*@{
*/

/*===========================================================================*/
/**  @brief Init method of the VGC_SESSION interface control class.
This method initializes the VGC_SESSION interface of the VG Client.
@retval #VGC_SESSION_STATUS_OK if the initialization was done successfully, or
@retval #VGC_SESSION_STATUS_FAIL if the initialization failed.
*/
VG_STATUS VGC_SESSION_Init(void);


/*===========================================================================*/
/**  @brief Term method of the VGC_SESSION Interface_Control class.
This method terminates the VGC_SESSION interface of the VGC.
@retval #VGC_SESSION_STATUS_OK
*/
VG_STATUS VGC_SESSION_Term(void);

/** @}
* End of VGC_SESSION_InterfaceControl group belonging
*/

/** @addtogroup VGC_SESSION_GENERIC Generic Session Management
This class provides methods for initiation, termination and monitoring content processing sessions
*@{
*/
/*===========================================================================*/
/**  @brief Function allows the MW to register a client with VG. Once MW opens a session with VG, is specifies the client which will receive the notifications to the session requests.
@param[in] client_callback - Pointer to the client callback function that will be used for session notification processing. 
@param[out] client_id -ID of the client assigned by the  VG

@retval #VGC_SESSION_STATUS_OK if the request completed successfully, or
@retval #VGC_SESSION_STATUS_FAIL if the request failed.
*/
VG_STATUS VGC_SESSION_RegisterClient (
								VGC_SESSION_NOTIFICATION 	*client_callback,
								VG_ULONG   			               *client_id);

/*===========================================================================*/
/**  @brief Function allows the MW to unregister the client.
@param[in] client_id -ID of the client previously assigned by the VG
@retval #VGC_SESSION_STATUS_OK if the request completed successfully, or
@retval #VGC_SESSION_STATUS_FAIL if the request failed.
*/
VG_STATUS VGC_SESSION_UnregisterClient ( VG_ULONG   			    client_id);

/*===========================================================================*/
/**  @brief The VGC_SESSION_Open function is used by to open a CA/DRM Session with the VG.
@param[in] client_id - ID of the client initiating the session. Is retrieved through #VGC_SESSION_RegisterClient function.
@param[in] desc_list_length - length in bytes of the buffer with descriptors
@param[in] desc_list - buffer containing list of descriptors.  
@param[out] session_handle - is set to handle of the opened session

@retval #VGC_SESSION_STATUS_OK if the request accepted, or
@retval #VGC_SESSION_STATUS_FAIL if the request failed.
*/
VG_STATUS VGC_SESSION_Open (     VG_ULONG   	      client_id, 
							                  VG_ULONG 	      desc_list_length,
							                  VG_UBYTE 	      *desc_list,                              
							                  VG_ULONG 	      *session_handle);

/*===========================================================================*/
/**  @brief The VGC_SESSION_PMT_Request function is used to set/update PMT associated with session.
@param[in] session_handle - handle of the opened session
@param[in] pmt_desc_list_length - length of the buffer with common descriptors
@param[in] pmt_desc_list - buffer containing list of common(not stream specific) descriptors
@param[in] pmt_stream_desc_list_length - length of the buffer with descriptors
@param[in] pmt_stream_desc_list - buffer containing list of stream specific descriptors

@retval #VGC_SESSION_STATUS_OK if the request accepted, or
@retval #VGC_SESSION_STATUS_FAIL if the request failed.
*/
VG_STATUS VGC_SESSION_PMTRequest (
								 VG_ULONG 	         session_handle,
								 VG_ULONG 		      pmt_desc_list_length,
								 VG_UBYTE 		      *pmt_desc_list, 
								 VG_ULONG 		      pmt_stream_desc_list_length,
								 VG_UBYTE 		      *pmt_stream_desc_list);




/*===========================================================================*/
/**  @brief The VGC_SESSION_CATRequest function is used to set/update CAT associated with the session.
@param[in] session_handle - handle of the opened session
@param[in] desc_list_length - Length in bytes of the buffer with descriptors
@param[in] desc_list - Buffer with descriptors

@retval #VGC_SESSION_STATUS_OK if the request accepted, or
@retval #VGC_SESSION_STATUS_FAIL if the request failed.
*/
VG_STATUS VGC_SESSION_CATRequest (     VG_ULONG 	session_handle,
								                     VG_ULONG    desc_list_length,
								                     VG_UBYTE    *desc_list);


/*===========================================================================*/
/**  @brief The VGC_SESSION_SetProperty function is used to set/update session properties.
@param[in] session_handle - handle of the opened session
@param[in] property_id - ID of configured property
@param[in] desc_list_length - Length in bytes of the buffer with descriptors
@param[in] desc_list - Buffer with descriptors

@retval #VGC_SESSION_STATUS_OK if the request accepted, or
@retval #VGC_SESSION_STATUS_FAIL if the request failed.
*/
VG_STATUS VGC_SESSION_SetProperty (    VG_ULONG 	session_handle,
                                             VG_ULONG 	property_id,
                                             VG_ULONG 	desc_list_length,
                                             VG_UBYTE 	*desc_list);

/*===========================================================================*/
/**  @brief The VGC_SESSION_Close function is used by to terminate the Session. 
@param[in] session_handle - handle of the opened session

@retval #VGC_SESSION_STATUS_OK if the request accepted, or
@retval #VGC_SESSION_STATUS_FAIL if the request failed.
*/
VG_STATUS VGC_SESSION_Close (VG_ULONG 	session_handle);
/** @}
* End of VGC_SESSION_GENERIC group belonging
*/
/** @}
* End of VGC_SESSION_API group belonging
*/
#ifdef __cplusplus
}
#endif

#include "vgc_out.h"

#endif/* VGC_SESSION_API_H_*/
