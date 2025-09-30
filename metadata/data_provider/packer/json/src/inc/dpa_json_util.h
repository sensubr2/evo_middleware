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
*
*  File Name           : dpa_json_util.h
*  Author              :
*  Originated          :
*
*  Description         :
*
*
******************************************************************************/

#ifndef DPA_JSON_UTIL_H_
#define DPA_JSON_UTIL_H_

/* API Includes */
#include "apitype.h"
#include "locator.h"

/******************************************************************************
###############################################################################
#                               Macros Section.                         #
###############################################################################
******************************************************************************/

#ifndef STRCMP
#define STRCMP(x,y)         (strcmp((const char *)x,(const char *)y) == 0)
#endif

#ifndef STRNCMP
#define STRNCMP(x,y,n)      (strncmp((const char *)x,(const char *)y,n) == 0)
#endif

#define GET_LONG_INT_PARAMVALUE(src_param,out_param) (sscanf((const char *)src_param,"%lu",out_param) > 0)
#define GET_SHORT_INT_PARAMVALUE(src_param,out_param) (sscanf((const char *)src_param,"%hu",out_param) > 0)
#define GET_SIGNED_SHORT_INT_PARAMVALUE(src_param,out_param) (sscanf((const char *)src_param,"%hd",out_param) > 0)

/* ENABLE_RCE_SUPPORT */
#define MEDIA_FILE_EXTENSION_BMP    "bmp"
#define MEDIA_FILE_EXTENSION_JPG    "jpg"
#define MEDIA_FILE_EXTENSION_JPEG   "jpeg"
#define MEDIA_FILE_EXTENSION_PNG    "png"
#define MEDIA_FILE_EXTENSION_MPEG   "mpeg"

#define MIME_TYPE_BMP_IMAGE     "image/bmp"
#define MIME_TYPE_JPG_IMAGE     "image/jpg"
#define MIME_TYPE_JPEG_IMAGE    "image/jpeg"
#define MIME_TYPE_PNG_IMAGE     "image/png"
#define MIME_TYPE_MPEG_IMAGE    "image/mpeg"

#define MIME_TYPE_UNDEF         "undef"
#define DVB_FORMAT_PREFIX       "dvb://"
#define DVB_PREFIX_LENGTH       (6)

#define DOT_CHAR '.'
/* ENABLE_RCE_SUPPORT */

#define DPA_JSON_UTIL_AUDIO_LANGUAGE_COUNT        (10)
#define DPA_JSON_UTIL_SUBTITLE_LANGUAGE_COUNT     (10)

/******************************************************************************
###############################################################################
#                               Structures.                          #
###############################################################################
******************************************************************************/

/*
 * Audio languages structure
 */
typedef struct  dpa_json_util_audio_langs
{
    USHORT num_of_lang;
    UBYTE  audio_lang_list[DPA_JSON_UTIL_AUDIO_LANGUAGE_COUNT][LANG_CODE_STR_LEN+1];
}DPA_JSON_UTIL_AUDIO_LANGS;

/*
 * Subtitle languages structure
 */
typedef struct  dpa_json_util_subtitle_langs
{
    USHORT num_of_lang;
    UBYTE  subtitle_lang_list[DPA_JSON_UTIL_SUBTITLE_LANGUAGE_COUNT][LANG_CODE_STR_LEN+1];
}DPA_JSON_UTIL_SUBTITLE_LANGS;

/******************************************************************************
###############################################################################
#                               Function prototypes.                          #
###############################################################################
******************************************************************************/

void
    DPA_JSON_UTIL_ParseRestfulQueryString(const UBYTE *query, USHORT query_len, USHORT *offset,
                                           const UBYTE **name, USHORT *name_len,
                                           const UBYTE **value, USHORT *value_len);

unsigned long long
    DPA_JSON_UTIL_StringToLongLongInt(unsigned char *str);

USHORT
    DPA_JSON_UTIL_GetWordFromPath(const UBYTE *src_str, UBYTE *keyword, UBYTE delimiter);

void DPA_JSON_UTIL_GetTimeStringForJSON( unsigned long long startTime, UBYTE* typeStr);

void DPA_JSON_UTIL_GetGMTTimeStringForJSON( unsigned long long startTime, UBYTE* typeStr);

void DPA_JSON_UTIL_GetDurationStringForJSON( unsigned long long duration, UBYTE *typeStr, BOOLEAN is_secs_required);

/* ENABLE_RCE_SUPPORT */

/******************************************************************************
 *  Function Name : DPA_JSON_UTIL_GetMimeTypeOfMediaRes
 *****************************************************************************/
 /*!
 *  \brief          An interface to get mine type of media resource.
 *
 *  \param[IN]      str - String to parse (contains params)
 *
 *  \param[OUT]     mime_type - to store mime type of object
 *
 *  \return         *
 *****************************************************************************/
void DPA_JSON_UTIL_GetMimeTypeOfMediaRes( UBYTE *str , UBYTE *mime_type);

/* ENABLE_RCE_SUPPORT */

void DPA_JSON_UTIL_ConvertAudioLanguagesPropertyToJSONFormat(VWS_JSON_Context_t* json_resp, UBYTE *data);

void DPA_JSON_UTIL_ConvertSubtitleLanguagesPropertyToJSONFormat(VWS_JSON_Context_t* json_resp, UBYTE *data);

#endif /* !DPA_JSON_UTIL_H_ */

