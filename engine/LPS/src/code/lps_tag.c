/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file lps_tag.c
 *  \brief LPS TAG
 *
 *  This module is responsible for providing Folder Feature interface
 *
 *  \see lpsapi_tag.h
 *  \see lps_tag.h
 *
 *  $$Author: $
 */
/*******************************************************************************
 *                            File Header includes                             *
 *******************************************************************************/
#include <time.h>
#include "string.h"
#include "type.h"
#include "device.h"

/* XTV specific headers */
#include "xtv1_037.h"
#include "xtvtypes.h"
#include "xsignup.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apicontext.h"
#include "apisienq.h"
#include "apidbm.h"
#include "api_ffs.h"
#include "coredbg.h"
#include "apixdbg.h"
#include "locator.h"
#include "service_common.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* LPS */
#include "lpsapi_init.h"
#include "lpsapi_tag.h"
#include "lpsapi_common.h"
#include "lpsapi_book.h"
#include "lps_init.h"
#include "lps_tag.h"
#include "lps_debug.h"
#include "lps_util.h"
#include "lps_xctlgser.h"
#include "xwrap_tag.h"
#include "dvr_tag.h"

/*******************************************************************************
 *                               Defines                                       *
 *******************************************************************************/

/*Handles opened */
#define GENERAL_TAG_VIEW_HANDLE "GeneralHandle"
#define FILTERED_TAG_HANDLE "FilteredHandle"

/*******************************************************************************
 *                            Strutures Definiions                             *
 *******************************************************************************/
/*The filter properties of the filtered tag handle*/
typedef struct _FILTERED_TAG_PROPERTIES
{
    ULONG handle;
    XTAG_FILTER_FUNC_TYPE tag_type;
    XTAG_SORT_FUNC_TYPE sort_type;
}FILTERED_TAG_PROPERTIES;

typedef struct _FOLDER_INFO
{
    BOOLEAN  is_locked;
    UBYTE folder_name[XTAG_MAX_TAG_NAME_LENGTH];
} FOLDER_INFO;

/*******************************************************************************
 *                            Static Variables                                 *
 *******************************************************************************/

static ULONG f_tag_view_handle = 0;
static FILTERED_TAG_PROPERTIES f_filtered_tag_view_handle;

/*******************************************************************************
 *                        Local Function Prototypes                            *
 *******************************************************************************/

static void GetFilterPropeties(_in_ XTVTAG_FILTER_TYPE filter, _in_ XTVTAG_SORT_ORDER order,
    _in_ XTVTAG_SORT_TYPE type, _out_ XTAG_SORT_FUNC_TYPE* xtag_sort,
    _out_ XTAG_FILTER_FUNC_TYPE* xtag_filter);

static ULONG GetFilteredHandle(_in_ XTAG_FILTER_FUNC_TYPE x_tag_type,
    _in_ XTAG_SORT_FUNC_TYPE x_filter);

static ULONG GetViewHandle(_in_ XTAG_FILTER_FUNC_TYPE x_tag_type,
    _in_ XTAG_SORT_FUNC_TYPE x_filter);

static STATUS GetFolderProperties(_in_out_ FOLDER_CONTENT_INFO* folder_property);

static BOOLEAN IsHandleValid (_in_ ULONG handle);

static BOOLEAN IsNameDuplicate(_in_ const UBYTE* name);

static STATUS InitialiseDefaultFolders(void);

static STATUS InitialiseViews(void);

/*******************************************************************************
 *                  External API Definitions                                   *
 *******************************************************************************/
STATUS LPS_API_XtvTagCreateContentCollection( _in_out_ FOLDER_CONTENT_INFO* folder_info)
{
    STATUS status = OK;
    XSTATUS xstat = XSTATUS_OK;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " LPS_API_XtvTagCreateContentCollection ", "Entry"));
    LPS_MUTEX_LOCK;

    if (folder_info != NULL)
    {
        folder_info->tag_view_handle = f_tag_view_handle;
        if (TRUE == IsHandleValid(f_tag_view_handle))
        {
            if (FALSE == IsNameDuplicate(folder_info->folder_name))
            {
                xstat = XWRAP_TAG_AddItem((XTAG_VIEW_HANDLE)(folder_info->tag_view_handle), &folder_info->tag_id);
                if (xstat == XTAG_ERR_DB_FULL)
                {
                    status = XTAG_FULL;
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XtvTagCreateContentCollection ",
                        "- DB is full "));
                }
                else if (xstat == XSTATUS_OK)
                {
                    xstat |= XWRAP_TAG_SetPropString((XTAG_VIEW_HANDLE)(folder_info->tag_view_handle),
                                folder_info->tag_id, E_XTAG_PROP_TAGNAME, (XSTRING)(&folder_info->folder_name));
                    xstat |= XWRAP_TAG_SetPropBool((XTAG_VIEW_HANDLE)(folder_info->tag_view_handle),
                                folder_info->tag_id, E_XTAG_PROP_PROPOGATE_LOCK, folder_info->is_locked);
                    xstat |= XWRAP_TAG_GetPropNumberLong((XTAG_VIEW_HANDLE)(folder_info->tag_view_handle),
                                folder_info->tag_id, E_XTAG_PROP_CREATION_TIME, &folder_info->creation_time);
                }
                if (xstat != XSTATUS_OK)
                {
                    status = ERROR;
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XtvTagCreateContentCollection ",
                        "- setting properties failed "));
                }
            }
            else
            {
                status = DUPLICATE_NAME;
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XtvTagCreateContentCollection ",
                    "- DUPLICATE_NAME "));
            }
        }
        else
        {
            status = ERROR;
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XtvTagCreateContentCollection ",
            "- invalid handle "));
        }
    }
    else
    {
        status = ERROR;
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XtvTagCreateContentCollection ",
            "- null parameter "));
    }

    LPS_MUTEX_UNLOCK;
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XtvTagCreateContentCollection ",
        "returns %d ", status));
    return status;
}

STATUS LPS_API_XtvTagUpdateFolderProperty( _in_ FOLDER_CONTENT_INFO* folder_property,
    _in_ XTVTAG_PROPERTY_MASK mask)
{
    STATUS status = OK;
    XSTATUS xstat = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " LPS_API_XtvTagUpdateFolderProperty", "Entry"));
    LPS_MUTEX_LOCK;

    if (folder_property == NULL)
    {
        status = ERROR;
    }
    else
    {
        folder_property->tag_view_handle = f_tag_view_handle;
        if ((mask & PROPERTY_MASK_NAME) == PROPERTY_MASK_NAME)
        {
            if (FALSE == IsNameDuplicate(folder_property->folder_name))
            {
               xstat = XWRAP_TAG_SetPropString((XTAG_VIEW_HANDLE)(folder_property->tag_view_handle),
                        folder_property->tag_id, E_XTAG_PROP_TAGNAME, (XSTRING)(&folder_property->folder_name));
            }
            else
            {
                 status = DUPLICATE_NAME;
            }
        }

        if ((mask & PROPERTY_MASK_LOCK) == PROPERTY_MASK_LOCK)
        {
           xstat = XWRAP_TAG_SetPropBool((XTAG_VIEW_HANDLE)(folder_property->tag_view_handle), folder_property->tag_id,
                    E_XTAG_PROP_PROPOGATE_LOCK, folder_property->is_locked);
        }

        if ((mask & PROPERTY_MASK_GROUP) == PROPERTY_MASK_GROUP)
        {
        /*TBD    XTAG_SetPropString(folder_property->tag_view_handle,folder_property->tag_id,
                E_XTAG_PROP_AUTOTAG_ENABLED, folder_property->);*/
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XtvTagUpdateFolderProperty ",
                "PROPERTY_MASK_GROUP not supported now "));
        }

        if (xstat != XSTATUS_OK)
        {
            status = ERROR;
        }
    }

    LPS_MUTEX_UNLOCK;
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XtvTagUpdateFolderProperty ",
        "returns %d ", status));
    return status;
}

STATUS LPS_API_XtvTagGetSizeOfFolder( _in_ USHORT tag_id, _out_ ULONG* size)
{
    STATUS status = ERROR;
    XCATHANDLE catalog_handle = 0;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " LPS_API_XtvTagGetSizeOfFolder", "Entry"));
    LPS_MUTEX_LOCK;

    if (size != NULL)
    {
        catalog_handle = LPSXCTLGSER_GetXTVFilterCatalogHandle();
        do
        {
            status = LPSXCTLGSER_SetXTVCatalogFilterAndSort(catalog_handle,
                        E_XFILTER_DISPLAY_EVENTS_IN_TAG, E_XSORT_NONE);
            if (status != OK)
            {
                break;
            }
            status = LPSXCTLGSER_SetFilterData(catalog_handle, (XULONG)tag_id);
            if (status != OK)
            {
                break;
            }
            status = LPSXCTLGSER_GetXTVEventListSize(catalog_handle, size);

        }while(0);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XtvTagGetSizeOfFolder ",
            "size %d ", *size));
    }

    LPS_MUTEX_UNLOCK;
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XtvTagGetSizeOfFolder ",
        "returns %d ", status));
    return status;
}

STATUS LPS_API_XtvTagGetElementAtIndex ( _in_ USHORT tag_id, _in_ ULONG indx,
    _out_ LOCATOR *event_locator)
{
    STATUS status = OK;
    XSTATUS xstat = XSTATUS_OK;
    ULONG size = 0;
    XCATHANDLE catalog_handle = 0;
    XPROGHANDLE program_handle = 0;
    BOOLEAN retvalue = FALSE;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " LPS_API_XtvTagGetElementAtIndex", "Entry"));
    LPS_MUTEX_LOCK;

    if (event_locator == NULL)
    {
        status = ERROR;
    }
    else
    {
        catalog_handle = LPSXCTLGSER_GetXTVFilterCatalogHandle();
        do
        {
            xstat = LPSXCTLGSER_SetXTVCatalogFilterAndSort(catalog_handle,
                        E_XFILTER_DISPLAY_EVENTS_IN_TAG, E_XSORT_NONE);
            if (xstat != XSTATUS_OK)
            {
                break;
            }
            xstat = LPSXCTLGSER_SetFilterData(catalog_handle, (XULONG)tag_id);
            if (xstat != XSTATUS_OK)
            {
                break;
            }
            xstat = LPSXCTLGSER_GetXTVEventListSize(catalog_handle, &size);

        }while(0);

        if ((indx < size) && (xstat == XSTATUS_OK))
        {
            xstat = LPSXCTLGSER_GetXTVEventListIndexedProgramHandler(catalog_handle,
                        indx, &program_handle);
            if (xstat == XSTATUS_OK)
            {
                xstat = LPSTAG_IsEventTaggedToFolder(catalog_handle, program_handle,
                        tag_id, (XBOOL*)&retvalue);
            }
            if ((xstat == XSTATUS_OK) && (retvalue == TRUE))
            {
                xstat = LPSXCTLGSER_GetXTVEventLocator(catalog_handle, program_handle,
                            event_locator);
            }

        }
        else
        {
            status = ERROR;
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XtvTagGetElementAtIndex ",
                "- index is greater than size or error while getting data"));
        }
    }

    if (xstat != XSTATUS_OK)
    {
        status = ERROR;
    }

    LPS_MUTEX_UNLOCK;
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XtvTagGetElementAtIndex ",
        "returns %d ", status));
    return status;
}

STATUS LPS_API_XtvTagGetNumberOfFolders( _in_ XTVTAG_FILTER_TYPE filter_type,
    _in_ XTVTAG_SORT_TYPE sort_type , _in_ XTVTAG_SORT_ORDER sort_order,
    _out_ ULONG* size)
{
    STATUS status = OK;
    XSTATUS xstat = XSTATUS_OK;
    XTAG_SORT_FUNC_TYPE x_filter = 0;
    XTAG_FILTER_FUNC_TYPE x_tag_type = 0;
    ULONG view_handle = 0;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " LPS_API_XtvTagGetNumberOfFolders", "Entry"));
    LPS_MUTEX_LOCK;

    if (size == NULL)
    {
        status = ERROR;
    }
    else
    {
        GetFilterPropeties(filter_type, sort_order, sort_type, &x_filter, &x_tag_type);

        view_handle = GetViewHandle(x_tag_type, x_filter);
        if (TRUE == IsHandleValid(view_handle))
        {
            xstat = XWRAP_TAG_GetNumItems((XTAG_VIEW_HANDLE)view_handle, (XUSHORT *)size);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XtvTagGetNumberOfFolders ",
                "- size %d", *size));
        }
        else
        {
            status = ERROR;
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XtvTagGetNumberOfFolders ",
                "- invalid handle"));
        }
    }
    if (xstat != XSTATUS_OK)
    {
        status = ERROR;
    }

    LPS_MUTEX_UNLOCK;
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XtvTagGetNumberOfFolders ",
        "returns %d ", status));
    return status;
}

STATUS LPS_API_XtvTagGetFolderPropertiesAtIndex(_in_ ULONG indx,
    _in_ XTVTAG_FILTER_TYPE filter_type, _in_ XTVTAG_SORT_TYPE sort_type,
    _in_ XTVTAG_SORT_ORDER sort_order, _in_out_ FOLDER_CONTENT_INFO* folder_info)
{
    STATUS status = OK;
    XSTATUS xstat = XSTATUS_OK;
    ULONG view_handle = 0;
    XTAG_SORT_FUNC_TYPE x_filter = 0;
    XTAG_FILTER_FUNC_TYPE x_tag_type = 0;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " LPS_API_XtvTagGetFolderPropertiesAtIndex", "Entry"));
    LPS_MUTEX_LOCK;

    if (folder_info == NULL)
    {
        status = ERROR;
    }
    else
    {
        GetFilterPropeties(filter_type, sort_order, sort_type, &x_filter, &x_tag_type);

        view_handle = GetViewHandle(x_tag_type, x_filter);
        if (TRUE == IsHandleValid(view_handle))
        {
            xstat = XWRAP_TAG_GetItem((XTAG_VIEW_HANDLE)view_handle,indx, &folder_info->tag_id);
            if (xstat == XSTATUS_OK)
            {
                folder_info->tag_view_handle = view_handle;
                status = GetFolderProperties(folder_info);
            }
            else
            {
                status = ERROR;
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XtvTagGetFolderPropertiesAtIndex ",
                    "- failed to get item"));
            }
        }
        else
        {
            status = ERROR;
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XtvTagGetFolderPropertiesAtIndex ",
                "- invalid handle"));
        }
    }

    LPS_MUTEX_UNLOCK;
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XtvTagGetFolderPropertiesAtIndex ",
        "returns %d ", status));
    return status;
}

STATUS LPS_API_XtvTagAddEventToCollection(_in_ USHORT tag,_in_ LOCATOR event_locator)
{
    STATUS status = OK;
    XSTATUS xstat = XSTATUS_OK;
    XCATHANDLE catalog_handle = 0;
    XPROGHANDLE program_handle = 0;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " LPS_API_XtvTagAddEventToCollection", "Entry"));
    LPS_MUTEX_LOCK;

    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    status = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, &event_locator,
                &program_handle);
    if (status == OK)
    {
        xstat = XWRAP_TAG_TagEvent(tag,catalog_handle,program_handle);
    }
    if (xstat != XSTATUS_OK)
    {
        status = ERROR;
    }

    LPS_MUTEX_UNLOCK;
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XtvTagAddEventToCollection ",
        "returns %d ", status));
    return status;
}

BOOLEAN LPS_API_XtvTagIsEventInFolder(_in_ USHORT id,_in_ LOCATOR* event_locator)
{
    XSTATUS xstat = XSTATUS_OK;
    XCATHANDLE catalog_handle = 0;
    XPROGHANDLE program_handle = 0;
    BOOLEAN retvalue = FALSE;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " LPS_API_XtvTagIsEventInFolder", "Entry"));
    LPS_MUTEX_LOCK;

    if (event_locator != NULL)
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        xstat = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, event_locator,
                &program_handle);

        if (xstat == OK)
        {
            xstat = LPSTAG_IsEventTaggedToFolder(catalog_handle, program_handle,
                    id, (XBOOL*)&retvalue);
        }
    }

    LPS_MUTEX_UNLOCK;
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XtvTagIsEventInFolder ",
        "returns %d \n", retvalue));
    return retvalue;
}

BOOLEAN LPS_API_XtvTagRemoveEventFromCollection(_in_ USHORT id, _in_ LOCATOR* event_locator)
{
    BOOLEAN retValue = FALSE;
    XSTATUS xstat = XSTATUS_ERROR;
    XCATHANDLE catalog_handle = 0;
    XPROGHANDLE program_handle = 0;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " LPS_API_XtvTagRemoveEventFromCollection", "Entry"));
    LPS_MUTEX_LOCK;

    if (event_locator != NULL)
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        xstat = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, event_locator,
                &program_handle);
        if (xstat == XSTATUS_OK)
        {
            xstat = XWRAP_TAG_UntagEvent(id, catalog_handle, program_handle);
        }
    }
    if (xstat == XSTATUS_OK)
    {
        retValue = TRUE;
    }

    LPS_MUTEX_UNLOCK;
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XtvTagRemoveEventFromCollection ",
        "returns %d \n", retValue));
    return retValue;

}

BOOLEAN LPS_API_XtvTagRemoveAllElements(_in_ USHORT id)
{
    BOOLEAN retValue = FALSE;
    XSTATUS xstat = XSTATUS_ERROR;
    ULONG view_handle = 0;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XtvTagRemoveAllElements","retValue %d \n",
        retValue));
    LPS_MUTEX_LOCK;

    view_handle = f_tag_view_handle;

    if (TRUE == IsHandleValid(view_handle))
    {
        xstat = XWRAP_TAG_UnTagAllEvents((XTAG_VIEW_HANDLE)view_handle, id);
    }
    if (xstat == XSTATUS_OK)
    {
        retValue = TRUE;
    }

    LPS_MUTEX_UNLOCK;
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XtvTagRemoveAllElements ",
        "returns %d \n", retValue));
    return retValue;
}

/*******************************************************************************
 *                  Public Function Definitions                                *
 *******************************************************************************/
STATUS LPSTAG_Initialise(void)
{
    STATUS status = ERROR;
    XSTATUS xstat = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " LPSTAG_Initialise", "Entry"));

    ULONG size = 0;

    status = InitialiseViews();
    if (status == OK)
    {
        xstat = XWRAP_TAG_GetNumItems((XTAG_VIEW_HANDLE)f_tag_view_handle,(XUSHORT *)&size);
    }
    if (xstat == XSTATUS_OK)
    {
        if (size == 0)
        {
            status = InitialiseDefaultFolders();
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPSTAG_Initialise", " Returned from InitialiseDefaultFolders "));
        }
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSTAG_Initialise", "status=%d ", status));
    return status;
}

STATUS LPSTAG_Terminate(void)
{
    STATUS status = ERROR;
    XSTATUS xstat = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " LPSTAG_Terminate", "Entry"));

    xstat = XWRAP_TAG_Close((XTAG_VIEW_HANDLE)f_tag_view_handle);
    xstat |= XWRAP_TAG_Close((XTAG_VIEW_HANDLE)(f_filtered_tag_view_handle.handle));

    if (xstat == XSTATUS_OK)
    {
        status = OK;
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSTAG_Terminate", "status=%d ", status));
    return status;
}

XSTATUS LPSTAG_IsEventTaggedToFolder(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _in_ XUSHORT tag_handle,_out_ XBOOL* is_associated)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    if (is_associated != NULL)
    {
        xstatus = XWRAP_TAG_IsEventAssociated(catalog_handle, program_handle, tag_handle,
                    is_associated);
    }
    return xstatus;
}

/*******************************************************************************
 *                  Local Function Definitions                                 *
 *******************************************************************************/

static BOOLEAN IsHandleValid (_in_ ULONG handle)
{
    BOOLEAN status = TRUE;
    if ((handle == XTAG_TAG_HANDLE_ILLEGAL) ||
        (handle == XTAG_TAG_ILLEGAL_ID) ||
        (handle == XTAG_VIEW_HANDLE_ILLEGAL))
    {
        status = FALSE;
    }
    return status;
}

static BOOLEAN IsNameDuplicate(_in_ const UBYTE* name)
{
    BOOLEAN status = FALSE;
    ULONG count = 0;
    XSTATUS xstat = XSTATUS_ERROR;
    ULONG view_handle = f_tag_view_handle;
    UBYTE folder_name[MAX_FOLDER_NAME_LENGTH];
    ULONG tag = 0;

    if (TRUE == IsHandleValid(view_handle))
    {
        xstat = XWRAP_TAG_GetNumItems((XTAG_VIEW_HANDLE)view_handle,(USHORT*) &count);
    }

    while ((count > 0) && (xstat == XSTATUS_OK))
    {
        count--;
        xstat = XWRAP_TAG_GetItem((XTAG_VIEW_HANDLE)view_handle,count,(XTAG_TAG_HANDLE *) &tag);
        xstat |= XWRAP_TAG_GetPropString((XTAG_VIEW_HANDLE)view_handle, tag, E_XTAG_PROP_TAGNAME, folder_name);
        if ((xstat == XSTATUS_OK) && (strcmp((char *)name, (char *)folder_name) == 0))
        {
            status = TRUE;
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "IsNameDuplicate ","Name is a Duplicate"));
            break;
        }
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "IsNameDuplicate ",
        "returns status %d and xstatus %d", status, xstat));

    return status;
}


static STATUS InitialiseViews(void)
{
    STATUS status = OK;
    XSTATUS xstat = XSTATUS_OK;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " InitialiseViews", "Entry"));
    xstat = XWRAP_TAG_Open ((XTAG_VIEW_HANDLE *)(&f_tag_view_handle),(XSTRING)GENERAL_TAG_VIEW_HANDLE,E_XTAG_FILTER_NONE,
                E_XTAG_SORT_NONE);
    xstat|=XWRAP_TAG_Open((XTAG_VIEW_HANDLE *)(&f_filtered_tag_view_handle.handle),(XSTRING)FILTERED_TAG_HANDLE,
                E_XTAG_FILTER_NONE, E_XTAG_SORT_NONE);
    if (xstat == XSTATUS_OK)
    {
        f_filtered_tag_view_handle.tag_type = E_XTAG_FILTER_NONE;
        f_filtered_tag_view_handle.sort_type = E_XTAG_SORT_NONE;
    }
    if (xstat != XSTATUS_OK)
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "InitialiseViews ",
            "%d - DB not ready ,xtag not opened ", xstat));
        status = ERROR;
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "InitialiseViews ",
        "returns %d ", status));
    return status;
}

static STATUS InitialiseDefaultFolders(void)
{
    STATUS status = OK;
    FOLDER_INFO* default_folder = NULL;
    FOLDER_CONTENT_INFO folder;
    ULONG i = 0;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " InitialiseDefaultFolders", "Entry"));
    if (CLIENT_InitialiseDefaultFolders((void**)&default_folder) == OK)
    {
        for (i = 0; i < EPGE_MAX_NUMBER_OF_FOLDERS; i++)
        {
            folder.is_locked = default_folder->is_locked;
            APIStrCpy(folder.folder_name,default_folder->folder_name);
            status = LPS_API_XtvTagCreateContentCollection(&folder);
            default_folder++;
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "InitialiseDefaultFolders ",
                "Folder property is %s , %d , %d \n", folder.folder_name,
                folder.creation_time, folder.tag_id));
        }
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "InitialiseDefaultFolders ",
        "Status %d \n", status));
    return status;
}

static ULONG GetViewHandle(XTAG_FILTER_FUNC_TYPE x_tag_type, XTAG_SORT_FUNC_TYPE x_filter)
{
    ULONG view_handle = 0;

    if ((x_tag_type == E_XTAG_FILTER_NONE) && (x_filter == E_XTAG_SORT_NONE))
    {
        view_handle = f_tag_view_handle;
    }
    else
    {
        view_handle = GetFilteredHandle(x_tag_type,x_filter);
    }
    return view_handle;
}

static ULONG GetFilteredHandle(_in_ XTAG_FILTER_FUNC_TYPE x_tag_type,
    _in_ XTAG_SORT_FUNC_TYPE x_filter)
{
    if ((f_filtered_tag_view_handle.tag_type != x_tag_type) ||
        (f_filtered_tag_view_handle.sort_type != x_filter))
    {
        if (XSTATUS_OK == XWRAP_TAG_FilterSortType(
                (XTAG_VIEW_HANDLE)(f_filtered_tag_view_handle.handle), x_tag_type, x_filter))
        {
            f_filtered_tag_view_handle.tag_type = x_tag_type;
            f_filtered_tag_view_handle.sort_type = x_filter;
        }
    }
    return f_filtered_tag_view_handle.handle;
}

static STATUS GetFolderProperties(_in_out_ FOLDER_CONTENT_INFO* folder_property)
{
    STATUS status = OK;
    XSTATUS xstat = XSTATUS_OK;

    if (folder_property == NULL)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        do
        {
            xstat = XWRAP_TAG_GetPropBool((XTAG_VIEW_HANDLE)(folder_property->tag_view_handle), folder_property->tag_id,
                        E_XTAG_PROP_PROPOGATE_LOCK,(XBOOL *)(&folder_property->is_locked));
            if (xstat != XSTATUS_OK)
            {
                break;
            }
            xstat = XWRAP_TAG_GetPropNumberLong((XTAG_VIEW_HANDLE)(folder_property->tag_view_handle),
                    folder_property->tag_id, E_XTAG_PROP_CREATION_TIME, &folder_property->creation_time);

            if (xstat != XSTATUS_OK)
            {
                break;
            }
            xstat = XWRAP_TAG_GetPropString((XTAG_VIEW_HANDLE)(folder_property->tag_view_handle),folder_property->tag_id,
                        E_XTAG_PROP_TAGNAME, folder_property->folder_name);
        }while (0);

        if (xstat != XSTATUS_OK)
        {
            status = ERROR;
        }
    }
    return status;
}

static void GetFilterPropeties(_in_ XTVTAG_FILTER_TYPE filter,_in_ XTVTAG_SORT_ORDER order,
    _in_ XTVTAG_SORT_TYPE type, _out_ XTAG_SORT_FUNC_TYPE* xtag_sort,
    _out_ XTAG_FILTER_FUNC_TYPE* xtag_filter)
{
    if ((xtag_sort != NULL) && (xtag_filter != NULL))
    {
        *xtag_sort = E_XTAG_SORT_NONE;
        *xtag_filter = E_XTAG_FILTER_NONE;
    }

    switch (filter)
    {
        case FILTER_TYPE_NONE :
            *xtag_filter = E_XTAG_FILTER_NONE;
        break;
        case FILTER_TYPE_DEFAULT :
            *xtag_filter = E_XTAG_FILTER_DEFAULT;
        break;
        case FILTER_TYPE_AUTOGROUP:
            *xtag_filter = E_XTAG_FILTER_DEFAULT;
        break;
        default :
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetFilterPropeties","Unsupported Filter Type "));
        break;
    }

    if ((order == SORT_ORDER_ASCENDING) && (type == SORT_TYPE_NAME))
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetFilterPropeties","E_XTAG_SORT_NAME_ASCENDING "));
        *xtag_sort = E_XTAG_SORT_NAME_ASCENDING;
    }
    if ((order == SORT_ORDER_DESCENDING) && (type == SORT_TYPE_NAME))
    {
        *xtag_sort = E_XTAG_SORT_NAME_DECENDING;
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetFilterPropeties","E_XTAG_SORT_NAME_DECENDING "));
    }

    if ((order == SORT_ORDER_ASCENDING) && (type == SORT_TYPE_DATE))
    {
        *xtag_sort = E_XTAG_SORT_CREATION_TIME;
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetFilterPropeties","E_XTAG_SORT_CREATION_TIME "));
    }
    if ((order == SORT_ORDER_DESCENDING) && (type == SORT_TYPE_DATE))
    {
        *xtag_sort = E_XTAG_SORT_TIME_REVERSE;
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"GetFilterPropeties", "E_XTAG_SORT_TIME_REVERSE "));
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetFilterPropeties ",
        "Filter details : xtagfilter %d xsort %d filter %d order %d type %d ",
        *xtag_filter, *xtag_sort, filter, order, type));
}

