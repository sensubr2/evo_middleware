/*****************************************************************************
*  Copyright (c) 2001  : NDS - Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  VG Session Support
*  File Name           :  svmdrm.c
*  Author              :  Ramesh Arsam
*  Originated          :  3-4-13
*
*  Description         :  Provides Utility functions to
*                             1. Check if a service/Asset if DRM Protected or not
*                             2. Opens a DRM session with VG Session
*                             3. Set the acquired DRM License ID with SHIM
*
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date:     $
******************************************************************************/

#if defined (ENABLE_DRM_ABR) || defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO) || defined(ENABLE_MEDIA_GATEWAY) || defined(ENABLE_MEDIA_GATEWAY_CLIENT) || defined (ENABLE_DRM_SUPPORT) || defined (VG_SESSION_SUPPORT)

/* ANSI includes */
#include <assert.h>
#include <string.h>
#include <stdlib.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdiscart.h"
#include "hdidemux.h"
#include "hdievent.h"
#ifdef CDI
#include "hdishim_common.h"
#endif

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "apievent.h"
#include "apixdbg.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apicontext.h"
#include "apiinit.h"

#if defined (ENABLE_MS_SMOOTH_STREAMING) || defined (ENABLE_DRM_ABR)
/*Apimdm dependecies  */
#include <nds/xstd.h>
#include "systemtime.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "apimdm.h"
#endif

/* Intermodule includes*/
#include "tv_core.h"
#include "coretask.h"
#include "hx_vcr.h"
#include "database.h"
#include "xt_t048.h"
#include "sienq.h"
#include "xconn.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "svmevent.h"
#include "coredbg.h"
#include "private_data.h"
#include "cmi_cmm.h"
#include "apicagen.h"

#if defined(ENABLE_SYNC_AND_GO) || defined(ENABLE_MEDIA_GATEWAY_CLIENT) || defined(ENABLE_MEDIA_GATEWAY) || defined(ENABLE_MS_SMOOTH_STREAMING) || defined(ENABLE_DRM_SUPPORT)
#include "vgc_drm.h"
#include "ca_drm_license.h"
#endif /* ENABLE_SYNC_AND_GO */

/* Intramodule includes*/
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "res_mang.h"
#include "fro_prod.h"
#include "servctrl.h"
#include "hdwrctrl.h"
#include "compctrl.h"
#include "nwf_prod.h"
#include "svmdrm.h"
#include "svmvgss.h"

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
#include "hnsm_api.h"
#include "hnsm_common.h"
#include "svmhnsm.h"
#endif

#ifdef ENABLE_MEDIA_GATEWAY
#include "network_cons.h"
#endif

#ifndef MAX_NUM_OF_DRM_INFO_OBJECTS
#define MAX_NUM_OF_DRM_INFO_OBJECTS    (8) /*Equal to max num of xconnections possible*/
#endif

#define MAX_DRM_TOKEN_SIZE (3*1024) /*3K for the token size for the token that we recieve from the PRM */


typedef struct Linkable
{
    struct Linkable *next;
} LINKABLE;

/* free list class */

typedef struct FreeList
{
    void (* Push)(struct FreeList *self, void *linkable);
    void * (* Pop)(struct FreeList *self);
    LINKABLE *top;
    USHORT item_count;
} FREE_LIST;


/*DRM license identifier information*/
typedef struct drm_license_identifier_info
{
    DRM_LICENSE_STATUS drm_license_status;
    void *drm_license_id_tag;
    XCONNECTION xconnection;
    struct drm_license_identifier_info *next;
}DRM_LICENSE_IDENTIFIER_INFO;


static void VGSS_DRMInfo_FreeListPushObject(FREE_LIST *self, void *linkable);
static void * VGSS_DRMInfo_FreeListPop(FREE_LIST *self);
static STATUS VGSS_StoreDRMLicenseID(XCONNECTION xconnection, void* license_identifier_tag);

extern void XCGetServiceRefFromXLocator(const XLOCATOR *src_cfg, SERVICE_REF *new_service_ref);
extern STATUS CAL_GetCMDCServiceIDFromServiceRef(const SERVICE_REF *service_ref, UBYTE* cmdc_service_id, ULONG* size);
extern STATUS Cal_GetServiceInfo(const SERVICE_REF *service_ref, SERV_INFO *service_info);
/* ULive01939462 */
extern STATUS Cal_CheckServiceDeliveryTypeForABR(SERVICE_REF *service_ref);
extern void VGSS_PrintDescriptorData(UBYTE *desc_data, ULONG desc_list_length);

/*-------Data section----------*/
FREE_LIST free_drm_license_info_object_pool =
{
    VGSS_DRMInfo_FreeListPushObject,
    VGSS_DRMInfo_FreeListPop,
    NULL,
    0
};

static DRM_LICENSE_IDENTIFIER_INFO f_drm_license_info[MAX_NUM_OF_DRM_INFO_OBJECTS];
static DRM_LICENSE_IDENTIFIER_INFO *f_base_drm_license_info = NULL;
static DRM_LICENSE_IDENTIFIER_INFO *VGSS_DRMInfo_GetFreeObjectFromPool(void);
static DRM_LICENSE_IDENTIFIER_INFO *VGSS_DRMInfo_GetObjectByXconnection(ULONG xconnection);
static DRM_LICENSE_IDENTIFIER_INFO* VGSS_DRMInfo_CreateObject(UBYTE offset);
static DRM_LICENSE_IDENTIFIER_INFO * VGSS_DRMInfo_GetLicenseObject(XCONNECTION xconnection);
static STATUS VGSS_SetLicenseId(XCONNECTION xconnection, void* license_identifier_tag);
static void VGSS_DRMInfo_InitializeObject(DRM_LICENSE_IDENTIFIER_INFO *drm_license_info);
static void VGSS_DRMInfo_FreeListPush(FREE_LIST *self, void *linkable);
static void VGSS_DRMInfo_ReturnObjectToPool(DRM_LICENSE_IDENTIFIER_INFO *drm_license_info);
static void VGSS_DRMInfo_AddObjectToList(DRM_LICENSE_IDENTIFIER_INFO *new_drm_license_info);
static void VGSS_DRMInfo_RemoveObject(DRM_LICENSE_IDENTIFIER_INFO *drm_license_info);
static void VGSS_DRMInfo_DisplayObjects(void);

static void VGSS_IsVodAssetDrmProtected(CORE_CONNECTION* pcc, BOOLEAN *drm_protected);
/* ULive01939462 */
static void VGSS_IsServiceVODOTT(CORE_CONNECTION* pcc, BOOLEAN *p_ott_vod);
static void VGSS_IsLinerServiceDrmProtected(CORE_CONNECTION* pcc, BOOLEAN *drm_protected);
static void VGSS_CheckLinearServiceIsOTT(CORE_CONNECTION* pcc, BOOLEAN *p_ott_service);
static MEMORY_TAG VGSS_AllocateMemoryForAssetID(PHYSICAL_CONTENT_ID *phy_content_id);
static MEMORY_TAG VGSS_AllocateMemoryForHfecm(HFECM_TYPE *hfecm_type,BOOLEAN is_abr_sm_enabled);

#ifdef ENABLE_DRM_ABR
static void VGSS_SetDrmSessionInfo(DRM_SESSION_INFO *drm_session_info,
                                   MEMORY_TAG asset_id_memory_tag, USHORT asset_id_len,
                                   MEMORY_TAG hfecm_memory_tag, USHORT drm_token_len,DRM_PROTECTION_TYPE drm_protection_type,
                                   BOOLEAN is_abr_sm_enabled);
static STATUS VGSS_SetDRMABRLinearTVSessionParams(CORE_CONNECTION *pcc,
                                                  BOOLEAN drm_protected,
                                                  DRM_SESSION_INFO* drm_session_info);
#endif /* ENABLE_DRM_ABR */

/*******************************************************************************
 *
 *  Function Name : VGSS_IsServiceDrmProtected
 *  Description   : checks if drmProtected flag for a service is set or not
 *
 *  Parameters    : pcc: pointer to the xconnection structure.
 *  Changes       :
 *  Returns       : TRUE if servce protected or not. else FLASE.
 *
 ******************************************************************************/
BOOLEAN VGSS_IsServiceDrmProtected(CORE_CONNECTION* pcc)
{
    BOOLEAN drm_protected = FALSE;

     XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_IsServiceDrmProtected",
                                           "pcc->conn_id %d",pcc->conn_id));

#ifdef ENABLE_DRM_ABR
    if (GetXconnIdForAbrVod() == pcc->conn_id)
    {
        /* ULive01939462 */
        /* Check for VOD asset DRM protection */
        VGSS_IsVodAssetDrmProtected(pcc, &drm_protected);
    }
    else if ((E_XCONNID_OTT_ABR1_LIVE1  == pcc->conn_id) ||
             (E_XCONNID_OTT_ABR1_RECORD == pcc->conn_id))
    {
        /* CHeck for Linear serivce DRM protection */
        VGSS_IsLinerServiceDrmProtected(pcc, &drm_protected);
    }
#endif

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_IsServiceDrmProtected",
                   "drm_protected = %d", drm_protected));

    return drm_protected;
}

/* ULive01939462 */
/*******************************************************************************
 *
 *  Function Name : VGSS_IsServiceOTT
 *  Description   : checks for OTT service or not.
 *
 *  Parameters    : pcc: pointer to the xconnection structure.
 *  Changes       :
 *  Returns       : TRUE if OTT serive. else FLASE.
 *
 ******************************************************************************/
BOOLEAN VGSS_IsServiceOTT(CORE_CONNECTION* pcc)
{
    BOOLEAN ott_service = FALSE;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_IsServiceOTT",
                   "pcc->conn_id %d",pcc->conn_id));

#ifdef ENABLE_DRM_ABR
    if (GetXconnIdForAbrVod() == pcc->conn_id)
    {
        /* Check whether VOD is OTT or not */
        VGSS_IsServiceVODOTT(pcc, &ott_service);
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_IsServiceOTT",
                       "OTT linear serivce"));

        /* Check whether linear serivce is for OTT or not */
        VGSS_CheckLinearServiceIsOTT(pcc, &ott_service);
    }
#endif /* ENABLE_DRM_ABR */

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_IsServiceOTT",
                   "ott_service = %d", ott_service));

    return ott_service;
}

#ifdef ENABLE_DRM_ABR
/*******************************************************************************
 *
 *  Function Name : VGSS_IsVodAssetDrmProtected
 *  Description   : checks if drmProtected flag for a VOD Asset is set or not
 *
 *  Parameters    : pcc: pointer to the xconnection structure.
 *                  drm_protected - out param TRUE if VOD Asset protected or not.
 *  Changes       :
 *  Returns       :  void
 *
 ******************************************************************************/
static void VGSS_IsVodAssetDrmProtected(CORE_CONNECTION* pcc, BOOLEAN *drm_protected)
{
    XCONN_EXT_INFO xconn_ext_info;
    XSTATUS status = NOT_OK;
    XCONN_EXT_INFO_TYPE xcon_info_type = RECORD_EXT_INFO;

    memset((void*)&xconn_ext_info, 0, sizeof(xconn_ext_info));

    xcon_info_type = VGSS_GetExtendedXconnType(pcc->conn_type);

    if(xcon_info_type == ABR_VOD_CONFIG_INFO)
    {
        status = X48_GetXconnExtendedInfo(pcc->xconnection, xcon_info_type, &xconn_ext_info);

        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_IsVodAssetDrmProtected",
                        " stat - %d DRM flag - %d ", status, xconn_ext_info.INFO.abrvod_param.flags));

        if ((status == OK) && (DRM == xconn_ext_info.INFO.abrvod_param.flags))
        {
            (*drm_protected) = TRUE;
        }
        else
        {
            (*drm_protected) = FALSE;
        }
    }
}

/* ULive01939462 */
/*******************************************************************************
 *
 *  Function Name : VGSS_IsServiceVODOTT
 *  Description   : checks for ott service
 *
 *  Parameters    : pcc: pointer to the xconnection structure.
 *                  p_ott_vod - out param TRUE if ott.
 *  Changes       :
 *  Returns       :  void
 *
 ******************************************************************************/
static void VGSS_IsServiceVODOTT(CORE_CONNECTION* pcc, BOOLEAN *p_ott_vod)
{
    XCONN_EXT_INFO_TYPE xcon_info_type = RECORD_EXT_INFO;

    *p_ott_vod = FALSE;

    xcon_info_type = VGSS_GetExtendedXconnType(pcc->conn_type);

    if(xcon_info_type == ABR_VOD_CONFIG_INFO)
    {
        *p_ott_vod = TRUE;
    }
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_IsServiceVODOTT",
                    "*p_ott_vod = %s", ((*p_ott_vod) ? "TRUE":"FALSE")));
}


/*******************************************************************************
 *
 *  Function Name : VGSS_GetAbrVodPlayPosition
 *  Description   :
 *
 *  Parameters    :pcc, playback_position
 *  Changes       :
 *  Returns       : none
 ******************************************************************************/
STATUS VGSS_GetAbrVodPlayPosition(CORE_CONNECTION *pcc, LONG *playback_position)
{
    XCONN_EXT_INFO_TYPE xcon_info_type;
    XCONN_EXT_INFO xconn_ext_info;
    STATUS status = NOT_OK;

    memset((void*)&xconn_ext_info, 0, sizeof(xconn_ext_info));

    /*For Abr VOD xocnn type would be network file playback*/
    if((pcc != NULL) && (pcc->conn_type == XCONNTYPE_NETWORK_FILE_PLAYBACK))
    {
        xcon_info_type = VGSS_GetExtendedXconnType(pcc->conn_type);
        status = X48_GetXconnExtendedInfo(pcc->xconnection, xcon_info_type, &xconn_ext_info);
        if(status == OK)
        {
            *playback_position = xconn_ext_info.INFO.abrvod_param.initial_playback_position;

            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetAbrVodPlayPosition", "playback_position=%d",
                                                xconn_ext_info.INFO.abrvod_param.initial_playback_position));
        }
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetAbrVodPlayPosition", "status =%d", status));
    return status;
}


/*******************************************************************************
 *
 *  Function Name : VGSS_IsServiceDrmProtected
 *  Description   : checks if drmProtected flag for a service is set or not
 *
 *  Parameters    : pcc: pointer to the xconnection structure.
 *                  drm_protected - out param, TRUE if servce protected or not.
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void VGSS_IsLinerServiceDrmProtected(CORE_CONNECTION* pcc, BOOLEAN *drm_protected)
{
    SERVICE_REF service_ref = {0};
#ifdef IP_CMDC_SI_CLIENT
    SERV_INFO serv_info = {0};
#endif /* IP_CMDC_SI_CLIENT */

    (*drm_protected) = FALSE;

#ifdef IP_CMDC_SI_CLIENT
    XCGetServiceRefFromXLocator (&pcc->src_cfg, &service_ref);

    /* ULive01939462 */
    if(OK == Cal_GetServiceInfo(&service_ref, &serv_info))
    {
        if(0 != serv_info.free_ca_mode)
        {
            (*drm_protected) = TRUE;
        }
    }
#endif
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_IsLinerServiceDrmProtected",
                    "Service <%d, %d, %d> drm_protected=%s",
                    service_ref.original_network_id,
                    service_ref.transport_stream_id,
                    service_ref.service_id,
                    (*drm_protected ? "TRUE":"FALSE")));

}

/*******************************************************************************
 *
 *  Function Name : VGSS_CheckLinearServiceIsOTT
 *  Description   : checks if drmProtected flag for a service is set or not
 *
 *  Parameters    : pcc: pointer to the xconnection structure.
 *                  p_ott_service - out param, TRUE if servce id OTT.
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void VGSS_CheckLinearServiceIsOTT(CORE_CONNECTION* pcc,
                                                    BOOLEAN *p_ott_service)
{
    SERVICE_REF service_ref = {0};
#ifdef IP_CMDC_SI_CLIENT
    SERV_INFO serv_info = {0};
#endif /* IP_CMDC_SI_CLIENT */

    *p_ott_service = FALSE;

#ifdef IP_CMDC_SI_CLIENT
    XCGetServiceRefFromXLocator (&pcc->src_cfg, &service_ref);

    /* ULive01939462 */
    if(OK == Cal_GetServiceInfo(&service_ref, &serv_info))
    {
        if (OK == Cal_CheckServiceDeliveryTypeForABR(&service_ref))
        {
            *p_ott_service = TRUE;

            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_CheckLinearServiceIsOTT",
                "Service is of type ABR (OTT)"));
        }
    }
#endif

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_CheckLinearServiceIsOTT",
                    "Service <%d, %d, %d> p_ott_service = %s",
                    service_ref.original_network_id,
                    service_ref.transport_stream_id,
                    service_ref.service_id,
                    ((*p_ott_service) ? "TRUE":"FALSE")));

}
#endif /* ENABLE_DRM_ABR */

/*******************************************************************************
 *
 *  Function Name : VGSS_IsDrmLicenseRequested
 *  Description   : Checks if DRM license is requested
 *
 *  Parameters    :  xconnection
 *  Changes       :  none
 *  Returns       : BOOLEAN
 ******************************************************************************/
BOOLEAN VGSS_IsDrmLicenseRequested(XCONNECTION xconnection)
{
    BOOLEAN license_requested = FALSE;
    DRM_LICENSE_IDENTIFIER_INFO *drm_license_info = NULL;
    CORE_CONNECTION* pcc = NULL;
    STATUS status = NOT_OK;

    status = XCGetCoreConnection((XCONNECTION)xconnection, &pcc);

    if((status == OK) && (pcc != NULL))
    {
        if(VGSS_IsServiceDrmProtected(pcc) == TRUE)
        {
            drm_license_info = VGSS_DRMInfo_GetObjectByXconnection(xconnection);
            if(drm_license_info != NULL)
            {
                if (drm_license_info->drm_license_status == DRM_LICENSE_STATUS_REQUESTED)
                {
                    license_requested = TRUE;
                }
            }
            else
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_IsDrmLicenseRequested",
                    "drm_license_info doesnot exist"));
            }
        }
        else
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_IsDrmLicenseRequested",
                "service is not drm protected"));
        }
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_IsDrmLicenseRequested",
            "XCGetCoreConnection failed for xconn %d, returns %d", xconnection, status));
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_IsDrmLicenseRequested",
        "license_requested=%s", license_requested? "TRUE": "FALSE"));

    return license_requested;
}

/*******************************************************************************
 *
 *  Function Name : VGSS_IsDrmLicenseAcquired
 *  Description   : Checks if DRM license is acquired
 *
 *  Parameters    :  xconnection
 *  Changes       :  none
 *  Returns       : BOOLEAN
 ******************************************************************************/
BOOLEAN VGSS_IsDrmLicenseAcquired(XCONNECTION xconnection)
{
    BOOLEAN license_acq = FALSE;
    DRM_LICENSE_IDENTIFIER_INFO *drm_license_info = NULL;
    CORE_CONNECTION* pcc = NULL;
    STATUS status = NOT_OK;

    status = XCGetCoreConnection((XCONNECTION)xconnection, &pcc);

    if((status == OK) && (pcc != NULL))
    {
        drm_license_info = VGSS_DRMInfo_GetObjectByXconnection(xconnection);
        if(drm_license_info != NULL)
        {
            if ((drm_license_info->drm_license_status == DRM_LICENSE_STATUS_ACQUIRED) ||
                (drm_license_info->drm_license_status == DRM_LICENSE_STATUS_CONFIGURED))
            {
                license_acq = TRUE;
            }
        }
        else
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_IsDrmLicenseAcquired",
                "drm_license_info doesnot exist"));
        }
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_IsDrmLicenseAcquired",
            "XCGetCoreConnection failed for xconn %d, returns %d", xconnection, status));
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_IsDrmLicenseAcquired",
        "license_acq=%s", license_acq? "TRUE": "FALSE"));

    return license_acq;
}

/*******************************************************************************
 *
 *  Function Name : CORE_DRMLicenseAcquired
 *  Description   : Set the License ID string with SHIM.
 *
 *  Parameters    : xconnection id
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
void CORE_DRMLicenseAcquired(ULONG xconnection, void * license_identifier_tag)
{
    SVM_PL_DRM_LICENSE_INFO drm_license_info = {0};

    drm_license_info.xconnection = xconnection;
    drm_license_info.license_identifier_tag = license_identifier_tag;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_DRMLicenseAcquired",
                "xconnection=%d tag=%p", xconnection, license_identifier_tag));

    MGW_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MGWMSLS START 19", "CORE_DRMLicenseAcquired called xconnection %d", xconnection));

    (void)OSQEasyPost(&drm_license_info,
                                sizeof(SVM_PL_DRM_LICENSE_INFO),
                                SVM_EV_QUEUE,
                                SVM_TASK,
                                SVM_TASK,
                                SVM_EV_DRM_LICENSE_ACQUIRED);
}

/*******************************************************************************
 *
 *  Function Name : CORE_NotifyDRMLicenseStatus
 *  Description   : Notifies the DRM error in an xconnection.
 *
 *  Parameters    : xconnection, drm_license_status
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
void CORE_NotifyDRMLicenseStatus(ULONG xconnection, ULONG drm_license_status)
{
#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO)

    SVM_PL_DRM_LICENSE_STATUS   pl_drm_license_status = {0};

    pl_drm_license_status.xconnection = (XCONNECTION) xconnection;
    pl_drm_license_status.drm_license_status    = drm_license_status;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_NotifyDRMLicenseStatus",
                "xconnection=%d drm_license_status=%d", xconnection,drm_license_status));

    (void)OSQEasyPost(&pl_drm_license_status,
                        sizeof(SVM_PL_DRM_LICENSE_STATUS),
                        SVM_EV_QUEUE,
                        CASM_TASK,
                        SVM_TASK,
                        SVM_EV_DRM_LICENSE_STATUS);
#endif
}



/*******************************************************************************
 *
 *  Function Name : CORE_NotifyVGSessionStatus
 *  Description   : Notifies the DRM error in an xconnection.
 *
 *  Parameters    : xconnection, drm_license_status
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
void CORE_NotifyVGSessionStatus(ULONG xconnection, ULONG vg_session_open_status)
{
    SVM_PL_VG_SESSION_OPEN_STATUS   pl_vg_session_open_status = {0};

    pl_vg_session_open_status.xconnection = (XCONNECTION) xconnection;
    pl_vg_session_open_status.vg_session_open_status    = vg_session_open_status;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_NotifyVGSessionStatus",
                "xconnection=%d vg_session_open_status=%d", xconnection,vg_session_open_status));

    (void)OSQEasyPost(&pl_vg_session_open_status,
                        sizeof(SVM_PL_VG_SESSION_OPEN_STATUS),
                        SVM_EV_QUEUE,
                        CASM_TASK,
                        SVM_TASK,
                        SVM_EV_VG_SESSION_OPEN_STATUS);
}



#ifdef ENABLE_NEW_FINGER_PRINT_HANDLING
#if defined(ENABLE_MEDIA_GATEWAY) || defined(ENABLE_PVR_WITH_DRM)

/*******************************************************************************
 *
 *  Function Name : CORE_OvertFingerPrintData
 *  Description   : Overt Finger notification from CASM.
 *
 *  Parameters    : xconnection, ofp_info
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
void CORE_OvertFingerPrintData(ULONG xconnection, OVERT_FINGER_PRINT_INFO* ofp_info)
{
    SVM_PL_OFP pl_ofp = {0};

    pl_ofp.xconnection = (XCONNECTION) xconnection;
    pl_ofp.ofp_info    = *ofp_info;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_OvertFingerPrintData",
                "xconnection=%d", xconnection));

    (void)OSQEasyPost(&pl_ofp,
                        sizeof(SVM_PL_OFP),
                        SVM_EV_QUEUE,
                        CASM_TASK,
                        SVM_TASK,
                        SVM_EV_OFP_FROM_CASM);
}

/*******************************************************************************
 *
 *  Function Name : Action_OFPFromCasm
 *  Description   : Call from SVM Context with OFP info got from CASM.
 *
 *  Parameters    : payload
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
STATUS Action_OFPFromCasm(void *payload)
{
    SVM_PL_OFP *pl_ofp = (SVM_PL_OFP *)payload;
    CORE_CONNECTION* pcc = NULL;
    STATUS status = NOT_OK;
    XCONN_EXT_INFO finger_print_info = {{ 0 }};

    status = XCGetCoreConnection((XCONNECTION)pl_ofp->xconnection, &pcc);

    if((status == OK) && (pcc != NULL))
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Action_OFPFromCasm",
                    "xconnection=%d conn_type %d xconn_state %d pl_ofp->ofp_info.ofp_active %d",
                    pl_ofp->xconnection,
                    pcc->conn_type,
                    pcc->state,
                    pl_ofp->ofp_info.ofp_active));

        /* no need to check whether it is DRM recording, it is already checked in CASM */
        if(pcc->conn_type == XCONNTYPE_SCHEDULED_RECORD)
        {
            finger_print_info.INFO.fingerprint_info.ofp_active = pl_ofp->ofp_info.ofp_active;

            /* do memcpy only if it is actvie else let it go with all 0 */
            if(pl_ofp->ofp_info.ofp_active == XTRUE)
            {
                memcpy(
                    &finger_print_info.INFO.fingerprint_info.text,
                    &pl_ofp->ofp_info.text,
                    MAX_OFP_TEXT_LENGTH);

                finger_print_info.INFO.fingerprint_info.text_length= pl_ofp->ofp_info.text_length;

                memcpy(
                    &finger_print_info.INFO.fingerprint_info.region_data,
                    &pl_ofp->ofp_info.region_data,
                    OFP_REGION_DATA_LENGTH);
            }
            status = X48_SetXconnExtendedInfo(
                                    pl_ofp->xconnection,
                                    FINGER_PRINT_INFO,
                                    &finger_print_info );

        }
        else
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Action_OFPFromCasm",
                        "Not handled xconnection=%d xconn_type %d xconn_state %d",
                        pl_ofp->xconnection,
                        pcc->conn_type,
                        pcc->state));
        }
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Action_OFPFromCasm",
                    "XCGetCoreConnection failed xconnection=%d status %d pcc 0x%X",
                    pl_ofp->xconnection,
                    status,
                    pcc));
    }
    return OK;
}
#endif /*defined(ENABLE_MEDIA_GATEWAY) || defined(ENABLE_PVR_WITH_DRM)*/
#endif /*ENABLE_NEW_FINGER_PRINT_HANDLING*/

#ifdef ENABLE_MW_PARENTAL_HANDLING
/*******************************************************************************
 *
 *  Function Name : CORE_SetParentalRating
 *  Description   : parental rating notification from CASM or EIT PF
 *
 *  Parameters    : payload
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
STATUS CORE_SetParentalRating(ULONG xconnection, UBYTE p_rating)
{
    STATUS status = ERROR;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_SetParentalRating",
        "xconnection=%d p_rating=%d", xconnection, p_rating));

    status = SetParentalRating(xconnection, p_rating, NULL);
      /*We set the parental rating as and when we get parental rating.
      So parental rating time need not be sent */

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_SetParentalRating",
                " status %d ", status));
    return status;
}

/*******************************************************************************
 *  Function Name : SetParentalRating
 *  Description   : post Parenatal rating to Application or Store in MDI
 *
 *  Parameters    : payload
 *  Changes       :
 *  Returns       : none
 ******************************************************************************/
STATUS SetParentalRating(ULONG xconnection, UBYTE p_rating, XLONG *p_rating_time)
{
    CORE_CONNECTION* pcc = NULL;
    STATUS status = NOT_OK;
    PL_MW_PARENTAL_RATING_INFO pl_mw_parental = {0};
    XCONN_EXT_INFO xconn_ext_info = {{ 0 }};
    char parental_rating[256];
    status = XCGetCoreConnection((XCONNECTION)xconnection, &pcc);
    if((status == OK) && (pcc != NULL))
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetParentalRating",
                    "xconnection=%d conn_type %d xconn_state %d pl_parental->parental_rating %d",
                    xconnection,
                    pcc->conn_type,
                    pcc->state,
                    p_rating));
        if ((pcc->conn_type == XCONNTYPE_PLAYBACK) || (pcc->conn_type == XCONNTYPE_LIVE_VIEWING))
       {
            pl_mw_parental.parental_rating = p_rating;
            pl_mw_parental.xconnection = xconnection;
            /* post message to Application only in case of Live and playback */
            status = OSQEasyPost(&pl_mw_parental, sizeof(pl_mw_parental),
                                APP_EV_QUEUE,
                                OSGetTaskID(),
                                APP_TASK,
                                EV_CA_MW_PARENTAL_RATING);

            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetParentalRating",
            "xconn = %d p_rating %d status %d xconn_type %d",
             xconnection,
             p_rating,
             status,
             pcc->conn_type));
       }
#ifdef ENABLE_PVR_WITH_DRM 
       /* no need to check whether it is DRM recording, it is already checked in CASM */
       /* We check for pcc state because PMT update happens even in the process of destroying the xcon*/
       else if(pcc->conn_type == XCONNTYPE_SCHEDULED_RECORD)
       {
           xconn_ext_info.INFO.parental_rating_info.parental_rating = p_rating;
           xconn_ext_info.INFO.parental_rating_info.p_rating_time = 0;
            /*During record, Parental Rating time need not be mentioned. During record start, PR data is added
            along with the first packet. And if PR data comes in the middle of the record, it gets added along
            with the recording packet */
           status = X48_SetXconnExtendedInfo(xconnection,
                                              PARENTAL_RATING_INFO,
                                              &xconn_ext_info );
       }
#endif
       else if (pcc->conn_type == XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK)
       {

            sprintf(parental_rating,"parental_rating=%d,time=%ld;",p_rating,*p_rating_time);

            HDISHIM_SendAppInfo(xconnection,parental_rating,FALSE);
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetParentalRating",
            "parental_rating = %d, p_rating_time = %ld", p_rating, *p_rating_time));
       }
#ifdef ENABLE_MEDIA_GATEWAY
       else if (pcc->conn_type == XCONNTYPE_PLAY_TO_VERTICAL_DEVICE || pcc->conn_type == XCONNTYPE_LIVE_TO_VERTICAL_DEVICE)
       {
            pl_mw_parental.parental_rating = p_rating;
            pl_mw_parental.xconnection = xconnection;
            status = SendParentalRatingToClientVerticalDevice(xconnection, pl_mw_parental);
       }
#endif
       else
       {
           XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetParentalRating",
                       "Ignored  xconnection=%d xconn_type %d xconn_state %d",
                       xconnection,
                       pcc->conn_type,
                       pcc->state));
       }
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetParentalRating",
                    "XCGetCoreConnection failed xconnection=%d status %d pcc 0x%X",
                    xconnection,
                    status,
                    pcc));
    }
    return status;
}
#endif /* ENABLE_MW_PARENTAL_HANDLING */

#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO)
/*******************************************************************************
 *
 *  Function Name : VGSSConvertDRMLicenseStatusToXconnRunError
 *  Description   : Converts the DRM Lincense Error to correspoing x48 run error
 *                  code.
 *
 *  Parameters    : drm_license_status, error_reason
 *  Changes       : error_reason
 *  Returns       : none
 *
 ******************************************************************************/
void VGSSConvertDRMLicenseStatusToXconnRunError(ULONG drm_license_status, XCONN_RUN_RESULT *error_reason)
{
    ULONG   min_status = CADRM_LICENSE_STATUS_FLAGS_FLAGS_LOCALIZ_NOT_ALLOWED;
    ULONG   max_status = CADRM_LICENSE_STATUS_FLAGS_TEMPLATE_NOT_AVAILABLE;
    ULONG i;

    /* drm_license_status is a mask of errors. Map only the first error. */
    for (i = min_status; ((i > 0) && (i <= max_status)); i <<= 1)
    {
        if (drm_license_status & i)
        {
            switch (drm_license_status & i)
            {
                case CADRM_LICENSE_STATUS_FLAGS_FLAGS_LOCALIZ_NOT_ALLOWED:
                    *error_reason = XCONN_RUN_RESULT_ERROR_DRM_LICENSE_LOCALISATION_NOT_ALLOWED;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_CONTENT_NOT_ENTITLED:
                    *error_reason = XCONN_RUN_RESULT_ERROR_DRM_NOT_ENTITLED;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_ENTITLEMENT_EXPIRED:
                    *error_reason = XCONN_RUN_RESULT_ERROR_DRM_ENTITLEMENT_EXPIRED;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_ONLINE_REQUIRED:
                    *error_reason = XCONN_RUN_RESULT_ERROR_DRM_IDENTITY_RENEWAL_FAILED;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_COM_ERROR:
                    *error_reason = XCONN_RUN_RESULT_ERROR_DRM_LICENSE_LOCALISATION_NOT_ALLOWED;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_SERVER_ERROR:
                    *error_reason = XCONN_RUN_RESULT_ERROR_DRM_SERVER_COMMUNICATION_TIMEDOUT;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_CA_ERROR:
                    *error_reason = XCONN_RUN_RESULT_ERROR_CA_DESCRAMBLING_NOT_ALLOWED;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_PLAYBACK_NOT_ALLOWED:
                    *error_reason = XCONN_RUN_RESULT_ERROR_DRM_PLAYBACK_NOT_ALLOWED;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_DOMAIN_ERROR:
                    *error_reason = XCONN_RUN_RESULT_ERROR_DRM_DOMAIN_RESTRICTED;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_INVALID_ENCRYPTION_SCHEME:
                    *error_reason = XCONN_RUN_RESULT_ERROR_DRM_LICENSE_INVALID_ENCRYPTION_SCHEME;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_MISSING_SUBLICENSE:
                    *error_reason = XCONN_RUN_RESULT_ERROR_DRM_SUBLICENSE_MISSING;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_INVALID_TEMPLATE:
                    *error_reason = XCONN_RUN_RESULT_ERROR_DRM_LICENSE_TEMPLATE_ERROR;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_ACCESS_DENIAL:
                    *error_reason = XCONN_RUN_RESULT_ERROR_DRM_ACCESS_DENIED;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_CDN_ERROR:
                    *error_reason = XCONN_RUN_RESULT_ERROR_DRM_SERVER_COMMUNICATION_FAILED;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_CONCURRENCY_ALERT:
                    *error_reason = XCONN_RUN_RESULT_ERROR_DRM_CONCURRENCY_ERROR;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_TEMPLATE_NOT_AVAILABLE:
                    *error_reason = XCONN_RUN_RESULT_ERROR_DRM_LICENSE_TEMPLATE_MISSING;
                    break;
            }

            /* Found an error. Exit */

            break;
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : VGSSConvertDRMLicenseStatusToXconnConnectError
 *  Description   : Converts the DRM Lincense Error to correspoing x48 connect
 *                  error code.
 *
 *  Parameters    : drm_license_status, error_reason
 *  Changes       : error_reason
 *  Returns       : none
 *
 ******************************************************************************/
void VGSSConvertDRMLicenseStatusToXconnConnectError(ULONG drm_license_status, XCONN_CONNECT_RESULT *error_reason)
{
    ULONG   min_status = CADRM_LICENSE_STATUS_FLAGS_FLAGS_LOCALIZ_NOT_ALLOWED;
    ULONG   max_status = CADRM_LICENSE_STATUS_FLAGS_TEMPLATE_NOT_AVAILABLE;
    ULONG i;

    /* drm_license_status is a mask of errors. Map only the first error. */
    for (i = min_status; ((i > 0) && (i <= max_status)); i <<= 1)
    {
        if (drm_license_status & i)
        {
            switch (drm_license_status & i)
            {
                case CADRM_LICENSE_STATUS_FLAGS_FLAGS_LOCALIZ_NOT_ALLOWED:
                    *error_reason = XCONN_CONNECT_RESULT_ERROR_DRM_LICENSE_LOCALISATION_NOT_ALLOWED;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_CONTENT_NOT_ENTITLED:
                    *error_reason = XCONN_CONNECT_RESULT_ERROR_DRM_NOT_ENTITLED;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_ENTITLEMENT_EXPIRED:
                    *error_reason = XCONN_CONNECT_RESULT_ERROR_DRM_ENTITLEMENT_EXPIRED;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_ONLINE_REQUIRED:
                    *error_reason = XCONN_CONNECT_RESULT_ERROR_DRM_IDENTITY_RENEWAL_FAILED;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_COM_ERROR:
                    *error_reason = XCONN_CONNECT_RESULT_ERROR_DRM_SERVER_COMMUNICATION_FAILED;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_SERVER_ERROR:
                    *error_reason = XCONN_CONNECT_RESULT_ERROR_DRM_SERVER_COMMUNICATION_TIMEDOUT;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_CA_ERROR:
                    *error_reason = XCONN_CONNECT_RESULT_ERROR_CA_DESCRAMBLING_NOT_ALLOWED;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_PLAYBACK_NOT_ALLOWED:
                    *error_reason = XCONN_CONNECT_RESULT_ERROR_DRM_PLAYBACK_NOT_ALLOWED;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_DOMAIN_ERROR:
                    *error_reason = XCONN_CONNECT_RESULT_ERROR_DRM_DOMAIN_RESTRICTED;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_INVALID_ENCRYPTION_SCHEME:
                    *error_reason = XCONN_CONNECT_RESULT_ERROR_DRM_LICENSE_INVALID_ENCRYPTION_SCHEME;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_MISSING_SUBLICENSE:
                    *error_reason = XCONN_CONNECT_RESULT_ERROR_DRM_SUBLICENSE_MISSING;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_INVALID_TEMPLATE:
                    *error_reason = XCONN_CONNECT_RESULT_ERROR_DRM_LICENSE_TEMPLATE_ERROR;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_ACCESS_DENIAL:
                    *error_reason = XCONN_CONNECT_RESULT_ERROR_DRM_ACCESS_DENIED;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_CDN_ERROR:
                    *error_reason = XCONN_CONNECT_RESULT_ERROR_DRM_SERVER_COMMUNICATION_FAILED;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_CONCURRENCY_ALERT:
                    *error_reason = XCONN_CONNECT_RESULT_ERROR_DRM_CONCURRENCY_ERROR;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_TEMPLATE_NOT_AVAILABLE:
                    *error_reason = XCONN_CONNECT_RESULT_ERROR_DRM_LICENSE_TEMPLATE_MISSING;
                    break;
            }
            /* Found an error. Exit */
            break;
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : ActionDRMLicenseStatus
 *  Description   : Handles Drm license error Status
 *
 *  Parameters    : SVM_PL_DRM_LICENSE_STATUS *
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
STATUS ActionDRMLicenseStatus(void *payload)
{
    SVM_PL_DRM_LICENSE_STATUS   *pl_drm_license_status;
    CORE_CONNECTION *pcc;
    UBYTE client_index;
    XCONN_RUN_RESULT    run_result = XCONN_RUN_RESULT_OKAY;
    XCONN_CONNECT_RESULT    connect_result = XCONN_CONNECT_RESULT_OKAY;

    pl_drm_license_status = (SVM_PL_DRM_LICENSE_STATUS *)payload;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionDRMLicenseStatus",
                "xconnection=%d drm_license_status=%d",
                pl_drm_license_status->xconnection,
                pl_drm_license_status->drm_license_status));


    if (XCGetCoreConnection(pl_drm_license_status->xconnection, &pcc) == OK)
    {
        if (pcc->state > XC_ESTABLISHED)
        {
            VGSSConvertDRMLicenseStatusToXconnRunError(
                        pl_drm_license_status->drm_license_status,
                        &run_result);


            /* Notify the PSC that the xconnection is running */
            if (pcc->notify_client)
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionDRMLicenseStatus", "Notify running %d", pcc->xconnection));

#ifdef ENABLE_MHC_SUPPORT
                for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
                {
                    if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_running))
                    {
                        (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_running)(pcc->xconnection, run_result);
                    }
                 }
#else
                if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_running))
                {
                    (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_running)(pcc->xconnection, run_result);
                }
#endif
            }

        }
        else
        {
            VGSSConvertDRMLicenseStatusToXconnConnectError(
                        pl_drm_license_status->drm_license_status,
                        &connect_result);
            /* Notify to PSC that the xconnection has been established */
            if (pcc->notify_client)
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionDRMLicenseStatus", "Notify Connected %d", pcc->xconnection));
#ifdef ENABLE_MHC_SUPPORT
                for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
                {
                    if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected))
                    {
                        (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected)(pcc->xconnection, connect_result);
                    }
                }
#else
                if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_connected))
                {
                    (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_connected)(pcc->xconnection, connect_result);
                }
#endif
            }

        }

    }

    return OK;
}
#endif

/*******************************************************************************
 *
 *  Function Name : VGSSConvertDRMLicenseStatusToXconnStopWarn
 *  Description   : Converts the DRM Lincense Error to correspoing x48 stop
 *                  error code.
 *
 *  Parameters    : drm_license_status, error_reason
 *  Changes       : error_reason
 *  Returns       : none
 *
 ******************************************************************************/
void VGSSConvertDRMLicenseStatusToXconnStopWarn(ULONG drm_license_status, XCONN_STOP_RESULT *error_reason)
{
    ULONG   min_status = CADRM_LICENSE_STATUS_FLAGS_FLAGS_LOCALIZ_NOT_ALLOWED;
    ULONG   max_status = CADRM_LICENSE_STATUS_FLAGS_NO_DEVICE_ERROR;
    ULONG i;

    /* drm_license_status is a mask of errors. Map only the first error. */
    for (i = min_status; ((i > 0) && (i <= max_status)); i <<= 1)
    {
        if (drm_license_status & i)
        {
            switch (drm_license_status & i)
            {
                case CADRM_LICENSE_STATUS_FLAGS_FLAGS_LOCALIZ_NOT_ALLOWED:
                    *error_reason = XCONN_STOP_RESULT_WARN_DRM_LICENSE_LOCALISATION_NOT_ALLOWED;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_CONTENT_NOT_ENTITLED:
                    *error_reason = XCONN_STOP_RESULT_WARN_DRM_NOT_ENTITLED;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_ENTITLEMENT_EXPIRED:
                    *error_reason = XCONN_STOP_RESULT_WARN_DRM_ENTITLEMENT_EXPIRED;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_ONLINE_REQUIRED:
                    *error_reason = XCONN_STOP_RESULT_WARN_DRM_IDENTITY_RENEWAL_FAILED;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_COM_ERROR:
                    *error_reason = XCONN_STOP_RESULT_WARN_DRM_SERVER_COMMUNICATION_FAILED;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_SERVER_ERROR:
                    *error_reason = XCONN_STOP_RESULT_WARN_DRM_SERVER_COMMUNICATION_TIMEDOUT;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_CA_ERROR:
                    *error_reason = XCONN_STOP_RESULT_WARN_DRM_CA_DESCRAMBLING_NOT_ALLOWED;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_DOMAIN_ERROR:
                    *error_reason = XCONN_STOP_RESULT_WARN_DRM_DOMAIN_RESTRICTED;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_INVALID_ENCRYPTION_SCHEME:
                    *error_reason = XCONN_STOP_RESULT_WARN_DRM_LICENSE_INVALID_ENCRYPTION_SCHEME;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_MISSING_SUBLICENSE:
                    *error_reason = XCONN_STOP_RESULT_WARN_DRM_SUBLICENSE_MISSING;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_INVALID_TEMPLATE:
                    *error_reason = XCONN_STOP_RESULT_WARN_DRM_LICENSE_TEMPLATE_ERROR;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_ACCESS_DENIAL:
                    *error_reason = XCONN_STOP_RESULT_WARN_DRM_ACCESS_DENIED;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_CDN_ERROR:
                    *error_reason = XCONN_STOP_RESULT_WARN_DRM_SERVER_COMMUNICATION_FAILED;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_CONCURRENCY_ALERT:
                    *error_reason = XCONN_STOP_RESULT_WARN_DRM_CONCURRENCY_ERROR;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_TEMPLATE_NOT_AVAILABLE:
                    *error_reason = XCONN_STOP_RESULT_WARN_DRM_LICENSE_TEMPLATE_MISSING;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_SEC_DEVICE_ERROR:
                    *error_reason = XCONN_STOP_RESULT_WARN_DRM_SEC_DEVICE_ERROR;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_LAUNCH_SDLL_FAIL:
                    *error_reason = XCONN_STOP_RESULT_WARN_DRM_LAUNCH_SDLL_FAIL;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_MISSING_ACTIVATION_DATA:
                    *error_reason = XCONN_STOP_RESULT_WARN_DRM_MISSING_ACTIVATION_DATA;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_NO_DEVICE_ERROR:
                    *error_reason = XCONN_STOP_RESULT_WARN_DRM_NO_DEVICE_ERROR;
                    break;
            }
            /* Found an error. Exit */
            break;
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : VGSSConvertDRMLicenseStatusToXconnRunError
 *  Description   : Converts the DRM Lincense Error to correspoing x48 run error
 *                  code.
 *
 *  Parameters    : drm_license_status, error_reason
 *  Changes       : error_reason
 *  Returns       : none
 *
 ******************************************************************************/
void VGSSConvertDRMLicenseStatusToXconnRunWarn(ULONG drm_license_status, XCONN_RUN_RESULT *error_reason)
{
    ULONG   min_status = CADRM_LICENSE_STATUS_FLAGS_FLAGS_LOCALIZ_NOT_ALLOWED;
    ULONG   max_status = CADRM_LICENSE_STATUS_FLAGS_NO_DEVICE_ERROR;
    ULONG i;

    /* drm_license_status is a mask of errors. Map only the first error. */
    for (i = min_status; ((i > 0) && (i <= max_status)); i <<= 1)
    {
        if (drm_license_status & i)
        {
            switch (drm_license_status & i)
            {
                case CADRM_LICENSE_STATUS_FLAGS_FLAGS_LOCALIZ_NOT_ALLOWED:
                    *error_reason = XCONN_RUN_RESULT_WARN_DRM_LICENSE_LOCALISATION_NOT_ALLOWED;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_CONTENT_NOT_ENTITLED:
                    *error_reason = XCONN_RUN_RESULT_WARN_DRM_NOT_ENTITLED;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_ENTITLEMENT_EXPIRED:
                    *error_reason = XCONN_RUN_RESULT_WARN_DRM_ENTITLEMENT_EXPIRED;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_ONLINE_REQUIRED:
                    *error_reason = XCONN_RUN_RESULT_WARN_DRM_IDENTITY_RENEWAL_FAILED;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_COM_ERROR:
                    *error_reason = XCONN_RUN_RESULT_WARN_DRM_LICENSE_LOCALISATION_NOT_ALLOWED;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_SERVER_ERROR:
                    *error_reason = XCONN_RUN_RESULT_WARN_DRM_SERVER_COMMUNICATION_TIMEDOUT;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_CA_ERROR:
                    *error_reason = XCONN_RUN_RESULT_WARN_DRM_CA_DESCRAMBLING_NOT_ALLOWED;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_PLAYBACK_NOT_ALLOWED:
                    *error_reason = XCONN_RUN_RESULT_WARN_DRM_PLAYBACK_NOT_ALLOWED;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_DOMAIN_ERROR:
                    *error_reason = XCONN_RUN_RESULT_WARN_DRM_DOMAIN_RESTRICTED;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_INVALID_ENCRYPTION_SCHEME:
                    *error_reason = XCONN_RUN_RESULT_WARN_DRM_LICENSE_INVALID_ENCRYPTION_SCHEME;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_MISSING_SUBLICENSE:
                    *error_reason = XCONN_RUN_RESULT_WARN_DRM_SUBLICENSE_MISSING;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_INVALID_TEMPLATE:
                    *error_reason = XCONN_RUN_RESULT_WARN_DRM_LICENSE_TEMPLATE_ERROR;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_ACCESS_DENIAL:
                    *error_reason = XCONN_RUN_RESULT_WARN_DRM_ACCESS_DENIED;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_CDN_ERROR:
                    *error_reason = XCONN_RUN_RESULT_WARN_DRM_SERVER_COMMUNICATION_FAILED;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_CONCURRENCY_ALERT:
                    *error_reason = XCONN_RUN_RESULT_WARN_DRM_CONCURRENCY_ERROR;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_TEMPLATE_NOT_AVAILABLE:
                    *error_reason = XCONN_RUN_RESULT_WARN_DRM_LICENSE_TEMPLATE_MISSING;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_SEC_DEVICE_ERROR:
                    *error_reason = XCONN_RUN_RESULT_WARN_DRM_SEC_DEVICE_ERROR;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_LAUNCH_SDLL_FAIL:
                    *error_reason = XCONN_RUN_RESULT_WARN_DRM_LAUNCH_SDLL_FAIL;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_MISSING_ACTIVATION_DATA:
                    *error_reason = XCONN_RUN_RESULT_WARN_DRM_MISSING_ACTIVATION_DATA;
                    break;

                case CADRM_LICENSE_STATUS_FLAGS_NO_DEVICE_ERROR:
                    *error_reason = XCONN_RUN_RESULT_WARN_DRM_NO_DEVICE_ERROR;
                    break;
            }

            /* Found an error. Exit */
            break;
        }
    }
}
/*******************************************************************************
 *
 *  Function Name : VGSS_ConfigureDrmLicenseId
 *  Description   :  Configure the Drm license Identifier to shim
 *
 *  Parameters    : xconnection
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
STATUS VGSS_ConfigureDrmLicenseId(XCONNECTION xconnection)
{
    STATUS status = NOT_OK;
    DRM_LICENSE_IDENTIFIER_INFO *drm_license_info = NULL;

    drm_license_info = VGSS_DRMInfo_GetObjectByXconnection(xconnection);

    if(drm_license_info != NULL)
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_ConfigureDrmLicense",
                    "xconnection %u, drm_license_status =%d",
                    xconnection,
                    drm_license_info->drm_license_status));

        if(drm_license_info->drm_license_status == DRM_LICENSE_STATUS_ACQUIRED)
        {
            status = VGSS_SetLicenseId(xconnection, drm_license_info->drm_license_id_tag);
            if(status == OK)
            {
                drm_license_info->drm_license_status = DRM_LICENSE_STATUS_CONFIGURED;
            }
        }
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_ConfigureDrmLicenseId", "xconnection %u, status=%d",
                        xconnection,
                        status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : Action_VGSS_HandleVGSessionOpenStatus
 *  Description   : Process the drm license
 *
 *  Parameters    : void *
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
STATUS Action_VGSS_HandleVGSessionOpenStatus(void *payload)
{
    SVM_PL_VG_SESSION_OPEN_STATUS   *pl_vg_session_open_status;
    CORE_CONNECTION *pcc;
    UBYTE client_index;
    XCONN_RUN_RESULT        run_result = XCONN_RUN_RESULT_OKAY;
    XCONN_CONNECT_RESULT    connect_result = XCONN_CONNECT_RESULT_OKAY;

    pl_vg_session_open_status = (SVM_PL_DRM_LICENSE_STATUS *)payload;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Action_VGSS_HandleVGSessionOpenStatus",
                "xconnection=%d vg_session_open_statsu=%d",
                pl_vg_session_open_status->xconnection,
                pl_vg_session_open_status->vg_session_open_status));


    if (XCGetCoreConnection(pl_vg_session_open_status->xconnection, &pcc) == OK)
    {
        if(pl_vg_session_open_status->vg_session_open_status != VG_SESSION_OPEN_STATUS_SUCCESS)
        {
            if (pcc->state > XC_ESTABLISHED)
            {
                XCStopXconnection(pcc, XC_ESTABLISHED);
            }
                /* Notify to PSC that the xconnection has moved to error */
            if (pcc->notify_client)
            {
#ifdef ENABLE_MHC_SUPPORT
                for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
                {
                    if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected))
                    {
                        (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected)(pcc->xconnection, XCONN_CONNECT_RESULT_ERROR_FILE_FAILED);
                    }
                }
#else
                if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_connected))
                {
                    (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_connected)(pcc->xconnection, XCONN_CONNECT_RESULT_ERROR_FILE_FAILED);
                }
#endif
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Action_VGSS_HandleVGSessionOpenStatus", "Notify error file %d", pcc->xconnection));
            }
        }
#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
        else
        {
            /*Notify HNSM module on VG session open to process any pending Events*/
            SVMHNSM_NotifyVGSessionOpen(pl_vg_session_open_status->xconnection);
        }
#endif
    }

    return OK;
}


/*******************************************************************************
 *
 *  Function Name : Action_VGSS_DrmLicenseAcquired
 *  Description   : Process the drm license
 *
 *  Parameters    : void *
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
STATUS Action_VGSS_DrmLicenseAcquired(void *payload)
{
    STATUS status = NOT_OK;
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif
#ifdef ENABLE_DRM_ABR
    DRM_LICENSE_IDENTIFIER_INFO *drm_license_info = NULL;
#endif
    SVM_PL_DRM_LICENSE_INFO *pld = (SVM_PL_DRM_LICENSE_INFO *)payload;
    CORE_CONNECTION* pcc = NULL;
#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO) || defined(ENABLE_MEDIA_GATEWAY_CLIENT) || defined(ENABLE_MEDIA_GATEWAY) || defined(ENABLE_PVR_WITH_DRM)
    XCONNTYPE xconn_type = XCONNTYPE_TUNING_MONITORING;
#endif /* defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO) */

    XCONN_LEVEL1_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"Action_VGSS_DrmLicenseAcquired",
                                                "xconn=%d", pld->xconnection));
#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO) || defined(ENABLE_MEDIA_GATEWAY) || defined(ENABLE_PVR_WITH_DRM)|| defined(ENABLE_MEDIA_GATEWAY_CLIENT)
    XCGetXconnType(pld->xconnection, &xconn_type);

    if ((xconn_type == XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK) ||
        (xconn_type == XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE) ||
        (xconn_type == XCONNTYPE_TRANSFER_TO_NETWORK) ||
        (xconn_type == XCONNTYPE_LIVE_TO_VERTICAL_DEVICE) ||
        (xconn_type == XCONNTYPE_LIVE_TO_HORIZONTAL_DEVICE) ||
        (xconn_type == XCONNTYPE_PLAY_DRM_TO_NETWORK) ||
        (xconn_type ==XCONNTYPE_PLAY_TO_VERTICAL_DEVICE)||
        (xconn_type == XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE) ||
        (xconn_type == XCONNTYPE_SCHEDULED_RECORD) ||
        (xconn_type == XCONNTYPE_PLAYBACK)
       )
    {
        status = VGSS_StoreDRMLicenseID(pld->xconnection, pld->license_identifier_tag);

        if (OK == status)
        {
            status = XCGetCoreConnection(pld->xconnection, &pcc);
            if(status == OK)
            {
                if(xconn_type == XCONNTYPE_TRANSFER_TO_NETWORK)
                {
#ifdef ENABLE_SYNC_AND_GO
                    if (pcc->state == XC_WAITING_CA)
                    {
                        /* For Transfer Xconn we Run it once License is acquired */
                        status = ActionPseudoXconnCaRun(pld->xconnection);
                    }
#endif /* ENABLE_SYNC_AND_GO */
                }
                else if ((xconn_type == XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE)||
                         (xconn_type == XCONNTYPE_SCHEDULED_RECORD) ||
                         (xconn_type == XCONNTYPE_LIVE_TO_VERTICAL_DEVICE) ||
                         (xconn_type == XCONNTYPE_PLAY_TO_VERTICAL_DEVICE))
                {
                         /*
                          * Transode to Disk - if there is a license update after the
                          * xconn is running then we just update the License data in catalog,
                          * Live Streaming to vertical Device - If there is license update after the
                          * xconn is running then we need to send license update vertical device
                          */
                        if (pcc->state == XC_RUNNING)
                        {
                            status = VGSS_UpdateLicenseData(pld->xconnection);
                            if(status != OK)
                            {
#ifdef ENABLE_MHC_SUPPORT
                                for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
                                {
                                    if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_running))
                                    {
                                        (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_running)(pcc->xconnection, XCONN_RUN_RESULT_ERROR_FILE_FAILED);
                                    }
                                 }
#else
                                if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_running))
                                {
                                    (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_running)(pcc->xconnection, XCONN_RUN_RESULT_ERROR_FILE_FAILED);
                                }
#endif
                            }
                        }
                }
            }
        }
        else
        {
            CMIMemoryRelease(&pld->license_identifier_tag);
        }
    }
    else
#endif /* defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO) || defined(ENABLE_MEDIA_GATEWAY) || defined(ENABLE_PVR_WITH_DRM)|| defined(ENABLE_MEDIA_GATEWAY_CLIENT) */
    {
#ifdef ENABLE_DRM_ABR
        status = XCGetCoreConnection(pld->xconnection, &pcc);
        if(status == OK)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Action_VGSS_DrmLicenseAcquired", "xconn_state=%d", pcc->state));
            drm_license_info = VGSS_DRMInfo_GetObjectByXconnection(pld->xconnection);
            if(drm_license_info != NULL)
            {
                drm_license_info->drm_license_status = DRM_LICENSE_STATUS_ACQUIRED;

                /*Set the license ID to shim if xconn state is configured otherwise just cache the license and exit.
                Whenever xconn state is moved to "configured state" set license ID to shim*/

                if(pcc->state >= XC_CONFIGURED)
                {
                    status = VGSS_SetLicenseId(pld->xconnection, pld->license_identifier_tag);
                    if(status == OK)
                    {
                        drm_license_info->drm_license_status = DRM_LICENSE_STATUS_CONFIGURED;
                    }
                }
                else
                {
                    /*Cache the license ID tag*/
                    drm_license_info->drm_license_id_tag = pld->license_identifier_tag;
                }
            }
            else
            {
                CMIMemoryRelease(&pld->license_identifier_tag);
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Action_VGSS_DrmLicenseAcquired", "drm_license_info is NULL"));
            }
        }

        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Action_VGSS_DrmLicenseAcquired", "status=%d", status));
        return status;
#else
        CMIMemoryRelease(&pld->license_identifier_tag);
#endif /* ENABLE_DRM_ABR */
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VGSS_SetLicenseId
 *  Description   : Set the License ID string with SHIM.
 *
 *  Parameters    : xconnection id
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS VGSS_SetLicenseId(XCONNECTION xconnection, void* license_identifier_tag)
{
    STATUS status = NOT_OK;
#ifdef CDI
    UBYTE *license_identifier = NULL;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_SetLicenseId",
                                    "xconn=%d", xconnection));
    if(license_identifier_tag != NULL)
    {
        status = CMIMemoryLock(license_identifier_tag, (void **)&license_identifier);
        if((status == OK) && (license_identifier != NULL))
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_SetLicenseId",
                "Setting License ID to shim: ID=%s",  license_identifier));

            /* Set the DRM License ID received from VG DRM with SHIM  */
            status = HDISHIM_SetXconnParam(xconnection, PARAM_DRM_LICENSE_IDENTIFIER, license_identifier);
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_SetLicenseId","Shim returns status=%d", status));
            IPC_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IPCMSLS START 19", "Setting License Blob to SHIM, Xconnection %u, status is %d", xconnection, status));
            MGW_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MGWMSLS START 21", "Setting License Blob to SHIM, Xconnection %u, status is %d", xconnection, status));

            (void)CMIMemoryUnlock(license_identifier_tag);
        }
    }
#endif /* CDI */
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_SetLicenseId","Exit status=%d", status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : VGSS_CloseDrmSession
 *  Description   : This function destroys drm license identifier info and closes the session
 *
 *  Parameters    : pcc: pointer to the xconnection structure.
 *  Changes       :
 *  Returns       : none
 ******************************************************************************/
void VGSS_CloseDrmSession(CORE_CONNECTION *pcc)
{
    DRM_LICENSE_IDENTIFIER_INFO *drm_license_info = NULL;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_CloseDrmSession","Entry"));

    drm_license_info = VGSS_DRMInfo_GetObjectByXconnection(pcc->xconnection);
    if(drm_license_info != NULL)
    {
        if (NULL != drm_license_info->drm_license_id_tag)
        {
            (void)CMIMemoryRelease(&drm_license_info->drm_license_id_tag);
            drm_license_info->drm_license_id_tag = NULL;
        }

        VGSS_DRMInfo_RemoveObject(drm_license_info);
        VGSS_DRMInfo_ReturnObjectToPool(drm_license_info);
    }
    (void)CA_CloseSession((ULONG)pcc->xconnection);

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_CloseDrmSession","Exit"));
}

/*******************************************************************************
 *
 *  Function Name : VGSS_AllocateMemoryForAssetID
 *  Description   : Allocate CMI memory for Asset ID
 *
 *  Parameters    : XCONN_EXT_INFO *xconn_ext_info
 *  Changes       :
 *  Returns       : none
 ******************************************************************************/
MEMORY_TAG VGSS_AllocateMemoryForAssetID(PHYSICAL_CONTENT_ID *phy_content_id)
{
    MEMORY_TAG asset_id_memory_tag = NULL;

#ifdef ENABLE_DRM_ABR
    XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_AllocateMemoryForAssetID", "ENTRY"));

    if ( CMIMemoryRequest(&asset_id_memory_tag, NO_DISCARD, MAX_CA_ASSET_ID_LENGTH ) == OK )
    {
        if (CMIMemoryLock(asset_id_memory_tag, (void**)(&phy_content_id->physical_content_identifier ) ) == OK )
        {
            memset(phy_content_id->physical_content_identifier, 0, MAX_CA_ASSET_ID_LENGTH);
            phy_content_id->length = MAX_CA_ASSET_ID_LENGTH;
        }
        else
        {
            XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_AllocateMemoryForAssetID",
                                    "Asset ID CMI MEMORY Aloocation Failure!!!!!!!!!!!"));
            (void)CMIMemoryRelease(&asset_id_memory_tag);
            phy_content_id->physical_content_identifier = NULL;
            phy_content_id->length  = 0;
        }
    }
#endif /* ENABLE_DRM_ABR */
    return asset_id_memory_tag;
}

/*******************************************************************************
 *
 *  Function Name : VGSS_AllocateMemoryForHfecm
 *  Description   : Allocate CMI memory for HFECM
 *
 *  Parameters    : XCONN_EXT_INFO *xconn_ext_info
 *  Changes       :
 *  Returns       : none
 ******************************************************************************/
MEMORY_TAG VGSS_AllocateMemoryForHfecm(HFECM_TYPE *fecm_type,BOOLEAN is_abr_sm_enabled)
{
    MEMORY_TAG hfecm_memory_tag = NULL;

    USHORT memory_size =0;

#ifdef ENABLE_DRM_ABR
    XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_AllocateMemoryForHfecm", "ENTRY"));

    if(is_abr_sm_enabled == TRUE)
    {
        memory_size = MAX_DRM_TOKEN_SIZE;
    }
    else
    {
        memory_size = MAX_PURCHASE_BUNDLE_SIZE;
    }

    if ( CMIMemoryRequest(&hfecm_memory_tag, NO_DISCARD, memory_size ) == OK )
    {
        if (CMIMemoryLock(hfecm_memory_tag, (void**)(&fecm_type->data) ) == OK)
        {
            memset(fecm_type->data, 0, memory_size);
            fecm_type->length = memory_size;
        }
        else
        {
            XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_AllocateMemoryForHfecm",
                                    "HFECM CMI MEMORY Aloocation Failure!!!!!!!!!!!"));
            (void)CMIMemoryRelease(&hfecm_memory_tag);
            fecm_type->data   = NULL;
            fecm_type->length = 0;
        }
    }
#endif /* ENABLE_DRM_ABR */

    return hfecm_memory_tag;
}

#ifdef ENABLE_DRM_ABR

/*******************************************************************************
 *
 *  Function Name : VGSS_SetDrmSessionInfo
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : none
 ******************************************************************************/
void VGSS_SetDrmSessionInfo(DRM_SESSION_INFO *drm_session_info,
                            MEMORY_TAG asset_id_memory_tag,
                            USHORT asset_id_len,
                            MEMORY_TAG hfecm_memory_tag,
                            USHORT drm_token_len,
                            DRM_PROTECTION_TYPE drm_protection_type,
                            BOOLEAN is_abr_sm_enabled)
{

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_SetDrmSessionInfo",
            "FECM length = %d Asset ID Len=%d", drm_token_len, asset_id_len));

    if(drm_session_info != NULL)
    {
        drm_session_info->assetId_tag = asset_id_memory_tag;
        drm_session_info->assetId_len = asset_id_len;

        drm_session_info->drm_token_tag = hfecm_memory_tag;
        drm_session_info->drm_token_len = drm_token_len;
        drm_session_info->drm_protection_type = drm_protection_type;
        drm_session_info->is_abr_session_man_enabled = is_abr_sm_enabled;
    }
}

/*******************************************************************************
 *
 *  Function Name : VGSS_OpenDrmSession
 *  Description   : This functions initiates DRM aquisition flow by opening a session with
 *              VG Session library.
 *
 *  Parameters    : pcc: pointer to the xconnection structure.
 *                  drm_protected - says asset or service is DRM protected or not.
 *  Changes       :
 *  Returns       : none
 ******************************************************************************/
static STATUS VGSS_SetDRMABRLinearTVSessionParams(CORE_CONNECTION *pcc,
                                                    BOOLEAN drm_protected,
                                                    DRM_SESSION_INFO* drm_session_info)
{
    XCONN_EXT_INFO xconn_ext_info;
    XCONN_EXT_INFO_TYPE xcon_info_type = RECORD_EXT_INFO;
    MEMORY_TAG asset_id_memory_tag = NULL;
    MEMORY_TAG hfecm_memory_tag = NULL;
#ifdef IP_CMDC_SI_CLIENT
    SERVICE_REF service_ref = {0};
#endif /*IP_CMDC_SI_CLIENT*/
    STATUS status = NOT_OK;
    DRM_PROTECTION_TYPE drm_proctection_type = UNKOWN_DRM_PROTECTION;
    BOOLEAN is_abr_sm_enabled = FALSE;
#ifdef ENABLE_MS_SMOOTH_STREAMING
    /*Setting the custom Data - After Upm Integration Need to set based on the HHID  */
    UBYTE custom_data[128] = "0~0~NOR4265516~0";
    USHORT custom_data_size = 16;
#endif

    if (X_OK == X48_GetXconnExtendedInfo(pcc->xconnection, ABR_SM_INFO, &xconn_ext_info))
    {
        is_abr_sm_enabled = xconn_ext_info.INFO.abr_sm_enabled;
    }

    memset((void*)&xconn_ext_info, 0, sizeof(xconn_ext_info));
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_SetDRMABRLinearTVSessionParams", "ENTRY"));

    /* Check if it is  ABR VOD playback */
    if (GetXconnIdForAbrVod() == pcc->conn_id)
    {
        /* Allocate memory for asset id */
        asset_id_memory_tag = VGSS_AllocateMemoryForAssetID(&xconn_ext_info.INFO.abrvod_param.physical_content_id);

        /* Allocate memory for fecm */
        hfecm_memory_tag = VGSS_AllocateMemoryForHfecm(&xconn_ext_info.INFO.abrvod_param.fcem,is_abr_sm_enabled);

        /*Get xconn extended info*/
        xcon_info_type = VGSS_GetExtendedXconnType(pcc->conn_type);

        if((xcon_info_type == ABR_VOD_CONFIG_INFO) &&
           (xconn_ext_info.INFO.abrvod_param.fcem.data != NULL) &&
           (xconn_ext_info.INFO.abrvod_param.physical_content_id.physical_content_identifier != NULL))
        {
            status = X48_GetXconnExtendedInfo(pcc->xconnection, xcon_info_type, &xconn_ext_info);

            XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,
                "VGSS_SetDRMABRLinearTVSessionParams",
              "X48_GetXconnExtendedInfo stat = %d", status ));

            XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                  "VGSS_SetDRMABRLinearTVSessionParams",
                                  "ABR delivery Type  = %d xconn %d",
                                  xconn_ext_info.INFO.abrvod_param.delivery_type,
                                  pcc->xconnection));
            if (drm_protected)
            {
                switch(xconn_ext_info.INFO.abrvod_param.delivery_type)
                {
                    case API_MDM_CONTENT_DELIVERY_TYPE_NDSABR:
                    case API_MDM_CONTENT_DELIVERY_TYPE_HLSABR:
                        drm_proctection_type = VG_DRM_PROTECTION;
                    break;

                    case API_MDM_CONTENT_DELIVERY_TYPE_SMOOTHABR:
                        drm_proctection_type = PLAYREADY_DRM_PROTECTION;
                    break;

                    default:
                      XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_SetDRMABRLinearTVSessionParams", " UnSupported DRM Protection"));
                    break;
                }
            }
#ifdef ENABLE_MS_SMOOTH_STREAMING
            if(drm_proctection_type == PLAYREADY_DRM_PROTECTION )
            {
                /*Setting the custom Data - After Upm Integration Need to set based on the HHID
                                  Format of custom Data clientid=chipid~upm_profile_id~household_id~stb */
                status =  VGDRM_Support_SetCustomData(custom_data,custom_data_size);
            }
#endif
	   }
    }
#ifdef 	IP_CMDC_SI_CLIENT
    else
    {
        /* Allocate memory for asset id */
        asset_id_memory_tag = VGSS_AllocateMemoryForAssetID(&xconn_ext_info.INFO.abr_live_param.physical_content_id);

        if (is_abr_sm_enabled == FALSE) /* ABR session manager not used, legacy use-case */
        {
            /*For DRM Linear TV allocate*/
            if(xconn_ext_info.INFO.abr_live_param.physical_content_id.physical_content_identifier != NULL)
            {
                /* Extract the service refernce using the XLOCATOR info */
                XCGetServiceRefFromXLocator (&pcc->src_cfg, &service_ref);
                status = CAL_GetCMDCServiceIDFromServiceRef(&service_ref,
                            xconn_ext_info.INFO.abr_live_param.physical_content_id.physical_content_identifier,
                            (ULONG*)&xconn_ext_info.INFO.abr_live_param.physical_content_id.length);
            }
        }
        else
        {
            /* ABR session manager is enabled, source of the drm token and  asset ID is PRM server */
            /* Allocate memory for drm token */
            hfecm_memory_tag = VGSS_AllocateMemoryForHfecm(&xconn_ext_info.INFO.abr_live_param.fcem,is_abr_sm_enabled);
            if((xconn_ext_info.INFO.abr_live_param.fcem.data != NULL) &&
                (xconn_ext_info.INFO.abr_live_param.physical_content_id.physical_content_identifier != NULL))
            {
                /* Get drm token & asset Id */
                status = X48_GetXconnExtendedInfo(pcc->xconnection, ABR_LIVE_INFO, &xconn_ext_info);
                XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,
                                   "VGSS_SetDRMABRLinearTVSessionParams",
                                   "X48_GetXconnExtendedInfo stat = %d", status ));
            }
        }
    }
#endif	/* IP_CMDC_SI_CLIENT */

    if (OK == status)
    {
        /* Check if it is  ABR VOD playback */
        if (GetXconnIdForAbrVod() == pcc->conn_id)
        {
            VGSS_SetDrmSessionInfo(drm_session_info,
                                   asset_id_memory_tag,
                                   xconn_ext_info.INFO.abrvod_param.physical_content_id.length,
                                   hfecm_memory_tag,
                                   xconn_ext_info.INFO.abrvod_param.fcem.length,
                                   drm_proctection_type,
                                   is_abr_sm_enabled);

            VGSS_PrintDescriptorData(xconn_ext_info.INFO.abrvod_param.fcem.data,
                                     xconn_ext_info.INFO.abrvod_param.fcem.length);
            VGSS_PrintDescriptorData(xconn_ext_info.INFO.abrvod_param.physical_content_id.physical_content_identifier,
                                     xconn_ext_info.INFO.abrvod_param.physical_content_id.length);
        }
        else
        {
            /* Live session params */
            VGSS_SetDrmSessionInfo(drm_session_info,
                                   asset_id_memory_tag,
                                   xconn_ext_info.INFO.abr_live_param.physical_content_id.length,
                                   hfecm_memory_tag,
                                   xconn_ext_info.INFO.abr_live_param.fcem.length,
                                   drm_proctection_type,
                                   is_abr_sm_enabled);

            VGSS_PrintDescriptorData(xconn_ext_info.INFO.abr_live_param.fcem.data,
                                     xconn_ext_info.INFO.abr_live_param.fcem.length);
            VGSS_PrintDescriptorData(xconn_ext_info.INFO.abr_live_param.physical_content_id.physical_content_identifier,
                                     xconn_ext_info.INFO.abr_live_param.physical_content_id.length);
        }
    }

    /*Unlock the memory tags*/
    (void)CMIMemoryUnlock(asset_id_memory_tag);
    (void)CMIMemoryUnlock(hfecm_memory_tag);

    return status;
}
#endif

/*******************************************************************************
 *
 *  Function Name : VGSS_OpenDrmSession
 *  Description   : This functions initiates DRM aquisition flow by opening a session with
 *              VG Session library.
 *
 *  Parameters    : pcc: pointer to the xconnection structure.
 *                  drm_protected - says asset or service is DRM protected or not.
 *  Changes       :
 *  Returns       : none
 ******************************************************************************/
void VGSS_OpenDrmSession(CORE_CONNECTION *pcc, BOOLEAN drm_protected)
{
    STATUS status = OK;
    SESSION_INFO session_info;
    DRM_SESSION_INFO drm_session_info;
    DRM_LICENSE_IDENTIFIER_INFO *license_obj = NULL;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_OpenDrmSession", "ENTRY\n"));

    license_obj = VGSS_DRMInfo_GetLicenseObject(pcc->xconnection);

    if(license_obj != NULL)
    {
        memset((void*)&session_info, 0, sizeof(session_info));
        memset((void*)&drm_session_info, 0, sizeof(drm_session_info));

#ifdef ENABLE_DRM_ABR
        status = VGSS_SetDRMABRLinearTVSessionParams(pcc, drm_protected, &drm_session_info);
#endif
        if(status == OK)
        {
            /* build the parameters required for session creation */
            VGSS_BuildSessionInfo(pcc, &drm_session_info, &session_info, drm_protected);

            CA_OpenSession(&session_info);

            license_obj->drm_license_status = DRM_LICENSE_STATUS_REQUESTED;
        }
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_OpenDrmSession", " EXIT stat = %d\n", status));
}


/*******************************************************************************
 *
 *  Function Name : VGSS_DRMInfo_GetLicenseObject
 *  Description   :
 *
 *  Parameters    :  xconnection
 *  Changes       :
 *  Returns       : BOOLEAN
 ******************************************************************************/
static DRM_LICENSE_IDENTIFIER_INFO *VGSS_DRMInfo_GetLicenseObject(XCONNECTION xconnection)
{
    DRM_LICENSE_IDENTIFIER_INFO *drm_license_info = NULL;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_DRMInfo_GetLicenseObject","Entry"));

    drm_license_info = VGSS_DRMInfo_GetObjectByXconnection(xconnection);
    if(drm_license_info == NULL)
    {
        drm_license_info = VGSS_DRMInfo_GetFreeObjectFromPool();
        if(drm_license_info != NULL)
        {
            drm_license_info->xconnection = xconnection;
            drm_license_info->drm_license_status = DRM_LICENSE_STATUS_READY_TO_REQUEST;
            VGSS_DRMInfo_AddObjectToList(drm_license_info);
        }
    }
    return drm_license_info;
}

/*******************************************************************************
 *
 *  Function Name : VGSS_DRMInfo_InitializeObject
 *  Description      : Initialises drm info object with default values
 *
 *  Parameters     : drm_license_info
 *  Changes         : none
 *  Returns          : none
 *
 ******************************************************************************/
static void VGSS_DRMInfo_InitializeObject(DRM_LICENSE_IDENTIFIER_INFO *drm_license_info)
{
    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_DRMInfo_InitializeObject", "Entry"));

    drm_license_info->xconnection = INVALID_XCONNECTION;
    drm_license_info->drm_license_status = DRM_LICENSE_STATUS_INITIALISED;
    drm_license_info->drm_license_id_tag = NULL;
    drm_license_info->next = NULL;

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_DRMInfo_InitializeObject", "Exit"));
}

/*******************************************************************************
 *
 *  Function Name : VGSS_DRMInfo_FreeListPushObject
 *  Description      : Initializes ca session object fields and pushes the object onto the free list.
 *
 *  Parameters     : Free list object and current object pointer.
 *  Changes         : none
 *  Returns          : none
 *
 ******************************************************************************/
static void VGSS_DRMInfo_FreeListPushObject(FREE_LIST *self, void *linkable)
{
    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_DRMInfo_FreeListPushObject", "Entry"));

    VGSS_DRMInfo_FreeListPush(self, linkable);

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_DRMInfo_FreeListPushObject",
                "self->item_count=%d",self->item_count));
}

/*******************************************************************************
 *
 *  Function Name : VGSS_DRMInfo_FreeListPush
 *  Description   : Pushes current object onto a free list.
 *
 *  Parameters    : Free list object and current object pointer.
 *  Changes       : Current object next field and free list item count and top
 *                  fields.
 *  Returns       : Nothing.
 *
 ******************************************************************************/
static void VGSS_DRMInfo_FreeListPush(FREE_LIST *self, void *linkable)
{
  XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_DRMInfo_FreeListPush", "Entry"));

  ((LINKABLE *)linkable)->next = self->top;
  self->top = (LINKABLE *)linkable;
  self->item_count += 1;

  XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_DRMInfo_FreeListPush", "Exit"));
  return;
}

/*******************************************************************************
 *
 *  Function Name : VGSS_DRMInfo_FreeListPop
 *  Description   : Pops top object from a free list.
 *
 *  Parameters    : Free list object pointer.
 *  Changes       : Free lists top and item_count fields and the popped objects
 *                      fields.
 *  Returns       : Pointer to popped object.
 *
 ******************************************************************************/
static void * VGSS_DRMInfo_FreeListPop(FREE_LIST *self)
{
  LINKABLE *linkable;

  if ( self->item_count == 0 )
  {
    return (self->top);
  }
  else
  {
    linkable = self->top;
    self->top = linkable->next;
    linkable->next = NULL;
    self->item_count -= 1;

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_DRMInfo_FreeListPop",
            "self->item_count=%d",self->item_count));

    return (linkable);
  }
}

/*******************************************************************************
 *
 *  Function Name : VGSS_DRMInfo_GetFreeObjectFromPool
 *  Description      : Pop a free object from the free list and initialize with default values
 *
 *  Parameters     : session_object, session_handle, callback
 *  Changes         : none
 *  Returns          : VG_SESSION*
 *
 ******************************************************************************/
static DRM_LICENSE_IDENTIFIER_INFO* VGSS_DRMInfo_GetFreeObjectFromPool(void)
{
    DRM_LICENSE_IDENTIFIER_INFO *drm_license_info = NULL;

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_DRMInfo_GetFreeObjectFromPool", "Entry"));

    drm_license_info = (DRM_LICENSE_IDENTIFIER_INFO*)(*free_drm_license_info_object_pool.Pop)(&free_drm_license_info_object_pool);

    if(NULL != drm_license_info)
    {
        XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_DRMInfo_GetFreeObjectFromPool",
                "drm_license_info addr=0x%p", drm_license_info));

        /* Initialize the object with default values */
        VGSS_DRMInfo_InitializeObject(drm_license_info);
    }
    else
    {
        XCONN_LEVEL3_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGSS_DRMInfo_GetFreeObjectFromPool",
                "No free object available!!!"));
    }

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_DRMInfo_GetFreeObjectFromPool", "Exit"));
    return drm_license_info;
}

/*******************************************************************************
 *
 *  Function Name : VGSS_DRMInfo_ReturnObjectToPool
 *  Description      : Returns the CA object to pool(free list)
 *
 *  Parameters     : session object
 *  Changes         : none
 *  Returns          : STATUS
 *
 ******************************************************************************/
static void VGSS_DRMInfo_ReturnObjectToPool(DRM_LICENSE_IDENTIFIER_INFO *drm_license_info)
{
    /* Push the freed object to the stack */
    (*free_drm_license_info_object_pool.Push)(&free_drm_license_info_object_pool, drm_license_info);
}

/*******************************************************************************
 *
 *  Function Name : VGSS_DRMInfo_InitFreeObjects
 *  Description   : Initialises the free DRM session objects.
 *
 *  Parameters    : None.
 *  Changes       : The contents of the free_vg_session_objects free list.
 *  Returns       : Nothing.
 *
 ******************************************************************************/
void VGSS_DRMInfo_InitFreeObjects(void)
{
  DRM_LICENSE_IDENTIFIER_INFO *drm_license_info;
  UBYTE cnt;

  XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_DRMInfo_InitFreeObjects", "Entry"));

  for (cnt = 0; cnt < MAX_NUM_OF_DRM_INFO_OBJECTS; cnt++)
  {
    drm_license_info = VGSS_DRMInfo_CreateObject(cnt);

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_DRMInfo_InitFreeObjects",
        "vg_session addr=0x%p", drm_license_info));

    (*free_drm_license_info_object_pool.Push)(&free_drm_license_info_object_pool, drm_license_info);
  }

  XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_DRMInfo_InitFreeObjects", "Exit"));
}

/*******************************************************************************
 *
 *  Function Name : VGSS_DRMInfo_CreateObject
 *  Description      :
 *
 *  Parameters    : int offset
 *  Changes        :
 *  Returns         : DRM_LICENSE_IDENTIFIER_INFO *
 *
 ******************************************************************************/
static DRM_LICENSE_IDENTIFIER_INFO* VGSS_DRMInfo_CreateObject(UBYTE offset)
{
  DRM_LICENSE_IDENTIFIER_INFO *drm_license_info;

  XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_DRMInfo_CreateObject", "Entry"));

 drm_license_info = &f_drm_license_info[offset];

  VGSS_DRMInfo_InitializeObject(drm_license_info);

  XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_DRMInfo_CreateObject", "Exit"));

  return (drm_license_info);
}

/*******************************************************************************
 *
 *  Function Name : VGSS_DRMInfo_RemoveObject
 *  Description      : Removes session object from the session list
 *
 *  Parameters     : session_object, session_handle
 *  Changes         : none
 *  Returns          :
 *
 ******************************************************************************/
static void VGSS_DRMInfo_RemoveObject(DRM_LICENSE_IDENTIFIER_INFO *drm_license_object)
{
    DRM_LICENSE_IDENTIFIER_INFO *prev = NULL;
    DRM_LICENSE_IDENTIFIER_INFO *drm_license_info = NULL;

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "VGSS_DRMInfo_RemoveObject", "drm_license_object = %p", drm_license_object));

    drm_license_info = (DRM_LICENSE_IDENTIFIER_INFO*)f_base_drm_license_info;
    prev = drm_license_info;

    do
    {
        /* f_drm_license_info_object_pool is NULL, so break */
        if(NULL == drm_license_info)
        {
            break;
        }
        /* f_drm_license_info_object_pool is the one to remove */
        if(drm_license_object == drm_license_info)
        {
            f_base_drm_license_info = (DRM_LICENSE_IDENTIFIER_INFO*) drm_license_info->next;
            break;
        }
        /* Search further for the object with matching handle */
        drm_license_info = (DRM_LICENSE_IDENTIFIER_INFO*)drm_license_info->next;
        while(NULL != drm_license_info)
        {
            if(drm_license_object == drm_license_info)
            {
                /* Required object found, remove it from the list */
                prev->next = drm_license_info->next;
                break;
            }
            prev = drm_license_info;
            drm_license_info = (DRM_LICENSE_IDENTIFIER_INFO*)drm_license_info->next;
        }
    }while(0);

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_DRMInfo_RemoveObject", "Exit"));
    /*To remove*/
    VGSS_DRMInfo_DisplayObjects();

    return; /* returns NULL if object not found */
}

/*******************************************************************************
 *
 *  Function Name : VGSS_DRMInfo_AddObjectToList
 *  Description      : Adds new session object to the session list
 *
 *  Parameters     :  new_session_object
 *  Changes         : none
 *  Returns          : void
 *
 ******************************************************************************/
static void VGSS_DRMInfo_AddObjectToList(DRM_LICENSE_IDENTIFIER_INFO *new_drm_license_info)
{
    DRM_LICENSE_IDENTIFIER_INFO  *drm_license_info;

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_DRMInfo_AddObjectToList",
            "new_drm_license_info->xconnection = %d", new_drm_license_info->xconnection));

    /* Adding the new object as the first object */
    if (NULL == f_base_drm_license_info)
    {
        f_base_drm_license_info = new_drm_license_info;
    }
    /* Adding new object to the existing list */
    else
    {
        drm_license_info = f_base_drm_license_info;

        while(NULL != (drm_license_info->next))
        {
            drm_license_info = drm_license_info->next;
        }
        drm_license_info->next = new_drm_license_info;
    }
    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_DRMInfo_AddObjectToList",
            "New object added addr=%p", new_drm_license_info));

    /*To remove*/
    VGSS_DRMInfo_DisplayObjects();
}

/*******************************************************************************
 *
 *  Function Name : VGSS_DRMInfo_GetObjectByXconnection
 *  Description      : Fetches the ca session object for matching xconnection
 *
 *  Parameters     : [IN]xconnection - to identify the session
 *  Changes         : none
 *  Returns          : DRM_LICENSE_IDENTIFIER_INFO*
 *
 ******************************************************************************/
DRM_LICENSE_IDENTIFIER_INFO * VGSS_DRMInfo_GetObjectByXconnection(ULONG xconnection)
{
    DRM_LICENSE_IDENTIFIER_INFO *drm_license_info = NULL;
    STATUS status = NOT_OK;

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
              "VGSS_DRMInfo_GetObjectByXconnection", "xconnection=%d", xconnection));

    /* Search for the object with matching handle */
    drm_license_info = f_base_drm_license_info;

    while(NULL != drm_license_info)
    {
        if(xconnection == drm_license_info->xconnection)
        {
            status = OK;
            break;
        }
        drm_license_info = drm_license_info->next;
    }

    if(OK != status)
    {
        XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                  "VGSS_DRMInfo_GetObjectByXconnection",
                        "drm_license_info NOT found!!!"));

    }

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "VGSS_DRMInfo_GetObjectByXconnection", "Exit"));

    return drm_license_info;
}

/*******************************************************************************
 *
 *  Function Name : VGSS_DRMInfo_DisplayObjects
 *  Description      : displays the active object list
 *
 *  Parameters     : [IN none
 *  Changes         : none
 *  Returns          : DRM_LICENSE_IDENTIFIER_INFO*
 *
 ******************************************************************************/
static void VGSS_DRMInfo_DisplayObjects(void)
{
    DRM_LICENSE_IDENTIFIER_INFO *temp;

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_DRMInfo_DisplayObjects", "Entry"));
    temp = f_base_drm_license_info;
    while(NULL != temp)
    {
       XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_DRMInfo_DisplayObjects",
        "object addr=0x%p temp->xconnection=%d\n",temp, temp->xconnection));

        temp = (DRM_LICENSE_IDENTIFIER_INFO*)temp->next;
    }
    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_DRMInfo_DisplayObjects", "Exit"));
}

/*******************************************************************************
 *
 *  Function Name : VGSS_StoreDRMLicenseID
 *  Description   : Stores the DRM license ID for the given xconnection.
 *                  DRM License ID is stored only once even
 *                  if this function is called multiple times
 *  Parameters    : [IN] xconnection, license_identifier_tag
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS VGSS_StoreDRMLicenseID(XCONNECTION xconnection, void* license_identifier_tag)
{
    DRM_LICENSE_IDENTIFIER_INFO *drm_license_info = NULL;
    STATUS status = NOT_OK;

    XCONNTYPE xconn_type = XCONNTYPE_INVALID;

    drm_license_info = VGSS_DRMInfo_GetObjectByXconnection(xconnection);

    if(drm_license_info == NULL)
    {
        drm_license_info = VGSS_DRMInfo_GetFreeObjectFromPool();

        if(drm_license_info != NULL)
        {
            drm_license_info->xconnection = xconnection;
            drm_license_info->drm_license_status = DRM_LICENSE_STATUS_ACQUIRED;
            drm_license_info->drm_license_id_tag    = license_identifier_tag;
            VGSS_DRMInfo_AddObjectToList(drm_license_info);
            status = OK;
        }
    }
    else
    {
        XCONN_LEVEL3_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                          "VGSS_StoreDRMLicenseID",
                          "License identifier already present for xconn %d so ignore it",
                          xconnection));

        /*For Live streaming media gateway client, existende of DRM Info object doesnot mean the license is acquired;
         * instead DRM info object is used as a cache to store drm sublicense index and drm license blob; So donot ignore
         */
        (void)XCGetXconnType(xconnection, &xconn_type);

        switch(xconn_type)
        {

#if defined (ENABLE_MEDIA_GATEWAY_CLIENT) || defined (ENABLE_MEDIA_GATEWAY) || defined(ENABLE_PVR_WITH_DRM)
            case XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE:
                status = OK;
                if(drm_license_info->drm_license_status == DRM_LICENSE_STATUS_REQUESTED)
                {
                    drm_license_info->drm_license_status = DRM_LICENSE_STATUS_ACQUIRED;
                    drm_license_info->drm_license_id_tag    = license_identifier_tag;
                }
                else
                {
                    /* In case of License update free the license identifer */
                    CMIMemoryRelease(&license_identifier_tag);
                }
                break;

            case XCONNTYPE_LIVE_TO_VERTICAL_DEVICE:
            case XCONNTYPE_LIVE_TO_HORIZONTAL_DEVICE:
            case XCONNTYPE_PLAY_DRM_TO_NETWORK:
            case XCONNTYPE_SCHEDULED_RECORD:
            case XCONNTYPE_PLAY_TO_VERTICAL_DEVICE:
                /* In case License update free the license identifer and return OK */
                CMIMemoryRelease(&license_identifier_tag);
                status = OK;
                break;
#endif
#ifdef ENABLE_SYNC_AND_GO
            case XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE:
            	/* CQ 2347623: CLONE of 2336370: rental expiry date is displaying for the body time instead of lowest rental expiry(SGT/EGT) */
            	/* The DRM License ID after license update should remain the same.
            	 * Here just the new memory tag is updated and the old one is released.
            	 */
                if (drm_license_info->drm_license_id_tag != NULL)
                {
                    CMIMemoryRelease(&drm_license_info->drm_license_id_tag);
                }
                drm_license_info->drm_license_id_tag = license_identifier_tag;
                status = OK;
                break;
#endif /* ENABLE_SYNC_AND_GO */
            default:
                break;

        }

    }

    XCONN_LEVEL3_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "VGSS_StoreDRMLicenseID",
                      "Exit status = %d",status));


    return status;
}

/*******************************************************************************
 *
 *  Function Name : VGSS_SetDRMLicenseId
 *  Description   : Sets the DRM license with the drivers for a given xconnection
 *
 *  Parameters    : [IN] xconnection
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS VGSS_SetDRMLicenseId(XCONNECTION xconnection)
{
    DRM_LICENSE_IDENTIFIER_INFO *drm_license_info = NULL;
    STATUS status = NOT_OK;
    XCONNTYPE xconn_type = XCONNTYPE_INVALID;

    (void)XCGetXconnType(xconnection, &xconn_type);

#if defined(ENABLE_FACTORY_CARD_STREAMING_SUPPORT)
    if((xconn_type == XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK) && (CA_IsSAC4ValidationRequired() == FALSE))
    {
        /* Currently MGW and IPC supports clear streaming so always set NULL as license identifier
                   * code will be changed when when we handle DRM encrypted streaming */
        status = HDISHIM_SetXconnParam(xconnection, PARAM_DRM_LICENSE_IDENTIFIER, NULL);

        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_SetDRMLicenseId",
                                "Setting NULL License Identifier xconn=%d status %d", xconnection, status));
    }
    else
#endif
    {
        {
            drm_license_info = VGSS_DRMInfo_GetObjectByXconnection(xconnection);
            if (drm_license_info != NULL)
            {
                status = VGSS_SetLicenseId(xconnection, drm_license_info->drm_license_id_tag);
            }
        }
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : VGSS_GetLicenseIdentifier
 *  Description   : Returns the license identifier tag for the xconnection passed
 *                  if available
 *
 *  Parameters    :[IN]xconn - Xconnection
 *
 *  Returns       : license_identifier tag - if available
 *                  NULL  - If not available
 *
 ******************************************************************************/

void* VGSS_GetLicenseIdentifier(XCONNECTION xconn)
{
#if defined (ENABLE_SYNC_AND_GO) || defined(ENABLE_MEDIA_GATEWAY) || defined (ENABLE_MEDIA_GATEWAY_CLIENT) || defined(ENABLE_PVR_WITH_DRM)
    DRM_LICENSE_IDENTIFIER_INFO *drm_license_info =
                            VGSS_DRMInfo_GetObjectByXconnection(xconn);

    if (NULL != drm_license_info)
    {
        return drm_license_info->drm_license_id_tag;
    }
#endif /* ENABLE_SYNC_AND_GO */
    return NULL;
}
#if defined(ENABLE_DRM_ABR) || defined (ENABLE_SYNC_AND_GO) || defined(ENABLE_PVR_WITH_DRM) || defined(ENABLE_MEDIA_GATEWAY_CLIENT)
/*******************************************************************************
 *
 *  Function Name : VGSS_UpdateLicenseDataInCatalog
 *  Description   : Sets the fetched license data information to catalog;
 *  Parameters    :[IN]xconn - Xconnection
 *                  drm_license_info: license information
 *  Returns       : OK- Success
 *                  NOT_OK - Failure
 *
 ******************************************************************************/
STATUS VGSS_UpdateLicenseDataInCatalog(XCONNECTION xconn, CA_DRM_LICENSE_INFO* drm_license_info)
{
    STATUS ret_status = OK;
    XCONN_EXT_INFO xconn_info = {0};
    XSTATUS x_status = X_OK;

#ifdef ENABLE_PVR_WITH_DRM
    CORE_CONNECTION *pcc = NULL;
    XCONNTYPE xconn_type;
#endif

    xconn_info.INFO.drm_info.drm_license_blob = drm_license_info->p_license_body;
    xconn_info.INFO.drm_info.drm_license_blob_length = drm_license_info->license_body_length;
    xconn_info.INFO.drm_info.drm_sublicense_index = drm_license_info->p_sublicense_index;
    xconn_info.INFO.drm_info.drm_sublicense_index_length = drm_license_info->sublicense_index_length;
    xconn_info.INFO.drm_info.expiration_time = drm_license_info->expiration_date;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                      "VGSS_UpdateLicenseDataInCatalog",
                      "Xconnection = %d; ", xconn));

    x_status = X48_SetXconnExtendedInfo(xconn,
                                        DRM_LICENSE_EXT_INFO,
                                        &xconn_info);
    if (X_OK != x_status)
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                          "VGSS_UpdateLicenseDataInCatalog",
                          "X48_SetXconnExtendedInfo failed! x_status = %d xconn %d", x_status, xconn));
        ret_status = NOT_OK;
    }

    return ret_status;
}
#endif

/*******************************************************************************
 *
 *  Function Name : VGSS_UpdateLicenseData
 *  Description   : Fetches the license data and sublicense index from VG DRM and for
 *                  1) XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE - Stored in Xcatalog which
 *                     will be used during Content Transfer or Transcode Resume
 *                  2) XCONNTYPE_SCHEDULED_RECORD (DRM Recording) - Stored in Xcatalog which
 *                     will be used during DRM Playback.
 *                  3) XCONNTYPE_LIVE_TO_VERTICAL_DEVICE - License Will be sent IPC.
 *
 *  Parameters    :[IN]xconn - Xconnection
 *
 *  Returns       : OK- Success
 *                  NOT_OK - Failure
 *
 ******************************************************************************/

STATUS VGSS_UpdateLicenseData(XCONNECTION xconn)
{
    STATUS ret_status = NOT_OK;
#if defined(ENABLE_SYNC_AND_GO) || defined(ENABLE_MEDIA_GATEWAY) || defined(ENABLE_PVR_WITH_DRM)
    XCONN_EXT_INFO xconn_info = {0};
    CA_DRM_LICENSE_INFO drm_license_info = {0};
    ULONG drm_license_body_length = 0;
    UBYTE *p_license_data = NULL;
    UBYTE sub_license_index[MAX_DRM_SUB_LICENSE_LEN] = {0};
    MEMORY_TAG license_tag = NULL;
    XSTATUS x_status = X_OK;
    STATUS status = OK;
    MEMORY_TAG license_id_tag;
    UBYTE *license_identifier = NULL;
    XCONNTYPE xconn_type;
    CA_DRM_LICENSE_TYPE license_type;
    BOOLEAN is_drm_protected = FALSE;
#ifdef ENABLE_PVR_WITH_DRM
    CORE_CONNECTION *pcc = NULL;

    status = XCGetCoreConnection(xconn, &pcc);
    if((status == OK) && (pcc != NULL))
    {
	is_drm_protected = XCIsContentDRMProtected(pcc);
    }
#endif

    do
    {

        if (XCGetXconnType(xconn, &xconn_type)!= OK)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                              "VGSS_UpdateLicenseData",
                              "XCGetXconnType failed Xconnection = %d", xconn));
            break;
        }


        license_id_tag = VGSS_GetLicenseIdentifier(xconn);
        if (NULL == license_id_tag)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                              "VGSS_UpdateLicenseData",
                              "License identifier not found for xconn = %d", xconn));
            break;
        }

        if((xconn_type == XCONNTYPE_LIVE_TO_VERTICAL_DEVICE) || (xconn_type == XCONNTYPE_PLAY_TO_VERTICAL_DEVICE)
                || ((xconn_type == XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE) && is_drm_protected))
        {
            license_type = CA_DRM_LICENSE_TYPE_CLIENT_LICENSE;
        }
        else
        {
            license_type = CA_DRM_LICENSE_TYPE_LOCAL_LICENSE;
        }

        if (CMIMemoryLock(license_id_tag, (void **)&license_identifier) == OK)
        {

            status = CA_DRM_GetLicenseBodyLength( license_type,
                                                  license_identifier,
                                                     &drm_license_body_length);

            if (OK != status)
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                  "VGSS_UpdateLicenseData",
                                  "CA_DRM_GetLicenseBodyLength failed! status = %d license_type %d xconn %d",
                                  status,
                                  license_type,
                                  xconn));
                break;
            }

            XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                              "VGSS_UpdateLicenseData",
                              "CA_DRM_GetLicenseBodyLength returns status = %d license_type %d xconn %d drm_license_body_length = %lu",
                              status,
                              license_type,
                              xconn,
                              drm_license_body_length));

            CMIMemoryUnlock(license_id_tag);
        }
        else
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                              "VGSS_UpdateLicenseData",
                              "Failed to lock the license id tag %d", xconn));
            break;
        }

        if (CMIMemoryRequest(&license_tag, NO_DISCARD, drm_license_body_length) == OK)
        {
            if (CMIMemoryLock(license_tag, (void**)(&p_license_data)) == OK)
            {
                drm_license_info.p_license_body = p_license_data;
                drm_license_info.license_body_length = drm_license_body_length;
                drm_license_info.p_sublicense_index = sub_license_index;
                drm_license_info.sublicense_index_length = MAX_DRM_SUB_LICENSE_LEN;

                status = CA_DRM_GetLicenseInfo( license_type,
                                                license_identifier,
                                                   &drm_license_info);

                if (OK != status)
                {
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                      "VGSS_UpdateLicenseData",
                                      "CA_DRM_GetLicenseInfo failed! status = %d license_type %d xconn %d",
                                      status,
                                      license_type,
                                      xconn));
                    break;
                }

                XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                  "VGSS_UpdateLicenseData",
                                  "CA_DRM_GetLicenseInfo returns status = %d license_type %d xconn %d",
                                  status,
                                  license_type,
                                  xconn));

            }
            else
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                  "VGSS_UpdateLicenseData",
                                  "CMIMemoryLock failed !!! Xconn %d", xconn));
                /* Memory is released at the end as a part of cleanup */
                break;
            }
        }
        else
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                              "VGSS_UpdateLicenseData",
                              "CMIMemoryRequest failed !!! xconn %d", xconn));
            break;
        }

#ifdef ENABLE_MEDIA_GATEWAY
        if((xconn_type == XCONNTYPE_LIVE_TO_VERTICAL_DEVICE) || (xconn_type == XCONNTYPE_PLAY_TO_VERTICAL_DEVICE))
        {
            status = SendLicenseDataToClientVerticalDevice(xconn, &drm_license_info);

            if (OK != status)
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                  "VGSS_UpdateLicenseData",
                                  "SendLicenseDataToClientVerticalDevice failed! status = %d xconn %d",
                                  status,
                                  xconn));
                break;
            }
        }
        else
#endif
        {
            if(OK != VGSS_UpdateLicenseDataInCatalog(xconn, &drm_license_info))
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                  "VGSS_UpdateLicenseData",
                                  "VGSS_UpdateLicenseDataInCatalog failed! status = %d xconn %d",
                                  status,
                                  xconn));
                break;
            }
        }

        ret_status = OK;
    }while(0);

    if (license_tag != NULL)
    {
        (void)CMIMemoryRelease(&license_tag);
    }
#endif /* defined(ENABLE_SYNC_AND_GO) || defined(ENABLE_MEDIA_GATEWAY) || defined(ENABLE_PVR_WITH_DRM)*/

    XCONN_LEVEL1_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                      "VGSS_UpdateLicenseData",
                      "Return status = %u xconn %d",
                      ret_status,
                      xconn));

    return ret_status;
}

#if defined(ENABLE_DRM_ABR) || defined (ENABLE_SYNC_AND_GO) || defined(ENABLE_PVR_WITH_DRM) || defined(ENABLE_MEDIA_GATEWAY_CLIENT)
/*******************************************************************************
 *
 *  Function Name : CORE_GetLicenseDataLength
 *  Description   : Get the length of License Blob and Sublicense Index
 *
 *  Parameters    : [IN]xconnection - Xconn
 *  Parameters    : [OUT]CA_DRM_LICENSE_DATA_LEN - Length shall be updated in this structure
 *  Changes       :  none
 *                  NOT_OK

 *                  ILLEGAL_PARAMETER
 *
 ******************************************************************************/
USHORT CORE_GetLicenseDataLength(ULONG xconnection, CA_DRM_LICENSE_DATA_LEN *p_length)
{
    STATUS ret_status = ILLEGAL_PARAMETER;

    xconnection = xconnection;
    if (p_length != NULL)
    {
        p_length->drm_license_blob_len = MAX_DRM_LICENSE_LEN;
        p_length->drm_sub_license_index_len = MAX_DRM_SUB_LICENSE_LEN;
        ret_status = OK;
    }
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : CORE_GetLicenseData
 *  Description   : Get the License Blob and Sublicense Index from catalog
 *
 *  Parameters    : [IN]xconnection - Xconn
 *  Parameters    : [OUT]p_license_info - License info shall be updated in this structure
 *  Changes       : none
 *  Returns       : OK
 *                  NOT_OK

 *                  ILLEGAL_PARAMETER
 *
 ******************************************************************************/

USHORT CORE_GetLicenseData(ULONG xconnection, CA_DRM_LICENSE_INFO *p_license_info)
{
    STATUS ret_status = ILLEGAL_PARAMETER;

#if defined (ENABLE_SYNC_AND_GO) || defined(ENABLE_PVR_WITH_DRM)
    XCONN_EXT_INFO xconn_ext_info;
    XSTATUS x_status = X_OK;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "CORE_GetLicenseData",
                      "Entered for xconn = %d",xconnection));

    memset(&xconn_ext_info, 0 ,sizeof(xconn_ext_info));

    if (NULL != p_license_info)
    {
        /* In case of transcode resume of a drm recorded content we need to set two licenses (recording and transocde license)
        and one sublicense (recording sub license based on the current transcoding position) 
        Here drm_transcoding_license_blob is used to set partially transcoded content's license */

        xconn_ext_info.INFO.drm_info.drm_license_blob = (XUCHAR *)p_license_info->p_license_body;
        xconn_ext_info.INFO.drm_info.drm_license_blob_length = p_license_info->license_body_length;
        xconn_ext_info.INFO.drm_info.drm_sublicense_index  = (XUCHAR *)p_license_info->p_sublicense_index;
        xconn_ext_info.INFO.drm_info.drm_sublicense_index_length = p_license_info->sublicense_index_length;
        xconn_ext_info.INFO.drm_info.drm_transcoding_license_blob = (XUCHAR *)p_license_info->p_transcoding_license;
        xconn_ext_info.INFO.drm_info.drm_transcoding_license_blob_length = p_license_info->transcoding_license_body_length;

        /* Fetch The License Data from Catalog */
        x_status = X48_GetXconnExtendedInfo(xconnection,
                                            DRM_LICENSE_EXT_INFO,
                                            &xconn_ext_info);

        if (x_status != X_OK)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                              "CORE_GetLicenseData",
                              "X48_GetXconnExtendedInfo falied x_status = %u",
                              x_status));
            ret_status = NOT_OK;
        }
        else
        {
            ret_status = OK;
            p_license_info->license_body_length = xconn_ext_info.INFO.drm_info.drm_license_blob_length;
            p_license_info->sublicense_index_length = xconn_ext_info.INFO.drm_info.drm_sublicense_index_length;
            p_license_info->expiration_date = xconn_ext_info.INFO.drm_info.expiration_time;
            XCONN_LEVEL1_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "CORE_GetLicenseData","license_body_length=%d sublicense_index_length=%d expiration_date=%d is_transcode_resume=%d",
                                p_license_info->license_body_length,
                                p_license_info->sublicense_index_length,
                                p_license_info->expiration_date,
                                p_license_info->is_transcode_resume));
        }
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                      "CORE_GetLicenseData",
                      "Return status = %d",ret_status));
#endif /* ENABLE_SYNC_AND_GO  || ENABLE_PVR_WITH_DRM*/

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
    ret_status = SVMHNSM_GetStreamFromVerticalDeviceLicenseInfo(xconnection, p_license_info);
#endif

    return ret_status;
}
#endif 

#if defined (ENABLE_MEDIA_GATEWAY_CLIENT) || defined(ENABLE_PVR_WITH_DRM)

/*******************************************************************************
 *
 *  Function Name : VGSS_UpdateLicenseDataToVGDRM
 *  Description   : Update the license data to VGDRM
 *
 *  Parameters    : xconnection
 *  Changes       : none
 *  Returns       : none
 ******************************************************************************/
void VGSS_UpdateLicenseDataToVGDRM(XCONNECTION xconn)
{
    CA_UpdateLicenseData(xconn);
}


/*******************************************************************************
 *
 *  Function Name : VGSS_IsDrmLicenseRequested
 *  Description   : Checks if DRM license is requested
 *
 *  Parameters    :  xconnection
 *  Changes       :  none
 *  Returns       : BOOLEAN
 ******************************************************************************/
BOOLEAN VGSS_IsVGSessionOpened(XCONNECTION xconnection)
{
    BOOLEAN vg_session_opened = FALSE;
    DRM_LICENSE_IDENTIFIER_INFO *drm_license_info = NULL;
    CORE_CONNECTION* pcc = NULL;
    STATUS status = NOT_OK;

    status = XCGetCoreConnection((XCONNECTION)xconnection, &pcc);

    if((status == OK) && (pcc != NULL))
    {
        drm_license_info = VGSS_DRMInfo_GetObjectByXconnection(xconnection);
        if(drm_license_info != NULL)
        {
            if (drm_license_info->drm_license_status >= DRM_LICENSE_STATUS_REQUESTED)
            {
                vg_session_opened = TRUE;
            }
        }
    }

    return vg_session_opened;
}

#endif

#endif /* defined (ENABLE_DRM_ABR) || defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO) */

