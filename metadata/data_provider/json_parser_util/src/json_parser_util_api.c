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
*  File Name         : json_parser_util_api.c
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
#include <nds/xstd.h>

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

#define JPU_LOG(_X_) 

/******************************************************************************
*  Function Name : JSON_PARSER_UTIL_API_ReadObject
******************************************************************************/
/*!
*  \brief         This API is used to read object in JSON
*
*  \param         [in]json - JSON body
*                 [in]json_length - length of JSON body.
*                 [in/out]ui_index - present index of JSON data being parsed
*                 [in/out]base_object - Pointer to object structure which needs to be filled
*                 [in]fill_object_callback - Function pointer used to fill the object structure
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to parse
*                 SYSTEM_STATUS_OK      - parsed successfully.
***************************************************************************/
SYSTEM_STATUS JSON_PARSER_UTIL_API_ReadObject(
                uint8_t *                   json,
                uint32_t                    json_length,
                uint32_t *                  ui_index,
                void *                      object,
                JSON_FILL_OBJECT_CALLBACK * fill_object_callback)
{
    SYSTEM_STATUS           status = SYSTEM_STATUS_NOT_OK;
    uint8_t                 string[JSON_PARSER_UTIL_MAX_KEY_NAME_LENGTH];
    uint32_t                string_length;
    JSON_VALUE_TYPE         value_type;
    bool                    skip_value;
    void *                  value;

    /* Skip '{' first */
    if (!SYSTEM_STATUS_IS_OK((status = JSON_BASE_SkipCharacter(
                                            json,
                                            json_length,
                                            ui_index,
                                            '{'))))
    {
        JPU_LOG(("ERROR: JSON_BASE_SkipCharacter() failed for '{' character"));
    }
    else
    {
        for (; *ui_index < json_length; /* Increment will be done by reading functions */)
        {
            /* Check for object end */
            if (!SYSTEM_STATUS_IS_OK(status = JSON_BASE_GetValueType(
                                                    json,
                                                    json_length,
                                                    *ui_index,
                                                    &value_type)))
            {
                JPU_LOG(("JSON_BASE_GetValueType() failed"));
            }
            else if (JVT_NULL == value_type)
            {
                /* Null object skip and terminate loop */
                if (!SYSTEM_STATUS_IS_OK((status = JSON_BASE_SkipValue(
                                                        json,
                                                        json_length,
                                                        ui_index,
                                                        value_type))))
                {
                    JPU_LOG(("ERROR: JSON_BASE_SkipValue() failed"));
                }
                break;
            }
            else if (JVT_OBJECT_END == value_type)
            {
                /* Skip end of the object character */
                if (!SYSTEM_STATUS_IS_OK((status = JSON_BASE_SkipCharacter(
                                                            json,
                                                            json_length,
                                                            ui_index,
                                                            '}'))))
                {
                    JPU_LOG(("JSON_BASE_SkipCharacter() failed"));
                }
                break;
            }
            else if (JVT_STRING != value_type)
            {
                JPU_LOG(("Parser expects string object, but found for value type [%d]", value_type));
                status = SYSTEM_STATUS_NOT_OK;
                break;
            }
            else
            {
                /* Extract next property */
                string_length = JSON_PARSER_UTIL_MAX_KEY_NAME_LENGTH;
                MEMSET_TO_ZERO(string, JSON_PARSER_UTIL_MAX_KEY_NAME_LENGTH);
                if (!SYSTEM_STATUS_IS_OK((status = JSON_BASE_ReadString(
                                                            json,
                                                            json_length,
                                                            ui_index,
                                                            NULL,
                                                            &string[0],
                                                            &string_length))))
                {
                    JPU_LOG(("ERROR: JSON_BASE_ReadString() failed"));
                    break;
                }
                else if (!SYSTEM_STATUS_IS_OK((status = JSON_BASE_SkipCharacter(
                                                            json,
                                                            json_length,
                                                            ui_index,
                                                            ':'))))
                {
                    JPU_LOG(("ERROR: JSON_BASE_SkipCharacter() failed"));
                    break;
                }
                /* Get the string_value type */
                if (!SYSTEM_STATUS_IS_OK((status = JSON_BASE_GetValueType(
                                                        json,
                                                        json_length,
                                                        *ui_index,
                                                        &value_type))))
                {
                    JPU_LOG(("ERROR: JSON_BASE_GetValueType() failed"));
                    break;
                }
                else
                {
                    skip_value = FALSE;
                    value = NULL;
                    JPU_LOG(("INFO: Found Object Property [%s] with type %d", string, value_type));

                    if (NULL != object)
                    {
                        if (!SYSTEM_STATUS_IS_OK((status = fill_object_callback(
                                                                json,
                                                                json_length,
                                                                ui_index,
                                                                object,
                                                                0,
                                                                &string[0],
                                                                value_type,
                                                                &value,
                                                                &skip_value))))
                        {
                            JPU_LOG(("fill_object_callback() failed"));
                        }
                        else if (NULL != value)
                        {
                            if (!SYSTEM_STATUS_IS_OK(status = JSON_BASE_ReadValue(
                                                                    json,
                                                                    json_length,
                                                                    ui_index,
                                                                    value_type,
                                                                    value,
                                                                    &skip_value)))
                            {
                                JPU_LOG(("ERROR: JSON_BASE_ReadValue() failed"));
                            }
                        }
                    }
                    else
                    {
                        /* Object values not required, so skip it */
                        skip_value = TRUE;
                    }

                    if (TRUE == skip_value)
                    {
                        JPU_LOG(("WARNING: Object Property [%s] Not Supported", string));

                        if (!SYSTEM_STATUS_IS_OK((status = JSON_BASE_SkipValue(
                                                                json,
                                                                json_length,
                                                                ui_index,
                                                                value_type))))
                        {
                            JPU_LOG(("ERROR: JSON_BASE_SkipValue() failed"));
                        }
                    }
                }

                if (!SYSTEM_STATUS_IS_OK(status))
                {
                    break;
                }
            }
        }
    }

    return (status);
}

/******************************************************************************
*  Function Name : JSON_PARSER_UTIL_API_ReadObjectArray
******************************************************************************/
/*!
*  \brief         This API is used to read object array in JSON.
*
*  \param         [in]json - JSON body
*                 [in]json_length - length of JSON body.
*                 [in/out]ui_index - present index of JSON data being parsed
*                 [in/out]total_objects - Number of objects in array which needs to extracted from JSON data
*                 [in/out]base_object_pointer - Pointer to object structure which needs to be filled
*                 [in]object_size - Size of object structure
*                 [in]fill_object_callback - Function pointer used to fill the object structure
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to parse
*                 SYSTEM_STATUS_OK      - parsed successfully.
***************************************************************************/
SYSTEM_STATUS JSON_PARSER_UTIL_API_ReadObjectArray(
                uint8_t *                       json,
                uint32_t                        json_length,
                uint32_t *                      ui_index,
                uint32_t *                      total_objects,
                void *                          base_object_pointer,
                uint32_t                        object_size,
                JSON_FILL_OBJECT_CALLBACK *     fill_object_callback)
{
    SYSTEM_STATUS           status = SYSTEM_STATUS_NOT_OK;
    JSON_VALUE_TYPE         value_type;
    uint32_t                stored_index = 0;
    void *                  object;

    /* Skip '[' first */
    if (!SYSTEM_STATUS_IS_OK((status = JSON_BASE_SkipCharacter(
                                            json,
                                            json_length,
                                            ui_index,
                                            '['))))
    {
        JPU_LOG(("ERROR: JSON_BASE_SkipCharacter() failed for '[' character"));
    }
    else
    {
        for (; *ui_index < json_length; /* Increment will be done by reading functions */)
        {
            /* Check for array end */
            if (!SYSTEM_STATUS_IS_OK(status = JSON_BASE_GetValueType(
                                                    json,
                                                    json_length,
                                                    *ui_index,
                                                    &value_type)))
            {
                JPU_LOG(("JSON_BASE_GetValueType() failed"));
            }
            else if (JVT_ARRAY_END == value_type)
            {
                /* Genere list parsing completed, quite the loop */
                if (!SYSTEM_STATUS_IS_OK((status = JSON_BASE_SkipCharacter(
                            json,
                            json_length,
                            ui_index,
                            ']'))))
                {
                    JPU_LOG(("JSON_BASE_SkipCharacter() failed"));
                }
                break;
            }
            else if (JVT_OBJECT == value_type)
            {
                if (stored_index < *total_objects)
                {
                    object = (void *)(((uint8_t *)base_object_pointer) + (object_size * stored_index));
                }
                else
                {
                    JPU_LOG(("ERROR: Array out of ui_index, array objects will not be stored"));
                    object = NULL;
                }
                if (!SYSTEM_STATUS_IS_OK((status = JSON_PARSER_UTIL_API_ReadObject(
                                json,
                                json_length,
                                ui_index,
                                object,
                                fill_object_callback))))
                {
                    JPU_LOG(("JSON_PARSER_UTIL_API_ReadObject() failed"));
                }
                else
                {
                    stored_index++;
                }
            }
            else
            {
                (*ui_index)++;
            }
        }
    }

    *total_objects = stored_index;

    return (status);
}

/******************************************************************************
*  Function Name : JSON_PARSER_UTIL_API_ExtractRootElementObject
******************************************************************************/
/*!
*  \brief         This is function called to parse json object
*
*  \param         [in]json - JSON body
*                 [in]json_length - length of JSON body.
*                 [in/out]object - Pointer to object structure which needs to be filled
*                 [in]key - key of the root lement to be processed
*                 [in]object_size - Size of object structure
*                 [in]user_tag - user tag
*                 [in]fill_object_callback - Function pointer used to fill the object structure
*                 [in]dump_object_callback - Function pointer used to process the object structure
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to parse
*                 SYSTEM_STATUS_OK      - parsed successfully.
***************************************************************************/
SYSTEM_STATUS JSON_PARSER_UTIL_API_ExtractRootElementObject(
                    uint8_t *       json,
                    uint32_t        json_length,
                    uint8_t *       key,
                    void *          object,
                    uint32_t        object_size,
                    void *          user_tag,
                    JSON_FILL_OBJECT_CALLBACK *     fill_object_callback,
                    JSON_DUMP_OBJECT_CALLBACK *     dump_object_callback)
{
    SYSTEM_STATUS       status = SYSTEM_STATUS_NOT_OK;
    uint32_t            ui_index = 0;

    MEMSET_TO_ZERO(object, object_size);

    if (!SYSTEM_STATUS_IS_OK((status = JSON_BASE_GetRootElement(
                                            json,
                                            json_length,
                                            key,
                                            &ui_index))))
    {
        JPU_LOG(("ERROR: JSON_BASE_GetRootElement() failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK((status = JSON_PARSER_UTIL_API_ReadObject(
                                                    json,
                                                    json_length,
                                                    &ui_index,
                                                    object,
                                                    fill_object_callback))))
    {
        JPU_LOG(("JSON_PARSER_UTIL_API_ReadObject() failed with 0x%08X", status));
    }
    else
    {
        dump_object_callback(json, object, user_tag);
    }

    return (status);
}

/******************************************************************************
*  Function Name : JSON_PARSER_UTIL_API_ExtractRootElementArray
******************************************************************************/
/*!
*  \brief         This reads root array with fill object callback and stores/dump the values with dump object callback.
*
*  \param         [in]json - JSON body
*                 [in]json_length - length of JSON body.
*                 [in/out]object - Pointer to object structure which needs to be filled
*                 [in]key - key of the root lement to be processed
*                 [in/out]num_objects_parsed - number of objects parsed
*                 [in]user_tag -  user tag
*                 [in]initialise_callback -  Function pointer used to initialise object structure
*                 [in]fill_object_callback - Function pointer used to fill the object structure
*                 [in]dump_object_callback - Function pointer used to process the object structure
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to parse
*                 SYSTEM_STATUS_OK      - parsed successfully.
***************************************************************************/
SYSTEM_STATUS JSON_PARSER_UTIL_API_ExtractRootElementArray (
                    uint8_t *       json,
                    uint32_t        json_length,
                    uint8_t *       key,
                    void *          object,
                    uint32_t        *num_objects_parsed,
                    void *          user_tag,
                    JSON_INITIALISE_CALLBACK  *     initialise_callback,
                    JSON_FILL_OBJECT_CALLBACK *     fill_object_callback,
                    JSON_DUMP_OBJECT_CALLBACK *     dump_object_callback)
{
    SYSTEM_STATUS               status = SYSTEM_STATUS_OK;
    uint32_t                    ui_index = 0;
    bool                        read_cd = FALSE;
    uint32_t                    num_req_objects = *num_objects_parsed;

    *num_objects_parsed = 0U;

    if (!SYSTEM_STATUS_IS_OK((status = JSON_BASE_GetRootElement(
                                            json,
                                            json_length,
                                            key,
                                            &ui_index))))
    {
        JPU_LOG(("ERROR: JSON_BASE_GetRootElement() failed"));
    }
    else
    {
        for (; ui_index < json_length; /* Increment will be done as we go */)
        {
            if (FALSE == read_cd)
            {
                if ( ('[' == json[ui_index]) || (',' == json[ui_index]) )
                {
                    read_cd = TRUE;
                }
                else if (']' == json[ui_index])
                {
                    /* Parsing of all array elements done, break the loop */
                    break;
                }
                else
                {
                    ui_index++;
                }
            }
            else
            {
                if ('{' == json[ui_index])
                {
                    initialise_callback(object);

                    JPU_LOG(("Reading object details"));

                    if (!SYSTEM_STATUS_IS_OK((status = JSON_PARSER_UTIL_API_ReadObject(
                                                                json,
                                                                json_length,
                                                                &ui_index,
                                                                object,
                                                                fill_object_callback))))
                    {
                        JPU_LOG(("JSON_PARSER_UTIL_API_ReadObject() failed with 0x%08X", status));
                        break;
                    }
                    else
                    {
                        read_cd = FALSE;
                        *num_objects_parsed = *num_objects_parsed + 1U;
                        dump_object_callback(json, object, user_tag);
                        /* Check whether required count is reached */
                        if (*num_objects_parsed >= num_req_objects)
                        {
                            JPU_LOG(("Required objects are parsed"));
                            break;
                        }
                    }
                }
                else
                {
                    ui_index++;
                }
            }
        }
    }

    return (status);
}

/******************************************************************************
*  Function Name : JSON_PARSER_UTIL_API_ReadStringArray
******************************************************************************/
/*!
*  \brief         This reads array of strings and stores in base pointer.
*
*  \param         [in]json - JSON body
*                 [in]json_length - length of JSON body.
*                 [in/out]ui_index - present index of JSON data being parsed
*                 [in/out]total_strings - total strings stored.
*                 [in/out]base_pointer - Pointer to string array to be stored
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to parse
*                 SYSTEM_STATUS_OK      - parsed successfully.
***************************************************************************/
SYSTEM_STATUS JSON_PARSER_UTIL_API_ReadStringArray(
                uint8_t *                       json,
                uint32_t                        json_length,
                uint32_t *                      ui_index,
                uint32_t *                      total_strings,
                JSON_STRING_OBJECT *            base_pointer)
{
    SYSTEM_STATUS           status = SYSTEM_STATUS_NOT_OK;
    JSON_VALUE_TYPE         value_type = JVT_UNDEF;
    uint32_t                stored_index = 0;
    JSON_STRING_OBJECT      *object;

    /* Skip '[' first */
    if (!SYSTEM_STATUS_IS_OK((status = JSON_BASE_SkipCharacter(
                                            json,
                                            json_length,
                                            ui_index,
                                            '['))))
    {
        JPU_LOG(("ERROR: JSON_BASE_SkipCharacter() failed for '[' character"));
    }
    else
    {
        for (; *ui_index < json_length; /* Increment will be done by reading functions */)
        {
            if (!SYSTEM_STATUS_IS_OK(status = JSON_BASE_GetValueType(
                                                    json,
                                                    json_length,
                                                    *ui_index,
                                                    &value_type)))
            {
                JPU_LOG(("JSON_BASE_GetValueType() failed"));
            }
            else if (JVT_ARRAY_END == value_type)
            {
                if (!SYSTEM_STATUS_IS_OK((status = JSON_BASE_SkipCharacter(
                            json,
                            json_length,
                            ui_index,
                            ']'))))
                {
                    JPU_LOG(("JSON_BASE_SkipCharacter() failed"));
                }
                break;
            }
            else if (JVT_STRING == value_type)
            {
                if (stored_index < *total_strings)
                {
                    object = (base_pointer + stored_index);
                    object->length = JSON_MAX_STRING_VALUE_LENGTH;
                    if (!SYSTEM_STATUS_IS_OK((status = JSON_BASE_ReadString(
                                                            json,
                                                            json_length,
                                                            ui_index,
                                                            &(object->start_index),
                                                            NULL,
                                                            &(object->length)))))
                    {
                        JPU_LOG(("JSON_BASE_ReadString() failed"));
                    }
                    else
                    {
                        stored_index++;
                    }
                }
                else
                {
                    JPU_LOG(("ERROR: Array out of ui_index, string objects will not be stored"));
                    object = NULL;

                    if (!SYSTEM_STATUS_IS_OK(status = JSON_BASE_SkipValue(
                                                        json,
                                                        json_length,
                                                        ui_index,
                                                        value_type)))
                    {
                        JPU_LOG(("JSON_BASE_SkipValue() failed"));
                    }
                }
            }
            else
            {
                (*ui_index)++;
            }
        }
    }

    *total_strings = stored_index;

    return (status);
}

/******************************************************************************
*  Function Name : JSON_PARSER_UTIL_API_CopyEscapedString
******************************************************************************/
/*!
*  \brief          Render the json string object provided to an
*                  escaped version that can be printed.
*
*  \param         [in]json - JSON body
*                 [in]str_obj - string object
*                 [out]out_str - string length + 1 allocated pointer to fill string
*                 [in/out]out_len - length of the escaped string.Pass the size of memory allocated.
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to escape
*                 SYSTEM_STATUS_OK      - escaped successfully.
***************************************************************************/
SYSTEM_STATUS JSON_PARSER_UTIL_API_CopyEscapedString(
                                uint8_t                 *json,
                                JSON_STRING_OBJECT      *str_obj,
                                uint8_t                 *out_str,
                                uint32_t                *out_len)
{
    SYSTEM_STATUS           status = SYSTEM_STATUS_OK;
    uint32_t                ui_index = 0U;
    uint32_t                str_start_index = str_obj->start_index;
    uint32_t                ptr_len = 0U;

    if ((NULL != json) &&
        (NULL != str_obj) &&
        (NULL != out_str) &&
        (NULL != out_len) &&
        (0U != *out_len))
    {
        ptr_len = *out_len;
        *out_len = 0U;
        for (; ((ui_index < str_obj->length) && (*out_len < (ptr_len - 1U))); ui_index++)
        {
            if ((JSON_PARSER_UTIL_ESCAPE_CHARACTER == json[(str_start_index + ui_index)]) &&
                (JSON_PARSER_UTIL_DOUBLE_QUOTES == json[(str_start_index + ui_index + 1)]))
            {
                continue;
            }
            else
            {
                out_str[(*out_len)] = json[(str_start_index + ui_index)];
                *out_len = (*out_len) + 1;
            }
        }
        out_str[*out_len] = '\0';
    }
    else
    {
        status = SYSTEM_STATUS_NOT_OK;
    }

    return (status);
}
