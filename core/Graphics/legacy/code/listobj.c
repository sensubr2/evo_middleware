/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Phase One API
*  Task/Module Name    :    GUI
*  File Name           :
*  Author              :    Peter Rogers
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.2  $$Author:   janakiramr  $$Date:   Jan 25 2007 17:14:06  $
*
******************************************************************************/

#include "type.h" 
#include "apitype.h"
#include "apigui.h"

#include <string.h> /* needed for memcpy */

#include "davinciapi.h"
#include "legacygraphics.h"
#include "guicfg.h"
#include "osdobj.h"

STATUS CreateListObjExtension(TAG tag, STATUS (*Callback)(TAG obj, ULONG msg, void *payload))
{
    OSDOBJ *obj = tag;
    OSDOBJLIST_EXT *extension; 
    /*STATUS    status;*/
    
#ifdef VALIDATE_INPUT   
    if(ValidateFunctionPointer(Callback) != OK)
    {
        return(ERROR);
    }
#endif

    if ((obj->gen.type & OSDOBJ_LIST_MASK) != OSDOBJ_LIST)
    {
        LG_ASSERT(0);
        return ERROR;
    }

    if ((extension = (OSDOBJLIST_EXT *) LGGetObject(0x80)) != NULL)
    {
        extension->Callback = Callback;

        extension->list_control = NULL; /* not part of a list yet */
        extension->associate = NULL;    /* no associates */
        obj->gen.extension = extension;
    }
    else
    {
        obj->gen.extension = NULL;
        return(ERROR);
    }

    return(OK);
}

STATUS DeleteListObjExtension(TAG tag)
{
    OSDOBJ *obj = tag;
    STATUS err = ERROR;

    if((obj->gen.type & OSDOBJ_LIST_MASK) == OSDOBJ_LIST)
    {
        LGFreeObject(obj->gen.extension);
        obj->gen.extension = NULL;
        err = OK;
    }
    return err;
}

#ifndef UNIT_TESTING
STATUS APISetListObjCallback(TAG tag, STATUS(*Callback)(TAG obj, ULONG msg, void *payload))
{
    OSDOBJLIST_EXT *extension;

    if((extension = GetListExtension(tag)) == NULL)
    {
        return(ERROR);
    }
    extension->Callback = Callback;

    return(OK);
}

STATUS APIGetListObjCallback(TAG tag, STATUS(**Callback)(TAG obj, ULONG msg, void *payload))
{
    OSDOBJLIST_EXT *extension;

    if((extension = GetListExtension(tag)) == NULL)
    {
        return(ERROR);
    }
    *Callback = extension->Callback;

    return(OK);
}

STATUS APISetListObjAssociate(TAG tag, TAG associate)
{   

    OSDOBJLIST_EXT *extension;

    /* ensure associate is a valid list object */
    if((extension = GetListExtension(associate)) == NULL)
    {
        return(ERROR);
    }
    
    /* valid - so associate objects */
    if((extension = GetListExtension(tag)) == NULL)
    {
        return(ERROR);
    }
    extension->associate = associate;
    return(OK);
}

STATUS APIGetListObjAssociate(TAG tag, TAG *associate)
{
    OSDOBJLIST_EXT *extension;

    if((extension = GetListExtension(tag)) == NULL)
    {
        return(ERROR);
    }

    *associate = extension->associate;

    return(OK);
}

STATUS APISetListObjExtraData(TAG tag, void *data, size_t length)
{
    OSDOBJLIST_EXT *extension;

    if((extension = GetListExtension(tag)) == NULL)
    {
        return(ERROR);
    }

    if(length > LIST_EXTRA_DATA) length = LIST_EXTRA_DATA;

    memcpy(extension->extra_data, data, length);

    return(OK);
}

STATUS APIGetListObjExtraData(TAG tag, void *data, size_t length)
{
    OSDOBJLIST_EXT *extension;

    if((extension = GetListExtension(tag)) == NULL)
    {
        return(ERROR);
    }

    if(length > LIST_EXTRA_DATA) length = LIST_EXTRA_DATA;

    memcpy(data, extension->extra_data, length);

    return(OK);
}

OSDOBJLIST_EXT *GetListExtension(TAG tag)
{
    OSDOBJ *obj = tag;
    OSDOBJLIST_EXT *ext = NULL;
    if((obj->gen.type & OSDOBJ_LIST_MASK) == OSDOBJ_LIST)
    {
        ext = obj->gen.extension;
    }
    return ext;
}

#endif
