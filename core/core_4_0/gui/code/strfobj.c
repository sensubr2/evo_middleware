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
*  File Name           :    strfobj.c
*  Author              :    Steve Taylor
*  Originated          :
*
*  Description         :    StringFont object handling (and APIStr functions)
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.26  $$Author:   MCKEER  $$Date:   Jul 10 2003 11:52:02  $
*
******************************************************************************/

#include <string.h> /* for memcpy */
#include <stdio.h>  /* for va_list */
#include <stdarg.h> /* for va_arg */
#include <ctype.h>  /* for isdigit */

#include "type.h" 
#include "apitype.h"
#include "apigui.h"

#include "guicfg.h"
#include "osdobj.h"
#include "guipool.h"
#include "gui.h"

#define IS_EVEN(i)              (!((i) & 0x01))

typedef struct string_t
{
    struct string_t *next;
    UBYTE str[STRING_LENGTH];
} STRING;

typedef struct
{
    OSDOBJ_STRUCT
    const FONT_FORMAT *font_format;
    USHORT lm, rm, tm, bm;  /* four margins */
    STRING *string;
} OSDOBJSTRINGFONT;

/* Local Function Prototypes */
static STATUS CreateStringFontObject(const void *obj, TAG *tag);
static STATUS CreateListStringFontObject(const void *obj, TAG *tag);
static STATUS DrawStringFontObj(TAG obj, enum DR_OPT option);
static STATUS DeleteStringFontObj(TAG obj);
static STATUS DeleteListStringFontObj(TAG obj);

static STATUS CopyTextFromStringList(STRING *string, UBYTE *text, size_t size);
static STATUS CopyTextFromStringAnsi(STRING *string, UBYTE **text, size_t *size);
static STATUS CopyTextFromStringUnicode(STRING *string, UBYTE **text, size_t *size);
static STATUS CopyToNewStringAnsi(STRING **string, const UBYTE *text);
static STATUS CopyToNewStringUnicode(STRING **string, const UBYTE *text);
static STATUS FreeStringList(STRING *string);

static USHORT STR_atoi(UBYTE ch);
static void STR_itoa(ULONG number, UBYTE *buf, UBYTE base);

const OSDOBJCLASS string_font_obj_class = { CreateStringFontObject, DrawStringFontObj, DeleteStringFontObj };
const OSDOBJCLASS list_string_font_obj_class = { CreateListStringFontObject, DrawStringFontObj, DeleteListStringFontObj};

/* Create StringFont Object                                                               */
/* This simple calls the object creation routine                                        */
/* Prototype                                                                            */
/* STATUS CreateStringFontObject(void *obj, TAG *tag)                                     */
/* Parameters                                                                           */
/* � obj                                                                                */
/* � tag                                                                                */
/* Return                                                                               */
/* � OK                                                                                 */
/* � ILLEGAL_PARAMETER                                                                  */
/* � OUT_OF_MEMORY                                                                      */
static STATUS CreateStringFontObject(const void *obj, TAG *tag)
{
    STATUS status;
    OSDOBJSTRINGFONT *str_obj;

    if ((status = CreateObject(obj, tag, sizeof(OSDOBJSTRINGFONT))) != OK)
    {
        return(status);
    }
    if((str_obj = LocateTagMemory(*tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }
    str_obj->class = &string_font_obj_class;
    str_obj->font_format = ((OSDOBJSTRINGFONT_C*)obj)->font_format;
    str_obj->lm = ((OSDOBJSTRINGFONT_C*)obj)->lm;
    str_obj->rm = ((OSDOBJSTRINGFONT_C*)obj)->rm;
    str_obj->tm = ((OSDOBJSTRINGFONT_C*)obj)->tm;
    str_obj->bm = ((OSDOBJSTRINGFONT_C*)obj)->bm;
    str_obj->string = NULL;  /* there is no string at creation */

    /* Ensure margins are not to large for object */
    if(((str_obj->lm + str_obj->rm) > str_obj->width)||
       ((str_obj->tm + str_obj->bm) > str_obj->height))
    {
        DeleteStringFontObj(*tag);
        return(ERROR);
    }

    return(OK);
}

static STATUS CreateListStringFontObject(const void *obj, TAG *tag)
{
    OSDOBJSTRINGFONT *str_obj;
    STATUS status;

    /* create the basic object type */
    if ((status = CreateStringFontObject(obj, tag)) != OK)
    {
        return(status);
    }
    if((str_obj = LocateTagMemory(*tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    /* fill-in the correct class */
    str_obj->class = &list_string_font_obj_class;

    status = CreateListObjExtension(*tag, ((OSDOBJLISTSTRINGFONT_C*)obj)->Callback);
    if(status)
    {
        DeleteStringFontObj(*tag);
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
/* STATUS DrawStringFontObj(TAG obj);                                                      */
/* Parameters                                                                           */
/* � obj                                                                                */
/* Return                                                                               */
/* � OK                                                                                 */
#define TEXT_BUFFER 512

static STATUS DrawStringFontObj(TAG tag, enum DR_OPT option)
{
    OSDOBJSTRINGFONT *obj;
    STATUS s = OK;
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
            CopyTextFromStringList(obj->string, text, sizeof(text)-1);
            s = DrawMultiTextFontObj(tag, obj->font_format, obj->lm, obj->rm, obj->tm, obj->bm, text);
        }
    }
    return(s);
}

/* Delete                                                                              */
/* Calls support routine to delete an object                                           */
/* after freeing string memory                                                         */
/* Prototype                                                                           */
/* STATUS DeleteStringFontObj(TAG obj);                                                   */
/* Parameters                                                                          */
/* � obj                                                                               */
/* Return                                                                              */
/* � OK                                                                                */
static STATUS DeleteStringFontObj(TAG tag)
{
    OSDOBJSTRINGFONT *obj;

    if((obj = LocateTagMemory(tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    FreeStringList(obj->string);

    return(FreeTagMemory(tag));
}

static STATUS DeleteListStringFontObj(TAG tag)
{
    DeleteListObjExtension(tag);

    return(DeleteStringFontObj(tag));
}

STATUS APISetStringFontObjText(TAG tag, const UBYTE *text)
{
    OSDOBJSTRINGFONT *obj;
    STATUS status=ERROR;

    if (((obj = LocateTagMemory(tag, OBJECT)) != NULL) &&
        (text != NULL))
    {
        if (OSDOBJSpecificType(obj) == OSDOBJ_TYPE_STRING_FONT)
        {
            FreeStringList(obj->string);

            if (*text != DVB_UNICODE_PRE)
            {
                status = CopyToNewStringAnsi(&obj->string, text);
            }
            else
            {
                status = CopyToNewStringUnicode(&obj->string, text);
            }
        }
    }
    return(status);
}

STATUS APIGetStringFontObjText(TAG tag, UBYTE *text, size_t length)
{
    OSDOBJSTRINGFONT *obj;

    if ((obj = LocateTagMemory(tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    if ((OSDOBJSpecificType(obj) == OSDOBJ_TYPE_STRING_FONT) &&
        (obj->string != NULL))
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

    if ( (*(string->str) < 0x20) && (*(string->str) != 0x00) && (*(string->str) != NDS_REVERSED_HEBREW)  )
    {   /* copy any DVB prefix characters once only! */
        *text = *(string->str);
        ++text;
        --size;
    }

    do
    {
        if (*(string->str)!=DVB_UNICODE_PRE)
        {
            s = CopyTextFromStringAnsi(string, &text, &size);
        }
        else
        {
            s = CopyTextFromStringUnicode(string, &text, &size);
        }
        string = string->next;
        if(!string) break;

    } while( (s != OK) && (size > 0));

    return(OK);
}

/* copies the chars out of string upto size bytes and modifies size to keep space left */
/* text is also updated */
/* return ERROR if should keep going */
/*        OK if all space used up in dest, or copy completed */
static STATUS CopyTextFromStringAnsi(STRING *string, UBYTE **text, size_t *size)
{
    size_t i;
    UBYTE *t_out;
    UBYTE *t_in;

    t_out = *text;
    if ( (*(string->str) < 0x20) && (*(string->str) != 0x00) && (*(string->str) != NDS_REVERSED_HEBREW) )
    {
        t_in = (string->str) + 1;
        i=1;
    } else {
        t_in = string->str;
        i=0;
    }

    for(; i<STRING_LENGTH; i++)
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

static STATUS CopyTextFromStringUnicode(STRING *string, UBYTE **text, size_t *size)
{
    size_t i;
    UBYTE *t_out;
    UBYTE *t_in;

    t_out = *text;
    t_in = (string->str) + 1;

    for(i=1; i<(STRING_LENGTH - 1); i+=2)
    {
        if(( *(t_in+1) || *t_in) && (*size > 2))
        {
            *(t_out++) = *(t_in++);
            *(t_out++) = *(t_in++);
            (*text)+=2;
            (*size)-=2;
        }
        else
        {
            *(t_out++) = '\0';
            *(t_out) = '\0';
            return(OK);
        }
    }
    return(ERROR);
}

/* allocates string object to take text */
/* returns ERROR if can't allocate space */
/* copy beginign of list to supplied pointer */
static STATUS CopyToNewStringAnsi(STRING **string, const UBYTE *text)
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
        
        if ((*text < 0x20) && (*text != 0x00) && (*text < NDS_REVERSED_HEBREW))
        {
            *t_out = *text;
            ++t_out;
            i=1;
            if ((*t_in < 0x20) && (*t_in != 0x00) && (*text < NDS_REVERSED_HEBREW))
            {
                ++t_in;
            }
        } else {
            i=0;
        }

        for(; i < STRING_LENGTH; i++)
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

static STATUS CopyToNewStringUnicode(STRING **string, const UBYTE *text)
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
        if (*text == DVB_UNICODE_PRE)
        {
            *t_out = DVB_UNICODE_PRE;
            ++t_out;
            i=1;
            if (*t_in == DVB_UNICODE_PRE)
            {
                ++t_in;
            }
        } else {
            i=0;
        }

        for(; i < (STRING_LENGTH-1); i+=2)
        {
            if(*(t_in+1) || *t_in)
            {
                *t_out++ = *t_in++;
                *t_out++ = *t_in++;
            }
            else
            {
                *(t_out++) = '\0';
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

STATUS GetStringFontFontFormat(TAG tag, const FONT_FORMAT **font_format)
{
    OSDOBJSTRINGFONT *obj;

    if((obj = LocateTagMemory(tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    *font_format = obj->font_format;
    return(OK);

}

STATUS SetStringFontFontFormat(TAG tag, const FONT_FORMAT *font_format)
{
    OSDOBJSTRINGFONT *obj;

    if((obj = LocateTagMemory(tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    obj->font_format = font_format;
    return(OK);
}


STATUS SetStringFontMargin(TAG tag, USHORT lm, USHORT rm, USHORT tm, USHORT bm)
{
    OSDOBJSTRINGFONT *obj;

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

STATUS GetStringFontMargin(TAG tag, USHORT *lm, USHORT *rm, USHORT *tm, USHORT *bm)
{
    OSDOBJSTRINGFONT *obj;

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


/******************************************************************************
 *
 * Function Name :DvbStrLen                                                
 * Description   : Returns the number of bytes required to store a a NULL
 *                 terminated string, including the NULL terminator.
 * 
 * Arguments In  : string    The string in question
 * Modifies        length    Its length
 * Returns       : OK 
 *
 ******************************************************************************/
STATUS DvbStrLen(const UBYTE *string, USHORT *length)
{
    USHORT i = 0;

    switch (*string)
    {
    case DVB_UNICODE_PRE:
        {
            ++i;  /* Get past the DVB prefix */
            while (string[i] != 0x00 || string[i+1] != 0x00)
            {
                i+=2;
            }
            *length = i + 2; /* including the NULL */
        }
        break;

    default: /* Default should be a normal ANSI string */
    case DVB_CYRILLIC_PRE:
    case DVB_ARABIC_PRE:
    case DVB_GREEK_PRE:
    case DVB_HEBREW_PRE:
    case NDS_REVERSED_HEBREW:
    case DVB_LATIN5_PRE:
        {
            while ( string[i] != 0x00)
            {
                ++i;
            }
            *length = i + 1; /* including the NULL */
        }
        break;
    }

    return OK;
}


/******************************************************************************/
/* Function Name:  DvbStrCpy                                                  */
/*                                                                            */
/* Description: Copies the contents of src into dest, including the NULL and  */
/*              the DVB prefix character.                                     */
/******************************************************************************/
STATUS DvbStrCpy(UBYTE *dest, const UBYTE *src)
{
    USHORT i = 0;
    STATUS result;

    result = APIStrLen(src, &i);
    if (result==OK)
    {
        memcpy(dest, src, i);
    }

    return(result);
}


/******************************************************************************
 *
 * Function Name : DvbStrnCpy                                                 
 * Description   : Copies the first count bytes from src into dest, including 
 *                 the DVB prefix character, if present. If the length of src,
 *                 including its NULL terminator, is less than or equal to,
 *                 count bytes, then those bytes up to, and including, the 
 *                 terminator are copied. If src is longer, then only
 *                 (count - N) bytes are copied. N is the length of the 
 *                 applicable NULL terminator (2 for Unicode, 1 otherwise),
 *                 which is then attached to the end of the destination string.
 *                 For a unicode string if src is longer than count bytes and 
 *                 count bytes is even then in order to avoid partial copy of
 *                 last character, we are decrementing the count by 1.
 * 
 * Arguments In  : count     The number of bytes to be copied
 *                 src       The source string
 * Modifies      : dest      The destination string
 * Returns       : status    OK - entire NULL terminated src string copied ok  
 *                           NOT_OK - only (count - N) bytes copied
 *
 ******************************************************************************/
STATUS DvbStrnCpy(UBYTE *dest, const UBYTE *src, USHORT count)
{
    USHORT NumBytes = 0;
    UBYTE NullBytes=1;
    STATUS result;

    if (*src == DVB_UNICODE_PRE)
    {
        NullBytes = 2;
        /* In case of unicode string if count bytes is even then in order to avoid 
        partial copy of last character, we are decrementing the count by 1 */
        if((count > 0 ) && IS_EVEN(count))
        {
            count--;
        }
    }

    result = APIStrLen(src, &NumBytes);

    if (result==OK)
    {
        if (NumBytes <= count)
        {
            memcpy(dest, src, NumBytes);
        } 
        else 
        {
            memcpy(dest, src, count);
            memset((dest + count - NullBytes), 0, NullBytes);
            result = NOT_OK; 
        }
    }

    return(result);
}


/******************************************************************************/
/* Function Name:  DvbStrCmp                                                  */
/*                                                                            */
/* Description: Compares string1 and string2.                                 */
/******************************************************************************/
STATUS DvbStrCmp(const UBYTE *string1, const UBYTE *string2, BOOLEAN *same)
{
    USHORT str1Len=0;
    USHORT str2Len=0;
    USHORT i=0;
    STATUS result;

    result = APIStrLen(string1, &str1Len);
    result |= APIStrLen(string2, &str2Len);

    if (result==OK)
    {
        if (str1Len == str2Len)
        {
            *same = TRUE;
            for (; i<str1Len; ++i)
            {
                if (string1[i] != string2[i])
                {
                    *same = FALSE;
                    break;
                }
            }
        } 
        else 
        {
            *same = FALSE;
        }
    }
    else 
    {
        *same = FALSE;
    }

    return(result);
}


/****************************************************************************/
/* Function Name:  DvbStrCat                                                */
/*                                                                          */
/* Description: Appends the contents of src to the end of dest and puts a   */
/*      NULL terminator on the end.  No overflow checking is done.          */
/****************************************************************************/
STATUS DvbStrCat(UBYTE *dest, const UBYTE *src)
{
    USHORT srcIndex = 0;
    USHORT destIndex = 0;
    USHORT SrcLen=0;
    UBYTE NullBytes;
    STATUS result;
    
    result = APIStrLen(dest, &destIndex);
    result |= APIStrLen(src, &SrcLen);

    if (result==OK)
    {
        switch (*dest)
        {
        case DVB_CYRILLIC_PRE:
        case DVB_ARABIC_PRE:
        case DVB_GREEK_PRE:
        case DVB_HEBREW_PRE:
        case NDS_REVERSED_HEBREW:
        case DVB_LATIN5_PRE:
            if (*src == *dest)
            {
                ++srcIndex; /* get past the DVB prefix */
            }
            else if ((*src < 0x20) || (*src == NDS_REVERSED_HEBREW))
            {   /* src is NOT an ansi string */
                result = ERROR;
            }
            /* else   it is an ansi string, just carry on... */
            NullBytes = 1;

            break;
        case DVB_UNICODE_PRE:
            if (*src != *dest)
            {
                result = ERROR;
            }
            NullBytes = 2;

            ++srcIndex; /* get past the DVB prefix */
            break;
        default:
            NullBytes = 1;
            /* this should be a standard ANSI string */
            break;
        }

        if (result==OK)
        {
            destIndex -= NullBytes; /* APIStrLen returns length INCLUDING null bytes */
            for (; srcIndex < SrcLen; ++srcIndex, ++destIndex)
            {
                dest[destIndex] = src[srcIndex];
            }
        }
    }

    return(result);
}


/****************************************************************************/
/* Function Name:  APISprintf                                               */
/*                                                                          */
/* Description: API version of Sprintf.  The format string MUST be in ANSI, */
/*      and takes the form "%[n]{x|d|u|s}.  n is the number of bytes to be  */
/*      used to represent a parameter.  Numbers are 0 padded, strings are   */
/*      limited to n bytes (not padded to n bytes). n must be in decimal.   */
/*      Any string arguments must be DVB formatted strings in the same      */
/*      character set as charset.  Only the ANSI codes are used for numbers.*/
/*      The string returned in dest is a DVB standard string.               */
/****************************************************************************/
STATUS APISprintf(UBYTE charset, UBYTE *dest, const UBYTE *format, ...)
{
	va_list ArgList;
    USHORT  i=0, DestIndex=0;
    USHORT  accuracy=0;
    USHORT  StrLen = 0;
    
	if (dest == NULL) return ERROR;

	va_start(ArgList, format);

    if (charset != CHARSET_ANSI)
    {
        dest[0] = charset;
        ++DestIndex;
    }

    /* parse format and determine the types of arguments that need to be retreived. */
    APIStrLen(format, &StrLen);
    for (i=0; i<StrLen; ++i)
    {
        if (format[i] != '%')
        {   /* this will only really work for ANSI strings, but try simple convertion to UNICODE */
            if (charset == CHARSET_UNICODE)
            {
                dest[DestIndex++] = (UBYTE)0x00;
            }
            dest[DestIndex++] = format[i];
        } else {
            ++i;

            /* we have found an escape char, which one is it? Check for accuracy digit(s) first. */
            while ( isdigit(format[i]) )
            {
                accuracy *= 10;
                accuracy += (USHORT)STR_atoi(format[i]);
                ++i;
            } 

            switch(format[i])
            {
            case 's':
                {
                    UBYTE   *Str = NULL;
                    USHORT  Len = 0;
                    UBYTE   NumNulls = 1;

                    dest[DestIndex] = 0x00;
                    dest[DestIndex+1] = 0x00;
					/*lint -save -e* */
                    Str = va_arg(ArgList, UBYTE *);
					/*lint -restore */
                    APIStrLen(Str, &Len);

                    if ( (accuracy!=0) && (accuracy<Len) )
                    {   /* Null terminate the string at the max length */
                        if (charset != CHARSET_ANSI)
                        {   /* allow for the DVB character */
                            accuracy++;
                        }

                        Str[accuracy] = 0x00;
#ifdef DOUBLEBYTE_CHARSET_USED
                        if (charset == CHARSET_UNICODE)
                        {
                            Str[accuracy+1] = 0x00;
                        }
#endif
                    }

                    APIStrCat(dest, Str);
                    APIStrLen(Str, &Len);
#ifdef DOUBLEBYTE_CHARSET_USED
                    if (charset==CHARSET_UNICODE)
                    {
                        NumNulls = 2;
                    }
#endif
                    DestIndex += Len - NumNulls;
                    if ((charset != CHARSET_ANSI) && ((*Str < 0x20) || (*Str == NDS_REVERSED_HEBREW)) )
                    {   /* take off one for the DVB prefix character! */
                        DestIndex--;
                    }
                    accuracy = 0;
                }
                break;
			/* ULive01495257 */
            case 'D':
            case 'd':
                {
                    LONG   number = 0;
                    ULONG  unsigned_number = 0;
                    UBYTE   buf[32];
                    UBYTE   NumNulls = 1;
                    USHORT  Len = 0, j = 0;
                    UBYTE   offset = 0;
                    USHORT  max_len = accuracy;
                    BOOLEAN isNegative = FALSE;

#ifdef DOUBLEBYTE_CHARSET_USED
                    if (charset == CHARSET_UNICODE)
                    {
                        buf[0] = DVB_UNICODE_PRE;
                        ++offset;
                    }
#endif
					/*lint -save -e* */
                    number = va_arg(ArgList, LONG);
					/*lint -restore */
					
                    if ( number < 0 )
                    {
                        buf[offset++] = '-';
                        isNegative = TRUE;
                        /*unsigned_number = (ULONG)(~number) + 1UL; causes LINT warnings */
						unsigned_number = (ULONG)( number * ( -1 ) );
                    }
                    else
                    {
                        unsigned_number = (ULONG)number;
                    }

                    /* 'number' is now positive */
                    STR_itoa(unsigned_number, (UBYTE *)&(buf[offset]), (UBYTE)10);  /* base 10 */
#ifdef DOUBLEBYTE_CHARSET_USED
                    if (charset == CHARSET_UNICODE)
                    {
                        ANSIToUnicode((UBYTE *)&(buf[offset]), 32);
                        NumNulls = 2 + 1; /* Number of nulls plus DVB prefix character */
                    }
#endif

                    APIStrLen(buf, &Len); /* buff needs to be a real UNICODE string */

#ifdef DOUBLEBYTE_CHARSET_USED
                    if (charset == CHARSET_UNICODE)
                    {
                        max_len = accuracy*2;
                    }
#endif
                    while ((Len-NumNulls) < max_len)
                    {
#ifdef DOUBLEBYTE_CHARSET_USED
                        if (charset == CHARSET_UNICODE)
                        {
                            dest[DestIndex++] = 0x00;
                        }
#endif
                        dest[DestIndex++] = '0';
                        --accuracy;
                        --max_len;
#ifdef DOUBLEBYTE_CHARSET_USED
                        if (charset == CHARSET_UNICODE)
                        {
                            --max_len;
                        }
#endif
                    }

                    /* minus sign must be copied to buffer also */
                    if ( isNegative == TRUE )
                    {
                        --offset;
                    }

                    for (j=0; j < (Len - NumNulls); ++j, ++DestIndex)
                    {
                       dest[DestIndex] = buf[offset + j];
                    }

                    accuracy = 0;
                }            
                break;
            case 'X':
            case 'x':
            case 'U':
            case 'u':
                {
                    ULONG   number = 0;
                    UBYTE   buf[32];
                    UBYTE   NumNulls = 1;
                    USHORT  Len = 0, j = 0;
                    UBYTE   offset = 0;
                    USHORT  max_len = accuracy;

#ifdef DOUBLEBYTE_CHARSET_USED
                    if (charset == CHARSET_UNICODE)
                    {
                        buf[0] = DVB_UNICODE_PRE;
                        ++offset;
                    }
#endif
					/*lint -save -e* */
                    number = va_arg(ArgList, ULONG);
					/*lint -restore */
					
                    if (format[i] == 'x' || format[i] == 'X')
                    {
                        STR_itoa(number, (UBYTE *)&(buf[offset]), (UBYTE)16);  /* base 16 */
                    } 
                    else 
                    {
                        STR_itoa(number, (UBYTE *)&(buf[offset]), (UBYTE)10);  /* base 10 */
                    }
#ifdef DOUBLEBYTE_CHARSET_USED
                    if (charset == CHARSET_UNICODE)
                    {
                        ANSIToUnicode((UBYTE *)&(buf[offset]), 32);
                        NumNulls = 2 + 1; /* Number of nulls plus DVB prefix character */
                    }
#endif

                    APIStrLen(buf, &Len); /* buff needs to be a real UNICODE string */

#ifdef DOUBLEBYTE_CHARSET_USED
                    if (charset == CHARSET_UNICODE)
                    {
                        max_len = accuracy*2;
                    }
#endif
                    while ((Len-NumNulls) < max_len)
                    {
#ifdef DOUBLEBYTE_CHARSET_USED
                        if (charset == CHARSET_UNICODE)
                        {
                            dest[DestIndex++] = 0x00;
                        }
#endif
                        dest[DestIndex++] = '0';
                        --accuracy;
                        --max_len;
#ifdef DOUBLEBYTE_CHARSET_USED
                        if (charset == CHARSET_UNICODE)
                        {
                            --max_len;
                        }
#endif
                    }

                    for (j=0; j < (Len - NumNulls); ++j, ++DestIndex)
                    {
                       dest[DestIndex] = buf[offset + j];
                    }

                    accuracy = 0;
                }
                break;
            default:
                /* Unhandled escape char found */
                return ERROR;
            }
        } /* if format[i] */
    } /* for */

#ifdef DOUBLEBYTE_CHARSET_USED
    if (charset == CHARSET_UNICODE)
    {
        dest[DestIndex] = 0x00;
    }
#endif

    return OK;
}


static USHORT STR_atoi(UBYTE ch)
{
    USHORT ret;

    if (isdigit(ch))
    {
        ret = (USHORT)(ch - '0');
    } 
    else 
    {
        ret = 0;
    }

    return ret;
}


static void STR_itoa(ULONG number, UBYTE *buf, UBYTE base)
{
    ULONG NewNum = number;
    UBYTE CharCount = 1;

    while (NewNum >= base)
    {
        NewNum = NewNum/base;
        ++CharCount;
    }

    NewNum = number;

    buf[CharCount] = 0x00;
    while (CharCount != 0)
    {
        if ((base > 10) && ((NewNum%base) > 9))
        {
            buf[--CharCount] = (UBYTE)(NewNum%base) - 10 + 'A';
        } 
        else 
        {
            buf[--CharCount] = (UBYTE)(NewNum%base) + '0';
        }
        NewNum = NewNum / base;
    }
}


/******************************************************************************/
/* Function Name:  APIStrLen                                                  */
/*                                                                            */
/* Description: API version of StrLen                                         */
/*          Returns the number of bytes required to store a a NULL            */
/*          terminated string, not including the NULL terminator.             */
/******************************************************************************/
STATUS APIStrLen(const UBYTE *string, USHORT *length)
{
	STATUS status;

	if ((string == NULL) || (length == NULL))
	{
		status = ERROR;
	}
	else
	{
		status = DvbStrLen(string, length);
	}

	return(status);
}


/******************************************************************************/
/* Function Name:  APIStrCpy                                                  */
/*                                                                            */
/* Description: API version of DvbStrCopy                                     */
/*              Copies the contents of src into dest, including the NULL and  */
/*              the DVB prefix character.                                     */
/******************************************************************************/
STATUS APIStrCpy(UBYTE *dest, const UBYTE *src)
{
	STATUS status;

	if ((dest == NULL) || (src == NULL))
	{
		status = ERROR;
	}
	else
	{
		status = DvbStrCpy(dest, src);
	}

	return(status);
}


/******************************************************************************/
/* Function Name:  APIStrnCpy                                                 */
/*                                                                            */
/* Description: API version of DvbStrnCpy                                     */
/*      Copies the first count bytes from src into dest,                      */
/*      including the DVB prefix character.  If src is longer than count      */
/*      bytes, dest will not be NULL terminated.                              */
/*                                                                            */
/* Returns:     OK - the operation completed, NULL terminated string copied   */
/*              NOT_OK - Only part of the string copied, dest NOT NULL termd. */
/******************************************************************************/
STATUS APIStrnCpy(UBYTE *dest, const UBYTE *src, USHORT count)
{
	STATUS status;

	if ((dest == NULL) || (src == NULL))
	{
		status = ERROR;
	}
	else
	{
		status = DvbStrnCpy(dest, src, count);
	}

	return(status);
}


/******************************************************************************/
/* Function Name:  APIStrCmp                                                  */
/*                                                                            */
/* Description: API version of DvbStrCmp.                                     */
/*              Compares string1 and string2.                                 */
/******************************************************************************/
STATUS APIStrCmp(const UBYTE *string1, const UBYTE *string2, BOOLEAN *same)
{
	STATUS status;

	if ((string1 == NULL) || (string2 == NULL) || (same == NULL))
	{
		status = ERROR;
	}
	else
	{
		status = DvbStrCmp(string1, string2, same);
	}

	return(status);
}


/****************************************************************************/
/* Function Name:  APIStrCat                                                */
/*                                                                          */
/* Description: API version of DvbStrCat.                                   */
/*      Appends the contents of src to the end of dest and puts a           */
/*      NULL terminator on the end.  No overflow checking is done.          */
/****************************************************************************/
STATUS APIStrCat(UBYTE *dest, const UBYTE *src)
{
	STATUS status;

	if ((dest == NULL) || (src == NULL))
	{
		status = ERROR;
	}
	else
	{
		status = DvbStrCat(dest,src);
	}

	return(status);
}





