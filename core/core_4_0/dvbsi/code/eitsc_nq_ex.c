/*****************************************************************************
 *  Copyright (c) 2001       : NDS
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Limited without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        : XTV Core
 *  Task/Module Name    : DVBSI: EIT Scheduler access
 *  File Name           : EITSC_NQ_EX.c
 *  Author              :
 *  Originated          :
 *
 *  Description         : This file is included as part of 'extended_event_descriptor'
 *                        output formatter. Currently the formatting is specific for TATASKY project.
 *
 *                        Feature:
 *                          - FEATURE_EXT_EVENT_INFO
 *                          - FEATURE_MHSI_SUPPORT
 *
 *                        Reference documents:
 *                          - SPA-PRP-639 Enhancements to Showcase Error.docx
 *                          - SPA-PRP-809 Enhancements to Showcase Error - Mobile Phone.docx
 *                          - SPA-PRP-528 Event Highlight in Guide with updated EE.pdf
 *
 ******************************************************************************/

/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* CMCF Includes */
#include "system_common.h"
#include "stdbool.h"

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apisienq.h"
#include "api_cmm.h"
#include "apisvm.h"
#include "apixdbg.h"
#include "apievent.h"
#include "apidbm.h"
#include "apicagen.h"
#include "api_event_property.h"

/* MHSI Includes */
#include "apimhsi.h"
#include "apimhsi_search.h"

/* Intermodule includes */
#include "enqutils.h"
#include "database.h"
#include "xt_t048.h"
#include "sienq.h"
#include "eitscan.h"
#include "eitsc.h"
#include "crcommon.h"
#include "crsmain.h"
#include "coredbg.h"
#include "si_nq.h"
#include "dvb.h"
#include "eitevent.h"

#define NULL_TERMINATOR           (0)
#define MAX_LANG_BYTES            (10)
#define UNICODE_CHAR_LENGTH       (2)


STATUS FormatExtendedEventInfo(MHSI_API_EXT_EVENT_INFO *mhsi_event_info,
                               USHORT *max_size,
                               UBYTE *event_description);

#ifdef DVB_ITEM_DESC_SUPPORT
static STATUS MHSIFormatItemDescUnicode(MHSI_API_EXT_EVENT_INFO *mhsi_event_info,
                                                        USHORT max_size,
                                                        USHORT *total_length_proc,
                                                        UBYTE *event_description);

static STATUS MHSIFormatItemDesc(MHSI_API_EXT_EVENT_INFO *mhsi_event_info,
                                                        USHORT max_size,
                                                        USHORT *total_length_proc,
                                                        UBYTE *event_description);


/*******************************************************************************
 *
 *  Function Name : MHSIFormatItemDescUnicode
 *  Description   : This function extracts the mhsi_event_info for an event
 *                  and prepare event_description using item descriptor[UNICODE].
 *
 *  Parameters    : MHSI_API_EXT_EVENT_INFO *mhsi_event_info - structure
 *                          corresponding to MHSI_API_EVENT_REQUEST_GET_EXT_EVENT_INFO
 *                  USHORT *max_size - max. length of event_description
 *                          (including string terminator)
 *                  USHORT *total_length_proc - total length of event_description
 *                          after formating
 *  Changes       : UBYTE *event_description - description of event
 *  Returns       : OK or NOT_OK
 *
 ******************************************************************************/
static STATUS MHSIFormatItemDescUnicode(MHSI_API_EXT_EVENT_INFO *mhsi_event_info,
                                                        USHORT max_size,
                                                        USHORT *total_length_proc,
                                                        UBYTE *event_description)
{
    UBYTE format_buffer[MAX_DVB_EXTENDED_EVENT_INFO_LENGTH] = {0};
    USHORT bytes_proc = 0;
    USHORT item_length = 0;
    UBYTE price_buffer[MAX_ITEM_DESC_LENGTH] = {0};

    format_buffer[bytes_proc] = DVB_UNICODE_PRE;
    bytes_proc++;

    if(mhsi_event_info->price != MHSI_INVALID_PRICE)
    {
       format_buffer[bytes_proc] = DVB_FIRST_BYTE_IN_DOUBLE_BYTE_DELIMITER;
        bytes_proc++;
        format_buffer[bytes_proc] = DVB_UNICODE_START_OF_TEXT;
        bytes_proc++;

        format_buffer[bytes_proc] = 0;
        bytes_proc++;
        format_buffer[bytes_proc] = '0';
        bytes_proc++;

        format_buffer[bytes_proc] = DVB_FIRST_BYTE_IN_DOUBLE_BYTE_DELIMITER;
        bytes_proc++;
        format_buffer[bytes_proc] = DVB_UNICODE_START_OF_TEXT;
        bytes_proc++;

        sprintf((char *)price_buffer, "Rs %d", mhsi_event_info->price);
        for(item_length = 0; item_length < strlen((char *)price_buffer); item_length++)
        {
            format_buffer[bytes_proc] = 0;
            bytes_proc++;
            format_buffer[bytes_proc] = price_buffer[item_length];
            bytes_proc++;
        }
    }

    if(strlen((char *)mhsi_event_info->unique_phone_identifier))
    {
        format_buffer[bytes_proc] = DVB_FIRST_BYTE_IN_DOUBLE_BYTE_DELIMITER;
        bytes_proc++;
        format_buffer[bytes_proc] = DVB_UNICODE_START_OF_TEXT;
        bytes_proc++;

        format_buffer[bytes_proc] = 0;
        bytes_proc++;
        format_buffer[bytes_proc] = '2';
        bytes_proc++;

        format_buffer[bytes_proc] = DVB_FIRST_BYTE_IN_DOUBLE_BYTE_DELIMITER;
        bytes_proc++;
        format_buffer[bytes_proc] = DVB_UNICODE_START_OF_TEXT;
        bytes_proc++;
        for(item_length = 0; item_length < strlen((char *)mhsi_event_info->unique_phone_identifier); item_length++)
        {
            format_buffer[bytes_proc] = 0;
            bytes_proc++;
            format_buffer[bytes_proc] = mhsi_event_info->unique_phone_identifier[item_length];
            bytes_proc++;
        }
    }
    if(strlen((char *)mhsi_event_info->style_id))
    {
        format_buffer[bytes_proc] = DVB_FIRST_BYTE_IN_DOUBLE_BYTE_DELIMITER;
        bytes_proc++;
        format_buffer[bytes_proc] = DVB_UNICODE_START_OF_TEXT;
        bytes_proc++;

        format_buffer[bytes_proc] = 0;
        bytes_proc++;
        format_buffer[bytes_proc] = '3';
        bytes_proc++;

        format_buffer[bytes_proc] = DVB_FIRST_BYTE_IN_DOUBLE_BYTE_DELIMITER;
        bytes_proc++;
        format_buffer[bytes_proc] = DVB_UNICODE_START_OF_TEXT;
        bytes_proc++;
        for(item_length = 0; item_length < strlen((char *)mhsi_event_info->style_id); item_length++)
        {
            format_buffer[bytes_proc] = 0;
            bytes_proc++;
            format_buffer[bytes_proc] = mhsi_event_info->style_id[item_length];
            bytes_proc++;
        }
    }

    if(mhsi_event_info->marketing_msg_length)
    {
        format_buffer[bytes_proc] = DVB_FIRST_BYTE_IN_DOUBLE_BYTE_DELIMITER;
        bytes_proc++;
        format_buffer[bytes_proc] = DVB_UNICODE_START_OF_TEXT;
        bytes_proc++;

        format_buffer[bytes_proc] = 0;
        bytes_proc++;
        format_buffer[bytes_proc] = '1';
        bytes_proc++;

        format_buffer[bytes_proc] = DVB_FIRST_BYTE_IN_DOUBLE_BYTE_DELIMITER;
        bytes_proc++;
        format_buffer[bytes_proc] = DVB_UNICODE_START_OF_TEXT;
        bytes_proc++;

        if(mhsi_event_info->marketing_msg[0] == DVB_UNICODE_PRE)
        {
            /* check if marketing_msg_length(including NULL and excluding DVB_UNICODE_PRE) is within available space
              (excluding DVB_FIRST_BYTE_IN_DOUBLE_BYTE_DELIMITER and DVB_UNICODE_END_OF_TEXT) */
            item_length = ((mhsi_event_info->marketing_msg_length - 1) < (max_size - (bytes_proc + 2))) ?
                                                        mhsi_event_info->marketing_msg_length - 1 :
                                                        (max_size - (bytes_proc + 2));
            /* remove NULL character */
            item_length = (item_length < UNICODE_CHAR_LENGTH) ?  0 : item_length - UNICODE_CHAR_LENGTH;

            /* copy except NULL charcter, as it will be added in end */
            memcpy(&(format_buffer[bytes_proc]), &(mhsi_event_info->marketing_msg[1]), item_length);
            bytes_proc += item_length;
        }
        else
        {
            /* check if twice of marketing_msg_length(including NULL) is within available space
               (excluding DVB_FIRST_BYTE_IN_DOUBLE_BYTE_DELIMITER and DVB_UNICODE_END_OF_TEXT) */
            mhsi_event_info->marketing_msg_length = ((2* mhsi_event_info->marketing_msg_length) < (max_size - (bytes_proc + 2))) ?
                                                        mhsi_event_info->marketing_msg_length :
                                                        (max_size - (bytes_proc + 2))/2;
            /* remove last odd character */
            mhsi_event_info->marketing_msg_length -= (mhsi_event_info->marketing_msg_length % 2);

            /* add prefix with 0, except NULL character */
            for(item_length = 0; item_length < mhsi_event_info->marketing_msg_length - 1; item_length++)
            {
                format_buffer[bytes_proc] = 0;
                bytes_proc++;
                format_buffer[bytes_proc] = mhsi_event_info->marketing_msg[item_length];
                bytes_proc++;
            }
        }
    }

    if(bytes_proc > 1) /*considering unicode prefix */
    {
        format_buffer[bytes_proc] = DVB_FIRST_BYTE_IN_DOUBLE_BYTE_DELIMITER;
        bytes_proc++;
        format_buffer[bytes_proc] = DVB_UNICODE_END_OF_TEXT;
        bytes_proc++;

        *total_length_proc = (bytes_proc > max_size)? max_size:bytes_proc;
        memcpy(event_description, &format_buffer, *total_length_proc);
    }
    else
    {
        *total_length_proc = 0;
    }
    return OK;
}


/*******************************************************************************
 *
 *  Function Name : MHSIFormatItemDesc
 *  Description   : This function extracts the mhsi_event_info for an event
 *                  and prepare event_description using item descriptor.
 *
 *  Parameters    : MHSI_API_EXT_EVENT_INFO *mhsi_event_info - structure
 *                          corresponding to MHSI_API_EVENT_REQUEST_GET_EXT_EVENT_INFO
 *                  USHORT *max_size - max. length of event_description
 *                          (including string terminator)
 *                  USHORT *total_length_proc - total length of event_description
 *                          after formating
 *  Changes       : UBYTE *event_description - description of event
 *  Returns       : OK or NOT_OK
 *
 ******************************************************************************/
static STATUS MHSIFormatItemDesc(MHSI_API_EXT_EVENT_INFO *mhsi_event_info,
                                                        USHORT max_size,
                                                        USHORT *total_length_proc,
                                                        UBYTE *event_description)
{
    UBYTE format_buffer[MAX_DVB_EXTENDED_EVENT_INFO_LENGTH] = {0};
    USHORT bytes_proc = 0;
    USHORT item_length = 0;
    UBYTE price_buffer[MAX_ITEM_DESC_LENGTH] = {0};

    if(mhsi_event_info->price != MHSI_INVALID_PRICE)
    {
        format_buffer[bytes_proc] = DVB_UNICODE_START_OF_TEXT;
        bytes_proc++;
        format_buffer[bytes_proc] = '0';
        bytes_proc++;

        format_buffer[bytes_proc] = DVB_UNICODE_START_OF_TEXT;
        bytes_proc++;

        sprintf((char *)price_buffer, "Rs %d", mhsi_event_info->price);
        memcpy(&(format_buffer[bytes_proc]), price_buffer, strlen((char *)price_buffer));
        bytes_proc += strlen((char *)price_buffer);
    }

    if(strlen((char *)mhsi_event_info->unique_phone_identifier))
    {
        format_buffer[bytes_proc] = DVB_UNICODE_START_OF_TEXT;
        bytes_proc++;
        format_buffer[bytes_proc] = '2';
        bytes_proc++;

        format_buffer[bytes_proc] = DVB_UNICODE_START_OF_TEXT;
        bytes_proc++;
        memcpy(&(format_buffer[bytes_proc]), mhsi_event_info->unique_phone_identifier,
                                                    strlen((char *)mhsi_event_info->unique_phone_identifier));
        bytes_proc += strlen((char *)mhsi_event_info->unique_phone_identifier);
    }

    if(strlen((char *)mhsi_event_info->style_id))
    {
        format_buffer[bytes_proc] = DVB_UNICODE_START_OF_TEXT;
        bytes_proc++;
        format_buffer[bytes_proc] = '3';
        bytes_proc++;

        format_buffer[bytes_proc] = DVB_UNICODE_START_OF_TEXT;
        bytes_proc++;
        memcpy(&(format_buffer[bytes_proc]), mhsi_event_info->style_id,
                                                    strlen((char *)mhsi_event_info->style_id));
        bytes_proc += strlen((char *)mhsi_event_info->style_id);
    }

    if(mhsi_event_info->marketing_msg_length)
    {
        format_buffer[bytes_proc] = DVB_UNICODE_START_OF_TEXT;
        bytes_proc++;
        format_buffer[bytes_proc] = '1';
        bytes_proc++;

        format_buffer[bytes_proc] = DVB_UNICODE_START_OF_TEXT;
        bytes_proc++;

        /* check if marketing_msg_length(including NULL) is within available space (excluding DVB_UNICODE_END_OF_TEXT) */
        item_length = (mhsi_event_info->marketing_msg_length < (max_size - (bytes_proc + 1))) ?
                                                        mhsi_event_info->marketing_msg_length :
                                                        (max_size - (bytes_proc + 1));
        /* remove NULL character */
        item_length = (item_length < 1) ?  0 : item_length - 1;

        /* copy except NULL charcter, as it will be added in end */
        memcpy(&(format_buffer[bytes_proc]), mhsi_event_info->marketing_msg, item_length);
        bytes_proc += item_length;
    }

    if(bytes_proc > 0)
    {
        format_buffer[bytes_proc] = DVB_UNICODE_END_OF_TEXT;
        bytes_proc++;

        *total_length_proc = (bytes_proc > max_size) ? max_size : bytes_proc;
        memcpy(event_description, &format_buffer, *total_length_proc);
    }
    else
    {
        *total_length_proc = 0;
    }

    return OK;
}
#endif

/*******************************************************************************
 *
 *  Function Name : FormatExtendedEventInfo
 *  Description   : This function extracts the mhsi_event_info for an event
 *                  and prepare event_description using item descriptor and event
 *                  synposis.
 *
 *  Parameters    : MHSI_API_EXT_EVENT_INFO *mhsi_event_info - structure
 *                          corresponding to MHSI_API_EVENT_REQUEST_GET_EXT_EVENT_INFO
 *                  USHORT *max_size - max. length of event_description
 *                          (including string terminator)
 *  Changes       : UBYTE *event_description - description of event
 *  Returns       : OK or NOT_OK
 *
 ******************************************************************************/
STATUS FormatExtendedEventInfo(MHSI_API_EXT_EVENT_INFO *mhsi_event_info,
                               USHORT *max_size,
                               UBYTE *event_description)
{
    STATUS status = NOT_OK;
    BOOLEAN is_unicode = FALSE;
    UBYTE preferred_language[MAX_LANG_BYTES];
    USHORT item_length = 0;
    USHORT total_length_proc = 0;

    GetLanguagesSetByApplication((char *)preferred_language);
    if (!strncmp((char *)preferred_language, "hin", 3))
    {
        is_unicode = TRUE;
    }

#ifdef DVB_ITEM_DESC_SUPPORT
    if (is_unicode)
    {
        MHSIFormatItemDescUnicode(mhsi_event_info, (*max_size - UNICODE_CHAR_LENGTH),
                                                            &total_length_proc, event_description);
    }
    else
    {
        MHSIFormatItemDesc(mhsi_event_info, (*max_size - 1), &total_length_proc, event_description);
    }
#endif

    if (mhsi_event_info->long_synopsis_length)
    {
        /* if prefered language is Hindi/Unicode suported */
        if(is_unicode)
        {
            /* check if long_synopsis is in unicode */
            if(mhsi_event_info->long_synopsis[0] == DVB_UNICODE_PRE)
            {
                /* check if long_synopsis_length(including NULL and excluding DVB_UNICODE_PRE) is within available space */
                item_length = ((mhsi_event_info->long_synopsis_length - 1) < (*max_size - total_length_proc)) ?
                                                            mhsi_event_info->long_synopsis_length - 1 :
                                                            (*max_size - total_length_proc);
                /* remove NULL character */
                item_length = (item_length < UNICODE_CHAR_LENGTH) ?  0 : item_length - UNICODE_CHAR_LENGTH;

                /* copy except NULL charcter, as it will be added in end */
                memcpy(event_description + total_length_proc, mhsi_event_info->long_synopsis, item_length);
                total_length_proc += item_length;
            }
            else /* if long_synopsis is not in unicode, convert */
            {
                /* check if (twice x long_synopsis_length) is available */
                mhsi_event_info->long_synopsis_length = ((2* mhsi_event_info->long_synopsis_length) < (*max_size - total_length_proc)) ?
                                                            mhsi_event_info->long_synopsis_length :
                                                            (*max_size - total_length_proc)/2;
                /* remove last odd character */
                mhsi_event_info->long_synopsis_length -= (mhsi_event_info->long_synopsis_length % 2);

                /* add prefix with 0, except NULL character */
                for(item_length = 0; item_length < mhsi_event_info->long_synopsis_length - 1; item_length++)
                {
                    *(event_description + total_length_proc) = 0;
                    ++(total_length_proc);
                    *(event_description + total_length_proc) = mhsi_event_info->long_synopsis[item_length];
                    ++(total_length_proc);
                }
            }
        }
        else /* if prefered language is not Unicode suported */
        {
            item_length = (mhsi_event_info->long_synopsis_length < (*max_size - total_length_proc)) ?
                                                mhsi_event_info->long_synopsis_length :
                                                (*max_size - total_length_proc);
            /* remove NULL character */
            item_length = (item_length < 1) ?  0 : item_length - 1;

            /* copy all except NULL character */
            memcpy(event_description + total_length_proc, mhsi_event_info->long_synopsis, item_length);
            total_length_proc += item_length;
        }
    }

    if (total_length_proc != 0)
    {
        if (is_unicode)
        {
            *(event_description + total_length_proc) = NULL_TERMINATOR;
            ++(total_length_proc);
            *(event_description + total_length_proc) = NULL_TERMINATOR;
            ++(total_length_proc);
        }
        else
        {
            *(event_description + total_length_proc) = NULL_TERMINATOR;
            ++(total_length_proc);
        }
        status = OK;
    }
    else
    {
        status = NOT_OK;
    }
    *max_size = total_length_proc;

    return (status);
}
