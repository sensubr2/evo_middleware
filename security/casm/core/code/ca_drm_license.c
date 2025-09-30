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
*  File Name                  :    ca_drm_license.c
*  Author                      :    Sandesh Shivalingaiah
*  Originated                 :    10-Nov-2013
*
*  Description                :    This file contains the implementation of DRM license interface
*
******************************************************************************
*
*  Modification History
*  --------------------
*  $Revision:    $$Author:     $$Date:     $
*
******************************************************************************/

/*
*******************************************************************************
                    INCLUDES
*******************************************************************************
*/
/* General includes */
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "type.h"
#include "xtvtypes.h"

/* API includes */
#include "apicagen.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coredbg.h"
#include "n3t008.h"
#include "system_common.h"

/* Intramodule includes */
#include "ca_core.h"
#include "vgc_drm.h"
#include "ca_drm_license.h"
#include "ca_drm_license_internal.h"
#include "cautil.h"

/*
********************************************************************************
                    FUNCTION DECLARATIONS
********************************************************************************
*/
static STATUS CA_DRM_CreateLicenseObjectbyID(UBYTE *p_license_id_str,
                                                VGC_DRM_HANDLE *p_license_object);

static STATUS CA_DRM_ValidateGetDRMLicenseInfo(CA_DRM_LICENSE_INFO *p_drm_license_info);

static STATUS CA_DRM_ValidateSetDRMLicenseInfo(CA_DRM_LICENSE_INFO *p_drm_license_info,
                                            CA_DRM_LICENSE_IDENTIFIER_INFO *p_drm_license_identifier_info);

extern USHORT CA_ConvertAsciiToHex(UBYTE *str, UBYTE *hex, USHORT len);

extern void CA_ConvertHexToAscii(UBYTE *nonce_ver, UBYTE *nonce, USHORT len);


/*
********************************************************************************
                    API FUNCTION DEFINITIONS
********************************************************************************
*/

/*******************************************************************************
 *
 *  Function Name : CA_DRM_GetLicenseBodyLength
 *  Description   : Fetches the drm_license_body length. Sync api.
 *
 *  Parameters     :[IN]: license_type - type of license info needed.
 *                        Incase of sending the license outside like IP Client it should be client license
 *                        and incase of storing the license in catalog it should be local license.
 *                  [IN]: p_license_id_str - memory(locked) allocated, deallocated and protected by caller.
 *                  [OUT]: p_drm_license_body_length
 *  Changes       : none
 *  Returns       : STATUS - OK on success, NOT_OK on failure
 *
 ******************************************************************************/
STATUS CA_DRM_GetLicenseBodyLength(CA_DRM_LICENSE_TYPE license_type,
                                   UBYTE *p_license_id_str,
                                   ULONG *p_drm_license_body_length)

{
    STATUS status = NOT_OK;
    VGC_DRM_STATUS vgc_status = VGC_DRM_STATUS_FAIL;
    VGC_DRM_HANDLE license_object = VGC_DRM_INVALID_OBJECT_HANDLE;


    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> CA_DRM_GetLicenseBodyLength",
            "Entry"));
    do
    {
        /* validate inputs */
        if((NULL == p_license_id_str) || (NULL == p_drm_license_body_length))
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_DRM_GetLicenseBodyLength",
                    "invalid input!!!"));
            break;
        }

        status = CA_DRM_CreateLicenseObjectbyID(p_license_id_str, &license_object);

        if(OK != status)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_DRM_GetLicenseBodyLength",
                    "CA_DRM_CreateLicenseObjectbyID() failed with status = %d!!!", status));
            break;
        }

        if(CA_DRM_LICENSE_TYPE_LOCAL_LICENSE == license_type)
        {
            /* Get the length of the license body */
            vgc_status = VGC_DRM_License_GetLocalLicenseLength(license_object,
                                                    (uint32_t*)p_drm_license_body_length);

            if(VGC_DRM_STATUS_OK != vgc_status)
            {
                CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_DRM_GetLicenseBodyLength",
                        "VGC_DRM_License_GetLocalLicenseLength() failed with vgc_status = %#X!!!",
                        vgc_status));
                break;
            }
            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CA_DRM_GetLicenseBodyLength",
                    "Local License Length p_drm_license_body_length = %d license_object = %#X", *p_drm_license_body_length));
        }
        else
        {
            /* Get the length of the license body */
            vgc_status = VGC_DRM_License_GetClientLicenseLength(license_object,
                                                    (uint32_t*)p_drm_license_body_length);

            if(VGC_DRM_STATUS_OK != vgc_status)
            {
                CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_DRM_GetLicenseBodyLength",
                        "VGC_DRM_License_GetClientLicenseLength() failed with vgc_status = %#X!!!",
                        vgc_status));
                break;
            }
            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CA_DRM_GetLicenseBodyLength",
                    "Client License Length p_drm_license_body_length = %d license_object = %#X", *p_drm_license_body_length));
        }

        status = OK;

    }while(0);

    /* Done with fetching license body len. So destroy the object */
    if(VGC_DRM_INVALID_OBJECT_HANDLE != license_object)
    {
        vgc_status = VGC_DRM_License_DestroyObject(license_object);
    }

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- CA_DRM_GetLicenseBodyLength",
            "Exit status = %d", status));

    return status;
}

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
                             CA_DRM_LICENSE_INFO *p_drm_license_info)
{
    STATUS status = NOT_OK;
    VGC_DRM_STATUS vgc_status = VGC_DRM_STATUS_FAIL;
    VGC_DRM_HANDLE license_object = VGC_DRM_INVALID_OBJECT_HANDLE;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> CA_DRM_GetLicenseInfo",
            "Entry"));

    do
    {
        /* validate inputs */
        if((NULL == p_license_id_str) || (NULL == p_drm_license_info))
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_DRM_GetLicenseInfo",
                    "invalid input!!!"));
            break;
        }

        if(OK != CA_DRM_ValidateGetDRMLicenseInfo(p_drm_license_info))
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_DRM_GetLicenseInfo",
                    "CA_DRM_ValidateGetDRMLicenseInfo failed!!!"));
            break;
        }

        /* Get license object */
        if(OK != CA_DRM_CreateLicenseObjectbyID(p_license_id_str, &license_object))
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_DRM_GetLicenseInfo",
                    "CA_DRM_CreateLicenseObjectbyID() failed!!!"));
            break;
        }

        if(CA_DRM_LICENSE_TYPE_LOCAL_LICENSE == license_type)
        {
            /* Get Local license body */
            vgc_status = VGC_DRM_License_GetLocalLicense(license_object,
                                                    p_drm_license_info->p_license_body,
                                                    p_drm_license_info->license_body_length);
            if(VGC_DRM_STATUS_OK != vgc_status)
            {
                CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_DRM_GetLicenseInfo",
                        "VGC_DRM_License_GetLocalLicense() failed with vgc_status = %#X!!!",
                        vgc_status));
                break;
            }

            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CA_DRM_GetLicenseInfo",
                    "Got Local Licnese data license_body_length = %d", p_drm_license_info->license_body_length));
        }
        else
        {
            /* Get Client license body */
            vgc_status = VGC_DRM_License_GetClientLicense(license_object,
                                                    p_drm_license_info->p_license_body,
                                                    p_drm_license_info->license_body_length);
            if(VGC_DRM_STATUS_OK != vgc_status)
            {
                CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_DRM_GetLicenseInfo",
                        "VGC_DRM_License_GetClientLicense() failed with vgc_status = %#X!!!",
                        vgc_status));
                break;
            }

            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CA_DRM_GetLicenseInfo",
                    "Got Client Licnese data license_body_length = %d", p_drm_license_info->license_body_length));
        }

        /* Get sub-license-index */
        vgc_status = VGC_DRM_License_GetSublicenseIndex(license_object,
                                                (uint8_t*)(p_drm_license_info->p_sublicense_index),
                                                (uint32_t*)(&(p_drm_license_info->sublicense_index_length)));
        if(VGC_DRM_STATUS_OK != vgc_status)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_DRM_GetLicenseInfo",
                    "VGC_DRM_License_GetSublicenseIndex() failed with vgc_status = %#X!!!",
                    vgc_status));
            break;
        }

        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CA_DRM_GetLicenseInfo",
                "Got Sub License sublicense_index_length = %d", p_drm_license_info->sublicense_index_length));

        /* Get license expiration date */
        vgc_status = VGC_DRM_License_GetExpirationDate(license_object,
                                (uint32_t*)(&(p_drm_license_info->expiration_date)));

        if(VGC_DRM_STATUS_OK != vgc_status)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_DRM_GetLicenseInfo",
                    "VGC_DRM_License_GetExpirationDate() failed with vgc_status = %#X!!! CASM ignores, as DRMA has not implemented yet",
                    vgc_status));

            /* Do not break. Just ignore, as DRMA has not implemented yet */
            /* break; */
        }

        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CA_DRM_GetLicenseInfo",
                "Got expiration_date info expiration_date = %#X", p_drm_license_info->expiration_date));

        status = OK;

    }while(0);

    /* Done with fetching license info. So destroy the object */
    if(VGC_DRM_INVALID_OBJECT_HANDLE != license_object)
    {
        vgc_status = VGC_DRM_License_DestroyObject(license_object);
    }

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- CA_DRM_GetLicenseInfo",
            "Exit status = %d", status));

    return status;

}


/*
******************************************************************************
         CASM INTERNAL FUNCTION DEFINITIONS
******************************************************************************
*/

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
                        CA_DRM_LICENSE_IDENTIFIER_INFO *p_drm_license_identifier_info)
{
    STATUS status = NOT_OK;
    VGC_DRM_STATUS vgc_status = VGC_DRM_STATUS_FAIL;
    UBYTE p_drm_license_id_hex[VGC_DRM_LICENSE_IDENTIFIER_LEN] = {0};
    ULONG drm_license_id_hex_len = VGC_DRM_LICENSE_IDENTIFIER_LEN;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> CA_DRM_SetLicenseInfo", "Entry"));

    do
    {
        /* Validate inputs */
        if((NULL == p_vg_session) || (NULL == p_drm_license_info) || (NULL == p_drm_license_identifier_info))
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_DRM_SetLicenseInfo",
                    "invalid input!!!"));
            break;
        }

        if(OK != CA_DRM_ValidateSetDRMLicenseInfo(p_drm_license_info, p_drm_license_identifier_info))
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_DRM_SetLicenseInfo",
                    "CA_DRM_ValidateSetDRMLicenseInfo failed!!!"));
            break;
        }

        /* create license object */
        vgc_status = VGC_DRM_License_CreateObject((VGC_DRM_HANDLE *)(&(p_vg_session->license_object)));

        if(VGC_DRM_STATUS_OK != vgc_status)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_DRM_SetLicenseInfo",
                    "VGC_DRM_License_CreateObject() failed with vgc_status = %#X!!!",
                    vgc_status));
            break;
        }

        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CA_DRM_SetLicenseInfo",
                "license_object = %#X", p_vg_session->license_object));

        if(VGC_DRM_INVALID_OBJECT_HANDLE == p_vg_session->license_object)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_DRM_SetLicenseInfo",
                    "VGC_DRM_License_SetLocalLicense() returned invalid handle!!!"));
            break;
        }

        if(OK != CA_DRM_SetLicensedata(p_vg_session, p_drm_license_info))
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_DRM_SetLicenseInfo",
                    "CA_DRM_SetLicensedata() failed"));
            break;
        }

        /* Get drm license identifier */
        vgc_status = VGC_DRM_License_GetIdentifier((VGC_DRM_HANDLE)p_vg_session->license_object,
                                            (uint8_t*)p_drm_license_id_hex,
                                            (uint32_t*)&drm_license_id_hex_len);
        if(VGC_DRM_STATUS_OK != vgc_status)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_DRM_SetLicenseInfo",
                    "VGC_DRM_License_GetIdentifier() failed with vgc_status = %#X!!!",
                    vgc_status));
            break;
        }

        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CA_DRM_SetLicenseInfo",
                "drm_license_id_hex_len = %d", drm_license_id_hex_len));

        CA_ConvertHexToAscii(p_drm_license_identifier_info->p_license_identifier_str,
                            p_drm_license_id_hex,
                            (USHORT)drm_license_id_hex_len);

        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CA_DRM_SetLicenseInfo",
                "p_license_identifier_str = %s",
                p_drm_license_identifier_info->p_license_identifier_str));

        /* Update the license identifier to return to the caller */
        p_drm_license_identifier_info->length = strlen((char*)(p_drm_license_identifier_info->p_license_identifier_str));

        status = OK;

    }while(0);

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- CA_DRM_SetLicenseInfo",
            "license_object = %#X, status = %d", p_vg_session->license_object, status));

    return status;
}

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
void CA_DRM_DestroyLicenseObject(VGC_DRM_HANDLE license_object)
{
    VGC_DRM_STATUS vgc_status = VGC_DRM_STATUS_FAIL;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> CA_DRM_DestroyLicenseObject",
            "license_object = %#X", license_object));

    if(VGC_DRM_INVALID_OBJECT_HANDLE != license_object)
    {
        vgc_status = VGC_DRM_License_DestroyObject(license_object);

        if(VGC_DRM_STATUS_OK != vgc_status)
        {
            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CA_DRM_DestroyLicenseObject",
                    "VGC_DRM_License_DestroyObject failed vgc_status = %#X", vgc_status));
        }
        else
        {
            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CA_DRM_DestroyLicenseObject",
                    "license_object destroyed successfully"));
        }
    }

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- CA_DRM_DestroyLicenseObject",
            "Exit"));
}


/*
*********************************************************************************
        STATIC FUNCTION DEFINITIONS
**********************************************************************************
*/

/*******************************************************************************
 *
 *  Function Name : CA_DRM_ValidateGetDRMLicenseInfo
 *  Description      : Validates the parameters before getting drm license info
 *
 *  Parameters     : [IN]: p_drm_license_info
 *  Changes         : none
 *  Returns          : STATUS
 *
 ******************************************************************************/
static STATUS CA_DRM_ValidateGetDRMLicenseInfo(CA_DRM_LICENSE_INFO *p_drm_license_info)
{
    STATUS status = NOT_OK;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> CA_DRM_ValidateGetDRMLicenseInfo",
            "Entry"));
    do
    {
        if(NULL == p_drm_license_info->p_license_body)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_DRM_ValidateGetDRMLicenseInfo",
                    "p_license_body is NULL!!!"));
            break;
        }

        if(NULL == p_drm_license_info->p_sublicense_index)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_DRM_ValidateGetDRMLicenseInfo",
                    "p_sublicense_index is NULL!!!"));
            break;
        }

        if(0 == p_drm_license_info->license_body_length)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_DRM_ValidateGetDRMLicenseInfo",
                    "license_body_length is Zero!!!"));
            break;
        }

        if(VGC_DRM_SUBLICENSE_INDEX_LEN != p_drm_license_info->sublicense_index_length)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_DRM_ValidateGetDRMLicenseInfo",
                    "sublicense_index_length is incorrect!!!"));
            break;
        }

        status = OK;

    }while(0);

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- CA_DRM_ValidateGetDRMLicenseInfo",
            "status = %d", status));

    return status;
}


/*******************************************************************************
 *
 *  Function Name : CA_DRM_ValidateSetDRMLicenseInfo
 *  Description      : Validates the parameters before setting drm license info
 *
 *  Parameters     : [IN]: p_drm_license_info
 *                        [IN]: p_drm_license_identifier_info
 *  Changes         : none
 *  Returns          : STATUS
 *
 ******************************************************************************/
static STATUS CA_DRM_ValidateSetDRMLicenseInfo(CA_DRM_LICENSE_INFO *p_drm_license_info,
                                            CA_DRM_LICENSE_IDENTIFIER_INFO *p_drm_license_identifier_info)
{
    STATUS status = NOT_OK;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> CA_DRM_ValidateSetDRMLicenseInfo",
            "Entry"));
    do
    {
        if(NULL == p_drm_license_info->p_license_body)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_DRM_ValidateSetDRMLicenseInfo",
                    "p_license_body is NULL!!!"));
            break;
        }

        if(NULL == p_drm_license_info->p_sublicense_index)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_DRM_ValidateSetDRMLicenseInfo",
                    "p_sublicense_index is NULL!!!"));
            break;
        }

        if(0 == p_drm_license_info->license_body_length)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_DRM_ValidateSetDRMLicenseInfo",
                    "license_body_length is Zero!!!"));
            break;
        }
#ifdef ENABLE_PVR_WITH_DRM
        /* in case transcode resume of a drm recorded content we need to set two licenses (recording and transocde license)
        and one sublicense (recording sub license based on the current transcoding position) */
        if((p_drm_license_info->is_transcode_resume) && (NULL == p_drm_license_info->p_transcoding_license))
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_DRM_ValidateSetDRMLicenseInfo",
                    "p_transcoding_license is NULL!!!"));
            break;
        }
        if((p_drm_license_info->is_transcode_resume) && (0 == p_drm_license_info->transcoding_license_body_length))
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_DRM_ValidateSetDRMLicenseInfo",
                    "transcoding_license_body_length is Zero!!!"));
            break;
        }
#endif
        if(NULL == p_drm_license_identifier_info->p_license_identifier_str)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_DRM_GetLicenseInfo",
                    "p_license_identifier_str is NULL!!!"));
            break;
        }

        if(CA_DRM_LICENSE_IDENTIFIER_LEN != p_drm_license_identifier_info->length)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_DRM_ValidateSetDRMLicenseInfo",
                    "length is incorrect!!!"));
            break;
        }

        status = OK;

    }while(0);

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- CA_DRM_ValidateSetDRMLicenseInfo",
            "status = %d", status));

    return status;
}


/*******************************************************************************
 *
 *  Function Name : CA_DRM_CreateLicenseObjectbyID
 *  Description      : Creates license object using license id
 *
 *  Parameters     : [IN]: p_license_id_str
 *                        [OUT]: p_license_object
 *  Changes         : none
 *  Returns          : STATUS
 *
 ******************************************************************************/
static STATUS CA_DRM_CreateLicenseObjectbyID(UBYTE *p_license_id_str,
                                                VGC_DRM_HANDLE *p_license_object)
{
    STATUS status = NOT_OK;
    VGC_DRM_STATUS vgc_status = VGC_DRM_STATUS_FAIL;
    ULONG license_id_str_len = 0, license_id_hex_len = 0;
    HANDLE p_mem_tag = NULL;
    UBYTE *p_mem_license_id_hex = NULL;


    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> CA_DRM_CreateLicenseObjectbyID",
            "Entry"));
    do
    {
        /* Get length of license identifier */
        license_id_str_len = strlen((char*)p_license_id_str);

        p_mem_tag = CORE_MAlloc(license_id_str_len/2);

        if(NULL == p_mem_tag)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_DRM_CreateLicenseObjectbyID",
                    "CORE_MAlloc failed!!!"));
            break;
        }

        p_mem_license_id_hex = (UBYTE*)CORE_MLock((const HANDLE)p_mem_tag);

        if(NULL == p_mem_license_id_hex)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_DRM_CreateLicenseObjectbyID",
                    "CORE_MAlloc failed!!!"));
            break;
        }

        /* Convert from Ascii to Hex */
        license_id_hex_len = CA_ConvertAsciiToHex(p_license_id_str, p_mem_license_id_hex ,license_id_str_len);

        /* Create license object using license_identifier */
        vgc_status = VGC_DRM_License_CreateObjectByIdentifier((uint8_t*)p_mem_license_id_hex,
                                                            (uint32_t)license_id_hex_len,
                                                            p_license_object);
        if(VGC_DRM_STATUS_OK != vgc_status)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_DRM_CreateLicenseObjectByID",
                    "VGC_DRM_License_CreateObjectByIdentifier() failed with vgc_status = %#X!!!",
                    vgc_status));
            break;
        }

        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CA_DRM_CreateLicenseObjectbyID",
                "p_license_object = %#X", *p_license_object));

        if(VGC_DRM_INVALID_OBJECT_HANDLE == (*p_license_object))
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_DRM_CreateLicenseObjectbyID",
                    "VGC_DRM_License_CreateObjectByIdentifier() returned invalid handle!!!"));
            break;
        }

        status = OK;

    }while(0);

    if(NULL != p_mem_license_id_hex)
    {
        CORE_MUnlock(p_mem_tag);
        p_mem_license_id_hex = NULL;
    }

    if(NULL != p_mem_tag)
    {
        CORE_MFree(p_mem_tag);
        p_mem_tag = NULL;
    }

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- CA_DRM_CreateLicenseObjectbyID",
            "Exit status = %d", status));

    return status;
}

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
                             CA_DRM_LICENSE_INFO *p_drm_license_info)
{
    STATUS status = NOT_OK;
    VGC_DRM_STATUS vgc_status = VGC_DRM_STATUS_FAIL;

    do
    {
        /* Set drm license data */
        vgc_status = VGC_DRM_License_SetLocalLicense((VGC_DRM_HANDLE)p_vg_session->license_object,
                                            (uint8_t*)p_drm_license_info->p_license_body,
                                            (uint32_t)p_drm_license_info->license_body_length);

        if(VGC_DRM_STATUS_OK != vgc_status)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_DRM_SetLicensedata",
                    "VGC_DRM_License_SetLocalLicense() failed with vgc_status = %#X!!!",
                    vgc_status));
            break;
        }
        /* Will enable this api once the supporting drm lib is also checked in */
#ifdef ENABLE_PVR_WITH_DRM
        if(p_drm_license_info->is_transcode_resume)
        {
            /* In case of transcode resume of a drm recorded content we need to set two licenses (recording and transocde license)
            and one sublicense (recording sub license based on the current transcoding position) Below Api is to set the drm license of partially tanscoded content*/
            vgc_status = VGC_DRM_License_SetPartialLocalLicense((VGC_DRM_HANDLE)p_vg_session->license_object,
                                            (uint8_t*)p_drm_license_info->p_transcoding_license,
                                            (uint32_t)p_drm_license_info->transcoding_license_body_length);

            if(VGC_DRM_STATUS_OK != vgc_status)
            {
                CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_DRM_SetLicensedata",
                        "VGC_DRM_License_SetPartialLocalLicense() failed with vgc_status = %#X!!!",
                        vgc_status));
                break;
            }
        }
#endif
        /* In case of rb playback/recording content playback/live-streaming to CD, set the sublicense index only
         * during Action_VGSS_ProcessOpenSession. When this function is called as a part of license update, do not
         * set the sublicense index because mediastreamer will take care of setting the proper sublicense index
         * depending on the play position.
         *
         * In case of IP-Client, sublicense index has to be set since mediastreamer does not set sublicense index.
         */
        if((p_vg_session->session_state < VG_SESSION_STATE_OPENED) || (p_vg_session->sessionType == SESSION_TYPE_IMPORT))
        {
            /* Set drm sub-license-index */
            vgc_status = VGC_DRM_License_SetSublicenseIndex((VGC_DRM_HANDLE)p_vg_session->license_object,
                                                (uint8_t*)p_drm_license_info->p_sublicense_index,
                                                (uint32_t)p_drm_license_info->sublicense_index_length);

            if(VGC_DRM_STATUS_OK != vgc_status)
            {
                CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_DRM_SetLicensedata",
                        "VGC_DRM_License_SetSublicenseIndex() failed with vgc_status = %#X!!!",
                        vgc_status));
                break;
            }
        }
        status = OK;

    }while(0);

    return status;
}
