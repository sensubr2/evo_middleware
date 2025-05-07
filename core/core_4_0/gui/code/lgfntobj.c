/*****************************************************************************
*  Copyright (c) 1999  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Core 2.5
*  Task/Module Name    :    GUI
*  File Name           :
*  Author              :    Steve Taylor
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
*  $Revision:   1.3  $$Author:   TAYLORST  $$Date:   Jun 06 2000 11:55:08  $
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
static STATUS CreateLangFontObject(const void *obj, TAG *tag);
static STATUS CreateListLangFontObject(const void *obj, TAG *tag);
static STATUS DrawLangFontObj(TAG obj, enum DR_OPT option);
static STATUS DeleteLangFontObj(TAG obj);
static STATUS DeleteListLangFontObj(TAG tag);

typedef struct
{
    OSDOBJ_STRUCT
    const FONT_FORMAT *font_format;
    USHORT lm, rm, tm, bm;  /* four margins */
    USHORT text_no;
} OSDOBJLANGFONT;

const OSDOBJCLASS lang_font_obj_class = { CreateLangFontObject, DrawLangFontObj, DeleteLangFontObj };
const OSDOBJCLASS list_lang_font_obj_class = { CreateListLangFontObject, DrawLangFontObj, DeleteListLangFontObj };


/* Create LangFont Object                                                               */
/* This simple calls the object creation routine                                        */
/* Prototype                                                                            */
/* STATUS CreateLangFontObject(void *obj, TAG *tag)                                     */
/* Parameters                                                                           */
/* · obj                                                                                */
/* · tag                                                                                */
/* Return                                                                               */
/* · OK                                                                                 */
/* · ILLEGAL_PARAMETER                                                                  */
/* · OUT_OF_MEMORY                                                                      */
static STATUS CreateLangFontObject(const void *obj, TAG *tag)
{
    STATUS status;
    OSDOBJLANGFONT *lf_obj;

    if ((status = CreateObject(obj, tag, sizeof(OSDOBJLANGFONT))) != OK)
    {
        return(status);
    }
    if((lf_obj = LocateTagMemory(*tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }
    lf_obj->class = &lang_font_obj_class;

    lf_obj->text_no = ((OSDOBJLANGFONT_C*)obj)->text_no;
    lf_obj->font_format = ((OSDOBJLANGFONT_C*)obj)->font_format;
    lf_obj->lm = ((OSDOBJLANGFONT_C*)obj)->lm;
    lf_obj->rm = ((OSDOBJLANGFONT_C*)obj)->rm;
    lf_obj->tm = ((OSDOBJLANGFONT_C*)obj)->tm;
    lf_obj->bm = ((OSDOBJLANGFONT_C*)obj)->bm;

    /* Ensure margins are not to large for object */
    if(((lf_obj->lm + lf_obj->rm) > lf_obj->width)||
       ((lf_obj->tm + lf_obj->bm) > lf_obj->height))
    {
        DeleteLangFontObj(*tag);
        return(ERROR);
    }
       
    return(OK);
}

static STATUS CreateListLangFontObject(const void *obj, TAG *tag)
{
    OSDOBJLANGFONT *lf_obj;
    STATUS status;

    /* create the basic object type */
    if ((status = CreateLangFontObject(obj, tag)) != OK)
    {
        return(status);
    }
    if((lf_obj = LocateTagMemory(*tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    /* fill-in the correct class */
    lf_obj->class = &list_lang_font_obj_class;

    status = CreateListObjExtension(*tag, ((OSDOBJLISTLANGFONT_C*)obj)->Callback);
    if(status)
    {
        DeleteLangFontObj(*tag);
        return(ERROR);
    }
    else
    {
        return(OK);
    }
}

/* Draw                                                                                 */
/* Calls support routine to draw the filled border only                                 */
/* Prototype                                                                            */
/* STATUS DrawLangFontObj(TAG obj);                                                      */
/* Parameters                                                                           */
/* · obj                                                                                */
/* Return                                                                               */
/* · OK                                                                                 */

static STATUS DrawLangFontObj(TAG tag, enum DR_OPT option)
{
    OSDOBJLANGFONT *obj;
    STATUS s;
    const UBYTE *string;

    if((obj = LocateTagMemory(tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }
    /* draw the border */
    if((option == DR_BG_ONLY) || (option == DR_ALL))
    {
        if ((s=DrawBorderObj((OSDOBJ*)obj)) != OK)
        {
            return(s);
        }
    }
    /* draw the text */
    if((option == DR_FG_ONLY) || (option == DR_ALL))
    {
        ExtractLangText(obj->text_no, &string);
        DrawMultiTextFontObj(tag, obj->font_format, obj->lm, obj->rm, obj->tm, obj->bm, string);
    }
    return(OK);
}

/* Delete                                                                              */
/* Calls support routine to delete an object                                           */
/* Prototype                                                                           */
/* STATUS DeleteLangFontObj(TAG obj);                                                   */
/* Parameters                                                                          */
/* · obj                                                                               */
/* Return                                                                              */
/* · OK                                                                                */
static STATUS DeleteLangFontObj(TAG tag)
{
    return(FreeTagMemory(tag));
}

static STATUS DeleteListLangFontObj(TAG tag)
{
    DeleteListObjExtension(tag);

    return(DeleteLangFontObj(tag));
}


STATUS GetLangFontTextNo(TAG tag, USHORT *text_no)
{
    OSDOBJLANGFONT *obj;

    if((obj = LocateTagMemory(tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    *text_no = obj->text_no;
    return(OK);
}

STATUS SetLangFontTextNo(TAG tag, USHORT text_no)
{
    OSDOBJLANGFONT *obj;

    if((obj = LocateTagMemory(tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    obj->text_no = text_no;
    return(OK);
}

STATUS GetLangFontFontFormat(TAG tag, const FONT_FORMAT **font_format)
{
    OSDOBJLANGFONT *obj;

    if((obj = LocateTagMemory(tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    *font_format = obj->font_format;
    return(OK);

}

STATUS SetLangFontFontFormat(TAG tag, const FONT_FORMAT *font_format)
{
    OSDOBJLANGFONT *obj;

    if((obj = LocateTagMemory(tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    obj->font_format = font_format;
    return(OK);
}

STATUS GetLangFontMargin(TAG tag, USHORT *lm, USHORT *rm, USHORT *tm, USHORT *bm)
{
    OSDOBJLANGFONT *obj;

    if((obj = LocateTagMemory(tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    *lm = obj->lm;
    *rm = obj->rm;
    *tm = obj->tm;
    *bm = obj->bm;
    return(OK);

}

STATUS SetLangFontMargin(TAG tag, USHORT lm, USHORT rm, USHORT tm, USHORT bm)
{
    OSDOBJLANGFONT *obj;

    if((obj = LocateTagMemory(tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    obj->lm= lm;
    obj->rm= rm;
    obj->tm= tm;
    obj->bm= bm;
    return(OK);
}

