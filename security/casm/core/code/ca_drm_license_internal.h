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
*  File Name                  :    ca_drm_license_internal.h
*  Author                      :    Sandesh Shivalingaiah
*  Originated                 :    08-Jan-2014
*  Dependency              :    ca_drm_license.h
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
#ifndef CA_DRM_LICENSE_INTERNAL_INCLUDED
#define CA_DRM_LICENSE_INTERNAL_INCLUDED

#include "vg_cadrm_types.h"
#include "vg_session.h"

/*********************
 *  function prototypes   *
 *********************/

/*******************************************************************************
 *
 *  Function Name : CA_DRM_SetLicenseInfo
 *  Description      : Set the drm license info with drma.
 *                         Memory for drm_license_blob, drm_sublicense_index and license_identifier are
 *                         allocated and deallocated by the caller.
 *                         Length of drm_license_identifier is IN/OUT. IN is CA_DRM_LICENSE_IDENTIFIER_LEN
 *
 *  Parameters     : [IN_OUT]: p_vg_session
 *                   [IN]: p_drm_license_info
 *                   [OUT]: p_drm_license_identifier_info
 *
 *  Changes         : none
 *  Returns          : STATUS - OK on success, NOT_OK on failure
 *
 ******************************************************************************/
STATUS CA_DRM_SetLicenseInfo(VG_SESSION *p_vg_session,
                        CA_DRM_LICENSE_INFO *p_drm_license_info,
                        CA_DRM_LICENSE_IDENTIFIER_INFO *p_drm_license_identifier_info);

/*******************************************************************************
 *
 *  Function Name : CA_DRM_SetLicensedata
 *  Description   : Sets license data in to license object. If this function is called as a part of
 *                  update license data, no need to set the sublicense index.
 *
 *  Parameters    : [IN]: p_vg_session
 *                  [IN]: p_drm_license_info
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CA_DRM_SetLicensedata(VG_SESSION *p_vg_session,
                             CA_DRM_LICENSE_INFO *p_drm_license_info);

/*******************************************************************************
 *
 *  Function Name : CA_DRM_DestroyLicenseObject
 *  Description      : Destroys the license object
 *
 *  Parameters     : [IN]: license_object
 *  Changes         : none
 *  Returns          : none
 *
 ******************************************************************************/
void CA_DRM_DestroyLicenseObject(VGC_DRM_HANDLE license_object);

#endif /*CA_DRM_LICENSE_INTERNAL_INCLUDED*/

