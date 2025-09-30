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
*  File Name         : json_parser_util_test.c
*  Author            : 
*  Originated        : 08/12/2014
*
*  Description       : this file contains CUnit test cases for parser
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607*/
/* ANSI Includes */
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>
#include <ucos.h>
#include <semaphore.h>
#include <nds/xstd.h>

/* General Includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/*CUnit includes*/
#include "CUnit.h"
#include "Basic.h"
#include "Automated.h"

/* API includes */
#include "apitype.h"
#include "locator.h"
#include "netutils.h"
#include "system_common.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "apirtc.h"
#include "rtc.h"

/*JSON parser includes*/
#include "json_parser_util_api.h"
#include "json_parser_util_int.h"
#include "json_parser_util_test.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607*/

#define JPU_LOG(_X_)

static void JSON_InitialiseClassificationDetail(
                            void *              object);

static SYSTEM_STATUS JSON_PARSE_TEST_FillHeaderObject(
                            uint8_t *           json,
                            uint32_t            json_length,
                            uint32_t *          ui_index,
                            void *              base_object,
                            uint32_t            object_index,
                            uint8_t *           key,
                            JSON_VALUE_TYPE     value_type,
                            void **             value,
                            bool *              skip_value);

static SYSTEM_STATUS JSON_PARSE_TEST_FillClassificationDetail(
                            uint8_t *           json,
                            uint32_t            json_length,
                            uint32_t *          ui_index,
                            void *              base_object,
                            uint32_t            object_index,
                            uint8_t *           key,
                            JSON_VALUE_TYPE     value_type,
                            void **             value,
                            bool *              skip_value);

static SYSTEM_STATUS JSON_PARSE_TEST_FillParentalRating(
                        uint8_t *           json,
                        uint32_t            json_length,
                        uint32_t *          ui_index,
                        void *              base_object,
                        uint32_t            object_index,
                        uint8_t *           key,
                        JSON_VALUE_TYPE     value_type,
                        void **             value,
                        bool *              skip_value);

static void JSON_PARSER_UTIL_TEST_ClassificationObjectSuccess(void);
static void JSON_PARSER_UTIL_TEST_EmptyParentalRating(void);
static void JSON_PARSER_UTIL_TEST_DataTypeMisMatch(void);
static void JSON_PARSE_TEST_StringAssert(uint8_t *str_1, uint8_t *str_2);

static SYSTEM_STATUS JSON_PARSE_TEST_EmptyParentalRatingObject(
                uint8_t *json,
                void    *object,
                void    *user_tag);

static SYSTEM_STATUS JSON_PARSE_TEST_DumpClassificationDetail(
                uint8_t *json,
                void    *object,
                void    *user_tag);

static SYSTEM_STATUS JSON_PARSE_TEST_DataTypeMisMatch(
                uint8_t *json,
                void    *object,
                void    *user_tag);

static SYSTEM_STATUS JSON_PARSE_TEST_InvalidJson(
                    uint8_t *json,
                    void    *object,
                    void    *user_tag);

/******************************************************************************
*  Function Name : JSON_PARSER_TEST_InitSuite
******************************************************************************/
/*!
*  \brief         The suite initialization function.
*
*  \param         void
*
*  \return        0 - Sucess
*                 1 - Failed
******************************************************************************/
int JSON_PARSER_TEST_InitSuite(void)
{
    int retVal = 0;
    return retVal;
}

/******************************************************************************
*  Function Name : JSON_PARSER_TEST_CleanSuite
******************************************************************************/
/*!
*  \brief         The suite cleanup function.
*
*  \param         void
*
*  \return        0 - Sucess
*                 1 - Failed
******************************************************************************/
int JSON_PARSER_TEST_CleanSuite(void)
{
    int retVal = 0;
    return retVal;
}

/******************************************************************************
*  Function Name : JSON_InitialiseClassificationDetail
******************************************************************************/
/*!
*  \brief         This function will initialise classification detail item structure
*
*  \param         [in/out]obect - Pointer to object structure which needs to be initialised
*
*  \return        void
******************************************************************************/
static void JSON_InitialiseClassificationDetail(
                            void *              object)
{

    JSON_CLASSIFICATION_DETAILS       *clas_detail = (JSON_CLASSIFICATION_DETAILS *)object;

    MEMSET_TO_ZERO(object, sizeof(JSON_CLASSIFICATION_DETAILS));

    clas_detail->leaf= JPU_API_BOOLEAN_UNDEF;
    clas_detail->adult= JPU_API_BOOLEAN_UNDEF;

}

/******************************************************************************
*  Function Name : JSON_PARSE_TEST_FillHeaderObject
******************************************************************************/
/*!
*  \brief         Parse header object
*
*  \param         [in]json - json response.
*                 [in]json_length - length of JSON response.
*                 [in/out]ui_index - present ui_index of JSON data being parsed
*                 [in/out]base_object - Pointer to object structure which needs to be filled
*                 [in]object_index - Object ui_index
*                 [in]Key - key of the JSON element to be read
*                 [in]Value_type -Type of the JSON element value
*                 [in/out]Vvalue- Value of the JSON element
*                 [in/out]skip - Whether to skip the element
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
static SYSTEM_STATUS JSON_PARSE_TEST_FillHeaderObject(
                            uint8_t *           json,
                            uint32_t            json_length,
                            uint32_t *          ui_index,
                            void *              base_object,
                            uint32_t            object_index,
                            uint8_t *           key,
                            JSON_VALUE_TYPE     value_type,
                            void **             value,
                            bool *              skip_value)
{
    SYSTEM_STATUS          status = SYSTEM_STATUS_NOT_OK;
    JSON_HEADER_OBJECT     *header_object = (((JSON_HEADER_OBJECT *)base_object) + object_index);

    *skip_value = FALSE;
    *value = NULL;

    /* There are no failures, in future it might happen when we add mandatory parameter check */
    status = SYSTEM_STATUS_OK;

    if ((JVT_NUMBER == value_type) &&
        (STRING_COMPARE(key, "total") == 0))
    {
        *value = &(header_object->total);
    }
    else
    {
        *skip_value = TRUE;
    }

    return (status);
}

/******************************************************************************
*  Function Name : JSON_PARSE_TEST_FillParentalRating
******************************************************************************/
/*!
*  \brief         Parse parental rating object
*
*  \param         [in]json - json response.
*                 [in]json_length - length of JSON response.
*                 [in/out]ui_index - present ui_index of JSON data being parsed
*                 [in/out]base_object - Pointer to object structure which needs to be filled
*                 [in]object_index - Object ui_index
*                 [in]Key - key of the JSON element to be read
*                 [in]Value_type -Type of the JSON element value
*                 [in/out]Vvalue- Value of the JSON element
*                 [in/out]skip - Whether to skip the element
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
static SYSTEM_STATUS JSON_PARSE_TEST_FillParentalRating(
                        uint8_t *           json,
                        uint32_t            json_length,
                        uint32_t *          ui_index,
                        void *              base_object,
                        uint32_t            object_index,
                        uint8_t *           key,
                        JSON_VALUE_TYPE     value_type,
                        void **             value,
                        bool *              skip_value)
{
    SYSTEM_STATUS               status = SYSTEM_STATUS_NOT_OK;
    JSON_CD_PARENTAL_RATING *   parental_rating = (((JSON_CD_PARENTAL_RATING *)base_object) + object_index);

    *skip_value = FALSE;
    *value = NULL;

    /* There are no failures, in future it might happen when we add mandatory parameter check */
    status = SYSTEM_STATUS_OK;

    if ((JVT_STRING== value_type) &&
        (STRING_COMPARE(key, "scheme") == 0))
    {
        *value = &(parental_rating->scheme);
    }
    else if ((JVT_NUMBER == value_type) &&
             (STRING_COMPARE(key, "rating") == 0))
    {
        *value = &(parental_rating->rating);
    }
    else
    {
        *skip_value = TRUE;
    }

    return (status);
}


/******************************************************************************
*  Function Name : JSON_PARSE_TEST_FillClassificationDetail
******************************************************************************/
/*!
*  \brief         Parse classification object
*
*  \param         [in]json - json response.
*                 [in]json_length - length of JSON response.
*                 [in/out]ui_index - present ui_index of JSON data being parsed
*                 [in/out]base_object - Pointer to object structure which needs to be filled
*                 [in]object_index - Object ui_index
*                 [in]Key - key of the JSON element to be read
*                 [in]Value_type -Type of the JSON element value
*                 [in/out]Vvalue- Value of the JSON element
*                 [in/out]skip - Whether to skip the element
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
static SYSTEM_STATUS JSON_PARSE_TEST_FillClassificationDetail(
                            uint8_t *           json,
                            uint32_t            json_length,
                            uint32_t *          ui_index,
                            void *              base_object,
                            uint32_t            object_index,
                            uint8_t *           key,
                            JSON_VALUE_TYPE     value_type,
                            void **             value,
                            bool *              skip_value)
{
    SYSTEM_STATUS                   status = SYSTEM_STATUS_NOT_OK;
    JSON_CLASSIFICATION_DETAILS     *cd = (((JSON_CLASSIFICATION_DETAILS *)base_object) + object_index);

    *skip_value = FALSE;
    *value = NULL;

    /* There are no failures, in future it might happen when we add mandatory parameter check */
    status = SYSTEM_STATUS_OK;

    if ((JVT_STRING == value_type) &&
        (STRING_COMPARE(key, "classificationId") == 0))
    {
        *value = &(cd->classification_id);
    }
    else if ((JVT_STRING == value_type) &&
             (STRING_COMPARE(key, "id") == 0))
    {
        *value = &(cd->id);
    }
    else if ((JVT_STRING == value_type) &&
             (STRING_COMPARE(key, "softKeyName") == 0))
    {
        *value = &(cd->soft_key_name);
    }
    else if ((JVT_STRING == value_type) &&
             (STRING_COMPARE(key, "name") == 0))
    {
        *value = &(cd->name);
    }
    else if (STRING_COMPARE(key, "shortName") == 0)
    {
        *value = &(cd->short_name);
    }
    else if ((JVT_NUMBER == value_type) &&
            (STRING_COMPARE(key, "numOfContents") == 0))
    {
        *value = &(cd->number_of_contents);
    }
    else if ((JVT_NUMBER == value_type) &&
            (STRING_COMPARE(key, "int1") == 0))
    {
        *value = &(cd->int1);
    }
    else if ((JVT_NUMBER == value_type) &&
            (STRING_COMPARE(key, "int2") == 0))
    {
        *value = &(cd->int2);
    }
    else if ((JVT_NUMBER == value_type) &&
            (STRING_COMPARE(key, "int3") == 0))
    {
        *value = &(cd->int3);
    }
    else if ((JVT_NUMBER == value_type) &&
            (STRING_COMPARE(key, "int4") == 0))
    {
        *value = &(cd->int4);
    }
    else if ((JVT_NUMBER == value_type) &&
            (STRING_COMPARE(key, "int5") == 0))
    {
        *value = &(cd->int5);
    }
    else if ((JVT_NUMBER == value_type) &&
            (STRING_COMPARE(key, "int6") == 0))
    {
        *value = &(cd->int6);
    }
    else if ((JVT_BOOLEAN == value_type) &&
             (STRING_COMPARE(key, "leaf") == 0))
    {
        *value = &(cd->leaf);
    }
    else if ((JVT_BOOLEAN == value_type) &&
             (STRING_COMPARE(key, "adult") == 0))
    {
        *value = &(cd->adult);
    }
    else if ((JVT_ARRAY == value_type) &&
             (STRING_COMPARE(key, "parentalRating") == 0))
    {
        cd->num_parental_ratings = JSON_MAX_CD_PARENTAL_RATINGS;
        if (!SYSTEM_STATUS_IS_OK((status = JSON_PARSER_UTIL_API_ReadObjectArray(
                                                    json,
                                                    json_length,
                                                    ui_index,
                                                    &(cd->num_parental_ratings),
                                                    &(cd->parental_rating[0]),
                                                    sizeof(JSON_CD_PARENTAL_RATING),
                                                    JSON_PARSE_TEST_FillParentalRating))))
        {
            JPU_LOG(("JSON_BASE_ReadObject() failed with 0x%08X", status));
        }
        else
        {
            *value = NULL;
        }
    }
    else if ((JVT_ARRAY == value_type) &&
             (STRING_COMPARE(key, "description") == 0))
    {
        cd->num_desc= JSON_MAX_CD_DESCRIPTIONS;
        if (!SYSTEM_STATUS_IS_OK((status = JSON_PARSER_UTIL_API_ReadStringArray(
                                                            json,
                                                            json_length,
                                                            ui_index,
                                                            &(cd->num_desc),
                                                            &(cd->description[0])))))
        {
            JPU_LOG(("JSON_PARSER_UTIL_API_ReadStringArray() for desc failed"));
        }
        else
        {
            *value = NULL;
        }
    }
    else
    {
        *skip_value = TRUE;
    }

    return (status);
}

static void JSON_PARSE_TEST_StringAssert(uint8_t *str_1, uint8_t *str_2)
{
    int dif = 0U;

    dif = strcmp((char *)str_1, (char *)str_2);
    CU_ASSERT_EQUAL(dif, 0U);
    JPU_LOG(("str_1 = [%s] str_2 = [%s] dif = [%d]",str_1, str_2, dif));

}

/******************************************************************************
*  Function Name : JSON_PARSE_TEST_DumpClassificationDetail
******************************************************************************/
/*!
*  \brief         Dump classification object
*
*  \param         [in]json - json response.
*                 [in/out]object - Pointer to object structure
*                 [in]user_tag - user tag
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
static SYSTEM_STATUS JSON_PARSE_TEST_DumpClassificationDetail(
                uint8_t *json,
                void    *object,
                void    *user_tag)
{

    JSON_CLASSIFICATION_DETAILS  *cd = (JSON_CLASSIFICATION_DETAILS *)object;
    uint8_t                      string[JSON_MAX_STRING_VALUE_LENGTH];
    static int                   str_count = 0U;
    static int                   num_count = 0U;
    static int                   bool_count = 0U;
    uint8_t                      *test_strs[] = {
                                                 "1",
                                                 "testId1",
                                                 "testName1",
                                                 "Classi1",
                                                 "c1",
                                                 "dvb1",
                                                 "dvb11",
                                                 "blah1",
                                                 "blah2",
                                                 "blah3",
                                                 "2",
                                                 "testId2",
                                                 "testName2",
                                                 "Classi2",
                                                 "c2",
                                                 "dvb2",
                                                 "dvb22",
                                                 "blah1",
                                                 "blah2",
                                                 "blah3",
                                                 "blah4",
                                                 "blah5"
                                                };
    signed long long int         test_nums[] = {3,1,2,1,11,0,345,4294967295,-2147483647,922337203685477,-922337203685477,
                                                5,2,2,2,22,6,-1,-560000000,0,0,1000};
    JPU_API_BOOLEAN              test_booleans[] = {JPU_API_BOOLEAN_FALSE, JPU_API_BOOLEAN_TRUE, JPU_API_BOOLEAN_TRUE, JPU_API_BOOLEAN_FALSE};
    int                          l_index = 0U;

    MEMSET_TO_ZERO(string, JSON_MAX_STRING_VALUE_LENGTH);
    MEMORY_COPY(&string[0], &json[cd->classification_id.start_index], cd->classification_id.length);
    JSON_PARSE_TEST_StringAssert(string, test_strs[str_count]);
    str_count++;

    MEMSET_TO_ZERO(string, JSON_MAX_STRING_VALUE_LENGTH);
    MEMORY_COPY(&string[0], &json[cd->id.start_index], cd->id.length);
    JSON_PARSE_TEST_StringAssert(string, test_strs[str_count]);
    str_count++;

    MEMSET_TO_ZERO(string, JSON_MAX_STRING_VALUE_LENGTH);
    MEMORY_COPY(&string[0], &json[cd->soft_key_name.start_index], cd->soft_key_name.length);
    JSON_PARSE_TEST_StringAssert(string, test_strs[str_count]);
    str_count++;

    MEMSET_TO_ZERO(string, JSON_MAX_STRING_VALUE_LENGTH);
    MEMORY_COPY(&string[0], &json[cd->name.start_index], cd->name.length);
    JSON_PARSE_TEST_StringAssert(string, test_strs[str_count]);
    str_count++;

    MEMSET_TO_ZERO(string, JSON_MAX_STRING_VALUE_LENGTH);
    MEMORY_COPY(&string[0], &json[cd->short_name.start_index], cd->short_name.length);
    JSON_PARSE_TEST_StringAssert(string, test_strs[str_count]);
    str_count++;

    MEMSET_TO_ZERO(string, JSON_MAX_STRING_VALUE_LENGTH);
    MEMORY_COPY(&string[0], &json[cd->parental_rating[0].scheme.start_index], cd->parental_rating[0].scheme.length);
    JSON_PARSE_TEST_StringAssert(string, test_strs[str_count]);
    str_count++;

    MEMSET_TO_ZERO(string, JSON_MAX_STRING_VALUE_LENGTH);
    MEMORY_COPY(&string[0], &json[cd->parental_rating[1].scheme.start_index], cd->parental_rating[1].scheme.length);
    JSON_PARSE_TEST_StringAssert(string, test_strs[str_count]);
    str_count++;

    for(l_index = 0; l_index < cd->num_desc; l_index++)
    {
        MEMSET_TO_ZERO(string, JSON_MAX_STRING_VALUE_LENGTH);
        MEMORY_COPY(&string[0], &json[cd->description[l_index].start_index], cd->description[l_index].length);
        JSON_PARSE_TEST_StringAssert(string, test_strs[str_count]);
        str_count++;
    }

    CU_ASSERT_EQUAL(test_nums[num_count], cd->num_desc);
    num_count++;

    CU_ASSERT_EQUAL(test_nums[num_count], cd->number_of_contents);
    num_count++;

    CU_ASSERT_EQUAL(test_nums[num_count], cd->num_parental_ratings);
    num_count++;

    CU_ASSERT_EQUAL(test_nums[num_count], cd->parental_rating[0].rating);
    num_count++;

    CU_ASSERT_EQUAL(test_nums[num_count], cd->parental_rating[1].rating);
    num_count++;

    CU_ASSERT_EQUAL(test_nums[num_count], cd->int1);
    num_count++;

    CU_ASSERT_EQUAL(test_nums[num_count], cd->int2);
    num_count++;

    CU_ASSERT_EQUAL(test_nums[num_count], cd->int3);
    num_count++;

    CU_ASSERT_EQUAL(test_nums[num_count], cd->int4);
    num_count++;

    CU_ASSERT_EQUAL(test_nums[num_count], cd->int5);
    num_count++;

    CU_ASSERT_EQUAL(test_nums[num_count], cd->int6);
    num_count++;

    CU_ASSERT_EQUAL(test_booleans[bool_count], cd->leaf);
    bool_count++;

    CU_ASSERT_EQUAL(test_booleans[bool_count], cd->adult);
    bool_count++;

}

/******************************************************************************
*  Function Name : JSON_PARSE_TEST_EmptyParentalRatingObject
******************************************************************************/
/*!
*  \brief         Dump classification object
*
*  \param         [in]json - json response.
*                 [in/out]object - Pointer to object structure
*                 [in]user_tag - user tag
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
static SYSTEM_STATUS JSON_PARSE_TEST_EmptyParentalRatingObject(
                uint8_t *json,
                void    *object,
                void    *user_tag)
{

    JSON_CLASSIFICATION_DETAILS *cd = (JSON_CLASSIFICATION_DETAILS *)object;
    uint8_t                     string[JSON_MAX_STRING_VALUE_LENGTH];
    static int                   str_count = 0U;
    static int                   num_count = 0U;
    static int                   bool_count = 0U;
    uint8_t                      *test_strs[] = {
                                                 "1",
                                                 "testId1",
                                                 "testName1",
                                                 "",
                                                 "Classi1",
                                                 "c1",
                                                 ""
                                                };
    int                         test_nums[] = {1,0};
    JPU_API_BOOLEAN                        test_booleans[] = {JPU_API_BOOLEAN_UNDEF, JPU_API_BOOLEAN_TRUE};

    MEMSET_TO_ZERO(string, JSON_MAX_STRING_VALUE_LENGTH);
    MEMORY_COPY(&string[0], &json[cd->classification_id.start_index], cd->classification_id.length);
    JSON_PARSE_TEST_StringAssert(string, test_strs[str_count]);
    str_count++;

    MEMSET_TO_ZERO(string, JSON_MAX_STRING_VALUE_LENGTH);
    MEMORY_COPY(&string[0], &json[cd->id.start_index], cd->id.length);
    JSON_PARSE_TEST_StringAssert(string, test_strs[str_count]);
    str_count++;

    MEMSET_TO_ZERO(string, JSON_MAX_STRING_VALUE_LENGTH);
    MEMORY_COPY(&string[0], &json[cd->soft_key_name.start_index], cd->soft_key_name.length);
    JSON_PARSE_TEST_StringAssert(string, test_strs[str_count]);
    str_count++;

    MEMSET_TO_ZERO(string, JSON_MAX_STRING_VALUE_LENGTH);
    MEMORY_COPY(&string[0], &json[cd->description[0].start_index], cd->description[0].length);
    JSON_PARSE_TEST_StringAssert(string, test_strs[str_count]);
    str_count++;

    MEMSET_TO_ZERO(string, JSON_MAX_STRING_VALUE_LENGTH);
    MEMORY_COPY(&string[0], &json[cd->name.start_index], cd->name.length);
    JSON_PARSE_TEST_StringAssert(string, test_strs[str_count]);
    str_count++;

    MEMSET_TO_ZERO(string, JSON_MAX_STRING_VALUE_LENGTH);
    MEMORY_COPY(&string[0], &json[cd->short_name.start_index], cd->short_name.length);
    JSON_PARSE_TEST_StringAssert(string, test_strs[str_count]);
    str_count++;

    MEMSET_TO_ZERO(string, JSON_MAX_STRING_VALUE_LENGTH);
    MEMORY_COPY(&string[0], &json[cd->parental_rating[0].scheme.start_index], cd->parental_rating[0].scheme.length);
    JSON_PARSE_TEST_StringAssert(string, test_strs[str_count]);
    str_count++;

    CU_ASSERT_EQUAL(test_nums[num_count], cd->number_of_contents);
    num_count++;

    CU_ASSERT_EQUAL(test_nums[num_count], cd->parental_rating[0].rating);
    num_count++;

    CU_ASSERT_EQUAL(test_booleans[bool_count], cd->leaf);
    bool_count++;

    CU_ASSERT_EQUAL(test_booleans[bool_count], cd->adult);
    bool_count++;

}

/******************************************************************************
*  Function Name : JSON_PARSE_TEST_DataTypeMisMatch
******************************************************************************/
/*!
*  \brief         Dump classification object
*
*  \param         [in]json - json response.
*                 [in/out]object - Pointer to object structure
*                 [in]user_tag - user tag
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
static SYSTEM_STATUS JSON_PARSE_TEST_DataTypeMisMatch(
                uint8_t *json,
                void    *object,
                void    *user_tag)
{

    JSON_CLASSIFICATION_DETAILS *cd = (JSON_CLASSIFICATION_DETAILS *)object;
    uint8_t                     string[JSON_MAX_STRING_VALUE_LENGTH];
    static int                   str_count = 0U;
    static int                   num_count = 0U;
    static int                   bool_count = 0U;
    uint8_t                      *test_strs[] = {
                                                 "",
                                                 "",
                                                 "",
                                                 "",
                                                 "",
                                                 "",
                                                 "",
                                                 "2",
                                                 "testId2",
                                                 "testName2",
                                                 "blah2",
                                                 "Classi2",
                                                 "c2",
                                                 ""
                                                };
    int                         test_nums[] = {0,0,0,0};
    JPU_API_BOOLEAN                        test_booleans[] = {JPU_API_BOOLEAN_UNDEF, JPU_API_BOOLEAN_UNDEF, JPU_API_BOOLEAN_TRUE, JPU_API_BOOLEAN_UNDEF};

    MEMSET_TO_ZERO(string, JSON_MAX_STRING_VALUE_LENGTH);
    MEMORY_COPY(&string[0], &json[cd->classification_id.start_index], cd->classification_id.length);
    JSON_PARSE_TEST_StringAssert(string, test_strs[str_count]);
    str_count++;

    MEMSET_TO_ZERO(string, JSON_MAX_STRING_VALUE_LENGTH);
    MEMORY_COPY(&string[0], &json[cd->id.start_index], cd->id.length);
    JSON_PARSE_TEST_StringAssert(string, test_strs[str_count]);
    str_count++;

    MEMSET_TO_ZERO(string, JSON_MAX_STRING_VALUE_LENGTH);
    MEMORY_COPY(&string[0], &json[cd->soft_key_name.start_index], cd->soft_key_name.length);
    JSON_PARSE_TEST_StringAssert(string, test_strs[str_count]);
    str_count++;

    MEMSET_TO_ZERO(string, JSON_MAX_STRING_VALUE_LENGTH);
    MEMORY_COPY(&string[0], &json[cd->description[0].start_index], cd->description[0].length);
    JSON_PARSE_TEST_StringAssert(string, test_strs[str_count]);
    str_count++;

    MEMSET_TO_ZERO(string, JSON_MAX_STRING_VALUE_LENGTH);
    MEMORY_COPY(&string[0], &json[cd->name.start_index], cd->name.length);
    JSON_PARSE_TEST_StringAssert(string, test_strs[str_count]);
    str_count++;

    MEMSET_TO_ZERO(string, JSON_MAX_STRING_VALUE_LENGTH);
    MEMORY_COPY(&string[0], &json[cd->short_name.start_index], cd->short_name.length);
    JSON_PARSE_TEST_StringAssert(string, test_strs[str_count]);
    str_count++;

    MEMSET_TO_ZERO(string, JSON_MAX_STRING_VALUE_LENGTH);
    MEMORY_COPY(&string[0], &json[cd->parental_rating[0].scheme.start_index], cd->parental_rating[0].scheme.length);
    JSON_PARSE_TEST_StringAssert(string, test_strs[str_count]);
    str_count++;

    CU_ASSERT_EQUAL(test_nums[num_count], cd->number_of_contents);
    num_count++;

    CU_ASSERT_EQUAL(test_nums[num_count], cd->parental_rating[0].rating);
    num_count++;

    CU_ASSERT_EQUAL(test_booleans[bool_count], cd->leaf);
    bool_count++;

    CU_ASSERT_EQUAL(test_booleans[bool_count], cd->adult);
    bool_count++;

}

/******************************************************************************
*  Function Name : JSON_PARSE_TEST_InvalidJson
******************************************************************************/
/*!
*  \brief         Dump classification object
*
*  \param         [in]json - json response.
*                 [in/out]object - Pointer to object structure
*                 [in]user_tag - user tag
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
static SYSTEM_STATUS JSON_PARSE_TEST_InvalidJson(
                uint8_t *json,
                void    *object,
                void    *user_tag)
{

    JSON_CLASSIFICATION_DETAILS *cd = (JSON_CLASSIFICATION_DETAILS *)object;
    uint8_t                     string[JSON_MAX_STRING_VALUE_LENGTH];
    static int                   str_count = 0U;
    static int                   num_count = 0U;
    static int                   bool_count = 0U;
    uint8_t                      *test_strs[] = {
                                                 "",
                                                 "",
                                                 "",
                                                 "",
                                                 "",
                                                 "",
                                                 "",
                                                 "",
                                                 "",
                                                 "",
                                                 "",
                                                 "",
                                                 "",
                                                 ""
                                                };
    int                         test_nums[] = {0,0,0,0};
    JPU_API_BOOLEAN                        test_booleans[] = {JPU_API_BOOLEAN_UNDEF, JPU_API_BOOLEAN_UNDEF, JPU_API_BOOLEAN_UNDEF, JPU_API_BOOLEAN_UNDEF};

    MEMSET_TO_ZERO(string, JSON_MAX_STRING_VALUE_LENGTH);
    MEMORY_COPY(&string[0], &json[cd->classification_id.start_index], cd->classification_id.length);
    JSON_PARSE_TEST_StringAssert(string, test_strs[str_count]);
    str_count++;

    MEMSET_TO_ZERO(string, JSON_MAX_STRING_VALUE_LENGTH);
    MEMORY_COPY(&string[0], &json[cd->id.start_index], cd->id.length);
    JSON_PARSE_TEST_StringAssert(string, test_strs[str_count]);
    str_count++;

    MEMSET_TO_ZERO(string, JSON_MAX_STRING_VALUE_LENGTH);
    MEMORY_COPY(&string[0], &json[cd->soft_key_name.start_index], cd->soft_key_name.length);
    JSON_PARSE_TEST_StringAssert(string, test_strs[str_count]);
    str_count++;

    MEMSET_TO_ZERO(string, JSON_MAX_STRING_VALUE_LENGTH);
    MEMORY_COPY(&string[0], &json[cd->description[0].start_index], cd->description[0].length);
    JSON_PARSE_TEST_StringAssert(string, test_strs[str_count]);
    str_count++;

    MEMSET_TO_ZERO(string, JSON_MAX_STRING_VALUE_LENGTH);
    MEMORY_COPY(&string[0], &json[cd->name.start_index], cd->name.length);
    JSON_PARSE_TEST_StringAssert(string, test_strs[str_count]);
    str_count++;

    MEMSET_TO_ZERO(string, JSON_MAX_STRING_VALUE_LENGTH);
    MEMORY_COPY(&string[0], &json[cd->short_name.start_index], cd->short_name.length);
    JSON_PARSE_TEST_StringAssert(string, test_strs[str_count]);
    str_count++;

    MEMSET_TO_ZERO(string, JSON_MAX_STRING_VALUE_LENGTH);
    MEMORY_COPY(&string[0], &json[cd->parental_rating[0].scheme.start_index], cd->parental_rating[0].scheme.length);
    JSON_PARSE_TEST_StringAssert(string, test_strs[str_count]);
    str_count++;

    CU_ASSERT_EQUAL(test_nums[num_count], cd->number_of_contents);
    num_count++;

    CU_ASSERT_EQUAL(test_nums[num_count], cd->parental_rating[0].rating);
    num_count++;

    CU_ASSERT_EQUAL(test_booleans[bool_count], cd->leaf);
    bool_count++;

    CU_ASSERT_EQUAL(test_booleans[bool_count], cd->adult);
    bool_count++;

}

/******************************************************************************
*  Function Name : JSON_PARSER_UTIL_TEST_ClassificationObjectSuccess
******************************************************************************/
/*!
*  \brief         This function will parse test object.Success case.
*
*  \param         void
*
*  \return        void
******************************************************************************/
static void JSON_PARSER_UTIL_TEST_ClassificationObjectSuccess(void)
{

    SYSTEM_STATUS                   status = SYSTEM_STATUS_NOT_OK;
    /*This is hex representation of JSON object.For readable format refer json_parser_util_test_responses.txt*/
    char                            json[] = {
                                                0x7b, 0x22, 0x63, 0x6c, 0x61, 0x73, 0x73, 0x69, 0x66, 0x69, 0x63, 0x61, 0x74, 0x69, 0x6f, 0x6e, 0x73, 0x22,
                                                0x3a, 0x5b, 0x7b, 0x22, 0x61, 0x64, 0x75, 0x6c, 0x74, 0x22, 0x3a, 0x74, 0x72, 0x75, 0x65, 0x2c, 0x22, 0x64,
                                                0x65, 0x73, 0x63, 0x72, 0x69, 0x70, 0x74, 0x69, 0x6f, 0x6e, 0x22, 0x3a, 0x5b, 0x22, 0x62, 0x6c, 0x61, 0x68,
                                                0x31, 0x22, 0x2c, 0x22, 0x62, 0x6c, 0x61, 0x68, 0x32, 0x22, 0x2c, 0x22, 0x62, 0x6c, 0x61, 0x68, 0x33, 0x22,
                                                0x5d, 0x2c, 0x22, 0x63, 0x6c, 0x61, 0x73, 0x73, 0x69, 0x66, 0x69, 0x63, 0x61, 0x74, 0x69, 0x6f, 0x6e, 0x49,
                                                0x64, 0x22, 0x3a, 0x22, 0x31, 0x22, 0x2c, 0x22, 0x6c, 0x65, 0x61, 0x66, 0x22, 0x3a, 0x66, 0x61, 0x6c, 0x73,
                                                0x65, 0x2c, 0x22, 0x6e, 0x61, 0x6d, 0x65, 0x22, 0x3a, 0x22, 0x43, 0x6c, 0x61, 0x73, 0x73, 0x69, 0x31, 0x22,
                                                0x2c, 0x22, 0x6e, 0x75, 0x6d, 0x4f, 0x66, 0x43, 0x6f, 0x6e, 0x74, 0x65, 0x6e, 0x74, 0x73, 0x22, 0x3a, 0x31,
                                                0x2c, 0x22, 0x74, 0x79, 0x70, 0x65, 0x22, 0x3a, 0x5b, 0x31, 0x2c, 0x32, 0x2c, 0x33, 0x5d, 0x2c, 0x22, 0x69,
                                                0x64, 0x22, 0x3a, 0x22, 0x74, 0x65, 0x73, 0x74, 0x49, 0x64, 0x31, 0x22, 0x2c, 0x22, 0x73, 0x6f, 0x66, 0x74,
                                                0x4b, 0x65, 0x79, 0x4e, 0x61, 0x6d, 0x65, 0x22, 0x3a, 0x22, 0x74, 0x65, 0x73, 0x74, 0x4e, 0x61, 0x6d, 0x65,
                                                0x31, 0x22, 0x2c, 0x22, 0x73, 0x68, 0x6f, 0x72, 0x74, 0x4e, 0x61, 0x6d, 0x65, 0x22, 0x3a, 0x22, 0x63, 0x31,
                                                0x22, 0x2c, 0x22, 0x70, 0x61, 0x72, 0x65, 0x6e, 0x74, 0x61, 0x6c, 0x52, 0x61, 0x74, 0x69, 0x6e, 0x67, 0x22,
                                                0x3a, 0x5b, 0x7b, 0x22, 0x73, 0x63, 0x68, 0x65, 0x6d, 0x65, 0x22, 0x3a, 0x22, 0x64, 0x76, 0x62, 0x31, 0x22,
                                                0x2c, 0x22, 0x72, 0x61, 0x74, 0x69, 0x6e, 0x67, 0x22, 0x3a, 0x31, 0x7d, 0x2c, 0x7b, 0x22, 0x73, 0x63, 0x68,
                                                0x65, 0x6d, 0x65, 0x22, 0x3a, 0x22, 0x64, 0x76, 0x62, 0x31, 0x31, 0x22, 0x2c, 0x22, 0x72, 0x61, 0x74, 0x69,
                                                0x6e, 0x67, 0x22, 0x3a, 0x31, 0x31, 0x7d, 0x5d, 0x2c, 0x22, 0x69, 0x6e, 0x74, 0x31, 0x22, 0x3a, 0x30, 0x2e,
                                                0x30, 0x30, 0x2c, 0x22, 0x69, 0x6e, 0x74, 0x32, 0x22, 0x3a, 0x33, 0x34, 0x35, 0x2c, 0x22, 0x69, 0x6e, 0x74,
                                                0x33, 0x22, 0x3a, 0x34, 0x32, 0x39, 0x34, 0x39, 0x36, 0x37, 0x32, 0x39, 0x35, 0x2c, 0x22, 0x69, 0x6e, 0x74,
                                                0x34, 0x22, 0x3a, 0x2d, 0x32, 0x31, 0x34, 0x37, 0x34, 0x38, 0x33, 0x36, 0x34, 0x37, 0x2c, 0x22, 0x69, 0x6e,
                                                0x74, 0x35, 0x22, 0x3a, 0x39, 0x32, 0x32, 0x33, 0x33, 0x37, 0x32, 0x30, 0x33, 0x36, 0x38, 0x35, 0x34, 0x37,
                                                0x37, 0x2c, 0x22, 0x69, 0x6e, 0x74, 0x36, 0x22, 0x3a, 0x2d, 0x39, 0x32, 0x32, 0x33, 0x33, 0x37, 0x32, 0x30,
                                                0x33, 0x36, 0x38, 0x35, 0x34, 0x37, 0x37, 0x7d, 0x2c, 0x7b, 0x22, 0x61, 0x64, 0x75, 0x6c, 0x74, 0x22, 0x3a,
                                                0x66, 0x61, 0x6c, 0x73, 0x65, 0x2c, 0x22, 0x64, 0x65, 0x73, 0x63, 0x72, 0x69, 0x70, 0x74, 0x69, 0x6f, 0x6e,
                                                0x22, 0x3a, 0x5b, 0x22, 0x62, 0x6c, 0x61, 0x68, 0x31, 0x22, 0x2c, 0x22, 0x62, 0x6c, 0x61, 0x68, 0x32, 0x22,
                                                0x2c, 0x22, 0x62, 0x6c, 0x61, 0x68, 0x33, 0x22, 0x2c, 0x22, 0x62, 0x6c, 0x61, 0x68, 0x34, 0x22, 0x2c, 0x22,
                                                0x62, 0x6c, 0x61, 0x68, 0x35, 0x22, 0x2c, 0x22, 0x62, 0x6c, 0x61, 0x68, 0x36, 0x22, 0x5d, 0x2c, 0x22, 0x63,
                                                0x6c, 0x61, 0x73, 0x73, 0x69, 0x66, 0x69, 0x63, 0x61, 0x74, 0x69, 0x6f, 0x6e, 0x49, 0x64, 0x22, 0x3a, 0x22,
                                                0x32, 0x22, 0x2c, 0x22, 0x6c, 0x65, 0x61, 0x66, 0x22, 0x3a, 0x74, 0x72, 0x75, 0x65, 0x2c, 0x22, 0x6e, 0x61,
                                                0x6d, 0x65, 0x22, 0x3a, 0x22, 0x43, 0x6c, 0x61, 0x73, 0x73, 0x69, 0x32, 0x22, 0x2c, 0x22, 0x6e, 0x75, 0x6d,
                                                0x4f, 0x66, 0x43, 0x6f, 0x6e, 0x74, 0x65, 0x6e, 0x74, 0x73, 0x22, 0x3a, 0x32, 0x2c, 0x22, 0x74, 0x79, 0x70,
                                                0x65, 0x22, 0x3a, 0x5b, 0x31, 0x2c, 0x32, 0x2c, 0x33, 0x2c, 0x34, 0x2c, 0x35, 0x2c, 0x36, 0x5d, 0x2c, 0x22,
                                                0x69, 0x64, 0x22, 0x3a, 0x22, 0x74, 0x65, 0x73, 0x74, 0x49, 0x64, 0x32, 0x22, 0x2c, 0x22, 0x73, 0x6f, 0x66,
                                                0x74, 0x4b, 0x65, 0x79, 0x4e, 0x61, 0x6d, 0x65, 0x22, 0x3a, 0x22, 0x74, 0x65, 0x73, 0x74, 0x4e, 0x61, 0x6d,
                                                0x65, 0x32, 0x22, 0x2c, 0x22, 0x73, 0x68, 0x6f, 0x72, 0x74, 0x4e, 0x61, 0x6d, 0x65, 0x22, 0x3a, 0x22, 0x63,
                                                0x32, 0x22, 0x2c, 0x22, 0x70, 0x61, 0x72, 0x65, 0x6e, 0x74, 0x61, 0x6c, 0x52, 0x61, 0x74, 0x69, 0x6e, 0x67,
                                                0x22, 0x3a, 0x5b, 0x7b, 0x22, 0x73, 0x63, 0x68, 0x65, 0x6d, 0x65, 0x22, 0x3a, 0x22, 0x64, 0x76, 0x62, 0x32,
                                                0x22, 0x2c, 0x22, 0x72, 0x61, 0x74, 0x69, 0x6e, 0x67, 0x22, 0x3a, 0x32, 0x7d, 0x2c, 0x7b, 0x22, 0x73, 0x63,
                                                0x68, 0x65, 0x6d, 0x65, 0x22, 0x3a, 0x22, 0x64, 0x76, 0x62, 0x32, 0x32, 0x22, 0x2c, 0x22, 0x72, 0x61, 0x74,
                                                0x69, 0x6e, 0x67, 0x22, 0x3a, 0x32, 0x32, 0x7d, 0x5d, 0x2c, 0x22, 0x69, 0x6e, 0x74, 0x31, 0x22, 0x3a, 0x36,
                                                0x45, 0x30, 0x2c, 0x22, 0x69, 0x6e, 0x74, 0x32, 0x22, 0x3a, 0x2d, 0x31, 0x2e, 0x30, 0x35, 0x2c, 0x22, 0x69,
                                                0x6e, 0x74, 0x33, 0x22, 0x3a, 0x2d, 0x35, 0x2e, 0x36, 0x65, 0x38, 0x2c, 0x22, 0x69, 0x6e, 0x74, 0x34, 0x22,
                                                0x3a, 0x30, 0x2e, 0x30, 0x30, 0x30, 0x30, 0x32, 0x2c, 0x22, 0x69, 0x6e, 0x74, 0x35, 0x22, 0x3a, 0x33, 0x45,
                                                0x2d, 0x35, 0x2c, 0x22, 0x69, 0x6e, 0x74, 0x36, 0x22, 0x3a, 0x30, 0x2e, 0x30, 0x31, 0x65, 0x35, 0x7d, 0x5d,
                                                0x2c, 0x22, 0x65, 0x72, 0x72, 0x6f, 0x72, 0x22, 0x3a, 0x5b, 0x5d, 0x2c, 0x22, 0x74, 0x6f, 0x74, 0x61, 0x6c,
                                                0x22, 0x3a, 0x32, 0x7d
                                            };
    uint32_t                        json_length = sizeof(json);
    JSON_HEADER_OBJECT              header_object = {0U};
    uint32_t                        ui_index = 0U;
    JSON_CLASSIFICATION_DETAILS     cd = {0U};
    uint32_t                        number_of_objects = 2U;

    status = JSON_PARSER_UTIL_API_ReadObject(
                                            json,
                                            json_length,
                                            &ui_index,
                                            &header_object,
                                            JSON_PARSE_TEST_FillHeaderObject);

    CU_ASSERT_EQUAL(status, SYSTEM_STATUS_OK);
    CU_ASSERT_EQUAL(2, header_object.total);

    status = JSON_PARSER_UTIL_API_ExtractRootElementArray (
                                            json,
                                            json_length,
                                            "classifications",
                                            &cd,
                                            &number_of_objects,
                                            NULL,
                                            JSON_InitialiseClassificationDetail,
                                            JSON_PARSE_TEST_FillClassificationDetail,
                                            JSON_PARSE_TEST_DumpClassificationDetail);

    CU_ASSERT_EQUAL(number_of_objects, 2);
    CU_ASSERT_EQUAL(status, SYSTEM_STATUS_OK);

}

/******************************************************************************
*  Function Name : JSON_PARSER_UTIL_TEST_EmptyParentalRating
******************************************************************************/
/*!
*  \brief         This function will parse test object.Where one of the object is empty.
*
*  \param         void
*
*  \return        void
******************************************************************************/
static void JSON_PARSER_UTIL_TEST_EmptyParentalRating(void)
{

    SYSTEM_STATUS                   status = SYSTEM_STATUS_NOT_OK;
/*This is hex representation of JSON object.For readable format refer json_parser_util_test_responses.txt*/
    char                            json[] = {
                                                0x7b, 0x22, 0x63, 0x6c, 0x61, 0x73, 0x73, 0x69, 0x66, 0x69, 0x63, 0x61, 0x74, 0x69, 0x6f, 0x6e, 0x73, 0x22,
                                                0x3a, 0x5b, 0x7b, 0x22, 0x61, 0x64, 0x75, 0x6c, 0x74, 0x22, 0x3a, 0x74, 0x72, 0x75, 0x65, 0x2c, 0x22, 0x64,
                                                0x65, 0x73, 0x63, 0x72, 0x69, 0x70, 0x74, 0x69, 0x6f, 0x6e, 0x22, 0x3a, 0x22, 0x22, 0x2c, 0x22, 0x63, 0x6c,
                                                0x61, 0x73, 0x73, 0x69, 0x66, 0x69, 0x63, 0x61, 0x74, 0x69, 0x6f, 0x6e, 0x49, 0x64, 0x22, 0x3a, 0x22, 0x31,
                                                0x22, 0x2c, 0x22, 0x6c, 0x65, 0x61, 0x66, 0x22, 0x3a, 0x6e, 0x75, 0x6c, 0x6c, 0x2c, 0x22, 0x6e, 0x61, 0x6d,
                                                0x65, 0x22, 0x3a, 0x22, 0x43, 0x6c, 0x61, 0x73, 0x73, 0x69, 0x31, 0x22, 0x2c, 0x22, 0x6e, 0x75, 0x6d, 0x4f,
                                                0x66, 0x43, 0x6f, 0x6e, 0x74, 0x65, 0x6e, 0x74, 0x73, 0x22, 0x3a, 0x31, 0x2c, 0x22, 0x74, 0x79, 0x70, 0x65,
                                                0x22, 0x3a, 0x6e, 0x75, 0x6c, 0x6c, 0x2c, 0x22, 0x69, 0x64, 0x22, 0x3a, 0x22, 0x74, 0x65, 0x73, 0x74, 0x49,
                                                0x64, 0x31, 0x22, 0x2c, 0x22, 0x73, 0x6f, 0x66, 0x74, 0x4b, 0x65, 0x79, 0x4e, 0x61, 0x6d, 0x65, 0x22, 0x3a,
                                                0x22, 0x74, 0x65, 0x73, 0x74, 0x4e, 0x61, 0x6d, 0x65, 0x31, 0x22, 0x2c, 0x22, 0x73, 0x68, 0x6f, 0x72, 0x74,
                                                0x4e, 0x61, 0x6d, 0x65, 0x22, 0x3a, 0x22, 0x63, 0x31, 0x22, 0x2c, 0x22, 0x70, 0x61, 0x72, 0x65, 0x6e, 0x74,
                                                0x61, 0x6c, 0x52, 0x61, 0x74, 0x69, 0x6e, 0x67, 0x22, 0x3a, 0x5b, 0x5d, 0x7d, 0x5d, 0x2c, 0x22, 0x65, 0x72,
                                                0x72, 0x6f, 0x72, 0x22, 0x3a, 0x5b, 0x5d, 0x2c, 0x22, 0x74, 0x6f, 0x74, 0x61, 0x6c, 0x22, 0x3a, 0x31, 0x7d
                                            };
    uint32_t                        json_length = sizeof(json);
    JSON_HEADER_OBJECT              header_object = {0U};
    uint32_t                        ui_index = 0U;
    JSON_CLASSIFICATION_DETAILS     cd = {0U};
    uint32_t                        number_of_objects = 1U;

    status = JSON_PARSER_UTIL_API_ReadObject(
                                            json,
                                            json_length,
                                            &ui_index,
                                            &header_object,
                                            JSON_PARSE_TEST_FillHeaderObject);

    CU_ASSERT_EQUAL(status, SYSTEM_STATUS_OK);
    CU_ASSERT_EQUAL(1, header_object.total);

    status = JSON_PARSER_UTIL_API_ExtractRootElementArray (
                                            json,
                                            json_length,
                                            "classifications",
                                            &cd,
                                            &number_of_objects,
                                            NULL,
                                            JSON_InitialiseClassificationDetail,
                                            JSON_PARSE_TEST_FillClassificationDetail,
                                            JSON_PARSE_TEST_EmptyParentalRatingObject);

    CU_ASSERT_EQUAL(status, SYSTEM_STATUS_OK);

}

/******************************************************************************
*  Function Name : JSON_PARSER_UTIL_TEST_DataTypeMisMatch
******************************************************************************/
/*!
*  \brief         This function will parse test object.
*                 Where datatypes of elements are not matching .expected types.
*
*  \param         void
*
*  \return        void
******************************************************************************/
static void JSON_PARSER_UTIL_TEST_DataTypeMisMatch(void)
{

    SYSTEM_STATUS                   status = SYSTEM_STATUS_NOT_OK;
/*This is hex representation of JSON object.For readable format refer json_parser_util_test_responses.txt*/
    char                            json[] = {
                                                0x7b, 0x22, 0x63, 0x6c, 0x61, 0x73, 0x73, 0x69, 0x66, 0x69, 0x63, 0x61, 0x74, 0x69, 0x6f, 0x6e, 0x73, 0x22,
                                                0x3a, 0x5b, 0x7b, 0x22, 0x61, 0x64, 0x75, 0x6c, 0x74, 0x22, 0x3a, 0x22, 0x74, 0x72, 0x75, 0x65, 0x22, 0x2c,
                                                0x22, 0x64, 0x65, 0x73, 0x63, 0x72, 0x69, 0x70, 0x74, 0x69, 0x6f, 0x6e, 0x22, 0x3a, 0x31, 0x2c, 0x22, 0x63,
                                                0x6c, 0x61, 0x73, 0x73, 0x69, 0x66, 0x69, 0x63, 0x61, 0x74, 0x69, 0x6f, 0x6e, 0x49, 0x64, 0x22, 0x3a, 0x74,
                                                0x72, 0x75, 0x65, 0x2c, 0x22, 0x6c, 0x65, 0x61, 0x66, 0x22, 0x3a, 0x31, 0x2c, 0x22, 0x6e, 0x61, 0x6d, 0x65,
                                                0x22, 0x3a, 0x5b, 0x22, 0x61, 0x22, 0x2c, 0x22, 0x62, 0x22, 0x5d, 0x2c, 0x22, 0x6e, 0x75, 0x6d, 0x4f, 0x66,
                                                0x43, 0x6f, 0x6e, 0x74, 0x65, 0x6e, 0x74, 0x73, 0x22, 0x3a, 0x5b, 0x31, 0x2c, 0x32, 0x5d, 0x2c, 0x22, 0x74,
                                                0x79, 0x70, 0x65, 0x22, 0x3a, 0x74, 0x72, 0x75, 0x65, 0x2c, 0x22, 0x69, 0x64, 0x22, 0x3a, 0x7b, 0x7d, 0x2c,
                                                0x22, 0x73, 0x6f, 0x66, 0x74, 0x4b, 0x65, 0x79, 0x4e, 0x61, 0x6d, 0x65, 0x22, 0x3a, 0x5b, 0x5d, 0x2c, 0x22,
                                                0x73, 0x68, 0x6f, 0x72, 0x74, 0x4e, 0x61, 0x6d, 0x65, 0x22, 0x3a, 0x5b, 0x74, 0x72, 0x75, 0x65, 0x2c, 0x66,
                                                0x61, 0x6c, 0x73, 0x65, 0x5d, 0x2c, 0x22, 0x70, 0x61, 0x72, 0x65, 0x6e, 0x74, 0x61, 0x6c, 0x52, 0x61, 0x74,
                                                0x69, 0x6e, 0x67, 0x22, 0x3a, 0x7b, 0x22, 0x73, 0x63, 0x68, 0x65, 0x6d, 0x65, 0x22, 0x3a, 0x22, 0x64, 0x76,
                                                0x62, 0x31, 0x22, 0x2c, 0x22, 0x72, 0x61, 0x74, 0x69, 0x6e, 0x67, 0x22, 0x3a, 0x31, 0x7d, 0x7d, 0x2c, 0x7b,
                                                0x22, 0x61, 0x64, 0x75, 0x6c, 0x74, 0x22, 0x3a, 0x31, 0x2c, 0x22, 0x64, 0x65, 0x73, 0x63, 0x72, 0x69, 0x70,
                                                0x74, 0x69, 0x6f, 0x6e, 0x22, 0x3a, 0x5b, 0x22, 0x62, 0x6c, 0x61, 0x68, 0x32, 0x22, 0x5d, 0x2c, 0x22, 0x63,
                                                0x6c, 0x61, 0x73, 0x73, 0x69, 0x66, 0x69, 0x63, 0x61, 0x74, 0x69, 0x6f, 0x6e, 0x49, 0x64, 0x22, 0x3a, 0x22,
                                                0x32, 0x22, 0x2c, 0x22, 0x6c, 0x65, 0x61, 0x66, 0x22, 0x3a, 0x74, 0x72, 0x75, 0x65, 0x2c, 0x22, 0x6e, 0x61,
                                                0x6d, 0x65, 0x22, 0x3a, 0x22, 0x43, 0x6c, 0x61, 0x73, 0x73, 0x69, 0x32, 0x22, 0x2c, 0x22, 0x6e, 0x75, 0x6d,
                                                0x4f, 0x66, 0x43, 0x6f, 0x6e, 0x74, 0x65, 0x6e, 0x74, 0x73, 0x22, 0x3a, 0x5b, 0x5d, 0x2c, 0x22, 0x74, 0x79,
                                                0x70, 0x65, 0x22, 0x3a, 0x7b, 0x22, 0x61, 0x22, 0x3a, 0x31, 0x7d, 0x2c, 0x22, 0x69, 0x64, 0x22, 0x3a, 0x22,
                                                0x74, 0x65, 0x73, 0x74, 0x49, 0x64, 0x32, 0x22, 0x2c, 0x22, 0x73, 0x6f, 0x66, 0x74, 0x4b, 0x65, 0x79, 0x4e,
                                                0x61, 0x6d, 0x65, 0x22, 0x3a, 0x22, 0x74, 0x65, 0x73, 0x74, 0x4e, 0x61, 0x6d, 0x65, 0x32, 0x22, 0x2c, 0x22,
                                                0x73, 0x68, 0x6f, 0x72, 0x74, 0x4e, 0x61, 0x6d, 0x65, 0x22, 0x3a, 0x22, 0x63, 0x32, 0x22, 0x2c, 0x22, 0x63,
                                                0x22, 0x3a, 0x33, 0x2c, 0x22, 0x70, 0x61, 0x72, 0x65, 0x6e, 0x74, 0x61, 0x6c, 0x52, 0x61, 0x74, 0x69, 0x6e,
                                                0x67, 0x22, 0x3a, 0x5b, 0x22, 0x31, 0x22, 0x2c, 0x22, 0x33, 0x22, 0x5d, 0x7d, 0x5d, 0x2c, 0x22, 0x65, 0x72,
                                                0x72, 0x6f, 0x72, 0x22, 0x3a, 0x5b, 0x5d, 0x2c, 0x22, 0x74, 0x6f, 0x74, 0x61, 0x6c, 0x22, 0x3a, 0x32, 0x7d
                                            };
    uint32_t                        json_length = sizeof(json);
    JSON_HEADER_OBJECT              header_object = {0U};
    uint32_t                        ui_index = 0U;
    JSON_CLASSIFICATION_DETAILS     cd = {0U};
    uint32_t                        number_of_objects = 2U;

    status = JSON_PARSER_UTIL_API_ReadObject(
                                            json,
                                            json_length,
                                            &ui_index,
                                            &header_object,
                                            JSON_PARSE_TEST_FillHeaderObject);

    CU_ASSERT_EQUAL(status, SYSTEM_STATUS_OK);
    CU_ASSERT_EQUAL(2, header_object.total);

    status = JSON_PARSER_UTIL_API_ExtractRootElementArray (
                                            json,
                                            json_length,
                                            "classifications",
                                            &cd,
                                            &number_of_objects,
                                            NULL,
                                            JSON_InitialiseClassificationDetail,
                                            JSON_PARSE_TEST_FillClassificationDetail,
                                            JSON_PARSE_TEST_DataTypeMisMatch);

    CU_ASSERT_EQUAL(status, SYSTEM_STATUS_OK);

}

/******************************************************************************
*  Function Name : JSON_PARSER_UTIL_TEST_InvalidJson
******************************************************************************/
/*!
*  \brief         This function will parse test object.
*                 Where datatypes of elements are not matching .expected types.
*
*  \param         void
*
*  \return        void
******************************************************************************/
static void JSON_PARSER_UTIL_TEST_InvalidJson(void)
{

    SYSTEM_STATUS                   status = SYSTEM_STATUS_NOT_OK;
/*This is hex representation of JSON object.For readable format refer json_parser_util_test_responses.txt*/
    char                            json[] = {
                                                0x7b, 0x22, 0x63, 0x6c, 0x61, 0x73, 0x73, 0x69, 0x66, 0x69, 0x63, 0x61, 0x74, 0x69, 0x6f, 0x6e, 0x73, 0x22,
                                                0x3a, 0x5b, 0x7b, 0x22, 0x61, 0x64, 0x75, 0x6c, 0x74, 0x22, 0x3a, 0x74, 0x72, 0x75, 0x2c, 0x22, 0x64, 0x65,
                                                0x73, 0x63, 0x72, 0x69, 0x70, 0x74, 0x69, 0x6f, 0x6e, 0x22, 0x3a, 0x22, 0x62, 0x6c, 0x61, 0x68, 0x31, 0x2c,
                                                0x22, 0x63, 0x6c, 0x61, 0x73, 0x73, 0x69, 0x66, 0x69, 0x63, 0x61, 0x74, 0x69, 0x6f, 0x6e, 0x49, 0x64, 0x22,
                                                0x3a, 0x22, 0x31, 0x22, 0x2c, 0x22, 0x6c, 0x65, 0x61, 0x66, 0x22, 0x3a, 0x66, 0x61, 0x6c, 0x73, 0x65, 0x22,
                                                0x6e, 0x61, 0x6d, 0x65, 0x22, 0x3a, 0x22, 0x43, 0x6c, 0x61, 0x73, 0x73, 0x69, 0x31, 0x22, 0x2c, 0x22, 0x6e,
                                                0x75, 0x6d, 0x4f, 0x66, 0x43, 0x6f, 0x6e, 0x74, 0x65, 0x6e, 0x74, 0x73, 0x22, 0x3a, 0x31, 0x2c, 0x22, 0x74,
                                                0x79, 0x70, 0x65, 0x22, 0x3a, 0x31, 0x2c, 0x22, 0x69, 0x64, 0x22, 0x3a, 0x22, 0x74, 0x65, 0x73, 0x74, 0x49,
                                                0x64, 0x31, 0x22, 0x2c, 0x22, 0x73, 0x6f, 0x66, 0x74, 0x4b, 0x65, 0x79, 0x4e, 0x61, 0x6d, 0x65, 0x22, 0x3a,
                                                0x22, 0x74, 0x65, 0x73, 0x74, 0x4e, 0x61, 0x27, 0x6d, 0x65, 0x31, 0x22, 0x22, 0x73, 0x68, 0x6f, 0x72, 0x74,
                                                0x4e, 0x61, 0x6d, 0x65, 0x22, 0x3a, 0x22, 0x63, 0x31, 0x22, 0x2c, 0x22, 0x70, 0x61, 0x72, 0x65, 0x6e, 0x74,
                                                0x61, 0x6c, 0x52, 0x61, 0x74, 0x69, 0x6e, 0x67, 0x22, 0x3a, 0x7b, 0x22, 0x73, 0x63, 0x68, 0x65, 0x6d, 0x65,
                                                0x22, 0x3a, 0x22, 0x64, 0x76, 0x62, 0x31, 0x22, 0x2c, 0x22, 0x72, 0x61, 0x74, 0x69, 0x6e, 0x67, 0x22, 0x3a,
                                                0x31, 0x7d, 0x5d, 0x7d, 0x2c, 0x7b, 0x22, 0x61, 0x64, 0x75, 0x6c, 0x74, 0x22, 0x3a, 0x66, 0x61, 0x6c, 0x73,
                                                0x65, 0x2c, 0x22, 0x64, 0x65, 0x73, 0x63, 0x72, 0x69, 0x70, 0x74, 0x69, 0x6f, 0x6e, 0x22, 0x3a, 0x22, 0x62,
                                                0x6c, 0x61, 0x68, 0x32, 0x22, 0x2c, 0x22, 0x63, 0x6c, 0x61, 0x73, 0x73, 0x69, 0x66, 0x69, 0x63, 0x61, 0x74,
                                                0x69, 0x6f, 0x6e, 0x49, 0x64, 0x22, 0x3a, 0x22, 0x32, 0x22, 0x2c, 0x22, 0x6c, 0x65, 0x61, 0x66, 0x22, 0x3a,
                                                0x74, 0x72, 0x75, 0x65, 0x2c, 0x22, 0x6e, 0x61, 0x6d, 0x65, 0x22, 0x22, 0x43, 0x6c, 0x61, 0x73, 0x73, 0x69,
                                                0x32, 0x22, 0x2c, 0x22, 0x6e, 0x75, 0x6d, 0x4f, 0x66, 0x43, 0x6f, 0x6e, 0x74, 0x65, 0x6e, 0x74, 0x73, 0x22,
                                                0x3a, 0x32, 0x2c, 0x22, 0x74, 0x79, 0x70, 0x65, 0x22, 0x3a, 0x32, 0x2c, 0x22, 0x69, 0x64, 0x22, 0x3a, 0x22,
                                                0x74, 0x65, 0x73, 0x74, 0x49, 0x64, 0x32, 0x22, 0x2c, 0x22, 0x73, 0x6f, 0x66, 0x74, 0x4b, 0x65, 0x79, 0x4e,
                                                0x61, 0x6d, 0x65, 0x22, 0x3a, 0x22, 0x74, 0x65, 0x73, 0x74, 0x4e, 0x61, 0x6d, 0x65, 0x32, 0x22, 0x22, 0x73,
                                                0x68, 0x6f, 0x72, 0x74, 0x4e, 0x61, 0x6d, 0x65, 0x22, 0x3a, 0x22, 0x63, 0x32, 0x22, 0x2c, 0x22, 0x70, 0x61,
                                                0x72, 0x65, 0x6e, 0x74, 0x61, 0x6c, 0x52, 0x61, 0x74, 0x69, 0x6e, 0x67, 0x22, 0x3a, 0x5b, 0x7b, 0x22, 0x73,
                                                0x63, 0x68, 0x65, 0x6d, 0x65, 0x22, 0x3a, 0x22, 0x64, 0x76, 0x62, 0x32, 0x22, 0x2c, 0x22, 0x72, 0x61, 0x74,
                                                0x69, 0x6e, 0x67, 0x22, 0x3a, 0x32, 0x7d, 0x5d, 0x7d, 0x5d, 0x2c, 0x22, 0x65, 0x72, 0x72, 0x6f, 0x72, 0x22,
                                                0x3a, 0x5b, 0x5d, 0x2c, 0x22, 0x74, 0x6f, 0x74, 0x61, 0x6c, 0x22, 0x3a, 0x32, 0x7d
                                             };
    uint32_t                        json_length = sizeof(json);
    JSON_HEADER_OBJECT              header_object = {0U};
    uint32_t                        ui_index = 0U;
    JSON_CLASSIFICATION_DETAILS     cd = {0U};
    uint32_t                        number_of_objects = 2U;

    status = JSON_PARSER_UTIL_API_ReadObject(
                                            json,
                                            json_length,
                                            &ui_index,
                                            &header_object,
                                            JSON_PARSE_TEST_FillHeaderObject);

    CU_ASSERT_EQUAL(status, SYSTEM_STATUS_OK);
    CU_ASSERT_EQUAL(0, header_object.total);

    status = JSON_PARSER_UTIL_API_ExtractRootElementArray (
                                            json,
                                            json_length,
                                            "classifications",
                                            &cd,
                                            &number_of_objects,
                                            NULL,
                                            JSON_InitialiseClassificationDetail,
                                            JSON_PARSE_TEST_FillClassificationDetail,
                                            JSON_PARSE_TEST_InvalidJson);

    CU_ASSERT_EQUAL(status, SYSTEM_STATUS_OK);

}

CU_TestInfo json_parser_test_suite[] = {
    {"01 - PARSE TEST JSON OBJECT", JSON_PARSER_UTIL_TEST_ClassificationObjectSuccess},
    {"02 - PARSE EMPTY OBJECT", JSON_PARSER_UTIL_TEST_EmptyParentalRating},
    {"03 - PARSE MISMATCH DATA TYPE", JSON_PARSER_UTIL_TEST_DataTypeMisMatch},
    {"04 - PARSE INVALID JSON", JSON_PARSER_UTIL_TEST_InvalidJson},
    CU_TEST_INFO_NULL
};

CU_SuiteInfo * get_json_parser_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[JSON PARSER List]", JSON_PARSER_TEST_InitSuite, JSON_PARSER_TEST_CleanSuite, json_parser_test_suite};
    return &this_suit_info;
}

