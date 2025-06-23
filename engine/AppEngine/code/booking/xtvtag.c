/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Folder Data      Collection                         *
*  File Name           :  xtvtag.c                                            *
*  Author              :                                                      *
*  Description         :  Interface for Folder Feature                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Folders                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*                                                                             *
******************************************************************************/

#include <time.h>
#include "string.h"
#include "type.h"
#include "device.h"

/* XTV specific headers */
#include "xtv1_037.h"
#include "xtvtypes.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apigui.h"
#include "appbase.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* LPS Header files */
#include "lpsapi_tag.h"

/* AppEngine */
#include "purchase.h"
#include "xtvsim.h"
#include "xtvtag.h"
#include "elog.h"
#include "appeng_mutex.h"

/* Generalizing the debug macro for this file specific debug macro*/
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)   EPGE_XTVTAG_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

STATUS ENGAPIXtvTagCreateContentCollection( _in_out_ FOLDER_CONTENT_INFO* folder_info)
{
    STATUS status = OK;
    BOOKING_MODULE_LOCK;
    EPGE_DBG(("ENGAPIXtvTagCreateContentCollection "));

    status = LPS_API_XtvTagCreateContentCollection(folder_info);

    EPGE_DBG(("ENGAPIXtvTagCreateContentCollection returns %d ", status));
    BOOKING_MODULE_UNLOCK;
    return status;
}


STATUS ENGAPIXtvTagUpdateFolderProperty( _in_out_ FOLDER_CONTENT_INFO* folder_property, _in_ XTVTAG_PROPERTY_MASK mask)
{
    STATUS status = OK;

    BOOKING_MODULE_LOCK;
    EPGE_DBG(("ENGAPIXtvTagUpdateFolderProperty"));

    status = LPS_API_XtvTagUpdateFolderProperty(folder_property, mask);

    EPGE_DBG(("ENGAPIXtvTagUpdateFolderProperty returns %d ", status));
    BOOKING_MODULE_UNLOCK;

    return status;
}

STATUS ENGAPIXtvTagGetSizeOfFolder( _in_ USHORT tag_id, _out_ ULONG* size)
{
    STATUS status = ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_DBG(("ENGAPIXtvTagGetSizeOfFolder"));

    status = LPS_API_XtvTagGetSizeOfFolder(tag_id, size);

    EPGE_DBG(("ENGAPIXtvTagGetSizeOfFolder returns %d ", status));
    BOOKING_MODULE_UNLOCK;

    return status;
}

STATUS ENGAPIXtvTagGetElementAtIndex ( _in_ USHORT tag_id, _in_ ULONG indx, _in_out_ LOCATOR *event_locator)
{
    STATUS status = OK;

    BOOKING_MODULE_LOCK;
    EPGE_DBG(("ENGAPIXtvTagGetElementAtIndex"));

    status = LPS_API_XtvTagGetElementAtIndex(tag_id, indx, event_locator);

    EPGE_DBG(("ENGAPIXtvTagGetElementAtIndex returns %d ", status));
    BOOKING_MODULE_UNLOCK;

    return status;
}

STATUS ENGAPIXtvTagGetNumberOfFolders( _in_ XTVTAG_FILTER_TYPE filter_type,
    _in_ XTVTAG_SORT_TYPE sort_type, _in_ XTVTAG_SORT_ORDER sort_order, _out_ ULONG* size)
{
    STATUS status = OK;

    BOOKING_MODULE_LOCK;
    EPGE_DBG(("ENGAPIXtvTagGetNumberOfFolders"));

    status = LPS_API_XtvTagGetNumberOfFolders(filter_type, sort_type, sort_order, size);

    EPGE_DBG(("ENGAPIXtvTagGetNumberOfFolders returns %d ", status));
    BOOKING_MODULE_UNLOCK;

    return status;
}

STATUS ENGAPIXtvTagGetFolderPropertiesAtIndex(_in_ ULONG indx, _in_ XTVTAG_FILTER_TYPE filter_type,
    _in_ XTVTAG_SORT_TYPE sort_type , _in_ XTVTAG_SORT_ORDER sort_order, _in_out_ FOLDER_CONTENT_INFO* folder_info)
{
    STATUS status = OK;

    BOOKING_MODULE_LOCK;
    EPGE_DBG(("ENGAPIXtvTagGetFolderPropertiesAtIndex"));

    status = LPS_API_XtvTagGetFolderPropertiesAtIndex(indx, filter_type, sort_type, sort_order, folder_info);

    EPGE_DBG(("ENGAPIXtvTagGetFolderPropertiesAtIndex returns %d ", status));
    BOOKING_MODULE_UNLOCK;

    return status;
}

STATUS ENGAPIXtvTagAddEventToCollection(_in_ USHORT tag,_in_ LOCATOR event_locator)
{
    STATUS status = OK;

    BOOKING_MODULE_LOCK;
    EPGE_DBG(("ENGAPIXtvTagAddEventToCollection"));
    status = LPS_API_XtvTagAddEventToCollection(tag, event_locator);

    EPGE_DBG(("ENGAPIXtvTagAddEventToCollection returns %d ", status));
    BOOKING_MODULE_UNLOCK;

    return status;
}


BOOLEAN ENGAPIXtvTagIsEventInFolder(_in_ USHORT id,_in_ LOCATOR* event_locator)
{
    BOOLEAN retvalue = FALSE;

    BOOKING_MODULE_LOCK;
    EPGE_DBG(("ENGAPIXtvTagIsEventInFolder"));
    retvalue = LPS_API_XtvTagIsEventInFolder(id, event_locator);

    EPGE_DBG(("ENGAPIXtvTagIsEventInFolder returns %d \n",retvalue));
    BOOKING_MODULE_UNLOCK;

    return retvalue;
}

BOOLEAN ENGAPIXtvTagRemoveEventFromCollection(_in_ USHORT id,_in_ LOCATOR* event_locator)
{
    BOOLEAN retValue = FALSE;

    BOOKING_MODULE_LOCK;
    EPGE_DBG(("ENGAPIXtvTagRemoveEventFromCollection"));

    retValue = LPS_API_XtvTagRemoveEventFromCollection(id, event_locator);

    EPGE_DBG(("ENGAPIXtvTagRemoveEventFromCollection returns %d \n",retValue));
    BOOKING_MODULE_UNLOCK;

    return retValue;

}

BOOLEAN ENGAPIXtvTagRemoveAllElements(_in_ USHORT id)
{
    BOOLEAN retValue = FALSE;

    BOOKING_MODULE_LOCK;
    EPGE_DBG(("ENGAPIXtvTagRemoveAllElements %d \n",retValue));

    retValue = LPS_API_XtvTagRemoveAllElements(id);

    EPGE_DBG(("ENGAPIXtvTagRemoveAllElements returns %d \n",retValue));
    BOOKING_MODULE_UNLOCK;

    return retValue;
}

