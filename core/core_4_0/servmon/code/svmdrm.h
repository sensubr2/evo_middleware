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
*  File Name           :  svmdrm.h
*  Author              :  Ramesh Arsam
*  Originated          :  3-4-13
*
*  Description         :  DRM related stuff.
*
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date:     $
******************************************************************************/

#ifndef SVMDRM_H
#define SVMDRM_H

typedef enum
{
    DRM_LICENSE_STATUS_INITIALISED,
    DRM_LICENSE_STATUS_READY_TO_REQUEST,
    DRM_LICENSE_STATUS_REQUESTED,
    DRM_LICENSE_STATUS_ACQUIRED,
    DRM_LICENSE_STATUS_CONFIGURED,
    DRM_LICENSE_STATUS_NOT_REQUIRED
}DRM_LICENSE_STATUS;

extern void VGSS_DRMInfo_InitFreeObjects(void);
extern STATUS Action_VGSS_DrmLicenseAcquired(void *payload);
extern STATUS Action_VGSS_HandleVGSessionOpenStatus(void *payload);
extern BOOLEAN VGSS_IsServiceDrmProtected(CORE_CONNECTION* pcc);
extern BOOLEAN VGSS_IsDrmLicenseRequested(XCONNECTION xconnection);
extern void VGSS_CloseDrmSession(CORE_CONNECTION *pcc);
extern void VGSS_OpenVGSession(CORE_CONNECTION *pcc, BOOLEAN drm_protected);
extern void VGSS_UpdateLicenseDataToVGDRM(XCONNECTION xconn);
extern void VGSS_CloseVGSession(CORE_CONNECTION *pcc);
void VGSS_OpenDrmSession(CORE_CONNECTION *pcc, BOOLEAN drm_protected);
extern STATUS VGSS_SetDRMLicenseId(XCONNECTION xconnection);
extern void* VGSS_GetLicenseIdentifier(XCONNECTION xconn);
extern STATUS VGSS_UpdateLicenseData(XCONNECTION xconn);
#if defined(ENABLE_DRM_ABR) || defined (ENABLE_SYNC_AND_GO) || defined(ENABLE_PVR_WITH_DRM) || defined(ENABLE_MEDIA_GATEWAY_CLIENT)
extern STATUS VGSS_UpdateLicenseDataInCatalog(XCONNECTION xconn, CA_DRM_LICENSE_INFO* drm_license_info);
#endif
extern BOOLEAN VGSS_IsDrmLicenseAcquired(XCONNECTION xconnection);

STATUS VGSS_ConfigureDrmLicenseId(XCONNECTION xconnection);
STATUS VGSS_GetAbrVodPlayPosition(CORE_CONNECTION *pcc, LONG *playback_position);
extern STATUS ActionDRMLicenseStatus(void *payload);

STATUS Action_OFPFromCasm(void *payload);
STATUS SetParentalRating(ULONG xconnection, UBYTE p_rating, XLONG *p_rating_time);
#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
BOOLEAN VGSS_IsVGSessionOpened(XCONNECTION xconnection);
#endif
/* ULive01939462 */
BOOLEAN VGSS_IsServiceOTT(CORE_CONNECTION* pcc);

#ifdef ENABLE_LP64_SUPPORT
void CORE_NotifyVGSessionStatus(ULONG xconnection, ULONG vg_session_open_status);
STATUS CORE_SetParentalRating(ULONG xconnection, UBYTE p_rating);
void VGSSConvertDRMLicenseStatusToXconnStopWarn(ULONG drm_license_status, XCONN_STOP_RESULT *error_reason);
void VGSSConvertDRMLicenseStatusToXconnRunWarn(ULONG drm_license_status, XCONN_RUN_RESULT *error_reason);


#endif /* ENABLE_LP64_SUPPORT */

#endif /*SVMDRM_H*/

