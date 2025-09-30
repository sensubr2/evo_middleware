/*******************************************************************************
 *  Copyright (c) NDS Limited 2011-2012
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this code and related documentation together with
 *  any other associated intellectual property rights are vested in
 *  NDS Limited and may not be used except in accordance with the terms
 *  of the license that you have entered into with NDS Limited.
 *  Use of this material without an express license from NDS Limited
 *  shall be an infringement of copyright and any other intellectual
 *  property rights that may be incorporated with this material.
 ********************************************************************************
 *
 *  Project Name         : Image cache
 *  Task/Module Name     : Image cache
 *  File Name            : imagecaching.h
 *  Author               : Ravikumara Siddappa
 *  Originated           :
 *
 *  Description          : AppEngine header file for Image caching module.
 *
 *******************************************************************************/
#ifndef _IMAGECACHING_H_
#define _IMAGECACHING_H_

typedef struct _IMAGE_REQUEST_INFO
{
    API_MDM_ASSET_CONFIG_PARAMS data_config;
    API_MDM_IMAGE_DATA_INFO *data_info;
}IMAGE_REQUEST_INFO;

typedef struct _AP_PL_IMAGE_CONTENT_EVENT
{
    uint32_t user_context;
    API_MDM_HANDLE req_handle;
    API_MDM_EVENT event;
    API_MDM_PL_DATA_ACQUIRED payload;
}AP_PL_IMAGE_CONTENT_EVENT;

typedef enum _DATABASE_LOAD_STATUS
{
    DATABASE_NOT_LOADED = 0,
    DATABASE_LOADED = 1
} DATABASE_LOAD_STATUS;

typedef enum _IMAGE_CONTENT_FILTER_TYPE
{
    ACQUIRE_ON_DEMAND =101,
    TO_BE_PERSIST = 102,
    IMAGE_MASK = 104,
    IMAGE_PROPERTY_ID = 105,
    IMAGE_CONTENT_INPUT = 106
}IMAGE_CONTENT_FILTER_TYPE;

typedef enum _IMAGE_PROPETY_DATA
{
    PROPERTY_IMAGE_DATA = 101
}IMAGE_PROPETY_DATA;

typedef enum _REQUEST_TYPE
{
    REQUEST_TYPE_IMAGE_CONTENT_QUERY = 7
}REQUEST_TYPE;

typedef enum _REQUEST_STATUS
{
    REQUEST_STATUS_SUCCESS = 0,
    REQUEST_STATUS_FAILURE = 1,
    REQUEST_STATUS_TIMEDOUT = 2,
    REQUEST_STATUS_PARTIAL = 3,
    REQUEST_STATUS_INVALID_PARAMETER = 4,
    REQUEST_STATUS_MEMORY_UNAVAILABLE = 5
}REQUEST_STATUS;

typedef enum _CONFIG_ID_TYPE
{
    CONFIG_ID_NONE,
    CONFIG_CATALOGUE_ID,
    CONFIG_BOUQUET_ID,
    CONFIG_REGION_ID,
    CONFIG_ID_MAX
} CONFIG_ID_TYPE;

typedef enum _LOCALIZATION_INFO_TYPE
{
    LOCALIZATION_INFO_TYPE_NONE         =   0,
    LOCALIZATION_INFO_TYPE_THUMBNAIL    =   1,/* Used for Thumbnail */
    LOCALIZATION_INFO_TYPE_ONE_WAY_CHL  =   2,/* Used when I-way channel logo is supported i.e MHC/MRS */
    LOCALIZATION_INFO_TYPE_TWO_WAY_CHL  =   3,/* Used when II-way channel logo is supported i.e CMDC/HTTP */
    LOCALIZATION_INFO_TYPE_END          =   4
}LOCALIZATION_INFO_TYPE;

typedef struct _IMAGE_CONTENT_CONFIGURATION
{
    UBYTE image_property_type; /* image propery could be service logo/Thumbnail/poster type */
    UBYTE retrieval_src_type;  /* retrieval Source could be CMDC/HTTP/PCDB/MHC */
    UBYTE image_mask; /*  Its a mask value i.e combination of multiple image_types.*/
    ULONG localization_info_type; /* refer LOCALIZATION_INFO_TYPE */
}IMAGE_CONTENT_CONFIGURATION;

typedef void(*ImageContentResponseCallbackHandler)(
    _in_ API_MDM_HANDLE request_handle, _in_ UBYTE request_status,
    _in_ API_MDM_PL_DATA_ACQUIRED *data_payload);

/*****************************************************************************
* Function Name : ENGAPIImageCachingGetDatabaseLoadStatus
* Description   : Function to get database download status
* Parameters    : ULONG content_type -Content type
*                 ULONG property_id - PropertyID
*                 DATABASE_LOAD_STATUS *load_status
*				  - Output memory where the database load status will be filled.
* Returns       : STATUS - OK if load is successful.
*                 ERROR if invalid parameter is passed.
*****************************************************************************/
STATUS ENGAPIImageCachingGetDatabaseLoadStatus(_in_ ULONG content_type,
    _in_ ULONG property_id, _out_ DATABASE_LOAD_STATUS *load_status);

/*****************************************************************************
* Function Name : ENGAPIImageCachingSendImageContentRequest
* Description   : Function to get metadata request handle
* Parameters    : IMAGE_REQUEST_INFO image_request_info -Request info
*                 API_MDM_HANDLE request_handle
*				  - Output variable ,handle for the image content request.
* Returns       : STATUS - OK if request is successful.
*                 ERROR if invalid parameter is passed.
*****************************************************************************/
STATUS ENGAPIImageCachingSendImageContentRequest(
    _in_ IMAGE_REQUEST_INFO *image_request_info, _out_ API_MDM_HANDLE *request_handle);

/*****************************************************************************
* Function Name :   ENGAPIImageCachingRegisterImageContentResponseListener
* Description   :   Register a Image content Response handler for recieving the
*                   Image content response status events. Application will be
*					notified of Metadata Image content query status events only
*					if this is registered.
* Parameters    :   ImageContentResponseCallbackHandler image_request_handler
*					- Image content response Handler
* Returns       :   void.
*****************************************************************************/
void ENGAPIImageCachingRegisterImageContentResponseListener(
	_in_ ImageContentResponseCallbackHandler image_request_handler);

/*****************************************************************************
* Function Name : ENGAPIImageCachingDestroyImageContentRequest
* Description   : Function to destroy metadata request handle
* Parameters    : API_MDM_HANDLE request_handle -request handle
* Returns       : STATUS - OK if operation is successful.
*                 ERROR if destroying request with MDM failed.
*****************************************************************************/
STATUS ENGAPIImageCachingDestroyImageContentRequest(
 _in_ API_MDM_HANDLE request_handle);
 
#ifdef FEATURE_CHANNEL_LOGO
/*****************************************************************************
* Function Name : ENGAPIImageCachingGetMetaData
* Description   : Function to get Meta Data 
* Parameters    : IN: metadata_config -requesting for particular asset type .
*                 IN/OU: metadata_info -The meta data will be retrieved based on
*                 the mdm locator,the source type and 
*                 the image type information specified by the Application
* Returns       : STATUS - OK if operation is successful.
*                 ERROR if  Getting in ServiceLogo URL  failed.
*****************************************************************************/
STATUS ENGAPIImageCachingGetMetaData(
        _in_ API_MDM_METADATA_CONFIG *metadata_config, _in_out_ API_MDM_METADATA_INFO *metadata_info);
#endif /*FEATURE_CHANNEL_LOGO*/

/*****************************************************************************
* Function Name : ENGAPIImageCachingRetrievePropertyInfo
* Description   : Function to get property info for a given property type. i.e., 
*                   to get quota availability status for caching
* Parameters    : _in_ API_MDM_ASSET_CONFIG_PARAMS config_params -configuration params
*                 _in_ API_MDM_PROPERTY_TYPE prop_type - property type
*                 _out_ API_MDM_PROPERTY_INFO *property_info - Property information 
*               :
* Returns       : STATUS - MDM_STATUS_OK if MDM API successful.
*                 MDM_STATUS_INVALID_PARAMETER if invalid parameter is passed.
*****************************************************************************/
STATUS ENGAPIImageCachingRetrievePropertyInfo(_in_ API_MDM_ASSET_CONFIG_PARAMS config_params,
    _in_ API_MDM_PROPERTY_TYPE prop_type, _out_ API_MDM_PROPERTY_INFO *property_info);

/*****************************************************************************
*
* Function Name :   IMAGECACHING_DestroyImageContentRequestData
* Description   :    Function to destroy data of image content request 
* Parameters    :   API_MDM_HANDLE request_handle -request handle
*			       ULONG data_handle.
*
* Returns       :   STATUS - OK if operation is successful.
*                           ERROR if destroying request with MDM failed.
*
*****************************************************************************/
STATUS IMAGECACHING_DestroyImageContentRequestData(_in_ API_MDM_HANDLE request_handle,
																  _in_ ULONG data_handle);

/*****************************************************************************
* Function Name : IMAGECACHING_InitGlobals
* Description   : Initialize all the global vairables of the module.
* Parameters    : None
* Returns       : void
*****************************************************************************/
void IMAGECACHING_InitGlobals(void);

/*****************************************************************************
* Function Name : IMAGECACHING_Init
* Description   : Initialize all the MDM module.
* Parameters    : None
* Returns       : void
*****************************************************************************/
void IMAGECACHING_Init(void);

/*****************************************************************************
* Function Name : IMAGECACHING_Handler
* Description   : Handler EPGE Self-posted notifications in RMD module for
*				  Image content request.
* Parameters    : ULONG event - Notification event to be handled
*                 void *payload - pointer for self-posted payload structure
* Returns       : STATUS
*****************************************************************************/
STATUS IMAGECACHING_Handler(_in_ ULONG event, _in_ void* payload);

/*****************************************************************************
* Function Name : IMAGECACHING_SetImageContentConfigurationSettings
* Description   : Function to set image content configuration settings.
*				  i.e. database initialisation.
* Parameters    : void
* Returns       : STATUS
*****************************************************************************/
STATUS IMAGECACHING_SetImageContentConfigurationSettings(void);

#endif /* _IMAGECACHING_H_ */

