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
*  File Name         : json_parser_util_int.h
*  Author            : Dharmendra P
*  Originated        : 24/11/2014
*
*  Description       : Contains the declaration of functions for JSON parser util
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -----------------------  --------------------------------
*
******************************************************************************/
#ifndef JSON_PARSER_UTIL_INT_H_
#define JSON_PARSER_UTIL_INT_H_

/* C function using macro to provide proper casting of parameters */
#define MEMSET_TO_ZERO(str, size) memset((void *)str, 0x00, (size_t)size)
#define MEMORY_COPY(dest, src, n) memcpy((void *)dest, (const void *)src, (size_t)n)
#define MEMORY_COMPARE(ptr1, ptr2, n)   memcmp((void *)ptr1, (const void *)ptr2, (size_t)n)
#define STRING_COMPARE(str1, str2) strcmp((const char *)str1, (const char *)str2)

#define JSON_PARSER_UTIL_ESCAPE_CHARACTER       '\\'
#define JSON_PARSER_UTIL_DOUBLE_QUOTES          '"'

/******************************************************************************
*  Function Name : JSON_BASE_GetValueType
******************************************************************************/
/*!
*  \brief         This function will get the json value type of the JSON element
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
                    JSON_VALUE_TYPE *   value_type);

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
                    uint8_t     skip_character);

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
                    uint8_t     end_character);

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
                uint32_t *  string_length);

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
                    JSON_VALUE_TYPE     value_type);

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
                    uint32_t *      ui_index);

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
                bool *                  skip_value);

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
                xint64_t *  number);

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
unsigned long JSON_BASE_UtilDiffTime( struct timeval *pEndTime, struct timeval *pStartTime);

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
int JSON_BASE_GetTime(struct timeval *tv);
#endif

#endif

