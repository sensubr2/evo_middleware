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
*  File Name         : json_parser_util_api.h
*  Author            : Dharmendra P
*  Originated        : 24/11/2014
*  Description       : Contains the declaration of functions for JSON parser util
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -----------------------  --------------------------------
*
******************************************************************************/
#ifndef JSON_PARSER_UTIL_API_H_
#define JSON_PARSER_UTIL_API_H_

/* Maximum length of json key string */
#define JSON_PARSER_UTIL_MAX_KEY_NAME_LENGTH        50

/* Maximum length of value string */
#define JSON_MAX_STRING_VALUE_LENGTH                2048

#define JSON_PARSER_UTIL_INVALID_INT                0xFFFFFFFF

/* Type of values in JSON */
typedef enum _JSON_VALUE_TYPE_
{
    JVT_UNDEF           = 0,

    JVT_NULL            = 1,
    JVT_NUMBER          = 2,
    JVT_STRING          = 3,
    JVT_BOOLEAN         = 4,
    JVT_ARRAY           = 5,
    JVT_ARRAY_END       = 6,
    JVT_OBJECT          = 7,
    JVT_OBJECT_END      = 8

} JSON_VALUE_TYPE;

/*string object*/
typedef struct _JSON_STRING_OBJECT_
{
    uint32_t    start_index;
    uint32_t    length;
} JSON_STRING_OBJECT;

/**  @brief Declaration of JPU_API_BOOLEAN
*/
typedef enum
{
    JPU_API_BOOLEAN_UNDEF = -1,    /*!< @brief Undefined value */
    JPU_API_BOOLEAN_FALSE =  0,    /*!< @brief False Boolean value */
    JPU_API_BOOLEAN_TRUE  =  1,    /*!< @brief True Boolean value */
    JPU_API_BOOLEAN_LAST  =  2     /*!< @brief Last value */
}JPU_API_BOOLEAN;

/******************************************************************************
*  Function Name : JSON_FILL_OBJECT_CALLBACK
******************************************************************************/
/*!
*  \brief         This is function called to parse json object
*
*  \param         [in]json - JSON body
*                 [in]json_length - length of JSON body.
*                 [in/out]ui_index - present index of JSON data being parsed
*                 [in/out]base_object - Pointer to object structure which needs to be filled
*                 [in]object_index - Object index
*                 [in]Key - key of the JSON element to be read
*                 [in]Value_type -Type of the JSON element value
*                 [in/out]Vvalue- Value of the JSON element
*                 [in/out]skip - Whether to skip the element
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to parse
*                 SYSTEM_STATUS_OK      - parsed successfully.
***************************************************************************/
typedef SYSTEM_STATUS JSON_FILL_OBJECT_CALLBACK (
                                uint8_t *           json,
                                uint32_t            json_length,
                                uint32_t *          ui_index,
                                void *              base_object,
                                uint32_t            object_index,
                                uint8_t *           key,
                                JSON_VALUE_TYPE     value_type,
                                void **             value,
                                bool *              skip_value);

/******************************************************************************
*  Function Name : JSON_DUMP_OBJECT_CALLBACK
******************************************************************************/
/*!
*  \brief         This is function called to process the parsed the json object
*
*  \param         [in]json - JSON body
*                 [in]object - parsed JSOn in structure
*                 [in]user_tag - user tag
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - processed successfully.
***************************************************************************/
typedef SYSTEM_STATUS JSON_DUMP_OBJECT_CALLBACK (
                                uint8_t *           json,
                                void *              object,
                                void                *user_tag);

/******************************************************************************
*  Function Name : JSON_INITIALISE_CALLBACK
******************************************************************************/
/*!
*  \brief         This is function called to initialse object
*
*  \param         [in]object - parsed JSON in structure
*
*  \return        void
***************************************************************************/
typedef void JSON_INITIALISE_CALLBACK (
                                void *              object);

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
                JSON_FILL_OBJECT_CALLBACK * fill_object_callback);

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
                JSON_FILL_OBJECT_CALLBACK *     fill_object_callback);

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
*                 [in]user_tag -  user tag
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
                    JSON_DUMP_OBJECT_CALLBACK *     dump_object_callback);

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
                    JSON_DUMP_OBJECT_CALLBACK *     dump_object_callback);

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
                JSON_STRING_OBJECT *            base_pointer);

/******************************************************************************
*  Function Name : JSON_PARSER_UTIL_API_CopyEscapedString
******************************************************************************/
/*!
*  \brief          Render the cstring provided to an escaped version that can be printed.
*
*  \param         [in]json - JSON body
*                 [in]str_obj - string object
*                 [out]out_str - string length + 1 malloc pointer to fill string
*                 [in/out]out_len - length of the escaped string
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to escape
*                 SYSTEM_STATUS_OK      - escaped successfully.
***************************************************************************/
SYSTEM_STATUS JSON_PARSER_UTIL_API_CopyEscapedString(
                                uint8_t                 *json,
                                JSON_STRING_OBJECT      *str_obj,
                                uint8_t                 *out_str,
                                uint32_t                *out_len);

#endif

