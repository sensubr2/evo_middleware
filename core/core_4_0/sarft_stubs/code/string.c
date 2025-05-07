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
*  $Revision:   1.1  $$Author:   janakiramr  $$Date:   Jul 12 2007 14:44:36  $
*
******************************************************************************/

#include <string.h> /* for memcpy */
#include <stdio.h>  /* for va_list */
#include <stdarg.h> /* for va_arg */
#include <ctype.h>  /* for isdigit */

#include "type.h"
#include "apitype.h"
#include "apigui.h"
//#include "apigui32.h"
//#include "davinciapi.h"  /* hDavinciCanvas */
//#include "legacygraphics.h"

static USHORT STR_atoi(UBYTE ch);
static void STR_itoa(ULONG number, UBYTE *buf, UBYTE base);
static USHORT DecodeQuotedChar( UBYTE * p_dest, const UBYTE * p_src);
STATUS DvbStrLen(const UBYTE *string, USHORT *length);
STATUS DvbStrCpy(UBYTE *dest, const UBYTE *src);
STATUS DvbStrnCpy(UBYTE *dest, const UBYTE *src, USHORT count);
STATUS DvbStrCmp(const UBYTE *string1, const UBYTE *string2, BOOLEAN *same);
STATUS DvbStrCat(UBYTE *dest, const UBYTE *src);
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
    /* See http://www.dvb.org/technology/standards/a038r3.tm1217r14.dEN300468.V1.8.1.pdf
       Please refer to the page number 73,character code table specified in table A.4. */
    case DVB_8859_EXT_PRE:
        {
            i += 3;  /* Get past the DVB prefix */
            while ( string[i] != 0x00)
            {
                ++i;
            }
            *length = i + 1; /* including the NULL */
        }
        break;

    default: /* Default should be a normal ANSI string */
    case DVB_CYRILLIC_PRE:
    case DVB_ARABIC_PRE:
    case DVB_GREEK_PRE:
    case DVB_HEBREW_PRE:
    case NDS_REVERSED_HEBREW:
    case DVB_LATIN9_PRE:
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
        case DVB_LATIN9_PRE:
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
        /* See http://www.dvb.org/technology/standards/a038r3.tm1217r14.dEN300468.V1.8.1.pdf
        Please refer to the page number 73,character code table specified in table A.4. */
        case DVB_8859_EXT_PRE:
            if (*src == *dest)
            {
                srcIndex += 3; /* get past the DVB prefix */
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
                    Str = va_arg(ArgList, UBYTE *);
                    APIStrLen(Str, &Len);

                    if ( (accuracy!=0) && (accuracy<Len) )
                    {   /* Null terminate the string at the max length */
                        if (charset != CHARSET_ANSI)
                        {   /* allow for the DVB character */
                            accuracy++;
                        }

                        Str[accuracy] = 0x00;
                        if (charset == CHARSET_UNICODE)
                        {
                            Str[accuracy+1] = 0x00;
                        }
                    }

                    APIStrCat(dest, Str);
                    APIStrLen(Str, &Len);
                    if (charset==CHARSET_UNICODE)
                    {
                        NumNulls = 2;
                    }
                    DestIndex += Len - NumNulls;
                    if ((charset != CHARSET_ANSI) && ((*Str < 0x20) || (*Str == NDS_REVERSED_HEBREW)) )
                    {   /* take off one for the DVB prefix character! */
                        DestIndex--;
                    }
                    accuracy = 0;
                }
                break;
            case 'O':
            case 'o':
            case 'X':
            case 'x':
            case 'D':
            case 'd':
            case 'U':
            case 'u':
                {
#define MAX_BUF_LEN (32)
                    ULONG   number = 0;
                    UBYTE   buf[MAX_BUF_LEN];
                    UBYTE bufIndex = 0;
                    UBYTE   NumNulls = 1;
                    USHORT  Len = 0, j = 0;
                    UBYTE   offset = 0;
                    USHORT  max_len = accuracy;

                    if (charset == CHARSET_UNICODE)
                    {
                        buf[0] = DVB_UNICODE_PRE;
                        ++offset;
                    }

                    number = va_arg(ArgList, ULONG);
                    if (format[i] == 'o' || format[i] == 'O')
                    {
                        STR_itoa(number, (UBYTE *)&(buf[offset]), (UBYTE)8);  /* base 8 */
                    }
                    else if (format[i] == 'x' || format[i] == 'X')
                    {
                        STR_itoa(number, (UBYTE *)&(buf[offset]), (UBYTE)16);  /* base 16 */
                    }
                    else
                    {
                        STR_itoa(number, (UBYTE *)&(buf[offset]), (UBYTE)10);  /* base 10 */
                    }

                    if (charset == CHARSET_UNICODE)
                    {
                        ANSIToUnicode((UBYTE *)&(buf[offset]), MAX_BUF_LEN - offset);
                        NumNulls = 2 + 1; /* Number of nulls plus DVB prefix character */
                    }

                    APIStrLen(buf, &Len); /* buff needs to be a real UNICODE string */

                    if (charset == CHARSET_UNICODE)
                    {
                        max_len = accuracy*2;
                    }
                    while ((Len-NumNulls) < max_len)
                    {
                        if (charset == CHARSET_UNICODE)
                        {
                            dest[DestIndex++] = 0x00;
                        }
                        dest[DestIndex++] = '0';
                        --accuracy;
                        --max_len;
                        if (charset == CHARSET_UNICODE)
                        {
                            --max_len;
                        }
                    }

                    for (j = 0; j < (Len - NumNulls); ++j, ++DestIndex)
                    {
                       bufIndex = offset + j;
                       if (bufIndex >= MAX_BUF_LEN)
                           break;
                       dest[DestIndex] = buf[bufIndex];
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

    if (charset == CHARSET_UNICODE)
    {
        dest[DestIndex] = 0x00;
    }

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
/*          terminated string, including the NULL terminator.             */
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



/*******************************************************************************
*
*  Function Name : APIStripAgpHtmlTags
*  Description   : Remove all HTML tags from a zero terminated string of chars in
*                : src buffer and copy to destination buffer.  Truncates string
*                : if destination buffer is too short.  APG-HTML is a sub-set of
*                : HTML.
*
*  Parameters    : UBYTE *dest - Destination buffer
*                : UBYTE *src - Source Buffer
*                : USHORT BufferLength - Destination buffer length
*  Changes       :
*  Returns       : OK
*
******************************************************************************/
STATUS APIStripApgHtmlTags(UBYTE *dest, const UBYTE *src, USHORT buffer_length)
{
  USHORT i, dest_idx;
  BOOLEAN tag_started = FALSE;

  /* remove tags and decode escaped-quoted-characters */
  /* ensure there is room for the null terminator */
  for(i = 0, dest_idx = 0; (dest_idx < (buffer_length - 1)) && (src[i] != '\0'); i++)
  {
    if(tag_started == TRUE)
    {
      if(src[i] == '>')
      {
        tag_started = FALSE;
      }
    }
    else
    {
      if(src[i] == '<')
      {
        tag_started = TRUE;
      }
      else if(src[i] == '&')
      {
        i += DecodeQuotedChar(dest++, &src[i]);
        dest_idx++;
      }
      else
      {
        *dest++ = src[i];
        dest_idx++;
      }
    }
  }
  *dest = '\0';

  return OK;
}


/*******************************************************************************
*
*  Function Name : DecodeQuotedChar
*  Description   : Used for decoding Agp_html strings. An Escaped character is
*                : decoded.
*
*                : Escaped quoted characters take the form "&#XX;" where XX is
*                : is a decimal value. XX can be one - three characters long
*
*  Parameters    : UBYTE *p_dest - Destination buffer
*                : UBYTE *p_src - Source Buffer
*  Changes       :
*  Returns       : Number of characters in the source after the '&' that have
*                : been consumed.  Use as a skip value on source buffer.
*
******************************************************************************/
USHORT DecodeQuotedChar( UBYTE * p_dest, const UBYTE * p_src)
{
  #define DIGIT_START_OFFSET 2
  #define MAX_QUOTE_CHAR_DIGITS 3
  UBYTE digits_idx;
  USHORT src_skipped = 0;
  USHORT code = 0;
  BOOLEAN valid = TRUE;


  /* in case we have a syntax error, copy the '&' to destination as default */
  *p_dest = *p_src;

  if((p_src[0] == '&') && (p_src[1] == '#'))
  {
    for(digits_idx = 0; (digits_idx < MAX_QUOTE_CHAR_DIGITS) && valid; digits_idx++)
    {
      if(p_src[DIGIT_START_OFFSET + digits_idx] == ';')
      {
        break;
      }
      else
      {
        if(isdigit(p_src[DIGIT_START_OFFSET + digits_idx]))
        {
          code = (code * 10) + (p_src[DIGIT_START_OFFSET + digits_idx] - '0');
        }
        else
        {
          valid = FALSE;
        }
      }
    }

    if(valid && (digits_idx < MAX_QUOTE_CHAR_DIGITS) && (code < 255))
    {
      src_skipped = 2 + digits_idx;
      *p_dest = (UBYTE)code;
    }
  }
  return src_skipped;
}
#define UNICODE_STR_LENGTH  1024
#define SIZE_OF_TEXTBUF (430) /* enough chars for one line */


void ANSIToUnicode(UBYTE *str, int max_size)
{
    static UBYTE Buf[UNICODE_STR_LENGTH] = { 0 };
    unsigned int i = 0;

    if (max_size > UNICODE_STR_LENGTH)
    {
        max_size = UNICODE_STR_LENGTH;
    }
    memcpy (Buf, str, max_size);

    Buf[UNICODE_STR_LENGTH - 1] = 0; /* Null termination  in case max_size >= UNICODE_STR_LENGTH */

    for (i=0; (i < strlen((char *)Buf)) && (i*2 < (unsigned int)(max_size - 3)); ++i) /* '3' will make sure that, we don't overflow the buffer when 'max_size' is an odd number */
    {
        if (Buf[i] == DVB_NEW_LINE_SB)
        {
            str[(2*i)] = (UBYTE)((DVB_NEW_LINE_DB & 0xFF00) >> 8);
            str[(2*i)+1] = (UBYTE)((DVB_NEW_LINE_DB & 0x00FF));
        } else if (Buf[i] == DVB_EMPHASIS_ON_SB) {
            str[(2*i)] = (UBYTE)((DVB_EMPHASIS_ON_DB & 0xFF00) >> 8);
            str[(2*i)+1] = (UBYTE)((DVB_EMPHASIS_ON_DB & 0x00FF));
        } else if (Buf[i] == DVB_EMPHASIS_OFF_SB) {
            str[(2*i)] = (UBYTE)((DVB_EMPHASIS_OFF_DB & 0xFF00) >> 8);
            str[(2*i)+1] = (UBYTE)((DVB_EMPHASIS_OFF_DB & 0x00FF));
        } else {
            str[(2*i)] = 0x00;
            str[(2*i)+1] = Buf[i];
        }
    }

    str[2*i] = 0x00;
    str[(2*i)+1] = 0x00;
}

