/*****************************************************************************
*  Copyright (c) 2014  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      : Evolution PVR Metadata
*  Task/Module Name  : PVR
*  File Name         : json_parser_util_int.c
*  Author            : Dharmendra P
*  Originated        : 24/11/2014
*
*  Description       : This file contains implimentation to parse PPSC booking catalog item response
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607*/
/* ANSI Includes */
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <nds/xstd.h>

#ifdef DP_JSON_PERFORMANCE_DEBUG
#include <sys/time.h>
#endif
/* General Includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "locator.h"
#include "netutils.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "apirtc.h"
#include "rtc.h"

/*JSON parser includes*/
#include "json_parser_util_api.h"
#include "json_parser_util_int.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607*/

/* Maximum length of a number */
#define MAX_NUMBER_STRING_LENGTH        21

/* Maximum length of a boolean value */
#define MAX_BOOLEAN_STRING_LENGTH       10

#define JPU_LOG(_X_) 
#ifdef DP_JSON_PERFORMANCE_DEBUG
#define MICROSECONDS_IN_SECONDS     (1000000)
#define CONVERT_SEC_TO_MICROSEC(X)  (X * MICROSECONDS_IN_SECONDS)
#endif

static SYSTEM_STATUS JSON_PARSER_UTIL_INT_ReadBoolean(
                                                        uint8_t              * json,
                                                        uint32_t             json_length,
                                                        uint32_t             * ui_index,
                                                        JPU_API_BOOLEAN      * boolean);
static xint64_t JSON_PARSER_UTIL_INT_ConvertStringToNumber(const uint8_t* chrptr);
#ifdef DP_JSON_PERFORMANCE_DEBUG
/******************************************************************************
*  Function Name : JSON_BASE_UtilDiffTime
******************************************************************************/
/*!
*  \brief         This function will Returns difference in microseconds
*
*  \param         [in]pEndTime - End time
*                 [in]pStartTime - start time
*
*  \return        Returns difference in microseconds
***************************************************************************/
unsigned long JSON_BASE_UtilDiffTime( struct timeval *pEndTime, struct timeval *pStartTime)
{
    struct timeval tempTimeDiff;

    tempTimeDiff.tv_sec  = pEndTime->tv_sec  - pStartTime->tv_sec;
    tempTimeDiff.tv_usec = pEndTime->tv_usec - pStartTime->tv_usec;

    while ( tempTimeDiff.tv_usec < 0 )
    {
        tempTimeDiff.tv_usec += MICROSECONDS_IN_SECONDS;
        tempTimeDiff.tv_sec  -= 1;
    }

    return ( CONVERT_SEC_TO_MICROSEC(tempTimeDiff.tv_sec) + tempTimeDiff.tv_usec );
}

/******************************************************************************
*  Function Name : JSON_BASE_GetTime
******************************************************************************/
/*!
*  \brief         This function will gives the number of seconds and microseconds since the Epoch 
*
*  \param         [in]tv - structure timeval to get time
*
*  \return        return 0 for success, or -1 for failure 
***************************************************************************/
int JSON_BASE_GetTime(struct timeval *tv)
{
    return gettimeofday(tv, NULL);
}
#endif
/******************************************************************************
*  Function Name : JSON_PARSER_UTIL_INT_ReadBoolean
******************************************************************************/
/*!
*  \brief         This function will read bool and store in boolean variable
*
*  \param         [in]json - JSON body
*                 [in]json_length - length of JSON body.
*                 [in/out]ui_index - present index of JSON data being parsed
*                 [out]JPU_API_BOOLEAN - value
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - processed successfully.
***************************************************************************/
static SYSTEM_STATUS JSON_PARSER_UTIL_INT_ReadBoolean(
                                                        uint8_t              * json,
                                                        uint32_t             json_length,
                                                        uint32_t             * ui_index,
                                                        JPU_API_BOOLEAN      * boolean)
{
    SYSTEM_STATUS   status = SYSTEM_STATUS_NOT_OK;
    uint8_t         boolean_string[MAX_BOOLEAN_STRING_LENGTH] = {0};
    uint32_t        stored_index = 0;
    uint32_t        string_started = FALSE;

    for (; *ui_index < json_length; (*ui_index)++)
    {
        if ( ( ('t' == json[*ui_index]) || ('T' == json[*ui_index]) ||
                ('f' == json[*ui_index]) || ('F' == json[*ui_index]) ) &&
              (FALSE == string_started) )
        {
            stored_index = 0;
            string_started = TRUE;
            boolean_string[stored_index] = json[*ui_index];
            stored_index++;
        }
        else if (TRUE == string_started)
        {
            if ( ('e' == json[*ui_index]) || ('E' == json[*ui_index]) )
            {
                boolean_string[stored_index] = json[*ui_index];
                (*ui_index)++;
                stored_index++;

                status = SYSTEM_STATUS_OK;
                if (STRING_COMPARE(boolean_string, "true") == 0)
                {
                    *boolean = JPU_API_BOOLEAN_TRUE;
                }
                else if (STRING_COMPARE(boolean_string, "false") == 0)
                {
                    *boolean = JPU_API_BOOLEAN_FALSE;
                }
                else
                {
                    *boolean = JPU_API_BOOLEAN_UNDEF;
                    JPU_LOG(("Invalue boolean value %s", boolean_string));
                    status = SYSTEM_STATUS_NOT_OK;
                }
                break;
            }
            else
            {
                boolean_string[stored_index] = json[*ui_index];
                stored_index++;
                if (stored_index >= MAX_BOOLEAN_STRING_LENGTH)
                {
                    JPU_LOG(("Invalid boolean value greater than %d uint8_tacter long", MAX_BOOLEAN_STRING_LENGTH));
                    status = SYSTEM_STATUS_NOT_OK;
                    break;
                }
            }
        }
    }

    return (status);
}

/******************************************************************************
*  Function Name : JSON_BASE_ReadNumber
******************************************************************************/
/*!
*  \brief         This function will read number
*
*  \param         [in]json - JSON body
*                 [in]json_length - length of JSON body.
*                 [in/out]ui_index - present index of JSON data being parsed
*                 [out]number - value
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - processed successfully.
***************************************************************************/
SYSTEM_STATUS JSON_BASE_ReadNumber(
                uint8_t *   json,
                uint32_t    json_length,
                uint32_t *  ui_index,
                xint64_t *  number)
{
    SYSTEM_STATUS   status = SYSTEM_STATUS_NOT_OK;
    uint8_t         number_string[MAX_NUMBER_STRING_LENGTH] = {0};
    uint32_t        stored_index = 0;
    uint32_t        string_started = FALSE;

    for (; *ui_index < json_length; (*ui_index)++)
    {
        if ( ( ('-' == json[*ui_index]) ||
                ( ('0' <= json[*ui_index]) &&
                  ('9' >= json[*ui_index]))) &&
              (FALSE == string_started) )
        {
            stored_index = 0;
            string_started = TRUE;
            number_string[stored_index] = json[*ui_index];
            stored_index++;
        }
        else if (TRUE == string_started)
        {
            if ( (',' == json[*ui_index]) ||
                 ('}' == json[*ui_index]) )
            {
                *number = JSON_PARSER_UTIL_INT_ConvertStringToNumber(number_string);
                status = SYSTEM_STATUS_OK;
                break;
            }
            else
            {
                number_string[stored_index] = json[*ui_index];
                stored_index++;
                if (stored_index >= MAX_NUMBER_STRING_LENGTH)
                {
                    JPU_LOG(("Invalid number value greater than %d char long", MAX_NUMBER_STRING_LENGTH));
                    status = SYSTEM_STATUS_NOT_OK;
                    break;
                }
            }
        }
    }

    return (status);
}

static xint64_t JSON_PARSER_UTIL_INT_ConvertStringToNumber(const uint8_t* chrptr)
{
    xint64_t num = 0;
    int sign = 1;
    int scale=0;
    int subscale=0;
    int signsubscale=1;

    /*Check for sign*/
    if ('-' == *chrptr)
    {
        sign = -1;
        chrptr++;
    }

    /*Skip 0s*/
    /*Ex : 0.56*/
    while ('0' == *chrptr)
    {
        chrptr++;
    }

    /*convert number*/
    while (*chrptr>='0' && *chrptr<='9')
    {
        num = (num * 10.0) + (*chrptr++ - '0');
    }

    /*Fraction part*/
    if ('.' == *chrptr)
    {
        chrptr++;
        while (*chrptr>='0' && *chrptr<='9')
        {
            num = (num * 10.0) + (*chrptr++ - '0');
            scale--;
        }
    }

    /*Exponent form*/
    /*Ex : 1e5 this equals 100000 */
    if ('e' == *chrptr || 'E' == *chrptr)
    {
        chrptr++;
        if ('+' == *chrptr)
        {
            chrptr++;
        }
        else if ('-' == *chrptr)
        {
            signsubscale = -1;
            chrptr++;
        }
        while (*chrptr>='0' && *chrptr<='9')
        {
            subscale=(subscale*10)+(*chrptr++ - '0');
        }
    }

    num=sign * num * pow(10.0,(scale+subscale*signsubscale));

    return num;
}

/******************************************************************************
*  Function Name : JSON_BASE_GetValueType
******************************************************************************/
/*!
*  \brief         
* This function identifies the type of the string_value from given ui_index of the JSON.
*     Types of string_values supported are number, string, boolean, array, object.
*         Numbers = Starts with '-' or 0-9 and ends with ',' or '}'
*         String = Starts with '"' and ends with '"'
*         Boolean = Starts with 't' or 'f' and ends with 'e'
*         Array = Starts with '[' and ends with ']'
*         Object = Starts with '{' and ends with '}'
*
*  \param         [in]json - JSON body
*                 [in]json_length - length of JSON body.
*                 [in/out]ui_index - present index of JSON data being parsed
*                 [out]value_type - json value type
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - processed successfully.
***************************************************************************/
SYSTEM_STATUS JSON_BASE_GetValueType(
                    uint8_t *           json,
                    uint32_t            json_length,
                    uint32_t            ui_index,
                    JSON_VALUE_TYPE *   value_type)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    for (; ui_index < json_length; ui_index++)
    {
        if (JSON_PARSER_UTIL_DOUBLE_QUOTES == json[ui_index])
        {
            *value_type = JVT_STRING;
            status = SYSTEM_STATUS_OK;
            break;
        }
        else if ( ('t' == json[ui_index]) ||
                  ('T' == json[ui_index]) ||
                  ('f' == json[ui_index]) ||
                  ('F' == json[ui_index]) )
        {
            *value_type = JVT_BOOLEAN;
            status = SYSTEM_STATUS_OK;
            break;
        }
        else if ( ('-' == json[ui_index]) ||
                  ( ('0' <= json[ui_index]) &&
                    ('9' >= json[ui_index])) )
        {
            *value_type = JVT_NUMBER;
            status = SYSTEM_STATUS_OK;
            break;
        }
        else if ( ('n' == json[ui_index]) || ('N' == json[ui_index]) )
        {
            *value_type = JVT_NULL;
            status = SYSTEM_STATUS_OK;
            break;
        }
        else if ('{' == json[ui_index])
        {
            *value_type = JVT_OBJECT;
            status = SYSTEM_STATUS_OK;
            break;
        }
        else if ('}' == json[ui_index])
        {
            *value_type = JVT_OBJECT_END;
            status = SYSTEM_STATUS_OK;
            break;
        }
        else if ('[' == json[ui_index])
        {
            *value_type = JVT_ARRAY;
            status = SYSTEM_STATUS_OK;
            break;
        }
        else if (']' == json[ui_index])
        {
            *value_type = JVT_ARRAY_END;
            status = SYSTEM_STATUS_OK;
            break;
        }
    }

    return (status);
}

/******************************************************************************
*  Function Name : JSON_BASE_SkipCharacter
******************************************************************************/
/*!
*  \brief         This function will skip the character specified
*
*  \param         [in]json - JSON body
*                 [in]json_length - length of JSON body.
*                 [in/out]ui_index - present index of JSON data being parsed
*                 [in]skip_character - json character to be skipped
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - processed successfully.
***************************************************************************/
SYSTEM_STATUS JSON_BASE_SkipCharacter(
                    uint8_t *   json,
                    uint32_t    json_length,
                    uint32_t *  ui_index,
                    uint8_t     skip_character)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    for (; *ui_index < json_length; (*ui_index)++)
    {
        if (skip_character == json[*ui_index])
        {
            if ((!(*ui_index)) || (JSON_PARSER_UTIL_ESCAPE_CHARACTER != json[*ui_index - 1]))
            {
                (*ui_index)++;
                status = SYSTEM_STATUS_OK;
                break;
            }
        }
    }

    return (status);
}

/******************************************************************************
*  Function Name : JSON_BASE_SkipObject
******************************************************************************/
/*!
*  \brief         This function will skip the object specified
*
*  \param         [in]json - JSON body
*                 [in]json_length - length of JSON body.
*                 [in/out]ui_index - present index of JSON data being parsed
*                 [in]start_character - json start character to be skipped
*                 [in]end_character - json end character to be skipped
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - processed successfully.
***************************************************************************/
SYSTEM_STATUS JSON_BASE_SkipObject(
                    uint8_t *   json,
                    uint32_t    json_length,
                    uint32_t *  ui_index,
                    uint8_t     start_character,
                    uint8_t     end_character)
{
    SYSTEM_STATUS   status = SYSTEM_STATUS_NOT_OK;
    uint32_t        start_character_counter = 0;

    for (; *ui_index < json_length; (*ui_index)++)
    {
        if (start_character == json[*ui_index])
        {
            start_character_counter++;
        }
        else if (end_character == json[*ui_index])
        {
            if (0 == start_character_counter)
            {
                /* Found end character before start, this is not expected */
                status = SYSTEM_STATUS_NOT_OK;
                break;
            }
            else
            {
                start_character_counter--;

                if (0 == start_character_counter)
                {
                    /* Successfully skipped given object, including inner objects */
                    (*ui_index)++;
                    status = SYSTEM_STATUS_OK;
                    break;
                }
            }
        }
    }

    return (status);
}

/******************************************************************************
*  Function Name : JSON_BASE_SkipValue
******************************************************************************/
/*!
*  \brief         This function will skip json element based on value type
*
*  \param         [in]json - JSON body
*                 [in]json_length - length of JSON body.
*                 [in/out]ui_index - present index of JSON data being parsed
*                 [in]value_type - json value type
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - processed successfully.
***************************************************************************/
SYSTEM_STATUS JSON_BASE_SkipValue(
                    uint8_t *           json,
                    uint32_t            json_length,
                    uint32_t *          ui_index,
                    JSON_VALUE_TYPE     value_type)
{
    SYSTEM_STATUS              status = SYSTEM_STATUS_NOT_OK;
    xint64_t                   number_value;
    JPU_API_BOOLEAN            boolean_value = JPU_API_BOOLEAN_UNDEF;

    switch (value_type)
    {
        case JVT_NULL:
            if (!SYSTEM_STATUS_IS_OK((status = JSON_BASE_SkipCharacter(
                                                    json,
                                                    json_length,
                                                    ui_index,
                                                    'l'))))
            {
                JPU_LOG(("JSON_BASE_SkipCharacter(\") failed"));
            }
            status = SYSTEM_STATUS_OK;
            break;

        case JVT_NUMBER:
            if (!SYSTEM_STATUS_IS_OK((status = JSON_BASE_ReadNumber(
                                                    json,
                                                    json_length,
                                                    ui_index,
                                                    &number_value))))
            {
                JPU_LOG(("SYSTEM_STATUS_NOT_OK: JSON_BASE_ReadNumber() failed"));
            }
            break;

        case JVT_STRING:
            if (!SYSTEM_STATUS_IS_OK((status = JSON_BASE_SkipCharacter(
                                                    json,
                                                    json_length,
                                                    ui_index,
                                                    JSON_PARSER_UTIL_DOUBLE_QUOTES))))
            {
                JPU_LOG(("JSON_BASE_SkipCharacter(\") failed"));
            }
            else
            {
                if (!SYSTEM_STATUS_IS_OK((status = JSON_BASE_SkipCharacter(
                                                        json,
                                                        json_length,
                                                        ui_index,
                                                        JSON_PARSER_UTIL_DOUBLE_QUOTES))))
                {
                    JPU_LOG(("JSON_BASE_SkipCharacter(\") failed"));
                }
            }
            break;

        case JVT_BOOLEAN:
            if (!SYSTEM_STATUS_IS_OK((status = JSON_PARSER_UTIL_INT_ReadBoolean(
                                                    json,
                                                    json_length,
                                                    ui_index,
                                                    &boolean_value))))
            {
                JPU_LOG(("SYSTEM_STATUS_NOT_OK: JSON_PARSER_UTIL_INT_ReadBoolean() failed"));
            }
            break;

        case JVT_ARRAY:
            if (!SYSTEM_STATUS_IS_OK((status = JSON_BASE_SkipObject(
                                                    json,
                                                    json_length,
                                                    ui_index,
                                                    '[',
                                                    ']'))))
            {
                JPU_LOG(("JSON_BASE_SkipObject() for array failed"));
            }
            break;

        case JVT_ARRAY_END:
            if (!SYSTEM_STATUS_IS_OK((status = JSON_BASE_SkipCharacter(
                                                    json,
                                                    json_length,
                                                    ui_index,
                                                    ']'))))
            {
                JPU_LOG(("JSON_BASE_SkipCharacter(']') failed"));
            }
            break;

        case JVT_OBJECT:
            if (!SYSTEM_STATUS_IS_OK((status = JSON_BASE_SkipObject(
                                                    json,
                                                    json_length,
                                                    ui_index,
                                                    '{',
                                                    '}'))))
            {
                JPU_LOG(("JSON_BASE_SkipObject() for object failed"));
            }
            break;

        case JVT_OBJECT_END:
            if (!SYSTEM_STATUS_IS_OK((status = JSON_BASE_SkipCharacter(
                                                    json,
                                                    json_length,
                                                    ui_index,
                                                    '}'))))
            {
                JPU_LOG(("JSON_BASE_SkipCharacter('}') failed"));
            }
            break;

        default:
            JPU_LOG(("Invalud string_value type %d", value_type));
            status = SYSTEM_STATUS_NOT_OK;
            break;
    }

    return (status);
}

/******************************************************************************
*  Function Name : JSON_BASE_GetRootElement
******************************************************************************/
/*!
*  \brief         This function will get Index of the JSON Root element.
*
*  \param         [in]json - JSON body
*                 [in]json_length - length of JSON body.
*                 [in]root_element_name - key of root element
*                 [in/out]ui_index - present index of JSON data being parsed
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - processed successfully.
***************************************************************************/
SYSTEM_STATUS JSON_BASE_GetRootElement(
                    uint8_t *       json,
                    uint32_t        json_length,
                    uint8_t *       root_element_name,
                    uint32_t *      ui_index)
{
    SYSTEM_STATUS           status = SYSTEM_STATUS_OK;
    JSON_VALUE_TYPE         value_type;
    uint8_t                 string[JSON_PARSER_UTIL_MAX_KEY_NAME_LENGTH];
    uint32_t                string_length;
    bool                    read_root_element = FALSE;

    for (*ui_index = 0; *ui_index < json_length; /* Increment will be done as we go */)
    {
        if (FALSE == read_root_element)
        {
            if ('{' == json[*ui_index])
            {
                read_root_element = TRUE;
            }
            else
            {
                 (*ui_index)++;
            }
        }
        else
        {
            if (!SYSTEM_STATUS_IS_OK((status = JSON_BASE_GetValueType(
                                                    json,
                                                    json_length,
                                                    *ui_index,
                                                    &value_type))))
            {
                JPU_LOG(("JSON_BASE_GetValueType() failed in JPS_WAITING_FOR_ROOT_ELEMENT state"));
            }
            else if (JVT_OBJECT_END == value_type)
            {
                /* Parsing done, but not found given root element */
                status = SYSTEM_STATUS_NOT_OK;
            }
            else
            {
                string_length = JSON_PARSER_UTIL_MAX_KEY_NAME_LENGTH;
                MEMSET_TO_ZERO(string, JSON_PARSER_UTIL_MAX_KEY_NAME_LENGTH);
                status = JSON_BASE_ReadString(
                                json,
                                json_length,
                                ui_index,
                                NULL,
                                &string[0],
                                &string_length);
                if ((SYSTEM_STATUS_IS_OK(status)) && (string_length > 0))
                {
                    JPU_LOG(("Found root element \"%s\"", string));

                    if (!SYSTEM_STATUS_IS_OK((status = JSON_BASE_SkipCharacter(
                                                            json,
                                                            json_length,
                                                            ui_index,
                                                            ':'))))
                    {
                        JPU_LOG(("JSON_BASE_SkipCharacter(':') failed"));
                    }
                    else
                    {
                        if (STRING_COMPARE(string, root_element_name) == 0)
                        {
                            status = SYSTEM_STATUS_OK;
                            break;
                        }
                        else if (!SYSTEM_STATUS_IS_OK((status = JSON_BASE_GetValueType(
                                                                    json,
                                                                    json_length,
                                                                    *ui_index,
                                                                    &value_type))))
                        {
                            JPU_LOG(("ERROR: JSON_BASE_GetValueType() failed"));
                        }
                        else if (!SYSTEM_STATUS_IS_OK((status = JSON_BASE_SkipValue(
                                                                    json,
                                                                    json_length,
                                                                    ui_index,
                                                                    value_type))))
                        {
                            JPU_LOG(("ERROR: JSON_BASE_SkipValue(value_type: %d) failed", value_type));
                        }
                    }
                }
                else
                {
                    JPU_LOG(("SYSTEM_STATUS_NOT_OK: Missing root element"));
                    status = SYSTEM_STATUS_NOT_OK;
                }
            }
        }

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            break;
        }
    }

    return (status);
}

/******************************************************************************
*  Function Name : JSON_BASE_ReadValue
******************************************************************************/
/*!
*  \brief         This function will read value of Json element.
*
*  \param         [in]json - JSON body
*                 [in]json_length - length of JSON body.
*                 [in/out]ui_index - present index of JSON data being parsed
*                 [in]value_type - json value type
*                 [out]value - stored value
*                 [out]skip_value - whether to skip the json element or not
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - processed successfully.
***************************************************************************/
SYSTEM_STATUS JSON_BASE_ReadValue(
                uint8_t *               json,
                uint32_t                json_length,
                uint32_t *              ui_index,
                JSON_VALUE_TYPE         value_type,
                void *                  value,
                bool *                  skip_value)
{
    SYSTEM_STATUS           status = SYSTEM_STATUS_NOT_OK;
    JSON_STRING_OBJECT *    value_string;
    xint64_t *              value_number;
    JPU_API_BOOLEAN *       value_bool;

    if (NULL == skip_value)
    {
        JPU_LOG(("Invalid parameter"));
        status = SYSTEM_STATUS_NOT_OK;
    }
    else if (NULL == value)
    {
        JPU_LOG(("WARNING: value is null"));
        *skip_value = TRUE;
        status = SYSTEM_STATUS_OK;
    }
    else
    {
        *skip_value = FALSE;
        switch (value_type)
        {
            case JVT_STRING:
                value_string = (JSON_STRING_OBJECT *)value;

                value_string->length = JSON_MAX_STRING_VALUE_LENGTH;
                value_string->start_index = 0;
                if (!SYSTEM_STATUS_IS_OK((status = JSON_BASE_ReadString(
                                                        json,
                                                        json_length,
                                                        ui_index,
                                                        &(value_string->start_index),
                                                        NULL,
                                                        &(value_string->length)))))
                {
                    JPU_LOG(("ERROR: STRING Property read failed"));
                }
                break;

            case JVT_NUMBER:

                value_number = (xint64_t *)value;

                *value_number = 0;
                if (!SYSTEM_STATUS_IS_OK((status = JSON_BASE_ReadNumber(
                                                        json,
                                                        json_length,
                                                        ui_index,
                                                        value_number))))
                {
                    JPU_LOG(("ERROR: NUMBER Property read failed"));
                }
                break;

            case JVT_BOOLEAN:
                value_bool = (JPU_API_BOOLEAN *)value;

                *value_bool = JPU_API_BOOLEAN_UNDEF;
                if (!SYSTEM_STATUS_IS_OK((status = JSON_PARSER_UTIL_INT_ReadBoolean(
                                                        json,
                                                        json_length,
                                                        ui_index,
                                                        value_bool))))
                {
                    JPU_LOG(("ERROR: BOOL Property read failed"));
                }
                break;

            default:
                JPU_LOG(("Invalid JVT type %d", value_type));
                *skip_value = true;
                status = SYSTEM_STATUS_OK;
                break;
        }
    }

    return (status);
}

/******************************************************************************
*  Function Name : JSON_BASE_ReadString
******************************************************************************/
/*!
*  \brief         This function will read string and store in string variable
*
*  \param         [in]json - JSON body
*                 [in]json_length - length of JSON body.
*                 [in/out]ui_index - present index of JSON data being parsed
*                 [in]string_start_index - number of characters to skip in string
*                 [out]string - stored string
*                 [in/out]string_length - length of the string
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - processed successfully.
***************************************************************************/
SYSTEM_STATUS JSON_BASE_ReadString(
                uint8_t *   json,
                uint32_t    json_length,
                uint32_t *  ui_index,
                uint32_t *  string_start_index,
                uint8_t *   string,
                uint32_t *  string_length)
{
    SYSTEM_STATUS   status = SYSTEM_STATUS_NOT_OK;
    uint32_t        stored_index = 0;
    uint32_t        string_started = FALSE;

    for (; *ui_index < json_length; (*ui_index)++)
    {
        if ( (JSON_PARSER_UTIL_DOUBLE_QUOTES == json[*ui_index]) &&
             (FALSE == string_started) )
        {
            stored_index = 0;
            string_started = TRUE;
        }
        else if (TRUE == string_started)
        {
            if ((JSON_PARSER_UTIL_DOUBLE_QUOTES == json[*ui_index]) && (JSON_PARSER_UTIL_ESCAPE_CHARACTER != json[*ui_index - 1]))
            {
                *string_length = stored_index;
                (*ui_index)++;
                status = SYSTEM_STATUS_OK;
                break;
            }
            else
            {
                if ( (0 == stored_index) && (NULL != string_start_index) )
                {
                    *string_start_index = *ui_index;
                }

                if (NULL != string)
                {
                    string[stored_index] = json[*ui_index];
                    string[stored_index + 1] = '\0'; /* NULL terminated string */
                }

                stored_index++;
                if (stored_index >= *string_length)
                {
                    status = SYSTEM_STATUS_NOT_OK;
                    break;
                }
            }
        }
    }

    return (status);
}

