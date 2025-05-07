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
*  $Revision:   1.2  $$Author:   GOODWINA  $$Date:   Oct 18 1996 12:01:36  $
*
******************************************************************************/

#include "type.h" 
#include "apitype.h"
#include "apigui.h"

#include "guicfg.h"
#include "osdobj.h"
#include "guipool.h"
#include "gui.h"

/* Local Fucntion Prototypes */
STATUS CreateGenericObject(const void *obj, TAG *tag);
STATUS DrawGenericObj(TAG obj, enum DR_OPT option);
STATUS DeleteGenericObj(TAG obj);

typedef struct
{
    OSDOBJ_STRUCT
} OSDOBJGENERIC;


const OSDOBJCLASS generic_obj_class = { CreateGenericObject, DrawGenericObj, DeleteGenericObj };

/* Create Generic Object                                                                */
/* This simple calls the object creation routine, there are no more parameters to add.  */
/* Prototype                                                                            */
/* STATUS CreateGenericObject(void *obj, TAG *tag)                                      */
/* Parameters                                                                           */
/* · obj                                                                                */
/* · tag                                                                                */
/* Return                                                                               */
/* · OK                                                                                 */
/* · ILLEGAL_PARAMETER                                                                  */
/* · OUT_OF_MEMORY                                                                      */
STATUS CreateGenericObject(const void *obj, TAG *tag)
{
    STATUS status;
    OSDOBJGENERIC *gen_obj;

    if ((status = CreateObject(obj, tag, sizeof(OSDOBJGENERIC))) != OK)
    {
        return(status);
    }
    if ((gen_obj = LocateTagMemory(*tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }
    gen_obj->class = &generic_obj_class;
    return(OK);
}

/* Draw                                                                                 */
/* Calls support routine to draw the filled border only                                 */
/* Prototype                                                                            */
/* STATUS DrawGenericObj(TAG obj);                                                      */
/* Parameters                                                                           */
/* · obj                                                                                */
/* Return                                                                               */
/* · OK                                                                                 */
STATUS DrawGenericObj(TAG tag, enum DR_OPT option)
{
    OSDOBJ *obj;

    if((obj = LocateTagMemory(tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }
    if((option == DR_BG_ONLY) || (option == DR_ALL))
    {
        return(DrawBorderObj(obj));
    }
    else
    {
        return(ERROR);
    }
}

/* Delete                                                                              */
/* Calls support routine to delete an object                                           */
/* Prototype                                                                           */
/* STATUS DeleteGenericObj(TAG obj);                                                   */
/* Parameters                                                                          */
/* · obj                                                                               */
/* Return                                                                              */
/* · OK                                                                                */
STATUS DeleteGenericObj(TAG tag)
{
    return(FreeTagMemory(tag));
}
