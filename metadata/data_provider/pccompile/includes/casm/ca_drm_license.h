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
 
/** @brief DRM license info. */
typedef struct ca_drm_license_info
{
    UBYTE   *p_license_body; 
    ULONG   license_body_length; 
    UBYTE   *p_sublicense_index;
    ULONG   sublicense_index_length; /* IN, OUT - specifies the allocated size for the index array on entrance and the actual data size upon return */
    ULONG   expiration_date;
}CA_DRM_LICENSE_INFO;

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
 *  Description      : Fetches the drm_license_body length. 
 *
 *  Parameters     : [IN]: p_license_id_str
 *                        [OUT]: p_drm_license_length
 *  Changes         : none
 *  Returns          : STATUS - OK on success, NOT_OK on failure
 *
 ******************************************************************************/
STATUS CA_DRM_GetLicenseBodyLength(UBYTE *p_license_id_str,
                                            ULONG *p_drm_license_body_length);


/*******************************************************************************
 *
 *  Function Name : CA_DRM_GetLicenseInfo
 *  Description      : Fetches the drm license info. 
 *                         Memory for drm_license_blob and drm_sublicense_index are allocated and deallocated 
 *                         by the caller.
 *                         Lenght of drm_license_blob should be obtained from CA_DRM_GetLicenseLength().
 *                         Length of drm_sublicense_index is IN/OUT. IN is CA_DRM_SUBLICENSE_INDEX_LEN.
 *
 *  Parameters     : [IN]: p_license_id_str
 *                        [OUT]: p_drm_license_info
 *  Changes         : none
 *  Returns          : STATUS - OK on success, NOT_OK on failure
 *
 ******************************************************************************/
STATUS CA_DRM_GetLicenseInfo(UBYTE *p_license_id_str,
                                    CA_DRM_LICENSE_INFO *p_drm_license_info);

/*******************************************************************************
 *
 *  Function Name : CA_DRM_SetLicenseInfo
 *  Description      : Set the drm license info with drma.
 *                         Memory for drm_license_blob, drm_sublicense_index and license_identifier are 
 *                         allocated and deallocated by the caller. 
 *                         Length of drm_license_identifier is IN/OUT. IN is CA_DRM_LICENSE_IDENTIFIER_LEN 
 *
 *  Parameters     : [IN]: connection
 *                        [IN]: p_drm_license_info
 *                        [OUT]: p_drm_license_identifier_info 
 *  Changes         : none
 *  Returns          : STATUS - OK on success, NOT_OK on failure
 *
 ******************************************************************************/
STATUS CA_DRM_SetLicenseInfo(CA_DRM_LICENSE_INFO *p_drm_license_info, 
                        CA_DRM_LICENSE_IDENTIFIER_INFO *p_drm_license_identifier_info);                                        

#endif /*CA_DRM_LICENSE_INCLUDED*/

