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
*  $Revision:   1.1  $$Author:   TAYLORST  $$Date:   Jun 06 2000 11:55:10  $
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

typedef struct string_t
{
    struct string_t *next;
    UBYTE str[STRING_LENGTH];
} STRING;

typedef struct
{
    OSDOBJ_STRUCT
    const TEXTFORMAT *text_format;
    USHORT lm, rm, tm, bm;  /* four margins */
    STRING *string;
} OSDOBJSTRING;

/* Local Function Prototypes */
static STATUS CreateStringObject(const void *obj, TAG *tag);
static STATUS CreateListStringObject(const void *obj, TAG *tag);
static STATUS DrawStringObj(TAG obj, enum DR_OPT option);
static STATUS DeleteStringObj(TAG obj);
static STATUS DeleteListStringObj(TAG obj);

static STATUS CopyTextFromStringList(STRING *string, UBYTE *text, size_t size);
static STATUS CopyTextFromString(STRING *string, UBYTE **text, size_t *size);
static STATUS CopyToNewString(STRING **string, const UBYTE *text);
static STATUS FreeStringList(STRING *string);

const OSDOBJCLASS string_obj_class = { CreateStringObject, DrawStringObj, DeleteStringObj };
const OSDOBJACTCLASS act_string_obj_class = { CreateActStringObject, DrawStringObj, DeleteActStringObj, StringObjBehaviour };
const OSDOBJCLASS list_string_obj_class = { CreateListStringObject, DrawStringObj, DeleteListStringObj};

/* Create String Object                                                               */
/* This simple calls the object creation routine                                        */
/* Prototype                                                                            */
/* STATUS CreateStringObject(void *obj, TAG *tag)                                     */
/* Parameters                                                                           */
/* · obj                                                                                */
/* · tag                                                                                */
/* Return                                                                               */
/* · OK                                                                                 */
/* · ILLEGAL_PARAMETER                                                                  */
/* · OUT_OF_MEMORY                                                                      */
static STATUS CreateStringObject(const void *obj, TAG *tag)
{
    STATUS status;
    OSDOBJSTRING *str_obj;

    if ((status = CreateObject(obj, tag, sizeof(OSDOBJSTRING))) != OK)
    {
        return(status);
    }
    if((str_obj = LocateTagMemory(*tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }
    str_obj->class = &string_obj_class;
    str_obj->text_format = ((OSDOBJSTRING_C*)obj)->text_format;
    str_obj->lm = ((OSDOBJSTRING_C*)obj)->lm;
    str_obj->rm = ((OSDOBJSTRING_C*)obj)->rm;
    str_obj->tm = ((OSDOBJSTRING_C*)obj)->tm;
    str_obj->bm = ((OSDOBJSTRING_C*)obj)->bm;
    str_obj->string = NULL;  /* there is no string at creation */

    /* Ensure margins are not to large for object */
    if(((str_obj->lm + str_obj->rm) > str_obj->width)||
       ((str_obj->tm + str_obj->bm) > str_obj->height))
    {
        DeleteStringObj(*tag);
        return(ERROR);
    }


    return(OK);
}

static STATUS CreateListStringObject(const void *obj, TAG *tag)
{
    OSDOBJSTRING *str_obj;
    STATUS status;

    /* create the basic object type */
    if ((status = CreateStringObject(obj, tag)) != OK)
    {
        return(status);
    }
    if((str_obj = LocateTagMemory(*tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    /* fill-in the correct class */
    str_obj->class = &list_string_obj_class;

    status = CreateListObjExtension(*tag, ((OSDOBJLISTSTRING_C*)obj)->Callback);
    if(status)
    {
        DeleteStringObj(*tag);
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
/* STATUS DrawStringObj(TAG obj);                                                      */
/* Parameters                                                                           */
/* · obj                                                                                */
/* Return                                                                               */
/* · OK                                                                                 */
#define TEXT_BUFFER 256

static STATUS DrawStringObj(TAG tag, enum DR_OPT option)
{
    OSDOBJSTRING *obj;
    STATUS s;
    UBYTE text[TEXT_BUFFER];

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
        if(obj->string) /* there is a valid string */
        {
            CopyTextFromStringList(obj->string, text, sizeof(text));
            DrawMultiTextObj(tag, obj->text_format, obj->lm, obj->rm, obj->tm, obj->bm, text);
        }
    }
    return(OK);
}

/* Delete                                                                              */
/* Calls support routine to delete an object                                           */
/* after freeing string memory                                                         */
/* Prototype                                                                           */
/* STATUS DeleteStringObj(TAG obj);                                                   */
/* Parameters                                                                          */
/* · obj                                                                               */
/* Return                                                                              */
/* · OK                                                                                */
static STATUS DeleteStringObj(TAG tag)
{
    OSDOBJSTRING *obj;

    if((obj = LocateTagMemory(tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    FreeStringList(obj->string);

    return(FreeTagMemory(tag));
}

static STATUS DeleteListStringObj(TAG tag)
{
    DeleteListObjExtension(tag);

    return(DeleteStringObj(tag));
}


STATUS APISetStringObjectText(TAG tag, const UBYTE *text)
{
    OSDOBJSTRING *obj;

    if((obj = LocateTagMemory(tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }  
    
    if(OSDOBJSpecificType(obj)==OSDOBJ_TYPE_STRING)
    {
        FreeStringList(obj->string);

        return(CopyToNewString(&obj->string, text));
    }
    else
    {
        return(ERROR);
    }

}

STATUS APIGetStringText(TAG tag, UBYTE *text, size_t length)
{
    OSDOBJSTRING *obj;

    if((obj = LocateTagMemory(tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    if(OSDOBJSpecificType(obj)==OSDOBJ_TYPE_STRING)
    {
        return(CopyTextFromStringList(obj->string, text, length));
    }
    else
    {
        return(ERROR);
    }
}


/* Local Functions to Handle STRING types */

static STATUS CopyTextFromStringList(STRING *string, UBYTE *text, size_t size)
{
    STATUS s;

    do
    {
        s = CopyTextFromString(string, &text, &size);
        string = string->next;
        if(!string) break;

    } while(s != OK);

    return(OK);
}

/* copies the chars out of string upto size bytes and modifies size to keep space left */
/* text is also updated */
/* return ERROR if should keep going */
/*        OK if all space used up in dest, or copy completed */
static STATUS CopyTextFromString(STRING *string, UBYTE **text, size_t *size)
{
    size_t i;
    UBYTE *t_out;
    UBYTE *t_in;

    t_out = *text;
    t_in = string->str;

    for(i=0; i<STRING_LENGTH; i++)
    {
        if((*t_in) && (*size))
        {
            *(t_out++) = *(t_in++);
            (*text)++;
            (*size)--;
        }
        else
        {
            *(t_out) = '\0';
            return(OK);
        }
    }
    return(ERROR);
}

/* allocates string object to take text */
/* returns ERROR if can't allocate space */
/* copy beginign of list to supplied pointer */
static STATUS CopyToNewString(STRING **string, const UBYTE *text)
{
    const UBYTE *t_in;
    UBYTE *t_out;
    USHORT i;
    STRING *str, *str2;

    if ((str = GetPoolMemoryBlock(osdobj_pool, sizeof(STRING))) != NULL)
    {
        str->next = NULL;
        *string = str;  /* set first string to caller */
    }
    else
    {
        return(ERROR);
    }

    t_in = text;

    while(TRUE)
    {
        t_out = str->str;
        for(i=0; i < STRING_LENGTH; i++)
        {
            if(*t_in)
            {
                *t_out++ = *t_in++;
            }
            else
            {
                *t_out = '\0';
                return(OK);
            }
        }
        if ((str2 = GetPoolMemoryBlock(osdobj_pool, sizeof(STRING))) != NULL)
        {
            str2->next = NULL;

            str->next = str2;
            str = str2;
        }
        else
        {
            return(ERROR);
        }
    }
}

/* clears the whole list of strings */
/* should cope with NULL input */
static STATUS FreeStringList(STRING *string)
{
    STRING *s2;

    while(string)
    {
        s2 = string->next;
        FreePoolMemoryBlock(osdobj_pool, string);
        string = s2;
    }
    return(OK);
}

STATUS GetStringTextFormat(TAG tag, const TEXTFORMAT **text_format)
{
    OSDOBJSTRING *obj;

    if((obj = LocateTagMemory(tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    *text_format = obj->text_format;
    return(OK);

}

STATUS SetStringTextFormat(TAG tag, const TEXTFORMAT *text_format)
{
    OSDOBJSTRING *obj;

    if((obj = LocateTagMemory(tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    obj->text_format = text_format;
    return(OK);
}


STATUS SetStringMargin(TAG tag, USHORT lm, USHORT rm, USHORT tm, USHORT bm)
{
    OSDOBJSTRING *obj;

    if((obj = LocateTagMemory(tag,OBJECT)) == NULL)
    {
        return(ERROR);
    }

    obj->lm= lm;
    obj->rm= rm;
    obj->tm= tm;
    obj->bm= bm;

    return(OK);
}

STATUS GetStringMargin(TAG tag, USHORT *lm, USHORT *rm, USHORT *tm, USHORT *bm)
{
    OSDOBJSTRING *obj;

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

#else

static const UBYTE dummy=0; /* ST20 compiler doesn't like empty files */

#endif /* OLD_FONT_DEF_USED */

