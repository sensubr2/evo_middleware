/******************************************************************************
*           Copyright (c) 2012       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :                                                      *
*  Task/Module Name    :  Webkit Module                 				      *
*  File Name           :  wkstrutil.c                                         *
*  Author              :  									                  *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  										              *
*                      :                                                      *
*                                                                             *
*******************************************************************************/

#include <string.h> /* for memcpy */
#include <stdio.h>  /* for va_list */
#include <stdarg.h> /* for va_arg */
#include <ctype.h>  /* for isdigit */

#include "type.h"
#include "apitype.h"
#include "apigui.h"
#include "wkdebug.h"
#include "wkstrutil.h"

#define WK_DBG(x) WK_UTIL_DBG(x)

#define IS_EVEN(i)             (!((i) & 0x01))
#define UNICODE_STR_LENGTH     (1024)



/* static functions */
static STATUS dvbStrLen(const UBYTE *string, USHORT *length);
static STATUS dvbStrCat(UBYTE *dest, const UBYTE *src);
static STATUS dvbStrCmp(const UBYTE *string1, const UBYTE *string2, BOOLEAN *same);
static STATUS dvbStrnCpy(UBYTE *dest, const UBYTE *src, USHORT count);
static STATUS dvbStrCpy(UBYTE *dest, const UBYTE *src);
static USHORT strAtoi(UBYTE str);
static void   strItoa(ULONG number, UBYTE *buf, UBYTE base);

#ifdef DOUBLEBYTE_CHARSET_USED
/* Currently this is used only if this define is enabled */
static void ansiToUnicode(UBYTE *str, int maxSize);
#endif

STATUS WKSTRUTIL_APIStrLen(const UBYTE *string, USHORT *length)
{
    STATUS status = ERROR;

    WK_ENTRY_DBG();
    if ((string == NULL) || (length == NULL)) {
        WK_ERROR_DBG(("Invalid Parameters"));
    } else {
    status = dvbStrLen(string, length);
        WK_DBG(("len [%d], status [%d]", *length, status));
    }

    WK_EXIT_DBG();
    return status;
}

STATUS WKSTRUTIL_APIStrCpy(UBYTE *dest, const UBYTE *src)
{
    STATUS status = ERROR;

    WK_ENTRY_DBG();
    if ((dest == NULL) || (src == NULL)) {
        WK_ERROR_DBG(("Invalid Parameters"));
    } else {
        status = dvbStrCpy(dest, src);
        WK_DBG(("dest [%s], src [%s], status [%d]", dest, src, status));
    }

    WK_EXIT_DBG();
    return status;
}

STATUS WKSTRUTIL_APIStrnCpy(UBYTE *dest, const UBYTE *src, USHORT count)
{
    STATUS status = ERROR;

    WK_ENTRY_DBG();
    if ((dest == NULL) || (src == NULL)) {
        WK_ERROR_DBG(("Invalid Parameters"));
    } else {
        status = dvbStrnCpy(dest, src, count);
        WK_DBG(("dest [%s], src [%s], count [%d], status [%d]", dest, src, count, status));
    }

    WK_EXIT_DBG();
    return status;
}

STATUS WKSTRUTIL_APIStrCmp(const UBYTE *string1, const UBYTE *string2, BOOLEAN *same)
{
    STATUS status = ERROR;

    WK_ENTRY_DBG();
    if ((string1 == NULL) || (string2 == NULL) || (same == NULL)) {
        WK_ERROR_DBG(("Invalid Parameters"));
    } else {
        status = dvbStrCmp(string1, string2, same);
        WK_DBG(("str1 [%s], srt2 [%s], same [%d], status [%d]", string1, string2, *same, status));
    }

    WK_EXIT_DBG();
    return status;
}

STATUS WKSTRUTIL_APIStrCat(UBYTE *dest, const UBYTE *src)
{
    STATUS status = ERROR;

    WK_ENTRY_DBG();
    if ((dest == NULL) || (src == NULL)) {
        WK_ERROR_DBG(("Invalid Parameters"));
    } else {
        status = dvbStrCat(dest, src);
        WK_DBG(("dest [%s], src [%s], status [%d]", dest, src, status));
    }

    WK_EXIT_DBG();
    return status;
}

STATUS WKSTRUTIL_APISprintf(UBYTE charset, UBYTE *dest, const UBYTE *format, ...)
{
    STATUS status = OK;
    va_list argList;
    USHORT  i=0, destIndex=0;
    USHORT  accuracy=0;
    USHORT  strLen = 0;

    WK_ENTRY_DBG();

    if (dest == NULL) {
        WK_ERROR_DBG(("Invalid Parameters"));
        status = ERROR;
    } else {
        va_start(argList, format);
        if (charset != CHARSET_ANSI) {
            dest[0] = charset;
            ++destIndex;
        }
        /* parse format and determine the types of arguments that need to be retreived. */
        WKSTRUTIL_APIStrLen(format, &strLen);
        for (i = 0; i < strLen; ++i) {
            if (format[i] != '%') {
                /* this will only really work for ANSI strings, but try simple convertion to UNICODE */
                if (charset == CHARSET_UNICODE) {
                    dest[destIndex++] = (UBYTE)0x00;
                }
                dest[destIndex++] = format[i];
            } else {
                ++i;
                /* we have found an escape char, which one is it? Check for accuracy digit(s) first. */
                while (isdigit(format[i])) {
                    accuracy *= 10;
                    accuracy += (USHORT)strAtoi(format[i]);
                    ++i;
                }
                switch(format[i]) {
                case 's':
                    {
                        UBYTE   *str = NULL;
                        USHORT  len = 0;
                        UBYTE   numNulls = 1;

                        dest[destIndex] = 0x00;
                        dest[destIndex+1] = 0x00;
                        str = va_arg(argList, UBYTE *);
                        WKSTRUTIL_APIStrLen(str, &len);
                        if ((accuracy!= 0) && (accuracy < len)) {
                            /* Null terminate the string at the max length */
                            if (charset != CHARSET_ANSI) {
                                /* allow for the DVB character */
                                accuracy++;
                            }
                            str[accuracy] = 0x00;
#ifdef DOUBLEBYTE_CHARSET_USED
                            if (charset == CHARSET_UNICODE) {
                                str[accuracy + 1] = 0x00;
                            }
#endif
                        }
                        WKSTRUTIL_APIStrCat(dest, str);
                        WKSTRUTIL_APIStrLen(str, &len);
#ifdef DOUBLEBYTE_CHARSET_USED
                        if (charset==CHARSET_UNICODE) {
                            numNulls = 2;
                        }
#endif
                        destIndex += len - numNulls;
                        if ((charset != CHARSET_ANSI) && ((*str < 0x20) || (*str == NDS_REVERSED_HEBREW))) {
                            /* take off one for the DVB prefix character! */
                            destIndex--;
                        }
                        accuracy = 0;
                    }
                    break;

                case 'X':
                case 'x':
                case 'D':
                case 'd':
                case 'U':
                case 'u':
                    {
                        ULONG   number = 0;
                        UBYTE   buf[32];
                        UBYTE   numNulls = 1;
                        USHORT  len = 0, j = 0;
                        UBYTE   offset = 0;
                        USHORT  maxLen = accuracy;

#ifdef DOUBLEBYTE_CHARSET_USED
                        if (charset == CHARSET_UNICODE) {
                            buf[0] = DVB_UNICODE_PRE;
                            ++offset;
                        }
#endif
                        number = va_arg(argList, ULONG);
                        if (format[i] == 'x' || format[i] == 'X') {
                            strItoa(number, (UBYTE *)&(buf[offset]), (UBYTE)16);  /* base 16 */
                        } else {
                            strItoa(number, (UBYTE *)&(buf[offset]), (UBYTE)10);  /* base 10 */
                        }
#ifdef DOUBLEBYTE_CHARSET_USED
                        if (charset == CHARSET_UNICODE) {
                            ansiToUnicode((UBYTE *)&(buf[offset]), 32);
                            numNulls = 2 + 1; /* Number of nulls plus DVB prefix character */
                        }
#endif
                        WKSTRUTIL_APIStrLen(buf, &len); /* buff needs to be a real UNICODE string */

#ifdef DOUBLEBYTE_CHARSET_USED
                        if (charset == CHARSET_UNICODE) {
                            maxLen = accuracy * 2;
                        }
#endif
                        while ((len - numNulls) < maxLen)  {
#ifdef DOUBLEBYTE_CHARSET_USED
                            if (charset == CHARSET_UNICODE) {
                                dest[destIndex++] = 0x00;
                            }
#endif
                            dest[destIndex++] = '0';
                            --accuracy;
                            --maxLen;
#ifdef DOUBLEBYTE_CHARSET_USED
                            if (charset == CHARSET_UNICODE) {
                                --maxLen;
                            }
#endif
                        }
                        for (j = 0; j < (len - numNulls); ++j, ++destIndex) {
                           dest[destIndex] = buf[offset + j];
                        }
                        accuracy = 0;
                    }
                    break;

                default:
                    /* Unhandled escape char found */
                    WK_ERROR_DBG(("Unhandled escape char found"));
                    status = ERROR;
                    break;
                }
            } /* if format[i] */
        } /* for */
#ifdef DOUBLEBYTE_CHARSET_USED
        if (charset == CHARSET_UNICODE) {
            dest[destIndex] = 0x00;
        }
#endif
    }

    WK_EXIT_DBG();
    return status;
}

static STATUS dvbStrLen(const UBYTE *string, USHORT *length)
{
    USHORT i = 0;

    switch (*string) {
        case DVB_UNICODE_PRE:
            {
                ++i;  /* Get past the DVB prefix */
                while (string[i] != 0x00 || string[i+1] != 0x00) {
                    i += 2;
                }
                *length = i + 2; /* including the NULL */
            }
            break;

        default:
        /* Default should be a normal ANSI string */
        case DVB_CYRILLIC_PRE:
        case DVB_ARABIC_PRE:
        case DVB_GREEK_PRE:
        case DVB_HEBREW_PRE:
        case NDS_REVERSED_HEBREW:
        case DVB_LATIN5_PRE:
            {
                while (string[i] != 0x00) {
                    ++i;
                }
                *length = i + 1; /* including the NULL */
            }
            break;
    }

    return OK;
}

static STATUS dvbStrCpy(UBYTE *dest, const UBYTE *src)
{
    USHORT i = 0;
    STATUS result;

    result = WKSTRUTIL_APIStrLen(src, &i);
    if (result == OK) {
        memcpy(dest, src, i);
    }

    return (result);
}

static STATUS dvbStrnCpy(UBYTE *dest, const UBYTE *src, USHORT count)
{
    USHORT numBytes = 0;
    UBYTE nullBytes = 1;
    STATUS result;

    if (*src == DVB_UNICODE_PRE) {
        nullBytes = 2;
        /* In case of unicode string if count bytes is even then in order to avoid
        partial copy of last character, we are decrementing the count by 1 */
        if((count > 0 ) && IS_EVEN(count)) {
            count--;
        }
    }

    result = WKSTRUTIL_APIStrLen(src, &numBytes);

    if (result == OK) {
        if (numBytes <= count) {
            memcpy(dest, src, numBytes);
        } else {
            memcpy(dest, src, count);
            memset((dest + count - nullBytes), 0, nullBytes);
            result = NOT_OK;
        }
    }

    return (result);
}

static STATUS dvbStrCmp(const UBYTE *string1, const UBYTE *string2, BOOLEAN *same)
{
    USHORT str1Len = 0;
    USHORT str2Len = 0;
    USHORT i = 0;
    STATUS result;

    result = WKSTRUTIL_APIStrLen(string1, &str1Len);
    result |= WKSTRUTIL_APIStrLen(string2, &str2Len);

    if (result == OK) {
        if (str1Len == str2Len) {
            *same = TRUE;
            for (; i<str1Len; ++i) {
                if (string1[i] != string2[i]) {
                    *same = FALSE;
                    break;
                }
            }
        } else {
            *same = FALSE;
        }
    } else {
        *same = FALSE;
    }

    return(result);
}

static STATUS dvbStrCat(UBYTE *dest, const UBYTE *src)
{
    USHORT srcIndex = 0;
    USHORT destIndex = 0;
    USHORT srcLen = 0;
    UBYTE nullBytes;
    STATUS result;

    result = WKSTRUTIL_APIStrLen(dest, &destIndex);
    result |= WKSTRUTIL_APIStrLen(src, &srcLen);

    if (result == OK) {
        switch (*dest) {
            case DVB_CYRILLIC_PRE:
            case DVB_ARABIC_PRE:
            case DVB_GREEK_PRE:
            case DVB_HEBREW_PRE:
            case NDS_REVERSED_HEBREW:
            case DVB_LATIN5_PRE:
                if (*src == *dest) {
                    /* get past the DVB prefix */
                    ++srcIndex;
                } else if ((*src < 0x20) || (*src == NDS_REVERSED_HEBREW)) {
                    /* src is NOT an ansi string */
                    result = ERROR;
                }
                /* else   it is an ansi string, just carry on... */
                nullBytes = 1;
                break;

            case DVB_UNICODE_PRE:
                if (*src != *dest) {
                    result = ERROR;
                }
                nullBytes = 2;
                ++srcIndex; /* get past the DVB prefix */
                break;

            default:
                nullBytes = 1;
                /* this should be a standard ANSI string */
                break;
        }
        if (result == OK) {
            destIndex -= nullBytes; /* APIStrLen returns length INCLUDING null bytes */
            for (; srcIndex < srcLen; ++srcIndex, ++destIndex) {
                dest[destIndex] = src[srcIndex];
            }
        }
    }

    return(result);
}

static USHORT strAtoi(UBYTE ch)
{
    USHORT ret;

    if (isdigit(ch)) {
        ret = (USHORT)(ch - '0');
    } else {
        ret = 0;
    }

    return ret;
}

static void strItoa(ULONG number, UBYTE *buff, UBYTE base)
{
    ULONG newNum = number;
    UBYTE charCount = 1;

    while (newNum >= base) {
        newNum = newNum/base;
        ++charCount;
    }
    newNum = number;
    buff[charCount] = 0x00;
    while (charCount != 0) {
        if ((base > 10) && ((newNum%base) > 9)) {
            buff[--charCount] = (UBYTE)(newNum%base) - 10 + 'A';
        } else {
            buff[--charCount] = (UBYTE)(newNum%base) + '0';
        }
        newNum = newNum / base;
    }

    return;
}


#ifdef DOUBLEBYTE_CHARSET_USED
/* Currently this is used only if this define is enabled */
static void ansiToUnicode(UBYTE *str, int maxSize)
{
    static UBYTE buff[UNICODE_STR_LENGTH] = { 0 };
    unsigned int i = 0;

    if (maxSize > UNICODE_STR_LENGTH) {
        maxSize = UNICODE_STR_LENGTH;
    }

    memcpy (buff, str, maxSize);

    /* Null termination  in case max_size >= UNICODE_STR_LENGTH */
    buff[UNICODE_STR_LENGTH - 1] = 0;

    /* '3' will make sure that, we don't overflow the buffer when 'max_size' is an odd number */
    for (i=0; (i < strlen((char *)buff)) && (i*2 < (unsigned int)(maxSize - 3)); ++i)  {
        if (buff[i] == DVB_NEW_LINE_SB) {
            str[(2*i)] = (UBYTE)((DVB_NEW_LINE_DB & 0xFF00) >> 8);
            str[(2*i)+1] = (UBYTE)((DVB_NEW_LINE_DB & 0x00FF));
        } else if (buff[i] == DVB_EMPHASIS_ON_SB) {
            str[(2*i)] = (UBYTE)((DVB_EMPHASIS_ON_DB & 0xFF00) >> 8);
            str[(2*i)+1] = (UBYTE)((DVB_EMPHASIS_ON_DB & 0x00FF));
        } else if (buff[i] == DVB_EMPHASIS_OFF_SB) {
            str[(2*i)] = (UBYTE)((DVB_EMPHASIS_OFF_DB & 0xFF00) >> 8);
            str[(2*i)+1] = (UBYTE)((DVB_EMPHASIS_OFF_DB & 0x00FF));
        } else {
            str[(2*i)] = 0x00;
            str[(2*i)+1] = buff[i];
        }
    }
    str[2*i] = 0x00;
    str[(2*i) + 1] = 0x00;

    return;
}

#endif


