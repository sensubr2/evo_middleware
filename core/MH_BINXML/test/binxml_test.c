/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/



#include <stdio.h>
#include <string.h>
#include <stdbool.h>

/* CMCF Includes */
#include "diag_log.h"
#include "memman_api.h"

/* BinXML Includes */
#include "binxml_api.h"
#include "binxml_log.h"
#include "expected_tags_values.h"

/* CUnit Includes */
#include "CUnit.h"
#include "Automated.h"

#define SCHEMA_A 1U
#define SCHEMA_B 2U
#define DATA_INPUT_1 1U
#define DATA_INPUT_2 2U

static void BINXML_CU_display_run_summary(void);
int32_t BINXML_Cunit_Framework(void);
void BINXML_Test_Cases (void);
void BINXML_Test_Decode(void);
void BINXML_Test_Init(void);
void BINXML_Test_Distroy_Decoder(void);
void BINXML_Build_Expected_Tag_Value_List(uint8_t schema, uint8_t input);
void BINXML_Test_Decode_two_different_data_same_schema(void);
void BINXML_Test_Decode_with_modified_schema(void);
void BINXML_Test_Init_Decoder(void);
void BINXML_Test_Init_Two_Decoder(void);


static BINXML_API_DECODER_HANDLE *decoder_handler_first = NULL;
static BINXML_API_DECODER_HANDLE *decoder_handler_second = NULL;

static MEMMAN_API_MemoryPoolHandle  *g_binxml_test_memman_pool = NULL;
static char  g_binxml_test_memman_pool_name [MEMMAN_API_MAX_POOL_NAME_LEN] = "binxml_test";
static uint32_t                        binxml_test_memman_poolflags   = 0U;
static uint32_t                        binxml_test_memman_poolsize    = 50000U;

extern unsigned char sample_input1_schemaA[];
extern unsigned char sample_input2_schemaA[];
extern unsigned char content_schemaA[];
extern unsigned char content_modifiedA[];
extern unsigned char decoderInit_schemaA[];
extern unsigned char decoderInit_modifiedA[];

unsigned char *content_schema;
unsigned char *decoderInit;
unsigned char *sample_input;
bool crosscheck_decoded_values = false;

/******************************************************************************/
static BINXML_API_STATUS BINXML_Decode_Callback(
                                BINXML_API_DECODER_HANDLE *decoder_handler,
                                void *p_arg,
                                BINXML_API_DECODER_OUTPUT *result)
/******************************************************************************/
{
    BINXML_API_STATUS callback_ret_status = BINXML_API_STATUS_OK;

    BINXML_DECLARE_FUNCTION("BINXML_Decode_Callback");

    p_arg = p_arg; /* MISRA */
    decoder_handler = decoder_handler; /* MISRA */
    result = result; /* MISRA */

    switch(result->output_type)
    {
    case BINXML_API_OUTPUT_TYPE_ELEMENT_START_ELEMENT:
        BINXML_LOG_INFO1(("<Start> ElemName: %s | ElemOffset: %d\n",
                    result->output_element.element_name->element_name,
                    result->output_element.element_name->element_offset));
        break;

    case BINXML_API_OUTPUT_TYPE_ELEMENT_END_ELEMENT:
        BINXML_LOG_INFO1(("<End> ElemName: %s | ElemOffset: %d\n",
                    result->output_element.element_name->element_name,
                    result->output_element.element_name->element_offset));
        break;

    case BINXML_API_OUTPUT_TYPE_ELEMENT_DECODED_RESULT:
        switch(result->output_element.decoded_element->native_type)
        {
            char temp_str[25];

            case BINXML_API_NATIVE_TYPE_INT32:
            case BINXML_API_NATIVE_TYPE_UINT32:
            case BINXML_API_NATIVE_TYPE_FLOAT:
            case BINXML_API_NATIVE_TYPE_DOUBLE:
            case BINXML_API_NATIVE_TYPE_BOOLEAN:
                BINXML_LOG_INFO1(("ParName: %s | TagName: %s | TagValue: %u | NativeType: %d | Offset: %d\n",
                        result->output_element.decoded_element->parent_element_name,
                        result->output_element.decoded_element->tag_name,
                        result->output_element.decoded_element->tag_value.int_value,
                        result->output_element.decoded_element->native_type,
                        result->output_element.decoded_element->tag_offset));
                sprintf(temp_str,"%u",result->output_element.decoded_element->tag_value.int_value);
                (void)TestExpectedTagAndValue(result->output_element.decoded_element->tag_name, temp_str);
                break;
            case BINXML_API_NATIVE_TYPE_STRING_UTF8:
            case BINXML_API_NATIVE_TYPE_BINARY_WITH_LENGTH:
            case BINXML_API_NATIVE_TYPE_QNAME:
                BINXML_LOG_INFO1(("ParName: %s | TagName: %s | TagValue: %s | NativeType: %d | Offset: %d\n",
                        result->output_element.decoded_element->parent_element_name,
                        result->output_element.decoded_element->tag_name,
                        result->output_element.decoded_element->tag_value.string_value,
                        result->output_element.decoded_element->native_type,
                        result->output_element.decoded_element->tag_offset));
                (void)TestExpectedTagAndValue(result->output_element.decoded_element->tag_name,(char *) result->output_element.decoded_element->tag_value.string_value);
                break;
        }
    }

    return callback_ret_status;
}

/******************************************************************************/
void BINXML_Test_Decode()
/******************************************************************************/
{
    BINXML_API_STATUS status = BINXML_API_STATUS_NOT_OK;

    BINXML_DECLARE_FUNCTION("BINXML_Test_Decode");

    sample_input = &(sample_input1_schemaA[0]);
    status = BINXML_API_Decode(decoder_handler_first,
                            (char *)sample_input,
                            NULL,
                            (BINXML_API_DECODE_CALLBACK)BINXML_Decode_Callback);
    CU_ASSERT_EQUAL(status, BINXML_API_STATUS_OK);
}

/******************************************************************************/
void BINXML_Test_Init_Decoder()
/******************************************************************************/
{
    BINXML_API_STATUS status = BINXML_API_STATUS_NOT_OK;

    BINXML_DECLARE_FUNCTION("BINXML_Test_Decode");

    content_schema = &(content_schemaA[0]);
    decoderInit = &(decoderInit_schemaA[0]);
    status = BINXML_API_InitDecoder((char *)content_schema,
                                 (char *)decoderInit,
                                 &decoder_handler_first);
    CU_ASSERT_EQUAL(status, BINXML_API_STATUS_OK);
    BINXML_LOG_INFO1(("BINXML_API_Initialise - status: 0x%x\n", status));
}

/******************************************************************************/
void BINXML_Test_Init_Two_Decoder()
/******************************************************************************/
{
    BINXML_API_STATUS status = BINXML_API_STATUS_NOT_OK;
    int index;

    BINXML_DECLARE_FUNCTION("BINXML_Test_Decode");

    status = BINXML_API_InitDecoder((char *)content_schema,
                                 (char *)decoderInit,
                                 &decoder_handler_first);
    CU_ASSERT_EQUAL(status, BINXML_API_STATUS_OK);
    BINXML_LOG_INFO1(("BINXML_API_Initialise - status: 0x%x\n", status));

    for (index = 0; index < 1; index++)
    {
        status = BINXML_API_Decode(decoder_handler_first,
                                (char *)sample_input,
                                NULL,
                                (BINXML_API_DECODE_CALLBACK)BINXML_Decode_Callback);
        CU_ASSERT_EQUAL(status, BINXML_API_STATUS_OK);
    }
}

/******************************************************************************/
void BINXML_Test_Distroy_Decoder()
/******************************************************************************/
{
    BINXML_API_STATUS status = BINXML_API_STATUS_NOT_OK;

    BINXML_DECLARE_FUNCTION("BINXML_Test_Distroy_Decoder");

    status = BINXML_API_DestroyDecoder(decoder_handler_first);
    CU_ASSERT_EQUAL(status, BINXML_API_STATUS_OK);
    decoder_handler_first = NULL;
    BINXML_LOG_INFO1(("BINXML_Test_Distroy_Decoder - status: 0x%x\n", status));

    /* try to distroy again, expect error */
    status = BINXML_API_DestroyDecoder(decoder_handler_first);
    CU_ASSERT_EQUAL(status, BINXML_API_STATUS_NOT_OK);
    BINXML_LOG_INFO1(("BINXML_Test_Distroy_Decoder - status: 0x%x\n", status));
}

/******************************************************************************/
void BINXML_Build_Expected_Tag_Value_List(uint8_t schema, uint8_t input)
/******************************************************************************/
{
    InitExpectedValuesList();

    if( (SCHEMA_A == schema) && (DATA_INPUT_1 == input) )
    {
        (void)AddExpectedTagValue("lang", "0");
        (void)AddExpectedTagValue("q3:name","0");
        (void)AddExpectedTagValue("q3:shortDescr","1");
        (void)AddExpectedTagValue("userNibble1","11");
        (void)AddExpectedTagValue("userNibble2","12");
        (void)AddExpectedTagValue("contentNibble1","13");
        (void)AddExpectedTagValue("contentNibble2","14");
        (void)AddExpectedTagValue("parRating","77");
        (void)AddExpectedTagValue("programId","1000");
        (void)AddExpectedTagValue("groupType","0");
        (void)AddExpectedTagValue("handleRef","0");
        (void)AddExpectedTagValue("oppvCode","oppvCode");
        (void)AddExpectedTagValue("currencyId","0");
        (void)AddExpectedTagValue("purchaseModel","0");
        (void)AddExpectedTagValue("price","420");
        (void)AddExpectedTagValue("record","0");
        (void)AddExpectedTagValue("replay","0");
        (void)AddExpectedTagValue("q3:eventHandle","0");
        (void)AddExpectedTagValue("q3:eventHandle","1");
        (void)AddExpectedTagValue("boxOfficeGenre","0");
    }
    else if( (SCHEMA_A == schema) && (DATA_INPUT_2 == input) )
    {
        (void)AddExpectedTagValue("lang", "0");
        (void)AddExpectedTagValue("q3:name","0");
        (void)AddExpectedTagValue("q3:shortDescr","1");
        (void)AddExpectedTagValue("userNibble1","1");
        (void)AddExpectedTagValue("userNibble2","2");
        (void)AddExpectedTagValue("contentNibble1","3");
        (void)AddExpectedTagValue("contentNibble2","4");
        (void)AddExpectedTagValue("parRating","5");
        (void)AddExpectedTagValue("programId","111");
        (void)AddExpectedTagValue("groupType","1");
        (void)AddExpectedTagValue("handleRef","1");
        (void)AddExpectedTagValue("oppvCode","CoDe OpPv");
        (void)AddExpectedTagValue("currencyId","0");
        (void)AddExpectedTagValue("purchaseModel","1");
        (void)AddExpectedTagValue("price","500");
        (void)AddExpectedTagValue("record","1");
        (void)AddExpectedTagValue("replay","0");
        (void)AddExpectedTagValue("q3:eventHandle","1");
        (void)AddExpectedTagValue("q3:eventHandle","0");
        (void)AddExpectedTagValue("boxOfficeGenre","3");
    }
    else
    {
    }
    crosscheck_decoded_values = true;
}
/**
 * @brief Initialize two decoder for same schema different data, decode & distroy the decoders
 */
/******************************************************************************/
void BINXML_Test_Decode_two_different_data_same_schema()
/******************************************************************************/
{
    BINXML_API_STATUS status = BINXML_API_STATUS_NOT_OK;

    BINXML_DECLARE_FUNCTION("BINXML_Test_Decode_two_different_data_same_schema");

    content_schema = &(content_schemaA[0]);
    decoderInit = &(decoderInit_schemaA[0]);
    status = BINXML_API_InitDecoder((char *)content_schema,
                                 (char *)decoderInit,
                                 &decoder_handler_first);
    CU_ASSERT_EQUAL(status, BINXML_API_STATUS_OK);

    status = BINXML_API_InitDecoder((char *)content_schema,
                                 (char *)decoderInit,
                                 &decoder_handler_second);
    CU_ASSERT_EQUAL(status, BINXML_API_STATUS_OK);

    /* decode using first handle */
    sample_input = &(sample_input1_schemaA[0]);
    BINXML_Build_Expected_Tag_Value_List(SCHEMA_A, DATA_INPUT_1);
    status = BINXML_API_Decode(decoder_handler_first,
                                (char *)sample_input,
                                NULL,
                                (BINXML_API_DECODE_CALLBACK)BINXML_Decode_Callback);
    CU_ASSERT_EQUAL(status, BINXML_API_STATUS_OK);

    /* decode using second handle */
    sample_input = &(sample_input2_schemaA[0]);
    BINXML_Build_Expected_Tag_Value_List(SCHEMA_A, DATA_INPUT_2);
    status = BINXML_API_Decode(decoder_handler_second,
                                (char *)sample_input,
                                NULL,
                                (BINXML_API_DECODE_CALLBACK)BINXML_Decode_Callback);
    CU_ASSERT_EQUAL(status, BINXML_API_STATUS_OK);

    /* distroy first handle */
    status = BINXML_API_DestroyDecoder(decoder_handler_first);
    CU_ASSERT_EQUAL(status, BINXML_API_STATUS_OK);
    decoder_handler_first = NULL;

    /* Now try to decode using deleted handle, expect error */
    status = BINXML_API_Decode(decoder_handler_first,
                                (char *)sample_input,
                                NULL,
                                (BINXML_API_DECODE_CALLBACK)BINXML_Decode_Callback);
    CU_ASSERT_EQUAL(status, BINXML_API_STATUS_NOT_OK);

    /* decode using second handle */
    BINXML_Build_Expected_Tag_Value_List(SCHEMA_A, DATA_INPUT_1);
    sample_input = &(sample_input1_schemaA[0]);
    status = BINXML_API_Decode(decoder_handler_second,
                                (char *)sample_input,
                                NULL,
                                (BINXML_API_DECODE_CALLBACK)BINXML_Decode_Callback);
    CU_ASSERT_EQUAL(status, BINXML_API_STATUS_OK);

    /* Now distroy second handle too */
    status = BINXML_API_DestroyDecoder(decoder_handler_second);
    decoder_handler_second = NULL;
    CU_ASSERT_EQUAL(status, BINXML_API_STATUS_OK);
}

/**
 * @brief Initialize decoder with old data & modified schema( few more fields added at the bottom)
 *    some of the values of resultant data may be unexpected (therefore not crossverifying the data).
 */
/******************************************************************************/
void BINXML_Test_Decode_with_modified_schema()
/******************************************************************************/
{
    BINXML_API_STATUS status = BINXML_API_STATUS_NOT_OK;

    BINXML_DECLARE_FUNCTION("BINXML_Test_Decode_with_modified_schema");

    content_schema = &(content_modifiedA[0]);
    decoderInit = &(decoderInit_schemaA[0]);
    status = BINXML_API_InitDecoder((char *)content_schema,
                                 (char *)decoderInit,
                                 &decoder_handler_first);
    CU_ASSERT_EQUAL(status, BINXML_API_STATUS_OK);

    status = BINXML_API_InitDecoder((char *)content_schema,
                                 (char *)decoderInit,
                                 &decoder_handler_second);
    CU_ASSERT_EQUAL(status, BINXML_API_STATUS_OK);

    /* decode using first handle */
    sample_input = &(sample_input1_schemaA[0]);
    /*BINXML_Build_Expected_Tag_Value_List(SCHEMA_B, DATA_INPUT_1); */
    status = BINXML_API_Decode(decoder_handler_first,
                                (char *)sample_input,
                                NULL,
                                (BINXML_API_DECODE_CALLBACK)BINXML_Decode_Callback);
    CU_ASSERT_EQUAL(status, BINXML_API_STATUS_OK);

    /* decode using second handle */
    sample_input = &(sample_input2_schemaA[0]);
    /*BINXML_Build_Expected_Tag_Value_List(SCHEMA_B, DATA_INPUT_2); */
    status = BINXML_API_Decode(decoder_handler_second,
                                (char *)sample_input,
                                NULL,
                                (BINXML_API_DECODE_CALLBACK)BINXML_Decode_Callback);
    CU_ASSERT_EQUAL(status, BINXML_API_STATUS_OK);

    /* distroy first handle */
    status = BINXML_API_DestroyDecoder(decoder_handler_first);
    CU_ASSERT_EQUAL(status, BINXML_API_STATUS_OK);
    decoder_handler_first = NULL;

    /* Now distroy second handle too */
    status = BINXML_API_DestroyDecoder(decoder_handler_second);
    decoder_handler_second = NULL;
    CU_ASSERT_EQUAL(status, BINXML_API_STATUS_OK);
}

/******************************************************************************/
void BINXML_Test_Init()
/******************************************************************************/
{
    BINXML_API_STATUS status = BINXML_API_STATUS_NOT_OK;

    status = BINXML_API_Initialise();
    CU_ASSERT_EQUAL(status, BINXML_API_STATUS_OK);

    /* try again to initialize and expect ERROR */
    status = BINXML_API_Initialise();
    CU_ASSERT_EQUAL(status, BINXML_API_STATUS_NOT_OK);
}

/******************************************************************************/
void BINXML_Test_Term()
/******************************************************************************/
{
    BINXML_API_STATUS status = BINXML_API_STATUS_NOT_OK;

    status = BINXML_API_Terminate();
    CU_ASSERT_EQUAL(status, BINXML_API_STATUS_OK);

    /* try again to terminate and expect ERROR */
    status = BINXML_API_Terminate();
    CU_ASSERT_EQUAL(status, BINXML_API_STATUS_NOT_OK);
}

/******************************************************************************/
int32_t BINXML_Cunit_Framework ()
/******************************************************************************/
{
    if (CU_initialize_registry () == CUE_SUCCESS)
    {

        BINXML_Test_Cases ();
        CU_set_output_filename ("/NDS/BINXML_TestAutomated");

        (void)CU_list_tests_to_file ();

        /* Run all tests using the automated interface */

        CU_automated_run_tests ();

        BINXML_CU_display_run_summary ();

        CU_cleanup_registry ();
    }

    return 0;
}


/******************************************************************************/
static void BINXML_CU_display_run_summary(void )
/******************************************************************************/
{
    BINXML_DECLARE_FUNCTION("BINXML_CU_display_run_summary");
    BINXML_LOG_FN_ENTRY();

    BINXML_LOG_INFO1(("\n ***** BINXML *****\n"));

    BINXML_LOG_INFO1(("======  Suite Run Summary  ======\n"));
    BINXML_LOG_INFO1 (("\t\t Run:    %d\n", CU_get_number_of_suites_run ()));
    BINXML_LOG_INFO1 (("\t\t Failed: %d\n", CU_get_number_of_suites_failed ()));

    BINXML_LOG_INFO1 (("======  Test Run Summary  =======\n"));
    BINXML_LOG_INFO1 (("\t\t Run:    %d\n", CU_get_number_of_tests_run ()));
    BINXML_LOG_INFO1 (("\t\t Failed: %d\n", CU_get_number_of_tests_failed ()));

    BINXML_LOG_INFO1 (("======  Assertion Summary  ======\n"));
    BINXML_LOG_INFO1 (("\t\t Passed: %d\n", CU_get_number_of_successes ()));
    BINXML_LOG_INFO1 (("\t\t Failed: %d\n", CU_get_number_of_failures ()));

    BINXML_LOG_INFO1 (("\n\n"));

}


/****************************************************************
  The suite initialisation function.
  Closes the temporary file used by the tests.
  Returns zero on success, non-zero otherwise.
 ****************************************************************/
static int init_suit (void)
/******************************************************************************/
{
    return 0;
}

/****************************************************************
  The suite cleanup function.
  Closes the temporary file used by the tests.
  Returns zero on success, non-zero otherwise.
 ****************************************************************/
static int clean_suit (void)
/******************************************************************************/
{
    return 0;
}

/******************************************************************************/
void BINXML_Test_Cases ()
/******************************************************************************/
{
    CU_pSuite pSuite_binxml = NULL;
    CU_pTest ptest = NULL;

    pSuite_binxml = CU_add_suite ("Init and Term tests", init_suit, clean_suit);

    if(NULL != pSuite_binxml)
    {
        ptest = CU_add_test (pSuite_binxml, "0.1 Term first then Init ", BINXML_Test_Init);
    }
    if(NULL != ptest)
    {
        ptest = CU_add_test (pSuite_binxml, "1.1 Test Initialize Decoder ", BINXML_Test_Init_Decoder);
    }
    if(NULL != ptest)
    {
        ptest = CU_add_test (pSuite_binxml, "1.2 Test Decode ", BINXML_Test_Decode);
    }
    if(NULL != ptest)
    {
        ptest = CU_add_test (pSuite_binxml, "1.3 Test_Distroy_Decoder", BINXML_Test_Distroy_Decoder);
    }
    if(NULL != ptest)
    {
        ptest = CU_add_test (pSuite_binxml, "2.1 Test_Decode_two_different_data_same_schema", BINXML_Test_Decode_two_different_data_same_schema);
    }
    if(NULL != ptest)
    {
        ptest = CU_add_test (pSuite_binxml, "2.2 Test_Decode_with_modified_schema", BINXML_Test_Decode_with_modified_schema);
    }
    if(NULL != ptest)
    {
        ptest= CU_add_test (pSuite_binxml, "0.2 Terminate Decoder", BINXML_Test_Term);
    }
}

#if defined(ENABLE_EVOLUTION_BINXML_TEST)
/******************************************************************************/
int BINXML_Test_main (void)
/******************************************************************************/
{

    if( (MEMMAN_API_STATUS_OK != MEMMAN_API_Init()) )
    {
        printf("\nERROR - MEMMAN_API_Init failed in test BINXML\n");
    }

    if (MEMMAN_API_STATUS_OK !=
                MEMMAN_API_MemoryPoolCreateFixedSizeP(
                                            &g_binxml_test_memman_pool,
                                            g_binxml_test_memman_pool_name,
                                            NULL,
                                            binxml_test_memman_poolsize))
    {
        printf("\nERROR - Memman pool create for test BINXML failed \n");
        return -1;
    }

    (void)BINXML_Cunit_Framework();

    (void)MEMMAN_API_MemoryPoolDestroyP(g_binxml_test_memman_pool);
    (void)MEMMAN_API_Term();

    return 0;
}
#else
/******************************************************************************/
int main (int argc, char *argv[])
/******************************************************************************/
{

    if( (MEMMAN_API_STATUS_OK != MEMMAN_API_Init()) )
    {
        printf("\nERROR - MEMMAN_API_Init failed in test BINXML\n");
    }

    if( (MEMMAN_API_STATUS_OK != MEMMAN_API_MemoryPoolCreateP(&g_binxml_test_memman_pool,
        g_binxml_test_memman_pool_name, binxml_test_memman_poolflags, NULL, binxml_test_memman_poolsize,
        MEMMAN_API_MEMORY_POOL_NO_CHUNK, 0U)) )
    {
        printf("\nERROR - Memman pool create for test BINXML failed \n");
        return -1;
    }


    (void)BINXML_Cunit_Framework();

    (void)MEMMAN_API_MemoryPoolDestroyP(g_binxml_test_memman_pool);
    (void)MEMMAN_API_Term();

    return 0;
}
#endif

