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
*  $Revision:   1.1  $$Author:   TAYLORST  $$Date:   Jun 06 2000 11:55:08  $
*
******************************************************************************/

#include "type.h" 
#include "apitype.h"
#include "apigui.h"

#include "guicfg.h"
#include "osdobj.h"
#include "guipool.h"
#include "gui.h"

#ifdef OLD_FONT_DEF_USED

/* Local Fucntion Prototypes */
static STATUS CreateLangTextObject(const void *obj, TAG *tag);
static STATUS CreateListLangTextObject(const void *obj, TAG *tag);
static STATUS DrawLangTextObj(TAG obj, enum DR_OPT option);
static STATUS DeleteLangTextObj(TAG obj);
static STATUS DeleteListLangTextObj(TAG tag);

typedef struct
{
    OSDOBJ_STRUCT
    const TEXTFORMAT *text_format;
    USHORT lm, rm, tm, bm;  /* four margins */
    USHORT text_no;
} OSDOBJLANGTEXT;

const OSDOBJCLASS lang_text_obj_class = { CreateLangTextObject, DrawLangTextObj, DeleteLangTextObj };
const OSDOBJCLASS list_lang_text_obj_class = { CreateListLangTextObject, DrawLangTextObj, DeleteListLangTextObj };


/* Create LangText Object                                                               */
/* This simple calls the object creation routine                                        */
/* Prototype                                                                            */
/* STATUS CreateLangTextObject(void *obj, TAG *tag)                                     */
/* Parameters                                                                           */
/* · obj                                                                                */
/* · tag                                                                                */
/* Return                                                                               */
/* · OK                                                                                 */
/* · ILLEGAL_PARAMETER                                                                  */
/* · OUT_OF_MEMORY                                                                      */
static STATUS CreateLangTextObject(const void *obj, TAG *tag)
{
    STATUS status;
    OSDOBJLANGTEXT *lt_obj;

    if ((status = CreateObject(obj, tag, sizeof(OSDOBJLANGTEXT))) != OK)
    {
        return(status);
    }
    if((lt_obj = LocateTagMemory(*tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }
    lt_obj->class = &lang_text_obj_class;

    lt_obj->text_no = ((OSDOBJLANGTEXT_C*)obj)->text_no;
    lt_obj->text_format = ((OSDOBJLANGTEXT_C*)obj)->text_format;
    lt_obj->lm = ((OSDOBJLANGTEXT_C*)obj)->lm;
    lt_obj->rm = ((OSDOBJLANGTEXT_C*)obj)->rm;
    lt_obj->tm = ((OSDOBJLANGTEXT_C*)obj)->tm;
    lt_obj->bm = ((OSDOBJLANGTEXT_C*)obj)->bm;

    /* Ensure margins are not to large for object */
    if(((lt_obj->lm + lt_obj->rm) > lt_obj->width)||
       ((lt_obj->tm + lt_obj->bm) > lt_obj->height))
    {
        DeleteLangTextObj(*tag);
        return(ERROR);
    }
       
    return(OK);
}

static STATUS CreateListLangTextObject(const void *obj, TAG *tag)
{
    OSDOBJLANGTEXT *lt_obj;
    STATUS status;

    /* create the basic object type */
    if ((status = CreateLangTextObject(obj, tag)) != OK)
    {
        return(status);
    }
    if((lt_obj = LocateTagMemory(*tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    /* fill-in the correct class */
    lt_obj->class = &list_lang_text_obj_class;

    status = CreateListObjExtension(*tag, ((OSDOBJLISTLANGTEXT_C*)obj)->Callback);
    if(status)
    {
        DeleteLangTextObj(*tag);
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
/* STATUS DrawLangTextObj(TAG obj);                                                      */
/* Parameters                                                                           */
/* · obj                                                                                */
/* Return                                                                               */
/* · OK                                                                                 */
/* #define TEXT_BUFFER 256 */

static STATUS DrawLangTextObj(TAG tag, enum DR_OPT option)
{
    OSDOBJLANGTEXT *obj;
    STATUS s;
/*    UBYTE text[TEXT_BUFFER]; */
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
/*        CopyLangText(obj->text_no, text, sizeof(text)); */
        ExtractLangText(obj->text_no, &string);
        DrawMultiTextObj(tag, obj->text_format, obj->lm, obj->rm, obj->tm, obj->bm, string);
    }
    return(OK);
}

/* Delete                                                                              */
/* Calls support routine to delete an object                                           */
/* Prototype                                                                           */
/* STATUS DeleteLangTextObj(TAG obj);                                                   */
/* Parameters                                                                          */
/* · obj                                                                               */
/* Return                                                                              */
/* · OK                                                                                */
static STATUS DeleteLangTextObj(TAG tag)
{
    return(FreeTagMemory(tag));
}

static STATUS DeleteListLangTextObj(TAG tag)
{
    DeleteListObjExtension(tag);

    return(DeleteLangTextObj(tag));
}


STATUS GetLangTextTextNo(TAG tag, USHORT *text_no)
{
    OSDOBJLANGTEXT *obj;

    if((obj = LocateTagMemory(tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    *text_no = obj->text_no;
    return(OK);
}

STATUS SetLangTextTextNo(TAG tag, USHORT text_no)
{
    OSDOBJLANGTEXT *obj;

    if((obj = LocateTagMemory(tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    obj->text_no = text_no;
    return(OK);
}

STATUS GetLangTextTextFormat(TAG tag, const TEXTFORMAT **text_format)
{
    OSDOBJLANGTEXT *obj;

    if((obj = LocateTagMemory(tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    *text_format = obj->text_format;
    return(OK);

}

STATUS SetLangTextTextFormat(TAG tag, const TEXTFORMAT *text_format)
{
    OSDOBJLANGTEXT *obj;

    if((obj = LocateTagMemory(tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    obj->text_format = text_format;
    return(OK);
}

STATUS GetLangTextMargin(TAG tag, USHORT *lm, USHORT *rm, USHORT *tm, USHORT *bm)
{
    OSDOBJLANGTEXT *obj;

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


STATUS SetLangTextMargin(TAG tag, USHORT lm, USHORT rm, USHORT tm, USHORT bm)
{
    OSDOBJLANGTEXT *obj;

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

#else

static const UBYTE dummy=0; /* ST20 compiler doesn't like empty files */

#endif /* OLD_FONT_DEF_USED */
