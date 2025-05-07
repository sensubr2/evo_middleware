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
*  $Revision:   1.4  $$Author:   bharathirajak  $$Date:   May 31 2007 15:53:36  $
*
******************************************************************************/

/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"

/* HDI includes */
#include "hditype.h"
#include "hdinvram.h"

/* API includes */
#include "apitype.h"
#include "apigui.h"
#include "apinvram.h"

/* Intermodule includes */
#include "nvmcore.h"

#ifdef EXTENDED_NVRAM_SUPPORTED
#include "core_env.h"
#else
#include "core_nv.h"
#endif /* EXTENDED_NVRAM_SUPPORTED */

/* Intramodule includes */
#include "guicfg.h"
#include "osdobj.h"
#include "guipool.h"
#include "gui.h"


/*Text Object Manipulation - textobj.c */

/* API Functions */

/* These functions operate on any language text based objects (include. numbers). */

#ifdef OLD_FONT_DEF_USED

STATUS APISetTextFormat(TAG tag, const TEXTFORMAT *text_format)
{
    USHORT type;
    STATUS retstate = OK;

    if(GetObjectType(tag, &type))
    {
        retstate = ERROR;
    }
    else
    {

        switch(type)
        {
            case OSDOBJ_TYPE_LANG_TEXT:
            case OSDOBJ_TYPE_LANG_TEXT_LIST:
                retstate = SetLangTextTextFormat(tag, text_format);
                break;

            case OSDOBJ_TYPE_STRING:
            case OSDOBJ_TYPE_STRING_LIST:
                retstate = SetStringTextFormat(tag, text_format);
                break;

            default:
                retstate = ERROR;
                break;
        }
    }

    return(retstate);
}

STATUS APIGetTextFormat(TAG tag, TEXTFORMAT **text_format)
{
    USHORT type;
    STATUS retstate = OK;

    if(GetObjectType(tag, &type))
    {
        retstate = ERROR;
    }
    else
    {

        switch(type)
        {
            case OSDOBJ_TYPE_LANG_TEXT:
            case OSDOBJ_TYPE_LANG_TEXT_LIST:
                retstate = GetLangTextTextFormat(tag, (const TEXTFORMAT **)text_format);
                break;

            case OSDOBJ_TYPE_STRING:
            case OSDOBJ_TYPE_STRING_LIST:
                retstate = GetStringTextFormat(tag, (const TEXTFORMAT **)text_format);
                break;

            default:
                retstate = ERROR;
        }
    }
    return(retstate);
}

#endif /* OLD_FONT_DEF_USED */

STATUS APISetTextMargin(TAG tag, USHORT lm, USHORT rm, USHORT tm, USHORT bm)
{
    USHORT type;
    STATUS retstate = OK;

    if(GetObjectType(tag, &type))
    {
        retstate = ERROR;
    }
    else
    {
        switch(type)
        {
#ifdef OLD_FONT_DEF_USED
            case OSDOBJ_TYPE_LANG_TEXT:
            case OSDOBJ_TYPE_LANG_TEXT_LIST:
                retstate = SetLangTextMargin(tag, lm, rm, tm, bm);
                break;

            case OSDOBJ_TYPE_STRING:
            case OSDOBJ_TYPE_STRING_LIST:
                retstate = SetStringMargin(tag, lm, rm, tm, bm);
                break;
#endif /* OLD_FONT_DEF_USED */

            case OSDOBJ_TYPE_LANG_FONT:
            case OSDOBJ_TYPE_LANG_FONT_LIST:
                retstate = SetLangFontMargin(tag, lm, rm, tm, bm);
                break;

            case OSDOBJ_TYPE_STRING_FONT:
            case OSDOBJ_TYPE_STRING_FONT_LIST:
                retstate = SetStringFontMargin(tag, lm, rm, tm, bm);
                break;

            default:
                retstate = ERROR;
                break;
        }
    }

    return(retstate);
}

STATUS APIGetTextMargin(TAG tag, USHORT *lm, USHORT *rm, USHORT *tm, USHORT *bm)
{
    USHORT type;
    STATUS retstate = OK;

    if(GetObjectType(tag, &type))
    {
        retstate = ERROR;
    }
    else
    {
        switch(type)
        {
#ifdef OLD_FONT_DEF_USED
            case OSDOBJ_TYPE_LANG_TEXT:
            case OSDOBJ_TYPE_LANG_TEXT_LIST:
                retstate = GetLangTextMargin(tag, lm, rm, tm, bm);
                break;

            case OSDOBJ_TYPE_STRING:
            case OSDOBJ_TYPE_STRING_LIST:
                retstate = GetStringMargin(tag, lm, rm, tm, bm);
                break;
#endif /* OLD_FONT_DEF_USED */

            case OSDOBJ_TYPE_LANG_FONT:
            case OSDOBJ_TYPE_LANG_FONT_LIST:
                retstate = GetLangFontMargin(tag, lm, rm, tm, bm);
                break;

            case OSDOBJ_TYPE_STRING_FONT:
            case OSDOBJ_TYPE_STRING_FONT_LIST:
                retstate = GetStringFontMargin(tag, lm, rm, tm, bm);
                break;

            default:
                retstate = ERROR;
        }
    }
    return(retstate);
}



STATUS APISetLangTextNo(TAG tag, USHORT text_no)
{
    USHORT type;
    STATUS retstate = OK;

    if(GetObjectType(tag, &type))
    {
        retstate = ERROR;
    }
    else
    {

        switch(type)
        {
#ifdef OLD_FONT_DEF_USED
            case OSDOBJ_TYPE_LANG_TEXT:
            case OSDOBJ_TYPE_LANG_TEXT_LIST:
                retstate = SetLangTextTextNo(tag, text_no);
                break;
#endif

            case OSDOBJ_TYPE_LANG_FONT:
            case OSDOBJ_TYPE_LANG_FONT_LIST:
                retstate = SetLangFontTextNo(tag, text_no);
                break;

            default:
                retstate = ERROR;
                break;
        }
    }

    return(retstate);
}

STATUS APIGetLangTextNo(TAG tag, USHORT *text_no)
{
    USHORT type;
    STATUS retstate = OK;

    if(GetObjectType(tag, &type))
    {
        retstate = ERROR;
    }
    else
    {
        switch(type)
        {
#ifdef OLD_FONT_DEF_USED
            case OSDOBJ_TYPE_LANG_TEXT:
            case OSDOBJ_TYPE_LANG_TEXT_LIST:
                retstate = GetLangTextTextNo(tag, text_no);
                break;
#endif

            case OSDOBJ_TYPE_LANG_FONT:
            case OSDOBJ_TYPE_LANG_FONT_LIST:
                retstate = GetLangFontTextNo(tag, text_no);
                break;

            default:
                retstate = ERROR;
                break;
        }
    }

    return(retstate);
}


/* these function manipulate the language based text tables */

struct lang_table_t
{
    ISO639 lang;    /* the language of this table */
    const UBYTE ** text;   /* a pointer to the array of text pointers */
    USHORT length;  /* the number of entries in this language table */
};


/* Global Data only used in this module */
static struct lang_table_t lang_table[NUM_LANG_TABLES];
static unsigned char current_lang_table;

/***********************************************************************************************
 *
 * Function Name:   CopyLangText
 * Description:     Copies 'len' characters from the language text field, specified by
 *                  'text_no', for the current language table, to the given string. If
 *                  there is no text at this point, or if 'text_no' is greater than the
 *                  language table length , then ERROR is returned.
 *
 *
 * Parameters:
 *      text_no     : Index of required text string in language table
 *      string      : string for text to be copied to
 *      len         : length of string to copy
 * Changes:
 * Returns:
 *
 **********************************************************************************************/

STATUS CopyLangText(USHORT text_no, UBYTE *string, USHORT len)
{
    if(text_no < lang_table[current_lang_table].length)
    {
        if(lang_table[current_lang_table].text)
        {
            /* Use memcpy instead of strncpy, as strncpy will fail on Unicode strings */
            memcpy((void*)string, (void*)lang_table[current_lang_table].text[text_no], len);
            string[len-1] = '\0';
            return(OK);
        }
        else /* text is set to NULL pointer */
        {
            *string = '\0';
            return(ERROR);
        }
    }
    else /* text_no is out of range */
    {
        *string = '\0';
        return(ERROR);
    }
}

STATUS APISetFontFormat(TAG tag, const FONT_FORMAT *font_format)
{
    USHORT type;
    STATUS retstate = OK;

    if(GetObjectType(tag, &type))
    {
        retstate = ERROR;
    }
    else
    {
        switch(type)
        {
            case OSDOBJ_TYPE_LANG_FONT:
            case OSDOBJ_TYPE_LANG_FONT_LIST:
                retstate = SetLangFontFontFormat(tag, font_format);
                break;

            case OSDOBJ_TYPE_STRING_FONT:
            case OSDOBJ_TYPE_STRING_FONT_LIST:
                retstate = SetStringFontFontFormat(tag, font_format);
                break;

            default:
                retstate = ERROR;
                break;
        }
    }

    return(retstate);
}

STATUS APIGetFontFormat(TAG tag, FONT_FORMAT **font_format)
{
    USHORT type;
    STATUS retstate = OK;

    if(GetObjectType(tag, &type))
    {
        retstate = ERROR;
    }
    else
    {
        switch(type)
        {
            case OSDOBJ_TYPE_LANG_FONT:
            case OSDOBJ_TYPE_LANG_FONT_LIST:
                retstate = GetLangFontFontFormat(tag, (const FONT_FORMAT **)font_format);
                break;

            case OSDOBJ_TYPE_STRING_FONT:
            case OSDOBJ_TYPE_STRING_FONT_LIST:
                retstate = GetStringFontFontFormat(tag, (const FONT_FORMAT **)font_format);
                break;

            default:
                retstate = ERROR;
        }
    }
    return(retstate);
}

