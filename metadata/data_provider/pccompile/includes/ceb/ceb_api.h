/*****************************************************************************
*  Copyright (c) 2013  : Cisco
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems Inc. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Rich Content Experience
*  Task/Module Name    : CEB High
*  File Name           : ceb_api.h
*  Author              : AkshayR, LokeshB
*  Originated          : 3-Dec-2013
*
*  Description         : Interface of the Content Experience Builder component
*
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#ifndef _INCLUDE_CEB_H_DEFINED_
#define _INCLUDE_CEB_H_DEFINED_

#include <stdint.h>

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif


#ifndef _in_ 
#define _in_
#endif

#ifndef _out
#define _out_  
#endif

#ifndef _in_out_
#define _in_out_   
#endif

/**
 * @brief Maximum length of Bookmark Annotation in bytes
 */
#define CEB_MAX_BOOKMARK_ANNOTATION_LEN         (64)

/**
 * @brief Maximum length of Snapshot image URI
 */
#define CEB_MAX_SNAPSHOT_URI_LEN                (64)

/**
 * @brief Maximum length of Bookmark ID
 */
#define CEB_MAX_BOOKMARK_ID_LEN                 (64)


/**
 * @brief Successful API execution
 */
#define CEB_API_STATUS_OK                             (0x0)

/**
 * @brief Unsuccessful API execution
 */
#define CEB_API_STATUS_ERROR                          (0x1)

/**
 * @brief Execution failed due to Invalid/Bad API parameters
 */
#define CEB_API_STATUS_INVALID_PARAM                  (0x2)

/**
 * @brief Illegal execution trying to be performed - Invalid State
 */
#define CEB_API_STATUS_ILLEGAL_OPERATION              (0x3)

/**
 * @brief Execution failed due to no memory availability
 */
#define CEB_API_STATUS_OUT_OF_MEMORY                  (0x4)

#define CEB_API_STATUS_FEATURE_NOT_SUPPORTED                (0x5)

/** @brief Playback Content Handle type */
typedef uint32_t CEB_PLAYER_SESSION_HANDLE;


/** @brief CEB API Status type */
typedef uint32_t CEB_API_STATUS;


/*! @brief Enumeration listing the various types of CEB Input Parameters.  */
typedef enum _CEB_IN_PARAM_TYPE
{
    CEB_IN_PARAM_TYPE_UNDEF,                  /*!< @brief Input Parameter type undefined */
    CEB_IN_PARAM_TYPE_SNAPSHOT,               /*!< @brief Input Parameter type Snapshot (#CEB_IN_PARAM_SNAPSHOT) */
    CEB_IN_PARAM_TYPE_BOOKMARK,               /*!< @brief Input Parameter type Bookmark (#CEB_IN_PARAM_BOOKMARK) */
    CEB_IN_PARAM_TYPE_LASTVALUE               /*!< @brief Input Parameter type last value */
}CEB_IN_PARAM_TYPE;


/*! @brief Enumeration listing the various Image Encoding formats.  */
typedef enum _CEB_IMAGE_ENCODING_TYPE
{
    CEB_IMAGE_ENCODING_TYPE_UNDEF,         /*!< @brief Encoding type undefined */
    CEB_IMAGE_ENCODING_TYPE_BMP,           /*!< @brief Encoding type Microsoft Bit Map */
    CEB_IMAGE_ENCODING_TYPE_LASTVALUE      /*!< @brief Encoding type last value */
}CEB_IMAGE_ENCODING_TYPE;


/*! @brief Enumeration listing the various types of remote uris supported.*/
typedef enum _CEB_REMOTE_URI_TYPE_
{
    CEB_REMOTE_URI_TYPE_UNDEF,             /*!< @brief Remote uri type undefined */
    CEB_REMOTE_URI_TYPE_SNAPSHOT,     /*!< @brief Remote uri type for Snapshot resource using HTTP protocol */
    CEB_REMOTE_URI_TYPE_BOOKMARK,     /*!< @brief Remote uri type for Bookmark resource using HTTP protocol */
    CEB_REMOTE_URI_TYPE_LASTVALUE          /*!< @brief Remote uri type for last value */
}CEB_REMOTE_URI_TYPE;

/*! @brief Structure defining the Image Resolution */
typedef struct _CEB_IMAGE_RESOLUTION
{
    uint16_t width;                           /*!< @brief Image width in pixels */
    uint16_t height;                          /*!< @brief Image height in pixels */
}CEB_IMAGE_RESOLUTION;


/*! @brief Generic String Prameter */
typedef struct _CEB_STRING_PARAM
{
    uint8_t *p_data;        /*!< @brief Pointer to string data */
    uint16_t length;        /*!< @brief Length of string data */
}CEB_STRING_PARAM;


/*! @brief Structure defining the Create Snapshot input parameters */
typedef struct _CEB_IN_PARAM_SNAPSHOT
{
    CEB_IMAGE_ENCODING_TYPE format;          /*!< @brief Required image encoding format */
    CEB_IMAGE_RESOLUTION resolution;         /*!< @brief Required image resolution */
}CEB_IN_PARAM_SNAPSHOT;


/*! @brief Structure defining the Add User Bookmark input parameters */
typedef struct _CEB_IN_PARAM_BOOKMARK
{
    CEB_STRING_PARAM annotation;        /*!< @brief Bookmark annotation */
    CEB_STRING_PARAM snapshot_uri;      /*!< @brief URI of the snapshot image created previously 
                                             that needs to be bookmarked */
    uint32_t position;                  /*!< @brief Position in milli-seconds wrt the begining 
                                             of the content to be bookmarked */                                     
}CEB_IN_PARAM_BOOKMARK;


/*! @brief Structure defining the CEB input parameters  */
typedef struct _CEB_IN_PARAM_
{
    CEB_IN_PARAM_TYPE param_type;            /*!< @brief CEB Parameter type */
    /*! @brief CEB Input parameters */
    union {
        CEB_IN_PARAM_SNAPSHOT *p_snapshot;           /*!< @brief Basic parameter for Snapshot creation */
        CEB_IN_PARAM_BOOKMARK *p_bookmark;           /*!< @brief Basic parameter for Bookmark creation */
    }param;
}CEB_IN_PARAM;


/*****************************************************************************
*
*  Function Name : CEB_Init
*
******************************************************************************/
/*!
  @brief API used to initialize CEB component.


  @return #CEB_API_STATUS_OK               on successful execution
  @return #CEB_API_STATUS_ERROR            for any other error
*/
CEB_API_STATUS CEB_Init (void);            /* This should be called only once during system initiation,
                                             components using CEB componment should not call this function*/


/*****************************************************************************
*
*  Function Name : CEB_Term
*
******************************************************************************/
/*!
  @brief API used to terminate CEB component.


  @return #CEB_API_STATUS_OK               on successful execution
  @return #CEB_API_STATUS_ERROR            for any other error
*/
CEB_API_STATUS CEB_Term (void);           /* This should be called only once during system Termination,
                                             components using CEB componment should not call this function*/

                                             
/*****************************************************************************
*
*  Function Name : CEB_API_CreateSnapshot
*
******************************************************************************/
/*!
  @brief API used to Get snaphot of the current paused video frame.

  @param[in] handle         - Playback Content Handle (Obtained from Player)
  @param[in] p_in_params    - Input Parameters for Snapshot (use #CEB_IN_PARAM_SNAPSHOT)
  @param[in] num_params     - Number of parameters #CEB_IN_PARAM array
  @param[out] p_local_uri         - Pointer to Snapshot URI
  @param[inout] p_local_uri_len   - Pointer to Snapshot URI length

  @return #CEB_API_STATUS_OK                on successful execution
  @return #CEB_API_STATUS_OUT_OF_MEMORY     for cebh running out of memory
  @return #CEB_API_STATUS_INVALID_PARAM     for invalid arguments to function
  @return #CEB_API_STATUS_ILLEGAL_OPERATION for tyring to create snapshot in an invalid state
  @return #CEB_API_STATUS_ERROR             for any other error
*/
CEB_API_STATUS CEB_API_CreateSnapshot (_in_ CEB_PLAYER_SESSION_HANDLE handle, 
                                       _in_ CEB_IN_PARAM *p_in_params, 
                                       _in_ uint8_t num_params, 
                                       _out_ uint8_t *p_local_uri, 
                                       _in_out_ uint8_t *p_local_uri_len);


/*****************************************************************************
*
*  Function Name : CEB_API_DeleteSnapshot
*
******************************************************************************/
/*!
  @brief API used to delete a snaphot created previously.

  @param[in] p_snapshot_uri - URI of the snapshot image 

  @return #CEB_API_STATUS_OK               on successful execution
  @return #CEB_API_STATUS_INVALID_PARAM    for invalid arguments to function
  @return #CEB_API_STATUS_ERROR            for any other error
*/
CEB_API_STATUS CEB_API_DeleteSnapshot (_in_ uint8_t *p_snapshot_uri);


/*****************************************************************************
*
*  Function Name : CEB_API_DeleteAllSnapshots
*
******************************************************************************/
/*!
  @brief API used to delete all snaphots belonging to a content.

  @param[in] p_content_uri - URI of the content of which snapshots need to be deleted

  @return #CEB_API_STATUS_OK               on successful execution
  @return #CEB_API_STATUS_INVALID_PARAM    for invalid arguments to function
  @return #CEB_API_STATUS_ERROR            for any other error
*/
CEB_API_STATUS CEB_API_DeleteAllSnapshots (_in_ uint8_t *p_content_uri);


/*****************************************************************************
*
*  Function Name : CEB_API_AddUserBookmark
*
******************************************************************************/
/*!
  @brief API used to Create a User Bookmark.

  @param[in] p_content_uri - Playback Content Id (in utf 8 format, null terminated)
  @param[in] p_in_params   - Input Parameters for Bookmark addition (use #CEB_IN_PARAM_BOOKMARK)
  @param[in] num_params    - Number of parameters #CEB_IN_PARAM array
  @param[out] p_bookmark_id        - Pointer to Bookmark URI
  @param[inout] p_bookmark_id_len  - Pointer to Bookmark URI length

  @return #CEB_API_STATUS_OK               on successful execution
  @return #CEB_API_STATUS_INVALID_PARAM    for invalid arguments to function
  @return #CEB_API_STATUS_ERROR            for any other error
  @return #CEB_API_STATUS_OUT_OF_MEMORY    for cebh running out of memory
*/
CEB_API_STATUS CEB_API_AddUserBookmark (_in_ uint8_t *p_content_uri, 
                                        _in_ CEB_IN_PARAM *p_in_params,
                                        _in_ uint8_t num_params,
                                        _out_ uint8_t *p_bookmark_id,
                                        _in_out_ uint8_t *p_bookmark_id_len);


/*****************************************************************************
*
*  Function Name : CEB_API_RemoveUserBookmark
*
******************************************************************************/
/*!
  @brief API used to delete a previously created user bookmark.


  @param[in] p_bookmark_id - ID of the user bookmark to be deleted.

  @return #CEB_API_STATUS_OK               on successful execution.
  @return #CEB_API_STATUS_INVALID_PARAM    for invalid arguments to function - Bookmark ID does not exist.
  @return #CEB_API_STATUS_ERROR            for any other error.
*/
CEB_API_STATUS CEB_API_RemoveUserBookmark (_in_ uint8_t *p_bookmark_id);


/*****************************************************************************
*
*  Function Name : CEB_API_GenerateRemoteUri
*
******************************************************************************/
/*!
  @brief API used to generate Remote Uri.


  @param[in] p_uri - URI of the resouce for the which a remote URI needs to be generated
  @param[in] remote_uri_type Type of remote URI that needs to be generated.
  @param[out] p_remote_uri Pointer to remote uri memory buffer
  @param[inout] p_remote_uri_len Pointer to the length of the remote uri memory buffer

  @return #CEB_API_STATUS_OK               on successful execution.
  @return #CEB_API_STATUS_INVALID_PARAM    for invalid arguments to function - Bookmark ID does not exist.
  @return #CEB_API_STATUS_ERROR            for any other error.
*/
CEB_API_STATUS CEB_API_GenerateRemoteUri (_in_ uint8_t *p_uri, _in_ CEB_REMOTE_URI_TYPE remote_uri_type,
                                         _out_ uint8_t *p_remote_uri,
                                         _in_out_ uint8_t *p_remote_uri_len);

#ifdef __cplusplus
}
#endif

#endif /* _INCLUDE_CEB_H_DEFINED_ */

