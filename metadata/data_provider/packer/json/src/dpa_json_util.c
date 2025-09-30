
/*****************************************************************************
*  Copyright (c) 2013       : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  File Name           : dpa_json_util.c
*  Author              :
*  Originated          :
*
*  Description         :
*
*
******************************************************************************/
#ifdef METADATA_SIMULATOR
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <windows.h>

#include "metadata_types.h"
#include "dpa_json.h"
#include "vws_json.h"
#include "dpa_json_util.h"

#else
/* General includes */
#include "type.h"
#include "ucos.h"
#include "xtvtypes.h"
#include "device.h"

/*API Includes*/
#include "apitype.h"
#include "api_cmm.h"
#include "apixdbg.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apirtc.h"

#include <time.h>
#include "vws_json.h"
#include "dpa_json.h"
#include "dpa_json_util.h"
#include "dp_api.h"
#include "systemalarm.h"

#endif /* METADATA_SIMULATOR */

#ifdef ENABLE_LP64_SUPPORT
#include<stdint.h>
#endif

/* safec library */
#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif

#define JSON_PVR_FIELD_MAX_LENGTH   (64)

/*****************************************************************************
 *  Function Name : DPA_JSON_UTIL_ParseRestfulQueryString
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[IN]
 *
 *  \param[IN]
 *
 *  \param[OUT]
 *
 *
 *  \return
 *
 *****************************************************************************/
void DPA_JSON_UTIL_ParseRestfulQueryString(const UBYTE *query, USHORT query_len, USHORT *offset,
                                   const UBYTE **name, USHORT *name_len,
                                   const UBYTE **value, USHORT *value_len)
{
   *name_len = 0;
   *value_len = 0;

   for (; ((*offset) < query_len) && query[*offset]=='&'; (*offset)++); /* skip & */

   *name = query + (*offset);
   for (; (*offset) < query_len && query[*offset] && query[*offset] != '=' && query[*offset] != '&'; (*offset)++, (*name_len)++);

   if (query[*offset] == '=')
   {
      (*offset)++;
      *value = query + (*offset);
      for (; ((*offset) < query_len) && query[*offset] && query[*offset] != '&'; (*offset)++, (*value_len)++);
   }
   else
   {
      (*offset)++;
      *value = 0;
   }
}

/*****************************************************************************
 *  Function Name : DPA_JSON_UTIL_StringToLongLongInt
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[IN]
 *
 *  \param[IN]
 *
 *  \param[OUT]
 *
 *
 *  \return
 *
 *****************************************************************************/
unsigned long long DPA_JSON_UTIL_StringToLongLongInt(unsigned char *str)
{
    unsigned long long triplet = 0ULL;
    unsigned long long place_val = 1;
    int len = strlen((const char*)str);

    while (len)
    {
        triplet = triplet + ((str[len-1]-'0') * place_val);
        place_val *= 10;
        len--;
    }
    return triplet;
}

/******************************************************************************
 *  Function Name : DPA_JSON_UTIL_GetWordFromPath
 *****************************************************************************/
 /*!
 *  \brief          An interface to get word from path seperated by delimiter.
 *
 *  \param[IN]      src_str - String to parse (contains params)
 *
 *  \param[IN]      delimiter - Delimiter used for separtaion
 *
 *  \param[OUT]      keyword - to store parsed keyword
 *
 *
 *  \return         returns word end offset in the string
 *
 *****************************************************************************/

USHORT DPA_JSON_UTIL_GetWordFromPath(const UBYTE *src_str, UBYTE *keyword, UBYTE delimiter)
{
    USHORT count = 0;
    memset(keyword,0,strlen((char *)keyword));

    if (*src_str == delimiter)
    {
        src_str++;
        count++;
    }
    while ((*src_str) && (*src_str != delimiter))
    {
        *keyword++ = *src_str++;
        count++;
    }

    *keyword = '\0';
    return count;
}

/*****************************************************************************
* Function Name : DPA_JSON_UTIL_GetTimeStringForJSON()
* Description   : Gets the time in string for JSON
* Returns       :
*****************************************************************************/
void DPA_JSON_UTIL_GetTimeStringForJSON( unsigned long long startTime, UBYTE* typeStr)
{
    struct tm  ts;
    NDS_TIME nds_start_time = {0};

    memset(typeStr, 0, JSON_PVR_FIELD_MAX_LENGTH);

    /* Converting Epoch Time to Required Local format */
    APIAnsiTimeTypeToNdsTime((const ULONG *)&startTime, &nds_start_time);
#ifndef ENABLE_INFINITE_UX_SUPPORT
    APIConvertUtcTimeToLocalTime(&nds_start_time);
#endif /* ENABLE_INFINITE_UX_SUPPORT */
    APIConvertNdsTimeToAnsiTime(&nds_start_time, &ts);

    (void)strftime((char*)typeStr, JSON_PVR_FIELD_MAX_LENGTH, "%Y-%m-%dT%H:%M:%SZ", &ts);

    return ;
}

/*****************************************************************************
* Function Name : DPA_JSON_UTIL_GetTimeStringForJSON()
* Description   : Gets the time in string for JSON
* Returns       :
*****************************************************************************/
void DPA_JSON_UTIL_GetGMTTimeStringForJSON( unsigned long long startTime, UBYTE* typeStr)
{
    struct tm  ts;
    NDS_TIME nds_start_time = {0};

    memset(typeStr, 0, JSON_PVR_FIELD_MAX_LENGTH);

    /* Converting Epoch Time to Required Local format */
    APIAnsiTimeTypeToNdsTime((const ULONG *)&startTime, &nds_start_time);
    APIConvertNdsTimeToAnsiTime(&nds_start_time, &ts);

    (void)strftime((char*)typeStr, JSON_PVR_FIELD_MAX_LENGTH, "%Y-%m-%dT%H:%M:%SZ", &ts);
}

/*****************************************************************************
* Function Name : DPA_JSON_UTIL_GetDurationStringForJSON()
* Description   : Gets the duration in string for JSON
* Returns       :
*****************************************************************************/
void DPA_JSON_UTIL_GetDurationStringForJSON( unsigned long long duration, UBYTE *typeStr, BOOLEAN is_secs_required)
{
    USHORT min = 0;
    USHORT hrs = 0;
    USHORT secs = 0;

    memset(typeStr, 0, JSON_PVR_FIELD_MAX_LENGTH);

    duration = duration/1000;
    hrs = (USHORT)(duration / 3600);
    min = (USHORT)((duration % 3600)/60);

    if(is_secs_required)
    {
        secs = duration % 60;
        sprintf((char*)typeStr,"%hu:%hu:%hu",hrs,min,secs);
    }
    else
    {
        sprintf((char*)typeStr,"%hu:%hu",hrs,min);
    }

    return ;
}

/******************************************************************************
 *  Function Name : DPA_JSON_UTIL_GetMimeTypeOfMediaRes
 *****************************************************************************/
 /*!
 *  \brief          An interface to get mine type of media resource.
 *
 *  \param[IN]      media_uri
 *
 *  \param[OUT]     mime_type - to store mime type of object
 *
 *  \return         *
 *****************************************************************************/
void DPA_JSON_UTIL_GetMimeTypeOfMediaRes(UBYTE *media_uri, UBYTE *mime_type)
{
    UBYTE *temp = NULL;

    /* find for last '.' char in given media_uri then check for mime-type words*/
    temp = (UBYTE *)strrchr((char *)media_uri,DOT_CHAR);

    if (temp != NULL)
    {
        ++temp;

        if(!(strcmp((char *)temp,MEDIA_FILE_EXTENSION_BMP)))
        {
            strcpy((char *)mime_type,MIME_TYPE_BMP_IMAGE);
        }
        else if(!(strcmp((char *)temp,MEDIA_FILE_EXTENSION_JPG)))
        {
            strcpy((char *)mime_type,MIME_TYPE_JPG_IMAGE);
        }
        else if(!(strcmp((char *)temp,MEDIA_FILE_EXTENSION_JPEG)))
        {
            strcpy((char *)mime_type,MIME_TYPE_JPEG_IMAGE);
        }
        else if(!(strcmp((char *)temp,MEDIA_FILE_EXTENSION_MPEG)))
        {
            /*.mpeg file is currently treated as image*/
            strcpy((char *)mime_type,MIME_TYPE_MPEG_IMAGE);
        }
        else if(!(strcmp((char *)temp,MEDIA_FILE_EXTENSION_PNG)))
        {
            strcpy((char *)mime_type,MIME_TYPE_PNG_IMAGE);
        }
        else
        {
            strcpy((char *)mime_type,MIME_TYPE_UNDEF);
        }
    }
    else
    {
        strcpy((char *)mime_type,MIME_TYPE_UNDEF);
    }
}

/*****************************************************************************
* Function Name : DPA_JSON_UTIL_ConvertAudioLanguagesPropertyToJSONFormat()
* Description   : Convert the audio languages property in planner to JSON format string
* Returns       : None.
*****************************************************************************/
void DPA_JSON_UTIL_ConvertAudioLanguagesPropertyToJSONFormat(VWS_JSON_Context_t* json_resp, UBYTE *data)
{
    DPA_JSON_UTIL_AUDIO_LANGS audio_langs = {0};
    UBYTE   json_str[DPA_TEMP_STRING_LENGTH_256B] = {0};
    UBYTE   json_str_index = 0;
    UBYTE   stream_index = 0;
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t data_len = 0;
#else
    ULONG   data_len = 0;
#endif
    if(NULL != data)
    {
        /* Blob data length field is 4 byte.
           So here taking 4 byte value as same as the way done while writing into DB in PVRQUERY_FormatContentQuery() */
        data_len = ((UBYTE *)data)[0];
        data_len |= ((UBYTE *)data)[1] << 8;
        data_len |= ((UBYTE *)data)[2] << 16;
        data_len |= ((UBYTE *)data)[3] << 24;

        if(data_len == sizeof(DPA_JSON_UTIL_AUDIO_LANGS))
        {
            memcpy(&audio_langs, (UBYTE *) data + sizeof(ULONG), data_len);

            if(audio_langs.num_of_lang > 0)
            {
                json_str[json_str_index++] = '[';

                for(stream_index = 0; stream_index < audio_langs.num_of_lang; ++stream_index)
                {
                    json_str[json_str_index++] = '"';
                    json_str[json_str_index++] = audio_langs.audio_lang_list[stream_index][0];
                    json_str[json_str_index++] = audio_langs.audio_lang_list[stream_index][1];
                    json_str[json_str_index++] = audio_langs.audio_lang_list[stream_index][2];
                    json_str[json_str_index++] = '"';

                    if((stream_index + 1) < audio_langs.num_of_lang)
                    {
                        json_str[json_str_index++] = ',';
                    }
                }

                json_str[json_str_index++] = ']';
                json_str[json_str_index++] = '\0';

                VWS_Format_JSON_Property_To_JSON(json_resp, "audioLanguages", (const char*)json_str);
            }
        }
    }
}

/*****************************************************************************
* Function Name : DPA_JSON_UTIL_ConvertSubtitleLanguagesPropertyToJSONFormat()
* Description   : Convert the subtitle languages property in planner to JSON format string
* Returns       : None.
*****************************************************************************/
void DPA_JSON_UTIL_ConvertSubtitleLanguagesPropertyToJSONFormat(VWS_JSON_Context_t* json_resp, UBYTE *data)
{
    DPA_JSON_UTIL_SUBTITLE_LANGS subtitle_langs = {0};
    UBYTE   json_str[DPA_TEMP_STRING_LENGTH_256B] = {0};
    UBYTE   json_str_index = 0;
    UBYTE   stream_index = 0;
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t data_len = 0;
#else
    ULONG   data_len = 0;
#endif

    if(NULL != data)
    {
        /* Blob data length field is 4 byte.
           So here taking 4 byte value as same as the way done while writing into DB in PVRQUERY_FormatContentQuery() */
        data_len = ((UBYTE *)data)[0];
        data_len |= ((UBYTE *)data)[1] << 8;
        data_len |= ((UBYTE *)data)[2] << 16;
        data_len |= ((UBYTE *)data)[3] << 24;

        if(data_len == sizeof(DPA_JSON_UTIL_SUBTITLE_LANGS))
        {
            memcpy(&subtitle_langs, (UBYTE *) data + sizeof(ULONG), data_len);

            if(subtitle_langs.num_of_lang > 0)
            {
                json_str[json_str_index++] = '[';

                for(stream_index = 0; stream_index < subtitle_langs.num_of_lang; ++stream_index)
                {
                    json_str[json_str_index++] = '"';
                    json_str[json_str_index++] = subtitle_langs.subtitle_lang_list[stream_index][0];
                    json_str[json_str_index++] = subtitle_langs.subtitle_lang_list[stream_index][1];
                    json_str[json_str_index++] = subtitle_langs.subtitle_lang_list[stream_index][2];
                    json_str[json_str_index++] = '"';

                    if((stream_index + 1) < subtitle_langs.num_of_lang)
                    {
                        json_str[json_str_index++] = ',';
                    }
                }

                json_str[json_str_index++] = ']';
                json_str[json_str_index++] = '\0';

                VWS_Format_JSON_Property_To_JSON(json_resp, "subtitleLanguages", (const char*)json_str);
            }
        }
    }
}
