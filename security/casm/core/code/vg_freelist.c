
/*****************************************************************************
*  Copyright (c) 2001  : NDS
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
*  File Name                  :    vg_freelist.c
*  Author                       :    Raviraj Bhat
*  Originated                  :
*
*  Description                 :    This file contains the VG Session related configuration functions
*
******************************************************************************/
/* General includes */
#include <string.h>
#include <stdio.h>
#include "type.h"

/* API includes */
#include "apicagen.h"
#include "apicaprv.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coredbg.h"
#include "vg_cadrm_api.h"
#if defined (ENABLE_DRMSAC_SUPPORT) || defined (ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT)
#include "vgc_drm.h"
#endif /* ENABLE_DRMSAC_SUPPORT || ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT */
#include "pmtclass.h"
#include "n3t008.h"

/* Intramodule includes */
#include "ca_core.h"
#include "vg_common.h"
#include "casm_ev.h"
#include "vg_session.h"
#include "vg_constructor.h"
#include "vg_freelist.h"
#ifdef ENABLE_DRMSAC_SUPPORT
#include "ca_drm_license.h"
#include "ca_drm_license_internal.h"
#endif
#include "cautil.h"
#ifdef ENABLE_NEW_FINGER_PRINT_HANDLING
#include "vgc_common.h"
#endif


static BOOLEAN VGSS_CheckActiveSession(VG_SESSION_TYPE sessionType);

static VG_SESSION  f_vg_session_object_pool[MAX_VG_SESSIONS];
static VG_SESSION *f_ca_base_session_object = NULL;

/*-------Data section----------*/
FREE_LIST free_vg_session_object_pool =
{
    VGSS_CASession_FreeListPushSessionObject,
    VGSS_CASession_FreeListPop,
    NULL,
    0
};

/*******************************************************************************
 *
 *  Function Name : VGSS_CASession_InitializeSessionObject
 *  Description      : Initialises VGDRM object with default values
 *
 *  Parameters     : ca session object
 *  Changes         : none
 *  Returns          : none
 *
 ******************************************************************************/
void VGSS_CASession_InitializeSessionObject(VG_SESSION *vg_session_object)
{
    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_CASession_InitializeSessionObject", "Entry"));

    vg_session_object->xconnection = 0;
    vg_session_object->sessionType = SESSION_TYPE_UNDEFINED;
    vg_session_object->session_handle = 0;
#ifdef ENABLE_DRMSAC_SUPPORT
    vg_session_object->license_object = VGC_DRM_INVALID_OBJECT_HANDLE;
    vg_session_object->status_obj_handle = VGC_DRM_INVALID_OBJECT_HANDLE;
#endif
    vg_session_object->session_state = VG_SESSION_STATE_INIT;
    vg_session_object->session_info_tag = NULL;
    vg_session_object->drm_license_id_info.tag = NULL;
    vg_session_object->drm_license_id_info.license_id_length = 0;
    vg_session_object->next = NULL;
    vg_session_object->drm_authstatus = 0;
    vg_session_object->ca_viewing_problem = 0;
#ifdef ENABLE_NEW_FINGER_PRINT_HANDLING
    vg_session_object->vgc_ecm_overt_fp_obj_handle = VGC_INVALID_OBJECT_HANDLE;
#endif
    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_CASession_InitializeSessionObject", "Exit"));
}

/*******************************************************************************
 *
 *  Function Name : VGSS_CASession_FreeListPushSessionObject
 *  Description      : Initializes ca session object fields and pushes the object onto the free list.
 *
 *  Parameters     : Free list object and current object pointer.
 *  Changes         : none
 *  Returns          : none
 *
 ******************************************************************************/
void VGSS_CASession_FreeListPushSessionObject(FREE_LIST *self, void *linkable)
{
    VG_SESSION *vg_session_object = (VG_SESSION*)linkable;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_CASession_FreeListPushSessionObject", "Entry"));

    /* Reset the params to default values */
    VGSS_CASession_InitializeSessionObject(vg_session_object);

    VGSS_CASession_FreeListPush(self, linkable);

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_CASession_FreeListPushSessionObject",
                "self->item_count=%d",self->item_count));
    return;
}

/*******************************************************************************
 *
 *  Function Name : VGSS_CASession_FreeListPush
 *  Description   : Pushes current object onto a free list.
 *
 *  Parameters    : Free list object and current object pointer.
 *  Changes       : Current object next field and free list item count and top
 *                  fields.
 *  Returns       : Nothing.
 *
 ******************************************************************************/
void VGSS_CASession_FreeListPush(FREE_LIST *self, void *linkable)
{
  VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_CASession_FreeListPush", "Entry"));

  ((LINKABLE *)linkable)->next = self->top;
  self->top = (LINKABLE *)linkable;
  self->item_count += 1;

  VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_CASession_FreeListPush", "Exit"));
}

/*******************************************************************************
 *
 *  Function Name : VGSS_CASession_FreeListPop
 *  Description   : Pops top object from a free list.
 *
 *  Parameters    : Free list object pointer.
 *  Changes       : Free lists top and item_count fields and the popped objects
 *                      fields.
 *  Returns       : Pointer to popped object.
 *
 ******************************************************************************/
void * VGSS_CASession_FreeListPop(FREE_LIST *self)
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

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_CASession_FreeListPop",
            "self->item_count=%d",self->item_count));

    return (linkable);
  }
}
/*******************************************************************************
 *
 *  Function Name : VGSS_CASession_GetFreeSessionObjectFromPool
 *  Description      : Pop a free object from the free list and initialize with default values
 *
 *  Parameters     : session_object, session_handle, callback
 *  Changes         : none
 *  Returns          : VG_SESSION*
 *
 ******************************************************************************/
VG_SESSION* VGSS_CASession_GetFreeSessionObjectFromPool(void)
{
    VG_SESSION *new_session_object = NULL;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_CASession_GetFreeSessionObjectFromPool", "Entry"));

    new_session_object = (VG_SESSION*)(*free_vg_session_object_pool.Pop)(&free_vg_session_object_pool);

    if(NULL != new_session_object)
    {
        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_CASession_GetFreeSessionObjectFromPool",
                "new_session_object addr=0x%p", new_session_object));

        /* Initialize the object with default values */
        VGSS_CASession_InitializeSessionObject(new_session_object);
    }
    else
    {
        VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGSS_CASession_GetFreeSessionObjectFromPool",
                "No free object available!!!"));
    }

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_CASession_GetFreeSessionObjectFromPool", "Exit"));

    return new_session_object;
}

/*******************************************************************************
 *
 *  Function Name : VGSS_CASession_RemoveSessionObjectFromList
 *  Description      : Removes session object from the session list
 *
 *  Parameters     : session_object, session_handle
 *  Changes         : none
 *  Returns          : VGDRM_SAC4_SESSION_OBJECT*
 *
 ******************************************************************************/
void VGSS_CASession_RemoveSessionObjectFromList(VG_SESSION*  session_object)
{
    VG_SESSION *prev = NULL;
    VG_SESSION *vg_session = NULL;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "VGSS_CASession_RemoveSessionObjectFromList",
                     "Entry session_object = %x", session_object));

    vg_session = (VG_SESSION*)f_ca_base_session_object;
    prev = vg_session;

    do
    {
        /* f_vg_session_object_pool is NULL, so break */
        if(NULL == vg_session)
        {
            break;
        }
        /* f_vg_session_object_pool is the one to remove */
        if(session_object == vg_session)
        {
            f_ca_base_session_object = (VG_SESSION*) vg_session->next;
	    session_object->session_state = VG_SESSION_STATE_INIT;
        }
        else
        {
            /* Search further for the object with matching handle */
            vg_session = (VG_SESSION*)vg_session->next;
            while(NULL != vg_session)
            {
                if(vg_session == session_object)
                {
                    /* Required object found, remove it from the session list */
                    prev->next = vg_session->next;
	            vg_session->session_state = VG_SESSION_STATE_INIT;
                    break;
                }
                prev = vg_session;
                vg_session = (VG_SESSION*)vg_session->next;
            }
        }

#ifdef ENABLE_DRMSAC_SUPPORT
        if(NULL != vg_session)
        {
            /* Release the resources */
            VGSS_CASession_DestroyLicenseIdentifier(&(vg_session->drm_license_id_info));

            /* Destroy license object */
            if(vg_session->license_object != VGC_DRM_INVALID_OBJECT_HANDLE)
            {
                CA_DRM_DestroyLicenseObject((VGC_DRM_HANDLE)(vg_session->license_object));
                vg_session->license_object = VGC_DRM_INVALID_OBJECT_HANDLE;
            }
        }
#endif
    }while(0);

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_CASession_RemoveSessionObjectFromList", "Exit"));
#ifdef CASM_VGSS_DBG
    VGSS_CASession_DisplayObjects();
#endif
}


/*******************************************************************************
 *
 *  Function Name : VGSS_CASession_RemoveSessionObject
 *  Description      : Removes session object from the session list
 *
 *  Parameters     : session_object, session_handle
 *  Changes         : none
 *  Returns          : VGDRM_SAC4_SESSION_OBJECT*
 *
 ******************************************************************************/
void VGSS_CASession_RemoveSessionObject(ULONG session_handle)
{
    VG_SESSION *prev = NULL;
    VG_SESSION *vg_session = NULL;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "VGSS_CASession_RemoveSessionObject",
                     "Entry session_handle = %d", session_handle));

    vg_session = (VG_SESSION*)f_ca_base_session_object;
    prev = vg_session;

    do
    {
        /* f_vg_session_object_pool is NULL, so break */
        if(NULL == vg_session)
        {
            break;
        }

        /* f_vg_session_object_pool is the one to remove */
        if(session_handle == vg_session->session_handle)
        {
            f_ca_base_session_object = (VG_SESSION*) vg_session->next;
        }
        else
        {
            /* Search further for the object with matching handle */
            vg_session = (VG_SESSION*)vg_session->next;
            while(NULL != vg_session)
            {
                if(session_handle == vg_session->session_handle)
                {
                    /* Required object found, remove it from the session list */
                    prev->next = vg_session->next;
                    break;
                }
                prev = vg_session;
                vg_session = (VG_SESSION*)vg_session->next;
            }
        }
#ifdef ENABLE_DRMSAC_SUPPORT
        if(NULL != vg_session)
        {
            /* Release the resources */
            VGSS_CASession_DestroyLicenseIdentifier(&(vg_session->drm_license_id_info));

            /* Destroy license object */
            CA_DRM_DestroyLicenseObject((VGC_DRM_HANDLE)(vg_session->license_object));
            vg_session->license_object = VGC_DRM_INVALID_OBJECT_HANDLE;
        }
#endif
    }while(0);

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_CASession_RemoveSessionObject", "Exit"));
#ifdef CASM_VGSS_DBG
    VGSS_CASession_DisplayObjects();
#endif
}

/*******************************************************************************
 *
 *  Function Name : VGSS_CASession_ReturnSessionObjectToPool
 *  Description      : Returns the CA object to pool(free list)
 *
 *  Parameters     : session object
 *  Changes         : none
 *  Returns          : STATUS
 *
 ******************************************************************************/
void VGSS_CASession_ReturnSessionObjectToPool(VG_SESSION *session_object)
{
    /* Push the freed object to the stack */
    (*free_vg_session_object_pool.Push)(&free_vg_session_object_pool, session_object);
}

/*******************************************************************************
 *
 *  Function Name : VGSS_CASession_AddSessionObjectToList
 *  Description      : Adds new session object to the session list
 *
 *  Parameters     :  new_session_object
 *  Changes         : none
 *  Returns          : void
 *
 ******************************************************************************/
void VGSS_CASession_AddSessionObjectToList(VG_SESSION *new_session_object)
{
    VG_SESSION  *vg_session;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_CASession_AddSessionObjectToList", "Entry"));

    /* Adding the new object as the first object */
    if (NULL == f_ca_base_session_object)
    {
        f_ca_base_session_object = new_session_object;
    }
    /* Adding new object to the existing list */
    else
    {
        vg_session = f_ca_base_session_object;

        while(NULL != vg_session->next)
        {
            vg_session = (VG_SESSION*)vg_session->next;
        }
        vg_session->next = new_session_object;
    }
    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_CASession_AddSessionObjectToList",
                                                                   "New object added addr=%p", new_session_object));

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_CASession_AddSessionObjectToList", "Exit"));

#ifdef CASM_VGSS_DBG
    /*To remove*/
    VGSS_CASession_DisplayObjects();
#endif
}

/*******************************************************************************
 *
 *  Function Name : VGSS_CASession_GetSessionObjectByXconnection
 *  Description      : Fetches the ca session object for matching xconnection
 *
 *  Parameters     : [IN]xconnection - to identify the session
 *  Changes         : none
 *  Returns          : VG_SESSION*
 *
 ******************************************************************************/
VG_SESSION * VGSS_CASession_GetSessionObjectByXconnection(ULONG xconnection)
{
    VG_SESSION *vg_session = NULL;
    STATUS status = NOT_OK;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
              "VGSS_CASession_GetSessionObjectByXconnection",
              "Entry xconnection=%d", xconnection));

    /* Search for the object with matching handle */
    vg_session = (VG_SESSION*)f_ca_base_session_object;

    while(NULL != vg_session)
    {
        if(xconnection == vg_session->xconnection)
        {
            status = OK;
            break;
        }
        vg_session = (VG_SESSION*)vg_session->next;
    }

    if(OK != status)
    {
        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                  "VGSS_CASession_GetSessionObjectByXconnection",
                        "ca session object NOT found!!!"));

    }

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "VGSS_CASession_GetSessionObjectByXconnection",
                "Exit"));

    return vg_session;
}

/*******************************************************************************
 *
 *  Function Name : VGSS_GetCASessionByState
 *  Description      : Fetches the ca session object for matching session state
 *
 *  Parameters     : [IN]xconnection - to identify the session
 *  Changes         : none
 *  Returns          : VG_SESSION*
 *
 ******************************************************************************/
VG_SESSION * VGSS_GetCASessionByState(VG_SESSION_STATE session_state)
{
    VG_SESSION *vg_session = NULL;
    STATUS status = NOT_OK;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
              "VGSS_GetCASessionByState",
              "Entry session_state=%d", session_state));

    /* Search for the object with matching handle */
    vg_session = (VG_SESSION*)f_ca_base_session_object;

    while(NULL != vg_session)
    {
        if(session_state == vg_session->session_state)
        {
            status = OK;
            break;
        }
        vg_session = (VG_SESSION*)vg_session->next;
    }

    if(OK != status)
    {
        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                  "VGSS_GetCASessionByState",
                        "ca session object NOT found!!!"));

    }

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "VGSS_GetCASessionByState",
                "Exit"));

    return vg_session;
}

/*******************************************************************************
 *
 *  Function Name : VGSS_CheckActiveSession
 *  Description      : Checks for Active Session type.
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : BOOLEAN
 *
 ******************************************************************************/
static BOOLEAN VGSS_CheckActiveSession(VG_SESSION_TYPE sessionType)
{
    BOOLEAN status = FALSE;

    /* ULive01931550 */
    /* ULive2103823: Removed  SESSION_TYPE_LIVE_EXPORT */
    if ((SESSION_TYPE_OTT_DRM_LIVE == sessionType) || (SESSION_TYPE_CA_LIVE == sessionType)
         ||(SESSION_TYPE_VOD == sessionType) || (SESSION_TYPE_PLAYBACK == sessionType)
         || (SESSION_TYPE_OTT_CLEAR_LIVE == sessionType))
    {
        status = TRUE;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VGSS_CASession_GetNumActiveOfSessionByType
 *  Description      : Fetches the ca session object for matching xconnection
 *
 *  Parameters     : [IN]xconnection - to identify the session
 *  Changes         : none
 *  Returns          : VG_SESSION*
 *
 ******************************************************************************/
USHORT VGSS_CASession_GetNumOfActiveSessionByType(void)
{
    VG_SESSION *vg_session = NULL;
    USHORT num_of_sessions_by_type = 0;

    /* Search for the object with matching handle */
    vg_session = (VG_SESSION*)f_ca_base_session_object;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
              "VGSS_CASession_GetNumOfActiveSessionByType",
              "Entry sessionType=%d", vg_session->sessionType));

    while(NULL != vg_session)
    {
        if ((VGSS_CheckActiveSession(vg_session->sessionType) == TRUE)&&
             (VG_SESSION_STATE_OPENED == vg_session->session_state))
        {
            num_of_sessions_by_type++;
        }
        vg_session = (VG_SESSION*)vg_session->next;
    }

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
        "VGSS_CASession_GetNumOfActiveSessionByType",
        "num_of_sessions_by_type=%d", num_of_sessions_by_type));

    return num_of_sessions_by_type;
}

/*******************************************************************************
 *
 *  Function Name : VGSS_CASession_GetSessionObjectByVGSessionHandle
 *  Description      : Fetches the ca session object for matching xconnection
 *
 *  Parameters     : [IN]xconnection - to identify the session
 *  Changes         : none
 *  Returns          : VG_SESSION*
 *
 ******************************************************************************/
VG_SESSION * VGSS_CASession_GetSessionObjectByVGSessionHandle(ULONG   session_handle)
{
    VG_SESSION *vg_session = NULL;
    STATUS status = NOT_OK;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
              "VGSS_CASession_GetSessionObjectByVGSessionHandle",
              "Entry"));

    /* Search for the object with matching handle */
    vg_session = (VG_SESSION*)f_ca_base_session_object;

    while(NULL != vg_session)
    {
        if(session_handle == vg_session->session_handle)
        {
            status = OK;
            break;
        }
        vg_session = (VG_SESSION*)vg_session->next;
    }

    if(OK != status)
    {
        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                  "VGSS_CASession_GetSessionObjectByVGSessionHandle",
                        "ca session object NOT found!!!"));

    }

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "VGSS_CASession_GetSessionObjectByVGSessionHandle",
                "Exit"));

    return vg_session;
}

#ifdef ENABLE_NEW_FINGER_PRINT_HANDLING
/*******************************************************************************
 *
 *  Function Name : VGSS_CASession_GetSessionByOfpObjHandle
 *  Description   : Fetches the ca session object for matching ofb_obj_handle
 *
 *  Parameters    : [IN]ofb_obj_handle - Find session matching with this handle.
 *  Changes       : none
 *  Returns       : VG_SESSION*
 *
 ******************************************************************************/
VG_SESSION* VGSS_CASession_GetSessionByOfpObjHandle(ULONG ofb_obj_handle)
{
    VG_SESSION *vg_session = NULL;
    STATUS status = NOT_OK;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
              "VGSS_CASession_GetSessionByOfpObjHandle",
              "Entry"));

    /* Search for the object with matching handle */
    vg_session = (VG_SESSION*)f_ca_base_session_object;

    while(NULL != vg_session)
    {
        if(ofb_obj_handle == vg_session->vgc_ecm_overt_fp_obj_handle)
        {
            status = OK;
            break;
        }
        vg_session = (VG_SESSION*)vg_session->next;
    }

    if(OK != status)
    {
        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                  "VGSS_CASession_GetSessionByOfpObjHandle",
                        "ca session object NOT found!!! ofb_obj_handle %d", ofb_obj_handle));
    }

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "VGSS_CASession_GetSessionByOfpObjHandle",
                "Exit vg_session 0x%X", vg_session));

    return vg_session;
}
#endif

/*******************************************************************************
 *
 *  Function Name : VGSS_InitFreeCASessionObjects
 *  Description   : Initialises the free CA session objects.
 *
 *  Parameters    : None.
 *  Changes       : The contents of the free_vg_session_objects free list.
 *  Returns       : Nothing.
 *
 ******************************************************************************/
void VGSS_InitFreeCASessionObjects(void)
{
  VG_SESSION *vg_session;
  UBYTE cnt;

  VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_InitFreeDRMSessionObjects", "Entry"));

  for (cnt = 0; cnt < MAX_VG_SESSIONS; cnt++)
  {
    vg_session = VGSS_CreateCASessionObject(cnt);

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_InitFreeDRMSessionObjects",
            "vg_session addr=0x%p", vg_session));

    (*free_vg_session_object_pool.Push)(&free_vg_session_object_pool, vg_session);
  }

  VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_InitFreeDRMSessionObjects", "Exit"));
}

/*******************************************************************************
 *
 *  Function Name : VGSS_CreateCASessionObject
 *  Description      : Get CA object from list of free objects and initialise
 *                          the fields.
 *
 *  Parameters    : int offset
 *  Changes        : f_vgdrm_sac4_session_object_pool
 *  Returns         : VGDRM_SAC4_SESSION_OBJECT *
 *
 ******************************************************************************/
VG_SESSION* VGSS_CreateCASessionObject(UBYTE offset)
{
  VG_SESSION *new_vg_session;

  VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_CreateDRMSessionObject", "Entry"));

 new_vg_session = &f_vg_session_object_pool[offset];

  VGSS_CASession_InitializeSessionObject(new_vg_session);

  VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_CreateDRMSessionObject", "Exit"));

  return (new_vg_session);
}


/*******************************************************************************
 *
 *  Function Name : VGSS_CacheLicenseIdentifier
 *  Description      : Caches the new license identifier in the vg session object node.
 *                         Firstly, allocate memory for the new license identifier. Only if enough memory is available,
 *                         the old license identifier will be destroyed and the new one will be assigned in the
 *                         vg_session object node. If enough memory is not available, then the old license identifier
 *                         will be retained.
 *
 *  Parameters     : [IN/OUT] : p_vg_session - points to vg_session object node
 *                        [IN] : p_from_vgss_drm_license_id_info - points to license identifier
 *
 *  Changes         : none
 *  Returns          : void
 *
 ******************************************************************************/
void VGSS_CacheLicenseIdentifier(VG_SESSION* p_vg_session,
                                        VG_SESSION_DRM_LICENSE_ID_INFO *p_from_vgss_drm_license_id_info)
{
    STATUS status = NOT_OK;
    VG_SESSION_DRM_LICENSE_ID_INFO to_casm_drm_license_id_info = {0}; /* This is a temporary variable */
    UBYTE *p_from_vgss_drm_license_id = NULL;
    UBYTE *p_from_casm_drm_license_id = NULL;
    LONG compare_status = 0;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGSS_CacheLicenseIdentifier", "Entry"));

    do
    {
        if((NULL == p_vg_session) || (NULL == p_from_vgss_drm_license_id_info))
        {
            break;
        }

        if((0 == p_from_vgss_drm_license_id_info->license_id_length) || (NULL == p_from_vgss_drm_license_id_info->tag))

        {
            break;
        }

        /* Case 1: License identifier has arrived for the first time. Allocate memory and cache it in casm_vgss */
        if(NULL == p_vg_session->drm_license_id_info.tag)
        {
            to_casm_drm_license_id_info.tag = (void*)CORE_MAlloc(p_from_vgss_drm_license_id_info->license_id_length + 1);

            if(NULL != to_casm_drm_license_id_info.tag)
            {
                status = VGSS_CopyLicenseIdentifier(p_from_vgss_drm_license_id_info, &to_casm_drm_license_id_info);

                if(OK != status)
                {
                    CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGSS_CacheLicenseIdentifier",
                            "Case 1: VGSS_CopyLicenseIdentifier failed!!!"));

                    CORE_MFree((HANDLE)to_casm_drm_license_id_info.tag);

                    to_casm_drm_license_id_info.tag = NULL;
                }
                else
                {
                    /* Assign it(licence identifier and length) to casm cache */
                    p_vg_session->drm_license_id_info = to_casm_drm_license_id_info;

                    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_CacheLicenseIdentifier",
                            "Case 1: SUCCESS"));
                }
            }
        }

        /* Case 2: Already a License identifier exists. Destroy old one and cache the new one in casm */
        else
        {
            /* Step 1: Compare new buffer with the old one.
                        Step 2: If both are same. no action.
                        Step 3: If both are different, destroy old one, alloacte new one, and assgn to casm cache */
            p_from_vgss_drm_license_id = (UBYTE*)CORE_MLock(p_from_vgss_drm_license_id_info->tag);

            p_from_casm_drm_license_id = (UBYTE*)CORE_MLock(p_vg_session->drm_license_id_info.tag);

            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_CacheLicenseIdentifier",
                    "p_from_vgss_drm_license_id=%s, len=%d, p_from_casm_drm_license_id=%s, len=%d",
                    p_from_vgss_drm_license_id, p_from_vgss_drm_license_id_info->license_id_length,
                    p_from_casm_drm_license_id, p_vg_session->drm_license_id_info.license_id_length));

            if((NULL != p_from_vgss_drm_license_id) &&(NULL != p_from_casm_drm_license_id))
            {
                compare_status = CA_CompareTwoBuffers(p_from_vgss_drm_license_id,
                                        p_from_vgss_drm_license_id_info->license_id_length,
                                        p_from_casm_drm_license_id,
                                        p_vg_session->drm_license_id_info.license_id_length);

                if(NULL != p_from_vgss_drm_license_id)
                {
                    CORE_MUnlock(p_from_vgss_drm_license_id_info->tag);
                    p_from_vgss_drm_license_id = NULL;
                }
                if(NULL != p_from_casm_drm_license_id)
                {
                    CORE_MUnlock(p_vg_session->drm_license_id_info.tag);
                    p_from_casm_drm_license_id = NULL;
                }

                if(0 != compare_status)
                {
                    /* Approach 1: Should we assert here, if they are different ???
                                        (OR)
                                    Approach 2: Should we cache the newly arrived license identifier ???
                                    Tentatively, the 2nd approach is adhered */

                    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_CacheLicenseIdentifier",
                            "Newly arrived license identifier is DIFFERENT from the old one!!!"));

                    /* Destroy the old license identifier(if present), and make room for the newly arrived one */
                    VGSS_CASession_DestroyLicenseIdentifier(&(p_vg_session->drm_license_id_info));

                    if(NULL == p_vg_session->drm_license_id_info.tag)
                    {
                        to_casm_drm_license_id_info.tag = (void*)CORE_MAlloc(p_from_vgss_drm_license_id_info->license_id_length + 1);

                        if(NULL != to_casm_drm_license_id_info.tag)
                        {
                            status = VGSS_CopyLicenseIdentifier(p_from_vgss_drm_license_id_info, &to_casm_drm_license_id_info);

                            if(OK != status)
                            {
                                CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGSS_CacheLicenseIdentifier",
                                        "Case 2: VGSS_CopyLicenseIdentifier failed!!!"));

                                CORE_MFree((HANDLE)to_casm_drm_license_id_info.tag);

                                to_casm_drm_license_id_info.tag = NULL;
                            }
                            else
                            {
                                /* Assign it(licence identifier and length) to casm cache */
                                p_vg_session->drm_license_id_info = to_casm_drm_license_id_info;

                                VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_CacheLicenseIdentifier",
                                        "Case 2: SUCCESS"));
                            }
                        }
                    }
                }
            }
        }
    }while(0);

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGSS_CacheLicenseIdentifier", "Exit"));

}


/*******************************************************************************
 *
 *  Function Name : VGSS_CopyLicenseIdentifier
 *  Description      : Caches the new license identifier in the vg session object node.
 *                         Firstly, allocate memory for the new license identifier. Only if enough memory is available,
 *                         the old license identifier will be destroyed and the new one will be assigned in the
 *                         vg_session object node. If enough memory is not available, then the old license identifier
 *                         will be retained.
 *
 *  Parameters     : [IN] : p_src_drm_license_id_info - points to src license identifier
 *                        [IN] : p_dst_drm_license_id_info - points to dst license identifier
 *
 *  Changes         : none
 *  Returns          : OK on success and NOT_OK otherwise.
 *
 ******************************************************************************/
STATUS VGSS_CopyLicenseIdentifier(VG_SESSION_DRM_LICENSE_ID_INFO *p_src_drm_license_id_info,
                                                VG_SESSION_DRM_LICENSE_ID_INFO *p_dst_drm_license_id_info)
{
    STATUS status = NOT_OK;
    UBYTE *p_src_drm_license_id = NULL;
    UBYTE *p_dst_drm_license_id = NULL;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGSS_CopyLicenseIdentifier", "Entry"));

    if((NULL != p_src_drm_license_id_info) && (NULL != p_dst_drm_license_id_info))
    {
        if((NULL != p_src_drm_license_id_info->tag) &&
            (NULL != p_dst_drm_license_id_info->tag) &&
            (0 != p_src_drm_license_id_info->license_id_length))
        {
            /* Get the memory of the source */
            p_src_drm_license_id = (UBYTE*)CORE_MLock(p_src_drm_license_id_info->tag);

            if(NULL != p_src_drm_license_id)
            {
                p_dst_drm_license_id = (UBYTE*)CORE_MLock(p_dst_drm_license_id_info->tag);

                if(NULL != p_dst_drm_license_id)
                {
                    /* Copy from vgss acquired licence identifier to the casm cache */
                    memcpy(p_dst_drm_license_id,
                            p_src_drm_license_id,
                            p_src_drm_license_id_info->license_id_length);

                    p_dst_drm_license_id[p_src_drm_license_id_info->license_id_length] = '\0';

                    p_dst_drm_license_id_info->license_id_length = p_src_drm_license_id_info->license_id_length;

                    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_CopyLicenseIdentifier",
                            "SUCCESS: p_src_drm_license_id_info->license_id_length=%d p_dst_drm_license_id_info->license_id_length=%d",
                            p_src_drm_license_id_info->license_id_length, p_dst_drm_license_id_info->license_id_length));

                    status = OK;
                }
            }
        }
    }

    if(NULL != p_src_drm_license_id)
    {
        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_CopyLicenseIdentifier", "p_src_drm_license_id = %s",
                p_src_drm_license_id));

        CORE_MUnlock(p_src_drm_license_id_info->tag);
        p_src_drm_license_id = NULL;
    }

    if(NULL != p_dst_drm_license_id)
    {
        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_CopyLicenseIdentifier", "p_dst_drm_license_id = %s",
                p_dst_drm_license_id));

        CORE_MUnlock(p_dst_drm_license_id_info->tag);
        p_dst_drm_license_id = NULL;
    }

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGSS_CopyLicenseIdentifier", "Exit"));

    return status;
}


/*******************************************************************************
 *
 *  Function Name : VGSS_CADestroyLicenseIdentifier
 *  Description      : Destroy license identifier.
 *
 *  Parameters     : [IN] : p_drm_license_id - points to license identifier
 *
 *  Changes         : none
 *  Returns          : void
 *
 ******************************************************************************/
void VGSS_CASession_DestroyLicenseIdentifier(VG_SESSION_DRM_LICENSE_ID_INFO *p_drm_license_id_info)
{
    if((NULL != p_drm_license_id_info) && NULL != p_drm_license_id_info->tag)
    {
        CORE_MFree((HANDLE)p_drm_license_id_info->tag);

        p_drm_license_id_info->tag = NULL;

        p_drm_license_id_info->license_id_length = 0;
    }
}

/*******************************************************************************
 *
 *  Function Name : VGSS_CASession_GetLicenseIdentifierByXconnection
 *  Description      : Fetches license identifier.
 *
 *  Parameters     : [IN] : xconnection
 *                        [OUT] : p_drm_license_id_info
 *
 *  Changes         : none
 *  Returns          : STATUS
 *
 ******************************************************************************/
STATUS VGSS_CASession_GetLicenseIdentifierByXconnection(ULONG xconnection,
                                        VG_SESSION_DRM_LICENSE_ID_INFO *p_drm_license_id_info)
{
    STATUS status = NOT_OK;
    VG_SESSION *p_vg_session = NULL;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGSS_CASession_GetLicenseIdentifierByXconnection",
            "Entry"));

    p_vg_session = VGSS_CASession_GetSessionObjectByXconnection(xconnection);

    if((NULL != p_vg_session) && (NULL != p_drm_license_id_info))
    {
        *p_drm_license_id_info = p_vg_session->drm_license_id_info;

        status = OK;
    }

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGSS_CASession_GetLicenseIdentifierByXconnection",
            "Exit status = %d", status));

    return status;
}

#ifdef CASM_VGSS_DBG
/*******************************************************************************
 *
 *  Function Name : VGSS_CASession_DisplayObjects
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : Nothing.
 *
 ******************************************************************************/
void VGSS_CASession_DisplayObjects(void)
{
    VG_SESSION *temp;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_CASession_DisplayObjects", "Entry"));

    temp = f_ca_base_session_object;
    while(NULL != temp)
    {
        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_CASession_DisplayObjects",
            "object addr=0x%p temp->handle=%d\n",temp, temp->session_handle));
        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_CASession_DisplayObjects",
            "xconnection = %d session_state=%d", temp->xconnection, temp->session_state));

        temp = (VG_SESSION*)temp->next;
    }
    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_CASession_DisplayObjects", "Exit"));
}
#endif


#if defined (ENABLE_DEMUX_SHARING) && defined (ENABLE_MEDIA_GATEWAY)
/*******************************************************************************
 *
 *  Function Name : VGSS_CASession_GetNumberOfSharingSessions
 *  Description      : Returns the number of active vg sessions belong to group id
 *
 *  Parameters     : [IN]session_grp_id - to identify the session group id
 *  Changes         : none
 *  Returns          : ULONG
 *
 ******************************************************************************/
ULONG VGSS_CASession_GetNumberOfSharingSessions(ULONG session_grp_id)
{
    VG_SESSION *vg_session = NULL;
    ULONG   session_count = 0;

    /* VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
              "VGSS_CASession_GetNumberOfSharingSessions",
              "Entry demux_dev=%d", demux_dev)); */

    /* Search for the object with matching handle */
    vg_session = (VG_SESSION*)f_ca_base_session_object;

    while(NULL != vg_session)
    {
        if(session_grp_id == vg_session->session_grp_id)
        {
            session_count++;
        }
        vg_session = (VG_SESSION*)vg_session->next;
    }

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
              "VGSS_CASession_GetNumberOfSharingSessions",
              "session grp id =%lu session_count %u", session_grp_id, session_count));

    return session_count;
}
#endif
