/*****************************************************************************
*  Copyright (c) 2020  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  iris-sdk
*  Task/Module Name    :  iris-mpl-xml-parser
*  File Name           :  dai-mpl-xml-parser-test-suite-09.c
*  Author              :
*  Originated          :
*  Description         :  iris-impl-testsuite-xml-parser
*
******************************************************************************/

#include <stdint.h>
#include <stddef.h>
#include "iris-mpl-xml-parser.h"
#include "iris-mpl-xml-parser-impl.h"
#include "iris-impl-test-suite.h"

/****************************************************************************
 *  Local Macro
 ***************************************************************************/


/* Fixed size buffer for testing */
#define TEST_XML_BUFFSIZE        32

/****************************************************************************
 *  Global variables
 ***************************************************************************/

/****************************************************************************
 *  Local function declarations
 ***************************************************************************/
static void IRIS_MPL_TEST_XML_T01_Parser(void);
static void IRIS_MPL_TEST_StartElement(void *data, const char *el, const char **attr);
static void IRIS_MPL_TEST_EndElement(void *data, const char *el);
static void IRIS_MPL_TEST_characterData(void *data, const char *content, int32_t length);

/****************************************************************************
*  Function Name : IRIS_MPL_TEST_StartElement
****************************************************************************/
/* Declare the function we will use at the beginning of the element */
static void IRIS_MPL_TEST_StartElement(void *data, const char *el, const char **attr)
{
    (void)data;
    (void)el;
    (void)attr;

}

/****************************************************************************
*  Function Name : DAI_XML_EndElement
****************************************************************************/
/* Declare the function we will use at the ending of the element */
static void IRIS_MPL_TEST_EndElement(void *data, const char *el)
{
    (void)data;
    (void)el;

}

/****************************************************************************
*  Function Name : DAI_XML_characterData
****************************************************************************/
static void IRIS_MPL_TEST_characterData(void *data, const char *content, int32_t length)
{
    (void)data;
    (void)content;
    (void)length;
}

/****************************************************************************
*  Function Name : XML_Suite07_XmlParser
****************************************************************************/
/*!
*  \brief          Verify xml parser test cases
*
*  \return         pSuite
*
****************************************************************************/


/****************************************************************************
*  Function Name : DAI_XML_S01_T01_Parser
****************************************************************************/
/*!
*  \type        Positive Test Case
*
*  \brief       Verify xml wrapper parser API
*
*  \Steps       1.Initializing the XML parser
*               2.Declare the handlers
*               3.Parse the document
*               4.Parser rest and destroy
*
*  \return      Void
*
****************************************************************************/
static void IRIS_MPL_TEST_XML_T01_Parser(void)
{

    IRIS_MPL_XML_HANDLE parser =NULL;
    void *xmlbuf= NULL;
    IRIS_MPL_XML_STATUS status = IRIS_MPL_XML_STATUS_OK;
    IRIS_MPL_XML_ERROR_DETAILS XMLErrorDetails ={0};
    bool ret_status = false;
    uint32_t userdata = 0;

    /* Initializing the XML parser */
    parser = IRIS_MPL_XML_ParserCreate_MM(NULL,NULL,NULL);
    if (! parser)
    {
        TEST_LOG_ERROR("Couldn't allocate memory for parser");
        CU_ASSERT_NOT_EQUAL(parser, NULL);
    }
    else
    {
        TEST_LOG_MIL("==========================================");
        TEST_LOG_MIL("    XML WRAPPER APIs Verification Test    ");
        TEST_LOG_MIL("==========================================\n");

        TEST_LOG_INFO("==Verify IRIS_MPL_XML_SetElementHandler==");

       /* Declare the handler for our elements */
        IRIS_MPL_XML_SetElementHandler(parser, IRIS_MPL_TEST_StartElement, IRIS_MPL_TEST_EndElement);

        TEST_LOG_INFO("==Verify IRIS_MPL_XML_SetCharacterDataHandler==");

       /* Declare the handler for our data */
        IRIS_MPL_XML_SetCharacterDataHandler(parser, IRIS_MPL_TEST_characterData);

        TEST_LOG_INFO("==Verify IRIS_MPL_XML_SetUserData==");

        /* This value is passed as the userData argument to callbacks */
        IRIS_MPL_XML_SetUserData(parser,(void *)&userdata);

        TEST_LOG_INFO("==Verify IRIS_MPL_XML_GetBuffer==");

        /* Requesting buffer for copy the document data*/
        xmlbuf = IRIS_MPL_XML_GetBuffer(parser,TEST_XML_BUFFSIZE);
        if (xmlbuf == NULL)
        {
            TEST_LOG_ERROR("IRIS_MPL_XML_GetBuffer error");
            CU_ASSERT_NOT_EQUAL(xmlbuf, NULL);
        }
        else
        {
            TEST_LOG_INFO("==Verify IRIS_MPL_XML_ParseBuffer==");

           /* Parse the copied data from document */
            status = IRIS_MPL_XML_ParseBuffer(parser, (int)TEST_XML_BUFFSIZE,1);
            CU_ASSERT_EQUAL(status, IRIS_MPL_XML_STATUS_OK);

        }

        IRIS_MPL_XML_ParserDocumentErrorDetails (parser,&XMLErrorDetails);
        CU_ASSERT_EQUAL(XMLErrorDetails.ColumnNumber, 0);
        CU_ASSERT_EQUAL(XMLErrorDetails.LineNumber, 0);
        CU_ASSERT_EQUAL(XMLErrorDetails.ErrorCode, IRIS_MPL_XML_ERROR_NONE);

        TEST_LOG_INFO("XMLErrorDetails.ErrorString [%s]",XMLErrorDetails.ErrorString);

        TEST_LOG_INFO("==Verify IRIS_MPL_XML_ParserReset==");

        /* Prepare a parser object to be re-used for new document data*/
        ret_status = IRIS_MPL_XML_ParserReset (parser,NULL);
        CU_ASSERT_EQUAL(ret_status, true);

        TEST_LOG_INFO("==Verify IRIS_MPL_XML_ParserFree==");

        /* Free the memory used by the parser. */
        IRIS_MPL_XML_ParserFree(parser);

    }

}

/* Function to add all Tests */
CU_ErrorCode IRIS_IMPL_testsuite_xml_parser(CU_SuiteInfo *p_suite_info, const char* pTestNameFilter)
{
    CU_TestInfo suite_tests[] = {
       {
           STRINGIZER(IRIS_MPL_TEST_XML_T01_Parser),
           IRIS_MPL_TEST_XML_T01_Parser
       },
   };

    return IRIS_IMPL_TEST_AddSuiteWithTests(p_suite_info,
                                            pTestNameFilter,
                                            suite_tests, ARRAY_SIZE(suite_tests));
}

