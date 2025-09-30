/*****************************************************************************
*  Copyright (c) 2012  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             :    Generic VG Interface
*  Task/Module Name    :    VG Initialisation and Configuration
*  File Name                  :    vg_freelist.h
*  Author                       :    Ramesh Arsam
*  Originated                  :
*
*  Description                 :    This file contains the VG Session configuration
*                                   :    functions
*
******************************************************************************
*
*  Modification History
*  --------------------
*  $Revision:     $$Author:     $$Date:     $
*
******************************************************************************/
#ifndef VG_FREELIST_INCLUDED
#define VG_FREELIST_INCLUDED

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

void VGSS_CASession_FreeListPushSessionObject(FREE_LIST *self, void *linkable);
void * VGSS_CASession_FreeListPop(FREE_LIST *self);
void VGSS_CASession_FreeListPush(FREE_LIST *self, void *linkable);
void VGSS_CASession_InitializeSessionObject(VG_SESSION* vg_session);
void VGSS_CASession_ReturnSessionObjectToPool(VG_SESSION* vg_session);
void VGSS_CASession_AddSessionObjectToList(VG_SESSION *new_session_object);
void  VGSS_CASession_RemoveSessionObjectFromList(VG_SESSION *session_object);
void  VGSS_CASession_RemoveSessionObject(ULONG xconnection);
void VGSS_CASession_DestroyLicenseIdentifier(VG_SESSION_DRM_LICENSE_ID_INFO *p_drm_license_id);
void VGSS_CacheLicenseIdentifier(VG_SESSION* p_vg_session,
                                        VG_SESSION_DRM_LICENSE_ID_INFO *p_from_vgss_drm_license_id_info);
STATUS VGSS_CopyLicenseIdentifier(VG_SESSION_DRM_LICENSE_ID_INFO *p_src_drm_license_id_info,
                                                VG_SESSION_DRM_LICENSE_ID_INFO *p_dst_drm_license_id_info);
STATUS VGSS_CASession_GetLicenseIdentifierByXconnection(ULONG xconnection,
                                        VG_SESSION_DRM_LICENSE_ID_INFO *p_drm_license_id_info);
void VGSS_CASession_DisplayObjects(void);
VG_SESSION* VGSS_CreateCASessionObject(UBYTE offset);
VG_SESSION * VGSS_CASession_GetSessionObjectByXconnection(ULONG xconnection);
VG_SESSION* VGSS_CASession_GetFreeSessionObjectFromPool(void);
VG_SESSION * VGSS_GetCASessionByState(VG_SESSION_STATE status);
USHORT VGSS_CASession_GetNumOfActiveSessionByType(void);

#if defined (ENABLE_DEMUX_SHARING) && defined (ENABLE_MEDIA_GATEWAY)
ULONG VGSS_CASession_GetNumberOfSharingSessions(ULONG session_grp_id);
#endif

#endif /*VG_FREELIST_INCLUDED*/

