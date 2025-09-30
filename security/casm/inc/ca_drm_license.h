/*****************************************************************************
*  Copyright (c) 2013  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             :    Generic casm Interface
*  Task/Module Name     :    CA DRM License
*  File Name                  :    ca_drm_license.h
*  Author                      :    Sandesh Shivalingaiah
*  Originated                 :    06-Nov-2013
*
*  Description                :    This file contains the CASM configuration functions
*
******************************************************************************
*
*  Modification History
*  --------------------
*  $Revision:     $$Author:     $$Date:    $
*
******************************************************************************/
#ifndef CA_DRM_LICENSE_INCLUDED
#define CA_DRM_LICENSE_INCLUDED


/**************
 *  macros   *
 **************/
#ifndef CA_DRM_SUBLICENSE_INDEX_LEN
#define CA_DRM_SUBLICENSE_INDEX_LEN		    (32) /*!< @brief Length of sub-license index blob*/
#endif

#ifndef CA_DRM_LICENSE_IDENTIFIER_LEN
#define CA_DRM_LICENSE_IDENTIFIER_LEN       (68) /*!< @brief Length of license identifier*/
#endif


/**************
 *  structs   *
 **************/
/** @brief DRM license identifier info. */
typedef enum CA_DRM_LICENSE_TYPE
{
    CA_DRM_LICENSE_TYPE_START = 0,

    CA_DRM_LICENSE_TYPE_LOCAL_LICENSE,      /* For Storing license in catalog use local */
    CA_DRM_LICENSE_TYPE_CLIENT_LICENSE,     /* For Sending license outside STB to IPC use client */

    CA_DRM_LICENSE_TYPE_END

} CA_DRM_LICENSE_TYPE;



/**************
 *  structs   *
 **************/
/** @brief DRM license identifier info. */
typedef struct ca_drm_license_identifier_info
{
    UBYTE   *p_license_identifier_str;
    ULONG   length; /* IN, OUT - specifies the allocated size for the identifier array on entrance and the actual data size upon return */
} CA_DRM_LICENSE_IDENTIFIER_INFO;


/*********************
 *  function prototypes   *
 *********************/

/*******************************************************************************
 *
 *  Function Name : CA_DRM_GetLicenseBodyLength
 *  Description   : Fetches the drm_license_body length based on the license type.
 *
 *  Parameters    : [IN]: license_type - type of license info needed.
 *                        Incase of sending the license outside like IP Client it should be client license
 *                        and incase of storing the license in catalog it should be local license.
 *                  [IN]: p_license_id_str
 *                  [OUT]: p_drm_license_length
 *  Changes       : none
 *  Returns       : STATUS - OK on success, NOT_OK on failure
 *
 ******************************************************************************/
STATUS CA_DRM_GetLicenseBodyLength(CA_DRM_LICENSE_TYPE license_type,
                                   UBYTE *p_license_id_str,
                                   ULONG *p_drm_license_body_length);


/*******************************************************************************
 *
 *  Function Name  : CA_DRM_GetLicenseInfo
 *  Description    : Fetches the drm license info based on the license type.
 *                   Memory for drm_license_blob and drm_sublicense_index are allocated and deallocated
 *                   by the caller.
 *                   Length of drm_license_blob should be obtained from CA_DRM_GetLicenseLength().
 *                   Length of drm_sublicense_index is IN/OUT. IN is CA_DRM_SUBLICENSE_INDEX_LEN.
 *
 *  Parameters     : [IN]: license_type - type of license info needed.
 *                         Incase of sending the license outside like IP Client it should be client license
 *                         and incase of storing the license in catalog it should be local license.
 *                   [IN]: p_license_id_str
 *                   [OUT]: p_drm_license_info
 *  Changes        : none
 *  Returns        : STATUS - OK on success, NOT_OK on failure
 *
 ******************************************************************************/
STATUS CA_DRM_GetLicenseInfo(CA_DRM_LICENSE_TYPE license_type,
                             UBYTE *p_license_id_str,
                             CA_DRM_LICENSE_INFO *p_drm_license_info);

#endif /*CA_DRM_LICENSE_INCLUDED*/

