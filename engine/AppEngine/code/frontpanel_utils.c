/******************************************************************************
*           Copyright (c) 2009       : NDS - News Digital System              *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :                                                      *
*  File Name           :  Frontpanel_utils.c                                  *
*  Author              :  nitinr                                              *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with front panel display          *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*                                                                             *
******************************************************************************/

#include <time.h>
#include <string.h>

	/* API includes */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"

#include "apitype.h"
#include "apirtc.h"

#include "apisvm.h"
#include "apisienq.h"
/* AppEngine includes */
#include "memcfg.h"
#include "appbase.h"
#include "apigui.h"
#include "frontpanel.h"
#include "applog.h"

#define UNICODE_CHARACTER( unichar )        (UBYTE)(unichar&0x0FF)
#define UNICODE_CODEPAGE( unichar )         (UBYTE)((unichar>>8)&0x0FF)
#define MAKE_UNICODE( page, character )     (USHORT)((((u8)page)<<8) | ((u8)character))


USHORT GetCurrentTimeString(TIME_FORMAT format, UBYTE *time_str);
USHORT FrontPanel_GetOffset(UBYTE alignment, UBYTE cols, USHORT str_len);
BOOLEAN IsLatin9UniCodeString(USHORT *string, USHORT length);
BOOLEAN DetermineDVBCharset(USHORT *string, USHORT length,
    ULONG dvb_character_set);
STATUS convertJavaLatin9ToDVB(USHORT length, USHORT *javaLatin9String,
    UBYTE *dvbString, USHORT dvb_length);
STATUS Convert_Unicode_to_DVBString( UBYTE *ascii, USHORT *unicode, USHORT len);

/* Generate time buffer as per current hour format. */
USHORT GetCurrentTimeString(TIME_FORMAT format, UBYTE *time_str)
{
    STATUS status = ERROR;
    ANSI_TIME nds_ansi_tm = {0};
    ULONG ansi_time = 0;
    BOOLEAN am = TRUE;
    USHORT idx = 0;

    if (NULL != time_str)
    {
        /* get the current time and display it */
        status = ENGAPIAppBaseGetCurrentLocalTimeAsLong(&ansi_time);
        status |= ENGAPIAppBaseConvertAnsiTimeToAnsiTM(ansi_time,&nds_ansi_tm);
        if (OK == status)
        {
            if (format == HOURS_FORMAT_12 && nds_ansi_tm.tm_hour > 12)
            {
                am = FALSE;
                nds_ansi_tm.tm_hour -= 12;
            }

            /* Hours */
            time_str[idx++]   = (nds_ansi_tm.tm_hour / 10) + '0';
            time_str[idx++]   = (nds_ansi_tm.tm_hour % 10) + '0';
            time_str[idx++]	 = ':';

            /* minutes */
            time_str[idx++]   = (nds_ansi_tm.tm_min / 10) + '0';
            time_str[idx++]   = (nds_ansi_tm.tm_min % 10) + '0';

            if (format == HOURS_FORMAT_12)
            {
                time_str[idx++]   = ' ';
                time_str[idx++]   = am ? 'A' : 'P';
                time_str[idx++]   = 'M';
            }
            time_str[idx]   = '\0';
        }
    }
    return idx;
}

/* Get offset of the starting col of the front panel. */
USHORT FrontPanel_GetOffset(UBYTE alignment, UBYTE cols, USHORT str_len)
{
    USHORT offset = 0;
    SHORT  diff;

    switch (alignment)
    {
    case ALIGN_LEFT:
        offset = 0;
        break;
    case ALIGN_CENTRE:
        diff = cols - str_len;
        offset = (diff <= 0) ? 0 : diff/2;
        break;
    case ALIGN_RIGHT:
        diff = cols - str_len;
        offset = (diff <= 0) ? 0 : diff;
        break;
    default:
        break;
    }

    return offset;
}

/* Is this Latin9 Unicode string. */
BOOLEAN IsLatin9UniCodeString(USHORT *string, USHORT length)
{
    USHORT counter = 0;
    BOOLEAN flag = FALSE;
    UBYTE unicodepage = 0x00;
    UBYTE unichar = 0x00;

    if ((NULL != string) && (length > 0))
    {
        for (counter=0; counter<length; ++counter)
        {
            unichar = UNICODE_CHARACTER(string[counter]);
            unicodepage = UNICODE_CODEPAGE(string[counter]);

            if (unicodepage == 0x01)
            {
                if (!((unichar == 0x060) ||\
                    (unichar == 0x061) ||\
                    (unichar == 0x07D) ||\
                    (unichar == 0x07E) ||\
                    (unichar == 0x052) ||\
                    (unichar == 0x053) ||\
                    ( unichar == 0x078)))
                {
                    break;
                }
            }
            else if (unicodepage == 0x20)
            {
                if (!(unichar == 0x0AC))
                {
                    break;
                }
            }
            else if (unicodepage == 0x00)
            {
                /* We should assume this is Latin9 character */
            }
            else
            {
                break;
            }
        }

        if (counter == length)
        {
            flag = TRUE;
        }
    }
    return flag;
}

/* Determine DVB Char Set. */
BOOLEAN DetermineDVBCharset(USHORT *string, USHORT length,
    ULONG dvb_character_set)
{
    BOOLEAN match = FALSE;

    switch (dvb_character_set)
    {
    case DVB_LATIN9_PRE:
        match = IsLatin9UniCodeString(string,length);
        break;

    default:
        match = FALSE;
    }
    return match;
}

STATUS convertJavaLatin9ToDVB(USHORT length, USHORT *javaLatin9String,
    UBYTE *dvbString, USHORT dvb_length)
{
    USHORT counter = 0;
    UBYTE  unicodepage = 0;
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("convertJavaLatin9ToDVB"));

    if ((dvbString != NULL) && (javaLatin9String != NULL))
    {
        *dvbString++ = CHARSET_LATIN9;

        for (counter=0;((counter<length) && (counter<dvb_length)); ++counter)
        {
            unicodepage=UNICODE_CODEPAGE( javaLatin9String[counter]);

            /* Java Unicode chars */
            if (unicodepage == 0x01)
            {
                switch (javaLatin9String[counter])
                {
                case 0x017D:
                    *dvbString++ = 0xB4;
                    break;
                case 0x017E:
                    *dvbString++ = 0xB8;
                    break;
                case 0x0152:
                    *dvbString++ = 0xBC;
                    break;
                case 0x0153:
                    *dvbString++ = 0xBD;
                    break;
                case 0x0178:
                    *dvbString++ = 0xBE;
                    break;
                case 0x0160:
                    *dvbString++ = 0xA6;
                    break;
                case 0x0161:
                    *dvbString++ = 0xA8;
                    break;
                }
            }
            else if (unicodepage == 0x20)
            {
                switch (javaLatin9String[counter])
                {
                    case 0x20AC:
                        *dvbString++ = 0xA4;
                        break;
                }
            }
            else if (unicodepage == 0x00)
            {
                /* ASCII mapping, ignoring codepage */
                *dvbString++ = UNICODE_CHARACTER( javaLatin9String[counter] );
            }
        }
        *dvbString++ = '\0';
        status = OK;
    }
    EPGE_EXIT_DBG(("convertJavaLatin9ToDVB"));
    return status;
}

STATUS Convert_Unicode_to_DVBString( UBYTE *ascii, USHORT *unicode, USHORT len)
{
    BOOLEAN match = FALSE;

    match = DetermineDVBCharset(unicode, len, DVB_LATIN9_PRE);
    if (match != TRUE)
        return ERROR;

    convertJavaLatin9ToDVB(len, unicode, ascii,
        MAX_FRONT_PANEL_ALPHA_NUMERIC_LENGTH);

    return OK;
}

