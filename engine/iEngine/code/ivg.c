/*****************************************************************************
*  Copyright (c) 2000 - 2004 : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : iEngine
*  Task/Module Name : iVideoGuard
*  File Name        : ivg.c
*  Author           : Will Gibson
*  Creation Date    : 24/04/2005
*
*  Description      : iVideoGuard functionality
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.2  $$Author:   kavithap  $$Date:   Dec 26 2005 14:37:42  $
*
******************************************************************************/

#include <string.h>

#include "ieng_cfg.h"

#ifdef IVIDEOGUARD_SUPPORTED

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apitype.h"
#include "apiofs.h"
#include "cmi_cmm.h"
#include "ucos.h"
#include "api_ieng.h"
#include "apigui.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"
#include "ofs.h"

#include "api_util.h"
#include "n3t309.h"
#include "ivg_rm.h"

#include "coretask.h"
#include "apievent.h"
#include "iengevnt.h"
#include "iengtask.h"
#include "iengine.h"
#include "ivg.h"
#include "appsign.h"

#include "ssfapi.h"
#include "applog.h"
#include "itv_ivg.h"

#if (defined _DEBUG  || defined WIN32)
    #define IENG_DBG(params)   IENG_IVG_DBG(params)
#else
    #define IENG_DBG(params)
#endif

/* URL of iVG config object file that is relative to the start trigger URL */
#define IVG_CONFIG_OBJ_URL  ("NDS/iVGConfiguration")

/* Flags */
#define IVG_CO_UPDATE_NOTIFY_REQUESTED_MASK     (0x01)

/* CA query handle slot for keeping track of a request
   handle returned by the iVerifier for a CA query */
typedef struct
{
    ULONG handle;
    BOOLEAN bUsed;
} CA_QUERY_HANDLE_SLOT;

/* Stores all data associated with handling the iVG configuration object */
typedef struct
{
    MEMORY_TAG szUrlTag;                /* Memory tag for URL of config object */
    MEMORY_TAG dataTag;                 /* Memory tag for config object data */
    UBYTE appId[APP_ID_DESCRIPTOR_LEN]; /* Associated application ID */
    UBYTE flags;                        /* Flags */
} CONFIG_OBJECT;

static STATUS SetupCaQuerySlots(void);
static void FreeCaQuerySlots(void);
static void AttachConfigObject(CONFIG_OBJECT *co, UBYTE *data, ULONG size);
static void DetachConfigObject(CONFIG_OBJECT *co);
static STATUS OpenConfigObjectRequest(UBYTE *szUrl, OBJ_TAG *requestTag);
static void CloseConfigObjectRequest(OBJ_TAG request_tag);
static STATUS icoObjectUpdated(PL_OFS_MONITORED_OBJECT_UPDATED *pl);
static STATUS ProcessiCOFileAcquired(PL_OFS_OBJECT_ACQUIRED *pl);

/* OFS tag for config object request */
static OBJ_TAG f_coRequestTag = 0;

/* Tag for config object OFS update notifications */
static TAG f_coUpdateTag = 0;

/* Memory tag for config object data */
static MEMORY_TAG f_coDataTag = NULL;

/* CA query handle slots */
static CA_QUERY_HANDLE_SLOT *f_querySlots = NULL;


/*****************************************************************************
*
* Function Name : APIInitIvg
* Description   : Initialises iVideoGuard functionality within the iEngine and
*                 triggers the loading of the config object file.
*                 Called by the EPG after a EV_OFS_START_URL_TRIGGER event is
*                 received or for a stored trigger event just before
*                 interactive is started.
*
* Arguments     : IN: szStartUrl - Pointer to the start URL trigger string
*                                  for the start trigger event
* Modifies      :
* Returns       : OK if successful
*
*****************************************************************************/
STATUS APIInitIvg(UBYTE *szStartUrl)
{
    STATUS rc = ERROR;
    IENG_ENTRY_DBG(("APIInitIvg"));

    if ((szStartUrl != NULL) && (*szStartUrl != '\0'))
    {
        IENG_DBG(("APIInitIvg => start url = 0x%x\n", szStartUrl));
        IENG_DBG(("APIInitIvg => SettingUp CA query slots"));
        /* Setup the CA query slots */
        rc = SetupCaQuerySlots();

        if (rc == OK)
        {
            IENG_PL_INIT_IVG pl;
            IENG_DBG(("APIInitIvg => Allocating memory for storing the start URL string"));

            /* Allocate memory for storing the start URL string. The iEngine task will be
               freeing this memory later on receipt of the EV_IENG_INIT_IVG event. */
            rc = APIMemoryRequest(&pl.startUrlTag, NO_DISCARD, strlen((char *)szStartUrl) + 1);

            if (rc == OK)
            {
                UBYTE *szUrl;
                rc = APIMemoryLock(pl.startUrlTag, (void **)&szUrl);

                if (rc == OK)
                {
                    /* Copy the start URL string */
                    strcpy((char *)szUrl, (char *)szStartUrl);
                    APIMemoryUnlock(pl.startUrlTag);

                    /* Trigger the loading of the configuration object file by the
                       iEngine task */
                    IENG_DBG(("APIInitIvg => Triggering the loading of the configuration object"));
                    rc = OSQEasyPost(&pl,
                                     sizeof(pl),
                                     IENGINE_EV_QUEUE,
                                     OSGetTaskID(),
                                     IENGINE_TASK,
                                     EV_IENG_INIT_IVG);
                }
                /* Free the memory for the start URL string if there was a problem */
                if (rc != OK)
                {
                    IENG_DBG(("APIInitIvg => Freeing the memory for the start URL"));
                    APIMemoryRelease(&pl.startUrlTag);
                }
            }
            /* Free the CA query slots if there was a problem */
            if (rc != OK)
            {
                IENG_DBG(("APIInitIvg => Allocating memory for storing the start URL string failed"));
                IENG_DBG(("APIInitIvg => Freeing CA query slots"));
                FreeCaQuerySlots();
            }
        }
        else
        {
            IENG_DBG(("APIInitIvg => SettingUp CA query slots failed"));
        }
    }
    else
    {
        IENG_DBG(("APIInitIvg => (szStartUrl == NULL) || (*szStartUrl == '\0')"));
    }
    IENG_EXIT_DBG(("APIInitIvg"));
    return rc;
}

/*****************************************************************************
*
* Function Name : APICloseIvg
* Description   : Shutsdown iVideoGuard functionality within the iEngine. This
*                 frees all memory allocated for storage of CA query slots and
*                 triggers the process of detaching any currently attached
*                 config object.
*                 Called by the EPG either when interactive exits on error or
*                 if a service selection takes place.
*
* Arguments     :
* Modifies      :
* Returns       : OK if successful
*
*****************************************************************************/
STATUS APICloseIvg(void)
{
    STATUS rc;
    IENG_ENTRY_DBG(("APICloseIvg"));

    /* Free the CA query slots */
    IENG_DBG(("APICloseIvg => Freeing CA query slots"));
    FreeCaQuerySlots();

    /*APIUnloadHashfile();*/
    /* Trigger the detachment of any currently attached configuration
       object by the iEngine task */
    IENG_DBG(("APICloseIvg => Triggering the detachment of any currently attached configuration object"));
    rc = OSQEasyPost(NULL,
                     0,
                     IENGINE_EV_QUEUE,
                     OSGetTaskID(),
                     IENGINE_TASK,
                     EV_IENG_CLOSE_IVG);
    IENG_DBG(("APICloseIvg returning (%d)", rc));
    IENG_EXIT_DBG(("APICloseIvg"));
    return rc;
}

/*****************************************************************************
*
* Function Name : APIStoreCaQueryHandle
* Description   : Stores a record of a CA query handle.
*                 Called by an iTV engine after getting a handle from the
*                 iVerifier for a successful CA status query.
*
* Arguments     : IN: handle - CA query handle to store
* Modifies      : f_querySlots
* Returns       : OK if successful or ERROR otherwise
*
*****************************************************************************/
STATUS APIStoreCaQueryHandle(ULONG handle)
{
    STATUS rc = ERROR;
    IENG_ENTRY_DBG(("APIStoreCaQueryHandle"));

    if (f_querySlots != NULL)
    {
        UBYTE i;

        /* Search through our CA query slots until we find a free slot */
        for (i = 0; i < MAX_IVG_QUERY; i++)
        {
            if (!f_querySlots[i].bUsed)
            {
                /* Store the handle and mark this slot as used */
                f_querySlots[i].handle = handle;
                f_querySlots[i].bUsed = TRUE;

                rc = OK;
                break;
            }
        }
    }
    else
    {
        IENG_DBG(("APIStoreCaQueryHandle => CA_QUERY_HANDLE_SLOT is NULL"));
    }
    IENG_DBG(("APIStoreCaQueryHandle => handle = (%ld) returning status (%d)\n", handle, rc));
    IENG_EXIT_DBG(("APIStoreCaQueryHandle"));

    return rc;
}

/*****************************************************************************
*
* Function Name : APIClearCaQueryHandle
* Description   : Clears a record of a CA query handle.
*                 Called by an iTV engine after receiving a CA status event
*                 to determine whether the event was the result of issuing a
*                 CA status query (or whether it was the result of a change in
*                 the CA status for the current event).
*
* Arguments     : IN: handle - CA query handle to clear.
* Modifies      : f_querySlots
* Returns       : OK if the handle provided was the result of a CA status
*                 query or ERROR otherwise
*
*****************************************************************************/
STATUS APIClearCaQueryHandle(ULONG handle)
{
    STATUS rc = ERROR;
    IENG_ENTRY_DBG(("APIClearCaQueryHandle"));

    if (f_querySlots != NULL)
    {
        UBYTE i;

        /* Search through our CA query slots until we find a used slot */
        for (i = 0; i < MAX_IVG_QUERY; i++)
        {
            if (f_querySlots[i].bUsed)
            {
                /* Free this slot if its handle matches the handle provided */
                if (f_querySlots[i].handle == handle)
                {
                    f_querySlots[i].bUsed = FALSE;

                    rc = OK;
                    break;
                }
            }
        }
    }
    else
    {
        IENG_DBG(("APIClearCaQueryHandle => CA_QUERY_HANDLE_SLOT is NULL"));
    }

    IENG_DBG(("APIClearCaQueryHandle => handle = (%ld) returning status (%d)\n", handle, rc));
    IENG_EXIT_DBG(("APIClearCaQueryHandle"));

    return rc;
}

/*****************************************************************************
*
* Function Name : APIClearAllCaQueryHandles
* Description   : Clears all stored records of CA query handles.
*                 Called by an iTV engine on shutdown to ensure that all
*                 stored CA query handles are cleared.
*
* Arguments     :
* Modifies      : f_querySlots
* Returns       : OK if successful or ERROR otherwise
*
*****************************************************************************/
STATUS APIClearAllCaQueryHandles(void)
{
    STATUS rc = ERROR;
    IENG_ENTRY_DBG((" APIClearAllCaQueryHandles "));

    if (f_querySlots != NULL)
    {
        /* Clear all slot data */
        memset(f_querySlots, 0, sizeof(CA_QUERY_HANDLE_SLOT) * MAX_IVG_QUERY);

        rc = OK;
    }
    IENG_DBG((" APIClearAllCaQueryHandles returning (%d)\n", rc));
    IENG_EXIT_DBG((" APIClearAllCaQueryHandles "));

    return rc;
}

/*****************************************************************************
*
* Function Name : IEngineEvent_InitIvg
* Description   : Event handler for the EV_IENG_INIT_IVG event. This requests
*                 the config object file according to the start trigger URL
*                 string that was included in the event payload.
*
* Arguments     : IN: payload - Pointer to a EV_IENG_INIT_IVG event payload
* Modifies      : f_coDataTag
* Returns       :
*
*****************************************************************************/
void IEngineEvent_InitIvg(void *payload)
{
    STATUS status = OK;
    IENG_PL_INIT_IVG *pl = (IENG_PL_INIT_IVG *)payload;
    UBYTE temp_Urlbuffer[MAX_URL_LENGTH + 1] = { 0 };
    IENG_ENTRY_DBG(("IEngineEvent_InitIvg"));

    if (pl != NULL)
    {
        BOOLEAN bDetachCo = FALSE;

        /* If we have currently stored config object data */
        if (f_coDataTag != NULL)
        {
            /* Flag that we need to detach any currently attached config object file */
            IENG_DBG(("IEngineEvent_InitIvg => No need to allocate new memory for config object data => Need to deatch and reuse"));
            bDetachCo = TRUE;
        }
        /* Otherwise allocate memory for storing the config object data */
        else
        {
            IENG_DBG(("IEngineEvent_InitIvg => allocate memory for storing the config object data"));
            status = APIMemoryRequest(&f_coDataTag, NO_DISCARD, sizeof(CONFIG_OBJECT));
        }

        if (status == OK)
        {
            CONFIG_OBJECT *co;

            /* Lock memory for the config object data */
            IENG_DBG(("IEngineEvent_InitIvg => locking memory for storing the config object data"));
            status = APIMemoryLock(f_coDataTag, (void **)&co);

            if (status == OK)
            {
                UBYTE *szStartUrl;

                if (bDetachCo)
                {
                    IENG_DBG(("IEngineEvent_InitIvg => Detach any currently attached config object file"));
                    /* Detach any currently attached config object file */
                    DetachConfigObject(co);

                    IENG_DBG(("IEngineEvent_InitIvg => Close active config object file request"));
                    /* Close any active config object file request */
                    CloseConfigObjectRequest(f_coRequestTag);
                }

                IENG_DBG(("IEngineEvent_InitIvg => locking memory for start trigger URL string"));
                /* Lock memory for the start trigger URL string */
                status = APIMemoryLock(pl->startUrlTag, (void **)&szStartUrl);

                if (status == OK)
                {
                    /* Initialise all config object data */
                    memset(co, 0, sizeof(CONFIG_OBJECT));

                    /* Store the application ID */
                    APPMGRGetAppId(co->appId, szStartUrl);

                    /* Resolve the relative config object file URL against the start trigger URL */
                    APIResolveURL((UBYTE *)IVG_CONFIG_OBJ_URL, szStartUrl, temp_Urlbuffer);

                    IENG_DBG(("IEngineEvent_InitIvg => locking memory for storing the absolute config object file URL"));
                    /* Allocate memory for storing the absolute config object file URL */
                    status = APIMemoryRequest(&co->szUrlTag, NO_DISCARD, strlen((char *)temp_Urlbuffer) + 1);

                    if (status == OK)
                    {
                        UBYTE *szUrl;

                        IENG_DBG(("IEngineEvent_InitIvg => locking memory for absolute config object file URL"));
                        /* Lock memory for the absolute config object file URL */
                        status = APIMemoryLock(co->szUrlTag, (void **)&szUrl);

                        if (status == OK)
                        {
                            /* Copy the absolute config object file URL */
                            strcpy((char *)szUrl, (char *)temp_Urlbuffer);

                            IENG_DBG(("IEngineEvent_InitIvg => unlocking absolute config object file URL for later usage"));
                            /* Unlock the absolute config object file URL for use later */
                            APIMemoryUnlock(co->szUrlTag);

                            IENG_DBG(("IEngineEvent_InitIvg => Request for opening config object file"));
                            /* Request the config object file */
                            status = OpenConfigObjectRequest(temp_Urlbuffer, &f_coRequestTag);
                        }
                        /* Free memory for the absolute co URL if a problem occurred */
                        if (status != OK)
                        {
                            IENG_DBG(("IEngineEvent_InitIvg => locking memory for absolute config object file URL failed"));
                            APIMemoryRelease(&co->szUrlTag);
                        }
                    }
                    else
                    {
                        IENG_DBG(("IEngineEvent_InitIvg => locking memory for storing the absolute config object file URL failed"));
                }
                }
                else
                {
                    IENG_DBG(("IEngineEvent_InitIvg => locking memory for start trigger URL string failed"));
                }
                IENG_DBG(("IEngineEvent_InitIvg => Unlocking memory for the config object data"));
                /* Unlock memory for the config object data */
                 APIMemoryUnlock(f_coDataTag);
            }
            else
            {
                IENG_DBG(("IEngineEvent_InitIvg => locking memory for storing the config object data failed"));
        }
        }
        else
        {
            IENG_DBG(("IEngineEvent_InitIvg => allocate memory for storing the config object data failed"));
        }
        IENG_DBG(("IEngineEvent_InitIvg => Freeing memory for the start URL trigger"));
        /* Free memory for the start URL trigger */
        APIMemoryRelease(&pl->startUrlTag);
    }
    else
    {
        IENG_DBG(("IEngineEvent_InitIvg => payload null"));
    }
    IENG_DBG((" IEngineEvent_InitIvg returning (%d)\n", status));
    IENG_EXIT_DBG(("IEngineEvent_InitIvg"));
}

/*****************************************************************************
*
* Function Name : IEngineEvent_CloseIvg
* Description   : Event handler for the EV_IENG_CLOSE_IVG event. This detaches
*                 any currently attached config object file and frees all
*                 memory that was allocated for storing config object data.
*
* Arguments     :
* Modifies      :
* Returns       :
*
*****************************************************************************/
void IEngineEvent_CloseIvg(void)
{
    IENG_ENTRY_DBG((" IEngineEvent_CloseIvg "));
    /* If we have stored config object data */
    if (f_coDataTag != NULL)
    {
        CONFIG_OBJECT *co;

        /* Lock memory for the config object data */
        STATUS status = APIMemoryLock(f_coDataTag, (void **)&co);
		IENG_DBG((" IEngineEvent_CloseIvg => Locking memory for the config object data"));

        if (status == OK)
        {
            IENG_DBG((" IEngineEvent_CloseIvg => Detaching currently attached config object file"));
            /* Detach any currently attached config object file */
            DetachConfigObject(co);
        }
        else
        {
            IENG_DBG((" IEngineEvent_CloseIvg => Locking memory for the config object data failed"));
        }
        IENG_DBG((" IEngineEvent_CloseIvg => Freeing memory for the config object data"));
        /* Free memory for the config object data */
        APIMemoryRelease(&f_coDataTag);
    }
    else
    {
        IENG_DBG((" IEngineEvent_CloseIvg => no config objects"));
    }
    IENG_EXIT_DBG((" IEngineEvent_CloseIvg "));
}

/*****************************************************************************
*
* Function Name : IvgObjectAcquired
* Description   : Handles an OFS object acquired event.
*
* Arguments     : IN: pl - Pointer to the object acquired payload. This must
*                          never be set to NULL.
* Modifies      :
* Returns       : OK if the event was expected or ERROR otherwise
*
*****************************************************************************/
STATUS IvgObjectAcquired(PL_OFS_OBJECT_ACQUIRED *pl)
{
    STATUS rc = ERROR;
    IENG_ENTRY_DBG(("IvgObjectAcquired"));

    /* If we are expecting this event */
    if (pl->object_tag == f_coRequestTag)
    {

        IENG_DBG(("IvgObjectAcquired => IVG Config object acquired object_tag = 0x%08x,object_size = %d bytes\n", pl->object_tag, pl->object_size));

        rc = ProcessiCOFileAcquired(pl);

    }
    else
    {
#ifdef FEATURE_APPLICATION_SIGNING

        rc = APPSIGN_ProcessHashfileAcquired(pl);
        IENG_DBG(("IvgObjectAcquired => Appsign nds.hashfile Config object acquired object_tag = 0x%08x,object_size = %d bytes\n", pl->object_tag, pl->object_size));
#else
        IENG_DBG(("IvgObjectAcquired => Config object acquired object_tag = 0x%08x,object_size = %d bytes\n", pl->object_tag, pl->object_size));
#endif /*FEATURE_APPLICATION_SIGNING*/

    }
        IENG_DBG(("IvgObjectAcquired returning (%d) ",rc));
        IENG_EXIT_DBG(("IvgObjectAcquired"));

    return rc;
}

/*****************************************************************************
*
* Function Name : IvgObjectNotAcquired
* Description   : Handles an OFS object not acquired event.
*
* Arguments     : IN: pl - Pointer to the object not acquired payload. This
*                          must never be set to NULL.
* Modifies      : f_coDataTag
* Returns       : OK if the event was expected or ERROR otherwise
*
*****************************************************************************/
STATUS IvgObjectNotAcquired(PL_OFS_OBJECT_NOT_ACQUIRED *pl)
{
    STATUS rc = ERROR;
    IENG_ENTRY_DBG(("IvgObjectNotAcquired"));

    /* If this event was expected */
    if (pl->object_tag == f_coRequestTag)
    {
        IENG_DBG(("IvgObjectNotAcquired => Config object not acquired object_tag = 0x%08x\n", pl->object_tag));

        /* If we have stored config object data */
        if (f_coDataTag != NULL)
        {
            CONFIG_OBJECT *co;

            /* Lock memory for the config object data */
            STATUS status = APIMemoryLock(f_coDataTag, (void **)&co);
			IENG_DBG(("IvgObjectNotAcquired => Locking memory for the config object data"));

            if (status == OK)
            {
                IENG_DBG(("IvgObjectNotAcquired => Detaching currently attached config object file"));
                /* Detach any currently attached config object file */
                DetachConfigObject(co);

                IENG_DBG(("IvgObjectNotAcquired => Freeing memory for the config object data"));
                /* Free all memory for the config object data */
                APIMemoryRelease(&f_coDataTag);
            }
            else
            {
                IENG_DBG(("IvgObjectNotAcquired => Locking memory for the config object data failed"));
        }
        }
        IENG_DBG(("IvgObjectNotAcquired => Closing config object file request"));
        /* Close the config object file request */
        CloseConfigObjectRequest(f_coRequestTag);

        rc = OK;
    }
    else
    {
#ifdef FEATURE_APPLICATION_SIGNING
      rc = APPSIGN_HashfileNotAccquired(pl);
        IENG_DBG(("IvgObjectNotAcquired => AppSign HashFile not acquired object_tag = 0x%08x f_coRequestTag = 0x%08x", pl->object_tag, f_coRequestTag));
#else
        IENG_DBG(("IvgObjectNotAcquired => Config object not acquired object_tag = 0x%08x f_coRequestTag = 0x%08x", pl->object_tag, f_coRequestTag));
#endif /*FEATURE_APPLICATION_SIGNING*/
    }
    IENG_DBG(("IvgObjectNotAcquired returning status (%d)", rc));
    IENG_EXIT_DBG(("IvgObjectNotAcquired"));
    return rc;
}

/*****************************************************************************
*
* Function Name : IvgObjectUpdated
* Description   : Handles an OFS monitored object updated event.
*
* Arguments     : IN: pl - Pointer to the object updated payload. This must
*                          never be set to NULL.
* Modifies      :
* Returns       : OK if the event was expected or ERROR otherwise
*
*****************************************************************************/
STATUS IvgObjectUpdated(PL_OFS_MONITORED_OBJECT_UPDATED *pl)
{
    STATUS rc = ERROR;
    IENG_ENTRY_DBG(("IvgObjectUpdated"));

    /* If this event was expected */
    if (pl->tag == f_coUpdateTag)
    {
        rc = icoObjectUpdated(pl);
        IENG_DBG(("IvgObjectUpdated => (0x%x) iVG Config object updated", pl->tag));
    }
    else
    {

#ifdef FEATURE_APPLICATION_SIGNING
        rc = APPSIGN_HashfileObjectUpdated(pl);
        IENG_DBG(("IvgObjectUpdated => (0x%x) AppSign nds.hashfile object updated f_coUpdateTag = 0x%08x", pl->tag, f_coUpdateTag));
#else
        IENG_DBG(("IvgObjectUpdated => Config object updated object_tag = 0x%08x f_coRequestTag = 0x%08x", pl->tag, f_coRequestTag));
#endif /* OUTPUT_DEBUG_INFO */

    }

    IENG_EXIT_DBG(("IvgObjectUpdated"));
    return rc;
}
/*****************************************************************************
*
* Function Name : icoObjectUpdated
* Description   :
*
* Arguments     : IN:
*
* Modifies      :
* Returns       : OK if the event was expected or ERROR otherwise
*
*****************************************************************************/
static STATUS icoObjectUpdated(PL_OFS_MONITORED_OBJECT_UPDATED *pl)
{
    STATUS rc = OK;
    IENG_ENTRY_DBG(("icoObjectUpdated"));
    /* If we have stored config object data */
        if (f_coDataTag != NULL)
        {
            CONFIG_OBJECT *co;

            /* Lock memory for the config object data */
            STATUS status = APIMemoryLock(f_coDataTag, (void **)&co);
			IENG_DBG(("icoObjectUpdated => Locking memory for the config object data"));

            if (status == OK)
            {
                if (co->szUrlTag != NULL)
                {
                    UBYTE *szUrl;

                    IENG_DBG(("icoObjectUpdated => Locking memory for the config object file URL string"));
                    /* Lock memory for the config object file URL string */
                    status = APIMemoryLock(co->szUrlTag, (void **)&szUrl);

                    if (status == OK)
                    {
                        IENG_DBG(("icoObjectUpdated => icoObjectUpdated => Open a new config object file request"));
                        /* Open a new config object file request */
                        OpenConfigObjectRequest(szUrl, &f_coRequestTag);

                        IENG_DBG(("icoObjectUpdated => Unlocking memory for the config object file URL string"));
                        /* Unlock memory for the config object file URL string */
                        APIMemoryUnlock(co->szUrlTag);
                    }
                    else
                    {
                        IENG_DBG(("icoObjectUpdated => icoObjectUpdated => Locking memory for the config object file URL string failed"));
                }
                }
                IENG_DBG(("icoObjectUpdated => Unlocking memory for the config object data"));
                /* Unlock memory for the config object data */
                APIMemoryUnlock(f_coDataTag);
            }
            else
            {
                IENG_DBG(("icoObjectUpdated => Locking memory for the config object data failed"));
        }
        }
        else
        {
            IENG_DBG(("icoObjectUpdated => no config object data"));
        }
        IENG_EXIT_DBG(("icoObjectUpdated"));
        return rc;
    }

/*****************************************************************************
*
* Function Name : ProcessiCOFileAcquired
* Description   :
*
* Arguments     : IN:
*
* Modifies      :
* Returns       : OK if the event was expected or ERROR otherwise
*
*****************************************************************************/

/* Process ico File Acquisition */
static STATUS ProcessiCOFileAcquired(PL_OFS_OBJECT_ACQUIRED *pl)
{
    STATUS status = ERROR;
    IENG_ENTRY_DBG(("ProcessiCOFileAcquired"));
    if (pl->object_size != 0)
        {
            /* If we have stored config object data */
            if (f_coDataTag != NULL)
            {
                CONFIG_OBJECT *iCo;

                IENG_DBG(("ProcessiCOFileAcquired => Locking memory for config object data"));
                /* Lock memory for config object data */
                status = APIMemoryLock(f_coDataTag, (void **)&iCo);

                if (status == OK)
                {
                    IENG_DBG(("ProcessiCOFileAcquired => Attaching the config object file data"));
                    /* Attach the config object file data */
                    AttachConfigObject(iCo, pl->obj_ptr, pl->object_size);

                    IENG_DBG(("ProcessiCOFileAcquired => Unlocking memory for config object data for use later"));
                    /* Unlock memory for config object data for use later */
                    APIMemoryUnlock(f_coDataTag);
                }
                else
                {
                    IENG_DBG(("ProcessiCOFileAcquired => Locking memory for config object data failed"));
            }
        }
            else
            {
                IENG_DBG(("ProcessiCOFileAcquired => no config object data"));
            }
        }
        else
        {
            IENG_DBG(("ProcessiCOFileAcquired => pl->object_size == 0"));
        }
        IENG_DBG(("ProcessiCOFileAcquired => Closing the config object file request"));
        /* Close the config object file request */
        CloseConfigObjectRequest(f_coRequestTag);

        status = OK;

        IENG_EXIT_DBG(("ProcessiCOFileAcquired"));
        return status;
}

/*****************************************************************************
*
* Function Name : SetupCaQuerySlots
* Description   : Sets up the CA query slots that will be used to keep track
*                 of handles issued by the iVerifier in response to CA queries
*                 issued by an iTV engine.
*                 This will allocate memory for storage of the CA query slots
*                 if not already allocated.
*
* Arguments     :
* Modifies      : f_querySlots
* Returns       : OK if successful or ERROR otherwise
*
*****************************************************************************/
static STATUS SetupCaQuerySlots(void)
{
    STATUS rc = OK;
    IENG_ENTRY_DBG(("SetupCaQuerySlots"));

    if (f_querySlots == NULL)
    {
        size_t size = sizeof(CA_QUERY_HANDLE_SLOT) * MAX_IVG_QUERY;

        /* Allocate memory for storing all CA query slots */
        f_querySlots = IENG_MALLOC(size);

        if (f_querySlots != NULL)
        {
            /* Initialise all CA query slots */
            memset(f_querySlots, 0, size);
        }
        else
        {
            rc = ERROR;
        }
    }
    else
    {
        IENG_DBG(("SetupCaQuerySlots => CA_QUERY_HANDLE_SLOT is not null"));
    }
    IENG_EXIT_DBG(("SetupCaQuerySlots"));
    return rc;
}

/*****************************************************************************
*
* Function Name : FreeCaQuerySlots
* Description   : Frees all memory allocated for storing CA query slots
*
* Arguments     :
* Modifies      : f_querySlots
* Returns       :
*
*****************************************************************************/
static void FreeCaQuerySlots(void)
{
    IENG_ENTRY_DBG(("FreeCaQuerySlots"));
    if (f_querySlots != NULL)
    {
        IENG_FREE(f_querySlots);
        f_querySlots = NULL;
    }
    else
    {
        IENG_DBG(("FreeCaQuerySlots => CA_QUERY_HANDLE_SLOT is null"));
    }
    IENG_EXIT_DBG(("FreeCaQuerySlots"));
}

/*****************************************************************************
*
* Function Name : AttachConfigObject
* Description   : Attaches and stores a copy of data for a given config object
*                 file. If successful then update notifications will be
*                 requested for the config object file.
*
* Arguments     : IN: co   - Pointer to config object data. This must never
*                            be set to NULL.
*                 IN: data - Pointer to start of config object file data
*                 IN: size - Size of config object file data. This must never
*                            be set to 0.
* Modifies      : f_coUpdateTag
* Returns       :
*
*****************************************************************************/
static void AttachConfigObject(CONFIG_OBJECT *co, UBYTE *data, ULONG size)
{
    STATUS status;
    int ivgStatus;
    BOOLEAN bConfigChange = FALSE;
    IENG_ENTRY_DBG(("AttachConfigObject"));

    /* If we already have a copy of config object file data */
    if (co->dataTag != NULL)
    {
        /* Detach the config object data */
        ivgStatus =  iVGN_DetachResource(IVG_APPLICATION_SPECIFIC_ITEM, (char *)co->appId);

        IENG_DBG(("iVGN_DetachResource(%d, 0x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x) => %d\n",\
                                IVG_APPLICATION_SPECIFIC_ITEM,\
                                co->appId[0],\
                                co->appId[1],\
                                co->appId[2],\
                                co->appId[3],\
                                co->appId[4],\
                                co->appId[5],\
                                co->appId[6],\
                                co->appId[7],\
                                co->appId[8],\
                                co->appId[9],\
                                ivgStatus));

        /* Free memory for the config object data */
        APIMemoryRelease(&co->dataTag);

        /* Flag a CA configuration change */
        bConfigChange = TRUE;
    }

    /* Allocate memory for storing the supplied config object file data */
    status = APIMemoryRequest(&co->dataTag, NO_DISCARD, (size_t)size);

    if (status == OK)
    {
        UBYTE *ptr;

        /* Lock memory for the config object file data. This will need to remain
           locked for the duration that the data is attached to the iVerifier. */
        status = APIMemoryLock(co->dataTag, (void **)&ptr);

        if (status == OK)
        {
            /* Take a copy of the config object file data */
            memcpy(ptr, data, (size_t)size);

            /* Attach the data to the iVerifier */
            ivgStatus = iVGN_AttachResource(IVG_APPLICATION_SPECIFIC_ITEM, (char *)co->appId, (char *)ptr);

            IENG_DBG(("iVGN_AttachResource(%d, 0x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x, {0x%02x, 0x%02x, 0x%02x, 0x%02x ...}) => %d\n",\
                                    IVG_APPLICATION_SPECIFIC_ITEM,\
                                    co->appId[0],\
                                    co->appId[1],\
                                    co->appId[2],\
                                    co->appId[3],\
                                    co->appId[4],\
                                    co->appId[5],\
                                    co->appId[6],\
                                    co->appId[7],\
                                    co->appId[8],\
                                    co->appId[9],\
                                    ptr[0],\
                                    ptr[1],\
                                    ptr[2],\
                                    ptr[3],\
                                    ivgStatus));

            if (ivgStatus == IVG_RM_STATUS_OK)
            {
                if (bConfigChange)
                {
                    /* Send a CA configuration change notification */
                    OSQEasyPost(NULL, 0, APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_IVG_CONFIG_CHANGE);
                }
            }
            else
            {
                /* Free the config object data */
                APIMemoryRelease(&co->dataTag);
            }

            /* If update notifications have not yet been requested */
            if (!(co->flags & IVG_CO_UPDATE_NOTIFY_REQUESTED_MASK) && (co->szUrlTag != NULL))
            {
                UBYTE *szUrl;

                /* Lock memory for the config object file URL */
                status = APIMemoryLock(co->szUrlTag, (void **)&szUrl);

                if (status == OK)
                {
                    /* Request update notifications from the OFS for this URL */
                    status = OFSRequestStartMonitoringObject(szUrl, &f_coUpdateTag, IENGINE_EV_QUEUE);

                    if (status == OK)
                    {
                        /* Flag that update notifications have been requested */
                        co->flags |= IVG_CO_UPDATE_NOTIFY_REQUESTED_MASK;
                        IENG_DBG(("Started monitoring config object updates => object tag = (0x%08x)\n", f_coUpdateTag));
                    }
                    /* Unlock memory for the config object file URL */
                    APIMemoryUnlock(co->szUrlTag);
                }
            }
        }
    }
    else
    {
        IENG_DBG(("Failed to allocate memory for config object file data\n"));
    }
    IENG_EXIT_DBG(("AttachConfigObject"));
}

/*****************************************************************************
*
* Function Name : DetachConfigObject
* Description   : Detaches any frees memory for any currently attached config
*                 object file data. This will also cancel update notifications
*                 and free memory for any stored config object file URL.
*
* Arguments     : IN: co - Pointer to config object data. This must never be
*                          set to NULL.
* Modifies      :
* Returns       :
*
*****************************************************************************/
static void DetachConfigObject(CONFIG_OBJECT *co)
{
    IENG_ENTRY_DBG(("DetachConfigObject"));
    /* If we have a copy of config object file data */
    if (co->dataTag != NULL)
    {
        /* Detach the config object data */
        int ivgStatus = IVG_RM_STATUS_OK;
        ivgStatus = iVGN_DetachResource(IVG_APPLICATION_SPECIFIC_ITEM, (char *)co->appId);

        IENG_DBG(("iVGN_DetachResource(%d, 0x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x) => %d\n",\
                                IVG_APPLICATION_SPECIFIC_ITEM,\
                                co->appId[0],\
                                co->appId[1],\
                                co->appId[2],\
                                co->appId[3],\
                                co->appId[4],\
                                co->appId[5],\
                                co->appId[6],\
                                co->appId[7],\
                                co->appId[8],\
                                co->appId[9],\
                                ivgStatus));

        /* Free memory for the config object data */
        APIMemoryRelease(&co->dataTag);
    }

    /* Stop monitoring updates for the config object */
    if (co->flags & IVG_CO_UPDATE_NOTIFY_REQUESTED_MASK)
    {
        OFSRequestStopMonitoringObject(f_coUpdateTag);
        co->flags &= ~IVG_CO_UPDATE_NOTIFY_REQUESTED_MASK;

        IENG_DBG(("Stopping monitoring config object updates => object_tag = (0x%08x)\n", f_coUpdateTag));
    }

    /* Free memory for the stored config object file URL */
    if (co->szUrlTag != NULL)
    {
        APIMemoryRelease(&co->szUrlTag);
    }
    IENG_EXIT_DBG(("DetachConfigObject"));
}

/*****************************************************************************
*
* Function Name : OpenConfigObjectRequest
* Description   : Opens a request for the config object file from the OFS
*
* Arguments     : IN: szUrl      - Pointer to a URL string that identifies
*                                  the config object file. This must never be
*                                  set to NULL.
*                 IN: requestTag - Pointer to location to store the OFS tag
*                                  for a successful request. This must never
*                                  be set to NULL.
* Modifies      :
* Returns       : OK if successful
*
*****************************************************************************/
static STATUS OpenConfigObjectRequest(UBYTE *szUrl, OBJ_TAG *requestTag)
{
    STATUS rc = ERROR;
    IENG_ENTRY_DBG(("OpenConfigObjectRequest"));
    IENG_DBG(("Requesting open config object: url = \"0x%x\" requested_tag = (0x%08x)\n", szUrl, *requestTag));
    rc = OFSOpen(szUrl, (UBYTE *)"r", 0, requestTag, IENGINE_EV_QUEUE);
    IENG_EXIT_DBG(("OpenConfigObjectRequest"));
    return rc;
}

/*****************************************************************************
*
* Function Name : CloseConfigObjectRequest
* Description   : Closes any open request for the config object file from the
*                 OFS.
*
* Arguments     :
* Modifies      : f_coRequestTag
* Returns       :
*
*****************************************************************************/
static void CloseConfigObjectRequest(OBJ_TAG request_tag)
{
    IENG_ENTRY_DBG(("CloseConfigObjectRequest"));
    /* If we have an open OFS request for the config object file */
    if (request_tag != 0)
    {
        IENG_DBG(("Closing config object request => request_tag = (0x%08x)\n", request_tag));

        /* Close the request and clear the request handle */
        OFSClose(request_tag);
        request_tag = 0;
        f_coRequestTag =0;
    }
    IENG_EXIT_DBG(("CloseConfigObjectRequest"));
}

/*****************************************************************************
*
* Function Name : APIFindCaQueryHandle
* Description   : Search for iVG handle
*
* Arguments     : IN: reqHandle - Pass the request handle to query.
* Returns       : TRUE if the iVG handle is found and in use.
*                 FALSE If handle not found.
*
*****************************************************************************/
BOOLEAN APIFindCaQueryHandle(ULONG reqHandle)
{
    int i = 0;
    BOOLEAN retval = FALSE;
    IENG_ENTRY_DBG(("APIFindCaQueryHandle"));
    if(f_querySlots != NULL)
    {
        for(i = 0; i < MAX_IVG_QUERY; i++)
        {
            if((f_querySlots[i].bUsed ) && (reqHandle == f_querySlots[i].handle))  /*For iECM no need to query for IVG_SERVICE_REFERENCE and IVG_STREAM_REFERENCE*/
            {
                retval = TRUE;
                break;
            }
            else
            {
                continue;
            }
        }
    }
    else
    {
#ifdef OUTPUT_DEBUG_INFO
        IEngine_OutputDebugInfo("iVG request handle is NULL.\n");
#endif
    }
    IENG_EXIT_DBG(("APIFindCaQueryHandle"));
    return retval;
}

#if defined(DEBUG) || defined(_DEBUG) || defined(WIN32) || defined (ENABLE_FAST_DEBUG_TRACES)

/*****************************************************************************
*
* Function Name : APIConvertiVGErrorCodeToString
* Description   : Converts an iVG status code into a suitable string
*                 representation
*
* Parameters    : code - iVG status code
* Changes       :
* Returns       : String representation of error code
*
*****************************************************************************/
char *APIConvertiVGErrorCodeToString(int code)
{
    char *p;

    switch(code)
    {
        case IVG_STATUS_OK:
            p = "IVG_STATUS_OK";
            break;
        case IVG_STATUS_ACTION_FAILED:
            p = "IVG_STATUS_ACTION_FAILED";
            break;
        case IVG_STATUS_INVALID_PARAMETERS:
            p = "IVG_STATUS_INVALID_PARAMETERS";
            break;
        case IVG_STATUS_INSUFFICIENT_BUFFER_SIZE:
            p = "IVG_STATUS_INSUFFICIENT_BUFFER_SIZE";
            break;
        case IVG_STATUS_INFO_NOT_AVAILABLE:
            p = "IVG_STATUS_INFO_NOT_AVAILABLE";
            break;
        case IVG_STATUS_ACCESS_DENIED:
            p = "IVG_STATUS_ACCESS_DENIED";
            break;
        case IVG_STATUS_INVALID_PIN:
            p = "IVG_STATUS_INVALID_PIN";
            break;
        case IVG_INVALID_MAIL_MESSAGE_NUMBER:
            p = "IVG_INVALID_MAIL_MESSAGE_NUMBER";
            break;
        case IVG_INSUFFICIENT_BUFFER:
            p = "IVG_INSUFFICIENT_BUFFER";
            break;
        case IVG_INVALID_EMAIL_STATUS_HANDLE:
            p = "IVG_INVALID_EMAIL_STATUS_HANDLE";
            break;
        case IVG_UNDELETABLE_EMAIL:
            p = "IVG_UNDELETABLE_EMAIL";
            break;
        case IVG_BMAIL_DATABASE_LOCKED:
            p = "IVG_BMAIL_DATABASE_LOCKED";
            break;
        case IVG_STATUS_INVALID_USER_ID:
            p = "IVG_STATUS_INVALID_USER_ID";
            break;
        case IVG_STATUS_INVALID_FLAGS:
            p = "IVG_STATUS_INVALID_FLAGS";
            break;
        case IVG_STATUS_NO_CONFIG_OBJECT:
            p = "IVG_STATUS_NO_CONFIG_OBJECT:";
            break;
        case IVG_STATUS_DATA_NOT_FOUND:
            p = "IVG_STATUS_DATA_NOT_FOUND";
            break;
        case IVG_STATUS_AMBIGUOUS_URI:
            p = "IVG_STATUS_AMBIGUOUS_URI";
            break;
        default:
            p = "Unknown status code";
            break;
    }
    return(p);
}

/*****************************************************************************
*
* Function Name : APIConvertSSFAPIErrorCodeToString
* Description   : Converts an SSF API status code into a suitable string
*                 representation
*
* Parameters    : code - SSF API status code
* Changes       :
* Returns       : String representation of error code
*
*****************************************************************************/
char *APIConvertSSFAPIErrorCodeToString(int code)
{
    char *p;

    switch(code)
    {
        case SSFAPI_OK:
            p = "SSFAPI_OK";
            break;
        case SSFAPI_MEDIA_IS_NOT_SUPPORTED:
            p = "SSFAPI_MEDIA_IS_NOT_SUPPORTED";
            break;
        case SSFAPI_OUT_OF_RESOURCES:
            p = "SSFAPI_OUT_OF_RESOURCES";
            break;
        case SSFAPI_BAD_CERTIFICATE:
            p = "SSFAPI_BAD_CERTIFICATE";
            break;
        case SSFAPI_INVALID_ENCRYPTION_KEY:
            p = "SSFAPI_INVALID_ENCRYPTION_KEY";
            break;
        case SSFAPI_INSUFFICIENT_RIGHTS:
            p = "SSFAPI_INSUFFICIENT_RIGHTS";
            break;
        case SSFAPI_FILE_ALREADY_EXISTS:
            p = "SSFAPI_FILE_ALREADY_EXISTS";
            break;
        case SSFAPI_FILE_IS_ALREADY_OPENED:
            p = "SSFAPI_FILE_IS_ALREADY_OPENED";
            break;
        case SSFAPI_FILE_NOT_FOUND:
            p = "SSFAPI_FILE_NOT_FOUND";
            break;
        case SSFAPI_BAD_ARGUMENT:
            p = "SSFAPI_BAD_ARGUMENT";
            break;
        case SSFAPI_ERROR:
            p = "SSFAPI_ERROR";
            break;
        case SSFAPI_MEDIA_BUSY:
            p = "SSFAPI_MEDIA_BUSY";
            break;
        default:
            p = "Unknown status code";
            break;
    }
    return(p);
}

/*****************************************************************************
*
* Function Name : APIConvertiVGErrorCodeToString
* Description   : Converts an iVG status code into a suitable string
*                 representation
*
* Parameters    : code - iVG status code
* Changes       :
* Returns       : String representation of error code
*
*****************************************************************************/
char *APIConvertiVGPropertyToString(int code)
{
    char *p;

    switch(code)
    {
        case IVG_PROPERTY_CARD_ID:
            p = "IVG_PROPERTY_CARD_ID";
            break;
        case IVG_PROPERTY_SUBSCRIBER_ID:
            p = "IVG_PROPERTY_SUBSCRIBER_ID";
            break;
        case IVG_PROPERTY_ZIPCODE:
            p = "IVG_PROPERTY_ZIPCODE";
            break;
        case IVG_PROPERTY_COUNTRY_CODE:
            p = "IVG_PROPERTY_COUNTRY_CODE";
            break;
        case IVG_PROPERTY_REGION_BITS:
            p = "IVG_PROPERTY_REGION_BITS";
            break;
        case IVG_PROPERTY_RATING_LEVEL:
            p = "IVG_PROPERTY_RATING_LEVEL";
            break;
        case IVG_PROPERTY_CARD_ID_CHECK_DIGIT:
            p = "IVG_PROPERTY_CARD_ID_CHECK_DIGIT";
            break;
        case IVG_PROPERTY_SPENDING_LIMIT:
            p = "IVG_PROPERTY_SPENDING_LIMIT";
            break;
        case IVG_PROPERTY_STB_ID:
            p = "IVG_PROPERTY_STB_ID";
            break;
        case IVG_PROPERTY_LOCK_STATUS:
            p = "IVG_PROPERTY_LOCK_STATUS";
            break;
        case IVG_PROPERTY_CAS_ID:
            p = "IVG_PROPERTY_CAS_ID";
            break;
        case IVG_PROPERTY_CURRENCY:
            p = "IVG_PROPERTY_CURRENCY";
            break;
        case IVG_PROPERTY_CARD_STATUS:
            p = "IVG_PROPERTY_CARD_STATUS";
            break;
        case IVG_PROPERTY_VERIFIER_VERSION_STRING:
            p = "IVG_PROPERTY_VERIFIER_VERSION_STRING";
            break;
        case IVG_PROPERTY_SI_FILTER:
            p = "IVG_PROPERTY_SI_FILTER:";
            break;
        case IVG_PROPERTY_XTV_SUBSCRIBER:
            p = "IVG_PROPERTY_XTV_SUBSCRIBER";
            break;
        default:
            p = "Unknown status code";
            break;
    }
    return(p);
}
#endif /*#if defined(DEBUG) || defined(_DEBUG)  || defined(WIN32) || defined(ENABLE_FAST_DEBUG_TRACES) */

#else /* IVIDEOGUARD_SUPPORTED */

/* Keep the build machine happy */
static int ivg_dummy = 0;

#endif /* IVIDEOGUARD_SUPPORTED */
